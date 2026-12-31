// ****************************************************************************
// hybase-tools.js - the tests of what's round HyBase (docs/design/plans/HYBASE.md, step 7): the tool hybase, the libraries in hylang,
// HyForth and HyBASIC, the samples, views and layers, and /db from the PC (../tests.js: the index)
'use strict';
const fs = require('fs');
const path = require('path');
const { Database } = require('../../pc/hybase.js');
const { cardOf, school, TICK } = require('./hybase.js');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { typed, expected, clockOf } = require('../lib/common.js');
const { p9Host, P9_HELLO, p9Walk, p9Clunk, p9Text, p9List, p9Want, N9 } = require('./pc.js');

// ---- The libraries: the same things done in each, on a database of its own
const LIB = {
  'lib.bas': `INCLUDE "hybase.bas"
DBOPEN "school"
PRINT DBGET$("students/ada:grade"); "|"; DBGET$("students/grade=99:name"); "|"
DBASK "students/grade=11..:name,grade"
DO WHILE DBNEXT: PRINT DBCOL$(1); "-"; DBCOL$(2); "-"; DBGET$("students/" + DBKEY$(DBCOL$(1)) + ":surname"): LOOP
DBPUT "students/" + DBKEY$("a/b, 5%"), "grade=7" + CHR$(10) + "surname=x\\ty\\\\"
PRINT DBGET$("students/a%2Fb%2C 5%25:name,grade")
DBASK "students/grade=7:surname,name": x = DBNEXT: PRINT LEN(DBCOL$(1)); DBCOL$(2); "|"; DBCOL$(3); "|"
DBBEGIN
DBPUT "students/ada", "grade=12": DBDROP "students/alan"
PRINT DBGET$("students/ada:grade"); DBGET$("students/grade=12:name")
DBUNDO
PRINT DBGET$("students/ada:grade"); " "; DBGET$("students/alan:grade")
DBBEGIN
DBPUT "students/ada", "grade=10": DBSAVE
PRINT DBGET$("students/ada:grade,surname")
DBDO "table t k:text": DBPUT "t/one", "": PRINT DBGET$("t/:")
DBDO "table m id:number who:text": DBPUT "m/1", "who=ada": DBPUT "m/2", "who=grace": DBDO "link m who ../students"
a$ = DBGET$("m/1:who"): DBPUT a$, "grade=5": PRINT a$; " "; DBGET$(a$ + ":grade"); " "; DBGET$("m/who.grade=5:id,who.surname")
a$ = DBGET$("m/2:who"): DBDROP "m/2": DBDROP a$: PRINT DBGET$("students/name=grace:name"); "|"
ON ERROR GOTO wrong
PRINT DBGET$("students/none")
PRINT DBGET$("students/x=1")
DBPUT "students/ada", "grade=ten"
DBDO "table t k:text"
DBCLOSE
END
wrong: PRINT "error: "; ERR$: RESUME NEXT
`,
  'lib.hl': `(use "hybase")
(db-open "school")
(print (db-get "students/ada:grade") (db-get "students/grade=99:name") (db-get "students/ada:grade,surname"))
(print (db-get "students/ada"))
(print (db-rows "students/grade=11..:name,grade"))
(db-each (fn {row} {print (fst row) (db-get (+ "students/" (db-key (fst row)) ":surname"))}) "students/grade=11..:name")
(db-put (+ "students/" (db-key "a/b, 5%")) #({{:grade 7} {:surname "x\\ty\\\\"}}))
(print (db-get "students/a%2Fb%2C 5%25:name,grade") (map len (db-get "students/grade=7:surname,name")))
(print (db-key "a..b") (db-key ".") (db-key 1/2) (db-key "x*") (db-key "tab\\t"))
(print (try (db-save (fn {} {do (db-put "students/ada" #({{:grade 12}})) (db-drop "students/alan") (print (db-get "students/ada:grade") (db-rows "students/grade=12:name")) (error "no")})) (+ "undone: " &err)))
(print (db-get "students/ada:grade") (db-get "students/alan:grade"))
(print (db-save (fn {} {do (db-put "students/ada" #({{:grade 10} {:surname ""}})) :saved})) (db-get "students/ada"))
(db-do "table t k:text")
(db-put "t/one" #({}))
(print (db-rows "t/:"))
(db-do "table m id:number who:text")
(db-put "m/1" #({{:who "ada"}}))
(db-put "m/2" #({{:who "grace"}}))
(db-do "link m who ../students")
(def {a g} (db-get "m/1:who") (db-get "m/2:who"))
(db-put a #({{:grade 5}}))
(print a (db-get a) (db-get "m/who.grade=5:id,who.surname"))
(db-drop "m/2")
(db-drop g)
(print (db-get "students/name=grace:name"))
(fun {wrong f} {print "error:" (try (f) &err)})
(wrong (fn {} {db-get "students/none"}))
(wrong (fn {} {db-rows "students/x=1"}))
(wrong (fn {} {db-put "students/ada" #({{:grade "ten"}})}))
(wrong (fn {} {db-do "table t k:text"}))
(wrong (fn {} {db-each (fn {row} {error "enough"}) "students/:name"}))
(wrong (fn {} {db-open "nosuch"}))
(print (db-get "students/kate"))
(db-close)
`,
  'lib.fs': `lib hybase
s" school" db-open
: get db-get type ." |" ;
s" students/ada:grade" get s" students/grade=99:name" get cr
: one 2dup 1 db-field type ." -" 2dup 2 db-field type ." -" db< s" students/" db+ 1 db-field db+key s" :surname" db+ db> get cr ;
' one s" students/grade=11..:name,grade" db-each
db< s" students/" db+ s" a/b, 5%" db+key db> s\\" grade=7\\nsurname=x" db-put
s" students/a%2Fb%2C 5%25:name,grade" get cr
: count drop drop 1+ ;  : each2 2drop ['] count s" students/:" db-each ;
0 ' count s" students/:" db-each . 0 ' each2 s" students/:" db-each . .s
: no s" students/ada" s" grade=12" db-put s" students/alan" db-drop s" students/ada:grade" get s" students/grade=12:name" get 1 throw ;
' no ' db-save catch . drop s" students/ada:grade" get s" students/alan:grade" get cr
: yes s" students/ada" s" grade=10" db-put 5 ;  ' yes db-save . s" students/ada:grade,surname" get cr
s" table t k:text" db-do s" t/one" s" " db-put s" t/:" get cr
s" table m id:number who:text" db-do s" m/1" s" who=ada" db-put s" m/2" s" who=grace" db-put s" link m who ../students" db-do
create a 40 allot variable an  : link! dup an ! a swap move ;  : link a an @ ;
s" m/1:who" db-get link! link s" grade=5" db-put link type space s" m/who.grade=5:id,who.surname" get
s" m/2:who" db-get link! s" m/2" db-drop link db-drop s" students/name=grace:name" get cr
: wrong catch ." error " . ;
: w1 s" students/none" db-get ;  ' w1 wrong
: w2 ['] one s" students/x=1" db-each ;  ' w2 wrong
: w3 s" students/ada" s" grade=ten" db-put ;  ' w3 wrong
: w4 s" table t k:text" db-do ;  ' w4 wrong
: w5 ['] throw s" students/:name" db-each ;  ' w5 wrong
: room here 0 ['] count s" students/:" db-each drop here swap - . ; room
db-close cr bye
`,
};
const LIB_LINES = [['hybase /sd/0/school.hdb', '/db/school'], ['cp /sd/0/school.hdb /sd/0/s2; cp /sd/0/school.hdb /sd/0/s3', null], ['basic /sd/0/lib.bas', '11||\nada-11-Lovelace\ngrace-11-Hopper\nalan-12-Turing\na/b, 5%\t7\n 4 a/b, 5%||\n12ada\n11 12\n10\tLovelace\none\n../students/ada 5 1\tLovelace\n|\nerror: file not found\n\nerror: invalid argument\n\nerror: invalid argument\nerror: file already exists'],
  ['echo close school >/db/ctl; hybase /sd/0/s2 school', '/db/school'], ['hylang /sd/0/lib.hl', '11 NIL {"11" "Lovelace"}\n<hash>{{:name "ada"} {:surname "Lovelace"} {:grade "11"}}\n{{"ada" "11"} {"grace" "11"} {"alan" "12"}}\nada Lovelace\ngrace Hopper\nalan Turing\n{"a/b, 5%" "7"} {4 7}\na%2E%2Eb %2E 1%2F2 x%2A tab%09\n12 {{"ada"}}\nundone: no\n11 12\n:saved <hash>{{:name "ada"} {:grade "10"}}\n{{"one"}}\n../students/ada <hash>{{:name "ada"} {:grade "5"}} {"1" ""}\nNIL\nerror: students/none: not found\nerror: students/x=1: invalid argument\nerror: /db/school/students/ada: invalid argument\nerror: /db/school/ctl: already exists\nerror: enough\nerror: #h/nosuch/ask: not found\n<hash>{{:name "kate"}}'],
  ['echo close school >/db/ctl; hybase /sd/0/s3 school', '/db/school'], ['forth /sd/0/lib.fs', '11||\nada-11-Lovelace|\ngrace-11-Hopper|\nalan-12-Turing|\na/b, 5%\t7|\n5 25 <0> 12|ada|1 11|12|\n5 10\tLovelace|\none|\n../students/ada 1\tLovelace||\nerror -544 error -514 error -514 error -545 error 7 0 \n']];

