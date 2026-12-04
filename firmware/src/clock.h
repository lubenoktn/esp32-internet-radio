#pragma once
#include <Arduino.h>

// Dátum a čas zo siete (NTP), časové pásmo Europe/Bratislava
// (letný / zimný čas sa prepína automaticky).
namespace Clock {
  void   begin();          // volať po pripojení WiFi
  bool   valid();          // true, keď už je čas zosynchronizovaný
  String timeStr();        // "14:05" alebo "--:--"
  String dateStr();        // "Štvrtok 3.12.2026" (UTF-8) alebo ""
  bool   today(int& year, int& month, int& day);   // dnešný dátum (miestny čas)
}
