/*
 * track.js
 * The guardian's page: where the student is, on a map and on the road map. This is the
 * blue copy. There is no login. The message to the guardian has a link with a secret key.
 */
import { ask, clockTime, copy, dayName, h, keep, setNow, tickTimes, withLinks } from './ui.js';
import { calmly, listen } from './live.js';
import { makeMap } from './map.js';
import { facts, firstName, googleLink, isLive, isQuiet, roadMap, warningNotes, whereabouts } from './roadmap.js';

const page = document.querySelector('main');
const header = document.querySelector('.head');
const key = location.hash.slice(1);                 // what stands after # is never sent along with the page
let exeat = 0;
let isWatching = false;
let map = null;

/* ---- The trip ---- */

const box = h('div', { class: 'map', role: 'region', 'aria-label': 'Map of the trip' });
const first = h('div');
const second = h('div');

async function refresh() {
  const answer = await ask('track', { key });
  if (answer.status === 404) {
    isWatching = false;
    showClosed(answer.gone ? 'This practice copy has ended.' : answer.message);
    return;
  }
  if (!answer.ok) {
    if (!first.isConnected) page.replaceChildren(h('div', { class: 'slip narrow' }, h('h1', {}, 'The page did not open'), h('p', {}, answer.message), h('div', { class: 'buttons' }, h('button', { class: 'button', onclick: () => location.reload() }, 'Try again'))));
    return;
  }
  setNow(answer.now);
  show(answer.trip);
}

function show(trip) {
  exeat = trip.id;
  document.title = `${firstName(trip)}: ${trip.journey?.title ?? 'on a trip'}`;
  if (!first.isConnected) {
    page.replaceChildren(h('div', { class: 'follow' }, first, box, second));
    makeMap(box).then((made) => {
      map = made;
      refresh();
    }, () => box.replaceChildren(h('p', { class: 'none' }, 'The map did not load. The road map below still works.')));
  }
  const looks = { live: isLive(trip), quiet: isQuiet(trip) && !trip.returnTime };
  keep(first, [{ ...trip, ...looks }], (t) => h('article', { class: 'slip' },
    h('p', { class: 'who' }, t.name),
    t.journey ? whereabouts(t) : h('p', {}, `Out in ${t.destination}.`),
    t.journey && !t.returnTime ? warningNotes(t) : null,
    t.journey ? facts(t) : null,
    t.journey?.lat && !t.returnTime ? h('div', { class: 'buttons' }, googleLink(t)) : null));
  keep(second, trip.journey ? [{ ...trip, ...looks }] : [], (t) => h('article', { class: 'slip' },
    h('header', {}, h('h2', {}, `The road to ${t.journey.town}`)),
    roadMap(t)));
  map?.showOne(trip);
  tickTimes();
}

function showClosed(message) {
  page.replaceChildren(h('div', { class: 'slip narrow' }, h('h1', {}, 'Nothing to follow'), h('p', {}, message),
    h('p', {}, 'If a student is out now, open the link in the newest message.')));
}

/* ---- Practice copies: the guardian's phone, with the messages on it ---- */

const played = new URLSearchParams(location.search).get('of');      // the student whose guardian is played
const isInbox = played !== null && key === '';
const phoneAddress = `/track?${new URLSearchParams({ copy: copy ?? '', of: played ?? '' })}`;

async function showPhone() {
  const answer = await ask('inbox', { matric: played });
  if (!answer.ok) {
    showClosed(answer.message);
    return;
  }
  setNow(answer.now);
  header.replaceChildren(h('h1', {}, 'Guardian'), h('span', {}, `${answer.guardian}’s phone`));
  page.replaceChildren(h('section', { class: 'inbox' },
    h('h2', {}, 'Messages from the school'),
    answer.messages.length === 0 ? h('p', { class: 'none' }, 'No messages yet. The first one comes when the exeat is approved.') : null,
    answer.messages.map((message) => h('article', {}, h('p', {}, withLinks(message.text)), h('small', {}, `${dayName(message.when)}, ${clockTime(message.when)}`)))));
  for (const link of page.querySelectorAll('a')) link.href = link.href.replace(/^.*#/, `${phoneAddress}#`);
  scrollTo({ top: document.body.scrollHeight });
}

/* ---- Start ---- */

const refreshNow = calmly(refresh, 300);
const refreshSoon = calmly(refresh, copy === null ? 5000 : 250);

function hear(news) {
  if (isInbox) showPhone();
  else if (!isWatching) return;                     // the link has closed, and the page keeps saying so
  else if (news === 'open' || news === 'changed') refreshNow();
  else if (news.split(' ').includes(String(exeat))) refreshSoon();
}

async function start() {
  isWatching = key !== '';
  if (isWatching && played !== null) header.replaceChildren(h('h1', {}, 'Guardian'), h('a', { href: phoneAddress }, 'Back to the messages'));
  if (isWatching) await refresh();
  else if (isInbox) await showPhone();
  else showClosed('This page needs the whole link from the message.');
  if (isWatching || isInbox) listen(hear, () => isWatching || isInbox, copy === null ? key : null);
}

/* On the practice stage, a tap on the link in a message opens the trip in the same place. */
addEventListener('hashchange', () => location.reload());
document.addEventListener('visibilitychange', () => { if (!document.hidden && isWatching) refresh(); });
setInterval(() => { if (isWatching && !document.hidden) refreshSoon(); }, 60000);
setInterval(tickTimes, 20000);
start();