// ---- The tool: the driver started, a database opened or made, by any of a file's names; /db in the namespace a shell makes
const TOOL_LINES = [
  ['ls -1 /db', 'ls: /db: not found'],
  ['hybase', null],
  ['ls -1 /db', 'ctl'],
  ['hybase /sd/0/school.hdb', '/db/school'],
  ['cd /sd/0; hybase school.hdb', '/db/school'],
  ['hybase ./school.hdb x', 'hybase: ./school.hdb: busy'],
  ['hybase none.hdb; echo $status', 'hybase: none.hdb: not found\n1'],
  ['hybase -m school.hdb y', 'hybase: school.hdb: already exists'],
  ['hybase -m mine.hdb; hybase -m /ram/tmp.1.hdb; cd /ram; hybase tmp.1.hdb', '/db/mine\n/db/tmp\n/db/tmp'],
  ['cd /; hybase', 'open school /sd/0/school.hdb\nopen mine /sd/0/mine.hdb\nopen tmp #fr/2/tmp.1.hdb'],
  ['hybase -m; hybase a b c; hybase -x', 'usage: hybase [-m] [file [name]]\nusage: hybase [-m] [file [name]]\nusage: hybase [-m] [file [name]]'],
  ['echo table t k:text >/db/tmp/ctl; ls -1 /db/tmp; ls -1 /ram', 'ctl\nask\nt/\nbin/\nlib/\ntmp.1.hdb'],
  ['rc -l', null], ['ls -1 /db', 'ctl\nschool/\nmine/\ntmp/'], ['ns | grep h', 'bind \'#h\' /db'],
];

