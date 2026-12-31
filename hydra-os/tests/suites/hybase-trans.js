// ****************************************************************************
// hybase-trans.js - the tests of HyBase's transactions (modules/hybase/change.s; docs/design/plans/HYBASE.md, step 6): new, the tree
// that's its own, save, and what's undone; against the PC's tool, and with the power cut (../tests.js: the index)
'use strict';
const { Database, escapeName, valueBytes, crc32 } = require('../../pc/hybase.js');
const { cardOf, school, many, MANY, TICK } = require('./hybase.js');
const { randomly, iors, sameAs, CHANGE_FS } = require('./hybase-write.js');
const { cutTest } = require('./hybase-cut.js');
const { dice } = require('../hybase.js');
const numref = require('../ref/numref.js');
const { typed, expected, clockOf } = require('../lib/common.js');
const hydrafs = require('../../../base/tools/hydrafs.js');

// ---- Random changes, some of them in transactions: b begins one, s saves it, u closes it (so what's not saved since is undone).
// randomly's, with lines for those put in; act.within: it isn't saved yet
function inGroups(seed, n, random = randomly) {
  const r = random(seed, n), { next, upTo, one } = dice(seed + 1000), lines = [], acts = [], want = [];
  let i = 0, left = 0, on = false;                          // (left: the changes till what's next)
  const add = (line, act, within) => { lines.push(line + ' now'); act.within = within; act.mark = line; acts.push(act); want.push(0); };
  const turn = () => {
    if (!on) { add('b', () => {}, true); on = true; }
    else if (next() < 0.6) { add('s', db => db.save(), false); if (next() < 0.6) { add('u', db => db.undo(), true); on = false; } }
    else { add('u', db => db.undo(), true); on = false; }
    left = on ? one([1, 3, 12, 40]) + upTo(4) : upTo(6);
  };
  for (const l of r.lines) {
    if (/^[ontdc]/.test(l)) while (left-- <= 0) turn();     // (Before a change begins)
    lines.push(l);
    if (/^[xdmc]/.test(l)) { const within = on, does = r.acts[i++], act = db => { does(db); if (!within) db.save(); }; act.within = within; acts.push(act); want.push(null); }
  }
  if (on) add('u', db => db.undo(), true);
  // What each gives, done in turn (randomly's own were worked out with nothing undone)
  const db = Database.open(r.start, { now: () => 0x5000 });
  acts.forEach((act, k) => { want[k] = r.does(() => act(db)); });
  return { ...r, db, lines, acts, want };
}
// (tv: new; cv: the ctl; pb, pn: what a name begins with)
const TRANS_FS = CHANGE_FS.replace(' cf write-file', ' cv @ write-file')
  .replace(/: path .*\n/, ['variable cv  cf cv !  0 value tv  create pb 20 allot  variable pn  s" /db/w/" dup pn ! pb swap move',
    ': path ( a u -- a u ) pb nb pn @ move  dup pn @ + nn !  nb pn @ + swap move  nb nn @ ;', ''].join('\n'))
  .replace(': one (', [': closed ( -- ) cv @ close-file note ;', ': its-ctl ( -- ) s" ctl" path r/w open-file note cv ! ;',
    ': begins ( a u -- ) 2drop closed  s" /db/w/new" r/o open-file throw to tv',
    '  pb 6 + 5 tv read-file note drop  [char] / pb 10 + c!  11 pn !  its-ctl done ;',
    ': saves ( a u -- ) 2drop s\\" save\\n" cv @ write-file note done ;',
    ': undoes ( a u -- ) 2drop closed  tv close-file note  6 pn !  its-ctl done ;', ': one ('].join('\n'))
  .replace('  >r 2drop r> endcase', '  [char] b of begins endof  [char] s of saves endof  [char] u of undoes endof\n  >r 2drop r> endcase');
