// ****************************************************************************
// model.js - Gold Digger's rules on the PC: the same tick, the same random numbers and the same state as the game's
// (gdrules.fs, gdsearch.fs, gdlevel.fs), word for word, so that a level can be played thousands of times a second
// (check.js, the level checker).  The Forth is the game: if the two differ, this file is wrong (the gdmodel test and
// prove.js compare them tick by tick in the emulator).
//   parse(text)        the levels of a levels file: [{ n, name, pace: [m, p], rows, line, notes }]
//   new Model(levels)  the rules; levels: parse's.  newGame(level, seed), tick(action), and the state:
//     A   the actors' records (12 cells each: PX PY ST FACE ANIM WAKE GOLD HOLE ACC ANS DIRTY O), actor 0 the miner
//     lv  the live tiles (kind * 16, 8 a hole, the gloomer there); V the game's variables (V[NOW], V[GOLDLEFT] ...)
//     save() a copy of it all (its bytes), load(copy) back to it
// Cells are 16 bits, as on the Hydra: everything is kept in Int16Arrays, and ticks are compared by their difference.
'use strict';

// An actor's record, by cell
const PX = 0, PY = 1, ST = 2, FACE = 3, ANIM = 4, WAKE = 5, GOLD = 6, HOLE = 7, ACC = 8, ANS = 9, DIRTY = 10, O = 11, REC = 12;
// The variables (V)
const SEED = 0, NOW = 1, SCORE = 2, LIVES = 3, LEVEL = 4, GOLDLEFT = 5, MODE = 6, MTIMER = 7, NPUR = 8, MPACE = 9, PPACE = 10,
  SBUD = 11, MO = 12, DIGO = 13, DIGT = 14, MACC = 15, SAFE = 16, GX = 17, GY = 18, RX = 19, RY = 20, RF = 21, WHO = 22, GO = 23,
  HNEXT = 24, RESCHED = 25, NV = 26;
const HOLE_OPEN = 420, HOLE_FILL = 12, TRAP_TIME = 150, GONE_TIME = 120;
const KF = [0, 65, 1, 2, 4, 0, 0, 1, 0];                 // (a kind's flag byte: kf)
const KINDS = { '#': 1, '=': 2, 'H': 3, '-': 4, '$': 5, '^': 6, '~': 8 };
const SDN = [1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1], SUP = [1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0];
const i16 = n => (n << 16) >> 16;

// ---- The levels' file, read as read-level reads it
function parse(text) {
  const levels = [];
  let cur = null, notes = [];
  text.replace(/\r/g, '').split('\n').forEach((raw, i) => {
    const l = raw.slice(0, 80);
    if (l.startsWith('level ')) {
      const k = l.slice(6).match(/^ *(\d*) *(.*)$/);
      levels.push(cur = { n: levels.length + 1, num: +k[1], name: k[2].slice(0, 31), pace: [12, 6], rows: [], line: i + 1, extra: [], notes });
      notes = [];
      return;
    }
    if (!l || l[0] === ';') { if (l) notes.push(l); return; }
    if (!cur) return;
    if (cur.rows.length === 16) { cur.extra.push(l); return; }
    if (l.startsWith('pace')) { const k = l.slice(4).match(/^ *(\d*) *(\d*)/); cur.pace = [+k[1], +k[2]]; return; }
    cur.rows.push(l);
  });
  return levels;
}

