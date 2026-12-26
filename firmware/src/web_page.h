#pragma once
// Webová stránka rádia (HTML + CSS + JavaScript v jednom).
// Katalóg staníc: https://www.radio-browser.info (verejná, bezplatná databáza)
// Počasie a hľadanie miest: https://open-meteo.com (zadarmo, bez kľúča)
// Lietadlá: https://adsb.lol (ADS-B, zadarmo, bez kľúča) – sťahuje rádio
// Vesmír: Slnko, Mesiac a prelety ISS počíta rádio (dráha ISS z celestrak.org)
// Systém: aktualizácia firmvéru cez WiFi (od verzie 7)
// Displej: jas, nočný režim, šetrič obrazovky (od verzie 8)
// Plánované prepnutie stanice (od verzie 11.5)
// Oznam z webu na rádio: gong + hlas + text na displeji (od verzie 11.7)
// Štatistiky počúvania (od verzie 11.12)
// Režim pre seniorov (od verzie 11.14)
#include <pgmspace.h>

#include "room_page.h"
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
#lang{float:right;margin:-2px 0 0 10px;padding:2px 4px;font-size:13px}
#clock{float:right;color:var(--dim);font-size:14px;margin-top:3px}
main{max-width:760px;margin:0 auto;padding:12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:12px;margin-bottom:12px}
#now .st{font-size:20px;font-weight:600;color:var(--acc)}
#now .ti{margin-top:4px;min-height:1.3em}
.row{display:flex;gap:8px;align-items:center;flex-wrap:wrap}
.tabs{display:flex;flex-wrap:wrap;gap:6px;margin-bottom:12px}
.tabs button{flex:1 0 auto;padding:10px 6px;font-size:15px}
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
.big3{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:8px;margin-top:10px}
.big3 div{background:#232323;border-radius:8px;padding:8px 10px}
.big3 b{display:block;font-size:22px;color:var(--acc)}
.big3 span{font-size:13px;color:var(--dim)}
.sbar{height:6px;background:#2a2a2a;border-radius:3px;margin-top:4px;overflow:hidden}
.sbar i{display:block;height:100%;background:var(--acc)}
.chart{display:flex;align-items:flex-end;gap:2px;height:110px;margin-top:10px;border-bottom:1px solid var(--line)}
.chart div{flex:1;background:var(--acc);min-height:1px;border-radius:2px 2px 0 0;opacity:.85}
.chart div.z{background:#333}
.chart div.we{background:#ffd27a}
.axis{display:flex;gap:2px;font-size:11px;color:var(--dim);margin-top:3px}
.axis span{flex:1;text-align:center;overflow:visible;white-space:nowrap}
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
.chk.hide{display:none}
.sw{display:flex;align-items:center;gap:8px;cursor:pointer}
.sw input{width:20px;height:20px;accent-color:var(--acc)}
#moonC{float:left;margin-right:12px}
.bar{height:22px;background:#262626;border:1px solid #3a3a3a;border-radius:8px;overflow:hidden;margin-top:10px}
.bar i{display:block;height:100%;width:0;background:var(--acc);transition:width .2s}
.bar.ok i{background:var(--ok)}
code{background:#262626;padding:1px 5px;border-radius:5px;font-size:13px;word-break:break-all}
.kv{display:grid;grid-template-columns:auto 1fr;gap:4px 12px;font-size:14px;margin-top:6px}
.kv span:nth-child(odd){color:var(--dim)}
.man td,.man th{white-space:normal;vertical-align:top;font-size:13px}
.man td:first-child{color:var(--acc)}
.mu{list-style:disc;padding-left:20px}.mu li{display:list-item;border:0;padding:3px 0}
#pH p{margin:8px 0}.warn{color:#ffb060}
#schSt{flex:1;min-width:140px}#schDays label{white-space:nowrap}
textarea{width:100%;font:inherit;color:var(--text);background:#262626;border:1px solid #3a3a3a;border-radius:8px;padding:8px 10px;resize:vertical}
.qk{display:flex;flex-wrap:wrap;gap:8px;margin-top:8px}.qk button{text-align:left;padding:10px 12px}
#nGo{font-size:17px;padding:10px 18px}
.chips{display:flex;flex-wrap:wrap;gap:6px;margin:8px 0}
.chip{display:inline-flex;align-items:center;gap:2px;background:var(--line);border-radius:14px;padding:3px 4px 3px 10px;font-size:13px}
.chip button{background:none;border:0;color:var(--dim,#889);padding:0 5px;font-size:13px;cursor:pointer;min-width:0}
.chip button:hover{color:var(--acc)}
/* náhľad displeja (v11.15) */
.lcdw{position:relative;margin:10px auto 0;width:min(100%,480px);aspect-ratio:1;background:#000;border:10px solid #050505;border-radius:14px;box-shadow:0 0 0 2px #333}
#lcd{display:block;width:100%;height:100%;image-rendering:pixelated;transition:opacity .3s;touch-action:none;cursor:ns-resize}
#lcdOff{position:absolute;inset:0;display:flex;align-items:center;justify-content:center;color:#888;font-size:15px;text-align:center;pointer-events:none;padding:20px}
.enc{display:flex;gap:8px;justify-content:center;margin-top:10px;max-width:480px;margin-left:auto;margin-right:auto}
.enc button{flex:1;padding:12px 6px;font-size:16px}
.enc button.k{flex:1.4}
</style></head><body>
<header><select id="lang" title="Jazyk / Language"><option value="sk">SK</option><option value="cs">CZ</option><option value="en">EN</option></select><span id="clock"></span><h1>📻 Internetové rádio</h1><div id="nd"></div></header>
<main>
<div class="card" id="now">
  <div class="dim" id="stateTxt">Práve hrá</div>
  <div class="st" id="nowSt">…</div>
  <div class="ti" id="nowTi"></div>
  <div class="row" style="margin-top:10px">
    <button id="btnStop" class="sm">⏹ Stop</button>
    <button id="btnPow" class="sm">⏻ Vypnúť</button>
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
  <div class="row" style="margin-top:8px">
    <span class="dim">🔊 Hlasitosť po zapnutí</span>
    <select id="sVol"><option value="255">ako naposledy</option><option value="2">2</option><option value="4">4</option>
      <option value="6">6</option><option value="8">8</option><option value="10">10</option><option value="12">12</option><option value="14">14</option></select>
  </div>
</div>

<div class="tabs">
  <button id="tN">📢 Oznam</button>
  <button id="tMine" class="on">Moje stanice</button>
  <button id="tCat">Katalóg</button>
  <button id="tW">Počasie</button>
  <button id="tA">Lietadlá</button>
  <button id="tV">Vesmír</button>
  <button id="tSe">👵 Senior</button>
  <button id="tSt">📊 Štatistiky</button>
  <button id="tD">🖥 Displej</button>
  <button id="tS">Systém</button>
  <button id="tH">Návod</button>
</div>

<section id="pN" class="hide">
  <div class="card">
    <b>📢 Oznam na rádio</b>
    <textarea id="nText" maxlength="150" rows="3" style="margin-top:8px" placeholder="Napíš, čo má rádio povedať… (napr. Peter, poď na obed!)"></textarea>
    <div class="row" style="margin-top:8px">
      <button class="pri" id="nGo">📢 Vyhlásiť</button>
      <button id="nRep" disabled>🔁 Zopakovať</button>
      <span class="dim" id="nCnt" style="margin-left:auto">0/150</span>
    </div>
    <div id="nSt" style="margin-top:8px;font-size:14px"></div>
    <div id="nLast" class="dim" style="margin-top:4px;font-size:14px"></div>
  </div>
  <div class="card">
    <b>Rýchle hlášky</b> <span class="dim">klik = hneď vyhlásiť</span>
    <div id="nQuick" class="qk"></div>
    <div id="nEdit" class="hide" style="margin-top:8px">
      <textarea id="nQText" rows="8"></textarea>
      <div class="dim" style="margin-top:4px;font-size:13px">Jedna hláška na riadok, najviac 8.</div>
      <div class="row" style="margin-top:8px">
        <button class="sm pri" id="nQSave">Uložiť hlášky</button>
        <button class="sm" id="nQDef">Predvolené hlášky</button>
        <button class="sm" id="nQCancel">Zrušiť</button>
      </div>
    </div>
    <div class="row" style="margin-top:8px"><button class="sm" id="nQEdit">✎ Upraviť hlášky</button></div>
  </div>
  <div class="card">
    <b>⏰ Pripomienky</b> <span class="dim" id="rCnt"></span>
    <div id="rAct" class="hide" style="margin-top:8px;padding:8px;border:1px solid var(--warn,#e0a030);border-radius:8px">
      <span id="rActTxt"></span> <button class="sm pri" id="rAck">✔ Potvrdiť</button>
    </div>
    <ul id="rList"></ul>
    <input type="text" id="rText" maxlength="100" style="margin-top:8px;width:100%;box-sizing:border-box" placeholder="Na čo pripomenúť… (napr. Vyniesť smeti)">
    <div class="row" style="margin-top:8px">
      <select id="rOnce"><option value="1">jednorazovo</option><option value="0">opakovane</option></select>
      <input type="date" id="rDate"><span id="rDays" class="chk hide" style="margin-top:0"></span>
      <span class="dim">o</span><input type="time" id="rTime">
      <button class="pri" id="rAdd">Pridať pripomienku</button>
    </div>
    <div class="row" style="margin-top:8px">
      <span class="dim">nepotvrdenú zopakovať</span>
      <select id="rRep"><option value="0">nie</option><option value="2">po 2 min</option><option value="5">po 5 min</option>
        <option value="10">po 10 min</option><option value="15">po 15 min</option><option value="30">po 30 min</option></select>
      <select id="rCntSel"><option value="1">1×</option><option value="2">2×</option><option value="3">3×</option>
        <option value="5">5×</option><option value="10">10×</option></select>
      <label><input type="checkbox" id="rNight"> aj v noci so zvukom</label>
    </div>
    <div class="dim" style="margin-top:8px;font-size:13px" data-h="rHelp">V nastavený čas zaznie gong, rádio prečíta pripomienku
      a ukáže ju veľkým písmom na displeji – aj keď je vypnuté alebo uspané. <b>Klik</b> na gombík (alebo ✔ Potvrdiť tu) ju potvrdí,
      inak sa po nastavenom čase zopakuje. V nočnom režime len svieti na displeji, bez zvuku.
      Jednorazová sa po pripomenutí sama zmaže. Hlasitosť a gong sú ako pri oznamoch (nižšie).</div>
  </div>
  <div class="card">
    <b>Nastavenia oznamu</b>
    <div class="row" style="margin-top:8px">
      <span class="dim">hlasitosť</span>
      <select id="nVol"><option value="0">ako rádio (aspoň 8)</option><option value="6">tichšie (6)</option>
        <option value="10">stredne (10)</option><option value="14">hlasnejšie (14)</option><option value="18">hlasno (18)</option>
        <option value="21">najhlasnejšie</option></select>
      <label><input type="checkbox" id="nGong"> gong</label>
      <label><input type="checkbox" id="nVoice"> prečítať text</label>
    </div>
    <div class="dim" style="margin-top:8px;font-size:13px" data-h="nHelp">Rádio stíši stanicu, zaznie gong, prečíta text (Google, v jazyku rozhrania)
      a potom hrá ďalej. Text sa ukáže veľkým písmom na displeji – klik alebo otočenie ho zavrie, dvojklik ho zopakuje.
      Funguje aj pri vypnutom rádiu a v nočnom režime. Bez internetu zaznie len gong a text je na displeji.
      Tip: stránku si ulož na plochu mobilu ako <code>http://radio.local/#oznam</code> – otvorí sa rovno táto záložka.</div>
  </div>
</section>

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
    <b>⏰ Plánované prepnutie</b> <span class="dim" id="schCnt"></span>
    <ul id="schList"></ul>
    <div class="row" style="margin-top:8px">
      <select id="schSt"></select>
      <select id="schOnce"><option value="1">jednorazovo</option><option value="0">opakovane</option></select>
    </div>
    <div class="row" style="margin-top:8px">
      <input type="date" id="schDate"><span id="schDays" class="chk hide" style="margin-top:0"></span>
      <span class="dim">o</span><input type="time" id="schTime">
    </div>
    <div class="row" style="margin-top:8px">
      <label><input type="checkbox" id="schOn"> zapnúť aj vtedy, keď rádio nehrá</label>
      <button class="pri" id="schAdd">Pridať plán</button>
    </div>
    <div class="dim" style="margin-top:8px;font-size:13px" data-h="schHelp">V nastavený čas rádio prepne na vybranú stanicu
      a na 5 s to ukáže na displeji. <b>Jednorazový</b> plán sa po vykonaní sám zmaže, <b>opakovaný</b> platí vo vybrané dni každý týždeň.
      Keď rádio práve nehrá (vypnuté, zastavené, uspané), plán sa preskočí. Ak zaškrtneš „zapnúť“, rádio vtedy zapne a začne hrať.
      V noci pri stmavenom displeji prepne potichu, bez oznamu.</div>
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
    <div class="dim" style="margin-top:8px;font-size:13px" data-h="cat">Zoradené podľa obľúbenosti. Najistejšie hrajú stanice <span class="tag">MP3</span> a <span class="tag">AAC</span>.
      Tlačidlom ▶ si stanicu môžeš najprv vypočuť tu v prehliadači.</div>
  </div>
  <div class="card"><ul id="res"><li class="dim">Vyber krajinu a klikni Hľadať.</li></ul>
    <div class="row" style="justify-content:center;margin-top:8px"><button id="cMore" class="sm hide">Ďalšie stanice</button></div>
  </div>
  <div class="card">
    <b>🌍 Katalóg na rádiu</b>
    <div class="dim" style="margin:6px 0;font-size:13px" data-h="ceHelp">Na rádiu: podrž gombík → menu → <i>Katalóg staníc</i> → Žánre / Krajiny.
      Tu nastavíš, čo v tých zoznamoch bude. ✕ = odobrať, ◀ = posunúť vyššie. Zmeny sa hneď uložia do rádia.</div>
    <div style="margin-top:10px"><b>Žánre</b> <span class="dim" id="ceGn"></span></div>
    <div id="ceG" class="chips"></div>
    <div class="row">
      <input type="search" id="ceGIn" list="ceGList" placeholder="žáner po anglicky (napr. salsa)" style="max-width:240px">
      <datalist id="ceGList"></datalist>
      <button class="sm" id="ceGAdd">+ Pridať žáner</button>
    </div>
    <div style="margin-top:12px"><b>Krajiny</b> <span class="dim" id="ceCn"></span></div>
    <div id="ceC" class="chips"></div>
    <div class="row">
      <select id="ceCSel" style="max-width:240px"></select>
      <button class="sm" id="ceCAdd">+ Pridať krajinu</button>
    </div>
    <div class="dim hide" id="ceErr" style="font-size:13px;margin-top:6px"></div>
    <div class="row" style="justify-content:flex-end;margin-top:8px"><button class="sm" id="ceReset">Predvolené žánre a krajiny</button></div>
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
    <div class="dim" style="margin-top:8px;font-size:13px" data-h="wHelp">Na rádiu: <b>dvojklik</b> na obrazovke „Práve hrá“ otvorí počasie, klik alebo otočenie ho zavrie.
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
    <div class="dim" style="margin-top:8px;font-size:13px" data-h="aCenter">Stred okruhu je miesto z počasia: <b id="aPlace"></b> (zmeníš v záložke Počasie).</div>
  </div>
  <div class="card">
    <b>Na displeji</b>
    <div class="row" style="margin-top:8px">
      <button class="sm" id="aShow">Ukázať teraz</button>
      <span class="dim">Striedanie obrazoviek po nečinnosti nastavíš v záložke Vesmír.</span>
    </div>
    <div class="dim" style="margin-top:8px;font-size:13px" data-h="aHelp">Na rádiu: <b>dvojklik</b> na „Práve hrá“ = počasie, ďalší <b>dvojklik</b> = lietadlá.
      Otáčaním vyberáš lietadlo, klik = späť. Čas nečinnosti sa nastavuje v záložke Počasie (<span id="aIdle"></span>).
      Údaje: <a href="https://adsb.lol" target="_blank" rel="noopener" style="color:var(--acc)">adsb.lol</a>, obnova každých 15 s, kým je radar na displeji alebo je otvorená táto záložka.</div>
  </div>
</section>

<section id="pV" class="hide">
  <div class="card">
    <b>Meniny a sviatky</b> <select id="calV" class="sm" style="padding:2px 4px;font-size:13px;margin-left:6px"><option value="SK">SK</option><option value="CZ">CZ</option></select>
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
    <div class="dim" style="margin-top:8px;font-size:13px"><span data-h="issHelp">Prelety nad 10° za najbližších 48 h. <span style="color:var(--ok)">Viditeľný</span> = ty si v tme a ISS je osvetlená Slnkom (svieti ako jasná hviezda, ktorá sa pohybuje).
      Dráha ISS sa sťahuje z <a href="https://celestrak.org" target="_blank" rel="noopener" style="color:var(--acc)">CelesTrak</a> raz za 12 h, prelety počíta rádio.</span> <button class="sm" id="vIssRef">Stiahnuť dráhu znova</button></div>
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
    <div class="dim" style="margin-top:6px;font-size:13px" data-h="alPh">Do textu môžeš vložiť:
      <code>{za}</code> o koľko (o 5 minút), <code>{cas}</code> začiatok, <code>{smer}</code> kde sa objaví (na <i>juhozápade</i>),
      <code>{vyska}</code> max. výška v stupňoch, <code>{koniec}</code> kde zapadne, <code>{trvanie}</code> dĺžka preletu.</div>
    <div style="margin-top:8px;font-size:14px">Hláška bude znieť: <i id="aSample" class="dim">–</i></div>
    <div class="row" style="margin-top:8px"><button class="sm pri" id="aTest">▶ Vyskúšať teraz</button>
      <span class="dim" style="font-size:13px">ukáže upozornenie na najbližší prelet na 1 min a povie hlášku</span></div>
    <div class="dim" style="margin-top:8px;font-size:13px" data-h="alHelp">Na displeji sa ukáže odpočet, smer a dráha na oblohe; klik ho zavrie.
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
    <div class="dim" style="margin-top:8px;font-size:13px" data-h="idleHelp">Keď je zaškrtnutých viac obrazoviek, striedajú sa každých 30 s.
      Na rádiu: <b>dvojklik</b> prepína Práve hrá → počasie → lietadlá → vesmír → meniny, klik = späť.
      Na vesmíre otáčanie listuje prelety ISS, na meninách dni.</div>
  </div>
</section>

<section id="pH" class="hide">
  <div class="card" data-h="mCtl"><b>🎛️ Ovládanie gombíkom</b>
<p><b>otočenie</b> · <b>klik</b> (krátko stlačiť) · <b>dvojklik</b> (2× rýchlo za sebou) · <b>podržanie</b> (asi 1 s, platí po pustení)</p>
<table class="man">
<tr><th>Obrazovka</th><th>Otočenie</th><th>Klik</th><th>Dvojklik</th><th>Podržanie</th></tr>
<tr><td>Práve hrá</td><td>hlasitosť</td><td>zoznam staníc</td><td>počasie</td><td>menu</td></tr>
<tr><td>Zoznam staníc</td><td>výber stanice</td><td>prehrať</td><td>–</td><td>späť</td></tr>
<tr><td>Menu</td><td>výber položky</td><td>potvrdiť</td><td>–</td><td>späť</td></tr>
<tr><td>Počasie</td><td>späť + hlasitosť</td><td>späť</td><td>lietadlá</td><td>stop / hrať</td></tr>
<tr><td>Lietadlá</td><td>výber lietadla</td><td>späť</td><td>vesmír</td><td>stop / hrať</td></tr>
<tr><td>Vesmír</td><td>ďalší prelet ISS</td><td>späť</td><td>meniny</td><td>stop / hrať</td></tr>
<tr><td>Meniny</td><td>listovanie po dňoch</td><td>späť</td><td>späť</td><td>stop / hrať</td></tr>
<tr><td>Oznam</td><td>zavrieť</td><td>zavrieť</td><td>zopakovať</td><td>zavrieť</td></tr>
<tr><td>QR kód webu</td><td>IP / radio.local</td><td>späť</td><td>späť</td><td>späť</td></tr>
<tr><td>Katalóg (zoznamy)</td><td>výber</td><td>otvoriť / vyskúšať</td><td>–</td><td>o krok späť</td></tr>
<tr><td>Skúška z katalógu</td><td>hlasitosť</td><td>späť do zoznamu</td><td>počasie</td><td>uložiť do staníc</td></tr>
</table>
<p>„Späť“ = na obrazovku Práve hrá. Zo zoznamu staníc a z menu sa rádio vráti samo po 30 s.
V menu je Stop/Hrať, Katalóg staníc, Vypnúť, QR kód webu, Uspať o 15–90 min (a Zrušiť, keď uspávanie beží).</p>
<p class="warn">⚠️ Podržanie <b>5 sekúnd</b> kdekoľvek vymaže nastavenie WiFi a rádio sa reštartuje do režimu nastavenia WiFi.</p></div>
  <div class="card" data-h="mPow"><b>⏻ Vypnutie a zapnutie</b>
<ul class="mu">
<li><b>Vypnúť:</b> na Práve hrá stoč hlasitosť na 0 a otoč ešte raz doľava – 3 s beží „Vypínam…“ (otočenie doprava to zruší).
Alebo v menu <i>Vypnúť</i>, alebo na webe ⏻ Vypnúť.</li>
<li><b>Vypnuté rádio</b> nehrá, ale ostáva v WiFi: displej strieda počasie, lietadlá, vesmír a meniny a web funguje.</li>
<li><b>Zapnúť:</b> na Práve hrá (alebo počasí) otoč doprava, alebo podrž gombík na inej obrazovke, alebo na webe ▶ Hrať.</li>
<li><b>Hlasitosť po zapnutí</b> (aj po zapojení do zásuvky) nastavíš hore na tejto stránke: pevná (predvolene 6) alebo „ako naposledy“.</li>
<li>Po výpadku prúdu sa rádio vráti do stavu, v akom bolo – hrá alebo je vypnuté.</li>
</ul></div>
  <div class="card" data-h="mSleep"><b>💤 Uspávanie</b>
<p>Podrž gombík → menu → <i>Uspať o 15–90 min</i>, alebo na webe 💤 Uspávanie. Poslednú minútu sa rádio postupne stišuje,
potom prestane hrať a displej zhasne (v noci ostanú stlmené hodiny). Prvý dotyk gombíka len rozsvieti displej;
hrať znova spustíš v menu <i>Hrať</i>, výberom stanice alebo na webe.</p></div>
  <div class="card" data-h="mSched"><b>⏰ Plánované prepnutie stanice</b>
<p>Na webe v záložke Moje stanice → <i>Plánované prepnutie</i>: vyber stanicu, kedy (<b>jednorazovo</b> dátum a čas,
alebo <b>opakovane</b> vo vybrané dni v týždni) a klikni <i>Pridať plán</i>. Jednorazový plán sa po vykonaní sám zmaže,
ktorýkoľvek plán zmažeš 🗑. Bez zaškrtnutia „zapnúť“ sa prepína len vtedy, keď rádio hrá; so zaškrtnutím
ho plán aj zapne (tak sa dá použiť ako budík). Ak bolo rádio v ten čas odpojené z prúdu, jednorazový plán prepadne.</p></div>
  <div class="card" data-h="mDisp"><b>🌙 Displej: noc, šetrič, striedanie</b>
<ul class="mu">
<li><b>Nočný režim</b> (predvolene 22:00–6:30): po 30 s bez dotyku displej stmavne a ukáže veľké hodiny.</li>
<li><b>Šetrič</b> (sneh, hviezdy, analógové hodiny; predvolene po 10 min): keď sa rádia dlho nikto nedotkne.</li>
<li>Pri stmavenom displeji, nočných hodinách aj šetriči <b>prvý dotyk len rozsvieti</b> – nič nezmení.</li>
<li><b>Striedanie obrazoviek</b> po nečinnosti (počasie, lietadlá, vesmír, meniny) – záložka Vesmír.</li>
<li>Jas, nočný režim, šetrič a otočenie displeja – záložka Moje stanice.</li>
</ul></div>
  <div class="card" data-h="mAnn"><b>📢 Oznam z webu</b>
<p>V záložke <i>Oznam</i> napíš text (alebo klikni na rýchlu hlášku) a daj <b>Vyhlásiť</b> – napríklad z mobilu v inej izbe.
Rádio stíši stanicu, zaznie gong, prečíta text a potom hrá ďalej. Na displeji sa text ukáže veľkým písmom:
<b>klik</b> alebo otočenie ho zavrie, <b>dvojklik</b> ho zopakuje (na webe 🔁 Zopakovať).</p>
<ul class="mu">
<li>Funguje aj pri <b>vypnutom</b> rádiu, pri uspaní aj v <b>nočnom režime</b> (displej sa rozsvieti).</li>
<li>Hlas číta Google (treba internet). Keď nie je dostupný, zaznie aspoň gong a text je na displeji.</li>
<li>Rýchle hlášky si upravíš tlačidlom ✎ Upraviť hlášky (jedna na riadok, najviac 8). Hlasitosť oznamu, gong a čítanie nastavíš pod nimi.</li>
<li>Na displeji ostane oznam, kým ho niekto nezavrie (najviac 30 minút).</li>
</ul></div>
  <div class="card" data-h="mRem"><b>⏰ Pripomienky</b>
<p>V záložke <i>Oznam</i> → <i>Pripomienky</i> napíš text (napr. „Vyniesť smeti“), vyber <b>jednorazovo</b> (dátum a čas)
alebo <b>opakovane</b> (dni v týždni a čas) a klikni <i>Pridať pripomienku</i>. Zmažeš ju 🗑.</p>
<ul class="mu">
<li>V ten čas zaznie gong, rádio povie „Pripomienka: …“ a text ukáže veľkým písmom – aj keď je vypnuté alebo uspané.</li>
<li><b>Klik</b> alebo otočenie gombíka pripomienku <b>potvrdí</b>, <b>dvojklik</b> ju zopakuje. Potvrdiť sa dá aj na webe ✔ Potvrdiť.</li>
<li>Nepotvrdená sa zopakuje (predvolene o 5 min, najviac 3×), potom ostane na displeji bez zvuku.</li>
<li>V <b>nočnom režime</b> len svieti na displeji bez zvuku (dá sa zmeniť: „aj v noci so zvukom“).</li>
<li>Ak bolo rádio v ten čas odpojené z prúdu dlhšie ako 15 min, jednorazová pripomienka prepadne.</li>
</ul></div>
  <div class="card" data-h="mSen"><b>👵 Režim pre seniorov</b>
<p>Záložka <i>Senior</i>: každú funkciu zapneš zvlášť, vypnuté funguje ako doteraz.</p>
<ul class="mu">
<li><b>Lieky:</b> pripomienka „Čas na lieky“, na displeji LIEKY; <b>klik</b> = vzal som si (zapíše sa do záznamu).</li>
<li><b>Hovoriace hodiny:</b> <b>dvojklik</b> povie čas, dátum, počasie a meniny (aj v noci na zhasnutom displeji); voliteľne každú hodinu.</li>
<li><b>Veľké písmo:</b> obrazovka Práve hrá s veľkými hodinami a stanicou. <b>Jednoduchý režim:</b> klik = ďalšia stanica.</li>
<li><b>Minimálna hlasitosť:</b> gombíkom sa nedá stíšiť úplne. <b>Nočné svetlo:</b> v noci slabé teplé svetlo s hodinami.</li>
<li><b>Rodinný kalendár:</b> tajná adresa iCal (Google Kalendár) – lekár, narodeniny deň vopred a v deň udalosti.</li>
</ul></div>
  <div class="card" data-h="mIss"><b>🛰️ Upozornenie na ISS</b>
<p>Keď ho zapneš (záložka Vesmír), rádio pred preletom vesmírnej stanice ukáže odpočet, smer a dráhu na oblohe
a môže povedať hlášku. Klik alebo otočenie ho zavrie. Keď je rádio vypnuté, upozorní len na displeji;
v noci uspané rádio neupozorňuje.</p></div>
  <div class="card" data-h="mSt"><b>📻 Stanice</b>
<ul class="mu">
<li><b>Katalóg:</b> vyber krajinu alebo hľadaj názov či žáner, ▶ si stanicu vypočuješ v prehliadači, <b>+ Pridať</b> ju uloží do rádia.</li>
<li><b>Moje stanice:</b> ▶ pri stanici ju pustí v rádiu; <i>Upraviť poradie</i> = presúvanie, premenovanie, mazanie.</li>
<li>Vlastnú stanicu pridáš adresou streamu (http:// alebo https://). Najistejšie hrajú MP3 a AAC.</li>
</ul></div>
  <div class="card" data-h="mCat"><b>🌍 Katalóg na rádiu</b>
<p>Podrž gombík → menu → <i>Katalóg staníc</i> → <i>Žánre</i> alebo <i>Krajiny</i> → vyber napr. Jazz alebo Brazília.
Rádio stiahne najobľúbenejšie stanice z <a href="https://www.radio-browser.info" target="_blank" rel="noopener" style="color:var(--acc)">radio-browser.info</a>
(rovnaký katalóg ako na tejto stránke). <b>Klik</b> na stanicu = vyskúšať – hrá, ale do tvojich staníc sa neuloží.
Počas skúšky <b>podrž</b> gombík = uložiť do Mojich staníc, <b>klik</b> = späť do zoznamu a skúsiť ďalšiu.
V zoznamoch <b>podržanie</b> = o krok späť. Ktoré žánre a krajiny sú v menu, nastavíš v záložke Katalóg.</p>
</div>
  <div class="card" data-h="mBak"><b>💾 Záloha nastavení</b>
<ul class="mu">
<li><b>Stiahnuť:</b> záložka Systém → <i>⬇ Stiahnuť zálohu</i>. Uloží sa súbor <code>radio-zaloha-RRRR-MM-DD.json</code> so stanicami a všetkými nastaveniami.</li>
<li><b>Obnoviť:</b> vyber súbor zálohy → <i>⬆ Obnoviť zo zálohy</i>. Rádio súbor skontroluje, nahradí stanice aj nastavenia a reštartuje sa.</li>
<li>WiFi, heslá ani stav aktualizácie sa nezálohujú – rádio ostane v tej istej sieti. Záloha sa dá nahrať aj do druhého rádia.</li>
</ul></div>
  <div class="card" data-h="mQr"><b>📱 QR kód webu</b>
<p>Podrž gombík → menu → <i>QR kód webu</i>. Na displeji sa ukáže QR kód s adresou tejto stránky –
naskenuj ho fotoaparátom mobilu (mobil musí byť v tej istej WiFi). <b>Otočenie</b> prepína medzi IP adresou
a <code>radio.local</code> (IP funguje všade, radio.local nie na každom Androide), <b>klik</b> = späť. Sám sa zavrie po 3 min.</p>
<ul class="mu">
<li>Keď rádio nastavuje WiFi (sieť <code>Radio-Setup</code>), na displeji je QR kód na pripojenie k nej – stačí ho naskenovať.</li>
<li>Po nastavení novej WiFi rádio samo ukáže QR kód webu.</li>
</ul></div>
  <div class="card" data-h="mStat"><b>📊 Štatistiky počúvania</b>
<p>Záložka <i>Štatistiky</i>: koľko hodín si počúval spolu, dnes a za posledný týždeň, poradie staníc, graf za posledných 30 dní
a kedy počúvaš (hodina dňa, deň v týždni). Ráta sa len čas, keď stanica naozaj hrá. Údaje sa ukladajú každých 10 minút
(šetrí to pamäť), sú aj v zálohe nastavení a vynuluješ ich tlačidlom 🗑 Vynulovať štatistiky.</p></div>
  <div class="card" data-h="mLcd"><b>🖥 Displej na webe</b>
<p>Záložka <i>🖥 Displej</i> ukazuje, čo je práve na displeji rádia (obnovuje sa niekoľkokrát za sekundu), a tlačidlami pod ním
ovládaš rádio ako gombíkom: <b>Doľava / Doprava</b> = otočenie, <b>Klik</b>, <b>2× klik</b> a <b>Podržať</b> (menu).
Na počítači funguje aj koliesko myši nad obrazom a klávesy ← → Enter, na mobile ťahanie prstom hore/dole po obraze.
Priamy odkaz: <code>http://radio.local/#displej</code>.</p></div>
  <div class="card" data-h="mWifi"><b>📶 WiFi, web a aktualizácia</b>
<ul class="mu">
<li><b>Táto stránka:</b> <code>http://radio.local</code> alebo IP adresa z obrazovky Práve hrá (mobil aj počítač v tej istej WiFi).</li>
<li><b>Nová WiFi:</b> ak sa rádio nepripojí, vytvorí sieť <code>Radio-Setup</code> – pripoj sa k nej mobilom,
otvorí sa stránka (inak <code>192.168.4.1</code>), vyber svoju WiFi a zadaj heslo.</li>
<li><b>Aktualizácia:</b> záložka Systém → vyber <code>firmware.bin</code> → Nahrať do rádia. Stanice, WiFi a nastavenia ostanú;
ak by nová verzia nefungovala, rádio sa vráti na predchádzajúcu.</li>
</ul></div>
</section>

<section id="pD" class="hide">
  <div class="card">
    <b>🖥 Displej rádia naživo</b>
    <div class="lcdw"><canvas id="lcd" width="240" height="240"></canvas><div id="lcdOff" class="hide"></div></div>
    <div class="enc">
      <button id="eL" title="Otočiť gombík doľava">⟲ Doľava</button>
      <button id="eC" class="pri k" title="Krátko stlačiť gombík">Klik</button>
      <button id="eR" title="Otočiť gombík doprava">Doprava ⟳</button>
    </div>
    <div class="enc">
      <button id="eD" title="Dvakrát rýchlo stlačiť">2× klik</button>
      <button id="eH" title="Podržať gombík asi 1 s (menu)">Podržať</button>
    </div>
    <div class="dim" style="margin-top:10px;font-size:13px">Tlačidlá robia to isté ako gombík na rádiu. Koliesko myši alebo ťahanie prstom po obraze = otáčanie,
      klávesy ← → = otáčanie, Enter = klik, D = 2× klik, H = podržať.</div>
    <div id="lcdErr" class="dim" style="margin-top:6px;font-size:13px"></div>
  </div>
</section>

<section id="pSe" class="hide">
  <div class="card">
    <b>👵 Režim pre seniorov</b>
    <div class="dim" style="margin-top:6px;font-size:14px" data-h="seIntro">Každú funkciu zapneš zvlášť – čo je vypnuté, rádio robí ako doteraz.
      Nič z toho neposiela správy von z domu. Nastavenia sú aj v zálohe nastavení.</div>
  </div>
  <div class="card">
    <label class="sw"><input type="checkbox" id="sePills"> <b>💊 Lieky</b></label>
    <div id="sePillsD" class="hide">
      <ul id="seMedList" style="margin-top:6px"></ul>
      <input type="text" id="seMedText" maxlength="100" style="margin-top:8px;width:100%;box-sizing:border-box" placeholder="Ktoré lieky… (napr. Ranné lieky – 1 tableta)">
      <span id="seMedDays" class="chk"></span>
      <div class="row" style="margin-top:8px">
        <span class="dim">o</span><input type="time" id="seMedTime">
        <button class="pri" id="seMedAdd">💊 Pridať liek</button>
      </div>
      <div style="margin-top:12px"><b style="font-size:15px">Záznam</b> <span class="dim">✔ vzal(a) si · ✖ nepotvrdené</span></div>
      <ul id="seMedLog" style="margin-top:4px"></ul>
      <div class="row" style="margin-top:6px"><button class="sm" id="seMedClear">🗑 Vymazať záznam</button></div>
      <div class="dim" style="margin-top:8px;font-size:13px" data-h="sePillsH">V nastavený čas zaznie gong, rádio povie „Čas na lieky: …“ a na displeji je
        veľkým písmom <b>LIEKY</b>. <b>Klik</b> na gombík = „Vzal som si“ – zapíše sa čas. Nepotvrdené sa zopakuje ako ostatné pripomienky
        (záložka Oznam), a ak ani potom nik nepotvrdí, v zázname je ✖. Lieky sa ukazujú aj medzi pripomienkami so značkou 💊.</div>
    </div>
  </div>
  <div class="card">
    <label class="sw"><input type="checkbox" id="seTalk"> <b>🗣️ Hovoriace hodiny</b></label>
    <div id="seTalkD" class="hide">
      <div class="row" style="margin-top:8px">
        <label><input type="checkbox" id="seTalkW"> povedať aj dátum, počasie a meniny</label>
      </div>
      <div class="row" style="margin-top:8px">
        <label><input type="checkbox" id="seHourly"> každú celú hodinu povedať čas</label>
        <span class="dim">od</span><select id="seHFrom"></select><span class="dim">do</span><select id="seHTo"></select>
      </div>
      <div class="row" style="margin-top:8px"><button class="sm" id="seSay">▶ Vyskúšať</button></div>
      <div class="dim" style="margin-top:8px;font-size:13px" data-h="seTalkH"><b>Dvojklik</b> na gombík (na obrazovke Práve hrá, aj na zhasnutom
        alebo nočnom displeji) nahlas povie čas, napr. „Je 10 hodín 25 minút. Dnes je sobota 5. decembra. Vonku 3 stupne, zamračené.“
        Aj v menu (podržať gombík) → <i>Povedz čas</i>. Počasie je potom na displeji len po nečinnosti. Každú hodinu hovorí len mimo nočného režimu.</div>
    </div>
  </div>
  <div class="card">
    <label class="sw"><input type="checkbox" id="seBig"> <b>🔠 Veľké písmo a kontrast</b></label>
    <div class="dim" style="margin-top:6px;font-size:13px" data-h="seBigH">Obrazovka Práve hrá: veľké hodiny, dátum a teplota, názov stanice veľkým žltým
      písmom, stav a hrubý pruh hlasitosti. Bez názvu skladby a drobností.</div>
  </div>
  <div class="card">
    <label class="sw"><input type="checkbox" id="seSimple"> <b>🎛️ Jednoduchý režim</b></label>
    <div id="seSimpleD" class="hide">
      <div class="row" style="margin-top:8px"><span class="dim">len prvých</span><select id="seSimpleN"></select><span class="dim">staníc zo zoznamu</span></div>
    </div>
    <div class="dim" style="margin-top:6px;font-size:13px" data-h="seSimpleH"><b>Klik</b> = ďalšia stanica (dokola len prvých N z Moje stanice – poradie
      zmeníš v Upraviť poradie), <b>otáčanie</b> = hlasitosť. Menu (podržať) je kratšie: povedz čas, stop, vypnúť, uspať o 30 / 60 min.</div>
  </div>
  <div class="card">
    <label class="sw"><input type="checkbox" id="seMinOn"> <b>🔉 Minimálna hlasitosť</b></label>
    <div id="seMinOnD" class="hide">
      <div class="row" style="margin-top:8px"><span class="dim">gombíkom nie tichšie ako</span><select id="seMinVol"></select></div>
      <div class="row" style="margin-top:8px"><label><input type="checkbox" id="seKnobOff"> ďalším otočením doľava sa dá rádio vypnúť</label></div>
    </div>
    <div class="dim" style="margin-top:6px;font-size:13px" data-h="seMinH">Aby rádio omylom nestíchlo úplne. Keď vypnutie gombíkom zakážeš,
      vypne sa len cez menu (podržať gombík) alebo tu na webe.</div>
  </div>
  <div class="card">
    <label class="sw"><input type="checkbox" id="seCal"> <b>📅 Rodinný kalendár</b></label>
    <div id="seCalD" class="hide">
      <div class="row" style="margin-top:8px">
        <input type="url" id="seCalUrl" placeholder="https://calendar.google.com/calendar/ical/…/basic.ics">
        <button class="pri" id="seCalSave">Uložiť</button>
      </div>
      <div class="row" style="margin-top:8px">
        <label><input type="checkbox" id="seCalEve"> deň vopred o 18:00</label>
        <span class="dim">v deň udalosti</span>
        <select id="seCalBefore"><option value="0">nie</option><option value="15">15 min pred</option><option value="30">30 min pred</option>
          <option value="60">hodinu pred</option><option value="120">2 hodiny pred</option><option value="180">3 hodiny pred</option></select>
      </div>
      <div class="row" style="margin-top:8px"><span class="dim">celodenné (narodeniny) v deň o</span><input type="time" id="seCalDay"></div>
      <div id="seCalSt" style="margin-top:8px;font-size:14px"></div>
      <ul id="seCalList" style="margin-top:4px"></ul>
      <div class="row" style="margin-top:6px"><button class="sm" id="seCalRef">🔄 Načítať teraz</button></div>
      <div class="dim" style="margin-top:8px;font-size:13px" data-h="seCalH">Rodina zapisuje lekára, narodeniny a návštevy do spoločného kalendára
        a rádio ich pripomenie (gong + hlas + displej, klik = zavrieť). <b>Google Kalendár:</b> na počítači otvor calendar.google.com →
        pri kalendári ⋮ → <i>Nastavenia a zdieľanie</i> → dole <i>Tajná adresa vo formáte iCal</i> → skopíruj ju sem.
        Funguje aj iný kalendár s adresou .ics (iCloud, Outlook). Adresu nikomu nedávaj – kto ju má, vidí kalendár.
        Rádio kalendár načíta každých 30 minút. V nočnom režime len svieti na displeji.</div>
    </div>
  </div>
  <div class="card">
    <label class="sw"><input type="checkbox" id="seNl"> <b>🌙 Nočné svetlo</b></label>
    <div id="seNlD" class="hide">
      <div class="row" style="margin-top:8px">
        <span class="dim">farba</span><select id="seNlColor"><option value="0">jantárová</option><option value="1">červená</option><option value="2">teplá biela</option></select>
        <span class="dim">jas</span><select id="seNlBri"><option value="3">3 %</option><option value="5">5 %</option><option value="8">8 %</option>
          <option value="12">12 %</option><option value="20">20 %</option><option value="30">30 %</option><option value="50">50 %</option></select>
        <button class="sm" id="seNlTry">👁 Ukázať 20 s</button>
      </div>
    </div>
    <div class="dim" style="margin-top:6px;font-size:13px" data-h="seNlH">V nočnom režime (Moje stanice → Displej) svieti celý displej slabým
      teplým svetlom s veľkými hodinami – v tme ukáže cestu, ale neoslní. Dotyk gombíka rozsvieti displej naplno.</div>
  </div>
</section>

<section id="pSt" class="hide">
  <div class="card">
    <b>📊 Štatistiky počúvania</b>
    <div class="big3">
      <div><b id="stTot">–</b><span>spolu</span></div>
      <div><b id="stToday">–</b><span>dnes</span></div>
      <div><b id="stWeek">–</b><span>posledných 7 dní</span></div>
      <div><b id="stAvg">–</b><span>priemer na deň</span></div>
    </div>
    <div id="stSince" class="dim" style="margin-top:8px;font-size:13px"></div>
  </div>
  <div class="card">
    <b>🏆 Najpočúvanejšie stanice</b>
    <ul id="stList" style="margin-top:6px"></ul>
  </div>
  <div class="card">
    <b>📅 Posledných 30 dní</b>
    <div class="chart" id="stDays"></div>
    <div class="axis" id="stDaysAx"></div>
  </div>
  <div class="card">
    <b>🕒 Kedy počúvaš</b>
    <div class="dim" style="margin-top:6px;font-size:13px">podľa hodiny dňa</div>
    <div class="chart" id="stHours" style="height:80px"></div>
    <div class="axis" id="stHoursAx"></div>
    <div class="dim" style="margin-top:12px;font-size:13px">podľa dňa v týždni</div>
    <div class="chart" id="stWd" style="height:80px"></div>
    <div class="axis" id="stWdAx"></div>
  </div>
  <div class="card">
    <div class="dim" style="font-size:13px" data-h="stHelp">Počíta sa len čas, keď stanica naozaj hrá (nie keď je rádio
      vypnuté, zastavené, uspané alebo sa stanica nevie pripojiť). Rádio si údaje ukladá každých 10 minút
      a pri zastavení – po výpadku prúdu môže chýbať najviac posledných 10 minút. Štatistiky sú aj v zálohe nastavení.</div>
    <div class="row" style="margin-top:10px"><button class="sm" id="stReset">🗑 Vynulovať štatistiky</button></div>
  </div>
</section>

<section id="pS" class="hide">
  <div class="card">
    <b>🌐 Jazyk a kalendár</b>
    <div class="row" style="margin-top:8px">
      <span class="dim">Jazyk rozhrania:</span>
      <select id="lang2"><option value="sk">🇸🇰 slovenčina</option><option value="cs">🇨🇿 čeština</option><option value="en">🇬🇧 English</option></select>
    </div>
    <div class="row" style="margin-top:8px">
      <span class="dim">Kalendár menín a sviatkov:</span>
      <select id="cal"><option value="SK">🇸🇰 slovenský</option><option value="CZ">🇨🇿 český</option></select>
    </div>
    <div class="dim" style="margin-top:8px;font-size:13px">Jazyk platí pre túto stránku, displej aj hlasovú hlášku ISS. Kalendár určuje mená a sviatky (voľné dni) – dá sa nastaviť nezávisle od jazyka.</div>
  </div>
  <div class="card">
    <b>💾 Záloha nastavení</b>
    <div class="dim" style="margin-top:6px;font-size:13px" data-h="bHelp">Jeden súbor so stanicami a všetkými nastaveniami
      (jazyk, počasie, lietadlá, displej, plány, oznamy, ISS…). WiFi a heslá v ňom nie sú.
      Hodí sa pred väčšou zmenou, pri výmene dosky alebo na prenos do druhého rádia.</div>
    <div class="row" style="margin-top:10px">
      <button class="sm pri" id="bDown">⬇ Stiahnuť zálohu</button>
    </div>
    <div class="row" style="margin-top:10px">
      <input type="file" id="bFile" accept=".json,application/json" style="flex:1;min-width:200px">
      <button class="sm" id="bGo" disabled>⬆ Obnoviť zo zálohy</button>
    </div>
    <div id="bTxt" class="dim" style="margin-top:6px;font-size:14px"></div>
  </div>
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
    <div id="oChk" style="margin-top:8px;font-size:14px" class="dim"><span data-h="oChk">Vyber súbor <b>firmware.bin</b>.</span></div>
    <div class="bar hide" id="oBar"><i></i></div>
    <div id="oTxt" style="margin-top:6px;font-size:14px"></div>
    <div class="dim" style="margin-top:10px;font-size:13px" data-h="oHelp">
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
    <div class="dim" style="margin-top:6px;font-size:13px" data-h="oVs">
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
  try{S=await api(path,params);render();if(okMsg)toast(okMsg);}catch(e){toast(e.message||T('Chyba'),true);}
}

function render(){
  $('clock').textContent=(S.date?S.date+'  ':'')+(S.time||'');
  $('nd').textContent=(S.nameday?T(S.cal==='CZ'?'Svátek má {0}':'Meniny má {0}',S.nameday):'')+(S.holiday?(S.nameday?' · ':'')+S.holiday:'');
  const cur=S.stations[S.current];
  $('nowSt').textContent=S.trial?S.trial+T(' (skúška z katalógu)'):cur?cur.name:'–';
  $('stateTxt').textContent=S.off?T('⏻ Vypnuté – displej strieda obrazovky'):S.playing?T('▶ Práve hrá'):T('⏸ Zastavené');
  $('btnPow').style.display=S.off?'none':'';
  $('nowTi').innerHTML=S.playing?(S.title?'🎵 '+esc(S.title):'<span class="dim">'+T('názov skladby nie je k dispozícii')+'</span>'):'';
  $('btnStop').textContent=S.playing?'⏹ Stop':T('▶ Hrať');
  $('vol').max=S.volumeMax||21;
  if(document.activeElement!==$('vol'))$('vol').value=S.volume;
  $('volTxt').textContent=S.volume+'/'+(S.volumeMax||21);
  const sl=S.sleepLeft??-1;
  if(S.startVol!=null&&document.activeElement!==$('sVol'))$('sVol').value=String(S.startVol);
  if(document.activeElement!==$('sleep'))$('sleep').value=sl>=0?'-1':'0';
  $('sleepTxt').innerHTML=sl>=0?T('rádio stíchne o <b>{0} min</b>',Math.ceil(sl/60))+(sl<=60?T(' (stišuje sa)'):''):
    (S.asleep?T('rádio spí – displej je zhasnutý'):'');
  if(document.activeElement!==$('rot'))$('rot').value=S.rotation??1;
  renderDisp();
  $('cnt').textContent=T('({0} z {1})',S.stations.length,S.max);
  $('btnEdit').textContent=editMode?T('Hotovo'):T('Upraviť poradie');
  $('mine').innerHTML=S.stations.map((s,i)=>`<li class="${i===S.current?'cur':''}">
    <div class="nm"><b>${i+1}. ${esc(s.name)}</b><small>${esc(s.url)}</small></div>
    ${editMode?`<button class="sm" data-a="up" data-i="${i}" ${i===0?'disabled':''}>▲</button>
      <button class="sm" data-a="down" data-i="${i}" ${i===S.stations.length-1?'disabled':''}>▼</button>
      <button class="sm" data-a="ren" data-i="${i}">✎</button>
      <button class="sm" data-a="del" data-i="${i}" ${S.stations.length<2?'disabled':''}>🗑</button>`
     :`<button class="sm" data-a="play" data-i="${i}">▶</button>`}</li>`).join('');
  if(S.cal){if(document.activeElement!==$('cal'))$('cal').value=S.cal;$('calV').value=S.cal;}
  renderSched();
  renderResults();
  renderWeather();
}

$('mine').onclick=e=>{
  const b=e.target.closest('button');if(!b)return;const i=+b.dataset.i,s=S.stations[i];
  if(b.dataset.a==='play')act('/api/play',{i});
  if(b.dataset.a==='up')act('/api/move',{i,d:-1});
  if(b.dataset.a==='down')act('/api/move',{i,d:1});
  if(b.dataset.a==='del'&&confirm(T('Zmazať stanicu „{0}“?',s.name)))act('/api/remove',{i},T('Stanica zmazaná'));
  if(b.dataset.a==='ren'){const n=prompt(T('Nový názov:'),s.name);if(n&&n.trim())act('/api/rename',{i,name:n.trim()});}
};
$('btnEdit').onclick=()=>{editMode=!editMode;render();};
$('btnStop').onclick=()=>S.playing?act('/api/stop',{}):act('/api/play',{i:S.current});
$('sVol').onchange=e=>act('/api/startvol',{v:e.target.value},T('Uložené'));
$('btnPow').onclick=()=>act('/api/power',{on:0},T('Rádio vypnuté'));
$('vol').onchange=e=>act('/api/volume',{v:e.target.value});
$('vol').oninput=e=>$('volTxt').textContent=e.target.value+'/'+(S.volumeMax||21);
$('sleep').onchange=e=>{const m=+e.target.value;if(m<0)return;
  act('/api/sleep',{m},m?T('Rádio stíchne o {0} min',m):T('Uspávanie vypnuté'));e.target.blur();};
// ---------- Displej: jas, nočný režim, šetrič (v8) ----------
const hhmm=m=>String(Math.floor(m/60)).padStart(2,'0')+':'+String(m%60).padStart(2,'0');
const toMin=v=>{const[h,m]=(v||'0:0').split(':').map(Number);return h*60+m;};
function renderDisp(){
  const D=S.disp;if(!D)return;
  const keep=id=>document.activeElement===$(id);
  if(!keep('dBri'))$('dBri').value=D.dBri;
  $('dBriTxt').textContent=$('dBri').value+' %';
  if(!keep('nBri'))$('nBri').value=D.nBri;
  $('nBriTxt').textContent=+$('nBri').value?$('nBri').value+' %':T('zhasnutý');
  $('nOn').checked=D.nOn;$('nClk').checked=D.nClk;$('svSnow').checked=D.svSnow;
  if(!keep('nFrom'))$('nFrom').value=hhmm(D.nFrom);
  if(!keep('nTo'))$('nTo').value=hhmm(D.nTo);
  if(!keep('sv'))$('sv').value=String(D.sv);
  if(!keep('svMin')){if(![...$('svMin').options].some(o=>+o.value===D.svMin))$('svMin').add(new Option(D.svMin+' min',D.svMin));
    $('svMin').value=String(D.svMin);}
  const st=$('nState');st.textContent=!D.nOn?T('vypnutý'):D.night?T('teraz je noc'):T('teraz je deň');
  st.className='tag'+(D.nOn&&D.night?' w':'');
  ['nFrom','nTo','nBri','nClk'].forEach(id=>$(id).disabled=!D.nOn);
}
const dispSet=(p,msg)=>act('/api/display',p,msg||T('Uložené'));
$('dBri').oninput=e=>$('dBriTxt').textContent=e.target.value+' %';
$('dBri').onchange=e=>dispSet({dBri:e.target.value},T('Jas uložený'));
$('nBri').oninput=e=>$('nBriTxt').textContent=+e.target.value?e.target.value+' %':T('zhasnutý');
$('nBri').onchange=e=>dispSet({nBri:e.target.value},T('Uložené – na 4 s vidíš nočný jas'));
$('nOn').onchange=e=>dispSet({nOn:e.target.checked?1:0},e.target.checked?T('Nočný režim zapnutý'):T('Nočný režim vypnutý'));
$('nClk').onchange=e=>dispSet({nClk:e.target.checked?1:0});
$('nFrom').onchange=e=>{if(e.target.value)dispSet({nFrom:toMin(e.target.value)});};
$('nTo').onchange=e=>{if(e.target.value)dispSet({nTo:toMin(e.target.value)});};
$('nTest').onclick=()=>act('/api/display/show',{w:9},T('Nočné hodiny na 20 s'));
$('sv').onchange=e=>dispSet({sv:e.target.value});
$('svMin').onchange=e=>dispSet({svMin:e.target.value});
$('svSnow').onchange=e=>dispSet({svSnow:e.target.checked?1:0});
document.querySelectorAll('[data-sv]').forEach(b=>b.onclick=()=>act('/api/display/show',{w:b.dataset.sv},T('Šetrič na displeji – dotyk enkodéra ho zruší')));
$('rot').onchange=e=>act('/api/rotation',{r:e.target.value},T('Displej otočený'));
$('rotR').onclick=()=>act('/api/rotation',{r:((S.rotation??1)+1)%4},T('Displej otočený'));
$('rotL').onclick=()=>act('/api/rotation',{r:((S.rotation??1)+3)%4},T('Displej otočený'));
$('btnReset').onclick=()=>{if(confirm(T('Nahradiť celý zoznam predvolenými stanicami?')))act('/api/reset',{},T('Obnovené'));};
$('mAdd').onclick=()=>{const name=$('mName').value.trim(),url=$('mUrl').value.trim();
  if(!/^https?:\/\//.test(url))return toast(T('Adresa musí začínať http:// alebo https://'),true);
  act('/api/add',{name:name||url,url},T('Pridané')).then(()=>{$('mName').value='';$('mUrl').value='';});};

// ---------- Plánované prepnutie (v11.5) ----------
const DAYS=()=>LANG==='en'?['Mon','Tue','Wed','Thu','Fri','Sat','Sun']:LANG==='cs'?['Po','Út','St','Čt','Pá','So','Ne']:['Po','Ut','St','Št','Pi','So','Ne'];
const ymd=d=>d.getFullYear()+'-'+String(d.getMonth()+1).padStart(2,'0')+'-'+String(d.getDate()).padStart(2,'0');
let schStKey='',schLang='';
function daysTxt(m){if(m===127)return T('každý deň');if(m===31)return T('Po–Pi');if(m===96)return T('So, Ne');
  const n=DAYS();return n.filter((x,i)=>m&(1<<i)).join(', ');}
function whenTxt(it){
  const t=hhmm(it.min);
  if(!it.once)return daysTxt(it.days)+' '+t;
  const d=new Date(it.date+'T00:00'),now=new Date(),tm=new Date();tm.setDate(now.getDate()+1);
  const ds=it.date===ymd(now)?T('dnes'):it.date===ymd(tm)?T('zajtra'):d.getDate()+'. '+(d.getMonth()+1)+'. '+d.getFullYear();
  return ds+' '+t;}
function renderSched(){
  const L=S.sched||[];
  $('schCnt').textContent=L.length?'('+L.length+')':'';
  $('schList').innerHTML=L.length?L.map(it=>`<li><div class="nm"><b>${esc(whenTxt(it))} → ${esc(it.name)}</b>
    <small>${it.once?T('jednorazovo'):T('opakovane')}${it.on?' · '+T('aj zapne'):''}${!it.once&&it.next?' · '+T('najbližšie {0}',(+it.next.slice(8,10))+'. '+(+it.next.slice(5,7))+'. '+it.next.slice(11,16)):''}</small></div>
    <button class="sm" data-id="${it.id}">🗑</button></li>`).join(''):'<li class="dim">'+T('Zatiaľ žiadny plán.')+'</li>';
  const key=S.stations.map(s=>s.name).join('|');
  if(key!==schStKey){const v=$('schSt').value;schStKey=key;
    $('schSt').innerHTML=S.stations.map((s,i)=>`<option value="${i}">${i+1}. ${esc(s.name)}</option>`).join('');
    if(v!==''&&+v<S.stations.length)$('schSt').value=v;}
  if(schLang!==LANG){schLang=LANG;const old=schMask();
    $('schDays').innerHTML=DAYS().map((n,i)=>`<label><input type="checkbox" data-d="${1<<i}"${old&(1<<i)?' checked':''}> ${n}</label>`).join('');}
  if(!$('schDate').value)$('schDate').value=ymd(new Date());
  if(!$('schTime').value){const d=new Date(Date.now()+3600e3);$('schTime').value=String(d.getHours()).padStart(2,'0')+':00';}
}
function schMask(){let m=0;document.querySelectorAll('#schDays input').forEach(c=>{if(c.checked)m|=+c.dataset.d;});return m;}
$('schOnce').onchange=e=>{const o=e.target.value==='1';$('schDate').classList.toggle('hide',!o);$('schDays').classList.toggle('hide',o);};
$('schList').onclick=e=>{const b=e.target.closest('button');if(b)act('/api/sched/del',{id:b.dataset.id},T('Plán zmazaný'));};
$('schAdd').onclick=()=>{const once=$('schOnce').value;
  if(once==='0'&&!schMask())return toast(T('Vyber aspoň jeden deň.'),true);
  act('/api/sched/add',{i:$('schSt').value,once,date:$('schDate').value,time:$('schTime').value,days:schMask(),on:$('schOn').checked?1:0},T('Plán pridaný'));};

let curTab='tMine';
function tab(t){curTab=t;lcdRun(t==='tD');[['tN','pN'],['tMine','pMine'],['tCat','pCat'],['tW','pW'],['tA','pA'],['tV','pV'],['tSt','pSt'],['tSe','pSe'],['tD','pD'],['tS','pS'],['tH','pH']].forEach(([b,p])=>{
  $(b).className=b===t?'on':'';$(p).className=b===t?'':'hide';});}
$('tMine').onclick=()=>tab('tMine');
$('tCat').onclick=()=>{tab('tCat');if(!lastQuery)search(true);ceLoad();};
$('tW').onclick=()=>tab('tW');
$('tA').onclick=()=>{tab('tA');airRefresh();};
$('tV').onclick=()=>{tab('tV');skyRefresh();};
$('tS').onclick=()=>{tab('tS');otaRefresh();};
$('tH').onclick=()=>tab('tH');
$('tSt').onclick=()=>{tab('tSt');statRefresh();};
$('tD').onclick=()=>tab('tD');
$('tSe').onclick=()=>{tab('tSe');seRefresh();remRefresh();};
$('tN').onclick=()=>{tab('tN');annRefresh();remRefresh();};

// ---------- Oznam z webu (v11.7) ----------
let N=null,nEditing=false,nPoll=0;
function renderAnn(){
  if(!N)return;
  $('nQuick').innerHTML=N.quick.map((q,i)=>`<button data-i="${i}">${esc(q)}</button>`).join('')||'<span class="dim">–</span>';
  if(document.activeElement!==$('nVol')){const e=$('nVol'),v=String(N.vol);
    if(![...e.options].some(o=>o.value===v)){const o=document.createElement('option');o.value=v;o.textContent=v;e.add(o);}e.value=v;}
  $('nGong').checked=N.gong;$('nVoice').checked=N.voice;
  $('nGong').disabled=!N.gongOk;
  $('nRep').disabled=!N.last;
  $('nLast').innerHTML=N.last?T('Posledný oznam {0}: „{1}“',N.lastAt?hm(N.lastAt):'',esc(N.last)):'';
  let st='';
  if(nPoll>0){
    if(N.speaking)st='🔊 '+T('Rádio hovorí…');
    else if(N.speech===1)st='<span style="color:var(--ok)">✔ '+T('Oznam zaznel a je na displeji.')+'</span>';
    else if(N.speech===0)st='<span class="warn">⚠️ '+T('Hlas nie je dostupný (internet?) – zaznel gong a text je na displeji.')+'</span>';
    else st='📢 '+T('Odoslané…');
  }
  $('nSt').innerHTML=st;
}
async function annRefresh(){try{N=await api('/api/ann',null,'GET');renderAnn();}catch(e){}}
function annWatch(){nPoll=8;clearInterval(annWatch.t);annWatch.t=setInterval(async()=>{
  await annRefresh();if(--nPoll<=0||(N&&!N.speaking&&N.speech>=0&&nPoll<6)){clearInterval(annWatch.t);}},1500);}
async function annSend(text){
  text=(text||'').trim();if(!text)return toast(T('Napíš text oznamu.'),true);
  try{N=await api('/api/ann',{text});nPoll=8;renderAnn();toast(T('Oznam odoslaný'));annWatch();}catch(e){toast(e.message||T('Chyba'),true);}
}
$('nGo').onclick=()=>annSend($('nText').value);
$('nText').oninput=()=>{$('nCnt').textContent=$('nText').value.length+'/150';};
$('nText').onkeydown=e=>{if(e.key==='Enter'&&!e.shiftKey){e.preventDefault();$('nGo').click();}};
$('nRep').onclick=async()=>{try{N=await api('/api/ann/repeat',{});nPoll=8;renderAnn();toast(T('Opakujem oznam'));annWatch();}catch(e){toast(e.message||T('Chyba'),true);}};
$('nQuick').onclick=e=>{const b=e.target.closest('button');if(b&&N)annSend(N.quick[+b.dataset.i]);};
async function annSet(p,msg){try{N=await api('/api/ann/set',p);renderAnn();if(msg)toast(msg);}catch(e){toast(e.message||T('Chyba'),true);}}
$('nVol').onchange=e=>annSet({vol:e.target.value},T('Uložené'));
$('nGong').onchange=e=>annSet({gong:e.target.checked?1:0},T('Uložené'));
$('nVoice').onchange=e=>annSet({voice:e.target.checked?1:0},T('Uložené'));
function annEdit(on){nEditing=on;$('nEdit').classList.toggle('hide',!on);$('nQEdit').parentNode.classList.toggle('hide',on);
  if(on&&N)$('nQText').value=N.quick.join('\n');}
$('nQEdit').onclick=()=>annEdit(true);
$('nQCancel').onclick=()=>annEdit(false);
$('nQSave').onclick=async()=>{await annSet({quick:$('nQText').value},T('Hlášky uložené'));annEdit(false);};
$('nQDef').onclick=async()=>{await annSet({reset:1},T('Predvolené hlášky'));annEdit(false);};

// ---------- Lietadlá (adsb.lol cez rádio) ----------
let A=null,aSel=null;
function altColor(p){if(p.alt==='zem')return '#888';if(p.alt==null)return '#fff';
  return p.alt<1500?'#ffe13c':p.alt<5000?'#5aeb64':p.alt<9000?'#46cdff':'#c896ff';}
function drawRadar(){
  const c=$('aRadar'),g=c.getContext('2d'),R=104,cx=110,cy=110;
  g.clearRect(0,0,220,220);g.strokeStyle='#0a5a1e';g.lineWidth=1;
  [R,R/2].forEach(r=>{g.beginPath();g.arc(cx,cy,r,0,7);g.stroke();});
  g.beginPath();g.moveTo(cx-R,cy);g.lineTo(cx+R,cy);g.moveTo(cx,cy-R);g.lineTo(cx,cy+R);g.stroke();
  g.fillStyle='#0a3';g.font='11px sans-serif';g.fillText(LANG==='en'?'N':'S',cx-3,cy-R+13);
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
  $('aIdle').textContent=A.idle?T('teraz {0}',(A.idle>=60?A.idle/60+' min':A.idle+' s')):T('teraz vypnuté');
  if(document.activeElement!==$('aRad'))$('aRad').value=String(A.radius);
  if(!$('aRad').value){const o=document.createElement('option');o.textContent=A.radius;$('aRad').appendChild(o);$('aRad').value=String(A.radius);}
  $('aGnd').checked=!A.hideGround;
  $('aMap').href=`https://globe.adsb.lol/?lat=${A.lat}&lon=${A.lon}&zoom=9`;
  $('aInfo').textContent=A.valid?T('({0} do {1} km · pred {2} s)',A.total,A.radius,A.age):'';
  const rows=A.planes.map(p=>`<tr data-h="${esc(p.hex)}" class="${p.hex===aSel?'sel':''}">
    <td><a href="https://globe.adsb.lol/?icao=${esc(p.hex)}" target="_blank" rel="noopener" style="color:${altColor(p)}">${esc(p.call)}</a></td>
    <td class="dim">${esc(p.type)}</td>
    <td class="r">${p.alt==='zem'?T('na zemi'):p.alt==null?'?':p.alt.toLocaleString(LANG)+' m'} ${p.vr>300?'↗':p.vr<-300?'↘':''}</td>
    <td class="r">${p.spd}</td><td class="r">${p.dist} ${esc(p.dir)}</td></tr>`).join('');
  $('aTab').innerHTML=rows||`<tr><td colspan="5" class="dim">${A.valid?T('Žiadne lietadlá v okruhu.'):A.error?T('Server s lietadlami je nedostupný, skúšam znova…'):T('Načítavam…')}</td></tr>`;
  drawRadar();
}
$('aTab').onmouseover=e=>{const tr=e.target.closest('tr');if(tr&&tr.dataset.h&&aSel!==tr.dataset.h){aSel=tr.dataset.h;renderAir();}};
async function airRefresh(){try{A=await api('/api/air',null,'GET');renderAir();}catch(e){}}
async function airSet(params,msg){try{A=await api('/api/air/settings',params);renderAir();toast(msg);}catch(e){toast(e.message||T('Chyba'),true);}}
$('aRad').onchange=e=>airSet({radius:e.target.value},T('Okruh {0} km',e.target.value));
$('aGnd').onchange=e=>airSet({ground:e.target.checked?1:0},T('Uložené'));
$('aShow').onclick=async()=>{try{A=await api('/api/air/show',{});renderAir();toast(T('Lietadlá sú na displeji'));}catch(e){toast(e.message||T('Chyba'),true);}};

// ---------- Počasie (Open-Meteo) ----------
function wIcon(c,day=true){
  if(c===0||c===1)return day?(c?'🌤️':'☀️'):'🌙';
  if(c===2)return day?'⛅':'☁️'; if(c===3)return '☁️'; if(c===45||c===48)return '🌫️';
  if(c>=95)return '⛈️'; if((c>=71&&c<=77)||c===85||c===86)return '🌨️';
  if(c>=80||c<=57)return '🌦️'; return '🌧️';
}
const r0=v=>Math.round(v);
const DNS={sk:['Nedeľa','Pondelok','Utorok','Streda','Štvrtok','Piatok','Sobota'],cs:['Neděle','Pondělí','Úterý','Středa','Čtvrtek','Pátek','Sobota'],
  en:['Sunday','Monday','Tuesday','Wednesday','Thursday','Friday','Saturday']};
function renderWeather(){
  const w=S.weather;if(!w)return;
  $('wPlace').textContent=`– ${w.place} (${(+w.lat).toFixed(2)}, ${(+w.lon).toFixed(2)})`;
  if(document.activeElement!==$('wIdle'))$('wIdle').value=String(w.idle);
  if(!w.valid){$('wNow').innerHTML='<span class="dim">'+T('Načítavam počasie…')+'</span>';return;}
  const days=(w.days||[]).slice(0,4).map((d,i)=>{const dt=new Date(d.date+'T12:00');
    const nm=i===0?T('Dnes'):i===1?T('Zajtra'):DNS[LANG][dt.getDay()];
    return `<div><div class="dim">${nm}</div><div class="ic" title="${esc(d.desc)}">${wIcon(d.code)}</div>
      <b>${r0(d.max)}°</b> <span class="cold">${r0(d.min)}°</span></div>`;}).join('');
  $('wNow').innerHTML=`<div class="wnow"><div class="ic">${wIcon(w.code,w.day)}</div>
    <div><div class="t">${r0(w.temp)} °C</div><div>${esc(w.desc)} · ${esc(w.place)}</div>
    <div class="dim" style="font-size:13px">${T('pocitovo {0}° · vietor {1} km/h · vlhkosť {2} % · aktualizované pred {3} min',r0(w.feels),r0(w.wind),w.hum,w.age)}</div></div></div><div class="wdays">${days}</div>`;
}
let wResults=[];
async function geoSearch(){
  const q={name:$('wQ').value.trim(),count:8,language:LANG,format:'json'};
  if(!q.name)return;
  $('wRes').innerHTML='<li class="dim">'+T('Hľadám…')+'</li>';
  let r=null;
  try{const x=await fetch('https://geocoding-api.open-meteo.com/v1/search?'+new URLSearchParams(q));if(x.ok)r=await x.json();}catch(e){}
  if(!r){try{r=await api('/api/geocode',q,'GET');}catch(e){}}
  if(!r){$('wRes').innerHTML='<li class="dim">'+T('Hľadanie sa nepodarilo.')+'</li>';return;}
  wResults=r.results||[];
  $('wRes').innerHTML=wResults.length?wResults.map((p,i)=>`<li><div class="nm"><b>${esc(p.name)}</b>
    <small>${esc([p.admin1,p.country].filter(Boolean).join(', '))} · ${p.latitude.toFixed(2)}, ${p.longitude.toFixed(2)}</small></div>
    <button class="sm pri" data-i="${i}">${T('Vybrať')}</button></li>`).join(''):'<li class="dim">'+T('Nič sa nenašlo.')+'</li>';
}
$('wGo').onclick=geoSearch;
$('wQ').onkeydown=e=>{if(e.key==='Enter')geoSearch();};
$('wRes').onclick=e=>{const b=e.target.closest('button');if(!b)return;const p=wResults[+b.dataset.i];
  act('/api/weather/location',{lat:p.latitude,lon:p.longitude,name:p.name},T('Miesto nastavené: ')+p.name)
    .then(()=>{$('wRes').innerHTML='';$('wQ').value='';});};
$('wSet').onclick=()=>{const lat=parseFloat($('wLat').value.replace(',','.')),lon=parseFloat($('wLon').value.replace(',','.'));
  if(isNaN(lat)||isNaN(lon))return toast(T('Zadaj šírku aj dĺžku'),true);
  act('/api/weather/location',{lat,lon,name:$('wName').value.trim()},T('Miesto nastavené'));};
$('wIdle').onchange=e=>act('/api/weather/idle',{s:e.target.value},T('Uložené'));
$('wShow').onclick=()=>act('/api/weather/show',{},T('Počasie je na displeji'));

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
  if(fresh)$('res').innerHTML='<li class="dim">'+T('Hľadám…')+'</li>';
  try{
    const r=await rbFetch(q);
    const seen=new Set(results.map(x=>x.url));
    for(const s of r){const url=s.url_resolved||s.url;if(!url||seen.has(url))continue;seen.add(url);
      results.push({name:(s.name||'').trim(),url,codec:s.codec,br:s.bitrate,hls:s.hls,tags:s.tags,
        country:s.countrycode,favicon:s.favicon,home:s.homepage});}
    offset+=PAGE;
    $('cMore').className=r.length===PAGE?'sm':'sm hide';
    renderResults();
  }catch(e){$('res').innerHTML='<li class="dim">'+T('Katalóg sa nepodarilo načítať. Skús to o chvíľu znova.')+'</li>';}
}

function renderResults(){
  if(!lastQuery)return;
  if(!results.length){$('res').innerHTML='<li class="dim">'+T('Nič sa nenašlo.')+'</li>';return;}
  const mine=new Set(S.stations.map(s=>s.url));
  $('res').innerHTML=results.map((s,i)=>{
    const codec=(s.codec||'?').toUpperCase(),ok=/MP3|AAC/.test(codec)&&!s.hls;
    const tags=(s.tags||'').split(',').filter(Boolean).slice(0,3).map(t=>`<span class="tag">${esc(t)}</span>`).join('');
    const have=mine.has(s.url);
    return `<li><div class="nm"><b>${esc(s.name)}</b><small>
      <span class="tag ${ok?'':'w'}">${esc(codec)}${s.br?' '+s.br+'k':''}${s.hls?' HLS':''}</span>${s.country?`<span class="tag">${esc(s.country)}</span>`:''}${tags}</small></div>
      <button class="sm" data-a="pre" data-i="${i}">${previewUrl===s.url?'⏸':'▶'}</button>
      <button class="sm ${have?'':'pri'}" data-a="add" data-i="${i}" ${have?'disabled':''}>${have?T('✓ V rádiu'):T('+ Pridať')}</button></li>`;
  }).join('');
}

$('res').onclick=e=>{
  const b=e.target.closest('button');if(!b)return;const s=results[+b.dataset.i];
  if(b.dataset.a==='add')act('/api/add',{name:s.name,url:s.url},T('Pridané')+': '+s.name);
  if(b.dataset.a==='pre'){const a=$('preview');
    if(previewUrl===s.url){a.pause();previewUrl=null;}
    else{a.src=s.url;a.play().catch(()=>toast(T('Túto stanicu prehliadač neprehrá'),true));previewUrl=s.url;}
    renderResults();}
};
$('cGo').onclick=()=>search(true);
$('cMore').onclick=()=>search(false);
['cName','cTag'].forEach(id=>$(id).onkeydown=e=>{if(e.key==='Enter')search(true);});
$('cCountry').onchange=()=>search(true);

// ---------- Vesmír a meniny ----------
let V=null;
const SDNS={sk:['Ne','Po','Ut','St','Št','Pi','So'],cs:['Ne','Po','Út','St','Čt','Pá','So'],en:['Sun','Mon','Tue','Wed','Thu','Fri','Sat']};
const SDN=i=>SDNS[LANG][i];
const hm=s=>s?s.slice(11,16).replace(/^0/,''):'–';
const dmy=s=>{const d=new Date(s.length>10?s:s+'T12:00');return d.getDate()+'. '+(d.getMonth()+1)+'.';};
function when(s){const d=new Date(s),t=new Date();const a=new Date(t.getFullYear(),t.getMonth(),t.getDate());
  const k=Math.round((new Date(d.getFullYear(),d.getMonth(),d.getDate())-a)/864e5);
  return (k===0?T('dnes'):k===1?T('zajtra'):SDN(d.getDay())+' '+dmy(s))+' '+hm(s);}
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
    $('vToday').innerHTML=`${T('Dnes')}: <b style="color:var(--acc);font-size:18px">${esc(t.names||t.holiday||'–')}</b>`+
      (t.holiday&&t.names?`<br><span class="${t.off?'':'dim'}" style="${t.off?'color:#f66':''}">${esc(t.holiday)}${t.off?T(' – voľno'):T(' (pracovný deň)')}</span>`:'');
    $('vDays').innerHTML=V.days.slice(1).map(d=>`<tr><td class="${d.wd===0||d.wd===6?'we':'dim'}">${SDN(d.wd)} ${dmy(d.date)}</td>
      <td>${esc(d.names)}${d.holiday?` <span class="${d.off?'off':'dim'}">${d.names?'· ':''}${esc(d.holiday)}</span>`:''}</td></tr>`).join('');
  }
  $('vOff').textContent=V.nextOff?(V.nextOff.in===0?T('Dnes je voľno: ')+V.nextOff.name:
    T('Najbližšie voľno: {0} ({1}) o {2} {3}',V.nextOff.name,dmy(V.nextOff.date),V.nextOff.in,plural(V.nextOff.in,T('deň'),T('dni'),T('dní')))):'';
  if(V.moon){drawMoon(V.moon.elong);$('vPhase').textContent=V.moon.phase;
    $('vIllum').textContent=T('osvetlený na {0} %, vek {1} dňa',V.moon.illum,String(V.moon.age).replace('.',LANG==='en'?'.':','));
    const ph=[[T('Nov'),V.moon.new],[T('Prvá štvrť'),V.moon.first],[T('Spln'),V.moon.full],[T('Posledná štvrť'),V.moon.last]]
      .filter(p=>p[1]).sort((a,b)=>a[1]<b[1]?-1:1);
    $('vPhases').innerHTML=ph.map(p=>`${p[0]}: <b>${dmy(p[1])}</b> <span class="dim">${hm(p[1])}</span>`).join('<br>');}
  if(V.sun){const s=V.sun;
    $('vSun').textContent=s.polar?(s.polar>0?T('polárny deň'):T('polárna noc')):`↑ ${hm(s.rise)}  ↓ ${hm(s.set)}`;
    $('vSun2').textContent=T('deň {0} h {1} min · súmrak {2} – {3} · teraz {4}°',Math.floor(s.len/3600),Math.round(s.len%3600/60),hm(s.dawn),hm(s.dusk),String(s.el).replace('.',LANG==='en'?'.':','));}
  renderAlert();
  const I=V.iss||{};
  $('vIssInfo').textContent=I.tle?T('(dráha z {0})',dmy(I.epoch)+' '+hm(I.epoch)):I.error?T('(dráhu sa nepodarilo stiahnuť)'):T('(sťahujem dráhu…)');
  $('vIssNow').innerHTML=I.lat!=null?T('Teraz je ISS nad <b>{0}°, {1}°</b>, {2} km vysoko',I.lat,I.lon,I.alt)+
    (I.el>0?' – <b style="color:var(--ok)">'+T('nad tvojím obzorom ({0}° {1}°)',I.el,I.az)+'</b>':'')+
    ` · <a href="https://www.google.com/maps/@${I.lat},${I.lon},5z" target="_blank" rel="noopener" style="color:var(--acc)">${T('mapa ↗')}</a>`:'';
  const P=I.passes||[];
  $('vIss').innerHTML=P.map(p=>`<tr><td>${when(p.aos)}</td><td>${p.el}°</td><td>${esc(p.from)} → ${esc(p.to)}</td>
    <td>${Math.round((new Date(p.los)-new Date(p.aos))/60000)} min</td>
    <td>${p.vis?'<b style="color:var(--ok)">'+T('viditeľný')+'</b>':'<span class="dim">'+T('nie je vidieť')+'</span>'}</td></tr>`).join('')||
    `<tr><td colspan="5" class="dim">${I.tle?T('Žiadny prelet nad 10° v najbližších 48 h.'):T('Čakám na dráhu ISS…')}</td></tr>`;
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
  $('aSample').textContent=A.sample||T('(zatiaľ nepoznám žiadny prelet)');
  $('aVN').disabled=$('aVol').disabled=!A.voice;
}
async function skyRefresh(){try{V=await api('/api/sky',null,'GET');renderSky();}catch(e){}}
async function skyAct(path,params,msg){try{V=await api(path,params);renderSky();if(msg)toast(msg);}catch(e){toast(e.message||T('Chyba'),true);}}
document.querySelectorAll('#pV .chk input').forEach(b=>b.onchange=()=>{let m=0;
  document.querySelectorAll('#pV .chk input').forEach(x=>{if(x.checked)m|=+x.dataset.b;});skyAct('/api/idle',{mask:m},T('Uložené'));});
$('vIdle').onchange=e=>skyAct('/api/idle',{s:e.target.value},T('Uložené'));
$('vShowS').onclick=()=>skyAct('/api/space/show',{},T('Vesmír je na displeji'));
$('vShowC').onclick=()=>skyAct('/api/cal/show',{},T('Meniny sú na displeji'));
const aSet=p=>skyAct('/api/iss/alert',p,T('Uložené'));
$('aOn').onchange=e=>aSet({on:e.target.checked?1:0});
$('aVis').onchange=e=>aSet({vis:e.target.checked?1:0});
$('aVoice').onchange=e=>aSet({voice:e.target.checked?1:0});
$('aVN').onchange=e=>aSet({vNight:e.target.checked?1:0});
$('aLead').onchange=e=>aSet({lead:e.target.value});
$('aMin').onchange=e=>aSet({minEl:e.target.value});
$('aVol').onchange=e=>aSet({vVol:e.target.value});
$('aSave').onclick=()=>aSet({text:$('aText').value.trim()});
$('aText').onkeydown=e=>{if(e.key==='Enter')$('aSave').click();};
$('aTest').onclick=()=>skyAct('/api/iss/alert/test',{},T('Upozornenie je na displeji'));
$('vIssRef').onclick=()=>skyAct('/api/iss/refresh',{},T('Sťahujem dráhu ISS…'));
async function ndFind(){const q=$('vQ').value.trim();if(!q)return;
  try{const r=await api('/api/nameday',{q},'GET');
    $('vRes').innerHTML=r.found?`<b>${r.day}. ${r.month}.</b> <span class="dim">(${esc(r.names)})</span>`:'<span class="dim">'+T('meno nie je v kalendári')+'</span>';}catch(e){}}
$('vGo').onclick=ndFind;$('vQ').onkeydown=e=>{if(e.key==='Enter')ndFind();};

// ---------- Systém: aktualizácia firmvéru ----------
let O=null,F=null,otaBusy=false;
const kb=n=>n>=1048576?(n/1048576).toFixed(2).replace('.',',')+' MB':Math.round(n/1024)+' kB';
async function otaRefresh(){try{O=await api('/api/ota',null,'GET');renderOta();}catch(e){}}
function renderOta(){
  if(!O)return;
  $('oVer').textContent=O.version;
  $('oSize').textContent=T('(program {0} z {1})',kb(O.sketch),kb(O.slot));
  $('oNote').textContent=O.note||'–';
  $('oOther').innerHTML=O.other?T('V druhej pozícii je verzia <b>{0}</b>. Môžeš sa na ňu vrátiť (rádio sa reštartuje).',esc(O.other))
    :T('Druhá pozícia je zatiaľ prázdna – vrátiť sa dá až po prvej aktualizácii cez WiFi.');
  $('oBack').disabled=!O.other||otaBusy;
  $('oHost').textContent=O.host+'.local';$('oPort').textContent=O.otaPort;
  $('oAuth').textContent=O.otaAuth?T(', s heslom (OTA_PASSWORD)'):T(', bez hesla');
  const up=O.uptime,h=Math.floor(up/3600),m=Math.floor(up%3600/60);
  $('oSys').innerHTML=`<span>${T('IP adresa')}</span><span>${esc(O.ip)}</span><span>${T('Beží')}</span><span>${h} h ${m} min</span>`+
    `<span>${T('Voľná RAM / PSRAM')}</span><span>${kb(O.heap)} / ${kb(O.psram)}</span><span>${T('WiFi signál')}</span><span>${O.rssi} dBm</span>`+
    `<span>${T('Pozícia programu')}</span><span>${esc(O.running)}</span>`;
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
  if(b.length<1024||b[0]!==0xE9)err=T('Toto nie je firmvér pre ESP32. Vyber súbor firmware.bin.');
  else if((b[12]|b[13]<<8)!==9)err=T('Tento firmvér je pre iný čip (nie ESP32-S3).');
  else if(!(b[32]===0x32&&b[33]===0x54&&b[34]===0xCD&&b[35]===0xAB))err=T('Toto je bootloader alebo iný súbor, nie program rádia. Vyber firmware.bin.');
  else if(O&&O.slot&&b.length>O.slot)err=T('Súbor ({0}) je väčší ako miesto na program ({1}).',kb(b.length),kb(O.slot));
  else if(!(v=findTag(b)))err=T('Toto nie je firmvér Internetového rádia (chýba v ňom označenie verzie).');
  if(err){$('oChk').innerHTML=`<span style="color:var(--bad)">✖ ${esc(err)}</span>`;return;}
  F=f;$('oGo').disabled=otaBusy;
  $('oChk').innerHTML='<span style="color:var(--ok)">✔</span> '+T('Firmvér rádia, verzia <b>{0}</b>, {1}',esc(v),kb(f.size))+
    (O&&v===O.version?' <span class="dim">'+T('(rovnaká verzia ako v rádiu)')+'</span>':'');
};
// po reštarte čakaj, kým sa rádio ozve
async function otaWaitBack(msg){
  otaBar(100,msg,true);const t0=Date.now();
  await new Promise(r=>setTimeout(r,5000));
  while(Date.now()-t0<90000){
    try{const r=await fetch('/api/ota',{cache:'no-store'});if(r.ok){O=await r.json();renderOta();
      otaBar(100,'<b style="color:var(--ok)">'+T('Hotovo – rádio beží s verziou {0}.',esc(O.version))+'</b>',true);
      toast(T('Rádio beží s verziou ')+O.version);otaLock(false);refresh();return;}}catch(e){}
    await new Promise(r=>setTimeout(r,2000));
  }
  otaBar(-1,'<span style="color:var(--bad)">'+T('Rádio sa zatiaľ neozvalo. Počkaj chvíľu a obnov stránku (alebo pozri displej).')+'</span>');otaLock(false);
}
$('oGo').onclick=()=>{
  if(!F||otaBusy)return;
  const x=new XMLHttpRequest(),fd=new FormData();fd.append('fw',F,'firmware.bin');
  x.open('POST','/api/ota/upload?size='+F.size);
  x.upload.onprogress=e=>{if(e.lengthComputable){const p=Math.round(e.loaded/e.total*100);
    otaBar(p,T('Nahrávam… {0} z {1} ({2} %)',kb(e.loaded),kb(e.total),p));}};
  x.onload=()=>{
    if(x.status===200){F=null;$('oFile').value='';$('oChk').textContent='';
      otaWaitBack(T('Zapísané a skontrolované. Rádio sa reštartuje…'));}
    else{otaBar(-1,`<span style="color:var(--bad)">✖ ${esc(x.responseText||T('Chyba'))}</span>`);toast(x.responseText||T('Chyba'),true);otaLock(false);}
  };
  x.onerror=()=>{otaBar(-1,'<span style="color:var(--bad)">✖ '+T('Spojenie s rádiom sa prerušilo. Rádio beží ďalej so starou verziou – skús to znova.')+'</span>');otaLock(false);};
  otaLock(true);otaBar(0,T('Začínam…'));x.send(fd);
};
$('oBack').onclick=async()=>{
  if(!O||!O.other||!confirm(T('Vrátiť rádio na verziu {0}? Rádio sa reštartuje.',O.other)))return;
  try{otaLock(true);await api('/api/ota/rollback',{});otaWaitBack(T('Prepínam na predchádzajúcu verziu, rádio sa reštartuje…'));}
  catch(e){toast(e.message||T('Chyba'),true);otaLock(false);}
};
$('oRst').onclick=async()=>{
  if(!confirm(T('Reštartovať rádio?')))return;
  try{otaLock(true);await api('/api/restart',{});otaWaitBack(T('Rádio sa reštartuje…'));}catch(e){toast(e.message||T('Chyba'),true);otaLock(false);}
};

// ---------- Jazyk (v11): SK je v HTML, CZ/EN zo slovníka ----------
const D={"Návod":["Návod","Help"],"🔊 Hlasitosť po zapnutí":["🔊 Hlasitost po zapnutí","🔊 Volume at power-on"],"ako naposledy":["jako naposledy","as last time"],"⏻ Vypnúť":["⏻ Vypnout","⏻ Turn off"],"⏻ Vypnuté – displej strieda obrazovky":["⏻ Vypnuto – displej střídá obrazovky","⏻ Off – display rotates screens"],"Rádio vypnuté":["Rádio vypnuto","Radio turned off"],"Chyba":["Chyba","Error"],"▶ Práve hrá":["▶ Právě hraje","▶ Now playing"],"⏸ Zastavené":["⏸ Zastaveno","⏸ Stopped"],"názov skladby nie je k dispozícii":["název skladby není k dispozici","track title not available"],"▶ Hrať":["▶ Hrát","▶ Play"],"rádio stíchne o <b>{0} min</b>":["rádio ztichne za <b>{0} min</b>","radio stops in <b>{0} min</b>"]," (stišuje sa)":[" (ztišuje se)"," (fading out)"],"rádio spí – displej je zhasnutý":["rádio spí – displej je zhasnutý","radio is asleep – display is off"],"({0} z {1})":["({0} z {1})","({0} of {1})"],"Hotovo":["Hotovo","Done"],"Upraviť poradie":["Upravit pořadí","Edit order"],"Zmazať stanicu „{0}“?":["Smazat stanici „{0}“?","Delete station “{0}”?"],"Stanica zmazaná":["Stanice smazána","Station deleted"],"Nový názov:":["Nový název:","New name:"],"Rádio stíchne o {0} min":["Rádio ztichne za {0} min","Radio stops in {0} min"],"Uspávanie vypnuté":["Usínání vypnuto","Sleep timer off"],"zhasnutý":["zhasnutý","off"],"vypnutý":["vypnutý","off"],"teraz je noc":["teď je noc","night now"],"teraz je deň":["teď je den","day now"],"Uložené":["Uloženo","Saved"],"Jas uložený":["Jas uložen","Brightness saved"],"Uložené – na 4 s vidíš nočný jas":["Uloženo – na 4 s vidíš noční jas","Saved – night brightness shown for 4 s"],"Nočný režim zapnutý":["Noční režim zapnut","Night mode on"],"Nočný režim vypnutý":["Noční režim vypnut","Night mode off"],"Nočné hodiny na 20 s":["Noční hodiny na 20 s","Night clock for 20 s"],"Šetrič na displeji – dotyk enkodéra ho zruší":["Spořič na displeji – dotyk enkodéru ho zruší","Screensaver on display – touch the knob to exit"],"Displej otočený":["Displej otočen","Display rotated"],"Nahradiť celý zoznam predvolenými stanicami?":["Nahradit celý seznam výchozími stanicemi?","Replace the whole list with default stations?"],"Obnovené":["Obnoveno","Restored"],"Adresa musí začínať http:// alebo https://":["Adresa musí začínat http:// nebo https://","Address must start with http:// or https://"],"Pridané":["Přidáno","Added"],"teraz {0}":["teď {0}","now {0}"],"teraz vypnuté":["teď vypnuto","now off"],"({0} do {1} km · pred {2} s)":["({0} do {1} km · před {2} s)","({0} within {1} km · {2} s ago)"],"na zemi":["na zemi","on ground"],"Žiadne lietadlá v okruhu.":["Žádná letadla v okruhu.","No aircraft in range."],"Server s lietadlami je nedostupný, skúšam znova…":["Server s letadly je nedostupný, zkouším znovu…","Aircraft server unavailable, retrying…"],"Načítavam…":["Načítám…","Loading…"],"Okruh {0} km":["Okruh {0} km","Range {0} km"],"Lietadlá sú na displeji":["Letadla jsou na displeji","Aircraft shown on display"],"Načítavam počasie…":["Načítám počasí…","Loading weather…"],"Dnes":["Dnes","Today"],"Zajtra":["Zítra","Tomorrow"],"pocitovo {0}° · vietor {1} km/h · vlhkosť {2} % · aktualizované pred {3} min":["pocitově {0}° · vítr {1} km/h · vlhkost {2} % · aktualizováno před {3} min","feels like {0}° · wind {1} km/h · humidity {2} % · updated {3} min ago"],"Hľadám…":["Hledám…","Searching…"],"Hľadanie sa nepodarilo.":["Hledání se nepodařilo.","Search failed."],"Vybrať":["Vybrat","Select"],"Nič sa nenašlo.":["Nic se nenašlo.","Nothing found."],"Miesto nastavené: ":["Místo nastaveno: ","Location set: "],"Zadaj šírku aj dĺžku":["Zadej šířku i délku","Enter latitude and longitude"],"Miesto nastavené":["Místo nastaveno","Location set"],"Počasie je na displeji":["Počasí je na displeji","Weather shown on display"],"Katalóg sa nepodarilo načítať. Skús to o chvíľu znova.":["Katalog se nepodařilo načíst. Zkus to za chvíli znovu.","Could not load the catalogue. Try again in a moment."],"✓ V rádiu":["✓ V rádiu","✓ In radio"],"+ Pridať":["+ Přidat","+ Add"],"Túto stanicu prehliadač neprehrá":["Tuto stanici prohlížeč nepřehraje","The browser cannot play this station"],"dnes":["dnes","today"],"zajtra":["zítra","tomorrow"]," – voľno":[" – volno"," – day off"]," (pracovný deň)":[" (pracovní den)"," (working day)"],"Dnes je voľno: ":["Dnes je volno: ","Day off today: "],"Najbližšie voľno: {0} ({1}) o {2} {3}":["Nejbližší volno: {0} ({1}) za {2} {3}","Next day off: {0} ({1}) in {2} {3}"],"deň":["den","day"],"dni":["dny","days"],"dní":["dní","days"],"osvetlený na {0} %, vek {1} dňa":["osvětlený na {0} %, stáří {1} dne","{0} % illuminated, age {1} days"],"Nov":["Nov","New Moon"],"Prvá štvrť":["První čtvrť","First quarter"],"Spln":["Úplněk","Full Moon"],"Posledná štvrť":["Poslední čtvrť","Last quarter"],"polárny deň":["polární den","polar day"],"polárna noc":["polární noc","polar night"],"deň {0} h {1} min · súmrak {2} – {3} · teraz {4}°":["den {0} h {1} min · soumrak {2} – {3} · teď {4}°","day {0} h {1} min · twilight {2} – {3} · now {4}°"],"(dráha z {0})":["(dráha z {0})","(orbit from {0})"],"(dráhu sa nepodarilo stiahnuť)":["(dráhu se nepodařilo stáhnout)","(could not download the orbit)"],"(sťahujem dráhu…)":["(stahuji dráhu…)","(downloading orbit…)"],"Teraz je ISS nad <b>{0}°, {1}°</b>, {2} km vysoko":["Teď je ISS nad <b>{0}°, {1}°</b>, {2} km vysoko","ISS is now over <b>{0}°, {1}°</b>, {2} km high"],"nad tvojím obzorom ({0}° {1}°)":["nad tvým obzorem ({0}° {1}°)","above your horizon ({0}° {1}°)"],"mapa ↗":["mapa ↗","map ↗"],"viditeľný":["viditelný","visible"],"nie je vidieť":["není vidět","not visible"],"Žiadny prelet nad 10° v najbližších 48 h.":["Žádný přelet nad 10° v nejbližších 48 h.","No pass above 10° in the next 48 h."],"Čakám na dráhu ISS…":["Čekám na dráhu ISS…","Waiting for the ISS orbit…"],"(zatiaľ nepoznám žiadny prelet)":["(zatím neznám žádný přelet)","(no pass known yet)"],"Vesmír je na displeji":["Vesmír je na displeji","Space shown on display"],"Meniny sú na displeji":["Svátky jsou na displeji","Name days shown on display"],"Upozornenie je na displeji":["Upozornění je na displeji","Alert shown on display"],"Sťahujem dráhu ISS…":["Stahuji dráhu ISS…","Downloading ISS orbit…"],"meno nie je v kalendári":["jméno není v kalendáři","name is not in the calendar"],"(program {0} z {1})":["(program {0} z {1})","(program {0} of {1})"],"V druhej pozícii je verzia <b>{0}</b>. Môžeš sa na ňu vrátiť (rádio sa reštartuje).":["Ve druhé pozici je verze <b>{0}</b>. Můžeš se na ni vrátit (rádio se restartuje).","The second slot holds version <b>{0}</b>. You can go back to it (the radio restarts)."],"Druhá pozícia je zatiaľ prázdna – vrátiť sa dá až po prvej aktualizácii cez WiFi.":["Druhá pozice je zatím prázdná – vrátit se lze až po první aktualizaci přes WiFi.","The second slot is empty – going back is possible after the first WiFi update."],", s heslom (OTA_PASSWORD)":[", s heslem (OTA_PASSWORD)",", with password (OTA_PASSWORD)"],", bez hesla":[", bez hesla",", no password"],"IP adresa":["IP adresa","IP address"],"Beží":["Běží","Uptime"],"Voľná RAM / PSRAM":["Volná RAM / PSRAM","Free RAM / PSRAM"],"WiFi signál":["WiFi signál","WiFi signal"],"Pozícia programu":["Pozice programu","Program slot"],"Toto nie je firmvér pre ESP32. Vyber súbor firmware.bin.":["Toto není firmware pro ESP32. Vyber soubor firmware.bin.","This is not ESP32 firmware. Choose firmware.bin."],"Tento firmvér je pre iný čip (nie ESP32-S3).":["Tento firmware je pro jiný čip (ne ESP32-S3).","This firmware is for another chip (not ESP32-S3)."],"Toto je bootloader alebo iný súbor, nie program rádia. Vyber firmware.bin.":["Toto je bootloader nebo jiný soubor, ne program rádia. Vyber firmware.bin.","This is a bootloader or other file, not the radio program. Choose firmware.bin."],"Súbor ({0}) je väčší ako miesto na program ({1}).":["Soubor ({0}) je větší než místo pro program ({1}).","The file ({0}) is larger than the program slot ({1})."],"Toto nie je firmvér Internetového rádia (chýba v ňom označenie verzie).":["Toto není firmware Internetového rádia (chybí v něm označení verze).","This is not Internet radio firmware (no version tag inside)."],"Firmvér rádia, verzia <b>{0}</b>, {1}":["Firmware rádia, verze <b>{0}</b>, {1}","Radio firmware, version <b>{0}</b>, {1}"],"(rovnaká verzia ako v rádiu)":["(stejná verze jako v rádiu)","(same version as in the radio)"],"Hotovo – rádio beží s verziou {0}.":["Hotovo – rádio běží s verzí {0}.","Done – the radio runs version {0}."],"Rádio beží s verziou ":["Rádio běží s verzí ","Radio runs version "],"Rádio sa zatiaľ neozvalo. Počkaj chvíľu a obnov stránku (alebo pozri displej).":["Rádio se zatím neozvalo. Počkej chvíli a obnov stránku (nebo se podívej na displej).","The radio has not answered yet. Wait a moment and reload the page (or check the display)."],"Nahrávam… {0} z {1} ({2} %)":["Nahrávám… {0} z {1} ({2} %)","Uploading… {0} of {1} ({2} %)"],"Zapísané a skontrolované. Rádio sa reštartuje…":["Zapsáno a zkontrolováno. Rádio se restartuje…","Written and verified. The radio is restarting…"],"Spojenie s rádiom sa prerušilo. Rádio beží ďalej so starou verziou – skús to znova.":["Spojení s rádiem se přerušilo. Rádio běží dál se starou verzí – zkus to znovu.","Connection to the radio was lost. It keeps running the old version – try again."],"Začínam…":["Začínám…","Starting…"],"Vrátiť rádio na verziu {0}? Rádio sa reštartuje.":["Vrátit rádio na verzi {0}? Rádio se restartuje.","Return the radio to version {0}? It will restart."],"Prepínam na predchádzajúcu verziu, rádio sa reštartuje…":["Přepínám na předchozí verzi, rádio se restartuje…","Switching to the previous version, the radio restarts…"],"Reštartovať rádio?":["Restartovat rádio?","Restart the radio?"],"Rádio sa reštartuje…":["Rádio se restartuje…","The radio is restarting…"],"Meniny má {0}":["Jmeniny má {0}","Name day: {0}"],"Svátek má {0}":["Svátek má {0}","Name day: {0}"],"Jazyk a kalendár uložené":["Jazyk a kalendář uloženy","Language and calendar saved"],"📻 Internetové rádio":["📻 Internetové rádio","📻 Internet radio"],"Práve hrá":["Právě hraje","Now playing"],"💤 Uspávanie":["💤 Usínání","💤 Sleep timer"],"vypnuté":["vypnuto","off"],"beží":["běží","running"],"Moje stanice":["Moje stanice","My stations"],"Katalóg":["Katalog","Catalogue"],"Počasie":["Počasí","Weather"],"Lietadlá":["Letadla","Aircraft"],"Vesmír":["Vesmír","Space"],"Systém":["Systém","System"],"Stanice v rádiu":["Stanice v rádiu","Stations in the radio"],"Pridať stanicu ručne":["Přidat stanici ručně","Add a station manually"],"@Názov":["Název","Name"],"@http://adresa-streamu.mp3":["http://adresa-streamu.mp3","http://stream-address.mp3"],"Pridať":["Přidat","Add"],"Displej":["Displej","Display"],"Otočenie:":["Otočení:","Rotation:"],"↺ doľava":["↺ doleva","↺ left"],"↻ doprava":["↻ doprava","↻ right"],"☀️ Jas cez deň":["☀️ Jas přes den","☀️ Day brightness"],"🌙 Nočný režim":["🌙 Noční režim","🌙 Night mode"],"zapnutý":["zapnutý","on"],"od":["od","from"],"do":["do","to"],"Jas v noci":["Jas v noci","Night brightness"],"v noci ukázať veľké hodiny":["v noci ukázat velké hodiny","show a big clock at night"],"Ukázať na 20 s":["Ukázat na 20 s","Show for 20 s"],"V noci displej po 30 s nečinnosti stmavne (a ukáže hodiny). Otočenie alebo stlačenie enkodéra ho rozsvieti naplno – prvý dotyk len rozsvieti, nič nezmení. Po uspaní ostanú v noci svietiť stlmené hodiny (jas 0 = úplne zhasne).":["V noci displej po 30 s nečinnosti ztmavne (a ukáže hodiny). Otočení nebo stisk enkodéru ho rozsvítí naplno – první dotyk jen rozsvítí, nic nezmění. Po uspání zůstanou v noci svítit ztlumené hodiny (jas 0 = úplně zhasne).","At night the display dims after 30 s of inactivity (and shows a clock). Turning or pressing the knob brings full brightness – the first touch only wakes it, nothing changes. After the sleep timer a dimmed clock stays on at night (brightness 0 = fully off)."],"✨ Šetrič obrazovky":["✨ Spořič obrazovky","✨ Screensaver"],"❄️ padajúci sneh":["❄️ padající sníh","❄️ falling snow"],"⭐ hviezdna obloha":["⭐ hvězdná obloha","⭐ starry sky"],"🕰️ analógové hodiny":["🕰️ analogové hodiny","🕰️ analogue clock"],"🔁 striedať všetky":["🔁 střídat všechny","🔁 rotate all"],"po":["po","after"],"keď podľa počasia sneží, ukáž sneh":["když podle počasí sněží, ukaž sníh","show snow when it is snowing outside"],"Ukázať teraz:":["Ukázat teď:","Show now:"],"❄️ sneh":["❄️ sníh","❄️ snow"],"⭐ hviezdy":["⭐ hvězdy","⭐ stars"],"🕰️ hodiny":["🕰️ hodiny","🕰️ clock"],"Šetrič nahradí striedanie počasia, lietadiel, vesmíru a menín, keď sa rádia dlhšie nikto nedotkne. Striedanie mení šetrič každých 5 min. Dotyk enkodéra = späť na Práve hrá.":["Spořič nahradí střídání počasí, letadel, vesmíru a svátků, když se rádia delší dobu nikdo nedotkne. Střídání mění spořič každých 5 min. Dotyk enkodéru = zpět na Právě hraje.","The screensaver replaces the weather / aircraft / space / name-day rotation when nobody touches the radio for a while. Rotate mode changes it every 5 min. Touch the knob = back to Now playing."],"Obnoviť predvolené stanice":["Obnovit výchozí stanice","Restore default stations"],"Slovensko":["Slovensko","Slovakia"],"Česko":["Česko","Czechia"],"Rakúsko":["Rakousko","Austria"],"Maďarsko":["Maďarsko","Hungary"],"Poľsko":["Polsko","Poland"],"Nemecko":["Německo","Germany"],"Veľká Británia":["Velká Británie","United Kingdom"],"Francúzsko":["Francie","France"],"Taliansko":["Itálie","Italy"],"Celý svet":["Celý svět","Whole world"],"@Hľadať názov (napr. Expres)":["Hledat název (např. Impuls)","Search name (e.g. BBC)"],"@Žáner (rock, jazz…)":["Žánr (rock, jazz…)","Genre (rock, jazz…)"],"Hľadať":["Hledat","Search"],"Vyber krajinu a klikni Hľadať.":["Vyber zemi a klikni Hledat.","Pick a country and click Search."],"Ďalšie stanice":["Další stanice","More stations"],"Miesto":["Místo","Location"],"@Mesto alebo obec (napr. Žilina)":["Město nebo obec (např. Brno)","City or town (e.g. Vienna)"],"Zadať súradnice ručne":["Zadat souřadnice ručně","Enter coordinates manually"],"@Šírka (48.15)":["Šířka (48.15)","Latitude (48.15)"],"@Dĺžka (17.11)":["Délka (17.11)","Longitude (17.11)"],"Uložiť":["Uložit","Save"],"Na displeji":["Na displeji","On the display"],"Ukázať počasie po nečinnosti:":["Ukázat počasí po nečinnosti:","Show weather after inactivity:"],"nikdy":["nikdy","never"],"Ukázať teraz":["Ukázat teď","Show now"],"Lietadlá v okolí":["Letadla v okolí","Aircraft nearby"],"Let":["Let","Flight"],"Typ":["Typ","Type"],"Výška":["Výška","Altitude"],"Vzdial.":["Vzdál.","Dist."],"Nastavenia":["Nastavení","Settings"],"Okruh:":["Okruh:","Range:"],"aj lietadlá na zemi":["i letadla na zemi","include aircraft on the ground"],"Striedanie obrazoviek po nečinnosti nastavíš v záložke Vesmír.":["Střídání obrazovek po nečinnosti nastavíš v záložce Vesmír.","Screen rotation after inactivity is set in the Space tab."],"Meniny a sviatky":["Jmeniny a svátky","Name days and holidays"],"@Kedy má meniny… (napr. Ľuboš)":["Kdy má svátek… (např. Luboš)","When is the name day of… (e.g. Lubos)"],"Mesiac a Slnko":["Měsíc a Slunce","Moon and Sun"],"Mesiac":["Měsíc","Moon"],"Najbližšie fázy":["Nejbližší fáze","Next phases"],"Slnko":["Slunce","Sun"],"Prelety ISS":["Přelety ISS","ISS passes"],"Kedy":["Kdy","When"],"Max. výška":["Max. výška","Max. elevation"],"Smer":["Směr","Direction"],"Trvanie":["Trvání","Duration"],"Stiahnuť dráhu znova":["Stáhnout dráhu znovu","Download orbit again"],"Upozornenie pred preletom ISS":["Upozornění před přeletem ISS","ISS pass alert"],"zapnuté":["zapnuto","on"],"vopred":["předem","ahead"],"Ktoré prelety:":["Které přelety:","Which passes:"],"nad 10°":["nad 10°","above 10°"],"nad 20°":["nad 20°","above 20°"],"nad 30°":["nad 30°","above 30°"],"nad 40°":["nad 40°","above 40°"],"nad 60°":["nad 60°","above 60°"],"len viditeľné":["jen viditelné","visible only"],"hlasová hláška":["hlasové hlášení","voice announcement"],"aj v nočnom režime":["i v nočním režimu","also in night mode"],"hlasitosť":["hlasitost","volume"],"ako rádio":["jako rádio","as radio"],"tichšie (6)":["tišeji (6)","quieter (6)"],"stredne (10)":["středně (10)","medium (10)"],"hlasnejšie (14)":["hlasitěji (14)","louder (14)"],"hlasno (18)":["nahlas (18)","loud (18)"],"najhlasnejšie":["nejhlasitěji","loudest"],"@vlastný text hlášky (prázdne = predvolený)":["vlastní text hlášení (prázdné = výchozí)","custom announcement text (empty = default)"],"Uložiť text":["Uložit text","Save text"],"Hláška bude znieť:":["Hlášení bude znít:","The announcement will say:"],"▶ Vyskúšať teraz":["▶ Vyzkoušet teď","▶ Try now"],"ukáže upozornenie na najbližší prelet na 1 min a povie hlášku":["ukáže upozornění na nejbližší přelet na 1 min a řekne hlášení","shows the alert for the next pass for 1 min and speaks it"],"Na displeji – striedanie po nečinnosti":["Na displeji – střídání po nečinnosti","On the display – rotation after inactivity"],"počasie":["počasí","weather"],"lietadlá":["letadla","aircraft"],"vesmír":["vesmír","space"],"meniny":["svátky","name days"],"Po nečinnosti:":["Po nečinnosti:","After inactivity:"],"Ukázať vesmír":["Ukázat vesmír","Show space"],"Ukázať meniny":["Ukázat svátky","Show name days"],"Aktualizácia firmvéru cez WiFi":["Aktualizace firmwaru přes WiFi","Firmware update over WiFi"],"V rádiu je":["V rádiu je","Radio runs"],"verzia":["verze","version"],"Posledná udalosť":["Poslední událost","Last event"],"Nahrať do rádia":["Nahrát do rádia","Upload to radio"],"Predchádzajúca verzia":["Předchozí verze","Previous version"],"Vrátiť predchádzajúcu verziu":["Vrátit předchozí verzi","Restore previous version"],"Reštartovať rádio":["Restartovat rádio","Restart radio"],"Nahrávanie priamo z VS Code cez WiFi":["Nahrávání přímo z VS Code přes WiFi","Upload directly from VS Code over WiFi"],"🌐 Jazyk a kalendár":["🌐 Jazyk a kalendář","🌐 Language and calendar"],"Jazyk rozhrania:":["Jazyk rozhraní:","Interface language:"],"Kalendár menín a sviatkov:":["Kalendář jmenin a svátků:","Name day & holiday calendar:"],"🇸🇰 slovenský":["🇸🇰 slovenský","🇸🇰 Slovak"],"🇨🇿 český":["🇨🇿 český","🇨🇿 Czech"],"Jazyk platí pre túto stránku, displej aj hlasovú hlášku ISS. Kalendár určuje mená a sviatky (voľné dni) – dá sa nastaviť nezávisle od jazyka.":["Jazyk platí pro tuto stránku, displej i hlasové hlášení ISS. Kalendář určuje jména a svátky (volné dny) – dá se nastavit nezávisle na jazyce.","The language applies to this page, the display and the ISS voice announcement. The calendar sets the names and public holidays – independent of the language."],"⏰ Plánované prepnutie":["⏰ Plánované přepnutí","⏰ Scheduled switch"],"jednorazovo":["jednorázově","once"],"opakovane":["opakovaně","repeating"],"o":["v","at"],"zapnúť aj vtedy, keď rádio nehrá":["zapnout i tehdy, když rádio nehraje","turn on even if the radio is not playing"],"Pridať plán":["Přidat plán","Add schedule"],"každý deň":["každý den","every day"],"Po–Pi":["Po–Pá","Mon–Fri"],"So, Ne":["So, Ne","Sat, Sun"],"aj zapne":["i zapne","also turns on"],"najbližšie {0}":["nejbližší {0}","next {0}"],"Zatiaľ žiadny plán.":["Zatím žádný plán.","No schedules yet."],"Plán zmazaný":["Plán smazán","Schedule deleted"],"Vyber aspoň jeden deň.":["Vyber aspoň jeden den.","Pick at least one day."],"Plán pridaný":["Plán přidán","Schedule added"],"📢 Oznam":["📢 Oznámení", "📢 Message"],"📢 Oznam na rádio":["📢 Oznámení na rádio", "📢 Message to the radio"],"@Napíš, čo má rádio povedať… (napr. Peter, poď na obed!)":["Napiš, co má rádio říct… (např. Petře, pojď na oběd!)", "Type what the radio should say… (e.g. Peter, lunch is ready!)"],"📢 Vyhlásiť":["📢 Vyhlásit", "📢 Announce"],"🔁 Zopakovať":["🔁 Zopakovat", "🔁 Repeat"],"Rýchle hlášky":["Rychlá hlášení", "Quick messages"],"klik = hneď vyhlásiť":["klik = hned vyhlásit", "click = announce now"],"Jedna hláška na riadok, najviac 8.":["Jedno hlášení na řádek, nejvýš 8.", "One message per line, up to 8."],"Uložiť hlášky":["Uložit hlášení", "Save messages"],"Predvolené hlášky":["Výchozí hlášení", "Default messages"],"Zrušiť":["Zrušit", "Cancel"],"✎ Upraviť hlášky":["✎ Upravit hlášení", "✎ Edit messages"],"Nastavenia oznamu":["Nastavení oznámení", "Message settings"],"ako rádio (aspoň 8)":["jako rádio (aspoň 8)", "as radio (at least 8)"],"gong":["gong", "chime"],"prečítať text":["přečíst text", "read the text aloud"],"Posledný oznam {0}: „{1}“":["Poslední oznámení {0}: „{1}“", "Last message {0}: “{1}”"],"Rádio hovorí…":["Rádio mluví…", "The radio is speaking…"],"Oznam zaznel a je na displeji.":["Oznámení zaznělo a je na displeji.", "Announced and shown on the display."],"Hlas nie je dostupný (internet?) – zaznel gong a text je na displeji.":["Hlas není dostupný (internet?) – zazněl gong a text je na displeji.", "Voice unavailable (internet?) – the chime played and the text is on the display."],"Odoslané…":["Odesláno…", "Sent…"],"Napíš text oznamu.":["Napiš text oznámení.", "Type a message."],"Oznam odoslaný":["Oznámení odesláno", "Message sent"],"Opakujem oznam":["Opakuji oznámení", "Repeating the message"],"Hlášky uložené":["Hlášení uložena", "Messages saved"]};
const HB={"mLcd":["<b>🖥 Displej na webu</b>\n<p>Záložka <i>🖥 Displej</i> ukazuje, co je právě na displeji rádia (obnovuje se několikrát za sekundu), a tlačítky pod ním\novládáš rádio jako knoflíkem: <b>Doleva / Doprava</b> = otočení, <b>Klik</b>, <b>2× klik</b> a <b>Podržet</b> (menu).\nNa počítači funguje i kolečko myši nad obrazem a klávesy ← → Enter, na mobilu tažení prstem nahoru/dolů po obrazu.\nPřímý odkaz: <code>http://radio.local/#displej</code>.</p>","<b>🖥 Display on the web</b>\n<p>The <i>🖥 Display</i> tab shows what is on the radio display right now (refreshed several times a second), and the buttons below it\ncontrol the radio like the knob: <b>Left / Right</b> = turning, <b>Click</b>, <b>Double-click</b> and <b>Hold</b> (menu).\nOn a computer the mouse wheel over the picture and the keys ← → Enter work too, on a phone drag a finger up/down over the picture.\nDirect link: <code>http://radio.local/#displej</code>.</p>"],"mCtl":["<b>🎛️ Ovládání knoflíkem</b>\n<p><b>otočení</b> · <b>klik</b> (krátce stisknout) · <b>dvojklik</b> (2× rychle za sebou) · <b>podržení</b> (asi 1 s, platí po puštění)</p>\n<table class=\"man\">\n<tr><th>Obrazovka</th><th>Otočení</th><th>Klik</th><th>Dvojklik</th><th>Podržení</th></tr>\n<tr><td>Právě hraje</td><td>hlasitost</td><td>seznam stanic</td><td>počasí</td><td>menu</td></tr>\n<tr><td>Seznam stanic</td><td>výběr stanice</td><td>přehrát</td><td>–</td><td>zpět</td></tr>\n<tr><td>Menu</td><td>výběr položky</td><td>potvrdit</td><td>–</td><td>zpět</td></tr>\n<tr><td>Počasí</td><td>zpět + hlasitost</td><td>zpět</td><td>letadla</td><td>stop / hrát</td></tr>\n<tr><td>Letadla</td><td>výběr letadla</td><td>zpět</td><td>vesmír</td><td>stop / hrát</td></tr>\n<tr><td>Vesmír</td><td>další přelet ISS</td><td>zpět</td><td>svátky</td><td>stop / hrát</td></tr>\n<tr><td>Svátky</td><td>listování po dnech</td><td>zpět</td><td>zpět</td><td>stop / hrát</td></tr>\n<tr><td>Oznámení</td><td>zavřít</td><td>zavřít</td><td>zopakovat</td><td>zavřít</td></tr>\n<tr><td>QR kód webu</td><td>IP / radio.local</td><td>zpět</td><td>zpět</td><td>zpět</td></tr>\n<tr><td>Katalog (seznamy)</td><td>výběr</td><td>otevřít / vyzkoušet</td><td>–</td><td>o krok zpět</td></tr>\n<tr><td>Zkouška z katalogu</td><td>hlasitost</td><td>zpět do seznamu</td><td>počasí</td><td>uložit do stanic</td></tr>\n</table>\n<p>„Zpět“ = na obrazovku Právě hraje. Ze seznamu stanic a z menu se rádio vrátí samo po 30 s.\nV menu je Stop/Hrát, Katalog stanic, Vypnout, QR kód webu, Uspat za 15–90 min (a Zrušit, když usínání běží).</p>\n<p class=\"warn\">⚠️ Podržení <b>5 sekund</b> kdekoli smaže nastavení WiFi a rádio se restartuje do režimu nastavení WiFi.</p>","<b>🎛️ Using the knob</b>\n<p><b>turn</b> · <b>click</b> (short press) · <b>double-click</b> (2× quickly) · <b>hold</b> (about 1 s, acts on release)</p>\n<table class=\"man\">\n<tr><th>Screen</th><th>Turn</th><th>Click</th><th>Double-click</th><th>Hold</th></tr>\n<tr><td>Now playing</td><td>volume</td><td>station list</td><td>weather</td><td>menu</td></tr>\n<tr><td>Station list</td><td>choose station</td><td>play</td><td>–</td><td>back</td></tr>\n<tr><td>Menu</td><td>choose item</td><td>confirm</td><td>–</td><td>back</td></tr>\n<tr><td>Weather</td><td>back + volume</td><td>back</td><td>aircraft</td><td>stop / play</td></tr>\n<tr><td>Aircraft</td><td>choose aircraft</td><td>back</td><td>space</td><td>stop / play</td></tr>\n<tr><td>Space</td><td>next ISS pass</td><td>back</td><td>name days</td><td>stop / play</td></tr>\n<tr><td>Name days</td><td>browse days</td><td>back</td><td>back</td><td>stop / play</td></tr>\n<tr><td>Message</td><td>close</td><td>close</td><td>repeat</td><td>close</td></tr>\n<tr><td>Web QR code</td><td>IP / radio.local</td><td>back</td><td>back</td><td>back</td></tr>\n<tr><td>Catalogue (lists)</td><td>choose</td><td>open / try</td><td>–</td><td>one step back</td></tr>\n<tr><td>Trying from catalogue</td><td>volume</td><td>back to the list</td><td>weather</td><td>save to stations</td></tr>\n</table>\n<p>“Back” = to the Now playing screen. The station list and the menu return there by themselves after 30 s.\nThe menu has Stop/Play, Station catalogue, Turn off, Web QR code, Sleep in 15–90 min (and Cancel while the sleep timer runs).</p>\n<p class=\"warn\">⚠️ Holding the knob for <b>5 seconds</b> anywhere erases the WiFi settings and restarts the radio into WiFi setup.</p>"],"mPow":["<b>⏻ Vypnutí a zapnutí</b>\n<ul class=\"mu\">\n<li><b>Vypnout:</b> na Právě hraje stoč hlasitost na 0 a otoč ještě jednou doleva – 3 s běží „Vypínám…“ (otočení doprava to zruší).\nNebo v menu <i>Vypnout</i>, nebo na webu ⏻ Vypnout.</li>\n<li><b>Vypnuté rádio</b> nehraje, ale zůstává ve WiFi: displej střídá počasí, letadla, vesmír a svátky a web funguje.</li>\n<li><b>Zapnout:</b> na Právě hraje (nebo počasí) otoč doprava, nebo podrž knoflík na jiné obrazovce, nebo na webu ▶ Hrát.</li>\n<li><b>Hlasitost po zapnutí</b> (i po zapojení do zásuvky) nastavíš nahoře na této stránce: pevná (výchozí 6) nebo „jako naposledy“.</li>\n<li>Po výpadku proudu se rádio vrátí do stavu, v jakém bylo – hraje nebo je vypnuté.</li>\n</ul>","<b>⏻ Turning off and on</b>\n<ul class=\"mu\">\n<li><b>Turn off:</b> on Now playing turn the volume down to 0 and turn left once more – “Turning off…” runs for 3 s (turning right cancels it).\nOr use <i>Turn off</i> in the menu, or ⏻ Turn off on this page.</li>\n<li><b>When off</b> the radio is silent but stays on WiFi: the display rotates weather, aircraft, space and name days, and the web page works.</li>\n<li><b>Turn on:</b> on Now playing (or weather) turn right, or hold the knob on another screen, or press ▶ Play on this page.</li>\n<li><b>Volume at power-on</b> (also after plugging in) is set at the top of this page: fixed (default 6) or “as last time”.</li>\n<li>After a power cut the radio returns to the state it was in – playing or off.</li>\n</ul>"],"mSleep":["<b>💤 Usínání</b>\n<p>Podrž knoflík → menu → <i>Uspat za 15–90 min</i>, nebo na webu 💤 Usínání. Poslední minutu se rádio postupně ztišuje,\npak přestane hrát a displej zhasne (v noci zůstanou ztlumené hodiny). První dotyk knoflíku jen rozsvítí displej;\nhrát znovu spustíš v menu <i>Hrát</i>, výběrem stanice nebo na webu.</p>","<b>💤 Sleep timer</b>\n<p>Hold the knob → menu → <i>Sleep in 15–90 min</i>, or 💤 Sleep timer on this page. In the last minute the radio fades out,\nthen stops and the display goes dark (at night a dimmed clock stays on). The first touch of the knob only lights the display;\nstart playing again with <i>Play</i> in the menu, by choosing a station or on this page.</p>"],"mDisp":["<b>🌙 Displej: noc, spořič, střídání</b>\n<ul class=\"mu\">\n<li><b>Noční režim</b> (výchozí 22:00–6:30): po 30 s bez dotyku displej ztmavne a ukáže velké hodiny.</li>\n<li><b>Spořič</b> (sníh, hvězdy, analogové hodiny; výchozí po 10 min): když se rádia dlouho nikdo nedotkne.</li>\n<li>Při ztmaveném displeji, nočních hodinách i spořiči <b>první dotyk jen rozsvítí</b> – nic nezmění.</li>\n<li><b>Střídání obrazovek</b> po nečinnosti (počasí, letadla, vesmír, svátky) – záložka Vesmír.</li>\n<li>Jas, noční režim, spořič a otočení displeje – záložka Moje stanice.</li>\n</ul>","<b>🌙 Display: night, screensaver, rotation</b>\n<ul class=\"mu\">\n<li><b>Night mode</b> (default 22:00–6:30): after 30 s without a touch the display dims and shows a big clock.</li>\n<li><b>Screensaver</b> (snow, stars, analogue clock; default after 10 min): when nobody touches the radio for a long time.</li>\n<li>When dimmed, on the night clock or screensaver <b>the first touch only wakes the display</b> – nothing else changes.</li>\n<li><b>Screen rotation</b> after inactivity (weather, aircraft, space, name days) – Space tab.</li>\n<li>Brightness, night mode, screensaver and display orientation – My stations tab.</li>\n</ul>"],"mIss":["<b>🛰️ Upozornění na ISS</b>\n<p>Když ho zapneš (záložka Vesmír), rádio před přeletem vesmírné stanice ukáže odpočet, směr a dráhu na obloze\na může říct hlášení. Klik nebo otočení ho zavře. Když je rádio vypnuté, upozorní jen na displeji;\nv noci uspané rádio neupozorňuje.</p>","<b>🛰️ ISS alert</b>\n<p>When enabled (Space tab), before the space station passes over the radio shows a countdown, direction and its path in the sky\nand can speak an announcement. A click or turn closes it. When the radio is off it alerts on the display only;\na radio asleep at night does not alert.</p>"],"mSt":["<b>📻 Stanice</b>\n<ul class=\"mu\">\n<li><b>Katalog:</b> vyber zemi nebo hledej název či žánr, ▶ si stanici poslechneš v prohlížeči, <b>+ Přidat</b> ji uloží do rádia.</li>\n<li><b>Moje stanice:</b> ▶ u stanice ji pustí v rádiu; <i>Upravit pořadí</i> = přesouvání, přejmenování, mazání.</li>\n<li>Vlastní stanici přidáš adresou streamu (http:// nebo https://). Nejspolehlivěji hrají MP3 a AAC.</li>\n</ul>","<b>📻 Stations</b>\n<ul class=\"mu\">\n<li><b>Catalogue:</b> pick a country or search by name or genre, ▶ previews the station in the browser, <b>+ Add</b> saves it to the radio.</li>\n<li><b>My stations:</b> ▶ next to a station plays it on the radio; <i>Edit order</i> = move, rename, delete.</li>\n<li>Add your own station by its stream address (http:// or https://). MP3 and AAC play most reliably.</li>\n</ul>"],"mWifi":["<b>📶 WiFi, web a aktualizace</b>\n<ul class=\"mu\">\n<li><b>Tato stránka:</b> <code>http://radio.local</code> nebo IP adresa z obrazovky Právě hraje (mobil i počítač ve stejné WiFi).</li>\n<li><b>Nová WiFi:</b> když se rádio nepřipojí, vytvoří síť <code>Radio-Setup</code> – připoj se k ní mobilem,\notevře se stránka (jinak <code>192.168.4.1</code>), vyber svou WiFi a zadej heslo.</li>\n<li><b>Aktualizace:</b> záložka Systém → vyber <code>firmware.bin</code> → Nahrát do rádia. Stanice, WiFi a nastavení zůstanou;\nkdyby nová verze nefungovala, rádio se vrátí na předchozí.</li>\n</ul>","<b>📶 WiFi, web page and updates</b>\n<ul class=\"mu\">\n<li><b>This page:</b> <code>http://radio.local</code> or the IP address on the Now playing screen (phone or computer on the same WiFi).</li>\n<li><b>New WiFi:</b> if the radio cannot connect, it creates the network <code>Radio-Setup</code> – join it with your phone,\na page opens (otherwise <code>192.168.4.1</code>), choose your WiFi and enter the password.</li>\n<li><b>Update:</b> System tab → choose <code>firmware.bin</code> → Upload to radio. Stations, WiFi and settings are kept;\nif the new version did not work, the radio goes back to the previous one.</li>\n</ul>"],"cat":["Seřazeno podle oblíbenosti. Nejspolehlivěji hrají stanice <span class=\"tag\">MP3</span> a <span class=\"tag\">AAC</span>.\n      Tlačítkem ▶ si stanici můžeš nejdřív poslechnout tady v prohlížeči.","Sorted by popularity. <span class=\"tag\">MP3</span> and <span class=\"tag\">AAC</span> stations play most reliably.\n      Use ▶ to listen to a station here in the browser first."],"wHelp":["Na rádiu: <b>dvojklik</b> na obrazovce „Právě hraje“ otevře počasí, klik nebo otočení ho zavře.\n      Které obrazovky se po nečinnosti střídají (počasí, letadla, vesmír, svátky), nastavíš v záložce Vesmír.","On the radio: a <b>double-click</b> on “Now playing” opens the weather, a click or turn closes it.\n      Which screens rotate after inactivity (weather, aircraft, space, name days) is set in the Space tab."],"aCenter":["Střed okruhu je místo z počasí: <b id=\"aPlace\"></b> (změníš v záložce Počasí).","The centre is the weather location: <b id=\"aPlace\"></b> (change it in the Weather tab)."],"aHelp":["Na rádiu: <b>dvojklik</b> na „Právě hraje“ = počasí, další <b>dvojklik</b> = letadla.\n      Otáčením vybíráš letadlo, klik = zpět. Čas nečinnosti se nastavuje v záložce Počasí (<span id=\"aIdle\"></span>).\n      Údaje: <a href=\"https://adsb.lol\" target=\"_blank\" rel=\"noopener\" style=\"color:var(--acc)\">adsb.lol</a>, obnova každých 15 s, dokud je radar na displeji nebo je otevřená tato záložka.","On the radio: <b>double-click</b> on “Now playing” = weather, another <b>double-click</b> = aircraft.\n      Turn to pick an aircraft, click = back. The inactivity time is set in the Weather tab (<span id=\"aIdle\"></span>).\n      Data: <a href=\"https://adsb.lol\" target=\"_blank\" rel=\"noopener\" style=\"color:var(--acc)\">adsb.lol</a>, refreshed every 15 s while the radar is on the display or this tab is open."],"issHelp":["Přelety nad 10° v nejbližších 48 h. <span style=\"color:var(--ok)\">Viditelný</span> = ty jsi ve tmě a ISS je osvětlená Sluncem (svítí jako jasná hvězda, která se pohybuje).\n      Dráha ISS se stahuje z <a href=\"https://celestrak.org\" target=\"_blank\" rel=\"noopener\" style=\"color:var(--acc)\">CelesTrak</a> jednou za 12 h, přelety počítá rádio.","Passes above 10° in the next 48 h. <span style=\"color:var(--ok)\">Visible</span> = you are in the dark and the ISS is lit by the Sun (it shines like a moving bright star).\n      The ISS orbit is downloaded from <a href=\"https://celestrak.org\" target=\"_blank\" rel=\"noopener\" style=\"color:var(--acc)\">CelesTrak</a> every 12 h, the radio computes the passes."],"alPh":["Do textu můžeš vložit:\n      <code>{za}</code> za kolik (za 5 minut), <code>{cas}</code> začátek, <code>{smer}</code> kde se objeví (na <i>jihozápadě</i>),\n      <code>{vyska}</code> max. výška ve stupních, <code>{koniec}</code> kde zapadne, <code>{trvanie}</code> délka přeletu.","You can insert into the text:\n      <code>{za}</code> how soon (in 5 minutes), <code>{cas}</code> start time, <code>{smer}</code> where it appears (<i>southwest</i>),\n      <code>{vyska}</code> max. elevation in degrees, <code>{koniec}</code> where it sets, <code>{trvanie}</code> pass duration."],"alHelp":["Na displeji se ukáže odpočet, směr a dráha na obloze; klik ho zavře.\n      Hlášení čte Google (je třeba internet) v jazyce rozhraní, rádio se na chvíli ztiší a pak hraje dál. V nočním režimu je\n      (pokud nezaškrtneš jinak) jen upozornění na displeji; když je rádio v noci uspané, neupozorňuje.","The display shows a countdown, direction and the path across the sky; a click closes it.\n      The announcement is read by Google (needs internet) in the interface language, the radio goes quiet for a moment and then plays on. In night mode\n      (unless ticked) only the display alert is shown; when the radio is asleep at night, there is no alert."],"idleHelp":["Když je zaškrtnutých víc obrazovek, střídají se každých 30 s.\n      Na rádiu: <b>dvojklik</b> přepíná Právě hraje → počasí → letadla → vesmír → svátky, klik = zpět.\n      Na vesmíru otáčení listuje přelety ISS, na svátcích dny.","When several screens are ticked, they rotate every 30 s.\n      On the radio: <b>double-click</b> cycles Now playing → weather → aircraft → space → name days, click = back.\n      On the space screen turning browses ISS passes, on name days it browses days."],"oChk":["Vyber soubor <b>firmware.bin</b>.","Choose the file <b>firmware.bin</b>."],"oHelp":["\n      Kde je soubor: ve VS Code klikni na <b>Build</b> (✓), pak je ve složce projektu\n      <code>internet-radio\\.pio\\build\\esp32s3\\firmware.bin</code><br>\n      Stanice, WiFi a všechna nastavení zůstanou. Nový program se zapíše vedle starého a přepne se na něj,\n      až když je celý a zkontrolovaný – pokud se přenos přeruší, rádio běží dál se starou verzí.\n      Kdyby nová verze při startu opakovaně spadla, rádio se samo vrátí k předchozí.\n    ","\n      Where is the file: in VS Code click <b>Build</b> (✓), then it is in the project folder at\n      <code>internet-radio\\.pio\\build\\esp32s3\\firmware.bin</code><br>\n      Stations, WiFi and all settings are kept. The new program is written next to the old one and the radio switches to it\n      only when it is complete and verified – if the transfer breaks, the radio keeps running the old version.\n      If the new version crashes repeatedly at start-up, the radio returns to the previous one by itself.\n    "],"oVs":["\n      Dole v modré liště PlatformIO klikni na název prostředí (<code>env:esp32s3</code>) a vyber\n      <code>env:esp32s3-wifi</code>, potom <b>Upload</b> (→). Nebo: ikona PlatformIO → Project Tasks →\n      <b>esp32s3-wifi</b> → Upload. Rádio musí být zapnuté a ve stejné WiFi jako počítač.\n      Adresa: <code id=\"oHost\">radio.local</code>, port <span id=\"oPort\">3232</span><span id=\"oAuth\"></span>.\n    ","\n      In the blue PlatformIO status bar click the environment name (<code>env:esp32s3</code>) and choose\n      <code>env:esp32s3-wifi</code>, then <b>Upload</b> (→). Or: PlatformIO icon → Project Tasks →\n      <b>esp32s3-wifi</b> → Upload. The radio must be on and in the same WiFi as the computer.\n      Address: <code id=\"oHost\">radio.local</code>, port <span id=\"oPort\">3232</span><span id=\"oAuth\"></span>.\n    "],"schHelp":["V nastavený čas rádio přepne na vybranou stanici\n      a na 5 s to ukáže na displeji. <b>Jednorázový</b> plán se po provedení sám smaže, <b>opakovaný</b> platí ve vybrané dny každý týden.\n      Když rádio právě nehraje (vypnuto, zastaveno, uspáno), plán se přeskočí. Pokud zaškrtneš „zapnout“, rádio tehdy zapne a začne hrát.\n      V noci při ztlumeném displeji přepne potichu, bez oznámení.","At the set time the radio switches to the chosen station\n      and shows it on the display for 5 s. A <b>one-time</b> schedule deletes itself after it runs, a <b>repeating</b> one runs on the chosen days every week.\n      If the radio is not playing at that moment (off, stopped, asleep), the schedule is skipped. If you tick “turn on”, the radio turns on and starts playing.\n      At night with the display dimmed it switches quietly, without a notice."],"mSched":["<b>⏰ Plánované přepnutí stanice</b>\n<p>Na webu v záložce Moje stanice → <i>Plánované přepnutí</i>: vyber stanici, kdy (<b>jednorázově</b> datum a čas,\nnebo <b>opakovaně</b> ve vybrané dny v týdnu) a klikni <i>Přidat plán</i>. Jednorázový plán se po provedení sám smaže,\nkterýkoli plán smažeš 🗑. Bez zaškrtnutí „zapnout“ se přepíná jen tehdy, když rádio hraje; se zaškrtnutím\nho plán i zapne (tak se dá použít jako budík). Pokud bylo rádio v ten čas odpojené od proudu, jednorázový plán propadne.</p>","<b>⏰ Scheduled station switch</b>\n<p>On this page, tab My stations → <i>Scheduled switch</i>: pick a station, when (<b>once</b> on a date and time,\nor <b>repeating</b> on chosen weekdays) and click <i>Add schedule</i>. A one-time schedule deletes itself after it runs;\ndelete any schedule with 🗑. Without “turn on” ticked it only switches while the radio is playing; with it ticked\nthe schedule also turns the radio on (so it works as an alarm). If the radio was unplugged at that time, a one-time schedule is dropped.</p>"],"nHelp":["Rádio ztiší stanici, zazní gong, přečte text (Google, v jazyce rozhraní)\n      a pak hraje dál. Text se ukáže velkým písmem na displeji – klik nebo otočení ho zavře, dvojklik ho zopakuje.\n      Funguje i při vypnutém rádiu a v nočním režimu. Bez internetu zazní jen gong a text je na displeji.\n      Tip: stránku si ulož na plochu mobilu jako <code>http://radio.local/#oznam</code> – otevře se rovnou tato záložka.", "The radio lowers the station, plays a chime, reads the text aloud (Google, in the interface language)\n      and then keeps playing. The text is shown in large letters on the display – a click or turn closes it, a double-click repeats it.\n      Works even when the radio is off and in night mode. Without internet only the chime plays and the text is shown.\n      Tip: save the page to your phone home screen as <code>http://radio.local/#oznam</code> – it opens this tab directly."],"mAnn":["<b>📢 Oznámení z webu</b>\n<p>V záložce <i>Oznámení</i> napiš text (nebo klikni na rychlé hlášení) a dej <b>Vyhlásit</b> – třeba z mobilu v jiném pokoji.\nRádio ztiší stanici, zazní gong, přečte text a pak hraje dál. Na displeji se text ukáže velkým písmem:\n<b>klik</b> nebo otočení ho zavře, <b>dvojklik</b> ho zopakuje (na webu 🔁 Zopakovat).</p>\n<ul class=\"mu\">\n<li>Funguje i při <b>vypnutém</b> rádiu, při uspání i v <b>nočním režimu</b> (displej se rozsvítí).</li>\n<li>Hlas čte Google (je potřeba internet). Když není dostupný, zazní aspoň gong a text je na displeji.</li>\n<li>Rychlá hlášení si upravíš tlačítkem ✎ Upravit hlášení (jedno na řádek, nejvýš 8). Hlasitost oznámení, gong a čtení nastavíš pod nimi.</li>\n<li>Na displeji zůstane oznámení, dokud ho někdo nezavře (nejvýš 30 minut).</li>\n</ul>", "<b>📢 Message from the web</b>\n<p>In the <i>Message</i> tab type a text (or click a quick message) and press <b>Announce</b> – e.g. from a phone in another room.\nThe radio lowers the station, plays a chime, reads the text aloud and then keeps playing. The display shows the text in large letters:\na <b>click</b> or turn closes it, a <b>double-click</b> repeats it (on the web 🔁 Repeat).</p>\n<ul class=\"mu\">\n<li>Works even when the radio is <b>off</b>, after the sleep timer and in <b>night mode</b> (the display lights up).</li>\n<li>The voice is Google's (needs internet). If it is unavailable, at least the chime plays and the text is shown.</li>\n<li>Edit the quick messages with ✎ Edit messages (one per line, up to 8). Message volume, chime and reading aloud are set below them.</li>\n<li>The message stays on the display until someone closes it (at most 30 minutes).</li>\n</ul>"]};
// ---------- Systém: záloha a obnova nastavení (v11.9) ----------
Object.assign(D,{"💾 Záloha nastavení":["💾 Záloha nastavení","💾 Settings backup"],"⬇ Stiahnuť zálohu":["⬇ Stáhnout zálohu","⬇ Download backup"],"⬆ Obnoviť zo zálohy":["⬆ Obnovit ze zálohy","⬆ Restore from backup"],
"Záloha: {0} staníc, {1} nastavení, verzia {2}, {3}":["Záloha: {0} stanic, {1} nastavení, verze {2}, {3}","Backup: {0} stations, {1} settings, version {2}, {3}"],
"Toto nie je záloha Internetového rádia.":["Toto není záloha Internetového rádia.","This is not an Internet radio backup."],
"Nahradiť všetky stanice a nastavenia v rádiu touto zálohou? Rádio sa reštartuje.":["Nahradit všechny stanice a nastavení v rádiu touto zálohou? Rádio se restartuje.","Replace all stations and settings in the radio with this backup? The radio will restart."],
"Nahrávam zálohu…":["Nahrávám zálohu…","Uploading backup…"],"Obnovené: {0} staníc, {1} nastavení. Rádio sa reštartuje…":["Obnoveno: {0} stanic, {1} nastavení. Rádio se restartuje…","Restored: {0} stations, {1} settings. The radio is restarting…"],
"Hotovo – rádio beží so zálohou.":["Hotovo – rádio běží se zálohou.","Done – the radio runs with the backup."],"Zálohu sa nepodarilo nahrať.":["Zálohu se nepodařilo nahrát.","Could not upload the backup."]});
Object.assign(HB,{"bHelp":["Jeden soubor se stanicemi a všemi nastaveními\n      (jazyk, počasí, letadla, displej, plány, oznámení, ISS…). WiFi a hesla v něm nejsou.\n      Hodí se před větší změnou, při výměně desky nebo pro přenos do druhého rádia.","One file with the stations and all settings\n      (language, weather, aircraft, display, schedules, messages, ISS…). WiFi and passwords are not included.\n      Handy before a bigger change, when replacing the board or to copy to a second radio."],
"mBak":["<b>💾 Záloha nastavení</b>\n<ul class=\"mu\">\n<li><b>Stáhnout:</b> záložka Systém → <i>⬇ Stáhnout zálohu</i>. Uloží se soubor <code>radio-zaloha-RRRR-MM-DD.json</code> se stanicemi a všemi nastaveními.</li>\n<li><b>Obnovit:</b> vyber soubor zálohy → <i>⬆ Obnovit ze zálohy</i>. Rádio soubor zkontroluje, nahradí stanice i nastavení a restartuje se.</li>\n<li>WiFi, hesla ani stav aktualizace se nezálohují – rádio zůstane ve stejné síti. Zálohu lze nahrát i do druhého rádia.</li>\n</ul>","<b>💾 Settings backup</b>\n<ul class=\"mu\">\n<li><b>Download:</b> System tab → <i>⬇ Download backup</i>. A file <code>radio-zaloha-YYYY-MM-DD.json</code> with the stations and all settings is saved.</li>\n<li><b>Restore:</b> choose the backup file → <i>⬆ Restore from backup</i>. The radio checks the file, replaces stations and settings and restarts.</li>\n<li>WiFi, passwords and update state are not backed up – the radio stays on the same network. A backup can also be loaded into a second radio.</li>\n</ul>"]});
let BK=null,bkBusy=false;
const bTxt=(h,bad)=>{$('bTxt').innerHTML=bad?'<span style="color:var(--bad)">✖ '+h+'</span>':h;};
$('bDown').onclick=()=>{location.href='/api/backup';};
$('bFile').onchange=async e=>{BK=null;$('bGo').disabled=true;bTxt('');const f=e.target.files[0];if(!f)return;
  try{const txt=await f.text();const j=JSON.parse(txt);if(j.format!=='esp32-internet-radio-backup')throw 0;
    const n=Object.values(j.nvs||{}).reduce((a,o)=>a+Object.keys(o||{}).length,0);
    BK=txt;$('bGo').disabled=bkBusy;bTxt(T('Záloha: {0} staníc, {1} nastavení, verzia {2}, {3}',(j.stations||[]).length,n,esc(j.fw||'?'),esc(j.created||'?')));}
  catch(_){bTxt(T('Toto nie je záloha Internetového rádia.'),true);}};
$('bGo').onclick=async()=>{if(!BK||bkBusy||!confirm(T('Nahradiť všetky stanice a nastavenia v rádiu touto zálohou? Rádio sa reštartuje.')))return;
  bkBusy=true;$('bGo').disabled=true;bTxt(T('Nahrávam zálohu…'));
  try{const r=await fetch('/api/restore',{method:'POST',headers:{'Content-Type':'application/json'},body:BK});
    if(!r.ok)throw new Error(await r.text());const j=await r.json();
    bTxt('<b style="color:var(--ok)">'+T('Obnovené: {0} staníc, {1} nastavení. Rádio sa reštartuje…',j.stations,j.settings)+'</b>');
    otaBusy=true;await new Promise(res=>setTimeout(res,6000));const t0=Date.now();
    while(Date.now()-t0<60000){try{const q=await fetch('/api/state',{cache:'no-store'});if(q.ok){toast(T('Hotovo – rádio beží so zálohou.'));setTimeout(()=>location.reload(),800);return;}}catch(_){}
      await new Promise(res=>setTimeout(res,2000));}
    otaBusy=false;bkBusy=false;bTxt(T('Rádio sa zatiaľ neozvalo. Počkaj chvíľu a obnov stránku (alebo pozri displej).'),true);}
  catch(e){bkBusy=false;$('bGo').disabled=false;bTxt(esc(e.message||T('Zálohu sa nepodarilo nahrať.')),true);}};
// ---------- Pripomienky (v11.11) ----------
Object.assign(D,{"⏰ Pripomienky":["⏰ Připomínky","⏰ Reminders"],"✔ Potvrdiť":["✔ Potvrdit","✔ Confirm"],
"@Na čo pripomenúť… (napr. Vyniesť smeti)":["Na co připomenout… (např. Vynést odpadky)","What to remind… (e.g. Take out the rubbish)"],
"Pridať pripomienku":["Přidat připomínku","Add reminder"],"nepotvrdenú zopakovať":["nepotvrzenou zopakovat","repeat if not confirmed"],
"nie":["ne","no"],"po 2 min":["po 2 min","after 2 min"],"po 5 min":["po 5 min","after 5 min"],"po 10 min":["po 10 min","after 10 min"],
"po 15 min":["po 15 min","after 15 min"],"po 30 min":["po 30 min","after 30 min"],"aj v noci so zvukom":["i v noci se zvukem","sound also at night"],
"Zatiaľ žiadna pripomienka.":["Zatím žádná připomínka.","No reminders yet."],"Pripomienka pridaná":["Připomínka přidána","Reminder added"],
"Pripomienka zmazaná":["Připomínka smazána","Reminder deleted"],"Napíš text pripomienky.":["Napiš text připomínky.","Type the reminder text."],
"Pripomienka potvrdená":["Připomínka potvrzena","Reminder confirmed"],
"🔔 Čaká na potvrdenie ({0}): „{1}“":["🔔 Čeká na potvrzení ({0}): „{1}“","🔔 Waiting for confirmation ({0}): “{1}”"],
"ešte {0}× zopakuje":["ještě {0}× zopakuje","{0} more repeats"]});
Object.assign(HB,{"rHelp":["V nastavený čas zazní gong, rádio přečte připomínku\n      a ukáže ji velkým písmem na displeji – i když je vypnuté nebo uspané. <b>Klik</b> na knoflík (nebo ✔ Potvrdit zde) ji potvrdí,\n      jinak se po nastavené době zopakuje. V nočním režimu jen svítí na displeji, bez zvuku.\n      Jednorázová se po připomenutí sama smaže. Hlasitost a gong jsou jako u oznámení (níže).",
"At the set time the chime plays, the radio reads the reminder aloud\n      and shows it in large letters on the display – even when it is off or asleep. <b>Click</b> the knob (or ✔ Confirm here) to confirm it,\n      otherwise it repeats after the set time. In night mode it only lights up on the display, without sound.\n      A one-time reminder deletes itself afterwards. Volume and chime are the same as for messages (below)."],
"mRem":["<b>⏰ Připomínky</b>\n<p>V záložce <i>Oznámení</i> → <i>Připomínky</i> napiš text (např. „Vynést odpadky“), vyber <b>jednorázově</b> (datum a čas)\nnebo <b>opakovaně</b> (dny v týdnu a čas) a klikni <i>Přidat připomínku</i>. Smažeš ji 🗑.</p>\n<ul class=\"mu\">\n<li>V ten čas zazní gong, rádio řekne „Připomínka: …“ a text ukáže velkým písmem – i když je vypnuté nebo uspané.</li>\n<li><b>Klik</b> nebo otočení knoflíku připomínku <b>potvrdí</b>, <b>dvojklik</b> ji zopakuje. Potvrdit lze i na webu ✔ Potvrdit.</li>\n<li>Nepotvrzená se zopakuje (výchozí za 5 min, nejvýš 3×), pak zůstane na displeji bez zvuku.</li>\n<li>V <b>nočním režimu</b> jen svítí na displeji bez zvuku (lze změnit: „i v noci se zvukem“).</li>\n<li>Pokud bylo rádio v ten čas odpojené ze sítě déle než 15 min, jednorázová připomínka propadne.</li>\n</ul>",
"<b>⏰ Reminders</b>\n<p>In the <i>Message</i> tab → <i>Reminders</i> type the text (e.g. “Take out the rubbish”), choose <b>once</b> (date and time)\nor <b>repeating</b> (weekdays and time) and click <i>Add reminder</i>. Delete it with 🗑.</p>\n<ul class=\"mu\">\n<li>At that time the chime plays, the radio says “Reminder: …” and shows the text in large letters – even when it is off or asleep.</li>\n<li>A <b>click</b> or turn of the knob <b>confirms</b> it, a <b>double-click</b> repeats it. You can also confirm it on the web with ✔ Confirm.</li>\n<li>If not confirmed it repeats (by default after 5 min, up to 3×), then stays on the display without sound.</li>\n<li>In <b>night mode</b> it only lights up on the display, without sound (can be changed: “sound also at night”).</li>\n<li>If the radio was unplugged for more than 15 min at that time, a one-time reminder is skipped.</li>\n</ul>"]});
let R=null,rLang='';
function rMask(){let m=0;document.querySelectorAll('#rDays input').forEach(c=>{if(c.checked)m|=+c.dataset.d;});return m;}
function selVal(e,v){v=String(v);if(document.activeElement===e)return;if(![...e.options].some(o=>o.value===v)){const o=document.createElement('option');o.value=v;o.textContent=v;e.add(o);}e.value=v;}
function renderRem(){
  if(!R)return;
  const L=R.list||[];
  $('rCnt').textContent=L.length?'('+L.length+')':'';
  $('rList').innerHTML=L.length?L.map(it=>`<li><div class="nm"><b>${it.med?'💊 ':''}${esc(whenTxt(it))} – ${esc(it.text)}</b>
    <small>${it.once?T('jednorazovo'):T('opakovane')}${!it.once&&it.next?' · '+T('najbližšie {0}',(+it.next.slice(8,10))+'. '+(+it.next.slice(5,7))+'. '+it.next.slice(11,16)):''}</small></div>
    <button class="sm" data-id="${it.id}">🗑</button></li>`).join(''):'<li class="dim">'+T('Zatiaľ žiadna pripomienka.')+'</li>';
  const a=R.active;$('rAct').classList.toggle('hide',!a);
  if(a)$('rActTxt').innerHTML=T('🔔 Čaká na potvrdenie ({0}): „{1}“',hm(a.at),esc(a.text))+(a.left?' <span class="dim">'+T('ešte {0}× zopakuje',a.left)+'</span>':'');
  selVal($('rRep'),R.rep);selVal($('rCntSel'),R.cnt);$('rNight').checked=R.night;
  if(rLang!==LANG){rLang=LANG;const old=rMask();
    $('rDays').innerHTML=DAYS().map((n,i)=>`<label><input type="checkbox" data-d="${1<<i}"${old&(1<<i)?' checked':''}> ${n}</label>`).join('');}
  if(!$('rDate').value)$('rDate').value=ymd(new Date());
  if(!$('rTime').value){const d=new Date(Date.now()+3600e3);$('rTime').value=String(d.getHours()).padStart(2,'0')+':00';}
}
async function remRefresh(){try{R=await api('/api/rem',null,'GET');renderRem();seRenderMeds();}catch(e){}}
async function remAct(path,p,msg){try{R=await api(path,p);renderRem();seRenderMeds();if(msg)toast(msg);return true;}catch(e){toast(e.message||T('Chyba'),true);return false;}}
$('rOnce').onchange=e=>{const o=e.target.value==='1';$('rDate').classList.toggle('hide',!o);$('rDays').classList.toggle('hide',o);};
$('rList').onclick=e=>{const b=e.target.closest('button');if(b)remAct('/api/rem/del',{id:b.dataset.id},T('Pripomienka zmazaná'));};
$('rAdd').onclick=async()=>{const once=$('rOnce').value,text=$('rText').value.trim();
  if(!text)return toast(T('Napíš text pripomienky.'),true);
  if(once==='0'&&!rMask())return toast(T('Vyber aspoň jeden deň.'),true);
  if(await remAct('/api/rem/add',{text,once,date:$('rDate').value,time:$('rTime').value,days:rMask()},T('Pripomienka pridaná')))$('rText').value='';};
$('rText').onkeydown=e=>{if(e.key==='Enter'){e.preventDefault();$('rAdd').click();}};
$('rAck').onclick=async()=>{await remAct('/api/rem/ack',{},T('Pripomienka potvrdená'));setTimeout(remRefresh,1500);};
$('rRep').onchange=e=>remAct('/api/rem/set',{rep:e.target.value},T('Uložené'));
$('rCntSel').onchange=e=>remAct('/api/rem/set',{cnt:e.target.value},T('Uložené'));
$('rNight').onchange=e=>remAct('/api/rem/set',{night:e.target.checked?1:0},T('Uložené'));
// ---------- Štatistiky počúvania (v11.12) ----------
Object.assign(D,{"📊 Štatistiky":["📊 Statistiky","📊 Stats"],"📊 Štatistiky počúvania":["📊 Statistiky poslechu","📊 Listening stats"],
"spolu":["celkem","total"],"dnes":["dnes","today"],"posledných 7 dní":["posledních 7 dní","last 7 days"],"priemer na deň":["průměr za den","daily average"],
"🏆 Najpočúvanejšie stanice":["🏆 Nejposlouchanější stanice","🏆 Most played stations"],"📅 Posledných 30 dní":["📅 Posledních 30 dní","📅 Last 30 days"],
"🕒 Kedy počúvaš":["🕒 Kdy posloucháš","🕒 When you listen"],"podľa hodiny dňa":["podle hodiny dne","by hour of day"],"podľa dňa v týždni":["podle dne v týdnu","by day of week"],
"🗑 Vynulovať štatistiky":["🗑 Vynulovat statistiky","🗑 Reset stats"],"Vynulovať všetky štatistiky počúvania? Nedá sa to vrátiť.":["Vynulovat všechny statistiky poslechu? Nejde to vrátit.","Reset all listening stats? This cannot be undone."],
"Štatistiky vynulované":["Statistiky vynulovány","Stats reset"],"Zatiaľ nič – pusti si stanicu.":["Zatím nic – pusť si stanici.","Nothing yet – play a station."],
"Počíta sa od {0}.":["Počítá se od {0}.","Counting since {0}."],"{0}× spustená":["{0}× spuštěna","played {0}×"],"naposledy {0}":["naposledy {0}","last {0}"],
"práve hrá":["právě hraje","playing now"],"(zmazaná)":["(smazaná)","(deleted)"]});
Object.assign(HB,{"stHelp":["Počítá se jen čas, kdy stanice opravdu hraje (ne když je rádio\n      vypnuté, zastavené, uspané nebo se stanice nemůže připojit). Rádio si údaje ukládá každých 10 minut\n      a při zastavení – po výpadku proudu může chybět nejvýš posledních 10 minut. Statistiky jsou i v záloze nastavení.",
"Only the time a station is really playing counts (not when the radio is\n      off, stopped, asleep or the station cannot connect). The radio saves the data every 10 minutes\n      and when stopped – after a power cut at most the last 10 minutes may be missing. The stats are also in the settings backup."]});
Object.assign(HB,{"mQr":["<b>📱 QR kód webu</b>\n<p>Podrž knoflík → menu → <i>QR kód webu</i>. Na displeji se ukáže QR kód s adresou této stránky –\nnaskenuj ho fotoaparátem mobilu (mobil musí být ve stejné WiFi). <b>Otočení</b> přepíná mezi IP adresou\na <code>radio.local</code> (IP funguje všude, radio.local ne na každém Androidu), <b>klik</b> = zpět. Sám se zavře po 3 min.</p>\n<ul class=\"mu\">\n<li>Když rádio nastavuje WiFi (síť <code>Radio-Setup</code>), na displeji je QR kód pro připojení k ní – stačí ho naskenovat.</li>\n<li>Po nastavení nové WiFi rádio samo ukáže QR kód webu.</li>\n</ul>",
"<b>📱 Web QR code</b>\n<p>Hold the knob → menu → <i>Web QR code</i>. The display shows a QR code with the address of this page –\nscan it with your phone camera (the phone must be on the same WiFi). <b>Turning</b> switches between the IP address\nand <code>radio.local</code> (the IP works everywhere, radio.local not on every Android), <b>click</b> = back. It closes itself after 3 min.</p>\n<ul class=\"mu\">\n<li>While the radio sets up WiFi (network <code>Radio-Setup</code>), the display shows a QR code to join it – just scan it.</li>\n<li>After a new WiFi is set up, the radio shows the web QR code by itself.</li>\n</ul>"],
"mStat":["<b>📊 Statistiky poslechu</b>\n<p>Záložka <i>Statistiky</i>: kolik hodin jsi poslouchal celkem, dnes a za poslední týden, pořadí stanic, graf za posledních 30 dní\na kdy posloucháš (hodina dne, den v týdnu). Počítá se jen čas, kdy stanice opravdu hraje. Údaje se ukládají každých 10 minut\n(šetří to paměť), jsou i v záloze nastavení a vynuluješ je tlačítkem 🗑 Vynulovat statistiky.</p>",
"<b>📊 Listening stats</b>\n<p>The <i>Stats</i> tab: how many hours you listened in total, today and in the last week, the station ranking, a chart of the last 30 days\nand when you listen (hour of day, day of week). Only the time a station really plays counts. The data is saved every 10 minutes\n(it spares the flash), is included in the settings backup and you reset it with 🗑 Reset stats.</p>"]});
let ST=null;
function dur(s){s=Math.round(s/60);const h=Math.floor(s/60),m=s%60;return h?(m?`${h} h ${m} min`:`${h} h`):`${m} min`;}
function ymdKey(d){return d.getFullYear()*10000+(d.getMonth()+1)*100+d.getDate();}
function bars(id,vals,cls,tips){const mx=Math.max(1,...vals);
  $(id).innerHTML=vals.map((v,i)=>`<div class="${v?cls(i):'z'}" style="height:${v?Math.max(2,Math.round(v/mx*100)):1}%" title="${esc(tips(i,v))}"></div>`).join('');}
function renderStats(){
  if(!ST)return;
  const now=ST.now?new Date(ST.now*1000):new Date(),dm=new Map((ST.days||[]).map(d=>[d[0],d[1]]));
  const days=[];for(let i=29;i>=0;i--){const d=new Date(now);d.setDate(d.getDate()-i);days.push(d);}
  const vals=days.map(d=>dm.get(ymdKey(d))||0),week=vals.slice(-7).reduce((a,b)=>a+b,0);
  $('stTot').textContent=dur(ST.total);$('stToday').textContent=dur(vals[29]);$('stWeek').textContent=dur(week);
  let nd=1;if(ST.since)nd=Math.max(1,Math.ceil((now-new Date(ST.since*1000))/864e5));
  $('stAvg').textContent=dur(ST.total/nd);
  $('stSince').textContent=ST.since?T('Počíta sa od {0}.',new Date(ST.since*1000).toLocaleDateString(LANG)):'';
  const L=(ST.st||[]).filter(e=>e.s>0).sort((a,b)=>b.s-a.s),mx=L.length?L[0].s:1,urls=new Set((S.stations||[]).map(x=>x.url));
  $('stList').innerHTML=L.length?L.map((e,i)=>`<li${e.u===ST.cur?' class="cur"':''}><div class="nm"><b>${i+1}. ${esc(e.n||e.u)}${urls.size&&!urls.has(e.u)?' <span class="dim">'+T('(zmazaná)')+'</span>':''}</b>
    <small>${dur(e.s)} · ${Math.round(e.s/Math.max(1,ST.total)*100)} % · ${T('{0}× spustená',e.p)}${e.u===ST.cur?' · '+T('práve hrá'):e.l?' · '+T('naposledy {0}',new Date(e.l*1000).toLocaleDateString(LANG)):''}</small>
    <div class="sbar"><i style="width:${Math.round(e.s/mx*100)}%"></i></div></div></li>`).join(''):'<li class="dim">'+T('Zatiaľ nič – pusti si stanicu.')+'</li>';
  bars('stDays',vals,i=>{const w=days[i].getDay();return w===0||w===6?'we':'';},(i,v)=>days[i].toLocaleDateString(LANG)+': '+dur(v));
  $('stDaysAx').innerHTML=days.map((d,i)=>`<span>${(29-i)%7===0?d.getDate()+'.'+(d.getMonth()+1)+'.':''}</span>`).join('');
  const H=ST.h||[];bars('stHours',H,()=>'',(i,v)=>i+':00–'+(i+1)+':00: '+dur(v));
  $('stHoursAx').innerHTML=H.map((_,i)=>`<span>${i%3===0?i:''}</span>`).join('');
  const W=ST.wd||[];bars('stWd',W,i=>i>=5?'we':'',(i,v)=>DAYS()[i]+': '+dur(v));
  $('stWdAx').innerHTML=DAYS().map(n=>`<span>${n}</span>`).join('');
}
async function statRefresh(){try{ST=await api('/api/stats',null,'GET');renderStats();}catch(e){}}
$('stReset').onclick=async()=>{if(!confirm(T('Vynulovať všetky štatistiky počúvania? Nedá sa to vrátiť.')))return;
  try{ST=await api('/api/stats/reset',{});renderStats();toast(T('Štatistiky vynulované'));}catch(e){toast(e.message||T('Chyba'),true);}};
// ---------- Režim pre seniorov (v11.14) ----------
Object.assign(D,{"👵 Senior":["👵 Senior","👵 Senior"],"👵 Režim pre seniorov":["👵 Režim pro seniory","👵 Senior mode"],
"💊 Lieky":["💊 Léky","💊 Medicine"],"🗣️ Hovoriace hodiny":["🗣️ Mluvící hodiny","🗣️ Talking clock"],
"🔠 Veľké písmo a kontrast":["🔠 Velké písmo a kontrast","🔠 Large text and contrast"],"🎛️ Jednoduchý režim":["🎛️ Jednoduchý režim","🎛️ Simple mode"],
"🔉 Minimálna hlasitosť":["🔉 Minimální hlasitost","🔉 Minimum volume"],"📅 Rodinný kalendár":["📅 Rodinný kalendář","📅 Family calendar"],
"🌙 Nočné svetlo":["🌙 Noční světlo","🌙 Night light"],"@Ktoré lieky… (napr. Ranné lieky – 1 tableta)":["Které léky… (např. Ranní léky – 1 tableta)","Which medicine… (e.g. Morning pills – 1 tablet)"],
"💊 Pridať liek":["💊 Přidat lék","💊 Add medicine"],"Záznam":["Záznam","Log"],"✔ vzal(a) si · ✖ nepotvrdené":["✔ vzal(a) si · ✖ nepotvrzeno","✔ taken · ✖ not confirmed"],
"🗑 Vymazať záznam":["🗑 Smazat záznam","🗑 Clear log"],"povedať aj dátum, počasie a meniny":["říct i datum, počasí a svátek","also say the date, weather and name day"],
"každú celú hodinu povedať čas":["každou celou hodinu říct čas","say the time every full hour"],"od":["od","from"],"do":["do","to"],
"▶ Vyskúšať":["▶ Vyzkoušet","▶ Try it"],"len prvých":["jen prvních","only the first"],"staníc zo zoznamu":["stanic ze seznamu","stations of the list"],
"gombíkom nie tichšie ako":["knoflíkem ne tišeji než","not quieter than"],"ďalším otočením doľava sa dá rádio vypnúť":["dalším otočením doleva lze rádio vypnout","turning further left turns the radio off"],
"deň vopred o 18:00":["den předem v 18:00","the day before at 18:00"],"v deň udalosti":["v den události","on the day"],"15 min pred":["15 min před","15 min before"],
"30 min pred":["30 min před","30 min before"],"hodinu pred":["hodinu před","1 hour before"],"2 hodiny pred":["2 hodiny před","2 hours before"],"3 hodiny pred":["3 hodiny před","3 hours before"],
"celodenné (narodeniny) v deň o":["celodenní (narozeniny) v den v","all-day (birthdays) on the day at"],"🔄 Načítať teraz":["🔄 Načíst teď","🔄 Load now"],
"farba":["barva","colour"],"jas":["jas","brightness"],"jantárová":["jantarová","amber"],"červená":["červená","red"],"teplá biela":["teplá bílá","warm white"],
"👁 Ukázať 20 s":["👁 Ukázat 20 s","👁 Show 20 s"],"Zatiaľ žiadny liek.":["Zatím žádný lék.","No medicine yet."],"Zatiaľ prázdny.":["Zatím prázdný.","Empty so far."],
"Napíš, ktoré lieky.":["Napiš, které léky.","Type which medicine."],"Liek pridaný":["Lék přidán","Medicine added"],"Liek zmazaný":["Lék smazán","Medicine deleted"],
"Vymazať záznam o liekoch?":["Smazat záznam o lécích?","Clear the medicine log?"],"Rádio hovorí…":["Rádio mluví…","The radio is speaking…"],
"✔ {0}":["✔ {0}","✔ {0}"],"vzal(a) si o {0}":["vzal(a) si v {0}","taken at {0}"],"✖ nepotvrdené":["✖ nepotvrzeno","✖ not confirmed"],
"Načítavam kalendár…":["Načítám kalendář…","Loading the calendar…"],"✔ Načítané {0} ({1} udalostí v kalendári)":["✔ Načteno {0} ({1} událostí v kalendáři)","✔ Loaded {0} ({1} events in the calendar)"],
"⚠️ Chyba: {0}":["⚠️ Chyba: {0}","⚠️ Error: {0}"],"Zadaj adresu kalendára.":["Zadej adresu kalendáře.","Enter the calendar address."],
"V najbližších dňoch nič.":["V nejbližších dnech nic.","Nothing in the next days."],"celý deň":["celý den","all day"],"Kalendár uložený":["Kalendář uložen","Calendar saved"]});
Object.assign(HB,{"seIntro":["Každou funkci zapneš zvlášť – co je vypnuté, rádio dělá jako dosud.\n      Nic z toho neposílá zprávy ven z domu. Nastavení jsou i v záloze nastavení.","Turn each feature on separately – whatever is off works as before.\n      Nothing here sends messages outside the home. The settings are included in the backup."],
"sePillsH":["V nastavený čas zazní gong, rádio řekne „Čas na léky: …“ a na displeji je velkým písmem <b>LÉKY</b>. <b>Klik</b> na knoflík = „Vzal jsem si“ – zapíše se čas. Nepotvrzené se zopakuje jako ostatní připomínky (záložka Oznámení), a pokud ani pak nikdo nepotvrdí, v záznamu je ✖. Léky se ukazují i mezi připomínkami se značkou 💊.",
"At the set time the chime plays, the radio says “Time for your medicine: …” and the display shows <b>MEDICINE</b> in large letters. A <b>click</b> on the knob = “Taken” – the time is logged. If not confirmed it repeats like other reminders (Message tab), and if still nobody confirms, the log shows ✖. Medicine also appears among the reminders marked 💊."],
"seTalkH":["<b>Dvojklik</b> na knoflík (na obrazovce Právě hraje, i na zhasnutém nebo nočním displeji) nahlas řekne čas, např. „Je 10 hodin 25 minut. Dnes je sobota 5. prosince. Venku 3 stupně, zataženo.“ I v menu (podržet knoflík) → <i>Řekni čas</i>. Počasí je pak na displeji jen po nečinnosti. Každou hodinu mluví jen mimo noční režim.",
"A <b>double-click</b> on the knob (on the Now playing screen, also on a dark or night display) says the time aloud, e.g. “It is 10:25. Today is Saturday, December 5. Outside 3 degrees, overcast.” Also in the menu (hold the knob) → <i>Say the time</i>. The weather screen then only appears after idle time. The hourly time is only spoken outside night mode."],
"seBigH":["Obrazovka Právě hraje: velké hodiny, datum a teplota, název stanice velkým žlutým písmem, stav a silný pruh hlasitosti. Bez názvu skladby a drobností.","Now playing screen: large clock, date and temperature, station name in large yellow letters, state and a thick volume bar. No song title or small details."],
"seSimpleH":["<b>Klik</b> = další stanice (dokola jen prvních N z Moje stanice – pořadí změníš v Upravit pořadí), <b>otáčení</b> = hlasitost. Menu (podržet) je kratší: řekni čas, stop, vypnout, uspat za 30 / 60 min.","<b>Click</b> = next station (cycling through the first N of My stations – change the order in Edit order), <b>turning</b> = volume. The menu (hold) is shorter: say the time, stop, turn off, sleep in 30 / 60 min."],
"seMinH":["Aby rádio omylem neztichlo úplně. Když vypnutí knoflíkem zakážeš, vypne se jen přes menu (podržet knoflík) nebo zde na webu.","So the radio can't go completely silent by mistake. If you disable turning off with the knob, it turns off only via the menu (hold the knob) or here on the web."],
"seCalH":["Rodina zapisuje lékaře, narozeniny a návštěvy do společného kalendáře a rádio je připomene (gong + hlas + displej, klik = zavřít). <b>Google Kalendář:</b> na počítači otevři calendar.google.com → u kalendáře ⋮ → <i>Nastavení a sdílení</i> → dole <i>Tajná adresa ve formátu iCal</i> → zkopíruj ji sem. Funguje i jiný kalendář s adresou .ics (iCloud, Outlook). Adresu nikomu nedávej – kdo ji má, vidí kalendář. Rádio kalendář načte každých 30 minut. V nočním režimu jen svítí na displeji.",
"The family writes doctor visits, birthdays and visits into a shared calendar and the radio reminds of them (chime + voice + display, click = close). <b>Google Calendar:</b> on a computer open calendar.google.com → next to the calendar ⋮ → <i>Settings and sharing</i> → at the bottom <i>Secret address in iCal format</i> → copy it here. Other calendars with an .ics address work too (iCloud, Outlook). Don't share the address – whoever has it can see the calendar. The radio loads the calendar every 30 minutes. In night mode it only lights up on the display."],
"seNlH":["V nočním režimu (Moje stanice → Displej) svítí celý displej slabým teplým světlem s velkými hodinami – ve tmě ukáže cestu, ale neoslní. Dotyk knoflíku rozsvítí displej naplno.","In night mode (My stations → Display) the whole display glows with a faint warm light and a large clock – it lights the way in the dark without dazzling. Touching the knob turns the display fully on."]});
Object.assign(HB,{"mSen":["<b>👵 Režim pro seniory</b>\n<p>Záložka <i>Senior</i>: každou funkci zapneš zvlášť, vypnuté funguje jako dosud.</p>\n<ul class=\"mu\">\n<li><b>Léky:</b> připomínka „Čas na léky“, na displeji LÉKY; <b>klik</b> = vzal jsem si (zapíše se do záznamu).</li>\n<li><b>Mluvící hodiny:</b> <b>dvojklik</b> řekne čas, datum, počasí a svátek (i v noci na zhasnutém displeji); volitelně každou hodinu.</li>\n<li><b>Velké písmo:</b> obrazovka Právě hraje s velkými hodinami a stanicí. <b>Jednoduchý režim:</b> klik = další stanice.</li>\n<li><b>Minimální hlasitost:</b> knoflíkem nelze ztlumit úplně. <b>Noční světlo:</b> v noci slabé teplé světlo s hodinami.</li>\n<li><b>Rodinný kalendář:</b> tajná adresa iCal (Google Kalendář) – lékař, narozeniny den předem a v den události.</li>\n</ul>",
"<b>👵 Senior mode</b>\n<p>The <i>Senior</i> tab: turn each feature on separately, whatever is off works as before.</p>\n<ul class=\"mu\">\n<li><b>Medicine:</b> a “Time for your medicine” reminder, MEDICINE on the display; <b>click</b> = taken (logged).</li>\n<li><b>Talking clock:</b> a <b>double-click</b> says the time, date, weather and name day (also at night on a dark display); optionally every hour.</li>\n<li><b>Large text:</b> Now playing with a large clock and station. <b>Simple mode:</b> click = next station.</li>\n<li><b>Minimum volume:</b> the knob can't make it completely silent. <b>Night light:</b> a faint warm light with a clock at night.</li>\n<li><b>Family calendar:</b> secret iCal address (Google Calendar) – doctor, birthdays the day before and on the day.</li>\n</ul>"]});
let SE=null,seLang='',seUrlDirty=false;
const SE_BOOL=[['sePills','pills'],['seTalk','talk'],['seTalkW','talkW'],['seHourly','hourly'],['seBig','big'],['seSimple','simple'],
  ['seMinOn','minVolOn'],['seKnobOff','knobOff'],['seCal','cal'],['seCalEve','calEve'],['seNl','nl']];
function seFill(id,from,to,suf){const e=$(id);if(e.options.length)return;for(let i=from;i<=to;i++){const o=document.createElement('option');o.value=i;o.textContent=i+(suf||'');e.add(o);}}
function seRenderMeds(){
  if(!R)return;
  const L=(R.list||[]).filter(x=>x.med);
  $('seMedList').innerHTML=L.length?L.map(it=>`<li><div class="nm"><b>💊 ${esc(whenTxt(it))} – ${esc(it.text)}</b></div>
    <button class="sm" data-id="${it.id}">🗑</button></li>`).join(''):'<li class="dim">'+T('Zatiaľ žiadny liek.')+'</li>';
}
function seRender(){
  if(!SE)return;const s=SE.set;
  seFill('seHFrom',0,23,':00');seFill('seHTo',0,23,':00');seFill('seSimpleN',1,10);seFill('seMinVol',1,10);
  SE_BOOL.forEach(([id,k])=>{if(document.activeElement!==$(id))$(id).checked=!!s[k];});
  [['sePillsD','pills'],['seTalkD','talk'],['seSimpleD','simple'],['seMinOnD','minVolOn'],['seCalD','cal'],['seNlD','nl']].forEach(([id,k])=>$(id).classList.toggle('hide',!s[k]));
  selVal($('seHFrom'),s.hFrom);selVal($('seHTo'),s.hTo);selVal($('seSimpleN'),s.simpleN);selVal($('seMinVol'),s.minVol);
  selVal($('seNlColor'),s.nlColor);selVal($('seNlBri'),s.nlBri);selVal($('seCalBefore'),s.calBefore);
  if(document.activeElement!==$('seCalDay'))$('seCalDay').value=hhmm(s.calDay).padStart(5,'0');
  if(document.activeElement!==$('seCalUrl')&&!seUrlDirty)$('seCalUrl').value=s.calUrl||'';
  if(seLang!==LANG){seLang=LANG;const old=seMask()||127;
    $('seMedDays').innerHTML=DAYS().map((n,i)=>`<label><input type="checkbox" data-d="${1<<i}"${old&(1<<i)?' checked':''}> ${n}</label>`).join('');}
  if(!$('seMedTime').value)$('seMedTime').value='08:00';
  const M=SE.meds||[];
  $('seMedLog').innerHTML=M.length?M.slice(0,20).map(m=>`<li><div class="nm"><b>${m.ack?'✔':'✖'} ${dmy(m.at)} ${hm(m.at)} – ${esc(m.text)}</b>
    <small>${m.ack?T('vzal(a) si o {0}',hm(m.ack)):T('✖ nepotvrdené')}</small></div></li>`).join(''):'<li class="dim">'+T('Zatiaľ prázdny.')+'</li>';
  const c=SE.calInfo||{};let st='';
  if(c.busy)st='🔄 '+T('Načítavam kalendár…');
  else if(c.err)st='<span class="warn">'+T('⚠️ Chyba: {0}',esc(c.err))+'</span>';
  else if(c.ok)st='<span style="color:var(--ok)">'+T('✔ Načítané {0} ({1} udalostí v kalendári)',dmy(c.ok)+' '+hm(c.ok),c.total)+'</span>';
  $('seCalSt').innerHTML=s.calUrl?st:'';
  const E=c.ev||[];
  $('seCalList').innerHTML=c.ok?(E.length?E.map(e=>`<li><div class="nm"><b>${dmy(e.at)} ${e.all?T('celý deň'):hm(e.at)} – ${esc(e.t)}</b></div></li>`).join(''):'<li class="dim">'+T('V najbližších dňoch nič.')+'</li>'):'';
}
function seMask(){let m=0;document.querySelectorAll('#seMedDays input').forEach(c=>{if(c.checked)m|=+c.dataset.d;});return m;}
async function seRefresh(){try{SE=await api('/api/senior',null,'GET');seRender();}catch(e){}}
async function seSet(p,msg){try{SE=await api('/api/senior/set',p);seRender();toast(msg||T('Uložené'));}catch(e){toast(e.message||T('Chyba'),true);seRefresh();}}
SE_BOOL.forEach(([id,k])=>$(id).onchange=e=>seSet({[k]:e.target.checked?1:0}));
[['seHFrom','hFrom'],['seHTo','hTo'],['seSimpleN','simpleN'],['seMinVol','minVol'],['seNlColor','nlColor'],['seNlBri','nlBri'],['seCalBefore','calBefore']]
  .forEach(([id,k])=>$(id).onchange=e=>seSet({[k]:e.target.value}));
$('seCalDay').onchange=e=>{const [h,m]=e.target.value.split(':').map(Number);if(!isNaN(h))seSet({calDay:h*60+(m||0)});};
$('seCalUrl').oninput=()=>{seUrlDirty=true;};
$('seCalSave').onclick=async()=>{const u=$('seCalUrl').value.trim();if(!u&&SE&&SE.set.cal)return toast(T('Zadaj adresu kalendára.'),true);
  seUrlDirty=false;await seSet({calUrl:u},T('Kalendár uložený'));setTimeout(seRefresh,4000);};
$('seCalRef').onclick=async()=>{try{SE=await api('/api/senior/cal/refresh',{});seRender();setTimeout(seRefresh,4000);}catch(e){}};
$('seSay').onclick=async()=>{try{SE=await api('/api/senior/say',{});toast('🔊 '+T('Rádio hovorí…'));}catch(e){toast(e.message||T('Chyba'),true);}};
$('seNlTry').onclick=()=>api('/api/display/show',{w:9}).then(()=>toast('🌙')).catch(()=>{});
$('seMedClear').onclick=async()=>{if(!confirm(T('Vymazať záznam o liekoch?')))return;try{SE=await api('/api/senior/meds/clear',{});seRender();}catch(e){}};
$('seMedList').onclick=e=>{const b=e.target.closest('button');if(b)remAct('/api/rem/del',{id:b.dataset.id},T('Liek zmazaný'));};
$('seMedAdd').onclick=async()=>{const text=$('seMedText').value.trim();
  if(!text)return toast(T('Napíš, ktoré lieky.'),true);
  if(!seMask())return toast(T('Vyber aspoň jeden deň.'),true);
  if(await remAct('/api/rem/add',{text,once:0,time:$('seMedTime').value,days:seMask(),med:1},T('Liek pridaný')))$('seMedText').value='';};
$('seMedText').onkeydown=e=>{if(e.key==='Enter'){e.preventDefault();$('seMedAdd').click();}};
// ---------- Katalóg na rádiu: žánre a krajiny v menu (v11.13) ----------
Object.assign(D,{"🌍 Katalóg na rádiu":["🌍 Katalog na rádiu","🌍 Catalogue on the radio"],"Žánre":["Žánry","Genres"],"Krajiny":["Země","Countries"],
"@žáner po anglicky (napr. salsa)":["žánr anglicky (např. salsa)","genre (e.g. salsa)"],"+ Pridať žáner":["+ Přidat žánr","+ Add genre"],
"+ Pridať krajinu":["+ Přidat zemi","+ Add country"],"Predvolené žánre a krajiny":["Výchozí žánry a země","Default genres and countries"],
"Obnoviť predvolené žánre a krajiny?":["Obnovit výchozí žánry a země?","Restore the default genres and countries?"],
"Už je v zozname":["Už je v seznamu","Already in the list"],"Posledná chyba na rádiu: {0}":["Poslední chyba na rádiu: {0}","Last error on the radio: {0}"],"Najviac {0} položiek":["Nejvýše {0} položek","At most {0} items"],
"– vyber krajinu –":["– vyber zemi –","– choose a country –"],"Havaj (USA)":["Havaj (USA)","Hawaii (USA)"],"odobrať":["odebrat","remove"],"posunúť vyššie":["posunout výš","move up"],
" (skúška z katalógu)":[" (zkouška z katalogu)"," (trying from catalogue)"],"(skúška z katalógu)":["(zkouška z katalogu)","(trying from catalogue)"]});
Object.assign(HB,{"ceHelp":["Na rádiu: podrž knoflík → menu → <i>Katalog stanic</i> → Žánry / Země.\n      Tady nastavíš, co v těch seznamech bude. ✕ = odebrat, ◀ = posunout výš. Změny se hned uloží do rádia.",
"On the radio: hold the knob → menu → <i>Station catalogue</i> → Genres / Countries.\n      Here you choose what those lists contain. ✕ = remove, ◀ = move up. Changes are saved to the radio right away."],
"mCat":["<b>🌍 Katalog na rádiu</b>\n<p>Podrž knoflík → menu → <i>Katalog stanic</i> → <i>Žánry</i> nebo <i>Země</i> → vyber např. Jazz nebo Brazílie.\nRádio stáhne nejoblíbenější stanice z <a href=\"https://www.radio-browser.info\" target=\"_blank\" rel=\"noopener\" style=\"color:var(--acc)\">radio-browser.info</a>\n(stejný katalog jako na této stránce). <b>Klik</b> na stanici = vyzkoušet – hraje, ale do tvých stanic se neuloží.\nBěhem zkoušky <b>podrž</b> knoflík = uložit do Mých stanic, <b>klik</b> = zpět do seznamu a zkusit další.\nV seznamech <b>podržení</b> = o krok zpět. Které žánry a země jsou v menu, nastavíš v záložce Katalog.</p>",
"<b>🌍 Catalogue on the radio</b>\n<p>Hold the knob → menu → <i>Station catalogue</i> → <i>Genres</i> or <i>Countries</i> → pick e.g. Jazz or Brazil.\nThe radio downloads the most popular stations from <a href=\"https://www.radio-browser.info\" target=\"_blank\" rel=\"noopener\" style=\"color:var(--acc)\">radio-browser.info</a>\n(the same catalogue as on this page). <b>Click</b> a station = try it – it plays but is not saved to your stations.\nWhile trying, <b>hold</b> the knob = save to My stations, <b>click</b> = back to the list to try another.\nIn the lists <b>holding</b> = one step back. Which genres and countries are in the menu is set in the Catalogue tab.</p>"]});
let CE=null,ceCountries=null;
const CE_MAX=48,CE_TAGS=['rock','pop','jazz','classical','news','oldies','60s','70s','80s','90s','blues','chillout','lounge','electronic','dance','country','reggae','latin','folk','soul','funk','ambient','metal','christmas','hits','talk','disco','salsa','afrobeat','bollywood','kpop','jpop','hip-hop','instrumental','world','children','smooth jazz','house','techno','trance','punk','gospel','schlager','chanson','flamenco','tango','bossa nova','samba','cumbia','reggaeton','celtic','balkan','arabic','classic rock','indie'];
function regionName(cc){try{return new Intl.DisplayNames([LANG==='cs'?'cs':LANG],{type:'region'}).of(cc)||cc;}catch(e){return cc;}}
function ceChips(list,id,key){
  $(id).innerHTML=list.map((x,i)=>`<span class="chip">${esc(x.l||x.v)}${i?`<button data-k="${key}" data-i="${i}" data-a="up" title="${T('posunúť vyššie')}">◀</button>`:''}<button data-k="${key}" data-i="${i}" data-a="del" title="${T('odobrať')}">✕</button></span>`).join('');
}
function renderCE(){
  if(!CE)return;
  ceChips(CE.g,'ceG','g');ceChips(CE.c,'ceC','c');
  $('ceGn').textContent='('+CE.g.length+')';
  $('ceErr').classList.toggle('hide',!CE.err);$('ceErr').textContent=CE.err?T('Posledná chyba na rádiu: {0}',CE.err):'';$('ceCn').textContent='('+CE.c.length+')';
  $('ceGList').innerHTML=CE_TAGS.filter(t=>!CE.g.some(x=>x.v===t)).map(t=>`<option value="${esc(t)}">`).join('');
  const have=new Set(CE.c.map(x=>x.v));
  let opts=[['',T('– vyber krajinu –')]];
  const base=(ceCountries||[]).filter(c=>!have.has(c.code)).map(c=>[c.code,regionName(c.code)+' ('+c.n+')']);
  if(!have.has('US/Hawaii'))base.push(['US/Hawaii',T('Havaj (USA)')]);
  base.sort((a,b)=>a[1].localeCompare(b[1],LANG));
  opts=opts.concat(base);
  $('ceCSel').innerHTML=opts.map(o=>`<option value="${esc(o[0])}">${esc(o[1])}</option>`).join('');
}
async function ceLoad(){
  try{CE=await api('/api/catalog',null,'GET');renderCE();}catch(e){}
  if(!ceCountries){
    for(const base of RB){try{const r=await fetch(base+'/json/countries?hidebroken=true',{signal:AbortSignal.timeout(7000)});
      if(r.ok){ceCountries=(await r.json()).filter(c=>c.iso_3166_1&&c.stationcount>=5).map(c=>({code:c.iso_3166_1.toUpperCase(),n:c.stationcount}));
        const m=new Map();ceCountries.forEach(c=>m.set(c.code,(m.get(c.code)?.n||0)>c.n?m.get(c.code):c));ceCountries=[...m.values()];break;}}catch(e){}}
    renderCE();
  }
}
async function ceSave(msg){
  try{const r=await fetch('/api/catalog',{method:'POST',headers:{'Content-Type':'application/json'},
      body:JSON.stringify({g:CE.g.map(x=>({v:x.v,n:x.n||undefined})),c:CE.c.map(x=>({v:x.v,n:x.n||undefined}))})});
    if(!r.ok)throw new Error(await r.text());CE=await r.json();renderCE();toast(msg||T('Uložené'));}
  catch(e){toast(e.message||T('Chyba'),true);ceLoad();}
}
['ceG','ceC'].forEach(id=>$(id).onclick=e=>{const b=e.target.closest('button');if(!b||!CE)return;
  const L=CE[b.dataset.k],i=+b.dataset.i;
  if(b.dataset.a==='del')L.splice(i,1);else if(i>0)[L[i-1],L[i]]=[L[i],L[i-1]];
  ceSave();});
$('ceGAdd').onclick=()=>{const v=$('ceGIn').value.trim().toLowerCase();if(!v||!CE)return;
  if(CE.g.some(x=>x.v===v))return toast(T('Už je v zozname'),true);
  if(CE.g.length>=CE_MAX)return toast(T('Najviac {0} položiek',CE_MAX),true);
  CE.g.push({v});$('ceGIn').value='';ceSave(T('Pridané')+': '+v);};
$('ceGIn').onkeydown=e=>{if(e.key==='Enter')$('ceGAdd').click();};
$('ceCAdd').onclick=()=>{const v=$('ceCSel').value;if(!v||!CE)return;
  if(CE.c.some(x=>x.v===v))return toast(T('Už je v zozname'),true);
  if(CE.c.length>=CE_MAX)return toast(T('Najviac {0} položiek',CE_MAX),true);
  const n=v==='US/Hawaii'?'':regionName(v);CE.c.push({v,n});ceSave(T('Pridané')+': '+(n||T('Havaj (USA)')));};
$('ceReset').onclick=async()=>{if(!confirm(T('Obnoviť predvolené žánre a krajiny?')))return;
  try{CE=await api('/api/catalog/reset',{});renderCE();toast(T('Obnovené'));}catch(e){toast(e.message||T('Chyba'),true);}};
// ---------- Náhľad displeja a virtuálny gombík (v11.15) ----------
Object.assign(D,{"🖥 Displej":["🖥 Displej","🖥 Display"],"🖥 Displej rádia naživo":["🖥 Displej rádia živě","🖥 Live radio display"],
"⟲ Doľava":["⟲ Doleva","⟲ Left"],"Klik":["Klik","Click"],"Doprava ⟳":["Doprava ⟳","Right ⟳"],"2× klik":["2× klik","Double-click"],"Podržať":["Podržet","Hold"],
"@Otočiť gombík doľava":["Otočit knoflík doleva","Turn the knob left"],"@Krátko stlačiť gombík":["Krátce stisknout knoflík","Short press"],
"@Otočiť gombík doprava":["Otočit knoflík doprava","Turn the knob right"],"@Dvakrát rýchlo stlačiť":["Dvakrát rychle stisknout","Press twice quickly"],
"@Podržať gombík asi 1 s (menu)":["Podržet knoflík asi 1 s (menu)","Hold the knob about 1 s (menu)"],
"Tlačidlá robia to isté ako gombík na rádiu. Koliesko myši alebo ťahanie prstom po obraze = otáčanie, klávesy ← → = otáčanie, Enter = klik, D = 2× klik, H = podržať.":
["Tlačítka dělají totéž co knoflík na rádiu. Kolečko myši nebo tažení prstem po obrazu = otáčení, klávesy ← → = otáčení, Enter = klik, D = 2× klik, H = podržet.",
"The buttons do the same as the knob on the radio. Mouse wheel or dragging a finger over the picture = turning, keys ← → = turning, Enter = click, D = double-click, H = hold."],
"Displej je zhasnutý – prvý dotyk ho len rozsvieti.":["Displej je zhasnutý – první dotyk ho jen rozsvítí.","The display is off – the first touch only wakes it."],
"Rádio nemá PSRAM – náhľad nie je k dispozícii.":["Rádio nemá PSRAM – náhled není k dispozici.","The radio has no PSRAM – preview not available."],
"Rádio neodpovedá…":["Rádio neodpovídá…","The radio does not respond…"]});
let lcdGen=0,lcdBusy=false,lcdTimer=0,lcdFail=0;
function lcdRun(on){clearInterval(lcdTimer);lcdTimer=0;if(on){lcdGen=0;lcdPull();lcdTimer=setInterval(lcdPull,350);}}
function lcdDraw(b,w,h){const c=$('lcd');if(c.width!==w||c.height!==h){c.width=w;c.height=h;}
  const g=c.getContext('2d'),im=g.createImageData(w,h),d=im.data,n=d.length;let i=0,p=0;
  const px=v=>{if(p>=n)return;d[p]=(v>>8&0xF8)|(v>>13);d[p+1]=(v>>3&0xFC)|(v>>9&3);d[p+2]=(v<<3&0xF8)|(v>>2&7);d[p+3]=255;p+=4;};
  while(i<b.length){const t=b[i++];if(t&0x80){const v=b[i]|b[i+1]<<8;i+=2;for(let k=(t&0x7F)+1;k--;)px(v);}
    else for(let k=t+1;k--;){px(b[i]|b[i+1]<<8);i+=2;}}
  g.putImageData(im,0,0);}
async function lcdPull(){if(lcdBusy||document.hidden||otaBusy)return;lcdBusy=true;
  try{const r=await fetch('/api/screen?g='+lcdGen,{cache:'no-store'});
    if(r.status===200){const b=new Uint8Array(await r.arrayBuffer());lcdGen=+r.headers.get('X-Gen');
      lcdDraw(b,+r.headers.get('X-W')||240,+r.headers.get('X-H')||240);}
    else if(r.status===503)$('lcdErr').textContent=T('Rádio nemá PSRAM – náhľad nie je k dispozícii.');
    if(r.status!==503){lcdFail=0;$('lcdErr').textContent='';}
    const bl=+(r.headers.get('X-Bl')??255);$('lcd').style.opacity=bl===0?.12:Math.max(.45,bl/255);
    $('lcdOff').textContent=T('Displej je zhasnutý – prvý dotyk ho len rozsvieti.');$('lcdOff').classList.toggle('hide',bl!==0);
  }catch(e){if(++lcdFail>3)$('lcdErr').textContent=T('Rádio neodpovedá…');}
  lcdBusy=false;}
async function enc(a,n=1){try{await fetch('/api/input',{method:'POST',body:new URLSearchParams({a,n})});}catch(e){}
  setTimeout(lcdPull,120);setTimeout(lcdPull,450);}
$('eL').onclick=()=>enc('l');$('eR').onclick=()=>enc('r');$('eC').onclick=()=>enc('c');
$('eD').onclick=()=>enc('d');$('eH').onclick=()=>enc('h');
{let acc=0,t=0;const flush=()=>{t=0;const n=Math.trunc(acc);if(!n)return;acc-=n;enc(n<0?'l':'r',Math.min(10,Math.abs(n)));};
 const add=v=>{acc+=v;if(!t)t=setTimeout(flush,120);};
 $('lcd').addEventListener('wheel',e=>{e.preventDefault();add(e.deltaY>0?1:-1);},{passive:false});
 let ty=null;$('lcd').addEventListener('pointerdown',e=>{ty=e.clientY;$('lcd').setPointerCapture(e.pointerId);});
 $('lcd').addEventListener('pointermove',e=>{if(ty==null)return;const s=$('lcd').clientHeight/10,d=e.clientY-ty;
   if(Math.abs(d)>=s){const k=Math.trunc(d/s);ty+=k*s;add(k);}});
 ['pointerup','pointercancel'].forEach(v=>$('lcd').addEventListener(v,()=>{ty=null;}));}
document.addEventListener('keydown',e=>{if(curTab!=='tD'||e.target.closest('input,textarea,select'))return;
  const m={ArrowLeft:['l'],ArrowDown:['l'],ArrowRight:['r'],ArrowUp:['r'],Enter:['c'],' ':['c'],d:['d'],D:['d'],h:['h'],H:['h']}[e.key];
  if(m){e.preventDefault();enc(m[0]);}});
document.addEventListener('visibilitychange',()=>{if(!document.hidden&&curTab==='tD')lcdPull();});

let LANG='sk';
const LI=()=>LANG==='cs'?0:LANG==='en'?1:-1;
function T(s,...a){const i=LI();let r=i<0?s:((D[s]&&D[s][i])??s);
  return a.length?r.replace(/\{(\d)\}/g,(m,n)=>a[+n]??''):r;}
const plural=(n,a,b,c)=>n===1?a:(LANG!=='en'&&n>=2&&n<=4)?b:c;
function applyLang(){
  document.documentElement.lang=LANG==='cs'?'cs':LANG;
  const i=LI();
  document.querySelectorAll('[data-h]').forEach(e=>{if(e._sk==null)e._sk=e.innerHTML;
    e.innerHTML=i<0?e._sk:(HB[e.dataset.h]?HB[e.dataset.h][i]:e._sk);});
  const w=document.createTreeWalker(document.body,NodeFilter.SHOW_TEXT,{acceptNode:n=>
    n.parentNode.closest('script,[data-h],#msg')?NodeFilter.FILTER_REJECT:NodeFilter.FILTER_ACCEPT});
  for(let n;(n=w.nextNode());){if(n._sk==null){const k=n.nodeValue.replace(/\s+/g,' ').trim();if(!D[k])continue;n._sk=n.nodeValue;n._k=k;}
    n.nodeValue=i<0?n._sk:n._sk.replace(/\S[\s\S]*\S|\S/,D[n._k][i]);}
  document.querySelectorAll('[placeholder],[title]').forEach(e=>['placeholder','title'].forEach(a=>{
    if(!e.hasAttribute(a))return;if(e['_'+a]==null)e['_'+a]=e.getAttribute(a);const k='@'+e['_'+a];
    e.setAttribute(a,i<0||!D[k]?e['_'+a]:D[k][i]);}));
  document.title=T('📻 Internetové rádio').replace('📻 ','');
  $('lang').value=LANG;$('lang2').value=LANG;
}
async function setLang(p){try{S=await api('/api/lang',p);if(S.lang)LANG=S.lang;applyLang();render();
  airRefresh();skyRefresh();otaRefresh();annRefresh();remRefresh();renderStats();seRender();if(CE)ceLoad();toast(T('Jazyk a kalendár uložené'));}catch(e){toast(e.message||T('Chyba'),true);}}
$('lang').onchange=e=>setLang({lang:e.target.value});
$('lang2').onchange=e=>setLang({lang:e.target.value});
$('cal').onchange=e=>setLang({cal:e.target.value});
$('calV').onchange=e=>setLang({cal:e.target.value});
async function refresh(){if(otaBusy)return;try{S=await api('/api/state',null,'GET');
  if(S.lang&&S.lang!==LANG){LANG=S.lang;applyLang();renderAir();renderSky();renderOta();renderRem();renderStats();seRender();if(CE)ceLoad();}render();}catch(e){}}
if(/^#(oznam|ozn|msg|pripom)/i.test(location.hash)){tab('tN');annRefresh();remRefresh();}
if(/^#(stat|stats)/i.test(location.hash)){tab('tSt');statRefresh();}
if(/^#(displej|display|lcd)/i.test(location.hash))tab('tD');
if(/^#(senior|lieky)/i.test(location.hash)){tab('tSe');seRefresh();remRefresh();}
refresh();setInterval(()=>{refresh();if(otaBusy)return;if(curTab==='tA')airRefresh();if(curTab==='tV')skyRefresh();if(curTab==='tS')otaRefresh();if(curTab==='tN'&&!nPoll)annRefresh();if(curTab==='tN')remRefresh();if(curTab==='tSt')statRefresh();if(curTab==='tSe'){seRefresh();remRefresh();}},5000);
</script>
)HTML" ROOM_PAGE R"HTML(</body></html>)HTML";
