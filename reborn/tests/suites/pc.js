// ****************************************************************************
// pc.js - the PC tool's tests (/pc, XMODEM).  (tests.js, the index: the suites in
// their order; ../lib: the helpers they share)
'use strict';
const fs = require('fs');
const path = require('path');
const hydrafs = require('../../sim/tools/hydrafs.js');
const { createXmodemPeer } = require('../../sim/lib/xmpeer.js');
const { card, typed, expected, pcReport, ROM_BIN } = require('../lib/common.js');
const TESTS = path.join(__dirname, '..');   // (The tests' folder: their fixtures')

// The /pc tests' folder (the emulator as the PC tool: sim/lib/pchost.js), and the pc test's lines (as the tools
// test's): a listing, a file read, a file made by a redirect, a copy to the PC compared (its 512-byte writes go in
// frames of 128 bytes: the rest of each in the same request block, a fid other than the first's, as another /pc
// file is open), a directory made, a rename, a program run from the PC (by its path, and by its name through a
// bind), cd into it and a relative name, a directory and a file removed, missing names, the folder's files
const PC_FILES = () => ({ 'hello.txt': 'Hello from the PC\nline two\n', 'sub/x': 'x', 'sub/deep/': '',
  'bin/hi': fs.readFileSync(path.join(TESTS, '..', 'obj', 'samples', 'hi.hyx')) });
const PC_LINES = [
  ["ls /pc","bin/\nhello.txt\nsub/"],
  ["cat /pc/hello.txt","Hello from the PC\nline two"],
  ["ls -l /pc/sub","d-rw-rw-rw- P-        0 2026-10-03 15:04 deep\n--rw-rw-rw- P-        1 2026-10-03 15:04 x"],
  ["echo hi >/pc/new.txt; cat /pc/new.txt","hi"],
  ["{cp /rom/README /pc/r} </pc/hello.txt; cmp /rom/README /pc/r; echo $status",""],
  ["mkdir /pc/d; mv /pc/r /pc/rr; ls /pc","bin/\nd/\nhello.txt\nnew.txt\nrr\nsub/"],
  ["/pc/bin/hi Ann","Hello, Ann!",true],
  ["bind -a /pc/bin /bin; hi Bob","Hello, Bob!",true],
  ["cd /pc/sub; pwd; cat ../hello.txt | wc -l; cd","/pc/sub\n      2"],
  ["rmdir /pc/d; rm /pc/sub/x; cat /pc/nope; rm /pc/nope","cat: /pc/nope: not found\nrm: /pc/nope: not found"],
  ["ls /pc /pc/sub","bin/\nhello.txt\nnew.txt\nrr\nsub/\ndeep/"],
];
// The pc-img test's lines: /pc a HydraFS image on the PC, not a folder (the card's own order in a directory, and
// its stamps: the test's, for what's written too)
const PC_IMG_LINES = [
  ["echo b115200 >/dev/serctl",null],
  ["ls /pc","big\nhello.txt\nsub/\nbin/"],
  ["cat /pc/hello.txt","Hello from the PC\nline two"],
  ["ls -l /pc/sub","--rw-rw-rw- P-        1 2026-10-03 15:04 x\nd-rw-rw-rw- P-        0 2026-10-03 15:04 deep"],
  ["echo hi >/pc/new.txt; cat /pc/new.txt; ls -l /pc/new.txt","hi\n--rw-rw-rw- P-        3 2026-10-03 15:04 /pc/new.txt"],
  ["{cp /rom/README /pc/r} </pc/hello.txt; cmp /rom/README /pc/r; echo $status",""],
  ["cp /pc/big /pc/copy; cmp /pc/big /pc/copy; echo $status",""],
  ["mkdir /pc/d; mv /pc/r /pc/rr; ls /pc","big\nhello.txt\nsub/\nbin/\nnew.txt\nrr\ncopy\nd/"],
  ["/pc/bin/hi Ann","Hello, Ann!",true],
  ["echo shorter >/pc/copy; cat /pc/copy; ls -l /pc/copy","shorter\n--rw-rw-rw- P-        8 2026-10-03 15:04 /pc/copy"],
  ["echo more >>/pc/hello.txt; cat /pc/hello.txt | wc -l","      3"],
  ["mkdir /pc/d; echo no >/pc/sub; cat /pc/hello.txt/x","mkdir: /pc/d: already exists\nrc: /pc/sub: is a directory\ncat: /pc/hello.txt/x: not a directory"],
  ["rmdir /pc/sub; rmdir /pc/d; rm /pc/sub/x; cat /pc/nope; rm /pc/nope","rmdir: /pc/sub: directory not empty\ncat: /pc/nope: not found\nrm: /pc/nope: not found"],
  ["ls /pc /pc/sub","big\nhello.txt\nsub/\nbin/\nnew.txt\nrr\ncopy\ndeep/"],
];
// hydrafs.js's Volume, what serving an image needs of it beyond what the Hydra's commands ask in pc-img: a file's
// length set (longer: zeros; cut: its clusters given back, mid-cluster and to nothing), a write into a hole (the
// hole's part gets clusters, the rest stays one), a rename (and one refused: the name taken), the read-only bit;
// its errors' codes; and the free map right after all of it.  OUT: what's wrong
function hfsVolumeChecks(dir) {
  const f = [], img = path.join(dir, 'vol.img');
  fs.mkdirSync(dir, { recursive: true });
  hydrafs.mkfs(img, 1, 'VOL', undefined, true);
  const v = new hydrafs.Volume(img, { now: 0x2000 });
  const code = fn => { try { fn(); return 'none'; } catch (e) { return e.code || e.message; } };
  try {
    const C = v.cluster, a = v.create(v.root, 'a', 0);
    v.write(a, 0, Buffer.alloc(C + 100, 0x41));
    v.resize(v.lookup(v.root, 'a'), 3 * C + 7);                           // Longer: zeros
    let e = v.lookup(v.root, 'a'), d = v.read(e);
    if (e.size !== 3 * C + 7 || d[C + 99] !== 0x41 || d[C + 100] !== 0 || d[3 * C + 6] !== 0) f.push('a made longer: ' + e.size + ' bytes, or not zeros past its old end');
    v.resize(e, C + 50);                                                 // Cut, in a cluster
    e = v.lookup(v.root, 'a'); d = v.read(e);
    if (e.size !== C + 50 || d.length !== C + 50 || d[C + 49] !== 0x41 || v.extents(e).reduce((s, x) => s + x.len, 0) !== 2) f.push('a cut to a cluster and 50 bytes: ' + e.size + ' bytes in ' + v.extents(e).reduce((s, x) => s + x.len, 0) + ' clusters');
    v.resize(e, 2 * C); d = v.read(v.lookup(v.root, 'a'));               // Longer again: zeros where its cut bytes were
    if (d[C + 49] !== 0x41 || d[C + 50] !== 0 || d[C + 99] !== 0) f.push('a longer again: its cut bytes are back');
    v.resize(v.lookup(v.root, 'a'), 0);
    if (v.extents(v.lookup(v.root, 'a')).length) f.push('a cut to nothing still has clusters');
    // A hole: h's second to fourth clusters (as the Hydra's HydraFS leaves one), then a write into the third
    const h = v.create(v.root, 'h', 0);
    v.write(h, 0, Buffer.alloc(C, 0x42));
    const x0 = v.extents(v.lookup(v.root, 'h'))[0];
    let he = v.lookup(v.root, 'h');
    v.setExtents(he, [x0, { start: hydrafs.HOLE, len: 3 }]); he.size = 4 * C; v.writeEntry(he);
    v.write(v.lookup(v.root, 'h'), 2 * C + 10, Buffer.from('in the hole'));
    he = v.lookup(v.root, 'h'); d = v.read(he);
    const kinds = v.extents(he).map(x => (x.start === hydrafs.HOLE ? 'hole' : 'clusters') + ' ' + x.len).join(', ');
    if (kinds !== 'clusters 1, hole 1, clusters 1, hole 1') f.push('h\'s extents after a write into its hole: ' + kinds);
    if (d.length !== 4 * C || d[C - 1] !== 0x42 || d[C] !== 0 || d.toString('latin1', 2 * C + 10, 2 * C + 21) !== 'in the hole' || d[2 * C + 9] !== 0 || d[3 * C] !== 0) f.push('h read back after the write into its hole isn\'t right');
    v.resize(v.lookup(v.root, 'h'), 2 * C + 5);                           // Cut in its written cluster: the hole after it goes
    // Names
    v.rename(v.root, v.lookup(v.root, 'h'), 'hole.bin');
    if (!v.lookup(v.root, 'hole.bin') || v.lookup(v.root, 'h')) f.push('h renamed hole.bin: not so');
    const errs = [code(() => v.rename(v.root, v.lookup(v.root, 'a'), 'hole.bin')), code(() => v.rename(v.root, v.lookup(v.root, 'a'), 'x'.repeat(32))),
      code(() => v.create(v.root, 'a', 0)), code(() => v.walk('nope')), code(() => v.walk('a/b')), code(() => v.remove('/')),
      code(() => { v.mkdir('dd'); v.put('dd/f', Buffer.from('f')); v.remove('dd'); })].join(' ');
    if (errs !== 'EEXIST ENAMETOOLONG EEXIST ENOENT ENOTDIR EPERM ENOTEMPTY') f.push('the errors\' codes: ' + errs);
    v.setReadOnly(v.lookup(v.root, 'a'), true);
    if (!(v.lookup(v.root, 'a').mode & hydrafs.MODE_RO)) f.push('a read-only: its bit isn\'t set');
    v.setReadOnly(v.lookup(v.root, 'a'), false);
    if (v.lookup(v.root, 'a').mode & hydrafs.MODE_RO) f.push('a not read-only: its bit is set');
    if (v.lookup(v.root, 'hole.bin').stamp !== 0x2000) f.push('the volume\'s own stamp (now) isn\'t on its files');
    v.flush();
    const problems = v.check();
    if (problems.length) f.push('the free map after it all: ' + problems.slice(0, 3).join('; '));
  } catch (e) { f.push('hydrafs.js\'s Volume: ' + e.message); } finally { v.close(); }
  return f;
}
// The pc-ro test's lines: the folder served read-only
const PC_RO_LINES = [
  ["cat /pc/hello.txt","Hello"],
  ["echo no >/pc/x","rc: /pc/x: read-only"],
  ["echo no >/pc/hello.txt","rc: /pc/hello.txt: read-only"],
  ["rm /pc/hello.txt; mkdir /pc/d; mv /pc/hello.txt /pc/h","rm: /pc/hello.txt: read-only\nmkdir: /pc/d: read-only\nmv: /pc/hello.txt: read-only"],
  ["ls -l /pc","--r--r--r-- P-        6 2026-10-03 15:04 hello.txt"],
];
// The pc-long test's folder and lines: names on the PC too long for the Hydra's 31 bytes, each shown by a short name
// of its own (the start of the name, ~, 6 hex digits of a hash of the whole name, its extension: sim/tools/pcfs.js)
// that opens it, in a listing in the PC's order: three that start the same, one whose short name a real file has (so
// the next hash), a directory; files read, added to, renamed and removed by their short names, a short name with no
// file
const PC_LONG_FILES = () => ({ 'a-file-whose-name-is-much-too-long-for-the-hydra.txt': 'long one\n', 'NTUSER.DAT{b3615014-d183-11ee-bf9d-6805ca8d0d65}.TM.blf': 'blf\n',
  'NTUSER.DAT{b3615014-d183-11ee-bf9d-6805ca8d0d65}.TMContainer00000000000000000001.regtrans-ms': 'one\n', 'NTUSER.DAT{b3615014-d183-11ee-bf9d-6805ca8d0d65}.TMContainer00000000000000000002.regtrans-ms': 'two\n',
  'collides-with-a-real-file-of-the-same-name.txt': 'the long one\n', 'collides-with-a-real~CC359C.txt': 'the real one\n',
  'directory-with-a-name-too-long-to-fit/inner.txt': 'inner\n', 'short.txt': 'short\n' });
