// ninep.js - 9P2000 in JavaScript (docs/design/plans/9P.md): each message made and taken apart, the stat entries, a
// summary of a message for a log, and a client for the tests, which sends a message, waits for its answer and goes
// on (no promises: the emulator's tests run without the event loop, so each answer comes as a call, at once).  No
// Node.js in it: the bridge (p9bridge.js), the tests and a browser can all use it.
//
// A message is an object, its type by name ({ type: 'Twalk', tag, fid, newfid, names }); pack(msg) makes its bytes,
// unpack(bytes) the object again.  The numbers of 64 bits (offsets, lengths, a qid's path) are Numbers: a 9P server
// of the Hydra's has none past 2^53; all ones (Twstat's "don't touch") is -1.  A qid is { type, vers, path }; a stat entry { type, dev, qid, mode, atime, mtime,
// length, name, uid, gid, muid }.
'use strict';

const NOTAG = 0xFFFF, NOFID = 0xFFFFFFFF;
const OREAD = 0, OWRITE = 1, ORDWR = 2, OEXEC = 3, OTRUNC = 0x10, ORCLOSE = 0x40;
const DMDIR = 0x80000000, DMAPPEND = 0x40000000, QTDIR = 0x80, QTAPPEND = 0x40;
const IOHDRSZ = 24;                                      // (Tread's and Twrite's own bytes, Plan 9's allowance: 23 and 11)

// The messages: their numbers, and their fields after the tag in order (s a string, q a qid, n2/n4/n8 numbers;
// names a count and that many strings, qids a count and that many qids, data a count and that many bytes, stat a
// stat entry with its count of bytes before it)
const MSGS = {
  Tversion: [100, ['msize', 'n4'], ['version', 's']],
  Rversion: [101, ['msize', 'n4'], ['version', 's']],
  Tauth: [102, ['afid', 'n4'], ['uname', 's'], ['aname', 's']],
  Rauth: [103, ['aqid', 'q']],
  Tattach: [104, ['fid', 'n4'], ['afid', 'n4'], ['uname', 's'], ['aname', 's']],
  Rattach: [105, ['qid', 'q']],
  Rerror: [107, ['ename', 's']],
  Tflush: [108, ['oldtag', 'n2']],
  Rflush: [109],
  Twalk: [110, ['fid', 'n4'], ['newfid', 'n4'], ['names', 'names']],
  Rwalk: [111, ['qids', 'qids']],
  Topen: [112, ['fid', 'n4'], ['mode', 'n1']],
  Ropen: [113, ['qid', 'q'], ['iounit', 'n4']],
  Tcreate: [114, ['fid', 'n4'], ['name', 's'], ['perm', 'n4'], ['mode', 'n1']],
  Rcreate: [115, ['qid', 'q'], ['iounit', 'n4']],
  Tread: [116, ['fid', 'n4'], ['offset', 'n8'], ['count', 'n4']],
  Rread: [117, ['data', 'data']],
  Twrite: [118, ['fid', 'n4'], ['offset', 'n8'], ['data', 'data']],
  Rwrite: [119, ['count', 'n4']],
  Tclunk: [120, ['fid', 'n4']],
  Rclunk: [121],
  Tremove: [122, ['fid', 'n4']],
  Rremove: [123],
  Tstat: [124, ['fid', 'n4']],
  Rstat: [125, ['stat', 'stat']],
  Twstat: [126, ['fid', 'n4'], ['stat', 'stat']],
  Rwstat: [127],
};
const NAMES = {};
for (const [name, [num]] of Object.entries(MSGS)) NAMES[num] = name;

const enc = new TextEncoder(), dec = new TextDecoder();

