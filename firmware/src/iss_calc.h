#pragma once
#include <time.h>
#include <stdint.h>
#include "SGP4.h"

// Výpočet polohy ISS a preletov nad miestom (SGP4 z dráhových prvkov TLE).
namespace IssCalc {
  // Overí kontrolné súčty a pripraví dráhu. false = chybné TLE.
  bool parseTle(const char* line1, const char* line2, elsetrec& rec, double& epochJd);

  struct Look {
    double az, el;          // stupne (azimut od severu)
    double rangeKm;
    double latDeg, lonDeg;  // bod pod ISS
    double altKm;
    bool   sunlit;          // ISS je na slnku (nie v tieni Zeme)
  };
  bool look(elsetrec& rec, double epochJd, time_t t, double lat, double lon, Look& out);

  const int TRACK = 16;
  struct Pass {
    time_t aos = 0, tmax = 0, los = 0;   // začiatok, najvyššie, koniec (UTC)
    float  maxEl = 0, azAos = 0, azMax = 0, azLos = 0;
    bool   visible = false;              // dá sa vidieť voľným okom (tma + ISS na slnku)
    float  trAz[TRACK], trEl[TRACK];     // dráha po oblohe (rovnomerne od aos po los)
  };
  // Nájde prelety s max. výškou >= minEl v intervale [from, from + hours].
  int findPasses(elsetrec& rec, double epochJd, time_t from, int hours, double lat, double lon,
                 Pass* out, int maxN, float minEl = 10);
}
