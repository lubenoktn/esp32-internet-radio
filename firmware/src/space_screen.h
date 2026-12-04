#pragma once
#include <Adafruit_GFX.h>
#include <time.h>
#include "astro.h"
#include "iss_calc.h"

// Obrazovka "Vesmír" (240 x 240, pod hlavičkou):
//   hore vľavo animovaný Mesiac (sprite MOON x MOON) – fáza, hviezdy, meteory,
//   vpravo názov fázy, osvetlenie, najbližší nov a spln,
//   v strede východ / západ Slnka a dĺžka dňa,
//   dole ISS: obloha (sprite SKY x SKY) s dráhou preletu a text.
namespace SpaceScreen {
  const int MOON = 100;
  const int SKY  = 64;
  int moonY(int top);
  int skyX();
  int skyY(int top);

  struct View {
    time_t now = 0;
    bool   timeOk = false;
    // Mesiac
    Astro::Moon moon{};
    time_t nextNew = 0, nextFull = 0;
    // Slnko
    Astro::SunDay sun{}, sunTomorrow{};
    double sunEl = 0;
    // ISS
    bool   tle = false, error = false;
    int    passCount = 0, passIdx = 0;   // zobrazený prelet (otáčanie enkodéra)
    IssCalc::Pass pass{};
    bool   live = false;                 // ISS je práve nad obzorom
    IssCalc::Look look{};
  };

  void drawStatic(Adafruit_GFX& g, int W, int top, const View& v, uint16_t bg);
  void drawSun(Adafruit_GFX& g, int W, int top, const View& v, uint16_t bg);   // stredný pás
  void drawIss(Adafruit_GFX& g, int W, int H, int top, const View& v, uint16_t bg);
  // Jedna snímka animácie
  void drawMoonFrame(Adafruit_GFX& s, const View& v, uint32_t ms, uint16_t bg);
  void drawSkyFrame(Adafruit_GFX& s, const View& v, uint32_t ms, uint16_t bg);

  const char* compass(double deg);       // S, SV, V, JV, J, JZ, Z, SZ
}
