// ============================================================
//  Internetové rádio – ESP32-S3 + ST7789 + KY-040 (+ MAX98357A)
//
//  Ovládanie:
//   Zoznam staníc:  otáčanie = výber, klik = prehrať,
//                   dlhé stlačenie = späť na "Práve hrá"
//   Práve hrá:      otáčanie = hlasitosť, klik = zoznam staníc,
//                   dvojklik = počasie, dlhé stlačenie = MENU
//   Menu:           stop / hrať, uspávanie 15–90 min (otáčanie = výber,
//                   klik = potvrdiť, dlhé stlačenie = späť)
//   Uspávanie:      displej je zhasnutý – otočenie / stlačenie ho zapne
//   Počasie:        dvojklik = lietadlá, klik / otočenie = späť na
//                   "Práve hrá", dlhé stlačenie = stop / play
//   Lietadlá:       otáčanie = výber lietadla, dvojklik = vesmír,
//                   klik = späť na "Práve hrá", dlhé stlačenie = stop / play
//   Vesmír:         otáčanie = ďalší prelet ISS, dvojklik = meniny,
//                   klik = späť, dlhé stlačenie = stop / play
//   Meniny:         otáčanie = listovanie po dňoch, klik / dvojklik = späť,
//                   dlhé stlačenie = stop / play
//   Šetrič / nočné hodiny: prvé otočenie / stlačenie len zobudí displej
//                   (od verzie 8; nastavuje sa na webe: Moje stanice -> Displej)
//   Prelet ISS:     pár minút pred viditeľným preletom ukáže odpočet a smer,
//                   voliteľne hlasová hláška (od verzie 10; web -> Vesmír);
//                   klik / otočenie = zavrieť
//   Oznam z webu (od verzie 11.7): web -> Oznam; gong + hlas + text na displeji,
//                   klik / otočenie = zavrieť, dvojklik = zopakovať
//   QR kód webu (od verzie 11.12): menu -> QR kód webu; otočenie = IP / radio.local,
//                   klik = späť. Po prvom nastavení WiFi sa ukáže sám. Počas
//                   nastavenia WiFi je na displeji QR kód na pripojenie k Radio-Setup.
//   Štatistiky počúvania (od verzie 11.12): web -> Štatistiky
//   Režim pre seniorov (od verzie 11.14): web -> Senior; každá funkcia zvlášť.
//                   Hovoriace hodiny: dvojklik na Práve hrá (aj v noci) povie čas.
//                   Jednoduchý režim: klik = ďalšia stanica. Lieky: klik = vzal som si.
//   Katalóg (od verzie 11.13): menu -> Katalóg -> Žánre / Krajiny -> položka ->
//                   najobľúbenejšie stanice z radio-browser.info; otáčanie = výber,
//                   klik = vyskúšať (hrá, kým ju neuložíš), dlhé stlačenie = späť.
//                   Počas skúšky: dlhé stlačenie = uložiť do mojich staníc,
//                   klik = späť do zoznamu. Žánre a krajiny sa upravujú na webe.
//   Bootovacia obrazovka (od verzie 11.6): ekvalizér, priebeh štartu, autor
//   Plánované prepnutie stanice (od verzie 11.5): web -> Moje stanice ->
//                   Plánované prepnutie; jednorazové alebo v dni v týždni
//   Kdekoľvek:      podržať 5 s = vymazať WiFi a spustiť nastavenie
//
//  Webová stránka (správa staníc): http://radio.local alebo IP
//  adresa zobrazená na obrazovke "Práve hrá".
//  Aktualizácia firmvéru cez WiFi (od verzie 7): web -> záložka Systém,
//  alebo VS Code -> prostredie "esp32s3-wifi" -> Upload.
// ============================================================
#include <Arduino.h>
#include <Preferences.h>
#include "config.h"
#include "encoder.h"
#include "display_ui.h"
#include "stations.h"
#include "wifi_setup.h"
#include "audio_player.h"
#include "clock.h"
#include "web_ui.h"
#include "weather.h"
#include "aircraft.h"
#include "iss.h"
#include "iss_alert.h"
#include "ota.h"
#include "backup.h"
#include "tls_mem.h"
#include "saver_screen.h"
#include <time.h>
#include <vector>
#include "namedays.h"
#include "i18n.h"
#include "schedule.h"
#include "announce.h"
#include "reminder.h"
#include "stats.h"
#include "senior.h"
#include "room_sensor.h"
#include "family_cal.h"
#include "catalog.h"

enum class Screen { List, Playing, Weather, Aircraft, Space, Calendar, Menu, Saver, Night, IssAlert, Announce, Qr, Catalog };

// Čo ukázať po nečinnosti na "Práve hrá" (bity, môže ich byť viac – striedajú sa)
enum IdleBits : uint8_t { IDLE_WEATHER = 1, IDLE_AIRCRAFT = 2, IDLE_SPACE = 4, IDLE_CALENDAR = 8,
                          IDLE_ALL = 15 };

static Screen      screen = Screen::Playing;
static int         cursor = 0;        // vybraná položka v zozname
static int         current = 0;       // aktuálne hrajúca stanica
static bool        playing = false;
static uint8_t     volume = VOLUME_DEFAULT;
static uint8_t     rotation = TFT_ROTATION;
static Preferences prefs;
static uint32_t    lastActivity = 0;
static uint32_t    saveAt = 0;        // odložené uloženie nastavení
static String      lastTitle;
static uint16_t    weatherIdleS = WEATHER_IDLE_S_DEFAULT;  // 0 = nikdy
static uint32_t    weatherGen = 0;
static uint8_t     idleMask = IDLE_MASK_DEFAULT;
static uint32_t    screenSince = 0;
static uint32_t    airGen = 0;
static Aircraft::Data airBuf;          // kópia zoznamu lietadiel (veľká – nie na zásobníku)

// Uspávanie
static uint32_t sleepEnd = 0;          // millis() konca, 0 = vypnuté
static bool     asleep = false;        // displej zhasnutý po uspaní
static bool     sleepStopped = false;  // hudbu zastavilo uspávanie (po zapnutí hrá ďalej)
static int      fadeVol = -1;          // hlasitosť počas stišovania
static void     showSleepCountdown();

// Vypnutie rádia (v11.1): hlasitosť na minimum a ešte ďalej doľava -> "Vypínam..."
// Vypnuté = nehrá, displej ďalej strieda obrazovky. Otočenie doprava = zapnúť.
static bool     radioOff = false;
static uint32_t offStart = 0;          // millis() začiatku odpočtu, 0 = neodpočítava sa
static uint8_t  volRestore = VOLUME_DEFAULT;  // hlasitosť po zapnutí
static uint8_t  startVol = START_VOL_DEFAULT;  // hlasitosť po zapnutí/štarte, START_VOL_LAST = posledná (v11.3)
static uint8_t  volSteady = VOLUME_DEFAULT;   // hlasitosť pred začiatkom otáčania
static uint32_t lastVolMs = 0;
static const uint32_t POWER_OFF_MS = 3000;    // dĺžka odpočtu
static const uint32_t OFF_IDLE_MS = 8000;     // vypnuté: po 8 s striedať obrazovky

// Nočný režim a šetrič (od verzie 8)
static WebUI::Display disp;
static bool     isNight = false;       // práve je noc (počíta sa raz za sekundu)
static bool     dimmed = false;        // v noci stlmené – prvý dotyk len rozsvieti
static uint32_t nightTestUntil = 0;    // ukážka nočných hodín z webu
static uint32_t previewUntil = 0;      // ukážka jasu pri zmene na webe
static uint8_t  previewPct = 0;
static uint8_t  saverKind = 0;
static bool     saverFail = false;     // nebola pamäť na šetrič – neskúšaj stále dookola
static int      blCur = -1;            // aktuálny jas podsvietenia (PWM 0..255)

// Upozornenie na prelet ISS (od verzie 10)
static IssCalc::Pass alertPass;
static bool     alertWasAsleep = false;  // po upozornení displej znova zhasne
static uint32_t alertTestEnd = 0;        // skúška z webu: koniec po 60 s

// Plánované prepnutie stanice (v11.5): oznam na displeji
static uint32_t noticeUntil = 0;

// Oznam z webu (v11.7)
static String   annText, annWhen;
static bool     annWasAsleep = false;    // po zavretí displej znova zhasne
static uint32_t annShownMs = 0;
static const uint32_t ANN_MAX_MS = 30UL * 60 * 1000;   // sám sa zavrie po 30 min
static bool     annIsRem = false;        // na displeji je pripomienka (v11.11)
static uint8_t  annKind = 0;             // 0 oznam, 1 pripomienka, 2 lieky, 3 kalendár (v11.14)

// Režim pre seniorov (v11.14)
static int      lastHourSaid = -1;       // hovoriace hodiny: naposledy ohlásená celá hodina
static bool     medNotice = false;       // po „Vzal som si“ ukáž na chvíľu „Zapísané“
static const Senior::Settings& sen() { return Senior::get(); }
static bool     nightClk() { return disp.nightClock || sen().nl; }   // v noci hodiny / svetlo
static uint8_t  nightBriNow() { return sen().nl ? sen().nlBri : disp.nightBri; }

// QR kód webu (v11.12): 0 = IP adresa, 1 = radio.local
static uint8_t  qrMode = 0;
static const uint32_t QR_MAX_MS = 3UL * 60 * 1000;   // sám sa zavrie po 3 min

