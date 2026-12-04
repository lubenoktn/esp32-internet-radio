#pragma once
#include <Adafruit_GFX.h>
#include <string.h>
#include "lcd_font.h"

// Pomocné funkcie na písanie textu (text už prevedený cez LcdFont::tr / convert)
namespace Gfx {
  using LcdFont::tr;
  inline void printAt(Adafruit_GFX& g, int x, int y, uint8_t size, uint16_t c, const char* s) {
    g.setTextWrap(false);
    g.setTextSize(size);
    g.setTextColor(c);
    g.setCursor(x, y);
    g.print(s);
  }
  // s pozadím (prepíše starý text rovnakej dĺžky)
  inline void printBg(Adafruit_GFX& g, int x, int y, uint8_t size, uint16_t c, uint16_t bg,
                      const char* s) {
    g.setTextWrap(false);
    g.setTextSize(size);
    g.setTextColor(c, bg);
    g.setCursor(x, y);
    g.print(s);
  }
  inline int textW(const char* s, uint8_t size) { return (int)strlen(s) * 6 * size; }
  inline void printCentered(Adafruit_GFX& g, int cx, int y, uint8_t size, uint16_t c,
                            const char* s) {
    printAt(g, cx - textW(s, size) / 2, y, size, c, s);
  }
  inline void printRight(Adafruit_GFX& g, int rx, int y, uint8_t size, uint16_t c, const char* s) {
    printAt(g, rx - textW(s, size), y, size, c, s);
  }
  inline uint16_t rgb(int r, int gg, int b) {
    r = r < 0 ? 0 : r > 255 ? 255 : r;
    gg = gg < 0 ? 0 : gg > 255 ? 255 : gg;
    b = b < 0 ? 0 : b > 255 ? 255 : b;
    return ((r & 0xF8) << 8) | ((gg & 0xFC) << 3) | (b >> 3);
  }
  // Zalomí text (bez diakritiky alebo prevedený) po slovách do riadkov s max. 'per' znakmi.
  // Vráti počet riadkov, -1 ak sa nezmestí do maxLines.
  inline int wrap(const char* s, int per, char out[][40], int maxLines) {
    int n = 0;
    const char* p = s;
    if (per > 39) per = 39;
    while (*p && n < maxLines) {
      while (*p == ' ') p++;
      int len = strlen(p);
      if (len <= per) { strcpy(out[n++], p); return n; }
      int cut = per;
      while (cut > 0 && p[cut] != ' ') cut--;
      if (cut == 0) cut = per;
      memcpy(out[n], p, cut);
      out[n][cut] = 0;
      // čiarku nechaj na konci riadku
      n++;
      p += cut;
    }
    while (*p == ' ') p++;
    return *p ? -1 : n;
  }
}
