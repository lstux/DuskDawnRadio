#pragma once
// Interface web embarquée (une seule page, sans dépendance externe : marche hors Internet).
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#12141c">
<title>DuskDawnRadio</title>
<style>
:root{--bg:#0f1117;--card:#191c26;--card2:#222634;--line:#2c3142;--fg:#eceef4;--mut:#8f96a8;--acc:#ffa94d;--acc2:#ff6b8b;--bad:#ff6b6b;--ok:#5fd08a;
--grad:linear-gradient(135deg,#ffa94d,#ff6b8b);--r:18px;--nav:64px}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html{scroll-behavior:smooth}
body{margin:0;font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;background:var(--bg);color:var(--fg);font-size:16px;
padding-bottom:calc(var(--nav) + 84px + env(safe-area-inset-bottom))}
main{padding:0 14px;max-width:720px;margin:auto}
section{display:none;animation:fade .2s}section.on{display:block}
@keyframes fade{from{opacity:0;transform:translateY(4px)}to{opacity:1;transform:none}}
h1{font-size:1.5em;margin:18px 4px 12px;font-weight:700}
h2{font-size:1.05em;margin:0 0 12px;font-weight:600;display:flex;align-items:center;gap:8px}
.card{background:var(--card);border-radius:var(--r);padding:16px;margin-bottom:14px;border:1px solid var(--line)}
.mut{color:var(--mut);font-size:.88em}.ok{color:var(--ok)}.bad{color:var(--bad)}
label{display:block;margin:12px 0 6px;color:var(--mut);font-size:.88em}
input,select{width:100%;padding:11px 12px;border-radius:12px;border:1px solid var(--line);background:#0c0e14;color:var(--fg);font-size:1em;outline:none}
input:focus,select:focus{border-color:var(--acc)}
input[type=checkbox]{width:auto}input[type=color]{height:48px;padding:4px}
input[type=range]{-webkit-appearance:none;appearance:none;padding:0;height:6px;border:0;border-radius:3px;background:var(--line);margin:12px 0}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:22px;height:22px;border-radius:50%;background:#fff;box-shadow:0 1px 4px #0008;cursor:pointer}
input[type=range]::-moz-range-thumb{width:22px;height:22px;border:0;border-radius:50%;background:#fff}
input[type=range]:disabled::-webkit-slider-thumb{width:0}
button{font:inherit;cursor:pointer}
.b{background:var(--grad);color:#1a1006;border:0;border-radius:12px;padding:11px 16px;font-weight:600;margin-top:12px}
.b.s{background:var(--card2);color:var(--fg);font-weight:500;border:1px solid var(--line)}
.b:active,.tile:active,.chip:active{transform:scale(.97)}
.row{display:flex;gap:8px;align-items:center}.wrap{flex-wrap:wrap}.grow{flex:1;min-width:0}
table{width:100%;border-collapse:collapse}td{padding:7px 0;vertical-align:top;border-bottom:1px solid var(--line);font-size:.93em}
tr:last-child td{border:0}td:first-child{color:var(--mut);width:42%;padding-right:8px}
/* en-tête */
.hero{margin:0 -14px 14px;padding:26px 18px 20px;text-align:center;background:radial-gradient(120% 90% at 50% 0%,#3a2a4d 0%,#1b1d2c 55%,var(--bg) 100%)}
#clock{font-size:4.2em;font-weight:200;letter-spacing:2px;line-height:1}#date{color:#c9c3d8;margin-top:6px;text-transform:capitalize}
#nextal{display:inline-block;margin-top:10px;padding:6px 12px;border-radius:20px;background:#ffffff14;font-size:.9em}#nextal:empty{display:none}
#profs{display:flex;gap:8px;justify-content:center;flex-wrap:wrap;margin-top:14px}
.pf{background:#ffffff14;color:var(--fg);border:1px solid transparent;border-radius:20px;padding:7px 16px}
.pf.on{background:var(--grad);color:#1a1006;font-weight:600}
/* lecteur */
.now{display:flex;gap:14px;align-items:center}
.now .ico{width:72px;height:72px;border-radius:16px;font-size:30px}
#now{font-size:1.15em;font-weight:600;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
#nowsub{white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.ctrl{display:flex;justify-content:center;align-items:center;gap:14px;margin-top:14px}
.rb{width:48px;height:48px;border-radius:50%;border:1px solid var(--line);background:var(--card2);color:var(--fg);font-size:1.1em;display:flex;align-items:center;justify-content:center}
.rb.big{width:64px;height:64px;font-size:1.5em;background:var(--grad);color:#1a1006;border:0;box-shadow:0 6px 18px #ff8a5a40}
.vol{display:flex;align-items:center;gap:10px;margin-top:8px}.vol span{min-width:42px;text-align:right;color:var(--mut);font-size:.9em}
/* tuiles radios / podcasts */
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(102px,1fr));gap:10px}
.tile{background:var(--card2);border:1px solid var(--line);border-radius:16px;padding:12px 8px;text-align:center;cursor:pointer;position:relative;transition:transform .1s}
.tile .ico{width:64px;height:64px;border-radius:14px;font-size:26px;margin:0 auto 8px;display:flex}
.tile .nm{font-size:.85em;line-height:1.25;display:-webkit-box;-webkit-line-clamp:2;-webkit-box-orient:vertical;overflow:hidden}
.tile.cur{border-color:var(--acc);box-shadow:0 0 0 1px var(--acc) inset}
.tile.cur::after{content:"";position:absolute;top:8px;right:8px;width:9px;height:9px;border-radius:50%;background:var(--acc);animation:pulse 1.2s infinite}
@keyframes pulse{50%{opacity:.25}}
.ico{width:40px;height:40px;border-radius:10px;object-fit:cover;flex:none;display:inline-flex;align-items:center;justify-content:center;font-weight:700;font-size:18px;color:#fff;background:#2a2f3d}
.ep{display:flex;gap:12px;align-items:center;padding:12px 4px;border-bottom:1px solid var(--line);cursor:pointer}.ep:last-child{border:0}
.ep .pl{width:34px;height:34px;border-radius:50%;background:var(--card2);display:flex;align-items:center;justify-content:center;flex:none;color:var(--acc)}
.ep:hover{background:#ffffff06}
.it{padding:10px;border-bottom:1px solid var(--line);cursor:pointer}
.st{display:grid;grid-template-columns:1fr 1.4fr auto;gap:6px;margin-bottom:8px;padding-bottom:8px;border-bottom:1px dashed var(--line)}
.st input:nth-child(3){grid-column:1/3}.st button{margin:0;grid-row:1/3;grid-column:3}
.net{padding:12px 6px;border-bottom:1px solid var(--line);cursor:pointer;display:flex;gap:8px}.net:hover{background:#ffffff08}
/* interrupteurs */
.sw{position:relative;display:inline-block;width:52px;height:30px;flex:none;margin:0}
.sw input{opacity:0;width:0;height:0}
.sw span{position:absolute;inset:0;background:var(--line);border-radius:30px;transition:.2s;cursor:pointer}
.sw span::before{content:"";position:absolute;width:24px;height:24px;left:3px;top:3px;border-radius:50%;background:#fff;transition:.2s}
.sw input:checked+span{background:var(--acc)}.sw input:checked+span::before{transform:translateX(22px)}
/* réveils */
.al{background:var(--card2);border:1px solid var(--line);border-radius:16px;padding:12px 14px;margin-bottom:10px}
.al.off{opacity:.6}
.atime{width:auto!important;font-size:2em!important;font-weight:300;background:none!important;border:0!important;padding:0!important;color:var(--fg)}
.days{display:flex;gap:5px;margin-top:10px}
.days label{margin:0;flex:1;text-align:center;background:#0c0e14;border:1px solid var(--line);border-radius:10px;padding:7px 0;color:var(--fg);cursor:pointer;font-size:.9em}
.days input{display:none}.days label:has(input:checked){background:var(--acc);color:#1a1006;border-color:var(--acc);font-weight:600}
details{margin-top:8px}summary{color:var(--mut);cursor:pointer;font-size:.9em;padding:6px 0}
/* lumière */
.lamp{width:150px;height:150px;border-radius:50%;margin:6px auto 14px;border:4px solid var(--line);transition:.3s}
.sws{display:flex;gap:10px;justify-content:center;flex-wrap:wrap}
.swc{width:46px;height:46px;border-radius:50%;border:2px solid #fff3;cursor:pointer}
/* navigation et lecteur réduit */
nav.tabs{position:fixed;left:0;right:0;bottom:0;height:calc(var(--nav) + env(safe-area-inset-bottom));padding-bottom:env(safe-area-inset-bottom);
background:#141720f0;backdrop-filter:blur(10px);border-top:1px solid var(--line);display:flex;justify-content:center;z-index:10}
nav.tabs button{flex:1;max-width:120px;background:none;border:0;color:var(--mut);display:flex;flex-direction:column;align-items:center;justify-content:center;gap:3px;font-size:.7em}
nav.tabs button i{font-style:normal;font-size:1.6em;line-height:1;filter:grayscale(1);opacity:.7}
nav.tabs button.on{color:var(--acc)}nav.tabs button.on i{filter:none;opacity:1}
#mini{position:fixed;left:10px;right:10px;bottom:calc(var(--nav) + 8px + env(safe-area-inset-bottom));max-width:700px;margin:auto;z-index:9;
background:#262a39f5;backdrop-filter:blur(10px);border:1px solid var(--line);border-radius:16px;padding:8px 10px;display:flex;gap:10px;align-items:center;box-shadow:0 8px 24px #0008}
#mini[hidden]{display:none}#mini .grow{cursor:pointer}#minititle{font-weight:600;font-size:.92em;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
#minisub{font-size:.8em;color:var(--mut);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}#mini .rb{width:42px;height:42px}
.seg{display:flex;gap:4px;background:var(--card);padding:4px;border-radius:14px;margin:4px 0 14px;border:1px solid var(--line);overflow-x:auto}
.seg button{flex:1;background:none;border:0;color:var(--mut);padding:9px 10px;border-radius:10px;white-space:nowrap}
.seg button.on{background:var(--card2);color:var(--fg);font-weight:600}
.sub{display:none}.sub.on{display:block}
#banner{position:sticky;top:0;z-index:11;margin:0 -14px 12px;padding:14px 18px;background:var(--grad);color:#1a1006}
#bantxt{font-size:1.15em;font-weight:600}#banner .b{margin-top:10px;background:#1a1006;color:#fff}#banner .b.s{background:#ffffff55;color:#1a1006;border:0}
#toast{position:fixed;bottom:calc(var(--nav) + 90px);left:50%;transform:translateX(-50%);background:#2c3142;padding:11px 18px;border-radius:12px;display:none;z-index:20;box-shadow:0 6px 20px #0008;max-width:90vw}
.chips{display:flex;gap:8px;flex-wrap:wrap;margin-top:4px}.chip{background:var(--card2);border:1px solid var(--line);border-radius:20px;padding:6px 12px;font-size:.85em}
.quick{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.qa{background:var(--card2);border:1px solid var(--line);border-radius:16px;padding:14px;display:flex;align-items:center;gap:10px;cursor:pointer;color:var(--fg);text-align:left}
.qa i{font-style:normal;font-size:1.5em}.qa.on{border-color:var(--acc)}
pre#logbox{height:55vh;overflow:auto;background:#07080c;padding:10px;border-radius:12px;font-size:11px;white-space:pre-wrap;word-break:break-all;margin-top:10px;border:1px solid var(--line)}
@media(min-width:760px){.hero{border-radius:0 0 28px 28px}#clock{font-size:5em}}
</style></head><body>
<main>
<div id="banner" hidden><div id="bantxt"></div><div class="row"><button class="b s" id="bsnooze" onclick="alarm('snooze')">💤 Snooze</button>
<button class="b" onclick="alarm('stop')">Arrêter</button></div></div>

<section id="etat" class="on">
<div class="hero"><div id="clock">--:--</div><div id="date"></div><div id="nextal"></div><div id="profs"></div></div>
<div class="card" id="player"><div class="now"><span id="nowico"><span class="ico">♪</span></span><div class="grow"><div id="now">Arrêté</div><div id="nowsub" class="mut"></div></div></div>
<div id="prog" hidden><input type="range" id="pos" min="0" max="1" value="0" disabled><div class="row mut" style="justify-content:space-between;margin-top:-6px"><span id="postxt"></span>
<span id="seek" hidden><button class="b s" style="margin:0;padding:6px 10px" onclick="act('seek',-30)">−30 s</button> <button class="b s" style="margin:0;padding:6px 10px" onclick="act('seek',30)">+30 s</button></span></div></div>
<div class="ctrl"><button class="rb" onclick="act('prev')" title="Précédente">⏮</button><button class="rb big" id="bplay" onclick="act('toggle')">▶</button>
<button class="rb" onclick="act('pause')" title="Pause">⏯</button><button class="rb" onclick="act('next')" title="Suivante">⏭</button></div>
<div class="vol"><span>🔈</span><input type="range" id="vol" min="0" max="100" class="grow"><span id="voltxt"></span></div></div>
<div class="quick"><button class="qa" id="qlamp" onclick="$('lon').checked=!$('lon').checked;light();qlampShow()"><i>💡</i><div><div>Lampe</div><div class="mut" id="qlampt">éteinte</div></div></button>
<button class="qa" onclick="sunsetBtn()"><i>🌙</i><div><div>Crépuscule</div><div class="mut" id="qsunt">s'endormir</div></div></button></div>
<div class="chips" id="chips" style="margin:14px 2px"></div>
</section>

<section id="radio"><h1>Radios</h1><div class="card"><div id="stlist" class="grid"></div></div>
<div class="card"><button class="b s" style="margin:0;width:100%" onclick="$('stedit').hidden=!$('stedit').hidden">✏️ Modifier la liste</button>
<div id="stedit" hidden><p class="mut">Nom, adresse du flux, et si tu veux l'adresse d'une image pour l'icône (sinon elle est cherchée toute seule).</p>
<div id="stations" style="margin-top:12px"></div><div class="row"><button class="b s" onclick="addSt()">+ Ajouter</button>
<button class="b" onclick="saveSt()">Enregistrer</button></div></div></div></section>

<section id="pod"><h1>Podcasts</h1><select id="podsel" hidden></select>
<div class="card"><div id="podlist" class="grid"></div></div>
<div class="card" id="epcard"><div class="row"><h2 class="grow" id="eptitle" style="margin:0">Épisodes</h2><button class="b s" style="margin:0;padding:8px 12px" onclick="loadPod(true)" title="Actualiser">⟳</button></div>
<div id="eps" style="margin-top:6px"><p class="mut">Choisis un podcast.</p></div></div>
<div class="card"><button class="b s" style="margin:0;width:100%" onclick="$('podedit').hidden=!$('podedit').hidden">✏️ Modifier mes flux</button>
<div id="podedit" hidden><p class="mut">Colle l'adresse du flux RSS du podcast (lien « RSS » sur la page de l'émission). La pochette est lue dans le flux, ou colle l'adresse d'une image.</p>
<div id="pods"></div><div class="row"><button class="b s" onclick="podRow('','','')">+ Ajouter</button>
<button class="b" onclick="savePods()">Enregistrer</button></div></div></div></section>

<section id="rev"><h1>Réveils</h1><div id="alarms"></div>
<div class="row"><button class="b s" onclick="addAlarm()">+ Ajouter un réveil</button><button class="b" onclick="saveAlarms()">Enregistrer</button></div>
<div class="card" style="margin-top:18px"><h2>🌙 Crépuscule</h2><p class="mut">La lumière baisse doucement jusqu'à s'éteindre, et la musique en cours baisse avec elle puis s'arrête. Appui long sur KEY1 pour le lancer sans téléphone.</p>
<div class="row"><select id="sunmin" style="width:auto"><option>10</option><option>15</option><option>20</option><option selected>30</option><option>45</option><option>60</option></select><span>minutes</span></div>
<button class="b" id="bsunset" onclick="sunsetBtn()">🌙 Lancer le crépuscule</button><div id="sunsetinfo" class="mut" style="margin-top:8px"></div></div>
<div class="card"><h2>⚙️ Options du réveil</h2>
<label>Durée du snooze (minutes)</label><input type="number" id="snoozeMin" min="1" max="60">
<label>Montée du volume (secondes)</label><input type="number" id="rampSec" min="0" max="255">
<label>Arrêt automatique après (minutes)</label><input type="number" id="alarmTimeoutMin" min="1" max="240">
<button class="b" onclick="saveAlarmOpts()">Enregistrer</button></div></section>

<section id="lum"><h1>Lumière</h1><div class="card">
<div class="lamp" id="lprev"></div>
<div class="row" style="justify-content:space-between"><span>Lampe d'ambiance</span><label class="sw"><input type="checkbox" id="lon"><span></span></label></div>
<label>Intensité</label><input type="range" id="llev" min="1" max="255" value="160">
<label>Ambiances</label><div class="sws">
<button class="swc" style="background:#ff9329" title="Blanc chaud" onclick="preset('#ff9329')"></button>
<button class="swc" style="background:#ff3c00" title="Braise" onclick="preset('#ff3c00')"></button>
<button class="swc" style="background:#ffd9b0" title="Jour" onclick="preset('#ffd9b0')"></button>
<button class="swc" style="background:#ff5f9e" title="Rose" onclick="preset('#ff5f9e')"></button>
<button class="swc" style="background:#7a5cff" title="Violet" onclick="preset('#7a5cff')"></button>
<button class="swc" style="background:#3050ff" title="Nuit bleue" onclick="preset('#3050ff')"></button></div>
<label>Couleur personnalisée</label><input type="color" id="lcol" value="#ff9329"></div></section>

<section id="plus"><h1>Plus</h1>
<div class="seg"><button data-p="regl" class="on">Réglages</button><button data-p="wifi">WiFi</button><button data-p="log">Journal</button><button data-p="sys">Système</button></div>
<div class="sub on" id="regl"><div class="card"><h2><span>👥 Profils (<span id="pcount"></span>)</span></h2>
<p class="mut">Chaque profil a ses radios, ses podcasts et ses réveils. Tous les réveils de tous les profils sonnent ; le profil choisi sert aux touches de la carte.</p>
<label>Nom du profil affiché</label><div class="row"><input id="pname"><button class="b s" style="margin:0" onclick="renameProfile()">Renommer</button></div>
<div class="row wrap"><button class="b s" onclick="addProfile()">+ Nouveau profil</button><button class="b s" onclick="delProfile()">Supprimer ce profil</button></div></div>
<div class="card"><h2>🛠️ Réglages</h2>
<label>Nom sur le réseau (http://nom.local)</label><input id="hostname">
<label>Fuseau horaire</label><select id="tz">
<option value="CET-1CEST,M3.5.0,M10.5.0/3">Paris / Bruxelles / Genève</option>
<option value="WET0WEST,M3.5.0/1,M10.5.0">Lisbonne / Londres</option>
<option value="EST5EDT,M3.2.0,M11.1.0">Montréal / New York</option>
<option value="UTC0">UTC</option></select>
<label>Serveur NTP</label><input id="ntpServer">
<label>Nombre de LEDs (redémarre la carte)</label><input id="ledCount" type="number" min="1" max="300">
<label>Luminosité maximale des LEDs</label><input id="ledBrightness" type="range" min="1" max="255">
<label>Mot de passe du point d'accès (8 caractères min., vide = ouvert)</label><input id="apPass" type="password" placeholder="inchangé">
<div class="row wrap"><button class="b" onclick="saveCfg()">Enregistrer</button>
<button class="b s" onclick="syncTime()">Régler l'heure depuis ce téléphone</button>
<button class="b s" onclick="if(confirm('Redémarrer ?'))post('/api/reboot',{})">Redémarrer</button></div></div>
<div class="card"><h2>⬆️ Mise à jour du firmware</h2>
<p class="mut">Le nouveau firmware passe par la carte SD (DIP 1 et 3 sur ON), puis la carte redémarre et l'installe (environ 30 s). Tes réglages sont conservés.</p>
<table id="otainfo"></table><div id="otabar" hidden style="height:8px;background:var(--line);border-radius:4px;margin:10px 0"><div id="otafill" style="height:8px;width:0;background:var(--grad);border-radius:4px"></div></div>
<div class="row wrap"><button class="b s" onclick="ota('check')">Vérifier</button><button class="b" id="otainst" hidden onclick="if(confirm('Installer la nouvelle version ? La radio s\'arrête pendant la mise à jour.'))ota('install')">Installer</button></div>
<label>Ou envoyer un fichier firmware.bin</label><input type="file" id="otafile" accept=".bin"><button class="b s" onclick="otaUpload()">Envoyer et installer</button></div></div>
<div class="sub" id="wifi"><div class="card"><h2>📶 Connexion WiFi</h2>
<button class="b s" style="margin-top:0" onclick="scan()">Rechercher les réseaux</button><div id="nets"></div>
<label>Réseau (SSID)</label><input id="ssid"><label>Mot de passe</label><input id="pass" type="password">
<div class="row wrap"><button class="b" onclick="saveWifi()">Se connecter</button>
<button class="b s" onclick="if(confirm('Oublier le WiFi ?'))post('/api/wifi/forget',{})">Oublier le WiFi</button></div></div></div>
<div class="sub" id="log"><div class="card"><h2>📝 Journal de la carte</h2>
<div class="row wrap"><button class="b s" style="margin-top:0" id="lpause" onclick="logPause()">⏸ Pause</button>
<button class="b s" style="margin-top:0" onclick="navigator.clipboard.writeText(logTxt).then(()=>toast('Journal copié'))">Copier</button>
<button class="b s" style="margin-top:0" onclick="logDl()">Télécharger</button><button class="b s" style="margin-top:0" onclick="logTxt='';$('logbox').textContent=''">Effacer</button></div>
<div class="row" style="margin-top:12px"><label class="sw"><input type="checkbox" id="lerr"><span></span></label><span class="mut">Seulement les avertissements et erreurs</span></div>
<pre id="logbox"></pre></div></div>
<div class="sub" id="sys"><div class="card"><h2>📊 État</h2><table id="stat"></table></div>
<div class="card"><h2>🔍 État détaillé</h2><table id="sysinfo"></table><div class="row wrap"><button class="b s" onclick="sysinfo()">Actualiser</button>
<button class="b s" onclick="copySys()">Copier l'état</button></div></div></div>
</section>
</main>
<div id="mini" hidden><span id="miniico"></span><div class="grow" onclick="go('etat')"><div id="minititle"></div><div id="minisub"></div></div><button class="rb big" id="minibtn" style="width:42px;height:42px;font-size:1.1em" onclick="act('toggle')">■</button></div>
<nav class="tabs">
<button data-t="etat" class="on"><i>🏠</i>Accueil</button><button data-t="radio"><i>📻</i>Radios</button><button data-t="pod"><i>🎙️</i>Podcasts</button>
<button data-t="rev"><i>⏰</i>Réveils</button><button data-t="lum"><i>💡</i>Lumière</button><button data-t="plus"><i>⚙️</i>Plus</button>
</nav>
<div id="toast"></div>
<script>
const $=id=>document.getElementById(id);let cfg={profiles:[{stations:[],podcasts:[],alarms:[]}],activeProfile:0},offset=0,tmr;
const P=()=>cfg.activeProfile||0,prof=()=>cfg.profiles[P()]||cfg.profiles[0];
function toast(m){const t=$('toast');t.textContent=m;t.style.display='block';clearTimeout(tmr);tmr=setTimeout(()=>t.style.display='none',3000)}
async function post(u,d,quiet){try{const r=await fetch(u,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(d)});
const j=await r.json();if(!r.ok)throw j.error||r.status;if(!quiet||j.reboot)toast(j.reboot?'Enregistré, redémarrage…':'Enregistré');return j}catch(e){toast('Erreur : '+e)}}
let tab='etat',subp='regl';
function go(t){tab=t;document.querySelectorAll('nav.tabs button').forEach(e=>e.classList.toggle('on',e.dataset.t==t));
document.querySelectorAll('main>section').forEach(e=>e.classList.toggle('on',e.id==t));window.scrollTo(0,0);
if(t=='pod'&&$('podsel').value!=='')loadPod(false);if(t=='plus')sub(subp);if(pl.volume!==undefined)showPlayer(pl)}
function sub(p){subp=p;document.querySelectorAll('.seg button').forEach(e=>e.classList.toggle('on',e.dataset.p==p));
document.querySelectorAll('.sub').forEach(e=>e.classList.toggle('on',e.id==p));if(p=='log')logPoll();if(p=='sys')sysinfo();if(p=='regl')otaPoll()}
document.querySelectorAll('nav.tabs button').forEach(b=>b.onclick=()=>go(b.dataset.t));
document.querySelectorAll('.seg button').forEach(b=>b.onclick=()=>sub(b.dataset.p));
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
$('chips').innerHTML=`<span class="chip">${w.mode=='station'?'📶 '+esc(w.ssid)+(w.rssi?' · '+w.rssi+' dBm':''):w.mode=='ap'?'📡 Point d\'accès':'📶 Connexion…'}</span>`+
`<span class="chip">${s.timeValid?(s.ntpSynced?'🕒 Heure à jour':'🕒 Heure valide'):'⚠️ Heure non réglée'}</span>`+(s.temperature!==undefined?`<span class="chip">🌡️ ${s.temperature.toFixed(1)} °C</span>`:'');
showPlayer(s.player);showAlarm(s.alarm);
if(!document.activeElement||!document.activeElement.closest('#lum')){$('lon').checked=s.light.on;$('lcol').value=s.light.color.toLowerCase();$('llev').value=s.light.level;lampShow()}
}catch(e){}}
function tick(){if(offset===null){$('clock').textContent='--:--';$('date').textContent='Heure non réglée';return}
const d=new Date(Date.now()+offset);const tz=cfg.tzName;
$('clock').textContent=d.toLocaleTimeString('fr-FR',{hour:'2-digit',minute:'2-digit',timeZone:tz});
$('date').textContent=d.toLocaleDateString('fr-FR',{weekday:'long',day:'numeric',month:'long',timeZone:tz})}
function syncTime(){post('/api/time',{epoch:Math.floor(Date.now()/1000)}).then(status)}
function lampShow(){const on=$('lon').checked,c=$('lcol').value,l=$('llev').value/255;
$('lprev').style.background=on?c:'#1a1d27';$('lprev').style.boxShadow=on?`0 0 ${20+40*l}px ${4+12*l}px ${c}99`:'none';$('lprev').style.opacity=on?.45+.55*l:1;qlampShow()}
function qlampShow(){const on=$('lon').checked;$('qlamp').classList.toggle('on',on);$('qlampt').textContent=on?'allumée':'éteinte'}
let lt;function light(){lampShow();clearTimeout(lt);lt=setTimeout(()=>post('/api/light',{on:$('lon').checked,color:$('lcol').value,level:+$('llev').value}),150)}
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
const key=cur?cur.name+'|'+(cur.icon||''):'';if(key!=nowIcoKey){nowIcoKey=key;$('nowico').innerHTML=cur?ico(cur.name,cur.icon):'<span class="ico">♪</span>';$('miniico').innerHTML=cur?ico(cur.name,cur.icon):'<span class="ico">♪</span>'}
$('now').textContent=on?(p.title||'Lecture'):'Arrêté';
$('nowsub').textContent=p.error?('⚠ '+p.error):on?[p.paused?'En pause':(p.running?'':'Connexion…'),p.streamTitle,p.codec&&p.bitrate?p.codec.toUpperCase()+' '+Math.round(p.bitrate/1000)+' kb/s':''].filter(x=>x).join(' · '):'';
$('bplay').textContent=on?'■':'▶';$('minibtn').textContent=on?'■':'▶';
$('mini').hidden=!on||tab=='etat';$('minititle').textContent=$('now').textContent;$('minisub').textContent=$('nowsub').textContent;
const pod=on&&p.source=='podcast'&&p.duration>0;$('prog').hidden=!pod;$('seek').hidden=!(on&&p.source=='podcast');
if(pod){$('pos').max=p.duration;$('pos').value=p.position;$('postxt').textContent=hms(p.position)+' / '+hms(p.duration)}
if(document.activeElement!==$('vol')){$('vol').value=p.volume}$('voltxt').textContent=p.volume+' %';
document.querySelectorAll('#stlist .tile').forEach((e,i)=>e.classList.toggle('cur',on&&p.source=='radio'&&p.station==i&&p.profile==P()))}
let vt;$('vol').oninput=()=>{$('voltxt').textContent=$('vol').value+' %';clearTimeout(vt);vt=setTimeout(()=>act('volume',+$('vol').value),120)};
function renderStations(){$('stlist').innerHTML=prof().stations.map((s,i)=>`<div class="tile" data-i="${i}">${ico(s.name,s.icon)}<div class="nm">${esc(s.name)}</div></div>`).join('')||'<p class="mut">Aucune station.</p>';
document.querySelectorAll('#stlist .tile').forEach(e=>e.onclick=()=>post('/api/player',{action:'station',profile:P(),index:+e.dataset.i},true).then(status));if(pl.volume!==undefined)showPlayer(pl)}
function podRow(n,u,ic){const d=document.createElement('div');d.className='st';
d.innerHTML='<input placeholder="Nom"><input placeholder="URL du flux RSS"><input placeholder="Icône (facultatif)"><button class="b s">✕</button>';
d.children[0].value=n||'';d.children[1].value=u||'';d.children[2].value=ic||'';d.children[3].onclick=()=>d.remove();$('pods').appendChild(d)}
function renderPodList(){$('podlist').innerHTML=prof().podcasts.map((p,i)=>`<div class="tile${$('podsel').value==i?' cur':''}" data-i="${i}">${ico(p.name,p.icon)}<div class="nm">${esc(p.name)}</div></div>`).join('')||'<p class="mut">Aucun podcast.</p>';
document.querySelectorAll('#podlist .tile').forEach(e=>e.onclick=()=>{$('podsel').value=e.dataset.i;renderPodList();loadPod(false);$('epcard').scrollIntoView({behavior:'smooth'})})}
function savePods(){const p=[...document.querySelectorAll('#pods .st')].map(d=>({name:d.children[0].value,url:d.children[1].value,icon:d.children[2].value})).filter(s=>s.url);post('/api/config',{profile:P(),podcasts:p}).then(loadCfg)}
let podTimer;
async function loadPod(refresh){clearTimeout(podTimer);podBusy=true;const i=$('podsel').value;if(i===''){podBusy=false;$('eps').innerHTML='<p class="mut">Choisis un podcast.</p>';return}
try{const j=await (await fetch('/api/podcast?p='+P()+'&i='+i+(refresh?'&refresh=1':''))).json();
if(j.state=='loading'||j.state=='idle'){$('eps').innerHTML='<p class="mut">Chargement du flux…</p>';podTimer=setTimeout(()=>loadPod(false),1500);return}
podBusy=false;if(j.image&&!prof().podcasts[i].icon){prof().podcasts[i].icon=j.image;renderPodList()}
if(j.state=='error'&&!j.episodes){$('eps').innerHTML='<p class="bad">'+esc(j.error)+'</p>';return}
$('eptitle').textContent=j.title||prof().podcasts[i].name;
$('eps').innerHTML=(j.episodes||[]).map((e,k)=>`<div class="ep" data-k="${k}"><span class="pl">▶</span><div class="grow"><div>${esc(e.title)}</div><div class="mut">${esc((e.date||'').replace(/ \d\d:\d\d:\d\d.*$/,''))}${e.duration?' · '+esc(e.duration):''}</div></div></div>`).join('');
document.querySelectorAll('#eps .ep').forEach(e=>e.onclick=()=>{nowPod=prof().podcasts[i];post('/api/podcast/play',{p:P(),i:+i,ep:+e.dataset.k},true).then(status)})
}catch(e){podBusy=false;$('eps').innerHTML='<p class="bad">Erreur de chargement</p>'}}
$('podsel').onchange=()=>loadPod(false);
const DN=['L','M','M','J','V','S','D'];
function srcOptions(sel){const o=[];prof().stations.forEach((s,i)=>o.push([`radio:${i}`,'📻 '+s.name]));prof().podcasts.forEach((p,i)=>o.push([`podcast:${i}`,'🎙 '+p.name+' (dernier épisode)']));o.push(['bip','🔔 Bips']);
return o.map(([v,t])=>`<option value="${v}"${v==sel?' selected':''}>${esc(t)}</option>`).join('')}
function alarmRow(a,i){const d=document.createElement('div');d.className='al';
d.innerHTML=`<div class="row"><input type="time" class="atime" value="${String(a.hour).padStart(2,'0')}:${String(a.minute).padStart(2,'0')}"><div class="grow"></div>
<label class="sw"><input type="checkbox" class="aen"${a.enabled?' checked':''}><span></span></label></div>
<div class="days">${DN.map((n,k)=>`<label><input type="checkbox" data-k="${k}"${a.days&(1<<k)?' checked':''}>${n}</label>`).join('')}</div>
<p class="mut" style="margin:6px 0 0">Aucun jour coché : une seule fois.</p>
<details><summary>Son, aurore, volume…</summary>
<label>Son</label><select class="asrc">${srcOptions(a.source)}</select>
<label>Aurore avant l'heure</label><select class="asun">${[0,10,15,20,30,45,60].map(m=>`<option value="${m}"${m==a.sunrise?' selected':''}>${m?m+' min':'sans aurore'}</option>`).join('')}</select>
<label>Volume du réveil <span class="avt">${a.volume} %</span></label><input type="range" class="avol" min="1" max="100" value="${a.volume}">
<div class="row wrap"><button class="b s atest">Tester (aurore en 1 min)</button><button class="b s adel">🗑 Supprimer</button></div></details>`;
const aen=d.querySelector('.aen');d.classList.toggle('off',!a.enabled);aen.onchange=()=>d.classList.toggle('off',!aen.checked);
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
$('bsunset').textContent=a.sunset?'Arrêter le crépuscule':'🌙 Lancer le crépuscule';$('qsunt').textContent=a.sunset?'extinction dans '+hms(a.sunsetLeft):"s'endormir";$('sunsetinfo').textContent=a.sunset?'Extinction dans '+hms(a.sunsetLeft):'';
$('nextal').textContent=a.next?'⏰ Prochain réveil '+new Date(a.next*1000).toLocaleString('fr-FR',{weekday:'long',hour:'2-digit',minute:'2-digit',timeZone:cfg.tzName})+(a.nextProfile&&cfg.profiles.length>1?' ('+a.nextProfile+')':''):''}
function renderProfiles(){$('profs').innerHTML=cfg.profiles.map((p,i)=>`<button class="pf${i==P()?' on':''}" data-i="${i}">${esc(p.name)}</button>`).join('');
document.querySelectorAll('.pf').forEach(b=>b.onclick=()=>{if(+b.dataset.i==P())return;post('/api/config',{activeProfile:+b.dataset.i},true).then(loadCfg)});
$('pname').value=prof().name;$('pcount').textContent=cfg.profiles.length}
function renameProfile(){if($('pname').value)post('/api/config',{profile:P(),name:$('pname').value}).then(loadCfg)}
function addProfile(){const n=prompt('Nom du nouveau profil ?');if(n)post('/api/config',{addProfile:n}).then(loadCfg)}
function delProfile(){if(cfg.profiles.length<2)return toast('Il faut garder au moins un profil');if(confirm('Supprimer le profil '+prof().name+' (radios, podcasts et réveils) ?'))post('/api/config',{deleteProfile:P()}).then(loadCfg)}
let logPos=0,logTxt='',logPaused=false,logTimer,sys={};
const ANSI=/\x1b\[[0-9;]*m/g;
function logShow(){const f=$('lerr').checked?logTxt.split('\n').filter(l=>/\]\[[WE]\]|\bE \(|\bW \(/.test(l)).join('\n'):logTxt;const b=$('logbox');const atEnd=b.scrollTop+b.clientHeight>=b.scrollHeight-20;b.textContent=f;if(atEnd)b.scrollTop=b.scrollHeight}
async function logPoll(){clearTimeout(logTimer);if(!logPaused&&tab=='plus'&&$('log').classList.contains('on')){try{const j=await (await fetch('/api/log?since='+logPos)).json();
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
function otaShow(o){const st={idle:'',checking:'Vérification…',uptodate:'À jour ✔',available:'Nouvelle version disponible',downloading:'Téléchargement…',ready:'Installation, la carte redémarre…',error:'Erreur'}[o.state]??o.state;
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
