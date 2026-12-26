#include "display_ui.h"
#include "config.h"
#include "stations.h"
#include "text_util.h"
#include "weather_screen.h"
#include "weather_icons.h"
#include "aircraft_screen.h"
#include "space_screen.h"
#include "calendar_screen.h"
#include "lcd_font.h"
#include "namedays.h"
#include "iss.h"
#include "astro.h"
#include "clock.h"
#include "saver_screen.h"
#include "gfx_util.h"
#include "boot_screen.h"
#include <time.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "i18n.h"
#include "qrcodegen.h"
#include "shadow_tft.h"

namespace {
  // displej s podporou slovenskej diakritiky (lcd_font.h)
  LcdText<ShadowTft<Adafruit_ST7789>> tft(&SPI, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);

  // Farby (RGB565)
  const uint16_t C_BG      = 0x0000;
  const uint16_t C_HEADER  = 0x10A2;
  const uint16_t C_TEXT    = 0xFFFF;
  const uint16_t C_DIM     = 0x8410;
  const uint16_t C_ACCENT  = 0xFD20;   // oranžová
  const uint16_t C_SEL_BG  = 0x2A69;
  const uint16_t C_OK      = 0x07E0;

  const int HEADER_H = 26;
  const int ROW_H    = 34;   // 6 riadkov na 240x240

  int W, H;
  int rows;              // počet viditeľných riadkov
  int listTop = 0;       // prvý zobrazený index
  int lastSel = -1, lastPlay = -1;
  int lastRssi = 1, lastConn = -1;

  enum class View { Other, List, Playing, Weather, Aircraft, Space, Calendar, Menu, Saver, Night, IssAlert, Announce, Qr, NightLight };
  View view = View::Other;
  String lastClock, lastDate;   // naposledy nakreslené
  String knownClock = "--:--", knownDate;
  String address;               // IP adresa webovej stránky
  bool lastPlaying = false;

  Weather::Data wData;          // posledné počasie
#if ROOM_SENSOR
  RoomSensor::Data roomData;    // izba (variant AHT20)
#endif
  String        wPlace;         // názov miesta (UTF-8, prevedie ho fit())
  LcdText<GFXcanvas16>* sprite = nullptr;   // sprite pre animovanú ikonu
  uint32_t      lastFrame = 0;

  Aircraft::Data aData;         // posledný zoznam lietadiel
  LcdText<GFXcanvas16>* radar = nullptr;    // sprite pre radar
  uint32_t      lastRadar = 0;
  int           airSel = 0, airFirst = 0;
  char          airSelHex[8] = "";  // vybrané lietadlo ostane vybrané aj po obnovení

  // Vesmír
  LcdText<GFXcanvas16>* moonSpr = nullptr;
  LcdText<GFXcanvas16>* skySpr = nullptr;
  SpaceScreen::View sView;
  int           sPassSel = 0;       // vybraný prelet (otáčanie)
  uint32_t      sIssGen = 0, lastMoonFrame = 0, lastSkyFrame = 0, sBuiltMs = 0;
  String        sIssKey;            // čo je nakreslené v texte ISS
  // Kalendár / meniny
  LcdText<GFXcanvas16>* pageSpr = nullptr;
  int           calOffset = 0, calY = 0, calM = 0, calD = 0;
  uint32_t      lastPage = 0;
  // Meniny na "Práve hrá" (striedajú sa s číslom stanice)
  int           playIdx = 0, playTotal = 0;
  uint8_t       infoPhase = 0;
  uint32_t      infoSince = 0;
  String        infoShown;
  // Šetrič a nočné hodiny (od verzie 8)
  LcdText<GFXcanvas16>* saverBuf = nullptr;  // 240x240 v PSRAM, vytvorí sa pri prvom šetriči
  SaverScreen::Info sInfo;
  String        sWeekday, sDate;             // už prevedené pre displej

  String fit(const char* s, int maxChars);

  // Režim pre seniorov (v11.14): veľké písmo na „Práve hrá“, nočné svetlo
  bool     bigMode = false;
  uint16_t nlColor = 0;                 // 0 = nočné svetlo vypnuté
  String   bigClockShown, bigDateShown;
  void bigClock();
  void bigDate();

  void drawAircraftInfo() {
    AircraftScreen::drawList(tft, W, HEADER_H, aData, airSel, airFirst, C_BG);
    AircraftScreen::drawDetail(tft, W, H, HEADER_H, aData, airSel, Aircraft::radiusKm(),
                               fit(wPlace.c_str(), (W - 16) / 12).c_str(), C_BG);
  }

  // Malá ikonka počasia + teplota vľavo v hlavičke obrazovky "Práve hrá"
  void drawBadge() {
    tft.fillRect(0, 0, 140, HEADER_H, C_HEADER);
    if (!wData.valid) {
      tft.setTextSize(2);
      tft.setTextColor(C_ACCENT);
      tft.setCursor(6, 5);
      tft.print(LcdFont::tr(L("RÁDIO", "RÁDIO", "RADIO")));
      return;
    }
    WeatherIcons::draw(tft, wData.code, wData.isDay, 15, 13, 26, 0, C_HEADER);
    WeatherScreen::printTemp(tft, 32, 6, 2, (int)lroundf(wData.temp), C_TEXT);
  }

  void drawHeader(const char* title) {
    tft.fillRect(0, 0, W, HEADER_H, C_HEADER);
    tft.setTextSize(2);
    tft.setTextColor(C_ACCENT);
    tft.setCursor(6, 5);
    tft.print(toLcd(title));
    lastConn = -1;            // vynúti prekreslenie WiFi ikonky
    lastClock = "";           // aj hodín
    lastDate = "";
  }

  void drawClock(const String& hhmm) {
    int x = W - 26 - 8 - 60;
    tft.fillRect(x, 0, 62, HEADER_H, C_HEADER);
    tft.setTextSize(2);
    tft.setTextColor(C_TEXT, C_HEADER);
    tft.setCursor(x, 5);
    tft.print(hhmm);
  }

  void drawDate(const String& date);

  void paintClock() {
    if (view == View::Playing && bigMode) { bigClock(); bigDate(); return; }
    if (view == View::Other || view == View::Saver || view == View::Night) return;
    if (lastClock != knownClock) { lastClock = knownClock; drawClock(lastClock); }
    if (view == View::Playing && lastDate != knownDate) { lastDate = knownDate; drawDate(lastDate); }
  }

  void drawDate(const String& dateUtf8) {
    String date = toLcd(dateUtf8);
    int y = HEADER_H + 10;
    tft.fillRect(114, y - 3, W - 114, 11, C_BG);
    tft.setTextSize(1);
    tft.setTextColor(C_DIM, C_BG);
    tft.setCursor(W - 10 - (int)date.length() * 6, y);
    tft.print(date);
  }

  // Ľavý horný riadok "Práve hrá": číslo stanice / meniny / sviatok (strieda sa)
  void drawInfoLine(bool force) {
    if (view != View::Playing || bigMode) return;
    int y, m, d;
    String txt;
    uint16_t col = C_DIM;
    bool have = Clock::today(y, m, d);
    const char* nm = have ? Namedays::names(y, m, d) : "";
    Namedays::Holiday h = have ? Namedays::holiday(y, m, d) : Namedays::Holiday();
    uint8_t phases = 1 + (*nm ? 1 : 0) + (h.kind ? 1 : 0);
    if (!force && millis() - infoSince > 5000) { infoPhase++; infoSince = millis(); }
    uint8_t p = infoPhase % phases;
    if (p == 0 && playIdx < 0) { txt = L("Z katalógu", "Z katalogu", "From catalogue"); col = C_ACCENT; }   // v11.13
    else if (p == 0) txt = String(L("Stanica ", "Stanice ", "Station ")) + String(playIdx + 1) + " / " + String(playTotal);
    else if (p == 1 && *nm) { txt = String(L("Meniny: ", "Svátek: ", "Name day: ")) + nm; col = C_ACCENT; }
    else { txt = h.shortName; col = h.kind == Namedays::DAY_OFF ? 0xF9A6 : C_ACCENT; }
    txt = fit(txt.c_str(), 17);               // vpravo je dátum (max. 19 znakov)
    String key = txt + String(col);
    if (!force && key == infoShown) return;
    infoShown = key;
    tft.fillRect(0, HEADER_H + 7, 114, 11, C_BG);
    tft.setTextSize(1);
    tft.setTextColor(col, C_BG);
    tft.setCursor(10, HEADER_H + 10);
    tft.print(txt);
  }

