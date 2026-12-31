/*
 * ui.js
 * Small tools that every page uses: making elements, asking the server, writing
 * dates, and drawing the stamp and the QR code. No rule is decided here. The C code
 * decides, and the pages show its answer.
 */

/* ---- Making elements ---- */

/* h('p', { class: 'note' }, 'Some text', another) makes <p class="note">Some text...</p> */
export function h(tag, attributes = {}, ...children) {
  const element = document.createElement(tag);
  for (const [name, value] of Object.entries(attributes)) {
    if (name.startsWith('on')) element.addEventListener(name.slice(2), value);
    else if (value === true) element.setAttribute(name, '');
    else if (value !== false && value !== null && value !== undefined) element.setAttribute(name, value);
  }
  element.append(...children.flat(5).filter((child) => child !== null && child !== undefined && child !== false));
  return element;
}

function svg(tag, attributes = {}, ...children) {
  const element = document.createElementNS('http://www.w3.org/2000/svg', tag);
  for (const [name, value] of Object.entries(attributes)) element.setAttribute(name, value);
  element.append(...children);
  return element;
}

/*
 * Shows a list in a place on the page. Only items that changed are drawn again, so an
 * answer that somebody is typing in one item stays when another item arrives.
 */
export function keep(place, items, draw, keyOf = (item) => item.id) {
  const old = place.kept ?? new Map();
  const fresh = new Map();
  for (const item of items) {
    const key = keyOf(item);
    const text = JSON.stringify(item);
    const known = old.get(key);
    fresh.set(key, known?.text === text ? known : { text, node: draw(item) });
  }
  place.kept = fresh;
  const nodes = [...fresh.values()].map((entry) => entry.node);
  nodes.forEach((node, i) => {
    if (place.childNodes[i] !== node) place.insertBefore(node, place.childNodes[i] ?? null);
  });
  while (place.childNodes.length > nodes.length) place.lastChild.remove();
}

/* ---- Asking the server ---- */

const address = new URLSearchParams(location.search);
export const copy = address.get('copy');            // the practice copy, or null on the real website
export const as = address.get('as') ?? '';          // who is being played in a practice copy

/* Sends an action to the C code and returns its answer. */
export async function ask(action, fields = {}) {
  const form = new URLSearchParams({ action, ...fields });
  if (copy !== null) {
    form.set('copy', copy);
    form.set('as', as);
  }
  let answer;
  try {
    answer = await fetch('/api/ask', { method: 'POST', body: form });
  } catch {
    return { ok: false, offline: true, message: 'No network. Check your connection, then try again.' };
  }
  if (answer.headers.get('Content-Type')?.startsWith('text/csv')) return { ok: true, file: await answer.blob() };
  try {
    return { ...(await answer.json()), status: answer.status };
  } catch {
    return { ok: false, status: answer.status, message: 'The website is busy. Try again in a moment.' };
  }
}

/* ---- Telling the user what happened ---- */

let hiding;

/* Shows a short message at the bottom of the screen. */
export function say(message, isBad = false) {
  let bar = document.querySelector('.say');
  if (!bar) {
    bar = h('p', { class: 'say', role: 'status' });
    document.body.append(bar);
  }
  bar.textContent = message;
  bar.classList.toggle('bad', isBad);
  bar.classList.add('shown');
  clearTimeout(hiding);
  hiding = setTimeout(() => bar.classList.remove('shown'), 5000);
}

/* Asks "are you sure?" Returns true if the user agrees. */
export function sure(question, detail, yes, no = 'Go back') {
  return new Promise((resolve) => {
    const box = h('dialog', { class: 'box', 'aria-label': question },
      h('form', { method: 'dialog' },
        h('h2', {}, question),
        detail ? h('p', {}, detail) : null,
        h('div', { class: 'buttons' },
          h('button', { class: 'button red', value: 'yes' }, yes),
          h('button', { class: 'button plain', value: 'no' }, no))));
    box.addEventListener('close', () => {
      resolve(box.returnValue === 'yes');
      box.remove();
    });
    document.body.append(box);
    box.showModal();
  });
}

/* Runs some work while a button is locked, so a double tap cannot send it twice. */
export async function lock(button, work) {
  if (!button) return work();
  if (button.getAttribute('aria-disabled') === 'true') return undefined;
  button.setAttribute('aria-disabled', 'true');
  try {
    return await work();
  } finally {
    button.removeAttribute('aria-disabled');
  }
}

