/*
 * worker.js
 * The host of the website, written in JavaScript because that is what Cloudflare runs.
 * It only does what C cannot do on the web: receive requests, keep the files, and
 * send messages to guardians. Every rule and every answer comes from the C code,
 * which web/build.sh turns into exeat.wasm.
 */
import { DurableObject } from 'cloudflare:workers';
import exeat from './exeat.wasm';

const LONGEST_FORM = 8000;                          // letters in one request
const LONGEST_SESSION = 14 * 24 * 3600;             // seconds, the same as in actions.c
const PRACTICE_LIFE = 7 * 24 * 3600 * 1000;         // a practice copy is deleted after a quiet week
const MOST_LISTENERS = 300;                         // open pages that hear about changes at once
const PRIVATE_FILES = ['sessions.txt', 'guesses.txt'];

/* ---- One school: its files, and the C code that works with them ---- */

export class School extends DurableObject {
  constructor(ctx, env) {
    super(ctx, env);
    this.c = null;                                  // the running C code
    this.changed = false;                           // true when C has saved a record
    this.moved = new Set();                         // the trips that have a new place
    this.alarmAt = 0;
    this.sending = false;
    ctx.setWebSocketAutoResponse(new WebSocketRequestResponsePair('ping', 'pong'));
  }

  hasFiles() {
    return this.ctx.storage.sql.exec("SELECT 1 FROM sqlite_master WHERE name = 'files'").toArray().length > 0;
  }

  /* Reads a text that C has written in its memory. */
  textAt(place) {
    const memory = new Uint8Array(this.c.memory.buffer);
    return new TextDecoder().decode(memory.subarray(place, memory.indexOf(0, place)));
  }

  /* Writes a text into the memory of C. Returns its length, or -1 if it does not fit. */
  putText(place, text, room) {
    const bytes = new TextEncoder().encode(text);
    if (bytes.length >= room) return -1;
    const memory = new Uint8Array(this.c.memory.buffer);
    memory.set(bytes, place);
    memory[place + bytes.length] = 0;
    return bytes.length;
  }

  /* Starts the C code, unless it is running already. */
  open(practice) {
    if (this.c) return;
    const sql = this.ctx.storage.sql;
    const host = {
      read: (name, place, room) => {
        const rows = sql.exec('SELECT text FROM files WHERE name = ?', this.textAt(name)).toArray();
        return rows.length === 0 ? -1 : this.putText(place, rows[0].text, room);
      },
      write: (name, text) => {
        const file = this.textAt(name);
        sql.exec('INSERT OR REPLACE INTO files (name, text, saved) VALUES (?, ?, ?)', file, this.textAt(text), Date.now());
        const trip = file.match(/^trail-(\d+)\.txt$/);
        if (trip) this.moved.add(trip[1]);
        else if (!PRIVATE_FILES.includes(file)) this.changed = true;
        return 1;
      },
      delete: (name) => {
        sql.exec('DELETE FROM files WHERE name = ?', this.textAt(name));
      },
      random: (place, count) => {
        crypto.getRandomValues(new Uint8Array(this.c.memory.buffer, place, count));
      },
    };
    const clock = {
      clock_time_get: (id, precision, place) => {
        new DataView(this.c.memory.buffer).setBigUint64(place, BigInt(Date.now()) * 1000000n, true);
        return 0;
      },
    };

    sql.exec('CREATE TABLE IF NOT EXISTS files (name TEXT PRIMARY KEY, text TEXT NOT NULL, saved INTEGER NOT NULL)');
    this.practice = practice;
    this.c = new WebAssembly.Instance(exeat, { host, wasi_snapshot_preview1: clock }).exports;
    this.c._initialize();
    if (this.c.start(practice ? 1 : 0) !== 1) {
      this.c = null;
      throw new Error('A saved file is damaged.');
    }
  }

  /* Runs some work in C. If it breaks, C starts again from the saved files next time. */
  safely(practice, work) {
    try {
      this.open(practice);
      const result = work();
      this.afterwards();
      return result;
    } catch (error) {
      this.c = null;
      throw error;
    }
  }

