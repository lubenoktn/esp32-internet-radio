#include "saver_screen.h"
#include "weather_icons.h"
#include "weather_screen.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

namespace SaverScreen {
  // Pošle riadky y0..y0+rows z buf na displej (nastaví display_ui – rýchly zápis)
  void (*push)(GFXcanvas16& buf, int y0, int rows) = nullptr;
}

namespace {
  using namespace SaverScreen;

  constexpr uint16_t rgb(int r, int g, int b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
  }
  inline uint16_t gray(int v) { v = v < 0 ? 0 : v > 255 ? 255 : v; return rgb(v, v, v); }
  inline uint16_t mix(int r1, int g1, int b1, int r2, int g2, int b2, float t) {
    return rgb(r1 + (r2 - r1) * t, g1 + (g2 - g1) * t, b1 + (b2 - b1) * t);
  }

  // jednoduchý generátor náhodných čísel (nezávislý od WiFi / esp_random)
  uint32_t seed = 12345;
  uint32_t rnd() { seed = seed * 1664525u + 1013904223u; return seed >> 8; }
  float frand(float a, float b) { return a + (b - a) * (rnd() & 0xFFFF) / 65535.0f; }

  Kind     curKind = NONE;
  int      W = 240, H = 240;
  uint32_t lastFrame = 0;
  int      shownMin = -1, shownSec = -1;
  int      shownTemp = 9999;
  bool     shownHasTemp = false;

  void printAt(Adafruit_GFX& g, int x, int y, uint8_t size, uint16_t c, const char* s) {
    g.setTextWrap(false);
    g.setTextSize(size);
    g.setTextColor(c);
    g.setCursor(x, y);
    g.print(s);
  }
  int textW(const char* s, uint8_t size) { return (int)strlen(s) * 6 * size; }
  void printC(Adafruit_GFX& g, int cx, int y, uint8_t size, uint16_t c, const char* s) {
    printAt(g, cx - textW(s, size) / 2, y, size, c, s);
  }
  // teplota so stupňom, vycentrovaná
  void tempC(Adafruit_GFX& g, int cx, int y, uint8_t size, int t, uint16_t c) {
    int w = WeatherScreen::printTemp(g, 0, 0, size, t, c, false) + 6 * size;
    int x = cx - w / 2;
    x += WeatherScreen::printTemp(g, x, y, size, t, c);
    printAt(g, x, y, size, c, "C");
  }

  uint16_t* pix(GFXcanvas16& b) { return b.getBuffer(); }

  // obnoví pixel na displeji z pozadia
  inline void restore(Adafruit_GFX& tft, GFXcanvas16& b, int x, int y) {
    if (x < 0 || y < 0 || x >= W || y >= H) return;
    tft.writePixel(x, y, pix(b)[y * W + x]);
  }

  // ======================= SNEH =======================
  const int MAXF = 110;
  struct Flake { float x, y, vy, ph, amp; uint8_t sz; uint16_t col; int16_t px, py; };
  Flake    fl[MAXF];
  int      nFlakes = 0;
  uint8_t  ground[320];          // výška snehu pri zemi (px)
  const int GROUND0 = 7;
  uint32_t lastMelt = 0;

  uint16_t snowSky(int y) { return mix(4, 10, 34, 26, 44, 82, (float)y / 240); }

  struct Tree { int cx, base, h, w; };
  const Tree trees[] = { { 30, 236, 74, 44 }, { 208, 236, 96, 54 }, { 172, 236, 52, 32 } };

  // je bod (x, y) v ihličnane? (3 poschodia)
  bool inTree(const Tree& t, int x, int y) {
    int top = t.base - t.h;
    if (y < top || y > t.base) return false;
    int dx = abs(x - t.cx);
    if (y > t.base - t.h / 10) return dx <= 2;            // kmeň
    float rel = (float)(y - top) / (t.h * 0.9f);
    if (rel > 1) rel = 1;
    int tier = (int)(rel * 3);
    if (tier > 2) tier = 2;
    float f = rel * 3 - tier;
    float half = t.w / 2.0f * (0.45f + 0.275f * tier) * (0.3f + 0.7f * f);
    return dx <= half;
  }

