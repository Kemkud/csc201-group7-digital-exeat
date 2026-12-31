/*
 * map.js
 * Draws the map. The roads and the places come from the C code. The picture under them
 * comes from OpenStreetMap, in small squares that the browser loads while somebody looks.
 * The drawing itself is done by Leaflet, a free library in the lib folder.
 */
import { ask, h } from './ui.js';
import { firstName, isLive } from './roadmap.js';

const SQUARES = 'https://tile.openstreetmap.org/{z}/{x}/{y}.png';
const THANKS = '&copy; <a href="https://www.openstreetmap.org/copyright" target="_blank" rel="noopener">OpenStreetMap</a> contributors';
const INK = '#1b1f4b';
const VIOLET = '#5a2ba0';

let library = null;
const roads = new Map();                            // every road is asked for only once

function loadLibrary() {
  library ??= new Promise((resolve, reject) => {
    document.head.prepend(h('link', { rel: 'stylesheet', href: '/lib/leaflet/leaflet.css' }));
    document.head.append(h('script', { src: '/lib/leaflet/leaflet.js', onload: () => resolve(window.L), onerror: reject }));
  });
  return library;
}

/* A trail has holes where the phone was silent. Those parts are drawn thinly, as a guess. */
function splitTrail(places) {
  const seen = [];
  const silent = [];
  places.forEach(([lat, lng, isAfterSilence], i) => {
    if (i === 0 || isAfterSilence) seen.push([]);
    if (isAfterSilence) silent.push([places[i - 1].slice(0, 2), [lat, lng]]);
    seen.at(-1).push([lat, lng]);
  });
  return { seen, silent };
}

async function roadTo(town) {
  if (!roads.has(town)) {
    const answer = await ask('road', { town });
    if (!answer.ok) return null;
    roads.set(town, answer);
  }
  return roads.get(town);
}

/*
 * Puts a map in a box on the page.
 * choose: what to do when somebody taps a student, or null if there is only one.
 */
