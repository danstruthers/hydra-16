// ****************************************************************************
// hybase-write.js - the tests of HyBase's changes (modules/hybase/change.s, write.s; docs/design/plans/HYBASE.md, step 4): what's
// written on the Hydra, against the same done by the PC's tool (pc/hybase.js) (../tests.js: the index)
'use strict';
const { Database, escapeName } = require('../../pc/hybase.js');
const { cardOf, school, many, MANY, TICK } = require('./hybase.js');
const { dice } = require('../hybase.js');
const numref = require('../ref/numref.js');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { typed, expected, clockOf } = require('../lib/common.js');

// The database in file name of a card, against db: the same dump, and sound.  versions: those too
function sameAs(card, name, db, f) {
  card.save();
  const v = new hydrafs.Volume(card.file), b = v.read(v.walk(name)), c = Database.check(b);
  if (c.problems.length || c.notes.length) f.push(name + ': ' + [...c.problems, ...c.notes].slice(0, 6).join('; '));
  let is; try { is = Database.open(b); } catch (e) { f.push(name + ': ' + e.message); return f; }
  const rows = d => [...d.design(), ...[...d.tables.values()].flatMap(t => ['', ...(t.columns.some(c => c.name === '#') ? ['#'] : [])].flatMap(c => d.answer(t.name + '/:' + c).split('\n').map(l => t.name + ': ' + l)))], got = rows(is), want = rows(db);
  const i = want.findIndex((l, i) => l !== got[i]);
  if (i >= 0 || got.length !== want.length) f.push(name + ': ' + got.length + ' lines, not ' + want.length + '; line ' + i + ' is ' + JSON.stringify(got[i]) + ', not ' + JSON.stringify(want[i]));
  else for (const t of db.tables.keys()) {
    const versions = d => [...d.records(t)].map(r => r.version), a = versions(is), w = versions(db), i = w.findIndex((n, i) => n !== a[i]);
    if (i >= 0) f.push(name + ': ' + t + '\'s record ' + i + ' has the version ' + a[i] + ', not ' + w[i]);
  }
  return f;
}

