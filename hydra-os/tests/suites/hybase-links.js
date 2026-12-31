// ****************************************************************************
// hybase-links.js - the tests of HyBase's links between tables (modules/hybase/link.s; docs/design/plans/HYBASE.md, section 18): random
// changes against the PC's tool's (pc/hybase.js), in transactions too, with the power cut and with the disk full; questions; and by
// the shell (../tests.js: the index)
'use strict';
const { Database, escapeName } = require('../../pc/hybase.js');
const { cardOf, ASK_FS, answersWrong, tarWrong } = require('./hybase.js');
const { randomTest, iors, iorsWrong, after, sameAs, CHANGE_FS, FULL_LINES } = require('./hybase-write.js');
const { cutTest } = require('./hybase-cut.js');
const trans = require('./hybase-trans.js');
const { dice } = require('../hybase.js');
const numref = require('../ref/numref.js');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { typed, expected, clockOf } = require('../lib/common.js');

const TICK = 5;                                               // (ms: the kernel's TICK_HZ is 200)

// Four tables, and the links there can be: to a key of either kind, a table to itself, and two in a ring
const TABLES = ['table marks id:number student:text mark:number day:number', 'table students name:text team:text friend:text grade:number', 'table days at:number what:text', 'table teams name:text motto:text captain:text'];
const CAN = [['marks', 'student', 'students'], ['marks', 'day', 'days'], ['students', 'team', 'teams'], ['students', 'friend', 'students'], ['teams', 'captain', 'students']];
const LINKED = [...TABLES, 'link marks student ../students cascade', 'link marks day ../days', 'link students team ../teams', 'link students friend ../students', 'link teams captain ../students', 'index students grade'];
// Lines a ctl refuses, whatever there is
const WRONG = ['link marks student students', 'link marks student ../students always', 'link marks student ../students cascade x', 'link marks student', 'link marks id ../days', 'link marks mark ../teams', 'link none x ../teams',
  'link marks student ../none', 'link marks none ../teams', 'link marks student ../students/', 'link marks # ../students', 'drop marks #', 'index marks #', 'table x k:text #:number', 'link marks student ../a-name-too-long-for-any'];

const nearlyFull = (seed, n) => linked(seed, n, 36);        // (So that a card with no room refuses some changes)
const plain = v => typeof v === 'string' ? v : numref.show(v), name = v => escapeName(plain(v));
const slashed = v => v === null ? '' : typeof v === 'string' ? v.split('\\').join('\\\\').split('\n').join('\\n').split('\t').join('\\t') : numref.show(v);

// As hybase-write.js's randomly: the PC's tool's database after n random changes, the lines that tell the Hydra to do the same, each
// one's error; of tables with links, or those that had them, or can have
function linked(seed, n, filled = 0) {
  const { next, upTo, one, word, number } = dice(seed), db = Database.create({ now: () => 0x5000 }), lines = [], want = [], acts = [], names = ['marks', 'students', 'days', 'teams'];
  LINKED.forEach(l => db.command(l));
  if (filled) { db.command('table filling n:number text:text'); for (let i = 0; i < filled; i++) db.put('filling', BigInt(i), { text: 'x'.repeat(200) }); }
  const start = db.save() || db.file(), T = t => db.tables.get(t), has = t => [...db.records(t)].map(r => r.values), does = work => { try { work(); return 0; } catch (e) { if (!e.code) throw e; return e.code; } };
  const act = (work, ...l) => { lines.push(...l); acts.push(work); const e = does(() => work(db)); want.push(e); return e; };
  const some = kind => kind ? number() : word(next() < 0.05 ? 40 : 5), short = s => s.length <= 100;
  const puts = (t, key, given, make, as) => {
    const at = t + '/' + name(key), is = Object.keys(given), v = is.map(c => slashed(given[c]));
    if (!short(at + (as ? ':' + is : '')) || !make && !is.length) return;
    act(d => { if (!make && !d.get(t, key)) throw { code: 'E_NOENT' }; if (make || is.length) d.put(t, key, given, as || !make); },
      (make ? 'n ' : 'o ') + at + (as ? ':' + is : ''), ...(as ? ['w ' + v.join('\t')] : is.map((c, i) => 'w ' + c + '=' + v[i])), 'x');
  };
  while (want.length < n) {
    const t = one(names), cols = T(t).columns, own = cols.map((c, i) => i).filter(i => cols[i].name !== '#'), rows = has(t), growing = want.length % 500 < 330, what = next();
    const key = rows.length && next() < (growing ? 0.35 : 0.95) ? one(rows)[0] : some(cols[0].kind), at = t + '/' + name(key);
    if (!short(at)) continue;
    if (what < (growing ? 0.8 : 0.4)) {
      const given = {};
      for (const i of own) if (i && next() < 0.7) {
        const c = cols[i], can = CAN.find(l => l[0] === t && l[1] === c.name), to = can && can[2];
        if (!to || !c.link && next() < 0.05) { given[c.name] = next() < 0.15 ? null : some(c.kind); continue; }
        // The key of a record there is (or now and then of nobody's), as it is or as a path to it
        const all = has(to), k = all.length && next() < 0.93 ? one(all)[0] : next() < 0.8 ? null : some(T(to).columns[0].kind);
        given[c.name] = k === null ? null : c.link && (next() < 0.5 || plain(k).startsWith('../')) ? '../'.repeat(1 + upTo(3)) + to + '/' + escapeName(plain(k)).split('\\').join('%5C') : k;
      }
      const as = next() < 0.4;
      if (!as || Object.keys(given).length) puts(t, key, given, next() < 0.7, as);
    } else if (what < 0.88) act(d => d.remove(t, key), 'd ' + at);
    else if (what < 0.95) {
      const to = some(cols[0].kind);
      if (name(to).length < 32) act(d => d.rename(t, key, to), 't ' + at, 'm ' + t + '/' + name(to));
    } else if (what < 0.985) {
      const l = one(CAN), c = T(l[0]).columns.find(x => x.name === l[1]), i = T(l[0]).columns.indexOf(c);
      let line = 'link ' + l[0] + ' ' + l[1] + ' ../' + l[2] + (next() < 0.5 ? ' cascade' : '');
      if (c.link) { if (next() < 0.5) line = 'drop ' + l[0] + ' ' + l[1]; }
      else {                                                // (What's nobody's key is taken out first, if there aren't many)
        const bad = has(l[0]).filter(r => r[i] !== null && !db.get(l[2], r[i]));
        if (bad.length && bad.length < 12 && next() < 0.9) for (const r of bad) puts(l[0], r[0], { [c.name]: null }, false, false);
      }
      act(d => d.command(line), 'c ' + line);
    } else {
      const to = one(CAN), l = one([() => one(WRONG), () => T(to[2]).columns.some(c => c.name === '#') && db.tables.size && CAN.some(x => x[0] !== to[2] && x[2] === to[2] && T(x[0]).columns.some(c => c.name === x[1] && c.link)) ? 'drop ' + to[2] : one(WRONG),
        () => (T(to[0]).columns.find(c => c.name === to[1]).index ? 'drop ' : 'index ') + to[0] + ' ' + to[1], () => { const c = one([['marks', 'mark'], ['students', 'grade'], ['teams', 'motto']]); return (T(c[0]).columns.find(x => x.name === c[1]).index ? 'drop ' : 'index ') + c.join(' '); }])();
      act(d => d.command(l), 'c ' + l);
    }
  }
  return { start, db, lines, want, acts, does };
}