// Katalóg (v11.13): skúšobné prehrávanie stanice, ktorá nie je v zozname
static bool     trial = false;           // hrá (alebo je pripravená) stanica z katalógu
static String   trialName, trialUrl;
static bool     catPlay = false;         // "Práve hrá" otvorené z katalógu: klik = späť do zoznamu
static uint32_t catHintUntil = 0;        // okno s nápovedou na "Práve hrá"
static int      catLevel = 0;            // 0 Žánre/Krajiny, 1 položky, 2 sťahuje, 3 stanice, 4 chyba
static bool     catCountry = false;
static int      catSel[4] = { 0, 0, 0, 0 };
static int      catItem = 0;             // vybraný žáner / krajina
static int      catN = 0;                // počet položiek na obrazovke (vrátane Späť)
static uint32_t catLoadMs = 0;
static String   catTitle;
static std::vector<String>      catStr;
static std::vector<const char*> catPtr;

// Pripomienky (v11.11): nepotvrdená sa po čase zopakuje
static uint32_t remNextMs = 0;           // millis() ďalšieho zopakovania, 0 = nie

static void setScreen(Screen s) {
  if (s != Screen::Playing) { catPlay = false; catHintUntil = 0; }
  screen = s;
  screenSince = millis();
  Encoder::setDoubleClick(s != Screen::List && s != Screen::Menu && s != Screen::Qr &&
                          s != Screen::Catalog);   // bez oneskorenia
  // Lietadlá sa sťahujú len keď sú na displeji (pri striedaní obrazoviek
  // aj počas ostatných, aby boli pripravené)
  bool rotating = (idleMask & IDLE_AIRCRAFT) && (idleMask & ~IDLE_AIRCRAFT) &&
                  (s == Screen::Weather || s == Screen::Space || s == Screen::Calendar);
  Aircraft::setActive(s == Screen::Aircraft || rotating);
}

static void showAircraftScreen() {
  setScreen(Screen::Aircraft);
  if (Aircraft::gen() != airGen) {      // najnovšie údaje, ak sú
    Aircraft::get(airBuf);
    airGen = airBuf.gen;
    UI::setAircraft(airBuf);
  }
  UI::showAircraft();
}

static void showWeatherScreen() {
  setScreen(Screen::Weather);
  UI::showWeather();
}

static void showSpaceScreen() {
  setScreen(Screen::Space);
  UI::showSpace();
}

static void showCalendarScreen() {
  setScreen(Screen::Calendar);
  UI::showCalendar();
}

// Testovací režim: drž tlačidlo enkodéra pri zapnutí / resete.
// Zobrazí stavy pinov CLK, DT, SW a počítadlá. Ukončí sa resetom.
static void encoderTestMode() {
  Serial.println("[test] rezim testu enkodera");
  long clicks = 0;
  const char* last = "-";
  String prev;
  while (true) {
    clicks += Encoder::readDelta();
    switch (Encoder::pollButton()) {
      case ButtonEvent::Click:     last = "klik"; break;
      case ButtonEvent::LongPress: last = "dlhé"; break;
      case ButtonEvent::VeryLong:  last = "5 s";  break;
      default: break;
    }
    int clk = digitalRead(PIN_ENC_CLK), dt = digitalRead(PIN_ENC_DT),
        sw = digitalRead(PIN_ENC_SW);
    long raw = Encoder::rawCount();
    char buf[64];
    snprintf(buf, sizeof(buf), "%d%d%d/%ld/%ld/%s", clk, dt, sw, raw, clicks, last);
    String now(buf);
    if (now != prev) {
      prev = now;
      Serial.printf("CLK=%d DT=%d SW=%d kroky=%ld cvaky=%ld tlacidlo=%s\n",
                    clk, dt, sw, raw, clicks, last);
      UI::showEncoderTest(clk, dt, sw, raw, clicks, last);
    }
    delay(2);
  }
}

static void statusCallback(const char* l1, const char* l2) {
  UI::showMessage(l1, l2);
}

// Počas štartu: kroky pripájania WiFi idú na bootovaciu obrazovku (v11.6)
static void bootStatusCallback(const char* l1, const char* l2) {
  if (l2 && l2[0]) UI::bootStep((String(l1) + "  " + l2).c_str(), 45);   // pripojená + IP
  else             UI::bootStep(l1, 20);
}

static void scheduleSave() { saveAt = millis() + 3000; }

static void saveSettings() {
  prefs.putInt("station", current);
  prefs.putUChar("volume", volume);
  prefs.putBool("playing", playing || sleepStopped);
  prefs.putBool("off", radioOff);
  Serial.println("[prefs] ulozene");
}

// Čo práve hrá: uložená stanica alebo skúška z katalógu (v11.13)
static const String& curName() { return trial ? trialName : Stations::get(current).name; }
static const String& curUrl()  { return trial ? trialUrl  : Stations::get(current).url; }

static void showPlayingScreen() {
  setScreen(Screen::Playing);
  lastTitle = AudioPlayer::streamTitle();
  UI::showPlaying(curName().c_str(), trial ? -1 : current, Stations::count(), lastTitle.c_str(),
                  volume, playing);
  showSleepCountdown();
}

static void showListScreen() {
  setScreen(Screen::List);
  cursor = current;
  UI::showList(cursor, playing ? current : -1);
}

// ---------- Uspávanie ----------
static int sleepLeftS() {
  if (!sleepEnd) return -1;
  int32_t ms = (int32_t)(sleepEnd - millis());
  return ms > 0 ? (ms + 999) / 1000 : 0;
}

static void showSleepCountdown() {
  int s = sleepLeftS();
  UI::updateSleep(s < 0 ? -1 : (s + 59) / 60);
}

static void endFade() {                 // vráť skutočnú hlasitosť
  if (fadeVol >= 0) { fadeVol = -1; AudioPlayer::setVolume(volume); }
}

static void setSleep(int minutes) {
  minutes = constrain(minutes, 0, SLEEP_MAX_MIN);
  sleepEnd = minutes ? millis() + minutes * 60000UL : 0;
  if (minutes && !sleepEnd) sleepEnd = 1;
  endFade();
  showSleepCountdown();
  Serial.printf("[sleep] %d min\n", minutes);
}

static void wakeUp() {
  if (!asleep) return;
  asleep = false;                       // jas nastaví backlightLoop()
  Serial.println("[sleep] displej zapnuty");
}

// ---------- Jas, nočný režim, šetrič (od verzie 8) ----------
static int pctToPwm(int p) {            // oko vníma jas nelineárne
  if (p <= 0) return 0;
  int v = (int)lroundf(255.0f * p * p / 10000.0f);
  return v < 1 ? 1 : v > 255 ? 255 : v;
}

static bool nightNowCalc() {
  if (!disp.nightOn || !Clock::valid() || disp.nightFrom == disp.nightTo) return false;
  time_t t = time(nullptr);
  struct tm lt;
  localtime_r(&t, &lt);
  int m = lt.tm_hour * 60 + lt.tm_min;
  return disp.nightFrom < disp.nightTo ? (m >= disp.nightFrom && m < disp.nightTo)
                                       : (m >= disp.nightFrom || m < disp.nightTo);
}

static int targetPwm() {
  if (previewUntil && (int32_t)(previewUntil - millis()) > 0) return pctToPwm(previewPct);
  if (screen == Screen::IssAlert)        // upozornenie: v noci aspoň 40 %
    return pctToPwm(isNight ? max<int>(disp.nightBri, 40) : disp.dayBri);
  if (screen == Screen::Announce)        // oznam: v noci aspoň 60 %
    return pctToPwm(isNight ? max<int>(disp.nightBri, 60) : disp.dayBri);
  if (asleep) return (isNight && nightClk()) ? pctToPwm(nightBriNow()) : 0;
  if (isNight && dimmed) return pctToPwm(nightClk() ? nightBriNow() : disp.nightBri);
  return pctToPwm(disp.dayBri);
}

static void backlightLoop() {           // plynulá zmena jasu
  static uint32_t last = 0;
  int target = targetPwm();
  if (blCur < 0) { blCur = target; UI::setBacklight(blCur); return; }
  if (blCur == target || millis() - last < 12) return;
  last = millis();
  int step = max(1, abs(target - blCur) / 8);
  blCur += target > blCur ? step : -step;
  UI::setBacklight(blCur);
}

static void loadDisplay() {
  disp.dayBri     = prefs.getUChar("dBri", DAY_BRI_DEFAULT);
  disp.nightBri   = prefs.getUChar("nBri", NIGHT_BRI_DEFAULT);
  disp.nightOn    = prefs.getBool("nOn", true);
  disp.nightFrom  = prefs.getUShort("nFrom", NIGHT_FROM_DEFAULT) % 1440;
  disp.nightTo    = prefs.getUShort("nTo", NIGHT_TO_DEFAULT) % 1440;
  disp.nightClock = prefs.getBool("nClk", true);
  disp.saver      = prefs.getUChar("sv", SAVER_DEFAULT) % 5;
  disp.saverMin   = prefs.getUChar("svMin", SAVER_MIN_DEFAULT);
  disp.saverSnow  = prefs.getBool("svSnow", true);
}

// Ktorý šetrič teraz (sneh, keď sneží; pri striedaní každých SAVER_SWITCH_MIN minút iný)
static uint8_t pickSaver() {
  Weather::Data w = Weather::get();
  if (disp.saverSnow && w.valid && SaverScreen::snowLevel(w.code)) return SaverScreen::SNOW;
  if (disp.saver >= 1 && disp.saver <= 3) return disp.saver;
  uint32_t idleMin = (millis() - lastActivity) / 60000UL;
  return 1 + (idleMin / SAVER_SWITCH_MIN) % 3;
}

