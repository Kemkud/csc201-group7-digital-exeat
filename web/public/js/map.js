/*
 * map.js
 * Decides what is on the map: the roads, the students and their names. The roads and the
 * places come from the C code. The map under them is Google's (google.js) if the host of
 * the website has a key for it, and otherwise a map of OpenStreetMap (openmap.js).
 */
import { ask, h } from './ui.js';
import { firstName, isLive } from './roadmap.js';
import { googleMap } from './google.js';
import { openMap } from './openmap.js';

const SCHOOL = [7.744, 4.5455];                     // north, east
const INK = '#1b1f4b';
const VIOLET = '#5a2ba0';

const roads = new Map();                            // every road is asked for only once

async function roadTo(town) {
  if (!roads.has(town)) {
    const answer = await ask('road', { town });
    if (!answer.ok) return null;
    roads.set(town, answer);
  }
  return roads.get(town);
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

/* ---- The two maps ---- */

/* Asks our server for the key of Google. It is empty if the host has not added one. */
async function googleKey() {
  try {
    const answer = await fetch('/api/map', { method: 'POST' });
    return (await answer.json()).key ?? '';
  } catch {
    return '';
  }
}

/* Waits until the box has a size. On a page that is not in sight, no map can be drawn. */
function inSight(box) {
  return new Promise((resolve) => {
    const watcher = new ResizeObserver(() => {
      if (box.clientWidth === 0) return;
      watcher.disconnect();
      resolve();
    });
    watcher.observe(box);
  });
}

/*
 * Puts a map in a box on the page.
 * choose: what to do when somebody taps a student, or null if there is only one.
 */
export async function makeMap(box, choose = null) {
  await inSight(box);
  const key = await googleKey();
  const google = key === '' ? null : await googleMap(box, SCHOOL, key).catch(() => null);
  let show = null;                                  // shows the newest trips, on whichever map there is
  let isOpen = true;
  let map;

  async function useOpenMap() {
    box.replaceChildren();
    map = drawOn(await openMap(box, SCHOOL), choose);
    if (!isOpen) map.close();
    else show?.();
  }

  if (google === null) {
    await useOpenMap();
  } else {
    map = drawOn(google, choose);
    google.whenRefused(() => {
      if (!isOpen) return;
      map.close();
      useOpenMap().catch(() => box.replaceChildren(h('p', { class: 'none' }, 'The map did not load.')));
    });
  }

  return {
    showAll(trips) {
      show = () => map.showAll(trips);
      show();
    },
    showOne(trip) {
      show = () => map.showOne(trip);
      show();
    },
    forgetView: () => map.forgetView(),
    close() {
      isOpen = false;
      map.close();
    },
  };
}

/* ---- What is on the map ---- */

function drawOn(ground, choose) {
  const flags = new Map();                          // the flag of every student on the map
  let lines = [];                                   // the roads and the trail
  let stops = [];                                   // the towns on the road of one student
  let road = '';                                    // whose roads are drawn
  let trail = null;
  let fitted = '';                                  // what the map was last moved to
  let isClosed = false;

  /* A flag is a dot on a place, with a name next to it. */
  function putFlag(look, name, place, options) {
    const element = h('span', { class: `flag ${look}` }, h('b', {}, name), h('i'));
    return { element, place, pole: ground.put(element, place, options) };
  }
  const school = putFlag('school', 'School', SCHOOL, { level: 1 });

  /*
   * Moves the names of students who are close together. Every name tries six places around
   * its student and takes the one where it covers least: other names, other dots, the
   * buttons of the map, or its edge. Late students choose first. A name that would cover
   * too much is hidden until somebody points at it.
   */
  function spreadNames() {
    if (isClosed) return;
    const shown = [...flags.values(), school].filter(({ element }) => element.isConnected);
    const isLate = ({ element }) => element.classList.contains('late');
    const covered = (a, b) => Math.max(0, Math.min(a[2], b[2]) - Math.max(a[0], b[0])) * Math.max(0, Math.min(a[3], b[3]) - Math.max(a[1], b[1]));
    const all = (box, others) => others.reduce((sum, other) => sum + covered(box, other), 0);
    const view = [0, 0, ground.size().x, ground.size().y];
    const dots = [...shown, ...stops].map(({ place }) => ground.pointOf(place)).map(({ x, y }) => [x - 8, y - 8, x + 8, y + 8]);
    const names = ground.taken();                   // the boxes that are not free any more
    for (const flag of shown.sort((a, b) => isLate(b) - isLate(a))) {
      const { element } = flag;
      const { offsetWidth: wide, offsetHeight: tall } = element.firstChild;
      const { x, y } = ground.pointOf(flag.place);
      const [above, middle, below] = [y - 13 - tall, y - tall / 2, y + 13];
      const [best] = [['', x - 2, above], ['below', x - 2, below], ['left', x + 2 - wide, above], ['left below', x + 2 - wide, below], ['beside', x + 13, middle], ['left beside', x - 13 - wide, middle]]
        .map(([side, left, top]) => {
          const box = [left, top, left + wide, top + tall];
          return { side, box, cost: 2 * all(box, names) + all(box, dots) + wide * tall - covered(box, view) };
        })
        .sort((a, b) => a.cost - b.cost);
      const isHidden = best.cost > (flag === school ? 40 : wide * tall / 4);
      element.classList.toggle('nameless', isHidden);
      for (const word of ['left', 'below', 'beside']) element.classList.toggle(word, best.side.includes(word));
      if (!isHidden) names.push(best.box);
    }
  }
  ground.onMove(spreadNames);

  /* Puts the students on the map, and takes away the ones who are not in the list any more. */
  function showStudents(trips) {
    const wanted = trips.filter((trip) => trip.journey?.lat);
    for (const [id, flag] of flags) {
      if (!wanted.some((trip) => trip.id === id)) {
        flag.pole.remove();
        flags.delete(id);
      }
    }
    for (const trip of wanted) {
      const place = [trip.journey.lat, trip.journey.lng];
      if (!flags.has(trip.id)) flags.set(trip.id, putFlag('', firstName(trip), place, { level: 2, title: trip.name, onChoose: choose && (() => choose(trip.id)) }));
      const flag = flags.get(trip.id);
      if (String(flag.place) !== String(place)) {
        flag.place = place;
        flag.pole.walkTo(place);
      }
      flag.element.classList.toggle('late', Boolean(trip.status === 'Overdue' || trip.journey.tooLate));
      flag.element.classList.toggle('live', Boolean(isLive(trip)));
    }
    spreadNames();
  }

  function clearRoads() {
    for (const thing of [...lines, ...stops.map(({ pole }) => pole)]) thing.remove();
    lines = [];
    stops = [];
    trail = null;
  }

  function fit(points, reason) {
    if (fitted === reason || points.length === 0) return;
    fitted = reason;
    ground.fit(points);
  }

  /* Everybody who is out, and the roads that they are on */
  async function showAll(trips) {
    if (isClosed) return;
    const towns = [...new Set(trips.filter((trip) => trip.journey).map((trip) => trip.journey.town))].sort();
    showStudents(trips);
    if (road !== towns.join()) {
      road = towns.join();
      clearRoads();
      for (const town of towns) {
        const line = await roadTo(town);
        if (isClosed || road !== towns.join()) return;          // somebody has chosen a student meanwhile
        if (line) lines.push(ground.line([line.points], { color: INK, weight: 3, opacity: .75 }));
      }
    }
    const places = trips.filter((trip) => trip.journey?.lat).map((trip) => [trip.journey.lat, trip.journey.lng]);
    if (places.length > 0) fit([SCHOOL, ...places], 'all');
  }

  /* One student, with the road and the trail */
  async function showOne(trip) {
    if (isClosed || !trip.journey) return;
    const wanted = `one ${trip.id}`;
    const isNew = road !== wanted;
    road = wanted;
    const line = await roadTo(trip.journey.town);
    if (isClosed || road !== wanted) return;
    if (isNew) clearRoads();
    if (line && isNew) {
      lines.push(ground.line([line.points], { color: INK, weight: 9 }), ground.line([line.points], { color: '#fff', weight: 5 }));
      stops = line.stops.slice(1).map((stop) => putFlag('stop', stop.name, line.points[stop.at], { level: 0 }));
    }
    const { seen, silent } = splitTrail(trip.journey.trail);
    if (trail === null) {
      trail = { seen: ground.line(seen, { color: VIOLET, weight: 4 }), silent: ground.line(silent, { color: VIOLET, weight: 2, isDashed: true }) };
      lines.push(trail.seen, trail.silent);
    } else {
      trail.seen.change(seen);
      trail.silent.change(silent);
    }
    showStudents([trip]);
    if (line) fit(line.points, wanted);
  }

  return {
    showAll,
    showOne,
    forgetView() {
      fitted = '';
    },
    close() {
      isClosed = true;
      ground.close();
    },
  };
}
