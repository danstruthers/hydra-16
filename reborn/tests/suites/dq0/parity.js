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
// run are written to obj/parity/NAME.json (the report's matrix); PARDEBUG=1 adds each actor's ready as the world wrote it.  (tests.js, the index: the suites in their order;
// ../../lib: the helpers they share)
'use strict';
const fs = require('fs');
const path = require('path');
const {
  stratumRec, liveChunks, CHUNK_SIZE, CK_TILE, dq0Turns, dq0Typed, dq0Game, dq0Rec, dq0SceneNow, dq0Alone, dq0Intent, dq0PortalAt, dq0PcShock,
  dq0Act, dq0Prose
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
  const lead = G.lead || [], g1 = [...lead, 'look'], at1 = new Map();
  for (const a of acts) { g1.push(...(a.pcLead || [])); at1.set(a, g1.length); g1.push(a.cmd); }   // (Its lead lines first, unmeasured: what puts its things as the act wants them)
  if (!G.endsGame) g1.push('look');               // (A group whose last cell ends the character's game: no line after it, its effect read as the next game's typed)
  else g1.push(...(G.tail || []));                // (Or the lines its death comes in: a toxin's course, dq0harmtox's)
  const g2 = [...(G.lead2 || lead), 'look'];
  const plan = [];                                // (Each cell: { type, act, lines: [their indices in the game's] })
  acts.forEach(a => plan.push({ type: 'pc', act: a, lines: [at1.get(a)], first: at1.get(a) - (a.pcLead || []).length }));
  for (const type of ['folk', 'beast', 'ally']) for (const a of acts) {
    const c = { type, act: a, lines: [] };
    for (const w of a.den || ['wait 1 minute']) { c.lines.push(g2.length); g2.push(w); }
    plan.push(c);
  }
  g2.push('look');
  plan.forEach((c, ci) => {                       // (Its effect read at the next cell's first line, or the game's last look)
    const next = plan.find((d, j) => j > ci && (d.type === 'pc') === (c.type === 'pc'));
    c.read = next ? (next.first !== undefined ? next.first : next.lines[0]) : c.type === 'pc' ? g1.length - 1 : g2.length - 1;
  });
  const post2 = (G.post2 || []).map(p => { g2.push(p.line); return g2.length - 1; });   // (A group's own lines after the second game's
                                                //   cells and its last look, each its scene: dq0harmtox's bleeder, one15c's)
  // (Each game in a folder of its own, a fresh dungeon: the second's /ram/h, the first's theme copied, dq0thingact's)
  const game = G.game, game2 = game.replace(' -d /ram/g', ' -d /ram/h');
  const lines = [...(G.pre || []), 'mkdir /ram/h', 'cp /ram/g/theme.txt /ram/h/theme.txt', game, ...g1, ...(G.endsGame ? [] : ['quit']), game2, ...g2, 'quit', 'echo $status'];
  const full = dq0Game({ pre: G.char, lines });
  const all = full.some(l => /^dq0 .*-d /.test(l)) ? ['dq0auto=1', ...full] : full;
  const starts = [all.indexOf(game), all.indexOf(game2)];   // (Each game's dq0 line: its lines after it)
  plan.forEach(c => { const s0 = starts[c.type === 'pc' ? 0 : 1] + 1; c.at = c.lines.map(i => s0 + i); c.readAt = s0 + c.read; c.setAt = c.first !== undefined ? s0 + c.first : c.at[0]; });
  if (G.endsGame) plan.filter(c => c.type === 'pc' && (c.read === c.first || c.read >= g1.length - (G.tail || []).length)).forEach(c => { c.readAt = starts[1]; });   // (Its own line
                                                //   its read's, or its game's tail's: the next game's instead)
  return { A, plan, input: dq0Typed(full), starts, all, lead, post2: post2.map(i => starts[1] + 1 + i) };
}

function parityTest(G) {
  const R = parityRun(G);
  return {
    name: G.name, outfit: true, near: ['denizens'], init: 't_rc', cycles: G.cycles, reach: !!G.reach,
    what: "Dingus Quest Zero's one path for every actor, generated (" + (G.by || 'par1') + ", 2026-11-26: tests-status.md's 4.1 item 6): " + G.what +
      ": each act table row (acts.txt) done by the character (its command) and by folk (a bandit), a beast (a giant rat) and an ally (a bandit, allied) by the intent their mind would post, in the same scene with the same rigged dice; each cell's time, noise, tests asked, effect and refusal the character's, or refused alike where the act's hands or tool rule it out; a cell that differs is a known divergence (tests/dq0/parityknown.txt, naming the rewrite's step that should end it), or the test fails; and one listed that no longer differs fails too",
    machine: { input: R.input },
    expect: ['% echo $status'],
    start(m) {
      const S = m.par = { G, cells: R.plan.map(c => Object.assign({}, c, { obs: {} })), P: [null, null], k: {}, errs: [] };
      const by = new Map();                       // (A line's global index: the cells' steps there)
      const add = (i, fn) => { if (!by.has(i)) by.set(i, []); by.get(i).push(fn); };
      for (const gi of [0, 1]) add(R.starts[gi] + 1 + (gi && G.lead2 ? G.lead2 : R.lead).length, (h, L, K, at, named, sc) => parityFind(m, S, gi, h, L, K, at, named));
      S.cells.forEach(c => {
        if (c.type === 'pc') add(c.setAt, (h, L, K, at, named, sc) => parityStep(m, S, c, -1, h, L, K, at, named, sc));   // (Its things set before its lead lines)
        c.at.forEach((i, j) => add(i, (h, L, K, at, named, sc) => parityStep(m, S, c, j, h, L, K, at, named, sc)));
        const rd = (h, L, K, at, named) => parityRead(m, S, c, h, L, K, at, named);
        rd.first = true;
        add(c.readAt, rd);
      });
      S.post2 = R.post2;
      (G.post2 || []).forEach((p, j) => add(R.post2[j], (h, L, K, at, named, sc) => p.scene(m, S, h, L, K, at, named, sc)));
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
          o.t = (o.posts || []).reduce((n, p) => n + (p.got === undefined ? NaN : p.got - p.base), 0);
          o.noise = turns.flatMap(t => t.dens).filter(e => dq0Act(K, e) >= 0 && e.who === who && (typeof c.act.dens === 'function' ? c.act.dens(K, dq0Act(K, e)) : c.act.dens || ((dq0Act(K, e) !== K.DE_MOVED) && dq0Act(K, e)))).map(e => e.b & 15);   // (E_DEN, or an act's den form: step 11's (c))
          if (process.env.PARDEBUG) o.dens = turns.flatMap(t => t.dens).filter(e => e.who === who).map(e => [e.kind, dq0Act(K, e), e.b]);
        }
        o.test = turns.flatMap(t => t.replies).filter(q => q.actor === who && ((q.kind === K.RS_TEST && !(q.a === K.P_BEARING && q.steps >= 64)) ||
          (G.harms && q.kind === K.RS_HARM) || (G.attacks && q.kind === K.RS_ATTACK))).map(q => q.kind === K.RS_HARM ? 'HARM ' + q.a :
          q.kind === K.RS_ATTACK ? 'ATTACK ' + q.result + ' ' + q.steps + ' at ' + (q.other === c.foe + 1 ? 'foe' : q.other) : (P_NAME[q.a] || q.a) + ' ' + q.steps);   // (Not the
          //   character's keeping of the time, wtime.c's hourly P_BEARING past 64: its belief's, no act's; a harm asked, G.harms's: its cause)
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
          const r = R.A[c.act.row], per = r.t & 0x8000 ? r.t & 0x7FFF : 0;   // (A row's "N step": so many of the actor's own step;
          const own = x => c.act.tnorm ? c.act.tnorm(x) : x.t - per * x.step;   //   an act's own form of it, its tnorm: flight's FLIGHT_T)
          if (own(o) !== own(pc)) d.push('t');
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
      if (G.extra) f.push(...G.extra(m, S, T, K, out));   // (A group's own checks: dq0harmact's deaths told)
      this.notes = [diffs.length + ' divergences, ' + diffs.filter(d => d.known).length + ' known'];
      return f;
    },
    sdcard: true
  };
}
const cellName = a => a.row + (a.variant ? '/' + a.variant : '');
const pick = o => ({ dens: o.dens, trace: process.env.PARDEBUG ? [o.trace, (o.posts || []).map(p => p.w && p.w.log)] : undefined, t: o.t, step: o.step, ui: o.ui, noise: o.noise, test: o.test, before: o.before, after: o.after, refusal: o.refusal, applies: o.applies, out: o.out });
// The act table's own terms for an actor's type: its hands (a beast has none: a mouth, no hands), its tool (one with no hands holds
// none to use)
function parityApplies(A, act, type) {
  const r = A[act.row];
  if (act.applies) return act.applies(type, r);
  return type !== 'beast' || (!r.hands && !r.tool);
}

// The scene's place, each game's (G.find: P), as its first line's typed; the actors by type (the game's second)
function parityFind(m, S, gi, h, L, K, at, named) {
  const P = S.G.find(m, h, L, K, at, named, gi);
  if (!P) {
    const x0 = u16(h, L.pcX), y0 = u16(h, L.pcY), map = [];
    for (let dy = -3; dy <= 3; dy++) { let r = ''; for (let dx = -3; dx <= 3; dx++) r += dx || dy ? tileAt(m, h[L.pcSn], x0 + dx, y0 + dy).toString(16) : '@'; map.push(r); }
    S.why = (S.why || []).concat([{ gi, why: 'no place', face: h[L.pcFace], x: x0, y: y0, sn: h[L.pcSn], map }]);
    return;
  }
  S.P[gi] = P;
  if (gi === 1) {
    const live = [...Array(L.nactors).keys()].filter(k => h[at(k) + L.aState] && h[at(k) + L.aName]);
    const bandits = live.filter(k => named(k) === 'bandit'), rats = live.filter(k => named(k) === 'giant rat');
    S.k = { folk: bandits[0], ally: bandits.length > 1 ? bandits[1] : bandits[0], beast: rats[0] };
    S.names = live.map(named);
  }
  {
    const live = [...Array(L.nactors).keys()].filter(k => h[at(k) + L.aState] && h[at(k) + L.aName]);
    (S.kk = S.kk || [])[gi] = { folk: live.filter(k => named(k) === 'bandit')[0], beast: live.filter(k => named(k) === 'giant rat')[0] };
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
  if (c.type === 'pc') {                          // (The character's: its things set (j -1, before its lead lines), then as its command's typed its
                                                //   dice rigged and its state read)
    if (j < 0) { S.G.set(m, S, P, c, h, L, K, at, sc); return; }
    sc.rig(a.rig ? a.rig.map(e => Object.assign({}, e)) : []);
    c.obs.before = S.G.effect(m, S, P, c, h, L, K, at);
    c.obs.step = h[L.pcsum + L.sStep] || 10;
    return;
  }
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
    S.G.set(m, S, P, c, h, L, K, at, sc);
    c.obs.before = S.G.effect(m, S, P, c, h, L, K, at);
    c.obs.step = h[at(c.k) + L.aStep];          // (Its step: a row's "N step", wdoor.c's st)
  }
  const k = c.k, o = at(k);
  if (k === undefined) return;
  const far = (u32(h, L.now) + 9000) >>> 0;     // (Its mind quiet: its ready far on, the act's time added to it)
  (c.obs.trace = c.obs.trace || []).push([j, u32(h, L.now), u32(h, o + L.aReady), far]);
  w32(h, o + L.aReady, far);
  // (Its time: its ready as the world writes its body back after this intent, the first written after the scene's own
  //   (far): not as read later, the minds' rouse of it meanwhile (I_ROUSE) its ready's own)
  const post = { far, vals: [], base: a.fromNow ? u32(h, L.now) : far };   // (Its time from: its ready as the scene set it, or the
                                                //   world's now (an act whose code sets its ready now first: wdig.c's))
  (c.obs.posts = c.obs.posts || []).push(post);
  post.w = parityWatch(m, o + L.aReady, (v, i) => {   // (The scene's write only the bytes it changes; the body's, the four in order)
    if (post.got !== undefined) return true;
    if (!post.seen) { if (v === far) post.seen = true; return false; }
    if (i !== 3) return false;
    if (a.task && m.dq0.bank(0)[DTASK + DTASK_SIZE * k]) return false;   // (Its long task under way (its slot's, the hub's dtask:
    post.got = v;                                 //   a fire-maker's tries, a filling): its time to its end, the last write, one11's)
    return true;
  });
  const it = a.intent && a.intent(K, P, c, j, h, L, at);
  if (it) dq0Intent(h, L, it.kind, k, it);
  else post.got = a.seen ? post.base : far;       // (No intent of an actor's does it: no time of its own; a group's line to see
                                                //   its actor first, a.seen's, none from its base)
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
const PORTAL_PRE = ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc', "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt",
  "echo 'faction | Vermin | rat | 0-0 | 30 | - | 0 | w | -' >> /ram/g/theme.txt"];
// A group of a portal's acts (each act's kind: a door, a window, a portcullis, the door ahead made one as its scene's set)
const portalGroup = o => Object.assign({
  lead: ['open the door', 'close the door'], pre: PORTAL_PRE,
  game: "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k 'iron key,lockpicks,bar' -S /ram/s.sc",
  find(m, h, L, K, at, named) {
    const f = h[L.pcFace], px = u16(h, L.pcX), py = u16(h, L.pcY), sn = h[L.pcSn];
    if (f & 1) return null;
    const d = f >> 1, door = [px + DX[d], py + DY[d]], beyond = [px + 2 * DX[d], py + 2 * DY[d]];
    if (tileAt(m, sn, ...door) !== K.T_DOOR || ![1, 4].includes(tileAt(m, sn, ...beyond))) return null;
    return { sn, pc: [px, py], door, beyond, spot: beyond, spotFace: ((d + 2) & 3) * 2, d };
  },
  // (The portal as the act wants it: its kind (a door, a window: shutters and glass, its square a window's; a portcullis),
  //   shut, not locked nor barred nor broken, unless the act's st says; brackets, a lock of 3, its bar's side (a
  //   portcullis's winch's) the actor's, or the far side's (winch: 'far'); the tools: the kit's, the act's the actor's, the
  //   rest lying at the character's feet)
  set(m, S, P, c, h, L, K, at) {
    const q = dq0PortalAt(m, P.sn, ...P.door), st = c.act.st, pc = c.type === 'pc';
    if (!q) throw new Error('no door at ' + P.door);
    const b = q.b, o = q.o, kind = { door: K.PK_DOOR, window: K.PK_WINDOW, portc: K.PK_PORTCULLIS }[c.act.kind || 'door'];
    b[o + 2] = kind;
    b[o + 3] = (b[o + 3] & ~(K.PS_OPEN | K.PS_LOCKED | K.PS_BARRED | K.PS_BROKEN | K.PS_WRECKED)) | (st.open ? K.PS_OPEN : 0) | (st.locked ? K.PS_LOCKED : 0) | (st.barred ? K.PS_BARRED : 0);
    b[o + 4] = 3;
    const mine = pc ? (P.d + 2) & 3 : P.d;
    b[o + 7] = c.act.winch === 'far' ? (mine + 2) & 3 : mine;
    b[o + 8] = (b[o + 8] & (K.PP_KNOWN | K.PP_FOUND)) | (kind === K.PK_WINDOW ? K.PP_SHUTTERS | K.PP_GLASS : 0);
    b[o + 12] |= K.PF_BRACKETS;
    const base = Math.floor(o / CHUNK_SIZE) * CHUNK_SIZE, t = base + CK_TILE + b[o + 1] * 32 + b[o];   // (Its square's tile: a window's, else a door's)
    b[t] = (b[t] & 0xF0) | (kind === K.PK_WINDOW ? K.T_WINDOW : K.T_DOOR);
    const id = DOOR_KEY(P.sn, ...P.door), did = pc ? 0 : u16(h, at(c.k) + L.aDid), kit = S.kit[pc ? 0 : 1];
    for (const [tool, i] of Object.entries(kit)) {
      if (tool === 'packs') continue;
      const ti = itemAt(m, L, i);
      if (!ti) continue;
      const [ib, io] = ti;
      if (tool === 'key') { const v = c.act.variant === 'nokey' || c.act.variant === 'nopicks' ? id ^ 0x5555 : id; ib[io + L.iSize] = v & 255; ib[io + L.iThick] = v >> 8; }
      if (tool === 'bar') ib[io + L.iSize] = 15;
      if (tool === 'picks' && c.act.variant === 'nopicks') { lay(ib, io, L, K, P.sn, ...P.pc); continue; }   // (None carried: the lockpicks lying at the character's square, nobody's)
      if (pc) { if (ib[io + L.iWhere] === K.IW_PORTAL) lay(ib, io, L, K, P.sn, ...P.pc); continue; }   // (The character's: its kit as it carries it; its bar, set in the brackets, at its feet again)
      if (tool === c.act.tool && kit.packs && kit.packs[tool]) {   // (The act's tool where the character's kit has it, in a pack on its
        const pk = itemAt(m, L, kit.packs[tool]);                 //   back: that pack the actor's, worn, the tool in it (one8's: its
        holdBy(pk[0], pk[1], L, K, did); pk[0][pk[1] + L.iFlags] = (pk[0][pk[1] + L.iFlags] & ~2) | 4;   //   reach, every actor's, B5)
        ib[io + L.iWhere] = K.IW_ITEM; w16(ib, io + L.iX, kit.packs[tool]); w16(ib, io + L.iY, 0); ib[io + L.iFlags] &= ~6;
      } else if (tool === c.act.tool) holdBy(ib, io, L, K, did);
      else lay(ib, io, L, K, P.sn, ...P.pc);
    }
    if (!pc) parityFree(m, L, K, did, Object.values(kit), P);
    if (c.act.variant === 'nopicks') store(m, L, (i, b, o) => { if (b[o + L.iKind] === K.KI_LOCKPICKS) lay(b, o, L, K, P.sn, ...P.pc); });   // (Every actor's own lockpicks too: none carried by anyone)
  },
  // (The kit's tools, by the act's names: each the character's as the game begins)
  kit(m, h, L, K) {
    const out = {};
    store(m, L, (i, b, o) => {
      const kd = b[o + L.iKind], tool = kd === K.KI_KEY ? 'key' : kd === K.KI_LOCKPICKS ? 'picks' : kd === K.KI_BAR ? 'bar' : null;
      if (tool && b[o + L.iWhere] === K.IW_ITEM) {   // (In a pack on the character's back: its pack's number, the actors' scene's)
        const up = u16(b, o + L.iX), pk = itemAt(m, L, up);
        if (pk && pk[0][pk[1] + L.iKind] === K.KI_BACKPACK && (pk[0][pk[1] + L.iFlags] & 4)) (out.packs = out.packs || {})[tool] = up;
      }
      const feet = b[o + L.iWhere] === K.IW_SQUARE && b[o + L.iSn] === h[L.pcSn] && u16(b, o + L.iX) === u16(h, L.pcX) && u16(b, o + L.iY) === u16(h, L.pcY);
      if (tool && !out[tool] && (b[o + L.iWhere] === K.IW_ACTOR || b[o + L.iWhere] === K.IW_ITEM || feet)) out[tool] = i;   // (A bar lies at its feet: too long to carry)
    });
    return out;
  },
  // (Its effect: its state, and its parts (a window's glass, its shutters); not what the character knows of it, its
  //   PP_KNOWN and PP_FOUND: the character's knowledge kept in the portal, no actor's (S3's, not the act's))
  effect(m, S, P, c, h, L, K) {
    const q = dq0PortalAt(m, P.sn, ...P.door);
    return q ? [q.b[q.o + 3] & (K.PS_OPEN | K.PS_LOCKED | K.PS_BARRED | K.PS_BROKEN | K.PS_WRECKED), q.b[q.o + 8] & ~(K.PP_KNOWN | K.PP_FOUND)] : null;
  }
}, o);
const DOORS = portalGroup({
  name: 'dq0pardoor', cycles: 6000e6,
  what: 'the doors (wdoor.c, every actor\'s): seed 1\'s start, the door ahead (dq0allydoor\'s), each act its door as it wants it, the actor\'s tools its own',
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
  ]
});
// ---- "unlock" with no key that fits (one-path.md 5's divergence 6; the rewrite's step 3, one6, 2026-11-27): one meaning for
// every actor, a key if one fits, else its own lockpicks (a minute's picking, the referee's P_PICKLOCK), else refused
// (PO_NO_PICKS: no test, no time); the actor's lockpicks carried, then none (laid at the character's square: carried by nobody)
const UNLOCKS = portalGroup({
  name: 'dq0unlockact', cycles: 4000e6, by: 'one6',
  what: "unlock with no key that fits (the one door deed, every actor's: its key if one fits, else its lockpicks, else refused): seed 1's start, the door ahead locked, the kit's key made not to fit; the actor's lockpicks carried, then none carried",
  acts: [
    doorAct('unlock', 'unlock the door', 'PA_UNLOCK', { locked: 1 }, { variant: 'nokey', tool: 'picks', rig: RIG('P_PICKLOCK', 'pass'), den: ['wait 2 minutes', 'wait'] }),
    doorAct('unlock', 'unlock the door', 'PA_UNLOCK', { locked: 1 }, { variant: 'nopicks', tool: 'picks', rig: RIG('P_PICKLOCK', 'pass'), den: ['wait 2 minutes', 'wait'] }),
  ]
});
// ---- A portcullis's and a window's (wwin.c's, every actor's by wk.who; a window's shutters a door's, wdoor.c's): the door
// ahead made each as the act wants it (its kind, its square's tile, its parts), the winch on the actor's side or the far one
const PORTALS = portalGroup({
  name: 'dq0parportal', cycles: 6000e6,
  what: 'a portcullis and a window (wwin.c\'s, every actor\'s): seed 1\'s start, the door ahead made a portcullis (its winch the actor\'s side, or the far one) or a window (shutters, glass) as each act wants it',
  acts: [
    doorAct('wind', 'raise the portcullis', 'PA_RAISE', {}, { kind: 'portc', also: ['raised'], den: ['wait 1 minute', 'wait'] }),
    doorAct('heave', 'raise the portcullis', 'PA_RAISE', {}, { kind: 'portc', winch: 'far', also: ['raised'], rig: RIG('P_LIFT', 'pass'), den: ['wait 1 minute', 'wait'] }),
    doorAct('lower', 'lower the portcullis', 'PA_LOWER', { open: 1 }, { kind: 'portc' }),
    doorAct('bend', 'bend the bars', 'PA_BEND', {}, { kind: 'portc', also: ['bent'], rig: RIG('P_FORCE', 'pass'), den: ['wait 1 minute', 'wait'] }),
    doorAct('wopen', 'open the window', 'PA_OPEN', {}, { kind: 'window' }),
    doorAct('wshut', 'close the window', 'PA_CLOSE', { open: 1 }, { kind: 'window' }),
    doorAct('prise', 'lift the pane', 'PA_LIFT', { open: 1 }, { kind: 'window', den: ['wait 1 minute', 'wait'] }),
  ]
});

