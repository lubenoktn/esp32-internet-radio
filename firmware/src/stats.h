#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

class WebServer;

// Štatistiky počúvania (od verzie 11.12).
// Hlavná slučka raz za sekundu zavolá tick(): keď rádio naozaj hrá stanicu,
// pripočíta sekundu tej stanici, dnešnému dňu, hodine dňa a dňu v týždni.
// Uložené v LittleFS /stats.json – do flash sa zapisuje najviac raz za
// SAVE_EVERY_MS (a pri zastavení / aktualizácii), aby sa pamäť neopotrebovala.
// Web: záložka Štatistiky (GET /api/stats, POST /api/stats/reset).
namespace Stats {
  static const int      MAX_ENTRIES = 64;    // pamätá si aj zmazané stanice
  static const int      DAYS = 31;            // denný prehľad za posledný mesiac
  static const uint32_t SAVE_EVERY_MS = 10UL * 60 * 1000;

  void begin();
  // raz za sekundu; active = stanica práve hrá (nie stop, vypnuté, uspané)
  void tick(bool active, const String& name, const String& url);
  void loop();                       // odložené uloženie
  void saveNow();                    // napr. pred aktualizáciou firmvéru
  void reset();
  void toJson(JsonObject o);         // celé štatistiky (web aj záloha)
  void attachWeb(WebServer& server);
}
