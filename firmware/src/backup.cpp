#include "backup.h"
#include "config.h"
#include "i18n.h"
#include "display_ui.h"
#include "stats.h"
#include "catalog.h"
#include <WebServer.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <nvs.h>
#include <nvs_flash.h>
#include <time.h>

using I18n::L;

// Formát zálohy: jeden JSON súbor
// {
//   "format": "esp32-internet-radio-backup", "version": 1, "fw": "11.9", "created": "...",
//   "stations": [ {"name": "...", "url": "..."} ],
//   "nvs": { "radio": { "volume": {"t":"u8","v":8}, ... }, "weather": {...}, ... }
// }
// Typy: u8 i8 u16 i16 u32 i32 u64 i64 str blob (blob = hex, napr. float súradnice).

namespace {

const char* FORMAT   = "esp32-internet-radio-backup";
const int   VERSION  = 1;
const char* RESTORE_FILE  = "/restore.json";
const char* STATIONS = "/stations.json";
const size_t MAX_BODY = 64 * 1024;

// Menné priestory NVS, ktoré sa zálohujú. Zámerne chýba:
//   nvs.net80211 (WiFi a heslo), "ota" (stav aktualizácie), "iss" (len cache dráhy ISS).
const char* const NS_LIST[] = { "radio", "weather", "air", "issal", "sched", "oznam", "pripom", "senior",
#if ROOM_SENSOR
                                "room",              // korekcia senzora (variant AHT20)
#endif
};

WebServer* srv = nullptr;
uint32_t rebootAt = 0;

bool nsAllowed(const char* ns) {
  for (auto n : NS_LIST) if (strcmp(n, ns) == 0) return true;
  return false;
}

const char* typeName(nvs_type_t t) {
  switch (t) {
    case NVS_TYPE_U8:  return "u8";
    case NVS_TYPE_I8:  return "i8";
    case NVS_TYPE_U16: return "u16";
    case NVS_TYPE_I16: return "i16";
    case NVS_TYPE_U32: return "u32";
    case NVS_TYPE_I32: return "i32";
    case NVS_TYPE_U64: return "u64";
    case NVS_TYPE_I64: return "i64";
    case NVS_TYPE_STR: return "str";
    case NVS_TYPE_BLOB: return "blob";
    default: return nullptr;
  }
}

String toHex(const uint8_t* d, size_t n) {
  static const char* H = "0123456789abcdef";
  String s; s.reserve(n * 2);
  for (size_t i = 0; i < n; i++) { s += H[d[i] >> 4]; s += H[d[i] & 15]; }
  return s;
}

int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

bool fromHex(const char* s, std::vector<uint8_t>& out) {
  size_t n = strlen(s);
  if (n % 2) return false;
  out.resize(n / 2);
  for (size_t i = 0; i < n / 2; i++) {
    int a = hexVal(s[2 * i]), b = hexVal(s[2 * i + 1]);
    if (a < 0 || b < 0) return false;
    out[i] = (a << 4) | b;
  }
  return true;
}

// ---------- záloha ----------

void dumpNs(const char* ns, JsonObject out) {
  nvs_handle_t h;
  if (nvs_open(ns, NVS_READONLY, &h) != ESP_OK) return;   // menný priestor ešte neexistuje
  nvs_iterator_t it = nullptr;
  esp_err_t e = nvs_entry_find(NVS_DEFAULT_PART_NAME, ns, NVS_TYPE_ANY, &it);
  while (e == ESP_OK) {
    nvs_entry_info_t info;
    nvs_entry_info(it, &info);
    const char* tn = typeName(info.type);
    if (tn) {
      JsonObject o = out[String(info.key)].to<JsonObject>();
      o["t"] = tn;
      const char* k = info.key;
      switch (info.type) {
        case NVS_TYPE_U8:  { uint8_t  v; if (nvs_get_u8 (h, k, &v) == ESP_OK) o["v"] = v; break; }
        case NVS_TYPE_I8:  { int8_t   v; if (nvs_get_i8 (h, k, &v) == ESP_OK) o["v"] = v; break; }
        case NVS_TYPE_U16: { uint16_t v; if (nvs_get_u16(h, k, &v) == ESP_OK) o["v"] = v; break; }
        case NVS_TYPE_I16: { int16_t  v; if (nvs_get_i16(h, k, &v) == ESP_OK) o["v"] = v; break; }
        case NVS_TYPE_U32: { uint32_t v; if (nvs_get_u32(h, k, &v) == ESP_OK) o["v"] = v; break; }
        case NVS_TYPE_I32: { int32_t  v; if (nvs_get_i32(h, k, &v) == ESP_OK) o["v"] = v; break; }
        case NVS_TYPE_U64: { uint64_t v; if (nvs_get_u64(h, k, &v) == ESP_OK) o["v"] = String(v); break; }
        case NVS_TYPE_I64: { int64_t  v; if (nvs_get_i64(h, k, &v) == ESP_OK) o["v"] = String(v); break; }
        case NVS_TYPE_STR: {
          size_t len = 0;
          if (nvs_get_str(h, k, nullptr, &len) == ESP_OK && len) {
            std::vector<char> buf(len);
            if (nvs_get_str(h, k, buf.data(), &len) == ESP_OK) o["v"] = String(buf.data());
          }
          break;
        }
        case NVS_TYPE_BLOB: {
          size_t len = 0;
          if (nvs_get_blob(h, k, nullptr, &len) == ESP_OK) {
            std::vector<uint8_t> buf(len ? len : 1);
            if (nvs_get_blob(h, k, buf.data(), &len) == ESP_OK) o["v"] = toHex(buf.data(), len);
          }
          break;
        }
        default: break;
      }
      if (o["v"].isNull()) out.remove(String(info.key));
    }
    e = nvs_entry_next(&it);
  }
  nvs_release_iterator(it);
  nvs_close(h);
}

void onBackup() {
  JsonDocument doc;
  doc["format"]  = FORMAT;
  doc["version"] = VERSION;
  doc["fw"]      = FW_VERSION;
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  char date[24] = "";
  bool timeOk = t.tm_year > 120;
  if (timeOk) strftime(date, sizeof(date), "%Y-%m-%d %H:%M", &t);
  doc["created"] = String(date);

  // Stanice – priamo obsah /stations.json (ten istý formát)
  JsonArray st = doc["stations"].to<JsonArray>();
  File f = LittleFS.open(STATIONS, "r");
  if (f) {
    JsonDocument sd;
    if (!deserializeJson(sd, f) && sd.is<JsonArray>()) {
      for (JsonObject o : sd.as<JsonArray>()) {
        JsonObject n = st.add<JsonObject>();
        n["name"] = o["name"] | "";
        n["url"]  = o["url"]  | "";
      }
    }
    f.close();
  }

  JsonObject nvs = doc["nvs"].to<JsonObject>();
  for (auto ns : NS_LIST) dumpNs(ns, nvs[ns].to<JsonObject>());

  // Štatistiky počúvania (v11.12) – staršie verzie túto časť ignorujú
  Stats::toJson(doc["stats"].to<JsonObject>());
  // Katalóg na rádiu – žánre a krajiny v menu (v11.13)
  Catalog::toJson(doc["catalog"].to<JsonObject>());

  String out;
  serializeJsonPretty(doc, out);
  char fname[48];
  if (timeOk) strftime(fname, sizeof(fname), "radio-zaloha-%Y-%m-%d.json", &t);
  else strcpy(fname, "radio-zaloha.json");
  srv->sendHeader("Content-Disposition", String("attachment; filename=\"") + fname + "\"");
  srv->sendHeader("Cache-Control", "no-store");
  srv->send(200, "application/json; charset=utf-8", out);
  Serial.printf("[zaloha] stiahnuta, %u B\n", (unsigned)out.length());
}

// ---------- kontrola ----------

bool keyOk(const char* k) { size_t n = strlen(k); return n > 0 && n < NVS_KEY_NAME_MAX_SIZE; }

// Vráti prázdny reťazec, ak je záloha v poriadku; inak popis chyby.
String validate(JsonDocument& doc, int* nStations = nullptr, int* nKeys = nullptr) {
  if (!doc.is<JsonObject>() || strcmp(doc["format"] | "", FORMAT) != 0)
    return L("Toto nie je záloha Internetového rádia.", "Toto není záloha Internetového rádia.",
             "This is not an Internet radio backup.");
  int ver = doc["version"] | 0;
  if (ver < 1 || ver > VERSION)
    return L("Záloha je z novšej verzie firmvéru – najprv aktualizuj rádio.",
             "Záloha je z novější verze firmwaru – nejdřív aktualizuj rádio.",
             "The backup is from a newer firmware – update the radio first.");
  JsonArray st = doc["stations"].as<JsonArray>();
  if (st.isNull() || st.size() == 0 || (int)st.size() > MAX_STATIONS)
    return L("Zoznam staníc v zálohe je prázdny alebo poškodený.",
             "Seznam stanic v záloze je prázdný nebo poškozený.",
             "The station list in the backup is empty or damaged.");
  for (JsonObject o : st) {
    const char* u = o["url"] | "";
    if (strncmp(u, "http://", 7) != 0 && strncmp(u, "https://", 8) != 0)
      return L("V zálohe je stanica s neplatnou adresou.", "V záloze je stanice s neplatnou adresou.",
               "The backup contains a station with an invalid address.");
  }
  JsonObject nvs = doc["nvs"].as<JsonObject>();
  if (nvs.isNull())
    return L("V zálohe chýbajú nastavenia.", "V záloze chybí nastavení.", "The backup has no settings.");
  int keys = 0;
  for (JsonPair ns : nvs) {
    if (!nsAllowed(ns.key().c_str())) continue;          // neznáme časti ticho preskočíme
    JsonObject kv = ns.value().as<JsonObject>();
    if (kv.isNull()) return String(L("Poškodená časť nastavení: ", "Poškozená část nastavení: ", "Damaged settings part: ")) + ns.key().c_str();
    for (JsonPair p : kv) {
      const char* t = p.value()["t"] | "";
      JsonVariant v = p.value()["v"];
      bool ok = keyOk(p.key().c_str());
      if (!strcmp(t, "str") || !strcmp(t, "blob") || !strcmp(t, "u64") || !strcmp(t, "i64"))
        ok = ok && v.is<const char*>();
      else if (!strcmp(t, "u8") || !strcmp(t, "i8") || !strcmp(t, "u16") || !strcmp(t, "i16") ||
               !strcmp(t, "u32") || !strcmp(t, "i32"))
        ok = ok && v.is<long long>();
      else ok = false;
      if (ok && !strcmp(t, "blob")) { std::vector<uint8_t> b; ok = fromHex(v.as<const char*>(), b); }
      if (!ok) return String(L("Poškodené nastavenie: ", "Poškozené nastavení: ", "Damaged setting: ")) +
                      ns.key().c_str() + "/" + p.key().c_str();
      keys++;
    }
  }
  if (nStations) *nStations = st.size();
  if (nKeys) *nKeys = keys;
  return "";
}

// ---------- obnova ----------

void onRestore() {
  String body = srv->arg("plain");
  if (body.length() == 0 || body.length() > MAX_BODY) {
    srv->send(400, "text/plain; charset=utf-8",
              L("Súbor je prázdny alebo príliš veľký.", "Soubor je prázdný nebo příliš velký.", "The file is empty or too large."));
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, body)) {
    srv->send(400, "text/plain; charset=utf-8",
              L("Súbor nie je platný JSON – vyber zálohu stiahnutú z rádia.",
                "Soubor není platný JSON – vyber zálohu staženou z rádia.",
                "The file is not valid JSON – choose a backup downloaded from the radio."));
    return;
  }
  int nSt = 0, nKeys = 0;
  String err = validate(doc, &nSt, &nKeys);
  if (err.length()) { srv->send(400, "text/plain; charset=utf-8", err); return; }