static void showSaverScreen(uint8_t k) {
  if (!UI::showSaver(k)) { saverFail = true; return; }
  saverKind = k;
  setScreen(Screen::Saver);
  Serial.printf("[setric] %d\n", k);
}

static void showNightScreen() {
  setScreen(Screen::Night);
  UI::showNight();
}

static void goToSleep() {
  sleepEnd = 0;
  if (playing) {
    AudioPlayer::stop();
    playing = false;
    sleepStopped = true;                 // po vypnutí a zapnutí rádio hrá ďalej
  }
  endFade();
  showPlayingScreen();                   // pripravená obrazovka po zobudení
  UI::updateSleep(-1);
  asleep = true;                         // displej zhasne (v noci ostanú stlmené hodiny)
  if (isNight && nightClk()) showNightScreen();
  Serial.println("[sleep] uspane");
}

// volá sa často z loop(): stišovanie na konci a uspanie
static void sleepLoop() {
  if (!sleepEnd) return;
  int32_t ms = (int32_t)(sleepEnd - millis());
  if (ms <= 0) { goToSleep(); return; }
  if (playing && ms < SLEEP_FADE_S * 1000L) {
    int v = (int)((int64_t)volume * ms / (SLEEP_FADE_S * 1000L));
    if (v != fadeVol) { fadeVol = v; AudioPlayer::setVolume(v); }
  }
}

static void playStation(int index) {
  wakeUp();
  sleepStopped = false;
  radioOff = false;
  offStart = 0;
  UI::setPowerOff(false);
  current = index;
  trial = false;
  playing = AudioPlayer::play(Stations::get(index).url.c_str());
  scheduleSave();
  showPlayingScreen();
}

static void togglePlay() {
  wakeUp();
  sleepStopped = false;
  if (radioOff) {                         // vypnuté: zapni
    radioOff = false;
    offStart = 0;
    UI::setPowerOff(false);
  }
  if (playing) {
    AudioPlayer::stop();
    playing = false;
  } else {
    playing = AudioPlayer::play(curUrl().c_str());
  }
  UI::updateState(playing);
  scheduleSave();
}

// ---------- Menu (dlhé stlačenie na "Práve hrá") ----------
// Kód položky: -1 stop/hrať, -2 späť, -3 vypnúť, -4 QR kód webu, -5 katalóg, -6 povedz čas, 0 zrušiť uspávanie,
// >0 uspať o N minút
static const char* menuTxt[14];
static int         menuCode[14];
static int         menuN = 0, menuSel = 0;
static char        menuCancel[32];

static void showMenuScreen() {
  static const int   opts[] = { 15, 30, 45, 60, 90 };
  static char optTxt[5][24];
  for (int i = 0; i < 5; i++)
    snprintf(optTxt[i], sizeof(optTxt[i]), L("Uspať o %d min", "Uspat za %d min", "Sleep in %d min"), opts[i]);
  menuN = 0;
  bool simple = sen().simple;               // jednoduchý režim: kratšie menu (v11.14)
  if (sen().talk) { menuTxt[menuN] = L("Povedz čas", "Řekni čas", "Say the time"); menuCode[menuN++] = -6; }
  menuTxt[menuN] = playing ? "Stop" : L("Hrať", "Hrát", "Play");   menuCode[menuN++] = -1;
  if (!simple) { menuTxt[menuN] = L("Katalóg staníc", "Katalog stanic", "Station catalogue"); menuCode[menuN++] = -5; }
  if (!radioOff) { menuTxt[menuN] = L("Vypnúť", "Vypnout", "Turn off"); menuCode[menuN++] = -3; }
  if (!simple) { menuTxt[menuN] = L("QR kód webu", "QR kód webu", "Web QR code"); menuCode[menuN++] = -4; }
  int left = sleepLeftS();
  if (left >= 0) {
    snprintf(menuCancel, sizeof(menuCancel), L("Zrušiť (%d min)", "Zrušit (%d min)", "Cancel (%d min)"), (left + 59) / 60);
    menuTxt[menuN] = menuCancel;                 menuCode[menuN++] = 0;
  }
  for (int i = 0; i < 5; i++) {
    if (simple && opts[i] != 30 && opts[i] != 60) continue;
    menuTxt[menuN] = optTxt[i]; menuCode[menuN++] = opts[i];
  }
  menuTxt[menuN] = L("Späť", "Zpět", "Back");     menuCode[menuN++] = -2;
  menuSel = 0;
  setScreen(Screen::Menu);
  UI::showMenu(left >= 0 ? "MENU  Zz" : "MENU", menuTxt, menuN, menuSel);
}

// ---------- QR kód webu (v11.12) ----------
static void showQrScreen() {
  setScreen(Screen::Qr);
  bool conn = WifiSetup::connected();
  String host = qrMode ? String("radio.local") : WifiSetup::ip();
  String url = "http://" + host + "/";
  String hint = qrMode ? L("otoč = IP adresa, klik = späť", "otoč = IP adresa, klik = zpět", "turn = IP address, click = back")
                       : L("otoč = radio.local, klik = späť", "otoč = radio.local, klik = zpět", "turn = radio.local, click = back");
  if (!conn) hint = L("rádio nie je vo WiFi", "rádio není ve WiFi", "radio is not on WiFi");
  UI::showQr(L("WEB RÁDIA", "WEB RÁDIA", "RADIO WEB"), url.c_str(), ("http://" + host).c_str(), hint.c_str());
}

// Počas nastavenia WiFi (portál): QR kód na pripojenie k sieti Radio-Setup
static bool portalShown = false;
static void portalCallback(const char*, const char*) {
  portalShown = true;
  String ap = WIFI_AP_NAME;
  String q = WIFI_AP_PASSWORD[0] ? "WIFI:T:WPA;S:" + ap + ";P:" WIFI_AP_PASSWORD ";;" : "WIFI:T:nopass;S:" + ap + ";;";
  UI::showQr(L("NASTAV WIFI", "NASTAV WIFI", "WIFI SETUP"), q.c_str(),
             (String(L("Pripoj sa: ", "Připoj se: ", "Join: ")) + ap).c_str(),
             L("potom vyber WiFi, inak 192.168.4.1", "pak vyber WiFi, jinak 192.168.4.1", "then pick WiFi, or 192.168.4.1"));
}

static void powerOff();
static void sayTime(bool full);
static void showCatalog(int level);
static void menuClick() {
  int code = menuCode[menuSel];
  if (code == -6) { showPlayingScreen(); sayTime(true); return; }
  if (code == -5) { catSel[0] = 0; showCatalog(0); return; }
  if (code == -3) { powerOff(); return; }
  if (code == -4) { qrMode = 0; showQrScreen(); return; }
  if (code == -1) togglePlay();
  else if (code >= 0) setSleep(code);
  showPlayingScreen();
}

// ---------- Katalóg staníc (v11.13) ----------
// Úroveň 0: Žánre / Krajiny, 1: zoznam žánrov alebo krajín, 2: sťahuje sa,
// 3: najobľúbenejšie stanice, 4: chyba (nič sa nenašlo / nedostupné).
static const uint32_t CAT_LOAD_MAX_MS = 60000;
static const uint32_t CAT_IDLE_MS = 60000;      // bez dotyku sa vráti na "Práve hrá"

static void catAdd(const String& s) { catStr.push_back(s); }

static void showCatalog(int level) {
  catLevel = level;
  setScreen(Screen::Catalog);
  if (level == 2) {                              // sťahuje sa
    UI::showMessage(L("Načítavam stanice...", "Načítám stanice...", "Loading stations..."),
                    Catalog::label(catCountry, catItem).c_str());
    return;
  }
  if (level == 4) {
    bool fail = Catalog::state() == Catalog::FAILED || Catalog::state() == Catalog::LOADING;
    String why = fail ? Catalog::lastError() : String("");     // dôvod (v11.13.1)
    if (Catalog::state() == Catalog::LOADING) why = L("server neodpovedá", "server neodpovídá", "no answer");
    UI::showMessage(fail ? L("Katalóg je nedostupný", "Katalog je nedostupný", "Catalogue unavailable")
                         : L("Nič sa nenašlo", "Nic se nenašlo", "Nothing found"),
                    why.length() ? why.c_str() : L("klik = späť", "klik = zpět", "click = back"));
    return;
  }
  catStr.clear();
  if (level == 0) {
    catTitle = L("KATALÓG", "KATALOG", "CATALOGUE");
    catAdd(L("Žánre", "Žánry", "Genres"));
    catAdd(L("Krajiny", "Země", "Countries"));
  } else if (level == 1) {
    catTitle = catCountry ? L("KRAJINY", "ZEMĚ", "COUNTRIES") : L("ŽÁNRE", "ŽÁNRY", "GENRES");
    for (int i = 0; i < Catalog::count(catCountry); i++) catAdd(Catalog::label(catCountry, i));
  } else {
    catTitle = Catalog::label(catCountry, catItem);
    for (int i = 0; i < Catalog::results(); i++) {
      const Catalog::Result& r = Catalog::result(i);
      catAdd((trial && r.url == trialUrl ? "> " : "") + r.name);   // práve skúšaná
    }
  }
  catAdd(L("Späť", "Zpět", "Back"));
  catPtr.clear();
  for (auto& x : catStr) catPtr.push_back(x.c_str());
  catN = catPtr.size();
  catSel[level] = constrain(catSel[level], 0, catN - 1);
  UI::showMenu(catTitle.c_str(), catPtr.data(), catN, catSel[level]);
}

