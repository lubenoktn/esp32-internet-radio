#include "web_ui.h"
#include "stats.h"
#include "catalog.h"
#include "config.h"
#include "stations.h"
#include "clock.h"
#include "audio_player.h"
#include "weather.h"
#include "aircraft.h"
#include "iss.h"
#include "iss_alert.h"
#include "astro.h"
#include "namedays.h"
#include "space_screen.h"
#include "web_page.h"
#include "ota.h"
#include "backup.h"
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "i18n.h"
#include "schedule.h"
#include "announce.h"
#include "reminder.h"
#include "screen_web.h"
#include "senior.h"
#include "room_sensor.h"

namespace {
  WebServer server(80);
  WebUI::Callbacks cb;

  String isoLocal(time_t t);

  void sendState() {
    JsonDocument doc;
    doc["current"] = cb.current();
    doc["playing"] = cb.playing();
    doc["volume"]  = cb.volume();
    doc["volumeMax"] = VOLUME_MAX;
    doc["title"]   = AudioPlayer::streamTitle();
    doc["time"]    = Clock::timeStr();
    doc["date"]    = Clock::dateStr();
    doc["max"]     = Stations::maxCount();
    doc["audio"]   = (bool)AUDIO_ENABLED;
    doc["rotation"] = cb.rotation();
    doc["fw"]      = Ota::version();
    doc["sleepLeft"] = cb.sleepLeft();
    doc["asleep"]  = cb.asleep();
    doc["off"]     = cb.isOff();                // vypnuté rádio (v11.1)
    doc["startVol"] = cb.startVol();
    if (const char* t = cb.trialName ? cb.trialName() : nullptr) doc["trial"] = t;   // v11.13           // hlasitosť po zapnutí, 255 = posledná
    doc["lang"]    = I18n::code();             // jazyk rozhrania (v11)
    doc["cal"]     = Namedays::calLabel(Namedays::calendar());
    {                                       // displej: jas, nočný režim, šetrič (v8)
      WebUI::Display d = cb.display();
      JsonObject o = doc["disp"].to<JsonObject>();
      o["dBri"] = d.dayBri;
      o["nBri"] = d.nightBri;
      o["nOn"] = d.nightOn;
      o["nFrom"] = d.nightFrom;
      o["nTo"] = d.nightTo;
      o["nClk"] = d.nightClock;
      o["sv"] = d.saver;
      o["svMin"] = d.saverMin;
      o["svSnow"] = d.saverSnow;
      o["night"] = cb.night();
    }
    int y, m, d;
    if (Clock::today(y, m, d)) {
      doc["nameday"] = Namedays::names(y, m, d);
      Namedays::Holiday h = Namedays::holiday(y, m, d);
      if (h.kind) doc["holiday"] = h.name;
    }

    Weather::Data w = Weather::get();
    JsonObject wo = doc["weather"].to<JsonObject>();
    wo["valid"] = w.valid;
    wo["place"] = Weather::place();
    wo["lat"]   = Weather::lat();
    wo["lon"]   = Weather::lon();
    wo["idle"]  = cb.weatherIdle();
    if (w.valid) {
      wo["temp"]  = w.temp;
      wo["feels"] = w.feels;
      wo["wind"]  = w.wind;
      wo["hum"]   = w.humidity;
      wo["code"]  = w.code;
      wo["desc"]  = Weather::describe(w.code);
      wo["day"]   = w.isDay;
      wo["age"]   = (millis() - w.fetchedMs) / 60000;   // minúty
      JsonArray days = wo["days"].to<JsonArray>();
      for (int i = 0; i < w.days; i++) {
        JsonObject o = days.add<JsonObject>();
        o["date"] = w.day[i].date;
        o["code"] = w.day[i].code;
        o["desc"] = Weather::describe(w.day[i].code);
        o["max"]  = w.day[i].tMax;
        o["min"]  = w.day[i].tMin;
      }
    }
    {                                       // plánované prepnutie (v11.5)
      time_t now = time(nullptr);
      JsonArray sa = doc["sched"].to<JsonArray>();
      for (int i = 0; i < Schedule::count(); i++) {
        const Schedule::Item& it = Schedule::get(i);
        JsonObject o = sa.add<JsonObject>();
        o["id"] = it.id;
        o["once"] = it.once;
        if (it.once) {
          char b[12];
          snprintf(b, sizeof(b), "%04d-%02d-%02d", it.year, it.month, it.day);
          o["date"] = b;
        } else {
          o["days"] = it.days;
        }
        o["min"] = it.minute;
        o["on"] = it.powerOn;
        o["name"] = it.name;
        o["url"] = it.url;
        if (Clock::valid()) o["next"] = isoLocal(Schedule::next(it, now));
      }
      doc["schedMax"] = Schedule::MAX;
    }
    JsonArray arr = doc["stations"].to<JsonArray>();
    for (int i = 0; i < Stations::count(); i++) {
      JsonObject o = arr.add<JsonObject>();
      o["name"] = Stations::get(i).name;
      o["url"]  = Stations::get(i).url;
    }
    String out;
    serializeJson(doc, out);
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json; charset=utf-8", out);
  }