const LINES = (banks, dev = 0) => [
  ['start hybase' + banks + '; mount \'#h\' /db; echo open w /sd/' + dev + '/w.hdb >/db/ctl; forth </sd/0/change.fs', null],
  ['echo changed $status; echo close w >/db/ctl; ls -1 /db', 'changed\nctl'],
];
const say = r => Buffer.from(r.lines.map(l => l + '\n').join(''), 'latin1');
function iorsAre(card, r, f, got = iors(card)) {
  const i = r.want.findIndex((w, i) => w !== got[i] && !(w && got[i]));   // (One that's wrong in two ways, what it's about undone: either)
  if (i >= 0) { let n = -1, at = 0; for (; at < r.lines.length; at++) if (/^[xdmcbsu]/.test(r.lines[at]) && ++n === i) break; f.push('change ' + i + ' of ' + got.length + ' gives ' + got[i] + ', not ' + r.want[i] + ': ' + JSON.stringify(r.lines.slice(Math.max(0, at - 5), at + 1))); }
  return f;
}
// What log should have said of them: put or drop, a line a record, in each save's turn
function logOf(r) {
  const lines = [], wait = []; let first = null, to = null, i = 0, wrote = false;
  const parts = l => { const at = l.slice(2).replace(/\/$/, ''), s = at.indexOf('/'); return [at.slice(0, s), at.slice(s + 1).split(':')[0]]; };
  // (As a folder lists it: a long one cut, its key's hash after it)
  const listed = n => { if (n.length < 32) return n; const key = decodeURIComponent(n), h = crc32(valueBytes(/^[a-z]/.test(key) ? key : numref.parse(key))); return n.slice(0, 22) + '~' + (h >>> 0).toString(16).toUpperCase().padStart(8, '0'); };
  const add = (what, [t, n]) => wait.push(what + ' ' + t + ' ' + listed(n));
  for (const l of r.lines) {
    const c = l[0];
    if (c === 'o' || c === 'n') { first = l; wrote = c === 'n'; continue; }
    if (c === 'w') { wrote = true; continue; }
    if (c === 't') { to = l; continue; }
    const act = r.acts[i], ok = !r.want[i]; i++;
    if (c === 'u') wait.length = 0;
    else if (ok) {
      if (c === 'x' && wrote) add('put', parts(first));
      if (c === 'd') add('drop', parts(l));
      if (c === 'm') { if (l.slice(2) !== to.slice(2)) add('drop', parts(to)); else add('drop', parts(to)); add('put', parts(l)); }
    }
    if (!act.within) lines.push(...wait.splice(0));
  }
  return lines;
}
// (0.5 and 1/2 are one record, whose name is as it was first written: both as a fraction)
const fraction = l => l.replace(/ (-?)([0-9]+)(?:\.([0-9]+)|%2F([0-9]+))$/, (_, sign, a, b, c) => {
  let n = BigInt(a + (b || '')), d = c ? BigInt(c) : 10n ** BigInt((b || '').length), x = n, y = d;
  while (y) [x, y] = [y, x % y];
  return ' ' + sign + n / x + '/' + d / x;
});
const LOGGED = [['start hybase; mount \'#h\' /db; echo open w /sd/0/w.hdb >/db/ctl; cat /db/w/log >/sd/0/log &', null],
  ['forth </sd/0/change.fs', null], ['echo changed $status; sleep 1; kill $apid; wait; echo close w >/db/ctl; ls -1 /db', 'changed\nctl']];
const logTest = (seed, changes) => ({
  name: 'hybase-log1', what: 'HyBase\'s log: ' + changes + ' random changes, most of them in transactions, some saved and some not: a line for each record of each save, in its turn, and no other',
  init: 't_rc', cycles: 3000e6,
  get machine() { const r = this.r = inGroups(seed, changes); this.card = cardOf(0, 'hybasel1', { 'w.hdb': r.start, changes: say(r), 'change.fs': Buffer.from(TRANS_FS) }); return { sd: [this.card], input: typed(LOGGED) }; },
  expect: ['changed\nctl\n%'],
  check() {
    const f = sameAs(this.card, 'w.hdb', this.r.db, iorsAre(this.card, this.r, [])), v = new hydrafs.Volume(this.card.file);
    const got = v.read(v.walk('log')).toString('latin1').split('\n').slice(0, -1).map(fraction), want = logOf(this.r).map(fraction), i = want.findIndex((l, i) => l !== got[i]);
    if (i >= 0 || got.length !== want.length) f.push('the log has ' + got.length + ' lines, not ' + want.length + '; line ' + i + ' is ' + JSON.stringify(got[i]) + ', not ' + JSON.stringify(want[i]) + ', after ' + JSON.stringify(got.slice(Math.max(0, i - 2), i)));
    this.notes = [want.length + ' lines'];
    return f;
  },
});
const randomTest = (n, seed, changes, banks, also = {}) => ({
  name: also.name || 'hybase-trans' + n, what: 'HyBase: ' + changes + ' random changes' + (also.what || '') + ', most of them in transactions, some saved and some not, against the PC\'s tool: the same errors, records and versions, and the file sound' + banks.replace(/ (.*)/, ' (a cache of $1 bank)'),
  init: 't_rc', cycles: 3000e6,
  get machine() { const r = this.r = inGroups(seed, changes, also.random); this.card = cardOf(0, 'hybaset' + n, { 'w.hdb': r.start, changes: say(r), 'change.fs': Buffer.from(TRANS_FS) }); return { sd: [this.card], input: typed(LINES(banks)) }; },
  get expect() { return expected(LINES(banks)).slice(1); },
  check() {
    const marks = c => this.r.acts.filter(a => a.mark === c).length;
    this.notes = [marks('b') + ' transactions, ' + marks('s') + ' saves'];
    return sameAs(this.card, 'w.hdb', this.r.db, iorsAre(this.card, this.r, []));
  },
});

// A card with little room left, or one that refuses some writes: a change that fails for that spoils its transaction, whose other
// changes, and saves, are refused till its end; one that isn't in any isn't done.  (The database is closed and opened again after a
// write refused, once the transaction's over)
const AGAIN_FS = TRANS_FS.replace('0= if to e', '0= if dup -560 = if 1 to io then to e').replace('throw 0 to e ;', 'throw 0 to e again ;')
  .replace('tv close-file note  6', 'tv close-file note  0 to tv  6').replace(': its-ctl ( -- )', ': its-ctl ( -- ) io if -1 cv ! exit then')
  .replace(': note (', ['0 value io', ': tell ( a u -- ) s" /db/ctl" w/o open-file throw >r r@ write-file drop r> close-file drop ;',
    ': again ( -- ) io tv 0= and if 0 to io cv @ close-file drop s" close w" tell s" open w /sd/1/w.hdb" tell', '  s" /db/w/ctl" r/w open-file throw cv ! then ;', ': note ('].join('\n'));
