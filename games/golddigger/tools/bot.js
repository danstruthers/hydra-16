// ****************************************************************************
// bot.js - a player for Gold Digger's levels, on the PC's model of the rules (model.js): it plans a way to all the gold
// and out, then plays it with a person's hands (check.js says if a level can be won, and how fairly).
//
// A move is what a player means by a key: run to the next tile, climb one, drop, dig left or right, wait a little.  A
// key is held till the move is done, so none is held for less than WAIT (8) ticks.  Two things stand for hands that
// aren't perfect:
//   - in a plan, every change of key must also be safe if it comes LATE (6) ticks late (the last key still held), with a
//     way left to go on living: no plan depends on a frame;
//   - with hands given, as the plan is played every change of key does come late, by 0 to LATE ticks at random; when what
//     the gloomers do then spoils the plan, the bot thinks again from where it is.  It has one life: caught once, the
//     try is lost.
// It sees ahead better than a person (the model tells it where the gloomers will be, the random numbers too), so a level
// it loses is too hard or impossible, and one it wins is winnable: how hard it is for a person is still for people.
'use strict';
const M = require('./model.js');
const { PX, PY, ST, O, REC, NOW, MODE, GOLDLEFT, MO, LEVEL, NPUR } = M;

const LATE = 6, WAIT = 8;
const NAMES = ['wait', 'left', 'right', 'up', 'down', 'dig left', 'dig right'];

// ---- How far the gold is: for each tile, the ticks to a target tile over the level as it stands (running, climbing,
// falling, digging down; no gloomers), found once a target.  Only a guide: the plans are played on the model.
class Ways {
  constructor(maps, mpace) {
    this.to = new Map();
    const fl = maps.fl, t = 256 / mpace, rev = this.rev = Array.from({ length: 960 }, () => []);
    const add = (a, b, c) => rev[b].push([a, c]);
    for (let x = 0; x < 28; x++) for (let y = 0; y < 16; y++) {
      const o = (x + 1) * 32 + y, f = fl[o];
      if (f & 1) {       // (earth, once dug: on down through what's under it)
        if (f & 64) { if (!(fl[o + 1] & 1)) add(o, o + 1, t); }
        continue;
      }
      if (!(f & 8)) { add(o, o + 1, t); continue; }
      for (const d of [-32, 32]) {
        const s = o + d;
        if (fl[s] & 1) continue;
        add(o, s, t);
        if (!(fl[s] & 7) && fl[s + 1] & 64) add(o, s + 1, 24 + 2 * t);
      }
      if (f & 2 && !(fl[o - 1] & 1)) add(o, o - 1, t);
      if (!(fl[o + 1] & 1)) add(o, o + 1, t);
    }
  }
  // The ticks from every tile to the targets (a list: the nearest of them)
  from(key, targets) {
    let d = this.to.get(key);
    if (d) return d;
    d = new Float64Array(960).fill(1e6);
    const q = targets.map(o => { d[o] = 0; return [0, o]; });
    while (q.length) {
      let k = 0; for (let i = 1; i < q.length; i++) if (q[i][0] < q[k][0]) k = i;
      const [c, o] = q[k]; q[k] = q[q.length - 1]; q.pop();
      if (c > d[o]) continue;
      for (const [p, w] of this.rev[o]) if (c + w < d[p]) { d[p] = c + w; q.push([c + w, p]); }
    }
    this.to.set(key, d);
    return d;
  }
  gold(o) { return this.from(o, [o]); }
  top() { return this.from(-1, Array.from({ length: 28 }, (_, x) => (x + 1) * 32)); }
}

