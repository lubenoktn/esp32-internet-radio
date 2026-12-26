# 📻 Internetové rádio s ESP32-S3

Stolové internetové rádio postavené na **ESP32-S3**, malom farebnom displeji 1,3", zosilňovači **MAX98357A** a jednom otočnom gombíku.
Okrem staníc z celého sveta ukazuje počasie, lietadlá nad hlavou, prelety ISS, fázu Mesiaca, slovenské alebo české meniny, vie hlásiť oznamy a pripomienky a má režim pre seniorov.
Celé sa ovláda jedným enkodérom a cez webovú stránku `http://radio.local` z mobilu alebo počítača.

| Počasie | Lietadlá v okolí | Vesmír a meniny | Šetrič a nočný režim |
|---|---|---|---|
| ![Počasie](docs/img/pocasie-nahlad.gif) | ![Lietadlá](docs/img/lietadla-nahlad.gif) | ![Vesmír a meniny](docs/img/vesmir-meniny-nahlad.gif) | ![Šetrič](docs/img/setric-nocny-nahlad.gif) |

| Štart rádia | QR kód webu | Web: oznam a pripomienky | Web: režim pre seniorov |
|---|---|---|---|
| ![Bootovacia obrazovka](docs/img/boot-nahlad.gif) | ![QR kód](docs/img/qr-nahlad.png) | ![Oznam](docs/img/oznam-web-nahlad.png) | ![Senior](docs/img/senior-web-nahlad.png) |