// Questions of a database with links: a value of a record's, of a question's, in a folder in a folder; by a link, as its key; by a row
// ID; each asked as it is, or as a path that was read; and wrong ones
function linkQuestions(db, seed, n) {
  const { next, upTo, one, word, number } = dice(seed), out = [], tables = [...db.tables.values()], text = plain;
  const condition = (t, r) => {
    const i = upTo(t.columns.length), c = t.columns[i], v = r[i];
    if (c.link) return c.name + '=' + one([() => v === null ? '' : escapeName(text(db.keyOf(c.link, v))), () => v === null ? '' : escapeName(text(db.keyOf(c.link, v))), () => '', () => c.kind ? '99999' : 'nobody', () => one(['a..', 'a*', '..', '%zz', c.kind ? 'x' : 'x=y'])])();
    const s = v === null ? '' : escapeName(text(v)).replace(/^\.|\.$/g, '%2E');
    return c.name + '=' + one([s, s, s + '..', '..' + s, '']);
  };
  while (out.length < n) {
    const t = one(tables), rows = [...db.records(t.name)].map(r => r.values), r = one(rows), key = () => escapeName(text((next() < 0.7 ? r : one(rows))[0]));
    const conds = () => Array.from({ length: 1 + upTo(2) }, () => condition(t, r)).join(one([',', '/'])), columns = () => ':' + one(['', '', () => t.columns[0].name, () => Array.from({ length: 1 + upTo(3) }, () => one(t.columns).name).join(','), () => one(['#', '#x'])].map(f => typeof f === 'string' ? () => f : f))();
    const q = '../'.repeat(next() < 0.2 ? 1 + upTo(3) : 0) + t.name + one([() => '/' + key(), () => '/' + key() + columns(), () => '/' + columns(), () => '/' + conds(), () => '/' + conds() + columns(), () => '/' + conds() + '/' + columns(), () => '/' + conds() + '/' + key(), () => '/' + conds() + '/' + key() + columns(), () => ''])();
    if (q.length <= 110) out.push(q);
  }
  return out;
}
// Questions that follow links, one to four of them: values and conditions, with columns of the table's own, all along; and wrong ones (a column
// that's no link followed, five links, none of that name)
function followed(db, seed, n) {
  const { next, upTo, one } = dice(seed), out = [], linking = [...db.tables.values()].filter(t => t.columns.some(c => c.link)), short = v => plain(v).length < 12;
  const way = t => {                                        // One's name: [name, { path, column }], or a wrong one: [name]
    const most = next() < 0.6 ? 1 : 1 + upTo(LINKS_MAX), wrong = next() < 0.015, path = [], names = [];
    for (let k = 0; ; k++) {
      const links = t.columns.filter(c => c.link), c = k < most && links.length ? one(links) : one(t.columns);
      path.push(t.columns.indexOf(c)); names.push(c.name);
      if (k >= most || !c.link || k && next() < 0.1) return wrong ? [names.join('.') + one(['.', '.none', '.name.name', '..name', 'x', '.#.#'])] : [names.join('.'), { path, column: c }];
      t = db.table(c.link);
    }
  };
  while (out.length < n) {
    const t = one(linking), rows = [...db.records(t.name)], r = one(rows);
    const condition = () => {
      const [name, i] = next() < 0.75 ? way(t) : (([k, c]) => [c.name, { path: [k], column: c }])(one([...t.columns.entries()])), v = i ? db.valueAt(t, next() < 0.6 ? r : one(rows), i) : null, c = i && i.column;
      if (v === null) return name + '=';
      const s = escapeName(plain(c.link ? db.keyOf(c.link, v) : v)).replace(/^\.|\.$/g, '%2E');
      return name + '=' + (c.link ? s : one([s, s + '..', '..' + s, s + '..' + s, () => c.kind || !short(v) ? '' : escapeName(plain(v).slice(0, 1)) + '*'].map(f => typeof f === 'string' ? () => f : f))());
    };
    const conds = () => Array.from({ length: 1 + upTo(3) }, condition).join(one([',', '/'])), columns = () => ':' + Array.from({ length: 1 + upTo(5) }, () => next() < 0.7 ? way(t)[0] : one(t.columns).name).join(','), key = () => escapeName(plain((next() < 0.7 ? r : one(rows)).values[0]));
    const q = t.name + '/' + one([() => key() + columns(), () => key() + columns(), columns, conds, () => conds() + columns(), () => conds() + '/' + columns(), () => conds() + '/' + key(), () => conds() + '/' + key() + columns()])();
    if (q.length <= 118) out.push(q);
  }
  return out;
}
const LINKS_MAX = 5;                                          // (One more than a question may follow)
// A database's questions asked on ask, all in one run: made once, as what it holds is asked for more than once
const asks = (made, questions) => { let r; return () => { if (!r) { const db = made(); db.save(); r = { db, asked: questions(db) }; } return r; }; };
const FOLLOWED = asks(() => {                                 // (With every link there can be: what's nobody's key is taken out first)
  const { db } = linked(51, 900);
  for (const [t, c, to] of CAN) {
    const i = db.table(t).columns.findIndex(x => x.name === c);
    if (db.table(t).columns[i].link) continue;
    for (const { values: r } of [...db.records(t)]) if (r[i] !== null && !db.get(to, r[i])) db.put(t, r[0], { [c]: null }, true);
    db.command('link ' + t + ' ' + c + ' ../' + to);
  }
  return db;
}, db => followed(db, 52, 600));
const ASKED = (() => { let r; return () => { if (!r) { const { db } = linked(31, 700); db.save(); r = { db, asked: linkQuestions(db, 32, 500) }; } return r; }; })();
const ASK_LINES = [
  ['start hybase; mount \'#h\' /db; echo open q /sd/0/q.hdb >/db/ctl; cd /db; tar cf /sd/0/q.tar q; forth </sd/0/ask.fs', null],
  ['echo asked $status', 'asked'],
];

