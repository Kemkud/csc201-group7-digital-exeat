/*
 * app.js
 * Opens the right page for the person who is logged in, and keeps it up to date.
 */
import { addInk, as, ask, copy, field, h, lock, say, setNow, tickTimes, whenIn } from './ui.js';
import { studentPage } from './student.js';
import { wardenPage } from './staff.js';
import { gatePage } from './gate.js';
import { affairsPage } from './affairs.js';

const VIEWS = {
  Student: { paper: 'white', title: 'Student', open: studentPage },
  Warden: { paper: 'pink', title: 'Hall warden', open: wardenPage },
  'Student Affairs': { paper: 'green', title: 'Student Affairs', open: affairsPage },
  Security: { paper: 'yellow', title: 'Main gate', open: gatePage },
};

const SAVED = 'exeat-pass';                         // the student's last page, for when there is no network
const isPractice = copy !== null;
const body = document.body;
const page = document.querySelector('main');
const header = document.querySelector('.head');
const footer = document.querySelector('.foot');

let view = null;                                    // the open page
let stillUntil = 0;                                 // no redrawing before this time, so a stamp can be seen
let waiting = null;
let newest = 0;                                     // answers can arrive in the wrong order

addInk();
if (isPractice) footer.remove();

/* ---- Keeping the page up to date ---- */

const hold = (milliseconds) => { stillUntil = Date.now() + milliseconds; };

/* Asks for the newest state and shows it. */
async function refresh() {
  const turn = ++newest;
  const answer = await ask('home');
  if (turn !== newest) return;
  const wait = stillUntil - Date.now();
  if (wait > 0) await new Promise((resolve) => setTimeout(resolve, wait));
  if (turn !== newest) return;

  document.querySelector('.offline')?.remove();
  if (answer.status === 401) {
    localStorage.removeItem(SAVED);
    if (isPractice) location.replace('/practice');
    else answer.empty ? showEmpty() : showLogin();
    return;
  }
  if (answer.gone) {
    showEnded();
    return;
  }
  if (!answer.ok) {
    showWithoutNetwork(answer.message);
    return;
  }
  if (!isPractice && answer.me.role === 'Student') localStorage.setItem(SAVED, JSON.stringify(answer));
  show(answer);
}

function show({ people, ...answer }) {
  setNow(answer.now);
  const kind = VIEWS[answer.me.role];
  if (view?.id !== answer.me.id) {
    body.dataset.paper = kind.paper;
    document.title = `${kind.title}, Digital Exeat`;
    page.replaceChildren();
    view = { id: answer.me.id, ...kind.open(page, refresh, hold) };
    drawHeader(answer.me, kind);
  }
  if (isPractice) {
    showPeople(people, answer.me.id);
    parent.postMessage({ now: answer.now }, location.origin);       // the stage shows the practice clock
  }
  view.update(answer);
  tickTimes();
}

/* The pass still opens without a network, because the gate may be far from the Wi-Fi. */
function showWithoutNetwork(message) {
  const saved = JSON.parse(localStorage.getItem(SAVED) ?? 'null');
  if (view === null && saved && !isPractice) {
    show(saved);
    page.prepend(h('div', { class: 'notice offline' }, h('b', {}, 'No network'), h('p', {}, `This is your page from ${whenIn(saved.now)}. The gate can still scan your code.`)));
  } else if (view === null) {
    page.replaceChildren(h('div', { class: 'slip narrow' }, h('h1', {}, 'The page did not open'), h('p', {}, message),
      h('div', { class: 'buttons' }, h('button', { class: 'button', onclick: () => location.reload() }, 'Try again'))));
  } else {
    say(message, true);
  }
}

/* The server says "changed" the moment somebody approves, scans or cancels something. */
function listen() {
  const line = new WebSocket(`${location.origin.replace('http', 'ws')}/api/live${isPractice ? `?copy=${copy}` : ''}`);
  let heard = Date.now();                           // when the server last said something
  let isOver = false;

  /* A phone can lose its network without being told, so silence counts as a lost line too. */
  const beat = setInterval(() => {
    if (Date.now() - heard > 50000) again();
    else if (line.readyState === WebSocket.OPEN) line.send('ping');
  }, 20000);

  function again() {
    if (isOver) return;
    isOver = true;
    clearInterval(beat);
    line.close();
    if (view !== null) setTimeout(listen, 3000 + Math.random() * 4000);
  }

  line.onopen = refresh;                            // something may have changed before the line was open
  line.onmessage = ({ data }) => {
    heard = Date.now();
    if (data !== 'changed') return;
    clearTimeout(waiting);
    waiting = setTimeout(refresh, 60);
  };
  line.onclose = again;
}

document.addEventListener('visibilitychange', () => { if (!document.hidden && view !== null) refresh(); });
setInterval(tickTimes, 20000);

/* ---- The top of the page ---- */

function drawHeader(me, kind) {
  const right = isPractice ? h('label', { class: 'who-am-i' }, h('span', {}, 'Playing'), h('select', { onchange: (event) => play(event.target.value) }, h('option', { value: me.id }, me.name)))
    : h('details', { class: 'menu' }, h('summary', {}, me.name),
      h('div', {},
        h('button', { class: 'link', onclick: passwordBox }, 'Change password'),
        h('button', { class: 'link', onclick: logOut }, 'Log out')));
  header.replaceChildren(h('h1', {}, isPractice ? kind.title : 'Digital Exeat'), right);
}