// (Of every 11 writes to it the last 1 to 4)
const OFTEN = () => { let w = 0; return op => op === 'w' && w++ % 11 >= 10 - Math.floor(w / 11) % 6 % 4 ? 'refuse' : 0; };
const spoiltTest = (name, seed, changes, error, fs, blocks, fault, what, banks = '', random = randomly) => ({
  name: 'hybase-trans-' + name, what: 'HyBase: random changes in transactions ' + what + ': one that can\'t be done spoils its transaction, which can\'t be saved, and nothing of it is left', init: 't_rc', cycles: 3000e6,
  get machine() {
    const r = this.r = inGroups(seed, changes, random);
    this.card = cardOf(0, 'hybaset' + name, { changes: say(r), 'change.fs': Buffer.from(fs) });
    this.other = cardOf(1, 'hybaseu' + name, { 'w.hdb': r.start }, blocks);
    if (fault) this.other.fault = fault();
    return { sd: [this.card, this.other], input: typed(LINES(banks, 1)) };
  },
  get expect() { return expected(LINES(banks, 1)).slice(1); },
  check() {
    const { r } = this, f = [], got = iors(this.card), db = Database.open(r.start, { now: () => 0x5000 });
    let spoilt = false, n = 0, lost = 0;
    if (got.length !== r.acts.length) f.push(got.length + ' changes, not ' + r.acts.length);
    r.acts.forEach((act, i) => {
      if (f.length >= 5) return;
      const on = act.within && act.mark !== 'u' || act.mark === 's';
      if (act.mark === 'u') spoilt = false;
      if (spoilt) { lost++; if (!got[i]) f.push('change ' + i + ' was done in a transaction that was spoilt'); return; }
      if (got[i] === error) { n++; spoilt = on; return; }
      const w = r.does(() => act(db));
      if (!w !== !got[i]) f.push('change ' + i + ' gives ' + got[i] + ', not ' + w);
    });
    this.notes = [n + ' of ' + got.length + ' couldn\'t be done, ' + lost + ' refused after them'];
    if (n < 10 || lost < 20) f.push('too few to tell');
    return sameAs(this.other, 'w.hdb', db, f);
  },
});

