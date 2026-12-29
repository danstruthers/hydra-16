// ****************************************************************************
// hybase.js - the tests of HyBase's driver, #h (modules/hybase; docs/design/plans/HYBASE.md): databases made on the PC
// (pc/hybase.js), read on the Hydra (../tests.js: the index)
'use strict';
const { Database, escapeName, valueBytes, crc32 } = require('../../pc/hybase.js');
const { mixed, dice } = require('../hybase.js');
const numref = require('../ref/numref.js');
const tarfile = require('../tarfile.js');
const fs = require('fs');
const path = require('path');
const TICK = 5;                                               // (ms: the kernel's TICK_HZ is 200)
const hydrafs = require('../../../base/tools/hydrafs.js');
const { typed, expected, clockOf, imageCard, CARD_DIR } = require('../lib/common.js');

// A card of 8 MB in SD device dev, its image obj/cards/NAME.img, its files { name: a Buffer }
function cardOf(dev, name, files) {
  fs.mkdirSync(CARD_DIR, { recursive: true });
  hydrafs.setNow(0x1000);
  const f = path.join(CARD_DIR, name + '.img');
  hydrafs.mkfs(f, 8, name.toUpperCase(), undefined, true);
  const v = new hydrafs.Volume(f);
  for (const [n, data] of Object.entries(files)) v.put(n, data);
  v.close();
  return imageCard(dev, f, 16384);
}

// A school: two tables, an index, and a record with nothing in it
function school() {
  const f = [], db = Database.create({ now: () => 0x5000 });
  for (const l of ['table students name:text surname:text grade:number', 'table marks id:number student:text mark:number', 'index students grade']) db.command(l);
  db.load('students', 'ada\tLovelace\t11\nalan\tTuring\t12\ngrace\tHopper\t11\nkate\t\t\n');
  db.load('marks', '1\tada\t9.5\n2\talan\t8\n10\tada\t10\n-3\tgrace\t1/3\n');
  db.save();
  return db;
}

