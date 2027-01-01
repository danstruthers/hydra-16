#!/usr/bin/env node
// sheetref.js: what a sheet's cells come to, worked out on the PC (programs/sheet's rules, docs/design/plans/SHEET.md, on
// numref.js's numbers): the reference the program's tests check it against.  It's made another way than the program is: its
// formulas are read by functions that call each other, and its cells are worked out in the order they need (those with
// nothing left to wait for first; what's left over goes round in a circle).
//
// Usage: node sheetref.js FILE [CELL=TEXT ...]     as sheet -p FILE CELL=TEXT ...
// From Node: { Sheet, random, changed } = require('./sheetref.js')
//   s = new Sheet(text); s.put('B2', '=A1*2'); s.work(); s.print(); s.show('B2', width); s.file()
//   s.copy(from, to) s.fill(block, down) s.empty(block) s.lines(rows, out, at, n) s.width(c, n) s.places(c, n)   the menu's: false:
//                      refused, and the sheet as it was.  A block: [c, r, c2, r2], a cell: [c, r] (from 0)
//   changed(seed, n)   a sheet made at random, and n things done to it at the screen: { text, steps: [{ keys, file }] }, the keys
//                      for each, and the file it should save after it
//   random(seed)       a file's text, made at random, and changes to it: { text, changes: [[cell, text] ...] }
'use strict';
const N = require('./numref.js');

const COLS = 52, ROWS = 999, ROOM = 255;
const ERRORS = { DIV0: 'div0', BIG: 'big', ROOM: 'big' };
const err = e => ({ t: 'err', v: e }), num = v => ({ t: 'num', v }), text = v => ({ t: 'text', v }), NONE = { t: 'none' };
class Unread extends Error { constructor(e) { super(e); this.e = e; } }

// A number's sum: its result, or what's wrong with it (too long for a cell too)
function sum(f) {
  try {
    const v = f();
    return N.encode(v).length > ROOM ? err('big') : num(v);
  } catch (e) { if (e instanceof RangeError && /Too big|Maximum BigInt/.test(e.message)) return err('big'); if (!(e instanceof N.NumError)) throw e; return err(ERRORS[e.code] || 'num'); }
}
const col = s => [...s.toUpperCase()].reduce((n, c) => n * 26 + c.charCodeAt(0) - 64, 0) - 1;
const colName = c => (c >= 26 ? String.fromCharCode(64 + Math.floor(c / 26)) : '') + String.fromCharCode(65 + c % 26);
const key = (c, r) => c * 1000 + r;                         // (r from 0)
const CELL = /^\$?([A-Za-z]{1,2})\$?([0-9]{1,3})(?![A-Za-z0-9_(])/;
function cellAt(s) {
  const m = CELL.exec(s);
  return m && col(m[1]) < COLS && +m[2] > 0 ? { c: col(m[1]), r: +m[2] - 1, n: m[0].length } : null;
}

// A formula with each of its cells and blocks as f has it: f([[c, r, $c, $r] ...], one or two of them) gives them, or null (#ref)
const PLACE = /"[^"]*"?|(?<![A-Za-z0-9_.#])(\$?[A-Za-z]{1,2}\$?[0-9]{1,3})(?![A-Za-z0-9_(])(?: *: *(\$?[A-Za-z]{1,2}\$?[0-9]{1,3})(?![A-Za-z0-9_(]))?/g;
function placed(typed, f) {
  const at = s => { const a = s && cellAt(s); return a ? [a.c, a.r, s[0] === '$', s.indexOf('$', 1) > 0] : null; };
  const name = ([c, r, $c, $r]) => ($c ? '$' : '') + colName(c) + ($r ? '$' : '') + (r + 1);
  return typed.replace(PLACE, (all, one, two) => {
    if (!one) return all;
    const a = at(one), b = at(two);
    if (!a) return b ? all.slice(0, all.length - two.length) + placed('' + two, f) : all;
    if (two && !b) return placed(one, f) + all.slice(one.length);
    const was = b ? [a, b] : [a], is = f(was.map(x => [...x]));
    return is === null ? '#ref' : is.every((x, k) => x[0] === was[k][0] && x[1] === was[k][1]) ? all : is.map(name).join(':');
  });
}

// ---- Formulas: read into a tree

const ONE = ['sqrt', 'exp', 'log', 'sin', 'cos', 'tan', 'atan', 'abs', 'floor', 'truncate', 'fib', 'numerator', 'denominator', 'rational', 'random', 're', 'im', 'not', 'round'];
const TWO = ['gcd', 'pow', 'complex', 'fixed', 'round'], MANY = ['and', 'or', 'sum', 'average', 'min', 'max', 'count'], BLOCKS = MANY.slice(2);
const NAMES = [...new Set([...ONE, ...TWO, ...MANY, 'if', 'pi', 'e', 'i'])];

