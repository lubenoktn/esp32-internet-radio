#pragma once
#include <WebServer.h>

// Živý náhľad displeja a virtuálny enkodér na webe (v11.15)
//   GET  /api/screen?g=<gen>  – obraz displeja (RLE RGB565), 204 = bez zmeny
//   POST /api/input a=l|r|c|d|h [n=1..10] – doľava, doprava, klik, dvojklik, podržať
namespace ScreenWeb {
  void attachWeb(WebServer& server);
}