static void catBack() {
  if (catLevel <= 0) { showPlayingScreen(); return; }
  if (catLevel >= 2) { showCatalog(1); return; }
  showCatalog(0);
}

// Okno s nápovedou / výsledkom cez "Práve hrá" (zavrie sa samo)
static void catHint(const char* title, const char* text) {
  UI::showNotice(title, text);
  catHintUntil = millis() + 4000;
  if (!catHintUntil) catHintUntil = 1;
}

static void playTrial(int i) {
  const Catalog::Result& r = Catalog::result(i);
  if (!r.url.length()) return;
  wakeUp();
  sleepStopped = false;
  radioOff = false;
  offStart = 0;
  UI::setPowerOff(false);
  trial = true;
  trialName = r.name;
  trialUrl = r.url;
  playing = AudioPlayer::play(trialUrl.c_str());
  Serial.printf("[katalog] skuska: %s (%s) %s\n", r.name.c_str(), r.info.c_str(), r.url.c_str());
  showPlayingScreen();
  catPlay = true;
  catHint(r.info.length() ? r.info.c_str() : L("Skúška stanice", "Zkouška stanice", "Trying station"),
          L("podrž = uložiť", "podrž = uložit", "hold = save"));
}

// Dlhé stlačenie počas skúšky: uložiť do mojich staníc
static void saveTrial() {
  if (!trial) {
    catHint(curName().c_str(), L("už je v mojich staniciach", "už je v mých stanicích", "already in my stations"));
    return;
  }
  int idx = -1;
  for (int i = 0; i < Stations::count(); i++)
    if (Stations::get(i).url == trialUrl) { idx = i; break; }
  bool had = idx >= 0;
  if (!had) idx = Stations::add(trialName, trialUrl);
  if (idx < 0) {
    catHint(trialName.c_str(), L("zoznam staníc je plný", "seznam stanic je plný", "station list is full"));
    return;
  }
  current = idx;
  trial = false;
  scheduleSave();
  Serial.printf("[katalog] ulozene ako %d: %s\n", idx + 1, Stations::get(idx).name.c_str());
  showPlayingScreen();
  catPlay = true;
  catHint(Stations::get(idx).name.c_str(),
          had ? L("už je v mojich staniciach", "už je v mých stanicích", "already in my stations")
              : L("uložené do staníc", "uloženo do stanic", "saved to stations"));
}

static void catalogClick() {
  int sel = catSel[catLevel];
  if (catLevel == 4) { showCatalog(1); return; }
  if (catLevel == 2) return;
  if (sel >= catN - 1) { catBack(); return; }        // Späť
  if (catLevel == 0) {
    bool c = sel == 1;
    if (c != catCountry) catSel[1] = 0;
    catCountry = c;
    showCatalog(1);
  } else if (catLevel == 1) {
    if (sel != catItem) catSel[3] = 0;
    catItem = sel;
    Catalog::request(catCountry, catItem);
    catLoadMs = millis();
    showCatalog(2);
  } else if (catLevel == 3) {
    playTrial(sel);
  }
}

// z loop(): koniec sťahovania, nápoveda, návrat po nečinnosti
static void catalogLoop() {
  uint32_t now = millis();
  if (screen == Screen::Catalog && catLevel == 2) {
    Catalog::State st = Catalog::state();
    if (st == Catalog::DONE) showCatalog(3);
    else if (st != Catalog::LOADING || now - catLoadMs > CAT_LOAD_MAX_MS) showCatalog(4);
  }
  if (screen == Screen::Catalog && catLevel != 2 && now - lastActivity > CAT_IDLE_MS)
    showPlayingScreen();
  if (catHintUntil && (int32_t)(now - catHintUntil) >= 0) {
    catHintUntil = 0;
    if (screen == Screen::Playing && !offStart) { bool cp = catPlay; showPlayingScreen(); catPlay = cp; }
  }
}

// ---------- Aktualizácia firmvéru (ota.cpp) ----------
static bool otaWasPlaying = false;

static void otaBefore() {                 // začína sa nahrávať
  wakeUp();                               // priebeh má byť vidieť aj po uspaní
  dimmed = false;                         // aj v noci naplno
  previewUntil = nightTestUntil = 0;
  blCur = pctToPwm(max<int>(disp.dayBri, 30));
  UI::setBacklight(blCur);
  if (saveAt) { saveAt = 0; saveSettings(); }   // neuložené nastavenia ulož hneď
  Stats::saveNow();                       // štatistiky počúvania (v11.12)
  otaWasPlaying = playing;
  if (playing) AudioPlayer::stop();       // "playing" ostáva – po reštarte hrá ďalej
  Aircraft::setActive(false);             // nesťahuj lietadlá počas zápisu
}

static void otaAfter() {                  // nahrávanie zlyhalo – pokračuj ako predtým
  if (otaWasPlaying) playing = AudioPlayer::play(curUrl().c_str());
  lastActivity = millis();
  showPlayingScreen();
}

// ---------- Upozornenie na prelet ISS (od verzie 10) ----------
static void startIssAlert(const IssCalc::Pass& p, bool test) {
  if (screen == Screen::Announce && !test) {   // oznam má prednosť
    Serial.println("[iss-hlaska] na displeji je oznam - vynechane");
    return;
  }
  if (asleep && isNight && !test) {        // v noci uspané rádio nebudí
    Serial.println("[iss-hlaska] uspane v noci - vynechane");
    return;
  }
  IssAlert::Settings st = IssAlert::get();
  if (screen != Screen::IssAlert) alertWasAsleep = asleep;
  asleep = false;
  nightTestUntil = 0;
  alertPass = p;
  alertTestEnd = test ? millis() + 60000 : 0;
  setScreen(Screen::IssAlert);
  UI::showIssAlert(p);
  // vypnuté rádio je ticho: len upozornenie na displeji (test z webu hovorí vždy)
  bool voice = st.voice && (test || (!radioOff && (!isNight || st.voiceNight)));
  time_t now = time(nullptr);
  Serial.printf("[iss-hlaska] prelet o %ld s, max %.0f st.%s\n", (long)(p.aos - now), p.maxEl,
                voice ? ", hlas" : "");
  if (voice) {
    uint8_t v = st.voiceVol ? st.voiceVol : max<uint8_t>(volume, 6);
    AudioPlayer::speak(IssAlert::speech(p, now, st).c_str(), v);
  }
}

static void endIssAlert() {
  showPlayingScreen();
  if (alertWasAsleep) {                    // bolo uspané – zhasni znova
    asleep = true;
    if (isNight && nightClk()) showNightScreen();
  }
  alertWasAsleep = false;
}

// ---------- Oznam z webu (v11.7) ----------
static void showAnnounceScreen() {
  setScreen(Screen::Announce);
  UI::showAnnounce(annText.c_str(), annWhen.c_str(), annKind);
}

// Oznam aj pripomienka: displej + gong + hlas. sound = false -> len displej (pripomienka v noci).
static void startAnnounceEx(const String& text, const String& speech, const String& when,
                            uint8_t kind, bool sound) {
  Announce::Settings st = Announce::get();
  if (screen == Screen::IssAlert)       annWasAsleep = alertWasAsleep;
  else if (screen != Screen::Announce)  annWasAsleep = asleep;
  alertWasAsleep = false;
  asleep = false;                          // aj uspané / v noci: oznam sa ukáže
  nightTestUntil = previewUntil = 0;
  noticeUntil = 0;
  if (offStart) offStart = 0;              // práve sa vypínalo – zruš odpočet
  annText = text;
  annWhen = when;
  annIsRem = kind == 1 || kind == 2;
  annKind = kind;
  annShownMs = millis();
  showAnnounceScreen();
  if (!sound) {
    Serial.println("[oznam] len displej (noc)");
    return;
  }
  // hlas aj pri vypnutom rádiu a v noci; potom stanica pokračuje (ak hrala)
  uint8_t v = st.vol ? st.vol : max<uint8_t>(volume, 8);
  const char* gong = st.gong ? Announce::gongPath() : nullptr;
  bool voice = st.voice && speech.length();
  Serial.printf("[oznam] hlasitost %u, gong %s, hlas %s\n", v, gong ? "ano" : "nie", voice ? "ano" : "nie");
  if (gong || voice) AudioPlayer::announce(voice ? speech.c_str() : "", v, gong);
}

static void startAnnounce(const String& text) {
  startAnnounceEx(text, text,
                  Clock::valid() ? String(L("prijaté ", "přijato ", "received ")) + Clock::timeStr() : String(),
                  0, true);
}

static void endAnnounce() {
  showPlayingScreen();
  if (annWasAsleep) {                      // bolo uspané – zhasni znova
    asleep = true;
    if (isNight && nightClk()) showNightScreen();
  }
  annWasAsleep = false;
  annIsRem = false;
  annKind = 0;
}

