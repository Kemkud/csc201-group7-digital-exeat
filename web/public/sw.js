/*
 * sw.js
 * Keeps a copy of the pages on the phone, so a student can still open the pass when
 * there is no network. The newest version always comes first; the copy is only used
 * when the network fails.
 */
const STORE = 'exeat-pages';

self.addEventListener('install', () => self.skipWaiting());
self.addEventListener('activate', (event) => event.waitUntil(self.clients.claim()));

self.addEventListener('fetch', (event) => {
  const { request } = event;
  const url = new URL(request.url);
  if (request.method !== 'GET' || url.origin !== location.origin || url.pathname.startsWith('/api/')) return;

  event.respondWith((async () => {
    const store = await caches.open(STORE);
    try {
      const answer = await fetch(request);
      if (answer.ok && !answer.redirected) event.waitUntil(store.put(request, answer.clone()));
      return answer;
    } catch (error) {
      const copy = await store.match(request, { ignoreSearch: true });
      if (copy) return copy;
      throw error;
    }
  })());
});