function parseNumber(w) {
  try { return N.parse(w.startsWith('.') ? '0' + w : w); } catch (e) { return null; }
}
function read(src) {
  let p = 0;
  const bad = (e = 'formula') => { throw new Unread(e); };
  const space = () => { while (src[p] === ' ') p++; };
  const next = () => { space(); return src[p]; };
  function args(f) {                                        // (After its "(")
    const a = [];
    for (;;) {
      space();
      const c = BLOCKS.includes(f) && cellAt(src.slice(p));
      if (c && /^ *:/.test(src.slice(p + c.n))) {
        p += c.n; space(); p++; space();
        const d = cellAt(src.slice(p));
        if (!d) bad();
        p += d.n;
        a.push({ block: [Math.min(c.c, d.c), Math.min(c.r, d.r), Math.max(c.c, d.c), Math.max(c.r, d.r)] });
        if (!',)'.includes(next() || '?')) bad();
      } else a.push(compared());
      const s = next();
      if (s !== ',' && s !== ')') bad();
      p++;
      if (s === ')') break;
    }
    const n = a.length;
    if (!(MANY.includes(f) || (f === 'if' ? n === 3 : (ONE.includes(f) && n === 1) || (TWO.includes(f) && n === 2)))) bad();
    return a;
  }
  function primary() {
    const c = next();
    if (c === undefined) bad();
    if (c === '(') { p++; const x = compared(); if (next() !== ')') bad(); p++; return x; }
    if (/[0-9.]/.test(c)) {
      const w = /^[0-9._]*i?/.exec(src.slice(p))[0], v = parseNumber(w);
      if (v === null || v === undefined) bad();
      p += w.length;
      return { v: num(v) };
    }
    if (c === '#') {
      const w = /^#x[0-9A-F]+/.exec(src.slice(p));
      if (!w) bad();
      p += w[0].length;
      return { v: num(N.parse(w[0])) };
    }
    if (c === '"') {
      const m = /^"((?:[^"]|"")*)"/.exec(src.slice(p));
      if (!m) bad();
      p += m[0].length;
      return { v: text(m[1].replace(/""/g, '"')) };
    }
    const at = cellAt(src.slice(p));
    if (/^#ref/i.test(src.slice(p))) bad('ref');
    if (at) { p += at.n; if (next() === ':') bad(); return { cell: key(at.c, at.r) }; }
    const w = /^[A-Za-z][A-Za-z0-9_]*/.exec(src.slice(p));
    if (!w) bad();
    const f = w[0].toLowerCase();
    if (!NAMES.includes(f)) bad('name');
    p += f.length;
    if (f === 'pi') return { v: num(N.pi()) };
    if (f === 'e') return { v: num(N.exp(1n)) };
    if (f === 'i') return { v: num(N.complex(0n, 1n)) };
    if (next() === '(') { p++; return { f, a: args(f) }; }
    if (!ONE.includes(f)) bad();
    return { f, a: [unary()] };
  }
  const isBefore = () => {                                  // Is it a function with no "(" (sqrt 2)?  It's as - is
    const w = /^([A-Za-z]+)(?![A-Za-z0-9_])/.exec(src.slice(p)), f = w && w[1].toLowerCase();
    return w && !cellAt(src.slice(p)) && NAMES.includes(f) && !['pi', 'e', 'i'].includes(f) && !/^ *\(/.test(src.slice(p + w[1].length));
  };
  function unary() {
    const c = next();
    if (c === '-') { p++; return { op: 'neg', a: [unary()] }; }
    if (c === '+') { p++; return unary(); }
    if (isBefore()) return primary();
    const x = primary();
    if (next() !== '^') return x;
    p++;
    return { op: '^', a: [x, unary()] };
  }
  const left = (inner, re) => () => {
    let x = inner();
    for (;;) {
      space();
      const m = re.exec(src.slice(p));
      if (!m) return x;
      p += m[0].length;
      x = { op: m[0], a: [x, inner()] };
    }
  };
  const compared = left(left(left(unary, /^[*/%]/), /^[-+]/), /^(<=|>=|<>|[=<>])/);
  const x = compared();
  if (next() !== undefined) bad();
  return x;
}
function needs(x, out = []) {                               // The cells it names: keys, and blocks
  if (x.cell !== undefined) out.push(x.cell);
  if (x.block) for (let c = x.block[0]; c <= x.block[2]; c++) for (let r = x.block[1]; r <= x.block[3]; r++) out.push(key(c, r));
  for (const y of x.a || []) needs(y, out);
  return out;
}

// ---- Working out