// ---- By the shell: who sees what, and what's refused.  A block that reads new is a transaction for as long as it runs.  Each is a
// program on the card, a command a line, for rc: [its lines, what they say]
const S = '/db/s/students/', X = n => '/db/s/' + n + '/students/', TRANS = [
  [['ls -1 /db/s', 'ls -l1 /db/s/new'], 'ctl\nask\nmarks/\nstudents/\n--r--r--r-- h-        5 2000-01-01 01:08 /db/s/new'],
  // Its number, the next each time; its tree's there as long as it's open, and isn't listed
  [['cat /db/s/new', 'cat /db/s/new', 'ls -1 /db/s/1002', '{', 'cat', 'ls -1 /db/s/1003', 'ls -l1 /db/s/1003/students', 'ls -1 /db/s/1002', 'ls -1 /db/s', '} </db/s/new', 'ls -1 /db/s/1003'], '1001\n1002\nls: /db/s/1002: not found\n1003\nctl\nask\nmarks/\nstudents/\n--rw-rw-rw- h-       35 2000-01-01 05:41 ada\n--rw-rw-rw- h-       34 2000-01-01 05:41 alan\n--rw-rw-rw- h-       35 2000-01-01 05:41 grace\n--rw-rw-rw- h-       10 2000-01-01 05:41 kate\nls: /db/s/1002: not found\nctl\nask\nmarks/\nstudents/\nls: /db/s/1003: not found'],
  // What's changed in it is its own till it's saved; what isn't is undone at its end
  [['{', 'cat', 'echo grade=99 >>' + X(1004) + 'ada', 'rm ' + X(1004) + 'alan', 'echo >' + X(1004) + 'zoe', 'for(i in ' + X(1004) + ' ' + S + ') cat $i^:name,grade', '} </db/s/new', 'cat ' + S + ':name,grade'], '1004\nada\t99\ngrace\t11\nkate\t\nzoe\t\nada\t11\nalan\t12\ngrace\t11\nkate\t\nada\t11\nalan\t12\ngrace\t11\nkate\t'],
  [['{', 'cat', 'echo grade=98 >>' + X(1005) + 'ada', 'echo save >/db/s/1005/ctl', 'cat ' + S + 'ada:grade', 'echo grade=97 >>' + X(1005) + 'ada', 'cat ' + X(1005) + 'ada:grade ' + S + 'ada:grade', '} </db/s/new', 'cat ' + S + 'ada:grade'], '1005\n98\n97\n98\n98'],
  // Nobody else changes it meanwhile, or begins another; a save's a transaction's
  [['{', 'cat', 'echo grade=1 >>' + S + 'ada', 'echo >' + S + 'zed', 'rm ' + S + 'ada', 'mv ' + S + 'ada ' + S + 'eve', 'echo drop marks >/db/s/ctl', 'echo save >/db/s/ctl', 'cat /db/s/new', 'echo close s >/db/ctl', 'cat ' + S + 'ada:grade', '} </db/s/new', 'echo save >/db/s/ctl'], '1006\nrc: /db/s/students/ada: busy\nrc: /db/s/students/zed: busy\nrm: /db/s/students/ada: busy\nmv: /db/s/students/ada: busy\nrc: /db/s/ctl: busy\nrc: /db/s/ctl: busy\ncat: /db/s/new: busy\necho: write error: busy\n98\necho: write error: invalid argument'],
  [['{cat /db/s/new} >>' + S + 'ada', '{', 'cat', 'echo save now >/db/s/1007/ctl', 'echo >/db/s/new', 'echo >/db/s/1007', 'rm /db/s/new', 'mkdir /db/s/1007/x', 'ls -1 /db/s/1007/new /db/s/01007 /db/s/1007/1007 /db/s/11007', '} </db/s/new'], 'cat: /db/s/new: busy\n1007\necho: write error: invalid argument\nrc: /db/s/new: not allowed\nrc: /db/s/1007: is a directory\nrm: /db/s/new: not allowed\nmkdir: /db/s/1007/x: not allowed\nls: /db/s/1007/new: not found\nls: /db/s/01007: not found\nls: /db/s/1007/1007: not found\nls: /db/s/11007: not found'],
  // Tables in one; a line of its ctl that's wrong spoils nothing
  [['{', 'cat', 'for(c in \'table t k:text n:number\' \'index t n\' \'index t m\' \'table t k:text\' \'column t m:text\') echo $c >/db/s/1008/ctl', 'echo n=1/2 >/db/s/1008/t/half', 'ls -1 /db/s/t /db/s/1008/t', 'echo save >/db/s/1008/ctl', 'cat /db/s/t/:', '} </db/s/new'], '1008\necho: write error: invalid argument\necho: write error: already exists\nls: /db/s/t: not found\nhalf\nhalf\t1/2\t'],
  // One that's killed leaves nothing
  [['{', 'cat', 'echo grade=3 >' + X(1009) + 'ada', 'echo grade=3 >' + X(1009) + 'kate', 'sleep 1000', '} </db/s/new &', 'sleep 1', 'cat ' + X(1009) + 'ada: ' + S + 'ada:', 'echo x >' + S + 'zed', 'kill $apid', 'wait', 'cat ' + S + 'ada: ' + X(1009) + 'ada:', 'echo grade=4 >' + S + 'new', 'cat ' + S + 'new:'], '1009\nada\t\t3\nada\tLovelace\t98\nrc: /db/s/students/zed: busy\nada\tLovelace\t98\ncat: /db/s/1009/students/ada:: not found\nnew\t\t4'],
  // A program that knows nothing of it, in one: its tree's bound over the real one
  [['{', 'cat', 'rc /sd/0/in', 'cat ' + S + ':name,grade', 'rc /sd/0/out', '} </db/s/new', 'cat ' + S + ':name,grade'], '1010\nada\t50\nalan\t50\ngrace\t50\nkate\t50\nnew\t50\nada\t98\nalan\t12\ngrace\t11\nkate\t\nnew\t4\nada\t50\nalan\t50\ngrace\t50\nkate\t50\nnew\t50'],
  // Two databases' at once
  [['echo make m /sd/0/m.hdb >/db/ctl', 'echo table t k:text >/db/m/ctl', '{', 'cat', '{', 'cat', 'echo >/db/m/1012/t/a', 'echo save >/db/m/1012/ctl', 'rm ' + X(1011) + 'ada', 'ls -1 /db/m/t', '} </db/m/new', 'ls -1 /db/m/1012', '} </db/s/new', 'ls -1 /db/m/t ' + S], '1011\n1012\na\nls: /db/m/1012: not found\na\nada\nalan\ngrace\nkate\nnew'],
  // A table whose design it's changed, read by turns
  [['{', 'cat', 'echo column students v:text >/db/s/1013/ctl', 'cat ' + X(1013) + 'kate: ' + S + 'kate: ' + X(1013) + 'kate: ' + S + 'kate:v', '} </db/s/new'], '1013\nkate\t\t50\t\nkate\t\t50\nkate\t\t50\t\ncat: /db/s/students/kate:v: invalid argument'],
  [['echo close s >/db/ctl', 'echo close m >/db/ctl', 'ls -1 /db'], 'ctl'],
];
const TRANS_FILES = {
  in: 'bind /db/s/1010 /db/s\nrc /sd/0/up\ncat /db/s/students/:name,grade\n', out: 'bind /db/s/1010 /db/s\necho save >/db/s/ctl\n', up: 'for(i in /db/s/students/*) echo grade=50 >>$i\n',
  ...Object.fromEntries(TRANS.map(([l], i) => ['n' + i, l.join('\n') + '\n'])),
};
const NEW_LINES = [['start hybase; mount \'#h\' /db; echo open s /sd/0/s.hdb >/db/ctl', null], ...TRANS.map(([, says], i) => ['rc /sd/0/n' + i, says])];