  void fail(const char* msg) {
    server.send(400, "text/plain; charset=utf-8", msg);
  }

  int argIndex() {
    if (!server.hasArg("i")) return -1;
    return server.arg("i").toInt();
  }

  void handleAdd() {
    int i = Stations::add(server.arg("name"), server.arg("url"));
    if (i < 0) return fail(L("Stanicu sa nepodarilo pridať (plný zoznam alebo zlá adresa).", "Stanici se nepodařilo přidat (plný seznam nebo špatná adresa).", "Could not add the station (list full or bad address)."));
    cb.changed();
    sendState();
  }

  void handleRemove() {
    int i = argIndex();
    if (!Stations::remove(i)) return fail(L("Stanicu sa nepodarilo zmazať (posledná sa zmazať nedá).", "Stanici se nepodařilo smazat (poslední smazat nelze).", "Could not delete the station (the last one cannot be deleted)."));
    cb.removed(i);
    sendState();
  }

  void handleMove() {
    int i = argIndex();
    int d = server.arg("d").toInt() < 0 ? -1 : 1;
    if (!Stations::move(i, d)) return fail(L("Posun sa nepodaril.", "Přesun se nepodařil.", "Move failed."));
    cb.moved(i, i + d);
    sendState();
  }

  void handleRename() {
    if (!Stations::rename(argIndex(), server.arg("name"))) return fail("Premenovanie sa nepodarilo.");
    cb.changed();
    sendState();
  }

  void handlePlay() {
    int i = argIndex();
    if (i < 0 || i >= Stations::count()) return fail(L("Zlý index.", "Špatný index.", "Bad index."));
    cb.play(i);
    sendState();
  }

  void handleStop() { cb.stop(); sendState(); }
  void handleSleep() { cb.setSleep(server.arg("m").toInt()); sendState(); }

  void handleVolume() {
    int v = constrain(server.arg("v").toInt(), 0, VOLUME_MAX);
    cb.setVolume(v);
    sendState();
  }

  void handleRotation() {
    cb.setRotation(server.arg("r").toInt() & 3);
    sendState();
  }

  void handleWeatherLoc() {
    if (!server.hasArg("lat") || !server.hasArg("lon")) return fail("Chyba poloha.");
    float la = server.arg("lat").toFloat(), lo = server.arg("lon").toFloat();
    if (la < -90 || la > 90 || lo < -180 || lo > 180) return fail(L("Zlá poloha.", "Špatná poloha.", "Bad location."));
    String name = server.arg("name");
    name.trim();
    if (!name.length()) name = String(la, 2) + ", " + String(lo, 2);
    if (name.length() > 60) name = name.substring(0, 60);
    Weather::setLocation(la, lo, name);
    Aircraft::locationChanged();          // lietadlá sa hľadajú okolo toho istého miesta
    Iss::locationChanged();               // prelety ISS sa prepočítajú
    sendState();
  }

  void handleWeatherIdle() {
    cb.setWeatherIdle(constrain(server.arg("s").toInt(), 0, 3600));
    sendState();
  }

  void handleWeatherShow() { cb.showWeather(); sendState(); }

  // ---------- Lietadlá ----------
  Aircraft::Data airWeb;                  // veľké – radšej nie na zásobníku

