#pragma once
#include <Adafruit_GFX.h>

// Obrazovka "Meniny" (240 x 240, pod hlavičkou):
//   vľavo hore animovaný list kalendára (sprite PAGE_W x PAGE_H),
//   vpravo kto má meniny, pod tým sviatok, zajtrajšie meniny,
//   zoznam na ďalšie dni a najbližší deň voľna.
// Otáčaním enkodéra sa listuje po dňoch (offset od dneška).
namespace CalendarScreen {
  const int PAGE_W = 72;
  const int PAGE_H = 86;
  int pageX();
  int pageY(int top);

  // y, m, d = dnešný dátum; offset = posun zobrazeného dňa
  void drawStatic(Adafruit_GFX& g, int W, int H, int top, int y, int m, int d, int offset,
                  uint16_t bg);
  void drawPageFrame(Adafruit_GFX& s, int y, int m, int d, int offset, uint32_t ms, uint16_t bg);
}
