#!/usr/bin/env node
// ****************************************************************************
// hydra9p.js - a 9P2000 client for the command line, in Node.js alone (no packages, no Linux): the Hydra-16's files
// used from Windows (or anywhere Node.js runs), through the PC tool's bridge (hydrapc.js --9p) or the emulator's
// (run.js -i --9p), the Hydra's exportfs serving them (docs/design/plans/9P.md).  Each run is a session of its own:
// a version, an attach, the command, and goodbye; the bridge takes one client at a time, so not while Linux has the
// Hydra mounted.
//
// Usage: node hydra9p.js [HOST:]PORT [-a ANAME] COMMAND [ARGS]
//          [HOST:]PORT   the bridge's TCP port, the one --9p was given (HOST: 127.0.0.1, this PC, by default)
//   -a ANAME   the attach's name: a directory below the root to attach at (exportfs's), as Linux's aname
// The commands (a PATH is the Hydra's, from its root: /rom/README, or rom/README; LOCAL a file on this PC.  Git
// Bash makes a Windows path of a word that starts with /, so there it's rom/README; a Windows path for a PATH is
// refused, with that said):
//   ls [-l] [PATH ...]   a directory's names, sorted, a directory's with / after it (PATH the root, /, by default);
//                        a file's own name.  -l: each one's mode (as Unix's ls shows it), length, the time it was
//                        changed (UTC) and name.  Several PATHs: each directory's names after its PATH:
//   cat PATH ...         the files' bytes, one after another, to stdout
//   stat PATH            all its stat entry says, a line for each
//   get PATH [LOCAL]     the file copied here: LOCAL its name here (a folder: into it), by default its own name in
//                        this folder; - for stdout
//   put LOCAL|- PATH     LOCAL (-: stdin) copied to the Hydra: PATH made if it isn't there, and made empty first if it
//                        is; PATH a directory: into it, with LOCAL's name
//   rm PATH ...          files and empty directories removed
//   mkdir PATH ...       directories made
//   mv PATH NAME         PATH renamed NAME, in its own directory (9P's rename: NAME a name, or a path in the same
//                        directory; a move to another directory is a get, put and rm)
// Exit status: 0 all done; 1 something wasn't, each one said on stderr (hydra9p: PATH: what's wrong; the others go
// on); 2 the command line's wrong (its usage on stderr).  In PowerShell, a file that isn't text is copied with get,
// not cat and >, which makes text of what it's given.
//
// As a library (the tests', tests/tests.js's p9Tool): run(words, ctx, rpc, done) runs the words after [HOST:]PORT
// with rpc(msg, cb), a 9P client's (lib/ninep.js's createClient's rpc), and done(code) at its end; ctx is where its
// output goes and its local files are: fsCtx() this PC's (stdout, stderr and its files), memCtx(files) a memory's
// (files a Map of names to bytes; outText() and errText() what it wrote).  Each command is a generator: it yields
// the T-messages it sends and is given their answers, and drive() runs it on rpc, its answers now or later (no
// promises: the emulator's tests run without the event loop).
// ****************************************************************************
'use strict';
const N = require('./lib/ninep.js');

const MSIZE = 8192;                                      // The session's messages at most (the bridge's MSIZE_MAX)
const WALK_MAX = 16;                                     // A Twalk's names at most (9P's MAXWELEM)
const PERM_FILE = 0o644, PERM_DIR = (N.DMDIR | 0o777) >>> 0;
const USAGE = 'usage: node hydra9p.js [HOST:]PORT [-a ANAME] COMMAND [ARGS]\n' +
  '  ls [-l] [PATH ...]    cat PATH ...       stat PATH          get PATH [LOCAL]\n' +
  '  put LOCAL|- PATH      rm PATH ...        mkdir PATH ...     mv PATH NAME\n';
const ARGS = { ls: [0, Infinity], cat: [1, Infinity], stat: [1, 1], get: [1, 2], put: [2, 2], rm: [1, Infinity], mkdir: [1, Infinity], mv: [2, 2] };
const PATHS = { get: a => a.slice(0, 1), put: a => a.slice(1), mv: a => a.slice(0, 1) };   // (A command's Hydra PATHs: all its words, but these)
const NOT_THERE = 'No such file or directory', IS_DIR = 'Is a directory';

// Something that wasn't done: an Rerror's ename, or this tool's; said as hydra9p: PATH: what (path: its own PATH,
// a local file's)
class Fault extends Error {
  constructor(what, path) { super(what); this.path = path; }
}

