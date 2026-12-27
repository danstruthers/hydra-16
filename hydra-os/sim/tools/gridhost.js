#!/usr/bin/env node
// ****************************************************************************
// gridhost.js - a host of the grid on this PC: the files and folders its settings name, served by 9P2000, in Node.js alone (no
// packages).  The Hydra's surf and textsurf (and danlang's) go through them as a web browser goes through an FTP site
// (docs/10-grid.md; docs/design/plans/BROWSE.md).  exportfs -n takes the same settings on the Hydra.
//
// Usage: node gridhost.js FILE [--log]      till Ctrl-C.  --log: each request, and its answer
//
// FILE has a line for each thing (a word with blanks in it is quoted 'so', '' in it a quote; # a comment, at a line's
// start or after a blank):
//   bind new old           new, a file or folder of this PC (from FILE's own folder, if it isn't a whole path), is seen at old
//   allow who right path   who (anyone, for now) may read, write or do nothing, from path down: the longest path counts
//   listen host[:port]     where it's reached: localhost (if there's no such line) by this PC's own programs; 0.0.0.0 by other
//                          computers too.  The port is 4743, the grid's
// What isn't bound isn't there.  A folder on the way to an old is there, with what the binds show in it.  With no allow line that
// fits, it can be read and not written.  A mistake in FILE is said, with its line's number, and nothing is served.
//
// What a reader can't do, whatever they send:
//   * reach what isn't bound: a .. stops at the top, a link or a junction isn't followed, and a file has the one name its
//     folder lists it by (not Windows's others: letters in the other case, a~1.txt, a.txt., a.txt:b, nul)
//   * see a name that starts with a dot, FILE itself, or what has the right nothing: they aren't listed, and asked for by name
//     they're "No such file or directory".  (A folder on the way to something that may be seen is there, with that alone in it)
//   * write without the right; or move or remove what's bound, a folder on the way to it, or one with a stricter line in it
//   * learn where a file is on this PC, or who its user is
// The rights are one object's (publish(...).tree(who)), made for each reader as they attach.  Today every reader is anyone: a name
// in an attach proves nothing, so it isn't looked at.
//
// As a library (the tests'): settings(text, folder) -> them, or it throws a Mistake (its line, its why); publish(settings) ->
// { reader() -> answer(message), answer.end() }, the messages lib/ninep.js's
// ****************************************************************************
'use strict';
const fs = require('fs'), path = require('path');
const N = require('../lib/ninep.js');

const PORT = 4743, MSIZE = 8216, FIDS = 256, READERS = 200, WALK_MAX = 16;
const AHEAD = 1 << 20;                                         // (A write can't start further past a file's end: one message would fill the disk)
const NOTHING = 0, READ = 1, WRITE = 2, RIGHTS = { nothing: NOTHING, read: READ, write: WRITE };
const NOT_THERE = 'No such file or directory', DENIED = 'Permission denied', INVALID = 'Invalid argument';
const SAY = { ENOENT: NOT_THERE, ENOTDIR: 'Not a directory', EISDIR: 'Is a directory', EACCES: DENIED, EPERM: DENIED, EEXIST: 'File exists', EINVAL: INVALID,
  ENOTEMPTY: 'Directory not empty', ENOSPC: 'No space left on device', EBUSY: 'Device or resource busy', EMFILE: 'Too many open files', ENAMETOOLONG: 'File name too long' };

// ---- The settings
class Mistake extends Error { constructor(line, why) { super((line ? 'line ' + line + ': ' : '') + why); this.line = line; this.why = why; } }