// By the shell: the section's own examples; what's refused; a link followed by the kernel; a copy; stat records' lengths
const E = 'echo: write error: ', M = '/db/s/marks/', S = '/db/s/students/';
const CTL = 'table students name:text surname:text grade:number\ntable prizes name:text who:text\ntable marks id:number student:text mark:number\n';
const PUT = { students: 'ada\tLovelace\t11\nhalf/day\tBoth\t9\nbob\\\\x\tBack\t\n', marks: '7\tada\t9.5\n8\tada\t7\n9\thalf/day\t4\n10\t\t3\n', prizes: 'chess\tbob\\\\x\n' };
const SHELL = [
  ['start hybase; mount \'#h\' /db; echo make s /sd/0/s.hdb >/db/ctl; cat /sd/0/ctl >/db/s/ctl', null],
  ['for(t in students marks prizes) cat /sd/0/$t >/db/s/$t/:', null],
  ['echo link marks student ../students cascade >/db/s/ctl; echo link prizes who ../students >/db/s/ctl; cat /db/s/ctl', 'table marks id:number student:text mark:number\ntable prizes name:text who:text\ntable students name:text surname:text grade:number\nlink marks student ../students cascade\nlink prizes who ../students'],
  ['cd ' + M + '; cat 7; cat 9:student /db/s/prizes/chess:who student=ada/8:student; cat :', 'id=7\nstudent=../students/ada\nmark=9.5\n../students/half%2Fday\n../students/bob%5Cx\n../../students/ada\n7\t../students/ada\t9.5\n8\t../students/ada\t7\n9\t../students/half%2Fday\t4\n10\t\t3'],
  // A link's a path from the folder its file is in: the kernel follows it
  ['cat `{cat 7:student} `{cat 9:student} `{cat /db/s/prizes/chess:who}', 'name=ada\nsurname=Lovelace\ngrade=11\nname=half/day\nsurname=Both\ngrade=9\nname=bob\\\\x\nsurname=Back'],
  ['ls -l1 . student=ada; ls -lU 7:student student=ada/7:student', '--rw-rw-rw- h-       38 2000-01-01 00:00 7\n--rw-rw-rw- h-       36 2000-01-01 00:00 8\n--rw-rw-rw- h-       43 2000-01-01 00:00 9\n--rw-rw-rw- h-       13 2000-01-01 00:00 10\n--rw-rw-rw- h-       41 2000-01-01 00:00 7\n--rw-rw-rw- h-       39 2000-01-01 00:00 8\n--rw-rw-rw- h-       16 2000-01-01 00:00 7:student\n--rw-rw-rw- h-       19 2000-01-01 00:00 student=ada/7:student'],
  // Written, as a path or a key; a row ID is only read
  ['echo ../students/half%2Fday >7:student; echo student=ada >>10; echo ../../../students/bob%5Cx >11:student', null],
  ['cat 7:student 10:student 11:student; echo eve >7:student; echo ../students/eve >7:student', '../students/half%2Fday\n../students/ada\n../students/bob%5Cx\necho: write error: not found\necho: write error: not found'],
  ['echo ../studentz/ada >7:student; echo ../students/ada/x >7:student; echo student= >>10; cat 7:student 10', 'echo: write error: invalid argument\necho: write error: invalid argument\n../students/half%2Fday\nid=10\nmark=3'],
  ['cd ' + S + '; echo 5 >ada:#; echo index students \'#\' >/db/s/ctl; cat ada:#; ls -1 \'./#=2\'; cat \'./#=1:name\' \':#,name\'', 'echo: write error: invalid argument\necho: write error: invalid argument\n1\nbob\\x\nada\n1\tada\n2\tbob\\\\x\n3\thalf/day'],
  // What it's written as goes before its file's closed: it isn't written
  ['echo >' + S + 'zoe; {echo student=zoe; rm ' + S + 'zoe} >>' + M + '10; cat ' + M + '10', 'rc: write error: not found\nid=10\nmark=3'],
  // Renamed: nothing but it is written
  ['mv ada adah; cd ' + M + '; cat 8:student :student; ls -1 student=adah; ls -1 student=ada; cat student=ada/8', '../students/adah\n../students/half%2Fday\n../students/adah\n../students/half%2Fday\n\n../students/bob%5Cx\n8\ncat: student=ada/8: not found'],
  // Removed: what a prize links to stays, and so does the table; another goes with its marks
  ['rm ' + S + 'bob%5Cx; echo drop students >/db/s/ctl; ls -1 ' + S, 'rm: /db/s/students/bob%5Cx: directory not empty\necho: write error: directory not empty\nadah\nbob\\x\nhalf%2Fday'],
  ['{cat /db/s/log >/ram/log &}; sleep 1; rm ' + S + 'adah; sleep 1; kill $apid; cat /ram/log; ls -1 . ' + S, 'drop marks 8\ndrop students adah\n7\n9\n10\n11\nbob\\x\nhalf%2Fday'],
  // Without cascade it's refused; and a link dropped, its values are keys
  ['echo link marks student ../students >/db/s/ctl; rm ' + S + 'half%2Fday; echo drop marks student >/db/s/ctl', 'rm: /db/s/students/half%2Fday: directory not empty'],
  ['cat : /db/s/ctl; rm ' + S + 'half%2Fday; ls -1 ' + S + '; cat :', '7\thalf/day\t9.5\n9\thalf/day\t4\n10\t\t3\n11\tbob\\\\x\t\ntable marks id:number student:text mark:number\ntable prizes name:text who:text\ntable students name:text surname:text grade:number\nlink prizes who ../students\nbob\\x\n7\thalf/day\t9.5\n9\thalf/day\t4\n10\t\t3\n11\tbob\\\\x\t'],
  ['echo link marks student ../students >/db/s/ctl; echo link marks student ../prizes >/db/s/ctl', 'echo: write error: not found\necho: write error: not found'],
  ['echo link marks id ../marks >/db/s/ctl; echo link prizes who ../prizes >/db/s/ctl', 'echo: write error: invalid argument\necho: write error: already exists'],
  ['echo link prizes who students >/db/s/ctl; echo link prizes who ../none >/db/s/ctl', 'echo: write error: invalid argument\necho: write error: not found']
];

