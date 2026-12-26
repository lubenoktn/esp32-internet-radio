#pragma once
#include "config.h"

// Izbová teplota a vlhkosť zo senzora AHT20 (I2C, adresa 0x38).
// LEN vo variante firmvéru "AHT20" (prostredie esp32s3-aht20, ROOM_SENSOR = 1).
// V hlavnom firmvéri je ROOM_SENSOR 0 a nič z tohto sa neprekladá.
// Návod: docs/aht20.md
#if ROOM_SENSOR
#include <Arduino.h>

class WebServer;

namespace RoomSensor {
  struct Data {
    bool     valid = false;     // senzor odpovedá a hodnoty sú čerstvé
    float    temp = 0;          // °C, už s korekciou
    float    hum = 0;           // %, už s korekciou
    uint32_t gen = 0;           // zvýši sa, keď sa zmení zobrazená hodnota
  };

  void begin();                 // I2C + korekcia z NVS
  void loop();                  // volať v každom loop(); nečaká na meranie
  const Data& get();
  void attachWeb(WebServer& server);   // /api/room, /api/room/set
}
#endif
