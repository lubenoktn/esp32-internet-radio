#include "family_cal.h"
#include "senior.h"
#include "clock.h"
#include "i18n.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <vector>
#include <algorithm>

namespace {
  struct Occ {
    time_t   start = 0;
    bool     allDay = false;
    String   title;
    uint32_t uid = 0;
  };

  // Udalosť počas čítania súboru
  struct Raw {
    bool     allDay = false;
    int      y = 0, m = 0, d = 0, minute = 0;   // miestny dátum a čas začiatku
    bool     haveStart = false;
    String   title;
    uint32_t uid = 0;
    char     freq = 0;                  // 0 jednorazová, D W M Y, '?' nepodporované
    int      interval = 1, count = 0;
    time_t   until = 0;
    uint8_t  byday = 0;                 // bity 1 = pondelok … 64 = nedeľa
    long     recId = 0;                 // RECURRENCE-ID: RRRRMMDD presunutého výskytu
    bool     cancelled = false;
    std::vector<long> exdates;          // RRRRMMDD
  };

  SemaphoreHandle_t mtx;
  TaskHandle_t task = nullptr;
  std::vector<Occ> occs;                // chránené mtx
  bool     srcOn = false;
  String   srcUrl;                      // chránené mtx
  String   lastErr;
  time_t   lastOk = 0;
  int      lastTotal = 0;               // udalostí v súbore
  bool     busy = false;
  std::vector<uint32_t> fired;          // už pripomenuté (kľúče)

  uint32_t fnv(const String& s, uint32_t h = 2166136261u) {
    for (size_t i = 0; i < s.length(); i++) { h ^= (uint8_t)s[i]; h *= 16777619u; }
    return h;
  }

  // dni od 1970-01-01 (proleptický gregoriánsky kalendár)
  long dfc(int y, int m, int d) {
    y -= m <= 2;
    long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (long)doe - 719468;
  }
  int wdMon(long days) { return (int)(((days % 7) + 7 + 3) % 7); }   // 0 = pondelok

  time_t localTime(int y, int m, int d, int minute) {
    struct tm t = {};
    t.tm_year = y - 1900; t.tm_mon = m - 1; t.tm_mday = d;
    t.tm_hour = minute / 60; t.tm_min = minute % 60; t.tm_isdst = -1;
    return mktime(&t);
  }

  // "20261205" / "20261205T093000" / "20261205T083000Z" -> miestny dátum a čas.
  // Vráti false pri zlom formáte. allDay = len dátum.
  bool parseDt(const String& params, const String& v, int& y, int& m, int& d, int& minute,
               bool& allDay, time_t* epoch = nullptr) {
    if (v.length() < 8) return false;
    y = v.substring(0, 4).toInt(); m = v.substring(4, 6).toInt(); d = v.substring(6, 8).toInt();
    if (y < 1900 || m < 1 || m > 12 || d < 1 || d > 31) return false;
    allDay = v.length() < 15 || params.indexOf("VALUE=DATE") >= 0 && params.indexOf("DATE-TIME") < 0;
    if (allDay) {
      minute = 0;
      if (epoch) *epoch = localTime(y, m, d, 0);
      return true;
    }
    int hh = v.substring(9, 11).toInt(), mi = v.substring(11, 13).toInt(), ss = v.substring(13, 15).toInt();
    if (v.endsWith("Z")) {                 // UTC -> miestny čas
      time_t t = (time_t)dfc(y, m, d) * 86400 + hh * 3600 + mi * 60 + ss;
      if (epoch) *epoch = t;
      struct tm lt;
      localtime_r(&t, &lt);
      y = lt.tm_year + 1900; m = lt.tm_mon + 1; d = lt.tm_mday;
      minute = lt.tm_hour * 60 + lt.tm_min;
    } else {                               // TZID=… alebo „plávajúci“ čas – berie sa ako miestny
      minute = hh * 60 + mi;
      if (epoch) *epoch = localTime(y, m, d, minute);
    }
    return true;
  }

