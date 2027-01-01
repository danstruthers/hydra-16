// ****************************************************************************
// nativecases.js: sources for hylang's compiler of native functions (native.js, and modules/native, its twin): one for each thing
// it refuses, with the words; each limit, and one past it; and made-up programs with something in them spoilt (damaged)
'use strict';
const fs = require('fs');
const path = require('path');
const { WORDS } = require('./native.js');
const { program } = require('./nativefuzz.js');

const rep = (n, f) => Array.from({ length: n }, (_, i) => f(i)).join(' ');
const F = (body, args = 'x') => `(native {f ${args}} {${body}})`;        // (A function f, its body's text)
const B = '(native-buffer {b} 9) ';
const pairs = n => { let s = '(b x)'; for (let i = 0; i < n; i++) s = `(+ (b (bit-and ${i ? 'y' : 'x'} 7)) (* ${s} (b (bit-and y 3))))`; return B + F('+ (b (bit-and x 7)) ' + s, 'x y'); };

// What's refused: [the words, after "a.hl:1: " if they don't begin with a line of their own; the source].  A function's name first: it's f's (or g's)
const REFUSED = [
  // The text
  [') with nothing open', ')'],
  [') where } is wanted', '(native {f x)'],
  ['a ( is never closed', '(native {f x} {+ x 1}'],
  ['it\'s nested too deep', '('.repeat(101)],
  ['a.hl:16383: a file is 16383 lines at most', '\n'.repeat(16383) + 'x'],
  ['a string is never closed', '(native {f} {"ab})'],
  ['#( isn\'t for a native function', '#(native)'],
  ['a name is 63 letters at most', '(' + 'n'.repeat(64) + ')'],
  ['65536 isn\'t a whole number from -32768 to 65535', F('+ x 65536')],
  ['there are too many names: make two programs of it', F('do ' + rep(210, i => ('v' + i).padEnd(50, 'z')))],
  // A file's forms
  ['only native, native-buffer, native-bank, native-export and (def {name} number) can be here', '(print 1)'],
  ['(native-bank) takes nothing', '(native-bank 2)'],
  ['(native-export {name ...}) is wanted', '(native-export f)'],
  ['(def {name} number) is wanted: a native function knows only numbers', '(def {k} 1 2)'],
  ['(native-buffer {name} size [fill]) is wanted, the fill a number from 0 to 255 or a list of them', '(native-buffer {b} 5 1 2)'],
  ['(native {name argument ...} {body}) is wanted', '(native f {1})'],
  ['there are 8 banks already, the most there can be', rep(8, i => `(native-buffer {b${i}} 5) (native-bank)`) + ' (native-buffer {c} 5)'],
  ['there are 128 numbers\' names already, the most there can be', rep(129, i => `(def {c${i}} ${i})`)],
  ['there are 128 buffers already, the most there can be', rep(129, i => `(native-buffer {b${i}} 1)`)],
  ['there are 255 functions already, the most there can be', rep(256, i => `(native {f${i}} {1})`)],
  ['len is a word of hylang\'s already', '(native {len x} {x})'],
  ['b is defined twice', B + '(native {b} {1})'],
  ['b: a buffer is 1 to 8000 bytes', '(native-buffer {b} 8001)'],
  ['bank 0 has no room for c: put (native-bank) before it', '(native-buffer {b} 5000) (native-buffer {c} 4000)'],
  ['b has 2 bytes, and its list more', '(native-buffer {b} 2 {1 2 3})'],
  ['f: 12 arguments at most', `(native {f ${rep(13, i => 'a' + i)}} {1})`],
  ['g isn\'t a native function, so it can\'t be exported', '(native-export {g})'],
  // A function
  ['f: it calls itself, and a native function can\'t', F('f x')],
  ['g: it calls f, which calls it: a native function can\'t call itself, through another either', '(native {f x} {g x}) (native {g x} {f x})'],
  ['f: bank 0 is full: put (native-bank) before it', '(native-buffer {b} 8000) ' + F('do ' + rep(40, i => `(buffer-put b x (* x ${i + 300}))`))],
  ['f: x is there twice', F('x', 'x x')],
  ['f: z is named a byte, and never set', F('do (byte {z}) x')],
  ['f14: there\'s no room for its variables', rep(16, i => `(native {f${i} ${rep(12, j => 'a' + j)}} {do ${rep(40, j => `=(v${j} a0)`)}})`)],
  ['f: it\'s too long: make two of it', F('do ' + rep(120, i => `(set! x (+ x ${i}))`))],
  ['f: it\'s nested too deep: make two of it', F('do ' + '(lo '.repeat(41) + 'x' + ')'.repeat(41))],
  // Its tree
  ['f: it has nothing to do', F('')],
  ['f: its body is one thing: several are (do ...)', F('5 6')],
  ['f: something is missing before )', F('dotimes {i } (set! x 1)')],
  ['f: a string isn\'t a number, and a native function knows only numbers', F('+ x "a"')],
  ['f: a character isn\'t a number here: use its code', F('+ x \\a')],
  ['f: a list isn\'t a number, and a native function knows only numbers', F('+ x {1}')],
  ['f: z is known only in the loop it\'s set in', F('do (dotimes {i 3} =(z i)) z')],
  ['f: g is a function: (g ...) calls it', '(native {g} {1}) ' + F('+ x g')],
  ['f: b is a buffer: (b i) is a byte of it', B + F('+ x b')],
  ['f: y isn\'t a number, an argument, or a variable set before this', F('+ x y')],
  ['f: a function\'s name is wanted after (', F('(5 x)')],
  ['f: print can\'t be used in a native function', F('print x')],
  ['f: g takes 2 arguments', '(native {g a b} {+ a b}) ' + F('g x')],
  ['f: too few things in (quot ...)', F('quot x')],
  ['f: too many things in (quot ...)', F('quot x 2 3')],
  ['f: a division by 0', F('quot x 0')],
  ['f: a shift is by 0 to 15', F('shl x 16')],
  ['f: a number past 16 bits', F('* 300 300')],
  ['f: x isn\'t a native buffer', F('buffer-get x 1')],
  ['f: (buffer-get ...) wants a native buffer', F('buffer-get 5 1')],
  ['f: b has 9 bytes, from 0: there\'s no byte 9', B + F('b 9')],
  ['f: (b i) is a byte of it: one number', B + F('b 1 2')],
  ['f: how many bytes has to be a number known beforehand, 1 to 256', B + F('buffer-fill b 0 0 x')],
  ['f: a copy inside one buffer is between places known beforehand', B + F('buffer-copy b x b 0 4')],
  ['f: t is a value already, so it can\'t be a variable', F('do =(t 1) x')],
  ['f: g is a function already, so it can\'t be a variable', '(native {g} {1}) ' + F('do =(g 1) x')],
  ['f: b is a buffer already, so it can\'t be a variable', B + F('do =(b 1) x')],
  ['f: 64 variables at most', F(`do ${rep(64, i => `=(v${i} x)`)} x`)],
  ['(byte {name ...}) is wanted', F('do (byte x) x')],
  ['f: too few things in (set! ...)', F('set! x')],
  ['f: (set! name number) is wanted', F('set! 5 x')],
  ['f: s is set outside this loop, and =( makes another in it: use (set! s ...)', F('do =(s 0) (dotimes {i 3} =(s i)) s')],
  ['f: there\'s no variable z here to set!: =(z ...) makes one', F('set! z 1')],
  ['f: i is the loop\'s, so it can\'t be set in it', F('dotimes {i 3} (set! i 5)')],
  ['f: (dotimes {name times} ...) is wanted', F('dotimes 5 (set! x 1)')],
  ['f: x is in use outside this loop: give the loop\'s another name', F('dotimes {x 3} (set! x 1)')],
  // Its code
  ['f: this is T or NIL, and a number is wanted', F('+ x (< x 1)')],
  ['f: this gives nothing, and a number is wanted', B + F('+ x (buffer-put b 0 1)')],
  ['f: 40000 is past 32767: only an address can be', F('+ x 40000')],
  ['f: how far a shift goes has to be a byte, 0 to 255', F('shl 1 x')],
  ['f: this is a number one way, and T or NIL the other', F('if (< x 1) 5 T')],
  ['f: a test that\'s a number is always true, 0 too: compare it', F('if x 1 2')],
  ['f: this gives nothing, so it can\'t be a test', B + F('if (buffer-put b 0 1) 1 2')],
  ['f: this has too much in it: work some of it out before, in a variable', pairs(12)],
  ['f: this does nothing here', F('do (+ x 1) x')],
  ['f: this if has nothing to do', F('do (if (< x 1) NIL NIL) x')],
  ['f: i is a byte, so it counts to 255 at most', F('do (byte {i}) (dotimes {i 300} (set! x i)) x')],
  ['f: b is in another bank: a file\'s bytes go to or from a buffer in the function\'s own', B + '(native-bank) ' + F('fd-read x b')],
  ['f: b is in another bank: only a buffer in the function\'s own can be filled or copied', B + '(native-bank) ' + F('buffer-fill b 0')],
];
// ... and what only the checking way does (-c): numbers known beforehand that its checks would stop at
const REFUSED_C = [
  ['f: a byte of b can\'t be 256', B + F('buffer-put b 0 256')],
  ['f: a byte of memory can\'t be -1', F('poke 1024 -1')],
];

