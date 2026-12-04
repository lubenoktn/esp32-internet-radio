#include "audio_player.h"
#include "config.h"

#if AUDIO_ENABLED
// ---------------------------------------------------------------
//  Skutočný prehrávač – zapne sa v config.h (AUDIO_ENABLED 1)
//  a v platformio.ini do lib_deps pridaj:
//     https://github.com/schreibfaul1/ESP32-audioI2S.git
//  Názov skladby posiela knižnica cez audio_showstreamtitle().
// ---------------------------------------------------------------
#include <Audio.h>

static Audio audio;
static char  title[160] = "";

void audio_showstreamtitle(const char* info) {
  strlcpy(title, info, sizeof(title));
}

namespace AudioPlayer {
void begin() {
  audio.setPinout(PIN_I2S_BCLK, PIN_I2S_LRC, PIN_I2S_DOUT);
  audio.setVolume(VOLUME_DEFAULT);
}
void loop()                 { audio.loop(); }
bool play(const char* url)  { title[0] = 0; return audio.connecttohost(url); }
void stop()                 { audio.stopSong(); title[0] = 0; }
bool isPlaying()            { return audio.isRunning(); }
void setVolume(uint8_t v)   { audio.setVolume(v); }
const char* streamTitle()   { return title; }
}

#else
// ---------------------------------------------------------------
//  Atrapa – zvuk zatiaľ nehrá, ale názov skladby zisťuje naozaj:
//  úloha na pozadí sa každých META_POLL_S sekúnd krátko pripojí
//  na stream s hlavičkou "Icy-MetaData: 1", preskočí zvukové dáta
//  a prečíta "StreamTitle='...'".
// ---------------------------------------------------------------
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <memory>

static SemaphoreHandle_t mtx;
static bool     playing = false;
static String   curUrl;
static uint32_t urlGen = 0;          // zvýši sa pri každej zmene stanice
static String   title;
static char     titleOut[160];

static bool readLine(WiFiClient& c, String& line, uint32_t deadline) {
  line = "";
  while ((int32_t)(deadline - millis()) > 0) {
    if (c.available()) {
      char ch = c.read();
      if (ch == '\n') { line.trim(); return true; }
      if (line.length() < 600) line += ch;
    } else {
      if (!c.connected()) return false;
      delay(5);
    }
  }
  return false;
}

// Prečíta (buf != nullptr) alebo preskočí n bajtov
static bool readN(WiFiClient& c, uint8_t* buf, size_t n, uint32_t deadline) {
  uint8_t tmp[256];
  while (n > 0) {
    if ((int32_t)(deadline - millis()) <= 0) return false;
    int a = c.available();
    if (a <= 0) {
      if (!c.connected()) return false;
      delay(5);
      continue;
    }
    size_t want = min((size_t)a, n);
    if (!buf) want = min(want, sizeof(tmp));
    int r = c.read(buf ? buf : tmp, want);
    if (r <= 0) continue;
    if (buf) buf += r;
    n -= r;
  }
  return true;
}

