#include "aircraft_screen.h"
#include "lcd_font.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include "i18n.h"

namespace {
  const float    D2R      = 0.01745329252f;
  const uint16_t C_TEXT   = 0xFFFF;
  const uint16_t C_DIM    = 0x8410;
  const uint16_t C_ACCENT = 0xFD20;
  const uint16_t C_SEL_BG = 0x2A69;
  const uint16_t C_LINE   = 0x2945;
  const uint16_t C_OK     = 0x07E0;
  const uint16_t C_DOWN   = 0x5D7F;

  uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
  }

  // Farba podľa výšky letu
  uint16_t altColor(const Aircraft::Plane& p) {
    if (p.ground)  return C_DIM;
    if (!p.hasAlt) return C_TEXT;
    int m = p.altFt * 0.3048f;
    if (m < 1500) return rgb(255, 225, 60);    // nízko – žltá
    if (m < 5000) return rgb(90, 235, 100);    // zelená
    if (m < 9000) return rgb(70, 205, 255);    // tyrkysová
    return rgb(200, 150, 255);                 // vysoko – fialová
  }

  void altText(const Aircraft::Plane& p, char* b, size_t n) {
    if (p.ground)       snprintf(b, n, "%s", L("na zemi", "na zemi", "on ground"));
    else if (!p.hasAlt) snprintf(b, n, "? m");
    else                snprintf(b, n, "%ld m", (long)(lroundf(p.altFt * 0.3048f / 10) * 10));
  }

  void printAt(Adafruit_GFX& g, int x, int y, uint8_t size, uint16_t c, const char* s) {
    g.setTextSize(size);
    g.setTextColor(c);
    g.setCursor(x, y);
    g.print(s);
  }

  // Silueta lietadla (nos hore), body v pixeloch – trojice = trojuholníky
  const int8_t kShape[][2] = {
    { 0, -7}, {-1, -5}, { 1, -5},                    // nos
    {-1, -5}, { 1, -5}, { 1,  5},  {-1, -5}, { 1, 5}, {-1, 5},   // trup
    { 0, -2}, {-7,  2}, { 7,  2},                    // krídla
    {-1, -2}, { 1, -2}, { 0,  3},
    { 0,  3}, {-3,  6}, { 3,  6},                    // chvost
  };

  void planeIcon(Adafruit_GFX& g, float cx, float cy, float deg, float sc, uint16_t c) {
    float sn = sinf(deg * D2R) * sc, cs = cosf(deg * D2R) * sc;
    const int n = sizeof(kShape) / sizeof(kShape[0]);
    for (int i = 0; i + 2 < n; i += 3) {
      int px[3], py[3];
      for (int k = 0; k < 3; k++) {
        float x = kShape[i + k][0], y = kShape[i + k][1];
        px[k] = (int)lroundf(cx + x * cs - y * sn);
        py[k] = (int)lroundf(cy + x * sn + y * cs);
      }
      g.fillTriangle(px[0], py[0], px[1], py[1], px[2], py[2], c);
    }
  }

  void dottedH(Adafruit_GFX& g, int x0, int x1, int y, uint16_t c) {
    for (int x = x0; x <= x1; x += 3) g.drawPixel(x, y, c);
  }
  void dottedV(Adafruit_GFX& g, int x, int y0, int y1, uint16_t c) {
    for (int y = y0; y <= y1; y += 3) g.drawPixel(x, y, c);
  }
}

// Pomocné výpočty (sú tu, aby sa dali použiť aj v náhľade na PC)
namespace Aircraft {
void position(const Plane& p, uint32_t now, float& x, float& y) {
  x = p.x; y = p.y;
  if (p.ground || !p.hasTrack || p.speed < 5) return;
  float dt = (int32_t)(now - p.seenMs) / 1000.0f;
  if (dt < 0) dt = 0;
  if (dt > 90) dt = 90;                     // dlhšie nedopočítavaj
  float km = p.speed * dt / 3600.0f;
  x += sinf(p.track * D2R) * km;
  y += cosf(p.track * D2R) * km;
}

const char* compass(int deg) { return I18n::compass(deg); }
}

