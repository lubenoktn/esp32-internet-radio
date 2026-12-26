#pragma once
#include "config.h"

// Karta "Doma" na webe v záložke Počasie – len vo variante AHT20.
// V hlavnom firmvéri je ROOM_PAGE prázdny text, takže stránka ostáva rovnaká.
#if ROOM_SENSOR
#define ROOM_PAGE R"HTML(<script>
(()=>{
const L=(sk,cs,en)=>LANG==='cs'?cs:LANG==='en'?en:sk;
const num=(v,d)=>v.toFixed(d).replace('.',LANG==='en'?'.':',');
const c=document.createElement('div');c.className='card';
c.innerHTML=`<b id="rmT"></b><div class="big3"><div><b id="rmV"></b><span id="rmVl"></span></div>
<div><b id="rmH"></b><span id="rmHl"></span></div></div><div class="warn hide" id="rmE" style="margin-top:8px"></div>
<div class="row" style="margin-top:10px"><span class="dim" id="rmO"></span>
<input type="number" id="rmTo" step="0.1" min="-10" max="10" style="width:85px"> °C
<input type="number" id="rmHo" step="1" min="-20" max="20" style="width:75px"> %
<button class="sm" id="rmS"></button></div><div class="dim" id="rmN" style="margin-top:8px;font-size:13px"></div>`;
$('wNow').after(c);
let R=null,dirty=false,lang='';
function draw(){
  if(lang!==LANG){lang=LANG;
    $('rmT').textContent=L('🏠 Doma','🏠 Doma','🏠 Indoors');
    $('rmVl').textContent=L('teplota','teplota','temperature');$('rmHl').textContent=L('vlhkosť','vlhkost','humidity');
    $('rmO').textContent=L('Korekcia:','Korekce:','Correction:');$('rmS').textContent=L('Uložiť','Uložit','Save');
    $('rmN').textContent=L('Ak senzor ukazuje napríklad o 1,5 °C viac než teplomer v izbe, zadaj −1,5.',
      'Pokud senzor ukazuje například o 1,5 °C víc než teploměr v pokoji, zadej −1,5.',
      'If the sensor reads e.g. 1.5 °C more than your room thermometer, enter −1.5.');}
  if(!R)return;
  $('rmV').textContent=R.valid?num(R.temp,1)+' °C':'–';$('rmH').textContent=R.valid?R.hum+' %':'–';
  $('rmE').classList.toggle('hide',R.valid);
  $('rmE').textContent=R.valid?'':L(`Senzor AHT20 neodpovedá. Skontroluj zapojenie: SDA → ${R.sda}, SCL → ${R.scl}, VIN → 3V3, GND → G.`,
    `Senzor AHT20 neodpovídá. Zkontroluj zapojení: SDA → ${R.sda}, SCL → ${R.scl}, VIN → 3V3, GND → G.`,
    `The AHT20 sensor does not respond. Check the wiring: SDA → ${R.sda}, SCL → ${R.scl}, VIN → 3V3, GND → G.`);
  if(!dirty){$('rmTo').value=R.tOff;$('rmHo').value=R.hOff;}
}
async function load(){if(otaBusy)return;try{R=await api('/api/room',null,'GET');}catch(e){}draw();}
$('rmTo').oninput=$('rmHo').oninput=()=>{dirty=true;};
$('rmS').onclick=async()=>{const t=$('rmTo').valueAsNumber,h=$('rmHo').valueAsNumber;
  if(isNaN(t)||isNaN(h))return toast(L('Zadaj čísla.','Zadej čísla.','Enter numbers.'),true);
  try{R=await api('/api/room/set',{t,h});dirty=false;draw();toast(T('Uložené'));}catch(e){toast(e.message||T('Chyba'),true);}};
$('tW').addEventListener('click',load);
load();setInterval(()=>{if(curTab==='tW')load();else draw();},5000);
})();
</script>
)HTML"
#else
#define ROOM_PAGE ""
#endif