  uint16_t snowScene(int x, int y) {
    for (const Tree& t : trees) {
      if (inTree(t, x, y)) {
        if (!inTree(t, x, y - 2)) return rgb(200, 214, 235);      // sneh na vetvách
        return rgb(12, 44, 34);
      }
    }
    return snowSky(y);
  }

  void snowSpawn(Flake& f, bool anywhere) {
    float depth = frand(0, 1);                    // 0 ďaleko, 1 blízko
    f.sz = depth > 0.82f ? 3 : depth > 0.45f ? 2 : 1;
    f.vy = 0.45f + depth * 1.5f;
    f.x = frand(0, W);
    f.y = anywhere ? frand(0, H - 20) : -frand(2, 40);
    f.ph = frand(0, 6.28f);
    f.amp = 0.25f + depth * 0.5f;
    int v = 150 + depth * 105;
    f.col = rgb(v - 10, v - 4, v);
    f.px = f.py = -100;
  }

  void drawSnowText(Adafruit_GFX& g, const Info& in) {
    char t[8];
    if (in.timeOk) snprintf(t, sizeof(t), "%d:%02d", in.hh, in.mm);
    else strcpy(t, "--:--");
    printC(g, W / 2 + 2, 42, 6, rgb(10, 20, 50), t);          // tieň
    printC(g, W / 2, 40, 6, 0xFFFF, t);
    printC(g, W / 2, 94, 2, rgb(190, 210, 240), in.weekday);
    printC(g, W / 2, 114, 2, rgb(190, 210, 240), in.date);
    if (in.hasTemp) tempC(g, W / 2, 140, 2, in.temp, rgb(140, 200, 255));
  }

  // nakreslí pozadie oblasti textu do buf a pošle ho na displej
  void snowTextRefresh(Adafruit_GFX& tft, GFXcanvas16& b, const Info& in, bool sendNow) {
    const int y0 = 36, y1 = 160;
    uint16_t* p = pix(b);
    for (int y = y0; y < y1; y++)
      for (int x = 0; x < W; x++) p[y * W + x] = snowScene(x, y);
    drawSnowText(b, in);
    if (sendNow && push) push(b, y0, y1 - y0);
    for (int i = 0; i < nFlakes; i++)            // vločky v tejto oblasti nakresli znova
      if (fl[i].py >= y0 - 3 && fl[i].py < y1) fl[i].px = fl[i].py = -100;
  }

