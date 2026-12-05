# 📻 Návod na použitie rádia

Ten istý návod je aj priamo v rádiu: web `http://radio.local` → záložka **Návod** (slovensky, česky aj anglicky podľa jazyka stránky, od verzie 11.4).

## 🎛️ Ovládanie gombíkom

**otočenie** · **klik** (krátko stlačiť) · **dvojklik** (2× rýchlo za sebou) · **podržanie** (asi 1 s, platí po pustení)

| Obrazovka | Otočenie | Klik | Dvojklik | Podržanie |
|---|---|---|---|---|
| Práve hrá | hlasitosť | zoznam staníc | počasie | menu |
| Zoznam staníc | výber stanice | prehrať | – | späť |
| Menu | výber položky | potvrdiť | – | späť |
| Počasie | späť + hlasitosť | späť | lietadlá | stop / hrať |
| Lietadlá | výber lietadla | späť | vesmír | stop / hrať |
| Vesmír | ďalší prelet ISS | späť | meniny | stop / hrať |
| Meniny | listovanie po dňoch | späť | späť | stop / hrať |
| Katalóg (zoznamy) | výber | otvoriť / vyskúšať | – | o krok späť |
| Skúška z katalógu | hlasitosť | späť do zoznamu | počasie | uložiť do staníc |

„Späť“ = na obrazovku Práve hrá. Zo zoznamu staníc a z menu sa rádio vráti samo po 30 s.
V menu je Stop/Hrať, Katalóg staníc, QR kód webu, Povedz čas, Vypnúť, Uspať o 15–90 min (a Zrušiť, keď uspávanie beží). Menu sa posúva, keď sa položky nezmestia.
Rovnako sa dá rádio ovládať aj z webu – záložka **🖥 Displej** (od verzie 11.15, pozri nižšie).

> ⚠️ Podržanie **5 sekúnd** kdekoľvek vymaže nastavenie WiFi a rádio sa reštartuje do režimu nastavenia WiFi.

## ⏻ Vypnutie a zapnutie

- **Vypnúť:** na Práve hrá stoč hlasitosť na 0 a otoč ešte raz doľava – 3 s beží „Vypínam…“ (otočenie doprava to zruší). Alebo v menu *Vypnúť*, alebo na webe ⏻ Vypnúť.
- **Vypnuté rádio** nehrá, ale ostáva vo WiFi: displej strieda počasie, lietadlá, vesmír a meniny a web funguje.
- **Zapnúť:** na Práve hrá (alebo počasí) otoč doprava, alebo podrž gombík na inej obrazovke, alebo na webe ▶ Hrať.
- **Hlasitosť po zapnutí** (aj po zapojení do zásuvky) sa nastavuje na webe: pevná (predvolene 6) alebo „ako naposledy“.
- **Hlasitosť rastie rovnomerne** (od verzie 11.8): každý krok gombíka pridá rovnako 2,2 dB, krok 1 je potichu, ale počuť. Krivku si môžeš upraviť v `include/config.h` (`VOLUME_DB_TABLE`).
- Po výpadku prúdu sa rádio vráti do stavu, v akom bolo – hrá alebo je vypnuté.

## 💤 Uspávanie

Podrž gombík → menu → *Uspať o 15–90 min*, alebo na webe 💤 Uspávanie. Poslednú minútu sa rádio postupne stišuje, potom prestane hrať a displej zhasne (v noci ostanú stlmené hodiny). Prvý dotyk gombíka len rozsvieti displej; hrať znova spustíš v menu *Hrať*, výberom stanice alebo na webe.

## 🖥 Displej na webe a virtuálny gombík (od verzie 11.15)

Web → záložka **🖥 Displej** (priamo `http://radio.local/#displej`) ukazuje naživo, čo je práve na displeji rádia, zväčšené 2×.
Tlačidlá pod obrazom robia to isté ako gombík: **⟲ Doľava**, **Klik**, **Doprava ⟳**, **2× klik**, **Podržať** (= menu).

- Na počítači: koliesko myši nad obrazom = otáčanie, šípky ← → = otáčanie, **Enter** = klik, **D** = 2× klik, **H** = podržať.
- Na mobile: ťahanie prstom hore/dole po obraze = otáčanie.
- Zhasnutý displej sa na webe ukáže stmavený a prvý dotyk ho – ako pri gombíku – len rozsvieti.
- Vymazanie WiFi (podržanie 5 s) sa z webu spustiť nedá.

## 👵 Režim pre seniorov (od verzie 11.14)

Web → záložka **👵 Senior** (priamo `http://radio.local/#senior`). Každú funkciu zapneš zvlášť, predvolene je všetko vypnuté. Rádio nič neposiela von z domu.