const PC_LONG_LINES = [
  ["ls /pc","NTUSER.DAT{b3615014-~E45A99.blf\nNTUSER.DAT{b3615014-d183~1BBD6C\nNTUSER.DAT{b3615014-d183~4D6C95\na-file-whose-name-is~F9AC06.txt\ncollides-with-a-real~341AD5.txt\ncollides-with-a-real~CC359C.txt\ndirectory-with-a-name-to~50DD3F/\nshort.txt"],
  ["cat /pc/a-file-whose-name-is~F9AC06.txt","long one"],
  ["cat '/pc/NTUSER.DAT{b3615014-~E45A99.blf' '/pc/NTUSER.DAT{b3615014-d183~4D6C95'","blf\ntwo"],
  ["cat /pc/collides-with-a-real~341AD5.txt /pc/collides-with-a-real~CC359C.txt","the long one\nthe real one"],
  ["ls -l /pc/directory-with-a-name-to~50DD3F","--rw-rw-rw- P-        6 2026-10-03 15:04 inner.txt"],
  ["cd /pc/directory-with-a-name-to~50DD3F; pwd; cat inner.txt; cd","/pc/directory-with-a-name-to~50DD3F\ninner"],
  ["echo more >>/pc/a-file-whose-name-is~F9AC06.txt; cat /pc/a-file-whose-name-is~F9AC06.txt","long one\nmore"],
  ["mv '/pc/NTUSER.DAT{b3615014-d183~1BBD6C' /pc/renamed; rm '/pc/NTUSER.DAT{b3615014-~E45A99.blf'; cat /pc/renamed","one"],
  ["cat /pc/a-file-whose-name-is~000000.txt","cat: /pc/a-file-whose-name-is~000000.txt: not found"],
  ["ls /pc","NTUSER.DAT{b3615014-d183~4D6C95\na-file-whose-name-is~F9AC06.txt\ncollides-with-a-real~341AD5.txt\ncollides-with-a-real~CC359C.txt\ndirectory-with-a-name-to~50DD3F/\nrenamed\nshort.txt"],
];
// The pc-drives test's drives (the PC tool's --drives: each of the PC's drives at /pc by its letter; the test's two
// folders) and lines: the drives listed, files read and written on each (a letter in capitals too), nothing made,
// removed or renamed at the top
const PC_DRIVES = { c: { 'hello.txt': 'Hello from C\n', 'sub/x': 'x' }, d: { 'other.txt': 'Other from D\n' } };
const PC_DRIVES_LINES = [
  ["ls /pc","c/\nd/"],
  ["ls -l /pc","d-rw-rw-rw- P-        0 2026-10-03 15:04 c\nd-rw-rw-rw- P-        0 2026-10-03 15:04 d"],
  ["ls /pc/c /pc/d","hello.txt\nsub/\nother.txt"],
  ["cat /pc/c/hello.txt /pc/D/other.txt","Hello from C\nOther from D"],
  ["echo hi >/pc/d/new.txt; cp /pc/c/hello.txt /pc/d/copy.txt; cmp /pc/c/hello.txt /pc/d/copy.txt; echo $status",""],
  ["cd /pc/d; pwd; cat new.txt; cd","/pc/d\nhi"],
  ["mkdir /pc/e; echo x >/pc/f; rm /pc/c; mv /pc/c /pc/z","mkdir: /pc/e: not allowed\nrc: /pc/f: not allowed\nrm: /pc/c: not allowed\nmv: /pc/c: not allowed"],
  ["cat /pc/x/y /pc/c/nope","cat: /pc/x/y: not found\ncat: /pc/c/nope: not found"],
  ["ls /pc /pc/d","c/\nd/\ncopy.txt\nnew.txt\nother.txt"],
];
// A file of 120 lines (pc-two's), and a song (pc-song's: a note, then its loop, another, 0.6 s apart at 60 Hz)
const PC_BIG = () => Buffer.from([...Array(120)].map((_, i) => 'line ' + i + ' of the big file on the PC\n').join(''));
function PC_SONG() {
  const fm = pairs => [0x40 | pairs.length / 2, ...pairs];
  const voice = [0x20, 0xC7, 0x38, 0x00];
  for (const op of [0x00, 0x08, 0x10, 0x18]) voice.push(0x40 + op, 0x01, 0x60 + op, 0x10, 0x80 + op, 0x1F, 0xA0 + op, 0x00, 0xC0 + op, 0x00, 0xE0 + op, 0x0F);
  const note = kc => [...fm([0x28, kc, 0x30, 0x00, 0x08, 0x78]), 0x80 + 30, ...fm([0x08, 0x00]), 0x80 + 6];
  const intro = [...fm(voice), 0x05, 0x3F, 0x40, 0x82, 0x12, 0x34, ...note(0x3E)];    // (A PSG write; an extension)
  const loop = [...note(0x44)];
  const loopAt = 16 + intro.length;
  const hdr = [0x7A, 0x6D, 1, loopAt & 255, loopAt >> 8 & 255, loopAt >> 16, 0, 0, 0, 0x01, 0, 0, 60, 0, 0, 0];
  return Buffer.from([...hdr, ...intro, ...loop, 0x80]);
}
// The xmodem test's file: 3000 bytes, every value (Ctrl-C, Ctrl-], the frame marks ... too), its second 1K all SUB
// (the padding's byte: held back, then written, as data comes after it), its last byte not SUB
const XM_DATA = () => Buffer.from(Array.from({ length: 3000 }, (_, i) => i >= 1024 && i < 2048 ? 0x1A : i === 2999 ? 0x41 : (i * 7 + (i >> 8)) & 0xFF));

