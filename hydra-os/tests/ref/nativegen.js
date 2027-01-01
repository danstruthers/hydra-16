// ****************************************************************************
// nativegen.js: native.js's second part (its head says how the whole goes): a function's tokens made a tree, each expression's kind,
// and the code, in one walk of the tree with what the registers hold kept in mind.
//   An operand is { m, v }: '#' a byte, or 'm' a byte at an address (an instruction's zero page form if it's below 256).
'use strict';
const N = require('./native.js');
const { Refuse, Full, Unit, ABI, BANK, MAXVAR, MAXTMP, MAX, LONG, DEEP, PIECES, TABLE, HEADCODE, WM, WV, RM, WORDS, CLOSE, clash, node } = N;

// ---- The 65C02's instructions this uses: an opcode for each way of addressing ('' none, '#', 'z' 'a' an address, 'ax' 'ay' ('zx') one and an
// index, 'i' '(zp)', 'iy' '(zp),y', 'j' 'jmp (zp)')
const group = b => ({ '#': b + 9, z: b + 5, a: b + 0xD, ay: b + 0x19, ax: b + 0x1D, zx: b + 0x15, iy: b + 0x11, i: b + 0x12 });
const OPS = { ora: group(0), and: group(0x20), eor: group(0x40), adc: group(0x60), sta: group(0x80), lda: group(0xA0), cmp: group(0xC0), sbc: group(0xE0),
  asl: { '': 0x0A, z: 0x06, a: 0x0E }, rol: { '': 0x2A, z: 0x26, a: 0x2E }, lsr: { '': 0x4A, z: 0x46, a: 0x4E }, ror: { '': 0x6A, z: 0x66, a: 0x6E },
  inc: { '': 0x1A, z: 0xE6, a: 0xEE }, dec: { '': 0x3A, z: 0xC6, a: 0xCE }, bit: { z: 0x24, a: 0x2C }, stz: { z: 0x64, a: 0x9C },
  ldx: { '#': 0xA2, z: 0xA6, a: 0xAE }, ldy: { '#': 0xA0, z: 0xA4, a: 0xAC }, stx: { z: 0x86, a: 0x8E }, sty: { z: 0x84, a: 0x8C },
  cpx: { '#': 0xE0, z: 0xE4, a: 0xEC }, cpy: { '#': 0xC0, z: 0xC4, a: 0xCC }, jmp: { z: 0x4C, a: 0x4C, j: 0x6C }, jsr: { z: 0x20, a: 0x20 },
  rts: { '': 0x60 }, clc: { '': 0x18 }, sec: { '': 0x38 }, pha: { '': 0x48 }, pla: { '': 0x68 }, tax: { '': 0xAA }, txa: { '': 0x8A }, tay: { '': 0xA8 }, tya: { '': 0x98 },
  tsx: { '': 0xBA }, txs: { '': 0x9A }, inx: { '': 0xE8 }, dex: { '': 0xCA }, iny: { '': 0xC8 }, dey: { '': 0x88 } };
const BRANCH = { bcc: 0x90, bcs: 0xB0, beq: 0xF0, bne: 0xD0, bmi: 0x30, bpl: 0x10, bvc: 0x50, bvs: 0x70, bra: 0x80 };
// An instruction's bytes
function bytes(m, how, v) {
  if (how === 'm') how = v < 256 && OPS[m].z !== undefined && OPS[m].z !== OPS[m].a ? 'z' : 'a';
  const op = OPS[m][how];
  if (op === undefined) throw new Error('no ' + m + ' ' + how);
  return how === '' ? [op] : 'zi#'.includes(how[0]) ? [op, v & 255] : [op, v & 255, v >> 8 & 255];
}
// A routine written out: 'lda x' lines, its own labels; names: { a name: its address }
function assemble(text, at, names) {
  const L = text.trim().split(/\s*\n\s*/).map(l => l.trim()), lab = new Map(Object.entries(names));
  const one = (l, pc, last) => {
    const [m, o = ''] = l.split(/\s+/), val = s => { const k = /^(.*?)(?:\+(\d+))?$/.exec(s), b = /^\d+$/.test(k[1]) ? +k[1] : lab.has(k[1]) ? lab.get(k[1]) : last ? undefined : 0xFFFF; if (b === undefined) throw new Error('no ' + s); return b + +(k[2] || 0); };
    if (BRANCH[m]) return [BRANCH[m], (lab.has(o) ? lab.get(o) : pc) - pc - 2 & 255];
    if (o === '') return bytes(m, '', 0);
    if (o[0] === '#') return bytes(m, '#', val(o.slice(1)));
    const x = /^\((.*)\)(,y)?$/.exec(o);
    if (x) return bytes(m, m === 'jmp' ? 'j' : x[2] ? 'iy' : 'i', val(x[1]));
    const y = /^(.*),([xy])$/.exec(o);
    return y ? bytes(m, (y[2] === 'x' && val(y[1]) < 256 ? 'z' : 'a') + y[2], val(y[1])) : bytes(m, 'm', val(o));
  };
  for (let pass = 0; pass < 2; pass++) { let pc = at; for (const l of L) if (l.endsWith(':')) lab.set(l.slice(0, -1), pc); else pc += one(l, pc, false).length; }
  const out = [];
  for (const l of L) if (!l.endsWith(':')) out.push(...one(l, at + out.length, true));
  return { out, lab };
}
// The zero page: P and H pointers, T a byte, M, N and R the routines' numbers (twelve bytes of hylang's, q_pa on)
const Z = { P: ABI.zp, H: ABI.zp + 2, T: ABI.zp + 4, M: ABI.zp + 6, N: ABI.zp + 8, R: ABI.zp + 10, nsp: ABI.nsp, banks: TABLE, r0: 2, r1: 4 };
// What every bank has at the same place: a call into another bank (its address in H, its bank's number .X), a byte of another bank's (P, .X),
// and the ways out in the middle: stop (Ctrl-C: 128) and fail (the checks': 129, .A and .X the value in M, the message's place, the
// word after the jsr's, in N)
const HEAD = assemble(`in:\n jmp (H)\nstop:\n lda #128\nout:\n ldx nsp\n txs\n rts
hop:\n lda 0\n pha\n lda banks,x\n sta 0\n jsr in\n sta T\n pla\n sta 0\n lda T\n rts
get:\n ldy 0\n lda banks,x\n sta 0\n lda (P)\n sty 0\n rts
put:\n ldy 0\n pha\n lda banks,x\n sta 0\n pla\n sta (P)\n sty 0\n rts
fail:\n sta M\n stx M+1\n pla\n sta N\n pla\n sta N+1\n lda #129\n bra out`, HEADCODE, Z);
const H = Object.fromEntries(['stop', 'hop', 'get', 'put', 'fail'].map(n => [n, HEAD.lab.get(n)]));
// What a bank has only if it's needed: a product (M by N, to .A and .X: 16 bits by 16, by 8), a quotient and a remainder (M by N, to M and
// R: 16 bits by 16, by 8, 8 by 8; either below 0), a shift by .Y (.A and .X); and the checks' (C set: past 16 bits)
const RT = {
  mul: `stz R\n stz R+1\n ldy #16\n1:\n asl R\n rol R+1\n asl N\n rol N+1\n bcc 2\n clc\n lda R\n adc M\n sta R\n lda R+1\n adc M+1\n sta R+1\n2:\n dey\n bne 1\n lda R\n ldx R+1\n rts`,
  mul8: `stz R\n lda #0\n ldy #8\n1:\n asl\n rol R\n asl N\n bcc 2\n clc\n adc M\n tax\n lda R\n adc M+1\n sta R\n txa\n2:\n dey\n bne 1\n ldx R\n rts`,
  div: `stz R\n stz R+1\n ldy #16\n1:\n asl M\n rol M+1\n rol R\n rol R+1\n sec\n lda R\n sbc N\n tax\n lda R+1\n sbc N+1\n bcc 2\n stx R\n sta R+1\n inc M\n2:\n dey\n bne 1\n rts`,
  div8: `lda #0\n stz R+1\n ldy #16\n1:\n asl M\n rol M+1\n rol\n bcs 2\n cmp N\n bcc 3\n2:\n sbc N\n inc M\n3:\n dey\n bne 1\n sta R\n rts`,
  div88: `lda #0\n stz R+1\n stz M+1\n ldy #8\n1:\n asl M\n rol\n bcs 2\n cmp N\n bcc 3\n2:\n sbc N\n inc M\n3:\n dey\n bne 1\n sta R\n rts`,
  sdiv: `lda M+1\n pha\n eor N+1\n pha\n ldx #0\n bit M+1\n bpl 1\n jsr neg\n1:\n ldx #2\n bit N+1\n bpl 2\n jsr neg\n2:\n jsr div\n ldx #0\n pla\n bpl 3\n jsr neg\n3:\n ldx #4\n pla\n bpl 4\n jmp neg\n4:\n rts`,
  neg: `sec\n lda #0\n sbc M,x\n sta M,x\n lda #0\n sbc M+1,x\n sta M+1,x\n rts`,
  shl: `stx T\n cpy #0\n beq 2\n1:\n asl\n rol T\n dey\n bne 1\n2:\n ldx T\n rts`,
  shr: `stx T\n cpy #0\n beq 2\n1:\n cpx #128\n ror T\n ror\n ldx T\n dey\n bne 1\n2:\n ldx T\n rts`,
  cshl: `stx T\n cpy #0\n beq 2\n1:\n asl\n rol T\n bcs 3\n bmi 4\n5:\n dey\n bne 1\n2:\n ldx T\n clc\n rts\n3:\n bmi 5\n4:\n sec\n rts`,
  cmul: `lda M+1\n eor N+1\n pha\n ldx #0\n bit M+1\n bpl 1\n jsr neg\n1:\n ldx #2\n bit N+1\n bpl 2\n jsr neg\n2:\n stz R\n stz R+1\n ldy #16\n3:\n asl R\n rol R+1\n bcs 7\n asl N\n rol N+1\n bcc 4\n clc\n lda R\n adc M\n sta R\n lda R+1\n adc M+1\n sta R+1\n bcs 7\n4:\n dey\n bne 3\n ldx #4\n pla\n bpl 5\n jsr neg\n lda R+1\n beq 6\n bpl 8\n bra 6\n5:\n lda R+1\n bmi 8\n6:\n lda R\n ldx R+1\n clc\n rts\n7:\n pla\n8:\n sec\n rts`,
};
const RTNEEDS = { sdiv: ['neg', 'div'], cmul: ['neg'] };