- **💊 Lieky** – liek, dni a čas. Zaznie gong, rádio povie „Čas na lieky: …“ a na displeji je **LIEKY**. **Klik** = „Vzal som si“ a zapíše sa do záznamu na webe (✔ čas / ✖ nepotvrdené). Nepotvrdené sa zopakuje ako pripomienka.
- **🗣️ Hovoriace hodiny** – **dvojklik** povie čas, dátum, počasie a meniny (aj pri zhasnutom displeji), voliteľne každú celú hodinu v nastavenom čase. Aj v menu → *Povedz čas*. Dvojklik potom neotvára počasie.
- **🔠 Veľké písmo** – Práve hrá s veľkými hodinami, teplotou a hrubým pruhom hlasitosti.
- **🎛️ Jednoduchý režim** – **klik** = ďalšia stanica (len prvých N staníc), kratšie menu.
- **🔉 Minimálna hlasitosť** – gombíkom nejde stíšiť pod N; voliteľne sa rádio gombíkom nedá vypnúť (len cez menu alebo web).
- **📅 Rodinný kalendár** – tajná adresa iCal z Google Kalendára (Nastavenia a zdieľanie → Tajná adresa vo formáte iCal). Pripomenie deň vopred o 18:00 a v deň udalosti; celodenné (narodeniny) v nastavený čas.
- **🌙 Nočné svetlo** – v nočnom režime slabé teplé svetlo displeja s hodinami, farba a jas sa nastavia, tlačidlo *Ukázať 20 s*.

## 📱 QR kód webu (od verzie 11.12)

Podrž gombík → menu → *QR kód webu* a naskenuj ho mobilom (mobil musí byť v tej istej WiFi). **Otočenie** prepína medzi IP adresou a `radio.local`, **klik** = späť, sám sa zavrie po 3 minútach.
Pri nastavovaní WiFi je na displeji QR kód na pripojenie k sieti `Radio-Setup`.

## 📊 Štatistiky počúvania (od verzie 11.12)

Web → záložka **📊 Štatistiky** (`#stats`): spolu, dnes, 7 dní, poradie staníc, graf 30 dní a kedy počúvaš. Ráta sa len čas, keď stanica naozaj hrá. Tlačidlo 🗑 ich vynuluje.

## 🌍 Katalóg na rádiu (od verzie 11.13)

