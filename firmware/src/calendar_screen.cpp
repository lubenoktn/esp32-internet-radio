#include "calendar_screen.h"
#include "gfx_util.h"
#include "namedays.h"
#include <math.h>
#include <stdio.h>
#include "i18n.h"

using namespace Gfx;

namespace {
  const uint16_t C_TEXT   = 0xFFFF;
  const uint16_t C_DIM    = 0x8410;
  const uint16_t C_ACCENT = 0xFD20;
  const uint16_t C_LINE   = 0x2945;
  const uint16_t C_OK     = 0x07E0;
  const uint16_t C_RED    = 0xD8A3;
  const uint16_t C_PAPER  = 0xEF5B;
  const uint16_t C_INK    = 0x2104;


  uint32_t hash(uint32_t x) {
    x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15; x *= 0x846ca68b; x ^= x >> 16;
    return x;
  }

  // 4-cípa iskra
  void sparkle(Adafruit_GFX& s, int x, int y, int r, uint16_t c) {
    if (r <= 0) return;
    s.drawFastHLine(x - r, y, 2 * r + 1, c);
    s.drawFastVLine(x, y - r, 2 * r + 1, c);
    if (r > 2) { s.drawPixel(x - 1, y - 1, c); s.drawPixel(x + 1, y - 1, c);
                 s.drawPixel(x - 1, y + 1, c); s.drawPixel(x + 1, y + 1, c); }
  }

  uint16_t holidayColor(Namedays::Kind k) {
    return k == Namedays::DAY_OFF ? 0xF9A6 : k == Namedays::STATE ? C_ACCENT : 0xB596;
  }
}

