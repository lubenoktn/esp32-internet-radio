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
  bool streaming();            // stream naozaj hrá (pripojené), nie len „chce hrať“ (v11.12)
  void setVolume(uint8_t vol); // 0..VOLUME_MAX
  const char* streamTitle();   // názov skladby zo streamu (ak je)
  // Hlasová hláška (od verzie 10): rádio povie text po slovensky (Google TTS,
  // potrebuje internet), potom pokračuje v hraní stanice. vol = hlasitosť hlášky.
  void speak(const char* textUtf8, uint8_t vol);
  bool speaking();             // práve hovorí
  // Oznam z webu (v11.7): stanica stíchne, zaznie gong (súbor gongPath v LittleFS,
  // nullptr = bez gongu), potom TTS text (prázdny = len gong), potom hrá ďalej.
  void announce(const char* textUtf8, uint8_t vol, const char* gongPath);
  // Výsledok poslednej hlášky: -1 ešte beží / nebola, 0 hlas sa nepodaril, 1 OK
  int8_t lastSpeechOk();
}
