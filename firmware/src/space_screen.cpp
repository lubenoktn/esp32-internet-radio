#include "space_screen.h"
#include "gfx_util.h"
#include "namedays.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "i18n.h"

using namespace Gfx;

namespace {
  const uint16_t C_TEXT   = 0xFFFF;
  const uint16_t C_DIM    = 0x8410;
  const uint16_t C_ACCENT = 0xFD20;
  const uint16_t C_LINE   = 0x2945;
  const uint16_t C_OK     = 0x07E0;
  const uint16_t C_SUN    = 0xFE60;    // žltá
  const uint16_t C_SKY    = 0x5D7F;    // modrá

  const int MOON_R = 40;

  void fmtTime(time_t t, char* b, size_t n) {
    struct tm lt;
    localtime_r(&t, &lt);
    snprintf(b, n, "%d:%02d", lt.tm_hour, lt.tm_min);
  }

  // "dnes 18:42", "zajtra 5:12", "pi 4.12. 5:12"
  void fmtWhen(time_t now, time_t t, char* b, size_t n, bool withTime = true) {
    struct tm a, c;
    localtime_r(&now, &a);
    localtime_r(&t, &c);
    char tm[8] = "";
    if (withTime) snprintf(tm, sizeof(tm), " %d:%02d", c.tm_hour, c.tm_min);
    int y = a.tm_year + 1900, m = a.tm_mon + 1, d = a.tm_mday;
    if (c.tm_year == a.tm_year && c.tm_yday == a.tm_yday) { snprintf(b, n, "%s%s", L("dnes", "dnes", "today"), tm); return; }
    Namedays::addDays(y, m, d, 1);
    if (c.tm_year + 1900 == y && c.tm_mon + 1 == m && c.tm_mday == d) {
      snprintf(b, n, "%s%s", L("zajtra", "zítra", "tmrw"), tm);
      return;
    }
    snprintf(b, n, "%s %d.%d.%s", I18n::dayShort(c.tm_wday), c.tm_mday, c.tm_mon + 1, tm);
  }

  void fmtDur(long s, char* b, size_t n) {          // "1 h 12 min", "8 min", "45 s"
    if (s < 0) s = 0;
    if (s >= 3600) snprintf(b, n, "%ld h %ld min", s / 3600, (s % 3600) / 60);
    else if (s >= 60) snprintf(b, n, "%ld min", (s + 30) / 60);
    else snprintf(b, n, "%ld s", s);
  }

  // jednoduché "náhodné" čísla pre hviezdy a krátery (stále rovnaké)
  uint32_t hash(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15; x *= 0x846ca68b; x ^= x >> 16;
    return x;
  }

  // ---------- Mesiac (predkreslený obrázok, mení sa raz za pár minút) ----------
  uint16_t* moonImg = nullptr;     // MOON_R*2+1 štvorec, 0 = priehľadné
  double    moonImgElong = -999;
  const int MD = MOON_R * 2 + 1;

  // tmavé "moria" – kruhy v súradniciach -1..1
  struct Mare { float x, y, r, d; };
  const Mare kMaria[] = {
    { -0.30f, -0.35f, 0.26f, 0.22f },  // Mare Imbrium
    {  0.20f, -0.38f, 0.17f, 0.20f },  // Mare Serenitatis
    {  0.48f, -0.20f, 0.13f, 0.20f },  // Mare Crisium
    {  0.28f,  0.02f, 0.21f, 0.18f },  // Mare Tranquillitatis
    { -0.55f,  0.05f, 0.30f, 0.17f },  // Oceanus Procellarum
    {  0.42f,  0.30f, 0.14f, 0.16f },  // Mare Fecunditatis
    { -0.15f,  0.30f, 0.16f, 0.14f },  // Mare Nubium
    { -0.05f, -0.05f, 0.10f, 0.10f },
  };