// A line's words
function wordsOf(s) {
  const out = [];
  for (let i = 0; ;) {
    while (s[i] === ' ' || s[i] === '\t') i++;
    if (i >= s.length || s[i] === '#') return out;
    let w = '';
    for (; i < s.length && s[i] !== ' ' && s[i] !== '\t'; i++) {
      if (s[i] !== "'") { w += s[i]; continue; }
      for (i++; ; i++) {
        if (i >= s.length) throw new Error("a quote isn't closed");
        if (s[i] !== "'") w += s[i]; else if (s[i + 1] === "'") { w += "'"; i++; } else break;
      }
    }
    out.push(w);
  }
}
// A name a file here can have: one, not a path; none that starts with a dot; none that Windows takes for another, or a device
const DEVICE = /^(con|prn|aux|nul|conin\$|conout\$|com[0-9\u00b9\u00b2\u00b3]|lpt[0-9\u00b9\u00b2\u00b3])[ .]*(\.|$)/i;
const nameOk = n => n !== '' && n[0] !== '.' && !/[\/\\:\x00-\x1f\x7f]/.test(n) && !/[ .]$/.test(n) && !DEVICE.test(n);
// A path of the tree's, as its names
function names(p) {
  if (p[0] !== '/') throw new Error('a path here starts with a /');
  const out = p.split('/').filter(n => n);
  if (out.some(n => n[0] === '.')) throw new Error('no names that start with a dot');
  const bad = out.find(n => !nameOk(n));
  if (bad !== undefined) throw new Error(bad + ": a file can't have that name");
  return out;
}
const under = (a, b) => a.length <= b.length && a.every((n, i) => n === b[i]);      // (Is b at a, or under it?)
const low = p => p.map(n => n.toLowerCase()), shown = p => '/' + p.join('/');

function settings(text, folder = '.', file = null) {
  const set = { binds: [], allow: [], listen: null, file };
  text.replace(/^\ufeff/, '').split(/\r?\n/).forEach((s, i) => {
    const line = i + 1;
    try {
      if (/[\x00-\x08\x0a-\x1f\x7f]/.test(s)) throw new Error('a control character');
      const w = wordsOf(s);
      if (!w.length) return;
      if (w[0] === 'bind') {
        if (w.length !== 3) throw new Error("it's bind new old");
        const from = path.resolve(folder, w[1]), at = names(w[2]);
        let st = null;
        try { st = fs.statSync(from); } catch (e) {}
        if (!w[1] || !st) throw new Error(w[1] + ': not found');
        if (!st.isDirectory() && (!st.isFile() || !at.length)) throw new Error(w[1] + ': not a folder');
        if (set.binds.some(b => shown(b.at) === shown(at))) throw new Error('that path has a line already');
        const clash = set.binds.find(b => !b.dir && under(b.at, at) || !st.isDirectory() && under(at, b.at));
        if (clash) throw new Error(shown(clash.dir ? at : clash.at) + ' is a file');
        set.binds.push({ from, at, dir: st.isDirectory(), line });
      } else if (w[0] === 'allow') {
        if (w.length !== 4 || !Object.prototype.hasOwnProperty.call(RIGHTS, w[2])) throw new Error("it's allow anyone read, write or nothing, path");
        if (w[1] !== 'anyone') throw new Error("it's anyone: there's no way yet to know who's asking");
        const at = names(w[3]);
        if (set.allow.some(a => shown(a.at) === shown(at))) throw new Error('that path has a line already');
        set.allow.push({ who: w[1], right: RIGHTS[w[2]], at, key: low(at), line });
      } else if (w[0] === 'listen') {
        if (w.length !== 2) throw new Error("it's listen host, or host:port");
        if (set.listen) throw new Error("there's a listen line already");
        const m = /^(?:\[([0-9a-f:.]+)\]|([^\s:\[\]]+))(?::(\d{1,5}))?$/i.exec(w[1]), port = m && m[3] ? +m[3] : PORT;
        if (!m || port < 1 || port > 65535) throw new Error(w[1] + ": it isn't a host, or host:port");
        set.listen = { host: m[1] || m[2], port };
      } else throw new Error('it starts with bind, allow or listen');
    } catch (e) { throw new Mistake(line, e.message); }
  });
  if (!set.binds.length) throw new Mistake(0, 'nothing is bound in it');
  if (!set.listen) set.listen = { host: 'localhost', port: PORT };
  return set;
}

// ---- What's published: the tree a reader has, and a reader's messages answered
class Fault extends Error {}
const fail = why => { throw new Fault(why); };
const real = f => fs.realpathSync.native(f);

