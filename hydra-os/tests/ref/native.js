#!/usr/bin/env node
// ****************************************************************************
// native.js: the compiler of hylang's native functions in JavaScript, the reference the one on the Hydra (modules/native) is
// checked against: for the same source both make the same bytes, and refuse the same with the same words.  Its parts are the
// assembly's, by the same names, so either can be read by the other.  docs/design/plans/NATIVE.md has the language.
//   here           the reader, a unit (its functions, buffers and banks), a function's text made a tree; the stream and the file
//   nativegen.js   a tree made code
//   nativeeval.js  the code run on a 65C02 alone, and the same tree worked out as ordinary hylang means it
//
// Usage: node native.js [-c] [-l] [-o OUT] FILE.hl ...     compiled: what it makes, a line each (-l: each function's code, as hex)
// From Node: { Unit, Refuse, ABI, build } = require('./native.js')
//   u = new Unit({ check, inc }); u.add([{ name, text }, ...]); u.images, u.stream(), u.state(); Unit.from(state, opts)
//   A refusal is a Refuse, its message whole (rules.hl:12: step: ...)
//
// How it goes, as on the Hydra: each file is made tokens, and its top-level forms are taken in order (the buffers get their places,
// the functions are noted).  Then a function at a time, those it calls first (none can call itself, so there's always such an
// order): its tokens made a tree, every name found and every mistake but the numbers' said (parse), its code made in one walk of
// the tree (nativegen.js), the branches' lengths settled, and the code put at its bank's end.  So whatever it calls has its
// place already, and nothing has to be put right after.
'use strict';

class Refuse extends Error {}

// What the code knows of hylang (modules/hylang: hylang.cfg's PINNED, vm.inc's assert): the same in native.inc
const ABI = { zp: 0x62, intr: 0x6EF7, nsp: 0x78F8, frames: 0x7908, frend: 0x7EF8 };
const FORM = 1;                                             // (The file's form, and a bank's head)
const BANK = 0x8000, BEND = 0xA000, BUF0 = 0x8008;          // A bank; a whole bank's buffer begins 8 on
const NBANKS = 8, MAXFN = 255, MAXBUF = 128, MAXCONST = 128, MAXARG = 12, MAXVAR = 64, MAXTMP = 24, MAXNAME = 63;
// The most a function can have: nodes in its tree, forms one in another, bytes of code before its branches are settled, labels, branches
// and labels together, messages of its checks'
// at once; and the whole unit: its names' letters, ways into other banks, pieces put in the banks.  (all: a tree's nodes with the code's own;
// tree: nodes one in another; lines and open: a file's, and brackets open)
const MAX = { nodes: 400, deep: 40, code: 4000, labels: 255, fixes: 512, said: 64, all: 512, tree: 64, pend: 64, lines: 16383, open: 100, names: 10240, far: 512, pieces: 800 };
const LONG = 'it\'s too long: make two of it', DEEP = 'it\'s nested too deep: make two of it', PIECES = 'it\'s in too many pieces: make two programs of it';
const TABLE = 0x800C, HEADCODE = 0x8014;                    // The banks' numbers; the code every bank has

