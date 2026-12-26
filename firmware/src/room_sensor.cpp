#include "room_sensor.h"
#if ROOM_SENSOR
#include "room_calc.h"
#include "i18n.h"
#include <Wire.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <math.h>

namespace {
  const uint8_t  ADDR       = 0x38;
  const uint32_t MEASURE_MS = 90;       // meranie trvá asi 80 ms
  const uint32_t MISSING_MS = 30000;    // ako často hľadať senzor, ktorý neodpovedá
  const uint8_t  MAX_FAILS  = 3;        // toľko chýb po sebe = senzor je odpojený

  Preferences prefs;                    // NVS "room": tOff, hOff (desatiny)
  WebServer*  srv = nullptr;
  RoomSensor::Data data;
  float    rawT = 0, rawH = 0;          // namerané bez korekcie
  int16_t  tOff = 0, hOff = 0;          // korekcia v desatinách °C / %
  bool     measuring = false;
  uint8_t  fails = 0;
  uint32_t stepAt = 0;                  // kedy pokračovať

  bool send3(uint8_t a, uint8_t b, uint8_t c) {
    Wire.beginTransmission(ADDR);
    Wire.write(a); Wire.write(b); Wire.write(c);
    return Wire.endTransmission() == 0;
  }

  void busBegin() {
    Wire.begin(PIN_ROOM_SDA, PIN_ROOM_SCL, 100000);
    Wire.setTimeOut(20);                // chybný senzor nesmie zdržať rádio
  }

  bool startMeasure() {
    if (Wire.requestFrom(ADDR, (uint8_t)1) != 1) return false;
    uint8_t st = Wire.read();
    if (!(st & 0x08)) {                 // nie je kalibrovaný (po zapnutí)
      if (!send3(0xBE, 0x08, 0x00)) return false;
      delay(10);
    }
    return send3(0xAC, 0x33, 0x00);
  }

  bool readMeasure() {
    uint8_t b[7];
    if (Wire.requestFrom(ADDR, (uint8_t)sizeof(b)) != sizeof(b)) return false;
    for (uint8_t& x : b) x = Wire.read();
    return RoomCalc::decode(b, rawT, rawH);
  }

  // Prepočíta zobrazované hodnoty; gen sa mení len pri viditeľnej zmene
  void publish(bool valid) {
    RoomSensor::Data n = data;
    n.valid = valid;
    n.temp = rawT + tOff / 10.0f;
    n.hum  = constrain(rawH + hOff / 10.0f, 0.0f, 100.0f);
    if (n.valid != data.valid || lroundf(n.temp * 10) != lroundf(data.temp * 10) ||
        lroundf(n.hum) != lroundf(data.hum)) n.gen++;
    data = n;
  }

  void failed() {
    if (fails < MAX_FAILS && ++fails == MAX_FAILS) {
      if (data.valid) Serial.println("[izba] AHT20 prestal odpovedat");
      publish(false);
    }
    Wire.end();                         // uvoľní aj zaseknutú zbernicu
    busBegin();
  }

  void sendRoom() {
    JsonDocument doc;
    doc["valid"] = data.valid;
    if (data.valid) {
      doc["temp"] = lroundf(data.temp * 10) / 10.0;
      doc["hum"]  = lroundf(data.hum);
    }
    doc["tOff"] = tOff / 10.0;
    doc["hOff"] = hOff / 10.0;
    doc["sda"]  = PIN_ROOM_SDA;
    doc["scl"]  = PIN_ROOM_SCL;
    String out;
    serializeJson(doc, out);
    srv->sendHeader("Cache-Control", "no-store");
    srv->send(200, "application/json; charset=utf-8", out);
  }

  // Číslo z webu v desatinách; false = nie je to číslo alebo je mimo rozsahu
  bool parseOff(const String& s, float limit, int16_t& out) {
    char* end = nullptr;
    float v = strtof(s.c_str(), &end);
    if (end == s.c_str() || *end || !(fabsf(v) <= limit)) return false;
    out = (int16_t)lroundf(v * 10);
    return true;
  }

  void setRoom() {
    int16_t t = tOff, h = hOff;
    if ((srv->hasArg("t") && !parseOff(srv->arg("t"), 10, t)) ||
        (srv->hasArg("h") && !parseOff(srv->arg("h"), 20, h))) {
      srv->send(400, "text/plain; charset=utf-8",
                L("Korekcia môže byť najviac ±10 °C a ±20 %.", "Korekce může být nejvýše ±10 °C a ±20 %.",
                  "The correction can be at most ±10 °C and ±20 %."));
      return;
    }
    tOff = t; hOff = h;
    prefs.putShort("tOff", tOff);
    prefs.putShort("hOff", hOff);
    publish(data.valid);
    sendRoom();
  }
}

namespace RoomSensor {

void begin() {
  prefs.begin("room", false);
  tOff = constrain(prefs.getShort("tOff", 0), -100, 100);
  hOff = constrain(prefs.getShort("hOff", 0), -200, 200);
  busBegin();
  stepAt = millis() + 100;              // senzor potrebuje po zapnutí aspoň 40 ms
}

void loop() {
  uint32_t now = millis();
  if ((int32_t)(now - stepAt) < 0) return;
  if (!measuring) {
    measuring = startMeasure();
    if (measuring) { stepAt = now + MEASURE_MS; return; }
    failed();
  } else {
    measuring = false;
    if (readMeasure()) {
      if (!data.valid) Serial.printf("[izba] AHT20: %.1f C, %.0f %%\n", rawT, rawH);
      fails = 0;
      publish(true);
    } else failed();
  }
  stepAt = now + (fails >= MAX_FAILS ? MISSING_MS : ROOM_REFRESH_S * 1000UL);
}

const Data& get() { return data; }

void attachWeb(WebServer& server) {
  srv = &server;
  server.on("/api/room",     HTTP_GET,  sendRoom);
  server.on("/api/room/set", HTTP_POST, setRoom);
}

}
#endif
