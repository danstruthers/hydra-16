// gridfs.js - /grid's file server: documents of other hosts (the grid: docs/design/plans/GRID.md) as files the Hydra
// sees, each host a 9P file server that this is a client of (ninep.js), over TCP.  The PC tool (tools/hydrapc.js) and
// the emulator (lib/pchost.js) serve it beside /pc: pcserve.js, which gives it the Hydra's requests.
//
//   /grid                       the hosts reached so far, a directory each
//   /grid/cern.ch/hello.idml    grid!cern.ch/hello.idml (port 4743), and /grid/cern.ch!4800/ grid!cern.ch:4800/
//
// The files are done as pcfs.js does /pc's (its version 2): a directory reads as 64-byte stat records, a create of a
// file that's there empties it, a name over 31 bytes is shown by a short name that opens it.  A file opened to read
// and write, written and then read from its start again, is a SUBMIT: what's written asked, and the answer read.
//
// createGrid({ dial, log, now }) (now: the time, in seconds) gives:
//   serve(p, done)   a request's payload (pcproto.js's version 2: the block, then its data), and done(reply) called
//                    with the reply's payload, once: at once, or when the host has answered
//   drop(fid)        a fid no one has heard of (its open's client gave up), or done with
//   reset()          a new session of the Hydra's: every fid gone
//   tick()           the time looked at: hosts that don't answer, connections no one uses
//   close(), hosts() (their names), report() (a line)
// The fids are FID_MIN to 255: pcfs.js's (/pc's) are those below.
//
// dial(host, port, on) makes a connection: on.open(), on.data(bytes), on.close(code) (a Node.js error's code, or none)
// called later, never before dial is back; it gives { write(bytes), close() }.  tcpDial is Node.js's (the only thing here
// that needs it); the tests' (tests/gridhost.js) has a tick(now) too, called by tick().
//
// The errors: no such host, or one that refuses, is NODEV ("no such device"); one that doesn't answer in time, hangs
// up, or doesn't speak 9P2000, DEVICE ("i/o error"); a host's own come from its Rerror's text.
// A connection is kept for the next request, and closed when it's had no file open for IDLE seconds.
'use strict';
const N = require('./ninep.js');
const { REQ_HDR2 } = require('./pcproto.js');
const { ERR2, shorten, shortNames } = require('../tools/pcfs.js');

const PORT = 4743, FID_MIN = 128, MSIZE = 8216;               // (danlang's grid.port, and its messages' size)
const T_CONNECT = 10, T_ANSWER = 30, IDLE = 60;               // Seconds: to connect and attach; an answer; a connection unused
const DIR_MAX = 1 << 18;                                      // A directory's bytes read, at most
const ERR = Object.assign({ NODEV: 0x2B }, ERR2);
const R_OPEN = 1, R_CREATE = 2, R_READ = 3, R_WRITE = 4, R_CLUNK = 5, R_STAT = 6, R_WSTAT = 7, R_REMOVE = 8, R_DUP = 10;
const SR_SIZE = 64, NAME_MAX = 31, QT_DIR = 0x80, DM_DIR = 0x80, EPOCH_2000 = 946684800;
const SHORT = /~[0-9A-F]{6}(\.[^.]*)?$/i;                     // (pcfs.js's: a name that may be a short one)
const NO_HOST = new Set(['ENOTFOUND', 'EAI_AGAIN', 'ECONNREFUSED', 'EHOSTUNREACH', 'ENETUNREACH']);