// ---- The messages: call(msg) sends one and gives its answer, an Rerror thrown as a Fault
function* call(msg) {
  const r = yield msg;
  if (r.type === 'Rerror') throw new Fault(r.ename);
  if (r.type !== 'R' + msg.type.slice(1)) throw new Fault('the answer to ' + msg.type + ' is ' + r.type);
  return r;
}

// gen (a command's generator) run with rpc(msg, cb): each message it yields sent, its answer given to it; then
// done(error, its value).  (An answer in rpc itself goes on in the loop, not deeper)
function drive(gen, rpc, done) {
  let input, ready = false, busy = false, over = false;
  const end = (e, v) => { if (!over) { over = true; done(e, v); } };
  function go(r) {
    if (over) return;
    input = r; ready = true;
    if (busy) return;
    busy = true;
    while (ready && !over) {
      ready = false;
      let res;
      try { res = gen.next(input); } catch (e) { busy = false; end(e); return; }
      if (res.done) { busy = false; end(null, res.value); return; }
      try { rpc(res.value, go); } catch (e) { busy = false; end(e); return; }
    }
    busy = false;
  }
  go(undefined);
}

// ---- Paths: a PATH's names (the root's none), its last one, and its directory's
const names = p => String(p).split('/').filter(n => n && n !== '.');
const lastName = p => { const n = names(p); return n.length ? n[n.length - 1] : ''; };
const localName = p => String(p).split(/[\\/]/).filter(n => n).pop() || '';

// A new fid at path, walked from the root's (fid 0) WALK_MAX names at a time: { fid, qid }.  A name not there: a
// Fault, and no fid
function* walk(s, path) {
  const ns = names(path), fid = s.nextFid++;
  if (!ns.length) { yield* call({ type: 'Twalk', fid: 0, newfid: fid, names: [] }); return { fid, qid: s.root }; }
  let qid;
  for (let at = 0; at < ns.length; at += WALK_MAX) {
    const part = ns.slice(at, at + WALK_MAX);
    let r;
    try { r = yield* call({ type: 'Twalk', fid: at ? fid : 0, newfid: fid, names: part }); } catch (e) { if (at) yield* clunk(fid); throw e; }
    if (r.qids.length < part.length) { if (at) yield* clunk(fid); throw new Fault(NOT_THERE); }   // (Stopped part-way: newfid not made)
    qid = r.qids[r.qids.length - 1];
  }
  return { fid, qid };
}
// A fid let go (its error, if any, nothing to do about)
function* clunk(fid) {
  try { yield* call({ type: 'Tclunk', fid }); } catch (e) { if (!(e instanceof Fault)) throw e; }
}
// fid's bytes from offset 0 to the end (a read of none), each read's to each(bytes); a read's count the most a
// message can carry (and iounit's most)
function* readAll(s, fid, iounit, each) {
  const count = Math.min(s.msize - N.IOHDRSZ, iounit || Infinity);
  for (let off = 0; ;) {
    const r = yield* call({ type: 'Tread', fid, offset: off, count });
    if (!r.data.length) return;
    each(r.data);
    off += r.data.length;
  }
}
// The stat entries of a directory walked to (fid; opened here)
function* readDir(s, fid) {
  const o = yield* call({ type: 'Topen', fid, mode: N.OREAD }), out = [];
  yield* readAll(s, fid, o.iounit, d => { for (const st of N.unpackDir(d)) out.push(st); });
  return out;
}
// A file's bytes (path; a directory refused), as one Buffer
function* readFile(s, path) {
  const w = yield* walk(s, path), parts = [];
  try {
    if (w.qid.type & N.QTDIR) throw new Fault(IS_DIR);
    const o = yield* call({ type: 'Topen', fid: w.fid, mode: N.OREAD });
    yield* readAll(s, w.fid, o.iounit, d => parts.push(Buffer.from(d)));
  } finally { yield* clunk(w.fid); }
  return Buffer.concat(parts);
}

// ---- What's shown: a mode as Unix's ls has it, a time (seconds since 1970) in UTC
function modeText(mode) {
  let t = mode & N.DMDIR ? 'd' : '-';
  for (let sh = 6; sh >= 0; sh -= 3) t += (mode >> sh & 4 ? 'r' : '-') + (mode >> sh & 2 ? 'w' : '-') + (mode >> sh & 1 ? 'x' : '-');
  return t;
}
const timeText = (t, secs) => new Date(t * 1000).toISOString().slice(0, secs ? 19 : 16).replace('T', ' ');
const byName = (a, b) => a.name < b.name ? -1 : a.name > b.name ? 1 : 0;