/* In a practice copy you can play anybody. */
function showPeople(people, chosen) {
  const select = header.querySelector('select');
  const text = JSON.stringify(people);
  if (select.people === text || select === document.activeElement) return;
  select.people = text;
  select.replaceChildren(...Object.entries(VIEWS).map(([role, kind]) => h('optgroup', { label: kind.title },
    people.filter((person) => person.role === role).map((person) =>
      h('option', { value: person.id, selected: person.id === chosen }, person.name + (person.note ? ` (${person.note.toLowerCase()})` : ''))))));
}

function play(id) {
  location.replace(`/app?${new URLSearchParams({ copy, as: id })}`);
}

async function logOut() {
  const answer = await ask('logout');
  if (!answer.ok) {
    say(answer.message, true);
    return;
  }
  localStorage.removeItem(SAVED);
  location.replace('/app');
}

function passwordBox() {
  const old = h('input', { type: 'password', required: true, autocomplete: 'current-password' });
  const fresh = h('input', { type: 'password', required: true, minlength: 8, maxlength: 64, autocomplete: 'new-password' });
  const box = h('dialog', { class: 'box', 'aria-label': 'Change password' },
    h('form', {
      onsubmit: (event) => {
        event.preventDefault();
        lock(event.submitter, async () => {
          const answer = await ask('password', { old: old.value, new: fresh.value });
          say(answer.message, !answer.ok);
          if (answer.ok) box.close();
        });
      },
    },
      h('h2', {}, 'Change password'),
      field('Old password', old),
      field('New password', fresh, 'At least 8 characters'),
      h('div', { class: 'buttons' }, h('button', { class: 'button' }, 'Change password'), h('button', { type: 'button', class: 'button plain', onclick: () => box.close() }, 'Close'))));
  box.addEventListener('close', () => box.remove());
  body.append(box);
  box.showModal();
  header.querySelector('.menu').open = false;
}

/* ---- Before anybody is logged in ---- */

/* Shows a form that opens the website when the server accepts it. */
function showDoor(title, text, action, buttonText, ...fields) {
  view = null;
  body.dataset.paper = 'white';
  header.replaceChildren(h('b', {}, 'Digital Exeat'), h('a', { href: '/' }, 'About'));
  const problem = h('p', { class: 'answer bad', role: 'alert' });
  page.replaceChildren(h('form', {
    class: 'slip original narrow',
    onsubmit: (event) => {
      event.preventDefault();
      const values = Object.fromEntries(new FormData(event.target));
      lock(event.submitter, async () => {
        problem.textContent = '';
        const answer = await ask(action, values);
        if (answer.ok) {
          await refresh();
          listen();
        } else {
          problem.textContent = answer.message;
        }
      });
    },
  },
    h('h1', {}, title),
    fields,
    problem,
    h('div', { class: 'buttons' }, h('button', { class: 'button' }, buttonText)),
    text));
}

function showLogin() {
  showDoor('Log in',
    h('p', { class: 'note' }, 'Use the account that Student Affairs made for this website. Never type your school portal password here. ',
      h('a', { href: '/practice' }, 'No account? Try the practice copy.')),
    'login', 'Log in',
    field('Matric number or staff ID', h('input', { name: 'id', type: 'text', required: true, maxlength: 15, autocapitalize: 'characters', autocomplete: 'username' })),
    field('Password', h('input', { name: 'password', type: 'password', required: true, maxlength: 64, autocomplete: 'current-password' })));
}

/* A new website has no accounts. A visitor should not see a set-up form first. */
function showEmpty() {
  view = null;
  body.dataset.paper = 'white';
  header.replaceChildren(h('b', {}, 'Digital Exeat'), h('a', { href: '/' }, 'About'));
  page.replaceChildren(h('div', { class: 'slip original narrow' },
    h('h1', {}, 'No accounts yet'),
    h('p', {}, 'Nobody can log in until Student Affairs has set up this website. The practice copy shows everything with made-up students.'),
    h('div', { class: 'buttons' },
      h('a', { class: 'button', href: '/practice' }, 'Try the practice copy'),
      h('button', { class: 'link', onclick: showSetup }, 'I host this website'))));
}

function showSetup() {
  showDoor('Set up this website',
    h('p', { class: 'note' }, 'This makes the first Student Affairs account. That account adds the staff and the students. ',
      h('a', { href: '/practice' }, 'Only looking? Try the practice copy.')),
    'setup', 'Set up website',
    field('Set-up key', h('input', { name: 'key', type: 'password', required: true, autocomplete: 'off' }), 'The person who hosts this website has it.'),
    field('Your staff ID', h('input', { name: 'id', type: 'text', required: true, maxlength: 15, autocomplete: 'username' })),
    field('Your full name', h('input', { name: 'name', type: 'text', required: true, maxlength: 45, autocomplete: 'name' })),
    field('Choose a password', h('input', { name: 'password', type: 'password', required: true, minlength: 8, maxlength: 64, autocomplete: 'new-password' }), 'At least 8 characters'));
}

function showEnded() {
  view = null;
  page.replaceChildren(h('div', { class: 'slip narrow' }, h('h1', {}, 'This practice copy has ended'), h('p', {}, 'A practice copy is deleted after a week without use.'),
    h('div', { class: 'buttons' }, h('a', { class: 'button', href: '/practice', target: '_top' }, 'Start a new one'))));
}

/* ---- Start ---- */

if (isPractice && as === '') location.replace(`/practice?copy=${copy}`);
await refresh();
if (view !== null) listen();
if (!isPractice && 'serviceWorker' in navigator) navigator.serviceWorker.register('/sw.js');
