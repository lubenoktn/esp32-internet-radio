# Gombíky pre enkodér KY-040

Pôvodný `knob.stl` (v1 až v3) mal dieru len 11 mm hlbokú, takže na hriadeli KY-040 (koniec 17 mm nad čelom) stál asi 6 mm nad panelom a bol zbytočne veľký.
Nové gombíky dosadnú **1 mm nad čelo** a zospodu majú dutinu Ø15 mm, ktorá zakryje maticu s podložkou.

**Odporúčaný je gombík A.** Platí pre krabičku v3 aj v2 (aj v1) namiesto pôvodného `knob.stl`.

| Súbor | Variant | Poznámka |
|---|---|---|
| `stl/gombik-A.stl` | **A – kompakt Ø22 mm** (odporúčaný) | vrúbkovaný, ryska na vrchu, hriadeľ netreba skracovať |
| `stl/gombik-B.stl` | B – plochý retro Ø25 mm | nízky, **hriadeľ treba skrátiť** pílkou na 11 mm nad čelom |
| `stl/gombik-C.stl` | C – „kohútik“ (chicken-head) | starý rádiový štýl so šípkou |
| `gombiky.scad` | parametrický model (OpenSCAD) | `variant = "A"/"B"/"C"`, `part = "print"` |

![Návrhy gombíkov](../../docs/img/gombiky-navrhy.png)

## Tlač
Vrchom dole, bez podpier. PLA alebo PETG, 0,2 mm vrstva (na dieru pre hriadeľ pomôže 0,12–0,16 mm).
Ak gombík na hriadeli príliš drží alebo je voľný, uprav `fit` (0,25 mm) v `gombiky.scad`.

## Ak máš iný enkodér
Zmeraj, koľko trčí hriadeľ nad čelom krabičky, a prepíš `shaft_from_panel` (17 mm). Výška puzdra so závitom nad čelom je `bush_out` (4 mm).
