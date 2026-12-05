#include "senior.h"
#include "family_cal.h"
#include "config.h"
#include "clock.h"
#include "weather.h"
#include "namedays.h"
#include "i18n.h"
#include <Preferences.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <vector>

namespace {
  Preferences prefs;
  Senior::Settings st;
  volatile bool changed = false;
  volatile bool sayReq = false;
  WebServer* srv = nullptr;

  struct Med { time_t at; time_t ack; String text; };   // ack 0 = vynechané
  std::vector<Med> meds;
  const int MEDS_MAX = 60;
  const char* MEDS_FILE = "/lieky.json";

  void loadMeds() {
    meds.clear();
    File f = LittleFS.open(MEDS_FILE, "r");
    if (!f) return;
    JsonDocument doc;
    if (!deserializeJson(doc, f)) {
      for (JsonArray a : doc.as<JsonArray>()) {
        Med m{ (time_t)(a[0] | 0L), (time_t)(a[1] | 0L), String((const char*)(a[2] | "")) };
        if (m.at) meds.push_back(m);
      }
    }
    f.close();
    while ((int)meds.size() > MEDS_MAX) meds.erase(meds.begin());
  }

  void saveMeds() {
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (auto& m : meds) {
      JsonArray a = arr.add<JsonArray>();
      a.add((long)m.at);
      a.add((long)m.ack);
      a.add(m.text);
    }
    File f = LittleFS.open(MEDS_FILE, "w");
    if (!f) return;
    serializeJson(doc, f);
    f.close();
  }

  void save() {
    prefs.putBool("talk", st.talk);
    prefs.putBool("hourly", st.hourly);
    prefs.putUChar("hFrom", st.hFrom);
    prefs.putUChar("hTo", st.hTo);
    prefs.putBool("talkW", st.talkWeather);
    prefs.putBool("big", st.big);
    prefs.putBool("simple", st.simple);
    prefs.putUChar("simpleN", st.simpleN);
    prefs.putBool("minVolOn", st.minVolOn);
    prefs.putUChar("minVol", st.minVol);
    prefs.putBool("knobOff", st.knobOff);
    prefs.putBool("pills", st.pills);
    prefs.putBool("nl", st.nl);
    prefs.putUChar("nlColor", st.nlColor);
    prefs.putUChar("nlBri", st.nlBri);
    prefs.putBool("cal", st.cal);
    prefs.putString("calUrl", st.calUrl);
    prefs.putUChar("calBefore", st.calBefore);
    prefs.putBool("calEve", st.calEve);
    prefs.putUShort("calDay", st.calDayMin);
  }

  void clampAll() {
    st.hFrom = min<int>(st.hFrom, 23);
    st.hTo = min<int>(st.hTo, 23);
    st.simpleN = constrain((int)st.simpleN, 1, 20);
    st.minVol = constrain((int)st.minVol, 1, VOLUME_MAX / 2);
    st.nlColor %= 3;
    st.nlBri = constrain((int)st.nlBri, 1, 100);
    st.calBefore = min<int>(st.calBefore, 240);
    st.calDayMin %= 1440;
    if (st.calUrl.length() > 400) st.calUrl = "";
  }

  // „jedna hodina“, „dve hodiny“, „5 hodín“ – číslovky 1 a 2 slovom (TTS ich inak skloňuje zle)
  String countWord(long n, const char* one, const char* few, const char* many, bool fem) {
    const char* w = I18n::pick(n, one, few, many);
    if (I18n::lang() == I18n::EN) return String(n) + " " + w;
    if (n == 1) return String(fem ? L("jedna ", "jedna ", "one ") : L("jeden ", "jeden ", "one ")) + w;
    if (n == 2) return String(fem ? L("dve ", "dvě ", "two ") : L("dva ", "dva ", "two ")) + w;
    return String(n) + " " + w;
  }

  String isoLocal(time_t t) {
    struct tm lt;
    localtime_r(&t, &lt);
    char b[24];
    snprintf(b, sizeof(b), "%04d-%02d-%02dT%02d:%02d", lt.tm_year + 1900, lt.tm_mon + 1,
             lt.tm_mday, lt.tm_hour, lt.tm_min);
    return b;
  }