  void sendAir() {
    Aircraft::webTouch();                 // kým je záložka otvorená, sťahuj
    Aircraft::get(airWeb);
    JsonDocument doc;
    doc["radius"] = Aircraft::radiusKm();
    doc["hideGround"] = Aircraft::hideGround();
    doc["mode"]   = cb.idleMode();
    doc["idle"]   = cb.weatherIdle();
    doc["place"]  = Weather::place();
    doc["lat"]    = Weather::lat();
    doc["lon"]    = Weather::lon();
    doc["valid"]  = airWeb.valid;
    doc["error"]  = airWeb.error;
    doc["total"]  = airWeb.total;
    doc["age"]    = airWeb.valid ? (millis() - airWeb.fetchedMs) / 1000 : 0;   // sekundy
    JsonArray arr = doc["planes"].to<JsonArray>();
    for (int i = 0; i < airWeb.count; i++) {
      const Aircraft::Plane& p = airWeb.p[i];
      JsonObject o = arr.add<JsonObject>();
      o["hex"]  = p.hex;
      o["call"] = p.call;
      o["type"] = p.type;
      if (p.ground)      o["alt"] = "zem";
      else if (p.hasAlt) o["alt"] = (int)lroundf(p.altFt * 0.3048f);
      o["spd"]  = (int)lroundf(p.speed);
      if (p.hasTrack) o["trk"] = (int)lroundf(p.track) % 360;
      o["dist"] = roundf(p.dist * 10) / 10;
      o["dir"]  = Aircraft::compass(p.bearing);
      o["brg"]  = p.bearing;
      o["vr"]   = p.vrate;
    }
    String out;
    serializeJson(doc, out);
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json; charset=utf-8", out);
  }

  void handleAirSettings() {
    if (server.hasArg("radius")) Aircraft::setRadiusKm(server.arg("radius").toInt());
    if (server.hasArg("ground")) Aircraft::setHideGround(server.arg("ground") != "1");
    if (server.hasArg("mode"))   cb.setIdleMode(constrain(server.arg("mode").toInt(), 0, 2));
    sendAir();
  }

  void handleAirShow() { cb.showAircraft(); sendAir(); }

  // ---------- Vesmír a meniny ----------
  Iss::Data issWeb;

  String isoLocal(time_t t) {             // "2026-12-03T18:42:00" (miestny čas)
    if (!t) return "";
    struct tm lt;
    localtime_r(&t, &lt);
    char b[24];
    strftime(b, sizeof(b), "%Y-%m-%dT%H:%M:%S", &lt);
    return b;
  }

  void dayObj(JsonObject o, int y, int m, int d) {
    char b[12];
    snprintf(b, sizeof(b), "%04d-%02d-%02d", y, m, d);
    o["date"] = b;
    o["wd"] = Namedays::weekday(y, m, d);
    o["names"] = Namedays::names(y, m, d);
    Namedays::Holiday h = Namedays::holiday(y, m, d);
    if (h.kind) {
      o["holiday"] = h.name;
      o["off"] = h.kind == Namedays::DAY_OFF;
    }
  }

