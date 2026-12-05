#include "ota.h"
#include "stats.h"
#include "config.h"
#include "display_ui.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <esp_system.h>
#include "i18n.h"

#ifndef CONFIG_IDF_FIRMWARE_CHIP_ID
#define CONFIG_IDF_FIRMWARE_CHIP_ID 0x0009      // ESP32-S3
#endif

// Značka verzie priamo v programe. Webová stránka ju hľadá v nahrávanom
// súbore – tak spozná, že ide o firmvér tohto rádia, a ukáže jeho verziu.
extern "C" __attribute__((used)) const char IRADIO_FW_TAG[] =
    "IRADIO-FW|" FW_VERSION "|";

namespace {
  Preferences prefs;                 // NVS "ota": pending, crashes, note
  WebServer*  srv = nullptr;
  Ota::Hooks  hooks = { nullptr, nullptr };

  bool     busyFlag = false;
  uint32_t rebootAt = 0;             // reštart po úspešnom nahratí / návrate
  uint32_t afterAt = 0;              // po chybe: obnov obrazovku
  bool     pending = false;          // nová verzia ešte nie je potvrdená
  String   note;                     // posledná udalosť (zobrazí web)

  // stav nahrávania z webu
  String   upErr;
  bool     upStarted = false, upHeaderOk = false;
  size_t   upExpected = 0;
  int      lastPct = -1;

  // verzia v druhej pozícii (zisťuje sa raz, pri prvom otvorení záložky)
  bool     otherScanned = false;
  String   otherVer;

  const char* errText(uint8_t e) {
    switch (e) {
      case UPDATE_ERROR_WRITE:        return L("Zápis do flash zlyhal.", "Zápis do flash selhal.", "Flash write failed.");
      case UPDATE_ERROR_ERASE:        return L("Mazanie flash zlyhalo.", "Mazání flash selhalo.", "Flash erase failed.");
      case UPDATE_ERROR_READ:         return L("Kontrola zapísaného programu zlyhala.", "Kontrola zapsaného programu selhala.", "Verification of the written program failed.");
      case UPDATE_ERROR_SPACE:
      case UPDATE_ERROR_SIZE:         return L("Súbor je väčší ako miesto na program.", "Soubor je větší než místo pro program.", "The file is larger than the program slot.");
      case UPDATE_ERROR_STREAM:       return L("Prenos sa prerušil.", "Přenos se přerušil.", "The transfer was interrupted.");
      case UPDATE_ERROR_MD5:          return L("Kontrolný súčet nesedí.", "Kontrolní součet nesedí.", "Checksum mismatch.");
      case UPDATE_ERROR_MAGIC_BYTE:   return L("Toto nie je firmvér pre ESP32.", "Toto není firmware pro ESP32.", "This is not ESP32 firmware.");
      case UPDATE_ERROR_ACTIVATE:     return L("Súbor je poškodený (kontrola SHA-256 neprešla).", "Soubor je poškozený (kontrola SHA-256 neprošla).", "The file is corrupted (SHA-256 check failed).");
      case UPDATE_ERROR_NO_PARTITION: return L("Chýba druhá pozícia na program (rozdelenie flash).", "Chybí druhá pozice pro program (rozdělení flash).", "Second program slot missing (flash partitions).");
      case UPDATE_ERROR_ABORT:        return L("Aktualizácia zrušená.", "Aktualizace zrušena.", "Update cancelled.");
      default:                        return L("Neznáma chyba.", "Neznámá chyba.", "Unknown error.");
    }
  }