  void drawWifiIcon(int rssi, bool conn) {
    int x = W - 26, y = 4;
    tft.fillRect(x, y, 22, 18, C_HEADER);
    int bars = !conn ? 0 : rssi > -55 ? 4 : rssi > -65 ? 3 : rssi > -75 ? 2 : 1;
    for (int i = 0; i < 4; i++) {
      int h = 4 + i * 4;
      tft.fillRect(x + i * 5, y + 18 - h, 4, h, i < bars ? C_OK : C_DIM);
    }
  }

  // Skráti text tak, aby sa zmestil do maxChars znakov
  String fit(const char* s, int maxChars) {
    String t = toLcd(s);
    if ((int)t.length() > maxChars) t = t.substring(0, maxChars - 1) + "~";
    return t;
  }

  void drawRow(int index, bool selected, bool playing) {
    int r = index - listTop;
    if (r < 0 || r >= rows) return;
    int y = HEADER_H + 4 + r * ROW_H;
    uint16_t bg = selected ? C_SEL_BG : C_BG;
    tft.fillRect(0, y, W, ROW_H, bg);
    if (selected) tft.fillRect(0, y, 4, ROW_H, C_ACCENT);

    tft.setTextSize(2);
    tft.setTextColor(playing ? C_ACCENT : C_TEXT, bg);
    tft.setCursor(12, y + 9);
    int maxChars = (W - 40) / 12;
    tft.print(fit(Stations::get(index).name.c_str(), maxChars));
    if (playing) {               // malý "play" trojuholník
      int tx = W - 22, ty = y + 10;
      tft.fillTriangle(tx, ty, tx, ty + 14, tx + 12, ty + 7, C_ACCENT);
    }
  }

  void drawScrollbar() {
    int total = Stations::count();
    if (total <= rows) return;
    int top = HEADER_H + 4, h = rows * ROW_H;
    tft.fillRect(W - 3, top, 3, h, C_HEADER);
    int barH = max(10, h * rows / total);
    int barY = top + (h - barH) * listTop / (total - rows);
    tft.fillRect(W - 3, barY, 3, barH, C_DIM);
  }

  int sleepMin = -1;            // uspávanie: zostávajúce minúty (-1 = vypnuté)
  bool powerOff = false;        // rádio vypnuté (v11.1)
  uint8_t shownVol = 0;

  void bigVolume(uint8_t vol);
  void bigState(bool playing);

  void drawVolume(uint8_t vol) {
    shownVol = vol;
    if (bigMode && view == View::Playing) { bigVolume(vol); return; }
    int x = 10, y = H - 34, w = W - 20, h = 14;
    tft.fillRect(0, y - 16, W, 34, C_BG);
    if (powerOff) {                       // vypnuté: namiesto hlasitosti nápoveda
      Gfx::printCentered(tft, W / 2, y - 10, 2, C_ACCENT, LcdFont::tr(L("VYPNUTÉ", "VYPNUTO", "OFF")));
      Gfx::printCentered(tft, W / 2, y + 10, 1, C_DIM,
                         LcdFont::tr(L("otoč doprava = zapnúť", "otoč doprava = zapnout", "turn right = turn on")));
      return;
    }
    tft.setTextSize(1);
    tft.setTextColor(C_DIM, C_BG);
    tft.setCursor(x, y - 12);
    tft.print(LcdFont::tr(L("Hlasitosť ", "Hlasitost ", "Volume ")));
    tft.printf("%2u/%u", vol, VOLUME_MAX);
    if (sleepMin >= 0) {                  // vpravo: odpočet uspávania
      char t[28];
      snprintf(t, sizeof(t), L("Uspávanie %d min", "Usínání %d min", "Sleep %d min"), sleepMin);
      const char* lt = LcdFont::tr(t);
      tft.setTextColor(C_ACCENT, C_BG);
      tft.setCursor(W - 10 - (int)strlen(lt) * 6, y - 12);
      tft.print(lt);
    }
    tft.drawRect(x, y, w, h, C_DIM);
    int fill = (w - 4) * vol / VOLUME_MAX;
    tft.fillRect(x + 2, y + 2, fill, h - 4, C_ACCENT);
  }

  // Rozdelí text na riadky po slovách
  int wrap(const String& t, int perLine, String* out, int maxLines) {
    int n = 0;
    String rest = t;
    rest.trim();
    while (rest.length() && n < maxLines) {
      if ((int)rest.length() <= perLine) { out[n++] = rest; break; }
      int cut = rest.lastIndexOf(' ', perLine);
      if (cut <= 0) cut = perLine;
      out[n++] = rest.substring(0, cut);
      rest = rest.substring(cut);
      rest.trim();
      if (n == maxLines && rest.length()) {
        String& l = out[n - 1];
        if ((int)l.length() >= perLine) l = l.substring(0, perLine - 1);
        l += "~";
      }
    }
    return n;
  }

  // Názov skladby: veľkým písmom (2 riadky), ak sa zmestí, inak malým (4 riadky)
  void drawTitle(const char* title) {
    if (bigMode) return;                  // veľké písmo: bez názvu skladby
    const int y = HEADER_H + 88, h = 64;
    tft.fillRect(0, y, W, h, C_BG);
    String t = toLcd(title);
    t.trim();
    if (!t.length()) return;
    String lines[4];
    int per2 = (W - 20) / 12;
    if ((int)t.length() <= per2 * 2 && wrap(t, per2, lines, 3) <= 2) {
      int n = wrap(t, per2, lines, 2);
      tft.setTextSize(2);
      tft.setTextColor(C_TEXT, C_BG);
      for (int i = 0; i < n; i++) { tft.setCursor(10, y + 6 + i * 22); tft.print(lines[i]); }
    } else {
      int n = wrap(t, (W - 20) / 6, lines, 4);
      tft.setTextSize(1);
      tft.setTextColor(C_TEXT, C_BG);
      for (int i = 0; i < n; i++) { tft.setCursor(10, y + 6 + i * 14); tft.print(lines[i]); }
    }
  }

  void drawState(bool playing) {
    if (bigMode && view == View::Playing) { bigState(playing); return; }
    int y = HEADER_H + 64;
    tft.fillRect(0, y, W, 18, C_BG);
    tft.setTextSize(1);
    tft.setTextColor(playing ? C_OK : C_DIM, C_BG);
    tft.setCursor(10, y + 4);
    if (powerOff) {
      tft.setTextColor(C_ACCENT, C_BG);
      tft.print(LcdFont::tr(L("VYPNUTÉ (otoč >)", "VYPNUTO (otoč >)", "OFF (turn >)")));
    } else {
      tft.print(LcdFont::tr(playing ? L("> HRÁ", "> HRAJE", "> PLAYING") : L("|| ZASTAVENÉ", "|| ZASTAVENO", "|| STOPPED")));
    }
    if (address.length()) {             // adresa webovej stránky vpravo
      tft.setTextColor(C_DIM, C_BG);
      tft.setCursor(W - 10 - (int)address.length() * 6, y + 4);
      tft.print(address);
    }
  }

  // ---------- Veľké písmo a kontrast (v11.14) ----------
  const uint16_t B_YEL = 0xFFE0;          // žltá na čiernej – najlepšie čitateľná
  const int B_CLOCK_Y = 4, B_DATE_Y = 62, B_ST_Y = 96, B_STATE_Y = 158, B_VOL_Y = 192;

  void bigClock() {
    if (bigClockShown == knownClock) return;
    bigClockShown = knownClock;
    tft.fillRect(0, B_CLOCK_Y, W, 50, C_BG);
    Gfx::printCentered(tft, W / 2, B_CLOCK_Y + 2, 6, C_TEXT, knownClock.c_str());
  }