function publish(set) {
  const began = Date.now(), ids = new Map();
  const idOf = key => { if (!ids.has(key)) ids.set(key, ids.size + 1); return ids.get(key); };
  const own = set.file ? real(set.file) : null;

  function tree(who) {
    const allow = set.allow.filter(a => a.who === 'anyone' || a.who === who);
    // What may be done with p.  Letters in the other case are the same: on this disk they may be the same file.  (Two lines so: the less)
    function right(p) {
      let long = -1, r = READ;
      const key = low(p);
      for (const a of allow) if (under(a.key, key) && a.key.length >= long) { r = a.key.length > long ? a.right : Math.min(r, a.right); long = a.key.length; }
      return r;
    }
    const leads = p => allow.some(a => a.right !== NOTHING && a.at.length > p.length && under(p, a.at));   // (To something that may be seen)
    const bound = p => set.binds.some(b => under(p, b.at));    // (A bind's place, or on the way to it)
    const strict = p => { const key = low(p); return allow.some(a => a.right !== WRITE && a.key.length > p.length && under(key, a.key)); };
    const canWrite = p => right(p) === WRITE;
    const canChange = p => p.length > 0 && canWrite(p) && canWrite(p.slice(0, -1)) && !bound(p) && !strict(p);      // Made, removed, renamed

    // What's at p: { p, file (null: a folder of the binds' alone), dir, size, time, id }, or null: not there, or not for this reader.
    // listed: its folder has just been read, and has this name
    function look(p, listed) {
      const may = right(p) !== NOTHING;
      if (!p.every(nameOk) || !may && !leads(p)) return null;
      let at = null, file = null, st = null;
      for (const b of set.binds) if (under(b.at, p) && (!at || b.at.length > at.at.length)) at = b;
      if (at) {
        try {
          const rest = p.slice(at.at.length), top = real(at.from);
          file = path.join(top, ...rest);
          if (rest.length && !listed && real(file) !== file) return null;
          st = fs.lstatSync(file, { bigint: true });
        } catch (e) { st = null; }
        if (st && (!st.isDirectory() && !st.isFile() || file === own)) st = null;
      }
      const dir = !!st && st.isDirectory();
      if (!dir && set.binds.some(b => b.at.length > p.length && under(p, b.at))) return { p, file: null, dir: true, size: 0, time: began, id: idOf(shown(p)) };
      if (!st || !dir && !may) return null;
      return { p, file, dir, size: dir ? 0 : Number(st.size), time: Number(st.mtimeMs), id: idOf(st.dev + ':' + st.ino) };
    }
    // A folder's: folders first, then names in order
    function list(f) {
      const all = new Set(set.binds.filter(b => b.at.length > f.p.length && under(f.p, b.at)).map(b => b.at[f.p.length]));
      if (f.file) for (const n of fs.readdirSync(f.file)) all.add(n);
      const key = n => n.toLowerCase(), order = (a, b) => a < b ? -1 : a > b ? 1 : 0;
      return [...all].map(n => look([...f.p, n], true)).filter(x => x)
        .sort((a, b) => b.dir - a.dir || order(key(a.p[a.p.length - 1]), key(b.p[b.p.length - 1])) || order(a.p[a.p.length - 1], b.p[b.p.length - 1]));
    }
    return { look, list, canWrite, canChange };
  }

  const qid = f => ({ type: f.dir ? N.QTDIR : 0, vers: Math.floor(f.time) >>> 0, path: f.id });
  function stat(t, f) {
    const s = Math.floor(f.time / 1000), w = t.canWrite(f.p) && f.file;
    return { qid: qid(f), mode: ((f.dir ? N.DMDIR | 0o555 : 0o444) | (w ? 0o222 : 0)) >>> 0, atime: s, mtime: s, length: f.size,
      name: f.p.length ? f.p[f.p.length - 1] : '/', uid: 'host', gid: 'host', muid: '' };
  }

  // A reader (a connection): answer(message) -> its answer; end() when they've gone
  function reader() {
    const fids = new Map();
    let msize = 0;
    const get = n => fids.get(n) || fail('unknown fid');
    const there = x => x.t.look(x.p) || fail(NOT_THERE);
    const fresh = n => { if (fids.has(n)) fail('fid already in use'); if (fids.size >= FIDS) fail(SAY.EMFILE); };
    const shut = x => { if (x.fd !== undefined) { try { fs.closeSync(x.fd); } catch (e) {} x.fd = undefined; } };
    const change = (x, p) => { if (!x.t.canChange(p)) fail(DENIED); };
    function remove(x) { change(x, x.p); const f = there(x); if (f.dir) fs.rmdirSync(f.file); else fs.unlinkSync(f.file); }
    // A name to give something in x's folder (up: beside x), as its path: one that's no name at all refused before the rights are looked at
    function called(p, name) {
      if (name === '' || name === '.' || name === '..' || /[\/\x00-\x1f\x7f]/.test(name)) fail(INVALID);
      if (Buffer.byteLength(name) > 255) fail(SAY.ENAMETOOLONG);
      if (!nameOk(name)) fail(nameOk(name.replace(/^\.+/, '')) ? DENIED : INVALID);       // (.x, or none a file here can have: ..\x)
      return [...p, name];
    }
    const offset = (n, end) => { if (!Number.isSafeInteger(n) || n < 0) fail(INVALID); if (n > end) fail('File too large'); return n; };
    const DO = {
      Tversion(m) {
        for (const x of fids.values()) shut(x);
        fids.clear();
        if (m.msize < 256) fail('version: message size too small');
        msize = Math.min(m.msize, MSIZE);
        return { type: 'Rversion', msize, version: /^9P2000/.test(m.version) ? '9P2000' : 'unknown' };
      },
      Tauth() { return fail('authentication not required'); },
      Tattach(m) {
        fresh(m.fid);
        const t = tree('anyone'), p = [];
        for (const n of m.aname.split('/')) if (n === '..') p.pop(); else if (n && n !== '.') { p.push(n); if (!t.look(p)) fail(NOT_THERE); }
        const f = t.look(p) || fail(NOT_THERE);
        fids.set(m.fid, { t, p });
        return { type: 'Rattach', qid: qid(f) };
      },
      Twalk(m) {
        const x = get(m.fid), qids = [];
        if (x.open) fail('fid already open');
        if (m.names.length > WALK_MAX) fail('too many names in a walk');
        if (m.newfid !== m.fid) fresh(m.newfid);
        let p = x.p;
        for (const n of m.names) {
          const q = n === '..' ? p.slice(0, -1) : n === '.' ? p : [...p, n], f = x.t.look(q);
          if (!f) break;
          p = q; qids.push(qid(f));
        }
        if (m.names.length && !qids.length) fail(NOT_THERE);
        if (qids.length === m.names.length) fids.set(m.newfid, { t: x.t, p });
        return { type: 'Rwalk', qids };
      },
      Topen(m) {
        const x = get(m.fid), f = there(x), way = m.mode & 3, writes = way === N.OWRITE || way === N.ORDWR || !!(m.mode & N.OTRUNC);
        if (x.open) fail('fid already open');
        if (writes && f.dir) fail(SAY.EISDIR);
        if (writes && !x.t.canWrite(x.p)) fail(DENIED);
        if (m.mode & N.ORCLOSE) change(x, x.p);
        if (!f.dir) { x.fd = fs.openSync(f.file, writes ? 'r+' : 'r'); if (m.mode & N.OTRUNC) fs.ftruncateSync(x.fd, 0); }
        Object.assign(x, { open: true, dir: f.dir, way, gone: !!(m.mode & N.ORCLOSE) });
        return { type: 'Ropen', qid: qid(f), iounit: 0 };
      },
      Tcreate(m) {
        const x = get(m.fid), f = there(x), dir = m.perm >>> 0 >= N.DMDIR, way = m.mode & 3;
        if (x.open) fail('fid already open');
        if (!f.dir) fail(SAY.ENOTDIR);
        const p = called(x.p, m.name);
        change(x, p);
        if (!f.file) fail(DENIED);
        const file = path.join(f.file, m.name);
        if (dir) { if (way !== N.OREAD) fail(SAY.EISDIR); fs.mkdirSync(file); } else x.fd = fs.openSync(file, 'wx+');
        Object.assign(x, { p, open: true, dir, way, gone: !!(m.mode & N.ORCLOSE) });
        return { type: 'Rcreate', qid: qid(there(x)), iounit: 0 };
      },
      Tread(m) {
        const x = get(m.fid), most = Math.min(m.count, msize - N.IOHDRSZ);
        if (!x.open || x.way === N.OWRITE) fail('fid not open for reading');
        if (!x.dir) { const b = Buffer.alloc(most); return { type: 'Rread', data: b.subarray(0, fs.readSync(x.fd, b, 0, most, offset(m.offset, Infinity))) }; }
        if (!m.offset) { x.left = x.t.list(there(x)).map(f => N.packStat(stat(x.t, f))); x.off = 0; }
        if (m.offset !== x.off) fail(INVALID);
        const out = [];
        while (x.left.length && out.length + x.left[0].length <= most) out.push(...x.left.shift());
        if (!out.length && x.left.length) fail(INVALID);       // (Room for none: not the end)
        x.off += out.length;
        return { type: 'Rread', data: out };
      },
      Twrite(m) {
        const x = get(m.fid);
        if (!x.open || x.dir || x.way !== N.OWRITE && x.way !== N.ORDWR) fail('fid not open for writing');
        const at = offset(m.offset, fs.fstatSync(x.fd).size + AHEAD);
        return { type: 'Rwrite', count: fs.writeSync(x.fd, Buffer.from(m.data), 0, m.data.length, at) };
      },
      Tstat(m) { const x = get(m.fid); return { type: 'Rstat', stat: stat(x.t, there(x)) }; },
      // A new name, a length, a time: each asked about before any is done.  (A mode that isn't what it has already isn't this host's to give)
      Twstat(m) {
        const x = get(m.fid), f = there(x), s = m.stat, now = stat(x.t, f), name = s.name !== '' && s.name !== now.name;
        let to = null;
        if (name) { to = called(x.p.slice(0, -1), s.name); change(x, x.p); change(x, to); }
        if (s.length >= 0 && f.dir) fail(SAY.EISDIR);
        if ((s.length >= 0 || s.mtime !== 0xFFFFFFFF) && !(x.t.canWrite(x.p) && f.file)) fail(DENIED);
        if (s.mode !== 0xFFFFFFFF && (s.mode & 0o777) !== (now.mode & 0o777)) fail(DENIED);
        if (name) {
          const file = path.join(path.dirname(f.file), s.name);
          let old = null;
          try { old = fs.lstatSync(file, { bigint: true }); } catch (e) { if (e.code !== 'ENOENT') throw e; }
          if (old && idOf(old.dev + ':' + old.ino) !== f.id) fail(SAY.EEXIST);          // (Itself: its letters' case changed)
          fs.renameSync(f.file, file);
          x.p = to; f.file = file;
        }
        if (s.length >= 0) fs.truncateSync(f.file, s.length);
        if (s.mtime !== 0xFFFFFFFF) fs.utimesSync(f.file, s.mtime, s.mtime);
        return { type: 'Rwstat' };
      },
      Tremove(m) { const x = get(m.fid); fids.delete(m.fid); shut(x); remove(x); return { type: 'Rremove' }; },
      Tclunk(m) { const x = get(m.fid); fids.delete(m.fid); shut(x); if (x.gone) remove(x); return { type: 'Rclunk' }; },
      Tflush() { return { type: 'Rflush' }; },                 // (Each is answered before the next is looked at)
    };
    const answer = m => {
      try {
        const f = Object.prototype.hasOwnProperty.call(DO, m.type) ? DO[m.type] : fail('not a request');
        if (!msize && m.type !== 'Tversion') fail('no version yet');
        return f(m);
      } catch (e) { return { type: 'Rerror', ename: e instanceof Fault ? e.message : SAY[e.code] || 'Input/output error' }; }
    };
    answer.end = () => { for (const x of fids.values()) { shut(x); if (x.gone) try { remove(x); } catch (e) {} } fids.clear(); };
    return answer;
  }
  return { reader, tree };
}