// ---- The commands: each (s, a) a generator; what isn't done said, and s.code 1, each PATH's on its own
function* each(s, path, gen) {
  try { yield* gen(); } catch (e) {
    if (!(e instanceof Fault)) throw e;
    s.ctx.err('hydra9p: ' + (e.path === undefined ? path : e.path) + ': ' + e.message + '\n');
    s.code = 1;
  }
}
const CMDS = {
  *ls(s, a) {                                            // (As Unix's: the files named first, then each directory's names)
    const paths = a.args.length ? a.args : ['/'], files = [], dirs = [];
    for (const p of paths) {
      yield* each(s, p, function* () {
        const w = yield* walk(s, p);
        try {
          if (w.qid.type & N.QTDIR) dirs.push({ p, rows: (yield* readDir(s, w.fid)).sort(byName) });
          else files.push(Object.assign({}, (yield* call({ type: 'Tstat', fid: w.fid })).stat, { name: p }));
        } finally { yield* clunk(w.fid); }
      });
    }
    const lines = rows => {
      const wide = Math.max(0, ...rows.map(st => String(st.length).length));
      return rows.map(st => (a.long ? modeText(st.mode) + ' ' + String(st.length).padStart(wide) + ' ' + timeText(st.mtime) + ' ' : '') +
        st.name + (st.mode & N.DMDIR ? '/' : '') + '\n').join('');
    };
    const groups = files.length ? [lines(files)] : [];
    for (const d of dirs) groups.push((paths.length > 1 ? d.p + ':\n' : '') + lines(d.rows));
    if (groups.length) s.ctx.out(groups.join('\n'));
  },
  *cat(s, a) {
    for (const p of a.args) yield* each(s, p, function* () { s.ctx.out(yield* readFile(s, p)); });
  },
  *stat(s, a) {
    const p = a.args[0];
    yield* each(s, p, function* () {
      const w = yield* walk(s, p);
      let st;
      try { st = (yield* call({ type: 'Tstat', fid: w.fid })).stat; } finally { yield* clunk(w.fid); }
      const q = st.qid, kind = q.type & N.QTDIR ? 'directory' : q.type & N.QTAPPEND ? 'file (append only)' : 'file';
      const rows = [['name', st.name], ['type', kind], ['mode', modeText(st.mode) + ' (' + (st.mode & 0o777).toString(8).padStart(4, '0') + ')'],
        ['length', String(st.length)], ['mtime', timeText(st.mtime, true) + ' UTC'], ['atime', timeText(st.atime, true) + ' UTC'],
        ['uid', st.uid], ['gid', st.gid], ['muid', st.muid], ['qid', 'path ' + q.path.toString(16) + ' version ' + q.vers]];
      s.ctx.out(rows.map(([k, v]) => k.padEnd(7) + v + '\n').join(''));
    });
  },
  *get(s, a) {
    const p = a.args[0], local = a.args.length > 1 ? a.args[1] : lastName(p) || '.';
    yield* each(s, p, function* () {
      const data = yield* readFile(s, p);
      if (local === '-') { s.ctx.out(data); return; }
      try { s.ctx.write(local, data, lastName(p)); } catch (e) { throw new Fault(e.message, local); }
    });
  },
  *put(s, a) {
    const [local, p] = a.args;
    let data;
    try { data = s.ctx.read(local); } catch (e) { s.ctx.err('hydra9p: ' + local + ': ' + e.message + '\n'); s.code = 1; return; }
    let target = p;
    yield* each(s, p, function* () {
      let w = null;
      try { w = yield* walk(s, target); } catch (e) { if (!(e instanceof Fault)) throw e; }
      if (w && w.qid.type & N.QTDIR) {                   // (A directory: into it, LOCAL's name)
        yield* clunk(w.fid);
        if (local === '-' || !localName(local)) throw new Fault(IS_DIR);
        target = names(p).concat(localName(local)).join('/');
        w = null;
        try { w = yield* walk(s, target); } catch (e) { if (!(e instanceof Fault)) throw e; }
        if (w && w.qid.type & N.QTDIR) { yield* clunk(w.fid); throw new Fault(IS_DIR, target); }
      }
      let fid, iounit;
      try {
        if (w) { fid = w.fid; iounit = (yield* call({ type: 'Topen', fid, mode: N.OWRITE | N.OTRUNC })).iounit; }
        else {
          const ns = names(target);
          if (!ns.length) throw new Fault(IS_DIR);
          fid = (yield* walk(s, ns.slice(0, -1).join('/'))).fid;
          iounit = (yield* call({ type: 'Tcreate', fid, name: ns[ns.length - 1], perm: PERM_FILE, mode: N.OWRITE })).iounit;
        }
        const count = Math.min(s.msize - N.IOHDRSZ, iounit || Infinity);
        for (let off = 0; off < data.length; off += count) {
          const piece = data.subarray(off, off + count), r = yield* call({ type: 'Twrite', fid, offset: off, data: piece });
          if (r.count < piece.length) throw new Fault('a short write: ' + (off + r.count) + ' of ' + data.length + ' bytes written');
        }
      } catch (e) { if (e instanceof Fault && e.path === undefined && target !== p) e.path = target; throw e; }
      finally { if (fid !== undefined) yield* clunk(fid); }
    });
  },
  *rm(s, a) {
    for (const p of a.args) yield* each(s, p, function* () { const w = yield* walk(s, p); yield* call({ type: 'Tremove', fid: w.fid }); });   // (Tremove clunks it, done or not)
  },
  *mkdir(s, a) {
    for (const p of a.args) {
      yield* each(s, p, function* () {
        const ns = names(p);
        if (!ns.length) throw new Fault('File exists');
        const w = yield* walk(s, ns.slice(0, -1).join('/'));
        try { yield* call({ type: 'Tcreate', fid: w.fid, name: ns[ns.length - 1], perm: PERM_DIR, mode: N.OREAD }); } finally { yield* clunk(w.fid); }
      });
    }
  },
  *mv(s, a) {
    const [p, to] = a.args, from = names(p), dest = names(to);
    if (to.includes('/') && dest.slice(0, -1).join('/') !== from.slice(0, -1).join('/')) {
      s.ctx.err('hydra9p: ' + to + ': not in ' + p + '\'s directory (9P renames in a directory: a move to another is a get, put and rm)\n');
      s.code = 1;
      return;
    }
    yield* each(s, p, function* () {
      if (!dest.length) throw new Fault('no new name');
      const w = yield* walk(s, p);
      try { yield* call({ type: 'Twstat', fid: w.fid, stat: Object.assign(N.dontTouch(), { name: dest[dest.length - 1] }) }); } finally { yield* clunk(w.fid); }
    });
  },
};

