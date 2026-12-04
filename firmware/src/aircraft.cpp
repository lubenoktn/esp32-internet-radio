#include "aircraft.h"
#include "config.h"
#include "weather.h"
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <math.h>
#include <esp_heap_caps.h>
#include <initializer_list>

namespace {
  SemaphoreHandle_t mtx;
  TaskHandle_t      task = nullptr;
  Aircraft::Data    data;            // zdieľané (chránené mtx)
  Aircraft::Data    work;            // pracovná kópia úlohy na pozadí
  uint16_t          gRadius = AIR_RADIUS_KM_DEFAULT;
  bool              gHideGround = true;
  volatile bool     uiActive = false;
  volatile uint32_t webUntil = 0;
  volatile bool     force = false;
  Preferences       prefs;

  bool active() { return uiActive || (int32_t)(webUntil - millis()) > 0; }

  void copyTrim(char* dst, size_t n, const char* src) {
    while (*src == ' ') src++;
    strlcpy(dst, src, n);
    for (int i = strlen(dst) - 1; i >= 0 && dst[i] == ' '; i--) dst[i] = 0;
  }

  // Zaradí lietadlo; pri plnom zozname nahradí najvzdialenejšie
  void insert(Aircraft::Data& d, const Aircraft::Plane& p) {
    if (d.count < Aircraft::MAX) { d.p[d.count++] = p; return; }
    int far = 0;
    for (int i = 1; i < d.count; i++) if (d.p[i].dist > d.p[far].dist) far = i;
    if (p.dist < d.p[far].dist) d.p[far] = p;
  }

  void sortByDist(Aircraft::Data& d) {
    for (int i = 1; i < d.count; i++) {
      Aircraft::Plane t = d.p[i];
      int j = i - 1;
      while (j >= 0 && d.p[j].dist > t.dist) { d.p[j + 1] = d.p[j]; j--; }
      d.p[j + 1] = t;
    }
  }

  // peek() s čakaním – dáta zo siete chodia po kúskoch
  int peekWait(Stream& s, uint32_t timeoutMs) {
    uint32_t t = millis();
    do {
      int c = s.peek();
      if (c >= 0) return c;
      delay(5);
    } while (millis() - t < timeoutMs);
    return -1;
  }

