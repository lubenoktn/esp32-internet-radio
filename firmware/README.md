# Internetové rádio – ESP32-S3

Firmvér pre ESP32-S3 s displejom ST7789 1.3" 240×240 (MJ130T-240240) a enkodérom KY-040.
Zvuk ide cez I2S zosilňovač MAX98357A (od verzie 9).

## Zapojenie

| Diel | Pin modulu | ESP32-S3 |
|---|---|---|
| Enkodér KY-040 | CLK / DT / SW | 10 / 11 / 12 |
| | + / GND | 3V3 / G |
| Displej ST7789 | SCL / SDA | 18 / 17 |
| | RES / DC / BLK | 16 / 15 / 7 |
| | VCC / GND | 3V3 / G |
| MAX98357A | BCLK / LRC / DIN | 4 / 5 / 6 |
| | Vin / GND | 5Vin / G (pozor na prepojku IN-OUT, pozri „Keď zvuk nehrá“) |

Všetky piny sú v `include/config.h`.

Voliteľný variant so senzorom teploty a vlhkosti AHT20 (SDA 8, SCL 9) je samostatné prostredie `esp32s3-aht20` v `platformio.ini`. Jeho kód (`src/room_*`, bloky `#if ROOM_SENSOR`) sa do hlavného firmvéru neprekladá. Návod: [docs/aht20.md](../docs/aht20.md).

## Novinky vo verziách 11.5 – 11.15

Podrobnosti ku každej funkcii sú v [návode](../docs/navod.md) a na webe rádia v záložke **Návod**.

| Verzia | Čo pribudlo |
|---|---|
| **11.15** | Záložka **🖥 Displej** na webe: obraz displeja naživo (kópia v PSRAM, posiela sa stlačený len keď je záložka otvorená) a **virtuálny gombík** – otočenie, klik, 2× klik, podržať; koliesko myši, šípky, Enter, ťahanie prstom. `src/shadow_tft.h`, `src/screen_web.*` |
| **11.14** | **Režim pre seniorov** (záložka 👵 Senior): lieky so záznamom, hovoriace hodiny, veľké písmo, jednoduchý režim, minimálna hlasitosť, rodinný kalendár iCal, nočné svetlo. `src/senior.*`, `src/family_cal.*` |
| **11.13** | **Katalóg žánrov a krajín na rádiu** (menu → Katalóg staníc), skúška stanice a uloženie podržaním, predvolene aj exotické krajiny; 11.13.1 záložné servery a dôvod chyby na displeji. `src/catalog.*` |
| **11.12** | **QR kód webu** na displeji (aj QR na pripojenie k Radio-Setup), posúvacie menu; **štatistiky počúvania** (záložka 📊). `src/qrcodegen.*`, `src/stats.*` |
| **11.11** | **Pripomienky** – jednorazové / opakované, gong + hlas + text, potvrdenie klikom, opakovanie nepotvrdených. `src/reminder.*` |
| **11.10** | Oprava lietadiel: HTTPS (mbedTLS) buffery sa berú z PSRAM, lebo vnútornej RAM bolo málo. Pomáha aj počasiu, ISS a hláškam. `src/tls_mem.*` |
| **11.9** | **Záloha a obnova nastavení** (Systém → 💾): jeden JSON so stanicami a nastaveniami, bez WiFi. `src/backup.*` |
| **11.8** | **Rovnomerná hlasitosť** – vlastná tabuľka `VOLUME_DB_TABLE` v `config.h`, krok 2,2 dB. |
| **11.7** | **Oznam z webu** – gong (`announce`), Google TTS v jazyku rozhrania, text veľkým písmom; rýchle hlášky. `src/announce.*` |
| **11.6** | **Bootovacia obrazovka** s ekvalizérom, verziou a priebehom štartu. `src/boot_screen.*` |
| **11.5** | **Plánované prepnutie stanice** – jednorazovo / v dni týždňa, voliteľne aj zapne rádio (max. 12 plánov). `src/schedule.*` |

Verzie 11.5 – 11.15 sú preložené a otestované v počítači, ale nie všetky ešte na skutočnom rádiu.

## Novinky vo verzii 11.4

- **Návod na webe**: nová záložka **Návod** (SK / CZ / EN podľa jazyka stránky) – ovládanie gombíkom, vypnutie, uspávanie, nočný režim a šetrič, ISS, stanice, WiFi a aktualizácia. Ten istý návod je v [docs/navod.md](../docs/navod.md).
- Záložky na webe sa na úzkom mobile zalomia do dvoch riadkov.

## Novinky vo verzii 11.3

