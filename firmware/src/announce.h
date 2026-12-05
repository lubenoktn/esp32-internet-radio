#pragma once
#include <Arduino.h>
#include <time.h>

// Oznam z webu (od verzie 11.7): na webe napíšeš text (alebo klikneš na
// rýchlu hlášku), rádio stíši stanicu, zaznie gong, prečíta text (Google TTS,
// jazyk podľa rozhrania SK/CZ/EN) a ukáže ho veľkým písmom na displeji.
// Funguje aj pri vypnutom rádiu a v nočnom režime. Bez internetu aspoň gong + displej.
namespace Announce {
  static const int QUICK_MAX = 8;      // rýchlych hlášok najviac
  static const int TEXT_MAX = 150;     // znakov oznamu (limit Google TTS ~200 bajtov)

  struct Settings {
    uint8_t vol = 0;                   // hlasitosť oznamu, 0 = ako rádio (aspoň 8)
    bool    gong = true;               // gong pred hláškou
    bool    voice = true;              // prečítať text (inak len gong + displej)
    String  quick[QUICK_MAX];          // rýchle hlášky
    uint8_t quickN = 0;
    bool    quickCustom = false;       // false = predvolené podľa jazyka
  };

  void     begin();                    // po LittleFS (Stations::begin)
  Settings get();
  void     set(const Settings& s);
  void     resetQuick();               // späť na predvolené rýchle hlášky

  // Web: vyhlásiť text / zopakovať posledný. false = nie je čo opakovať.
  void request(const String& textUtf8);
  bool repeat();
  // Hlavná slučka: true = treba vyhlásiť 'text' (raz na každú požiadavku)
  bool take(String& text);

  const String& lastText();
  time_t        lastAt();              // kedy (0 = ešte nebolo)
  const char*   gongPath();            // súbor s gongom, nullptr = nie je
}