  File f = LittleFS.open(RESTORE_FILE, "w");
  if (!f || f.print(body) != body.length()) {
    if (f) f.close();
    LittleFS.remove(RESTORE_FILE);
    srv->send(500, "text/plain; charset=utf-8",
              L("Zálohu sa nepodarilo uložiť do rádia.", "Zálohu se nepodařilo uložit do rádia.", "Could not store the backup in the radio."));
    return;
  }
  f.close();
  Serial.printf("[zaloha] obnova pripravena: %d stanic, %d nastaveni – restart\n", nSt, nKeys);
  UI::showUpdate(L("Obnova zálohy", "Obnova zálohy", "Restoring backup"),
                 L("reštart…", "restart…", "restarting…"), -1);
  JsonDocument r;
  r["ok"] = true;
  r["stations"] = nSt;
  r["settings"] = nKeys;
  String out;
  serializeJson(r, out);
  srv->sendHeader("Connection", "close");
  srv->send(200, "application/json", out);
  rebootAt = millis() + 1500;
}

bool writeKey(nvs_handle_t h, const char* k, const char* t, JsonVariant v) {
  if (!strcmp(t, "u8"))  return nvs_set_u8 (h, k, (uint8_t) v.as<long long>()) == ESP_OK;
  if (!strcmp(t, "i8"))  return nvs_set_i8 (h, k, (int8_t)  v.as<long long>()) == ESP_OK;
  if (!strcmp(t, "u16")) return nvs_set_u16(h, k, (uint16_t)v.as<long long>()) == ESP_OK;
  if (!strcmp(t, "i16")) return nvs_set_i16(h, k, (int16_t) v.as<long long>()) == ESP_OK;
  if (!strcmp(t, "u32")) return nvs_set_u32(h, k, (uint32_t)v.as<long long>()) == ESP_OK;
  if (!strcmp(t, "i32")) return nvs_set_i32(h, k, (int32_t) v.as<long long>()) == ESP_OK;
  if (!strcmp(t, "u64")) return nvs_set_u64(h, k, strtoull(v.as<const char*>(), nullptr, 10)) == ESP_OK;
  if (!strcmp(t, "i64")) return nvs_set_i64(h, k, strtoll (v.as<const char*>(), nullptr, 10)) == ESP_OK;
  if (!strcmp(t, "str")) return nvs_set_str(h, k, v.as<const char*>()) == ESP_OK;
  if (!strcmp(t, "blob")) {
    std::vector<uint8_t> b;
    if (!fromHex(v.as<const char*>(), b)) return false;
    return nvs_set_blob(h, k, b.data(), b.size()) == ESP_OK;
  }
  return false;
}

}  // namespace

