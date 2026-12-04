#include "clock.h"
#include "config.h"
#include <time.h>

namespace Clock {

void begin() {
  configTzTime(TZ_INFO, NTP_SERVER_1, NTP_SERVER_2);
  Serial.println("[cas] NTP spustene");
}

bool valid() { return time(nullptr) > 1700000000; }   // po roku 2023

static bool local(struct tm& t) {
  if (!valid()) return false;
  time_t now = time(nullptr);
  localtime_r(&now, &t);
  return true;
}

String timeStr() {
  struct tm t;
  if (!local(t)) return "--:--";
  char b[8];
  snprintf(b, sizeof(b), "%02d:%02d", t.tm_hour, t.tm_min);
  return b;
}

String dateStr() {
  static const char* days[] = { "Nedeľa", "Pondelok", "Utorok", "Streda",
                                "Štvrtok", "Piatok", "Sobota" };
  struct tm t;
  if (!local(t)) return "";
  char b[32];
  snprintf(b, sizeof(b), "%s %d.%d.%d", days[t.tm_wday], t.tm_mday,
           t.tm_mon + 1, t.tm_year + 1900);
  return b;
}

bool today(int& year, int& month, int& day) {
  struct tm t;
  if (!local(t)) return false;
  year = t.tm_year + 1900;
  month = t.tm_mon + 1;
  day = t.tm_mday;
  return true;
}

}