// ---- Views and layers, by the kernel's binds: a question's folder somewhere else; and a database laid over another, which is only read
const VIEW_LINES = [
  ['start hybase 4; hybase /sd/0/school.hdb; s=/db/school/students; m=/db/mine/students', '/db/school'],
  ['bind $s/\'grade=11..\' /mnt; ls -1 /mnt; cat /mnt/:name,grade', 'ada\ngrace\nalan\nada\t11\ngrace\t11\nalan\t12'],
  ['echo grade=9 >>/mnt/ada; ls -1 /mnt; cat $s/ada:grade; echo grade=11 >>$s/ada; unmount /mnt', 'grace\nalan\n9'],
  ['hybase -m /sd/0/mine.hdb; cat /db/school/ctl >/db/mine/ctl; echo grade=1 >$m/ada; bind -b -c $m $s', '/db/mine'],
  ['cat $s/ada:grade $s/grace:grade; echo grade=2 >$s/new; ls -1 $m; echo --; ls -1 $s', '1\n11\nada\nnew\n--\nada\nnew\nada\nalan\ngrace\nkate'],
  // (A record changed: a copy of it made in the first)
  ['cp $s/grace /ram/g; echo grade=3 >>/ram/g; cp /ram/g $m/grace; cat $s/grace:grade $s/\'grade=1..:name,grade\'', '3\nada\t1\nnew\t2\ngrace\t3'],
  ['unmount $m $s; cat $s/ada:grade $s/grace:grade; ls -1 $s', '11\n11\nada\nalan\ngrace\nkate'],
];