  /* After every request: tell the open pages, plan the next check, send the messages. */
  afterwards() {
    // A page hears only that something is new, never what it is. Then it asks for it.
    if (this.changed) {
      this.tellPages('changed');
      if (!this.practice) this.ctx.waitUntil(this.sendMessages());
    } else if (this.moved.size > 0) {
      this.tellPages(`moved ${[...this.moved].join(' ')}`);
    }
    this.changed = false;
    this.moved.clear();

    let when = this.c.nextTick() * 1000;
    if (this.practice) {
      const { saved } = this.ctx.storage.sql.exec('SELECT MAX(saved) AS saved FROM files').one();
      when = when === 0 ? saved + PRACTICE_LIFE : Math.min(when, saved + PRACTICE_LIFE);
    }
    if (when !== 0 && when !== this.alarmAt) {
      this.alarmAt = when;
      this.ctx.storage.setAlarm(Math.max(when, Date.now() + 1000));
    }
  }

  tellPages(news) {
    for (const page of this.ctx.getWebSockets()) {
      try {
        page.send(news);
      } catch {
        // This page has just been closed.
      }
    }
  }

  /* Creates a new practice copy. */
  begin() {
    this.safely(true, () => {});
  }

  /* Answers one request from a page. form is the text that the page sent. */
  ask(form, practice) {
    if (practice && !this.hasFiles()) {
      return { status: 404, body: '{"ok":false,"gone":true,"message":"This practice copy has ended. Start a new one."}', token: '', isFile: false };
    }
    return this.safely(practice, () => {
      if (this.putText(this.c.input(), form, this.c.inputSize()) === -1) {
        return { status: 413, body: '{"ok":false,"message":"That is too long."}', token: '', isFile: false };
      }
      const status = this.c.answer();
      return {
        status,
        body: this.textAt(this.c.output()),
        token: this.textAt(this.c.token()),
        isFile: this.c.isFile() === 1,
      };
    });
  }

  /* Cloudflare calls this at the time that afterwards() has planned. */
  alarm() {
    this.alarmAt = 0;
    if (!this.hasFiles()) return;
    const isPractice = this.ctx.storage.sql.exec("SELECT saved FROM files WHERE name = 'practice.txt'").toArray().length > 0;
    if (isPractice) {
      const { saved } = this.ctx.storage.sql.exec('SELECT MAX(saved) AS saved FROM files').one();
      if (Date.now() >= saved + PRACTICE_LIFE) {
        this.c = null;
        for (const page of this.ctx.getWebSockets()) page.close(1000, 'ended');
        return this.ctx.storage.deleteAll();
      }
    }
    this.safely(isPractice, () => this.c.tick());
  }

  /* An open page listens here, so it hears about every change at once. */
  fetch(request) {
    const listeners = this.ctx.getWebSockets();
    if (listeners.length >= MOST_LISTENERS) listeners[0].close(1000, 'busy');
    const [page, server] = Object.values(new WebSocketPair());
    this.ctx.acceptWebSocket(server);
    const headers = request.headers.has('Sec-WebSocket-Protocol') ? { 'Sec-WebSocket-Protocol': 'exeat' } : {};
    return new Response(null, { status: 101, webSocket: page, headers });
  }

  webSocketClose(page) {
    page.close();
  }

  /* Sends the messages that are waiting, one after another. */
  async sendMessages() {
    if (this.sending || !(this.env.RESEND_API_KEY || this.env.TERMII_API_KEY)) return;
    this.sending = true;
    try {
      while (true) {
        this.open(false);
        const id = this.c.nextNotice();
        if (id === 0) break;
        const sent = await sendToGuardian(JSON.parse(this.textAt(this.c.output())), this.env);
        this.open(false);
        this.c.noticeDone(id, sent ? 1 : 0);
      }
    } finally {
      this.sending = false;
    }
  }
}