// ---- Many records at once: TABLE/:COLUMN,... written, a line a record
const BULK_FILES = {
  // (Keys anywhere among them, one there already, columns left out, escapes, a line with nothing, a CR LF, no new line at the end)
  a: 'zoe\t7\nada\t\n\nx\\ty\t1/2\r\nsue\nkate\t8', b: '3\tann\n4\tbob\\nby\n3\tcat\n', bad: 'one\t1\ntwo\ttwo\nthree\t3\n',
  nokey: 'q\t1\n\t2\n', more: 'q\t1\t2\n', long: 'q\t1\n' + 'k'.repeat(64) + '\t1\n', k63: 'k'.repeat(63) + '\t1\n',
  up: 'cat /sd/0/a >/db/s/students/:name,grade\ncat /db/s/students/:name,grade\n',
};
const BULK = [
  [['cat /sd/0/a >' + S + ':name,grade', 'cat ' + S + ':', 'cat ' + S + 'grade=7..8:name', 'cat /sd/0/b >' + S + ':grade,name', 'cat ' + S + ':', 'ls -lU ' + S + ':name,grade ' + S + ':grade ' + S + 'grade=1:name'], 'ada\tLovelace\t\nalan\tTuring\t12\ngrace\tHopper\t11\nkate\t\t8\nsue\t\t\nx\\ty\t\t1/2\nzoe\t\t7\nzoe\nkate\nada\tLovelace\t\nalan\tTuring\t12\nann\t\t3\nbob\\nby\t\t4\ncat\t\t3\ngrace\tHopper\t11\nkate\t\t8\nsue\t\t\nx\\ty\t\t1/2\nzoe\t\t7\n--rw-rw-rw- h-       71 2000-01-01 00:00 /db/s/students/:name,grade\n--r--r--r-- h-       22 2000-01-01 00:00 /db/s/students/:grade\n--r--r--r-- h-        0 2000-01-01 00:00 /db/s/students/grade=1:name'],
  // One that's wrong, and none is done; what can't be written so
  [['for(i in bad nokey more long) cat /sd/0/$i >' + S + ':name,grade', 'cat ' + S + 'none:', 'ls -1 ' + S, 'cat /sd/0/k63 >' + S + ':name,grade', 'ls -1 ' + S + 'grade=1', 'rm ' + S + 'k*', 'for(i in :grade :surname grade=1:name grade=1:) echo x >' + S + '$i', 'echo x >/db/s/none/:'], 'cat: write error: invalid argument\ncat: write error: invalid argument\ncat: write error: invalid argument\ncat: write error: too big\ncat: /db/s/students/none:: not found\nada\nalan\nann\nbob%0Aby\ncat\ngrace\nkate\nsue\nx%09y\nzoe\nkkkkkkkkkkkkkkkkkkkkkk~EAD2A410\nrc: /db/s/students/:grade: not allowed\nrc: /db/s/students/:surname: not allowed\nrc: /db/s/students/grade=1:name: not allowed\nrc: /db/s/students/grade=1:: not allowed\nrc: /db/s/none/:: not found'],
  // While it's open nobody else changes it, and they see what it was; a cat of one is another's
  [['{', 'echo grade=1 >>' + S + 'ada', 'cat /db/s/new', 'echo x >/db/s/marks/:', 'echo amy >[1=3]', 'cat ' + S + 'amy: >[1=2]', '} >[3]' + S + ':', 'cat ' + S + 'amy:', 'cat ' + S + ': >/ram/t', 'echo table t name:text s:text g:number >/db/s/ctl', 'cp /ram/t /db/s/t/:', 'cat /db/s/t/: >/ram/u', 'cmp /ram/t /ram/u', 'echo same $status'], 'rc: /db/s/students/ada: busy\ncat: /db/s/new: busy\nrc: /db/s/marks/:: busy\ncat: /db/s/students/amy:: not found\namy\t\t\nsame'],
  // In a transaction, more than one of them; a wrong line's is what's lost
  [['cat /db/s/log >/ram/l &', '{', 'cat', 'cat /sd/0/bad >' + X(1001) + ':name,grade', 'cat ' + X(1001) + 'three: ' + X(1001) + 'one:', 'echo 5 >/db/s/1001/marks/:id', 'echo x >' + S + ':name', 'echo save >/db/s/1001/ctl', '} </db/s/new', 'cat ' + S + 'one: /db/s/marks/:', 'echo zed >' + S + ':name', 'cat /sd/0/bad >' + S + ':name,grade', 'sleep 1', 'kill $apid', 'wait', 'cat /ram/l'], '1001\ncat: write error: invalid argument\ncat: /db/s/1001/students/three:: not found\none\t\t1\nrc: /db/s/students/:name: busy\none\t\t1\n-3\tgrace\t1/3\n1\tada\t9.5\n2\talan\t8\n5\t\t\n10\tada\t10\ncat: write error: invalid argument\nput students one\nput marks 5\nput students zed'],
  [['echo close s >/db/ctl', 'ls -1 /db'], 'ctl'],
];
const BULK_LINES = [['start hybase; mount \'#h\' /db; echo open s /sd/0/s.hdb >/db/ctl', null], ...BULK.map(([, says], i) => ['rc /sd/0/n' + i, says])];

