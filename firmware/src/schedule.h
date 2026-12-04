#pragma once
#include <Arduino.h>
#include <time.h>

// Plánované prepnutie stanice (od verzie 11.5).
// Na webe sa nastaví: kedy (jednorazovo dátum + čas, alebo opakovane vo vybrané
// dni v týždni), na ktorú stanicu a či má rádio aj zapnúť, keď nehrá.
// Jednorazový plán sa po vykonaní (alebo keď sa zmešká) sám zmaže.
// Uložené v NVS "sched" / "list" (JSON). Čas je miestny (SEČ / SELČ).
namespace Schedule {
  static const int MAX = 12;

  struct Item {
    uint16_t id = 0;
    bool     once = true;     // true = jednorazovo, false = opakovane
    uint16_t year = 0;        // jednorazovo: dátum
    uint8_t  month = 0, day = 0;
    uint8_t  days = 0;        // opakovane: bity 1 = pondelok ... 64 = nedeľa
    uint16_t minute = 0;      // čas: minúty od polnoci
    bool     powerOn = false; // aj zapnúť, keď rádio nehrá (vypnuté / zastavené / uspané)
    String   url;             // stanica – hľadá sa podľa adresy (poradie sa môže zmeniť)
    String   name;
  };

  void begin();
  int  count();
  const Item& get(int i);
  // Pridá plán, vráti chybu (nullptr = OK)
  const char* add(Item it);
  bool remove(uint16_t id);
  // Najbližšie spustenie (0 = už nebude / neznámy čas)
  time_t next(const Item& it, time_t now);
  // Volať raz za sekundu: true = teraz spustiť plán "out" (jednorazový sa už zmazal)
  bool poll(time_t now, Item& out);
}
