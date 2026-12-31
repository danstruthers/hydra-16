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

// A card of 8 MB in SD device dev, its image obj/cards/NAME.img, its files { name: a Buffer }; left: so many bytes of it free
// (A file that's null: a directory whose files are compressed; a name in one: such a file)
function cardOf(dev, name, files, left) {
  fs.mkdirSync(CARD_DIR, { recursive: true });
  hydrafs.setNow(0x1000);
  const f = path.join(CARD_DIR, name + '.img');
  hydrafs.mkfs(f, 8, name.toUpperCase(), undefined, true);
  const v = new hydrafs.Volume(f);
  for (const [n, data] of Object.entries(files)) if (data) v.put(n, data); else { v.mkdir(n); v.setPacked(v.walk(n), true); }
  if (left) v.put('fill', Buffer.alloc((v.freeCount * v.cluster - left) >> 9 << 9));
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
  ['bind \'#n\' /sd; start hybase; mount \'#h\' /db; ls -U /sd', 'null\nzero\nkmesg'],
  ['cat /db/ctl; ls -1 /db', 'ctl'],
  ['echo open school /sd/0/school.hdb >/db/ctl; echo status $status', 'status'],
  ['cat /db/ctl; ls -U /sd', 'open school /sd/0/school.hdb\nnull\nzero\nkmesg'],
  ['ls -1 /db', 'ctl\nschool/'],
  ['ls -1 /db/school', 'ctl\nask\nmarks/\nstudents/'],
  ['cat /db/school/ctl', DB.design().join('\n')],
  ['ls -1 /db/school/students', DB.answer('students').trimEnd()],
  ['ls -1 /db/school/marks', DB.answer('marks').trimEnd()],
  ['cat /db/school/students/ada', DB.answer('students/ada').trimEnd()],
  ['cat /db/school/marks/-3 /db/school/marks/1', (DB.answer('marks/-3') + DB.answer('marks/1')).trimEnd()],
  ['cat /db/school/marks/10.0:mark,id /db/school/students/kate:', DB.answer('marks/10:mark,id') + DB.answer('students/kate:').slice(0, -1)],
  ['ls -l1 /db/school /db/school/students',
    '--rw-rw-rw- h-      119 2000-01-01 01:08 ctl\n--rw-rw-rw- h-        0 2000-01-01 01:08 ask\nd-rw-rw-rw- h-        0 2000-01-01 01:08 marks\nd-rw-rw-rw- h-        0 2000-01-01 01:08 students\n--rw-rw-rw- h-       35 2000-01-01 05:41 ada\n--rw-rw-rw- h-       34 2000-01-01 05:41 alan\n--rw-rw-rw- h-       35 2000-01-01 05:41 grace\n--rw-rw-rw- h-       10 2000-01-01 05:41 kate'],
  ['cat /db/school/students/nobody', 'cat: /db/school/students/nobody: not found'],
  ['cat /db/school/students/ada:age', 'cat: /db/school/students/ada:age: invalid argument'],
  ['cat /db/school/students/ada%2 /db/school/students/%00',
    'cat: /db/school/students/ada%2: invalid argument\ncat: /db/school/students/%00: invalid argument'],
  ['cat /db/school/students/ada/x /db/school/ctl/x /db/none /db/school/none /db/school/marks/ada',
    'cat: /db/school/students/ada/x: not found\ncat: /db/school/ctl/x: not found\ncat: /db/none: not found\ncat: /db/school/none: not found\ncat: /db/school/marks/ada: not found'],
  ['cat /db/school/students/%61da:grade /db/school/marks/20%2F2:mark', '11\n10'],
  ['mkdir /db/school/x; echo >/db/school; echo >/db/none', 'mkdir: /db/school/x: not allowed\nrc: /db/school: is a directory\nrc: /db/none: not found'],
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
  ['o open b /sd/0/2; o open c /sd/0/3; o open d /sd/0/4; o open e /sd/0/2; ls -1 /db',
    'echo: write error: too many open files\nctl\nschool/\nb/\nc/\nd/'],
  ['o close c; o open e /sd/0/3; cat /db/ctl',
    'open school /sd/0/school.hdb\nopen b /sd/0/2\nopen e /sd/0/3\nopen d /sd/0/4'],
  ['cat /db/e/t3/k /db/e/t3/k:n; cat /db/d/ctl', 'k=k\nn=' + DIGITS + '\n' + DIGITS + '\n' + OTHER_CTL.trimEnd()],
  ['mount \'#f\' /sd; forth </sd/0/seek.fs; echo', PLACES.map(n => '<' + OTHER_CTL.substr(n, 9) + '>').join('')],
  ['mount \'#h\' /mnt school; ls -1 /mnt; cat /mnt/students/ada:grade; ls -ldU /mnt; mount \'#h\' /mnt none; ls -1 /mnt; unmount /mnt',
    'ctl\nask\nmarks/\nstudents/\n11\nd-r--r--r-- h-        0 2000-01-01 01:08 /mnt\nls: /mnt: not found'],
  ['start hybase; start hybase 16; start hybase 0; start hybase x',
    'start: hybase: already exists\nstart: hybase: invalid argument\nstart: hybase: invalid argument\nstart: hybase: invalid argument'],
  ['cd /db/school/students; echo *; for(i in *) cat $i:surname; cd',
    'ada alan grace kate\nLovelace\nTuring\nHopper\n'],
];
const EDIT = '\u0101edit /db/school/students/ada\r' + '\u0100'.repeat(4) + '\x18';                 // (Read, and left: Ctrl-X)
const LAST = [
  ['cp /sd/0/school.hdb /ram/s; o close b; echo open b \'#fr/\'$task/s >/db/ctl; cat /db/b/students/ada:grade /db/ctl',
    '11\nopen school /sd/0/school.hdb\nopen b #fr/2/s\nopen e /sd/0/3\nopen d /sd/0/4'],
  ['o close school; o close b; o close d; o close e; ls -1 /db', 'ctl'],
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
  want[name + '/ask'] = '';                                 // (Nothing asked)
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
  // (Each changed too: a record made in each table and one removed, an index made, a table dropped: done, or an error)
  ['fn w {for(i in $*) {echo >/db/x/$i/zz; echo >/db/x/$i/7; rm /db/x/$i/zz; echo column $i zz:text >/db/x/ctl}}', null],
  ['fn v {w words sums deep; echo index words size >/db/x/ctl; echo drop sums >/db/x/ctl; tar c /db/x >/dev/null}', null],
  ['fn t {echo open x /sd/0/$1 >/db/ctl && {tar c /db/x >/dev/null; v; echo close x >/db/ctl}}', null],
  ['for(i in `{seq 1 ' + (DAMAGED - 1) + '}) t d$i >[2]/dev/null; echo close d0 >/db/ctl; ls -1 /db', 'ctl\ngood/'],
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

// Questions: 500 of every kind there is, and wrong ones, on ask; each answer, or its error, as the PC's tool gives it.  Forth
// asks: each line of /sd/0/questions written to ask, its answer added to /sd/0/answers, then a byte 1, the ior, a new line
const CODES = { 2: 'E_INVAL', 10: 'E_NAMETOOLONG', 11: 'E_TOOBIG', 32: 'E_NOENT' };                // (base/spec/errors.def's; an ior is -512 less it)
const ASKING = mixed(104, 60);
function questions(db, seed, n) {
  const { next, upTo, one, word, number } = dice(seed), out = [], tables = [...db.tables.values()], rows = {};
  for (const t of tables) rows[t.name] = [...db.records(t.name)].map(r => r.values);
  const text = v => typeof v === 'string' ? v : numref.show(v);
  const value = (t, i) => { const v = one(rows[t.name])[i]; return v === null || next() < 0.2 ? t.columns[i].kind ? text(number()) : word(6) : text(v); };
  const start = v => { const n = 1 + upTo(Math.min(4, v.length)); return v.slice(0, n); };
  const condition = t => {
    const i = upTo(t.columns.length), v = () => escapeName(value(t, i)).slice(0, 40).replace(/%.?$/, '');
    if (next() < 0.03) return one(['none=1', 'n', t.columns[i].name + '=a=b', t.columns[i].name + '=%zz', t.columns[i].name + '=x..1']);
    return t.columns[i].name + '=' + one([v, v, () => v() + '..', () => '..' + v(), () => v() + '..' + v(), () => t.columns[i].kind ? v() : escapeName(start(value(t, i))).replace(/%.?$/, '') + '*', () => '', () => '..'])();
  };
  const conditions = t => Array.from({ length: one([1, 1, 1, 2, 2, 3]) }, () => condition(t)).join(next() < 0.7 ? ',' : '/');
  const columns = t => ':' + one(['', () => t.columns[0].name, () => Array.from({ length: 1 + upTo(3) }, () => one(t.columns).name).join(','), () => next() < 0.1 ? 'none' : t.columns[1].name].map(f => typeof f === 'string' ? () => f : f))();
  const key = t => { const v = value(t, 0); return next() < 0.1 ? 'none/x' : escapeName(v); };
  while (out.length < n) {
    const t = one(tables), q = (next() < 0.02 ? 'none' : t.name) + one([
      () => '/' + conditions(t), () => '/' + conditions(t) + columns(t), () => '/' + conditions(t) + '/' + columns(t), () => '/' + conditions(t) + '/' + key(t),
      () => '/' + conditions(t) + '/' + key(t) + columns(t), () => '/' + key(t), () => '/' + key(t) + columns(t), () => '/' + columns(t), () => ''])();
    if (q.length <= 115) out.push(q);
  }
  return out;
}
const LIMITS = [                                            // (What the driver holds, which the PC's tool needn't)
  ['sums/' + 'n=,'.repeat(15) + 'n=:n', 0], ['sums/' + 'n=,'.repeat(16) + 'n=:n', 'E_TOOBIG'],   // (16 conditions; 17)
  ['words/word=' + 'a'.repeat(114), 0], ['words/word=' + 'a'.repeat(115), 'E_NAMETOOLONG'],   // (127 characters with its database's, q/; 128)
];
const QUESTIONS = [...questions(ASKING, 11, 500), ...LIMITS.map(l => l[0])];
const ASK_FS = ['lib hydra lib file', 'create qb 130 allot  create ab 700 allot',
  's" /db/q/ask" r/w open-file throw constant af', 's" /sd/0/questions" r/o open-file throw constant qf', 's" /sd/0/answers" w/o create-file throw constant of',
  ': say ( a u -- ) of write-file throw ;', ': mark ( ior -- ) 1 pad c! pad 1 say dup abs s>d <# #s rot sign #> say 10 pad c! pad 1 say ;',
  // (How much a read asks for goes round: 512, 1, 700, 60 ...)
  'variable size  create sizes 512 , 1 , 700 , 60 , 100 , 513 ,', ': many ( -- n ) size @ 1+ 6 mod dup size ! cells sizes + @ ;',
  ': answer ( -- ) begin ab many af read-file throw dup while ab swap say repeat drop ;',
  ': ask ( a u -- ) af write-file dup 0= if answer then mark ;',
  ': all ( -- ) begin qb 128 qf read-line throw while qb swap ask repeat drop ; all', 'of close-file throw bye'].map(l => l + '\n').join('');
const ASK_LINES = [
  ['start hybase; mount \'#h\' /db; echo open q /sd/0/q.hdb >/db/ctl; forth </sd/0/ask.fs', null],
  ['echo asked $status', 'asked'],
];
// The answers file taken apart, against the PC's
function answersWrong(db, asked, b, limits = LIMITS) {
  const f = [], got = b.toString('latin1').split(/\x01(-?\d+)\n/);
  asked.forEach((q, i) => {
    let want, code = (limits.find(l => l[0] === q) || [])[1] || 0;
    if (code) want = ''; else try { want = db.answer(q); } catch (e) { if (!e.code) throw e; want = ''; code = e.code; }
    const said = got[2 * i], ior = +got[2 * i + 1], is = ior ? CODES[-512 - ior] || 'ior ' + ior : 0;
    if (f.length < 12 && (said !== want || is !== code)) f.push(q + ': ' + JSON.stringify(said) + ' ' + is + ', not ' + JSON.stringify(want) + ' ' + code);
  });
  return f;
}

// What's in a tar of a database's folder, against db: whole
function tarWrong(name, db, bytes, f) {
  const want = wholeOf(name, db), got = {};
  for (const x of tarfile.read(bytes)) if (!x.dir) got[x.name] = x.bytes.toString('latin1');
  const w = Object.keys(want), g = Object.keys(got);
  if (w.length !== g.length) f.push(name + ': ' + g.length + ' files, not ' + w.length);
  w.forEach((k, i) => { if (f.length < 8 && g[i] !== k) f.push(name + ': file ' + i + ' is ' + g[i] + ', not ' + k); else if (f.length < 8 && got[k] !== want[k]) f.push(k + ': ' + JSON.stringify(got[k]) + ', not ' + JSON.stringify(want[k])); });
}

// Each language, by name and on ask: a value, many records' values a line at a time, a question that's wrong
const LANG_FILES = {
  'ask.bas': ['10 OPEN "/db/school/ask" FOR BINARY AS #1', '20 q$ = "students/ada:surname": GOSUB 100', '30 q$ = "students/grade=11..:name,grade": GOSUB 100',
    '40 q$ = "students/grade=99": GOSUB 100', '50 CLOSE #1: OPEN "/db/school/students/grade=11:name" FOR INPUT AS #1', '60 DO UNTIL EOF(1): LINE INPUT #1, a$: PRINT "by name "; a$: LOOP: SYSTEM',
    '100 PRINT #1, q$: PRINT q$: DO UNTIL EOF(1): LINE INPUT #1, a$: PRINT "  "; a$: LOOP: RETURN', 'RUN'],
  'ask.hl': ['(def {f} (open "/db/school/ask" :update))', '(def {rows} (fn {} {do =(l (read-line f)) (if l (do (print " " l) (rows)) NIL)}))', '(def {ask} (fn {q} {do (write-to f q) (print q) (rows)}))',
    '(ask "students/ada:surname")', '(ask "students/grade=11..:name,grade")', '(ask "students/grade=99")', '(print (try (ask "students/none") "refused"))',
    '(each (fn {l} {print "by name" l}) (read-lines "/db/school/students/grade=11:name"))'],
  'ask.fs': ['lib file', 's" /db/school/ask" r/w open-file throw constant f', ': rows ( fid -- ) >r begin pad 80 r@ read-line throw while pad swap ."   " type cr repeat drop r> drop ;',
    ': ask ( a u -- ) 2dup f write-file throw type cr f rows ;', 's" students/ada:surname" ask', 's" students/grade=11..:name,grade" ask', 's" students/grade=99" ask',
    's" /db/school/students/grade=11:name" r/o open-file throw rows bye'],
};
const ASKED = 'students/ada:surname\n  Lovelace\nstudents/grade=11..:name,grade\n  ada\t11\n  grace\t11\n  alan\t12\nstudents/grade=99\n';
const S = '/db/school/students/';
const NAME_LINES = [
  ['start hybase; mount \'#h\' /db; echo open school /sd/0/school.hdb >/db/ctl', null],
  ['ls -1 ' + S + 'grade=11..', 'ada\ngrace\nalan'],
  ['ls -l1 ' + S + 'grade=11', '--rw-rw-rw- h-       35 2000-01-01 05:41 ada\n--rw-rw-rw- h-       35 2000-01-01 05:41 grace'],
  ['ls -ldU ' + S + 'grade=11 ' + S + 'grade=11: ' + S + 'grade=11/ada',
    'd-rw-rw-rw- h-        0 2000-01-01 01:08 ' + S + 'grade=11\n--r--r--r-- h-       32 2000-01-01 01:08 ' + S + 'grade=11:\n--rw-rw-rw- h-       35 2000-01-01 05:41 ' + S + 'grade=11/ada'],
  ['ls -1 ' + S + 'grade=99; echo $status', ''],
  ['ls -1 ' + S + 'grade=11../surname=L*', 'ada'],
  ['cat ' + S + 'grade=11../ada ' + S + 'grade=11../ada:grade', 'name=ada\nsurname=Lovelace\ngrade=11\n11'],
  ['cat ' + S + 'grade=12/ada', 'cat: ' + S + 'grade=12/ada: not found'],
  ['cat ' + S + ': ' + S + 'grade=..11:name', 'ada\tLovelace\t11\nalan\tTuring\t12\ngrace\tHopper\t11\nkate\t\t\nada\ngrace'],
  ['ls -1 ' + S + 'age=1; ls -1 ' + S + 'grade=eleven', 'ls: ' + S + 'age=1: invalid argument\nls: ' + S + 'grade=eleven: invalid argument'],
  ['bind ' + S + 'grade=11 /mnt; ls -1 /mnt; cat /mnt/grace:surname; cd /mnt; cat ada; cd /', 'ada\ngrace\nHopper\nname=ada\nsurname=Lovelace\ngrade=11'],
  ['bind ' + S + 'grade=11 /mnt; cd /mnt; tar cf /ram/v.tar ada grace; cd /; tar tf /ram/v.tar', 'ada\ngrace'],
];
const LANG_LINES = [
  ['start hybase; mount \'#h\' /db; echo open school /sd/0/school.hdb >/db/ctl', null],
  ['basic </sd/0/ask.bas', ASKED + 'by name ada\nby name grace'],
  ['hylang /sd/0/ask.hl', ASKED + 'refused\nby name ada\nby name grace'],
  ['forth </sd/0/ask.fs', ASKED + '  ada\n  grace'],
];

// 5,000 records of some 50 bytes, for the plan's budgets (section 13): 100 values asked for, each in another leaf than the last, on
// ask and by name; and the table read through
const MANY = 5000;
const EDGES = [0, 1, 9, 10, 63, 64, 65, 99, 100, 101, 127, 128, 255, 256, 999, 1000, 1001, 9999, 10000, 10010, 32767, 32768, 60000, 65535, 65536, 65537, 16777216,
  '99999999999999999999', '0.5', '1.50'].flatMap(n => +n ? [n, '-' + n] : [n]);
function many() {
  const db = Database.create({ now: () => 0x7000 }), rows = [];
  for (const l of ['table people id:number name:text town:text grade:number', 'index people grade']) db.command(l);
  for (let i = 0; i < MANY; i++) rows.push([i, 'person-' + (i * 7919 % MANY), 'a town called ' + (i * 31 % 97), i * 37 % 101].join('\t'));
  db.load('people', rows.join('\n') + '\n');
  db.command('table edges n:number');                          // (Where a number's bytes, or its digits, are one more)
  db.load('edges', EDGES.join('\n') + '\n');
  db.save();
  return db;
}
const FAR_KEYS = Array.from({ length: 100 }, (_, i) => (i * 1777 + 40) % MANY);
const fours = (name, line) => [0, 1, 2, 3].map(n => ': ' + name + n + '\n' + FAR_KEYS.slice(n * 25, n * 25 + 25).map(line).join('\n') + ' ;');
const MANY_FS = ['lib hydra lib file', 's" /db/m/ask" r/w open-file throw constant af', 'create ab 512 allot',
  ': ask ( a u -- ) af write-file throw ab 100 af read-file throw drop ;',
  ': name ( a u -- ) r/o open-file throw >r ab 100 r@ read-file throw drop r> close-file throw ;',
  ': through ( a u -- ) r/o open-file throw >r begin ab 512 r@ read-file throw 0= until r> close-file throw ;',
  ...fours('a', k => 's" people/' + k + ':name" ask'), ...fours('n', k => 's" /db/m/people/' + (k + 900) % MANY + ':name" name'),   // (Other leaves)
 
  ': ticks ( xt -- ) sys-ticks >r execute sys-ticks r> - ." ticks " . cr ;',
  ': asks a0 a1 a2 a3 ; \' asks ticks', ': names n0 n1 n2 n3 ; \' names ticks',
  ': all s" /db/m/people/:" through ; \' all ticks', ': some s" /db/m/people/grade=90..:name,grade" through ; \' some ticks', 'bye'].map(l => l + '\n').join('');
const MANY_LINES = [
  ['start hybase; mount \'#h\' /db; echo open m /sd/0/m >/db/ctl; forth </sd/0/many.fs', null],
  ['cat /db/m/people/: >/sd/0/all; cat /db/m/people/grade=90..:id,grade >/sd/0/some; echo $status', ''],
  ['cat /db/m/edges/: >/sd/0/edges; echo $status', ''],
  ['cat /db/m/people/town=none/: >/sd/0/none; echo $status; wc -l /sd/0/none', '\n      0 /sd/0/none'],
];
// Two asks open, their answers read by turns, 100 bytes of each at a time, and the first's start read again halfway; as another
// program's search goes through all the table for nothing, a page here and a page there: the worst wait of a value by its name
const TURNS = ['people/grade=90..:id,grade', 'people/town=a%20town%20called%209*:name'];
const TWO_FS = ['lib hydra lib file', 's" /db/m/ask" 2dup r/w open-file throw constant a r/w open-file throw constant b', 'create ab 512 allot  variable worst',
  's" /sd/0/a" w/o create-file throw constant fa  s" /sd/0/b" w/o create-file throw constant fb',
  ': piece ( from to -- n ) >r ab 100 rot read-file throw ab over r> write-file throw ;',
  ...TURNS.map((q, i) => 's" ' + q + '" ' + 'ab'[i] + ' write-file throw'),
  ': turns ( n -- ) 0 do a fa piece b fb piece or 0= if leave then loop ;', '0. a reposition-file throw  10 turns  a file-position throw', '0. a reposition-file throw  ab 20 a read-file throw ab swap type',
  'a reposition-file throw', '1000 turns  fa close-file throw  fb close-file throw',
  ': one s" /db/m/people/77:name" r/o open-file throw >r ab 100 r@ read-file throw drop r> close-file throw ;',
  ': waits 0 worst ! 40 0 do sys-ticks one sys-ticks swap - worst @ max worst ! loop ." worst " worst @ . cr ; waits', 'bye'].map(l => l + '\n').join('');
const TWO_LINES = [
  ['start hybase; mount \'#h\' /db; echo open m /sd/0/m >/db/ctl', null],
  ['while (test ! -f /ram/stop) {cat /db/m/people/town=none/: >/ram/none} &', null],
  ['forth </sd/0/two.fs; echo >/ram/stop; wait; echo done $status', null],
];
const MANY_MOST = [['100 values on ask', 1500, 5000], ['100 values by name', 2000, 6000], ['5,000 records read through', 10000, 40000]];   // (ms: a 2.0A's, a 1.8's)

// 5,000 records read, in a file /sd/0/FILE (z/...: a compressed one), in times those budgets
const manyLines = file => MANY_LINES.map(([l, e]) => [l.replace('/sd/0/m ', '/sd/0/' + file + ' '), e]);
const manyTest = (name, card, file, times, what) => ({
  name, what: 'HyBase: 5,000 records' + what,
  init: 't_rc', cycles: 2000e6,
  get machine() { const db = this.db = many(); this.card = cardOf(0, card, { ...(file !== 'm' && { z: null }), [file]: db.file(), 'many.fs': Buffer.from(MANY_FS) }); return { sd: [this.card], input: typed(manyLines(file)) }; },
  get expect() { return expected(manyLines(file)).slice(1); },
  check(m, out) {
    const f = [], ticks = [...out.matchAll(/^ticks (\d+)/gm)].map(x => +x[1]);
    MANY_MOST.forEach(([what, ...ms], i) => { const most = times * ms[clockOf(m) === 2 ? 0 : 1]; if (!(ticks[i] * TICK <= most)) f.push(what + ': ' + ticks[i] * TICK + ' ms, more than ' + most); });
    this.notes = ['in ms: ' + ticks.map(t => t * TICK).join(', ')];
    this.card.save();
    const v = new hydrafs.Volume(this.card.file);
    for (const [n, q] of [['all', 'people/:'], ['some', 'people/grade=90..:id,grade'], ['edges', 'edges/:']]) if (v.read(v.walk(n)).toString('latin1') !== this.db.answer(q)) f.push(q + ' isn\'t what it should be');
    return f;
  },
});

module.exports = {
  manyTest, cardOf, school, many, MANY, TICK, ASK_FS, answersWrong, tarWrong, shown,
  tests: [
    manyTest('hybase-many', 'hybase5', 'm', 1, ', and the plan\'s budgets (docs/design/plans/HYBASE.md, section 13): values on ask and by name, the table read through; what comes, as the PC\'s tool gives it'),
    {
      name: 'hybase-turns', what: 'HyBase: two asks open and read by turns, one read again from its start, as another program searches all of a table for nothing; and how long a value waits for that',
      init: 't_rc', cycles: 2000e6,
      get machine() { const db = this.db = many(); this.card = cardOf(0, 'hybase7', { m: db.file(), 'two.fs': Buffer.from(TWO_FS) }); return { sd: [this.card], input: typed(TWO_LINES) }; },
      expect: ['\ndone\n'],
      check(m, out) {
        const f = [], worst = +(/^worst (\d+)/m.exec(out) || [])[1] * TICK, most = clockOf(m) === 2 ? 200 : 700;
        this.notes = ['the worst wait: ' + worst + ' ms'];
        if (!(worst <= most)) f.push('a value waited ' + worst + ' ms, more than ' + most);
        this.card.save();
        const v = new hydrafs.Volume(this.card.file);
        TURNS.forEach((q, i) => { const got = v.read(v.walk('ab'[i])).toString('latin1'), want = this.db.answer(q); if (got !== want) f.push(q + ': ' + got.length + ' bytes, not the ' + want.length + ' they should be'); });
        if (!out.replace(/\r/g, '').includes(this.db.answer(TURNS[0]).slice(0, 20))) f.push('its start read again isn\'t its start');
        return f;
      },
    },
    {
      name: 'hybase-names', what: 'HyBase: names that are questions, as folders and files: ls, cat, a folder in a folder, a view bound, a tar of one, and wrong ones',
      init: 't_rc', cycles: 600e6,
      get machine() { return { sd: [cardOf(0, 'hybase8', { 'school.hdb': DB.file() })], input: typed(NAME_LINES) }; },
      get expect() { return expected(NAME_LINES); },
    },
    {
      name: 'hybase-langs', what: 'HyBase in HyBASIC, hylang and HyForth: questions on ask, and by a file\'s name',
      init: 't_rc', cycles: 600e6,
      get machine() { return { sd: [cardOf(0, 'hybase6', { 'school.hdb': DB.file(), ...Object.fromEntries(Object.entries(LANG_FILES).map(([n, l]) => [n, Buffer.from(l.join('\n') + '\n')])) })], input: typed(LANG_LINES) }; },
      get expect() { return expected(LANG_LINES); },
    },
    {
      name: 'hybase-ask', what: 'HyBase: 500 random questions on ask (conditions, ranges, starts, indexes, keys, values, and wrong ones), each answered, or refused, as the PC\'s tool does',
      init: 't_rc', cycles: 3000e6,
      get machine() { this.card = cardOf(0, 'hybase4', { 'q.hdb': ASKING.file(), 'ask.fs': Buffer.from(ASK_FS), questions: Buffer.from(QUESTIONS.join('\n') + '\n', 'latin1') }); return { sd: [this.card], input: typed(ASK_LINES) }; },
      get expect() { return expected(ASK_LINES).slice(1); },
      check() { this.card.save(); const v = new hydrafs.Volume(this.card.file); return answersWrong(ASKING, QUESTIONS, v.read(v.walk('answers'))); },
    },
    {
      name: 'hybase', what: 'HyBase (start hybase, #h): a database made on the PC opened, its tables listed, records and values read by name (cat, ls -l, edit, HyForth, at any place in a long one), and what\'s refused; its namespace is its own (the shell\'s /sd is another\'s)',
      init: 't_rc', cycles: 200e6,
      get machine() { return { sd: [cardOf(0, 'hybase0', { 'school.hdb': DB.file(), text: Buffer.from('Not a database\n'.repeat(99)), short: DB.file().subarray(0, DB.file().length - 512), 'seek.fs': Buffer.from(SEEK_FS), 2: other(2), 3: other(3), 4: other(4) })], input: typed(FIRST) + EDIT + typed(LAST) }; },
      get expect() { return [...expected(FIRST), ...expected(LAST), 'surname=Lovelace', '3 lines']; },
    },
    {
      name: 'hybase-whole', what: 'HyBase: databases on a card, /sram and the ROM disk read whole, as the PC\'s tool reads them, by tar: two at a time, with a copy from the card going on',
      init: 't_rc', cycles: 3000e6,
      // (Without its longest file, which isn't used here: there's no room for both)
      romDisk: files => [...files.filter(f => !/doc\/api\.md$/.test(f.path)), { path: 'rom.hdb', data: MIXED[2].db.file() }],
      get machine() { this.card = cardOf(0, 'hybase1', { 'card.hdb': MIXED[0].db.file(), 'sram.hdb': MIXED[1].db.file() }); return { sd: [this.card], input: typed(WHOLE) }; },
      get expect() { return expected(WHOLE); },
      check() {
        const f = [];
        this.card.save();
        const v = new hydrafs.Volume(this.card.file);
        for (const { name, db } of MIXED) tarWrong(name, db, v.read(v.walk(name + '.tar')), f);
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