// ---- The tree
const PARSER = {
  // A node of a tree (the parser's: the code's own are beside it)
  node(op, v, kids, at) { if (++this.nn > MAX.nodes) this.no(at, LONG, this.f); const e = node(op, v, kids, at); if (e.d > MAX.tree) this.no(at, DEEP, this.f); return e; },
  // An item: a number, a name's value, or a form
  expr() {
    const t = this.next();
    if (t.t === 'num') return this.node('num', t.v, null, t);
    if (t.t === 'name') return this.value(t);
    if (t.t === 'str') this.no(t, 'a string isn\'t a number, and a native function knows only numbers', this.f);
    if (t.t === 'char') this.no(t, 'a character isn\'t a number here: use its code', this.f);
    if (t.t !== '(') this.no(t, t.t === ')' ? 'something is missing before )' : 'a list isn\'t a number, and a native function knows only numbers', this.f);
    if (++this.deep > MAX.deep) this.no(t, DEEP, this.f);
    const e = this.form(t);
    this.deep--;
    return e;
  },
  // A function's body: { a form }, or one thing alone
  tree() {
    const o = this.next(), t = this.T[this.p], alone = t.t !== ')' && (t.t !== 'name' || this.T[this.p + 1].t === ')');
    if (t.t === ')') this.no(o, 'it has nothing to do', this.f);
    if (!alone || (t.t === 'name' && this.names.has(t.v) && this.names.get(t.v).is === 'fn')) return this.form(o);
    const e = this.expr();
    if (this.T[this.p].t !== ')') this.no(this.T[this.p], 'its body is one thing: several are (do ...)', this.f);
    this.next();
    return e;
  },
  // A name alone: a variable, T, NIL, or a constant
  value(t) {
    if (t.v === 't' || t.v === 'nil') return this.node(t.v, 0, null, t);
    const i = this.f ? this.f.vars.findIndex(v => v.name === t.v) : -1, s = this.names.get(t.v);
    if (i >= 0 && this.f.vars[i].block >= 0) {
      if (!this.on(this.f.vars[i])) this.no(t, t.v + ' is known only in the loop it\'s set in', this.f);
      return this.node('var', i, null, t);
    }
    if (s && s.is === 'const') return this.node('num', s.v, null, t);
    if (s) this.no(t, t.v + (s.is === 'fn' ? ' is a function: (' + t.v + ' ...) calls it' : ' is a buffer: (' + t.v + ' i) is a byte of it'), this.f);
    this.no(t, t.v + ' isn\'t a number, an argument, or a variable set before this', this.f);
  },
  on(v) { return this.blocks.includes(v.block); },         // (Its loop's still going, or it's in none)
  // The things up to the form's end
  rest() { const l = []; while (this.T[this.p].t !== ')') l.push(this.expr()); this.next(); return l; },
  count(h, n, min, max, o) { if (n < min) this.no(o, 'too few things in (' + h.v + ' ...)', this.f); if (n > max) this.no(o, 'too many things in (' + h.v + ' ...)', this.f); },
  // o: its bracket, which is where it is
  form(o) {
    const h = this.next();
    if (h.t !== 'name') this.no(o, 'a function\'s name is wanted after (', this.f);
    const w = Object.prototype.hasOwnProperty.call(WORDS, h.v) && WORDS[h.v], s = this.names.get(h.v);
    if (w && !this.f && ['dotimes', 'set', 'setb', 'byte'].includes(w[0])) this.no(o, this.say);      // (No variables in a number for the unit)
    if (w) return w.length > 1 ? this.plain(w, h, o) : this[w[0] + 'Form'](h, o);
    if (s && s.is === 'fn') {
      const l = this.rest();
      if (l.length !== s.fn.args.length) this.no(o, h.v + ' takes ' + s.fn.args.length + (s.fn.args.length === 1 ? ' argument' : ' arguments'), this.f);
      return this.node('call', s.fn, l, o);
    }
    if (s && s.is === 'buf') return this.byteOf(s, h, o);
    this.no(o, h.v + ' can\'t be used in a native function', this.f);
  },
  plain([op, min, max], h, o) {
    const l = this.rest(), K = v => this.node('num', v, null, o), two = (op, a, b) => this.two(op, a, b, o);
    this.count(h, l.length, min, max, o);
    const [a, b] = l;
    switch (op) {
      case 'sub': if (!b) return two('sub', K(0), a);      // falls through
      case 'add': case 'mul': case 'and': case 'or': case 'xor': case 'min': case 'max': return l.reduce((x, y) => two(op, x, y));
      case 'quot': case 'rem': case 'shl': case 'shr': return two(op, a, b);
      case 'inc': return two('add', a, K(1)); case 'dec': return two('sub', a, K(1));
      case 'lo': return two('and', a, K(255)); case 'hi': return two('and', two('shr', a, K(8)), K(255));
      case 'ne': return this.node('not', 0, [this.node('eq', 0, l, o)], o);
      case 'zero': return this.node('eq', 0, [a, K(0)], o); case 'one': return this.node('eq', 0, [a, K(1)], o);
      case 'pos': return this.node('gt', 0, [a, K(0)], o); case 'neg': return this.node('lt', 0, [a, K(0)], o);
      case 'do': if (l.length === 1) return a;             // falls through
      default: return this.node(op, 0, l, o);
    }
  },
  // Two numbers' sum and so on: worked out now if both are known; else the one that is second, where either way is the same
  two(op, a, b, o) {
    if (a.op === 'num' && b.op === 'num') {
      const x = a.v, y = b.v;
      if ((op === 'quot' || op === 'rem') && y === 0) this.no(o, 'a division by 0', this.f);
      if ((op === 'shl' || op === 'shr') && (y < 0 || y > 15)) this.no(o, 'a shift is by 0 to 15', this.f);
      const v = { add: x + y, sub: x - y, mul: x * y, and: x & y, or: x | y, xor: x ^ y, min: Math.min(x, y), max: Math.max(x, y), quot: Math.trunc(x / y), rem: x % y, shl: x * 2 ** y, shr: x >> y }[op];
      if (v < -32768 || v > 65535) this.no(o, 'a number past 16 bits', this.f);
      return this.node('num', v + 0, null, o);
    }
    if (a.op === 'num' && ['add', 'mul', 'and', 'or', 'xor', 'min', 'max'].includes(op)) [a, b] = [b, a];
    if (b.op === 'num') {
      if ((op === 'quot' || op === 'rem') && b.v === 0) this.no(o, 'a division by 0', this.f);
      if ((op === 'shl' || op === 'shr') && (b.v < 0 || b.v > 15)) this.no(o, 'a shift is by 0 to 15', this.f);
      if (op === 'sub' && b.v > -32768 && b.v < 32768) return this.node('add', 0, [a, this.node('num', -b.v + 0, null, o)], o);
      if (op === 'mul' && b.v > 0 && !(b.v & b.v - 1)) return this.node('shl', 0, [a, this.node('num', Math.log2(b.v), null, o)], o);
    }
    return this.node(op, 0, [a, b], o);
  },
  // ---- The forms with a way of their own
  // A buffer's name, as a word's argument
  bufArg(h) {
    const t = this.next(), s = t.t === 'name' && this.names.get(t.v);
    if (!s || s.is !== 'buf') this.no(t, (t.t === 'name' ? t.v + ' isn\'t' : '(' + h.v + ' ...) wants') + ' a native buffer', this.f);
    return s;
  },
  // A place in a buffer known now: n bytes from it have to be in it (one that isn't known: they have to fit at least)
  within(e, b, n, o) { const v = e.op === 'num' ? e.v : 0; if (v < 0 || v + n > b.n) this.no(o, this.outside(b) + (v < 0 ? v : v + n - 1), this.f); },
  outside(b) { return b.name + ' has ' + b.n + (b.n === 1 ? ' byte' : ' bytes') + ', from 0: there\'s no byte '; },
  byteOf(b, h, o) { const l = this.rest(); if (l.length !== 1) this.no(o, '(' + b.name + ' i) is a byte of it: one number', this.f); this.within(l[0], b, 1, o); return this.node('get', b, l, o); },
  getForm(h, o) { return this.byteOf(this.bufArg(h), h, o); },
  lenForm(h, o) { const b = this.bufArg(h); this.count(h, this.rest().length, 0, 0, o); return this.node('num', b.n, null, o); },
  putForm(h, o) { const b = this.bufArg(h), l = this.rest(); this.count(h, l.length, 2, 2, o); this.within(l[0], b, 1, o); return this.node('put', b, l, o); },
  // How many bytes: a number known now, 1 to 256
  many(e, o) { if (!e || e.op !== 'num' || e.v < 1 || e.v > 256) this.no(o, 'how many bytes has to be a number known beforehand, 1 to 256', this.f); return e.v; },
  fillForm(h, o) {
    const b = this.bufArg(h), l = this.rest();
    if (l.length !== 1) { this.count(h, l.length, 3, 3, o); this.within(l[1], b, this.many(l[2], o), o); }
    return this.node('fill', b, l, o);
  },
  copyForm(h, o) {
    const b = this.bufArg(h), i = this.expr(), c = this.bufArg(h), l = [i, ...this.rest()];
    this.count(h, l.length, 3, 3, o);
    const n = this.many(l[2], o);
    this.within(i, b, n, o); this.within(l[1], c, n, o);
    if (b === c && (i.op !== 'num' || l[1].op !== 'num')) this.no(o, 'a copy inside one buffer is between places known beforehand', this.f);
    return Object.assign(this.node('copy', b, l, o), { w: c });
  },
  fdreadForm(h, o) { return this.fdBytes('fdread', h, o); },
  fdwriteForm(h, o) { return this.fdBytes('fdwrite', h, o); },
  fdBytes(op, h, o) {
    const fd = this.expr(), b = this.bufArg(h), l = [fd, ...this.rest()];
    if (l.length === 1) l.push(this.node('num', 0, null, o), this.node('num', b.n, null, o));
    this.count(h, l.length, 3, 3, o);
    if (l[1].op === 'num' && l[2].op === 'num' && (l[1].v < 0 || l[2].v < 0 || l[1].v + l[2].v > b.n)) this.no(o, this.outside(b) + (l[1].v + l[2].v - 1), this.f);
    return this.node(op, b, l, o);
  },
  // ---- Variables: a name's, in the order they're first met; block: the loop it's known in (0: all the function; -1: not set yet)
  variable(t, block, loop) {
    const s = this.names.get(t.v), V = this.f.vars;
    if (t.v === 't' || t.v === 'nil' || (s && s.is !== 'const')) this.no(t, t.v + ' is ' + (s ? s.is === 'fn' ? 'a function' : 'a buffer' : 'a value') + ' already, so it can\'t be a variable', this.f);
    let i = V.findIndex(v => v.name === t.v);
    if (i < 0) { if (V.length === MAXVAR) this.no(t, MAXVAR + ' variables at most', this.f); i = V.push({ name: t.v, block: -1, loop: false, byte: false, at: t }) - 1; }
    if (block >= 0) Object.assign(V[i], { block, loop });
    return i;
  },
  byteForm(h, o) { for (const t of this.nameList('(byte {name ...}) is wanted', 1)) this.f.vars[this.variable(t, -1)].byte = true; this.close(o, '(byte {name ...}) is wanted'); return this.node('nop', 0, null, o); },
  // The variable a set is of: a name, or a list of one
  target(h, o) {
    let t = this.next(); const list = t.t === '{';
    if (list) t = this.next();
    if (t.t !== 'name') this.no(o, '(' + h.v + ' name number) is wanted', this.f);
    if (list) { const c = this.next(); if (c.t !== ')') this.no(o, '(' + h.v + ' name number) is wanted', this.f); }
    return t;
  },
  setForm(h, o) {
    const t = this.target(h, o), l = this.rest(), block = this.blocks[this.blocks.length - 1];
    this.count(h, l.length, 1, 1, o);
    const v = this.f.vars.find(v => v.name === t.v);
    if (v && v.block >= 0 && this.on(v)) {
      if (v.loop) this.no(o, t.v + ' is the loop\'s, so it can\'t be set in it', this.f);
      if (v.block !== block) this.no(o, t.v + ' is set outside this loop, and =( makes another in it: use (set! ' + t.v + ' ...)', this.f);
    }
    return this.node('set', this.variable(t, block, false), l, o);
  },
  setbForm(h, o) {
    const t = this.target(h, o), l = this.rest();
    this.count(h, l.length, 1, 1, o);
    const i = this.f.vars.findIndex(v => v.name === t.v), v = this.f.vars[i];
    if (!v || v.block < 0 || !this.on(v)) this.no(o, 'there\'s no variable ' + t.v + ' here to set!: =(' + t.v + ' ...) makes one', this.f);
    if (v.loop) this.no(o, t.v + ' is the loop\'s, so it can\'t be set in it', this.f);
    return this.node('set', i, l, o);
  },
  dotimesForm(h, o) {
    const say = '(dotimes {name times} ...) is wanted', b = this.next(), t = this.next();
    if (b.t !== '{' || t.t !== 'name') this.no(o, say, this.f);
    const n = this.expr(), c = this.next(), was = this.f.vars.find(v => v.name === t.v);
    if (c.t !== ')') this.no(o, say, this.f);
    if (was && was.block >= 0 && this.on(was)) this.no(o, t.v + ' is in use outside this loop: give the loop\'s another name', this.f);
    if (this.nblocks === 255) this.no(o, 'it\'s too long: make two of it', this.f);
    this.blocks.push(++this.nblocks);
    const i = this.variable(t, this.nblocks, true), l = this.rest();
    this.count(h, l.length, 1, 99, o); this.blocks.pop();
    return this.node('dotimes', i, [n, ...l], o);
  },
  // ---- A function compiled, and put at its bank's end: [an entry of its own, if it's called from ordinary hylang]
  compile(f) {
    for (const frame = this.frame; ;) {
      try { this.make(f); return; } catch (e) {
        if (!(e instanceof Full)) throw e;
        if (!this.inc || f.moved) this.no(f.at, this.inc ? 'it\'s too long for a bank' : 'bank ' + f.bank + ' is full: put (native-bank) before it', f);
        this.frame = frame;
        if (f.bank === this.cur) { this.bankOn(f.at); f.moved = true; }
        f.bank = this.cur;
      }
    }
  },
  make(f) {
    this.f = f; f.vars = []; this.nn = this.deep = 0; this.blocks = [0]; this.nblocks = 0; this.p = f.body;
    for (const t of f.args) { if (f.vars.some(v => v.name === t.v)) this.no(t, t.v + ' is there twice', f); this.variable(t, 0, false); }
    f.fresh = true;
    const e = f.tree = this.tree(), g = new Gen(this, f), A = f.args.length;
    for (const v of f.vars) if (v.block < 0) this.no(v.at, v.name + ' is named a byte, and never set', f);
    const k = g.ends(e); f.ret = k;
    // (Defined again at the prompt, its arguments and its value as they were: those that call it call this one from now on)
    const was = f.was, same = was && was.ret.kt === k.kt && was.ret.word === k.word && was.vars.length === A && f.args.every((_, i) => was.vars[i].byte === f.vars[i].byte);
    if (same && f.calls.has(was)) this.no(f.at, this.loops(was), f);
    f.vars.forEach((v, i) => { if (same && i < A) v.addr = was.vars[i].addr; else v.addr = this.space(v.byte ? 1 : 2); });
    const code = g.settle(g.run(e, k), () => this.banks[f.bank].end);
    while (code.length < 3) code.push(0xEA);                // (Room for a jmp, if it's defined again)
    f.addr = this.lay(f.bank, code); f.size = code.length;
    f.all = f.vars.slice(); f.vars.length = A;              // (Its arguments are all a caller needs)
    if (f.pub) {
      const bits = f.vars.reduce((n, v, i) => n | (v.byte ? 1 << i : 0), 0), w = n => [n & 255, n >> 8];
      f.entry = this.lay(f.bank, [0x6E, 0x76, A, k.kt === 'none' ? 0 : k.kt === 'bool' ? 3 : k.word ? 2 : 1, ...w(f.addr), ...w(A ? f.vars[0].addr : 0), ...w(bits), f.name.length, ...Buffer.from(f.name, 'latin1')]) - BUF0;
    }
    if (same && this.again(f, was)) return;
    if (was && this.fns.some(x => x !== f && x.calls.has(was))) this.old = f.name;
    if (was) was.name = '';
  },
  space(n) { const a = this.frame; if (a + n > ABI.frend) this.no(this.f.at, 'there\'s no room for its variables', this.f); this.frame += n; return a; },
  // was's code begins with a jump to f's, and was is what f is from now on, for those that call it.  OUT: false if its bank has no room for one
  again(f, was) {
    let to = f.addr;
    if (f.bank !== was.bank) { try { to = this.far(was.bank, f); } catch (e) { if (e instanceof Full) return false; throw e; } }
    this.banks[was.bank].mem.set(bytes('jmp', 'a', to), was.addr - BANK); this.piece(was.bank, was.addr, 3, -1);
    for (const x of this.fns) if (x.calls.has(was)) f.calls.forEach(c => x.calls.add(c));
    Object.assign(was, { bank: f.bank, addr: f.addr, ret: f.ret, entry: f.entry, calls: f.calls, args: f.args, fresh: true });
    this.fns.splice(this.fns.indexOf(f), 1); this.names.set(was.name, { is: 'fn', fn: was });
    return true;
  },
  thunk(g) { return [...bytes('lda', '#', g.addr & 255), ...bytes('sta', 'm', Z.H), ...bytes('lda', '#', g.addr >> 8), ...bytes('sta', 'm', Z.H + 1), ...bytes('ldx', '#', g.bank), ...bytes('jmp', 'a', H.hop)]; },
  // ---- What a bank needs besides: a routine's address there (put at its end the first time), a way to a function in another bank
  rt(b, n) {
    const R = this.banks[b].rt;
    if (!R.has(n)) {
      const need = Object.fromEntries((RTNEEDS[n] || []).map(x => [x, this.rt(b, x)]));
      R.set(n, this.lay(b, assemble(RT[n], this.banks[b].end, { ...Z, ...need }).out));
    }
    return R.get(n);
  },
  far(b, g) {
    const F = this.banks[b].far;
    if (!F.has(g)) { if (this.banks.reduce((n, x) => n + x.far.size, 0) === MAX.far) this.no(this.here(), PIECES); F.set(g, this.lay(b, this.thunk(g))); }
    return F.get(g);
  },
  text(b, s) { return this.lay(b, [...Buffer.from(s, 'latin1'), 0]); },
};
Object.assign(Unit.prototype, PARSER);
const { BUF0 } = N;