// The shell, its tools and the languages: [the line, what it says]; and the same done to the PC's tool's database (written)
const FILES = {
  two: 'x\t1\ny\t2\n', one: 'x\t1', 'cop.txt': 'surname=Edited\ngrade=5\n',
  ctl: 'table a k:text v:number\n\n  table b k:number\r\nindex a v\ntable a z:text\ntable c k:text\n',
  'w.bas': '10 OPEN "/db/s/students/basil" FOR OUTPUT AS #1\n20 PRINT #1, "surname=Hume": PRINT #1, "grade=12": CLOSE #1\n30 OPEN "/db/s/students/basil:grade" FOR OUTPUT AS #1: PRINT #1, "13": CLOSE #1\nRUN\nSYSTEM\n',
  'w.hl': '(write-file "/db/s/students/hyla" "surname=Ang\\ngrade=8\\n")\n(def {f} (open "/db/s/students/hyla" :append))\n(write-to f "grade=9")\n(close f)\n(print (try (write-file "/db/s/students/hyla" "age=1\\n") "refused"))\n',
  // A record made, renamed; a ctl's errors, each its line's; two fds on one record, each with a column of its own, and what's read
  // meanwhile; a table not dropped meanwhile; four drafts at once, and one more; a record too long, known at its close
  'w.fs': ['lib file', ': w w/o create-file throw ;', ': o w/o open-file throw ;', ': wr write-line . ;', ': c close-file . ;',
    's" /db/s/students/fort" w constant f  s" surname=Moore" f wr  f c', 's" /db/s/students/fort" s" /db/s/students/forth" rename-file .',
    's" /db/s/ctl" o constant k  s" index students x" k wr  s" index students surname" k wr',
    's" /db/s/students/two" w c  s" /db/s/students/two" w constant a  s" /db/s/students/two" o constant b', 's" surname=Both" a wr  s" grade=2" b wr  s" /db/s/students/two" r/o open-file . drop',
    'a c  b c  k c', 's" /db/s/students/n1" w  s" drop students" s" /db/s/ctl" o wr', 's" /db/s/students/n2" w  s" /db/s/students/n3" w',
    's" /db/s/students/n4" w/o create-file . drop', 'c c c', 's" /db/s/students/n1" delete-file .  s" /db/s/students/n2" delete-file .',
    'bye', ''].join('\n'),
};
const E = 'echo: write error: ', INVAL = E + 'invalid argument';
const WRITE_LINES = [
  ['start hybase; mount \'#h\' /db; echo open s /sd/0/s.hdb >/db/ctl; cd /db/s/students; ls -l1; ls -ldU /db/s /db/s/ctl',
    '--rw-rw-rw- h-       35 2000-01-01 05:41 ada\n--rw-rw-rw- h-       34 2000-01-01 05:41 alan\n--rw-rw-rw- h-       35 2000-01-01 05:41 grace\n--rw-rw-rw- h-       10 2000-01-01 05:41 kate\n' +
    'd-r--r--r-- h-        0 2000-01-01 01:08 /db/s\n--rw-rw-rw- h-      119 2000-01-01 01:08 /db/s/ctl'],
  // A record's columns: some of them (>>), or all there'll be (>); its values; what's wrong changes nothing
  ['echo grade=13 >>ada; cat ada:; echo surname=Byron >ada; cat ada:; echo 7.5 >ada:grade; cat ada:', 'ada\tLovelace\t13\nada\tByron\t\nada\tByron\t7.5'],
  ['echo age=5 >ada; echo grade=x >ada; echo name=bob >ada; echo grade >ada; cat ada:', [INVAL, INVAL, INVAL, INVAL, 'ada\tByron\t7.5'].join('\n')],
  ['cat /sd/0/two >ada:surname,grade; cat ada:; cat /sd/0/one >ada:surname,grade; cat ada:; ls -1 grade=..11', 'cat: write error: invalid argument\nada\tByron\t7.5\nada\tx\t1\nada\ngrace'],
  ['echo >new; cat new; echo -n grade=7 >new; cat new; echo grade=8 >new:grade; cat new:; echo 1 2 >new:', 'name=new\nname=new\ngrade=7\n' + INVAL + '\nnew\t\t7\n' + INVAL],
  ['cat none; echo x >>none:grade; echo x >none:grade; ls -1 none', 'cat: none: not found\n' + INVAL + '\n' + INVAL + '\nls: none: not found'],
  // Made, renamed (what's there by its new name is gone first), removed
  ['cp /sd/0/cop.txt cop; cp cop /ram/c; mv cop kate; ls -1; cat kate', 'ada\nalan\ngrace\nkate\nnew\nname=kate\nsurname=Edited\ngrade=5'],
  ['mv kate a:b; mv kate a%2Fb; ls -1; cat a%2Fb:; mv a%2Fb kate', 'mv: kate: invalid argument\na%2Fb\nada\nalan\ngrace\nnew\na/b\tEdited\t5'],
  ['mv ada 01234567890123456789012345678901; cp ada eve; ls -1; rm new nobody; touch rosa', 'mv: 01234567890123456789012345678901: name too long\ncp: eve: invalid argument\nada\nalan\ngrace\nkate\nnew\nrm: nobody: not found'],
  ['echo grade=5 >grade=5/ada; echo grade=5 >grade=5/nova; ls -1 grade=5; rm grade=5/nova; rm grade=5; mkdir x; rmdir grade=5',
    'rc: grade=5/ada: already exists\nkate\nnova\nrm: grade=5: not allowed\nmkdir: x: not allowed\nrmdir: grade=5: not allowed'],
  ['echo x >grade=5:name; echo x=1 >/db/s/nothing; rm /db/s/ask /db/s /db/ctl ada:grade; cat ada:', 'rc: grade=5:name: not allowed\nrc: /db/s/nothing: not found\nrm: /db/s/ask: not allowed\nrm: /db/s: not allowed\nrm: /db/ctl: not allowed\nrm: ada:grade: not allowed\nada\tx\t1'],
  // Tables, columns and indexes: a command a line, each done as it's read
  ['cd /db/s; for(c in \'index none grade\' bogus \'drop marks x y\' \'drop marks student\' \'table 9 a:text\') echo $c >ctl', [E + 'not found', INVAL, INVAL, E + 'not found', INVAL].join('\n')],
  ['for(c in \'table ask a:text\' \'table z a:int\' \'table z\' \'index marks id\' \'column marks id:text\') echo $c >ctl', [INVAL, INVAL, INVAL, E + 'already exists', E + 'already exists'].join('\n')],
  ['cat /sd/0/ctl >ctl; tail -4 ctl; echo k=x >a/x; ls -1 a; echo column a more:text >ctl; echo more=y >>a/x; cat a/x', 'cat: write error: already exists\ntable b k:number\ntable marks id:number student:text mark:number\ntable students name:text surname:text grade:number\nindex students grade\nx\nk=x\nmore=y'],
  // A table to a tar, and back
  ['tar cf /ram/t marks; echo drop marks >ctl; ls -1', 'ctl\nask\na/\nb/\nstudents/'],
  ['echo table marks id:number student:text mark:number >ctl; tar xf /ram/t; cat marks/:; echo drop b >ctl', '-3\tgrace\t1/3\n1\tada\t9.5\n2\talan\t8\n10\tada\t10'],
  ['basic </sd/0/w.bas; hylang /sd/0/w.hl; cat students/grade=9..:', 'refused\nhyla\tAng\t9\ngrace\tHopper\t11\nalan\tTuring\t12\nbasil\tHume\t13'],
  ['forth </sd/0/w.fs; echo; cat students/surname=..:name,surname,grade; cd /', '0 0 0 -514 0 0 0 0 0 0 0 0 -519 -551 0 0 0 0 0 \nhyla\tAng\t9\ntwo\tBoth\t2\nkate\tEdited\t5\ngrace\tHopper\t11\nbasil\tHume\t13\nforth\tMoore\t\nalan\tTuring\t12\nada\tx\t1'],
  // A database made here: its first table, and a record
  ['for(c in \'make m /sd/0/s.hdb\' \'make s /sd/0/m.hdb\' \'make m /sd/0/no/m\' \'make m\') echo $c >/db/ctl; ls -1 /sd/0/m.hdb', E + 'already exists\n' + E + 'already exists\n' + E + 'not found\n' + INVAL + '\nls: /sd/0/m.hdb: not found'],
  ['echo make m /sd/0/m.hdb >/db/ctl; ls -l1 /sd/0/m.hdb', '--rw-rw-rw- f0     1024 2000-01-01 00:00 /sd/0/m.hdb'],
  ['echo table t k:text n:number >/db/m/ctl; echo n=1/3 >/db/m/t/k; cat /db/m/t/:', 'k\t1/3'],
  // One on the ROM disk isn't changed; one closed and opened again is as it was left
  ['echo open r /rom/rom.hdb >/db/ctl; ls -l1 /db/r/marks/1; echo mark=1 >/db/r/marks/1; rm /db/r/marks/1; echo >/db/r/ctl', '--r--r--r-- h-       26 2000-01-01 05:41 /db/r/marks/1\nrc: /db/r/marks/1: read-only\nrm: /db/r/marks/1: read-only\nrc: /db/r/ctl: read-only'],
  ['cat /db/s/students/: >/ram/a; echo close s >/db/ctl; echo open s /sd/0/s.hdb >/db/ctl', null],
  ['cat /db/s/students/: >/ram/b; cmp /ram/a /ram/b; echo same $status', 'same'],
];
function written() {
  const db = school(), put = (k, v, keep = true) => db.put('students', k, v, keep), n = numref.parse;
  put('ada', { grade: n('13') }); put('ada', { surname: 'Byron' }, false); put('ada', { grade: n('7.5') }); put('ada', { surname: 'x', grade: n('1') });
  db.remove('students', 'kate'); put('cop', { surname: 'Edited', grade: n('5') });
  for (const [a, b] of [['cop', 'kate'], ['kate', 'a/b'], ['a/b', 'kate']]) db.rename('students', a, b);
  put('basil', { surname: 'Hume', grade: n('12') }); put('basil', { grade: n('13') });
  put('hyla', { surname: 'Ang', grade: n('8') }); put('hyla', { grade: n('9') });
  put('forth', { surname: 'Moore' }); put('forth', {});
  put('two', {}); put('two', { surname: 'Both' }, false); put('two', { grade: n('2') }); put('n3', {}); put('rosa', {});
  for (const l of ['table a k:text v:number', 'index a v', 'column a more:text', 'index students surname']) db.command(l);
  db.put('a', 'x', {}); db.put('a', 'x', { more: 'y' }, true);
  return db;
}

