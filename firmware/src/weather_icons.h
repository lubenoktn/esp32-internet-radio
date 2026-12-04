#pragma once
#include <Adafruit_GFX.h>

// Kreslenie ikon počasia (slnko, mesiac, oblaky, dážď, sneh, búrka, hmla).
// Kreslí sa do ľubovoľného Adafruit_GFX – typicky do GFXcanvas16 (sprite),
// ktorý sa potom naraz pošle na displej, takže animácia nebliká.
//
//  code  – WMO kód počasia z Open-Meteo
//  isDay – deň (slnko) / noc (mesiac a hviezdy)
//  cx,cy – stred ikony, size – šírka ikony v pixeloch (cca)
//  t     – čas v ms (animácia); pre statickú ikonu daj 0
//  bg    – farba pozadia (na vykrojenie mesiaca)
namespace WeatherIcons {
  void draw(Adafruit_GFX& g, int code, bool isDay, int cx, int cy, int size,
            uint32_t t, uint16_t bg);
}
