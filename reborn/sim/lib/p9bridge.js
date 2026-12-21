// p9bridge.js - the PC's end of the Hydra's 9P (docs/design/plans/9P.md): a 9P client on the PC (Linux's mount, a
// test's ninep.js client) sends its T-messages here; each goes to the Hydra in a frame (lib/pcproto.js's, type '9'),
// one at a time, and the R-message the Hydra's exportfs answers with goes back to the client.  The Hydra's messages
// are 240 bytes at most (HYDRA_MSIZE: a frame's bytes are counted in a byte), and a client's are as big as its msize
// (Linux's is 4096 at least), so the bridge has two: its client's, the smaller of what it asks and MSIZE_MAX, and the
// Hydra's; a Tread's count is cut to the Hydra's, a Twrite sent in pieces one after another (and answered once, with
// their count), a Tversion sent with the Hydra's msize and answered with the client's, any other message too big for
// the Hydra answered with an Rerror here.  A Tflush of a message not sent yet takes it out (Rflush at once); of the
// message out, it's answered after that message's answer; nothing is flushed on the Hydra, which does one at a time.
//   Resends: no answer in its time (wait seconds, and the frames' bytes both ways at the line's rate) and the frame
// goes again, TRIES in all; a frame of the Hydra's that came damaged, or its N (the frame reached it damaged), is a
// try at once; its W (the frame came again while its answer is still being made) is a wait without a try.  The
// Hydra keeps its last answer and gives it again for the same frame (its tag and CRC), so nothing's done twice.  When
// the tries run out, the client gets an Rerror from here (NO_ANSWER) and the log says so.
//   One client at a time; when it goes, a Tversion to the Hydra closes what its exportfs had open for it.
// No Node.js in createBridge (it's given the time, now() in seconds, and sendFrame(bytes): a frame's bytes to the
// line); listenTcp(bridge, spec, opt) is Node.js's: a TCP port its client connects to.
//
// createBridge({ sendFrame, now, log, baud, wait }) gives { frame(f): a frame from the Hydra ({ type, tag, payload }:
// '9', 'N', 'W'), bad(f): one that came damaged, tick(): its time looked at, connect(client) -> { message(bytes),
// close() } (client.send(bytes): the bridge's answers), busy(), stats, report() }
'use strict';
const N = require('./ninep.js');
const P = require('./pcproto.js');

const T_9P = 0x39, T_9NAK = 0x4E, T_9WAIT = 0x57;         // The frames: '9' a 9P message; the Hydra's N and W
const HYDRA_MSIZE = 240;                                  // The Hydra's messages at most (cons's P9_MAX)
const MSIZE_MAX = 8192;                                   // The client's at most
const MSIZE_MIN = 256;                                    //   and at least (every answer fits: lib9p's floor)
const TRIES = 3;
const NO_ANSWER = 'the Hydra doesn\'t answer: is exportfs running?';
const TOO_BIG = 'File name too long';                     // (A message the Hydra can't take: a walk past PATH_MAX)
const isNine = type => type === T_9P || type === T_9NAK || type === T_9WAIT;

