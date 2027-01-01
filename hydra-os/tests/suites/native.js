// ****************************************************************************
// native.js - hylang's native functions (docs/design/plans/NATIVE.md): their compiler in JavaScript (ref/native.js, the reference)
// against what hylang means by them, the command native against it, byte for byte and word for word, and both in the system.
// (tests.js, the index: the suites in their order; ../lib: the helpers they share)
'use strict';
const fs = require('fs');
const path = require('path');
const ref = require('../ref/native.js');
const image = require('../ref/nativeimage.js');
const cases = require('../ref/nativecases.js');
const { program, tryOne, BUFS } = require('../ref/nativefuzz.js');
const { Meaning } = require('../ref/nativeeval.js');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { hylangCard, imageCard, CARD_DIR } = require('../lib/common.js');
const SAMPLES = path.join(__dirname, '..', '..', 'sdcard', 'sample', 'hylang');
const ALONE = { area: 'native', init: 'init', cycles: 3e6, expect: ['POST ok'] };   // (A test that's all in its check: the compiler run alone, by ref/nativeimage.js)

// ---- The compiler run alone
// A tally's (ref/nativeimage.js) failures: what differed; and too few of either kind: the cases aren't what they were
function tallied(what, t, same, refused = 0) {
  const f = t.bad.slice(0, 5).map(b => what + ': ' + b.slice(0, 400));
  if (t.bad.length > 5) f.push(what + ': and ' + (t.bad.length - 5) + ' more');
  if (t.same < same || t.refused < refused) f.push(what + ': only ' + t.same + ' compiled and ' + t.refused + ' refused, not ' + same + ' and ' + refused);
  return f;
}
// What's refused: the reference's words, and the command's, are the list's; and the list has every message of the compiler's but those named here
function refusals() {
  const f = [], said = [];
  for (const [list, opt] of [[cases.REFUSED, {}], [cases.REFUSED_C, { check: true }]]) for (const [words, text] of list) {
    const want = /^a\.hl:/.test(words) ? words : 'a.hl:1: ' + words, v = image.same([{ name: 'a.hl', text }], opt);
    said.push(words);
    if (v.bad || v.why !== want) f.push('"' + text.slice(0, 80) + '": ' + (v.bad || 'refused with "' + v.why + '", not "' + want + '"'));
  }
  // (An item of a message: 1 a name, 3 and 4 a number, 5 an s or nothing, 6 and 7 a bracket: msg.inc)
  const KIND = { 1: '\\S+', 3: '-?\\d+', 4: '-?\\d+', 5: 's?', 6: '\\S', 7: '\\S' }, OTHERWISE = {
    M_TOOLONG: 'a function longer than a bank: longer than any may be', M_PIECES: 'the 800 pieces a program can be in: more than its functions and buffers make',
    M_NOMEMORY: 'nativesaved', M_PAST16: 'hynative', M_ARGBYTE: 'hynative', M_VARBYTE: 'hynative', M_VARCOUNT: 'hynative', M_FDNUM: 'hynative' };
  const text = fs.readFileSync(path.join(__dirname, '..', '..', 'modules', 'native', 'msg.inc'), 'latin1');
  for (const [, id, items] of text.matchAll(/^ +MSG +(M_\w+), (.*?)\r?$/gm)) {
    const re = new RegExp([...items.matchAll(/"([^"]*)"|(\d+)/g)].map(m => m[2] ? KIND[m[2]] : m[1].replace(/[()[\]{}.*+?\\]/g, '\\$&')).join(''));
    if (said.some(s => re.test(s)) === !!OTHERWISE[id]) f.push(id + (OTHERWISE[id] ? ': in the list now' : ': no source in ref/nativecases.js is refused with it'));
  }
  return f;
}
// The saved file: what's in it, used again, and made again when it's not as it should be
function saved() {
  const f = [], id = image.id(), want = (s, times, check) => {
    const u = new ref.Unit({ check }).add(s);
    return { stream: u.stream(), file: ref.file(u, s.map((x, i) => ({ name: x.name, length: x.text.length, time: times[i] })), id) };
  };
  const srcs = [{ name: 'a.hl', text: '(native {f x} {+ x 1})\n(native-buffer {b} 300 7)\n' }, { name: 'd/b.hl', text: '(native {g x} {* (f x) (b 2)})\n' }];
  const on = (times, more = {}) => Object.assign(Object.fromEntries(srcs.map((s, i) => [s.name, { data: Buffer.from(s.text, 'latin1'), time: times[i] }])), more);
  for (const check of [false, true]) {
    const args = [check ? '-pc' : '-p', '-o', 'x.nat', ...srcs.map(s => s.name)], T = [5, 70005], W = want(srcs, T, check), good = W.file, what = check ? 'checked: ' : '';
    const made = on(T), r = image.run(args, { files: made });
    const go = (name, nat, opt = {}, w = W, left = w.file, times = T) => {
      const files = on(times, nat ? { 'x.nat': { data: Buffer.from(nat), time: 9 } } : {}), q = image.run(args, Object.assign({ files }, opt)), now = files['x.nat'];
      if (q.code || !q.out.equals(w.stream)) f.push(what + name + ': not the functions: ' + q.err + image.refusal(q.out));
      if (left ? !now || !now.data.equals(left) : now) f.push(what + name + ': its file isn\'t ' + (left ? 'as it should be' : 'gone'));
      return q.cycles;
    };
    if (r.code || !r.out.equals(W.stream) || !made['x.nat'].data.equals(good)) f.push(what + 'made: not the reference\'s');
    if (go('used again', good) > r.cycles / 2) f.push(what + 'used again: it was compiled again');
    if (go('read a few bytes at a time', good, { short: 77 }) > r.cycles / 2) f.push(what + 'read a few bytes at a time: it was compiled again');
    for (let i = 0; i < good.length; i += i < 80 ? 1 : 7) {
      const bad = Buffer.from(good); bad[i] ^= 1 << (i & 7);
      go('byte ' + i + ' changed', bad); go('cut to ' + i, good.subarray(0, i));
    }
    go('a byte more', Buffer.concat([good, Buffer.from([0])]), {}, W, Buffer.concat([good, Buffer.from([0])]));
    for (const i of [0, 1]) { const t = T.map((x, k) => x + (k === i)), w = want(srcs, t, check); go('source ' + i + ' another time', good, {}, w, w.file, t); }
    go('made the other way', want(srcs, T, !check).file);
    for (const room of [0, 5, 12, 100, good.length - 1]) go('room for ' + room + ' bytes', null, { room }, W, null);
    go('no file to be made', null, { nocreate: 30 }, W, null);
    let few = 0;
    for (const banks of [1, 2, 3, 5, 7, 9]) {
      const files = on(T), q = image.run(args, { files, banks }), why = image.refusal(q.out);
      if (why ? why !== 'there isn\'t enough memory to compile it' || files['x.nat'] : q.code || !q.out.equals(W.stream)) f.push(what + banks + ' RAM banks: ' + (why || 'not the functions'));
      if (why) few++;
    }
    if (!few || few === 6) f.push(what + 'of six numbers of RAM banks, ' + few + ' were too few');
  }
  const gone = on([5, 6]); delete gone['d/b.hl'];
  const q = image.run(['-p', '-o', 'x.nat', 'a.hl', 'd/b.hl'], { files: gone });
  if (!/^\(error "d\/b\.hl: error 2"/m.test(q.out.toString('latin1').slice(2)) || gone['x.nat']) f.push('a source that isn\'t there: ' + q.out.toString('latin1', 2, 80));
  return f;
}

// ---- Made-up programs (ref/nativefuzz.js's that read no memory and no files) in the system, each a file: compiled, compiled the checking
// way and as ordinary hylang, and what they give beside what they mean.  OUT: { files, said: what's printed }
function madeUp(from, count) {
  const files = {}, said = [], script = ['(use "native")', '(fun {sum b} {foldl (fn {s i} {rem (+ (* s 7) (b i)) 9973}) 1 (range (len b))})'];
  for (let n = from, k = 0; k < count; n++) {
    const { text, names, R } = program(n);
    if (/peek|poke|fd-/.test(text)) continue;
    let u;
    try { u = new ref.Unit({}).add([{ name: 'a', text }]); new ref.Unit({ check: true }).add([{ name: 'a', text }]); } catch (e) { if (e instanceof ref.Refuse) continue; throw e; }
    const M = new Meaning(u), calls = [], shown = v => v === true ? 'T' : v === null ? 'NIL' : String(v);
    let steps = 0;
    for (const name of names) for (let t = 0; t < 2 && steps < 4000; t++) {
      const before = BUFS.map(b => Uint8Array.from(M.buf(b[0]))), f = u.fns.find(f => f.name === name), a = f.vars.map(v => v.byte ? R(256) : R(3) ? R(700) - 50 : R(65536) - 32768);
      M.bad = ''; const v = M.call(name, ...a); steps += M.steps;
      if (M.bad) { BUFS.forEach((b, i) => M.buf(b[0]).set(before[i])); continue; }   // (What nothing looks at but the checking way: not called)
      calls.push(['(' + [name, ...a].join(' ') + ')', shown(v)]);
    }
    if (calls.length < 4) continue;
    const sum = b => M.buf(b).reduce((s, v) => (s * 7 + v) % 9973, 1);
    k++; files['p' + k + '.hl'] = text;
    for (const way of ['fast', 'check', 'plain']) {
      script.push(`(native-mode :${way})`, `(native-load "p${k}.hl" "${way}${k}.nat")`, `(print "${way}" ${n} (str-join (map to-str (list ${calls.map(c => c[0]).join(' ')})) " ") (str-join (map to-str (map sum (list ${BUFS.map(b => b[0]).join(' ')}))) " "))`);
      said.push([way, n, calls.map(c => c[1]).join(' '), BUFS.map(b => sum(b[0])).join(' ')].join(' '));
    }
  }
  files['made-up.hl'] = script.join('\n') + '\n(print "made-up end")\n';
  return { files, said };
}

// ---- Typed at hylang: [a line, its value, the keys typed at it, what's printed before the value]
const PROMPT = [
  ['(use "native")', 'NIL'],
  ['(def {ten} 10)', 'NIL'],
  ['(native {add a b} {+ a b})', 'NIL'],
  ['(list (add 2 3) (add 32767 1) ((add ten) 1))', '{5 -32768 11}'],
  ['(native {bad x} {if x 1 2})', 'Error: bad: a test that\'s a number is always true, 0 too: compare it'],
  ['(native {more x} {add x ten})', 'NIL'],
  ['(native {add a b} {+ a b 100})', 'NIL'],
  ['(more 1)', '111'],
  ['(add "1" 2)', 'Error: \'add\': 1 isn\'t a whole number from -32768 to 32767'],
  ['(native {spin} {do =(n 0) (while (== n 0) (set! n 0))})', 'NIL'],
  ['(spin)', 'Error: interrupted', '\u0100\x03'],
  ['(add 1 2)', '103'],
  ['(native {around n} {do (dotimes {i n} (if (> i 5) (spin))) n})', 'NIL'],
  ['(list (around 3) (try (around 9) (+ "caught: " &err)) (around 4))', '{3 "caught: interrupted" 4}', '\u0100\x03'],
  ['(native-mode :check)', ':check'],
  ['(native {spin} {do =(n 0) (while (== n 0) (set! n 0))})', 'NIL'],
  ['(around 9)', 'Error: interrupted', '\u0100\x03'],
  ['(native {over a} {* a a})', 'NIL'],
  ['(list (over 181) (try (over 182) &err))', '{32761 "over: a number past 16 bits (-32768 to 32767)"}'],
  ['(native-mode :fast)', ':fast'],
  ['(list (add 1 2) (more 2))', '{103 112}'],
];
const PROMPT_G = [
  ['(use "native")', 'NIL'],
  ['(native-buffer {b} 300 7)', 'NIL'],
  ['(native {put i v} {do (buffer-put b i v) (+ i v)})', 'NIL'],
  ['(list (put 299 5) (b 299) (b 298) (try (put "x" 1) &err))', '{304 5 7 "\'put\': x isn\'t a whole number from -32768 to 32767"}'],
];
const ROOM = [
  ['(use "native")', 'NIL'],
  ['(native {f x} {+ x 1})', 'Error: out of memory'],
  ['(native-buffer {b} 9)', 'Error: out of memory'],
  ['(len (range 200))', '200'],
];
const atHylang = l => '\u0101' + l[0] + '\r' + (l[2] || ''), fromHylang = l => 'hylang> ' + l[0] + '\n=> ' + l[1] + '\n';

// ---- One defined again and stopped by Ctrl-C, at a moment of its own each time: those before it, it among them, are as they were or as
// they're to be, never in between, and the next one's made.  f again is {+ x N}; STOPS, the cycles after its Enter
const STOPS = [0, 150e3, 400e3, 700e3, 800e3, 900e3, 1000e3, 1050e3, 1100e3, 1150e3, 1200e3, 1300e3];
const STOPPED = STOPS.flatMap((_, i) => ['(native {f x} {+ 1 x})', '(native {g x} {f (* x 2)})', `(native {f x} {+ x ${10 + i}})`, '(native {h x} {- x 50})', '(list (f 1) (g 1) (h 1))']);
function stopAt(m) {
  const run = m.run;
  let met = 0, due = 0;
  m.run = end => {
    while (m.cpu.cyc < end && !m.cpu.halted) {
      run.call(m, Math.min(end, m.cpu.cyc + 5000));
      const n = (m.out.match(/\{\+ x \d+\}\)\r?\n/g) || []).length;
      if (n > met) { met = n; due = m.cpu.cyc + STOPS[n - 1]; }
      if (due && m.cpu.cyc >= due) { m.acia.send([3]); due = 0; }
    }
  };
}

// ---- Functions in files, across runs.  Each longer than 4K, so a compile of it is said
const COMMENT = '; ' + 'something to read '.repeat(5) + '\n';
const lib = (f, n = 50) => COMMENT.repeat(n) + `(native {f x} {${f}})\n`;
const big = Array.from({ length: 90 }, (_, i) => `${i % 30 === 29 ? '(native-bank)\n' : ''}(native {f${i} x y} {do =(s x) (dotimes {i 9} (set! s (+ (* s ${i + 3}) (bit-xor y i)))) s})\n`).join('');
const FILES = {
  'lib.hl': lib('+ x 1'), 'lib2.hl': lib('+ x 2'), 'big.hl': big + lib('+ x 5', 1),
  'use.hl': '(use "native")\n(native-load "lib.hl")\n(print "it gives" (f 1))\n',
  'big-use.hl': '(use "native")\n(native-load "big.hl")\n(print "it gives" (f 1))\n',
  'made.hl': '(use "native")\n(native-mode :check)\n(native-load "lib.hl" "/ram/x.nat")\n(print "it gives" (f 1))\n',
  'bad.hl': '(native {f x} {+ x 1})\n(native {g x} {+ x nobody})\n',
  'at.hl': '(use "native")\n(native-load (snd args))\n(print "it gives" (f 1))\n',
  'spoil.hl': '(def {s} (read-file "lib.nat"))\n(write-file "lib.nat" (+ (substring s 0 200) (code-char (bit-xor 1 (char-code (char-at s 200)))) (substring s 201)))\n(print "spoilt" (len s))\n',
};
const COMPILING = f => 'native: compiling ' + f + ' ...\n';
const ACROSS = [
  ['hylang use.hl', COMPILING('lib.hl') + 'it gives 2'],
  ['hylang use.hl', 'it gives 2'],
  ['cp lib2.hl lib.hl; hylang use.hl', COMPILING('lib.hl') + 'it gives 3'],   // (As long as the one before)
  ['hylang use.hl', 'it gives 3'],
  ['echo \'(native {g} {1})\' >>lib.hl; hylang use.hl', COMPILING('lib.hl') + 'it gives 3'],
  ['native -c -o /ram/x.nat lib.hl; hylang made.hl', COMPILING('lib.hl') + '/ram/x.nat: functions 2, buffers 0, banks 1\nit gives 3'],   // (By hand)
  ['native bad.hl; echo $status', COMPILING('bad.hl') + 'bad.hl:2: g: nobody isn\'t a number, an argument, or a variable set before this\na mistake in it'],
  ['echo more >>lib.nat; hylang use.hl', 'it gives 3'],     // (All there; what's past it is nothing)
  ['hylang spoil.hl; hylang use.hl; hylang use.hl', null],
  ['rm lib.nat; hylang use.hl', COMPILING('lib.hl') + 'it gives 3'],
];
// The same with the loader alone, natload.hl, by a program that says if it was enough, or native.hl was wanted too.  spoil.hl N: the saved file's byte N made
// another one (4, the compiler's number, as in one that another compiler made; 47, the first letter of its first text); cut.hl N: its last N bytes gone
const LOADED = {
  'lib.hl': lib('+ x 1'), 'lib2.hl': lib('+ x 2'), 'more.hl': '(native-buffer {b} 300 7)\n(native {g x} {+ (f x) (b 299)})\n',
  'use.hl': '(use "natload")\n(native-load {"lib.hl" "more.hl"})\n(print (if (defined? {native.how}) "compiled:" "only loaded:") (f 1) (g 1) (len b))\n',
  'then.hl': '(load "use.hl")\n(use "native")\n(native {h x} {g (* x 9)})\n(print (h 1))\n',
  'spoil.hl': '(def {s} (read-file "lib.nat"))\n(def {n} (val (snd args)))\n(write-file "lib.nat" (+ (substring s 0 n) (code-char (bit-xor 1 (char-code (char-at s n)))) (substring s (+ n 1))))\n',
  'cut.hl': '(def {s} (read-file "lib.nat"))\n(write-file "lib.nat" (substring s 0 (- (len s) (val (snd args)))))\n',
};
const USE = 'hylang use.hl', MADE = (n, kept = '') => COMPILING('lib.hl more.hl') + kept + `compiled: ${n} ${n + 7} 300`, READ = n => `only loaded: ${n} ${n + 7} 300`;
const UNSAVED = 'lib.nat isn\'t saved: medium error\n';
const LOADS = [
  [USE, MADE(2)], [USE, READ(2)],
  ['cp lib2.hl lib.hl; ' + USE, MADE(3)], [USE, READ(3)],                    // (Another source, as long as the one before)
  ['hylang then.hl', READ(3) + '\n18'],                                      // (More functions, compiled after those)
  ...['spoil.hl 4', 'spoil.hl 47', 'cut.hl 2', 'cut.hl 150'].flatMap(w => [[`hylang ${w}; ${USE}`, MADE(3)], [USE, READ(3)]]),
  ['rm more.hl; ' + USE, null],
  ['cd /sd/1; ' + USE, MADE(2)], ['echo card locked; ' + USE, 'card locked\n' + READ(2)],
  ['echo card open; cp lib2.hl lib.hl; echo card locked; ' + USE, 'card open\ncard locked\n' + MADE(3, UNSAVED)], [USE, MADE(3, UNSAVED)],
];
// A second card, with no more room than BYTES
function fullCard(name, files) {
  const f = path.join(CARD_DIR, name + '.img');
  fs.mkdirSync(CARD_DIR, { recursive: true });
  hydrafs.setNow(0x1000); hydrafs.mkfs(f, 1, 'FULL', undefined, true);
  const v = new hydrafs.Volume(f);
  for (const [n, t] of Object.entries(files)) v.put(n, Buffer.from(t, 'latin1'));
  for (let size = 1 << 20, k = 0; size >= 512; size >>= 1) for (;;) { try { v.put('fill' + k++, Buffer.alloc(size)); } catch (e) { break; } }
  v.close();
  return imageCard(1, f, fs.statSync(f).size / 512);
}

module.exports = {
  tests: [
    {
      name: 'nativeref', what: 'the compiler of hylang\'s native functions in JavaScript (ref/native.js): made-up functions of every kind, compiled and run on a 65C02 alone, give what ordinary hylang means by them: numbers, buffers, memory, files; the checking way too, its errors where they should be; and a form at a time, as at the prompt, some defined again',
      ...ALONE,
      check() {
        const f = [];
        let ran = 0;
        for (const [n, from, opt] of [[250, 200000, {}], [150, 210000, { check: true }], [100, 220000, { inc: true }], [60, 230000, { inc: true, check: true }]]) {
          for (let i = from; i < from + n; i++) { const r = tryOne(i, opt); ran += r.ran; if (r.bad) f.push(i + ' ' + JSON.stringify(opt) + ': ' + r.bad.slice(0, 300)); }
        }
        if (ran < 5000) f.push('only ' + ran + ' calls made');
        return f.slice(0, 8);
      },
    },
    {
      name: 'native', what: 'the command native, run alone on a 65C02, makes the same bytes as ref/native.js from the same functions, or refuses them in the same words: the samples; made-up ones, as they are, with something in them spoilt, the checking way, only looked at (:plain), and a form at a time with what\'s known of those before',
      ...ALONE,
      check() {
        const f = [], own = n => fs.readFileSync(path.join(SAMPLES, n), 'latin1');
        const some = ['count.hl', 'sieve.hl', 'sort.hl'].map(n => [n, own(n)]).concat([['count.hl', lib('+ x 1')], ['big.hl', big]]);
        const forms = s => s.split(/\n(?=\()/).filter(x => /^\((?:native|def \{\w+\} \d+\))/.test(x) && !/^\(native-(?:mode|load)/.test(x)).join('\n') + '\n';
        for (const opt of [{}, { check: true }, { plain: true }]) f.push(...tallied('files ' + JSON.stringify(opt), image.tally(some.map(([n, t]) => [n, () => image.same([{ name: n, text: forms(t) }], opt)])), some.length));
        f.push(...tallied('made-up', image.fuzz(60, 300000), 45), ...tallied('made-up, checked', image.fuzz(40, 310000, { check: true }), 25), ...tallied('made-up, looked at', image.fuzz(20, 320000, { plain: true }), 15),
          ...tallied('typed', image.fuzz(12, 330000, { typed: true }), 130), ...tallied('typed, checked', image.fuzz(8, 340000, { typed: true, check: true }), 80),
          ...tallied('spoilt', image.damaged(150, 350000), 5, 100), ...tallied('spoilt, checked', image.damaged(50, 360000, { check: true }), 1, 30));
        return f;
      },
    },
    {
      name: 'nativesays', what: 'each mistake the command native finds, and its words: a source for every message it has (ref/nativecases.js), the same from ref/native.js',
      ...ALONE, check: refusals,
    },
    {
      name: 'nativemost', what: 'the command native\'s limits: each as far as it goes, and one past it, the same as ref/native.js',
      ...ALONE, check: () => tallied('limits', image.limits({}), 50, 35),
    },
    {
      name: 'nativesaved', what: 'the file of native functions kept beside their sources (.nat): used again as it is; made again if a source has changed, it was made another way, or any byte of it has changed or is missing; not left there half made for want of room; too little memory said',
      ...ALONE, check: saved,
    },
    {
      name: 'hynative', what: 'hylang\'s native functions: hynative.hl as a script: every word of theirs, their arguments looked at, mistakes, one defined again, the checking way\'s errors, as ordinary hylang, open files; given to a closed scope, called from events and from a stopped prompt\'s rest, not frozen, their banks moved about by strings made and dropped',
      init: 't_rc', area: 'native', cycles: 900e6,
      get machine() { return { sd: hylangCard(this.name), input: '\u0101cd /sd/0; hylang hynative.hl; echo status $status\r' }; },
      expect: ['hylang hynative.hl; echo status $status\n57 checks, 0 failed\nstatus\n%'],
    },
    {
      name: 'hynativeruns', what: 'made-up native functions (ref/nativefuzz.js) in hylang: compiled, compiled the checking way, and as ordinary hylang, they give the same numbers and leave the same buffers, and those ref/nativeeval.js says they mean',
      init: 't_rc', area: 'native', cycles: 3000e6,
      get of() { return this.its || Object.defineProperty(this, 'its', { value: madeUp(400000, 8) }).its; },
      get machine() { return { sd: hylangCard(this.name, this.of.files), input: '\u0101cd /sd/0; hylang made-up.hl\r' }; },
      expect: ['\nmade-up end\n'],
      check(m, out) { return this.of.said.filter(l => !out.includes('\n' + l + '\n')).map(l => 'not printed: ' + l); },
    },
    {
      name: 'hynativeprompt', what: 'native functions typed at hylang\'s prompt, each compiled as it\'s met: a mistake, one defined again, Ctrl-C in a loop that never ends, from another\'s loop, caught by try, and with the checks; then with a collection before every allocation (hylang -g)',
      init: 't_rc', area: 'native', cycles: 3000e6,
      machine: { input: '\u0101hylang\r' + PROMPT.map(atHylang).join('') + '\u0101exit\r\u0101hylang -g\r' + PROMPT_G.map(atHylang).join('') + '\u0101exit\r' },
      expect: [...PROMPT.map(fromHylang), ...PROMPT_G.map(fromHylang), PROMPT_G.map(fromHylang).join('') + 'hylang> exit\n=> exit\n'],
    },
    {
      name: 'hynativestop', what: 'a native function defined again at hylang\'s prompt and Ctrl-C at twelve moments of it, from its Enter to past its end: it and the one that calls it are as they were or both new, and the next is compiled',
      init: 't_rc', area: 'native', cycles: 400e6,
      machine: { input: '\u0101hylang\r\u0101(use "native")\r' + STOPPED.map(l => '\u0101' + l + '\r').join('') + '\u0101exit\r' },
      start: stopAt,
      expect: ['hylang> exit\n=> exit\n'],
      check(m, out) {
        const got = [...out.matchAll(/^=> \{(-?\d+) (-?\d+) (-?\d+)\}$/gm)].map(g => g.slice(1).map(Number)), stopped = (out.match(/^=> Error: interrupted$/gm) || []).length;
        const f = got.flatMap((g, i) => g[2] === -49 && (g[0] === 2 && g[1] === 3 || g[0] === 11 + i && g[1] === 12 + i) ? [] : ['stopped after ' + STOPS[i] + ' cycles: ' + g]);
        if (got.length !== STOPS.length) f.push(got.length + ' of ' + STOPS.length + ' answers');
        if (stopped < 6) f.push('only ' + stopped + ' were stopped');
        for (const [l] of out.matchAll(/^=> Error: (?!interrupted).*$/gm)) f.push(l);
        return f;
      },
    },
    {
      name: 'hynativeroom', what: 'native functions with one RAM module: hylang has no bank of RAM for them: out of memory, said each time, and it goes on',
      init: 't_rc', area: 'native', cycles: 400e6,
      machine: { modules: 1, input: '\u0101hylang\r' + ROOM.map(atHylang).join('') + '\u0101exit\r' },
      expect: [ROOM.map(fromHylang).join('') + 'hylang> exit\n=> exit\n'],
    },
    {
      name: 'hynativefiles', what: 'functions in a file (native-load): compiled the first time and only loaded after, compiled again when the file\'s changed (another as long too) or the saved one is damaged or gone; Ctrl-C as they\'re compiled, at the prompt and in a script, and once more whole; on a card with no room and in a folder that\'s only to be read, they\'re compiled each time; the command by hand',
      init: 't_rc', area: 'native', cycles: 2500e6, pc: { files: { 'lib.hl': lib('+ x 7') }, readOnly: true },
      get machine() {
        return { rtc: Date.UTC(2026, 9, 5, 12, 0, 0) / 1000, sd: [...hylangCard(this.name, FILES), fullCard('nativefull', { 'lib.hl': lib('+ x 6') })],
          input: '\u0101cd /sd/0\r' + ACROSS.map(l => '\u0101' + l[0] + '\r').join('') +
            '\u0101hylang big-use.hl\r\u0100\x03' + '\u0101hylang big-use.hl\r\u0100\u0100\u0100\x03' + '\u0101hylang big-use.hl\r' + '\u0101hylang big-use.hl\r' +
            '\u0101rm big.nat; hylang\r\u0101(use "native")\r\u0101(native-load "big.hl")\r\u0100\u0100\x03\u0101(native-load "big.hl")\r\u0101(f 1)\r\u0101exit\r' +
            '\u0101hylang at.hl /sd/1/lib.hl\r\u0101ls -U /sd/1/lib.nat\r\u0101hylang at.hl /pc/lib.hl\r\u0101hylang at.hl /pc/lib.hl\r\u0101echo end\r' };
      },
      expect: [...ACROSS.filter(l => l[1]).map(l => '% ' + l[0] + '\n' + l[1] + '\n%'), 'hylang use.hl; hylang use.hl\nspoilt ', COMPILING('lib.hl') + 'it gives 3\nit gives 3\n%', '% echo end\nend\n%'],
      check(m, out) { return []; },
    },
    {
      name: 'hynatload', what: 'the loader of native functions that are compiled already, (use "natload"): a good file is loaded without the compiler, and more functions compiled after it; native.hl is loaded and compiles them again when there\'s no file, a source has changed, another compiler made it, or it\'s damaged or cut short; a source gone is said; on a card that can\'t be written, a good one is loaded and a stale one compiled each time',
      init: 't_rc', area: 'native', cycles: 1500e6,
      get machine() {
        const locked = { ...hylangCard(this.name + '1', LOADED)[0], dev: 1, fault: op => op === 'w' && this.locked ? 'refuse' : 0 };
        return { rtc: Date.UTC(2026, 9, 5, 12, 0, 0) / 1000, sd: [...hylangCard(this.name, LOADED), locked], input: '\u0101cd /sd/0\r' + LOADS.map(l => '\u0101' + l[0] + '\r').join('') + '\u0101echo end\r' };
      },
      start(m) {                                            // (The second card's lock, as the lines say)
        const run = m.run;
        this.locked = false;
        m.run = end => { while (m.cpu.cyc < end && !m.cpu.halted) { run.call(m, Math.min(end, m.cpu.cyc + 2000)); this.locked = m.out.lastIndexOf('\ncard locked') > m.out.lastIndexOf('\ncard open'); } };
      },
      expect: [...LOADS.filter(l => l[1]).map(l => '% ' + l[0] + '\n' + l[1] + '\n%'), '% echo end\nend\n%'],
    },
    {
      name: 'hynativetwo', what: 'two hylangs at once, each with native functions of its own in banks of its own, compiled at the same time and then called again and again, some calls long: each has only its own answers',
      init: 't_rc', area: 'native', cycles: 1500e6,
      get machine() {
        const one = (k, n) => `(use "native")\n(native-buffer {b} 2000 ${k})\n(native {run n} {do =(s 0) (dotimes {i n} (do (buffer-put b i ${k}) (set! s (+ s (b (- 1999 i)))))) s})\n(native {same} {do =(d 0) (dotimes {i 2000} (if (!= (b i) ${k}) (set! d (+ d 1)))) d})\n` +
          `(def {bad} 0)\n(dotimes {i ${n}} (if (and (== (run 2000) ${2000 * k}) (zero? (same)) (== (run 7) ${7 * k})) NIL (def {bad} (+ bad 1))))\n(print "task ${k}:" ${n} "times," bad "wrong")\n`;
        return { sd: hylangCard(this.name, { 'two1.hl': one(3, 60), 'two2.hl': one(5, 50) }), input: '\u0101cd /sd/0\r\u0101{hylang two1.hl} & hylang two2.hl; wait; echo both done\r' };
      },
      expect: ['task 3: 60 times, 0 wrong\n', 'task 5: 50 times, 0 wrong\n', '\nboth done\n'],
    },
    {
      name: 'hynativesamples', what: 'the SD card\'s samples of native functions: sieve.hl, compiled and as ordinary hylang; sort.hl, and the checking way; letters.hl, its functions kept the first time and only loaded the second',
      init: 't_rc', area: 'native', cycles: 1500e6, sdcard: true,
      machine: { input: '\u0101cd /sd/0/sample/hylang\r\u0101hylang sieve.hl\r\u0101hylang sieve.hl plain\r\u0101hylang sort.hl\r\u0101hylang sort.hl check\r\u0101hylang letters.hl\r\u0101ls -U count.nat\r\u0101hylang letters.hl count.hl\r\u0101echo end\r' },
      expect: ['% echo end\nend\n%'],
      check(m, out) {
        const f = [], all = (re, n) => [...out.matchAll(re)].length === n || f.push(re + ' not found ' + n + ' times');
        all(/^783 primes below 6000, in \d+ hundredths of a second\nthe last of them: 5987$/gm, 2);
        for (const [, l] of out.matchAll(/^((?:\d+ ){20})\.\.\.\nsorted/gm)) { const a = l.trim().split(' ').map(Number); if (a.some((v, i) => i && v < a[i - 1])) f.push('not sorted: ' + l); }
        all(/^sorted in \d+ hundredths of a second$/gm, 2);
        for (const n of ['letters.hl', 'count.hl']) {
          const t = fs.readFileSync(path.join(SAMPLES, n), 'latin1').toLowerCase(), c = [...'abcdefghijklmnopqrstuvwxyz'].map(l => t.split(l).length - 1), top = Math.max(...c);
          const want = c.map((v, i) => 'abcdefghijklmnopqrstuvwxyz'[i] + ' ' + '*'.repeat(Math.floor(40 * v / top)) + ' ' + v).join('\n');
          if (!out.includes(want)) f.push(n + ': its letters\' counts');
        }
        all(/^count\.nat$/gm, 1);
        return f;
      },
    },
  ],
};
