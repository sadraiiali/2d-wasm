const CACHE_VERSION = 'soccerwindow2-v4';
const PRECACHE = [
  './icons/icon-192.png',
  './icons/icon-512.png',
];

const NETWORK_FIRST = [
  '/bridge.js',
  'bridge.js',
  'index.html',
  'soccerwindow2.js',
  'soccerwindow2.wasm',
  'qtloader.js',
  'service-worker.js',
];

function isNetworkFirst(url) {
  const path = url.pathname;
  const base = path.substring(path.lastIndexOf('/') + 1);
  return NETWORK_FIRST.includes(path) || NETWORK_FIRST.includes(base);
}

self.addEventListener('install', (event) => {
  event.waitUntil(
    caches.open(CACHE_VERSION).then((cache) => cache.addAll(PRECACHE)),
  );
  self.skipWaiting();
});

self.addEventListener('activate', (event) => {
  event.waitUntil(
    caches.keys().then((keys) =>
      Promise.all(
        keys.filter((key) => key !== CACHE_VERSION).map((key) => caches.delete(key)),
      ),
    ),
  );
  self.clients.claim();
});

self.addEventListener('fetch', (event) => {
  const request = event.request;
  if (request.method !== 'GET') {
    return;
  }

  const url = new URL(request.url);
  if (url.origin !== self.location.origin) {
    return;
  }

  if (isNetworkFirst(url)) {
    event.respondWith(
      fetch(request).catch(() => caches.match(request)),
    );
    return;
  }

  event.respondWith(
    caches.match(request).then((cached) => {
      const network = fetch(request)
        .then((response) => {
          if (response && response.status === 200 && response.type === 'basic') {
            const copy = response.clone();
            caches.open(CACHE_VERSION).then((cache) => cache.put(request, copy));
          }
          return response;
        })
        .catch(() => cached);

      return cached || network;
    }),
  );
});