// ---- /db from the PC, by exportfs: read, asked, changed, and a transaction
const from = names => ['db', 'school', ...names];
const p9Do = (names, mode, text, more = []) => [p9Walk(0, 23, from(names)), { what: names.join('/') + ' opened', send: { type: 'Topen', fid: 23, mode }, check: p9Want('Ropen') },
  { what: names.join('/') + ' written', send: { type: 'Twrite', fid: 23, offset: 0, data: Buffer.from(text) }, check: p9Want('Rwrite', r => r.count === text.length ? '' : r.count + ' bytes') }, ...more, p9Clunk(23)];
const DB_STEPS = () => [
  ...P9_HELLO,
  ...p9List(from([]), 'ctl ask marks students'), ...p9List(from(['students']), 'ada alan grace kate'), ...p9List(from(['students', 'grade=11']), 'ada grace'),
  ...p9Text(from(['students', 'ada']), 'name=ada\nsurname=Lovelace\ngrade=11\n'), ...p9Text(from(['students', 'grade=11..:name,grade']), 'ada\t11\ngrace\t11\nalan\t12\n'),
  p9Walk(0, 25, from(['students', 'bob']), 3), p9Walk(0, 25, from(['nosuch']), 2),
  ...p9Do(['ask'], N9.ORDWR, 'students/alan:surname', [{ what: 'the answer', send: { type: 'Tread', fid: 23, offset: 0, count: 100 }, check: p9Want('Rread', r => Buffer.from(r.data).toString() === 'Turing\n' ? '' : Buffer.from(r.data).toString()) }]),
  ...p9Do(['students', 'ada:grade'], N9.OWRITE, '10\n'), ...p9Text(from(['students', 'ada:grade']), '10\n'),
  p9Walk(0, 24, from(['new'])), { what: 'new opened', send: { type: 'Topen', fid: 24, mode: N9.OREAD }, check: p9Want('Ropen') },
  { what: 'its number', send: { type: 'Tread', fid: 24, offset: 0, count: 100 }, check: p9Want('Rread', r => Buffer.from(r.data).toString() === '1001\n' ? '' : Buffer.from(r.data).toString()) },
  ...p9Do(['1001', 'students', 'ada:grade'], N9.OWRITE, '12\n'), ...p9Text(from(['students', 'ada:grade']), '10\n'), ...p9Text(from(['1001', 'students', 'ada:grade']), '12\n'),
  ...p9Do(['1001', 'ctl'], N9.OWRITE, 'save\n'), ...p9Text(from(['students', 'ada:grade']), '12\n'), ...p9Do(['1001', 'students', 'ada:grade'], N9.OWRITE, '13\n'),
  p9Clunk(24), ...p9Text(from(['students', 'ada:grade']), '12\n'), p9Walk(0, 25, from(['1001']), 2),
];

