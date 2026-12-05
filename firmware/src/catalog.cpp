#include "catalog.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <LittleFS.h>
#include <vector>
#include <esp_heap_caps.h>
#include "i18n.h"
#include "text_util.h"

namespace {
  const char* FILE_PATH = "/catalog.json";

  struct Name { const char* v; const char* sk; const char* cs; const char* en; };

  // Predvolené žánre (tag v radio-browser.info) – poradie = poradie v menu
  const Name GENRES[] = {
    { "rock", "Rock", "Rock", "Rock" },
    { "pop", "Pop", "Pop", "Pop" },
    { "jazz", "Jazz", "Jazz", "Jazz" },
    { "classical", "Klasika", "Klasika", "Classical" },
    { "news", "Správy", "Zprávy", "News" },
    { "oldies", "Oldies", "Oldies", "Oldies" },
    { "80s", "80. roky", "80. léta", "80s" },
    { "90s", "90. roky", "90. léta", "90s" },
    { "blues", "Blues", "Blues", "Blues" },
    { "chillout", "Chillout", "Chillout", "Chillout" },
    { "lounge", "Lounge", "Lounge", "Lounge" },
    { "electronic", "Elektronika", "Elektronika", "Electronic" },
    { "dance", "Dance", "Dance", "Dance" },
    { "country", "Country", "Country", "Country" },
    { "reggae", "Reggae", "Reggae", "Reggae" },
    { "latin", "Latino", "Latino", "Latin" },
    { "folk", "Folk", "Folk", "Folk" },
    { "soul", "Soul", "Soul", "Soul" },
    { "funk", "Funk", "Funk", "Funk" },
    { "ambient", "Ambient", "Ambient", "Ambient" },
    { "metal", "Metal", "Metal", "Metal" },
    { "christmas", "Vianočné", "Vánoční", "Christmas" },
  };
  // ďalšie známe žánre (pridané na webe dostanú pekný názov)
  const Name GENRES_EXTRA[] = {
    { "hits", "Hity", "Hity", "Hits" },
    { "talk", "Hovorené slovo", "Mluvené slovo", "Talk" },
    { "disco", "Disco", "Disco", "Disco" },
    { "salsa", "Salsa", "Salsa", "Salsa" },
    { "afrobeat", "Afrobeat", "Afrobeat", "Afrobeat" },
    { "bollywood", "Bollywood", "Bollywood", "Bollywood" },
    { "kpop", "K-pop", "K-pop", "K-pop" },
    { "jpop", "J-pop", "J-pop", "J-pop" },
    { "hip-hop", "Hip-hop", "Hip-hop", "Hip-hop" },
    { "instrumental", "Inštrumentálna", "Instrumentální", "Instrumental" },
    { "world", "Svetová hudba", "World music", "World music" },
    { "children", "Pre deti", "Pro děti", "Children" },
    { "60s", "60. roky", "60. léta", "60s" },
    { "70s", "70. roky", "70. léta", "70s" },
  };

  // Predvolené krajiny: najprv susedia a Európa, potom exotika.
  // "US/Hawaii" = krajina + štát (radio-browser.info pozná štáty v USA).
  const Name COUNTRIES[] = {
    { "SK", "Slovensko", "Slovensko", "Slovakia" },
    { "CZ", "Česko", "Česko", "Czechia" },
    { "AT", "Rakúsko", "Rakousko", "Austria" },
    { "HU", "Maďarsko", "Maďarsko", "Hungary" },
    { "PL", "Poľsko", "Polsko", "Poland" },
    { "DE", "Nemecko", "Německo", "Germany" },
    { "IT", "Taliansko", "Itálie", "Italy" },
    { "FR", "Francúzsko", "Francie", "France" },
    { "GB", "Veľká Británia", "Velká Británie", "United Kingdom" },
    { "IE", "Írsko", "Irsko", "Ireland" },
    { "GR", "Grécko", "Řecko", "Greece" },
    { "US", "USA", "USA", "USA" },
    { "BR", "Brazília", "Brazílie", "Brazil" },
    { "CU", "Kuba", "Kuba", "Cuba" },
    { "JM", "Jamajka", "Jamajka", "Jamaica" },
    { "MX", "Mexiko", "Mexiko", "Mexico" },
    { "CO", "Kolumbia", "Kolumbie", "Colombia" },
    { "PE", "Peru", "Peru", "Peru" },
    { "AR", "Argentína", "Argentina", "Argentina" },
    { "CV", "Kapverdy", "Kapverdy", "Cape Verde" },
    { "SN", "Senegal", "Senegal", "Senegal" },
    { "ML", "Mali", "Mali", "Mali" },
    { "MA", "Maroko", "Maroko", "Morocco" },
    { "ET", "Etiópia", "Etiopie", "Ethiopia" },
    { "MG", "Madagaskar", "Madagaskar", "Madagascar" },
    { "IS", "Island", "Island", "Iceland" },
    { "TR", "Turecko", "Turecko", "Turkey" },
    { "IN", "India", "Indie", "India" },
    { "NP", "Nepál", "Nepál", "Nepal" },
    { "MN", "Mongolsko", "Mongolsko", "Mongolia" },
    { "JP", "Japonsko", "Japonsko", "Japan" },
    { "TH", "Thajsko", "Thajsko", "Thailand" },
    { "ID", "Indonézia", "Indonésie", "Indonesia" },
    { "NZ", "Nový Zéland", "Nový Zéland", "New Zealand" },
    { "US/Hawaii", "Havaj", "Havaj", "Hawaii" },
    { "PF", "Tahiti", "Tahiti", "Tahiti" },
    { "RE", "Réunion", "Réunion", "Réunion" },
  };

