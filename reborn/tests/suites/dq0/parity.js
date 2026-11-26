// ****************************************************************************
// parity.js - Dingus Quest Zero's tests: one path for every actor, made a checked property (phase C's generated parity
// tests, par1, 2026-11-26: N:/.claude/critique/tests-status.md's 4.1 item 6, one-path.md's 4.2 and 5; WORLD-MODEL.md's
// P2).  Each act table row (games/dq0w/acts.txt) is done by each type of actor: the character (its command), folk with
// hands (a bandit, indifferent), a beast (a giant rat) and an ally (a bandit made the character's), the others by the
// intent their mind would post (dq0Intent), in the same scene (the scene builder's) with the same dice (the rig's).  In
// each cell the same five things are read: the time it took (the character's clock, an actor's ready), its noise (its
// loudness), its tests asked of the referee (purpose and steps), its effect (the state it leaves) and whether it was
// refused (nothing changed).  A cell the act can't apply to by the act table's own terms (its hands, its tool: a beast
// has none) must be refused, every actor alike.  A cell that differs from the character's today is a known divergence
// (../../dq0/parityknown.txt, in the manner of invknown.txt): each names what differs and the rewrite's step that should
// end it; one not listed fails, and so does one listed that no longer differs (the list only shrinks).  The cells of a
// run are written to obj/parity/NAME.json (tools: the report's matrix).  (tests.js, the index: the suites in their order;
// ../../lib: the helpers they share)
'use strict';
const fs = require('fs');
const path = require('path');
const {
  stratumRec, liveChunks, dq0Turns, dq0Typed, dq0Game, dq0Rec, dq0SceneNow, dq0Alone, dq0Intent, dq0PortalAt
} = require('../../lib/dq0.js');
const TESTS = path.join(__dirname, '..', '..');   // (The tests' folder)
const ROOT = path.join(TESTS, '..');
const dq0Acts = () => Object.fromEntries(require(path.join(ROOT, 'games', 'dq0w', 'acts.js')).read(require(path.join(ROOT, 'games', 'dq0', 'hubgen.js')).load()).map(r => [r.name, r]));
const TYPES = ['pc', 'folk', 'beast', 'ally'];
const FIELDS = ['t', 'noise', 'test', 'effect', 'refusal'];
const KNOWN = path.join(TESTS, 'dq0', 'parityknown.txt');
const DX = [0, 1, 0, -1], DY = [-1, 0, 1, 0];      // (DIR_N, DIR_E, DIR_S, DIR_W)
const u16 = (b, o) => b[o] | b[o + 1] << 8, w16 = (b, o, v) => { b[o] = v & 255; b[o + 1] = v >> 8 & 255; };
const u32 = (b, o) => (b[o] | b[o + 1] << 8 | b[o + 2] << 16 | b[o + 3] << 24) >>> 0, w32 = (b, o, v) => { for (let i = 0; i < 4; i++) b[o + i] = v >>> (8 * i) & 255; };

