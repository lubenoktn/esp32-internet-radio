#include "weather_screen.h"
#include "weather_icons.h"
#include "lcd_font.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include "i18n.h"

namespace {
  const uint16_t C_TEXT   = 0xFFFF;
  const uint16_t C_DIM    = 0x8410;
  const uint16_t C_ACCENT = 0xFD20;
  const uint16_t C_COLD   = 0x5D7F;   // modrá pre minimá
  const uint16_t C_LINE   = 0x2945;

  int roundT(float v) { return (int)lroundf(v); }

  // Deň v týždni z "RRRR-MM-DD" (0 = nedeľa)
  int weekday(const char* date) {
    int y, m, d;
    if (sscanf(date, "%d-%d-%d", &y, &m, &d) != 3) return -1;
    static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    if (m < 3) y -= 1;
    return (y + y / 4 - y / 100 + y / 400 + t[(m - 1) % 12] + d) % 7;
  }

  void printAt(Adafruit_GFX& g, int x, int y, uint8_t size, uint16_t c, const char* s) {
    g.setTextSize(size);
    g.setTextColor(c);
    g.setCursor(x, y);
    g.print(s);
  }

  void printCentered(Adafruit_GFX& g, int cx, int y, uint8_t size, uint16_t c, const char* s) {
    printAt(g, cx - (int)strlen(s) * 6 * size / 2, y, size, c, s);
  }

  // Zalomí text po slovách do riadkov s max. 'per' znakmi
  int wrap(const char* s, int per, char out[][24], int maxLines) {
    int n = 0;
    const char* p = s;
    while (*p && n < maxLines) {
      while (*p == ' ') p++;
      int len = strlen(p);
      if (len <= per) { strncpy(out[n], p, 23); out[n][23] = 0; n++; break; }
      int cut = per;
      while (cut > 0 && p[cut] != ' ') cut--;
      if (cut == 0) cut = per;
      int c = cut < 23 ? cut : 23;
      memcpy(out[n], p, c); out[n][c] = 0; n++;
      p += cut;
      if (n == maxLines && *p) return -1;          // nezmestí sa
    }
    return n;
  }

  // Čakacia animácia – krúžiace bodky
  void spinner(Adafruit_GFX& g, int cx, int cy, uint32_t t) {
    for (int i = 0; i < 8; i++) {
      float a = i * (float)M_PI / 4;
      int phase = (int)((t / 90) % 8);
      int k = (i - phase + 8) % 8;
      uint8_t v = 255 - k * 28;
      uint16_t c = ((v & 0xF8) << 8) | ((v & 0xFC) << 3) | (v >> 3);
      g.fillCircle(cx + cosf(a) * 18, cy + sinf(a) * 18, k == 0 ? 4 : 3, c);
    }
  }
}

