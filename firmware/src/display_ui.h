#pragma once
#include <Arduino.h>
#include "weather.h"
#include "room_sensor.h"
#include "aircraft.h"
#include "iss_calc.h"

namespace UI {
  void begin();
  void setBacklight(uint8_t level);          // 0..255
  uint8_t backlight();                       // posledná nastavená úroveň
  // Kópia obrazu displeja pre náhľad na webe (v11.15): RGB565, riadok = 240 px.
  // gen sa zmení pri každom prekreslení. nullptr = nie je PSRAM.
  const uint16_t* shadow(int& w, int& h, uint32_t& gen);
  void setRotation(uint8_t r);               // 0..3 (po 90°), potom prekresli obrazovku

  void showMessage(const char* line1, const char* line2 = "");

  // Bootovacia obrazovka (v11.6): ekvalizér, kroky štartu, priebeh 0..100.
  // bootEnd() treba zavolať pred inou obrazovkou (showMessage to urobí samo).
  void bootBegin();
  void bootStep(const char* textUtf8, int pct);
  void bootEnd(uint32_t holdMs = 0);

  // Aktualizácia firmvéru: nadpis, druhý riadok a priebeh 0..100 (-1 = bez pruhu)
  void showUpdate(const char* line1, const char* line2, int pct);

  // Zoznam staníc
  void showList(int selected, int playing);  // celé prekreslenie
  void updateList(int selected, int playing);// len zmenené riadky

  // Obrazovka "Práve hrá"
  void showPlaying(const char* station, int index, int total,
                   const char* title, uint8_t volume, bool playing);
  void updateVolume(uint8_t volume);
  void updateTitle(const char* title);
  void updateState(bool playing);
  void updateSleep(int minutes);             // odpočet uspávania (-1 = vypnuté)
  // Vypnuté rádio (v11.1): stav "VYPNUTÉ" na Práve hrá
  void setPowerOff(bool off);
  // Odpočet vypínania cez obrazovku Práve hrá (0..100 %)
  void showPowerOff(int pct);
  // Krátky oznam v okne cez obrazovku Práve hrá (plánované prepnutie, v11.5)
  void showNotice(const char* title, const char* textUtf8);

  // Menu (dlhé stlačenie na "Práve hrá"): položky ostávajú platné, kým je menu zobrazené
  void showMenu(const char* title, const char* const* items, int n, int sel);
  void menuSelect(int sel);               // od v11.12 sa menu posúva, keď je dlhé

  // QR kód (v11.12): nadpis, text kódu (napr. http://192.168.1.50/) a dva riadky pod ním
  void showQr(const char* title, const char* text, const char* line1Utf8, const char* line2Utf8);

  // Testovacia obrazovka enkodéra
  void showEncoderTest(bool clk, bool dt, bool sw, long raw, long clicks, const char* last);

  void updateWifi(int rssi, bool connected); // ikonka v hlavičke

  // Hodiny v hlavičke + dátum na obrazovke "Práve hrá"
  void updateClock(const char* hhmm, const char* date);
  // Adresa webovej stránky (IP) – zobrazí sa na obrazovke "Práve hrá"
  void setAddress(const char* ip);

  // Počasie
  void setWeather(const Weather::Data& d, const char* placeUtf8); // nové údaje
  void showWeather();          // obrazovka "Počasie"
#if ROOM_SENSOR
  void setRoom(const RoomSensor::Data& d);                        // izba (variant AHT20)
#endif
  void animateWeather();       // volať v každom loop() – kreslí ďalšiu snímku

  // Lietadlá v okolí
  void setAircraft(const Aircraft::Data& d);  // nové údaje
  void showAircraft();         // obrazovka "Lietadlá"
  void aircraftSelect(int delta);             // otočenie enkodéra = výber lietadla
  void animateAircraft();      // volať v každom loop() – kreslí radar

  // Vesmír (Mesiac, Slnko, ISS)
  void showSpace();
  void spaceSelect(int delta); // otočenie enkodéra = ďalší prelet ISS
  void animateSpace();         // volať v každom loop()
  void tickSpace();            // raz za sekundu (volá updateClock)

  // Meniny a sviatky
  void showCalendar();
  void calendarScroll(int delta);  // otočenie = listovanie po dňoch
  void animateCalendar();      // volať v každom loop()
  void tickCalendar();         // raz za sekundu (volá updateClock)

  // Šetrič obrazovky (od verzie 8): 1 sneh, 2 hviezdy, 3 analógové hodiny.
  // Vráti false, ak nie je pamäť na sprite.
  bool showSaver(uint8_t kind);
  void animateSaver();         // volať v každom loop()
  // Nočné hodiny: veľké číslice, dátum, teplota (obnovuje updateClock)
  void showNight();

  // Režim pre seniorov (v11.14)
  void setBig(bool on);                 // „Práve hrá“ veľkým písmom (prekreslí volajúci)
  void setNightLight(uint16_t color);   // nočné svetlo namiesto nočných hodín, 0 = vypnuté

  // Upozornenie pred preletom ISS (od verzie 10): odpočet, smer, výška, obloha
  void showIssAlert(const IssCalc::Pass& p);
  void animateIssAlert();      // volať v každom loop() (obloha, blikanie)

  // Oznam z webu (v11.7): text veľkým písmom, čas prijatia, blikajúci okraj
  // reminder = pripomienka (v11.11): iný nadpis a „klik = potvrdiť“
  // kind (v11.14): 0 oznam, 1 pripomienka, 2 lieky („klik = vzal som si“), 3 rodinný kalendár
  void showAnnounce(const char* textUtf8, const char* whenUtf8, uint8_t kind = 0);
  void animateAnnounce();      // volať v každom loop()
}