const DB = school();
// Another: a table tN, a record in it, its number of 500 digits; and a table of 32 columns, so that its ctl is longer than
// the driver's window on a text
const DIGITS = '1234567890'.repeat(50), WIDE = 'table wide ' + Array.from({ length: 32 }, (_, i) => 'column-' + i + ':' + ['text', 'number'][i & 1]).join(' ');
function other(n) {
  const db = Database.create({ now: () => 0x6000 });
  db.command('table t' + n + ' k:text n:number'); db.command(WIDE);
  db.put('t' + n, 'k', { n: numref.parse(DIGITS) });
  db.save();
  return db.file();
}
// (Read here and there in it: forward, back, past its end)
const OTHER_CTL = 'table t4 k:text n:number\n' + WIDE + '\n', PLACES = [530, 0, 3, 540, 511, OTHER_CTL.length - 5, OTHER_CTL.length, 5000, 10];
const SEEK_FS = 's" /db/d/ctl" r/o open-file throw constant f\n: r 0 f reposition-file throw pad 9 f read-file throw ." <" pad swap type ." >" ;\n' + PLACES.map(n => n + ' r').join(' ') + '\n';
const FIRST = [
  ['bind \'#n\' /sd; start hybase; mount \'#h\' /db; ls /sd', 'null\nzero\nkmesg'],
  ['cat /db/ctl; ls /db', 'ctl'],
  ['echo open school /sd/0/school.hdb >/db/ctl; echo status $status', 'status'],
  ['cat /db/ctl; ls /sd', 'open school /sd/0/school.hdb\nnull\nzero\nkmesg'],
  ['ls /db', 'ctl\nschool/'],
  ['ls /db/school', 'ctl\nmarks/\nstudents/'],
  ['cat /db/school/ctl', DB.design().join('\n')],
  ['ls /db/school/students', DB.answer('students').trimEnd()],
  ['ls /db/school/marks', DB.answer('marks').trimEnd()],
  ['cat /db/school/students/ada', DB.answer('students/ada').trimEnd()],
  ['cat /db/school/marks/-3 /db/school/marks/1', (DB.answer('marks/-3') + DB.answer('marks/1')).trimEnd()],
  ['cat /db/school/marks/10.0:mark,id /db/school/students/kate:', DB.answer('marks/10:mark,id') + DB.answer('students/kate:').slice(0, -1)],
  ['ls -l /db/school /db/school/students',
    '--r--r--r-- h-      119 2000-01-01 01:08 ctl\nd-r--r--r-- h-        0 2000-01-01 01:08 marks\nd-r--r--r-- h-        0 2000-01-01 01:08 students\n--r--r--r-- h-       35 2000-01-01 05:41 ada\n--r--r--r-- h-       34 2000-01-01 05:41 alan\n--r--r--r-- h-       35 2000-01-01 05:41 grace\n--r--r--r-- h-       10 2000-01-01 05:41 kate'],
  ['cat /db/school/students/nobody', 'cat: /db/school/students/nobody: not found'],
  ['cat /db/school/students/ada:age', 'cat: /db/school/students/ada:age: invalid argument'],
  ['cat /db/school/students/ada%2 /db/school/students/%00',
    'cat: /db/school/students/ada%2: invalid argument\ncat: /db/school/students/%00: invalid argument'],
  ['cat /db/school/students/ada/x /db/school/ctl/x /db/none /db/school/none /db/school/marks/ada',
    'cat: /db/school/students/ada/x: not found\ncat: /db/school/ctl/x: not found\ncat: /db/none: not found\ncat: /db/school/none: not found\ncat: /db/school/marks/ada: not found'],
  ['cat /db/school/students/%61da:grade /db/school/marks/20%2F2:mark', '11\n10'],
  // Nothing can be changed yet
  ['echo x=1 >/db/school/students/ada; echo x >/db/school/students/new; rm /db/school/students/ada; mkdir /db/school/x',
    'rc: /db/school/students/ada: read-only\nrc: /db/school/students/new: read-only\nrm: /db/school/students/ada: read-only\nmkdir: /db/school/x: read-only'],
  ['mv /db/school/students/ada /db/school/students/eve; echo table t a:text >/db/school/ctl; echo >/db/school',
    'mv: /db/school/students/ada: read-only\nrc: /db/school/ctl: read-only\nrc: /db/school: is a directory'],
  // Opening and closing: what's refused
  ['fn o {echo $* >/db/ctl}; o open school /sd/0/school.hdb; o open two /sd/0/school.hdb; o open two /sd/0/none',
    'echo: write error: already exists\necho: write error: busy\necho: write error: not found'],
  ['o open two /sd/0/text; o open two /sd/0/short; o open two /sd/0',
    'echo: write error: invalid argument\necho: write error: i/o error\necho: write error: is a directory'],
  ['o open ctl /sd/0/school.hdb; o open 2x /sd/0/school.hdb; o open ninechars /sd/0/school.hdb; o open two',
    'echo: write error: invalid argument\necho: write error: invalid argument\necho: write error: invalid argument\necho: write error: invalid argument'],
  ['o open two a b; o shut school; o close none; o; echo status $status',
    'echo: write error: invalid argument\necho: write error: invalid argument\necho: write error: not found\nstatus'],
  ['{o close school} </db/school/students/ada', 'echo: write error: busy'],
  ['o open b /sd/0/2; o open c /sd/0/3; o open d /sd/0/4; o open e /sd/0/2; ls /db',
    'echo: write error: too many open files\nctl\nschool/\nb/\nc/\nd/'],
  ['o close c; o open e /sd/0/3; cat /db/ctl',
    'open school /sd/0/school.hdb\nopen b /sd/0/2\nopen e /sd/0/3\nopen d /sd/0/4'],
  ['cat /db/e/t3/k /db/e/t3/k:n; cat /db/d/ctl', 'k=k\nn=' + DIGITS + '\n' + DIGITS + '\n' + OTHER_CTL.trimEnd()],
  ['mount \'#f\' /sd; forth </sd/0/seek.fs; echo', PLACES.map(n => '<' + OTHER_CTL.substr(n, 9) + '>').join('')],
  ['mount \'#h\' /mnt school; ls /mnt; cat /mnt/students/ada:grade; ls -ld /mnt; mount \'#h\' /mnt none; ls /mnt; unmount /mnt',
    'ctl\nmarks/\nstudents/\n11\nd-r--r--r-- h-        0 2000-01-01 01:08 /mnt\nls: /mnt: not found'],
  ['start hybase; start hybase 16; start hybase 0; start hybase x',
    'start: hybase: already exists\nstart: hybase: invalid argument\nstart: hybase: invalid argument\nstart: hybase: invalid argument'],
  ['cd /db/school/students; echo *; for(i in *) cat $i:surname; cd',
    'ada alan grace kate\nLovelace\nTuring\nHopper\n'],
];
const EDIT = '\u0101edit /db/school/students/ada\r' + '\u0100'.repeat(4) + '\x18';                 // (Read, and left: Ctrl-X)
const LAST = [
  ['cp /sd/0/school.hdb /ram/s; o close b; echo open b \'#fr/\'$task/s >/db/ctl; cat /db/b/students/ada:grade /db/ctl',
    '11\nopen school /sd/0/school.hdb\nopen b #fr/2/s\nopen e /sd/0/3\nopen d /sd/0/4'],
  ['o close school; o close b; o close d; o close e; ls /db', 'ctl'],
];