// Links followed, by the shell: section 18's examples; a view; the change that a transaction has made, there alone; what's refused; and, in Forth, a question
// asked again when what the link's to has changed, and is another
const LONG = '\\\\' + 'long'.repeat(56), X8 = 'l.t,l.t,l.t,l.t,l.t,l.t,l.t,l.l.l.l.t';
const WAY = [
  ...SHELL.slice(0, 2),
  ['echo link marks student ../students cascade >/db/s/ctl; echo link prizes who ../students >/db/s/ctl; cat /sd/0/more >/db/s/ctl', null],
  ['cd /db/s/marks; cat 7:student.surname; cat :id,student.surname,mark; cat student=ada:mark,student.surname', 'Lovelace\n7\tLovelace\t9.5\n8\tLovelace\t7\n9\tBoth\t4\n10\t\t3\n9.5\tLovelace\n7\tLovelace'],
  ['ls -1 student.grade=11..,mark=9..; ls -1 \'student.surname=B*\' student.grade=; cat student.name=half%2Fday:id,student,student.#', '7\n9\n7\n8\n9\n9\t../students/half%2Fday\t3'],
  ['ls -lU student.grade=11 student.grade=11/7:student.surname; cat student.grade=9/7', '--rw-rw-rw- h-       41 2000-01-01 00:00 7\n--rw-rw-rw- h-       39 2000-01-01 00:00 8\n--rw-rw-rw- h-        9 2000-01-01 00:00 student.grade=11/7:student.surname\ncat: student.grade=9/7: not found'],
  ['bind /db/s/marks/student.grade=10.. /n/high; ls -1 /n/high; cat /n/high/8:student.surname /n/high/9:student.surname', '7\n8\nLovelace\ncat: /n/high/9:student.surname: not found'],
  ['{cat; cd /db/s/1001/marks; echo grade=12 >../students/ada; cat student.grade=12:id /db/s/marks/7:student.grade} </db/s/new', '1001\n7\n8\n11'],
  // Read, not written, nor an index's; and names that lead nowhere
  ['cd /db/s/marks; echo x >7:student.surname; echo 7 x >:id,student.surname; echo student.surname=x >>7', 'echo: write error: invalid argument\necho: write error: invalid argument\necho: write error: invalid argument'],
  ['echo index marks student.name >/db/s/ctl; echo column marks a.b:text >/db/s/ctl; cat 7:student. 7:.name', 'echo: write error: invalid argument\necho: write error: invalid argument\ncat: 7:student.: invalid argument\ncat: 7:.name: invalid argument'],
  ['cat 7:mark.x 7:student.x 7:student.name.x 7:student..name 7:student.#.x student.grade=x: student.name', 'cat: 7:mark.x: invalid argument\ncat: 7:student.x: invalid argument\ncat: 7:student.name.x: invalid argument\ncat: 7:student..name: invalid argument\ncat: 7:student.#.x: invalid argument\ncat: student.grade=x:: invalid argument\ncat: student.name: not found'],
  // The longest value; four links, not five; and as many columns as a name has room for
  ['cat /sd/0/x >/db/s/x/:; echo link x l ../x >/db/s/ctl; cd ../x; cat b:l.t; cat b:l.l.l.l.t b:l.l.l.l.l.t; cat l.l=a:', LONG + '\n' + LONG + '\ncat: b:l.l.l.l.l.t: invalid argument\na\t../x/a\t' + LONG + '\nb\t../x/a\tshort\nc\t../x/b\t'],
  ['c=\'' + X8 + '\'; cat a:l.l:; cat c:$c,$c,k; ls -l1 c:$c,$c,k', 'cat: a:l.l:: invalid argument\n' + 'short\t'.repeat(7) + LONG + '\t' + 'short\t'.repeat(7) + LONG + '\tc\n--rw-rw-rw- h-      540 2000-01-01 00:00 c:' + X8 + ',' + X8 + ',k'],
  // (Its first condition isn't an index's, however many columns there are)
  ['cd /db/s/wide; echo l=ada >w; echo link wide l ../students >../ctl; cat l.grade=11:k,l.surname', 'w\tLovelace'],
  ['cd /; forth </sd/0/again.fs', 'Lovelace\t11\nLovelace\t11\nKing\t11\nBoth\t9'],
  ['echo again $status', 'again'],
];
const AGAIN = ['lib hydra lib shell', 'create b 300 allot  variable h', ': q  s" marks/7:student.surname,student.grade" h @ write-file throw  b 300 h @ read-file throw  b swap type ;',
  's" /db/s/ask" r/w open-file throw h !', 'q', ': to-ada  s" echo surname=King >>/db/s/students/ada" sh drop ;', ': to-half  s" echo half/day >/db/s/marks/7:student" sh drop ;',
  'q to-ada q to-half q', 'bye'].map(l => l + '\n').join('');
