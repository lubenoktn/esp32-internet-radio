#pragma once
#include <Arduino.h>
#include <Adafruit_ST7789.h>
#include "lcd_font.h"
#include "shadow_tft.h"

// Bootovacia (štartovacia) obrazovka – od verzie 11.6.
// Nápis INTERNETOVÉ RÁDIO, verzia, animovaný ekvalizér, pruh priebehu,
// aktuálny krok štartu a autor. Animácia beží vo vlastnej úlohe (FreeRTOS),
// takže sa hýbe aj počas pripájania WiFi. Kým je obrazovka aktívna,
// nikto iný na displej nekreslí – pred iným výpisom treba zavolať end().
namespace BootScreen {
  using Tft = LcdText<ShadowTft<Adafruit_ST7789>>;
  void begin(Tft& tft);                     // nakreslí obrazovku, spustí animáciu
  void step(const char* textUtf8, int pct); // krok štartu a priebeh 0..100
  void end(uint32_t holdMs = 0);            // počká holdMs, zastaví animáciu
  bool active();
}