// ---- A connection's bytes: data(bytes) -> false if they aren't 9P; send(bytes) an answer's; busy(): the answers sent haven't gone yet, so
// no more for now (more() then, when they have)
function connection(pub, send, { busy = () => false, log = null } = {}) {
  const answer = pub.reader();
  let buf = Buffer.alloc(0);
  const more = () => {
    while (!busy() && buf.length >= 4) {
      const n = buf.readUInt32LE(0);
      if (n < 7 || n > MSIZE) return false;
      if (buf.length < n) break;
      const b = Uint8Array.from(buf.subarray(0, n));
      let m, r;
      buf = buf.subarray(n);
      try { m = N.unpack(b); r = answer(m); } catch (e) { m = { type: 'a message cut short', tag: b[5] | b[6] << 8 }; r = { type: 'Rerror', ename: INVALID }; }
      r.tag = m.tag;
      if (log) log((m.type[0] === 'T' ? N.summary(m) : m.type) + '  ->  ' + N.summary(r));
      send(N.pack(r));
    }
    return true;
  };
  return { data: d => { buf = Buffer.concat([buf, Buffer.from(d)]); return more(); }, more, waiting: () => buf.length > MSIZE, end: answer.end };
}

// ---- The command line
const USAGE = 'usage: node gridhost.js FILE [--log]\n  FILE\'s lines: bind new old     allow anyone read|write|nothing path     listen host[:port]\n';

