#include "audio_player.h"
#include "config.h"
#include "i18n.h"

#if AUDIO_ENABLED
// ---------------------------------------------------------------
//  Skutočný prehrávač (od verzie 9) – knižnica ESP32-audioI2S.
//  MP3, AAC/AAC+, HLS (.m3u8), FLAC, Opus, Vorbis; playlisty .m3u/.pls.
//  Výstup: I2S -> MAX98357A (BCLK, LRC, DIN). Keď modul nie je
//  pripojený, I2S posiela dáta "do prázdna" a rádio funguje ďalej.
//
//  Všetky volania knižnice robí jedna vlastná úloha (audioCtl),
//  aby hlavná slučka (displej, enkodér, web) nikdy nečakala na sieť
//  a zvuk nesekal, keď sa kreslí. Ostatné časti programu jej len
//  posielajú príkazy (hraj / stop / hlasitosť).
// ---------------------------------------------------------------
#include <Audio.h>
#include <WiFi.h>
#include <LittleFS.h>

static Audio             audio;
static SemaphoreHandle_t mtx;

// príkazy z hlavnej slučky (chránené mtx)
static String   cmdUrl;
static uint32_t cmdGen = 0;          // zvýši sa pri play() aj stop()
static bool     wantPlay = false;
static int      wantVol = VOLUME_DEFAULT;
static String   cmdSpeak;            // hláška (od verzie 10)
static uint32_t speakGen = 0;
static int      speakVol = VOLUME_DEFAULT;
static volatile bool speakingNow = false;
static String   cmdGong;             // oznam (v11.7): gong pred hláškou, "" = bez gongu
static volatile int8_t speechOk = -1;

// stav pre displej/web (chránené mtx)
static char     title[160] = "";
static char     titleOut[160];
static uint8_t  state = 0;           // 0 stojí, 1 pripája sa, 2 hrá, 3 chyba (skúša znova)

static void setTitle(const char* t) {
  xSemaphoreTake(mtx, portMAX_DELAY);
  strlcpy(title, t ? t : "", sizeof(title));
  xSemaphoreGive(mtx);
}

// Krivka hlasitosti (v11.8). Knižnica má predvolenú krivku, pri ktorej
// je dolná polovica gombíka takmer ticho (-60 až -31 dB) a od stredu
// hlasitosť rastie skokom. Tu má každý krok vlastnú hodnotu v dB
// (tabuľka VOLUME_DB_TABLE v config.h); medzi krokmi sa plynulo prechádza,
// lebo knižnica mení hlasitosť postupne (bez lupnutia).
static const float volDb[VOLUME_MAX + 1] = VOLUME_DB_TABLE;
static float volumeCurve(float t) {          // t = krok / VOLUME_MAX (0..1)
  float x = t * VOLUME_MAX;
  if (x <= 0.0f) return -60.0f;
  if (x >= VOLUME_MAX) return volDb[VOLUME_MAX];
  int i = (int)x;
  float f = x - i;
  float a = i == 0 ? volDb[1] - 6.0f : volDb[i];   // pod krokom 1 doznieva do ticha
  return a + (volDb[i + 1] - a) * f;
}

static void onAudioInfo(Audio::msg_t m) {
  switch (m.e) {
    case Audio::evt_streamtitle:
      Serial.printf("[audio] skladba: %s\n", m.msg);
      setTitle(m.msg);
      break;
    case Audio::evt_name:     Serial.printf("[audio] stanica: %s\n", m.msg); break;
    case Audio::evt_bitrate:  Serial.printf("[audio] bitrate: %s\n", m.msg); break;
    case Audio::evt_eof:      Serial.printf("[audio] koniec: %s\n", m.msg); break;
    case Audio::evt_info:
    case Audio::evt_log:
#if AUDIO_DEBUG
      Serial.printf("[audio] %s\n", m.msg);
#endif
      break;
    default: break;
  }
}