  // Kontrola začiatku súboru (hlavička programu ESP-IDF)
  const char* checkHeader(const uint8_t* b, size_t n) {
    if (n < 40)        return L("Súbor je príliš malý.", "Soubor je příliš malý.", "The file is too small.");
    if (b[0] != 0xE9)  return L("Toto nie je firmvér pre ESP32 – vyber firmware.bin.", "Toto není firmware pro ESP32 – vyber firmware.bin.", "This is not ESP32 firmware – choose firmware.bin.");
    uint16_t chip = b[12] | (b[13] << 8);
    if (chip != CONFIG_IDF_FIRMWARE_CHIP_ID) return L("Firmvér je pre iný čip (nie ESP32-S3).", "Firmware je pro jiný čip (ne ESP32-S3).", "Firmware is for another chip (not ESP32-S3).");
    // za hlavičkou (24 B) a hlavičkou segmentu (8 B) je popis programu
    if (!(b[32] == 0x32 && b[33] == 0x54 && b[34] == 0xCD && b[35] == 0xAB))
      return L("Toto je bootloader alebo iný súbor, nie program – vyber firmware.bin.", "Toto je bootloader nebo jiný soubor, ne program – vyber firmware.bin.", "This is a bootloader or other file, not the program – choose firmware.bin.");
    return nullptr;
  }

  void startUi(const char* how) {
    busyFlag = true;
    afterAt = rebootAt = 0;
    lastPct = -1;
    if (hooks.before) hooks.before();
    UI::showUpdate(L("Nahrávam firmvér", "Nahrávám firmware", "Uploading firmware"), how, 0);
    Serial.printf("[ota] zaciatok (%s)\n", how);
  }

  void progressUi(size_t done, size_t total, const char* how) {
    if (!total) return;
    int pct = (int)((uint64_t)done * 100 / total);
    if (pct == lastPct) return;
    lastPct = pct;
    UI::showUpdate(L("Nahrávam firmvér", "Nahrávám firmware", "Uploading firmware"), how, pct);
    if (pct % 10 == 0) Serial.printf("[ota] %d %%\n", pct);
  }

  void failUi(const char* msg) {
    if (Update.isRunning()) Update.abort();
    busyFlag = true;                    // do obnovenia obrazovky nič iné nekresli
    Serial.printf("[ota] CHYBA: %s\n", msg);
    UI::showUpdate(L("Chyba", "Chyba", "Error"), msg, -1);
    afterAt = millis() + 5000;          // správa ostane 5 s
  }

  // Nová verzia je zapísaná: po reštarte ju budeme strážiť
  void markPending() {
    prefs.putBool("pending", true);
    prefs.putUChar("crashes", 0);
    prefs.putString("from", FW_VERSION);
    Serial.println("[ota] zapisane, restartujem");
  }

  // Nájde značku "IRADIO-FW|verzia|" v programe v danej pozícii flash
  String scanVersion(const esp_partition_t* p) {
    if (!p) return "";
    uint8_t first = 0;
    if (esp_partition_read(p, 0, &first, 1) != ESP_OK || first != 0xE9) return "";
    static const char key[] = "IRADIO-FW|";
    const size_t K = sizeof(key) - 1, CH = 4096, OV = 32;
    uint8_t* buf = (uint8_t*)malloc(CH + OV);
    if (!buf) return "?";
    String found = L("starší (bez označenia verzie)", "starší (bez označení verze)", "older (no version tag)");
    size_t limit = min((size_t)p->size, (size_t)3 * 1024 * 1024);
    for (size_t off = 0; off < limit; off += CH) {
      size_t n = min(CH + OV, limit - off);
      if (esp_partition_read(p, off, buf, n) != ESP_OK) break;
      for (size_t i = 0; i + K < n && i < CH; i++) {
        if (buf[i] != 'I' || memcmp(buf + i, key, K) != 0) continue;
        String v;
        size_t j = i + K;
        while (j < n && v.length() < 16 && buf[j] >= 32 && buf[j] < 127 && buf[j] != '|')
          v += (char)buf[j++];
        if (j < n && buf[j] == '|' && v.length()) { found = v; off = limit; break; }
      }
    }
    free(buf);
    return found;
  }