> **Stav:** firmvér **verzia 11.15**. Rádio hrá MP3, AAC aj HLS streamy cez zosilňovač MAX98357A (I2S).
> Verzie 11.5–11.15 zatiaľ neboli všetky vyskúšané na skutočnom rádiu – ak niečo nesedí, založ issue.
> Zoznam zmien po verziách je v [firmware/README.md](firmware/README.md#novinky-vo-verziách-115--1115).

## Čo to vie

### Rádio
- **Zvuk** – MP3, AAC/AAC+, HLS (.m3u8), FLAC, Opus, Vorbis a playlisty .m3u/.pls cez I2S zosilňovač MAX98357A. Názov skladby priamo zo streamu, po výpadku sa stanica pripojí sama. Bez zosilňovača rádio funguje ďalej, len nič nepočuť.
- **Rovnomerná hlasitosť** – 21 krokov, každý pridá rovnako 2,2 dB (vlastná krivka, v11.8). Nastaviteľná hlasitosť po zapnutí.
- **Stanice** – až 60 staníc, výber gombíkom. Na webe vyhľadávanie v katalógu [radio-browser.info](https://www.radio-browser.info), pridanie jedným klikom, premenovanie, poradie.
- **Katalóg žánrov a krajín priamo na rádiu** (v11.13) – menu → *Katalóg staníc* → napr. Jazz alebo Brazília: stanicu si vyskúšaš a podržaním uložíš. Predvolene aj exotika (Kuba, Jamajka, Kapverdy, Senegal, Mali, Island, Mongolsko, Japonsko, Havaj, Tahiti…), zoznam si upravíš na webe.
- **Vypnutie gombíkom** – hlasitosť na 0 a ešte raz doľava; zapnutie otočením doprava. Vypnuté rádio ostane vo WiFi a strieda obrazovky.
- **Uspávanie** – 15 až 90 minút, na konci sa rádio pomaly stíši.
- **Plánované prepnutie stanice** (v11.5) – jednorazovo alebo vo vybrané dni, voliteľne rádio aj zapne (jednoduchý budík).
- **Štatistiky počúvania** (v11.12) – koľko a kedy počúvaš, poradie staníc, graf za 30 dní.

### Displej
- **Práve hrá** – stanica, skladba, čas, dátum, teplota, meniny a sviatok.
- **Počasie** – [Open-Meteo](https://open-meteo.com) (bez registrácie), animované ikony, predpoveď na 3 dni.
- **Lietadlá** – radar s lietadlami v okruhu 10–200 km z verejnej siete ADS-B ([adsb.lol](https://adsb.lol)), farba podľa výšky, detail lietadla.
- **Vesmír** – Mesiac v skutočnej fáze, východ a západ Slnka, prelety **ISS** (model SGP4 priamo v rádiu) a či bude vidieť voľným okom. Pred preletom odpočet na displeji a hlasová hláška (v10).
- **Meniny a sviatky** – slovenský alebo český kalendár so sviatkami SR / ČR, bez internetu.
- **Bootovacia obrazovka** (v11.6) – ekvalizér, verzia a priebeh štartu.
- **QR kód webu** (v11.12) – menu → *QR kód webu*, naskenuješ mobilom a si na webe rádia. Pri nastavovaní WiFi QR kód na pripojenie k sieti `Radio-Setup`.
- **Nočný režim a šetrič** – v noci veľké stlmené hodiny, šetrič sneh (keď naozaj sneží), hviezdy alebo analógové hodiny.
- **Jazyky SK / CZ / EN** (v11) – displej, web aj hlasové hlášky; jazyk a kalendár sa nastavujú nezávisle. Vlastné písmo so slovenskou a českou diakritikou.

### Hlas a oznamy
- **Oznam z webu** (v11.7) – napíšeš text v mobile, rádio stíši stanicu, zaznie gong, prečíta ho nahlas a ukáže veľkým písmom.
- **Pripomienky** (v11.11) – jednorazové alebo opakované (napr. „Vyniesť smeti“ v utorok o 19:00), potvrdenie klikom, nepotvrdené sa zopakujú.
- **Režim pre seniorov** (v11.14) – záložka 👵 Senior, každá funkcia sa zapína zvlášť: pripomienky liekov so záznamom „vzal som si“, hovoriace hodiny (dvojklik povie čas, počasie a meniny), veľké písmo, jednoduchý režim, minimálna hlasitosť, rodinný kalendár z Google Kalendára (iCal) a nočné svetlo. Nič neposiela správy von z domu.

### Web `http://radio.local`
- Správa staníc, katalóg, počasie, lietadlá, vesmír, oznam, pripomienky, senior, štatistiky, systém.
- **🖥 Displej naživo + virtuálny gombík** (v11.15) – na webe vidíš presne to, čo je na displeji rádia, a tlačidlami (alebo kolieskom myši, šípkami, ťahaním prstom) ho ovládaš ako gombíkom.
- **Návod** pre používateľa priamo na webe (v11.4, SK / CZ / EN).
- **Záloha a obnova nastavení** (v11.9) – jeden súbor JSON so stanicami a všetkými nastaveniami (bez WiFi hesiel), dá sa nahrať aj do druhého rádia.
- **Aktualizácia cez WiFi** – nový `firmware.bin` nahráš z webu. Ak by nová verzia padala, rádio sa samo vráti k predchádzajúcej.
- Priame odkazy na záložky: `#oznam`, `#pripom`, `#senior`, `#stats`, `#displej`.

## Hardvér

| Diel | Poznámka |
|---|---|
| ESP32-S3 N16R8 (DevKitC-1) | 16 MB flash, 8 MB PSRAM (PSRAM je nutná) |
| Displej 1,3" ST7789 240×240 | SPI, modul bez CS pinu (MJ130T-240240) |
| Rotačný enkodér KY-040 | s tlačidlom |
| Zosilňovač MAX98357A | I2S, mono, 3 W |
| Reproduktor Ø40 mm, 4–8 Ω | |
| Plošák 5×7 cm, ženské lišty, káble | |

### Zapojenie

![Schéma zapojenia](docs/img/schema-zapojenia.png)

| Diel | Pin modulu | ESP32-S3 |
|---|---|---|
| Enkodér KY-040 | CLK / DT / SW | 10 / 11 / 12 |
| | + / GND | 3V3 / G |
| Displej ST7789 | SCL / SDA | 18 / 17 |
| | RES / DC / BLK | 16 / 15 / 7 |
| | VCC / GND | 3V3 / G |
| Zosilňovač MAX98357A | BCLK / LRC / DIN | 4 / 5 / 6 |
| | Vin / GND | 5Vin / G |
| Reproduktor | + / − | svorky na MAX98357A |

> ⚠️ **Prepojka IN-OUT pri 5V pine.** Na mnohých doskách ESP32-S3 N16R8 sú pri USB konektoroch dve spájkovacie plôšky označené **IN-OUT**.
> Kým nie sú spojené, na pine **5Vin** pri napájaní z USB nie je 5 V – zosilňovač potom nemá napätie a rádio je ticho, hoci displej ukazuje skladbu.
> Spoj plôšky kvapkou cínu (zmeraj 5 V medzi 5Vin a G).

Všetky piny sa dajú zmeniť v [`firmware/include/config.h`](firmware/include/config.h). Hlasnejší zvuk: pin **GAIN** na MAX98357A (nezapojený 9 dB, na GND 12 dB, cez 100 kΩ na GND 15 dB).

### Návod: ako by sa dalo spraviť stereo

**Aktuálny firmvér je mono, stereo v ňom nie je.** Kto chce, môže si rádio upraviť sám: treba druhý MAX98357A na tých istých pinoch, druhý reproduktor, odpor 270 kΩ a zmeniť jeden riadok vo vlastnej kópii firmvéru.
Schéma a postup: [**docs/stereo.md**](docs/stereo.md) (zatiaľ nevyskúšané na skutočnom rádiu).

### Voliteľné: izbová teplota a vlhkosť (AHT20)

Pre rádio so senzorom **AHT20** je **samostatný firmvér** `firmware-aht20.bin`. Hlavný firmvér senzor nepozná a nič sa v ňom nemení.
Zapojenie, nahratie a korekcia teploty: [**docs/aht20.md**](docs/aht20.md) (na skutočnom rádiu zatiaľ nevyskúšané).

## Hotový firmvér na stiahnutie

Každá verzia má hotový **`firmware.bin`** v [**Releases**](https://github.com/lubenoktn/esp32-internet-radio/releases/latest) – netreba VS Code ani PlatformIO.

- **`firmware.bin`** – aktualizácia rádia, ktoré už beží: web rádia → záložka **Systém** → vyber súbor → nahrať. Nastavenia zostanú.
- **`firmware-full.bin`** (ak je pri verzii) – úplný obraz pre **novú / prázdnu dosku**, nahráva sa káblom od adresy `0x0` (napr. [ESP Web Flasher](https://espressif.github.io/esptool-js/) v Chrome/Edge). Najistejšie je však prvé nahratie z VS Code podľa postupu nižšie.

## Ako to nahrať

1. Nainštaluj **VS Code** a v ňom rozšírenie **PlatformIO IDE**.
2. Stiahni repozitár (zelené tlačidlo **Code → Download ZIP**) alebo `git clone`.
3. Vo VS Code **File → Open Folder** → priečinok [`firmware`](firmware). Platforma a knižnice sa stiahnu samé (prvý Build trvá pár minút).
4. Pripoj dosku káblom a klikni **Upload** (→).
5. Na displeji sa objaví QR kód a „Nastav WiFi“: mobilom sa pripoj k sieti **Radio-Setup**, vyber svoju WiFi a zadaj heslo. Heslo sa ukladá len v pamäti rádia, v kóde nie je.
6. Rádio ukáže QR kód webu – naskenuj ho alebo otvor `http://radio.local` a pridaj si stanice.

Ďalšie verzie už nahráš bez kábla: stiahni `firmware.bin` z [Releases](https://github.com/lubenoktn/esp32-internet-radio/releases/latest) (alebo **Build** vo VS Code) → web rádia → záložka **Systém** → `firmware.bin`.
Podrobný technický popis, ovládanie a riešenie problémov sú v [firmware/README.md](firmware/README.md).

### Návod na použitie

Návod pre používateľa je v [docs/navod.md](docs/navod.md) a od verzie 11.4 aj priamo na webe rádia v záložke **Návod** (SK / CZ / EN).

| Obrazovka | Otočenie | Klik | Dvojklik | Podržanie |
|---|---|---|---|---|
| Práve hrá | hlasitosť | zoznam staníc | počasie (alebo povie čas*) | menu |
| Počasie | späť + hlasitosť | späť | lietadlá | stop / hrať |
| Lietadlá | výber lietadla | späť | vesmír | stop / hrať |
| Vesmír | ďalší prelet ISS | späť | meniny | stop / hrať |
| Meniny | listovanie po dňoch | späť | späť | stop / hrať |
| Oznam / pripomienka | zavrieť | potvrdiť | zopakovať | – |

\* keď sú v režime Senior zapnuté hovoriace hodiny.
Menu: Stop/Hrať, Katalóg staníc, QR kód webu, Povedz čas, Vypnúť, Uspať.
Vypnutie: hlasitosť na 0 a ešte raz doľava. Zapnutie: otoč doprava. Podržanie 5 s vymaže WiFi.

![Návod na webe](docs/img/navod-web-nahlad.png)

## Krabička

3D tlačená krabička v retro štýle. Model je parametrický v OpenSCADe, takže rozmery sa dajú prispôsobiť vlastným dielom.
Na výber sú dve rovnocenné verzie, líšia sa hlavne tým, kade ide USB kábel (porovnanie v [enclosure/README.md](enclosure/README.md#ktorú-krabičku-vybrať)):

- **v3** – 122 × 84 × 58 mm. ESP32 leží naprieč, USB-C vychádza z **pravého boku**, krabička je o 14 mm plytšia. Vytlačená a odskúšaná. Súbory a návod: [`enclosure/v3/`](enclosure/v3).
- **v2** – 122 × 84 × 72 mm, ESP32 pozdĺž, USB-C **zozadu**. Súbory a návod: [`enclosure/v2/`](enclosure/v2).
- **Gombík** – k obom verziám odporúčam kompaktný gombík **A Ø22 mm** (dosadne 1 mm nad čelo): [`enclosure/gombiky/`](enclosure/gombiky) (sú tam aj varianty B a C).
- **v1** – pôvodná, 150 × 90 × 80 mm: [`enclosure/`](enclosure).

![Krabička v3](docs/img/model-v3-nahlad.png)

| v2 | Gombíky A / B / C |
|---|---|
| ![Krabička v2](docs/img/model-v2-nahlad.png) | ![Gombíky](docs/img/gombiky-navrhy.png) |

## Štruktúra repozitára

```
firmware/     PlatformIO projekt (Arduino, ESP32-S3)
  include/config.h   piny a nastavenia
  src/               zdrojáky (displej, web, zvuk, počasie, lietadlá, ISS, senior, ...)
  lib/sgp4/          výpočet dráhy ISS (SGP4, D. Vallado / python-sgp4)
  tools/             skripty na generovanie písma a menného kalendára
enclosure/    krabička v1: OpenSCAD model a STL súbory
  v2/          krabička v2 (USB-C zozadu)
  v3/          krabička v3 (ESP32 naprieč, USB-C z boku, najplytšia)
  gombiky/     gombíky k enkodéru (A kompakt Ø22 = odporúčaný, B, C)
docs/         obrázky, návod na použitie a článok o projekte
```

## Plány

- ⏰ plnohodnotný budík s postupným zosilnením
- 📱 webová stránka ako appka na ploche mobilu (PWA)
- 🌡️ teplota a vlhkosť v izbe (senzor AHT20, miesto vo veku krabičky už je)
- 🚌 ďalšie obrazovky: MHD, kvalita ovzdušia, kurzy
- 🔌 inštalácia do novej dosky priamo z prehliadača (bez VS Code)

## Ako vzniklo

Krátky príbeh projektu: [docs/clanok.md](docs/clanok.md).

## Licencia

[MIT](LICENSE). Zvuk používa knižnicu [ESP32-audioI2S](https://github.com/schreibfaul1/ESP32-audioI2S) (GPL-3.0), ktorá sa sťahuje pri builde – hotový firmvér s ňou teda podlieha GPL-3.0. Knižnica SGP4 v `firmware/lib/sgp4` pochádza z balíka [python-sgp4](https://github.com/brandon-rhodes/python-sgp4) (MIT), QR kód [qrcodegen](https://www.nayuki.io/page/qr-code-generator-library) od Nayuki (MIT).
Dáta: Open-Meteo (CC BY 4.0), adsb.lol (ODbL), CelesTrak, radio-browser.info. Hlasové hlášky: Google Translate TTS.

## Vydanie novej verzie (pre autora)

1. Zvýš `FW_VERSION` vo [`firmware/include/config.h`](firmware/include/config.h) (napr. `"11.16"`) a voliteľne pridaj popis do `docs/releases/v11.16.md`.
2. Na GitHube: **Releases → Draft a new release → Choose a tag** → napíš `v11.16` → **Create new tag** → **Publish release**.
3. Akcia [Release firmvéru](.github/workflows/release.yml) za pár minút zostaví firmvér a priloží `firmware.bin` (a `firmware-full.bin`) k vydaniu.

**Variant AHT20** sa vydáva zvlášť, aby sa nemiešal s hlavným firmvérom: tag `aht20-v11.16` (rovnaké číslo ako `FW_VERSION`) a pred **Publish** zaškrtni **Set as a pre-release**. Súbory priloží akcia [Release variantu AHT20](.github/workflows/release-aht20.yml), popis sa berie z `docs/releases/aht20-v11.16.md`.
