/*
 * student.js
 * The student's page: the pass with its QR code, or the form to ask for one. While the
 * student is out, it also shares the location and shows the road map.
 * This is the white copy, the original that the student fills in.
 */
import { ask, clockTime, copy, dateValue, field, forC, goingTo, h, keep, lengthOf, lines, lock, now, qrCode, say, serial, signatures, stamp, sure, until, when, whenIn } from './ui.js';
import { calmly } from './live.js';
import { facts, roadMap, whereabouts } from './roadmap.js';
import { askPermission, follow, state as phone } from './sharing.js';

const OPEN = ['Pending', 'Approved', 'Out', 'Overdue'];

const about = {
  Day: 'Leave and come back on the same date.',
  Home: (data) => `One night or more. Ask at least ${data.notice} hours before you leave.`,
  Emergency: 'For something that cannot wait.',
};

/* Other names for towns that students may write */
const nicknames = { lagos: 'Lagos Mainland', ife: 'Ile-Ife', benin: 'Benin City', ekiti: 'Ado-Ekiti', ijebu: 'Ijebu-Ode', shagamu: 'Sagamu', ogbomosho: 'Ogbomoso', ilesha: 'Ilesa', oshogbo: 'Osogbo' };
let towns = null;                                   // the list of towns, once it has been asked for

/* The office that refused an exeat, for inside a sentence */
const officeIn = (e) => (e.office === 'Hostel' ? 'the hostel' : e.office || e.decidedBy);