  void snowStart(Adafruit_GFX& tft, GFXcanvas16& b, const Info& in) {
    uint16_t* p = pix(b);
    for (int x = 0; x < W; x++) ground[x] = GROUND0 + (int)(2.5f * sinf(x * 0.05f) + 1.5f * sinf(x * 0.13f + 1));
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++)
        p[y * W + x] = (H - y <= ground[x]) ? rgb(225, 232, 245) : snowScene(x, y);
    drawSnowText(b, in);
    nFlakes = in.snow >= 3 ? MAXF : in.snow == 1 ? 40 : 75;
    for (int i = 0; i < nFlakes; i++) snowSpawn(fl[i], true);
    if (push) push(b, 0, H);
  }

  void snowLand(Adafruit_GFX& tft, GFXcanvas16& b, int x) {
    if (x < 0 || x >= W) return;
    // sneh sa zosype k nižšiemu susedovi
    for (int k = 0; k < 3; k++) {
      if (x > 0 && ground[x - 1] + 1 < ground[x]) x--;
      else if (x < W - 1 && ground[x + 1] + 1 < ground[x]) x++;
    }
    if (ground[x] >= 60) return;
    ground[x]++;
    int y = H - ground[x];
    uint16_t c = rgb(225, 232, 245);
    pix(b)[y * W + x] = c;
    tft.writePixel(x, y, c);
  }

  void snowMelt(Adafruit_GFX& tft, GFXcanvas16& b) {
    int sum = 0;
    for (int x = 0; x < W; x++) sum += ground[x];
    if (sum / W < 26) return;                  // veľa snehu – trochu sa roztopí
    for (int x = 0; x < W; x++) {
      if (ground[x] <= GROUND0) continue;
      int y = H - ground[x];
      uint16_t c = snowScene(x, y);
      pix(b)[y * W + x] = c;
      tft.writePixel(x, y, c);
      ground[x]--;
    }
  }

  void snowFrame(Adafruit_GFX& tft, GFXcanvas16& b, uint32_t ms) {
    float t = ms * 0.001f;
    float wind = 0.35f * sinf(t * 0.11f);
    tft.startWrite();
    for (int i = 0; i < nFlakes; i++) {
      Flake& f = fl[i];
      // zmaž starú polohu (obnov pozadie)
      if (f.px > -50)
        for (int dy = 0; dy < f.sz; dy++)
          for (int dx = 0; dx < f.sz; dx++) restore(tft, b, f.px + dx, f.py + dy);
      f.y += f.vy;
      f.x += wind * f.vy + f.amp * sinf(t * 1.3f + f.ph) * 0.6f;
      if (f.x < -3) f.x += W + 3;
      if (f.x > W) f.x -= W + 3;
      int xi = (int)f.x, yi = (int)f.y;
      int gx = xi < 0 ? 0 : xi >= W ? W - 1 : xi;
      if (yi + f.sz >= H - ground[gx]) {          // dopadla
        if (f.sz >= 2 || (rnd() & 1)) snowLand(tft, b, gx);
        snowSpawn(f, false);
        continue;
      }
      f.px = xi;
      f.py = yi;
      if (yi + f.sz <= 0) continue;
      for (int dy = 0; dy < f.sz; dy++)
        for (int dx = 0; dx < f.sz; dx++) {
          if (f.sz == 3 && (dx != 1 && dy != 1)) continue;   // veľká vločka = krížik
          int x = xi + dx, y = yi + dy;
          if (x >= 0 && y >= 0 && x < W && y < H) tft.writePixel(x, y, f.col);
        }
    }
    if (ms - lastMelt > 1500) { lastMelt = ms; snowMelt(tft, b); }
    tft.endWrite();
  }

  // ======================= HVIEZDY =======================
  const int MAXS = 110;
  struct Star { uint8_t x, y, base, sz; float sp, ph; uint8_t tint; };
  Star     st[MAXS];
  int      nStars = 0;
  const int TRAIL = 46;
  struct Pt { int16_t x, y; };
  Pt       trail[TRAIL];
  int      nTrail = 0;
  float    shX = 0, shY = 0, shDx = 0, shDy = 0;
  int      shLeft = 0;                        // zostávajúce snímky letiaceho meteoru
  uint32_t nextShoot = 0;
  const int MOON_X = 186, MOON_Y = 50, MOON_R = 20;

  uint16_t nightSky(int y) { return mix(0, 2, 12, 14, 22, 58, (float)y / 240); }
  int hillY(int x) {
    return H - 34 - (int)(9 * sinf(x * 0.027f + 0.6f) + 6 * sinf(x * 0.071f + 2.0f));
  }

  uint16_t starScene(int x, int y, float elong) {
    if (y >= hillY(x)) {                         // kopce
      float k = (float)(y - hillY(x)) / 40;
      return mix(6, 12, 26, 2, 4, 10, k > 1 ? 1 : k);
    }
    int dx = x - MOON_X, dy = y - MOON_Y;
    int d2 = dx * dx + dy * dy;
    if (d2 <= MOON_R * MOON_R) {
      float w = sqrtf((float)(MOON_R * MOON_R - dy * dy));
      float e = elong * (float)M_PI / 180;
      bool lit = elong <= 180 ? dx > w * cosf(e) : dx < -w * cosf(2 * (float)M_PI - e);
      if (!lit) return rgb(34, 36, 48);              // zemský svit
      // krátery
      int c1 = (dx + 6) * (dx + 6) + (dy + 5) * (dy + 5);
      int c2 = (dx - 7) * (dx - 7) + (dy - 6) * (dy - 6);
      int c3 = (dx - 2) * (dx - 2) + (dy + 10) * (dy + 10);
      if (c1 < 30 || c2 < 20 || c3 < 9) return rgb(200, 196, 170);
      return rgb(242, 236, 205);
    }
    if (d2 <= (MOON_R + 8) * (MOON_R + 8)) {        // jemná žiara
      float k = (sqrtf((float)d2) - MOON_R) / 8;
      uint16_t s = nightSky(y);
      (void)s;
      return mix(40, 44, 70, 0 + 14 * y / 240, 2 + 20 * y / 240, 12 + 46 * y / 240, k);
    }
    return nightSky(y);
  }

  void drawStarText(Adafruit_GFX& g, const Info& in) {
    char t[8];
    if (in.timeOk) snprintf(t, sizeof(t), "%d:%02d", in.hh, in.mm);
    else strcpy(t, "--:--");
    printC(g, W / 2, 112, 6, rgb(235, 235, 255), t);
    char d[40];
    snprintf(d, sizeof(d), "%s %s", in.weekday, in.date);
    printC(g, W / 2, 166, 1, rgb(150, 160, 200), d);
    if (in.hasTemp) tempC(g, 40, 18, 2, in.temp, rgb(150, 160, 200));
  }

  void starTextRefresh(Adafruit_GFX& tft, GFXcanvas16& b, const Info& in, bool sendNow) {
    uint16_t* p = pix(b);
    for (int y = 10; y < 180; y++)
      for (int x = 0; x < W; x++)
        if (y >= 106 || (x < 110 && y < 40)) p[y * W + x] = starScene(x, y, in.moonElong);
    drawStarText(b, in);
    if (sendNow && push) { push(b, 10, 30); push(b, 106, 74); }
  }

  void starStart(Adafruit_GFX& tft, GFXcanvas16& b, const Info& in, uint32_t ms) {
    uint16_t* p = pix(b);
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) p[y * W + x] = starScene(x, y, in.moonElong);
    drawStarText(b, in);
    nStars = 0;
    for (int tries = 0; tries < 2000 && nStars < MAXS; tries++) {
      int x = rnd() % W, y = rnd() % (H - 40);
      if (p[y * W + x] != nightSky(y)) continue;               // nie na texte, Mesiaci, kopci
      if (y > 104 && y < 180 && x > 20 && x < 220) continue;   // okolie hodín
      int dx = x - MOON_X, dy = y - MOON_Y;
      if (dx * dx + dy * dy < 34 * 34) continue;
      Star& s = st[nStars++];
      s.x = x; s.y = y;
      float r = frand(0, 1);
      s.base = 70 + r * r * 185;
      s.sz = s.base > 220 ? 2 : 1;
      s.sp = frand(0.8f, 3.5f);
      s.ph = frand(0, 6.28f);
      s.tint = rnd() % 4;
    }
    nTrail = 0;
    shLeft = 0;
    nextShoot = ms + 2500;
    if (push) push(b, 0, H);
  }

  uint16_t starCol(const Star& s, int v) {
    switch (s.tint) {
      case 0:  return rgb(v * 0.8f, v * 0.88f, v);       // modrastá
      case 1:  return rgb(v, v * 0.92f, v * 0.75f);      // žltkastá
      default: return gray(v);
    }
  }

  void starFrame(Adafruit_GFX& tft, GFXcanvas16& b, uint32_t ms) {
    float t = ms * 0.001f;
    uint16_t* p = pix(b);
    tft.startWrite();
    // meteor: posuň, starý chvost obnov
    if (!shLeft && ms > nextShoot) {
      shLeft = 26;
      shX = frand(60, 220);
      shY = frand(6, 50);
      float dir = (rnd() & 1) ? 1 : -1;
      if (shX > 170) dir = -1;
      shDx = dir * frand(4.5f, 6.5f);
      shDy = frand(1.8f, 3.2f);
    }
    if (shLeft || nTrail) {
      for (int i = 0; i < nTrail; i++) restore(tft, b, trail[i].x, trail[i].y);
      if (shLeft) {
        shLeft--;
        int steps = (int)(fabsf(shDx) + 0.5f);
        for (int k = 0; k < steps; k++) {          // bod po bode (súvislá čiara)
          shX += shDx / steps;
          shY += shDy / steps;
          if (nTrail == TRAIL) { memmove(trail, trail + 1, sizeof(Pt) * (TRAIL - 1)); nTrail--; }
          trail[nTrail++] = { (int16_t)shX, (int16_t)shY };
        }
        if (!shLeft) nextShoot = ms + 5000 + rnd() % 9000;
      } else {                                        // dohasína
        int cut = nTrail > 8 ? 8 : nTrail;
        memmove(trail, trail + cut, sizeof(Pt) * (nTrail - cut));
        nTrail -= cut;
      }
    }
    // hviezdy blikajú
    for (int i = 0; i < nStars; i++) {
      const Star& s = st[i];
      float tw = 0.72f + 0.28f * sinf(t * s.sp + s.ph) * sinf(t * s.sp * 0.37f + s.ph * 2);
      uint16_t c = starCol(s, (int)(s.base * tw));
      tft.writePixel(s.x, s.y, c);
      if (s.sz == 2) {                                // jasná hviezda = malý krížik
        uint16_t c2 = starCol(s, (int)(s.base * tw * 0.45f));
        tft.writePixel(s.x - 1, s.y, c2); tft.writePixel(s.x + 1, s.y, c2);
        tft.writePixel(s.x, s.y - 1, c2); tft.writePixel(s.x, s.y + 1, c2);
      }
    }
    // chvost meteoru (hlava najjasnejšia), nie cez Mesiac a kopce
    for (int i = 0; i < nTrail; i++) {
      int x = trail[i].x, y = trail[i].y;
      if (x < 0 || y < 0 || x >= W || y >= H) continue;
      if (p[y * W + x] != nightSky(y)) continue;
      float k = (float)(i + 1) / nTrail;
      int v = 255 * k * k;
      tft.writePixel(x, y, rgb(v, v, v * 0.9f + 25));
    }
    tft.endWrite();
  }

  // ======================= ANALÓGOVÉ HODINY =======================
  void hand(Adafruit_GFX& g, float cx, float cy, float ang, float len, float tail,
            float w0, float w1, uint16_t c) {
    float s = sinf(ang), co = -cosf(ang);          // 0 = hore, v smere hodín
    float px = -co, py = s;                        // kolmica
    float bx = cx - s * tail, by = cy - co * tail;
    float tx = cx + s * len, ty = cy + co * len;
    float x1 = bx + px * w0, y1 = by + py * w0, x2 = bx - px * w0, y2 = by - py * w0;
    float x3 = tx + px * w1, y3 = ty + py * w1, x4 = tx - px * w1, y4 = ty - py * w1;
    g.fillTriangle(x1, y1, x2, y2, x3, y3, c);
    g.fillTriangle(x2, y2, x3, y3, x4, y4, c);
  }

  void analogDraw(Adafruit_GFX& tft, GFXcanvas16& b, const Info& in) {
    b.fillScreen(0);
    const int cx = W / 2, cy = H / 2, R = 116;
    b.fillCircle(cx, cy, R, rgb(28, 30, 38));
    b.drawCircle(cx, cy, R, rgb(255, 160, 30));
    b.drawCircle(cx, cy, R - 1, rgb(140, 90, 20));
    for (int i = 0; i < 60; i++) {
      float a = i * (float)M_PI / 30;
      float s = sinf(a), c = -cosf(a);
      if (i % 5) {
        b.drawLine(cx + s * (R - 9), cy + c * (R - 9), cx + s * (R - 5), cy + c * (R - 5),
                   rgb(110, 110, 120));
      } else {
        hand(b, cx, cy, a, R - 5, -(R - 20), 2.2f, 2.2f, i % 15 ? rgb(220, 220, 230)
                                                              : rgb(255, 160, 30));
      }
    }
    // čísla 12, 3, 6, 9
    printC(b, cx, cy - R + 26, 2, rgb(200, 200, 210), "12");
    printAt(b, cx + R - 40, cy - 7, 2, rgb(200, 200, 210), "3");
    printC(b, cx, cy + R - 40, 2, rgb(200, 200, 210), "6");
    printAt(b, cx - R + 28, cy - 7, 2, rgb(200, 200, 210), "9");
    // dátum a teplota na ciferníku
    printC(b, cx, cy + 28, 1, rgb(150, 150, 165), in.weekday);
    printC(b, cx, cy + 40, 2, rgb(255, 160, 30), in.date);
    if (in.hasTemp) tempC(b, cx, cy - 46, 2, in.temp, rgb(120, 190, 255));
    if (in.timeOk) {
      float sec = in.ss, min = in.mm + sec / 60, hr = (in.hh % 12) + min / 60;
      hand(b, cx, cy, hr * (float)M_PI / 6, 56, 12, 5, 2.5f, rgb(235, 235, 240));
      hand(b, cx, cy, min * (float)M_PI / 30, 88, 14, 4, 1.8f, rgb(235, 235, 240));
      hand(b, cx, cy, sec * (float)M_PI / 30, 96, 22, 1.2f, 0.8f, rgb(255, 120, 20));
      b.fillCircle(cx, cy, 6, rgb(255, 120, 20));
      b.fillCircle(cx, cy, 2, rgb(28, 30, 38));
    }
    if (push) push(b, 0, H);
  }

  // ======================= NOČNÉ HODINY =======================
  const uint16_t N_ON  = rgb(255, 140, 20);   // jantárová – v tme príjemná
  const uint16_t N_OFF = rgb(14, 9, 4);       // zhasnuté segmenty (len tušiť)
  const uint16_t N_DIM = rgb(150, 95, 30);
  const int DW = 46, DH = 98, ST = 10, DY = 58;
  const int DX[4] = { 6, 58, 128, 180 };
  int  nDig[4] = { -2, -2, -2, -2 };
  char nDate[48] = "";

  void hseg(Adafruit_GFX& g, int x, int y, int len, uint16_t c) {
    int h = ST / 2;
    g.fillRect(x + h, y, len - 2 * h, ST, c);
    g.fillTriangle(x, y + h, x + h, y, x + h, y + ST - 1, c);
    g.fillTriangle(x + len - 1, y + h, x + len - 1 - h, y, x + len - 1 - h, y + ST - 1, c);
  }
  void vseg(Adafruit_GFX& g, int x, int y, int len, uint16_t c) {
    int h = ST / 2;
    g.fillRect(x, y + h, ST, len - 2 * h, c);
    g.fillTriangle(x + h, y, x, y + h, x + ST - 1, y + h, c);
    g.fillTriangle(x + h, y + len - 1, x, y + len - 1 - h, x + ST - 1, y + len - 1 - h, c);
  }

  // d = 0..9, -1 = prázdna (prvá číslica pred 10:00)
  void digit(Adafruit_GFX& g, int x, int y, int d) {
    static const uint8_t SEG[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
    uint8_t m = d >= 0 ? SEG[d] : 0;
    const int G = 2, half = DH / 2, hl = DW - ST - 2 * G, vl = half - ST / 2 - 2 * G;
    auto col = [&](int bit) { return (m >> bit) & 1 ? N_ON : N_OFF; };
    hseg(g, x + ST / 2 + G, y, hl, col(0));                       // a
    vseg(g, x + DW - ST, y + ST / 2 + G, vl, col(1));             // b
    vseg(g, x + DW - ST, y + half + G, vl, col(2));               // c
    hseg(g, x + ST / 2 + G, y + DH - ST, hl, col(3));             // d
    vseg(g, x, y + half + G, vl, col(4));                         // e
    vseg(g, x, y + ST / 2 + G, vl, col(5));                       // f
    hseg(g, x + ST / 2 + G, y + half - ST / 2, hl, col(6));       // g
  }

  void nightInfo(Adafruit_GFX& g, const Info& in) {
    char d[48];
    snprintf(d, sizeof(d), "%s %s", in.weekday, in.date);
    if (!strcmp(d, nDate) && in.hasTemp == shownHasTemp && in.temp == shownTemp) return;
    strcpy(nDate, d);
    shownHasTemp = in.hasTemp;
    shownTemp = in.temp;
    g.fillRect(0, 14, W, 22, 0);
    printC(g, W / 2, 18, 2, N_DIM, d);
    g.fillRect(0, 172, W, 50, 0);
    if (in.hasTemp) {
      WeatherIcons::draw(g, in.wcode, in.isDay, W / 2 - 34, 194, 34, 0, 0);
      WeatherScreen::printTemp(g, W / 2 - 8, 182, 3, in.temp, N_DIM);
    }
  }
}