class Heap {
  constructor() { this.a = []; }
  get size() { return this.a.length; }
  push(n) { const a = this.a; let i = a.length; a.push(n); while (i) { const p = (i - 1) >> 1; if (a[p].f <= n.f) break; a[i] = a[p]; i = p; } a[i] = n; }
  pop() {
    const a = this.a, top = a[0], n = a.pop();
    if (a.length) { let i = 0; for (;;) { let c = 2 * i + 1; if (c >= a.length) break; if (c + 1 < a.length && a[c + 1].f < a[c].f) c++; if (a[c].f >= n.f) break; a[i] = a[c]; i = c; } a[i] = n; }
    return top;
  }
}

class Bot {
  // levels: parse's; opt: { nodes (a stage's search at most), width (the
  // states kept at each gold), outs (the ends a stage looks for), late, strict (no plan that needs quicker hands) }
  constructor(levels, opt = {}) {
    this.m = new M.Model(levels);
    this.opt = Object.assign({ nodes: 1500, width: 4, late: LATE, outs: 3 }, opt);
    this.ways = new Map(); this.late = this.opt.late;
  }
  way() { const m = this.m; let w = this.ways.get(m.maps); if (!w) this.ways.set(m.maps, w = new Ways(m.maps, m.start.L.pace[0])); return w; }

  // ---- A move: { act, to } (to: the tile it ends on, for a run or a climb).  do1 plays it on the model; log, if given,
  // gets its ticks' actions.  True: done; false: caught, or it came to nothing.
  tick(act, log) { this.m.tick(act); if (log) { const n = log.length; if (n && log[n - 1] === act && log[n - 2] < 255) log[n - 2]++; else log.push(1, act); } }
  fall(log) { const { m } = this; while (m.A[ST] === 1 && !m.V[MODE]) this.tick(0, log); }
  do1(mv, log) {
    const { m } = this, { A, V } = m;
    if (mv.act === 0) { for (let i = 0; i < WAIT && !V[MODE]; i++) this.tick(0, log); this.fall(log); return V[MODE] === 0 || V[MODE] === 2; }
    if (mv.act > 4) {
      let n = 0;
      while (A[ST] !== 2 && !V[MODE] && n < 20) { this.tick(mv.act, log); n++; }
      if (A[ST] !== 2) return false;
      while (n < WAIT && !V[MODE]) { this.tick(mv.act, log); n++; }
      while (A[ST] === 2 && !V[MODE]) this.tick(0, log);
      return V[MODE] === 0;
    }
    for (let i = 0; i < 48; i++) {
      this.tick(mv.act, log);
      if (V[MODE]) return V[MODE] === 2;
      if (A[ST] === 1) { this.fall(log); return V[MODE] === 0 || V[MODE] === 2; }
      if (V[MO] === mv.to && !((A[PX] | A[PY]) & 15)) return true;
    }
    return false;
  }
  // The moves there are from here
  moves() {
    const { m } = this, { A, V, lv } = m, fl = m.maps.fl, o = V[MO], r = [];
    if (A[ST] === 1) return [{ act: 0, to: 0 }];
    for (const [act, d] of [[1, -32], [2, 32]]) if (!m.wall(o + d)) r.push({ act, to: o + d });
    if (fl[o] & 2 && !m.wall(o - 1)) r.push({ act: 3, to: o - 1 });
    if (!m.wall(o + 1)) r.push({ act: 4, to: o + 1 });
    for (const [act, d] of [[5, -32], [6, 32]]) { const s = o + d; if (!(fl[s] & 7) && !(lv[s] & 247) && fl[s + 1] & 64 && !(lv[s + 1] & 15)) r.push({ act, to: 0 }); }
    r.push({ act: 0, to: 0 });
    return r;
  }
  golds() { const { lv } = this.m, r = []; for (let o = 32; o < 928; o++) if (lv[o] >> 4 === 5) r.push(o); return r; }
  // A short name for how things stand (a place in a search already come to is not searched again)
  key() {
    const { m } = this, { A, V, holeO } = m;
    let h = V[MO] * 31 + V[GOLDLEFT];
    for (let i = 1; i <= V[NPUR]; i++) h = (Math.imul(h, 1000003) ^ (A[i * REC + O] * 8 + A[i * REC + ST])) | 0;
    for (let i = 0; i < 16; i++) if (holeO[i]) h = (Math.imul(h, 1000003) ^ holeO[i]) | 0;
    return h;
  }
  hkey() { let h = this.m.V[MO]; for (const o of this.m.holeO) if (o) h = (Math.imul(h, 1009) + o) | 0; return h; }