// Random changes: the PC's tool's database after n of them, and the lines that tell the Hydra's to do the same (CHANGE_FS), a
// letter and a name or a line: o opens a file that's there, n makes it (CREATE); w writes a line to it; x closes it.  d removes,
// m T renames what t N named; c is a command to the database's ctl.  want: each change's error (0: none)
function randomly(seed, n) {
  const { next, upTo, one, word, number } = dice(seed), db = Database.create({ now: () => 0x5000 }), lines = [], want = [], acts = [];
  const kinds = ['text', 'number'], names = ['people', 'readings'];
  for (const l of ['table people name:text grade:number town:text note:text', 'index people grade', 'index people town', 'table readings at:number value:number what:text', 'index readings value']) db.command(l);
  const start = db.save() || db.file(), T = t => db.tables.get(t), has = t => [...db.records(t)];
  const text = v => v === null ? '' : typeof v === 'string' ? v.split('\\').join('\\\\').split('\n').join('\\n').split('\t').join('\\t') : numref.show(v);
  const plain = v => typeof v === 'string' ? v : numref.show(v), name = v => escapeName(plain(v));
  const does = work => { try { work(); return 0; } catch (e) { if (!e.code) throw e; return e.code; } };
  const put = (...l) => lines.push(...l), act = work => { acts.push(work); want.push(does(() => work(db))); };
  while (want.length < n) {
    // More put in than taken out, then the other way about, so that pages are split and joined
    const t = one(names), cols = T(t).columns, rows = has(t), growing = want.length % 1000 < 650, what = next();
    const some = (kind, most) => kind ? number() : word(most), value = i => next() < 0.15 ? null : some(cols[i].kind, i === 3 && next() < 0.3 ? 100 : next() < 0.02 ? 70 : 10);
    const key = rows.length && next() < (growing ? 0.3 : 0.95) ? one(rows).values[0] : next() < 0.03 && !cols[0].kind ? 'k'.repeat(62 + upTo(3)) : some(cols[0].kind, 8), at = t + '/' + name(key);
    if (at.length > 110) continue;
    if (what < (growing ? 0.8 : 0.25)) {
      const make = next() < 0.7, given = {}, is = cols.map((_, i) => i).filter(i => i && next() < 0.7), as = next() < 0.4;
      for (const i of is) given[cols[i].name] = value(i);
      if (as) {                                             // Its values: AT:COLUMN,...
        if (!is.length || (at + ':' + is.map(i => cols[i].name)).length > 110) continue;
        const l = is.map(i => text(given[cols[i].name])).join('\t');
        put((make ? 'n ' : 'o ') + at + ':' + is.map(i => cols[i].name), 'w ' + (next() < 0.5 ? l.replace(/\t+$/, '') : l), 'x');
      } else put((make ? 'n ' : 'o ') + at, ...is.map(i => 'w ' + cols[i].name + '=' + text(given[cols[i].name])), 'x');
      act(d => { if (!make && !d.get(t, key)) throw { code: 'E_NOENT' }; if (make || is.length) d.put(t, key, given, as || !make); });
    } else if (what < 0.86) { put('d ' + at); act(d => d.remove(t, key));
    } else if (what < 0.95) {
      const to = some(cols[0].kind, 8);
      if (name(to).length > 31) continue;
      put('t ' + at, 'm ' + t + '/' + name(to)); act(d => d.rename(t, key, to));
    } else if (what < 0.98) {
      const c = one(cols), l = (next() < 0.9 ? c.index ? 'drop ' : 'index ' : one(['drop ', 'index '])) + t + ' ' + c.name;
      put('c ' + l); act(d => d.command(l));
    } else if (cols.length < 9) { const l = 'column ' + t + ' ' + (next() < 0.9 ? 'more' + cols.length : cols[1].name) + ':' + one(kinds); put('c ' + l); act(d => d.command(l));
    } else {                                                // A line that's wrong: nothing changes
      const [l, e] = one([['nothing=1', 'E_INVAL'], [cols[1].name + '=eleven', 'E_INVAL'], ['nonsense', 'E_INVAL'], [cols[0].name + '=99999', 'E_INVAL'], ['note=\\x', 'E_INVAL']]);
      put('n ' + at, 'w ' + l, 'x'); act(d => { d.fitKey(key); throw { code: e }; });
    }
  }
  return { start, db, lines, want, acts, does };
}
// (Each change's ior on a line of /sd/0/iors; and how long they took, in ticks)
const CHANGE_FS = ['lib hydra lib file', 'create lb 900 allot  create nb 130 allot  create tb 130 allot',
  'variable tn  variable nn  0 value f  0 value e', 's" /sd/0/changes" r/o open-file throw constant lf',
  's" /sd/0/iors" w/o create-file throw constant rf', 's" /db/w/ctl" r/w open-file throw constant cf',
  ': path ( a u -- a u ) s" /db/w/" nb swap move  dup 6 + nn !  nb 6 + swap move  nb nn @ ;',
  ': note ( ior -- ) e 0= if to e else drop then ;',
  ': done ( -- ) e dup abs s>d <# 10 hold #s rot sign #> rf write-file throw 0 to e ;',
  ': opened ( fid ior -- ) dup note if drop 0 then to f ;',
  ': ended ( a u -- a u ) 2dup + 10 swap c! 1+ ;', ': line ( a u -- ) ended f if f write-file note else 2drop then ;',
  ': closes ( a u -- ) 2drop f if f close-file note then done ;',
  ': one ( a u -- ) over c@ >r 2 - swap 2 + swap r> case', '  [char] o of path r/w open-file opened endof',
  '  [char] n of path w/o create-file opened endof', '  [char] w of line endof', '  [char] x of closes endof',
  '  [char] d of path delete-file note done endof', '  [char] c of ended cf write-file note done endof',
  '  [char] t of path dup tn ! tb swap move endof', '  [char] m of path tb tn @ 2swap rename-file note done endof',
  '  >r 2drop r> endcase ;', ': all begin lb 890 lf read-line throw while lb swap one repeat drop ;',
  'all bye'].map(l => l + '\n').join('');