// The known divergences: each line ROW[/VARIANT] TYPE FIELDS STEP what (FIELDS the cell's differing fields, a comma's
// list, or path: no intent of an actor's does the act yet; STEP one-path.md 4.2's number)
function parityKnown() {
  const out = [];
  for (const ln of fs.readFileSync(KNOWN, 'latin1').split(/\r?\n/)) {
    const s = ln.replace(/#.*$/, '').trim();
    if (!s) continue;
    const [cell, type, fields, step, ...what] = s.split(/\s+/);
    out.push({ cell, type, fields: fields.split(',').sort().join(','), step, what: what.join(' ') });
  }
  return out;
}

// The things in the item store, each (i, b, o): fn's false stops it
function store(m, L, fn) {
  const per = Math.floor(0x2000 / L.itemSize);
  for (let i = 1; i < L.nitems; i++) {
    const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize;
    if (b && b[o + L.iKind] && fn(i, b, o) === false) return;
  }
}
// A thing's place: on actor k (its did: held), lying at x, y of stratum sn, or on the character (as it is)
function holdBy(b, o, L, K, did) { b[o + L.iWhere] = K.IW_DEN; b[o + L.iOwner] = did & 255; b[o + L.iHide] = did >> 8; b[o + L.iFlags] = (b[o + L.iFlags] | 2) & ~4; }
function lay(b, o, L, K, sn, x, y) { b[o + L.iWhere] = K.IW_SQUARE; b[o + L.iSn] = sn; w16(b, o + L.iX, x); w16(b, o + L.iY, y); b[o + L.iFlags] &= ~6; }

// A watch on the hub's header's 4 bytes at off (an actor's ready): fn (the value, the byte written) at each write of one, till it says true
function parityWatch(m, off, fn) {
  const r = m.dq0;
  if (!r.parWatch) {
    const ws = r.parWatch = [], h0 = r.hook;
    const k0 = () => { const b = m.sharedBanks(), b0 = m.dq0.bank(0); return Object.keys(b).map(Number).find(k => b[k] === b0); };
    let kk = null;
    r.hook = (k, o, v) => {
      h0(k, o, v);
      if (!ws.length) return;
      if (kk === null) kk = k0();
      if (k !== kk) return;
      for (let i = ws.length - 1; i >= 0; i--) {
        const w = ws[i];
        if (o < w.off || o > w.off + 3) continue;
        w.b[o - w.off] = v;
        if (process.env.PARDEBUG && w.log.length < 40) w.log.push([o - w.off, v, m.T]);
        if (w.fn(u32(w.b, 0), o - w.off)) ws.splice(i, 1);
      }
    };
  }
  const b = new Uint8Array(4), h = m.dq0.bank(0);
  for (let i = 0; i < 4; i++) b[i] = h[off + i];
  const w = { off, fn, b, log: [] };
  r.parWatch.push(w);
  return w;
}
// An actor's hands freed of its own things (did's held, but those of the list): laid at the character's feet
function parityFree(m, L, K, did, keep, P) {
  store(m, L, (i, b, o) => {
    if (b[o + L.iWhere] === K.IW_DEN && (b[o + L.iFlags] & 2) && u16(b, o + L.iOwner) === undefined) return;
    if (b[o + L.iWhere] === K.IW_DEN && (b[o + L.iFlags] & 2) && (b[o + L.iOwner] | b[o + L.iHide] << 8) === did && !keep.includes(i)) lay(b, o, L, K, P.sn, ...P.pc);
  });
}
// Thing i's bank and offset in the item store ([b, o]), or null
function itemAt(m, L, i) {
  const per = Math.floor(0x2000 / L.itemSize), b = m.dq0.bank(L.item0 + Math.floor(i / per));
  return b ? [b, (i % per) * L.itemSize] : null;
}
// The square's tile (world.h's T_*), its stratum's chunks cached: -1 not
function tileAt(m, sn, x, y) {
  const st = stratumRec(m, sn), c = st && liveChunks(m, sn)[((x - st.x0) >> 5) + ',' + ((y - st.y0) >> 5)];
  return c ? c[443 + ((y - st.y0) & 31) * 32 + ((x - st.x0) & 31)] & 15 : -1;
}

// ---- The run: a group's acts, game 1 the character's (its commands), game 2 the others' (their intents), each in the
// same scene.  Each cell's lines' scenes: the previous cell's effect read, then this one's state set and its act begun
function parityRun(G) {
  const A = dq0Acts(), acts = G.acts;
  const lead = G.lead || [], g1 = [...lead, 'look', ...acts.map(a => a.cmd), 'look'];
  const g2 = [...lead, 'look'];
  const plan = [];                                // (Each cell: { type, act, lines: [their indices in the game's] })
  acts.forEach(a => plan.push({ type: 'pc', act: a, lines: [lead.length + 1 + acts.indexOf(a)] }));
  for (const type of ['folk', 'beast', 'ally']) for (const a of acts) {
    const c = { type, act: a, lines: [] };
    for (const w of a.den || ['wait 1 minute']) { c.lines.push(g2.length); g2.push(w); }
    plan.push(c);
  }
  g2.push('look');
  plan.forEach((c, ci) => {                       // (Its effect read at the next cell's first line, or the game's last look)
    const next = plan.find((d, j) => j > ci && (d.type === 'pc') === (c.type === 'pc'));
    c.read = next ? next.lines[0] : c.type === 'pc' ? g1.length - 1 : g2.length - 1;
  });
  const game = G.game, lines = [...(G.pre || []), game, ...g1, 'quit', game, ...g2, 'quit', 'echo $status'];
  const full = dq0Game({ pre: G.char, lines });
  const all = full.some(l => /^dq0 .*-d /.test(l)) ? ['dq0auto=1', ...full] : full;
  const starts = all.reduce((s, l, i) => (l === game ? [...s, i] : s), []);   // (Each game's dq0 line: its lines after it)
  plan.forEach(c => { const s0 = starts[c.type === 'pc' ? 0 : 1] + 1; c.at = c.lines.map(i => s0 + i); c.readAt = s0 + c.read; });
  return { A, plan, input: dq0Typed(full), starts, all, lead };
}

function parityTest(G) {
  const R = parityRun(G);
  return {
    name: G.name, outfit: true, near: ['denizens'], init: 't_rc', cycles: G.cycles,
    what: "Dingus Quest Zero's one path for every actor, generated (par1, 2026-11-26: tests-status.md's 4.1 item 6): " + G.what +
      ": each act table row (acts.txt) done by the character (its command) and by folk (a bandit), a beast (a giant rat) and an ally (a bandit, allied) by the intent their mind would post, in the same scene with the same rigged dice; each cell's time, noise, tests asked, effect and refusal the character's, or refused alike where the act's hands or tool rule it out; a cell that differs is a known divergence (tests/dq0/parityknown.txt, naming the rewrite's step that should end it), or the test fails; and one listed that no longer differs fails too",
    machine: { input: R.input },
    expect: ['% echo $status'],
    start(m) {
      const S = m.par = { G, cells: R.plan.map(c => Object.assign({}, c, { obs: {} })), P: [null, null], k: {}, errs: [] };
      const by = new Map();                       // (A line's global index: the cells' steps there)
      const add = (i, fn) => { if (!by.has(i)) by.set(i, []); by.get(i).push(fn); };
      for (const gi of [0, 1]) add(R.starts[gi] + 1 + R.lead.length, (h, L, K, at, named, sc) => parityFind(m, S, gi, h, L, K, at, named));
      S.cells.forEach(c => {
        c.at.forEach((i, j) => add(i, (h, L, K, at, named, sc) => parityStep(m, S, c, j, h, L, K, at, named, sc)));
        const rd = (h, L, K, at, named) => parityRead(m, S, c, h, L, K, at, named);
        rd.first = true;
        add(c.readAt, rd);
      });
      for (const fns of by.values()) fns.sort((x, y) => (y.first ? 1 : 0) - (x.first ? 1 : 0));
      const a = m.acia, read = a.read;
      let n = 0;
      a.read = (r, t) => {
        if (r === 0 && a.rdrf && a.rx === 13) {
          const i = n++, fns = by.get(i);
          if (fns && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L, K, at, named, sc) => { for (const fn of fns) { try { fn(h, L, K, at, named, sc); } catch (e) { S.errs.push('line ' + i + ': ' + e.stack.split('\n').slice(0, 3).join(' ')); } } }, null, G.name + ' line ' + i + ' ("' + R.all[i] + '")', true);
        }
        return read(r, t);
      };
    },
    check(m, out) {
      const S = m.par, T = dq0Turns(m), { K } = m.dq0.layout(), f = [...S.errs];
      if (!S.P[0] || !S.P[1]) return [...f, 'the scene not found: ' + JSON.stringify(S.why || null)];
      const P_NAME = {};
      for (const [n, v] of Object.entries(K)) if (/^P_[A-Z_]+$/.test(n) && typeof v === 'number' && P_NAME[v] === undefined) P_NAME[v] = n.slice(2);
      // (Each cell's five: its turns' events, its tests asked, its time, its effect before and after)
      for (const c of S.cells) {
        const turns = c.at.map(i => T[i]).filter(Boolean), o = c.obs, who = c.type === 'pc' ? 0 : c.k + 1;
        if (turns.length !== c.at.length || turns.some((t, j) => t.line !== R.all[c.at[j]])) {
          f.push(c.type + ' ' + cellName(c.act) + ': its lines not as typed: ' + JSON.stringify(turns.map(t => t.line)) + ' for ' + JSON.stringify(c.at.map(i => R.all[i])));
          continue;
        }
        if (o.before === undefined || o.after === undefined) { f.push(c.type + ' ' + cellName(c.act) + ': not set or not read (' + JSON.stringify(o) + ')'); continue; }
        if (c.type === 'pc') {
          const t0 = turns[0].at, t1 = turns[turns.length - 1].after;
          o.t = t0 && t1 ? t1.now - t0.now : null;
          o.noise = turns.flatMap(t => t.events).filter(e => e.kind === 'E_NOISE' && !e.who).map(e => e.a);
          o.out = turns.flatMap(t => t.events).filter(e => e.po).map(e => e.po);
          o.ui = turns.flatMap(t => t.intents).filter(e => !e.who && e.kind !== 'I_DONE').map(e => e.kind + (e.tenths !== undefined ? ' ' + e.tenths : ''));
        } else {
          o.t = (o.posts || []).reduce((n, p) => n + (p.got === undefined ? NaN : p.got - p.far), 0);
          o.noise = turns.flatMap(t => t.dens).filter(e => e.kind === 'E_DEN' && e.who === who && (c.act.dens || ((e.a !== K.DE_MOVED) && e.a))).map(e => e.b & 15);
        }
        o.test = turns.flatMap(t => t.replies).filter(q => q.kind === K.RS_TEST && q.actor === who).map(q => (P_NAME[q.a] || q.a) + ' ' + q.steps);
        o.refusal = JSON.stringify(o.before) === JSON.stringify(o.after);
        o.applies = parityApplies(R.A, c.act, c.type);
      }
      // (Each cell by the character's: the fields that differ; a cell it can't apply to, refused, no noise, no test)
      const diffs = [];
      for (const c of S.cells) {
        if (c.type === 'pc' || c.obs.t === undefined) continue;
        const pc = S.cells.find(d => d.type === 'pc' && d.act === c.act).obs, o = c.obs, d = [];
        if (c.act.path === false || (c.act.paths && c.act.paths[c.type] === false)) d.push('path');
        else if (!o.applies) {
          if (!o.refusal) d.push('refusal');
          if (o.noise.length) d.push('noise');
          if (o.test.length) d.push('test');
        } else {
          const r = R.A[c.act.row], per = r.t & 0x8000 ? r.t & 0x7FFF : 0;   // (A row's "N step": so many of the actor's own step)
          if (o.t - per * o.step !== pc.t - per * pc.step) d.push('t');
          if (JSON.stringify(o.noise) !== JSON.stringify(pc.noise)) d.push('noise');
          if (JSON.stringify(o.test) !== JSON.stringify(pc.test)) d.push('test');
          if (JSON.stringify(o.after) !== JSON.stringify(pc.after)) d.push('effect');
          if (o.refusal !== pc.refusal) d.push('refusal');
        }
        if (d.length) diffs.push({ cell: cellName(c.act), type: c.type, fields: d.sort().join(','), c });
      }
      const known = parityKnown().filter(k => S.cells.some(c => cellName(c.act) === k.cell));
      for (const d of diffs) {
        const k = known.find(x => x.cell === d.cell && x.type === d.type);
        const pc = S.cells.find(x => x.type === 'pc' && x.act === d.c.act).obs;
        const say = d.cell + ' ' + d.type + ' ' + d.fields + ': ' + JSON.stringify(pick(d.c.obs)) + ' against the character\'s ' + JSON.stringify(pick(pc));
        if (!k) f.push('a divergence not known: ' + say);
        else if (k.fields !== d.fields) f.push('a known divergence differs otherwise (listed ' + k.fields + '): ' + say);
        d.known = k;
      }
      for (const k of known) if (!diffs.some(d => d.cell === k.cell && d.type === k.type)) f.push('a known divergence gone (take it off parityknown.txt): ' + k.cell + ' ' + k.type + ' ' + k.fields + ' (step ' + k.step + ')');
      // (The matrix, for the report: obj/parity/NAME.json)
      const dir = path.join(ROOT, 'obj', 'parity');
      fs.mkdirSync(dir, { recursive: true });
      fs.writeFileSync(path.join(dir, G.name + '.json'), JSON.stringify(S.cells.map(c => ({ cell: cellName(c.act), row: c.act.row, also: c.act.also || [], type: c.type, k: c.k,
        obs: pick(c.obs), diff: (diffs.find(d => d.c === c) || {}).fields || '', known: ((diffs.find(d => d.c === c) || {}).known || {}).step || '' })), null, 1));
      this.notes = [diffs.length + ' divergences, ' + diffs.filter(d => d.known).length + ' known'];
      return f;
    },
    sdcard: true
  };
}
const cellName = a => a.row + (a.variant ? '/' + a.variant : '');
const pick = o => ({ trace: process.env.PARDEBUG ? [o.trace, (o.posts || []).map(p => p.w && p.w.log)] : undefined, t: o.t, step: o.step, ui: o.ui, noise: o.noise, test: o.test, before: o.before, after: o.after, refusal: o.refusal, applies: o.applies, out: o.out });
// The act table's own terms for an actor's type: its hands (a beast has none: a mouth, no hands), its tool (one with no hands holds
// none to use)
function parityApplies(A, act, type) {
  const r = A[act.row];
  if (act.applies) return act.applies(type, r);
  return type !== 'beast' || (!r.hands && !r.tool);
}