  String unescape(const String& s) {
    String o;
    o.reserve(s.length());
    for (size_t i = 0; i < s.length(); i++) {
      char c = s[i];
      if (c == '\\' && i + 1 < s.length()) {
        char n = s[++i];
        o += (n == 'n' || n == 'N') ? ' ' : n;
      } else {
        o += c;
      }
    }
    o.trim();
    if (o.length() > 90) o = o.substring(0, 90);
    return o;
  }

  uint8_t dayBit(const String& dd) {
    static const char* N[7] = { "MO", "TU", "WE", "TH", "FR", "SA", "SU" };
    for (int i = 0; i < 7; i++) if (dd == N[i]) return 1 << i;
    return 0;
  }

  void parseRule(Raw& r, const String& v) {
    r.freq = '?';
    int p = 0;
    while (p < (int)v.length()) {
      int e = v.indexOf(';', p);
      if (e < 0) e = v.length();
      String part = v.substring(p, e);
      p = e + 1;
      int eq = part.indexOf('=');
      if (eq < 0) continue;
      String k = part.substring(0, eq), val = part.substring(eq + 1);
      if (k == "FREQ") {
        r.freq = val == "DAILY" ? 'D' : val == "WEEKLY" ? 'W' : val == "MONTHLY" ? 'M' : val == "YEARLY" ? 'Y' : '?';
      } else if (k == "INTERVAL") {
        r.interval = max(1, (int)val.toInt());
      } else if (k == "COUNT") {
        r.count = val.toInt();
      } else if (k == "UNTIL") {
        int y, m, d, mi; bool ad; time_t t = 0;
        if (parseDt("", val, y, m, d, mi, ad, &t)) r.until = ad ? localTime(y, m, d, 1439) : t;
      } else if (k == "BYDAY") {
        int q = 0;
        while (q < (int)val.length()) {
          int c = val.indexOf(',', q);
          if (c < 0) c = val.length();
          String dd = val.substring(q, c);
          q = c + 1;
          if (dd.length() != 2) { r.freq = '?'; return; }   // napr. „2SU“ – nepodporované
          r.byday |= dayBit(dd);
        }
      } else if (k == "BYMONTHDAY" || k == "BYSETPOS" || k == "BYWEEKNO" || k == "BYYEARDAY" ||
                 k == "BYHOUR" || k == "BYMINUTE") {
        r.freq = '?';                       // zložitejšie pravidlá – vynechať
        return;
      }
    }
  }

  // Je výskyt udalosti v deň (y, m, d)?
  bool occursOn(const Raw& r, int y, int m, int d) {
    long D = dfc(y, m, d), B = dfc(r.y, r.m, r.d);
    if (D < B) return false;
    long ymd = (long)y * 10000 + m * 100 + d;
    for (long x : r.exdates) if (x == ymd) return false;
    long n = 0;
    switch (r.freq) {
      case 0: return D == B;
      case 'D':
        if ((D - B) % r.interval) return false;
        n = (D - B) / r.interval;
        break;
      case 'W': {
        uint8_t mask = r.byday ? r.byday : (uint8_t)(1 << wdMon(B));
        if (!(mask & (1 << wdMon(D)))) return false;
        long weeks = ((D - wdMon(D)) - (B - wdMon(B))) / 7;
        if (weeks % r.interval) return false;
        n = weeks / r.interval;
        if (__builtin_popcount(mask) > 1) n = -1;   // COUNT pri viacerých dňoch nepočítame
        break;
      }
      case 'M': {
        if (d != r.d) return false;
        long months = (long)(y - r.y) * 12 + (m - r.m);
        if (months % r.interval) return false;
        n = months / r.interval;
        break;
      }
      case 'Y':
        if (m != r.m || d != r.d) return false;
        if ((y - r.y) % r.interval) return false;
        n = (y - r.y) / r.interval;
        break;
      default: return false;
    }
    if (r.count > 0 && n >= r.count) return false;
    if (r.until && localTime(y, m, d, r.minute) > r.until) return false;
    return true;
  }

  struct Override { uint32_t uid; long ymd; };