const W = { kt: 'num', lo: -32768, hi: 32767 }, B = { kt: 'num', lo: 0, hi: 255 }, BOOL = { kt: 'bool' }, NONE = { kt: 'none' };
const num = (lo, hi) => ({ kt: 'num', lo, hi }), clip = (lo, hi) => lo < -32768 || hi > 32767 ? { ...W, over: true } : num(lo, hi);
const isB = k => k.kt === 'num' && k.lo >= 0 && k.hi <= 255;
const same = (a, b) => a.m === b.m && a.v === b.v, IMM = v => ({ m: '#', v: v & 255 }), MEM = v => ({ m: 'm', v }), isImm = (o, v) => o.m === '#' && o.v === v;
const COMPARE = ['lt', 'gt', 'le', 'ge', 'eq'], FLIP = { lt: 'gt', gt: 'lt', le: 'ge', ge: 'le', eq: 'eq' };
const HELD = 4;                                             // (The places .A is known to be the same as, at most)

class Gen {
  constructor(u, f) { this.u = u; this.f = f; this.code = []; this.fix = []; this.nl = 0; this.pend = new Map(); this.looped = new Set(); this.dead = false; this.tmps = []; this.nt = 0; this.said = []; this.own = 0; this.fresh(); }
  no(e, what) { this.u.no(e, what, this.f); }
  // ---- Code out, and what the registers hold: a the places .A is the same as (HELD at most), y the one .Y is, p the place P points
  // at ({ at, x }: an address, and the operand added to it, or null), nz whether N and Z are .A's
  fresh() { this.a = []; this.y = null; this.p = null; this.nz = false; }
  op(m, how = '', v = 0) { if (!this.dead) { this.code.push(...bytes(m, how, v)); if (this.code.length > MAX.code) this.long(); } }
  long() { this.no(this.f.at, LONG); }
  // A node of the code's own, which a buffer's byte's place is made with: the tree has room for so many
  node(op, v, kids, at) { if (this.u.nn + ++this.own > MAX.all) this.long(); const e = node(op, v, kids, at); if (e.d > MAX.tree) this.no(at, DEEP); return e; }
  twin(e) { if (this.u.nn + ++this.own > MAX.all) this.long(); return e; }
  fixed(x) { if (this.fix.length === MAX.fixes) this.long(); this.fix.push(x); }
  o(m, x) { this.op(m, x.m, x.v); }
  same(x) { this.a.push(x); if (this.a.length > HELD) this.a.shift(); }
  lda(x) { if (this.a.some(q => same(q, x))) return; this.o('lda', x); this.a = [x]; this.nz = true; }
  alu(m, x) { if (x) this.o(m, x); else this.op(m); this.a = []; this.nz = true; }
  kill(v) { const hit = q => q.m === 'm' && q.v === v; this.a = this.a.filter(q => !hit(q)); if (this.y && hit(this.y)) this.y = null; if (this.p && this.p.x && this.p.x.m === 'm' && (this.p.x.v === v || this.p.x.v + 1 === v)) this.p = null; }
  sta(v) { this.op('sta', 'm', v); this.kill(v); this.same(MEM(v)); }
  stz(v) { this.op('stz', 'm', v); this.kill(v); }
  ldy(x) { if (this.y && same(this.y, x)) return; if (this.a.some(q => same(q, x))) this.op('tay'); else this.o('ldy', x); this.y = x; this.nz = false; }
  flags() { if (!this.nz) { this.op('ora', '#', 0); this.nz = true; } }
  lost() { this.a = []; this.nz = false; }                 // (.A something else)
  // ---- Labels and branches: what the registers hold at each branch to a label is kept, and at the label, only what all of them agree on
  state() { return { a: this.a.slice(), y: this.y, p: this.p, nz: this.nz }; }
  join(s, t) {
    const P = s.p && t.p && s.p.at === t.p.at && (s.p.x ? t.p.x && same(s.p.x, t.p.x) : !t.p.x);
    return { a: s.a.filter(x => t.a.some(q => same(q, x))), y: s.y && t.y && same(s.y, t.y) ? s.y : null, p: P ? s.p : null, nz: s.nz && t.nz };
  }
  L() { if (this.nl === MAX.labels) this.long(); return ++this.nl; }
  br(m, l) {
    if (this.dead) return;
    this.fixed({ at: this.code.length, m, l }); this.code.push(0, 0);
    if (!this.looped.has(l)) {
      if (!this.pend.has(l) && this.pend.size === MAX.pend) this.long();
      this.pend.set(l, this.pend.has(l) ? this.join(this.pend.get(l), this.state()) : this.state());
    }
    if (m === 'bra') this.dead = true;
  }
  at(l) {
    const s = this.pend.get(l);
    if (!s) return;
    this.pend.delete(l); Object.assign(this, this.dead ? s : this.join(this.state(), s)); this.dead = false;
    this.fixed({ at: this.code.length, l });
  }
  loop(l) { this.fresh(); this.looped.add(l); this.fixed({ at: this.code.length, l }); }
  end(m, v) { this.op(m, v === undefined ? '' : 'a', v); this.dead = true; }
  // The branches' lengths: each two bytes, or, when it's too far, its opposite over a jmp (five; a bra, the jmp alone), till none's too far
  settle(code, base) {
    const F = this.fix, place = new Map();
    for (let grew = true; grew;) {
      let more = 0; grew = false;
      for (const x of F) { x.to = x.at + more; if (!x.m) place.set(x.l, x.to); else if (x.long) more += x.m === 'bra' ? 1 : 3; }
      for (const x of F) if (x.m && !x.long) { const d = place.get(x.l) - x.to - 2; if (d < -128 || d > 127) x.long = grew = true; }
    }
    const out = []; let from = 0;
    for (const x of F) {
      out.push(...code.slice(from, x.at)); from = x.at;
      if (!x.m) continue;
      from += 2;
      const t = place.get(x.l);
      if (!x.long) out.push(BRANCH[x.m], t - x.to - 2 & 255);
      else { if (x.m !== 'bra') out.push(BRANCH[x.m] ^ 0x20, 3); const a = base() + t; out.push(0x4C, a & 255, a >> 8); }
    }
    out.push(...code.slice(from));
    return out;
  }
  // A word of its own for a while (the frame's: the same one each time it's the nth in use)
  tmp(e) { if (this.nt === this.tmps.length) { if (this.nt === MAXTMP) this.no(e, 'this has too much in it: work some of it out before, in a variable'); this.tmps.push(this.u.space(2)); } return this.tmps[this.nt++]; }
  untmp(n = 1) { this.nt -= n; }
  hold(e, t, byte) { const k = this.num(e); return Object.assign(this.node('tmp', t, null, e), { byte: !!byte, k: byte && !isB(k) ? B : k }); }

