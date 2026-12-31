/*
 * staff.js
 * The parts that the hostel and Student Affairs share: slips to decide on, and the list
 * of students who are out. The page of the hall warden, who is the hostel management, is
 * the pink copy.
 */
import { ask, field, goingTo, h, keep, lines, lock, phoneLink, say, serial, stamp, until, when, whenIn } from './ui.js';

/* A line that tells staff if the student is on hold */
function standing(e) {
  const holds = [e.academic ? 'academic' : null, e.disciplinary ? 'disciplinary' : null].filter(Boolean);
  return holds.length === 0 ? ['Standing', 'Clear'] : ['Standing', `On ${holds.join(' and ')} hold`, 'late'];
}

/*
 * One request, with the buttons to approve or refuse it.
 * hold: keeps the page still for a moment, so the stamp can be seen.
 */
export function requestSlip(e, { hold, refresh }) {
  const why = h('input', { type: 'text', required: true, maxlength: 100, autocomplete: 'off' });
  const refusal = h('form', { class: 'more', hidden: true, onsubmit: (event) => { event.preventDefault(); decide(event.submitter, 'refuse', { why: why.value }, 'Refused'); } },
    field('Why? The student will read this.', why),
    h('button', { class: 'button red' }, 'Refuse exeat'));
  const buttons = h('div', { class: 'buttons' },
    h('button', { class: 'button', onclick: (event) => decide(event.currentTarget, 'approve', {}, 'Approved') }, 'Approve exeat'),
    h('button', {
      class: 'button plain',
      onclick: (event) => {
        event.currentTarget.remove();
        refusal.hidden = false;
        why.focus();
      },
    }, 'Refuse'),
    refusal);

  function decide(button, action, fields, word) {
    lock(button, async () => {
      hold(1300);
      const answer = await ask(action, { id: e.id, ...fields });
      if (answer.ok) {
        buttons.replaceWith(h('div', { class: 'signed' }, h('p', { class: 'big' }, answer.message), stamp(word, '', true)));
      } else {
        say(answer.message, true);
        hold(0);
      }
      await refresh();
    });
  }

  return h('article', { class: 'slip' },
    h('header', {}, h('h3', {}, `${e.type} exeat`), serial(e.id)),
    h('p', { class: 'who' }, e.name),
    h('p', { class: 'id' }, `${e.matric}, ${e.hall}`),
    lines(
      ['To', goingTo(e)],
      ['For', e.reason],
      ['Leaves', when(e.leaveAt)],
      ['Back by', when(e.returnBy)],
      e.office === 'Hostel' ? null : ['Hostel', e.hostelBy ? `Approved by ${e.hostelBy}, ${whenIn(e.hostelAt)}` : `${e.hall} has no warden`],
      standing(e),
      ['Guardian', [`${e.guardian}, `, phoneLink(e.phone)]]),
    h('p', { class: 'note' }, 'Asked ', until(e.sentAt), '.'),
    buttons);
}

/* A student who is out and asks for a later return time */
export function moreTimeSlip(e, { refresh }) {
  const decide = (agreed) => (event) => lock(event.currentTarget, async () => {
    const answer = await ask('decidemore', { id: e.id, agreed });
    say(answer.message, !answer.ok);
    await refresh();
  });
  return h('article', { class: 'slip' },
    h('header', {}, h('h3', {}, 'Asks for more time'), serial(e.id)),
    h('p', { class: 'who' }, e.name),
    h('p', { class: 'id' }, `${e.matric}, ${e.hall}`),
    lines(
      ['Out in', goingTo(e)],
      ['Back by', when(e.returnBy), e.status === 'Overdue' ? 'late' : ''],
      ['Asks for', when(e.moreTime)],
      ['Because', e.moreWhy]),
    h('div', { class: 'buttons' },
      h('button', { class: 'button', onclick: decide(1) }, 'Approve more time'),
      h('button', { class: 'button plain', onclick: decide(0) }, 'Refuse')));
}

/* One student who is out, in a list */
export function outRow(e) {
  const isLate = e.status === 'Overdue';
  return h('article', { class: `row${isLate ? ' overdue' : ''}` },
    h('div', {},
      h('b', {}, e.name),
      h('p', {}, `${e.matric}, ${e.hall}`)),
    h('div', {},
      h('p', {}, goingTo(e)),
      isLate ? h('p', {}, h('strong', {}, `${e.late} late`), `, was due ${whenIn(e.returnBy)}`)
        : h('p', {}, 'Back ', until(e.returnBy), `, ${whenIn(e.returnBy)}`)),
    h('div', {},
      h('p', {}, 'Guardian: ', e.guardian, ', ', phoneLink(e.phone)),
      e.journey ? h('p', {}, h('a', { href: `#map/${e.id}` }, 'Show on the map')) : null));
}

/* What has happened to a request, in words: "Waiting for Student Affairs" */
export function progress(e) {
  const office = e.office === 'Hostel' ? 'the hostel' : e.office;
  return e.status === 'Pending' ? `Waiting for ${office}` : e.status === 'Refused' && office ? `Refused by ${office}` : e.status;
}

/* The student who wants to leave soonest needs an answer first. */
export const byLeaving = (a, b) => a.leaveAt - b.leaveAt || a.sentAt - b.sentAt;

/* Late students first, then the ones who are due back soonest */
export const byReturn = (a, b) => (b.status === 'Overdue') - (a.status === 'Overdue') || a.returnBy - b.returnBy;

/* A heading with a number, a list, and a sentence for when the list is empty */
export function group(title, empty, className = 'slips') {
  const heading = h('h2', {});
  const list = h('div', { class: className });
  const none = h('p', { class: 'none' }, 'Opening…');              // until the first answer is here
  const element = h('section', { class: 'group' }, heading, none, list);
  return {
    element,
    show(items, draw, keyOf) {
      heading.textContent = items.length > 0 ? `${title} (${items.length})` : title;
      none.textContent = empty;
      none.hidden = items.length > 0;
      keep(list, items, draw, keyOf);
    },
  };
}

export function wardenPage(place, refresh, hold) {
  const tools = { refresh, hold };
  const waiting = group('Requests', 'No requests are waiting for you.');
  const out = group('Out now', 'Everybody is in the hall.', 'rows');
  const decided = group('Your last answers', '', 'rows');
  place.append(h('div', { class: 'two' },
    h('div', {}, waiting.element),
    h('div', {}, out.element, decided.element)));

  return {
    update(data) {
      waiting.show([...data.waiting].sort(byLeaving), (e) => requestSlip(e, tools));
      out.show([...data.out].sort(byReturn), outRow);
      decided.show(data.decided, (e) => h('article', { class: 'row' },
        h('div', {}, h('b', {}, e.name), h('p', {}, `${goingTo(e)}, ${whenIn(e.leaveAt)}`)),
        h('div', {}, h('p', {}, progress(e)), e.note ? h('p', {}, e.note) : null)));
      decided.element.hidden = data.decided.length === 0;
    },
  };
}