// ---- 9P (docs/design/plans/9P.md): the PC mounts the Hydra.  A 9P test's PC: the emulator's PC tool with its
// bridge (sim/lib/pchost.js, p9bridge.js), and a 9P client of the tests' own (sim/lib/ninep.js) at the bridge's TCP
// side, running steps once the console's output passes start (a function of its last 200 characters: by default
// rc's prompt after "exportfs &") and delay cycles more; then it types done's line at the console (an echo of
// 9p-done, which the test's expect waits for).  A step's keys (state.type(bytes, cycles)): typed at the console that
// many cycles on.  p9Host(...).make() the PC tool, for the test's machine (pcHost); or attach(host) one that serves
// a folder too (the test's pc, with ninep: its start(m), m.pc.host).  OUT: { host, results, faults() (the steps'
// faults, and a script that didn't end), stats() (the bridge's) }
const N9 = require('../../sim/lib/ninep.js');
const { createPcHost: createPcHost9 } = require('../../sim/lib/pchost.js');
const P9_STARTED = text => /exportfs &\r?\n(.|\r|\n)*% $/.test(text);
const P9_JS_ONLY = 'the 9P bridge runs on the emulator\'s clock (pchost.js\'s tick), which the danlang emulator doesn\'t give its PC host';
const P9_SEC = 3579545;                                   // (A second of the bridge's, in cycles)
function p9Host(steps, { start = P9_STARTED, delay = 2e6, damage, wait, done = 'echo 9p-done\r' } = {}) {
  const r = { host: null, results: null, steps: steps.length };
  let text = '', armed = -1, started = false;
  const timers = [], keys = s => Array.from(s, c => c.charCodeAt(0));
  r.attach = host => {
    r.host = host;
    const push = host.push, tick = host.tick;
    host.push = (b, t) => {
      const out = push(b, t);
      if (!started && armed < 0 && out.length) { text = (text + String.fromCharCode(...out)).slice(-200); if (start(text)) armed = t + delay; }
      return out;
    };
    host.tick = t => {
      tick(t);
      if (!started && armed >= 0 && t >= armed) { started = true; begin(); }
      for (let i = timers.length - 1; i >= 0; i--) if (t >= timers[i].at) { host.send(timers[i].bytes); timers.splice(i, 1); }
    };
    return host;
  };
  r.make = () => r.attach(createPcHost9({ damage, ninep: { wait } }));
  function begin() {
    let conn = null;
    const client = N9.createClient(bytes => conn.message(bytes));
    conn = r.host.bridge.connect({ send: bytes => client.recv(bytes) });
    const state = { type: (bytes, cycles) => timers.push({ at: r.host.cycle() + cycles, bytes: typeof bytes === 'string' ? keys(bytes) : bytes }) };
    N9.runScript(client, steps, results => { r.results = results; r.host.send(keys(done)); }, state);
  }
  r.faults = () => {
    const f = !r.results ? ['the 9P script didn\'t end (' + (started ? r.host.bridge.report() : 'not started') + ')'] : [];
    for (const x of r.results || []) if (x.fault) f.push(x.what + ': ' + x.fault);
    return f;
  };
  r.stats = () => r.host.bridge.stats;
  return r;
}
// A step's check: the answer is of type, and more(reply, state) has nothing to say (or says what's wrong)
const p9Want = (type, more) => (r, s) => r.type !== type ? 'got ' + N9.summary(r) + ', not ' + type : more ? more(r, s) || '' : '';
const p9Err = ename => r => r.type !== 'Rerror' ? 'got ' + N9.summary(r) + ', not an Rerror' : ename && r.ename !== ename ? 'Rerror "' + r.ename + '", not "' + ename + '"' : '';
const P9_TEXT = d => Buffer.from(d).toString('latin1');
const P9_README = () => fs.readFileSync(path.join(TESTS, '..', 'romfs', 'README'));
// A walk (fid to newfid, names): n qids answered (n: all of them, by default)
const p9Walk = (fid, newfid, names, n = names.length, what) => ({ what, send: { type: 'Twalk', fid, newfid, names },
  check: p9Want('Rwalk', r => r.qids.length !== n ? r.qids.length + ' qid(s), not ' + n : '') });