// A writer of little-endian fields into a growing array
function writer() {
  const b = [];
  const w = {
    bytes: b,
    n1: v => { b.push(v & 0xFF); },
    n2: v => { b.push(v & 0xFF, (v >> 8) & 0xFF); },
    n4: v => { v >>>= 0; b.push(v & 0xFF, (v >> 8) & 0xFF, (v >> 16) & 0xFF, (v >>> 24) & 0xFF); },
    n8: v => { if (v < 0) { w.n4(0xFFFFFFFF); w.n4(0xFFFFFFFF); return; } const lo = v % 4294967296, hi = Math.floor(v / 4294967296); w.n4(lo); w.n4(hi); },   // (-1: all ones)
    s: v => { const e = typeof v === 'string' ? enc.encode(v) : Uint8Array.from(v || []); w.n2(e.length); for (const c of e) b.push(c); },
    q: v => { v = v || {}; w.n1(v.type || 0); w.n4(v.vers || 0); w.n8(v.path || 0); },
    names: v => { w.n2(v.length); for (const n of v) w.s(n); },
    qids: v => { w.n2(v.length); for (const q of v) w.q(q); },
    data: v => { v = v || []; w.n4(v.length); for (const c of v) b.push(c & 0xFF); },
    stat: v => { const s = packStat(v); w.n2(s.length); for (const c of s) b.push(c); },
  };
  return w;
}

// A reader of the same, from bytes at an offset (it throws past their end)
function reader(bytes, at = 0, end = bytes.length) {
  const need = n => { if (at + n > end) throw new Error('9P: a message too short'); };
  const r = {
    at: () => at,
    n1: () => { need(1); return bytes[at++]; },
    n2: () => { need(2); const v = bytes[at] | bytes[at + 1] << 8; at += 2; return v; },
    n4: () => { need(4); const v = (bytes[at] | bytes[at + 1] << 8 | bytes[at + 2] << 16 | bytes[at + 3] << 24) >>> 0; at += 4; return v; },
    n8: () => { const lo = r.n4(), hi = r.n4(); return lo === 0xFFFFFFFF && hi === 0xFFFFFFFF ? -1 : hi * 4294967296 + lo; },
    s: () => { const n = r.n2(); need(n); const v = dec.decode(bytes.subarray ? bytes.subarray(at, at + n) : Uint8Array.from(bytes.slice(at, at + n))); at += n; return v; },
    q: () => ({ type: r.n1(), vers: r.n4(), path: r.n8() }),
    names: () => { const n = r.n2(), v = []; for (let i = 0; i < n; i++) v.push(r.s()); return v; },
    qids: () => { const n = r.n2(), v = []; for (let i = 0; i < n; i++) v.push(r.q()); return v; },
    data: () => { const n = r.n4(); need(n); const v = Uint8Array.from(bytes.slice(at, at + n)); at += n; return v; },
    stat: () => { const n = r.n2(); need(n); const v = unpackStat(bytes, at); at += n; return v; },   // (n: the entry's bytes, its own size too)
  };
  return r;
}

// A stat entry's bytes, its size first
function packStat(st) {
  const w = writer();
  w.n2(0);                                               // (Its size: below)
  w.n2(st.type || 0); w.n4(st.dev || 0); w.q(st.qid); w.n4(st.mode === undefined ? 0 : st.mode);
  w.n4(st.atime === undefined ? 0 : st.atime); w.n4(st.mtime === undefined ? 0 : st.mtime); w.n8(st.length === undefined ? 0 : st.length);
  w.s(st.name || ''); w.s(st.uid || ''); w.s(st.gid || ''); w.s(st.muid || '');
  const b = w.bytes, n = b.length - 2;
  b[0] = n & 0xFF; b[1] = n >> 8;
  return Uint8Array.from(b);
}

// The stat entry at bytes[at] (its size first): the entry, and size its whole length
function unpackStat(bytes, at = 0) {
  const r = reader(bytes, at), size = r.n2(), end = at + 2 + size;
  const r2 = reader(bytes, at + 2, end);
  const st = { type: r2.n2(), dev: r2.n4(), qid: r2.q(), mode: r2.n4(), atime: r2.n4(), mtime: r2.n4(), length: r2.n8(),
    name: r2.s(), uid: r2.s(), gid: r2.s(), muid: r2.s() };
  st.size = size + 2;
  if (r2.at() !== end) throw new Error('9P: a stat entry of ' + size + ' bytes has ' + (r2.at() - at - 2));
  return st;
}

// A directory's read: its stat entries one after another
function unpackDir(bytes) {
  const out = [];
  for (let at = 0; at < bytes.length;) { const st = unpackStat(bytes, at); out.push(st); at += st.size; }
  return out;
}