  std::vector<Catalog::Item> genres, countries;

  // ---- sťahovanie na pozadí ----
  SemaphoreHandle_t mtx = nullptr;
  TaskHandle_t      task = nullptr;
  volatile Catalog::State st = Catalog::IDLE;
  volatile uint32_t reqGen = 0;            // každé request() zvýši – staré výsledky sa zahodia
  bool   reqCountry = false;
  String reqValue;
  std::vector<Catalog::Result> res;
  Catalog::Result empty;
  String lastErr;                          // posledná chyba sťahovania (displej, web, Serial)

  template <size_t N>
  const Name* find(const Name (&t)[N], const String& v) {
    for (size_t i = 0; i < N; i++) if (v.equalsIgnoreCase(t[i].v)) return &t[i];
    return nullptr;
  }

  const char* pickLang(const Name* n) { return L(n->sk, n->cs, n->en); }

  String enc(const String& v) {
    String o;
    for (size_t i = 0; i < v.length(); i++) {
      char c = v[i];
      if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.') o += c;
      else { char h[4]; snprintf(h, sizeof(h), "%%%02X", (uint8_t)c); o += h; }
    }
    return o;
  }

  // Názov stanice: bez nadbytočných medzier, rozumne dlhý
  String cleanName(const char* s) {
    String o;
    bool sp = false;
    for (const char* p = s; *p; p++) {
      char c = *p;
      if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { sp = o.length() > 0; continue; }
      if (sp) { o += ' '; sp = false; }
      o += c;
      if (o.length() > 60) break;
    }
    return o;
  }

  // Dá sa názov prečítať na displeji? (aspoň 3 latinské písmená/číslice)
  bool readable(const String& name) {
    String a = toAscii(name);
    int n = 0;
    for (size_t i = 0; i < a.length(); i++) if (isalnum((unsigned char)a[i])) n++;
    return n >= 3;
  }

