#pragma once
#include <time.h>

// Slnko a Mesiac – počíta sa priamo v rádiu (bez internetu).
// Presnosť: východ/západ Slnka ~1 min, fázy Mesiaca ~1 h.
namespace Astro {
  double julian(time_t t);                       // juliánsky dátum (UTC)

  // Slnko
  void   sunRaDec(double jd, double& ra, double& dec, double& lambda);   // radiány
  double sunElevation(time_t t, double lat, double lon);                 // stupne
  double sunAzimuth(time_t t, double lat, double lon);                   // stupne od severu
  void   sunDir(double jd, double v[3]);         // jednotkový vektor Zem->Slnko (TEME/ECI)

  struct SunDay {
    time_t rise = 0, set = 0;        // 0 = v daný deň nenastane
    time_t noon = 0;                 // najvyššie Slnko
    double noonElev = 0;
    time_t dawn = 0, dusk = 0;       // občiansky súmrak (-6°)
    int    polar = 0;                // +1 polárny deň, -1 polárna noc
  };
  // dayStart / dayEnd = UTC čas miestnej polnoci a nasledujúcej polnoci
  SunDay sunDay(time_t dayStart, time_t dayEnd, double lat, double lon);

  // Mesiac
  struct Moon {
    double elong;      // elongácia 0..360° (0 nov, 90 prvá štvrť, 180 spln, 270 posl. štvrť)
    double illum;      // osvetlená časť 0..1
    double ageDays;    // dni od novu
  };
  Moon   moon(time_t t);
  // Najbližší okamih danej fázy po čase t: 0 nov, 1 prvá štvrť, 2 spln, 3 posledná štvrť
  time_t nextPhase(time_t t, int which);
  // Názov fázy po slovensky (UTF-8)
  const char* phaseName(double elong);
  double moonElevation(time_t t, double lat, double lon);
}
