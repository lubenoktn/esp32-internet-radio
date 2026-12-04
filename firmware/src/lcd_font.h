#pragma once
#include <Adafruit_GFX.h>

// Slovenská (a česká) diakritika pre vstavané 5x7 písmo Adafruit GFX.
//
// Text pre displej sa najprv prevedie funkciou LcdFont::convert():
// každé písmeno s diakritikou sa zmení na jeden bajt 0x80..0xAB, takže
// strlen(), substring() a zalamovanie po znakoch fungujú ako pri ASCII.
// Triedy LcdText<...> (displej aj sprity) tieto bajty kreslia ako
// písmená s mäkčeňom, dĺžňom, vokáňom, dvoma bodkami a krúžkom.
// Znamienka veľkých písmen sú 2 px (x veľkosť písma) NAD riadkom.
namespace LcdFont {
  // Kód 0x80.. pre znak Unicode, 0 = nepodporovaný
  uint8_t fromCodepoint(uint32_t cp);
  // Nakreslí znak s diakritikou (kód 0x80..), vráti false pre neznámy kód
  bool drawGlyph(Adafruit_GFX& g, int16_t x, int16_t y, uint8_t code,
                 uint16_t fg, uint16_t bg, uint8_t sx, uint8_t sy);
  // UTF-8 (alebo Latin-1) -> text pre displej. Neznáme znaky sa nahradia
  // ASCII ekvivalentom (napr. "ő" -> "o"), emoji sa vynechajú.
  size_t convert(const char* in, char* out, size_t outSize);
  // Rýchly prevod pre krátke texty (8 striedajúcich sa bufferov po 96 B)
  const char* tr(const char* utf8);
}

// Displej / sprite, ktorý vie vypísať znaky s diakritikou (kódy 0x80..)
template <class Base>
class LcdText : public Base {
 public:
  using Base::Base;
  size_t write(uint8_t c) override {
    if (c < 0x80 || this->gfxFont) return Base::write(c);
    if (this->wrap && this->cursor_x + this->textsize_x * 6 > this->_width) {
      this->cursor_x = 0;
      this->cursor_y += this->textsize_y * 8;
    }
    LcdFont::drawGlyph(*this, this->cursor_x, this->cursor_y, c, this->textcolor,
                       this->textbgcolor, this->textsize_x, this->textsize_y);
    this->cursor_x += this->textsize_x * 6;
    return 1;
  }
};