  // Stiahne a spracuje zoznam po jednom lietadle (malá spotreba pamäte,
  // funguje aj pri stovkách lietadiel)
  bool fetch(const char* url, Aircraft::Data& out, float lat0, float lon0,
             uint16_t radius, bool hideGround) {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.useHTTP10(true);
    http.setTimeout(10000);
    http.setUserAgent("ESP32-InternetRadio/1.0");
    if (!http.begin(client, url)) return false;
    int code = http.GET();
    if (code != 200) {
      Serial.printf("[lietadla] HTTP %d (%s), volna RAM %u kB, najvacsi blok %u kB\n", code, url,
                    (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) >> 10),
                    (unsigned)(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL) >> 10));
      http.end();
      return false;
    }
    Stream& s = http.getStream();
    s.setTimeout(8000);
    if (!s.find("\"ac\":[")) { http.end(); return false; }

    JsonDocument filter;
    for (const char* k : { "hex", "flight", "r", "t", "category", "alt_baro", "alt_geom",
                           "gs", "track", "true_heading", "lat", "lon", "baro_rate",
                           "geom_rate", "seen_pos" })
      filter[k] = true;

    const float kx = cosf(lat0 * (float)DEG_TO_RAD) * 111.32f;
    const uint32_t t0 = millis();
    out.count = 0;
    out.total = 0;
    bool ok = false;

    for (;;) {
      int c = peekWait(s, 8000);
      if (c < 0) break;                               // spojenie skončilo
      if (c == ']') { ok = true; break; }             // koniec zoznamu
      if (c != '{') { s.read(); continue; }           // čiarka, medzera, nový riadok

      JsonDocument doc;
      if (deserializeJson(doc, s, DeserializationOption::Filter(filter))) break;
      JsonObject o = doc.as<JsonObject>();
      if (o["lat"].isNull() || o["lon"].isNull()) continue;

      const char* type = o["t"] | "";
      const char* cat  = o["category"] | "";
      if (!strcmp(type, "TWR") || !strcmp(type, "GND") || cat[0] == 'C')
        continue;                                     // veže a vozidlá na letisku

      Aircraft::Plane p = {};
      JsonVariant ab = o["alt_baro"];
      if (ab.is<const char*>()) {                     // "ground"
        p.ground = true; p.hasAlt = true; p.altFt = 0;
      } else if (ab.is<float>()) {
        p.hasAlt = true; p.altFt = ab.as<int32_t>();
      } else if (o["alt_geom"].is<float>()) {
        p.hasAlt = true; p.altFt = o["alt_geom"].as<int32_t>();
      }
      if (p.ground && hideGround) continue;

      float la = o["lat"].as<float>(), lo = o["lon"].as<float>();
      p.x = (lo - lon0) * kx;
      p.y = (la - lat0) * 110.574f;
      p.dist = sqrtf(p.x * p.x + p.y * p.y);
      if (p.dist > radius) continue;
      int b = (int)lroundf(atan2f(p.x, p.y) * (float)RAD_TO_DEG);
      p.bearing = (b + 360) % 360;

      copyTrim(p.hex, sizeof(p.hex), o["hex"] | "");
      copyTrim(p.call, sizeof(p.call), o["flight"] | "");
      if (!p.call[0]) copyTrim(p.call, sizeof(p.call), o["r"] | "");
      if (!p.call[0]) strlcpy(p.call, p.hex, sizeof(p.call));
      copyTrim(p.type, sizeof(p.type), type);
      for (char* q = p.call; *q; q++) *q = toupper(*q);

      p.speed = (o["gs"] | 0.0f) * 1.852f;
      if (o["track"].is<float>())             { p.track = o["track"].as<float>(); p.hasTrack = true; }
      else if (o["true_heading"].is<float>()) { p.track = o["true_heading"].as<float>(); p.hasTrack = true; }
      p.vrate = constrain((int)(o["baro_rate"] | (o["geom_rate"] | 0)), -32000, 32000);
      float seen = o["seen_pos"] | 0.0f;
      p.seenMs = t0 - (uint32_t)(constrain(seen, 0.0f, 120.0f) * 1000);

      out.total++;
      insert(out, p);
    }
    http.end();
    if (ok) sortByDist(out);
    return ok;
  }

  void taskFn(void*) {
    uint32_t last = 0;
    bool lastOk = false;
    for (;;) {
      ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000));
      if (!active() || WiFi.status() != WL_CONNECTED) continue;
      uint32_t interval = (lastOk ? AIR_REFRESH_S : 20) * 1000UL;
      if (!force && last && millis() - last < interval) continue;
      force = false;
      last = millis();

      float la = Weather::lat(), lo = Weather::lon();
      uint16_t radius = gRadius;
      bool hide = gHideGround;
      int nm = min(250, (int)ceilf(radius / 1.852f) + 1);   // API chce námorné míle

      xSemaphoreTake(mtx, portMAX_DELAY);
      uint32_t startGen = data.gen;
      xSemaphoreGive(mtx);

      char url[160];
      snprintf(url, sizeof(url), "https://api.adsb.lol/v2/point/%.4f/%.4f/%d", la, lo, nm);
      bool ok = fetch(url, work, la, lo, radius, hide);
      if (!ok) {
        snprintf(url, sizeof(url), "https://opendata.adsb.fi/api/v3/lat/%.4f/lon/%.4f/dist/%d",
                 la, lo, nm);
        ok = fetch(url, work, la, lo, radius, hide);
      }
      lastOk = ok;

      xSemaphoreTake(mtx, portMAX_DELAY);
      if (data.gen != startGen) {
        force = true;                 // medzitým sa zmenilo nastavenie – znova
      } else if (ok) {
        work.valid = true;
        work.error = false;
        work.gen = data.gen + 1;
        work.fetchedMs = millis();
        work.radiusKm = radius;
        data = work;
      } else {
        data.error = true;
        data.gen++;
      }
      xSemaphoreGive(mtx);
      if (ok) Serial.printf("[lietadla] %d v okruhu %u km\n", work.total, radius);
      else    Serial.println("[lietadla] server nedostupny");
    }
  }

  // Zahodí staré údaje a stiahne nové
  void invalidate() {
    xSemaphoreTake(mtx, portMAX_DELAY);
    data.valid = false;
    data.error = false;
    data.count = 0;
    data.gen++;
    xSemaphoreGive(mtx);
    force = true;
    if (task) xTaskNotifyGive(task);
  }
}

namespace Aircraft {

void begin() {
  mtx = xSemaphoreCreateMutex();
  prefs.begin("air", false);
  gRadius     = constrain(prefs.getUShort("radius", AIR_RADIUS_KM_DEFAULT), 5, AIR_RADIUS_KM_MAX);
  gHideGround = prefs.getBool("hideGnd", true);
  xTaskCreatePinnedToCore(taskFn, "aircraft", 12288, nullptr, 1, &task, 0);
}

void setActive(bool on) {
  if (on && !uiActive) {
    xSemaphoreTake(mtx, portMAX_DELAY);
    bool stale = data.valid && millis() - data.fetchedMs > 120000UL;
    bool old   = millis() - data.fetchedMs > AIR_REFRESH_S * 1000UL;
    if (stale) { data.valid = false; data.count = 0; data.gen++; }
    xSemaphoreGive(mtx);
    if (old || !data.valid) force = true;
    uiActive = true;
    if (task) xTaskNotifyGive(task);
  } else if (!on) {
    uiActive = false;
  }
}

void webTouch() {
  bool was = active();
  webUntil = millis() + 20000;
  if (!was && task) xTaskNotifyGive(task);
}

void locationChanged() { invalidate(); }

uint32_t gen() {
  if (!mtx) return 0;
  xSemaphoreTake(mtx, portMAX_DELAY);
  uint32_t g = data.gen;
  xSemaphoreGive(mtx);
  return g;
}

void get(Data& out) {
  if (!mtx) { out = Data(); return; }
  xSemaphoreTake(mtx, portMAX_DELAY);
  out = data;
  xSemaphoreGive(mtx);
}

uint16_t radiusKm() { return gRadius; }

void setRadiusKm(uint16_t km) {
  km = constrain(km, 5, AIR_RADIUS_KM_MAX);
  if (km == gRadius) return;
  gRadius = km;
  prefs.putUShort("radius", km);
  invalidate();
}

bool hideGround() { return gHideGround; }

void setHideGround(bool on) {
  if (on == gHideGround) return;
  gHideGround = on;
  prefs.putBool("hideGnd", on);
  invalidate();
}


}