const CODES = { 1: 'E_PERM', 2: 'E_INVAL', 7: 'E_BUSY', 10: 'E_NAMETOOLONG', 11: 'E_TOOBIG', 32: 'E_NOENT', 33: 'E_EXIST', 36: 'E_NOTEMPTY', 40: 'E_NOSPC', 41: 'E_ROFS', 42: 'E_IO', 48: 'E_MEDIA' };   // (base/spec/errors.def's; an ior is -512 less it)
// The iors a card has, against want
function iors(card) {
  card.save();
  const v = new hydrafs.Volume(card.file);
  return v.read(v.walk('iors')).toString('latin1').split('\n').filter(l => l).map(l => +l ? CODES[-512 - l] || 'ior ' + l : 0);
}
// What each change should say, done to db but for those that got the error skip.  One that's wrong in two ways (its column was in a
// change that wasn't done, and its record isn't there) can say either
const after = (got, skip, r, db) => got.map((e, i) => { if (e === skip) return e; const w = r.does(() => r.acts[i](db)); return w && e ? e : w; });
function iorsWrong(card, r, f, got = iors(card)) {
  const i = r.want.findIndex((w, i) => w !== got[i]);
  if (i >= 0) { let n = -1, at = 0; for (; at < r.lines.length; at++) if (/^[xdmc]/.test(r.lines[at]) && ++n === i) break; let from = at; while (from && !/^[xdmc]/.test(r.lines[from - 1])) from--; f.push('change ' + i + ' of ' + got.length + ' gives ' + got[i] + ', not ' + r.want[i] + ': ' + JSON.stringify(r.lines.slice(from, at + 1))); }
  return f;
}
const CHANGE_LINES = (banks, file) => [
  ['start hybase' + banks + '; mount \'#h\' /db; echo open w /sd/0/' + file + ' >/db/ctl; forth </sd/0/change.fs', null],
  ['echo changed $status', 'changed'],
];
// (also: another suite's name, and random changes; file: a compressed one, z/...)
const randomTest = (n, seed, changes, banks, cycles, { file = 'w.hdb', ...also } = {}) => ({
  name: also.name || 'hybase-changes' + n, what: 'HyBase: ' + changes + ' random changes' + (also.what || '') + ', each saved, made on the Hydra and by the PC\'s tool: the same errors, records and versions, and the file sound' + banks.replace(/ (.*)/, ' (a cache of $1 bank)'),
  init: 't_rc', cycles: cycles,
  get machine() { const r = this.r = (also.random || randomly)(seed, changes); this.card = cardOf(0, 'hybasew' + n, { ...(file[1] === '/' && { z: null }), [file]: r.start, changes: Buffer.from(r.lines.map(l => l + '\n').join(''), 'latin1'), 'change.fs': Buffer.from(CHANGE_FS) }); return { sd: [this.card], input: typed(CHANGE_LINES(banks, file)) }; },
  get expect() { return expected(CHANGE_LINES(banks, file)).slice(1); },
  check() { return sameAs(this.card, file, this.r.db, iorsWrong(this.card, this.r, [])); },
});

