#pragma once
#include <Adafruit_GFX.h>
#include "weather.h"

// Rozloženie obrazovky "Počasie" (240 px na šírku, pod hlavičkou).
// Statická časť sa kreslí priamo na displej raz, animovaná ikona
// sa kreslí do spritu (GFXcanvas16) a posiela sa celá naraz.
namespace WeatherScreen {
  const int ICON_X = 0;
  const int ICON_W = 124;
  const int ICON_H = 104;
  int iconY(int top);

  // placeAscii / descAscii – texty už bez diakritiky
  void drawStatic(Adafruit_GFX& g, int W, int top, const Weather::Data& d,
                  const char* placeAscii, const char* descAscii, uint16_t bg);

  // Jedna snímka animovanej ikony do spritu veľkosti ICON_W x ICON_H
  void drawIconFrame(Adafruit_GFX& sprite, const Weather::Data& d, uint32_t t,
                     uint16_t bg);

  // Číslo so znakom stupňa, vráti šírku v pixeloch
  int printTemp(Adafruit_GFX& g, int x, int y, uint8_t size, int value,
                uint16_t color, bool draw = true);
}
