#pragma once
#include <Arduino.h>

class WebServer;

// Záloha a obnova nastavení (v11.9).
// Web (záložka Systém): GET /api/backup stiahne jeden JSON súbor so stanicami
// (/stations.json) a nastaveniami z NVS. POST /api/restore ho overí, uloží do
// /restore.json a reštartuje rádio; pri štarte applyPending() zapíše obsah
// skôr, než si ostatné moduly načítajú nastavenia.
// WiFi (nvs.net80211) ani OTA (ns "ota") v zálohe nie sú.
namespace Backup {
  void applyPending();               // volať v setup() čo najskôr
  void attachWeb(WebServer& server);
  void loop();                       // reštart po úspešnej obnove
}