const power = (x, y) => { let n; try { n = N.toRational(y); } catch (e) { return N.rpow(x, y); } return typeof n === 'bigint' ? whole(x, n) : N.rpow(x, y); };
function whole(x, n) {                                      // (One that can't fit isn't worked out)
  const size = N.encode(x).length;
  if (x !== 0n && x !== 1n && x !== -1n && !N.isZero(x) && (n < 0n ? -n : n) > 3000n) throw new N.NumError('BIG');
  return size ? N.pow(x, n) : 0n;
}
const order = (a, b) => {
  if (a.t === 'text' || b.t === 'text') {
    if (a.t === 'num') return -1;
    if (b.t === 'num') return 1;
    const x = (a.v || '').toUpperCase(), y = (b.v || '').toUpperCase();
    return x < y ? -1 : x > y ? 1 : 0;
  }
  return N.cmp(a.v || 0n, b.v || 0n);
};
const FNS = {
  sqrt: N.sqrt, exp: N.exp, log: N.log, sin: x => N.trig(x, 0), cos: x => N.trig(x, 1), tan: x => N.trig(x, 2), atan: N.atan,
  abs: x => N.kind(x) === N.KIND.COMPLEX ? N.cabs(x) : N.abs(x), floor: N.floor, truncate: N.truncate, fib: x => { if (N.toRational(x) > 5000n) throw new N.NumError('BIG'); return N.fib(x); }, numerator: N.numerator, denominator: N.denominator,
  rational: N.toRational, re: x => N.part(x, 0), im: x => N.part(x, 1), not: x => N.sign(x) === 0 ? 1n : 0n,
  gcd: N.gcd, pow: power, complex: N.complex,
};
const places = v => { let n; try { n = N.toRational(v); } catch (e) { return null; } return typeof n === 'bigint' && n >= -60n && n <= 60n ? Number(n) : null; };
function round(x, d) {
  if (d === 0) return N.round(x);
  const s = N.pow(10n, BigInt(Math.abs(d)));
  if (d < 0) return N.mul(N.round(N.div(x, s)), s);
  return N.toFixed(N.div(N.round(N.mul(x, s)), s), d);
}