export function studentPage(place, refresh) {
  const top = h('div', { class: 'top-notes' });
  const main = h('div', { class: 'column' });
  const share = h('div');                           // the part about sharing the location
  const road = h('div');                            // the road map of the open exeat
  const travel = h('div', { class: 'column travel' }, road);
  const past = h('div', { class: 'stubs' });
  const pastTitle = h('h2', {}, 'Earlier exeats');
  const draft = {};                                 // what is typed in the form so far
  let renewTimes = null;                            // puts new times in the form
  let lastStatus = null;                            // to see when the answer has just changed
  let mine = 0;                                     // the number of the open exeat
  const refreshCalmly = calmly(refresh, copy === null ? 15000 : 1000);

  place.append(h('div', { class: 'two' },
    h('div', {}, top, main),
    h('div', {}, travel, h('section', { class: 'past' }, pastTitle, past))));

  /* ---- The pass ---- */

  function pass(e) {
    const data = e.data;
    const usable = Boolean(e.pin);
    const isNew = lastStatus !== null && lastStatus !== `${e.id} ${e.status}`;
    const stampLine = { Approved: 'Student Affairs', Out: clockTime(e.exitTime), Overdue: 'Come back now' }[e.status];
    const waiting = { Hostel: data.warden ? `Waiting for ${data.warden}` : 'Waiting', 'Student Affairs': 'Waiting for an answer', 'Main gate': 'When you leave' };

    return h('article', { class: 'slip original' },
      h('header', {},
        h('h2', {}, usable ? 'Exeat pass' : 'Exeat request'),
        serial(e.id)),
      h('div', { class: 'owner' },
        h('div', {}, h('p', { class: 'who' }, data.me.name), h('p', { class: 'id' }, `${data.me.id}, ${data.me.hall.replaceAll(' ', '\u00a0')}`)),
        usable ? stamp(e.status, stampLine, isNew) : null),
      lines(
        ['To', goingTo(e)],
        ['For', e.reason],
        ['Leaves', when(e.leaveAt)],
        ['Back by', [when(e.returnBy), e.status === 'Out' ? h('small', {}, until(e.returnBy)) : null], e.status === 'Overdue' ? 'late' : '']),
      signatures(e.steps ?? [], waiting[usable ? 'Main gate' : e.office]),
      e.status === 'Overdue' ? h('p', { class: 'warning' }, `You are ${e.late} late. Come back, or ask for more time below.`) : null,
      e.moreTime ? h('p', { class: 'note' }, `You asked to come back by ${whenIn(e.moreTime)} instead. Until Student Affairs answers, the old time counts.`) : null,
      e.note ? h('p', { class: 'note' }, e.note) : null,
      usable ? h('div', { class: 'gatepart' },
        h('div', { class: 'tear' }),
        h('p', { class: 'instruction' }, e.status === 'Approved' ? 'Show this and your ID card at the gate.' : 'Show this again when you come back.'),
        qrCode(e.qr, `QR code of the PIN ${e.pin}`),
        h('p', { class: 'pin' }, h('span', {}, 'PIN '), h('b', {}, `${e.pin.slice(0, 3)} ${e.pin.slice(3)}`)),
        h('div', { class: 'times' },
          timeBox('Time out', e.exitTime, e.letOutBy),
          timeBox('Time in', e.returnTime, e.letInBy))) : null,
      actions(e, data));
  }

  function timeBox(label, time, officer) {
    return h('div', { class: 'timebox' }, h('span', {}, label),
      time ? h('b', {}, clockTime(time)) : null,
      time ? h('small', {}, officer) : null);
  }

  function actions(e, data) {
    if (e.status === 'Pending' || e.status === 'Approved') {
      const isRequest = e.status === 'Pending';
      return h('div', { class: 'buttons' },
        h('button', {
          class: 'button plain',
          onclick: async () => {
            const question = isRequest ? 'Cancel this request?' : `Cancel your exeat to ${e.destination}?`;
            const detail = isRequest ? `${data.guardian} is told.` : `The PIN stops working, and ${data.guardian} is told.`;
            if (await sure(question, detail, isRequest ? 'Cancel request' : 'Cancel exeat', 'Keep it')) await send('cancel', { id: e.id });
          },
        }, isRequest ? 'Cancel request' : 'Cancel exeat'));
    }
    return e.moreTime ? null : moreTimeForm(e);
  }

  /* While a student is out: the small form that asks for more time */
  function moreTimeForm(e) {
    const start = Math.max(e.returnBy, now());
    const date = h('input', { type: 'date', required: true, value: dateValue(start), min: dateValue(now()) });
    const time = h('input', { type: 'time', required: true });
    const why = h('input', { type: 'text', required: true, maxlength: 100, autocomplete: 'off' });
    const form = h('form', {
      class: 'more',
      hidden: true,
      onsubmit: (event) => {
        event.preventDefault();
        lock(event.submitter, () => send('more', { id: e.id, back: forC(date.value, time.value), why: why.value }));
      },
    },
      h('div', { class: 'pair' }, field('New return date', date), field('Time', time)),
      field('Why do you need more time?', why),
      h('button', { class: 'button' }, 'Ask for more time'));
    const open = h('button', {
      class: 'button plain',
      onclick: () => {
        form.hidden = false;
        open.remove();
        time.focus();
      },
    }, 'Ask for more time');
    return h('div', { class: 'buttons' }, open, form);
  }

  async function send(action, fields) {
    const answer = await ask(action, fields);
    say(answer.message, !answer.ok);
    await refresh();
    return answer.ok;
  }

  /* ---- Sharing the location ---- */

  const isPractice = copy !== null;

  /* The student decides. Without this, the map shows only what the gate knows. */
  function sharePart(e) {
    const isOut = e.status !== 'Approved';
    const start = async (event, on) => lock(event.currentTarget, async () => {
      const problem = on === 1 ? await askPermission() : '';
      if (problem) say(problem, true);
      else await send('share', { id: e.id, on });
    });
    const usePhone = h('button', { class: 'link', onclick: (event) => start(event, 1) }, 'Use this phone’s real location instead');

    if (!e.sharing) {
      return h('section', { class: 'slip share' },
        h('h3', {}, isOut ? 'Nobody knows where you are' : 'Share your location on this trip'),
        h('p', {}, `${e.guardian} and Student Affairs will see where you are from the gate until you are back. Nobody else can. It is deleted a week after your return.`),
        h('div', { class: 'buttons' }, h('button', { class: 'button', onclick: (event) => start(event, isPractice ? 2 : 1) }, 'Share my location')),
        isPractice ? h('p', { class: 'note' }, 'In this practice copy a made-up phone does the travelling.') : null,
        isPractice ? usePhone : null,
        isOut ? byHand(e) : null);
    }
    const title = isOut ? 'You are sharing your location' : 'Your location is ready to share';
    const text = !isOut ? 'It starts when the gate lets you out.'
      : e.sharing === 2 ? `A made-up phone makes this trip. ${e.guardian} and Student Affairs can see it.`
        : `${e.guardian} and Student Affairs can see where you are. Keep this page open and the screen on. When the phone is locked, nothing is sent.`;
    return h('section', { class: 'slip share on' },
      h('h3', {}, title),
      h('p', {}, text),
      e.problem ? h('p', { class: 'warning' }, e.problem) : null,
      h('div', { class: 'buttons' },
        isOut && e.sharing === 1 ? h('button', { class: 'button', onclick: darkScreen }, 'Dark screen') : null,
        h('button', { class: 'button plain', onclick: (event) => start(event, 0) }, 'Stop sharing')),
      e.sharing === 2 ? usePhone : null,
      e.problem ? byHand(e) : null);
  }

  /* For a phone that cannot find its place, or a student who does not want to share all the time */
  function byHand(e) {
    const stop = h('select', { required: true }, h('option', { value: '' }, 'Choose a place'), e.stops.map((name) => h('option', { value: name }, name)));
    return h('form', {
      class: 'more',
      onsubmit: (event) => {
        event.preventDefault();
        lock(event.submitter, () => send('checkin', { id: e.id, stop: stop.value }));
      },
    }, field('Or say it by hand: I am in or near', stop), h('button', { class: 'button plain' }, 'Send'));
  }

  /* A black screen uses less of the battery on the way. */
  function darkScreen() {
    const box = h('dialog', { class: 'dark', 'aria-label': 'Dark screen' },
      h('button', { onclick: () => box.close() }, h('b', {}, 'Sharing your location'), h('span', {}, 'Tap to go back to your pass')));
    box.addEventListener('close', () => {
      box.remove();
      if (document.fullscreenElement) document.exitFullscreen();
    });
    document.body.append(box);
    box.showModal();
    box.requestFullscreen?.().catch(() => {});
  }

  function roadPart(trip) {
    return h('section', { class: 'slip' },
      h('header', {}, h('h2', {}, 'Your road map')),
      trip.status === 'Approved' ? null : whereabouts(trip),
      trip.status === 'Approved' ? null : facts(trip),
      trip.journey.tooLate && trip.status === 'Out' ? h('p', { class: 'warning' }, `The way back takes about ${lengthOf(trip.journey.wayBack)}, so you will be late. Ask for more time on your pass.`) : null,
      roadMap(trip));
  }

  /* Shows both parts, and starts or stops the phone. */
  function showRoad(open, me, guardian) {
    const isTrip = Boolean(open?.journey);
    const { status, sharing, journey, id } = open ?? {};
    follow(open, () => showRoad(open, me, guardian));
    if (sharing) travel.prepend(share);             // before that it stands above the pass, so nobody misses it
    else top.after(share);
    keep(share, isTrip ? [{ id, status, sharing, guardian, problem: phone.problem, stops: journey.stops.map((stop) => stop.name) }] : [], sharePart);
    keep(road, isTrip ? [{ ...open, name: me.name, qr: '', pin: '' }] : [], roadPart);
  }

  /* ---- The form ---- */

  /* Finds the town in what the student has written, so it need not be chosen by hand. */
  function guessTown(text) {
    const plain = (words) => ` ${words.toLowerCase().replace(/[^a-z]+/g, ' ').trim()} `;
    const found = towns?.find((town) => plain(text).includes(plain(town.name)));
    const nickname = plain(text).trim().split(' ').find((word) => nicknames[word]);
    return found?.name ?? nicknames[nickname] ?? '';
  }

  /* The list of towns, the ones in Osun first */
  function fillTowns(select) {
    const states = [...new Set(towns.map((town) => town.state))].sort((a, b) => (b === 'Osun') - (a === 'Osun') || a.localeCompare(b));
    select.append(...states.map((state) => h('optgroup', { label: state },
      towns.filter((town) => town.state === state).sort((a, b) => a.name.localeCompare(b.name)).map((town) => h('option', { value: town.name }, town.name)))));
    select.value = draft.town;
  }

  /* The times that the form shows at first: the next half hour, or tomorrow if it is late. */
  function suggestTimes() {
    const start = Math.ceil((now() + 600) / 1800) * 1800;
    const isLate = Number(clockTime(start).slice(0, 2)) >= 18 || dateValue(start) !== dateValue(now());
    Object.assign(draft, {
      isDated: false, isTimed: false,               // true when the student has typed a time
      date: dateValue(isLate ? now() + 86400 : now()),
      time: isLate ? '10:00' : clockTime(start),
      backDate: '', backTime: isLate ? '18:00' : clockTime(start + 7200),
    });
  }

  /* True when the page stayed open so long that the time to leave in the form has passed. */
  const isOld = () => !draft.isDated && `${draft.date} ${draft.time}` < `${dateValue(now())} ${clockTime(now())}`;

  function application(data) {
    if (!draft.type) {
      Object.assign(draft, { type: data.types.find((type) => !type.why)?.name ?? 'Day', destination: '', town: '', isChosen: false, reason: '' });
      suggestTimes();
    }
    if (data.types.find((type) => type.name === draft.type).why) draft.type = data.types.find((type) => !type.why)?.name ?? draft.type;

    const answer = h('p', { class: 'answer', 'aria-live': 'polite' });
    const dates = h('div', { class: 'dates' });
    const allBlocked = data.types.every((type) => type.why);
    let checking;

    const input = (name, attributes) => h('input', {
      ...attributes, name, value: draft[name], required: true,
      oninput: (event) => {
        draft[name] = event.target.value;
        if (name === 'backTime') draft.isTimed = true;
        if (name === 'date' || name === 'time') draft.isDated = true;
        if (name === 'time') suggestBack();
        if (attributes.type !== 'text') check();
      },
    });

    /* The town: found in the destination, or chosen by hand */
    const howFar = h('small');
    const town = h('select', {
      required: true,
      onchange: () => {
        Object.assign(draft, { town: town.value, isChosen: true });
        townChanged();
      },
    }, h('option', { value: '' }, 'Choose a town'));
    const destination = input('destination', { type: 'text', maxlength: 50, autocomplete: 'off' });
    destination.addEventListener('input', () => {
      if (draft.isChosen || towns === null) return;
      town.value = guessTown(draft.destination);
      if (town.value === draft.town) return;
      draft.town = town.value;
      townChanged();
    });

    const chosenTown = () => towns?.find((one) => one.name === draft.town);

    function townChanged() {
      const found = chosenTown();
      howFar.textContent = found ? `${Math.round(found.km)} km from school, about ${lengthOf(found.time)} by bus.` : 'Your road map is made from this.';
      suggestBack();
      check();
    }

    /* Suggests when to be back on the same day: the road there and back, and an hour in the town. */
    function suggestBack() {
      if (draft.type !== 'Day' || draft.isTimed || !draft.time) return;
      const [hours, minutes] = draft.time.split(':').map(Number);
      const needed = Math.max(120, (chosenTown()?.time ?? 0) / 30 + 60);
      const back = Math.min(Math.ceil((hours * 60 + minutes + needed) / 30), 47);        // in half hours, before midnight
      draft.backTime = `${String(Math.floor(back / 2)).padStart(2, '0')}:${back % 2 ? '30' : '00'}`;
      const shown = dates.querySelector('[name=backTime]');
      if (shown) shown.value = draft.backTime;
    }

    async function loadTowns() {
      towns ??= (await ask('towns')).towns ?? null;
      if (towns === null) return;
      if (!draft.isChosen) draft.town = guessTown(draft.destination);       // typed before the list was here
      fillTowns(town);
      townChanged();
    }

    const times = () => ({
      type: draft.type,
      town: draft.town,
      leave: forC(draft.date, draft.time),
      back: forC(draft.type === 'Day' ? draft.date : draft.backDate, draft.backTime),
    });

    /* Asks the C code about the dates while the student is still typing. */
    function check() {
      clearTimeout(checking);
      const sent = times();
      if (!sent.leave || !sent.back) {
        answer.textContent = '';
        return;
      }
      checking = setTimeout(async () => {
        const result = await ask('check', sent);
        if (JSON.stringify(sent) !== JSON.stringify(times())) return;       // the dates changed while we waited
        answer.textContent = result.message;
        answer.className = `answer ${result.ok ? 'good' : 'bad'}`;
      }, 250);
    }

    function drawDates() {
      const today = dateValue(now());
      if (draft.type === 'Day') {
        dates.replaceChildren(
          field('Date', input('date', { type: 'date', min: today })),
          h('div', { class: 'pair' },
            field('Leaving', input('time', { type: 'time' })),
            field('Back by', input('backTime', { type: 'time' }))));
      } else {
        dates.replaceChildren(
          h('div', { class: 'pair' },
            field('Leaving', input('date', { type: 'date', min: today })),
            field('Time', input('time', { type: 'time' }))),
          h('div', { class: 'pair' },
            field('Back by', input('backDate', { type: 'date', min: today })),
            field('Time', input('backTime', { type: 'time' }))));
      }
      check();
    }

    const choices = data.types.map((type) => h('label', { class: `choice${type.why ? ' off' : ''}` },
      h('input', {
        type: 'radio', name: 'type', value: type.name, checked: type.name === draft.type && !type.why, disabled: Boolean(type.why),
        onchange: () => {
          draft.type = type.name;
          drawDates();
        },
      }),
      h('span', {},
        h('b', {}, `${type.name} exeat`),
        h('small', {}, type.why ? h('em', {}, type.why) : typeof about[type.name] === 'string' ? about[type.name] : about[type.name](data)))));

    renewTimes = () => {
      suggestTimes();
      drawDates();
      townChanged();
    };

    drawDates();
    townChanged();
    loadTowns();
    return h('form', {
      class: 'slip original',
      onsubmit: (event) => {
        event.preventDefault();
        lock(event.submitter, async () => {
          const result = await ask('apply', { ...times(), destination: draft.destination, reason: draft.reason });
          say(result.message, !result.ok);
          if (result.ok) {
            for (const name of Object.keys(draft)) delete draft[name];
            await refresh();
            scrollTo({ top: 0 });
          } else {
            answer.textContent = result.message;
            answer.className = 'answer bad';
          }
        });
      },
    },
      h('header', {}, h('h2', {}, 'Ask for an exeat')),
      h('p', { class: 'who' }, data.me.name),
      h('p', { class: 'id' }, `${data.me.id}, ${data.me.hall}`),
      h('fieldset', { class: 'choices' }, h('legend', {}, 'What kind of exeat?'), choices),
      field('Where are you going?', destination),
      h('label', { class: 'field' }, h('span', {}, 'Nearest town'), town, howFar),
      field('Why?', input('reason', { type: 'text', maxlength: 100, autocomplete: 'off' })),
      dates,
      answer,
      closedNote(data),
      h('p', { class: 'note' }, `${data.guardian} (${data.phone}) is told as soon as you send this. ${data.warden ? `The hostel (${data.warden}) answers first, then Student Affairs` : 'Student Affairs answers'}. The main gate comes last.`),
      h('div', { class: 'buttons' }, h('button', { class: 'button', disabled: allBlocked }, 'Send request')));
  }

  function closedNote(data) {
    if (data.closed.length === 0) return null;
    return h('p', { class: 'note' }, 'No home exeats: ',
      data.closed.map((time) => `${time.name}, ${when(time.from).split(',')[0]} to ${when(time.to).split(',')[0]}`).join('. '), '.');
  }

  /* ---- Earlier exeats ---- */

  function stub(e) {
    const back = dateValue(e.leaveAt) === dateValue(e.returnTime) ? `at ${clockTime(e.returnTime)}` : whenIn(e.returnTime);
    const detail = {
      Refused: `Refused by ${officeIn(e)}: ${e.note}`,
      Cancelled: 'You cancelled it.',
      Expired: 'It was not used in time.',
      Returned: `Back ${back}.`,
      'Returned late': `Back ${back}, ${e.late} late.`,
    }[e.status];
    return h('article', { class: 'stub' },
      h('p', {}, h('b', {}, goingTo(e)), serial(e.id)),
      h('p', {}, `${e.type} exeat, ${whenIn(e.leaveAt)}`),
      h('p', { class: ['Refused', 'Returned late'].includes(e.status) ? 'badline' : '' }, detail));
  }

  /* What a student should know first, such as a request that was just refused */
  function notes(data) {
    const last = data.exeats[0];
    const found = [];
    if (data.disciplinary || data.academic) {
      const kinds = [data.academic ? 'academic' : null, data.disciplinary ? 'disciplinary' : null].filter(Boolean).join(' and ');
      found.push({ id: 'hold', bad: true, title: `You are on ${kinds} hold`, text: 'See Student Affairs to clear it. Until then you can ask for an emergency exeat only.' });
    }
    if (last?.status === 'Refused' && last.leaveAt > now() - 86400) {
      const office = officeIn(last);
      found.push({ id: 'refused', bad: true, title: `${office[0].toUpperCase()}${office.slice(1)} refused your exeat to ${last.destination}`, text: `${last.decidedBy}: ${last.note}` });
    }
    if (last?.status === 'Expired' && last.leaveAt > now() - 2 * 86400) {
      found.push({ id: 'expired', title: `Your exeat to ${last.destination} has expired`, text: 'It was not used in time. You can ask for a new one.' });
    }
    return found;
  }

  return {
    update(data) {
      const open = data.exeats.find((e) => OPEN.includes(e.status));
      const status = open ? `${open.id} ${open.status}` : 'none';
      if (lastStatus !== null && lastStatus !== status) scrollTo({ top: 0 });       // show what has just changed
      const shared = { me: data.me, guardian: data.guardian, warden: data.warden };
      keep(top, open ? [] : notes(data), (note) => h('div', { class: `notice${note.bad ? ' bad' : ''}` }, h('b', {}, note.title), h('p', {}, note.text)));
      if (open) {
        keep(main, [{ ...open, data: shared }], pass, () => 'pass');
      } else {
        const { exeats, now: time, ...rest } = data;
        keep(main, [rest], application, () => 'form');
        if (isOld()) renewTimes();
      }
      lastStatus = status;
      showRoad(open, data.me, data.guardian);
      const finished = data.exeats.filter((e) => !OPEN.includes(e.status));
      pastTitle.hidden = finished.length === 0;
      keep(past, finished, stub);
      mine = open?.id;
    },
    moved(ids) {
      if (ids.includes(mine)) refreshCalmly();
    },
  };
}
