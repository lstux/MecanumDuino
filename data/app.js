// MecanumDuino : interface tablette (PWA servie par le robot).
// Protocole : WebSocket /ws (état JSON toutes les 250 ms ; commandes {t:'drive'|'arm'|'servo'})
// et API REST /api/* (lidar, Wi-Fi, servos, arrêt), /update pour les mises à jour.
// Mode démo (robot simulé) : site GitHub Pages, ou ?demo dans l'adresse.
'use strict';

const $ = (id) => document.getElementById(id);
const DEMO = /github\.io$/.test(location.hostname) || new URLSearchParams(location.search).has('demo') || location.protocol === 'file:';
const SEND_MS = 50;            // envoi des commandes de conduite (signal de vie : le robot coupe à 300 ms)
const ARM_HOLD_MS = 2000;
const LIDAR_MS = 200;

// ---------------- préférences (retenues par la tablette) ----------------
const PREFS_KEY = 'mecanum.prefs';
const prefs = Object.assign({theme: 'neon', speed: 0.65, swap: false, wake: true, lRange: 2, lSec: 15, lRot: 0, lMir: false},
  (() => { try { return JSON.parse(localStorage.getItem(PREFS_KEY)) || {}; } catch { return {}; } })());
function savePrefs() { try { localStorage.setItem(PREFS_KEY, JSON.stringify(prefs)); } catch {} }

// ---------------- état ----------------
let st = {};               // dernier état reçu du robot
let connected = false;
let armed = false;         // armé ET piloté par la tablette
let lidar = null;          // 360 distances en mm
const drive = {roll: 0, pitch: 0, yaw: 0};
let view = 'pilot';

// ---------------- transport ----------------
let ws = null;
function connect() {
  ws = DEMO ? new DemoSocket() : new WebSocket(`ws://${location.host}/ws`);
  ws.onopen = () => { connected = true; render(); };
  ws.onclose = () => { connected = false; armed = false; render(); setTimeout(connect, 1000); };
  ws.onmessage = (e) => { try { st = JSON.parse(e.data); } catch { return; } armed = !!st.armed && st.src === 'web'; render(); };
}
function send(o) { if (ws && ws.readyState === 1) ws.send(JSON.stringify(o)); }
async function api(path, data) {
  if (DEMO) return demoApi(path, data);
  const r = await fetch(path, data ? {method: 'POST', body: new URLSearchParams(data)} : {});
  const ct = r.headers.get('content-type') || '';
  const body = ct.includes('json') ? await r.json() : await r.text();
  if (!r.ok) throw new Error(body.error || body || r.statusText);
  return body;
}

// ---------------- rendu ----------------
const SRC = {elrs: 'radio ELRS', espnow: 'télécommande', web: 'tablette', none: 'aucune'};
function radioActive() { return (st.elrs && st.elrs.link) || (st.espnow && st.espnow.link); }

function setGauge(id, frac, text) {
  const g = $(id), a = Math.PI * (1 - Math.max(0, Math.min(1, frac)));
  const n = g.querySelector('.needle');
  n.setAttribute('x2', (80 + 56 * Math.cos(a)).toFixed(1));
  n.setAttribute('y2', (80 - 56 * Math.sin(a)).toFixed(1));
  g.querySelector('b').textContent = text;
  g.querySelector('svg').setAttribute('aria-label', `${g.querySelector('span').textContent} : ${text}`);
}

function banner(text, info) {
  const b = $('banner');
  b.hidden = !text; b.textContent = text || ''; b.className = 'banner' + (info ? ' info' : '');
}

