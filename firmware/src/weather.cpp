#include "weather.h"
#include "config.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include "i18n.h"

namespace {
  SemaphoreHandle_t mtx;
  TaskHandle_t      task = nullptr;
  Weather::Data     data;
  float  gLat = WEATHER_DEFAULT_LAT, gLon = WEATHER_DEFAULT_LON;
  String gPlace = WEATHER_DEFAULT_NAME;
  Preferences prefs;

  bool fetch(Weather::Data& out) {
    char url[400];
    snprintf(url, sizeof(url),
      "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
      "&current=temperature_2m,relative_humidity_2m,apparent_temperature,"
      "weather_code,wind_speed_10m,is_day"
      "&daily=weather_code,temperature_2m_max,temperature_2m_min"
      "&timezone=auto&forecast_days=4", gLat, gLon);

    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.useHTTP10(true);             // bez "chunked" – dá sa čítať priamo
    http.setTimeout(10000);
    http.setUserAgent("ESP32-InternetRadio/1.0");
    if (!http.begin(client, url)) return false;
    int code = http.GET();
    if (code != 200) {
      Serial.printf("[pocasie] HTTP %d\n", code);
      http.end();
      return false;
    }

    JsonDocument filter;
    filter["current"]["temperature_2m"] = true;
    filter["current"]["relative_humidity_2m"] = true;
    filter["current"]["apparent_temperature"] = true;
    filter["current"]["weather_code"] = true;
    filter["current"]["wind_speed_10m"] = true;
    filter["current"]["is_day"] = true;
    filter["daily"] = true;

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, http.getStream(),
                                               DeserializationOption::Filter(filter));
    http.end();
    if (err) {
      Serial.printf("[pocasie] JSON chyba: %s\n", err.c_str());
      return false;
    }
    JsonObject c = doc["current"];
    if (c.isNull()) return false;
    out.temp     = c["temperature_2m"] | 0.0f;
    out.feels    = c["apparent_temperature"] | out.temp;
    out.humidity = c["relative_humidity_2m"] | 0;
    out.wind     = c["wind_speed_10m"] | 0.0f;
    out.code     = c["weather_code"] | 0;
    out.isDay    = (c["is_day"] | 1) != 0;

    JsonObject d = doc["daily"];
    JsonArray times = d["time"];
    out.days = 0;
    for (size_t i = 0; i < times.size() && i < 4; i++) {
      Weather::Day& day = out.day[i];
      strlcpy(day.date, times[i] | "", sizeof(day.date));
      day.code = d["weather_code"][i] | 0;
      day.tMax = d["temperature_2m_max"][i] | 0.0f;
      day.tMin = d["temperature_2m_min"][i] | 0.0f;
      out.days++;
    }
    out.valid = true;
    return true;
  }

  void taskFn(void*) {
    uint32_t waitMs = 0;
    for (;;) {
      // čaká na uplynutie intervalu alebo na Weather::refresh()
      ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(waitMs));
      if (WiFi.status() != WL_CONNECTED) { waitMs = 10000; continue; }

      Weather::Data d;
      xSemaphoreTake(mtx, portMAX_DELAY);
      d = data;
      xSemaphoreGive(mtx);

      uint32_t startGen = d.gen;
      if (fetch(d)) {
        bool stale;
        d.gen = startGen + 1;
        d.fetchedMs = millis();
        xSemaphoreTake(mtx, portMAX_DELAY);
        stale = data.gen != startGen;      // medzitým sa zmenila poloha
        if (!stale) data = d;
        xSemaphoreGive(mtx);
        if (stale) { waitMs = 0; continue; }
        Serial.printf("[pocasie] %.1f C, kod %d, %s\n", d.temp, d.code,
                      d.isDay ? "den" : "noc");
        waitMs = WEATHER_REFRESH_MIN * 60000UL;
      } else {
        waitMs = 60000;                  // chyba – skús o minútu
      }
    }
  }
}

namespace Weather {

void begin() {
  mtx = xSemaphoreCreateMutex();
  prefs.begin("weather", false);
  gLat   = prefs.getFloat("lat", WEATHER_DEFAULT_LAT);
  gLon   = prefs.getFloat("lon", WEATHER_DEFAULT_LON);
  gPlace = prefs.getString("name", WEATHER_DEFAULT_NAME);
  xTaskCreatePinnedToCore(taskFn, "weather", 12288, nullptr, 1, &task, 0);
}

Data get() {
  Data d;
  if (!mtx) return d;
  xSemaphoreTake(mtx, portMAX_DELAY);
  d = data;
  xSemaphoreGive(mtx);
  return d;
}

void refresh() { if (task) xTaskNotifyGive(task); }

void setLocation(float la, float lo, const String& name) {
  xSemaphoreTake(mtx, portMAX_DELAY);
  gLat = la; gLon = lo; gPlace = name;
  data.valid = false;                 // staré údaje patria inému miestu
  data.gen++;
  xSemaphoreGive(mtx);
  prefs.putFloat("lat", la);
  prefs.putFloat("lon", lo);
  prefs.putString("name", name);
  refresh();
}

float lat() { return gLat; }
float lon() { return gLon; }
String place() {
  xSemaphoreTake(mtx, portMAX_DELAY);
  String p = gPlace;
  xSemaphoreGive(mtx);
  return p;
}

const char* describe(int c) {
  switch (c) {
    case 0:  return L("Jasno", "Jasno", "Clear sky");
    case 1:  return L("Prevažne jasno", "Skoro jasno", "Mainly clear");
    case 2:  return L("Polojasno", "Polojasno", "Partly cloudy");
    case 3:  return L("Zamračené", "Zataženo", "Overcast");
    case 45: case 48: return L("Hmla", "Mlha", "Fog");
    case 51: case 53: case 55: return L("Mrholenie", "Mrholení", "Drizzle");
    case 56: case 57: return L("Mrznúce mrholenie", "Mrznoucí mrholení", "Freezing drizzle");
    case 61: return L("Slabý dážď", "Slabý déšť", "Light rain");
    case 63: return L("Dážď", "Déšť", "Rain");
    case 65: return L("Silný dážď", "Silný déšť", "Heavy rain");
    case 66: case 67: return L("Mrznúci dážď", "Mrznoucí déšť", "Freezing rain");
    case 71: return L("Slabé sneženie", "Slabé sněžení", "Light snow");
    case 73: return L("Sneženie", "Sněžení", "Snow");
    case 75: return L("Husté sneženie", "Husté sněžení", "Heavy snow");
    case 77: return L("Snehové zrná", "Sněhová zrna", "Snow grains");
    case 80: case 81: return L("Prehánky", "Přeháňky", "Showers");
    case 82: return L("Silné prehánky", "Silné přeháňky", "Heavy showers");
    case 85: case 86: return L("Snehové prehánky", "Sněhové přeháňky", "Snow showers");
    case 95: return L("Búrka", "Bouřka", "Thunderstorm");
    case 96: case 99: return L("Búrka s krúpami", "Bouřka s kroupami", "Storm with hail");
    default: return "?";
  }
}

}
