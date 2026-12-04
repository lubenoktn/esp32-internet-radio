#include "namedays.h"
#include "calendar_data.h"
#include <string.h>
#include <ctype.h>

namespace {
  bool leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

  // index v prestupnom roku (0..365)
  int leapIndex(int m, int d) {
    static const int start[12] = { 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335 };
    return start[(m - 1) % 12] + d - 1;
  }

  struct Fixed { uint8_t m, d; Namedays::Kind kind; const char* name; const char* shortName; };
  // Štátne sviatky a dni pracovného pokoja SR (zákon 241/1993 Z. z. v znení z roku 2025)
  const Fixed kFixed[] = {
    { 1, 1,  Namedays::DAY_OFF, "Deň vzniku Slovenskej republiky", "Deň vzniku SR" },
    { 1, 6,  Namedays::DAY_OFF, "Zjavenie Pána (Traja králi)", "Traja králi" },
    { 5, 1,  Namedays::DAY_OFF, "Sviatok práce", "Sviatok práce" },
    { 5, 8,  Namedays::DAY_OFF, "Deň víťazstva nad fašizmom", "Deň víťazstva" },
    { 7, 5,  Namedays::DAY_OFF, "Sviatok svätého Cyrila a Metoda", "Cyril a Metod" },
    { 8, 29, Namedays::DAY_OFF, "Výročie Slovenského národného povstania", "Výročie SNP" },
    { 9, 1,  Namedays::STATE,   "Deň Ústavy Slovenskej republiky", "Deň Ústavy SR" },
    { 9, 15, Namedays::DAY_OFF, "Sedembolestná Panna Mária", "Sedembolestná" },
    { 10, 28, Namedays::STATE,  "Deň vzniku samostatného česko-slovenského štátu", "Vznik ČSR" },
    { 11, 1, Namedays::DAY_OFF, "Sviatok všetkých svätých", "Všetkých svätých" },
    { 11, 2, Namedays::MEMORIAL, "Pamiatka zosnulých", "Dušičky" },
    { 11, 17, Namedays::STATE,  "Deň boja za slobodu a demokraciu", "17. november" },
    { 12, 24, Namedays::DAY_OFF, "Štedrý deň", "Štedrý deň" },
    { 12, 25, Namedays::DAY_OFF, "Prvý sviatok vianočný", "1. sviatok vianočný" },
    { 12, 26, Namedays::DAY_OFF, "Druhý sviatok vianočný", "2. sviatok vianočný" },
  };

  // Malé písmená bez diakritiky (UTF-8 -> ASCII) na porovnávanie mien
  void fold(const char* s, char* out, size_t n) {
    size_t k = 0;
    const uint8_t* p = (const uint8_t*)s;
    while (*p && k + 1 < n) {
      uint32_t cp = *p;
      if (cp >= 0xC0 && (p[1] & 0xC0) == 0x80) { cp = ((cp & 0x1F) << 6) | (p[1] & 0x3F); p += 2; }
      else p++;
      char c;
      if (cp < 0x80) c = (char)tolower((int)cp);
      else {
        static const char lat[] =
          "aaaaaaaceeeeiiiidnoooooxouuuuytsaaaaaaaceeeeiiiidnooooo/ouuuuyty"
          "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiijjjjkkkllllllllll"
          "nnnnnnnnnoooooooorrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";
        c = (cp >= 0xC0 && cp <= 0x17F) ? lat[cp - 0xC0] : '?';
      }
      out[k++] = c;
    }
    out[k] = 0;
  }
}

