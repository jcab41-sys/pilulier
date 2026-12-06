// Page web du pilulier (fichier séparé pour l'IDE Arduino)
#pragma once
#include <Arduino.h>
const char PAGE[] PROGMEM = R"HTML(<!doctype html><html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Pilulier</title>
<style>
body{font-family:system-ui,sans-serif;margin:0;background:#f3f5f8;color:#1c2430}
header{background:#2b6cb0;color:#fff;padding:12px 16px;font-size:20px;font-weight:700}
nav{display:flex;background:#fff;border-bottom:1px solid #dde3ea;position:sticky;top:0}
nav button{flex:1;border:0;background:none;padding:12px 4px;font-size:15px;color:#555}
nav button.on{color:#2b6cb0;border-bottom:3px solid #2b6cb0;font-weight:700}
section{display:none;padding:14px}section.on{display:block}
.carte{background:#fff;border-radius:12px;padding:14px;margin-bottom:12px;box-shadow:0 1px 3px #0001}
h3{margin:0 0 8px}label{display:block;margin:8px 0 4px;font-size:14px;color:#555}
input,textarea,select{width:100%;box-sizing:border-box;padding:9px;border:1px solid #c9d2dc;border-radius:8px;font-size:16px}
textarea{min-height:70px}
.btn{display:inline-block;background:#2b6cb0;color:#fff;border:0;border-radius:8px;padding:11px 14px;font-size:16px;margin:4px 4px 0 0}
.btn.gris{background:#718096}.btn.vert{background:#2f855a}
.ligne{display:flex;gap:8px;align-items:center}.ligne>*{flex:1}
.grille{display:grid;grid-template-columns:repeat(3,1fr);gap:6px}
.case{background:#edf2f7;border-radius:8px;padding:6px;font-size:13px;cursor:pointer}
.case.pris{background:#c6f6d5}.case b{display:block}
small{color:#777}
.cvue{display:grid;grid-template-columns:repeat(4,1fr);gap:6px;margin:12px 0}
.cvue button{border:2px solid #c9d2dc;background:#fff;border-radius:10px;padding:10px 2px;font-size:15px;font-weight:700}
.cvue button.on{border-color:#2b6cb0;background:#ebf4ff;color:#2b6cb0}
.reg{background:#f7fafc;border-radius:12px;padding:10px;margin:8px 0}
.reg .t{font-weight:700}.reg .t b{float:right;color:#2b6cb0;font-size:18px}
.reg input[type=range]{width:100%;margin:12px 0;accent-color:#2b6cb0;height:28px;padding:0;border:0}
.pm{display:grid;grid-template-columns:repeat(4,1fr);gap:6px}
.pm button{border:0;background:#2b6cb0;color:#fff;border-radius:10px;padding:12px 0;font-size:18px;font-weight:700}
#gros{color:#fff;text-align:center;border-radius:20px;padding:20px 16px;margin-bottom:12px}
#gros .g{font-size:28px;font-weight:800}#gros .m{font-size:19px;font-weight:600;margin-top:4px}
#gros .meds{background:#fff3;border-radius:12px;padding:8px;margin-top:10px;font-size:18px;line-height:1.5}
#gros.ok{background:#2f855a}#gros.alerte{background:#dd6b20}#gros.oubli{background:#c53030}#gros.pause{background:#4a5568}
.pris{display:block;width:100%;border:0;border-radius:16px;padding:16px;font-size:21px;font-weight:800;margin-top:12px;background:#fff;color:#2f855a}
.tuiles{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.tuile{background:#fff;border:3px solid transparent;border-radius:18px;padding:12px 6px;text-align:center;box-shadow:0 1px 4px #0002;position:relative;cursor:pointer}
.tuile .ic{font-size:28px;letter-spacing:3px}.tuile .nm{font-weight:700;margin-top:4px}
.tuile.choisi{border-color:#2b6cb0;background:#ebf4ff}.tuile.choisi:after{content:"✔";position:absolute;top:4px;right:9px;color:#2b6cb0;font-weight:900}
.hl{display:flex;align-items:center;gap:10px;padding:8px 0;border-bottom:1px solid #edf2f7}.hl:last-child{border:0}
.hl .ic{font-size:26px;width:36px;text-align:center}.hl .nm{flex:1;font-weight:700;font-size:18px}
.hl input{width:auto;font-size:22px;font-weight:700;color:#2b6cb0}
.voit{padding:10px;border-radius:12px;font-weight:700;text-align:center;margin:10px 0}
.voit.oui{background:#c6f6d5;color:#22543d}.voit.non{background:#fed7d7;color:#742a2a}.voit.gris{background:#edf2f7;color:#4a5568}
.dist{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px}
.dist button{border:2px solid #c9d2dc;background:#fff;border-radius:12px;padding:8px 2px;font-size:14px;font-weight:700}
.dist button b{display:block;font-size:22px}.dist button.on{border-color:#2b6cb0;background:#ebf4ff;color:#2b6cb0}
.inter{display:flex;align-items:center;gap:12px;cursor:pointer}.inter span{flex:1;font-weight:700;font-size:17px}
.sw{width:64px;height:36px;border-radius:18px;background:#cbd5e0;position:relative;flex:none}
.sw:after{content:"";position:absolute;width:28px;height:28px;border-radius:50%;background:#fff;top:4px;left:4px;transition:.2s}
.sw.on{background:#2f855a}.sw.on:after{left:32px}
h4{margin:16px 4px 8px;font-size:17px}
</style></head><body>
<header>💊 Pilulier</header>
<nav><button data-s="accueil" class="on">Accueil</button><button data-s="meds">Médicaments</button>
<button data-s="horaires">Horaires</button><button data-s="reglages">Réglages</button></nav>

<section id="accueil" class="on">
 <div id="gros" class="ok"><div class="g">…</div></div>
 <button class="btn" style="width:100%;font-size:18px;padding:14px;margin:0 0 6px" onclick="act('remettre')">↩️ Remettre le carrousel à la bonne case</button>
 <h4>🗓️ Quand prendre les médicaments ?</h4><div class="tuiles" id="tuiles"></div>
 <h4>⏰ À quelle heure ?</h4><div class="carte" id="heuresA"></div>
 <h4>🏠 Quand je rentre à la maison</h4>
 <div class="carte"><div class="inter" onclick="presence(!E.presAct,E.seuil)"><span>Me rappeler si j'ai oublié</span><div class="sw" id="swp"></div></div>
  <small>Avec l'application Pilulier sur le téléphone : si l'alarme a sonné pendant ton absence, le pilulier resonne quand tu reviens.</small>
  <div id="presB"><div class="voit gris" id="voit"></div><small>Le pilulier doit me voir quand je suis :</small>
  <div class="dist"><button data-s="-65"><b>🤏</b>Tout près</button><button data-s="-80"><b>🛋️</b>Dans la pièce</button><button data-s="-92"><b>🏠</b>Dans la maison</button></div></div></div>
 <div class="carte"><small id="etat"></small></div>
 <div class="carte"><h3>Remplir le pilulier</h3>
  <small>Le carrousel présente les cases une par une sous l'ouverture. Touche du pilulier (ou bouton ci-dessous) = case suivante.</small><br>
  <label>Cases à présenter</label>
  <select id="pasR"><option value="0">Seulement les prises choisies (conseillé)</option><option value="1">Toutes les cases</option><option value="2">Une case sur 2</option><option value="3">Une case sur 3</option></select>
  <button class="btn vert" onclick="act('remplir&p='+v('pasR').value)">Commencer le remplissage</button>
  <button class="btn gris" onclick="act('precedente')">◀ Précédente</button>
  <button class="btn" onclick="act('suivante')">Suivante ▶</button>
  <button class="btn gris" onclick="act('terminer')">Terminer</button>
  <button class="btn gris" onclick="act('fermer')">Fermer (case 0)</button></div>
 <div class="carte"><h3>Semaine</h3><small>Vert = pris. Touche une case pour ajouter un médicament dans cette case seulement.</small>
  <div class="grille" id="grille"></div></div>
</section>

<section id="meds">
 <div class="carte"><h3>Médicaments habituels</h3><small>Un médicament par ligne. Ils s'affichent pour la prise, tous les jours.</small>
  <div id="habituels"></div><button class="btn" onclick="sauverMeds()">Enregistrer</button></div>
 <div class="carte" id="carteCase" style="display:none"><h3 id="titreCase"></h3>
  <small>Médicaments EN PLUS dans cette case seulement (un par ligne).</small>
  <textarea id="plusCase"></textarea>
  <button class="btn" onclick="sauverCase()">Enregistrer cette case</button>
  <button class="btn gris" onclick="act('aller&c='+caseSel)">Montrer cette case</button></div>
</section>

<section id="horaires"><div class="carte"><h3>Horaires des prises</h3><div id="lesHoraires"></div>
 <button class="btn" onclick="sauverHoraires()">Enregistrer</button></div></section>

<section id="reglages">
 <div class="carte"><h3>Wi-Fi</h3><label>Nom du réseau</label><input id="wnom">
  <label>Mot de passe</label><input id="wmdp" type="password" placeholder="(inchangé)">
  <button class="btn" onclick="sauverWifi()">Enregistrer et redémarrer</button>
  <button class="btn gris" onclick="regleHeure()">Régler l'heure avec ce téléphone</button></div>
 <div class="carte"><h3>Alarme et écran</h3>
  <label>Volume (0-100)</label><input id="vol" type="number" min="0" max="100">
  <label>Prise oubliée au bout de (minutes)</label><input id="rap" type="number" min="5" max="180">
  <label>Luminosité de l'écran (10-255)</label><input id="lum" type="number" min="10" max="255">
  <label>Type d'écran (si couleurs fausses ou bord parasite)</label>
  <select id="ecr"><option value="0">Black tab</option><option value="1">Green tab</option><option value="2">Red tab</option></select>
  <label><input id="ret" type="checkbox" style="width:auto"> Retourner l'image</label>
  <label>Notification téléphone : sujet ntfy (vide = aucune)</label><input id="ntfy" placeholder="ex. pilulier-jcharles-8431">
  <button class="btn" onclick="sauverReglages()">Enregistrer</button>
  <button class="btn gris" onclick="act('test_son')">Tester le son</button></div>
 <div class="carte"><h3>🎯 Caler les cases</h3>
  <small>Le carrousel bouge tout seul à chaque réglage.<br>
  <b>1.</b> Touche « Case 1 » et règle <b>Position</b> jusqu'à ce que la case soit bien en face de l'ouverture.<br>
  <b>2.</b> Touche « Case 21 » et règle <b>Taille du tour</b> jusqu'à ce qu'elle soit aussi bien en face.<br>
  <b>3.</b> Vérifie avec « Case 11 » et « Fermé ».</small>
  <div class="cvue"><button data-c="0">Fermé</button><button data-c="1">Case 1</button><button data-c="11">Case 11</button><button data-c="21">Case 21</button></div>
  <div class="reg"><div class="t">Position <b id="vDec">0</b></div>
   <input type="range" id="rDec" min="-400" max="400" step="1">
   <div class="pm"><button onclick="ajDec(-10)">−10</button><button onclick="ajDec(-1)">−1</button><button onclick="ajDec(1)">+1</button><button onclick="ajDec(10)">+10</button></div></div>
  <div class="reg"><div class="t">Taille du tour <b id="vPpt">4096</b></div>
   <input type="range" id="rPpt" min="3800" max="4400" step="1">
   <div class="pm"><button onclick="ajPpt(-10)">−10</button><button onclick="ajPpt(-1)">−1</button><button onclick="ajPpt(1)">+1</button><button onclick="ajPpt(10)">+10</button></div></div>
  <small id="calEtat"></small></div>
 <div class="carte"><h3>👆 Touche</h3><div id="toucheTxt">…</div>
  <label><input id="tinv" type="checkbox" style="width:auto" onchange="post('/api/reglages',{vol:v('vol').value,rap:v('rap').value,lum:v('lum').value,ecr:v('ecr').value,ret:v('ret').checked?1:0,ntfy:v('ntfy').value,tinv:this.checked?1:0})"> Touche inversée (à cocher seulement si « appuyée » s'affiche quand on ne touche pas)</label><small>Sans toucher : « relâchée », et le nombre de changements ne bouge pas. Doigt posé : « appuyée ». Chaque appui ajoute 2 changements.</small></div>
 <div class="carte"><h3>🔄 Mise à jour</h3>
  <div id="majTxt">…</div>
  <small>Le pilulier vérifie tout seul toutes les 6 heures sur GitHub et se met à jour quand aucune prise n'est proche.</small>
  <button class="btn" onclick="act('maj');v('majTxt').textContent='Recherche… le pilulier peut redémarrer.'">Mettre à jour maintenant</button></div>
 <div class="carte"><h3>Moteur</h3>
  <small>« Origine » : le carrousel recule contre sa butée (petit claquement normal).</small>
  <label>Vitesse (µs par demi-pas, 1200 = rapide, 2500 = lent et fort)</label><input id="vit" type="number">
  <label><input id="sens" type="checkbox" style="width:auto"> Inverser le sens</label>
  <button class="btn" onclick="sauverMoteur()">Enregistrer</button><br>
  <button class="btn gris" onclick="act('origine')">Origine</button></div>
</section>
<script>
let E={},caseSel=0;const J=["Lundi","Mardi","Mercredi","Jeudi","Vendredi","Samedi","Dimanche"];
document.querySelectorAll('nav button').forEach(b=>b.onclick=()=>{document.querySelectorAll('nav button,section').forEach(x=>x.classList.remove('on'));b.classList.add('on');document.getElementById(b.dataset.s).classList.add('on')});
function q(o){return Object.keys(o).map(k=>k+'='+encodeURIComponent(o[k])).join('&')}
async function post(u,o){await fetch(u,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:q(o)});charger()}
async function act(a){await fetch('/api/action?a='+a);setTimeout(charger,300)}
function v(id){return document.getElementById(id)}
const MODES=[["☀️🍽️🌙","Matin, midi et soir"],["☀️🌙","Matin et soir"],["☀️","Le matin"],["🍽️","Le midi"],["🌙","Le soir"],["⏸️","Pause (aucune)"]],ICP=["☀️","🍽️","🌙"];
const esc=s=>String(s).replace(/[&<>]/g,c=>({"&":"&amp;","<":"&lt;",">":"&gt;"}[c]));
const medsH=m=>{m=(m||"").trim();return m?'<div class="meds">'+m.split("\n").filter(x=>x.trim()).map(x=>"💊 "+esc(x.trim())).join("<br>")+'</div>':''};
let saisie=false;
function accueil(){
 const g=v('gros');
 if(E.etat=='alerte'||E.etat=='oubli'){g.className=E.etat;g.innerHTML='<div class="g">'+(E.etat=='alerte'?"⏰ C'est l'heure !":"❗ Prise oubliée")+'</div><div class="m">'+esc(E.alerteNom)+'</div>'+medsH(E.alerteMeds)+'<button class="pris" onclick="pris()">✔ J\'ai pris mes médicaments</button>'}
 else if(E.modeP==5){g.className='pause';g.innerHTML='<div class="g">⏸️ En pause</div><div class="m">Aucune alarme programmée</div>'}
 else{g.className='ok';g.innerHTML='<div class="g">✔ Tout va bien</div>'+(E.prochNom?'<div class="m">Prochaine prise : '+esc(E.prochNom)+' à '+E.prochHeure+(E.prochJour&&E.prochJour!="aujourd'hui"?' ('+esc(E.prochJour)+')':'')+'</div>'+medsH(E.prochMeds):'')+(E.etat=='remplissage'?'<div class="m">🧺 Remplissage en cours</div>':'')}
 v('tuiles').innerHTML=MODES.map((m,i)=>'<div class="tuile'+(E.modeP==i?' choisi':'')+'" onclick="choisirMode('+i+')"><div class="ic">'+m[0]+'</div><div class="nm">'+m[1]+'</div></div>').join('');
 if(!saisie){let h='';for(let p=0;p<3;p++)if(E.actifs[p])h+='<div class="hl"><div class="ic">'+ICP[p]+'</div><div class="nm">'+esc(E.noms[p])+'</div><input type="time" value="'+E.heures[p]+'" id="hA'+p+'" onfocus="saisie=true" oninput="saisie=true"></div>';
  v('heuresA').innerHTML=h?h+'<button class="btn vert" style="width:100%;margin-top:10px" onclick="enregistrerHeures()">✔ Enregistrer les heures</button>':'<small>Aucune prise : choisis un moment au-dessus.</small>'}
 v('swp').className='sw'+(E.presAct?' on':'');v('presB').style.display=E.presAct?'':'none';
 const w=v('voit');
 if(E.present){w.className='voit oui';w.textContent='👀 Le pilulier te voit : tu es à la maison'}
 else{w.className='voit non';w.textContent='🚶 Le pilulier ne voit pas ton téléphone'+(E.vuIlYa>0?' (vu il y a '+Math.round(E.vuIlYa/60)+' min)':'')}
 document.querySelectorAll('.dist button').forEach(b=>b.className=Math.abs(+b.dataset.s-E.seuil)<=6?'on':'');
 v('etat').innerHTML=E.heure+' · Case ouverte : '+E.caseNom+' · '+(E.bat>0?'Accu : '+E.bat+' V'+(E.charge?' ⚡ en charge':''):'Sans accu (secteur)');
}
function choisirMode(i){post('/api/mode',{m:i})}
function enregistrerHeures(){let o={};for(let k=0;k<3;k++){const i=v('hA'+k);const h=i&&/^\d\d:\d\d$/.test(i.value)?i.value:E.heures[k];E.heures[k]=h;o['n'+k]=E.noms[k];o['h'+k]=h;o['a'+k]=E.actifs[k]?1:0}
 saisie=false;v('habituels').dataset.ok='';post('/api/horaires',o);alert('Heures enregistrées')}
function changerHeure(p,h){if(!/^\d\d:\d\d$/.test(h))return;E.heures[p]=h;let o={};for(let k=0;k<3;k++){o['n'+k]=E.noms[k];o['h'+k]=E.heures[k];o['a'+k]=E.actifs[k]?1:0}saisie=false;v('habituels').dataset.ok='';post('/api/horaires',o)}
function pris(){post('/api/pris',{x:1})}
function presence(a,s){post('/api/presence',{act:a?1:0,seuil:s})}
document.querySelectorAll('.dist button').forEach(b=>b.onclick=()=>presence(true,b.dataset.s));
async function charger(){
 try{E=await (await fetch('/api/etat')).json()}catch(e){return}
 accueil();
 if(document.activeElement!=v('tinv'))v('tinv').checked=E.toucheRepos==1;
 v('toucheTxt').innerHTML='Touche : <b>'+(E.touche!=E.toucheRepos?'👆 appuyée':'relâchée')+'</b> · changements du signal : <b>'+E.bascules+'</b>';
 if(document.activeElement!=v('pasR'))v('pasR').value=E.pasR;
 if(v('majTxt').textContent.indexOf('Recherche')<0) v('majTxt').innerHTML='Version installée : <b>'+E.fw+'</b>'+(E.fwDispo?' · sur GitHub : <b>'+E.fwDispo+'</b>':'');
 let g='';for(let c=1;c<=21;c++){let j=Math.floor((c-1)/3),p=(c-1)%3;
  g+='<div class="case'+(E.pris[c]?' pris':'')+'" onclick="choisir('+c+')"><b>'+J[j].slice(0,3)+' '+E.noms[p]+'</b>'+(E.plus[c]?'+ '+E.plus[c].replace(/\n/g,', '):'')+'</div>'}
 v('grille').innerHTML=g;
 if(!v('habituels').dataset.ok){let h='';for(let p=0;p<3;p++)h+='<label>'+E.noms[p]+'</label><textarea id="m'+p+'"></textarea>';v('habituels').innerHTML=h;
  let o='';for(let p=0;p<3;p++)o+='<div class="ligne"><input id="n'+p+'"><input id="h'+p+'" type="time"><label style="flex:0"><input id="a'+p+'" type="checkbox" style="width:auto"></label></div>';v('lesHoraires').innerHTML=o;
  for(let p=0;p<3;p++){v('m'+p).value=E.meds[p];v('n'+p).value=E.noms[p];v('h'+p).value=E.heures[p];v('a'+p).checked=E.actifs[p]}
  ['vol','rap','lum','ecr','ntfy','vit','wnom'].forEach(k=>v(k).value=E[k]);
  cal.dec=E.dec0;cal.ppt=E.ppt;majCal();v('ret').checked=E.ret;v('sens').checked=E.sens;
  v('habituels').dataset.ok=1}
 for(let p=0;p<3;p++)if(document.activeElement!=v('a'+p))v('a'+p).checked=E.actifs[p];
}
function choisir(c){caseSel=c;let j=Math.floor((c-1)/3),p=(c-1)%3;v('titreCase').textContent='Case '+c+' : '+J[j]+' '+E.noms[p];v('plusCase').value=E.plus[c]||'';v('carteCase').style.display='block';document.querySelector('nav button[data-s=meds]').click();v('carteCase').scrollIntoView()}
function sauverMeds(){post('/api/meds',{m0:v('m0').value,m1:v('m1').value,m2:v('m2').value})}
function sauverCase(){post('/api/case',{c:caseSel,t:v('plusCase').value})}
function sauverHoraires(){let o={};for(let p=0;p<3;p++){o['n'+p]=v('n'+p).value;o['h'+p]=v('h'+p).value;o['a'+p]=v('a'+p).checked?1:0}post('/api/horaires',o)}
function sauverReglages(){post('/api/reglages',{vol:v('vol').value,rap:v('rap').value,lum:v('lum').value,ecr:v('ecr').value,ret:v('ret').checked?1:0,ntfy:v('ntfy').value,tinv:v('tinv').checked?1:0})}
// ---- calage : le carrousel suit les réglages ----
const cal={dec:0,ppt:4096,c:1,t:null};
function majCal(){v('rDec').value=cal.dec;v('vDec').textContent=cal.dec;v('rPpt').value=cal.ppt;v('vPpt').textContent=cal.ppt;
 document.querySelectorAll('.cvue button').forEach(b=>b.className=(+b.dataset.c==cal.c?'on':''))}
function envoyerCal(){majCal();clearTimeout(cal.t);v('calEtat').textContent='…';
 cal.t=setTimeout(envoiCal,400)}
async function envoiCal(){
 try{const r=await fetch('/api/calage',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:q({dec0:cal.dec,ppt:cal.ppt,c:cal.c})});
  if(r.status==503){v('calEtat').textContent='… le carrousel tourne';cal.t=setTimeout(envoiCal,800);return}
  v('calEtat').textContent='✔ Enregistré'}catch(e){v('calEtat').textContent='… nouvel essai';cal.t=setTimeout(envoiCal,1500)}}
function ajDec(d){cal.dec=Math.max(-2000,Math.min(2000,cal.dec+d));envoyerCal()}
function ajPpt(d){cal.ppt=Math.max(500,Math.min(20000,cal.ppt+d));envoyerCal()}
v('rDec').oninput=e=>{cal.dec=+e.target.value;envoyerCal()};
v('rPpt').oninput=e=>{cal.ppt=+e.target.value;envoyerCal()};
document.querySelectorAll('.cvue button').forEach(b=>b.onclick=()=>{cal.c=+b.dataset.c;envoyerCal()});
function sauverMoteur(){post('/api/moteur',{ppt:cal.ppt,dec0:cal.dec,vit:v('vit').value,sens:v('sens').checked?1:0})}
function sauverWifi(){post('/api/wifi',{nom:v('wnom').value,mdp:v('wmdp').value});alert('Le pilulier redémarre. Reconnecte ton téléphone à ton Wi-Fi habituel puis ouvre http://pilulier.local')}
function regleHeure(){post('/api/heure',{t:Math.floor(Date.now()/1000)})}
charger();setInterval(charger,2000);
</script></body></html>)HTML";