namespace SaverScreen {

int snowLevel(int c) {
  switch (c) {
    case 71: case 77: case 85: return 1;
    case 73: return 2;
    case 75: case 86: return 3;
    default: return 0;
  }
}

Kind kind() { return curKind; }

void start(Adafruit_GFX& tft, GFXcanvas16& b, Kind k, const Info& in, uint32_t ms) {
  W = b.width() > 320 ? 320 : b.width();
  H = b.height();
  seed ^= ms * 2654435761u;
  curKind = k;
  lastFrame = 0;
  shownMin = in.timeOk ? in.mm : -1;
  shownSec = in.ss;
  shownTemp = in.temp;
  shownHasTemp = in.hasTemp;
  switch (k) {
    case SNOW:   snowStart(tft, b, in); break;
    case STARS:  starStart(tft, b, in, ms); break;
    case ANALOG_CLOCK: analogDraw(tft, b, in); break;
    default: break;
  }
}

void frame(Adafruit_GFX& tft, GFXcanvas16& b, const Info& in, uint32_t ms) {
  int fps = curKind == SNOW ? 20 : curKind == STARS ? 15 : 4;
  if (lastFrame && ms - lastFrame < 1000u / fps) return;
  lastFrame = ms;
  int minuteKey = in.timeOk ? in.hh * 60 + in.mm : -1;
  bool textChanged = minuteKey != shownMin || in.hasTemp != shownHasTemp || in.temp != shownTemp;
  switch (curKind) {
    case SNOW:
      if (textChanged) snowTextRefresh(tft, b, in, true);
      snowFrame(tft, b, ms);
      break;
    case STARS:
      if (textChanged) starTextRefresh(tft, b, in, true);
      starFrame(tft, b, ms);
      break;
    case ANALOG_CLOCK:
      if (in.ss != shownSec || textChanged) analogDraw(tft, b, in);
      break;
    default: break;
  }
  shownMin = minuteKey;
  shownSec = in.ss;
  shownTemp = in.temp;
  shownHasTemp = in.hasTemp;
}

void nightStart(Adafruit_GFX& tft, int w, int h, const Info& in) {
  W = w; H = h;
  curKind = NONE;
  tft.fillScreen(0);
  for (int i = 0; i < 4; i++) nDig[i] = -2;
  nDate[0] = 0;
  shownTemp = 9999;
  // dvojbodka
  tft.fillRect(W / 2 - 5, DY + 26, 10, 10, N_ON);
  tft.fillRect(W / 2 - 5, DY + DH - 36, 10, 10, N_ON);
  nightTick(tft, in);
}

void nightTick(Adafruit_GFX& tft, const Info& in) {
  int d[4] = { -1, -1, -1, -1 };
  if (in.timeOk) {
    d[0] = in.hh >= 10 ? in.hh / 10 : -1;
    d[1] = in.hh % 10;
    d[2] = in.mm / 10;
    d[3] = in.mm % 10;
  }
  for (int i = 0; i < 4; i++)
    if (d[i] != nDig[i]) { nDig[i] = d[i]; digit(tft, DX[i], DY, d[i]); }
  nightInfo(tft, in);
}

}
