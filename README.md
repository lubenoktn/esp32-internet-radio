# 📻 Internetové rádio s ESP32-S3

Stolové internetové rádio postavené na **ESP32-S3**, malom farebnom displeji 1,3" a jednom otočnom gombíku.
Okrem staníc ukazuje počasie, lietadlá nad hlavou, prelety ISS, fázu Mesiaca, slovenské alebo české meniny a v noci sa samo stlmí na veľké hodiny.
Celé sa ovláda jedným enkodérom a cez webovú stránku `http://radio.local` z mobilu.

| Počasie | Lietadlá v okolí | Vesmír a meniny | Šetrič a nočný režim |
|---|---|---|---|
| ![Počasie](docs/img/pocasie-nahlad.gif) | ![Lietadlá](docs/img/lietadla-nahlad.gif) | ![Vesmír a meniny](docs/img/vesmir-meniny-nahlad.gif) | ![Šetrič](docs/img/setric-nocny-nahlad.gif) |

> **Stav:** firmvér verzia 11. Od v9 rádio **naozaj hrá** – MP3, AAC aj HLS streamy cez zosilňovač MAX98357A (I2S).
> v10 pridala hlasové upozornenie pred preletom ISS, v11 jazyky rozhrania **SK / CZ / EN** a český kalendár menín a sviatkov.

## Čo to vie

