#pragma once
#include <Arduino.h>
#include <time.h>

class WebServer;

// Režim pre seniorov (od verzie 11.14).
// Každá funkcia sa zapína zvlášť na webe v záložke „Senior“ – predvolene je všetko vypnuté
// a rádio sa správa ako doteraz.
//  - Lieky: pripomienky označené ako lieky, na displeji „LIEKY“, klik = „Vzal som si“,
//    záznam o užití / vynechaní (posledných 60) – v LittleFS /lieky.json.
//  - Hovoriace hodiny: dvojklik nahlas povie čas, dátum, počasie a meniny;
//    voliteľne každú celú hodinu (v nastavenom rozsahu hodín, nie v noci).
//  - Veľké písmo: obrazovka „Práve hrá“ s veľkými hodinami, stanicou a hlasitosťou (vysoký kontrast).
//  - Jednoduchý režim: klik = ďalšia stanica (len prvých N zo zoznamu), krátke menu.
//  - Minimálna hlasitosť: gombíkom sa nedá stíšiť pod nastavenú hodnotu
//    (a voliteľne sa ním nedá ani vypnúť).
//  - Rodinný kalendár: tajná adresa iCal (napr. Google Kalendár) – lekár, narodeniny…
//    pripomenie deň vopred večer a v deň udalosti (family_cal.*).
//  - Nočné svetlo: v noci namiesto nočných hodín slabé teplé svetlo celého displeja s hodinami.
// Nič z toho neposiela správy von z domu.
// Uložené v NVS "senior" (je v zálohe nastavení).
namespace Senior {
  struct Settings {
    // hovoriace hodiny
    bool    talk = false;
    bool    hourly = false;          // každú celú hodinu povedať čas
    uint8_t hFrom = 8, hTo = 20;     // ... od – do (vrátane), hodiny
    bool    talkWeather = true;      // dvojklik povie aj počasie a meniny
    // displej
    bool    big = false;             // veľké písmo a kontrast
    // jednoduchý režim
    bool    simple = false;
    uint8_t simpleN = 5;             // koľko staníc (prvých N zo zoznamu)
    // hlasitosť
    bool    minVolOn = false;
    uint8_t minVol = 4;
    bool    knobOff = true;          // otočením doľava sa dá vypnúť
    // lieky
    bool    pills = false;
    // nočné svetlo
    bool    nl = false;
    uint8_t nlColor = 0;             // 0 jantárová, 1 červená, 2 teplá biela
    uint8_t nlBri = 8;               // jas (%)
    // rodinný kalendár
    bool    cal = false;
    String  calUrl;                  // https://… .ics (webcal:// sa prevedie)
    uint8_t calBefore = 60;          // v deň udalosti N minút pred začiatkom (0 = nie)
    bool    calEve = true;           // deň vopred o 18:00
    uint16_t calDayMin = 9 * 60;     // celodenné udalosti (narodeniny) – v deň o tomto čase
  };

  void begin();                      // po LittleFS a I18n
  const Settings& get();
  // Nastavenia zmenené z webu – hlavná slučka prekreslí displej (raz na zmenu)
  bool takeChanged();

  // Hovoriace hodiny: text na prečítanie (max ~190 bajtov – limit Google TTS).
  // full = aj dátum, počasie a meniny; inak len „Je 10 hodín 25 minút.“
  String clockSpeech(bool full);
  // Test z webu: hlavná slučka povie čas
  bool takeSayRequest();

  // Lieky: záznam o potvrdení / vynechaní
  void logMed(const String& text, time_t at, bool taken);

  // Farba nočného svetla (RGB565), 0 = nočné svetlo vypnuté
  uint16_t nightLightColor();

  void attachWeb(WebServer& server);
}