  void sendSenior() {
    JsonDocument doc;
    JsonObject s = doc["set"].to<JsonObject>();
    s["talk"] = st.talk;
    s["hourly"] = st.hourly;
    s["hFrom"] = st.hFrom;
    s["hTo"] = st.hTo;
    s["talkW"] = st.talkWeather;
    s["big"] = st.big;
    s["simple"] = st.simple;
    s["simpleN"] = st.simpleN;
    s["minVolOn"] = st.minVolOn;
    s["minVol"] = st.minVol;
    s["knobOff"] = st.knobOff;
    s["pills"] = st.pills;
    s["nl"] = st.nl;
    s["nlColor"] = st.nlColor;
    s["nlBri"] = st.nlBri;
    s["cal"] = st.cal;
    s["calUrl"] = st.calUrl;
    s["calBefore"] = st.calBefore;
    s["calEve"] = st.calEve;
    s["calDay"] = st.calDayMin;
    JsonArray m = doc["meds"].to<JsonArray>();
    for (int i = (int)meds.size() - 1; i >= 0; i--) {      // najnovšie prvé
      JsonObject o = m.add<JsonObject>();
      o["at"] = isoLocal(meds[i].at);
      if (meds[i].ack) o["ack"] = isoLocal(meds[i].ack);
      o["text"] = meds[i].text;
    }
    FamilyCal::toJson(doc["calInfo"].to<JsonObject>());
    doc["volMax"] = VOLUME_MAX;
    String out;
    serializeJson(doc, out);
    srv->sendHeader("Cache-Control", "no-store");
    srv->send(200, "application/json; charset=utf-8", out);
  }

  bool argBool(const char* k, bool& v) {
    if (!srv->hasArg(k)) return false;
    v = srv->arg(k) == "1";
    return true;
  }
  template <typename T> bool argNum(const char* k, T& v) {
    if (!srv->hasArg(k)) return false;
    v = (T)srv->arg(k).toInt();
    return true;
  }

  void handleSet() {
    String oldUrl = st.calUrl;
    bool oldCal = st.cal;
    argBool("talk", st.talk);
    argBool("hourly", st.hourly);
    argNum("hFrom", st.hFrom);
    argNum("hTo", st.hTo);
    argBool("talkW", st.talkWeather);
    argBool("big", st.big);
    argBool("simple", st.simple);
    argNum("simpleN", st.simpleN);
    argBool("minVolOn", st.minVolOn);
    argNum("minVol", st.minVol);
    argBool("knobOff", st.knobOff);
    argBool("pills", st.pills);
    argBool("nl", st.nl);
    argNum("nlColor", st.nlColor);
    argNum("nlBri", st.nlBri);
    argBool("cal", st.cal);
    if (srv->hasArg("calUrl")) {
      String u = srv->arg("calUrl");
      u.trim();
      if (u.startsWith("webcal://")) u = "https://" + u.substring(9);
      if (u.length() && !u.startsWith("https://") && !u.startsWith("http://")) {
        srv->send(400, "text/plain; charset=utf-8",
                  L("Adresa kalendára musí začínať https://", "Adresa kalendáře musí začínat https://",
                    "The calendar address must start with https://"));
        return;
      }
      st.calUrl = u;
    }
    argNum("calBefore", st.calBefore);
    argBool("calEve", st.calEve);
    argNum("calDay", st.calDayMin);
    clampAll();
    save();
    changed = true;
    if (st.cal != oldCal || st.calUrl != oldUrl) FamilyCal::setSource(st.cal, st.calUrl);
    Serial.println("[senior] nastavenia ulozene");
    sendSenior();
  }
}