// ---------- Pripomienky (v11.11) ----------
static void showReminder(bool first) {
  Reminder::Settings rs = Reminder::settings();
  String text = Reminder::activeText();
  bool med = Reminder::activeMed();
  String speech = String(med ? L("Čas na lieky: ", "Čas na léky: ", "Time for your medicine: ")
                             : L("Pripomienka: ", "Připomínka: ", "Reminder: ")) + text;
  time_t at = Reminder::activeAt();
  struct tm lt;
  localtime_r(&at, &lt);
  char hm[8];
  snprintf(hm, sizeof(hm), "%02d:%02d", lt.tm_hour, lt.tm_min);
  String when = String(med ? L("lieky ", "léky ", "medicine ") : L("pripomienka ", "připomínka ", "reminder ")) + hm;
  bool sound = !isNight || rs.nightSound;
  Serial.printf("[pripom] %s: %s%s\n", first ? "teraz" : "znova", text.c_str(), sound ? "" : " (noc, bez zvuku)");
  startAnnounceEx(text, speech, when, med ? 2 : 1, sound);
  remNextMs = 0;
  if (rs.repeatMin && Reminder::activeLeft()) {
    remNextMs = millis() + rs.repeatMin * 60000UL;
    if (!remNextMs) remNextMs = 1;
  }
}

static void showMedNotice();
static void startReminder(const Reminder::Item& it) {
  if (Reminder::activeMed())               // predchádzajúce lieky nik nepotvrdil
    Senior::logMed(Reminder::activeText(), Reminder::activeAt(), false);
  Reminder::setActive(it.text, time(nullptr), Reminder::settings().repeats, it.med);
  showReminder(true);
}

// Potvrdená (klik / web): už sa neopakuje
static void ackReminder() {
  if (!Reminder::active()) return;
  Serial.println("[pripom] potvrdena");
  if (Reminder::activeMed()) {             // lieky: zapíš „vzal som si“ (v11.14)
    Senior::logMed(Reminder::activeText(), Reminder::activeAt(), true);
    medNotice = true;
  }
  Reminder::clearActive();
  remNextMs = 0;
}

static void reminderLoop() {
  if (Reminder::takeAck()) {
    bool shown = screen == Screen::Announce && annIsRem;
    ackReminder();
    if (shown) { endAnnounce(); showMedNotice(); }
    medNotice = false;
  }
  if (remNextMs && Reminder::active() && (int32_t)(millis() - remNextMs) >= 0) {
    remNextMs = 0;
    uint8_t left = Reminder::activeLeft();
    if (left) {
      Reminder::setActive(Reminder::activeText(), Reminder::activeAt(), left - 1, Reminder::activeMed());
      showReminder(false);
    }
  }
  // posledné zopakovanie prebehlo a nik nepotvrdil: ostane na displeji, ďalej sa neopakuje
  if (Reminder::active() && !remNextMs && !Reminder::activeLeft() &&
      !(screen == Screen::Announce && annIsRem)) {
    if (Reminder::activeMed()) Senior::logMed(Reminder::activeText(), Reminder::activeAt(), false);
    Reminder::clearActive();
  }
}

// ---------- Plánované prepnutie stanice (v11.5) ----------
static int findStation(const Schedule::Item& it) {
  for (int i = 0; i < Stations::count(); i++)
    if (Stations::get(i).url == it.url) return i;
  for (int i = 0; i < Stations::count(); i++)      // adresa sa zmenila – skús názov
    if (Stations::get(i).name == it.name) return i;
  return -1;
}

static void runSchedule(const Schedule::Item& it) {
  int idx = findStation(it);
  if (idx < 0) {
    Serial.printf("[plan] stanica %s uz nie je v zozname\n", it.name.c_str());
    return;
  }
  bool on = playing && !radioOff;
  if (!on && !it.powerOn) {                // len prepnúť – rádio nehrá, nič nerob
    Serial.println("[plan] radio nehra - preskocene");
    return;
  }
  bool quiet = on && ((isNight && dimmed) || screen == Screen::Night);
  Serial.printf("[plan] %s -> %s\n", on ? "prepinam" : "zapinam", it.name.c_str());
  if (screen == Screen::IssAlert) alertWasAsleep = false;
  if (on && idx == current && !trial) return;   // už hrá
  if (!on) {                               // zapnúť: ako keby niekto otočil gombíkom
    wakeUp();
    dimmed = false;
    nightTestUntil = 0;
  }
  if (quiet) {                             // v noci stlmené: prepni potichu, displej nechaj
    current = idx;
    trial = false;
    playing = AudioPlayer::play(Stations::get(idx).url.c_str());
    scheduleSave();
    if (screen == Screen::Playing) showPlayingScreen();
    return;
  }
  lastActivity = millis();                 // oznam má byť chvíľu vidieť
  playStation(idx);
  UI::showNotice(on ? L("Plánované prepnutie", "Plánované přepnutí", "Scheduled switch")
                    : L("Plánované zapnutie", "Plánované zapnutí", "Scheduled turn-on"),
                 Stations::get(idx).name.c_str());
  noticeUntil = millis() + 5000;
  if (!noticeUntil) noticeUntil = 1;
}

// ---------- Režim pre seniorov (v11.14) ----------
// Hovoriace hodiny: nahlas čas (full = aj dátum, počasie, meniny)
static void sayTime(bool full) {
  String t = Senior::clockSpeech(full);
  Announce::Settings as = Announce::get();
  uint8_t v = as.vol ? as.vol : max<uint8_t>(volume, 8);
  Serial.printf("[hodiny] %s\n", t.c_str());
  AudioPlayer::speak(t.c_str(), v);
  if (screen == Screen::Playing && !offStart) {
    UI::showNotice(L("Hovoriace hodiny", "Mluvící hodiny", "Talking clock"), Clock::timeStr().c_str());
    noticeUntil = millis() + 4000;
    if (!noticeUntil) noticeUntil = 1;
  }
}

// Po „Vzal som si“: krátky oznam na Práve hrá
static void showMedNotice() {
  if (!medNotice) return;
  medNotice = false;
  if (screen != Screen::Playing || offStart) return;
  UI::showNotice(L("Lieky", "Léky", "Medicine"), L("Zapísané, ďakujem", "Zapsáno, děkuji", "Noted, thank you"));
  noticeUntil = millis() + 4000;
  if (!noticeUntil) noticeUntil = 1;
}

// Jednoduchý režim: klik = ďalšia stanica z prvých N
static void simpleNext() {
  int n = constrain((int)sen().simpleN, 1, Stations::count());
  int next = current < n ? current : 0;
  if (playing && !radioOff) next = (current + 1) % n;
  if (current >= n) next = 0;
  playStation(next);
  char t[32];
  snprintf(t, sizeof(t), "%s %d / %d", L("Stanica", "Stanice", "Station"), next + 1, n);
  UI::showNotice(t, Stations::get(next).name.c_str());
  noticeUntil = millis() + 3000;
  if (!noticeUntil) noticeUntil = 1;
}

static uint8_t volFloor() { return sen().minVolOn ? sen().minVol : 0; }

// Nastavenia zmenené na webe: displej, hlasitosť
static void applySenior(bool redraw) {
  UI::setBig(sen().big);
  UI::setNightLight(Senior::nightLightColor());
  if (!radioOff && volume < volFloor()) {
    volume = volFloor();
    AudioPlayer::setVolume(volume);
    scheduleSave();
  }
  if (!redraw) return;
  if (screen == Screen::Night) showNightScreen();
  else if (screen == Screen::Playing || (screen == Screen::List && sen().simple)) showPlayingScreen();
  else if (screen == Screen::Menu) showMenuScreen();
}

// Raz za sekundu: hodinové hlásenie, rodinný kalendár, test z webu
static void seniorLoop(bool alerting) {
  if (Senior::takeChanged()) applySenior(true);
  if (Senior::takeSayRequest()) sayTime(sen().talkWeather);
  if (!Clock::valid()) return;
  time_t now = time(nullptr);
  struct tm lt;
  localtime_r(&now, &lt);
  if (sen().talk && sen().hourly && lt.tm_min == 0 && lt.tm_hour != lastHourSaid) {
    lastHourSaid = lt.tm_hour;
    int h = lt.tm_hour, a = sen().hFrom, b = sen().hTo;
    bool inRange = a <= b ? (h >= a && h <= b) : (h >= a || h <= b);
    if (inRange && !isNight && !alerting && !AudioPlayer::speaking()) sayTime(false);
  }
  if (lt.tm_min != 0) lastHourSaid = -1;
  String t, sp, w;
  if (FamilyCal::poll(now, t, sp, w))
    startAnnounceEx(t, sp, w, 3, !isNight || Reminder::settings().nightSound);
}

// ---------- Volania z webovej stránky ----------
static void redrawScreen() {
  if (screen == Screen::IssAlert) {
    UI::showIssAlert(alertPass);
  } else if (screen == Screen::Announce) {
    showAnnounceScreen();
  } else if (screen == Screen::Saver) {
    showSaverScreen(saverKind);
  } else if (screen == Screen::Night) {
    showNightScreen();
  } else if (screen == Screen::Weather) {
    showWeatherScreen();
  } else if (screen == Screen::Aircraft) {
    showAircraftScreen();
  } else if (screen == Screen::Space) {
    showSpaceScreen();
  } else if (screen == Screen::Calendar) {
    showCalendarScreen();
  } else if (screen == Screen::Catalog) {
    showCatalog(catLevel == 2 ? 2 : catLevel);
  } else if (screen == Screen::List) {
    cursor = constrain(cursor, 0, Stations::count() - 1);
    UI::showList(cursor, playing ? current : -1);
  } else {
    showPlayingScreen();
  }
}

// dotyk z webu: rozsviet displej, ako keby niekto otočil enkodérom
static void touch() { wakeUp(); lastActivity = millis(); dimmed = false; nightTestUntil = 0; }

static void webPlay(int i) { touch(); playStation(i); }

static void webStop() {
  if (playing) togglePlay();
}