const p9Clunk = fid => ({ send: { type: 'Tclunk', fid }, check: p9Want('Rclunk') });
// The session's start: version (8192), an attach at the root (fid 0)
const P9_HELLO = [
  { send: { type: 'Tversion', msize: 8192, version: '9P2000' }, check: p9Want('Rversion', r => r.msize !== 8192 || r.version !== '9P2000' ? r.msize + ' ' + r.version : '') },
  { send: { type: 'Tattach', fid: 0, afid: N9.NOFID, uname: 'dan', aname: '' }, check: p9Want('Rattach', (r, s) => { s.root = r.qid; return r.qid.type & N9.QTDIR ? '' : 'the root\'s qid isn\'t a directory\'s'; }) },
];
// A directory read to its end (fid, from offset 0): its entries into state[key]
const p9ReadDir = (fid, key, what) => [
  { run: s => { s[key] = []; s.off = 0; } },
  { what, send: s => ({ type: 'Tread', fid, offset: s.off, count: 8000 }), again: (r, s) => s.last > 0,
    check: p9Want('Rread', (r, s) => { s.last = r.data.length; s.off += r.data.length; for (const st of N9.unpackDir(r.data)) s[key].push(st); }) },
];
// A file read to its end (fid), into state[key]
const p9ReadAll = (fid, key, what) => [
  { run: s => { s[key] = Buffer.alloc(0); s.off = 0; } },
  { what, send: s => ({ type: 'Tread', fid, offset: s.off, count: 8000 }), again: (r, s) => s.last > 0,
    check: p9Want('Rread', (r, s) => { s.last = r.data.length; s.off += r.data.length; s[key] = Buffer.concat([s[key], Buffer.from(r.data)]); }) },
];
const P9_DONT = (more = {}) => Object.assign(N9.dontTouch(), more);
// The 9p test's steps: a session on the Hydra's files, through exportfs
const P9_STEPS = () => [
  { what: 'an msize too small for every answer (the bridge\'s Rerror, as Plan 9\'s lib9p has it)', send: { type: 'Tversion', msize: 200, version: '9P2000' }, check: p9Err('version: message size too small') },
  ...P9_HELLO,
  { what: 'Tauth', send: { type: 'Tauth', afid: 9, uname: 'dan', aname: '' }, check: p9Err('authentication not required') },
  p9Walk(0, 1, [], 0, 'a clone'),
  p9Walk(0, 2, ['rom', 'README'], 2, 'rom/README'),
  { send: { type: 'Topen', fid: 2, mode: N9.OREAD }, check: p9Want('Ropen', r => r.qid.type & N9.QTDIR ? 'a directory\'s qid' : r.iounit ? 'iounit ' + r.iounit + ', not 0' : '') },
  { what: 'README read, its first 229 bytes (the Hydra\'s most)', send: { type: 'Tread', fid: 2, offset: 0, count: 8000 },
    check: p9Want('Rread', r => P9_TEXT(r.data) !== P9_TEXT(P9_README().subarray(0, 229)) ? r.data.length + ' bytes: ' + JSON.stringify(P9_TEXT(r.data).slice(0, 40)) : '') },
  { what: 'README read at 229', send: { type: 'Tread', fid: 2, offset: 229, count: 100 },
    check: p9Want('Rread', r => P9_TEXT(r.data) !== P9_TEXT(P9_README().subarray(229, 329)) ? r.data.length + ' bytes: ' + JSON.stringify(P9_TEXT(r.data).slice(0, 40)) : '') },
  { what: 'README read past its end', send: { type: 'Tread', fid: 2, offset: 9999, count: 100 }, check: p9Want('Rread', r => r.data.length ? r.data.length + ' bytes' : '') },
  { what: 'README\'s stat', send: { type: 'Tstat', fid: 2 }, check: p9Want('Rstat', r => { const st = r.stat;
    return st.name !== 'README' || st.length !== P9_README().length || st.uid !== 'hydra' || st.gid !== 'hydra' || st.muid !== 'hydra' ||
      st.mode & N9.DMDIR || st.qid.type & N9.QTDIR || st.type !== 0x66 || st.mtime < 946684800 ? JSON.stringify(st) : ''; }) },
  p9Clunk(2),
  p9Walk(0, 3, ['rom', 'nosuch'], 1, 'a walk stopped at its second name'),
  { what: 'a walk\'s first name not found', send: { type: 'Twalk', fid: 0, newfid: 3, names: ['nosuch'] }, check: p9Err('No such file or directory') },
  { what: 'an open of a fid not walked to', send: { type: 'Topen', fid: 3, mode: N9.OREAD }, check: p9Err() },
  { what: 'a walk to a fid in use', send: { type: 'Twalk', fid: 0, newfid: 1, names: ['rom'] }, check: p9Err() },
  p9Walk(0, 4, ['rom', 'bin'], 2, 'rom/bin'),
  { send: { type: 'Topen', fid: 4, mode: N9.OREAD }, check: p9Want('Ropen', r => r.qid.type & N9.QTDIR ? '' : 'not a directory\'s qid') },
  ...p9ReadDir(4, 'bin', '/rom/bin read'),
  { what: '/rom/bin\'s names', run: s => { const names = s.bin.map(st => st.name).sort(); return names.join() !== ROM_BIN().join() ? names.join(' ') : ''; } },
  { what: '/rom/bin\'s entries', run: s => s.bin.filter(st => st.mode & N9.DMDIR || st.uid !== 'hydra' || !st.length).map(st => st.name).join(' ') },
  { what: 'a directory read at an offset not the last read\'s end', send: { type: 'Tread', fid: 4, offset: 7, count: 8000 }, check: p9Err() },
  p9Clunk(4),
  p9Walk(0, 5, ['sram']),
  { what: 'a file made', send: { type: 'Tcreate', fid: 5, name: 't9p.txt', perm: 0o644, mode: N9.ORDWR }, check: p9Want('Rcreate', r => r.qid.type & N9.QTDIR ? 'a directory\'s qid' : '') },
  { send: { type: 'Twrite', fid: 5, offset: 0, data: Buffer.from('hello from 9P\n') }, check: p9Want('Rwrite', r => r.count !== 14 ? r.count + ' written' : '') },
  { what: 'what was written, read back', send: { type: 'Tread', fid: 5, offset: 0, count: 100 }, check: p9Want('Rread', r => P9_TEXT(r.data) !== 'hello from 9P\n' ? JSON.stringify(P9_TEXT(r.data)) : '') },
  { what: 'an open of an open fid', send: { type: 'Topen', fid: 5, mode: N9.OREAD }, check: p9Err() },
  p9Clunk(5),
  p9Walk(0, 6, ['sram', 't9p.txt']),
  { what: 'a rename', send: { type: 'Twstat', fid: 6, stat: P9_DONT({ name: 'u9p.txt' }) }, check: p9Want('Rwstat') },
  p9Walk(0, 7, ['sram', 'u9p.txt'], 2, 'the new name'),
  p9Clunk(7),
  p9Walk(0, 7, ['sram', 't9p.txt'], 1, 'the old name gone'),
  { what: 'the renamed fid\'s stat', send: { type: 'Tstat', fid: 6 }, check: p9Want('Rstat', r => r.stat.name !== 'u9p.txt' || r.stat.length !== 14 ? JSON.stringify(r.stat) : '') },
  { what: 'a file made shorter (its length)', send: { type: 'Twstat', fid: 6, stat: P9_DONT({ length: 5 }) }, check: p9Want('Rwstat') },
  { send: { type: 'Tstat', fid: 6 }, check: p9Want('Rstat', r => r.stat.length !== 5 ? 'length ' + r.stat.length : '') },
  { what: 'a remove', send: { type: 'Tremove', fid: 6 }, check: p9Want('Rremove') },
  p9Walk(0, 7, ['sram', 'u9p.txt'], 1, 'the removed file gone'),
  { what: 'the removed fid gone', send: { type: 'Tstat', fid: 6 }, check: p9Err() },
  { what: 'the root\'s stat', send: { type: 'Tstat', fid: 0 }, check: p9Want('Rstat', r => r.stat.name !== '/' || !(r.stat.qid.type & N9.QTDIR) || !(r.stat.mode & N9.DMDIR) ? JSON.stringify(r.stat) : '') },
  p9Walk(0, 8, ['rom']),
  { what: 'a directory searched wherever it\'s read (/rom: r--r--r-- at the Hydra, r-xr-xr-x here)', send: { type: 'Tstat', fid: 8 }, check: p9Want('Rstat', r => (r.stat.mode & 0o777) !== 0o555 || !(r.stat.mode & N9.DMDIR) ? 'mode ' + r.stat.mode.toString(8) : '') },
  p9Clunk(8),
  p9Walk(0, 8, ['dev', 'time']),
  { send: { type: 'Topen', fid: 8, mode: N9.OREAD }, check: p9Want('Ropen') },
  { what: '/dev/time read', send: { type: 'Tread', fid: 8, offset: 0, count: 100 }, check: p9Want('Rread', r => /^\d{4}-\d\d-\d\d \d\d:\d\d:\d\d\n$/.test(P9_TEXT(r.data)) ? '' : JSON.stringify(P9_TEXT(r.data))) },
  p9Clunk(8),
  p9Walk(0, 9, ['sram']),
  { what: 'a directory made', send: { type: 'Tcreate', fid: 9, name: 'd9p', perm: (N9.DMDIR | 0o777) >>> 0, mode: N9.OREAD }, check: p9Want('Rcreate', r => r.qid.type & N9.QTDIR ? '' : 'not a directory\'s qid') },
  p9Clunk(9),
  p9Walk(0, 9, ['sram', 'd9p']),
  { what: 'the directory removed', send: { type: 'Tremove', fid: 9 }, check: p9Want('Rremove') },
  p9Walk(0, 10, ['rom']),
  { what: 'a file made in /rom', send: { type: 'Tcreate', fid: 10, name: 'x', perm: 0o644, mode: N9.OWRITE }, check: p9Err('Read-only file system') },
  p9Clunk(10),
  { what: 'a flush of nothing', send: { type: 'Tflush', oldtag: 999 }, check: p9Want('Rflush') },
  p9Walk(0, 11, ['rom', '..', 'dev'], 3, 'rom .. dev'),
  p9Clunk(11),
  { what: '.. at the root', send: { type: 'Twalk', fid: 0, newfid: 14, names: ['..'] }, check: p9Want('Rwalk', (r, s) => r.qids.length !== 1 || r.qids[0].path !== s.root.path ? N9.summary(r) : '') },
  p9Clunk(14),
  { what: 'two at once', sends: [{ type: 'Tstat', fid: 0 }, { type: 'Twalk', fid: 0, newfid: 15, names: ['rom', 'README'] }],
    check: rs => rs[0].type !== 'Rstat' || rs[1].type !== 'Rwalk' || rs[1].qids.length !== 2 ? rs.map(N9.summary).join(', ') : '' },
  { send: { type: 'Topen', fid: 15, mode: N9.OREAD }, check: p9Want('Ropen') },
  { what: 'a read and its flush at once (the read answered, then the flush)', sends: [{ type: 'Tread', tag: 500, fid: 15, offset: 0, count: 50 }, { type: 'Tflush', tag: 501, oldtag: 500 }],
    check: (rs, s, order) => order.map(r => r.type).join() !== 'Rread,Rflush' || P9_TEXT(rs[0].data) !== P9_TEXT(P9_README().subarray(0, 50)) ? order.map(N9.summary).join(', ') : '' },
  { what: 'a read flushed before it went (answered no more)', sends: [{ type: 'Tread', tag: 510, fid: 15, offset: 0, count: 10 }, { type: 'Tread', tag: 511, fid: 15, offset: 10, count: 10, noreply: true }, { type: 'Tflush', tag: 512, oldtag: 511 }],
    check: (rs, s, order) => order.map(r => r.type).join() !== 'Rflush,Rread' ? order.map(N9.summary).join(', ') : '' },
  p9Clunk(15),
  p9Walk(0, 13, ['sram']),
  { send: { type: 'Tcreate', fid: 13, name: 'keep9p', perm: 0o644, mode: N9.OWRITE }, check: p9Want('Rcreate') },
  { send: { type: 'Twrite', fid: 13, offset: 0, data: Buffer.from('made by 9P\n') }, check: p9Want('Rwrite', r => r.count !== 11 ? r.count + ' written' : '') },
  p9Clunk(13),
];
// The 9p-big test's: messages bigger than the Hydra's
const P9_BIG = () => Buffer.from([...Array(1010)].map((_, i) => 33 + i * 7 % 90));
const P9_BIG_STEPS = () => [
  ...P9_HELLO,
  p9Walk(0, 1, ['sram']),
  { send: { type: 'Tcreate', fid: 1, name: 'big9p', perm: 0o644, mode: N9.ORDWR }, check: p9Want('Rcreate') },
  { what: '1000 bytes written at once (the bridge\'s pieces)', send: { type: 'Twrite', fid: 1, offset: 0, data: P9_BIG().subarray(0, 1000) }, check: p9Want('Rwrite', r => r.count !== 1000 ? r.count + ' written' : '') },
  ...p9ReadAll(1, 'got', 'read back'),
  { what: 'what was read back', run: s => s.got.equals(P9_BIG().subarray(0, 1000)) ? '' : s.got.length + ' bytes, not the same' },
  { send: { type: 'Tstat', fid: 1 }, check: p9Want('Rstat', r => r.stat.length !== 1000 ? 'length ' + r.stat.length : '') },
  { what: '20 bytes at 990', send: { type: 'Twrite', fid: 1, offset: 990, data: P9_BIG().subarray(990, 1010) }, check: p9Want('Rwrite', r => r.count !== 20 ? r.count + ' written' : '') },
  { send: { type: 'Tstat', fid: 1 }, check: p9Want('Rstat', r => r.stat.length !== 1010 ? 'length ' + r.stat.length : '') },
  { what: 'read at 980', send: { type: 'Tread', fid: 1, offset: 980, count: 100 }, check: p9Want('Rread', r => Buffer.from(r.data).equals(P9_BIG().subarray(980)) ? '' : r.data.length + ' bytes, not the same') },
  p9Walk(0, 3, ['sram', 'big9p']),
  { what: 'an open that truncates', send: { type: 'Topen', fid: 3, mode: N9.OWRITE | N9.OTRUNC }, check: p9Want('Ropen') },
  { send: { type: 'Tstat', fid: 3 }, check: p9Want('Rstat', r => r.stat.length !== 0 ? 'length ' + r.stat.length : '') },
  p9Clunk(3),
  { what: 'a walk too big for the Hydra (the bridge\'s answer)', send: { type: 'Twalk', fid: 0, newfid: 2, names: ['a'.repeat(80), 'b'.repeat(80), 'c'.repeat(80)] }, check: p9Err('File name too long') },
  { what: 'a walk past PATH_MAX (exportfs\'s answer)', send: { type: 'Twalk', fid: 0, newfid: 2, names: ['x'.repeat(70)] }, check: p9Err('File name too long') },
  p9Walk(0, 2, ['sram', 'x'.repeat(70)], 1, 'a walk past PATH_MAX at its second name (stopped there)'),
  { what: 'a remove', send: { type: 'Tremove', fid: 1 }, check: p9Want('Rremove') },
];
// The 9p-damage test's: a session whose frames are damaged on the line (t2: the attach reaches the Hydra damaged, its
// N; q5: the create's answer reaches the PC damaged, and the Hydra gives it again from the one it kept)
const P9_DAMAGE_STEPS = () => [
  ...P9_HELLO,
  p9Walk(0, 1, ['sram']),
  { what: 'a create whose answer is damaged (the answer the Hydra kept, not a second create)', send: { type: 'Tcreate', fid: 1, name: 'dmg9p', perm: 0o644, mode: N9.ORDWR }, check: p9Want('Rcreate') },
  { send: { type: 'Twrite', fid: 1, offset: 0, data: Buffer.from('ok\n') }, check: p9Want('Rwrite', r => r.count !== 3 ? r.count + ' written' : '') },
  p9Clunk(1),
];
// The 9p-wait test's: a read that waits (/dev/wnew: for a window wanted, Ctrl-] c typed 6 s on), the bridge's tries
// meanwhile answered with W
const P9_WAIT_STEPS = () => [
  ...P9_HELLO,
  p9Walk(0, 1, ['dev', 'wnew']),
  { send: { type: 'Topen', fid: 1, mode: N9.OREAD }, check: p9Want('Ropen') },
  { what: 'a read of /dev/wnew (waiting for Ctrl-] c)', send: { type: 'Tread', fid: 1, offset: 0, count: 20 }, sent: s => s.type([0x1D, 0x63], 6 * P9_SEC),
    check: p9Want('Rread', r => /^\d+\n$/.test(P9_TEXT(r.data)) ? '' : JSON.stringify(P9_TEXT(r.data))) },
  p9Clunk(1),
];
// The 9p-two test's: files read through exportfs while a cp of /pc's runs (the /pc frames and 9P's on the line together)
const P9_TWO_STEPS = () => [
  ...P9_HELLO,
  p9Walk(0, 1, ['rom', 'README']),
  { send: { type: 'Topen', fid: 1, mode: N9.OREAD }, check: p9Want('Ropen') },
  ...p9ReadAll(1, 'readme', '/rom/README read'),
  { what: '/rom/README', run: s => s.readme.equals(P9_README()) ? '' : s.readme.length + ' bytes, not the same' },
  p9Walk(0, 2, ['pc', 'big']),
  { send: { type: 'Topen', fid: 2, mode: N9.OREAD }, check: p9Want('Ropen') },
  ...p9ReadAll(2, 'big', '/pc/big read'),
  { what: '/pc/big', run: s => s.big.equals(PC_BIG()) ? '' : s.big.length + ' bytes, not the same' },
];
// A step that runs hydra9p (sim/tools/hydra9p.js, the PC's 9P client for Windows, with no Linux) on the test's client
// with argv (its words after [HOST:]PORT): a session of its own (its version and attach), its local files
// state.files (a Map: hydra9p's memory, memCtx), then check({ code, out, err }, state) -> '' or what's wrong.  (Its
// require in the step: tests.js loads without it)
const p9Tool = (argv, check, what) => ({ what: what || 'hydra9p ' + argv.join(' '),
  task: (s, done, client) => {
    const H = require('../../sim/tools/hydra9p.js'), ctx = H.memCtx(s.files || (s.files = new Map()));
    H.run(argv, ctx, client.rpc, code => done(check({ code, out: ctx.outText(), err: ctx.errText() }, s) || ''));
  } });
