#include "weather_icons.h"
#include <math.h>

namespace {
  constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
  }

  const uint16_t SUN_CORE  = rgb(255, 200, 40);
  const uint16_t SUN_LIGHT = rgb(255, 232, 120);
  const uint16_t SUN_RAY   = rgb(255, 150, 20);
  const uint16_t MOON      = rgb(240, 232, 180);
  const uint16_t DROP      = rgb(80, 160, 255);
  const uint16_t DROP_LT   = rgb(150, 205, 255);
  const uint16_t FLAKE     = rgb(235, 245, 255);
  const uint16_t BOLT      = rgb(255, 230, 60);

  // Pseudo-náhodné číslo 0..1 pre i-tu kvapku / vločku (vždy rovnaké)
  float rnd(int i, int salt) {
    uint32_t h = (uint32_t)(i * 2654435761u) ^ (uint32_t)(salt * 40503u);
    h ^= h >> 13; h *= 0x5bd1e995; h ^= h >> 15;
    return (h & 0xFFFF) / 65535.0f;
  }

  // Slnko s pomaly sa otáčajúcimi a "dýchajúcimi" lúčmi
  void sun(Adafruit_GFX& g, float cx, float cy, float r, uint32_t t) {
    const int N = 10;
    float rot = t * 0.00035f;
    float halfW = 0.17f;                          // polovičná šírka lúča (rad)
    for (int i = 0; i < N; i++) {
      float a = rot + i * (2 * M_PI / N);
      float len = r * (1.55f + 0.12f * sinf(t * 0.004f + i * 1.7f));
      float r0 = r * 1.18f;
      g.fillTriangle(cx + cosf(a - halfW) * r0, cy + sinf(a - halfW) * r0,
                     cx + cosf(a + halfW) * r0, cy + sinf(a + halfW) * r0,
                     cx + cosf(a) * len,        cy + sinf(a) * len, SUN_RAY);
    }
    float pulse = 1.0f + 0.03f * sinf(t * 0.003f);
    g.fillCircle(cx, cy, r * pulse, SUN_CORE);
    g.fillCircle(cx - r * 0.22f, cy - r * 0.22f, r * 0.55f, SUN_LIGHT);
  }

  // Kosáčik mesiaca a blikajúce hviezdy
  void moon(Adafruit_GFX& g, float cx, float cy, float r, uint32_t t, uint16_t bg,
            bool stars, float span) {
    g.fillCircle(cx, cy, r, MOON);
    g.fillCircle(cx + r * 0.5f, cy - r * 0.32f, r * 0.82f, bg);
    if (!stars) return;
    static const float pos[][2] = { {-0.9f,-0.55f}, {0.75f,-0.75f}, {0.95f,0.15f},
                                    {-0.35f,-0.95f}, {0.3f,0.7f}, {-0.95f,0.45f} };
    for (int i = 0; i < 6; i++) {
      float b = 0.5f + 0.5f * sinf(t * 0.003f + i * 2.1f);
      uint8_t v = 90 + (uint8_t)(165 * b);
      uint16_t c = rgb(v, v, (uint8_t)min(255, v + 30));
      int x = cx + pos[i][0] * span, y = cy + pos[i][1] * span;
      int s = b > 0.7f ? 2 : 1;
      g.drawFastHLine(x - s, y, 2 * s + 1, c);
      g.drawFastVLine(x, y - s, 2 * s + 1, c);
    }
  }

  // Oblak: tri "bubliny" + zaoblená spodná časť, s tmavším okrajom.
  // (cx, cy) = stred, w = šírka
  void cloudShape(Adafruit_GFX& g, float cx, float cy, float w, float grow, uint16_t c) {
    g.fillCircle(cx - w * 0.24f, cy + w * 0.02f, w * 0.20f + grow, c);
    g.fillCircle(cx + w * 0.02f, cy - w * 0.10f, w * 0.27f + grow, c);
    g.fillCircle(cx + w * 0.27f, cy + w * 0.04f, w * 0.17f + grow, c);
    float h = w * 0.26f;
    g.fillRoundRect(cx - w * 0.46f - grow, cy + w * 0.0f - grow, w * 0.92f + 2 * grow,
                    h + 2 * grow, h / 2 + grow, c);
  }

  void cloud(Adafruit_GFX& g, float cx, float cy, float w, uint16_t body, uint16_t edge) {
    float e = max(1.0f, w * 0.03f);
    cloudShape(g, cx, cy, w, e, edge);
    cloudShape(g, cx, cy, w, 0, body);
  }

  // Padajúce kvapky v obdĺžniku (x0..x0+w, y0..y0+h)
  void rain(Adafruit_GFX& g, float x0, float y0, float w, float h, int n,
            float speed, float len, uint32_t t) {
    for (int i = 0; i < n; i++) {
      float x = x0 + h * 0.08f + (i + 0.2f + 0.6f * rnd(i, 1)) * w / n;
      float sp = speed * (0.8f + 0.4f * rnd(i, 2));
      float y = fmodf(rnd(i, 3) * h + t * sp, h);
      float dx = len * 0.15f;
      float yy = y0 + y;
      float xx = x - y * 0.15f;                // padá mierne šikmo
      uint16_t c = (i & 1) ? DROP : DROP_LT;
      g.drawLine(xx, yy, xx - dx, yy + len, c);
      if (len > 4) g.drawLine(xx + 1, yy, xx + 1 - dx, yy + len, c);
    }
  }

  // Vločky padajú pomaly a pohupujú sa do strán
  void snow(Adafruit_GFX& g, float x0, float y0, float w, float h, int n,
            float speed, float s, uint32_t t) {
    for (int i = 0; i < n; i++) {
      float sp = speed * (0.7f + 0.6f * rnd(i, 5));
      float y = fmodf(rnd(i, 6) * h + t * sp, h);
      float x = x0 + (i + 0.2f + 0.6f * rnd(i, 4)) * w / n + sinf(t * 0.002f + i * 1.3f) * s * 1.5f;
      int yy = y0 + y, xx = x;
      int a = max(1, (int)s);
      g.drawFastHLine(xx - a, yy, 2 * a + 1, FLAKE);
      g.drawFastVLine(xx, yy - a, 2 * a + 1, FLAKE);
      if (a >= 2) {
        int d = a - 1;
        g.drawLine(xx - d, yy - d, xx + d, yy + d, FLAKE);
        g.drawLine(xx - d, yy + d, xx + d, yy - d, FLAKE);
      }
    }
  }

  void bolt(Adafruit_GFX& g, float cx, float cy, float s) {
    // blesk z dvoch trojuholníkov
    g.fillTriangle(cx + 0.10f * s, cy - 0.30f * s, cx - 0.16f * s, cy + 0.05f * s,
                   cx + 0.04f * s, cy + 0.05f * s, BOLT);
    g.fillTriangle(cx - 0.04f * s, cy - 0.02f * s, cx + 0.16f * s, cy - 0.02f * s,
                   cx - 0.10f * s, cy + 0.36f * s, BOLT);
  }

  void fog(Adafruit_GFX& g, float cx, float cy, float w, uint32_t t) {
    for (int i = 0; i < 4; i++) {
      float off = sinf(t * 0.0012f + i * 1.4f) * w * 0.08f;
      float lw = w * (0.70f - 0.08f * (i & 1));
      float y = cy + (i - 1.5f) * w * 0.15f;
      uint8_t v = 150 + i * 20;
      int h = max(2, (int)(w * 0.05f));
      g.fillRoundRect(cx - lw / 2 + off, y, lw, h, h / 2, rgb(v, v, v + 10 > 255 ? 255 : v + 10));
    }
  }
}