static void webPower(bool on) {
  touch();
  if (on) { if (radioOff || !playing) playStation(current); }
  else if (!radioOff) powerOff();
}
static bool webOff() { return radioOff; }
static const char* webTrial() { return trial ? trialName.c_str() : nullptr; }

static void webVolume(uint8_t v) {
  volume = v;
  AudioPlayer::setVolume(volume);
  if (screen == Screen::Playing) UI::updateVolume(volume);
  scheduleSave();
}

static void webRemoved(int i) {
  if (current > i) {
    current--;
  } else if (current == i) {               // zmazaná práve hrajúca stanica
    current = min(i, Stations::count() - 1);
    if (playing) { AudioPlayer::stop(); playing = false; }
  }
  if (cursor >= i && cursor > 0) cursor--;
  scheduleSave();
  redrawScreen();
}

static void webMoved(int from, int to) {
  if (current == from) current = to;
  else if (current == to) current = from;
  scheduleSave();
  redrawScreen();
}

static void webChanged() {
  current = constrain(current, 0, Stations::count() - 1);
  scheduleSave();
  redrawScreen();
}

static int     webCurrent() { return current; }
static bool    webPlaying() { return playing; }
static uint8_t webVolumeGet() { return volume; }

static void webStartVol(uint8_t v) {
  startVol = v == START_VOL_LAST ? v : min<uint8_t>(v, VOLUME_MAX);
  prefs.putUChar("startVol", startVol);
  if (radioOff) volume = startVol != START_VOL_LAST ? startVol : volRestore;
}
static uint8_t webStartVolGet() { return startVol; }
static uint8_t webRotationGet() { return rotation; }

static void webRotation(uint8_t r) {
  rotation = r & 3;
  prefs.putUChar("rotation", rotation);
  UI::setRotation(rotation);
  redrawScreen();
}

static void webWeatherIdle(uint16_t s) {
  weatherIdleS = s;
  prefs.putUShort("wIdle", s);
}
static uint16_t webWeatherIdleGet() { return weatherIdleS; }
static void webShowWeather() { touch(); showWeatherScreen(); }
static void webShowAircraft() { touch(); showAircraftScreen(); }
static void webIdleMask(uint8_t m) {
  idleMask = m & IDLE_ALL;
  prefs.putUChar("idleMask", idleMask);
  setScreen(screen);                    // prepočítaj, či sťahovať lietadlá
}
static uint8_t webIdleMaskGet() { return idleMask; }
// starý tvar z verzie 5: 0 počasie, 1 lietadlá, 2 striedať
static void webIdleMode(uint8_t m) {
  webIdleMask(m == 1 ? IDLE_AIRCRAFT : m == 2 ? IDLE_WEATHER | IDLE_AIRCRAFT : IDLE_WEATHER);
}
static uint8_t webIdleModeGet() {
  return idleMask == IDLE_AIRCRAFT ? 1 : (idleMask & ~IDLE_WEATHER) ? 2 : 0;
}
static void webShowSpace()    { touch(); showSpaceScreen(); }
static void webShowCalendar() { touch(); showCalendarScreen(); }
static void webSleep(int m) {
  setSleep(m);
  if (screen == Screen::Menu) showPlayingScreen();
}
static int  webSleepLeft() { return sleepLeftS(); }
static bool webAsleep()    { return asleep; }

static WebUI::Display webDisplay() { return disp; }
static bool webNight() { return isNight; }

static void webSetDisplay(const WebUI::Display& d) {
  bool briNight = d.nightBri != disp.nightBri, briDay = d.dayBri != disp.dayBri;
  disp = d;
  disp.dayBri = constrain(disp.dayBri, 5, 100);
  disp.nightBri = min<uint8_t>(disp.nightBri, 100);
  disp.nightFrom %= 1440;
  disp.nightTo %= 1440;
  disp.saver %= 5;
  prefs.putUChar("dBri", disp.dayBri);
  prefs.putUChar("nBri", disp.nightBri);
  prefs.putBool("nOn", disp.nightOn);
  prefs.putUShort("nFrom", disp.nightFrom);
  prefs.putUShort("nTo", disp.nightTo);
  prefs.putBool("nClk", disp.nightClock);
  prefs.putUChar("sv", disp.saver);
  prefs.putUChar("svMin", disp.saverMin);
  prefs.putBool("svSnow", disp.saverSnow);
  saverFail = false;
  if (briNight || briDay) {               // ukáž nový jas na 4 s
    previewPct = briNight ? max<uint8_t>(disp.nightBri, 1) : disp.dayBri;
    previewUntil = millis() + 4000;
  }
  isNight = nightNowCalc();
  if (screen == Screen::Saver && !disp.saver) showPlayingScreen();
  Serial.printf("[displej] noc %s %02d:%02d-%02d:%02d jas %d/%d %%, setric %d po %d min\n",
                disp.nightOn ? "zap" : "vyp", disp.nightFrom / 60, disp.nightFrom % 60,
                disp.nightTo / 60, disp.nightTo % 60, disp.dayBri, disp.nightBri, disp.saver,
                disp.saverMin);
}

static void webDisplayShow(uint8_t what) {
  wakeUp();
  if (what == 9) {                        // ukážka nočných hodín na 20 s
    nightTestUntil = millis() + 20000;
    previewPct = max<uint8_t>(nightBriNow(), 1);     // nočné svetlo má vlastný jas (v11.14)
    previewUntil = nightTestUntil;
    showNightScreen();
  } else if (what >= 1 && what <= 3) {    // šetrič ostane, kým sa niekto nedotkne
    lastActivity = millis();
    dimmed = false;
    nightTestUntil = 0;
    saverFail = false;
    showSaverScreen(what);
  }
}

// Zmenený jazyk alebo kalendár na webe (v11): prekresli, čo je na displeji
static void webLangChanged() {
  switch (screen) {
    case Screen::Playing:  showPlayingScreen(); break;
    case Screen::List:     showListScreen(); break;
    case Screen::Weather:  showWeatherScreen(); break;
    case Screen::Aircraft: showAircraftScreen(); break;
    case Screen::Space:    showSpaceScreen(); break;
    case Screen::Calendar: showCalendarScreen(); break;
    case Screen::Menu:     showMenuScreen(); break;
    case Screen::IssAlert: UI::showIssAlert(alertPass); break;
    case Screen::Announce: showAnnounceScreen(); break;
    case Screen::Qr:       showQrScreen(); break;
    case Screen::Catalog:  showCatalog(catLevel == 2 ? 1 : catLevel); break;
    default: break;                        // šetrič a nočné hodiny sa prekreslia samé
  }
}

// Ďalšia obrazovka pri striedaní po nečinnosti (poradie: počasie, lietadlá,
// vesmír, meniny). Počasie sa preskočí, kým nie je načítané.
static uint8_t idleMaskNow() {          // vypnuté rádio strieda aj bez nastavenia
  return radioOff && !idleMask ? (uint8_t)IDLE_ALL : idleMask;
}

static void showIdleScreen(bool next) {
  const uint8_t idleMask = idleMaskNow();
  static const Screen order[4] = { Screen::Weather, Screen::Aircraft, Screen::Space,
                                   Screen::Calendar };
  int cur = -1;
  for (int i = 0; i < 4; i++) if (order[i] == screen) cur = i;
  bool wValid = Weather::get().valid;
  for (int k = 1; k <= 4; k++) {
    int i = next && cur >= 0 ? (cur + k) % 4 : (k - 1);
    if (!(idleMask & (1 << i))) continue;
    if (order[i] == Screen::Weather && !wValid && idleMask != IDLE_WEATHER) continue;
    if (order[i] == screen) return;          // jediná povolená – nechaj tak
    switch (order[i]) {
      case Screen::Weather:  if (wValid) showWeatherScreen(); break;
      case Screen::Aircraft: showAircraftScreen(); break;
      case Screen::Space:    showSpaceScreen(); break;
      default:               showCalendarScreen(); break;
    }
    return;
  }
}

// ---------- Vypnutie rádia (v11.1) ----------
static void powerOff() {
  offStart = 0;
  radioOff = true;
  sleepEnd = 0;
  endFade();
  UI::updateSleep(-1);
  sleepStopped = false;
  if (playing) { AudioPlayer::stop(); playing = false; }
  volume = startVol != START_VOL_LAST ? startVol : volRestore;  // hlasitosť po zapnutí
  volume = max<uint8_t>(volume, volFloor());
  AudioPlayer::setVolume(volume);
  UI::setPowerOff(true);
  scheduleSave();
  showPlayingScreen();
  lastActivity = millis() - OFF_IDLE_MS;  // obrazovky sa hneď začnú striedať
  showIdleScreen(false);
  Serial.println("[power] vypnute");
}

static void powerOn() {
  Serial.println("[power] zapnute");
  playStation(current);                   // zruší radioOff
}

static void changeVolume(int delta) {
  if (radioOff) {                         // vypnuté: otočenie doprava zapne
    if (delta > 0) powerOn();
    return;
  }
  uint32_t now = millis();
  if (now - lastVolMs > 2000) volSteady = volume;   // hlasitosť pred otáčaním
  lastVolMs = now;
  if (offStart && delta > 0) {            // rozmyslel si to – zruš odpočet
    offStart = 0;
    showPlayingScreen();
  }
  int lo = volFloor();                    // minimálna hlasitosť (v11.14)
  int v = constrain((int)volume + delta, lo, VOLUME_MAX);
  if (v != volume) {
    volume = v;
    AudioPlayer::setVolume(volume);
    UI::updateVolume(volume);
    scheduleSave();
  }
  if (delta < 0 && volume <= lo && !offStart && (lo == 0 || sen().knobOff)) {   // ďalej doľava = vypínanie
    offStart = now ? now : 1;
    volRestore = volSteady >= 3 ? volSteady : VOLUME_DEFAULT;
    UI::showPowerOff(0);
  }
}