- **Hlasitosť po zapnutí**: na webe pod uspávaním (🔊 Hlasitosť po zapnutí). Rádio po zapnutí prúdu aj po zapnutí gombíkom začne hrať touto hlasitosťou, aby nezačalo hučať. Predvolene 6, voľba „ako naposledy“ vráti pôvodné správanie.

## Novinky vo verzii 11.2

- Po vypnutí sa obrazovky začnú striedať hneď. Na „Práve hrá“ je namiesto hlasitosti nápis **VYPNUTÉ – otoč doprava = zapnúť**.

## Novinky vo verzii 11.1 – vypnutie rádia

- **Vypnutie gombíkom**: na „Práve hrá“ stiahni hlasitosť na 0 a otoč ešte raz doľava. Objaví sa okno **„Vypínam…“** s pruhom (3 s). Keď medzitým otočíš doprava, rádio hrá ďalej; inak sa vypne.
- **Vypnuté rádio** nehrá, ale displej ďalej svieti a hneď začne striedať obrazovky (počasie, lietadlá, vesmír, meniny podľa nastavenia vo Vesmíre; ak nie je zaškrtnuté nič, striedajú sa všetky). Šetrič sa vtedy nespúšťa, nočný režim funguje ako predtým.
- **Zapnutie**: otoč gombíkom **doprava** (na Práve hrá alebo na počasí), alebo vyber stanicu, alebo menu → Hrať, alebo na webe ▶ Hrať. Hrá sa s hlasitosťou, akú si mal pred stiahnutím.
- Položka **Vypnúť** je aj v menu (podržanie gombíka) a na webe (tlačidlo ⏻ Vypnúť).
- Vypnuté rádio ostane vypnuté aj po výpadku prúdu.
- **ISS upozornenie** pri vypnutom rádiu: len na displeji, bez hlasu (tlačidlo „Vyskúšať“ na webe hovorí vždy).

## Novinky vo verzii 11 – jazyky SK / CZ / EN a český kalendár

