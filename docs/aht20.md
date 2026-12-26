# 🌡 Návod: izbová teplota a vlhkosť (senzor AHT20)

> ℹ️ **Je to samostatný, voliteľný firmvér.** Hlavný firmvér (`firmware.bin`) senzor nepozná a nič sa v ňom nemení. Kto senzor nemá, nemusí robiť nič.

Rádio s týmto firmvérom vie všetko, čo hlavný firmvér 11.15.1, a navyše ukazuje teplotu a vlhkosť v izbe.

> **Stav:** firmvér je preložený a výpočty, displej aj web sú skúšané na počítači. Na skutočnom rádiu so senzorom zatiaľ **nebol vyskúšaný**.

## Zapojenie

![Schéma zapojenia AHT20](img/schema-aht20.png)

| Pin senzora | ESP32-S3 |
|---|---|
| VIN (VCC) | **3V3** (nie 5V) |
| GND | G |
| SDA | **8** |
| SCL | **9** |

- Pracuj pri odpojenom napájaní. Ostatné zapojenie rádia sa nemení.
- Použi hotový **modul** AHT20 so 4 pinmi. Má na sebe odpory, ktoré zbernica I2C potrebuje.
- Káblik nech je krátky, najlepšie do 30 cm.

### Kam senzor umiestniť

ESP32, displej a zosilňovač hrejú. Senzor vnútri krabičky by ukazoval viac, než je v izbe. Daj ho **mimo krabičky** alebo aspoň k vetracím otvorom, ďalej od dosky. Nedávaj ho na slnko ani k radiátoru.

## Nahratie firmvéru

**Rádio už beží (stačí WiFi):**

1. V [Releases](https://github.com/lubenoktn/esp32-internet-radio/releases) nájdi vydanie **AHT20** a stiahni `firmware-aht20.bin`.
2. Otvor web rádia (`http://radio.local`) → záložka **Systém** → vyber súbor → nahrať.
3. Po reštarte je v záložke Systém verzia **11.15.1-AHT20**. Stanice, WiFi a nastavenia zostanú.

**Prázdna doska:** nahraj káblom `firmware-aht20-full.bin` od adresy `0x0`, rovnako ako pri [hlavnom firmvéri](../README.md#hotový-firmvér-na-stiahnutie).

**Z VS Code:** v PlatformIO vyber prostredie **esp32s3-aht20** a daj Build alebo Upload.

**Späť na hlavný firmvér:** nahraj rovnakým spôsobom obyčajný `firmware.bin`. Senzor môže ostať zapojený, rádio si ho nebude všímať.

> ⚠️ Pri ďalších aktualizáciách sťahuj vždy súbor s **aht20** v názve. Obyčajný `firmware.bin` izbovú teplotu vypne.

## Kde teplotu uvidíš

![Obrazovka Počasie s izbovou teplotou a karta na webe](img/aht20-nahlad.png)

- **Na displeji** na obrazovke **Počasie** je riadok **Doma**. Otvoríš ju dvojklikom na „Práve hrá“, alebo sa ukáže sama po nečinnosti.
- **Na webe** v záložke **Počasie** je karta **🏠 Doma**.

Meria sa každých 10 sekúnd. Keď senzor neodpovedá, riadok na displeji zmizne, obrazovka vyzerá ako v hlavnom firmvéri a rádio hrá ďalej. Po pripojení sa senzor do 30 sekúnd nájde sám.

## Korekcia

Polož vedľa senzora teplomer, ktorému veríš, a nechaj rádio aspoň pol hodiny zapnuté. Rozdiel zadaj na webe na karte **Doma** do poľa **Korekcia**: ak senzor ukazuje o 1,5 °C viac, zadaj `-1,5`. Rovnako sa dá opraviť vlhkosť. Korekcia sa uloží v rádiu a je aj v zálohe nastavení.

## Keď to nejde

| Problém | Čo skontrolovať |
|---|---|
| Na webe karta **Doma** vôbec nie je | v rádiu je hlavný firmvér, v záložke Systém má byť verzia s **-AHT20** |
| „Senzor AHT20 neodpovedá“ | vymenené SDA a SCL, chýba 3V3 alebo GND, studený spoj |
| Teplota je vyššia než v izbe | senzor je blízko ESP32 alebo zosilňovača, posuň ho ďalej, zvyšok dolaď korekciou |
| Údaje občas zmiznú | dlhý alebo uvoľnený káblik |

Podporovaný je senzor **AHT20** (adresa I2C 0x38). Senzory DHT11, DHT22 ani BME280 s týmto firmvérom nefungujú.

Schému kreslí [`tools/generator-schemy-aht20.py`](../tools/generator-schemy-aht20.py).