// ---- The samples, on their card.  (The watcher reads the keys, so it's the one in front; q ends it)
const pause = n => '\u0100'.repeat(2 * n);
const SAMPLE_LINES = [
  ['hybase -m /sram/class.hdb', '/db/class'],
  ['basic /sd/0/sample/hybase/grades.bas', ' 1   ada Lovelace\n 2   alan Turing\n 3   grace Hopper\n 4   katherine Johnson\n\nada         9.50   9 10\nalan        8.25   7 9.5\ngrace       8.75   8.5 9\n\n9 and more:\nada Lovelace 9\nada Lovelace 10\ngrace Hopper 9\nalan Turing 9.5'],
  ['basic /sd/0/sample/hybase/grades.bas katherine 6.25 | head -9 | tail -4', 'ada         9.50   9 10\nalan        8.25   7 9.5\ngrace       8.75   8.5 9\nkatherine   6.25   6.25'],
  ['basic /sd/0/sample/hybase/grades.bas bob 1 | head -1; cat /db/class/marks/student=katherine:', 'There\'s no bob\n7\t../students/katherine\t6.25'],
  // (The link: a student renamed keeps the marks, one removed takes them along)
  ['cd /db/class/students; mv ada adah; rm alan; cat ../marks/:id,student.name,student.surname; cd /', '1\tadah\tLovelace\n2\tgrace\tHopper\n4\tadah\tLovelace\n5\tgrace\tHopper\n7\tkatherine\tJohnson'],
  ['basic /sd/0/sample/hybase/grades.bas | tail -3', 'adah Lovelace 9\nadah Lovelace 10\ngrace Hopper 9'],
  ['hybase -m /sram/lab.hdb', '/db/lab'],
  ['{sleep 8; forth /sd/0/sample/hybase/readings.fs 4; forth /sd/0/sample/hybase/readings.fs 2} &', null],
  ['hylang /sd/0/sample/hybase/watch.hl', null],
];
const SAMPLE_END = [['cat /db/lab/readings/:', null], ['echo end', 'end']];

// ---- An answer read a line at a time, as each language does: 500 short lines, in ticks; and two answers of long and short lines, their lines by
// turns, by HyForth's read-line, which reads past the line's end and goes back to it (the driver keeps what it made: have_text)
function lines() {
  const db = Database.create({ now: () => 0x7000 }), long = i => ('back\\slash ' + i + ' ').repeat(12).slice(0, i * 53 % 105);
  for (const l of ['table rows id:number turn:number', 'table texts id:number a:text b:text', 'index texts b']) db.command(l);
  db.load('rows', Array.from({ length: 500 }, (_, i) => i + '\t5\n').join(''));
  for (let i = 0; i < 300; i++) db.put('texts', BigInt(i), { ...(long(i) && { a: long(i) }), b: 'b' + i * 7 % 50 }, true);
  db.save();
  return db;
}
const LINE_ASKS = ['texts/:', 'texts/b=..:b,a'], LINE_ROOMS = [300, 638], LINE_MOST = [4, 15];     // (Seconds: a 2.0A's, a 1.8's)
const LINE_FILES = {
  'a.bas': 'INCLUDE "hybase.bas"\nDBOPEN "l"\nw = TIMER\nDBASK "rows/:turn"\nDO WHILE DBNEXT: n = n + 1: s = s + VAL(DBCOL$(1)): LOOP\nPRINT "sum"; s; n; "secs"; TIMER - w\nDBCLOSE\n'
    + 'w = TIMER: n = 0\nOPEN "/db/l/rows/:id" FOR INPUT AS #6\nDO UNTIL EOF(6): LINE INPUT #6, a$: n = n + 1: LOOP\nPRINT "last "; a$; n; "secs"; TIMER - w\n',
  'a.hl': '(use "hybase")\n(db-open "l")\n(def {n} 0)\n(def {s} 0)\n(def {t0} (ticks))\n(db-each (fn {r} {do (set! n (+ n 1)) (set! s (+ s (val (last r))))}) "rows/:turn")\n(print "sum" s n "secs" (/ (- (ticks) t0) 200))\n(db-close)\n',
  'a.fs': ['lib hydra lib hybase', 'variable n variable s', ': one evaluate s +! 1 n +! ;', 's" l" db-open', ": go sys-ticks ['] one s\" rows/:turn\" db-each sys-ticks swap - .\" sum \" s @ . n @ . .\" ticks \" u. cr ; go",
    'variable fa variable fb variable ga variable gb create buf 640 allot  variable room',
    ': line ( from to -- flag ) >r buf room @ rot read-line throw if buf swap r> write-line throw true else drop r> drop false then ;',
    ': both ( -- ) begin fa @ ga @ line fb @ gb @ line or 0= until ;',
    ': made ( c-addr u -- fid ) w/o create-file throw ;', ': asked ( c-addr u -- fid ) db-ask >r r@ write-file throw r> ;',
    ...LINE_ROOMS.map(n => LINE_ASKS.map((q, i) => 's" ' + q + '" asked f' + 'ab'[i] + ' ! s" /sd/0/' + 'ab'[i] + n + '" made g' + 'ab'[i] + ' !').join('\n') + '\n' + n + ' room ! sys-ticks both sys-ticks swap - .( by turns ticks ) u. cr'
      + '\n' + ['fa', 'fb', 'ga', 'gb'].map(v => ' ' + v + ' @ close-file throw').join('')),
    'db-close bye'].map(l => l + '\n').join(''),
};
const LINE_LINES = [['hybase /sd/0/l.hdb', '/db/l'], ['basic /sd/0/a.bas', null], ['hylang /sd/0/a.hl', null], ['forth /sd/0/a.fs', null], ['echo end', 'end']];
const BENCH_LINES = [['forth /sd/0/hybase.fs /sd/0 400', null], ['ls -1 /sd/0', 'hybase.fs']];

