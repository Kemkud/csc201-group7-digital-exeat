/*
 * gate.js
 * The page for security at the main gate, which agrees last: scan the QR code or type the
 * PIN, check the ID card, then approve the exit or let the student in. This is the yellow copy.
 */
import { ask, clockTime, dayName, field, goingTo, h, keep, lines, lock, say, serial, signatures, stamp, when } from './ui.js';

export function gatePage(place, refresh, hold) {
  const desk = h('div', { class: 'column' });
  const count = h('p', { class: 'count' });
  const moves = h('div', { class: 'rows' });
  place.append(h('div', { class: 'two' }, desk, h('section', {}, h('h2', {}, 'Last movements'), count, moves)));

  let pin = '';
  let camera = null;                                // the open camera, if there is one
  let digits = null;                                // where the typed PIN is shown
  let officer = '';                                 // the name of whoever is at the gate

  /* ---- The start: scan, type, or search ---- */

  function start() {
    closeCamera();
    pin = '';
    digits = h('output', { class: 'digits', 'aria-label': 'PIN typed so far' });
    const matric = h('input', { type: 'text', required: true, maxlength: 15, autocapitalize: 'characters', autocomplete: 'off', placeholder: 'CSC/24/0101' });
    const search = h('form', { class: 'more', hidden: true, onsubmit: (event) => { event.preventDefault(); look({ matric: matric.value }); } },
      field('Matric number', matric),
      h('button', { class: 'button' }, 'Find the pass'));
    const lost = h('button', { class: 'link', onclick: () => { search.hidden = false; lost.remove(); matric.focus(); } }, 'Lost PIN? Search by matric number');
    const keys = ['1', '2', '3', '4', '5', '6', '7', '8', '9', 'Clear', '0', 'Delete'];

    desk.replaceChildren(h('div', { class: 'slip gate' },
      h('header', {}, h('h2', {}, 'Check a pass')),
      h('button', { class: 'button big', onclick: openCamera }, 'Scan the QR code'),
      h('p', { class: 'or' }, 'or type the PIN'),
      digits,
      h('div', { class: 'keys' }, keys.map((key) =>
        h('button', { class: key.length > 1 ? 'key word' : 'key', onclick: () => press(key) }, key))),
      h('div', { class: 'buttons' }, lost, search)));
    showDigits();
  }

  function showDigits() {
    digits.replaceChildren(...Array.from({ length: 6 }, (_, i) => h('span', { class: i < pin.length ? 'filled' : '' }, pin[i] ?? '')));
  }

  function press(key) {
    if (key === 'Clear') pin = '';
    else if (key === 'Delete') pin = pin.slice(0, -1);
    else if (pin.length < 6) pin += key;
    showDigits();
    if (pin.length === 6) look({ pin });
  }

  /* A keyboard works too, and so does a USB scanner, which types like a keyboard. */
  document.addEventListener('keydown', (event) => {
    if (!digits?.isConnected || event.target.matches('input') || event.ctrlKey || event.metaKey || event.altKey) return;
    if (/^\d$/.test(event.key)) press(event.key);
    else if (event.key === 'Backspace') press('Delete');
  });

  /* ---- The camera ---- */

  /* Returns a function that finds a QR code in the video. Some browsers have one built in. */
  async function makeReader(video) {
    if ('BarcodeDetector' in window && (await BarcodeDetector.getSupportedFormats()).includes('qr_code')) {
      const detector = new BarcodeDetector({ formats: ['qr_code'] });
      return async () => (await detector.detect(video))[0]?.rawValue ?? '';
    }
    if (!window.jsQR) {
      await new Promise((resolve, reject) => {
        document.head.append(h('script', { src: '/lib/jsQR.js', onload: resolve, onerror: reject }));
      });
    }
    const canvas = document.createElement('canvas');
    const pen = canvas.getContext('2d', { willReadFrequently: true });
    return async () => {
      const scale = Math.min(1, 640 / Math.max(video.videoWidth, video.videoHeight));
      canvas.width = Math.round(video.videoWidth * scale);
      canvas.height = Math.round(video.videoHeight * scale);
      pen.drawImage(video, 0, 0, canvas.width, canvas.height);
      const picture = pen.getImageData(0, 0, canvas.width, canvas.height);
      return window.jsQR(picture.data, picture.width, picture.height, { inversionAttempts: 'dontInvert' })?.data ?? '';
    };
  }

  async function openCamera() {
    let stream;
    try {
      stream = await navigator.mediaDevices.getUserMedia({ video: { facingMode: 'environment', width: { ideal: 1280 } }, audio: false });
    } catch (error) {
      say(error.name === 'NotAllowedError'
        ? 'The camera is blocked. Allow it in your browser, or type the PIN.'
        : 'No camera was found. Type the PIN.', true);
      return;
    }

    const video = h('video', { playsinline: true });
    video.muted = true;
    video.srcObject = stream;
    const hint = h('p', { class: 'hint', role: 'status' }, 'Point the camera at the code on the student’s phone.');
    camera = { stream };
    const mine = camera;
    digits = null;
    desk.replaceChildren(h('div', { class: 'slip gate' },
      h('header', {}, h('h2', {}, 'Scan the QR code')),
      h('div', { class: 'viewer' }, video),
      hint,
      h('div', { class: 'buttons' }, h('button', { class: 'button plain', onclick: start }, 'Type the PIN'))));

    try {
      await video.play();
      const read = await makeReader(video);
      while (camera === mine) {
        const text = video.readyState >= 2 ? await read() : '';
        if (camera !== mine) return;
        if (/^\d{6}$/.test(text)) {
          navigator.vibrate?.(60);
          look({ pin: text });
          return;
        }
        if (text) hint.textContent = 'That is not an exeat code. Ask for the code on the student’s pass.';
        await new Promise((resolve) => setTimeout(resolve, 120));
      }
    } catch {
      if (camera === mine) {
        say('The camera stopped. Type the PIN.', true);
        start();
      }
    }
  }

  function closeCamera() {
    camera?.stream.getTracks().forEach((track) => track.stop());
    camera = null;
  }

  /* ---- The answer ---- */

  async function look(fields) {
    const answer = await ask('look', fields);
    closeCamera();
    digits = null;
    if (!answer.ok) {
      desk.replaceChildren(h('div', { class: 'slip gate stop' },
        h('header', {}, h('h2', {}, answer.offline ? 'No network' : 'No pass found')),
        h('p', { class: 'big' }, answer.message),
        h('div', { class: 'buttons' }, h('button', { class: 'button', onclick: start }, 'Try again'))));
      focusFirst();
      return;
    }
    showPass(answer);
  }

  function showPass({ pass: e, can, message }) {
    const title = { out: 'Final approval', in: 'Let in?', '': 'Do not let out' }[can];
    const boxes = can === 'out' ? signatures(e.steps, 'You decide now') : null;
    const advice = can ? h('p', { class: 'note' }, 'Check the ID card. The name and the face must match.') : null;
    const buttons = h('div', { class: 'buttons' },
      can ? h('button', { class: 'button big', onclick: (event) => record(event.currentTarget) }, can === 'out' ? 'Approve exit' : 'Let in') : null,
      h('button', {
        class: can ? 'button plain' : 'button',
        onclick: () => {
          if (can) say('Nothing was recorded. Ask Student Affairs who this is.');
          start();
        },
      }, can ? 'ID does not match' : 'Next student'));

    desk.replaceChildren(h('div', { class: `slip gate${can ? '' : ' stop'}` },
      h('header', {}, h('h2', {}, title), serial(e.id)),
      h('p', { class: 'who' }, e.name),
      h('p', { class: 'id' }, `${e.matric}, ${e.hall}`),
      lines(
        ['Exeat', `${e.type}, to ${goingTo(e)}`],
        can === 'in' ? ['Left', when(e.exitTime)] : ['Leaves', when(e.leaveAt)],
        ['Back by', when(e.returnBy), e.late ? 'late' : ''],
        e.late ? ['Late by', e.late, 'late'] : null,
        can === 'out' ? ['Location', e.sharing ? 'Shared on this trip' : 'Not shared. Ask the student to press “Share my location”.'] : null),
      boxes,
      message ? h('p', { class: 'big' }, message) : null,
      advice,
      buttons));
    focusFirst();

    async function record(button) {
      await lock(button, async () => {
        hold(1200);
        const answer = await ask(can, { id: e.id });
        if (answer.ok) {
          const word = can === 'out' ? 'Out' : e.late ? 'Returned late' : 'Returned';
          boxes?.replaceWith(signatures([...e.steps.slice(0, 2), { place: 'Main gate', state: 'done', by: officer, when: answer.when }]));
          advice.replaceWith(h('div', { class: 'signed', role: 'status' }, h('p', { class: 'big' }, answer.message), stamp(word, clockTime(answer.when), true)));
          buttons.replaceChildren(h('button', { class: 'button big', onclick: start }, 'Next student'));
          focusFirst();
        } else {
          hold(0);
          say(answer.message, true);
        }
        await refresh();
      });
    }
  }

  function focusFirst() {
    desk.querySelector('.button')?.focus({ preventScroll: true });
  }

  start();
  return {
    update(data) {
      officer = data.me.name;
      count.textContent = `${data.outNow} ${data.outNow === 1 ? 'student is' : 'students are'} out${data.overdue ? `, ${data.overdue} overdue` : ''}.`;
      keep(moves, data.moves, (move) => h('article', { class: 'row' },
        h('div', {}, h('b', {}, move.name), h('p', {}, move.matric)),
        h('div', { class: 'right' },
          h('b', { class: move.late ? 'badline' : '' }, `${move.out ? 'Out' : move.late ? 'In, late' : 'In'} ${clockTime(move.when)}`),
          h('p', {}, dayName(move.when)))), (move) => `${move.matric} ${move.when} ${move.out}`);
    },
  };
}