const p9Said = r => 'exit ' + r.code + ', ' + JSON.stringify(r.out.slice(0, 200)) + (r.err ? ', ' + JSON.stringify(r.err) : '');
const p9Out = (want, code = 0) => r => r.code !== code || r.out !== want ? p9Said(r) : '';
const p9Fails = (code, re) => r => r.code !== code || r.out || !re.test(r.err) ? p9Said(r) : '';
const P9_NOTE = () => Buffer.from([...Array(600)].map((_, i) => 32 + i * 13 % 95));
// The 9p-tool test's: hydra9p's commands, and its errors
const P9_TOOL_STEPS = () => [
  p9Tool(['ls', '/rom'], p9Out('README\nbin/\ndoc/\nlib/\nsongs/\n')),
  p9Tool(['ls', '-l', '/rom/README'], r => r.code || !new RegExp('^-r--r--r-- +' + P9_README().length + ' \\d{4}-\\d\\d-\\d\\d \\d\\d:\\d\\d /rom/README\\n$').test(r.out) ? p9Said(r) : ''),
  p9Tool(['cat', '/rom/README'], r => r.code || r.out !== P9_TEXT(P9_README()) ? p9Said(r) : ''),
  { run: s => { s.files = new Map([['note.txt', P9_NOTE()]]); } },
  p9Tool(['put', 'note.txt', '/sram/t9tool.txt'], p9Out('')),
  p9Tool(['get', '/sram/t9tool.txt', 'back.txt'], p9Out('')),
  { what: 'what came back', run: s => s.files.has('back.txt') && Buffer.from(s.files.get('back.txt')).equals(P9_NOTE()) ? '' : 'back.txt: ' + (s.files.has('back.txt') ? s.files.get('back.txt').length + ' bytes, not the same' : 'none') },
  p9Tool(['stat', '/sram/t9tool.txt'], r => r.code || !/^name +t9tool\.txt$/m.test(r.out) || !/^length +600$/m.test(r.out) || !/^mode +-rw/m.test(r.out) ? p9Said(r) : ''),
  p9Tool(['mv', '/sram/t9tool.txt', 'u9tool.txt'], p9Out('')),
  p9Tool(['ls', '/sram'], r => r.code || !/^u9tool\.txt$/m.test(r.out) || /t9tool/.test(r.out) ? p9Said(r) : ''),
  p9Tool(['mkdir', '/sram/d9tool'], p9Out('')),
  p9Tool(['ls', '-l', '/sram'], r => r.code || !/^d[-rwx]{9} +\d+ \d{4}-\d\d-\d\d \d\d:\d\d d9tool\/$/m.test(r.out) || !/^-rw[-rwx]{7} +600 .* u9tool\.txt$/m.test(r.out) ? p9Said(r) : ''),
  p9Tool(['rm', '/sram/u9tool.txt', '/sram/d9tool'], p9Out('')),
  p9Tool(['ls', '/sram'], r => r.code || /9tool/.test(r.out) ? p9Said(r) : ''),
  p9Tool(['cat', '/rom/nothere'], p9Fails(1, /^hydra9p: \/rom\/nothere: No such file or directory\n$/)),
  p9Tool(['put', 'note.txt', '/rom/x'], p9Fails(1, /^hydra9p: \/rom\/x: Read-only file system\n$/)),
  p9Tool(['get', '/rom/bin'], p9Fails(1, /^hydra9p: \/rom\/bin: Is a directory\n$/)),
  p9Tool(['frob'], p9Fails(2, /^hydra9p: no command frob\nusage: /)),
  p9Tool(['cat', 'C:/Program Files/Git/rom/README'], p9Fails(2, /^hydra9p: C:\/Program Files\/Git\/rom\/README: a Windows path, not the Hydra's \(Git Bash/), 'a Windows path (Git Bash\'s of /rom/README) refused'),
];

module.exports = {
  tests: [
    {
      name: 'pc', what: '/pc (#P, the console driver\'s): a folder on the PC through the serial port, its frames between the console\'s bytes; files read, made, copied, renamed, removed; a program run from it',
      init: 't_rc', cycles: 250e6, pc: { files: PC_FILES },
      get machine() { return { input: typed(PC_LINES) }; },
      get expect() { return expected(PC_LINES); },
      check(m) {
        const f = pcReport(m, 1, 0, 0), at = n => path.join(m.pc.dir, n);
        if (fs.readFileSync(at('new.txt'), 'latin1') !== 'hi\n') f.push('new.txt on the PC: ' + JSON.stringify(fs.readFileSync(at('new.txt'), 'latin1')));
        if (!fs.readFileSync(at('rr')).equals(fs.readFileSync(path.join(TESTS, '..', 'romfs', 'README')))) f.push('rr on the PC isn\'t /rom/README');
        for (const n of ['d', 'r', 'sub/x']) if (fs.existsSync(at(n))) f.push(n + ' is still on the PC');
        return f;
      },
    },
    {
      name: 'pc-img', what: '/pc a HydraFS image file on the PC (the PC tool\'s folder can be an image: sim/tools/pcfs.js, hydrafs.js\'s Volume): its files read, a program run from it; files made, written, added to, made again shorter, copied (17K: several clusters), renamed, removed, a directory made and removed; its errors; then the image on the PC: the files as the Hydra left them, and its free map right (hydrafs.js check).  And the Volume\'s own: a length set, a write into a hole, a rename, the read-only bit, its errors\' codes',
      init: 't_rc', cycles: 400e6,
      pc: { image: { mb: 1, label: 'PCIMG' }, files: () => Object.assign({ big: Buffer.concat([PC_BIG(), PC_BIG(), PC_BIG(), PC_BIG()]) }, PC_FILES()) },
      get machine() { return { input: typed(PC_IMG_LINES) }; },
      get expect() { return expected(PC_IMG_LINES); },
      check(m) {
        const f = pcReport(m, 1, 0, 0), v = new hydrafs.Volume(m.pc.image, { readOnly: true });
        try {
          const bytes = n => { const e = v.tryWalk(n); return e && !e.isDir ? v.read(e) : Buffer.from('(no such file)'); };
          const text = n => bytes(n).toString('latin1'), big = Buffer.concat([PC_BIG(), PC_BIG(), PC_BIG(), PC_BIG()]);
          if (text('new.txt') !== 'hi\n') f.push('new.txt in the image: ' + JSON.stringify(text('new.txt')));
          if (text('copy') !== 'shorter\n') f.push('copy in the image: ' + JSON.stringify(text('copy').slice(0, 40)));
          if (text('hello.txt') !== 'Hello from the PC\nline two\nmore\n') f.push('hello.txt in the image: ' + JSON.stringify(text('hello.txt')));
          if (!bytes('big').equals(big)) f.push('big in the image isn\'t as it was');
          if (!bytes('rr').equals(fs.readFileSync(path.join(TESTS, '..', 'romfs', 'README')))) f.push('rr in the image isn\'t /rom/README');
          for (const n of ['d', 'r', 'sub/x']) if (v.tryWalk(n)) f.push(n + ' is still in the image');
          const problems = v.check();
          if (problems.length) f.push('the image\'s free map: ' + problems.slice(0, 3).join('; '));
          this.notes = [v.freeCount + ' of ' + v.clusters + ' clusters free'];
        } finally { v.close(); }
        f.push(...hfsVolumeChecks(path.join(path.dirname(m.pc.image), 'pc-img-vol')));
        return f;
      },
    },
    {
      name: 'pc-two', what: '/pc from two tasks at once (a pipeline: one reads a file, the other writes its copy): one request at a time, the other waiting its turn',
      init: 't_rc', cycles: 400e6, pc: { files: { big: PC_BIG } },
      machine: { input: 'ācat /pc/big | cat >/pc/copy; cmp /pc/big /pc/copy; echo $status\r' },
      expect: ['% cat /pc/big | cat >/pc/copy; cmp /pc/big /pc/copy; echo $status\n\n%'],
      check(m) {
        const f = pcReport(m, 1, 0, 0);
        if (!fs.readFileSync(path.join(m.pc.dir, 'copy')).equals(PC_BIG())) f.push('the copy on the PC isn\'t big');
        return f;
      },
    },
    {
      name: 'pc-fast', what: '/pc at 115200: a file copied on the PC through the Hydra and compared, no reply\'s byte lost (none asked for again: the ACIA\'s interrupt goes ahead of the tick\'s and timer 2\'s)',
      // (17K: some 530 requests.  Before, about one in 22 lost a byte and went again)
      init: 't_rc', cycles: 300e6, pc: { files: { big: () => Buffer.concat([PC_BIG(), PC_BIG(), PC_BIG(), PC_BIG()]) } },
      machine: { input: 'āecho b115200 >/dev/serctl\r' + 'ācp /pc/big /pc/copy; cmp /pc/big /pc/copy; echo $status\r' },
      expect: ['% cp /pc/big /pc/copy; cmp /pc/big /pc/copy; echo $status\n\n%'],
      check(m) {
        const f = pcReport(m, 1, 0, 0), big = Buffer.concat([PC_BIG(), PC_BIG(), PC_BIG(), PC_BIG()]);
        if (m.acia.pcLost) f.push(m.acia.pcLost + ' reply byte(s) lost (they came while the last was unread)');
        if (!fs.readFileSync(path.join(m.pc.dir, 'copy')).equals(big)) f.push('the copy on the PC isn\'t big');
        return f;
      },
    },
    {
      name: 'pc-song', what: 'a song played from /pc (play /pc/t.zsm 2), its loop twice more, in time: a read on the line doesn\'t hold a note up',
      init: 't_rc', cycles: 120e6, pc: { files: { 't.zsm': PC_SONG } },
      machine: { input: 'āplay /pc/t.zsm 2; echo $status\r' },
      expect: ['% play /pc/t.zsm 2; echo $status\n\n%'],
      check(m) {
        const f = pcReport(m, 1, 0, 0), mult = JSON.parse(fs.readFileSync(path.join(TESTS, '..', 'obj', 'build.json'), 'utf8')).clock || 1;
        const on = m.ym.keyOns.map(k => +k.match(/at cycle (\d+)/)[1]), want = 0.6 * 3579545 * mult, slack = 2 * 3579545 * mult / 200;
        if (on.length !== 4) return [...f, 'key-ons: ' + on.length + ', not 4'];
        for (let k = 1; k < 4; k++) if (Math.abs(on[k] - on[k - 1] - want) > slack)
          f.push('key-on ' + k + ' came ' + (on[k] - on[k - 1]) + ' cycles after the last, not 0.6 s (' + Math.round(want) + ', give or take two system ticks)');
        return f;
      },
    },
    {
      name: 'pc-ro', what: '/pc served read-only (the PC tool\'s --read-only): files read; a write, a create, a remove, a mkdir, a rename refused; the folder as it was',
      init: 't_rc', cycles: 120e6, pc: { files: { 'hello.txt': 'Hello\n' }, readOnly: true },
      get machine() { return { input: typed(PC_RO_LINES) }; },
      get expect() { return expected(PC_RO_LINES); },
      check(m) {
        const f = pcReport(m, 1, 0, 0);
        if (fs.readdirSync(m.pc.dir).join() !== 'hello.txt' || fs.readFileSync(path.join(m.pc.dir, 'hello.txt'), 'latin1') !== 'Hello\n') f.push('the folder changed: ' + fs.readdirSync(m.pc.dir).join());
        return f;
      },
    },
    {
      name: 'pc-long', what: '/pc\'s names too long for the Hydra (over 31 bytes): each shown by a short name of its own that opens it (the start, ~, a hash, the extension), a real file\'s name never taken; files read, added to, renamed and removed by them, a long-named directory',
      init: 't_rc', cycles: 200e6, pc: { files: PC_LONG_FILES },
      get machine() { return { input: typed(PC_LONG_LINES) }; },
      get expect() { return expected(PC_LONG_LINES); },
      check(m) {
        const f = pcReport(m, 1, 0, 0), at = n => path.join(m.pc.dir, n), files = fs.readdirSync(m.pc.dir).sort();
        const want = ['NTUSER.DAT{b3615014-d183-11ee-bf9d-6805ca8d0d65}.TMContainer00000000000000000002.regtrans-ms', 'a-file-whose-name-is-much-too-long-for-the-hydra.txt',
          'collides-with-a-real-file-of-the-same-name.txt', 'collides-with-a-real~CC359C.txt', 'directory-with-a-name-too-long-to-fit', 'renamed', 'short.txt'];
        if (files.join('|') !== want.join('|')) f.push('the PC\'s folder: ' + files.join(', '));
        else if (fs.readFileSync(at(want[1]), 'latin1') !== 'long one\nmore\n') f.push(want[1] + ' on the PC: ' + JSON.stringify(fs.readFileSync(at(want[1]), 'latin1')));
        return f;
      },
    },
    {
      name: 'pc-drives', what: '/pc the PC\'s drives (the PC tool\'s --drives): each at /pc by its letter (the test\'s two folders as c and d); files read and written on each, a capital letter too; nothing made, removed or renamed at the top',
      init: 't_rc', cycles: 200e6, pc: { drives: PC_DRIVES },
      get machine() { return { input: typed(PC_DRIVES_LINES) }; },
      get expect() { return expected(PC_DRIVES_LINES); },
      check(m) {
        const f = pcReport(m, 1, 0, 0), d = n => path.join(m.pc.dir, 'd', n);
        if (fs.readdirSync(m.pc.dir).sort().join() !== 'c,d') f.push('the PC\'s folder: ' + fs.readdirSync(m.pc.dir).sort().join(', '));
        if (fs.readdirSync(path.join(m.pc.dir, 'd')).sort().join() !== 'copy.txt,new.txt,other.txt') f.push('d on the PC: ' + fs.readdirSync(path.join(m.pc.dir, 'd')).sort().join(', '));
        else if (fs.readFileSync(d('new.txt'), 'latin1') !== 'hi\n' || fs.readFileSync(d('copy.txt'), 'latin1') !== 'Hello from C\n') f.push('d\'s new.txt or copy.txt on the PC isn\'t right');
        return f;
      },
    },
    {
      name: 'pc-none', what: '/pc with no PC tool: the attach (its bytes on the terminal) unanswered, an error a second on, each time; the console goes on',
      init: 't_rc', cycles: 80e6,
      machine: { input: 'āls /pc\rācat /pc/x\rāecho still here\r' },
      expect: ['% ls /pc\n\x1eA', 'ls: /pc: i/o error\n%', '% cat /pc/x\n\x1eA', 'cat: /pc/x: i/o error\n%', '% echo still here\nstill here\n%'],
    },
    {
      name: 'pc-damage', what: '/pc\'s frames damaged on the line: requests (the PC tool asks for them again: its NAK), a reply (the Hydra asks again, and the PC tool answers from its last reply); the answers right, nothing damaged shown; serctl counts them (2 nak, 1 damaged)',
      init: 't_rc', cycles: 140e6, pc: { files: { 'hello.txt': 'Hello from the PC\n' }, damage: ['q3', 'r4', 'q6'] },
      machine: { input: 'āls /pc\rācat /pc/hello.txt\rācat /pc/hello.txt\rācat /dev/serctl\r' },
      expect: ['% ls /pc\nhello.txt\n%', '% cat /pc/hello.txt\nHello from the PC\n% cat /pc/hello.txt\nHello from the PC\n%', ' req, 0 cut short, 0 unanswered, 1 damaged, 2 nak, 0 gone\nline 0 overruns, 0 framing errors, 0 dropped\n%'],
      check: m => pcReport(m, 1, 2, 1),
    },
    {
      name: '9p', jsOnly: P9_JS_ONLY, what: '9P: the PC mounts the Hydra (docs/design/plans/9P.md): exportfs serving the namespace on #c/ser9p, its frames between the console\'s bytes, the PC tool\'s bridge, a 9P client of the tests\' (sim/lib/ninep.js): a version, an attach, walks (whole, stopped, ..), files opened, read, made, written, renamed, made shorter, removed, a directory listed (/rom/bin), made and removed, stats, the errors Linux needs (their strings), a flush, two messages at once; what it made seen at the console',
      init: 't_rc', cycles: 400e6,
      get machine() { this.p9 = p9Host(P9_STEPS(), { done: 'cat /sram/keep9p; echo 9p-done\r' }); return { pcHost: this.p9.make(), input: 'āexportfs &\r' }; },
      expect: ['made by 9P\n9p-done\n'],
      check() {
        const f = this.p9.faults(), st = this.p9.stats();
        if (st.resends || st.failed) f.push('the bridge: ' + this.p9.host.bridge.report() + ' (none sent again)');
        return f;
      },
    },
    {
      name: '9p-big', jsOnly: P9_JS_ONLY, what: '9P: messages bigger than the Hydra\'s (its msize 240): a write of 1000 bytes (the bridge\'s pieces, answered once), reads cut to 229, a write past the end, an open that truncates; a walk too big (the bridge\'s Rerror) and one past PATH_MAX (exportfs\'s)',
      init: 't_rc', cycles: 300e6,
      get machine() { this.p9 = p9Host(P9_BIG_STEPS()); return { pcHost: this.p9.make(), input: 'āexportfs &\r' }; },
      expect: ['\n9p-done\n'],
      check() { return this.p9.faults(); },
    },
    {
      name: '9p-damage', jsOnly: P9_JS_ONLY, what: '9P\'s frames damaged on the line: a T-message (the Hydra\'s N: the bridge sends it again) and an R-message (the bridge sends its T again, and cons answers from the reply it kept: the create not done twice)',
      init: 't_rc', cycles: 300e6,
      get machine() { this.p9 = p9Host(P9_DAMAGE_STEPS(), { damage: ['t2', 'q5'] }); return { pcHost: this.p9.make(), input: 'āexportfs &\r' }; },
      expect: ['\n9p-done\n'],
      check() {
        const f = this.p9.faults(), st = this.p9.stats();
        if (st.naks !== 1 || st.damaged !== 1 || st.resends !== 2 || st.failed) f.push('the bridge: ' + this.p9.host.bridge.report() + ' (2 sent again, 1 it had damaged, 1 damaged on the way back)');
        return f;
      },
    },
    {
      name: '9p-wait', jsOnly: P9_JS_ONLY, what: '9P: a read that waits (/dev/wnew, for Ctrl-] c six seconds on): the bridge\'s tries meanwhile answered with W (a wait, not a try), the read\'s answer then',
      init: 't_rc', cycles: 400e6,
      get machine() { this.p9 = p9Host(P9_WAIT_STEPS(), { done: '\x1d0echo 9p-done\r' }); return { pcHost: this.p9.make(), input: 'āexportfs &\r' }; },
      expect: ['\n9p-done\n'],
      check() {
        const f = this.p9.faults(), st = this.p9.stats();
        if (st.waits < 1 || st.failed) f.push('the bridge: ' + this.p9.host.bridge.report() + ' (a wait or more, none unanswered)');
        return f;
      },
    },
    {
      name: '9p-two', jsOnly: P9_JS_ONLY, what: '9P and /pc on the line together: files read through exportfs (/rom/README, and /pc/big: a /pc request inside a 9P one) while a cp from /pc runs',
      init: 't_rc', cycles: 600e6, pc: { files: { big: PC_BIG }, ninep: {} },
      get machine() { this.p9 = p9Host(P9_TWO_STEPS()); return { input: 'āexportfs &\r' + 'ācp /pc/big /sram/big2; cmp /pc/big /sram/big2 && echo same\r' }; },
      start(m) { this.p9.attach(m.pc.host); },
      expect: ['same\n', '\n9p-done\n'],
      check(m) { return [...pcReport(m, 1, 0, 0), ...this.p9.faults()]; },
    },
    {
      name: '9p-none', jsOnly: P9_JS_ONLY, what: '9P with no exportfs on the Hydra (or a Hydra from before 9P): the bridge\'s tries unanswered, the client\'s Rerror; the console goes on',
      init: 't_rc', cycles: 200e6,
      get machine() {
        this.p9 = p9Host([{ send: { type: 'Tversion', msize: 8192, version: '9P2000' }, check: p9Err('the Hydra doesn\'t answer: is exportfs running?') }], { start: t => /% $/.test(t) });
        return { pcHost: this.p9.make() };
      },
      expect: ['\n9p-done\n'],
      check() {
        const f = this.p9.faults(), st = this.p9.stats();
        if (st.resends !== 2 || st.failed !== 1) f.push('the bridge: ' + this.p9.host.bridge.report() + ' (2 sent again, 1 unanswered)');
        return f;
      },
    },
    {
      name: '9p-tool', jsOnly: P9_JS_ONLY, what: 'hydra9p (sim/tools/hydra9p.js), the PC\'s 9P client for Windows: ls and ls -l, cat, a file put and got back, stat, mv, mkdir, rm, each a session of its own through the bridge; its errors (a file not there, /rom read-only, a directory got, a command it doesn\'t know, a Windows path for the Hydra\'s)',
      init: 't_rc', cycles: 400e6,
      get machine() { this.p9 = p9Host(P9_TOOL_STEPS()); return { pcHost: this.p9.make(), input: 'āexportfs &\r' }; },
      expect: ['\n9p-done\n'],
      check() { return this.p9.faults(); },
    },
    {
      name: 'xmodem', what: 'xmodem: a file received (1K blocks, a CRC; one damaged, one sent twice) and sent back (128-byte blocks, a checksum, one NAKed; 1K ones), the same; Ctrl-C at its start; the PC cancelling; 115200',
      init: 't_rc', cycles: 200e6,
      // (The emulator the PC's end: sim/lib/xmpeer.js.  The -s sessions' start, NAK or C, typed as a key.  At 115200,
      // 1K blocks received: one comes faster than it can be taken, what's behind waiting in the console's receive ring)
      get machine() {
        this.peer = createXmodemPeer([
          { trigger: 'xmodem -r /ram/x\r\n', role: 'send', data: XM_DATA(), k: true, damage: [2], again: [1] },
          { trigger: 'xmodem -s /ram/x\r\n', role: 'receive', crc: false, nak: [3] },
          { trigger: 'xmodem -s -k /ram/x\r\n', role: 'receive', crc: true },
          { trigger: 'xmodem -r /ram/y\r\n', role: 'send', data: XM_DATA(), cancel: 2 },
          { trigger: 'xmodem -r /ram/w\r\n', role: 'send', data: XM_DATA(), k: true },
          { trigger: 'xmodem -s -k /ram/w\r\n', role: 'receive', crc: true },
        ]);
        // (flow 'none': the PC's end takes every byte, XON and XOFF too, as a terminal does in a binary transfer)
        return { pcHost: this.peer, flow: 'none', input: 'āxmodem -r /ram/x\r' + 'āxmodem -s /ram/x\rĀ\x15' + 'āxmodem -s -k /ram/x\rĀC' +
          'āxmodem -r /ram/z\rĀ\x03' + 'āxmodem -r /ram/y\r' + 'āecho $status; xmodem /ram/x\r' +
          'āecho b115200 >/dev/serctl; xmodem -r /ram/w\r' + 'āxmodem -s -k /ram/w\rĀC' };
      },
      expect: ['% xmodem -r /ram/x\n/ram/x: 3000 bytes\n%', '% xmodem -s /ram/x\n/ram/x: 3000 bytes\n%', '% xmodem -s -k /ram/x\n/ram/x: 3000 bytes\n%',
        'xmodem: /ram/z: cancelled\n%', '% xmodem -r /ram/y\nxmodem: /ram/y: cancelled\n%',
        '% echo $status; xmodem /ram/x\ncancelled\nusage: xmodem -r file | -s [-k] file\n%',
        '% echo b115200 >/dev/serctl; xmodem -r /ram/w\n/ram/w: 3000 bytes\n%', '% xmodem -s -k /ram/w\n/ram/w: 3000 bytes\n%'],
      // (Each session's data back as the file, and SUBs to its blocks' end: 128-byte blocks, and 1K ones)
      check() {
        const f = [], [rx, tx, tk, can, rx115, tk115] = this.peer.sessions, data = XM_DATA();
        this.notes = this.peer.sessions.map((s, i) => 'session ' + (i + 1) + ': ' + (s.log || ['never armed']).join(', '));
        if (rx.done !== true || !rx.log.includes('damaged 2') || !rx.log.includes('again 1')) f.push('receiving: ' + (rx.log || []).join(', '));
        if (tx.done !== true || !tx.log.includes('nak 3')) f.push('sending back: ' + (tx.log || []).join(', '));
        if (tk.done !== true || tk.log.filter(l => / 1K$/.test(l)).length !== 3) f.push('sending back, 1K: ' + (tk.log || []).join(', '));
        if (rx115.done !== true) f.push('receiving at 115200: ' + (rx115.log || []).join(', '));
        for (const [s, block] of [[tx, 128], [tk, 1024], [tk115, 1024]]) {
          const back = Buffer.from(s.got || []), pad = Math.ceil(data.length / block) * block;
          if (back.length !== pad || !back.subarray(0, data.length).equals(data) || back.subarray(data.length).some(b => b !== 0x1A))
            f.push('sent back in ' + block + '-byte blocks: ' + back.length + ' bytes, not the file (' + data.length + ') and SUBs to ' + pad);
        }
        if (can.done !== 'cancelled') f.push('the PC\'s cancel: ' + (can.log || []).join(', '));
        return f;
      },
    },
  ],
};