  void sendInfo() {
    if (!otherScanned) {
      otherScanned = true;
      otherVer = Update.canRollBack() ? scanVersion(esp_ota_get_next_update_partition(nullptr)) : "";
    }
    const esp_partition_t* run = esp_ota_get_running_partition();
    const esp_partition_t* next = esp_ota_get_next_update_partition(nullptr);
    JsonDocument doc;
    doc["version"]  = FW_VERSION;
    doc["running"]  = run ? run->label : "?";
    doc["slot"]     = next ? next->size : 0;          // max. veľkosť firmware.bin
    doc["sketch"]   = ESP.getSketchSize();
    doc["other"]    = otherVer;                        // "" = druhá pozícia je prázdna
    doc["pending"]  = pending;
    doc["note"]     = note;
    doc["uptime"]   = millis() / 1000;
    doc["heap"]     = ESP.getFreeHeap();
    doc["psram"]    = ESP.getFreePsram();
    doc["rssi"]     = WiFi.RSSI();
    doc["ip"]       = WiFi.localIP().toString();
    doc["host"]     = MDNS_NAME;
    doc["otaPort"]  = OTA_PORT;
    doc["otaAuth"]  = OTA_PASSWORD[0] != 0;
    String out;
    serializeJson(doc, out);
    srv->sendHeader("Cache-Control", "no-store");
    srv->send(200, "application/json; charset=utf-8", out);
  }