// ---- Things (things.c's, the character's; wthings.c's, wtake.c's, wfetch.c's, wdrag.c's an actor's errands, I_ROB's FE_*):
// seed 1's start, its things (the kit's dagger, cloak, sack and chest) as each act wants them, at the actor's feet, in its
// hand, worn, in the sack at its feet, the chest beside it with room beyond; the character's own hold and wear by its lead
// lines, an actor's set.  A beast's mouth its one hand for carrying (the take rule's FETCH_MOUTH, the hands invariant's):
// it takes, takes out and hands over; it wears nothing, puts nothing in a thing, drags nothing
const THING_KINDS = { dagger: 'KI_DAGGER', cloak: 'KI_CLOAK', sack: 'KI_SACK', chest: 'KI_CHEST', pack: 'KI_BACKPACK' };
const MOUTH = ['take', 'takeout', 'give', 'hold'];
const thingAct = (row, cmd, st, more = {}) => Object.assign({ row, cmd, st, applies: (type, r) => type !== 'beast' || !r.hands || (MOUTH.includes(row) && r.hands < 2 && !r.tool) }, more);
const fe = (name, f) => (K, P, c, j, h, L, at) => Object.assign({ kind: K[name] }, f(c.things, P));
const THINGS = {
  name: 'dq0parthing', cycles: 6000e6,
  what: 'things handled (things.c\'s, the character\'s; wthings.c\'s, wtake.c\'s, wfetch.c\'s, wdrag.c\'s an actor\'s errands): seed 1\'s start, the kit\'s dagger, cloak, sack and chest as each act wants them',
  pre: PORTAL_PRE,
  game: "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k dagger,cloak,chest -S /ram/s.sc",
  lead: ['drop the chest', 'drop the sack'], lead2: ['drop the chest', 'drop the sack', 'step south'],
  acts: [

    thingAct('put', 'put the dagger in the sack', { dagger: 'held', sack: 'feet' }, { intent: fe('I_PUT', T => ({ t: T.dagger, w1: T.sack, w2: 0 })) }),
    thingAct('takeout', 'take the dagger from the sack', { dagger: 'sack', sack: 'feet' }, { intent: fe('I_FETCH', (T, P) => ({ t: T.dagger, w1: P.here[0], w2: P.here[1] })) }),
    thingAct('give', 'give the dagger to the bandit', { dagger: 'held', other: 1 }, { intent: (K, P, c) => ({ kind: K.I_GIVE, t: c.things.dagger, b: c.recv + 1 }), rig: RIG('P_PERSUADE', 'pass') }),   // (A gift
    //   to a bandit beside it, every giver's: the world's test (one17c's), the giver's Persuasion at the receiver's welcome)
    thingAct('take', 'take the dagger', { dagger: 'feet' }, { intent: fe('I_FETCH', (T, P) => ({ t: T.dagger, w1: P.here[0], w2: P.here[1] })) }),
    thingAct('hold', 'hold the cloak', { cloak: 'carried', dagger: 'feet', pack: 'worn' }, { intent: fe('I_HOLD', T => ({ t: T.cloak })) }),   // (Carried: in
    //   the pack on its back, the character's as its kit has it; an actor's the character's pack, made its own, worn: one8's)
    thingAct('don', 'wear the cloak', { cloak: 'held' }, { intent: fe('I_DON', T => ({ t: T.cloak })) }),
    thingAct('doff', 'take off the cloak', { cloak: 'worn' }, { intent: fe('I_DOFF', T => ({ t: T.cloak })), norm: { cloak: v => v === 'worn' ? v : 'off' } }),
    thingAct('drag', 'push the chest', { chest: 'beside' }, { intent: fe('I_DRAG', T => ({ t: T.chest, w2: 0 })), rig: RIG('P_FORCE', 'pass') }),
    // (Ac5's way, two levels (one9's): the dagger put in the sack, the sack tied shut in the pack on its back, the pack
    //   closed: the pack opened, then the sack, the sack tied shut again first, then the pack; its own, every actor's.  A
    //   sack in a chest lying closed is no cell: what's in a closed thing lying is not perceived, the character names none
    //   of it (S1, the chooser's H17), an actor's mind none either)
    thingAct('drop', 'drop the cloak', { cloak: 'held' }, { intent: fe('I_DROP', () => ({})) }),   // (Let fall: the drop row, every
    //   actor's, one9's: the character's a tenth, an actor's none before; I_DROP's what it holds but a weapon or a light)
    thingAct('put', 'put the dagger in the sack', { dagger: 'held', sack: 'carried', pack: 'worn' }, { variant: 'way2', closed: ['sack', 'pack'], intent: fe('I_PUT', T => ({ t: T.dagger, w1: T.sack, w2: 0 })) }),
    // (Ac5's way for every getting out (one10's, P3): the cloak held, then worn, from the pack on its back, the pack closed:
    //   the pack opened, the cloak got out, the pack closed again, every actor's; the character's refused before ("The backpack
    //   is closed."), an actor's I_HOLD reached through the lid.  A beast's mouth opens no lid (B8): refused, no time)
    thingAct('hold', 'hold the cloak', { cloak: 'carried', dagger: 'feet', pack: 'worn' }, { variant: 'shut', closed: ['pack'], applies: type => type !== 'beast', intent: fe('I_HOLD', T => ({ t: T.cloak })) }),
    thingAct('don', 'wear the cloak', { cloak: 'carried', pack: 'worn' }, { variant: 'shut', closed: ['pack'], intent: fe('I_DON', T => ({ t: T.cloak })) }),
  ],
  // (The place: the character's square; an actor's beside it (spot), and a way (v) the chest lies from each with a square
  //   beyond it, every one of them floor)
  find(m, h, L, K, at, named, gi) {
    const px = u16(h, L.pcX), py = u16(h, L.pcY), sn = h[L.pcSn], fl = (x, y) => [1, 4].includes(tileAt(m, sn, x, y));
    const [ax, ay] = gi ? [px, py - 1] : [px, py];   // (The actor's square: the character's at the start; an actor's the same, the character a step south of it)
    for (let v = 0; v < 4; v++) {
      const sq = [[ax + DX[v], ay + DY[v]], [ax + 2 * DX[v], ay + 2 * DY[v]]];
      if (sq.every(([x, y]) => fl(x, y) && !(x === px && y === py))) return { sn, pc: [px, py], spot: [ax, ay], spotFace: 0, v };
    }
    return null;
  },
  kit(m, h, L, K) {                              // (The character's own, on it or lying by it: by what holds each at the last)
    const out = {}, pcs = h[L.pcSn], px = u16(h, L.pcX), py = u16(h, L.pcY);
    store(m, L, (i, b, o) => {
      const name = Object.keys(THING_KINDS).find(n => K[THING_KINDS[n]] === b[o + L.iKind]);
      if (!name || out[name]) return;
      let [rb, ro] = [b, o];
      for (let n = 0; rb[ro + L.iWhere] === K.IW_ITEM && n < 6; n++) [rb, ro] = itemAt(m, L, u16(rb, ro + L.iX));
      const w = rb[ro + L.iWhere], by = w === K.IW_SQUARE && rb[ro + L.iSn] === pcs && Math.abs(u16(rb, ro + L.iX) - px) <= 1 && Math.abs(u16(rb, ro + L.iY) - py) <= 1;
      if ((w === K.IW_ACTOR && rb[ro + L.iX] === 0) || by) out[name] = i;
    });
    return out;
  },
  // (Each thing as the act wants it, at the actor's place: the character's lying ones (its held and worn its lead lines'), an
  //   actor's all; the rest of them lying at the other's feet (the character's an actor's, an actor's the character's), the
  //   bandit given a gift beside the giver (the give cell's: the character's beside it, an actor's a square its way v, another
  //   bandit; indifferent, as the world takes any receiver to another actor, one17c's)
  set(m, S, P, c, h, L, K, at) {
    const pc = c.type === 'pc', T = S.kit[pc ? 0 : 1], here = pc ? P.pc : P.spot, other = pc ? P.spot : P.pc;
    const did = pc ? 0 : u16(h, at(c.k) + L.aDid), st = c.act.st;
    P.here = here;
    c.things = T;
    if (st.other) {                             // (The one given to: a bandit beside it, indifferent, its mind quiet)
      const k = c.recv = pc ? S.kk[0].folk : c.k === S.k.folk ? S.k.ally : S.k.folk;
      if (k !== undefined && k !== c.k) {
        const o = at(k), Rr = dq0Rec(m), q = Rr.at(h[o + L.aDen]), [x, y] = pc ? P.spot : [P.spot[0] + DX[P.v], P.spot[1] + DY[P.v]];
        w16(h, o + L.aX, x); w16(h, o + L.aY, y); h[o + L.aSn] = P.sn; h[o + L.aPos] = K.POS_STANDING; h[o + L.aDoing] = K.DO_WAIT; h[o + L.aState] = 1;
        h[o + L.aAttitude] = Rr.mem[q + Rr.ATTITUDE] = K.AT_INDIFFERENT;   // (Indifferent, as its comment had it: AT_FRIENDLY till one17c,
        //   the gift's test the minds' then, the character's alone; an actor's to another actor now, at an indifferent one's steps)
        Rr.mem[q + Rr.X] = x & 255; Rr.mem[q + Rr.X + 1] = x >> 8; Rr.mem[q + Rr.Y] = y & 255; Rr.mem[q + Rr.Y + 1] = y >> 8; Rr.mem[q + Rr.SN] = P.sn;
        w32(h, o + L.aReady, (u32(h, L.now) + 9000) >>> 0);
        h[L.denSeq] = h[L.denSeq] + 1 & 255;
        parityFree(m, L, K, u16(h, o + L.aDid), [], P);
      }
    }
    for (const [name, i] of Object.entries(T)) {
      const ti = itemAt(m, L, i), want = st[name];
      if (!ti || (name === 'pack' && !want)) continue;   // (The pack only where the act names it: the character's on its back)
      const [b, o] = ti;
      if (pc) {                                 // (The character's: its lying things laid; the rest as its lines left them)
        if (want === 'feet') lay(b, o, L, K, P.sn, ...here);
        else if (want === 'beside') lay(b, o, L, K, P.sn, here[0] + DX[P.v], here[1] + DY[P.v]);
        else if (want === 'sack') { b[o + L.iWhere] = K.IW_ITEM; w16(b, o + L.iX, T.sack); b[o + L.iFlags] &= ~6; }
        else if (want === 'held' && c.act.variant === 'way2' && !(b[o + L.iFlags] & 2)) { b[o + L.iWhere] = K.IW_ACTOR; w16(b, o + L.iX, 0); b[o + L.iSn] = 0; b[o + L.iFlags] = (b[o + L.iFlags] & ~4) | 2; }   // (In its main hand, as a take leaves it)
        else if (want === 'carried' && (c.act.variant === 'way2' || c.act.variant === 'shut') && T.pack) { b[o + L.iWhere] = K.IW_ITEM; w16(b, o + L.iX, T.pack); w16(b, o + L.iY, 0); b[o + L.iFlags] &= ~6; }
        else if (want === undefined && (b[o + L.iWhere] === K.IW_DEN || (b[o + L.iWhere] === K.IW_SQUARE && name !== 'chest' && name !== 'sack'))) lay(b, o, L, K, P.sn, ...here);
        continue;
      }
      if (want === 'held') holdBy(b, o, L, K, did);
      else if (want === 'worn') { holdBy(b, o, L, K, did); b[o + L.iFlags] = (b[o + L.iFlags] & ~2) | 4; }
      else if (want === 'carried' && T.pack) { b[o + L.iWhere] = K.IW_ITEM; w16(b, o + L.iX, T.pack); w16(b, o + L.iY, 0); b[o + L.iFlags] &= ~6; }
      else if (want === 'feet') lay(b, o, L, K, P.sn, ...here);
      else if (want === 'beside') lay(b, o, L, K, P.sn, here[0] + DX[P.v], here[1] + DY[P.v]);
      else if (want === 'sack') { b[o + L.iWhere] = K.IW_ITEM; w16(b, o + L.iX, T.sack); b[o + L.iFlags] &= ~6; }
      else if (name === 'chest') lay(b, o, L, K, P.sn, other[0] + DX[P.v], other[1] + DY[P.v]);   // (Out of its way: the other's beside)
      else lay(b, o, L, K, P.sn, ...other);
    }
    for (const name of ['sack', 'pack']) { const ti = itemAt(m, L, T[name]); if (ti) ti[0][ti[1] + L.iShut] = (c.act.closed || []).includes(name) ? 1 : 0; }   // (Closed as the act
    //   wants it, tied, its flap down; else open)
    if (!pc) parityFree(m, L, K, did, Object.values(T), P);
    if (!pc && st.cloak === 'held') store(m, L, (i, b, o) => {   // (Its own cloak, worn, taken off: one of a kind worn at once, its don the act's)
      if (b[o + L.iKind] === K.KI_CLOAK && b[o + L.iWhere] === K.IW_DEN && (b[o + L.iOwner] | b[o + L.iHide] << 8) === did && (b[o + L.iFlags] & 4)) lay(b, o, L, K, P.sn, ...other);
    });
  },
  // (Each thing's place as its actor has it: held, worn, carried, in the sack, at its feet, lying a way off it (dx, dy), or
  //   another's (the one given to's): the same act the same places, whoever does it)
  effect(m, S, P, c, h, L, K, at) {
    const pc = c.type === 'pc', T = S.kit[pc ? 0 : 1], here = pc ? P.pc : P.spot, did = pc ? 0 : u16(h, at(c.k) + L.aDid), out = {};
    const whose = (b, o) => b[o + L.iWhere] === K.IW_ACTOR ? (pc && b[o + L.iX] === 0 ? 'me' : 'other') : b[o + L.iWhere] === K.IW_DEN ? ((b[o + L.iOwner] | b[o + L.iHide] << 8) === did && !pc ? 'me' : 'other') : null;
    for (const [name, i] of Object.entries(T)) {
      if (!(name in c.act.st)) continue;          // (The act's own things alone)
      const ti = itemAt(m, L, i);
      if (!ti) continue;
      let [b, o] = ti, how = '';
      const f = b[o + L.iFlags];
      for (let n = 0; b[o + L.iWhere] === K.IW_ITEM && n < 6; n++) {
        const up = u16(b, o + L.iX);
        how = how || (up === T.sack ? 'sack' : 'in');
        [b, o] = itemAt(m, L, up);
      }
      const w = whose(b, o);
      if (w) out[name] = (w === 'me' ? '' : 'other:') + (how || (f & 4 ? 'worn' : f & 2 ? 'held' : 'carried'));   // (Carried: on it, in nothing, its own pack's or belt's)
      else if (b[o + L.iWhere] === K.IW_SQUARE) {
        const dx = u16(b, o + L.iX) - here[0], dy = u16(b, o + L.iY) - here[1];
        out[name] = (how ? how + '@' : '') + (dx || dy ? 'lying ' + dx + ',' + dy : 'feet');
      } else out[name] = 'where ' + b[o + L.iWhere];
      if (c.act.norm && c.act.norm[name]) out[name] = c.act.norm[name](out[name]);   // (Where the act's rule leaves it as the actor's hands allow: taken off)
      if ((c.act.closed || []).includes(name)) out[name] += (ti[0][ti[1] + L.iShut] & 1 ? ' closed' : ' open');   // (Closed again after: left as found)
    }
    return out;
  }
};

// ---- A lid (things.c's s_shut_work and its reach, the character's; wfight.c's den_pry, an actor's reach into a box, the
// take rule's): the dagger taken from the case lying at the actor's feet, the case shut as the act wants it (closed; locked,
// its key the actor's; locked, its lockpicks; locked, neither), every actor's take from it: its lid opened, unlocked, picked
// or forced on the way (the lid, lidkey, lidpick and lidforce rows)
const LID_KINDS = { dagger: 'KI_DAGGER', case: 'KI_CASE', key: 'KI_KEY', picks: 'KI_LOCKPICKS' };
const lidAct = (row, shut, tool, more = {}) => Object.assign({ row, cmd: 'take the dagger from the case', shut, tool, st: { dagger: 'case', case: 'feet' },
  intent: (K, P, c) => ({ kind: K.I_FETCH, t: c.things.dagger, w1: P.here[0], w2: P.here[1] }) }, more);
const LIDS = Object.assign({}, THINGS, {
  name: 'dq0parlid2', cycles: 5000e6,
  what: 'a lid (things.c\'s, the character\'s reach; wfight.c\'s den_pry, an actor\'s): the dagger taken from the case at the actor\'s feet, the case closed, locked (its key the actor\'s), locked (its lockpicks), locked (neither)',
  game: "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k 'case,iron key,lockpicks,dagger' -S /ram/s.sc",
  lead: ['drop the case'], lead2: ['drop the case', 'step south'],
  acts: [
    lidAct('lid', 1, null),
    lidAct('lidkey', 3, 'key'),
    lidAct('lidpick', 3, 'picks', { rig: RIG('P_PICKLOCK', 'pass'), den: ['wait 2 minutes'] }),
    lidAct('lidforce', 3, null, { rig: RIG('P_FORCE', 'pass') }),
  ],
  kit(m, h, L, K) {
    const out = {}, pcs = h[L.pcSn], px = u16(h, L.pcX), py = u16(h, L.pcY);
    store(m, L, (i, b, o) => {
      const name = Object.keys(LID_KINDS).find(n => K[LID_KINDS[n]] === b[o + L.iKind]);
      if (!name || out[name]) return;
      let [rb, ro] = [b, o];
      for (let n = 0; rb[ro + L.iWhere] === K.IW_ITEM && n < 6; n++) [rb, ro] = itemAt(m, L, u16(rb, ro + L.iX));
      const w = rb[ro + L.iWhere], by = w === K.IW_SQUARE && rb[ro + L.iSn] === pcs && Math.abs(u16(rb, ro + L.iX) - px) <= 1 && Math.abs(u16(rb, ro + L.iY) - py) <= 1;
      if ((w === K.IW_ACTOR && rb[ro + L.iX] === 0) || by) out[name] = i;
    });
    return out;
  },
  // (The case at the actor's feet, shut as the act wants it (IS_CLOSED, IS_LOCKED; its lock IS_LOCK), the dagger in it; the
  //   tool the act wants the actor's (an actor's held; the character's carried, the other made to fit nothing, or laid by
  //   the other)
  set(m, S, P, c, h, L, K, at) {
    const pc = c.type === 'pc', T = S.kit[pc ? 0 : 1], here = pc ? P.pc : P.spot, other = pc ? P.spot : P.pc;
    const did = pc ? 0 : u16(h, at(c.k) + L.aDid);
    P.here = here;
    c.things = T;
    if (!S.keyId) { const k = itemAt(m, L, T.key); if (k) S.keyId = [k[0][k[1] + L.iSize], k[0][k[1] + L.iThick]]; }
    for (const [name, i] of Object.entries(T)) {
      const ti = itemAt(m, L, i);
      if (!ti) continue;
      const [b, o] = ti;
      if (name === 'case') { lay(b, o, L, K, P.sn, ...here); b[o + L.iShut] = c.act.shut | 4; continue; }
      if (name === 'dagger') { b[o + L.iWhere] = K.IW_ITEM; w16(b, o + L.iX, T.case); b[o + L.iFlags] &= ~6; continue; }
      const want = c.act.tool === name;
      if (name === 'key' && S.keyId) { b[o + L.iSize] = want ? S.keyId[0] : S.keyId[0] ^ 0x55; b[o + L.iThick] = S.keyId[1]; }   // (Its key: the case's, else one that fits nothing)
      if (pc) { if (name === 'picks' && !want) lay(b, o, L, K, P.sn, ...other); else if (name === 'picks' && b[o + L.iWhere] === K.IW_SQUARE) { b[o + L.iWhere] = K.IW_ACTOR; b[o + L.iX] = 0; b[o + L.iX + 1] = 0; b[o + L.iFlags] &= ~6; } continue; }
      if (want) holdBy(b, o, L, K, did);
      else lay(b, o, L, K, P.sn, ...other);
    }
    if (!pc) parityFree(m, L, K, did, Object.values(T), P);
    if (!pc) store(m, L, (i, b, o) => {           // (Its own keys and lockpicks (a bandit's purse's) laid by the other: the act's tools alone its own)
      if ((b[o + L.iKind] !== K.KI_LOCKPICKS && b[o + L.iKind] !== K.KI_KEY) || Object.values(T).includes(i)) return;
      let [rb, ro] = [b, o];
      for (let n = 0; rb[ro + L.iWhere] === K.IW_ITEM && n < 6; n++) [rb, ro] = itemAt(m, L, u16(rb, ro + L.iX));
      if (rb[ro + L.iWhere] === K.IW_DEN && (rb[ro + L.iOwner] | rb[ro + L.iHide] << 8) === did) lay(b, o, L, K, P.sn, ...other);
    });
  },
  effect(m, S, P, c, h, L, K, at) {
    const T = S.kit[c.type === 'pc' ? 0 : 1], cs = itemAt(m, L, T.case);
    const e = THINGS.effect.call(this, m, S, P, Object.assign({}, c, { act: Object.assign({}, c.act, { st: { dagger: 1 } }) }), h, L, K, at);
    e.case = cs ? cs[0][cs[1] + L.iShut] & 0x0B : null;   // (Its lid's state: closed, locked, burst)
    return e;
  }
});