  void renderMoon(double elong) {
    if (!moonImg) moonImg = (uint16_t*)malloc(MD * MD * sizeof(uint16_t));
    if (!moonImg) return;
    moonImgElong = elong;
    double c = cos(elong * M_PI / 180.0);
    bool waxing = elong < 180;
    for (int py = 0; py < MD; py++) {
      for (int px = 0; px < MD; px++) {
        double x = (px - MOON_R) / (double)MOON_R, y = (py - MOON_R) / (double)MOON_R;
        double r2 = x * x + y * y;
        uint16_t out = 0;
        if (r2 <= 1.0) {
          double hw = sqrt(1 - y * y);
          // terminátor: osvetlené x od hw*cos(e) po hw (dorastá), zrkadlovo pri cúvaní
          double t = waxing ? (x - hw * c) : (-hw * c - x);
          double lit = t * MOON_R / 1.2 + 0.5;          // mäkký prechod ~1 px
          lit = lit < 0 ? 0 : lit > 1 ? 1 : lit;
          // textúra: moria + drobné krátery
          double tone = 1.0;
          for (const Mare& m : kMaria) {
            double dx = x - m.x, dy = y - m.y, d = sqrt(dx * dx + dy * dy);
            if (d < m.r) tone -= m.d * (1 - d / m.r * 0.4);
          }
          uint32_t h = hash(px * 131 + py * 7919);
          tone += ((int)(h & 15) - 7) * 0.006;
          if ((h >> 8) % 97 == 0) tone -= 0.12;          // malý kráter
          double limb = 0.72 + 0.28 * sqrt(1 - r2);       // tmavší okraj
          double edge = (1.0 - sqrt(r2)) * MOON_R;        // vyhladenie okraja
          double a = edge < 1 ? (edge < 0 ? 0 : edge) : 1;
          double vl = 235 * tone * limb;                  // svetlá strana
          double vd = 34 * tone * limb;                   // popolavý svit
          double v = vd + (vl - vd) * lit;
          int R = (int)(v * a), G = (int)(v * a * 0.98), B = (int)(v * a * (0.90 + 0.25 * (1 - lit)));
          out = rgb(R, G, B);
          if (!out) out = 0x0020;                         // nie úplne čierna (0 = priehľadné)
        }
        moonImg[py * MD + px] = out;
      }
    }
  }

  void star(Adafruit_GFX& s, int x, int y, uint8_t v, bool big) {
    uint16_t c = rgb(v, v, v + 20 > 255 ? 255 : v + 20);
    s.drawPixel(x, y, c);
    if (big) {
      uint16_t c2 = rgb(v / 3, v / 3, v / 2);
      s.drawPixel(x - 1, y, c2); s.drawPixel(x + 1, y, c2);
      s.drawPixel(x, y - 1, c2); s.drawPixel(x, y + 1, c2);
    }
  }

  // ---------- ISS ikonka ----------
  void issIcon(Adafruit_GFX& s, int x, int y, uint16_t body) {
    s.fillRect(x - 5, y - 2, 3, 5, 0x3A9F);   // ľavý panel
    s.fillRect(x + 3, y - 2, 3, 5, 0x3A9F);   // pravý panel
    s.drawFastHLine(x - 2, y, 5, body);
    s.fillRect(x - 1, y - 1, 3, 3, body);
  }

  void skyXY(float az, float el, int cx, int cy, int R, int& x, int& y) {
    float r = R * (90 - (el < 0 ? 0 : el)) / 90.0f;
    float a = az * (float)M_PI / 180;
    x = cx + (int)lroundf(r * sinf(a));
    y = cy - (int)lroundf(r * cosf(a));
  }
}