function createBridge({ sendFrame, now, log = () => {}, baud = 9600, wait = 2 }) {
  const stats = { messages: 0, frames: 0, resends: 0, waits: 0, naks: 0, damaged: 0, failed: 0, stale: 0, refused: 0 };
  const queue = [];
  let client = null, cur = null, ftag = 0, clientMsize = MSIZE_MAX;

  const reply = (job, bytes) => {
    if (!job.client) return;
    try { log('< ' + N.summary(N.unpack(bytes))); } catch (e) { log('< (' + e.message + ')'); }
    job.client.send(bytes);
    for (const t of job.flushes || []) job.client.send(N.pack({ type: 'Rflush', tag: t }));
  };
  const rerror = (tag, ename) => N.pack({ type: 'Rerror', tag, ename });

  // ---- The jobs: a client's message, and the Hydra's messages that do it.  first() the Hydra's first message (or
  // { now: bytes }, the client's answer without one); answer(R bytes) the next of the Hydra's, or { done: bytes }
  function makeJob(bytes, cl) {
    const pk = N.peek(bytes), job = { client: cl, tag: pk.tag, type: pk.type, flushes: [] };
    const max = HYDRA_MSIZE;
    if (pk.type === 'Tversion') {
      const m = N.unpack(bytes);
      if (m.msize < MSIZE_MIN) { job.first = () => ({ now: rerror(m.tag, 'version: message size too small') }); return job; }
      job.first = () => N.pack({ type: 'Tversion', tag: N.NOTAG, msize: max, version: m.version });
      job.answer = r => {
        const a = N.unpack(r);
        if (a.type !== 'Rversion') return { done: r };
        clientMsize = Math.max(Math.min(m.msize, MSIZE_MAX), 0);
        return { done: N.pack({ type: 'Rversion', tag: m.tag, msize: clientMsize, version: a.version }) };
      };
    } else if (pk.type === 'Tread') {
      const m = N.unpack(bytes);
      job.first = () => N.pack(Object.assign({}, m, { count: Math.min(m.count, max - 11) }));
      job.answer = r => ({ done: r });
    } else if (pk.type === 'Twrite') {
      const m = N.unpack(bytes), piece = max - 23;
      let at = 0, sent = 0;
      const next = () => { sent = Math.min(piece, m.data.length - at); return N.pack({ type: 'Twrite', tag: m.tag, fid: m.fid, offset: m.offset + at, data: m.data.subarray(at, at + sent) }); };
      job.first = next;
      job.answer = r => {
        const a = N.unpack(r);
        if (a.type !== 'Rwrite') return { done: at ? N.pack({ type: 'Rwrite', tag: m.tag, count: at }) : r };   // (An error: the first's, or what was written before it)
        at += a.count;
        if (a.count < sent || at >= m.data.length) return { done: N.pack({ type: 'Rwrite', tag: m.tag, count: at }) };
        return next();
      };
    } else {
      job.first = () => bytes.length > max ? { now: rerror(pk.tag, TOO_BIG) } : bytes;
      job.answer = r => ({ done: r });
    }
    return job;
  }

  // ---- The message out: a frame, its tag the next, its time from now
  function deadline(len) { return now() + wait + (len + 12 + HYDRA_MSIZE + 12) * 10 / baud; }
  function send(bytes) {
    ftag = ftag % 255 + 1;
    cur.ftag = ftag; cur.bytes = bytes; cur.tries = 1; cur.deadline = deadline(bytes.length);
    stats.frames++;
    sendFrame(P.encode(T_9P, ftag, bytes));
  }
  function resend(why) {
    if (!cur) return;
    if (++cur.tries > TRIES) { fail(); return; }
    stats.resends++;
    log('again (' + why + '): try ' + cur.tries + ' of ' + TRIES);
    cur.deadline = deadline(cur.bytes.length);
    sendFrame(P.encode(T_9P, cur.ftag, cur.bytes));
  }
  function fail() {
    stats.failed++;
    log(NO_ANSWER);
    const job = cur.job;
    cur = null;
    reply(job, rerror(job.tag, NO_ANSWER));
    pump();
  }
  // The next job, if none is out
  function pump() {
    while (!cur && queue.length) {
      const job = queue.shift(), first = job.first();
      if (first.now) { reply(job, first.now); continue; }
      cur = { job };
      send(first);
    }
  }
  function finish(r) {
    const job = cur.job, next = job.answer(r);
    if (next.done) { cur = null; reply(job, next.done); pump(); }
    else send(next);
  }

  const b = {
    stats,
    busy: () => !!cur || queue.length > 0,
    // A frame from the Hydra: the answer to the message out (its tag), or a W or N for it; another's is old
    frame(f) {
      if (!cur || f.tag !== cur.ftag) { stats.stale++; return; }
      if (f.type === T_9WAIT) { stats.waits++; if (cur.tries > 1) cur.tries--; cur.deadline = deadline(cur.bytes.length); return; }   // (The resend's try given back)
      if (f.type === T_9NAK) { stats.naks++; resend('it reached the Hydra damaged'); return; }
      let ok = true;
      try { N.peek(f.payload) && N.unpack(f.payload); } catch (e) { ok = false; }
      if (!ok) { stats.damaged++; resend('the Hydra\'s answer is not 9P'); return; }
      finish(Uint8Array.from(f.payload));
    },
    bad() { stats.damaged++; if (cur) resend('the Hydra\'s answer came damaged'); },
    tick() { if (cur && now() > cur.deadline) resend('no answer in time'); },
    // A client: its messages, whole, to message(); the bridge's answers to client.send
    connect(cl) {
      if (client) { stats.refused++; return null; }
      client = cl; clientMsize = MSIZE_MAX;
      log('a 9P client');
      return {
        message(bytes) {
          if (client !== cl) return;
          stats.messages++;
          let pk;
          try { pk = N.peek(bytes); N.unpack(bytes); } catch (e) { log('> a message that isn\'t 9P (' + e.message + '): the client\'s gone'); this.close(); if (cl.close) cl.close(); return; }
          log('> ' + N.summary(N.unpack(bytes)));
          if (pk.type === 'Tflush') {                     // (Not sent: of a message waiting, or the one out)
            const old = N.unpack(bytes).oldtag, k = queue.findIndex(j => j.tag === old);
            if (k >= 0) { queue.splice(k, 1); reply({ client: cl }, N.pack({ type: 'Rflush', tag: pk.tag })); }
            else if (cur && cur.job.tag === old && cur.job.client) cur.job.flushes.push(pk.tag);
            else reply({ client: cl }, N.pack({ type: 'Rflush', tag: pk.tag }));
            return;
          }
          queue.push(makeJob(Uint8Array.from(bytes), cl));
          pump();
        },
        close() {
          if (client !== cl) return;
          client = null;
          log('the 9P client has gone: the Hydra\'s fids closed (Tversion)');
          queue.length = 0;
          if (cur) cur.job.client = null;
          const reset = makeJob(N.pack({ type: 'Tversion', tag: N.NOTAG, msize: HYDRA_MSIZE, version: '9P2000' }), null);
          queue.push(reset);
          pump();
        },
      };
    },
    report: () => '9P: ' + stats.messages + ' message(s), ' + stats.frames + ' frame(s) to the Hydra, ' + stats.resends + ' sent again, ' +
      stats.naks + ' it had damaged, ' + stats.damaged + ' damaged on the way back, ' + stats.waits + ' wait(s), ' + stats.failed + ' unanswered',
  };
  return b;
}