namespace Namedays {

const char* const kDayName[7] = { "Nedeľa", "Pondelok", "Utorok", "Streda",
                                  "Štvrtok", "Piatok", "Sobota" };
const char* const kDayShort[7] = { "Ne", "Po", "Ut", "St", "Št", "Pi", "So" };
const char* const kMonthGen[12] = { "januára", "februára", "marca", "apríla", "mája", "júna",
                                    "júla", "augusta", "septembra", "októbra", "novembra",
                                    "decembra" };

int daysInMonth(int y, int m) {
  static const int dm[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  if (m == 2 && leap(y)) return 29;
  return dm[(m - 1) % 12];
}

int weekday(int y, int m, int d) {
  static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
  if (m < 3) y -= 1;
  return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

void addDays(int& y, int& m, int& d, int delta) {
  while (delta > 0) {
    if (++d > daysInMonth(y, m)) { d = 1; if (++m > 12) { m = 1; y++; } }
    delta--;
  }
  while (delta < 0) {
    if (--d < 1) { if (--m < 1) { m = 12; y--; } d = daysInMonth(y, m); }
    delta++;
  }
}

const char* names(int y, int m, int d) {
  if (m < 1 || m > 12 || d < 1 || d > daysInMonth(2024, m)) return "";
  if (m == 2 && d == 29 && !leap(y)) return "";
  return kNames[leapIndex(m, d)];
}

void easter(int y, int& month, int& day) {     // anonymný gregoriánsky algoritmus
  int a = y % 19, b = y / 100, c = y % 100, d = b / 4, e = b % 4;
  int f = (b + 8) / 25, g = (b - f + 1) / 3, h = (19 * a + b - d - g + 15) % 30;
  int i = c / 4, k = c % 4, l = (32 + 2 * e + 2 * i - h - k) % 7;
  int m = (a + 11 * h + 22 * l) / 451;
  month = (h + l - 7 * m + 114) / 31;
  day = ((h + l - 7 * m + 114) % 31) + 1;
}

Holiday holiday(int y, int m, int d) {
  Holiday h;
  for (const Fixed& f : kFixed)
    if (f.m == m && f.d == d) {
      h.kind = f.kind; h.name = f.name; h.shortName = f.shortName;
      // Konsolidácia: v roku 2026 sú 8. 5. a 15. 9. pracovné dni (štátny sviatok bez voľna)
      if (y == 2026 && ((m == 5 && d == 8) || (m == 9 && d == 15))) h.kind = STATE;
      return h;
    }
  int em, ed;
  easter(y, em, ed);
  int ey = y, fm = em, fd = ed;
  addDays(ey, fm, fd, -2);
  if (m == fm && d == fd) { h.kind = DAY_OFF; h.name = "Veľký piatok"; h.shortName = "Veľký piatok"; return h; }
  ey = y; fm = em; fd = ed;
  if (m == fm && d == fd) { h.kind = MEMORIAL; h.name = "Veľkonočná nedeľa"; h.shortName = "Veľká noc"; return h; }
  addDays(ey, fm, fd, 1);
  if (m == fm && d == fd) { h.kind = DAY_OFF; h.name = "Veľkonočný pondelok"; h.shortName = "Veľkonočný pondelok"; return h; }
  return h;
}

int nextDayOff(int y, int m, int d, Holiday& h, int& hy, int& hm, int& hd) {
  for (int i = 0; i < 400; i++) {
    Holiday x = holiday(y, m, d);
    if (x.kind == DAY_OFF) { h = x; hy = y; hm = m; hd = d; return i; }
    addDays(y, m, d, 1);
  }
  return -1;
}

int find(const char* name, int& month, int& day) {
  char q[32];
  fold(name, q, sizeof(q));
  // orež medzery
  char* s = q;
  while (*s == ' ') s++;
  size_t len = strlen(s);
  while (len && s[len - 1] == ' ') s[--len] = 0;
  if (!len) return 0;
  int found = 0;
  for (int i = 0; i < 366; i++) {
    char buf[96];
    fold(kNames[i], buf, sizeof(buf));
    // porovnaj s každým menom v zozname "A, B, C"
    char* p = buf;
    while (*p) {
      char* e = strstr(p, ", ");
      size_t n = e ? (size_t)(e - p) : strlen(p);
      if (n == len && !strncmp(p, s, n)) {
        if (!found) {
          int mm = 1, idx = i;
          static const int start[13] = { 0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335, 366 };
          while (idx >= start[mm]) mm++;
          month = mm; day = idx - start[mm - 1] + 1;
        }
        found++;
        break;
      }
      if (!e) break;
      p = e + 2;
    }
  }
  return found;
}

}
