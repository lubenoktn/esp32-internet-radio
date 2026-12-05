# Krabička v3 – ESP32 otočené naprieč, USB-C z pravého boku

> Voliteľný variant. Ak chceš USB-C zozadu, použi [v2](../v2). Rozdiel je v [prehľade](../README.md#ktorú-krabičku-vybrať).

**Rozmery: 122 × 84 × 58 mm** (v2: 122 × 84 × 72 mm, takže je o 14 mm plytšia). Predný diel má ~84 cm³ (v2 ~100 cm³).

## Čo sa zmenilo oproti v2
- **ESP32 leží pozdĺž šírky** vzadu na plošáku, USB-C konce smerujú k pravej bočnici.
- **USB-C otvor 27 × 9 mm je v pravej bočnici.** Konektory sú 3,8 mm za vnútornou stenou, takže kábel zasunieš celou vidlicou.
- **Plošák 66 × 50 mm**: 5×7 cm skráť po dĺžke na 66 mm. Zasúva sa zozadu do drážok pri jeho ľavom a pravom okraji.
  ESP32 je vzadu, MAX98357A vpredu vpravo pred ním (pod reproduktorom).
  **Pozor:** ženské lišty musia byť aspoň 2 mm od pravého okraja plošáka (je tam drážka), takže USB koniec ESP zarovnaj s pravou hranou plošáka.
- Pravá dolná skrutka veka je posunutá vyššie (37 mm), aby neprekážala plošáku.
- Zvyšok zostáva ako vo v2: zacvakávací reproduktor, vetranie v dne, hore aj vo veku a miesto pre AHT20 vo veku vľavo dole.
- Kontrola kolízií (ESP32 aj s lištami, plošák, zosilňovač, reproduktor, displej, enkodér oproti krabičke aj veku) prešla bez prekryvu.

## Tlač a montáž
Rovnako ako vo v2: `front.stl` lícom dole bez podpier, `lid.stl` vonkajšou stranou dole, `clamp.stl` naplocho.
**Gombík:** použi [`../gombiky/stl/gombik-A.stl`](../gombiky) (kompakt Ø22, dosadne 1 mm nad čelo). Pôvodný `knob.stl` tu zostáva len pre úplnosť, stojí asi 6 mm nad panelom.
Veko: 4× M3×10 samorezné. Displej: lišta + 2× M2×6.

## Premenné (začiatok `krabicka-v3.scad`)
- `esp_socket = false`: ak naletuješ ESP priamo do plošáka (USB otvor sa posunie nižšie).
- `usb_off` (7 mm, odhad z fotky): vzdialenosť USB portov od stredu dosky.
- `esp_over` (−0,2): poloha USB konca voči pravej hrane plošáka.
- `spk_rim` (2,5): hrúbka okraja reproduktora pre západky.
