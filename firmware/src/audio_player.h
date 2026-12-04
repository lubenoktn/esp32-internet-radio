#pragma once
#include <Arduino.h>

// Rozhranie prehrávača. Teraz je to len "atrapa" (zosilňovač ešte nie je
// pripojený). Keď pripojíme MAX98357A, implementáciu v audio_player.cpp
// nahradíme knižnicou ESP32-audioI2S – zvyšok programu sa nemení.
namespace AudioPlayer {
  void begin();
  void loop();                 // volať čo najčastejšie
  bool play(const char* url);
  void stop();
  bool isPlaying();
  void setVolume(uint8_t vol); // 0..VOLUME_MAX
  const char* streamTitle();   // názov skladby zo streamu (ak je)
}