// ---- The flags and the search's tables, from a level's kinds: before and after the escape ladders are shown (they
// change at no other time), each { fl, vt (F NX / T PX), ht }
class Maps {
  constructor(lv) {
    this.kind = Uint8Array.from(lv, b => b >> 4);
    this.fl = new Uint8Array(960); this.vt = new Uint8Array(960); this.ht = new Uint8Array(960); this.esc = new Uint8Array(30);
    for (let i = 0; i < 960; i++) this.fl[i] = KF[this.kind[i]];
    for (let i = 0; i < 960; i++) this.walk(i);
    for (let i = 0; i < 960; i++) this.exits(i);
    for (let x = 0; x < 28; x++) this.vcol(x);
    for (let y = 0; y < 16; y++) this.hrow(y);
  }
  walk(o) {
    const fl = this.fl; let f = fl[o] & 71;
    if (!(f & 1)) { if (!(fl[o + 1] & 1)) f |= 128; if (f & 6 || fl[o + 1] & 3) f |= 8; }
    fl[o] = f;
  }
  exits(o) {
    const fl = this.fl; let f = fl[o] & 207;
    if (f & 8) { if (fl[o - 32] & 8) f |= 16; if (fl[o + 32] & 8) f |= 32; }
    fl[o] = f;
  }
  // The escape ladders shown: reveal's refix and retile for each, then retable
  shown() {
    const m = Object.create(Maps.prototype);
    for (const k of ['kind', 'fl', 'vt', 'ht', 'esc']) m[k] = this[k].slice();
    const cd = new Uint8Array(28), rd = new Uint8Array(16);
    const mark = (i, n, a) => { if (i >= 0 && i < n) a[i] = 1; };
    for (let o = 32; o < 928; o++) if (m.kind[o] === 6) {
      m.kind[o] = 3; m.fl[o] = KF[3];
      m.walk(o - 1); m.walk(o);
      for (const d of [-33, 31, -1, -32, 0, 32]) m.exits(o + d);
      const y = o & 31, x = (o >> 5) - 1;
      for (const d of [-1, 0, 1]) mark(x + d, 28, cd);
      mark(y - 1, 16, rd); mark(y, 16, rd);
    }
    for (let x = 0; x < 28; x++) if (cd[x]) m.vcol(x);
    for (let y = 0; y < 16; y++) if (rd[y]) m.hrow(y);
    return m;
  }
  vcol(x) {
    const { fl, vt, esc, kind } = this;
    let b = (x + 1) * 32 + 15, f = 240, n = 240, r = 240;
    for (let i = 0; i < 16; i++, b--, r -= 16) {
      if (kind[b] === 6) { const c = b >> 5; esc[c - 1] = esc[c] = esc[c + 1] = 1; }
      if (fl[b + 1] & 1) f = r;
      if (fl[b] & 48) n = r;
      vt[b] = f; vt[b + 16] = n;
    }
    b++; f = 0; n = 0;
    for (let i = 0; i < 16; i++, b++) {
      const a = fl[b - 1];
      f = a & 1 ? i : a & 2 ? f : i - 1;
      if (fl[b] & 48) n = i;
      vt[b] += f; vt[b + 16] += n;
    }
  }
  same(a, b, hy) {      // (sb a, sa b: same?'s order)
    const { fl, vt } = this, sb = a, sa = b;
    const exits = (i1, i0) => { for (let i = i0; i < i1; i++) if (((fl[sa + i] & 48) === 0) !== ((fl[sb + i] & 48) === 0)) return false; return true; };
    if ((fl[sa] ^ fl[sb]) & 130) return false;
    const x = vt[sa] ^ vt[sb];
    if (fl[sa] & 128) { if (x & 240) return false; if (!exits((vt[sa] >> 4) - hy + 1, 1)) return false; }
    if (fl[sa] & 2) { if (x & 15) return false; return exits(0, (vt[sa] & 15) - hy); }
    return true;
  }
  hrow(y) {
    const { fl, ht, esc } = this, hw = new Uint8Array(30), at = c => c * 32 + y;
    const what = f => f & 1 ? 160 : f & 8 ? (f & 130 ? 64 : 0) : 192;
    hw[0] = hw[29] = 160;
    for (let c = 1; c < 29; c++) hw[c] = what(fl[at(c)]);
    const pass = (p, c) => (hw[c] & 64) && hw[p] === 64 && !(esc[c] | esc[p]);
    let p = 0;
    for (let c = 1; c < 29; c++) {
      if (pass(p, c) && this.same(at(c), at(p), y)) p -= ht[at(p)] & 31;
      ht[at(c)] = (c - p) | hw[p];
      if (hw[c]) p = c;
    }
    p = 29;
    for (let c = 28; c > 0; c--) {
      if (pass(p, c) && this.same(at(c), at(p), y)) p += ht[at(p) + 16] & 31;
      ht[at(c) + 16] = (p - c) | hw[p];
      if (hw[c]) p = c;
    }
  }
}