  // ---- What an expression is: { kt: 'num', lo, hi } (over: it may have gone past 16 bits), 'bool' (T or NIL) or 'none'
  kind(e) { return e.k || (e.k = this.kindOf(e)); }
  num(e) { const k = this.kind(e); if (k.kt !== 'num') this.no(e, k.kt === 'bool' ? 'this is T or NIL, and a number is wanted' : 'this gives nothing, and a number is wanted'); return k; }
  kindOf(e) {
    const [x, y, z] = e.kids;
    switch (e.op) {
      case 'num': if (e.v > 32767) this.no(e, e.v + ' is past 32767: only an address can be'); return num(e.v, e.v);
      case 't': case 'nil': case 'not': case 'land': case 'lor': case 'lt': case 'gt': case 'le': case 'ge': case 'eq': return BOOL;
      case 'var': return this.f.vars[e.v].byte ? B : W;
      case 'get': case 'peek': return B;
      case 'call': return e.v.ret;
      case 'fdread': case 'fdwrite': return W;
      case 'fdseek': return num(-1, 0);
      case 'add': { const a = this.num(x), b = this.num(y); return clip(a.lo + b.lo, a.hi + b.hi); }
      case 'sub': { const a = this.num(x), b = this.num(y); return clip(a.lo - b.hi, a.hi - b.lo); }
      case 'mul': { const a = this.num(x), b = this.num(y), q = [a.lo * b.lo, a.lo * b.hi, a.hi * b.lo, a.hi * b.hi]; return clip(Math.min(...q), Math.max(...q)); }
      case 'and': { const a = this.num(x), b = this.num(y); return a.lo >= 0 && b.lo >= 0 ? num(0, Math.min(a.hi, b.hi)) : a.lo >= 0 ? num(0, a.hi) : b.lo >= 0 ? num(0, b.hi) : W; }
      case 'or': case 'xor': { const a = this.num(x), b = this.num(y); if (a.lo < 0 || b.lo < 0) return W; let m = a.hi | b.hi; m |= m >> 1; m |= m >> 2; m |= m >> 4; m |= m >> 8; return num(0, m); }
      case 'min': case 'max': { const a = this.num(x), b = this.num(y), M = Math[e.op]; return num(M(a.lo, b.lo), M(a.hi, b.hi)); }
      case 'quot': { const a = this.num(x), b = this.num(y); return a.lo >= 0 && b.lo >= 0 ? num(0, a.hi) : W; }
      case 'rem': { const a = this.num(x), b = this.num(y); return a.lo >= 0 && b.lo >= 0 ? num(0, Math.min(a.hi, Math.max(b.hi - 1, 0))) : W; }
      case 'shl': case 'shr': {
        const a = this.num(x), b = this.num(y);
        if (y.op === 'num') return e.op === 'shl' ? clip(a.lo * 2 ** y.v, a.hi * 2 ** y.v) : num(a.lo >> y.v, a.hi >> y.v);
        if (!isB(b)) this.no(y, 'how far a shift goes has to be a byte, 0 to 255');
        return e.op === 'shl' ? { ...W, over: true } : a.lo >= 0 ? num(0, a.hi) : W;
      }
      case 'do': return this.kind(e.kids[e.kids.length - 1]);
      case 'if': {
        if (!z) return NONE;
        const a = this.kind(y), b = this.kind(z);
        if (a.kt === 'none' || b.kt === 'none') return NONE;
        if (a.kt !== b.kt) this.no(e, 'this is a number one way, and T or NIL the other');
        return a.kt === 'bool' ? BOOL : num(Math.min(a.lo, b.lo), Math.max(a.hi, b.hi));
      }
    }
    return NONE;                                            // (set, while, dotimes, put, poke, fill, copy, nop)
  }
  // What its function gives: its body's, a number as a byte or a word
  ends(e) { const k = this.kind(e); return k.kt === 'num' ? { ...k, word: !isB(k), over: false } : k; }

