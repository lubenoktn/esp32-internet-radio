#pragma once
#include <stdint.h>
#include <time.h>
#include "iss_calc.h"

// ISS – dráhové prvky (TLE) z CelesTrak (zadarmo, bez kľúča), záloha
// tle.ivanstanojevic.me. Sťahujú sa raz za 12 h a ukladajú do flash, takže
// po zapnutí sú prelety k dispozícii hneď. Prelety sa počítajú v rádiu.
namespace Iss {
  const int MAX_PASSES = 6;
  struct Data {
    bool     tle = false;       // máme dráhové prvky
    bool     error = false;     // posledné sťahovanie zlyhalo
    uint32_t gen = 0;           // zvýši sa pri každom prepočte
    time_t   tleEpoch = 0;      // čas, pre ktorý platí TLE (UTC)
    time_t   fetched = 0;       // kedy sa TLE stiahlo
    time_t   computed = 0;      // od kedy sú prelety počítané
    int      count = 0;
    IssCalc::Pass pass[MAX_PASSES];
  };

  void begin();                     // po pripojení WiFi
  uint32_t gen();
  void get(Data& out);
  // Poloha ISS teraz (pre živé zobrazenie). false = ešte nemáme TLE
  bool look(time_t t, IssCalc::Look& out);
  void locationChanged();           // poloha domova (z počasia) sa zmenila
  void refresh();                   // stiahnuť TLE hneď
}