static void powerOffLoop() {
  if (!offStart) return;
  if (screen != Screen::Playing) { offStart = 0; return; }
  uint32_t el = millis() - offStart;
  if (el >= POWER_OFF_MS) { powerOff(); return; }
  static uint32_t last = 0;
  if (millis() - last >= 50) { last = millis(); UI::showPowerOff(el * 100 / POWER_OFF_MS); }
}

static void handleInput() {
  int delta = Encoder::readDelta();
  ButtonEvent ev = Encoder::pollButton();
  if (delta || ev != ButtonEvent::None) {
    lastActivity = millis();
    Serial.printf("[enc] otocenie=%d tlacidlo=%d\n", delta, (int)ev);
    if (noticeUntil) {                    // oznam o plánovanom prepnutí: dotyk ho zavrie
      noticeUntil = 0;
      if (screen == Screen::Playing) { showPlayingScreen(); return; }
    }
    // hovoriace hodiny: dvojklik povie čas aj na zhasnutom / nočnom displeji (v11.14)
    if (sen().talk && ev == ButtonEvent::DoubleClick &&
        (asleep || dimmed || screen == Screen::Saver || screen == Screen::Night)) {
      sayTime(sen().talkWeather);
      return;
    }
    if (asleep) {                         // uspané: prvý dotyk len zapne displej
      wakeUp();
      dimmed = false;
      nightTestUntil = 0;
      showPlayingScreen();
      return;
    }
    if (screen == Screen::Announce) {      // oznam: 2x klik = znova, inak zavrieť
      if (annIsRem) {                      // pripomienka: 2x klik = znova, inak potvrdiť
        if (ev == ButtonEvent::DoubleClick && Reminder::active()) {
          showReminder(false);
          return;
        }
        ackReminder();
      } else if (ev == ButtonEvent::DoubleClick) { Announce::repeat(); return; }
      annIsRem = false;
      annKind = 0;
      annWasAsleep = false;
      dimmed = false;
      showPlayingScreen();
      showMedNotice();
      return;
    }
    if (screen == Screen::IssAlert) {      // upozornenie ISS: dotyk ho zavrie
      alertWasAsleep = false;
      dimmed = false;
      showPlayingScreen();
      return;
    }
    // šetrič, nočné hodiny alebo stlmený displej: prvý dotyk len rozsvieti
    if (dimmed || screen == Screen::Saver || screen == Screen::Night) {
      dimmed = false;
      nightTestUntil = previewUntil = 0;
      if (screen == Screen::Saver || screen == Screen::Night) showPlayingScreen();
      return;
    }
  }

  if (ev == ButtonEvent::VeryLong) {
    UI::showMessage(L("Mažem WiFi...", "Mažu WiFi...", "Erasing WiFi..."), L("reštart", "restart", "restart"));
    delay(1000);
    WifiSetup::resetSettings();     // reštartuje ESP
  }

  switch (screen) {
    case Screen::List:
      if (delta) {
        int n = Stations::count();
        cursor = ((cursor + delta) % n + n) % n;   // dokola
        UI::updateList(cursor, playing ? current : -1);
      }
      if (ev == ButtonEvent::Click)     playStation(cursor);
      if (ev == ButtonEvent::LongPress) showPlayingScreen();
      break;

    case Screen::Playing:
      if (delta) changeVolume(delta);
      if (catPlay && ev == ButtonEvent::Click)     { showCatalog(3); break; }   // späť do katalógu
      if (catPlay && ev == ButtonEvent::LongPress) { saveTrial(); break; }
      if (ev == ButtonEvent::Click) {
        if (sen().simple) simpleNext();      // jednoduchý režim: ďalšia stanica
        else              showListScreen();
      }
      if (ev == ButtonEvent::DoubleClick) {
        if (sen().talk)         sayTime(sen().talkWeather);   // hovoriace hodiny
        else if (!sen().simple) showWeatherScreen();
      }
      if (ev == ButtonEvent::LongPress)   showMenuScreen();
      break;

    case Screen::Menu:
      if (delta) {
        int sel = constrain(menuSel + delta, 0, menuN - 1);
        if (sel != menuSel) { menuSel = sel; UI::menuSelect(sel); }
      }
      if (ev == ButtonEvent::Click)     menuClick();
      if (ev == ButtonEvent::LongPress) showPlayingScreen();
      break;

    case Screen::Weather:
      if (ev == ButtonEvent::DoubleClick) { showAircraftScreen(); break; }
      if (ev == ButtonEvent::LongPress) togglePlay();
      if (delta || ev == ButtonEvent::Click || ev == ButtonEvent::LongPress) {
        showPlayingScreen();
        if (delta) changeVolume(delta);    // otočenie zároveň mení hlasitosť
      }
      break;

    case Screen::Aircraft:
      if (delta) UI::aircraftSelect(delta);
      if (ev == ButtonEvent::DoubleClick) { showSpaceScreen(); break; }
      if (ev == ButtonEvent::LongPress) togglePlay();
      if (ev == ButtonEvent::Click || ev == ButtonEvent::LongPress)
        showPlayingScreen();
      break;

    case Screen::Space:
      if (delta) UI::spaceSelect(delta);
      if (ev == ButtonEvent::DoubleClick) { showCalendarScreen(); break; }
      if (ev == ButtonEvent::LongPress) togglePlay();
      if (ev == ButtonEvent::Click || ev == ButtonEvent::LongPress)
        showPlayingScreen();
      break;

    case Screen::Catalog:
      if (delta && catLevel != 2 && catLevel != 4) {
        int sel = constrain(catSel[catLevel] + delta, 0, catN - 1);
        if (sel != catSel[catLevel]) { catSel[catLevel] = sel; UI::menuSelect(sel); }
      }
      if (ev == ButtonEvent::Click)     catalogClick();
      if (ev == ButtonEvent::LongPress) catBack();
      break;

    case Screen::Qr:
      if (delta) { qrMode ^= 1; showQrScreen(); }
      if (ev == ButtonEvent::Click || ev == ButtonEvent::DoubleClick || ev == ButtonEvent::LongPress)
        showPlayingScreen();
      break;

    case Screen::Saver:
    case Screen::Night:
    case Screen::IssAlert:
    case Screen::Announce:
      break;

    case Screen::Calendar:
      if (delta) UI::calendarScroll(delta);
      if (ev == ButtonEvent::LongPress) togglePlay();
      if (ev == ButtonEvent::Click || ev == ButtonEvent::DoubleClick ||
          ev == ButtonEvent::LongPress)
        showPlayingScreen();
      break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\n=== Internetove radio v%s ===\n", Ota::version());
  Ota::bootCheck();                        // nová verzia po aktualizácii? (návrat pri pádoch)
  TlsMem::begin();                         // HTTPS buffery do PSRAM (v11.10)
  // Kontrola pamäte (ESP32-S3 N16R8: 16 MB flash, 8 MB PSRAM)
  Serial.printf("[pamat] flash %u MB, PSRAM %s %u kB (volne %u kB), program max %u kB\n",
                (unsigned)(ESP.getFlashChipSize() >> 20),
                psramFound() ? "OK" : "NENAJDENA",
                (unsigned)(ESP.getPsramSize() >> 10),
                (unsigned)(ESP.getFreePsram() >> 10),
                (unsigned)(ESP.getFreeSketchSpace() >> 10));

  Backup::applyPending();                  // obnova zo zálohy po reštarte (v11.9)
  I18n::begin();                           // jazyk rozhrania (v11)
  Namedays::begin();                       // kalendár menín SK / CZ (v11)
  Encoder::begin();
  UI::begin();

  if (digitalRead(PIN_ENC_SW) == LOW) {   // tlačidlo držané pri štarte
    delay(50);
    if (digitalRead(PIN_ENC_SW) == LOW) encoderTestMode();
  }

  Stations::begin();
  Stats::begin();                          // štatistiky počúvania (v11.12)
  Senior::begin();                         // režim pre seniorov (v11.14)
  applySenior(false);
  Catalog::begin();                        // katalóg žánrov a krajín (v11.13)
  prefs.begin("radio", false);
  current = constrain(prefs.getInt("station", 0), 0, Stations::count() - 1);
  volume  = prefs.getUChar("volume", VOLUME_DEFAULT);
  startVol = prefs.getUChar("startVol", START_VOL_DEFAULT);
  if (startVol != START_VOL_LAST) volume = min<uint8_t>(startVol, VOLUME_MAX);  // štartovacia hlasitosť
  volume = max<uint8_t>(volume, volFloor());   // minimálna hlasitosť (v11.14)
  rotation = prefs.getUChar("rotation", TFT_ROTATION) & 3;
  if (rotation != TFT_ROTATION) UI::setRotation(rotation);
  UI::bootBegin();                         // bootovacia obrazovka (v11.6)
  UI::bootStep(L("Štartujem...", "Startuji...", "Starting..."), 8);
  bool wasPlaying = prefs.getBool("playing", true);
  radioOff = !wasPlaying && prefs.getBool("off", false);
  UI::setPowerOff(radioOff);
  weatherIdleS = prefs.getUShort("wIdle", WEATHER_IDLE_S_DEFAULT);
  if (prefs.isKey("idleMask")) {
    idleMask = prefs.getUChar("idleMask", IDLE_MASK_DEFAULT) & IDLE_ALL;
  } else {                                 // nastavenie z verzie 5 (0 počasie, 1 lietadlá, 2 obe)
    uint8_t old = prefs.getUChar("idleMode", 0);
    idleMask = old == 1 ? IDLE_AIRCRAFT : old == 2 ? IDLE_WEATHER | IDLE_AIRCRAFT : IDLE_WEATHER;
  }

  loadDisplay();

  AudioPlayer::begin();
  AudioPlayer::setVolume(volume);

  if (!WifiSetup::begin(bootStatusCallback, portalCallback)) {
    UI::showMessage(L("WiFi sa nepripojila", "WiFi se nepřipojila", "WiFi not connected"), L("reštart o 5 s", "restart za 5 s", "restart in 5 s"));
    delay(5000);
    ESP.restart();
  }
  Clock::begin();
  UI::bootStep(L("Synchronizujem čas...", "Synchronizuji čas...", "Syncing time..."), 60);
  for (uint32_t t0 = millis(); !Clock::valid() && millis() - t0 < 4000; ) delay(50);  // max 4 s
  UI::bootStep(L("Načítavam počasie...", "Načítám počasí...", "Loading weather..."), 78);
  Weather::begin();
#if ROOM_SENSOR
  RoomSensor::begin();                     // izbová teplota (variant AHT20)
#endif
  Aircraft::begin();
  Iss::begin();
  IssAlert::begin();
  Schedule::begin();
  Announce::begin();                       // oznam z webu (v11.7), vyrobí gong
  Reminder::begin();                       // pripomienky (v11.11)
  FamilyCal::begin();                      // rodinný kalendár (v11.14)
  WebUI::Callbacks cb = { webPlay, webStop, webVolume, webRemoved, webMoved,
                          webChanged, webCurrent, webPlaying, webVolumeGet,
                          webRotation, webRotationGet,
                          webWeatherIdle, webWeatherIdleGet, webShowWeather,
                          webIdleMode, webIdleModeGet, webShowAircraft,
                          webIdleMask, webIdleMaskGet, webShowSpace, webShowCalendar,
                          webSleep, webSleepLeft, webAsleep,
                          webDisplay, webSetDisplay, webDisplayShow, webNight,
                          webLangChanged, webPower, webOff,
                          webStartVol, webStartVolGet, webTrial };
  WebUI::begin(cb);
  Ota::begin({ otaBefore, otaAfter });     // nahrávanie z VS Code cez WiFi
  UI::setAddress(WifiSetup::ip().c_str());
  UI::bootStep(wasPlaying ? L("Spúšťam rádio...", "Spouštím rádio...", "Starting radio...")
                          : L("Hotovo", "Hotovo", "Ready"), 100);
  UI::bootEnd(1200);                       // pruh dobehne, chvíľu je vidieť

  if (wasPlaying) playStation(current);
  else            showPlayingScreen();
  if (portalShown) { qrMode = 0; showQrScreen(); }   // nová WiFi: ukáž, kde je web (v11.12)
  lastActivity = millis();
}

void loop() {
  Ota::loop();
  Backup::loop();
  if (Ota::busy()) {                       // aktualizácia: displej patrí jej
    WebUI::loop();
    return;
  }
  AudioPlayer::loop();
  handleInput();
  WebUI::loop();
  {                                        // oznam z webu (v11.7) – hneď, nie raz za sekundu
    String t;
    if (Announce::take(t)) startAnnounce(t);
  }
#if ROOM_SENSOR
  RoomSensor::loop();
#endif
  sleepLoop();
  powerOffLoop();
  backlightLoop();
  if (!asleep) {                           // zhasnutý displej netreba kresliť
    UI::animateWeather();
    UI::animateAircraft();
    UI::animateSpace();
    UI::animateCalendar();
    UI::animateSaver();
    UI::animateIssAlert();
    UI::animateAnnounce();
  }

  static uint32_t lastSlow = 0;
  uint32_t now = millis();

  if (saveAt && now > saveAt) { saveAt = 0; saveSettings(); }
  Stats::loop();

  if (now - lastSlow > 1000) {          // pomalé úlohy raz za sekundu
    lastSlow = now;
    UI::updateWifi(WifiSetup::rssi(), WifiSetup::connected());
    showSleepCountdown();
    UI::updateClock(Clock::timeStr().c_str(), Clock::dateStr().c_str());

    static String lastIp;                  // IP sa môže zmeniť po výpadku WiFi
    String ip = WifiSetup::connected() ? WifiSetup::ip() : String(L("bez WiFi", "bez WiFi", "no WiFi"));
    if (ip != lastIp) { lastIp = ip; UI::setAddress(ip.c_str()); }

    if (screen == Screen::Playing && !offStart) {   // počas "Vypínam..." nekresli
      String t = AudioPlayer::streamTitle();
      if (t != lastTitle) { lastTitle = t; UI::updateTitle(t.c_str()); }
    }

    // Nové počasie z úlohy na pozadí
    Weather::Data w = Weather::get();
    if (w.gen != weatherGen) {
      weatherGen = w.gen;
      UI::setWeather(w, Weather::place().c_str());
    }

#if ROOM_SENSOR
    static uint32_t roomGen = 0;
    if (RoomSensor::get().gen != roomGen) {
      roomGen = RoomSensor::get().gen;
      UI::setRoom(RoomSensor::get());
    }
#endif

    // Štatistiky počúvania (v11.12): sekunda sa počíta, len keď stanica naozaj hrá
    Stats::tick(playing && !radioOff && AudioPlayer::streaming(),
                curName(), curUrl());
    if (screen == Screen::Qr && now - screenSince > QR_MAX_MS) showPlayingScreen();
    catalogLoop();                           // katalóg staníc (v11.13)

    // Po 30 s nečinnosti v zozname sa vráť na "Práve hrá"
    if ((screen == Screen::List || screen == Screen::Menu) && now - lastActivity > 30000)
      showPlayingScreen();

    // Nové lietadlá z úlohy na pozadí
    if (Aircraft::gen() != airGen) {
      Aircraft::get(airBuf);
      airGen = airBuf.gen;
      UI::setAircraft(airBuf);
    }

    // Upozornenie na prelet ISS (od verzie 10)
    {
      IssCalc::Pass p;
      bool test;
      if (Clock::valid() && IssAlert::poll(time(nullptr), p, test)) startIssAlert(p, test);
      if (screen == Screen::IssAlert &&
          (time(nullptr) > alertPass.los + 20 ||
           (alertTestEnd && (int32_t)(millis() - alertTestEnd) > 0)))
        endIssAlert();
    }
    if (screen == Screen::Announce && millis() - annShownMs > ANN_MAX_MS) endAnnounce();
    bool alerting = screen == Screen::IssAlert || screen == Screen::Announce;

    // Pripomienky (v11.11)
    {
      Reminder::Item ri;
      if (Clock::valid() && Reminder::poll(time(nullptr), ri)) startReminder(ri);
      reminderLoop();
    }

    seniorLoop(alerting);                  // režim pre seniorov (v11.14)

    // Plánované prepnutie stanice (v11.5)
    {
      Schedule::Item it;
      if (Clock::valid() && Schedule::poll(time(nullptr), it)) runSchedule(it);
      if (noticeUntil && (int32_t)(millis() - noticeUntil) >= 0) {
        noticeUntil = 0;
        if (screen == Screen::Playing && !offStart) showPlayingScreen();
      }
    }

    // Nočný režim: po NIGHT_AWAKE_S s nečinnosti stlm displej, ukáž veľké hodiny
    isNight = nightNowCalc();
    if (!isNight) dimmed = false;
    else if (!asleep && now - lastActivity > NIGHT_AWAKE_S * 1000UL) dimmed = true;
    if (nightTestUntil && (int32_t)(nightTestUntil - now) <= 0) nightTestUntil = 0;
    bool wantNight = nightTestUntil || (isNight && nightClk() && (asleep || dimmed));
    if (wantNight && screen != Screen::Night && !alerting) showNightScreen();
    if (!wantNight && screen == Screen::Night) showPlayingScreen();   // ráno

    // Po nastavenej dobe nečinnosti ukáž počasie / lietadlá / vesmír / meniny
    bool idle = !asleep && idleMaskNow() &&
                ((weatherIdleS && now - lastActivity > weatherIdleS * 1000UL) ||
                 (radioOff && now - lastActivity > OFF_IDLE_MS));
    if (screen == Screen::Playing && idle) showIdleScreen(false);
    // Viac obrazoviek: striedajú sa každých IDLE_ALTERNATE_S sekúnd
    bool rotating = screen == Screen::Weather || screen == Screen::Aircraft ||
                    screen == Screen::Space || screen == Screen::Calendar;
    if (idle && rotating && now - screenSince > IDLE_ALTERNATE_S * 1000UL)
      showIdleScreen(true);

    // Šetrič obrazovky po disp.saverMin minútach (v noci s hodinami nie)
    if (!asleep && !radioOff && !wantNight && !alerting && disp.saver && disp.saverMin && !saverFail &&
        screen != Screen::List && screen != Screen::Menu && screen != Screen::Qr &&
        now - lastActivity > disp.saverMin * 60000UL) {
      uint8_t k = pickSaver();
      if (screen != Screen::Saver || k != saverKind) showSaverScreen(k);
    }
  }
}
