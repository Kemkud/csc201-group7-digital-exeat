/*
 * affairs.js
 * The pages for Student Affairs: what needs an answer now, the map, who is out, students,
 * staff, closed dates, messages and records. This is the green copy.
 */
import { ask, clockTime, copy, field, forC, fromTo, goingTo, h, keep, lock, phoneLink, say, serial, sure, tickTimes, when, whenIn, withLinks } from './ui.js';
import { calmly } from './live.js';
import { makeMap } from './map.js';
import { facts, googleLink, isLive, isQuiet, roadMap, warningNotes, whereabouts } from './roadmap.js';
import { byLeaving, byReturn, group, moreTimeSlip, outRow, progress, requestSlip } from './staff.js';

const TABS = [['now', 'Now'], ['map', 'Map'], ['out', 'Out'], ['students', 'Students'], ['staff', 'Staff'], ['dates', 'Closed dates'], ['messages', 'Messages'], ['records', 'Records']];

export function affairsPage(place, refresh, hold) {
  const nav = h('nav', { class: 'tabs', 'aria-label': 'Pages' });
  const body = h('div', { class: 'tabbody' });
  place.append(h('div', { class: 'office' }, nav, body));

  let home = null;                                  // the last answer from the server
  let current = null;                               // the open tab and its update function
  let recordsOf = '';                               // the student that Records shows, or everybody

  const pages = { now: nowTab, map: mapTab, out: outTab, students: studentsTab, staff: staffTab, dates: datesTab, messages: messagesTab, records: recordsTab };
  const buttons = Object.fromEntries(TABS.map(([name, title]) => [name, h('a', { href: `#${name}` }, title)]));
  nav.append(...Object.values(buttons));

  /* The address says which tab is open, such as #students, or #map/12 for one trip. */
  function openTab() {
    const [asked, part = ''] = location.hash.slice(1).split('/');
    const name = pages[asked] ? asked : 'now';
    if (current?.name !== name) {
      current?.close?.();
      for (const [key, button] of Object.entries(buttons)) button.toggleAttribute('aria-current', key === name);
      body.replaceChildren();
      const made = pages[name]();
      current = { name, ...(typeof made === 'function' ? { update: made } : made) };
      if (home) current.update(home);
    }
    current.open?.(part);
  }
  addEventListener('hashchange', openTab);

  /* Runs one action, says what happened, and shows the new state. */
  async function send(action, fields) {
    const answer = await ask(action, fields);
    say(answer.message, !answer.ok);
    if (answer.ok) await refresh();
    return answer.ok;
  }

  /* ---- Now ---- */

  function nowTab() {
    const summary = h('p', { class: 'count' });
    const overdue = group('Overdue', '', 'slips');
    const risk = group('Will be late', '', 'slips');
    const waiting = group('Requests', 'No requests are waiting for you.');
    const more = group('More time', '');
    const tools = { refresh, hold };
    overdue.element.classList.add('overduepart');
    risk.element.classList.add('riskpart');
    waiting.element.classList.add('waitingpart');
    more.element.classList.add('morepart');
    body.append(h('div', { class: 'now' }, summary, waiting.element, h('div', { class: 'worries' }, overdue.element, risk.element), more.element));
    return (data) => {
      const late = data.out.filter((e) => e.status === 'Overdue').sort(byReturn);
      summary.replaceChildren(...(data.out.length === 0 ? ['Every student is on campus.']
        : [`${data.out.length} ${data.out.length === 1 ? 'student is' : 'students are'} out`, late.length ? ', ' : '', late.length ? h('b', { class: 'badline' }, `${late.length} overdue`) : '', '.']));
      overdue.show(late, (e) => h('article', { class: 'notice bad' },
        h('b', {}, `${e.name} is ${e.late} late`),
        h('p', {}, `${e.matric}, ${e.hall}. Went to ${goingTo(e)}, was due back ${whenIn(e.returnBy)}.`),
        lastPlace(e),
        h('p', {}, 'Call the guardian: ', `${e.guardian}, `, phoneLink(e.phone))));
      overdue.element.hidden = late.length === 0;
      const risky = data.out.filter((e) => e.status === 'Out' && e.journey?.tooLate).sort(byReturn);
      risk.show(risky, (e) => h('article', { class: 'notice bad' },
        h('b', {}, `${e.name} cannot be back in time`),
        h('p', {}, `${e.matric}, ${e.hall}. Due back ${whenIn(e.returnBy)}, but the road back takes until about ${clockTime(e.journey.arrives || Math.max(e.journey.seen, data.now) + e.journey.wayBack)}.`),
        lastPlace(e),
        h('p', {}, 'Call the guardian: ', `${e.guardian}, `, phoneLink(e.phone))));
      risk.element.hidden = risky.length === 0;
      waiting.show([...data.waiting].sort(byLeaving), (e) => requestSlip(e, tools));
      more.show(data.more, (e) => moreTimeSlip(e, tools));
      more.element.hidden = data.more.length === 0;
    };
  }

  /* One line about where a student was seen last */
  function lastPlace(e) {
    if (!e.journey) return null;
    const { title, place, stage, seen } = e.journey;
    return h('p', {}, `${title}${stage === 'There' ? '' : `, ${place}`}, seen at ${clockTime(seen)}. `, h('a', { href: `#map/${e.id}` }, 'Show on the map'));
  }

  /* ---- Map ---- */

  function mapTab() {
    const box = h('div', { class: 'map', role: 'region', 'aria-label': 'Map of the students who are out' });
    const search = h('input', { type: 'search', placeholder: 'Name, matric number or town', oninput: draw });
    const bar = h('div', { class: 'bar', hidden: true }, field('Search', search));
    const list = group('On a trip', 'Every student is on campus.', 'rows trips');
    const everybody = h('div', {}, bar, list.element);
    const one = h('div', { class: 'onetrip' });
    const desk = h('div', { class: 'mapdesk' }, box, h('div', { class: 'mapside' }, everybody, one));
    let map = null;
    let trips = null;                               // everybody who is out, once the server has said it
    let trip = null;                                // the chosen one, with its road map
    let chosen = 0;                                 // the number of its exeat, or 0 for everybody
    let isOpen = true;
    body.append(desk);
    makeMap(box, (id) => { location.hash = `map/${id}`; }).then((made) => {
      if (!isOpen) made.close();
      else map = made;
      draw();
    }, () => box.replaceChildren(h('p', { class: 'none' }, 'The map did not load. The list and the road maps still work.')));

    /* The ones that need attention come first. */
    const worry = (t) => (t.status === 'Overdue' ? 3 : t.journey?.tooLate ? 2 : isQuiet(t) || !t.sharing ? 1 : 0);

    async function load() {
      const asked = chosen;
      const [all, single] = await Promise.all([ask('journeys'), asked ? ask('journey', { id: asked }) : null]);
      if (!isOpen || !all.ok) return;
      trips = all.trips.sort((a, b) => worry(b) - worry(a) || a.returnBy - b.returnBy);
      if (asked === chosen) trip = single?.trip ?? null;
      draw();
    }
    const loadSoon = calmly(load, copy === null ? 3000 : 250);

    function row(t) {
      const { journey } = t;
      const news = t.status === 'Overdue' ? [`${t.late} late`, 'badline'] : journey?.tooLate ? ['Will be late', 'badline']
        : !t.sharing ? ['Location off', ''] : isLive(t) ? ['Live', 'livenow'] : [h('span', { 'data-until': journey?.seen ?? t.exitTime }), ''];
      return h('a', { class: 'row trip', href: `#map/${t.id}` },
        h('b', {}, t.name), h('span', { class: news[1] }, news[0]),
        h('p', {}, journey ? `${journey.title}${journey.stage === 'There' ? '' : `, ${journey.place}`}` : goingTo(t)));
    }

    function draw() {
      if (trips === null) return;
      const words = search.value.toLowerCase().split(/\s+/).filter(Boolean);
      const found = trips.filter((t) => words.every((word) => `${t.name} ${t.matric} ${t.hall} ${t.destination} ${t.journey?.town}`.toLowerCase().includes(word)));
      everybody.hidden = chosen !== 0;
      one.hidden = chosen === 0;
      bar.hidden = trips.length < 6;
      desk.classList.toggle('chosen', chosen !== 0);
      list.show(found.map((t) => ({ ...t, live: isLive(t) })), row);
      if (chosen !== 0) keep(one, trip ? [{ ...trip, live: isLive(trip), quiet: isQuiet(trip) }] : [], slip, () => 'trip');
      tickTimes(desk);
      if (chosen === 0) map?.showAll(found);
      else if (trip) map?.showOne(trip);
    }

    function slip(t) {
      const link = `${location.origin}/track${copy === null ? '' : `?copy=${copy}`}#${t.key}`;
      return h('article', { class: 'slip' },
        h('p', {}, h('a', { href: '#map' }, 'All students')),
        h('header', {}, h('h2', {}, t.name), serial(t.id)),
        h('p', { class: 'id' }, `${t.matric}, ${t.hall}`),
        t.journey ? [whereabouts(t), warningNotes(t), facts(t)] : h('p', {}, 'This exeat has no road map.'),
        h('div', { class: 'buttons' },
          h('a', { class: 'button', href: `tel:${t.phone}` }, `Call ${t.guardian}`),
          t.key ? h('button', { class: 'button plain', onclick: () => navigator.clipboard.writeText(link).then(() => say('Link copied. Only give it to the guardian.'), () => say(link)) }, 'Copy the guardian’s link') : null,
          t.journey?.lat ? googleLink(t) : null),
        t.journey ? roadMap(t) : null);
    }

    const minute = setInterval(loadSoon, 60000);    // the expected times move on, even if nobody sends a place
    return {
      update: loadSoon,
      moved: loadSoon,
      open(part) {
        const id = Number(part) || 0;
        if (id === chosen) return;
        chosen = id;
        trip = null;
        map?.forgetView();
        draw();
        load();
        if (id !== 0) scrollTo({ top: 0 });
      },
      close() {
        isOpen = false;
        clearInterval(minute);
        map?.close();
      },
    };
  }

  /* ---- Out ---- */

  function outTab() {
    const out = group('Out now', 'Every student is on campus.', 'rows');
    body.append(out.element);
    return (data) => out.show([...data.out].sort(byReturn), outRow);
  }

  /* ---- Students ---- */

  function studentsTab() {
    const search = h('input', { type: 'search', placeholder: 'Name, matric number or hall', oninput: draw });
    const list = group('Students', 'Nobody matches.', 'rows');
    let students = [];
    body.append(
      h('div', { class: 'bar' }, field('Search', search), h('button', { class: 'button', onclick: () => studentBox() }, 'Add student')),
      list.element);

    function draw() {
      const words = search.value.toLowerCase().split(/\s+/).filter(Boolean);
      const found = students.filter((s) => words.every((word) => `${s.name} ${s.matric} ${s.hall}`.toLowerCase().includes(word)));
      list.show(found, (s) => {
        const holds = [s.academic ? 'Academic hold' : null, s.disciplinary ? 'Disciplinary hold' : null].filter(Boolean);
        return h('article', { class: 'row' },
          h('div', {}, h('b', {}, s.name), h('p', {}, `${s.matric}, ${s.hall}`)),
          h('div', {}, holds.length ? h('p', { class: 'badline' }, holds.join(', ')) : h('p', {}, 'Clear'), s.status ? h('p', {}, `Exeat: ${s.status.toLowerCase()}`) : null),
          h('div', { class: 'right' },
            h('button', { class: 'link', onclick: () => studentBox(s) }, 'Edit'),
            h('button', { class: 'link', onclick: () => { recordsOf = s.matric; location.hash = 'records'; } }, 'Exeats')));
      }, (s) => s.matric);
    }

    return async () => {
      const answer = await ask('students');
      if (!answer.ok) return;
      students = answer.students.sort((a, b) => a.name.localeCompare(b.name));
      draw();
    };
  }

  /* The box to add a student, or to change one */
  function studentBox(s) {
    const input = (name, attributes = {}) => h('input', { name, type: 'text', required: true, autocomplete: 'off', value: s?.[name] ?? '', ...attributes });
    const holdBox = (name, title) => h('label', { class: 'tick' }, h('input', { type: 'checkbox', name, value: '1', checked: Boolean(s?.[name]) }), h('span', {}, title));
    const box = openBox(s ? s.name : 'Add student', async (values) => {
      const fields = { ...values, matric: s ? s.matric : values.matric, academic: values.academic ?? 0, disciplinary: values.disciplinary ?? 0 };
      return send(s ? 'editstudent' : 'addstudent', fields);
    }, s ? 'Save student' : 'Add student',
      s ? h('p', { class: 'id' }, s.matric) : field('Matric number', input('matric', { maxlength: 15, placeholder: 'CSC/24/0101' })),
      field('Full name', input('name', { maxlength: 45 })),
      field('Hall', input('hall', { maxlength: 22, list: 'halls' })),
      h('datalist', { id: 'halls' }, home.halls.map((hall) => h('option', { value: hall.name }))),
      field('Guardian’s name', input('guardian', { maxlength: 45 })),
      field('Guardian’s phone', input('phone', { type: 'tel', maxlength: 11, pattern: '0[0-9]{10}', title: '11 digits, starting with 0' })),
      field('Guardian’s email, if there is one', input('email', { type: 'email', maxlength: 60, required: false })),
      h('div', { class: 'ticks' }, holdBox('academic', 'Academic hold'), holdBox('disciplinary', 'Disciplinary hold')),
      s ? null : field('First password', input('password', { minlength: 8, maxlength: 64 }), 'At least 8 characters. Give it to the student, who can change it.'));
    if (s) {
      box.querySelector('.buttons').append(
        h('button', { type: 'button', class: 'button plain', onclick: () => { box.close(); passwordBox(s.matric, s.name); } }, 'New password'),
        h('button', {
          type: 'button', class: 'button plain',
          onclick: async () => {
            box.close();
            if (await sure(`Remove ${s.name}?`, 'The old exeats of this student are deleted too. This cannot be undone.', 'Remove student', 'Keep')) send('removestudent', { matric: s.matric });
          },
        }, 'Remove student'));
    }
  }

  function passwordBox(id, name) {
    openBox(`New password for ${name}`, (values) => send('resetpassword', { id, ...values }), 'Save password',
      field('New password', h('input', { name: 'password', type: 'text', required: true, minlength: 8, maxlength: 64, autocomplete: 'off' }), 'At least 8 characters. The old one stops working at once.'));
  }

  /* Opens a box with a form. It closes when save() returns true. */
  function openBox(title, save, saveText, ...content) {
    const box = h('dialog', { class: 'box', 'aria-label': title },
      h('form', {
        onsubmit: (event) => {
          event.preventDefault();
          const values = Object.fromEntries(new FormData(event.target));
          lock(event.submitter, async () => {
            if (await save(values)) box.close();
          });
        },
      },
        h('h2', {}, title),
        content,
        h('div', { class: 'buttons' },
          h('button', { class: 'button' }, saveText),
          h('button', { type: 'button', class: 'button plain', onclick: () => box.close() }, 'Close'))));
    box.addEventListener('close', () => box.remove());
    document.body.append(box);
    box.showModal();
    return box;
  }

  /* ---- Staff ---- */

  function staffTab() {
    const list = group('Staff', '', 'rows');
    body.append(h('div', { class: 'bar' }, h('button', { class: 'button', onclick: addBox }, 'Add staff member')), list.element);

    function addBox() {
      const hall = field('Hall', h('input', { name: 'hall', type: 'text', required: true, maxlength: 22, autocomplete: 'off', list: 'staffhalls' }));
      const role = h('select', {
        name: 'role',
        onchange: () => {
          hall.hidden = role.value !== 'Warden';
          hall.querySelector('input').required = role.value === 'Warden';
        },
      }, h('option', { value: 'Warden' }, 'Hostel management (hall warden)'), h('option', { value: 'Student Affairs' }, 'Student Affairs'), h('option', { value: 'Security' }, 'Security at the gate'));
      openBox('Add staff member', (values) => send('addstaff', values), 'Add staff member',
        field('Staff ID', h('input', { name: 'id', type: 'text', required: true, maxlength: 15, autocomplete: 'off' })),
        field('Full name', h('input', { name: 'name', type: 'text', required: true, maxlength: 45, autocomplete: 'off' })),
        field('Job', role), hall,
        h('datalist', { id: 'staffhalls' }, home.halls.map((one) => h('option', { value: one.name }))),
        field('First password', h('input', { name: 'password', type: 'text', required: true, minlength: 8, maxlength: 64, autocomplete: 'off' }), 'At least 8 characters.'));
    }

    return async () => {
      const answer = await ask('staff');
      if (!answer.ok) return;
      list.show(answer.staff, (who) => h('article', { class: 'row' },
        h('div', {}, h('b', {}, who.name), h('p', {}, who.id)),
        h('div', {}, h('p', {}, who.role === 'Warden' ? `Hostel management, ${who.hall}` : who.role)),
        h('div', { class: 'right' },
          h('button', { class: 'link', onclick: () => passwordBox(who.id, who.name) }, 'New password'),
          h('button', {
            class: 'link',
            onclick: async () => {
              if (await sure(`Remove ${who.name}?`, 'This person is logged out at once.', 'Remove', 'Keep')) send('removestaff', { id: who.id });
            },
          }, 'Remove'))));
    };
  }

  /* ---- Closed dates ---- */

  function datesTab() {
    const list = group('Closed dates', 'There are no closed dates.', 'rows');
    const name = h('input', { type: 'text', required: true, maxlength: 38, placeholder: 'Exam weeks', autocomplete: 'off' });
    const first = h('input', { type: 'date', required: true });
    const last = h('input', { type: 'date', required: true });
    body.append(
      h('p', { class: 'intro' }, 'Nobody can ask for a home exeat on these dates. Day exeats and emergencies are still possible.'),
      h('form', {
        class: 'slip',
        onsubmit: (event) => {
          event.preventDefault();
          lock(event.submitter, async () => {
            if (await send('addclosed', { name: name.value, start: forC(first.value, '00:00'), end: forC(last.value, '23:59') })) event.target.reset();
          });
        },
      }, field('Name', name), h('div', { class: 'pair' }, field('First day', first), field('Last day', last)), h('div', { class: 'buttons' }, h('button', { class: 'button' }, 'Add closed dates'))),
      list.element);
    return (data) => list.show(data.closed.map((time, place) => ({ ...time, place })), (time) => h('article', { class: 'row' },
      h('div', {}, h('b', {}, time.name), h('p', {}, `${when(time.from).split(',')[0]} to ${when(time.to).split(',')[0]}`)),
      h('div', { class: 'right' }, h('button', { class: 'link', onclick: () => send('removeclosed', { place: time.place }) }, 'Remove'))), (time) => `${time.name} ${time.from} ${time.place}`);
  }

  /* ---- Messages ---- */

  function messagesTab() {
    const list = group('Messages to guardians', 'No messages yet.', 'rows');
    const words = { Saved: 'Kept here, not sent', Sent: 'Sent', Failed: 'Could not be sent' };
    body.append(list.element);
    return async () => {
      const answer = await ask('messages');
      if (!answer.ok) return;
      list.show(answer.messages.sort((a, b) => b.when - a.when), (message) => h('article', { class: 'row message' },
        h('div', {}, h('b', {}, `Guardian of ${message.student}`), h('p', {}, message.phone, message.email ? `, ${message.email}` : '')),
        h('div', {}, h('p', {}, withLinks(message.text))),
        h('div', { class: 'right' }, h('p', {}, when(message.when)), h('p', { class: message.delivery === 'Failed' ? 'badline' : '' }, words[message.delivery]))),
        (message) => `${message.when} ${message.text}`);
    };
  }

  /* ---- Records ---- */

  function recordsTab() {
    const numbers = h('dl', { class: 'numbers' });
    const halls = h('tbody');
    const list = group('Exeats', 'No exeats yet.', 'rows');
    const matric = h('input', { type: 'search', value: recordsOf, placeholder: 'Matric number', oninput: () => { recordsOf = matric.value.trim().toUpperCase(); load(); } });
    body.append(
      numbers,
      h('div', { class: 'tablebox' }, h('table', {},
        h('thead', {}, h('tr', {}, ['Hall', 'Warden', 'Students', 'Out now'].map((title) => h('th', { scope: 'col' }, title)))), halls)),
      h('div', { class: 'bar' }, field('Show one student', matric),
        h('button', { class: 'button', onclick: (event) => lock(event.currentTarget, download) }, 'Download for Excel')),
      list.element);

    async function download() {
      const answer = await ask('report');
      if (!answer.ok) {
        say(answer.message, true);
        return;
      }
      const link = h('a', { href: URL.createObjectURL(answer.file), download: 'exeats.csv' });
      link.click();
      setTimeout(() => URL.revokeObjectURL(link.href), 10000);
      say('Report downloaded.');
    }

    async function load() {
      const asked = recordsOf;
      const answer = await ask('history', { matric: asked });
      if (!answer.ok || asked !== recordsOf) return;
      list.show(answer.exeats, (e) => h('article', { class: 'row' },
        h('div', {}, h('b', {}, e.name), h('p', {}, `${e.matric}, ${e.hall}`)),
        h('div', {}, h('p', {}, `${e.type}, ${goingTo(e)}`), h('p', {}, fromTo(e.leaveAt, e.returnBy)), e.note ? h('p', {}, e.note) : null),
        h('div', { class: 'right' }, h('p', { class: ['Overdue', 'Returned late', 'Refused'].includes(e.status) ? 'badline' : '' }, progress(e)), serial(e.id))));
    }

    return (data) => {
      const finished = data.counts.Returned + data.counts['Returned late'];
      numbers.replaceChildren(...[
        ['Students', data.students],
        ['Trips finished', finished],
        ['Back on time', finished ? `${Math.round(data.onTime)}%` : 'None yet'],
        ['Refused', data.counts.Refused],
      ].map(([title, value]) => h('div', {}, h('dt', {}, title), h('dd', {}, String(value)))));
      keep(halls, [...data.halls].sort((a, b) => a.name.localeCompare(b.name)), (hall) => h('tr', {}, h('td', {}, hall.name), h('td', {}, hall.warden || 'No warden: you decide alone'), h('td', {}, String(hall.students)), h('td', {}, String(hall.out))), (hall) => hall.name);
      load();
    };
  }

  const refreshCalmly = calmly(refresh, 60000);
  openTab();
  return {
    /* Somebody on a trip has a new place. The map wants to know at once, the other tabs can wait. */
    moved() {
      if (current.moved) current.moved();
      else refreshCalmly();
    },
    update(data) {
      home = data;
      const waiting = data.waiting.length + data.more.length;
      buttons.now.textContent = waiting > 0 ? `Now (${waiting})` : 'Now';
      buttons.out.textContent = data.out.length > 0 ? `Out (${data.out.length})` : 'Out';
      current.update(data);
    },
  };
}