  bool fetch(bool country, const String& value, std::vector<Catalog::Result>& out, bool& netOk) {
    String q = "/json/stations/search?hidebroken=true&order=votes&reverse=true&limit=50&";
    if (country) {
      int slash = value.indexOf('/');
      if (slash > 0) q += "countrycode=" + enc(value.substring(0, slash)) + "&state=" + enc(value.substring(slash + 1));
      else           q += "countrycode=" + enc(value);
    } else {
      q += "tag=" + enc(value) + "&tagExact=true";
    }
    // Servery katalógu: najprv HTTPS, ak zlyhá (pamäť, TLS), skúsi obyčajné HTTP (v11.13.1).
    // all.api = DNS vyberie fungujúci server.
    static const char* urls[] = {
      "https://de1.api.radio-browser.info", "https://all.api.radio-browser.info",
      "https://fi1.api.radio-browser.info", "http://all.api.radio-browser.info",
      "http://de1.api.radio-browser.info",  "http://de2.api.radio-browser.info" };
    JsonDocument filter;
    filter[0]["name"] = true;
    filter[0]["url_resolved"] = true;
    filter[0]["codec"] = true;
    filter[0]["bitrate"] = true;
    filter[0]["countrycode"] = true;
    filter[0]["hls"] = true;

    netOk = false;
    String errs;
    uint32_t t0 = millis();
    for (const char* base : urls) {
      if (millis() - t0 > 45000) break;          // celé hľadanie najviac ~45 s
      bool tls = !strncmp(base, "https", 5);
      WiFiClientSecure sclient;
      WiFiClient pclient;
      if (tls) sclient.setInsecure();
      HTTPClient http;
      http.useHTTP10(true);
      http.setConnectTimeout(8000);
      http.setTimeout(15000);                    // hľadanie podľa žánru trvá serveru aj pár sekúnd
      http.setUserAgent("ESP32-InternetRadio/1.0");
      http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
      String url = String(base) + q;
      bool ok = tls ? http.begin(sclient, url) : http.begin(pclient, url);
      if (!ok) { errs += "begin "; continue; }
      uint32_t ts = millis();
      int code = http.GET();
      const char* host = base + (tls ? 8 : 7);
      Serial.printf("[katalog] %s%s -> %d (%lu ms, RAM %u, max blok %u)\n", tls ? "https://" : "http://", host, code,
                    (unsigned long)(millis() - ts), (unsigned)ESP.getFreeHeap(),
                    (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
      if (code != 200) {
        errs += String(code < 0 ? "" : "HTTP ") + (code < 0 ? HTTPClient::errorToString(code) : String(code)) + "; ";
        http.end();
        continue;
      }
      JsonDocument doc;
      DeserializationError err = deserializeJson(doc, http.getStream(), DeserializationOption::Filter(filter));
      http.end();
      if (err) {
        Serial.printf("[katalog] JSON chyba: %s\n", err.c_str());
        errs += String("JSON ") + err.c_str() + "; ";
        continue;
      }
      netOk = true;
      errs = "";

      std::vector<Catalog::Result> later;       // nečitateľné názvy (napr. arabské) – len ak je málo iných
      for (JsonObjectConst s : doc.as<JsonArrayConst>()) {
        String codec = s["codec"] | "";
        codec.toUpperCase();
        String url = s["url_resolved"] | "";
        if ((s["hls"] | 0) || !url.length() || !url.startsWith("http")) continue;
        if (codec.indexOf("MP3") < 0 && codec.indexOf("AAC") < 0) continue;
        Catalog::Result r;
        r.name = cleanName(s["name"] | "");
        if (!r.name.length()) continue;
        r.url = url;
        bool dup = false;
        for (auto& o : out)   if (o.url == url || o.name.equalsIgnoreCase(r.name)) { dup = true; break; }
        for (auto& o : later) if (o.url == url || o.name.equalsIgnoreCase(r.name)) { dup = true; break; }
        if (dup) continue;
        int br = s["bitrate"] | 0;
        String cc = s["countrycode"] | "";
        r.info = (country || !cc.length() ? String("") : cc + ", ") + codec + (br > 0 ? " " + String(br) + " kbps" : "");
        if (readable(r.name)) { if ((int)out.size() < Catalog::MAX_RESULTS) out.push_back(r); }
        else if (later.size() < 20) later.push_back(r);
      }
      for (auto& r : later) {
        if ((int)out.size() >= 10) break;
        out.push_back(r);
      }
      lastErr = "";
      return true;
    }
    lastErr = errs.length() ? errs : String("?");
    Serial.printf("[katalog] nedostupny: %s\n", lastErr.c_str());
    return false;
  }

  void taskFn(void*) {
    for (;;) {
      ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
      for (;;) {
        xSemaphoreTake(mtx, portMAX_DELAY);
        uint32_t gen = reqGen;
        bool country = reqCountry;
        String value = reqValue;
        xSemaphoreGive(mtx);

        std::vector<Catalog::Result> out;
        bool netOk = false;
        if (WiFi.status() == WL_CONNECTED) fetch(country, value, out, netOk);
        else lastErr = "WiFi";
        Serial.printf("[katalog] %s: %d stanic\n", value.c_str(), (int)out.size());

        xSemaphoreTake(mtx, portMAX_DELAY);
        bool stale = gen != reqGen;
        if (!stale) {
          res.swap(out);
          st = !netOk ? Catalog::FAILED : res.empty() ? Catalog::EMPTY : Catalog::DONE;
        }
        xSemaphoreGive(mtx);
        if (!stale) break;                  // medzitým prišla iná požiadavka – stiahni ju
      }
    }
  }

  void save() {
    JsonDocument doc;
    Catalog::toJson(doc.to<JsonObject>());
    File f = LittleFS.open(FILE_PATH, "w");
    if (!f) return;
    serializeJson(doc, f);
    f.close();
  }

  void loadDefaults() {
    genres.clear();
    countries.clear();
    for (auto& g : GENRES)    genres.push_back({ g.v, "" });
    for (auto& c : COUNTRIES) countries.push_back({ c.v, "" });
  }

  void readList(JsonArrayConst a, std::vector<Catalog::Item>& out) {
    out.clear();
    for (JsonVariantConst x : a) {
      String v = x["v"] | "";
      v.trim();
      if (!v.length() || v.length() > 40) continue;
      String n = x["n"] | "";
      n.trim();
      if (n.length() > 40) n = n.substring(0, 40);
      bool dup = false;
      for (auto& o : out) if (o.v.equalsIgnoreCase(v)) { dup = true; break; }
      if (dup) continue;
      out.push_back({ v, n });
      if ((int)out.size() >= Catalog::MAX_ITEMS) break;
    }
  }

  WebServer* srv = nullptr;

  void sendList() {
    JsonDocument doc;
    JsonObject o = doc.to<JsonObject>();
    Catalog::toJson(o);
    // názvy podľa jazyka (pre web)
    for (int k = 0; k < 2; k++) {
      JsonArray a = o[k ? "c" : "g"];
      for (int i = 0; i < (int)a.size(); i++) a[i]["l"] = Catalog::label(k == 1, i);
    }
    if (lastErr.length()) o["err"] = lastErr;   // posledná chyba (v11.13.1)
    String out;
    serializeJson(doc, out);
    srv->send(200, "application/json; charset=utf-8", out);
  }
}

namespace Catalog {

void begin() {
  mtx = xSemaphoreCreateMutex();
  loadDefaults();
  File f = LittleFS.open(FILE_PATH, "r");
  if (f) {
    JsonDocument doc;
    if (!deserializeJson(doc, f) && doc.is<JsonObject>()) {
      readList(doc["g"], genres);
      readList(doc["c"], countries);
    }
    f.close();
  }
  Serial.printf("[katalog] %d zanrov, %d krajin\n", (int)genres.size(), (int)countries.size());
  xTaskCreatePinnedToCore(taskFn, "catalog", 12288, nullptr, 1, &task, 0);
}

int count(bool country) { return country ? countries.size() : genres.size(); }

String label(bool country, int i) {
  const auto& list = country ? countries : genres;
  if (i < 0 || i >= (int)list.size()) return "";
  const Item& it = list[i];
  if (it.n.length()) return it.n;
  const Name* n = country ? find(COUNTRIES, it.v) : find(GENRES, it.v);
  if (!n && !country) n = find(GENRES_EXTRA, it.v);
  if (n) return pickLang(n);
  if (country) {                              // "US/Hawaii" -> "Hawaii"
    int s = it.v.indexOf('/');
    return s > 0 ? it.v.substring(s + 1) : it.v;
  }
  String s = it.v;                            // "smooth jazz" -> "Smooth jazz"
  if (s.length()) s.setCharAt(0, toupper((unsigned char)s[0]));
  return s;
}

void request(bool country, int i) {
  const auto& list = country ? countries : genres;
  if (i < 0 || i >= (int)list.size() || !mtx) return;
  xSemaphoreTake(mtx, portMAX_DELAY);
  reqGen++;
  reqCountry = country;
  reqValue = list[i].v;
  st = LOADING;
  xSemaphoreGive(mtx);
  xTaskNotifyGive(task);
}

State state() { return st; }

String lastError() { return lastErr; }

int results() { return st == DONE ? (int)res.size() : 0; }

const Result& result(int i) {
  if (st != DONE || i < 0 || i >= (int)res.size()) return empty;
  return res[i];
}

void reset() {
  loadDefaults();
  LittleFS.remove(FILE_PATH);
}

void toJson(JsonObject o) {
  for (int k = 0; k < 2; k++) {
    JsonArray a = o[k ? "c" : "g"].to<JsonArray>();
    for (auto& it : k ? countries : genres) {
      JsonObject x = a.add<JsonObject>();
      x["v"] = it.v;
      if (it.n.length()) x["n"] = it.n;
    }
  }
}

bool fromJson(JsonObjectConst o) {
  if (!o["g"].is<JsonArrayConst>() || !o["c"].is<JsonArrayConst>()) return false;
  readList(o["g"], genres);
  readList(o["c"], countries);
  save();
  return true;
}

void attachWeb(WebServer& server) {
  srv = &server;
  server.on("/api/catalog", HTTP_GET, sendList);
  server.on("/api/catalog", HTTP_POST, [] {
    JsonDocument doc;
    if (deserializeJson(doc, srv->arg("plain")) || !fromJson(doc.as<JsonObjectConst>())) {
      srv->send(400, "text/plain; charset=utf-8", L("Chybné údaje.", "Chybná data.", "Invalid data."));
      return;
    }
    sendList();
  });
  server.on("/api/catalog/reset", HTTP_POST, [] { reset(); sendList(); });
}

}  // namespace Catalog