namespace AircraftScreen {

int radarY(int top)  { return top + 2; }
int detailY(int top) { return top + 2 + RADAR + 2; }

void drawRadar(Adafruit_GFX& s, const Aircraft::Data& d, int sel, uint32_t now,
               uint16_t radiusKm, uint16_t bg) {
  s.fillScreen(bg);
  const int c = RADAR / 2, R = c - 3;
  const uint16_t ring = rgb(0, 90, 30), ringDim = rgb(0, 60, 20);

  // Otáčajúci sa lúč so stopou (1 otočka za 4 s)
  float sweep = (now % 4000) / 4000.0f * 2 * (float)M_PI;
  for (int i = 12; i >= 1; i--) {               // stopa = vejár trojuholníkov
    float a1 = sweep - i * 0.06f, a2 = a1 + 0.06f;
    uint8_t v = 150 - i * 11;
    s.fillTriangle(c, c, c + sinf(a1) * R, c - cosf(a1) * R,
                   c + sinf(a2) * R, c - cosf(a2) * R, rgb(0, v, v / 4));
  }
  s.drawLine(c, c, c + sinf(sweep) * R, c - cosf(sweep) * R, rgb(60, 255, 120));

  // Kruhy a osi
  s.drawCircle(c, c, R, ring);
  s.drawCircle(c, c, R / 2, ringDim);
  dottedH(s, c - R, c + R, c, ringDim);
  dottedV(s, c, c - R, c + R, ringDim);
  printAt(s, c - 2, c - R + 4, 1, rgb(0, 170, 60), I18n::compass(0));   // sever

  char b[12];
  snprintf(b, sizeof(b), "%ukm", (unsigned)radiusKm);
  printAt(s, RADAR - (int)strlen(b) * 6 - 1, RADAR - 8, 1, C_DIM, b);

  // Domov
  s.fillCircle(c, c, 2, C_ACCENT);

  if (!d.valid) return;
  float scale = (float)R / (d.radiusKm ? d.radiusKm : radiusKm);
  for (int pass = 0; pass < 2; pass++) {          // vybrané lietadlo navrch
    for (int i = 0; i < d.count; i++) {
      bool isSel = i == sel;
      if (isSel != (pass == 1)) continue;
      const Aircraft::Plane& p = d.p[i];
      float x, y;
      Aircraft::position(p, now, x, y);
      float px = c + x * scale, py = c - y * scale;
      float dx = px - c, dy = py - c;
      if (dx * dx + dy * dy > (R + 2) * (R + 2)) continue;   // uletelo z okruhu

      // záblesk, keď cez lietadlo prejde lúč
      float pa = atan2f(dx, -dy);
      float diff = fmodf(sweep - pa + 4 * (float)M_PI, 2 * (float)M_PI);
      if (diff < 0.5f) s.drawCircle(px, py, 6 + (int)(diff * 6), rgb(0, 120 - diff * 200, 40));

      uint16_t col = isSel ? C_ACCENT : altColor(p);
      if (p.hasTrack) planeIcon(s, px, py, p.track, isSel ? 1.0f : 0.75f, col);
      else            s.fillRect(px - 2, py - 2, 5, 5, col);
      if (isSel) s.drawCircle(px, py, 10, C_ACCENT);
    }
  }
}

void drawList(Adafruit_GFX& g, int W, int top, const Aircraft::Data& d, int sel,
              int& first, uint16_t bg) {
  const int x0 = LIST_X, y0 = top + 2, w = W - x0, rows = RADAR / ROW_H;
  g.fillRect(x0, y0, w, RADAR, bg);

  if (!d.valid || d.count == 0) {
    const char* l1 = L("Načítavam", "Načítám", "Loading");
    const char* l2 = L("lietadlá...", "letadla...", "aircraft...");
    if (d.valid)      { l1 = L("Žiadne", "Žádná", "No");  l2 = L("lietadlá", "letadla", "aircraft"); }
    else if (d.error) { l1 = "Server";  l2 = L("nedostupný", "nedostupný", "unavailable"); }
    printAt(g, x0 + 4, y0 + 44, 2, d.error && !d.valid ? C_ACCENT : C_TEXT, LcdFont::tr(l1));
    printAt(g, x0 + 4, y0 + 64, 1, C_DIM, LcdFont::tr(l2));
    if (d.error && !d.valid) printAt(g, x0 + 4, y0 + 76, 1, C_DIM, LcdFont::tr(L("skúsim znova", "zkusím znovu", "will retry")));
    return;
  }

  if (sel < first) first = sel;
  if (sel >= first + rows) first = sel - rows + 1;
  if (first < 0) first = 0;

  char b[16];
  for (int r = 0; r < rows; r++) {
    int i = first + r;
    if (i >= d.count) break;
    const Aircraft::Plane& p = d.p[i];
    int y = y0 + r * ROW_H;
    if (i == sel) {
      g.fillRect(x0, y, w, ROW_H - 2, C_SEL_BG);
      g.fillRect(x0, y, 3, ROW_H - 2, C_ACCENT);
    }
    printAt(g, x0 + 6, y + 3, 1, i == sel ? C_ACCENT : altColor(p), p.call);
    snprintf(b, sizeof(b), "%dkm", (int)lroundf(p.dist));
    printAt(g, W - 5 - (int)strlen(b) * 6, y + 3, 1, C_TEXT, b);
    altText(p, b, sizeof(b));
    printAt(g, x0 + 6, y + 14, 1, C_DIM, b);
    printAt(g, W - 5 - (int)strlen(p.type) * 6, y + 14, 1, C_DIM, p.type);
  }
  if (d.count > rows) {                            // posuvník
    int h = rows * ROW_H - 2;
    int barH = h * rows / d.count;
    if (barH < 8) barH = 8;
    int barY = y0 + (h - barH) * first / (d.count - rows);
    g.fillRect(W - 2, y0, 2, h, C_LINE);
    g.fillRect(W - 2, barY, 2, barH, C_DIM);
  }
}

void drawDetail(Adafruit_GFX& g, int W, int H, int top, const Aircraft::Data& d,
                int sel, uint16_t radiusKm, const char* place, uint16_t bg) {
  const int y0 = detailY(top);
  g.fillRect(0, y0, W, H - y0, bg);
  g.drawFastHLine(8, y0, W - 16, C_LINE);
  char b[48];

  if (!d.valid || d.count == 0 || sel < 0 || sel >= d.count) {
    snprintf(b, sizeof(b), L("Okruh %u km okolo:", "Okruh %u km kolem:", "Within %u km of:"), (unsigned)radiusKm);
    printAt(g, 8, y0 + 10, 1, C_DIM, LcdFont::tr(b));
    printAt(g, 8, y0 + 24, 2, C_TEXT, place);
    printAt(g, 8, y0 + 52, 1, C_DIM, L("Zdroj: adsb.lol (ADS-B)", "Zdroj: adsb.lol (ADS-B)", "Source: adsb.lol (ADS-B)"));
    return;
  }

  const Aircraft::Plane& p = d.p[sel];
  printAt(g, 8, y0 + 7, 2, C_ACCENT, p.call);
  int x = 8 + strlen(p.call) * 12 + 10;
  printAt(g, x, y0 + 7, 2, C_DIM, p.type);

  // stúpa / klesá
  if (!p.ground && (p.vrate > 300 || p.vrate < -300)) {
    bool up = p.vrate > 0;
    int ax = W - 18, ay = y0 + 8;
    uint16_t col = up ? C_OK : C_DOWN;
    if (up) g.fillTriangle(ax, ay + 13, ax + 12, ay + 13, ax + 6, ay, col);
    else    g.fillTriangle(ax, ay, ax + 12, ay, ax + 6, ay + 13, col);
  }

  altText(p, b, sizeof(b));
  printAt(g, 8, y0 + 29, 2, C_TEXT, b);
  snprintf(b, sizeof(b), "%d km/h", (int)lroundf(p.speed));
  printAt(g, W - 8 - (int)strlen(b) * 12, y0 + 29, 2, C_TEXT, b);

  if (p.hasTrack)
    snprintf(b, sizeof(b), L("Kurz %d %-2s   %d km %s od teba", "Kurz %d %-2s   %d km %s od tebe", "Hdg %d %-2s   %d km %s of you"), (int)lroundf(p.track) % 360,
             Aircraft::compass((int)lroundf(p.track)), (int)lroundf(p.dist),
             Aircraft::compass(p.bearing));
  else
    snprintf(b, sizeof(b), L("%d km %s od teba", "%d km %s od tebe", "%d km %s of you"), (int)lroundf(p.dist), Aircraft::compass(p.bearing));
  printAt(g, 8, y0 + 51, 1, C_DIM, b);

  if (d.total > d.count)
    snprintf(b, sizeof(b), L("%d. z %d najbližších (spolu %d)", "%d. z %d nejbližších (celkem %d)", "%d of %d nearest (total %d)"), sel + 1, d.count, d.total);
  else
    snprintf(b, sizeof(b), L("%d. z %d lietadiel do %u km", "%d. z %d letadel do %u km", "%d of %d aircraft within %u km"), sel + 1, d.count, (unsigned)d.radiusKm);
  printAt(g, 8, y0 + 63, 1, C_DIM, LcdFont::tr(b));
}

}