// ---- The rules
const NHOLE = 16, BYTES = 960 + 2 * (NV + 7 * REC + REC + 3 * NHOLE + 7);
class Model {
  constructor(levels) {
    this.levels = levels;
    this.starts = new Map();       // (a level's maps and start, made once)
    this.buf = new ArrayBuffer(BYTES);
    this.all = new Uint8Array(this.buf);
    let at = 0;
    const cells = n => { const a = new Int16Array(this.buf, at, n); at += 2 * n; return a; };
    this.V = cells(NV); this.A = cells(7 * REC); this.C = cells(REC);
    this.holeO = cells(NHOLE); this.holeT = cells(NHOLE); this.holeS = cells(NHOLE); this.due = cells(7);
    this.lv = new Uint8Array(this.buf, at, 960);
    this.maps = null; this.start = null;
    this.pk = new Uint8Array(16); this.pnx = new Uint8Array(16);
    this.sfx = 0;                  // (the sounds started since it was last cleared, and the gold the miner took: for a log's reader)
  }
  save() { const c = this.all.slice(); c.start = this.start; c.maps = this.maps; return c; }
  load(c) { this.all.set(c); if (this.start !== c.start) this.setStart(c.start); this.maps = c.maps; }

  // rnd: the game's numbers
  rnd() { const V = this.V; V[SEED] = Math.imul(V[SEED], 31421) + 6927; return V[SEED] & 0xFFFF; }
  rndN(n) { return (this.rnd() >> 8) % n; }

  // ---- A level's start
  setStart(s) {
    this.start = s; this.maps = s.before;
    for (let i = 0; i < 16; i++) { this.pk[i] = s.pk[i]; this.pnx[i] = s.pnx[i]; }
  }
  makeStart(level) {
    const L = this.levels[level - 1], lv = new Uint8Array(960).fill(112), miner = [0, 0], g = [];
    for (let x = 0; x < 28; x++) for (let y = 0; y < 16; y++) lv[(x + 1) * 32 + y] = 0;
    L.rows.forEach((r, y) => { for (let x = 0; x < Math.min(28, r.length); x++) {
      const c = r[x], o = (x + 1) * 32 + y;
      if (c === 'M') { miner[0] = x; miner[1] = y; } else if (c === 'G') { if (g.length < 6) g.push([x, y]); } else lv[o] = (KINDS[c] || 0) << 4;
    } });
    const before = new Maps(lv), pk = [], pnx = [], p = Math.min(16, Math.max(1, L.pace[1]));
    for (let i = 0; i < 16; i++) { let n = 0, s = i; do { n++; s += p; } while (s <= 15); pk.push(n); pnx.push(s - 16); }
    let gold = 0; for (const b of lv) if (b >> 4 === 5) gold++;
    return { level, L, lv, miner, g, before, after: before.shown(), pk, pnx, gold };
  }
  loadLevel(n) {
    if (!this.starts.has(n)) this.starts.set(n, this.makeStart(n));
    const s = this.starts.get(n), { V, A } = this;
    this.setStart(s);
    this.lv.set(s.lv);
    A.fill(0); for (let i = 1; i < 7; i++) A[i * REC + ST] = 6;
    A[PX] = 16 * s.miner[0]; A[PY] = 16 * s.miner[1];
    V[MPACE] = s.L.pace[0]; V[PPACE] = s.L.pace[1]; V[RESCHED] = -1;
    V[GOLDLEFT] = s.gold; V[NPUR] = s.g.length;
    this.holeO.fill(0); V[DIGO] = 0; this.hnext(); V[MODE] = 5; V[MTIMER] = 60; V[SBUD] = 0;
    s.g.forEach(([x, y], k) => {
      const i = k + 1, r = i * REC;
      for (let j = PX; j <= O; j++) A[r + j] = 0;
      A[r + PX] = 16 * x; A[r + PY] = 16 * y; A[r + DIRTY] = -1; A[r + ACC] = Math.floor(k * 16 / s.g.length);
      V[WHO] = i; A[r + O] = (x + 1) * 32 + y; this.occupy(A[r + O]);
    });
    V[GX] = V[RX] = s.miner[0]; V[GY] = V[RY] = s.miner[1]; V[GO] = V[MO] = (s.miner[0] + 1) * 32 + s.miner[1]; V[RF] = 0; V[WHO] = 0;
  }
  newGame(level, seed) {   // (gd-replay's start: new-game, then the seed set)
    const V = this.V; V[NOW] = 0; V[LEVEL] = level; V[LIVES] = 5; V[SCORE] = 0; V[MACC] = 0; this.sfx = 0;
    this.loadLevel(level); V[SEED] = seed;
  }