// A card that now and then refuses a few writes, one after another, wherever they come in a save: that change isn't done (E_MEDIA), and
// the database is closed and opened again, as one whose header may be either needs; then the next
const REFUSED = r => { let w = 0; r.refused = 0; return op => { if (op !== 'w' || w++ % 37 < 36 - w / 37 % 6) return 0; r.refused++; return 'refuse'; }; };
const REFUSED_FS = CHANGE_FS.replace(' cf write-file', ' cv @ write-file').replace('0= if to e', '0= if dup -560 = if 1 to io then to e').replace('throw 0 to e ;', 'throw 0 to e again ;')
  .replace(': note (', ['variable cv  cf cv !  0 value io', ': tell ( a u -- ) s" /db/ctl" w/o open-file throw >r r@ write-file drop r> close-file drop ;',
    ': again ( -- ) io if 0 to io cv @ close-file drop s" close w" tell s" open w /sd/1/w.hdb" tell', '  s" /db/w/ctl" r/w open-file throw cv ! then ;', ': note ('].join('\n'));

// A card with little room left: what's refused for that changes nothing, and what's done after it is right
const FULL_LINES = [
  ['start hybase 1; mount \'#h\' /db; echo open w /sd/1/w.hdb >/db/ctl; forth </sd/0/change.fs', null],
  ['ls -l1 /db/w >/ram/l; echo changed $status', 'changed'],
];

