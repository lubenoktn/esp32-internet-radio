#include "screen_web.h"
#include "display_ui.h"
#include "encoder.h"
#include <esp_heap_caps.h>

// Formát obrazu: bez hlavičky, postupnosť blokov po riadkoch zľava doprava.
//   bajt b >= 0x80: (b & 0x7F) + 1 pixelov rovnakej farby, nasleduje farba (2 B, LE)
//   bajt b <  0x80: b + 1 rôznych pixelov, nasleduje b + 1 farieb (2 B, LE)
// Rozmery, číslo snímky a podsvietenie idú v hlavičkách X-W, X-H, X-Gen, X-Bl.
namespace {
  WebServer* srv = nullptr;
  uint8_t* out = nullptr;
  size_t outCap = 0;

  size_t encode(const uint16_t* fb, int w, int h, int stride) {
    size_t need = (size_t)w * h * 2 + (size_t)w * h / 128 + 16;
    if (outCap < need) {
      if (out) heap_caps_free(out);
      out = (uint8_t*)heap_caps_malloc(need, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
      outCap = out ? need : 0;
      if (!out) return 0;
    }
    size_t o = 0;
    int litStart = -1, lit = 0;          // otvorený blok rôznych pixelov
    auto put = [&](uint16_t c) { out[o++] = c & 0xFF; out[o++] = c >> 8; };
    for (int y = 0; y < h; y++) {
      const uint16_t* r = fb + y * stride;
      int x = 0;
      while (x < w) {
        uint16_t c = r[x];
        int n = 1;
        while (x + n < w && n < 128 && r[x + n] == c) n++;
        if (n >= 3) {
          litStart = -1;
          out[o++] = 0x80 | (n - 1);
          put(c);
        } else {
          for (int i = 0; i < n; i++) {
            if (litStart < 0 || lit == 128) { litStart = (int)o; lit = 0; out[o++] = 0; }
            out[litStart] = lit++;
            put(c);
          }
        }
        x += n;
      }
      litStart = -1;                     // blok nepresahuje cez koniec riadku
    }
    return o;
  }

  void handleScreen() {
    int w, h; uint32_t gen;
    const uint16_t* fb = UI::shadow(w, h, gen);
    if (!fb) { srv->send(503, "text/plain; charset=utf-8", "no PSRAM"); return; }
    srv->sendHeader("Cache-Control", "no-store");
    srv->sendHeader("X-Gen", String(gen));
    srv->sendHeader("X-Bl", String(UI::backlight()));
    if (srv->hasArg("g") && (uint32_t)strtoul(srv->arg("g").c_str(), nullptr, 10) == gen) {
      srv->send(204);
      return;
    }
    size_t n = encode(fb, w, h, 240);
    if (!n) { srv->send(503, "text/plain; charset=utf-8", "no memory"); return; }
    srv->sendHeader("X-W", String(w));
    srv->sendHeader("X-H", String(h));
    srv->setContentLength(n);
    srv->send(200, "application/octet-stream", "");
    srv->sendContent((const char*)out, n);
  }

  void handleInput() {
    String a = srv->arg("a");
    int n = constrain(srv->hasArg("n") ? srv->arg("n").toInt() : 1, 1, 10);
    if (a == "l")      Encoder::injectTurn(-n);
    else if (a == "r") Encoder::injectTurn(n);
    else if (a == "c") Encoder::injectButton(ButtonEvent::Click);
    else if (a == "d") Encoder::injectButton(ButtonEvent::DoubleClick);
    else if (a == "h") Encoder::injectButton(ButtonEvent::LongPress);
    else { srv->send(400, "text/plain; charset=utf-8", "a=l|r|c|d|h"); return; }
    srv->send(200, "text/plain", "ok");
  }
}

namespace ScreenWeb {
void attachWeb(WebServer& server) {
  srv = &server;
  server.on("/api/screen", HTTP_GET, handleScreen);
  server.on("/api/input", HTTP_POST, handleInput);
}
}
