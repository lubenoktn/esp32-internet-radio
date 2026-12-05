#include "stats.h"
#include <LittleFS.h>
#include <WebServer.h>
#include <time.h>
#include <vector>

namespace {

const char* FILE_NAME = "/stats.json";
const char* TMP_NAME  = "/stats.tmp";

struct Entry {
  String   name, url;
  uint32_t sec = 0;      // odpočúvané sekundy
  uint32_t plays = 0;    // koľkokrát sa začala hrať
  uint32_t last = 0;     // kedy naposledy hrala (epoch), 0 = nevie sa
};

std::vector<Entry> st;
uint32_t dayKey[Stats::DAYS] = {};   // RRRRMMDD, zoradené od najstaršieho
uint32_t daySec[Stats::DAYS] = {};
int      nDays = 0;
uint32_t hourSec[24] = {};
uint32_t wdSec[7] = {};              // 0 = pondelok
uint32_t total = 0;
uint32_t since = 0;                  // od kedy sa počíta (epoch), 0 = ešte nie
bool     dirty = false;
uint32_t lastSave = 0;
uint32_t saveAt = 0;                 // 0 = nič nečaká
bool     wasActive = false;
String   lastUrl;
WebServer* srv = nullptr;

bool timeOk(time_t t) { return t > 1700000000; }

Entry& entryFor(const String& name, const String& url) {
  for (auto& e : st) if (e.url == url) { if (name.length()) e.name = name; return e; }
  if ((int)st.size() >= Stats::MAX_ENTRIES) {      // plné: vyhoď najmenej počúvanú
    size_t m = 0;
    for (size_t i = 1; i < st.size(); i++) if (st[i].sec < st[m].sec) m = i;
    st.erase(st.begin() + m);
  }
  Entry e;
  e.name = name;
  e.url = url;
  st.push_back(e);
  return st.back();
}

void addDay(uint32_t key, uint32_t s) {
  if (nDays && dayKey[nDays - 1] == key) { daySec[nDays - 1] += s; return; }
  if (nDays && dayKey[nDays - 1] > key) {          // hodiny išli dozadu – nájdi deň
    for (int i = 0; i < nDays; i++) if (dayKey[i] == key) { daySec[i] += s; return; }
    return;
  }
  if (nDays == Stats::DAYS) {                       // posuň, najstarší deň vypadne
    memmove(dayKey, dayKey + 1, sizeof(uint32_t) * (Stats::DAYS - 1));
    memmove(daySec, daySec + 1, sizeof(uint32_t) * (Stats::DAYS - 1));
    nDays--;
  }
  dayKey[nDays] = key;
  daySec[nDays] = s;
  nDays++;
}

void clearAll() {
  st.clear();
  nDays = 0;
  memset(dayKey, 0, sizeof(dayKey));
  memset(daySec, 0, sizeof(daySec));
  memset(hourSec, 0, sizeof(hourSec));
  memset(wdSec, 0, sizeof(wdSec));
  total = 0;
  time_t now = time(nullptr);
  since = timeOk(now) ? (uint32_t)now : 0;
}

void load() {
  clearAll();
  since = 0;
  File f = LittleFS.open(FILE_NAME, "r");
  if (!f) return;
  JsonDocument doc;
  DeserializationError e = deserializeJson(doc, f);
  f.close();
  if (e || !doc.is<JsonObject>()) { Serial.println("[stat] subor poskodeny, zacinam odznova"); return; }
  since = doc["since"] | 0u;
  total = doc["total"] | 0u;
  for (JsonObject o : doc["st"].as<JsonArray>()) {
    if ((int)st.size() >= Stats::MAX_ENTRIES) break;
    Entry en;
    en.name = o["n"] | "";
    en.url = o["u"] | "";
    en.sec = o["s"] | 0u;
    en.plays = o["p"] | 0u;
    en.last = o["l"] | 0u;
    if (en.url.length()) st.push_back(en);
  }
  for (JsonArray d : doc["days"].as<JsonArray>()) {
    if (nDays >= Stats::DAYS) break;
    dayKey[nDays] = d[0] | 0u;
    daySec[nDays] = d[1] | 0u;
    if (dayKey[nDays]) nDays++;
  }
  int i = 0;
  for (JsonVariant v : doc["h"].as<JsonArray>()) if (i < 24) hourSec[i++] = v | 0u;
  i = 0;
  for (JsonVariant v : doc["wd"].as<JsonArray>()) if (i < 7) wdSec[i++] = v | 0u;
  Serial.printf("[stat] nacitane: %u stanic, spolu %u h\n", (unsigned)st.size(), (unsigned)(total / 3600));
}

void save() {
  JsonDocument doc;
  Stats::toJson(doc.to<JsonObject>());
  File f = LittleFS.open(TMP_NAME, "w");
  if (!f) { Serial.println("[stat] neda sa zapisat"); return; }
  size_t n = serializeJson(doc, f);
  f.close();
  if (n == 0) { LittleFS.remove(TMP_NAME); return; }
  LittleFS.remove(FILE_NAME);
  LittleFS.rename(TMP_NAME, FILE_NAME);        // celý súbor naraz – výpadok prúdu ho nepokazí
  dirty = false;
  lastSave = millis();
  saveAt = 0;
  Serial.printf("[stat] ulozene (%u B)\n", (unsigned)n);
}

void sendStats() {
  JsonDocument doc;
  JsonObject o = doc.to<JsonObject>();
  Stats::toJson(o);
  time_t now = time(nullptr);
  o["now"] = timeOk(now) ? (uint32_t)now : 0;
  if (wasActive) o["cur"] = lastUrl;
  String out;
  serializeJson(doc, out);
  srv->sendHeader("Cache-Control", "no-store");
  srv->send(200, "application/json", out);
}

}  // namespace