// A host's error as ours: Unix's strings, as danlang's servers and the Hydra's exportfs send them, or Plan 9's
const TEXTS = [[/no such (file|dir)|not found|does not exist|doesn't exist/i, 'NOT_FOUND'], [/read-only/i, 'READ_ONLY'],
  [/not a directory/i, 'NOT_DIR'], [/is a directory/i, 'IS_DIR'], [/not empty/i, 'NOT_EMPTY'], [/exists/i, 'EXISTS'],
  [/permi|not allowed|denied/i, 'PERM'], [/busy|in use/i, 'BUSY'], [/no space|disk full/i, 'FULL'], [/too long/i, 'TOO_LONG'],
  [/invalid/i, 'NAME']];
const errOf = text => (TEXTS.find(([re]) => re.test(text)) || [0, 'DEVICE'])[1];

// A host's name as /grid has it (cern.ch, cern.ch!4800): { host, port, key }, or null
function hostOf(name) {
  const m = /^([a-z0-9.-]{1,253})(?:!(\d{1,5}))?$/i.exec(name);
  if (!m) return null;
  const host = m[1].toLowerCase(), port = m[2] ? +m[2] : PORT;
  return port > 0 && port < 65536 ? { host, port, key: host + (port === PORT ? '' : '!' + port) } : null;
}
// A name from a host that can be one of the Hydra's: not a path, nothing a terminal would act on
const nameOk = n => n !== '' && n !== '.' && n !== '..' && !/[\/\x00-\x1f\x7f-\x9f]/.test(n);

// A 64-byte stat record (pcfs.js's statRecord2) of a 9P stat entry, by the name it's shown by
function record(st, name) {
  const b = Buffer.alloc(SR_SIZE), dir = !!(st.mode >>> 0 & N.DMDIR), d = new Date(st.mtime * 1000);
  const when = st.mtime ? Date.UTC(d.getFullYear(), d.getMonth(), d.getDate(), d.getHours(), d.getMinutes(), d.getSeconds()) / 1000 - EPOCH_2000 : 0;
  Buffer.from(name).copy(b, 0, 0, NAME_MAX);
  b[32] = dir ? QT_DIR : 0;
  b[33] = st.qid.vers & 0xFF;
  b.writeUInt32LE(st.qid.path % 4294967296, 34);
  b.writeUInt16LE((st.mode & 0o666) | (dir ? DM_DIR << 8 : 0), 38);
  b.writeUInt32LE(dir ? 0 : Math.min(st.length, 0xFFFFFFFF), 40);
  b.writeUInt32LE(Math.max(0, Math.min(when, 0xFFFFFFFF)), 44);
  b[48] = 0x50;                                                // (P: the device's letter, /pc's too)
  return b;
}
const dirRecord = (name, id) => record({ mode: (N.DMDIR | 0o444) >>> 0, qid: { vers: 0, path: id }, mtime: 0, length: 0 }, name);

function tcpDial(host, port, on) {
  const sock = require('net').connect({ host, port });
  let why;
  sock.setNoDelay(true);
  sock.on('connect', () => on.open());
  sock.on('data', d => on.data(d));
  sock.on('error', e => { why = e.code || 'EIO'; });
  sock.on('close', () => on.close(why));
  return { write: b => sock.write(Buffer.from(b)), close: () => sock.destroy() };
}

function createGrid({ dial = tcpDial, log = () => {}, now }) {
  const sessions = new Map(), known = new Set(), fids = new Map();
  const stats = { messages: 0, connections: 0 };

  // ---- A host's connection, made for the first request that wants it: with(cb(err, session)) once it's attached
  function session(at) {
    let ses = sessions.get(at.key);
    if (ses) return ses;
    const waiting = new Map(), wanting = [];
    let conn = null, buf = Buffer.alloc(0), tag = 0, fid = 0, ready = false, idle = now();
    const limit = now() + T_CONNECT;
    ses = { key: at.key, dead: false, open: 0, msize: MSIZE, qid: null,
      with(cb) { idle = now(); if (ready) cb(null, ses); else wanting.push(cb); },
      newFid: () => ++fid,
      // A message, and cb(err, answer): err an Rerror's, or DEVICE (no answer, or the connection's gone)
      rpc(msg, cb) {
        if (ses.dead) { cb('DEVICE'); return; }
        do tag = tag % 0xFFFE + 1; while (waiting.has(tag));
        const t = msg.type === 'Tversion' ? N.NOTAG : tag;
        waiting.set(t, { type: msg.type, cb, until: now() + T_ANSWER });
        stats.messages++; idle = now();
        conn.write(N.pack(Object.assign({}, msg, { tag: t })));
      },
      end(err, why) {
        if (ses.dead) return;
        ses.dead = true;
        if (sessions.get(at.key) === ses) sessions.delete(at.key);
        if (why) log(at.key + ': ' + why);
        if (conn) conn.close();
        for (const w of waiting.values()) w.cb('DEVICE');
        waiting.clear();
        for (const cb of wanting.splice(0)) cb(err);
      },
      tick(t) {
        if (!ready) { if (t >= limit) ses.end('DEVICE', 'no answer'); return; }
        for (const [k, w] of waiting) if (t >= w.until) {     // (Its answer, if it comes: no one's)
          waiting.delete(k);
          log(at.key + ': ' + w.type + ' unanswered');
          ses.rpc({ type: 'Tflush', oldtag: k }, () => {});
          w.cb('DEVICE');
        }
        if (!ses.open && !waiting.size && t - idle >= IDLE) ses.end('DEVICE', 'closed: not in use');
      } };
    sessions.set(at.key, ses);
    stats.connections++;
    log(at.key + ': connecting');
    conn = dial(at.host, at.port, {
      open() {
        ses.rpc({ type: 'Tversion', msize: MSIZE, version: '9P2000' }, (e, r) => {
          if (e || r.version !== '9P2000' || r.msize < 256) { ses.end('DEVICE', 'it doesn\'t speak 9P2000'); return; }
          ses.msize = Math.min(MSIZE, r.msize);
          ses.rpc({ type: 'Tattach', fid: 0, afid: N.NOFID, uname: 'grid', aname: '' }, (e, r) => {
            if (e) { ses.end(e, 'it won\'t have us'); return; }
            ses.qid = r.qid; ready = true; known.add(at.key);
            for (const cb of wanting.splice(0)) cb(null, ses);
          });
        });
      },
      data(bytes) {
        buf = Buffer.concat([buf, Buffer.from(bytes)]);
        while (!ses.dead && buf.length >= 4) {
          const size = buf.readUInt32LE(0);
          let msg = null;
          if (size < 7 || size > ses.msize) { ses.end('DEVICE', 'a message of ' + size + ' bytes: not 9P, or more than was asked for'); return; }
          if (buf.length < size) return;
          try { msg = N.unpack(Uint8Array.from(buf.subarray(0, size))); } catch (e) { ses.end('DEVICE', e.message); return; }
          buf = buf.subarray(size);
          const w = waiting.get(msg.tag);
          if (!w) continue;                                    // (Given up)
          waiting.delete(msg.tag);
          if (msg.type === 'Rerror') { log(at.key + ': ' + msg.ename.replace(/[\x00-\x1f\x7f-\x9f]/g, ' ').slice(0, 200)); w.cb(errOf(msg.ename), msg); }
          else if (msg.type !== 'R' + w.type.slice(1)) { w.cb('DEVICE'); ses.end('DEVICE', msg.type + ' in answer to ' + w.type); }
          else w.cb(null, msg);
        }
      },
      close(code) { ses.end(NO_HOST.has(code) ? 'NODEV' : 'DEVICE', 'the connection has ended' + (code ? ' (' + code + ')' : '')); },
    });
    return ses;
  }
  const forget = (ses, fid) => ses.rpc({ type: 'Tclunk', fid }, () => {});

  // ---- What the requests are made of
  // names walked to from the host's root: cb(err, a 9P fid of its own, its qid).  A name not there that may be a
  // short one (its directory's list says whose) is looked for as that
  function walk(ses, names, cb, asIs) {
    const fid = ses.newFid();
    let qid = ses.qid, from = 0;
    const lost = e => {
      if (from) forget(ses, fid);
      if (e !== 'NOT_FOUND' || asIs || !names.some(n => SHORT.test(n))) { cb(e); return; }
      longNames(ses, names, (e, real) => { if (e) cb(e); else walk(ses, real, cb, true); });
    };
    (function step(left) {
      const some = left.slice(0, 16);
      ses.rpc({ type: 'Twalk', fid: from, newfid: fid, names: some }, (e, r) => {
        if (e) { lost(e); return; }
        if (r.qids.length !== some.length) { lost(r.qids.length < some.length ? 'NOT_FOUND' : 'DEVICE'); return; }
        from = fid;
        if (some.length) qid = r.qids[some.length - 1];
        if (left.length > 16) step(left.slice(16)); else cb(null, fid, qid);
      });
    })(names);
  }
  function longNames(ses, names, cb) {
    const real = [];
    (function next() {
      const n = names[real.length];
      if (n === undefined) { cb(null, real); return; }
      if (!SHORT.test(n)) { real.push(n); next(); return; }
      walk(ses, real, (e, fid) => {
        if (e) { cb(e); return; }
        ses.rpc({ type: 'Topen', fid, mode: N.OREAD }, e => {
          if (e) { forget(ses, fid); cb(e); return; }
          list(ses, fid, (e, sts) => {
            forget(ses, fid);
            if (e) { cb(e); return; }
            const hit = [...shortNames(sts.map(s => s.name))].find(([, s]) => s.toLowerCase() === n.toLowerCase());
            real.push(hit ? hit[0] : n);
            next();
          });
        });
      }, true);
    })();
  }
  // An open directory's entries: cb(err, them), less those whose names can't be the Hydra's
  function list(ses, fid, cb) {
    const all = [];
    let at = 0;
    (function more() {
      ses.rpc({ type: 'Tread', fid, offset: at, count: ses.msize - N.IOHDRSZ }, (e, r) => {
        if (e) { cb(e); return; }
        let some;
        try { some = N.unpackDir(r.data); } catch (x) { cb('DEVICE'); return; }
        all.push(...some.filter(s => nameOk(s.name)));
        at += r.data.length;
        if (r.data.length && at < DIR_MAX) more(); else cb(null, all);
      });
    })();
  }

  // ---- The Hydra's requests.  A fid: { ses, fid (9P's), host, top (/grid's own), dir, refs, wrote, buf (read ahead), records }
  function newFid(f) {
    for (let i = FID_MIN; i < 256; i++) if (!fids.has(i)) { fids.set(i, Object.assign({ refs: 1, next: 0 }, f)); if (f.ses) f.ses.open++; return i; }
    return -1;
  }
  function serve(p, done) {
    const type = p[0], n = p[1], mode = p[2], ofs = (p[6] | p[7] << 8 | p[8] << 16 | p[9] << 24) >>> 0;
    const count = p[10] | p[11] << 8, dir = !!(p[16] & DM_DIR), data = Buffer.from(p.subarray(REQ_HDR2));
    const ok = (out = [], count = out.length, fid = n, qt = 0) => done([0, fid, count & 0xFF, count >> 8, qt, ...out]);
    const fail = e => done([ERR[e] || ERR.DEVICE, 0, 0, 0, 0]);
    const cstr = d => { const z = d.indexOf(0); return (z < 0 ? d : d.subarray(0, z)).toString('utf8'); };

    if (type === R_OPEN || type === R_CREATE || type === R_REMOVE) {
      const name = cstr(data), names = name.split('/').filter(x => x), write = (mode & 3) !== 0;
      if (!names.length) {                                     // /grid itself
        if (type !== R_OPEN) { fail(type === R_CREATE ? 'EXISTS' : 'PERM'); return; }
        if (write) { fail('IS_DIR'); return; }
        const fid = newFid({ top: true, dir: true });
        if (fid < 0) fail('NO_FDS'); else ok([], 0, fid, QT_DIR);
        return;
      }
      if (type !== R_OPEN && names.length === 1) { fail('PERM'); return; }   // (A host isn't ours to make, or remove)
      const at = hostOf(names[0]), path = names.slice(1);
      if (!at || !path.every(nameOk)) { fail('NAME'); return; }
      log((['', 'open ', 'create '][type] || 'remove ') + name);
      session(at).with((e, ses) => {
        if (e) { fail(e); return; }
        const opened = (fid, qid, made) => {
          const isDir = !!(qid.type & N.QTDIR), f = newFid({ ses, fid, host: at.key, root: !path.length, dir: isDir, wrote: made });
          if (f < 0) { forget(ses, fid); fail('NO_FDS'); } else ok([], 0, f, isDir ? QT_DIR : 0);
        };
        const lose = (fid, e) => { forget(ses, fid); fail(e); };
        const open = (fid, qid, how) => ses.rpc({ type: 'Topen', fid, mode: how }, (e, r) => { if (e) lose(fid, e); else opened(fid, r.qid, !!(how & 0x13)); });
        // (A create's file is written, whatever its mode says, as #f's is)
        const making = (mode & 3) === 2 ? N.ORDWR : N.OWRITE;
        walk(ses, path, (e, fid, qid) => {
          if (type === R_REMOVE) {
            if (e) fail(e); else ses.rpc({ type: 'Tremove', fid }, e => { if (e) fail(e); else ok(); });
          } else if (!e && type === R_CREATE) {
            if (dir || qid.type & N.QTDIR) lose(fid, 'EXISTS'); else open(fid, qid, making | N.OTRUNC);
          } else if (!e) {
            if (qid.type & N.QTDIR && (write || mode & N.OTRUNC)) lose(fid, 'IS_DIR'); else open(fid, qid, mode & (3 | N.OTRUNC));
          } else if (type === R_CREATE && e === 'NOT_FOUND') {
            walk(ses, path.slice(0, -1), (e, fid) => {
              if (e) { fail(e); return; }
              ses.rpc({ type: 'Tcreate', fid, name: path[path.length - 1], perm: dir ? (N.DMDIR | 0o777) >>> 0 : 0o666, mode: dir ? N.OREAD : making },
                (e, r) => { if (e) lose(fid, e); else opened(fid, r.qid, !dir); });
            });
          } else fail(e);
        });
      });
      return;
    }

    const f = fids.get(n);
    if (type === R_CLUNK) {
      if (!f || --f.refs > 0) { ok(); return; }
      fids.delete(n);
      if (f.top) { ok(); return; }
      f.ses.open--;
      if (f.wrote) f.ses.rpc({ type: 'Tclunk', fid: f.fid }, e => { if (e) fail(e); else ok(); });   // (A host may keep it only now)
      else { forget(f.ses, f.fid); ok(); }
      return;
    }
    if (!f) { fail('BAD_FD'); return; }
    if (type === R_DUP) { f.refs++; ok([], 0, n, f.dir ? QT_DIR : 0); return; }
    if (f.top) {
      if (type === R_STAT) ok(dirRecord('/', 0));
      else if (type === R_READ) sendRecords([...shortNames([...known]).values()].map((s, i) => dirRecord(s, i + 1)));
      else fail(type === R_WRITE ? 'IS_DIR' : 'PERM');
      return;
    }
    const ses = f.ses;
    if (ses.dead) { fail('DEVICE'); return; }
    function sendRecords(rs) {                                 // (Whole records, from a record's start)
      const l = Buffer.concat(rs), at = Math.floor(ofs / SR_SIZE) * SR_SIZE;
      ok(l.subarray(Math.min(at, l.length), Math.min(at + Math.floor(count / SR_SIZE) * SR_SIZE, l.length)));
    }
    switch (type) {
      case R_READ: {
        if (f.dir) {
          if (f.records && ofs) { sendRecords(f.records); return; }
          list(ses, f.fid, (e, sts) => {
            if (e) { fail(e); return; }
            const shown = shortNames(sts.map(s => s.name));
            f.records = sts.map(s => record(s, shown.get(s.name)));
            sendRecords(f.records);
          });
          return;
        }
        // A message's worth at a time, the Hydra's reads out of it; read again from further back, it's asked for again
        if (ofs < f.next) f.buf = null;
        const give = () => {
          const at = ofs - f.buf.at, out = f.buf.data.subarray(at, at + count);
          f.next = ofs + out.length;
          ok(out);
        };
        if (f.buf && ofs >= f.buf.at && ofs < f.buf.at + f.buf.data.length) { give(); return; }
        const most = ses.msize - N.IOHDRSZ;
        ses.rpc({ type: 'Tread', fid: f.fid, offset: ofs, count: most }, (e, r) => {
          if (e) { fail(e); return; }
          if (r.data.length > most) { fail('DEVICE'); return; }
          f.buf = { at: ofs, data: Buffer.from(r.data) };
          give();
        });
        return;
      }
      case R_WRITE:
        if (f.dir) { fail('IS_DIR'); return; }
        f.buf = null; f.next = 0; f.wrote = true;
        ses.rpc({ type: 'Twrite', fid: f.fid, offset: ofs, data: data.subarray(0, Math.min(count, data.length)) }, (e, r) => {
          if (e) fail(e); else if (r.count > data.length) fail('DEVICE'); else ok([], r.count);
        });
        return;
      case R_STAT:
        ses.rpc({ type: 'Tstat', fid: f.fid }, (e, r) => {
          if (e) { fail(e); return; }
          const name = f.root ? f.host : nameOk(r.stat.name) ? r.stat.name : '?';
          ok(record(r.stat, Buffer.byteLength(name) > NAME_MAX ? shorten(name) : name));
        });
        return;
      case R_WSTAT: {
        const st = N.dontTouch(), name = cstr(data.subarray(0, 32)), m = data.length >= 40 ? data.readUInt16LE(38) : 0xFFFF;
        const len = data.length >= 44 ? data.readUInt32LE(40) : 0xFFFFFFFF;
        if (f.root) { fail('PERM'); return; }
        if (name && !nameOk(name)) { fail('NAME'); return; }
        if (name) st.name = name;
        if (len !== 0xFFFFFFFF) { if (f.dir) { fail('IS_DIR'); return; } st.length = len; f.buf = null; }
        if (m !== 0xFFFF && !f.dir) st.mode = m & 0o777;
        ses.rpc({ type: 'Twstat', fid: f.fid, stat: st }, e => { if (e) fail(e); else ok(); });
        return;
      }
    }
    fail('BAD_REQ');
  }
  function drop(n) {
    const f = fids.get(n);
    if (!f) return;
    fids.delete(n);
    if (f.ses) { f.ses.open--; forget(f.ses, f.fid); }
  }

  return {
    serve, drop, stats,
    reset() { for (const n of [...fids.keys()]) drop(n); },
    tick() { const t = now(); if (dial.tick) dial.tick(t); for (const s of [...sessions.values()]) s.tick(t); },
    close() { for (const s of [...sessions.values()]) s.end('DEVICE'); },
    hosts: () => [...known],
    report: () => '/grid: ' + known.size + ' host(s), ' + stats.connections + ' connection(s), ' + stats.messages + ' message(s)',
  };
}

module.exports = { createGrid, tcpDial, hostOf, FID_MIN };