// Databases read whole: tar of all of each, from a card, /sram and the ROM disk, two at a time; the tar files are on the card
const MIXED = ['card', 'sram', 'rom'].map((n, i) => ({ name: n, db: mixed(100 + i, 60) }));
const WHOLE = [
  ['start hybase; mount \'#h\' /db; cp /sd/0/sram.hdb /sram/sram.hdb; echo $status', ''],
  ['for(l in \'card /sd/0/card.hdb\' \'sram /sram/sram.hdb\' \'rom /rom/rom.hdb\') echo open $l >/db/ctl; cat /db/ctl',
    'open card /sd/0/card.hdb\nopen sram /sram/sram.hdb\nopen rom /rom/rom.hdb'],
  ['cd /db; {tar cf /sd/0/card.tar card & tar cf /sd/0/sram.tar sram & cp /sd/0/card.hdb /sd/0/again; wait; echo done}; cd', 'done'],
  ['cd /db; tar cf /sd/0/rom.tar rom; cd; cmp /sd/0/card.hdb /sd/0/again; echo $status', ''],
];
// The name a folder shows for a record's (name: the whole one; key: its value): one that's longer than a stat record's room is
// its first 22 characters, not in the middle of an escape, ~, and the CRC-32 of its stored key
function shown(name, key) {
  if (name.length < 32) return name;
  const start = name.slice(0, 22), at = start.lastIndexOf('%');
  return (at > 19 ? start.slice(0, at) : start) + '~' + crc32(valueBytes(key)).toString(16).toUpperCase().padStart(8, '0');
}
// What a tar of database db (a folder NAME) should have: { path: its text }
function wholeOf(name, db) {
  const want = {};
  want[name + '/ctl'] = db.design().map(l => l + '\n').join('');
  for (const t of db.tables.keys()) { const keys = db.answer(t).split('\n'); let i = 0; for (const { values } of db.records(t)) { const k = keys[i++]; want[name + '/' + t + '/' + shown(k, values[0])] = db.answer(t + '/' + k); } }
  return want;
}