namespace Stats {

void begin() {
  load();
  lastSave = millis();
}

void tick(bool active, const String& name, const String& url) {
  if (!active || url.isEmpty()) {
    if (wasActive && dirty && !saveAt) saveAt = millis() + 60000;   // po zastavení ulož o minútu
    wasActive = false;
    return;
  }
  Entry& e = entryFor(name, url);
  if (!wasActive || url != lastUrl) { e.plays++; lastUrl = url; }
  wasActive = true;
  e.sec++;
  total++;
  time_t now = time(nullptr);
  if (timeOk(now)) {
    struct tm t;
    localtime_r(&now, &t);
    e.last = (uint32_t)now;
    if (!since) since = (uint32_t)now;
    addDay((t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday, 1);
    hourSec[t.tm_hour]++;
    wdSec[(t.tm_wday + 6) % 7]++;
  }
  dirty = true;
}

void loop() {
  if (!dirty) return;
  uint32_t now = millis();
  if (now - lastSave >= SAVE_EVERY_MS || (saveAt && (int32_t)(now - saveAt) >= 0)) save();
}

void saveNow() { if (dirty) save(); }

void reset() {
  clearAll();
  wasActive = false;
  save();
  Serial.println("[stat] vynulovane");
}

void toJson(JsonObject o) {
  o["v"] = 1;
  o["since"] = since;
  o["total"] = total;
  JsonArray a = o["st"].to<JsonArray>();
  for (auto& e : st) {
    JsonObject x = a.add<JsonObject>();
    x["n"] = e.name;
    x["u"] = e.url;
    x["s"] = e.sec;
    x["p"] = e.plays;
    x["l"] = e.last;
  }
  JsonArray d = o["days"].to<JsonArray>();
  for (int i = 0; i < nDays; i++) {
    JsonArray p = d.add<JsonArray>();
    p.add(dayKey[i]);
    p.add(daySec[i]);
  }
  JsonArray h = o["h"].to<JsonArray>();
  for (int i = 0; i < 24; i++) h.add(hourSec[i]);
  JsonArray w = o["wd"].to<JsonArray>();
  for (int i = 0; i < 7; i++) w.add(wdSec[i]);
}

void attachWeb(WebServer& server) {
  srv = &server;
  server.on("/api/stats", HTTP_GET, sendStats);
  server.on("/api/stats/reset", HTTP_POST, [] { reset(); sendStats(); });
}

}  // namespace Stats
