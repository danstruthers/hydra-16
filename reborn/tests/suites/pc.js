// ****************************************************************************
// pc.js - the PC tool's tests (/pc, XMODEM).  (tests.js, the index: the suites in
// their order; ../lib: the helpers they share)
'use strict';
const fs = require('fs');
const path = require('path');
const hydrafs = require('../../sim/tools/hydrafs.js');
const { createXmodemPeer } = require('../../sim/lib/xmpeer.js');
const { gridOf } = require('../gridhost.js');               // (/grid's hosts, no network)
const { bmxOf, read: readBmx, toolChecks } = require('../bmx.js');         // (surf's pictures, and the PC tool that makes them)
const { VT } = require('../../../base/sim/lib/vt.js');
const { card, typed, expected, pcReport, ROM_BIN, SDCARD, clockOf, shellCard, hylangCard } = require('../lib/common.js');
const { inTurn } = require('../lib/dq0.js');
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
// The grid test's hosts (tests/gridhost.js) and lines: each verb of the grid's as the files' own (a document read; one
// made; written again; removed; and an answer asked for: a write, then a read of the same open file, hylang's
// here), a port, a directory, names too long for the Hydra, and the errors
const GRID_LONG = 'a-document-whose-name-is-much-too-long.idml';
const GRID_HOSTS = () => ({
  'home:4743': { write: ['/notes'], tree: { '/index.idml': 'Welcome home\n', '/about.txt': 'About\n', '/notes': {}, '/notes/1.txt': 'one\n', '/big': PC_BIG(),
    ['/' + GRID_LONG]: 'a long name\n', '/greeting': { ask: t => 'Hello, ' + t + '.' } } },
  'home:4800': { tree: { '/x': 'another port\n' } },
  'refused:4743': { refused: true },
  'gone:4743': { tree: { '/x': 'x' }, hangup: 'Tread' },
  'liar:4743': { tree: { '/x': 'x' }, raw: m => m.type === 'Tread' ? N9.pack({ type: 'Rread', tag: m.tag, data: Buffer.alloc(9000) }) : null },
  'names:4743': { tree: { '/a': '', '/b': '', '/c': 'see\n' }, names: n => ({ a: '../up', b: 'be\x1b[2Jll' })[n] || n },
});
const GRID_ASK = `(def {fd} (sys-open "/grid/home/greeting" 2))
(sys-write fd "Ann") (sys-seek fd 0) (print (sys-read fd 100))
(sys-seek fd 0) (sys-write fd "Bob") (sys-seek fd 0) (print (sys-read fd 100))
(sys-close fd)
`;
const GRID_LINES = [
  ["echo b115200 >/dev/serctl",null],
  ["ls /grid",null],
  ["cat /grid/home/index.idml","Welcome home"],
  ["cat '/grid/home!4800/x' /grid/HOME!4743/about.txt","another port\nAbout"],
  ["ls /grid","home/\nhome!4800/"],
  ["ls /grid/home","index.idml\nabout.txt\nnotes/\nbig\na-document-whose-na~BE4F40.idml\ngreeting"],
  ["cat /grid/home/a-document*","a long name"],
  ["ls -l /grid/home/notes /grid/home/about.txt","--rw-rw-rw- P-        4 2026-10-03 15:04 1.txt\n--r--r--r-- P-        6 2026-10-03 15:04 /grid/home/about.txt"],
  ["echo new >/grid/home/notes/2.txt; cat /grid/home/notes/2.txt","new"],
  ["echo again >/grid/home/notes/2.txt; echo more >>/grid/home/notes/2.txt; cat /grid/home/notes/2.txt","again\nmore"],
  ["cp /grid/home/big /grid/home/notes/big; cmp /grid/home/big /grid/home/notes/big; echo $status",""],
  ["mv /grid/home/notes/2.txt /grid/home/notes/two; mkdir /grid/home/notes/d; rm /grid/home/notes/1.txt; ls /grid/home/notes","big\ntwo\nd/"],
  ["echo x >/grid/home/notes/d/x; rm /grid/home/notes/d; rm -r /grid/home/notes/d; echo $status; ls /grid/home/notes","rm: /grid/home/notes/d: directory not empty\n\nbig\ntwo"],
  ["hylang /pc/ask.hl","Hello, Ann.\nHello, Bob."],
  ["cd /grid/home/notes; pwd; cat ../about.txt; cd","/grid/home/notes\nAbout"],
  ["echo no >/grid/home/about.txt; rm /grid/home/about.txt; mkdir /grid/home/d","rc: /grid/home/about.txt: not allowed\nrm: /grid/home/about.txt: not allowed\nmkdir: /grid/home/d: not allowed"],
  ["cat /grid/home/nope; cat /grid/home/about.txt/x; cat /grid/nohost/x; cat /grid/refused/x","cat: /grid/home/nope: not found\ncat: /grid/home/about.txt/x: not found\ncat: /grid/nohost/x: no such device\ncat: /grid/refused/x: no such device"],
  ["cat '/grid/ho me/x'; cat /grid/home!0/x; echo x >/grid/x; rm /grid/home","cat: /grid/ho me/x: invalid argument\ncat: /grid/home!0/x: invalid argument\nrc: /grid/x: no such device\nrm: /grid/home: not allowed"],
  ["cp /grid/gone/x /ram/g; cp /grid/liar/x /ram/l; ls /grid/names; cat /grid/names/c","cp: /grid/gone/x: i/o error\ncp: /grid/liar/x: i/o error\nc\nsee"],
  ["cat /grid/gone/x /grid/names/c; echo $status","cat: /grid/gone/x: i/o error\nsee\n1"],
  ["cat </grid/gone/x; echo $status; tee /ram/t </grid/gone/x; echo $status","cat: fd 0: i/o error\n1\ntee: fd 0: i/o error\n1"],
  ["cat /pc/hello.txt","Hello from the PC"],
];
// textsurf's hosts and the lines its script test gives it
// (textsurf's long names: a page's SURF of 113 characters; its directory's, whose index.idml just fits; and one more's,
// whose index.idml doesn't: listed)
const TS_DEEP = 'd'.repeat(50) + '/' + 'e'.repeat(45), TS_LONG = 'grid!home/' + TS_DEEP + '/a.idml';
const TS_HOSTS = () => ({
  'home:4743': { tree: {
    '/index.idml': '~idml{~metadata{~title{Home}~look(name: hot, ink: red)}~document{~h1{Home}~p{See ~link(surf: two.idml){Two}, ~link(surf: notes){notes}, ' +
      '~link(surf: ../../far.txt){far}, ~link(surf: "file!/rom/README"){mine}, ~link(surf: "grid!FAR:4743/a.idml#end"){a} and ~hot{café}.}}}',
    '/two.idml': '~p{~link(surf: "grid!home/"){Home} ~link(surf: gone.idml){Gone} ~link(surf: cat.gif){Cat} ~link(surf: ask.idml){Ask}}',
    '/notes': {}, '/notes/1.txt': 'one ~b{not bold}\n  two }\n', '/notes/sub': {}, '/far.txt': 'far away\n', '/cat.gif': 'GIF89a',
    '/bad.idml': 'Good\n~p{never closed', '/' : {},
    ['/' + TS_DEEP.slice(0, 50)]: {}, ['/' + TS_DEEP]: {}, ['/' + TS_DEEP + '/a.idml']: '~p{far down}~p{~link(surf: b.idml){b} ~link(surf: "' + 'y'.repeat(50) + '"){long} ~link(surf: "./"){here} ~link(surf: "more/"){more}}',
    ['/' + TS_DEEP + '/b.idml']: '~p{beside it}', ['/' + TS_DEEP + '/more']: {}, ['/' + TS_DEEP + '/more/z']: 'z\n',
    '/ask.idml': '~form(id: f, surf: answer, method: submit){~input(name: who, value: Ann){Who} ~input(name: say){Say} ~input(type: check, name: big){Big} ~input(type: check, name: no, value: T){No} ~input(type: hidden, name: h, value: "a \\" b"){} ~input(type: button, action: submit){Send}}',
    '/answer': { ask: t => 'Got ' + t },
  } },
  'far:4743': { tree: { '/a.idml': '~p{top}~p(id: end){the end} ~link(surf: "' + 'x'.repeat(70) + '"){long}' } },
  'deaf:4743': { silent: true },
});
// (Each line, then what it's answered: its page's text, or what's said)
const TS_HOME = 'grid!home/index.idml  (b: back)\n\nHome\n====\n\nSee Two[1], notes[2], far[3], mine[4], a[5] and caf\u00c3\u00a9.\n';
const TS_TWO = 'grid!home/two.idml  (b: back)\n\nHome[1] Gone[2] Cat[3] Ask[4]\n';
const TS_ASK = (who, say, big) => 'grid!home/ask.idml  (b: back)\n\nWho: [' + who + '][1]\nSay: [' + say + '][2]\nBig: [' + big + '][3]\nNo: [x][4]\n<Send>[5]\n';
const TS_BAD = '* grid!home/bad.idml: line 2: ~p{ isn\'t closed\n\ngrid!home/bad.idml  (b: back)\n\nGood\n~p{never closed\n';
const TS_SCRIPT = [
  ['1', '\n' + TS_TWO],
  ['2', '* grid!home/gone.idml: not found\n'],
  ['3', '* grid!home/cat.gif: it isn\'t a text, and can\'t be shown\n'],
  ['4', '\n' + TS_ASK('Ann', '', ' ')],
  ['b', '\n' + TS_TWO],
  ['1', '\n' + TS_HOME],
  ['2', '\ngrid!home/notes/  (b: back)\n\ngrid!home/notes/\n================\n\n* 1.txt[1]\n* sub/[2]\n'],
  ['1', '\ngrid!home/notes/1.txt  (b: back)\n\none ~b{not bold}\n  two }\n'],
  ['b', '\ngrid!home/notes/  (b: back)\n'],
  ['b', '\n' + TS_HOME],
  ['3', '\ngrid!home/far.txt  (b: back)\n\nfar away\n'],
  ['b', '\n' + TS_HOME],
  ['4', '* file!/rom/README: a page of the grid\'s can\'t have the Hydra\'s own files\n'],
  ['5', '\ngrid!far/a.idml  (b: back)\n\ntop\n\nthe end\n\nlong[1]\n'],
  ['1', '* grid!far/' + 'x'.repeat(70) + ': not found\n'],
  ['g ' + TS_LONG, '\n' + TS_LONG + '  (b: back)\n\nfar down\n\nb[1] long[2] here[3] more[4]\n'],
  ['2', '* ' + 'y'.repeat(50) + ': it\'s too long\n'],
  ['1', '\n' + TS_LONG.replace('/a.', '/b.') + '  (b: back)\n\nbeside it\n'],
  ['b', '\n' + TS_LONG + '  (b: back)\n'],
  ['3', '\n' + TS_LONG.slice(0, -6) + '  (b: back)\n'],
  ['b', '\n' + TS_LONG + '  (b: back)\n'],
  ['4', '\n' + TS_LONG.slice(0, -6) + 'more/  (b: back)\n'],
  ['1', '\n' + TS_LONG.slice(0, -6) + 'more/z  (b: back)\n\nz\n'],
  ['g grid!home/ask.idml', '\n' + TS_ASK('Ann', '', ' ')],
  ['1 D"q', '\n' + TS_ASK('D"q', '', ' ')],
  ['3', '\n' + TS_ASK('D"q', '', 'x')],
  ['6', '* There\'s no 6 on the page\n'],
  ['l', '* The page\'s looks are off\n\n' + TS_ASK('D"q', '', 'x')],
  ['l', '* The page\'s looks are on\n\n' + TS_ASK('D"q', '', 'x')],
  ['5', '\ngrid!home/answer  (b: back)\n\nGot (hash {:who "D\\"q"} {:say ""} {:big T} {:no T} {:h "a \\" b"})\n'],
  ['r', '* This is a form\'s answer: b, and send it again\n'],
  ['b', '\n' + TS_ASK('Ann', '', ' ')],
  ['g bad.idml', TS_BAD],
  ['9 x', '* There\'s no 9 on the page\n'],
  ['g', '? N: follow, press or tick; N text: put it in; b back, r again, g SURF, t text, l looks, q quit\n'],
  ['g nowhere!x', '* nowhere!x: it isn\'t a SURF: grid!host/path\n'],
  ['g file!/rom/lib/shell', '\nfile!/rom/lib/shell  (b: back)\n'],
  ['q', '\nbin/\nlib/\n%'],                                      // (/ram: its files gone)
];
const TS_LINES = TS_SCRIPT.map(l => l[0]);
const TS_WANT = ['\n' + TS_HOME.replace('  (b: back)', ''), ...TS_SCRIPT.map(l => '\n> ' + l[0] + '\n' + l[1])];
// (The keys': each screen's lines, those that have something in them, in their turn)
const TS_HINT = 'Tab: choose  Enter: act  g: go to  b: back  ?: keys  q: quit', TS_EDIT = 'Enter: done  Tab: the next  Esc: as it was';
const TS_KEY_ASK = (who, say, end, big = ' ', no = '') => 'grid!home/ask.idml\n' + (no ? 'Who: [' + who + '][1]\nSay: [' + say + '][2]\nBig: [' + big + '][3]\nNo: [x][4]\n<Send>[5]\n' :
  'Who: [' + who + ']\nSay: [' + say + ']\nBig: [' + big + ']\nNo: [x]\n<Send>\n') + end;
const TS_KEY_HOME = 'grid!home/index.idml  Home\nHome\n====\nSee Two, notes, far, mine, a and caf\u00c3\u00a9.\n';
const TS_SCREENS = [
  'The grid\nFetching ...  Ctrl-C: stop', TS_KEY_HOME + TS_HINT,
  'grid!home/notes/  grid!home/notes/\ngrid!home/notes/\n================\n* 1.txt\n* sub/\n' + TS_HINT, TS_KEY_HOME + TS_HINT,
  'Find:', TS_KEY_HOME + TS_HINT, 'Go to:', 'grid!home/two.idml\nHome Gone Cat Ask\n' + TS_HINT, 'Number: 4', TS_KEY_ASK('Ann', '', TS_HINT),
  TS_KEY_ASK('Anny', '', TS_EDIT), TS_KEY_ASK('Ann', '', TS_HINT), TS_KEY_ASK('Annz', '', TS_HINT), TS_KEY_ASK('Annz', 'hi', TS_EDIT),
  'grid!home/answer\nGot (hash {:who "Annz"} {:say "hi"} {:no T} {:h "a \\" b"})\n' + TS_HINT, TS_KEY_ASK('Ann', '', TS_HINT),
  TS_KEY_ASK('Ann', '', TS_HINT, ' ', 1), 'grid!home/ask.idml\n~form(id: f, surf: answer, method: submit)', TS_KEY_ASK('Ann', '', TS_HINT, ' ', 1),
  'The page\'s looks are off', 'file!/rom/lib/textsurf/help.idml  Keys\nKeys\n====\n', '\nStopped',
];
// textsurf's forms with values longer than it can type (a server's conversation, kept in a hidden input: danlang's talk.dl), of
// every kind of character, as the host gets them.  What's sent is danlang's hash, as its freeze writes it: TF_HASH
const TF_FROZEN = s => '"' + s.replace(/[\x00-\x1f\x7f"\\]/g, c => ({ '\0': '\\0', '\x07': '\\a', '\b': '\\b', '\t': '\\t', '\n': '\\n', '\v': '\\v', '\f': '\\f', '\r': '\\r',
  '\x1b': '\\e', '"': '\\"', '\\': '\\\\' })[c] || '\\x' + c.charCodeAt(0).toString(16).toUpperCase().padStart(2, '0')) + '"';
