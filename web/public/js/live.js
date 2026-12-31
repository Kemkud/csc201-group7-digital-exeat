/*
 * live.js
 * Keeps a line open to the server. The server says "changed" the moment somebody approves,
 * scans or cancels something, and "moved 12" when the student of exeat 12 has a new place.
 */
import { copy } from './ui.js';

/*
 * onNews gets what the server says, and "open" each time the line has just been opened.
 * isWanted says if the page still needs the line. key: the guardian's key, if there is one.
 */
export function listen(onNews, isWanted, key = null) {
  const address = `${location.origin.replace('http', 'ws')}/api/live${copy !== null ? `?copy=${copy}` : ''}`;
  const line = key ? new WebSocket(address, ['exeat', key]) : new WebSocket(address);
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
    if (isWanted()) setTimeout(() => listen(onNews, isWanted, key), 3000 + Math.random() * 4000);
  }

  line.onopen = () => onNews('open');               // something may have changed before the line was open
  line.onmessage = ({ data }) => {
    heard = Date.now();
    if (data !== 'pong') onNews(data);
  };
  line.onclose = again;
}

/* Runs some work soon, but not more often than once in so many milliseconds. */
export function calmly(work, pause) {
  let last = 0;
  let waiting = null;
  return () => {
    if (waiting !== null) return;
    waiting = setTimeout(() => {
      waiting = null;
      last = Date.now();
      work();
    }, Math.max(60, last + pause - Date.now()));
  };
}