  // Spracuje jednu udalosť: pridá jej výskyty v najbližších dňoch
  void addOccurrences(const Raw& r, std::vector<Occ>& out, std::vector<Override>& ovr,
                      const int days[][3], int nDays) {
    if (!r.haveStart || r.cancelled || !r.title.length() || r.freq == '?') return;
    if (r.recId) ovr.push_back({ r.uid, r.recId });
    for (int i = 0; i < nDays; i++) {
      if (!occursOn(r, days[i][0], days[i][1], days[i][2])) continue;
      Occ o;
      o.allDay = r.allDay;
      o.start = localTime(days[i][0], days[i][1], days[i][2], r.allDay ? 0 : r.minute);
      o.title = r.title;
      o.uid = r.freq ? r.uid : 0;          // len opakované sa dajú prepísať presunutím
      out.push_back(o);
      if (out.size() > 400) return;
    }
  }

  bool fetch(const String& url, std::vector<Occ>& result, int& total, String& err) {
    // dni: dnes, zajtra, pozajtra
    time_t now = time(nullptr);
    int days[3][3];
    for (int i = 0; i < 3; i++) {
      time_t t = now + i * 86400;
      struct tm lt;
      localtime_r(&t, &lt);
      days[i][0] = lt.tm_year + 1900; days[i][1] = lt.tm_mon + 1; days[i][2] = lt.tm_mday;
    }

    WiFiClientSecure sc;
    WiFiClient pc;
    sc.setInsecure();
    bool tls = url.startsWith("https://");
    HTTPClient http;
    http.useHTTP10(true);                  // bez „chunked“ – číta sa priamo
    http.setTimeout(12000);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.setUserAgent("ESP32-InternetRadio/1.0");
    if (!(tls ? http.begin(sc, url) : http.begin(pc, url))) { err = "url"; return false; }
    int code = http.GET();
    if (code != 200) {
      err = code > 0 ? "HTTP " + String(code) : String(L("nedá sa pripojiť", "nelze se připojit", "cannot connect"));
      http.end();
      return false;
    }
    Stream* s = http.getStreamPtr();
    s->setTimeout(8000);

    std::vector<Occ> out;
    std::vector<Override> ovr;
    Raw r;
    bool inEv = false, sawCal = false;
    int nested = 0;
    total = 0;
    String cur, line;
    uint32_t t0 = millis();
    size_t bytes = 0;
    auto handle = [&](const String& ln) {
      int colon = ln.indexOf(':');
      if (colon < 0) return;
      String name = ln.substring(0, colon), val = ln.substring(colon + 1), params;
      int semi = name.indexOf(';');
      if (semi >= 0) { params = name.substring(semi + 1); name = name.substring(0, semi); }
      name.toUpperCase();
      if (name == "BEGIN") {
        if (val == "VCALENDAR") sawCal = true;
        else if (val == "VEVENT") { inEv = true; nested = 0; r = Raw(); }
        else if (inEv) nested++;
        return;
      }
      if (name == "END") {
        if (val == "VEVENT" && inEv) {
          inEv = false;
          total++;
          addOccurrences(r, out, ovr, days, 3);
        } else if (inEv && nested > 0) nested--;
        return;
      }
      if (!inEv || nested) return;         // VALARM a pod. ignorovať
      if (name == "DTSTART") {
        r.haveStart = parseDt(params, val, r.y, r.m, r.d, r.minute, r.allDay);
      } else if (name == "SUMMARY") {
        r.title = unescape(val);
      } else if (name == "UID") {
        r.uid = fnv(val);
      } else if (name == "RRULE") {
        parseRule(r, val);
      } else if (name == "STATUS") {
        r.cancelled = val == "CANCELLED";
      } else if (name == "EXDATE") {
        int p = 0;
        while (p < (int)val.length()) {
          int c = val.indexOf(',', p);
          if (c < 0) c = val.length();
          int y, m, d, mi; bool ad;
          if (parseDt(params, val.substring(p, c), y, m, d, mi, ad)) r.exdates.push_back((long)y * 10000 + m * 100 + d);
          p = c + 1;
        }
      } else if (name == "RECURRENCE-ID") {
        int y, m, d, mi; bool ad;
        if (parseDt(params, val, y, m, d, mi, ad)) r.recId = (long)y * 10000 + m * 100 + d;
      }
    };
    auto takeLine = [&](String& ln) {     // spojí „zalomené“ riadky (začínajú medzerou)
      if (ln.endsWith("\r")) ln.remove(ln.length() - 1);
      if (ln.length() && (ln[0] == ' ' || ln[0] == '\t')) { cur += ln.substring(1); return; }
      if (cur.length()) handle(cur);
      cur = ln;
    };
    static uint8_t buf[512];
    uint32_t lastData = millis();
    for (;;) {
      if (millis() - t0 > 90000 || bytes > 4000000) {
        err = L("kalendár je príliš veľký", "kalendář je příliš velký", "calendar too large");
        break;
      }
      int av = s->available();
      if (av <= 0) {
        if (!http.connected() || millis() - lastData > 15000) break;   // koniec súboru
        vTaskDelay(pdMS_TO_TICKS(5));
        continue;
      }
      int n = s->readBytes(buf, min(av, (int)sizeof(buf)));
      if (n <= 0) continue;
      lastData = millis();
      bytes += n;
      for (int i = 0; i < n; i++) {
        if (buf[i] == '\n') { takeLine(line); line = ""; }
        else if (line.length() < 2000) line += (char)buf[i];   // dlhé popisy netreba celé
      }
      vTaskDelay(1);
    }
    if (line.length()) takeLine(line);
    if (cur.length()) handle(cur);
    http.end();
    if (!sawCal) { err = L("to nie je kalendár iCal", "to není kalendář iCal", "not an iCal calendar"); return false; }

    // presunuté výskyty: zmaž pôvodné výskyty opakovanej udalosti
    for (auto& ov : ovr) {
      out.erase(std::remove_if(out.begin(), out.end(), [&](const Occ& o) {
        if (!o.uid || o.uid != ov.uid) return false;
        struct tm lt;
        localtime_r(&o.start, &lt);
        return (long)(lt.tm_year + 1900) * 10000 + (lt.tm_mon + 1) * 100 + lt.tm_mday == ov.ymd;
      }), out.end());
    }
    std::sort(out.begin(), out.end(), [](const Occ& a, const Occ& b) { return a.start < b.start; });
    if ((int)out.size() > FamilyCal::MAX_EVENTS) out.resize(FamilyCal::MAX_EVENTS);
    result.swap(out);
    if (err.length()) return false;
    return true;
  }

