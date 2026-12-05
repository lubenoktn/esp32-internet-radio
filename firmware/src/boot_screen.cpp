#include "boot_screen.h"
#include "config.h"
#include "gfx_util.h"
#include "i18n.h"
#include <math.h>

namespace {
  BootScreen::Tft* tft = nullptr;
  TaskHandle_t task = nullptr;
  volatile bool running = false;
  volatile bool stopReq = false;
  portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

  char stepTxt[64] = "";       // text pre displej (už prevedený LcdFont::convert)
  volatile uint32_t stepGen = 0;
  volatile int target = 0;     // 0..100

  char title[40], sub[40], author[40];

  const int W = 240;
  const uint16_t BG = 0x00A2;               // tmavomodrá (6, 8, 20)
  // Ekvalizér
  const int EQ_Y = 62, EQ_H = 112, EQ_BASE = 80;  // základňa stĺpcov v sprite
  const int NB = 16, BW = 11, GAP = 3;
  const int EQ_X = (W - (NB * BW + (NB - 1) * GAP)) / 2;
  // Pruh priebehu
  const int BAR_X = 30, BAR_W = 180, BAR_Y = 196, BAR_H = 7;
  const int STEP_Y = 210, AUTHOR_Y = 226;

  const float PH[NB] = {2.4f, 0.7f, 5.1f, 3.3f, 1.2f, 4.6f, 0.2f, 2.9f,
                        5.8f, 1.9f, 3.9f, 0.9f, 4.2f, 2.2f, 5.4f, 1.5f};

  uint16_t mix(int r1, int g1, int b1, int r2, int g2, int b2, float t) {
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    return Gfx::rgb(r1 + (r2 - r1) * t, g1 + (g2 - g1) * t, b1 + (b2 - b1) * t);
  }
  uint16_t grad(float t) { return mix(0, 220, 255, 255, 0, 170, t); }   // tyrkys -> purpur
  float ease(float t) { t = t < 0 ? 0 : t > 1 ? 1 : t; return t * t * (3 - 2 * t); }

  void drawTexts(float a) {                  // a = 0..1 (postupné rozsvietenie)
    BootScreen::Tft& g = *tft;
    g.fillRect(0, 8, W, 44, BG);
    Gfx::printCentered(g, W / 2, 16, 2, mix(6, 8, 20, 255, 255, 255, a), title);
    Gfx::printCentered(g, W / 2, 40, 1, mix(6, 8, 20, 110, 130, 190, a), sub);
    g.fillRect(0, AUTHOR_Y - 3, W, 12, BG);
    Gfx::printCentered(g, W / 2, AUTHOR_Y, 1, mix(6, 8, 20, 90, 100, 140, a), author);
  }

  void drawEq(GFXcanvas16& c, uint32_t frame, float grow) {
    c.fillScreen(BG);
    int x = EQ_X;
    for (int k = 0; k < NB; k++) {
      float a = 0.5f + 0.5f * sinf(frame * 0.35f + PH[k]) * sinf(frame * 0.13f + k * 0.6f);
      int h = (int)((15 + 70 * fabsf(a)) * grow);
      int segs = h / 6;
      for (int s = 0; s < segs; s++) {
        int y = EQ_BASE - s * 6;
        c.fillRect(x, y - 4, BW, 5, grad(s / 14.0f));
      }
      c.fillRect(x, EQ_BASE - segs * 6 - 6, BW, 2, 0xFFFF);             // vrchol
      for (int s = 0; s < segs && s < 5; s++)                           // odraz
        c.fillRect(x, EQ_BASE + 4 + s * 6, BW, 4, mix(0, 40, 60, 6, 8, 20, s / 5.0f));
      x += BW + GAP;
    }
  }

  void taskFn(void*) {
    BootScreen::Tft& g = *tft;
    GFXcanvas16* eq = new GFXcanvas16(W, EQ_H);     // ~52 kB, ide do PSRAM
    if (eq && !eq->getBuffer()) { delete eq; eq = nullptr; }
    uint32_t t0 = millis(), frame = 0, shownGen = 0;
    int shown = 0;                                   // nakreslená dĺžka pruhu (px)
    bool textsDone = false;
    while (!stopReq) {
      uint32_t el = millis() - t0;
      if (!textsDone) {
        float a = ease(el / 800.0f);
        drawTexts(a);
        textsDone = a >= 1;
      }
      if (eq) {
        drawEq(*eq, frame, ease(el / 1000.0f));
        g.drawRGBBitmap(0, EQ_Y, eq->getBuffer(), W, EQ_H);
      }
      int want = target * BAR_W / 100;               // pruh plynule dobieha cieľ
      if (shown < want) {
        int next = shown + max(1, (want - shown) / 5);
        for (int x = shown; x < next; x++)
          g.drawFastVLine(BAR_X + x, BAR_Y + 1, BAR_H - 2, grad((float)x / BAR_W));
        shown = next;
      }
      if (shownGen != stepGen) {
        char buf[64];
        portENTER_CRITICAL(&mux);
        shownGen = stepGen;
        memcpy(buf, stepTxt, sizeof(buf));
        portEXIT_CRITICAL(&mux);
        g.fillRect(0, STEP_Y - 3, W, 12, BG);
        Gfx::printCentered(g, W / 2, STEP_Y, 1, Gfx::rgb(170, 180, 220), buf);
      }
      frame++;
      vTaskDelay(pdMS_TO_TICKS(30));                 // ~25 snímok/s, nechá bežať iné úlohy
    }
    delete eq;
    running = false;
    task = nullptr;
    vTaskDelete(nullptr);
  }
}

namespace BootScreen {

void begin(Tft& t) {
  if (running) return;
  tft = &t;
  LcdFont::convert(L("INTERNETOVÉ RÁDIO", "INTERNETOVÉ RÁDIO", "INTERNET RADIO"), title, sizeof(title));
  LcdFont::convert((String("ESP32  -  v") + FW_VERSION).c_str(), sub, sizeof(sub));
  LcdFont::convert("Ľuboš Kukučka 2026", author, sizeof(author));
  stepTxt[0] = 0;
  target = 0;
  stopReq = false;
  t.fillScreen(BG);
  t.fillRoundRect(BAR_X, BAR_Y, BAR_W, BAR_H, 3, Gfx::rgb(30, 35, 60));
  running = true;
  if (xTaskCreatePinnedToCore(taskFn, "boot", 4096, nullptr, 1, &task, 0) != pdPASS) {
    running = false;                              // bez animácie aspoň statický nápis
    drawTexts(1);
  }
}

void step(const char* textUtf8, int pct) {
  char buf[64];
  LcdFont::convert(textUtf8, buf, sizeof(buf));
  portENTER_CRITICAL(&mux);
  memcpy(stepTxt, buf, sizeof(stepTxt));
  stepGen = stepGen + 1;
  if (pct > target) target = pct > 100 ? 100 : pct;
  portEXIT_CRITICAL(&mux);
  Serial.printf("[boot] %d %% %s\n", pct, textUtf8);
}

void end(uint32_t holdMs) {
  if (!running) return;
  if (holdMs) delay(holdMs);
  stopReq = true;
  uint32_t t0 = millis();
  while (running && millis() - t0 < 1000) delay(5);   // úloha dokreslí snímku a skončí
}

bool active() { return running; }

}