namespace SpaceScreen {

int moonY(int top) { return top + 2; }
int skyX() { return 2; }
int skyY(int top) { return top + 150; }

const char* compass(double deg) { return I18n::compass(deg); }

void drawStatic(Adafruit_GFX& g, int W, int top, const View& v, uint16_t bg) {
  const int rx = MOON + 4;
  char b[48];
  if (!v.timeOk) {
    printAt(g, rx, top + 40, 2, C_TEXT, tr(L("Čakám na", "Čekám na", "Waiting")));
    printAt(g, rx, top + 60, 2, C_TEXT, tr(L("čas (NTP)", "čas (NTP)", "for time")));
    return;
  }
  // názov fázy
  char lines[3][40];
  int n = wrap(tr(Astro::phaseName(v.moon.elong)), (W - rx - 2) / 12, lines, 2);
  if (n < 0) n = 2;
  for (int i = 0; i < n; i++) printAt(g, rx, top + 8 + i * 20, 2, C_ACCENT, lines[i]);

  // osvetlenie
  int y = top + 50;
  snprintf(b, sizeof(b), "%d %%", (int)lround(v.moon.illum * 100));
  printAt(g, rx, y, 2, C_TEXT, b);
  printAt(g, rx + textW(b, 2) + 6, y + 7, 1, C_DIM, tr(L("osvetlený", "osvětlený", "lit")));

  // nov a spln
  const char* lNew = L("Nov", "Nov", "New");
  const char* lFull = L("Spln", "Úpl.", "Full");
  struct { const char* lbl; time_t t; } ph[2] = { { lNew, v.nextNew }, { lFull, v.nextFull } };
  if (v.nextFull && v.nextFull < v.nextNew) { ph[0] = { lFull, v.nextFull }; ph[1] = { lNew, v.nextNew }; }
  for (int i = 0; i < 2; i++) {
    if (!ph[i].t) continue;
    long days = (long)((ph[i].t - v.now + 43200) / 86400);
    printAt(g, rx, top + 74 + i * 12, 1, C_DIM, tr(ph[i].lbl));
    if (days >= 2) {
      struct tm lt;
      localtime_r(&ph[i].t, &lt);
      snprintf(b, sizeof(b), L("%d.%d. o %ld %s", "%d.%d. za %ld %s", "%d.%d. in %ld %s"), lt.tm_mday, lt.tm_mon + 1, days,
               I18n::pick(days, L("deň", "den", "day"), L("dni", "dny", "days"), L("dní", "dní", "days")));
    } else {
      fmtWhen(v.now, ph[i].t, b, sizeof(b), true);
    }
    printAt(g, rx + 30, top + 74 + i * 12, 1, C_TEXT, tr(b));
  }
  drawSun(g, W, top, v, bg);
}

void drawSun(Adafruit_GFX& g, int W, int top, const View& v, uint16_t bg) {
  int y0 = top + 104;
  g.fillRect(0, y0, W, 44, bg);
  g.drawFastHLine(6, y0, W - 12, C_LINE);
  char b[48];
  if (!v.timeOk) return;
  const Astro::SunDay& s = v.sun;
  if (s.polar) {
    printAt(g, 10, y0 + 10, 2, C_SUN, tr(s.polar > 0 ? L("Polárny deň", "Polární den", "Polar day") : L("Polárna noc", "Polární noc", "Polar night")));
    return;
  }
  // východ – malé slnko so šípkou hore
  auto sunIcon = [&](int x, int y, bool up) {
    g.fillCircle(x + 8, y + 10, 5, C_SUN);
    g.fillRect(x, y + 11, 17, 6, bg);                 // pol slnka nad obzorom
    g.drawFastHLine(x, y + 11, 17, C_ACCENT);
    for (int i = 0; i < 5; i++) {                     // lúče
      float a = (float)M_PI * (0.1f + 0.2f * i);
      g.drawLine(x + 8 + (int)(cosf(a) * 7), y + 10 - (int)(sinf(a) * 7),
                 x + 8 + (int)(cosf(a) * 9), y + 10 - (int)(sinf(a) * 9), C_SUN);
    }
    int ax = x + 20;
    if (up) g.fillTriangle(ax, y + 9, ax + 6, y + 9, ax + 3, y + 3, C_TEXT);
    else    g.fillTriangle(ax, y + 3, ax + 6, y + 3, ax + 3, y + 9, C_TEXT);
  };
  int y = y0 + 6;
  sunIcon(14, y - 2, true);
  if (s.rise) { fmtTime(s.rise, b, sizeof(b)); printAt(g, 44, y + 2, 2, C_TEXT, b); }
  sunIcon(130, y - 2, false);
  if (s.set) { fmtTime(s.set, b, sizeof(b)); printAt(g, 160, y + 2, 2, C_TEXT, b); }
  long len = s.rise && s.set ? (long)(s.set - s.rise) : 0;

  // riadok 2: dĺžka dňa a zmena oproti zajtrajšku
  long len2 = v.sunTomorrow.rise && v.sunTomorrow.set ? (long)(v.sunTomorrow.set - v.sunTomorrow.rise) : len;
  long diff = len2 - len;
  char c[24] = "";
  if (labs(diff) >= 30) snprintf(c, sizeof(c), L(", zajtra %s%ld min", ", zítra %s%ld min", ", tmrw %s%ld min"), diff > 0 ? "+" : "-", (labs(diff) + 30) / 60);
  else if (len) snprintf(c, sizeof(c), "%s", L(", zajtra rovnako", ", zítra stejně", ", tmrw same"));
  snprintf(b, sizeof(b), L("Dĺžka dňa %ld h %ld min%s", "Délka dne %ld h %ld min%s", "Day length %ld h %ld min%s"), len / 3600, (len % 3600) / 60, c);
  printAt(g, 8, y0 + 28, 1, C_DIM, tr(b));
}

void drawIss(Adafruit_GFX& g, int W, int H, int top, const View& v, uint16_t bg) {
  const int x = SKY + 8, y0 = skyY(top);
  g.fillRect(x, y0 - 2, W - x, H - y0 + 2, bg);
  char b[48], t[24];
  if (v.live) {
    printAt(g, x, y0, 1, C_OK, tr(L("ISS JE NAD OBZOROM!", "ISS JE NAD OBZOREM!", "ISS IS UP NOW!")));
    // znak stupňa: malý krúžok namiesto "°"
    snprintf(b, sizeof(b), "%d", (int)lround(v.look.el));
    printAt(g, x, y0 + 12, 2, C_TEXT, b);
    int w = textW(b, 2);
    g.drawCircle(x + w + 2, y0 + 14, 2, C_TEXT);
    printAt(g, x + w + 8, y0 + 12, 2, C_ACCENT, compass(v.look.az));
    fmtDur((long)(v.pass.los - v.now), t, sizeof(t));
    snprintf(b, sizeof(b), L("zapadne o %s", "zapadne za %s", "sets in %s"), t);
    printAt(g, x, y0 + 32, 1, C_TEXT, tr(b));
    snprintf(b, sizeof(b), L("%d km od teba", "%d km od tebe", "%d km away"), (int)lround(v.look.rangeKm));
    printAt(g, x, y0 + 44, 1, C_DIM, b);
    bool dark = v.sunEl < -6;
    printAt(g, x, y0 + 56, 1, v.look.sunlit && dark ? C_OK : C_DIM,
            tr(v.look.sunlit ? (dark ? L("pozri hore - svieti!", "podívej se nahoru!", "look up - it shines!") : L("nie je vidieť (deň)", "není vidět (den)", "not visible (day)")) : L("v tieni Zeme", "ve stínu Země", "in Earth's shadow")));
    return;
  }
  if (!v.tle) {
    printAt(g, x, y0 + 4, 1, C_DIM, "ISS");
    printAt(g, x, y0 + 18, 2, C_TEXT, tr(v.error ? L("bez dát", "bez dat", "no data") : L("Načítavam", "Načítám", "Loading")));
    printAt(g, x, y0 + 40, 1, C_DIM, tr(v.error ? L("skúšam znova...", "zkouším znovu...", "retrying...") : L("dráhu stanice...", "dráhu stanice...", "station orbit...")));
    return;
  }
  if (!v.passCount) {
    printAt(g, x, y0 + 4, 1, C_DIM, tr(L("ISS - prelety", "ISS - přelety", "ISS - passes")));
    printAt(g, x, y0 + 18, 2, C_TEXT, tr(L("počítam...", "počítám...", "computing...")));
    return;
  }
  const IssCalc::Pass& p = v.pass;
  if (v.passCount > 1) snprintf(b, sizeof(b), L("ISS - prelet %d/%d", "ISS - přelet %d/%d", "ISS - pass %d/%d"), v.passIdx + 1, v.passCount);
  else snprintf(b, sizeof(b), "%s", L("ISS - najbližší prelet", "ISS - nejbližší přelet", "ISS - next pass"));
  printAt(g, x, y0, 1, C_DIM, tr(b));
  fmtWhen(v.now, p.aos, b, sizeof(b));
  printAt(g, x, y0 + 12, 2, C_TEXT, tr(b));
  fmtDur((long)(p.aos - v.now), t, sizeof(t));
  snprintf(b, sizeof(b), L("o %s, max %d", "za %s, max %d", "in %s, max %d"), t, (int)lround(p.maxEl));
  const char* when = tr(b);              // "št 4.12. 18:30" – s diakritikou
  printAt(g, x, y0 + 32, 1, C_TEXT, when);
  g.drawCircle(x + textW(when, 1) + 2, y0 + 33, 1, C_TEXT);
  snprintf(b, sizeof(b), "%s \x1A %s, %d min", compass(p.azAos), compass(p.azLos),
           (int)((p.los - p.aos + 30) / 60));
  printAt(g, x, y0 + 44, 1, C_DIM, b);
  printAt(g, x, y0 + 56, 1, p.visible ? C_OK : C_DIM,
          tr(p.visible ? L("viditeľná voľným okom", "viditelná pouhým okem", "visible to naked eye") : L("nebude vidieť (svetlo)", "nebude vidět (světlo)", "not visible (light)")));
}

void drawMoonFrame(Adafruit_GFX& s, const View& v, uint32_t ms, uint16_t bg) {
  s.fillScreen(bg);
  const int W = s.width(), H = s.height();
  // hviezdy (blikajú)
  for (int i = 0; i < 26; i++) {
    uint32_t h = hash(i * 977 + 13);
    int x = h % W, y = (h >> 8) % H;
    float tw = 0.55f + 0.45f * sinf(ms * 0.0011f * (1 + (h >> 20) % 5) + i);
    uint8_t base = 90 + (h >> 16) % 140;
    star(s, x, y, (uint8_t)(base * tw), ((h >> 24) & 7) == 0);
  }
  // meteor raz za ~7 s
  uint32_t cycle = ms / 7000, ph = ms % 7000;
  if (ph < 650) {
    uint32_t h = hash(cycle * 31 + 7);
    float f = ph / 650.0f;
    int x0 = 10 + h % (W - 20), y0 = 4 + (h >> 8) % 30;
    float dx = 40, dy = 26;
    int hx = x0 + (int)(dx * f), hy = y0 + (int)(dy * f);
    for (int k = 0; k < 12; k++) {
      int v8 = 255 - k * 20;
      if (v8 < 0) break;
      s.drawPixel(hx - (int)(k * dx / 30), hy - (int)(k * dy / 30), rgb(v8, v8, v8));
    }
  }
  if (!v.timeOk) return;
  if (!moonImg || fabs(moonImgElong - v.moon.elong) > 0.5) renderMoon(v.moon.elong);
  if (!moonImg) return;
  int ox = W / 2 - MOON_R, oy = H / 2 - MOON_R;
  // jemná žiara okolo Mesiaca (silnejšia pri splne)
  uint8_t glow = (uint8_t)(10 + 22 * v.moon.illum);
  s.drawCircle(W / 2, H / 2, MOON_R + 2, rgb(glow, glow, glow + 8));
  s.drawCircle(W / 2, H / 2, MOON_R + 4, rgb(glow / 2, glow / 2, glow / 2 + 6));
  for (int y = 0; y < MD; y++)
    for (int x = 0; x < MD; x++) {
      uint16_t c = moonImg[y * MD + x];
      if (c) s.drawPixel(ox + x, oy + y, c);
    }
}

void drawSkyFrame(Adafruit_GFX& s, const View& v, uint32_t ms, uint16_t bg) {
  s.fillScreen(bg);
  const int cx = s.width() / 2, cy = s.height() / 2, R = s.width() / 2 - 6;
  s.drawCircle(cx, cy, R, 0x3186);
  s.drawCircle(cx, cy, R / 2, 0x2104);
  s.drawFastHLine(cx - R, cy, 2 * R + 1, 0x18C3);
  s.drawFastVLine(cx, cy - R, 2 * R + 1, 0x18C3);
  s.setTextSize(1);
  s.setTextWrap(false);
  s.setTextColor(C_DIM);
  s.setCursor(cx - 2, 0);          s.print(I18n::compass(0));     // sever hore
  s.setCursor(s.width() - 5, cy - 3); s.print(I18n::compass(90));
  s.setCursor(0, cy - 3);          s.print(I18n::compass(270));
  s.setCursor(cx - 2, s.height() - 7); s.print(I18n::compass(180));

  if (!v.tle || !v.passCount) {                     // čakanie – krúžiaca ISS
    float a = ms * 0.002f;
    int x = cx + (int)(cosf(a) * R * 0.7f), y = cy + (int)(sinf(a) * R * 0.7f);
    issIcon(s, x, y, C_DIM);
    return;
  }
  const IssCalc::Pass& p = v.pass;
  int px[IssCalc::TRACK], py[IssCalc::TRACK];
  for (int i = 0; i < IssCalc::TRACK; i++) skyXY(p.trAz[i], p.trEl[i], cx, cy, R, px[i], py[i]);
  uint16_t trk = p.visible ? 0x7BEF : 0x4208;
  for (int i = 1; i < IssCalc::TRACK; i++) s.drawLine(px[i - 1], py[i - 1], px[i], py[i], trk);
  s.fillCircle(px[0], py[0], 2, C_OK);                         // začiatok
  s.drawCircle(px[IssCalc::TRACK - 1], py[IssCalc::TRACK - 1], 2, 0xF800);   // koniec

  int x, y;
  if (v.live) {                                                // skutočná poloha
    skyXY((float)v.look.az, (float)v.look.el, cx, cy, R, x, y);
    int pr = 4 + (ms / 120) % 6;
    s.drawCircle(x, y, pr, rgb(0, 120 - pr * 12, 60));
    issIcon(s, x, y, v.look.sunlit ? 0xFFFF : 0x8410);
    return;
  }
  // náhľad: ISS preletí dráhu každé 4 s, so stopou
  float f = (ms % 4000) / 3200.0f;
  if (f > 1) return;                                           // krátka pauza
  float idx = f * (IssCalc::TRACK - 1);
  int i0 = (int)idx;
  if (i0 >= IssCalc::TRACK - 1) i0 = IssCalc::TRACK - 2;
  float fr = idx - i0;
  x = px[i0] + (int)lroundf((px[i0 + 1] - px[i0]) * fr);
  y = py[i0] + (int)lroundf((py[i0 + 1] - py[i0]) * fr);
  for (int k = 1; k <= 4; k++) {                               // stopa
    float g2 = idx - k * 0.35f;
    if (g2 < 0) break;
    int j = (int)g2;
    float q = g2 - j;
    int tx = px[j] + (int)lroundf((px[j + 1] - px[j]) * q);
    int ty = py[j] + (int)lroundf((py[j + 1] - py[j]) * q);
    s.fillCircle(tx, ty, 1, rgb(200 - k * 40, 160 - k * 30, 40));
  }
  issIcon(s, x, y, 0xFFFF);
}

}