function render() {
  $('conn').className = 'dot' + (connected ? ' ok' : '');
  const badge = $('armBadge');
  badge.textContent = !connected ? 'HORS LIGNE' : st.armed ? 'ARMÉ' : 'DÉSARMÉ';
  badge.className = 'badge' + (st.armed && connected ? ' armed' : '');
  const e = st.elrs || {}, n = st.espnow || {}, w = st.wifi || {}, l = st.lidar || {};
  $('srcLine').innerHTML = connected ? `Source <strong>${SRC[st.src] || '—'}</strong>` + (e.link ? ` · ELRS LQ ${e.lq} %` : ' · ELRS absent') : '';
  $('wifiLine').textContent = w.mode === 'sta' ? `Wi-Fi ${w.rssi} dBm · ${w.ssid}` : w.mode === 'ap' ? `Point d'accès ${w.ssid}` : '';

  if (!connected) banner('Connexion au robot perdue : nouvelle tentative…');
  else if (radioActive()) banner(`${e.link ? 'Radio ELRS' : 'Télécommande ESP-NOW'} connectée : elle a la priorité, la tablette est en lecture seule.`, true);
  else if (st.test) banner('Mode test actif sur le port série.', true);
  else if (DEMO) banner('Mode démo : robot simulé (ni robot, ni réseau).', true);
  else banner('');

  // jauges
  if (st.bat !== undefined) setGauge('gBat', (st.bat_pct || 0) / 100, `${(+st.bat).toFixed(2).replace('.', ',')} V`);
  if (e.link) { setGauge('gSig', e.lq / 100, `${e.lq} %`); $('gSig').querySelector('span').textContent = 'RADIO'; }
  else if (n.link) { setGauge('gSig', n.lq / 100, `${n.lq} %`); $('gSig').querySelector('span').textContent = 'TÉLÉCOMMANDE'; }
  else if (w.rssi) { setGauge('gSig', (w.rssi + 90) / 50, `${w.rssi} dBm`); $('gSig').querySelector('span').textContent = 'WI-FI'; }
  const fr = l.ok ? (l.front || 0) : null;
  const ftext = fr === null ? '—' : fr ? `${(fr / 1000).toFixed(2).replace('.', ',')} m` : 'libre';
  setGauge('gObs', fr === null ? 0 : fr ? fr / 1500 : 1, ftext);
  $('front').textContent = ftext;

  // armement
  const btn = $('armBtn');
  btn.disabled = !connected || radioActive() || st.test;
  btn.classList.toggle('on', armed);
  btn.querySelector('.label').textContent = armed ? 'DÉSARMER' : 'Maintenir 2 s pour armer';
  document.querySelectorAll('.pad').forEach((p) => p.classList.toggle('disabled', !armed));

  // bras, système, Wi-Fi
  $('pcaLine').textContent = st.pca === false ? 'PCA9685 absent : bras indisponible' : st.pca ? 'PCA9685 présent' : '';
  $('wifiCur').innerHTML = w.mode === 'sta' ? `Connecté à <b>${esc(w.ssid)}</b> (${w.rssi} dBm) · ${w.ip}`
    : w.mode === 'ap' ? `Point d'accès <b>${esc(w.ssid)}</b> · ${w.ip}` : '—';
  const up = st.uptime || 0;
  $('sysInfo').innerHTML = connected ? `Allumé depuis ${Math.floor(up / 3600)} h ${Math.floor(up / 60) % 60} min · encodeurs ${(st.enc || []).join(' / ')}<br>`
    + `Lidar : ${l.ok ? `${l.rps} tr/s, ${l.pts} points` : 'absent'} · mode test : ${st.test ? 'oui' : 'non'}` : 'Robot hors ligne';
  if (view === 'lidar') lidarStat();
  if (view === 'settings') renderMotors();
}
function esc(s) { return String(s ?? '').replace(/[&<>"]/g, (c) => ({'&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;'}[c])); }

// ---------------- onglets ----------------
function show(v) {
  view = v;
  document.querySelectorAll('.view').forEach((s) => { s.hidden = s.dataset.view !== v; });
  document.querySelectorAll('.tabs button').forEach((b) => { if (b.dataset.tab === v) b.setAttribute('aria-current', 'page'); else b.removeAttribute('aria-current'); });
  if (v === 'settings') { loadWifi(); loadMotors(); }
  requestAnimationFrame(drawRadars);
}
document.querySelectorAll('.tabs button').forEach((b) => { b.onclick = () => show(b.dataset.tab); });

// ---------------- joysticks (multi-touch : un doigt par joystick) ----------------
function pad(el, horizontal, cb) {
  const knob = el.querySelector('.knob');
  let id = null;
  const set = (x, y) => {
    const r = el.clientWidth * 0.34;
    knob.style.transform = `translate(${x * r}px,${-y * r}px)`;
    el.classList.toggle('idle', x === 0 && y === 0);
    cb(x, y);
  };
  const move = (e) => {
    const b = el.getBoundingClientRect();
    let x = ((e.clientX - b.left) / b.width) * 2 - 1, y = -(((e.clientY - b.top) / b.height) * 2 - 1);
    if (horizontal) y = 0;
    const m = Math.hypot(x, y); if (m > 1) { x /= m; y /= m; }
    if (Math.abs(x) < 0.06) x = 0; if (Math.abs(y) < 0.06) y = 0;   // zone morte
    set(x, y);
  };
  el.addEventListener('pointerdown', (e) => { if (id !== null) return; id = e.pointerId; el.setPointerCapture(id); move(e); e.preventDefault(); });
  el.addEventListener('pointermove', (e) => { if (e.pointerId === id) move(e); });
  const end = (e) => { if (e.pointerId === id) { id = null; set(0, 0); } };
  el.addEventListener('pointerup', end); el.addEventListener('pointercancel', end); el.addEventListener('lostpointercapture', end);
  set(0, 0);
}
pad($('padMove'), false, (x, y) => { drive.roll = x; drive.pitch = y; });
pad($('padTurn'), true, (x) => { drive.yaw = x; });
setInterval(() => {
  if (!armed) return;
  const k = prefs.speed;
  send({t: 'drive', roll: +(drive.roll * k).toFixed(3), pitch: +(drive.pitch * k).toFixed(3), yaw: +(drive.yaw * k).toFixed(3)});
}, SEND_MS);

// ---------------- armement : appui maintenu, désarmement immédiat ----------------
(() => {
  const btn = $('armBtn');
  let t0 = 0, raf = 0;
  const reset = () => { cancelAnimationFrame(raf); t0 = 0; btn.style.setProperty('--p', 0); };
  const tick = () => {
    const p = (performance.now() - t0) / ARM_HOLD_MS;
    btn.style.setProperty('--p', Math.min(p, 1));
    if (p >= 1) { send({t: 'arm', on: true}); if (navigator.vibrate) navigator.vibrate(60); reset(); return; }
    raf = requestAnimationFrame(tick);
  };
  btn.addEventListener('pointerdown', (e) => {
    if (btn.disabled) return;
    if (armed) { send({t: 'arm', on: false}); return; }
    btn.setPointerCapture(e.pointerId); t0 = performance.now(); raf = requestAnimationFrame(tick);
  });
  ['pointerup', 'pointercancel', 'lostpointercapture'].forEach((ev) => btn.addEventListener(ev, reset));
})();

$('stop').onclick = () => {
  send({t: 'arm', on: false});
  api('/api/stop', {}).catch(() => {});
  if (navigator.vibrate) navigator.vibrate([40, 40, 40]);
};

// ---------------- vitesse ----------------
document.querySelectorAll('[data-speed]').forEach((b) => {
  b.onclick = () => { prefs.speed = +b.dataset.speed; savePrefs(); applyPrefs(); };
});

// ---------------- radar ----------------
const css = (n) => getComputedStyle(document.documentElement).getPropertyValue(n).trim();
const robotAngle = (a) => { const r = (a - prefs.lRot + 360) % 360; return prefs.lMir ? (360 - r) % 360 : r; };
let hover = null;

function drawRadar(cv, opts) {
  const dpr = window.devicePixelRatio || 1, b = cv.getBoundingClientRect();
  if (!b.width || !b.height) return null;
  cv.width = Math.round(b.width * dpr); cv.height = Math.round(b.height * dpr);
  const g = cv.getContext('2d'); g.scale(dpr, dpr);
  const W = b.width, H = b.height, cx = W / 2, cy = H / 2, R = Math.min(W, H) / 2 - 6;
  const max = prefs.lRange * 1000, s = R / max, sec = prefs.lSec;
  const accent = css('--accent'), line = css('--line'), muted = css('--muted'), orange = css('--orange'), red = css('--red'), ink = css('--ink');
  const neon = document.documentElement.dataset.theme === 'neon';
  const rad = (a) => ((a - 90) * Math.PI) / 180;

  g.fillStyle = css('--radar'); g.beginPath(); g.arc(cx, cy, R, 0, 7); g.fill();
  g.save(); if (neon) { g.shadowColor = accent; g.shadowBlur = 10; }
  g.strokeStyle = accent; g.globalAlpha = 0.7; g.lineWidth = 1.5; g.beginPath(); g.arc(cx, cy, R, 0, 7); g.stroke(); g.restore();
  // secteur avant
  g.fillStyle = accent; g.globalAlpha = 0.1; g.beginPath(); g.moveTo(cx, cy); g.arc(cx, cy, R, rad(-sec), rad(sec)); g.closePath(); g.fill(); g.globalAlpha = 1;
  // anneaux
  const step = max <= 1000 ? 250 : max <= 2000 ? 500 : max <= 4000 ? 1000 : 2000;
  g.strokeStyle = line; g.lineWidth = 1; g.fillStyle = muted; g.font = `12px ${css('--body')}`;
  for (let r = step; r < max; r += step) { g.beginPath(); g.arc(cx, cy, r * s, 0, 7); g.stroke(); if (!opts.compact || r % 1000 === 0 || max <= 2000) g.fillText(`${(r / 1000).toString().replace('.', ',')} m`, cx + 4, cy - r * s - 4); }
  g.beginPath(); g.moveTo(cx, cy - R); g.lineTo(cx, cy + R); g.moveTo(cx - R, cy); g.lineTo(cx + R, cy); g.stroke();

  let near = 0, nearA = 0, count = 0;
  if (lidar) {
    const ps = Math.max(2.5, R / 110);
    for (let a = 0; a < 360; a++) {
      const d = lidar[a]; if (!d) continue; count++;
      const ra = robotAngle(a), rr = ra > 180 ? ra - 360 : ra;
      const inSec = Math.abs(rr) <= sec;
      if (inSec && (!near || d < near)) { near = d; nearA = rr; }
      if (d > max) continue;
      const x = cx + Math.sin((ra * Math.PI) / 180) * d * s, y = cy - Math.cos((ra * Math.PI) / 180) * d * s;
      g.fillStyle = d < 300 ? red : inSec || d < 700 ? orange : accent;
      if (neon) { g.shadowColor = g.fillStyle; g.shadowBlur = 6; }
      g.beginPath(); g.arc(x, y, ps, 0, 7); g.fill();
    }
    g.shadowBlur = 0;
    if (near && near <= max) {
      const x = cx + Math.sin((nearA * Math.PI) / 180) * near * s, y = cy - Math.cos((nearA * Math.PI) / 180) * near * s;
      g.strokeStyle = near < 300 ? red : orange; g.lineWidth = 2; g.setLineDash([5, 5]);
      g.beginPath(); g.moveTo(cx, cy); g.lineTo(x, y); g.stroke(); g.setLineDash([]);
      g.beginPath(); g.arc(x, y, 9, 0, 7); g.stroke();
    }
  }
  // robot
  const rw = Math.max(14, R * 0.07);
  g.fillStyle = ink; g.beginPath(); g.roundRect(cx - rw / 2, cy - rw * 0.65, rw, rw * 1.3, 4); g.fill();
  g.fillStyle = accent; g.beginPath(); g.moveTo(cx, cy - rw * 1.15); g.lineTo(cx - rw * 0.35, cy - rw * 0.75); g.lineTo(cx + rw * 0.35, cy - rw * 0.75); g.fill();
  if (opts.hover && hover) {
    const dx = hover.x - cx, dy = hover.y - cy, d = Math.hypot(dx, dy) / s, a = ((Math.atan2(dx, -dy) * 180) / Math.PI + 360) % 360;
    $('lidarHover').textContent = `Curseur : ${Math.round(a > 180 ? a - 360 : a)}° · ${(d / 1000).toFixed(2).replace('.', ',')} m`;
  }
  return {near, nearA, count};
}
function drawRadars() {
  if (view === 'pilot') drawRadar($('radar'), {compact: true});
  if (view === 'lidar') { lastBig = drawRadar($('radarBig'), {hover: true}); lidarStat(); }
}
let lastBig = null;
function lidarStat() {
  const l = st.lidar || {}, r = lastBig || {};
  $('lidarStat').innerHTML = `${l.ok ? `${l.rps} tr/s · ${l.pts} points` : 'Lidar absent'} · ${r.count || 0} degrés mesurés<br>Devant (± ${prefs.lSec}°) : `
    + (r.near ? `<b>${(r.near / 1000).toFixed(2).replace('.', ',')} m</b> à ${r.nearA}°` : 'libre');
}
$('radarBig').addEventListener('pointermove', (e) => { const b = e.target.getBoundingClientRect(); hover = {x: e.clientX - b.left, y: e.clientY - b.top}; drawRadars(); });
$('radarBig').addEventListener('pointerleave', () => { hover = null; $('lidarHover').innerHTML = '&nbsp;'; });
window.addEventListener('resize', () => requestAnimationFrame(drawRadars));

async function lidarLoop() {
  for (;;) {
    const t0 = Date.now();
    if (connected && (view === 'pilot' || view === 'lidar') && !document.hidden) {
      try { lidar = await api('/api/lidar'); } catch { lidar = null; }
      drawRadars();
    }
    await new Promise((r) => setTimeout(r, Math.max(30, LIDAR_MS - (Date.now() - t0))));
  }
}
[['lRange', 'lRange'], ['lSec', 'lSec'], ['lRot', 'lRot']].forEach(([id, k]) => { $(id).onchange = () => { prefs[k] = +$(id).value; savePrefs(); drawRadars(); }; });
$('lMir').onchange = () => { prefs.lMir = $('lMir').checked; savePrefs(); drawRadars(); };

// ---------------- bras et caméra ----------------
const SERVOS = [[6, 'Caméra pan', 'cam'], [7, 'Caméra tilt', 'cam'], [0, 'Base', 'arm'], [1, 'Épaule', 'arm'], [2, 'Coude', 'arm'],
  [3, 'Poignet', 'arm'], [4, 'Rotation poignet', 'arm'], [5, 'Pince', 'arm']];
SERVOS.forEach(([ch, name, grp]) => {
  const row = document.createElement('div'); row.className = 'slider';
  row.innerHTML = `<span>${name}</span><input type="range" min="500" max="2500" step="10" value="1500" aria-label="${name}"><output>1500</output>`;
  const input = row.querySelector('input'), out = row.querySelector('output');
  let last = 0;
  input.oninput = () => { out.textContent = input.value; if (Date.now() - last > 60) { last = Date.now(); send({t: 'servo', ch, us: +input.value}); } };
  input.onchange = () => send({t: 'servo', ch, us: +input.value});
  $(grp === 'cam' ? 'camSliders' : 'armSliders').append(row);
});
$('releaseAll').onclick = () => SERVOS.forEach(([ch]) => api('/api/servo', {ch, us: 'off'}).catch(() => {}));

// ---------------- réglages ----------------
function applyPrefs() {
  document.documentElement.dataset.theme = prefs.theme;
  document.querySelector('meta[name=theme-color]').content = {neon: '#04070c', steampunk: '#160e07', sombre: '#0e1218'}[prefs.theme];
  document.querySelectorAll('[data-theme-pick]').forEach((b) => b.setAttribute('aria-checked', b.dataset.themePick === prefs.theme));
  document.querySelectorAll('[data-speed]').forEach((b) => b.setAttribute('aria-checked', +b.dataset.speed === prefs.speed));
  document.querySelector('.pilot').classList.toggle('swapped', prefs.swap);
  $('optSwap').checked = prefs.swap; $('optWake').checked = prefs.wake;
  $('lRange').value = prefs.lRange; $('lSec').value = prefs.lSec; $('lRot').value = prefs.lRot; $('lMir').checked = prefs.lMir;
  requestAnimationFrame(drawRadars);
}
document.querySelectorAll('[data-theme-pick]').forEach((b) => { b.onclick = () => { prefs.theme = b.dataset.themePick; savePrefs(); applyPrefs(); }; });
$('optSwap').onchange = () => { prefs.swap = $('optSwap').checked; savePrefs(); applyPrefs(); };
$('optWake').onchange = () => { prefs.wake = $('optWake').checked; savePrefs(); keepAwake(); };
$('fullscreen').onclick = () => (document.fullscreenElement ? document.exitFullscreen() : document.documentElement.requestFullscreen()).catch(() => {});

let wakeLock = null;
async function keepAwake() {
  try {
    if (prefs.wake && !document.hidden && 'wakeLock' in navigator && !wakeLock) {
      wakeLock = await navigator.wakeLock.request('screen');
      wakeLock.addEventListener('release', () => { wakeLock = null; });
    } else if (!prefs.wake && wakeLock) { await wakeLock.release(); }
  } catch { wakeLock = null; }
}
document.addEventListener('visibilitychange', keepAwake);

// Moteurs : sens des moteurs et des encodeurs, essai d'une roue
const WHEELS = ['avant gauche', 'arrière gauche', 'arrière droite', 'avant droite'];   // d'après le mixage du firmware
let motorCfg = null;
const motorRows = WHEELS.map((pos, i) => {
  const tr = document.createElement('tr');
  tr.innerHTML = `<td><b>M${i + 1}</b><small>${pos}</small></td><td><input type="checkbox" aria-label="Moteur M${i + 1} inversé"></td>`
    + `<td><input type="checkbox" aria-label="Encodeur M${i + 1} inversé"></td><td>—</td><td><button class="btn ghost">Essayer</button></td>`;
  const [mot, enc] = tr.querySelectorAll('input');
  mot.onchange = enc.onchange = () => saveMotors();
  tr.querySelector('button').onclick = async () => {
    try { await api('/api/motortest', {n: i + 1, dir: 1}); $('motorMsg').textContent = `M${i + 1} en marche avant pendant 0,7 s.`; }
    catch (e) { $('motorMsg').textContent = 'Refusé : ' + e.message; }
  };
  $('motorRows').append(tr);
  return {mot, enc, count: tr.children[3], btn: tr.querySelector('button')};
});
async function loadMotors() {
  try {
    motorCfg = await api('/api/motors');
    motorRows.forEach((r, i) => { r.mot.checked = !!motorCfg.motors[i]; r.enc.checked = !!motorCfg.encoders[i]; });
  } catch (e) { $('motorMsg').textContent = 'Lecture impossible : ' + e.message; }
}
async function saveMotors() {
  const mask = (k) => motorRows.reduce((m, r, i) => m | (r[k].checked ? 1 << i : 0), 0);
  try { await api('/api/motors', {motors: mask('mot'), encoders: mask('enc')}); $('motorMsg').textContent = 'Enregistré dans le robot.'; }
  catch (e) { $('motorMsg').textContent = 'Refusé : ' + e.message; loadMotors(); }
}
function renderMotors() {
  const locked = !connected || st.armed || radioActive() || st.test;
  motorRows.forEach((r, i) => {
    r.mot.disabled = r.enc.disabled = r.btn.disabled = locked;
    r.count.textContent = st.enc ? st.enc[i] : '—';
  });
}

// Wi-Fi
async function loadWifi() {
  try {
    const d = await api('/api/wifi');
    const ul = $('wifiSaved'); ul.replaceChildren();
    d.saved.forEach((ssid, i) => {
      const li = document.createElement('li');
      li.innerHTML = `<span>${esc(ssid)}</span>`;
      const del = document.createElement('button'); del.className = 'btn ghost'; del.textContent = 'Oublier';
      del.onclick = async () => { await api('/api/wifi/del', {i}).catch((e) => { $('wifiMsg').textContent = e.message; }); loadWifi(); };
      li.append(del); ul.append(li);
    });
    if (!d.saved.length) ul.innerHTML = '<li class="muted">Aucun réseau enregistré : le robot crée son point d\'accès.</li>';
  } catch (e) { $('wifiMsg').textContent = 'Lecture impossible : ' + e.message; }
}
$('wifiAdd').onsubmit = async (e) => {
  e.preventDefault();
  const f = new FormData(e.target);
  try { await api('/api/wifi/add', {ssid: f.get('ssid'), pass: f.get('pass')}); $('wifiMsg').textContent = 'Réseau enregistré.'; e.target.reset(); loadWifi(); }
  catch (err) { $('wifiMsg').textContent = err.message; }
};
$('wifiScan').onclick = async () => {
  $('wifiMsg').textContent = 'Recherche…';
  for (let i = 0; i < 20; i++) {
    const d = await api('/api/wifi/scan').catch(() => null);
    if (d && d.networks) {
      const nets = d.networks.sort((a, b) => b.rssi - a.rssi);
      $('wifiScanList').innerHTML = nets.map((n) => `<option value="${esc(n.ssid)}">${n.rssi} dBm${n.open ? ' · ouvert' : ''}</option>`).join('');
      $('wifiMsg').textContent = `${nets.length} réseau(x) trouvé(s) : choisis-le dans le champ « Réseau ».`;
      return;
    }
    await new Promise((r) => setTimeout(r, 800));
  }
  $('wifiMsg').textContent = 'La recherche n\'a rien donné.';
};

// Mise à jour (firmware.bin ou littlefs.bin)
$('updForm').onsubmit = (e) => {
  e.preventDefault();
  const file = new FormData(e.target).get('file');
  if (!file || !file.size) return;
  if (DEMO) { $('updMsg').textContent = 'Mode démo : pas de mise à jour.'; return; }
  const fs = /littlefs|spiffs/i.test(file.name);
  const fd = new FormData(); fd.append(fs ? 'filesystem' : 'firmware', file, file.name);
  const x = new XMLHttpRequest(), prog = $('updProg');
  prog.hidden = false; prog.value = 0; $('updMsg').textContent = '';
  x.upload.onprogress = (ev) => { prog.value = (ev.loaded / ev.total) * 100; };
  x.onload = () => { $('updMsg').textContent = x.responseText + (x.status === 200 ? ' : reconnexion dans quelques secondes.' : ''); };
  x.onerror = () => { $('updMsg').textContent = 'Erreur réseau.'; };
  x.open('POST', fs ? '/update?fs=1' : '/update'); x.send(fd);
};

// Installation (PWA)
let installEvent = null;
window.addEventListener('beforeinstallprompt', (e) => { e.preventDefault(); installEvent = e; $('installBtn').hidden = false; });
$('installBtn').onclick = async () => { if (!installEvent) return; installEvent.prompt(); await installEvent.userChoice; installEvent = null; $('installBtn').hidden = true; };
$('installHelp').innerHTML = matchMedia('(display-mode: fullscreen), (display-mode: standalone)').matches
  ? 'L\'application est installée.'
  : window.isSecureContext
    ? 'Menu de Chrome → « Installer l\'application » (ou le bouton ci-dessous).'
    : 'Chrome n\'autorise l\'installation que sur une adresse sûre. Une seule fois sur la tablette : ouvre '
      + '<b>chrome://flags/#unsafely-treat-insecure-origin-as-secure</b>, ajoute <b>http://mecanum.local,http://192.168.4.1</b>, '
      + 'active et relance Chrome. Sinon : menu → « Ajouter à l\'écran d\'accueil ».';

if ('serviceWorker' in navigator && window.isSecureContext && location.protocol !== 'file:') navigator.serviceWorker.register('sw.js').catch(() => {});

// =================== mode démo : robot simulé ===================
// Pièce de 4 x 3 m avec un meuble ; le robot se déplace d'après les commandes de la tablette.
const sim = {x: 1.2, y: 1.6, th: 0, armed: false, lastDrive: 0, bat: 7.9, t: 0, enc: [0, 0, 0, 0], inv: [1, 1, 0, 0], encInv: [0, 0, 0, 0]};
const WALLS = [[0, 0, 4, 0], [4, 0, 4, 3], [4, 3, 0, 3], [0, 3, 0, 0], [2.4, 0.9, 3.1, 0.9], [3.1, 0.9, 3.1, 1.5], [3.1, 1.5, 2.4, 1.5], [2.4, 1.5, 2.4, 0.9]];
function simLidar() {
  const out = new Array(360).fill(0);
  for (let a = 0; a < 360; a++) {
    if (Math.random() < 0.04) continue;                     // quelques trous de mesure
    const ang = sim.th + (a * Math.PI) / 180, dx = Math.sin(ang), dy = -Math.cos(ang);
    let best = Infinity;
    for (const [x1, y1, x2, y2] of WALLS) {
      const ex = x2 - x1, ey = y2 - y1, den = dx * ey - dy * ex; if (Math.abs(den) < 1e-9) continue;
      const t = ((x1 - sim.x) * ey - (y1 - sim.y) * ex) / den, u = ((x1 - sim.x) * dy - (y1 - sim.y) * dx) / den;
      if (t > 0.05 && u >= 0 && u <= 1 && t < best) best = t;
    }
    if (best < 8) out[a] = Math.round(best * 1000 + (Math.random() - 0.5) * 12);
  }
  return out;
}
function simStatus() {
  const l = simLidar();
  let front = 0;
  for (let a = -15; a <= 15; a++) { const d = l[(a + 360) % 360]; if (d && (!front || d < front)) front = d; }
  const pct = Math.round(Math.max(0, Math.min(100, ((sim.bat - 6.6) / 1.8) * 100)));
  return {bat: sim.bat.toFixed(2), bat_pct: pct, src: sim.armed ? 'web' : 'none', armed: sim.armed, test: false,
    elrs: {link: false}, espnow: {link: false, peer: ''}, enc: sim.enc.map((c, i) => (sim.encInv[i] ? -c : c)), pca: true,
    lidar: {ok: true, rps: '6.5', pts: 412, front, front_deg: 0},
    wifi: {mode: 'sta', ssid: 'Maison', ip: '192.168.1.42', rssi: -48 - Math.round(Math.random() * 4)}, uptime: Math.round(sim.t) + 754};
}
class DemoSocket {
  constructor() {
    this.readyState = 0;
    setTimeout(() => { this.readyState = 1; this.onopen && this.onopen(); this.push(); }, 300);
    this.timer = setInterval(() => this.step(), 50);
  }
  push() { this.onmessage && this.onmessage({data: JSON.stringify(simStatus())}); }
  step() {
    const dt = 0.05; sim.t += dt; sim.bat = Math.max(6.6, sim.bat - 0.00003);
    if (sim.armed && performance.now() - sim.lastDrive > 2000) sim.armed = false;   // comme WEB_DISARM_MS
    if (sim.armed && sim.cmd) {
      const {roll, pitch, yaw} = sim.cmd, v = 0.7;
      const nx = sim.x + (Math.cos(sim.th) * roll + Math.sin(sim.th) * pitch) * v * dt;
      const ny = sim.y + (Math.sin(sim.th) * roll - Math.cos(sim.th) * pitch) * v * dt;
      const inBox = nx > 2.25 && nx < 3.25 && ny > 0.75 && ny < 1.65;
      if (nx > 0.15 && nx < 3.85 && ny > 0.15 && ny < 2.85 && !inBox) { sim.x = nx; sim.y = ny; }
      sim.th += yaw * 2 * dt;
    }
    if (Math.round(sim.t / dt) % 5 === 0) this.push();
  }
  send(text) {
    const m = JSON.parse(text);
    if (m.t === 'arm') { sim.armed = !!m.on; sim.lastDrive = performance.now(); this.push(); }
    if (m.t === 'drive') { sim.cmd = m; sim.lastDrive = performance.now(); }
  }
}
const demoNets = ['Maison'];
async function demoApi(path, data) {
  await new Promise((r) => setTimeout(r, 40));
  if (path === '/api/lidar') return simLidar();
  if (path === '/api/stop') { sim.armed = false; return {ok: true}; }
  if (path === '/api/servo') return {ok: true};
  if (path === '/api/motors' && !data) return {motors: sim.inv.slice(), encoders: sim.encInv.slice()};
  if (path === '/api/motors') { if (sim.armed) throw new Error('robot armé'); sim.inv = [0, 1, 2, 3].map((i) => (+data.motors >> i) & 1); sim.encInv = [0, 1, 2, 3].map((i) => (+data.encoders >> i) & 1); return {ok: true}; }
  if (path === '/api/motortest') {
    if (sim.armed) throw new Error('robot armé');
    const i = +data.n - 1, t0 = performance.now();
    const spin = setInterval(() => { sim.enc[i] += 23; if (performance.now() - t0 > 700) clearInterval(spin); }, 50);
    return {ok: true};
  }
  if (path === '/api/wifi') return {saved: demoNets.slice(), max: 5};
  if (path === '/api/wifi/add') { if (!data.ssid) throw new Error('SSID vide'); demoNets.push(data.ssid); return {ok: true}; }
  if (path === '/api/wifi/del') { demoNets.splice(+data.i, 1); return {ok: true}; }
  if (path === '/api/wifi/scan') return {networks: [{ssid: 'Maison', rssi: -47, open: false}, {ssid: 'Atelier', rssi: -63, open: false}, {ssid: 'Invités', rssi: -78, open: true}]};
  throw new Error('inconnu en démo');
}

// ---------------- démarrage ----------------
applyPrefs();
show('pilot');
render();
connect();
lidarLoop();
keepAwake();