/* ---- Dates. Everything is shown in Nigerian time, wherever the phone is. ---- */

let ahead = 0;                                      // practice copies can move their clock

/* Remembers the time that the server gave. */
export function setNow(seconds) {
  const difference = seconds - Date.now() / 1000;
  ahead = Math.abs(difference) < 90 ? 0 : difference;
}

export const now = () => Date.now() / 1000 + ahead;

const writer = new Intl.DateTimeFormat('en-GB', {
  timeZone: 'Africa/Lagos', weekday: 'short', day: 'numeric', month: 'short', year: 'numeric',
  hour: '2-digit', minute: '2-digit', hourCycle: 'h23',
});

function partsOf(seconds) {
  return Object.fromEntries(writer.formatToParts(seconds * 1000).map(({ type, value }) => [type, value]));
}

const dayNumber = (seconds) => Math.floor((seconds + 3600) / 86400);

export function clockTime(seconds) {
  const { hour, minute } = partsOf(seconds);
  return `${hour}:${minute}`;
}

/* "Today", "Tomorrow" or "Fri 8 Jan" */
export function dayName(seconds) {
  const difference = dayNumber(seconds) - dayNumber(now());
  if (difference === 0) return 'Today';
  if (difference === 1) return 'Tomorrow';
  if (difference === -1) return 'Yesterday';
  const { weekday, day, month, year } = partsOf(seconds);
  return `${weekday} ${day} ${month}${year === partsOf(now()).year ? '' : ` ${year}`}`;
}

/* "Today, 15:00" */
export const when = (seconds) => (seconds ? `${dayName(seconds)}, ${clockTime(seconds)}` : '');

/* The same inside a sentence: "today, 15:00", but still "Fri 8 Jan, 15:00" */
export const whenIn = (seconds) => when(seconds).replace(/^(Today|Tomorrow|Yesterday)/, (word) => word.toLowerCase());

/* "Today, 10:00 to 16:00", or "Fri 8 Jan, 09:00 to Sun 10 Jan, 18:00" */
export const fromTo = (from, to) => (dayNumber(from) === dayNumber(to) ? `${when(from)} to ${clockTime(to)}` : `${when(from)} to ${whenIn(to)}`);

/* "2 h 14 min", or "2 h" when there are no minutes left */
export function lengthOf(seconds) {
  const minutes = Math.max(0, Math.round(seconds / 60));
  const hours = Math.floor(minutes / 60);
  const days = Math.floor(hours / 24);
  if (days > 0) return `${days} day${days === 1 ? '' : 's'}${hours % 24 ? ` ${hours % 24} h` : ''}`;
  if (hours > 0) return `${hours} h${minutes % 60 ? ` ${minutes % 60} min` : ''}`;
  return `${minutes} min`;
}

/* For <input type="date"> and <input type="time"> */
export function dateValue(seconds) {
  return new Date((seconds + 3600) * 1000).toISOString().slice(0, 10);
}

/* Turns 2027-01-08 and 18:00 into 08/01/2027 18:00, the way C reads it. */
export function forC(date, time) {
  if (!date || !time) return '';
  const [year, month, day] = date.split('-');
  return `${day}/${month}/${year} ${time.slice(0, 5)}`;
}

/* ---- The parts of a slip ---- */

/* The number in red, as a numbering machine prints it */
export const serial = (id) => h('span', { class: 'serial' }, `No. ${String(id).padStart(6, '0')}`);

/* Lines of a form: lines(['To', 'Ilesa'], ['For', 'Visit an aunt']) */
export function lines(...rows) {
  return h('dl', { class: 'lines' }, rows.filter(Boolean).map(([label, value, kind]) =>
    h('div', { class: kind }, h('dt', {}, label), h('dd', {}, value))));
}

/*
 * The three places that must agree, one after the other, like the boxes for signatures on
 * a paper form. waiting: what stands in the box of the one whose turn it is.
 */
export function signatures(steps, waiting = '') {
  const words = { waits: waiting, later: 'Not yet', skipped: 'Skipped' };
  return h('ol', { class: 'signatures', 'aria-label': 'Approvals' }, steps.map(({ place, state, by, when: time }) => h('li', { class: state },
    h('span', {}, place),
    state === 'done' ? h('b', {}, time ? clockTime(time) : 'Yes') : null,
    h('small', {}, state !== 'done' ? words[state] : time && dayName(time) !== 'Today' ? `${dayName(time)}, ${by}` : by))));
}