const wayFiles = { ctl: CTL, ...PUT, more: 'table x k:text l:text t:text\ntable wide k:text l:text c:number d:number e:number f:number g:number h:number i:number\n', x: 'a\ta\t' + LONG + '\nb\ta\tshort\nc\tb\t\n', 'again.fs': AGAIN };

// The same done by the PC's tool
function shellDid() {
  const db = Database.create({ now: () => 0x5000 }), n = s => numref.parse(s);
  const student = (id, student) => db.put('marks', n(id), { student }, true);
  CTL.trim().split('\n').forEach(l => db.command(l));
  [['ada', 'Lovelace', 11n], ['half/day', 'Both', 9n], ['bob\\x', 'Back', null]].forEach(([k, surname, grade]) => db.put('students', k, { surname, grade }));
  [['7', 'ada', '9.5'], ['8', 'ada', '7'], ['9', 'half/day', '4'], ['10', null, '3']].forEach(([k, student, mark]) => db.put('marks', n(k), { student, mark: n(mark) }));
  db.put('prizes', 'chess', { who: 'bob\\x' });
  db.command('link marks student ../students cascade'); db.command('link prizes who ../students');
  student('7', 'half/day'); student('10', 'ada'); student('11', 'bob\\x'); student('10', null);
  db.rename('students', 'ada', 'adah'); db.remove('students', 'adah');
  db.command('link marks student ../students'); db.command('drop marks student'); db.remove('students', 'half/day');
  return db;
}