Podrž gombík → menu → *Katalóg staníc* → *Žánre* alebo *Krajiny* → vyber napr. Jazz alebo Brazília.
Rádio stiahne najobľúbenejšie stanice z [radio-browser.info](https://www.radio-browser.info) (rovnaký katalóg ako na webe).
**Klik** na stanicu = vyskúšať (hrá, ale neuloží sa). Počas skúšky **podrž** = uložiť do Mojich staníc, **klik** = späť do zoznamu.
V zoznamoch **podržanie** = o krok späť. Ktoré žánre a krajiny sú v menu, nastavíš na webe v záložke Katalóg
(predvolene aj exotika: Brazília, Kuba, Jamajka, Kapverdy, Senegal, Mali, Island, Mongolsko, Japonsko, India, Havaj, Tahiti…).

## ⏰ Pripomienky (od verzie 11.11)

Web → záložka **📢 Oznam** → **⏰ Pripomienky**: napíš text (napr. „Vyniesť smeti“), vyber **jednorazovo** (dátum a čas) alebo **opakovane** (dni v týždni a čas) a klikni *Pridať pripomienku*. Najviac 16 pripomienok, zmažeš ich 🗑.

- V ten čas zaznie gong, rádio povie „Pripomienka: …“ a text ukáže veľkým písmom – aj keď je vypnuté alebo uspané.
- **Klik** alebo otočenie gombíka pripomienku **potvrdí**, **dvojklik** ju zopakuje. Na webe sa dá potvrdiť tlačidlom ✔ *Potvrdiť*.
- Nepotvrdená sa zopakuje (predvolene po 5 min, najviac 3×; nastaviteľné), potom ostane na displeji bez zvuku.
- V **nočnom režime** len svieti na displeji bez zvuku (zaškrtnutím „aj v noci so zvukom“ aj so zvukom).
- Hlasitosť a gong sú rovnaké ako pri oznamoch. Pripomienky sú aj v zálohe nastavení.
- Adresa `http://radio.local/#pripom` otvorí rovno túto záložku.

## 📢 Oznam z webu (od verzie 11.7)

Web → záložka **📢 Oznam**: napíš text (alebo klikni na rýchlu hlášku) a daj **Vyhlásiť** – napríklad z mobilu v inej izbe. Rádio stíši stanicu, zaznie gong, prečíta text (Google, jazyk podľa nastavenia SK/CZ/EN) a potom hrá ďalej. Na displeji sa text ukáže veľkým písmom.

- Na rádiu: **klik** alebo otočenie oznam zavrie, **dvojklik** ho zopakuje. Na webe 🔁 *Zopakovať*.
- Funguje aj pri vypnutom rádiu, po uspaní aj v nočnom režime (displej sa rozsvieti).
- Bez internetu zaznie aspoň gong a text je na displeji.
- Rýchle hlášky upravíš tlačidlom ✎ *Upraviť hlášky* (jedna na riadok, najviac 8). Pod nimi je hlasitosť oznamu, gong a čítanie nahlas.
- Adresa `http://radio.local/#oznam` otvorí rovno túto záložku – hodí sa ako ikona na ploche mobilu.

## 🎛 Bootovacia obrazovka (od verzie 11.6)

Po zapnutí rádio ukáže nápis, verziu, animovaný ekvalizér a pruh priebehu štartu (WiFi, čas, počasie). Dole je autor. Texty sú v jazyku podľa nastavenia.

## ⏰ Plánované prepnutie stanice (od verzie 11.5)

Web → záložka **Moje stanice** → *Plánované prepnutie*: vyber stanicu, kedy (**jednorazovo** dátum a čas, alebo **opakovane** vo vybrané dni v týždni) a klikni *Pridať plán*.

- Jednorazový plán sa po vykonaní sám zmaže; ktorýkoľvek plán zmažeš 🗑. Najviac 12 plánov.
- V nastavený čas rádio prepne stanicu a na 5 s to ukáže na displeji (v noci pri stmavenom displeji prepne potichu).
- Bez zaškrtnutia **„zapnúť aj vtedy, keď rádio nehrá“** sa prepína len vtedy, keď rádio hrá. So zaškrtnutím ho plán aj zapne – tak sa dá použiť ako budík.
- Ak bolo rádio v ten čas odpojené z prúdu, jednorazový plán prepadne (zmaže sa).

## 🌙 Displej: noc, šetrič, striedanie

- **Nočný režim** (predvolene 22:00–6:30): po 30 s bez dotyku displej stmavne a ukáže veľké hodiny.
- **Šetrič** (sneh, hviezdy, analógové hodiny; predvolene po 10 min): keď sa rádia dlho nikto nedotkne.
- Pri stmavenom displeji, nočných hodinách aj šetriči **prvý dotyk len rozsvieti** – nič nezmení.
- **Striedanie obrazoviek** po nečinnosti (počasie, lietadlá, vesmír, meniny) – web, záložka Vesmír.
- Jas, nočný režim, šetrič a otočenie displeja – web, záložka Moje stanice.

## 🛰️ Upozornenie na ISS

Keď ho zapneš (web, záložka Vesmír), rádio pred preletom vesmírnej stanice ukáže odpočet, smer a dráhu na oblohe a môže povedať hlášku. Klik alebo otočenie ho zavrie. Keď je rádio vypnuté, upozorní len na displeji; v noci uspané rádio neupozorňuje.

## 📻 Stanice

- **Katalóg:** vyber krajinu alebo hľadaj názov či žáner, ▶ si stanicu vypočuješ v prehliadači, **+ Pridať** ju uloží do rádia.
- **Moje stanice:** ▶ pri stanici ju pustí v rádiu; *Upraviť poradie* = presúvanie, premenovanie, mazanie.
- Vlastnú stanicu pridáš adresou streamu (http:// alebo https://). Najistejšie hrajú MP3 a AAC.

## 💾 Záloha nastavení (od verzie 11.9)

Web → **Systém** → **💾 Záloha nastavení**: *⬇ Stiahnuť zálohu* uloží jeden súbor JSON so stanicami a všetkými nastaveniami (pripomienky, senior, katalóg, štatistiky…). *⬆ Obnoviť zo zálohy* ich vráti, aj do druhého rádia. WiFi a heslá v zálohe nie sú. Stiahni si zálohu pred každou väčšou zmenou.

## 📶 WiFi, web a aktualizácia

- **Web rádia:** `http://radio.local` alebo IP adresa z obrazovky Práve hrá (mobil aj počítač v tej istej WiFi).
- **Nová WiFi:** ak sa rádio nepripojí, vytvorí sieť `Radio-Setup` – pripoj sa k nej mobilom, otvorí sa stránka (inak `192.168.4.1`), vyber svoju WiFi a zadaj heslo.
- **Aktualizácia:** záložka Systém → vyber `firmware.bin` → Nahrať do rádia. Stanice, WiFi a nastavenia ostanú; ak by nová verzia nefungovala, rádio sa vráti na predchádzajúcu.