  void bigDate() {
    String key = knownDate + (wData.valid ? String((int)lroundf(wData.temp)) : String("-"));
    if (bigDateShown == key) return;
    bigDateShown = key;
    tft.fillRect(0, B_DATE_Y - 2, W, 22, C_BG);
    String d = toLcd(knownDate.c_str());     // „Sobota 5.12.2026“ -> bez roka
    int dot = d.lastIndexOf('.');
    if (dot > 0 && dot >= (int)d.length() - 5) d = d.substring(0, dot + 1);
    int maxCh = wData.valid ? 12 : 19;
    if ((int)d.length() > maxCh) {           // dlhý deň: skratka
      int sp = d.indexOf(' ');
      if (sp > 2) d = d.substring(0, 2) + d.substring(sp);
    }
    Gfx::printAt(tft, 8, B_DATE_Y, 2, 0xC618, d.c_str());
    if (wData.valid) {
      int t = (int)lroundf(wData.temp);
      int tw = WeatherScreen::printTemp(tft, 0, B_DATE_Y, 2, t, B_YEL, false);
      WeatherScreen::printTemp(tft, W - 8 - tw, B_DATE_Y, 2, t, B_YEL);
    }
  }

  void bigState(bool playing) {
    tft.fillRect(0, B_STATE_Y - 2, W, 22, C_BG);
    const char* t;
    uint16_t c;
    if (powerOff)     { t = L("VYPNUTÉ", "VYPNUTO", "OFF");        c = C_ACCENT; }
    else if (playing) { t = L("HRÁ", "HRAJE", "PLAYING");         c = C_OK; }
    else              { t = L("ZASTAVENÉ", "ZASTAVENO", "STOPPED"); c = 0xC618; }
    Gfx::printAt(tft, 8, B_STATE_Y, 2, c, LcdFont::tr(t));
    if (sleepMin >= 0) {
      char b[12];
      snprintf(b, sizeof(b), "Zz %d'", sleepMin);
      Gfx::printRight(tft, W - 8, B_STATE_Y, 2, C_ACCENT, b);
    }
  }

  void bigVolume(uint8_t vol) {
    tft.fillRect(0, B_VOL_Y - 4, W, H - B_VOL_Y + 4, C_BG);
    if (powerOff) {
      Gfx::printCentered(tft, W / 2, B_VOL_Y + 6, 2, C_ACCENT,
                         LcdFont::tr(L("otoč doprava", "otoč doprava", "turn right")));
      return;
    }
    char b[4];
    snprintf(b, sizeof(b), "%u", vol);
    Gfx::printAt(tft, 8, B_VOL_Y + 4, 3, C_TEXT, b);
    int x = 58, w = W - x - 8, h = 34;
    tft.drawRect(x, B_VOL_Y, w, h, C_TEXT);
    tft.drawRect(x + 1, B_VOL_Y + 1, w - 2, h - 2, C_TEXT);
    int fill = (w - 8) * vol / VOLUME_MAX;
    if (fill > 0) tft.fillRect(x + 4, B_VOL_Y + 4, fill, h - 8, B_YEL);
  }

  void bigPlaying(const char* stationUtf8, bool playing, uint8_t volume) {
    tft.fillScreen(C_BG);
    bigClockShown = bigDateShown = "";
    bigClock();
    bigDate();
    tft.fillRect(8, B_ST_Y - 8, W - 16, 2, 0x4208);
    String st = toLcd(stationUtf8);
    st.trim();
    String lines[2];
    uint8_t sz = 3;
    int n = wrap(st, (W - 16) / 18, lines, 2);
    if (n == 2 && lines[1].endsWith("~")) { sz = 2; n = wrap(st, (W - 16) / 12, lines, 2); }
    if (n == 1) {                           // jeden riadok – pokojne aj väčšie
      if ((int)lines[0].length() * 24 <= W - 16) sz = 4;
      Gfx::printCentered(tft, W / 2, B_ST_Y + (sz == 4 ? 12 : 16), sz, B_YEL, lines[0].c_str());
    } else {
      for (int i = 0; i < n; i++)
        Gfx::printCentered(tft, W / 2, B_ST_Y + 2 + i * (sz == 3 ? 28 : 22), sz, B_YEL, lines[i].c_str());
    }
    bigState(playing);
    bigVolume(volume);
    shownVol = volume;
  }

  void drawNightLight() {
    tft.fillScreen(nlColor);
    bigClockShown = "";
  }
  void nightLightClock() {
    if (bigClockShown == knownClock) return;
    bigClockShown = knownClock;
    tft.fillRect(0, H / 2 - 32, W, 64, nlColor);
    Gfx::printCentered(tft, W / 2, H / 2 - 28, 7, 0x0000, knownClock.c_str());
  }
}

namespace {
  // čas, dátum a počasie pre šetrič / nočné hodiny
  void buildSaverInfo() {
    SaverScreen::Info& in = sInfo;
    in.timeOk = Clock::valid();
    if (in.timeOk) {
      time_t now = time(nullptr);
      struct tm lt;
      localtime_r(&now, &lt);
      in.hh = lt.tm_hour; in.mm = lt.tm_min; in.ss = lt.tm_sec;
      String ds = toLcd(Clock::dateStr());     // "Štvrtok 3.12.2026" -> prevedené raz
      int sp = ds.indexOf(' ');
      sWeekday = sp > 0 ? ds.substring(0, sp) : ds;
      String d = sp > 0 ? ds.substring(sp + 1) : String("");
      int dot2 = d.indexOf('.', d.indexOf('.') + 1);   // bez roka: "3.12."
      sDate = dot2 > 0 ? d.substring(0, dot2 + 1) : d;
      static uint32_t moonMs = 0;
      if (!moonMs || millis() - moonMs > 600000) {      // fáza Mesiaca stačí raz za 10 min
        moonMs = millis();
        in.moonElong = Astro::moon(now).elong;
      }
    } else {
      sWeekday = "";
      sDate = "";
    }
    in.weekday = sWeekday.c_str();
    in.date = sDate.c_str();
    in.hasTemp = wData.valid;
    in.temp = wData.valid ? (int)lroundf(wData.temp) : 0;
    in.wcode = wData.code;
    in.isDay = wData.isDay;
    int lvl = SaverScreen::snowLevel(wData.code);
    in.snow = lvl ? lvl : 2;
  }

  void pushSaver(GFXcanvas16& b, int y0, int rows) {
    tft.drawRGBBitmap(0, y0, b.getBuffer() + y0 * b.width(), b.width(), rows);
  }
}

namespace SaverScreen { extern void (*push)(GFXcanvas16& buf, int y0, int rows); }

