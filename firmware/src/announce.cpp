#include "announce.h"
#include "config.h"
#include "i18n.h"
#include <Preferences.h>
#include <LittleFS.h>
#include <math.h>

namespace {
  Preferences prefs;
  Announce::Settings st;
  String  pending, last;
  bool    hasPending = false;
  time_t  lastWhen = 0;
  bool    gongOk = false;

  // Predvolené rýchle hlášky { SK, CZ, EN }
  const char* const DEF_SK[] = { "Obed je na stole!", "Večera je hotová, poďte jesť.",
                                 "Poď sem, prosím.", "Zavolaj mi, prosím.",
                                 "Obuť sa, ideme von.", "Je čas ísť spať." };
  const char* const DEF_CS[] = { "Oběd je na stole!", "Večeře je hotová, pojďte jíst.",
                                 "Pojď sem, prosím.", "Zavolej mi, prosím.",
                                 "Obout se, jdeme ven.", "Je čas jít spát." };
  const char* const DEF_EN[] = { "Lunch is on the table!", "Dinner is ready, come and eat.",
                                 "Please come here.", "Please call me.",
                                 "Shoes on, we are going out.", "Time to go to bed." };
  const int DEF_N = 6;

  void loadDefaults(Announce::Settings& s) {
    uint8_t l = I18n::lang();
    const char* const* d = l == I18n::CS ? DEF_CS : l == I18n::EN ? DEF_EN : DEF_SK;
    s.quickN = DEF_N;
    for (int i = 0; i < Announce::QUICK_MAX; i++) s.quick[i] = i < DEF_N ? d[i] : "";
    s.quickCustom = false;
  }

  // ---- Gong: trojtónová zvonkohra (G4 C5 E5), 16 kHz mono WAV v LittleFS ----
  // Vyrobí sa raz pri prvom štarte (~77 kB). Nová podoba = nový názov súboru.
  const char* GONG = "/gong1.wav";
  const uint32_t RATE = 16000;
  const uint32_t SAMPLES = RATE * 24 / 10;            // 2,4 s

  void put32(uint8_t* p, uint32_t v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }
  void put16(uint8_t* p, uint16_t v) { p[0] = v; p[1] = v >> 8; }

  bool makeGong() {
    uint32_t dataLen = SAMPLES * 2;
    if (LittleFS.exists(GONG)) {
      File f = LittleFS.open(GONG, "r");
      bool ok = f && f.size() == 44 + dataLen;
      if (f) f.close();
      if (ok) return true;
      LittleFS.remove(GONG);
    }
    File f = LittleFS.open(GONG, "w");
    if (!f) return false;
    uint8_t h[44];
    memcpy(h, "RIFF", 4); put32(h + 4, 36 + dataLen); memcpy(h + 8, "WAVEfmt ", 8);
    put32(h + 16, 16); put16(h + 20, 1); put16(h + 22, 1); put32(h + 24, RATE);
    put32(h + 28, RATE * 2); put16(h + 32, 2); put16(h + 34, 16);
    memcpy(h + 36, "data", 4); put32(h + 40, dataLen);
    f.write(h, sizeof(h));

    static const float freq[3]  = { 392.00f, 523.25f, 659.25f };
    static const float start[3] = { 0.00f, 0.42f, 0.84f };
    // čiastkové tóny zvonu: násobok frekvencie, sila, rýchlosť doznievania (1/s)
    static const float pm[4] = { 1.0f, 2.0f, 3.0f, 4.07f };
    static const float pa[4] = { 1.0f, 0.30f, 0.10f, 0.06f };
    static const float pd[4] = { 1.6f, 3.2f, 5.0f, 7.0f };
    int16_t buf[256];
    uint32_t n = 0;
    while (n < SAMPLES) {
      int k = 0;
      for (; k < 256 && n < SAMPLES; k++, n++) {
        float t = (float)n / RATE, v = 0;
        for (int i = 0; i < 3; i++) {
          float tt = t - start[i];
          if (tt < 0) continue;
          float att = tt < 0.006f ? tt / 0.006f : 1.0f;   // bez lupnutia
          for (int j = 0; j < 4; j++)
            v += att * pa[j] * expf(-pd[j] * tt) * sinf(2 * (float)M_PI * freq[i] * pm[j] * tt);
        }
        float fade = t > 2.2f ? (2.4f - t) / 0.2f : 1.0f;  // koniec do ticha
        int s = (int)lroundf(v * fade * 0.42f * 32767);
        buf[k] = s > 32767 ? 32767 : s < -32768 ? -32768 : s;
      }
      if (f.write((uint8_t*)buf, k * 2) != (size_t)k * 2) { f.close(); LittleFS.remove(GONG); return false; }
      if ((n & 4095) < 256) yield();
    }
    f.close();
    Serial.printf("[oznam] gong vytvoreny (%u B)\n", (unsigned)(44 + dataLen));
    return true;
  }