// A message's bytes
function pack(msg) {
  const spec = MSGS[msg.type];
  if (!spec) throw new Error('9P: no message ' + msg.type);
  const w = writer();
  w.n4(0); w.n1(spec[0]); w.n2(msg.tag === undefined ? NOTAG : msg.tag);
  for (const [field, kind] of spec.slice(1)) w[kind](msg[field]);
  const b = w.bytes, n = b.length;
  b[0] = n & 0xFF; b[1] = (n >> 8) & 0xFF; b[2] = (n >> 16) & 0xFF; b[3] = (n >>> 24) & 0xFF;
  return Uint8Array.from(b);
}

// A message from its bytes (its size checked); one this doesn't know: { type: 'unknown N', tag }
function unpack(bytes) {
  const r = reader(bytes), size = r.n4();
  if (size !== bytes.length) throw new Error('9P: a message of ' + bytes.length + ' bytes says it has ' + size);
  const num = r.n1(), tag = r.n2(), name = NAMES[num];
  if (!name) return { type: 'unknown ' + num, tag };
  const msg = { type: name, tag };
  for (const [field, kind] of MSGS[name].slice(1)) msg[field] = r[kind]();
  if (r.at() !== size) throw new Error('9P: ' + name + ' has ' + (size - r.at()) + ' bytes left over');
  return msg;
}

// A message's type and tag from its first 7 bytes, and its size (or null, too few)
function peek(bytes) {
  if (bytes.length < 7) return null;
  const size = (bytes[0] | bytes[1] << 8 | bytes[2] << 16 | bytes[3] << 24) >>> 0;
  return { size, num: bytes[4], type: NAMES[bytes[4]] || 'unknown ' + bytes[4], tag: bytes[5] | bytes[6] << 8 };
}

// A message in a line, for a log: Twalk 1 -> 2 rom bin, Rread 128 bytes ...
function summary(msg) {
  const q = q => (q.type & QTDIR ? 'd' : '') + q.path.toString(16);
  const t = msg.type;
  switch (t) {
    case 'Tversion': case 'Rversion': return t + ' ' + msg.msize + ' ' + msg.version;
    case 'Tauth': return t + ' ' + msg.uname + ' ' + msg.aname;
    case 'Tattach': return t + ' ' + msg.fid + ' ' + msg.uname + (msg.aname ? ' ' + msg.aname : '');
    case 'Rattach': return t + ' ' + q(msg.qid);
    case 'Rerror': return t + ' ' + msg.ename;
    case 'Tflush': return t + ' ' + msg.oldtag;
    case 'Twalk': return t + ' ' + msg.fid + ' -> ' + msg.newfid + (msg.names.length ? ' ' + msg.names.join(' ') : '');
    case 'Rwalk': return t + ' ' + msg.qids.map(q).join(' ');
    case 'Topen': return t + ' ' + msg.fid + ' mode ' + msg.mode;
    case 'Ropen': case 'Rcreate': return t + ' ' + q(msg.qid);
    case 'Tcreate': return t + ' ' + msg.fid + ' ' + msg.name + ' perm ' + (msg.perm >>> 0).toString(8) + ' mode ' + msg.mode;
    case 'Tread': return t + ' ' + msg.fid + ' at ' + msg.offset + ' ' + msg.count;
    case 'Rread': return t + ' ' + msg.data.length + ' bytes';
    case 'Twrite': return t + ' ' + msg.fid + ' at ' + msg.offset + ' ' + msg.data.length + ' bytes';
    case 'Rwrite': return t + ' ' + msg.count;
    case 'Tclunk': case 'Tremove': case 'Tstat': return t + ' ' + msg.fid;
    case 'Rstat': return t + ' ' + msg.stat.name + ' ' + msg.stat.length;
    case 'Twstat': return t + ' ' + msg.fid + (msg.stat.name ? ' name ' + msg.stat.name : '') +
      (msg.stat.length >= 0 ? ' length ' + msg.stat.length : '');
  }
  return t;
}

// A 9P stat entry's "don't touch" (Twstat): every number all ones, every string empty
function dontTouch() {
  return { type: 0xFFFF, dev: 0xFFFFFFFF, qid: { type: 0xFF, vers: 0xFFFFFFFF, path: -1 }, mode: 0xFFFFFFFF, atime: 0xFFFFFFFF,
    mtime: 0xFFFFFFFF, length: -1, name: '', uid: '', gid: '', muid: '' };
}