// The scene's place, each game's (G.find: P), as its first line's typed; the actors by type (the game's second)
function parityFind(m, S, gi, h, L, K, at, named) {
  const P = S.G.find(m, h, L, K, at, named);
  if (!P) { S.why = (S.why || []).concat([{ gi, why: 'no place', face: h[L.pcFace], x: u16(h, L.pcX), y: u16(h, L.pcY), sn: h[L.pcSn] }]); return; }
  S.P[gi] = P;
  if (gi === 1) {
    const live = [...Array(L.nactors).keys()].filter(k => h[at(k) + L.aState] && h[at(k) + L.aName]);
    const bandits = live.filter(k => named(k) === 'bandit'), rats = live.filter(k => named(k) === 'giant rat');
    S.k = { folk: bandits[0], ally: bandits.length > 1 ? bandits[1] : bandits[0], beast: rats[0] };
    S.names = live.map(named);
    if (S.k.folk === undefined || S.k.beast === undefined) S.why = (S.why || []).concat([{ gi, names: S.names }]);
  }
  dq0Alone(m, h, L, K, at, []);                   // (Every denizen far off and quiet: none to break off a long task, every game)
  if (S.G.kit) S.kit = Object.assign(S.kit || {}, { [gi]: S.G.kit(m, h, L, K) });
}