// What's said as it starts: where it's reached, and what's there
function said(set, pub, name) {
  const { host, port } = set.listen, at = port === PORT ? '' : ':' + port, t = pub.tree('anyone'), alone = /^(localhost|127\.|::1$)/i.test(host);
  const out = [];
  if (alone) out.push(name + ': grid!localhost' + at + '/   for this PC\'s own programs   (Ctrl-C ends it)');
  else {
    const all = host === '0.0.0.0' || host === '::';
    const here = all ? Object.values(require('os').networkInterfaces()).flat().filter(a => a.family === 'IPv4' && !a.internal).map(a => a.address) : [host];
    out.push(name + ': ' + (here.length ? here : ['localhost']).map(h => 'grid!' + h + at + '/').join('  ') + '   other computers can reach it   (Ctrl-C ends it)');
  }
  const paths = new Map([...set.binds, ...set.allow].map(x => [shown(x.at), x.at])), width = Math.max(...[...paths.keys()].map(p => p.length)) + 2;
  for (const [p, q] of [...paths].sort((a, b) => a[0] < b[0] ? -1 : 1)) {
    const b = set.binds.find(b => shown(b.at) === p), a = set.allow.find(a => shown(a.at) === p), f = t.look(q);
    const right = a && a.right === NOTHING ? 'nothing' : t.canWrite(q) ? 'write' : 'read';
    out.push('  ' + p.padEnd(width) + right.padEnd(9) + (b ? b.from : f || right === 'nothing' ? '' : '(nothing is there now)'));
  }
  return out.join('\n');
}