  void save() {
    prefs.putUChar("vol", st.vol);
    prefs.putBool("gong", st.gong);
    prefs.putBool("voice", st.voice);
    if (st.quickCustom) {
      String all;
      for (int i = 0; i < st.quickN; i++) { if (i) all += '\n'; all += st.quick[i]; }
      prefs.putString("quick", all);
    } else {
      prefs.remove("quick");
    }
  }
}

namespace Announce {

void begin() {
  prefs.begin("oznam", false);
  st.vol   = min<int>(prefs.getUChar("vol", 0), VOLUME_MAX);
  st.gong  = prefs.getBool("gong", true);
  st.voice = prefs.getBool("voice", true);
  if (prefs.isKey("quick")) {
    String all = prefs.getString("quick", "");
    st.quickN = 0;
    st.quickCustom = true;
    int from = 0;
    while (from <= (int)all.length() && st.quickN < QUICK_MAX && all.length()) {
      int nl = all.indexOf('\n', from);
      if (nl < 0) nl = all.length();
      String q = all.substring(from, nl);
      q.trim();
      if (q.length()) st.quick[st.quickN++] = q;
      from = nl + 1;
    }
  } else {
    loadDefaults(st);
  }
  uint32_t t0 = millis();
  gongOk = makeGong();
  Serial.printf("[oznam] gong %s (%lu ms)\n", gongOk ? "OK" : "CHYBA", (unsigned long)(millis() - t0));
}

Settings get() {
  Settings s = st;
  if (!s.quickCustom) loadDefaults(s);       // jazyk sa mohol zmeniť
  return s;
}

void set(const Settings& s) {
  st.vol = min<int>(s.vol, VOLUME_MAX);
  st.gong = s.gong;
  st.voice = s.voice;
  if (s.quickCustom) {
    st.quickN = 0;
    for (int i = 0; i < s.quickN && i < QUICK_MAX; i++) {
      String q = s.quick[i];
      q.trim();
      if (q.length() > TEXT_MAX) q = q.substring(0, TEXT_MAX);
      if (q.length()) st.quick[st.quickN++] = q;
    }
    st.quickCustom = true;
  }
  save();
}

void resetQuick() {
  loadDefaults(st);
  save();
}

void request(const String& text) {
  String t = text;
  t.replace("\r", " ");
  t.replace("\n", " ");
  t.trim();
  if (t.length() > TEXT_MAX) t = t.substring(0, TEXT_MAX);
  pending = t;
  hasPending = true;
  last = t;
  lastWhen = time(nullptr);
  Serial.printf("[oznam] %s\n", t.c_str());
}

bool repeat() {
  if (!last.length()) return false;
  pending = last;
  hasPending = true;
  return true;
}

bool take(String& text) {
  if (!hasPending) return false;
  hasPending = false;
  text = pending;
  return true;
}

const String& lastText() { return last; }
time_t lastAt() { return lastWhen; }
const char* gongPath() { return gongOk ? GONG : nullptr; }
}
