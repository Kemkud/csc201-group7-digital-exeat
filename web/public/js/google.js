/*
 * google.js
 * A real Google map. Google draws the map, and this file puts our roads and students on it.
 * It needs a key of Google, which only the host of the website has: see "Host it" in the
 * README. Google can refuse the key, or be too slow. Then map.js uses openmap.js instead.
 *
 * map.js uses this file and openmap.js in the same way, so both return the same functions.
 */
import { h } from './ui.js';
import { calmly } from './live.js';

const LONGEST_WAIT = 12000;                         // milliseconds, before we stop waiting for Google
const MARGIN = .01;                                 // degrees, about 1 km, so a short road is not shown too close

let library = null;
let sheet = null;                                   // the map. Google counts every new one, so a page makes only one.

/* Google calls this function when it refuses the key, and when the free maps of the day are used up. */
const refusal = new Promise((resolve) => { window.gm_authFailure = resolve; });

/* Fetches Google's own program, which draws the map. */
function loadLibrary(key) {
  library ??= new Promise((resolve, reject) => {
    const fields = new URLSearchParams({
      key,
      v: 'quarterly',                               // the version that changes least often
      loading: 'async',
      callback: 'googleIsReady',
      language: 'en',
      region: 'NG',
      auth_referrer_policy: 'origin',               // Google hears the name of the website, not the address of the page
    });
    window.googleIsReady = () => {
      const { maps } = window.google;
      Promise.all([maps.importLibrary('core'), maps.importLibrary('maps')])
        .then(([{ LatLng }, { Map, OverlayView, Polyline }]) => resolve({ LatLng, Map, OverlayView, Polyline }), reject);
    };
    document.head.append(h('script', { src: `https://maps.googleapis.com/maps/api/js?${fields}`, onerror: reject }));
    setTimeout(reject, LONGEST_WAIT, new Error('Google Maps is too slow.'));
  });
  return library;
}

/* Makes the map. The ruler is an empty layer that knows where a place is on the screen. */
function makeSheet({ Map, OverlayView }, element, [lat, lng]) {
  const map = new Map(element, {
    center: { lat, lng },
    zoom: 9,
    minZoom: 5,
    gestureHandling: 'greedy',                      // one finger moves the map
    clickableIcons: false,                          // a tap is for a student, not for a shop
    mapTypeControl: true,                           // the button for the satellite picture
    fullscreenControl: true,
    zoomControl: true,
    cameraControl: false,
    streetViewControl: false,
  });
  /* Without a billing account, Google writes on the map that this page cannot load it correctly. */
  new MutationObserver(() => {
    if (element.querySelector('.dismissButton')) window.gm_authFailure();
  }).observe(element, { childList: true, subtree: true });

  const ruler = new OverlayView();
  const isReady = new Promise((resolve) => { ruler.onAdd = resolve; });
  ruler.draw = () => {};
  ruler.onRemove = () => {};
  ruler.setMap(map);
  return { element, map, ruler, isReady };
}

/* Google asks every website that shows its map to say this. The roads need their own thanks. */
function makeNote() {
  const link = (address, words) => h('a', { href: address, target: '_blank', rel: 'noopener' }, words);
  return h('p', { class: 'mapnote' }, 'The map is by Google. The ', link('https://maps.google.com/help/terms_maps/', 'Google Maps terms'), ' and the ',
    link('https://policies.google.com/privacy', 'Google privacy policy'), ' apply to it. The roads that we draw on it come from ',
    link('https://www.openstreetmap.org/copyright', 'OpenStreetMap'), ' contributors.');
}