  // ---- Tiles
  kind(o) { return this.lv[o] >> 4; }
  setKind(k, o) { this.lv[o] = (this.lv[o] & 15) | k << 4; }
  occupy(o) { this.lv[o] = (this.lv[o] & 248) | this.V[WHO]; }
  vacate(o) {
    const { lv, A } = this, who = this.V[WHO];
    lv[o] &= 248;
    for (let i = 1, r = REC; i < 7; i++, r += REC) if (A[r + O] === o && i !== who && A[r + ST] >= 0 && A[r + ST] < 5) lv[o] = (lv[o] & 248) | i;
  }
  marks(y) {
    const A = this.A;
    for (let r = REC; r < 7 * REC; r += REC) if (y < 0 || (A[r + O] & 31) === y) A[r + DIRTY] = -1;
  }
  wall(o) { return (this.maps.fl[o] & 1) !== 0 && !(this.lv[o] & 8); }
  tileAt() {
    const V = this.V, C = this.C;
    V[GX] = (C[PX] + 8) >> 4; V[GY] = (C[PY] + 8) >> 4; V[GO] = (V[GX] + 1) * 32 + V[GY];
  }
  blocked(o) {
    if (this.maps.fl[o] & 1 && !(this.lv[o] & 8)) return true;
    const who = this.V[WHO];
    if (who) { const n = this.lv[o] & 7; return n !== 0 && n !== who; }
    return false;
  }
  floor(o) {
    const f = this.maps.fl[o];
    return (f & 1 && !(this.lv[o] & 8)) || (f & 2) !== 0 || (this.lv[o] & 7) !== 0;
  }
  stand() { const o = this.V[GO]; return (this.maps.fl[o] & 6) !== 0 || this.floor(o + 1); }
  get(n) { const { A, C } = this, r = n * REC; this.V[WHO] = n; for (let j = 0; j < REC; j++) C[j] = A[r + j]; }
  put() { const { A, C } = this, r = this.V[WHO] * REC; for (let j = 0; j < REC; j++) A[r + j] = C[j]; }

  // ---- Moving
  pullX() { const C = this.C, n = C[PX] & 15; if (n) C[PX] += n < 8 ? -1 : 1; }
  pullY() { const C = this.C, n = C[PY] & 15; if (n) C[PY] += n < 8 ? -1 : 1; }
  hstep(d) {
    const C = this.C;
    C[FACE] = d < 0 ? 1 : 0;
    if (C[PY] & 15) return this.pullY();
    if (!(C[PX] & 15) && this.blocked(this.V[GO] + (d < 0 ? -32 : 32))) return undefined;
    C[PX] += d; C[ANIM]++; return undefined;
  }
  ustep() {
    const C = this.C, o = this.V[GO];
    if (C[PX] & 15) return this.pullX();
    if (!(C[PY] & 15)) { if (!(this.maps.fl[o] & 2)) return undefined; if (this.blocked(o - 1)) return undefined; }
    C[PY]--; C[ANIM]++; C[FACE] |= 2; return undefined;
  }
  dstep() {
    const C = this.C, o = this.V[GO], fl = this.maps.fl;
    if (C[PX] & 15) return this.pullX();
    if (!(C[PY] & 15)) {
      if (this.blocked(o + 1)) return undefined;
      if (!((fl[o] | fl[o + 1]) & 2)) { C[ST] = 1; if (!this.V[WHO]) this.sfx |= 4; }
    }
    C[PY]++; C[ANIM]++; C[FACE] |= 2; return undefined;
  }
  land() { this.C[ST] = 0; if (!this.V[WHO]) this.sfx |= 8; }