// A client: createClient(send) (send(bytes): a T-message to the server), then recv(bytes) with each R-message.
// rpc(msg, cb): msg sent with a tag of its own, and cb(reply) called with its answer (unpacked)
function createClient(send) {
  const waiting = new Map();
  let next = 1;
  return {
    rpc(msg, cb) {
      let tag = msg.type === 'Tversion' ? NOTAG : msg.tag;
      if (tag === undefined) { do { tag = next; next = next % 0xFFFE + 1; } while (waiting.has(tag)); }
      waiting.set(tag, cb);
      send(pack(Object.assign({}, msg, { tag })));
      return tag;
    },
    recv(bytes) {
      const msg = unpack(bytes), cb = waiting.get(msg.tag);
      if (!cb) return;
      waiting.delete(msg.tag);
      cb(msg);
    },
    pending: () => waiting.size,
  };
}

// A script of steps for a client: each { send: msg, or fn(state) -> msg; check: fn(reply, state) -> '' (good) or
// what's wrong; again: fn(reply, state) -> true: the step once more (a directory read to its end); sent(state),
// after(reply, state): called as it's sent and after its answer; what: a few words }, or { run: fn(state) -> '' or
// what's wrong (a check of what the steps before found, with what: its result kept; or something done) }, or { sends:
// [msg, ...] (or fn(state) -> them): sent at once, one after another, each with a tag of its own (or msg.tag), and
// check(replies, state, order) when all are answered (those with noreply: true not waited for: a message flushed) }, or
// { task: fn(state, done, client): work of its own with the client (a program's, sim/tools/hydra9p.js's), done(fault)
// when it's finished ('' good, or what's wrong; at once or later; what it throws a fault too) }, one after another;
// then done(results, state).  results: each step's { what, reply, fault }
function runScript(client, steps, done, state = {}) {
  const results = [];
  let i = 0;
  function step() {
    if (i >= steps.length) { done(results, state); return; }
    const s = steps[i++];
    if (s.run) {
      let fault = '';
      try { fault = s.run(state) || ''; } catch (e) { fault = 'threw: ' + e.message; }
      if (s.what) results.push({ what: s.what, fault });
      step();
      return;
    }
    if (s.task) {                                        // (Its own messages: once its done is called, on)
      let over = false;
      const finish = fault => { if (over) return; over = true; results.push({ what: s.what || 'a task', fault: fault || '' }); step(); };
      try { s.task(state, finish, client); } catch (e) { finish('threw: ' + e.message); }
      return;
    }
    if (s.sends) {                                       // (Several at once: each answer kept, in the order they came)
      const msgs = typeof s.sends === 'function' ? s.sends(state) : s.sends, replies = [], order = [];
      let left = msgs.filter(m => !m.noreply).length;
      msgs.forEach((m, k) => client.rpc(m, reply => {
        replies[k] = reply; order.push(reply);
        if (m.noreply || --left) return;
        let fault = '';
        try { fault = s.check ? s.check(replies, state, order) || '' : ''; } catch (e) { fault = 'check threw: ' + e.message; }
        results.push({ what: s.what || msgs.map(summary).join(', '), reply: replies, fault });
        step();
      }));
      return;
    }
    const msg = typeof s.send === 'function' ? s.send(state) : s.send;
    client.rpc(msg, reply => {
      let fault = '';
      try { fault = s.check ? s.check(reply, state) || '' : ''; } catch (e) { fault = 'check threw: ' + e.message; }
      results.push({ what: s.what || summary(msg), reply, fault });
      if (s.after) s.after(reply, state);
      if (!fault && s.again && s.again(reply, state)) i--;
      step();
    });
    if (s.sent) s.sent(state);
  }
  step();
}

module.exports = { NOTAG, NOFID, OREAD, OWRITE, ORDWR, OEXEC, OTRUNC, ORCLOSE, DMDIR, DMAPPEND, QTDIR, QTAPPEND, IOHDRSZ, MSGS, NAMES,
  pack, unpack, peek, packStat, unpackStat, unpackDir, summary, dontTouch, createClient, runScript };