namespace Senior {

void begin() {
  prefs.begin("senior", false);
  st.talk = prefs.getBool("talk", false);
  st.hourly = prefs.getBool("hourly", false);
  st.hFrom = prefs.getUChar("hFrom", 8);
  st.hTo = prefs.getUChar("hTo", 20);
  st.talkWeather = prefs.getBool("talkW", true);
  st.big = prefs.getBool("big", false);
  st.simple = prefs.getBool("simple", false);
  st.simpleN = prefs.getUChar("simpleN", 5);
  st.minVolOn = prefs.getBool("minVolOn", false);
  st.minVol = prefs.getUChar("minVol", 4);
  st.knobOff = prefs.getBool("knobOff", true);
  st.pills = prefs.getBool("pills", false);
  st.nl = prefs.getBool("nl", false);
  st.nlColor = prefs.getUChar("nlColor", 0);
  st.nlBri = prefs.getUChar("nlBri", 8);
  st.cal = prefs.getBool("cal", false);
  st.calUrl = prefs.getString("calUrl", "");
  st.calBefore = prefs.getUChar("calBefore", 60);
  st.calEve = prefs.getBool("calEve", true);
  st.calDayMin = prefs.getUShort("calDay", 9 * 60);
  clampAll();
  loadMeds();
  Serial.printf("[senior] hodiny %d, velke %d, jednoduchy %d, min.hlas. %d, lieky %d, svetlo %d, kalendar %d\n",
                st.talk, st.big, st.simple, st.minVolOn ? st.minVol : 0, st.pills, st.nl, st.cal);
}

const Settings& get() { return st; }

bool takeChanged() {
  if (!changed) return false;
  changed = false;
  return true;
}

bool takeSayRequest() {
  if (!sayReq) return false;
  sayReq = false;
  return true;
}

String clockSpeech(bool full) {
  time_t now = time(nullptr);
  if (!Clock::valid()) return L("Čas ešte nepoznám.", "Čas ještě neznám.", "I don't know the time yet.");
  struct tm lt;
  localtime_r(&now, &lt);
  bool en = I18n::lang() == I18n::EN;
  String out;
  if (en) {
    char b[40];
    if (lt.tm_min) snprintf(b, sizeof(b), "It is %d:%02d.", lt.tm_hour, lt.tm_min);
    else           snprintf(b, sizeof(b), "It is %d o'clock.", lt.tm_hour);
    out = b;
  } else {
    bool few = lt.tm_hour >= 2 && lt.tm_hour <= 4;      // „Sú dve hodiny“ / „Je päť hodín“
    out = String(few ? L("Sú ", "Jsou ", "") : L("Je ", "Je ", "")) +
          countWord(lt.tm_hour, L("hodina", "hodina", ""), L("hodiny", "hodiny", ""), L("hodín", "hodin", ""), true);
    if (lt.tm_min)
      out += " " + countWord(lt.tm_min, L("minúta", "minuta", ""), L("minúty", "minuty", ""), L("minút", "minut", ""), true);
    out += ".";
  }
  if (!full) return out;

  auto addPart = [&](const String& p) {
    if (out.length() + 1 + p.length() <= 188) out += " " + p;
  };
  char b[80];
  if (en) snprintf(b, sizeof(b), "Today is %s, %s %d.", I18n::dayName(lt.tm_wday), I18n::monthGen(lt.tm_mon + 1), lt.tm_mday);
  else    snprintf(b, sizeof(b), "%s %s %d. %s.", L("Dnes je", "Dnes je", ""), I18n::dayName(lt.tm_wday),
                   lt.tm_mday, I18n::monthGen(lt.tm_mon + 1));
  addPart(b);
  if (st.talkWeather) {
    Weather::Data w = Weather::get();
    if (w.valid) {
      long t = lroundf(w.temp);
      String tp = t < 0 ? String(L("mínus ", "mínus ", "minus ")) + String(-t) : String(t);
      tp += " ";
      tp += I18n::pick(t, L("stupeň", "stupeň", "degree"), L("stupne", "stupně", "degrees"),
                       L("stupňov", "stupňů", "degrees"));
      addPart(String(L("Vonku ", "Venku ", "Outside ")) + tp + ", " + Weather::describe(w.code) + ".");
    }
    int y = lt.tm_year + 1900, m = lt.tm_mon + 1, d = lt.tm_mday;
    const char* nm = Namedays::names(y, m, d);
    Namedays::Holiday h = Namedays::holiday(y, m, d);
    if (h.kind == Namedays::DAY_OFF || h.kind == Namedays::STATE)
      addPart(String(L("Dnes je sviatok: ", "Dnes je svátek: ", "Today is a holiday: ")) + h.name + ".");
    if (*nm && !en) addPart(String(L("Meniny má ", "Svátek má ", "")) + nm + ".");
  }
  return out;
}

void logMed(const String& text, time_t at, bool taken) {
  meds.push_back({ at, taken ? time(nullptr) : 0, text });
  while ((int)meds.size() > MEDS_MAX) meds.erase(meds.begin());
  saveMeds();
  Serial.printf("[lieky] %s: %s\n", taken ? "vzate" : "VYNECHANE", text.c_str());
}

uint16_t nightLightColor() {
  if (!st.nl) return 0;
  static const uint16_t C[3] = { 0xFC00 /* jantárová */, 0xF800 /* červená */, 0xFE8E /* teplá biela */ };
  return C[st.nlColor % 3];
}

void attachWeb(WebServer& server) {
  srv = &server;
  server.on("/api/senior", HTTP_GET, sendSenior);
  server.on("/api/senior/set", HTTP_POST, handleSet);
  server.on("/api/senior/say", HTTP_POST, [] { sayReq = true; sendSenior(); });
  server.on("/api/senior/meds/clear", HTTP_POST, [] {
    meds.clear();
    saveMeds();
    sendSenior();
  });
  server.on("/api/senior/cal/refresh", HTTP_POST, [] { FamilyCal::refresh(); sendSenior(); });
}

}  // namespace Senior
