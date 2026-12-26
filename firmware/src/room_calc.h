#pragma once
#include <stdint.h>
#include <stddef.h>

// Výpočty pre senzor AHT20 – bez Arduina, dajú sa skúšať aj na počítači.
namespace RoomCalc {
  // CRC-8 (polynóm 0x31, začiatok 0xFF) cez prvých 6 bajtov odpovede
  inline uint8_t crc8(const uint8_t* d, size_t n) {
    uint8_t c = 0xFF;
    while (n--) {
      c ^= *d++;
      for (int i = 0; i < 8; i++) c = (c & 0x80) ? (uint8_t)((c << 1) ^ 0x31) : (uint8_t)(c << 1);
    }
    return c;
  }

  // Odpoveď senzora: stav, 20 bitov vlhkosť, 20 bitov teplota, CRC.
  // Vráti false, ak meranie ešte beží (bit 7) alebo nesedí kontrolný súčet.
  inline bool decode(const uint8_t b[7], float& tempC, float& hum) {
    if (b[0] & 0x80) return false;
    if (crc8(b, 6) != b[6]) return false;
    uint32_t h = ((uint32_t)b[1] << 12) | ((uint32_t)b[2] << 4) | (b[3] >> 4);
    uint32_t t = ((uint32_t)(b[3] & 0x0F) << 16) | ((uint32_t)b[4] << 8) | b[5];
    hum   = h * 100.0f / 1048576.0f;
    tempC = t * 200.0f / 1048576.0f - 50.0f;
    return true;
  }
}