  // ---- A stage: from a state (save's) with the key last held, the ways to the next gold (or a carried one dropped, when
  // none lies on the ground; or the top, when there's none left): up to outs ends, each { s, moves, last }.  A search by
  // the ticks so far and the way still to go (weighted, so it goes for the gold before it looks around).  live: only to
  // stay alive that many ticks, away from the gloomers (nothing lies on the ground, or there's no way to it now).
  near() {
    const { m } = this, { A, V } = m, x = A[PX] >> 4, y = A[PY] >> 4;
    let n = 0;
    for (let i = 1, r = REC; i <= V[NPUR]; i++, r += REC) if (A[r + ST] < 3) { const d = Math.abs((A[r + PX] >> 4) - x) + 2 * Math.abs((A[r + PY] >> 4) - y); if (d < 7) n += 7 - d; }
    return n;
  }
  // A plan's move (a search's node) is sound if, its key pressed late, there's still a way to go on living a while (150
  // ticks), not only to the move's end
  sound(p) {
    if (p.ok !== undefined) return p.ok;
    const { m, late } = this, { V } = m, prev = p.up.last;
    p.ok = true;
    if (!late || p.mv.act === prev) return true;
    m.load(p.up.s);
    for (let i = 0; i < late && !V[MODE]; i++) m.tick(prev > 4 ? 0 : prev);
    if (!V[MODE]) { this.fall(); this.do1(p.mv); }
    if (V[MODE]) return p.ok = V[MODE] === 2;
    this.late = 0;
    p.ok = this.stage(m.save(), p.mv.act > 4 ? 0 : p.mv.act, 1, 120, 150).length > 0;
    this.late = late;
    return p.ok;
  }
  stage(s0, last0, outs = this.opt.outs, nodes = this.opt.nodes, live = 0) {
    const { m, late } = this, { V } = m;
    m.load(s0);
    const t0 = V[NOW], g0 = V[GOLDLEFT], gold0 = this.golds(), done = [], seen = new Set(), visits = new Map(), q = new Heap();
    const ends = new Set(), byTile = new Map();
    if (!live && g0 && !gold0.length) live = 400;
    const guide = () => {
      const w = this.way();
      if (!V[GOLDLEFT]) return w.top()[V[MO]];
      let b = 1e6; for (const g of this.golds()) { const d = w.gold(g)[V[MO]]; if (d < b) b = d; }
      if (b < 1e6) return b;
      // (no way the map shows: near it, or wait for a gloomer to drop what it has)
      for (const g of this.golds()) b = Math.min(b, 300 + 30 * (Math.abs((g >> 5) - (V[MO] >> 5)) + Math.abs((g & 31) - (V[MO] & 31))));
      return b < 1e6 ? b : 0;
    };
    q.push({ f: 0, s: s0, last: last0, up: null, mv: null });
    let n = 0;
    while (q.size && n < nodes) {
      const at = q.pop(); n++;
      let dead = false; for (let p = at; p.mv; p = p.up) if (p.ok === false) { dead = true; break; }
      if (dead) continue;
      m.load(at.s);
      for (const mv of this.moves()) {
        m.load(at.s);
        if (mv.act !== at.last && late) {
          for (let i = 0; i < late && !V[MODE]; i++) m.tick(at.last > 4 ? 0 : at.last);
          if (V[MODE] === 1) continue;
          if (!V[MODE]) { this.fall(); this.do1(mv); }
          if (V[MODE] === 1) continue;
          m.load(at.s);
        }
        if (!this.do1(mv)) continue;
        const k = this.key();
        if (seen.has(k)) continue;
        seen.add(k);
        const won = V[MODE] === 2, t = V[NOW] - t0, got = V[GOLDLEFT] < g0 || (!gold0.length && g0 && this.golds().length) || (live && t >= live);
        const node = { f: 0, s: null, last: mv.act > 4 ? 0 : mv.act, up: at, mv };
        if (won || got) {
          const e = won ? 'top' : this.golds().join() + ':' + V[MO];
          if (ends.has(e)) continue;
          node.s = m.save();
          for (let p = node; p.mv; p = p.up) if (!this.sound(p)) { dead = true; break; }
          if (dead) break;
          m.load(node.s);
          ends.add(e);
          const moves = []; for (let p = node; p.mv; p = p.up) moves.unshift(p.mv);
          done.push({ s: node.s, moves, last: node.last, t, won });
          if (won || done.length >= outs) return done;
          continue;
        }
        const hk = this.hkey(), v = (visits.get(hk) || 0) + 1, bt = (byTile.get(V[MO]) || 0) + 1;
        if (v > (live ? 40 : 12) || bt > (live ? 200 : 60)) continue;
        visits.set(hk, v); byTile.set(V[MO], bt);
        node.s = m.save();
        node.f = live ? 8 * this.near() + 6 * v - 0.5 * t : t + 1.6 * guide() + 4 * v;
        q.push(node);
      }
    }
    return done;
  }