const stampWords = {
  Approved: ['Approved', 'violet'], Out: ['Out', 'violet'], Overdue: ['Overdue', 'red'], Refused: ['Refused', 'red'],
  Returned: ['Returned', 'violet'], 'Returned late': ['Late', 'red'], Cancelled: ['Cancelled', 'grey'], Expired: ['Expired', 'grey'],
};

/* A rubber stamp for a status, with a small line under the word. */
export function stamp(status, line = '', lands = false) {
  const [word, colour] = stampWords[status];
  const big = svg('text', { x: 110, y: line ? 49 : 60, class: 'word' });
  big.textContent = word.toUpperCase();
  const picture = svg('svg', { viewBox: '0 0 220 92' }, svg('g', { filter: 'url(#ink)' },
    svg('rect', { x: 4, y: 4, width: 212, height: 84, rx: 7, 'stroke-width': 5 }),
    svg('rect', { x: 11.5, y: 11.5, width: 197, height: 69, rx: 3, 'stroke-width': 1.6 }),
    big));
  if (line) {                                       // small letters stay clean, or nobody could read them
    const small = svg('text', { x: 110, y: 73, class: line.length < 7 ? 'line short' : 'line' });     // a time is short
    small.textContent = line.toUpperCase();
    picture.append(small);
  }
  return h('span', { class: `stamp ${colour}${lands ? ' lands' : ''}`, role: 'img', 'aria-label': `Stamp: ${word}` }, picture);
}

/* Draws a QR code from the row of 0 and 1 that the C code sends. */
export function qrCode(squares, label) {
  const size = Math.sqrt(squares.length);
  let path = '';
  for (let i = 0; i < squares.length; i++) {
    if (squares[i] === '1') path += `M${(i % size) + 4} ${Math.floor(i / size) + 4}h1v1h-1z`;
  }
  return svg('svg', { class: 'qr', viewBox: `0 0 ${size + 8} ${size + 8}`, role: 'img', 'aria-label': label, 'shape-rendering': 'crispEdges' },
    svg('path', { d: path }));
}

/* A field of a form, with its label on top */
export function field(label, input, hint) {
  return h('label', { class: 'field' }, h('span', {}, label), input, hint ? h('small', {}, hint) : null);
}

/* "Ilorin", or "My uncle, Ilorin" if the student did not write the town */
export function goingTo({ destination, town }) {
  const isThere = !town || destination.toLowerCase().includes(town.split(' ')[0].toLowerCase());
  return isThere ? destination : `${destination}, ${town}`;
}

/* A phone number that starts a call when it is tapped */
export const phoneLink = (number) => h('a', { href: `tel:${number}` }, number);

/* Makes a link of the address in a message */
export function withLinks(text) {
  return text.split(/(https?:\/\/\S+)/).map((part, i) => (i % 2 === 1 ? h('a', { href: part }, part) : part));
}

/* Moves the time in every element that counts down or up. */
export function tickTimes(root = document) {
  for (const element of root.querySelectorAll('[data-until]')) {
    const left = Number(element.dataset.until) - now();
    if (Math.abs(left) < 45) element.textContent = 'just now';
    else element.textContent = left >= 0 ? `in ${lengthOf(left)}` : `${lengthOf(-left)} ago`;
  }
}

export const until = (seconds) => h('span', { 'data-until': seconds });

/* The filter that makes a stamp look like real ink. Every page needs it once. */
export function addInk() {
  const holder = document.createElement('div');
  holder.className = 'ink';
  holder.append(svg('svg', { width: 0, height: 0, 'aria-hidden': 'true' },
    svg('filter', { id: 'ink', x: '-4%', y: '-8%', width: '108%', height: '116%' },
      svg('feTurbulence', { type: 'fractalNoise', baseFrequency: '.045 .07', numOctaves: 3, seed: 11, result: 'patches' }),
      svg('feColorMatrix', { in: 'patches', type: 'matrix', values: '0 0 0 0 0  0 0 0 0 0  0 0 0 0 0  0 0 0 -5 3.95', result: 'worn' }),
      svg('feComposite', { in: 'SourceGraphic', in2: 'worn', operator: 'in', result: 'print' }),
      svg('feTurbulence', { type: 'turbulence', baseFrequency: '.75', numOctaves: 1, seed: 3, result: 'fibres' }),
      svg('feDisplacementMap', { in: 'print', in2: 'fibres', scale: 1.7 }))));
  document.body.append(holder);
}