  void taskFn(void*) {
    uint32_t waitMs = 5000;
    for (;;) {
      ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(waitMs));
      xSemaphoreTake(mtx, portMAX_DELAY);
      bool on = srcOn;
      String url = srcUrl;
      xSemaphoreGive(mtx);
      if (!on || !url.length()) { waitMs = 3600000; continue; }
      if (WiFi.status() != WL_CONNECTED || !Clock::valid()) { waitMs = 15000; continue; }
      busy = true;
      std::vector<Occ> res;
      int total = 0;
      String err;
      bool ok = fetch(url, res, total, err);
      xSemaphoreTake(mtx, portMAX_DELAY);
      if (ok) { occs.swap(res); lastOk = time(nullptr); lastTotal = total; lastErr = ""; }
      else    { lastErr = err; }
      xSemaphoreGive(mtx);
      busy = false;
      Serial.printf("[kalendar] %s: %d udalosti, %d najblizsie %s\n", ok ? "OK" : "chyba", total,
                    (int)occs.size(), err.c_str());
      waitMs = ok ? 30UL * 60000 : 5UL * 60000;
    }
  }

  String hm(time_t t) {
    struct tm lt;
    localtime_r(&t, &lt);
    char b[8];
    snprintf(b, sizeof(b), "%d:%02d", lt.tm_hour, lt.tm_min);
    return b;
  }

  bool isFired(uint32_t k) {
    for (uint32_t f : fired) if (f == k) return true;
    return false;
  }
  void markFired(uint32_t k) {
    fired.push_back(k);
    if (fired.size() > 64) fired.erase(fired.begin());
  }
}

