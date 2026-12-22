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
.row{display:flex;gap:8px;align-items:center}.mut{color:var(--mut);font-size:.9em}
.al{border-bottom:1px solid #333;padding:10px 0}.al:last-child{border:0}.days{display:flex;gap:4px;margin-top:8px}
.days label{margin:0;flex:1;text-align:center;background:#111;border:1px solid #333;border-radius:6px;padding:6px 0;color:var(--fg);cursor:pointer}
.days input{display:none}.days label:has(input:checked){background:var(--acc);color:#000}
.pf{background:#333;color:var(--fg);border:0;border-radius:16px;padding:6px 14px;font-size:.95em;margin-top:8px;cursor:pointer}.pf.on{background:var(--acc);color:#000}
.ico{width:40px;height:40px;border-radius:8px;object-fit:cover;flex:none;display:inline-flex;align-items:center;justify-content:center;font-weight:bold;font-size:18px;color:#fff;background:#222}
.it.ic{display:flex;align-items:center;gap:10px}.st input:nth-child(3){flex:1}
.it{padding:9px;border-bottom:1px solid #333;cursor:pointer}.it:hover{background:#2a2f37}.it.cur{color:var(--acc)}
</style></head><body>
<header><div id="clock">--:--</div><div id="date"></div><div id="nextal" class="mut"></div><div id="profs" class="row" style="justify-content:center;flex-wrap:wrap"></div></header>
<div id="banner" hidden style="max-width:640px;margin:0 auto 8px;padding:0 12px"><div class="card" style="border:1px solid var(--acc)">
<div id="bantxt" style="font-size:1.1em"></div><div class="row"><button class="b s" id="bsnooze" onclick="alarm('snooze')">💤 Snooze</button>
<button class="b" onclick="alarm('stop')">Arrêter</button></div></div></div>
<nav>
<button data-t="etat" class="on">État</button><button data-t="rev">Réveil</button><button data-t="lum">Lumière</button>
<button data-t="radio">Radios</button><button data-t="pod">Podcasts</button><button data-t="wifi">WiFi</button><button data-t="log">Journal</button><button data-t="regl">Réglages</button>
</nav>
<main>
<section id="etat" class="on"><div class="card"><h2>État</h2><table id="stat"></table>
<button class="b s" onclick="syncTime()">Régler l'heure depuis ce téléphone</button></div></section>

<section id="rev"><div class="card"><h2>Mes réveils</h2><div id="alarms"></div>
<button class="b s" onclick="addAlarm()">+ Ajouter un réveil</button> <button class="b" onclick="saveAlarms()">Enregistrer</button></div>
<div class="card"><h2>Crépuscule</h2><p class="mut">La lumière baisse doucement jusqu'à s'éteindre, et la musique en cours baisse avec elle puis s'arrête. Appui long sur KEY1 pour le lancer sans téléphone.</p>
<div class="row"><select id="sunmin" style="width:auto"><option>10</option><option>15</option><option>20</option><option selected>30</option><option>45</option><option>60</option></select><span>minutes</span></div>
<div class="row"><button class="b" id="bsunset" onclick="sunsetBtn()">🌙 Lancer le crépuscule</button></div><div id="sunsetinfo" class="mut"></div></div>
<div class="card"><h2>Options du réveil</h2>
<label>Durée du snooze (minutes)</label><input type="number" id="snoozeMin" min="1" max="60">
<label>Montée du volume (secondes)</label><input type="number" id="rampSec" min="0" max="255">
<label>Arrêt automatique après (minutes)</label><input type="number" id="alarmTimeoutMin" min="1" max="240">
<button class="b" onclick="saveAlarmOpts()">Enregistrer</button></div></section>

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

<section id="radio"><div class="card" id="player"><h2>Lecture</h2>
<div class="row" style="gap:10px;align-items:center"><span id="nowico"></span><div style="flex:1"><div id="now" style="font-size:1.15em">Arrêté</div><div id="nowsub" class="mut"></div></div></div>
<div id="prog" hidden><input type="range" id="pos" min="0" max="1" value="0" disabled><div class="mut" id="postxt"></div></div>
<div class="row" style="flex-wrap:wrap">
<button class="b s" onclick="act('prev')">⏮</button><button class="b" id="bplay" onclick="act('toggle')">▶ Lecture</button>
<button class="b s" onclick="act('pause')">⏯</button><button class="b s" onclick="act('next')">⏭</button>
<span id="seek" hidden><button class="b s" onclick="act('seek',-30)">-30 s</button> <button class="b s" onclick="act('seek',30)">+30 s</button></span></div>
<label>Volume <span id="voltxt"></span></label><input type="range" id="vol" min="0" max="100">
</div>
<div class="card"><h2>Webradios favorites</h2><div id="stlist"></div>
<button class="b s" onclick="$('stedit').hidden=!$('stedit').hidden">Modifier la liste</button>
<div id="stedit" hidden><div id="stations" style="margin-top:12px"></div><button class="b s" onclick="addSt()">+ Ajouter</button>
<button class="b" onclick="saveSt()">Enregistrer</button></div></div></section>

<section id="pod"><div class="card"><h2>Podcasts</h2>
<select id="podsel" hidden></select><div id="podlist"></div><div class="row"><button class="b s" onclick="loadPod(true)">Actualiser</button></div>
<div id="eps" style="margin-top:10px"></div></div>
<div class="card"><h2>Mes flux</h2><p class="mut">Colle l'adresse du flux RSS du podcast (lien « RSS » sur la page de l'émission).</p>
<p class="mut">Les pochettes sont lues dans les flux, et les logos des radios cherchés dans l'annuaire libre Radio Browser. Tu peux aussi coller l'adresse d'une image dans le champ « Icône ».</p>
<div id="pods"></div><button class="b s" onclick="podRow('','','')">+ Ajouter</button>
<button class="b" onclick="savePods()">Enregistrer</button></div></section>

<section id="wifi"><div class="card"><h2>Connexion WiFi</h2>
<button class="b s" onclick="scan()">Rechercher les réseaux</button><div id="nets"></div>
<label>Réseau (SSID)</label><input id="ssid"><label>Mot de passe</label><input id="pass" type="password">
<button class="b" onclick="saveWifi()">Se connecter</button>
<button class="b s" onclick="if(confirm('Oublier le WiFi ?'))post('/api/wifi/forget',{})">Oublier le WiFi</button></div></section>

<section id="log"><div class="card"><h2>Journal de la carte</h2>
<div class="row" style="flex-wrap:wrap"><button class="b s" id="lpause" onclick="logPause()">⏸ Pause</button>
<button class="b s" onclick="navigator.clipboard.writeText(logTxt).then(()=>toast('Journal copié'))">Copier</button>
<button class="b s" onclick="logDl()">Télécharger</button><button class="b s" onclick="logTxt='';$('logbox').textContent=''">Effacer l'affichage</button></div>
<label><input type="checkbox" id="lerr"> Seulement les avertissements et erreurs</label>
<pre id="logbox" style="height:55vh;overflow:auto;background:#0b0c0e;padding:8px;border-radius:6px;font-size:11px;white-space:pre-wrap;word-break:break-all;margin-top:8px"></pre></div>
<div class="card"><h2>État détaillé</h2><table id="sysinfo"></table><button class="b s" onclick="sysinfo()">Actualiser</button>
<button class="b s" onclick="copySys()">Copier l'état</button></div></section>

<section id="regl"><div class="card"><h2>Profils (<span id="pcount"></span>)</h2>
<p class="mut">Chaque profil a ses radios, ses podcasts et ses réveils. Tous les réveils de tous les profils sonnent ; le profil choisi en haut sert aux touches de la carte.</p>
<label>Nom du profil affiché</label><div class="row"><input id="pname"><button class="b s" style="margin:0" onclick="renameProfile()">Renommer</button></div>
<div class="row"><button class="b s" onclick="addProfile()">+ Nouveau profil</button><button class="b s" onclick="delProfile()">Supprimer ce profil</button></div></div>
<div class="card"><h2>Mise à jour du firmware</h2>
<p class="mut">Le nouveau firmware passe par la carte SD (DIP 1 et 3 sur ON), puis la carte redémarre et l'installe (environ 30 s). Tes réglages sont conservés.</p>
<table id="otainfo"></table><div id="otabar" hidden style="height:8px;background:#333;border-radius:4px;margin:8px 0"><div id="otafill" style="height:8px;width:0;background:var(--acc);border-radius:4px"></div></div>
<div class="row" style="flex-wrap:wrap"><button class="b s" onclick="ota('check')">Vérifier</button><button class="b" id="otainst" hidden onclick="if(confirm('Installer la nouvelle version ? La radio s\'arrête pendant la mise à jour.'))ota('install')">Installer</button></div>
<label>Ou envoyer un fichier firmware.bin</label><input type="file" id="otafile" accept=".bin"><button class="b s" onclick="otaUpload()">Envoyer et installer</button></div>
<div class="card"><h2>Réglages</h2>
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
const $=id=>document.getElementById(id);let cfg={profiles:[{stations:[],podcasts:[],alarms:[]}],activeProfile:0},offset=0,tmr;
const P=()=>cfg.activeProfile||0,prof=()=>cfg.profiles[P()]||cfg.profiles[0];
function toast(m){const t=$('toast');t.textContent=m;t.style.display='block';clearTimeout(tmr);tmr=setTimeout(()=>t.style.display='none',3000)}
async function post(u,d,quiet){try{const r=await fetch(u,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(d)});
const j=await r.json();if(!r.ok)throw j.error||r.status;if(!quiet||j.reboot)toast(j.reboot?'Enregistré, redémarrage…':'Enregistré');return j}catch(e){toast('Erreur : '+e)}}
document.querySelectorAll('nav button').forEach(b=>b.onclick=()=>{
document.querySelectorAll('nav button,section').forEach(e=>e.classList.remove('on'));b.classList.add('on');$(b.dataset.t).classList.add('on');if(b.dataset.t=='pod')loadPod(false);if(b.dataset.t=='log'){sysinfo();logPoll()}if(b.dataset.t=='regl')otaPoll()});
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
row('Lecture',s.player.active?esc(s.player.title):'arrêtée')+row('Allumé depuis',dur(s.system.uptime))+row('Version',s.system.version);
showPlayer(s.player);showAlarm(s.alarm);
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
function stRow(n,u,ic){const d=document.createElement('div');d.className='st';
d.innerHTML='<input placeholder="Nom"><input placeholder="URL du flux"><input placeholder="Icône (facultatif)"><button class="b s">✕</button>';
d.children[0].value=n||'';d.children[1].value=u||'';d.children[2].value=ic||'';d.children[3].onclick=()=>d.remove();$('stations').appendChild(d)}
function addSt(){stRow('','','')}
// Icône : image si on a son adresse, sinon pastille colorée avec l'initiale
function badge(n){let h=0;for(const c of String(n||'?'))h=(h*31+c.charCodeAt(0))%360;
return `<span class="ico" style="background:hsl(${h},45%,38%)">${esc((String(n||'?').trim()[0]||'?').toUpperCase())}</span>`}
function ico(n,u){return u?`<img class="ico" src="${esc(u)}" alt="" loading="lazy" referrerpolicy="no-referrer" data-n="${esc(n)}" onerror="this.outerHTML=badge(this.dataset.n)">`:badge(n)}
const RB=['https://all.api.radio-browser.info','https://de1.api.radio-browser.info','https://de2.api.radio-browser.info','https://fi1.api.radio-browser.info'];
async function rbGet(path){for(const h of RB){try{const r=await fetch(h+path);if(r.ok)return await r.json()}catch(e){}}return null}
const plain=t=>String(t||'').normalize('NFD').replace(/[\u0300-\u036f]/g,'').toLowerCase();
// Logo d'une radio dans Radio Browser : par adresse du flux, sinon par nom (stations françaises d'abord)
async function rbLogo(s){const u=s.url.replace(/^https?:\/\//,'').replace(/\?.*$/,'');
let l=await rbGet('/json/stations/byurl?url='+encodeURIComponent(s.url));let f=(l||[]).find(x=>x.favicon);if(f)return f.favicon;
l=await rbGet('/json/stations/search?hidebroken=true&order=clickcount&reverse=true&limit=30&name='+encodeURIComponent(plain(s.name)));
l=(l||[]).filter(x=>x.favicon);f=l.find(x=>(x.url_resolved||x.url||'').includes(u))||l.find(x=>x.countrycode=='FR'&&plain(x.name)==plain(s.name))||l.find(x=>x.countrycode=='FR');
return f?f.favicon:''}
let icoBusy=false,podBusy=false;
const tried=JSON.parse(sessionStorage.icoTried||'[]');const mark=u=>{tried.push(u);sessionStorage.icoTried=JSON.stringify(tried)};
// Cherche les icônes manquantes, une fois par session et par adresse
async function findIcons(){if(icoBusy)return;icoBusy=true;let changed=false;
try{for(let pi=0;pi<cfg.profiles.length;pi++){const st=cfg.profiles[pi].stations;let mod=false;
for(const s of st){if(s.icon||tried.includes(s.url))continue;mark(s.url);const f=await rbLogo(s);if(f){s.icon=f;mod=true}}
if(mod){await post('/api/config',{profile:pi,stations:st},true);changed=true}}
for(let pi=0;pi<cfg.profiles.length;pi++)for(let i=0;i<cfg.profiles[pi].podcasts.length;i++){const pc=cfg.profiles[pi].podcasts[i];
if(pc.icon||tried.includes(pc.url))continue;mark(pc.url);
while(podBusy)await new Promise(r=>setTimeout(r,1000));
for(let k=0;k<20;k++){const j=await (await fetch('/api/podcast?p='+pi+'&i='+i)).json();if(j.state!='loading'&&j.state!='idle'){if(j.image)changed=true;break}await new Promise(r=>setTimeout(r,1500))}}
}catch(e){}icoBusy=false;if(changed)loadCfg()}
function esc(t){return String(t??'').replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]))}
function hms(s){s=Math.floor(s||0);const h=Math.floor(s/3600),m=Math.floor(s%3600/60),x=s%60;return (h?h+':'+String(m).padStart(2,'0'):m)+':'+String(x).padStart(2,'0')}
function act(a,v){return post('/api/player',{action:a,value:v},true)}
let pl={};
let nowPod=null,nowIcoKey='';
function showPlayer(p){pl=p;const on=p.active;
const cur=!on?null:p.source=='radio'?(cfg.profiles[p.profile]||{stations:[]}).stations[p.station]:p.source=='podcast'?nowPod:null;
const key=cur?cur.name+'|'+(cur.icon||''):'';if(key!=nowIcoKey){nowIcoKey=key;$('nowico').innerHTML=cur?ico(cur.name,cur.icon):''}
$('now').textContent=on?(p.title||'Lecture'):'Arrêté';
$('nowsub').textContent=p.error?('⚠ '+p.error):on?[p.paused?'En pause':(p.running?'':'Connexion…'),p.streamTitle,p.codec&&p.bitrate?p.codec.toUpperCase()+' '+Math.round(p.bitrate/1000)+' kb/s':''].filter(x=>x).join(' · '):'';
$('bplay').textContent=on?'■ Arrêt':'▶ Lecture';
const pod=on&&p.source=='podcast'&&p.duration>0;$('prog').hidden=!pod;$('seek').hidden=!(on&&p.source=='podcast');
if(pod){$('pos').max=p.duration;$('pos').value=p.position;$('postxt').textContent=hms(p.position)+' / '+hms(p.duration)}
if(document.activeElement!==$('vol')){$('vol').value=p.volume}$('voltxt').textContent=p.volume+' %';
document.querySelectorAll('#stlist .it').forEach((e,i)=>e.classList.toggle('cur',on&&p.source=='radio'&&p.station==i&&p.profile==P()))}
let vt;$('vol').oninput=()=>{$('voltxt').textContent=$('vol').value+' %';clearTimeout(vt);vt=setTimeout(()=>act('volume',+$('vol').value),120)};
function renderStations(){$('stlist').innerHTML=prof().stations.map((s,i)=>`<div class="it ic" data-i="${i}">${ico(s.name,s.icon)}<span>${esc(s.name)}</span></div>`).join('')||'<p class="mut">Aucune station.</p>';
document.querySelectorAll('#stlist .it').forEach(e=>e.onclick=()=>post('/api/player',{action:'station',profile:P(),index:+e.dataset.i},true).then(status));if(pl.volume!==undefined)showPlayer(pl)}
function podRow(n,u,ic){const d=document.createElement('div');d.className='st';
d.innerHTML='<input placeholder="Nom"><input placeholder="URL du flux RSS"><input placeholder="Icône (facultatif)"><button class="b s">✕</button>';
d.children[0].value=n||'';d.children[1].value=u||'';d.children[2].value=ic||'';d.children[3].onclick=()=>d.remove();$('pods').appendChild(d)}
function renderPodList(){$('podlist').innerHTML=prof().podcasts.map((p,i)=>`<div class="it ic${$('podsel').value==i?' cur':''}" data-i="${i}">${ico(p.name,p.icon)}<span>${esc(p.name)}</span></div>`).join('');
document.querySelectorAll('#podlist .it').forEach(e=>e.onclick=()=>{$('podsel').value=e.dataset.i;renderPodList();loadPod(false);$('eps').scrollIntoView({behavior:'smooth'})})}
function savePods(){const p=[...document.querySelectorAll('#pods .st')].map(d=>({name:d.children[0].value,url:d.children[1].value,icon:d.children[2].value})).filter(s=>s.url);post('/api/config',{profile:P(),podcasts:p}).then(loadCfg)}
let podTimer;
async function loadPod(refresh){clearTimeout(podTimer);podBusy=true;const i=$('podsel').value;if(i===''){podBusy=false;$('eps').innerHTML='<p class="mut">Ajoute un flux ci-dessous.</p>';return}
try{const j=await (await fetch('/api/podcast?p='+P()+'&i='+i+(refresh?'&refresh=1':''))).json();
if(j.state=='loading'||j.state=='idle'){$('eps').innerHTML='<p class="mut">Chargement du flux…</p>';podTimer=setTimeout(()=>loadPod(false),1500);return}
podBusy=false;if(j.image&&!prof().podcasts[i].icon){prof().podcasts[i].icon=j.image;renderPodList()}
if(j.state=='error'&&!j.episodes){$('eps').innerHTML='<p class="bad">'+esc(j.error)+'</p>';return}
$('eps').innerHTML=(j.title?'<p><b>'+esc(j.title)+'</b></p>':'')+(j.episodes||[]).map((e,k)=>`<div class="it" data-k="${k}">▶ ${esc(e.title)}<div class="mut">${esc((e.date||'').replace(/ \d\d:\d\d:\d\d.*$/,''))}${e.duration?' · '+esc(e.duration):''}</div></div>`).join('');
document.querySelectorAll('#eps .it').forEach(e=>e.onclick=()=>{nowPod=prof().podcasts[i];post('/api/podcast/play',{p:P(),i:+i,ep:+e.dataset.k},true).then(status)})
}catch(e){podBusy=false;$('eps').innerHTML='<p class="bad">Erreur de chargement</p>'}}
$('podsel').onchange=()=>loadPod(false);
const DN=['L','M','M','J','V','S','D'];
function srcOptions(sel){const o=[];prof().stations.forEach((s,i)=>o.push([`radio:${i}`,'📻 '+s.name]));prof().podcasts.forEach((p,i)=>o.push([`podcast:${i}`,'🎙 '+p.name+' (dernier épisode)']));o.push(['bip','🔔 Bips']);
return o.map(([v,t])=>`<option value="${v}"${v==sel?' selected':''}>${esc(t)}</option>`).join('')}
function alarmRow(a,i){const d=document.createElement('div');d.className='al';
d.innerHTML=`<div class="row"><input type="checkbox" class="aen"${a.enabled?' checked':''}><input type="time" class="atime" style="width:auto;font-size:1.4em" value="${String(a.hour).padStart(2,'0')}:${String(a.minute).padStart(2,'0')}">
<button class="b s adel" style="margin:0 0 0 auto">✕</button></div>
<div class="days">${DN.map((n,k)=>`<label><input type="checkbox" data-k="${k}"${a.days&(1<<k)?' checked':''}>${n}</label>`).join('')}</div>
<p class="mut" style="margin:4px 0">Aucun jour coché : une seule fois.</p>
<label>Son</label><select class="asrc">${srcOptions(a.source)}</select>
<label>Aurore avant l'heure</label><select class="asun">${[0,10,15,20,30,45,60].map(m=>`<option value="${m}"${m==a.sunrise?' selected':''}>${m?m+' min':'sans aurore'}</option>`).join('')}</select>
<label>Volume du réveil <span class="avt">${a.volume} %</span></label><input type="range" class="avol" min="1" max="100" value="${a.volume}">
<button class="b s atest">Tester (aurore en 1 min)</button>`;
d.querySelector('.avol').oninput=e=>d.querySelector('.avt').textContent=e.target.value+' %';
d.querySelector('.adel').onclick=()=>d.remove();
d.querySelector('.atest').onclick=()=>{toast('Essai : aurore en 1 minute puis réveil');post('/api/alarm',{action:'test',sec:60,profile:P(),index:[...$('alarms').children].indexOf(d)},true).then(status)};
$('alarms').appendChild(d)}
function addAlarm(){if($('alarms').children.length>=8)return toast('8 réveils maximum');alarmRow({enabled:true,hour:7,minute:0,days:31,source:'radio:0',sunrise:30,volume:35})}
function readAlarms(){return [...$('alarms').children].map(d=>{const [h,m]=(d.querySelector('.atime').value||'07:00').split(':');
let days=0;d.querySelectorAll('.days input').forEach(c=>{if(c.checked)days|=1<<+c.dataset.k});
return {enabled:d.querySelector('.aen').checked,hour:+h,minute:+m,days,source:d.querySelector('.asrc').value,sunrise:+d.querySelector('.asun').value,volume:+d.querySelector('.avol').value}})}
function saveAlarms(){post('/api/config',{profile:P(),alarms:readAlarms()}).then(loadCfg)}
function saveAlarmOpts(){post('/api/config',{snoozeMin:+$('snoozeMin').value,rampSec:+$('rampSec').value,alarmTimeoutMin:+$('alarmTimeoutMin').value})}
function alarm(a){post('/api/alarm',{action:a},true).then(status)}
let al={};
function sunsetBtn(){post('/api/alarm',al.sunset?{action:'cancelSunset'}:{action:'sunset',minutes:+$('sunmin').value},true).then(status)}
function showAlarm(a){al=a;const b=a.state!='idle';$('banner').hidden=!b;
$('bantxt').textContent={sunrise:'🌅 Aurore en cours, réveil dans '+hms(a.ringIn),ringing:'⏰ Debout !',snoozed:'💤 Snooze, reprise dans '+hms(a.snoozeLeft)}[a.state]||'';
$('bsnooze').hidden=a.state!='ringing';
$('bsunset').textContent=a.sunset?'Arrêter le crépuscule':'🌙 Lancer le crépuscule';$('sunsetinfo').textContent=a.sunset?'Extinction dans '+hms(a.sunsetLeft):'';
$('nextal').textContent=a.next?'⏰ '+new Date(a.next*1000).toLocaleString('fr-FR',{weekday:'long',hour:'2-digit',minute:'2-digit',timeZone:cfg.tzName})+(a.nextProfile&&cfg.profiles.length>1?' ('+a.nextProfile+')':''):''}
function renderProfiles(){$('profs').innerHTML=cfg.profiles.map((p,i)=>`<button class="pf${i==P()?' on':''}" data-i="${i}">${esc(p.name)}</button>`).join('');
document.querySelectorAll('.pf').forEach(b=>b.onclick=()=>{if(+b.dataset.i==P())return;post('/api/config',{activeProfile:+b.dataset.i},true).then(loadCfg)});
$('pname').value=prof().name;$('pcount').textContent=cfg.profiles.length}
function renameProfile(){if($('pname').value)post('/api/config',{profile:P(),name:$('pname').value}).then(loadCfg)}
function addProfile(){const n=prompt('Nom du nouveau profil ?');if(n)post('/api/config',{addProfile:n}).then(loadCfg)}
function delProfile(){if(cfg.profiles.length<2)return toast('Il faut garder au moins un profil');if(confirm('Supprimer le profil '+prof().name+' (radios, podcasts et réveils) ?'))post('/api/config',{deleteProfile:P()}).then(loadCfg)}
let logPos=0,logTxt='',logPaused=false,logTimer,sys={};
const ANSI=/\x1b\[[0-9;]*m/g;
function logShow(){const f=$('lerr').checked?logTxt.split('\n').filter(l=>/\]\[[WE]\]|\bE \(|\bW \(/.test(l)).join('\n'):logTxt;const b=$('logbox');const atEnd=b.scrollTop+b.clientHeight>=b.scrollHeight-20;b.textContent=f;if(atEnd)b.scrollTop=b.scrollHeight}
async function logPoll(){clearTimeout(logTimer);if(!logPaused&&$('log').classList.contains('on')){try{const j=await (await fetch('/api/log?since='+logPos)).json();
if(j.pos<logPos)logTxt+='\n----- redémarrage -----\n';if(j.truncated&&logPos)logTxt+='\n[…]\n';if(j.text){logTxt=(logTxt+j.text.replace(ANSI,'')).slice(-200000);logShow()}logPos=j.pos}catch(e){}}
logTimer=setTimeout(logPoll,1500)}
function logPause(){logPaused=!logPaused;$('lpause').textContent=logPaused?'▶ Reprendre':'⏸ Pause';if(!logPaused)logPoll()}
$('lerr').onchange=logShow;
function logDl(){const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([logTxt],{type:'text/plain'}));a.download='duskdawnradio-'+new Date().toISOString().slice(0,19)+'.log';a.click()}
function ko(b){return Math.round(b/1024)+' ko'}
async function sysinfo(){try{sys=await (await fetch('/api/sysinfo')).json();const w=sys.wifi;
$('sysinfo').innerHTML=row('Version',esc(sys.version)+' ('+esc(sys.build)+')')+row('Dernier démarrage',esc(sys.resetReason))+row('Allumée depuis',dur(sys.uptime))+
row('Puce',esc(sys.chip))+row('Codec audio',esc(sys.audioCodec))+row('Flash',(sys.flashSize>>20)+' Mo, firmware '+ko(sys.sketchSize)+' / '+ko(sys.sketchSpace)+(sys.partition?' ('+esc(sys.partition)+')':''))+
row('RAM interne',ko(sys.heapFree)+' libres, minimum '+ko(sys.heapMin)+', plus gros bloc '+ko(sys.heapMaxBlock))+
row('PSRAM',ko(sys.psramFree)+' libres sur '+ko(sys.psramSize)+', minimum '+ko(sys.psramMin))+row('Stockage',ko(sys.fsUsed)+' / '+ko(sys.fsTotal))+
row('WiFi',esc(w.ssid)+' canal '+w.channel+', '+w.rssi+' dBm')+row('IP / passerelle',esc(w.ip)+' / '+esc(w.gateway))+row('DNS',esc(w.dns0)+' / '+esc(w.dns1))+
row('MAC / nom',esc(w.mac)+' / '+esc(w.hostname))+row('SDK',esc(sys.sdk))}catch(e){}}
function copySys(){navigator.clipboard.writeText(JSON.stringify(sys,null,1)).then(()=>toast('État copié'))}
let otaTimer;
function otaShow(o){const st={idle:'',checking:'Vérification…',uptodate:'À jour ✔',available:'Nouvelle version disponible',downloading:'Téléchargement…',ready:'Installation, la carte redémarre…',error:'Erreur'}[o.state]||o.state;
$('otainfo').innerHTML=row('Version installée',esc(o.local))+(o.remote?row('Version publiée',esc(o.remote)):'')+(st?row('État',esc(st)+(o.error?' : '+esc(o.error):'')):'')+(o.supported?'':row('⚠','Flash USB nécessaire une fois (nouvelle organisation de la mémoire)'));
$('otainst').hidden=o.state!='available';$('otabar').hidden=o.state!='downloading';$('otafill').style.width=(o.progress||0)+'%';
clearTimeout(otaTimer);if(['checking','downloading','ready'].includes(o.state))otaTimer=setTimeout(otaPoll,1000)}
async function otaPoll(){try{otaShow(await (await fetch('/api/update')).json())}catch(e){otaTimer=setTimeout(otaPoll,3000)}}
function ota(a){post('/api/update',{action:a},true).then(()=>setTimeout(otaPoll,300))}
function otaUpload(){const f=$('otafile').files[0];if(!f)return toast('Choisis un fichier .bin');const fd=new FormData();fd.append('firmware',f,f.name);
const x=new XMLHttpRequest();x.open('POST','/api/update/upload');$('otabar').hidden=false;
x.upload.onprogress=e=>{if(e.lengthComputable)$('otafill').style.width=Math.round(e.loaded*100/e.total)+'%'};
x.onload=()=>{let j={};try{j=JSON.parse(x.responseText)}catch(e){}if(x.status==200){toast('Firmware reçu, installation et redémarrage…')}else{toast('Erreur : '+(j.error||x.status));$('otabar').hidden=true}};
x.onerror=()=>toast('Envoi interrompu');x.send(fd)}
function saveSt(){const st=[...document.querySelectorAll('#stations .st')].map(d=>({name:d.children[0].value,url:d.children[1].value,icon:d.children[2].value})).filter(s=>s.url);post('/api/config',{profile:P(),stations:st}).then(loadCfg)}
function saveCfg(){const d={hostname:$('hostname').value,tz:$('tz').value,ntpServer:$('ntpServer').value,ledCount:+$('ledCount').value,ledBrightness:+$('ledBrightness').value};
if($('apPass').value){if($('apPass').value.length<8)return toast('8 caractères minimum');d.apPass=$('apPass').value}
post('/api/config',d).then(loadCfg)}
const TZN={'CET-1CEST,M3.5.0,M10.5.0/3':'Europe/Paris','WET0WEST,M3.5.0/1,M10.5.0':'Europe/Lisbon','EST5EDT,M3.2.0,M11.1.0':'America/New_York','UTC0':'UTC'};
async function loadCfg(){cfg=await (await fetch('/api/config')).json();cfg.tzName=TZN[cfg.tz];
['hostname','ntpServer','ledCount','ledBrightness'].forEach(k=>$(k).value=cfg[k]);
if(![...$('tz').options].some(o=>o.value==cfg.tz))$('tz').add(new Option(cfg.tz,cfg.tz));$('tz').value=cfg.tz;
renderProfiles();$('ssid').value=cfg.wifiSsid||'';$('stations').innerHTML='';prof().stations.forEach(s=>stRow(s.name,s.url,s.icon));renderStations();
const ps=$('podsel').value;$('podsel').innerHTML=prof().podcasts.map((p,i)=>`<option value="${i}">${esc(p.name)}</option>`).join('');if(ps!==''&&ps<prof().podcasts.length)$('podsel').value=ps;
renderPodList();$('pods').innerHTML='';prof().podcasts.forEach(p=>podRow(p.name,p.url,p.icon));
$('alarms').innerHTML='';prof().alarms.forEach(alarmRow);['snoozeMin','rampSec','alarmTimeoutMin'].forEach(k=>$(k).value=cfg[k]);$('sunmin').value=cfg.sunsetMin;setTimeout(findIcons,3000)}
loadCfg();status();setInterval(status,2000);setInterval(tick,1000);
</script></body></html>)rawliteral";