  // ---- The gold, caught, the way out
  caught() { const V = this.V; if (V[MODE] === 0 && !V[SAFE]) { V[MODE] = 1; V[MTIMER] = 90; this.sfx |= 64; } }
  found() { const V = this.V; V[GOLDLEFT] = Math.max(0, V[GOLDLEFT] - 1); if (!V[GOLDLEFT]) this.reveal(); }
  reveal() {
    this.sfx |= 32;
    for (let o = 32; o < 928; o++) if (this.lv[o] >> 4 === 6) this.setKind(3, o);
    this.maps = this.start.after;
    for (let i = 1; i < 7; i++) this.A[i * REC + DIRTY] = -1;
  }

  // ---- The gloomers
  trapped() {
    const { V, C } = this, o = V[GO];
    C[ST] = 3; C[WAKE] = V[NOW] + TRAP_TIME; C[HOLE] = o; this.pullX(); this.pullY(); V[SCORE] += 5; this.sfx |= 16;
    if (C[GOLD] > 0) { if (this.kind(o - 1) === 0 && !this.wall(o - 1)) this.setKind(5, o - 1); else this.found(); }
    C[GOLD] = 0;
  }
  trap() { if (!(this.lv[this.V[GO]] & 8)) return false; if (this.C[PX] & 15) this.pullX(); else this.trapped(); return true; }
  pgold() {
    const { V, C } = this, o = V[GO];
    if ((C[PX] | C[PY]) & 15) return;
    if (C[GOLD] < 0) { C[GOLD]++; return; }
    if (C[GOLD] === 0) { if (this.kind(o) === 5) { this.setKind(0, o); C[GOLD] = 20 + this.rndN(40); } return; }
    if (C[GOLD] > 1) { C[GOLD]--; return; }
    if (this.kind(o) === 0 && !(this.maps.fl[o] & 6) && this.floor(o + 1)) { this.setKind(5, o); C[GOLD] = -20; }
  }
  pmoved() {
    const { V, C } = this;
    this.tileAt();
    if (V[GO] !== C[O]) { this.vacate(C[O]); this.occupy(V[GO]); C[O] = V[GO]; C[DIRTY] = -1; }
    if (C[ST] === 0) this.pgold();
    if (V[GO] === V[MO]) this.caught();
  }
  decide() {
    const { V, C } = this;
    if (!C[DIRTY] || !V[SBUD]) return C[ANS];
    V[SBUD] = 0; C[DIRTY] = 0; this.tileAt();
    return C[ANS] = this.search();
  }
  pmove() {
    const { V, C } = this;
    V[GO] = C[O];
    if (C[ST] === 1) {
      this.pullX();
      if (!(C[PY] & 15)) { if (this.trap()) return this.pmoved(); if (this.stand()) { this.land(); return this.pmoved(); } }
      C[PY]++; return this.pmoved();
    }
    if (C[ST] === 4) { this.climbOut(); return this.pmoved(); }
    if (!(C[PY] & 15)) { if (this.trap()) return this.pmoved(); if (!this.stand()) { C[ST] = 1; C[PY]++; return this.pmoved(); } }
    switch (this.decide()) {
      case 1: this.hstep(-1); break;
      case 2: this.hstep(1); break;
      case 3: this.ustep(); break;
      case 4: this.dstep(); break;
      case 6: { const d = this.A[PX] - C[PX]; if (d) this.hstep(d < 0 ? -1 : 1); break; }
    }
    return this.pmoved();
  }
  climbOut() {
    const { V, C } = this;
    this.tileAt();
    const o = V[GO];
    if (o === C[HOLE]) {
      this.pullX();
      if (!(C[PY] & 15) && this.blocked(o - 1)) return;
      C[PY]--; C[ANIM]++; return;
    }
    if (C[PY] & 15) { C[PY]--; C[ANIM]++; return; }
    if (V[GX] === (C[HOLE] >> 5) - 1) {
      let d = V[RX] < V[GX] ? -1 : 1;
      if (this.blocked(o + (d < 0 ? -32 : 32))) d = -d;
      this.hstep(d); return;
    }
    if (C[PX] & 15) { this.hstep(C[FACE] & 1 ? -1 : 1); return; }
    C[ST] = 0;
  }
  respawn() {
    const { V, C } = this, c = this.rndN(28);
    for (let j = 0; j < 4; j++) for (let i = 0; i < 28; i++) {
      const o = ((c + i) % 28 + 1) * 32 + j;
      if (this.wall(o) || this.maps.fl[o] & 6 || this.lv[o] || o === V[MO]) continue;
      C[PX] = ((o >> 5) - 1) * 16; C[PY] = (o & 31) * 16; C[ST] = 1; C[GOLD] = 0; C[DIRTY] = -1; C[O] = o; this.occupy(o);
      return;
    }
    C[WAKE] = V[NOW] + 60;
  }
  resched(n) {
    const A = this.A, r = n * REC, s = A[r + ST];
    this.due[n] = s === 3 || s === 5 ? A[r + WAKE] + 1 : this.pk[A[r + ACC]] + this.V[NOW];
  }
  pstands(o) { return !(this.lv[o] & 8) && ((this.maps.fl[o] & 6) !== 0 || this.floor(o + 1)); }
  pfast(r) {
    const { A, V } = this, s = A[r + ST], px = A[r + PX] & 15, py = A[r + PY] & 15;
    if (s) { if (s !== 1 || px || SDN[py]) return false; A[r + PY]++; return true; }
    if (A[r + DIRTY] && V[SBUD]) return false;
    const ans = A[r + ANS];
    if (ans < 3) {
      if (!ans || py || (ans === 1 ? SUP : SDN)[px] || !this.pstands(A[r + O])) return false;
      A[r + FACE] = ans === 1 ? 1 : 0; A[r + PX] += ans === 1 ? -1 : 1; A[r + ANIM]++; return true;
    }
    if (ans > 4 || px || (ans === 3 ? SUP : SDN)[py]) return false;
    A[r + PY] += ans === 3 ? -1 : 1; A[r + FACE] |= 2; A[r + ANIM]++; return true;
  }
  pstep(n) {
    const A = this.A, r = n * REC, s = A[r + ST];
    if (s === 3 || s === 5) { this.get(n); if (s === 3) this.C[ST] = 4; else this.respawn(); this.put(); return; }
    A[r + ACC] = this.pnx[A[r + ACC]];
    if (this.pfast(r)) return;
    this.get(n); this.pmove(); this.put();
  }
  pursuers() {
    const V = this.V, n = V[NPUR];
    if (V[RESCHED]) { for (let i = 1; i <= n; i++) { this.resched(i); this.due[i]--; } V[RESCHED] = 0; }
    for (let i = 1; i <= n; i++) if (this.due[i] === V[NOW]) { this.pstep(i); this.resched(i); }
  }

