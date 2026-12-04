#pragma once
#include <Arduino.h>

class WebServer;

// Aktualizácia firmvéru cez WiFi (od verzie 7)
//
//  1. Z webovej stránky rádia (záložka Systém): nahráš firmware.bin.
//  2. Z VS Code / PlatformIO: prostredie "esp32s3-wifi" -> Upload (espota).
//
// Nový program sa zapisuje do druhej, voľnej pozície vo flash (OTA slot).
// Prepne sa naň až keď je celý zapísaný a skontrolovaný (kontrolný súčet
// SHA-256). Kým sa to nestane, rádio beží ďalej so starou verziou.
// Ak by sa nová verzia po štarte opakovane zrútila, rádio sa samo vráti
// k predchádzajúcej. Stanice, WiFi a nastavenia sú inde – nemenia sa.
namespace Ota {
  struct Hooks {
    void (*before)();   // začína sa nahrávať: zastav zvuk, ulož nastavenia
    void (*after)();    // nahrávanie zlyhalo: obnov zvuk a obrazovku
  };

  void bootCheck();                 // čo najskôr v setup() (pred UI)
  void attachWeb(WebServer& server);// pridá /api/ota... (volá WebUI::begin)
  void begin(const Hooks& hooks);   // po pripojení WiFi: ArduinoOTA (port 3232)
  void loop();                      // volať v každom loop()
  bool busy();                      // práve prebieha aktualizácia
  const char* version();            // verzia firmvéru, napr. "8.0"
}
