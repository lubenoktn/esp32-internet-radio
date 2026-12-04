#pragma once
#include <Arduino.h>

namespace WifiSetup {
  // Callback na zobrazenie stavu na displeji
  using StatusFn = void (*)(const char* line1, const char* line2);

  // Pokúsi sa pripojiť k uloženej sieti. Ak sa nepodarí, spustí
  // konfiguračný portál (AP "Radio-Setup", adresa 192.168.4.1).
  bool begin(StatusFn status);
  bool connected();
  void resetSettings();   // vymaže uložené WiFi a reštartuje
  String ip();
  String ssid();
  int rssi();
}
