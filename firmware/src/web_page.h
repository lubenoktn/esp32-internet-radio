#pragma once
// Webová stránka rádia (HTML + CSS + JavaScript v jednom).
// Katalóg staníc: https://www.radio-browser.info (verejná, bezplatná databáza)
// Počasie a hľadanie miest: https://open-meteo.com (zadarmo, bez kľúča)
// Lietadlá: https://adsb.lol (ADS-B, zadarmo, bez kľúča) – sťahuje rádio
// Vesmír: Slnko, Mesiac a prelety ISS počíta rádio (dráha ISS z celestrak.org)
// Systém: aktualizácia firmvéru cez WiFi (od verzie 7)
// Displej: jas, nočný režim, šetrič obrazovky (od verzie 8)
#include <pgmspace.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="sk"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Internetové rádio</title>
<style>
:root{--bg:#111;--card:#1c1c1c;--line:#2c2c2c;--text:#eee;--dim:#999;--acc:#ff9f1a;--ok:#3c3;--bad:#e55}
*{box-sizing:border-box}
body{margin:0;font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;background:var(--bg);color:var(--text)}
header{position:sticky;top:0;background:#000;padding:10px 14px;border-bottom:2px solid var(--acc);z-index:2}
header h1{margin:0;font-size:18px;color:var(--acc)}
#clock{float:right;color:var(--dim);font-size:14px;margin-top:3px}
main{max-width:760px;margin:0 auto;padding:12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:12px;margin-bottom:12px}
#now .st{font-size:20px;font-weight:600;color:var(--acc)}
#now .ti{margin-top:4px;min-height:1.3em}
.row{display:flex;gap:8px;align-items:center;flex-wrap:wrap}
.tabs{display:flex;gap:6px;margin-bottom:12px}
.tabs button{flex:1;min-width:0;padding:10px 4px;font-size:15px}
.tabs button.on{background:var(--acc);color:#000;border-color:var(--acc)}
button,select,input{font:inherit;color:var(--text);background:#262626;border:1px solid #3a3a3a;border-radius:8px;padding:7px 10px}
button{cursor:pointer}
button:hover{border-color:var(--acc)}
button.pri{background:var(--acc);color:#000;border-color:var(--acc);font-weight:600}
button.sm{padding:5px 9px}
button:disabled{opacity:.4;cursor:default}
input[type=text],input[type=search],input[type=url]{flex:1;min-width:140px}
input[type=range]{flex:1;accent-color:var(--acc)}
ul{list-style:none;margin:0;padding:0}
li{display:flex;align-items:center;gap:6px;padding:8px 4px;border-bottom:1px solid var(--line)}
li:last-child{border-bottom:0}
li .nm{flex:1;min-width:0}
li .nm b{display:block;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font-weight:500}
li .nm small{display:block;color:var(--dim);overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
li.cur b{color:var(--acc)}
.tag{display:inline-block;font-size:11px;padding:1px 6px;border-radius:5px;background:#333;color:#ccc;margin-right:4px}
.tag.w{background:#5a3b00;color:#ffcf80}
.dim{color:var(--dim)}
#msg{position:fixed;left:50%;bottom:18px;transform:translateX(-50%);background:#333;padding:10px 16px;border-radius:8px;display:none;z-index:5}
#msg.err{background:#7a1f1f}
.hide{display:none}
.wnow{display:flex;gap:14px;align-items:center}
.wnow .ic{font-size:56px;line-height:1}
.wnow .t{font-size:40px;font-weight:600}
.wdays{display:flex;gap:8px;margin-top:12px}
.wdays div{flex:1;background:#232323;border-radius:8px;padding:8px;text-align:center}
.wdays .ic{font-size:26px}
.cold{color:#7ab8ff}
.air{display:flex;gap:12px;flex-wrap:wrap;align-items:flex-start}
#aRadar{background:#000;border-radius:50%;flex:none}
table{width:100%;border-collapse:collapse;font-size:14px}
th,td{text-align:left;padding:5px 4px;border-bottom:1px solid var(--line);white-space:nowrap}
th{color:var(--dim);font-weight:500}
td.r,th.r{text-align:right}
#aTab tr.sel td{background:#2a2a2a}
#aTab a{color:var(--acc);text-decoration:none}
#nd{color:var(--acc);font-size:13px;margin-top:2px}
.sky{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:10px}
.sky .big{font-size:22px;font-weight:600}
.cal td{padding:3px 4px}.cal .we{color:var(--acc)}.cal .off{color:#f66}
.chk{display:flex;flex-wrap:wrap;gap:6px 14px;margin-top:8px}
#moonC{float:left;margin-right:12px}
.bar{height:22px;background:#262626;border:1px solid #3a3a3a;border-radius:8px;overflow:hidden;margin-top:10px}
.bar i{display:block;height:100%;width:0;background:var(--acc);transition:width .2s}
.bar.ok i{background:var(--ok)}
code{background:#262626;padding:1px 5px;border-radius:5px;font-size:13px;word-break:break-all}
.kv{display:grid;grid-template-columns:auto 1fr;gap:4px 12px;font-size:14px;margin-top:6px}
.kv span:nth-child(odd){color:var(--dim)}
</style></head><body>
<header><span id="clock"></span><h1>📻 Internetové rádio</h1><div id="nd"></div></header>
<main>
<div class="card" id="now">
  <div class="dim" id="stateTxt">Práve hrá</div>
  <div class="st" id="nowSt">…</div>
  <div class="ti" id="nowTi"></div>
  <div class="row" style="margin-top:10px">
    <button id="btnStop" class="sm">⏹ Stop</button>
    <span class="dim">🔈</span><input type="range" id="vol" min="0" max="21">
    <span id="volTxt" class="dim"></span>
  </div>
  <div class="row" style="margin-top:8px">
    <span class="dim">💤 Uspávanie</span>
    <select id="sleep"><option value="0">vypnuté</option><option value="15">15 min</option>
      <option value="30">30 min</option><option value="45">45 min</option><option value="60">60 min</option>
      <option value="90">90 min</option><option value="120">2 h</option><option value="-1" hidden>beží</option></select>
    <span id="sleepTxt" class="dim"></span>
  </div>
</div>

<div class="tabs">
  <button id="tMine" class="on">Moje stanice</button>
  <button id="tCat">Katalóg</button>
  <button id="tW">Počasie</button>
  <button id="tA">Lietadlá</button>
  <button id="tV">Vesmír</button>
  <button id="tS">Systém</button>
</div>

<section id="pMine">
  <div class="card">
    <div class="row" style="justify-content:space-between;margin-bottom:6px">
      <b>Stanice v rádiu <span class="dim" id="cnt"></span></b>
      <button class="sm" id="btnEdit">Upraviť poradie</button>
    </div>
    <ul id="mine"></ul>
  </div>
  <div class="card">
    <b>Pridať stanicu ručne</b>
    <div class="row" style="margin-top:8px">
      <input type="text" id="mName" placeholder="Názov">
      <input type="url" id="mUrl" placeholder="http://adresa-streamu.mp3">
      <button class="pri" id="mAdd">Pridať</button>
    </div>
  </div>
  <div class="card">
    <b>Displej</b>
    <div class="row" style="margin-top:8px">
      <span class="dim">Otočenie:</span>
      <select id="rot"><option value="0">0°</option><option value="1">90°</option><option value="2">180°</option><option value="3">270°</option></select>
      <button class="sm" id="rotL">↺ doľava</button><button class="sm" id="rotR">↻ doprava</button>
    </div>
    <div class="row" style="margin-top:10px">
      <span class="dim">☀️ Jas cez deň</span><input type="range" id="dBri" min="5" max="100">
      <span id="dBriTxt" class="dim" style="min-width:42px"></span>
    </div>
  </div>
  <div class="card">
    <b>🌙 Nočný režim</b> <span id="nState" class="tag"></span>
    <div class="row" style="margin-top:8px">
      <label><input type="checkbox" id="nOn"> zapnutý</label>
      <span class="dim">od</span><input type="time" id="nFrom">
      <span class="dim">do</span><input type="time" id="nTo">
    </div>
    <div class="row" style="margin-top:8px">
      <span class="dim">Jas v noci</span><input type="range" id="nBri" min="0" max="100">
      <span id="nBriTxt" class="dim" style="min-width:70px"></span>
    </div>
    <div class="row" style="margin-top:8px">
      <label><input type="checkbox" id="nClk"> v noci ukázať veľké hodiny</label>
      <button class="sm" id="nTest">Ukázať na 20 s</button>
    </div>
    <div class="dim" style="margin-top:8px;font-size:13px">V noci displej po 30 s nečinnosti stmavne (a ukáže hodiny).
      Otočenie alebo stlačenie enkodéra ho rozsvieti naplno – prvý dotyk len rozsvieti, nič nezmení.
      Po uspaní ostanú v noci svietiť stlmené hodiny (jas 0 = úplne zhasne).</div>
  </div>
  <div class="card">
    <b>✨ Šetrič obrazovky</b>
    <div class="row" style="margin-top:8px">
      <select id="sv"><option value="0">vypnutý</option><option value="1">❄️ padajúci sneh</option>
        <option value="2">⭐ hviezdna obloha</option><option value="3">🕰️ analógové hodiny</option>
        <option value="4">🔁 striedať všetky</option></select>
      <span class="dim">po</span>
      <select id="svMin"><option value="2">2 min</option><option value="5">5 min</option>
        <option value="10">10 min</option><option value="15">15 min</option><option value="30">30 min</option>
        <option value="60">1 h</option></select>
    </div>
    <div class="row" style="margin-top:8px">
      <label><input type="checkbox" id="svSnow"> keď podľa počasia sneží, ukáž sneh</label>
    </div>
    <div class="row" style="margin-top:8px">
      <span class="dim">Ukázať teraz:</span>
      <button class="sm" data-sv="1">❄️ sneh</button><button class="sm" data-sv="2">⭐ hviezdy</button>
      <button class="sm" data-sv="3">🕰️ hodiny</button>
    </div>
    <div class="dim" style="margin-top:8px;font-size:13px">Šetrič nahradí striedanie počasia, lietadiel, vesmíru a menín,
      keď sa rádia dlhšie nikto nedotkne. Striedanie mení šetrič každých 5 min. Dotyk enkodéra = späť na Práve hrá.</div>
  </div>
  <div class="row" style="justify-content:flex-end">
    <button class="sm" id="btnReset">Obnoviť predvolené stanice</button>
  </div>
</section>

<section id="pCat" class="hide">
  <div class="card">
    <div class="row">
      <select id="cCountry">
        <option value="SK">Slovensko</option><option value="CZ">Česko</option>
        <option value="AT">Rakúsko</option><option value="HU">Maďarsko</option>
        <option value="PL">Poľsko</option><option value="DE">Nemecko</option>
        <option value="GB">Veľká Británia</option><option value="US">USA</option>
        <option value="FR">Francúzsko</option><option value="IT">Taliansko</option>
        <option value="">Celý svet</option>
      </select>
      <input type="search" id="cName" placeholder="Hľadať názov (napr. Expres)">
      <input type="search" id="cTag" placeholder="Žáner (rock, jazz…)" style="max-width:170px">
      <button class="pri" id="cGo">Hľadať</button>
    </div>
    <div class="dim" style="margin-top:8px;font-size:13px">Zoradené podľa obľúbenosti. Najistejšie hrajú stanice <span class="tag">MP3</span> a <span class="tag">AAC</span>.
      Tlačidlom ▶ si stanicu môžeš najprv vypočuť tu v prehliadači.</div>
  </div>
  <div class="card"><ul id="res"><li class="dim">Vyber krajinu a klikni Hľadať.</li></ul>
    <div class="row" style="justify-content:center;margin-top:8px"><button id="cMore" class="sm hide">Ďalšie stanice</button></div>
  </div>
</section>

<section id="pW" class="hide">
  <div class="card" id="wNow"><span class="dim">Načítavam počasie…</span></div>
  <div class="card">
    <b>Miesto</b> <span class="dim" id="wPlace"></span>
    <div class="row" style="margin-top:8px">
      <input type="search" id="wQ" placeholder="Mesto alebo obec (napr. Žilina)">
      <button class="pri" id="wGo">Hľadať</button>
    </div>
    <ul id="wRes"></ul>
    <details style="margin-top:8px"><summary class="dim">Zadať súradnice ručne</summary>
      <div class="row" style="margin-top:8px">
        <input type="text" id="wLat" placeholder="Šírka (48.15)" style="max-width:130px">
        <input type="text" id="wLon" placeholder="Dĺžka (17.11)" style="max-width:130px">
        <input type="text" id="wName" placeholder="Názov">
        <button class="sm" id="wSet">Uložiť</button>
      </div>
    </details>
  </div>
  <div class="card">
    <b>Na displeji</b>
    <div class="row" style="margin-top:8px">
      <span class="dim">Ukázať počasie po nečinnosti:</span>
      <select id="wIdle"><option value="0">nikdy</option><option value="30">30 s</option>
        <option value="60">1 min</option><option value="120">2 min</option>
        <option value="300">5 min</option><option value="600">10 min</option></select>
      <button class="sm" id="wShow">Ukázať teraz</button>
    </div>
    <div class="dim" style="margin-top:8px;font-size:13px">Na rádiu: <b>dvojklik</b> na obrazovke „Práve hrá“ otvorí počasie, klik alebo otočenie ho zavrie.
      Ktoré obrazovky sa po nečinnosti striedajú (počasie, lietadlá, vesmír, meniny), nastavíš v záložke Vesmír.</div>
  </div>
</section>

<section id="pA" class="hide">
  <div class="card">
    <div class="row" style="justify-content:space-between;margin-bottom:8px">
      <b>Lietadlá v okolí <span class="dim" id="aInfo"></span></b>
      <a id="aMap" class="dim" target="_blank" rel="noopener">mapa ↗</a>
    </div>
    <div class="air">
      <canvas id="aRadar" width="220" height="220"></canvas>
      <div style="flex:1;min-width:250px;overflow-x:auto">
        <table><thead><tr><th>Let</th><th>Typ</th><th class="r">Výška</th><th class="r">km/h</th><th class="r">Vzdial.</th></tr></thead>
        <tbody id="aTab"><tr><td colspan="5" class="dim">Načítavam…</td></tr></tbody></table>
      </div>
    </div>
  </div>
  <div class="card">
    <b>Nastavenia</b>
    <div class="row" style="margin-top:8px">
      <span class="dim">Okruh:</span>
      <select id="aRad"><option>10</option><option>20</option><option>30</option><option>50</option>
        <option>75</option><option>100</option><option>150</option><option>200</option></select><span class="dim">km</span>
      <label class="row" style="gap:4px;margin-left:10px"><input type="checkbox" id="aGnd"> aj lietadlá na zemi</label>
    </div>
    <div class="dim" style="margin-top:8px;font-size:13px">Stred okruhu je miesto z počasia: <b id="aPlace"></b> (zmeníš v záložke Počasie).</div>
  </div>
  <div class="card">
    <b>Na displeji</b>
    <div class="row" style="margin-top:8px">
      <button class="sm" id="aShow">Ukázať teraz</button>
      <span class="dim">Striedanie obrazoviek po nečinnosti nastavíš v záložke Vesmír.</span>
    </div>
    <div class="dim" style="margin-top:8px;font-size:13px">Na rádiu: <b>dvojklik</b> na „Práve hrá“ = počasie, ďalší <b>dvojklik</b> = lietadlá.
      Otáčaním vyberáš lietadlo, klik = späť. Čas nečinnosti sa nastavuje v záložke Počasie (<span id="aIdle"></span>).
      Údaje: <a href="https://adsb.lol" target="_blank" rel="noopener" style="color:var(--acc)">adsb.lol</a>, obnova každých 15 s, kým je radar na displeji alebo je otvorená táto záložka.</div>
  </div>
</section>

<section id="pV" class="hide">
  <div class="card">
    <b>Meniny a sviatky</b>
    <div id="vToday" style="margin-top:6px" class="dim">Načítavam…</div>
    <table class="cal" style="margin-top:8px"><tbody id="vDays"></tbody></table>
    <div id="vOff" style="margin-top:8px;color:var(--ok)"></div>
    <div class="row" style="margin-top:10px">
      <input type="search" id="vQ" placeholder="Kedy má meniny… (napr. Ľuboš)">
      <button class="sm" id="vGo">Hľadať</button>
      <span id="vRes"></span>
    </div>
  </div>
  <div class="card">
    <b>Mesiac a Slnko</b> <span class="dim" id="vPlace"></span>
    <div style="margin-top:8px;overflow:hidden">
      <canvas id="moonC" width="96" height="96"></canvas>
      <div class="sky">
        <div><div class="dim">Mesiac</div><div class="big" id="vPhase">–</div><div id="vIllum" class="dim"></div></div>
        <div><div class="dim">Najbližšie fázy</div><div id="vPhases" style="font-size:14px"></div></div>
        <div><div class="dim">Slnko</div><div class="big" id="vSun">–</div><div id="vSun2" class="dim"></div></div>
      </div>
    </div>
  </div>
  <div class="card">
    <b>Prelety ISS</b> <span class="dim" id="vIssInfo"></span>
    <div id="vIssNow" style="margin-top:6px"></div>
    <table style="margin-top:6px"><thead><tr><th>Kedy</th><th>Max. výška</th><th>Smer</th><th>Trvanie</th><th></th></tr></thead>
      <tbody id="vIss"><tr><td colspan="5" class="dim">Načítavam…</td></tr></tbody></table>
    <div class="dim" style="margin-top:8px;font-size:13px">Prelety nad 10° za najbližších 48 h. <span style="color:var(--ok)">Viditeľný</span> = ty si v tme a ISS je osvetlená Slnkom (svieti ako jasná hviezda, ktorá sa pohybuje).
      Dráha ISS sa sťahuje z <a href="https://celestrak.org" target="_blank" rel="noopener" style="color:var(--acc)">CelesTrak</a> raz za 12 h, prelety počíta rádio. <button class="sm" id="vIssRef">Stiahnuť dráhu znova</button></div>
  </div>
  <div class="card" id="vAl">
    <b>Upozornenie pred preletom ISS</b>
    <div class="row" style="margin-top:8px">
      <label><input type="checkbox" id="aOn"> zapnuté</label>
      <select id="aLead"><option value="1">1 min</option><option value="2">2 min</option><option value="3">3 min</option>
        <option value="5">5 min</option><option value="10">10 min</option><option value="15">15 min</option>
        <option value="30">30 min</option><option value="60">60 min</option></select><span class="dim">vopred</span>
    </div>
    <div class="row" style="margin-top:8px">
      <span class="dim">Ktoré prelety:</span>
      <select id="aMin"><option value="10">nad 10°</option><option value="20">nad 20°</option>
        <option value="30">nad 30°</option><option value="40">nad 40°</option><option value="60">nad 60°</option></select>
      <label><input type="checkbox" id="aVis"> len viditeľné</label>
    </div>
    <div class="row" style="margin-top:8px">
      <label><input type="checkbox" id="aVoice"> hlasová hláška</label>
      <label><input type="checkbox" id="aVN"> aj v nočnom režime</label>
      <span class="dim">hlasitosť</span>
      <select id="aVol"><option value="0">ako rádio</option><option value="6">tichšie (6)</option>
        <option value="10">stredne (10)</option><option value="14">hlasnejšie (14)</option><option value="18">hlasno (18)</option>
        <option value="21">najhlasnejšie</option></select>
    </div>
    <div class="row" style="margin-top:8px">
      <input type="text" id="aText" maxlength="180" placeholder="vlastný text hlášky (prázdne = predvolený)">
      <button class="sm" id="aSave">Uložiť text</button>
    </div>
    <div class="dim" style="margin-top:6px;font-size:13px">Do textu môžeš vložiť:
      <code>{za}</code> o koľko (o 5 minút), <code>{cas}</code> začiatok, <code>{smer}</code> kde sa objaví (na <i>juhozápade</i>),
      <code>{vyska}</code> max. výška v stupňoch, <code>{koniec}</code> kde zapadne, <code>{trvanie}</code> dĺžka preletu.</div>
    <div style="margin-top:8px;font-size:14px">Hláška bude znieť: <i id="aSample" class="dim">–</i></div>
    <div class="row" style="margin-top:8px"><button class="sm pri" id="aTest">▶ Vyskúšať teraz</button>
      <span class="dim" style="font-size:13px">ukáže upozornenie na najbližší prelet na 1 min a povie hlášku</span></div>
    <div class="dim" style="margin-top:8px;font-size:13px">Na displeji sa ukáže odpočet, smer a dráha na oblohe; klik ho zavrie.
      Hlášku číta Google (treba internet), rádio sa na chvíľu stíši a potom hrá ďalej. V nočnom režime je
      (ak nezaškrtneš inak) len upozornenie na displeji; keď je rádio v noci uspané, neupozorňuje.</div>
  </div>
  <div class="card">
    <b>Na displeji – striedanie po nečinnosti</b>
    <div class="chk">
      <label><input type="checkbox" data-b="1"> počasie</label>
      <label><input type="checkbox" data-b="2"> lietadlá</label>
      <label><input type="checkbox" data-b="4"> vesmír</label>
      <label><input type="checkbox" data-b="8"> meniny</label>
    </div>
    <div class="row" style="margin-top:8px">
      <span class="dim">Po nečinnosti:</span>
      <select id="vIdle"><option value="0">nikdy</option><option value="30">30 s</option>
        <option value="60">1 min</option><option value="120">2 min</option>
        <option value="300">5 min</option><option value="600">10 min</option></select>
      <button class="sm" id="vShowS">Ukázať vesmír</button><button class="sm" id="vShowC">Ukázať meniny</button>
    </div>
    <div class="dim" style="margin-top:8px;font-size:13px">Keď je zaškrtnutých viac obrazoviek, striedajú sa každých 30 s.
      Na rádiu: <b>dvojklik</b> prepína Práve hrá → počasie → lietadlá → vesmír → meniny, klik = späť.
      Na vesmíre otáčanie listuje prelety ISS, na meninách dni.</div>
  </div>
</section>

<section id="pS" class="hide">
  <div class="card">
    <b>Aktualizácia firmvéru cez WiFi</b>
    <div class="kv">
      <span>V rádiu je</span><span>verzia <b id="oVer">–</b> <span class="dim" id="oSize"></span></span>
      <span>Posledná udalosť</span><span id="oNote" class="dim">–</span>
    </div>
    <div class="row" style="margin-top:12px">
      <input type="file" id="oFile" accept=".bin,application/octet-stream" style="flex:1;min-width:200px">
      <button class="pri" id="oGo" disabled>Nahrať do rádia</button>
    </div>
    <div id="oChk" style="margin-top:8px;font-size:14px" class="dim">Vyber súbor <b>firmware.bin</b>.</div>
    <div class="bar hide" id="oBar"><i></i></div>
    <div id="oTxt" style="margin-top:6px;font-size:14px"></div>
    <div class="dim" style="margin-top:10px;font-size:13px">
      Kde je súbor: vo VS Code klikni <b>Build</b> (✓), potom je v priečinku projektu
      <code>internet-radio\.pio\build\esp32s3\firmware.bin</code><br>
      Stanice, WiFi a všetky nastavenia ostanú. Nový program sa zapíše vedľa starého a prepne sa naň,
      až keď je celý a skontrolovaný – ak sa prenos preruší, rádio beží ďalej so starou verziou.
      Ak by sa nová verzia pri štarte opakovane zrútila, rádio sa samo vráti k predchádzajúcej.
    </div>
  </div>
  <div class="card">
    <b>Predchádzajúca verzia</b>
    <div id="oOther" class="dim" style="margin-top:6px">–</div>
    <div class="row" style="margin-top:8px">
      <button class="sm" id="oBack" disabled>Vrátiť predchádzajúcu verziu</button>
      <button class="sm" id="oRst">Reštartovať rádio</button>
    </div>
  </div>
  <div class="card">
    <b>Nahrávanie priamo z VS Code cez WiFi</b>
    <div class="dim" style="margin-top:6px;font-size:13px">
      Dole v modrej lište PlatformIO klikni na názov prostredia (<code>env:esp32s3</code>) a vyber
      <code>env:esp32s3-wifi</code>, potom <b>Upload</b> (→). Alebo: ikona PlatformIO → Project Tasks →
      <b>esp32s3-wifi</b> → Upload. Rádio musí byť zapnuté a v tej istej WiFi ako počítač.
      Adresa: <code id="oHost">radio.local</code>, port <span id="oPort">3232</span><span id="oAuth"></span>.
    </div>
    <div class="kv" id="oSys"></div>
  </div>
</section>
</main>
<div id="msg"></div>
<audio id="preview"></audio>

<script>
const $=id=>document.getElementById(id);
const esc=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
let S={stations:[]},editMode=false,results=[],offset=0,lastQuery=null,previewUrl=null;
const PAGE=40, RB=['de1','de2','fi1','all'].map(h=>`https://${h}.api.radio-browser.info`);

function toast(t,err){const m=$('msg');m.textContent=t;m.className=err?'err':'';m.style.display='block';
  clearTimeout(toast.t);toast.t=setTimeout(()=>m.style.display='none',err?4500:2200);}

async function api(path,params,method='POST'){
  const opt={method};
  if(params&&method==='POST'){opt.body=new URLSearchParams(params);}
  const r=await fetch(path+(params&&method==='GET'?'?'+new URLSearchParams(params):''),opt);
  if(!r.ok){throw new Error(await r.text());}
  return r.json();
}
async function act(path,params,okMsg){
  try{S=await api(path,params);render();if(okMsg)toast(okMsg);}catch(e){toast(e.message||'Chyba',true);}
}

function render(){
  $('clock').textContent=(S.date?S.date+'  ':'')+(S.time||'');
  $('nd').textContent=(S.nameday?'Meniny má '+S.nameday:'')+(S.holiday?(S.nameday?' · ':'')+S.holiday:'');
  const cur=S.stations[S.current];
  $('nowSt').textContent=cur?cur.name:'–';
  $('stateTxt').textContent=S.playing?'▶ Práve hrá':'⏸ Zastavené';
  $('nowTi').innerHTML=S.playing?(S.title?'🎵 '+esc(S.title):'<span class="dim">názov skladby nie je k dispozícii</span>'):'';
  $('btnStop').textContent=S.playing?'⏹ Stop':'▶ Hrať';
  $('vol').max=S.volumeMax||21;
  if(document.activeElement!==$('vol'))$('vol').value=S.volume;
  $('volTxt').textContent=S.volume+'/'+(S.volumeMax||21);
  const sl=S.sleepLeft??-1;
  if(document.activeElement!==$('sleep'))$('sleep').value=sl>=0?'-1':'0';
  $('sleepTxt').innerHTML=sl>=0?`rádio stíchne o <b>${Math.ceil(sl/60)} min</b>`+(sl<=60?' (stišuje sa)':''):
    (S.asleep?'rádio spí – displej je zhasnutý':'');
  if(document.activeElement!==$('rot'))$('rot').value=S.rotation??1;
  renderDisp();
  $('cnt').textContent=`(${S.stations.length} z ${S.max})`;
  $('btnEdit').textContent=editMode?'Hotovo':'Upraviť poradie';
  $('mine').innerHTML=S.stations.map((s,i)=>`<li class="${i===S.current?'cur':''}">
    <div class="nm"><b>${i+1}. ${esc(s.name)}</b><small>${esc(s.url)}</small></div>
    ${editMode?`<button class="sm" data-a="up" data-i="${i}" ${i===0?'disabled':''}>▲</button>
      <button class="sm" data-a="down" data-i="${i}" ${i===S.stations.length-1?'disabled':''}>▼</button>
      <button class="sm" data-a="ren" data-i="${i}">✎</button>
      <button class="sm" data-a="del" data-i="${i}" ${S.stations.length<2?'disabled':''}>🗑</button>`
     :`<button class="sm" data-a="play" data-i="${i}">▶</button>`}</li>`).join('');
  renderResults();
  renderWeather();
}

$('mine').onclick=e=>{
  const b=e.target.closest('button');if(!b)return;const i=+b.dataset.i,s=S.stations[i];
  if(b.dataset.a==='play')act('/api/play',{i});
  if(b.dataset.a==='up')act('/api/move',{i,d:-1});
  if(b.dataset.a==='down')act('/api/move',{i,d:1});
  if(b.dataset.a==='del'&&confirm(`Zmazať stanicu „${s.name}“?`))act('/api/remove',{i},'Stanica zmazaná');
  if(b.dataset.a==='ren'){const n=prompt('Nový názov:',s.name);if(n&&n.trim())act('/api/rename',{i,name:n.trim()});}
};
$('btnEdit').onclick=()=>{editMode=!editMode;render();};
$('btnStop').onclick=()=>S.playing?act('/api/stop',{}):act('/api/play',{i:S.current});
$('vol').onchange=e=>act('/api/volume',{v:e.target.value});
$('vol').oninput=e=>$('volTxt').textContent=e.target.value+'/'+(S.volumeMax||21);
$('sleep').onchange=e=>{const m=+e.target.value;if(m<0)return;
  act('/api/sleep',{m},m?`Rádio stíchne o ${m} min`:'Uspávanie vypnuté');e.target.blur();};
// ---------- Displej: jas, nočný režim, šetrič (v8) ----------
const hhmm=m=>String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0');
const toMin=v=>{const[h,m]=(v||'0:0').split(':').map(Number);return h*60+m;};
function renderDisp(){
  const D=S.disp;if(!D)return;
  const keep=id=>document.activeElement===$(id);
  if(!keep('dBri'))$('dBri').value=D.dBri;
  $('dBriTxt').textContent=$('dBri').value+' %';
  if(!keep('nBri'))$('nBri').value=D.nBri;
  $('nBriTxt').textContent=+$('nBri').value?$('nBri').value+' %':'zhasnutý';
  $('nOn').checked=D.nOn;$('nClk').checked=D.nClk;$('svSnow').checked=D.svSnow;
  if(!keep('nFrom'))$('nFrom').value=hhmm(D.nFrom);
  if(!keep('nTo'))$('nTo').value=hhmm(D.nTo);
  if(!keep('sv'))$('sv').value=String(D.sv);
  if(!keep('svMin')){if(![...$('svMin').options].some(o=>+o.value===D.svMin))$('svMin').add(new Option(D.svMin+' min',D.svMin));
    $('svMin').value=String(D.svMin);}
  const st=$('nState');st.textContent=!D.nOn?'vypnutý':D.night?'teraz je noc':'teraz je deň';
  st.className='tag'+(D.nOn&&D.night?' w':'');
  ['nFrom','nTo','nBri','nClk'].forEach(id=>$(id).disabled=!D.nOn);
}
const dispSet=(p,msg)=>act('/api/display',p,msg||'Uložené');
$('dBri').oninput=e=>$('dBriTxt').textContent=e.target.value+' %';
$('dBri').onchange=e=>dispSet({dBri:e.target.value},'Jas uložený');
$('nBri').oninput=e=>$('nBriTxt').textContent=+e.target.value?e.target.value+' %':'zhasnutý';
$('nBri').onchange=e=>dispSet({nBri:e.target.value},'Uložené – na 4 s vidíš nočný jas');
$('nOn').onchange=e=>dispSet({nOn:e.target.checked?1:0},e.target.checked?'Nočný režim zapnutý':'Nočný režim vypnutý');
$('nClk').onchange=e=>dispSet({nClk:e.target.checked?1:0});
$('nFrom').onchange=e=>{if(e.target.value)dispSet({nFrom:toMin(e.target.value)});};
$('nTo').onchange=e=>{if(e.target.value)dispSet({nTo:toMin(e.target.value)});};
$('nTest').onclick=()=>act('/api/display/show',{w:9},'Nočné hodiny na 20 s');
$('sv').onchange=e=>dispSet({sv:e.target.value});
$('svMin').onchange=e=>dispSet({svMin:e.target.value});
$('svSnow').onchange=e=>dispSet({svSnow:e.target.checked?1:0});
document.querySelectorAll('[data-sv]').forEach(b=>b.onclick=()=>act('/api/display/show',{w:b.dataset.sv},'Šetrič na displeji – dotyk enkodéra ho zruší'));
$('rot').onchange=e=>act('/api/rotation',{r:e.target.value},'Displej otočený');
$('rotR').onclick=()=>act('/api/rotation',{r:((S.rotation??1)+1)%4},'Displej otočený');
$('rotL').onclick=()=>act('/api/rotation',{r:((S.rotation??1)+3)%4},'Displej otočený');
$('btnReset').onclick=()=>{if(confirm('Nahradiť celý zoznam predvolenými stanicami?'))act('/api/reset',{},'Obnovené');};
$('mAdd').onclick=()=>{const name=$('mName').value.trim(),url=$('mUrl').value.trim();
  if(!/^https?:\/\//.test(url))return toast('Adresa musí začínať http:// alebo https://',true);
  act('/api/add',{name:name||url,url},'Pridané').then(()=>{$('mName').value='';$('mUrl').value='';});};

let curTab='tMine';
function tab(t){curTab=t;[['tMine','pMine'],['tCat','pCat'],['tW','pW'],['tA','pA'],['tV','pV'],['tS','pS']].forEach(([b,p])=>{
  $(b).className=b===t?'on':'';$(p).className=b===t?'':'hide';});}
$('tMine').onclick=()=>tab('tMine');
$('tCat').onclick=()=>{tab('tCat');if(!lastQuery)search(true);};
$('tW').onclick=()=>tab('tW');
$('tA').onclick=()=>{tab('tA');airRefresh();};
$('tV').onclick=()=>{tab('tV');skyRefresh();};
$('tS').onclick=()=>{tab('tS');otaRefresh();};

// ---------- Lietadlá (adsb.lol cez rádio) ----------
let A=null,aSel=null;
function altColor(p){if(p.alt==='zem')return '#888';if(p.alt==null)return '#fff';
  return p.alt<1500?'#ffe13c':p.alt<5000?'#5aeb64':p.alt<9000?'#46cdff':'#c896ff';}
function drawRadar(){
  const c=$('aRadar'),g=c.getContext('2d'),R=104,cx=110,cy=110;
  g.clearRect(0,0,220,220);g.strokeStyle='#0a5a1e';g.lineWidth=1;
  [R,R/2].forEach(r=>{g.beginPath();g.arc(cx,cy,r,0,7);g.stroke();});
  g.beginPath();g.moveTo(cx-R,cy);g.lineTo(cx+R,cy);g.moveTo(cx,cy-R);g.lineTo(cx,cy+R);g.stroke();
  g.fillStyle='#0a3';g.font='11px sans-serif';g.fillText('S',cx-3,cy-R+13);
  g.fillStyle='#888';g.fillText(A?A.radius+' km':'',170,212);
  g.fillStyle='#ff9f1a';g.beginPath();g.arc(cx,cy,3,0,7);g.fill();
  if(!A)return;
  for(const p of A.planes){const k=p.dist/A.radius*R,a=p.brg*Math.PI/180;
    const x=cx+Math.sin(a)*k,y=cy-Math.cos(a)*k,sel=p.hex===aSel;
    g.save();g.translate(x,y);g.rotate((p.trk||0)*Math.PI/180);g.fillStyle=sel?'#ff9f1a':altColor(p);
    g.beginPath();g.moveTo(0,-7);g.lineTo(1.5,-3);g.lineTo(7,1);g.lineTo(1.5,1);g.lineTo(1,5);g.lineTo(3,7);
    g.lineTo(-3,7);g.lineTo(-1,5);g.lineTo(-1.5,1);g.lineTo(-7,1);g.lineTo(-1.5,-3);g.closePath();g.fill();
    g.restore();
    if(sel){g.strokeStyle='#ff9f1a';g.beginPath();g.arc(x,y,11,0,7);g.stroke();}}
}
function renderAir(){
  if(!A)return;
  $('aPlace').textContent=A.place;
  $('aIdle').textContent=A.idle?('teraz '+(A.idle>=60?A.idle/60+' min':A.idle+' s')):'teraz vypnuté';
  if(document.activeElement!==$('aRad'))$('aRad').value=String(A.radius);
  if(!$('aRad').value){const o=document.createElement('option');o.textContent=A.radius;$('aRad').appendChild(o);$('aRad').value=String(A.radius);}
  $('aGnd').checked=!A.hideGround;
  $('aMap').href=`https://globe.adsb.lol/?lat=${A.lat}&lon=${A.lon}&zoom=9`;
  $('aInfo').textContent=A.valid?`(${A.total} do ${A.radius} km · pred ${A.age} s)`:'';
  const rows=A.planes.map(p=>`<tr data-h="${esc(p.hex)}" class="${p.hex===aSel?'sel':''}">
    <td><a href="https://globe.adsb.lol/?icao=${esc(p.hex)}" target="_blank" rel="noopener" style="color:${altColor(p)}">${esc(p.call)}</a></td>
    <td class="dim">${esc(p.type)}</td>
    <td class="r">${p.alt==='zem'?'na zemi':p.alt==null?'?':p.alt.toLocaleString('sk')+' m'} ${p.vr>300?'↗':p.vr<-300?'↘':''}</td>
    <td class="r">${p.spd}</td><td class="r">${p.dist} ${esc(p.dir)}</td></tr>`).join('');
  $('aTab').innerHTML=rows||`<tr><td colspan="5" class="dim">${A.valid?'Žiadne lietadlá v okruhu.':A.error?'Server s lietadlami je nedostupný, skúšam znova…':'Načítavam…'}</td></tr>`;
  drawRadar();
}
$('aTab').onmouseover=e=>{const tr=e.target.closest('tr');if(tr&&tr.dataset.h&&aSel!==tr.dataset.h){aSel=tr.dataset.h;renderAir();}};
async function airRefresh(){try{A=await api('/api/air',null,'GET');renderAir();}catch(e){}}
async function airSet(params,msg){try{A=await api('/api/air/settings',params);renderAir();toast(msg);}catch(e){toast(e.message||'Chyba',true);}}
$('aRad').onchange=e=>airSet({radius:e.target.value},'Okruh '+e.target.value+' km');
$('aGnd').onchange=e=>airSet({ground:e.target.checked?1:0},'Uložené');
$('aShow').onclick=async()=>{try{A=await api('/api/air/show',{});renderAir();toast('Lietadlá sú na displeji');}catch(e){toast(e.message||'Chyba',true);}};

// ---------- Počasie (Open-Meteo) ----------
function wIcon(c,day=true){
  if(c===0||c===1)return day?(c?'🌤️':'☀️'):'🌙';
  if(c===2)return day?'⛅':'☁️'; if(c===3)return '☁️'; if(c===45||c===48)return '🌫️';
  if(c>=95)return '⛈️'; if((c>=71&&c<=77)||c===85||c===86)return '🌨️';
  if(c>=80||c<=57)return '🌦️'; return '🌧️';
}
const r0=v=>Math.round(v);
const DN=['Nedeľa','Pondelok','Utorok','Streda','Štvrtok','Piatok','Sobota'];
function renderWeather(){
  const w=S.weather;if(!w)return;
  $('wPlace').textContent=`– ${w.place} (${(+w.lat).toFixed(2)}, ${(+w.lon).toFixed(2)})`;
  if(document.activeElement!==$('wIdle'))$('wIdle').value=String(w.idle);
  if(!w.valid){$('wNow').innerHTML='<span class="dim">Načítavam počasie…</span>';return;}
  const days=(w.days||[]).slice(0,4).map((d,i)=>{const dt=new Date(d.date+'T12:00');
    const nm=i===0?'Dnes':i===1?'Zajtra':DN[dt.getDay()];
    return `<div><div class="dim">${nm}</div><div class="ic" title="${esc(d.desc)}">${wIcon(d.code)}</div>
      <b>${r0(d.max)}°</b> <span class="cold">${r0(d.min)}°</span></div>`;}).join('');
  $('wNow').innerHTML=`<div class="wnow"><div class="ic">${wIcon(w.code,w.day)}</div>
    <div><div class="t">${r0(w.temp)} °C</div><div>${esc(w.desc)} · ${esc(w.place)}</div>
    <div class="dim" style="font-size:13px">pocitovo ${r0(w.feels)}° · vietor ${r0(w.wind)} km/h · vlhkosť ${w.hum} %
    · aktualizované pred ${w.age} min</div></div></div><div class="wdays">${days}</div>`;
}
let wResults=[];
async function geoSearch(){
  const q={name:$('wQ').value.trim(),count:8,language:'sk',format:'json'};
  if(!q.name)return;
  $('wRes').innerHTML='<li class="dim">Hľadám…</li>';
  let r=null;
  try{const x=await fetch('https://geocoding-api.open-meteo.com/v1/search?'+new URLSearchParams(q));if(x.ok)r=await x.json();}catch(e){}
  if(!r){try{r=await api('/api/geocode',q,'GET');}catch(e){}}
  if(!r){$('wRes').innerHTML='<li class="dim">Hľadanie sa nepodarilo.</li>';return;}
  wResults=r.results||[];
  $('wRes').innerHTML=wResults.length?wResults.map((p,i)=>`<li><div class="nm"><b>${esc(p.name)}</b>
    <small>${esc([p.admin1,p.country].filter(Boolean).join(', '))} · ${p.latitude.toFixed(2)}, ${p.longitude.toFixed(2)}</small></div>
    <button class="sm pri" data-i="${i}">Vybrať</button></li>`).join(''):'<li class="dim">Nič sa nenašlo.</li>';
}
$('wGo').onclick=geoSearch;
$('wQ').onkeydown=e=>{if(e.key==='Enter')geoSearch();};
$('wRes').onclick=e=>{const b=e.target.closest('button');if(!b)return;const p=wResults[+b.dataset.i];
  act('/api/weather/location',{lat:p.latitude,lon:p.longitude,name:p.name},'Miesto nastavené: '+p.name)
    .then(()=>{$('wRes').innerHTML='';$('wQ').value='';});};
$('wSet').onclick=()=>{const lat=parseFloat($('wLat').value.replace(',','.')),lon=parseFloat($('wLon').value.replace(',','.'));
  if(isNaN(lat)||isNaN(lon))return toast('Zadaj šírku aj dĺžku',true);
  act('/api/weather/location',{lat,lon,name:$('wName').value.trim()},'Miesto nastavené');};
$('wIdle').onchange=e=>act('/api/weather/idle',{s:e.target.value},'Uložené');
$('wShow').onclick=()=>act('/api/weather/show',{},'Počasie je na displeji');

// ---------- Katalóg radio-browser.info ----------
async function rbFetch(q){
  for(const base of RB){
    try{
      const ctl=new AbortController();const t=setTimeout(()=>ctl.abort(),7000);
      const r=await fetch(base+'/json/stations/search?'+new URLSearchParams(q),{signal:ctl.signal});
      clearTimeout(t);if(r.ok)return await r.json();
    }catch(e){}
  }
  // záloha: katalóg stiahne samotné rádio
  return api('/api/search',q,'GET');
}

async function search(fresh){
  if(fresh){offset=0;results=[];}
  const q={hidebroken:'true',order:'clickcount',reverse:'true',limit:PAGE,offset};
  const c=$('cCountry').value,n=$('cName').value.trim(),t=$('cTag').value.trim();
  if(c)q.countrycode=c; if(n)q.name=n; if(t)q.tag=t.toLowerCase();
  lastQuery=q;
  if(fresh)$('res').innerHTML='<li class="dim">Hľadám…</li>';
  try{
    const r=await rbFetch(q);
    const seen=new Set(results.map(x=>x.url));
    for(const s of r){const url=s.url_resolved||s.url;if(!url||seen.has(url))continue;seen.add(url);
      results.push({name:(s.name||'').trim(),url,codec:s.codec,br:s.bitrate,hls:s.hls,tags:s.tags,
        country:s.countrycode,favicon:s.favicon,home:s.homepage});}
    offset+=PAGE;
    $('cMore').className=r.length===PAGE?'sm':'sm hide';
    renderResults();
  }catch(e){$('res').innerHTML='<li class="dim">Katalóg sa nepodarilo načítať. Skús to o chvíľu znova.</li>';}
}

function renderResults(){
  if(!lastQuery)return;
  if(!results.length){$('res').innerHTML='<li class="dim">Nič sa nenašlo.</li>';return;}
  const mine=new Set(S.stations.map(s=>s.url));
  $('res').innerHTML=results.map((s,i)=>{
    const codec=(s.codec||'?').toUpperCase(),ok=/MP3|AAC/.test(codec)&&!s.hls;
    const tags=(s.tags||'').split(',').filter(Boolean).slice(0,3).map(t=>`<span class="tag">${esc(t)}</span>`).join('');
    const have=mine.has(s.url);
    return `<li><div class="nm"><b>${esc(s.name)}</b><small>
      <span class="tag ${ok?'':'w'}">${esc(codec)}${s.br?' '+s.br+'k':''}${s.hls?' HLS':''}</span>${s.country?`<span class="tag">${esc(s.country)}</span>`:''}${tags}</small></div>
      <button class="sm" data-a="pre" data-i="${i}">${previewUrl===s.url?'⏸':'▶'}</button>
      <button class="sm ${have?'':'pri'}" data-a="add" data-i="${i}" ${have?'disabled':''}>${have?'✓ V rádiu':'+ Pridať'}</button></li>`;
  }).join('');
}

$('res').onclick=e=>{
  const b=e.target.closest('button');if(!b)return;const s=results[+b.dataset.i];
  if(b.dataset.a==='add')act('/api/add',{name:s.name,url:s.url},`Pridané: ${s.name}`);
  if(b.dataset.a==='pre'){const a=$('preview');
    if(previewUrl===s.url){a.pause();previewUrl=null;}
    else{a.src=s.url;a.play().catch(()=>toast('Túto stanicu prehliadač neprehrá',true));previewUrl=s.url;}
    renderResults();}
};
$('cGo').onclick=()=>search(true);
$('cMore').onclick=()=>search(false);
['cName','cTag'].forEach(id=>$(id).onkeydown=e=>{if(e.key==='Enter')search(true);});
$('cCountry').onchange=()=>search(true);

// ---------- Vesmír a meniny ----------
let V=null;
const SDN=['Ne','Po','Ut','St','Št','Pi','So'];
const hm=s=>s?s.slice(11,16).replace(/^0/,''):'–';
const dmy=s=>{const d=new Date(s.length>10?s:s+'T12:00');return d.getDate()+'. '+(d.getMonth()+1)+'.';};
function when(s){const d=new Date(s),t=new Date();const a=new Date(t.getFullYear(),t.getMonth(),t.getDate());
  const k=Math.round((new Date(d.getFullYear(),d.getMonth(),d.getDate())-a)/864e5);
  return (k===0?'dnes':k===1?'zajtra':SDN[d.getDay()]+' '+dmy(s))+' '+hm(s);}
function drawMoon(e){const c=$('moonC'),g=c.getContext('2d'),R=44,cx=48,cy=48;g.clearRect(0,0,96,96);
  g.fillStyle='#222';g.beginPath();g.arc(cx,cy,R,0,7);g.fill();
  const k=Math.cos(e*Math.PI/180),wax=e<180;g.fillStyle='#eee';g.beginPath();
  for(let y=-R;y<=R;y++){const hw=Math.sqrt(R*R-y*y);let x0,x1;
    if(wax){x0=hw*k;x1=hw;}else{x0=-hw;x1=-hw*k;}
    if(x1>x0)g.rect(cx+x0,cy+y,x1-x0,1);}
  g.fill();}
function renderSky(){
  if(!V)return;
  $('vPlace').textContent='– '+V.place;
  const box=document.querySelectorAll('#pV .chk input');
  box.forEach(b=>b.checked=!!(V.mask&+b.dataset.b));
  if(document.activeElement!==$('vIdle'))$('vIdle').value=String(V.idle);
  if(V.days&&V.days.length){const t=V.days[0];
    $('vToday').innerHTML=`Dnes: <b style="color:var(--acc);font-size:18px">${esc(t.names||t.holiday||'–')}</b>`+
      (t.holiday&&t.names?`<br><span class="${t.off?'':'dim'}" style="${t.off?'color:#f66':''}">${esc(t.holiday)}${t.off?' – voľno':' (pracovný deň)'}</span>`:'');
    $('vDays').innerHTML=V.days.slice(1).map(d=>`<tr><td class="${d.wd===0||d.wd===6?'we':'dim'}">${SDN[d.wd]} ${dmy(d.date)}</td>
      <td>${esc(d.names)}${d.holiday?` <span class="${d.off?'off':'dim'}">${d.names?'· ':''}${esc(d.holiday)}</span>`:''}</td></tr>`).join('');
  }
  $('vOff').textContent=V.nextOff?(V.nextOff.in===0?'Dnes je voľno: '+V.nextOff.name:
    `Najbližšie voľno: ${V.nextOff.name} (${dmy(V.nextOff.date)}) o ${V.nextOff.in} ${V.nextOff.in===1?'deň':V.nextOff.in<5?'dni':'dní'}`):'';
  if(V.moon){drawMoon(V.moon.elong);$('vPhase').textContent=V.moon.phase;
    $('vIllum').textContent=`osvetlený na ${V.moon.illum} %, vek ${String(V.moon.age).replace('.',',')} dňa`;
    const ph=[['Nov',V.moon.new],['Prvá štvrť',V.moon.first],['Spln',V.moon.full],['Posledná štvrť',V.moon.last]]
      .filter(p=>p[1]).sort((a,b)=>a[1]<b[1]?-1:1);
    $('vPhases').innerHTML=ph.map(p=>`${p[0]}: <b>${dmy(p[1])}</b> <span class="dim">${hm(p[1])}</span>`).join('<br>');}
  if(V.sun){const s=V.sun;
    $('vSun').textContent=s.polar?(s.polar>0?'polárny deň':'polárna noc'):`↑ ${hm(s.rise)}  ↓ ${hm(s.set)}`;
    $('vSun2').textContent=`deň ${Math.floor(s.len/3600)} h ${Math.round(s.len%3600/60)} min · súmrak ${hm(s.dawn)} – ${hm(s.dusk)} · teraz ${String(s.el).replace('.',',')}°`;}
  renderAlert();
  const I=V.iss||{};
  $('vIssInfo').textContent=I.tle?`(dráha z ${dmy(I.epoch)} ${hm(I.epoch)})`:I.error?'(dráhu sa nepodarilo stiahnuť)':'(sťahujem dráhu…)';
  $('vIssNow').innerHTML=I.lat!=null?`Teraz je ISS nad <b>${I.lat}°, ${I.lon}°</b>, ${I.alt} km vysoko`+
    (I.el>0?` – <b style="color:var(--ok)">nad tvojím obzorom (${I.el}° ${I.az}°)</b>`:'')+
    ` · <a href="https://www.google.com/maps/@${I.lat},${I.lon},5z" target="_blank" rel="noopener" style="color:var(--acc)">mapa ↗</a>`:'';
  const P=I.passes||[];
  $('vIss').innerHTML=P.map(p=>`<tr><td>${when(p.aos)}</td><td>${p.el}°</td><td>${esc(p.from)} → ${esc(p.to)}</td>
    <td>${Math.round((new Date(p.los)-new Date(p.aos))/60000)} min</td>
    <td>${p.vis?'<b style="color:var(--ok)">viditeľný</b>':'<span class="dim">nie je vidieť</span>'}</td></tr>`).join('')||
    `<tr><td colspan="5" class="dim">${I.tle?'Žiadny prelet nad 10° v najbližších 48 h.':'Čakám na dráhu ISS…'}</td></tr>`;
}
function renderAlert(){
  const A=V.alert;if(!A)return;
  $('aOn').checked=A.on;$('aVis').checked=A.vis;$('aVoice').checked=A.voice;$('aVN').checked=A.vNight;
  [['aLead',A.lead],['aMin',A.minEl],['aVol',A.vVol]].forEach(([id,v])=>{const e=$(id);
    if(document.activeElement===e)return;
    if(![...e.options].some(o=>o.value==String(v))){const o=document.createElement('option');o.value=v;o.textContent=v;e.add(o);}
    e.value=String(v);});
  if(document.activeElement!==$('aText'))$('aText').value=A.text||'';
  $('aText').placeholder=A.def;
  $('aSample').textContent=A.sample||'(zatiaľ nepoznám žiadny prelet)';
  $('aVN').disabled=$('aVol').disabled=!A.voice;
}
async function skyRefresh(){try{V=await api('/api/sky',null,'GET');renderSky();}catch(e){}}
async function skyAct(path,params,msg){try{V=await api(path,params);renderSky();if(msg)toast(msg);}catch(e){toast(e.message||'Chyba',true);}}
document.querySelectorAll('#pV .chk input').forEach(b=>b.onchange=()=>{let m=0;
  document.querySelectorAll('#pV .chk input').forEach(x=>{if(x.checked)m|=+x.dataset.b;});skyAct('/api/idle',{mask:m},'Uložené');});
$('vIdle').onchange=e=>skyAct('/api/idle',{s:e.target.value},'Uložené');
$('vShowS').onclick=()=>skyAct('/api/space/show',{},'Vesmír je na displeji');
$('vShowC').onclick=()=>skyAct('/api/cal/show',{},'Meniny sú na displeji');
const aSet=p=>skyAct('/api/iss/alert',p,'Uložené');
$('aOn').onchange=e=>aSet({on:e.target.checked?1:0});
$('aVis').onchange=e=>aSet({vis:e.target.checked?1:0});
$('aVoice').onchange=e=>aSet({voice:e.target.checked?1:0});
$('aVN').onchange=e=>aSet({vNight:e.target.checked?1:0});
$('aLead').onchange=e=>aSet({lead:e.target.value});
$('aMin').onchange=e=>aSet({minEl:e.target.value});
$('aVol').onchange=e=>aSet({vVol:e.target.value});
$('aSave').onclick=()=>aSet({text:$('aText').value.trim()});
$('aText').onkeydown=e=>{if(e.key==='Enter')$('aSave').click();};
$('aTest').onclick=()=>skyAct('/api/iss/alert/test',{},'Upozornenie je na displeji');
$('vIssRef').onclick=()=>skyAct('/api/iss/refresh',{},'Sťahujem dráhu ISS…');
async function ndFind(){const q=$('vQ').value.trim();if(!q)return;
  try{const r=await api('/api/nameday',{q},'GET');
    $('vRes').innerHTML=r.found?`<b>${r.day}. ${r.month}.</b> <span class="dim">(${esc(r.names)})</span>`:'<span class="dim">meno nie je v kalendári</span>';}catch(e){}}
$('vGo').onclick=ndFind;$('vQ').onkeydown=e=>{if(e.key==='Enter')ndFind();};

// ---------- Systém: aktualizácia firmvéru ----------
let O=null,F=null,otaBusy=false;
const kb=n=>n>=1048576?(n/1048576).toFixed(2).replace('.',',')+' MB':Math.round(n/1024)+' kB';
async function otaRefresh(){try{O=await api('/api/ota',null,'GET');renderOta();}catch(e){}}
function renderOta(){
  if(!O)return;
  $('oVer').textContent=O.version;
  $('oSize').textContent=`(program ${kb(O.sketch)} z ${kb(O.slot)})`;
  $('oNote').textContent=O.note||'–';
  $('oOther').innerHTML=O.other?`V druhej pozícii je verzia <b>${esc(O.other)}</b>. Môžeš sa na ňu vrátiť (rádio sa reštartuje).`
    :'Druhá pozícia je zatiaľ prázdna – vrátiť sa dá až po prvej aktualizácii cez WiFi.';
  $('oBack').disabled=!O.other||otaBusy;
  $('oHost').textContent=O.host+'.local';$('oPort').textContent=O.otaPort;
  $('oAuth').textContent=O.otaAuth?', s heslom (OTA_PASSWORD)':', bez hesla';
  const up=O.uptime,h=Math.floor(up/3600),m=Math.floor(up%3600/60);
  $('oSys').innerHTML=`<span>IP adresa</span><span>${esc(O.ip)}</span><span>Beží</span><span>${h} h ${m} min</span>`+
    `<span>Voľná RAM / PSRAM</span><span>${kb(O.heap)} / ${kb(O.psram)}</span><span>WiFi signál</span><span>${O.rssi} dBm</span>`+
    `<span>Pozícia programu</span><span>${esc(O.running)}</span>`;
}
// značka "IRADIO-FW|verzia|" v súbore (poskladaná, aby sa nenašla v samotnej stránke)
const TAG=[73,82,65,68,73,79,45,70,87,124];
function findTag(b){
  for(let i=0;i+TAG.length<b.length;i++){
    if(b[i]!==73)continue;let k=1;while(k<TAG.length&&b[i+k]===TAG[k])k++;
    if(k<TAG.length)continue;let v='',j=i+k;
    while(j<b.length&&v.length<16&&b[j]>=32&&b[j]<127&&b[j]!==124)v+=String.fromCharCode(b[j++]);
    if(b[j]===124&&v)return v;
  }
  return null;
}
function otaBar(pct,txt,ok){$('oBar').className='bar'+(pct<0?' hide':'')+(ok?' ok':'');
  $('oBar').firstChild.style.width=Math.max(0,pct)+'%';$('oTxt').innerHTML=txt||'';}
function otaLock(on){otaBusy=on;$('oGo').disabled=on||!F;$('oFile').disabled=on;$('oBack').disabled=on||!(O&&O.other);$('oRst').disabled=on;}
$('oFile').onchange=async e=>{
  F=null;$('oGo').disabled=true;otaBar(-1,'');
  const f=e.target.files[0];if(!f)return;
  const b=new Uint8Array(await f.arrayBuffer());let err='',v=null;
  if(b.length<1024||b[0]!==0xE9)err='Toto nie je firmvér pre ESP32. Vyber súbor firmware.bin.';
  else if((b[12]|b[13]<<8)!==9)err='Tento firmvér je pre iný čip (nie ESP32-S3).';
  else if(!(b[32]===0x32&&b[33]===0x54&&b[34]===0xCD&&b[35]===0xAB))err='Toto je bootloader alebo iný súbor, nie program rádia. Vyber firmware.bin.';
  else if(O&&O.slot&&b.length>O.slot)err=`Súbor (${kb(b.length)}) je väčší ako miesto na program (${kb(O.slot)}).`;
  else if(!(v=findTag(b)))err='Toto nie je firmvér Internetového rádia (chýba v ňom označenie verzie).';
  if(err){$('oChk').innerHTML=`<span style="color:var(--bad)">✖ ${esc(err)}</span>`;return;}
  F=f;$('oGo').disabled=otaBusy;
  $('oChk').innerHTML=`<span style="color:var(--ok)">✔</span> Firmvér rádia, verzia <b>${esc(v)}</b>, ${kb(f.size)}`+
    (O&&v===O.version?' <span class="dim">(rovnaká verzia ako v rádiu)</span>':'');
};
// po reštarte čakaj, kým sa rádio ozve
async function otaWaitBack(msg){
  otaBar(100,msg,true);const t0=Date.now();
  await new Promise(r=>setTimeout(r,5000));
  while(Date.now()-t0<90000){
    try{const r=await fetch('/api/ota',{cache:'no-store'});if(r.ok){O=await r.json();renderOta();
      otaBar(100,`<b style="color:var(--ok)">Hotovo – rádio beží s verziou ${esc(O.version)}.</b>`,true);
      toast('Rádio beží s verziou '+O.version);otaLock(false);refresh();return;}}catch(e){}
    await new Promise(r=>setTimeout(r,2000));
  }
  otaBar(-1,'<span style="color:var(--bad)">Rádio sa zatiaľ neozvalo. Počkaj chvíľu a obnov stránku (alebo pozri displej).</span>');otaLock(false);
}
$('oGo').onclick=()=>{
  if(!F||otaBusy)return;
  const x=new XMLHttpRequest(),fd=new FormData();fd.append('fw',F,'firmware.bin');
  x.open('POST','/api/ota/upload?size='+F.size);
  x.upload.onprogress=e=>{if(e.lengthComputable){const p=Math.round(e.loaded/e.total*100);
    otaBar(p,`Nahrávam… ${kb(e.loaded)} z ${kb(e.total)} (${p} %)`);}};
  x.onload=()=>{
    if(x.status===200){F=null;$('oFile').value='';$('oChk').textContent='';
      otaWaitBack('Zapísané a skontrolované. Rádio sa reštartuje…');}
    else{otaBar(-1,`<span style="color:var(--bad)">✖ ${esc(x.responseText||'Chyba')}</span>`);toast(x.responseText||'Chyba',true);otaLock(false);}
  };
  x.onerror=()=>{otaBar(-1,'<span style="color:var(--bad)">✖ Spojenie s rádiom sa prerušilo. Rádio beží ďalej so starou verziou – skús to znova.</span>');otaLock(false);};
  otaLock(true);otaBar(0,'Začínam…');x.send(fd);
};
$('oBack').onclick=async()=>{
  if(!O||!O.other||!confirm(`Vrátiť rádio na verziu ${O.other}? Rádio sa reštartuje.`))return;
  try{otaLock(true);await api('/api/ota/rollback',{});otaWaitBack('Prepínam na predchádzajúcu verziu, rádio sa reštartuje…');}
  catch(e){toast(e.message||'Chyba',true);otaLock(false);}
};
$('oRst').onclick=async()=>{
  if(!confirm('Reštartovať rádio?'))return;
  try{otaLock(true);await api('/api/restart',{});otaWaitBack('Rádio sa reštartuje…');}catch(e){toast(e.message||'Chyba',true);otaLock(false);}
};

async function refresh(){if(otaBusy)return;try{S=await api('/api/state',null,'GET');render();}catch(e){}}
refresh();setInterval(()=>{refresh();if(otaBusy)return;if(curTab==='tA')airRefresh();if(curTab==='tV')skyRefresh();if(curTab==='tS')otaRefresh();},5000);
</script>
</body></html>)HTML";