// 5,000 records, 2,000 of them in one town, 268 in another and the others in 60; what's linked to them; and how long each thing takes: [what, the budgets in
// s, a 2.0A's and a 1.8's, its command, the PC's tool's]
const BIG = 5000, PEOPLE = '/db/m/people/', townOf = i => i < 2000 ? 'big' : i < 2268 ? 'mid' : 'town-' + i % 60;
function big() {
  const db = Database.create({ now: () => 0x7000 }), load = (t, rows) => db.load(t, rows.map(r => r.join('\t') + '\n').join(''));
  ['table people id:number name:text town:text', 'table towns name:text at:number', 'table notes n:number who:number'].forEach(l => db.command(l));
  load('people', Array.from({ length: BIG }, (_, i) => [i, 'person-' + i * 7919 % BIG, townOf(i)]));
  load('towns', ['big', 'mid', ...Array.from({ length: 60 }, (_, i) => 'town-' + i)].map((t, i) => [t, i]));
  load('notes', [[1, 2400], [2, 7], [3, '']]);
  db.save();
  return db;
}
const MOVED = [2101, 3777, 4100, 2268, 4999], TIMED = [
  ['a link to 62 records declared', 40, 120, 'echo link people town ../towns cascade >/db/m/ctl', d => d.command('link people town ../towns cascade')],
  ['5,000 links read', 15, 40, 'cat ' + PEOPLE + ':id,town >/dev/null'],
  ['5,000 followed, for a column of each', 13, 34, 'cat ' + PEOPLE + ':id,town.at >/dev/null'],
  ['5,000 followed, for three', 17, 42, 'cat ' + PEOPLE + ':id,town.at,town.name,town.# >/dev/null'],
  ['a question of what 5,000 lead to', 10, 28, 'cat ' + PEOPLE + 'town.at=1000..:id'],
  ['five links written', 1.5, 5, 'for(i in ' + MOVED.join(' ') + ') echo ../towns/town-7 >' + PEOPLE + '$i^:town', d => MOVED.forEach(k => d.put('people', BigInt(k), { town: 'town-7' }, true))],
  ['a record removed with 46 that link to it', 2, 6, 'rm /db/m/towns/town-9', d => d.remove('towns', 'town-9')],
  ['5,000 records given row IDs', 27, 80, 'echo link notes who ../people >/db/m/ctl', d => d.command('link notes who ../people')],
  ['one removed with 46 that have them', 4, 13, 'rm /db/m/towns/town-10', d => d.remove('towns', 'town-10')],
  ['one removed with 267 that have them (more row IDs than a byte tells apart)', 18, 65, 'rm /db/m/towns/mid', d => d.remove('towns', 'mid')],
  ['one refused: a note\'s to one that\'d go with it', 1, 3, 'rm /db/m/towns/town-0'],
  ['one refused: 2,000 would go', 12, 27, 'rm /db/m/towns/big'],
  ['a link dropped', 26, 78, 'echo drop people town >/db/m/ctl', d => d.command('drop people town')],
];
const TIMED_FS = ['lib hydra lib shell', ': in ( a u -- ) sys-ticks >r sh drop sys-ticks r> - ." ticks " u. cr ;', ...TIMED.map(t => 's" ' + t[3] + '" in'), 'bye'].map(l => l + '\n').join('');
const TIMED_LINES = [['start hybase; mount \'#h\' /db; echo open m /sd/0/m >/db/ctl; forth </sd/0/timed.fs', null], ['echo timed $status', 'timed']];