// Vráti true, ak sa podarilo pripojiť. out = názov skladby ("" ak ho
// stanica neposiela).
static bool fetchTitle(String url, String& out) {
  out = "";
  for (int redirect = 0; redirect < 4; redirect++) {
    bool https = url.startsWith("https://");
    if (!https && !url.startsWith("http://")) return false;
    String rest = url.substring(https ? 8 : 7);
    int slash = rest.indexOf('/');
    String hostPort = slash < 0 ? rest : rest.substring(0, slash);
    String path = slash < 0 ? "/" : rest.substring(slash);
    String host = hostPort;
    uint16_t port = https ? 443 : 80;
    int colon = hostPort.lastIndexOf(':');
    if (colon > 0) {
      host = hostPort.substring(0, colon);
      port = hostPort.substring(colon + 1).toInt();
    }

    std::unique_ptr<WiFiClient> client;
    if (https) {
      auto* s = new WiFiClientSecure();
      s->setInsecure();                 // certifikát neoverujeme
      client.reset(s);
    } else {
      client.reset(new WiFiClient());
    }
    WiFiClient& c = *client;
    if (!c.connect(host.c_str(), port, 5000)) {
      Serial.printf("[meta] neviem sa pripojit: %s\n", host.c_str());
      return false;
    }
    c.print(String("GET ") + path + " HTTP/1.0\r\n"
            "Host: " + host + "\r\n"
            "User-Agent: ESP32-InternetRadio/1.0\r\n"
            "Icy-MetaData: 1\r\n"
            "Accept: */*\r\n"
            "Connection: close\r\n\r\n");

    uint32_t deadline = millis() + 10000;
    String line;
    if (!readLine(c, line, deadline)) { c.stop(); return false; }
    int sp = line.indexOf(' ');
    int code = sp > 0 ? line.substring(sp + 1).toInt() : 0;

    int metaInt = 0;
    String location;
    while (readLine(c, line, deadline) && line.length()) {
      String low = line;
      low.toLowerCase();
      if (low.startsWith("icy-metaint:")) metaInt = line.substring(12).toInt();
      else if (low.startsWith("location:")) { location = line.substring(9); location.trim(); }
    }

    if (code >= 300 && code < 400 && location.length()) {
      c.stop();
      if (location.startsWith("/")) location = String(https ? "https://" : "http://") + hostPort + location;
      url = location;
      continue;
    }
    if (code != 200) { c.stop(); return false; }
    if (metaInt <= 0 || metaInt > 65536) { c.stop(); return true; }  // bez metadát

    // Prvý blok metadát niekedy príde prázdny – skúsime až 3 bloky
    for (int block = 0; block < 3; block++) {
      if (!readN(c, nullptr, metaInt, deadline)) break;
      uint8_t lenByte;
      if (!readN(c, &lenByte, 1, deadline)) break;
      size_t len = lenByte * 16;
      if (len == 0) continue;
      std::unique_ptr<uint8_t[]> meta(new uint8_t[len + 1]);
      if (!readN(c, meta.get(), len, deadline)) break;
      meta[len] = 0;
      String m((char*)meta.get());
      int a = m.indexOf("StreamTitle='");
      if (a >= 0) {
        a += 13;
        int b = m.indexOf("';", a);
        if (b < 0) b = m.lastIndexOf('\'');
        if (b > a) out = m.substring(a, b);
        out.trim();
      }
      break;
    }
    c.stop();
    return true;
  }
  return false;
}

static void metaTask(void*) {
  uint32_t doneGen = 0, nextAt = 0;
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(250));
    String url;
    uint32_t gen;
    xSemaphoreTake(mtx, portMAX_DELAY);
    bool due = playing && (urlGen != doneGen || (int32_t)(millis() - nextAt) >= 0);
    url = curUrl;
    gen = urlGen;
    xSemaphoreGive(mtx);
    if (!due || !WiFi.isConnected()) continue;

    String t;
    bool ok = fetchTitle(url, t);
    Serial.printf("[meta] %s -> '%s'\n", ok ? "ok" : "chyba", t.c_str());
    xSemaphoreTake(mtx, portMAX_DELAY);
    if (gen == urlGen && playing) title = t;
    xSemaphoreGive(mtx);
    doneGen = gen;
    nextAt = millis() + (ok ? META_POLL_S * 1000UL : 60000UL);
  }
}

namespace AudioPlayer {
void begin() {
  Serial.println("[audio] atrapa (AUDIO_ENABLED=0), nazov skladby sa zistuje");
  mtx = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(metaTask, "meta", 10240, nullptr, 1, nullptr, 0);
}
void loop() {}
bool play(const char* url) {
  Serial.printf("[audio] play: %s\n", url);
  xSemaphoreTake(mtx, portMAX_DELAY);
  curUrl = url;
  urlGen++;
  title = "";
  playing = true;
  xSemaphoreGive(mtx);
  return true;
}
void stop() {
  Serial.println("[audio] stop");
  xSemaphoreTake(mtx, portMAX_DELAY);
  playing = false;
  title = "";
  urlGen++;
  xSemaphoreGive(mtx);
}
bool isPlaying()          { return playing; }
void setVolume(uint8_t v) { Serial.printf("[audio] volume: %u\n", v); }
const char* streamTitle() {
  xSemaphoreTake(mtx, portMAX_DELAY);
  strlcpy(titleOut, title.c_str(), sizeof(titleOut));
  xSemaphoreGive(mtx);
  return titleOut;
}
}
#endif
