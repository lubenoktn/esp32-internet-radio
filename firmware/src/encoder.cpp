#include "encoder.h"
#include "config.h"

namespace {
  volatile int32_t  gRawCount = 0;
  volatile uint8_t  lastState = 0;
  int32_t           consumed = 0;

  // Tabuľka prechodov kvadratúrneho enkodéra (odstraňuje zákmity)
  const int8_t kTable[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
  };

  void IRAM_ATTR isr() {
    uint8_t s = (digitalRead(PIN_ENC_CLK) << 1) | digitalRead(PIN_ENC_DT);
    gRawCount += kTable[(lastState << 2) | s];
    lastState = s;
  }

  // Tlačidlo
  bool     btnDown = false;
  bool     veryLongSent = false;
  uint32_t btnChangeMs = 0;
  uint32_t btnDownMs = 0;
  bool     lastRead = false;
  bool     dblEnabled = false;
  bool     clickPending = false;
  uint32_t clickMs = 0;
}

namespace Encoder {

void begin() {
  pinMode(PIN_ENC_CLK, INPUT_PULLUP);
  pinMode(PIN_ENC_DT,  INPUT_PULLUP);
  pinMode(PIN_ENC_SW,  INPUT_PULLUP);
  lastState = (digitalRead(PIN_ENC_CLK) << 1) | digitalRead(PIN_ENC_DT);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_CLK), isr, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_DT),  isr, CHANGE);
}

int readDelta() {
  noInterrupts();
  int32_t c = gRawCount;
  interrupts();
  int32_t detents = (c - consumed) / ENC_STEPS_PER_DETENT;
  consumed += detents * ENC_STEPS_PER_DETENT;
#if ENC_REVERSE
  return -detents;
#else
  return detents;
#endif
}

bool buttonHeld() { return btnDown; }

void setDoubleClick(bool on) { dblEnabled = on; }

int32_t rawCount() {
  noInterrupts();
  int32_t c = gRawCount;
  interrupts();
  return c;
}

ButtonEvent pollButton() {
  uint32_t now = millis();
  bool pressed = digitalRead(PIN_ENC_SW) == LOW;

  if (pressed != lastRead) { lastRead = pressed; btnChangeMs = now; }
  if (clickPending && !pressed && now - clickMs > BTN_DOUBLE_CLICK_MS) {
    clickPending = false;
    return ButtonEvent::Click;        // druhý klik neprišiel
  }
  if (now - btnChangeMs < 25) return ButtonEvent::None;   // debounce

  if (pressed && !btnDown) {
    btnDown = true; btnDownMs = now; veryLongSent = false;
  } else if (!pressed && btnDown) {
    btnDown = false;
    if (veryLongSent) return ButtonEvent::None;
    if (now - btnDownMs >= BTN_LONG_PRESS_MS) { clickPending = false; return ButtonEvent::LongPress; }
    if (!dblEnabled) return ButtonEvent::Click;
    if (clickPending) { clickPending = false; return ButtonEvent::DoubleClick; }
    clickPending = true;              // počkaj, či nepríde druhý klik
    clickMs = now;
    return ButtonEvent::None;
  } else if (pressed && btnDown && !veryLongSent &&
             now - btnDownMs >= BTN_WIFI_RESET_MS) {
    veryLongSent = true;
    return ButtonEvent::VeryLong;
  }
  return ButtonEvent::None;
}

} // namespace Encoder
