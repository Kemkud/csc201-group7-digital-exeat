/*
 * roadmap.js
 * Draws the road map of a trip as one long strip: the school at the top, the town at the
 * bottom, and every stop between them. The times on the left are for the way there, and
 * the times on the right for the way back. All of them come from the C code.
 */
import { clockTime, dayName, h, lengthOf, lines, now, until, when, whenIn } from './ui.js';

const LIVE = 180;                                   // seconds: seen this recently is "live"
const QUIET = 600;                                  // seconds without news before we say so

export const firstName = (trip) => trip.name.split(' ')[0];
export const isLive = (trip) => trip.sharing && trip.journey?.heard && now() - trip.journey.seen < LIVE;
export const isQuiet = (trip) => trip.sharing && now() - (trip.journey?.seen ?? 0) > QUIET;

/* ---- The strip ---- */

/* One time. Seen times are bold, expected times are light, and "by" is the latest time. */
function time(seconds, known, label, day) {
  const text = clockTime(seconds);
  return h('span', { class: `time ${label} ${known}` },
    h('span', { class: 'hidden' }, label === 'there' ? 'Going: ' : 'Coming back: '),
    known === '' ? h('span', { class: 'hidden' }, 'not known') : null,
    known === 'about' ? h('small', {}, 'about ') : null,
    known === 'latest' ? h('small', {}, 'by ') : null,
    known === '' ? null : h('b', {}, text),
    known !== '' && day ? h('small', { class: 'day' }, day) : null);
}

export function roadMap(trip) {
  const { stops, km, stage, seen } = trip.journey;
  const isBack = stage === 'Back';
  const isDone = stage === 'Done';
  const isOnTheRoad = ['Going', 'There', 'Back'].includes(stage);
  let dayThere = '';                                // a date is written once, not at every stop
  let dayBack = '';

  const rows = stops.map((stop, i) => {
    const next = stops[i + 1];
    const leg = next ? next.km - stop.km : 0;
    const tall = next ? Math.min(7.5, Math.max(3.5, 2.4 + leg * .07)) : 2.6;       // rem
    const part = next ? Math.min(1, Math.max(0, (km - stop.km) / leg)) : 0;
    const isHere = isOnTheRoad && km >= stop.km && (!next || km < next.km);

    const there = stop.thereKnown ? dayName(stop.there) : '';
    const back = stop.backKnown ? dayName(stop.back) : '';
    const row = h('li', { class: isPassed(stop) ? 'passed' : '' },
      time(stop.there, stop.thereKnown, 'there', there !== dayThere ? there : ''),
      h('span', { class: 'stopname' }, h('b', {}, stop.name), h('small', {}, i === 0 ? '' : `${Math.round(stop.km)} km`)),
      time(stop.back, stop.backKnown, 'back', back !== dayBack ? back : ''));
    const isCrowded = part * tall < (there !== dayThere || back !== dayBack ? 2.5 : 1.6) || (1 - part) * tall < 1.5;
    if (stop.thereKnown) dayThere = there;
    if (stop.backKnown) dayBack = back;

    row.style.setProperty('--tall', `${tall}rem`);
    row.style.setProperty('--from', isDone ? 0 : isBack ? part : 0);
    row.style.setProperty('--to', isDone ? 1 : isBack ? 1 : part);
    if (isHere) {
      const here = h('span', { class: `here ${isBack ? 'back' : 'there'}${isLive(trip) ? ' live' : ''}`, role: 'img', 'aria-label': `${firstName(trip)} was here at ${clockTime(seen)}` },
        h('i'), isCrowded ? null : h('span', {}, clockTime(seen)));
      here.style.setProperty('--part', next ? part : 0);
      row.append(here);
    }
    return row;
  });

  /* A stop is done when the student has passed it in the direction of the trip. */
  function isPassed(stop) {
    if (isDone) return true;
    return isBack ? stop.km > km : isOnTheRoad && stop.km <= km;
  }

  return h('section', { class: 'roadmap', 'aria-label': `Road map from Fountain University to ${trip.journey.town}` },
    h('p', { class: 'striphead' }, h('span', {}, 'Going'), h('span', {}, 'Coming back')),
    h('ol', { class: 'strip' }, rows),
    h('p', { class: 'note' }, isOnTheRoad || isDone ? 'Bold times are when the student was there. Light times are expected. '
      : `The times are worked out for a bus that makes ${trip.journey.speed} km in an hour. `,
    isDone || isBack ? null : '“By” is the latest time to pass a place and still be back in time.'));
}

