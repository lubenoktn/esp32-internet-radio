#include "i18n.h"
#include <Preferences.h>
#include <math.h>
#include <string.h>
#include <strings.h>

namespace I18n {

volatile uint8_t gLang = SK;

namespace {
  const char* const kDay[3][7] = {
    { "Nedeľa", "Pondelok", "Utorok", "Streda", "Štvrtok", "Piatok", "Sobota" },
    { "Neděle", "Pondělí", "Úterý", "Středa", "Čtvrtek", "Pátek", "Sobota" },
    { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" },
  };
  const char* const kDayS[3][7] = {
    { "Ne", "Po", "Ut", "St", "Št", "Pi", "So" },
    { "Ne", "Po", "Út", "St", "Čt", "Pá", "So" },
    { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" },
  };
  const char* const kMon[3][12] = {
    { "januára", "februára", "marca", "apríla", "mája", "júna", "júla", "augusta",
      "septembra", "októbra", "novembra", "decembra" },
    { "ledna", "února", "března", "dubna", "května", "června", "července", "srpna",
      "září", "října", "listopadu", "prosince" },
    { "January", "February", "March", "April", "May", "June", "July", "August",
      "September", "October", "November", "December" },
  };
  const char* const kMonS[3][12] = {
    { "JAN", "FEB", "MAR", "APR", "MÁJ", "JÚN", "JÚL", "AUG", "SEP", "OKT", "NOV", "DEC" },
    { "LED", "ÚNO", "BŘE", "DUB", "KVĚ", "ČVN", "ČVC", "SRP", "ZÁŘ", "ŘÍJ", "LIS", "PRO" },
    { "JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" },
  };
  const char* const kComp[3][8] = {
    { "S", "SV", "V", "JV", "J", "JZ", "Z", "SZ" },
    { "S", "SV", "V", "JV", "J", "JZ", "Z", "SZ" },
    { "N", "NE", "E", "SE", "S", "SW", "W", "NW" },
  };
  uint8_t idx() { return gLang < COUNT ? gLang : SK; }
}

void begin() {
  Preferences p;
  p.begin("radio", true);
  uint8_t l = p.getUChar("lang", SK);
  p.end();
  gLang = l < COUNT ? l : SK;
}

uint8_t lang() { return gLang; }

void setLang(uint8_t l) {
  if (l >= COUNT) return;
  gLang = l;
  Preferences p;
  p.begin("radio", false);
  p.putUChar("lang", l);
  p.end();
}

const char* code()             { static const char* c[] = { "sk", "cs", "en" }; return c[idx()]; }
const char* label(uint8_t l)   { static const char* c[] = { "SK", "CZ", "EN" }; return c[l < COUNT ? l : 0]; }

int parse(const char* s) {
  if (!s || !*s) return -1;
  if (!strcasecmp(s, "sk") || !strcmp(s, "0")) return SK;
  if (!strcasecmp(s, "cs") || !strcasecmp(s, "cz") || !strcmp(s, "1")) return CS;
  if (!strcasecmp(s, "en") || !strcmp(s, "2")) return EN;
  return -1;
}

const char* dayName(int wd)  { return kDay[idx()][((wd % 7) + 7) % 7]; }
const char* dayShort(int wd) { return kDayS[idx()][((wd % 7) + 7) % 7]; }
const char* monthGen(int m)  { return kMon[idx()][((m - 1) % 12 + 12) % 12]; }
const char* monthShort(int m){ return kMonS[idx()][((m - 1) % 12 + 12) % 12]; }

const char* pick(long n, const char* one, const char* few, const char* many) {
  if (n < 0) n = -n;
  if (n == 1) return one;
  if (idx() == EN) return few;
  return (n >= 2 && n <= 4) ? few : many;
}

const char* compass(double az) {
  int i = (int)floor(fmod(az + 22.5 + 720, 360) / 45);
  return kComp[idx()][i & 7];
}

}
