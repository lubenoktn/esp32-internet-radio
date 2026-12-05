#pragma once
#include <Arduino.h>

enum class ButtonEvent : uint8_t {
  None,
  Click,       // krátke stlačenie
  LongPress,   // podržanie > BTN_LONG_PRESS_MS (hlásené pri uvoľnení)
  VeryLong,    // podržanie > BTN_WIFI_RESET_MS (hlásené hneď)
  DoubleClick  // dve rýchle kliknutia (len ak je zapnuté setDoubleClick)
};

namespace Encoder {
  void begin();
  // Vráti počet "cvakov" od posledného volania (+ doprava, - doľava)
  int  readDelta();
  // Volať v každom loop(); vráti udalosť tlačidla
  ButtonEvent pollButton();
  bool buttonHeld();
  // Zapne rozpoznávanie dvojkliku. Jednoduchý klik sa potom hlási
  // s oneskorením BTN_DOUBLE_CLICK_MS (čaká sa, či nepríde druhý).
  void setDoubleClick(bool on);
  int32_t rawCount();     // surový počet krokov (diagnostika)
  // Virtuálny enkodér z webu (v11.15): otočenie o delta cvakov / udalosť tlačidla.
  // Spracujú sa v loop() rovnako ako skutočné otočenie a stlačenie.
  void injectTurn(int delta);
  void injectButton(ButtonEvent ev);
}
