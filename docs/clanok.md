# Rádio, ktoré vie viac než hrať

*Krátky pokec o tom, ako z jednej dosky, malého displeja a gombíka vzniklo stolové rádio, ktoré ukazuje lietadlá nad domom aj to, kedy preletí ISS.*

## Prečo

Chcel som jednoduché internetové rádio na stôl. Žiadna appka v mobile, žiadny smart reproduktor, ktorý počúva. Len krabička s gombíkom: otočím, hrá iná stanica. Otočím viac, je hlasnejšie.

Základ je **ESP32-S3** – lacná doska s WiFi, ktorá má dosť výkonu aj pamäte (16 MB flash a 8 MB PSRAM) na to, aby zvládla stream aj grafiku naraz. K tomu farebný displej 1,3" s rozlíšením 240×240, rotačný enkodér KY-040 a zosilňovač MAX98357A, ktorý berie digitálny zvuk priamo z dosky.

## Ako to rástlo

Prvá verzia vedela zobraziť stanicu a reagovať na gombík. Potom prišla webová stránka priamo v rádiu: otvorím `radio.local` v mobile, vyhľadám stanicu v katalógu radio-browser.info a jedným klikom ju pridám. Bez písania adries streamov.

A keď už má rádio displej a internet, bola by škoda, aby len ukazovalo názov stanice. Tak pribudlo:

- **Počasie** z Open-Meteo s animovanými ikonami – slnko sa točí, z oblakov prší, pri búrke blýska.
- **Radar lietadiel**. Rádio si z verejnej siete prijímačov ADS-B stiahne, čo práve letí v okruhu 50 km, a nakreslí to ako malé siluety natočené podľa kurzu. Farba prezrádza výšku. Pri pohľade z okna je fajn vedieť, čo to práve letí nad domom, ako vysoko a akým smerom.
- **Vesmír** – Mesiac v skutočnej fáze, východ a západ Slnka a najbližšie prelety ISS. Dráhu stanice si rádio počíta samo (model SGP4), z internetu si raz za 12 hodín stiahne len aktuálne dráhové údaje. Dokonca vie povedať, či bude prelet vidieť voľným okom.
- **Meniny a sviatky** podľa oficiálneho slovenského kalendára, s diakritikou. Na displej som kvôli tomu musel dorobiť vlastné písmo, lebo štandardné nepozná „ľ“ ani „ô“.
- **Nočný režim a šetrič** – v noci sa displej stlmí na veľké jantárové hodiny a keď vonku sneží, šetrič ukazuje padajúci sneh, ktorý sa pomaly hromadí na spodku obrazovky.

Celé sa to ovláda jedným gombíkom: otočenie, klik, dvojklik a podržanie. Dvojklikom sa listuje medzi obrazovkami, keď sa rádia nikto nedotýka, obrazovky sa striedajú samy.

## Čo ma naučilo

- **Displej bez CS pinu** potrebuje SPI režim 3, inak ostane čierny.
- **PSRAM je zlato.** Animácie sa kreslia do pamäte a na displej idú naraz, takže nič nebliká. Bez 8 MB PSRAM by to nešlo.
- **Aktualizácia cez WiFi** šetrí veľa behania s káblom. Nová verzia sa zapíše vedľa starej a ak by trikrát po sebe spadla, rádio sa samo vráti k predchádzajúcej.
- **Windows a dlhé cesty** – PlatformIO pri prvom builde potreboval zapnúť podporu dlhých ciest vo Windows.

## Krabička

Elektronika zatiaľ žije na breadboarde, ale krabička je navrhnutá: retro stolové rádio 15 × 9 × 8 cm s mriežkou reproduktora, displejom a veľkým gombíkom. Model je v OpenSCADe a dá sa vytlačiť bez podpier. Fajn trik: pri tlači lícom dole stačí po prvých vrstvách vymeniť filament a ozdobné linky budú dvojfarebné.

## Čo ďalej

Vo verzii 9 prišiel najväčší krok: **zvuk**. Rádio prehrá MP3, AAC aj HLS streamy cez zosilňovač MAX98357A, názov skladby berie priamo zo streamu a pri uspávaní sa pomaly stíši. Ďalej príde budík so stanicou, ktorá sa ráno pomaly zosilňuje, upozornenie pred preletom ISS a senzor teploty v izbe.

Kód, zapojenie aj model krabičky sú v tomto repozitári. Ak si to postavíš, budem rád, keď dáš vedieť. 📻