// ---- Lights (things.c's light and s_fill, the character's; wlink.c's den_light and things.c's s_den_fill, an actor's: the
// kindle, douse and fill rows): seed 1's start (its cell lit by a sconce and daylight).
// (One11's, the one light verb, 2026-11-30: every actor's light the character's things as its kit has them, so the reach is
//   the same: the pack on its back its own, worn, the tinderbox in it (its fire-maker got out and held as it lights, put
//   back as it's lit: B5), the torch in its hand, the spare torch; a lantern and a flask of oil for the filling.  Each
//   cell's variant: none, the torch lit by its tinderbox, its tries the act's long task (the slot: its time to its end,
//   task); flame, from the spare lit lying at its feet (one kindle's time, no test); shut, the torch in the pack closed
//   on its back, lit from the spare at its feet (its way opened and closed again, Ac5).  By the steps (reach: the
//   character's reach told step by step, its tries made: -J's lump makes none)
const LIGHT_KINDS = { torch: 'KI_TORCH', pack: 'KI_BACKPACK', tinder: 'KI_TINDERBOX', lantern: 'KI_LANTERN', flask: 'KI_OIL' };
const lightAct = (row, cmd, more = {}) => Object.assign({ row, cmd, fromNow: true, task: true, intent: K => ({ kind: K.I_LIGHT, a: 1, b: 0 }) }, more);   // (b 0: lit wherever, the character's command's
const LIGHTS = {
  name: 'dq0parlight', cycles: 6000e6, reach: true,
  what: 'lights (things.c\'s light and s_fill, the character\'s; wlink.c\'s den_light and things.c\'s s_den_fill, an actor\'s: the kindle, douse, fill rows): seed 1\'s start, each actor with the character\'s things as its kit has them (its pack, worn, a tinderbox in it; a torch in hand and a spare; a lantern and a flask of oil), the torch lit by the tinderbox, lit from the spare lit at its feet, lit from it out of the pack closed on its back; put out; the lantern filled',
  pre: PORTAL_PRE,
  game: "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k lantern -S /ram/s.sc",
  lead: [], lead2: ['step south', 'douse the torch'],
  acts: [
    lightAct('kindle', 'light the torch', { pcLead: ['douse the torch'], rig: RIG('P_GROPE', 'pass'), den: ['wait 1 minute'] }),
    { row: 'douse', cmd: 'douse the torch', lit: 1, intent: K => ({ kind: K.I_LIGHT, a: 0, b: 0 }) },
    lightAct('kindle', 'light the torch', { variant: 'flame', task: false, spare: 'lit' }),
    lightAct('kindle', 'light the torch', { variant: 'shut', task: false, spare: 'lit', closed: true }),
    lightAct('fill', 'fill the lantern', { fill: true, den: ['wait 1 minute'], intent: K => ({ kind: K.I_LIGHT, a: 2, b: 0 }) }),   // (The
    //   lantern and its flask each in a hand: the filling's own time, the fill row's; its fuel moved at its end)
  ],
  find: THINGS.find,
  // (The character's things as its kit has them, each game's: by kind, on it (or in what it carries))
  kit(m, h, L, K) {
    const out = {};
    for (const [name, kind] of Object.entries(LIGHT_KINDS)) {
      store(m, L, (i, b, o) => {
        if (b[o + L.iKind] !== K[kind] || (out[name] && name !== 'torch')) return;
        let [rb, ro] = [b, o];
        for (let k = 0; rb[ro + L.iWhere] === K.IW_ITEM && k < 6; k++) [rb, ro] = itemAt(m, L, u16(rb, ro + L.iX));
        if (rb[ro + L.iWhere] !== K.IW_ACTOR) return;
        if (name === 'torch') { if (b[o + L.iFlags] & 2) out.torch = i; else out.spare = i; return; }
        out[name] = i;
      });
    }
    return out;
  },
  set(m, S, P, c, h, L, K, at) {
    const pc = c.type === 'pc', T = S.kit[pc ? 0 : 1], a = c.act, here = pc ? P.pc : P.spot, did = pc ? 0 : u16(h, at(c.k) + L.aDid);
    const it = n => itemAt(m, L, n), mine = (b, o, f, hand = 1) => {   // (Its own, f its flags: held 2 (in hand, the left 1, the
      if (pc) { b[o + L.iWhere] = K.IW_ACTOR; w16(b, o + L.iX, 0); b[o + L.iSn] = f & 2 ? hand : 0; b[o + L.iFlags] = (b[o + L.iFlags] & ~6) | f; }   //   right 2), worn 4; the character's IW_ACTOR)
      else { holdBy(b, o, L, K, did); b[o + L.iFlags] = (b[o + L.iFlags] & ~6) | f; }
    };
    const inPack = (b, o) => { b[o + L.iWhere] = K.IW_ITEM; w16(b, o + L.iX, T.pack); w16(b, o + L.iY, 0); b[o + L.iFlags] &= ~6; };
    c.things = T;
    c.torch = a.fill ? T.lantern : T.torch;
    if (!pc) {                                    // (The actor's own lights and fire-makers laid by the character: the kit's alone its own)
      store(m, L, (i, b, o) => {
        const kd = b[o + L.iKind];
        if (kd !== K.KI_TORCH && kd !== K.KI_TINDERBOX && kd !== K.KI_LANTERN) return;
        let [rb, ro] = [b, o];
        for (let k = 0; rb[ro + L.iWhere] === K.IW_ITEM && k < 6; k++) [rb, ro] = itemAt(m, L, u16(rb, ro + L.iX));
        if (rb[ro + L.iWhere] === K.IW_DEN && (rb[ro + L.iOwner] | rb[ro + L.iHide] << 8) === did) { lay(b, o, L, K, P.sn, ...P.pc); b[o + L.iFlags] &= ~1; }
      });
      parityFree(m, L, K, did, Object.values(T), P);
    }
    for (const name of ['pack', 'tinder', 'torch', 'spare', 'lantern', 'flask']) {
      const t = T[name] && it(T[name]);
      if (!t) continue;
      const [b, o] = t;
      if (name === 'pack') { mine(b, o, 4); b[o + L.iShut] = a.closed ? 1 : 0; }
      else if (name === 'flask' && a.fill) {      // (In its other hand (a beast's mouth holds one thing: at its feet), its lamp
        if (c.type === 'beast') lay(b, o, L, K, P.sn, ...here); else mine(b, o, 2, 2);   //   oil a pint again: each cell its own)
        store(m, L, (i, ob, oo) => { if (ob[oo + L.iKind] === K.KI_LAMP_OIL && ob[oo + L.iWhere] === K.IW_ITEM && u16(ob, oo + L.iX) === T.flask) { w16(ob, oo + L.iFuel, 360); ob[oo + L.iQty] = 1; } });
      } else if (name === 'tinder' || name === 'flask') inPack(b, o);
      else if (name === 'torch') {
        if (a.fill) lay(b, o, L, K, P.sn, ...(pc ? P.spot : P.pc));   // (Out of the way: a filling's hands its lantern's and its flask's)
        else if (a.closed || a.inpack) inPack(b, o);
        else mine(b, o, 2);
        b[o + L.iFlags] = (b[o + L.iFlags] & ~1) | (a.lit ? 1 : 0);
      } else if (name === 'spare') {
        if (a.spare === 'lit') { lay(b, o, L, K, P.sn, ...here); b[o + L.iFlags] |= 1; }
        else if (a.spare === 'away') { lay(b, o, L, K, P.sn, ...(pc ? P.spot : P.pc)); b[o + L.iFlags] &= ~1; }   // (By the other: none to choose)
        else { inPack(b, o); b[o + L.iFlags] &= ~1; }
      } else if (name === 'lantern') {
        if (a.fill) { mine(b, o, 2); w16(b, o + L.iFuel, 300); }   // (An hour burnt: room for a sixth of a pint)
        else inPack(b, o);
        b[o + L.iFlags] &= ~1;
      }
    }
  },
  // (Its effect: the light worked lit or out (its fuel, a filling's), where its tinderbox is, the pack open or closed, the
  //   flask's oil)
  effect(m, S, P, c, h, L, K, at) {
    const T = S.kit[c.type === 'pc' ? 0 : 1], n = c.torch, t = n && itemAt(m, L, n), out = {};
    if (!t) return { torch: 'none' };
    out.light = t[0][t[1] + L.iFlags] & 1 ? 'lit' : 'out';
    if (c.act.fill) {
      out.fuel = u16(t[0], t[1] + L.iFuel);
      let oil = 0;
      store(m, L, (i, b, o) => { if (b[o + L.iKind] === K.KI_LAMP_OIL && b[o + L.iWhere] === K.IW_ITEM && u16(b, o + L.iX) === T.flask) oil = u16(b, o + L.iFuel); });
      out.oil = oil;
    }
    const where = n2 => { const q = n2 && itemAt(m, L, n2); return !q ? 'none' : q[0][q[1] + L.iWhere] === K.IW_ITEM ? (u16(q[0], q[1] + L.iX) === T.pack ? 'pack' : 'in') : q[0][q[1] + L.iFlags] & 2 ? 'held' : 'other'; };
    out.tinder = where(T.tinder);
    if (c.act.fill) out.flask = where(T.flask);
    const pk = T.pack && itemAt(m, L, T.pack);
    if (pk) out.pack = pk[0][pk[1] + L.iShut] & 1 ? 'closed' : 'open';
    out.at = where(n);
    return out;
  }
};

// ---- dq0lightact (one11's, the one light verb, 2026-11-30): the character and a bandit (folk, an ally; a beast refused by the
// act table's hands, B8) light the same torch out of the pack on their backs, open and closed, from a lit torch at their
// feet, and put it out, by the same rules and time: the torch got out by the hold (its reach; its way opened and closed
// again, Ac5), lit with one kindle's time, no test; put out, the douse row's.  dq0parlight's machinery (its tinderbox's
// tries the kindle cell's there)
const LIGHTACT = Object.assign({}, LIGHTS, {
  name: 'dq0lightact', by: 'one11', cycles: 5000e6,
  what: 'the character and a bandit light a torch out of the pack on their backs, open and closed, from a lit torch at their feet, and put it out (things.c\'s light, wlink.c\'s den_light: one light verb, every actor\'s)',
  acts: [
    lightAct('kindle', 'light the torch', { variant: 'pack', task: false, inpack: true, spare: 'lit' }),
    lightAct('kindle', 'light the torch', { variant: 'shutpack', task: false, inpack: true, closed: true, spare: 'lit' }),
    { row: 'douse', cmd: 'douse the torch', lit: 1, spare: 'away', intent: K => ({ kind: K.I_LIGHT, a: 0, b: 0 }) },
  ]
});

// ---- Search and hide (dq0w.c's door_work begun and s_hid_op, the character's; wsearch.c's den_search and hid_op, an
// actor's: the search, hide, conceal, sniff and track rows): seed 1's start, the kit's dagger hidden at the actor's feet
// (its hiding 2) for a search; the actor hiding itself, unwatched; a thing concealed, a trace sniffed or followed: no
// intent of an actor's does those (a robber's stash its home's, wthings.c's; a hunter's sniff its step's, wtrscent.c's)
const SEARCH = {
  name: 'dq0parsearch', cycles: 4000e6,
  what: 'search and hide (dq0w.c\'s, the character\'s; wsearch.c\'s and hid_op, an actor\'s): seed 1\'s start, the kit\'s dagger hidden at the actor\'s feet for a search; the actor hiding itself; concealing, sniffing and tracking',
  pre: PORTAL_PRE,
  game: "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k dagger -S /ram/s.sc",
  lead: ['drop the dagger'], lead2: ['drop the dagger', 'step south'],
  acts: [
    { row: 'search', cmd: 'search', hidden: true, rig: RIG('P_SEARCH', 'pass'), intent: (K, P) => ({ kind: K.I_TAKE, a: K.TW_SEARCH, b: 0, w1: P.here[0], w2: P.here[1], t: 0 }), den: ['wait 2 minutes'] },
    { row: 'hide', cmd: 'hide', intent: K => ({ kind: K.I_RISE, w1: K.POS_HIDE | K.HD_IN }) },
    { row: 'conceal', cmd: 'hide the dagger', rig: RIG('P_CONCEAL', 'pass'), intent: null, path: false },
    { row: 'sniff', cmd: 'sniff', intent: null, path: false },
    { row: 'track', cmd: 'track', intent: null, path: false },
  ],
  find: THINGS.find,
  kit(m, h, L, K) {
    const out = {}, pcs = h[L.pcSn], px = u16(h, L.pcX), py = u16(h, L.pcY);
    store(m, L, (i, b, o) => {
      if (b[o + L.iKind] !== K.KI_DAGGER || out.dagger) return;
      if (b[o + L.iWhere] === K.IW_SQUARE && b[o + L.iSn] === pcs && Math.abs(u16(b, o + L.iX) - px) <= 1 && Math.abs(u16(b, o + L.iY) - py) <= 1) out.dagger = i;
    });
    return out;
  },
  // (The dagger at the actor's feet, hidden (I_HIDDEN, its hiding 2) for a search, else lying plain; the actor unhidden)
  set(m, S, P, c, h, L, K, at) {
    const pc = c.type === 'pc', here = pc ? P.pc : P.spot, T = S.kit[pc ? 0 : 1], t = itemAt(m, L, T.dagger);
    P.here = here;
    if (t) { const [b, o] = t; lay(b, o, L, K, P.sn, ...here); b[o + L.iFlags] = (b[o + L.iFlags] & ~(8 | 0x20)) | (c.act.hidden ? 8 : 0x20); b[o + L.iHide] = c.act.hidden ? 2 : 0; }   // (Hidden and not known to the character, dq0srchact's; else known, lying plain)
    if (!pc) { const o = at(c.k); if (h[o + L.aState] > 1) h[o + L.aState] = 1; parityFree(m, L, K, u16(h, o + L.aDid), [], P); }
  },
  // (Its effect: the dagger's (hidden, found and known, lying, taken) and the actor's own hiding)
  effect(m, S, P, c, h, L, K, at) {
    const pc = c.type === 'pc', T = S.kit[pc ? 0 : 1], t = itemAt(m, L, T.dagger), out = {};
    if (t) { const [b, o] = t, f = b[o + L.iFlags]; out.dagger = (b[o + L.iWhere] === K.IW_SQUARE ? 'lying' : 'taken') + (f & 8 ? ' hidden ' + b[o + L.iHide] : '') + (f & 0x20 ? ' known' : ''); }
    out.hid = pc ? (h[L.pcBody + L.aState] > 1 ? 'hidden' : '') : h[at(c.k) + L.aState] > 1 ? 'hidden' : '';
    return out;
  }
};

// ---- Digging and building (par2, 2026-11-26: dq0w.c's start_dig and dig_on, the character's spells, and wdig.c's
// s_den_dig, an actor's I_KIT KT_DIG, each the one dig_spell; wbuild.c's s_build, every actor's: the character's "hang the
// door" and "wall up", an actor's I_KIT KT_BUILD): seed 1's start, the character at its cell's door (dq0pardoor's place,
// the door south of it), an actor on the same square (the character a step back, north of it); the door made as the act
// wants it (broken down, or secret: a wall it seems), the square east of the place as it wants it (rubble, the rock, a
// passage with the spoil of its own digging or rubble beyond it), its hole's record (DUG) cleared; the rock poor (shale)
// for the roof, the stratum's datum set deeper; the act's tool the actor's own (the kit's pick or hammer, carried, not
// held, as the character carries its kit), a burrower its claws (kinds.txt's ways d: the giant rat's, as its mind
// posts it, DG_CLAWS; its means the act table's dig row doesn't name: OPEN.md's, the user's rule to come).  An actor's
// spell posted a line apart, its long task the hub's dtask (one2's, 2026-11-26: the one-path plan's step 2, OP3), the
// spell before it taken as done (its slot's end, and the world's soonest, t_end, made now: the world ends it, its feet
// reckoned, before the next post; a spell's ten minutes not waited out); the hub's dig_t, the spell's start, set back
// a spell before (the mind's second post reckoned it)
const HL = require(path.join(ROOT, 'games', 'dq0', 'hubgen.js')).load();
const CK_ELEV = HL.off('chunk', 'elev'), CACHE0 = HL.C['CACHE_BANK (0)'], CSLOT_SIZE = HL.size('cslot'), CSLOT_AT = HL.off('wrec', 'cslot'), WORLD_BANK = HL.C.WORLD_BANK;
// Square x, y of stratum sn in the live chunk cache, the scene's copy: { b its bank, i its tile's byte }, or null
function sqAt(m, sn, x, y) {
  const w = m.dq0.bank(WORLD_BANK), st = stratumRec(m, sn);
  if (!w || !st) return null;
  const ox = x - st.x0, oy = y - st.y0;
  for (let k = 0; k < 24; k++) {
    const s = CSLOT_AT + k * CSLOT_SIZE, b = m.dq0.bank(CACHE0 + Math.floor(k / 3));
    if (w[s] && b && w[s + 1] === sn && (w[s + 2] | w[s + 3] << 8) === ox >> 5 && (w[s + 4] | w[s + 5] << 8) === oy >> 5) return { b, i: (k % 3) * CHUNK_SIZE + CK_TILE + (oy & 31) * 32 + (ox & 31) };
  }
  return null;
}
const setTile = (m, sn, [x, y], t) => { const q = sqAt(m, sn, x, y); if (!q) throw new Error('no square ' + [x, y]); q.b[q.i] = (q.b[q.i] & 0xF0) | t; };
// Each change record of stratum sn's square x, y whose link is the one given (world.h's DUG ...): fn (its bank, its offset)
function changesAt(m, L, sn, [x, y], link, fn) {
  const wb = m.dq0.bank(L.worldBank), cper = Math.floor(0x2000 / L.chPage);
  for (let p = 0; wb && p < L.ncpages; p++) {
    const q = L.wCpage + p * L.cpSize, b = wb[q + L.cpUsed] ? m.dq0.bank(L.chBank0 + Math.floor(p / cper)) : null;
    for (let i = 0; b && i < wb[q + L.cpN]; i++) {
      const o = (p % cper) * L.chPage + i * L.chSize;
      if (b[o + L.chSn] === sn && u16(b, o + L.chX) === x && u16(b, o + L.chY) === y && b[o + L.chLink] === link) fn(b, o);
    }
  }
}
// Stratum sn's datum (its floor's depth, feet: world.h's struct stratum) in the world's own copy of the strata (chunk.c's
// strata, the slot's: its main RAM's, by its label, the scene's copy), set to v if given
const ST_SIZE = HL.size('stratum'), ST_DATUM = HL.off('stratum', 'datum');
let WLBL = null;
const wlab = n => parseInt(new RegExp('^al ([0-9A-F]+) \\._' + n + '$', 'm').exec(WLBL || (WLBL = fs.readFileSync(path.join(ROOT, 'obj', 'games', 'dq0w', 'dq0w.lbl'), 'latin1')))[1], 16);
function datumOf(m, h, L, sn, v) {
  const ram = m.taskRam[h[L.task + 1]], o = wlab('strata') + (sn & ram[wlab('smask')]) * ST_SIZE + ST_DATUM;
  if (v !== undefined) { ram[o] = v & 255; ram[o + 1] = v >> 8 & 255; }
  return (ram[o] | ram[o + 1] << 8) << 16 >> 16;
}
const DOOR_ST = K => K.PS_OPEN | K.PS_LOCKED | K.PS_BARRED | K.PS_BROKEN | K.PS_WRECKED | K.PS_HIDDEN;
// An actor's dig (I_KIT KT_DIG: b its heading, w1 w2 the square, x[2] what it digs with: a burrower its claws, folk its
// things the world's to look at); a post after its first, the spell before it taken as done (its slot due now, the world's
// to end: dtask's end, and t_end, the world's soonest, in its main RAM by its label), and that spell's time its planned
// end's, read before it's cut (one20's, step 11: the post's ready the cut's otherwise, so an actor's later spells measured
// none; the spells not run their time in the cell, its mind free in the gap to act, as the character's isn't)
const DTASK = HL.off('hub', 'dtask'), DTASK_SIZE = HL.size('dtask');
const digIntent = (K, P, c, j, h, L, at) => {
  const [x, y] = P[c.act.at], hd = c.act.at === 'door' ? 4 : 2, now = u32(h, L.now) & 0xFFFF;
  if (j && h[DTASK + DTASK_SIZE * c.k]) {
    const was = c.obs.posts[j - 1], end = u16(h, DTASK + DTASK_SIZE * c.k + 2);
    if (was) was.got = was.base + ((end - was.base) & 0xFFFF);   // (Its planned end: the spell's whole time)
    w16(h, DTASK + DTASK_SIZE * c.k + 2, now);
    const ram = c.m.taskRam[h[L.task + 1]];
    ram[wlab('t_end')] = now & 255; ram[wlab('t_end') + 1] = now >> 8;
  }
  return { kind: K.I_KIT, a: K.KT_DIG, b: hd, w1: x, w2: y, x: [0xFF, 0xFF, c.type === 'beast' ? K.DG_CLAWS : 0, 0] };
};
const buildIntent = (K, P, c) => { const [x, y] = P[c.act.at]; return { kind: K.I_KIT, a: K.KT_BUILD, b: c.act.at === 'door' ? 4 : 2, w1: x, w2: y }; };
const DIG_DENS = (K, a) => a >> 8 === K.E_DIG || a === K.DE_HANGS || a === K.DE_WALLS;   // (The act's own told: not its mind's after; a dig's its E_DIG:den, any outcome, dq0Act's)
const digAct = (row, cmd, at, n, more = {}) => Object.assign({ row, cmd, at, tool: 'pick', fromNow: true, intent: digIntent, dens: DIG_DENS,
  den: Array(n).fill('wait') }, more);
