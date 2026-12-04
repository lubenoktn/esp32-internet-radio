# Krabička pre internetové rádio – koncept A „Retro stolové“

Vonkajšie rozmery: **150 × 90 × 80 mm** (šírka × výška × hĺbka s vekom).

## Súbory
| Súbor | Čo to je | Ako tlačiť |
|---|---|---|
| `stl/front.stl` | predný diel (telo) | **lícom dole** na podložku, bez podpier |
| `stl/lid.stl` | zadné veko s USB-C otvorom a vetraním | vonkajšou stranou dole |
| `stl/knob.stl` | retro gombík (D-hriadeľ 6 mm) | vrchom dole |
| `stl/clamp.stl` | lišta, ktorá pritlačí displej | naplocho |
| `krabicka.scad` | parametrický model (OpenSCAD) | uprav čísla hore v súbore, v riadku `part = ` vyber diel, F6 (render) → F7 (export STL) |

Odporúčanie: PLA alebo PETG, 0,2 mm vrstva, 3 obvody, 15–20 % výplň. Predný diel ~130 cm³ materiálu (cca 4–5 h).
Zaujímavý efekt: pri tlači lícom dole môžeš po prvých ~0,7 mm vymeniť filament (napr. krémová → hnedá), ozdobné linky a mriežka budú dvojfarebné.

## Montáž
- **Displej**: sklo sa vloží zvnútra do rámčeka za okienko, pritlačí sa lištou `clamp` a 2 skrutkami M2×6 (samorezné) do stĺpikov.
- **Enkodér KY-040**: hriadeľ cez otvor 7,4 mm, priskrutkovať matkou zo sady enkodéra (predná stena má pri enkodéri 2,2 mm).
- **Plošák 5×7 cm** (ESP32 na ženských lištách + MAX98357A) sa **zasunie zozadu do drážok** na dne. ESP32 osadiť tak, aby USB-C konce boli na zadnej hrane plošáka – vyjdú oproti otvoru vo veku.
- **Reproduktor** Ø40 mm sa vloží do krúžku za mriežkou a prilepí tavnou pištoľou / sekundovým lepidlom.
- **Veko**: 4× skrutka M3×10 samorezná (otvory 2,5 mm). Pri zalisovacích maticiach M3 zmeň `screw_hole = 4.0`.
- Dole nalep 4 gumené nožičky.

## Čo treba zmerať (ja som rozmery predpokladal)
Zmeraj posuvkou a prepíš v hornej časti `krabicka.scad`:
1. **Doska displeja** – šírka a výška (`pcb_w` = 31,5, `pcb_h` = 39,5) a o koľko je stred skla nižšie ako stred dosky (`pcb_off_z` = 3,5). Hrúbka sklo+doska (`disp_stack` = 4,2).
2. **Reproduktor** – priemer (`spk_d` = 40) a hĺbka. Pri Ø50 mm daj `spk_d = 50`, `spk_cz = 52`.
3. **Hriadeľ enkodéra** – priemer závitu (`enc_hole` = 7,4) a hriadeľa (`shaft_d` = 6, cez plôšku `shaft_flat` = 4,5).
4. **Výška USB-C** nad dnom (`usb_cz` = 22) – závisí od výšky ženských líšt. Otvor je 30×10 mm a pokrýva oba porty.
5. **Plošák** – 50 × 70 mm (`pb_w`, `pb_l`).

Po zmene stlač v OpenSCADe F5 – v konzole sa vypíše kontrola „Voľno medzi ESP32 a reproduktorom“ (musí byť > 0).