/* ---- What to say about a trip ---- */

/* The first thing that somebody wants to know: which way, and where. */
export function whereabouts(trip) {
  const { title, place, stage } = trip.journey;
  return h('p', { class: 'where' }, h('b', {}, title), ['Going', 'Back'].includes(stage) ? h('span', {}, place) : null);
}

/* The facts under it */
export function facts(trip) {
  const { journey } = trip;
  if (trip.returnTime) {
    return lines(['Left', when(trip.exitTime)], ['Came back', when(trip.returnTime)], trip.late ? ['Late by', trip.late, 'late'] : null);
  }
  const left = journey.stage === 'Back' ? journey.km : journey.road - journey.km;
  const seenBy = !journey.heard ? 'At the gate, ' : journey.byHand ? 'Said by hand, ' : '';
  return lines(
    ['Seen', [seenBy, clockTime(journey.seen), h('small', {}, until(journey.seen)), isLive(trip) ? h('small', { class: 'livenow' }, 'Live') : null]],
    ['Going', 'Back'].includes(journey.stage) ? ['Still to go', `${Math.round(left)} km`] : null,
    journey.stage === 'Going' ? [`In ${journey.town}`, ['About ', clockTime(journey.arrives), h('small', {}, until(journey.arrives))]] : null,
    journey.stage === 'Back' ? ['At school', ['About ', clockTime(journey.arrives), h('small', {}, until(journey.arrives))]] : null,
    journey.stage === 'There' ? ['Must leave', `By ${whenIn(journey.leaveBy)}`, journey.tooLate ? 'late' : ''] : null,
    ['Back by', when(trip.returnBy), trip.status === 'Overdue' ? 'late' : '']);
}

/* A button that shows the place in the Google Maps app, or on Google's website. It needs no key. */
export function googleLink({ journey }) {
  const place = new URLSearchParams({ api: 1, query: `${journey.lat},${journey.lng}` });
  return h('a', { class: 'button plain', href: `https://www.google.com/maps/search/?${place}`, target: '_blank', rel: 'noopener' }, 'Open in Google Maps');
}

/* What is wrong, or worth knowing. Returns a list of notes, the most important first. */
export function warnings(trip) {
  const { journey } = trip;
  const name = firstName(trip);
  const found = [];
  if (trip.status === 'Overdue') found.push([`${trip.late} late`, `${name} was due back ${whenIn(trip.returnBy)}.`, true]);
  else if (journey.tooLate) found.push(['Will be late', `The road from here to school takes about ${lengthOf(journey.wayBack)}, and ${name} is due back ${whenIn(trip.returnBy)}.`, true]);
  if (!trip.sharing && journey.heard) found.push(['Location switched off', journey.byHand ? `${name} typed this place. No phone has measured it.` : `This is the last place that ${name}’s phone sent.`]);
  else if (!trip.sharing) found.push(['Location not switched on', `Only the gate has seen ${name}. The times below are worked out from there.`]);
  else if (isQuiet(trip)) found.push([`No news for ${lengthOf(now() - journey.seen)}`, 'The phone may be locked, or without a network. A phone sends its place only while the exeat page is open on it.']);
  if (journey.offRoad) found.push(['Not on the usual road', 'There can be a good reason, such as another bus route.']);
  return found;
}

export function warningNotes(trip) {
  return warnings(trip).map(([title, text, isBad]) => h('div', { class: `notice${isBad ? ' bad' : ''}` }, h('b', {}, title), h('p', {}, text)));
}