// The words after [HOST:]PORT: { aname, cmd, args, long }, or { usage: what's wrong }
function parse(words) {
  let aname = '', i = 0;
  while (words[i] === '-a') {
    if (i + 1 >= words.length) return { usage: '-a needs a name' };
    aname = words[i + 1]; i += 2;
  }
  const cmd = words[i++];
  if (cmd === undefined) return { usage: 'no command' };
  if (!Object.prototype.hasOwnProperty.call(ARGS, cmd)) return { usage: 'no command ' + cmd };
  let args = words.slice(i), long = false;
  if (cmd === 'ls') {
    for (; args.length && args[0].startsWith('-') && args[0] !== '-'; args = args.slice(1)) {
      if (args[0] !== '-l') return { usage: 'ls: no option ' + args[0] };
      long = true;
    }
  }
  const [lo, hi] = ARGS[cmd];
  if (args.length < lo) return { usage: cmd + ': too few arguments' };
  if (args.length > hi) return { usage: cmd + ': too many arguments' };
  const win = (PATHS[cmd] ? PATHS[cmd](args) : args).find(p => /^[A-Za-z]:[\\/]/.test(p));
  if (win) return { usage: win + ': a Windows path, not the Hydra\'s (Git Bash makes one of a word that starts with /: leave the / off, rom/README)' };
  return { aname, cmd, args, long };
}

// A session: its version, its attach (fid 0), the command, the attach's fid let go; the exit status
function* session(a, ctx) {
  const s = { ctx, code: 0, msize: MSIZE, nextFid: 1, root: null };
  try {
    const v = yield* call({ type: 'Tversion', msize: MSIZE, version: '9P2000' });
    if (v.version !== '9P2000') throw new Fault('the server speaks ' + v.version + ', not 9P2000');
    s.msize = Math.min(v.msize, MSIZE);
    if (s.msize <= N.IOHDRSZ) throw new Fault('the server\'s messages are too small (' + v.msize + ' bytes)');
    s.root = (yield* call({ type: 'Tattach', fid: 0, afid: N.NOFID, uname: 'pc', aname: a.aname })).qid;
  } catch (e) {
    if (!(e instanceof Fault)) throw e;
    ctx.err('hydra9p: ' + e.message + '\n');
    return 1;
  }
  yield* CMDS[a.cmd](s, a);
  yield* clunk(0);
  return s.code;
}