namespace FamilyCal {

void begin() {
  mtx = xSemaphoreCreateMutex();
  srcOn = Senior::get().cal;
  srcUrl = Senior::get().calUrl;
  xTaskCreatePinnedToCore(taskFn, "kalendar", 12288, nullptr, 1, &task, 0);
}

void setSource(bool on, const String& url) {
  xSemaphoreTake(mtx, portMAX_DELAY);
  bool ch = on != srcOn || url != srcUrl;
  srcOn = on;
  srcUrl = url;
  if (ch) { occs.clear(); lastErr = ""; lastOk = 0; lastTotal = 0; }
  xSemaphoreGive(mtx);
  if (ch && task) xTaskNotifyGive(task);
}

void refresh() { if (task) xTaskNotifyGive(task); }

bool poll(time_t now, String& text, String& speech, String& when) {
  const Senior::Settings& st = Senior::get();
  if (!st.cal) return false;
  bool hit = false;
  xSemaphoreTake(mtx, portMAX_DELAY);
  for (auto& o : occs) {
    struct tm lt;
    localtime_r(&o.start, &lt);
    for (int kind = 0; kind < 2 && !hit; kind++) {
      time_t trig;
      if (kind == 0) {                      // deň vopred o 18:00
        if (!st.calEve) continue;
        struct tm e = lt;
        e.tm_mday -= 1; e.tm_hour = 18; e.tm_min = 0; e.tm_sec = 0; e.tm_isdst = -1;
        trig = mktime(&e);
      } else if (o.allDay) {                // celodenná: v deň o nastavenom čase
        struct tm e = lt;
        e.tm_hour = st.calDayMin / 60; e.tm_min = st.calDayMin % 60; e.tm_sec = 0; e.tm_isdst = -1;
        trig = mktime(&e);
      } else {                              // s časom: N minút pred začiatkom
        if (!st.calBefore) continue;
        trig = o.start - st.calBefore * 60;
      }
      if (now < trig || now - trig > 600) continue;
      uint32_t key = fnv(o.title, (uint32_t)o.start * 2654435761u + kind);
      if (isFired(key)) continue;
      markFired(key);
      String day = kind == 0 ? L("Zajtra", "Zítra", "Tomorrow") : L("Dnes", "Dnes", "Today");
      String at = o.allDay ? String() : String(L(" o ", " v ", " at ")) + hm(o.start);
      text = day + at + ": " + o.title;
      speech = String(L("Z kalendára. ", "Z kalendáře. ", "From the calendar. ")) + text;
      when = String(L("kalendár ", "kalendář ", "calendar ")) + hm(now);
      hit = true;
    }
    if (hit) break;
  }
  xSemaphoreGive(mtx);
  if (hit) Serial.printf("[kalendar] pripomenutie: %s\n", text.c_str());
  return hit;
}

void toJson(JsonObject o) {
  xSemaphoreTake(mtx, portMAX_DELAY);
  o["on"] = srcOn && srcUrl.length();
  o["busy"] = busy;
  if (lastOk) {
    struct tm lt;
    localtime_r(&lastOk, &lt);
    char b[24];
    snprintf(b, sizeof(b), "%04d-%02d-%02dT%02d:%02d", lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, lt.tm_hour, lt.tm_min);
    o["ok"] = b;
    o["total"] = lastTotal;
  }
  if (lastErr.length()) o["err"] = lastErr;
  JsonArray a = o["ev"].to<JsonArray>();
  for (auto& e : occs) {
    JsonObject x = a.add<JsonObject>();
    struct tm lt;
    localtime_r(&e.start, &lt);
    char b[24];
    snprintf(b, sizeof(b), "%04d-%02d-%02dT%02d:%02d", lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, lt.tm_hour, lt.tm_min);
    x["at"] = b;
    if (e.allDay) x["all"] = true;
    x["t"] = e.title;
  }
  xSemaphoreGive(mtx);
}

}  // namespace FamilyCal