// A TCP port for the bridge's client (Node.js's): spec "PORT" (localhost's) or "HOST:PORT".  The client's bytes are
// cut into messages by their size; a second client while there's one is refused.  opt.log(line), opt.ready(address)
function listenTcp(bridge, spec, opt = {}) {
  const net = require('net');
  const m = String(spec).match(/^(?:(.*):)?(\d+)$/);
  if (!m) throw new Error('--9p [HOST:]PORT: ' + spec + '?');
  const host = m[1] || '127.0.0.1', port = +m[2], log = opt.log || (() => {});
  const server = net.createServer(sock => {
    let conn = null;
    const who = sock.remoteAddress + ':' + sock.remotePort;
    conn = bridge.connect({ send: bytes => { if (!sock.destroyed) sock.write(Buffer.from(bytes)); }, close: () => sock.destroy() });
    if (!conn) { log('9P: a second client (' + who + ') refused: one at a time'); sock.destroy(); return; }
    log('9P: a client from ' + who);
    let buf = Buffer.alloc(0);
    sock.on('data', d => {
      buf = Buffer.concat([buf, d]);
      while (buf.length >= 4) {
        const size = buf.readUInt32LE(0);
        if (size < 7 || size > MSIZE_MAX * 2) { log('9P: a message of ' + size + ' bytes from ' + who + ': not 9P, so goodbye'); sock.destroy(); return; }
        if (buf.length < size) break;
        conn.message(Uint8Array.from(buf.subarray(0, size)));
        buf = buf.subarray(size);
      }
    });
    sock.on('close', () => { log('9P: ' + who + ' has gone'); conn.close(); });
    sock.on('error', () => {});
  });
  server.on('error', e => log('9P: ' + host + ':' + port + ': ' + e.message));
  server.listen(port, host, () => { if (opt.ready) opt.ready(host + ':' + port); });
  return server;
}

module.exports = { createBridge, listenTcp, isNine, T_9P, T_9NAK, T_9WAIT, HYDRA_MSIZE, MSIZE_MAX, NO_ANSWER, TOO_BIG, TRIES };
