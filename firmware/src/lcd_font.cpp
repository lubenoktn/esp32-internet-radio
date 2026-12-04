#include "lcd_font.h"
#include "lcd_font_data.h"
#include <string.h>

namespace {
  // ASCII náhrady pre U+00C0 .. U+017F (Latin-1 + Latin Extended-A)
  const char kLatin[] =
    "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty"
    "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiJjJjKkkLlLlLlLlLl"
    "NnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";

  // Pridá znak do výstupu, vráti počet zapísaných bajtov
  size_t putCp(char* out, size_t room, uint32_t cp) {
    const char* rep = nullptr;
    char one[2] = { 0, 0 };
    uint8_t code = LcdFont::fromCodepoint(cp);
    if (code)                          one[0] = (char)code;
    else if (cp >= 0x20 && cp < 0x7F)  one[0] = (char)cp;
    else if (cp >= 0xC0 && cp <= 0x17F) one[0] = kLatin[cp - 0xC0];
    else switch (cp) {
      case 0xA0: one[0] = ' '; break;
      case 0x2018: case 0x2019: case 0x201A: case 0xB4: one[0] = '\''; break;
      case 0x201C: case 0x201D: case 0x201E: case 0xAB: case 0xBB: one[0] = '"'; break;
      case 0x2010: case 0x2011: case 0x2012: case 0x2013: case 0x2014: one[0] = '-'; break;
      case 0x2026: rep = "..."; break;
      case 0x2022: case 0xB7: one[0] = '*'; break;
      default:
        if (cp >= 0x0400 && cp < 0x0500) one[0] = '?';   // azbuka
        break;                                            // ostatné vynecháme
    }
    if (!rep) rep = one;
    size_t n = strlen(rep);
    if (n > room) return 0;
    memcpy(out, rep, n);
    return n;
  }
}

namespace LcdFont {

uint8_t fromCodepoint(uint32_t cp) {
  if (cp < 0xC0 || cp > 0x17F) return 0;
  for (int i = 0; i < LCD_FONT_COUNT; i++)
    if (kLcdCp[i] == cp) return LCD_FONT_FIRST + i;
  return 0;
}

bool drawGlyph(Adafruit_GFX& g, int16_t x, int16_t y, uint8_t code,
               uint16_t fg, uint16_t bg, uint8_t sx, uint8_t sy) {
  int i = (int)code - LCD_FONT_FIRST;
  if (i < 0 || i >= LCD_FONT_COUNT) {          // neznámy kód – prázdny obdĺžnik
    g.drawRect(x, y, 5 * sx, 7 * sy, fg);
    return false;
  }
  if (bg != fg) g.fillRect(x, y, 6 * sx, 8 * sy, bg);
  const uint16_t* col = kLcdGlyph[i];
  for (int c = 0; c < 6; c++) {
    uint16_t bits = col[c];
    for (int r = 0; bits; r++, bits >>= 1)
      if (bits & 1) {
        int py = y + (r - LCD_FONT_TOP) * sy;
        if (sx == 1 && sy == 1) g.drawPixel(x + c, py, fg);
        else                    g.fillRect(x + c * sx, py, sx, sy, fg);
      }
  }
  return true;
}

size_t convert(const char* s, char* out, size_t outSize) {
  if (!outSize) return 0;
  size_t n = 0;
  const uint8_t* p = (const uint8_t*)(s ? s : "");
  while (*p && n + 1 < outSize) {
    uint8_t c = *p;
    uint32_t cp;
    if (c < 0x80) {
      p++;
      if (c < 0x20) continue;
      out[n++] = (char)c;
      continue;
    }
    int extra = (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : -1;
    bool valid = extra > 0;
    for (int i = 1; valid && i <= extra; i++)
      if ((p[i] & 0xC0) != 0x80) valid = false;
    if (!valid) { cp = c; p++; }                 // nie je UTF-8 -> Latin-1
    else {
      cp = c & (0x3F >> extra);
      for (int i = 1; i <= extra; i++) cp = (cp << 6) | (p[i] & 0x3F);
      p += extra + 1;
    }
    n += putCp(out + n, outSize - 1 - n, cp);
  }
  out[n] = 0;
  return n;
}

const char* tr(const char* utf8) {
  static char buf[8][96];
  static uint8_t k = 0;
  char* b = buf[k++ & 7];
  convert(utf8, b, sizeof(buf[0]));
  return b;
}

}