// Each limit, and one past it: [the source for n, the ns]
const nest = (n, a, z, m = 'x') => a.repeat(n) + m + z.repeat(n), TT = '(native-buffer {tt} 64)', XY = b => F('do ' + b, 'x y');
const LIMITS = {
  nodes: [n => XY(rep(n, i => `(set! x (+ x ${i % 7}))`)), [90, 120]],
  deep: [n => XY(nest(n, '(lo ', ')')), [40, 41]],
  tree: [n => XY(`(+ ${nest(n, '(+ x y ', ')', `(+ ${rep(32, () => 'y')})`)} ${rep(31, () => 'x')})`), [5, 15, 16, 17]],
  code: [n => XY(rep(n, i => `(set! x (* (+ x ${i + 300}) (+ y x)))`)), [40, 55]],
  vars: [n => XY(rep(n, i => `=(v${i} x)`)), [62, 63]],
  args: [n => `(native {f ${rep(n, i => 'a' + i)}} {a0})`, [12, 13]],
  fns: [n => rep(n, i => `(native {f${i}} {${i % 256}})`), [255, 256]],
  bufs: [n => rep(n, i => `(native-buffer {b${i}} 1 ${i})`), [128, 129]],
  consts: [n => rep(n, i => `(def {c${i}} ${i})`), [128, 129]],
  turns: [n => rep(n, i => `(native {f${i} x} {+ x ${i}})`) + rep(n, i => ` (native-bank) (native {g${i} x} {f${i} (- x ${i})}) (native-bank)`), [1, 3, 6, 7, 8]],
  banks: [n => rep(n, i => `(native-buffer {b${i}} 5) (native-bank)`), [7, 8]],
  open: [n => '('.repeat(n) + ')'.repeat(n), [100, 101]],
  lines: [n => '\n'.repeat(n - 1) + '(native {f} 5)', [16383, 16384]],
  name: [n => `(native {${'n'.repeat(n)}} {1})`, [63, 64]],
  names: [n => XY(rep(n, i => ('q' + i).padEnd(50, 'z'))), [100, 120]],
  size: [n => `(native-buffer {b} ${n})`, [0, 1, 7999, 8000, 8001, -1, 65535]],
  second: [n => `(native-buffer {b} 4000) (native-buffer {c} ${n})`, [4060, 4084, 4089, 4095, 4100]],
  temps: [pairs, [1, 11, 12]],
  index: [n => TT + XY(`(tt (+ ${rep(n, () => 'x')}))`), [2, 31, 32]],
  indexes: [n => TT + XY(`(do ${rep(n, () => '(set! x (+ x 1))')} (tt (+ (+ ${rep(32, () => 'x')}) (+ ${rep(32, () => 'y')}) (+ ${rep(32, () => 'y')}))))`), [10, 50, 62, 66]],
  pending: [n => XY('(set! x 1)' + nest(n, '(if (< x 1) (do ', ') (set! x 3))', '(set! x 2)')), [10, 18, 19]],
  whiles: [n => XY(nest(n, '(while (< x 1) ', ')', '(set! x 2)')), [5, 38]],
  loops: [n => XY(rep(n, i => `(dotimes {i${i} 2} (set! x 1))`)), [2, 40, 62]],
  pieces: [n => rep(n, i => `(native-buffer {b${i}} 2 ${1 + i % 2})`), [128]],
  frame: [n => rep(n, i => `(native {f${i} ${rep(12, j => 'a' + j)}} {do ${rep(40, j => `=(v${j} a0)`)}})`), [14, 15]],
  full: [n => rep(n, i => `(native {f${i} x y} {do ${rep(60, j => `(set! x (+ (* x y) ${j + 300}))`)}})`), [3, 5]],
  and: [n => XY(`(and ${rep(n, i => `(< x ${i})`)})`), [32, 126]],
  shl: [n => XY(`(shl x ${n})`), [0, 1, 4, 7, 8, 9, 15, 16]],
  fill: [n => '(native-buffer {tt} 300)' + XY(`(buffer-fill tt 1 x ${n})`), [1, 128, 255, 256, 257]],
  copy: [n => '(native-buffer {tt} 300) (native-buffer {u} 260)' + XY(`(buffer-copy tt x u 0 ${n})`), [1, 127, 128, 129, 255, 256, 257]],
};