// ---- An index being made: others go on reading, and nobody changes it.  (many's table; its town has no index)
const IX = [
  // Asked meanwhile, again and again: answers all the time, none of them the index's
  [['date >/ram/d0', 'echo index people town >/db/m/ctl &', 'sleep 1', 'cat /db/m/people/7:name', 'cat /db/m/ctl', 'echo grade=1 >>/db/m/people/7', 'echo index people name >/db/m/ctl', 'cat /db/m/new',
    'echo 1 >/ram/n', 'forth </sd/0/ask.fs', 'echo', 'wait', 'cat /db/m/ctl', 'cat \'/db/m/people/town=a town called 5:id\' | wc -l', 'echo grade=7 >>/db/m/people/7', 'cat /db/m/people/7'], 'person-433\ntable edges n:number\ntable people id:number name:text town:text grade:number\nindex people grade\nrc: /db/m/people/7: busy\nrc: /db/m/ctl: busy\ncat: /db/m/new: busy\nwithin 4 s: -1 \n\ntable edges n:number\ntable people id:number name:text town:text grade:number\nindex people town\nindex people grade\n     51\nid=7\nname=person-433\ntown=a town called 23\ngrade=7'],
  // Given up: nothing of it's left
  [['echo index people name >/db/m/ctl &', 'sleep 1', 'echo grade=8 >>/db/m/people/7', 'kill -i $apid', 'sleep 1', 'echo grade=9 >>/db/m/people/7', 'cat /db/m/people/7:grade', 'cat /db/m/ctl'], 'rc: /db/m/people/7: busy\n9\ntable edges n:number\ntable people id:number name:text town:text grade:number\nindex people town\nindex people grade'],
  [['echo index people name >/db/m/ctl &', 'sleep 2', 'kill $apid', 'wait', 'echo grade=10 >>/db/m/people/7', 'cat /db/m/people/7:grade', 'echo index edges n >/db/m/ctl', 'tail -1 /db/m/ctl'], '10\necho: write error: already exists\nindex people grade'],
  // (Lines after an index's in one write.)  In a transaction: seen there when it's made; given up half way, it's spoiled
  [['cat /sd/0/more >/db/m/ctl', 'cat /db/m/notes/:', '{', 'cat', 'echo a=x >/db/m/1001/notes/2', 'echo index notes b >/db/m/1001/ctl', 'echo index notes a >/db/m/1001/ctl', 'cat /db/m/1001/notes/a=x: /db/m/notes/a=x:', 'echo save >/db/m/1001/ctl',
    'echo index people name >/db/m/1001/ctl &', 'sleep 30', 'echo a=y >/db/m/1001/notes/3', 'echo save >/db/m/1001/ctl', 'cat /db/m/1001/ctl', 'kill -i $apid', 'sleep 1', 'echo a=y >/db/m/1001/notes/3', 'echo save >/db/m/1001/ctl', '} </db/m/new', 'cat /db/m/notes/:', 'cat /db/m/ctl'], '1001\n2\tx\t\nrc: /db/m/1001/notes/3: busy\necho: write error: busy\ntable edges n:number\ntable notes id:number a:text b:text\nindex notes a\nindex notes b\ntable people id:number name:text town:text grade:number\nindex people town\nindex people grade\nrc: write error: interrupted\necho: write error: interrupted\n2\tx\t\ntable edges n:number\ntable notes id:number a:text b:text\nindex notes a\nindex notes b\ntable people id:number name:text town:text grade:number\nindex people town\nindex people grade'],
  // new closed in the middle of it; a line that doesn't end
  [['{', 'cat', 'echo index people name >/db/m/1002/ctl &', 'sleep 6', '} </db/m/new', 'wait', 'echo -n index notes id >/db/m/ctl', 'echo -n drop notes a >/db/m/ctl', 'echo -n index notes a >/db/m/ctl', 'tail -2 /db/m/ctl', 'echo close m >/db/ctl', 'ls -1 /db'], '1002\nrc: write error: already exists\nindex people town\nindex people grade\nctl'],
];
const IX_FILES = {
  more: 'table notes id:number a:text b:text\nindex notes a\nindex notes b\ndrop notes a\ndrop notes b\n',
  'ask.fs': 'lib hydra lib file\ncreate ab 100 allot  variable n  variable most\n: one s" /db/m/people/4321:grade" r/o open-file throw >r ab 100 r@ read-file throw drop r> close-file throw ;\n: turn sys-ticks one sys-ticks swap - most @ max most !  1 n +! ;\n: turns begin turn n @ 100 = until ; turns  .( within 4 s: ) most @ 800 < . cr\nbye\n',
  ...Object.fromEntries(IX.map(([l], i) => ['n' + i, l.join('\n') + '\n'])),
};
const IX_LINES = [['start hybase; mount \'#h\' /db; echo open m /sd/0/m >/db/ctl', null], ...IX.map(([, says], i) => ['rc /sd/0/n' + i, says])];

// How long 5,000 records take: into an empty table, then the same in one with two indexes; the budgets in s, a 2.0A's and a 1.8's
const LOADS = [['p', 60, 240], ['q', 180, 720]];
const LOAD_FS = ['lib hydra lib shell lib facility', ': secs time&date drop drop drop drop 60 * + ;', ': in ( a u -- ) secs >r sys-ticks >r sh drop sys-ticks r> - ." ticks " u. secs r> - 3600 + 3600 mod u. cr ;', ...LOADS.map(([t]) => 's" cat /sd/0/all >/db/w/' + t + '/:" in'), 'bye'].map(l => l + '\n').join('');
const LOAD_LINES = [['start hybase; mount \'#h\' /db; echo make w /sd/0/w.hdb >/db/ctl; cat /sd/0/design >/db/w/ctl; forth </sd/0/load.fs', null], ['echo done $status', null]];
const loadDesign = db => { const t = db.design().find(l => l.startsWith('table people')); return [...LOADS.map(([n]) => t.replace('people', n)), 'index q grade', 'index q town']; };