  void sendSky() {
    JsonDocument doc;
    doc["mask"] = cb.idleMask();
    doc["idle"] = cb.weatherIdle();
    doc["place"] = Weather::place();
    time_t now = time(nullptr);
    int y, m, d;
    if (Clock::today(y, m, d)) {
      JsonArray days = doc["days"].to<JsonArray>();
      for (int i = 0; i < 8; i++) {
        dayObj(days.add<JsonObject>(), y, m, d);
        Namedays::addDays(y, m, d, 1);
      }
      Clock::today(y, m, d);
      Namedays::Holiday h;
      int hy, hm, hd;
      int n = Namedays::nextDayOff(y, m, d, h, hy, hm, hd);
      if (n >= 0) {
        JsonObject o = doc["nextOff"].to<JsonObject>();
        char b[12];
        snprintf(b, sizeof(b), "%04d-%02d-%02d", hy, hm, hd);
        o["date"] = b;
        o["name"] = h.name;
        o["in"] = n;
      }

      double lat = Weather::lat(), lon = Weather::lon();
      Astro::Moon mo = Astro::moon(now);
      JsonObject jm = doc["moon"].to<JsonObject>();
      jm["phase"] = Astro::phaseName(mo.elong);
      jm["illum"] = (int)lround(mo.illum * 100);
      jm["elong"] = mo.elong;
      jm["age"] = roundf(mo.ageDays * 10) / 10;
      static const char* keys[4] = { "new", "first", "full", "last" };
      for (int i = 0; i < 4; i++) jm[keys[i]] = isoLocal(Astro::nextPhase(now, i));

      struct tm lt;
      localtime_r(&now, &lt);
      lt.tm_hour = 0; lt.tm_min = 0; lt.tm_sec = 0; lt.tm_isdst = -1;
      time_t a = mktime(&lt);
      lt.tm_mday++; lt.tm_isdst = -1;
      time_t b = mktime(&lt);
      Astro::SunDay sd = Astro::sunDay(a, b, lat, lon);
      JsonObject js = doc["sun"].to<JsonObject>();
      js["rise"] = isoLocal(sd.rise);
      js["set"] = isoLocal(sd.set);
      js["noon"] = isoLocal(sd.noon);
      js["dawn"] = isoLocal(sd.dawn);
      js["dusk"] = isoLocal(sd.dusk);
      js["polar"] = sd.polar;
      js["len"] = sd.rise && sd.set ? (long)(sd.set - sd.rise) : 0;
      js["el"] = roundf(Astro::sunElevation(now, lat, lon) * 10) / 10;
    }

    Iss::get(issWeb);
    JsonObject ji = doc["iss"].to<JsonObject>();
    ji["tle"] = issWeb.tle;
    ji["error"] = issWeb.error;
    ji["epoch"] = isoLocal(issWeb.tleEpoch);
    IssCalc::Look L;
    if (Iss::look(now, L)) {
      ji["lat"] = roundf(L.latDeg * 100) / 100;
      ji["lon"] = roundf(L.lonDeg * 100) / 100;
      ji["alt"] = (int)lround(L.altKm);
      ji["el"] = roundf(L.el * 10) / 10;
      ji["az"] = (int)lround(L.az);
      ji["sunlit"] = L.sunlit;
    }
    JsonArray ps = ji["passes"].to<JsonArray>();
    for (int i = 0; i < issWeb.count; i++) {
      const IssCalc::Pass& p = issWeb.pass[i];
      if (p.los < now) continue;
      JsonObject o = ps.add<JsonObject>();
      o["aos"] = isoLocal(p.aos);
      o["max"] = isoLocal(p.tmax);
      o["los"] = isoLocal(p.los);
      o["el"] = (int)lround(p.maxEl);
      o["from"] = SpaceScreen::compass(p.azAos);
      o["to"] = SpaceScreen::compass(p.azLos);
      o["vis"] = p.visible;
    }
    {                                     // upozornenie pred preletom (v10)
      IssAlert::Settings a = IssAlert::get();
      JsonObject ja = doc["alert"].to<JsonObject>();
      ja["on"] = a.on;
      ja["lead"] = a.lead;
      ja["minEl"] = a.minEl;
      ja["vis"] = a.onlyVisible;
      ja["voice"] = a.voice;
      ja["vNight"] = a.voiceNight;
      ja["vVol"] = a.voiceVol;
      ja["text"] = a.text;
      ja["def"] = IssAlert::defaultText();
      ja["audio"] = (bool)AUDIO_ENABLED;
      for (int i = 0; i < issWeb.count; i++) {   // ukážka hlášky pre najbližší prelet
        const IssCalc::Pass& p = issWeb.pass[i];
        if (p.los < now) continue;
        IssCalc::Pass q = p;
        time_t t = q.aos - (time_t)a.lead * 60;
        ja["sample"] = IssAlert::speech(q, t > now ? t : now, a);
        break;
      }
    }
    String out;
    serializeJson(doc, out);
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json; charset=utf-8", out);
  }

  void handleIssAlert() {
    IssAlert::Settings a = IssAlert::get();
    if (server.hasArg("on"))     a.on = server.arg("on") == "1";
    if (server.hasArg("lead"))   a.lead = constrain(server.arg("lead").toInt(), 1, 60);
    if (server.hasArg("minEl"))  a.minEl = constrain(server.arg("minEl").toInt(), 10, 80);
    if (server.hasArg("vis"))    a.onlyVisible = server.arg("vis") == "1";
    if (server.hasArg("voice"))  a.voice = server.arg("voice") == "1";
    if (server.hasArg("vNight")) a.voiceNight = server.arg("vNight") == "1";
    if (server.hasArg("vVol"))   a.voiceVol = constrain(server.arg("vVol").toInt(), 0, VOLUME_MAX);
    if (server.hasArg("text"))   a.text = server.arg("text");
    IssAlert::set(a);
    sendSky();
  }

  // ---------- Pripomienky (v11.11) ----------
  void sendRem() {
    JsonDocument doc;
    time_t now = time(nullptr);
    JsonArray a = doc["list"].to<JsonArray>();
    for (int i = 0; i < Reminder::count(); i++) {
      const Reminder::Item& it = Reminder::get(i);
      JsonObject o = a.add<JsonObject>();
      o["id"] = it.id;
      o["once"] = it.once;
      if (it.once) {
        char b[12];
        snprintf(b, sizeof(b), "%04d-%02d-%02d", it.year, it.month, it.day);
        o["date"] = b;
      } else {
        o["days"] = it.days;
      }
      o["min"] = it.minute;
      o["text"] = it.text;
      if (it.med) o["med"] = true;       // lieky (v11.14)
      if (Clock::valid()) {
        time_t n = Reminder::next(it, now);
        if (n) o["next"] = isoLocal(n);
      }
    }
    Reminder::Settings rs = Reminder::settings();
    doc["rep"] = rs.repeatMin;
    doc["cnt"] = rs.repeats;
    doc["night"] = rs.nightSound;
    doc["max"] = Reminder::MAX;
    doc["textMax"] = Reminder::TEXT_MAX;
    if (Reminder::active()) {
      JsonObject o = doc["active"].to<JsonObject>();
      o["text"] = Reminder::activeText();
      o["at"] = isoLocal(Reminder::activeAt());
      o["left"] = Reminder::activeLeft();
      o["med"] = Reminder::activeMed();
    }
    String out;
    serializeJson(doc, out);
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json; charset=utf-8", out);
  }

