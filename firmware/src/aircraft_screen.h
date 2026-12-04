#pragma once
#include <Adafruit_GFX.h>
#include "aircraft.h"

// Rozloženie obrazovky "Lietadlá" (240 x 240, pod hlavičkou):
//   vľavo radar (sprite RADAR x RADAR, kreslí sa ~15x za sekundu),
//   vpravo zoznam najbližších lietadiel, dole detail vybraného.
// Zoznam a detail sa kreslia priamo na displej len pri zmene.
namespace AircraftScreen {
  const int RADAR = 132;          // veľkosť spritu radaru (štvorec)
  const int LIST_X = RADAR + 2;   // začiatok zoznamu
  const int ROW_H = 26;           // výška riadku zoznamu

  int radarY(int top);            // y radaru na displeji
  int detailY(int top);           // y detailu

  void drawRadar(Adafruit_GFX& s, const Aircraft::Data& d, int sel, uint32_t nowMs,
                 uint16_t radiusKm, uint16_t bg);
  // first – prvý zobrazený riadok (upraví sa tak, aby bol 'sel' vidieť)
  void drawList(Adafruit_GFX& g, int W, int top, const Aircraft::Data& d, int sel,
                int& first, uint16_t bg);
  void drawDetail(Adafruit_GFX& g, int W, int H, int top, const Aircraft::Data& d,
                  int sel, uint16_t radiusKm, const char* placeAscii, uint16_t bg);
}
