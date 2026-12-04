#include "text_util.h"
#include "lcd_font.h"

// ASCII náhrady pre znaky U+00C0 .. U+017F (Latin-1 + Latin Extended-A)
static const char kLatin[] =
  "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty"
  "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiJjJjKkkLlLlLlLlLl"
  "NnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";

static void putCp(String& out, uint32_t cp) {
  if (cp < 0x80)                     { out += (char)cp; return; }
  if (cp >= 0xC0 && cp <= 0x17F)     { out += kLatin[cp - 0xC0]; return; }
  switch (cp) {
    case 0xA0: out += ' '; return;
    case 0x2018: case 0x2019: case 0x201A: case 0xB4: case 0x60: out += '\''; return;
    case 0x201C: case 0x201D: case 0x201E: case 0xAB: case 0xBB: out += '"'; return;
    case 0x2010: case 0x2011: case 0x2012: case 0x2013: case 0x2014: out += '-'; return;
    case 0x2026: out += "..."; return;
    case 0x2022: case 0xB7: out += '*'; return;
    default: break;
  }
  if (cp >= 0x0400 && cp < 0x0500) { out += '?'; return; }   // azbuka
  // ostatné znaky (emoji a pod.) vynecháme
}

String toAscii(const char* s) {
  String out;
  if (!s) return out;
  out.reserve(strlen(s));
  const uint8_t* p = (const uint8_t*)s;
  while (*p) {
    uint8_t c = *p;
    if (c < 0x80) { if (c >= 0x20) out += (char)c; p++; continue; }
    int extra = (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : -1;
    bool valid = extra > 0;
    for (int i = 1; valid && i <= extra; i++)
      if ((p[i] & 0xC0) != 0x80) valid = false;
    if (!valid) {                 // nie je UTF-8 -> berieme ako Latin-1
      putCp(out, c);
      p++;
      continue;
    }
    uint32_t cp = c & (0x3F >> extra);
    for (int i = 1; i <= extra; i++) cp = (cp << 6) | (p[i] & 0x3F);
    putCp(out, cp);
    p += extra + 1;
  }
  return out;
}

String toLcd(const char* s) {
  if (!s) return String();
  size_t n = strlen(s) + 1;            // výstup nie je nikdy dlhší ako vstup (okrem "…" -> "...")
  char stackBuf[160];
  char* buf = n * 2 <= sizeof(stackBuf) ? stackBuf : (char*)malloc(n * 2);
  if (!buf) return toAscii(s);
  LcdFont::convert(s, buf, n * 2);
  String out(buf);
  if (buf != stackBuf) free(buf);
  return out;
}
