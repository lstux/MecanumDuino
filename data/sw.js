// Service worker : garde la coque de l'app (HTML, CSS, JS, polices, icônes) pour démarrer vite et
// hors ligne. Les données du robot (/api, /ws, /update) ne passent jamais par le cache.
// Changer VERSION à chaque modification de l'interface pour forcer la mise à jour.
const VERSION = 'mecanum-ui-1';
const SHELL = ['./', 'index.html', 'app.css', 'app.js', 'manifest.webmanifest', 'icon.svg', 'icon-192.png', 'icon-512.png',
  'fonts/orbitron-latin-500-normal.woff2', 'fonts/orbitron-latin-700-normal.woff2', 'fonts/exo-2-latin-400-normal.woff2',
  'fonts/exo-2-latin-600-normal.woff2', 'fonts/cinzel-latin-700-normal.woff2', 'fonts/alegreya-sans-latin-400-normal.woff2',
  'fonts/alegreya-sans-latin-700-normal.woff2', 'fonts/space-grotesk-latin-700-normal.woff2'];

self.addEventListener('install', (e) => {
  e.waitUntil(caches.open(VERSION).then((c) => c.addAll(SHELL)).then(() => self.skipWaiting()));
});
self.addEventListener('activate', (e) => {
  e.waitUntil(caches.keys().then((ks) => Promise.all(ks.filter((k) => k !== VERSION).map((k) => caches.delete(k))))
    .then(() => self.clients.claim()));
});
// Réseau d'abord (le robot sert toujours la dernière version), cache si le robot ne répond pas.
self.addEventListener('fetch', (e) => {
  const url = new URL(e.request.url);
  if (e.request.method !== 'GET' || url.origin !== location.origin || /\/(api|ws|update)(\/|$)/.test(url.pathname)) return;
  e.respondWith(fetch(e.request).then((r) => {
    if (r.ok) { const copy = r.clone(); caches.open(VERSION).then((c) => c.put(e.request, copy)); }
    return r;
  }).catch(() => caches.match(e.request).then((r) => r || caches.match('index.html'))));
});