// How long a change takes in a table of 5,000 records (the plan's budgets, section 13): 25 of each kind, each in another leaf than the
// last, opened, written and closed by HyForth, which prints the ticks of each kind; and then as the PC's tool does the same
const FAST_KEYS = Array.from({ length: 25 }, (_, i) => (i * 1777 + 40) % MANY);
const FAST = [                                              // (What, the budget in ms: a 2.0A's, a 1.8's; its line for key k; the PC's tool's)
  ['a value', 60, 300, k => 's" /db/m/people/' + k + ':name" s" new-' + k + '" put', (db, k) => db.put('people', k, { name: 'new-' + k }, true)],
  ['a value in an index', 120, 650, k => 's" /db/m/people/' + k + ':grade" s" ' + (k % 50 + 200) + '" put', (db, k) => db.put('people', k, { grade: k % 50n + 200n }, true)],
  ['a record removed', 200, 900, k => 's" /db/m/people/' + k + '" delete-file throw', (db, k) => db.remove('people', k)],
  ['a record made', 200, 900, k => 's" /db/m/people/' + k + ':name,grade" s\\" back\\t9" make', (db, k) => db.put('people', k, { name: 'back', grade: 9n }, true)],
];
const FAST_FS = ['lib hydra lib file', ': written ( a u fid -- ) >r r@ write-file throw r> close-file throw ;',
  ': put 2swap w/o open-file throw written ;', ': make 2swap w/o create-file throw written ;', ': ticks ( xt -- ) sys-ticks >r execute sys-ticks r> - ." ticks " u. cr ;',
  ...FAST.flatMap(([, , , line], i) => [': k' + i, ...FAST_KEYS.map(line), '; \' k' + i + ' ticks']),
  ': ix s" /db/m/ctl" w/o open-file throw s" index people town" rot written ; \' ix ticks', 'bye'].map(l => l + '\n').join('');
const FAST_LINES = [
  ['start hybase; mount \'#h\' /db; echo open m /sd/0/m >/db/ctl; echo id=5000 >/db/m/people/5000; forth </sd/0/fast.fs', null],
  ['echo done $status', null],
];