class Sheet {
  constructor(src = '') {
    this.cells = new Map(); this.widths = Array(COLS).fill(10); this.decimals = Array(COLS).fill(null);
    this.ncols = this.nrows = 0;
    for (const l of src.split('\n')) {
      let m;
      if (!l || l[0] === '#') continue;
      if ((m = /^width ([A-Z]+) (\d+)$/.exec(l))) this.widths[col(m[1])] = +m[2];
      else if ((m = /^format ([A-Z]+) (\d)$/.exec(l))) this.decimals[col(m[1])] = +m[2];
      else if ((m = /^([A-Z]+\d+) (.*)$/.exec(l))) this.put(m[1], m[2]);
      else throw new Error('not a cell: ' + l);
    }
  }
  put(name, typed) {
    const { c, r } = cellAt(name), k = key(c, r);
    if (typed === '') { this.cells.delete(k); return; }
    const x = { typed, c, r };
    if (typed[0] === '=') {
      try { x.tree = read(typed.slice(1)); x.needs = needs(x.tree); } catch (e) { if (!(e instanceof Unread)) throw e; x.v = err(e.e); }
    } else if (typed[0] === "'") x.v = text(typed.slice(1));
    else {
      const m = /^([-+]?)(\.?[0-9].*)$/.exec(typed), v = m && parseNumber(m[2]);
      x.v = v === null || v === undefined ? text(typed) : num(m[1] === '-' ? N.neg(v) : v);
    }
    this.cells.set(k, x);
    this.ncols = Math.max(this.ncols, c + 1); this.nrows = Math.max(this.nrows, r + 1);
  }
  work() {
    const waits = new Map(), users = new Map(), ready = [];
    for (const [k, x] of this.cells) if (x.tree) {
      const on = new Set(x.needs.filter(n => this.cells.has(n) && this.cells.get(n).tree));
      waits.set(k, on.size);
      for (const n of on) { if (!users.has(n)) users.set(n, []); users.get(n).push(k); }
      if (!on.size) ready.push(k);
      x.v = err('circle');
    }
    while (ready.length) {
      const k = ready.pop(), x = this.cells.get(k), v = this.eval(x.tree);
      x.v = v.t === 'none' ? num(0n) : v;
      for (const u of users.get(k) || []) { waits.set(u, waits.get(u) - 1); if (!waits.get(u)) ready.push(u); }
    }
    return this;
  }
  at(k) { const x = this.cells.get(k); return x ? x.v : NONE; }
  eval(x) {
    if (x.v) return x.v;
    if (x.cell !== undefined) return this.at(x.cell);
    if (BLOCKS.includes(x.f)) return this.several(x);
    const a = x.a.map(y => this.eval(y)), wrong = a.find(y => y.t === 'err'), n = y => y.t === 'none' ? 0n : y.v;
    if (x.op) {
      if (wrong) return wrong;
      if (/^[<>=]/.test(x.op)) { const o = order(a[0], a[1]); return num({ '=': o === 0, '<>': o !== 0, '<': o < 0, '>': o > 0, '<=': o <= 0, '>=': o >= 0 }[x.op] ? 1n : 0n); }
      if (a.some(y => y.t === 'text')) return err('text');
      const [p, q] = a.map(n);
      return sum({ neg: () => N.neg(p), '+': () => N.add(p, q), '-': () => N.sub(p, q), '*': () => N.mul(p, q), '/': () => N.div(p, q), '%': () => N.idiv(p, q).r, '^': () => power(p, q) }[x.op]);
    }
    const first = a.find(y => y.t === 'err' || y.t === 'text');  // (A function's first argument that isn't a number)
    if (x.f === 'if') return a[0].t === 'err' ? a[0] : a[0].t === 'text' ? err('text') : N.sign(n(a[0])) !== 0 ? a[1] : a[2];
    if (first) return first.t === 'err' ? first : err('text');
    if (x.f === 'and' || x.f === 'or') return num(a[x.f === 'and' ? 'every' : 'some'](y => N.sign(n(y)) !== 0) ? 1n : 0n);
    if (x.f === 'round' || x.f === 'fixed') {
      const d = a[1] ? places(n(a[1])) : 0;
      return d === null || (x.f === 'fixed' && d < 0) ? err('num') : sum(() => x.f === 'fixed' ? N.toFixed(n(a[0]), d) : round(n(a[0]), d));
    }
    return sum(() => FNS[x.f](...a.map(n)));
  }
  several(x) {
    const vs = [];
    for (const y of x.a) {
      if (y.block) for (let c = y.block[0]; c <= y.block[2]; c++) for (let r = y.block[1]; r <= y.block[3]; r++) vs.push(this.at(key(c, r)));
      else vs.push(this.eval(y));
    }
    const ns = vs.filter(v => v.t === 'num').map(v => v.v);
    if (x.f === 'count') return num(BigInt(ns.length));
    const f = { sum: N.add, average: N.add, min: (a, b) => N.cmp(b, a) < 0 ? b : a, max: (a, b) => N.cmp(b, a) > 0 ? b : a }[x.f];
    let t = null;
    for (const v of vs) {                                   // (What goes wrong first is what it comes to)
      if (v.t === 'err') return v;
      if (v.t !== 'num') continue;
      t = t === null ? v : sum(() => f(t.v, v.v));
      if (t.t === 'err') return t;
    }
    if (t === null) return x.f === 'average' ? err('div0') : num(0n);
    return x.f === 'average' ? sum(() => N.div(t.v, BigInt(ns.length))) : t;
  }
  // ---- What the menu does
  typed(c, r) { const x = this.cells.get(key(c, r)); return x ? x.typed : ''; }
  set(c, r, t) { if (t !== this.typed(c, r)) this.put(colName(c) + (r + 1), t); }
  moved(t, dc, dr) {
    return t[0] !== '=' ? t : placed(t, ps => {
      for (const p of ps) { if (!p[2]) p[0] += dc; if (!p[3]) p[1] += dr; if (p[0] < 0 || p[0] >= COLS || p[1] < 0 || p[1] >= ROWS) return null; }
      return ps;
    });
  }
  // [[c, r, text] ...] put, if none is too long
  puts(l) { if (l.some(x => x[2].length > 200)) return false; for (const x of l) this.set(...x); return true; }
  copy([c, r, c2, r2], [tc, tr]) {
    const l = [];
    if (tc + c2 - c >= COLS || tr + r2 - r >= ROWS) return false;
    for (let y = r; y <= r2; y++) for (let x = c; x <= c2; x++) l.push([x + tc - c, y + tr - r, this.moved(this.typed(x, y), tc - c, tr - r)]);
    return this.puts(l);
  }
  fill([c, r, c2, r2], down) {
    const l = [];
    for (let y = r; y <= r2; y++) for (let x = c; x <= c2; x++) l.push([x, y, down ? this.moved(this.typed(x, r), 0, y - r) : this.moved(this.typed(c, y), x - c, 0)]);
    return this.puts(l);
  }
  empty([c, r, c2, r2]) { for (let y = r; y <= r2; y++) for (let x = c; x <= c2; x++) this.set(x, y, ''); return true; }
  lines(rows, out, at, n) {
    const i = rows ? 1 : 0, edge = rows ? ROWS : COLS, cells = new Map();
    n = Math.min(n, edge - at);
    if (!out && [...this.cells.values()].some(x => (rows ? x.r : x.c) >= edge - n)) return false;
    // (Where each line is after it, or null; a block ends at its last one that's left, or at the edge)
    const to = k => k < at ? k : out ? k < at + n ? null : k - n : k + n < edge ? k + n : null;
    const block = ps => {
      let [lo, hi] = ps.map(p => p[i]).sort((a, b) => a - b), turned = ps.length > 1 && ps[0][i] > ps[1][i];
      if (hi === undefined) hi = lo;
      const left = [];
      if (out) { for (let k = lo; k <= hi; k++) if (to(k) !== null) left.push(to(k)); } else if (to(lo) !== null) left.push(to(lo), to(hi) === null ? edge - 1 : to(hi));
      if (!left.length) return null;
      const ends = [Math.min(...left), Math.max(...left)];
      if (turned) ends.reverse();
      ps.forEach((p, k) => { p[i] = ends[k]; });
      return ps;
    };
    const texts = [];
    for (const x of this.cells.values()) {
      const c = rows ? x.c : to(x.c), r = rows ? to(x.r) : x.r;
      if (c !== null && r !== null) texts.push([c, r, x.typed[0] === '=' ? placed(x.typed, block) : x.typed]);
    }
    if (texts.some(x => x[2].length > 200)) return false;
    this.cells = cells;
    for (const [c, r, t] of texts) this.put(colName(c) + (r + 1), t);
    if (!rows) for (const [a, usual] of [[this.widths, 10], [this.decimals, null]]) {
      const more = Array(n).fill(usual);
      if (out) { a.splice(at, n); a.push(...more); } else { a.splice(at, 0, ...more); a.length = COLS; }
    }
    return true;
  }
  width(c, n) { this.widths[c] = n; return true; }
  places(c, n) { this.decimals[c] = n; return true; }
  file() {
    const l = ['# sheet 1'];
    for (let c = 0; c < COLS; c++) { if (this.widths[c] !== 10) l.push('width ' + colName(c) + ' ' + this.widths[c]); if (this.decimals[c] !== null) l.push('format ' + colName(c) + ' ' + this.decimals[c]); }
    for (const x of [...this.cells.values()].sort((a, b) => a.r - b.r || a.c - b.c)) l.push(colName(x.c) + (x.r + 1) + ' ' + x.typed);
    return l.join('\n') + '\n';
  }
  // A cell as it's shown, in width characters (0: as many as it takes)
  show(name, width = 0) { const { c, r } = cellAt(name); return this.shown(this.at(key(c, r)), this.decimals[c], width); }
  shown(v, d, width) {
    if (v.t === 'none') return '';
    if (v.t === 'err') return '#' + v.v;
    if (v.t === 'text') return v.v;
    const x = v.v, kind = N.kind(x);
    if (kind === N.KIND.COMPLEX || (kind === N.KIND.INT && d === null)) {
      const s = N.display(x);
      return width && s.length > width ? '#'.repeat(width) : s;
    }
    const q = N.toRational(x), f = typeof q === 'bigint' ? { n: q, d: 1n } : { n: q.num, d: q.den }, neg = f.n < 0n, a = neg ? -f.n : f.n;
    const cut = d === null, whole = (a / f.d).toString();
    if (cut) {                                              // 12 digits
      if (whole !== '0') d = Math.max(0, 12 - whole.length);
      else for (d = 12; d < 60 && a !== 0n && a * 10n ** BigInt(d - 11) < f.d; d++) ;
    }
    const made = d => {
      let s = ((a * 10n ** BigInt(d) * 2n + f.d) / (f.d * 2n)).toString().padStart(d + 1, '0');
      if (d) { s = s.slice(0, -d) + '.' + s.slice(-d); if (cut) s = s.replace(/\.?0+$/, ''); }
      return (neg && /[1-9]/.test(s) ? '-' : '') + s;
    };
    let s = made(d);
    if (width && s.length > width) {
      const dot = whole.length + (neg ? 1 : 0);
      if (dot <= width) s = made(Math.max(0, width - dot - 1));
      if (s.length > width) s = '#'.repeat(width);
    }
    return s;
  }
  print() {
    let out = '';
    for (let r = 0; r < this.nrows; r++) {
      const l = [];
      for (let c = 0; c < this.ncols; c++) l.push(this.shown(this.at(key(c, r)), this.decimals[c], 0));
      out += l.join('\t').replace(/\t+$/, '') + '\n';
    }
    return out;
  }
}

