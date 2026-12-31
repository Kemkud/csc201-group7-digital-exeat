/*
 * openmap.js
 * A map of OpenStreetMap. It is the map of the website until its host has a key of Google,
 * and it takes over when Google's map does not load. The browser fetches it in small squares.
 * The drawing itself is done by Leaflet, a free library in the lib folder.
 *
 * map.js uses this file and google.js in the same way, so both return the same functions.
 */
import { h } from './ui.js';

const SQUARES = 'https://tile.openstreetmap.org/{z}/{x}/{y}.png';
const THANKS = '&copy; <a href="https://www.openstreetmap.org/copyright" target="_blank" rel="noopener">OpenStreetMap</a> contributors';

let library = null;

function loadLibrary() {
  library ??= new Promise((resolve, reject) => {
    document.head.prepend(h('link', { rel: 'stylesheet', href: '/lib/leaflet/leaflet.css' }));
    document.head.append(h('script', { src: '/lib/leaflet/leaflet.js', onload: () => resolve(window.L), onerror: reject }));
  });
  return library;
}

/* Puts the map in a box. centre is [north, east]. */
export async function openMap(box, centre) {
  const L = await loadLibrary();
  const map = L.map(box, { minZoom: 5, maxZoom: 18, zoomSnap: .5, zoomControl: false });
  L.control.zoom({ position: 'topright' }).addTo(map);
  map.attributionControl.setPrefix(false);
  L.tileLayer(SQUARES, { maxZoom: 19, attribution: THANKS, referrerPolicy: 'strict-origin-when-cross-origin' }).addTo(map);
  map.setView(centre, 9);

  /* The map is printed on the paper of the page: a sheet in its colour lies over the picture. */
  const sheet = map.createPane('sheet');
  function moveSheet() {
    const size = map.getSize();
    L.DomUtil.setPosition(sheet, map.containerPointToLayerPoint([-200, -200]));
    sheet.style.width = `${size.x + 400}px`;
    sheet.style.height = `${size.y + 400}px`;
  }
  map.on('move viewreset resize zoomend', moveSheet);
  moveSheet();

  /* Only a student who walks may slide. When the map itself moves, everybody stays on their place. */
  map.on('movestart zoomstart viewreset', () => {
    for (const pole of box.querySelectorAll('.walks')) pole.classList.remove('walks');
  });
  const watcher = new ResizeObserver(() => map.invalidateSize({ pan: false }));
  watcher.observe(box);

  return {
    size: () => map.getSize(),
    pointOf: (place) => map.latLngToContainerPoint(place),
    onMove: (work) => map.on('moveend', work),

    /* The two buttons and the line at the bottom, each as [left, top, right, bottom] */
    taken() {
      const { x, y } = map.getSize();
      return [[x - 56, 0, x, 96], [x - 170, y - 20, x, y]];
    },

    fit(points) {
      map.fitBounds(L.latLngBounds(points), { paddingTopLeft: [28, 48], paddingBottomRight: [72, 32], maxZoom: 14, animate: false });
    },

    /* Draws a line of one or more parts. Every part is a list of places. */
    line(parts, { color, weight, opacity = 1, isDashed = false }) {
      const line = L.polyline(parts, { color, weight, opacity, dashArray: isDashed ? '2 7' : null, interactive: false }).addTo(map);
      return { change: (now) => line.setLatLngs(now), remove: () => line.remove() };
    },

    /*
     * Puts something from the page on a place. A higher level lies on top.
     * onChoose: what a tap on it does, or null.
     */
    put(element, place, { level, title = '', onChoose = null }) {
      const icon = L.divIcon({ className: 'pole', iconSize: [0, 0], html: element });
      const marker = L.marker(place, { icon, title, alt: title, keyboard: onChoose !== null, interactive: onChoose !== null, riseOnHover: true, zIndexOffset: level * 1000 }).addTo(map);
      if (onChoose) marker.on('click', onChoose);
      return {
        walkTo(next) {
          marker.getElement().classList.add('walks');
          marker.setLatLng(next);
        },
        remove: () => marker.remove(),
      };
    },

    close() {
      watcher.disconnect();
      map.remove();
    },
  };
}
