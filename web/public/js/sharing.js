/*
 * sharing.js
 * Sends where this phone is, while the student shares it on a trip. A web page can do that
 * only while it is open and the screen is on, so it keeps the screen on. Without a network
 * the places are kept on the phone and sent later.
 */
import { ask } from './ui.js';

const KEPT = 'exeat-places';                        // places that have not been sent yet
const EVERY = 20;                                   // seconds between two sendings
const MOST = 40;                                    // places in one sending, the same as in map.c

let watch = null;                                   // the browser's number for "tell me when the phone moves"
let exeat = 0;                                      // the trip that is being shared
let places = [];
let lastSent = 0;
let isSending = false;
let planned = 0;                                    // the timer of the next sending
let screen = null;                                  // keeps the screen on
let tell = () => {};                                // tells the page that something has changed

export const state = { problem: '', waiting: 0 };

function change(problem) {
  const waiting = places.length;
  if (state.problem === problem && state.waiting === waiting) return;
  Object.assign(state, { problem, waiting });
  tell();
}

/* Asks the browser for the place once. The browser asks the student if that is allowed. */
export function askPermission() {
  return new Promise((resolve) => {
    if (!navigator.geolocation) resolve('This browser cannot tell where the phone is.');
    else navigator.geolocation.getCurrentPosition(() => resolve(''), (error) => resolve(explain(error)), { enableHighAccuracy: true, timeout: 30000, maximumAge: 60000 });
  });
}

function explain(error) {
  if (error.code === error.PERMISSION_DENIED) return 'The location is blocked. Allow it for this website in the settings of your browser, then try again.';
  return 'The phone cannot find its place. Switch on its location, or go outside.';
}

/* ---- Keeping and sending ---- */

function add({ coords }) {
  const at = Date.now();
  const place = { lat: coords.latitude, lng: coords.longitude, metres: Math.round(coords.accuracy), at };
  if (places.length > 0 && Math.floor(places.at(-1).at / 60000) === Math.floor(at / 60000)) places.pop();       // one place a minute is enough
  places.push(place);
  if (places.length > 600) places = places.filter((_, i) => i % 2 === 1);        // hours without a network
  save();
  sendSoon();
}

/* Sends at once, or as soon as the last sending is long enough ago. */
function sendSoon() {
  clearTimeout(planned);
  planned = setTimeout(send, Math.max(0, lastSent + EVERY * 1000 - Date.now()));
}

function save() {
  try {
    localStorage.setItem(KEPT, JSON.stringify({ exeat, places }));
  } catch {
    // The phone is full. The places are still in memory.
  }
}

async function send() {
  if (isSending || places.length === 0) return;
  isSending = true;
  lastSent = Date.now();
  const some = places.slice(0, MOST);
  const text = some.map(({ lat, lng, metres, at }) => [lat.toFixed(5), lng.toFixed(5), metres, Math.round((Date.now() - at) / 1000)].join()).join(';');
  const answer = await ask('where', { id: exeat, places: text });
  isSending = false;
  if (watch === null) return;
  if (answer.offline || answer.status >= 500) {
    change('There is no network. Your places are kept on this phone and sent later.');
    return;
  }
  places = places.slice(some.length);
  save();
  change(answer.ok ? '' : answer.message);
  if (places.length > 0) send();                    // the rest of a long time without a network
}

/* ---- Starting and stopping ---- */

async function keepScreenOn() {
  if (watch === null || document.hidden || !navigator.wakeLock) return;
  try {
    screen = await navigator.wakeLock.request('screen');
  } catch {
    screen = null;                                  // the battery is low, and the browser says no
  }
}

let heartbeat = null;

function start(id) {
  exeat = id;
  let kept = null;
  try {
    kept = JSON.parse(localStorage.getItem(KEPT) ?? 'null');
  } catch {
    // Nothing useful was kept.
  }
  places = kept?.exeat === id ? kept.places : [];
  watch = navigator.geolocation.watchPosition(add, (error) => change(explain(error)), { enableHighAccuracy: true, maximumAge: 10000, timeout: 60000 });

  /* A phone that lies still says nothing, so ask it once a minute. */
  heartbeat = setInterval(() => {
    navigator.geolocation.getCurrentPosition(add, () => {}, { enableHighAccuracy: true, maximumAge: 30000, timeout: 30000 });
  }, 60000);
  keepScreenOn();
}

function stop() {
  navigator.geolocation.clearWatch(watch);
  clearInterval(heartbeat);
  clearTimeout(planned);
  watch = null;
  exeat = 0;
  places = [];
  localStorage.removeItem(KEPT);
  screen?.release().catch(() => {});
  screen = null;
  Object.assign(state, { problem: '', waiting: 0 });
}

document.addEventListener('visibilitychange', () => { if (!document.hidden) keepScreenOn(); });
addEventListener('online', () => { if (watch !== null) send(); });

/*
 * Starts or stops the sending, to match what the server says about the trip.
 * e: the student's open exeat, or undefined. onChange: called when there is news to show.
 */
export function follow(e, onChange) {
  tell = onChange;
  const isWanted = Boolean(e) && e.sharing === 1 && ['Out', 'Overdue'].includes(e.status) && 'geolocation' in navigator;
  if (watch !== null && (!isWanted || e.id !== exeat)) stop();
  if (watch === null && isWanted) start(e.id);
}

export const isSharing = () => watch !== null;