// A beast's dig with its claws (its kind's own means, kinds.txt's d: a burrower's), or nothing it does by the act table's
// hands and tool (dig's two hands, a digging tool; hang's and wallup's a hammer)
const DIGS = {
  name: 'dq0pardig', by: 'par2', cycles: 6000e6,
  what: 'digging and building (dq0w.c\'s dig, the character\'s, and wdig.c\'s, an actor\'s I_KIT KT_DIG, one dig_spell; wbuild.c\'s, every actor\'s): seed 1\'s start, the character at its cell\'s door, an actor where it stood; the door broken down or secret, the square east of it rubble, the rock or a passage, as each act wants it; the act\'s tool the actor\'s own, a burrower its claws',
  pre: PORTAL_PRE,
  game: "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k 'pick,hammer' -S /ram/s.sc",
  lead: ['douse the torch', 'open the door', 'close the door'], lead2: ['douse the torch', 'open the door', 'close the door', 'step north'],
  acts: [
    { row: 'hang', cmd: 'hang the door', at: 'door', door: 'wrecked', tool: 'hammer', fromNow: true, intent: buildIntent, rig: RIG('P_TIMBER', 'pass'), dens: DIG_DENS },
    digAct('digfound', 'dig south', 'door', 2, { door: 'hidden', rig: RIG('P_DIG', 'pass') }),
    digAct('dug', 'dig east', 'side', 2, { tile: 'T_RUBBLE', also: ['digbegin'] }),
    digAct('dig', 'dig east', 'side', 4, { tile: 'T_ROCK', rig: RIG('P_DIG', 'pass') }),
    digAct('roof', 'dig east', 'side', 4, { tile: 'T_ROCK', poor: 60, rig: [{ kind: 'TEST', a: 'P_DIG', grade: 'pass', uses: 2 }, { kind: 'TEST', a: 'P_DIG', grade: 'badly', uses: 1 },
      { kind: 'TEST', a: 'P_DIG', grade: 'well' }, { kind: 'TEST', a: 'P_DODGE_HAZARD', grade: 'pass' }] }),
    { row: 'wallup', cmd: 'wall up', pcLead: ['turn left'], at: 'side', tile: 'T_CORR', rubble: true, tool: 'hammer', fromNow: true, intent: buildIntent, rig: RIG('P_MASONRY', 'pass'), dens: DIG_DENS },
  ],
  // (The place: the square before the cell's door, the door south of it, the cell's wall east of it, the rock beyond
  //   that; game 1's character there, facing the door, game 2's a step north of it)
  find(m, h, L, K, at, named, gi) {
    const px = u16(h, L.pcX), py = u16(h, L.pcY), sn = h[L.pcSn], q = gi ? [px, py + 1] : [px, py];
    const door = [q[0], q[1] + 1], side = [q[0] + 1, q[1]], beyond = [q[0] + 2, q[1]];
    if (tileAt(m, sn, ...door) !== K.T_DOOR || tileAt(m, sn, ...side) !== K.T_WALL || (!gi && h[L.pcFace] !== 4)) return null;
    const st = stratumRec(m, sn), c = liveChunks(m, sn)[((q[0] - st.x0) >> 5) + ',' + ((q[1] - st.y0) >> 5)];
    return { sn, pc: [px, py], spot: q, here: q, door, side, beyond, spotFace: 4, elev: c ? c[CK_ELEV + ((q[1] - st.y0) & 31) * 32 + ((q[0] - st.x0) & 31)] << 24 >> 24 : 0 };
  },
  kit(m, h, L, K) {                              // (The kit's pick and hammer: the character's as the game begins)
    const out = {};
    store(m, L, (i, b, o) => {
      const tool = b[o + L.iKind] === K.KI_PICK ? 'pick' : b[o + L.iKind] === K.KI_HAMMER ? 'hammer' : b[o + L.iKind] === K.KI_BACKPACK ? 'pack' : null;
      if (tool && !out[tool] && (b[o + L.iWhere] === K.IW_ACTOR || b[o + L.iWhere] === K.IW_ITEM)) out[tool] = i;
    });
    return out;
  },
  // (The door as the act wants it, shut and whole else; the square east of the place as it wants it (rubble beyond a
  //   passage, the stones to wall it up: wbuild.c's, the spoil of its own digging used first), its hole's record gone
  //   (DUG's: a hole begun before not carried on); the act's tool its actor's, carried, the other at the character's
  //   feet, the character's as it carries them; a beast's none to dig (its claws), its hammer to build in its mouth)
  set(m, S, P, c, h, L, K, at) {
    const pc = c.type === 'pc', a = c.act, T = S.kit[pc ? 0 : 1], did = pc ? 0 : u16(h, at(c.k) + L.aDid);
    const q = dq0PortalAt(m, P.sn, ...P.door);
    c.m = m;                                     // (The machine, for its posts: digIntent's)
    if (!q) throw new Error('no door at ' + P.door);
    q.b[q.o + 3] = (q.b[q.o + 3] & ~DOOR_ST(K)) | (a.door === 'wrecked' ? K.PS_WRECKED | K.PS_OPEN : a.door === 'hidden' ? K.PS_HIDDEN : 0);
    const gi = pc ? 0 : 1, d0 = (S.datum0 = S.datum0 || {});   // (Poor rock: the stratum's datum, the world's, set so the rock east of
    if (d0[gi] === undefined) d0[gi] = datumOf(m, h, L, P.sn); //   the place lies that deep (rock.h's beds: shale there 48 to 72 feet
    datumOf(m, h, L, P.sn, a.poor ? -3 - P.elev - a.poor : d0[gi]);   //   down at seed 1's start, sandstone at its own), as it was after
    if (a.at === 'side') {
      setTile(m, P.sn, P.side, K[a.tile]);
      changesAt(m, L, P.sn, P.side, K.DUG, (b, o) => { b[o + L.chTile] = 0; });
      if (a.rubble) setTile(m, P.sn, P.beyond, K.T_RUBBLE);
    }
    for (const [tool, i] of Object.entries(T)) {
      const ti = itemAt(m, L, i);
      if (!ti || pc) continue;
      if (tool === 'pack') { if (a.tool === 'pick' && c.type !== 'beast') { holdBy(ti[0], ti[1], L, K, did); ti[0][ti[1] + L.iFlags] = (ti[0][ti[1] + L.iFlags] & ~2) | 4; } continue; }   // (Worn, its
      //   pick in it, as the character's kit has them: its pick got out first, its reach the same, every actor's (the dig
      //   deed, one10's: an actor's dug with as it lay on it before, no reach)
      if (tool === 'pick' && a.tool === 'pick' && c.type !== 'beast' && T.pack) { holdBy(ti[0], ti[1], L, K, did); ti[0][ti[1] + L.iWhere] = K.IW_ITEM; w16(ti[0], ti[1] + L.iX, T.pack); w16(ti[0], ti[1] + L.iY, 0); ti[0][ti[1] + L.iFlags] &= ~6; }
      else if (tool === a.tool && !(c.type === 'beast' && tool === 'pick')) { holdBy(ti[0], ti[1], L, K, did); ti[0][ti[1] + L.iFlags] &= ~2; }   // (Carried, not held: as the character's kit has it)
      else lay(ti[0], ti[1], L, K, P.sn, ...P.pc);
    }
    if (!pc) parityFree(m, L, K, did, Object.values(T), P);
    const w = itemAt(m, L, T[a.tool]);
    c.wear0 = w ? w[0][w[1] + L.iWear] : 0;
  },
  // (Its effect: the door's state and parts (not the character's knowledge of it); the square's tile, its hole's record,
  //   the rubble beyond; the tool's wear)
  effect(m, S, P, c, h, L, K) {
    const a = c.act, T = S.kit[c.type === 'pc' ? 0 : 1], out = {}, w = itemAt(m, L, T[a.tool]);
    if (a.at === 'door') {
      const q = dq0PortalAt(m, P.sn, ...P.door);
      out.door = q ? [q.b[q.o + 3] & DOOR_ST(K), q.b[q.o + 8] & ~(K.PP_KNOWN | K.PP_FOUND)] : null;
    } else {
      out.tile = tileAt(m, P.sn, ...P.side);
      out.dug = 0;
      changesAt(m, L, P.sn, P.side, K.DUG, (b, o) => { out.dug = b[o + L.chTile]; });
      if (a.rubble) out.beyond = tileAt(m, P.sn, ...P.beyond);
    }
    out.wear = w ? w[0][w[1] + L.iWear] - c.wear0 : null;
    return out;
  }
};

// ---- A flight (par2, 2026-11-26: dq0w.c's s_climb, the character's "d"; wflight.c's s_den_flight, an actor's I_CLIMB:den;
// the flight row, its time FLIGHT_T's by the actor's own step, flight.inc's): seed 1's start, on the stairway leading down
// (dq0flightact's), the character down it; the stratum below made first in the others' game (the character down and up
// again, a step off it), each actor put at the stairway's foot, its I_CLIMB to the stratum below as its mind posts it
// coming along.  Its time by its own step: less the flight's FLIGHT_T at that step (flight.inc's, the same form)
const flightT = (K, k, st, feet, up) => {         // (flight.inc's flight_t: the drop's feet and one, a step a foot, by the link)
  const t = (feet + 1) * st;
  if (k >= K.O_RAMP_UP) return Math.floor(t * (up ? 13 : 8) / 10);
  return Math.floor(t * (k === K.O_LADDER_DOWN || k === K.O_LADDER_UP ? 2 : k === K.O_SHAFT_DOWN || k === K.O_SHAFT_UP ? 3 : 1) / (up ? 1 : 2));
};
const datumHub = (m, sn) => {                    // (Stratum sn's datum, the hub's copy of the strata: dq0Datum's)
  const w = m.dq0.bank(WORLD_BANK);
  for (let i = 0; w && i < 8; i++) if (w[i * ST_SIZE] && w[i * ST_SIZE + 1] === sn) return u16(w, i * ST_SIZE + ST_DATUM) << 16 >> 16;
  return null;
};
const FLIGHT = {
  name: 'dq0parflight', by: 'par2', cycles: 3000e6,
  what: 'a flight (dq0w.c\'s s_climb, the character\'s; wflight.c\'s, an actor\'s I_CLIMB): seed 1\'s start on the stairway leading down, the character down it; each actor at its foot, the stratum below made, down it as its mind posts it coming along; its time by its own step, FLIGHT_T\'s form',
  pre: PORTAL_PRE,
  game: "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc",
  lead: [], lead2: ['d', 'u', 'step south'],
  acts: [
    { row: 'flight', cmd: 'd', dens: (K, a) => a === K.DE_MOVED, tnorm: o => o.flight ? o.t - o.flight.walk - flightT(o.flight.K, o.flight.k, o.step, o.flight.feet, 0) : NaN,
      intent: (K, P) => ({ kind: K.I_CLIMB, w1: P.foot[0], w2: P.foot[1], x: [0xFF, 0xFF, P.to, 0] }) },
  ],
  // (The place: the stairway down from the start, its foot the start's square; the character on it, or a step south of it)
  find(m, h, L, K, at, named, gi) {
    const sn = h[L.pcSn], st = stratumRec(m, sn), px = u16(h, L.pcX), py = u16(h, L.pcY);
    const lk = st && st.links.find(l => l.kind === K.O_STAIRS_DOWN && Math.abs(l.x - px) <= 1 && Math.abs(l.y - py) <= 1);
    if (!lk || (!gi && (lk.x !== px || lk.y !== py))) return null;
    return { sn, pc: [px, py], spot: [lk.x, lk.y], here: [lk.x, lk.y], spotFace: 4, foot: [lk.x, lk.y], to: lk.to, lk };
  },
  // (The flight's own: its kind, the drop's feet, the walk to its foot (none: on it); an actor's hands free)
  set(m, S, P, c, h, L, K, at) {
    if (c.type !== 'pc') { parityFree(m, L, K, u16(h, at(c.k) + L.aDid), [], P); c.den = h[at(c.k) + L.aDen]; }
  },
  // (Its effect: the stratum it's on, where it stands from the flight's foot; the flight's drop as the stratum below is
  //   made, its own (the character's, as it goes down))
  effect(m, S, P, c, h, L, K, at) {
    const pc = c.type === 'pc', o = pc ? 0 : at(c.k), d0 = datumHub(m, P.sn), d1 = datumHub(m, P.to);
    if (d0 !== null && d1 !== null) c.obs.flight = { K, k: P.lk.kind, feet: Math.abs(d0 - d1), walk: 0 };
    let [sn, x, y] = pc ? [h[L.pcSn], u16(h, L.pcX), u16(h, L.pcY)] : [h[o + L.aSn], u16(h, o + L.aX), u16(h, o + L.aY)];
    if (!pc && (h[o + L.aDen] !== c.den || !h[o + L.aState])) {   // (Gone from the bodies, away from the character's stratum: its record's place)
      const R = dq0Rec(m), q = R.at(c.den);
      [sn, x, y] = [R.mem[q + R.SN], u16(R.mem, q + R.X), u16(R.mem, q + R.Y)];
    }
    return { sn: sn - P.sn, at: [x - P.lk.x, y - P.lk.y] };
  }
};