  // text, once = 1/0, date = RRRR-MM-DD, time = HH:MM, days = bity (1 pondelok .. 64 nedeľa)
  void handleRemAdd() {
    Reminder::Item it;
    it.text = server.arg("text");
    it.once = server.arg("once") != "0";
    it.med = server.arg("med") == "1";
    int hh = -1, mm = -1;
    if (sscanf(server.arg("time").c_str(), "%d:%d", &hh, &mm) != 2 || hh < 0 || hh > 23 || mm < 0 || mm > 59)
      return fail(L("Zadaj čas.", "Zadej čas.", "Enter a time."));
    it.minute = hh * 60 + mm;
    if (it.once) {
      int y = 0, m = 0, d = 0;
      sscanf(server.arg("date").c_str(), "%d-%d-%d", &y, &m, &d);
      it.year = y; it.month = m; it.day = d;
    } else {
      it.days = server.arg("days").toInt() & 127;
    }
    const char* e = Reminder::add(it);
    if (e) {
      String w = e;
      if (w == "full") return fail(L("Pripomienok je už maximum (16).", "Připomínek je už maximum (16).", "Too many reminders (max 16)."));
      if (w == "text") return fail(L("Napíš text pripomienky.", "Napiš text připomínky.", "Type the reminder text."));
      if (w == "past") return fail(L("Tento čas už bol.", "Tento čas už byl.", "That time has already passed."));
      if (w == "days") return fail(L("Vyber aspoň jeden deň.", "Vyber aspoň jeden den.", "Pick at least one day."));
      return fail(L("Zlý dátum.", "Špatné datum.", "Bad date."));
    }
    sendRem();
  }

  void handleRemDel() {
    Reminder::remove(server.arg("id").toInt());
    sendRem();
  }

  void handleRemSet() {
    Reminder::Settings rs = Reminder::settings();
    if (server.hasArg("rep"))   rs.repeatMin = constrain((int)server.arg("rep").toInt(), 0, 60);
    if (server.hasArg("cnt"))   rs.repeats = constrain((int)server.arg("cnt").toInt(), 0, 10);
    if (server.hasArg("night")) rs.nightSound = server.arg("night") == "1";
    Reminder::setSettings(rs);
    sendRem();
  }

  void handleRemAck() {
    Reminder::requestAck();
    sendRem();
  }

  // ---------- Oznam z webu (v11.7) ----------
  void sendAnn() {
    Announce::Settings a = Announce::get();
    JsonDocument doc;
    doc["vol"] = a.vol;
    doc["gong"] = a.gong;
    doc["voice"] = a.voice;
    doc["custom"] = a.quickCustom;
    JsonArray q = doc["quick"].to<JsonArray>();
    for (int i = 0; i < a.quickN; i++) q.add(a.quick[i]);
    doc["last"] = Announce::lastText();
    if (Announce::lastAt() > 100000) doc["lastAt"] = isoLocal(Announce::lastAt());
    doc["speech"] = AudioPlayer::lastSpeechOk();     // -1 hovorí / nebola, 0 bez hlasu, 1 OK
    doc["speaking"] = AudioPlayer::speaking();
    doc["gongOk"] = Announce::gongPath() != nullptr;
    doc["max"] = Announce::TEXT_MAX;
    doc["quickMax"] = Announce::QUICK_MAX;
    doc["volMax"] = VOLUME_MAX;
    String out;
    serializeJson(doc, out);
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json; charset=utf-8", out);
  }

  void handleAnn() {
    String t = server.arg("text");
    t.trim();
    if (!t.length()) return fail(L("Napíš text oznamu.", "Napiš text oznámení.", "Type a message."));
    Announce::request(t);
    sendAnn();
  }

  void handleAnnRepeat() {
    if (!Announce::repeat()) return fail(L("Zatiaľ nebol žiadny oznam.", "Zatím nebylo žádné oznámení.", "No message yet."));
    sendAnn();
  }