  // ---- A whole plan: from a state to the level's end, stage by stage, the best few states kept at each (by the ticks so
  // far and the way round the gold still to get); stages: no further than that many.  -> { moves, ends } (ends: the moves' count at each stage's end), or null
  rest() {
    const { m } = this, { V } = m, w = this.way(), left = this.golds(), top = w.top();
    let at = V[MO], t = 0;
    while (left.length) {
      let k = 0, b = 2e6; left.forEach((g, i) => { const d = w.gold(g)[at]; if (d < b) { b = d; k = i; } });
      t += b >= 1e6 ? 1500 : b; at = left.splice(k, 1)[0];
    }
    return t + (top[at] < 1e6 ? top[at] : 300);
  }
  plan(s0, last, width, nodes, stages) {
    const { m } = this;
    let beam = [{ s: s0, last, moves: [], ends: [] }];
    for (let depth = 0; beam.length; depth++) {
      if (stages && depth === stages) {   // (its last stage only seen to be there, and that it isn't a trap)
        const b = beam.find(n => this.stage(n.s, n.last, 1, nodes, 500).length);
        if (!b) return null;
        b.moves.length = b.ends[depth - 2]; b.ends.length = depth - 1; return b;
      }
      const next = [];
      let outs = [];
      const from = live => { for (const b of beam) for (const e of this.stage(b.s, b.last, Math.min(this.opt.outs, width + 1), nodes, live)) outs.push([b, e]); };
      from(0); if (!outs.length) from(200);   // (no gold to be had from any: kept alive a while first)
      for (const [b, e] of outs) {
        const n = { s: e.s, last: e.last, moves: b.moves.concat(e.moves), ends: b.ends.concat(b.moves.length + e.moves.length) };
        if (e.won) return n;
        m.load(e.s); n.v = m.V[NOW] + this.rest() + 200 * m.V[GOLDLEFT] + 10 * this.near();
        next.push(n);
      }
      next.sort((a, b) => a.v - b.v);
      const seen = new Map();          // (two at most with the same gold left: the others something else)
      beam = next.filter(n => { m.load(n.s); const k = this.golds().join(), c = seen.get(k) || 0; seen.set(k, c + 1); return c < 2; }).slice(0, width);
    }
    return null;
  }
  // A plan found with little searching if that will do, else with more
  think(s, last, stages) {
    const { width, nodes } = this.opt;
    for (const [w, n] of [[1, 500], [width, nodes], [2 * width, 2 * nodes]]) {
      const p = this.plan(s, last, w, n, stages);
      if (p) return p;
    }
    if (!stages) return this.think(s, last, 5);
    if (this.opt.strict) return null;
    for (const l of [3, 0]) {      // (in a corner: a way out that must be quick)
      this.late = l;
      const p = this.plan(s, last, 2, 2000, 2);
      this.late = this.opt.late;
      if (p) { this.tight++; return p; }
    }
    for (const l of [LATE, 3, 0]) {   // (no gold to be thought of now: only away)
      this.late = l;
      const e = this.stage(s, last, 1, 1500, l ? 150 : 60)[0];
      this.late = this.opt.late;
      if (e) { this.fled++; return { moves: e.moves, ends: [e.moves.length] }; }
    }
    return null;
  }