export async function makeMap(box, choose = null) {
  const L = await loadLibrary();
  const map = L.map(box, { minZoom: 5, maxZoom: 18, zoomSnap: .5, zoomControl: false });
  L.control.zoom({ position: 'topright' }).addTo(map);
  map.attributionControl.setPrefix(false);
  L.tileLayer(SQUARES, { maxZoom: 19, attribution: THANKS, referrerPolicy: 'strict-origin-when-cross-origin' }).addTo(map);
  map.setView([7.744, 4.5455], 9);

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

  /* A student must not slide across the map while it is being zoomed. */
  map.on('zoomstart', () => box.classList.add('zooming'));
  map.on('zoomend', () => setTimeout(() => box.classList.remove('zooming'), 60));
  const watcher = new ResizeObserver(() => map.invalidateSize({ pan: false }));
  watcher.observe(box);

  const roadLayer = L.layerGroup().addTo(map);
  const flags = new Map();                          // the flag of every student on the map
  let road = '';                                    // whose roads are drawn
  let trail = null;
  let fitted = '';                                  // what the map was last moved to

  const flag = (className, text, attributes = {}) => {
    const element = h('span', { class: `flag ${className}` }, h('b', {}, text), h('i'));
    return L.divIcon({ className: 'pole', iconSize: [0, 0], html: element, ...attributes });
  };
  const school = L.marker([7.744, 4.5455], { icon: flag('school', 'School'), keyboard: false, interactive: false, zIndexOffset: -500 }).addTo(map);

  /*
   * Moves the names of students who are close together, so no name lies on another. Late
   * students choose first. A name that finds no room is hidden until somebody points at it.
   */
  function spreadNames() {
    const taken = [];
    const isLate = (marker) => marker.getElement().firstChild.classList.contains('late');
    const order = [...flags.values()].sort((a, b) => isLate(b) - isLate(a));
    for (const marker of [...order, school]) {
      const element = marker.getElement().firstChild;
      const name = element.firstChild;
      const { x, y } = map.latLngToContainerPoint(marker.getLatLng());
      const [wide, tall] = [name.offsetWidth, name.offsetHeight];
      const sides = { '': [x - 2, y - 13 - tall], below: [x - 2, y + 13], left: [x + 2 - wide, y - 13 - tall], 'left below': [x + 2 - wide, y + 13] };
      const isFree = ([left, top]) => taken.every((box) => left + wide <= box[0] || left >= box[2] || top + tall <= box[1] || top >= box[3]);
      const side = Object.keys(sides).find((key) => isFree(sides[key]));
      element.classList.toggle('nameless', side === undefined);
      if (side === undefined) continue;
      element.classList.toggle('below', side.includes('below'));
      element.classList.toggle('left', side.includes('left'));
      const [left, top] = sides[side];
      taken.push([left, top, left + wide, top + tall]);
    }
  }
  map.on('zoomend', spreadNames);

  /* Puts the students on the map, and takes away the ones who are not in the list any more. */
  function showStudents(trips) {
    const wanted = trips.filter((trip) => trip.journey?.lat);
    for (const [id, marker] of flags) {
      if (!wanted.some((trip) => trip.id === id)) {
        marker.remove();
        flags.delete(id);
      }
    }
    for (const trip of wanted) {
      const place = [trip.journey.lat, trip.journey.lng];
      let marker = flags.get(trip.id);
      if (!marker) {
        marker = L.marker(place, { icon: flag('', firstName(trip)), title: trip.name, alt: trip.name, keyboard: choose !== null, interactive: choose !== null, riseOnHover: true });
        if (choose) marker.on('click', () => choose(trip.id));
        marker.addTo(map);
        flags.set(trip.id, marker);
      }
      marker.setLatLng(place);
      const look = marker.getElement().firstChild.classList;
      look.toggle('late', trip.status === 'Overdue' || trip.journey.tooLate);
      look.toggle('live', isLive(trip));
    }
    spreadNames();
  }

  const fit = (points, key) => {
    if (fitted === key || points.length === 0) return;
    fitted = key;
    map.fitBounds(L.latLngBounds(points), { paddingTopLeft: [28, 48], paddingBottomRight: [72, 32], maxZoom: 14, animate: false });
  };

  /* Everybody who is out, and the roads that they are on */
  async function showAll(trips) {
    const towns = [...new Set(trips.filter((trip) => trip.journey).map((trip) => trip.journey.town))].sort();
    showStudents(trips);
    if (road !== towns.join()) {
      road = towns.join();
      trail = null;
      roadLayer.clearLayers();
      for (const town of towns) {
        const line = await roadTo(town);
        if (road !== towns.join()) return;          // somebody has chosen a student meanwhile
        if (line) L.polyline(line.points, { color: INK, weight: 2.5, opacity: .55, interactive: false }).addTo(roadLayer);
      }
    }
    const places = trips.filter((trip) => trip.journey?.lat).map((trip) => [trip.journey.lat, trip.journey.lng]);
    if (places.length > 0) fit([[7.744, 4.5455], ...places], 'all');
  }

  /* One student, with the road and the trail */
  async function showOne(trip) {
    if (!trip.journey) return;
    const { town } = trip.journey;
    const wanted = `one ${trip.id}`;
    const isNew = road !== wanted;
    road = wanted;
    const line = await roadTo(town);
    if (road !== wanted) return;
    if (isNew) {
      roadLayer.clearLayers();
      trail = null;
    }
    if (line && isNew) {
      L.polyline(line.points, { color: INK, weight: 9, interactive: false }).addTo(roadLayer);
      L.polyline(line.points, { color: '#fff', weight: 5, interactive: false }).addTo(roadLayer);
      for (const stop of line.stops.slice(1)) {
        L.circleMarker(line.points[stop.at], { radius: 6, color: INK, weight: 3, fillColor: '#fff', fillOpacity: 1 }).bindTooltip(stop.name, { direction: 'top', offset: [0, -6] }).addTo(roadLayer);
      }
    }
    trail ??= {
      seen: L.polyline([], { color: VIOLET, weight: 4, interactive: false }).addTo(roadLayer),
      silent: L.polyline([], { color: VIOLET, weight: 2, dashArray: '2 7', interactive: false }).addTo(roadLayer),
    };
    const { seen, silent } = splitTrail(trip.journey.trail);
    trail.seen.setLatLngs(seen);
    trail.silent.setLatLngs(silent);
    showStudents([trip]);
    if (line) fit(line.points, `trip ${trip.id}`);
  }

  function close() {
    watcher.disconnect();
    map.remove();
  }

  return { showAll, showOne, close, forgetView: () => { fitted = ''; } };
}