// ---- Sheets made at random

function random(seed, { rows = 9, cols = 6, changes = 6 } = {}) {
  let x = seed * 2654435761 >>> 0 || 1;
  const rnd = n => { x ^= x << 13; x >>>= 0; x ^= x >>> 17; x ^= x << 5; x >>>= 0; return x % n; }, pick = a => a[rnd(a.length)];
  const cell = (c = rnd(cols), r = rnd(rows)) => colName(c) + (r + 1);
  const ref = () => { const n = cell(); return rnd(8) ? n : rnd(2) ? n.toLowerCase() : n.replace(/^([A-Z]+)/, '$$$1$$'); };
  const block = () => { const c = rnd(cols), r = rnd(rows); return cell(c, r) + ':' + cell(Math.min(cols - 1, c + rnd(3)), Math.min(rows - 1, r + rnd(4))); };
  const number = () => pick([() => '' + rnd(10), () => '' + rnd(100000), () => rnd(1000) + '.' + String(rnd(100)).padStart(2, '0'), () => '0.' + String(rnd(1000000)).padStart(6, '0'), () => '.' + rnd(1000), () => rnd(100) + '.' + rnd(10) + '0',
    () => '' + rnd(1000000000) + rnd(1000000000) + '.' + rnd(1000)])();
  const words = ['Item', 'Pencils', 'Paper', 'card', 'CARD', 'Total cost', 'a "word"', 'x'];
  const e = n => n <= 0 ? pick([number, ref, ref, ref])() : pick([
    () => e(n - 1) + pick(['+', '-', '*', '/', ' + ', ' - ']) + e(n - 1), () => e(n - 1) + pick(['+', '-', '*', '/']) + e(n - 1), () => e(0) + '%' + pick(['7', '10', e(0)]), () => '-' + e(n - 1), () => '(' + e(n - 1) + ')',
    () => '(' + e(n - 1) + ')^' + pick(['2', '3', '-1', '0', '0.5']), () => pick(['sum', 'SUM', 'average', 'min', 'max', 'count']) + '(' + Array.from({ length: 1 + rnd(3) }, () => rnd(2) ? block() : e(n - 1)).join(pick([',', ', '])) + ')',
    () => 'if(' + cond(n - 1) + ', ' + either(n - 1) + ', ' + either(n - 1) + ')', () => 'round(' + e(n - 1) + ', ' + pick(['0', '1', '2', '2', '-1', '-2', '5']) + ')', () => pick(['round', 'floor', 'truncate', 'abs', 'numerator', 'denominator', 're', 'im', 'not', 'rational']) + '(' + e(n - 1) + ')',
    () => pick(['sqrt', 'sin', 'cos', 'atan', 'exp', 'log', 'tan']) + '(' + pick([number(), ref(), 'abs(' + ref() + ')']) + ')', () => pick(['sqrt ', 'abs ', 'floor ']) + e(0), () => 'fixed(' + e(n - 1) + ',' + rnd(6) + ')', () => 'gcd(' + e(0) + ',' + e(0) + ')',
    () => pick(['pi', 'e', '2i', 'i', '#xFF']) + pick(['*', '+']) + e(0), () => cond(n - 1), () => 'complex(' + ref() + ',' + number() + ')', () => 'pow(' + ref() + ',' + rnd(5) + ')', () => 'fib(' + rnd(40) + ')'])();
  const cond = n => pick([() => e(n) + pick(['=', '<>', '<', '>', '<=', '>=']) + e(n), () => ref() + '="' + pick(words).replace(/"/g, '""') + '"', () => pick(['and', 'or']) + '(' + cond(0) + ', ' + cond(0) + ')', () => 'not(' + cond(0) + ')'].slice(0, n > 0 ? 4 : 2))();
  const either = n => rnd(3) ? e(n) : '"' + pick(['many', 'few', '']) + '"';
  const broken = () => pick(['2*(3', 'foo(1)', '1+', ')', 'sum(A1:B2', 'A1:B2', 'max(A1:A3+1)', 'if(1,2)', 'A1 A2', '1..2', '"x', 'BA1', 'sum()', 'A1000', 'gcd(4)', '2,3']);
  const formula = () => '=' + (rnd(12) ? e(1 + rnd(3)) : rnd(3) ? e(0) : broken());
  const typed = () => { const t = pick([number, number, () => '-' + number(), () => rnd(50) + '/' + (1 + rnd(20)), () => pick(words), () => "'" + rnd(3000), () => '-', formula, formula, formula, formula, formula, formula])(); return t.length > 200 ? '1' : t; };
  let out = '# sheet 1\n';
  for (let c = 0; c < cols; c++) if (!rnd(3)) out += 'format ' + colName(c) + ' ' + rnd(5) + '\n';
  for (let r = 0; r < rows; r++) for (let c = 0; c < cols; c++) if (rnd(5)) out += cell(c, r) + ' ' + typed() + '\n';
  return { text: out, changes: Array.from({ length: changes }, () => [cell(), rnd(6) ? typed() : '']) };
}

// A sheet made at random, and what's done to it at the screen, by its keys: the menu's changes, cells typed, undo and redo
function changed(seed, n, { rows = 10, cols = 6 } = {}) {
  let x = (seed * 2246822519 >>> 0) || 1;
  const rnd = n => { x ^= x << 13; x >>>= 0; x ^= x >>> 17; x ^= x << 5; x >>>= 0; return x % n; };
  const made = random(seed, { rows, cols, changes: n });
  const s = new Sheet(made.text), steps = [], undo = [], redo = [];
  let now = s.file();
  const text = now, arrows = (dc, dr) => (dc < 0 ? '\x1b[D' : '\x1b[C').repeat(Math.abs(dc)) + (dr < 0 ? '\x1b[A' : '\x1b[B').repeat(Math.abs(dr));
  const back = (from, to) => { if (from.length) { to.push(now); now = from.pop(); } };
  for (let k = 0; k < n; k++) {
    const t = new Sheet(now), far = !rnd(12), c = far ? 47 + rnd(5) : rnd(cols), r = far ? 990 + rnd(9) : rnd(rows + 2), c2 = Math.max(0, Math.min(51, c + rnd(5) - 1)), r2 = Math.max(0, Math.min(998, r + rnd(6) - 1));
    const go = '/g' + colName(c) + (r + 1) + '\r', mark = arrows(c2 - c, r2 - r) + '\r', block = [Math.min(c, c2), Math.min(r, r2), Math.max(c, c2), Math.max(r, r2)], many = 1 + rnd(rnd(4) ? 3 : 30);
    const to = [rnd(8) ? rnd(cols + 1) : 51, rnd(8) ? rnd(rows + 3) : 998], w = 3 + rnd(40), d = rnd(6);
    const [keys, what] = [
      () => [go + '/c' + mark + arrows(Math.sign(to[0] - c) * Math.min(20, Math.abs(to[0] - c)), Math.sign(to[1] - r) * Math.min(20, Math.abs(to[1] - r))) + '\r', () => t.copy(block, [c + Math.sign(to[0] - c) * Math.min(20, Math.abs(to[0] - c)), r + Math.sign(to[1] - r) * Math.min(20, Math.abs(to[1] - r))])],
      () => { const way = c === c2 ? 'd' : r === r2 ? 'r' : rnd(2) ? 'd' : 'r'; return [go + '/f' + mark + (c !== c2 && r !== r2 ? way : ''), () => t.fill(block, way === 'd')]; },
      () => [go + '/ir\x15' + many + '\r', () => t.lines(true, false, r, many)], () => [go + '/ic\x15' + Math.min(52, many) + '\r', () => t.lines(false, false, c, Math.min(52, many))],
      () => [go + '/dr\x15' + Math.min(many, 4) + '\r', () => t.lines(true, true, r, Math.min(many, 4))], () => [go + '/dc\x15' + Math.min(many, 2) + '\r', () => t.lines(false, true, c, Math.min(many, 2))],
      () => [go + '/db' + mark, () => t.empty(block)], () => [go + '/w\x15' + w + '\r', () => t.width(c, w)], () => [go + '/p\x15' + (d < 5 ? d : 'all') + '\r', () => t.places(c, d < 5 ? d : null)],
      () => { const [n, v] = made.changes[k]; return ['/g' + n + '\r' + (v === '' ? '\x1b[3~' : '\r\x15' + v + '\r\x1b'), () => { const a = cellAt(n); t.set(a.c, a.r, v); return true; }]; },
      () => [rnd(2) ? '\x1a' : '/u', null], () => [rnd(2) ? '\x19' : '/r', null],
    ][[0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 6, 7, 8, 9, 9, 10, 10, 10, 11][rnd(19)]]();
    if (!what) {
      if (/^(\x1a|\/u)$/.test(keys)) back(undo, redo); else back(redo, undo);
    } else if (what() && t.file() !== now) { undo.push(now); redo.length = 0; now = t.file(); }
    steps.push({ keys, file: now });
  }
  return { text, steps, undone: undo.length, first: undo.length ? undo[0] : now };
}

if (require.main === module) {
  const [f, ...more] = process.argv.slice(2);
  if (!f) { console.error('usage: node sheetref.js FILE [CELL=TEXT ...]'); process.exit(2); }
  const s = new Sheet(require('fs').readFileSync(f, 'latin1').replace(/\r/g, ''));
  for (const m of more) s.put(m.slice(0, m.indexOf('=')), m.slice(m.indexOf('=') + 1));
  process.stdout.write(s.work().print());
}
// ---- CSV files (bank/sheetio): bytes as a Latin-1 string.  A character's the console's: its euro is $A4; and one of a pair of
// quotes is a ", but not the file's ($01, till its cells are read)
const PAST = { '\u2010': '-', '\u2011': '-', '\u2013': '-', '\u2014': '-', '\u2018': "'", '\u2019': "'", '\u201C': '\x01', '\u201D': '\x01', '\u2022': '*', '\u2026': '.', '\u20AC': '\xA4', '\u2212': '-', '\u00A0': ' ', '\uFEFF': '' };
const decoded = s => s.replace(/[\xC2-\xDF][\x80-\xBF]|[\xE0-\xEF][\x80-\xBF]{2}|[\xF0-\xF4][\x80-\xBF]{3}/g, m => { const c = Buffer.from(m, 'latin1').toString('utf8'); return c in PAST ? PAST[c] : c > '\xFF' ? '?' : c; }).replace(/[\r\0]/g, '');
const encoded = s => s.replace(/[\x80-\xFF]/g, c => Buffer.from(c === '\xA4' ? '\u20AC' : c, 'utf8').toString('latin1'));
// A cell's text in a CSV file as it's typed in the sheet
function cleaned(s, sep) {
  const t = s.replace(/^ +| +$/g, ''), m = /^(\(?)([-+]?)([$\xA3\xA4]?)(\d+(?:,\d+)*)?(?:(\.)(\d*))?([eE][-+]\d+)?(%?)(\)?)$/.exec(t);
  const whole = m && (m[4] || ''), commas = whole && whole.includes(',');
  if (!m || !(whole + (m[6] || '')) || !!m[1] !== !!m[9] || (commas && (sep === ';' || !/^\d{1,3}(,\d{3})+$/.test(whole)))) return /^'/.test(s) || /^ *[-+]?[\d.]*\d[\d.]*\/[\d.]*\d[\d.]* *$/.test(s) ? "'" + s : s;
  const made = /^ /.test(s) || m[1] || m[3] || commas || m[7] || m[8];
  if (!made) return /^0\d/.test(whole) ? "'" + s : s;
  let digits = whole.replace(/,/g, ''), point = digits.length + (m[7] ? parseInt(m[7].slice(1), 10) : 0) - (m[8] ? 2 : 0);
  digits += m[6] || '';
  if (point <= 0) { digits = '0'.repeat(1 - point) + digits; point = 1; }
  digits = digits.padEnd(point, '0');
  const a = digits.slice(0, point).replace(/^0+(?=\d)/, ''), b = digits.slice(point);
  return ((m[1] !== '') !== (m[2] === '-') ? '-' : '') + a + (b && '.' + b);
}
// A CSV file's cells: [[name, typed] ...]
function fromCsv(src) {
  let first = '', q = false;
  for (const c of src.split('\n')[0]) { if (c === '"') q = !q; else if (!q) first += c; }
  const n = c => first.split(c).length - 1, sep = ['\t', ';'].find(c => n(c) && n(c) >= n(',') / 2) || ',', all = [], s = decoded(src);
  const one = new RegExp(' *"((?:[^"]|"")*)" *(' + sep + '|\n|$)|([^' + sep + '\n]*)(' + sep + '|\n|$)', 'y');
  let c = 0, r = 0;
  while (one.lastIndex < s.length) {
    const m = one.exec(s), t = m[1] !== undefined ? m[1].replace(/""/g, '"').replace(/\n/g, ' ') : m[3], after = m[1] !== undefined ? m[2] : m[4];
    if (t.trim()) all.push([colName(c) + (r + 1), cleaned(t.replace(/\x01/g, '"'), sep)]);
    if (after === '\n') { c = 0; r++; } else c++;
  }
  return { cells: all, sep };
}
// A sheet as a CSV file: its formulas, or what they come to
function toCsv(s, formulas, sep = ',') {
  const rows = [], used = [...s.cells.values()], nr = Math.max(0, ...used.map(x => x.r + 1)), nc = Math.max(0, ...used.map(x => x.c + 1));
  for (let r = 0; r < nr; r++) rows.push(Array.from({ length: nc }, (_, c) => {
    const x = s.cells.get(key(c, r)), t = !x ? '' : !formulas ? s.show(colName(c) + (r + 1)) : x.typed[0] === "'" ? x.typed.slice(1) : x.v.t === 'num' && !x.tree && x.typed.includes('/') ? '=' + x.typed : x.typed;
    return /^ | $|"/.test(t) || t.includes(sep) ? '"' + t.replace(/"/g, '""') + '"' : t;
  }).join(sep) + '\n');
  return (used.some(x => /[\x80-\xFF]/.test(x.typed)) ? '\xEF\xBB\xBF' : '') + encoded(rows.join(''));
}
const dice = seed => { let x = seed * 2654435761 >>> 0 || 1; return n => { x ^= x << 13; x >>>= 0; x ^= x >>> 17; x ^= x << 5; x >>>= 0; return x % n; }; };
// A CSV file made at random, as PCs write them
function randomCsv(seed, { rows = 12, cols = 6, sep = ',' } = {}) {
  const die = dice(seed), pick = l => l[die(l.length)], digits = n => String(1 + die(9)) + Array.from({ length: n }, () => die(10)).join('');
  const money = () => digits(die(6)).replace(/\B(?=(\d{3})+$)/g, ',') + pick(['', '.' + die(10) + die(10)]);
  const field = () => pick([
    () => '', () => '', () => '', () => digits(die(5)), () => '-' + digits(die(3)) + '.' + die(1000), () => '0.' + die(1000), () => money(), () => '$' + money(), () => '-$' + money(), () => '(' + money() + ')', () => ' ' + money() + ' ', () => '\xC2\xA3' + die(99), () => '\xE2\x82\xAC' + die(99) + '.50',
    () => die(200) + '%', () => '-0.0' + die(99) + '%', () => digits(0) + '.' + die(100) + 'E+' + String(die(12)).padStart(2, '0'), () => digits(0) + '.' + die(100) + 'e-' + String(die(12)).padStart(2, '0'), () => '0' + digits(4), () => '00', () => digits(0) + '/' + digits(0), () => '12/31/2026', () => '2026-12-' + (10 + die(20)),
    () => '10:' + (10 + die(49)), () => pick(['Pencils', 'two words', "'tis", 'caf\xC3\xA9', 'a \xE2\x80\x93 b', '\xE2\x80\x9Cquoted\xE2\x80\x9D', 'no \xE4\xB8\xAD', 'say "hi"', 'a, b', 'x;y', 'tab\there', 'two\nlines', ' spaces ', '1,23', '1,2345', '(', '$', '-', '5 apples', '1e5', '5%%', '(5', '1/2/3', '=foo(1)', '=1+', '"']),
    () => '=A' + (1 + die(rows)) + '*2', () => '=sum(B1:B' + (1 + die(rows)) + ')', () => '=if(C1>5,"yes","no, ""never""")',
  ])();
  const all = Array.from({ length: rows }, (_, r) => Array.from({ length: cols }, () => { const t = r ? field() : pick(['Name', 'Price', 'a, b', 'How many', '']); return t.includes(sep) || /["\n]/.test(t) || die(8) === 0 ? pick(['', '', ' ']) + '"' + t.replace(/"/g, '""') + '"' : t; }));
  const end = pick(['\r\n', '\n']), text = all.map(l => l.join(sep)).join(end) + pick(['', end]);
  return pick(['', '\xEF\xBB\xBF']) + text;
}

module.exports = { Sheet, random, changed, fromCsv, toCsv, randomCsv };
