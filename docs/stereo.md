# 🔊 Návod: ako by sa dalo spraviť stereo

> ℹ️ **Stereo nie je v aktuálnom firmvéri.** Rádio aj hotový `firmware.bin` hrajú mono. Toto je len návod pre toho, kto si chce rádio upraviť sám.

Rádio má jeden zosilňovač a jeden reproduktor. Na stereo pridáš druhý zosilňovač, druhý reproduktor a vo vlastnej kópii firmvéru zmeníš **jeden riadok**.

> **Stav:** postup vychádza z datasheetu MAX98357A a z kódu rádia, na skutočnom rádiu zatiaľ **nebol vyskúšaný**.

## Čo treba navyše

| Diel | Poznámka |
|---|---|
| 1× zosilňovač MAX98357A | rovnaký ako prvý |
| 1× reproduktor 4–8 Ω | najlepšie rovnaký ako prvý |
| 1× odpor 270 kΩ | nastaví pravý kanál |
| 1× kondenzátor asi 470 µF / 10 V | odporúčaný, medzi 5 V a GND pri zosilňovačoch (pozor na + a −) |
| zdroj 5 V, aspoň 2 A | dva zosilňovače naplno odoberú viac, než dá bežný USB port počítača |

## Zapojenie

![Schéma stereo zapojenia](img/schema-stereo.png)

Oba moduly sú na **tých istých** pinoch, ďalšie voľné piny netreba:

| Pin modulu | Ľavý modul | Pravý modul |
|---|---|---|
| BCLK / LRC / DIN | 4 / 5 / 6 | 4 / 5 / 6 |
| Vin / GND | 5Vin / G | 5Vin / G |
| **SD** | **priamo na Vin** (5 V) | **cez odpor 270 kΩ na 3V3** |
| GAIN | nezapojený | nezapojený (na oboch rovnako) |

Pracuj pri odpojenom napájaní. Mínusy reproduktorov **nespájaj spolu ani s GND**, každý reproduktor má vlastné dva káble do svojho modulu.

### Prečo práve pin SD

Napätím na pine SD si modul vyberá, čo bude hrať:

| Napätie na SD (typicky) | Modul hrá |
|---|---|
| pod 0,16 V | nič, je vypnutý |
| 0,16 – 0,77 V | zmes oboch kanálov, (L+R)/2 – takto hrá mono rádio |
| 0,77 – 1,4 V | pravý kanál |
| nad 1,4 V | ľavý kanál |

Čip má vnútri odpor 100 kΩ zo SD na GND. Mnohé moduly majú na doske ešte odpor 1 MΩ zo SD na Vin. S odporom 270 kΩ na 3V3 vyjde na SD asi **0,9 V** bez neho a **1,2 V** s ním, teda v oboch prípadoch pravý kanál.

**Pred pripojením reproduktorov zmeraj** multimetrom napätie medzi SD a GND na pravom module. Má byť asi 0,85 až 1,25 V. Ak je mimo, tvoj modul má iný odpor: pri vyššom napätí daj väčší odpor (napr. 330 kΩ), pri nižšom menší (napr. 220 kΩ).

## Zmena vo firmvéri (urobíš si ju sám)

Aktuálny firmvér oba kanály zmieša do jedného. Bez tejto zmeny budú hrať oba reproduktory, ale **to isté**.

1. Otvor [`firmware/src/audio_player.cpp`](../firmware/src/audio_player.cpp) a nájdi riadok:
   ```cpp
   audio.forceMono(true);                     // MAX98357A je jeden reproduktor (L+R)/2
   ```
2. Zmeň `true` na `false`:
   ```cpp
   audio.forceMono(false);                    // stereo: dva moduly MAX98357A
   ```
3. Vo VS Code daj **Build** a nahraj firmvér káblom alebo cez web (záložka **Systém**).

> ⚠️ Hotový `firmware.bin` z Releases je **mono**. Keď ho nahráš do stereo rádia, nič sa nepokazí, len bude z oboch strán znieť to isté. Pri každej novej verzii treba zmenu urobiť znova a firmvér si zostaviť.

## Skúška

1. Pusti stereo stanicu s hudbou.
2. Pusti stereo test (nahrávku „ľavý / pravý kanál“). Každá strana sa má ozvať len zo svojho reproduktora. Ak sú naopak, vymeň reproduktory medzi modulmi.

| Problém | Čo skontrolovať |
|---|---|
| Z oboch strán znie to isté | stanica môže vysielať mono; `forceMono(false)`; napätie na SD |
| Pravý modul mlčí | napätie na SD je pod 0,16 V alebo chýba 5 V na Vin |
| Pravý modul hrá ľavý kanál | napätie na SD je nad 1,4 V, daj väčší odpor |
| Praskanie, rádio sa reštartuje | slabý zdroj alebo dlhé tenké káble, pridaj kondenzátor |
| Zvuk je „dutý“, chýbajú basy | jeden reproduktor má prehodené + a − |

Hlásenia, gong a mono stanice znejú z oboch strán rovnako.

## Reproduktory a krabička

Krabičky v tomto repozitári majú miesto len na **jeden** reproduktor. V krabičke širokej 122 mm by boli dva tak blízko seba, že stereo takmer nepočuť. Lepšie je:

- dať reproduktory do dvoch samostatných skriniek po stranách rádia, alebo
- navrhnúť širšiu krabičku (orientačne aspoň 25–30 cm) s oddelenou komôrkou pre každý reproduktor.

## Zdroje

- [Datasheet MAX98357A](https://www.analog.com/en/MAX98357A/datasheet) (Analog Devices) – prahy napätia na SD_MODE
- [Adafruit: MAX98357 – piny](https://learn.adafruit.com/adafruit-max98357-i2s-class-d-mono-amp/pinouts) – výber kanála a odpor 1 MΩ na doske

Schému kreslí [`tools/generator-schemy-stereo.py`](../tools/generator-schemy-stereo.py).
