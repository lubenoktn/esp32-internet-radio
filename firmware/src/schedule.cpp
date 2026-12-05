#include "schedule.h"
#include <Preferences.h>
#include <ArduinoJson.h>
#include <vector>

namespace {
  Preferences prefs;
  std::vector<Schedule::Item> items;
  uint16_t nextId = 1;
  // Opakované plány: kedy sa naposledy spustili (deň * 1440 + minúta) – aby sa
  // v tej istej minúte (ani pri zmene času v októbri) nespustili dvakrát
  std::vector<long> lastKey;
  const time_t LATE_S = 120;          // jednorazový plán: oneskorenie, keď ešte platí

  void save() {
    JsonDocument doc;
    JsonArray a = doc.to<JsonArray>();
    for (auto& it : items) {
      JsonObject o = a.add<JsonObject>();
      o["id"] = it.id;
      o["o"] = it.once;
      if (it.once) { o["y"] = it.year; o["m"] = it.month; o["d"] = it.day; }
      else o["w"] = it.days;
      o["t"] = it.minute;
      o["p"] = it.powerOn;
      o["u"] = it.url;
      o["n"] = it.name;
    }
    String s;
    serializeJson(doc, s);
    prefs.putString("list", s);
  }

  // Miestny čas (SEČ / SELČ) pre dátum a minútu dňa
  time_t localTime(int y, int m, int d, int minute) {
    struct tm t = {};
    t.tm_year = y - 1900;
    t.tm_mon = m - 1;
    t.tm_mday = d;
    t.tm_hour = minute / 60;
    t.tm_min = minute % 60;
    t.tm_isdst = -1;
    return mktime(&t);
  }

  int monBit(int tmWday) { return 1 << ((tmWday + 6) % 7); }   // tm_wday 0 = nedeľa
}

namespace Schedule {

void begin() {
  prefs.begin("sched", false);
  items.clear();
  String s = prefs.getString("list", "");
  JsonDocument doc;
  if (s.length() && !deserializeJson(doc, s)) {
    for (JsonObject o : doc.as<JsonArray>()) {
      Item it;
      it.id = o["id"] | 0;
      it.once = o["o"] | true;
      it.year = o["y"] | 0;
      it.month = o["m"] | 0;
      it.day = o["d"] | 0;
      it.days = (o["w"] | 0) & 127;
      it.minute = (o["t"] | 0) % 1440;
      it.powerOn = o["p"] | false;
      it.url = o["u"] | "";
      it.name = o["n"] | "";
      if (!it.id || !it.url.length() || (!it.once && !it.days)) continue;
      items.push_back(it);
      if (it.id >= nextId) nextId = it.id + 1;
      if ((int)items.size() >= MAX) break;
    }
  }
  lastKey.assign(items.size(), -1);
  Serial.printf("[plan] %d planov\n", (int)items.size());
}

int count() { return items.size(); }
const Item& get(int i) { return items[i]; }

const char* add(Item it) {
  if ((int)items.size() >= MAX) return "full";
  if (!it.url.length()) return "station";
  it.minute %= 1440;
  if (it.once) {
    if (it.year < 2024 || it.month < 1 || it.month > 12 || it.day < 1 || it.day > 31) return "date";
    time_t t = localTime(it.year, it.month, it.day, it.minute);
    time_t now = time(nullptr);
    if (now > 1700000000 && t <= now) return "past";
  } else {
    it.days &= 127;
    if (!it.days) return "days";
  }
  it.id = nextId++;
  if (!nextId) nextId = 1;
  items.push_back(it);
  lastKey.push_back(-1);
  save();
  Serial.printf("[plan] pridany %d: %02d:%02d %s\n", it.id, it.minute / 60, it.minute % 60,
                it.name.c_str());
  return nullptr;
}

bool remove(uint16_t id) {
  for (size_t i = 0; i < items.size(); i++) {
    if (items[i].id != id) continue;
    items.erase(items.begin() + i);
    lastKey.erase(lastKey.begin() + i);
    save();
    return true;
  }
  return false;
}

time_t next(const Item& it, time_t now) {
  if (it.once) {
    time_t t = localTime(it.year, it.month, it.day, it.minute);
    return t + LATE_S >= now ? t : 0;
  }
  struct tm lt;
  localtime_r(&now, &lt);
  for (int k = 0; k < 8; k++) {
    struct tm d = lt;
    d.tm_mday += k;
    d.tm_hour = 12; d.tm_min = 0; d.tm_sec = 0; d.tm_isdst = -1;
    mktime(&d);                                       // normalizuje dátum aj deň v týždni
    if (!(it.days & monBit(d.tm_wday))) continue;
    time_t t = localTime(d.tm_year + 1900, d.tm_mon + 1, d.tm_mday, it.minute);
    if (t + 59 >= now) return t;
  }
  return 0;
}

bool poll(time_t now, Item& out) {
  struct tm lt;
  localtime_r(&now, &lt);
  int minute = lt.tm_hour * 60 + lt.tm_min;
  long key = (long)(lt.tm_year * 400 + lt.tm_yday) * 1440 + minute;
  for (size_t i = 0; i < items.size(); i++) {
    Item& it = items[i];
    if (it.once) {
      time_t t = localTime(it.year, it.month, it.day, it.minute);
      if (now < t) continue;
      Item copy = it;
      items.erase(items.begin() + i);                 // jednorazový: vykonať a zmazať
      lastKey.erase(lastKey.begin() + i);
      save();
      if (now - t > LATE_S) {                          // rádio bolo vtedy vypnuté zo zásuvky
        Serial.printf("[plan] zmeskany %d (%ld s) - zmazany\n", copy.id, (long)(now - t));
        return false;                                  // ďalší skontroluje o sekundu
      }
      out = copy;
      return true;
    }
    if (!(it.days & monBit(lt.tm_wday)) || it.minute != minute || lastKey[i] == key) continue;
    lastKey[i] = key;
    out = it;
    return true;
  }
  return false;
}

}
