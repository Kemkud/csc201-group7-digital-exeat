/*
 * practice.js
 * The practice stage: the student, the hostel, Student Affairs, the main gate and the
 * guardian next to each other, in the order of the approvals. All of them work on the
 * same private set of made-up people.
 */
import { clockTime, h, lock, qrCode, say, sure } from './ui.js';

const PLAYERS = [['Student', 'CSC/24/0101'], ['Hostel', 'W02'], ['Student Affairs', 'SA01'], ['Main gate', 'SEC01'], ['Guardian', '']];
const TRAVELLER = PLAYERS[0][1];
const AFFAIRS = 2;                                  // the place of the page with the map
const KEY = 'exeat-practice';

const stage = document.querySelector('.stage');
const tabs = document.querySelector('.stagetabs');
const clock = document.querySelector('.clock');
let copy = new URLSearchParams(location.search).get('copy');

/* Sends an action for the whole practice copy, not for one person. */
async function ask(action, fields = {}) {
  try {
    const answer = await fetch('/api/ask', { method: 'POST', body: new URLSearchParams({ action, copy, ...fields }) });
    return await answer.json();
  } catch {
    return { ok: false, message: 'No network. Check your connection, then try again.' };
  }
}

/* Makes a new practice copy and remembers it, so a reload does not lose it. */
async function begin() {
  const answer = await fetch('/api/practice', { method: 'POST' }).then((reply) => reply.json()).catch(() => ({ ok: false, message: 'No network. Check your connection, then try again.' }));
  if (!answer.ok) {
    stage.replaceChildren(h('div', { class: 'slip narrow' }, h('h1', {}, 'The practice copy did not open'), h('p', {}, answer.message),
      h('div', { class: 'buttons' }, h('button', { class: 'button', onclick: () => location.reload() }, 'Try again'))));
    return false;
  }
  copy = answer.copy;
  return true;
}

let ahead = 0;                                      // seconds between the practice clock and the real one

function showClock(seconds) {
  if (seconds) ahead = seconds - Date.now() / 1000;
  const time = Date.now() / 1000 + ahead;
  const day = new Intl.DateTimeFormat('en-GB', { timeZone: 'Africa/Lagos', weekday: 'short', day: 'numeric', month: 'short' }).format(time * 1000);
  clock.textContent = `${day}, ${clockTime(time)}`;
}

/* ---- The five pages ---- */

const frames = PLAYERS.map(([title]) => h('iframe', { title }));

function openFrame(i) {
  const isGuardian = PLAYERS[i][1] === '';
  const address = isGuardian ? `/track?${new URLSearchParams({ copy, of: TRAVELLER })}` : `/app?${new URLSearchParams({ copy, as: PLAYERS[i][1] })}`;
  if (!frames[i].getAttribute('src')) frames[i].src = address;
}

/* On a small screen only one page fits, so the tabs choose it. */
const isWide = matchMedia('(min-width: 74rem)');
let chosen = 0;

function arrange() {
  frames.forEach((frame, i) => {
    if (isWide.matches || i === chosen) openFrame(i);
    frame.classList.toggle('chosen', i === chosen);
  });
  [...tabs.children].forEach((tab, i) => tab.setAttribute('aria-pressed', i === chosen));
}

/* ---- The buttons on top ---- */

async function moveClock(event) {
  const hours = event.currentTarget.dataset.hours;
  await lock(event.currentTarget, async () => {
    const answer = await ask('clock', { hours });
    if (answer.ok) showClock(answer.now);
    say(answer.ok ? `The clock moved ${hours === '1' ? 'one hour' : 'one day'} forward.` : answer.message, !answer.ok);
  });
}

/* ---- Playing the trip ---- */

let isPlaying = false;

/* Moves the clock five minutes at a time, so everybody can watch Aisha travel. */
async function play() {
  const button = document.querySelector('#play');
  if (isPlaying) {
    isPlaying = false;
    return;
  }
  isPlaying = true;
  button.textContent = 'Pause';
  openFrame(AFFAIRS);
  if (frames[AFFAIRS].contentWindow.location.pathname === '/app') frames[AFFAIRS].contentWindow.location.hash = 'map';
  if (isWide.matches) stage.scrollTo({ left: stage.scrollWidth, behavior: 'smooth' });
  let first = null;                                 // where the trip was when we began
  while (isPlaying) {
    const answer = await ask('travel', { matric: TRAVELLER });
    if (!answer.ok) {
      say(answer.message, true);
      break;
    }
    showClock(answer.now);
    first ??= answer.stage;
    if (answer.stage === 'There' && first !== 'There') {
      say('Aisha has arrived. Play the trip again to see the way back.');
      break;
    }
    if (answer.atGate) {
      say('Aisha is at the gate. Type her PIN there to let her in.');
      break;
    }
    await new Promise((resolve) => setTimeout(resolve, 900));
  }
  isPlaying = false;
  button.textContent = 'Play the trip';
}

async function startAgain() {
  if (!(await sure('Start again?', 'Everything in this practice copy goes back to how it was at first.', 'Start again', 'Keep it'))) return;
  const answer = await ask('again');
  if (!answer.ok) {
    say(answer.message, true);
    return;
  }
  location.reload();
}

/* Shows a QR code, so other phones can join this practice copy. */
async function addPhone() {
  const link = `${location.origin}/practice?copy=${copy}`;
  const answer = await ask('qr', { link });
  const box = h('dialog', { class: 'box join', 'aria-label': 'Add a phone' },
    h('form', { method: 'dialog' },
      h('h2', {}, 'Add a phone'),
      h('p', {}, 'Scan this with another phone. It opens this same practice copy, so one phone can be the student and another the gate.'),
      answer.qr ? qrCode(answer.qr, 'QR code of the link to this practice copy') : null,
      h('p', { class: 'address' }, link),
      h('div', { class: 'buttons' },
        h('button', { type: 'button', class: 'button', onclick: () => navigator.clipboard.writeText(link).then(() => say('Link copied.'), () => say('Copy the link by hand.', true)) }, 'Copy link'),
        h('button', { class: 'button plain' }, 'Close'))));
  box.addEventListener('close', () => box.remove());
  document.body.append(box);
  box.showModal();
}

/* ---- Start ---- */

async function start() {
  let known = null;
  if (copy === null) copy = localStorage.getItem(KEY);
  if (copy !== null) {
    const answer = await ask('people');
    if (answer.ok) known = answer;
    else if (!answer.gone && answer.message) say(answer.message, true);
  }
  if (known === null) {
    if (!(await begin())) return;
    known = await ask('people');
  }
  localStorage.setItem(KEY, copy);
  history.replaceState(null, '', `/practice?copy=${copy}`);

  showClock(known.now);
  setInterval(showClock, 5000);
  tabs.append(...PLAYERS.map(([title], i) => h('button', { onclick: () => { chosen = i; arrange(); document.querySelector('.stagehead').classList.remove('new'); } }, title)));
  stage.replaceChildren(...frames);
  isWide.addEventListener('change', arrange);
  arrange();
  document.querySelector('#tools').addEventListener('click', (event) => {
    const isOpen = document.querySelector('.stagehead').classList.toggle('open');
    event.currentTarget.setAttribute('aria-expanded', isOpen);
  });
  addEventListener('message', ({ origin, data }) => { if (origin === location.origin && data?.now) showClock(data.now); });
  for (const button of document.querySelectorAll('[data-hours]')) button.addEventListener('click', moveClock);
  document.querySelector('#play').addEventListener('click', play);
  document.querySelector('#again').addEventListener('click', startAgain);
  document.querySelector('#phone').addEventListener('click', addPhone);
}

start();