// A cell's line j's scene: the first its state set (G.set: the place as the act wants it), its actor put in place (another
// game's: beside the place, the others far, its tools its own), its act's dice rigged; then (each line) its intent posted
function parityStep(m, S, c, j, h, L, K, at, named, sc) {
  const gi = c.type === 'pc' ? 0 : 1, P = S.P[gi];
  if (!P) return;
  const a = c.act;
  if (j === 0) {
    sc.rig(a.rig ? a.rig.map(e => Object.assign({}, e)) : []);
    if (c.type !== 'pc') {
      const k = c.k = S.k[c.type];
      if (k === undefined) return;
      const o = at(k), Rr = dq0Rec(m), q = Rr.at(h[o + L.aDen]), [x, y] = P.spot;
      dq0Alone(m, h, L, K, at, k);
      w16(h, o + L.aX, x); w16(h, o + L.aY, y); h[o + L.aSn] = P.sn; h[o + L.aState] = 1; h[o + L.aPos] = K.POS_STANDING; h[o + L.aDoing] = K.DO_WAIT;
      h[o + L.aFace] = P.spotFace;
      h[o + L.aAttitude] = Rr.mem[q + Rr.ATTITUDE] = c.type === 'ally' ? K.AT_ALLIED : K.AT_INDIFFERENT;
      Rr.mem[q + Rr.X] = x & 255; Rr.mem[q + Rr.X + 1] = x >> 8; Rr.mem[q + Rr.Y] = y & 255; Rr.mem[q + Rr.Y + 1] = y >> 8; Rr.mem[q + Rr.SN] = P.sn;
      h[L.denSeq] = h[L.denSeq] + 1 & 255;
    }
    S.G.set(m, S, P, c, h, L, K, at);
    c.obs.before = S.G.effect(m, S, P, c, h, L, K, at);
    c.obs.step = c.type === 'pc' ? h[L.pcsum + L.sStep] || 10 : h[at(c.k) + L.aStep];   // (Its step: a row's "N step", wdoor.c's st)
  }
  if (c.type === 'pc') return;
  const k = c.k, o = at(k);
  if (k === undefined) return;
  const far = (u32(h, L.now) + 9000) >>> 0;     // (Its mind quiet: its ready far on, the act's time added to it)
  (c.obs.trace = c.obs.trace || []).push([j, u32(h, L.now), u32(h, o + L.aReady), far]);
  w32(h, o + L.aReady, far);
  // (Its time: its ready as the world writes its body back after this intent, the first written after the scene's own
  //   (far): not as read later, the minds' rouse of it meanwhile (I_ROUSE) its ready's own)
  const post = { far, vals: [] };
  (c.obs.posts = c.obs.posts || []).push(post);
  post.w = parityWatch(m, o + L.aReady, (v, i) => {   // (The scene's write only the bytes it changes; the body's, the four in order)
    if (post.got !== undefined) return true;
    if (!post.seen) { if (v === far) post.seen = true; return false; }
    if (i !== 3) return false;
    post.got = v;
    return true;
  });
  const it = a.intent && a.intent(K, P, c, j, h, L, at);
  if (it) dq0Intent(h, L, it.kind, k, it);
}
// Its effect read after it (the next cell's first line's scene, before that one's set), and the actor's ready
function parityRead(m, S, c, h, L, K, at, named) {
  const gi = c.type === 'pc' ? 0 : 1, P = S.P[gi];
  if (!P || c.obs.before === undefined) return;
  c.obs.after = S.G.effect(m, S, P, c, h, L, K, at);
  if (c.type !== 'pc' && c.k !== undefined) {
    const r1 = u32(h, at(c.k) + L.aReady);
    c.obs.trace.push(['r', u32(h, L.now), r1]);
    for (const p of c.obs.posts || []) if (p.got === undefined && p.seen) p.got = r1;   // (No write since the scene's: none of its own, its ready as it was)
  }
}