// What's put in a program to spoil it
const ODD = ['(', ')', '{', '}', '[', ']', '"a string"', '\\a', '\\space', 'nil', 'T', 't1', 't2', 'far1', 'f0', 'f1', 'f3', 'f5', 'a', 'b', 'x', 'y', 'i1', 'nowhere',
  '0', '1', '-1', '255', '256', '257', '32767', '32768', '65535', '65536', '-32768', '-32769', '1.5', '1/2', '#xFF', '#b101', '#o17', '#16rff', '#37r1', '#1r0', '#x', '#x-8000', '#',
  '1+', '1-', '+5', '-', '_', '1_000', '12a', '; a comment\n', '?(', '=(', '=(z', '?{', '.(', '#(', 'native', 'native-buffer', 'native-bank', 'native-export', 'def',
  '(native-bank)', '(native-export {f1 f3})', '(native-export {nobody})', '(def {k} 5)', '(def {k m} (+ 2 3))', '(def {k} (set! x 1))', '(native-buffer {t1} 5)', '(native-buffer {q} 9000)',
  '(native-buffer {q} 8 {1 2 3})', '(native-buffer {q} 2 {1 2 3})', '(native-buffer {q} 2 256)', '(native-buffer {q} (* 4 5) (+ 1 1))', '(do)', '(byte {x})', '(byte {})', '(byte {t1})',
  '(buffer-copy t1 0 t1 x 4)', '(buffer-copy t1 0 t2 x 4)', '(buffer-fill t1 0 x 65)', '(buffer-fill t1 0 0 64)', '(buffer-fill t1 0 1 64)', '(fd-read 0 t1)', '(fd-write 1 t1 60 8)',
  '(fd-write 1 t1 x 8)', '(fd-read x t1 (t1 2) y)', '(len t1)', '(len x)', '(set! nobody 1)', '(set! x 1)', '=(x 1)', '=({x} 2)', '(dotimes {i 3} (set! x i))',
  '(dotimes {i 300} (byte {i}) (set! x i))', '(dotimes {x 3} (set! x 1))', '(while (< x 3) (set! x (+ x 1)))', '(peek 65535)', '(poke 65535 1)', '(poke 34 255)', '(poke 34 256)', '(quot x 0)',
  '(rem 5 0)', '(shl x 16)', '(shl 1 15)', '(shl 1 16)', '(* 300 300)', '(- 40000)', '(f1)', '(f1 1)', '(f1 1 2)', '(f1 1 2 3)', '(f0 (f0 1))', '(if T NIL NIL)', '(if (< x 1) 1 T)', '(if 5 1 2)',
  '(not 5)', '(and)', '(not)', '(== 1)', '(== 1 2 3)', '(+ 1 T)', ...Object.keys(WORDS)];