/* Puts the map in a box. centre is [north, east]. */
export async function googleMap(box, centre, key) {
  const refused = refusal.then(() => { throw new Error('Google refused the key.'); });
  const { LatLng, OverlayView, Polyline, ...rest } = await Promise.race([refused, loadLibrary(key)]);
  const element = sheet?.element ?? h('div', { class: 'google' });
  box.append(element);
  sheet ??= makeSheet({ OverlayView, ...rest }, element, centre);
  const { map, ruler } = sheet;
  await Promise.race([refused, sheet.isReady]);

  const things = new Set();                         // the lines and flags on the map, to take away at the end
  const listeners = [];
  const note = makeNote();
  let tidy = () => {};                              // what to do after the map has moved
  box.parentNode?.append(note);

  function size() {
    const screen = element.contains(document.fullscreenElement) ? document.fullscreenElement : element;
    return { x: screen.clientWidth, y: screen.clientHeight };
  }

  return {
    whenRefused: (work) => refusal.then(work),
    size,
    pointOf: ([lat, lng]) => ruler.getProjection().fromLatLngToContainerPixel(new LatLng(lat, lng)),

    /* Google's buttons, its logo and its line at the bottom, each as [left, top, right, bottom] */
    taken() {
      const { x, y } = size();
      return [[0, 0, 130, 54], [x - 54, 0, x, 54], [x - 54, y - 112, x, y], [0, y - 28, 76, y], [0, y - 16, x, y]];
    },

    onMove(work) {
      tidy = calmly(work, 100);
      listeners.push(map.addListener('idle', tidy));
    },

    fit(points) {
      const north = points.map((point) => point[0]);
      const east = points.map((point) => point[1]);
      const edges = { south: Math.min(...north) - MARGIN, west: Math.min(...east) - MARGIN, north: Math.max(...north) + MARGIN, east: Math.max(...east) + MARGIN };
      map.fitBounds(edges, { top: 48, right: 60, bottom: 44, left: 28 });
    },

    /* Draws a line of one or more parts. Every part is a list of places. */
    line(parts, { color, weight, opacity = 1, isDashed = false }) {
      const dash = { icon: { path: 'M 0,-1 0,1', scale: 1, strokeColor: color, strokeWeight: weight, strokeOpacity: opacity }, repeat: '9px' };
      const look = { map, clickable: false, zIndex: things.size, strokeColor: color, strokeWeight: weight, strokeOpacity: isDashed ? 0 : opacity, icons: isDashed ? [dash] : [] };
      const lines = [];
      const thing = {
        change(now) {
          while (lines.length > now.length) lines.pop().setMap(null);
          now.forEach((part, i) => {
            lines[i] ??= new Polyline(look);
            lines[i].setPath(part.map(([lat, lng]) => ({ lat, lng })));
          });
        },
        remove() {
          thing.change([]);
          things.delete(thing);
        },
      };
      thing.change(parts);
      things.add(thing);
      return thing;
    },

    /*
     * Puts something from the page on a place. A higher level lies on top.
     * onChoose: what a tap on it does, or null.
     */
    put(content, place, { level, title = '', onChoose = null }) {
      const pole = onChoose ? h('button', { class: 'pole', type: 'button', title, onclick: onChoose }, content) : h('div', { class: 'pole' }, content);
      const layer = new OverlayView();
      let at = new LatLng(...place);
      function stand() {
        const point = layer.getProjection()?.fromLatLngToDivPixel(at);
        if (point) pole.style.transform = `translate(${point.x}px, ${point.y}px)`;
      }
      layer.onAdd = () => {
        layer.getPanes().overlayMouseTarget.append(pole);
        tidy();
      };
      layer.draw = () => {                          // Google calls this when the map itself has moved
        pole.classList.remove('walks');
        stand();
      };
      layer.onRemove = () => pole.remove();
      if (onChoose) OverlayView.preventMapHitsFrom(pole);       // two taps on a student must not zoom the map
      pole.style.setProperty('--level', level);
      layer.setMap(map);
      const thing = {
        walkTo(next) {
          at = new LatLng(...next);
          if (!pole.isConnected) return;
          pole.classList.add('walks');
          stand();
        },
        remove() {
          layer.setMap(null);
          things.delete(thing);
        },
      };
      things.add(thing);
      return thing;
    },

    close() {
      for (const listener of listeners) listener.remove();
      for (const thing of [...things]) thing.remove();
      if (element.parentNode === box) element.remove();
      note.remove();
    },
  };
}