static void audioCtl(void*) {
  uint32_t doneGen = 0;
  String   url;
  bool     playingWanted = false;
  int      vol = -1;
  uint32_t lastTry = 0, runSince = 0, retryMs = 0;
  uint8_t  tries = 0;
  uint32_t doneSpeak = 0, speakStart = 0;
  bool     speakingTts = false;
  bool     gongNow = false;              // práve znie gong, po ňom hláška
  String   speech, gong;

  for (;;) {
    // 1) prevezmi príkazy
    xSemaphoreTake(mtx, portMAX_DELAY);
    uint32_t gen = cmdGen;
    bool     want = wantPlay;
    int      v = wantVol;
    if (gen != doneGen) url = cmdUrl;
    uint32_t sg = speakGen;
    int      sv = speakVol;
    if (sg != doneSpeak) { speech = cmdSpeak; gong = cmdGong; cmdGong = ""; }
    xSemaphoreGive(mtx);

    if (v != vol) { vol = v; audio.setVolume(vol); }

    if (gen != doneGen) {                    // nová stanica alebo stop
      doneGen = gen;
      playingWanted = want;
      audio.stopSong();
      setTitle("");
      tries = 0;
      retryMs = 0;
      lastTry = millis() - 100000;           // pripoj hneď
      speakingTts = false;                   // nová stanica preruší hlášku
      gongNow = false;
      speakingNow = false;
    }

    // 1b) hlasová hláška: stanica sa preruší, po hláške sa znova pripojí.
    //     Oznam (v11.7) má pred hláškou gong zo súboru v LittleFS.
    if (sg != doneSpeak) {
      doneSpeak = sg;
      audio.stopSong();
      audio.setVolume(sv);
      vol = -1;                              // po hláške vráť hlasitosť rádia
      speechOk = -1;
      speakingTts = false;
      gongNow = gong.length() && audio.connecttoFS(LittleFS, gong.c_str());
      if (gong.length() && !gongNow) Serial.printf("[audio] gong %s sa nepodarilo pustit\n", gong.c_str());
      speakingNow = true;
      speakStart = millis();
      if (!gongNow) speakStart -= 100000;    // bez gongu rovno hláška
    }
    if (gongNow) {
      bool done = (!audio.isRunning() && millis() - speakStart > 300) ||
                  millis() - speakStart > 8000;
      if (!done) { audio.loop(); vTaskDelay(1); continue; }
      gongNow = false;
      audio.stopSong();
      speakStart -= 100000;                  // teraz hláška
    }
    if (speakingNow && !speakingTts && (int32_t)(millis() - speakStart) > 50000) {
      // hláška (po gongu alebo hneď); prázdny text = len gong
      if (speech.length() && WiFi.isConnected()) {
        Serial.printf("[audio] hlaska: %s\n", speech.c_str());
        speakingTts = audio.connecttospeech(speech.c_str(), I18n::code());
        if (!speakingTts) Serial.println("[audio] hlasku sa nepodarilo stiahnut");
      }
      speechOk = speakingTts ? 1 : (speech.length() ? 0 : 1);
      speakStart = millis();
      if (!speakingTts) {                    // nič nehovorí – stanica hneď naspäť
        speakingNow = false;
        tries = 0;
        retryMs = 0;
        lastTry = millis() - 100000;
        continue;
      }
    }
    if (speakingTts) {
      bool done = (!audio.isRunning() && millis() - speakStart > 800) ||
                  millis() - speakStart > 30000;
      if (!done) { audio.loop(); vTaskDelay(1); continue; }
      speakingTts = false;
      speakingNow = false;
      audio.stopSong();
      tries = 0;
      retryMs = 0;
      lastTry = millis() - 100000;           // stanica hneď naspäť
      Serial.println("[audio] hlaska skoncila");
      continue;
    }

    // 2) pripojenie a obnova po výpadku
    if (playingWanted) {
      if (audio.isRunning()) {
        if (!runSince) runSince = millis();
        if (millis() - runSince > 30000) { tries = 0; retryMs = 0; }   // hrá stabilne
        if (state != 2) { xSemaphoreTake(mtx, portMAX_DELAY); state = 2; xSemaphoreGive(mtx); }
      } else {
        runSince = 0;
        if (WiFi.isConnected() && millis() - lastTry >= retryMs) {
          xSemaphoreTake(mtx, portMAX_DELAY);
          state = tries < 2 ? 1 : 3;
          title[0] = 0;
          xSemaphoreGive(mtx);
          Serial.printf("[audio] pripajam (%u): %s\n", tries + 1, url.c_str());
          audio.connecttohost(url.c_str());
          lastTry = millis();
          tries = tries < 250 ? tries + 1 : tries;
          // 1. pokus hneď, potom 3 s, 6 s, 12 s ... najviac 60 s
          retryMs = tries <= 1 ? 3000 : min<uint32_t>(3000u << (tries - 1), 60000);
        } else if (state == 2) {
          xSemaphoreTake(mtx, portMAX_DELAY); state = 1; xSemaphoreGive(mtx);
        }
      }
    } else if (state != 0) {
      xSemaphoreTake(mtx, portMAX_DELAY); state = 0; xSemaphoreGive(mtx);
    }

    // 3) sieť -> buffer (dekóduje a do I2S posiela vlastná úloha knižnice)
    audio.loop();
    vTaskDelay(1);
  }
}