  // ---------- Nahratie firmware.bin z webu ----------
  void onUpload() {
    HTTPUpload& u = srv->upload();
    switch (u.status) {
      case UPLOAD_FILE_START: {
        upErr = "";
        upStarted = true;
        upHeaderOk = false;
        upExpected = srv->hasArg("size") ? (size_t)srv->arg("size").toInt() : 0;
        if (busyFlag) { upErr = L("Už prebieha iná aktualizácia.", "Už probíhá jiná aktualizace.", "Another update is already running."); break; }
        const esp_partition_t* next = esp_ota_get_next_update_partition(nullptr);
        if (!next) { upErr = errText(UPDATE_ERROR_NO_PARTITION); break; }
        if (upExpected > next->size) { upErr = errText(UPDATE_ERROR_SIZE); break; }
        startUi(L("cez web", "přes web", "via web"));
        if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) {
          upErr = errText(Update.getError());
          failUi(upErr.c_str());
        }
        break;
      }
      case UPLOAD_FILE_WRITE:
        if (upErr.length()) break;
        if (!upHeaderOk) {
          const char* e = checkHeader(u.buf, u.currentSize);
          if (e) { upErr = e; failUi(e); break; }
          upHeaderOk = true;
        }
        if (Update.write(u.buf, u.currentSize) != u.currentSize) {
          upErr = errText(Update.getError());
          failUi(upErr.c_str());
          break;
        }
        progressUi(u.totalSize, upExpected ? upExpected : (size_t)srv->clientContentLength(),
                   L("cez web", "přes web", "via web"));
        break;
      case UPLOAD_FILE_END:
        if (upErr.length()) break;
        if (!upHeaderOk) { upErr = L("Súbor je prázdny.", "Soubor je prázdný.", "The file is empty."); failUi(upErr.c_str()); break; }
        if (upExpected && u.totalSize != upExpected) {
          upErr = L("Súbor neprišiel celý – skús to znova.", "Soubor nepřišel celý – zkus to znovu.", "The file did not arrive complete – try again.");
          failUi(upErr.c_str());
          break;
        }
        if (!Update.end(true)) {           // tu sa kontroluje SHA-256 a prepne sa pozícia
          upErr = errText(Update.getError());
          failUi(upErr.c_str());
          break;
        }
        markPending();
        UI::showUpdate(L("Hotovo!", "Hotovo!", "Done!"), L("Reštartujem…", "Restartuji…", "Restarting…"), 100);
        break;
      case UPLOAD_FILE_ABORTED:
        if (upErr.length()) break;
        upErr = L("Prenos sa prerušil – skús to znova.", "Přenos se přerušil – zkus to znovu.", "The transfer was interrupted – try again.");
        if (busyFlag) failUi(upErr.c_str());
        break;
    }
  }

  void onUploadDone() {
    if (!upStarted) upErr = L("Nebol vybraný žiadny súbor.", "Nebyl vybrán žádný soubor.", "No file selected.");
    upStarted = false;
    if (upErr.length()) {
      srv->send(400, "text/plain; charset=utf-8", upErr);
      return;
    }
    srv->sendHeader("Connection", "close");
    srv->send(200, "application/json", "{\"ok\":true}");
    rebootAt = millis() + 1500;
  }

  void onRollback() {
    if (busyFlag) { srv->send(409, "text/plain; charset=utf-8", L("Práve prebieha aktualizácia.", "Právě probíhá aktualizace.", "An update is in progress.")); return; }
    if (!Update.canRollBack() || !Update.rollBack()) {
      srv->send(400, "text/plain; charset=utf-8", L("V druhej pozícii nie je použiteľný program.", "Ve druhé pozici není použitelný program.", "No usable program in the second slot."));
      return;
    }
    prefs.putBool("pending", false);
    prefs.putString("note", L("Prepnuté späť na predchádzajúcu verziu (z verzie " FW_VERSION ").",
                              "Přepnuto zpět na předchozí verzi (z verze " FW_VERSION ").",
                              "Switched back to the previous version (from " FW_VERSION ")."));
    busyFlag = true;
    if (hooks.before) hooks.before();
    UI::showUpdate(L("Predchádzajúca", "Předchozí", "Previous"), L("verzia – reštart…", "verze – restart…", "version – restart…"), -1);
    srv->sendHeader("Connection", "close");
    srv->send(200, "application/json", "{\"ok\":true}");
    rebootAt = millis() + 1500;
  }

  void onRestart() {
    if (busyFlag) { srv->send(409, "text/plain; charset=utf-8", L("Práve prebieha aktualizácia.", "Právě probíhá aktualizace.", "An update is in progress.")); return; }
    busyFlag = true;
    if (hooks.before) hooks.before();
    UI::showUpdate(L("Reštart", "Restart", "Restart"), L("o chvíľu som späť", "za chvíli jsem zpět", "back in a moment"), -1);
    srv->sendHeader("Connection", "close");
    srv->send(200, "application/json", "{\"ok\":true}");
    rebootAt = millis() + 1000;
  }
}