- **Zvuk** – MP3, AAC/AAC+, HLS (.m3u8), FLAC, Opus, Vorbis a playlisty .m3u/.pls cez I2S zosilňovač MAX98357A. Hlasitosť gombíkom aj na webe, názov skladby priamo zo streamu, po výpadku sa stanica pripojí sama. Bez zosilňovača rádio funguje ďalej, len nič nepočuť.
- **Stanice** – zoznam až 60 staníc, výber gombíkom. Na webe vyhľadávanie v katalógu [radio-browser.info](https://www.radio-browser.info) (desaťtisíce staníc), pridanie jedným klikom, premenovanie, poradie.
- **Práve hrá** – názov stanice a skladby, čas, dátum, teplota, meniny a sviatok.
- **Počasie** – [Open-Meteo](https://open-meteo.com) (bez registrácie), animované ikony, predpoveď na 3 dni, miesto si nastavíš na webe.
- **Lietadlá** – radar s lietadlami v okruhu 10–200 km z verejnej siete ADS-B ([adsb.lol](https://adsb.lol)), farba podľa výšky, detail vybraného lietadla.
- **Vesmír** – Mesiac v skutočnej fáze, východ a západ Slnka, najbližšie prelety **ISS** (počítané priamo v rádiu modelom SGP4) a či bude stanica vidieť voľným okom.
- **Meniny a sviatky** – slovenský alebo český menný kalendár so sviatkami SR / ČR (prepína sa na webe), bez internetu.
- **Jazyky SK / CZ / EN** – displej, webová stránka aj hlasová hláška; jazyk a kalendár sa nastavujú nezávisle.
- **Upozornenie pred preletom ISS** – pár minút vopred odpočet na displeji a hlasová hláška.
- **Nočný režim** – od 22:00 do 6:30 sa displej po chvíli stlmí na veľké jantárové hodiny.
- **Šetrič obrazovky** – padajúci sneh (keď naozaj sneží, sám od seba), hviezdna obloha, analógové hodiny.
- **Uspávanie** – 15 až 90 minút, na konci sa rádio pomaly stíši.
- **Plánované prepnutie stanice** – jednorazovo (napr. dnes o 18:00 na Devín) alebo opakovane vo vybrané dni; voliteľne rádio aj zapne.
- **Aktualizácia cez WiFi** – nový firmvér nahráš z webovej stránky rádia alebo priamo z VS Code. Ak by nová verzia padala, rádio sa samo vráti k predchádzajúcej.
- **Slovenská a česká diakritika** na displeji (vlastné písmo).

## Hardvér

| Diel | Poznámka |
|---|---|
| ESP32-S3 N16R8 (DevKitC-1) | 16 MB flash, 8 MB PSRAM |
| Displej 1,3" ST7789 240×240 | SPI, modul bez CS pinu (MJ130T-240240) |
| Rotačný enkodér KY-040 | s tlačidlom |
| Zosilňovač MAX98357A | I2S, mono, 3 W |
| Reproduktor Ø40 mm, 4–8 Ω | |
| Plošák 5×7 cm, ženské lišty, káble | |

### Zapojenie

| Diel | Pin modulu | ESP32-S3 |
|---|---|---|
| Enkodér KY-040 | CLK / DT / SW | 10 / 11 / 12 |
| | + / GND | 3V3 / G |
| Displej ST7789 | SCL / SDA | 18 / 17 |
| | RES / DC / BLK | 16 / 15 / 7 |
| | VCC / GND | 3V3 / G |
| MAX98357A | BCLK / LRC / DIN | 4 / 5 / 6 |
| | Vin / GND | 5V / G |

Všetky piny sa dajú zmeniť v [`firmware/include/config.h`](firmware/include/config.h).

## Ako to nahrať

1. Nainštaluj **VS Code** a v ňom rozšírenie **PlatformIO IDE**.
2. Stiahni repozitár (zelené tlačidlo **Code → Download ZIP**) alebo `git clone`.
3. Vo VS Code **File → Open Folder** → priečinok [`firmware`](firmware). Knižnice sa stiahnu samé.
4. Pripoj dosku káblom a klikni **Upload** (→).
5. Na displeji sa objaví „Nastav WiFi“: mobilom sa pripoj k sieti **Radio-Setup**, vyber svoju WiFi a zadaj heslo. Heslo sa ukladá len v pamäti rádia, v kóde nie je.
6. Otvor `http://radio.local` (alebo IP adresu z displeja) a pridaj si stanice.

Ďalšie verzie už nahráš bez kábla: **Build** → web rádia → záložka **Systém** → `firmware.bin`.
Podrobný návod, ovládanie a riešenie problémov sú v [firmware/README.md](firmware/README.md).

### Návod na použitie

Krátky návod pre používateľa (ovládanie gombíkom, vypnutie, uspávanie, plánované prepnutie, nočný režim, ISS, stanice, WiFi) je v [docs/navod.md](docs/navod.md)
a od verzie 11.4 aj priamo na webe rádia v záložke **Návod** (SK / CZ / EN).

| Obrazovka | Otočenie | Klik | Dvojklik | Podržanie |
|---|---|---|---|---|
| Práve hrá | hlasitosť | zoznam staníc | počasie | menu (stop, vypnúť, uspávanie) |
| Počasie | späť + hlasitosť | späť | lietadlá | stop / hrať |
| Lietadlá | výber lietadla | späť | vesmír | stop / hrať |
| Vesmír | ďalší prelet ISS | späť | meniny | stop / hrať |
| Meniny | listovanie po dňoch | späť | späť | stop / hrať |

Vypnutie: hlasitosť na 0 a ešte raz doľava. Zapnutie: otoč doprava. Podržanie 5 s vymaže WiFi.

## Krabička

3D tlačená krabička v retro štýle. Model je parametrický v OpenSCADe, takže rozmery sa dajú prispôsobiť vlastným dielom.

Na výber sú dve rovnocenné verzie, líšia sa hlavne tým, kade ide USB kábel (porovnanie v [enclosure/README.md](enclosure/README.md#ktorú-krabičku-vybrať)):

- **v3** – 122 × 84 × 58 mm. ESP32 leží naprieč, USB-C vychádza z **pravého boku**, krabička je o 14 mm plytšia. Súbory a návod: [`enclosure/v3/`](enclosure/v3).
- **v2** – 122 × 84 × 72 mm, ESP32 pozdĺž, USB-C **zozadu**. Súbory a návod: [`enclosure/v2/`](enclosure/v2).
- **Gombík** – k obom verziám odporúčam kompaktný gombík A Ø22 mm: [`enclosure/gombiky/`](enclosure/gombiky) (sú tam aj varianty B a C).
- **v1** – pôvodná, 150 × 90 × 80 mm: [`enclosure/`](enclosure).

![Krabička v3](docs/img/model-v3-nahlad.png)

| v2 | v1 |
|---|---|
| ![Krabička v2](docs/img/model-v2-nahlad.png) | ![Krabička v1](docs/img/model-A-nahlad.png) |

## Štruktúra repozitára

```
firmware/     PlatformIO projekt (Arduino, ESP32-S3)
  include/config.h   piny a nastavenia
  src/               zdrojáky (displej, web, počasie, lietadlá, ISS, ...)
  lib/sgp4/          výpočet dráhy ISS (SGP4, D. Vallado / python-sgp4)
  tools/             skripty na generovanie písma a menného kalendára
enclosure/    krabička v1: OpenSCAD model a STL súbory
  v2/          krabička v2 (menšia, podľa skutočných dielov)
  v3/          krabička v3 (ESP32 naprieč, USB-C z boku, najplytšia)
  gombiky/     gombíky k enkodéru (A kompakt Ø22 = odporúčaný, B, C)
docs/         obrázky, návod na použitie a článok o projekte
```

## Plány

- ⏰ budík so stanicou a postupným zosilnením
- 🌡️ teplota a vlhkosť v izbe (senzor AHT20)
- 📱 webová stránka ako appka na ploche mobilu

## Ako vzniklo

Krátky príbeh projektu: [docs/clanok.md](docs/clanok.md).

## Licencia

[MIT](LICENSE). Zvuk používa knižnicu [ESP32-audioI2S](https://github.com/schreibfaul1/ESP32-audioI2S) (GPL-3.0), ktorá sa sťahuje pri builde – hotový firmvér s ňou teda podlieha GPL-3.0. Knižnica SGP4 v `firmware/lib/sgp4` pochádza z balíka [python-sgp4](https://github.com/brandon-rhodes/python-sgp4) (MIT).
Dáta: Open-Meteo (CC BY 4.0), adsb.lol (ODbL), CelesTrak, radio-browser.info.
