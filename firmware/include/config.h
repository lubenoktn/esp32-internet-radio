#pragma once
// ============================================================
//  Konfigurácia hardvéru – Internetové rádio (ESP32-S3)
// ============================================================

// Verzia firmvéru (ukáže sa na webe v záložke Systém)
#define FW_VERSION    "11.15.1" FW_VARIANT

// ---------- Variant so senzorom AHT20 (voliteľný, docs/aht20.md) ----------
// 0 = hlavný firmvér (senzor v ňom nie je). Zapína ho len prostredie
// esp32s3-aht20 v platformio.ini, tu to nemeň.
#ifndef ROOM_SENSOR
#define ROOM_SENSOR   0
#endif
#if ROOM_SENSOR
#define FW_VARIANT    "-AHT20"
#define PIN_ROOM_SDA   8
#define PIN_ROOM_SCL   9
#define ROOM_REFRESH_S 10     // ako často merať (s)
#else
#define FW_VARIANT    ""
#endif

// ---------- Rotačný enkodér KY-040 ----------
#define PIN_ENC_CLK   10
#define PIN_ENC_DT    11
#define PIN_ENC_SW    12
// Ak sa pri otáčaní pohybuje kurzor opačným smerom, zmeň na 1
#define ENC_REVERSE   0
// Počet impulzov na jeden "cvak" (KY-040 má zvyčajne 4 stavy na cvak)
#define ENC_STEPS_PER_DETENT 4

// ---------- Displej ST7789 (SPI) ----------
#define PIN_TFT_SCLK  18   // SCL
#define PIN_TFT_MOSI  17   // SDA
#define PIN_TFT_RST   16   // RES
#define PIN_TFT_DC    15   // DC
#define PIN_TFT_BL     7   // BLK (podsvietenie)
#define PIN_TFT_CS    -1   // modul nemá CS pin

// Rozlíšenie displeja – nastav podľa svojho modulu:
//   1.3" / 1.54"  -> 240 x 240
//   2.0"          -> 240 x 320
//   1.14"         -> 135 x 240
// Tvoj modul: MJ130T-240240 (1.3", 240x240)
#define TFT_WIDTH     240
#define TFT_HEIGHT    240
// Otočenie: 0..3 (každé o 90°)
#define TFT_ROTATION  1
// Moduly bez CS pinu potrebujú SPI_MODE3. Ak displej ostane čierny,
// skús SPI_MODE0.
#define TFT_SPI_MODE  SPI_MODE3
#define TFT_SPI_FREQ  40000000

// ---------- Zosilňovač MAX98357A (I2S, od verzie 9 naozaj hrá) ----------
// Zapojenie: BCLK->4, LRC->5, DIN->6, Vin->5V, GND->G
// GAIN nechaj nezapojený (9 dB). SD nezapojený = hrá (L+R)/2.
#define PIN_I2S_BCLK   4
#define PIN_I2S_LRC    5
#define PIN_I2S_DOUT   6

// 1 = skutočné prehrávanie (funguje aj bez pripojeného modulu – len nič nepočuť)
// 0 = stará atrapa z verzie 8 (zvuk nehrá, názov skladby zisťuje sama)
#define AUDIO_ENABLED  1
// Ako dlho čakať na odpoveď stanice (ms)
#define AUDIO_TIMEOUT_MS 4000
// 1 = vypisuj do Serial monitora podrobnosti knižnice (pri hľadaní chýb)
#define AUDIO_DEBUG    0

// ---------- WiFi ----------
// Názov WiFi siete, ktorú rádio vytvorí pri prvom nastavení
#define WIFI_AP_NAME     "Radio-Setup"
#define WIFI_AP_PASSWORD ""          // prázdne = bez hesla
#define WIFI_CONNECT_TIMEOUT_S 20
#define WIFI_PORTAL_TIMEOUT_S  300

// ---------- Ovládanie ----------
#define BTN_LONG_PRESS_MS     800    // dlhé stlačenie
#define BTN_WIFI_RESET_MS     5000   // podržanie = vymazanie WiFi
#define VOLUME_MAX            21
#define VOLUME_DEFAULT        10
// Krivka hlasitosti (v11.8): hlasitosť v dB pre každý krok 0..VOLUME_MAX.
// Rovnaký krok ~2,2 dB = ucho vníma rast rovnomerne (krok 1 je potichu,
// ale počuť). 0 dB = plná hlasitosť. Krok 0 je vždy ticho. Keď chceš
// tichšie minimum, zníž prvé číslo (napr. -50) a ostatné rozlož rovnomerne.
#define VOLUME_DB_TABLE  { -99.0f, \
    -44.0f, -41.8f, -39.6f, -37.4f, -35.2f, -33.0f, -30.8f, -28.6f, -26.4f, -24.2f, \
    -22.0f, -19.8f, -17.6f, -15.4f, -13.2f, -11.0f,  -8.8f,  -6.6f,  -4.4f,  -2.2f, \
      0.0f }
#define START_VOL_DEFAULT     6     // hlasitosť po zapnutí (v11.3)
#define START_VOL_LAST        255   // = hrať s poslednou hlasitosťou

