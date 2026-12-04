#pragma once
#include <Adafruit_GFX.h>

// Šetrič obrazovky (od verzie 8) a nočné hodiny.
//
// Šetriče kreslia priamo na displej len to, čo sa zmenilo (vločky, hviezdy),
// a pozadie si pamätajú v sprite 'buf' (240 x 240, v PSRAM). Keď vločka
// odletí, pixely sa obnovia z pozadia – vločky tak môžu letieť aj cez text.
// Analógové hodiny sa kreslia celé do 'buf' raz za sekundu a pošlú sa naraz.
//
// Všetky texty v Info sú už prevedené pre displej (toLcd) – tu sa neprevádzajú.
namespace SaverScreen {
  enum Kind : uint8_t { NONE = 0, SNOW = 1, STARS = 2, ANALOG_CLOCK = 3 };

  struct Info {
    bool  timeOk = false;
    int   hh = 0, mm = 0, ss = 0;
    const char* weekday = "";   // "Štvrtok" (prevedené)
    const char* date = "";      // "3.12."
    bool  hasTemp = false;
    int   temp = 0;
    int   wcode = 0;            // WMO kód počasia
    bool  isDay = false;
    float moonElong = 180;      // fáza Mesiaca: 0 nov, 90 prvá štvrť, 180 spln, 270 posledná
    int   snow = 2;             // hustota snehu 1..3 (podľa počasia)
  };

  // Hustota snehu z kódu počasia: 0 = nesneží, 1 slabé, 2 stredné, 3 husté
  int snowLevel(int wmoCode);

  // Začne šetrič (nakreslí celú obrazovku). buf musí mať rozmer displeja.
  void start(Adafruit_GFX& tft, GFXcanvas16& buf, Kind k, const Info& in, uint32_t ms);
  // Volať často z loop() – samo si stráži počet snímok za sekundu
  void frame(Adafruit_GFX& tft, GFXcanvas16& buf, const Info& in, uint32_t ms);
  Kind kind();

  // Nočné hodiny: veľké číslice, dátum, teplota. Kreslí sa priamo na displej.
  void nightStart(Adafruit_GFX& tft, int W, int H, const Info& in);
  void nightTick(Adafruit_GFX& tft, const Info& in);     // raz za sekundu
}
