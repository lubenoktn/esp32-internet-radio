#include "iss_alert.h"
#include "iss.h"
#include "config.h"
#include <Preferences.h>
#include "i18n.h"

namespace {
  Preferences       prefs;
  IssAlert::Settings st;
  SemaphoreHandle_t mtx;
  time_t            doneAos = 0;      // na tento prelet už sme upozornili
  volatile bool     testReq = false;
  Iss::Data         buf;              // ~1 kB – nie na zásobníku
  uint32_t          bufGen = 0xFFFFFFFF;

  // Predvolené texty hlášky { SK, CZ, EN } – vyberá sa podľa jazyka rozhrania
  const char* const DEF[3] = {
    "Pozor, {za} preletí vesmírna stanica ISS. Objaví sa o {cas} na {smer}, "
    "vystúpi do výšky {vyska} stupňov a zapadne na {koniec}.",
    "Pozor, {za} přeletí vesmírná stanice ISS. Objeví se v {cas} na {smer}, "
    "vystoupá do výšky {vyska} stupňů a zapadne na {koniec}.",
    "Attention, the International Space Station will fly over {za}. It will appear at {cas} "
    "in the {smer}, rise to {vyska} degrees and set in the {koniec}.",
  };
  const char* def() { return L(DEF[0], DEF[1], DEF[2]); }

  bool fits(const IssCalc::Pass& p, const IssAlert::Settings& s) {
    return p.maxEl >= s.minEl && (p.visible || !s.onlyVisible);
  }

  // "1 minútu", "2 minúty", "5 minút" (podľa jazyka)
  String plural(long n, const char* one, const char* few, const char* many) {
    return String(n) + " " + I18n::pick(n, one, few, many);
  }
  String minutes(long n) {
    return plural(n, L("minútu", "minutu", "minute"), L("minúty", "minuty", "minutes"),
                  L("minút", "minut", "minutes"));
  }
  String hours(long n) {
    return plural(n, L("hodinu", "hodinu", "hour"), L("hodiny", "hodiny", "hours"),
                  L("hodín", "hodin", "hours"));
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
  if (s.text == DEF[0] || s.text == DEF[1] || s.text == DEF[2]) s.text = "";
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

const char* defaultText() { return def(); }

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
  if (sec <= 30) return L("práve teraz", "právě teď", "right now");
  const String pre = L("o ", "za ", "in ");
  long m = (sec + 30) / 60;
  if (m < 60) return pre + minutes(m);
  long h = m / 60;
  m %= 60;
  String r = pre + hours(h);
  if (m) r += String(L(" ", " ", " and ")) + minutes(m);
  return r;
}

const char* dirWhere(double az) {
  static const char* const n[3][8] = {
    { "severe", "severovýchode", "východe", "juhovýchode",
      "juhu", "juhozápade", "západe", "severozápade" },
    { "severu", "severovýchodě", "východě", "jihovýchodě",
      "jihu", "jihozápadě", "západě", "severozápadě" },
    { "north", "northeast", "east", "southeast",
      "south", "southwest", "west", "northwest" },
  };
  int i = (int)floor(fmod(az + 22.5 + 720, 360) / 45);
  uint8_t l = I18n::lang();
  return n[l < 3 ? l : 0][i & 7];
}

String speech(const IssCalc::Pass& p, time_t now, const Settings& s) {
  String t = s.text.length() ? s.text : String(def());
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
  replaceAll(t, "{trvanie}", minutes(dur < 1 ? 1 : dur));
  return t;
}

}