// ---- The reader: a text's tokens
//   { t: '(' '{' '[' ')' 'num' 'name' 'str' 'char', line, v }; the prefixes ? = : are the names if, set, def in the list
const CLOSE = { '(': ')', '{': '}', '[': ']' }, PREFIX = { '?': 'if', '=': 'set', ':': 'def' };
function tokens(text, file, out, names = new Names()) {
  const open = [], isEnd = c => c === undefined || /[\t-\r ()[\]{};"]/.test(c), more = () => { if (++line > MAX.lines) no('a file is ' + MAX.lines + ' lines at most', MAX.lines); };
  const opens = c => { if (open.length === MAX.open) no('it\'s nested too deep'); open.push([c, line]); };
  const word = v => { if (!names.add(v)) no('there are too many names: make two programs of it'); return v; };
  let i = 0, line = 1;
  const no = (what, at) => { throw new Refuse((file ? file + ':' + (at || line) + ': ' : '') + what); };
  for (;;) {
    const c = text[i];
    if (c === undefined) break;
    if (c === '\n') { more(); i++; continue; }
    if (/[\t-\r ]/.test(c)) { i++; continue; }
    if (c === ';') { while (text[i] !== undefined && text[i] !== '\n') i++; continue; }
    if (CLOSE[c]) { opens(c); out.push({ t: c, line, file }); i++; continue; }
    if (c === ')' || c === '}' || c === ']') {
      const o = open.pop();
      if (!o) no(c + ' with nothing open');
      if (CLOSE[o[0]] !== c) no(c + ' where ' + CLOSE[o[0]] + ' is wanted');
      out.push({ t: ')', line, file }); i++; continue;
    }
    if (c === '"') {
      const at = line;
      for (i++; text[i] !== '"'; i++) { if (text[i] === undefined) no('a string is never closed', at); if (text[i] === '\n') more(); if (text[i] === '\\') { i++; if (text[i] === '\n') more(); } }
      i++; out.push({ t: 'str', line, file }); continue;
    }
    if (c === '\\') { i += 2; while (!isEnd(text[i])) i++; out.push({ t: 'char', line, file }); continue; }
    if (PREFIX[c] && CLOSE[text[i + 1]]) { opens(text[i + 1]); out.push({ t: text[i + 1], line, file }, { t: 'name', v: PREFIX[c], line, file }); i += 2; continue; }
    let w = '';
    while (!isEnd(text[i])) w += text[i++];
    if (CLOSE[text[i]] && /[#@.~]$/.test(w) && w.length === 1) no(w + text[i] + ' isn\'t for a native function');
    if (w.length > MAXNAME) no('a name is ' + MAXNAME + ' letters at most');
    w = w.replace(/[A-Z]/g, c => c.toLowerCase());
    const n = number(w);
    if (n === null || /^1[-+]$/.test(w)) out.push({ t: 'name', v: word(w), line, file });
    else if (n === undefined || n < -32768 || n > 65535) no(w + ' isn\'t a whole number from -32768 to 65535');
    else out.push({ t: 'num', v: n, line, file });
  }
  if (open.length) no('a ' + open[open.length - 1][0] + ' is never closed', open[open.length - 1][1]);
}
// The names met, the language's own first, each with a little more than its letters: so much of them at most
class Names {
  constructor() { this.all = new Set(); this.n = 0; for (const w of [...Object.keys(WORDS), 't', 'nil', ...TOP]) this.add(w); }
  add(w) { if (this.all.has(w)) return true; this.all.add(w); this.n += 9 + w.length; return this.n <= MAX.names; }
}
// A word's number; null if it isn't one, undefined if it's one of another kind (1/2, 1.5), or a bad one: [-+]digits, _ between them, or in
// another base #x #b #o #d, #16r
function number(w) {
  const m = /^#([xbod]|\d+r)(-?)(.*)$/.exec(w);
  let base = 10, s = w, neg = false;
  if (m) { base = { x: 16, b: 2, o: 8, d: 10 }[m[1]] || parseInt(m[1], 10); neg = m[2] === '-'; s = m[3]; if (base < 2 || base > 36) return undefined; }
  else if (/^[-+]?\d/.test(w)) { neg = w[0] === '-'; s = w.replace(/^[-+]/, ''); }
  else return null;
  let n = 0;
  if (!s) return undefined;
  for (const c of s) { if (c === '_') continue; const d = parseInt(c, 36); if (!(d < base)) return undefined; n = Math.min(n * base + d, 1e6); }
  return neg ? -n : n;
}

// ---- A tree's node: { op, v, kids, line, file, fx, d (how many deep) }, and its kind once it's asked for (nativegen.js): kt 'num' with lo and hi, 'bool' or 'none'
//   num v | var v (its index) | tmp v (an address; byte) | t | nil | get v (a buffer) [i] | call v (a function) args
//   add sub mul and or xor min max quot rem shl shr [x y] | peek [a] | lt gt le ge eq [x y] | not [x] | land lor [x ...]
//   if [c a b?] | do [...] | while [c ...] | dotimes v (a variable) [n ...] | set v (a variable) [x] | nop
//   put v [i x] | poke [a x] | fill v [x at? n?] | copy v [i j n] (from: w) | fdread fdwrite v [fd at? n?] | fdseek [fd n]
// fx: what it writes and reads, its parts' too: two parts may be worked out in either order if neither writes what the other reads
const WM = 1, WV = 2, RM = 4, RV = 8;                       // (Memory written, a variable; memory read, a variable)
const clash = (a, b) => ((a.fx | a.fx >> 2) & b.fx & 3) !== 0 || ((b.fx | b.fx >> 2) & a.fx & 3) !== 0;
const FX = { var: RV, get: RM, peek: RM, call: WM | RM, set: WV, dotimes: WV, put: WM, poke: WM, fill: WM, copy: WM | RM, fdread: WM | RM, fdwrite: WM | RM, fdseek: WM | RM };
function node(op, v, kids, at) { return { op, v, kids: kids || [], line: at.line, file: at.file, fx: (kids || []).reduce((f, k) => f | k.fx, FX[op] || 0), d: (kids || []).reduce((d, k) => Math.max(d, k.d + 1), 1) }; }

// The words: what each is made of ([op, its fewest and most arguments], or a function of the parser's)
const WORDS = {
  '+': ['add', 1, 32], '*': ['mul', 1, 32], 'bit-and': ['and', 1, 32], 'bit-or': ['or', 1, 32], 'bit-xor': ['xor', 1, 32], min: ['min', 1, 32], max: ['max', 1, 32],
  '-': ['sub', 1, 32], quot: ['quot', 2, 2], rem: ['rem', 2, 2], shl: ['shl', 2, 2], shr: ['shr', 2, 2],
  '1+': ['inc', 1, 1], '1-': ['dec', 1, 1], lo: ['lo', 1, 1], hi: ['hi', 1, 1],
  '<': ['lt', 2, 2], '>': ['gt', 2, 2], '<=': ['le', 2, 2], '>=': ['ge', 2, 2], '==': ['eq', 2, 2], eq: ['eq', 2, 2], neq: ['ne', 2, 2], '!=': ['ne', 2, 2], '<>': ['ne', 2, 2],
  'zero?': ['zero', 1, 1], 'one?': ['one', 1, 1], 'pos?': ['pos', 1, 1], 'neg?': ['neg', 1, 1],
  not: ['not', 1, 1], and: ['land', 1, 255], or: ['lor', 1, 255], if: ['if', 2, 3], do: ['do', 1, 255], while: ['while', 2, 255],
  dotimes: ['dotimes'], set: ['set'], 'set!': ['setb'], byte: ['byte'],
  peek: ['peek', 1, 1], poke: ['poke', 2, 2], len: ['len'],
  'buffer-get': ['get'], 'buffer-put': ['put'], 'buffer-fill': ['fill'], 'buffer-copy': ['copy'],
  'fd-read': ['fdread'], 'fd-write': ['fdwrite'], 'fd-seek': ['fdseek', 2, 2],
};
const TOP = ['native', 'native-buffer', 'native-bank', 'native-export', 'def'];

// ---- A unit: the functions and buffers compiled together, in banks.  opts: check (the code looks at every index, byte and sum); inc
// (the prompt's: a form at a time, each after those before it; a bank full, the next is begun by itself)
class Unit {
  constructor(opts = {}) {
    this.check = !!opts.check; this.inc = !!opts.inc;
    this.names = new Map(); this.met = new Names();         // (A name's: { is: 'fn' 'buf' 'const', ... }; and all there are)
    this.fns = []; this.bufs = []; this.consts = [];
    this.banks = []; this.cur = 0; this.frame = ABI.frames; this.exports = null;
    this.pieces = [];                                       // (What's been put in the banks since the unit began: the stream's)
    this.newBank();
  }
  // Another bank, its head in it.  OUT: false if there are 8
  newBank() {
    if (this.banks.length === NBANKS) return false;
    const b = this.banks.length, mem = new Uint8Array(0x2000);
    this.banks.push({ mem, end: BUF0, rt: new Map(), far: new Map() });
    this.lay(b, [0x4E, 0x56, FORM, b, 0, 0, 0, 0, 0, 0, 0, 0, ...HEADS.HEAD.out]);
    this.banks[b].base = this.banks[b].end;
    return true;
  }
  // Bytes at a bank's end.  OUT: their address; a Full if they don't fit
  lay(b, bytes) {
    const B = this.banks[b], at = B.end;
    if (at + bytes.length > BEND) throw new Full();
    B.mem.set(bytes, at - BANK); B.end += bytes.length;
    this.piece(b, at, bytes.length, -1);
    return at;
  }
  // What's put in a bank noted: n bytes at at, v each of them's value, or -1 (as they are in the bank).  Next to the last, and the same: one
  piece(b, at, n, v) {
    const p = this.pieces[this.pieces.length - 1];
    if (!n) return;
    if (p && p.b === b && p.at + p.n === at && p.v === v) { p.n += n; return; }
    if (this.pieces.length === MAX.pieces) this.no(this.here(), PIECES);
    this.pieces.push({ b, at, n, v });
  }
  here() { return this.f ? this.f.at : this.T[this.p - 1]; }
  // ---- The sources: their top-level forms, in order; then the functions
  add(files) {
    this.T = []; this.p = 0;
    for (const f of files) tokens(f.text, f.name, this.T, this.met);
    const first = this.fns.length;
    while (this.p < this.T.length) this.top();
    for (const n of this.exports || []) { const s = this.names.get(n.v); if (!s || s.is !== 'fn') this.no(n, n.v + ' isn\'t a native function, so it can\'t be exported'); s.fn.pub = true; }
    for (const f of this.fns) if (!f.done && (!this.exports || this.inc)) f.pub = true;
    for (const f of this.fns) if (!f.done) this.visit(f);
    return this;
  }
  no(at, what, f) { throw new Refuse((at && !this.inc ? at.file + ':' + at.line + ': ' : '') + (f ? f.name + ': ' : '') + what); }
  next() { return this.T[this.p++]; }
  skip() { let d = 0; do { const t = this.next(); if (CLOSE[t.t]) d++; else if (t.t === ')') d--; } while (d); }  // (A whole item)
  // A list of names, { ... }: at least min of them
  nameList(what, min) {
    const o = this.next(), l = [];
    if (o.t !== '{' && o.t !== '[') this.no(o, what);
    for (let t; (t = this.next()).t !== ')';) { if (t.t !== 'name') this.no(t, what); l.push(t); }
    if (l.length < min) this.no(o, what);
    return l;
  }
  close(t, what) { const c = this.next(); if (c.t !== ')') this.no(c, what); }
  top() {
    const o = this.next(), h = o.t === '(' ? this.next() : null;
    if (!h || h.t !== 'name' || !TOP.includes(h.v)) this.no(o, 'only native, native-buffer, native-bank, native-export and (def {name} number) can be here');
    if (h.v === 'native-bank') { this.close(h, '(native-bank) takes nothing'); if (this.noted === this.cur || this.banks[this.cur].end > this.banks[this.cur].base) this.bankOn(o); return; }   // (Nothing for this one: it stays)
    if (h.v === 'native-export') { this.exports = [...this.exports || [], ...this.nameList('(native-export {name ...}) is wanted', 1)]; this.close(h, '(native-export {name ...}) is wanted'); return; }
    if (h.v === 'def') {
      const say = '(def {name} number) is wanted: a native function knows only numbers', l = this.nameList(say, 1);
      for (const n of l) this.constant(n, this.konst(say));
      this.close(h, say); return;
    }
    if (h.v === 'native-buffer') return this.buffer(o);
    return this.fn(o);
  }
  bankOn(at) { if (this.cur + 1 === this.banks.length && !this.newBank()) this.no(at, 'there are ' + NBANKS + ' banks already, the most there can be'); this.cur++; }
  // A name given a meaning: an error if it has one of another kind (at the prompt, the new one's taken)
  define(n, s) {
    const was = this.names.get(n.v);
    if (WORDS[n.v] || n.v === 't' || n.v === 'nil') this.no(n, n.v + ' is a word of hylang\'s already');
    if (was && !this.inc) this.no(n, n.v + ' is defined twice');
    this.names.set(n.v, s);
    return was;
  }
  constant(n, v) {
    const was = this.names.get(n.v);
    if (was && was.is === 'const' && this.inc) { was.v = v; return; }
    this.define(n, { is: 'const', v, name: n.v });
    if (this.consts.length === MAXCONST) this.no(n, 'there are ' + MAXCONST + ' numbers\' names already, the most there can be');
    this.consts.push(this.names.get(n.v));
  }
  // A number known now: a whole expression of numbers and names of them
  konst(say) {
    this.f = null; this.nn = this.deep = 0; this.say = say;
    const t = this.T[this.p], e = this.expr();
    if (e.op !== 'num') this.no(t, say);
    return e.v;
  }
  // (native-buffer {b} n [fill]): n bytes, each fill (0), or a list's first
  buffer(o) {
    const say = '(native-buffer {name} size [fill]) is wanted, the fill a number from 0 to 255 or a list of them', [n, more] = this.nameList(say, 1);
    if (more) this.no(more, say);
    if (this.bufs.length === MAXBUF) this.no(o, 'there are ' + MAXBUF + ' buffers already, the most there can be');
    const size = this.konst(say);
    if (size < 1 || size > 8000) this.no(o, n.v + ': a buffer is 1 to 8000 bytes');
    if (!this.room(size + 5)) {
      if (!this.inc) this.no(o, 'bank ' + this.cur + ' has no room for ' + n.v + ': put (native-bank) before it');
      this.bankOn(o);
    }
    const B = this.banks[this.cur], x = { is: 'buf', name: n.v, bank: this.cur, n: size, fresh: true };
    const pad = 4 + (B.end & 1);                            // (A blob's header before it, which native-part makes, at an even place)
    this.piece(this.cur, B.end, pad, 0); B.end += pad; x.at = B.end;
    const t = this.T[this.p];
    if (t.t === '{' || t.t === '[') {
      const l = []; this.next();
      while (this.T[this.p].t !== ')') { const at = this.T[this.p], v = this.konst(say); if (v < 0 || v > 255) this.no(at, say); if (l.length === size) this.no(at, n.v + ' has ' + size + ' bytes, and its list more'); l.push(v); }
      this.next(); this.lay(this.cur, l);
      const left = size - l.length; B.end += left; this.piece(this.cur, B.end - left, left, 0);
    } else {
      let v = 0;
      if (t.t !== ')') { v = this.konst(say); if (v < 0 || v > 255) this.no(t, say); }
      B.mem.fill(v, x.at - BANK, x.at - BANK + size); B.end += size; this.piece(this.cur, x.at, size, v);
    }
    this.close(o, say);
    this.define(n, x); this.bufs.push(x);
  }
  room(n) { return this.banks[this.cur].end + n <= BEND; }
  // (native {f x ...} {body}): noted, its body's tokens kept for when its turn comes
  fn(o) {
    const say = '(native {name argument ...} {body}) is wanted', [n, ...args] = this.nameList(say, 1);
    if (args.length > MAXARG) this.no(n, n.v + ': ' + MAXARG + ' arguments at most');
    const f = { name: n.v, args, bank: this.cur, body: this.p, at: o, pub: false, done: false, going: false, calls: new Set() };
    if (this.T[this.p].t !== '{') this.no(n, say);
    this.skip(); this.close(o, say);
    if (this.fns.length === MAXFN) this.no(n, 'there are ' + MAXFN + ' functions already, the most there can be');
    const was = this.define(n, { is: 'fn', fn: f });
    this.noted = this.cur;
    if (was && was.is === 'fn') { f.was = was.fn; f.bank = f.was.bank; }   // (Beside the one before it: its buffers are there)
    this.fns.push(f);
  }
  // ---- A function compiled, after those it calls (a name after a bracket in its tokens)
  visit(f) {
    f.going = true;
    this.p = f.body; this.skip();
    const end = this.p;
    for (let p = f.body; p < end - 1; p++) {
      const h = this.T[p + 1], s = CLOSE[this.T[p].t] && h.t === 'name' && this.names.get(h.v), g = s && s.is === 'fn' && s.fn;
      if (!g) continue;
      if (g === f) this.no(h, 'it calls itself, and a native function can\'t', f);
      if (g.going) this.no(h, this.loops(g), f);
      if (!g.done) this.visit(g);
      f.calls.add(g); g.calls.forEach(x => f.calls.add(x));
    }
    this.compile(f);
    f.going = false; f.done = true;
  }
  // ---- What hylang is given: texts of hylang to evaluate in turn, each its length (two bytes) and itself, and after it the bytes it reads (the
  // bank's, or the state's); a length of 0 ends it.  The words are the library's (romfs/lib/hylang/native.hl)
  stream(opts = {}) {
    const out = []; let text = '';
    const flush = () => { if (text) out.push(Buffer.from([text.length & 255, text.length >> 8]), Buffer.from(text, 'latin1')); text = ''; };
    const say = s => { text += s + '\n'; if (text.length > 1000) flush(); };
    if (opts.plain) { say('(native.nils {})'); for (const f of this.fns) if (f.fresh && f.ret.kt === 'none') say('(native.nil {' + f.name + '})'); }
    else {
      say('(native.' + (this.gone ? 'more' : 'begin') + ' ' + this.banks.length + ')');
      for (const p of this.pieces) {
        const at = p.b + ' ' + (p.at - BUF0) + ' ' + p.n;
        if (p.v > 0) say('(native.fill ' + at + ' ' + p.v + ')');
        else if (p.v < 0) { say('(native.piece ' + at + ')'); flush(); out.push(Buffer.from(this.banks[p.b].mem.subarray(p.at - BANK, p.at - BANK + p.n))); }
      }
      say('(native.end)');
      if (!this.inc) for (const c of this.consts) say('(def {' + c.name + '} ' + c.v + ')');
      for (const b of this.bufs) if (b.fresh) say('(native.buf {' + b.name + '} ' + b.bank + ' ' + (b.at - BUF0) + ' ' + b.n + ')');
      for (const f of this.fns) if (f.fresh && f.entry !== undefined) say('(native.fun {' + [f.name, ...f.args.map(a => a.v)].join(' ') + '} ' + f.bank + ' ' + f.entry + ')');
      if (this.old) say('(native.old {' + this.old + '})');
    }
    const st = this.state();
    for (let i = 0; i < st.length; i += 1024) { const part = st.subarray(i, i + 1024); say('(native.state ' + part.length + ')'); flush(); out.push(part); }
    flush(); out.push(Buffer.from([0, 0]));
    return Buffer.concat(out);
  }
  // ---- All that's wanted of a unit to go on from it: its banks' ends and routines, its names, its functions.  (A name: its length, itself)
  state() {
    const o = [], b = v => o.push(v & 255), w = v => o.push(v & 255, v >> 8 & 255), name = s => o.push(s.length, ...Buffer.from(s, 'latin1')), RTS = Object.keys(HEADS.RT);
    b(0x53); b(FORM); w(this.frame); b(this.banks.length); b(this.cur); b(this.fns.length);
    for (const B of this.banks) { w(B.end); b(B.rt.size); for (const r of RTS) if (B.rt.has(r)) { b(RTS.indexOf(r)); w(B.rt.get(r)); } }
    for (const f of this.fns) {
      name(f.name); b(f.bank); w(f.addr); b(f.args.length); w(f.vars.length ? f.vars[0].addr : 0); w(f.vars.reduce((n, v, i) => n | (v.byte ? 1 << i : 0), 0));
      b(f.ret.kt === 'none' ? 0 : f.ret.kt === 'bool' ? 3 : f.ret.word ? 2 : 1); w(f.ret.lo || 0); w(f.ret.hi || 0);
      for (let i = 0; i < this.fns.length; i += 8) b(this.fns.slice(i, i + 8).reduce((n, g, j) => n | (f.calls.has(g) ? 1 << j : 0), 0));
    }
    for (const c of this.consts) if (this.names.get(c.name) === c) { b(c.v > 32767 ? 3 : 1); name(c.name); w(c.v); }
    for (const x of this.bufs) if (this.names.get(x.name) === x) { b(2); name(x.name); b(x.bank); w(x.at); w(x.n); }
    b(0);
    return Buffer.from(o);
  }
  // A unit gone on with, at the prompt: what's in its banks isn't known here (it's in hylang's), nor wanted
  static from(st, opts = {}) {
    const u = new Unit({ ...opts, inc: true }); let p = 2; u.gone = true;
    const b = () => st[p++], w = () => { p += 2; return st[p - 2] | st[p - 1] << 8; }, sw = () => { const v = w(); return v > 32767 ? v - 65536 : v; }, name = () => { const n = b(); p += n; const s = st.toString('latin1', p - n, p); if (s) u.met.add(s); return s; };
    u.frame = w(); const nb = b(); u.cur = b(); const nf = b(), RTS = Object.keys(HEADS.RT);
    while (u.banks.length < nb) u.newBank();
    for (const B of u.banks) { B.end = w(); for (let i = b(); i; i--) { const r = b(); B.rt.set(RTS[r], w()); } }
    const sets = [];
    for (let i = 0; i < nf; i++) {
      const f = { name: name(), bank: b(), addr: w(), done: true, calls: new Set(), args: [], vars: [] }, n = b(); let at = w(); const bits = w(), kt = b(), lo = sw(), hi = sw();
      for (let j = 0; j < n; j++) { const byte = !!(bits >> j & 1); f.vars.push({ addr: at, byte }); f.args.push({ v: '' }); at += byte ? 1 : 2; }
      f.ret = kt === 0 ? { kt: 'none' } : kt === 3 ? { kt: 'bool' } : { kt: 'num', lo, hi, word: kt === 2, over: false };
      sets.push([...Array(nf + 7 >> 3)].map(() => b()));
      u.fns.push(f); if (f.name) u.names.set(f.name, { is: 'fn', fn: f });
    }
    sets.forEach((s, i) => u.fns.forEach((g, j) => { if (s[j >> 3] >> (j & 7) & 1) u.fns[i].calls.add(g); }));
    for (let t; (t = b());) {
      const n = name();
      if (t !== 2) { const c = { is: 'const', name: n, v: t === 3 ? w() : sw() }; u.names.set(n, c); u.consts.push(c); } else { const x = { is: 'buf', name: n, bank: b(), at: w(), n: w() }; u.names.set(n, x); u.bufs.push(x); }
    }
    u.pieces = [];
    return u;
  }
  loops(g) { return 'it calls ' + g.name + ', which calls it: a native function can\'t call itself, through another either'; }
}
class Full extends Error {}
// ---- A file of it (rules.nat), to load without compiling again while its sources are as they were: a head of 12 bytes (its mark, "NVF", and the
// form; the compiler's number; the length of what's after the head, and its CRC-16), whether it has the checks, the sources (how many; each one's
// time, length, name), and the stream
function crc16(b) { let c = 0xFFFF; for (const x of b) { c ^= x << 8; for (let i = 0; i < 8; i++) c = (c & 0x8000 ? c << 1 ^ 0x1021 : c << 1) & 0xFFFF; } return c; }
function file(u, sources, id) {
  const d = n => { const b = Buffer.alloc(4); b.writeUInt32LE(n); return b; };
  const body = Buffer.concat([Buffer.from([u.check ? 1 : 0, sources.length]), ...sources.flatMap(s => [d(s.time), d(s.length), Buffer.from(s.name + '\0', 'latin1')]), u.stream()]);
  const c = crc16(body);
  return Buffer.concat([Buffer.from([0x4E, 0x56, 0x46, FORM, id & 255, id >> 8]), d(body.length), Buffer.from([c & 255, c >> 8]), body]);
}
module.exports = { file, crc16, Refuse, Full, Unit, ABI, FORM, BANK, BEND, BUF0, NBANKS, MAXARG, MAXVAR, MAXTMP, MAX, LONG, DEEP, PIECES, TABLE, HEADCODE, WM, WV, RM, RV, WORDS, CLOSE, clash, node, tokens, number };
const HEADS = require('./nativegen.js');

if (require.main === module) {
  const fs = require('fs'), a = process.argv.slice(2), check = a.includes('-c'), o = a.indexOf('-o'), out = o >= 0 && a.splice(o, 2)[1];
  const files = a.filter(x => !/^-/.test(x)).map(name => ({ name, text: fs.readFileSync(name, 'latin1') }));
  try {
    const u = new Unit({ check }).add(files);
    u.banks.forEach((b, i) => console.log('bank ' + i + ': ' + (b.end - BUF0) + ' bytes'));
    console.log('variables: ' + (u.frame - ABI.frames) + ' bytes; the stream: ' + u.stream().length);
    if (a.includes('-l')) for (const f of u.fns) { const m = u.banks[f.bank].mem; console.log(f.name + ' ' + f.bank + ':' + f.addr.toString(16) + ' ' + f.size + ' ' + Buffer.from(m.subarray(f.addr - BANK, f.addr - BANK + f.size)).toString('hex')); }
    if (out) fs.writeFileSync(out, file(u, files.map(f => ({ name: f.name, length: f.text.length, time: 0 })), 0));
  } catch (e) { if (!(e instanceof Refuse)) throw e; console.error(e.message); process.exit(1); }
}