  // ---- The gloomers' search (gdsearch.fs): the moving one's tile gx gy, the miner's rx ry rf -> 0-4, 6
  search() {
    const V = this.V, { fl, vt, ht } = this.maps, gx = V[GX], gy = V[GY], rx = V[RX], ry = V[RY], a0 = (gx + 1) * 32 + gy;
    if (gy === ry && !V[RF]) {
      if (gx === rx) return 6;
      const left = rx < gx, rm = (rx + 1) * 32 + gy;
      for (let n = Math.abs(rx - gx); ;) {
        const s = left ? ht[n * 32 + rm] : ht[rm - n * 32 + 16];
        n -= s & 31;
        if (n < 0) return left ? 1 : 2;
        if (s & 128) break;
        if (n === 0) return left ? 1 : 2;
      }
    }
    const dk = Math.max(ry, gy + 1) - gy + 16, du = Math.min(ry, gy - 1) - gy + 16;
    let best = 32767, bcol = 0, bdir = 0, plim = 29;
    const rate = r => { const d = r - ry; return d < 0 ? 1024 - 32 * d : d ? 2048 + 32 * d : 0; };
    const cand = (qa, qd) => {
      if (fl[qa] & 128) {
        const v = rate((Math.min(vt[qa], vt[qa + dk]) & 240) >> 4) + qd;
        if (v < best) { bdir = 4; best = v; plim = v < 1024 ? qd : 99; bcol = qa; }
      }
      if (fl[qa] & 2) {
        const t = vt[qa] & 15;
        if (t === gy) return;
        const v = rate(Math.max(t, vt[qa + du] & 15)) + qd;
        if (v < best) { bdir = 3; best = v; plim = v < 1024 ? qd : 99; bcol = qa; }
      }
    };
    cand(a0, 0);
    for (const side of [-32, 32]) {
      let qa = a0, qd = 0;
      for (;;) {
        const s = ht[side < 0 ? qa : qa + 16], n = s & 31;
        qd += n; qa += n * side;
        if (s & 64) { if (qd >= plim) break; cand(qa, qd); if (qd === plim) break; }
        if (s & 160) break;
      }
    }
    if (best === 32767) return 0;
    return bcol === a0 ? bdir : bcol < a0 ? 1 : 2;
  }

