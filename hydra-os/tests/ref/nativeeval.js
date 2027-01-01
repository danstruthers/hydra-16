// ****************************************************************************
// nativeeval.js: native.js's functions run, two ways, to be compared with each other (tests/nativefuzz.js):
//   Code    what they're compiled to, on a 65C02 alone with its banks, called as hylang's native-call calls them
//   Meaning what ordinary hylang makes of them: their trees worked out in order, with numbers of any size, each part before the next
// Both have call(name, number ...), which gives a number, true or null, and buf(name), a buffer's bytes as they are.
// A call of Code that stops in the middle gives { stop: true } (Ctrl-C) or { fail: words } (a check's).  One of Meaning notes the first
// thing a native function may not do: bad ('' if there's none), an index outside, a byte past 255, a number past 16 bits.
'use strict';
const { createCpu } = require('../../../base/sim/lib/cpu65c02.js');
const { ABI, BANK, TABLE } = require('./native.js');
const { Z } = require('./nativegen.js');

// A file that isn't one: what's asked of it noted, in log; what's read, made up.  Fd 3's and above, not open
function files(log, what, fd, b) {
  log.push(what, fd, ...typeof b === 'number' ? [b & 0xFFFF] : what === 'write' ? b : [b.length]);
  if (fd > 2) return -1;
  if (what === 'read') for (let i = 0; i < b.length; i++) b[i] = log.length * 7 + i;
  return typeof b === 'number' ? 0 : b.length;
}

class Code {
  constructor(u) {
    this.u = u; this.files = []; this.mem = new Uint8Array(65536); this.banks = u.banks.map(b => Uint8Array.from(b.mem));
    for (const b of this.banks) this.banks.forEach((_, i) => { b[TABLE - BANK + i] = i + 1; });
    const M = this.mem, at = a => a >= BANK && a < 0xA000;
    this.cpu = createCpu({ rd: a => at(a) ? this.banks[M[0] - 1][a - BANK] : M[a], wr: (a, v) => { if (at(a)) this.banks[M[0] - 1][a - BANK] = v; else M[a] = v; } });
  }
  call(name, ...args) {
    const { cpu, mem } = this, f = this.u.fns.find(f => f.name === name);
    args.forEach((v, i) => { const x = f.vars[i]; mem[x.addr] = v & 255; if (!x.byte) mem[x.addr + 1] = v >> 8 & 255; });
    mem[0] = f.bank + 1; mem[0x1FF] = 0xFE; mem[0x1FE] = 0xFF; mem[0x1FD] = 0xFD; mem[0x1FC] = 0xFF;      // (Back at $FE00; its way out in the middle, $FF00)
    mem[ABI.nsp] = 0xFD; cpu.S = 0xFB; cpu.PC = f.addr;
    const c = cpu.cyc; let k = 0;
    while (cpu.PC < 0xFE00) { if (cpu.PC > 0xF800) this.system(); else cpu.step(); if (++k > 5e6) throw new Error(name + ' never ends'); }
    this.cyc = cpu.cyc - c;
    if (cpu.PC === 0xFF00 && cpu.A === 128) return { stop: true };
    if (cpu.PC === 0xFF00) {
      const B = this.banks[mem[0] - 1], w = a => mem[a] | mem[a + 1] << 8; let at = w(Z.N) + 1; at = B[at - BANK] | B[at + 1 - BANK] << 8;
      let s = ''; while (B[at - BANK]) s += String.fromCharCode(B[at++ - BANK]);
      return { fail: s.endsWith(' ') ? s + (w(Z.M) << 16 >> 16) : s };
    }
    if (cpu.S !== 0xFD) throw new Error(name + ': the stack');
    return f.ret.kt === 'none' ? null : f.ret.kt === 'bool' ? cpu.A ? true : null : f.ret.word ? (cpu.A | cpu.X << 8) << 16 >> 16 : cpu.A;
  }
  // READ, WRITE and SEEK, as files() does them; the way back
  system() {
    const { cpu, mem } = this, w = a => mem[a] | mem[a + 1] << 8, B = this.banks[mem[0] - 1], at = w(Z.r0) - BANK, seek = cpu.PC === 0xF8CF;
    const r = files(this.files, { 0xF8C9: 'read', 0xF8CC: 'write', 0xF8CF: 'seek' }[cpu.PC], cpu.A, seek ? w(Z.r0) : B.subarray(at, at + w(Z.r1)));
    cpu.P = cpu.P & 0xFE | (r < 0); cpu.A = r & 255; cpu.X = r >> 8 & 255; cpu.Y = 0x55; mem[Z.r0] = mem[Z.r1] = 0xAA;
    cpu.PC = (mem[0x100 + cpu.S + 1] | mem[0x100 + cpu.S + 2] << 8) + 1; cpu.S += 2;
  }
  buf(name) { const b = this.u.bufs.find(b => b.name === name); return this.banks[b.bank].subarray(b.at - BANK, b.at - BANK + b.n); }
}

