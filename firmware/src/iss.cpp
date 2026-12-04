#include "iss.h"
#include "config.h"
#include "weather.h"
#include "astro.h"
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <Preferences.h>

namespace {
  SemaphoreHandle_t mtx;
  TaskHandle_t      task = nullptr;
  Iss::Data         data;           // zdieľané (mtx)
  Iss::Data         work;           // pracovná kópia úlohy
  elsetrec          uiRec;          // dráha pre živú polohu (mtx)
  double            uiEpoch = 0;
  bool              uiOk = false;
  elsetrec          workRec;        // dráha pre výpočet preletov (len úloha)
  double            workEpoch = 0;
  char              l1[72], l2[72];
  volatile bool     recompute = true, fetchNow = false;
  Preferences       prefs;

  bool validTime() { return time(nullptr) > 1700000000; }

  void trimLine(String& s) {
    s.trim();
    if (s.length() > 69) s = s.substring(0, 69);
  }

  bool apply(const char* a, const char* b) {
    elsetrec r;
    double ep;
    if (!IssCalc::parseTle(a, b, r, ep)) return false;
    strlcpy(l1, a, sizeof(l1));
    strlcpy(l2, b, sizeof(l2));
    workRec = r;
    workEpoch = ep;
    xSemaphoreTake(mtx, portMAX_DELAY);
    uiRec = r;
    uiEpoch = ep;
    uiOk = true;
    data.tle = true;
    data.tleEpoch = (time_t)((ep - 2440587.5) * 86400.0);
    xSemaphoreGive(mtx);
    return true;
  }

  bool get(const char* url, String& body) {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.setTimeout(10000);
    http.setUserAgent("ESP32-InternetRadio/1.0");
    if (!http.begin(client, url)) return false;
    int code = http.GET();
    if (code == 200) body = http.getString();
    else Serial.printf("[iss] HTTP %d (%s)\n", code, url);
    http.end();
    return code == 200;
  }

  bool fetch() {
    String body;
    // 1) CelesTrak – 3 riadky: názov, riadok 1, riadok 2
    if (get("https://celestrak.org/NORAD/elements/gp.php?CATNR=25544&FORMAT=TLE", body)) {
      int p1 = body.indexOf("\n1 "), p2 = body.indexOf("\n2 ");
      if (body.startsWith("1 ")) p1 = -1;
      if (p1 >= -1 && p2 > 0) {
        String a = body.substring(p1 + 1, body.indexOf('\n', p1 + 1));
        String b = body.substring(p2 + 1);
        int e = b.indexOf('\n');
        if (e > 0) b = b.substring(0, e);
        trimLine(a); trimLine(b);
        if (apply(a.c_str(), b.c_str())) return true;
      }
      Serial.println("[iss] CelesTrak: chybne TLE");
    }
    // 2) záloha – JSON {"line1": "...", "line2": "..."}
    if (get("https://tle.ivanstanojevic.me/api/tle/25544", body)) {
      JsonDocument doc;
      if (!deserializeJson(doc, body)) {
        String a = doc["line1"] | "", b = doc["line2"] | "";
        trimLine(a); trimLine(b);
        if (apply(a.c_str(), b.c_str())) return true;
      }
    }
    return false;
  }

  void compute() {
    time_t now = time(nullptr);
    float la = Weather::lat(), lo = Weather::lon();
    work.count = IssCalc::findPasses(workRec, workEpoch, now, 48, la, lo, work.pass,
                                     Iss::MAX_PASSES, 10);
    work.computed = now;
    Serial.printf("[iss] %d preletov za 48 h\n", work.count);
  }

  void taskFn(void*) {
    // uložené TLE z flash – prelety sú k dispozícii aj bez internetu
    String a = prefs.getString("l1", ""), b = prefs.getString("l2", "");
    time_t fetched = (time_t)prefs.getULong64("fetched", 0);
    if (a.length() && apply(a.c_str(), b.c_str())) {
      Serial.println("[iss] TLE z pamate");
      data.fetched = fetched;
    } else fetched = 0;

    uint32_t waitMs = 3000;
    for (;;) {
      ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(waitMs));
      waitMs = data.computed ? 60000 : 5000;
      if (!validTime()) continue;
      time_t now = time(nullptr);
      bool have = uiOk;

      // stiahni nové TLE každých 12 h (alebo keď chýba / na požiadanie)
      bool stale = !have || fetchNow || now - fetched > 12 * 3600 || fetched > now;
      static uint32_t lastTry = 0;
      if (stale && WiFi.status() == WL_CONNECTED &&
          (fetchNow || !lastTry || millis() - lastTry > (have ? 3600000UL : 120000UL))) {
        fetchNow = false;
        lastTry = millis();
        bool ok = fetch();
        xSemaphoreTake(mtx, portMAX_DELAY);
        data.error = !ok;
        if (ok) data.fetched = now;
        xSemaphoreGive(mtx);
        if (ok) {
          fetched = now;
          prefs.putString("l1", l1);
          prefs.putString("l2", l2);
          prefs.putULong64("fetched", (uint64_t)now);
          recompute = true;
          Serial.println("[iss] nove TLE");
        }
      }
      if (!uiOk) continue;

      // prepočítaj prelety: nové TLE, nová poloha, prvý prelet skončil, alebo raz za 6 h
      xSemaphoreTake(mtx, portMAX_DELAY);
      bool passed = data.count && now > data.pass[0].los;
      bool old = now - data.computed > 6 * 3600;
      xSemaphoreGive(mtx);
      bool none = data.count == 0 && now - data.computed > 1800;   // nič – skús o 30 min
      if (recompute || passed || old || none) {
        recompute = false;
        compute();
        xSemaphoreTake(mtx, portMAX_DELAY);
        work.tle = data.tle; work.error = data.error; work.tleEpoch = data.tleEpoch;
        work.fetched = data.fetched;
        work.gen = data.gen + 1;
        data = work;
        xSemaphoreGive(mtx);
      }
    }
  }
}

namespace Iss {

void begin() {
  mtx = xSemaphoreCreateMutex();
  prefs.begin("iss", false);
  xTaskCreatePinnedToCore(taskFn, "iss", 16384, nullptr, 1, &task, 0);
}

uint32_t gen() {
  if (!mtx) return 0;
  xSemaphoreTake(mtx, portMAX_DELAY);
  uint32_t g = data.gen;
  xSemaphoreGive(mtx);
  return g;
}

void get(Data& out) {
  if (!mtx) return;
  xSemaphoreTake(mtx, portMAX_DELAY);
  out = data;
  xSemaphoreGive(mtx);
}

bool look(time_t t, IssCalc::Look& out) {
  if (!mtx) return false;
  xSemaphoreTake(mtx, portMAX_DELAY);
  bool ok = uiOk && IssCalc::look(uiRec, uiEpoch, t, Weather::lat(), Weather::lon(), out);
  xSemaphoreGive(mtx);
  return ok;
}

void locationChanged() { recompute = true; if (task) xTaskNotifyGive(task); }
void refresh()         { fetchNow = true;  if (task) xTaskNotifyGive(task); }

}