  // vol, gong, voice, quick = hlášky oddelené novým riadkom, reset = 1 predvolené hlášky
  void handleAnnSet() {
    Announce::Settings a = Announce::get();
    if (server.hasArg("vol"))   a.vol = constrain((int)server.arg("vol").toInt(), 0, VOLUME_MAX);
    if (server.hasArg("gong"))  a.gong = server.arg("gong") != "0";
    if (server.hasArg("voice")) a.voice = server.arg("voice") != "0";
    if (server.hasArg("quick")) {
      String all = server.arg("quick");
      a.quickN = 0;
      int from = 0;
      while (from <= (int)all.length() && a.quickN < Announce::QUICK_MAX) {
        int nl = all.indexOf('\n', from);
        if (nl < 0) nl = all.length();
        String line = all.substring(from, nl);
        line.trim();
        if (line.length()) a.quick[a.quickN++] = line;
        from = nl + 1;
      }
      a.quickCustom = true;
    }
    Announce::set(a);
    if (server.arg("reset") == "1") Announce::resetQuick();
    sendAnn();
  }

  void handleIssAlertTest() {
    if (!IssAlert::test()) return fail(L("Zatiaľ nepoznám žiadny prelet ISS.", "Zatím neznám žádný přelet ISS.", "No ISS pass known yet."));
    sendSky();
  }

  void handleIdle() {
    if (server.hasArg("mask")) cb.setIdleMask(server.arg("mask").toInt() & 15);
    if (server.hasArg("s"))    cb.setWeatherIdle(constrain(server.arg("s").toInt(), 0, 3600));
    sendSky();
  }

  // Jazyk rozhrania a kalendár menín (v11): lang=sk|cz|en, cal=SK|CZ
  void handleLang() {
    bool ch = false;
    if (server.hasArg("lang")) {
      int l = I18n::parse(server.arg("lang").c_str());
      if (l < 0) return fail("lang = sk / cz / en");
      if (l != I18n::lang()) { I18n::setLang(l); ch = true; }
    }
    if (server.hasArg("cal")) {
      String c = server.arg("cal");
      c.toUpperCase();
      int v = c == "CZ" || c == "CS" || c == "1" ? Namedays::CAL_CZ : c == "SK" || c == "0" ? Namedays::CAL_SK : -1;
      if (v < 0) return fail("cal = SK / CZ");
      if (v != Namedays::calendar()) { Namedays::setCalendar(v); ch = true; }
    }
    if (ch && cb.langChanged) cb.langChanged();
    sendState();
  }

  void handleNameday() {
    JsonDocument doc;
    int m = 0, d = 0;
    int n = Namedays::find(server.arg("q").c_str(), m, d);
    doc["found"] = n;
    if (n) {
      doc["month"] = m;
      doc["day"] = d;
      doc["names"] = Namedays::names(2024, m, d);
    }
    String out;
    serializeJson(doc, out);
    server.send(200, "application/json; charset=utf-8", out);
  }

  // Nastavenia displeja – posiela sa len to, čo sa zmenilo
  void handleDisplay() {
    WebUI::Display d = cb.display();
    auto has = [](const char* k) { return server.hasArg(k); };
    auto num = [](const char* k) { return (int)server.arg(k).toInt(); };
    if (has("dBri"))   d.dayBri = constrain(num("dBri"), 5, 100);
    if (has("nBri"))   d.nightBri = constrain(num("nBri"), 0, 100);
    if (has("nOn"))    d.nightOn = num("nOn") != 0;
    if (has("nFrom"))  d.nightFrom = constrain(num("nFrom"), 0, 1439);
    if (has("nTo"))    d.nightTo = constrain(num("nTo"), 0, 1439);
    if (has("nClk"))   d.nightClock = num("nClk") != 0;
    if (has("sv"))     d.saver = constrain(num("sv"), 0, 4);
    if (has("svMin"))  d.saverMin = constrain(num("svMin"), 0, 240);
    if (has("svSnow")) d.saverSnow = num("svSnow") != 0;
    cb.setDisplay(d);
    sendState();
  }

