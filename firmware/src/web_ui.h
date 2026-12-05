#pragma once
#include <Arduino.h>

// Webová stránka rádia: správa staníc, katalóg radio-browser.info,
// ovládanie hlasitosti. Adresa: http://radio.local alebo IP z displeja.
namespace WebUI {
  // Nastavenia displeja: jas, nočný režim, šetrič (od verzie 8)
  struct Display {
    uint8_t  dayBri = 100;        // jas cez deň (%)
    uint8_t  nightBri = 15;       // jas v noci (%), 0 = zhasnutý
    bool     nightOn = true;      // nočný režim zapnutý
    uint16_t nightFrom = 22 * 60; // začiatok noci (minúty od polnoci)
    uint16_t nightTo = 6 * 60 + 30;
    bool     nightClock = true;   // v noci ukázať veľké hodiny
    uint8_t  saver = 4;           // 0 vypnutý, 1 sneh, 2 hviezdy, 3 analógové hodiny, 4 striedať
    uint8_t  saverMin = 10;       // šetrič po N minútach nečinnosti, 0 = nikdy
    bool     saverSnow = true;    // keď sneží, šetrič je sneh
  };

  struct Callbacks {
    void (*play)(int index);
    void (*stop)();
    void (*setVolume)(uint8_t v);
    void (*removed)(int index);           // stanica zmazaná
    void (*moved)(int from, int to);      // stanica posunutá
    void (*changed)();                    // pridaná / premenovaná / reset
    int  (*current)();
    bool (*playing)();
    uint8_t (*volume)();
    void (*setRotation)(uint8_t r);       // otočenie displeja 0..3
    uint8_t (*rotation)();
    void (*setWeatherIdle)(uint16_t s);   // po koľkých s nečinnosti počasie
    uint16_t (*weatherIdle)();
    void (*showWeather)();                // ukáž počasie na displeji
    void (*setIdleMode)(uint8_t m);       // po nečinnosti: 0 počasie, 1 lietadlá, 2 striedať
    uint8_t (*idleMode)();
    void (*showAircraft)();               // ukáž lietadlá na displeji
    void (*setIdleMask)(uint8_t m);       // striedanie po nečinnosti: bity 1 počasie,
    uint8_t (*idleMask)();                //   2 lietadlá, 4 vesmír, 8 meniny
    void (*showSpace)();                  // ukáž vesmír na displeji
    void (*showCalendar)();               // ukáž meniny na displeji
    void (*setSleep)(int minutes);        // uspávanie o N minút, 0 = zrušiť
    int  (*sleepLeft)();                  // zostáva sekúnd, -1 = vypnuté
    bool (*asleep)();                     // rádio je uspané (displej zhasnutý)
    Display (*display)();                 // nastavenia displeja
    void (*setDisplay)(const Display& d); // uložiť nastavenia displeja
    void (*displayShow)(uint8_t what);    // ukáž šetrič 1..3, 9 = nočné hodiny
    bool (*night)();                      // práve je noc (nočný režim)
    void (*langChanged)();                // zmenený jazyk / kalendár – prekresliť displej (v11)
    void (*power)(bool on);               // zapnúť / vypnúť rádio (v11.1)
    bool (*isOff)();                      // rádio je vypnuté
    void (*setStartVol)(uint8_t v);       // hlasitosť po zapnutí, 255 = posledná (v11.3)
    uint8_t (*startVol)();
    const char* (*trialName)();           // skúšaná stanica z katalógu, nullptr = nie (v11.13)
  };
  void begin(const Callbacks& cb);
  void loop();
}
