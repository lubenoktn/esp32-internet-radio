#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <time.h>

// Rodinný kalendár (od verzie 11.14, režim pre seniorov).
// Rádio si každých 30 minút stiahne kalendár vo formáte iCal (.ics) z tajnej adresy
// (Google Kalendár: Nastavenia kalendára -> „Tajná adresa vo formáte iCal“)
// a pripomenie udalosti: deň vopred o 18:00 a v deň udalosti N minút pred začiatkom,
// celodenné (narodeniny, meniny) v deň udalosti v nastavený čas.
// Opakované udalosti: denne / týždenne (aj viac dní) / mesačne (rovnaký deň) / ročne,
// s INTERVAL, COUNT, UNTIL, EXDATE a presunutými výskytmi (RECURRENCE-ID).
// Pamätá si len najbližšie 3 dni (najviac MAX_EVENTS výskytov).
namespace FamilyCal {
  static const int MAX_EVENTS = 40;

  void begin();                          // po Senior::begin(), spustí úlohu na pozadí
  void setSource(bool on, const String& url);   // zmena z webu
  void refresh();                        // stiahnuť hneď
  // Raz za sekundu: true = teraz pripomenúť (text na displej, hlas, riadok „kedy“)
  bool poll(time_t now, String& text, String& speech, String& when);
  void toJson(JsonObject o);             // stav + najbližšie udalosti (web)
}