  // Plánované prepnutie (v11.5): i = stanica, once = 1/0, date = RRRR-MM-DD,
  // time = HH:MM, days = bity (1 pondelok .. 64 nedeľa), on = 1 aj zapnúť
  void handleSchedAdd() {
    int i = argIndex();
    if (i < 0 || i >= Stations::count()) return fail(L("Vyber stanicu.", "Vyber stanici.", "Pick a station."));
    Schedule::Item it;
    it.url = Stations::get(i).url;
    it.name = Stations::get(i).name;
    it.once = server.arg("once") != "0";
    String t = server.arg("time");
    int hh = -1, mm = -1;
    if (sscanf(t.c_str(), "%d:%d", &hh, &mm) != 2 || hh < 0 || hh > 23 || mm < 0 || mm > 59)
      return fail(L("Zadaj čas.", "Zadej čas.", "Enter a time."));
    it.minute = hh * 60 + mm;
    if (it.once) {
      int y = 0, m = 0, d = 0;
      sscanf(server.arg("date").c_str(), "%d-%d-%d", &y, &m, &d);
      it.year = y; it.month = m; it.day = d;
    } else {
      it.days = server.arg("days").toInt() & 127;
    }
    it.powerOn = server.arg("on") == "1";
    const char* e = Schedule::add(it);
    if (e) {
      String w = e;
      if (w == "full") return fail(L("Plánov je už maximum (12).", "Plánů je už maximum (12).", "Too many schedules (max 12)."));
      if (w == "past") return fail(L("Tento čas už bol.", "Tento čas už byl.", "That time has already passed."));
      if (w == "days") return fail(L("Vyber aspoň jeden deň.", "Vyber aspoň jeden den.", "Pick at least one day."));
      return fail(L("Zlý dátum.", "Špatné datum.", "Bad date."));
    }
    sendState();
  }

  void handleSchedDel() {
    Schedule::remove(server.arg("id").toInt());
    sendState();
  }

  void handleReset() {
    Stations::resetToDefaults();
    cb.changed();
    sendState();
  }

  // Stream, ktorý posiela dáta rovno do prehliadača (chunked)
  class ToBrowser : public Stream {
   public:
    size_t write(uint8_t c) override { return write(&c, 1); }
    size_t write(const uint8_t* b, size_t n) override {
      server.sendContent((const char*)b, n);
      return n;
    }
    int available() override { return 0; }
    int read() override { return -1; }
    int peek() override { return -1; }
    void flush() override {}
  };

  // Zakóduje parametre požiadavky (okrem "plain") do query stringu
  String queryString() {
    String query;
    for (int i = 0; i < server.args(); i++) {
      String k = server.argName(i);
      if (k == "plain") continue;
      if (query.length()) query += '&';
      String v = server.arg(i);
      String enc;
      for (size_t j = 0; j < v.length(); j++) {
        char c = v[j];
        if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.') enc += c;
        else { char h[4]; snprintf(h, sizeof(h), "%%%02X", (uint8_t)c); enc += h; }
      }
      query += k + "=" + enc;
    }
    return query;
  }

  // Stiahne JSON z prvého dostupného servera a pošle ho do prehliadača
  void proxy(const char* const* hosts, int n, const char* path, const char* errMsg) {
    String query = queryString();
    for (int i = 0; i < n; i++) {
      WiFiClientSecure client;
      client.setInsecure();
      HTTPClient http;
      http.useHTTP10(true);
      http.setTimeout(8000);
      http.setUserAgent("ESP32-InternetRadio/1.0");
      String url = String("https://") + hosts[i] + path + "?" + query;
      if (!http.begin(client, url)) continue;
      int code = http.GET();
      if (code == 200) {
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "application/json; charset=utf-8", "");
        ToBrowser out;
        http.writeToStream(&out);
        server.sendContent("");
        http.end();
        return;
      }
      http.end();
    }
    server.send(502, "text/plain; charset=utf-8", errMsg);
  }

  // Záloha: ak prehliadač nevie čítať katalóg priamo, stiahne ho rádio
  void handleSearch() {
    static const char* hosts[] = { "de1.api.radio-browser.info",
                                   "de2.api.radio-browser.info",
                                   "fi1.api.radio-browser.info" };
    proxy(hosts, 3, "/json/stations/search", L("Katalóg staníc nie je dostupný.", "Katalog stanic není dostupný.", "Station catalogue unavailable."));
  }

  // Záloha pre hľadanie miesta (Open-Meteo geocoding)
  void handleGeocode() {
    static const char* hosts[] = { "geocoding-api.open-meteo.com" };
    proxy(hosts, 1, "/v1/search", L("Hľadanie miesta nie je dostupné.", "Hledání místa není dostupné.", "Place search unavailable."));
  }
}