  // ---- The miner
  mmoved() {
    const { V, C } = this;
    this.tileAt();
    const f = C[ST] === 1 ? -1 : 0, o = V[GO];
    if (V[GY] !== V[RY]) this.marks(-1); else if (o !== V[MO] || f !== V[RF]) this.marks(V[GY]);
    V[RF] = f; V[RX] = V[GX]; V[RY] = V[GY]; V[MO] = o;
    if (this.kind(o) === 5 && ((C[PX] + 4) & 15) < 9 && ((C[PY] + 4) & 15) < 9) { this.setKind(0, o); V[SCORE] += 10; this.sfx |= 2; this.found(); }
    if (this.lv[o] & 7) this.caught();
    if (!V[GOLDLEFT] && !V[GY] && !(C[PY] & 15) && !V[MODE]) { V[MODE] = 2; V[MTIMER] = 120; V[SCORE] += 100; this.sfx |= 128; }
  }
  holeFree() { for (let i = 0; i < NHOLE; i++) if (!this.holeO[i]) return i; return -1; }
  dig(d) {
    const { V, C, lv } = this, fl = this.maps.fl;
    if (C[PY] & 15) return this.pullY();
    if (C[PX] & 15) return this.pullX();
    C[FACE] = d < 0 ? 1 : 0;
    const o = V[GO] + (d < 0 ? -32 : 32);
    if (fl[o] & 7 || lv[o] & 247 || !(fl[o + 1] & 64) || lv[o + 1] & 15 || this.holeFree() < 0) return undefined;
    V[DIGO] = o + 1; V[DIGT] = 0; C[ST] = 2; this.sfx |= 1; return undefined;
  }
  digStep() {
    const { V, C, lv } = this, o = V[DIGO];
    V[DIGT]++;
    if ((lv[o - 1] | lv[o]) & 7) { V[DIGO] = 0; C[ST] = 0; return; }
    if (V[DIGT] < 16) return;
    const i = this.holeFree();
    lv[o] |= 8; this.holeO[i] = o; this.holeT[i] = V[NOW] + HOLE_OPEN; this.holeS[i] = 0; this.hnext();
    V[DIGO] = 0; C[ST] = 0;
  }
  mmove(act) {
    const { V, C } = this;
    this.get(0); V[GO] = V[MO]; V[GX] = V[RX]; V[GY] = V[RY];
    if (C[ST] === 2) { this.digStep(); return this.put(); }
    if (C[ST] === 1) {
      this.pullX();
      if (!(C[PY] & 15) && this.stand()) this.land();
      if (C[ST]) C[PY]++;
      this.mmoved(); return this.put();
    }
    if (!(C[PY] & 15) && !this.stand()) { C[ST] = 1; this.sfx |= 4; C[PY]++; this.mmoved(); return this.put(); }
    switch (act) {
      case 1: this.hstep(-1); break;
      case 2: this.hstep(1); break;
      case 3: this.ustep(); break;
      case 4: this.dstep(); break;
      case 5: this.dig(-1); break;
      case 6: this.dig(1); break;
    }
    this.mmoved(); return this.put();
  }

