#pragma once
#include <Arduino.h>

// Rozhranie prehrávača. Od verzie 9 skutočne hrá cez I2S (MAX98357A,
// knižnica ESP32-audioI2S). S AUDIO_ENABLED 0 v config.h je to stará
// "atrapa", ktorá len zisťuje názov skladby.
namespace AudioPlayer {
  void begin();
  void loop();                 // volať čo najčastejšie
  bool play(const char* url);
  void stop();
  bool isPlaying();
  void setVolume(uint8_t vol); // 0..VOLUME_MAX
  const char* streamTitle();   // názov skladby zo streamu (ak je)
}
