#pragma once
// Interface web embarquée (une seule page, sans dépendance externe : marche hors Internet).
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Radio-réveil</title>
<style>
:root{--bg:#14161a;--card:#1f232a;--fg:#e8e6e3;--mut:#9aa0a6;--acc:#ffb347;--bad:#ff6b6b;--ok:#6bd88a}
*{box-sizing:border-box}body{margin:0;font-family:system-ui,sans-serif;background:var(--bg);color:var(--fg)}
header{padding:16px;text-align:center}#clock{font-size:3em;font-weight:300;letter-spacing:2px}
#date{color:var(--mut)}nav{display:flex;gap:4px;padding:0 8px;overflow-x:auto}
nav button{flex:1;background:none;border:0;border-bottom:2px solid transparent;color:var(--mut);padding:10px;font-size:1em}
nav button.on{color:var(--acc);border-color:var(--acc)}main{padding:12px;max-width:640px;margin:auto}
section{display:none}section.on{display:block}.card{background:var(--card);border-radius:10px;padding:14px;margin-bottom:12px}
h2{font-size:1em;margin:0 0 10px;color:var(--acc)}label{display:block;margin:10px 0 4px;color:var(--mut);font-size:.9em}
input,select{width:100%;padding:9px;border-radius:6px;border:1px solid #333;background:#111;color:var(--fg);font-size:1em}
input[type=color]{height:44px;padding:2px}input[type=range]{padding:0}input[type=checkbox]{width:auto}
button.b{background:var(--acc);color:#000;border:0;border-radius:6px;padding:10px 14px;font-size:1em;margin-top:12px;cursor:pointer}
button.s{background:#333;color:var(--fg)}table{width:100%;border-collapse:collapse}td{padding:5px 0;vertical-align:top}
td:first-child{color:var(--mut);width:45%}.ok{color:var(--ok)}.bad{color:var(--bad)}
.net{padding:8px;border-bottom:1px solid #333;cursor:pointer}.net:hover{background:#2a2f37}
.st{display:flex;gap:6px;margin-bottom:6px}.st input:first-child{flex:1}.st input:nth-child(2){flex:2}.st button{margin:0}
#toast{position:fixed;bottom:16px;left:50%;transform:translateX(-50%);background:#333;padding:10px 16px;border-radius:8px;display:none}
.row{display:flex;gap:8px;align-items:center}
</style></head><body>
<header><div id="clock">--:--</div><div id="date"></div></header>
<nav>
<button data-t="etat" class="on">État</button><button data-t="lum">Lumière</button>
<button data-t="radio">Radios</button><button data-t="wifi">WiFi</button><button data-t="regl">Réglages</button>
</nav>
<main>
<section id="etat" class="on"><div class="card"><h2>État</h2><table id="stat"></table>
<button class="b s" onclick="syncTime()">Régler l'heure depuis ce téléphone</button></div></section>

<section id="lum"><div class="card"><h2>Lampe d'ambiance</h2>
<div class="row"><input type="checkbox" id="lon"><span>Allumée</span></div>
<label>Couleur</label><input type="color" id="lcol" value="#ff9329">
<label>Intensité</label><input type="range" id="llev" min="1" max="255" value="160">
<div class="row" style="flex-wrap:wrap">
<button class="b s" onclick="preset('#ff9329')">Blanc chaud</button>
<button class="b s" onclick="preset('#ff3c00')">Braise</button>
<button class="b s" onclick="preset('#ffd9b0')">Jour</button>
<button class="b s" onclick="preset('#3050ff')">Nuit bleue</button></div>
</div></section>

<section id="radio"><div class="card"><h2>Webradios favorites</h2>
<p style="color:var(--mut);font-size:.9em">La lecture arrive à l'étape 2. Tu peux déjà préparer la liste.</p>
<div id="stations"></div><button class="b s" onclick="addSt()">+ Ajouter</button>
<button class="b" onclick="saveSt()">Enregistrer</button></div></section>

<section id="wifi"><div class="card"><h2>Connexion WiFi</h2>
<button class="b s" onclick="scan()">Rechercher les réseaux</button><div id="nets"></div>
<label>Réseau (SSID)</label><input id="ssid"><label>Mot de passe</label><input id="pass" type="password">
<button class="b" onclick="saveWifi()">Se connecter</button>
<button class="b s" onclick="if(confirm('Oublier le WiFi ?'))post('/api/wifi/forget',{})">Oublier le WiFi</button></div></section>

<section id="regl"><div class="card"><h2>Réglages</h2>
<label>Nom sur le réseau (http://nom.local)</label><input id="hostname">
<label>Fuseau horaire (règle POSIX)</label><select id="tz">
<option value="CET-1CEST,M3.5.0,M10.5.0/3">Paris / Bruxelles / Genève</option>
<option value="WET0WEST,M3.5.0/1,M10.5.0">Lisbonne / Londres</option>
<option value="EST5EDT,M3.2.0,M11.1.0">Montréal / New York</option>
<option value="UTC0">UTC</option></select>
<label>Serveur NTP</label><input id="ntpServer">
<label>Nombre de LEDs (redémarre la carte)</label><input id="ledCount" type="number" min="1" max="300">
<label>Luminosité maximale des LEDs</label><input id="ledBrightness" type="range" min="1" max="255">
<label>Mot de passe du point d'accès (8 caractères min., vide = ouvert)</label><input id="apPass" type="password" placeholder="inchangé">
<button class="b" onclick="saveCfg()">Enregistrer</button>
<button class="b s" onclick="if(confirm('Redémarrer ?'))post('/api/reboot',{})">Redémarrer</button></div></section>
</main><div id="toast"></div>
<script>
const $=id=>document.getElementById(id);let cfg={},offset=0,tmr;
function toast(m){const t=$('toast');t.textContent=m;t.style.display='block';clearTimeout(tmr);tmr=setTimeout(()=>t.style.display='none',3000)}
async function post(u,d){try{const r=await fetch(u,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(d)});
const j=await r.json();if(!r.ok)throw j.error||r.status;toast(j.reboot?'Enregistré, redémarrage…':'Enregistré');return j}catch(e){toast('Erreur : '+e)}}
document.querySelectorAll('nav button').forEach(b=>b.onclick=()=>{
document.querySelectorAll('nav button,section').forEach(e=>e.classList.remove('on'));b.classList.add('on');$(b.dataset.t).classList.add('on')});
function row(k,v){return `<tr><td>${k}</td><td>${v}</td></tr>`}
function yes(b,t,f){return b?`<span class="ok">${t}</span>`:`<span class="bad">${f}</span>`}
function dur(s){const d=Math.floor(s/86400),h=Math.floor(s%86400/3600),m=Math.floor(s%3600/60);return (d?d+' j ':'')+h+' h '+m+' min'}
async function status(){try{const s=await (await fetch('/api/status')).json();const w=s.wifi;
offset=s.timeValid?s.epoch*1000-Date.now():null;
const wm={station:'Connecté à '+w.ssid,ap:'Point d\'accès '+w.ap,connecting:'Connexion à '+w.ssid+'…'}[w.mode];
$('stat').innerHTML=row('WiFi',wm)+row('Adresse IP',w.ip||'-')+(w.rssi?row('Signal',w.rssi+' dBm'):'')+
row('Heure',yes(s.timeValid,s.ntpSynced?'synchronisée (NTP)':'valide (RTC ou manuelle)','non réglée'))+
row('RTC DS3231',yes(s.rtc,'présente','absente'))+(s.temperature!==undefined?row('Température',s.temperature.toFixed(1)+' °C'):'')+
row('Mémoire libre',Math.round(s.system.heap/1024)+' ko + PSRAM '+Math.round(s.system.psram/1024)+' ko')+
row('Allumé depuis',dur(s.system.uptime))+row('Version',s.system.version);
if(!document.activeElement||!document.activeElement.closest('#lum')){$('lon').checked=s.light.on;$('lcol').value=s.light.color.toLowerCase();$('llev').value=s.light.level}
}catch(e){}}
function tick(){if(offset===null){$('clock').textContent='--:--';$('date').textContent='Heure non réglée';return}
const d=new Date(Date.now()+offset);const tz=cfg.tzName;
$('clock').textContent=d.toLocaleTimeString('fr-FR',{hour:'2-digit',minute:'2-digit',timeZone:tz});
$('date').textContent=d.toLocaleDateString('fr-FR',{weekday:'long',day:'numeric',month:'long',timeZone:tz})}
function syncTime(){post('/api/time',{epoch:Math.floor(Date.now()/1000)}).then(status)}
let lt;function light(){clearTimeout(lt);lt=setTimeout(()=>post('/api/light',{on:$('lon').checked,color:$('lcol').value,level:+$('llev').value}),150)}
['lon','lcol','llev'].forEach(i=>$(i).oninput=light);
function preset(c){$('lcol').value=c;$('lon').checked=true;light()}
async function scan(){$('nets').innerHTML='Recherche…';for(let i=0;i<15;i++){const j=await (await fetch('/api/wifi/scan')).json();
if(j.networks){const seen={};$('nets').innerHTML=j.networks.sort((a,b)=>b.rssi-a.rssi).filter(n=>n.ssid&&!seen[n.ssid]&&(seen[n.ssid]=1))
.map(n=>`<div class="net" data-s="${encodeURIComponent(n.ssid)}">${n.secure?'🔒':'🔓'} ${n.ssid.replace(/</g,'&lt;')} <span style="color:var(--mut)">${n.rssi} dBm</span></div>`).join('')||'Aucun réseau';
document.querySelectorAll('.net').forEach(e=>e.onclick=()=>{$('ssid').value=decodeURIComponent(e.dataset.s);$('pass').focus()});return}
await new Promise(r=>setTimeout(r,1000))}$('nets').innerHTML='Échec de la recherche'}
function saveWifi(){if(!$('ssid').value)return toast('Choisis un réseau');post('/api/wifi',{ssid:$('ssid').value,pass:$('pass').value})}
function stRow(n,u){const d=document.createElement('div');d.className='st';
d.innerHTML='<input placeholder="Nom"><input placeholder="URL du flux"><button class="b s">✕</button>';
d.children[0].value=n||'';d.children[1].value=u||'';d.children[2].onclick=()=>d.remove();$('stations').appendChild(d)}
function addSt(){stRow('','')}
function saveSt(){const st=[...document.querySelectorAll('#stations .st')].map(d=>({name:d.children[0].value,url:d.children[1].value})).filter(s=>s.url);post('/api/config',{stations:st})}
function saveCfg(){const d={hostname:$('hostname').value,tz:$('tz').value,ntpServer:$('ntpServer').value,ledCount:+$('ledCount').value,ledBrightness:+$('ledBrightness').value};
if($('apPass').value){if($('apPass').value.length<8)return toast('8 caractères minimum');d.apPass=$('apPass').value}
post('/api/config',d).then(loadCfg)}
const TZN={'CET-1CEST,M3.5.0,M10.5.0/3':'Europe/Paris','WET0WEST,M3.5.0/1,M10.5.0':'Europe/Lisbon','EST5EDT,M3.2.0,M11.1.0':'America/New_York','UTC0':'UTC'};
async function loadCfg(){cfg=await (await fetch('/api/config')).json();cfg.tzName=TZN[cfg.tz];
['hostname','ntpServer','ledCount','ledBrightness'].forEach(k=>$(k).value=cfg[k]);
if(![...$('tz').options].some(o=>o.value==cfg.tz))$('tz').add(new Option(cfg.tz,cfg.tz));$('tz').value=cfg.tz;
$('ssid').value=cfg.wifiSsid||'';$('stations').innerHTML='';cfg.stations.forEach(s=>stRow(s.name,s.url))}
loadCfg();status();setInterval(status,5000);setInterval(tick,1000);
</script></body></html>)rawliteral";
