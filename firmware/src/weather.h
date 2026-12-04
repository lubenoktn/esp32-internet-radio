#pragma once
#include <Arduino.h>

// Počasie z Open-Meteo (https://open-meteo.com) – zadarmo, bez kľúča.
// Sťahuje sa na pozadí každých WEATHER_REFRESH_MIN minút.
namespace Weather {
  struct Day {
    char  date[11];     // "2026-12-03"
    int   code;         // WMO kód počasia
    float tMax, tMin;
  };
  struct Data {
    bool     valid = false;
    uint32_t gen = 0;           // zvýši sa pri každom novom načítaní
    uint32_t fetchedMs = 0;
    float    temp = 0, feels = 0, wind = 0;
    int      humidity = 0;
    int      code = 0;
    bool     isDay = true;
    int      days = 0;
    Day      day[4];
  };

  void begin();                 // spustí úlohu na pozadí (po pripojení WiFi)
  Data get();                   // kópia posledných údajov
  void refresh();               // stiahnuť hneď

  // Poloha (ukladá sa do flash)
  void setLocation(float lat, float lon, const String& name);
  float  lat();
  float  lon();
  String place();               // názov miesta (UTF-8)

  // Popis kódu počasia po slovensky (UTF-8, s diakritikou)
  const char* describe(int code);
}