// ---- A helpless body (par2, 2026-11-26: the strip, rob and filch rows).  strip: a wearable thing taken from a body (a
// dead one's: KI_BODY, its things in it; things.c's take, the character's "take the cloak from the body"; wtake.c's,
// an actor's I_FETCH, s_den_tt's strip row on top of the takeout's).  rob, filch: one helpless beside it robbed (the
// minds' SW_ROB and SW_FILCH, the character's "rob the bandit", "filch from the bandit", the world's FE_ROBBED on the
// one robbed; wport.c's and wfight.c's s_den_rob, an actor's I_ROB, its purse alone RB_PURSE): each way, the character
// robbing a bandit senseless (sc.out's) beside it, an actor robbing the character senseless (dq0PcShock's) beside it;
// what the one robbed holds (a dagger, the kit's) and its coins (the kit's crowns), its own.  Seed 1's start, the actor where the
// character stood (the character a step south of it), the bandit robbed south of the character.  A filch's contest
// (the robber's Legerdemain against the other's hearing) is the minds', each side's (dq0d's robbed and HM_FILCH), and
// only for one asleep: the one robbed senseless here, no contest either way (step 9's: the contests the world's)
const rootOf = (m, L, K, i) => { let t = itemAt(m, L, i); for (let n = 0; t && t[0][t[1] + L.iWhere] === K.IW_ITEM && n < 8; n++) t = itemAt(m, L, u16(t[0], t[1] + L.iX)); return t; };
// (Thing i's holder, by the cell's two: robber, victim, at its feet, or elsewhere; the character 'pc', an actor its did)
const holderOf = (m, L, K, i, who) => {
  const r = rootOf(m, L, K, i);
  if (!r) return 'none';
  const [b, o] = r, w = b[o + L.iWhere], id = w === K.IW_ACTOR && b[o + L.iX] === 0 ? 'pc' : w === K.IW_DEN ? b[o + L.iOwner] | b[o + L.iHide] << 8 : w === K.IW_SQUARE ? 'ground' : 'where ' + w;
  return id === who.robber ? 'robber' : id === who.victim ? 'victim' : id === 'ground' ? 'ground' : 'other';
};
const robIntent = purse => (K, P) => ({ kind: K.I_ROB, b: 0, w1: P.here[0], w2: P.here[1], x: [0xFF, 0xFF, 0, purse ? K.RB_PURSE : 0] });
const ROBS = {
  name: 'dq0parrob', by: 'par2', cycles: 4000e6,
  what: 'a helpless body (the strip, rob and filch rows: things.c\'s and wtake.c\'s take from a body; the minds\' SW_ROB and SW_FILCH, the world\'s FE_ROBBED, the character\'s; s_den_rob, an actor\'s I_ROB): seed 1\'s start, a cloak in a body at the actor\'s feet; a bandit senseless beside the character, the character senseless beside an actor, a dagger in its hand and its coins',
  pre: PORTAL_PRE,
  game: "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k 'dagger,cloak,body,crowns' -S /ram/s.sc",
  lead: ['drop the body'], lead2: ['drop the body', 'step south'],
  acts: [
    { row: 'strip', cmd: 'take the cloak from the body', st: { cloak: 'body', body: 'feet' }, applies: (type, r) => type !== 'beast',
      intent: (K, P, c) => ({ kind: K.I_FETCH, t: c.things.cloak, w1: P.here[0], w2: P.here[1] }) },
    { row: 'rob', cmd: 'rob the bandit', robbed: 1, intent: robIntent(0) },
    { row: 'filch', cmd: 'filch from the bandit', robbed: 1, intent: robIntent(1) },
  ],
  find: THINGS.find,
  kit(m, h, L, K) {
    const out = {};
    store(m, L, (i, b, o) => {
      const name = { [K.KI_DAGGER]: 'dagger', [K.KI_CLOAK]: 'cloak', [K.KI_BODY]: 'body', [K.KI_CROWNS]: 'crowns' }[b[o + L.iKind]];
      const r = rootOf(m, L, K, i);
      if (name && !out[name] && r && (r[0][r[1] + L.iWhere] === K.IW_ACTOR || r[0][r[1] + L.iWhere] === K.IW_SQUARE)) out[name] = i;
    });
    return out;
  },
  // (strip: the body at the actor's feet, the cloak in it, its hands free.  rob, filch: the one robbed beside the robber,
  //   helpless, the dagger in its hand (its other held things but a light laid by), its coins as they are; the
  //   character's a bandit, senseless; an actor's the character, senseless, its hands the dagger and its light)
  set(m, S, P, c, h, L, K, at, sc) {
    const pc = c.type === 'pc', a = c.act, T = S.kit[pc ? 0 : 1], did = pc ? 0 : u16(h, at(c.k) + L.aDid);
    P.here = pc ? P.pc : P.spot;
    c.things = T;
    if (!a.robbed) {
      const bd = itemAt(m, L, T.body), cl = itemAt(m, L, T.cloak), dg = itemAt(m, L, T.dagger);
      lay(bd[0], bd[1], L, K, P.sn, ...P.here);
      cl[0][cl[1] + L.iWhere] = K.IW_ITEM; w16(cl[0], cl[1] + L.iX, T.body); cl[0][cl[1] + L.iFlags] &= ~6;
      lay(dg[0], dg[1], L, K, P.sn, ...(pc ? [P.pc[0], P.pc[1] + 1] : P.pc));
      if (!pc) parityFree(m, L, K, did, [], P);
      return;
    }
    let vdid = 0;
    if (pc) {                                     // (The bandit robbed: south of the character, senseless, its mind quiet)
      const k = S.kk[0].folk, o = at(k), R = dq0Rec(m), q = R.at(h[o + L.aDen]), [x, y] = [P.pc[0], P.pc[1] + 1];
      w16(h, o + L.aX, x); w16(h, o + L.aY, y); h[o + L.aSn] = P.sn; h[o + L.aState] = 1;
      h[o + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_INDIFFERENT;
      R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8; R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8; R.mem[q + R.SN] = P.sn;
      const till = (u32(h, L.now) + 3000) >>> 0;   // (Senseless as the scene's own has it: down, prone, the referee's out)
      w32(h, o + L.aReady, till); h[o + L.aDoing] = K.DO_DOWN; h[o + L.aPos] = K.POS_PRONE;
      h[L.denSeq] = h[L.denSeq] + 1 & 255;
      sc.out(k, till);
      vdid = u16(h, o + L.aDid);
      parityFree(m, L, K, vdid, [], P);
      const dg = itemAt(m, L, T.dagger), cr = itemAt(m, L, T.crowns);
      holdBy(dg[0], dg[1], L, K, vdid);
      holdBy(cr[0], cr[1], L, K, vdid); cr[0][cr[1] + L.iFlags] &= ~2;   // (The kit's crowns its own, carried)
    } else {                                      // (The character robbed: senseless, the dagger in its hand, its light kept)
      dq0PcShock(m, 3000);
      h[L.pcOut] = K.DO_DOWN;                     // (And the world's, as a blow's knockout leaves it (wfight.c's, dq0PcShock's null
                                                //   referee's): the world's judge of the one robbed its, one17's)
      w32(h, L.pcReady, (u32(h, L.now) + 3000) >>> 0);
      parityFree(m, L, K, did, [], P);
      store(m, L, (i, b, o) => { if (b[o + L.iWhere] === K.IW_ACTOR && (b[o + L.iFlags] & 3) === 2) lay(b, o, L, K, P.sn, ...P.pc); });
      const dg = itemAt(m, L, T.dagger);
      let used = 0;                               // (In its free hand: its light's the other, hands.c's marks)
      store(m, L, (i, b, o) => { if (b[o + L.iWhere] === K.IW_ACTOR && b[o + L.iX] === 0 && (b[o + L.iFlags] & 2) && i !== T.dagger) used |= b[o + L.iSn]; });
      dg[0][dg[1] + L.iWhere] = K.IW_ACTOR; w16(dg[0], dg[1] + L.iX, 0); dg[0][dg[1] + L.iFlags] = (dg[0][dg[1] + L.iFlags] & ~4) | 2;
      dg[0][dg[1] + L.iSn] = used & K.IH_RIGHT ? K.IH_LEFT : K.IH_RIGHT;
      const cr = itemAt(m, L, T.crowns);          // (The kit's crowns its own again, carried)
      cr[0][cr[1] + L.iWhere] = K.IW_ACTOR; w16(cr[0], cr[1] + L.iX, 0); cr[0][cr[1] + L.iFlags] &= ~6;
    }
    c.who = { robber: pc ? 'pc' : did, victim: pc ? vdid : 'pc' };
    c.coins = [T.crowns];                         // (The coins of the one robbed: the kit's crowns, its own)
  },
  // (Its effect: strip's, the cloak where its actor has it (THINGS's); a robbery's, the dagger's holder and the coins'
  //   (robber, victim, at its feet)
  effect(m, S, P, c, h, L, K, at) {
    if (!c.act.robbed) return THINGS.effect.call(this, m, S, P, Object.assign({}, c, { act: Object.assign({}, c.act, { st: { cloak: 1 } }) }), h, L, K, at);
    const T = S.kit[c.type === 'pc' ? 0 : 1];
    return { dagger: holderOf(m, L, K, T.dagger, c.who), coins: c.coins.map(i => holderOf(m, L, K, i, c.who)).join(',') };
  }
};

// ---- A robbery and a filch by any actor of any actor (one17, 2026-12-02: the one-path rewrite's step 9, one-path.md's 1.5 and
// 5's divergence 5; wfight.c's s_den_rob, the robbery judged by the world for every robber and every victim): dq0parrob's scene
// and kit, the one robbed a bandit senseless beside the robber, every cell's (not the character): the character's "rob the
// bandit", "filch from the bandit" (its intent, I_ROB, s_den_rob's as every robber's: one17b's); folk's, a beast's and an ally's
// I_ROB at that bandit (its victim the intent's t, its entry plus 1), the character a witness two squares off, facing
// it.  The same round, no test (one senseless: no contest), the same effect (the dagger and the coins the robber's); a beast
// refused by the rob row's hands, the filch row's hand (B8); each actor's told the character as it's seen ("The bandit goes
// through the bandit's things.")
const robVictim = purse => (K, P, c) => ({ kind: K.I_ROB, b: 0, w1: P.here[0], w2: P.here[1], t: c.vk + 1, x: [0xFF, 0xFF, 0, purse ? K.RB_PURSE : 0] });
const ROBACT = Object.assign({}, ROBS, {
  name: 'dq0robact', by: 'one17', cycles: 4000e6,
  what: "a robbery and a filch by any actor of any actor (wfight.c's s_den_rob, judged by the world for every robber and every victim: one17's step 9): seed 1's start, a bandit senseless beside the robber, a dagger in its hand and its coins: the character's \"rob the bandit\" and \"filch from the bandit\", folk's, a beast's and an ally's I_ROB at that bandit, the character a witness; the same round, the same effect (the dagger and the coins the robber's, a filch the coins alone), a beast refused by the rows' hands, each actor's told as it's seen",
  acts: [
    { row: 'rob', cmd: 'rob the bandit', robbed: 1, intent: robVictim(0) },
    { row: 'filch', cmd: 'filch from the bandit', robbed: 1, intent: robVictim(1) },
  ],
  set(m, S, P, c, h, L, K, at, sc) {
    const pc = c.type === 'pc', T = S.kit[pc ? 0 : 1], did = pc ? 0 : u16(h, at(c.k) + L.aDid);
    P.here = pc ? P.pc : P.spot;
    c.things = T;
    const isBandit = j => h[at(j) + L.aState] && String.fromCharCode(...h.slice(at(j) + L.aName, at(j) + L.aName + 7)) === 'bandit\0';
    const live = [...Array(L.nactors).keys()].filter(isBandit);
    const vk = c.vk = live.find(j => j !== c.k && (pc || (j !== S.k.folk && j !== S.k.ally)));
    if (vk === undefined) throw new Error('no bandit to rob: ' + JSON.stringify(live));
    const [x, y] = pc ? [P.pc[0], P.pc[1] + 1] : P.pc;   // (South of the robber: the character's square in an actor's game)
    if (!pc) {                                    // (The character a witness: two squares off the robber, facing it)
      w16(h, L.pcX, P.spot[0] + 2 * DX[P.v]); w16(h, L.pcY, P.spot[1] + 2 * DY[P.v]); h[L.pcFace] = ((P.v + 2) & 3) * 2;
      parityFree(m, L, K, did, [], P);
    }
    const o = at(vk), R = dq0Rec(m), q = R.at(h[o + L.aDen]);   // (The bandit robbed: senseless, its mind quiet)
    w16(h, o + L.aX, x); w16(h, o + L.aY, y); h[o + L.aSn] = P.sn; h[o + L.aState] = 1;
    h[o + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_INDIFFERENT;
    R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8; R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8; R.mem[q + R.SN] = P.sn;
    const till = (u32(h, L.now) + 3000) >>> 0;
    w32(h, o + L.aReady, till); h[o + L.aDoing] = K.DO_DOWN; h[o + L.aPos] = K.POS_PRONE;
    h[L.denSeq] = h[L.denSeq] + 1 & 255;
    sc.out(vk, till);
    const vdid = u16(h, o + L.aDid);
    parityFree(m, L, K, vdid, [], P);
    const dg = itemAt(m, L, T.dagger), cr = itemAt(m, L, T.crowns);
    holdBy(dg[0], dg[1], L, K, vdid);
    holdBy(cr[0], cr[1], L, K, vdid); cr[0][cr[1] + L.iFlags] &= ~2;   // (The kit's crowns its own, carried)
    c.who = { robber: pc ? 'pc' : did, victim: vdid };
    c.coins = [T.crowns];
  },
  extra(m, S, T, K, out) {
    return /The bandit goes through the bandit's things\./.test(out) ? [] : ['an actor\'s robbery not told the character as it\'s seen: "The bandit goes through the bandit\'s things."'];
  }
});

// ---- Eating and drinking (one18, 2026-12-03: the one-path rewrite's step 10, one-path.md's 1.5; wfeed.c's s_feed_act, every eater's
// by one rule: the character's "eat" and "drink" its intent, I_EAT and I_DRINK, an actor's the same intent): seed 1's start
// (THINGS's place), the rations in the eater's hand (eat: a meal, a third of a ration, the ration begun used up and its meals left the
// eater's: the referee's, where the world reads them, dmeal by who), the waterskin with two pints of water in its hand (drink:
// a pint from what it carries, its fill none where it stands, no well).  The character hungry and thirsty as the scene sets it (its
// mind's, the UI's, to eat and drink: a meal, a pint); an actor's intent a meal, a pint.  The same time (the eat row's five minutes,
// the drink row's half minute), the same effect (a ration fewer and two meals left; a pint fewer), no test, no noise; a beast's eats
// what it holds in its mouth, its drink from a vessel refused by the drink row's hand (B8)
const FEED_KINDS = { rations: 'KI_RATIONS', skin: 'KI_WATERSKIN', water: 'KI_WATER' };
const UIREC_DMEAL = HL.off('uirec', 'dmeal'), UIREC_PCWANT = HL.off('uirec', 'pcwant'), UIREC_ATE = HL.off('uirec', 'dwant'), UIREC_DRANK = UIREC_ATE + 8, HUB_NOW = HL.off('hub', 'now');
const FEEDS = Object.assign({}, THINGS, {
  name: 'dq0feedact', by: 'one18', cycles: 4000e6,
  what: "eating and drinking (wfeed.c's s_feed_act, every eater's by one rule: one18's step 10): seed 1's start, the rations, then the waterskin with two pints, in the eater's hand: the character's \"eat\" and \"drink\" (hungry and thirsty as the scene sets it), folk's, a beast's and an ally's I_EAT and I_DRINK; the same time, the same effect (a ration begun used up, two meals left the eater's; a pint fewer), a beast's drink from a vessel refused by the row's hand; and a wound bound (one18b's, waid.c's, every tender's): the character's \"tend my wounds\" (a bleeder in its file) and an actor's I_TEND at its own bleeder (the scene's), a tourniquet, the referee's roll rigged to pass: the same time (the plan's minute), the same effect (the bleeding stopped), a beast refused by the tend row's hands, an actor's told as it's seen (\"The bandit binds their bleeding wound.\")",
  game: "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k rations -S /ram/s.sc",
  pre: [...PORTAL_PRE, 'echo inj 6 2 2 2 0 1 >> /ram/c.hm'],   // (The character a serious cut to its arm, a bleeder: its file's, one18b's)
  lead: [], lead2: ['tend my wounds', 'step south'],   // (Its second game's bleeder bound first, unmeasured)
  acts: [
    // (A wound bound, every tender's (one18b's): its own bleeder, a tourniquet (the referee's plan, a minute), its roll rigged
    //   to pass; the character's "tend my wounds", an actor's I_TEND at itself (a bleeder by the scene, the world's
    //   bleeds); the same time (the plan's minute), the same effect (the bleeding stopped), a beast refused by the row's hands)
    { row: 'tend', cmd: 'tend my wounds', st: { bleed: 1 }, task: true, fromNow: true, den: ['wait 2 minutes'], rig: [{ kind: 'TREAT', a: 1, grade: 'pass' }],
      intent: (K, P, c) => ({ kind: K.I_TEND, b: c.k + 1, w1: 0 }) },
    { row: 'eat', cmd: 'eat', st: { rations: 'held' }, intent: (K, P, c) => ({ kind: K.I_EAT, b: 1, t: 0 }) },
    { row: 'drink', cmd: 'drink', st: { skin: 'held' }, intent: (K, P, c) => ({ kind: K.I_DRINK, b: 1 | K.FD_VESSEL, t: 0 }) },
  ],
  kit(m, h, L, K) {                              // (The character's rations, and its outfit's waterskin full: the water's, the one it's in)
    const out = {}, mine = i => { const r = rootOf(m, L, K, i); return r && r[0][r[1] + L.iWhere] === K.IW_ACTOR && r[0][r[1] + L.iX] === 0; };
    store(m, L, (i, b, o) => {
      if (b[o + L.iKind] === K.KI_RATIONS && (!out.rations || (b[o + L.iFlags] & 2)) && mine(i)) out.rations = i;   // (One in hand first: dq0 -k's)
      if (b[o + L.iKind] === K.KI_WATER && !out.water && b[o + L.iWhere] === K.IW_ITEM && mine(i)) { out.water = i; out.skin = u16(b, o + L.iX); }
    });
    return out;
  },
  // (The rations, three of them, and the waterskin, two pints in it, each in the eater's hand as the act wants it, the other at its
  //   feet; the character hungry (a meal's want, eight hours) and thirsty (a pint's, six), no ration begun; an actor's none begun)
  set(m, S, P, c, h, L, K, at, sc) {
    const pc = c.type === 'pc', T = S.kit[pc ? 0 : 1], here = pc ? P.pc : P.spot, did = pc ? 0 : u16(h, at(c.k) + L.aDid), st = c.act.st;
    P.here = here;
    c.things = T;
    if (!T.rations || !T.skin || !T.water) throw new Error('no rations or no waterskin: ' + JSON.stringify(T));
    let used = 0;                                 // (The character's hand free: its torch's the other, hands.c's marks)
    if (pc) store(m, L, (i, b, o) => { if (b[o + L.iWhere] === K.IW_ACTOR && b[o + L.iX] === 0 && (b[o + L.iFlags] & 2) && i !== T.rations && i !== T.skin) used |= b[o + L.iSn]; });
    for (const name of ['rations', 'skin']) {
      const [b, o] = itemAt(m, L, T[name]);
      if (st[name] !== 'held') { lay(b, o, L, K, P.sn, ...here); continue; }
      if (!pc) { holdBy(b, o, L, K, did); continue; }
      b[o + L.iWhere] = K.IW_ACTOR; w16(b, o + L.iX, 0); b[o + L.iFlags] = (b[o + L.iFlags] & ~4) | 2; b[o + L.iSn] = used & K.IH_RIGHT ? K.IH_LEFT : K.IH_RIGHT;
    }
    const [rb, ro] = itemAt(m, L, T.rations);
    rb[ro + L.iQty] = 3;
    const [wb, wo] = itemAt(m, L, T.water);      // (Its water: two pints in the skin, clean)
    wb[wo + L.iKind] = K.KI_WATER; wb[wo + L.iQty] = 2; wb[wo + L.iWear] = 0;
    if (pc) sc.want(-1, { h: 480, t: 360, meals: 0 });   // (The character's want the referee's own, step 12's)
    else {                                        // (An actor's the same: its want the referee's, its sheet's, one19's; none begun)
      const ui = m.dq0.bank(K.UI_BANK); if (ui) ui[UIREC_DMEAL + 1 + c.k] = 0;   // (dmeal by who: the character's [0])
      sc.want(c.k, { h: 480, t: 360, meals: 0 });
      parityFree(m, L, K, did, [T.rations, T.skin], P);
    }
    if (st.bleed && !pc) {                        // (An actor's bleeder: the referee's sheet, and the world's bleeds)
      sc.bleed(c.k, 0);
      m.taskRam[h[L.task + 1]][wlabel('bleeds')] |= 1 << c.k;
    }
  },
  // (Its effect: the rations' count and the meals left of one begun (the referee's, where the world reads them: dmeal by who); the
  //   water's pints in the skin)
  effect(m, S, P, c, h, L, K, at) {
    const pc = c.type === 'pc', T = S.kit[pc ? 0 : 1], out = {};
    const [rb, ro] = itemAt(m, L, T.rations);
    out.rations = rb[ro + L.iKind] === K.KI_RATIONS ? rb[ro + L.iQty] : 0;
    const ui = m.dq0.bank(K.UI_BANK);
    out.meals = ui ? ui[UIREC_DMEAL + (pc ? 0 : 1 + c.k)] : null;
    const w = T.water && itemAt(m, L, T.water);
    out.water = w && w[0][w[1] + L.iKind] === K.KI_WATER ? w[0][w[1] + L.iQty] : 0;
    // (Its want after it, the ruleset's (one19's: B9, every body's kept by the same rules): hungry, thirsty still or not, the
    //   character's its minutes (the UI bank's copy, step 12's), an actor's as the minds read it (the clock's units, 1.8 hours, since its hunger was none):
    //   at least half a meal's (four hours of hunger), half a pint's (three of thirst), two units; the want its act answers)
    if (c.act.row === 'eat') out.hungry = pc ? ui ? +(u16(ui, UIREC_PCWANT) >= 240) : null : ui ? +((h[HUB_NOW + 2] - ui[UIREC_ATE + c.k] & 255) >= 2) : null;
    if (c.act.row === 'drink') out.thirsty = pc ? ui ? +(u16(ui, UIREC_PCWANT + 2) >= 180) : null : ui ? +((h[HUB_NOW + 2] - ui[UIREC_DRANK + c.k] & 255) >= 2) : null;
    out.bleeds = c.act.row !== 'tend' ? 0 : pc ? +!!(u16(h, L.pcsum + L.sCond) & K.C_BLEEDING) : +!!(m.taskRam[h[L.task + 1]][wlabel('bleeds')] & 1 << c.k);
    return out;
  },
  extra(m, S, T, K, out) {
    const f = /The bandit eats a meal\./.test(out) ? [] : ['an actor\'s meal not told the character as it\'s seen: "The bandit eats a meal."'];
    if (!/You bind a tourniquet tight above [^.]*\.[^>]*The bleeding stops\./.test(out)) f.push('the character\'s tourniquet not its own words: "You bind a tourniquet tight above ...", "The bleeding stops."');
    if (!/The bandit binds their bleeding wound\./.test(out)) f.push('an actor\'s bleeder bound not told as it\'s seen: "The bandit binds their bleeding wound."');
    return f;
  }
});

// ---- The step (one13, 2026-11-30: the one-path rewrite's step 6, one-path.md's 1.3 and 4.2; dq0w.c's walk, the
// character's "step west"; wbody.c's den_step, an actor's I_STEP:den, the one step's rules, every actor's): seed 1's start
// (THINGS's place: the actor where the character stood, the character a step south of it), the square west of it as
// each cell wants it: plain floor; rubble (T_RUBBLE: a step more); water two feet deep (its chunk's wet bit, its levels:
// a wade by each body's own depth, the character's and a bandit's five feet, a giant rat's three (kinds.txt's water,
// its wading and one): under three fifths of it half a step more, to it a step more); a hidden covered pit (hiding 20,
// six feet, nobody's), noticed as its foot comes down (P_NOTICE_SIGHT rigged to pass: stopped short, the step's time
// spent, the pit known to it: the character's TS_HIDDEN gone, an actor's faction's bit).  Each cell's time by each body's
// own step: less step_cost's at that step (the floors' rise, read as the scene's set) and the hazard's more (tstep)
const STEP_SQ = { kind: null };
const stepCost = (s, dz) => { let c = s; if (dz > 0) c += (s * dz) >> 1; else if (dz < -1) c += (s * (-dz - 1)) >> 2; return c; };
const WADE_OUT = { pc: 5, folk: 5, ally: 5, beast: 3 };   // (The depth each is out of: the character's SWIM_FT, kinds.txt's water and one)
const tstep = more => o => o.sq ? o.t - stepCost(o.step, o.sq.dz) - more(o) : NaN;
// (Square x, y's chunk in the live cache, the scene's copy: its bank, its base, its place in it)
function chunkAt(m, sn, x, y) {
  const q = sqAt(m, sn, x, y);
  if (!q) return null;
  const st = stratumRec(m, sn), lx = (x - st.x0) & 31, ly = (y - st.y0) & 31, base = q.i - CK_TILE - ly * 32 - lx;
  return { b: q.b, base, lx, ly };
}
const CK_WET = HL.off('chunk', 'wet'), CK_WLEV = HL.off('chunk', 'wlev'), CK_WANY = HL.off('chunk', 'wany'), CK_WRUNS = HL.off('chunk', 'wruns');
const CK_NTRAPS = HL.off('chunk', 'ntraps'), CK_TRAP = HL.off('chunk', 'trap'), TRAP_SIZE = HL.size('trap'), TRAP_KNOW = HL.off('trap', 'know');
const STEPS = {
  name: 'dq0stepact', by: 'one13', cycles: 4000e6,
  what: 'the step and its hazards (dq0w.c\'s walk, the character\'s "step west"; wbody.c\'s den_step, an actor\'s I_STEP: one13\'s one step): seed 1\'s start, the square west of the actor plain, rubble, water two feet deep, a hidden covered pit noticed; its time by each body\'s own step, less step_cost\'s and the hazard\'s more by the rule (a wade by each body\'s own depth)',
  pre: PORTAL_PRE,
  game: "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc",
  lead: [], lead2: ['step south'],
  acts: [
    { row: 'step', cmd: 'step west', st: {}, tnorm: tstep(() => 0), intent: (K, P) => ({ kind: K.I_STEP, a: K.DE_MOVED, b: 1, w1: 6, w2: 1 }) },
    { row: 'step', variant: 'rubble', cmd: 'step west', st: { rubble: 1 }, tnorm: tstep(o => o.step), intent: (K, P) => ({ kind: K.I_STEP, a: K.DE_MOVED, b: 1, w1: 6, w2: 1 }) },
    { row: 'step', variant: 'wade', cmd: 'step west', st: { wet: 2 }, tnorm: tstep(o => { const d = 2, out = o.sq.out; return d * 5 < out * 3 ? o.step >> 1 : d < out ? o.step : NaN; }),
      intent: (K, P) => ({ kind: K.I_STEP, a: K.DE_MOVED, b: 1, w1: 6, w2: 1 }) },
    { row: 'step', variant: 'trap', cmd: 'step west', st: { trap: 1 }, rig: RIG('P_NOTICE_SIGHT', 'pass'), tnorm: tstep(() => 0),
      intent: (K, P) => ({ kind: K.I_STEP, a: K.DE_MOVED, b: 1, w1: 6, w2: 1 }) },
    // (Out of every body's depth, six feet: the swim test asked (rigged to pass), swimming, alive (one13b's: an actor's swim
    //   had no squares nor breath from the referee and drowned at once); its time a minute's squares by each one's sheet,
    //   not compared)
    { row: 'step', variant: 'swim', cmd: 'step west', st: { wet: 6 }, rig: RIG('P_SWIM', 'pass'), tnorm: () => 0, swim: true,
      intent: (K, P) => ({ kind: K.I_STEP, a: K.DE_MOVED, b: 1, w1: 6, w2: 1 }) },
  ],
  find(m, h, L, K, at, named, gi) {
    const P = THINGS.find(m, h, L, K, at, named, gi);
    return P && P.v === 3 ? Object.assign(P, { spotFace: 6, west: [P.spot[0] - 1, P.spot[1]] }) : null;   // (West: the floor two squares on)
  },
  // (The square west of the place as the cell wants it, the last cell's undone; the stepper on the place (the character's
  //   poked back there before its line), its hands free; the floors' rise and its depth out of, for its time's norm)
  set(m, S, P, c, h, L, K, at) {
    const pc = c.type === 'pc', q = chunkAt(m, P.sn, ...P.west), st = c.act.st;
    if (!q) throw new Error('no chunk at ' + P.west);
    const { b, base, lx, ly } = q, t = base + CK_TILE + ly * 32 + lx;
    if (!STEP_SQ.kind) STEP_SQ.kind = { tile: b[t] & 15, wlev: [...b.slice(base + CK_WLEV, base + CK_WLEV + 7)], wany: b[base + CK_WANY], wruns: b[base + CK_WRUNS], nt: b[base + CK_NTRAPS] };
    const k0 = STEP_SQ.kind;
    b[t] = (b[t] & 0xF0) | (st.rubble ? 10 : k0.tile);   // (T_RUBBLE)
    b[base + CK_WET + ly * 4 + (lx >> 3)] &= ~(1 << (lx & 7));
    k0.wlev.forEach((v, i) => { b[base + CK_WLEV + i] = v; });
    b[base + CK_WANY] = k0.wany; b[base + CK_WRUNS] = k0.wruns;
    b[base + CK_NTRAPS] = k0.nt;
    const ze = v => v << 24 >> 24, e1 = ze(b[base + CK_ELEV + ly * 32 + lx]);
    if (st.wet) {                                 // (Its levels each the square's floor and two: only it under water)
      b[base + CK_WET + ly * 4 + (lx >> 3)] |= 1 << (lx & 7);
      for (let i = 0; i < 7; i++) b[base + CK_WLEV + i] = (e1 + st.wet) & 255;
      b[base + CK_WANY] = 1; b[base + CK_WRUNS] = 0;
    }
    if (st.trap) {                                // (A covered pit, hidden at 20, six feet, a plate's, nobody's)
      const n = b[base + CK_NTRAPS]++, r = base + CK_TRAP + n * TRAP_SIZE;
      [lx, ly, 1, 0, 0x20, 20, 6].forEach((v, i) => { b[r + i] = v; });   // (TK_COVERED, TT_PLATE, TS_HIDDEN, its hiding, its feet)
      b[r + TRAP_KNOW] = 0;
      c.trapAt = n;
    }
    const q0 = chunkAt(m, P.sn, ...P.spot), e0 = q0 ? ze(q0.b[q0.base + CK_ELEV + q0.ly * 32 + q0.lx]) : 0;
    c.obs.sq = { dz: e1 - e0, out: WADE_OUT[c.type] };
    if (pc) { w16(h, L.pcX, P.spot[0]); w16(h, L.pcY, P.spot[1]); h[L.pcFace] = 6; }
    else parityFree(m, L, K, u16(h, at(c.k) + L.aDid), [], P);
    c.kb = pc ? 0 : 1 << (h[at(c.k) + L.aFaction] & 7);
  },
  // (Its effect: where it stands from the place; the pit, known to it, set off)
  effect(m, S, P, c, h, L, K, at) {
    const pc = c.type === 'pc', [x, y] = pc ? [u16(h, L.pcX), u16(h, L.pcY)] : [u16(h, at(c.k) + L.aX), u16(h, at(c.k) + L.aY)];
    const out = { at: [x - P.spot[0], y - P.spot[1]] };
    const q = c.trapAt !== undefined && chunkAt(m, P.sn, ...P.west);
    if (q) { const r = q.base + CK_TRAP + c.trapAt * TRAP_SIZE, s = q.b[r + 4]; out.pit = { known: pc ? !(s & 0x20) : !!(q.b[r + TRAP_KNOW] & c.kb), sprung: !!(s & 1) }; }
    if (c.act.swim) out.alive = pc ? m.dq0.bank(L.worldBank)[L.pcUnder] !== 255 : !!(h[at(c.k) + L.aState] && h[at(c.k) + L.aName]);
    return out;
  }
};

// ---- Harm and death (one15, 2026-11-30: the one-path rewrite's step 7, one-path.md's 1.3 and 4.2; wstep.c's part harm,
// body_harm, knocked, den_died and den_drowned, every actor's): the step's scene (STEPS's: the actor where the character
// stood, the character a step south of it), the square west of it as each cell wants it, each body stepping onto it
// ("step west"; an actor's I_STEP): a hidden gas trap (hiding 20, its power 2: a minute senseless), its noticing and its
// resisting rigged to fail: choked senseless, prone, the minute's time out (the character's busy, an actor's ready: by
// each body's own step less step_cost's, as the step's cell); a hidden dart trap (power 6), its noticing and its
// dodging rigged to fail: struck (RS_HARM's strike asked, the same tests); water six feet deep, the body's breath spent
// already (its water's under 200 seconds, set), its swim rigged to a critical failure: it sinks and drowns at once,
// dead (the character's game ended, "You drown."; an actor told as a death, E_FIGHT's FO_DROWNED, dead: the minds'
// death, and seen by the character beside it, "The bandit drowns.").  The roof's fall is dq0pardig's roof cell (its
// test and harm every actor's now: its t the harness's)
const DWATER_AT = HL.off('wrec', 'dwater'), DWATER_SIZE = HL.size('dwater');
const harmStep = (K, P, c, j) => j ? { kind: K.I_STEP, a: K.DE_MOVED, b: 1, w1: 6, w2: 1 } : null;   // (Its step the second line's: the
                                                //   first a minute for the character's senses to see it there, whatever the layout)
const harmDens = () => false;   // (No noise of the step's own (dq0stepact's): a cry of pain its harm's telling (extra's), the rest its mind's after
const FO_DROWNED = 0xFB, FO_POISONED = 0xFA;
// (A poisoned dart (one15b, 2026-12-01: B4, the dart's poison every body's): a dart trap poisons one square in four, by its
//   square (workpart.h's spring: x ^ y, its low two bits none), the place's west square not one: the trap two squares
//   west of the place (a floor, as the west square), hidden at 20, its power 6; the stepper on the west square)
function harmFar(m, P, c, h, L, K, at) {
  const w2 = [P.spot[0] - 2, P.spot[1]], q = chunkAt(m, P.sn, ...w2);
  if ((w2[0] ^ w2[1]) & 3) throw new Error('the square ' + w2 + ' not a poisoned dart\'s');
  if (!q) throw new Error('no chunk at ' + w2);
  const { b, base, lx, ly } = q, t = base + CK_TILE + ly * 32 + lx;
  if (!STEP_SQ.far) STEP_SQ.far = { nt: b[base + CK_NTRAPS], same: !!chunkAt(m, P.sn, ...P.west) && chunkAt(m, P.sn, ...P.west).base === base };
  b[t] = (b[t] & 0xF0) | STEP_SQ.kind.tile;
  b[base + CK_WET + ly * 4 + (lx >> 3)] &= ~(1 << (lx & 7));
  if (!STEP_SQ.far.same) b[base + CK_NTRAPS] = STEP_SQ.far.nt;
  const n = b[base + CK_NTRAPS]++, r = base + CK_TRAP + n * TRAP_SIZE;
  [lx, ly, 5, 0, 0x20, 20, 6].forEach((v, i) => { b[r + i] = v; });   // (TK_DARTS, TT_PLATE, TS_HIDDEN, its hiding, its power)
  b[r + TRAP_KNOW] = 0;
  const [x, y] = P.west;
  if (c.type === 'pc') { w16(h, L.pcX, x); w16(h, L.pcY, y); return; }
  const o = at(c.k), Rr = dq0Rec(m), qr = Rr.at(h[o + L.aDen]);
  w16(h, o + L.aX, x); w16(h, o + L.aY, y);
  Rr.mem[qr + Rr.X] = x & 255; Rr.mem[qr + Rr.X + 1] = x >> 8; Rr.mem[qr + Rr.Y] = y & 255; Rr.mem[qr + Rr.Y + 1] = y >> 8;
}
const HARMS = Object.assign({}, STEPS, {
  name: 'dq0harmact', by: 'one15', cycles: 4000e6, harms: true, endsGame: true,
  what: "harm and death (wstep.c's part harm: body_harm, knocked, den_died, den_drowned, every actor's: one15's step 7): seed 1's start, the square west of the actor a hidden gas trap (choked senseless, prone, a minute out), a hidden dart trap (struck), deep water with its breath spent (sunk, drowned, its death told as a death); the same tests and harms asked, the same time and effect",
  acts: [
    { row: 'step', variant: 'gas', cmd: 'step west', st: { trap: { kind: 6, power: 2 } }, rig: [...RIG('P_NOTICE_SIGHT', 'fail'), ...RIG('P_RESIST_POISON', 'fail')],
      tnorm: tstep(() => 0), fromNow: true, intent: harmStep, dens: harmDens, seen: true, den: ['wait 1 minute', 'wait 1 minute'] },
    { row: 'step', variant: 'dart', cmd: 'step west', st: { trap: { kind: 5, power: 6 } }, rig: [...RIG('P_NOTICE_SIGHT', 'fail'), ...RIG('P_DODGE_HAZARD', 'fail')],
      tnorm: () => 0, intent: harmStep, dens: harmDens, seen: true, den: ['wait 1 minute', 'wait 1 minute'] },
    // (Last: the character's death ends its game, its effect read from its hub as it was left)
    { row: 'step', variant: 'drown', cmd: 'step west', st: { wet: 6, under: 200 }, rig: RIG('P_SWIM', 'badly'), tnorm: () => 0, swim: true, intent: harmStep, dens: harmDens, seen: true, den: ['wait 1 minute', 'wait 1 minute'] },
  ],
  set(m, S, P, c, h, L, K, at) {
    const st = c.act.st, tr = st.trap;
    STEPS.set.call(this, m, S, P, Object.assign({}, c, { act: Object.assign({}, c.act, { st: Object.assign({}, st, { trap: tr ? 1 : 0 }) }) }), h, L, K, at);
    if (tr) {                                     // (STEPS's covered pit, as each cell's trap: its kind, a plate's, hidden at 20, its power)
      const q = chunkAt(m, P.sn, ...P.west), r = q.base + CK_TRAP + c.trapAt * TRAP_SIZE;
      if (c.trapAt === undefined) c.trapAt = q.b[q.base + CK_NTRAPS] - 1;
      q.b[q.base + CK_TRAP + c.trapAt * TRAP_SIZE + 2] = tr.kind;
      q.b[q.base + CK_TRAP + c.trapAt * TRAP_SIZE + 6] = tr.power;
    }
    if (st.far) harmFar(m, P, c, h, L, K, at);
    if (c.type === 'pc') h[L.pcPos] = K.POS_STANDING;   // (Up again, the last cell's fall undone: an actor's the scene's)
    else c.did = u16(h, at(c.k) + L.aDid);
    if (st.under) {                               // (Its breath spent already: the next minute under drowns it)
      m.dq0.bank(WORLD_BANK)[DWATER_AT + (c.type === 'pc' ? 0 : c.k + 1) * DWATER_SIZE + 2] = st.under;   // (Every body's water by who: step 12's)
    }
  },
  // (Its effect: where it stands, prone or not, alive; the trap known or set off)
  effect(m, S, P, c, h, L, K, at) {
    const pc = c.type === 'pc', out = STEPS.effect.call(this, m, S, P, c, h, L, K, at);
    delete out.pit;
    const dart = c.act.variant === 'dart';     // (A dart's wound: where it lands and what it leaves (a leg's fall) the referee's dice, its
                                                //   key the moment's; where it is after its mind's (a beast hurt may flee): its harm asked, the tests' field)
    if (dart || c.act.st.far) delete out.at;
    out.prone = (pc ? h[L.pcPos] : h[at(c.k) + L.aPos]) === K.POS_PRONE;
    out.alive = pc ? !(h[L.pcsum + L.sCond] & K.C_DEAD) && m.dq0.bank(L.worldBank)[L.pcUnder] !== 255 : !!h[at(c.k) + L.aState] && u16(h, at(c.k) + L.aDid) === c.did;
    if (!out.alive || dart || c.act.st.far) delete out.prone;
    if (!out.alive) delete out.at;   // (Dead: its body gone, its slot another's)
    return out;
  },
  // (Each death told as a death: the character's "You drown." and its game's end; an actor's E_FIGHT, FO_DROWNED, dead (the
  //   minds' death: killed, dismay), seen by the character beside it, "The bandit drowns." (folk and ally), "The giant rat
  //   drowns." (the beast))
  extra(m, S, T, K, out) {
    const f = [];
    for (const c of S.cells.filter(c => c.act.variant === 'drown')) {
      const turns = c.at.map(i => T[i]).filter(Boolean);
      if (c.type === 'pc') {
        if (!/You drown./.test(out)) f.push('the character drowned not told "You drown."');
        continue;
      }
      const ev = turns.flatMap(t => t.dens).find(e => e.kind === 'E_FIGHT' && e.who === c.k + 1);
      if (!ev || (ev.out !== FO_DROWNED && ev.out !== 'FO_DROWNED') || !(ev.ff & 2)) f.push(c.type + ' drowned not told as a death (E_FIGHT FO_DROWNED, dead): ' + JSON.stringify(ev || null));
      if (!turns.flatMap(t => t.dens).some(e => e.kind === 'E_DEN' && e.who === c.k + 1 && e.a === K.DE_CRYCUT)) f.push(c.type + ' drowned: its cry cut short not told where it is heard');
    }
    for (const n of ['bandit', 'giant rat']) if (!new RegExp('The ' + n + ' drowns\.').test(out)) f.push('"The ' + n + ' drowns." not told the character beside it');
    return f;
  }
});

// ---- A toxin's course (one15b, 2026-12-01: the dart's poison every body's, B4; afflict.c's aff_den, its course the
// character's: one15's "Left"): HARMS's scene, each body on the place's west square stepping west onto a hidden dart trap
// two squares from the place, one that poisons (harmFar's), its noticing and dodging rigged to fail: struck, its wound
// drawn, the poison taken at the bodies' time's next ask (every body's daff, by who: step 12's) and its course run
// by the character's rules, its rolls rigged to critical failures (RS_TIME's first dice: the Infection table's, H4 the
// dart's, two worse at its taking, two worse at its next roll a quarter hour's interval on at most): dead of it, the
// character's game ended ("The poison stops your heart."), an actor told as a death (E_FIGHT's FO_POISONED, dead: the
// minds' death).  One death a character's game: a group of its own, dq0harmact's second
const CK_AIR = HL.off('chunk', 'air'), CK_AX = HL.off('chunk', 'ax'), CK_AY = HL.off('chunk', 'ay'), CK_AR = HL.off('chunk', 'ar'), CK_AAT = HL.off('chunk', 'aat');
const FO_BLED = 0xFE;
const wlabel = name => { const m = new RegExp('^al ([0-9A-F]+) \\._' + name + '$', 'm').exec(fs.readFileSync(path.join(ROOT, 'obj', 'games', 'dq0w', 'dq0w.lbl'), 'latin1')); if (!m) throw new Error('dq0w.lbl: no _' + name); return parseInt(m[1], 16); };
// (A bleeder's death in the world's own ask of the bodies' time (one15c, 2026-12-01: step 7's died (who), every cause's): the
//   air's ask (dq0w.c's air_here, as the character's air changes) and the drowning's two let the referee's reply go, a
//   bleeder dead of it never told (its body standing on, the referee's dead).  After the second game's cells: a bandit still
//   alive put two squares west of the place, facing it, the character on the place facing west, the square between a plain
//   floor in a pocket of blackdamp (its middle, its reach none: that square alone; thin, its lights alight); a minute for the
//   character's senses to see it; then, as "step west" is typed, the bandit bleeding (a serious wound a bleeder, its blood
//   lost 200, past any body's Endurance at its next minute: the scene's SCN_BLEED) and the world's to ask for it (bleeds), a
//   minute owed the bodies' time (body_at) but none due the denizens' turns nor the lights' minute (bled_at, burn_due on):
//   the step into the pocket asks it, the bandit dead of it there, told as a death (E_FIGHT FO_BLED, dead: "The bandit
//   collapses, bled white." to the character before it)
const BLEED = [
  { line: 'wait 1 minute', scene(m, S, h, L, K, at, named, sc) {
    const P = S.P[1];
    if (!P) return;
    const live = [...Array(L.nactors).keys()].filter(k => h[at(k) + L.aState] && h[at(k) + L.aName] && named(k) === 'bandit');
    const k = S.bleeder = live[0];
    if (k === undefined) { S.errs.push('the bleeder: no bandit alive after the cells'); return; }
    const o = at(k), Rr = dq0Rec(m), q = Rr.at(h[o + L.aDen]), [x, y] = [P.spot[0] - 2, P.spot[1]];
    dq0Alone(m, h, L, K, at, k);
    w16(h, o + L.aX, x); w16(h, o + L.aY, y); h[o + L.aSn] = P.sn; h[o + L.aState] = 1; h[o + L.aPos] = K.POS_STANDING; h[o + L.aDoing] = K.DO_WAIT;
    h[o + L.aFace] = 2;                           // (East, toward the place)
    h[o + L.aAttitude] = Rr.mem[q + Rr.ATTITUDE] = K.AT_INDIFFERENT;
    Rr.mem[q + Rr.X] = x & 255; Rr.mem[q + Rr.X + 1] = x >> 8; Rr.mem[q + Rr.Y] = y & 255; Rr.mem[q + Rr.Y + 1] = y >> 8; Rr.mem[q + Rr.SN] = P.sn;
    w32(h, o + L.aReady, (u32(h, L.now) + 9000) >>> 0);   // (Its mind quiet)
    h[L.denSeq] = h[L.denSeq] + 1 & 255;
    S.bleederDid = u16(h, o + L.aDid);
    STEPS.set.call(HARMS, m, S, P, { type: 'pc', act: { st: {} }, obs: {} }, h, L, K, at);   // (The square west a plain floor, the
                                                //   character on the place facing west)
    const c = chunkAt(m, P.sn, ...P.west);
    c.b[c.base + CK_AIR] = 1 << 4 | 2;            // (AQ_BLACK, strength 2: its lights alight)
    c.b[c.base + CK_AX] = c.lx; c.b[c.base + CK_AY] = c.ly; c.b[c.base + CK_AR] = 0; c.b[c.base + CK_AAT] = 0;
  } },
  { line: 'step west', scene(m, S, h, L, K, at, named, sc) {
    const k = S.bleeder;
    if (k === undefined || !S.P[1]) return;
    sc.bleed(k, 200);
    const ram = m.taskRam[h[L.task + 1]], now = u32(h, L.now), put = (a, v, n) => { for (let i = 0; i < n; i++) ram[a + i] = v >>> (8 * i) & 255; };
    ram[wlabel('bleeds')] |= 1 << k;
    put(wlabel('body_at'), (now - 600) >>> 0, 4); // (A minute owed the bodies' time: the next ask's; the denizens' turns'
                                                //   the same minute, bled_at its low word till one18b, the main RAM's room)
    put(wlabel('burn_due'), (now + 1200) >>> 0, 4);
  } },
];
// ---- A blow (one16, 2026-12-01: the one-path rewrite's step 8, strike (att, def) for every pair, wfight.c's s_strike; the
// referees open to actor against actor): the step's scene (STEPS's: the attacker on the place facing west, the character a
// step south of it), a giant rat on the square west of it (the foe: a second rat, the beast's own cell's too), frail (its
// Strength, Stamina and Will 1: any wound's shock roll fails), well and standing, its mind quiet; each attacker bare-handed
// (an actor's things laid at the character's feet: no weapon to draw, its fists), its blow rigged to land (its d100 1, the
// foe's 100, its impact's first dice 1s: a light wound): the character's "attack the rat" (fighting on ends as the foe falls), an actor's I_ATTACK at the foe.  The
// same round's time, the same RS_ATTACK asked (its aim and steps, at the foe), the same effect (the foe senseless, prone,
// alive), each told the character beside it by the one row ("You strike at the giant rat ...", "The bandit strikes at the
// giant rat ...", "The giant rat bites at the giant rat ...")
const BLOWS = Object.assign({}, STEPS, {
  name: 'dq0blowact', by: 'one16', cycles: 4000e6, attacks: true,
  what: "a blow (wfight.c's s_strike, strike (att, def) for every pair: one16's step 8; the referees' actor against actor): seed 1's start, a frail giant rat west of the attacker, each attacker bare-handed, its blow rigged to land: the character's \"attack the rat\", folk's, a beast's and an ally's I_ATTACK at the rat; the same round, the same RS_ATTACK asked at the foe, the same effect (the foe senseless), each told by the one row; and each actor's blow told after its close-in, the act that led to it (at the turns pace the news in the story's order, WORLD-MODEL.md's 7: hold round 3's order check)",
  lead: [], lead2: ['step south'],
  acts: [
    { row: 'step', variant: 'blow', cmd: 'attack the rat', st: {}, tnorm: o => o.t, rig: [{ kind: 'ATTACK', faces: [1, 100, 1, 1] }], seen: true,
      intent: (K, P, c, j) => j ? { kind: K.I_ATTACK, a: c.foe + 1, b: K.Z_MID } : null, dens: () => false, den: ['wait 1 minute', 'look'] },
  ],
  find(m, h, L, K, at, named, gi) {
    const P = STEPS.find.call(this, m, h, L, K, at, named, gi);
    if (!P) return null;
    const live = [...Array(L.nactors).keys()].filter(k => h[at(k) + L.aState] && h[at(k) + L.aName]), rats = live.filter(k => named(k) === 'giant rat');
    return Object.assign(P, { rats });
  },
  set(m, S, P, c, h, L, K, at, sc) {
    STEPS.set.call(this, m, S, P, Object.assign({}, c, { act: Object.assign({}, c.act, { st: {} }) }), h, L, K, at);
    const rats = [...Array(L.nactors).keys()].filter(j => h[at(j) + L.aState] && h[at(j) + L.aName] && j !== c.k &&
      String.fromCharCode(...h.slice(at(j) + L.aName, at(j) + L.aName + 9)) === 'giant rat');   // (A rat alive, not the attacker,
    const k = c.foe = rats.find(j => j !== S.k.beast) !== undefined ? rats.find(j => j !== S.k.beast) : rats[0];   //   nor the beast's own)
    if (k === undefined) throw new Error('no foe');
    c.fdid = u16(h, at(k) + L.aDid);
    const o = at(k), Rr = dq0Rec(m), q = Rr.at(h[o + L.aDen]), [x, y] = P.west;
    w16(h, o + L.aX, x); w16(h, o + L.aY, y); h[o + L.aSn] = P.sn; h[o + L.aState] = 1; h[o + L.aPos] = K.POS_STANDING; h[o + L.aDoing] = K.DO_WAIT;
    h[o + L.aFace] = 2;
    h[o + L.aAttitude] = Rr.mem[q + Rr.ATTITUDE] = K.AT_INDIFFERENT;
    Rr.mem[q + Rr.X] = x & 255; Rr.mem[q + Rr.X + 1] = x >> 8; Rr.mem[q + Rr.Y] = y & 255; Rr.mem[q + Rr.Y + 1] = y >> 8; Rr.mem[q + Rr.SN] = P.sn;
    w32(h, o + L.aReady, (u32(h, L.now) + 9000) >>> 0);
    h[L.denSeq] = h[L.denSeq] + 1 & 255;
    sc.well(k);
    if (c.type !== 'pc') sc.well(c.k);             // (The attacker well too: a foe of a cell before, come round in shock)
    for (const a of [0, 1, 4]) sc.att(k, a, 1);   // (Frail: its Endurance 1, any wound's shock roll fails)
    if (c.type !== 'pc') {                          // (Bare-handed: its own things laid at the character's feet)
      const did = u16(h, at(c.k) + L.aDid);
      store(m, L, (i, b, oo) => { if (b[oo + L.iWhere] === K.IW_DEN && (b[oo + L.iOwner] | b[oo + L.iHide] << 8) === did) lay(b, oo, L, K, P.sn, ...P.pc); });
    }
  },
  // (Its effect: the foe's state, senseless and prone, alive)
  effect(m, S, P, c, h, L, K, at) {
    const k = c.foe, o = k === undefined ? 0 : at(k);
    return k === undefined ? null : { alive: !!h[o + L.aState] && u16(h, o + L.aDid) === c.fdid, down: h[o + L.aDoing] === K.DO_DOWN, prone: h[o + L.aPos] === K.POS_PRONE };
  },
  // (Each blow told the character beside it by the one row)
  extra(m, S, T, K, out) {
    const f = [];
    for (const [type, re] of [['pc', /You strike at the giant rat with your [a-z]+/], ['folk', /The bandit strikes at the giant rat with (?:its|their) fists/], ['beast', /The giant rat bites at the giant rat/]]) {
      if (!re.test(out)) f.push(type + "'s blow not told: " + re);
    }
    // (The order's: each actor's blow told after its close-in, the act that led to it, since the blow before (the turns
    // pace's news in the story's order, WORLD-MODEL.md's 7, hold round 3's: round 2's 21a46a51 kept the act heard as a
    // line was answered and told it after the answer, "The bandit closes with the giant rat." after its blow, in the next
    // cell's game)
    const p = dq0Prose(out), blow = /(You|The bandit|The giant rat) (?:strikes?|bites?) at the giant rat\b/g;
    let mm, from = 0;
    while ((mm = blow.exec(p))) {
      if (mm[1] !== 'You' && p.lastIndexOf(mm[1] + ' closes with the giant rat.', mm.index) < from) f.push('a blow told before its close-in, the act that led to it: "' + mm[0] + '", no "' + mm[1] + ' closes with the giant rat." since the blow before: ' + JSON.stringify(p.slice(Math.max(from, mm.index - 300), mm.index + 60)));
      from = mm.index + mm[0].length;
    }
    return f;
  }
});

// ---- A throw at an actor (one17, 2026-12-02: the one-path rewrite's step 9, one-path.md's 1.4 and 5's divergence 7; wshoot.c's
// den_shot at any actor, the character's shot's one path: s_mfire, the missile's blow strike (att, def), mfall): BLOWS's scene,
// a frail giant rat west of the thrower, each thrower a taburi in its hand (a thing made to be thrown: the character's kit's,
// an actor's own, the kit's handed it), its throw rigged to land: the character's "throw the taburi at the rat", folk's, a
// beast's and an ally's I_ATTACK at the rat, its aim a shot (AIM_SHOT: wfight.c's den_blow, part shots's den_shot); the same
// round, the same RS_ATTACK asked at the foe (its missile and band), the same effect (the foe senseless, the taburi at its
// feet), each told by the one row; a beast refused by the throw row's hand (none to throw)
const THROWS = Object.assign({}, BLOWS, {
  name: 'dq0throwact', by: 'one17', cycles: 4000e6, attacks: true,
  what: "a throw at an actor (wshoot.c's den_shot at any actor, the character's shot's one path: one17's step 9): seed 1's start, a frail giant rat west of the thrower, each thrower a taburi in its hand, its throw rigged to land: the character's \"throw the taburi at the rat\", folk's, a beast's and an ally's I_ATTACK at the rat, a shot; the same round, the same RS_ATTACK asked at the foe, the same effect (the foe senseless, the taburi at its feet), each told by the one row",
  game: "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k 'taburi,sling,sling stones' -S /ram/s.sc",
  acts: [
    // (A throw at a square (things.c's s_throw_at, every actor's: the character's "throw the taburi 2 west", an actor's I_THROW at
    //   that square): its line walked past the rat, the throw row's time and Throwing test (rigged to pass), where it lands)
    { row: 'throw', variant: 'square', cmd: 'throw the taburi 2 west', st: {}, rig: [...RIG('P_THROW', 'pass'), { kind: 'WORLD', a: 'WD_LINE', faces: [100] }], seen: true,
      intent: (K, P, c, j) => j ? { kind: K.I_THROW, b: 0, t: c.tab, w1: P.west[0] - 1, w2: P.west[1] } : null, dens: () => false, den: ['wait 1 minute', 'look'] },
    // (A shot: the sling in hand, its stones carried; the character's "shoot the rat", an actor's I_ATTACK, AIM_SHOT: the
    //   missile's attack, its dice [attack, defence, impact]: a marginal success, a marginal failure to dodge, one die)
    { row: 'shoot', cmd: 'shoot the rat', st: {}, tnorm: o => o.t, rig: [{ kind: 'ATTACK', faces: [1, 99, 1] }], seen: true, shot: true,
      intent: (K, P, c, j) => j ? { kind: K.I_ATTACK, a: c.foe + 1, b: K.Z_MID | K.AIM_SHOT } : null, dens: () => false, den: ['wait 1 minute', 'look'] },
    { row: 'throw', cmd: 'throw the taburi at the rat', st: {}, tnorm: o => o.t, rig: [{ kind: 'ATTACK', faces: [1, 1, 99, 1] }], seen: true,
      intent: (K, P, c, j) => j ? { kind: K.I_ATTACK, a: c.foe + 1, b: K.Z_MID | K.AIM_SHOT } : null, dens: () => false, den: ['wait 1 minute', 'look'] },
    // (The same throw, the rat it passes struck (the user's, 2026-12-02: "A thing thrown or shot at a square may strike a body
    //   on its line: each body it passes is struck as a stray, a fifth of the time (Combat 17's stray), and judged as a blow at
    //   that body"; one17b's): the world's WD_LINE die rigged to strike it, its blow a stray's (the referee's MS_STRAY, one
    //   die: the rat senseless), the taburi at its feet, no Throwing test asked)
    { row: 'throw', variant: 'stray', cmd: 'throw the taburi 2 west', st: {}, rig: [{ kind: 'WORLD', a: 'WD_LINE', faces: [1] }, { kind: 'ATTACK', faces: [1, 6, 6, 6] }], seen: true,
      intent: (K, P, c, j) => j ? { kind: K.I_THROW, b: 0, t: c.tab, w1: P.west[0] - 1, w2: P.west[1] } : null, dens: () => false, den: ['wait 1 minute', 'look'] },
  ],
  kit(m, h, L, K) {
    let t;
    const out = {};
    store(m, L, (i, b, o) => { const n = { [K.KI_TABURI]: 'taburi', [K.KI_SLING]: 'sling', [K.KI_STONES]: 'stones' }[b[o + L.iKind]]; if (n && out[n] === undefined) out[n] = i; });
    return out;
  },
  set(m, S, P, c, h, L, K, at, sc) {
    BLOWS.set.call(this, m, S, P, c, h, L, K, at, sc);
    const T = S.kit[c.type === 'pc' ? 0 : 1], pc = c.type === 'pc', did = pc ? 0 : u16(h, at(c.k) + L.aDid);
    for (const n of ['taburi', 'sling', 'stones']) if (!T || T[n] === undefined) throw new Error('no ' + n);
    const [tb, to] = itemAt(m, L, T.taburi), [sb, so] = itemAt(m, L, T.sling), [mb, mo] = itemAt(m, L, T.stones);
    tb[to + L.iQty] = 1;
    for (const [b, o] of [[tb, to], [sb, so], [mb, mo]]) lay(b, o, L, K, P.sn, ...(pc ? [P.pc[0], P.pc[1] + 1] : P.pc));   // (Out of the way, the last cell's undone)
    const [hb, ho] = c.act.shot ? [sb, so] : [tb, to];   // (What it holds: its sling, else its taburi)
    c.tab = c.act.shot ? undefined : T.taburi;
    if (pc) {                                       // (In the character's free hand: its light's the other; its stones on it)
      let used = 0;
      store(m, L, (i, bb, oo) => { if (bb[oo + L.iWhere] === K.IW_ACTOR && bb[oo + L.iX] === 0 && (bb[oo + L.iFlags] & 2)) used |= bb[oo + L.iSn]; });
      hb[ho + L.iWhere] = K.IW_ACTOR; w16(hb, ho + L.iX, 0); hb[ho + L.iFlags] = (hb[ho + L.iFlags] & ~4) | 2;
      hb[ho + L.iSn] = used & K.IH_RIGHT ? K.IH_LEFT : K.IH_RIGHT;
      if (c.act.shot) { mb[mo + L.iWhere] = K.IW_ACTOR; w16(mb, mo + L.iX, 0); mb[mo + L.iFlags] &= ~6; }
    } else if (c.type !== 'beast') {                // (In the actor's hand, its own; its stones its own: a beast has none)
      holdBy(hb, ho, L, K, did);
      if (c.act.shot) { holdBy(mb, mo, L, K, did); mb[mo + L.iFlags] &= ~2; }
    }
  },
  // (Its effect: the foe's state (BLOWS's), and where the taburi lies from the foe: at its feet, a hit's)
  effect(m, S, P, c, h, L, K, at) {
    const e = BLOWS.effect.call(this, m, S, P, c, h, L, K, at);
    if (!e || c.tab === undefined) return e;
    const t = itemAt(m, L, c.tab), k = c.foe;
    const lies = t && t[0][t[1] + L.iWhere] === K.IW_SQUARE ? [u16(t[0], t[1] + L.iX) - u16(h, at(k) + L.aX), u16(t[0], t[1] + L.iY) - u16(h, at(k) + L.aY)] : 'held';
    return Object.assign(e, { taburi: lies });
  },
  // (Each throw told the character beside it by the one row)
  extra(m, S, T, K, out) {
    const f = [];
    for (const [type, re] of [['pc', /You throw your taburi at the giant rat/], ['folk', /The bandit throws (?:its|their) taburi at the giant rat/],
      ['pc stray', /You throw the taburi west\.[^>]*Your taburi strikes the giant rat instead/], ['folk stray', /The bandit throws their taburi\.[^>]*Their taburi strikes the giant rat instead/],
      ['pc shot', /You shoot at the giant rat/], ['folk shot', /The bandit shoots at the giant rat/], ['folk aim', /The bandit takes aim at the giant rat./]]) {
      if (!re.test(out)) f.push(type + "'s throw not told: " + re);
    }
    return f;
  }
});

const HARMTOX = Object.assign({}, HARMS, {
  name: 'dq0harmtox', by: 'one15b', cycles: 6000e6, harms: true, endsGame: true, tail: ['wait 1 minute', 'wait 30 minutes'], post2: BLEED,
  what: "a toxin's course (afflict.c's aff_den: the character's course for every body, one15b's): seed 1's start, each body stepping onto a hidden dart trap that poisons (struck, the poison taken, its course rigged to its worst: dead of it, told as a death); the same tests and harms asked, the same effect; and a bleeder dead in the air's ask of the bodies' time, told as a death to the character before it (one15c's)",
  acts: [
    { row: 'step', variant: 'toxin', cmd: 'step west', st: { far: 1 }, rig: [...RIG('P_NOTICE_SIGHT', 'fail'), ...RIG('P_DODGE_HAZARD', 'fail'), { kind: 'TIME', faces: [100, 100, 100, 100] }],
      tnorm: () => 0, intent: harmStep, dens: harmDens, seen: true, den: ['wait 1 minute', 'wait 15 minutes'] },
    // (Each actor's quarter hour: its toxin's course to its death (11 to 15 minutes, its rolls rigged) and the scene kept
    //   in the daylight the bleeder is seen by.  Its half hour before one16d's was cut short by its death, the bug: an
    //   actor's death of its toxin set the character fighting it, its wait cut; waited out whole, the bleeder's scene
    //   came at night, the bandit two squares off unseen by the character's torch)
  ],
  extra(m, S, T, K, out) {
    const f = [];
    for (const c of S.cells) {
      const turns = c.at.map(i => T[i]).filter(Boolean);
      if (c.type === 'pc') {
        for (const w of ["The dart's poison burns in the wound.", 'The poison grips you: you shake and sweat.', 'The poison stops your heart.']) if (!out.includes(w)) f.push('the character poisoned: "' + w + '" not told');
        continue;
      }
      const ev = turns.flatMap(t => t.dens).find(e => e.kind === 'E_FIGHT' && e.who === c.k + 1 && (e.out === FO_POISONED || e.out === 'FO_POISONED'));
      if (!ev || !(ev.ff & 2)) f.push(c.type + ' poisoned not told as a death (E_FIGHT FO_POISONED, dead): ' + JSON.stringify(ev || null));
      const bit = 1 << c.k, times = turns.flatMap(t => t.replies).filter(q => q.kind === K.RS_TIME && q.actor === 255);   // (Its course the referee's:
      if (!times.some(q => q.reply.still & bit)) f.push(c.type + ': no toxin held in it (RS_TIME\'s still)');   //   held, then its death)
      if (!times.some(q => q.reply.killed & bit)) f.push(c.type + ': its death not its toxin\'s (RS_TIME\'s killed)');
    }
    const k = S.bleeder, st = S.post2 && T[S.post2[1]];   // (The bleeder: dead in the step's ask of the bodies' time, told as a death, seen)
    if (k === undefined || !st) f.push('the bleeder\'s step not run: ' + JSON.stringify([k, S.post2]));
    else {
      const bit = 1 << k, h = m.dq0.bank(0), { L } = m.dq0.layout(), o = L.actor + k * L.actorSize;
      if (!st.replies.some(q => q.kind === K.RS_TIME && q.actor === 255 && (q.reply.dead & bit))) f.push('the bleeder not dead in the step\'s ask of the bodies\' time (RS_TIME\'s dead)');
      const ev = st.dens.find(e => e.kind === 'E_FIGHT' && e.who === k + 1);
      if (!ev || (ev.out !== FO_BLED && ev.out !== 'FO_BLED') || !(ev.ff & 2)) f.push('the bleeder dead in the air\'s ask not told as a death (E_FIGHT FO_BLED, dead): ' + JSON.stringify(ev || null));
      if (!/The bandit collapses, bled white\./.test(out)) f.push('"The bandit collapses, bled white." not told the character before it');
      if (h && h[o + L.aState] && u16(h, o + L.aDid) === S.bleederDid) f.push('the bleeder\'s body standing on, dead');
    }
    return f;
  }
});


// ---- Bad air and short of air (one21d, 2026-12-07: the one-path rewrite's step 12, the air every body's; the user's Ac4,
// "A body under water makes for the surface once half its breath is held, folk and beasts alike (a swimming kind's nature
// apart); a body in bad air leaves it by its nature, and is exposed while it's there"): the step's scene (STEPS's), the
// square west of the place a plain floor in a pocket of blackdamp (its middle, its reach none: that square alone;
// strength 2, its lights alight), each body stepping onto it ("step west"; an actor's I_STEP): the same time, the same
// effect, its air as it last stepped its water's record's (the world bank's dwater by who: AQ_BLACK, 2) and its body's
// BM_AIR, the referee told each actor's (RS_TIME's airs).  After the second game's cells (SHORT): a bandit put on the
// place's west square, the pocket's reach one about it, its body in it (BM_AIR, its air), the character beside it, its
// mind free: its first deed a step out of it (keep_off's, part foes's air_out), none a wait; then the same bandit on the
// square again, the pocket gone, the water there six feet deep, sunk (its under 100 of its breath's 150, its next
// minute's test a minute off), its mind free: it makes for the surface (I_TREAD), its swim tested (P_SWIM, rigged to
// pass), up (its under 0).  By their nature (one21e, 2026-12-08: the user's Ac4, "A beast leaves bad air as it flees a foe,
// hurried; folk walk out of it"): the bandit's step out not fleeing, at a walk (its body's gait as the world writes it);
// then a giant rat in the pocket of reach one, its mind free: its first deed a step out before any wait, fleeing it (its
// I_STEP's doing DO_FLEE: keep_off's, part foes's), hurried (its gait a jog as it steps)
const DW_AIR = HL.off('dwater', 'air'), DW_UNDER = HL.off('dwater', 'under'), PC_AT = HL.off('hub', 'pc'), BM_AIR = 0x10, BM_WET = 0x08;
const SHORT = [
  { line: 'wait 1 minute', scene(m, S, h, L, K, at, named, sc) {   // (Exposed: a bandit senseless in the pocket a minute)
    const P = S.P[1];
    if (!P) return;
    const live = [...Array(L.nactors).keys()].filter(k => h[at(k) + L.aState] && h[at(k) + L.aName] && named(k) === 'bandit');
    if (live.length < 2) { S.errs.push('the scenes: two bandits alive after the cells wanted, ' + live.length); return; }
    const [k, l] = live, o = at(k), now = u32(h, L.now), till = (now + 3000) >>> 0;
    S.sleeper = k; S.leaver = l; S.leaverDid = u16(h, at(l) + L.aDid);
    dq0Alone(m, h, L, K, at, [k, l]);
    w32(h, at(l) + L.aReady, till);               // (The other quiet meanwhile)
    airPut(m, S, P, h, L, K, at, k, 0);
    sc.out(k, till);
    w32(h, o + L.aReady, till);
    h[o + L.aDoing] = K.DO_DOWN; h[o + L.aPos] = K.POS_PRONE;
  } },
  { line: 'wait 1 minute', scene(m, S, h, L, K, at, named, sc) {   // (Leaving it: the other bandit in it, its mind free)
    const P = S.P[1], k = S.leaver;
    if (!P || k === undefined) return;
    if (!h[at(k) + L.aState] || u16(h, at(k) + L.aDid) !== S.leaverDid) { S.errs.push('the leaver gone before its scene'); return; }
    dq0Alone(m, h, L, K, at, k);
    airPut(m, S, P, h, L, K, at, k, 1);
    w32(h, at(k) + L.aReady, u32(h, L.now));      // (Its mind free now)
    gaitWatch(m, S, h, L, at, k, 'folk');           // (Its pace as it goes: a walk, one21e's)
  } },
  { line: 'wait 1 minute', scene(m, S, h, L, K, at, named, sc) {   // (Sunk in deep water, half its breath held)
    const P = S.P[1], k = S.leaver;
    S.gw = null;
    if (!P || k === undefined) return;
    const o = at(k), Rr = dq0Rec(m), q = Rr.at(h[o + L.aDen]), [x, y] = P.west;
    if (!h[o + L.aState] || u16(h, o + L.aDid) !== S.leaverDid) { S.errs.push('the diver: the leaver gone'); return; }
    const c = chunkAt(m, P.sn, x, y);
    c.b[c.base + CK_AIR] = 0;                     // (The pocket gone; the square's water six feet deep, STEPS's)
    STEPS.set.call(AIRS, m, S, P, { type: 'pc', act: { st: { wet: 6 } }, obs: {} }, h, L, K, at);
    w16(h, o + L.aX, x); w16(h, o + L.aY, y); h[o + L.aSn] = P.sn; h[o + L.aDoing] = K.DO_WAIT; h[o + L.aPos] = K.POS_STANDING;
    Rr.mem[q + Rr.X] = x & 255; Rr.mem[q + Rr.X + 1] = x >> 8; Rr.mem[q + Rr.Y] = y & 255; Rr.mem[q + Rr.Y + 1] = y >> 8;
    h[o + L.aMove] = (h[o + L.aMove] & ~BM_AIR) | BM_WET;
    const w = m.dq0.bank(WORLD_BANK), d = DWATER_AT + (k + 1) * DWATER_SIZE, now = u32(h, L.now);
    w[d] = 6; w[d + 1] = 1; w[d + DW_UNDER] = 100; w[d + DW_UNDER + 1] = 150;   // (Its depth, sunk, its breath held 100 of 150)
    w[d + 4] = (now + 600) & 255; w[d + 5] = (now + 600) >> 8 & 255;   // (Its next minute's test a minute off)
    w[d + DW_AIR] = 0;
    w32(h, o + L.aReady, now);
    h[L.denSeq] = h[L.denSeq] + 1 & 255;
    sc.rig(RIG('P_SWIM', 'pass'));
  } },
  { line: 'wait 1 minute', scene(m, S, h, L, K, at, named, sc) {   // (A beast in bad air, its mind free: fleeing it, one21e's)
    const P = S.P[1], k = S.k.beast;
    if (!P || k === undefined) return;
    dq0Alone(m, h, L, K, at, k);
    airPut(m, S, P, h, L, K, at, k, 1);
    w32(h, at(k) + L.aReady, u32(h, L.now));
    gaitWatch(m, S, h, L, at, k, 'beast');
  } },
];
// (Actor k put on the place's west square, standing, indifferent, in a pocket of blackdamp (strength 2) there of reach r, its
//   body in it as it last stepped (BM_AIR, its air): the character on the place facing west)
function airPut(m, S, P, h, L, K, at, k, r) {
  const o = at(k), Rr = dq0Rec(m), q = Rr.at(h[o + L.aDen]), [x, y] = P.west;
  STEPS.set.call(AIRS, m, S, P, { type: 'pc', act: { st: {} }, obs: {} }, h, L, K, at);
  w16(h, o + L.aX, x); w16(h, o + L.aY, y); h[o + L.aSn] = P.sn; h[o + L.aState] = 1; h[o + L.aPos] = K.POS_STANDING; h[o + L.aDoing] = K.DO_WAIT;
  h[o + L.aFace] = 2;
  h[o + L.aAttitude] = Rr.mem[q + Rr.ATTITUDE] = K.AT_INDIFFERENT;
  Rr.mem[q + Rr.X] = x & 255; Rr.mem[q + Rr.X + 1] = x >> 8; Rr.mem[q + Rr.Y] = y & 255; Rr.mem[q + Rr.Y + 1] = y >> 8; Rr.mem[q + Rr.SN] = P.sn;
  h[o + L.aMove] |= BM_AIR;
  m.dq0.bank(WORLD_BANK)[DWATER_AT + (k + 1) * DWATER_SIZE + DW_AIR] = 1 << 4 | 2;
  h[L.denSeq] = h[L.denSeq] + 1 & 255;
  const c = chunkAt(m, P.sn, x, y);
  c.b[c.base + CK_AIR] = 1 << 4 | 2; c.b[c.base + CK_AX] = c.lx; c.b[c.base + CK_AY] = c.ly; c.b[c.base + CK_AR] = r; c.b[c.base + CK_AAT] = 0;
}
const AIRS = Object.assign({}, STEPS, {
  name: 'dq0airact', by: 'one21d', cycles: 5000e6, post2: SHORT,
  what: 'bad air and short of air (step 12\'s: the air every body\'s, the user\'s Ac4 "Short of air"): seed 1\'s start, the square west of the actor in a pocket of blackdamp, each body stepping into it: its time, its air as it last stepped (the world bank\'s dwater by who) and its body\'s BM_AIR the character\'s, the referee told each actor\'s; then a bandit in a pocket leaving it first, and sunk in deep water, half its breath held, making for the surface (I_TREAD, its swim tested); leaving bad air by its nature (the user\'s Ac4, 2026-12-08): the bandit walking out of it, a giant rat fleeing it at a jog',
  acts: [
    { row: 'step', variant: 'air', cmd: 'step west', st: { air: 1 }, tnorm: tstep(() => 0), intent: (K, P) => ({ kind: K.I_STEP, a: K.DE_MOVED, b: 1, w1: 6, w2: 1 }) },
  ],
  set(m, S, P, c, h, L, K, at) {
    STEPS.set.call(this, m, S, P, c, h, L, K, at);
    const q = chunkAt(m, P.sn, ...P.west);        // (Its pocket: the square alone, blackdamp of strength 2)
    q.b[q.base + CK_AIR] = 1 << 4 | 2; q.b[q.base + CK_AX] = q.lx; q.b[q.base + CK_AY] = q.ly; q.b[q.base + CK_AR] = 0; q.b[q.base + CK_AAT] = 0;
  },
  effect(m, S, P, c, h, L, K, at) {
    const pc = c.type === 'pc', out = STEPS.effect.call(this, m, S, P, c, h, L, K, at), w = m.dq0.bank(WORLD_BANK);
    out.air = w ? w[DWATER_AT + (pc ? 0 : c.k + 1) * DWATER_SIZE + DW_AIR] >> 4 : -1;   // (Its kind: its strength the draught's,
                                                //   the stratum's as each steps)
    out.marked = !!(h[(pc ? PC_AT : at(c.k)) + L.aMove] & BM_AIR);
    return out;
  },
  extra(m, S, T, K, out) {
    const f = [];
    const j = S.sleeper, k = S.leaver, l0 = S.post2 && T[S.post2[0]], l1 = S.post2 && T[S.post2[1]], l2 = S.post2 && T[S.post2[2]], l3 = S.post2 && T[S.post2[3]];
    if (j === undefined || k === undefined || !l0 || !l1 || !l2 || !l3) return [...f, 'the scenes not run: ' + JSON.stringify([j, k, S.post2])];
    const airs = l0.replies.filter(q => q.kind === K.RS_TIME && q.actor === 255).map(q => q.ask.airs);
    if (!airs.some(a => a && ((Array.isArray(a) ? a[j >> 1] : a >> 8 * (j >> 1)) >> 4 * (j & 1) & 15))) f.push('senseless in the pocket a minute, its air not told the referee (RS_TIME airs): ' + JSON.stringify(airs));
    const mine = t => t.intents.filter(e => e.who === k + 1 && e.kind !== 'I_DONE');
    const i1 = mine(l1).map(e => e.kind), st = i1.indexOf('I_STEP'), wt = i1.indexOf('I_WAIT');
    if (st < 0 || (wt >= 0 && wt < st)) f.push('in bad air, no step out of it before a wait: ' + JSON.stringify(i1));
    else if (mine(l1)[st].raw.x[0] === K.DO_FLEE) f.push('the bandit\'s step out of bad air fleeing it, not walking');   // (By their nature, one21e's)
    const g = S.gaits || {};
    if (!g.folk || g.folk.includes(GA_JOG) || !g.folk.includes(GA_WALK)) f.push('the bandit not walking out of bad air (its gaits ' + JSON.stringify(g.folk) + ')');
    const b = S.k.beast, i3 = b === undefined ? [] : l3.intents.filter(e => e.who === b + 1 && e.kind !== 'I_DONE'), s3 = i3.findIndex(e => e.kind === 'I_STEP'), w3 = i3.findIndex(e => e.kind === 'I_WAIT');
    if (s3 < 0 || (w3 >= 0 && w3 < s3)) f.push('the giant rat in bad air, no step out of it before a wait: ' + JSON.stringify(i3.map(e => e.kind)));
    else if (i3[s3].raw.x[0] !== K.DO_FLEE) f.push('the giant rat\'s step out of bad air not fleeing it (its doing ' + i3[s3].raw.x[0] + ')');
    if (!g.beast || !g.beast.includes(GA_JOG)) f.push('the giant rat\'s step out of bad air not hurried (its gaits ' + JSON.stringify(g.beast) + ')');
    const i2 = mine(l2);
    if (!i2.some(e => e.kind === 'I_TREAD')) f.push('sunk, half its breath held, not making for the surface (I_TREAD): ' + JSON.stringify(i2.map(e => e.kind)));
    if (!l2.replies.some(q => q.kind === K.RS_TEST && q.actor === k + 1)) f.push('its swim not tested as it made for the surface (RS_TEST)');
    const w = m.dq0.bank(WORLD_BANK);
    if (w && w[DWATER_AT + (k + 1) * DWATER_SIZE + DW_UNDER] === 100) f.push('still under, its breath held 100, after making for the surface');
    return f;
  }
});

// ---- The dead and bad air (one21e, 2026-12-08: the one-path rewrite's step 12; the user's Ac4, "The dead don't breathe:
// bad air and deep water don't harm them, and they neither leave bad air nor make for the surface"): the step's scene
// (STEPS's; its theme's factions brigands, the dead (skeletons) and vermin: a skeleton among the actors as the game
// begins), no cells; after the second game's look: a skeleton stepping into a pocket of blackdamp on the place's west
// square (the square alone, dq0airact's cell's): there, not marked in it (its body's BM_AIR clear; its water's record's
// air the pocket's, its flames'), its air never told the referee (RS_TIME's airs); then, the pocket gone, stepping into
// water six feet deep, its breath spent (its under 200 seconds, dq0harmact's drowning's), its swim rigged to a critical
// failure: sunk (its swim 1), alive, its under not counted; then its mind free a minute, sunk so: no I_TREAD (a breathing
// body makes for the surface, dq0airact's).  A beast leaving bad air fleeing it, folk walking, are dq0airact's scenes
const GA_WALK = 2, GA_JOG = 3;
const deadOf = (h, L, at, named) => [...Array(L.nactors).keys()].find(k => h[at(k) + L.aState] && h[at(k) + L.aName] && named(k) === 'skeleton');
// (Actor k's gait as the world writes its body, each value written, till the next scene's: S.gaits[key])
function gaitWatch(m, S, h, L, at, k, key) {
  const g = (S.gaits = S.gaits || {})[key] = [];
  S.gw = key;
  parityWatch(m, at(k) + L.aGait, (v, i) => { if (S.gw !== key) return true; if (i === 0) g.push(v & 255); return false; });
}
// (Actor k on the place, standing, indifferent, its mind quiet (its ready far), the square west of it as st has it (STEPS's
//   set: plain, or water st.wet deep), its step west posted; the character a step south of the place, as the game left it)
function deadStep(m, S, P, h, L, K, at, k, st, sc) {
  const o = at(k), Rr = dq0Rec(m), q = Rr.at(h[o + L.aDen]), [x, y] = P.spot;
  STEPS.set.call(AIRDEAD, m, S, P, { type: 'beast', k, act: { st }, obs: {} }, h, L, K, at);
  w16(h, L.pcX, P.pc[0]); w16(h, L.pcY, P.pc[1]);   // (The character off the place: where it stood, a step south)
  w16(h, o + L.aX, x); w16(h, o + L.aY, y); h[o + L.aSn] = P.sn; h[o + L.aState] = 1; h[o + L.aPos] = K.POS_STANDING; h[o + L.aDoing] = K.DO_WAIT;
  h[o + L.aFace] = 6;
  h[o + L.aAttitude] = Rr.mem[q + Rr.ATTITUDE] = K.AT_INDIFFERENT;
  Rr.mem[q + Rr.X] = x & 255; Rr.mem[q + Rr.X + 1] = x >> 8; Rr.mem[q + Rr.Y] = y & 255; Rr.mem[q + Rr.Y + 1] = y >> 8; Rr.mem[q + Rr.SN] = P.sn;
  h[o + L.aMove] &= ~(BM_AIR | BM_WET);
  w32(h, o + L.aReady, (u32(h, L.now) + 9000) >>> 0);
  h[L.denSeq] = h[L.denSeq] + 1 & 255;
  dq0Intent(h, L, K.I_STEP, k, { a: K.DE_MOVED, b: 1, w1: 6, w2: 1 });
}
// (What a scene leaves of the skeleton: where it stands from the place, its marks, its water's record)
function deadRead(m, S, P, h, L, at) {
  const k = S.dead, o = at(k), w = m.dq0.bank(WORLD_BANK), d = DWATER_AT + (k + 1) * DWATER_SIZE;
  return { at: [u16(h, o + L.aX) - P.spot[0], u16(h, o + L.aY) - P.spot[1]], alive: !!(h[o + L.aState] && u16(h, o + L.aDid) === S.deadDid),
    air: !!(h[o + L.aMove] & BM_AIR), wet: !!(h[o + L.aMove] & BM_WET), kind: w ? w[d + DW_AIR] >> 4 : -1, swim: w ? w[d + 1] : -1, under: w ? w[d + DW_UNDER] : -1 };
}
const DEADS = [
  { line: 'wait 1 minute', scene(m, S, h, L, K, at, named, sc) {   // (The dead stepping into bad air)
    const P = S.P[1], k = deadOf(h, L, at, named);
    if (!P) return;
    if (k === undefined) { S.errs.push('no skeleton alive for the dead\'s scenes: ' + JSON.stringify(S.names)); return; }
    S.dead = k; S.deadDid = u16(h, at(k) + L.aDid);
    dq0Alone(m, h, L, K, at, k);
    deadStep(m, S, P, h, L, K, at, k, {}, sc);
    const c = chunkAt(m, P.sn, ...P.west);        // (Its pocket: the square alone, blackdamp of strength 2: dq0airact's)
    c.b[c.base + CK_AIR] = 1 << 4 | 2; c.b[c.base + CK_AX] = c.lx; c.b[c.base + CK_AY] = c.ly; c.b[c.base + CK_AR] = 0; c.b[c.base + CK_AAT] = 0;
  } },
  { line: 'wait 1 minute', scene(m, S, h, L, K, at, named, sc) {   // (The dead stepping into deep water, its breath spent)
    const P = S.P[1], k = S.dead;
    if (!P || k === undefined) return;
    S.deadAir = deadRead(m, S, P, h, L, at);
    if (!S.deadAir.alive) { S.errs.push('the skeleton gone before its water'); return; }
    const c = chunkAt(m, P.sn, ...P.west);
    c.b[c.base + CK_AIR] = 0;                     // (The pocket gone)
    dq0Alone(m, h, L, K, at, k);
    deadStep(m, S, P, h, L, K, at, k, { wet: 6 }, sc);
    const w = m.dq0.bank(WORLD_BANK), d = DWATER_AT + (k + 1) * DWATER_SIZE;
    w[d] = 0; w[d + 1] = 0; w[d + DW_UNDER] = 200; w[d + DW_AIR] = 0;   // (Dry, not swimming, its breath spent: 200 seconds under)
    sc.rig(RIG('P_SWIM', 'badly'));               // (A critical failure: it sinks, dq0harmact's drowning's)
  } },
  { line: 'wait 1 minute', scene(m, S, h, L, K, at, named, sc) {   // (Sunk, its mind free a minute)
    const P = S.P[1], k = S.dead;
    if (!P || k === undefined || !S.deadAir) return;
    S.deadSunk = deadRead(m, S, P, h, L, at);
    if (!S.deadSunk.alive) return;
    w32(h, at(k) + L.aReady, u32(h, L.now));
    h[L.denSeq] = h[L.denSeq] + 1 & 255;
  } },
];
const AIRDEAD = Object.assign({}, STEPS, {
  name: 'dq0airdead', by: 'one21e', cycles: 4000e6, post2: DEADS, acts: [],
  pre: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc', "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt",
    "echo 'faction | Dead | skel | 0-0 | 10 | - | 0 | w | -' >> /ram/g/theme.txt", "echo 'faction | Vermin | rat | 0-0 | 30 | - | 0 | w | -' >> /ram/g/theme.txt"],
  what: 'the dead and bad air (step 12\'s: the user\'s Ac4, "The dead don\'t breathe: bad air and deep water don\'t harm them, and they neither leave bad air nor make for the surface"): seed 1\'s start, skeletons among the actors; a skeleton stepping into a pocket of blackdamp, not marked in it nor its air told the referee; then into deep water, its breath spent, its swim a critical failure: sunk and alive, its under not counted, and not making for the surface',
  extra(m, S, T, K, out) {
    const f = [], l = j => S.post2 && T[S.post2[j]];
    if (!l(2)) return ['the scenes not run: ' + JSON.stringify(S.post2)];
    const mine = (t, k) => t.intents.filter(e => e.who === k + 1 && e.kind !== 'I_DONE');
    const k = S.dead, a = S.deadAir, w = S.deadSunk;
    if (k === undefined || !a || !w) return [...f, 'the dead\'s scenes not run: ' + JSON.stringify([k, a, w])];
    if (a.at[0] !== -1 || a.at[1] !== 0) f.push('the skeleton not stepped into the pocket: ' + JSON.stringify(a));
    else if (a.air || a.kind !== 1) f.push('the skeleton in the pocket marked in bad air, or its air not the pocket\'s: ' + JSON.stringify(a));
    const airs = l(0).replies.filter(q => q.kind === K.RS_TIME && q.actor === 255).map(q => q.ask.airs);
    if (airs.some(x => x && ((Array.isArray(x) ? x[k >> 1] : x >> 8 * (k >> 1)) >> 4 * (k & 1) & 15))) f.push('the skeleton\'s air told the referee (RS_TIME airs): ' + JSON.stringify(airs));
    if (!w.alive) f.push('the skeleton drowned, sunk with its breath spent');
    else if (w.at[0] !== -1 || w.swim !== 1 || w.under !== 200) f.push('the skeleton not sunk in the deep water, its under not as it was (200): ' + JSON.stringify(w));
    if (l(1).dens.some(e => e.kind === 'E_FIGHT' && e.who === k + 1 && (e.out === FO_DROWNED || e.out === 'FO_DROWNED'))) f.push('the skeleton told drowned');
    if (!l(1).replies.some(q => q.kind === K.RS_TEST && q.actor === k + 1)) f.push('the skeleton\'s swim not tested as it stepped into the deep water');
    if (mine(l(2), k).some(e => e.kind === 'I_TREAD')) f.push('the skeleton made for the surface (I_TREAD)');
    return f;
  }
});

module.exports = {
  tests: [
    parityTest(DOORS),
    parityTest(PORTALS),
    parityTest(UNLOCKS),
    parityTest(THINGS),
    parityTest(LIDS),
    parityTest(LIGHTS),
    parityTest(LIGHTACT),
    parityTest(SEARCH),
    parityTest(DIGS),
    parityTest(FLIGHT),
    parityTest(ROBS),
    parityTest(ROBACT),
    parityTest(FEEDS),
    parityTest(STEPS),
    parityTest(HARMS),
    parityTest(HARMTOX),
    parityTest(BLOWS),
    parityTest(THROWS),
    parityTest(AIRS),
    parityTest(AIRDEAD),
  ]
};