// Damaged databases, each a page or two of its own with bytes changed (or its roots, the header's sum made right again): read
// to their end or to an error, and closed; and the driver is as well as it was
const DAMAGED = 24;
function damaged() {
  const { upTo, one } = dice(7), good = mixed(103, 25).file(), files = { good };
  for (let i = 0; i < DAMAGED; i++) {
    const b = Buffer.from(good), pages = b.length / 512 - 2, page = () => 512 * (2 + upTo(pages));
    if (i % 3 === 0) {
      for (const at of [0, 512]) { for (let n = 0; n < 3; n++) b.writeUInt16LE(one([1, 2 + upTo(pages), 60000]), at + 16 + 2 * upTo(4)); b.writeUInt32LE(crc32(b.subarray(at, at + 508)), at + 508); }
    } else for (let p = page(), n = 0; n < 40; n++) { if (n % 10 === 9) p = page(); b[p + upTo(i % 3 === 1 ? 16 : 512)] = one([0, 1, 2, 255, upTo(256)]); }
    files['d' + i] = b;
  }
  return files;
}
const DAMAGE_LINES = [
  ['start hybase 1; mount \'#h\' /db; for(i in good d0) {echo open $i /sd/0/$i >/db/ctl}; tar cf /ram/a /db/good/words', null],
  ['fn t {echo open x /sd/0/$1 >/db/ctl && {tar c /db/x >/dev/null; echo close x >/db/ctl}}', null],
  ['for(i in `{seq 1 ' + (DAMAGED - 1) + '}) t d$i >[2]/dev/null; echo close d0 >/db/ctl; ls /db', 'ctl\ngood/'],
  ['tar cf /ram/b /db/good/words; cmp /ram/a /ram/b; echo same $status', 'same'],
];

// A bigger one, its trees three levels deep: its tables' folders whole (cat gives a folder's stat records), and how long
// files in it take to open, read and close by their names, 200 times each: in HyForth, in ticks
const BIG = mixed(5, 700), BIG_TABLES = ['words', 'sums', 'deep'];
const BIG_KEY = t => BIG.answer(t).split('\n').filter(k => k.length < 25 && !k.includes(' '))[100];
const SPEED = [                                             // (What, its name, the budget in ms: a 2.0A's, a 1.8's)
  ['a value', '/db/big/words/' + BIG_KEY('words') + ':size', 20, 60],
  ['a record', '/db/big/words/' + BIG_KEY('words'), 20, 60],
  ['a value by a number', '/db/big/sums/' + BIG_KEY('sums') + ':why', 20, 60],
];
const SPEED_FS = ['lib hydra lib file',
  ': one ( a u -- ) r/o open-file throw >r pad 300 r@ read-file throw drop r> close-file throw ;',
  ': ticks ( xt -- ) sys-ticks >r 200 0 do dup >r execute r> loop drop sys-ticks r> - ." ticks " . cr ;',
  ...SPEED.flatMap(([, name], i) => [': t' + i + ' s" ' + name + '" one ;', "' t" + i + ' ticks'])].map(l => l + '\n').join('');
const BIG_LINES = [
  ['start hybase; mount \'#h\' /db; echo open big /sd/0/big >/db/ctl; forth </sd/0/speed.fs', null],
  ...BIG_TABLES.map(t => ['cat /db/big/' + t + ' >/sd/0/' + t + '; echo $status', '']),
];