// The tables being made anew: others are answered, and nobody changes it; given up, nothing of it's left.  Each is a program on the card
const JOBS = [
  // The target's IDs being made (JOB_IDS), then the links
  [['echo link people town ../towns >/db/m/ctl &', 'sleep 3', 'cat /db/m/people/7', 'cat /db/m/ctl', 'echo town=x >/db/m/people/7', 'echo index people name >/db/m/ctl', 'cat /db/m/new', 'sleep 6', 'cat \'/db/m/ask\' &', 'cat /db/m/people/4999:town', 'wait', 'cat /db/m/people/7', 'tail -1 /db/m/ctl', 'cat /db/m/towns/town-5:#'],
    'id=7\nname=person-433\ntown=big\ntable notes n:number who:number\ntable people id:number name:text town:text\ntable towns name:text at:number\nrc: /db/m/people/7: busy\nrc: /db/m/ctl: busy\ncat: /db/m/new: busy\ntown-19\nid=7\nname=person-433\ntown=../towns/big\nlink people town ../towns\n48'],
  // Dropped, given up twice: by a signal, and killed; its values are links still
  [['echo drop people town >/db/m/ctl &', 'sleep 5', 'kill -i $apid', 'sleep 1', 'cat /db/m/people/7:town', 'tail -1 /db/m/ctl', 'echo drop people town >/db/m/ctl &', 'sleep 9', 'kill $apid', 'wait', 'cat /db/m/people/7:town', 'echo town=../towns/big >/db/m/people/5', 'cat /db/m/people/5'],
    '../towns/big\nlink people town ../towns\n../towns/big\nid=5\ntown=../towns/big'],
  // IDs for 5,000 (JOB_IDS long), given up in the middle: no # there
  [['echo link notes who ../people >/db/m/ctl &', 'sleep 8', 'kill $apid', 'wait', 'cat /db/m/people/7:#', 'cat /db/m/notes/:', 'tail -1 /db/m/ctl'],
    'cat: /db/m/people/7:#: invalid argument\n1\t2400\n2\t7\n3\t\nlink people town ../towns'],
  // In a transaction: made, seen there alone; given up while it's only tried, nothing's lost, but later it's spoiled
  [['{', 'cat', 'echo link notes who ../people >/db/m/1001/ctl', 'cat /db/m/1001/notes/: /db/m/notes/:', 'cat /db/m/1001/people/2:#', '} </db/m/new', 'cat /db/m/people/7:#', '{', 'cat', 'echo at=99 >/db/m/1002/towns/new', 'echo link notes who ../people >/db/m/1002/ctl &', 'sleep 2', 'kill -i $apid', 'sleep 1', 'echo at=98 >/db/m/1002/towns/new', 'cat /db/m/1002/towns/new:at', 'echo link notes who ../people >/db/m/1002/ctl &', 'sleep 17', 'kill -i $apid', 'sleep 1', 'echo at=1 >/db/m/1002/towns/new2', 'echo save >/db/m/1002/ctl', '} </db/m/new', 'cat /db/m/towns/new', 'cat /db/m/ctl'],
    '1001\n1\t../people/2400\n2\t../people/7\n3\t\n1\t2400\n2\t7\n3\t\n65\ncat: /db/m/people/7:#: invalid argument\n1002\n98\nrc: write error: interrupted\necho: write error: interrupted\ncat: /db/m/towns/new: not found\ntable notes n:number who:number\ntable people id:number name:text town:text\ntable towns name:text at:number\nlink people town ../towns'],
  // Tried first in a transaction: what can't be done spoils nothing
  [['echo who=77777 >/db/m/notes/4', '{', 'cat', 'echo at=5 >/db/m/1003/towns/extra', 'echo link notes who ../people >/db/m/1003/ctl', 'echo at=6 >/db/m/1003/towns/extra2', 'echo save >/db/m/1003/ctl', '} </db/m/new', 'cat /db/m/towns/extra /db/m/notes/4', 'cat /db/m/people/2:#'],
    '1003\necho: write error: not found\nname=extra\nat=5\nn=4\nwho=77777\ncat: /db/m/people/2:#: invalid argument'],
  [['rm /db/m/notes/4', 'cat /sd/0/two >/db/m/ctl', 'cat /db/m/ctl', 'cat /db/m/notes/:', 'cat \'/db/m/people/town=town-40/2400\'', 'echo close m >/db/ctl', 'ls -1 /db'],
    'table notes n:number who:number\ntable people id:number name:text town:text\ntable towns name:text at:number\nlink notes who ../people cascade\nlink people town ../towns\n1\t../people/2400\n2\t../people/7\n3\t\ncat: /db/m/people/town=town-40/2400: not found\nctl'],
];
const JOB_FILES = { two: 'link notes who ../people cascade\nindex people name\ndrop people name\n', ...Object.fromEntries(JOBS.map(([l], i) => ['n' + i, l.join('\n') + '\n'])) };
const JOB_LINES = [['start hybase; mount \'#h\' /db; echo open m /sd/0/m >/db/ctl', null], ...JOBS.map(([, says], i) => ['rc /sd/0/n' + i, says])];