namespace UI {

void begin() {
  tft.shadowBegin();             // kópia obrazu pre náhľad na webe (v11.15)
  pinMode(PIN_TFT_BL, OUTPUT);
  setBacklight(0);

  SPI.begin(PIN_TFT_SCLK, -1, PIN_TFT_MOSI, PIN_TFT_CS);
  tft.init(TFT_WIDTH, TFT_HEIGHT, TFT_SPI_MODE);
  tft.setSPISpeed(TFT_SPI_FREQ);
  tft.setRotation(TFT_ROTATION);
  tft.fillScreen(C_BG);
  W = tft.width();
  H = tft.height();
  rows = (H - HEADER_H - 8) / ROW_H;

  auto mk = [](int w, int h) -> LcdText<GFXcanvas16>* {
    auto* c = new LcdText<GFXcanvas16>(w, h);
    if (!c->getBuffer()) { delete c; c = nullptr; }          // málo pamäte
    return c;
  };
  sprite  = mk(WeatherScreen::ICON_W, WeatherScreen::ICON_H);
  radar   = mk(AircraftScreen::RADAR, AircraftScreen::RADAR);
  moonSpr = mk(SpaceScreen::MOON, SpaceScreen::MOON);
  skySpr  = mk(SpaceScreen::SKY, SpaceScreen::SKY);
  pageSpr = mk(CalendarScreen::PAGE_W, CalendarScreen::PAGE_H);

  setBacklight(255);
}

static uint8_t blLevel = 0;
void setBacklight(uint8_t level) { blLevel = level; analogWrite(PIN_TFT_BL, level); }
uint8_t backlight() { return blLevel; }

const uint16_t* shadow(int& w, int& h, uint32_t& gen) {
  w = min(W, (int)tft.FB_W);
  h = min(H, (int)tft.FB_H);
  gen = tft.shadowGen();
  return tft.shadow();
}

void setRotation(uint8_t r) {
  tft.setRotation(r & 3);
  W = tft.width();
  H = tft.height();
  rows = (H - HEADER_H - 8) / ROW_H;
  listTop = 0;
  tft.fillScreen(C_BG);
}

static bool   updShown = false;         // obrazovka aktualizácie je nakreslená
static int    updPct = -1;
static String updL1, updL2;

void showUpdate(const char* line1, const char* line2, int pct) {
  BootScreen::end();
  const int bx = 14, by = 128, bw = W - 28, bh = 22;
  if (view != View::Other || !updShown) {
    view = View::Other;
    updShown = true;
    tft.fillScreen(C_BG);
    drawHeader(L("AKTUALIZÁCIA", "AKTUALIZACE", "UPDATE"));
    updPct = -1;
    updL1 = updL2 = "\x01";
  }
  if (updL1 != line1 || updL2 != line2) {
    updL1 = line1;
    updL2 = line2;
    tft.fillRect(0, HEADER_H + 1, W, (pct < 0 ? H : by - 2) - HEADER_H - 1, C_BG);
    if (pct < 0) updPct = -1;            // pruh je zmazaný
    tft.setTextSize(2);
    tft.setTextColor(pct < 0 && (strcmp(line1, "Chyba") == 0 || strcmp(line1, "Error") == 0) ? 0xF9A6 : C_TEXT);
    tft.setCursor(10, 56);
    tft.print(fit(line1, (W - 20) / 12));
    tft.setTextColor(pct < 0 ? C_TEXT : C_DIM);
    // druhý riadok (napr. popis chyby) zalom po slovách, max. 5 riadkov
    String t = toLcd(line2);
    const int maxC = (W - 20) / 12;
    int y = 86;
    for (int ln = 0; ln < 5 && t.length(); ln++, y += 22) {
      int cut = t.length();
      if (cut > maxC) {
        cut = t.lastIndexOf(' ', maxC);
        if (cut <= 0) cut = maxC;
      }
      tft.setCursor(10, y);
      tft.print(t.substring(0, cut));
      t = t.substring(cut);
      t.trim();
    }
  }
  if (pct < 0) {                         // bez pruhu (chyba / reštart)
    updPct = -2;
    return;
  }
  pct = constrain(pct, 0, 100);
  if (updPct < 0) {                      // rámik pruhu
    tft.fillRect(0, by - 2, W, H - by + 2, C_BG);
    tft.drawRoundRect(bx, by, bw, bh, 5, C_DIM);
    updPct = 0;
  }
  if (pct < updPct) {                    // nové nahrávanie – vyprázdni pruh
    tft.fillRect(bx + 2, by + 2, bw - 4, bh - 4, C_BG);
  }
  int fillW = (bw - 4) * pct / 100;
  if (fillW > 0) tft.fillRect(bx + 2, by + 2, fillW, bh - 4, pct >= 100 ? C_OK : C_ACCENT);
  updPct = pct;
  char t[8];
  snprintf(t, sizeof(t), "%d %%", pct);
  tft.fillRect(0, by + bh + 10, W, 32, C_BG);
  tft.setTextSize(4);
  tft.setTextColor(pct >= 100 ? C_OK : C_ACCENT);
  tft.setCursor((W - (int)strlen(t) * 24) / 2, by + bh + 12);
  tft.print(t);
  tft.setTextSize(1);
  tft.setTextColor(C_DIM);
  tft.setCursor(10, H - 14);
  tft.print(LcdFont::tr(L("Nevypínaj rádio, kým nie je hotovo.", "Nevypínej rádio, dokud není hotovo.", "Do not switch off until done.")));
}

void bootBegin() {
  view = View::Other;
  BootScreen::begin(tft);
}
void bootStep(const char* textUtf8, int pct) { BootScreen::step(textUtf8, pct); }
void bootEnd(uint32_t holdMs) { BootScreen::end(holdMs); }

void showMessage(const char* line1, const char* line2) {
  BootScreen::end();                     // bootovacia animácia už nesmie kresliť
  view = View::Other;
  updShown = false;
  tft.fillScreen(C_BG);
  drawHeader(L("RÁDIO", "RÁDIO", "RADIO"));
  tft.setTextSize(2);
  tft.setTextColor(C_TEXT);
  tft.setCursor(10, H / 2 - 20);
  tft.print(fit(line1, (W - 20) / 12));
  tft.setTextColor(C_DIM);
  tft.setCursor(10, H / 2 + 6);
  tft.print(fit(line2, (W - 20) / 12));
}

void showList(int selected, int playing) {
  view = View::List;
  tft.fillScreen(C_BG);
  drawHeader(L("STANICE", "STANICE", "STATIONS"));
  if (selected < listTop) listTop = selected;
  if (selected >= listTop + rows) listTop = selected - rows + 1;
  int total = Stations::count();
  for (int i = listTop; i < min(total, listTop + rows); i++)
    drawRow(i, i == selected, i == playing);
  drawScrollbar();
  lastSel = selected;
  lastPlay = playing;
  paintClock();
}

void updateList(int selected, int playing) {
  int oldTop = listTop;
  if (selected < listTop) listTop = selected;
  if (selected >= listTop + rows) listTop = selected - rows + 1;

  if (listTop != oldTop) {          // posun – prekresli všetky riadky
    int total = Stations::count();
    tft.fillRect(0, HEADER_H, W, H - HEADER_H, C_BG);
    for (int i = listTop; i < min(total, listTop + rows); i++)
      drawRow(i, i == selected, i == playing);
    drawScrollbar();
  } else {
    if (lastSel != selected) {
      drawRow(lastSel, false, lastSel == playing);
      drawRow(selected, true, selected == playing);
    }
    if (lastPlay != playing) {
      drawRow(lastPlay, lastPlay == selected, false);
      drawRow(playing, playing == selected, true);
    }
  }
  lastSel = selected;
  lastPlay = playing;
}

void showPlaying(const char* stationUtf8, int index, int total,
                 const char* title, uint8_t volume, bool playing) {
  if (bigMode) {                          // režim pre seniorov: veľké písmo (v11.14)
    view = View::Playing;
    lastPlaying = playing;
    playIdx = index;
    playTotal = total;
    bigPlaying(stationUtf8, playing, volume);
    return;
  }
  String stationAscii = toLcd(stationUtf8);
  const char* station = stationAscii.c_str();
  view = View::Playing;
  lastPlaying = playing;
  tft.fillScreen(C_BG);
  drawHeader("");
  drawBadge();

  playIdx = index;
  playTotal = total;
  infoPhase = 0;                          // najprv číslo stanice
  infoSince = millis();
  drawInfoLine(true);

  // Názov stanice: veľké písmo, ak sa zmestí, inak menšie na 2 riadky
  tft.setTextColor(C_ACCENT);
  int len = strlen(station);
  if (len * 18 <= W - 20) {
    tft.setTextSize(3);
    tft.setCursor(10, HEADER_H + 30);
    tft.print(station);
  } else {
    int per = (W - 20) / 12;            // znakov na riadok pri veľkosti 2
    String s(station), l1 = s, l2 = "";
    if (len > per) {                     // zalom na poslednej medzere
      int cut = s.lastIndexOf(' ', per);
      if (cut <= 0) cut = per;
      l1 = s.substring(0, cut);
      l2 = s.substring(cut);
      l2.trim();
    }
    tft.setTextSize(2);
    tft.setCursor(10, HEADER_H + 26);
    tft.print(l1);
    if (l2.length()) {
      tft.setCursor(10, HEADER_H + 46);
      if ((int)l2.length() > per) l2 = l2.substring(0, per - 1) + "~";   // už prevedené
      tft.print(l2);
    }
  }

  drawState(playing);
  drawTitle(title);
  drawVolume(volume);
  paintClock();
}

void updateVolume(uint8_t v)        { if (view == View::Playing) drawVolume(v); }

void updateSleep(int minutes) {
  if (minutes == sleepMin) return;
  sleepMin = minutes;
  if (view == View::Playing) drawVolume(shownVol);
}

void setPowerOff(bool off) {
  powerOff = off;
  if (view == View::Playing) { drawState(lastPlaying); drawVolume(shownVol); }
}

// Okno "Vypínam..." s pruhom cez obrazovku Práve hrá (zruší ho prekreslenie obrazovky)
void showPowerOff(int pct) {
  if (view != View::Playing) return;
  static int shown = -1;
  const int bw = W - 40, bh = 74, bx = 20, by = (H - bh) / 2;
  pct = constrain(pct, 0, 100);
  if (pct < shown || shown < 0 || pct == 0) {     // nové okno
    tft.fillRoundRect(bx, by, bw, bh, 8, C_HEADER);
    tft.drawRoundRect(bx, by, bw, bh, 8, C_ACCENT);
    Gfx::printCentered(tft, W / 2, by + 10, 2, C_TEXT, LcdFont::tr(L("Vypínam...", "Vypínám...", "Turning off...")));
    Gfx::printCentered(tft, W / 2, by + bh - 14, 1, C_DIM,
                       LcdFont::tr(L("otoč doprava = nechaj hrať", "otoč doprava = nech hrát", "turn right = keep playing")));
    tft.drawRect(bx + 12, by + 32, bw - 24, 14, C_DIM);
  }
  shown = pct >= 100 ? -1 : pct;
  int fw = (bw - 28) * pct / 100;
  if (fw > 0) tft.fillRect(bx + 14, by + 34, fw, 10, C_ACCENT);
}

void showNotice(const char* title, const char* textUtf8) {
  if (view != View::Playing) return;
  const int bw = W - 24, bh = 74, bx = 12, by = (H - bh) / 2;
  tft.fillRoundRect(bx, by, bw, bh, 8, C_HEADER);
  tft.drawRoundRect(bx, by, bw, bh, 8, C_ACCENT);
  Gfx::printCentered(tft, W / 2, by + 12, 1, C_DIM, LcdFont::tr(title));
  Gfx::printCentered(tft, W / 2, by + 34, 2, C_TEXT, fit(textUtf8, (bw - 12) / 12).c_str());
}

// ---------------- Menu (dlhé stlačenie na "Práve hrá") ----------------
static const char* const* menuItems = nullptr;
static int menuN = 0, menuSel = 0, menuTop = 0, menuRows = 0;
static const int MENU_ROW = 26;

static void drawMenuRow(int i) {
  if (i < menuTop || i >= menuTop + menuRows) return;
  int y = HEADER_H + 6 + (i - menuTop) * MENU_ROW;
  bool sel = i == menuSel;
  uint16_t bg = sel ? C_SEL_BG : C_BG;
  tft.fillRect(0, y, W, MENU_ROW, bg);
  if (sel) tft.fillRect(0, y, 4, MENU_ROW, C_ACCENT);
  tft.setTextSize(2);
  tft.setTextColor(sel ? C_TEXT : C_DIM, bg);
  tft.setCursor(12, y + 5);
  tft.print(fit(menuItems[i], (W - 26) / 12));
}

// Šípky vpravo: v menu je viac položiek, než sa zmestí (v11.12)
static void drawMenuArrows() {
  if (menuN <= menuRows) return;
  int x = W - 9, yTop = HEADER_H + 8, yBot = HEADER_H + 6 + menuRows * MENU_ROW - 8;
  uint16_t up = menuTop > 0 ? C_ACCENT : C_BG, dn = menuTop + menuRows < menuN ? C_ACCENT : C_BG;
  tft.fillTriangle(x, yTop, x - 4, yTop + 5, x + 4, yTop + 5, up);
  tft.fillTriangle(x, yBot + 5, x - 4, yBot, x + 4, yBot, dn);
}

static void drawMenuAll() {
  tft.fillRect(0, HEADER_H, W, H - HEADER_H, C_BG);
  for (int i = menuTop; i < menuTop + menuRows && i < menuN; i++) drawMenuRow(i);
  drawMenuArrows();
}

void showMenu(const char* title, const char* const* items, int n, int sel) {
  view = View::Menu;
  menuItems = items;
  menuN = n;
  menuSel = sel;
  menuRows = min(n, (H - HEADER_H - 6) / MENU_ROW);
  menuTop = constrain(sel - menuRows + 1, 0, max(0, n - menuRows));
  tft.fillScreen(C_BG);
  drawHeader(title);
  drawMenuAll();
  paintClock();
}

void menuSelect(int sel) {
  if (view != View::Menu || sel == menuSel || sel < 0 || sel >= menuN) return;
  int old = menuSel;
  menuSel = sel;
  if (sel < menuTop || sel >= menuTop + menuRows) {     // posuň zoznam
    menuTop = sel < menuTop ? sel : sel - menuRows + 1;
    drawMenuAll();
    return;
  }
  drawMenuRow(old);
  drawMenuRow(sel);
  drawMenuArrows();
}

// ---------------- QR kód (v11.12) ----------------
void showQr(const char* title, const char* text, const char* line1Utf8, const char* line2Utf8) {
  BootScreen::end();
  view = View::Qr;
  updShown = false;
  tft.fillScreen(C_BG);
  drawHeader(title);
  paintClock();

  static uint8_t qr[qrcodegen_BUFFER_LEN_FOR_VERSION(10)];
  static uint8_t tmp[qrcodegen_BUFFER_LEN_FOR_VERSION(10)];
  bool ok = qrcodegen_encodeText(text, tmp, qr, qrcodegen_Ecc_MEDIUM, 1, 10,
                                 qrcodegen_Mask_AUTO, true);
  const int textH = (line2Utf8 && *line2Utf8) ? 34 : 22;    // miesto na text pod kódom
  const int top = HEADER_H + 4, avail = min(W - 8, H - top - textH);
  int qrBottom = top;
  if (ok) {
    int n = qrcodegen_getSize(qr);
    int quiet = 2;                                           // biely okraj (moduly)
    int scale = avail / (n + 2 * quiet);
    if (scale < 1) scale = 1;
    int px = (n + 2 * quiet) * scale;
    int x0 = (W - px) / 2, y0 = top + (avail - px) / 2;
    tft.fillRect(x0, y0, px, px, 0xFFFF);
    for (int y = 0; y < n; y++)
      for (int x = 0; x < n; x++)
        if (qrcodegen_getModule(qr, x, y))
          tft.fillRect(x0 + (x + quiet) * scale, y0 + (y + quiet) * scale, scale, scale, 0x0000);
    qrBottom = y0 + px;
  } else {
    Gfx::printCentered(tft, W / 2, top + avail / 2, 2, C_DIM, "QR ?");
    qrBottom = top + avail;
  }
  int y = qrBottom + 4;
  if (line1Utf8 && *line1Utf8) {
    String l1 = toLcd(line1Utf8);
    uint8_t sz = Gfx::textW(l1.c_str(), 2) <= W - 8 ? 2 : 1;
    if (sz == 1 && Gfx::textW(l1.c_str(), 1) > W - 4) l1 = fit(line1Utf8, (W - 4) / 6);
    Gfx::printCentered(tft, W / 2, y + (sz == 1 ? 4 : 0), sz, C_TEXT, l1.c_str());
    y += 18;
  }
  if (line2Utf8 && *line2Utf8)
    Gfx::printCentered(tft, W / 2, y, 1, C_DIM, fit(line2Utf8, (W - 4) / 6).c_str());
}

void updateTitle(const char* title) { if (view == View::Playing) drawTitle(title); }
void updateState(bool playing) {
  lastPlaying = playing;
  if (view == View::Playing) drawState(playing);
}

void setWeather(const Weather::Data& d, const char* placeUtf8) {
  wData = d;
  wPlace = placeUtf8;                    // fit() ho prevedie pre displej (len raz!)
  if (view == View::Playing) drawBadge();
  if (view == View::Aircraft) drawAircraftInfo();   // názov miesta
  if (view == View::Weather) showWeather();
}

void showWeather() {
  view = View::Weather;
  tft.fillScreen(C_BG);
  drawHeader(L("POČASIE", "POČASÍ", "WEATHER"));
  String desc = toLcd(Weather::describe(wData.code));
  WeatherScreen::drawStatic(tft, W, HEADER_H, wData, fit(wPlace.c_str(), W / 6 - 2).c_str(),
                            desc.c_str(), C_BG);
#if ROOM_SENSOR
  if (roomData.valid) WeatherScreen::drawRoom(tft, W, HEADER_H, wData, roomData, C_BG);
#endif
  paintClock();
  lastFrame = 0;
  animateWeather();
}

#if ROOM_SENSOR
void setRoom(const RoomSensor::Data& d) {
  bool layout = d.valid != roomData.valid;       // riadok "Doma" pribudol alebo zmizol
  roomData = d;
  if (view != View::Weather) return;
  if (layout) showWeather();
  else if (d.valid) WeatherScreen::drawRoom(tft, W, HEADER_H, wData, roomData, C_BG);
}
#endif

void animateWeather() {
  if (view != View::Weather || !sprite) return;
  uint32_t now = millis();
  if (lastFrame && now - lastFrame < 1000 / WEATHER_FPS) return;
  lastFrame = now;
  WeatherScreen::drawIconFrame(*sprite, wData, now, C_BG);
  tft.drawRGBBitmap(WeatherScreen::ICON_X, WeatherScreen::iconY(HEADER_H),
                    sprite->getBuffer(), sprite->width(), sprite->height());
}

void setAircraft(const Aircraft::Data& d) {
  aData = d;
  int found = -1;                       // nájdi naposledy vybrané lietadlo
  for (int i = 0; i < aData.count && airSelHex[0]; i++)
    if (!strcmp(aData.p[i].hex, airSelHex)) { found = i; break; }
  airSel = found >= 0 ? found : 0;
  if (airSel < aData.count) strlcpy(airSelHex, aData.p[airSel].hex, sizeof(airSelHex));
  if (view == View::Aircraft) drawAircraftInfo();
}

void showAircraft() {
  view = View::Aircraft;
  tft.fillScreen(C_BG);
  drawHeader(L("LIETADLÁ", "LETADLA", "AIRCRAFT"));
  airFirst = 0;
  airSel = 0;                           // začni najbližším
  if (aData.count) strlcpy(airSelHex, aData.p[0].hex, sizeof(airSelHex));
  drawAircraftInfo();
  paintClock();
  lastRadar = 0;
  animateAircraft();
}

void aircraftSelect(int delta) {
  if (view != View::Aircraft || aData.count == 0) return;
  int n = aData.count;
  airSel = ((airSel + delta) % n + n) % n;   // dokola
  strlcpy(airSelHex, aData.p[airSel].hex, sizeof(airSelHex));
  drawAircraftInfo();
  lastRadar = 0;
  animateAircraft();
}

void animateAircraft() {
  if (view != View::Aircraft || !radar) return;
  uint32_t now = millis();
  if (lastRadar && now - lastRadar < 1000 / AIR_FPS) return;
  lastRadar = now;
  AircraftScreen::drawRadar(*radar, aData, airSel, now, Aircraft::radiusKm(), C_BG);
  tft.drawRGBBitmap(0, AircraftScreen::radarY(HEADER_H), radar->getBuffer(),
                    radar->width(), radar->height());
}

void setAddress(const char* ip) {
  address = ip;
  if (view == View::Playing) drawState(lastPlaying);
}

static void tickIssAlert();

void updateClock(const char* hhmm, const char* date) {
  knownClock = hhmm;
  knownDate = date;
  paintClock();
  drawInfoLine(false);
  tickIssAlert();
  tickSpace();
  tickCalendar();
  if (view == View::NightLight) nightLightClock();
  if (view == View::Saver || view == View::Night) {
    buildSaverInfo();
    if (view == View::Night) SaverScreen::nightTick(tft, sInfo);
  }
}

void showEncoderTest(bool clk, bool dt, bool sw, long raw, long clicks, const char* last) {
  static bool first = true;
  view = View::Other;
  if (first) {
    tft.fillScreen(C_BG);
    drawHeader("TEST ENKODÉRA");
    first = false;
  }
  tft.setTextSize(2);
  int y = HEADER_H + 12;
  auto line = [&](const char* label, const String& val, uint16_t col) {
    tft.setTextColor(C_DIM, C_BG);
    tft.setCursor(10, y); tft.print(LcdFont::tr(label));
    tft.fillRect(110, y, W - 110, 16, C_BG);
    tft.setTextColor(col, C_BG);
    tft.setCursor(110, y); tft.print(LcdFont::tr(val.c_str()));
    y += 26;
  };
  line("CLK", clk ? "1" : "0", clk ? C_OK : C_ACCENT);
  line("DT",  dt  ? "1" : "0", dt  ? C_OK : C_ACCENT);
  line("SW",  sw  ? "1 (pustené)" : "0 (stlač.)", sw ? C_OK : C_ACCENT);
  line("kroky", String(raw), C_TEXT);
  line("cvaky", String(clicks), C_TEXT);
  line("tlač.", String(last), C_TEXT);
}

void updateWifi(int rssi, bool conn) {
  if (view == View::Saver || view == View::Night || view == View::NightLight ||
      (view == View::Playing && bigMode)) { lastConn = -1; return; }   // bez hlavičky
  int bucket = rssi / 10;
  if ((int)conn == lastConn && bucket == lastRssi) return;
  lastConn = conn;
  lastRssi = bucket;
  drawWifiIcon(rssi, conn);
}


// ---------------- Upozornenie na prelet ISS (od verzie 10) ----------------
static IssCalc::Pass     aPass;
static SpaceScreen::View aView;
static LcdText<GFXcanvas16>* aSky = nullptr;   // väčšia obloha (PSRAM)
static uint32_t aShownMs = 0, aLastSky = 0, aLastBlink = 0;
static bool     aBlink = false;
static String   aKey;
static const int A_SKY = 100;

// Text so znakom stupňa: písmo "°" nemá – nakreslí sa krúžok (v texte ako '~')
static void printDeg(int x, int y, uint8_t sz, uint16_t c, const char* utf8, bool center) {
  String t(utf8);
  t.replace("°", "~");
  const char* s = LcdFont::tr(t.c_str());
  if (center) x -= Gfx::textW(s, sz) / 2;
  tft.setTextWrap(false);
  tft.setTextSize(sz);
  tft.setTextColor(c);
  for (const char* q = s; *q; q++) {
    if (*q == '~') {
      tft.drawCircle(x + 2 * sz, y + 2 * sz, sz + 1, c);
    } else {
      tft.setCursor(x, y);
      tft.write((uint8_t)*q);
    }
    x += 6 * sz;
  }
}

static void alertTop(bool force) {
  time_t now = time(nullptr);
  long left = (long)(aPass.aos - now);
  bool live = now >= aPass.aos && now <= aPass.los;
  aView.now = now;
  aView.live = live && Iss::look(now, aView.look) && aView.look.el > -1;
  char big[16], sub[40];
  uint16_t col = C_ACCENT;
  if (live) {
    strlcpy(big, L("TERAZ!", "TEĎ!", "NOW!"), sizeof(big));
    col = C_OK;
    if (aView.live)
      snprintf(sub, sizeof(sub), L("pozri na %s %d°", "podívej se na %s %d°", "look %s %d°"), SpaceScreen::compass(aView.look.az),
               (int)lround(aView.look.el));
    else strlcpy(sub, L("práve letí", "právě letí", "passing now"), sizeof(sub));
  } else if (left >= 3600) {
    snprintf(big, sizeof(big), "%ld h %02ld", left / 3600, (left % 3600) / 60);
    strlcpy(sub, L("do začiatku preletu", "do začátku přeletu", "until the pass"), sizeof(sub));
  } else {
    if (left < 0) left = 0;
    snprintf(big, sizeof(big), "%ld:%02ld", left / 60, left % 60);
    strlcpy(sub, L("do začiatku preletu", "do začátku přeletu", "until the pass"), sizeof(sub));
  }
  String key = String(big) + sub;
  if (!force && key == aKey) return;
  aKey = key;
  const char* b = LcdFont::tr(big);
  uint8_t sz = strlen(b) > 6 ? 3 : 4;
  tft.fillRect(4, HEADER_H + 6, W - 8, 56, C_BG);
  Gfx::printCentered(tft, W / 2, HEADER_H + 10, sz, col, b);
  printDeg(W / 2, HEADER_H + 46, 2, live ? C_TEXT : C_DIM, sub, true);
}

void showIssAlert(const IssCalc::Pass& p) {
  view = View::IssAlert;
  aPass = p;
  aView = SpaceScreen::View();
  aView.timeOk = true;
  aView.tle = true;
  aView.passCount = 1;
  aView.pass = p;
  if (!aSky) {
    aSky = new LcdText<GFXcanvas16>(A_SKY, A_SKY);
    if (!aSky->getBuffer()) { delete aSky; aSky = nullptr; }
  }
  tft.fillScreen(C_BG);
  drawHeader(L("ISS PRELET", "ISS PŘELET", "ISS PASS"));
  paintClock();
  aKey = "";
  alertTop(true);

  char b[32];
  struct tm lt;
  int y = HEADER_H + 76;
  auto row = [&](const char* label, time_t t, const char* val, uint16_t c) {
    Gfx::printAt(tft, 8, y, 1, C_DIM, LcdFont::tr(label));
    localtime_r(&t, &lt);
    snprintf(b, sizeof(b), "%d:%02d %s", lt.tm_hour, lt.tm_min, val);
    printDeg(8, y + 10, 2, c, b, false);
    y += 32;
  };
  char el[12];
  snprintf(el, sizeof(el), "%d°", (int)lroundf(p.maxEl));
  row(L("začiatok", "začátek", "start"), p.aos, SpaceScreen::compass(p.azAos), C_OK);
  row(L("najvyššie", "nejvýš", "highest"), p.tmax, el, C_TEXT);
  row(L("koniec", "konec", "end"), p.los, SpaceScreen::compass(p.azLos), 0xFB2C);
  Gfx::printCentered(tft, W / 2, H - 22, 1, p.visible ? C_OK : C_DIM,
                     LcdFont::tr(p.visible ? L("bude dobre vidieť – jasná hviezda", "bude dobře vidět – jasná hvězda", "well visible – a bright star")
                                           : L("pravdepodobne nebude vidieť", "pravděpodobně nebude vidět", "probably not visible")));
  Gfx::printCentered(tft, W / 2, H - 10, 1, C_DIM, LcdFont::tr(L("klik = zavrieť", "klik = zavřít", "click = close")));
  aShownMs = millis();
  aLastSky = aLastBlink = 0;
  aBlink = false;
  animateIssAlert();
}

static void tickIssAlert() {
  if (view == View::IssAlert) alertTop(false);
}

void animateIssAlert() {
  if (view != View::IssAlert) return;
  uint32_t now = millis();
  // prvých 15 s bliká okraj
  if (now - aLastBlink >= 400 && (now - aShownMs < 15000 || aBlink)) {
    aLastBlink = now;
    aBlink = !aBlink && now - aShownMs < 15000;
    uint16_t c = aBlink ? C_ACCENT : C_BG;
    for (int i = 0; i < 3; i++) tft.drawRect(i, HEADER_H + i, W - 2 * i, H - HEADER_H - 2 * i, c);
  }
  LcdText<GFXcanvas16>* s = aSky ? aSky : skySpr;
  if (s && (!aLastSky || now - aLastSky >= 1000 / SPACE_FPS)) {
    aLastSky = now;
    static uint32_t lastLook = 0;
    if (aView.live && now - lastLook > 500) {
      lastLook = now;
      Iss::look(time(nullptr), aView.look);
    }
    SpaceScreen::drawSkyFrame(*s, aView, now, C_BG);
    tft.drawRGBBitmap(W - s->width() - 8, HEADER_H + 74, s->getBuffer(), s->width(), s->height());
  }
}

// ---------------- Oznam z webu (v11.7) ----------------
static uint32_t nShownMs = 0, nLastBlink = 0;
static bool     nBlink = false;

void showAnnounce(const char* textUtf8, const char* whenUtf8, uint8_t kind) {
  view = View::Announce;
  bool reminder = kind == 1 || kind == 2;
  tft.fillScreen(C_BG);
  drawHeader(kind == 2 ? L("LIEKY", "LÉKY", "MEDICINE")
           : kind == 1 ? L("PRIPOMIENKA", "PŘIPOMÍNKA", "REMINDER")
           : kind == 3 ? L("KALENDÁR", "KALENDÁŘ", "CALENDAR") : L("OZNAM", "OZNÁMENÍ", "MESSAGE"));
  paintClock();
  if (whenUtf8 && *whenUtf8)
    Gfx::printCentered(tft, W / 2, HEADER_H + 8, 1, C_DIM, LcdFont::tr(whenUtf8));

  // najväčšie písmo, do ktorého sa text zmestí (zalomený po slovách)
  static char lcd[200];
  LcdFont::convert(textUtf8 ? textUtf8 : "", lcd, sizeof(lcd));
  const int top = HEADER_H + 22, bottom = H - 20, avail = bottom - top;
  static char lines[12][40];
  int n = -1;
  uint8_t sz = 4;
  for (; sz >= 1; sz--) {
    int lh = 8 * sz + (sz >= 3 ? 6 : 4);
    int maxL = min(12, (avail + (lh - 8 * sz)) / lh);
    n = Gfx::wrap(lcd, (W - 12) / (6 * sz), lines, maxL);
    if (n > 0) break;
    if (sz == 1) { n = Gfx::wrap(lcd, (W - 12) / 6, lines, maxL); break; }
  }
  if (sz < 1) sz = 1;
  if (n < 0) {                              // ani najmenšie písmo – ukáž, čo sa zmestí
    int lh = 12, maxL = min(12, avail / lh);
    Gfx::wrap(lcd, (W - 12) / 6, lines, maxL);
    n = maxL;
  }
  int lh = 8 * sz + (sz >= 3 ? 6 : 4);
  int y = top + (avail - (n * lh - (lh - 8 * sz))) / 2;
  for (int i = 0; i < n; i++, y += lh)
    Gfx::printCentered(tft, W / 2, y, sz, C_TEXT, lines[i]);

  Gfx::printCentered(tft, W / 2, H - 12, 1, C_DIM,
                     LcdFont::tr(kind == 2
                       ? L("klik = vzal som si, 2x = znova", "klik = vzal jsem si, 2x = znovu",
                           "click = taken, double = repeat")
                       : reminder
                       ? L("klik = potvrdiť, 2x klik = znova", "klik = potvrdit, 2x klik = znovu",
                           "click = confirm, double = repeat")
                       : L("klik = zavrieť, 2x klik = znova", "klik = zavřít, 2x klik = znovu",
                           "click = close, double = repeat")));
  nShownMs = millis();
  nLastBlink = 0;
  nBlink = false;
  animateAnnounce();
}

void animateAnnounce() {
  if (view != View::Announce) return;
  uint32_t now = millis();
  // prvých 20 s bliká okraj
  if (now - nLastBlink >= 450 && (now - nShownMs < 20000 || nBlink)) {
    nLastBlink = now;
    nBlink = !nBlink && now - nShownMs < 20000;
    uint16_t c = nBlink ? C_ACCENT : C_BG;
    for (int i = 0; i < 3; i++) tft.drawRect(i, HEADER_H + i, W - 2 * i, H - HEADER_H - 2 * i, c);
  }
}

// ---------------- Vesmír ----------------
static void buildSky(bool full) {
  SpaceScreen::View& v = sView;
  time_t now = time(nullptr);
  v.now = now;
  v.timeOk = Clock::valid();
  if (!v.timeOk) return;
  double lat = Weather::lat(), lon = Weather::lon();
  if (full || !sBuiltMs || millis() - sBuiltMs > 60000) {          // Slnko a Mesiac raz za minútu
    sBuiltMs = millis();
    v.moon = Astro::moon(now);
    v.nextNew = Astro::nextPhase(now, 0);
    v.nextFull = Astro::nextPhase(now, 2);
    struct tm lt;
    localtime_r(&now, &lt);
    lt.tm_hour = 0; lt.tm_min = 0; lt.tm_sec = 0; lt.tm_isdst = -1;
    time_t a = mktime(&lt);
    lt.tm_mday++; lt.tm_isdst = -1;
    time_t b = mktime(&lt);
    lt.tm_mday++; lt.tm_isdst = -1;
    time_t c = mktime(&lt);
    v.sun = Astro::sunDay(a, b, lat, lon);
    v.sunTomorrow = Astro::sunDay(b, c, lat, lon);
  }
  v.sunEl = Astro::sunElevation(now, lat, lon);

  static Iss::Data d;                    // ~1 kB – nie na zásobníku
  Iss::get(d);
  sIssGen = d.gen;
  v.tle = d.tle;
  v.error = d.error;
  int first = 0;
  while (first < d.count && d.pass[first].los < now) first++;   // už skončené vynechaj
  v.passCount = d.count - first;
  if (sPassSel >= v.passCount) sPassSel = 0;
  v.passIdx = sPassSel;
  if (v.passCount) v.pass = d.pass[first + sPassSel];
  v.live = false;
  if (v.passCount && sPassSel == 0 && now >= v.pass.aos && now <= v.pass.los &&
      Iss::look(now, v.look) && v.look.el > -1)
    v.live = true;
}

static void drawIssText(bool force) {
  const SpaceScreen::View& v = sView;
  String key;
  if (v.live) key = "L" + String((int)lround(v.look.el)) + SpaceScreen::compass(v.look.az) +
                    String((long)(v.pass.los - v.now) / 60) + (v.look.sunlit ? "s" : "t");
  else key = String(v.tle) + String(v.error) + String(v.passCount) + "/" + String(v.passIdx) +
             "/" + String((long)v.pass.aos) + "/" +
             String((long)(v.pass.aos - v.now) / 60);
  if (!force && key == sIssKey) return;
  sIssKey = key;
  SpaceScreen::drawIss(tft, W, H, HEADER_H, v, C_BG);
}

void showSpace() {
  view = View::Space;
  tft.fillScreen(C_BG);
  drawHeader(L("VESMÍR", "VESMÍR", "SPACE"));
  sPassSel = 0;
  buildSky(true);
  SpaceScreen::drawStatic(tft, W, HEADER_H, sView, C_BG);
  drawIssText(true);
  paintClock();
  lastMoonFrame = lastSkyFrame = 0;
  animateSpace();
}

void spaceSelect(int delta) {
  if (view != View::Space || sView.passCount <= 1) return;
  int n = sView.passCount;
  sPassSel = ((sPassSel + delta) % n + n) % n;
  buildSky(false);
  drawIssText(true);
  lastSkyFrame = 0;
}

void tickSpace() {
  if (view != View::Space) return;
  uint32_t old = sBuiltMs, oldGen = sIssGen;
  bool wasOk = sView.timeOk;
  buildSky(false);
  if (sBuiltMs != old || wasOk != sView.timeOk) {     // nové údaje o Slnku a Mesiaci
    tft.fillRect(SpaceScreen::MOON, HEADER_H, W - SpaceScreen::MOON, 102, C_BG);
    SpaceScreen::drawStatic(tft, W, HEADER_H, sView, C_BG);
  }
  drawIssText(sIssGen != oldGen);
}

void animateSpace() {
  if (view != View::Space) return;
  uint32_t now = millis();
  if (moonSpr && (!lastMoonFrame || now - lastMoonFrame >= 1000 / SPACE_FPS)) {
    lastMoonFrame = now;
    SpaceScreen::drawMoonFrame(*moonSpr, sView, now, C_BG);
    tft.drawRGBBitmap(0, SpaceScreen::moonY(HEADER_H), moonSpr->getBuffer(),
                      moonSpr->width(), moonSpr->height());
  }
  if (skySpr && (!lastSkyFrame || now - lastSkyFrame >= 1000 / SPACE_FPS)) {
    lastSkyFrame = now;
    static uint32_t lastLook = 0;
    if (sView.live && now - lastLook > 500) {                // poloha ISS 2x za sekundu
      lastLook = now;
      Iss::look(time(nullptr), sView.look);
    }
    SpaceScreen::drawSkyFrame(*skySpr, sView, now, C_BG);
    tft.drawRGBBitmap(SpaceScreen::skyX(), SpaceScreen::skyY(HEADER_H), skySpr->getBuffer(),
                      skySpr->width(), skySpr->height());
  }
}

// ---------------- Meniny / kalendár ----------------
static void drawCalendarBody() {
  tft.fillRect(0, HEADER_H, W, H - HEADER_H, C_BG);
  if (!Clock::today(calY, calM, calD)) {
    tft.setTextSize(2);
    tft.setTextColor(C_TEXT);
    tft.setCursor(10, H / 2 - 10);
    tft.print(toLcd(L("Čakám na čas...", "Čekám na čas...", "Waiting for time...")));
    return;
  }
  CalendarScreen::drawStatic(tft, W, H, HEADER_H, calY, calM, calD, calOffset, C_BG);
  lastPage = 0;
  animateCalendar();
}

void showCalendar() {
  view = View::Calendar;
  calOffset = 0;
  tft.fillScreen(C_BG);
  drawHeader(Namedays::calendar() == Namedays::CAL_CZ ? L("MENINY", "SVÁTKY", "NAME DAYS") : L("MENINY", "JMENINY", "NAME DAYS"));
  paintClock();
  drawCalendarBody();
}

void calendarScroll(int delta) {
  if (view != View::Calendar) return;
  calOffset = constrain(calOffset + delta, -366, 366);
  drawCalendarBody();
}

void tickCalendar() {
  if (view != View::Calendar) return;
  int y, m, d;
  if (Clock::today(y, m, d) && (y != calY || m != calM || d != calD)) drawCalendarBody();  // polnoc
}

void animateCalendar() {
  if (view != View::Calendar || !pageSpr || !calY) return;
  uint32_t now = millis();
  if (lastPage && now - lastPage < 1000 / CAL_FPS) return;
  lastPage = now;
  CalendarScreen::drawPageFrame(*pageSpr, calY, calM, calD, calOffset, now, C_BG);
  tft.drawRGBBitmap(CalendarScreen::pageX(), CalendarScreen::pageY(HEADER_H), pageSpr->getBuffer(),
                    pageSpr->width(), pageSpr->height());
}

}