function main(argv) {
  const files = argv.filter(a => a !== '--log'), log = argv.includes('--log');
  if (files.length !== 1 || files[0][0] === '-') { process.stderr.write(USAGE); process.exitCode = 2; return; }
  const name = files[0], stop = why => { process.stderr.write('gridhost: ' + name + ': ' + why + '\n'); process.exitCode = 1; };
  let set, pub;
  try { set = settings(fs.readFileSync(name, 'utf8'), path.dirname(path.resolve(name)), path.resolve(name)); pub = publish(set); } catch (e) {
    if (!(e instanceof Mistake) && !e.code) throw e;
    stop(e instanceof Mistake ? e.message : (SAY[e.code] || e.message));
    return;
  }
  let count = 0;
  const reader = sock => {
    const who = ++count;
    sock.setNoDelay(true); sock.setKeepAlive(true, 60000);
    const con = connection(pub, b => sock.write(Buffer.from(b)), { busy: () => sock.writableNeedDrain, log: log ? t => console.log(who + '  ' + t.replace(/[\x00-\x1f\x7f-\x9f]/g, '?')) : null });
    const on = ok => { if (!ok) sock.destroy(); else if (con.waiting()) sock.pause(); else sock.resume(); };
    sock.on('data', d => on(con.data(d)));
    sock.on('drain', () => on(con.more()));
    sock.on('error', () => {});
    sock.on('close', con.end);
  };
  // (localhost: this PC's two addresses for itself, as a program may try either)
  const { host, port } = set.listen, hosts = host === 'localhost' ? ['127.0.0.1', '::1'] : [host], servers = [];
  let up = 0, over = false;
  hosts.forEach((h, i) => {
    const s = require('net').createServer(reader);
    s.maxConnections = READERS;
    s.on('error', e => {
      if (over || i && e.code === 'EADDRNOTAVAIL') return;
      over = true; servers.forEach(x => x.close());
      stop(e.code === 'EADDRINUSE' ? 'port ' + port + ' is in use: is another host running?' : e.code === 'ENOTFOUND' || e.code === 'EADDRNOTAVAIL' ? 'listen ' + host + ': not one of this PC\'s addresses' : e.message);
    });
    servers.push(s);
    s.listen({ port, host: h, ipv6Only: h === '::1' }, () => { if (!over && !up++) console.log(said(set, pub, name)); });
  });
}

if (require.main === module) main(process.argv.slice(2));
module.exports = { settings, publish, connection, Mistake, PORT, USAGE };