// ---- The doors (wdoor.c's s_doors, every actor's by wk.who; wport.c's den_portal an actor's): seed 1's start, the door the
// character faces (dq0allydoor's), the character's side its own, an actor's the far side's; each act's door as it wants
// it, its bar on the actor's side, brackets, a lock of 3; the tools the act wants the actor's own (the character's kit's,
// held by the actor: a key made to fit the door, lockpicks, a bar wide enough)
const DOOR_KEY = (sn, x, y) => 0x8000 | ((x * 37 + y * 101 + sn * 4099) & 0x7FFF);
const RIG = (p, grade) => [{ kind: 'TEST', a: p, grade }];
const doorAct = (row, cmd, pa, st, more = {}) => Object.assign({ row, cmd, st, pa,
  intent: (K, P, c, j) => ({ kind: K.I_PORTAL, a: K[pa], b: 0, w1: P.door[0], w2: P.door[1], t: j }) }, more);
const DOORS = {
  name: 'dq0pardoor', cycles: 6000e6,
  what: 'the doors (wdoor.c, every actor\'s): seed 1\'s start, the door ahead (dq0allydoor\'s), each act its door as it wants it, the actor\'s tools its own',
  lead: ['open the door', 'close the door'],
  pre: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc', "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt",
    "echo 'faction | Vermin | rat | 0-0 | 30 | - | 0 | w | -' >> /ram/g/theme.txt"],
  game: "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k 'iron key,lockpicks,bar' -S /ram/s.sc",
  acts: [
    doorAct('open', 'open the door', 'PA_OPEN', {}),
    doorAct('shut', 'close the door', 'PA_CLOSE', { open: 1 }),
    doorAct('slam', 'slam the door', 'PA_SLAM', { open: 1 }),
    doorAct('lift', 'unbar the door', 'PA_LIFT', { barred: 1 }),
    doorAct('unbar', 'open the door', 'PA_OPEN', { barred: 1 }),
    doorAct('bar', 'bar the door', 'PA_BAR', {}, { tool: 'bar' }),
    doorAct('unlock', 'unlock the door', 'PA_UNLOCK', { locked: 1 }, { tool: 'key' }),
    doorAct('lock', 'lock the door', 'PA_LOCK', {}, { tool: 'key' }),
    doorAct('picking', 'pick the lock', 'PA_PICK', { locked: 1 }, { tool: 'picks', also: ['picked'], rig: RIG('P_PICKLOCK', 'pass'), den: ['wait 2 minutes', 'wait'] }),
    doorAct('forcing', 'force the door', 'PA_FORCE', { locked: 1 }, { also: ['burst'], rig: RIG('P_FORCE', 'pass'), den: ['wait 1 minute', 'wait'] }),
    doorAct('held', 'force the door', 'PA_FORCE', { locked: 1 }, { rig: RIG('P_FORCE', 'fail'), den: ['wait 1 minute', 'wait'] }),
    doorAct('unlock', 'unlock the door', 'PA_UNLOCK', { locked: 1 }, { variant: 'nokey', tool: 'picks', rig: RIG('P_PICKLOCK', 'pass'), den: ['wait 2 minutes', 'wait'] }),
  ],
  find(m, h, L, K, at, named) {
    const f = h[L.pcFace], px = u16(h, L.pcX), py = u16(h, L.pcY), sn = h[L.pcSn];
    if (f & 1) return null;
    const d = f >> 1, door = [px + DX[d], py + DY[d]], beyond = [px + 2 * DX[d], py + 2 * DY[d]];
    if (tileAt(m, sn, ...door) !== K.T_DOOR || ![1, 4].includes(tileAt(m, sn, ...beyond))) return null;
    return { sn, pc: [px, py], door, beyond, spot: beyond, spotFace: ((d + 2) & 3) * 2, d };
  },
  // (The door as the act wants it: shut, not locked nor barred nor broken, unless the act's st says; brackets, a lock
  //   of 3, its bar's side the actor's; the tools: the kit's, the act's the actor's, the rest lying at the character's feet)
  set(m, S, P, c, h, L, K, at) {
    const q = dq0PortalAt(m, P.sn, ...P.door), st = c.act.st, pc = c.type === 'pc';
    if (!q) throw new Error('no door at ' + P.door);
    const b = q.b, o = q.o;
    b[o + 3] = (b[o + 3] & ~(K.PS_OPEN | K.PS_LOCKED | K.PS_BARRED | K.PS_BROKEN | K.PS_WRECKED)) | (st.open ? K.PS_OPEN : 0) | (st.locked ? K.PS_LOCKED : 0) | (st.barred ? K.PS_BARRED : 0);
    b[o + 4] = 3;
    b[o + 7] = pc ? (P.d + 2) & 3 : P.d;
    b[o + 12] |= K.PF_BRACKETS;
    const id = DOOR_KEY(P.sn, ...P.door), did = pc ? 0 : u16(h, at(c.k) + L.aDid), kit = S.kit[pc ? 0 : 1];
    for (const [tool, i] of Object.entries(kit)) {
      const t = itemAt(m, L, i);
      if (!t) continue;
      const [ib, io] = t;
      if (tool === 'key') { const v = c.act.variant === 'nokey' ? id ^ 0x5555 : id; ib[io + L.iSize] = v & 255; ib[io + L.iThick] = v >> 8; }
      if (tool === 'bar') ib[io + L.iSize] = 15;
      if (pc) { if (ib[io + L.iWhere] === K.IW_PORTAL) lay(ib, io, L, K, P.sn, ...P.pc); continue; }   // (The character's: its kit as it carries it; its bar, set in the brackets, at its feet again)
      if (tool === c.act.tool) holdBy(ib, io, L, K, did);
      else lay(ib, io, L, K, P.sn, ...P.pc);
    }
    if (!pc) parityFree(m, L, K, did, Object.values(kit), P);
  },
  // (The kit's tools, by the act's names: each the character's as the game begins)
  kit(m, h, L, K) {
    const out = {};
    store(m, L, (i, b, o) => {
      const kd = b[o + L.iKind], tool = kd === K.KI_KEY ? 'key' : kd === K.KI_LOCKPICKS ? 'picks' : kd === K.KI_BAR ? 'bar' : null;
      const feet = b[o + L.iWhere] === K.IW_SQUARE && b[o + L.iSn] === h[L.pcSn] && u16(b, o + L.iX) === u16(h, L.pcX) && u16(b, o + L.iY) === u16(h, L.pcY);
      if (tool && !out[tool] && (b[o + L.iWhere] === K.IW_ACTOR || b[o + L.iWhere] === K.IW_ITEM || feet)) out[tool] = i;   // (A bar lies at its feet: too long to carry)
    });
    return out;
  },
  effect(m, S, P, c, h, L, K) {
    const q = dq0PortalAt(m, P.sn, ...P.door);
    return q ? q.b[q.o + 3] & (K.PS_OPEN | K.PS_LOCKED | K.PS_BARRED | K.PS_BROKEN | K.PS_WRECKED) : null;
  }
};

module.exports = {
  tests: [
    parityTest(DOORS),
  ]
};