const files = f => ({ 'school.hdb': school().file(), ...Object.fromEntries(Object.entries(f).map(([n, t]) => [n, Buffer.from(t)])) });
module.exports = {
  tests: [
    {
      name: 'hybase-libs', what: 'HyBase\'s libraries: hybase.bas, hybase.hl and hybase.fs do the same things to a database: answers, changes, transactions, keys with anything in them, errors',
      init: 't_rc', cycles: 2000e6,
      get machine() { return { sd: [cardOf(0, 'hybasel0', files(LIB))], input: typed(LIB_LINES) }; },
      get expect() { return expected(LIB_LINES); },
    },
    {
      name: 'hybase-lines', what: 'HyBase: an answer read a line at a time by each language, in no more time than it should take; and two answers\' lines by turns, long and short, by a reader that goes back to each line\'s end',
      init: 't_rc', cycles: 2000e6,
      get machine() { const db = this.db = lines(); this.card = cardOf(0, 'hybasen0', { 'l.hdb': db.file(), ...Object.fromEntries(Object.entries(LINE_FILES).map(([n, t]) => [n, Buffer.from(t)])) }); return { sd: [this.card], input: typed(LINE_LINES) }; },
      expect: ['\n/db/l\n', '\nend\n'],
      check(m, out) {
        const f = [], said = out.replace(/\r/g, ''), most = LINE_MOST[clockOf(m) === 2 ? 0 : 1];
        const took = [...said.matchAll(/ (secs|ticks) +(\d+(?:\.\d+)?(?:\/\d+)?|\.\d+) *$/gm)].map(x => { const [a, b] = x[2].split('/'); return a / (b || 1) * (x[1] === 'ticks' ? TICK / 1000 : 1); });
        this.notes = ['in s: HyBASIC ' + took.slice(0, 2).join(', ') + '; hylang ' + took[2] + '; HyForth ' + took[3] + '; two by turns ' + took.slice(4).join(', ')];
        if (took.length !== 6 || (said.match(/sum +2500 +500 /g) || []).length !== 3 || !/^last 499 500 /m.test(said)) f.push('the sums, the last, or the times');
        took.slice(0, 4).forEach((s, i) => { if (!(s <= most)) f.push('reading ' + i + ' took ' + s + ' s, more than ' + most); });
        this.card.save();
        const v = new hydrafs.Volume(this.card.file);
        for (const n of LINE_ROOMS) LINE_ASKS.forEach((q, i) => { const e = v.tryWalk('ab'[i] + n); if (!e || v.read(e).toString('latin1') !== this.db.answer(q)) f.push(q + ', ' + n + ' at a time, isn\'t what it should be'); });
        return f;
      },
    },
    {
      name: 'hybase-bench', what: 'HyBase\'s benchmark for a real card (bench/hybase.fs), with 400 records: each of its times, and nothing left behind',
      init: 't_rc', cycles: 2000e6,
      get machine() { return { sd: [cardOf(0, 'hybasen1', { 'hybase.fs': fs.readFileSync(path.join(__dirname, '../../sdcard/bench/hybase.fs')) })], input: typed(BENCH_LINES) }; },
      get expect() { return expected([BENCH_LINES[1]]); },
      check(m, out) {
        const got = [...out.matchAll(/^(\S.*?) +(\d+) (?:s |ms) +(\d+) +(\d+) *\r?$/gm)].map(x => [x[1], ...x.slice(2).map(Number)]), at = clockOf(m) === 2 ? 2 : 3;
        this.notes = [got.map(g => g[0] + ' ' + g[1]).join('; ')];
        return got.length !== 8 ? [got.length + ' times, not 8'] : got.filter(g => g[1] > g[at]).map(g => g[0] + ': ' + g[1] + ', more than ' + g[at]);
      },
    },
    {
      name: 'hybase-tool', what: 'hybase: HyBase started and at /db, a database opened or made, by any of its file\'s names; what it refuses; /db in a new namespace',
      init: 't_rc', cycles: 800e6,
      get machine() { return { sd: [cardOf(0, 'hybaset0', files({}))], input: typed(TOOL_LINES) }; },
      get expect() { return expected(TOOL_LINES); },
    },
    {
      name: 'hybase-views', what: 'HyBase and binds: a question\'s folder bound somewhere is a view; a database\'s table laid over another\'s, records made in the first',
      init: 't_rc', cycles: 800e6,
      get machine() { return { sd: [cardOf(0, 'hybasev0', files({}))], input: typed(VIEW_LINES) }; },
      get expect() { return expected(VIEW_LINES); },
    },
    {
      name: 'hybase-9p', jsOnly: 'the 9P bridge runs on the emulator\'s clock', what: '/db from the PC, by exportfs: folders, questions, ask, a value changed, a transaction saved and one that isn\'t',
      init: 't_rc', cycles: 800e6,
      get machine() {
        this.p9 = p9Host(DB_STEPS());
        return { pcHost: this.p9.make(), sd: [cardOf(0, 'hybasep0', files({}))], input: '\u0101hybase /sd/0/school.hdb\r\u0101exportfs &\r' };
      },
      expect: ['\n9p-done\n'],
      check() { return this.p9.faults(); },
    },
    {
      name: 'hybase-samples', what: 'HyBase\'s samples (sdcard/sample/hybase): a class\'s marks in HyBASIC; a sensor\'s readings written by HyForth and shown as they come by hylang',
      init: 't_rc', cycles: 1500e6, sdcard: true,
      machine: { input: typed(SAMPLE_LINES) + pause(30) + 'q' + typed(SAMPLE_END) },
      get expect() { return expected([...SAMPLE_LINES.filter(l => !/watch/.test(l[0])), SAMPLE_END[1]]); },
      check(m, out) {
        const f = [], said = out.replace(/\r/g, ''), seen = [...said.matchAll(/^(\d\d:\d\d:\d\d) (\d\d(?:\.\d)?) #+$/gm)].map(x => x[1] + ' ' + (+x[2]).toFixed(1)), kept = [...said.matchAll(/^\d{4}-\d\d-\d\d (\d\d:\d\d:\d\d)\t(\d\d(?:\.\d)?)$/gm)].map(x => x[1] + ' ' + (+x[2]).toFixed(1));
        if (kept.length !== 6 || seen.join() !== kept.join()) f.push('shown ' + seen.join() + '; kept ' + kept.join());
        return f;
      },
    },
  ],
};