  // ---- Operands: a thing's low byte and its high one, if it needs no work; else null
  S(e) {
    if (e.op === 'num') return { lo: IMM(e.v), hi: IMM(e.v >> 8) };
    if (e.op === 'tmp') return { lo: MEM(e.v), hi: e.byte ? IMM(0) : MEM(e.v + 1) };
    if (e.op === 'var') { const v = this.f.vars[e.v]; return { lo: MEM(v.addr), hi: v.byte ? IMM(0) : MEM(v.addr + 1) }; }
    if (e.op === 'get' && e.v.bank === this.f.bank && e.kids[0].op === 'num') return { lo: MEM(e.v.at + e.kids[0].v), hi: IMM(0) };
    return null;
  }
  word(t) { return { lo: MEM(t), hi: MEM(t + 1) }; }
  // ---- A buffer's byte: its place is at (an address) and the rest of its index, if that isn't known: as an address ('abs'), one and .Y ('y'),
  // through P ('p'), or in another bank ('far')
  place(e, i) {
    const b = e.v, far = b.bank !== this.f.bank, sums = [];
    if (this.u.check && i.op !== 'num') { const k = this.num(i); if (k.lo < 0 || k.hi >= b.n) return { b, at: b.at, x: this.within(e, i, b.n), far, held: 1 }; }
    let k = 0;
    const lin = x => { if (x.op === 'num') k += x.v; else if (x.op === 'add') x.kids.forEach(lin); else sums.push(x); };
    lin(i);
    const add = (p, q, n) => { if (n === 1) this.twin(p); return this.node('add', 0, [p, this.twin(q)], i); };      // (Copies: each node is one thing's part only)
    return { b, at: b.at + k & 0xFFFF, x: sums.length ? sums.reduce(add) : null, far, held: 0 };
  }
  mode(pl) { return pl.far ? 'far' : !pl.x ? 'abs' : isB(this.num(pl.x)) ? 'y' : 'p'; }
  held(pl) { const s = pl.x && this.S(pl.x), p = this.p; return (!pl.x || s) && p && p.at === pl.at && (s ? p.x && same(p.x, s.lo) : !p.x); }
  keep(pl, e) { const t = this.tmp(e), b = isB(this.num(pl.x)); this.put16(pl.x, t, b); pl.x = this.hold(pl.x, t, b); pl.held++; }
  point(pl) {                                               // P the place's address
    if (this.held(pl)) return;
    const s = pl.x && this.S(pl.x), lo = IMM(pl.at), hi = IMM(pl.at >> 8);
    if (!pl.x) { this.lda(lo); this.sta(Z.P); this.lda(hi); this.sta(Z.P + 1); }
    else if (s) { this.lda(s.lo); this.op('clc'); this.alu('adc', lo); this.op('sta', 'm', Z.P); this.lda(s.hi); this.alu('adc', hi); this.op('sta', 'm', Z.P + 1); this.lost(); }
    else { this.g16(pl.x); this.op('clc'); this.alu('adc', lo); this.op('sta', 'm', Z.P); this.op('txa'); this.alu('adc', hi); this.op('sta', 'm', Z.P + 1); this.lost(); }
    this.p = !pl.x ? { at: pl.at, x: null } : s ? { at: pl.at, x: s.lo } : null;
  }
  yreg(x) { const s = this.S(x); if (s) this.ldy(s.lo); else { this.g8(x); this.op('tay'); this.y = null; } }
  get(e) {
    const own = this.own, pl = this.place(e, e.kids[0]), m = this.mode(pl);
    if (m === 'abs') this.lda(MEM(pl.at));
    else if (m === 'y') { this.yreg(pl.x); this.op('lda', 'ay', pl.at); this.a = []; this.nz = true; }
    else { this.point(pl); if (m === 'p') this.op('lda', 'i', Z.P); else { this.op('ldx', '#', pl.b.bank); this.op('jsr', 'a', H.get); this.y = null; } this.a = []; this.nz = true; }
    this.untmp(pl.held); this.own = own;
  }
  put(e) {
    const own = this.own, [i, x] = e.kids, pl = this.place(e, i), b = pl.b, what = [b, 'a byte of ' + b.name + ' can\'t be '];
    let m = this.mode(pl); const can = !pl.x || !clash(pl.x, x), s = this.S(x), easy = isB(this.num(x)) || !this.u.check;
    const wipe = () => { this.a = this.a.filter(q => q.m !== 'm' || q.v < b.at || q.v >= b.at + b.n); if (this.y && this.y.m === 'm' && this.y.v >= b.at && this.y.v < b.at + b.n) this.y = null; };
    if (m === 'abs') {
      const k = x.op === 'add' && x.kids[1].op === 'num' && Math.abs(x.kids[1].v) === 1 && x.kids[0].op === 'get' && x.kids[0].v === b && x.kids[0].kids[0].op === 'num' && x.kids[0].kids[0].v === i.v && x.kids[1].v;
      if (x.op === 'num' && x.v === 0) this.stz(pl.at);
      else if (k && easy) { this.op(k > 0 ? 'inc' : 'dec', 'm', pl.at); this.kill(pl.at); this.nz = false; }
      else { this.b8(x, what); this.sta(pl.at); }
    } else if (m === 'y') {
      if (this.S(pl.x) && can) { this.b8(x, what); this.yreg(pl.x); }
      else if (s && easy) { this.yreg(pl.x); this.lda(s.lo); }
      else { const t = this.tmp(e); this.g8(pl.x); this.sta(t); this.b8(x, what); this.ldy(MEM(t)); this.untmp(); this.y = null; }
      this.op('sta', 'ay', pl.at); wipe();
    } else {
      if (!can) this.keep(pl, e);
      if (s && easy) { this.point(pl); this.lda(s.lo); }
      else {
        this.b8(x, what);
        if (!this.held(pl)) { const near = !pl.x || this.S(pl.x); if (near) this.op('sta', 'm', Z.T); else this.op('pha'); this.lost(); this.point(pl); if (near) this.op('lda', 'm', Z.T); else this.op('pla'); this.a = []; this.nz = true; }
      }
      if (m === 'p') this.op('sta', 'i', Z.P); else { this.op('ldx', '#', b.bank); this.op('jsr', 'a', H.put); this.lost(); this.y = null; }
      wipe();
    }
    this.untmp(pl.held); this.own = own;
  }
  // ---- A number to .A: its low byte
  g8(e) {
    const s = this.S(e);
    if (s) { this.num(e); this.lda(s.lo); return; }
    const k = this.num(e), [x, y, z] = e.kids;
    switch (e.op) {
      case 'get': return this.get(e);
      case 'call': return this.call(e);
      case 'add': if (y.op === 'num' && Math.abs(y.v) === 1) { this.g8(x); this.alu(y.v > 0 ? 'inc' : 'dec'); return; } return this.two('adc', 'clc', x, y, true, e);
      case 'sub': return this.two('sbc', 'sec', x, y, false, e);
      case 'and': if (y.op === 'num' && (y.v & 255) === 255) return this.g8(x); return this.two('and', '', x, y, true, e);
      case 'or': return this.two('ora', '', x, y, true, e);
      case 'xor': return this.two('eor', '', x, y, true, e);
      case 'shl': if (y.op !== 'num') break; this.g8(x); if (y.v > 7) this.lda(IMM(0)); else for (let i = 0; i < y.v; i++) this.alu('asl'); return;
      case 'shr': if (y.op !== 'num' || !isB(this.num(x))) break; this.g8(x); if (y.v > 7) this.lda(IMM(0)); else for (let i = 0; i < y.v; i++) this.alu('lsr'); return;
      case 'min': case 'max': {
        if (!isB(this.num(x)) || !isB(this.num(y))) break;
        const l = this.L(), n = this.nt, q = this.pair(x, y, e);
        this.o('cmp', q); this.lost(); this.br(e.op === 'min' ? 'bcc' : 'bcs', l); this.lda(q); this.a = []; this.at(l); this.nt = n; this.nz = false; return;
      }
      case 'peek':
        if (x.op === 'num') { this.op('lda', 'a', x.v & 0xFFFF); this.a = []; this.nz = true; return; }
        this.g16(x); this.op('sta', 'm', Z.P); this.op('stx', 'm', Z.P + 1); this.p = null; this.op('lda', 'i', Z.P); this.a = []; this.nz = true; return;
      case 'if': { const l = this.L(), o = this.L(); this.test(x, 0, l); this.g8(y); this.br('bra', o); this.at(l); this.g8(z); this.at(o); return; }
      case 'do': e.kids.slice(0, -1).forEach(q => this.st(q)); return this.g8(e.kids[e.kids.length - 1]);
    }
    this.g16(e); this.nz = false;
  }
  // x in .A, and y's low byte an operand: y worked out into a word of its own, if it has to be (the caller puts nt back)
  pair(x, y, e) {
    const q = this.S(y);
    if (q) { this.g8(x); return q.lo; }
    const t = this.tmp(e);
    if (!clash(x, y)) { this.g8(y); this.sta(t); this.g8(x); return MEM(t); }
    const t2 = this.tmp(e); this.g8(x); this.sta(t2); this.g8(y); this.sta(t); this.lda(MEM(t2)); return MEM(t);
  }
  two(m, pre, x, y, either, e) {
    if (either && !this.S(y) && this.S(x) && !clash(x, y)) [x, y] = [y, x];
    const n = this.nt, q = this.pair(x, y, e);
    if (pre) this.op(pre);
    this.alu(m, q); this.nt = n;
  }
  // ---- A number to .A and .X
  g16(e) {
    const s = this.S(e), k = this.num(e), [x, y, z] = e.kids, chk = this.u.check && k.over;
    if (s) { this.o('ldx', s.hi); this.nz = false; this.lda(s.lo); return; }
    if (isB(k) && ['get', 'call', 'add', 'sub', 'and', 'or', 'xor', 'shl', 'peek', 'if', 'do'].includes(e.op)) { this.g8(e); this.op('ldx', '#', 0); this.nz = false; return; }
    switch (e.op) {
      case 'call': return this.call(e);
      case 'fdread': case 'fdwrite': case 'fdseek': return this.fd(e);
      case 'add': case 'sub': {
        let a = x, b = y; const n = this.nt;
        if (e.op === 'add' && !this.S(b) && this.S(a) && !clash(a, b)) [a, b] = [b, a];
        let q = this.S(b), add = e.op === 'add';
        if (q) this.g16(a);
        else {
          const t = this.tmp(e), bb = isB(this.num(b));
          q = { lo: MEM(t), hi: bb ? IMM(0) : MEM(t + 1) };
          if (!clash(a, b)) { this.put16(b, t, bb); this.g16(a); }
          else { const t2 = this.tmp(e); this.put16(a, t2, false); this.put16(b, t, bb); this.op('ldx', 'm', t2 + 1); this.nz = false; this.lda(MEM(t2)); }
        }
        if (b.op === 'num' && b.v < 0) { add = !add; q = { lo: IMM(-b.v), hi: IMM(-b.v >> 8) }; }
        this.op(add ? 'clc' : 'sec'); this.alu(add ? 'adc' : 'sbc', q.lo);
        if (isImm(q.hi, 0) && !chk) { const l = this.L(); this.lost(); this.br(add ? 'bcc' : 'bcs', l); this.op(add ? 'inx' : 'dex'); this.at(l); }
        else { this.op('sta', 'm', Z.T); this.op('txa'); this.o(add ? 'adc' : 'sbc', q.hi); this.op('tax'); this.lost(); if (chk) this.past('bvc'); this.op('lda', 'm', Z.T); }
        this.lost(); this.nt = n; return;
      }
      case 'and': case 'or': case 'xor': {
        const m = { and: 'and', or: 'ora', xor: 'eor' }[e.op], n = this.nt; let a = x, b = y;
        if (!this.S(b) && this.S(a) && !clash(a, b)) [a, b] = [b, a];
        let q = this.S(b);
        if (q) this.g16(a);
        else { const t = this.tmp(e); q = this.word(t); if (!clash(a, b)) { this.put16(b, t, false); this.g16(a); } else { const t2 = this.tmp(e); this.put16(a, t2, false); this.put16(b, t, false); this.op('ldx', 'm', t2 + 1); this.nz = false; this.lda(MEM(t2)); } }
        this.o(m, q.lo); this.op('sta', 'm', Z.T); this.op('txa'); this.o(m, q.hi); this.op('tax'); this.op('lda', 'm', Z.T); this.lost(); this.nt = n; return;
      }
      case 'shl': case 'shr': {
        const left = e.op === 'shl', a = this.num(x);
        if (y.op !== 'num' || chk) {
          const n = this.nt;
          if (this.S(y)) { this.g16(x); this.o('ldy', this.S(y).lo); }
          else { const t = this.tmp(e), t2 = this.tmp(e); this.put16(x, t, false); this.g8(y); this.op('tay'); this.op('ldx', 'm', t + 1); this.op('lda', 'm', t); }
          this.op('jsr', 'a', this.u.rt(this.f.bank, chk ? 'cshl' : left ? 'shl' : 'shr')); this.lost(); this.y = null; if (chk) this.past('bcc'); this.nt = n; return;
        }
        const c = y.v;
        if (left && c > 7) { this.g8(x); for (let i = 8; i < c; i++) this.op('asl'); this.op('tax'); this.lost(); this.lda(IMM(0)); this.nz = false; return; }
        if (left && c > 3 && isB(a)) { this.g8(x); this.op('sta', 'm', Z.T); for (let i = c; i < 8; i++) this.op('lsr'); this.op('tax'); this.op('lda', 'm', Z.T); for (let i = 0; i < c; i++) this.op('asl'); this.lost(); return; }
        if (!left && isB(a)) { this.g8(e); this.op('ldx', '#', 0); this.nz = false; return; }
        this.g16(x);
        if (!left && c > 7) { this.op('txa'); this.op('ldx', '#', 0); if (a.lo < 0) { const l = this.L(); this.lost(); this.op('cmp', '#', 128); this.br('bcc', l); this.op('dex'); this.at(l); } for (let i = 8; i < c; i++) { if (a.lo < 0) this.op('cpx', '#', 128); this.op(a.lo < 0 ? 'ror' : 'lsr'); } this.lost(); return; }
        this.op('stx', 'm', Z.T);
        for (let i = 0; i < c; i++) { if (left) { this.op('asl'); this.op('rol', 'm', Z.T); } else if (a.lo < 0) { this.op('cpx', '#', 128); this.op('ror', 'm', Z.T); this.op('ror'); } else { this.op('lsr', 'm', Z.T); this.op('ror'); } }
        this.op('ldx', 'm', Z.T); this.lost(); return;
      }
      case 'mul': case 'quot': case 'rem': return this.sum(e, x, y, chk);
      case 'min': case 'max': {
        if (isB(this.num(x)) && isB(this.num(y))) { this.g8(e); this.op('ldx', '#', 0); this.nz = false; return; }
        const n = this.nt, t = this.tmp(e), t2 = this.tmp(e), l = this.L(), o = this.L(), a = this.word(t), b = this.word(t2);
        this.put16(x, t, false); this.put16(y, t2, false); this.cmp16(a, b, e.op === 'min' ? 'lt' : 'ge', 0, l, false);
        this.o('ldx', a.hi); this.o('lda', a.lo); this.lost(); this.br('bra', o); this.at(l); this.o('ldx', b.hi); this.o('lda', b.lo); this.lost(); this.at(o); this.lost(); this.nt = n; return;
      }
      case 'if': { const l = this.L(), o = this.L(); this.test(x, 0, l); this.g16(y); this.lost(); this.br('bra', o); this.at(l); this.g16(z); this.lost(); this.at(o); this.lost(); return; }
      case 'do': e.kids.slice(0, -1).forEach(q => this.st(q)); return this.g16(e.kids[e.kids.length - 1]);
    }
    throw new Error('g16: ' + e.op);
  }
  // A product, a quotient or a remainder: x and y in M and N, by the shortest routine that will do
  sum(e, x, y, chk) {
    const mul = e.op === 'mul', n = this.nt;
    if (mul && isB(this.num(x)) && !isB(this.num(y)) && !clash(x, y)) [x, y] = [y, x];
    const a = this.num(x), b = this.num(y), q = this.S(y), M = Z.M, D = Z.N;
    const rt = chk ? 'cmul' : mul ? isB(b) ? 'mul8' : 'mul' : a.lo < 0 || b.lo < 0 ? 'sdiv' : !isB(b) ? 'div' : isB(a) ? 'div88' : 'div8';
    if (q) { this.g16(x); this.op('sta', 'm', M); this.op('stx', 'm', M + 1); this.o('lda', q.lo); this.op('sta', 'm', D); this.o('lda', q.hi); this.op('sta', 'm', D + 1); }
    else { const t = this.tmp(e); this.put16(x, t, false); this.g16(y); this.op('sta', 'm', D); this.op('stx', 'm', D + 1); this.op('lda', 'm', t); this.op('sta', 'm', M); this.op('lda', 'm', t + 1); this.op('sta', 'm', M + 1); }
    this.fresh();
    if (!mul && this.u.check && y.op !== 'num') { const l = this.L(); this.op('lda', 'm', D); this.op('ora', 'm', D + 1); this.br('bne', l); this.fail('a division by 0'); this.at(l); this.fresh(); }
    this.op('jsr', 'a', this.u.rt(this.f.bank, rt));
    if (chk) this.past('bcc');
    if (!mul) { const r = e.op === 'quot' ? M : Z.R; this.op('lda', 'm', r); this.op('ldx', 'm', r + 1); }
    this.nt = n;
  }
  // A number stored: in a byte (b) or a word.  what: the byte's words, if it's checked
  put16(e, t, b, what) {
    const s = this.S(e), l = this.L(), o = this.L(), k = this.num(e);
    if (e.op === 'num') {
      if (b && !isB(k)) { if (e.v & 255) { this.lda(s.lo); this.sta(t); } else this.stz(t); return; }
      const lo = e.v & 255, hi = e.v >> 8 & 255;
      if (lo) { this.lda(s.lo); this.sta(t); } else this.stz(t);
      if (!b) { if (hi) { this.lda(s.hi); this.sta(t + 1); } else this.stz(t + 1); }
      return;
    }
    if (e.op === 'if') { this.test(e.kids[0], 0, l); this.put16(e.kids[1], t, b, what); this.br('bra', o); this.at(l); this.put16(e.kids[2], t, b, what); this.at(o); return; }
    if (e.op === 'do') { e.kids.slice(0, -1).forEach(q => this.st(q)); return this.put16(e.kids[e.kids.length - 1], t, b, what); }
    if (b) { this.b8(e, what); this.sta(t); return; }
    if (s) { if (s.lo.m === 'm' && s.lo.v === t) return; this.lda(s.lo); this.sta(t); if (s.hi.m === '#') this.stz(t + 1); else { this.lda(s.hi); this.sta(t + 1); } return; }
    if (isB(k)) { this.g8(e); this.sta(t); this.stz(t + 1); return; }
    this.g16(e); this.op('sta', 'm', t); this.op('stx', 'm', t + 1); this.kill(t); this.kill(t + 1); this.same(MEM(t));
  }
  // ---- The checks' (u.check): what: [what it's about, its words, the value after them if they end with a space]
  // A byte to .A: its value looked at, if it may not be one
  b8(e, what) {
    if (!this.u.check || !what || isB(this.num(e))) return this.g8(e);
    if (e.op === 'num') this.no(e, what[1] + e.v);
    const l = this.L(); this.g16(e); this.lost(); this.op('cpx', '#', 0); this.br('beq', l); this.fail(what[1], what[0]); this.at(l); this.lost();
  }
  // A place in a buffer (0 to n - 1), in a word of its own.  OUT: it, a node
  within(e, i, n) {
    const t = this.tmp(e), l = this.L(), o = this.L();
    this.put16(i, t, false); this.op('lda', 'm', t + 1); this.lost(); this.op('cmp', '#', n >> 8); this.br('bcc', l);
    if (n & 255) { this.br('bne', o); this.op('lda', 'm', t); this.op('cmp', '#', n & 255); this.br('bcc', l); this.at(o); }
    this.op('lda', 'm', t); this.op('ldx', 'm', t + 1); this.fail(this.u.outside(e.v), e.v); this.at(l); this.lost();
    return Object.assign(this.node('tmp', t, null, e), { k: num(0, n - 1) });
  }
  past(m) { const l = this.L(); this.br(m, l); this.fail('a number past 16 bits (-32768 to 32767)'); this.at(l); this.lost(); }
  fail(words, of) {
    let s = this.said.find(x => x.words === words && x.of === of);
    if (!s && this.said.length === MAX.said) this.long();
    if (!s) this.said.push(s = { words, of, at: this.u.text(this.f.bank, this.f.name + ': ' + words) });
    this.op('jsr', 'a', H.fail); if (!this.dead) this.code.push(s.at & 255, s.at >> 8); this.dead = true;
  }
  // ---- A test: to T if it's so, to F if it isn't; the one that's 0, on past it
  test(e, T, F) {
    const [x, y, z] = e.kids;
    switch (e.op) {
      case 't': if (T) this.br('bra', T); return;
      case 'nil': if (F) this.br('bra', F); return;
      case 'do': e.kids.slice(0, -1).forEach(q => this.st(q)); return this.test(e.kids[e.kids.length - 1], T, F);
      case 'not': return this.test(x, F, T);
      case 'land': { const l = F || this.L(); e.kids.forEach((q, i) => this.test(q, i === e.kids.length - 1 ? T : 0, l)); if (!F) this.at(l); return; }
      case 'lor': { const l = T || this.L(); e.kids.forEach((q, i) => this.test(q, l, i === e.kids.length - 1 ? F : 0)); if (!T) this.at(l); return; }
      case 'if': {
        if (this.kind(e).kt !== 'bool') break;
        const l = this.L(), o = this.L();
        this.test(x, 0, l); this.test(y, T || o, F || o); this.at(l); this.test(z, T || o, F || o); this.at(o); return;
      }
      case 'call': if (this.kind(e).kt !== 'bool') break; this.call(e); this.nz = true; return this.go('bne', 'beq', T, F);
      case 'lt': case 'gt': case 'le': case 'ge': case 'eq': return this.cmp(e.op, x, y, T, F, e);
    }
    this.no(e, this.kind(e).kt === 'num' ? 'a test that\'s a number is always true, 0 too: compare it' : 'this gives nothing, so it can\'t be a test');
  }
  go(t, f, T, F) { if (T) { this.br(t, T); if (F) this.br('bra', F); } else this.br(f, F); }
  cmp(h, x, y, T, F, e) {
    if (x.op === 'num' && y.op !== 'num') { [x, y] = [y, x]; h = FLIP[h]; }
    const a = this.num(x), b = this.num(y), n = this.nt; let k = y.op === 'num' ? y.v : null;
    if (isB(a) && isB(b)) {
      if (k !== null) {
        const nil = (h === 'gt' && k === 0) || (h === 'ge' && k === 1), zero = (h === 'eq' && k === 0) || (h === 'lt' && k === 1);
        if (nil || zero) { this.g8(x); this.flags(); return zero ? this.go('beq', 'bne', T, F) : this.go('bne', 'beq', T, F); }
        if (h === 'eq') {
          const one = !(k & k - 1) && x.op === 'and' && x.kids[1].op === 'num' && x.kids[1].v === k;    // (A bit asked for: there, or 0)
          this.g8(x); if (one) { this.flags(); return this.go('bne', 'beq', T, F); }
          this.op('cmp', '#', k); this.nz = false; return this.go('beq', 'bne', T, F);
        }
        if (h === 'gt') { h = 'ge'; k++; } else if (h === 'le') { h = 'lt'; k++; }
        this.g8(x);
        if (k > 255) { if (h === 'lt') { if (T) this.br('bra', T); } else if (F) this.br('bra', F); return; }
        this.op('cmp', '#', k); this.nz = false;
      } else {
        const turn = h === 'gt' || h === 'le' || (h === 'eq' && !this.S(y) && this.S(x));
        if (!turn || !clash(x, y)) { if (turn) { [x, y] = [y, x]; h = { gt: 'lt', le: 'ge', eq: 'eq' }[h]; } const q = this.pair(x, y, e); this.o('cmp', q); }
        else { const t = this.tmp(e); this.g8(x); this.sta(t); this.g8(y); this.o('cmp', MEM(t)); h = { gt: 'lt', le: 'ge' }[h] || h; }
        this.nz = false; this.nt = n;
      }
      return h === 'eq' ? this.go('beq', 'bne', T, F) : h === 'lt' ? this.go('bcc', 'bcs', T, F) : this.go('bcs', 'bcc', T, F);
    }
    if (k === 0 && x.op === 'sub' && isB(this.num(x.kids[0])) && isB(this.num(x.kids[1]))) return this.cmp(h, x.kids[0], x.kids[1], T, F, e);   // (Two bytes' difference and 0: the two)
    let turn = false;
    if (h === 'gt' || h === 'le') { if (k !== null && k < 32767) { k++; h = h === 'gt' ? 'ge' : 'lt'; } else { turn = true; [x, y] = [y, x]; h = h === 'gt' ? 'lt' : 'ge'; } }
    if (k === 0 && !turn && h !== 'eq') {
      const s = this.S(x);
      if (s) this.lda(s.hi); else { this.g16(x); this.op('txa'); this.a = []; this.nz = true; }
      this.flags(); return h === 'lt' ? this.go('bmi', 'bpl', T, F) : this.go('bpl', 'bmi', T, F);
    }
    const can = !clash(x, y), small = a.lo >= -16384 && a.hi < 16384 && b.lo >= -16384 && b.hi < 16384;
    let q = null, r = k !== null && !turn ? { lo: IMM(k), hi: IMM(k >> 8) } : !turn || can ? this.S(y) : null;
    if (r) { q = this.S(x); if (!q) this.g16(x); }
    else if (turn || can) { const t = this.tmp(e); this.put16(y, t, false); r = this.word(t); q = this.S(x); if (!q) this.g16(x); }
    else { const t2 = this.tmp(e), t = this.tmp(e); this.put16(x, t2, false); q = this.word(t2); this.put16(y, t, false); r = this.word(t); }
    this.cmp16(q, r, h, T, F, small); this.nt = n;
  }
  // q (null: .A and .X) against r: lt, ge or eq.  small: neither so big that their difference is past 16 bits
  cmp16(q, r, h, T, F, small) {
    if (h === 'eq') {
      const f = F || this.L();
      if (q) this.lda(q.lo);
      this.o('cmp', r.lo); this.nz = false; this.br('bne', f);
      if (q) { this.lda(q.hi); this.o('cmp', r.hi); } else this.o('cpx', r.hi);
      this.nz = false; this.go('beq', 'bne', T, F); if (!F) this.at(f); return;
    }
    if (q) this.lda(q.lo);
    this.o('cmp', r.lo); if (q) this.o('lda', q.hi); else this.op('txa');
    this.lost(); this.o('sbc', r.hi);
    if (!small) { const l = this.L(); this.br('bvc', l); this.op('eor', '#', 128); this.at(l); }
    return h === 'lt' ? this.go('bmi', 'bpl', T, F) : this.go('bpl', 'bmi', T, F);
  }
  // ---- A call: each argument to its place, those before one whose working out calls it too kept aside till then
  args(e) {
    const g = e.v, last = e.kids.reduce((m, x, i) => this.reaches(x, g) ? i : m, -1), aside = [], n = this.nt;
    e.kids.forEach((x, i) => {
      const v = g.vars[i], what = [v, g.name + '\'s argument ' + (i + 1) + ' is a byte, and can\'t be '];
      if (i < last) { const t = this.tmp(e); this.put16(x, t, v.byte, what); aside.push([t, v]); } else this.put16(x, v.addr, v.byte, what);
    });
    for (const [t, v] of aside) { this.lda(MEM(t)); this.sta(v.addr); if (!v.byte) { this.lda(MEM(t + 1)); this.sta(v.addr + 1); } }
    this.nt = n;
    return g.bank === this.f.bank ? g.addr : this.u.far(this.f.bank, g);
  }
  reaches(e, g) { return (e.op === 'call' && (e.v === g || e.v.calls.has(g))) || e.kids.some(x => this.reaches(x, g)); }
  call(e) { const at = this.args(e); this.op('jsr', 'a', at); this.fresh(); }
  // ---- The system's READ, WRITE and SEEK: an fd, and bytes of a buffer in this bank.  How many were read or written (SEEK: 0), or -1
  fd(e) {
    const [d, i, c] = e.kids, b = e.v, n = this.nt, own = this.own, seek = e.op === 'fdseek', t = this.tmp(e), L = b && b.n + 1;
    this.put16(d, t, true, [0, 'a file\'s number can\'t be ']);
    if (seek) { this.g16(i); this.op('sta', 'm', Z.r0); this.op('stx', 'm', Z.r0 + 1); this.op('stz', 'm', Z.r1); this.op('stz', 'm', Z.r1 + 1); this.op('ldx', '#', 0); }
    else {
      if (b.bank !== this.f.bank) this.no(e, b.name + ' is in another bank: a file\'s bytes go to or from a buffer in the function\'s own');
      let p = i, q = c;
      if (this.u.check && !(i.op === 'num' && c.op === 'num')) {
        if (i.op !== 'num') p = this.within(e, i, L);
        if (c.op !== 'num') q = this.within(e, c, L);
        this.within(e, this.node('add', 0, [this.twin(p), this.twin(q)], e), L);
      } else if (!this.S(i) || clash(i, c)) { const t2 = this.tmp(e); this.put16(i, t2, false); p = this.hold(i, t2, false); }
      this.g16(q); this.op('sta', 'm', Z.r1); this.op('stx', 'm', Z.r1 + 1); this.lost();
      if (p.op === 'num') { this.op('lda', '#', b.at + p.v & 255); this.op('sta', 'm', Z.r0); this.op('lda', '#', b.at + p.v >> 8); this.op('sta', 'm', Z.r0 + 1); }
      else { this.g16(p); this.op('clc'); this.op('adc', '#', b.at & 255); this.op('sta', 'm', Z.r0); this.op('txa'); this.op('adc', '#', b.at >> 8); this.op('sta', 'm', Z.r0 + 1); }
    }
    this.op('lda', 'm', t); this.op('jsr', 'a', { fdread: 0xF8C9, fdwrite: 0xF8CC, fdseek: 0xF8CF }[e.op]); this.fresh(); this.nt = n; this.own = own;
    const l = this.L(), o = this.L();
    this.br('bcs', l); if (seek) { this.op('lda', '#', 0); this.op('ldx', '#', 0); } this.br('bra', o); this.at(l); this.op('lda', '#', 255); this.op('ldx', '#', 255); this.at(o); this.fresh();
  }
  // ---- For what it does
  idle(e) { return !e || e.op === 't' || e.op === 'nil' || e.op === 'nop'; }
  st(e) {
    if (this.dead) return;
    const [x, y, z] = e.kids;
    switch (e.op) {
      case 't': case 'nil': case 'nop': return;
      case 'do': return e.kids.forEach(q => this.st(q));
      case 'set': return this.set(e, x);
      case 'put': return this.put(e);
      case 'call': this.call(e); return;
      case 'fdread': case 'fdwrite': case 'fdseek': this.fd(e); return;
      case 'if': {
        const l = this.L(), o = this.L();
        if (this.idle(y) && this.idle(z)) this.no(e, 'this if has nothing to do');
        if (this.idle(z)) { this.test(x, 0, l); this.st(y); this.at(l); return; }
        if (this.idle(y)) { this.test(x, l, 0); this.st(z); this.at(l); return; }
        this.test(x, 0, l); this.st(y); this.br('bra', o); this.at(l); this.st(z); this.at(o); return;
      }
      case 'while': {
        const t = this.L(), o = this.L();
        this.test(x, 0, o); if (!this.dead) { this.loop(t); e.kids.slice(1).forEach(q => this.st(q)); this.stop(); this.test(x, t, 0); } this.at(o); return;
      }
      case 'dotimes': return this.dotimes(e, x);
      case 'poke': {
        const what = [0, 'a byte of memory can\'t be '];
        if (x.op === 'num') { if (y.op === 'num' && y.v === 0) this.op('stz', 'm', x.v & 0xFFFF); else { this.b8(y, what); this.op('sta', 'm', x.v & 0xFFFF); } return; }
        const n = this.nt, t = this.tmp(e);
        if (!clash(x, y)) { this.b8(y, what); this.sta(t); this.g16(x); this.op('sta', 'm', Z.P); this.op('stx', 'm', Z.P + 1); this.p = null; this.lda(MEM(t)); }
        else { this.put16(x, t, false); this.b8(y, what); this.o('ldx', MEM(t)); this.op('stx', 'm', Z.P); this.o('ldx', MEM(t + 1)); this.op('stx', 'm', Z.P + 1); this.p = null; this.nz = false; }
        this.op('sta', 'i', Z.P); this.nt = n; return;
      }
      case 'fill': return this.fill(e, x, y, z);
      case 'copy': return this.copy(e);
    }
    this.no(e, 'this does nothing here');
  }
  // (A loop's end: Ctrl-C looked for)
  stop() { if (this.dead) return; this.op('bit', 'm', ABI.intr); this.code.push(0x10, 3); this.op('jmp', 'a', H.stop); this.nz = false; }
  set(e, y) {
    const v = this.f.vars[e.v], V = v.addr, k = this.num(y), chk = this.u.check && (k.over || (v.byte && !isB(k)));
    const [a, b] = y.kids, what = [v, v.name + ' is a byte, and can\'t be '];
    if (y.op === 'add' && a.op === 'var' && a.v === e.v && b.op === 'num' && !chk) {
      if (b.v === 1 && !v.byte) { const l = this.L(); this.op('inc', 'm', V); this.kill(V); this.kill(V + 1); this.nz = false; this.br('bne', l); this.op('inc', 'm', V + 1); this.at(l); return; }
      if (Math.abs(b.v) === 1 && v.byte) { this.op(b.v > 0 ? 'inc' : 'dec', 'm', V); this.kill(V); this.nz = false; return; }
    }
    const p = (y.op === 'add' || y.op === 'sub') && !v.byte && !chk && this.S(a), q0 = p && this.S(b);
    if (q0) {
      let add = y.op === 'add', q = q0;
      if (b.op === 'num' && b.v < 0) { add = !add; q = { lo: IMM(-b.v), hi: IMM(-b.v >> 8) }; }
      this.lda(p.lo); this.op(add ? 'clc' : 'sec'); this.alu(add ? 'adc' : 'sbc', q.lo);
      if (p.lo.m === 'm' && p.lo.v === V && isImm(q.hi, 0)) { const l = this.L(); this.sta(V); this.kill(V + 1); this.br(add ? 'bcc' : 'bcs', l); this.op(add ? 'inc' : 'dec', 'm', V + 1); this.at(l); this.nz = false; return; }
      this.op('sta', 'm', V); this.o('lda', p.hi); this.o(add ? 'adc' : 'sbc', q.hi); this.op('sta', 'm', V + 1); this.lost(); this.kill(V); this.kill(V + 1); return;
    }
    this.put16(y, V, v.byte, what);
  }
  dotimes(e, c) {
    const v = this.f.vars[e.v], V = v.addr, k = this.num(c), t = this.L(), o = this.L(), body = e.kids.slice(1), n = this.nt;
    if (v.byte && c.op === 'num' && c.v > 255) this.no(e, v.name + ' is a byte, so it counts to 255 at most');
    let lim = c.op === 'num' || (c.op === 'var' && !body.some(q => q.fx & WV)) ? this.S(c) : null;
    if (!lim || (v.byte && this.u.check && !isB(k))) { const u = this.tmp(e); this.put16(c, u, v.byte, [v, v.name + ' is a byte, and can\'t count to ']); lim = v.byte ? { lo: MEM(u), hi: IMM(0) } : this.word(u); }
    this.stz(V); if (!v.byte) this.stz(V + 1);
    const more = (T, F) => { if (v.byte) { this.lda(MEM(V)); this.o('cmp', lim.lo); this.nz = false; this.go('bcc', 'bcs', T, F); } else this.cmp16(this.word(V), lim, 'lt', T, F, false); };
    if (k.lo < 1) more(0, o);
    this.loop(t); body.forEach(q => this.st(q)); this.stop();
    if (!this.dead) { const l = this.L(); this.op('inc', 'm', V); this.kill(V); this.kill(V + 1); this.nz = false; if (!v.byte) { this.br('bne', l); this.op('inc', 'm', V + 1); this.at(l); } more(t, 0); }
    this.at(o); this.nt = n;
  }
  fill(e, x, i, c) {
    const b = e.v, n = b.n, what = [b, 'a byte of ' + b.name + ' can\'t be '], l = this.L(), sta = at => this.op('sta', 'ay', at), t0 = this.nt, own = this.own;
    if (b.bank !== this.f.bank) this.no(e, b.name + ' is in another bank: only a buffer in the function\'s own can be filled or copied');
    if (!i) {
      this.b8(x, what); this.op('ldy', '#', 0); this.loop(l);
      if (n <= 256) { sta(b.at); this.op('iny'); if (n < 256) this.op('cpy', '#', n); } else { let p = 0; for (; p + 256 <= n; p += 256) sta(b.at + p); if (p < n) sta(b.at + n - 256); this.op('iny'); }
      this.br('bne', l); this.fresh(); return;
    }
    const t = this.tmp(e), m = c.v; this.b8(x, what); this.sta(t);
    const pl = this.spot(e, b, i, m); this.point(pl); this.op('ldy', '#', m); this.y = null; this.lda(MEM(t)); this.loop(l);
    this.op('dey'); this.op('sta', 'iy', Z.P); if (m > 1) { this.op('cpy', '#', 0); this.br('bne', l); } this.fresh(); this.nt = t0; this.own = own;
  }
  // A place with m bytes from it
  spot(e, b, i, m) { const g = { v: b }; if (this.u.check && i.op !== 'num') { const k = this.num(i); if (k.lo < 0 || k.hi + m > b.n) return { b, at: b.at, x: this.within({ ...e, v: b }, i, b.n - m + 1), held: 1 }; } return this.place(g, i); }
  copy(e) {
    const [i, j, c] = e.kids, n = c.v, a = e.v, b = e.w, l = this.L(), t0 = this.nt, own = this.own;
    for (const x of [a, b]) if (x.bank !== this.f.bank) this.no(e, x.name + ' is in another bank: only a buffer in the function\'s own can be filled or copied');
    const to = this.spot(e, a, i, n); if (to.x && !this.S(to.x)) this.keep(to, e);   // (Before the other: and a call in it would use H)
    const from = this.spot(e, b, j, n);
    this.point(from); this.op('lda', 'm', Z.P); this.op('sta', 'm', Z.H); this.op('lda', 'm', Z.P + 1); this.op('sta', 'm', Z.H + 1); this.lost(); this.point(to);
    const up = a === b && i.v < j.v;                         // (Inside one buffer, down: the first byte first)
    this.op('ldy', '#', up ? 0 : n - 1); this.loop(l); this.op('lda', 'iy', Z.H); this.op('sta', 'iy', Z.P);
    if (up) { this.op('iny'); if (n < 256) this.op('cpy', '#', n); this.br('bne', l); } else { this.op('dey'); if (n > 128) { this.op('cpy', '#', 255); this.br('bne', l); } else this.br('bpl', l); }
    this.fresh(); this.nt = t0; this.own = own;
  }
  // ---- What its function gives: nothing, T or NIL (.A 1 or 0, Z so), or a number (.A; and .X if it's a word)
  ret(e, k) {
    if (this.dead) return;
    if (e.op === 'do') { e.kids.slice(0, -1).forEach(q => this.st(q)); return this.ret(e.kids[e.kids.length - 1], k); }
    if (e.op === 'if' && !(k.kt === 'none' && this.idle(e.kids[1]) && this.idle(e.kids[2]))) { const l = this.L(); this.test(e.kids[0], 0, l); this.ret(e.kids[1], k); this.at(l); if (e.kids[2]) this.ret(e.kids[2], k); else this.leave(); return; }
    if (e.op === 'call' && (k.kt === 'none' || (k.kt === 'bool' ? e.v.ret.kt === 'bool' : e.v.ret.word === k.word))) { const at = this.args(e); this.end('jmp', at); return; }
    if (k.kt === 'none') this.st(e);
    else if (k.kt === 'bool') {
      if (e.op === 't' || e.op === 'nil') this.op('lda', '#', e.op === 't' ? 1 : 0);
      else { const l = this.L(); this.test(e, 0, l); this.op('lda', '#', 1); this.leave(); this.at(l); this.op('lda', '#', 0); }
    } else if (k.word) this.g16(e); else this.g8(e);
    this.leave();
  }
  leave() { if (!this.dead) this.end('rts'); }
  run(e, k) { this.ret(e, k); this.leave(); return this.code; }
}
module.exports = { Gen, HEAD, RT, H, Z, bytes, assemble };