namespace WeatherIcons {

void draw(Adafruit_GFX& g, int code, bool isDay, int cx, int cy, int S,
          uint32_t t, uint16_t bg) {
  const float s = S;
  float drift = sinf(t * 0.0007f) * s * 0.04f;      // pomalý pohyb oblakov

  const uint16_t CL_WHITE = rgb(235, 240, 248), CL_WHITE_E = rgb(140, 150, 170);
  const uint16_t CL_GRAY  = rgb(165, 172, 185), CL_GRAY_E  = rgb(95, 100, 115);
  const uint16_t CL_DARK  = rgb(105, 110, 125), CL_DARK_E  = rgb(60, 62, 75);

  auto skyBody = [&](float x, float y, float r) {      // slnko alebo mesiac
    if (isDay) sun(g, x, y, r, t);
    else       moon(g, x, y, r * 1.1f, t, bg, false, 0);
  };

  switch (code) {
    case 0:                                           // jasno
      if (isDay) sun(g, cx, cy, s * 0.24f, t);
      else       moon(g, cx, cy, s * 0.28f, t, bg, true, s * 0.45f);
      break;

    case 1: case 2:                                   // polojasno
      skyBody(cx - s * 0.14f, cy - s * 0.14f, s * (code == 1 ? 0.21f : 0.18f));
      cloud(g, cx + s * 0.10f + drift, cy + s * 0.12f, s * (code == 1 ? 0.55f : 0.68f),
            CL_WHITE, CL_WHITE_E);
      break;

    case 3:                                           // zamračené
      cloud(g, cx - s * 0.14f - drift, cy - s * 0.10f, s * 0.60f, CL_GRAY, CL_GRAY_E);
      cloud(g, cx + s * 0.10f + drift, cy + s * 0.10f, s * 0.75f, CL_WHITE, CL_WHITE_E);
      break;

    case 45: case 48:                                 // hmla
      cloud(g, cx + drift, cy - s * 0.18f, s * 0.62f, CL_GRAY, CL_GRAY_E);
      fog(g, cx, cy + s * 0.18f, s, t);
      break;

    case 51: case 53: case 55:                        // mrholenie
    case 61: case 63: case 65:                        // dážď
    case 80: case 81: case 82: {                      // prehánky
      bool heavy = code == 65 || code == 82 || code == 55;
      bool drizzle = code <= 55;
      if (code >= 80) skyBody(cx - s * 0.20f, cy - s * 0.24f, s * 0.15f);
      int n = drizzle ? 8 : heavy ? 18 : 13;
      rain(g, cx - s * 0.34f, cy - s * 0.02f, s * 0.68f, s * 0.46f, n,
           drizzle ? 0.035f : 0.07f, drizzle ? s * 0.05f : s * 0.10f, t);
      cloud(g, cx + drift, cy - s * 0.16f, s * 0.78f,
            heavy ? CL_DARK : CL_GRAY, heavy ? CL_DARK_E : CL_GRAY_E);
      break;
    }

    case 56: case 57: case 66: case 67:               // mrznúci dážď
      rain(g, cx - s * 0.34f, cy - s * 0.02f, s * 0.68f, s * 0.46f, 8, 0.06f, s * 0.08f, t);
      snow(g, cx - s * 0.34f, cy - s * 0.02f, s * 0.68f, s * 0.46f, 6, 0.02f, s * 0.035f, t);
      cloud(g, cx + drift, cy - s * 0.16f, s * 0.78f, CL_GRAY, CL_GRAY_E);
      break;

    case 71: case 73: case 75: case 77:               // sneženie
    case 85: case 86: {
      int n = code == 75 || code == 86 ? 16 : code == 71 ? 8 : 12;
      snow(g, cx - s * 0.36f, cy - s * 0.04f, s * 0.72f, s * 0.50f, n, 0.018f, s * 0.035f, t);
      cloud(g, cx + drift, cy - s * 0.16f, s * 0.78f, CL_WHITE, CL_WHITE_E);
      break;
    }

    case 95: case 96: case 99: {                      // búrka
      uint32_t ph = t % 3200;
      bool flash = t != 0 && (ph < 90 || (ph > 180 && ph < 260));
      rain(g, cx - s * 0.34f, cy - s * 0.02f, s * 0.68f, s * 0.46f, 12, 0.08f, s * 0.10f, t);
      if (flash || t == 0) bolt(g, cx + s * 0.02f, cy + s * 0.20f, s * 0.75f);
      cloud(g, cx + drift, cy - s * 0.16f, s * 0.80f,
            flash ? rgb(170, 170, 190) : CL_DARK, CL_DARK_E);
      break;
    }

    default:
      cloud(g, cx + drift, cy, s * 0.7f, CL_GRAY, CL_GRAY_E);
      break;
  }
}

}
