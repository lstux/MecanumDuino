#pragma once

// Page unique servie sur http://mecanum.local/ : telecommande virtuelle, lidar, Wi-Fi, systeme.
static const char WEB_PAGE[] = R"rawliteral(<!doctype html>
<html lang="fr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>MecanumDuino</title>
<style>
:root{--bg:#111418;--panel:#1c2128;--line:#2d343d;--text:#e6e8eb;--dim:#8b949e;--ok:#3fb950;--warn:#d29922;--bad:#f85149;--acc:#58a6ff}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{margin:0;font:15px system-ui,sans-serif;background:var(--bg);color:var(--text);user-select:none;-webkit-user-select:none}
header{display:flex;flex-wrap:wrap;gap:6px 14px;align-items:center;padding:10px 16px;background:var(--panel);border-bottom:1px solid var(--line)}
header b{font-size:16px;margin-right:auto}
.pill{font-size:13px;color:var(--dim)}.pill span{color:var(--text);font-variant-numeric:tabular-nums}
nav{display:flex;border-bottom:1px solid var(--line)}
nav button{flex:1;padding:10px;background:none;border:0;color:var(--dim);font:inherit;border-bottom:2px solid transparent}
nav button.on{color:var(--text);border-bottom-color:var(--acc)}
section{display:none;padding:16px;max-width:900px;margin:auto}section.on{display:block}
.row{display:flex;gap:16px;flex-wrap:wrap;align-items:center;justify-content:center}
.pad{position:relative;width:min(42vw,220px);aspect-ratio:1;border-radius:50%;background:var(--panel);border:1px solid var(--line);touch-action:none}
.pad.x::before{content:"";position:absolute;left:10%;right:10%;top:50%;border-top:1px dashed var(--line)}
.knob{position:absolute;width:34%;height:34%;left:33%;top:33%;border-radius:50%;background:#30363d;border:2px solid var(--acc);pointer-events:none}
.lbl{text-align:center;font-size:12px;color:var(--dim);margin-top:6px}
#arm{width:100%;max-width:420px;padding:16px;margin:4px auto 16px;display:block;font:600 17px system-ui;border-radius:10px;border:0;background:#30363d;color:var(--text)}
#arm.on{background:var(--bad)}#arm:disabled{opacity:.45}
.msg{text-align:center;color:var(--warn);min-height:20px;margin-bottom:8px;font-size:14px}
.card{background:var(--panel);border:1px solid var(--line);border-radius:10px;padding:14px;margin-bottom:14px}
.card h3{margin:0 0 10px;font-size:14px;color:var(--dim);font-weight:600}
input[type=range]{width:100%}
label{display:block;font-size:13px;color:var(--dim);margin:8px 0 4px}
input[type=text],input[type=password],select{width:100%;padding:9px;background:var(--bg);color:var(--text);border:1px solid var(--line);border-radius:6px;font:inherit}
.btn{padding:9px 14px;background:#30363d;color:var(--text);border:1px solid var(--line);border-radius:6px;font:inherit;cursor:pointer}
.btn.p{background:var(--acc);color:#0d1117;border:0}
ul{list-style:none;padding:0;margin:0}li{display:flex;justify-content:space-between;align-items:center;padding:6px 0;border-bottom:1px solid var(--line)}
.enc{display:grid;grid-template-columns:repeat(4,1fr);gap:8px;text-align:center;font-variant-numeric:tabular-nums}
.enc div{background:var(--bg);border-radius:6px;padding:6px}
progress{width:100%}
#lcv{display:block;width:100%;max-width:620px;aspect-ratio:1;margin:0 auto;background:var(--panel);border:1px solid var(--line);border-radius:10px;touch-action:none}
.lopts{display:flex;flex-wrap:wrap;gap:8px 16px;align-items:center;justify-content:center;margin:12px 0;font-size:13px;color:var(--dim)}
.lopts select{width:auto;padding:5px}
.lopts label{display:inline;margin:0}
.lstat{text-align:center;font-size:13px;color:var(--dim);font-variant-numeric:tabular-nums;min-height:18px}
.ok,.pill .ok{color:var(--ok)}.bad,.pill .bad{color:var(--bad)}.warn,.pill .warn{color:var(--warn)}.dim,.pill .dim{color:var(--dim)}
</style>
</head>
<body>
<header>
  <b>MecanumDuino</b>
  <div class="pill">Batterie <span id="bat">–</span></div>
  <div class="pill">Commande <span id="src">–</span></div>
  <div class="pill">ELRS <span id="elrs">–</span></div>
  <div class="pill">ESP-NOW <span id="espnow">–</span></div>
  <div class="pill">Devant <span id="front">–</span></div>
  <div class="pill"><span id="conn" class="bad">●</span></div>
</header>
<nav>
  <button class="on" data-tab="drive">Pilotage</button>
  <button data-tab="lidar">Lidar</button>
  <button data-tab="wifi">Wi-Fi</button>
  <button data-tab="sys">Système</button>
</nav>

<section id="drive" class="on">
  <div class="msg" id="msg"></div>
  <button id="arm">ARMER</button>
  <div class="row">
    <div><div class="pad x" id="padL"><div class="knob"></div></div><div class="lbl">Rotation</div></div>
    <div><div class="pad" id="padR"><div class="knob"></div></div><div class="lbl">Avant/arrière · latéral</div></div>
  </div>
  <div class="card" style="margin-top:18px">
    <h3>Caméra (PCA9685 sorties 6/7)</h3>
    <label>Pan <span id="panv">1500</span> µs</label><input type="range" id="pan" min="1000" max="2000" value="1500">
    <label>Tilt <span id="tiltv">1500</span> µs</label><input type="range" id="tilt" min="1000" max="2000" value="1500">
  </div>
  <div class="card">
    <h3>Encodeurs</h3>
    <div class="enc"><div>M1<br><span id="e0">0</span></div><div>M2<br><span id="e1">0</span></div><div>M3<br><span id="e2">0</span></div><div>M4<br><span id="e3">0</span></div></div>
  </div>
</section>

<section id="lidar">
  <div class="lstat" id="lstat">–</div>
  <canvas id="lcv" width="620" height="620"></canvas>
  <div class="lstat" id="lhover">&nbsp;</div>
  <div class="lopts">
    <label>Portée <select id="lrange"><option>1</option><option selected>2</option><option>4</option><option>6</option></select> m</label>
    <label>Avant du robot <select id="lrot"><option value="0">0°</option><option value="90">90°</option><option value="180">180°</option><option value="270">270°</option></select></label>
    <label><input type="checkbox" id="lmir"> Miroir</label>
    <label>Secteur avant ± <select id="lsec"><option>15</option><option selected>30</option><option>45</option><option>60</option></select>°</label>
  </div>
  <div class="lbl">Vue de dessus, avant du robot en haut. Le lidar ne voit que son plan horizontal. « Avant du robot » : angle du lidar qui pointe vers l'avant.</div>
</section>

<section id="wifi">
  <div class="card">
    <h3>Connexion actuelle</h3>
    <div id="wcur">–</div>
  </div>
  <div class="card">
    <h3>Réseaux mémorisés</h3>
    <ul id="wsaved"></ul>
  </div>
  <div class="card">
    <h3>Ajouter un réseau</h3>
    <button class="btn" id="wscan">Rechercher les réseaux</button>
    <label>Réseau</label>
    <select id="wlist"><option value="">— saisir ci-dessous —</option></select>
    <label>SSID</label><input type="text" id="wssid" autocomplete="off">
    <label>Mot de passe</label><input type="password" id="wpass">
    <p><button class="btn p" id="wadd">Enregistrer</button></p>
    <div class="lbl" style="text-align:left">Pris en compte au prochain démarrage du robot. Sans réseau connu joignable, le robot crée son propre point d'accès.</div>
  </div>
</section>

<section id="sys">
  <div class="card">
    <h3>État</h3>
    <div id="sysinfo">–</div>
  </div>
  <div class="card">
    <h3>Mise à jour du firmware</h3>
    <input type="file" id="fw" accept=".bin">
    <p><button class="btn p" id="fwgo">Envoyer</button></p>
    <progress id="fwp" value="0" max="100" hidden></progress>
    <div id="fwmsg"></div>
    <div class="lbl" style="text-align:left">Fichier : .pio/build/esp32-s3-devkitc-1/firmware.bin. Refusé si le robot est armé.</div>
  </div>
</section>

<script>
const $=id=>document.getElementById(id);
let ws,st={},armed=false,drive={roll:0,pitch:0,yaw:0};

document.querySelectorAll('nav button').forEach(b=>b.onclick=()=>{
  document.querySelectorAll('nav button,section').forEach(e=>e.classList.remove('on'));
  b.classList.add('on');$(b.dataset.tab).classList.add('on');
  if(b.dataset.tab==='wifi')loadWifi();
  if(b.dataset.tab==='lidar')lidarPoll();
});

function connect(){
  ws=new WebSocket(`ws://${location.host}/ws`);
  ws.onopen=()=>{$('conn').className='ok'};
  ws.onclose=()=>{$('conn').className='bad';armed=false;render();setTimeout(connect,1000)};
  ws.onmessage=e=>{st=JSON.parse(e.data);armed=st.armed&&st.src==='web';render()};
}
function send(o){if(ws&&ws.readyState===1)ws.send(JSON.stringify(o))}

function render(){
  if(st.bat!==undefined)$('bat').textContent=`${st.bat} V (${st.bat_pct}%)`;
  $('src').textContent={elrs:'radio ELRS',espnow:'télécommande',web:'web',none:'aucune'}[st.src]||'–';
  const e=st.elrs||{};
  $('elrs').innerHTML=e.link?`<span class="ok">LQ ${e.lq} · ${e.rssi} dBm</span>`:'<span class="dim">absent</span>';
  const n=st.espnow||{};
  $('espnow').innerHTML=n.link?`<span class="ok">LQ ${n.lq}</span>`:'<span class="dim">absent</span>';
  const l=st.lidar||{};
  const fr=l.front??0;
  $('front').innerHTML=!l.ok?'<span class="dim">–</span>':fr?`<span class="${fr<300?'bad':fr<700?'warn':'ok'}">${(fr/1000).toFixed(2)} m</span>`:'libre';
  (st.enc||[]).forEach((v,i)=>$('e'+i).textContent=v);
  const radio=e.link,test=st.test;
  const btn=$('arm');
  btn.disabled=radio||test||ws.readyState!==1;
  btn.classList.toggle('on',armed);
  btn.textContent=armed?'DÉSARMER':'ARMER';
  $('msg').textContent=radio?'Radio ELRS connectée : elle a la priorité, le web est en lecture seule.'
    :test?'Mode test actif sur le port série.':st.pca===false?'PCA9685 absent : pan/tilt indisponible.':'';
  const w=st.wifi||{};
  $('wcur').innerHTML=w.mode==='sta'?`Connecté à <b>${w.ssid}</b> (${w.rssi} dBm) · ${w.ip}`
    :w.mode==='ap'?`Point d'accès <b>${w.ssid}</b> · ${w.ip}`:(w.mode||'–');
  $('sysinfo').innerHTML=`Uptime ${st.uptime??'–'} s<br>PCA9685 : ${st.pca?'présent':'absent'}<br>Mode test : ${st.test?'oui':'non'}`;
}

$('arm').onclick=()=>send({t:'arm',on:!armed});

// Joysticks : -1..1, droite / haut = positif (convention des sticks radio)
function pad(el,axes,cb){
  const k=el.querySelector('.knob');let id=null;
  const set=(x,y)=>{k.style.transform=`translate(${x*el.clientWidth*.33}px,${-y*el.clientHeight*.33}px)`;cb(x,y)};
  const move=e=>{
    const r=el.getBoundingClientRect();
    let x=(e.clientX-r.left)/r.width*2-1,y=-((e.clientY-r.top)/r.height*2-1);
    if(!axes.y)y=0;
    const m=Math.hypot(x,y);if(m>1){x/=m;y/=m}
    set(x,y);
  };
  el.onpointerdown=e=>{id=e.pointerId;el.setPointerCapture(id);move(e)};
  el.onpointermove=e=>{if(e.pointerId===id)move(e)};
  el.onpointerup=el.onpointercancel=e=>{if(e.pointerId===id){id=null;set(0,0)}};
}
pad($('padL'),{y:false},(x)=>drive.yaw=x);
pad($('padR'),{y:true},(x,y)=>{drive.roll=x;drive.pitch=y});

// Envoi continu (sert aussi de signal de vie : sans message, le robot s'arrête)
setInterval(()=>{if(armed)send({t:'drive',...drive})},50);

function servoSlider(id,ch){
  let last=0;
  $(id).oninput=e=>{
    $(id+'v').textContent=e.target.value;
    const now=Date.now();if(now-last<50)return;last=now;
    send({t:'servo',ch,us:+e.target.value});
  };
  $(id).onchange=e=>send({t:'servo',ch,us:+e.target.value});
}
servoSlider('pan',6);servoSlider('tilt',7);

async function post(url,data){
  const r=await fetch(url,{method:'POST',body:new URLSearchParams(data)});
  return r.json();
}
async function loadWifi(){
  const d=await (await fetch('/api/wifi')).json();
  $('wsaved').innerHTML=d.saved.length?d.saved.map((s,i)=>`<li><span>${s.replace(/</g,'&lt;')}</span><button class="btn" data-i="${i}">Oublier</button></li>`).join('')
    :'<li><span class="lbl">Aucun</span></li>';
  $('wsaved').querySelectorAll('button').forEach(b=>b.onclick=async()=>{await post('/api/wifi/del',{i:b.dataset.i});loadWifi()});
}
$('wscan').onclick=async()=>{
  $('wscan').textContent='Recherche…';
  for(let i=0;i<20;i++){
    const r=await fetch('/api/wifi/scan');
    if(r.status===200){
      const d=await r.json();
      const nets=[...new Map(d.networks.sort((a,b)=>b.rssi-a.rssi).map(n=>[n.ssid,n])).values()].filter(n=>n.ssid);
      $('wlist').innerHTML='<option value="">— saisir ci-dessous —</option>'+nets.map(n=>`<option>${n.ssid.replace(/</g,'&lt;')}</option>`).join('');
      break;
    }
    await new Promise(r=>setTimeout(r,500));
  }
  $('wscan').textContent='Rechercher les réseaux';
};
$('wlist').onchange=e=>{if(e.target.value)$('wssid').value=e.target.value};
$('wadd').onclick=async()=>{
  const d=await post('/api/wifi/add',{ssid:$('wssid').value,pass:$('wpass').value});
  if(!d.ok)alert(d.error);else{$('wpass').value='';loadWifi()}
};

$('fwgo').onclick=()=>{
  const f=$('fw').files[0];if(!f)return;
  const fd=new FormData();fd.append('firmware',f,f.name);
  const x=new XMLHttpRequest();
  $('fwp').hidden=false;$('fwmsg').textContent='';
  x.upload.onprogress=e=>{$('fwp').value=e.loaded/e.total*100};
  x.onload=()=>{$('fwmsg').textContent=x.responseText;if(x.status===200)$('fwmsg').textContent+=' – reconnexion dans quelques secondes'};
  x.onerror=()=>{$('fwmsg').textContent='Erreur réseau'};
  x.open('POST','/update');x.send(fd);
};

// --- Lidar : /api/lidar = 360 distances en mm (index = degre lidar, 0 = pas de mesure)
const LOPT='mecanum.lidar';
let lpts=null,lmouse=null;
try{const o=JSON.parse(localStorage.getItem(LOPT)||'{}');for(const k of['lrange','lrot','lsec'])if(o[k])$(k).value=o[k];$('lmir').checked=!!o.lmir}catch(e){}
['lrange','lrot','lsec','lmir'].forEach(k=>$(k).onchange=()=>{
  try{localStorage.setItem(LOPT,JSON.stringify({lrange:$('lrange').value,lrot:$('lrot').value,lsec:$('lsec').value,lmir:$('lmir').checked}))}catch(e){}
  drawLidar();
});
// angle robot (0 = avant, sens horaire) a partir de l'angle lidar
const lrobot=a=>{let r=(a-+$('lrot').value+360)%360;return $('lmir').checked?(360-r)%360:r};
async function lidarPoll(){
  while($('lidar').classList.contains('on')){
    const t0=Date.now();
    try{lpts=await (await fetch('/api/lidar')).json()}catch(e){lpts=null}
    drawLidar();
    await new Promise(r=>setTimeout(r,Math.max(0,200-(Date.now()-t0))));
  }
}
function drawLidar(){
  const cv=$('lcv'),g=cv.getContext('2d'),W=cv.width,c=W/2,R=c-14,max=+$('lrange').value*1000,s=R/max;
  const cs=getComputedStyle(document.documentElement),col=n=>cs.getPropertyValue(n).trim();
  g.clearRect(0,0,W,W);
  const sec=+$('lsec').value,rad=a=>(a-90)*Math.PI/180;
  // secteur avant
  g.fillStyle='rgba(88,166,255,.08)';g.beginPath();g.moveTo(c,c);g.arc(c,c,R,rad(-sec),rad(sec));g.closePath();g.fill();
  // anneaux
  g.strokeStyle=col('--line');g.fillStyle=col('--dim');g.font='12px system-ui';g.lineWidth=1;
  const step=max<=1000?250:max<=2000?500:1000;
  for(let r=step;r<=max;r+=step){g.beginPath();g.arc(c,c,r*s,0,7);g.stroke();g.fillText(r>=1000?(r/1000)+' m':r+' mm',c+4,c-r*s-4)}
  g.beginPath();g.moveTo(c,c-R);g.lineTo(c,c+R);g.moveTo(c-R,c);g.lineTo(c+R,c);g.stroke();
  // robot
  g.fillStyle=col('--acc');g.beginPath();g.moveTo(c,c-12);g.lineTo(c-8,c+8);g.lineTo(c+8,c+8);g.closePath();g.fill();
  if(!lpts){$('lstat').textContent='pas de données';return}
  let near=0,nearA=0,n=0;
  for(let a=0;a<360;a++){
    const d=lpts[a];if(!d)continue;n++;
    const ra=lrobot(a),rr=ra>180?ra-360:ra;
    if(Math.abs(rr)<=sec&&(!near||d<near)){near=d;nearA=rr}
    if(d>max)continue;
    const x=c+Math.sin(ra*Math.PI/180)*d*s,y=c-Math.cos(ra*Math.PI/180)*d*s;
    g.fillStyle=`hsl(${Math.min(d/max,1)*220},85%,58%)`;
    g.fillRect(x-2.5,y-2.5,5,5);
  }
  if(near&&near<=max){
    const x=c+Math.sin(nearA*Math.PI/180)*near*s,y=c-Math.cos(nearA*Math.PI/180)*near*s;
    g.strokeStyle=col('--bad');g.lineWidth=2;g.beginPath();g.moveTo(c,c);g.lineTo(x,y);g.stroke();
    g.beginPath();g.arc(x,y,8,0,7);g.stroke();
  }
  if(lmouse){
    const dx=lmouse.x-c,dy=lmouse.y-c,d=Math.hypot(dx,dy)/s,a=(Math.atan2(dx,-dy)*180/Math.PI+360)%360;
    $('lhover').textContent=`curseur : ${Math.round(a>180?a-360:a)}° · ${(d/1000).toFixed(2)} m`;
  }
  const l=st.lidar||{};
  $('lstat').innerHTML=`${l.ok?`${l.rps} tr/s · ${l.pts} pts`:'<span class="bad">lidar absent</span>'} · ${n} degrés mesurés · devant (±${sec}°) : `+
    (near?`<b class="${near<300?'bad':near<700?'warn':'ok'}">${(near/1000).toFixed(2)} m</b> à ${nearA}°`:'libre');
}
$('lcv').onpointermove=e=>{const r=$('lcv').getBoundingClientRect(),k=$('lcv').width/r.width;lmouse={x:(e.clientX-r.left)*k,y:(e.clientY-r.top)*k};drawLidar()};
$('lcv').onpointerleave=()=>{lmouse=null;$('lhover').innerHTML='&nbsp;'};

connect();
</script>
</body>
</html>
)rawliteral";