namespace WeatherScreen {

int iconY(int top) { return top + 16; }

int printTemp(Adafruit_GFX& g, int x, int y, uint8_t size, int value,
              uint16_t color, bool draw) {
  char b[8];
  snprintf(b, sizeof(b), "%d", value);
  int w = strlen(b) * 6 * size;
  int r = size <= 1 ? 1 : size;                       // krúžok stupňa
  if (draw) {
    printAt(g, x, y, size, color, b);
    int ox = x + w + r, oy = y + r;
    g.drawCircle(ox, oy, r, color);
    if (size >= 3) g.drawCircle(ox, oy, r - 1, color);
  }
  return w + 2 * r + 2;
}

void drawStatic(Adafruit_GFX& g, int W, int top, const Weather::Data& d,
                const char* place, const char* desc, uint16_t bg) {
  printAt(g, 8, top + 6, 1, C_DIM, place);

  const int rx = ICON_X + ICON_W + 2;                 // pravý stĺpec
  const int rw = W - rx - 4;

  if (!d.valid) {
    printAt(g, rx, top + 50, 2, C_TEXT, LcdFont::tr(L("Načítavam", "Načítám", "Loading")));
    printAt(g, rx, top + 72, 2, C_TEXT, LcdFont::tr(L("počasie", "počasí", "weather")));
    printAt(g, rx, top + 100, 1, C_DIM, LcdFont::tr(L("(potrebná WiFi)", "(potřebná WiFi)", "(needs WiFi)")));
    return;
  }

  // Teplota veľkým písmom + "C"
  int tw = printTemp(g, rx, top + 22, 4, roundT(d.temp), C_TEXT);
  printAt(g, rx + tw, top + 22, 2, C_DIM, "C");

  // Popis počasia: 2 riadky veľkým písmom, inak malým
  char lines[3][24];
  int n = wrap(desc, rw / 12, lines, 2);
  if (n > 0) {
    for (int i = 0; i < n; i++) printAt(g, rx, top + 64 + i * 20, 2, C_ACCENT, lines[i]);
  } else {
    n = wrap(desc, rw / 6, lines, 3);
    if (n < 0) n = 3;
    for (int i = 0; i < n; i++) printAt(g, rx, top + 66 + i * 12, 1, C_ACCENT, lines[i]);
  }

  // Riadok s detailmi (3 stĺpce)
  const int dy = top + ICON_H + 22;
  const int col = W / 3;
  char b[16];
  printCentered(g, col / 2, dy, 1, C_DIM, L("Pocitovo", "Pocitově", "Feels like"));
  int fw = printTemp(g, 0, 0, 2, roundT(d.feels), C_TEXT, false);
  printTemp(g, col / 2 - fw / 2, dy + 11, 2, roundT(d.feels), C_TEXT);

  printCentered(g, col + col / 2, dy, 1, C_DIM, L("Vietor km/h", "Vítr km/h", "Wind km/h"));
  snprintf(b, sizeof(b), "%d", roundT(d.wind));
  printCentered(g, col + col / 2, dy + 11, 2, C_TEXT, b);

  printCentered(g, 2 * col + col / 2, dy, 1, C_DIM, LcdFont::tr(L("Vlhkosť", "Vlhkost", "Humidity")));
  snprintf(b, sizeof(b), "%d%%", d.humidity);
  printCentered(g, 2 * col + col / 2, dy + 11, 2, C_TEXT, b);

  // Predpoveď na 3 dni
  const int fy = dy + 32;
  g.drawFastHLine(8, fy, W - 16, C_LINE);
  for (int i = 0; i < 3 && i < d.days; i++) {
    const Weather::Day& day = d.day[i];
    int x = i * col;
    const char* nm = i == 0 ? L("Dnes", "Dnes", "Today") : i == 1 ? LcdFont::tr(L("Zajtra", "Zítra", "Tomorrow")) : nullptr;
    int wd = weekday(day.date);
    if (!nm) nm = wd >= 0 ? LcdFont::tr(I18n::dayName(wd)) : "?";
    printCentered(g, x + col / 2, fy + 5, 1, i == 0 ? C_ACCENT : C_DIM, nm);

    WeatherIcons::draw(g, day.code, true, x + 20, fy + 32, 34, 0, bg);

    int tmax = roundT(day.tMax), tmin = roundT(day.tMin);
    uint8_t sz = printTemp(g, 0, 0, 2, tmax, C_TEXT, false) <= col - 40 ? 2 : 1;
    printTemp(g, x + 40, fy + 18, sz, tmax, C_TEXT);
    printTemp(g, x + 40, fy + 38, 1, tmin, C_COLD);
  }
}

#if ROOM_SENSOR
void drawRoom(Adafruit_GFX& g, int W, int top, const Weather::Data& d,
              const RoomSensor::Data& room, uint16_t bg) {
  const int dy = top + ICON_H + 22;                   // riadok s detailmi v drawStatic
  g.fillRect(0, dy, W, 31, bg);

  if (d.valid) {                                      // vonku: jeden malý riadok
    const int col = W / 3;
    char b[24];
    const char* feels = LcdFont::tr(L("Pocitovo", "Pocitově", "Feels"));
    int fw = (int)strlen(feels) * 6 + 6;
    int x = (col - fw - printTemp(g, 0, 0, 1, roundT(d.feels), C_TEXT, false)) / 2;
    printAt(g, x, dy, 1, C_DIM, feels);
    printTemp(g, x + fw, dy, 1, roundT(d.feels), C_TEXT);
    snprintf(b, sizeof(b), "%d km/h", roundT(d.wind));
    printCentered(g, col + col / 2, dy, 1, C_TEXT, b);
    const char* hum = LcdFont::tr(L("Vlhkosť", "Vlhkost", "Humidity"));
    int hw = (int)strlen(hum) * 6 + 6;
    snprintf(b, sizeof(b), "%d%%", d.humidity);
    x = 2 * col + (col - hw - (int)strlen(b) * 6) / 2;
    printAt(g, x, dy, 1, C_DIM, hum);
    printAt(g, x + hw, dy, 1, C_TEXT, b);
  }

  // Doma: "Doma 22,4° 45%" veľkým písmom
  const char* home = L("Doma", "Doma", "Home");
  char t[12], h[8];
  snprintf(t, sizeof(t), "%.1f", room.temp);
  if (I18n::lang() != I18n::EN) if (char* p = strchr(t, '.')) *p = ',';
  snprintf(h, sizeof(h), "%d%%", roundT(room.hum));
  const int tw = (int)strlen(t) * 12, y = dy + 13;
  const int w = 48 + 14 + tw + 8 + 16 + (int)strlen(h) * 12;
  int x = (W - w) / 2;
  printAt(g, x, y, 2, C_ACCENT, home);
  x += 48 + 14;
  printAt(g, x, y, 2, C_TEXT, t);
  g.drawCircle(x + tw + 2, y + 2, 2, C_TEXT);
  printAt(g, x + tw + 8 + 16, y, 2, C_COLD, h);
}
#endif

void drawIconFrame(Adafruit_GFX& s, const Weather::Data& d, uint32_t t, uint16_t bg) {
  s.fillScreen(bg);
  if (!d.valid) { spinner(s, ICON_W / 2, ICON_H / 2, t); return; }
  WeatherIcons::draw(s, d.code, d.isDay, ICON_W / 2, ICON_H / 2 + 2, 100, t, bg);
}

}
