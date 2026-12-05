# Rádio, ktoré vie viac než hrať

*Krátky pokec o tom, ako z jednej dosky, malého displeja a gombíka vzniklo stolové rádio, ktoré ukazuje lietadlá nad domom, ohlási prelet ISS a pripomenie lieky.*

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

## Zvuk a hlas

Vo verzii 9 prišiel najväčší krok: **zvuk**. Malý zosilňovač MAX98357A berie digitálny zvuk (I2S) priamo z dosky, takže netreba žiadny analógový medzistupeň. Rádio prehrá MP3, AAC aj HLS streamy, názov skladby berie priamo zo streamu a pri uspávaní sa pomaly stíši. Jedna nástraha: na doske ESP32-S3 treba spojiť cínom plôšky **IN-OUT**, inak na pine 5V nie je napätie a zosilňovač mlčí.

Keď už rádio hrá, môže aj hovoriť. Pred preletom ISS ohlási, že stanica bude o chvíľu nad nami. Z mobilu v inej izbe mu napíšem **oznam** („Obed je na stole!“) – rádio stíši stanicu, zahrá gong a prečíta ho nahlas. Pribudli **pripomienky** (smeti v utorok večer) a nakoniec celý **režim pre seniorov**: pripomenie lieky a zapíše, či si ich človek vzal, dvojklikom povie čas, počasie a meniny, vie veľké písmo, jednoduché ovládanie a prečíta udalosti z rodinného Google Kalendára. Nič z toho neposiela správy von z domu.

## Web, ktorý vie stále viac

Rozhranie je **po slovensky, česky aj anglicky** a menný kalendár môže byť slovenský alebo český. Na webe rádia je návod, plánované prepnutie stanice (jednoduchý budík), záloha nastavení do jedného súboru, štatistiky počúvania a katalóg, z ktorého si na rádiu priamo gombíkom vyberiem žáner alebo krajinu – kubánsku salsu, malijské blues alebo havajské rádio. A posledná novinka: **displej rádia naživo na webe** s virtuálnym gombíkom. ESP32 nevie z displeja čítať, tak si rádio každý nakreslený pixel ukladá aj do PSRAM a web si obraz ťahá stlačený.

## Čo ma naučilo

- **Displej bez CS pinu** potrebuje SPI režim 3, inak ostane čierny.
- **PSRAM je zlato.** Animácie sa kreslia do pamäte a na displej idú naraz, takže nič nebliká. Aj HTTPS spojenia si museli pamäť brať z PSRAM – vo vnútornej RAM popri streame a webe nezostalo miesto a lietadlá prestali chodiť.
- **Hlasitosť nie je lineárna.** Pôvodná krivka knižnice mala dolnú polovicu gombíka skoro potichu; vlastná tabuľka s rovnakým krokom v decibeloch pôsobí oveľa prirodzenejšie.
- **Aktualizácia cez WiFi** šetrí veľa behania s káblom. Nová verzia sa zapíše vedľa starej a ak by trikrát po sebe spadla, rádio sa samo vráti k predchádzajúcej.
- **Windows a dlhé cesty** – PlatformIO pri prvom builde potreboval zapnúť podporu dlhých ciest vo Windows.

## Krabička

Krabička je 3D tlačená v retro štýle a navrhnutá v OpenSCADe podľa skutočne zmeraných dielov. Prvá verzia mala 15 × 9 × 8 cm, dnes sú dve rovnocenné: **v3** (122 × 84 × 58 mm, ESP32 naprieč a USB-C z boku – tú mám vytlačenú) a **v2** (o 14 mm hlbšia, USB-C zozadu). Reproduktor Ø40 mm sa zacvakne do krúžku so západkami, predný diel sa tlačí lícom dole bez podpier. Pôvodný gombík stál na hriadeli enkodéra asi 6 mm nad panelom, tak pribudol kompaktný gombík Ø22 mm, ktorý dosadne tesne nad čelo.

## Čo ďalej

Na zozname je plnohodnotný budík s postupným zosilnením, web ako appka na ploche mobilu, senzor teploty a vlhkosti v izbe a inštalácia do novej dosky priamo z prehliadača.

Kód, zapojenie aj model krabičky sú v tomto repozitári. Ak si to postavíš, budem rád, keď dáš vedieť. 📻
