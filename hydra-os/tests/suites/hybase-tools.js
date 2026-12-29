// ****************************************************************************
// hybase-tools.js - the tests of what's round HyBase (docs/design/plans/HYBASE.md, step 7): the tool hybase, the libraries in hylang,
// HyForth and HyBASIC, the samples, views and layers, and /db from the PC (../tests.js: the index)
'use strict';
const { Database } = require('../../pc/hybase.js');
const { cardOf, school } = require('./hybase.js');
const { typed, expected } = require('../lib/common.js');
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
const LIB_LINES = [['hybase /sd/0/school.hdb', '/db/school'], ['cp /sd/0/school.hdb /sd/0/s2; cp /sd/0/school.hdb /sd/0/s3', null], ['basic /sd/0/lib.bas', '11||\nada-11-Lovelace\ngrace-11-Hopper\nalan-12-Turing\na/b, 5%\t7\n 4 a/b, 5%||\n12ada\n11 12\n10\tLovelace\none\nerror: file not found\n\nerror: invalid argument\n\nerror: invalid argument\nerror: file already exists'],
  ['echo close school >/db/ctl; hybase /sd/0/s2 school', '/db/school'], ['hylang /sd/0/lib.hl', '11 NIL {"11" "Lovelace"}\n<hash>{{:name "ada"} {:surname "Lovelace"} {:grade "11"}}\n{{"ada" "11"} {"grace" "11"} {"alan" "12"}}\nada Lovelace\ngrace Hopper\nalan Turing\n{"a/b, 5%" "7"} {4 7}\na%2E%2Eb %2E 1%2F2 x%2A tab%09\n12 {{"ada"}}\nundone: no\n11 12\n:saved <hash>{{:name "ada"} {:grade "10"}}\n{{"one"}}\nerror: students/none: not found\nerror: students/x=1: invalid argument\nerror: /db/school/students/ada: invalid argument\nerror: /db/school/ctl: already exists\nerror: enough\nerror: #h/nosuch/ask: not found\n<hash>{{:name "kate"}}'],
  ['echo close school >/db/ctl; hybase /sd/0/s3 school', '/db/school'], ['forth /sd/0/lib.fs', '11||\nada-11-Lovelace|\ngrace-11-Hopper|\nalan-12-Turing|\na/b, 5%\t7|\n5 25 <0> 12|ada|1 11|12|\n5 10\tLovelace|\none|\nerror -544 error -514 error -514 error -545 error 7 0 \n']];

// ---- The tool: the driver started, a database opened or made, by any of a file's names; /db in the namespace a shell makes
const TOOL_LINES = [
  ['ls /db', 'ls: /db: not found'],
  ['hybase', null],
  ['ls /db', 'ctl'],
  ['hybase /sd/0/school.hdb', '/db/school'],
  ['cd /sd/0; hybase school.hdb', '/db/school'],
  ['hybase ./school.hdb x', 'hybase: ./school.hdb: busy'],
  ['hybase none.hdb; echo $status', 'hybase: none.hdb: not found\n1'],
  ['hybase -m school.hdb y', 'hybase: school.hdb: already exists'],
  ['hybase -m mine.hdb; hybase -m /ram/tmp.1.hdb; cd /ram; hybase tmp.1.hdb', '/db/mine\n/db/tmp\n/db/tmp'],
  ['cd /; hybase', 'open school /sd/0/school.hdb\nopen mine /sd/0/mine.hdb\nopen tmp #fr/2/tmp.1.hdb'],
  ['hybase -m; hybase a b c; hybase -x', 'usage: hybase [-m] [file [name]]\nusage: hybase [-m] [file [name]]\nusage: hybase [-m] [file [name]]'],
  ['echo table t k:text >/db/tmp/ctl; ls /db/tmp; ls /ram', 'ctl\nask\nt/\nbin/\nlib/\ntmp.1.hdb'],
  ['rc -l', null], ['ls /db', 'ctl\nschool/\nmine/\ntmp/'], ['ns | grep h', 'bind \'#h\' /db'],
];

// ---- Views and layers, by the kernel's binds: a question's folder somewhere else; and a database laid over another, which is only read
const VIEW_LINES = [
  ['start hybase 4; hybase /sd/0/school.hdb; s=/db/school/students; m=/db/mine/students', '/db/school'],
  ['bind $s/\'grade=11..\' /mnt; ls /mnt; cat /mnt/:name,grade', 'ada\ngrace\nalan\nada\t11\ngrace\t11\nalan\t12'],
  ['echo grade=9 >>/mnt/ada; ls /mnt; cat $s/ada:grade; echo grade=11 >>$s/ada; unmount /mnt', 'grace\nalan\n9'],
  ['hybase -m /sd/0/mine.hdb; cat /db/school/ctl >/db/mine/ctl; echo grade=1 >$m/ada; bind -b -c $m $s', '/db/mine'],
  ['cat $s/ada:grade $s/grace:grade; echo grade=2 >$s/new; ls $m; echo --; ls $s', '1\n11\nada\nnew\n--\nada\nnew\nada\nalan\ngrace\nkate'],
  // (A record changed: a copy of it made in the first)
  ['cp $s/grace /ram/g; echo grade=3 >>/ram/g; cp /ram/g $m/grace; cat $s/grace:grade $s/\'grade=1..:name,grade\'', '3\nada\t1\nnew\t2\ngrace\t3'],
  ['unmount $m $s; cat $s/ada:grade $s/grace:grade; ls $s', '11\n11\nada\nalan\ngrace\nkate'],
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
  ['basic /sd/0/sample/hybase/grades.bas', ' 1   ada Lovelace\n 2   alan Turing\n 3   grace Hopper\n 4   katherine Johnson\n\nada         9.50   9 10\nalan        8.25   7 9.5\ngrace       8.75   8.5 9\nkatherine    none'],
  ['basic /sd/0/sample/hybase/grades.bas katherine 6.25 | tail -4', 'ada         9.50   9 10\nalan        8.25   7 9.5\ngrace       8.75   8.5 9\nkatherine   6.25   6.25'],
  ['basic /sd/0/sample/hybase/grades.bas bob 1 | head -1; cat /db/class/marks/student=katherine:', 'There\'s no bob\n7\tkatherine\t6.25'],
  ['hybase -m /sram/lab.hdb', '/db/lab'],
  ['{sleep 8; forth /sd/0/sample/hybase/readings.fs 4; forth /sd/0/sample/hybase/readings.fs 2} &', null],
  ['hylang /sd/0/sample/hybase/watch.hl', null],
];
const SAMPLE_END = [['cat /db/lab/readings/:', null], ['echo end', 'end']];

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