// words (those after [HOST:]PORT) run on rpc; done(the exit status)
function run(words, ctx, rpc, done) {
  const a = parse(words);
  if (a.usage) { ctx.err('hydra9p: ' + a.usage + '\n' + USAGE); done(2); return; }
  drive(session(a, ctx), rpc, (e, code) => {
    if (e) { ctx.err('hydra9p: ' + (e && e.message || e) + '\n'); done(1); return; }
    done(code);
  });
}

// ---- Where the output goes and the local files are.  read(name) its bytes ('-': stdin), write(name, bytes,
// nameIn) (name a folder: nameIn in it); a local file's error thrown with a Unix string, as 9P's are
function fsCtx() {
  const fs = require('fs'), path = require('path');
  const SAY = { ENOENT: NOT_THERE, EISDIR: IS_DIR, ENOTDIR: 'Not a directory', EACCES: 'Permission denied', EPERM: 'Operation not permitted',
    EEXIST: 'File exists', ENOSPC: 'No space left on device', EBUSY: 'Device or resource busy' };
  const plain = f => (...args) => { try { return f(...args); } catch (e) { throw new Error(SAY[e.code] || e.message); } };
  return {
    out: d => { process.stdout.write(typeof d === 'string' ? d : Buffer.from(d)); },
    err: d => { process.stderr.write(d); },
    read: plain(name => name === '-' ? fs.readFileSync(0) : fs.readFileSync(name)),
    write: plain((name, data, nameIn) => {
      let f = name;
      if (nameIn && fs.existsSync(f) && fs.statSync(f).isDirectory()) f = path.join(f, nameIn);
      fs.writeFileSync(f, data);
    }),
  };
}
function memCtx(files = new Map()) {
  const out = [], err = [];
  return {
    files,
    out: d => { out.push(Buffer.from(d)); },
    err: d => { err.push(Buffer.from(d)); },
    read: name => { if (!files.has(name)) throw new Error(NOT_THERE); return Buffer.from(files.get(name)); },
    write: (name, data) => { files.set(name, Buffer.from(data)); },
    outText: () => Buffer.concat(out).toString('latin1'),
    errText: () => Buffer.concat(err).toString('latin1'),
  };
}

// ---- The command line: a TCP connection to the bridge, its messages each with its size first (as p9bridge.js's
// listenTcp cuts them)
function main(argv) {
  const words = argv.slice(2);
  const usage = what => { process.stderr.write((what ? 'hydra9p: ' + what + '\n' : '') + USAGE); process.exitCode = 2; };
  if (!words.length || words[0] === '-h' || words[0] === '--help') { usage(''); return; }
  const m = words[0].match(/^(?:(.*):)?(\d+)$/);
  if (!m) { usage('[HOST:]PORT first (the bridge\'s, --9p\'s), not ' + words[0]); return; }
  const a = parse(words.slice(1));
  if (a.usage) { usage(a.usage); return; }
  const host = m[1] || '127.0.0.1', port = +m[2], where = host + ':' + port;
  const net = require('net');
  const sock = net.connect(port, host);
  const client = N.createClient(bytes => { if (!sock.destroyed) sock.write(Buffer.from(bytes)); });
  let buf = Buffer.alloc(0), over = false;
  const finish = code => { if (over) return; over = true; process.exitCode = code; sock.end(); };
  const fail = what => { if (over) return; over = true; process.stderr.write('hydra9p: ' + where + ': ' + what + '\n'); process.exitCode = 1; sock.destroy(); };
  sock.on('connect', () => run(words.slice(1), fsCtx(), client.rpc, finish));
  sock.on('data', d => {
    buf = Buffer.concat([buf, d]);
    while (buf.length >= 4) {
      const size = buf.readUInt32LE(0);
      if (size < 7 || size > MSIZE) { fail('a message of ' + size + ' bytes: not 9P'); return; }
      if (buf.length < size) break;
      const msg = Uint8Array.from(buf.subarray(0, size));
      buf = buf.subarray(size);
      try { client.recv(msg); } catch (e) { fail(e.message); return; }
    }
  });
  sock.on('error', e => fail(e.code === 'ECONNREFUSED' ? 'nothing listening there (hydrapc.js --9p PORT, or run.js -i --9p PORT, first)' : e.message));
  sock.on('close', () => fail('the bridge closed the connection (one client at a time: is the Hydra mounted already?)'));
}

if (require.main === module) main(process.argv);

module.exports = { main, run, parse, drive, call, memCtx, fsCtx, modeText, timeText, USAGE, MSIZE };