  // ---- A level played: from its start, wait ticks after GO with no key, then to the next level's start (or the game won).
  // hands: the lateness's own random numbers (0: no lateness, the plan just as it is).  -> { won, log, plans, ticks, why }
  play(level, seed, wait, hands) {
    const { m } = this, { V, A } = m, log = [], late = this.opt.late; this.tight = this.fled = 0;
    let h = hands; const rnd = n => { h = (Math.imul(h, 1103515245) + 12345) >>> 0; return (h >>> 16) % n; };
    m.V[M.SAFE] = 0; m.newGame(level, seed);
    for (let i = 0; i < 60 + wait; i++) this.tick(0, log);
    const end = why => ({ won: !why, why, log, plans, ticks: V[NOW] });
    let plans = 0, last = 0;
    if (V[MODE]) return end('caught before the first move');
    for (;;) {
      const s = m.save(), p = this.think(s, last, plans ? 5 : 0); plans++;   // (the whole way once; then as far ahead as a player looks)
      if (!p) { m.load(s); return end('no way on found, ' + V[GOLDLEFT] + ' gold left'); }
      m.load(s);
      if (plans > 200) return end('200 plans made');
      let i = 0;
      for (; i < p.moves.length; i++) {
        const mv = p.moves[i];
        if (hands && mv.act !== last) { for (let n = rnd(late + 1); n && !V[MODE]; n--) this.tick(last, log); this.fall(log); }
        if (V[MODE] === 1) return end('caught, ' + V[GOLDLEFT] + ' gold left');
        const g = V[GOLDLEFT];
        const ok = V[MODE] === 2 || this.do1(mv, log);
        last = mv.act > 4 ? 0 : mv.act;
        if (V[MODE] === 1) return end('caught, ' + V[GOLDLEFT] + ' gold left');
        if (V[MODE] === 2) break;
        if (!ok) break;
        if (!hands) continue;
        // (is the plan still good from here?  Played on as it is to its stage's end and the next's)
        const s2 = m.save(), e = p.ends.findIndex(x => x > i), stop = p.ends[Math.min(e + 1, p.ends.length - 1)];
        let good = true;
        for (let k = i + 1, l = last; k < stop && good && V[MODE] !== 2; k++) {
          const a = p.moves[k];
          if (a.act !== l) {     // (and as safe for late hands as when it was made)
            const s3 = m.save();
            for (let n = 0; n < late && !V[MODE]; n++) m.tick(l);
            if (!V[MODE]) { this.fall(); this.do1(a); }
            if (V[MODE] === 1) good = false;
            m.load(s3);
          }
          if (good && !this.do1(a) && V[MODE] !== 2) good = false;
          if (V[MODE] === 1) good = false;
          l = a.act > 4 ? 0 : a.act;
        }
        if (good && V[MODE] !== 2 && V[GOLDLEFT] > Math.max(0, g - 1)) good = e >= 0;
        m.load(s2);
        if (!good) break;
      }
      if (V[MODE] === 2) {
        while (V[MODE] === 2) this.tick(0, log);
        return end('');
      }
    }
  }
}

module.exports = { Bot, Ways, LATE, WAIT, NAMES };