/* ---- Messages to guardians. They need keys that only the owner of the site has. ---- */

/* Sends one message by email and SMS, whichever is set up. Returns true if one worked. */
async function sendToGuardian(notice, env) {
  const results = await Promise.allSettled([sendEmail(notice, env), sendSms(notice, env)]);
  for (const result of results) {
    if (result.status === 'rejected') console.error('A message was not sent:', result.reason.message);
  }
  return results.some((result) => result.value === true);
}

async function sendEmail(notice, env) {
  if (!env.RESEND_API_KEY || !env.MAIL_FROM || notice.email === '') return false;
  const answer = await fetch('https://api.resend.com/emails', {
    method: 'POST',
    headers: {
      'Authorization': `Bearer ${env.RESEND_API_KEY}`,
      'Content-Type': 'application/json',
      'Idempotency-Key': `exeat-${notice.when}-${notice.id}`,     // the same message never goes out twice
    },
    body: JSON.stringify({ from: env.MAIL_FROM, to: [notice.email], subject: `Exeat of ${notice.student}`, text: notice.text }),
  });
  if (!answer.ok) throw new Error(`Email: ${answer.status}`);
  return true;
}

async function sendSms(notice, env) {
  if (!env.TERMII_API_KEY || !env.TERMII_URL || !env.TERMII_SENDER) return false;
  const answer = await fetch(`${env.TERMII_URL}/api/sms/send`, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({
      api_key: env.TERMII_API_KEY,
      from: env.TERMII_SENDER,
      to: `234${notice.phone.slice(1)}`,            // 08012345678 becomes 2348012345678
      sms: notice.text,
      type: 'plain',
      channel: env.TERMII_CHANNEL || 'dnd',
    }),
  });
  if (!answer.ok) throw new Error(`SMS: ${answer.status}`);
  return true;
}

/* ---- The door: every request to /api comes in here ---- */

export default {
  async fetch(request, env) {
    const url = new URL(request.url);

    // Only our own pages may talk to us. Other websites are refused.
    if (request.headers.get('Origin') !== url.origin) return answerJson(403, 'Open the website itself.');

    if (url.pathname === '/api/live') return listen(request, url, env);
    if (request.method !== 'POST') return answerJson(405, 'Use the pages of this website.');
    if (url.pathname === '/api/practice') return beginPractice(request, env);
    if (url.pathname === '/api/map') return mapKey(env);
    if (url.pathname === '/api/ask') return ask(request, env);
    return answerJson(404, 'There is nothing here.');
  },
};

/* The real website is one school. Every practice copy is a school of its own. */
function findSchool(env, copy) {
  return env.SCHOOL.get(env.SCHOOL.idFromName(copy ? `practice ${copy}` : 'real'));
}

const isCopy = (copy) => /^[a-z0-9]{12}$/.test(copy);

function answerJson(status, message) {
  return Response.json({ ok: false, message }, { status, headers: { 'Cache-Control': 'no-store' } });
}

/* Returns false when too many requests come from one network. A whole class can share one. */
async function isPatient(request, limit) {
  const { success } = await limit.limit({ key: request.headers.get('CF-Connecting-IP') ?? '' });
  return success;
}

function readCookie(request) {
  const cookie = request.headers.get('Cookie') ?? '';
  return cookie.match(/(?:^|;\s*)session=([0-9a-f]{64})(?:;|$)/)?.[1] ?? '';
}

/* Compares two texts in a time that gives no hint about where they differ. */
async function isSame(a, b) {
  const hash = async (text) => new Uint8Array(await crypto.subtle.digest('SHA-256', new TextEncoder().encode(text)));
  const [first, second] = [await hash(a), await hash(b)];
  return first.reduce((difference, byte, i) => difference | (byte ^ second[i]), 0) === 0;
}

/*
 * Gives a page the key for Google's map, or an empty text if there is none. The browser
 * needs the key, so it can never be a secret. It is not in the repository all the same,
 * because it belongs to the person who hosts the website.
 */
