#!/usr/bin/env node
// ****************************************************************************
// nativefuzz.js: made-up native functions, compiled by native.js, run on a 65C02 and worked out as ordinary hylang means them, and the two's values,
// buffers, memory and files compared.  A program is made from its number alone, so it's the same each time.
//
// Usage: node nativefuzz.js [HOW MANY] [THE FIRST'S NUMBER] [-c] [-i] [-v]       -c: with the checks; -i: a form at a time, as at the prompt; -v: why not
// From Node: { program, tryOne } = require('./nativefuzz.js')
'use strict';
const { Unit, Refuse } = require('./native.js');
const { Code, Meaning } = require('./nativeeval.js');

const BUFS = [['t1', 64, 0, '3'], ['t2', 600, 0, '9'], ['t3', 200, 0, '{1 2 3 250}'], ['far1', 64, 1, '5'], ['far2', 300, 1, '{7 8 9}']];   // (Name, size, bank, fill)
function program(seed, inc) {
  let s = Math.imul(seed, 2654435761) >>> 0;
  const R = n => (s = (Math.imul(s, 1103515245) + 12345) >>> 0, (s >>> 8) % n), P = a => a[R(a.length)];
  let fns = [], vars = [], bank = 0, loops = 0, inloop = 0;   // (vars: { n, loop, byte, deep }, what's known here)
  const near = () => BUFS.filter(b => b[2] === bank), some = () => inc && !bank ? near() : BUFS;   // (What's defined by now)
  const ix = (m, d) => m === 63 || m === 255 ? `(bit-and ${num(d)} ${m})` : P([`(bit-and ${num(d)} 127)`, `(rem (bit-and ${num(d)} 1023) ${m})`, String(R(m)), byteVar() || '0']);
  const byteVar = () => { const l = vars.filter(v => v.byte); return l.length && P(l).n; };
  const index = (b, d) => { const n = b[1]; if (n === 64) return R(3) ? ix(63, d) : String(R(64)); if (n === 200) return P([`(rem (bit-and ${num(d)} 255) 200)`, String(R(200)), ix(63, d)]); return P([`(+ ${ix(255, d)} ${R(n - 255)})`, `(+ ${R(20)} ${ix(63, d)} ${ix(127, d)})`.replace(/127\)/g, '127)'), String(R(n)), `(- ${ix(255, d)} -${R(40)})`]); };
  const leaf = () => R(3) && vars.length ? P(vars).n : P([R(20), R(256), R(600), -R(9), R(6) ? R(99) : R(32768) - R(32768), 255, 256, 128, 0, 1, -1]) + '';
  const call = (want, d) => { const l = fns.filter(f => f.ret === want); if (!l.length) return null; const f = P(l); return '(' + [f.name, ...f.args.map(b => b ? P([`(bit-and ${num(d)} 255)`, byteVar() || '4', String(R(256))]) : num(d))].join(' ') + ')'; };
  const num = d => {
    if (d <= 0) return leaf();
    const a = () => num(d - 1);
    switch (R(25)) {
      case 0: case 1: case 2: return `(${P(['+', '-', '+'])} ${a()} ${a()})`;
      case 3: return `(${P(['bit-and', 'bit-or', 'bit-xor'])} ${a()} ${P([a(), '255', '15', '8', '1', '4095'])})`;
      case 4: return `(shl ${a()} ${R(10)})`; case 5: return `(shr ${a()} ${R(16)})`;
      case 6: return `(* ${a()} ${P(['3', '32', '5', '-7', leaf(), a()])})`;
      case 7: return `(${P(['min', 'max'])} ${a()} ${a()})`;
      case 8: case 9: return `(if ${tst(d - 1)} ${a()} ${a()})`;
      case 10: case 11: { const b = P(some()); return `(${P(['', '', 'buffer-get '])}${b[0]} ${index(b, d - 1)})`; }
      case 12: case 13: return call('num', d - 1) || a();
      case 14: case 15: return `(${P(['quot', 'rem'])} ${P([`(bit-and ${a()} 1023)`, a()])} ${P([R(40) + 1, R(600) + 1, -R(50) - 1, `(+ 1 (bit-and ${a()} ${P([15, 255, 2047])}))`])})`;
      case 16: return `(${P(['lo', 'hi', '1+', '1-'])} ${a()})`;
      case 17: return `(${P(['shl', 'shr'])} ${a()} (bit-and ${a()} ${P([3, 7, 15])}))`;
      case 18: return `(do ${st(d - 1)} ${a()})`;
      case 19: return `(- ${a()})`; case 20: return `(+ ${a()} ${a()} ${R(9)})`;
      case 21: return P([`(peek (+ 1024 ${ix(255, d - 1)}))`, `(peek ${1024 + R(256)})`, `(len ${P(some())[0]})`]);
      case 22: { if (R(3)) return leaf(); const b = P(near()), i = R(b[1] - 20); return P([`(fd-${P(['read', 'write'])} ${R(5)} ${b[0]} ${P([i, `(+ ${i >> 1} (bit-and ${num(1)} 7))`])} ${P([R(12) + 1, `(bit-and ${num(1)} 7)`])})`, `(fd-seek ${R(4)} ${num(1)})`]); }
      default: return leaf();
    }
  };
  const tst = d => {
    if (d <= 0 || R(3)) return `(${P(['<', '>', '<=', '>=', '==', '==', '!='])} ${num(d - 1)} ${P([num(d - 1), '0', '1', '255', '256', '-1', '32767', '-32768', String(R(256)), '8'])})`;
    switch (R(8)) {
      case 0: return `(not ${tst(d - 1)})`; case 1: return `(and ${tst(d - 1)} ${tst(d - 1)})`; case 2: return `(or ${tst(d - 1)} ${tst(d - 1)} ${tst(d - 2)})`;
      case 3: return `(if ${tst(d - 1)} ${P(['T', 'NIL', tst(d - 1)])} ${P(['T', 'NIL', tst(d - 1)])})`;
      case 4: return `(${P(['zero?', 'pos?', 'neg?', 'one?'])} ${num(d - 1)})`; case 5: return call('bool', d - 1) || 'T'; case 6: return `(do ${st(d - 1)} ${tst(d - 1)})`;
      default: return `(== (bit-and ${num(d - 1)} 8) 8)`;
    }
  };
  const setOne = () => { const l = vars.filter(v => !v.loop); if (!l.length) return null; const v = P(l); return `(set! ${v.n} ${v.byte ? `(bit-and ${num(2)} 255)` : P([num(2), `(${P(['+', '-'])} ${v.n} ${P([1, 1, 300, R(99)])})`, `(+ ${v.n} ${num(1)})`])})`; };
  const st = d => {
    switch (R(d > 0 ? 15 : 7)) {
      case 0: case 1: return setOne() || 'NIL';
      case 2: case 3: { const b = P(some()); return `(buffer-put ${b[0]} ${index(b, 1)} ${P([`(bit-and ${num(2)} 255)`, '0', byteVar() || '7', `(hi ${num(1)})`])})`; }
      case 4: { const b = P(some()), i = R(b[1]); return P([`(buffer-put ${b[0]} ${i} (bit-and (${P(['+', '-'])} (${b[0]} ${i}) 1) 255))`, `(poke (+ 1024 ${ix(255, 1)}) ${ix(255, 1)})`, `(poke ${1024 + R(256)} ${P(['0', ix(255, 1)])})`]); }
      case 5: return call('none', 1) || 'NIL';
      case 6: { const b = P(near()), c = P(near()), n = P([1, 7, 20]), i = R(b[1] - 40), j = R(c[1] - 40); return P([`(buffer-fill ${b[0]} ${ix(255, 1)})`, `(buffer-fill ${b[0]} ${ix(255, 1)} ${P([i, `(+ ${i} (bit-and ${num(1)} 15))`])} ${n})`, b === c ? `(buffer-copy ${b[0]} ${i} ${c[0]} ${j} ${n})` : `(buffer-copy ${b[0]} (+ ${i} (bit-and ${num(1)} 15)) ${c[0]} ${P([j, `(+ ${j} (bit-and ${num(1)} 15))`])} ${n})`]); }
      case 7: case 8: return `(if ${tst(2)} ${st(d - 1)} ${P([st(d - 1), 'NIL'])})`.replace(/^(.*) NIL NIL\)$/, 'NIL');
      case 9: return `(if ${tst(1)} ${st(d - 1)})`;
      case 10: return `(do ${st(d - 1)} ${st(d - 1)} ${st(d - 1)})`;
      case 11: case 12: {
        const n = 'i' + ++loops, byte = R(2), lim = P([R(5), R(5) + 1, `(bit-and ${num(1)} 3)`]);
        if (byte) bytes.push(n);
        const v = { n, loop: true, byte }, was = vars.length; vars.push(v);
        const body = `${v.n === n && R(2) ? setOne() || 'NIL' : ''} ${st(d - 1)}`; vars.length = was;
        return /^\s*(NIL\s*)*$/.test(body) ? 'NIL' : `(dotimes {${n} ${lim}} ${body})`;
      }
      case 13: { const n = 'c' + ++loops; whiles.push(n); return `(do (set! ${n} ${R(5)}) (while (> ${n} 0) (set! ${n} (- ${n} 1)) ${st(d - 1)}))`; }
      default: return setOne() || 'NIL';
    }
  };
  let bytes = [], whiles = [];
  const fn = (name, args, ret) => {                         // (args: whether each is a byte)
    bytes = []; whiles = []; loops = 0;
    vars = args.map((b, i) => ({ n: 'abcdefgh'[i], byte: b })); const sets = [];
    args.forEach((b, i) => { if (b) bytes.push('abcdefgh'[i]); });
    for (const [n, b] of [['x', 0], ['y', 1], ['z', 0]]) if (R(4)) { sets.push(`=(${n} ${b ? ix(255, 1) : num(2)})`); vars.push({ n, byte: b }); if (b) bytes.push(n); }
    const body = [...sets, ...Array(R(4)).fill().map(() => st(3))], v = ret === 'num' ? num(3) : ret === 'bool' ? tst(3) : st(3);
    const all = [...sets, ...body, v].join(' '); bytes = bytes.filter(n => n < 'i' || n > 'j' || all.includes('{' + n + ' '));
    const head = [...bytes.length ? ['(byte {' + bytes.join(' ') + '})'] : [], ...whiles.map(n => `=(${n} 0)`)];
    fns.push({ name, args, ret });
    return `(native {${[name, ...args.map((_, i) => 'abcdefgh'[i])].join(' ')}} {do ${[...head, ...body, v].join(' ')}})`;
  };
  const args = () => Array(R(4)).fill().map(() => R(2)), out = BUFS.filter(b => !b[2]).map(b => `(native-buffer {${b[0]}} ${b[1]} ${b[3]})`);
  const all = [[], []], names = [];
  for (let i = 0; i < 6; i++) { bank = (inc ? i > 2 : i === 2 || i === 4) ? 1 : 0; all[bank].push(fn('f' + i, args(), P(['num', 'num', 'bool', 'none']))); names.push('f' + i); }
  return { text: [...out, ...all[0], '(native-bank)', ...BUFS.filter(b => b[2]).map(b => `(native-buffer {${b[0]}} ${b[1]} ${b[3]})`), ...all[1]].join('\n') + '\n', names, R };
}
// A program's functions called a few times each.  OUT: { ran, bad: the first that differs, in words, or '', why: refused }
function tryOne(seed, opts = {}) {
  const { text, names, R } = program(seed, opts.inc), b = { ran: 0, bad: '', why: '', text };
  let u, whole;
  try {
    whole = u = new Unit(opts).add([{ name: 'a', text }]);
    if (opts.inc) {                                                  // (A form at a time, all that's known of it kept as it would be between them)
      u = new Unit(opts);
      const L = text.trim().split('\n'), images = [], again = L.filter(l => /^\(native \{/.test(l)).filter(() => !R(3));
      for (const l of [...L, ...again]) {                   // (And some of them defined again, those that call them not)
        const st = u.state(), v = Unit.from(st, opts); v.banks.forEach((x, i) => { if (images[i]) { x.mem.set(images[i]); } });
        v.add([{ name: '', text: l }]); v.banks.forEach((x, i) => { images[i] = x.mem; }); u = v;
      }
    }
  } catch (e) { if (e instanceof Refuse) return { ...b, why: e.message }; throw e; }
  const C = new Code(u), M = new Meaning(whole); b.u = u;
  for (const fn of names) for (let t = 0; t < 4; t++) {
    const f = u.fns.find(f => f.name === fn), a = f.vars.map(v => v.byte ? R(256) : R(3) ? R(700) - 50 : R(65536) - 32768);
    let want, got;
    M.bad = ''; want = M.call(fn, ...a);
    if (M.bad && !opts.check) return b;                     // (What a native function may not do, and nothing looks at: no matter)
    got = C.call(fn, ...a);
    b.ran++;
    if (got && got.fail) { if (M.bad) return b; b.bad = `${fn} ${a}: ${got.fail}, and it should be ${want}`; return b; }
    if (M.bad && M.bad !== 'word') { b.bad = `${fn} ${a}: ${got}, and it should fail: ${M.bad}`; return b; }
    let d = got === want ? '' : `it gives ${got}, not ${want}`;
    for (const [n] of BUFS) { const g = C.buf(n), h = M.buf(n), i = g.findIndex((v, i) => v !== h[i]); if (i >= 0) d += `; ${n} ${i}: ${g[i]}, not ${h[i]}`; }
    for (let i = 1024; i < 1280; i++) if (C.mem[i] !== M.mem[i]) { d += `; ${i}: ${C.mem[i]}, not ${M.mem[i]}`; break; }
    if (C.files.join() !== M.files.join()) d += '; its files';
    if (d) { b.bad = `${fn} ${a}: ${d}`; return b; }
    if (M.bad) return b;
  }
  return b;
}
module.exports = { program, tryOne, BUFS };

if (require.main === module) {
  const a = process.argv.slice(2), n = a.filter(x => /^\d/.test(x)), N = +n[0] || 1000, from = +n[1] || 1, has = x => a.includes(x);
  let ran = 0, bad = 0, no = 0; const why = new Map();
  for (let i = from; i < from + N && bad < 5; i++) {
    const r = tryOne(i, { check: has('-c'), inc: has('-i') }); ran += r.ran;
    if (r.why) { no++; const w = r.why.replace(/^.*?: (f\d: )?/, ''); why.set(w, (why.get(w) || 0) + 1); }
    if (r.bad) { bad++; console.log(i + ': ' + r.bad); }
  }
  console.log(ran + ' calls the same, ' + bad + ' not; ' + no + ' of ' + N + ' programs refused');
  if (has('-v')) for (const [w, c] of [...why].sort((a, b) => b[1] - a[1])) console.log(c + '  ' + w);
}