namespace WebUI {

void begin(const Callbacks& callbacks) {
  cb = callbacks;

  if (MDNS.begin(MDNS_NAME)) {
    MDNS.addService("http", "tcp", 80);
    Serial.printf("[web] http://%s.local\n", MDNS_NAME);
  }

  server.on("/", HTTP_GET, [] {
    server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
  });
  server.on("/api/state",  HTTP_GET,  sendState);
  server.on("/api/add",    HTTP_POST, handleAdd);
  server.on("/api/remove", HTTP_POST, handleRemove);
  server.on("/api/move",   HTTP_POST, handleMove);
  server.on("/api/rename", HTTP_POST, handleRename);
  server.on("/api/play",   HTTP_POST, handlePlay);
  server.on("/api/stop",   HTTP_POST, handleStop);
  server.on("/api/volume", HTTP_POST, handleVolume);
  server.on("/api/sleep",  HTTP_POST, handleSleep);
  server.on("/api/reset",  HTTP_POST, handleReset);
  server.on("/api/sched/add", HTTP_POST, handleSchedAdd);
  server.on("/api/sched/del", HTTP_POST, handleSchedDel);
  server.on("/api/rotation", HTTP_POST, handleRotation);
  server.on("/api/display",  HTTP_POST, handleDisplay);
  server.on("/api/display/show", HTTP_POST, [] {
    cb.displayShow(constrain((int)server.arg("w").toInt(), 0, 9));
    sendState();
  });
  server.on("/api/search", HTTP_GET,  handleSearch);
  server.on("/api/geocode", HTTP_GET, handleGeocode);
  server.on("/api/weather/location", HTTP_POST, handleWeatherLoc);
  server.on("/api/weather/idle",     HTTP_POST, handleWeatherIdle);
  server.on("/api/weather/show",     HTTP_POST, handleWeatherShow);
  server.on("/api/air",              HTTP_GET,  sendAir);
  server.on("/api/air/settings",     HTTP_POST, handleAirSettings);
  server.on("/api/air/show",         HTTP_POST, handleAirShow);
  server.on("/api/sky",              HTTP_GET,  sendSky);
  server.on("/api/idle",             HTTP_POST, handleIdle);
  server.on("/api/nameday",          HTTP_GET,  handleNameday);
  server.on("/api/lang",             HTTP_POST, handleLang);
  server.on("/api/startvol",         HTTP_POST, [] {
    int v = server.arg("v").toInt();
    if (v < 0 || (v > VOLUME_MAX && v != START_VOL_LAST)) return fail("v = 0..21 / 255");
    cb.setStartVol((uint8_t)v);
    sendState();
  });
  server.on("/api/power",            HTTP_POST, [] {
    cb.power(server.arg("on") == "1");
    sendState();
  });
  server.on("/api/space/show",       HTTP_POST, [] { cb.showSpace(); sendSky(); });
  server.on("/api/cal/show",         HTTP_POST, [] { cb.showCalendar(); sendSky(); });
  server.on("/api/iss/alert",        HTTP_POST, handleIssAlert);
  server.on("/api/iss/alert/test",   HTTP_POST, handleIssAlertTest);
  server.on("/api/ann",              HTTP_GET,  sendAnn);          // oznam (v11.7)
  server.on("/api/ann",              HTTP_POST, handleAnn);
  server.on("/api/ann/repeat",       HTTP_POST, handleAnnRepeat);
  server.on("/api/ann/set",          HTTP_POST, handleAnnSet);
  server.on("/api/rem",              HTTP_GET,  sendRem);          // pripomienky (v11.11)
  server.on("/api/rem/add",          HTTP_POST, handleRemAdd);
  server.on("/api/rem/del",          HTTP_POST, handleRemDel);
  server.on("/api/rem/set",          HTTP_POST, handleRemSet);
  server.on("/api/rem/ack",          HTTP_POST, handleRemAck);
  server.on("/api/iss/refresh",      HTTP_POST, [] { Iss::refresh(); sendSky(); });
  Ota::attachWeb(server);                // aktualizácia firmvéru (záložka Systém)
  Backup::attachWeb(server);             // záloha a obnova nastavení (v11.9)
  Stats::attachWeb(server);              // štatistiky počúvania (v11.12)
  Senior::attachWeb(server);             // režim pre seniorov (v11.14)
  Catalog::attachWeb(server);            // katalóg žánrov a krajín na rádiu (v11.13)
  ScreenWeb::attachWeb(server);          // náhľad displeja + virtuálny enkodér (v11.15)
#if ROOM_SENSOR
  RoomSensor::attachWeb(server);         // izbová teplota (variant AHT20)
#endif
  server.onNotFound([] { server.send(404, "text/plain", "404"); });
  server.begin();
  Serial.printf("[web] http://%s\n", WiFi.localIP().toString().c_str());
}

void loop() { server.handleClient(); }

}