function mapKey(env) {
  return Response.json({ ok: true, key: (env.GOOGLE_MAPS_KEY ?? '').trim() }, { headers: { 'Cache-Control': 'no-store' } });
}

async function beginPractice(request, env) {
  if (!(await isPatient(request, env.PRACTICE_LIMIT))) return answerJson(429, 'Too many practice copies. Wait one minute.');
  const letters = 'abcdefghijkmnpqrstuvwxyz23456789';           // 32 signs that are easy to tell apart
  const copy = [...crypto.getRandomValues(new Uint8Array(12))].map((byte) => letters[byte % 32]).join('');
  await findSchool(env, copy).begin();
  return Response.json({ ok: true, copy }, { headers: { 'Cache-Control': 'no-store' } });
}

async function ask(request, env) {
  if (Number(request.headers.get('Content-Length')) > LONGEST_FORM) return answerJson(413, 'That is too long.');
  const sent = await request.text();
  if (sent.length > LONGEST_FORM) return answerJson(413, 'That is too long.');
  const form = new URLSearchParams(sent);
  const action = form.get('action');
  const copy = form.get('copy');

  // These are filled in here, so a page can never choose them.
  for (const name of ['token', 'from', 'keyOk', 'copy', 'page']) form.delete(name);
  const guardianPage = `${new URL(request.url).origin}/track`;

  if (copy !== null) {
    if (!isCopy(copy)) return answerJson(404, 'There is no such practice copy.');
    form.set('page', `${guardianPage}?copy=${copy}`);
    return send(await findSchool(env, copy).ask(form.toString(), true));
  }

  form.set('page', guardianPage);

  form.set('token', readCookie(request));
  if (action === 'login' || action === 'setup') {
    if (!(await isPatient(request, env.LOGIN_LIMIT))) return answerJson(429, 'Too many tries. Wait one minute.');
    form.set('from', request.headers.get('CF-Connecting-IP') ?? '');
  }
  if (action === 'setup') {
    if (!env.SETUP_KEY) return answerJson(403, 'Set-up is closed. The owner of this website must add a set-up key first.');
    form.set('keyOk', (await isSame(form.get('key') ?? '', env.SETUP_KEY)) ? '1' : '0');
    form.delete('key');
  }
  return send(await findSchool(env).ask(form.toString(), false));
}

/* Sends an answer from C to the browser. The token goes in a cookie that pages cannot read. */
function send(answer) {
  const headers = new Headers({ 'Cache-Control': 'no-store', 'X-Content-Type-Options': 'nosniff' });
  if (answer.token !== '') {
    const [value, life] = answer.token === '-' ? ['', 0] : [answer.token, LONGEST_SESSION];
    headers.set('Set-Cookie', `session=${value}; Path=/api; Max-Age=${life}; HttpOnly; Secure; SameSite=Strict`);
  }
  if (answer.isFile) {
    headers.set('Content-Type', 'text/csv; charset=utf-8');
    return new Response(`\uFEFF${answer.body}`, { headers });   // the first sign tells Excel that this is UTF-8
  }
  headers.set('Content-Type', 'application/json; charset=utf-8');
  return new Response(answer.body, { status: answer.status, headers });
}

/* Lets a page listen: somebody who is logged in, a practice copy, or a guardian with a key. */
async function listen(request, url, env) {
  if (request.headers.get('Upgrade') !== 'websocket') return answerJson(426, 'This address is for open pages.');
  const copy = url.searchParams.get('copy');
  if (copy !== null && !isCopy(copy)) return answerJson(404, 'There is no such practice copy.');
  const school = findSchool(env, copy);
  const key = request.headers.get('Sec-WebSocket-Protocol')?.match(/^exeat, ([\w-]{22})$/)?.[1];
  const hello = copy !== null ? 'action=people' : key ? `action=track&key=${key}` : `action=hello&token=${readCookie(request)}`;
  const { status } = await school.ask(hello, copy !== null);
  return status === 200 ? school.fetch(request) : answerJson(status, 'Log in first.');
}