- **Jazyk rozhrania**: slovenčina, čeština alebo angličtina. Platí pre displej, webovú stránku aj hlasovú hlášku o prelete ISS (Google TTS hovorí v zvolenom jazyku). Prepína sa na webe vpravo hore (SK / CZ / EN) alebo v záložke **Systém → Jazyk a kalendár**. Displej sa prekreslí hneď.
- **Kalendár menín a sviatkov**: slovenský (meniny + sviatky SR) alebo český (jmeniny + svátky ČR: 28. 9., 6. 7., 17. 11. … sú voľno). Nastavuje sa **nezávisle od jazyka** – napr. anglické rozhranie s českým kalendárom. Prepínač je aj priamo v záložke Vesmír pri meninách.
- Pri anglickom jazyku sa mená z kalendára ukazujú, ako sú (anglický kalendár menín neexistuje); názvy sviatkov, dni a mesiace sú po anglicky.
- Displej už vie aj české znaky (ř, ů, ě, Ř, Ů…).
- Vlastný text hlášky ISS je jeden pre všetky jazyky – ak ho máš vyplnený a prepneš jazyk, prepíš ho (alebo nechaj prázdny, potom sa použije predvolený text v zvolenom jazyku).
- Nastavenie sa uloží v rádiu (NVS `radio` / `lang`, `cal`), po aktualizácii firmvéru ostáva slovenčina a slovenský kalendár, kým to nezmeníš.
- Český zoznam mien: balík [namedays-cs](https://www.npmjs.com/package/namedays-cs) (MIT), vygenerovaný do `src/calendar_data_cz.h` nástrojom `tools/genmeniny.py`.

## Novinky vo verzii 9 – zvuk

- Rádio **naozaj hrá** cez MAX98357A. Knižnica [ESP32-audioI2S](https://github.com/schreibfaul1/ESP32-audioI2S) 4.0.1: MP3, AAC/AAC+, **HLS (.m3u8)**, FLAC, Opus, Vorbis, playlisty .m3u/.pls/.asx, http aj https.
- **Hlasitosť** 0–21 gombíkom na „Práve hrá“ aj posuvníkom na webe, ukladá sa.
- **Názov skladby** prichádza priamo zo streamu (ICY metadáta), už sa nezisťuje každých 20 s.
- Kým sa stanica pripája, namiesto skladby je „Pripájam sa...“. Keď stanica vypadne, rádio sa pripojí znova samo (3 s, 6 s, 12 s … najviac každú minútu).
- **Uspávanie**: poslednú minútu sa zvuk postupne stíši, potom rádio prestane hrať.
- Rádio funguje aj **bez pripojeného zosilňovača** (len nič nepočuť). Stará „atrapa“ z verzie 8 sa dá vrátiť cez `AUDIO_ENABLED 0` v `config.h`.
- Sieť a zvuk obsluhuje vlastná úloha na pozadí, takže zvuk neseká, keď sa kreslí radar alebo šetrič.
- **Nová platforma:** projekt prešiel na [pioarduino](https://github.com/pioarduino/platform-espressif32) (Arduino core 3.3, ESP-IDF 5.5) – zvuková knižnica to vyžaduje. Prvý Build stiahne nové nástroje (pár minút).
- Hlasnejší zvuk: pin **GAIN** na MAX98357A – nezapojený 9 dB, na GND 12 dB, cez odpor 100 kΩ na GND 15 dB.

## Novinky vo verzii 8 – nočný režim a šetrič obrazovky
Nastavuje sa na webe: **Moje stanice → Displej / Nočný režim / Šetrič obrazovky**.

**Nočný režim** (predvolene 22:00 – 6:30, jas 15 %)
- V noci po 30 s nečinnosti displej plynulo stmavne a ukáže veľké hodiny, dátum a teplotu.
- Otočenie alebo stlačenie enkodéra ho rozsvieti naplno. Prvý dotyk len rozsvieti, nič nezmení.
- Po uspaní (časovač) ostanú v noci svietiť stlmené hodiny. Jas v noci 0 % = displej úplne zhasne.
- Pri posune jasu na webe displej na 4 s ukáže nový jas. „Ukázať na 20 s“ predvedie nočné hodiny.
- Cez deň sa dá nastaviť aj jas (5 – 100 %).

**Šetrič obrazovky** (predvolene „striedať“, po 10 min nečinnosti)
- Padajúci sneh (vločky padajú aj cez hodiny a na zemi pribúda sneh), hviezdna obloha
  s Mesiacom v skutočnej fáze a padajúcimi hviezdami, analógové hodiny s dátumom a teplotou.
- Keď podľa počasia sneží, šetrič je sám od seba sneh (hustota podľa toho, ako veľmi sneží).
- Šetrič nahradí striedanie počasia / lietadiel / vesmíru / menín. Dotyk enkodéra = späť na Práve hrá.
- Nové nastavenia sa ukladajú vedľa starých – stanice, WiFi ani nič iné sa nemaže.

## Novinky vo verzii 7 – uspávanie a aktualizácia cez WiFi

### Uspávanie
- Na „Práve hrá“ **podrž tlačidlo** enkodéra → otvorí sa **menu**: *Stop / Hrať*, *Uspať o 15 / 30 / 45 / 60 / 90 min*, *Zrušiť*, *Späť*. Otáčaním vyberáš, klikom potvrdíš.
- Kým uspávanie beží, na „Práve hrá“ vpravo nad hlasitosťou je odpočet **Uspávanie 23 min**.
- Poslednú minútu sa hlasitosť **postupne stišuje**, potom rádio prestane hrať a **displej zhasne**.
- Otočenie alebo stlačenie enkodéra displej znova zapne (prvý dotyk nič iné neurobí). Hrať začne dlhým stlačením → Hrať, alebo výberom stanice.
- Na webe je uspávanie pod hlasitosťou (aj 2 h) s odpočtom.
- Ak rádio po uspaní vypneš zo zásuvky, po zapnutí hrá ďalej ako zvyčajne.
- Stop / play na ostatných obrazovkách (počasie, lietadlá…) ostáva na dlhom stlačení ako doteraz.

### Aktualizácia cez WiFi

Nový firmvér už netreba nahrávať káblom. Sú dve cesty:

**A) Z webovej stránky rádia** (napr. aj z notebooku v inej izbe)
1. Vo VS Code klikni **Build** (✓). Hotový súbor je v priečinku projektu:
   `internet-radio\.pio\build\esp32s3\firmware.bin`
2. Otvor `http://radio.local` → záložka **Systém** → vyber `firmware.bin` → **Nahrať do rádia**.
3. Na webe aj na displeji ide pruh s percentami. Po dokončení sa rádio samo reštartuje a web ukáže novú verziu.

Stránka súbor najprv skontroluje (je to program pre ESP32-S3? je to naozaj firmvér rádia? zmestí sa?) a ukáže jeho verziu. Nepustí nahrať napr. `bootloader.bin`, `partitions.bin` ani `littlefs.bin`.

**B) Priamo z VS Code cez WiFi**
1. Dole v modrej lište klikni na `env:esp32s3` a vyber **`env:esp32s3-wifi`** (alebo ikona PlatformIO → Project Tasks → *esp32s3-wifi* → Upload).
2. Klikni **Upload** (→). Program sa nahrá na `radio.local` cez WiFi, displej ukazuje priebeh.
3. Späť na kábel: vyber znova `env:esp32s3`.

Ak by Windows ukázal okno brány firewall pre **Python**, povoľ ho pre súkromnú sieť (rádio sa pri nahrávaní pripája späť na počítač). Ak `radio.local` nefunguje, napíš do `platformio.ini` namiesto neho IP adresu z displeja (`upload_port = 192.168.x.x`).

**Bezpečnosť aktualizácie**
- Nový program sa zapisuje do druhej, voľnej časti pamäte. Rádio sa naň prepne, až keď je celý a prejde kontrolou SHA-256. Ak sa prenos preruší (WiFi, zavretý prehliadač), rádio beží ďalej so starou verziou.
- Ak by sa nová verzia pri štarte 3× za sebou zrútila, rádio sa samo vráti k predchádzajúcej a na webe to napíše.
- V záložke Systém je aj tlačidlo **Vrátiť predchádzajúcu verziu** a **Reštartovať rádio**.
- Stanice, WiFi, hlasitosť a všetky nastavenia sú v inej časti pamäte – aktualizácia ich nemení.

**Prvýkrát** treba verziu 7 nahrať ešte **káblom** (obyčajný Upload) – verzia 6 nahrávanie cez WiFi nepozná. Rozdelenie pamäte sa nemení, nič sa nevymaže.

Voliteľné heslo pre nahrávanie z VS Code: `OTA_PASSWORD` v `include/config.h` + `upload_flags = --auth=...` v `platformio.ini`. Verzia firmvéru je v `FW_VERSION` (config.h) – pri vlastných úpravách ju zvýš, nech na webe vidíš, ktorá beží.

## Novinky vo verzii 6

- **Meniny a sviatky** – oficiálny slovenský menný kalendár a sviatky SR sú priamo v rádiu (bez internetu). Na „Práve hrá“ sa vľavo hore strieda číslo stanice s menami („Meniny: Oldrich“) a so sviatkom. Nová obrazovka **Meniny**.
- **Vesmír** – nová obrazovka: Mesiac s aktuálnou fázou (kreslený, s hviezdami a meteormi), východ a západ Slnka, dĺžka dňa a **najbližší prelet ISS** nad tebou vrátane toho, či bude vidieť voľným okom.
- **Diakritika na displeji** – „Rádio Žilina“, „Štvrtok“, „Hlasitosť“ sa už píšu s mäkčeňmi a dĺžňami (slovenské aj české znaky).
- Web: nová záložka **Vesmír** (meniny na 7 dní, hľadanie mena, fázy Mesiaca, Slnko, tabuľka preletov ISS) a nastavenie, ktoré obrazovky sa po nečinnosti striedajú.

**Nahratie verzie 6:** stačí obyčajný **Upload**. Zoznam staníc, WiFi, hlasitosť, miesto počasia aj nastavenia lietadiel **zostanú** (rozdelenie pamäte je rovnaké ako vo verzii 5).

## Pamäť – doska ESP32-S3 N16R8 (od verzie 5)

Firmvér je nastavený pre dosku **N16R8**: 16 MB flash a 8 MB PSRAM.
- Program má teraz k dispozícii **6,25 MB** (predtým 1,25 MB, bol plný na 92 %).
- Na stanice zostáva 3,4 MB (LittleFS).
- PSRAM je zapnutá; veľké obrázky (ikona počasia, radar) sa ukladajú do nej automaticky.

**Prvé nahratie verzie 5 (raz):**
- Netreba nič mazať, stačí obyčajný **Upload**.
- WiFi, hlasitosť, posledná stanica, miesto počasia a nastavenia lietadiel **zostanú**.
- **Zoznam staníc sa raz vráti na predvolený**, lebo sa presunul na iné miesto vo flash. Pred nahratím si zapíš svoje stanice a potom ich znova pridaj cez webovú stránku.
- Ak by rádio po nahratí robilo čudné veci, urob v PlatformIO raz **Erase Flash** (Project Tasks → esp32s3 → Platform → Erase Flash) a potom znova Upload. Vtedy treba znova nastaviť aj WiFi.

**Kontrola:** v Serial Monitore sa po štarte vypíše riadok
`[pamat] flash 16 MB, PSRAM OK 8192 kB ...`. Ak je tam `PSRAM NENAJDENA`, doska nie je N16R8 (alebo má iný typ PSRAM) a treba to povedať.

## Inštalácia (raz)

1. Nainštaluj **Visual Studio Code**.
2. V ňom Extensions (Ctrl+Shift+X) → nainštaluj **PlatformIO IDE**. Počkaj, kým sa dokončí (môže trvať pár minút), a reštartuj VS Code.
3. Windows: ak počítač dosku nevidí, nainštaluj ovládač **CP210x** alebo **CH340** (podľa čipu na doske).

## Otvorenie a nahratie

1. Stiahni repozitár (Code → Download ZIP) alebo `git clone`.
2. VS Code → **File → Open Folder** → vyber priečinok `firmware`. PlatformIO si sám stiahne knižnice.
3. Pripoj dosku USB káblom (port označený **COM** alebo **UART**).
4. V dolnej modrej lište klikni:
   - ✓ **Build** – preloží program,
   - → **Upload** – nahrá do dosky,
   - 🔌 **Serial Monitor** – výpisy z dosky.

Ak upload hlási, že sa nevie pripojiť: podrž tlačidlo **BOOT**, stlač a pusti **RST**, potom pusti BOOT a skús Upload znova.

## Prvé spustenie – nastavenie WiFi

1. Na displeji sa objaví „Nastav WiFi: pripoj sa k sieti Radio-Setup“.
2. Mobilom sa pripoj k WiFi **Radio-Setup**. Otvorí sa stránka (ak nie, choď na `http://192.168.4.1`).
3. Klikni **Configure WiFi**, vyber svoju sieť, zadaj heslo, ulož.
4. Rádio sa pripojí a zobrazí stanicu. WiFi si pamätá aj po vypnutí.

## Ovládanie

| Obrazovka | Otočenie | Klik | Dvojklik | Dlhé stlačenie |
|---|---|---|---|---|
| Práve hrá | hlasitosť | zoznam staníc | **počasie** | **menu** (stop / hrať, uspávanie) |
| Menu | výber položky | potvrdiť | – | späť |
| Počasie | späť (+ hlasitosť) | späť na Práve hrá | **lietadlá** | stop / play |
| Lietadlá | výber lietadla | späť na Práve hrá | **vesmír** | stop / play |
| Vesmír | ďalší prelet ISS | späť na Práve hrá | **meniny** | stop / play |
| Meniny | listovanie po dňoch | späť na Práve hrá | späť | stop / play |
| Zoznam staníc | výber stanice | prehrať | | späť na Práve hrá |
| kdekoľvek | | | | **podržať 5 s** = vymazať WiFi a nastaviť znova |

Na obrazovke „Práve hrá“ sa klik vykoná s malým oneskorením (cca 0,35 s), lebo rádio čaká, či nepríde druhý klik (dvojklik).

Stanice pridávaš a mažeš cez webovú stránku rádia (pozri nižšie).

Posledná stanica a hlasitosť sa ukladajú a po zapnutí sa obnovia.

## Keď niečo nesedí

### Test enkodéra
Drž stlačené tlačidlo enkodéra a stlač **RST** na doske (alebo zapni napájanie). Tlačidlo drž, kým sa neobjaví obrazovka **TEST ENKODERA**. Ukazuje:
- **CLK / DT**: pri pomalom otáčaní sa majú meniť medzi 0 a 1,
- **SW**: 1 = pustené, 0 = stlačené,
- **kroky / cvaky**: počítadlá otáčania,
- to isté sa vypisuje aj do Serial Monitora.

Z testu sa dostaneš stlačením RST.


- **Displej je čierny:** v `config.h` skús `TFT_SPI_MODE` zmeniť na `SPI_MODE0`. Skontroluj, či svieti podsvietenie (BLK).
- **Obraz je posunutý alebo orezaný:** nastav `TFT_WIDTH` / `TFT_HEIGHT` podľa svojho displeja (240×240, 240×320, 135×240).
- **Obraz je otočený:** otoč ho na webovej stránke (Displej → Otočenie). `TFT_ROTATION` v `config.h` je len predvolená hodnota.
- **Enkodér ide opačne:** `ENC_REVERSE 1`.
- **Jeden cvak posunie o 2 alebo o pol:** zmeň `ENC_STEPS_PER_DETENT` (2 alebo 4).
- **Stránka radio.local sa neotvorí:** použi IP adresu z displeja a skontroluj, že mobil/PC je v tej istej WiFi (nie v sieti pre hostí).
- **Čas ukazuje `--:--`:** rádio sa nevie dostať na NTP server; skontroluj internet. Časové pásmo je v `config.h` (`TZ_INFO`).
- **Serial Monitor nič neukazuje** a kábel je v porte „USB“: v `platformio.ini` odkomentuj `-DARDUINO_USB_CDC_ON_BOOT=1`.

## Webová stránka rádia – správa staníc

Keď je rádio pripojené k WiFi, má vlastnú webovú stránku. Otvor ju v mobile alebo počítači, ktorý je **v tej istej WiFi sieti**:

- **http://radio.local** (funguje vo Windows 10/11, na iPhone a Macu), alebo
- **IP adresa**, ktorá je na displeji vpravo vedľa „> HRA“ (napr. `http://192.168.1.57`). Na Androide použi radšej IP adresu.

Na stránke:

- **Moje stanice** – zoznam staníc v rádiu. ▶ prepne rádio na stanicu. Tlačidlo **Upraviť poradie** zobrazí ▲ ▼ (posun), ✎ (premenovať) a 🗑 (zmazať).
- **Katalóg** – vyhľadávanie v databáze [radio-browser.info](https://www.radio-browser.info) (desaťtisíce staníc). Vyber krajinu (predvolené Slovensko), prípadne názov alebo žáner, a klikni **+ Pridať**. Tlačidlom ▶ si stanicu najprv vypočuješ priamo v prehliadači.
  Stanice so štítkom **MP3** alebo **AAC** hrajú najistejšie; oranžový štítok (napr. HLS) znamená, že nemusia hrať.
- **Pridať stanicu ručne** – ak poznáš adresu streamu.
- Hore je aj hlasitosť, Stop/Hrať a názov práve hranej skladby.
- **Displej → Otočenie** – otočí obraz o 0°, 90°, 180° alebo 270° (tlačidlá ↺ ↻). Nastavenie sa uloží a platí aj po vypnutí.

Zoznam sa ukladá do pamäte rádia (súbor v LittleFS) a ostane aj po vypnutí. Zmeny sa hneď prejavia na displeji. Max. 60 staníc. Tlačidlo **Obnoviť predvolené stanice** vráti pôvodných 10.

## Názov skladby, dátum a čas

- **Názov skladby** sa zobrazuje na obrazovke „Práve hrá“ (a na webovej stránke). Posiela ho priamo stream. Niektoré stanice názov skladby neposielajú – vtedy je to miesto prázdne.
- **Čas** je v hlavičke displeja, **dátum** vpravo hore na obrazovke „Práve hrá“. Berie sa z internetu (NTP) v pásme Bratislava, letný čas sa prepína sám. Kým sa čas nenačíta (pár sekúnd po pripojení WiFi), ukazuje `--:--`.

Od verzie 6 displej zobrazuje slovenskú (aj českú) diakritiku. Znaky z iných jazykov (napr. maďarské ő) sa ukážu bez diakritiky.

## Počasie

- Údaje sú z **Open-Meteo** (zadarmo, bez registrácie a kľúča), obnovujú sa každých 15 minút.
- Predvolené miesto je **Bratislava**. Zmeníš ho na webovej stránke rádia v záložke **Počasie**: napíš mesto alebo obec, klikni Hľadať a Vybrať. Dá sa zadať aj presná zemepisná šírka a dĺžka.
- Na displeji: **dvojklik** na „Práve hrá“ otvorí obrazovku počasia s animovanou ikonou (slnko, mesiac s hviezdami, oblaky, dážď, sneh, búrka s bleskami, hmla), teplotou, pocitovou teplotou, vetrom, vlhkosťou a predpoveďou na 3 dni.
- Počasie sa ukáže aj samo po 1 minúte bez dotyku enkodéra. Čas (alebo „nikdy“) nastavíš na webe v záložke Počasie, je tam aj tlačidlo „Ukázať teraz“.
- Na obrazovke „Práve hrá“ je vľavo hore malá ikonka a aktuálna teplota.
- Animácia sa kreslí do pamäte (sprite) a na displej ide celá naraz, takže nebliká.

## Lietadlá v okolí (radar)

- Údaje sú z **[adsb.lol](https://adsb.lol)** – verejná sieť prijímačov ADS-B, zadarmo, bez registrácie a kľúča. Keď nefunguje, rádio skúsi záložný **opendata.adsb.fi**.
- Stred okruhu je **to isté miesto ako pri počasí** (zmeníš v záložke Počasie). Okruh je predvolene **50 km**, na webe ho nastavíš od 10 do 200 km.
- Na displeji: **dvojklik** na „Práve hrá“ = počasie, **ďalší dvojklik** = lietadlá. Klik (alebo dvojklik) = späť na „Práve hrá“.
- Obrazovka má tri časti:
  - **vľavo radar** – oranžová bodka v strede si ty, kruhy sú polovica a celý okruh, „S“ = sever hore. Lietadlá sú malé siluety natočené podľa kurzu a medzi obnoveniami sa plynulo posúvajú podľa rýchlosti. Farba = výška: žltá do 1 500 m, zelená do 5 000 m, tyrkysová do 9 000 m, fialová vyššie, sivá na zemi;
  - **vpravo zoznam** najbližších lietadiel: volací znak, vzdialenosť, výška a typ;
  - **dole detail** vybraného lietadla: výška, rýchlosť, kurz, odkiaľ od teba je, šípka hore/dole keď stúpa/klesá.
- **Otáčaním enkodéra** vyberáš lietadlo (v radare dostane oranžový krúžok).
- Zoznam sa sťahuje každých **15 s**, ale **len keď je radar na displeji** (alebo je na webe otvorená záložka Lietadlá) – inak rádio nezaťažuje sieť. Po otvorení obrazovky chvíľu trvá, kým sa objavia prvé lietadlá („Nacitavam“).
- Ukáže sa max. 30 najbližších. Lietadlá na zemi (napr. na letisku Schwechat) sú predvolene skryté, zapneš ich na webe.
- Na webe v záložke **Lietadlá** je aj väčší radar a tabuľka (klik na volací znak otvorí lietadlo na mape globe.adsb.lol).

### Čo sa ukáže po nečinnosti
Na webe v záložke Lietadlá → **Po nečinnosti ukázať**: *počasie* (ako doteraz), *lietadlá*, alebo *striedať* (počasie a lietadlá sa striedajú každých 30 s). Za aký čas nečinnosti sa to stane, sa nastavuje ako doteraz v záložke Počasie.

### Keď lietadlá nejdú
- Na displeji „Server nedostupny“: rádio sa nevie spojiť s adsb.lol ani zálohou, skúša znova každých 20 s. V Serial Monitore uvidíš riadky `[lietadla] ...` s kódom chyby.
- „Ziadne lietadla“: v okruhu práve nič neletí (v noci je to bežné) – zväčši okruh.
- Lietadlá, ktoré nevysielajú ADS-B (niektoré malé a vojenské), v zozname nebudú.

## Štruktúra projektu

```
include/config.h      piny a nastavenia
src/main.cpp          hlavná logika, obrazovky, ovládanie
src/encoder.*         enkodér (prerušenia) a tlačidlo
src/display_ui.*      kreslenie na displej
src/wifi_setup.*      WiFi a konfiguračný portál (WiFiManager)
src/stations.*        zoznam staníc (uložený vo flash), predvolené stanice
src/web_ui.*          webový server, API pre stránku, radio.local
src/web_page.h        samotná webová stránka (HTML/JS)
src/clock.*           dátum a čas (NTP, Europe/Bratislava)
src/text_util.*       odstránenie diakritiky pre displej
src/weather.*         počasie z Open-Meteo (úloha na pozadí), uložené miesto
src/weather_icons.*   kreslenie animovaných ikon počasia
src/weather_screen.*  rozloženie obrazovky Počasie
src/aircraft.*        lietadlá z adsb.lol (úloha na pozadí), okruh, skrývanie na zemi
src/aircraft_screen.* radar, zoznam a detail na obrazovke Lietadlá
src/audio_player.*    prehrávač – ESP32-audioI2S cez I2S (MAX98357A), vlastná úloha na pozadí
src/i18n.*            texty SK / CZ / EN
src/lcd_font*         vlastné písmo s diakritikou
src/namedays.*, calendar_data*.h  meniny a sviatky SK / CZ
src/astro.*, iss*.*   Mesiac, Slnko, ISS (SGP4) a upozornenie pred preletom
src/space_screen.*, calendar_screen.*, saver_screen.*  obrazovky Vesmír, Meniny, šetrič
src/ota.*             aktualizácia cez WiFi
src/boot_screen.*     bootovacia obrazovka
src/schedule.*        plánované prepnutie stanice
src/announce.*        oznamy (gong + hlas + displej)
src/reminder.*        pripomienky
src/backup.*          záloha a obnova nastavení
src/tls_mem.*         HTTPS buffery v PSRAM
src/qrcodegen.*       QR kód (Nayuki, MIT)
src/stats.*           štatistiky počúvania
src/catalog.*         katalóg žánrov a krajín na rádiu
src/senior.*, family_cal.*  režim pre seniorov, rodinný kalendár iCal
src/shadow_tft.h, screen_web.*  kópia displeja a virtuálny gombík pre web
```

## Keď zvuk nehrá

- Na displeji stále „Pripájam sa...“ alebo „Stanica neodpovedá“: stanica je mimo prevádzky alebo zmenila adresu – skús inú, prípadne ju nájdi znova cez vyhľadávanie na webe.
- Displej ukazuje názov skladby, ale je ticho: skontroluj BCLK→4, LRC→5, DIN→6, Vin→5V, GND a reproduktor na svorkách + / −. Hlasitosť nesmie byť 0.
- Ticho a na pine **5Vin** nie je 5 V: na doske ESP32-S3 spoj cínom plôšky **IN-OUT** pri USB konektore – bez nich sa 5 V z USB na pin nedostane.
- Podrobnosti v Serial Monitore: riadky `[audio] ...`. Ešte viac vypíše `AUDIO_DEBUG 1` v `config.h`.
- Praská alebo seká: slabá WiFi (pozri silu signálu v hlavičke displeja) alebo slabý zdroj – zosilňovač berie pri hlasnom zvuku aj 0,5 A z 5 V.

## Meniny a sviatky (od verzie 6)

- Kalendár je **oficiálny slovenský menný kalendár** (Kalendárová komisia MK SR) alebo od verzie 11 **český kalendář jmen** so svátky ČR – prepína sa na webe. Všetko je uložené v rádiu, internet netreba.
- Na „Práve hrá“ sa vľavo hore každých 5 s strieda: číslo stanice → **Meniny: …** → názov sviatku (ak je).
- **Obrazovka Meniny** (dvojklik z obrazovky Vesmír): list kalendára s dnešným dátumom, kto má meniny, sviatok, mená na ďalších 6 dní a koľko dní zostáva do najbližšieho voľna. **Otáčaním** listuješ po dňoch dopredu aj dozadu.
- Sviatky: dni pracovného pokoja (červené) a štátne sviatky, ktoré sú pracovným dňom (oranžové). Veľký piatok a Veľkonočný pondelok sa počítajú pre každý rok. V roku 2026 sú 8. máj a 15. september pracovné dni (konsolidácia), od roku 2027 opäť voľno. V českom kalendári sú všetky svátky voľné dni. Ak sa zákon zmení, upraví sa to v `src/namedays.cpp`.
- Na webe v záložke **Vesmír**: meniny na týždeň a políčko **„Kedy má meniny…“** (napr. Ľuboš → 24. 9.).

## Vesmír – Mesiac, Slnko a ISS (od verzie 6)

Obrazovka **Vesmír** (dvojklik z obrazovky Lietadlá):
- **Mesiac** – nakreslený v aktuálnej fáze (osvetlená časť, tmavá strana slabo presvitá), okolo blikajú hviezdy a občas preletí meteor. Vpravo názov fázy (napr. Cúvajúci kosák), koľko percent je osvetlených a kedy bude nov a spln.
- **Slnko** – východ a západ pre tvoje miesto, dĺžka dňa a o koľko bude zajtra deň dlhší / kratší.
- **ISS** – najbližší prelet Medzinárodnej vesmírnej stanice nad 10° nad obzorom: kedy, za ako dlho, najvyššia výška, odkiaľ kam letí (S, SV, V…) a či bude **viditeľná voľným okom** (ty si v tme a stanica je ešte na slnku – vtedy svieti ako rýchlo sa pohybujúca hviezda). Vľavo je mapa oblohy (S hore, V vpravo): čiara je dráha preletu, zelená bodka začiatok, červený krúžok koniec, ISS po nej stále prelieta.
- **Otáčaním** prechádzaš ďalšie prelety (až 6 za 48 h).
- Keď je ISS práve nad obzorom, obrazovka ukáže **„ISS JE NAD OBZOROM!“**, skutočnú polohu na oblohe a za ako dlho zapadne.

Všetko sa počíta priamo v rádiu (Slnko a Mesiac s presnosťou na minúty, ISS modelom SGP4). Z internetu sa raz za 12 h stiahne len dráha ISS z **[CelesTrak](https://celestrak.org)** (záloha tle.ivanstanojevic.me), bez registrácie. Uloží sa do pamäte, takže po zapnutí sú prelety hneď. Miesto je to isté ako pri počasí.

Prvé spustenie: kým sa stiahne dráha ISS, je tam „Načítavam dráhu“ (pár sekúnd po pripojení WiFi). V Serial Monitore uvidíš riadky `[iss] ...`.

### Striedanie obrazoviek po nečinnosti
Na webe v záložke **Vesmír → Na displeji** zaškrtni, čo sa má po nečinnosti ukazovať: počasie, lietadlá, vesmír, meniny. Ak je zaškrtnutých viac, striedajú sa každých 30 s. Nastavenie z verzie 5 (počasie / lietadlá / striedať) sa prenesie samo.