module.exports = {
  tests: [
    {
      name: 'hybase', what: 'HyBase (start hybase, #h): a database made on the PC opened, its tables listed, records and values read by name (cat, ls -l, edit, HyForth, at any place in a long one), and what\'s refused; its namespace is its own (the shell\'s /sd is another\'s)',
      init: 't_rc', cycles: 200e6,
      get machine() { return { sd: [cardOf(0, 'hybase0', { 'school.hdb': DB.file(), text: Buffer.from('Not a database\n'.repeat(99)), short: DB.file().subarray(0, DB.file().length - 512), 'seek.fs': Buffer.from(SEEK_FS), 2: other(2), 3: other(3), 4: other(4) })], input: typed(FIRST) + EDIT + typed(LAST) }; },
      get expect() { return [...expected(FIRST), ...expected(LAST), 'surname=Lovelace', '3 lines']; },
    },
    {
      name: 'hybase-whole', what: 'HyBase: databases on a card, /sram and the ROM disk read whole, as the PC\'s tool reads them, by tar: two at a time, with a copy from the card going on',
      init: 't_rc', cycles: 3000e6,
      romDisk: files => [...files, { path: 'rom.hdb', data: MIXED[2].db.file() }],
      get machine() { this.card = cardOf(0, 'hybase1', { 'card.hdb': MIXED[0].db.file(), 'sram.hdb': MIXED[1].db.file() }); return { sd: [this.card], input: typed(WHOLE) }; },
      get expect() { return expected(WHOLE); },
      check() {
        const f = [];
        this.card.save();
        const v = new hydrafs.Volume(this.card.file);
        for (const { name, db } of MIXED) {
          const want = wholeOf(name, db), got = {};
          for (const x of tarfile.read(v.read(v.walk(name + '.tar')))) if (!x.dir) got[x.name] = x.bytes.toString('latin1');
          const w = Object.keys(want), g = Object.keys(got);
          if (w.length !== g.length) f.push(name + ': ' + g.length + ' files, not ' + w.length);
          w.forEach((k, i) => { if (f.length < 8 && g[i] !== k) f.push(name + ': file ' + i + ' is ' + g[i] + ', not ' + k); else if (f.length < 8 && got[k] !== want[k]) f.push(k + ': ' + JSON.stringify(got[k]) + ', not ' + JSON.stringify(want[k])); });
        }
        return f;
      },
    },
    {
      name: 'hybase-damage', what: 'HyBase: damaged databases read to an error, not for good',
      init: 't_rc', cycles: 2000e6,
      get machine() { return { sd: [cardOf(0, 'hybase2', damaged())], input: typed(DAMAGE_LINES) }; },
      get expect() { return expected(DAMAGE_LINES); },
    },
    {
      name: 'hybase-big', what: 'HyBase: tables of 700 records listed whole, and the time a name takes to open, read and close (docs/design/plans/HYBASE.md, section 13)',
      init: 't_rc', cycles: 1000e6,
      get machine() { this.card = cardOf(0, 'hybase3', { big: BIG.file(), 'speed.fs': Buffer.from(SPEED_FS) }); return { sd: [this.card], input: typed(BIG_LINES) }; },
      get expect() { return expected(BIG_LINES).slice(1); },
      check(m, out) {
        const f = [], ticks = [...out.matchAll(/^ticks (\d+)/gm)].map(x => +x[1]);
        SPEED.forEach(([what, , ...ms], i) => { const took = ticks[i] * TICK / 200, most = ms[clockOf(m) === 2 ? 0 : 1]; if (!(took <= most)) f.push(what + ': ' + took + ' ms, more than ' + most); });
        this.notes = ['in ms: ' + ticks.map(t => t * TICK / 200).join(', ')];
        this.card.save();
        const v = new hydrafs.Volume(this.card.file);
        for (const t of BIG_TABLES) {
          const b = v.read(v.walk(t)), keys = BIG.answer(t).split('\n'), want = [...BIG.records(t)].map((r, i) => shown(keys[i], r.values[0])), got = [], paths = new Set();
          for (let at = 0; at < b.length; at += 64) { got.push(b.toString('latin1', at, at + 32).replace(/\0.*$/s, '')); paths.add(b.readUInt32LE(at + 34)); }
          const i = want.findIndex((k, i) => got[i] !== k);
          if (i >= 0 || got.length !== want.length) f.push(t + ': ' + got.length + ' records, not ' + want.length + (i < 0 ? '' : '; ' + i + ' is ' + got[i] + ', not ' + want[i]));
          if (paths.size !== got.length) f.push(t + ': two records with one qid');
        }
        return f;
      },
    },
  ],
};