namespace Ota {

const char* version() { return FW_VERSION; }

void bootCheck() {
  prefs.begin("ota", false);
  note = prefs.getString("note", "");
  pending = prefs.getBool("pending", false);
  if (!pending) return;

  // Nová verzia beží prvýkrát (alebo znova). Rátame len pády, nie vypnutie.
  esp_reset_reason_t r = esp_reset_reason();
  bool crash = r == ESP_RST_PANIC || r == ESP_RST_INT_WDT || r == ESP_RST_TASK_WDT ||
               r == ESP_RST_WDT;
  uint8_t crashes = prefs.getUChar("crashes", 0) + (crash ? 1 : 0);
  prefs.putUChar("crashes", crashes);
  Serial.printf("[ota] nova verzia %s, pady pri starte: %u\n", FW_VERSION, crashes);
  if (crashes >= OTA_MAX_CRASHES) {
    prefs.putBool("pending", false);
    prefs.putUChar("crashes", 0);
    if (Update.rollBack()) {
      prefs.putString("note", L("Verzia " FW_VERSION " sa opakovane zrútila – rádio sa vrátilo "
                                "k predchádzajúcej verzii.",
                                "Verze " FW_VERSION " opakovaně spadla – rádio se vrátilo "
                                "k předchozí verzi.",
                                "Version " FW_VERSION " crashed repeatedly – the radio returned "
                                "to the previous version."));
      Serial.println("[ota] vraciam predchadzajucu verziu");
      delay(200);
      ESP.restart();
    }
  }
}

void attachWeb(WebServer& server) {
  srv = &server;
  server.on("/api/ota",          HTTP_GET,  sendInfo);
  server.on("/api/ota/upload",   HTTP_POST, onUploadDone, onUpload);
  server.on("/api/ota/rollback", HTTP_POST, onRollback);
  server.on("/api/restart",      HTTP_POST, onRestart);
}

void begin(const Hooks& h) {
  hooks = h;
  // Nahrávanie z VS Code (PlatformIO upload_protocol = espota)
  ArduinoOTA.setHostname(MDNS_NAME);
  ArduinoOTA.setPort(OTA_PORT);
  ArduinoOTA.setMdnsEnabled(false);          // mDNS už spustila webová stránka
  if (OTA_PASSWORD[0]) ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([] {
    startUi(ArduinoOTA.getCommand() == U_FLASH ? L("z počítača", "z počítače", "from PC") : L("súbory z PC", "soubory z PC", "files from PC"));
  });
  ArduinoOTA.onProgress([](unsigned int done, unsigned int total) {
    progressUi(done, total, ArduinoOTA.getCommand() == U_FLASH ? L("z počítača", "z počítače", "from PC") : L("súbory z PC", "soubory z PC", "files from PC"));
  });
  ArduinoOTA.onEnd([] {
    if (ArduinoOTA.getCommand() == U_FLASH) markPending();
    UI::showUpdate(L("Hotovo!", "Hotovo!", "Done!"), L("Reštartujem…", "Restartuji…", "Restarting…"), 100);
  });
  ArduinoOTA.onError([](ota_error_t e) {
    failUi(e == OTA_AUTH_ERROR ? L("Nesprávne heslo.", "Nesprávné heslo.", "Wrong password.") :
           e == OTA_END_ERROR  ? L("Súbor je poškodený.", "Soubor je poškozený.", "The file is corrupted.") : L("Prenos sa prerušil.", "Přenos se přerušil.", "The transfer was interrupted."));
  });
  ArduinoOTA.begin();
  MDNS.enableArduino(OTA_PORT, OTA_PASSWORD[0] != 0);
  Serial.printf("[ota] %s\n", IRADIO_FW_TAG);
  Serial.printf("[ota] verzia %s, nahravanie cez WiFi: %s.local:%u\n", FW_VERSION, MDNS_NAME,
                OTA_PORT);
}

void loop() {
  ArduinoOTA.handle();
  uint32_t now = millis();
  if (rebootAt && (int32_t)(now - rebootAt) >= 0) {
    Serial.println("[ota] restart");
    Stats::saveNow();                      // štatistiky počúvania (v11.12)
    delay(100);
    ESP.restart();
  }
  if (afterAt && (int32_t)(now - afterAt) >= 0) {
    afterAt = 0;
    busyFlag = false;
    if (hooks.after) hooks.after();
  }
  // Nová verzia beží OTA_CONFIRM_S sekúnd bez pádu => je v poriadku
  if (pending && now > OTA_CONFIRM_S * 1000UL) {
    pending = false;
    prefs.putBool("pending", false);
    prefs.putUChar("crashes", 0);
    String from = prefs.getString("from", "");
    note = String(L("Aktualizácia ", "Aktualizace ", "Update ")) +
           (from.length() ? String(L("z verzie ", "z verze ", "from ")) + from + " " : String()) +
           L("na verziu " FW_VERSION " prebehla v poriadku.", "na verzi " FW_VERSION " proběhla v pořádku.",
             "to version " FW_VERSION " completed OK.");
    prefs.putString("note", note);
    otherScanned = false;
    Serial.println("[ota] nova verzia potvrdena");
  }
}

bool busy() { return busyFlag; }

}
