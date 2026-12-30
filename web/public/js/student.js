/*
 * student.js
 * The student's page: the pass with its QR code, or the form to ask for one.
 * This is the white copy, the original that the student fills in.
 */
import { ask, clockTime, dateValue, field, forC, h, keep, lengthOf, lines, lock, now, qrCode, say, serial, stamp, sure, until, when, whenIn } from './ui.js';

const OPEN = ['Pending', 'Approved', 'Out', 'Overdue'];

const about = {
  Day: 'Leave and come back on the same date.',
  Home: (data) => `One night or more. Ask at least ${data.notice} hours before you leave.`,
  Emergency: 'For something that cannot wait.',
};

export function studentPage(place, refresh) {
  const top = h('div', { class: 'top-notes' });
  const main = h('div', { class: 'column' });
  const past = h('div', { class: 'stubs' });
  const pastTitle = h('h2', {}, 'Earlier exeats');
  const draft = {};                                 // what is typed in the form so far
  let lastStatus = null;                            // to see when the answer has just changed

  place.append(h('div', { class: 'two' },
    h('div', {}, top, main),
    h('section', { class: 'past' }, pastTitle, past)));

  /* ---- The pass ---- */

  function pass(e) {
    const data = e.data;
    const usable = Boolean(e.pin);
    const isNew = lastStatus !== null && lastStatus !== `${e.id} ${e.status}`;
    const stampLine = { Approved: data.me.hall, Out: clockTime(e.exitTime), Overdue: 'Come back now' }[e.status];

    return h('article', { class: 'slip original' },
      h('header', {},
        h('h2', {}, usable ? 'Exeat pass' : 'Exeat request'),
        serial(e.id)),
      h('p', { class: 'who' }, data.me.name),
      h('p', { class: 'id' }, `${data.me.id}, ${data.me.hall}`),
      lines(
        ['To', e.destination],
        ['For', e.reason],
        ['Leaves', when(e.leaveAt)],
        ['Back by', [when(e.returnBy), e.status === 'Out' ? h('small', {}, until(e.returnBy)) : null], e.status === 'Overdue' ? 'late' : ''],
        usable ? null : ['Waiting for', data.types.find((type) => type.name === e.type).decider]),
      usable ? h('div', { class: 'signed' }, h('p', {}, h('span', {}, 'Approved by'), h('b', {}, e.decidedBy)), stamp(e.status, stampLine, isNew)) : null,
      e.status === 'Overdue' ? h('p', { class: 'warning' }, `You are ${e.late} late. Come back, or ask for more time below.`) : null,
      e.moreTime ? h('p', { class: 'note' }, `You asked to come back by ${whenIn(e.moreTime)} instead. Until somebody answers, the old time counts.`) : null,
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
            const detail = isRequest ? '' : `The PIN stops working, and ${data.guardian} is told.`;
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

  /* ---- The form ---- */

  function application(data) {
    if (!draft.type) {
      const start = Math.ceil((now() + 600) / 1800) * 1800;         // the next half hour
      const isLate = Number(clockTime(start).slice(0, 2)) >= 18 || dateValue(start) !== dateValue(now());
      Object.assign(draft, {
        type: data.types.find((type) => !type.why)?.name ?? 'Day',
        destination: '', reason: '',
        date: dateValue(isLate ? now() + 86400 : now()),
        time: isLate ? '10:00' : clockTime(start),
        backDate: '', backTime: isLate ? '18:00' : clockTime(Math.max(start + 7200, 0)),
      });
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
        if (attributes.type !== 'text') check();
      },
    });

    const times = () => ({
      type: draft.type,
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
        h('small', {}, type.why ? h('em', {}, type.why) : `${typeof about[type.name] === 'string' ? about[type.name] : about[type.name](data)} ${type.decider} decides.`))));

    drawDates();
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
      field('Where are you going?', input('destination', { type: 'text', maxlength: 50, autocomplete: 'off' })),
      field('Why?', input('reason', { type: 'text', maxlength: 100, autocomplete: 'off' })),
      dates,
      answer,
      closedNote(data),
      h('p', { class: 'note' }, `If it is approved, ${data.guardian} (${data.phone}) is told the dates.`),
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
      Refused: `Refused: ${e.note}`,
      Cancelled: 'You cancelled it.',
      Expired: 'It was not used in time.',
      Returned: `Back ${back}.`,
      'Returned late': `Back ${back}, ${e.late} late.`,
    }[e.status];
    return h('article', { class: 'stub' },
      h('p', {}, h('b', {}, e.destination), serial(e.id)),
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
      found.push({ id: 'refused', bad: true, title: `${last.decidedBy} refused your exeat to ${last.destination}`, text: last.note });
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
      const shared = { me: data.me, types: data.types, guardian: data.guardian };
      keep(top, open ? [] : notes(data), (note) => h('div', { class: `notice${note.bad ? ' bad' : ''}` }, h('b', {}, note.title), h('p', {}, note.text)));
      if (open) {
        keep(main, [{ ...open, data: shared }], pass, () => 'pass');
      } else {
        const { exeats, now: time, ...rest } = data;
        keep(main, [rest], application, () => 'form');
      }
      lastStatus = status;
      const finished = data.exeats.filter((e) => !OPEN.includes(e.status));
      pastTitle.hidden = finished.length === 0;
      keep(past, finished, stub);
    },
  };
}