// ---- The log, by the shell and in the languages.  (l: a cat of it that's going on, its lines looked at a second later)
const LOG = [
  [['ls -l1 /db/s/log', 'echo x >/db/s/log', 'ls -1 /db/s/1001/log', 'cat /db/s/log >/ram/l &', 'sleep 1', 'echo grade=9 >' + S + 'basil', 'echo 10 >' + S + 'basil:grade', 'touch ' + S + 'ada', 'mv ' + S + 'basil ' + S + 'a%2Fb', 'rm ' + S + 'kate', 'echo 1 >/db/s/marks/0.5:mark',
    'echo age=1 >' + S + 'ada', 'cp ' + S + 'ada /ram/a', 'for(c in \'table t k:text\' \'index t k\' \'column t v:number\' \'drop t v\' \'index t v\') echo $c >/db/s/ctl', 'echo >/db/s/t/one', 'echo drop t >/db/s/ctl', 'sleep 1', 'kill $apid', 'wait', 'cat /ram/l'], '--r--r--r-- h-        0 2000-01-01 01:08 /db/s/log\nrc: /db/s/log: not allowed\nls: /db/s/1001/log: not found\necho: write error: invalid argument\necho: write error: already exists\necho: write error: not found\nput students basil\nput students basil\nput students ada\ndrop students basil\nput students a%2Fb\ndrop students kate\nput marks 0.5\nput t one\ndrop t'],
  // A transaction's, all at its save; none of what's undone
  [['cat /db/s/log >/ram/l &', 'sleep 1', '{', 'cat', 'echo grade=1 >' + X(1001) + 'ada', 'rm ' + X(1001) + 'alan', 'sleep 1', 'cat /ram/l', 'echo --', 'echo save >/db/s/1001/ctl', 'sleep 1', 'cat /ram/l', 'echo --', 'rm ' + X(1001) + 'grace', '} </db/s/new', 'echo >' + S + 'end', 'sleep 1', 'kill $apid', 'wait', 'cat /ram/l'], '1001\n--\nput students ada\ndrop students alan\n--\nput students ada\ndrop students alan\nput students end'],
  // Begun in the middle of one: what it had changed already is lost
  [['{', 'cat', 'echo grade=2 >' + X(1002) + 'ada', 'cat /db/s/log >/ram/l &', 'sleep 1', 'echo grade=2 >' + X(1002) + 'grace', 'echo save >/db/s/1002/ctl', 'echo grade=3 >' + X(1002) + 'end', 'echo save >/db/s/1002/ctl', '} </db/s/new', 'sleep 1', 'kill $apid', 'wait', 'cat /ram/l'], '1002\nlost\nput students end'],
  // The languages, each told by an event of its own
  [['basic </sd/0/log.bas'], 'told: put students basil\ntold: drop students basil'],
  [['hylang /sd/0/log.hl'], 'told: put students hyla\ntold: drop students hyla'],
  [['forth </sd/0/log.fs', 'echo'], '0 put students fort\ndrop students fort\n'],
  // Closed, its bank's given back; more than there's room for
  [['forth </sd/0/lost.fs', 'echo', 'echo close s >/db/ctl', 'ls -1 /db'], '1500 lost-1 lost-1 0 0 lost 0 opened\nctl'],
];
const LOG_FILES = {
  'log.bas': '10 OPEN "/db/s/log" FOR INPUT AS #1\n20 ON INPUT(#1) GOSUB 90: INPUT(#1) ON\n30 SHELL "echo grade=9 >/db/s/students/basil"\n40 SHELL "rm /db/s/students/basil"\n50 IF n < 2 THEN SLEEP 1: GOTO 50\n60 CLOSE #1: END\n90 LINE INPUT #1, l$: PRINT "told: "; l$: n = n + 1: RETURN\nRUN\nSYSTEM\n',
  'log.hl': '(use "events")\n(def {n} 0)\n(def {told} (fn {s data} {do (print "told:" (read-line s)) (def {n} (+ n 1)) (if (== n 2) (stop-events) NIL)}))\n(def {f} (open "/db/s/log" :read))\n(on f :ready told)\n(sh "echo grade=8 >/db/s/students/hyla; rm /db/s/students/hyla")\n(run-events)\n(close f)\n',
  'log.fs': 'lib hydra lib file lib shell lib events\ns" /db/s/log" r/o open-file throw constant f  variable n\n: told ( file n -- ) nip ev-buf swap type  1 n +!  n @ 2 = if stop-events then ;\n\' told f ev-ready on-event\n: a s" echo grade=7 >/db/s/students/fort; rm /db/s/students/fort" sh ;\na . 3000 run-events-for\nbye\n',
  // (Lines of 44 bytes: 1,500 of them in ten saves, each read after its save; then a save of more than 8K; then two that are, together; then one, and more that isn't saved)
  'lost.fs': ['lib hydra lib file lib string',
    's" /db/s/log" r/o open-file throw constant f  s" /db/s/new" r/o open-file throw constant t',
    'create b 80 allot  b 10 t read-file throw drop  s" /db/s/1003/ctl" w/o open-file throw constant c  variable good',
    ': k s" /db/s/1003/students/abcdefghijklmnopqrstuvwxyz0123" ;  : ones 0 do k w/o create-file throw close-file throw loop ;',
    ': save s\\" save\\n" c write-file throw ;  : line b 80 f read-line throw drop b swap ;',
    ': same? line s" put students abcdefghijklmnopqrstuvwxyz0123" compare 0= ;',
    ': turns 10 0 do 150 ones save 150 0 do same? 1 and good +! loop loop good @ . ; turns',
    ': lost? line type 1 ones save same? . ;  200 ones save lost?  100 ones save 100 ones save lost?',
    '\\ (Written over by a change that\'s undone)',
    '100 ones save 150 ones  c close-file .  t close-file .  line type space  f close-file .',
    '\\ (More times than there are banks)',
    ': opens 60 0 do s" /db/s/log" r/o open-file throw close-file throw loop ; opens .( opened)',
    'bye'].map(l => l + '\n').join(''),
  ...Object.fromEntries(LOG.map(([l], i) => ['n' + i, l.join('\n') + '\n'])),
};
const LOG_LINES = [['start hybase; mount \'#h\' /db; echo open s /sd/0/s.hdb >/db/ctl', null], ...LOG.map(([, says], i) => ['rc /sd/0/n' + i, says])];

