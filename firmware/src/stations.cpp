#include "stations.h"
#include "config.h"
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <vector>

// ------------------------------------------------------------
//  Predvolené stanice – použijú sa pri prvom spustení alebo po
//  "Obnoviť predvolené" na webovej stránke. Ďalšie stanice si
//  pridávaj cez webovú stránku rádia (adresa je na displeji).
// ------------------------------------------------------------
struct DefaultStation { const char* name; const char* url; };

static const DefaultStation kDefaults[] = {
  { "Radio Slovensko", "http://icecast.stv.livebox.sk/slovensko_128.mp3" },
  { "Radio FM",        "http://icecast.stv.livebox.sk/fm_128.mp3" },
  { "Radio Devin",     "http://icecast.stv.livebox.sk/devin_128.mp3" },
  { "Radio Regina",    "http://icecast.stv.livebox.sk/regina-ba_128.mp3" },
  { "Radio Expres",    "http://stream.expres.sk/128.mp3" },
  { "Europa 2",        "http://stream.bauermedia.sk/europa2.mp3" },
  { "Fun Radio",       "http://stream.funradio.sk:8000/fun128.mp3" },
  { "Radio Melody",    "http://stream.bauermedia.sk/melody-hi.mp3" },
  { "SomaFM Groove",   "http://ice1.somafm.com/groovesalad-128-mp3" },
  { "BBC World Svc",   "http://stream.live.vc.bbcmedia.co.uk/bbc_world_service" },
};

static const char* kFile = "/stations.json";
static std::vector<Station> list;
static bool fsOk = false;

static void loadDefaults() {
  list.clear();
  for (auto& d : kDefaults) list.push_back({ d.name, d.url });
}

static bool save() {
  if (!fsOk) return false;
  File f = LittleFS.open(kFile, "w");
  if (!f) { Serial.println("[stanice] neviem zapisat subor"); return false; }
  JsonDocument doc;
  JsonArray arr = doc.to<JsonArray>();
  for (auto& s : list) {
    JsonObject o = arr.add<JsonObject>();
    o["name"] = s.name;
    o["url"]  = s.url;
  }
  serializeJson(doc, f);
  f.close();
  Serial.printf("[stanice] ulozenych %u stanic\n", (unsigned)list.size());
  return true;
}

namespace Stations {

void begin() {
  fsOk = LittleFS.begin(true);          // true = pri prvom spustení naformátuj
  if (!fsOk) {
    Serial.println("[stanice] LittleFS nefunguje, pouzivam predvolene");
    loadDefaults();
    return;
  }
  File f = LittleFS.open(kFile, "r");
  if (!f) {
    Serial.println("[stanice] prve spustenie, ukladam predvolene");
    loadDefaults();
    save();
    return;
  }
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  list.clear();
  if (!err && doc.is<JsonArray>()) {
    for (JsonObject o : doc.as<JsonArray>()) {
      String name = o["name"] | "";
      String url  = o["url"]  | "";
      if (url.length() == 0) continue;
      if (name.length() == 0) name = url;
      list.push_back({ name, url });
      if ((int)list.size() >= MAX_STATIONS) break;
    }
  }
  if (list.empty()) {
    Serial.println("[stanice] subor je poskodeny, pouzivam predvolene");
    loadDefaults();
  }
  Serial.printf("[stanice] nacitanych %u stanic\n", (unsigned)list.size());
}

int count()    { return list.size(); }
int maxCount() { return MAX_STATIONS; }

const Station& get(int index) {
  if (index < 0) index = 0;
  if (index >= count()) index = count() - 1;
  return list[index];
}

int add(const String& name, const String& url) {
  if ((int)list.size() >= MAX_STATIONS) return -1;
  String u = url; u.trim();
  if (!u.startsWith("http://") && !u.startsWith("https://")) return -1;
  String n = name; n.trim();
  if (n.length() == 0) n = u;
  if (n.length() > 60) n = n.substring(0, 60);
  list.push_back({ n, u });
  save();
  return list.size() - 1;
}

bool remove(int index) {
  if (index < 0 || index >= count() || count() <= 1) return false;
  list.erase(list.begin() + index);
  return save();
}

bool move(int index, int dir) {
  int to = index + dir;
  if (index < 0 || index >= count() || to < 0 || to >= count()) return false;
  std::swap(list[index], list[to]);
  return save();
}

bool rename(int index, const String& name) {
  if (index < 0 || index >= count()) return false;
  String n = name; n.trim();
  if (n.length() == 0) return false;
  if (n.length() > 60) n = n.substring(0, 60);
  list[index].name = n;
  return save();
}

void resetToDefaults() {
  loadDefaults();
  save();
}

}