const WHOLE = ODD.filter(x => !/^[()[\]{}]$|[({]$|;|^"/.test(x) || x.endsWith(')'));   // (... a whole thing each)
const GAME = path.join(__dirname, '..', '..', '..', 'games', 'golddigger', 'hylang');
const text = f => { try { return fs.readFileSync(path.join(GAME, f), 'latin1'); } catch (e) { return ''; } };

// Program seed of nativefuzz.js's (or now and then a file of Gold Digger's, if it's there), a thing or several in it taken out, put in, moved or changed
function damaged(seed) {
  let s = Math.imul(seed, 2654435761) >>> 0;
  const R = n => (s = (Math.imul(s, 1103515245) + 12345) >>> 0, (s >>> 8) % n), P = a => a[R(a.length)];
  let lines = (seed % 9 === 0 && text(P(['search.hl', 'start.hl', 'level.hl'])) || program(seed).text).split('\n');
  if (seed % 3 && lines.length < 40) lines = lines.filter(l => !/^\(native \{/.test(l) || R(2));
  const T = lines.join('\n').match(/;[^\n]*|"[^"]*"|\s+|[()[\]{}]|[^\s()[\]{};"]+/g) || [];
  const from = p => { while (p > 0 && /^[\s)\]};]/.test(T[p])) p--; return p; };   // (A whole thing's start, at p or before; and past its end)
  const past = p => {
    if (!/[({[]$/.test(T[p]) || /^"/.test(T[p])) return p + 1;
    for (let d = 0; p < T.length; p++) { if (/^[({[]$/.test(T[p])) d++; else if (/^[)}\]]$/.test(T[p]) && --d === 0) return p + 1; }
    return p;
  };
  for (let k = 1 + R(seed % 4 ? 1 : 4); k; k--) {
    let p = R(T.length);
    for (let q = 0; q < 20 && /^\s/.test(T[p]); q++) p = R(T.length);
    if (R(8)) {                                               // A whole thing
      p = from(p);
      const n = past(p) - p, w = ' ' + P(WHOLE) + ' ';
      switch (R(6)) {
        case 0: T.splice(p, n); break;
        case 1: T.splice(p + n, 0, ' ', ...T.slice(p, p + n)); break;
        case 2: { const a = from(R(T.length)), its = T.slice(a, past(a)); T.splice(p, n, ' ', ...its, ' '); break; }
        case 3: T.splice(p, 0, w); break;
        default: T.splice(p, n, w);
      }
    } else switch (R(7)) {                                    // A word, or a bracket
      case 0: T.splice(p, 1); break;
      case 1: T.splice(p, 0, T[p] + ' '); break;
      case 2: T[p] = T[R(T.length)]; break;
      case 3: case 4: T[p] = ' ' + P(ODD) + ' '; break;
      default: T.splice(p, 0, ' ' + P(ODD) + ' ');
    }
  }
  return T.join('');
}

module.exports = { REFUSED, REFUSED_C, LIMITS, damaged };
