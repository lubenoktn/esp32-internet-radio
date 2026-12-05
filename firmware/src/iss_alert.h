#pragma once
#include <Arduino.h>
#include <time.h>
#include "iss_calc.h"

// Upozornenie pred preletom ISS (od verzie 10).
// Pár minút pred viditeľným preletom ukáže displej odpočet a smer,
// a rádio voliteľne povie hlášku (Google TTS, v jazyku rozhrania SK/CZ/EN). Nastavuje sa na
// webe v záložke Vesmír. Prelety počíta iss.cpp – tu sa len vyberajú.
namespace IssAlert {
  struct Settings {
    bool    on = true;            // upozornenie zapnuté
    uint8_t lead = 5;             // koľko minút vopred (1..60)
    uint8_t minEl = 20;           // len prelety s max. výškou aspoň (°)
    bool    onlyVisible = true;   // len viditeľné (tma + ISS na slnku)
    bool    voice = true;         // hlasová hláška
    bool    voiceNight = false;   // hláška aj v nočnom režime (inak len displej)
    uint8_t voiceVol = 0;         // hlasitosť hlášky, 0 = ako rádio (aspoň 6)
    String  text;                 // vlastný text, prázdne = predvolený
  };

  void     begin();
  Settings get();
  void     set(const Settings& s);
  const char* defaultText();

  // Volať raz za sekundu. true = treba upozorniť na prelet 'out'
  // (test = vyvolané tlačidlom na webe).
  bool poll(time_t now, IssCalc::Pass& out, bool& test);
  // Web: vyskúšať hneď (najbližší vhodný prelet, inak hocijaký najbližší).
  // false = nie je známy žiadny prelet.
  bool test();

  // Text hlášky s doplnenými údajmi ({za} {cas} {smer} {vyska} {koniec} {trvanie})
  String speech(const IssCalc::Pass& p, time_t now, const Settings& s);
  // "o 5 minút", "o 1 hodinu 10 minút", "práve teraz"
  String inWords(long sec);
  // Smer v 6. páde: "juhozápade", "severe", "juhu"...
  const char* dirWhere(double az);
}
