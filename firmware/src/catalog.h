#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

class WebServer;

// Katalóg staníc priamo na rádiu (od verzie 11.13).
// Menu -> Katalóg -> Žánre / Krajiny -> vybraná položka -> najobľúbenejšie
// stanice z radio-browser.info (rovnaký katalóg ako na webe). Ktoré žánre a
// krajiny sú v menu, sa upravuje na webe (záložka Katalóg). Uložené v LittleFS
// /catalog.json. Sťahovanie beží na pozadí (HTTPS, buffery v PSRAM – v11.10).
namespace Catalog {
  static const int MAX_ITEMS   = 48;   // v jednej skupine (žánre / krajiny)
  static const int MAX_RESULTS = 30;   // staníc v zozname na displeji

  // Položka menu: žáner (v = tag, napr. "jazz") alebo krajina
  // (v = kód krajiny "BR", alebo "US/Hawaii" = krajina + štát).
  // n = vlastný názov (prázdny = názov podľa jazyka rozhrania).
  struct Item { String v, n; };
  struct Result { String name, url, info; };

  enum State : uint8_t { IDLE, LOADING, DONE, EMPTY, FAILED };

  void begin();
  int  count(bool country);
  String label(bool country, int i);       // názov pre displej (UTF-8)

  // Stiahne stanice pre položku na pozadí; stav cez state()
  void request(bool country, int i);
  State state();
  String lastError();                      // prečo sa nepodarilo (napr. "HTTP 503; connection refused")
  int  results();
  const Result& result(int i);             // platí, kým nezačne ďalšie sťahovanie

  void reset();                            // predvolené žánre a krajiny
  void toJson(JsonObject o);               // {g:[{v,n}], c:[{v,n}]} – web aj záloha
  bool fromJson(JsonObjectConst o);        // nahradí zoznamy a uloží
  void attachWeb(WebServer& server);
}