module.exports = {
  inGroups, randomTest, spoiltTest, TRANS_FS,
  tests: [
    {
      name: 'hybase-index', what: 'HyBase: an index made of 5,000 records while others ask and are answered; nobody else changes the database meanwhile; given up, or in a transaction',
      init: 't_rc', cycles: 3000e6,
      get machine() { this.card = cardOf(0, 'hybaseb2', { m: many().file(), ...Object.fromEntries(Object.entries(IX_FILES).map(([n, t]) => [n, Buffer.from(t)])) }); return { sd: [this.card], input: typed(IX_LINES) }; },
      get expect() { return expected(IX_LINES).slice(1); },
    },
    {
      name: 'hybase-load', what: 'HyBase: how long 5,000 records written at once take, into a table and into one with two indexes, and as the PC\'s tool has them',
      init: 't_rc', cycles: 3000e6,
      get machine() {
        const db = many(); this.all = db.answer('people/:'); this.design = loadDesign(db);
        this.card = cardOf(0, 'hybaseb1', { all: Buffer.from(this.all, 'latin1'), design: Buffer.from(this.design.map(l => l + '\n').join('')), 'load.fs': Buffer.from(LOAD_FS) });
        return { sd: [this.card], input: typed(LOAD_LINES) };
      },
      expect: ['\ndone\n'],
      check(m, out) {
        const f = [], db = Database.create({ now: () => 0x5000 }), s = [...out.matchAll(/^ticks (\d+) (\d+)/gm)].map(x => { const t = +x[1] * TICK / 1000, all = 65536 * TICK / 1000; return t + all * Math.round((x[2] - t) / all); });
        LOADS.forEach(([, a, b], i) => { const most = clockOf(m) === 2 ? a : b; if (!(s[i] <= most)) f.push(s[i] + ' s, more than ' + most); });
        this.notes = ['in s: ' + s.join(', ')];
        for (const l of this.design) db.command(l);
        for (const [t] of LOADS) for (const l of this.all.split('\n').slice(0, -1)) {
          const v = l.split('\t'), cols = db.tables.get(t).columns, given = {};
          cols.forEach((c, i) => { if (i) given[c.name] = !v[i] ? null : c.kind ? numref.parse(v[i]) : v[i]; });
          db.put(t, cols[0].kind ? numref.parse(v[0]) : v[0], given, true);
        }
        return sameAs(this.card, 'w.hdb', db, f);
      },
    },
    {
      name: 'hybase-bulk', what: 'HyBase: many records written at once, a line each, to TABLE/:COLUMN,...: made and changed, saved together or not at all, in a transaction and out of one, and a table copied so',
      init: 't_rc', cycles: 600e6,
      get machine() { this.card = cardOf(0, 'hybaseb0', { 's.hdb': school().file(), ...Object.fromEntries([...Object.entries(BULK_FILES), ...BULK.map(([l], i) => ['n' + i, l.join('\n') + '\n'])].map(([n, t]) => [n, Buffer.from(t)])) }); return { sd: [this.card], input: typed(BULK_LINES) }; },
      get expect() { return expected(BULK_LINES).slice(1); },
    },
    {
      name: 'hybase-log', what: 'HyBase\'s log: what\'s changed, by the shell: records, tables, a transaction\'s all at its save; an event on it in HyBASIC, hylang and HyForth; one that falls behind told so',
      init: 't_rc', cycles: 900e6,
      get machine() { this.card = cardOf(0, 'hybasel0', { 's.hdb': school().file(), ...Object.fromEntries(Object.entries(LOG_FILES).map(([n, t]) => [n, Buffer.from(t)])) }); return { sd: [this.card], input: typed(LOG_LINES) }; },
      get expect() { return expected(LOG_LINES).slice(1); },
    },
    {
      name: 'hybase-new', what: 'HyBase\'s transactions by the shell: new\'s number, its tree, what others see and are refused, save, tables made in one, one that\'s killed, a program run in one by a bind, two databases\' at once',
      init: 't_rc', cycles: 600e6,
      get machine() { this.card = cardOf(0, 'hybaset0', { 's.hdb': school().file(), ...Object.fromEntries(Object.entries(TRANS_FILES).map(([n, t]) => [n, Buffer.from(t)])) }); return { sd: [this.card], input: typed(NEW_LINES) }; },
      get expect() { return expected(NEW_LINES).slice(1); },
    },
    logTest(26, 700),
    randomTest(1, 21, 1500, ''),
    randomTest(2, 22, 1000, ' 1'),
    spoiltTest('full', 24, 1650, 'E_NOSPC', TRANS_FS, 8 * 1024, null, 'on a card with room for some of them'),
    spoiltTest('refused', 25, 700, 'E_MEDIA', AGAIN_FS, undefined, OFTEN, 'on a card that refuses some of the writes (a cache of 1 bank)', ' 1'),
    cutTest(3, 23, 420, '', { name: 'hybase-cut-trans', what: 'changed 420 times, most of them in transactions', random: inGroups, fs: TRANS_FS }),
  ],
};