namespace CalendarScreen {

int pageX() { return 2; }
int pageY(int top) { return top + 4; }

void drawPageFrame(Adafruit_GFX& s, int y, int m, int d, int offset, uint32_t ms, uint16_t bg) {
  Namedays::addDays(y, m, d, offset);
  s.fillScreen(bg);
  const int W = s.width(), H = s.height();
  // list kalendára s jemným "dýchaním" tieňa
  int px = 6, py = 8, pw = W - 12, ph = H - 14;
  s.fillRoundRect(px + 3, py + 3, pw, ph, 6, 0x18C3);
  s.fillRoundRect(px, py, pw, ph, 6, C_PAPER);
  Namedays::Holiday h = Namedays::holiday(y, m, d);
  int wd = Namedays::weekday(y, m, d);
  bool red = h.kind == Namedays::DAY_OFF || wd == 0;
  s.fillRoundRect(px, py, pw, 18, 6, C_RED);
  s.fillRect(px, py + 10, pw, 8, C_RED);
  // krúžky väzby
  for (int i = 0; i < 2; i++) {
    int rx = px + pw / 3 + i * pw / 3;
    s.fillCircle(rx, py, 3, 0x6B4D);
    s.fillCircle(rx, py, 1, bg);
  }
  printCentered(s, px + pw / 2, py + 6, 1, C_TEXT, tr(I18n::monthShort(m)));
  char b[8];
  snprintf(b, sizeof(b), "%d", d);
  printCentered(s, px + pw / 2 + 1, py + 24, 4, red ? C_RED : C_INK, b);
  printCentered(s, px + pw / 2, py + ph - 12, 1, red ? C_RED : 0x6B4D, tr(I18n::dayName(wd)));

  // iskričky okolo listu (keď niekto má meniny)
  if (*Namedays::names(y, m, d) || h.kind) {
    for (int i = 0; i < 5; i++) {
      uint32_t hh = hash(i * 211 + 5);
      int sx = (hh % 2) ? (int)(hh % 6) : W - 1 - (int)(hh % 6);
      int sy = 4 + (hh >> 8) % (H - 8);
      float f = sinf(ms * 0.004f + i * 1.7f);
      int r = f > 0.2f ? (int)(f * 4) : 0;
      uint8_t v = (uint8_t)(150 + 100 * (f > 0 ? f : 0));
      sparkle(s, sx, sy, r, rgb(v, v, 90));
    }
  }
}

void drawStatic(Adafruit_GFX& g, int W, int H, int top, int y0, int m0, int d0, int offset,
                uint16_t bg) {
  int y = y0, m = m0, d = d0;
  Namedays::addDays(y, m, d, offset);
  const int rx = PAGE_W + 8;
  char b[64], lines[4][40];

  // nadpis nad menami
  const bool cz = Namedays::calendar() == Namedays::CAL_CZ;
  if (offset == 0)       snprintf(b, sizeof(b), "%s", cz ? L("Dnes má meniny", "Dnes má svátek", "Name day today")
                                                         : L("Dnes má meniny", "Dnes má jmeniny", "Name day today"));
  else if (offset == 1)  snprintf(b, sizeof(b), "%s", cz ? L("Zajtra má meniny", "Zítra má svátek", "Name day tomorrow")
                                                         : L("Zajtra má meniny", "Zítra má jmeniny", "Name day tomorrow"));
  else if (offset == -1) snprintf(b, sizeof(b), "%s", cz ? L("Včera mal(a) meniny", "Včera měl(a) svátek", "Name day yesterday")
                                                         : L("Včera mal(a) meniny", "Včera měl(a) jmeniny", "Name day yesterday"));
  else if (I18n::lang() == I18n::EN) snprintf(b, sizeof(b), "%d %s %d", d, I18n::monthGen(m), y);
  else                   snprintf(b, sizeof(b), "%d. %s %d", d, I18n::monthGen(m), y);
  printAt(g, rx, top + 8, 1, offset ? C_ACCENT : C_DIM, tr(b));

  const char* names = Namedays::names(y, m, d);
  Namedays::Holiday h = Namedays::holiday(y, m, d);
  const char* txt = *names ? names : (h.kind ? h.name : L("nikto", "nikdo", "nobody"));
  const char* conv = tr(txt);
  int per2 = (W - rx - 2) / 12;
  int n = wrap(conv, per2, lines, 3);
  uint16_t col = *names ? C_TEXT : holidayColor(h.kind);
  if (n > 0) {
    for (int i = 0; i < n; i++) printAt(g, rx, top + 22 + i * 20, 2, col, lines[i]);
  } else {
    n = wrap(conv, (W - rx - 2) / 6, lines, 4);
    if (n < 0) n = 4;
    for (int i = 0; i < n; i++) printAt(g, rx, top + 24 + i * 12, 1, col, lines[i]);
  }

  // sviatok
  int yy = top + PAGE_H + 10;
  if (h.kind && *names) {
    const char* kind = h.kind == Namedays::DAY_OFF ? L("Sviatok, voľno: ", "Svátek, volno: ", "Holiday: ") :
                       h.kind == Namedays::STATE ? L("Štátny sviatok: ", "Státní svátek: ", "State holiday: ") : "";
    snprintf(b, sizeof(b), "%s%s", kind, h.name);
    n = wrap(tr(b), (W - 16) / 6, lines, 2);
    if (n < 0) n = 2;
    for (int i = 0; i < n; i++) printAt(g, 8, yy + i * 11, 1, holidayColor(h.kind), lines[i]);
    yy += n * 11 + 3;
  } else if (h.kind == Namedays::STATE && !*names) {
    printAt(g, 8, yy, 1, C_DIM, tr(L("štátny sviatok, pracovný deň", "státní svátek, pracovní den", "state holiday, working day")));
    yy += 14;
  } else if (h.kind == Namedays::DAY_OFF && !*names) {
    printAt(g, 8, yy, 1, C_OK, tr(L("deň pracovného pokoja", "den pracovního klidu", "public holiday, day off")));
    yy += 14;
  }

  // ďalšie dni
  g.drawFastHLine(8, yy, W - 16, C_LINE);
  yy += 5;
  int rows = (H - 16 - yy) / 12;
  if (rows > 6) rows = 6;
  int cy = y, cm = m, cd = d;
  for (int i = 0; i < rows; i++) {
    Namedays::addDays(cy, cm, cd, 1);
    int wd = Namedays::weekday(cy, cm, cd);
    Namedays::Holiday hh = Namedays::holiday(cy, cm, cd);
    const char* nm = Namedays::names(cy, cm, cd);
    bool off = wd == 0 || wd == 6 || hh.kind == Namedays::DAY_OFF;
    snprintf(b, sizeof(b), "%s %d.%d.", I18n::dayShort(wd), cd, cm);
    printAt(g, 8, yy + i * 12, 1, off ? C_ACCENT : C_DIM, tr(b));
    const char* show = *nm ? nm : hh.name;
    char row[40];
    LcdFont::convert(show, row, sizeof(row));
    int maxc = (W - 66 - 4) / 6;
    if ((int)strlen(row) > maxc) { row[maxc - 1] = '~'; row[maxc] = 0; }
    printAt(g, 66, yy + i * 12, 1, *nm ? C_TEXT : holidayColor(hh.kind), row);
  }

  // najbližší deň voľna (od dneška)
  Namedays::Holiday nh;
  int hy, hm, hd;
  int days = Namedays::nextDayOff(y0, m0, d0, nh, hy, hm, hd);
  if (days > 0) {
    snprintf(b, sizeof(b), "%s%s %s", L("Voľno: ", "Volno: ", "Day off: "), nh.shortName,
             days == 1 ? L("zajtra", "zítra", "tomorrow") : "");
    char tail[24] = "";
    if (days > 1) snprintf(tail, sizeof(tail), L("o %d %s", "za %d %s", "in %d %s"), days,
                           I18n::pick(days, L("deň", "den", "day"), L("dni", "dny", "days"), L("dní", "dní", "days")));
    strncat(b, tail, sizeof(b) - strlen(b) - 1);
    printAt(g, 8, H - 12, 1, C_OK, tr(b));
  } else if (days == 0) {
    snprintf(b, sizeof(b), "%s%s", L("Dnes je voľno: ", "Dnes je volno: ", "Day off today: "), nh.shortName);
    printAt(g, 8, H - 12, 1, C_OK, tr(b));
  }
}

}