  // ---- The holes
  hnext() {
    const now = this.V[NOW]; let c = i16(now + 30000);
    for (let i = 0; i < NHOLE; i++) if (this.holeO[i] && i16(c - this.holeT[i]) >= 0) c = this.holeT[i];
    this.V[HNEXT] = c;
  }
  bury(o) {
    const { V, A, C } = this;
    for (let i = 1; i < 7; i++) if (A[i * REC + ST] < 5 && A[i * REC + O] === o) {
      this.get(i); C[ST] = 5; C[WAKE] = V[NOW] + GONE_TIME; this.vacate(C[O]); C[O] = 0; V[SCORE] += 10; this.sfx |= 16; this.put(); this.resched(i);
    }
  }
  holes() {
    const { V, holeO, holeT, holeS } = this;
    for (let i = 0; i < NHOLE; i++) {
      const o = holeO[i];
      if (!o || i16(holeT[i] - V[NOW]) > 0) continue;
      if (holeS[i] < 3) { holeS[i]++; holeT[i] += HOLE_FILL; continue; }
      this.lv[o] &= 247;
      if (o === V[MO]) this.caught();
      this.bury(o); holeO[i] = 0;
    }
    this.hnext();
  }

  // ---- The tick
  modeOver() {
    const V = this.V;
    if (V[MODE] === 1) { if (--V[LIVES] === 0) V[MODE] = 3; else this.loadLevel(V[LEVEL]); }
    else if (V[MODE] === 2) { V[LIVES]++; if (V[LEVEL] + 1 > this.levels.length) V[MODE] = 4; else { V[LEVEL]++; this.loadLevel(V[LEVEL]); } }
    else if (V[MODE] === 5) V[MODE] = 0;
  }
  tick(act) {
    const V = this.V;
    V[NOW]++;
    if (V[MODE]) {
      if (V[MODE] === 3 || V[MODE] === 4) return;
      if (!--V[MTIMER]) this.modeOver();
      return;
    }
    if (act === 7) { this.caught(); return; }
    V[SBUD] = 1;
    const s = V[MACC] + V[MPACE];
    if (s > 15) { V[MACC] = s - 16; this.mmove(act); } else V[MACC] = s;
    if (!V[MODE]) this.pursuers();
    if (i16(V[NOW] - V[HNEXT]) >= 0) this.holes();
  }
  run(n, act) { for (let i = 0; i < n; i++) this.tick(act); }

  // The state as .gd prints it
  line() {
    const { V, A } = this, a = i => A[i * REC + PX] + ',' + A[i * REC + PY] + ',' + A[i * REC + ST];
    let p = ''; for (let i = 1; i <= V[NPUR]; i++) p += a(i) + ' ';
    return 'T=' + V[NOW] + ' L=' + V[LEVEL] + ' M=' + a(0) + ' P=' + p + 'G=' + V[GOLDLEFT] + ' S=' + V[SCORE] + ' V=' + V[LIVES] + ' X=' + V[MODE];
  }
}

module.exports = { parse, Maps, Model, i16, KINDS,
  PX, PY, ST, FACE, ANIM, WAKE, GOLD, HOLE, ACC, ANS, DIRTY, O, REC,
  SEED, NOW, SCORE, LIVES, LEVEL, GOLDLEFT, MODE, MTIMER, NPUR, MPACE, PPACE, MO, DIGO, DIGT, MACC, SAFE, RX, RY, RF, HNEXT, GX, GY, GO };