module.exports = {
  randomly, randomTest, iors, iorsWrong, after, sameAs, CHANGE_FS, REFUSED_FS, REFUSED, FULL_LINES, FAST, FAST_KEYS, FAST_FS,
  tests: [
    {
      name: 'hybase-saves', what: 'HyBase: how long a change takes, saved, in 5,000 records (docs/design/plans/HYBASE.md, section 13): a value, one with an index, a record removed and made; then an index made; and as the PC\'s tool has it all',
      init: 't_rc', cycles: 3000e6,
      get machine() { const db = this.db = many(); this.card = cardOf(0, 'hybasew9', { m: db.file(), 'fast.fs': Buffer.from(FAST_FS) }); return { sd: [this.card], input: typed(FAST_LINES) }; },
      expect: ['\ndone\n'],
      check(m, out) {
        const f = [], db = this.db, ms = [...out.matchAll(/^ticks (\d+)/gm)].map(x => +x[1] * TICK / FAST_KEYS.length);
        FAST.forEach(([what, a, b], i) => { const most = clockOf(m) === 2 ? a : b; if (!(ms[i] <= most)) f.push(what + ': ' + ms[i] + ' ms, more than ' + most); });
        this.notes = ['in ms: ' + ms.slice(0, 4).join(', ') + '; the index in ' + ms[4] * FAST_KEYS.length / 1000 + ' s'];
        db.put('people', 5000n, {});
        for (const [, , , , does] of FAST) for (const k of FAST_KEYS) does(db, BigInt(k));
        db.command('index people town');
        return sameAs(this.card, 'm', db, f);
      },
    },
    {
      name: 'hybase-full', what: 'HyBase: random changes on a card with room for some of them: "disk full" changes nothing, and those after it that fit are done',
      init: 't_rc', cycles: 3000e6,
      get machine() {
        const r = this.r = randomly(77, 1650);
        this.card = cardOf(0, 'hybasewa', { changes: Buffer.from(r.lines.map(l => l + '\n').join(''), 'latin1'), 'change.fs': Buffer.from(CHANGE_FS) });
        this.full = cardOf(1, 'hybasewb', { 'w.hdb': r.start }, 8 * 1024);
        return { sd: [this.card, this.full], input: typed(FULL_LINES) };
      },
      get expect() { return expected(FULL_LINES).slice(1); },
      check() {
        const f = [], got = iors(this.card), db = Database.open(this.r.start), full = got.filter(e => e === 'E_NOSPC').length;
        this.notes = [full + ' of ' + got.length + ' refused'];
        if (full < 10 || full > got.length - 200) f.push(full + ' changes found the disk full');
        this.r.want = after(got, 'E_NOSPC', this.r, db);
        return sameAs(this.full, 'w.hdb', db, iorsWrong(this.card, this.r, f, got));
      },
    },
    {
      name: 'hybase-refused', what: 'HyBase: random changes on a card that refuses some of the writes, at any place in a save: a change it can\'t save isn\'t done, and the database, opened again, is as it was before it',
      init: 't_rc', cycles: 3000e6,
      get machine() {
        const r = this.r = randomly(78, 500);
        this.card = cardOf(0, 'hybasewc', { changes: Buffer.from(r.lines.map(l => l + '\n').join(''), 'latin1'), 'change.fs': Buffer.from(REFUSED_FS) });
        this.bad = cardOf(1, 'hybasewd', { 'w.hdb': r.start });
        this.bad.fault = REFUSED(r);
        return { sd: [this.card, this.bad], input: typed(FULL_LINES) };
      },
      get expect() { return expected(FULL_LINES).slice(1); },
      check() {
        const f = [], got = iors(this.card), db = Database.open(this.r.start), bad = got.filter(e => e === 'E_MEDIA').length;
        this.notes = [bad + ' of ' + got.length + ' not saved, ' + this.r.refused + ' writes refused'];
        if (bad < 10) f.push(bad + ' changes met a refused write');
        this.r.want = after(got, 'E_MEDIA', this.r, db);
        return sameAs(this.bad, 'w.hdb', db, iorsWrong(this.card, this.r, f, got));
      },
    },
    randomTest(1, 1, 1500, '', 3000e6),
    randomTest(2, 2, 1000, ' 1', 3000e6),
    {
      name: 'hybase-write', what: 'HyBase written to, by the shell and its tools: records made, changed, renamed and removed, values, tables, columns and indexes, and what\'s refused; then as the PC\'s tool has it',
      init: 't_rc', cycles: 600e6,
      romDisk: files => [...files, { path: 'rom.hdb', data: school().file() }],
      get machine() { this.card = cardOf(0, 'hybasew0', { 's.hdb': school().file(), ...Object.fromEntries(Object.entries(FILES).map(([n, t]) => [n, Buffer.from(t)])) }); return { sd: [this.card], input: typed(WRITE_LINES) }; },
      get expect() { return expected(WRITE_LINES); },
      check() { const m = Database.create(); m.command('table t k:text n:number'); m.put('t', 'k', { n: numref.parse('1/3') }); return sameAs(this.card, 'm.hdb', m, sameAs(this.card, 's.hdb', written(), [])); },
    },
  ],
};
