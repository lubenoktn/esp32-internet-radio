#pragma once
#include <Adafruit_GFX.h>
#include <esp_heap_caps.h>

// Tieňová kópia displeja (v11.15) – pre živý náhľad na webe.
//
// Displej sa kreslí priamo cez SPI a obraz sa z neho nedá prečítať. Táto trieda
// preto každú kresliacu operáciu zapíše aj do kópie 240×240 px (RGB565, 115 kB
// v PSRAM) a potom ju pošle displeju ako doteraz. Web si kópiu stiahne cez
// /api/screen. Ak PSRAM chýba, kópia sa nevytvorí a všetko kreslí ako predtým.
//
// Zachytené sú všetky virtuálne kresliace funkcie Adafruit GFX (pixel, čiary,
// obdĺžniky, text) a drawRGBBitmap (sprity), ktorú volá display_ui priamo.
template <class Base>
class ShadowTft : public Base {
 public:
  using Base::Base;
  static const int FB_W = 240, FB_H = 240;

  void shadowBegin() {
    if (!fb) fb = (uint16_t*)heap_caps_calloc(FB_W * FB_H, 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  }
  const uint16_t* shadow() const { return fb; }
  uint32_t shadowGen() const { return gen; }   // mení sa pri každej zmene obrazu

  void drawPixel(int16_t x, int16_t y, uint16_t c) override { px(x, y, c); Base::drawPixel(x, y, c); }
  void writePixel(int16_t x, int16_t y, uint16_t c) override { px(x, y, c); Base::writePixel(x, y, c); }
  void writeFillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) override {
    rect(x, y, w, h, c); Base::writeFillRect(x, y, w, h, c);
  }
  void writeFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) override {
    rect(x, y, w, 1, c); Base::writeFastHLine(x, y, w, c);
  }
  void writeFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) override {
    rect(x, y, 1, h, c); Base::writeFastVLine(x, y, h, c);
  }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c) override {
    rect(x, y, w, h, c); Base::fillRect(x, y, w, h, c);
  }
  void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) override {
    rect(x, y, w, 1, c); Base::drawFastHLine(x, y, w, c);
  }
  void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) override {
    rect(x, y, 1, h, c); Base::drawFastVLine(x, y, h, c);
  }

  using Base::drawRGBBitmap;     // ostatné varianty kreslia cez writePixel
  void drawRGBBitmap(int16_t x, int16_t y, uint16_t* p, int16_t w, int16_t h) {
    if (fb && p) {
      for (int j = 0; j < h; j++) {
        int yy = y + j;
        if (yy < 0 || yy >= lim(this->_height, FB_H)) continue;
        int x0 = x < 0 ? -x : 0;
        int x1 = min((int)w, lim(this->_width, FB_W) - x);
        if (x1 > x0) memcpy(fb + yy * FB_W + x + x0, p + j * w + x0, (x1 - x0) * 2);
      }
      gen = gen + 1;
    }
    Base::drawRGBBitmap(x, y, p, w, h);
  }

 private:
  uint16_t* fb = nullptr;
  volatile uint32_t gen = 1;

  static int lim(int a, int b) { return a < b ? a : b; }
  inline void px(int x, int y, uint16_t c) {
    if (!fb || x < 0 || y < 0 || x >= lim(this->_width, FB_W) || y >= lim(this->_height, FB_H)) return;
    fb[y * FB_W + x] = c;
    gen = gen + 1;
  }
  void rect(int x, int y, int w, int h, uint16_t c) {
    if (!fb) return;
    if (w < 0) { x += w + 1; w = -w; }
    if (h < 0) { y += h + 1; h = -h; }
    int x1 = lim(x + w, lim(this->_width, FB_W)), y1 = lim(y + h, lim(this->_height, FB_H));
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= x1 || y >= y1) return;
    for (int j = y; j < y1; j++) {
      uint16_t* r = fb + j * FB_W;
      for (int i = x; i < x1; i++) r[i] = c;
    }
    gen = gen + 1;
  }
};