module.exports = {
  linked, LINKED,
  tests: [
    randomTest('l1', 41, 1500, '', 3000e6, { name: 'hybase-links1', what: ' of tables with links', random: linked }),
    randomTest('l2', 42, 1000, ' 1', 3000e6, { name: 'hybase-links2', what: ' of tables with links', random: linked }),
    trans.randomTest('l', 43, 1500, '', { name: 'hybase-links-trans', what: ' of tables with links', random: linked }),
    cutTest('l', 44, 420, '', { name: 'hybase-links-cut', what: 'changed 420 times, with links between its tables', random: linked, design: LINKED }),
    {
      name: 'hybase-links-ask', what: 'HyBase\'s links: a database with them read whole, by tar, and 500 random questions on ask, as the PC\'s tool answers them',
      init: 't_rc', cycles: 3000e6,
      get machine() { const { db, asked } = ASKED(); this.card = cardOf(0, 'hybasela', { 'q.hdb': db.file(), 'ask.fs': Buffer.from(ASK_FS), questions: Buffer.from(asked.join('\n') + '\n', 'latin1') }); return { sd: [this.card], input: typed(ASK_LINES) }; },
      get expect() { return expected(ASK_LINES).slice(1); },
      check() { const { db, asked } = ASKED(); this.card.save(); const v = new hydrafs.Volume(this.card.file); const f = answersWrong(db, asked, v.read(v.walk('answers')), []); tarWrong('q', db, v.read(v.walk('q.tar')), f); return f; },
    },
    {
      name: 'hybase-follow-ask', what: 'HyBase\'s links followed in questions: 600 random ones, values and conditions one to four links along and wrong ones, on ask, as the PC\'s tool answers them',
      init: 't_rc', cycles: 3000e6,
      get machine() { const { db, asked } = FOLLOWED(); this.card = cardOf(0, 'hybaself', { 'q.hdb': db.file(), 'ask.fs': Buffer.from(ASK_FS), questions: Buffer.from(asked.join('\n') + '\n', 'latin1') }); return { sd: [this.card], input: typed(ASK_LINES) }; },
      get expect() { return expected(ASK_LINES).slice(1); },
      check() { const { db, asked } = FOLLOWED(); this.card.save(); const v = new hydrafs.Volume(this.card.file); return answersWrong(db, asked, v.read(v.walk('answers')), []); },
    },
    {
      name: 'hybase-followed', what: 'HyBase\'s links followed, by the shell: values, conditions, a view, a transaction, what\'s refused, a value as long as can be; and asked again after what they lead to has changed',
      init: 't_rc', cycles: 900e6,
      get machine() { this.card = cardOf(0, 'hybaselg', Object.fromEntries(Object.entries(wayFiles).map(([n, t]) => [n, Buffer.from(t)]))); return { sd: [this.card], input: typed(WAY) }; },
      get expect() { return expected(WAY).slice(1); },
    },
    {
      name: 'hybase-links-full', what: 'HyBase\'s links: random changes on a card with room for some of them: "disk full" changes nothing, links and what goes with a record too',
      init: 't_rc', cycles: 3000e6,
      get machine() {
        const r = this.r = nearlyFull(45, 1500);
        this.card = cardOf(0, 'hybaselb', { changes: Buffer.from(r.lines.map(l => l + '\n').join(''), 'latin1'), 'change.fs': Buffer.from(CHANGE_FS) });
        this.full = cardOf(1, 'hybaselc', { 'w.hdb': r.start }, 512);
        return { sd: [this.card, this.full], input: typed(FULL_LINES) };
      },
      get expect() { return expected(FULL_LINES).slice(1); },
      check() {
        const f = [], got = iors(this.card), db = Database.open(this.r.start, { now: () => 0x5000 }), full = got.filter(e => e === 'E_NOSPC').length;
        this.notes = [full + ' of ' + got.length + ' refused'];
        if (full < 10 || full > got.length - 200) f.push(full + ' changes found the disk full');
        this.r.want = after(got, 'E_NOSPC', this.r, db);
        return sameAs(this.full, 'w.hdb', db, iorsWrong(this.card, this.r, f, got));
      },
    },
    trans.spoiltTest('links', 46, 1500, 'E_NOSPC', trans.TRANS_FS, 512, null, 'on a card with little room, of tables with links', '', nearlyFull),
    {
      name: 'hybase-linked', what: 'HyBase\'s links by the shell: declared, read, opened by what they read as, written, refused; a record renamed, and removed with those linked to it',
      init: 't_rc', cycles: 900e6,
      get machine() { this.card = cardOf(0, 'hybasels', { ctl: Buffer.from(CTL), ...Object.fromEntries(Object.entries(PUT).map(([n, t]) => [n, Buffer.from(t)])) }); return { sd: [this.card], input: typed(SHELL) }; },
      get expect() { return expected(SHELL).slice(1); },
      check() { return sameAs(this.card, 's.hdb', shellDid(), []); },
    },
    {
      name: 'hybase-links-big', what: 'HyBase\'s links with 5,000 records: declared, read, written, removed with what links to them, refused, dropped: how long each takes, and all as the PC\'s tool has it',
      init: 't_rc', cycles: 6000e6,
      get machine() { const db = this.db = big(); this.card = cardOf(0, 'hybaseld', { m: db.file(), 'timed.fs': Buffer.from(TIMED_FS) }); return { sd: [this.card], input: typed(TIMED_LINES) }; },
      get expect() { return [...expected(TIMED_LINES).slice(1), 'town-0: directory not empty', 'big: too big']; },
      check(m, out) {
        const f = [], s = [...out.matchAll(/^ticks (\d+)/gm)].map(x => +x[1] * TICK / 1000);
        TIMED.forEach(([what, a, b, , does], i) => { const most = clockOf(m) === 2 ? a : b; if (!(s[i] <= most)) f.push(what + ': ' + s[i] + ' s, more than ' + most); if (does) does(this.db); });
        this.notes = ['in s: ' + s.join(', ')];
        return sameAs(this.card, 'm', this.db, f);
      },
    },
    {
      name: 'hybase-links-jobs', what: 'HyBase\'s links: a link of 5,000 records declared and dropped while others ask and are answered; given up in each part of it; in a transaction; and lines after it in one write',
      init: 't_rc', cycles: 6000e6,
      get machine() { const db = this.db = big(); this.card = cardOf(0, 'hybasele', { m: db.file(), ...Object.fromEntries(Object.entries(JOB_FILES).map(([n, t]) => [n, Buffer.from(t)])) }); return { sd: [this.card], input: typed(JOB_LINES) }; },
      get expect() { return expected(JOB_LINES).slice(1); },
      check() {
        const db = this.db;
        db.command('link people town ../towns'); db.put('people', 5n, { town: 'big' });
        db.put('towns', 'extra', { at: 5n }); db.put('towns', 'extra2', { at: 6n });
        JOB_FILES.two.trim().split('\n').forEach(l => db.command(l));
        return sameAs(this.card, 'm', db, []);
      },
    },
  ],
};
