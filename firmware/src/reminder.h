#pragma once
#include <Arduino.h>
#include <time.h>

// Pripomienky (od verzie 11.11).
// Na webe (záložka Oznam) sa zadá text a kedy: jednorazovo dátum + čas, alebo
// opakovane vo vybrané dni v týždni. V ten čas zaznie gong, rádio prečíta
// pripomienku a ukáže ju veľkým písmom na displeji – aj keď je vypnuté.
// Klik na gombík ju potvrdí; inak sa po N minútach zopakuje (najviac M-krát).
// V noci (nočný režim) len svieti na displeji bez zvuku, ak sa nezapne „aj v noci zvuk“.
// Uložené v NVS "pripom": "list" (JSON), "rep", "cnt", "night".
namespace Reminder {
  static const int MAX = 16;
  static const int TEXT_MAX = 100;     // znakov (pred textom sa číta „Pripomienka:“)

  struct Item {
    uint16_t id = 0;
    bool     once = true;              // true = jednorazovo, false = opakovane
    uint16_t year = 0;                 // jednorazovo: dátum
    uint8_t  month = 0, day = 0;
    uint8_t  days = 0;                 // opakovane: bity 1 = pondelok ... 64 = nedeľa
    uint16_t minute = 0;               // čas: minúty od polnoci
    String   text;
    bool     med = false;              // lieky (v11.14, režim pre seniorov): „Vzal som si“
  };

  struct Settings {
    uint8_t repeatMin = 5;             // nepotvrdená: zopakovať po N minútach (0 = neopakovať)
    uint8_t repeats = 3;               // koľkokrát najviac zopakovať
    bool    nightSound = false;        // aj v noci gong + hlas (inak len displej)
  };

  void begin();
  int  count();
  const Item& get(int i);
  const char* add(Item it);            // nullptr = OK, inak kód chyby
  bool remove(uint16_t id);
  time_t next(const Item& it, time_t now);   // 0 = už nebude
  bool poll(time_t now, Item& out);    // raz za sekundu: true = teraz pripomenúť "out"

  Settings settings();
  void     setSettings(const Settings& s);

  // Práve aktívna (nepotvrdená) pripomienka – riadi ju hlavná slučka, web ju ukazuje
  void   setActive(const String& text, time_t at, uint8_t left, bool med = false);
  void   clearActive();
  bool   active();
  const String& activeText();
  time_t activeAt();
  uint8_t activeLeft();                // koľko opakovaní ešte ostáva
  bool   activeMed();                  // aktívna pripomienka je na lieky (v11.14)
  // Web: potvrdiť (vybaví hlavná slučka)
  void   requestAck();
  bool   takeAck();
}