namespace Backup {

void applyPending() {
  if (!LittleFS.begin(true)) return;
  if (!LittleFS.exists(RESTORE_FILE)) return;
  File f = LittleFS.open(RESTORE_FILE, "r");
  JsonDocument doc;
  DeserializationError de = f ? deserializeJson(doc, f) : DeserializationError::InvalidInput;
  if (f) f.close();
  LittleFS.remove(RESTORE_FILE);                 // nikdy nie dvakrát (ani pri páde počas obnovy)
  if (de || validate(doc).length()) {
    Serial.println("[zaloha] subor obnovy je poskodeny, ignorujem");
    return;
  }

  // 1) stanice
  JsonDocument sd;
  JsonArray arr = sd.to<JsonArray>();
  for (JsonObject o : doc["stations"].as<JsonArray>()) {
    JsonObject n = arr.add<JsonObject>();
    n["name"] = o["name"] | "";
    n["url"]  = o["url"]  | "";
  }
  File sf = LittleFS.open(STATIONS, "w");
  if (sf) { serializeJson(sd, sf); sf.close(); }

  // 1b) štatistiky počúvania (v11.12), ak sú v zálohe
  if (doc["stats"].is<JsonObject>()) {
    File tf = LittleFS.open("/stats.json", "w");
    if (tf) { serializeJson(doc["stats"], tf); tf.close(); }
  }
  // 1c) žánre a krajiny katalógu (v11.13)
  if (doc["catalog"].is<JsonObject>()) {
    File cf = LittleFS.open("/catalog.json", "w");
    if (cf) { serializeJson(doc["catalog"], cf); cf.close(); }
  }

  // 2) nastavenia – každý zálohovaný menný priestor sa najprv vymaže,
  //    aby chýbajúce kľúče dostali predvolené hodnoty
  int ok = 0, bad = 0;
  for (JsonPair ns : doc["nvs"].as<JsonObject>()) {
    if (!nsAllowed(ns.key().c_str())) continue;
    nvs_handle_t h;
    if (nvs_open(ns.key().c_str(), NVS_READWRITE, &h) != ESP_OK) { bad++; continue; }
    nvs_erase_all(h);
    for (JsonPair p : ns.value().as<JsonObject>()) {
      if (writeKey(h, p.key().c_str(), p.value()["t"] | "", p.value()["v"])) ok++; else bad++;
    }
    nvs_commit(h);
    nvs_close(h);
  }
  Serial.printf("[zaloha] obnovene: %u stanic, %d nastaveni (%d chyb)\n",
                (unsigned)arr.size(), ok, bad);
}

void attachWeb(WebServer& server) {
  srv = &server;
  server.on("/api/backup",  HTTP_GET,  onBackup);
  server.on("/api/restore", HTTP_POST, onRestore);
}

void loop() {
  if (rebootAt && (int32_t)(millis() - rebootAt) >= 0) {
    Serial.println("[zaloha] restartujem");
    delay(100);
    ESP.restart();
  }
}

}  // namespace Backup
