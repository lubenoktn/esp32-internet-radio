# Krabička v2 – podľa skutočných dielov

> Voliteľný variant. Ak chceš USB-C z boku a plytšiu krabičku, použi [v3](../v3). Rozdiel je v [prehľade](../README.md#ktorú-krabičku-vybrať).

**Rozmery: 122 × 84 × 72 mm** (v1 mala 150 × 90 × 80 mm, takže v2 má asi o 30 % menší objem a spotrebuje asi o 25 % menej materiálu).

## Čo sa zmenilo oproti v1
- **ESP32-S3 N16R8** podľa výkresu: doska 63,5 × 28 mm, rady pinov 25,4 mm od seba, 2× USB-C na kratšej strane.
  Rátam s naletovanými kolíkmi: plastový dorazík 2,5 mm + ženské lišty 8,5 mm na plošáku. Spodok dosky ESP je 20 mm nad stolom a stred USB-C 23,2 mm.
- **Plošák 50 × 64 mm** (5×7 cm skrátený o ~6 mm). Zasunie sa zozadu do drážok na dne až po doraz a veko ho zuby pritlačí.
  ESP32 osaď na ľavú časť plošáka (pohľad spredu), USB-C zarovno so zadnou hranou. MAX98357A vpravo vedľa neho.
- **Reproduktor Ø40 mm sa zacvakne**: krúžok za mriežkou má 3 pružné západky, takže lepidlo netreba (pre istotu môžeš kvapnúť tavné).
- **Vetranie**: štrbiny v dne pod plošákom (studený vzduch dnu), v hornej stene vzadu a vo veku hore (teplý vzduch von).
- **AHT20 (neskôr)**: vo veku vľavo dole sú vlastné štrbiny a 2 stĺpiky pre skrutky M2 (rozostup 10 mm), aby senzor nemeral teplo z ESP32.
- **USB-C**: jeden otvor 27 × 9 mm pre oba porty, prejde ním aj hrubšia vidlica kábla.
- Kontrola kolízií (ESP32, plošák, reproduktor, displej oproti krabičke) prešla bez prekryvu. Medzi ESP32 a reproduktorom zostáva 4,2 mm.

## Tlač
| Súbor | Orientácia |
|---|---|
| `stl/front.stl` | lícom dole, bez podpier (~100 cm³) |
| `stl/lid.stl` | vonkajšou stranou dole |
| [`../gombiky/stl/gombik-A.stl`](../gombiky) | vrchom dole (odporúčaný gombík; pôvodný `stl/knob.stl` stojí ~6 mm nad panelom) |
| `stl/clamp.stl` | naplocho |

PLA alebo PETG (na západky reproduktora je lepší PETG), 0,2 mm vrstva, 3 obvody, 15–20 % výplň.

## Montáž
1. Displej vlož zvnútra do rámčeka a pritlač lištou `clamp` (2× M2×6 samorezné).
2. Enkodér prestrč cez otvor a priskrutkuj matkou.
3. Reproduktor zatlač do krúžku, kým nezacvakne.
4. Zasuň plošák s ESP32 a zosilňovačom, pripoj káble.
5. Veko priskrutkuj 4× M3×10 samoreznými skrutkami.
6. Nalep gumené nožičky.

## Ak by niečo nesedelo (premenné na začiatku `krabicka-v2.scad`)
- `esp_socket = false`, ak kolíky ESP naletuješ priamo do plošáka bez ženských líšt. USB otvor sa sám posunie nižšie.
- `usb_off` (7 mm): vzdialenosť USB portov od stredu dosky. Odhadol som ju z fotky, tak ju prosím premeraj.
- `spk_rim` (2,5 mm): hrúbka okraja koša reproduktora. Ak západky nedržia, zmenši ju o 0,3 mm.
- Displej (`pcb_w` 31,5, `pcb_h` 39,5, `pcb_off_z` 3,5) beriem z typického modulu 1,3".
Po F5 vypíše konzola kontrolu voľného miesta.