const TF_HASH = l => '(hash' + l.map(([n, v]) => ' {:' + n + ' ' + (v === true ? 'T' : TF_FROZEN(v)) + '}').join('') + ')';
const TF_TEXT = n => { const p = ['say "yes" ', 'C:\\dir\\', 'caf\u00e9 ', '~b{x}, (y) ', '\u2014 \u{1f409} ', 'a\nb\tc ', '\x01\x07\x1b\x7f', '""\\\\', 'plain words here ']; let s = ''; for (let i = 0; s.length < n; i++) s += p[(i * i + (i >> 2)) % p.length]; return Array.from(s).slice(0, n).join(''); };
const TF_VALUE = s => '"' + s.replace(/["\\]/g, '\\$&') + '"';
const TF_HIDDEN = [['rest', TF_TEXT(1500)], ['l254', 'x'.repeat(253) + '"'], ['l255', 'x'.repeat(254) + '"'], ['l256', 'x'.repeat(255) + '"'], ['l510', 'y'.repeat(510)], ['l511', 'y'.repeat(510) + '\\'],
  ['none', ''], ['far', TF_TEXT(9000)]];
const TF_LONG = 'seen, ' + TF_TEXT(300), TF_LINES = 'one\ntwo \u2014 three';
const TF_INPUTS = l => l.map(([n, v]) => '~input(type: hidden, name: ' + n + ', value: ' + TF_VALUE(v) + '){}').join('');
const TF_SEND = '~input(type: button, action: submit){Send}}';
const TF_HOSTS = got => ({
  'home:4743': { tree: {
    '/index.idml': '~form(surf: echo, method: submit){~input(name: who, value: Ann){Who} ' + TF_INPUTS(TF_HIDDEN) + '~input(name: seen, value: ' + TF_VALUE(TF_LONG) + '){Seen} ' + TF_SEND,
    '/full.idml': '~form(surf: full, method: submit){' + TF_INPUTS([['rest', TF_TEXT(1500)]]) + TF_SEND,
    '/keys.idml': '~form(surf: echo, method: submit){~input(name: long, value: ' + TF_VALUE('z'.repeat(125)) + '){Long} ~input(name: lines, value: ' + TF_VALUE(TF_LINES) + '){Lines} ~input(name: fits, value: ' + 'w'.repeat(124) + '){Fits} ' + TF_SEND,
    '/code.idml': TC_PAGE('(tried {len (value :rest)}) (tried {len (attr :rest :value)}) (tried {grid :submit "echo" (value :f)}) (set-value :p "changed")\n(on :f :submit (fn {s d} {do (show (len (hash-get d :rest))) T}))',
      '~form(id: f, surf: echo, method: submit){' + TF_INPUTS([['rest', TF_TEXT(1500)]]) + TF_SEND + '~p(id: p){-}'),
    '/up.idml': TC_PAGE('(show "up")', '~p{x}'), '/part.idml': TC_PAGE('(tried {grid :submit "full" (value :f)})', '~form(id: f){' + TF_INPUTS([['rest', TF_TEXT(1500)]]) + '}~p{y}'),
    '/echo': { ask: t => { got.push(t); return 'Answer ' + got.length; } },
    '/full': { ask: t => { got.push('(full) ' + t); return 'Answered'; }, most: 1000 },
  } },
});
const TF_GRID = () => { const got = [], dial = gridOf(TF_HOSTS(got)); dial.got = got; return { dial }; };
const TF_SAID = '* The page says: ' + Buffer.byteLength(TF_TEXT(1500)) + '\n';           // (hylang's len: bytes)
// (hylang started by a page of its own: a line's answer is waited for 40 s at most, and it takes 12 of them on a 1.8D board)
const TF_SCRIPT = [
  ['1 D"q\\\u00e9', ['Who: [D"q\\\u00c3\u00a9][1]']], ['3', ['\nAnswer 1\n']], ['b', ['Who: [Ann][1]']], ['3', ['\nAnswer 2\n']],
  ['g full.idml', ['<Send>[1]']], ['1', ['* grid!home/full: i/o error\n']],
  ['g up.idml', ['* The page says: up\n']], ['g part.idml', ['* The page says: grid!home/full: i/o error\n']],
  ['g code.idml', [TF_SAID + TF_SAID + '* The page says: Answer 3\n', '<Send>[1]\n\nchanged\n']], ['1', [TF_SAID, '\nAnswer 4\n']], ['q', ['\nbin/\nlib/\n%']],
];
// (What the host got, and was to: where the first that's another is)
function tfGot(m, want) {
  const got = m.pc.grid.dial.got, f = got.length === want.length ? [] : [got.length + ' forms got, not ' + want.length];
  want.forEach((w, i) => {
    const g = got[i];
    if (g === undefined || g === w) return;
    let k = 0;
    while (g[k] === w[k]) k++;
    f.push('form ' + (i + 1) + ': ' + g.length + ' characters, not ' + w.length + '; at ' + k + ' ' + JSON.stringify(g.slice(Math.max(0, k - 20), k + 20)) + ', not ' + JSON.stringify(w.slice(Math.max(0, k - 20), k + 20)));
  });
  return f;
}
// textsurf's pages with code (step 6: surfer/code.inc, romfs/lib/hylang/page.hl): danlang's demo site's three
// (tests/grid/), what a page's code can do and can't, and code that never ends, or hogs memory, or asks and asks
const TC_SITE = n => fs.readFileSync(path.join(TESTS, 'grid', n + '.idml'), 'utf8').replace(/\r\n/g, '\n');
const TC_PAGE = (code, body) => '~idml{~metadata{~code{(fun {show x} {alert x}) (fun {tried code} {show (try (eval code) &err)})\n' + code + '}}~document{' + body + '}}';
const TC_HOSTS = () => ({
  'home:4743': { write: ['/notes'], tree: {
    '/': {}, '/index.idml': TC_SITE('index'), '/clock.idml': TC_SITE('clock'), '/notes.idml': TC_SITE('notes'), '/notes': {}, '/notes/a.txt': 'first note\n',
    '/greeting': { ask: t => 'Hello, ' + ((/:name "([^"]*)"/.exec(t) || [])[1] || '?') + '!' }, '/x.txt': 'x', '/other.idml': '~p{other}',
    '/values.idml': TC_PAGE('(tried {value :who}) (tried {value :ck}) (tried {value :f}) (tried {value :words}) (tried {attr :l :surf}) (tried {attr :l :none})\n' +
      '(set-value :who "café \\"q\\"") (set-value :ck T) (set-value :h 12) (tried {value :who}) (tried {value :f})\n' +
      '(tried {set-value :who {"a"}}) (tried {set-value :none 1}) (tried {set-attr :l :id "z"}) (set-attr :l :surf "x.txt") (tried {attr :l :surf})\n' +
      '(set-value :words {"a ~{} " {:b {{:id "in"}} "bold"} 5}) (tried {value :words}) (tried {value :in}) (set-look :b :text "plain") (alert (surf))\n' +
      '(tried {idml-read "~p{a ~b{c}}"}) (tried {idml-read "~p{a"}) (tried {idml-write {{:p {{:id "q"}} "x"}}})',
      '~form(id: f){~input(name: who, value: Ann){Who}~input(type: check, id: ck){C}~input(type: hidden, name: h, value: 1){}}~p(id: words){some ~b{words}}~link(id: l, surf: other.idml){L}'),
    '/bad.idml': TC_PAGE('(tried {grid :select "x.txt"}) (tried {grid :select "gone.txt"}) (tried {grid :select "grid!far/a"}) (tried {grid :select "file!/rom/README"}) (tried {grid :eat "x.txt"})\n' +
      '(tried {sys-exits 0}) (tried {p.tell "g" "x"}) (signal :surfer :end NIL) (tried {on "x" :press (fn {a b} {1})})\n' +
      '(on :evil :press (fn {a b} {alert "pressed"})) (on :go :follow (fn {a b} {show b})) (on :c :change (fn {a b} {show b})) (on :c :edit (fn {a b} {show (list :edit b)}))\n' +
      '(on :mine :won (fn {a b} {show (list a b)})) (signal :mine :won 120) (tried {await-any {{:none :x}} 0.2}) (on :page :unload (fn {a b} {alert (+ "bye " b)}))',
      '~form(id: "f\\") (sys-exits 9) (\\""){~input(id: "a) (sys-exits 9) (b", value: "\\")"){In}~input(type: button, id: evil, action: submit){Go}}~input(name: c){C}~link(id: go, surf: "other.idml#p"){L}'),
    '/dots.idml': TC_PAGE('(tried {grid :select "../../rom/README"}) (tried {grid :select "/a/../../../x.txt"}) (tried {grid :select "grid!../rom/README"}) (tried {grid :select "grid!./home/x.txt"})',
      '~link(surf: "../../rom/README"){A} ~link(surf: "grid!../rom/README"){B} ~link(surf: "grid!./home/x.txt"){C} ~form(surf: "grid!../ram/x"){~input(type: button, action: submit){D}}'),
    '/loop.idml': TC_PAGE('(while 1 1)', '~p{loops}'), '/hog.idml': TC_PAGE('(def {l} NIL) (while 1 (def {l} (cons (str-repeat "x" 2000) l)))', '~p{hogs}'),
    '/asks.idml': TC_PAGE('(dotimes {i 30} (grid :select "x.txt"))', '~p{asks}'), '/go.idml': TC_PAGE('(go "other.idml")', '~p{goes}'),
    '/stuck.idml': TC_PAGE('(set-value :s "begun") (while 1 1)', '~p(id: s){-}~input(name: i){In} ~link(surf: two.idml){Two}' + '~p{line}'.repeat(30)),
    '/two.idml': TC_PAGE('(on :keys :press (fn {s k} {set-value :s (list "key " (repr k))})) (on :page :scroll (fn {s d} {set-value :t (repr d)}))', '~p(id: s){two}~p(id: t){-}' + '~p{line}'.repeat(30)),
    '/pick.idml': TC_PAGE('(on :a :choose (fn {s d} {show s})) (on :a :leave (fn {s d} {show "a left"})) (on :c :change (fn {s d} {show d}))', '~p{~input(id: a){A}}~p{~input(id: b){B}}~p{~input(id: c){C}}'),
    '/ask.idml': TC_PAGE('(tried {grid :select "x.txt"})', '~p{asks}~link(surf: other.idml){O} ~link(surf: two.idml){T}'),
  } },
});
// (The script's lines, and what they're answered: in turn)
const TC_SCRIPT = [
  ['1 Dan', ['\nWhat\'s your name?: [Dan][1]\n']], ['2', ['\nHello, Dan!\n']],
  ['g notes.idml', ['\n| first note <delete>[1]\n', '\nYour note: [][2]\n']], ['2 A second', []],
  ['3', ['\n| A second <delete>[1]\n|\n| first note <delete>[2]\n', '\nYour note: [][3]\n']], ['1', ['\n| first note <delete>[1]\n', '\nYour note: [][2]\n']],
  ['g values.idml', ['Ann', 'NIL', '<hash>{{:who "Ann"} {:h "1"}}', 'some words', 'other.idml', 'NIL', 'caf\u00c3\u00a9 "q"', '<hash>{{:who "caf\u00c3\u00a9 \\"q\\""} {:ck T} {:h "12"}}',
    'An input\'s value is a text, a number, T or NIL', 'The page has no element none', '\'set-attr\' can\'t set that', 'x.txt', 'a ~{} bold5', 'bold', 'grid!home/values.idml',
    '{{:p NIL "a " {:b NIL "c"}}}', 'line 1: ~p{ isn\'t closed', '~p(id: "q"){x}'].map(s => '* The page says: ' + s + '\n').concat('Who: [caf\u00c3\u00a9 "q"][1]\nC: [x][2]\n\na ~{} bold5\n')],
  ['g bad.idml', ['x', 'grid!home/gone.txt: /grid/home/gone.txt: not found', 'A page may ask only the host it\'s from', 'It isn\'t a SURF, or it\'s too long for the Hydra', 'The grid has no verb :eat',
    'Unbound Symbol \'sys-exits\'', 'Unbound Symbol \'p.tell\'', '\'on\' expects an element\'s id, an atom', '{:mine 120}'].map(s => '* The page says: ' + s + '\n')],
  ['2', ['* The page says: pressed\n']], ['3 typed', ['* The page says: {:edit "typed"}\n* The page says: typed\n']],
  ['4', ['* The page says: grid!home/other.idml#p\n']], ['g other.idml', ['bye grid!home/other.idml']],
  ['g dots.idml', ['grid!home/rom/README: /grid/home/rom/README: not found', 'x', 'It isn\'t a SURF, or it\'s too long for the Hydra', 'It isn\'t a SURF, or it\'s too long for the Hydra'].map(s => '* The page says: ' + s + '\n')],
  ['1', ['* grid!home/rom/README: not found\n']], ['2', ['* grid!../rom/README: it isn\'t a SURF']], ['3', ['* grid!./home/x.txt: it isn\'t a SURF']], ['4', ['* grid!../ram/x: it isn\'t a SURF']],
  ['g pick.idml', ['\nA: [][1]\n']], ['1 tea for two', ['* The page says: :a\n', '\nA: [tea for two][1]\n']], ['2 x y', ['* The page says: a left\n', '\nA: [tea for two][1]\n', '\nB: [x y][2]\n']], ['3 z', ['* The page says: z\n', '\nC: [z][3]\n']],
  ['g loop.idml', ['* Out of time: more than 10000 ms. The page\'s code has been stopped\n', '\nloops\n']],
  ['g hog.idml', ['* Out of memory: more than 40 KB. The page\'s code has been stopped\n', '\nhogs\n']],
  ['g asks.idml', ['* The page says: The page has asked too much (20 times since its reader did anything)\n', '\nasks\n']],
  ['g go.idml', ['\ngrid!home/other.idml  (b: back)\n\nother\n']], ['q', ['\nbin/\nlib/\n%']],
];
// The IDML tour (sdk/idml), for the PC's folder: its files, and what a page's textsurf is given ('' nothing); and each of its
// pages' part of what was said
const TOUR_DIR = path.join(__dirname, '..', '..', 'sdk', 'idml');
// Its gallery (sdk/idml/gallery), of six scenes: a page each
const GALLERY = ['planet', 'sunset', 'city', 'balls', 'nebula', 'hydra'];
const TOUR_KEYS = { 'none.k': '', 'elements.k': '1\n2\n4\n1\n2\n3\n', 'events.k': '1\n1\n1\n6\n8\n1\n1\n1\n1\n1\n1\n', 'waits.k': '1\n4\n5\n6\n', 'oxo.k': '1\n1\n1\n1\n1\n1\n',
  'faults.k': '6\n7\n9\n10\n11\n14\n', 'inputs.k': '15 tea\n18\n19\n21\n23\n' };
const TOUR = () => {
  const files = Object.assign({}, TOUR_KEYS), add = d => fs.readdirSync(path.join(TOUR_DIR, d), { withFileTypes: true }).forEach(e => {
    const n = d + e.name; if (e.isDirectory()) add(n + '/'); else files[n] = fs.readFileSync(path.join(TOUR_DIR, n)); });
  add(''); return files;
};
const tourInput = pages => '\u0101echo b115200 >/dev/serctl\r' + pages.map(([n, , k]) => '\u0101textsurf ' + (n.includes('/host') ? n : '/pc/' + n) + '.idml - /pc/' + (k || 'none') + '.k\r').join('') + '\u0101echo after\r';
// OUT: what's wrong: of each page its words (want), and nothing said to be wrong but what's wanted
const tourSaid = (out, pages) => pages.flatMap(([n, want]) => {
  const at = out.indexOf('textsurf ' + (n.includes('/host') ? n : '/pc/' + n) + '.idml - '), part = at < 0 ? '' : out.slice(at, (out.indexOf('\n% ', at) + 1 || out.length + 1) - 1);
  const said = part.split('\n').filter(l => /^\* (?:The page|file!|grid!|It isn)/.test(l)).filter(l => !want.some(w => l.includes(w)));
  return [...want.filter(w => !part.includes(w)).map(w => n + ': not ' + JSON.stringify(w)), ...said.map(l => n + ': ' + l)];
});
const TOUR_PLAIN = [['index', ['The IDML tour']], ['text', ['Names that aren\'t in IDML', 'a made-up name']], ['blocks', ['Twelve columns']], ['links', ['the end of the page']],
  ['looks', ['Two looks, and a wrong one']], ['layout', ['The Hydra Gazette']], ['colours', ['What\'s passed inwards']], ['night', ['Back to the colours']], ['long', ['\n200. ']],
  ['yours', ['Then come back to this page']], ['yours/looks', ['the reader\'s own']], ['room/index', ['The room']], ['room/door', []], ['place/note', []],
  ...['index', ...GALLERY, 'depths', 'patterns', 'big'].map(n => ['gallery/' + n, []]),
  ['faults/unclosed', ['line 3: ~h1{ isn\'t closed']], ['faults/attribute', ['line 3: ~p\'s attribute \'2 b\' isn\'t a name']], ['faults/deep', ['line 3: ~b is nested too deep']], ['faults/empty', []]];
const TOUR_CODE = [['inputs', [':cake is "tea"', 'secret is "a hidden value"', 'It isn\'t in a form', 'nobody.idml: not found', 'ordinary.txt: an ordinary file can\'t answer a form'], 'inputs'], ['pictures', ['What the page was told']],
  ['elements', ['is ready.', 'Words, bold ones, and a link', 'From a string: one, two, three', '2 links', '~link(surf: "b.idml"){Bees}'], 'elements'], ['events', ['1. :page :load', ':button :press'], 'events'],
  ['localhost/host', ['The five verbs']]];
const TOUR_WAITS = [['waits', ['the clock is stopped', 'It\'s unlocked. Now push.', 'It\'s open!'], 'waits'], ['oxo', ['You\'re X.', 'Your turn.', '    O    ', 'That square is taken.'], 'oxo'],
  ['faults', ['Division by zero', 'Unbound Symbol \'read-file\'', 'only the host it\'s from', 'no element nobody-here', 'That\'s too long', 'Caught: Division by zero.'], 'faults'],
  ['faults/code', ['This was run.', 'Unbound Symbol \'nonsense\'']], ['faults/greedy', ['Out of memory: more than 40 KB. The page\'s code has been stopped']], ['faults/forever', ['Out of time: more than 10000 ms. The page\'s code has been stopped']]];
// A picture file of the gallery's (bmx.js's read); and what's wrong with it on a shot (sfPic's place for it)
const galleryPic = n => readBmx(fs.readFileSync(path.join(TOUR_DIR, 'gallery', n + '.bmx')));
function sfFile(f, name, s, n, col, row, to = 1e9) {
  const p = galleryPic(n), big = s.big, x0 = Array.isArray(col) ? col[0] : col * 8, y0 = Array.isArray(col) ? col[1] : row * 8, bad = [];
  for (let y = 0; y < Math.min(p.h, to - y0); y++) for (let x = 0; x < p.w; x++) {
    if (sfPointed(s, x0 + x, y0 + y)) continue;
    const c = p.at(x, y), want = (c >> 8) * 0x110000 + (c >> 4 & 15) * 0x1100 + (c & 15) * 0x11, got = s.dot((x0 + x) * big, (y0 + y) * big);
    if (got !== want) bad.push(x + ',' + y + ' ' + got.toString(16) + ' not ' + want.toString(16));
  }
  if (bad.length) f.push(name + ': ' + bad.length + ' dots of ' + n + '.bmx wrong: ' + bad.slice(0, 3).join('; '));
}
// The gallery's files, by surf's rules: each page's pictures, in 80 columns and in 40 (a block of four isn't in 40, nor one of many in 80)
// OUT: what's wrong with them: more colours than the page may have, or a picture that's none of surf's
function galleryFaults() {
  const f = [], dir = path.join(TOUR_DIR, 'gallery');
  for (const n of fs.readdirSync(dir)) {
    if (n.endsWith('.bmx')) { const p = galleryPic(n.slice(0, -4)), deep = p.bpp > 2; if (!p.right || p.w > (deep ? 320 : 640) || p.h > (deep ? 240 : 480)) f.push(n + ': ' + JSON.stringify(p)); }
    if (!n.endsWith('.idml')) continue;
    const text = fs.readFileSync(path.join(dir, n), 'latin1'), used = { 80: new Set(), 40: new Set() };
    for (const [, block, pic] of text.matchAll(/(?:~(four|many)\{)?~img\(surf: ([\w-]+)\.bmx/g)) {
      const p = galleryPic(pic), colours = new Set(); for (let y = 0; y < p.h; y++) for (let x = 0; x < p.w; x++) colours.add(p.at(x, y));
      if (block !== 'many') { if (p.bpp <= 2 && p.w <= 640) colours.forEach(c => used[80].add(c)); else if (n !== 'depths.idml') f.push(n + ': ' + pic + '.bmx isn\'t for 80 columns'); }
      if (block !== 'four') { if (p.w <= 320) colours.forEach(c => used[40].add(c)); else f.push(n + ': ' + pic + '.bmx isn\'t for 40 columns'); }
    }
    used[80].delete(0); used[40].delete(0);
    if (used[80].size > 3 || used[40].size > 240) f.push(n + ': ' + used[80].size + ' colours in 80 columns, ' + used[40].size + ' in 40 (3 and 240 at most)');
  }
  return f;
}
// The textsurf-ordinary test's: pages whose form goes to an ordinary file, their own or another, here and on a host that would let it
// be written; and one whose form goes to itself and is answered (hyanswer.hl's); the keys for them
const TO_FORM = to => '~form' + (to ? '(surf: ' + to + ')' : '') + '{~input(name: who, value: Ann){Who} ~input(type: button, action: submit){Send}}\n';
const TO_HOSTS = () => ({ 'home:4743': { write: ['/own.idml'], tree: { '/': {}, '/own.idml': TO_FORM() } } });
const TO_FILES = { 'own.idml': TO_FORM(), 'to.idml': TO_FORM('note.txt'), 'note.txt': 'A note that is to stay as it is, whatever is sent\n', 'send.k': '2\n', 'talk.k': '1 hello\n2\n1\n' };
// The textsurf-error test's: a page that asks for what's in it, and textsurf's temporary file for that a directory
// already, whatever task it is
const TE_HOSTS = () => ({ 'home:4743': { tree: { '/': {}, '/index.idml': TC_PAGE('(tried {value :words})', '~p(id: words){some}') } } });
const TE_DIRS = ['a b c d e f g h', 'i j k l m n o p'].map(l => 'mkdir /ram/textsurf.^(' + l + ')^v').join('; ');
// The screens a program drew (textsurf: the cursor hidden, or shown, ends each), as a terminal has them, one after another
const drawn = out => { const v = new VT({ onlcr: true }); return out.split(/(?<=\x1b\[\?25[hl])/).map(c => v.write(c).lines().map(l => l.trimEnd()).filter(l => l).join('\n')).join('\n----\n'); };
// surf's (modules/surf): its hosts' pages; and its screens, taken from the VERA as it goes
const SF_SAY = '(fun {told what} {set-value :say (list what)})\n';
const SF_HOSTS = () => ({
  'home:4743': { tree: {
    '/index.idml': '~idml{~metadata{~title{Home}~look(name: boxed, kind: block, edge: line red)~look(name: twice, kind: block, edge: double)~look(name: hot, ink: red)}' +
      '~document{~h1{Home}~boxed{in ~b{a} box}~twice{two}~quote{said}~p{See ~link(surf: two.idml){Two}, ~link(surf: ask.idml){Ask} and ~hot{hot}.}~p{~i{caf\u00e9} - a + b = c | d}}}',
    '/two.idml': '~h1{Two}' + Array.from({ length: 80 }, (_, i) => '~p{line ' + (i + 1) + '}').join('') + '~p{~link(surf: index.idml){Home}}',
    '/ask.idml': '~form(id: f, surf: answer, method: submit){~input(name: who, value: Ann){Who} ~input(name: say){Say} ~input(type: check, name: big){Big} ~input(type: button, action: submit){Send}}',
    '/answer': { ask: t => 'Got ' + t },
    '/boxes.idml': '~idml{~metadata{' + ['framed, edge: line, pad: 1 2', 'painted, paper: blue, pad: 1 2', 'barred, edge: bar'].map(l => '~look(name: ' + l + ', kind: block, width: 30)~look(name: ' + l.split(',')[0] + ', when: pressed, ink: red)').join('') +
      '~look(name: calm, kind: block, edge: line, width: 20, ink: green)}~document{~framed{one}~painted{two}~barred{three}~framed{four ~calm{five}}~calm{six}}}',
    '/hover.idml': '~idml{~metadata{~code{' + SF_SAY + '(on :tip :over (fn {s d} {told "over tip"})) (on :tip :out (fn {s d} {told "off tip"})) (on :l :over (fn {s d} {told "over link"}))\n' +
      '(on :b :press (fn {s d} {told "pressed"})) (on :page :resize (fn {s d} {told (repr d)})) (on :c :change (fn {s d} {told (repr d)}))}}' +
      '~document{~p(id: tip){a ~b{tip} here}~p{~link(id: l, surf: two.idml){link}}~p{~input(type: button, id: b){Press}}~input(id: c, name: c){C}~p(id: say){-}}}',
  } },
});
// (The surf-box test's clicks on boxes.idml: a column, a row, where that is, and what's pressed then)
const SF_BOXES = [[4, 5, 'on a word', 'one'], [20, 4, 'inside an edge', ''], [0, 3, 'on its corner', 'one'], [29, 6, 'on its side', ''], [2, 5, 'before its words', 'one'], [40, 5, 'beside it', 'one'], [25, 8, 'on a paper', 'one two'], [25, 9, 'on it after its words', 'one'],
  [35, 9, 'beside a paper', 'one'], [20, 11, 'after a bar\'s words', 'one three'], [27, 17, 'round a block inside', 'one three four'], [15, 17, 'in a block inside', 'one three'], [15, 22, 'in one that isn\'t pressed', 'one three']];
// (The console's font has a terminal's line drawing as its first 32 characters: these are what they look like)
const SF_LINES = { 0x0B: '\u2518', 0x0C: '\u2510', 0x0D: '\u250C', 0x0E: '\u2514', 0x12: '\u2500', 0x19: '\u2502' };
// The screen as the VERA has it: its rows' text (rows), a character's colour (colour: its row, its column), and the pointer
function sfShot(m, whole) {
  let c = m.vera.cells();
  const s = m.vera.sprites, frame = whole && m.vera.frame();    // (As it is now: it changes)
  if (!c) c = { cols: (m.vera.layers[0][0] & 3) > 1 ? 40 : 80, rows: 0, chars: [], attrs: [] };    // (The text off: a picture alone)
  const row = r => Array.from(c.chars.subarray(r * c.cols, (r + 1) * c.cols));
  return { cols: c.cols, lines: c.rows, rows: Array.from({ length: c.rows }, (_, r) => row(r).map(b => SF_LINES[b] || (b < 32 ? '\ufffd' : String.fromCharCode(b))).join('').trimEnd()),
    big: c.cols === 40 ? 2 : 1, dot: (x, y) => { return frame.rgb[frame.pixels[y * 640 + x]]; }, pal: Buffer.from(m.vera.palette), layers: m.vera.layers.map(l => l.join()), video: m.vera.dcVideo,
    colour: (r, k) => c.attrs[r * c.cols + k], char: (r, k) => c.chars[r * c.cols + k], font: Buffer.from(m.vera.vram.slice(0x1F000, 0x1F800)), pointer: (s[14] >> 2) & 3 ? [s[10] | s[11] << 8, s[12] | s[13] << 8] : null };
}
// The keyboard's (after \u0102): \u0500 takes a shot of the screen, into t.shots; once its first row and its last are there, if the
// console's drawing it all (two windows on the screen: it does each second from the clock's next minute on), so with a wait after it
const sfStart = t => m => {
  const type = m.smc.type, run = m.run.bind(m);
  let want = 0;
  const shoot = () => { const s = sfShot(m); if (s.rows[0] && s.rows[s.rows.length - 1]) { t.shots.push(s); want = 0; } };
  t.shots = [];
  m.smc.type = ch => { if (ch !== '\u0500') return type(ch); if (t.tiled) want = 1; else t.shots.push(sfShot(m, true)); };
  m.run = to => { while (m.cpu.cyc < to && !m.cpu.halted) { run(Math.min(to, m.cpu.cyc + 20000)); if (want) shoot(); } };
};
// The mouse's moves (smc's), from the screen's middle, to the middle of a cell of the screen; and a click there
const sfMouse = () => {
  let x = 320, y = 240;
  const moves = [], to = (col, row, b = 0) => { const nx = col * 8 + 4, ny = row * 8 + 4; moves.push([nx - x, ny - y, b]); x = nx; y = ny; return '\u0400\u0100'; };
  return { moves, to, at: (px, py) => { x = px; y = py; return ''; }, click: (col, row) => { const s = to(col, row); moves.push([0, 0, 1], [0, 0, 0]); return s + '\u0400\u0100\u0400\u0100'; }, wheel: n => { moves.push([0, 0, 0, n]); return '\u0400\u0100'; } };
};
// Pictures (~img), BMX files of tests/bmx.js: SF_PICS, each as [width, height, bits, its colours, at (x, y) which of them]
const SF_PICS = {
  one: [160, 48, 1, [0xFF0, 0x00F], (x, y) => (x >> 4) + (y >> 3) & 1],               // (yellow and blue)
  two: [96, 40, 2, [0x000, 0xFF0, 0xF0F, 0x00F], (x, y) => (x >> 3) + (y >> 2) & 3],
  eight: [200, 100, 8, Array.from({ length: 200 }, (_, i) => i * 19 & 0xFFF), (x, y) => (x + y) % 200],
  tall: [320, 240, 8, [0x123, 0x456, 0x789, 0xABC, 0xDEF], (x, y) => (x + 3 * y) % 5],
  wide: [640, 480, 1, [0x030, 0xF8F], (x, y) => (x ^ y) >> 3 & 1],
  four: [64, 32, 4, Array.from({ length: 16 }, (_, i) => i * 0x111 ^ 0x0F0), (x, y) => (x >> 2) + y & 15],
};
const sfBmx = (n, wrong) => bmxOf(...SF_PICS[n], wrong);
// What's wrong with the picture n of SF_PICS on the shot s: its left, top (a cell of the screen's, or [x, y]: a dot of the bitmap's,
// for one alone), from its row of dots from on, to (not this)
const sfPointed = (s, x, y) => s.pointer && x >= s.pointer[0] && x < s.pointer[0] + 16 && y >= s.pointer[1] && y < s.pointer[1] + 16;    // (Under the pointer)
function sfPic(f, name, s, n, col, row, from = 0, to = 1e9, left = 0) {
  const [w, h, , colours, at] = SF_PICS[n], big = s.big, x0 = Array.isArray(col) ? col[0] : col * 8, y0 = Array.isArray(col) ? col[1] : row * 8, bad = [];
  for (let y = from; y < Math.min(h, to); y++) for (let x = left; x < w; x++) {
    if (sfPointed(s, (x0 + x), (y0 + y - from))) continue;
    const c = colours[at(x, y)], want = (c >> 8) * 0x110000 + (c >> 4 & 15) * 0x1100 + (c & 15) * 0x11, got = s.dot((x0 + x) * big, (y0 + y - from) * big);
    if (got !== want) bad.push(x + ',' + y + ' ' + got.toString(16) + ' not ' + want.toString(16));
  }
  if (bad.length) f.push(name + ': ' + bad.length + ' dots of ' + n + ' wrong: ' + bad.slice(0, 3).join('; '));
}
// ... and that there's no picture there: only black behind the cells of the rows from row to end
const sfBlack = (f, name, s, row, end, col = 0) => {
  let n = 0;
  for (let y = row * 8 * s.big; y < end * 8 * s.big; y += 2) for (let x = col * 8 * s.big; x < 640; x += 2) if (s.dot(x, y) && !sfPointed(s, x / s.big, y / s.big)) n++;
  if (n) f.push(name + ': ' + n + ' dots that aren\'t black');
};
const SF_PIC_HOSTS = () => {
  const pic = (n, id = n) => '~img(surf: ' + n + '.bmx' + (id ? ', id: ' + id : '') + '){[' + n + ']}', lines = n => Array.from({ length: n }, (_, i) => '~p{line ' + (i + 1) + '}').join('');
  const bad = { magic: { magic: 'BMP' }, version: { version: 2 }, bits: { bpp: 3 }, depth: { depth: 0 }, narrow: { w: 0 }, broad: { w: 328 }, high: { h: 241 }, flat: { h: 0 }, colours: { start: 100 },
    early: { offset: 40 }, far: { offset: 60000 }, packed: { compressed: 1 }, cut: { cut: 9000 }, short: { cut: 9000 } };
  const tree = {
    '/pics.idml': '~idml{~metadata{~title{Pictures}}~document{~p{top}~p{' + pic('one') + '}~p{between}~p{~link(surf: other.idml){' + pic('two') + '}}~p{after}~p{see ' + pic('eight') + ' there}~p{end}' + lines(60) + '}}',
    '/other.idml': '~p{other}',
    '/tall.idml': '~p{a}~p{' + pic('tall') + '}~p{b}',
    '/wide.idml': '~p{a}~p{' + pic('wide') + '}~p{b}',
    '/slow.idml': '~p{a}~p{' + pic('slow') + '}~p{b}~p{' + pic('late') + '}' + lines(60),
    '/more.idml': '~idml{~metadata{~code{(def {n} 0) (on :two :over (fn {s d} {do (set! {n} (+ n 1)) (set-value :say (+ "over " (to-str n)))}))}}~document{~p(id: say){-}~table{~row{~cell{left}~cell{' + pic('two') + '}~cell{right}}}~p{' + pic('four') +
      '}~p{~img(surf: "grid!away/one.bmx"){[far]}}~p{' + pic('one', '') + '}' + lines(70) + '}}',
    '/bad.idml': '~idml{~metadata{~code{(def {said nth} "" 0)\n(fun {told s d} {do (set! {said} (+ said (to-str s) " " (if d d "loaded") ".")) (set! {nth} (+ nth 1)) (if (== nth ' + (Object.keys(bad).length + 3) + ') (set-value :say said))})\n' +
      [...Object.keys(bad), 'none', 'far-off'].map(n => '(on :' + n + ' :failed told)').join('\n') + '(on :fine :loaded told)' + '}}~document{~p{' + Object.keys(bad).map(n => pic(n)).join(' ') + ' ' + pic('none') +
      ' ~img(surf: "grid!away/one.bmx", id: far-off){[far-off]}}~p{~img(surf: one.bmx, id: fine){[fine]}}~p(id: say){-}}}',
  };
  for (const n in SF_PICS) tree['/' + n + '.bmx'] = sfBmx(n);
  tree['/four.bmx'] = sfBmx('four', { start: 32 });
  for (const n in bad) tree['/' + n + '.bmx'] = sfBmx('eight', bad[n]);
  tree['/bits.bmx'] = Object.assign(sfBmx('one'), {}); tree['/bits.bmx'][4] = 3;
  tree['/slow.bmx'] = tree['/late.bmx'] = sfBmx('wide');
  return { 'home:4743': { tree, slow: { '/slow.bmx': 7 }, lengths: { '/short.bmx': 40432 } }, 'away:4743': { tree: { '/one.bmx': sfBmx('one') } } };
};
// (A shot's rows below the window's bar and header, those that have something in them)
const sfRows = s => s ? s.rows.slice(2, -1).filter(l => l) : ['(no shot)'];
const sfSame = (f, name, got, want) => { if (got.join('\n') !== want.join('\n')) f.push(name + ':\n' + got.join('\n') + '\n  wanted:\n' + want.join('\n')); };
// The surf-styles test's pages: text that blinks and that's struck out
const SF_STYLES = () => ({ 'home:4743': { tree: {
  '/index.idml': '~p{~blink{blinking}, ~s{struck out}, ~s{~blink{both}}: ~s{~hide{hid}}.}~p{~link(surf: many.idml){~s{gone}} ~b{~s{bold}}}' + Array.from({ length: 80 }, (_, i) => '~p{line ' + (i + 1) + '}').join('') + '~p{~s{end}}',
  '/many.idml': '~p{~s{ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghij}}~p{~blink{kl} m}',
  '/big.idml': '~p{~blink{wait}}~p{~img(surf: big.bmx){[big]}}', '/big.bmx': sfBmx('wide'),
} } });
// How the character at the row r, the column k of the shot s is drawn, beside c's in the font font: plain, struck (its fourth row of dots all on),
// blank, or neither
const sfDrawn = (s, r, k, c, font) => {
  const of = n => font.subarray(n * 8, n * 8 + 8), g = s.font.subarray(s.char(r, k) * 8, s.char(r, k) * 8 + 8), a = of(c.charCodeAt(0)), line = Buffer.from(a);
  line[3] = 255;
  return g.equals(a) ? 'plain' : g.equals(line) ? 'struck' : g.every(b => !b) ? 'blank' : 'another\'s';
};
const SF_HINT = 'Click, or Tab and Enter  g: go to  b: back  ?: keys  q: quit';
// The grid-wait test's: a host slow to answer, one that never connects, one that connects and never answers
const GRID_WAIT_HOSTS = () => ({ 'slow:4743': { delay: 1.5, tree: { '/x': 'slow but sure\n' } }, 'dead:4743': { dead: true }, 'silent:4743': { silent: true, tree: {} },
  'home:4743': { tree: { '/x': 'at home\n' } } });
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
// The paths test's: a directory of 98 characters on /sram (HydraFS), three deep, so a name of 28 there makes a path of
// 127 (PATH_MAX: kept), one of 29 one of 128 (refused); the same on the PC and on the grid, of 127 and 128 too (a
// name's 31 at most); and the languages' files, which name them.  (A line typed is 127 characters at most, so the names
// are in variables; and a command's arguments 175 in all, so one long path at a time)
const LP_NAMES = ['a', 'b', 'c'].map(c => c.repeat(30)), LP_DIR = '/sram/' + LP_NAMES.join('/'), LP = (c, n = 28) => LP_DIR + '/' + c.repeat(n);
const LP_SUB = LP_NAMES.join('/'), LP_PC = '/pc/' + LP_SUB + '/' + 'p'.repeat(30), LP_GRID = '/grid/home/' + LP_SUB + '/' + 'g'.repeat(23);
const LP_FILES = () => ({
  [LP_PC.slice(4)]: 'the PC\'s\n', [LP_PC.slice(4) + 'p']: 'one more\n',
  's.hl': '(print (glob "/sram/*/*/*/h*"))\n(print (glob "/sram/' + LP_NAMES[0].slice(1) + '?/[b]*/c*/' + 'h'.repeat(28) + '"))\n(print (glob "' + LP('h') + '"))\n' +
    '(print (read-file "' + LP('h') + '"))\n(print (try {read-file "' + LP('i', 29) + '"} (fn {e} {e})))\n',
  // (HyForth's source lines are 128 characters: a path of 127 in two pieces)
  's.fs': 'CREATE P 130 ALLOT  VARIABLE N  0 N !\n: +P ( a u -- ) DUP >R P N @ + SWAP MOVE R> N +! ;\nS" ' + LP_DIR + '" +P\nS" /' + 'i'.repeat(28) + '" +P\n' +
    'N @ . P N @ W/O CREATE-FILE . CLOSE-FILE .\nS" i" +P P N @ R/O OPEN-FILE . DROP\n',
  'main.bas': 'INCLUDE "' + LP('l') + '"\nPRINT "main"\nhello\n', 'lib.bas': 'SUB hello\nPRINT "from the library"\nEND SUB\n',
  'main.s': '.org $C000\n.include "' + LP('l') + '"\n.include "' + LP('m') + '"\n', 'l.s': '.byte 1\n', 'm.s': '.byte 2\n',
  'run': '#!/bin/rc\necho a script: $*\n', 'bang': '#!' + LP('f').slice(0, -2) + '\n',
});
const LP_GRID_HOSTS = () => ({ 'home:4743': { tree: Object.assign({}, ...LP_NAMES.map((n, i) => ({ ['/' + LP_NAMES.slice(0, i + 1).join('/')]: {} })),
  { [LP_GRID.slice(10)]: 'the grid\'s\n', [LP_GRID.slice(10) + 'g']: 'one more\n' }) } });
const LP_LINES = [
  ["echo b115200 >/dev/serctl",null],
  ["d=" + LP_DIR,null],
  ["mkdir -p $d; echo $status; ls -d $d","\n" + LP_DIR + "/"],
  ["f=$d/" + 'f'.repeat(28) + "; g=$d/" + 'g'.repeat(29) + "; h=$d/" + 'h'.repeat(28),null],
  ["echo hello >$f; echo $status; cat $f","\nhello"],
  ["cat $g; rm $g; mkdir $g; touch $g",['cat', 'rm', 'mkdir', 'touch'].map(c => c + ": " + LP('g', 29) + ": name too long").join('\n')],
  ["cd $g; echo w $g | ed >/ram/x; ls $d","rc: cd: name too long\n" + 'f'.repeat(28)],
  ["echo no >$g; echo $status","rc: bad redirection\nbad redirection"],
  ["cp $f /ram/x; cmp $f /ram/x; echo $status; mv $f $h","\nrc: args too long"],
  ["cd $d; mv " + 'f'.repeat(28) + " " + 'h'.repeat(28) + "; ls; pwd; cat <$h; cat /proc/$task/cwd; cd ../..; pwd; cd",'h'.repeat(28) + "\n" + LP_DIR + "\nhello\n" + LP_DIR + "\n/sram/" + LP_NAMES[0]],
  ["cat $d/h*; echo /sram/*/*/*/h*","hello\n" + LP('h')],
  ["cd $d; touch zz " + 'g'.repeat(28) + " " + 'i'.repeat(28) + " b; cd; for(i in $d/*) echo $i",[LP('b', 1), LP('g'), LP('h'), LP('i'), LP('z', 2)].join('\n')],
  ["rm $d/[gi]*","rc: args too long"],
  ["for(i in $d/[gi]* $d/b $d/zz) rm $i; ls $d",'h'.repeat(28)],
  ["du /sram/a*",[3, 2, 1].map(n => "1\t/sram/" + LP_NAMES.slice(0, n).join('/')).join('\n')],
  ["cp /rom/bin/echo $f; $f run there; cp /pc/run $f; $f x y; rm $f","run there\na script: x y"],
  ["cp /rom/bin/cat $d/" + 'f'.repeat(26) + "; /pc/bang; rm $d/f*","#!" + LP('f').slice(0, -2)],
  ["mkdir /ram/m; bind /sram/" + LP_NAMES[0] + " /ram/m; cat /ram/m/b*/c*/h*; unmount /ram/m; bind /rom $d; echo $status","hello\nrc: bind: name too long\nname too long"],
  ["hylang /pc/s.hl",'{"' + LP('h') + '"}\n{"' + LP('h') + '"}\n{"' + LP('h') + '"}\nhello\n\n' + LP('i', 29) + ': name too long'],
  ["forth /pc/s.fs; ls $d","127 0 0 -522 " + 'h'.repeat(28) + "\n" + 'i'.repeat(28)],
  ["cp /pc/lib.bas $d/" + 'l'.repeat(28) + "; basic /pc/main.bas; basic $d/" + 'l'.repeat(29),"main\nfrom the library\n" + LP('l', 29) + ": name too long"],
  ["cp /pc/l.s $d/" + 'l'.repeat(28) + "; cp /pc/m.s $d/" + 'm'.repeat(28) + "; as -b /pc/main.s /ram/o; xd /ram/o","0000000  01 02                                            .."],
  ["rm -r /sram/a*; echo $status; ls -d /sram/a*","\nls: /sram/a*: not found"],
  ["p=/pc/" + LP_SUB,null],
  ["cat $p/" + 'p'.repeat(30) + "; cat $p/" + 'p'.repeat(31),"the PC's\ncat: " + LP_PC + "p: name too long"],
  ["cd $p; cp " + 'p'.repeat(30) + " q; cat /pc/a*/b*/c*/q; cd","the PC's"],
  ["g=/grid/home/" + LP_SUB,null],
  ["cat $g/" + 'g'.repeat(23) + "; cat $g/" + 'g'.repeat(24),"the grid's\ncat: " + LP_GRID + "g: name too long"],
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
// Frames from the PC cut short (pc-cut's, pc-reset's): a /pc reply's, its header saying 2 bytes of payload, then one
// of them and no CRC (three bytes short); a 9P message's header, 20 bytes of payload to come and none come
const PC_CUT = '\u001eR\u0005\u0002\u0000x', P9_CUT = '\u001e9\u0007\u0014\u0000';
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
const PCP = require('../../sim/lib/pcproto.js');              // (RESET: the PC tool's first bytes, pc-reset's)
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
  p9Walk(0, 8, ['proc', '1', 'ram'], 3, 'the first task\'s RAM banks'),
  { send: { type: 'Topen', fid: 8, mode: N9.OWRITE }, check: p9Want('Ropen') },
  { what: 'a write past the last bank (an error Unix has no string for: the Hydra\'s own)', send: { type: 'Twrite', fid: 8, offset: 0x1000000, data: Buffer.from('x') }, check: p9Err('out of range') },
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
const P9_LONG = LP_NAMES.slice(0, 3), P9_SAME = (k, want) => ({ what: k + ' as it was written', run: s => P9_TEXT(s[k]) === want ? '' : JSON.stringify(P9_TEXT(s[k])) });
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
  { what: 'a walk past PATH_MAX (exportfs\'s answer)', send: { type: 'Twalk', fid: 0, newfid: 2, names: ['x'.repeat(130)] }, check: p9Err('File name too long') },
  p9Walk(0, 2, ['sram', 'x'.repeat(130)], 1, 'a walk past PATH_MAX at its second name (stopped there)'),
  // (A path of 127 characters: /sram, three directories' of 30, a name of 28; and of 128)
  ...P9_LONG.flatMap((n, i) => [p9Walk(0, 4, ['sram', ...P9_LONG.slice(0, i)]),
    { what: 'a directory made, ' + (i + 1) + ' deep', send: { type: 'Tcreate', fid: 4, name: n, perm: (N9.DMDIR | 0o777) >>> 0, mode: N9.OREAD }, check: p9Want('Rcreate') }, p9Clunk(4)]),
  p9Walk(0, 4, ['sram', ...P9_LONG], 4, 'a path of 98'),
  p9Walk(0, 5, ['sram', ...P9_LONG], 4, 'and again'),
  { what: 'a file made whose path is 128', send: { type: 'Tcreate', fid: 5, name: 'n'.repeat(29), perm: 0o644, mode: N9.ORDWR }, check: p9Err('File name too long') },
  { what: 'one of 127', send: { type: 'Tcreate', fid: 4, name: 'n'.repeat(28), perm: 0o644, mode: N9.ORDWR }, check: p9Want('Rcreate') },
  { send: { type: 'Twrite', fid: 4, offset: 0, data: Buffer.from('long\n') }, check: p9Want('Rwrite', r => r.count !== 5 ? r.count + ' written' : '') },
  p9Clunk(4), p9Clunk(5),
  p9Walk(0, 4, ['sram', ...P9_LONG, 'n'.repeat(28)], 5, 'its path walked to'),
  { what: 'its new name of 29 (a path of 128)', send: { type: 'Twstat', fid: 4, stat: P9_DONT({ name: 'o'.repeat(29) }) }, check: p9Err('File name too long') },
  { what: 'its new name of 28', send: { type: 'Twstat', fid: 4, stat: P9_DONT({ name: 'o'.repeat(28) }) }, check: p9Want('Rwstat') },
  { send: { type: 'Tstat', fid: 4 }, check: p9Want('Rstat', r => r.stat.name !== 'o'.repeat(28) || r.stat.length !== 5 ? JSON.stringify(r.stat) : '') },
  { send: { type: 'Topen', fid: 4, mode: N9.OREAD }, check: p9Want('Ropen') },
  ...p9ReadAll(4, 'long', 'read'), P9_SAME('long', 'long\n'),
  { what: 'removed', send: { type: 'Tremove', fid: 4 }, check: p9Want('Rremove') },
  ...[3, 2, 1].flatMap(n => [p9Walk(0, 4, ['sram', ...P9_LONG.slice(0, n)]), { what: 'its directory removed, ' + n + ' deep', send: { type: 'Tremove', fid: 4 }, check: p9Want('Rremove') }]),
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
// The hytalk9p test's: a conversation (hyanswer.hl's arc.idml) from the PC: its first page read, an answer written and the next
// page read by the same fid; hylang killed, its file gone, and another begun; that page answered then, by the new one
const TALK_FILE = ['dev', 'ask', 'arc.idml'];
const talkRest = page => (/name: "talk-rest", value: "((?:[^"\\]|\\.)*)"/.exec(page) || ['', ''])[1];   // (As it's in the page, so as hylang reads it, too)
const talkAnswer = (said, page) => '(hash {:said ' + JSON.stringify(said) + '} {:talk-rest "' + talkRest(page) + '"})';
const talkOpen = fid => [p9Walk(0, fid, TALK_FILE), { send: { type: 'Topen', fid, mode: N9.ORDWR }, check: p9Want('Ropen') }];
const talkWrite = (fid, text) => [   // (text a function of the state, in pieces)
  { run: s => { s.q = Buffer.from(text(s), 'latin1'); s.off = 0; } },
  { what: 'a question written', send: s => ({ type: 'Twrite', fid, offset: s.off, data: s.q.subarray(s.off, s.off + 200) }), again: (r, s) => s.off < s.q.length,
    check: p9Want('Rwrite', (r, s) => { s.off += r.count; return r.count ? '' : 'nothing taken'; }) },
];
const talkFile = there => ({ what: 'arc.idml ' + (there ? 'there again' : 'gone'), task: (s, done, client) => {   // (Looked for till it is)
  const look = () => client.rpc({ type: 'Twalk', fid: 0, newfid: 9, names: TALK_FILE }, r => {
    if (r.type !== 'Rwalk') done(N9.summary(r));
    else if (r.qids.length < 3) there ? look() : done();
    else client.rpc({ type: 'Tclunk', fid: 9 }, () => there ? done() : look());
  });
  look();
} });
const P9_TALK_STEPS = () => [
  ...P9_HELLO,
  ...talkOpen(1), ...p9ReadAll(1, 'one', 'the first page'),
  { what: 'the first page', run: s => /Say something/.test(s.one) && talkRest(s.one) ? '' : JSON.stringify(P9_TEXT(s.one)) },
  ...talkWrite(1, s => talkAnswer('over 9P', P9_TEXT(s.one))), ...p9ReadAll(1, 'two', 'the second page'),
  { what: 'the second page', run: s => /click here/.test(s.two) && talkRest(s.two) ? '' : JSON.stringify(P9_TEXT(s.two)) },
  p9Clunk(1),
  { what: 'hylang killed', run: s => { s.type('kill $talk\r', 1000); } }, talkFile(false),
  { what: 'and another', run: s => { s.type('hylang hyanswer.hl &\r', 1000); } }, talkFile(true),
  ...talkOpen(2), ...talkWrite(2, s => talkAnswer('no matter', P9_TEXT(s.two))), ...p9ReadAll(2, 'three', 'the third page'),
  { what: 'the third page', run: s => P9_TEXT(s.three) === '~p{you said: over 9P}\n' ? '' : JSON.stringify(P9_TEXT(s.three)) },
  p9Clunk(2),
  ...talkOpen(3), ...talkWrite(3, s => talkAnswer('x', P9_TEXT(s.two)).replace('over 9P', 'under 9P')), ...p9ReadAll(3, 'four', 'a changed one'),
  { what: 'one that was changed', run: s => P9_TEXT(s.four) === "Error: 'unseal': it isn't as it was sealed\n" ? '' : JSON.stringify(P9_TEXT(s.four)) },
  p9Clunk(3),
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
        const f = pcReport(m, 1, 0, 0), mult = clockOf(m);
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
      name: 'paths', what: 'paths of 127 characters (PATH_MAX), and one of 128 refused: on HydraFS (/sram), files made, read, copied, renamed, removed, listed, found by rc\'s globs and hylang\'s, a program and a script run from one, a current directory of 98 characters and names from it, a bind over a name of 98 refused (63 at most) and the long path through a shorter one; HyForth\'s, BASIC\'s INCLUDE and the assembler\'s .include; on the PC (/pc) and the grid (/grid)',
      init: 't_rc', cycles: 900e6, pc: { files: LP_FILES, grid: () => ({ dial: gridOf(LP_GRID_HOSTS()) }) },
      get machine() { return { input: typed(LP_LINES) }; },
      get expect() { return expected(LP_LINES); },
      check: m => pcReport(m, 1, 0, 0),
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
      name: 'grid', what: '/grid (#P with the spec grid; sim/lib/gridfs.js): documents of other hosts, the PC tool their 9P client: read, made, written again, removed, renamed, asked (a write, then a read of the same open file); a port of its own; names too long for the Hydra; no such host, one that refuses, one that hangs up, one that sends more than was asked, names that aren\'t; and /pc beside it',
      init: 't_rc', cycles: 900e6, pc: { files: { 'hello.txt': 'Hello from the PC\n', 'ask.hl': GRID_ASK }, grid: () => ({ dial: gridOf(GRID_HOSTS()) }) },
      get machine() { return { input: typed(GRID_LINES) }; },
      get expect() { return expected(GRID_LINES); },
      check(m) {
        const f = pcReport(m, 1, 0, 0), d = m.pc.grid.dial, n = d.calls.filter(c => c === 'home:4743').length;
        if (n !== 1) f.push(n + ' connections to home, not one kept');
        const reads = d.log.filter(l => /^home:4743 Tread/.test(l)).length;
        if (reads > 60) f.push(reads + ' Treads from home: not read ahead');
        this.notes = [d.log.length + ' messages, ' + reads + ' reads from home'];
        return f;
      },
    },
    {
      name: 'grid-wait', what: '/grid\'s hosts that keep one waiting: a slow one\'s document comes; one that never connects and one that never answers, in the background: the console, /pc and another host go on meanwhile, and each ends in an error; Ctrl-C ends a wait at once',
      init: 't_rc', cycles: 400e6, pc: { files: { 'hello.txt': 'Hello from the PC\n' }, grid: () => ({ dial: gridOf(GRID_WAIT_HOSTS()) }) },
      machine: { input: 'ācat /grid/slow/x\rācat /grid/dead/x &\rācat /grid/silent/x &\rāecho still here\rācat /pc/hello.txt\rācat /grid/home/x\r' +
        'āwait\rācat /grid/silent/y\r' + '\u0100'.repeat(8) + '\x03āecho after\rācat /pc/hello.txt\r' },
      expect: ['% cat /grid/slow/x\nslow but sure\n%', '% echo still here\nstill here\n%', '% cat /pc/hello.txt\nHello from the PC\n%', '% cat /grid/home/x\nat home\n%',
        'cat: /grid/dead/x: i/o error\n', 'cat: /grid/silent/x: i/o error\n', '% cat /grid/silent/y\n', '% echo after\nafter\n% cat /pc/hello.txt\nHello from the PC\n%'],
      check(m, out) {
        const f = pcReport(m, 1, 0, 0), at = s => out.indexOf(s);
        if (at('at home\n%') > at('dead/x: i/o error')) f.push('the other host waited for the dead one');
        if (at('silent/y: i/o error') >= 0) f.push('Ctrl-C didn\'t end the wait');
        this.notes = [m.pc.host.requests + ' requests'];
        return f;
      },
    },
    {
      name: 'textsurf', what: 'textsurf, the grid\'s browser (modules/textsurf; reborn/surfer), its commands a file\'s lines: links to a page, a directory, a text, a part of another host\'s page; a page of the grid\'s kept from the Hydra\'s own files; what can\'t be shown and what isn\'t there said; back; a form filled in and sent; a page that\'s wrong as it was sent',
      init: 't_rc', cycles: 900e6,
      pc: { files: { 's.txt': TS_LINES.join('\n') + '\n' }, grid: () => ({ dial: gridOf(TS_HOSTS()) }) },
      machine: { input: 'āecho b115200 >/dev/serctl\rātextsurf home - /pc/s.txt; echo $status; ls /ram\rāecho after\r' },
      expect: ['% echo after\nafter\n%'],
      check: (m, out) => { const f = []; inTurn(out, TS_WANT, f); return f; },
    },
    {
      name: 'textsurf-first', what: 'the first page textsurf shows with its commands a file\'s, a link on it: its code\'s first question of an element answered, and its first change made; set-look changes one property of a look, and leaves its others',
      init: 't_rc', cycles: 900e6,
      pc: { files: { 'v.txt': '' }, grid: () => ({ dial: gridOf({ 'home:4743': { tree: {
        '/set.idml': TC_PAGE('(set-value :s "changed")', '~link(id: a, surf: a.idml){On}~p(id: s){-}'),
        '/ask.idml': TC_PAGE('(tried {attr :a :surf})', '~link(id: a, surf: a.idml){On}'),
        '/look.idml': TC_PAGE('(set-look :quote :ink "red")', '~p{before}~quote{said}~p{after}') } } }) }) },
      machine: { input: '\u0101echo b115200 >/dev/serctl\r\u0101textsurf home/set.idml - /pc/v.txt\r\u0101textsurf home/ask.idml - /pc/v.txt\r\u0101textsurf home/look.idml - /pc/v.txt\r\u0101echo after\r' },
      expect: ['% echo after\nafter\n%'],
      check(m, out) {
        const f = [], of = n => out.slice(out.indexOf('textsurf home/' + n), out.indexOf('% ', out.indexOf('textsurf home/' + n)));
        if (!of('set').includes('\nchanged\n')) f.push('the first set-value: ' + of('set'));
        if (!of('ask').includes('The page says: a.idml\n')) f.push('the first attr: ' + of('ask'));
        const said = of('look').split('before').slice(1);
        if (!said.length || said.some(s => !s.includes('\n| said\n'))) f.push('a look\'s others after set-look: ' + of('look'));
        return f;
      },
    },
    {
      name: 'textsurf-tour', what: 'the IDML tour (sdk/idml), its pages without code: each laid out, with nothing said to be wrong but in the pages that are; and all that they lead to is there, but for what a page says isn\'t',
      init: 't_rc', cycles: 900e6, pc: { files: TOUR }, machine: { input: tourInput(TOUR_PLAIN) }, expect: ['% echo after\nafter\n%'],
      check(m, out) {
        const f = tourSaid(out, TOUR_PLAIN), files = TOUR(), none = /^(?:nothing\.(?:idml|bmx)|nobody\.idml|x|[ab]\.idml|a-very-long.*)$/, host = /^(?:quiz|hello|slow)\.idml$|^notes\//;
        for (const [n, b] of Object.entries(files)) {
          if (!n.endsWith('.idml')) continue;
          for (const [, tag, surf] of String(b).replace(/~pre\{[^}]*\}/g, '').matchAll(/~(link|img|looks|form)\([^)]*?surf: "?([^,")#]+)/g)) {
            if (/!/.test(surf) || none.test(surf) || (/^(?:host|guests)/.test(n) && host.test(surf))) continue;
            const to = path.posix.join(path.posix.dirname(n), surf).replace(/\/$/, '');
            if (!(to in files) && !Object.keys(files).some(k => k.startsWith(to + '/'))) f.push(n + ': ~' + tag + ' to ' + surf + ', which isn\'t there');
          }
        }
        return f;
      },
    },
    {
      name: 'textsurf-tour-code', what: 'the IDML tour\'s pages with code (inputs to events): what they do when their buttons are pressed; and a page of its host\'s (sdk/idml/host.js)',
      init: 't_rc', cycles: 1800e6, pc: { files: TOUR, grid: () => ({ dial: require(path.join(TOUR_DIR, 'host.js')).gridDial() }) }, machine: { input: tourInput(TOUR_CODE) },
      expect: ['% echo after\nafter\n%'], check: (m, out) => tourSaid(out, TOUR_CODE),
    },
    {
      name: 'textsurf-tour-waits', what: 'the IDML tour\'s pages with code (waits to oxo): timers and waiting, a game, errors said, and code that has to be stopped',
      init: 't_rc', cycles: 1800e6, pc: { files: TOUR }, machine: { input: tourInput(TOUR_WAITS) },
      expect: ['% echo after\nafter\n%'], check: (m, out) => tourSaid(out, TOUR_WAITS),
    },
    {
      name: 'textsurf-looks', what: 'the looks a page asks for: its own host\'s taken; another host\'s, or another port\'s, not asked for (idml.md, 5: it would learn who reads the page), nor by a page of the Hydra\'s own',
      init: 't_rc', cycles: 600e6,
      get pc() {
        const looks = ink => '~idml{~metadata{~look(name: hot, ink: ' + ink + ')}~document{}}';
        return { files: { 's.txt': 'g grid!home/two.idml\ng file!/pc/mine.idml\n', 'mine.idml': '~idml{~metadata{~looks(surf: "grid!away/l.idml")}~document{~p{Mine.}}}' },
          grid: () => ({ dial: this.dial = gridOf({
            'home:4743': { tree: { '/own.idml': looks('red'),
              '/index.idml': '~idml{~metadata{~looks(surf: "grid!away/l.idml")~looks(surf: own.idml)~looks(surf: "grid!homely/l.idml")}~document{~p{~hot{One}.}}}',
              '/two.idml': '~idml{~metadata{~looks(surf: "grid!home:99/l.idml")~looks(surf: "grid!home/own.idml")}~document{~p{~hot{Two}.}}}' } },
            'home:99': { tree: { '/l.idml': looks('blue') } }, 'homely:4743': { tree: { '/l.idml': looks('blue') } }, 'away:4743': { tree: { '/l.idml': looks('blue') } } }) }) };
      },
      machine: { input: '\u0101echo b115200 >/dev/serctl\r\u0101textsurf home - /pc/s.txt; echo $status\r\u0101echo after\r' },
      expect: ['% echo after\nafter\n%'],
      check(m, out) {
        const f = [], others = this.dial.calls.filter(c => c !== 'home:4743');
        inTurn(out, ['One.', 'Two.', 'Mine.'], f);
        if (!this.dial.log.some(l => l.includes('own.idml'))) f.push('the page\'s own host\'s looks weren\'t asked for');
        if (others.length) f.push('asked for looks: ' + others.join(', '));
        return f;
      },
    },
    {
      name: 'textsurf-form', what: 'textsurf\'s forms with long values, hidden and seen (a server\'s conversation of 1,500 characters, and one of 9,000), of every kind of character: the host gets them whole, as danlang writes them, with what\'s typed; from a page\'s code too; and a host that doesn\'t take all of one isn\'t asked, and it\'s said',
      init: 't_rc', cycles: 1500e6,
      pc: { files: { 's.txt': TF_SCRIPT.map(l => l[0]).join('\n') + '\n' }, grid: TF_GRID },
      machine: { input: '\u0101echo b115200 >/dev/serctl\r\u0101textsurf home - /pc/s.txt; echo $status; ls /ram\r\u0101echo after\r' },
      expect: ['% echo after\nafter\n%'],
      check(m, out) {
        const f = [], sent = who => TF_HASH([['who', who], ...TF_HIDDEN, ['seen', TF_LONG]]), rest = TF_HASH([['rest', TF_TEXT(1500)]]);
        inTurn(out, TF_SCRIPT.flatMap(l => ['\n> ' + l[0].replace('\u00e9', '\u00c3\u00a9') + '\n', ...l[1]]), f);
        return f.concat(tfGot(m, [sent('D"q\\\u00e9'), sent('Ann'), rest, rest]));
      },
    },
    {
      name: 'textsurf-typed', what: 'textsurf\'s keys in inputs whose values it can\'t type whole: one that\'s too long isn\'t typed in, and it\'s said; one typed in and put back, by Esc or by hand, is sent as the page has it; one of 124 characters can be typed in',
      init: 't_rc', cycles: 600e6,
      pc: { files: {}, grid: TF_GRID },
      get machine() {
        const W = '\u0100', L = W.repeat(8), T = '\t', E = '\x1b';
        return { input: '\u0101echo b115200 >/dev/serctl\r\u0101textsurf home/keys.idml\r' + L + T + '\r' + L + T + '\r' + W + '\bx' + W + E + L + T + '\r' + W + '\bv' + W + '\r' + L + T + '\r' + L + 'b' + L + '2' + W + '\r' + W + '\be' + W + '\r' + L + '4' + W + '\r' + L + 'q\u0101echo after\r' };
      },
      expect: ['% echo after\nafter\n%'],
      check(m, out) {
        const f = [];
        inTurn(drawn(out), ['too long to be typed in here (124 characters at most)', '[one two ? threx]', '[one two - three]', 'wv]', 'Answer 1', 'one two ? three]', 'Answer 2'], f);
        return f.concat(tfGot(m, ['v', 'w'].map(c => TF_HASH([['long', 'z'.repeat(125)], ['lines', TF_LINES], ['fits', 'w'.repeat(123) + c]]))));
      },
    },
    {
      name: 'textsurf-keys', what: 'textsurf\'s keys: a thing chosen, a link followed, back; a text found; an input typed in, put back, and Enter in a form\'s last sending it; numbers, the page as it was sent, its looks off, the keys\' page; only the rows that are others written; Ctrl-C ends a wait, then the program',
      init: 't_rc', cycles: 900e6,
      pc: { files: {}, grid: () => ({ dial: gridOf(TS_HOSTS()) }) },
      get machine() {
        const W = 'Ā', L = W.repeat(8), T = '\t', E = '\x1b';
        return { input: 'āecho b115200 >/dev/serctl\rātextsurf home\r' + L + T + W + T + W + '\r' + L + 'b' + L + E + '[A' + W + '/CAF\r' + W + 'gtwo.idml\r' + L + '4' + W + '\r' + L +
          T + '\r' + W + 'x\by' + W + E + W + W + '\rz' + T + W + '\r' + W + 'hi' + W + '\r' + L + 'b' + L + 'n' + W + 't' + L + 't' + L + 'g/\r' + L + 'l' + L + '?' + L + E + '[F' + W +
          'ggrid!deaf/x\r' + L + '\x03' + W + W + '\x03' + W + 'āecho after\r' };
      },
      expect: ['% echo after\nafter\n%'],
      check(m, out) {
        const f = [], at = s => out.indexOf(s);
        inTurn(drawn(out), TS_SCREENS, f);
        // (What was found the other way about; a chosen link, a followed one; what's typed writes its row, and no other's)
        inTurn(out, ['\x1b[0;7;96mTwo', '\x1b[0;4;96mnotes', '\x1b[0;7;31mcaf', '\x1b[0;4;90mTwo', '\x1b[0;4;90mnotes'], f, 'as sent: ');
        const a = at('[Annx'), b = at('[Anny'), n = (out.slice(a, b).match(/\x1b\[\d+;1H/g) || []).length;
        if (n > 2) f.push('a key typed wrote ' + n + ' rows');
        return f;
      },
    },
    {
      name: 'textsurf-code', what: 'pages\' code in textsurf (surfer/code.inc, /rom/lib/hylang/page.hl): danlang\'s demo site\'s form, answered in its page, and its notes, listed, made and deleted by a page; elements\' values and attributes; what a page can\'t have; hostile names, and code that never ends, takes all the memory or asks and asks; the task and its files gone after',
      init: 't_rc', cycles: 2400e6,
      pc: { files: { 's.txt': TC_SCRIPT.map(l => l[0]).join('\n') + '\n' }, grid: () => ({ dial: gridOf(TC_HOSTS()) }) },
      machine: { input: '\u0101echo b115200 >/dev/serctl\r\u0101textsurf home - /pc/s.txt; echo $status; ls /ram\r\u0101ps\r\u0101echo after\r' },
      expect: ['% echo after\nafter\n%'],
      check(m, out) {
        const f = [];
        inTurn(out, TC_SCRIPT.flatMap(l => ['\n> ' + l[0] + '\n', ...l[1]]), f);
        if (/The page says: Out of/.test(out)) f.push('why a page was stopped, said before that it was: the bottom row has only what\'s said last');
        if (/ hylang\n/.test(out)) f.push('hylang\'s task was left');
        return f;
      },
    },
    {
      name: 'textsurf-ordinary', what: 'a form sent to an ordinary file, which can\'t answer: the page\'s own (a form with no surf), another, one on a host that lets it be written: it\'s said, and the file\'s as it was; and a page of /dev/ask\'s, whose form goes to itself, answered',
      init: 't_rc', cycles: 900e6, pc: { files: TO_FILES, grid: () => ({ dial: gridOf(TO_HOSTS()) }) },
      get machine() {
        return { sd: hylangCard(this.name), input: '\u0101echo b115200 >/dev/serctl\r\u0101cp /pc/own.idml /pc/to.idml /pc/note.txt /ram\r' +
          '\u0101textsurf /ram/own.idml - /pc/send.k; cat /ram/own.idml\r\u0101textsurf /pc/own.idml - /pc/send.k; cat /pc/own.idml\r\u0101textsurf /ram/to.idml - /pc/send.k; cat /ram/note.txt\r' +
          '\u0101textsurf home/own.idml - /pc/send.k; cat /grid/home/own.idml\r\u0101cd /sd/0; hylang hyanswer.hl &\r\u0101talk=$apid; sleep 12; textsurf /dev/ask/arc.idml - /pc/talk.k\r\u0101kill $talk; echo after\r' };
      },
      expect: ['after\n%'],
      check(m, out) {
        const f = [], no = (surf, was) => ['* ' + surf + ': an ordinary file can\'t answer a form\n' + was];
        inTurn(out, [...no('file!/ram/own.idml', TO_FORM()), ...no('file!/pc/own.idml', TO_FORM()), ...no('file!/ram/note.txt', TO_FILES['note.txt']), ...no('grid!home/own.idml', TO_FORM()), '\n<click here>[1]\n', '\nyou said: hello\n'], f);
        return f;
      },
    },
    {
      name: 'textsurf-error', what: 'an error of the Hydra\'s own (textsurf\'s temporary file can\'t be made), told to a page\'s code as the kernel says it',
      init: 't_rc', cycles: 400e6,
      pc: { files: { 's.txt': 'q\n' }, grid: () => ({ dial: gridOf(TE_HOSTS()) }) },
      machine: { input: '\u0101echo b115200 >/dev/serctl\r\u0101' + TE_DIRS + '\r\u0101textsurf home - /pc/s.txt; echo $status\r\u0101echo after\r' },
      expect: ['* The page says: is a directory\n', '% echo after\nafter\n%'],
    },
    {
      name: 'textsurf-live', what: 'a page\'s code beside textsurf\'s keys: danlang\'s demo clock, its time told each second and a button\'s presses awaited; one that never ends, the page moved through and typed in all the while, and stopped by Ctrl-C; a page told of a key and of its scrolling; Ctrl-C with nothing going on the end',
      init: 't_rc', cycles: 1500e6,
      pc: { files: {}, grid: () => ({ dial: gridOf(TC_HOSTS()) }) },
      get machine() {
        const P = '\u0100', L = P.repeat(10), E = '\x1b';
        return { input: '\u0101echo b115200 >/dev/serctl\r\u0101textsurf home/clock.idml\r' + L + L + L + '\t\r' + L + '\r' + L + '\r' + L + 'gstuck.idml\r' + L + '\t\r' + P + 'ab' + P + '\r' + P +
          E + '[B' + P + '\x03' + L + '2\r' + L.repeat(6) + 'x' + L + E + '[B' + L + '\x03\u0101ps\r\u0101echo after\r' };
      },
      expect: ['% echo after\nafter\n%'],
      check(m, out) {
        const f = [], s = drawn(out);
        inTurn(s, ['<Press me three times>\nNone yet\n', '1 so far', '2 so far', 'that\'s three, in ', '\nbegun\n', 'In: [ab]', 'The page\'s code has been stopped', '\ntwo\n', '\nkey \\x\n', '{1 22}'], f);
        const n = new Set([...s.matchAll(/It's (\d+-\d+-\d+ \d+:\d+:\d+)\./g)].map(x => x[1])).size;
        if (n < 8) f.push('the clock told ' + n + ' times');
        if (/ hylang\n/.test(out)) f.push('hylang\'s task was left');
        return f;
      },
    },
    {
      name: 'textsurf-surfer', what: 'textsurf\'s reader\'s own code, /sram/grid/surfer.hl: a page it won\'t have opened, a page\'s request it refuses, a key it takes, what it\'s told of pages; and a page with no code, and no surfer.hl, starting no hylang',
      init: 't_rc', cycles: 1500e6,
      pc: { files: { 'surfer.hl': '(on :surfer :start (fn {s d} {do (surfer-say "hello") T}))\n(on :surfer :open (fn {s what} {if (ends-with? (snd what) "two.idml") (do (surfer-say (+ "no " (snd what))) NIL) T}))\n' +
        '(on :surfer :ask (fn {s what} {NIL}))\n(on :surfer :key (fn {s k} {if (eq k \\z) (do (surfer-say "z!") NIL) T}))\n(on :surfer :shown (fn {s p} {print-to-log (hash-get p :surf)}))\n' +
        '(fun {print-to-log x} {do =(fd (sys-create "/ram/log" 1 0)) (sys-write fd x) (sys-close fd)})\n' }, grid: () => ({ dial: gridOf(TC_HOSTS()) }) },
      get machine() {
        const P = '\u0100', L = P.repeat(10);
        return { input: '\u0101echo b115200 >/dev/serctl\r\u0101{sleep 5; ps >/ram/ps; echo q} | textsurf home/other.idml -; cat /ram/ps; rm /ram/ps\r\u0101mkdir /sram/grid; cp /pc/surfer.hl /sram/grid\r\u0101textsurf home/ask.idml\r' + L + L + L + L +
          'z' + L + '\t\t\r' + L + '\t\r' + L + 'q\u0101cat /ram/log\r\u0101rm -r /sram/grid\r\u0101echo after\r' };
      },
      expect: ['% echo after\nafter\n%'],
      check(m, out) {
        const f = [], s = drawn(out);
        inTurn(out, [' textsurf\n', '% mkdir'], f);
        if (/ hylang\n/.test(out)) f.push('a page with no code started hylang');
        inTurn(s, ['grid!home/ask.idml', 'x.txt: refused by its reader', 'z!', 'no grid!home/two.idml', 'grid!home/other.idml\nother\n'], f);
        inTurn(out, ['% cat /ram/log\ngrid!home/'], f);
        return f;
      },
    },
    {
      name: 'textsurf-vera', what: 'textsurf on the Vera X\'s screen, from its keyboard: a page of the Hydra\'s own as wide as the screen, a text found, a thing chosen, and the end; what the screen hasn\'t got (italic, underlined, faint) in its colours',
      init: 'init', cycles: 400e6, pc: { files: { 'x.idml': '~p{~i{it} ~u{un} ~dim{di} ~b{bo} ~link(surf: "#a"){li}}~p(id: a){here}' } },
      get machine() {
        const P = '\u0100', L = P.repeat(8);
        return { vera: true, smc: true, sd: shellCard('/bin/rc -l', 'tsvera'),
          input: P.repeat(12) + '\r' + '\u0102textsurf /pc/x.idml\r' + L + '\u0103' + "cat '#k/text'\r" + '\u0101' +
            '\u0102/HERE\r' + P + '\t' + P + '\r' + P.repeat(3) + '\u0103' + 'echo colours\r\u0101' + '\u0102q' + L + 'echo th^en\r' + P.repeat(3) + '\u0103' + "cat '#k/text'\r" + '\u0101' };
      },
      // (The screen as it is while the page is on it: each word's colour, its character's byte in the text layer)
      start(m) {
        const t = this;
        let out = m.out;
        Object.defineProperty(m, 'out', { get: () => out, set: v => { if (!t.vram && /\ncolours\r?\n/.test(v)) t.vram = Buffer.from(m.vera.vram); out = v; } });
      },
      check() {
        const v = this.vram || Buffer.alloc(0), at = w => { for (let i = 0; i + 4 < v.length; i += 2) if (v[i] === w.charCodeAt(0) && v[i + 2] === w.charCodeAt(1) && v[i + 4] === 32 && v[i + 1] === v[i + 3]) return v[i + 1].toString(16); return 'none'; };
        const got = ['it', 'un', 'di', 'bo', 'li'].map(w => w + ' ' + at(w)).join(', ');
        return got === 'it b, un b, di 8, bo f, li 80' ? [] : ['colours: ' + got];
      },
      expect: ['\nit un di bo li\n\nhere\n', '\nTab: choose  Enter: act  g: go to  b: back  ?: keys  q: quit', 'echo th^en\nthen\n%'],
    },
    {
      name: 'surf', what: 'surf, the grid\'s browser on the Vera X (modules/surf; reborn/surfer): a page in the text layer, its colours, its edges drawn as lines; the mouse: the pointer, a link clicked, an input clicked and typed in, a check, a button that sends a form, the wheel; m, 40 columns and back; the screen\'s mode, its console and the pointer as they were at the end; and at the serial port, said to be only for the Vera X\'s screen',
      init: 'init', cycles: 1500e6, pc: { files: {}, grid: () => ({ dial: gridOf(SF_HOSTS()) }) },
      get machine() {
        const P = '\u0100', L = P.repeat(10), SNAP = '\u0500', M = sfMouse();
        const input = P.repeat(12) + '\r' + '\u0101echo mode 80x30 >/dev/vid/ctl; echo pointer off >/dev/vid/mousectl; cat /dev/vid/ctl /dev/vid/mousectl\r' + '\u0101surf home; echo $status\r\u0101' +
          '\u0102' + L + 'surf home\r' + L + L + SNAP +                       // 0 the page
          M.to(9, 21) + P + SNAP +                                             // 1 the pointer
          M.click(5, 15) + L + SNAP +                                          // 2 Two clicked
          M.wheel(1) + M.wheel(1) + P + SNAP +                                 // 3 the wheel down, twice
          'b' + L + M.click(10, 15) + L + SNAP +                               // 4 Ask
          M.click(6, 4) + P + 'hi' + P + SNAP +                                // 5 Say clicked, and typed in
          M.click(7, 5) + P + P + SNAP +                                       // 6 Big ticked
          M.click(2, 6) + L + SNAP +                                           // 7 Send
          'b' + L + 'b' + L + 'm' + L + SNAP + 'm' + L + SNAP +                // 8 40 columns; 9 back
          '?' + L + SNAP +                                                     // 10 the keys
          'q' + L + 'echo th^en\r' + P + P + SNAP + '\u0103' + '\r\u0101cat /dev/vid/ctl /dev/vid/mousectl\r\u0101echo after\r';
        return { vera: true, smc: { moves: M.moves }, sd: shellCard('/bin/rc -l', 'surf'), input };
      },
      start(m) { sfStart(this)(m); },
      expect: ['% echo after\nafter\n%', '% surf home; echo $status\nsurf: this isn\'t the Vera X\'s screen: run it there, or textsurf here\n1\n%'],
      check(m, out) {
        const f = [], s = this.shots, home = ['Home', '====', '\u250C' + '\u2500'.repeat(78) + '\u2510', '\u2502in a box' + ' '.repeat(70) + '\u2502', '\u2514' + '\u2500'.repeat(78) + '\u2518',
          '\u250C' + '\u2500'.repeat(78) + '\u2510', '\u2502two' + ' '.repeat(75) + '\u2502', '\u2514' + '\u2500'.repeat(78) + '\u2518', '\u2502 said', 'See Two, Ask and hot.', 'caf\u00e9 - a + b = c | d'];
        const ctl = [...out.matchAll(/(vera [\s\S]*?swap \w+\n)/g)].map(x => x[1]);
        if (s.length !== 12) return ['the screens: ' + s.length + ' (12 wanted)'];
        const top = (i, t) => { if (!s[i].rows[2].startsWith(t)) f.push('screen ' + i + '\'s first row: ' + s[i].rows[2] + ' (' + t + ' wanted)'); };
        if (s[0].cols !== 80 || s[0].lines !== 60) f.push('the screen: ' + s[0].cols + 'x' + s[0].lines);
        sfSame(f, 'the page', sfRows(s[0]).slice(1), [...home, SF_HINT]);
        top(0, 'grid!home/index.idml  Home');
        const at = (i, w) => { const r = s[i].rows.findIndex((l, n) => n > 2 && l.includes(w)); return r < 0 ? -1 : s[i].colour(r, s[i].rows[r].indexOf(w)); };
        const colours = [['Home', 0x0B], ['in ', 7], ['\u250C', 1], ['two', 7], ['Two', 0x0E], ['hot', 1]].map(([w, c]) => [w, at(0, w), c]).filter(x => x[1] !== x[2]);
        if (colours.length) f.push('colours: ' + colours.map(x => x[0] + ' ' + x[1].toString(16) + ', not ' + x[2].toString(16)).join('; '));
        if (s[0].pointer) f.push('the pointer shown before the mouse moved');
        if (JSON.stringify(s[1].pointer) !== '[76,171]') f.push('the pointer at ' + JSON.stringify(s[1].pointer) + ' ([76,171] wanted)');
        top(2, 'grid!home/two.idml'); sfSame(f, 'the page of a link clicked', sfRows(s[2]).slice(1, 4), ['Two', '===', 'line 1']);
        if (!sfRows(s[3])[1].startsWith('line ')) f.push('the wheel didn\'t move the page: ' + sfRows(s[3])[1]);
        const ask = (say, big, end) => ['Who: [Ann]', 'Say: [' + say + ']', 'Big: [' + big + ']', '<Send>', end];
        top(4, 'grid!home/ask.idml'); sfSame(f, 'the form', sfRows(s[4]).slice(1), ask('', ' ', SF_HINT));
        sfSame(f, 'typed in', sfRows(s[5]).slice(1), ask('hi', ' ', TS_EDIT));
        sfSame(f, 'ticked', sfRows(s[6]).slice(1), ask('hi', 'x', SF_HINT));
        top(7, 'grid!home/answer'); sfSame(f, 'the answer', sfRows(s[7]).slice(1, 2), ['Got (hash {:who "Ann"} {:say "hi"} {:big T})']);
        if (s[8].cols !== 40 || s[8].lines !== 30) f.push('m: the screen ' + s[8].cols + 'x' + s[8].lines);
        sfSame(f, 'in 40 columns', sfRows(s[8]).slice(1, 5), ['Home', '====', '\u250C' + '\u2500'.repeat(38) + '\u2510', '\u2502in a box' + ' '.repeat(30) + '\u2502']);
        if (s[9].cols !== 80 || s[9].lines !== 60) f.push('m again: the screen ' + s[9].cols + 'x' + s[9].lines);
        sfSame(f, 'the page again', sfRows(s[9]).slice(1), [...home, SF_HINT]);
        top(10, 'file!/rom/lib/surf/help.idml  Keys'); if (!s[10].rows.join('\n').includes('40 columns by 30 lines')) f.push('surf\'s help isn\'t its own');
        if (s[11].cols !== 80 || s[11].lines !== 30 || s[11].pointer) f.push('at the end: ' + s[11].cols + 'x' + s[11].lines + ', the pointer ' + JSON.stringify(s[11].pointer));
        if (!s[11].rows.join('\n').includes('echo th^en\nthen\n%')) f.push('the screen at the end:\n' + s[11].rows.join('\n').trim());
        if (ctl.length !== 2 || ctl[0] !== ctl[1]) f.push('/dev/vid\'s state, before and after:\n' + ctl.join('---\n'));
        return f;
      },
    },
    {
      name: 'surf-styles', what: 'surf\'s blinking text blinks and its struck-out text is struck out, in their own colours, with letters of its own in the font (the VERA has neither): both at once; hidden text; a text found in it; scrolled off and back; in 40 columns; more letters than there\'s room for, the rest as they were always shown; blinking while a picture comes; Ctrl-L after another program has taken them away; and the font as it was at the end',
      init: 'init', cycles: 2000e6, pc: { files: {}, grid: () => ({ dial: gridOf(SF_STYLES()) }) },
      get machine() {
        const P = '\u0100', L = P.repeat(10), SNAP = '\u0500', M = sfMouse();
        return { vera: true, smc: { moves: M.moves }, sd: shellCard('/bin/rc -l', 'surfstyles'), input: P.repeat(12) + '\r\u0101\u0102' + L + SNAP +          // 0 before it
          'surf home\r' + L.repeat(2) + SNAP + L + SNAP +                                             // 1, 2 the page, 5.6 s apart
          '/out\r' + L + SNAP +                                                                       // 3 found
          '\x1b[F' + L + SNAP + '\x1b[H' + L + SNAP +                                                 // 4 the page's end; 5 its beginning again
          'm' + L + SNAP + 'm' + L +                                                                  // 6 in 40 columns
          'gmany.idml\r' + L + SNAP + 'b' + L + SNAP +                                                // 7 more letters than there's room for; 8 back
          'gbig.idml\r' + L + SNAP + L + SNAP + 'gmany.idml\r' + L + SNAP + '\x0c' + L + SNAP + 'q' + L + SNAP + '\u0103\r\u0101echo after\r' };      // 9, 10 a picture coming; 11 the letters again, lost then; 12 Ctrl-L; 13 the end
      },
      // (turns: when the font's $80-$9F changed, in seconds; a write seen half way is one)
      start(m) {
        sfStart(this)(m);
        const t = this, run = m.run, sec = () => m.cpu.cyc / 3579545 / clockOf(m), push = t.shots.push.bind(t.shots);
        let was = null;
        t.turns = []; t.shots.push = s => { if (t.shots.length === 11) m.vera.vram.fill(0, 0x1F400, 0x1F500); return push(Object.assign(s, { sec: sec() })); };    // (11: as another program's claim of all the chip leaves it)
        m.run = to => { while (m.cpu.cyc < to && !m.cpu.halted) { run(Math.min(to, m.cpu.cyc + 20000)); const g = Buffer.from(m.vera.vram.slice(0x1F400, 0x1F500)); if ((!was || !g.equals(was)) && !(sec() - t.turns.at(-1) < 0.05)) t.turns.push(sec()); was = g; } };
      },
      expect: ['% echo after\nafter\n%'],
      check() {
        const f = [], s = this.shots, font = s[0] && s[0].font;
        if (s.length !== 14) return ['the screens: ' + s.length + ' (14 wanted)'];
        // The words w at the row r, the column k: how they're drawn (one of how), and their colour
        const is = (i, r, k, w, how, colour) => {
          const got = [...w].map((c, n) => sfDrawn(s[i], r, k + n, c, font)), col = [...w].map((c, n) => s[i].colour(r, k + n));
          if (new Set(got).size !== 1 || !how.includes(got[0])) f.push('screen ' + i + ', ' + w + ': ' + got.join(' ') + ' (' + how.join(' or ') + ' wanted)');
          if (col.some(c => c !== colour)) f.push('screen ' + i + ', ' + w + '\'s colours: ' + col.map(c => c.toString(16)).join(' ') + ' (' + colour.toString(16) + ' wanted)');
          return got[0];
        };
        const page = (i, found) => {
          const on = is(i, 3, 0, 'blinking', ['plain', 'blank'], 7) === 'plain';
          is(i, 3, 10, 'struck ', ['struck'], 7); is(i, 3, 17, 'out', ['struck'], found ? 0x70 : 7);
          is(i, 3, 22, 'both', [on ? 'struck' : 'blank'], 7);
          if (s[i].rows[3].slice(26) !== ':    .') f.push('screen ' + i + ', after them: ' + s[i].rows[3].slice(26));
          is(i, 5, 5, 'bold', ['struck'], 0x0F);
        };
        for (const i of [1, 2, 8]) page(i);
        for (const i of [3, 5, 6]) page(i, true);
        is(4, s[4].rows.findIndex(l => /^line 80/.test(l)) + 2, 0, 'end', ['struck'], 7);
        for (const i of [7, 11, 12]) is(i, 3, 0, 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdef', ['struck'], 7);
        is(7, 3, 32, 'ghij', ['plain'], 8); is(7, 5, 0, 'kl', ['plain'], 0x70); is(7, 5, 2, ' m', ['plain'], 7);
        is(9, 3, 0, 'wait', ['plain', 'blank'], 7);
        if (s[10].dot(8, 440)) f.push('the picture was all there too soon');
        // Half a second each way, with nothing typed, and while a picture comes
        for (const [a, b, what] of [[1, 2, 'the page'], [9, 10, 'as a picture comes']]) {
          const at = this.turns.filter(x => x > s[a].sec && x < s[b].sec), gaps = at.slice(1).map((x, i) => x - at[i]);
          if (at.length < 9 || gaps.some(x => x < 0.45 || x > 0.75)) f.push(what + ', the blinking: ' + at.length + ' turns in ' + (s[b].sec - s[a].sec).toFixed(1) + ' s: ' + gaps.map(x => x.toFixed(2)).join(' '));
        }
        if (!s[13].font.equals(font)) f.push('the font isn\'t as it was at the end');
        return f;
      },
    },
    {
      name: 'surf-box', what: 'surf\'s mouse in what can be pressed: a click in its room (its edge, inside its edge, its paper, a bar\'s, in a block inside it) presses it, as one on its words does; one beside it, or in a block that can\'t be pressed, does nothing',
      init: 'init', cycles: 900e6, pc: { files: {}, grid: () => ({ dial: gridOf(SF_HOSTS()) }) },
      get machine() {
        const P = '\u0100', L = P.repeat(10), M = sfMouse();
        return { vera: true, smc: { moves: M.moves }, sd: shellCard('/bin/rc -l', 'surfbox'), input: P.repeat(12) + '\r' + '\u0102' + L + 'surf home/boxes.idml\r' + L + L + '\u0500' + SF_BOXES.map(c => M.click(c[0], c[1]) + L + '\u0500').join('') +
          'q' + L + '\u0103\r\u0101echo after\r' };
      },
      start(m) { sfStart(this)(m); },
      expect: ['% echo after\nafter\n%'],
      check() {
        const f = [], s = this.shots;
        if (s.length !== SF_BOXES.length + 1) return ['the screens: ' + s.length + ' (' + (SF_BOXES.length + 1) + ' wanted)'];
        const pressed = i => ['one', 'two', 'three', 'four'].filter(w => { const r = s[i].rows.findIndex((l, n) => n > 2 && l.includes(w)), a = r < 0 ? 0 : s[i].colour(r, s[i].rows[r].indexOf(w)); return (a & 15) === 1 || a >> 4 === 1; }).join(' ');
        if (pressed(0)) f.push('pressed at first: ' + pressed(0));
        SF_BOXES.forEach(([col, row, where, want], i) => { if (pressed(i + 1) !== want) f.push('a click ' + where + ' (' + col + ', ' + row + '): pressed: ' + (pressed(i + 1) || 'none') + ', not ' + (want || 'none')); });
        if (f.length) f.push('the page:\n' + s[0].rows.slice(0, 26).join('\n'));
        return f;
      },
    },
    {
      name: 'surf-code', what: 'pages\' code in surf: :over and :out as the mouse comes and goes, :press by a click, :change as it\'s clicked elsewhere, :resize by m; surfer.hl\'s :mouse: told of moves, a click it takes for its own (nothing\'s chosen: keys typed then are surf\'s), and one it lets by; a page with code and none left, and the screen as it was, after Ctrl-C',
      init: 'init', cycles: 2600e6,
      pc: { files: { 'surfer.hl': '(on :surfer :mouse (fn {s d} {if (eq (snd d) 0) (do (surfer-say (repr d)) NIL) (if (eq (snd d) 2) (do (if (eq (nth 2 d) 1) (surfer-say "not there")) NIL) T)}))\n' }, grid: () => ({ dial: gridOf(SF_HOSTS()) }) },
      get machine() {
        const P = '\u0100', L = P.repeat(12), SNAP = '\u0500', M = sfMouse();
        const input = P.repeat(12) + '\r' + '\u0101mkdir /sram/grid; cat /dev/vid/ctl /dev/vid/mousectl\r' +
          '\u0102' + L + 'surf home/hover.idml\r' + L.repeat(6) + SNAP +    // 0 the page (its code's start: 30 s at 3.58 MHz)
          M.to(4, 3) + L + SNAP + M.to(30, 20) + L + SNAP +                    // 1 over the tip; 2 off it
          M.to(1, 5) + L + SNAP + M.click(2, 7) + L + SNAP +                   // 3 over the link; 4 the button
          M.click(4, 9) + 'x' + P + M.click(30, 20) + L + SNAP +               // 5 the input typed in, and the mouse pressed elsewhere
          'm' + L + SNAP + 'm' + L +                                           // 6 40 columns
          '\x03' + L + SNAP + '\u0103\r\u0101ps; cp /pc/surfer.hl /sram/grid\r\u0101\u0102' + 'surf home/ask.idml\r' + L + L + L + L +
          M.to(12, 2) + L + SNAP + M.click(7, 4) + L + SNAP + 'nn' + L + M.click(7, 3) + L + SNAP + 'q' + L + SNAP + '\u0103' +   // 8 a move told; 9 a click taken; 10 one let by
          '\r\u0101rm -r /sram/grid; cat /dev/vid/ctl /dev/vid/mousectl\r\u0101echo after\r';
        return { vera: true, smc: { moves: M.moves }, sd: shellCard('/bin/rc -l', 'surfcode'), input };
      },
      start(m) { sfStart(this)(m); },
      expect: ['% echo after\nafter\n%'],
      check(m, out) {
        const f = [], s = this.shots, ctl = [...out.matchAll(/(vera [\s\S]*?swap \w+\n)/g)].map(x => x[1]);
        if (s.length !== 12) return ['the screens: ' + s.length + ' (12 wanted)'];
        const said = i => sfRows(s[i]).slice(-2)[0];
        [[0, '-'], [1, 'over tip'], [2, 'off tip'], [3, 'over link'], [4, 'pressed'], [5, '"x"'], [6, '{40 25}']].forEach(([i, w]) => { if (said(i) !== w) f.push('screen ' + i + ': ' + said(i) + ' (' + w + ' wanted)'); });
        if (!s[7].rows.join('\n').trimEnd().endsWith('\n%')) f.push('after Ctrl-C:\n' + s[7].rows.join('\n').trim());
        if (/ hylang\n/.test(out)) f.push('hylang\'s task was left');
        if (!sfRows(s[8]).slice(-1)[0].startsWith('{12 0 0}')) f.push('surfer.hl told of a move: ' + sfRows(s[8]).slice(-1)[0]);
        if (sfRows(s[9]).slice(-1)[0] !== 'not there') f.push('a click surfer.hl takes: ' + sfRows(s[9]).slice(-1)[0]);
        if (sfRows(s[10]).slice(-1)[0] !== TS_EDIT || !sfRows(s[10]).includes('Say: []')) f.push('a click surfer.hl lets by: ' + sfRows(s[10]).join(' | '));
        if (ctl.length !== 2 || ctl[0] !== ctl[1]) f.push('/dev/vid\'s state, before and after:\n' + ctl.join('---\n'));
        return f;
      },
    },
    {
      name: 'surf-wheel', what: 'the wheel turned fast in surf, much faster than it draws: the page moves, and no part of a report of the mouse\'s is taken for keys (a digit asks for a link\'s number)',
      init: 'init', cycles: 900e6, sdcard: true,
      get machine() {
        const P = '\u0100', L = P.repeat(10), SNAP = '\u0500', turn = '\u0400\u0400' + P, moves = Array.from({ length: 120 }, (_, i) => [0, 0, 0, i < 60 ? 1 : -1]);
        return { vera: true, smc: { moves }, input: P.repeat(12) + '\r\u0102' + L + 'surf /sd/0/pages/elements.idml\r' + L.repeat(5) + SNAP + turn.repeat(5) + SNAP + turn.repeat(15) + SNAP +
          (turn.repeat(10) + SNAP).repeat(4) + L + L + SNAP + 'q' + L + '\u0103\r\u0101echo after\r' };
      },
      start(m) { sfStart(this)(m); },
      expect: ['/> echo after\nafter\n/>'],
      check() {
        const f = [], s = this.shots;
        if (s.length !== 8) return ['the screens: ' + s.length + ' (8 wanted)'];
        s.forEach((x, i) => { const l = sfRows(x).slice(-1)[0]; if (l !== SF_HINT) f.push('screen ' + i + '\'s last line: ' + l); });
        if (sfRows(s[3])[1] === sfRows(s[0])[1]) f.push('the wheel didn\'t move the page: ' + sfRows(s[3])[1]);
        return f;
      },
    },
    {
      name: 'winwheel', what: 'the wheel turned down at the screen, sixty times, while a program that reads no keys runs, and a line typed amid it: the mouse\'s reports take no room among the window\'s keys (127), so what\'s typed is all there, and no part of a report comes out as keys; an arrow amid them is still one',
      init: 'init', cycles: 700e6,
      get machine() {
        const P = '\u0100', L = P.repeat(10), turns = '\u0400'.repeat(30);
        return { vera: true, smc: { moves: Array(60).fill([0, 0, 0, 1]) }, sd: shellCard('/bin/rc -l', 'winwheel'),
          input: P.repeat(12) + '\r\u0102' + L + 'sleep 6\r' + L + turns + P + 'echo fine' + P + '\u024F' + P + 'X' + P + turns + P + '\r' + L.repeat(8) + '\u0500\u0103\r\u0101echo after\r' };
      },
      start(m) { sfStart(this)(m); },
      expect: ['% echo after\nafter\n%'],
      check() {
        const rows = this.shots.length ? this.shots[0].rows.map(r => r.trimEnd()).filter(Boolean) : [], at = rows.lastIndexOf('% sleep 6');
        const got = rows.slice(at + 1).join('\n');
        return at >= 0 && /^(echo .*\n)?% echo finXe\nfinXe\n%$/.test(got) ? [] : ['the screen:\n' + rows.join('\n')];
      },
    },
    {
      name: 'surf-still', what: 'surf draws nothing again when nothing has changed: the wheel turned up at a page\'s top, and the mouse\'s button let go (the CPU has no more to do than when nothing\'s touched); a turn that moves the page draws it',
      init: 'init', cycles: 600e6, sdcard: true, most: 0.9e6,
      get machine() {
        const P = '\u0100', L = P.repeat(10), SNAP = L + '\u0500' + P, turn = '\u0400' + P + P;
        return { vera: true, smc: { moves: [[0, 0, 0, -1], [0, 0, 0, 1], [0, 0, 1], [0, 0, 0], ...Array(2).fill([0, 0, 0, -1])] }, input: P.repeat(12) + '\r\u0102' + L + 'surf /sd/0/pages/layout.idml\r' + L.repeat(4) + SNAP +
          P + P + SNAP + turn + SNAP + turn + SNAP + turn + SNAP + turn + SNAP + turn + SNAP + turn + SNAP + 'q' + L + '\u0103\r\u0101echo after\r' };
      },
      start(m) {
        sfStart(this)(m);
        const worked = this.worked = [], run = m.run.bind(m), type = m.smc.type;
        let n = 0;
        m.run = to => { while (m.cpu.cyc < to && !m.cpu.halted) { const at = m.cpu.cyc; run(Math.min(to, at + 2000)); if (!m.cpu.waiting) n += m.cpu.cyc - at; } };
        m.smc.type = ch => { if (ch === '\u0500') { worked.push(n); n = 0; } return type(ch); };
      },
      expect: ['/> echo after\nafter\n/>'],
      check() {
        const f = [], w = this.worked, M = n => (n / 1e6).toFixed(1) + 'M cycles', s = this.shots, line = k => sfRows(s[k])[1];
        if (w.length !== 8) return ['the screens: ' + w.length + ' (8 wanted)'];
        this.notes = ['at work ' + w.slice(1).map(M).join(', ')];
        [[2, 'the wheel turned up at the top'], [5, 'the button let go'], [7, 'the wheel turned up at the top again']].forEach(([k, what]) => { if (w[k] > w[1] + this.most) f.push(what + ': ' + M(w[k]) + ' at work, and ' + M(w[1]) + ' with nothing touched'); });
        if (line(2) !== line(0)) f.push('moved at the top: ' + line(2));
        if (line(3) === line(2)) f.push('the wheel didn\'t move the page: ' + line(3));
        if (line(6) !== line(0)) f.push('the wheel didn\'t move it back: ' + line(6));
        return f;
      },
    },
    {
      name: 'surf-events', what: 'how long a page\'s events take in surf: the IDML tour\'s events.idml, which asks for seventeen of them and lists what has come: from the page shown till it has asked for them all, and from a click on its button till the page says that it was pressed; and its list, eight lines from the start, moves nothing',
      init: 'init', cycles: 900e6, sdcard: true, most: { asked: 105e6, pressed: 23e6 },
      get machine() {
        const P = '\u0100', L = P.repeat(10), M = sfMouse();
        return { vera: true, smc: { moves: M.moves }, input: P.repeat(12) + '\r\u0102' + L + 'surf /sd/0/pages/events.idml\r' + L.repeat(12) + '\u0500' + M.click(2, 19) + L.repeat(3) + '\u0500q' + L + '\u0103\r\u0101echo after\r' };
      },
      start(m) {
        sfStart(this)(m);
        const at = this.at = {}, run = m.run.bind(m), move = m.smc.move;
        m.smc.move = (...a) => { if (a[2] === 1) at.click = m.cpu.cyc; return move(...a); };
        m.run = to => {
          while (m.cpu.cyc < to && !m.cpu.halted) {
            run(Math.min(to, m.cpu.cyc + 100000));
            const s = at.pressed ? '' : sfShot(m).rows.join('\n');
            [['page', 'The page is still asking'], ['asked', 'It has asked for them all'], ['pressed', ':button :press']].forEach(([k, w]) => { if (!at[k] && s.includes(w)) at[k] = m.cpu.cyc; });
          }
        };
      },
      expect: ['/> echo after\nafter\n/>'],
      check() {
        const f = [], at = this.at, s = this.shots, row = x => sfRows(x).indexOf(sfRows(x).find(l => l.includes('<A button>')));
        const asked = at.asked - at.page, pressed = at.pressed - at.click, M = n => (n / 1e6).toFixed(1) + 'M cycles';
        this.notes = ['asked for its events in ' + M(asked) + ', a click told in ' + M(pressed)];
        if (!(asked < this.most.asked)) f.push('asked for its events in ' + M(asked) + ' (' + M(this.most.asked) + ' at most)');
        if (!(pressed < this.most.pressed)) f.push('a click told in ' + M(pressed) + ' (' + M(this.most.pressed) + ' at most)');
        if (s.length === 2 && row(s[0]) !== row(s[1])) f.push('the button moved: ' + row(s[0]) + ', then ' + row(s[1]));
        return f;
      },
    },
    {
      name: 'surf-tile', tiled: true, what: 'surf in the lower of two windows on the screen: where that is found out from a click, then :over at the right cells; in 40 columns, a click and :over too; nothing told while the keys are the other window\'s; and that window closed (Ctrl-] x), the screen as it was',
      init: 'init', cycles: 1500e6, pc: { files: {}, grid: () => ({ dial: gridOf(SF_HOSTS()) }) },
      get machine() {
        const P = '\u0100', L = P.repeat(12), SNAP = '\u0500' + P, M = sfMouse(), CRB = '\u033A\u021C\u03BA';
        const input = P.repeat(12) + '\r' + '\u0101cat /dev/vid/ctl /dev/vid/mousectl\r\u0101' + '\u0102' + CRB + 's' + L + 'surf home/hover.idml\r' + L.repeat(6) + SNAP +
          M.to(4, 33) + L + SNAP + M.click(40, 50) + L + M.to(4, 33) + L + SNAP + M.to(1, 35) + L + SNAP + M.click(4, 5) + L + M.to(4, 33) + L + SNAP +
          M.click(40, 50) + L + 'm' + L + SNAP + M.at(319, 239) + M.click(2, 22) + L + SNAP + M.to(1, 20) + L + SNAP + CRB + 'x' + L + '\u0103' + '\r\u0101ps; cat /dev/vid/ctl /dev/vid/mousectl\r\u0101echo after\r';
        return { vera: true, smc: { moves: M.moves }, sd: shellCard('/bin/rc -l', 'surftile'), input };
      },
      start(m) { sfStart(this)(m); },
      expect: ['% echo after\nafter\n%'],
      check(m, out) {
        const f = [], s = this.shots, said = i => sfRows(s[i]).slice(-1)[0], ctl = [...out.matchAll(/(vera [\s\S]*?swap \w+\n)/g)].map(x => x[1]);
        if (ctl.length !== 2 || ctl[0] !== ctl[1]) f.push('/dev/vid\'s state, before and after:\n' + ctl.join('---\n'));
        if (/ (hylang|surf)\n/.test(out)) f.push('surf, or its code\'s task, was left');
        if (s.length !== 8) return ['the screens: ' + s.length + ' (8 wanted)'];
        ['-', '-', 'over tip', 'over link', 'over link', '{40 11}', 'pressed', 'over link'].forEach((w, i) => { if (said(i) !== w) f.push('screen ' + i + ': ' + said(i) + ' (' + w + ' wanted)'); });
        return f;
      },
    },
    {
      name: 'surf-gallery', what: 'the IDML tour\'s gallery (sdk/idml/gallery), on the SD card with the tour (/sd/0/pages): surf shows its index, its six small pictures in their own colours; one clicked: its page, in 80 columns and in 40; that picture alone; the four depths; the eight patterns; and one of 640 by 480',
      init: 'init', cycles: 4000e6, sdcard: true,
      get machine() {
        const P = '\u0100', L = P.repeat(12), SNAP = '\u0500', M = sfMouse();
        return { vera: true, smc: { moves: M.moves }, input: P.repeat(12) + '\r' + P + '\u0102' + L + 'surf /sd/0/pages/gallery\r' + L.repeat(6) + SNAP +   // 0 the index
          M.click(10, 10) + L.repeat(5) + SNAP + 'm' + L.repeat(12) + SNAP +                          // 1 the first's page; 2 in 40 columns
          'gplanet.bmx\r' + L.repeat(6) + SNAP + ' ' + L + 'm' + L.repeat(4) +                         // 3 alone
          'gdepths.idml\r' + L.repeat(4) + SNAP + 'm' + L.repeat(6) + SNAP + 'm' + L.repeat(3) +       // 4 the depths; 5 in 40 columns
          'gpatterns.idml\r' + L.repeat(6) + SNAP + 'gbig-planet.bmx\r' + L.repeat(6) + SNAP + ' ' + L + 'q' + L + SNAP + '\u0103\r' + P + 'echo after\r' };    // 6 the patterns; 7 as big as the screen; 8 the end
      },
      start(m) { sfStart(this)(m); },
      expect: ['echo after\nafter\n'],
      check() {
        const f = galleryFaults(), s = this.shots, dir = d => fs.readdirSync(path.join(TOUR_DIR, d), { withFileTypes: true }).flatMap(e => e.isDirectory() ? dir(d + e.name + '/') : [d + e.name]);
        const v = new hydrafs.Volume(SDCARD); for (const n of dir('')) if (!/\.js$|^README|^(?:host|guests)\.idml$/.test(n)) { const e = v.tryWalk('/pages/' + n); if (!e || !Buffer.from(v.read(e)).equals(fs.readFileSync(path.join(TOUR_DIR, n)))) f.push(n + (e ? ' differs' : ' isn\'t') + ' on the card'); } v.close();
        if (s.length !== 9) return f.concat('the screens: ' + s.length + ' (9 wanted)');
        // Where a picture is: the first row and column where nearly all of it is right (or five rows of it, above the two under the page)
        const find = (i, n) => { const p = galleryPic(n), S = s[i], end = (S.lines - 2) * 8; for (let r = 2; r <= S.lines - 2 - Math.min(5, p.h / 8); r++) for (let k = 0; k <= S.cols - p.w / 8; k++) { let same = 0, all = 0; for (let y = 0; y < Math.min(p.h, end - r * 8); y += 5) for (let x = 0; x < p.w; x += 11) { const q = p.at(x, y); all++; if (S.dot((k * 8 + x) * S.big, (r * 8 + y) * S.big) === (q >> 8) * 0x110000 + (q >> 4 & 15) * 0x1100 + (q & 15) * 0x11) same++; } if (same > all * 0.97) return [k, r]; } return null; };
        const on = (i, names) => { const seen = names.map(n => { const at = find(i, n); if (at) sfFile(f, 'screen ' + i, s[i], n, ...at, (s[i].lines - 2) * 8); else f.push('screen ' + i + ': no ' + n + '.bmx'); return at + ''; }); if (new Set(seen).size !== names.length) f.push('screen ' + i + ': ' + seen); };
        on(0, GALLERY.map(n => n + '-s')); on(1, ['planet-4']); on(2, ['planet']);
        sfFile(f, 'alone', Object.assign(s[3], { big: 2 }), 'planet', [0, 0]);
        on(4, ['depth-1', 'depth-2']); on(5, ['depth-1', 'depth-2', 'depth-4', 'depth-8']);
        on(6, ['mandel', 'julia', 'plasma', 'rings', 'spiral', 'weave', 'pascal', 'hills'].map(n => 'pat-' + n));
        sfFile(f, 'as big as the screen', Object.assign(s[7], { big: 1 }), 'big-planet', [0, 0]);
        for (const i of [0, 1, 2, 4, 5, 6]) for (const l of [s[i].rows[s[i].lines - 1]]) if (/^\* /.test(l)) f.push('screen ' + i + ': ' + l);
        return f;
      },
    },
    {
      name: 'png2bmx', what: 'sim/tools/png2bmx.js, a PNG as a BMX picture: every kind of PNG, interlaced or not; the colours chosen; its size; what it refuses (tests/bmx.js)',
      init: 'init', cycles: 3e6, expect: ['POST ok'],
      check() { return toolChecks(); },
    },
    {
      name: 'surf-pic', what: 'pictures in surf (~img, BMX files): of 1 and 2 bits on the page in 80 columns, one of 8 by its content, all in 40; scrolled, cut by the window\'s top and its bottom; clicked: alone, and back; one in a link; one gone to; the text\'s colours never touched, and the screen, its palette and its layers as they were at the end',
      init: 'init', cycles: 3000e6, pc: { files: {}, grid: () => ({ dial: gridOf(SF_PIC_HOSTS()) }) },
      get machine() {
        const P = '\u0100', L = P.repeat(12), SNAP = '\u0500', M = sfMouse();
        const input = P.repeat(12) + '\r' + '\u0101cat /dev/vid/ctl /dev/vid/mousectl\r\u0101' + '\u0102' + L + SNAP + 'surf home/pics.idml\r' + L.repeat(4) + SNAP +    // 0 before; 1 the page
          M.wheel(1) + P + P + L + SNAP +                                      // 2 three rows down
          M.click(6, 19) + L.repeat(4) + SNAP + ' ' + L + SNAP +               // 3 [eight] clicked: alone; 4 back
          M.wheel(-1) + 'm' + L.repeat(8) + SNAP +                             // 5 40 columns
          M.wheel(1) + M.wheel(1) + P + P + L + SNAP +                         // 6 six rows down
          M.wheel(-1) + M.wheel(-1) + 'm' + L.repeat(2) + SNAP +               // 7 80 again
          'ggrid!home/eight.bmx\r' + L.repeat(4) + SNAP + M.click(3, 3) + L + SNAP + // 8 one gone to: alone; 9 a click: back
          M.click(4, 15) + L + SNAP + 'b' + L.repeat(3) + SNAP +               // 10 the one in the link clicked: the link's page; 11 back
          'ggrid!home/wide.bmx\r' + L.repeat(7) + SNAP + ' ' + L + 'q' + L + SNAP +  // 12 one of 640 by 480; 13 the end
          '\u0103' + '\r\u0101cat /dev/vid/ctl /dev/vid/mousectl\r\u0101echo after\r';
        return { vera: true, smc: { moves: M.moves }, sd: shellCard('/bin/rc -l', 'surfpic'), input };
      },
      start(m) { sfStart(this)(m); },
      expect: ['% echo after\nafter\n%'],
      check(m, out) {
        const f = [], s = this.shots, ctl = [...out.matchAll(/(vera [\s\S]*?swap \w+\n)/g)].map(x => x[1]);
        if (ctl.length !== 2 || ctl[0] !== ctl[1]) f.push('/dev/vid\'s state, before and after:\n' + ctl.join('---\n'));
        if (s.length !== 14) return f.concat('the screens: ' + s.length + ' (14 wanted)');
        const words = i => s[i].rows.map((r, n) => [n, r]).filter(([n, r]) => n > 2 && r && !r.startsWith('line') && !SF_HINT.startsWith(r)).map(([n, r]) => n + ' ' + r).join(', ');
        const text = (i, want) => { if (words(i) !== want) f.push('screen ' + i + '\'s text: ' + words(i) + ' (' + want + ' wanted)'); };
        const p80 = '3 top, 12 between, 20 after, 22 see [eight] there, 24 end', p40 = '3 top, 12 between, 20 after, 22 see';
        const page = i => { text(i, p80); sfPic(f, 'screen ' + i, s[i], 'one', 0, 5); sfPic(f, 'screen ' + i, s[i], 'two', 0, 14, 0, 1e9, i === 11 ? 8 : 0); sfBlack(f, 'screen ' + i + ', beside one', s[i], 5, 11, 20); sfBlack(f, 'screen ' + i + ', beside two', s[i], 14, 19, 12); };
        page(1);
        const down = i => { text(i, '9 between, 17 after, 19 see [eight] there, 21 end'); sfPic(f, 'screen ' + i, s[i], 'one', 0, 3, 8); sfPic(f, 'screen ' + i, s[i], 'two', 0, 11); sfBlack(f, 'screen ' + i + ', under one', s[i], 8, 9); sfBlack(f, 'screen ' + i + ', under two', s[i], 16, 17); };
        down(2); down(4); page(7); page(9); page(11);
        for (const i of [3, 8]) { sfPic(f, 'alone, ' + i, Object.assign(s[i], { big: 2 }), 'eight', [60, 70]); if (s[i].video & 0x20) f.push('screen ' + i + ': its text is on'); if (s[i].dot(4, 4)) f.push('screen ' + i + ': its edge isn\'t black'); }
        if (s[11].dot(1, 14 * 8 + 1) !== 0xAAAAAA || s[9].dot(1, 14 * 8 + 1)) f.push('the chosen picture hasn\'t its bar');
        text(5, p40); sfPic(f, 'in 40', s[5], 'one', 0, 5); sfPic(f, 'in 40', s[5], 'two', 0, 14); sfPic(f, 'in 40', s[5], 'eight', 0, 23, 0, 40);
        sfPic(f, 'in 40, down', s[6], 'two', 0, 8); sfPic(f, 'in 40, down', s[6], 'eight', 0, 17, 0, 88);
        if (!s[10].rows[2].startsWith('grid!home/other.idml')) f.push('the picture in the link: ' + s[10].rows[2]); sfBlack(f, 'the page without', s[10], 5, 50);
        sfPic(f, 'of 640 by 480', Object.assign(s[12], { big: 1 }), 'wide', [0, 0]);
        for (const i of [1, 2, 4, 5, 6, 7, 9, 10, 11]) if (!s[i].pal.subarray(0, 32).equals(s[0].pal.subarray(0, 32))) f.push('screen ' + i + ': the text\'s colours changed');
        if (!s[13].pal.equals(s[0].pal)) f.push('the palette isn\'t as it was');
        // (The text's layer as it was, but for its VSCROLL: a window scrolls by it (vid.s), so it's any whole row of the map's 64)
        const still = i => s[i].layers[1].split(',').slice(0, 5).join(), vs = i => { const l = s[i].layers[1].split(','); return +l[5] + 256 * l[6]; };
        if (still(13) !== still(0) || s[13].video !== s[0].video) f.push('the layers: ' + s[13].layers + ' ' + s[13].video + ', not ' + s[0].layers + ' ' + s[0].video);
        s.forEach((x, i) => { if (vs(i) % 8 || vs(i) >= 64 * 8) f.push('screen ' + i + ': its VSCROLL ' + vs(i) + ', no row of the map'); });
        if (s[13].lines !== s[0].lines || !s[13].rows[0].startsWith(' 0 rc') || s[13].rows[1] !== s[0].rows[1] || s[13].rows[2] !== '%' || s[13].rows.slice(3).some(r => r)) f.push('the screen at the end: ' + JSON.stringify(s[13].rows));
        return f;
      },
    },
    {
      name: 'surf-pic-bad', what: 'pictures surf doesn\'t show: headers that lie, one that\'s compressed, one cut short, one whose host says it\'s longer than it is, one that isn\'t there, one on another host (not asked for); their contents shown, and :failed told why; a good one among them, and :loaded',
      init: 'init', cycles: 3000e6, get pc() { return { files: {}, grid: () => ({ dial: this.dial = gridOf(SF_PIC_HOSTS()) }) }; },
      get machine() {
        const P = '\u0100', L = P.repeat(12), SNAP = '\u0500';
        return { vera: true, smc: {}, sd: shellCard('/bin/rc -l', 'surfpicbad'), input: P.repeat(12) + '\r\u0101\u0102' + L + 'surf home/bad.idml\r' + L.repeat(16) + SNAP + 'm' + L.repeat(6) + SNAP + 'q' + L + '\u0103\r\u0101echo after\r' };
      },
      start(m) { sfStart(this)(m); },
      expect: ['% echo after\nafter\n%'],
      check() {
        const f = [], s = this.shots;
        if (s.length !== 2) return ['the screens: ' + s.length + ' (2 wanted)'];
        const said = s.map(x => x.rows.slice(3, -1).join('\n')), t = said[1].replace(/\n/g, ' '), names = ['magic', 'version', 'bits', 'depth', 'narrow', 'broad', 'high', 'flat', 'colours', 'early', 'far', 'packed', 'cut', 'short', 'none', 'far-off'];
        for (const n of names) if (!said[0].replace(/\n/g, ' ').includes('[' + n + ']')) f.push(n + '\'s content isn\'t shown');
        if (said.join().includes('[fine]')) f.push('the good one\'s content is shown');
        const at = s[0].rows.findIndex(r => r.startsWith('[')); const row = s[0].rows.findIndex((r, i) => i > at && !r) + 1; sfPic(f, 'the good one', s[0], 'one', 0, row);
        const why = { magic: 'it isn\'t a BMX picture', version: 'it isn\'t a BMX picture of version 1', bits: 'its header is wrong', depth: 'its header is wrong', narrow: 'its header is wrong', broad: 'it\'s bigger than the screen', high: 'it\'s bigger than the screen',
          flat: 'its header is wrong', colours: 'its header is wrong', early: 'its header is wrong', far: 'it\'s cut short', packed: 'it\'s compressed', cut: 'it\'s cut short', short: 'it\'s cut short', none: 'not found', 'far-off': 'it\'s on another host' };
        for (const n in why) if (!t.includes(n + ' ' + why[n] + '.')) f.push(n + ': not told ' + why[n]);
        if (!t.includes('fine loaded.')) f.push('fine: not told it\'s loaded');
        if (f.length) f.push('told: ' + t);
        if (!said[1].replace(/\n/g, ' ').includes('[short]')) f.push('in 40 columns, short\'s content isn\'t shown');
        if (this.dial.calls.some(c => c.startsWith('away'))) f.push('the other host was asked');
        return f;
      },
    },
    {
      name: 'surf-pic-more', what: 'surf\'s pictures: one in a table; of 4 bits, in 40 columns and alone (its palette offset); the mouse over one; the page changed by its code, and its pictures not asked for again; another host\'s, only once it\'s chosen; a page come back to, at the row it had',
      init: 'init', cycles: 3000e6, get pc() { return { files: {}, grid: () => ({ dial: this.dial = gridOf(SF_PIC_HOSTS()) }) }; },
      get machine() {
        const P = '\u0100', L = P.repeat(12), SNAP = '\u0500', M = sfMouse();
        return { vera: true, smc: { moves: M.moves }, sd: shellCard('/bin/rc -l', 'surfpicmore'), input: P.repeat(12) + '\r\u0101\u0102' + L + 'surf home/more.idml\r' + L.repeat(8) + SNAP +    // 0 the page
          M.to(8, 6) + L.repeat(2) + SNAP + M.to(40, 40) + M.wheel(1) + M.wheel(1) + M.wheel(1) + L + SNAP +       // 1 over two; 2 nine rows down
          'ggrid!home/other.idml\r' + L.repeat(2) + 'b' + L.repeat(7) + SNAP +                                 // 3 another page, and back
          M.wheel(-3) + M.wheel(-1) + M.wheel(-1) + L + 'm' + L.repeat(4) + SNAP + 'm' + L.repeat(3) +             // 4 40 columns
          'ggrid!home/four.bmx\r' + L.repeat(2) + SNAP + ' ' + L + '\t\r' + L.repeat(3) + SNAP + ' ' + L + '\t\r' + L.repeat(3) + SNAP + ' ' + L + 'q' + L + SNAP + '\u0103\r\u0101echo after\r' };    // 5 alone; 6 [four] chosen, 7 [far]; 8 the end
      },
      start(m) { sfStart(this)(m); const asked = [], t = this; t.asked = asked; const push = t.shots.push.bind(t.shots); t.shots.push = x => { asked.push([t.dial.calls.slice(), t.dial.log.filter(l => l.includes('two.bmx')).length]); return push(x); }; },
      expect: ['% echo after\nafter\n%'],
      check() {
        const f = [], s = this.shots;
        if (s.length !== 9) return ['the screens: ' + s.length + ' (9 wanted)'];
        const text = (i, want) => { const got = s[i].rows.map((r, n) => n + ' ' + r).slice(3, 26).filter(l => / ./.test(l)).slice(0, 5).join(', '); if (got !== want) f.push('screen ' + i + ': ' + got + ' (' + want + ' wanted)'); };
        const lr = '5 left' + ' '.repeat(16) + 'right';
        text(0, '3 -, ' + lr + ', 11 [four], 13 [far], 22 line 1'); sfPic(f, 'in a table', s[0], 'two', 6, 5); sfPic(f, 'the page', s[0], 'one', 0, 15); sfBlack(f, 'under it', s[0], 10, 15, 8);
        text(1, '3 over 1, ' + lr + ', 11 [four], 13 [far], 22 line 1'); sfPic(f, 'changed', s[1], 'two', 6, 5); sfPic(f, 'changed', s[1], 'one', 0, 15);
        if (!this.asked[0][1] || this.asked[1][1] !== this.asked[0][1]) f.push('two asked for: ' + this.asked[0][1] + ' and ' + this.asked[1][1] + ' messages');
        for (const i of [2, 3]) { text(i, '4 [far], 13 line 1, 15 line 2, 17 line 3, 19 line 4'); sfPic(f, 'down, ' + i, s[i], 'one', 0, 6); }
        text(4, '3 -, ' + lr + ', 16 [far], 25 line 1'); sfPic(f, 'in 40', s[4], 'two', 6, 5); sfPic(f, 'in 40', s[4], 'four', 0, 11); sfPic(f, 'in 40', s[4], 'one', 0, 18);
        for (const i of [5, 6]) { sfPic(f, 'alone, ' + i, s[i], 'four', [128, 104]); if (s[i].video & 0x20) f.push('screen ' + i + ': its text is on'); }
        sfPic(f, 'another host\'s, alone', s[7], 'one', [240, 216]);
        if (this.asked[6][0].some(c => c.startsWith('away')) || !this.asked[7][0].some(c => c.startsWith('away'))) f.push('the other host: ' + this.asked[6][0] + '; ' + this.asked[7][0]);
        if (!s[8].rows.includes('%')) f.push('the end: ' + s[8].rows.join('|'));
        return f;
      },
    },
    {
      name: 'surf-pic-stop', what: 'a picture as it comes, slowly: what there is of it shown, the page moved by a key meanwhile; Ctrl-C stops it and those after it, their contents shown, and surf goes on',
      init: 'init', cycles: 2000e6, get pc() { return { files: {}, grid: () => ({ dial: this.dial = gridOf(SF_PIC_HOSTS()) }) }; },
      get machine() {
        const P = '\u0100', L = P.repeat(12), SNAP = '\u0500', M = sfMouse();
        return { vera: true, smc: { moves: M.moves }, sd: shellCard('/bin/rc -l', 'surfpicstop'), input: P.repeat(12) + '\r\u0101\u0102' + L + SNAP + 'surf home/slow.idml\r' + L.repeat(4) + SNAP + M.wheel(1) + L + SNAP + '\x03' + L + SNAP + M.wheel(-1) + L + SNAP +
          'gfile!/rom/lib/surf/help.idml\r' + L + SNAP + 'q' + L + SNAP + '\u0103\r\u0101echo after\r' };
      },
      start(m) { sfStart(this)(m); const reads = [], t = this; t.reads = reads; const push = t.shots.push.bind(t.shots); t.shots.push = x => { reads.push(t.dial.log.length); return push(x); }; },
      expect: ['% echo after\nafter\n%'],
      check() {
        const f = [], s = this.shots;
        if (s.length !== 7) return ['the screens: ' + s.length + ' (7 wanted)'];
        if (s[1].rows[3] !== 'a' || s[1].rows.join().includes('[slow]')) f.push('as it comes: ' + s[1].rows.slice(3, 8).join(' | '));
        sfPic(f, 'its beginning', s[1], 'wide', 0, 5, 0, 16); if (s[1].rows.join().includes('[late]') || s[1].dot(8, 440)) f.push('it\'s all there at once');
        sfPic(f, 'its beginning, moved', s[2], 'wide', 0, 3, 8, 24);
        for (const i of [3, 4]) { if (i === 4 && !s[i].rows.includes('[slow]') || !s[i].rows.includes('[late]')) f.push('stopped, screen ' + i + ': ' + s[i].rows.slice(3, 12).join(' | ')); sfBlack(f, 'stopped', s[i], 10, 50, 20); }
        if (!s[3].rows[58].startsWith('Stopped')) f.push('it isn\'t said: ' + s[3].rows[58]);
        if (this.reads[4] !== this.reads[3]) f.push('it was still asked for');
        if (!s[5].rows[2].startsWith('file!/rom/lib/surf/help.idml')) f.push('a page after it: ' + s[5].rows[2]);
        if (!s[6].pal.equals(s[0].pal)) f.push('the palette isn\'t as it was');
        return f;
      },
    },
    {
      name: 'surf-none', what: 'surf with no Vera X: said, and nothing else done',
      init: 't_rc', cycles: 100e6,
      machine: { input: '\u0101surf home; echo $status\r\u0101echo after\r' },
      expect: ['% surf home; echo $status\nsurf: there\'s no Vera X: textsurf shows the grid on any terminal\n1\n% echo after\nafter\n%'],
    },
    {
      name: 'pc-damage', what: '/pc\'s frames damaged on the line: requests (the PC tool asks for them again: its NAK), a reply (the Hydra asks again, and the PC tool answers from its last reply); the answers right, nothing damaged shown; serctl counts them (2 nak, 1 damaged)',
      init: 't_rc', cycles: 140e6, pc: { files: { 'hello.txt': 'Hello from the PC\n' }, damage: ['q3', 'r4', 'q6'] },
      machine: { input: 'āls /pc\rācat /pc/hello.txt\rācat /pc/hello.txt\rācat /dev/serctl\r' },
      expect: ['% ls /pc\nhello.txt\n%', '% cat /pc/hello.txt\nHello from the PC\n% cat /pc/hello.txt\nHello from the PC\n%', ' req, 0 cut short, 0 unanswered, 1 damaged, 2 nak, 0 gone\nline 0 overruns, 0 framing errors, 0 dropped\n%'],
      check: m => pcReport(m, 1, 2, 1),
    },
    {
      name: 'pc-cut', what: 'a frame from the PC cut short with no request out (the PC tool stopped part-way: a /pc reply, a 9P message): dropped once it has been quiet half a second, the keys after it keys, not the rest of the frame',
      init: 't_rc', cycles: 120e6,
      machine: { input: 'ā' + PC_CUT + '\u0100\u0100echo after\rā' + P9_CUT + '\u0100\u0100echo b9\r' },
      expect: ['% echo after\nafter\n%', '% echo b9\nb9\n%'],
    },
    {
      name: 'pc-reset', what: 'the PC tool\'s first bytes (sim/lib/pcproto.js\'s RESET: a frame start whose length the Hydra refuses), right after a frame cut short: the frame dropped at once, the keys after them keys',
      init: 't_rc', cycles: 100e6,
      get machine() { const r = String.fromCharCode(...PCP.RESET); return { input: 'ā' + PC_CUT + r + 'echo after\rā' + P9_CUT + r + 'echo b9\r' }; },
      expect: ['% echo after\nafter\n%', '% echo b9\nb9\n%'],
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
      name: '9p-big', jsOnly: P9_JS_ONLY, what: '9P: messages bigger than the Hydra\'s (its msize 240): a write of 1000 bytes (the bridge\'s pieces, answered once), reads cut to 229, a write past the end, an open that truncates; a walk too big (the bridge\'s Rerror) and one past PATH_MAX (exportfs\'s); a file whose path is 127 characters made, renamed, read and removed, and one of 128 refused',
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
      name: 'hytalk9p', jsOnly: P9_JS_ONLY, what: 'a conversation with a page\'s reader on the PC, through exportfs and /dev/ask (docs/design/plans/SEAL.md): its first page, an answer and the next, by hyanswer.hl; that hylang killed, its file gone, another begun, and the conversation gone on with; one that was changed, refused',
      init: 't_rc', cycles: 900e6,
      get machine() {
        this.p9 = p9Host(P9_TALK_STEPS(), { start: t => /answering\n/.test(t.replace(/\r/g, '')) });
        return { sd: hylangCard(this.name), pcHost: this.p9.make(), input: '\u0101cd /sd/0; exportfs &\r\u0101hylang hyanswer.hl &\r\u0101talk=$apid\r' };
      },
      expect: ['\n9p-done\n'],
      check() { return this.p9.faults(); },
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