// ---------- Dátum a čas (NTP) ----------
// Europe/Bratislava: SEČ / SELČ, prepínanie poslednú nedeľu v marci a októbri
#define TZ_INFO        "CET-1CEST,M3.5.0,M10.5.0/3"
#define NTP_SERVER_1   "sk.pool.ntp.org"
#define NTP_SERVER_2   "pool.ntp.org"

// ---------- Webová stránka rádia ----------
// Stránka je na http://radio.local alebo na IP adrese zobrazenej na displeji
#define MDNS_NAME      "radio"
#define MAX_STATIONS   60

// ---------- Názov skladby (ICY metadáta) ----------
// So zapnutým zvukom ho posiela priamo stream. Len pri AUDIO_ENABLED 0
// si ho rádio zisťuje krátkym pripojením každých META_POLL_S sekúnd.
#define META_POLL_S    20

// ---------- Počasie (Open-Meteo, bez registrácie) ----------
// Predvolené miesto – zmeníš ho na webovej stránke rádia
#define WEATHER_DEFAULT_LAT   48.1486f
#define WEATHER_DEFAULT_LON   17.1077f
#define WEATHER_DEFAULT_NAME  "Bratislava"
#define WEATHER_REFRESH_MIN   15     // ako často sťahovať (minúty)
// Po koľkých sekundách nečinnosti na "Práve hrá" sa ukáže počasie
// (predvolené; dá sa zmeniť na webe, 0 = nikdy)
#define WEATHER_IDLE_S_DEFAULT 60
#define WEATHER_FPS           25     // snímky animácie za sekundu
#define BTN_DOUBLE_CLICK_MS   350    // max. pauza medzi kliknutiami dvojkliku

// ---------- Lietadlá v okolí (ADS-B, bez registrácie) ----------
// Údaje: api.adsb.lol (záloha opendata.adsb.fi). Poloha = miesto z počasia.
#define AIR_RADIUS_KM_DEFAULT 50     // okruh (km); zmeníš na webe
#define AIR_RADIUS_KM_MAX     250
#define AIR_REFRESH_S         15     // ako často sťahovať, kým je obrazovka zapnutá
#define AIR_FPS               15     // snímky radaru za sekundu
#define IDLE_ALTERNATE_S      30     // režim "striedať": po koľkých s prepnúť

// ---------- Vesmír a meniny (od verzie 6) ----------
// Mesiac, Slnko a prelety ISS sa počítajú v rádiu. Dráha ISS (TLE) sa sťahuje
// z celestrak.org raz za 12 h a ukladá sa do flash.
#define SPACE_FPS             20     // snímky animácie Mesiaca a oblohy
#define CAL_FPS               12     // snímky listu kalendára
// Čo sa strieda po nečinnosti (bity): 1 počasie, 2 lietadlá, 4 vesmír, 8 meniny
#define IDLE_MASK_DEFAULT     1

// ---------- Aktualizácia cez WiFi (od verzie 7) ----------
// Web: záložka Systém -> nahrať firmware.bin
// VS Code: prostredie "esp32s3-wifi" -> Upload (viď platformio.ini)
#define OTA_PORT        3232
// Heslo pre nahrávanie z VS Code. Prázdne = bez hesla. Ak ho nastavíš,
// odkomentuj aj upload_flags = --auth=... v platformio.ini (rovnaké heslo).
#define OTA_PASSWORD    ""
// Nová verzia sa považuje za funkčnú, keď beží toľko sekúnd bez pádu.
// Ak sa dovtedy OTA_MAX_CRASHES-krát zrúti, rádio sa vráti k predošlej.
#define OTA_CONFIRM_S   60
#define OTA_MAX_CRASHES 3

// ---------- Uspávanie (od verzie 7) ----------
// Nastavuje sa dlhým stlačením na "Práve hrá" (menu) alebo na webe.
// Poslednú minútu sa hlasitosť postupne stíši, potom rádio prestane hrať
// a zhasne displej. Otočenie alebo stlačenie enkodéra displej znova zapne.
#define SLEEP_FADE_S    60     // ako dlho sa na konci stišuje (s)
#define SLEEP_MAX_MIN   180    // max. čas z webu (min)

// ---------- Nočný režim a šetrič obrazovky (od verzie 8) ----------
// Všetko sa nastavuje na webe (Moje stanice -> Displej). Tu sú predvolené hodnoty.
#define NIGHT_FROM_DEFAULT   (22 * 60)        // 22:00 (minúty od polnoci)
#define NIGHT_TO_DEFAULT     (6 * 60 + 30)    // 6:30
#define NIGHT_BRI_DEFAULT    15     // jas v noci (%), 0 = displej zhasne
#define DAY_BRI_DEFAULT      100    // jas cez deň (%)
#define NIGHT_AWAKE_S        30     // v noci: po dotyku svieti naplno toľko sekúnd
#define SAVER_DEFAULT        4      // 0 vypnutý, 1 sneh, 2 hviezdy, 3 analógové hodiny, 4 striedať
#define SAVER_MIN_DEFAULT    10     // šetrič po N minútach nečinnosti (0 = nikdy)
#define SAVER_SWITCH_MIN     5      // pri striedaní: po koľkých minútach ďalší šetrič
