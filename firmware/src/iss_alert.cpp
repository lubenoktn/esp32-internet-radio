#include "iss_alert.h"
#include "iss.h"
#include "config.h"
#include <Preferences.h>

namespace {
  Preferences       prefs;
  IssAlert::Settings st;
  SemaphoreHandle_t mtx;
  time_t            doneAos = 0;      // na tento prelet už sme upozornili
  volatile bool     testReq = false;
  Iss::Data         buf;              // ~1 kB – nie na zásobníku
  uint32_t          bufGen = 0xFFFFFFFF;

  const char* DEF =
    "Pozor, {za} preletí vesmírna stanica ISS. Objaví sa o {cas} na {smer}, "
    "vystúpi do výšky {vyska} stupňov a zapadne na {koniec}.";

  bool fits(const IssCalc::Pass& p, const IssAlert::Settings& s) {
    return p.maxEl >= s.minEl && (p.visible || !s.onlyVisible);
  }

  // "1 minútu", "2 minúty", "5 minút"
  String plural(long n, const char* one, const char* few, const char* many) {
    return String(n) + " " + (n == 1 ? one : (n >= 2 && n <= 4) ? few : many);
  }

  void replaceAll(String& s, const char* key, const String& val) { s.replace(key, val); }
}

namespace IssAlert {

void begin() {
  mtx = xSemaphoreCreateMutex();
  prefs.begin("issal", false);
  st.on          = prefs.getBool("on", true);
  st.lead        = constrain(prefs.getUChar("lead", 5), 1, 60);
  st.minEl       = constrain(prefs.getUChar("minEl", 20), 10, 80);
  st.onlyVisible = prefs.getBool("vis", true);
  st.voice       = prefs.getBool("voice", true);
  st.voiceNight  = prefs.getBool("vNight", false);
  st.voiceVol    = min<int>(prefs.getUChar("vVol", 0), VOLUME_MAX);
  st.text        = prefs.getString("text", "");
}

Settings get() {
  xSemaphoreTake(mtx, portMAX_DELAY);
  Settings s = st;
  xSemaphoreGive(mtx);
  return s;
}

void set(const Settings& in) {
  Settings s = in;
  s.lead = constrain(s.lead, 1, 60);
  s.minEl = constrain(s.minEl, 10, 80);
  s.voiceVol = min<int>(s.voiceVol, VOLUME_MAX);
  s.text.trim();
  if (s.text == DEF) s.text = "";
  if (s.text.length() > 180) s.text = s.text.substring(0, 180);
  xSemaphoreTake(mtx, portMAX_DELAY);
  bool leadChanged = s.lead != st.lead;
  st = s;
  if (leadChanged) doneAos = 0;
  xSemaphoreGive(mtx);
  prefs.putBool("on", s.on);
  prefs.putUChar("lead", s.lead);
  prefs.putUChar("minEl", s.minEl);
  prefs.putBool("vis", s.onlyVisible);
  prefs.putBool("voice", s.voice);
  prefs.putBool("vNight", s.voiceNight);
  prefs.putUChar("vVol", s.voiceVol);
  prefs.putString("text", s.text);
  Serial.printf("[iss-hlaska] %s, %u min vopred, od %u st., %s, hlas %s%s\n",
                s.on ? "zap" : "vyp", s.lead, s.minEl, s.onlyVisible ? "len viditelne" : "vsetky",
                s.voice ? "zap" : "vyp", s.voiceNight ? " aj v noci" : "");
}

const char* defaultText() { return DEF; }

bool test() {
  Iss::get(buf);
  bufGen = buf.gen;
  if (!buf.count) return false;
  testReq = true;
  return true;
}

bool poll(time_t now, IssCalc::Pass& out, bool& isTest) {
  isTest = false;
  if (Iss::gen() != bufGen) { Iss::get(buf); bufGen = buf.gen; }
  Settings s = get();

  if (testReq) {
    testReq = false;
    int pick = -1;
    for (int i = 0; i < buf.count; i++) {
      if (buf.pass[i].los < now) continue;
      if (pick < 0) pick = i;                              // hocijaký najbližší
      if (fits(buf.pass[i], s)) { pick = i; break; }       // radšej vhodný
    }
    if (pick < 0) return false;
    out = buf.pass[pick];
    isTest = true;
    return true;
  }

  if (!s.on || now < 1700000000) return false;
  for (int i = 0; i < buf.count; i++) {
    const IssCalc::Pass& p = buf.pass[i];
    if (p.los < now || !fits(p, s)) continue;
    // prvý vhodný prelet: je už čas? (aj keď rádio zapneš počas preletu)
    if (now >= p.aos - (time_t)s.lead * 60 && now < p.los - 30 && p.aos != doneAos) {
      doneAos = p.aos;
      out = p;
      return true;
    }
    break;
  }
  return false;
}

String inWords(long sec) {
  if (sec <= 30) return "práve teraz";
  long m = (sec + 30) / 60;
  if (m < 60) return "o " + plural(m, "minútu", "minúty", "minút");
  long h = m / 60;
  m %= 60;
  String r = "o " + plural(h, "hodinu", "hodiny", "hodín");
  if (m) r += " " + plural(m, "minútu", "minúty", "minút");
  return r;
}

const char* dirWhere(double az) {
  static const char* n[] = { "severe", "severovýchode", "východe", "juhovýchode",
                             "juhu", "juhozápade", "západe", "severozápade" };
  int i = (int)floor(fmod(az + 22.5 + 720, 360) / 45);
  return n[i & 7];
}

String speech(const IssCalc::Pass& p, time_t now, const Settings& s) {
  String t = s.text.length() ? s.text : String(DEF);
  struct tm lt;
  localtime_r(&p.aos, &lt);
  char hm[8];
  snprintf(hm, sizeof(hm), "%d:%02d", lt.tm_hour, lt.tm_min);
  long dur = (long)(p.los - p.aos + 30) / 60;
  replaceAll(t, "{za}", inWords((long)(p.aos - now)));
  replaceAll(t, "{cas}", hm);
  replaceAll(t, "{smer}", dirWhere(p.azAos));
  replaceAll(t, "{koniec}", dirWhere(p.azLos));
  replaceAll(t, "{vyska}", String((int)lroundf(p.maxEl)));
  replaceAll(t, "{trvanie}", plural(dur < 1 ? 1 : dur, "minútu", "minúty", "minút"));
  return t;
}

}