class Meaning {
  constructor(u) { this.u = u; this.files = []; this.mem = new Uint8Array(65536); this.bad = ''; this.b = new Map(u.bufs.map(b => [b, Uint8Array.from(u.banks[b.bank].mem.subarray(b.at - BANK, b.at - BANK + b.n))])); }
  call(name, ...args) { const f = this.u.fns.find(f => f.name === name); this.steps = 0; return this.run(f, args); }
  buf(name) { return this.b.get(this.u.bufs.find(b => b.name === name)); }
  run(f, args) {
    const V = args.map((v, i) => this.fit(f.vars[i], v)), r = this.ev(f.tree, V, f);
    return f.ret.kt === 'none' ? null : r;
  }
  not(what) { if (!this.bad) this.bad = what; }
  fit(v, x) { if (v.byte && (x < 0 || x > 255)) this.not('byte'); return x; }
  fd(d) { if (d < 0 || d > 255) this.not('byte'); return d; }
  word(x) { if (x < -32768 || x > 32767) this.not('word'); return Math.abs(x) > 2 ** 31 ? x | 0 : x; }   // (Past 32 bits, its low ones: no more is wanted of it)
  ev(e, V, f) {
    if (++this.steps > 2e5) throw new Error('never ends');
    const E = q => this.ev(q, V, f), so = q => E(q) !== null, [x, y, z] = e.kids, T = c => c ? true : null, w = (a, b, op) => this.word(op(a, b));
    const byte = (b, i) => { const B = this.b.get(b); if (i < 0 || i >= B.length) { this.not('index'); return null; } return B; };
    switch (e.op) {
      case 'num': return e.v; case 't': return true; case 'nil': case 'nop': return null; case 'var': return V[e.v];
      case 'get': { const i = E(x), B = byte(e.v, i); return B ? B[i] : 0; }
      case 'call': return this.run(e.v, e.kids.map(E));
      case 'add': return w(E(x), E(y), (a, b) => a + b); case 'sub': return w(E(x), E(y), (a, b) => a - b); case 'mul': return w(E(x), E(y), (a, b) => Math.abs(a * b) > 2 ** 53 ? Math.imul(a, b) : a * b);
      case 'and': return E(x) & E(y); case 'or': return E(x) | E(y); case 'xor': return E(x) ^ E(y);
      case 'min': return Math.min(E(x), E(y)); case 'max': return Math.max(E(x), E(y));
      case 'quot': case 'rem': { const a = E(x), b = E(y); if (!b) { this.not('div'); return 0; } return e.op === 'rem' ? a % b + 0 : this.word(Math.trunc(a / b) + 0); }
      case 'shl': return w(E(x), E(y), (a, b) => a * 2 ** b); case 'shr': { const a = E(x), b = E(y); return Math.floor(a / 2 ** b); }
      case 'lt': { const a = E(x); return T(a < E(y)); } case 'gt': { const a = E(x); return T(a > E(y)); } case 'le': { const a = E(x); return T(a <= E(y)); }
      case 'ge': { const a = E(x); return T(a >= E(y)); } case 'eq': { const a = E(x); return T(a === E(y)); }
      case 'not': return T(!so(x)); case 'land': return T(e.kids.every(so)); case 'lor': return T(e.kids.some(so));
      case 'if': return so(x) ? E(y) : z ? E(z) : null;
      case 'do': return e.kids.reduce((_, q) => E(q), null);
      case 'while': while (so(x)) e.kids.slice(1).forEach(E); return null;
      case 'dotimes': { const n = E(x); this.fit(f.all[e.v], n); for (let i = 0; i < n; i++) { V[e.v] = this.fit(f.all[e.v], i); e.kids.slice(1).forEach(E); } return null; }
      case 'set': V[e.v] = this.fit(f.all[e.v], E(x)); return null;
      case 'put': { const i = E(x), v = E(y), B = byte(e.v, i); if (v < 0 || v > 255) this.not('byte'); if (B) B[i] = v; return null; }
      case 'fill': { const v = E(x), i = y ? E(y) : 0, n = z ? E(z) : e.v.n, B = this.b.get(e.v); if (v < 0 || v > 255) this.not('byte'); if (i < 0 || i + n > B.length) this.not('index'); else B.fill(v, i, i + n); return null; }
      case 'copy': { const i = E(x), j = E(y), n = E(z), B = this.b.get(e.v), C = this.b.get(e.w); if (i < 0 || j < 0 || i + n > B.length || j + n > C.length) this.not('index'); else B.set(C.slice(j, j + n), i); return null; }
      case 'peek': return this.mem[E(x) & 0xFFFF];
      case 'poke': { const a = E(x), v = E(y); if (v < 0 || v > 255) this.not('byte'); this.mem[a & 0xFFFF] = v; return null; }
      case 'fdseek': { const d = E(x), n = E(y); return files(this.files, 'seek', this.fd(d), n); }
      case 'fdread': case 'fdwrite': { const d = this.fd(E(x)), i = E(y), n = E(z), B = this.b.get(e.v); if (i < 0 || n < 0 || i + n > B.length) { this.not('index'); return 0; } return files(this.files, e.op.slice(2), d, B.subarray(i, i + n)); }
    }
    throw new Error('Meaning: ' + e.op);
  }
}
module.exports = { Code, Meaning };