namespace AudioPlayer {
void begin() {
  mtx = xSemaphoreCreateMutex();
  Audio::audio_info_callback = onAudioInfo;
  audio.setPinout(PIN_I2S_BCLK, PIN_I2S_LRC, PIN_I2S_DOUT);
  audio.setConnectionTimeout(AUDIO_TIMEOUT_MS, AUDIO_TIMEOUT_MS * 2);
  audio.forceMono(true);                     // MAX98357A je jeden reproduktor (L+R)/2
  audio.setVolumeCurve(volumeCurve);         // rovnomerná hlasitosť (v11.8)
  audio.setVolume(wantVol);
  // jadro 1 (WiFi beží na jadre 0), priorita nad hlavnou slučkou
  xTaskCreatePinnedToCore(audioCtl, "audioCtl", 8192, nullptr, 2, nullptr, 1);
  Serial.printf("[audio] I2S BCLK=%d LRC=%d DIN=%d, kniznica %s\n",
                PIN_I2S_BCLK, PIN_I2S_LRC, PIN_I2S_DOUT, audio.getVersion());
}
void loop() {}                               // všetko robí úloha audioCtl
bool play(const char* url) {
  Serial.printf("[audio] play: %s\n", url);
  xSemaphoreTake(mtx, portMAX_DELAY);
  cmdUrl = url;
  wantPlay = true;
  cmdGen++;
  title[0] = 0;
  state = 1;
  xSemaphoreGive(mtx);
  return true;
}
void stop() {
  Serial.println("[audio] stop");
  xSemaphoreTake(mtx, portMAX_DELAY);
  wantPlay = false;
  cmdGen++;
  title[0] = 0;
  state = 0;
  xSemaphoreGive(mtx);
}
bool isPlaying() { return wantPlay; }
bool streaming() { return wantPlay && state == 2; }   // naozaj hrá (v11.12)
void setVolume(uint8_t v) {
  xSemaphoreTake(mtx, portMAX_DELAY);
  wantVol = min<int>(v, VOLUME_MAX);
  xSemaphoreGive(mtx);
}
void speak(const char* text, uint8_t vol) {
  xSemaphoreTake(mtx, portMAX_DELAY);
  cmdSpeak = text;
  if (cmdSpeak.length() > 190) cmdSpeak = cmdSpeak.substring(0, 190);   // limit Google TTS
  speakVol = min<int>(vol, VOLUME_MAX);
  cmdGong = "";
  speakGen++;
  xSemaphoreGive(mtx);
}
bool speaking() { return speakingNow; }
void announce(const char* text, uint8_t vol, const char* gongPath) {
  xSemaphoreTake(mtx, portMAX_DELAY);
  cmdSpeak = text ? text : "";
  if (cmdSpeak.length() > 190) cmdSpeak = cmdSpeak.substring(0, 190);
  cmdGong = gongPath ? gongPath : "";
  speakVol = min<int>(vol, VOLUME_MAX);
  speakGen++;
  xSemaphoreGive(mtx);
}
int8_t lastSpeechOk() { return speechOk; }
const char* streamTitle() {
  xSemaphoreTake(mtx, portMAX_DELAY);
  if (title[0])         strlcpy(titleOut, title, sizeof(titleOut));
  else if (state == 1)  strlcpy(titleOut, L("Pripájam sa...", "Připojuji se...", "Connecting..."), sizeof(titleOut));
  else if (state == 3)  strlcpy(titleOut, L("Stanica neodpovedá, skúšam znova...", "Stanice neodpovídá, zkouším znovu...", "Station not responding, retrying..."), sizeof(titleOut));
  else                  titleOut[0] = 0;
  xSemaphoreGive(mtx);
  return titleOut;
}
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
bool streaming()          { return playing; }
void setVolume(uint8_t v) { Serial.printf("[audio] volume: %u\n", v); }
void speak(const char* t, uint8_t) { Serial.printf("[audio] hlaska (atrapa): %s\n", t); }
bool speaking()           { return false; }
void announce(const char* t, uint8_t, const char*) { Serial.printf("[audio] oznam (atrapa): %s\n", t); }
int8_t lastSpeechOk()     { return 0; }
const char* streamTitle() {
  xSemaphoreTake(mtx, portMAX_DELAY);
  strlcpy(titleOut, title.c_str(), sizeof(titleOut));
  xSemaphoreGive(mtx);
  return titleOut;
}
}
#endif