// ---------------- Šetrič obrazovky a nočné hodiny (od verzie 8) ----------------
namespace UI {

bool showSaver(uint8_t kind) {
  if (kind < SaverScreen::SNOW || kind > SaverScreen::ANALOG_CLOCK) return false;
  if (!saverBuf) {
    saverBuf = new LcdText<GFXcanvas16>(W, H);
    if (!saverBuf->getBuffer()) {             // málo pamäte
      delete saverBuf;
      saverBuf = nullptr;
      Serial.println("[setric] malo pamate");
      return false;
    }
  }
  SaverScreen::push = pushSaver;
  view = View::Saver;
  buildSaverInfo();
  SaverScreen::start(tft, *saverBuf, (SaverScreen::Kind)kind, sInfo, millis());
  return true;
}

void animateSaver() {
  if (view != View::Saver || !saverBuf) return;
  SaverScreen::frame(tft, *saverBuf, sInfo, millis());
}

void setBig(bool on) { bigMode = on; }
void setNightLight(uint16_t color) { nlColor = color; }

void showNight() {
  if (nlColor) {                          // nočné svetlo (v11.14)
    view = View::NightLight;
    drawNightLight();
    nightLightClock();
    return;
  }
  view = View::Night;
  buildSaverInfo();
  SaverScreen::nightStart(tft, W, H, sInfo);
}

}
