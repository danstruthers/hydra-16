// ****************************************************************************
// denizens.js - Dingus Quest Zero's tests: the denizens, their minds and their places.  (tests.js, the index: the suites in
// their order; ../../lib: the helpers they share)
'use strict';
const fs = require('fs');
const path = require('path');
const { card, typed } = require('../../lib/common.js');
const {
  T_ROCK, T_FLOOR, T_WALL, T_CORR, T_WINDOW, CHUNK_BYTES, CHUNK_KEPT, WORLD_BANK_N, CSLOT_AT, CK_TILE, CK_ROOM, liveChunks, stratumRec,
  dq0Story, dq0Prose, inTurn, dq0Answers, dq0Turns, dq0Ev, dq0Rep, dq0Evs, dq0Need, dq0Never, dq0Carried, dq0Named, DQ0_I,
  dq0Act, dq0Told, dq0Den, dq0DoorAct, dq0DenWord,
  dq0Typed, dq0Portal, dq0Rec, dq0Scene, dq0SceneNow, dq0PcShock, dq0Aware, dq0PortalAt, dq0OnWords, dq0Timer, dq0Alone, dq0Paces, dq0Own, dq0WhenFree,
  dq0Asks, dq0HeldPaces, dq0PlayLetters, dq0FightPause,
  dq0Ad, dq0Root, dq0Holder, dq0Intent, dq0Game
} = require('../../lib/dq0.js');
const { target, D17 } = require('../../lib/trends.js');   // (The user's targets, D17, at 115,200 baud: each measure kept, those over and past 90% listed after the tests)
const TESTS = path.join(__dirname, '..', '..');   // (The tests' folder: their fixtures')
// (dq0lockerrand's: each game's task slowed through its scene's line, its extra cycles an instruction: none; the minds by
// 3 and 20; the world by 3, 8 and 20 (8 and 20 part the games at db6be65d))
const LOCK_ERRAND_SLOW = [[null, 0], ['T_DENIZENS', 3], ['T_DENIZENS', 20], ['T_WORLD', 3], ['T_WORLD', 8], ['T_WORLD', 20]];
// (dq0fetch's seed 21 rat won over in two coaxes, dice2: the character's P_ANIMALS tests rigged, a pass (wary to
// indifferent) then a critical success (indifferent to allied), as the game was written for)
const RAT_WON = [{ kind: 'TEST', a: 'P_ANIMALS', actor: -1, uses: 1, grade: 'pass' }, { kind: 'TEST', a: 'P_ANIMALS', actor: -1, uses: 1, grade: 'well' }];
// (dq0hoard's second game's robber, dice2: the brown orc carrying its takings home (the minds' akeep AK_TAKE) found its
// way blocked by its mates come to watch the character, and fled for good; its mates sent off, it goes home now (its
// fled and its ready the minds' and the hub's, poked): a scene's call)
const robberHome = m => (h, L, K, at) => {
  const ram = dq0LaterRam(m), ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'));
  const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && (ram[ad('akeep') + j] & 0x80));
  if (k === undefined) return;
  dq0Alone(m, h, L, K, at, k);
  ram[ad('fled') + k] = 0;
  for (let i = 0; i < 4; i++) h[at(k) + L.aReady + i] = h[L.hubNow + i];
};
// (A scene's call: the first bandit put dx, dy from the character, standing, about its business, facing face if given
// (dq0lurk's and dq0robrest's robbers, dice2: since the minds' keyed decisions they keep to their hall, none coming to
// sense it))
const BANDIT_AT = (m, dx, dy, face) => (h, L, K, at, named) => {
  const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
  if (k === undefined) return;
  const x = (h[L.pcX] | h[L.pcX + 1] << 8) + dx, y = (h[L.pcY] | h[L.pcY + 1] << 8) + dy, o = at(k), R = dq0Rec(m), q = R.at(h[o + L.aDen]);
  h[o + L.aX] = x & 255; h[o + L.aX + 1] = x >> 8; h[o + L.aY] = y & 255; h[o + L.aY + 1] = y >> 8; h[o + L.aSn] = h[L.pcSn];
  h[o + L.aPos] = K.POS_STANDING; h[o + L.aDoing] = K.DO_ROAM;
  if (face !== undefined) h[o + L.aFace] = face;
  R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8; R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8; R.mem[q + R.SN] = h[L.pcSn];
  h[L.denSeq] = h[L.denSeq] + 1 & 255;
};
// The giant rat coaxed (the friendliest of them) put before the character, facing it, as a coaxing's typed: the one the
// first coaxed, seen (fix3, 2026-11-25: a social verb's hearer perceived, S1; the coaxed rat keeping its distance, gone
// from sight, was coaxed again unseen till then, "You look for the giant rat." and won over all the same)
const COAXED = m => (h, L, K, at, named) => {
  const ks = [...Array(L.nactors).keys()].filter(j => h[at(j) + L.aState] && named(j) === 'giant rat').sort((x, y) => h[at(y) + L.aAttitude] - h[at(x) + L.aAttitude]);
  if (!ks.length) return;
  const d = h[L.pcFace] & 7, x = (h[L.pcX] | h[L.pcX + 1] << 8) + [0, 1, 1, 1, 0, -1, -1, -1][d], y = (h[L.pcY] | h[L.pcY + 1] << 8) + [-1, -1, 0, 1, 1, 1, 0, -1][d];
  BANDIT_AT_K(m, h, L, K, at, ks[0], x, y);
};
const BANDIT_AT_K = (m, h, L, K, at, k, x, y) => {
  const o = at(k), R = dq0Rec(m), q = R.at(h[o + L.aDen]);
  h[o + L.aX] = x & 255; h[o + L.aX + 1] = x >> 8; h[o + L.aY] = y & 255; h[o + L.aY + 1] = y >> 8; h[o + L.aSn] = h[L.pcSn];
  h[o + L.aPos] = K.POS_STANDING;
  R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8; R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8; R.mem[q + R.SN] = h[L.pcSn];
  h[L.denSeq] = h[L.denSeq] + 1 & 255;
};
// (dq0wayheld's and dq0denwayheld's: the user's rule of 2026-12-10, a walk cut short by a denizen walked on only if the
// way has cleared since the stop) A straight way of n squares on the character's stratum (its live chunks), level, no one
// on it, the nearest the character: narrow, a passage's (each square a passage's, the two beside it across the way
// neither floor nor passage: no way round a body on it); else a room's floor, floor on one side or both, no one on it (a
// way round one); [[x, y], ...] in order, or null
function wayRun(m, h, L, n, narrow) {
  const u16 = o => h[o] | h[o + 1] << 8, sn = h[L.pcSn], S = stratumRec(m, sn), C = S && liveChunks(m, sn);
  if (!C) return null;
  const at = (x, y, o) => { const b = C[((x - S.x0) >> 5) + ',' + ((y - S.y0) >> 5)]; return b ? b[o + ((y - S.y0) & 31) * 32 + ((x - S.x0) & 31)] : -1; };
  const tile = (x, y) => { const t = at(x, y, CK_TILE); return t < 0 ? -1 : t & 15; }, open = (x, y) => [T_FLOOR, T_CORR].includes(tile(x, y));
  const taken = (x, y) => [...Array(L.nactors).keys()].some(k => { const o = L.actor + k * L.actorSize; return h[o + L.aState] && h[o + L.aSn] === sn && u16(o + L.aX) === x && u16(o + L.aY) === y; });
  const px = u16(L.pcX), py = u16(L.pcY);
  let best = null;
  for (const key of Object.keys(C)) {
    const [cx, cy] = key.split(',').map(Number);
    for (let j = 0; j < 32 * 32; j++) {
      const x0 = S.x0 + cx * 32 + (j & 31), y0 = S.y0 + cy * 32 + (j >> 5), z = at(x0, y0, CK_TILE + 1024);
      for (const [dx, dy] of [[1, 0], [0, 1], [-1, 0], [0, -1]]) {
        const sq = [];
        for (let s = 0; s < n; s++) {
          const x = x0 + s * dx, y = y0 + s * dy, a = open(x + dy, y + dx), b = open(x - dy, y - dx);
          if (tile(x, y) !== (narrow ? T_CORR : T_FLOOR) || at(x, y, CK_TILE + 1024) !== z || taken(x, y) ||
            (narrow ? a || b : !(a && !taken(x + dy, y + dx)) && !(b && !taken(x - dy, y - dx)))) break;
          sq.push([x, y]);
        }
        const d = Math.abs(x0 - px) + Math.abs(y0 - py);
        if (sq.length === n && (!best || d < best.d)) best = { d, sq };
      }
    }
  }
  return best && best.sq;
}
// (A scene's: the character put on x, y, facing the way to tx, ty)
const PC_AT = (x, y, tx, ty) => (h, L) => {
  h[L.pcX] = x & 255; h[L.pcX + 1] = x >> 8; h[L.pcY] = y & 255; h[L.pcY + 1] = y >> 8;
  h[L.pcFace] = [[0, -1], [1, -1], [1, 0], [1, 1], [0, 1], [-1, 1], [-1, 0], [-1, -1]].findIndex(([dx, dy]) => dx === Math.sign(tx - x) && dy === Math.sign(ty - y));
};
// (A scene's: denizen den (its actor's slot as the scene's built) put on x, y of the character's stratum, its record and its
// body, standing, friendly, about its business and not free again for some five minutes, so it stays where it's put;
// BODY_AT its body alone, the world's part of a scene (one at once, as a walk's under way: the minds' records the hub's
// again as they're next written back), true if it's put)
const denSlot = (h, L, den) => [...Array(L.nactors).keys()].find(k => h[L.actor + k * L.actorSize + L.aState] && h[L.actor + k * L.actorSize + L.aDen] === den);
const DEN_AT = (m, den, x, y, tenths = 3000) => (h, L, K, at) => {
  const k = denSlot(h, L, den);
  if (k === undefined) return;
  const R = dq0Rec(m), q = R.at(den), far = tenths + (h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16);
  BANDIT_AT_K(m, h, L, K, at, k, x, y);
  h[at(k) + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_FRIENDLY;
  h[at(k) + L.aDoing] = K.DO_ROAM;
  for (let i = 0; i < 4; i++) h[at(k) + L.aReady + i] = far >>> (8 * i) & 255;
};
const BODY_AT = (den, x, y) => (h, L, K, at) => {
  const k = denSlot(h, L, den);
  if (k === undefined) return;
  const o = at(k);
  h[o + L.aX] = x & 255; h[o + L.aX + 1] = x >> 8; h[o + L.aY] = y & 255; h[o + L.aY + 1] = y >> 8; h[o + L.aSn] = h[L.pcSn];
  h[o + L.aPos] = K.POS_STANDING;
  h[L.denSeq] = h[L.denSeq] + 1 & 255;
  return true;
};
// (A test's own hub-write hook (the recorder's, m.dq0.hook): a scene posted (p: { fn, why }) as the character first moves
// off its square after arm(p), a walk under way: the hub's own write of its square; then, if p.then ({ at, fn, why }),
// another as the walk stops with the character on square at: the hub's write of its ready, the stop's free_now)
function wayArm(m) {
  let armed = null;
  return p => {
    armed = p;
    if (m.dq0.wayHook) return;
    const h0 = m.dq0.hook;
    m.dq0.hook = (k, off, v, T) => {
      h0(k, off, v, T);
      if (!armed || !m.dq0.layout) return;
      const { L } = m.dq0.layout();
      if (m.sharedBanks()[k] !== m.dq0.bank(0)) return;
      if (armed.halt) {                         // (The walk's stop: its ready, free_now's, as it stands before the body)
        const h = m.dq0.bank(0), p = armed.halt.at;
        if (off !== L.pcReady || (h[L.pcX] | h[L.pcX + 1] << 8) !== p[0] || (h[L.pcY] | h[L.pcY + 1] << 8) !== p[1]) return;
        const q = armed.halt;
        armed = null;
        dq0SceneNow(m, q.fn, null, q.why);
        return;
      }
      if (off !== L.pcX && off !== L.pcY) return;
      const q = armed;
      armed = null;
      dq0SceneNow(m, q.fn, q.then ? () => { armed = { halt: q.then }; } : null, q.why);
    };
    m.dq0.wayHook = true;
  };
}
// (dq0wayheld's games: each its own walk over (cmd) to a thing dropped (drop; dq0 -k's kit), a rat put on square at of
// the way's n as it's under way: narrow a passage's (else a room's floor: a way round the rat), off the rat gone again as
// the walk stops before it, foe the walk a close-in to the other rat; first the rat on the way's first square before it's
// typed, the walk refused at its first step; door the UI's walk to a feature, its own lines: seed 3's passage outside the
// cell (dq0doorfar's), 'hit the door', the closed one two squares west, a rat on the square between.  see: turned round
// twice as it's put at its way's end, so it sees the rat on its way (its look made there: the senses' record from where
// it stood before the scene till then).  dark: the lit torch left at the way's far end, the rat on its way (its square at)
// before it's typed not seen: the walk sets out and meets it, "Something is in the way." (WORLD-MODEL.md's S1, bw's,
// 2026-12-11).  feat: the UI's walk to a feature on a room's floor (featRun's: a door on a room two squares deep, walked
// up to first from six squares along its wall; the scene's rat comes some three squares into a walk, wayArm's, so a walk
// of six, and a lantern lit, its reach six squares, the door seen from there), a rat put on its way's square at as it's
// under way: a way round it, walked round and the door examined; wall, another put across the room beside it: no way
// round, its end, told once)
const WAY_GAMES = [
  { id: 'take', kit: ' -k sword', narrow: true, n: 12, at: 7, drop: ['drop the sword'], cmd: 'take the sword' },
  { id: 'round', kit: ' -k sword', narrow: false, n: 9, at: 6, drop: ['drop the sword'], cmd: 'take the sword' },
  { id: 'off', kit: ' -k sword', narrow: true, n: 12, at: 7, off: true, drop: ['drop the sword'], cmd: 'take the sword' },
  { id: 'kept', kit: '', narrow: true, n: 12, at: 7, drop: ['drop the backpack'], cmd: 'search the backpack' },
  { id: 'goto', kit: ' -k sword', narrow: true, n: 12, at: 7, drop: ['drop the sword'], cmd: 'go to the sword' },
  { id: 'close', kit: '', narrow: true, n: 12, at: 7, foe: true, drop: ['drop the lit torch'], cmd: 'go to the rat' },
  { id: 'gather', kit: ' -k arrows', narrow: true, n: 12, at: 7, drop: ['drop the arrows', 'drop the lit torch'], cmd: 'gather the arrows' },
  { id: 'take1', kit: ' -k sword', narrow: true, n: 12, at: 1, first: true, see: true, drop: ['drop the sword'], cmd: 'take the sword' },
  { id: 'kept1', kit: '', narrow: true, n: 12, at: 1, first: true, see: true, drop: ['drop the backpack'], cmd: 'search the backpack' },
  { id: 'close1', kit: '', narrow: true, n: 12, at: 1, first: true, dark: true, foe: true, drop: ['drop the lit torch'], cmd: 'go to the rat' },
  { id: 'gather1', kit: ' -k arrows', narrow: true, n: 12, at: 1, first: true, dark: true, drop: ['drop the arrows', 'drop the lit torch'], cmd: 'gather the arrows' },
  { id: 'door1', kit: '', narrow: true, at: 1, first: true, door: [32721, 32724], cmd: '1', lines: ['look', 'step west', 's', 'look', 'hit the door', '1', 'look', 'inventory'] },
  { id: 'dark', kit: ' -k sword', narrow: true, n: 12, at: 2, first: true, dark: true, drop: ['drop the sword', 'drop the lit torch'], cmd: 'take the sword' },
  { id: 'feat', kit: ' -k lantern', feat: true, at: 5, see: true, drop: ['light the lantern'], cmd: 'examine the door ahead' },
  { id: 'featx', kit: ' -k lantern', feat: true, wall: true, at: 5, see: true, drop: ['light the lantern'], cmd: 'examine the door ahead' },
];
// (dq0denwalkto's and dq0denmeat's, aim's: the user's P2, the character's walk over and every actor's the same, it ends
// beside the thing and takes it there) A walk of a denizen's to a thing it wants (dq0d.c's s_take_way: the world's
// TW_SEEN, its offsets from the square it asked from): the passage's squares (wayRun's, WALK_N of them, narrow: no way
// round a body on it: seed 1's and seed 3's have fourteen), the character at its square 0, in the dark; the denizen put
// idle on square WALK_AT, the thing three squares on, on WALK_THING, the passage going on four past it to the end; the
// lit torch on WALK_LIGHT, the square before the thing, so its light (four squares each way: light.c's) lights every
// square a walk or a stale put uses, the character's view of them fresh (turned about twice at the end: a scene's put
// leaves its last look's marks), as the turns pace moves a denizen out of the character's sight coarsely (s_coarse's),
// not on its walk; WALK_SEEN those squares, first and last, all to be in its sight (T_VIS).  WALK_GAMES dq0denwalkto's:
// walk, the walk alone; the stale ones, as the world first tells it it sees the thing (TW_SEEN, denTrack's): hid, the
// thing hidden (unsensed as it comes); back, the denizen put three squares past it (walked off within its sight's four
// squares); off, five short of it, two behind where it set out (walked off beyond them), its next look due at once.
// Aim's second round's: short, the walk with its home's leash ending on square WALK_AT (its home lim squares behind
// it, walkLeash's: the thing beyond its leash, the walk unleashed, WORLD-MODEL.md's P1); free, as it's told it sees the
// thing its look and its turn put off, then won over (allied, following), sent to fetch the chalk lying on WALK_CHALK
// (its errand's square in afx, afy, order's), let go (dismissed: friendly, no errand), and put on WALK_FREE, its look
// due at once (what it saw before its errand forgotten as it was given, never read from the errand's square).
// walkVis: the passage's squares the character sees now (T_VIS), a string of 1s and 0s
const WALK_N = 14, WALK_AT = 6, WALK_THING = 9, WALK_LIGHT = 8, WALK_SEEN = [WALK_THING - 5, WALK_THING + 3];
const WALK_CHALK = WALK_THING + 3, WALK_FREE = WALK_THING + 2;
const walkVis = (m, h, L, run) => {
  const sn = h[L.pcSn], S = stratumRec(m, sn), C = S && liveChunks(m, sn);
  return run.map(([x, y]) => { const b = C && C[((x - S.x0) >> 5) + ',' + ((y - S.y0) >> 5)]; return b ? (b[CK_TILE + ((y - S.y0) & 31) * 32 + ((x - S.x0) & 31)] & 0x40 ? 1 : 0) : 0; }).join('');
};
const WALK_GAMES = [{ id: 'walk' }, { id: 'hid', hid: true }, { id: 'back', put: 3 }, { id: 'off', put: -5 }, { id: 'short', leash: true }, { id: 'free', free: true }];
const now32 = (h, L) => (h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16) + h[L.now + 3] * 16777216;
const faceTo = (a, b) => [[0, -1], [1, -1], [1, 0], [1, 1], [0, 1], [-1, 1], [-1, 0], [-1, -1]].findIndex(([dx, dy]) => dx === Math.sign(b[0] - a[0]) && dy === Math.sign(b[1] - a[1]));
// (A test's own hub-write hook, one for its games: m.walkCur's actor (its w.k) as the world writes the hub, in order:
// its square as it changes (read as another byte's written, its square's bytes all written by then: { pos, now }),
// the hub's dig_t of it (its take's news, the world's: { dig, now, afx, afy }, its mind's afx and afy as the world
// reads its take, the square it asked from; a word's two bytes written one after the other one record, its value the
// word's once both are); w.seen () called as the world first tells it TW_SEEN, w.told the records' count then; w.af
// set, each square's record its mind's afx and afy too, as it comes there: { pos, now, afx, afy })
function denTrack(m) {
  if (m.walkHook) return;
  m.walkHook = true;
  const h0 = m.dq0.hook, ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'));
  m.dq0.hook = (b, off, v, T) => {
    h0(b, off, v, T);
    const w = m.walkCur;
    if (!w || w.k === undefined || !m.dq0.layout) return;
    w.n = w.n || 0;
    const h = m.dq0.bank(0);
    if (m.sharedBanks()[b] !== h) return;
    const { L } = m.dq0.layout(), o = L.actor + w.k * L.actorSize, d = L.digT + 2 * w.k;
    if (off === o + L.aX || off === o + L.aX + 1 || off === o + L.aY || off === o + L.aY + 1) return;
    const x = h[o + L.aX] | h[o + L.aX + 1] << 8, y = h[o + L.aY] | h[o + L.aY + 1] << 8, now = now32(h, L);
    const u = q => { const ram = dq0LaterRam(m); return ram[q] | ram[q + 1] << 8; };
    if (!w.at || w.at[0] !== x || w.at[1] !== y) w.tr.push(Object.assign({ pos: w.at = [x, y], now }, w.af ? { afx: u(ad('afx') + 2 * w.k), afy: u(ad('afy') + 2 * w.k) } : {}));
    const n = ++w.n, prev = w.dig;
    if (off !== d && off !== d + 1) return;
    const c = [h[d], h[d + 1]];
    c[off - d] = v;
    if (prev && prev.n === n - 1 && prev.off !== off) { prev.e.dig = c[0] | c[1] << 8; w.dig = null; }
    else w.tr.push((w.dig = { n, off, e: { dig: c[0] | c[1] << 8, now, afx: u(ad('afx') + 2 * w.k), afy: u(ad('afy') + 2 * w.k) } }).e);
    if (c[1] === 0xFE && !w.told) {
      w.told = w.tr.length;
      if (w.seen) w.seen();
    }
  };
}
// (A scene's: actor k's home (the minds' ahx, ahy, set as it enters: step_for's leash, may's) square p, so the leash is
// no bar to a walk where it's put)
const walkHome = (m, k, p) => {
  const ram = dq0LaterRam(m), ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'));
  ['ahx', 'ahy'].forEach((f, i) => { ram[ad(f) + 2 * k] = p[i] & 255; ram[ad(f) + 2 * k + 1] = p[i] >> 8; });
};
// (Kind name's leash for its walks toward a foe (step_for's lim, a fight's: twice its range and 8 squares from its home,
// its range kinds.txt's feet in the map's squares, make.js's sq), or undefined)
const walkLeash = name => {
  const SQ_FT = require(path.join(TESTS, '..', 'games', 'dq0', 'hubgen.js')).load().C.SQ_FT;
  const f = fs.readFileSync(path.join(TESTS, '..', 'games', 'dq0d', 'kinds.txt'), 'latin1').split(/\r?\n/).filter(l => l && l[0] !== '#').map(l => l.split('|').map(s => s.trim())).find(r => r[0] === name);
  return f ? 2 * (+f[7] / SQ_FT) + 8 : undefined;
};
// (A walk game's turns: the dq0 line's first, to the next's)
const walkTurns = (T, g) => { const s = T.map((t, i) => /^dq0 /.test(t.line) ? i : -1).filter(i => i >= 0); return T.slice(s[g], s[g + 1] === undefined ? T.length : s[g + 1]); };
// (A walk's checks, f its failures: the denizen's squares along the passage (from the character's end; -1 off its line)
// from from (a time; 0 all) to the first of its beats beat (WB_PICKS, WB_EATS) or the take it asked after it came beside
// the thing (none: its last), none further on than beside it (dir 1: from its start's side; -1 from the far side),
// and beside it at the end; the beat (or none, no); its squares and the beat's time a note of w's (w.notes)
function walkCheck(f, id, w, ts, o) {
  const R = w.run, dx = Math.sign(R[1][0] - R[0][0]), dy = Math.sign(R[1][1] - R[0][1]), at = R[WALK_THING];
  const along = p => (p[0] - R[0][0]) * dy - (p[1] - R[0][1]) * dx ? -1 : (p[0] - R[0][0]) * dx + (p[1] - R[0][1]) * dy;
  const beats = ts.flatMap(t => [...t.events, ...t.dens]).filter(e => e.kind === 'E_BEAT' && e.beat === o.beat && e.b === w.k + 1);
  const tr = w.tr.filter(e => e.now >= (o.from || 0)), side = along(at) - (o.dir || 1);
  let end = beats.length ? beats[0].t : Infinity;
  if (o.no) {                                    // (No beat: its walk's end the take it asked once it stood beside the thing)
    const i = tr.findIndex(e => e.pos && along(e.pos) === side);
    const ask = i < 0 ? null : tr.slice(i).find(e => e.dig !== undefined);
    end = ask ? ask.now : Infinity;
    if (!ask) f.push(id + 'never came beside the thing and asked there: ' + JSON.stringify(tr.filter(e => e.pos).map(e => along(e.pos))));
  }
  const ps = tr.filter(e => e.pos && e.now <= end).map(e => along(e.pos)), last = ps[ps.length - 1];
  if (o.no ? beats.length : !beats.length) f.push(id + (o.no ? 'a thing taken all the same: ' + JSON.stringify(beats) : 'never ' + o.what + ' (E_BEAT ' + o.beat + '): its squares ' + JSON.stringify(ps)));
  if (ps.some(p => (p - side) * (o.dir || 1) > 0)) f.push(id + 'further on than beside the thing (square ' + along(at) + ') before its walk\'s end: its squares ' + JSON.stringify(ps));
  if (end < Infinity && last !== side) f.push(id + 'not beside the thing (square ' + side + ') at its walk\'s end: its squares ' + JSON.stringify(ps));
  (w.notes || (w.notes = [])).push(id + 'its squares ' + ps.join(' ') + ', the thing on ' + along(at) + (beats.length ? ', ' + o.beat + ' at ' + beats[0].t : ''));
  return { beats, ps, along };
}
// (dq0denleash's, leash's, 2026-12-14: OPEN.md's W11, decided by WORLD-MODEL.md's P1: "a creature away from its haunt
// makes its way back; the leash bounds how far it goes out, never whether it can come home") A denizen left past its
// leash: on a straight passage (wayRun's, n squares, LEASH_N if none's given; no way round a body on it), the character in
// the dark at its square 0, the denizen put on square at, its home (the minds' ahx, ahy: walkHome's) on the passage's line
// home squares beyond its far end (less than 0: behind its near end, the character's), the others sent off.  lit: the lit
// torch dropped on LEASH_LIGHT (its light four squares each way: the denizen in the character's sight, its idle wander
// step_for's while the character searches, a minute at a time, not resting), else the torch doused (out of its sight:
// the turns pace's coarse moves, s_coarse's); fled: its flight poked as it's freed (the minds' fled, that many of its
// decisions: away from the character, past its leash); ally: won over as it's freed (allied, following), then let go
// ("tell the rat to leave": friendly, no errand); day: seed 2's garrison (dq0daily's theme), the game at 18 o'clock (the
// scene's hour), a soldier whose day then is its bed (its number's: a watch-keeper's third, asleep from 18 o'clock; its bed
// its home), its day asked again as it's freed, the character 10 squares or more behind it (leashAway's: out of its
// senses), waiting half an hour at a time.  Each rat fed (its want: no hunter's range)
const LEASH_N = 14, LEASH_LIGHT = 10;
const LEASH_GAMES = [
  { id: 'wander', seed: 3, kind: 'giant rat', at: 7, home: 6, lit: true },
  { id: 'flight', seed: 3, kind: 'giant rat', at: 3, home: -2, lit: true, fled: 12 },
  { id: 'ally', seed: 3, kind: 'giant rat', at: 7, home: 6, lit: true, ally: true },
  { id: 'coarse', seed: 3, kind: 'giant rat', at: 7, home: 6 },
  { id: 'day', seed: 2, kind: 'soldier', n: 9, at: 4, home: 38, day: true },
];
// (dq0digleash's: dq0tunnel's dwarf miner, its home a square past its leash on the line through the door: near, behind the
// character (a way dug round the door nearer home); else behind the dwarf (the way round further from home).  -R 4
// (leash's round 2): at the seed's own dice the guardroom's dwarves, about their lair's room now (P1), have one on the
// square just inside its portcullis as the character goes through it, so it stops on the portcullis's square and the
// door it shuts is another (-R 1 to 3 and 6 the same); 4 and 5 give the scene, dq0tunnel's 4)
const DIG_LEASH = [{ id: 'near', near: true }, { id: 'far' }];
// (dq0denbend's, leash's round 2: a bend on the character's stratum's live chunks for a walker whose leash is lim: a
// square p (floor or passage, no one on it) lim + 2 squares from a home square (the same), every way in from p going
// further out first (from p, the squares a walk reaches whose every step is no further from home than where it stands,
// over every square not rock, wall or window, the eight ways: none within lim of home); a way home (the four ways over
// floor, passage and doors, level, no one on it, within the ways' field for p and home: dq0d.c's rorg, RW_W's 32 squares
// each way) of 40 steps at most, none shorter over every square not rock, wall or window (steps, a rise); and the
// character's square (floor or passage, no one on it, 10 to 22 squares from each of the way's: in the dark out of its
// senses, near enough that it stays an actor, ACT_R's).  The doors on the way opened (the scene's: PS_OPEN, unlocked,
// unbarred, a beast's way; a portcullis raised); a hidden one none of them.  { p, home, ds: the way's steps from home
// ('x,y' -> n), way: its squares, p to home, pc, opened: the doors opened }, home the nearest the character, or null
function bendWay(m, h, L, lim) {
  const u16 = o => h[o] | h[o + 1] << 8, sn = h[L.pcSn], S = stratumRec(m, sn), C = S && liveChunks(m, sn);
  if (!C) return null;
  const at = (x, y, o) => { const b = C[((x - S.x0) >> 5) + ',' + ((y - S.y0) >> 5)]; return b ? b[o + ((y - S.y0) & 31) * 32 + ((x - S.x0) & 31)] : -1; };
  const tile = (x, y) => { const t = at(x, y, CK_TILE); return t < 0 ? -1 : t & 15; }, open = (x, y) => [T_FLOOR, T_CORR].includes(tile(x, y));
  const pass = (x, y) => { const t = tile(x, y); return t >= 0 && t !== T_ROCK && t !== T_WALL && t !== T_WINDOW; };
  const taken = (x, y) => [...Array(L.nactors).keys()].some(k => { const o = L.actor + k * L.actorSize; return h[o + L.aState] && h[o + L.aSn] === sn && u16(o + L.aX) === x && u16(o + L.aY) === y; });
  const px = u16(L.pcX), py = u16(L.pcY), D4 = [[1, 0], [0, 1], [-1, 0], [0, -1]], D8 = [...D4, [1, 1], [1, -1], [-1, 1], [-1, -1]], r = lim + 2;
  const rorg = (a, t) => { const d = t - a; return d >= -30 && d <= 30 ? a + Math.trunc(d / 2) - 15 : d > 0 ? a - 1 : a - 30; };
  const free = (x, y) => open(x, y) && !taken(x, y), sq = [], door = (x, y) => { const q = tile(x, y) === 3 && dq0Portal(m, sn, x, y), st = q ? q.b[q.state] : 0; return !!q && !(st & 0x20) && q; };
  for (const key of Object.keys(C)) {
    const [cx, cy] = key.split(',').map(Number);
    for (let j = 0; j < 1024; j++) { const x = S.x0 + cx * 32 + (j & 31), y = S.y0 + cy * 32 + (j >> 5); if (free(x, y)) sq.push([x, y]); }
  }
  sq.sort((a, b) => Math.max(Math.abs(a[0] - px), Math.abs(a[1] - py)) - Math.max(Math.abs(b[0] - px), Math.abs(b[1] - py)));
  const steps = (hx, hy, x, y, ok, box) => {                   // (Steps from home to x, y by the four ways over ok squares: ds)
    const ds = new Map([[hx + ',' + hy, 0]]), q = [[hx, hy]];
    for (let i = 0; i < q.length && !ds.has(x + ',' + y); i++) {
      const [a, b] = q[i], n = ds.get(a + ',' + b);
      for (const [di, dj] of D4) {
        const u = a + di, v = b + dj;
        if (u < box[0] || u >= box[0] + 32 || v < box[1] || v >= box[1] + 32 || ds.has(u + ',' + v) || !ok(u, v, a, b)) continue;
        ds.set(u + ',' + v, n + 1); q.push([u, v]);
      }
    }
    return ds;
  };
  for (const [hx, hy] of sq) {
    const ap = (x, y) => Math.max(Math.abs(x - hx), Math.abs(y - hy));
    for (let i = 0; i < 8 * r; i++) {                          // (Its ring of r squares)
      const s = i % (2 * r), side = Math.floor(i / (2 * r)), x = hx + [-r + s, r, r - s, -r][side], y = hy + [-r, -r + s, r, r - s][side];
      if (!free(x, y)) continue;
      const seen = new Set([x + ',' + y]), st = [[x, y]];      // (Its ring's squares and nearer, step by step: the base's walks, leash's first round's)
      let near = false;
      while (st.length && !near) {
        const [a, b] = st.pop();
        for (const [di, dj] of D8) {
          const u = a + di, v = b + dj;
          if (seen.has(u + ',' + v) || !pass(u, v) || ap(u, v) > Math.max(lim, ap(a, b))) continue;
          if (ap(u, v) <= lim) { near = true; break; }
          seen.add(u + ',' + v); st.push([u, v]);
        }
      }
      if (near) continue;
      const box = [rorg(x, hx), rorg(y, hy)], ds = steps(hx, hy, x, y, (u, v, a, b) => (free(u, v) || door(u, v) && !taken(u, v)) && at(u, v, CK_TILE + 1024) === at(a, b, CK_TILE + 1024), box);
      if (!ds.has(x + ',' + y) || ds.get(x + ',' + y) > 40 || steps(hx, hy, x, y, pass, box).get(x + ',' + y) < ds.get(x + ',' + y)) continue;
      const way = [[x, y]];
      while (ds.get(way[way.length - 1].join(',')) > 0) { const [a, b] = way[way.length - 1], n = ds.get(a + ',' + b); way.push(D4.map(([di, dj]) => [a + di, b + dj]).find(([u, v]) => ds.get(u + ',' + v) === n - 1)); }
      const pc = sq.find(([u, v]) => way.every(([a, b]) => Math.max(Math.abs(u - a), Math.abs(v - b)) >= 10 && Math.max(Math.abs(u - a), Math.abs(v - b)) <= 22));
      if (!pc) continue;
      const opened = way.filter(([u, v]) => tile(u, v) === 3 && !(door(u, v).b[door(u, v).state] & 0x81));
      opened.forEach(([u, v]) => { const q = door(u, v); q.b[q.state] = (q.b[q.state] & ~0x06) | 1; });   // (Its way's doors opened (a portcullis raised), unlocked, unbarred)
      return { p: [x, y], home: [hx, hy], ds, way, pc, opened };
    }
  }
  return null;
}
// (dq0lairroom's games: far, put on its room's square furthest from home; out, put out of its room; the guardroom's room, its
// squares across)
const LAIR_ROOM = [{ id: 'far' }, { id: 'out', out: true }], LAIR_W = 10, LAIR_N = 10;
// (dq0lairroom's, leash's round 2: the room of stratum sn's live chunks home is in (its chunk's rooms, struct chunk's:
// a lair's room, its home its middle, dq0d.c's s_place; the minds' ahr its squares across and down): [x0, y0, w, h], or
// null; inRoom (R, p) true if p is one of its squares)
const lairRoom = (m, sn, home) => {
  const S = stratumRec(m, sn), C = S && liveChunks(m, sn), b = C && C[((home[0] - S.x0) >> 5) + ',' + ((home[1] - S.y0) >> 5)];
  for (let r = 0; b && r < b[5]; r++) {
    const q = CK_ROOM + r * 8, x0 = S.x0 + ((home[0] - S.x0) & ~31) + b[q], y0 = S.y0 + ((home[1] - S.y0) & ~31) + b[q + 1], R = [x0, y0, b[q + 2], b[q + 3]];
    if (inRoom(R, home)) return R;
  }
  return null;
};
const inRoom = (R, p) => p[0] >= R[0] && p[0] < R[0] + R[2] && p[1] >= R[1] && p[1] < R[1] + R[3];
// (dq0lairroom's: on the character's stratum's live chunks, from home (the four ways over every square not rock, wall or
// window; a door only open, or one it opens: not locked, barred, warded nor hidden, no portcullis down), the first square
// out of room R (floor or passage, no one on it) 6 to 12 steps from home; and the character's square (floor or passage, no
// one on it), 11 squares or more from every square of R and the way to it (out of a dwarf's hearing, in the dark), 20 at
// most from home (an actor still, ACT_R's): { out, steps, pc } (out null: none sought), or null)
function lairOut(m, h, L, home, R, out) {
  const u16 = o => h[o] | h[o + 1] << 8, sn = h[L.pcSn], S = stratumRec(m, sn), C = S && liveChunks(m, sn);
  if (!C) return null;
  const tile = (x, y) => { const b = C[((x - S.x0) >> 5) + ',' + ((y - S.y0) >> 5)]; return b ? b[CK_TILE + ((y - S.y0) & 31) * 32 + ((x - S.x0) & 31)] & 15 : -1; };
  const taken = (x, y) => [...Array(L.nactors).keys()].some(k => { const o = L.actor + k * L.actorSize; return h[o + L.aState] && h[o + L.aSn] === sn && u16(o + L.aX) === x && u16(o + L.aY) === y; });
  const door = (x, y) => { const q = dq0Portal(m, sn, x, y), st = q ? q.b[q.state] : 0; return !!q && (!!(st & 0x81) || q.kind === 0 && !(st & 0x2E)); };   // (Open, or a door it opens: PS_OPEN, PS_WRECKED; PK_DOOR, not locked, barred, warded nor hidden)
  const free = (x, y) => [T_FLOOR, T_CORR].includes(tile(x, y)) && !taken(x, y), pass = (x, y) => { const t = tile(x, y); return t === 3 ? door(x, y) : t >= 0 && t !== T_ROCK && t !== T_WALL && t !== T_WINDOW; };
  const sqs = [];
  for (let y = R[1]; y < R[1] + R[3]; y++) for (let x = R[0]; x < R[0] + R[2]; x++) sqs.push([x, y]);
  let o = null, steps = 0;
  if (out) {
    const ds = new Map([[home.join(','), 0]]), q = [home], via = new Map();
    for (let i = 0; i < q.length && !o; i++) {
      const [a, b] = q[i], n = ds.get(a + ',' + b);
      for (const [di, dj] of [[1, 0], [0, 1], [-1, 0], [0, -1]]) {
        const u = a + di, v = b + dj;
        if (ds.has(u + ',' + v) || !pass(u, v) || n >= 12) continue;
        ds.set(u + ',' + v, n + 1); via.set(u + ',' + v, [a, b]); q.push([u, v]);
        if (!o && n + 1 >= 6 && !inRoom(R, [u, v]) && free(u, v)) { o = [u, v]; steps = n + 1; }
      }
    }
    if (!o) return null;
    for (let p = o; p; p = via.get(p.join(','))) sqs.push(p);
  }
  let pc = null;
  for (let r = 1; r <= 20 && !pc; r++) for (let y = home[1] - r; y <= home[1] + r && !pc; y++) for (let x = home[0] - r; x <= home[0] + r && !pc; x++) {
    if (Math.max(Math.abs(x - home[0]), Math.abs(y - home[1])) === r && free(x, y) && sqs.every(([a, b]) => Math.max(Math.abs(x - a), Math.abs(y - b)) >= 11)) pc = [x, y];
  }
  return pc ? { out: o, steps, pc } : null;
}
// (A square of floor or passage for the character out of a denizen's senses: on the stratum's live chunks, no one on it,
// 10 to 20 squares from p, behind it (against the way (dx, dy)), the nearest; [x, y] or null)
function leashAway(m, h, L, p, dx, dy) {
  const u16 = o => h[o] | h[o + 1] << 8, sn = h[L.pcSn], S = stratumRec(m, sn), C = S && liveChunks(m, sn);
  const tile = (x, y) => { const b = C && C[((x - S.x0) >> 5) + ',' + ((y - S.y0) >> 5)]; return b ? b[CK_TILE + ((y - S.y0) & 31) * 32 + ((x - S.x0) & 31)] & 15 : -1; };
  const taken = (x, y) => [...Array(L.nactors).keys()].some(k => { const o = L.actor + k * L.actorSize; return h[o + L.aState] && h[o + L.aSn] === sn && u16(o + L.aX) === x && u16(o + L.aY) === y; });
  for (let r = 10; r <= 20; r++) for (let y = p[1] - r; y <= p[1] + r; y++) for (let x = p[0] - r; x <= p[0] + r; x++) {
    if (Math.max(Math.abs(x - p[0]), Math.abs(y - p[1])) === r && (x - p[0]) * dx + (y - p[1]) * dy < 0 && [T_FLOOR, T_CORR].includes(tile(x, y)) && !taken(x, y)) return [x, y];
  }
  return null;
}
// (A leash's checks, f its failures: the denizen's distances from its home (the squares apart, the leash's measure) from
// where it was freed (its squares as the world writes them, denTrack's), each step's; from the furthest (a flight's, its
// end) back within lim squares of home, and no step further from home while it's past them)
const leashDs = w => {                          // (Its distances from home, the squares apart: from its start's square on, the scene's own writes before it left out, till w.to)
  const ap = p => Math.max(Math.abs(p[0] - w.home[0]), Math.abs(p[1] - w.home[1]));
  const tr = w.tr.filter(e => e.pos && e.now >= w.from && !(e.now >= w.to)), j0 = tr.findIndex(e => e.pos[0] === w.start[0] && e.pos[1] === w.start[1]);
  return [w.start, ...tr.slice(j0 + 1).map(e => e.pos)].map(ap);
};
function leashBack(f, id, w, lim, from) {
  const ds = leashDs(w), i0 = from ? ds.indexOf(Math.max(...ds)) : 0, back = ds.slice(i0);
  (w.notes || (w.notes = [])).push(id + 'its home ' + w.home + ', its leash ' + lim + ' squares: its distances from home ' + ds.join(' '));
  if (ds[i0] <= lim) return f.push(id + 'not past its leash (' + lim + ' squares of home) as it ' + (from ? 'fled' : 'was freed') + ': ' + ds.join(' '));
  if (!back.some(d => d <= lim)) f.push(id + 'never back within its leash (' + lim + ' squares of home)' + (from ? ' once its flight was over' : '') + ': ' + back.join(' '));
  if (back.some((d, j) => j && back[j - 1] > lim && d > back[j - 1])) f.push(id + 'a step further from home while past its leash: ' + back.join(' '));
  return ds;
}
// (dq0wayheld's feat games: a door on the character's stratum's live chunks (world.h's T_DOOR, 3), its room's square
// before it (F), F and six floor squares on from it along the wall (d), no one on them, a way round them (F + d's square
// across the room the room's last, a wall beyond it and beside F + d in the door's wall, so a body on each walls it off:
// the ways the room's, way's), the door the only one ahead of F + 6d facing along the wall to it (within 15 degrees of
// it; any other door on its room's walls more than 30 off: 'the door ahead'); { win: the door, run: [F + 6d ... F],
// across: F + d's across, park: two squares off them (two or more from each, and from the door) for the rats till
// they're put }, or null.  The nearest the character)
function featRun(m, h, L) {
  const u16 = o => h[o] | h[o + 1] << 8, sn = h[L.pcSn], S = stratumRec(m, sn), C = S && liveChunks(m, sn), T_DOOR = 3;
  if (!C) return null;
  const tile = (x, y) => { const b = C[((x - S.x0) >> 5) + ',' + ((y - S.y0) >> 5)]; return b ? b[CK_TILE + ((y - S.y0) & 31) * 32 + ((x - S.x0) & 31)] & 15 : -1; };
  const taken = (x, y) => [...Array(L.nactors).keys()].some(k => { const o = L.actor + k * L.actorSize; return h[o + L.aState] && h[o + L.aSn] === sn && u16(o + L.aX) === x && u16(o + L.aY) === y; });
  const px = u16(L.pcX), py = u16(L.pcY), D = [[1, 0], [0, 1], [-1, 0], [0, -1]], free = (x, y) => tile(x, y) === T_FLOOR && !taken(x, y);
  const doors = [];
  for (let y = py - 24; y <= py + 24; y++) for (let x = px - 24; x <= px + 24; x++) if (tile(x, y) === T_DOOR) doors.push([x, y]);
  const room = (x, y) => {                                 // (The room's floor about (x, y), its squares' box with its walls)
    const seen = new Set([x + ',' + y]), q = [[x, y]], b = [x, y, x, y];
    while (q.length && seen.size < 400) {
      const [a, c] = q.pop();
      b[0] = Math.min(b[0], a); b[1] = Math.min(b[1], c); b[2] = Math.max(b[2], a); b[3] = Math.max(b[3], c);
      for (const [i, j] of D) if ([T_FLOOR, 5, 7, 8].includes(tile(a + i, c + j)) && !seen.has((a + i) + ',' + (c + j))) { seen.add((a + i) + ',' + (c + j)); q.push([a + i, c + j]); }
    }
    return ([u, v]) => u >= b[0] - 1 && u <= b[2] + 1 && v >= b[1] - 1 && v <= b[3] + 1;
  };
  const off = ([x, y], [dx, dy], [qx, qy]) => {            // (Degrees off the way faced, (dx, dy), from (x, y) to (qx, qy))
    const vx = qx - x, vy = qy - y;
    return Math.abs(Math.atan2(dx * vy - dy * vx, dx * vx + dy * vy)) * 180 / Math.PI;
  };
  let best = null;
  for (const [x, y] of doors) {
    for (const [nx, ny] of D) {
      const fx = x + nx, fy = y + ny;
      if (!free(fx, fy)) continue;
      for (const [dx, dy] of D.filter(([a, b]) => a * nx + b * ny === 0)) {
        const run = [0, 1, 2, 3, 4, 5, 6].map(k => [fx + k * dx, fy + k * dy]), ax = fx + dx + nx, ay = fy + dy + ny;
        if (!run.every(([a, b]) => free(a, b)) || !free(ax, ay) || tile(ax + nx, ay + ny) !== T_WALL || tile(fx + dx - nx, fy + dy - ny) !== T_WALL) continue;
        const from = run[6], face = [-dx, -dy], walls = room(fx, fy);
        if (off(from, face, [x, y]) > 15 || doors.some(q => (q[0] !== x || q[1] !== y) && walls(q) && off(from, face, q) <= 30)) continue;
        const d = Math.abs(fx - px) + Math.abs(fy - py);
        if (!best || d < best.d) best = { d, win: [x, y], run: run.reverse(), across: [ax, ay] };
      }
    }
  }
  if (!best) return null;
  const [sx, sy] = best.run[0], apart = (x, y) => [...best.run, best.across, best.win].every(([a, b]) => Math.max(Math.abs(a - x), Math.abs(b - y)) >= 2);
  best.park = [];
  for (let r = 2; r <= 8 && best.park.length < 2; r++) for (let y = sy - r; y <= sy + r; y++) for (let x = sx - r; x <= sx + r; x++) {
    if (Math.max(Math.abs(x - sx), Math.abs(y - sy)) === r && best.park.length < 2 && [T_FLOOR, T_CORR].includes(tile(x, y)) && !taken(x, y) && apart(x, y)) best.park.push([x, y]);
  }
  return best.park.length === 2 ? best : null;
}
// The world's act table's rows by name (games/dq0w/acts.txt, acts.js's read: the one-path plan's stage 1, 2026-11-19): each
// act's time, test, noise (loud; nz the character's E_NOISE's what, de an actor's E_DEN's), the same for every actor
const dq0Acts = () => Object.fromEntries(require(path.join(TESTS, '..', 'games', 'dq0w', 'acts.js')).read(require(path.join(TESTS, '..', 'games', 'dq0', 'hubgen.js')).load()).map(r => [r.name, r]));
// (Climbing and links, lights: the one-path plan's stage 2, 2026-11-23) A floor square (a room's or a passage's) at d
// squares from the character on its stratum, no one on it: the way h (a heading) if it's given, else the first round
// it from the north; [x, y] or null.  A stratum's datum, its floor's height (world.h's struct stratum's, at 5: the
// world bank's record).  A flight's crossing, tenths (acts.h's FLIGHT_T: link kind k, step st, the drop in feet)
function dq0FloorBy(m, h, L, d, way) {
  const u16 = o => h[o] | h[o + 1] << 8, px = u16(L.pcX), py = u16(L.pcY), sn = h[L.pcSn], S = stratumRec(m, sn), C = S && liveChunks(m, sn);
  const tile = (x, y) => { const b = C && C[((x - S.x0) >> 5) + ',' + ((y - S.y0) >> 5)]; return b ? b[443 + ((y - S.y0) & 31) * 32 + ((x - S.x0) & 31)] & 15 : -1; };
  const taken = (x, y) => [...Array(L.nactors).keys()].some(k => { const o = L.actor + k * L.actorSize; return h[o + L.aState] && h[o + L.aSn] === sn && u16(o + L.aX) === x && u16(o + L.aY) === y; });
  const dx = [0, 1, 1, 1, 0, -1, -1, -1], dy = [-1, -1, 0, 1, 1, 1, 0, -1];
  for (const w of way === undefined ? [0, 1, 2, 3, 4, 5, 6, 7] : [way]) {
    const x = px + d * dx[w], y = py + d * dy[w];
    if ([T_FLOOR, T_CORR].includes(tile(x, y)) && !taken(x, y)) return [x, y];
  }
  return null;
}
function dq0Datum(m, sn) {
  const banks = m.sharedBanks(), h0 = m.dq0.bank(0), keys = Object.keys(banks).map(Number).sort((a, b) => a - b);
  const hub = keys.find(k => banks[k] === h0 || (banks[k].buffer === h0.buffer && banks[k].byteOffset === h0.byteOffset)), w = hub === undefined ? null : banks[hub + WORLD_BANK_N];
  for (let i = 0; w && i < 8; i++) if (w[i * 79] && w[i * 79 + 1] === sn) return (w[i * 79 + 5] | w[i * 79 + 6] << 8) << 16 >> 16;
  return null;
}
const dq0Flight = (k, st, feet, up) => k >= 8 ? Math.floor((feet + 1) * st * (up ? 13 : 8) / 10) :
  Math.floor((feet + 1) * st * (k === 2 || k === 3 ? 2 : k === 5 || k === 6 ? 3 : 1) / (up ? 1 : 2));

// A task's own main RAM in a scene's call (the minds', dq0d's: struct mind md and its statics, by its label, dq0Ad's; the
// world's grip), task its role (2 the minds, 1 the world): the scene's copy of it, its bytes changed the task's own ops
// (tests/lib/dq0.js's sceneBuild: SO_DRAM, SO_WRAM), made by the task itself as the scene's put in place (scene1, 2026-11-24)
function dq0LaterRam(m, task = 2) {
  return m.taskRam[m.dq0.bank(0)[m.dq0.layout().L.task + task]];
}

// Dingus Quest Zero's morale's own (dq0morale): at each line's Enter (the CR as the ACIA has it, the game still as it
// stands), the pokes made (each { g: the game, 1 on, by the dq0 lines typed, line, n: its nth time typed in it, 1 on, k:
// the actor's entry, or name: its name, the first so named, set: { field: value }; hub: { the layout's name: a byte },
// the hub's own, pcSkew say) and the actors' hearts kept after them (m.hearts: { g, line, n, acts: [{ k,
// name, heart, doing }] }): the hub's actor's heart,
// lead, power, mood, serve, contact and bonds are its struct's last seven bytes (hub.h's, 2026-10-30), attitude,
// faction, doing, pos, face, state and sn (bytes) and x, y (words) the layout's; and its record's (rec: { or: flags
// or'd in, serve, contact }: dq0Rec's).  A denizen put somewhere (2026-10-31): beside: a heading (H_N 0 ... H_NW 7,
// or 'face', the way the character faces), the actor on the square beside the character that way, on its stratum, on
// its feet; hurt: levels, a minor injury on its sheet; engage: true, hostile and fighting it (AT_HOSTILE, DO_FIGHT); either written to its record too (its square,
// its stratum, its attitude: dq0d's, so the world and the minds agree) and the world's den_seq bumped (what the
// character sees of them looked at again).  The test's own setting up, as dq0Aware's
// The denizens' records (dq0d's pb bank, its label's: the task the hub's task[T_DENIZENS]): { mem, at(i) the record
// i's offset, and its fields' }: dq0d.c's struct pop (its head 330 bytes since slice 4.8's regard, 64 lairs of 17), struct den (30 bytes since its want, 2026-10-31: its
// flags at 1, its stratum at 2, its id at 4, its square at 8 and 10, its attitude at 16, its serve and contact at 26 and 27)
// rock.h's rock_vein (the miners', slice 4.11's rest): the vein across the region of square x, y where it crosses row
// y, from the game's seed (its low 16 bits): { kind (RK_QUARTZ 8 ...), vx its middle (the frame's), vw the squares its
// middle moves a row down }, or null (none, or not in the region on that row)
function dq0Vein(seed, x, y) {
  let h = 0;
  const next = () => { h = (h ^ (h << 4)) & 0xFFFF; h ^= h >> 3; h = (h ^ (h << 8)) & 0xFFFF; return (h ^ (h >> 8)) & 255; };
  h = ((seed ^ ((x >> 8) * 31) ^ ((y >> 8) * 977) ^ 7919) & 0xFFFF) | 1;
  next(); next();
  const k = next() & 15;
  if (k >= 5) return null;
  const vw = (next() & 7) - 4, x0 = next(), c = x0 + vw * ((y & 255) - next());
  if (c < 0 || c > 255) return null;
  return { kind: k < 3 ? 8 : k < 4 ? 9 : 10, vx: (x & 0xFF00) | c, vw };
}

// The day's hour poked (a test's own setting up: the denizens' hour0, dq0d.c's part 9, the hour of the day the game's
// clock began at; 0x80, no day, every one about as before the day, 2026-10-31): at a line's Enter, each { g: the game,
// 1 on, by the dq0 lines typed, line, n: its nth time typed in it, 1 on, hour }.  A game's whole (from its start):
// the environment's dq0hour (a line dq0hour=128 before it, rc's), dq0d's first look at its day
function dq0Hour(m, list) {
  const a = m.acia, read = a.read;
  let typed = '', g = 0, seen = {};
  a.read = (r, t) => {
    if (r === 0 && a.rdrf) {
      const c = a.rx;
      if (c === 13) {
        if (/^dq0 /.test(typed)) { ++g; seen = {}; }
        seen[typed] = (seen[typed] || 0) + 1;
        const h = m.dq0 && m.dq0.bank(0), p = list.find(q => q.g === g && q.line === typed && q.n === seen[typed]);
        if (h && p) dq0SceneNow(m, () => {      // (The minds' own: dq0LaterRam's)
          const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
          dq0LaterRam(m)[parseInt(/^al ([0-9A-F]+) \._hour0$/m.exec(lbl)[1], 16)] = p.hour;
        }, null, 'dq0Hour\'s "' + typed + '"', true);
        typed = '';
      } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
    }
    return read(r, t);
  };
}

// A line typed as the game's words come, not at a cycle (a test's own: what a player reacting to them types, whatever
// the code's speed): each { g: the game, 1 on, by the dq0 lines typed, line, n: its nth time typed in it, 1 on, words,
// text, or call: a function run then }: after that line's Enter, the first time the story shows the words (the escapes
// left out, spaces and line ends as one), the text typed next, before the input still to come (its waits for a prompt
// from then on).  One its words never came for let go as its game ends (the screen's scrolling whole again, the game's
// t_away: ESC [ r) or another begins: never typed into the next (2026-10-31)
// The scene-setter shared by the door tests (Phase 3C's): on the typed line `on` (its first), the actor named `who`
// put on the square beyond the door the character faces (the door beside it), hostile, drawn on to the character's
// square (the minds' drawn and last-sensed square), its record moved with it; m.door = { k, door, beyond, pc, tile,
// state } after.  `how`: extra pokes (h, o, L, K) for the scene
function dq0DoorScene(m, on, who, how) {
  const a = m.acia, read = a.read;
  let typed = '', done = false;
  m.door = null;
  a.read = (r, t) => {
    if (r === 0 && a.rdrf) {
      const c = a.rx;
      if (c === 13) {
        if (typed === on && !done && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L, K) => {   // (A scene: the hub's copy, its records', the minds' own later)
          const u16 = o => h[o] | h[o + 1] << 8;
          const w16 = (o, v) => { h[o] = v & 255; h[o + 1] = v >> 8 & 255; };
          const px = u16(L.pcX), py = u16(L.pcY), sn = h[L.pcSn], S = stratumRec(m, sn);
          const chunk = (x, y) => S && liveChunks(m, sn)[((x - S.x0) >> 5) + ',' + ((y - S.y0) >> 5)];
          const tile = (x, y) => { const b = chunk(x, y); return b ? b[443 + ((y - S.y0) & 31) * 32 + ((x - S.x0) & 31)] & 15 : -1; };
          const state = (x, y) => {   // (The door's state, its portal record's: struct chunk's portal[], 14 bytes each)
            const b = chunk(x, y);
            if (!b) return -1;
            for (let i = 0; i < b[218]; i++) if (b[219 + i * 14] === ((x - S.x0) & 31) && b[220 + i * 14] === ((y - S.y0) & 31)) return b[222 + i * 14];
            return -1;
          };
          const at = k => L.actor + k * L.actorSize, named = k => {
            let n = '';
            for (let i = 0; h[at(k) + L.aName + i] && i < 12; i++) n += String.fromCharCode(h[at(k) + L.aName + i]);
            return n;
          };
          const f = h[L.pcFace], dx = [0, 1, 1, 1, 0, -1, -1, -1][f], dy = [-1, -1, 0, 1, 1, 1, 0, -1][f];
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === who);
          m.doorWhy = { names: [...Array(L.nactors).keys()].map(named), face: f, ahead: tile(px + dx, py + dy), beyond: tile(px + 2 * dx, py + 2 * dy) };
          if (k !== undefined && tile(px + dx, py + dy) === 3 && [1, 4].includes(tile(px + 2 * dx, py + 2 * dy))) {
            const x = px + 2 * dx, y = py + 2 * dy, o = at(k);
            w16(o + L.aX, x);
            w16(o + L.aY, y);
            h[o + L.aSn] = sn;
            h[o + L.aAttitude] = K.AT_HOSTILE;
            h[o + L.aDoing] = 0;
            const R = dq0Rec(m), q = R.at(h[o + L.aDen]);
            R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8;
            R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8;
            R.mem[q + R.SN] = sn;
            R.mem[q + R.ATTITUDE] = K.AT_HOSTILE;
            const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
            const ad = dq0Ad(lbl), ram = dq0LaterRam(m);
            ram[ad('drawn') + k] = 8;
            ram[ad('lsx') + 2 * k] = px & 255; ram[ad('lsx') + 2 * k + 1] = px >> 8;
            ram[ad('lsy') + 2 * k] = py & 255; ram[ad('lsy') + 2 * k + 1] = py >> 8;
            if (how) how(h, o, L, K);
            h[L.denSeq] = h[L.denSeq] + 1 & 255;
            m.door = { k, door: [px + dx, py + dy], beyond: [x, y], pc: [px, py], tile, state };
          }
          done = true;
        }, null, 'dq0DoorScene\'s "' + on + '"', true);
        typed = '';
      } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
    }
    return read(r, t);
  };
}

// The sounds the sound task plays (a machine's ymLog: each YM2151 key-on on its channels, 4-6, the source and the sound
// its channel's playing then, dq0s.c's struct ch, 44 bytes, who then snd: its cs[] by its label), m.played: [{ who, snd }]
// (who an actor's entry plus 1, 0 the character; snd 2 * SND_KINDS + WS_*, the world's: 64 dig, 65 open, 66 shut, 67 blow,
// 68 smash, 69 chains; 73 click, 74 bar, quiet: a key's, a pick's, a bar's, 2026-11-17)
function dq0Played(m) {
  const w = m.ym.writes, push = w.push.bind(w), lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0s', 'dq0s.lbl'), 'latin1');
  const cs = parseInt(/^al ([0-9A-F]+) \._cs$/m.exec(lbl)[1], 16);
  m.played = [];
  w.push = e => {
    const [, reg, v] = e, k = [4, 5, 6].indexOf(v & 7), h = reg === 0x08 && (v & 0x78) && k >= 0 && m.dq0 && m.dq0.bank(0), ram = h && m.taskRam[h[12 + 4]];
    if (ram) m.played.push({ who: ram[cs + 44 * k], snd: ram[cs + 44 * k + 1] });
    return push(e);
  };
}
const WSND = { dig: 64, open: 65, shut: 66, blow: 67, smash: 68, chains: 69, click: 73, bar: 74 };

// The one-path plan's stage 2 parity scenes (closures, 2026-11-21: ONE-PATH.md's 2.7): dq0allydoor's (seed 1's
// bandits, the door ahead opened and shut, a bandit put beyond it as 'look' is typed, dq0DoorScene's, and made the
// character's ally), how its own pokes then (dq0DoorScene's how); asks: the lines it's kept allied at (dq0Poke's)
function dq0ParScene(m, asks, how) {
  dq0Scene(m, [{ g: 1, line: 'look', n: 1, name: 'bandit', set: { attitude: 5, doing: 0 } }, ...asks.map(line => ({ g: 1, line, n: 1, name: 'bandit', set: { attitude: 5 } }))]);
  dq0DoorScene(m, 'look', 'bandit', how);
}

// Every denizen's lockpicks made a rope (a scene's: none to pick a lock with, the one-path plan's tool rule, 2026-11-21): how many
function dq0NoPicks(m) {
  const { L, K } = m.dq0.layout(), per = Math.floor(0x2000 / L.itemSize);
  let n = 0;
  for (let i = 1; i < L.nitems; i++) {
    const b = m.dq0.bank(L.item0 + Math.floor(i / per)), q = (i % per) * L.itemSize;
    if (b && b[q + L.iKind] === K.KI_LOCKPICKS && b[q + L.iWhere] !== K.IW_ACTOR && b[q + L.iWhere] !== K.IW_SQUARE) { b[q + L.iKind] = K.KI_ROPE; n++; }
  }
  return n;
}

// A scene's own at a line's Enter, each time it's typed: fn (h, L, K), the hub's bank 0's copy and the layout's (a scene
// built of its writes, dq0SceneNow's)
function dq0OnLine(m, line, fn) {
  const a = m.acia, read = a.read;
  let typed = '';
  a.read = (r, t) => {
    if (r === 0 && a.rdrf) {
      const c = a.rx;
      if (c === 13) {
        if (typed === line && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L, K) => fn(h, L, K), null, 'dq0OnLine\'s "' + line + '"', true);   // (A scene: fn's writes the copies')
        typed = '';
      } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
    }
    return read(r, t);
  };
}

const LETDENS = ['look', 'around', 'look at B', 'talk to C', 'attack C', 'attack A', 'around'];   // (dq0letdens' lines)

// dq0lighthands: dq0lightden's game, its scene and checks, with its hands full (its start's this.hands), its own checks after
function lightHands(tests) {
  const base = tests.find(t => t.name === 'dq0lightden'), i = tests.findIndex(t => t.name === 'dq0lighthands');
  tests[i] = Object.assign({}, base, tests[i], {
    check(m, out) {
      const f = base.check.call(this, m, out), T = dq0Turns(m), { K } = m.dq0.layout(), S = m.lit;
      if (!S || S.k === undefined || S.buckler === undefined) return f.length ? f : ['the scene not set: ' + (S && S.why)];
      const dens = T.flatMap(t => t.dens), lit = dens.filter(e => e.kind === 'E_BEAT' && e.w1 % 256 === K.WB_LIGHTS);
      const lt0 = lit.length ? T.find(t => t.dens.includes(lit[0])) : null, after = lt0 && T.find(t => t.k > lt0.k && t.at && t.at.items);
      const it = n => after && after.at.items.find(x => x.n === n), held = n => !!(it(n) && (it(n).flags & DQ0_I.HELD));
      if (!after) f.push('no look at its things after its lighting');
      else {
        const h = [S.torch, S.sword, S.buckler].filter(held);
        if (h.length > 2) f.push('three things held in two hands (its torch, sword and buckler): ' + JSON.stringify([S.torch, S.sword, S.buckler].map(it)));
        if (!held(S.torch) || held(S.buckler) || !held(S.sword)) f.push('not its torch and sword in hand, its buckler put home: ' + JSON.stringify([S.torch, S.sword, S.buckler].map(it)));
        if (it(S.buckler) && !(it(S.buckler).flags & DQ0_I.WORN)) f.push('its buckler not slung (I_WORN): ' + JSON.stringify(it(S.buckler)));
      }
      if (!dens.some(e => e.kind === 'E_BEAT' && e.w1 % 256 === K.WB_STOWS && e.w1 >> 8 === K.KI_BUCKLER)) f.push('its buckler put away never told (E_BEAT WB_STOWS)');
      return f;
    }
  });
  return tests;
}

// (dq0seeroom's: a blow's outcomes told "... bites at you", rs.h's)
const SEEROOM_BLOWS = ['O_MISS', 'O_DODGED', 'O_BLOCKED', 'O_HIT', 'O_BOTH_HIT', 'O_COUNTER_HIT', 'O_ADVANTAGE', 'O_CRIT'];

// (dq0steptrap's and dq0trapknow's: actor k, fallen into the pit at tr beside the character, its square in sight through
// the change of its kind (hold round 4's P1, the coordinator's Q4 of 2026-12-15: a square in sight stays in sight through
// a change of its kind; the pit's cover giving way doesn't take it out of the character's sight, the senses' next look
// deciding from there): the fall told seen, not heard ("The giant rat falls into a pit!", not "You hear something
// fall.": its E_BEAT's sensed 1, the world's mark); each blow between it and the character from its fall till it steps
// off the pit's square (the den ring's order: its line's ends come after the fight) marked seen by the world (E_FIGHT's
// EF_A_SEEN, EF_D_SEEN), its square in sight, the body standing, nothing else hiding it: the senses have it; their list
// as the fall's line ends has it; and the blows' words name it from its fall to the fight's end ("No foe is left beside
// you."), no "something" (round 3's: the square's mark dropped at the change, store.c's, the fall heard, the blows
// something's).  gm the game's turns, s its prose; its failures in f
function pitSeen(f, gm, k, tr, s) {
  const at = (gm.find(t => t.at && t.at.actors.some(a => a.k === k)) || {}).at, nm = at ? at.actors.find(a => a.k === k).name : '';
  if (!nm) { f.push('the one in the pit (actor ' + k + ') not found in the game\'s records'); return; }
  const The = (/^[A-Z]/.test(nm) ? '' : 'The ') + nm, fall = s.indexOf(The + ' falls into a pit!'), w = k + 1;
  if (fall < 0 || s.includes('You hear something fall.')) f.push('the ' + nm + '\'s fall into the pit beside the character not told seen ("' + The + ' falls into a pit!")');
  const fell = e => e.kind === 'E_BEAT' && e.whose === (w | 0x80), t = gm.find(u => u.dens.some(fell));
  if (!t) { f.push('the ' + nm + '\'s fall into the pit not told the UI (E_BEAT, its whose | 0x80)'); return; }
  const d = t.dens, i0 = d.findIndex(fell);
  if (d[i0].sensed !== 1) f.push('the ' + nm + '\'s fall not marked seen by the world (E_BEAT\'s sensed: ' + d[i0].sensed + ')');
  let n = 0;
  for (const e of d.slice(i0 + 1)) {
    if (e.kind === 'E_DEN' && e.who === w && e.de === 'DE_MOVED' && (e.sx !== tr.x || e.sy !== tr.y)) break;   // (Off the pit's square)
    if (e.kind !== 'E_FIGHT' || e.words === undefined || /^FO_/.test(String(e.out)) || !((e.who === w && !e.def) || (!e.who && e.def === w))) continue;
    n++;
    if (!(e.words & (e.who ? 0x10 : 0x20))) f.push('a blow between the ' + nm + ' in the pit and the character not marked seen by the world (line ' + t.k + ': ' + JSON.stringify({ who: e.who, def: e.def, out: e.out, words: e.words }) + ')');
  }
  if (!n) f.push('no blow between the ' + nm + ' in the pit and the character (the scene not played as written)');
  if (!(t.after && t.after.sight && t.after.sight.dens.some(q => q.name === nm))) f.push('the senses\' list as the fall\'s line ends without the ' + nm);
  const end = s.indexOf('No foe is left beside you.', fall), fight = fall < 0 ? '' : s.slice(fall, end < 0 ? undefined : end);
  if (!new RegExp(The + ' (bites|strikes) at you').test(fight)) f.push('the ' + nm + '\'s blows from the pit not told by its name');
  if (/Something (bites|strikes)|at something/.test(fight)) f.push('the ' + nm + ' in the pit told as something in its fight: ' + fight.slice(0, 400));
}

module.exports = {
  tests: [
    {
      name: 'dq0tunnel', outfit: true, meaning: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's tunnellers (slice 4.11, 2026-11-01: DENIZENS.md's tunnellers and builders, HOUSE.md's tunnellers, for review): a hand-written theme's dwarf miners (seed 1, its dice offset 4 (leash's round 2, 2026-12-14: at the seed's own dice the guardroom's dwarves keep to it, their lair's room (WORLD-MODEL.md's P1), and one stands on the square just inside the portcullis as the character's walk comes to it, so the walk ends on the portcullis's square and the door 'close the door ahead' finds is another, an ordinary door, the dwarf put beyond it opening it; of 1 to 8, 4, 5 and 8 give the scene), south of the start, wary; a miner digs with the tools it carries, kinds.txt's ways m: its pick, outfits.txt's [role khuzmin]), the character in their guardroom, the portcullis it came in by let down behind it ('close the door'); one of them put in the passage beyond it, hostile, drawn on to where it last sensed the character (the scene set as the first wait's typed: the hub's actor and its record, the minds' drawn and last-sensed square poked).  A portcullis it can't raise, no way nearer: it digs its way round it (dq0d's dig_way, a diagonal round the door: nearer as the crow flies; I_KIT's KT_DIG, the world's wdig.c a spell of ten minutes at a time by the character's rules: a pick's rate on the wall, a Strength test by its sheet), its first spell seen through the portcullis (E_DEN's DE_DIG: \"The dwarf miner digs into the wall.\", or heard, a scraping in rock), the hole kept as it goes (DUG), and through (DE_DUG: the square a passage, told seen, \"A fresh tunnel opens ...\", or heard, rock falling); the dwarf come through it after; both referees",
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Diggers | khuzmin | 0-0 | 96 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc -R 4',
        'open the door', 'go through it', 'turn around', 'close the door ahead', 'wait', 'wait 2 hours', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        dq0OnWords(m, [{ g: 1, line: 'wait 2 hours', n: 1, words: 'A fresh tunnel opens', text: 'stop\r' }]);   // (Stopped as it's told: 2026-11-03)
        const others = (h, L) => { for (let k = 0; k < L.nactors; k++) if (h[L.actor + k * L.actorSize + L.aName] && (!m.tun || k !== m.tun.k)) h[L.actor + k * L.actorSize + L.aAttitude] = 3; };
        dq0Scene(m, ['wait 2 hours', 'stop'].map(line => ({ g: 1, line, n: 1, call: others })));   // (The other miners let be: this one's the scene)
        const a = m.acia, read = a.read;
        let typed = '', done = false;
        m.tun = null;
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (typed === 'wait' && !done && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L, K) => {   // (The scene: one dwarf miner beyond the shut door ahead, hostile, drawn on)
                const u16 = o => h[o] | h[o + 1] << 8;
                const w16 = (o, v) => { h[o] = v & 255; h[o + 1] = v >> 8 & 255; };
                const px = u16(L.pcX), py = u16(L.pcY), sn = h[L.pcSn], S = stratumRec(m, sn), ch = liveChunks(m, sn);
                const tile = (x, y) => {
                  const b = S && liveChunks(m, sn)[((x - S.x0) >> 5) + ',' + ((y - S.y0) >> 5)];
                  return b ? b[443 + ((y - S.y0) & 31) * 32 + ((x - S.x0) & 31)] & 15 : -1;
                };
                const at = k => L.actor + k * L.actorSize, named = k => {
                  let n = '';
                  for (let i = 0; h[at(k) + L.aName + i] && i < 12; i++) n += String.fromCharCode(h[at(k) + L.aName + i]);
                  return n;
                };
                const f = h[L.pcFace], dx = [0, 1, 1, 1, 0, -1, -1, -1][f], dy = [-1, -1, 0, 1, 1, 1, 0, -1][f];
                const k = [...Array(L.nactors).keys()].find(j => named(j) === 'dwarf miner');
                if (k !== undefined && ch && tile(px + dx, py + dy) === 3 && [1, 4].includes(tile(px + 2 * dx, py + 2 * dy))) {
                  const x = px + 2 * dx, y = py + 2 * dy, o = at(k);
                  w16(o + L.aX, x);
                  w16(o + L.aY, y);
                  h[o + L.aSn] = sn;
                  h[o + L.aAttitude] = K.AT_HOSTILE;
                  h[o + L.aDoing] = 0;
                  const R = dq0Rec(m), q = R.at(h[o + L.aDen]);
                  R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8;
                  R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8;
                  R.mem[q + R.SN] = sn;
                  R.mem[q + R.ATTITUDE] = K.AT_HOSTILE;
                  const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
                  const ad = dq0Ad(lbl), ram = dq0LaterRam(m);
                  ram[ad('drawn') + k] = 8;
                  if (!m.portc) ram[ad('atry') + k] = ((f >> 1) + 2 & 3) | 3 << 2;   // (Its tries at the portcullis given up already (the minds'
                  // atry: its way, stage 3), 2026-11-02: so it digs round; dq0portc's the portcullis worked)
                  ram[ad('lsx') + 2 * k] = px & 255; ram[ad('lsx') + 2 * k + 1] = px >> 8;
                  ram[ad('lsy') + 2 * k] = py & 255; ram[ad('lsy') + 2 * k + 1] = py >> 8;
                  h[L.denSeq] = h[L.denSeq] + 1 & 255;
                  m.tun = { k, door: [px + dx, py + dy], beyond: [x, y], pc: [px, py], tile };
                }
                done = true;
              }, null, 'the dwarf beyond the door', true);
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), { K } = m.dq0.layout(), DIG = dq0Den(K, 'DIG.BEGUN'), DUG = dq0Den(K, 'DIG.THROUGH');
        if (!m.tun) return ['the scene not set: no dwarf miner near, or no portcullis ahead with a floor beyond it'];
        const dens = T.flatMap(t => t.dens).filter(e => dq0Act(K, e) >= 0 && e.who === m.tun.k + 1);
        const digs = dens.filter(e => dq0Act(K, e) === DIG), dug = dens.filter(e => dq0Act(K, e) === DUG);
        if (!digs.length) f.push('no spell of digging begun (E_DIG:den D_BEGUN)');
        if (!dug.length) f.push('never through (E_DIG:den D_THROUGH)');
        for (const e of dug) {
          const t = m.tun.tile(e.w1, e.w2);
          if (t !== 4) f.push('a square dug through not a passage now: ' + [e.w1, e.w2] + ', tile ' + t);
          if (Math.max(Math.abs(e.w1 - m.tun.pc[0]), Math.abs(e.w2 - m.tun.pc[1])) > 3) f.push('dug far from the way round the door: ' + [e.w1, e.w2]);
        }
        if (m.tun.tile(m.tun.door[0], m.tun.door[1]) !== 3) f.push('the door itself dug');
        if (!/scraping in rock|The dwarf miner sets to digging/.test(s)) f.push('its digging neither seen nor heard');
        if (!/A fresh tunnel opens|rock falling/.test(s)) f.push('the way through not told');
        const fin = T.of('quit').at, me = fin && fin.actors.find(a => a.k === m.tun.k);
        if (!me || (me.x === m.tun.beyond[0] && me.y === m.tun.beyond[1])) f.push('the dwarf never came on from beyond the door: ' + JSON.stringify(me));
        if (f.length) f.push(JSON.stringify(dens.filter(e => e.a).map(e => [e.a, e.w1, e.w2, e.t])) + ' ' + s.slice(s.indexOf('> close the door'), s.indexOf('> close the door') + 1500));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0mine', outfit: true, meaning: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's miners at their work (slice 4.11's rest, 2026-11-02: DENIZENS.md's tunnellers and builders, HOUSE.md's tunnellers, for review): a hand-written theme's dwarf miners (seed 374: their home south-west of the start, a copper seam crossing their chunk eight squares east of it, rock.h's; wary; a miner digs with the pick it carries, kinds.txt's ways m, outfits.txt's [role khuzmin]), the hour 8 in the morning (dq0hour: a diurnal miner's working hours, part 9's day), the character waiting in its cell six hours, out of their sight; the portcullis on their mine's way across raised (the scene set as the first long wait's typed: its state in the chunks' cache poked; a lowered one ends a mine's way, the minds raising none yet).  At its work (by the clock, part 9's SC_WORK: never polled) a miner digs its faction's mine (dq0d's work_dig, part 15's): from its lair's home across to its region's vein (rock.h's rock_vein: a seam of ore or quartz), then along it, the open squares and doorways on it walked through, its stand the square before its first wall, rock or rubble; a spell at a time, the world's (wdig.c, I_KIT's KT_DIG, by the character's rules: its pick's rate, its Strength test by its sheet), heard (E_DEN DE_DIG, 'a scraping in rock'), each square through a passage (DE_DUG) on the mine's line (the home's row between the home and the vein, or the vein's own squares at their row), none of them hostile",
      init: 't_rc', cycles: 4500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 8 >> /ram/s.sc',
        "echo 'faction | Diggers | khuzmin | 0-0 | 96 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 374 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc',
        'wait 2 hours', 'wait 2 hours', 'wait 2 hours', 'quit', 'echo $status'] })) },
      start(m) {
        const a = m.acia, read = a.read;
        let typed = '';
        m.mine = null;
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (typed === 'wait 2 hours' && !m.opened && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L) => {   // (The scene: the portcullis on the mine's way across raised)
                const u16 = o => h[o] | h[o + 1] << 8;
                const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'), ram = m.taskRam[h[12 + 2]];
                const ad = dq0Ad(lbl), sn = h[L.pcSn];
                const hx = ram[ad('ahx')] | ram[ad('ahx') + 1] << 8, hy = ram[ad('ahy')] | ram[ad('ahy') + 1] << 8, v = dq0Vein(u16(L.seed), hx, hy);
                m.opened = [];
                for (let x = hx; v && x !== v.vx; x += Math.sign(v.vx - hx)) {
                  const p = dq0Portal(m, sn, x, hy);
                  if (p) {
                    m.opened.push([x, p.kind]);
                    p.b[p.state] = (p.b[p.state] & ~0x06) | 1;   // (Open (a portcullis raised), unlocked, unbarred)
                  }
                }
              }, null, 'the portcullis raised', true);
              if (typed === 'quit' && !m.mine && m.dq0) {   // (The miners' homes, the actors': the minds' ahx, ahy)
                const { L } = m.dq0.layout(), h = m.dq0.bank(0), u16 = o => h[o] | h[o + 1] << 8;
                const at = k => L.actor + k * L.actorSize, named = k => {
                  let n = '';
                  for (let i = 0; h[at(k) + L.aName + i] && i < 12; i++) n += String.fromCharCode(h[at(k) + L.aName + i]);
                  return n;
                };
                const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
                const ad = dq0Ad(lbl), ram = m.taskRam[h[12 + 2]];
                const miners = [...Array(L.nactors).keys()].filter(k => named(k) === 'dwarf miner').map(k => ({ k,
                  hx: ram[ad('ahx') + 2 * k] | ram[ad('ahx') + 2 * k + 1] << 8, hy: ram[ad('ahy') + 2 * k] | ram[ad('ahy') + 2 * k + 1] << 8,
                  attitude: h[at(k) + L.aAttitude], act: ram[ad('aact') + k], tx: ram[ad('atx') + 2 * k] | ram[ad('atx') + 2 * k + 1] << 8,
                  ty: ram[ad('aty') + 2 * k] | ram[ad('aty') + 2 * k + 1] << 8, sres: ram[ad('sres') + k], agear: h[L.agear + k] }));
                const S = stratumRec(m, h[L.pcSn]);
                const sn = h[L.pcSn], ch = liveChunks(m, sn), tile = (x, y) => { const c = S && ch[((x - S.x0) >> 5) + ',' + ((y - S.y0) >> 5)]; return c ? c[443 + ((y - S.y0) & 31) * 32 + ((x - S.x0) & 31)] & 15 : -1; };
                const row = miners.length ? [...Array(16).keys()].map(i => tile(miners[0].hx - 2 + i, miners[0].hy)) : [];
                m.mine = { seed: u16(L.seed), miners, x0: S && S.x0, y0: S && S.y0, pc: [u16(L.pcX), u16(L.pcY)], opened: m.opened, row,
                  at: [...Array(L.nactors).keys()].map(k => [u16(at(k) + L.aX), u16(at(k) + L.aY), h[at(k) + L.aDoing]]) };
              }
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), { K } = m.dq0.layout(), DUG = dq0Den(K, 'DIG.THROUGH');
        if (!m.mine || !m.mine.miners.length) return ['no dwarf miner an actor at the end: ' + JSON.stringify(m.mine)];
        const ks = new Set(m.mine.miners.map(q => q.k + 1));
        const dens = T.flatMap(t => t.dens).filter(e => dq0Act(K, e) >= 0 && ks.has(e.who));
        const digs = dens.filter(e => e.kind === 'E_DIG' && ['D_BEGUN', 'D_GOOD', 'D_POOR', 'D_SLIP'].includes(e.out)), dug = dens.filter(e => dq0Act(K, e) === DUG);   // (Begun, or a spell after)
        if (!digs.length) f.push('no miner dug at its work (E_DIG:den D_BEGUN, a spell)');
        if (!dug.length) f.push('no square of the mine dug through (E_DIG:den D_THROUGH)');
        const q = m.mine.miners[0], v = dq0Vein(m.mine.seed, q.hx, q.hy);
        if (!v) f.push('no vein near the miners: ' + JSON.stringify(q));
        for (const e of dug) {
          const w = v && dq0Vein(m.mine.seed, e.w1, e.w2), across = e.w2 === q.hy && (e.w1 - q.hx) * (v ? v.vx - e.w1 : 0) >= 0;
          if (!across && !(w && Math.abs(e.w1 - w.vx) <= Math.abs(w.vw))) f.push('a square dug off the mine: ' + [e.w1, e.w2]);
        }
        if (m.mine.miners.some(x => x.attitude === 0)) f.push('a miner hostile');
        if (!/scraping in rock|sets to digging/.test(s)) f.push('the digging neither seen nor heard');
        if (f.length) f.push(JSON.stringify({ mine: m.mine, v, dens: dens.filter(e => e.a).map(e => [e.who, e.a, e.w1, e.w2]) }));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0burrow', outfit: true, meaning: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's burrowers at their work (slice 4.11's rest, 2026-11-02; the user's, 2026-11-03, \"Soft rock only\": claws dig no rock, shale neither, the one rule at work and at prey: DENIZENS.md's tunnellers and builders, HOUSE.md's a burrower's claws): a hand-written theme's giant rats on the stratum below, wary (a burrower digs with its claws, kinds.txt's ways d), the game begun at dusk (their waking hours); the character goes down the stairway, comes back up and waits six hours, the rats away from it (records, coarse); the first square of rock or wall on each lair's burrow line (its home, one of the four ways by its lair's number, eight squares) made rubble as it begins (the scene): a rat at its work (part 9's SC_WORK, by the clock) digs that rubble through and nothing else: rock it never touches, the change records' squares none but those",
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g',
        "echo 'faction | Vermin | rat | 1-1 | 30 | - | 1 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s ' + 3 + ' -c /ram/c.hm -T -d /ram/g',
        'd', 'u', 'wait 3 hours', 'wait 3 hours', 'quit', 'echo $status'] })) },
      start(m) {
        m.burrow = { homes: [], rubble: [] };
        const HX = [0, 1, 0, -1], HY = [-1, 0, 1, 0];
        dq0Scene(m, [{ g: 1, line: 'wait 3 hours', n: 1, call: (h, L, K) => {   // (Their lairs placed by now: their records' numbers and homes)
          const R = dq0Rec(m), u = o => R.mem[o] | R.mem[o + 1] << 8, homes = new Map(), w = m.dq0.bank(WORLD_BANK_N);
          for (let i = 0; i < 224; i++) {
            const q = R.at(i);
            if (R.mem[q + R.FLAGS] & 1) homes.set(u(q + 6), { lid: u(q + 6), sn: R.mem[q + 18], hx: u(q + 21), hy: u(q + 23) });
          }
          m.burrow.homes = [...homes.values()];
          for (const o of m.burrow.homes) {
            const st = stratumRec(m, o.sn), d = o.lid & 3;
            for (let n = 1; st && n <= 8; n++) {
              const x = o.hx + n * HX[d], y = o.hy + n * HY[d], cx = (x - st.x0) >> 5, cy = (y - st.y0) >> 5;
              let c = 0;
              for (; c < 24; c++) { const sl = CSLOT_AT + c * 8; if (w[sl] && w[sl + 1] === o.sn && (w[sl + 2] | w[sl + 3] << 8) === cx && (w[sl + 4] | w[sl + 5] << 8) === cy) break; }
              if (c === 24) break;
              const b = m.dq0.bank(5 + Math.floor(c / 3)), at = (c % 3) * 0xAA0 + 0x1BB + ((y - st.y0) & 31) * 32 + ((x - st.x0) & 31), t = b[at] & 15;
              if (t === 0 || t === 2) { b[at] = (b[at] & 0xF0) | 10; m.burrow.rubble.push(x + ',' + y); break; }   // (T_ROCK, T_WALL: T_RUBBLE)
              if (t !== 1 && t !== 4 && t !== 5) break;
            }
          }
        } }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], fin = T.of('quit').at;
        this.notes = [JSON.stringify(m.burrow)];
        if (!m.burrow.rubble.length) return ['no burrow line to make rubble on: ' + JSON.stringify(m.burrow)];
        const dug = (fin ? fin.changes : []).filter(c => c.what === 'DUG' || (c.what === 'SQUARE' && c.tile === 4));
        if (!dug.length) f.push('the rubble not dug');
        for (const c of dug) if (!m.burrow.rubble.includes(c.x + ',' + c.y)) f.push('a square dug that was no rubble: ' + [c.sn, c.x, c.y, c.what, c.tile]);
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0builder', outfit: true, meaning: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's builders (slice 4.11's rest, 2026-11-02: DENIZENS.md's tunnellers and builders, HOUSE.md's builders, for review): a hand-written theme's dwarf miners (seed 374, their home south-west of the start, wary), the hour 8 in the morning (dq0hour: their working hours).  The closed door beside the character, in the miners' home's chunk, broken down, and the portcullis on their mine's way across raised (the scene set as the first wait's typed: their portals' states in the chunks' cache poked, PS_WRECKED, PS_OPEN); the character goes down the stairway and waits four hours (a lair that found no dig to do asks again as the clock's high word moves, part 9's nowork: near enough two hours), the miners away from it (records, moved coarsely by the clock): at their work a miner, its faction's builder, puts the door up again (dq0d's work_dig, part 15's: the door its work before its mine; its spell coarse, I_KIT's KT_BUILD who 0: the world's wdig.c), by the door's own change records (PORTAL_STATE: shut and whole; PORTAL_HARM: none); back up, the character finds the door shut ('one to your left (closed)'); and the others meanwhile dig their mine away from the character, coarse (I_KIT's KT_DIG who 0: a spell at once, untested), its holes and its ways through (DUG, a square's change records) on its line (the home's row across to the copper seam, or the seam's own squares)",
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 8 >> /ram/s.sc',
        "echo 'faction | Diggers | khuzmin | 0-0 | 96 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 374 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc',
        'wait', 'look', 'd', 'wait 2 hours', 'wait 2 hours', 'u', 'look', 'quit', 'echo $status'] })) },
      start(m) {
        const a = m.acia, read = a.read;
        let typed = '', done = false;
        m.door = null;
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (typed === 'wait' && !done && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L) => {   // (The scene: the closed door beside the character broken down, in the cache)
                const u16 = o => h[o] | h[o + 1] << 8;
                const px = u16(L.pcX), py = u16(L.pcY), sn = h[L.pcSn];
                for (let d = 0; d < 8 && !m.door; d += 2) {
                  const x = px + [0, 1, 1, 1, 0, -1, -1, -1][d], y = py + [-1, -1, 0, 1, 1, 1, 0, -1][d], p = dq0Portal(m, sn, x, y);
                  if (p && p.kind === 0 && !(p.b[p.state] & 1)) {
                    p.b[p.state] = 0x81;   // (PS_WRECKED | PS_OPEN: broken down)
                    m.door = { x, y, sn, seed: u16(L.seed) };
                  }
                }
                const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'), ram = m.taskRam[h[12 + 2]];
                const ad = dq0Ad(lbl);
                if (m.door) m.door.home = [ram[ad('ahx')] | ram[ad('ahx') + 1] << 8, ram[ad('ahy')] | ram[ad('ahy') + 1] << 8];
                const v = m.door && dq0Vein(m.door.seed, m.door.home[0], m.door.home[1]);   // (The portcullis on the mine's way across raised, as dq0mine's)
                for (let x = m.door ? m.door.home[0] : 0; v && x !== v.vx; x += Math.sign(v.vx - m.door.home[0])) {
                  const p = dq0Portal(m, sn, x, m.door.home[1]);
                  if (p && p.kind) p.b[p.state] = (p.b[p.state] & ~0x06) | 1;
                }
                done = true;
              }, null, 'the door broken down, the portcullis raised', true);
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out);
        if (!m.door) return ['the scene not set: no closed door beside the character'];
        const fin = T.of('quit').at, ch = (fin ? fin.changes : []).filter(c => c.sn === m.door.sn && c.x === m.door.x && c.y === m.door.y);
        const st = ch.filter(c => c.what === 'PORTAL_STATE');
        if (!st.length || st[st.length - 1].tile !== 0) f.push('the door not put up again (its PORTAL_STATE record): ' + JSON.stringify(ch));
        if (T.of('d').after && T.of('d').after.pc.sn === m.door.sn) f.push('the character never went down');
        const [hx, hy] = m.door.home, v = dq0Vein(m.door.seed, hx, hy), all = fin ? fin.changes : [];   // (The mine, dug coarse meanwhile)
        const mine = all.filter(c => c.sn === m.door.sn && (c.what === 'DUG' || (c.what === 'SQUARE' && c.tile === 4)));
        if (!v) f.push('no vein near the miners: ' + [hx, hy]);
        else if (!mine.length) f.push('nothing of the mine dug away from the character');
        for (const c of mine) {
          const w = dq0Vein(m.door.seed, c.x, c.y), across = c.y === hy && (c.x - hx) * (v.vx - c.x) >= 0;
          if (!across && !(w && Math.abs(c.x - w.vx) <= Math.abs(w.vw))) f.push('a square dug off the mine: ' + [c.x, c.y, c.what]);
        }
        const back = s.slice(s.lastIndexOf('> look'), s.lastIndexOf('> quit'));
        if (!/door[^.]*[(]closed[)]|one [^.]*[(]closed[)]/.test(back)) f.push('the door not seen shut, back up: ' + back);
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0wallup', outfit: true, meaning: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's builders walling up a way (slice 4.11's rest, 2026-11-02: DENIZENS.md's tunnellers and builders, HOUSE.md's builders, for review): a hand-written theme's dwarf miners (seed 374), the hour 8 in the morning (their working hours).  The character, with a pick, digs out through the cell's wall, a way into a room of the miners' home's chunk (the wall's square a passage, its change record); it goes down the stairway and waits four hours (a lair that found no dig to do asks again as the clock's high word moves), the miners away from it: at their work a miner, its faction's builder, walls the way up (dq0d's way_in, part 15's: a square a dig made a passage, a room's floor beside it, not of their own mine; its work coarse, I_KIT's KT_BUILD who 0: the world's wdig.c), the square a wall again by the world's change record",
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 8 >> /ram/s.sc',
        "echo 'faction | Diggers | khuzmin | 0-0 | 96 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 374 -c /ram/c.hm -k pick -T -d /ram/g -S /ram/s.sc',
        'step west', 'dig north', 'wait', 'step east', 'd', 'wait 2 hours', 'wait 2 hours', 'u', 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), at = T.of('wait').at, fin = T.of('quit').at, d = T.of('dig north');
        if (!dq0Ev(d, 'E_DIG', { how: 'D_THROUGH' }).length && !dq0Ev(T.of('wait'), 'E_DIG', { how: 'D_THROUGH' }).length) f.push('the character not through the wall: ' + dq0Evs(d));
        const dug = at ? at.changes.filter(c => c.what === 'SQUARE' && c.tile === 4 && c.sn === at.pc.sn) : [];
        if (!dug.length) f.push('no square dug a passage, before the miners');
        for (const c of dug) {
          const now = (fin ? fin.changes : []).find(e => e.what === 'SQUARE' && e.sn === c.sn && e.x === c.x && e.y === c.y);
          if (!now || now.tile !== 2) f.push('the way not walled up: ' + JSON.stringify([c, now]));
        }
        if (f.length) f.push(s.slice(s.indexOf('> dig north'), s.indexOf('> dig north') + 700));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0denportc', outfit: true, meaning: true, near: ['denizens'], what: "Dingus Quest Zero's portcullis worked by a denizen (2026-11-02: the minds' leftovers of Phase 3C's one path, DENIZENS.md's a portcullis and a lock, HOUSE.md's denizens and doors, for review): dq0tunnel's scene (its dice offset 4, dq0tunnel's), the dwarf's tries at the portcullis not given up: kept from the character by the portcullis let down (from the character's side, its winch's), it heaves at it from the far side (E_DEN DE_HEAVES, the character's code: wwin.c's heave, P_LIFT by its sheet), and raises it (DE_RAISES) or, held twice, strains at its bars (DE_BENDS), each told seen or heard, and each heard as the character's own would be (the user's, 2026-11-17, GAME-CRITIQUE.md's 4.2: the sound task's), a portcullis raised (the world's *chains), a strain a work noise (*dig); its way there found (the minds' ways: a field made, dq0d's rb).  [dq0tunnel's what, for the scene:] Dingus Quest Zero's tunnellers (slice 4.11, 2026-11-01: DENIZENS.md's tunnellers and builders, HOUSE.md's tunnellers, for review): a hand-written theme's dwarf miners (seed 1, south of the start, wary; a miner digs with the tools it carries, kinds.txt's ways m: its pick, outfits.txt's [role khuzmin]), the character in their guardroom, the portcullis it came in by let down behind it ('close the door'); one of them put in the passage beyond it, hostile, drawn on to where it last sensed the character (the scene set as the first wait's typed: the hub's actor and its record, the minds' drawn and last-sensed square poked).  A portcullis it can't raise, no way nearer: it digs its way round it (dq0d's dig_way, a diagonal round the door: nearer as the crow flies; I_KIT's KT_DIG, the world's wdig.c a spell of ten minutes at a time by the character's rules: a pick's rate on the wall, a Strength test by its sheet), its first spell seen through the portcullis (E_DEN's DE_DIG: \"The dwarf miner digs into the wall.\", or heard, a scraping in rock), the hole kept as it goes (DUG), and through (DE_DUG: the square a passage, told seen, \"A fresh tunnel opens ...\", or heard, rock falling); the dwarf come through it after; both referees",
      init: 't_rc', cycles: 7000e6,   // (2026-11-08, one line of sight: the dwarf sees the character through the bars, heaves the portcullis up and comes at it, knocking it out: the game runs on till it comes round, 6.1G cycles; 3000e6 before)
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Diggers | khuzmin | 0-0 | 96 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc -R 4',
        'open the door', 'go through it', 'turn around', 'close the door ahead', 'wait', 'wait', 'wait 1 minute', 'quit', 'echo $status'] })), ymLog: true },
      start(m) {
        m.portc = true;
        dq0Played(m);
        const a = m.acia, read = a.read;
        let typed = '', done = false;
        m.tun = null;
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (typed === 'wait' && !done && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L, K) => {   // (The scene: one dwarf miner beyond the shut door ahead, hostile, drawn on)
                const u16 = o => h[o] | h[o + 1] << 8;
                const w16 = (o, v) => { h[o] = v & 255; h[o + 1] = v >> 8 & 255; };
                const px = u16(L.pcX), py = u16(L.pcY), sn = h[L.pcSn], S = stratumRec(m, sn), ch = liveChunks(m, sn);
                const tile = (x, y) => {
                  const b = S && liveChunks(m, sn)[((x - S.x0) >> 5) + ',' + ((y - S.y0) >> 5)];
                  return b ? b[443 + ((y - S.y0) & 31) * 32 + ((x - S.x0) & 31)] & 15 : -1;
                };
                const at = k => L.actor + k * L.actorSize, named = k => {
                  let n = '';
                  for (let i = 0; h[at(k) + L.aName + i] && i < 12; i++) n += String.fromCharCode(h[at(k) + L.aName + i]);
                  return n;
                };
                const f = h[L.pcFace], dx = [0, 1, 1, 1, 0, -1, -1, -1][f], dy = [-1, -1, 0, 1, 1, 1, 0, -1][f];
                const k = [...Array(L.nactors).keys()].find(j => named(j) === 'dwarf miner');
                if (k !== undefined && ch && tile(px + dx, py + dy) === 3 && [1, 4].includes(tile(px + 2 * dx, py + 2 * dy))) {
                  const x = px + 2 * dx, y = py + 2 * dy, o = at(k);
                  w16(o + L.aX, x);
                  w16(o + L.aY, y);
                  h[o + L.aSn] = sn;
                  h[o + L.aAttitude] = K.AT_HOSTILE;
                  h[o + L.aDoing] = 0;
                  const R = dq0Rec(m), q = R.at(h[o + L.aDen]);
                  R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8;
                  R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8;
                  R.mem[q + R.SN] = sn;
                  R.mem[q + R.ATTITUDE] = K.AT_HOSTILE;
                  const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
                  const ad = dq0Ad(lbl), ram = dq0LaterRam(m);
                  ram[ad('drawn') + k] = 8;
                  ram[ad('lsx') + 2 * k] = px & 255; ram[ad('lsx') + 2 * k + 1] = px >> 8;
                  ram[ad('lsy') + 2 * k] = py & 255; ram[ad('lsy') + 2 * k + 1] = py >> 8;
                  h[L.denSeq] = h[L.denSeq] + 1 & 255;
                  m.tun ={ k, door: [px + dx, py + dy], beyond: [x, y], pc: [px, py], tile };
                }
                done = true;
              }, null, 'the dwarf beyond the door', true);
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), { K } = m.dq0.layout();
        if (!m.tun) return ['the scene not set: no dwarf miner near, or no portcullis ahead with a floor beyond it'];
        const dens = T.flatMap(t => t.dens).filter(e => dq0Act(K, e) >= 0 && e.who === m.tun.k + 1);
        const HEAVES = dq0Den(K, 'TASK.HEAVE'), RAISES = dq0Den(K, 'PORTAL.RAISED'), BENDS = dq0Den(K, 'TASK.BEND');
        if (!dens.some(e => dq0Act(K, e) === HEAVES)) f.push('the dwarf never heaved at the portcullis (E_TASK:den LT_HEAVE)');
        if (!dens.some(e => dq0Act(K, e) === RAISES || dq0Act(K, e) === BENDS)) f.push('the portcullis neither raised nor its bars strained at (E_PORTAL:den PO_RAISED, E_TASK:den LT_BEND)');
        if (!/The dwarf miner sets to heaving at the portcullis\.|iron scraping/.test(s)) f.push('its heaving neither seen nor heard');
        for (const [de, snd, what] of [[RAISES, WSND.chains, 'the portcullis it raised not heard as one raised (the world sound *chains)'],
          [BENDS, WSND.dig, 'its strain at the bars not heard as a work noise (the world sound *dig)']]) {   // (As the character's own: 2026-11-17)
          if (dens.some(e => dq0Act(K, e) === de) && !m.played.some(p => p.who === m.tun.k + 1 && p.snd === snd)) f.push(what + ': ' + JSON.stringify(m.played.filter(p => p.who)));
        }
        this.notes = ['the dwarf heard as: ' + [...new Set(m.played.filter(p => p.who === m.tun.k + 1).map(p => p.snd))].join(' ')];
        for (const e of dens.filter(e => dq0DoorAct(K, e))) if (e.w1 !== m.tun.door[0] || e.w2 !== m.tun.door[1]) f.push('a portal worked not the portcullis: ' + [dq0Act(K, e), e.w1, e.w2]);
        const h = m.dq0.bank(0), lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
        if (!m.taskRam[h[12 + 2]][parseInt(/^al ([0-9A-F]+) \._rb$/m.exec(lbl)[1], 16)]) f.push('no way found (dq0d\'s rb: the ways\' bank never had)');
        if (f.length) f.push(JSON.stringify(dens.filter(e => dq0Act(K, e)).map(e => [dq0Act(K, e), e.w1, e.w2, e.t])) + ' ' + s.slice(s.indexOf('> close the door'), s.indexOf('> close the door') + 1500));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0denportal', outfit: true, meaning: true, near: ['denizens'], what: "Dingus Quest Zero's one path for every actor (Phase 3C, 2026-11-02: DUNGEON.md's one path, DENIZENS.md's doors, HOUSE.md's denizens and doors, for review): a denizen's mind posts the character's own intent (I_PORTAL) and the world carries it out by the character's parts (wdoor.c's, by the world's wport.c).  A hand-written theme's wary bandits (seed 1, dq0kit's); the character (a rope and a shortsword carried more, dq0 -k: twelve pounds, its burden as the scene was written before D13's free pounds) opens the door ahead and shuts it again, and a bandit is put beyond it, hostile, drawn on to where it last sensed the character (the scene set as the first wait's typed: the hub's actor and its record, the minds' drawn and last-sensed square poked): no step nearer but through the shut door, it opens it (E_DEN DE_OPENS at the door's square: 'The bandit opens the door.'), comes through and fights the character; and a bandit fleeing beyond the door (the scene set as the last wait's typed, 2026-11-02: a living one put there, fleeing, the minds' fled poked, whichever way the fight's dice went), the character beyond it, slams the door shut behind it (DE_SLAMS at the door: 'The bandit slams the door shut.', unseen if the character lies senseless as it's done, the user's, 2026-11-14; the door shut in its chunk at the end); each heard as the character's own would be (the user's, 2026-11-17, GAME-CRITIQUE.md's 4.2: the sound task's, a denizen's door work told but silent before): the opening played as a door opening (the world's *open), the slam as a door shutting (*shut), the bandit's own",
      init: 't_rc', cycles: 3000e6,
      machine: { ymLog: true, input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k rope,shortsword -S /ram/s.sc',
        'open the door', 'close the door', 'wait', 'wait', 'wait', 'wait 1 minute', 'quit', 'echo $status'] })) },
      start(m) {
        dq0DoorScene(m, 'wait', 'bandit');
        dq0Played(m);
        const a = m.acia, read = a.read;       // (The slam's scene, 2026-11-02, as the last wait's typed: whichever way the fight's dice went, a
        let typed = '';                        //   living bandit put beyond the open door, fleeing, the character on the other side: the minds' fled)
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (typed === 'wait 1 minute' && m.door && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L, K, at) => {
                const u16 = o => h[o] | h[o + 1] << 8, w16 = (o, v) => { h[o] = v & 255; h[o + 1] = v >> 8 & 255; };
                const name = k => { let n = ''; for (let i = 0; h[at(k) + L.aName + i] && i < 12; i++) n += String.fromCharCode(h[at(k) + L.aName + i]); return n; };
                const up = [...Array(L.nactors).keys()].filter(k => h[at(k) + L.aState] && name(k) === 'bandit' && h[at(k) + L.aDoing] !== K.DO_DOWN);
                const on = (k, q) => u16(at(k) + L.aX) === q[0] && u16(at(k) + L.aY) === q[1];
                const k = up.find(j => on(j, m.door.door)) ?? up.find(j => on(j, m.door.beyond)) ?? up[0];
                if (k !== undefined && (m.door.state(...m.door.door) & 1)) {
                  const [x, y] = m.door.beyond, o = at(k), R = dq0Rec(m), q = R.at(h[o + L.aDen]);
                  w16(o + L.aX, x);
                  w16(o + L.aY, y);
                  R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8;
                  R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8;
                  h[o + L.aAttitude] = K.AT_UNFRIENDLY;
                  const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
                  const ad = dq0Ad(lbl), ram = dq0LaterRam(m);
                  ram[ad('fled') + k] = 8;
                  ram[ad('sgen') + k] = 0;
                  h[L.denSeq] = h[L.denSeq] + 1 & 255;
                  m.fleer = k;
                }
              }, null, 'the bandit fleeing beyond the door', true);
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), { K } = m.dq0.layout(), OPENS = dq0Den(K, 'PORTAL.OPENED'), SLAMS = dq0Den(K, 'PORTAL.SLAMMED');
        if (!m.door) return ['the scene not set: no bandit near, or no door ahead with a floor beyond it: ' + JSON.stringify(m.doorWhy)];
        const dens = T.flatMap(t => t.dens).filter(e => dq0Act(K, e) >= 0 && e.who === m.door.k + 1);
        const opens = dens.filter(e => dq0Act(K, e) === OPENS);
        if (!opens.length) f.push('the bandit never opened the door (E_PORTAL:den PO_OPENED)');
        const slammed = T.flatMap(t => t.dens).filter(e => dq0Act(K, e) === SLAMS && e.w1 === m.door.door[0] && e.w2 === m.door.door[1]);
        if (!slammed.length) f.push('no bandit slammed the door shut as it fled (E_PORTAL:den PO_SLAMMED)');
        for (const e of [...opens, ...slammed]) if (e.w1 !== m.door.door[0] || e.w2 !== m.door.door[1]) f.push('a door worked not the one between them: ' + [e.a, e.w1, e.w2]);
        if (opens.length && slammed.length && slammed[0].t < opens[0].t) f.push('slammed before it was opened');
        if (m.door.state(...m.door.door) & 1) f.push('the door open in its chunk at the end');
        if (!/The bandit opens the door\./.test(s)) f.push('its opening not seen: "The bandit opens the door."');
        const ko = T.flatMap(t => t.dens).find(e => e.kind === 'E_FIGHT' && e.def === 0 && (e.ff & 4)), up = ko && T.flatMap(t => t.events).find(e => e.kind === 'E_READY' && e.t >= ko.t);
        const lay = slammed.length && ko && slammed[0].t >= ko.t && (!up || slammed[0].t < up.t);   // (Senseless as it was slammed: nothing seen, the user's, 2026-11-14)
        if (!lay && !/The bandit slams the door shut\./.test(s)) f.push('its slam not seen: "The bandit slams the door shut."');
        if (lay && /The bandit slams the door shut\./.test(s)) f.push('its slam seen as it lay senseless');
        if (!T.flatMap(t => t.dens).some(e => e.kind === 'E_FIGHT' && e.who === m.door.k + 1)) f.push('the bandit never came through to fight');
        if (opens.length && !m.played.some(p => p.who === m.door.k + 1 && p.snd === WSND.open)) f.push('its opening not heard as a door opening (the world\'s *open): ' + JSON.stringify(m.played.filter(p => p.who)));
        if (slammed.length && !lay && !m.played.some(p => p.who === slammed[0].who && p.snd === WSND.shut)) f.push('its slam not heard as a door shutting (the world\'s *shut): ' + JSON.stringify(m.played.filter(p => p.who)));
        // (The act table's parity, 2026-11-19: the character's opening and shutting heard as the bandit's are, by the same
        // rows, at the door: its E_NOISE the row's loudness and NZ_DOOR, the bandit's E_DEN the row's loudness and DE_*)
        const A = dq0Acts(), [dx, dy] = m.door.door;
        let done = 0;
        for (const [line, r, po] of [['open the door', A.open, 'PO_OPENED'], ['close the door', A.shut, 'PO_CLOSED']]) {
          if (!dq0Ev(T.of(line), 'E_PORTAL', { po }).length) continue;   // (Open already as it begins: the scene's)
          const me = dq0Ev(T.of(line), 'E_NOISE', { a: r.loud, b: r.nz });
          done++;
          if (!me.length) f.push('"' + line + '" made no noise by its row (E_NOISE ' + r.loud + ', ' + r.nz + '): ' + dq0Evs(T.of(line)));
          else if (me[0].w1 !== dx || me[0].w2 !== dy) f.push('"' + line + '"\'s noise not at the door: ' + [me[0].w1, me[0].w2]);
        }
        if (!done) f.push('the character neither opened nor shut the door');
        for (const [es, r] of [[opens, A.open], [slammed, A.slam]]) for (const e of es) if (dq0Act(K, e) !== dq0Told(r) || e.b !== r.loud) f.push('the bandit\'s ' + r.name + ' not by its row: ' + [dq0Act(K, e), e.b] + ' not ' + [dq0Told(r), r.loud]);
        if (f.length) f.push(JSON.stringify(dens.filter(e => dq0Act(K, e)).map(e => [dq0Act(K, e), e.w1, e.w2, e.t])) + ' ' + s.slice(s.indexOf('> close the door'), s.indexOf('> close the door') + 1500));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0denunbar', outfit: true, meaning: true, near: ['denizens'], what: "Dingus Quest Zero's denizen unbarring a door to open it, heard as the character's own (the user's, 2026-11-17: \"A key, a bar and a pick make quiet sounds\", and a denizen's unbarring that opens a door plays the door opening, as the character's does; built/2026-11-17-bodies.md's noticed: its PO_UNBARRED a DE_UNBARS, silent): dq0allydoor's scene (seed 1's bandits, the door ahead opened and shut, a bandit put beyond it and made the character's ally), the door barred from the bandit's side (its portal record's state and its bar's side poked as the look's typed); \"ask the bandit to open the door\" (its errand's PA_OPEN, the character's own act; a mind's own door plan lifts a bar first, PA_LIFT, two doings): the bandit lifts the bar and opens the door at once, the character's own unbarring (E_DEN DE_UNBARRED at the door's square: 'The bandit lifts the bar and opens the door.', the character's own words, PORTAL.unbarred's piece; heard, a door opening), played as the door opening, as the character's is (the world's *open)",
      init: 't_rc', cycles: 2500e6,
      machine: { ymLog: true, input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc',
        'open the door', 'close the door', 'look', 'ask the bandit to open the door', 'wait', 'wait', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'look', n: 1, name: 'bandit', set: { attitude: 5, doing: 0 } }, { g: 1, line: 'ask the bandit to open the door', n: 1, name: 'bandit', set: { attitude: 5 } }]);
        dq0DoorScene(m, 'look', 'bandit', (h, o, L, K) => {   // (The door barred, its bar on the bandit's side: the way from the door to it)
          const f = h[L.pcFace], u16 = q => h[q] | h[q + 1] << 8;
          const x = u16(L.pcX) + [0, 1, 1, 1, 0, -1, -1, -1][f], y = u16(L.pcY) + [-1, -1, 0, 1, 1, 1, 0, -1][f];
          const live = !(f & 1) && dq0PortalAt(m, h[L.pcSn], x, y);   // (The cache's own bytes: its record's state, 3; its bar's side, 7)
          if (live) { live.b[live.o + 3] = (live.b[live.o + 3] & ~1) | 4; live.b[live.o + 7] = f >> 1; m.barred = { side: f >> 1 }; }
        });
        dq0Played(m);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), { K } = m.dq0.layout();
        if (!m.door || !m.barred) return ['the scene not set: no bandit near, no door ahead with a floor beyond it, or not barred: ' + JSON.stringify(m.doorWhy)];
        const dens = T.flatMap(t => t.dens).filter(e => dq0Act(K, e) >= 0 && e.who === m.door.k + 1 && e.w1 === m.door.door[0] && e.w2 === m.door.door[1]);
        const unbarred = dens.filter(e => dq0Act(K, e) === dq0Den(K, 'PORTAL.UNBARRED'));
        if (!unbarred.length) f.push('the bandit never unbarred and opened the door (E_PORTAL:den PO_UNBARRED at the door)');
        if (dens.some(e => dq0Act(K, e) === dq0Den(K, 'PORTAL.LIFTED') || dq0Act(K, e) === dq0Den(K, 'PORTAL.OPENED'))) f.push('its unbarring told in two (PO_LIFTED, PO_OPENED), not as the character\'s one');
        if (!/The bandit lifts the bar and opens the door\.|a door opening/.test(s)) f.push('its unbarring neither seen ("The bandit lifts the bar and opens the door.") nor heard');
        if (unbarred.length && !m.played.some(p => p.who === m.door.k + 1 && p.snd === WSND.open)) f.push('the door it unbarred not heard opening (the world\'s *open): ' + JSON.stringify(m.played.filter(p => p.who)));
        if (m.door.state(...m.door.door) & 4) f.push('the door still barred in its chunk');
        const a = T.of('ask the bandit to open the door');
        if (!a || !dq0Rep(a, 'sway', { kind: 'SW_ORDER', order: 'OR_OPEN', result: 'SR_OK' }).length) f.push('the ally not asked to open the door (' + JSON.stringify(a && a.replies.filter(r => r.req === 'sway')) + ')');
        if (f.length) f.push(JSON.stringify(dens.map(e => [e.a, e.w1, e.w2, e.t])) + ' ' + s.slice(s.indexOf('> close the door'), s.indexOf('> close the door') + 1500));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0denkey', outfit: true, meaning: true, near: ['denizens'], what: "Dingus Quest Zero's doors' keys and a denizen forcing a locked door (Phase 3C's one path, 2026-11-02: HOUSE.md's keys that fit, every actor's; DENIZENS.md's doors): at seed 1 (dq0denportal's wary bandits, the character with an iron key, dq0 -k), the character opens the door ahead and shuts it again; the door given a lock and the key made its own (the scene set as 'lock the door' is typed: the chunk's portal record's lock, the key's size and thick DOOR_KEY's), 'lock the door' locks it ('You lock it with its key.'); a bandit put beyond it, hostile, drawn on (dq0denportal's scene); it has no key, so it strains at the door (E_DEN DE_STRAINS: 'The bandit strains at the door.', or a door creaking) by the character's forcing (the referee's Strength test, its own sheet's), and, held, batters it (DE_BATTERS), each told seen or heard, till it's through or it gives up; each heard as the character's own would be (the user's, 2026-11-17, GAME-CRITIQUE.md's 4.2: the sound task's): its strain as work's noise (the world's *dig, the character's forcing's), a blow at the door as a blow (*blow), a door burst open as a door opening (*open)",
      init: 't_rc', cycles: 4000e6,
      machine: { ymLog: true, input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k 'iron key' -S /ram/s.sc",
        'open the door', 'close the door', 'lock the door', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait 1 minute', 'quit', 'echo $status'] })) },
      start(m) {
        dq0DoorScene(m, 'wait', 'bandit');
        dq0Played(m);
        const a = m.acia, read = a.read;
        let typed = '';
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (typed === 'lock the door' && m.dq0 && m.dq0.bank(0) && !m.keyed) dq0SceneNow(m, (h, L, K) => {   // (The door ahead given a lock, the key the character's)
                const u16 = o => h[o] | h[o + 1] << 8;
                const px = u16(L.pcX), py = u16(L.pcY), sn = h[L.pcSn], f = h[L.pcFace];
                const x = px + [0, 1, 1, 1, 0, -1, -1, -1][f], y = py + [-1, -1, 0, 1, 1, 1, 0, -1][f], P = dq0PortalAt(m, sn, x, y);
                const id = 0x8000 | ((x * 37 + y * 101 + sn * 4099) & 0x7FFF), per = Math.floor(0x2000 / L.itemSize);
                let key = -1;
                for (let i = 1; P && i < L.nitems && key < 0; i++) {
                  const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize;
                  if (b && b[o + L.iKind] === K.KI_KEY && b[o + L.iWhere] !== K.IW_DEN && b[o + L.iWhere] !== K.IW_SQUARE) {
                    b[o + L.iSize] = id & 255;
                    b[o + L.iThick] = id >> 8;
                    key = i;
                  }
                }
                if (P && key > 0) {
                  if (!P.b[P.o + 4]) P.b[P.o + 4] = 3;   // (Its lock: three steps worse to pick)
                  m.keyed = { door: [x, y], sn, key };
                }
              }, null, 'the door given a lock, its key', true);
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), { K } = m.dq0.layout();
        if (!m.keyed) return ['the key not made the door\'s: no door ahead, or no iron key carried'];
        if (!m.door) return ['the scene not set: no bandit near, or no door ahead with a floor beyond it: ' + JSON.stringify(m.doorWhy)];
        if (!/> lock the door[^>]*You lock the door with its key\./.test(s)) f.push('"lock the door" not "You lock the door with its key."');
        const dens = T.flatMap(t => t.dens).filter(e => dq0Act(K, e) >= 0 && e.who === m.door.k + 1), D = n => e => dq0Act(K, e) === dq0Den(K, n);
        const strains = dens.filter(D('TASK.FORCE')), opens = dens.filter(D('PORTAL.OPENED'));
        const picks = dens.filter(D('TASK.PICK')), picked = dens.some(D('PORTAL.PICKED'));   // (A robber's kind picks it first, 2026-11-02)
        if (!picks.length) f.push('the bandit never worked at the lock (E_TASK:den LT_PICK: a robber\'s kind picks first)');
        if (!picked && !strains.length) f.push('the bandit, the lock not picked, never strained at the locked door (E_TASK:den LT_FORCE)');
        if (opens.length && !picked && strains.length && opens[0].t < strains[0].t) f.push('the locked door opened before it was picked or forced');
        if (!/The bandit sets to picking the lock\.|a faint scratching/.test(s)) f.push('its picking neither seen nor heard');
        if (!picked && !/The bandit sets to forcing the door\.|a door creaking/.test(s)) f.push('its forcing neither seen nor heard');
        if (!picked && !dens.some(e => D('PORTAL.FORCED')(e) || D('DE_BATTERS')(e))) f.push('its forcing neither burst the door nor, held, went on to battering');
        const heard = (de, snd, what) => { if (dens.some(D(de)) && !m.played.some(p => p.who === m.door.k + 1 && p.snd === snd)) f.push(what + ': ' + JSON.stringify(m.played.filter(p => p.who))); };
        heard('TASK.FORCE', WSND.dig, 'its strain at the door not heard as a work noise (the world sound *dig)');
        heard('DE_BATTERS', WSND.blow, 'its blows at the door not heard as a blow (the world sound *blow)');
        heard('PORTAL.FORCED', WSND.open, 'the door it burst not heard opening (the world sound *open)');
        heard('TASK.PICK', WSND.click, 'its picking at the lock not heard, quiet (the world sound *click: 2026-11-17)');
        heard('PORTAL.PICKED', WSND.click, 'the lock it picked not heard, quiet (the world sound *click)');
        // (The character's own key turned in the lock: a quiet noise the minds hear, E_NOISE NZ_CLICK of 1, and played, its
        // *click: the user's, 2026-11-17, "A key, a bar and a pick make quiet sounds ... for every actor")
        const lk = T.of('lock the door');
        if (!dq0Ev(lk, 'E_NOISE', { a: 1, b: K.NZ_CLICK }).length) f.push('the key turned in the lock made no quiet noise (E_NOISE NZ_CLICK, 1)');
        if (!m.played.some(p => p.who === 0 && p.snd === WSND.click)) f.push('the key turned in the lock not played (the world sound *click): ' + JSON.stringify(m.played.filter(p => !p.who)));
        // (The act table's parity, 2026-11-19: the character's key heard at the door by its row; the bandit's picking, its
        // forcing and their ends by theirs; its forcing the referee's P_FORCE of its own sheet, the character's purpose)
        const A = dq0Acts(), mine = dq0Ev(lk, 'E_NOISE', { a: A.lock.loud, b: A.lock.nz });
        if (mine.length && (mine[0].w1 !== m.door.door[0] || mine[0].w2 !== m.door.door[1])) f.push('the key\'s noise not at the door: ' + [mine[0].w1, mine[0].w2]);
        for (const r of [A.picking, A.picked, A.forcing, A.burst, A.held]) for (const e of dens.filter(e => dq0Act(K, e) === dq0Told(r))) if (e.b !== r.loud) f.push('the bandit\'s ' + r.name + ' not by its row: loud ' + e.b + ' not ' + r.loud);
        const forced = T.flatMap(t => t.replies).filter(q => q.kind === K.RS_TEST && q.a === A.forcing.p && q.actor === m.door.k + 1);
        if (strains.length && !forced.length) f.push('the bandit strained at the door with no test of its own sheet (RS_TEST P_FORCE, its actor)');
        this.notes = ['the bandit heard as: ' + [...new Set(m.played.filter(p => p.who === m.door.k + 1).map(p => p.snd))].join(' ')];
        if (process.env.DQ0SHOW) f.push(s.slice(s.indexOf('> lock the door'), s.indexOf('> lock the door') + 2500));
        for (const e of dens.filter(e => dq0DoorAct(K, e))) if (e.w1 !== m.door.door[0] || e.w2 !== m.door.door[1]) f.push('a door worked not the one between them: ' + [dq0Act(K, e), e.w1, e.w2]);
        if (f.length) f.push(JSON.stringify(dens.filter(e => dq0Act(K, e)).map(e => [dq0Act(K, e), e.w1, e.w2, e.t])) + ' ' + s.slice(s.indexOf('> lock the door'), s.indexOf('> lock the door') + 1800));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0dentake', outfit: true, meaning: true, near: ['denizens'], what: "Dingus Quest Zero's denizens taking things by the character's take (Phase 3C's one path, 2026-11-02: DUNGEON.md's one path, DENIZENS.md's things taken, HOUSE.md's denizens taking things, for review): at seed 1 (dq0denportal's wary bandits), the character, given a sword (dq0 -k), drops it at its feet; a bandit is put beside it with no weapon to hand (the scene set as the first wait's typed: the hub's actor and its record, its agear's AG_ARMED off, as the world has it for one unarmed), so its mind wants a weapon and posts the character's own intent (I_TAKE, a its wants: TW_ARMS), and the world takes the sword up for it by the take rule (wtake.c: within its reach, not fixed, its hands), held, its own (the item store's IW_DEN, its number's), told ('The bandit snatches up its sword.': E_BEAT WB_PICKS, its kind)",
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k sword -S /ram/s.sc",
        'drop the sword', 'wait', 'wait', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        const a = m.acia, read = a.read;
        let typed = '', done = false;
        m.take = null;
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (typed === 'wait' && !done && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L, K) => {   // (A bandit put beside the character, its agear unarmed)
                const u16 = o => h[o] | h[o + 1] << 8;
                const w16 = (o, v) => { h[o] = v & 255; h[o + 1] = v >> 8 & 255; };
                const px = u16(L.pcX), py = u16(L.pcY), sn = h[L.pcSn], S = stratumRec(m, sn);
                const tile = (x, y) => { const b = S && liveChunks(m, sn)[((x - S.x0) >> 5) + ',' + ((y - S.y0) >> 5)]; return b ? b[443 + ((y - S.y0) & 31) * 32 + ((x - S.x0) & 31)] & 15 : -1; };
                const at = k => L.actor + k * L.actorSize, named = k => {
                  let n = '';
                  for (let i = 0; h[at(k) + L.aName + i] && i < 12; i++) n += String.fromCharCode(h[at(k) + L.aName + i]);
                  return n;
                };
                const busy = (x, y) => [...Array(L.nactors).keys()].some(j => h[at(j) + L.aState] && u16(at(j) + L.aX) === x && u16(at(j) + L.aY) === y);
                const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
                const d = [[0, -1], [1, 0], [0, 1], [-1, 0]].find(([dx, dy]) => [1, 4].includes(tile(px + dx, py + dy)) && !busy(px + dx, py + dy));
                if (k !== undefined && d) {
                  const x = px + d[0], y = py + d[1], o = at(k);
                  w16(o + L.aX, x);
                  w16(o + L.aY, y);
                  h[o + L.aSn] = sn;
                  h[o + L.aDoing] = 0;
                  h[L.agear + k] &= ~1;           // (AG_ARMED: none to hand)
                  const R = dq0Rec(m), q = R.at(h[o + L.aDen]);
                  R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8;
                  R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8;
                  R.mem[q + R.SN] = sn;
                  h[L.denSeq] = h[L.denSeq] + 1 & 255;
                  m.take = { k, did: u16(o + L.aDid) };
                }
                done = true;
              }, null, 'the bandit beside, unarmed', true);
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), { L, K } = m.dq0.layout();
        if (!m.take) return ['the scene not set: no bandit near, or no open square beside the character'];
        if (!/> drop the sword[^>]*(Put down\.|You put down the sword\.)/.test(s)) f.push('the sword not put down');
        const picks = T.flatMap(t => [...t.events, ...t.dens]).filter(e => e.kind === 'E_BEAT' && e.beat === 'WB_PICKS' && e.b === m.take.k + 1);
        if (!picks.length) f.push('the bandit never took up a thing (E_BEAT WB_PICKS)');
        if (!/The bandit snatches up their sword\./.test(s)) f.push('not told "The bandit snatches up their sword."');
        const per = Math.floor(0x2000 / L.itemSize);
        let sword = null;
        for (let i = 1; i < L.nitems; i++) {
          const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize;
          if (b && b[o + L.iWhere] === K.IW_DEN && b[o + L.iOwner] === (m.take.did & 255) && b[o + L.iKind] === ((picks[0] || {}).w1 >> 8)) sword = { i, flags: b[o + L.iFlags] };
        }
        if (picks.length && !sword) f.push('the thing taken not the bandit\'s own in the store (IW_DEN, its number)');
        if (sword && !(sword.flags & K.I_HELD)) f.push('the sword not held');
        if (f.length) f.push(JSON.stringify(picks) + ' ' + s.slice(s.indexOf('> drop the sword'), s.indexOf('> drop the sword') + 1200));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0wayheld', near: ['denizens', 'gear'], what: "Dingus Quest Zero's walk over cut short by a denizen walked on only if the way has cleared since the stop (the user's, 2026-12-10: \"a take's walk cut short by a denizen walks on only if the way has cleared since the stop; a denizen still in the way ends the take, told once ('A giant rat is in the way.'). For every actor.\"): fifteen games at seed 3 (WAY_GAMES), each its thing dropped at one end of a straight way of the character's (wayRun's: a passage's, no way round a body on it; or a room's floor, one), two giant rats kept (dq0Alone), the character put at the other end, creeping, and the walk over typed; as it gets under way (its first step, the hub's: wayArm's scene) a rat put on the way's eighth square: a take ('take the sword') ends at the square before it, told once and last, nothing taken; on the room's floor it walks round it and takes the sword (as ever); the rat gone again as the walk stops before it (the stop's free_now), nothing told, the sword taken; a search of a thing lying off ('search the backpack', its walk over kept) ends, told once, not 'You can't get near enough to it.' after; 'go to the sword' stops, told once; a close-in ('go to the rat', its later legs) ends, told once, not 'You can't get near enough to the giant rat.' after; a gather ('gather the arrows') ends, told once, not 'You find nothing to gather.' after. Each stop's one E_NOWAY (N_DEN), the character on the square before the rat; each one ended taking no longer than the go-to's own walk and stop. And a walk refused at its first step for a body the character sees (the user's answer of 2026-12-11, built/2026-12-10-bw.md's: a walk whose only way is past a denizen doesn't set out; a rat put on the way's first square before it's typed, the character turned round twice so its look sees it): a take and a search of a thing lying off, each told once and last, nothing after (not 'You can't get near enough to it.'), the character not moved, no time spent; and the UI's walk to a feature (seed 3's passage outside the cell, dq0doorfar's: 'hit the door', the closed door two squares west, chosen; a rat on the square between): told once and last, not 'You can't get near enough to it.' after, its command let go. A body it doesn't know of isn't its walk's to refuse for (WORLD-MODEL.md's S1, bw's, 2026-12-11): the lit torch left at the far end, a rat in the dark passage between (on its first square, a close-in's and a gather's; on its second, a take's) sets out and is stopped where it meets it, told 'Something is in the way.' once and last (not its name: unseen), nothing after (not 'You can't get near enough to the giant rat.', 'You find nothing to gather.'), nothing taken, its time spent. And the UI's walk to a feature on a room's floor (featRun's: a room of seed 3's two squares deep, 'examine the door ahead' from six squares along its wall, walked up to first; a lantern lit, its reach six squares, so the door's seen from there), a rat put on its way's fifth square as it's under way: told once, it walks round it and the door's examined; another put across the room beside it (no way round): told once and last, its end, not 'You can't get near enough to it.' after, the character on the square before them",
      init: 't_rc', cycles: 20000e6,
      machine: { input: dq0Typed(dq0Game({ lines: [
        ...WAY_GAMES.flatMap(w => ['dq0 -p t -s 3 -c /ram/c.hm -T' + w.kit, ...(w.lines || ['look', ...w.drop, 'creep', 'wait', ...(w.see ? ['turn around', 'turn around'] : []), 'look', w.cmd, 'look', 'inventory']), 'quit']),
        'echo $status'] })) },
      start(m) {
        const self = this, a = m.acia, read = a.read, arm = wayArm(m);
        let typed = '', g = 0, seen = {};
        self.ways = [];
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (/^dq0 /.test(typed)) { ++g; seen = {}; }
              seen[typed] = (seen[typed] || 0) + 1;
              const G = WAY_GAMES[g - 1], w = self.ways[g - 1] || (self.ways[g - 1] = { g });
              if (G && m.dq0 && m.dq0.bank(0)) {
                if (typed === 'look' && seen[typed] === 1 && G.door) dq0SceneNow(m, (h, L, K, at, named) => {
                  const rats = [...Array(L.nactors).keys()].filter(k => h[at(k) + L.aState] && named(k) === 'giant rat');
                  dq0Alone(m, h, L, K, at, rats.slice(0, 1));
                  if (!rats.length) return;
                  w.den = h[at(rats[0]) + L.aDen];
                  DEN_AT(m, w.den, ...G.door)(h, L, K, at);   // (On the passage's square west of where the character comes out)
                  w.run = [[G.door[0] + 1, G.door[1]], G.door];
                  w.put = true;
                }, null, 'a rat in the passage outside the cell, the others off', true);
                else if (typed === 'look' && seen[typed] === 1 && G.feat) dq0SceneNow(m, (h, L, K, at, named) => {
                  const rats = [...Array(L.nactors).keys()].filter(k => h[at(k) + L.aState] && named(k) === 'giant rat');
                  dq0Alone(m, h, L, K, at, rats.slice(0, 2));
                  if (rats.length < 2) return;
                  const den = h[at(rats[0]) + L.aDen], fden = h[at(rats[1]) + L.aDen];
                  DEN_AT(m, den, 32712, 32790)(h, L, K, at);   // (Off its floor a moment, then parked near, off the way: put in
                  DEN_AT(m, fden, 32713, 32790)(h, L, K, at);  // it as the walk's under way; far, out of the world's live ones)
                  const fr = featRun(m, h, L);           // (The cell's floor as it is with them gone)
                  if (!fr) return;
                  DEN_AT(m, den, ...fr.park[0])(h, L, K, at);
                  DEN_AT(m, fden, ...fr.park[1])(h, L, K, at);
                  Object.assign(w, { run: fr.run, win: fr.win, across: fr.across, den, fden });
                }, null, 'a door to walk up to along its room\'s wall, two rats off', true);
                else if (typed === 'look' && seen[typed] === 1) dq0SceneNow(m, (h, L, K, at, named) => {
                  const rats = [...Array(L.nactors).keys()].filter(k => h[at(k) + L.aState] && named(k) === 'giant rat');
                  const run = wayRun(m, h, L, G.n + 1, G.narrow);
                  dq0Alone(m, h, L, K, at, rats.slice(0, 2));
                  if (!run || rats.length < 2) return;
                  w.park = run[0];
                  w.run = run.slice(1);
                  w.den = h[at(rats[0]) + L.aDen];
                  w.fden = h[at(rats[1]) + L.aDen];
                  const end = G.foe ? G.n - 2 : G.n - 1;
                  PC_AT(...w.run[end], ...w.run[end - 1])(h, L);
                  DEN_AT(m, w.den, ...(G.first && !G.foe ? w.run[G.at] : w.park))(h, L, K, at);   // (first: on its walk's square at)
                  w.put = G.first && !G.foe || undefined;
                  if (G.foe) DEN_AT(m, w.fden, ...w.run[G.n - 1])(h, L, K, at);
                  else dq0Alone(m, h, L, K, at, [rats[0]]);
                }, null, 'the character at one end of a way, two rats by it, the others off', true);
                if (typed === 'wait' && w.run) dq0SceneNow(m, PC_AT(...w.run[0], ...w.run[1]), null, 'the character at the other end of the way', true);
                if (typed === G.cmd && w.run && G.first && G.foe) dq0SceneNow(m, (...s) => { w.put = BODY_AT(w.den, ...w.run[1])(...s); }, null,
                  'a rat on the way\'s first square as the close-in\'s typed (its target the other rat, the one the character sees)', true);
                if (typed === G.cmd && w.run && !G.first) arm({ fn: (...s) => { w.put = BODY_AT(w.den, ...w.run[G.at])(...s); if (G.wall) w.wall = BODY_AT(w.fden, ...w.across)(...s); }, why: 'a rat in the way',
                  then: G.off && { at: w.run[G.at - 1], fn: (...s) => { w.off = BODY_AT(w.den, ...w.park)(...s); }, why: 'the rat gone from the way' } });
              }
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], A = dq0Answers(out), T = dq0Turns(m), said = A.filter(x => WAY_GAMES.some(G => G.cmd === x.cmd)), invs = A.filter(x => x.cmd === 'inventory');
        const cmds = T.filter(t => WAY_GAMES.some(G => G.cmd === t.line)), took = t => t && t.at && t.after ? t.after.pc.now - t.at.pc.now : -1;
        const STOP = 'A giant rat is in the way.', DARK = 'Something is in the way.', walks = {};
        WAY_GAMES.forEach((G, i) => {
          const w = this.ways[i] || {}, ans = (said[i] || { text: '' }).text;
          const inv = (invs[i] || { text: '' }).text, t = cmds[i], id = G.id + " ('" + G.cmd + "'): ";
          if (!w.run) return f.push(id + 'the scene not set: ' + (G.feat ? 'no door with a way of seven squares along its wall near' : 'no way of ' + (G.n + 1) + ' squares near') + ', or no two giant rats');
          if (G.wall && !w.wall) return f.push(id + 'no second rat put across the room');
          if (!w.put) return f.push(id + 'no rat put in the way: the walk never under way');
          if (!t) return f.push(id + 'its turn not found');
          const said1 = G.dark ? DARK : STOP, told = ans.split(said1).length - 1, stops = dq0Ev(t, 'E_NOWAY', { why: 'N_DEN' }).length;
          const pc = t.after && t.after.pc, at = pc ? [pc.x, pc.y] : null, stop = w.run[G.at - 1];
          walks[G.id] = took(t);
          if (G.off) {
            if (!w.off) f.push(id + 'the rat not taken away again as the walk stopped before it');
            if (told || stops) f.push(id + 'told "' + STOP + '" (' + told + ', ' + stops + ' E_NOWAY), the way clear again since the stop: ' + ans);
          } else if (told !== 1 || stops !== 1) f.push(id + 'not told "' + said1 + '" once (' + told + ' times, ' + stops + ' E_NOWAY N_DEN): ' + ans);
          if (G.dark && ans.includes(STOP)) f.push(id + 'the rat in the dark named, not seen: ' + ans);
          if (G.feat && !G.wall) {               // (A way round it: walked round, up to the door, the command again)
            const near = at && Math.abs(at[0] - w.win[0]) <= 1 && Math.abs(at[1] - w.win[1]) <= 1;
            if (ans.endsWith(STOP) || !near) f.push(id + 'not walked round the rat up to the door ' + JSON.stringify(w.win) + ' (after: ' + JSON.stringify(at) + '): ' + ans);
            if (!/door/i.test(ans.slice(ans.indexOf(STOP) + STOP.length))) f.push(id + 'the door not examined after the stop: ' + ans);
            return;
          }
          if (G.off || !G.narrow && !G.feat) {
            if (!/Taken\.$/.test(ans)) f.push(id + 'the sword not taken, its walk on (' + (G.off ? 'the way clear again' : 'a way round the rat') + '): ' + ans);
            if (!/\bsword\b/.test(inv)) f.push(id + 'no sword in hand after: ' + inv);
            return;
          }
          if (!ans.endsWith(said1)) f.push(id + 'told more after "' + said1 + '": ' + ans);
          if (!at || at[0] !== stop[0] || at[1] !== stop[1]) f.push(id + 'the character not on the square before the rat ' + JSON.stringify(stop) + ' after: ' + JSON.stringify(at));
          if (/^(take1?|dark)$/.test(G.id) && /\bsword\b/.test(inv)) f.push(id + 'the sword taken all the same: ' + inv);
          if (/can't get near enough|find nothing to gather|out of reach/.test(ans)) f.push(id + 'its own refusal told after the stop: ' + ans);
          if (G.first && (!t.at || t.at.pc.x !== w.run[0][0] || t.at.pc.y !== w.run[0][1])) f.push(id + 'not from its way\'s start ' + JSON.stringify(w.run[0]) + ': ' + JSON.stringify(t.at && [t.at.pc.x, t.at.pc.y]));
          if (G.first && !G.dark && took(t) !== 0) f.push(id + 'refused as it set out, but ' + took(t) + ' tenths spent: no walk, no time');
          if (G.dark && !(took(t) > 0)) f.push(id + 'a rat it doesn\'t see, but no time spent (' + took(t) + ' tenths): refused as it set out, not met');
        });
        for (const G of WAY_GAMES.filter(G => G.narrow && !G.off && !G.dark && G.id !== 'goto')) {   // (Lit: the dark's its own pace)
          if (walks[G.id] >= 0 && walks.goto >= 0 && walks[G.id] > walks.goto) f.push(G.id + ': its walk ended took longer (' + walks[G.id] + ' tenths) than the go-to walk and its stop (' + walks.goto + ')');
        }
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0denwayheld', near: ['denizens'], what: "Dingus Quest Zero's denizen's own walk over to a thing it wants cut short by another, walked on only if the way has cleared (the user's, 2026-12-10: \"a take's walk cut short by a denizen walks on only if the way has cleared since the stop; a denizen still in the way ends the take ... For every actor.\": dq0d.c's s_take_way, its TW_SEEN walk a step at a time, step_for's, each onto a square no one's on): seed 1's bandits and a theme's giant rats, the character given a sword (dq0 -k), on a straight passage of fourteen squares (wayRun's: no way round a body on it), the sword and the lit torch dropped at its end, a giant rat (a beast: it takes nothing up) three squares before them (its home, the minds' ahx and ahy, held there too since leash's round 2, 2026-12-14: one past its idle reach walks home, and the rat left the way when it was roused), a bandit four before the sword, its weapon not to hand (agear's AG_ARMED off) and facing them, the character in the dark at the passage's other end, out of the bandit's hearing, waiting a minute at a time: the bandit walks to the square before the rat and no further while it stands there (nine minutes), the sword not snatched up (no E_BEAT WB_PICKS of the bandit's); the rat sent off (dq0Alone, its home where it's sent), the bandit walks on past where it stopped, to the square beside the sword, and takes it up (aim's, 2026-12-11: E_BEAT WB_PICKS of the bandit's, the sword its own after, IW_DEN, none lying)",
      init: 't_rc', cycles: 4000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", "echo 'faction | Vermin | rat | 0-0 | 30 | - | 0 | w | -' >> /ram/g/theme.txt",
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k sword -S /ram/s.sc',
        'look', 'drop the sword', 'drop the lit torch', 'wait', ...Array(16).fill('wait 1 minute'), 'quit', 'echo $status'] })) },
      start(m) {
        const a = m.acia, read = a.read, w = this.way = {};
        let typed = '', mins = 0;
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (typed === 'wait 1 minute') ++mins;
              if (m.dq0 && m.dq0.bank(0)) {
                if (typed === 'look') dq0SceneNow(m, (h, L, K, at, named) => {
                  const one = n => [...Array(L.nactors).keys()].find(k => h[at(k) + L.aState] && named(k) === n);
                  const k = one('bandit'), rk = one('giant rat'), run = wayRun(m, h, L, 14, true);
                  dq0Alone(m, h, L, K, at, [k, rk].filter(j => j !== undefined));
                  if (!run || k === undefined || rk === undefined) return;
                  w.run = run;
                  w.den = h[at(k) + L.aDen];
                  w.rden = h[at(rk) + L.aDen];
                  PC_AT(...run[13], ...run[12])(h, L);
                  DEN_AT(m, w.den, ...run[9])(h, L, K, at);
                  DEN_AT(m, w.rden, ...run[12], 12000)(h, L, K, at);
                  walkHome(m, rk, run[12]);       // (Its home there too, so it stays: one past its leash walks home, leash's round 2)
                }, null, 'the character at the end of a passage, a bandit and a giant rat on it, the others off', true);
                if (typed === 'wait' && w.run) dq0SceneNow(m, PC_AT(...w.run[0], ...w.run[1]), null, 'the character at the passage\'s other end, in the dark', true);
                if (typed === 'wait 1 minute' && mins === 1 && w.run) dq0SceneNow(m, (h, L, K, at) => {
                  const k = denSlot(h, L, w.den), soon = 50 + (h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16);
                  if (k === undefined) return;
                  for (let i = 0; i < 4; i++) h[at(k) + L.aReady + i] = soon >>> (8 * i) & 255;
                  h[L.agear + k] &= ~1;           // (AG_ARMED: none to hand)
                  h[at(k) + L.aFace] = 4 * (w.run[1][1] > w.run[0][1]) + 2 * (w.run[1][0] > w.run[0][0]) + 6 * (w.run[1][0] < w.run[0][0]);
                  w.k = k;
                  w.did = h[at(k) + L.aDid] | h[at(k) + L.aDid + 1] << 8;
                  w.rk = denSlot(h, L, w.rden);
                }, null, 'the bandit free in five seconds, its weapon not to hand, facing the sword', true);
                if (typed === 'wait 1 minute' && mins === 10 && w.k !== undefined) dq0SceneNow(m, (h, L, K, at) => {
                  dq0Alone(m, h, L, K, at, [denSlot(h, L, w.den)]);
                  const rk = denSlot(h, L, w.rden), u16 = o => h[o] | h[o + 1] << 8;
                  if (rk !== undefined) walkHome(m, rk, [u16(at(rk) + L.aX), u16(at(rk) + L.aY)]);   // (At home where it's sent)
                  w.gone = true;
                }, null, 'the giant rat sent off', true);
              }
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], w = this.way, W = dq0Turns(m).filter(t => t.line === 'wait 1 minute'), A = dq0Answers(out).filter(x => x.cmd === 'wait 1 minute');
        if (!w.run) return ['the scene not set: no passage of fourteen squares near, or no bandit and giant rat'];
        if (w.k === undefined || w.rk === undefined || !w.gone) return ['the scene not set: ' + JSON.stringify({ k: w.k, rk: w.rk, gone: w.gone })];
        if (W.length !== 16 || A.length !== 16) return ['the minutes not all waited: ' + W.length + ' turns, ' + A.length + ' answers'];
        // (Its square along the passage, from the character's end: its distance in squares, -1 off the passage's line)
        const R = w.run, dx = R[1][0] - R[0][0], dy = R[1][1] - R[0][1];
        const on = (t, k) => ((t.after && t.after.actors) || []).find(a => a.state && a.k === k);
        const along = a => !a ? -1 : (a.x - R[0][0]) * dy - (a.y - R[0][1]) * dx ? -1 : (a.x - R[0][0]) * dx + (a.y - R[0][1]) * dy;
        const picks = t => [...t.events, ...t.dens].filter(e => e.kind === 'E_BEAT' && e.beat === 'WB_PICKS' && e.b === w.k + 1);
        const held = W.slice(0, 8), pos = held.map(t => along(on(t, w.k))), past = W.slice(9).map(t => along(on(t, w.k)));
        if (!held.every(t => along(on(t, w.rk)) === 12)) f.push('the giant rat not kept in the way (the passage\'s thirteenth square): ' + JSON.stringify(held.map(t => on(t, w.rk))));
        if (!pos.includes(11)) f.push('the bandit never walked over to the square before the giant rat (its walk to the sword not under way): ' + JSON.stringify(pos));
        if (pos.some(p => p >= 12)) f.push('the bandit got past the giant rat still in its way: ' + JSON.stringify(pos));
        if (W.slice(0, 9).some(t => picks(t).length) || A.slice(0, 9).some(x => /snatches up/.test(x.text)))
          f.push('the sword snatched up with the giant rat still in the way: ' + JSON.stringify(W.slice(0, 9).map(picks)) + ' ' + JSON.stringify(A.slice(0, 9).map(x => x.text)));
        if (!past.some(p => p >= 12)) f.push('the bandit never walked on past where it stopped, the way clear again: ' + JSON.stringify(past));
        // (The way clear again, the sword taken up: its take, the bandit's E_BEAT WB_PICKS, the sword its own after, none lying)
        const swords = (W[15].after && W[15].after.items || []).filter(t => t.name === 'sword');
        if (!W.slice(9).some(t => picks(t).length)) f.push('the sword never taken up, the way clear again (no E_BEAT WB_PICKS of the bandit\'s): its squares ' + JSON.stringify(past));
        if (!swords.some(t => t.where === 'IW_DEN' && t.did === w.did)) f.push('the sword not the bandit\'s own after (IW_DEN): ' + JSON.stringify(swords));
        if (swords.some(t => t.where === 'IW_SQUARE')) f.push('a sword lying still: ' + JSON.stringify(swords));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0denwalkto', near: ['denizens'], what: "Dingus Quest Zero's denizen's own walk over to a thing it wants ends beside the thing, and it takes it there (aim's, 2026-12-11: OPEN.md's W10, bw's follow-up; the user's P2, the character's walk over the same for every actor: dq0d.c's s_take_way, the world's TW_SEEN its offsets from the square the denizen asked from, kept by its mind, the thing's own square gone to wherever it's gone since, asked again beside it): seed 1's bandits (dq0dentake's theme, each game's own folder), the character given a sword (dq0 -k), on a straight passage of fourteen squares that goes on four past the thing (wayRun's: no way round a body on it), the sword dropped on its tenth square, the lit torch on the square before it (its light reaching every square the games use, in the character's sight: the turns pace moves one out of sight coarsely), a bandit put three squares before them, its weapon not to hand (agear's AG_ARMED off), facing them, its home there (its mind's: its leash's, no bar to the walk), the character in the dark at the passage's other end, turned about twice (its view of the passage fresh), waiting a minute at a time, twelve: the bandit walks to the square beside the sword and takes it up there (E_BEAT WB_PICKS of the bandit's; the sword its own after, IW_DEN, none lying; what it saw forgotten as it takes it, the world's: no step after, the character resting, no idle wandering in its sight), never further on (its squares as the world writes them, from its first step to the take).  The stale ones, as the world first tells it it sees the sword (its dig_t TW_SEEN): the sword hidden (I_HIDDEN, unsensed as it comes): it walks to the square beside where it lay and asks there, nothing taken, never further on; put three squares past the sword (walked off, within its sight's four squares): it goes back to the square beside it on its side and takes it up there, never nearer before; put five short of it, two behind where it set out (walked off beyond its sight), its next look due at once: it asks again from where it stands, no nearer the sword first (its mind's square for its take that square as the world reads it), the world telling it nothing (the sword out of its sight); that scene's world part, its body put and its look due, put in first, at the end of the turn the world told it in, and its mind's take's look due a scene after it, so the clock's step that comes after that turn finds it where it's put in every layout (hold's second round's, 2026-12-15: the two the other way round, the mind's first as dq0SceneNow has them, its body went in before the step or after it by where the CPU was, the stir the step told saying 20 feet or 30 by the build's layout).  Aim's second round's: its home's leash ending where it stands (its home twice its range and 8 squares behind it, kinds.txt's range: the leash a fight's walk has): it walks on past its leash to the square beside the sword and takes it up there (its walk to a thing it sees not on its leash, WORLD-MODEL.md's P1); and the chalk dropped three squares past the sword too (dq0 -k), the bandit's look and its turn put off as the world first tells it it sees the sword, then won over (allied, following: influence's), sent to fetch the chalk (its errand's square its mind's afx and afy, order's) and let go (\"tell the bandit to leave\": friendly, no errand), put two squares past the sword facing it, its look due at once: what it saw before its errand forgotten as the errand was given (its dig_t no TW_SEEN as it's let go: the world's take of nothing, order's), its first look a take asked from where it stands, no step first toward the errand's square plus its old offsets; then it goes to the square beside the sword on its side and takes it up there.  Leash's (2026-12-14, W11: WORLD-MODEL.md's P1, \"the leash bounds how far it goes out, never whether it can come home\"): the short one, the sword taken two squares past its leash, then the character turned away (the bandit out of its sight: the turns pace's coarse moves) and waiting two hours, an hour at a time: it comes back within its leash, never a step further from home while past it (today it stands where it took the sword, every step from there past its leash refused)",
      init: 't_rc', cycles: 8000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt",
        ...WALK_GAMES.flatMap((G, i) => ['mkdir /ram/g' + i, 'cp /ram/g/theme.txt /ram/g' + i + '/theme.txt', 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g' + i + ' -k sword' + (G.free ? ',chalk' : '') + ' -S /ram/s.sc', 'look', 'drop the sword', 'drop the lit torch', ...(G.free ? ['drop the chalk'] : []), 'wait',
          'turn around', 'turn around', 'wait 1 minute', ...(G.free ? ['tell the bandit to fetch the chalk', 'tell the bandit to leave'] : []), ...Array(11).fill('wait 1 minute'), ...(G.leash ? ['turn around', 'wait 1 hour', 'wait 1 hour'] : []), 'quit', 'rm -r /ram/g' + i]), 'echo $status'] })) },
      start(m) {
        const self = this, a = m.acia, read = a.read;
        let typed = '', g = 0, mins = 0;
        self.walks = [];
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (/^dq0 /.test(typed)) { ++g; mins = 0; m.walkCur = null; }
              if (typed === 'wait 1 minute') ++mins;
              const G = WALK_GAMES[g - 1], w = self.walks[g - 1] || (self.walks[g - 1] = { g, tr: [] });
              if (G && G.leash && w.k !== undefined && m.dq0 && m.dq0.bank(0)) {   // (Short's: the character turned away, the bandit out of its sight)
                const h = m.dq0.bank(0), { L } = m.dq0.layout();
                if (typed === 'turn around' && mins) w.away = now32(h, L);
                if (typed === 'wait 1 hour' && w.awayVis === undefined) w.awayVis = walkVis(m, h, L, w.run);
              }
              if (G && m.dq0 && m.dq0.bank(0)) {
                if (typed === 'look') dq0SceneNow(m, (h, L, K, at, named) => {
                  const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit'), run = wayRun(m, h, L, WALK_N, true);
                  dq0Alone(m, h, L, K, at, k === undefined ? [] : [k]);
                  if (!run || k === undefined) return;
                  w.run = run;
                  w.den = h[at(k) + L.aDen];
                  PC_AT(...run[WALK_THING], ...run[WALK_THING - 1])(h, L);
                  DEN_AT(m, w.den, ...run[WALK_AT])(h, L, K, at);
                }, null, 'the character on a passage\'s square, a bandit three short of it, the others off', true);
                if (typed === 'drop the lit torch' && w.run) dq0SceneNow(m, PC_AT(...w.run[WALK_LIGHT], ...w.run[WALK_LIGHT - 1]), null, 'the character on the square before the sword', true);
                if (typed === 'drop the chalk' && w.run) dq0SceneNow(m, PC_AT(...w.run[WALK_CHALK], ...w.run[WALK_CHALK - 1]), null, 'the character on the square three past the sword', true);
                if (typed === 'wait' && w.run) dq0SceneNow(m, PC_AT(...w.run[0], ...w.run[1]), null, 'the character at the passage\'s end, in the dark', true);
                if (typed === 'wait 1 minute' && mins === 1 && w.run) dq0SceneNow(m, (h, L, K, at) => {
                  const k = denSlot(h, L, w.den), soon = 50 + now32(h, L);
                  if (k === undefined) return;
                  for (let i = 0; i < 4; i++) h[at(k) + L.aReady + i] = soon >>> (8 * i) & 255;
                  h[L.agear + k] &= ~1;           // (AG_ARMED: none to hand)
                  h[at(k) + L.aFace] = faceTo(w.run[WALK_AT], w.run[WALK_THING]);
                  w.vis = walkVis(m, h, L, w.run);
                  const R = w.run, dx = Math.sign(R[1][0] - R[0][0]), dy = Math.sign(R[1][1] - R[0][1]), lim = G.leash ? walkLeash('bandit') : 0;
                  if (G.leash && !lim) return;
                  const home = G.leash ? [R[WALK_AT][0] - lim * dx, R[WALK_AT][1] - lim * dy] : R[WALK_AT];   // (Short: its leash's edge where it stands)
                  walkHome(m, k, home);
                  if (G.leash) Object.assign(w, { lim, home });
                  Object.assign(w, { k, did: h[at(k) + L.aDid] | h[at(k) + L.aDid + 1] << 8, from: now32(h, L) });
                  if (G.free) w.seen = () => dq0SceneNow(m, (h, L, K, at) => {   // (Free: its look and its turn put off ten minutes, as the world first tells it it sees the sword)
                    const j = denSlot(h, L, w.den), far = 6000 + now32(h, L);
                    if (j === undefined) return;
                    const ram = dq0LaterRam(m), ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'));
                    ram[ad('aloot') + j] = h[L.now + 1] + 100 & 255;
                    for (let i = 0; i < 4; i++) h[at(j) + L.aReady + i] = far >>> (8 * i) & 255;
                    w.frozen = now32(h, L);
                  }, null, 'the bandit\'s look and its turn put off ten minutes, as it\'s told it sees the sword', false);
                  if (G.hid || G.put) w.seen = () => (dq0SceneNow(m, (h, L, K, at) => {   // (Stale: as the world first tells it it sees the sword)
                    if (G.hid) {
                      const per = Math.floor(0x2000 / L.itemSize);
                      for (let i = 1; i < L.nitems; i++) {
                        const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize;
                        if (b && b[o + L.iKind] === K.KI_SWORD && b[o + L.iWhere] === K.IW_SQUARE) { b[o + L.iFlags] |= 8; b[o + L.iHide] = 2; w.hid = true; }   // (I_HIDDEN)
                      }
                      return;
                    }
                    const p = w.run[WALK_THING + G.put], j = denSlot(h, L, w.den);
                    if (j === undefined || !BODY_AT(w.den, ...p)(h, L, K, at)) return;
                    w.put = p;
                    w.moved = now32(h, L);
                    if (Math.abs(G.put) > 4) for (let i = 0; i < 4; i++) h[at(j) + L.aReady + i] = h[L.now + i];   // (Beyond its sight: its next look at once, the world's)
                  }, null, G.hid ? 'the sword hidden as the bandit sets out for it' : 'the bandit put ' + Math.abs(G.put) + (G.put > 0 ? ' squares past the sword' : ' squares short of the sword'), false),
                  // (Off's take's look due, the minds' own part a scene after the world's, not before it as dq0SceneNow
                  // would have them: the body, the scene the clock's step reads, put in at once at the turn's end it was
                  // told in, its first scene's moment, never raced by the step; the mind's after it, before its next turn)
                  Math.abs(G.put) > 4 && w.put && dq0SceneNow(m, (h, L) => {
                    const j = denSlot(h, L, w.den), ram = dq0LaterRam(m), ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'));
                    if (j !== undefined) ram[ad('aloot') + j] = h[L.now + 1];
                  }, null, 'the bandit\'s take\'s look due at once, its mind\'s, after its body\'s put', false));
                  m.walkCur = w;
                  denTrack(m);
                }, null, 'the bandit free in five seconds, its weapon not to hand, facing the sword, its home ' + (G.leash ? 'its leash behind it' : 'where it stands'), true);
                if (G.free && typed === 'tell the bandit to fetch the chalk' && w.frozen) dq0SceneNow(m, (h, L, K, at) => {   // (Won over: influence's, allied and following)
                  const j = denSlot(h, L, w.den), R = dq0Rec(m);
                  if (j === undefined) return;
                  const ram = dq0LaterRam(m), ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'));
                  h[at(j) + L.aAttitude] = R.mem[R.at(w.den) + R.ATTITUDE] = K.AT_ALLIED;
                  ram[ad('aorder') + j] = K.OR_FOLLOW;
                  w.won = now32(h, L);
                }, null, 'the bandit won over: allied, following', true);
                if (G.free && typed === 'wait 1 minute' && mins === 2 && w.won) dq0SceneNow(m, (h, L, K, at) => {   // (Let go: put two past the sword, its look due)
                  const j = denSlot(h, L, w.den), p = w.run[WALK_FREE], soon = 50 + now32(h, L);
                  if (j === undefined) return;
                  const ram = dq0LaterRam(m), ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1')), u = q => ram[q] | ram[q + 1] << 8;
                  Object.assign(w, { relDig: h[L.digT + 2 * j] | h[L.digT + 2 * j + 1] << 8, relAf: [u(ad('afx') + 2 * j), u(ad('afy') + 2 * j)], relAtt: h[at(j) + L.aAttitude], relOrder: ram[ad('aorder') + j], relAlly: h[at(j) + L.aAttitude] === K.AT_ALLIED || ram[ad('aorder') + j] !== K.OR_NONE });
                  if (!BODY_AT(w.den, ...p)(h, L, K, at)) return;
                  h[at(j) + L.aFace] = faceTo(p, w.run[WALK_THING]);
                  ram[ad('aloot') + j] = h[L.now + 1];
                  for (let i = 0; i < 4; i++) h[at(j) + L.aReady + i] = soon >>> (8 * i) & 255;
                  Object.assign(w, { rel: now32(h, L), freed: p });
                }, null, 'the bandit, let go, put two squares past the sword, facing it, its look due, free in five seconds', true);
              }
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], T = dq0Turns(m);
        this.notes = [];
        WALK_GAMES.forEach((G, i) => {
          const w = this.walks[i] || {}, id = G.id + ': ', ts = walkTurns(T, i);
          if (!w.run) return f.push(id + 'the scene not set: no passage of ' + WALK_N + ' squares near, or no bandit');
          if (w.k === undefined) return f.push(id + 'the bandit not freed');
          if (!/^1+$/.test(w.vis.slice(WALK_SEEN[0], WALK_SEEN[1] + 1))) return f.push(id + 'the walk\'s squares (' + WALK_SEEN.join(' to ') + ') not all in the character\'s sight as the bandit\'s freed (T_VIS): ' + w.vis);
          if (!w.told) return f.push(id + 'the world never told the bandit it sees the sword (TW_SEEN): ' + JSON.stringify(w.tr.filter(e => e.dig !== undefined)));
          const last = ts.filter(t => /^wait/.test(t.line)).pop(), items = (last && last.after && last.after.items || []).filter(t => t.name === 'sword');
          const took = r => {                     // (r walkCheck's: after the take no step on, what it saw forgotten as it takes it)
            const t0 = r.beats.length ? r.beats[0].t : Infinity, on = w.tr.filter(e => e.pos && e.now > t0 && !(e.now >= w.away)).map(e => r.along(e.pos));   // (Short's: till it's out of sight)
            w.notes.push(id + 'its squares after the take: ' + (on.join(' ') || 'none'));
            if (on.length) f.push(id + 'walked on after it took up the sword (what it saw kept, a stale aim): its squares ' + JSON.stringify(on));
            if (!items.some(t => t.where === 'IW_DEN' && t.did === w.did)) f.push(id + 'the sword not the bandit\'s own after (IW_DEN): ' + JSON.stringify(items));
            if (items.some(t => t.where === 'IW_SQUARE')) f.push(id + 'a sword lying still: ' + JSON.stringify(items));
          };
          if (G.id === 'walk') {
            took(walkCheck(f, id, w, ts, { beat: 'WB_PICKS', what: 'took up the sword' }));
          } else if (G.leash) {                    // (Its leash's edge where it stood: the walk past it, unleashed)
            const ap = p => Math.max(Math.abs(p[0] - w.home[0]), Math.abs(p[1] - w.home[1]));
            this.notes.push(id + 'its home ' + w.home + ', its leash ' + w.lim + ' squares: square ' + WALK_AT + ' ' + ap(w.run[WALK_AT]) + ' from it, the sword ' + ap(w.run[WALK_THING]));
            if (ap(w.run[WALK_AT]) !== w.lim || ap(w.run[WALK_AT + 1]) <= w.lim) f.push(id + 'its leash not ending where it stood: ' + ap(w.run[WALK_AT]) + ' of ' + w.lim);
            const r = walkCheck(f, id, w, ts, { beat: 'WB_PICKS', what: 'took up the sword' });
            took(r);
            if (w.away === undefined || w.awayVis === undefined) f.push(id + 'the character not turned away after the take');
            else {                                 // (Leash's: back within its leash after, out of the character's sight)
              const t0 = r.beats.length ? r.beats[0].t : Infinity, at = w.tr.filter(e => e.pos && e.now <= t0).pop();
              const sq = at && r.along(at.pos);
              if (sq === undefined || w.awayVis[sq] !== '0') f.push(id + 'the bandit still in the character\'s sight once it turned away (T_VIS): ' + w.awayVis + ', the bandit on ' + sq);
              else leashBack(f, id, Object.assign({}, w, { start: at.pos, from: w.away }), w.lim);
            }
          } else if (G.free) {                     // (Let go after its errand: what it saw before never read from the errand's square)
            const sw = (line, order) => { const t = ts.find(x => x.line === line); if (!t || !dq0Rep(t, 'sway', { kind: 'SW_ORDER', order, result: 'SR_OK' }).length) f.push(id + 'not ' + line + ': ' + JSON.stringify(t && t.replies.filter(r => r.req === 'sway'))); };
            if (!w.frozen || !w.won) return f.push(id + 'the bandit not held, or not won over, as it was told it sees the sword');
            sw('tell the bandit to fetch the chalk', 'OR_FETCH');
            sw('tell the bandit to leave', 'OR_HOME');
            if (w.rel === undefined) return f.push(id + 'the bandit not put two past the sword once let go');
            const ck = w.run[WALK_CHALK], p = w.freed, hx = v => v.toString(16);
            this.notes.push(id + 'let go at ' + w.rel + ': its attitude ' + w.relAtt + ', its order ' + w.relOrder + ', its mind\'s square ' + w.relAf + ' (the chalk on ' + ck + '), its dig_t ' + hx(w.relDig));
            if (w.relAlly) f.push(id + 'still allied, or on an errand, as it was let go: ' + w.relAtt + ', ' + w.relOrder);
            if (w.relAf[0] !== ck[0] || w.relAf[1] !== ck[1]) f.push(id + 'its mind\'s square not its errand\'s (the chalk\'s) as it was let go: ' + w.relAf);
            if (w.relDig >> 8 === 0xFE) f.push(id + 'what it saw before its errand not forgotten as the errand was given (its dig_t ' + hx(w.relDig) + ' as it\'s let go, its offsets read from the errand\'s square)');
            const i0 = w.tr.findIndex(e => e.now >= w.rel && e.pos && e.pos[0] === p[0] && e.pos[1] === p[1]), tr = i0 < 0 ? [] : w.tr.slice(i0 + 1);
            const first = tr.find(e => e.dig !== undefined || e.pos);
            if (i0 < 0) return f.push(id + 'never on the square it was put on');
            if (!first || first.dig === undefined) f.push(id + 'a step before its first take once let go (an aim from its errand\'s square): ' + JSON.stringify(tr.slice(0, 6)));
            else if (first.afx !== p[0] || first.afy !== p[1]) f.push(id + 'its first take once let go not asked from where it stood (its mind\'s ' + [first.afx, first.afy] + ', it stood on ' + p + ')');
            w.notes = w.notes || [];
            took(walkCheck(f, id, Object.assign({}, w, { tr: w.tr.slice(i0) }), ts, { beat: 'WB_PICKS', what: 'took up the sword', dir: -1 }));   // (From its put: the clock stands still between lines at the turns pace)
          } else if (G.hid) {
            if (!w.hid) return f.push(id + 'the sword not hidden');
            walkCheck(f, id, w, ts, { beat: 'WB_PICKS', no: true });
          } else if (!w.put) return f.push(id + 'the bandit not put off the sword');
          else if (G.put > 0) {
            took(walkCheck(f, id, w, ts, { beat: 'WB_PICKS', what: 'took up the sword', from: w.moved, dir: -1 }));
          } else {                                 // (Beyond its sight: its next take asked from where it stood)
            const tr = w.tr.slice(w.told), ask = tr.find(e => e.dig !== undefined);   // (After the world told it it sees it)
            const at = ask && tr.filter(e => e.pos && e.now <= ask.now).pop();
            if (!ask) f.push(id + 'never asked again after it was put short of the sword: ' + JSON.stringify(tr));
            else {
              this.notes.push(id + 'asked again at ' + ask.now + ' from ' + [ask.afx, ask.afy] + ' (the sword on ' + w.run[WALK_THING] + '), told ' + ask.dig.toString(16));
              if (!at || ask.afx !== at.pos[0] || ask.afy !== at.pos[1]) f.push(id + 'its take not asked from where it stood (its mind\'s ' + [ask.afx, ask.afy] + ', it stood on ' + JSON.stringify(at && at.pos) + ')');
              if (ask.dig >> 8 === 0xFE) f.push(id + 'told it sees the sword from five squares off it: ' + ask.dig.toString(16));
              const t = w.run[WALK_THING], near = tr.filter(e => e.pos && e.now <= ask.now && Math.max(Math.abs(e.pos[0] - t[0]), Math.abs(e.pos[1] - t[1])) < 5);
              if (near.length) f.push(id + 'walked nearer the sword before it asked again (its stale aim followed): ' + JSON.stringify(near));
            }
          }
          this.notes.push(...(w.notes || []).map(n => n.startsWith(id) ? n : id + n));
        });
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0denmeat', near: ['denizens'], what: "Dingus Quest Zero's hungry beast's walk over to meat it sees ends beside it, and it eats there (aim's, 2026-12-11: OPEN.md's W10, bw's follow-up; the user's P2 and B9: \"A beast eats as folk do ... eaten where it lies\": dq0d.c's s_take_way, a hunter's TW_FOOD, the world's TW_SEEN its offsets from the square it asked from): seed 3's giant rats, the character given a body (dq0 -k), its meat three meals and fresh (its fuel and its death, the store's), on a straight passage of fourteen squares that goes on four past it (wayRun's), the body dropped on its tenth square, the lit torch on the square before it (its light reaching the rat's walk, in the character's sight: the turns pace moves one out of sight coarsely), a giant rat put three squares before them, twelve hours hungry (the ruleset's want, a scene's), its look for food due, facing them, its home there (its mind's: its leash's, no bar to the walk), the others sent off, the character in the dark at the passage's other end, turned about twice (its view of the passage fresh), waiting five minutes at a time: the rat walks to the square beside the body and eats a meal of it there (E_BEAT WB_EATS of the rat's; its meals two after), never further on (its squares as the world writes them, from its first step to its meal)",
      init: 't_rc', cycles: 6000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 3 -c /ram/c.hm -T -k body', 'look', 'drop the body', 'drop the lit torch', 'wait',
        'turn around', 'turn around', ...Array(6).fill('wait 5 minutes'), 'quit', 'echo $status'] })) },
      start(m) {
        const a = m.acia, read = a.read, w = this.walk = { tr: [] };
        let typed = '', n = 0;
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (typed === 'wait 5 minutes') ++n;
              if (m.dq0 && m.dq0.bank(0)) {
                if (typed === 'look') dq0SceneNow(m, (h, L, K, at, named) => {
                  const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'giant rat'), run = wayRun(m, h, L, WALK_N, true);
                  dq0Alone(m, h, L, K, at, k === undefined ? [] : [k]);
                  if (!run || k === undefined) return;
                  w.run = run;
                  w.den = h[at(k) + L.aDen];
                  PC_AT(...run[WALK_THING], ...run[WALK_THING - 1])(h, L);
                  DEN_AT(m, w.den, ...run[WALK_AT])(h, L, K, at);
                }, null, 'the character on a passage\'s square, a giant rat three short of it, the others off', true);
                if (typed === 'drop the lit torch' && w.run) dq0SceneNow(m, PC_AT(...w.run[WALK_LIGHT], ...w.run[WALK_LIGHT - 1]), null, 'the character on the square before the body', true);
                if (typed === 'wait' && w.run) dq0SceneNow(m, (h, L, K) => {   // (The body's meat three meals, dead now: fresh)
                  PC_AT(...w.run[0], ...w.run[1])(h, L);
                  const per = Math.floor(0x2000 / L.itemSize), u = h[L.now + 2] | h[L.now + 3] << 8;
                  for (let i = 1; i < L.nitems; i++) {
                    const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize;
                    if (b && b[o + L.iKind] === K.KI_BODY && b[o + L.iWhere] === K.IW_SQUARE) {
                      b[o + L.iFuel] = 3; b[o + L.iFuel + 1] = 0; b[o + L.iSize] = u & 255; b[o + L.iThick] = u >> 8;
                      w.body = i;
                    }
                  }
                }, null, 'the character at the passage\'s end, in the dark; the body\'s meat three meals, fresh', true);
                if (typed === 'wait 5 minutes' && n === 1 && w.run) dq0SceneNow(m, (h, L, K, at, named, sc) => {
                  const k = denSlot(h, L, w.den), soon = 50 + now32(h, L);
                  if (k === undefined) return;
                  for (let i = 0; i < 4; i++) h[at(k) + L.aReady + i] = soon >>> (8 * i) & 255;
                  h[at(k) + L.aFace] = faceTo(w.run[WALK_AT], w.run[WALK_THING]);
                  sc.want(k, { h: 720, t: 0 });
                  w.vis = walkVis(m, h, L, w.run);
                  const ram = dq0LaterRam(m), ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'));
                  ram[ad('aloot') + k] = h[L.now + 1];   // (Its look for food due: not an hour hence, a beast fed's)
                  walkHome(m, k, w.run[WALK_AT]);
                  Object.assign(w, { k, from: now32(h, L) });
                  m.walkCur = w;
                  denTrack(m);
                }, null, 'the giant rat free in five seconds, twelve hours hungry, facing the body, its home where it stands', true);
              }
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], w = this.walk, T = dq0Turns(m);
        if (!w.run) return ['the scene not set: no passage of ' + WALK_N + ' squares near, or no giant rat'];
        if (!w.body) return ['no body lying on the passage'];
        if (w.k === undefined) return ['the giant rat not freed'];
        if (!/^1+$/.test(w.vis.slice(WALK_AT, WALK_THING + 1))) return ['the walk\'s squares (' + WALK_AT + ' to ' + WALK_THING + ') not all in the character\'s sight as the giant rat\'s freed (T_VIS): ' + w.vis];
        if (!w.told) return ['the world never told the giant rat it sees the body (TW_SEEN): ' + JSON.stringify(w.tr.filter(e => e.dig !== undefined))];
        walkCheck(f, '', w, T, { beat: 'WB_EATS', what: 'ate of the body' });
        this.notes = w.notes;
        const last = T.filter(t => /^wait/.test(t.line)).pop(), body = (last && last.after && last.after.items || []).find(t => t.n === w.body);
        if (!body || body.fuel !== 2 || body.where !== 'IW_SQUARE') f.push('the body not a meal less, lying where it lay: ' + JSON.stringify(body));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0denleash', near: ['denizens'], what: "Dingus Quest Zero's denizen left past its leash makes its way back (leash's, 2026-12-14: OPEN.md's W11, decided by WORLD-MODEL.md's P1: \"a creature away from its haunt makes its way back; the leash bounds how far it goes out, never whether it can come home\": a step that takes it no further from home than it stands always within its leash, a step further from home past it refused; dq0d.c's leash, every walk's test by it): a straight passage (wayRun's: no way round a body on it), the character in the dark at its end, a denizen put on it with its home (its mind's) on the passage's line, past its leash, the others sent off, each fed.  Seed 3's giant rats on fourteen squares (the stand-in's; a rat's idle leash its range, kinds.txt's ten squares): one on its eighth square, its home six squares beyond its far end (twelve squares off: two past its leash), the lit torch on its eleventh (the rat in the character's sight), the character searching six times, a minute at a time (not resting: an idler in its sight wanders): it wanders back within its leash, never a step further from home while past it; one on its fourth square, its home two squares behind the character, put to flight (the minds' fled, twelve of its turns: away from the character, past its leash): its flight over, it comes back within its leash; one as the first, won over (allied, following) and let go (\"tell the rat to leave\": friendly, no errand): it makes its way back within its leash; one as the first, the torch doused (the rat out of the character's sight: the turns pace's coarse moves): it comes back within its leash, a few squares at a time.  Seed 2's garrison (dq0daily's theme) on nine squares, the game at 18 o'clock (the scene's hour): a soldier whose day then is its bed (its number's: a watch-keeper's third, asleep from 18 o'clock till about 20; its bed its home), on the passage's fifth square, its home 38 squares beyond its far end (42 squares off: two past its day's leash, twice its range and eight squares, kinds.txt's), its day asked again, the character ten squares or more behind it in the dark (out of its senses), waiting half an hour at a time, four times: it walks toward its bed, back within its leash, and sleeps as near as it gets (its way on shut), never asleep past its leash.  Today none of them comes back: every step from where it stands past its leash refused (asleep where it stands, the soldier, no way nearer within its leash)",
      init: 't_rc', cycles: 6000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['echo hour 128 >> /ram/s.sc', 'echo hour 18 > /ram/d.sc', 'mkdir /ram/s2',
        "echo 'faction | Guard | manarms | 0-0 | 12 | captain | 0 | u | -' > /ram/s2/theme.txt",
        ...LEASH_GAMES.flatMap((G, i) => ['mkdir /ram/l' + i, ...(G.day ? ['cp /ram/s2/theme.txt /ram/l' + i + '/theme.txt'] : []),
          'dq0 -p t -s ' + G.seed + ' -c /ram/c.hm -T -d /ram/l' + i + (G.day ? ' -S /ram/d.sc' : ' -S /ram/s.sc'), 'look', G.lit ? 'drop the lit torch' : 'douse the torch', 'wait',
          'turn around', 'turn around', ...(G.ally ? ['tell the rat to leave'] : []), ...Array(G.day ? 4 : 6).fill(G.day ? 'wait 30 minutes' : 'search'), 'quit', 'rm -r /ram/l' + i]), 'echo $status'] })) },
      start(m) {
        const self = this, a = m.acia, read = a.read;
        let typed = '', g = 0, n = 0;
        self.games = [];
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (/^dq0 /.test(typed)) { ++g; n = 0; m.walkCur = null; }
              const G = LEASH_GAMES[g - 1], w = self.games[g - 1] || (self.games[g - 1] = { g, tr: [] });
              if (G && m.dq0 && m.dq0.bank(0)) {
                if (typed === 'look') dq0SceneNow(m, (h, L, K, at, named) => {
                  const R = dq0Rec(m), id = j => { const q = R.at(h[at(j) + L.aDen]); return R.mem[q + R.ID] | R.mem[q + R.ID + 1] << 8; };
                  const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === G.kind && (!G.day || id(j) % 3 === 0)), run = wayRun(m, h, L, G.n || LEASH_N, true);
                  dq0Alone(m, h, L, K, at, k === undefined ? [] : [k]);
                  if (!run || k === undefined) return;
                  w.den = h[at(k) + L.aDen];
                  if (G.day && !(w.pc = leashAway(m, h, L, run[G.at], Math.sign(run[1][0] - run[0][0]), Math.sign(run[1][1] - run[0][1])))) return;
                  if (G.lit) PC_AT(...run[LEASH_LIGHT], ...run[LEASH_LIGHT - 1])(h, L);
                  else PC_AT(...(w.pc || run[0]), ...run[1])(h, L);
                  DEN_AT(m, w.den, ...run[G.at])(h, L, K, at);
                  w.run = run;
                }, null, 'the character on a passage\'s square, a ' + G.kind + ' on it, the others off', true);
                if (typed === 'wait' && w.run) dq0SceneNow(m, PC_AT(...(w.pc || w.run[0]), ...w.run[1]), null, 'the character at the passage\'s end, in the dark' + (w.pc ? ', or out of the soldier\'s senses' : ''), true);
                if (['search', 'wait 30 minutes', 'tell the rat to leave'].includes(typed) && !n++ && w.run) dq0SceneNow(m, (h, L, K, at, named, sc) => {
                  const k = denSlot(h, L, w.den), soon = 50 + now32(h, L), P = w.run, dx = Math.sign(P[1][0] - P[0][0]), dy = Math.sign(P[1][1] - P[0][1]);
                  if (k === undefined) return;
                  const e = P[G.home < 0 ? 0 : P.length - 1], home = [e[0] + G.home * dx, e[1] + G.home * dy];
                  const ram = dq0LaterRam(m), ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'));
                  for (let i = 0; i < 4; i++) h[at(k) + L.aReady + i] = soon >>> (8 * i) & 255;
                  h[at(k) + L.aFace] = faceTo(P[G.at], home);
                  walkHome(m, k, home);
                  if (!G.day) sc.want(k, { h: 0, t: 0 });   // (Fed: no hunter's range)
                  if (G.fled) ram[ad('fled') + k] = G.fled;
                  if (G.ally) {                         // (Won over: influence's, allied and following)
                    const R = dq0Rec(m);
                    h[at(k) + L.aAttitude] = R.mem[R.at(w.den) + R.ATTITUDE] = K.AT_ALLIED;
                    ram[ad('aorder') + k] = K.OR_FOLLOW;
                  }
                  if (G.day) { const d = now32(h, L) >>> 8; ram[ad('aday') + 2 * k] = d & 255; ram[ad('aday') + 2 * k + 1] = d >> 8 & 255; }   // (Its day asked again: its bed its home)
                  Object.assign(w, { k, home, start: P[G.at], did: h[at(k) + L.aDid] | h[at(k) + L.aDid + 1] << 8, from: now32(h, L), vis: walkVis(m, h, L, P) });
                  m.walkCur = w;
                  denTrack(m);
                }, null, 'the ' + G.kind + ' free in five seconds, its home past its leash' + (G.fled ? ', put to flight' : G.ally ? ', won over' : G.day ? ', its day asked again' : ''), true);
              }
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], T = dq0Turns(m);
        this.notes = [];
        LEASH_GAMES.forEach((G, i) => {
          const w = this.games[i] || {}, id = G.id + ': ', ts = walkTurns(T, i);
          if (!w.run) return f.push(id + 'the scene not set: no passage of ' + (G.n || LEASH_N) + ' squares near, or no ' + G.kind);
          if (w.k === undefined) return f.push(id + 'the ' + G.kind + ' not freed');
          if ((w.vis[G.fled ? w.run.length - 1 : G.at] === '1') !== !!G.lit) return f.push(id + (G.fled ? 'the passage\'s far end' : 'the ' + G.kind) + (G.lit ? ' not' : '') + ' in the character\'s sight as it\'s freed (T_VIS): ' + w.vis);   // (A flight's: where it flees to)
          const lim = G.day ? walkLeash(G.kind) : (walkLeash(G.kind) - 8) / 2;   // (Its day's walk's; else idle, its range)
          if (G.ally) {
            const t = ts.find(x => x.line === 'tell the rat to leave');
            if (!t || !dq0Rep(t, 'sway', { kind: 'SW_ORDER', order: 'OR_HOME', result: 'SR_OK' }).length) f.push(id + 'not let go: ' + JSON.stringify(t && t.replies.filter(r => r.req === 'sway')));
          }
          leashBack(f, id, w, lim, G.fled);
          if (G.day) {                            // (Its bed: never asleep past its leash, as it would be where it stood)
            const ap = p => Math.max(Math.abs(p[0] - w.home[0]), Math.abs(p[1] - w.home[1]));
            const me = ts.filter(t => t.line === 'wait 30 minutes').map(t => t.after && t.after.actors.find(x => x.state && x.did === w.did)).filter(Boolean);
            w.notes.push(id + 'its doings ' + me.map(x => x.doing + ' ' + ap([x.x, x.y])).join(', '));
            if (!me.length) f.push(id + 'the soldier not about the character as it waits');
            if (me.some(x => x.doing === 'DO_SLEEP' && ap([x.x, x.y]) > lim)) f.push(id + 'asleep past its leash (' + lim + ' squares of home): ' + me.map(x => x.doing + ' ' + ap([x.x, x.y])).join(', '));
            if (!me.some(x => x.doing === 'DO_SLEEP' || x.doing === 'DO_ROAM')) f.push(id + 'not on its way to its bed nor asleep: ' + me.map(x => x.doing).join(', '));
          }
          this.notes.push(...(w.notes || []));
        });
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0digleash', outfit: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's tunneller past its leash digs only nearer home (leash's, 2026-12-14: OPEN.md's W11, decided by WORLD-MODEL.md's P1: \"the leash bounds how far it goes out, never whether it can come home\": dq0d.c's dig_way by its leash, a fight's reach of home, twice its range and eight squares (kinds.txt's: 68 squares a dwarf miner's), past it no square further from home than it stands): dq0tunnel's scene (a hand-written theme's dwarf miners, seed 1; the character in their guardroom, the portcullis it came in by let down behind it; one of them put in the passage beyond it, hostile, drawn on to where it last sensed the character, its tries at the portcullis given up), twice, its home (its mind's) on the line through the door, three squares past its leash: behind the character (the way round the door dug nearer home): it digs its way round (E_DEN's DIG.THROUGH, the square dug a square nearer home than where it stood, still past its leash; today none: every square to dig past its leash), never a step further from home while past it (its walk and its digging, till the character waits after); behind the dwarf (the way round further from home): no dig begun, never a step further from home",
      init: 't_rc', cycles: 4000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Diggers | khuzmin | 0-0 | 96 | - | 0 | w | -' > /ram/g/theme.txt",
        ...DIG_LEASH.flatMap((G, i) => ['mkdir /ram/g' + i, 'cp /ram/g/theme.txt /ram/g' + i + '/theme.txt', 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g' + i + ' -S /ram/s.sc -R 4',
          'open the door', 'go through it', 'turn around', 'close the door ahead', 'wait', 'wait 2 hours', 'wait', 'quit', 'rm -r /ram/g' + i]), 'echo $status'] })) },
      start(m) {
        dq0OnWords(m, DIG_LEASH.map((G, i) => ({ g: i + 1, line: 'wait 2 hours', n: 1, words: 'A fresh tunnel opens', text: 'stop\r' })));
        const self = this, others = (h, L) => { for (let k = 0; k < L.nactors; k++) if (h[L.actor + k * L.actorSize + L.aName] && (!m.walkCur || k !== m.walkCur.k)) h[L.actor + k * L.actorSize + L.aAttitude] = 3; };
        dq0Scene(m, DIG_LEASH.flatMap((G, i) => ['wait 2 hours', 'stop'].map(line => ({ g: i + 1, line, n: 1, call: others }))));   // (The other miners let be)
        const a = m.acia, read = a.read;
        let typed = '', g = 0, done = false;
        self.games = [];
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (/^dq0 /.test(typed)) { ++g; done = false; m.walkCur = null; }
              const G = DIG_LEASH[g - 1], w = self.games[g - 1] || (self.games[g - 1] = { g, tr: [] });
              if (G && typed === 'wait' && done && w.k !== undefined && w.to === undefined && m.dq0 && m.dq0.bank(0)) { const h = m.dq0.bank(0), { L } = m.dq0.layout(); w.to = now32(h, L); }   // (Its walk and its dig till then: a fight after, its own leash's)
              if (G && typed === 'wait' && !done && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L, K, at, named) => {   // (dq0tunnel's scene: one dwarf miner beyond the shut door ahead, hostile, drawn on; its home past its leash)
                const u16 = o => h[o] | h[o + 1] << 8, w16 = (o, v) => { h[o] = v & 255; h[o + 1] = v >> 8 & 255; };
                const px = u16(L.pcX), py = u16(L.pcY), sn = h[L.pcSn], S = stratumRec(m, sn), ch = liveChunks(m, sn);
                const tile = (x, y) => { const b = S && ch[((x - S.x0) >> 5) + ',' + ((y - S.y0) >> 5)]; return b ? b[443 + ((y - S.y0) & 31) * 32 + ((x - S.x0) & 31)] & 15 : -1; };
                const f = h[L.pcFace], dx = [0, 1, 1, 1, 0, -1, -1, -1][f], dy = [-1, -1, 0, 1, 1, 1, 0, -1][f];
                const k = [...Array(L.nactors).keys()].find(j => named(j) === 'dwarf miner'), lim = walkLeash('dwarf miner');
                done = true;
                if (k === undefined || !ch || tile(px + dx, py + dy) !== 3 || ![1, 4].includes(tile(px + 2 * dx, py + 2 * dy))) return;
                const x = px + 2 * dx, y = py + 2 * dy, o = at(k), home = G.near ? [px - (lim + 1) * dx, py - (lim + 1) * dy] : [x + (lim + 3) * dx, y + (lim + 3) * dy];
                w16(o + L.aX, x); w16(o + L.aY, y); h[o + L.aSn] = sn; h[o + L.aAttitude] = K.AT_HOSTILE; h[o + L.aDoing] = 0;
                const R = dq0Rec(m), q = R.at(h[o + L.aDen]);
                R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8; R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8; R.mem[q + R.SN] = sn; R.mem[q + R.ATTITUDE] = K.AT_HOSTILE;
                const ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1')), ram = dq0LaterRam(m);
                ram[ad('drawn') + k] = 8;
                ram[ad('atry') + k] = ((f >> 1) + 2 & 3) | 3 << 2;   // (Its tries at the portcullis given up already: dq0tunnel's)
                ram[ad('lsx') + 2 * k] = px & 255; ram[ad('lsx') + 2 * k + 1] = px >> 8;
                ram[ad('lsy') + 2 * k] = py & 255; ram[ad('lsy') + 2 * k + 1] = py >> 8;
                walkHome(m, k, home);
                h[L.denSeq] = h[L.denSeq] + 1 & 255;
                Object.assign(w, { k, home, lim, start: [x, y], from: now32(h, L), pc: [px, py] });
                m.walkCur = w;
                denTrack(m);
              }, null, 'the dwarf beyond the door, its home three squares past its leash ' + (G.near ? 'behind the character' : 'behind it'), true);
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], { K } = m.dq0.layout(), DIG = dq0Den(K, 'DIG.BEGUN'), DUG = dq0Den(K, 'DIG.THROUGH');
        this.notes = [];
        DIG_LEASH.forEach((G, i) => {
          const w = this.games[i] || {}, id = G.id + ': ', ts = walkTurns(T, i);
          if (w.k === undefined) return f.push(id + 'the scene not set: no dwarf miner near, or no portcullis ahead with a floor beyond it');
          const ap = p => Math.max(Math.abs(p[0] - w.home[0]), Math.abs(p[1] - w.home[1])), d0 = ap(w.start);
          const dens = ts.flatMap(t => t.dens).filter(e => e.who === w.k + 1), digs = dens.filter(e => dq0Act(K, e) === DIG), dug = dens.filter(e => dq0Act(K, e) === DUG).map(e => [e.w1, e.w2]);
          const ds = leashDs(w);                // (Its squares from its start, its dig's spells, till the character waits after)
          this.notes.push(id + 'its home ' + w.home + ', its leash ' + w.lim + ': its distances from home ' + ds.join(' ') + '; dug through ' + dug.map(p => p + ' (' + ap(p) + ')').join(', ') + '; spells begun ' + digs.length);
          if (d0 <= w.lim) return f.push(id + 'not past its leash as it was put: ' + d0 + ' of ' + w.lim);
          if (ds.some((d, j) => j && ds[j - 1] > w.lim && d > ds[j - 1])) f.push(id + 'a step further from home while past its leash: ' + ds.join(' '));
          if (dug.some(p => ap(p) >= d0)) f.push(id + 'a square dug no nearer home than it stood (' + d0 + '): ' + dug.map(p => p + ' (' + ap(p) + ')').join(', '));
          if (G.near && !dug.length) f.push(id + 'no way dug round the door, nearer home (E_DEN DIG.THROUGH): its distances ' + ds.join(' ') + ', spells begun ' + digs.length);
          if (!G.near && digs.length) f.push(id + 'a dig all the same, further from home: ' + digs.length + ' spells begun');
        });
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0denbend', near: ['denizens'], what: "Dingus Quest Zero's denizen past its leash comes home round a bend (leash's round 2, 2026-12-14: WORLD-MODEL.md's P1, \"the leash bounds how far it goes out, never whether it can come home\"; coming home is never refused: one past its leash with nothing else to do walks home by its way (dq0d.c's part idle), the way followed wherever it goes, out round a bend too (apart.s's wayleash, s_way's), and past its leash nothing else takes it further out): seed 3's giant rats (the stand-in's; a rat's idle leash its range, kinds.txt's ten squares), the others sent off at each wait, one put on a square twelve squares from a home square (its mind's) where every way in goes further out first (every walk from it whose steps are no further from home than where it stands staying past ten squares of home, the eight ways over every square not rock, wall or window), its way home 40 steps at most within the ways' field (the four ways over floor and passage, level, none shorter through a door or steps), fed, its day as it comes, the character in the dark ten squares or more from its way (out of its senses), waiting a quarter of an hour at a time, four times: it comes back within its leash, each step further from home as the crow flies a step nearer home by its way (the scene's way, its steps from home).  Today it never comes within its leash: every walk from where it stands that keeps no further from home stays past it, so it shuffles about its ring",
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['echo hour 128 >> /ram/s.sc', 'mkdir /ram/b', 'dq0 -p t -s 3 -c /ram/c.hm -T -d /ram/b -S /ram/s.sc', 'look', 'douse the torch', 'wait',
        ...Array(4).fill('wait 15 minutes'), 'quit', 'echo $status'] })) },
      start(m) {
        const w = this.walk = { tr: [] }, lim = (walkLeash('giant rat') - 8) / 2;
        dq0Scene(m, [{ g: 1, line: 'look', n: 1, call: (h, L, K, at, named) => {   // (The rat on the bend, the others off, the character out of its senses)
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'giant rat');
          if (k === undefined) return;
          dq0Alone(m, h, L, K, at, [k]);
          const B = bendWay(m, h, L, lim);
          if (!B) return;
          Object.assign(w, B, { den: h[at(k) + L.aDen], lim });
          PC_AT(...B.pc, ...B.p)(h, L);
          DEN_AT(m, w.den, ...B.p)(h, L, K, at);
        } }, ...[1, 2, 3, 4].map(n => ({ g: 1, line: 'wait 15 minutes', n, call: (h, L, K, at, named, sc) => {
          const k = denSlot(h, L, w.den);
          if (k === undefined || !w.p) return;
          dq0Alone(m, h, L, K, at, [k]);                // (The others off again: free after five minutes)
          if (n > 1) return;
          const soon = 50 + now32(h, L);                // (Free in five seconds, its home past its leash, fed)
          for (let i = 0; i < 4; i++) h[at(k) + L.aReady + i] = soon >>> (8 * i) & 255;
          walkHome(m, k, w.home);
          sc.want(k, { h: 0, t: 0 });
          Object.assign(w, { k, start: w.p, from: now32(h, L) });
          m.walkCur = w;
          denTrack(m);
        } }))]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], w = this.walk || {};
        this.notes = [];
        if (!w.p) return ['the scene not set: no giant rat, or no bend near the character for it'];
        if (w.k === undefined) return ['the rat not freed'];
        const ap = p => Math.max(Math.abs(p[0] - w.home[0]), Math.abs(p[1] - w.home[1])), wd = p => w.ds.has(p.join(',')) ? w.ds.get(p.join(',')) : Infinity;
        const tr = w.tr.filter(e => e.pos && e.now >= w.from), j0 = tr.findIndex(e => e.pos[0] === w.start[0] && e.pos[1] === w.start[1]), ps = [w.start, ...tr.slice(j0 + 1).map(e => e.pos)];
        const out1 = ps.map((p, j) => j && ap(ps[j - 1]) > w.lim && ap(p) > ap(ps[j - 1]) ? j : 0).filter(Boolean);
        this.notes.push('its home ' + w.home + ', its leash ' + w.lim + ', put on ' + w.p + ' (' + ap(w.p) + ' from home, ' + wd(w.p) + ' steps by its way: ' + w.way.map(ap).join(' ') + '), the doors on its way opened ' + (w.opened.join(' ') || 'none') + ', the character on ' + w.pc,
          'its distances from home ' + ps.map(ap).join(' '), 'its steps from home by its way ' + ps.map(p => wd(p) === Infinity ? '-' : wd(p)).join(' '));
        if (!ps.some(p => ap(p) <= w.lim)) f.push('never back within its leash (' + w.lim + ' squares of home): ' + ps.map(ap).join(' '));
        out1.filter(j => !(wd(ps[j]) < wd(ps[j - 1]))).forEach(j => f.push('a step further from home past its leash, not nearer home by its way: ' + ps[j - 1] + ' to ' + ps[j] + ' (' + ap(ps[j - 1]) + ' to ' + ap(ps[j]) + ', by its way ' + wd(ps[j - 1]) + ' to ' + wd(ps[j]) + ')'));
        if (ps.some(p => ap(p) <= w.lim) && !out1.length) f.push('back within its leash with no step further out: the scene not a bend');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0lairroom', near: ['denizens'], what: "Dingus Quest Zero's lair keeper keeps to its lair's room (leash's round 2, 2026-12-14: by WORLD-MODEL.md's P1, a lair keeper's haunt its lair; a lair keeper's (kinds.txt's l) idle reach its lair's room, its record's (s_place's, the minds' ahr), its leash's measure as it idles (apart.s's fromhome: a square out of the room past it); out of it, it walks home by its way, part idle's): dq0tunnel's dwarf miners (a hand-written theme's, seed 1), the guardroom's lair (its room ten squares by three about its home), the others sent off at each search, a dwarf of it fed, its day put off (its idle choice alone), the character in the dark eleven squares or more from the room (out of its hearing), searching ten times, a minute at a time (not resting: while the character rests its coarse moves come ten or twenty minutes apart).  Far: put on the room's square furthest from home: it goes about the room (its coarse moves: four squares of it or more), never out of it, and isn't drawn to the room's heart (further than two squares from home again after it first comes within them).  Out: put on the first square out of the room six or more steps from home: it comes back into the room, and keeps to it after.  Today the first never moves (every square past its two squares of home) and the second stands",
      init: 't_rc', cycles: 4000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['echo hour 128 >> /ram/s.sc', 'mkdir /ram/g', "echo 'faction | Diggers | khuzmin | 0-0 | 96 | - | 0 | w | -' > /ram/g/theme.txt",
        ...LAIR_ROOM.flatMap((G, i) => ['mkdir /ram/g' + i, 'cp /ram/g/theme.txt /ram/g' + i + '/theme.txt', 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g' + i + ' -S /ram/s.sc', 'look', 'douse the torch', 'wait',
          ...Array(LAIR_N).fill('search'), 'quit', 'rm -r /ram/g' + i]), 'echo $status'] })) },
      start(m) {
        const self = this, ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'));
        self.games = LAIR_ROOM.map((G, i) => ({ g: i + 1, tr: [] }));
        dq0Scene(m, LAIR_ROOM.flatMap((G, i) => {
          const w = self.games[i];
          return [{ g: i + 1, line: 'look', n: 1, call: (h, L, K, at, named) => {   // (A dwarf of the guardroom put, the others off, the character out of its hearing)
            const ram = dq0LaterRam(m), u16 = (b, o) => b[o] | b[o + 1] << 8, home = k => [u16(ram, ad('ahx') + 2 * k), u16(ram, ad('ahy') + 2 * k)];
            const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'dwarf miner' && (lairRoom(m, h[L.pcSn], home(j)) || [])[2] === LAIR_W);
            if (k === undefined) return;
            dq0Alone(m, h, L, K, at, [k]);
            const H = home(k), R = lairRoom(m, h[L.pcSn], H), F = lairOut(m, h, L, H, R, G.out);
            if (!F) return;
            Object.assign(w, { den: h[at(k) + L.aDen], home: H, room: R, start: G.out ? F.out : [R[0], R[1]], steps: F.steps, pc: F.pc });
            PC_AT(...F.pc, ...H)(h, L);
            DEN_AT(m, w.den, ...w.start)(h, L, K, at);
          } }, ...[...Array(LAIR_N).keys()].map(j => ({ g: i + 1, line: 'search', n: j + 1, call: (h, L, K, at, named, sc) => {
            const k = denSlot(h, L, w.den);
            if (k === undefined || !w.start) return;
            dq0Alone(m, h, L, K, at, [k]);              // (The others off again: free after five minutes)
            if (j) return;
            const ram = dq0LaterRam(m), soon = 50 + now32(h, L), d = (now32(h, L) >>> 8) + 1000;
            for (let b = 0; b < 4; b++) h[at(k) + L.aReady + b] = soon >>> (8 * b) & 255;
            ram[ad('aday') + 2 * k] = d & 255; ram[ad('aday') + 2 * k + 1] = d >> 8 & 255; ram[ad('aact') + k] = 0;   // (Its day put off: its idle choice alone)
            sc.want(k, { h: 0, t: 0 });
            Object.assign(w, { k, from: now32(h, L) });
            m.walkCur = w;
            denTrack(m);
          } }))];
        }));
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [];
        this.notes = [];
        LAIR_ROOM.forEach((G, i) => {
          const w = this.games[i] || {}, id = G.id + ': ';
          if (!w.start) return f.push(id + 'the scene not set: no dwarf of the guardroom (its room ' + LAIR_W + ' squares across), or no square ' + (G.out ? 'out of it, or none ' : '') + 'for the character');
          if (w.k === undefined) return f.push(id + 'the dwarf not freed');
          const ap = p => Math.max(Math.abs(p[0] - w.home[0]), Math.abs(p[1] - w.home[1])), R = w.room;
          const tr = w.tr.filter(e => e.pos && e.now >= w.from), j0 = tr.findIndex(e => e.pos[0] === w.start[0] && e.pos[1] === w.start[1]), ps = [w.start, ...tr.slice(j0 + 1).map(e => e.pos)];
          const ins = ps.map(p => inRoom(R, p) ? 1 : 0).join('');
          this.notes.push(id + 'its home ' + w.home + ', its room ' + R[2] + ' by ' + R[3] + ' from ' + R[0] + ',' + R[1] + ', put on ' + w.start + (G.out ? ' (' + w.steps + ' steps from home)' : '') + ', the character on ' + w.pc,
            id + 'its distances from home ' + ps.map(ap).join(' '), id + 'in its room ' + ins);
          if (G.out) {
            const j = ins.indexOf('1');
            if (j < 0) f.push(id + 'never back in its room: ' + ins);
            else if (ins.slice(j).includes('0')) f.push(id + 'out of its room again after it came back in: ' + ins);
            return;
          }
          if (ins.includes('0')) f.push(id + 'out of its room: ' + ins);
          if (new Set(ps.map(p => p.join(','))).size < 4) f.push(id + 'not about its room (four squares of it or more): ' + ps.map(ap).join(' '));
          const j2 = ps.findIndex(p => ap(p) <= 2);
          if (j2 >= 0 && ps.slice(j2).every(p => ap(p) <= 2)) f.push(id + 'drawn to its room\'s heart (within two squares of home from ' + ps[j2] + ' on): ' + ps.map(ap).join(' '));
        });
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0denallyhunt', near: ['denizens'], what: "Dingus Quest Zero's beast won over hunts no more, its errand's square its own (aim's second round, 2026-12-11: allies don't hunt, s_hungry's AM_HUNTS, a decision's own, never an ally's; a hunter's take, s_take_way's, keeps the square it asks from in afx and afy, an ally's errand square): dq0fetch's game (seed 21, a giant rat befriended, won over and named Grub), the character given a body too (dq0 -k), the rations and the body put down together, the character three squares off and turned round; Grub twelve hours hungry (the ruleset's want, a scene's: a beast with prey, hungry, hunts if it's no ally), its look for things due, its turn put off a minute (its next the order's rouse), the body fresh (three meals), told to fetch the rations: it walks to them, its mind's errand square (afx and afy) theirs on every square it comes to, picks them up (E_TASK TE_FETCHED FT_TOOK) and hands them over (FT_GAVE), as dq0fetch's Grub does; no hunter's take asked of it (no dig_t TW_SEEN nor TW_ATE of its), the body not eaten (three meals after)",
      init: 't_rc', cycles: 1600e6,
      machine: { input: dq0Typed(dq0Game({ char: 'hmchar -q -s 5 -u feudal -c hunter -o /ram/a.hm', lines: ['echo ml ani 90 >> /ram/a.hm', 'dq0 -p t -s 21 -c /ram/a.hm -T -k body',
        'befriend the rat', 'befriend the rat', 'name the rat grub', 'drop 2 rations', 'drop the body', 'move east 3 squares', 'turn around', 'tell grub to fetch the rations', 'wait', 'wait',
        'inventory', 'quit', 'echo $status'] })) },
      start(m) {
        const w = this.walk = { tr: [], af: true };
        dq0Scene(m, [{ g: 1, line: 'befriend the rat', n: 1, rig: RAT_WON }, { g: 1, line: 'befriend the rat', n: 2, call: COAXED(m) },
          { g: 1, line: 'tell grub to fetch the rations', n: 1, call: (h, L, K, at, named, sc) => {   // (Hungry, its look due, the body fresh)
            const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && h[at(j) + L.aAttitude] === K.AT_ALLIED && named(j).toLowerCase() === 'grub');
            if (k === undefined) return;
            const per = Math.floor(0x2000 / L.itemSize), u = h[L.now + 2] | h[L.now + 3] << 8, far = 600 + now32(h, L), u16 = (b, o) => b[o] | b[o + 1] << 8;
            for (let i = 1; i < L.nitems; i++) {
              const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize;
              if (!b || b[o + L.iWhere] !== K.IW_SQUARE) continue;
              if (b[o + L.iKind] === K.KI_BODY) { b[o + L.iFuel] = 3; b[o + L.iFuel + 1] = 0; b[o + L.iSize] = u & 255; b[o + L.iThick] = u >> 8; w.body = i; }
              if (b[o + L.iKind] === K.KI_RATIONS) w.at0 = [u16(b, o + L.iX), u16(b, o + L.iY)];
            }
            sc.want(k, { h: 720, t: 0 });
            const ram = dq0LaterRam(m), ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'));
            ram[ad('aloot') + k] = h[L.now + 1];
            for (let i = 0; i < 4; i++) h[at(k) + L.aReady + i] = far >>> (8 * i) & 255;
            const p0 = [u16(h, at(k) + L.aX), u16(h, at(k) + L.aY)];
            Object.assign(w, { k, p0, from: now32(h, L), dist: w.at0 ? Math.max(Math.abs(p0[0] - w.at0[0]), Math.abs(p0[1] - w.at0[1])) : -1 });
            m.walkCur = w;
            denTrack(m);
          } }]);
      },
      expect: ['% echo $status'],
      check(m) {
        const T = dq0Turns(m), f = [], w = this.walk;
        if (!T.filter(t => t.line === 'befriend the rat').some(t => dq0Rep(t, 'sway', { now: 'AT_ALLIED' }).length)) return ['the rat not won over'];
        if (w.k === undefined) return ['the scene not set: no Grub, allied'];
        if (!w.body || !w.at0) return ['the scene not set: no body, or no rations, lying'];
        if (w.dist < 2) return ['the scene not set: Grub within reach of the rations as it was sent (' + w.dist + ' squares)'];
        const fe = T.of('tell grub to fetch the rations');
        if (!dq0Rep(fe, 'sway', { kind: 'SW_ORDER', order: 'OR_FETCH', result: 'SR_OK' }).length) f.push('Grub not sent to fetch the rations (' + JSON.stringify(fe.replies.filter(r => r.req === 'sway')) + ')');
        const ev = T.filter(t => t.k >= fe.k).flatMap(t => dq0Ev(t, 'E_TASK', { te: 'TE_FETCHED' })), took = ev.find(e => e.ft === 'FT_TOOK');
        if (!took) f.push('Grub never picked the rations up (' + JSON.stringify(ev) + ')');
        if (!ev.some(e => e.ft === 'FT_GAVE')) f.push('Grub never handed the rations over (' + JSON.stringify(ev) + ')');
        const end = took && took.t !== undefined ? took.t : Infinity;
        const sq = w.tr.filter(e => e.pos && e.now >= w.from && e.now <= end && (e.pos[0] !== w.p0[0] || e.pos[1] !== w.p0[1]));
        this.notes = ['Grub ' + w.dist + ' squares from the rations (on ' + w.at0 + ') as it was sent, at ' + w.from + '; its squares to FT_TOOK (at ' + end + '), its mind\'s errand square: ' + sq.map(e => e.pos + ' (' + e.afx + ',' + e.afy + ')').join(' ')];
        if (!sq.length) f.push('Grub never walked to the rations');
        const off = sq.filter(e => e.afx !== w.at0[0] || e.afy !== w.at0[1]);
        if (off.length) f.push('its errand\'s square not kept as it went (its mind\'s afx and afy): ' + JSON.stringify(off));
        const hunt = w.tr.filter(e => e.dig !== undefined && (e.dig >> 8 === 0xFE || e.dig === 0xFD00));
        if (hunt.length) f.push('a hunter\'s take asked of it, an ally (its dig_t): ' + JSON.stringify(hunt));
        const inv = T.of('inventory'), body = inv && inv.after && inv.after.items.find(t => t.n === w.body);
        if (!body || body.fuel !== 3) f.push('the body eaten of (its meals): ' + JSON.stringify(body));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0denflightaim', near: ['denizens', 'map'], what: "Dingus Quest Zero's denizen's sight of a thing it wanted forgotten as it crosses a flight (aim's, 2026-12-11: OPEN.md's W10, bw's follow-up, a stale aim: what it knows only what it sensed, the user's, 2026-11-17; the world's TW_SEEN its offsets from the square its mind asked from, a square of the stratum it left: wflight.c's s_den_flight clears its dig_t as it goes): dq0flightfoe's scene (seed 1, the character begun at a way down, a bandit beside it its ally, come along down the flight, put back at the flight's top, hostile, coming at the character), the bandit told as it's put that it sees a thing three squares off (the hub's dig_t TW_SEEN, its mind's square asked from its own, a scene's), its look for things not due for forty minutes (the minds' aloot: no take asked meanwhile to tell it anything else): it comes down the flight after the character (E_DEN by the flight row) and what it was told is gone (its dig_t, TW_SEEN as the scene put it, cleared by the world after, no take of its asked meanwhile, and no TW_SEEN as each line's typed on the stratum below)",
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc',
        'look', 'd', 'wait', 'wait', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        const S = m.flight = { dig: [] }, TW_SEEN = 0xFE00 | 8 | (8 + 3) << 4;
        const ally = (h, L, K, at, named) => {   // (dq0flightfoe's)
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
          if (k === undefined) return;
          dq0Alone(m, h, L, K, at, k);
          const sq = dq0FloorBy(m, h, L, 1);
          if (!sq) return;
          const o = at(k), R = dq0Rec(m), q = R.at(h[o + L.aDen]), w16 = (a, v) => { h[a] = v & 255; h[a + 1] = v >> 8 & 255; };
          w16(o + L.aX, sq[0]); w16(o + L.aY, sq[1]); h[o + L.aSn] = h[L.pcSn]; h[o + L.aPos] = K.POS_STANDING; h[o + L.aDoing] = K.DO_FOLLOW;
          R.mem[q + R.X] = sq[0] & 255; R.mem[q + R.X + 1] = sq[0] >> 8; R.mem[q + R.Y] = sq[1] & 255; R.mem[q + R.Y + 1] = sq[1] >> 8; R.mem[q + R.SN] = h[L.pcSn];
          h[o + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_ALLIED;
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
          S.k = k; S.top = [h[L.pcSn], h[L.pcX] | h[L.pcX + 1] << 8, h[L.pcY] | h[L.pcY + 1] << 8];
        };
        const foe = (h, L, K, at) => {   // (dq0flightfoe's, and the thing it was told it sees, its look for things put off)
          if (S.k === undefined || h[at(S.k) + L.aSn] === S.top[0]) return;
          const o = at(S.k), R = dq0Rec(m), q = R.at(h[o + L.aDen]), w16 = (a, v) => { h[a] = v & 255; h[a + 1] = v >> 8 & 255; };
          const x = S.top[1], y = S.top[2] + 1, px = h[L.pcX] | h[L.pcX + 1] << 8, py = h[L.pcY] | h[L.pcY + 1] << 8;
          w16(o + L.aX, x); w16(o + L.aY, y); h[o + L.aSn] = S.top[0]; h[o + L.aDoing] = K.DO_COMING;
          R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8; R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8; R.mem[q + R.SN] = S.top[0];
          h[o + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_HOSTILE;
          for (let i = 0; i < 4; i++) h[o + L.aReady + i] = h[L.hubNow + i];
          const ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1')), ram = dq0LaterRam(m);
          ram[ad('drawn') + S.k] = 8; ram[ad('anear') + S.k] = 1;
          ram[ad('lsx') + 2 * S.k] = px & 255; ram[ad('lsx') + 2 * S.k + 1] = px >> 8;
          ram[ad('lsy') + 2 * S.k] = py & 255; ram[ad('lsy') + 2 * S.k + 1] = py >> 8;
          ram[ad('afx') + 2 * S.k] = x & 255; ram[ad('afx') + 2 * S.k + 1] = x >> 8;
          ram[ad('afy') + 2 * S.k] = y & 255; ram[ad('afy') + 2 * S.k + 1] = y >> 8;
          ram[ad('aloot') + S.k] = h[L.now + 1] + 100 & 255;   // (Its next look for things some forty minutes off)
          w16(L.digT + 2 * S.k, TW_SEEN);
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
          S.put = (h[L.hubNow] | h[L.hubNow + 1] << 8 | h[L.hubNow + 2] << 16 | h[L.hubNow + 3] << 24) >>> 0;
          m.walkCur = S.w = { k: S.k, tr: [] };   // (Its dig_t as the world writes it, denTrack's: the scene's TW_SEEN put, then the world's)
          denTrack(m);
        };
        const dig = (h, L, K, at) => { if (S.k !== undefined) S.dig.push({ dig: h[L.digT + 2 * S.k] | h[L.digT + 2 * S.k + 1] << 8, sn: h[at(S.k) + L.aSn] }); };
        dq0Scene(m, [{ g: 1, line: 'look', n: 1, call: ally }, { g: 1, line: 'wait', n: 1, call: foe }, { g: 1, line: 'wait', n: 2, call: dig }, { g: 1, line: 'wait', n: 3, call: dig }, { g: 1, line: 'quit', n: 1, call: dig }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], A = dq0Acts(), S = m.flight;
        if (S.k === undefined || S.put === undefined) return ['the scene not set: no bandit, no floor beside the character, or it never came along: ' + JSON.stringify(S)];
        const d = T.of('d');
        const de = T.flatMap(t => t.dens).filter(e => e.kind === 'E_DEN' && e.who === S.k + 1 && e.sn === d.after.pc.sn && e.t >= S.put && e.a === A.flight.de && e.b === A.flight.loud);
        this.notes = ['its dig_t as each line\'s typed after it was put: ' + S.dig.map(x => x.dig.toString(16) + ' on ' + x.sn).join(', ')];
        if (!de.length) return ['the foe never came down after the character (E_DEN by the flight row on stratum ' + d.after.pc.sn + ')'];
        const below = S.dig.filter(x => x.sn === d.after.pc.sn);
        if (!below.length) f.push('the foe never on the stratum below as a line was typed: ' + JSON.stringify(S.dig));
        if (below.some(x => x.dig >> 8 === 0xFE)) f.push('what it was told it sees on the stratum above kept on the stratum below (TW_SEEN): ' + JSON.stringify(S.dig));
        const tr = S.w ? S.w.tr.filter(e => e.dig !== undefined) : [], i = tr.findIndex(e => e.dig >> 8 === 0xFE);
        this.notes.push('its dig_t as the world wrote it: ' + tr.map(e => e.dig.toString(16) + ' at ' + e.now).join(', ') + '; down the flight at ' + de[0].t);
        if (i < 0) f.push('never told it sees a thing (the scene\'s TW_SEEN not put): ' + JSON.stringify(tr));
        else if (!tr.slice(i + 1).some(e => !e.dig)) f.push('what it was told it sees never forgotten (its dig_t not cleared after the scene put it, no take of its asked): ' + JSON.stringify(tr));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0denpit', outfit: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's things in a pit out of a denizen's reach from its edge (the user's, 2026-11-18: DECISIONS.md's \"The merged branches' questions\", H10, every actor's: wtake.c's take rule as the character's things.c): dq0dentake's scene (seed 1's bandits, the character given a sword), the sword dropped at its feet, a square beside the character made a pit by a poke and the sword put down in it (the item store's); a bandit with no weapon to hand put on a square beside the pit: it doesn't snatch the sword up from the pit's edge (no E_BEAT WB_PICKS of it while it stands outside the pit), the sword left in the pit unless it went down into it",
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k sword -S /ram/s.sc",
        'drop the sword', 'wait', 'wait', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        const sq = () => {                                   // (The character's chunk's bank, its tiles' offset, its square in it)
          const h = m.dq0.bank(0), { L } = m.dq0.layout(), w = m.dq0.bank(WORLD_BANK_N), st = stratumRec(m, h[L.pcSn]);
          const px = h[L.pcX] | h[L.pcX + 1] << 8, py = h[L.pcY] | h[L.pcY + 1] << 8, ox = px - st.x0, oy = py - st.y0;
          const [TILE] = require('../../../sim/lib/hubown.js').evaluate(['offsetof (struct chunk, tile)']);
          for (let c = 0; c < 24; c++) {
            const sl = CSLOT_AT + c * 8, b = m.dq0.bank(5 + Math.floor(c / 3)), o = (c % 3) * 0xAA0;
            if (!w[sl] || !b || w[sl + 1] !== h[L.pcSn] || (w[sl + 2] | w[sl + 3] << 8) !== ox >> 5 || (w[sl + 4] | w[sl + 5] << 8) !== oy >> 5) continue;
            return { b, t: o + TILE, x: ox & 31, y: oy & 31, px, py };
          }
          return null;
        };
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, call: () => {   // (A floor square beside it a pit, another beside both for the bandit)
          const q = sq(); if (!q) return;
          const tile = (dx, dy) => { const x = q.x + dx, y = q.y + dy; return x < 0 || y < 0 || x > 31 || y > 31 ? -1 : q.b[q.t + y * 32 + x] & 15; };
          for (const [ax, ay, bx, by] of [[1, 0, 0, 1], [0, 1, -1, 0], [-1, 0, 0, -1], [0, -1, 1, 0]]) {
            if (tile(ax, ay) === 1 && tile(bx, by) === 1) {
              q.b[q.t + (q.y + ay) * 32 + q.x + ax] = q.b[q.t + (q.y + ay) * 32 + q.x + ax] & 0xF0 | 9;
              m.pit = [q.px + ax, q.py + ay];
              const { L, K } = m.dq0.layout(), per = Math.floor(0x2000 / L.itemSize);   // (The sword dropped at its feet put down in the pit)
              for (let n = 1; n < L.nitems; n++) {
                const b = m.dq0.bank(L.item0 + Math.floor(n / per)), o = (n % per) * L.itemSize;
                if (b && b[o + L.iWhere] === K.IW_SQUARE && (b[o + L.iX] | b[o + L.iX + 1] << 8) === q.px && (b[o + L.iY] | b[o + L.iY + 1] << 8) === q.py) {
                  b[o + L.iX] = m.pit[0] & 255; b[o + L.iX + 1] = m.pit[0] >> 8; b[o + L.iY] = m.pit[1] & 255; b[o + L.iY + 1] = m.pit[1] >> 8; m.moved = (m.moved || 0) + 1;
                }
              }
              m.side = [q.px + bx, q.py + by];
              return;
            }
          }
        } }, { g: 1, line: 'wait', n: 1, call: (h, L, K, at) => {
          if (!m.side) return;
          const u16 = o => h[o] | h[o + 1] << 8, w16 = (o, v) => { h[o] = v & 255; h[o + 1] = v >> 8 & 255; };
          const named = k => { let n = ''; for (let i = 0; h[at(k) + L.aName + i] && i < 12; i++) n += String.fromCharCode(h[at(k) + L.aName + i]); return n; };
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
          if (k === undefined) return;
          const o = at(k), [x, y] = m.side;
          w16(o + L.aX, x); w16(o + L.aY, y); h[o + L.aSn] = h[L.pcSn]; h[o + L.aDoing] = 0;
          h[L.agear + k] &= ~1;                              // (AG_ARMED: none to hand, so it wants a weapon)
          const R = dq0Rec(m), r = R.at(h[o + L.aDen]);
          R.mem[r + R.X] = x & 255; R.mem[r + R.X + 1] = x >> 8; R.mem[r + R.Y] = y & 255; R.mem[r + R.Y + 1] = y >> 8; R.mem[r + R.SN] = h[L.pcSn];
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
          m.take = { k, did: u16(o + L.aDid) };
        } }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out);
        if (!m.pit || !m.take) return ['the scene not set: no pit beside the character, or no bandit: ' + JSON.stringify([m.pit, m.take])];
        if (!m.moved) return ['the sword not put down in the pit'];
        for (const t of T) {
          const p = [...t.events, ...t.dens].filter(e => e.kind === 'E_BEAT' && e.beat === 'WB_PICKS' && e.b === m.take.k + 1);
          const a = t.after && t.after.actors.find(x => x.name === 'bandit' && x.x === m.side[0] && x.y === m.side[1]);
          if (p.length && (!t.after || t.after.actors.some(x => x.name === 'bandit' && x.x === m.pit[0] && x.y === m.pit[1])) === false) f.push('the bandit took a thing up, not in the pit: ' + t.line + (a ? ' (from the pit\'s edge)' : ''));
        }
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0follow', near: ['denizens'], what: 'Dingus Quest Zero\'s following (the verbs plan\'s B6, 2026-11-10: DECISIONS.md\'s "Prayer, fasting, swimming and following"), by the words, the sway\'s replies and the character\'s squares: "follow me" an ally\'s order still (dq0fetch\'s seed 21 rat befriended twice, an ally: SW_ORDER OR_FOLLOW, SR_OK); at seed 5, "follow the sack" refused ("The sack isn\'t going anywhere."); down the ladder, "follow the rat" trails a giant rat that keeps its distance ("You follow the giant rat.", walked after it, the world\'s close-in re-aimed each time, looked round for as it goes behind), till it\'s lost ("You\'ve lost the giant rat.", "track" offered); out of reach as it begins, said so once then ("You follow the giant rat. You can\'t get near enough to the giant rat.", the user\'s, 2026-11-17: "A follow out of reach says so once, when it starts"), never again as it\'s re-aimed',
      init: 't_rc', cycles: 1500e6,
      machine: { input: dq0Typed(dq0Game({ char: 'hmchar -q -s 5 -u feudal -c hunter -o /ram/a.hm', lines: ['echo ml ani 90 >> /ram/a.hm',
        'dq0 -p t -s 21 -c /ram/a.hm -T', 'befriend the rat', 'befriend the rat', 'follow me', 'quit',
        'dq0 -p t -s 5 -c /ram/a.hm -T', 'follow the sack', 'd', 'wait', 'follow the rat', 'quit', 'echo $status'] })) },
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'befriend the rat', n: 1, rig: RAT_WON }, { g: 1, line: 'befriend the rat', n: 2, call: COAXED(m) },   // (Seen as it's
          //   coaxed again: COAXED's, fix3)
          { g: 2, line: 'follow the rat', n: 1, call: (h, L, K, at, named) => {   // (The rats near but the furthest sent off: the
            const u16 = o => h[o] | h[o + 1] << 8, d = k => Math.max(Math.abs(u16(at(k) + L.aX) - u16(L.pcX)), Math.abs(u16(at(k) + L.aY) - u16(L.pcY)));
            const near = [...Array(L.nactors).keys()].filter(k => named(k) === 'giant rat' && h[at(k) + L.aState] && d(k) <= 4).sort((x, y) => d(y) - d(x));
            dq0Alone(m, h, L, K, at, [...Array(L.nactors).keys()].filter(k => k === near[0] || !near.includes(k)));
          } }]);                                //   keyed minds put one there, and the follow's way round it turned it
                                                //   twice, told twice, dice2; the one ahead followed as before)
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), o = dq0Prose(out), f = [];
        const fm = T.of('follow me');
        if (!dq0Rep(fm, 'sway', { kind: 'SW_ORDER', order: 'OR_FOLLOW', result: 'SR_OK' }).length) f.push('"follow me" not the ally\'s order (' + JSON.stringify(fm.replies.filter(r => r.req === 'sway')) + ')');
        inTurn(o, ['> follow the sack The sack isn\'t going anywhere.', '> follow the rat You follow the giant rat.', 'You\'ve lost the giant rat. ("track" may find its trail.)'], f);
        const p = dq0Prose(out);              // (Its words in order, the status line's draws among them left out: its bar
                                                //   drawn as the follow's long task went on, 2026-11-18)
        const fo = p.slice(p.lastIndexOf('> follow the rat'), p.indexOf('You\'ve lost the giant rat.')).replace(/\s+/g, ' '), far = fo.split('You can\'t get near enough to the giant rat.').length - 1;
        if (far !== 1 || !/^> follow the rat You follow the giant rat\. You can't get near enough to the giant rat\./.test(fo)) f.push('out of reach as the follow began: not said once, then: ' + far + ' ' + fo.slice(0, 200));
        const fr = T.of('follow the rat');
        if (!fr.at || !fr.after || (fr.at.pc.x === fr.after.pc.x && fr.at.pc.y === fr.after.pc.y)) f.push('not walked after the rat');
        if (/in this game yet/.test(o)) f.push('a "not yet" said');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0lurk', initiative: true, near: ['denizens'], what: 'Dingus Quest Zero\'s robbers lying in wait of themselves (A12: HOUSE.md\'s hiding oneself, the denizens hiding; initiative: true, as -I turns it off): a lair of hostile bandits about, the character standing with its torch out, waiting: a bandit that comes to sense it, unseen, in the dark or under cover, hides (its state past 1, watched line by line), its hiding the world\'s by the one code',
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(['bind -a /sd/0/games /bin', 'echo sky 0 >> /ram/s.sc', 'hmchar -q -s 23 -u feudal -c hunter -o /ram/c.hm', 'mkdir /ram/g', 'echo hour 128 >> /ram/s.sc', "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | h | -' > /ram/g/theme.txt",
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc", 'douse the torch', ...Array(12).fill('wait'), 'quit', 'echo $status']) },
      expect: ['% echo $status'],
      start(m) {
        m.lurked = [];
        dq0Scene(m, [...Array.from({ length: 12 }, (_, i) => ({ g: 1, line: 'wait', n: i + 1, call: (h, L, K, at) => { for (let k = 0; k < L.nactors; k++) m.lurked.push(h[at(k) + L.aState]); } })),
          { g: 1, line: 'wait', n: 1, call: BANDIT_AT(m, 0, 3, 0) }]);   // (A bandit in the dark passage past the cell's open door, three squares off,
          //   facing it: BANDIT_AT's)
      },
      check(m, out) {
        const f = [];
        if (!m.lurked.some(v => v > 1)) f.push('no bandit hid: ' + [...new Set(m.lurked)].join(',') + ' ' + dq0Story(out).slice(-700));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0lurkrest', initiative: true, near: ['denizens', 'time'], what: 'Dingus Quest Zero\'s robbers lying in wait for a character that lies down to rest (the user\'s, 2026-11-06: "robbers should come and rob a resting character"; HOUSE.md\'s those that want it, as it rests, for review): dq0lurk\'s bandits about in the dark, one hidden as the character waits; the character rests for an hour: the hidden one comes out at once and comes on (before, its two minutes up, it hid again at its next turn, a whole night by a resting character: dq0restbusy\'s scene), none hidden as the rest goes, the rest stopped as the character sees it coming in the cell\'s light',
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(['bind -a /sd/0/games /bin', 'echo sky 0 >> /ram/s.sc', 'hmchar -q -s 23 -u feudal -c hunter -o /ram/c.hm', 'mkdir /ram/g', 'echo hour 128 >> /ram/s.sc', "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | h | -' > /ram/g/theme.txt",
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc", 'douse the torch', ...Array(12).fill('wait'), 'rest for an hour', 'inventory', 'quit', 'echo $status']) },
      expect: ['% echo $status'],
      start(m) {
        const R = this.R = { hid: [], during: [] }, a = m.acia, cpu = m.cpu;
        dq0Scene(m, [{ g: 1, line: 'wait', n: 12, call: (h, L, K, at) => { for (let k = 0; k < L.nactors; k++) R.hid.push(h[at(k) + L.aState]); } },
          { g: 1, line: 'wait', n: 1, call: BANDIT_AT(m, 0, 3, 0) }]);   // (dq0lurk's bandit in the dark passage past the open door: BANDIT_AT's)
        const read = a.read;
        let cur = '', on = false, next = 0, n0 = -1;
        a.read = (r, c) => {
          const h = m.dq0 && m.dq0.bank && m.dq0.bank(0);
          if (r === 0 && a.rdrf) {
            const ch = a.rx;
            if (ch === 13) { on = cur === 'rest for an hour'; n0 = -1; cur = ''; }
            else if (ch >= 32 && ch < 127) cur += String.fromCharCode(ch);
          }
          if (on && h && h[0] === 0x44 && cpu.cyc >= next) {      // (Its actors' states as the rest goes, its game time with them)
            next = cpu.cyc + 2e6;
            const { L } = m.dq0.layout(), now = h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16;
            if (n0 < 0) n0 = now;
            for (let k = 0; k < L.nactors; k++) if (h[L.actor + k * L.actorSize + L.aState]) R.during.push({ k, t: now - n0, state: h[L.actor + k * L.actorSize + L.aState] });
          }
          return read(r, c);
        };
      },
      check(m, out) {
        const T = dq0Turns(m), f = [], R = this.R, s = dq0Prose(out), rt = T.of('rest for an hour');
        if (!R.hid.some(v => v > 1)) return ['no bandit hidden before the rest: ' + [...new Set(R.hid)].join(',')];
        if (!R.during.length) f.push('the rest not watched');
        const late = R.during.filter(e => e.t > 300 && e.state > 1);     // (Thirty seconds on: its next turn's come)
        if (late.length) f.push('a bandit hidden as the character rests: ' + JSON.stringify(late.slice(0, 4)));
        // (The rest stopped by the robber: seen coming, or caught at the purse, gw3's, 2026-11-19: with facing a robber comes on
        // hidden in the dark and robs before it's seen, the theft its stop: the user's "come and rob a resting character".
        // Since the filch is the robber's Legerdemain (P_FILCH, a creature's Dexterity: the user's, 2026-11-23), its purse
        // cut unawares as it lies, the robber seen as it goes off with the coins, the rest stopped then: the dice's offsets
        // (-R 1 to 6) lose the scene's hidden bandit, so the scene is kept and that taken as its stop too)
        if (!/You settle down to rest for an hour\.[\s\S]*(bandit[^.]*coming towards|You catch something at your purse)[\s\S]*You stop waiting\./.test(s) &&
          !/You settle down to rest for an hour\.[\s\S]*A bandit is [^.]*\.[\s\S]*You stop waiting\.[\s\S]*You find your coins gone: someone robbed you as you lay\./.test(s)) f.push('not seen coming nor caught robbing, the rest not stopped: ' + JSON.stringify(s.slice(s.indexOf('> rest for an hour'), s.indexOf('> inventory'))));
        if (!dq0Ev(rt, 'E_TASK', {}).length) f.push('no E_TASK in the rest');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0robrest', initiative: true, near: ['denizens', 'time'], what: 'Dingus Quest Zero\'s robbers at a sleeper (the user\'s, 2026-11-06: "robbers should come and rob a resting character"; HOUSE.md\'s those that want it, as it rests, for review): a lair of hostile bandits about, the character asleep in the dark: at seed 1 a bandit comes to it and robs it as it lies, unnoticed (the book\'s Legerdemain, its Stealth, against the character\'s Awareness at half asleep: the referee\'s test of it in the world\'s slot, one17\'s, its steps the fewer by half its mastery), its coins alone taken (E_TASK TE_ROBBED, RB_PURSE), the sleep going on, told as it\'s up ("You find your coins gone: someone robbed you as you lay."); at seed 4 one caught at it, nothing taken (no robbery unawares), the sleep stopped ("You wake to find something at your purse!", RB_CAUGHT)',
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(['bind -a /sd/0/games /bin', 'echo sky 0 >> /ram/s.sc', 'hmchar -q -s 23 -u feudal -c hunter -o /ram/c.hm', 'mkdir /ram/g', 'echo hour 128 >> /ram/s.sc', "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | h | -' > /ram/g/theme.txt",
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc", 'douse the torch', 'sleep', 'inventory', 'quit', 'mkdir /ram/h', "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | h | -' > /ram/h/theme.txt",
        "dq0 -p t -s 4 -c /ram/c.hm -T -d /ram/h -S /ram/s.sc", 'douse the torch', 'sleep', 'quit', 'echo $status']) },   // (A folder of its own: the first's a life gone on
                                                // with, its coins gone; quit as it's asked, the fight with the robber not fought)
      expect: ['% echo $status'],
      start(m) {                                // (A bandit put near the sleeper as it lies down, dice2: BANDIT_AT's; at seed 1 in the dark
        dq0Scene(m, [{ g: 1, line: 'sleep', n: 1, call: BANDIT_AT(m, 0, 3), rig: [{ kind: 'TEST', a: 'P_FILCH', grade: 'well' }] },   //   passage past the open
          { g: 2, line: 'sleep', n: 1, call: BANDIT_AT(m, 3, 1), rig: [{ kind: 'TEST', a: 'P_FILCH', grade: 'badly' }] }]);   //   door, at seed 4 across the
      },                                        //   room; its Legerdemain rigged, unnoticed at 1, caught at 4)
      check(m, out) {
        const T = dq0Turns(m), f = [], RS_TEST = m.dq0.layout().K.RS_TEST, STEALTH = 4, FILCH = m.dq0.layout().K.P_FILCH, SOUND = 1, A = dq0Answers(out).filter(a => a.cmd === 'inventory');
        const gs = T.filter(t => /^dq0 -p t/.test(t.line)), sl = gs.map(g => T.of('sleep', g.k));
        if (sl.length !== 2 || sl.some(t => t.k < 0) || A.length !== 1) return ['the games not played'];
        const robs = sl.map(t => [...dq0Ev(t, 'E_TASK', { te: 'TE_ROBBED' }), ...dq0Ev(T[t.k + 1] || t, 'E_TASK', { te: 'TE_ROBBED' })]);
        const tests = t => ({ them: dq0Rep(t, 'slot0', { kind: RS_TEST, a: FILCH, actor: v => v > 0 }), it: dq0Rep(t, 'slot0', { kind: RS_TEST, a: SOUND, actor: 0 }),
          stalk: dq0Rep(t, 'dslot', { kind: RS_TEST, a: STEALTH, actor: v => v > 0, other: 0 }) });   // (Its sleight of hand and the sleeper's hearing the world's,
                                                //   its own slot's (one17's: the contest the world's, every robber's); its stalk the minds')
        const t0 = tests(sl[0]), t1 = tests(sl[1]), s = dq0Prose(out);
        if (robs[0].length !== 1 || !robs[0][0].purse || robs[0][0].caught || !robs[0][0].asleep) f.push('seed 1: not robbed once unawares as it slept: ' + JSON.stringify(robs[0]));
        if (!t0.it.length || !t0.them.length) f.push('seed 1: no Legerdemain against its Awareness: ' + t0.them.length + ' and ' + t0.it.length + ' tests');
        else if (!(t0.it[t0.it.length - 1].steps < 0)) f.push('seed 1: its Awareness asleep not at half: ' + JSON.stringify(t0.it));
        if (!t0.stalk.length) f.push('seed 1: the robber came at the sleeper not stalking it (no Stealth tested as it began)');
        if (!/You find your coins gone: someone robbed you as you lay\./.test(s)) f.push('seed 1: the robbery not told as it\'s up');
        if (/penn/.test(A[0].text)) f.push('seed 1: its pennies not taken: ' + A[0].text);
        if (!robs[1].length || !robs[1][0].caught || !robs[1][0].asleep || robs[1].some(e => e.purse && !e.caught)) f.push('seed 4: not caught at it as it slept: ' + JSON.stringify(robs[1]));   // (Then the fight; helpless in it, robbed as one is)
        if (!/You wake to find something at your purse!/.test(s)) f.push('seed 4: the robber caught not told');
        if (t1.it.length && t1.them.length && !(t1.it[t1.it.length - 1].grade > t1.them[t1.them.length - 1].grade)) f.push('seed 4: caught by the lesser level');
        if (!/at your purse![\s\S]*You stop sleeping\./.test(s)) f.push('seed 4: the sleep not stopped');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0killrest', initiative: true, near: ['denizens', 'time'], what: 'Dingus Quest Zero\'s killers at a sleeper (HOUSE.md\'s those that want it, as it rests, for review, 2026-11-06): a hand-written theme\'s hostile cultists (killers, kinds.txt\'s k), the character asleep in the dark at seed 1: one comes on and strikes the sleeper as its kind\'s rule says, not standing off, the blow with no defence (the book\'s Ignore, RS_ASLEEP); a person not seen told as a thing is, "Something strikes at you with its dagger" (the user\'s people "they", 2026-11-17: no word of what can\'t be seen)',
      init: 't_rc', cycles: 1500e6,
      machine: { input: dq0Typed(['bind -a /sd/0/games /bin', 'echo sky 0 >> /ram/s.sc', 'hmchar -q -s 23 -u feudal -c hunter -o /ram/c.hm', 'mkdir /ram/g', 'echo hour 128 >> /ram/s.sc', "echo 'faction | Foes | cultist | 0-0 | 30 | - | 0 | h | -' > /ram/g/theme.txt",
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc", 'douse the torch', 'sleep', 'echo $status']) },   // (Dead of it: the game over)
      start(m) {      // (The cultists held half a minute as the torch is put out, dice2: come on the character asleep, not as it's dousing it)
        dq0Scene(m, [{ g: 1, line: 'douse the torch', n: 1, call: (h, L, K, at) => {
          const t = (h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16) + 300;
          for (let k = 0; k < L.nactors; k++) if (h[at(k) + L.aName]) for (let i = 0; i < 4; i++) h[at(k) + L.aReady + i] = t >>> (8 * i) & 255;
        } }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], RS_ATTACK = m.dq0.layout().K.RS_ATTACK, sl = T.of('sleep'), s = dq0Prose(out);
        if (sl.k < 0) return ['the game not played'];
        const all = [sl, ...T.filter(t => t.k > sl.k)];
        // (The blow as it was asked, its flags (msgs.def's RS_ATTACK w2): RS_ASLEEP its first alone, the sleeper woken by it (the
        // user's K11, 2026-11-21); the reply's w2 its time out, not the flags, read before)
        const asleep = all.flatMap(t => dq0Rep(t, 'slot0', { kind: RS_ATTACK, other: 0 })).filter(e => e.ask.asleep);
        if (asleep.length !== 1) f.push('not one blow at the sleeper with no defence (RS_ASLEEP), its first: ' + asleep.length);
        if (!/You settle down to sleep for eight hours\.[\s\S]*strikes at you/.test(s)) f.push('the sleeper not struck: ' + JSON.stringify(s.slice(s.indexOf('> sleep'), s.indexOf('> sleep') + 400)));
        // (A person not seen, "something": its words a thing's, "its", not a person's "their", the user's people "they",
        // 2026-11-17: blows.c's, not a word of what can't be seen)
        if (!/Something strikes at you with its /.test(s)) f.push('the cultist unseen not "Something strikes at you with its ...": ' + JSON.stringify(s.slice(s.indexOf('> sleep'), s.indexOf('> sleep') + 400)));
        const told = s.match(/[^.!?]*\b[Ss]omething\b[^.!?]*\b(?:they|their|them)\b[^.!?]*[.!?]/);
        if (told) f.push('one not seen given a person\'s words: ' + JSON.stringify(told[0]));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0wakeblow', near: ['denizens', 'fight'], what: 'Dingus Quest Zero\'s sleeper struck wakes on the first blow (the user\'s K11, 2026-11-21: the first blow lands undefended, the book\'s Ignore, RS_ASLEEP, and wakes the sleeper; every actor alike, the world\'s one blow, wfight.c): a creature asleep (dq0noise\'s hand-written theme, its bandits at seed 1, one put beside the character asleep) attacked twice, the first blow at it with no defence and none after, the bandit awake from the first on (not DO_SLEEP); and the character asleep in the dark among hostile cultists (dq0killrest\'s theme, the character tough: Endurance 99), the first blow at it with no defence, none after, its sleep stopped by it (E_TASK TE_HIT)',
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(['bind -a /sd/0/games /bin', 'echo sky 0 >> /ram/s.sc', 'echo hour 128 >> /ram/s.sc', 'hmchar -q -s 5 -u feudal -c hunter -o /ram/c.hm', 'mkdir /ram/g',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc', 'attack the bandit', 'attack the bandit', 'quit',
        'hmchar -q -s 23 -u feudal -c hunter -o /ram/d.hm', 'echo att str 99 >> /ram/d.hm', 'echo att sta 99 >> /ram/d.hm', 'echo att wil 99 >> /ram/d.hm', 'mkdir /ram/h',
        "echo 'faction | Foes | cultist | 0-0 | 30 | - | 0 | h | -' > /ram/h/theme.txt", 'dq0 -p t -s 1 -c /ram/d.hm -T -d /ram/h -S /ram/s.sc', 'douse the torch', 'sleep', 'quit', 'echo $status']) },
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'attack the bandit', n: 1, name: 'bandit', set: { attitude: 3, doing: 10 }, beside: 4 }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], { K } = m.dq0.layout(), RS_ATTACK = K.RS_ATTACK, games = [], g = [];
        for (const t of T) { if (/^dq0 /.test(t.line)) games.push(g.splice(0)); g.push(t); }
        games.push(g.splice(0)); games.shift();
        if (games.length !== 2) return ['the two games not played: ' + games.length];
        // (The creature asleep: the character's blows at it, as asked; the first with no defence, the rest not)
        const at = games[0].flatMap(t => dq0Rep(t, 'slot0', { kind: RS_ATTACK, actor: 0 }).filter(e => e.other));
        if (at.length < 2) f.push('the bandit not struck at twice: ' + at.length);
        else {
          if (!(at[0].ask.asleep)) f.push('the sleeping bandit\'s first blow not undefended (RS_ASLEEP)');
          if (at.slice(1).some(e => e.ask.asleep)) f.push('a blow after the first at the bandit undefended still: ' + at.map(e => e.ask.asleep).join(' '));
        }
        const a1 = games[0].find(t => t.line === 'attack the bandit'), who = at.length ? at[0].other - 1 : -1;
        const doing = a1 && a1.after && who >= 0 ? (a1.after.actors[who] || {}).doing : undefined;
        if (doing === 'DO_SLEEP') f.push('the bandit asleep still after the first blow');
        // (The character asleep: the cultists' blows at it, the first with no defence, none after; its sleep stopped)
        const sl = games[1].find(t => t.line === 'sleep'), on = sl ? games[1].slice(games[1].indexOf(sl)) : [];
        const bl = on.flatMap(t => dq0Rep(t, 'slot0', { kind: RS_ATTACK, other: 0 }).filter(e => e.actor));
        if (bl.length < 2) f.push('the sleeper not struck at twice: ' + bl.length);
        else {
          if (!(bl[0].ask.asleep)) f.push('the sleeping character\'s first blow not undefended (RS_ASLEEP)');
          if (bl.slice(1).some(e => e.ask.asleep)) f.push('a blow after the first at the character undefended still: ' + bl.map(e => e.ask.asleep).join(' '));
        }
        if (!on.some(t => dq0Ev(t, 'E_TASK', { te: 'TE_HIT', task: 'LT_SLEEP' }).length)) f.push('the sleep not stopped by the blow');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0denizens', meaning: true, what: 'Dingus Quest Zero\'s denizens (dq0d: the populations decided as a stratum is grown, from a stand-in theme\'s kinds, kinds.txt), by the actors\' records, their events and what the character perceives (their kinds\' records the referee\'s, HarnMaster\'s): the giant rats that lair by the top stratum\'s ways placed round the way down as the character starts there (dq0 -T), seen (the world\'s actors, in what it perceives), and moving about as time passes (their own task deciding): at the turns pace through all the time a minute\'s search takes (the clock on a slice at a time as they keep up), their stirring told (the world\'s E_VIEW) as what the character sees of them changes (gone out of sight), not again when nothing has; then (seed 5, down its ladder) the rats there seen, cornered, and in the character\'s way: the world stops it short of them, and won\'t let it walk or step onto a rat\'s square (dq0steps\' rat in the way, a step, in it)',
      init: 't_rc', cycles: 1100e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 3 -c /ram/c.hm -T', 'search', 'search', 'quit',
        'dq0 -p t -s 5 -c /ram/c.hm -T', 'd', 'go right', 'go forward', 'step forward', 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], g = T.of('dq0 -p t -s 3 -c /ram/c.hm -T'), s0 = g.after;
        const rats = s => s ? s.actors.filter(a => a.state && a.name === 'giant rat') : [];
        const near = (s, n) => rats(s).filter(a => a.sn === s.pc.sn && Math.max(Math.abs(a.x - s.pc.x), Math.abs(a.y - s.pc.y)) <= n);
        if (near(s0, 4).length < 2) f.push('the giant rats not placed round the way down: ' + JSON.stringify(rats(s0)));
        if (!s0 || !s0.sight || !s0.sight.dens.some(d => d.name === 'giant rat')) f.push('the rats not seen as it starts');
        const s1 = T.of('search'), s2 = T.after(s1, 'search'), at = r => r.x + ',' + r.y;
        if (!dq0Ev(s1, 'E_DEN', { de: 'DE_MOVED' }).length || rats(s1.after).map(at).join(' ') === rats(s0).map(at).join(' ')) f.push('the rats not moving about as the search went on');
        dq0Need(f, s1, 'E_VIEW', { why: 'V_STIR' }, 'the rats\' stirring not told as they went out of sight');
        if (!s1.after || !s1.after.sight || s1.after.sight.dens.length) f.push('the rats not gone out of sight');
        dq0Never(f, s2, 'E_VIEW', { why: 'V_STIR' }, 'the rats told stirring again, with nothing seen changed');
        const d = T.of('d');
        if (!d.after || !d.after.sight || d.after.sight.dens.filter(x => x.name === 'giant rat').length < 2) f.push('the rats by the ladder not seen as the character comes down');
        const r = T.of('go right'), gf = T.of('go forward'), sf = T.of('step forward');
        dq0Need(f, r, 'E_NOWAY', { why: 'N_DEN' }, 'not stopped short of the rats');
        for (const t of [gf, sf]) {
          dq0Need(f, t, 'E_NOWAY', { why: 'N_DEN' }, t.line + ': a rat not in the way');
          if (!t.at || !t.after || t.after.pc.x !== t.at.pc.x || t.after.pc.y !== t.at.pc.y) f.push(t.line + ': moved onto a rat\'s square');
        }
        // (A walk into a rat seen there not begun: its first words the world's, not "You set off west." the UI's at
        // once, 2026-11-17)
        if (/You set off [a-z]+\.\s+A giant rat is in the way/.test(dq0Story(out))) f.push('a walk into a rat told set off first');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0popgen', what: 'Dingus Quest Zero\'s population generator (Phase 3D: popgen, a bank program, bank/popgen; games/dq0d/pop.h) from the shell (bankrun): a theme file\'s inhabitants written by hand (the card\'s games/lib/dq0/inhabit.txt: four factions, one\'s line going on with the next), each faction read (its kinds, its strata, its number, its leader, its lair\'s stratum, its attitude, how it stands with the others, the worse of the two ways it\'s said), and each stratum\'s lairs: each faction\'s number spread over its strata, the most on its lair\'s, shared among its kinds (the first twice each other\'s share) in groups of its kind\'s size, its leader in its home; the same again (its own die, the stratum\'s seed)',
      init: 't_rc', cycles: 600e6,
      machine: { input: ['bankrun /sd/0/games/lib/dq0/popgen.bp /sd/0/games/lib/dq0 /sd/0/games/lib/dq0/inhabit.txt 3 >/ram/p1',
        'bankrun /sd/0/games/lib/dq0/popgen.bp /sd/0/games/lib/dq0 /sd/0/games/lib/dq0/inhabit.txt 3 >/ram/p2',
        'cat /ram/p1', 'cmp /ram/p1 /ram/p2 && echo same', 'echo done'].map(l => '\u0101' + l + '\r').join('') },
      expect: ['popgen: 4 factions, 29 kinds\n',
        'Gnawers (rat bat): 40 on strata 0-3, their lair on 0; hostile to you; hostile to Diggers, wary of Brigands\n',
        'Diggers (kobold rat): 30 on strata 1-4, led by a koblord, their lair on 2; unfriendly to you; hostile to Gnawers, hostile to Brigands, hostile to Hollow\n',
        'Hollow (skel wight): 24 on strata 2-5, led by a shade, their lair on 4; hostile to you; hostile to Diggers\n',
        'stratum 0: rat 5 home, rat 4, rat 2, bat 5 (Gnawers); bandit 3 home, banlord 1 leader, bandit 3 (Brigands)\n',
        'stratum 4: kobold 4, rat 1 (Diggers); skel 4 home, shade 1 leader, skel 2, wight 2 (Hollow)\nstratum 5: skel 4, wight 2 (Hollow)\n',
        'echo same\nsame', '% echo done'],
      sdcard: true
    },
    {
      name: 'dq0inhab', what: 'Dingus Quest Zero\'s denizens from a theme\'s inhabitants (Phase 3D: the theme file in the save folder, theme.txt, its faction lines: games/dq0d/pop.h; written by hand here, the card\'s inhabit.txt, copied there before the game\'s begun): popgen (bank/popgen, a bank program of the denizens\' task\'s) places the theme\'s factions as each stratum is grown, in place of the stand-in\'s (kinds.txt\'s, factions.txt\'s): at seed 3 its Gnawers\' home, five giant rats (the stand-in\'s: two to five), by the top stratum\'s way down where the character starts (dq0 -T), and hostile to it (the theme\'s; the stand-in\'s vermin are wary), so they come at it while it searches; the game kept and carried on (dq0 -d), the rats hostile still (the theme read again, their records the save\'s: their attitudes read from their records as the kept game\'s first line is typed, the rats out of sight by then as the dice fall since the minds\' ways found, 2026-11-02).  And the world\'s deities\' names (deities.txt\'s, the card\'s lib/dq0/dq0g.txt) the command parser\'s words for them (CQ_WORLD\'s third list, after the things\' words and the names given: dq0c keeps them)',
      init: 't_rc', cycles: 1200e6,
      machine: { input: ['bind -a /sd/0/games /bin', 'hmchar -q -s 5 -u feudal -c hunter -o /ram/c.hm', 'mkdir /ram/g', 'cp /sd/0/games/lib/dq0/inhabit.txt /ram/g/theme.txt',
        'dq0 -p t -s 3 -c /ram/c.hm -T -d /ram/g', 'look', 'examine the rat', 'search', 'quit', 'dq0 -d /ram/g', 'examine the rat', 'quit',
        'echo $status'].map(l => '\u0101' + l + '\r').join('') },
      expect: ['Two giant rats are ahead to your left, 15 feet away.', 'The giant rat seems hostile.', 'The giant rat bites at you',
        '% dq0 -d /ram/g', '% echo $status'],
      // (The theme's five by the way down, its home: two of them in sight as the game begins, the rest round the
      // corner; the stand-in's at seed 3 are wary, and keep their distance)
      start(m) {   // (The rats' records as the kept game's 'examine the rat' is typed: their attitudes the save's; 2026-11-02, the
        const a = m.acia, read = a.read;   //   rats out of sight by then as the dice fall since the ways found)
        let typed = '', g = 0;
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (/^dq0 /.test(typed)) ++g;
              if (g === 2 && typed === 'examine the rat' && m.dq0 && m.dq0.bank(0)) {
                const R = dq0Rec(m);
                m.ratAtt = [...Array(224).keys()].map(i => R.at(i)).filter(o => R.mem[o] === 1 && !(R.mem[o + R.FLAGS] & 4)).map(o => R.mem[o + R.ATTITUDE]);
              }
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      check(m, out) {
        const o = out.replace(/\x1b\[[0-9;?]*[A-Za-z]/g, ' ').replace(/\s+/g, ' '), f = [];
        inTurn(o, ['> examine the rat', 'The giant rat seems hostile.', '> search', 'The giant rat bites at you', '> quit',
          '% dq0 -d /ram/g', '> examine the rat', '> quit'], f);   // (Hostile, or unfriendly after it, the character helpless: the fight's dice since slice 4.5's hearing)
        if (!m.ratAtt || !m.ratAtt.length || !m.ratAtt.some(t => t <= 1)) f.push('the kept game\'s rats not hostile still (their records\' attitudes: ' + JSON.stringify(m.ratAtt) + ')');   // (Hostile, or unfriendly after it, the character helpless: the fight's dice since slice 4.5's hearing)
        const want = Buffer.from(' \0\0' + fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0g.txt'), 'latin1') + '\0', 'latin1');
        if (!m.taskRam.some(r => Buffer.from(r.buffer, r.byteOffset, r.length).includes(want)))
          f.push('the deities\' names not the command parser\'s words (no task\'s RAM has them as CQ_WORLD\'s third list)');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0sway', what: 'Dingus Quest Zero\'s attitudes and influence (DENIZENS.md; the user: "skills like animal husbandry could influence animals encountered"), by the denizens\' replies to the character\'s ways with them (the hub\'s sway: the result, the attitude before and after) and the actors\' records (the referee\'s Animalcraft tests in their order at this seed: HarnMaster\'s): a character good with animals (Animalcraft 90, hmchar\'s file) at seed 21\'s giant rats (wary, the vermin faction\'s), words refused (an animal: persuasion doesn\'t reach it), how one seems (examined: wary), befriended a test at a time (indifferent, then won over: an ally, following; then asked no more), named Grub, asked to wait and seen waiting as the character turns round, then to follow, following it across the room (seen beside it as it turns round again) and down the stairway (come along to the stratum below); the game kept (dq0 -d) and carried on, Grub its ally still; then a fresh game, a blow at a rat out of reach not struck, the rat as wary as it was',
      init: 't_rc', cycles: 1900e6,
      machine: { input: dq0Typed(dq0Game({ char: 'hmchar -q -s 5 -u feudal -c hunter -o /ram/a.hm', lines: ['echo ml ani 90 >> /ram/a.hm', 'dq0 -p t -s 21 -c /ram/a.hm -T -d /ram/kept',
        'persuade the rat', 'examine the rat', 'befriend the rat', 'befriend the rat', 'befriend the rat', 'name the rat grub', 'tell grub to wait', 'turn around',
        'follow me', 'go east', 'turn around', 'd', 'quit', 'dq0 -d /ram/kept', 'examine grub', 'quit', 'dq0 -p t -s 3 -c /ram/a.hm -T', 'attack the rat',
        'examine the rat', 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'befriend the rat', n: 1, rig: RAT_WON },   // (Won over in two coaxes, then asked no more: RAT_WON's;
          ...[2, 3].map(n => ({ g: 1, line: 'befriend the rat', n, call: COAXED(m) })),   //   seen as it's coaxed again: COAXED's, fix3)
          { g: 1, line: 'tell grub to wait', n: 1, name: 'Grub', beside: 1 }]);   // (Grub waiting north-east of it, out of its way east, dice2: come to its east side)
      },
      check(m) {
        const T = dq0Turns(m), f = [];
        const sw = (t, want, what) => { if (!dq0Rep(t, 'sway', want).length) f.push(what + ' (' + JSON.stringify(t.replies.filter(r => r.req === 'sway')) + ')'); };
        sw(T.of('persuade the rat'), { kind: 'SW_PERSUADE', result: 'SR_BEAST' }, 'words not refused for an animal');
        sw(T.of('examine the rat'), { kind: 'SW_LOOK', result: 'SR_OK', now: 'AT_WARY' }, 'the rat not seen wary');
        const b = T.filter(t => t.line === 'befriend the rat');
        sw(b[0], { kind: 'SW_BEFRIEND', result: 'SR_OK', was: 'AT_WARY', now: 'AT_INDIFFERENT' }, 'the first coaxing not swaying it to indifferent');
        sw(b[1], { kind: 'SW_BEFRIEND', result: 'SR_OK', was: 'AT_INDIFFERENT', now: 'AT_ALLIED' }, 'the second not winning it over');
        sw(b[2], { kind: 'SW_BEFRIEND', result: 'SR_AS_FAR' }, 'the third not refused (asked no more)');
        const grub = s => s ? s.actors.find(a => a.name === 'Grub') : null, near = s => { const g = grub(s); return g && g.sn === s.pc.sn && Math.max(Math.abs(g.x - s.pc.x), Math.abs(g.y - s.pc.y)) <= 2; };
        const seen = (t, doing) => t.after && t.after.sight && t.after.sight.dens.some(d => d.name === 'Grub' && d.doing === doing);
        const nm = T.of('name the rat grub');
        sw(nm, { kind: 'SW_NAME', result: 'SR_OK' }, 'the rat not named');
        if (!grub(nm.after) || grub(nm.after).attitude !== 'AT_ALLIED') f.push('no ally Grub');
        const w = T.of('tell grub to wait'), ta = T.after(w, 'turn around'), fm = T.of('follow me'), ge = T.of('go east'), ta2 = T.after(ge, 'turn around');
        sw(w, { kind: 'SW_ORDER', order: 'OR_WAIT', result: 'SR_OK' }, 'Grub not asked to wait');
        if (!seen(ta, 'DO_WAIT')) f.push('Grub not seen waiting as the character turned round');
        sw(fm, { kind: 'SW_ORDER', order: 'OR_FOLLOW', result: 'SR_OK' }, 'Grub not asked to follow');
        dq0Need(f, ge, 'E_ARRIVE', {}, 'the room not crossed');
        if (!seen(ta2, 'DO_FOLLOW') || !near(ta2.after)) f.push('Grub not seen following across the room, beside the character');
        const d = T.of('d');
        dq0Need(f, d, 'E_ARRIVE', { how: 'A_DOWN' }, 'not down the stairway');
        if (!d.after || d.after.pc.sn !== 1 || !near(d.after)) f.push('Grub not come along down the stairway');
        const c = T.of('dq0 -d /ram/kept');
        dq0Need(f, c, 'E_ARRIVE', { how: 'A_RESUMED' }, 'the game not carried on');
        sw(T.of('examine grub'), { kind: 'SW_LOOK', result: 'SR_OK', now: 'AT_ALLIED' }, 'Grub not an ally still, carried on');
        const a = T.of('attack the rat');
        if (dq0Ev(a, 'E_FIGHT', { who: 0 }).length) f.push('a blow struck at a rat out of reach');
        sw(T.after(a, 'examine the rat'), { kind: 'SW_LOOK', now: 'AT_WARY' }, 'the rat not as wary as it was');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0fetch', near: ['denizens'], what: 'Dingus Quest Zero\'s errands and gifts (slice 4.8, DENIZENS.md\'s fetching and influence; HOUSE.md\'s fetching and gifts, for review): at seed 21 (dq0sway\'s game) a giant rat befriended, won over and named Grub; two rations put down and the character two squares off, turned round to see them; Grub told to fetch the rations ("tell Grub to fetch the rations": the order\'s word not the thing\'s, the parser\'s), going to fetch them, picking them up in its mouth (two pounds: a beast\'s 3 lb at most) and handing them back to the character as it waits (E_TASK TE_FETCHED, FT_TOOK then FT_GAVE; the rations the character\'s again); asked to fetch a thing it can\'t see, refused; offered the tinderbox (no food: a beast has no use for it, SR_CANT); given a ration ("give 1 ration to Grub": its worth and food, the gift taken, a lot\'s one split off, FT_GOT, the character\'s rations one fewer); told to follow at 3 squares (SR_OK)',
      init: 't_rc', cycles: 1400e6,
      machine: { input: dq0Typed(dq0Game({ char: 'hmchar -q -s 5 -u feudal -c hunter -o /ram/a.hm', lines: ['echo ml ani 90 >> /ram/a.hm', 'dq0 -p t -s 21 -c /ram/a.hm -T',
        'befriend the rat', 'befriend the rat', 'name the rat grub', 'drop 2 rations', 'move east 2 squares', 'turn around', 'tell grub to fetch the rations', 'wait', 'wait',
        'inventory', 'tell grub to fetch the anvil', 'give the tinderbox to grub', 'give 1 ration to grub', 'inventory', 'tell grub to follow me at 3 squares',
        'quit', 'echo $status'] })) },
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'befriend the rat', n: 1, rig: RAT_WON }, { g: 1, line: 'befriend the rat', n: 2, call: COAXED(m) }]);   // (Seen as it's coaxed again: COAXED's, fix3)
      },
      expect: ['% echo $status'],
      check(m) {
        const T = dq0Turns(m), f = [];
        const sw = (t, want, what) => { if (!dq0Rep(t, 'sway', want).length) f.push(what + ' (' + JSON.stringify(t.replies.filter(r => r.req === 'sway')) + ')'); };
        const b = T.filter(t => t.line === 'befriend the rat');
        if (!b.some(t => dq0Rep(t, 'sway', { now: 'AT_ALLIED' }).length)) f.push('the rat not won over');
        const rations = s => dq0Carried(s).filter(i => i.name === 'rations').reduce((n, i) => n + i.qty, 0);
        const d = T.of('drop 2 rations'), had = d.after ? rations(d.after) : 0;
        const fe = T.of('tell grub to fetch the rations');
        sw(fe, { kind: 'SW_ORDER', order: 'OR_FETCH', result: 'SR_OK' }, 'Grub not sent to fetch the rations');
        const ev = T.filter(t => t.k >= fe.k).flatMap(t => dq0Ev(t, 'E_TASK', { te: 'TE_FETCHED' }));
        if (!ev.some(e => e.ft === 'FT_TOOK')) f.push('Grub never picked the rations up (' + JSON.stringify(ev) + ')');
        if (!ev.some(e => e.ft === 'FT_GAVE')) f.push('Grub never handed the rations over (' + JSON.stringify(ev) + ')');
        const inv = T.of('inventory');
        if (!inv.after || rations(inv.after) !== had + 2) f.push('the rations not the character\'s again (' + (inv.after && rations(inv.after)) + ', ' + had + ' before)');
        if (dq0Rep(T.of('tell grub to fetch the anvil'), 'sway', {}).length) f.push('a thing not seen asked of the denizens');
        const gt = T.of('give the tinderbox to grub');   // (The gift the world's since one17c's, E_TASK TE_GIFT: no use for it, offered)
        if (!gt || !dq0Ev(gt, 'E_TASK', { te: 'TE_GIFT', how: 'GF_NOUSE' }).length) f.push('a beast taking a tinderbox (' + (gt && dq0Evs(gt)) + ')');
        const g = T.of('give 1 ration to grub');
        if (!g || !dq0Ev(g, 'E_TASK', { te: 'TE_GIFT', how: 'GF_OFFER' }).length) f.push('the ration not given (' + (g && dq0Evs(g)) + ')');
        if (!dq0Ev(g, 'E_TASK', { te: 'TE_FETCHED', ft: 'FT_ATE' }).length) f.push('the ration not taken and eaten (' + dq0Evs(g) + ')');   // (Food given eaten as it's taken, T3: FT_GOT till 2026-11-24, held for ever counted eaten)
        const inv2 = T.after(g, 'inventory');
        if (!inv2.after || rations(inv2.after) !== had + 1) f.push('the character\'s rations not one fewer (' + (inv2.after && rations(inv2.after)) + ')');
        sw(T.of('tell grub to follow me at 3 squares'), { kind: 'SW_ORDER', order: 'OR_FOLLOW', result: 'SR_OK' }, 'Grub not told to follow at a distance');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0fetchlid', near: ['denizens', 'gear'], what: 'Dingus Quest Zero\'s ally\'s errand to a chest\'s lid (the user\'s, 2026-11-16: every reader of a thing\'s place by its compartment, the errand\'s fetch among them; DECISIONS.md\'s "Compartments: the second stage"): dq0fetch\'s seed 21 rat befriended and named Grub, with a chest besides (dq0 -k): the chest set down, two rations put on its lid, the character two squares off and turned round; Grub told to fetch the rations: found where they lie (on the chest\'s lid, open to the hand, not in a thing closed), picked up and handed over (FT_TOOK, FT_GAVE), the rations the character\'s again',
      init: 't_rc', cycles: 1600e6,
      machine: { input: dq0Typed(dq0Game({ char: 'hmchar -q -s 5 -u feudal -c hunter -o /ram/a.hm', lines: ['echo ml ani 90 >> /ram/a.hm', 'dq0 -p t -s 21 -c /ram/a.hm -T -k chest',
        'befriend the rat', 'befriend the rat', 'name the rat grub', 'drop the chest', 'close the chest', 'put 2 rations on the chest', 'move east 2 squares', 'turn around',
        'tell grub to fetch the rations', 'wait', 'wait', 'inventory', 'quit', 'echo $status'] })) },
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'befriend the rat', n: 1, rig: RAT_WON }, { g: 1, line: 'befriend the rat', n: 2, call: COAXED(m) }]);   // (Seen as it's coaxed again: COAXED's, fix3)
      },
      expect: ['% echo $status'],
      check(m) {
        const T = dq0Turns(m), f = [];
        const { IC_MARK, CP_ON } = require('../../../games/dq0/hubgen.js').load().C;   // (items.h's)
        const p = T.of('put 2 rations on the chest').after, chest = p && p.items.find(i => i.name === 'chest');
        const on = p && chest ? p.items.filter(i => i.name === 'rations' && i.where === 'IW_ITEM' && i.x === chest.n) : [];
        if (on.length !== 1 || on[0].y !== (IC_MARK | CP_ON << 4 | 1)) f.push('the rations not on the chest\'s lid: ' + JSON.stringify(on));
        const fe = T.of('tell grub to fetch the rations');
        if (!dq0Rep(fe, 'sway', { kind: 'SW_ORDER', order: 'OR_FETCH', result: 'SR_OK' }).length) f.push('Grub not sent to fetch the rations (' + JSON.stringify(fe.replies.filter(r => r.req === 'sway')) + ')');
        const ev = T.filter(t => t.k >= fe.k).flatMap(t => dq0Ev(t, 'E_TASK', { te: 'TE_FETCHED' }));
        if (!ev.some(e => e.ft === 'FT_TOOK')) f.push('Grub never picked the rations up from the lid (' + JSON.stringify(ev) + ')');
        if (!ev.some(e => e.ft === 'FT_GAVE')) f.push('Grub never handed the rations over (' + JSON.stringify(ev) + ')');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0denlid', near: ['denizens', 'gear'], what: 'Dingus Quest Zero\'s denizen\'s opening of a lid tips off what lies on it (the user\'s, 2026-11-17: phase A\'s bugs, "a denizen opening a lid slides things off": the one function, the character\'s, things.c\'s slide, called from wfight.c\'s den_pry, untold as a denizen\'s opening is; dq0lidslide the character\'s): dq0robcoins\' bandits (seed 1, a case more, dq0 -k), the case set down, the pennies put in it, closed, the dagger put on its lid, the case taken up (no hand free: into the pack); a bandit put beside the character, engaged, the character senseless (dq0PcShock\'s): robbed, the robber goes through its things for its coins (den_pry: the case opened, a closed one, to get at them), the dagger slid off the lid onto the floor where the character lies (a carried box\'s, the character\'s square), the pennies taken, the case left open in the pack',
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k case -S /ram/s.sc',
        'drop the case', 'put the pennies in the case', 'close the case', 'put the dagger on the case', 'take the case', 'i', 'wait', 'wait', 'i', 'quit',
        'echo $status'] })) },
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, name: 'bandit', beside: 'face', engage: true }, { g: 1, line: 'wait', n: 1, call: () => dq0PcShock(m, 3000) }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out);
        const { IC_MARK, CP_ON } = require('../../../games/dq0/hubgen.js').load().C;   // (items.h's)
        const [i1, i2] = T.filter(t => t.line === 'i'), p = i1 && i1.after, box = p && p.items.find(i => i.name === 'case');
        const dg = p && box ? p.items.filter(i => i.name === 'dagger' && i.where === 'IW_ITEM' && i.x === box.n) : [];
        if (!box || !dq0Carried(p).includes(box) || !(box.shut & 1)) return ['the case not carried, closed: ' + JSON.stringify(box)];
        if (dg.length !== 1 || dg[0].y !== (IC_MARK | CP_ON << 4 | 1)) return ['the dagger not on the case\'s lid: ' + JSON.stringify(dg)];
        if (!p.items.some(i => i.name === 'pennies' && i.where === 'IW_ITEM' && i.x === box.n)) return ['the pennies not in the case'];
        if (!/goes through your things/.test(s)) f.push('not robbed');
        const q = i2 && i2.after, b2 = q && q.items.find(i => i.n === box.n), d2 = q && q.items.find(i => i.n === dg[0].n);
        if (!q || q.items.some(i => i.name === 'pennies' && dq0Carried(q).includes(i))) f.push('robbed, its pennies left on it');
        if (!b2 || (b2.shut & 1)) f.push('the case not opened for the coins in it: ' + JSON.stringify(b2));
        if (!d2 || d2.where !== 'IW_SQUARE' || d2.x !== q.pc.x || d2.y !== q.pc.y) f.push('the dagger not slid off the lid onto the floor where the character lies: ' + JSON.stringify(d2));
        if (/From the lid/.test(s.slice(s.indexOf('> wait')))) f.push('a denizen\'s opening told as the character\'s');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0actlid', meaning: true, near: ['denizens', 'gear'], what: "Dingus Quest Zero's act table (GAME-CRITIQUE.md's E6, ONE-PATH.md's 2.1: the one-path plan's stage 1, 2026-11-19, games/dq0w/acts.txt): a lid's lock forced by the character and by a denizen by the same row and the same senders: at seed 1 (dq0denlid's bandits and case, dq0 -k), the case set down, its lock (its own, kinds.c's) locked (its record's shut poked as 'force the case' is typed: no key to it), forced by the character (a long task, ten seconds: its noise the lidforce row's, loud, E_NOISE NZ_WORK where it stands; its test the referee's P_FORCE, its steps by the case's make, wood or not, how well made); the case made whole again, opened, the pennies put in it, closed, locked again (poked as 'take the case' is typed), taken up (into the pack); a bandit put beside the character, engaged, the character senseless (dq0PcShock's): its robber goes through its things and gets at the coins in the locked case (wfight.c's den_pry: no key of its own, forced, its long task's, the lid deed's, its test at its end: a wait more for it, one7's, 2026-11-28; told robbed only if it took something) by the same row (its noise the lidforce row's, E_DEN DE_PRIES, as loud) and the same test (P_FORCE, its own sheet's, at the same steps for the same case)",
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k case -S /ram/s.sc',
        'drop the case', 'force the case', 'open the case', 'put the pennies in the case', 'close the case', 'take the case', 'i', 'wait', 'wait', 'wait', 'i', 'quit',
        'echo $status'] })) },
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, name: 'bandit', beside: 'face', engage: true }, { g: 1, line: 'wait', n: 1, call: () => dq0PcShock(m, 3000) },
          { g: 1, line: 'wait', n: 1, call: (h, L, K) => dq0NoPicks(m) }]);   // (No robber's lockpicks: it forces the case, the test's act, not
                                                //   picks it, a bandit's purse's since 2026-11-21: dq0parlid's)
        const a = m.acia, read = a.read, IS_CLOSED = 1, IS_LOCKED = 2, IS_LOCK = 4;
        const shut = { 'force the case': IS_CLOSED | IS_LOCK | IS_LOCKED, 'open the case': IS_CLOSED, 'take the case': IS_CLOSED | IS_LOCK | IS_LOCKED };
        let typed = '';
        m.locked = [];
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (shut[typed] !== undefined && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L, K) => {   // (The case's lock: its record's shut, the item store's)
                const per = Math.floor(0x2000 / L.itemSize);
                for (let i = 1; i < L.nitems; i++) {
                  const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize;
                  if (b && b[o + L.iKind] === K.KI_CASE) { b[o + L.iShut] = shut[typed]; m.locked.push(typed); break; }   // (The kit's: the first made)
                }
              }, null, 'the case\'s lock', true);
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), A = dq0Acts(), { K } = m.dq0.layout();
        if (m.locked.length !== 3) return ['the case not given its lock as the lines were typed: ' + JSON.stringify(m.locked)];
        const fc = T.of('force the case'), all = T.flatMap(t => t.replies).filter(q => q.kind === K.RS_TEST && q.a === A.lidforce.p);
        const mine = all.filter(q => q.actor === 0), theirs = all.filter(q => q.actor > 0);
        if (!dq0Ev(T.and(fc), 'E_NOISE', { a: A.lidforce.loud, b: A.lidforce.nz }).length) f.push('the character\'s forcing made no noise by its row (E_NOISE ' + A.lidforce.loud + ', ' + A.lidforce.nz + '): ' + dq0Evs(fc));
        if (!mine.length) f.push('the character\'s forcing not tested (RS_TEST P_FORCE, actor 0)');
        const pries = T.flatMap(t => t.dens).filter(e => e.kind === 'E_DEN' && e.a === A.lidforce.de);
        if (!pries.length) f.push('the robber never forced the case (E_DEN DE_PRIES)');
        for (const e of pries) if (e.b !== A.lidforce.loud) f.push('the robber\'s forcing not by its row: loud ' + e.b + ' not ' + A.lidforce.loud);
        if (!theirs.length) f.push('the robber\'s forcing not tested by its own sheet (RS_TEST P_FORCE, its actor)');
        if (mine.length && theirs.length && mine[0].steps !== theirs[0].steps) f.push('the same case forced at different steps: the character\'s ' + mine[0].steps + ', the robber\'s ' + theirs[0].steps);
        this.notes = ['steps ' + (mine[0] && mine[0].steps) + ' ' + (theirs[0] && theirs[0].steps) + '; the robber\'s forcing ' + (theirs[0] && theirs[0].grade > 0 ? 'burst it' : 'held')];
        if (f.length) f.push(s.slice(s.indexOf('> force the case'), s.indexOf('> force the case') + 2500));
        return f;
      },
      sdcard: true
    },
    {
      // (Search and hide, every actor's: the one-path plan's stage 2, 2026-11-21, ONE-PATH.md's 2.1 and 2.7)
      name: 'dq0srchact', outfit: true, meaning: true, near: ['denizens', 'senses'], what: "Dingus Quest Zero's search, every actor's by the same code (ONE-PATH.md's 2.1 and 2.7: the one-path plan's stage 2, 2026-11-21; the user's, 2026-11-17: \"searching is anyone's\", \"a denizen's search seen or heard is told as the character's is\"): at seed 1 (dq0denfound's wary bandits, the start's cell lit by its sconce) the crowns hidden at the character's feet and made unknown, their hiding 2, and the cell's door made secret (its portal's state, PS_HIDDEN), both poked: the character's search about it (a minute, the act table's search row; no noise of its own but its busy noise, the row's loudness; the referee's P_SEARCH, actor 0, the door at 0 steps, the crowns at -2: wtrap.c's and things.c's tests); and the same scene, the character gone out through the door, shut, its torch out (dq0denfound's game 5), a bandit put on the crowns' square, hostile, drawn on to where it last sensed the character there: its own search, the character's (wsearch.c's den_search: its minute on its ready, told E_DEN DE_SEARCHES at the row's loudness; wtrap.c's search of the door by its own sight and its own sheet, the crowns by the same test, at the same steps); each find found as its test says (the door's PORTAL_STATE no longer hidden, handled (PP_KNOWN) by the character's find; the crowns known to the character, or uncovered by the bandit)",
      init: 't_rc', cycles: 4000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'mkdir /ram/h', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'cp /ram/g/theme.txt /ram/h/theme.txt',
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k crowns -S /ram/s.sc', 'hide the crowns', 'look', 'search', 'quit',
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -k crowns -S /ram/s.sc',
        'hide the crowns', 'close the door', 'open the door', 'go through it', 'turn around', 'close the door ahead', 'put out the torch', 'turn around', 'go left', 'hide',
        'wait', 'wait 1 minute', 'wait 1 minute', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        const lbl = () => fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
        const S = m.srch = { door: {}, hid: {}, put: null, ready: [] };
        const u16 = (h, o) => h[o] | h[o + 1] << 8;
        // (The crowns at the character's feet unknown, hidden at 2; the door it faces kept to be made secret: game g's)
        const scene = g => (h, L, K) => {
          const x = u16(h, L.pcX), y = u16(h, L.pcY), sn = h[L.pcSn], per = Math.floor(0x2000 / L.itemSize);
          S.hid[g] = [x, y, sn];
          for (let i = 1; i < L.nitems; i++) {
            const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize;
            if (b && b[o + L.iKind] === K.KI_CROWNS && b[o + L.iWhere] === K.IW_SQUARE && b[o + L.iSn] === sn && u16(b, o + L.iX) === x && u16(b, o + L.iY) === y) {
              b[o + L.iFlags] = b[o + L.iFlags] & ~0x20 | DQ0_I.HIDDEN; b[o + L.iHide] = 2; S.hid[g].push(i);
            }
          }
          for (let j = -3; j <= 3; j++) for (let i = -3; i <= 3; i++) {   // (The cell's door within a search's reach: seed 1's, two
            const p = i * i + j * j < 19 && !S.door[g] && dq0Portal(m, sn, x + i, y + j);   //   squares south of the start)
            if (p && p.kind === 0) S.door[g] = { x: x + i, y: y + j, sn };
          }
        };
        const secret = g => {
          const d = S.door[g], p = d && dq0Portal(m, d.sn, d.x, d.y);
          if (!p) return;
          p.b[p.state] |= 0x20; d.made = 1;
          // (Its change record too, as kept once the character's shut and opened it (game 2's), dice2: else the record, the
          // check's, said it found whatever the bandit's test (passed at -R 17: since the keyed dice, a failure))
          const { L, K } = m.dq0.layout(), wb = m.dq0.bank(L.worldBank), per = Math.floor(0x2000 / L.chPage), u16 = (b, o) => b[o] | b[o + 1] << 8;
          for (let q = 0; wb && q < L.ncpages; q++) {
            const c = L.wCpage + q * L.cpSize, b = wb[c + L.cpUsed] ? m.dq0.bank(L.chBank0 + Math.floor(q / per)) : null;
            for (let i = 0; b && i < wb[c + L.cpN]; i++) {
              const o = (q % per) * L.chPage + i * L.chSize;
              if (b[o + L.chLink] === K.PORTAL_STATE && b[o + L.chSn] === d.sn && u16(b, o + L.chX) === d.x && u16(b, o + L.chY) === d.y) b[o + L.chTile] |= 0x20;
            }
          }
        };
        // (Game 2's: a bandit on the crowns' square, hostile, drawn on to it: where it last sensed the character, dq0denfound's)
        const searcher = (h, L, K, at, named) => {
          const H = S.hid[2];
          if (!H) return;
          secret(2);
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
          if (k === undefined) return;
          dq0Alone(m, h, L, K, at, k);
          const sn = h[L.pcSn], o = at(k), R = dq0Rec(m), q = R.at(h[o + L.aDen]), w16 = (a, v) => { h[a] = v & 255; h[a + 1] = v >> 8 & 255; };
          w16(o + L.aX, H[0]); w16(o + L.aY, H[1]); h[o + L.aSn] = sn; h[o + L.aDoing] = 0; h[o + L.aState] = 1; h[o + L.aPos] = K.POS_STANDING;
          for (let i = 0; i < 4; i++) h[o + L.aReady + i] = h[L.hubNow + i];
          R.mem[q + R.X] = H[0] & 255; R.mem[q + R.X + 1] = H[0] >> 8; R.mem[q + R.Y] = H[1] & 255; R.mem[q + R.Y + 1] = H[1] >> 8; R.mem[q + R.SN] = sn;
          h[o + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_HOSTILE;
          const ad = dq0Ad(lbl()), ram = dq0LaterRam(m);
          ram[ad('aloot') + k] = ram[ad('now') + 1];
          ram[ad('drawn') + k] = 8; ram[ad('sres') + k] = 0; ram[ad('asrch') + k] = 0;
          ram[ad('lsx') + 2 * k] = H[0] & 255; ram[ad('lsx') + 2 * k + 1] = H[0] >> 8;
          ram[ad('lsy') + 2 * k] = H[1] & 255; ram[ad('lsy') + 2 * k + 1] = H[1] >> 8;
          const al = ((h[L.hubNow] | h[L.hubNow + 1] << 8 | h[L.hubNow + 2] << 16 | h[L.hubNow + 3] << 24) >>> 0) + 300;   // (Still a while, a
          for (let i = 0; i < 4; i++) ram[ad('alert') + 4 * k + i] = al >>> (8 * i) & 255;   //   noise heard, dice2: so it searches there at once, not a
          h[L.denSeq] = h[L.denSeq] + 1 & 255;                                                //   coarse move off first, unseen, since the keyed dice)
          S.put = { k, at: [H[0], H[1]] };
          S.world = h[12 + 1];                  // (The world's task and an actor's ready's offset: its search's start, below)
          S.rd = L.aReady;
        };
        // (The bandit's ready as each line's typed after it's put: its minute's search on it)
        const ready = (h, L) => { if (S.put) { const o = L.actor + S.put.k * L.actorSize + L.aReady; S.ready.push((h[o] | h[o + 1] << 8 | h[o + 2] << 16 | h[o + 3] << 24) >>> 0); } };
        dq0Scene(m, [{ g: 1, line: 'look', n: 1, call: (h, L, K) => { scene(1)(h, L, K); secret(1); } },
          { g: 2, line: 'close the door', n: 1, call: scene(2) }, { g: 2, line: 'wait', n: 1, call: searcher },
          { g: 2, line: 'go left', n: 1, call: (h, L, K, at) => dq0Alone(m, h, L, K, at, []) },   // (The guardroom's bandits sent off as it crosses to the
          //   chest to hide, dice2: since the minds' keyed decisions one stood in its way, watching it)
          { g: 2, line: 'wait 1 minute', n: 1, call: ready }, { g: 2, line: 'wait 1 minute', n: 2, call: ready }, { g: 2, line: 'wait', n: 2, call: ready }]);
        // (Its search's real start and end: its ready as the world takes the search up and as it's done, the body's copy
        // (bd, bk) as its stub den_search is entered, the bandit's own, and as that call returns to its caller (its return
        // address, the stack as it was); the minds' catch-up can have it begin before the moment it's told, and what it
        // does after (its finds taken up) is its own time: the user's, 2026-11-24, build2's question 11)
        const lbw = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0w', 'dq0w.lbl'), 'latin1');
        const lw = n => parseInt(new RegExp('^al ([0-9A-F]+) \\._' + n + '$', 'm').exec(lbw)[1], 16), DS = lw('den_search'), BD = lw('bd'), BK = lw('bk');
        const cpu = m.cpu, step = cpu.step.bind(cpu), rdy = r => { const o = BD + S.rd; return (r[o] | r[o + 1] << 8 | r[o + 2] << 16 | r[o + 3] << 24) >>> 0; };
        let back = null;
        cpu.step = v => {
          if (S.put && S.ended === undefined && m.T === S.world) {
            const r = m.taskRam[S.world];
            if (!back && cpu.PC === DS && r[BK] === S.put.k) {
              S.began = rdy(r);
              back = { pc: (r[0x100 + ((cpu.S + 1) & 0xFF)] | r[0x100 + ((cpu.S + 2) & 0xFF)] << 8) + 1, s: (cpu.S + 2) & 0xFF };
            } else if (back && cpu.PC === back.pc && cpu.S === back.s) {
              S.ended = rdy(r);
            }
          }
          return step(v);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], A = dq0Acts(), { K } = m.dq0.layout(), S = m.srch, s = dq0Prose(out);
        if (!S.door[1] || !S.door[1].made || S.hid[1].length < 4 || !S.door[2] || !S.door[2].made || !S.hid[2] || S.hid[2].length < 4 || !S.put) return ['the scenes not set: ' + JSON.stringify(S)];
        const se = T.of('search'), q1 = T.of('quit'), q2 = T.of('quit', q1.k + 1), w0 = T.of('wait', q1.k + 1);
        const tests = list => list.filter(q => q.kind === K.RS_TEST && q.a === A.search.p);
        const mine = tests(se.replies).filter(q => q.actor === 0), theirs = tests(T.filter(t => t.k >= w0.k && t.k <= q2.k).flatMap(t => t.replies)).filter(q => q.actor === S.put.k + 1);
        const at = (list, st) => list.filter(q => q.steps === st);
        // (Its test: the same purpose, the same steps for the same door and the same crowns)
        if (!at(mine, 0).length) f.push('the character\'s search not testing the secret door at 0 steps: ' + JSON.stringify(mine.map(q => [q.steps, q.grade])));
        if (!at(mine, -2).length) f.push('the character\'s search not testing the crowns at -2 steps: ' + JSON.stringify(mine.map(q => [q.steps, q.grade])));
        if (!at(theirs, 0).length) f.push('the bandit\'s search not testing the secret door at 0 steps (its own sheet): ' + JSON.stringify(theirs.map(q => [q.steps, q.grade])));
        if (!at(theirs, -2).length) f.push('the bandit\'s search not testing the crowns at -2 steps (its own sheet): ' + JSON.stringify(theirs.map(q => [q.steps, q.grade])));
        // (Its time: the row's minute, the character's clock and the bandit's ready)
        const took = se.at && se.after ? se.after.now - se.at.now : -1;
        if (took !== A.search.t) f.push('the character\'s search not the row\'s minute: ' + took);
        const de = T.flatMap(t => t.dens).filter(e => e.kind === 'E_DEN' && e.a === A.search.de && e.who === S.put.k + 1);
        if (de.length !== 1) f.push('the bandit\'s search not told once (E_DEN DE_SEARCHES): ' + de.length);
        else {
          if (de[0].b !== A.search.loud) f.push('the bandit\'s search not as loud as the row: ' + de[0].b);
          if (S.began === undefined || S.ended === undefined) f.push('the bandit\'s search never taken up and done by the world (den_search): ' + JSON.stringify([S.began, S.ended]));
          else if (S.ended !== S.began + A.search.t)        // (Its minute from its real start, exactly: the user's, 2026-11-24;
            f.push('the bandit not busy exactly the row\'s minute from its search\'s start (' + S.began + ' to ' + S.ended + ', told at ' + de[0].t + ')');   //   the told moment before)
          if (S.ended !== undefined && (!S.ready.length || S.ready[0] < S.ended)) f.push('the bandit\'s ready after its search less than as the search ended: ' + JSON.stringify([S.ended, S.ready]));
          S.told = de[0].t;
        }
        // (Its noise: the character's none of its own (its busy noise, the senses', the row's loudness: 2); the bandit's told)
        if (A.search.nz !== 0xFF || A.search.loud !== 2) f.push('the search row not the character\'s busy noise: ' + JSON.stringify(A.search));
        if (dq0Ev(se, 'E_NOISE', {}).length) f.push('the character\'s search made an event\'s noise: ' + dq0Evs(se));
        // (Its effect, as each test went: the door no longer secret, the crowns found)
        const rec = (t, d) => t.at && t.at.changes.find(c => c.what === 'PORTAL_STATE' && c.x === d.x && c.y === d.y);
        const ok = list => list.some(q => q.grade > 0 && !q.result);
        for (const [who, list, t, d] of [['the character', at(mine, 0), q1, S.door[1]], ['the bandit', at(theirs, 0), q2, S.door[2]]]) {
          const r = rec(t, d), open = r && !(r.tile & 0x20);
          if (ok(list) !== !!open) f.push(who + '\'s door test ' + JSON.stringify(list.map(q => [q.grade, q.result])) + ' but the door ' + (open ? 'found' : 'still secret') + ': ' + JSON.stringify(r));
          if (r && open && who === 'the character' && !(r.elev & 0x80)) f.push(who + '\'s find of the door not handled as its own (PP_KNOWN): ' + JSON.stringify(r));
        }
        if (ok(at(mine, 0)) !== !!dq0Ev(se, 'E_PORTAL', { po: 'PO_FOUND' }).length) f.push('the character\'s door find not told as its test went: ' + dq0Evs(se));
        const cr = (t, n) => t.at && t.at.items.find(i => i.n === n);
        const c1 = cr(q1, S.hid[1][3]), c2 = cr(q2, S.hid[2][3]);
        if (ok(at(mine, -2)) !== !!(c1 && (c1.flags & 0x20))) f.push('the character\'s crowns test ' + JSON.stringify(at(mine, -2).map(q => q.grade)) + ' but the crowns ' + JSON.stringify(c1));
        if (ok(at(theirs, -2)) !== !!(c2 && !(c2.where === 'IW_SQUARE' && (c2.flags & DQ0_I.HIDDEN)))) f.push('the bandit\'s crowns test ' + JSON.stringify(at(theirs, -2).map(q => q.grade)) + ' but the crowns ' + JSON.stringify(c2));
        this.notes = ['door ' + JSON.stringify([at(mine, 0).map(q => q.grade), at(theirs, 0).map(q => q.grade)]) + ', crowns ' + JSON.stringify([at(mine, -2).map(q => q.grade), at(theirs, -2).map(q => q.grade)]),
          'the bandit\'s crowns at the end ' + JSON.stringify(c2 && [c2.where, c2.flags]),
          'the bandit\'s search: begun ' + S.began + ', done ' + S.ended + ', told at ' + S.told + ', its ready at the next line ' + S.ready[0]];
        if (f.length) f.push(s.slice(s.indexOf('> search'), s.indexOf('> search') + 600));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0hideact', outfit: true, near: ['denizens', 'gear'], what: "Dingus Quest Zero's hiding a thing, every actor's by the same code (ONE-PATH.md's 2.1 and 2.7: the one-path plan's stage 2, 2026-11-21; the audit's C14): the act table's conceal row, its minute and its test (the referee's P_CONCEAL, its steps the row's), its grade the hiding's steps (12, 6, 2, at a critical failure 0: acts.h's HIDE_OF): at seed 1 the crowns hidden by the character (\"hide the crowns\": actor 0, its clock a minute on, the crowns hidden and known, their hiding by the grade); and a tribe of brown orcs (dq0hoard's second game: seed 1, south of the start, a brown orc keeps its things hidden), the character knocked senseless and robbed by one, the takings hidden at its home (RB_HIDE) by its own test (its actor's, its sheet's), the same row's steps, its minute on its ready, each thing's hiding by its grade (a fixed 1 before, with no test and no time)",
      init: 't_rc', cycles: 4000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['echo ml dge 5 >> /ram/c.hm', 'echo ml una 5 >> /ram/c.hm',
        'echo ml dag 5 >> /ram/c.hm', 'mkdir /ram/g', 'mkdir /ram/h', "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'echo hour 128 >> /ram/s.sc',
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k crowns -S /ram/s.sc', 'hide the crowns', 'quit',
        "echo 'faction | Tribe | hyeka | 0-0 | 96 | - | 0 | h | -' > /ram/h/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -k dagger -S /ram/s.sc',
        'defend none', 'hold the dagger', 'open the door', 's 3', ...Array(22).fill('wait'), 'wait 1 minute', 'wait 1 minute', 'quit', 'echo $status'] })) },   // (Two
                                                // minutes more: the robber carries its takings home, hidden there as it gets there, the user's C10, 2026-11-23;
                                                // 22 waits, 20 before dice2: the orc comes on two waits later)
      start(m) {
        dq0Scene(m, [{ g: 2, line: 'wait 1 minute', n: 1, call: robberHome(m) }]);   // (Its way home clear: robberHome's, dice2)
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], A = dq0Acts(), { K } = m.dq0.layout();
        const HIDE_OF = g => g === 2 ? 12 : g === 1 ? 6 : g === -1 ? 2 : 0;   // (acts.h's: G_WELL, G_PASS, G_FAIL, G_BADLY)
        const conceal = list => list.filter(q => q.kind === K.RS_TEST && q.a === A.conceal.p);
        const hc = T.of('hide the crowns'), q1 = T.of('quit');
        const mine = conceal(hc.replies);
        if (mine.length !== 1 || mine[0].actor !== 0 || mine[0].steps !== A.conceal.s) f.push('the character\'s hiding not the row\'s test (P_CONCEAL, actor 0, ' + A.conceal.s + ' steps): ' + JSON.stringify(mine.map(q => [q.actor, q.steps])));
        const took = hc.at && hc.after ? hc.after.now - hc.at.now : -1;
        if (took !== A.conceal.t) f.push('the character\'s hiding not the row\'s minute: ' + took);
        const c1 = q1.at && q1.at.items.find(i => i.name === 'crowns' && i.where === 'IW_SQUARE');
        if (!c1 || !(c1.flags & DQ0_I.HIDDEN) || !(c1.flags & 0x20) || (mine[0] && c1.hide !== HIDE_OF(mine[0].grade))) f.push('the crowns not hidden, known, their hiding by the grade: ' + JSON.stringify(c1) + ' ' + JSON.stringify(mine.map(q => q.grade)));
        const h2 = T.of('hold the dagger', q1.k + 1), q2 = T.of('quit', h2.k + 1);
        if (!h2.after || !q2.at) return [...f, 'the second game not played'];
        const robs = T.filter(t => t.k > h2.k).flatMap(t => dq0Ev(t, 'E_TASK', { te: 'TE_ROBBED' }));
        if (robs.length !== 1) return [...f, 'the second game: not robbed once: ' + robs.length];
        const by = robs[0].by + 1, theirs = conceal(T.filter(t => t.k > h2.k).flatMap(t => t.replies)).filter(q => q.actor === by);   // (E_TASK's by: its entry; an actor's, plus 1)
        if (theirs.length !== 1 || theirs[0].steps !== A.conceal.s) f.push('the robber\'s stash not hidden by the row\'s test (P_CONCEAL, its actor, ' + A.conceal.s + ' steps): ' + JSON.stringify(theirs.map(q => [q.actor, q.steps])));
        const b2 = dq0Carried(h2.after), taken = [dq0Named(b2, 'dagger')[0], dq0Named(b2, 'pennies')[0]].filter(Boolean), by2 = new Map(q2.at.items.map(i => [i.n, i]));
        for (const t of taken) {
          const i = by2.get(t.n);
          if (!i || i.where !== 'IW_SQUARE' || !(i.flags & DQ0_I.HIDDEN) || (theirs[0] && i.hide !== HIDE_OF(theirs[0].grade))) f.push('the ' + t.name + ' not hidden at the robber\'s home by its grade: ' + JSON.stringify(i) + ' ' + JSON.stringify(theirs.map(q => q.grade)));
        }
        // (Its minute on the robber's ready, as it hides them at its home, come there with them (the user's C10,
        //   2026-11-23: carried home): its next doing told no sooner)
        const sq = taken.map(t => by2.get(t.n)).find(i => i && i.where === 'IW_SQUARE'), mv = T.flatMap(t => t.dens).filter(e => e.who === by && e.t > robs[0].t);
        const near = sq ? mv.filter(e => (e.de === 'DE_MOVED' || e.de === 'DE_NOISE') && Math.abs(e.sx - sq.x) <= 1 && Math.abs(e.sy - sq.y) <= 1) : [];
        const next = e => mv.find(x => x.t > e.t && x.de !== 'DE_NOTICED' && x.de !== 'DE_LOST'), hid = near.find(e => !next(e) || next(e).t >= e.t + A.conceal.t);   // (Its step home, then its minute: its next doing, not what it notices)
        if (sq && !near.length) f.push('the robber never come home with its takings: ' + JSON.stringify(mv.slice(0, 6)));
        else if (sq && !hid) f.push('the robber about again within its minute\'s hiding: ' + JSON.stringify(near.map(e => [e.t, next(e) && next(e).t])));
        this.notes = ['grades ' + JSON.stringify([mine.map(q => q.grade), theirs.map(q => q.grade)])];
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0sniffact', near: ['denizens', 'senses'], what: "Dingus Quest Zero's sniff, every actor's by the same rule (ONE-PATH.md's 2.1 and 2.7, the one-path plan's stage 2, 2026-11-21: \"sniff\" and \"track\" for anyone, the audit's M1 and M2): the act table's sniff row, its three seconds and its test (the referee's P_NOTICE_SMELL), its steps by the clearest scent's strength (trace.h's TRACE_STEPS: twice its points less 6, -8 to 6), the character's and a hunter's by smell alike: dq0scent's scene (seed 3, the theme's hostile giant rats, a keen nose, held beside the squares the character walks out through the doorway and round the corner, its torch put out, five minutes there): the rats let go on its trail sniff the traces' store as their journal's trail runs out (wtrscent.c's, a store sniff each ten seconds at most: their test by their own sheets, its time on their ready, a critical failure the trail lost), and the character's own sniff at the end (\"sniff\": its test, actor 0, the turn three seconds)",
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'cp /sd/0/games/lib/dq0/inhabit.txt /ram/g/theme.txt', 'echo ml clu 60 >> /ram/c.hm',
        'dq0 -p t -s 3 -c /ram/c.hm -T -d /ram/g', 'step west', 's', 'go west', 'go west', 'douse the lit torch', ...Array(5).fill('wait 1 minute'), 'sniff', 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      start(m) {      // (dq0scent's scene: the rats put in the room beside its trail and held, till it's round the corner)
        const hold = (h, L) => { const now = h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16, t = now + 900; for (let k = 0; k < L.nactors; k++) { const o = L.actor + k * L.actorSize + L.aReady; if (h[L.actor + k * L.actorSize + L.aName]) { h[o] = t & 255; h[o + 1] = t >> 8 & 255; h[o + 2] = t >> 16 & 255; h[o + 3] = 0; } } };
        const room = sq => (h, L) => { const R = dq0Rec(m); let n = 0; for (let k = 0; k < L.nactors; k++) if (h[L.actor + k * L.actorSize + L.aName]) { const a = L.actor + k * L.actorSize, o = R.at(h[a + L.aDen]), [x, y] = sq[n++ & 3]; h[a + L.aX] = R.mem[o + R.X] = x & 255; h[a + L.aX + 1] = R.mem[o + R.X + 1] = x >> 8; h[a + L.aY] = R.mem[o + R.Y] = y & 255; h[a + L.aY + 1] = R.mem[o + R.Y + 1] = y >> 8; } h[L.denSeq] = h[L.denSeq] + 1 & 255; hold(h, L); };
        dq0Scene(m, [{ g: 1, line: 'step west', n: 1, call: room([[32722, 32721], [32722, 32722], [32721, 32721], [32721, 32722]]) },
          ...['douse the lit torch', 's', 'go west'].map(line => ({ g: 1, line, n: 1, call: hold })), { g: 1, line: 'go west', n: 2, call: hold }]);
      },
      check(m) {
        const T = dq0Turns(m), f = [], A = dq0Acts(), { K } = m.dq0.layout();
        const sniffs = list => list.filter(q => q.kind === K.RS_TEST && q.a === A.sniff.p);
        const rule = q => q.steps >= -8 && q.steps <= 6 && !((q.steps - A.sniff.s) & 1);   // (Twice the points less 6, -8 to 6: even)
        const sn = T.of('sniff'), mine = sniffs(sn.replies).filter(q => q.actor === 0);
        if (mine.length !== 1) f.push('the character\'s sniff not tested once (P_NOTICE_SMELL, actor 0): ' + JSON.stringify(sniffs(sn.replies)));
        else if (!rule(mine[0])) f.push('the character\'s sniff not at the strength\'s steps: ' + mine[0].steps);
        const took = sn.at && sn.after ? sn.after.now - sn.at.now : -1;
        if (took !== A.sniff.t) f.push('the character\'s sniff not the row\'s three seconds: ' + took);
        const rats = sniffs(T.flatMap(t => t.replies)).filter(q => q.actor > 0);
        if (!rats.length) f.push('no rat\'s store sniff tested by its own sheet (P_NOTICE_SMELL, its actor)');
        const bad = rats.filter(q => !rule(q));
        if (bad.length) f.push('a rat\'s sniff not at the strength\'s steps: ' + JSON.stringify(bad.map(q => [q.actor, q.steps])));
        this.notes = ['the character ' + JSON.stringify(mine.map(q => [q.steps, q.grade])) + ', the rats ' + JSON.stringify(rats.map(q => [q.actor, q.steps, q.grade]))];
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0parlid', meaning: true, near: ['denizens', 'gear'], what: "Dingus Quest Zero's one path for every actor, closures (ONE-PATH.md's stage 2, 2026-11-21: the act audit's G-8, a denizen picking a lid's lock): a lid's lock picked by the character and by a robber by the same row and the same test: at seed 1 (dq0actlid's bandits and case, dq0 -k with lockpicks), the case set down, its own lock locked (its record's shut poked as 'unlock the case' is typed: no key to it, so picked), picked by the character (a long task, a minute: its noise the lidpick row's, quiet, E_NOISE NZ_CLICK where it stands; its test the referee's P_PICKLOCK, its steps by the case's make); the case opened, the pennies put in it, closed, locked again (poked as 'take the case' is typed), taken up; a bandit put beside the character, engaged, the character senseless (dq0PcShock's): its robber goes through its things and gets at the coins in the locked case with its own lockpicks (a bandit's purse's, outfits.txt; wfight.c's den_pry: its key, else its lockpicks, else forced) by the same row (E_DEN DE_PICKING, as quiet) and the same test (P_PICKLOCK, its own sheet's, at the same steps for the same case)",
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k case,lockpicks -S /ram/s.sc',
        'drop the case', 'unlock the case', 'open the case', 'put the pennies in the case', 'close the case', 'take the case', 'i', 'wait', 'wait', 'i', 'quit',
        'echo $status'] })) },
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, name: 'bandit', beside: 'face', engage: true }, { g: 1, line: 'wait', n: 1, call: () => dq0PcShock(m, 3000) }, { g: 1, line: 'wait', n: 1, call: (h, L, K, at, named) => {   // (The character's lockpicks the robber's own,
            const per = Math.floor(0x2000 / L.itemSize), k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');   //   its things': its purse's
            const did = k === undefined ? 0 : h[at(k) + L.aDid] | h[at(k) + L.aDid + 1] << 8;   //   lockpicks, a bandit's, not always made by then)
            for (let i = 1; did && i < L.nitems; i++) {
              const b = m.dq0.bank(L.item0 + Math.floor(i / per)), q = (i % per) * L.itemSize;
              if (b && b[q + L.iKind] === K.KI_LOCKPICKS && b[q + L.iWhere] === K.IW_ACTOR) { b[q + L.iWhere] = K.IW_DEN; b[q + L.iOwner] = did & 255; b[q + L.iHide] = did >> 8; m.robPicks = i; }
            }
          } }]);
        const a = m.acia, read = a.read, IS_CLOSED = 1, IS_LOCKED = 2, IS_LOCK = 4;
        const shut = { 'unlock the case': IS_CLOSED | IS_LOCK | IS_LOCKED, 'open the case': IS_CLOSED, 'take the case': IS_CLOSED | IS_LOCK | IS_LOCKED };
        let typed = '';
        m.locked = [];
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (shut[typed] !== undefined && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L, K) => {   // (The case's lock: its record's shut, the item store's)
                const per = Math.floor(0x2000 / L.itemSize);
                for (let i = 1; i < L.nitems; i++) {
                  const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize;
                  if (b && b[o + L.iKind] === K.KI_CASE) { b[o + L.iShut] = shut[typed]; m.locked.push(typed); break; }   // (The kit's: the first made)
                }
              }, null, 'the case\'s lock', true);
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), A = dq0Acts(), { K } = m.dq0.layout();
        if (m.locked.length !== 3) return ['the case not given its lock as the lines were typed: ' + JSON.stringify(m.locked)];
        const u = T.of('unlock the case'), all = T.flatMap(t => t.replies).filter(q => q.kind === K.RS_TEST && q.a === A.lidpick.p);
        const mine = all.filter(q => q.actor === 0), theirs = all.filter(q => q.actor > 0);
        if (!dq0Ev(T.and(u), 'E_NOISE', { a: A.lidpick.loud, b: A.lidpick.nz }).length) f.push('the character\'s picking made no noise by its row (E_NOISE ' + A.lidpick.loud + ', ' + A.lidpick.nz + '): ' + dq0Evs(u));
        if (!mine.length) f.push('the character\'s picking not tested (RS_TEST P_PICKLOCK, actor 0)');
        const picks = T.flatMap(t => t.dens).filter(e => dq0Act(K, e) === dq0Told(A.lidpick));
        if (!picks.length) f.push('the robber never picked the case\'s lock (E_TASK:den LT_PICK)');
        for (const e of picks) if (e.b !== A.lidpick.loud) f.push('the robber\'s picking not by its row: loud ' + e.b + ' not ' + A.lidpick.loud);
        if (!theirs.length) f.push('the robber\'s picking not tested by its own sheet (RS_TEST P_PICKLOCK, its actor)');
        if (mine.length && theirs.length && mine[0].steps !== theirs[0].steps) f.push('the same case picked at different steps: the character\'s ' + mine[0].steps + ', the robber\'s ' + theirs[0].steps);
        if (!m.robPicks) f.push('the robber not given its lockpicks as the first wait was typed');
        this.notes = ['steps ' + (mine[0] && mine[0].steps) + ' ' + (theirs[0] && theirs[0].steps) + '; the robber\'s picking ' + (theirs[0] && theirs[0].grade > 0 ? 'opened it' : 'failed')];
        if (f.length) f.push(s.slice(s.indexOf('> unlock the case'), s.indexOf('> unlock the case') + 2500));
        return f;
      },
      sdcard: true
    },
    {
      // (A lock on a robbery's way a long task, every actor's: one7, 2026-11-28, WORLD-MODEL.md's Ti2)
      name: 'dq0robpicktask', meaning: true, near: ['denizens', 'gear'], what: "Dingus Quest Zero's robber's lock picked on its robbery's way its long task (one7's, 2026-11-28: the one-path rewrite's step 3, the lid deed; WORLD-MODEL.md's Ti2, long tasks one system for every actor, its slot the hub's dtask, DT_LID, broken off by a blow at it as a door's is): at seed 1 (dq0parlid's bandits, case and lockpicks), the pennies put in the case, closed, locked (its record's shut poked as 'take the case' is typed), taken up; a bandit put beside the character, engaged, its lockpicks the character's own, the character senseless (dq0PcShock's), its picking rigged to pass: its robber goes through its things and sets to picking the case's lock (E_DEN DE_PICKING, the referee asked as it begins: its tools), and nothing more then; a minute on, its picking done (P_PICKLOCK asked again: its test at its end), the robbery goes on: the lock picked, the pennies taken, the case left unlocked",
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k case,lockpicks -S /ram/s.sc',
        'drop the case', 'put the pennies in the case', 'close the case', 'take the case', 'wait', 'wait', 'wait 2 minutes', 'i', 'quit',
        'echo $status'] })) },
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, name: 'bandit', beside: 'face', engage: true }, { g: 1, line: 'wait', n: 1, call: () => dq0PcShock(m, 6000), rig: [{ kind: 'TEST', a: 'P_PICKLOCK', grade: 'pass' }] }, { g: 1, line: 'wait', n: 1, call: (h, L, K, at, named) => {   // (The character's lockpicks the robber's own: dq0parlid's)
            const per = Math.floor(0x2000 / L.itemSize), k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
            const did = k === undefined ? 0 : h[at(k) + L.aDid] | h[at(k) + L.aDid + 1] << 8;
            for (let i = 1; did && i < L.nitems; i++) {
              const b = m.dq0.bank(L.item0 + Math.floor(i / per)), q = (i % per) * L.itemSize;
              if (b && b[q + L.iKind] === K.KI_LOCKPICKS && b[q + L.iWhere] === K.IW_ACTOR) { b[q + L.iWhere] = K.IW_DEN; b[q + L.iOwner] = did & 255; b[q + L.iHide] = did >> 8; m.robPicks = i; }
            }
          } }]);
        const a = m.acia, read = a.read, IS_CLOSED = 1, IS_LOCKED = 2, IS_LOCK = 4;
        let typed = '';
        m.locked = 0;
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (typed === 'take the case' && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L, K) => {   // (The case's lock: its record's shut)
                const per = Math.floor(0x2000 / L.itemSize);
                for (let i = 1; i < L.nitems; i++) {
                  const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize;
                  if (b && b[o + L.iKind] === K.KI_CASE) { b[o + L.iShut] = IS_CLOSED | IS_LOCK | IS_LOCKED; m.locked++; break; }
                }
              }, null, 'the case\'s lock', true);
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), A = dq0Acts(), { K } = m.dq0.layout();
        if (m.locked !== 1) return ['the case not locked as it was taken up'];
        if (!m.robPicks) return ['the robber not given its lockpicks as the first wait was typed'];
        const w2 = T.of('wait 2 minutes'), robbed = T.filter(t => t.k >= 0 && t.k < w2.k && t.game === w2.game);
        const begun = robbed.flatMap(t => t.dens).filter(e => dq0Act(K, e) === dq0Told(A.lidpick));
        if (!begun.length) f.push('the robber never set to picking the case\'s lock (E_TASK:den LT_PICK)');
        const tests = t => t.replies.filter(q => q.kind === K.RS_TEST && q.a === A.lidpick.p && q.actor > 0);
        if (robbed.flatMap(tests).length !== 1) f.push('the robber\'s picking tested other than once as it began (its tools): ' + JSON.stringify(robbed.flatMap(tests)));
        if (!tests(w2).length) f.push('the robber\'s picking not tested at its end, a minute on');
        if (robbed.some(t => dq0Ev(t, 'E_TASK', { te: 'TE_ROBBED' }).length)) f.push('robbed of the pennies before its picking was done');
        const inv = T.of('i').after, box = inv && inv.items.find(i => i.name === 'case');
        if (!box || (box.shut & 2)) f.push('the case not unlocked by the robber\'s picking: ' + JSON.stringify(box));
        if (!inv || inv.items.some(i => i.name === 'pennies' && i.where === 'IW_ITEM' && box && i.x === box.n)) f.push('the pennies not taken from the case at its picking\'s end');
        if (f.length) f.push(s.slice(s.indexOf('> take the case'), s.indexOf('> take the case') + 2500));
        return f;
      },
      sdcard: true
    },
    {
      // (The character's robbery reaching through a lock as a robber's does: one-path.md 5's divergence 5, one7, 2026-11-28)
      name: 'dq0pcroblock', meaning: true, near: ['denizens', 'gear'], what: "Dingus Quest Zero's character robbing a denizen reaches through a lock as a robber does (one7's, 2026-11-28: the one-path rewrite's step 3, the lid deed, one-path.md 5's divergence 5, got_at's lock left shut before; WORLD-MODEL.md's Ti2, a lock picked on the way the robber's long task, its slot's): at seed 1 (dq0parlid's bandits, case and lockpicks) the pennies put in the case, closed; a bandit put beside the character, senseless, the case its own (carried, not held), locked (its record's shut poked), its picking rigged to pass: 'rob the bandit' sets the character to picking the case's lock with its own lockpicks (its long task: the lidpick row, a minute, the referee's P_PICKLOCK as it begins and at its end), and a minute on goes on with the robbery: the pennies the character's again, the case left unlocked on the bandit",
      init: 't_rc', cycles: 2600e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k case,lockpicks -S /ram/s.sc',
        'drop the case', 'put the pennies in the case', 'close the case', 'wait', 'rob the bandit', 'wait 2 minutes', 'i', 'quit', 'echo $status'] })) },
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, name: 'bandit', beside: 'face', senseless: 6000, rig: [{ kind: 'TEST', a: 'P_PICKLOCK', grade: 'pass' }] },
          { g: 1, line: 'wait', n: 1, call: (h, L, K, at, named) => {   // (The case the bandit's own, carried, locked)
            const per = Math.floor(0x2000 / L.itemSize), k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
            const did = k === undefined ? 0 : h[at(k) + L.aDid] | h[at(k) + L.aDid + 1] << 8;
            for (let i = 1; did && i < L.nitems; i++) {
              const b = m.dq0.bank(L.item0 + Math.floor(i / per)), q = (i % per) * L.itemSize;
              if (b && b[q + L.iKind] === K.KI_CASE) { b[q + L.iWhere] = K.IW_DEN; b[q + L.iOwner] = did & 255; b[q + L.iHide] = did >> 8; b[q + L.iFlags] &= ~6; b[q + L.iShut] = 1 | 2 | 4; m.boxed = i; break; }
            }
          } }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), A = dq0Acts(), { K } = m.dq0.layout();
        if (!m.boxed) return ['the case not made the bandit\'s'];
        const rb = T.of('rob the bandit'), w2 = T.of('wait 2 minutes');
        if (!/You set to picking/.test(s)) f.push('the character never set to picking the case\'s lock');
        const mine = t => t.replies.filter(q => q.kind === K.RS_TEST && q.a === A.lidpick.p && q.actor === 0);
        const both = [...mine(rb), ...mine(w2)];
        if (both.length !== 2) f.push('the character\'s picking not asked of the referee as it began and at its end: ' + JSON.stringify(both));
        if (rb.at && rb.after && rb.after.now - rb.at.now < A.lidpick.t) f.push('its robbery not its picking\'s minute more: ' + (rb.after.now - rb.at.now) + ' tenths');
        if (!dq0Ev(T.and(rb), 'E_NOISE', { a: A.lidpick.loud, b: A.lidpick.nz }).length) f.push('its picking made no noise by its row');
        const inv = T.of('i').after, box = inv && inv.items.find(i => i.n === m.boxed), pen = inv && inv.items.find(i => i.name === 'pennies');
        if (!box || (box.shut & 2)) f.push('the case not unlocked: ' + JSON.stringify(box));
        if (!pen || !dq0Carried(inv).includes(pen)) f.push('the pennies not the character\'s again: ' + JSON.stringify(pen));
        if (f.length) f.push(s.slice(s.indexOf('> rob the bandit'), s.indexOf('> rob the bandit') + 2000));
        return f;
      },
      sdcard: true
    },
    {
      // (A picking broken off by a blow, every picker's: one16d, 2026-12-01, OPEN.md's step 3 item, the parity cell one16b and
      //   one16c left (the parity runner places no blow inside a long task): a plain test of the two, each broken off alike)
      name: 'dq0pickstruck', meaning: true, near: ['denizens', 'fight'], what: "Dingus Quest Zero's lock-picking broken off by a blow, every picker's alike (the one-path rewrite's step 8, one16d's: WORLD-MODEL.md's Ti2, long tasks one system, broken off by the world; P2, strike (att, def) for every pair, told's t_cut every defender's): at seed 1 (dq0parlid's bandits, case and lockpicks); game 1, dq0robpicktask's robber setting to picking the senseless character's case's lock (E_DEN DE_PICKING, the referee's P_PICKLOCK as it begins) and, a round into it, another bandit's blow at it (I_ATTACK at the robber: E_FIGHT; every blow rigged to fail, missed or blocked); game 2 (a fresh life and dungeon of the same seed), dq0pcroblock's character robbing a senseless bandit, setting to picking its case's lock (\"You set to picking\", P_PICKLOCK as it begins) and, at those words, another bandit's blow at it: in each the picking broken off as the blow falls (its end's P_PICKLOCK never asked, two minutes on: P_PICKLOCK asked once a picking begun), the case still locked",
      init: 't_rc', cycles: 4000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc', 'cp /ram/s.sc /ram/s2.sc', 'cp /ram/c.hm /ram/c2.hm',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k case,lockpicks -S /ram/s.sc',
        'drop the case', 'put the pennies in the case', 'close the case', 'take the case', 'wait', 'wait', 'wait 2 minutes', 'i', 'quit', 'mkdir /ram/h',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/h/theme.txt", 'dq0 -p t -s 1 -c /ram/c2.hm -T -d /ram/h -k case,lockpicks -S /ram/s2.sc',
        'drop the case', 'put the pennies in the case', 'close the case', 'wait', 'rob the bandit', 'wait 2 minutes', 'i', 'quit', 'echo $status'] })) },
      start(m) {
        const IS_CLOSED = 1, IS_LOCKED = 2, IS_LOCK = 4, per = L => Math.floor(0x2000 / L.itemSize);
        const items = (L, fn) => { for (let i = 1; i < L.nitems; i++) { const b = m.dq0.bank(L.item0 + Math.floor(i / per(L))), o = (i % per(L)) * L.itemSize; if (b && fn(i, b, o)) return i; } return 0; };
        const bandits = (h, L, at, named) => [...Array(L.nactors).keys()].filter(j => h[at(j) + L.aState] && h[at(j) + L.aName] && named(j) === 'bandit');
        const did = (h, L, at, k) => h[at(k) + L.aDid] | h[at(k) + L.aDid + 1] << 8;
        // (The striker: a bandit other than the picker's (the robber, or the one robbed), put beside the character on the square
        //   between its front and its right, so beside both, standing, indifferent; its blow at foe posted, ready now, rigged)
        const striker = (g, foe) => (h, L, K, at, named, sc) => {
          const bs = bandits(h, L, at, named), k = bs.find(j => j !== m.psPicker[g]);
          if (k === undefined) { m.psWhy = (m.psWhy || []).concat([[g, bs]]); return; }
          const R = dq0Rec(m), o = R.at(h[at(k) + L.aDen]), d = (h[L.pcFace] + 1) & 7;
          const x = (h[L.pcX] | h[L.pcX + 1] << 8) + [0, 1, 1, 1, 0, -1, -1, -1][d], y = (h[L.pcY] | h[L.pcY + 1] << 8) + [-1, -1, 0, 1, 1, 1, 0, -1][d];
          h[at(k) + L.aX] = x & 255; h[at(k) + L.aX + 1] = x >> 8; h[at(k) + L.aY] = y & 255; h[at(k) + L.aY + 1] = y >> 8; h[at(k) + L.aSn] = h[L.pcSn];
          R.mem[o + R.X] = x & 255; R.mem[o + R.X + 1] = x >> 8; R.mem[o + R.Y] = y & 255; R.mem[o + R.Y + 1] = y >> 8; R.mem[o + R.SN] = h[L.pcSn];
          h[at(k) + L.aState] = 1; h[at(k) + L.aPos] = K.POS_STANDING; h[at(k) + L.aDoing] = K.DO_WAIT;
          h[at(k) + L.aAttitude] = R.mem[o + R.ATTITUDE] = K.AT_INDIFFERENT;
          for (let i = 0; i < 4; i++) h[at(k) + L.aReady + i] = h[L.now + i];
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
          dq0Intent(h, L, K.I_ATTACK, k, { a: foe(), b: K.Z_MID });
          sc.rig([{ kind: 'ATTACK', faces: [99, 99] }]);   // (Every blow from here a marginal failure, missed or blocked: a blow at
                                                //   the picker, not its wound, breaks it off; nobody felled)
          m.psStriker[g] = k;
        };
        m.psPicker = {}; m.psStriker = {}; m.psShut = {};
        dq0Scene(m, [
          // (Game 1: dq0robpicktask's robber; a round into its picking, the striker's blow at it)
          { g: 1, line: 'wait', n: 1, name: 'bandit', beside: 'face', engage: true },
          { g: 1, line: 'wait', n: 1, call: () => dq0PcShock(m, 6000), rig: [{ kind: 'TEST', a: 'P_PICKLOCK', grade: 'pass' }] },
          { g: 1, line: 'wait', n: 1, call: (h, L, K, at, named) => {   // (The character's lockpicks the robber's own)
            const k = m.psPicker[1] = bandits(h, L, at, named)[0];
            if (k === undefined) return;
            const dd = did(h, L, at, k);
            m.psPicks = items(L, (i, b, q) => b[q + L.iKind] === K.KI_LOCKPICKS && b[q + L.iWhere] === K.IW_ACTOR && (b[q + L.iWhere] = K.IW_DEN, b[q + L.iOwner] = dd & 255, b[q + L.iHide] = dd >> 8, true));
          } },
          { g: 1, line: 'wait', n: 2, call: striker(1, () => m.psPicker[1] + 1) },
          // (Game 2: dq0pcroblock's bandit robbed, its case locked; the striker's blow at the character as it sets to picking)
          { g: 2, line: 'wait', n: 1, name: 'bandit', beside: 'face', senseless: 6000, rig: [{ kind: 'TEST', a: 'P_PICKLOCK', grade: 'pass' }] },
          { g: 2, line: 'wait', n: 1, call: (h, L, K, at, named) => {
            const k = m.psPicker[2] = bandits(h, L, at, named)[0];
            if (k === undefined) return;
            const dd = did(h, L, at, k);
            m.psBox = items(L, (i, b, q) => b[q + L.iKind] === K.KI_CASE && (b[q + L.iWhere] = K.IW_DEN, b[q + L.iOwner] = dd & 255, b[q + L.iHide] = dd >> 8, b[q + L.iFlags] &= ~6, b[q + L.iShut] = IS_CLOSED | IS_LOCK | IS_LOCKED, true));
          } }]);
        dq0OnWords(m, [{ g: 2, line: 'rob the bandit', n: 1, words: 'You set to picking', call: () => dq0SceneNow(m, striker(2, () => 0), null, 'dq0pickstruck\'s striker', true) }]);
        const a = m.acia, read = a.read;
        let typed = '', g = 0;
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (/^dq0 /.test(typed)) ++g;
              if (g === 1 && typed === 'take the case' && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L, K) => {   // (The case's lock: dq0robpicktask's)
                m.psCase = items(L, (i, b, q) => b[q + L.iKind] === K.KI_CASE && (b[q + L.iShut] = IS_CLOSED | IS_LOCK | IS_LOCKED, true));
              }, null, 'the case\'s lock', true);
              if (typed === 'i' && m.dq0 && m.dq0.bank(0)) {   // (Each game's case as its 'i' is typed: its lock)
                const { L } = m.dq0.layout(), n = g === 1 ? m.psCase : m.psBox;
                if (n) { const b = m.dq0.bank(L.item0 + Math.floor(n / per(L))), q = (n % per(L)) * L.itemSize; m.psShut[g] = b[q + L.iShut]; }
              }
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), A = dq0Acts(), { K } = m.dq0.layout();
        if (m.psPicker[1] === undefined || m.psPicker[2] === undefined || m.psStriker[1] === undefined || m.psStriker[2] === undefined) return ['the scene not set: ' + JSON.stringify([m.psPicker, m.psStriker, m.psWhy || null])];
        if (!m.psPicks || !m.psCase || !m.psBox) return ['the things not set: ' + JSON.stringify([m.psPicks, m.psCase, m.psBox])];
        for (const g of [1, 2]) {
          const G = T.filter(t => t.game === g - 1), who = g === 1 ? m.psPicker[1] + 1 : 0, sk = m.psStriker[g] + 1, nm = g === 1 ? 'the robber' : 'the character';
          const tests = G.flatMap(t => t.replies.filter(q => q.kind === K.RS_TEST && q.a === A.lidpick.p && q.actor === who));
          const begun = g === 1 ? G.flatMap(t => t.dens).filter(e => dq0Act(K, e) === dq0Told(A.lidpick) && e.who === who) : [];
          if (g === 1 ? !begun.length : !/You set to picking/.test(s)) { f.push('game ' + g + ': ' + nm + ' never set to picking the case\'s lock'); continue; }
          const blow = G.flatMap(t => t.dens).find(e => e.kind === 'E_FIGHT' && e.who === sk && e.def === who);
          if (!blow) { f.push('game ' + g + ': no blow of the striker\'s at ' + nm + ' (E_FIGHT): ' + JSON.stringify(G.flatMap(t => dq0Ev(t, 'E_FIGHT', {})).map(e => [e.who, e.def, e.out]))); continue; }
          const again = begun.filter(e => e.t > blow.t).length;   // (A picking begun anew after it: its own test as it begins)
          if (tests.length !== 1 + again) f.push('game ' + g + ': ' + nm + '\'s picking not broken off by the blow: its P_PICKLOCK asked ' + tests.length + ' times, for ' + (1 + again) + ' begun (its end\'s asked)');
          if (m.psShut[g] === undefined || !(m.psShut[g] & 2)) f.push('game ' + g + ': the case unlocked, its picking not broken off: its shut ' + JSON.stringify(m.psShut[g]));
          if (g === 1 && G.some(t => dq0Ev(t, 'E_TASK', { te: 'TE_ROBBED' }).length)) f.push('game 1: the character robbed, the robber\'s picking not broken off');
        }
        if (f.length) f.push(s.slice(s.indexOf('> take the case'), s.indexOf('> take the case') + 1500), s.slice(s.indexOf('> rob the bandit'), s.indexOf('> rob the bandit') + 1500));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0denpace', outfit: true, meaning: true, near: ['denizens'], what: "Dingus Quest Zero's denizens' paces (the user's, 2026-11-03: \"walk unless hurried, and closing in to attack should be hurried unless they are cautious\": HOUSE.md's their paces), by the time between an actor's steps (its E_DEN DE_MOVEDs: the world's wbody.c, every actor's): a hand-written theme's hostile bandits (seed 1), a kind whose walk is 20 tenths a square: coming at the character, at its jog, 10; a theme's hostile giant rats (seed 3), a shy kind whose walk is 12, cautious: coming on at its walk, no quicker, for all it's hostile; both referees",
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'mkdir /ram/h', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | h | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc', 'wait 1 minute', 'wait 1 minute', 'quit',
        "echo 'faction | Gnawers | rat | 0-0 | 30 | - | 0 | h | -' > /ram/h/theme.txt", 'dq0 -p t -s 3 -c /ram/c.hm -T -d /ram/h -S /ram/s.sc', 'wait 1 minute', 'wait 1 minute', 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [];
        // (Its steps in a slice of the clock, ten seconds at the turns pace, an actor's most: the events' t the slice's)
        const most = g => {
          const by = {};
          for (const t of T) for (const e of t.dens) if (e.game === g && e.kind === 'E_DEN' && e.de === 'DE_MOVED') { const k = e.who + '/' + e.t; by[k] = (by[k] || 0) + 1; }
          return Math.max(0, ...Object.values(by));
        };
        const band = most(0), rats = most(1);
        this.notes = [band + ' ' + rats];
        if (band < 6 || band > 11) f.push('a hostile bandit not at its jog: ' + band + ' steps in ten seconds');
        if (!rats || rats > 9) f.push('a shy hostile rat not at its walk: ' + rats + ' steps in ten seconds');
        return f;
      },
      sdcard: true
    },
    {
      // (An entry's state its own actor's: GAME-CRITIQUE.md's 3.5, 2026-11-17)
      name: 'dq0freshslot', meaning: true, near: ['denizens'], what: "Dingus Quest Zero's actors' entries made fresh as they're reused (GAME-CRITIQUE.md's 3.5, 2026-11-17: the minds' per-actor arrays reset by hand, drawn and fooled never, \"a hostile denizen enlisted into a dead one's slot can inherit drawn on with its target zeroed\"), by the minds' arrays (dq0d's, by their labels) and the hub's own per-actor bytes as the actors are: at seed 5 (dq0denizens' second game) the character at the top's way down among its rats, every entry's state poked full of what no fresh one has (drawn on a long while, fooled, its door's tries past their dozen, its rounds' room far on, its errand's square, the world's dig_t its mind told it ate, its things all AG_*) as it climbs down; the rats below enlisted into the entries the top's left: none of it theirs (drawn on no more than its eight decisions, not fooled, no door tried, no rounds, no errand's square, nothing eaten, none of the things it doesn't have)",
      init: 't_rc', cycles: 1500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 5 -c /ram/c.hm -T', 'look', 'd', 'look', 'quit', 'echo $status'] })) },
      start(m) {
        const a = m.acia, read = a.read;
        let typed = '';
        m.fresh = { was: null, now: null };
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13 && m.dq0 && m.dq0.bank(0) && (typed === 'd' || (typed === 'quit' && m.fresh.was))) {
              const scene = typed === 'd', body = (h, L) => {   // (At 'd' a scene: the hub's copy, the minds' own later)
              const at = k => L.actor + k * L.actorSize, ram = scene ? dq0LaterRam(m) : m.taskRam[h[12 + 2]];
              const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
              const ad = dq0Ad(lbl);
              const read = k => ({ k, den: h[at(k) + L.aDen], name: (() => { let n = ''; for (let i = 0; h[at(k) + L.aName + i] && i < 12; i++) n += String.fromCharCode(h[at(k) + L.aName + i]); return n; })(),
                state: h[at(k) + L.aState], drawn: ram[ad('drawn') + k], fooled: ram[ad('fooled') + k], atry: ram[ad('atry') + k], pway: ram[ad('pway') + k],
                afx: ram[ad('afx') + 2 * k] | ram[ad('afx') + 2 * k + 1] << 8, digt: h[L.digT + 2 * k] | h[L.digT + 2 * k + 1] << 8, agear: h[L.agear + k] });
              if (typed === 'd') {             // (Every entry full of what no fresh one has)
                m.fresh.was = [...Array(L.nactors).keys()].map(read);
                for (let k = 0; k < L.nactors; k++) {
                  ram[ad('drawn') + k] = 0x77; ram[ad('fooled') + k] = 0x5A; ram[ad('atry') + k] = 0xFF; ram[ad('pway') + k] = 0xEE;
                  ram[ad('afx') + 2 * k] = 0xEF; ram[ad('afx') + 2 * k + 1] = 0xBE;
                  h[L.digT + 2 * k] = 0x00; h[L.digT + 2 * k + 1] = 0xFD;   // (hub.h's TW_ATE)
                  h[L.agear + k] = 0xFF;
                }
              } else m.fresh.now = [...Array(L.nactors).keys()].map(read);
              };
              if (scene) dq0SceneNow(m, body, null, 'every mind\'s entry full', true); else body(m.dq0.bank(0), m.dq0.layout().L);
            }
            if (c === 13) typed = ''; else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m) {
        const f = [], F = m.fresh;
        if (!F.was || !F.now) return ['the entries never read: ' + JSON.stringify(F)];
        const anew = F.now.filter(e => e.state === 1 && e.name && !F.was.some(w => w.k === e.k && w.state === 1 && w.den === e.den && w.name === e.name));
        this.notes = ['entries reused: ' + anew.map(e => e.k + ' ' + e.name).join(', ')];
        if (!anew.length) f.push('no entry reused by another denizen as the character climbed down: ' + JSON.stringify(F.now.map(e => [e.k, e.name, e.state])));
        for (const e of anew) {
          const bad = [e.drawn > 8 && 'drawn ' + e.drawn, e.fooled > 1 && 'fooled ' + e.fooled, e.atry >> 4 > 12 && 'atry ' + e.atry,
            e.pway >= 0x80 && 'pway ' + e.pway, e.afx === 0xBEEF && 'afx ' + e.afx, e.digt === 0xFD00 && 'dig_t TW_ATE', e.agear === 0xFF && 'agear ' + e.agear].filter(Boolean);
          if (bad.length) f.push('entry ' + e.k + ' (' + e.name + ') holds its last actor\'s: ' + bad.join(', '));
        }
        return f;
      },
      sdcard: true
    },
    {
      // (Only what it's found: the user's, 2026-11-17; GAME-CRITIQUE.md's 3.1 and E4)
      name: 'dq0denfound', outfit: true, near: ['denizens'], what: "Dingus Quest Zero's denizens taking only what they've found (the user's, 2026-11-17: \"Denizens find hidden things only by a search of their own, by skill and time, where they can see or feel the place; what they haven't found they don't take\", and follow the character's compartment rules; GAME-CRITIQUE.md's 3.1: a robber took what the character hid, through walls, in the dark), by the item store's records, the hub's dig_t (what a denizen's take saw, told its mind) and the words: at seed 1 (dq0robcoins' wary bandits, robbers by their kind; the start's cell lit by its sconce) the crowns the character hid (a minute's work, its Conceal test) at its feet, a bandit put beside it: not taken, still hidden; the crowns let fall by the door, shut, a bandit put beyond it, two squares off: not seen through the shut door (no TW_SEEN told its mind), not taken; the same with the door open: seen (TW_SEEN told its mind as its look comes due; it shuts the door, the character beyond it); the crowns put in the pouch and the pouch tied shut, the character senseless and a bandit beside it engaged: robbed, the pouch untied for them (a robbery's reach by the compartments' rules); and the crowns hidden at the start (their hiding made the easiest), the character gone through the door, shut, its torch out, hiding itself: a bandit put on the crowns' square, hostile, drawn on to where it last sensed the character there, searches it (its own search, a minute's, by its sheet: the referee's P_SEARCH, a creature's by its Dexterity; its test rigged a pass) and finds them, taken up",
      init: 't_rc', cycles: 6000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k crowns -S /ram/s.sc',
        'hide the crowns', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait', 'quit',
        'mkdir /ram/h', 'cp /ram/g/d1/theme.txt /ram/h/theme.txt', 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -k crowns -S /ram/s.sc', 'open the door', 'close the door', 'drop the crowns', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait', 'quit',
        'mkdir /ram/i', 'cp /ram/g/d1/theme.txt /ram/i/theme.txt', 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/i -k crowns -S /ram/s.sc', 'close the door', 'open the door', 'drop the crowns', 'wait', 'wait', 'quit',
        'mkdir /ram/j', 'cp /ram/g/d1/theme.txt /ram/j/theme.txt', 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/j -k crowns -S /ram/s.sc', 'put the crowns in the pouch', 'close the pouch', 'i', 'wait', 'wait', 'i', 'quit',
        'mkdir /ram/k', 'cp /ram/g/d1/theme.txt /ram/k/theme.txt', 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/k -k crowns -S /ram/s.sc',
        // (Game 5's walk on down the guardroom before the searcher's put, gw3's, 2026-11-19: with facing, a denizen turned senses
        // again, and the searcher on the crowns' square found the character in the guardroom beyond the portcullis, as it
        // would, and went for it: the character out of its senses, the search its own)
        'hide the crowns', 'close the door', 'open the door', 'go through it', 'turn around', 'close the door ahead', 'put out the torch', 'turn around', 'go left', 'hide',
        'wait', 'wait 1 minute', 'wait 1 minute', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        m.found = { put: {}, digt: {} };
        const lbl = () => fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
        // (A bandit, the first actor of them, put on square x, y: its record too; the rest sent off; unhidden, standing)
        const put = (h, L, K, at, named, x, y, how) => {
          const u16 = o => h[o] | h[o + 1] << 8, w16 = (o, v) => { h[o] = v & 255; h[o + 1] = v >> 8 & 255; };
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
          if (k === undefined) return null;
          dq0Alone(m, h, L, K, at, k);
          const sn = h[L.pcSn], o = at(k), R = dq0Rec(m), q = R.at(h[o + L.aDen]);
          w16(o + L.aX, x); w16(o + L.aY, y); h[o + L.aSn] = sn; h[o + L.aDoing] = 0; h[o + L.aState] = 1; h[o + L.aPos] = K.POS_STANDING;
          for (let i = 0; i < 4; i++) h[o + L.aReady + i] = h[L.hubNow + i];
          R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8; R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8; R.mem[q + R.SN] = sn;
          const ad = dq0Ad(lbl()), ram = dq0LaterRam(m);
          ram[ad('aloot') + k] = ram[ad('now') + 1];   // (Its look for things it wants due as it next decides: NOW_T)
          if (how) how(o, R, q, k);
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
          return { k, did: u16(o + L.aDid), at: [x, y], ready: u16(o + L.aReady) };
        };
        // (Seed 1's: beyond the door the character faces, beside it, two squares off)
        const beyond = g => (h, L, K, at, named) => {
          const u16 = o => h[o] | h[o + 1] << 8, f = h[L.pcFace], dx = [0, 1, 1, 1, 0, -1, -1, -1][f], dy = [-1, -1, 0, 1, 1, 1, 0, -1][f];
          m.found.put[g] = put(h, L, K, at, named, u16(L.pcX) + 2 * dx, u16(L.pcY) + 2 * dy);
        };
        // (Game 5's: on the crowns' square, hostile, drawn on to it: where it last sensed the character)
        const searcher = (h, L, K, at, named, sc) => {
          const H = m.found.hid;
          m.found.who = [...Array(L.nactors).keys()].map(j => [named(j), h[at(j) + L.aState], h[at(j) + L.aSn]]);
          if (!H) return;
          m.found.put[5] = put(h, L, K, at, named, H[0], H[1], (o, R, q, k) => {
            h[o + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_HOSTILE;
            const ad = dq0Ad(lbl()), ram = dq0LaterRam(m);
            ram[ad('drawn') + k] = 8; ram[ad('sres') + k] = 0; ram[ad('asrch') + k] = 0;
            ram[ad('lsx') + 2 * k] = H[0] & 255; ram[ad('lsx') + 2 * k + 1] = H[0] >> 8;
            ram[ad('lsy') + 2 * k] = H[1] & 255; ram[ad('lsy') + 2 * k + 1] = H[1] >> 8;
          });
          if (m.found.put[5]) sc.rig([{ kind: 'TEST', a: 'P_SEARCH', actor: m.found.put[5].k, grade: 'pass' }]);   // (Its search a pass, dice2: -R 17 before)
        };
        // (Game 5's: the crowns hidden at the character's feet made the easiest to find, hide 0, as it sets out)
        const easy = (h, L, K) => {
          const u16 = o => h[o] | h[o + 1] << 8, x = u16(L.pcX), y = u16(L.pcY), sn = h[L.pcSn], per = Math.floor(0x2000 / L.itemSize);
          m.found.hid = [x, y, sn];
          for (let i = 1; i < L.nitems; i++) {
            const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize;
            if (b && b[o + L.iKind] === K.KI_CROWNS && b[o + L.iWhere] === K.IW_SQUARE && b[o + L.iSn] === sn && u16o(b, o + L.iX) === x && u16o(b, o + L.iY) === y &&
              (b[o + L.iFlags] & DQ0_I.HIDDEN)) { b[o + L.iHide] = 0; m.found.easy = i; }
          }
        };
        const u16o = (b, o) => b[o] | b[o + 1] << 8;
        // (The bandit's dig_t, what its take saw told its mind, as each line's typed: game 2's)
        const digt = g => (h, L) => { const P = m.found.put[g]; if (P) (m.found.digt[g] = m.found.digt[g] || []).push(h[L.digT + 2 * P.k] | h[L.digT + 2 * P.k + 1] << 8); };
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, name: 'bandit', beside: 'face' },
          { g: 2, line: 'wait', n: 1, call: beyond(2) }, ...[2, 3, 4, 5, 6].map(n => ({ g: 2, line: 'wait', n, call: digt(2) })), { g: 2, line: 'quit', n: 1, call: digt(2) },
          { g: 3, line: 'wait', n: 1, call: beyond(3) }, { g: 3, line: 'wait', n: 2, call: digt(3) }, { g: 3, line: 'quit', n: 1, call: digt(3) },
          { g: 4, line: 'wait', n: 1, name: 'bandit', beside: 'face', engage: true }, { g: 4, line: 'wait', n: 1, call: () => dq0PcShock(m, 3000) },
          { g: 5, line: 'close the door', n: 1, call: easy }, { g: 5, line: 'go left', n: 1, call: (h, L, K, at) => dq0Alone(m, h, L, K, at, []) },   // (The
          { g: 5, line: 'wait', n: 1, call: searcher }]);   //   guardroom's bandits sent off, the walk down it clear, as it was, dice2)
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), s = dq0Story(out), G = s.split('% dq0 ').slice(1), f = [], F = m.found;
        if (G.length !== 5) return ['not five games: ' + G.length];
        const quit = g => T.filter(t => t.line === 'quit')[g], crowns = t => t && t.at ? t.at.items.filter(i => i.name === 'crowns') : [];
        const picks = g => T.flatMap(t => [...t.events, ...t.dens]).filter(e => e.game === g && e.kind === 'E_BEAT' && e.beat === 'WB_PICKS');
        // (Hidden at its feet, a bandit beside it: not taken, still hidden)
        const c1 = crowns(quit(0));
        if (!c1.length || c1.some(i => i.where !== 'IW_SQUARE' || !(i.flags & DQ0_I.HIDDEN))) f.push('the hidden crowns not lying hidden still: ' + JSON.stringify(c1.map(i => [i.where, i.flags, i.did])));
        if (picks(0).length) f.push('a bandit took up something beside the hidden crowns: ' + JSON.stringify(picks(0)));
        // (Beyond the shut door: unseen, nothing told its mind, not taken; the door open: seen, taken)
        if (!F.put[2] || !F.put[3]) f.push('a bandit not put beyond the door: ' + JSON.stringify(F.put));
        const c2 = crowns(quit(1)), c3 = crowns(quit(2));
        if ((F.digt[2] || []).some(w => w >> 8 === 0xFE)) f.push('the crowns beyond the shut door seen (its take\'s TW_SEEN): ' + JSON.stringify(F.digt[2]));
        if (!c2.length || c2.some(i => i.where !== 'IW_SQUARE')) f.push('the crowns beyond the shut door taken: ' + JSON.stringify(c2.map(i => [i.where, i.did])));
        if (!(F.digt[3] || []).some(w => w >> 8 === 0xFE)) f.push('the crowns through the open door not seen (no TW_SEEN told its mind): ' + JSON.stringify(F.digt[3]));
        // (The pouch tied shut: robbed, the pouch untied for its crowns)
        const i1 = T.filter(t => t.line === 'i')[0], i2 = T.filter(t => t.line === 'i')[1];
        const shut = (t, n) => { const it = t && t.after ? dq0Carried(t.after).find(i => i.name === n) : null; return it ? it.shut & 1 : -1; };
        const inPouch = i1 && i1.after && dq0Carried(i1.after).some(i => i.name === 'crowns' && i.where === 'IW_ITEM' && (i1.after.items.find(j => j.n === i.x) || {}).name === 'pouch');
        if (!inPouch || shut(i1, 'pouch') !== 1) f.push('the crowns not in the pouch tied shut as it began: ' + JSON.stringify(i1 && i1.after && dq0Carried(i1.after).map(i => [i.name, i.where, i.shut])));
        if (!/goes through your things/.test(G[3])) f.push('not robbed');
        if (i2 && i2.after && dq0Carried(i2.after).some(i => i.name === 'crowns')) f.push('robbed, its crowns left in the pouch');
        if (shut(i2, 'pouch') === 1) f.push('robbed of the crowns in the pouch, the pouch still tied shut');
        // (Game 5's search: the bandit drawn on to where it last sensed the character finds the hidden crowns, its own search)
        const P = F.put[5], c5 = crowns(quit(4));
        if (!F.easy) f.push('the hidden crowns not found in the store at the hiding square: ' + JSON.stringify(F.hid));
        if (!P) f.push('no bandit put on the crowns\' square: ' + JSON.stringify(F.who));
        else if (!c5.some(i => i.n === F.easy && (r => r.where === 'IW_DEN' && r.did === P.did)(dq0Root(quit(4).at, i)))) f.push('the hidden crowns not found by the bandit\'s search: ' + JSON.stringify(c5.map(i => [i.n, i.where, i.did, i.flags])));   // (Its own: held, or in its purse, coins' home: the one-path plan's stage 2, things, 2026-11-23)
        const tests5 = T.filter(t => t.game === 4).flatMap(t => t.replies).filter(r => r.req === 'slot0' && P && r.actor === P.k + 1).map(r => [r.rs, r.a, r.steps, r.grade]);
        const { K } = m.dq0.layout(), PS = K.P_SEARCH === undefined ? 3 : K.P_SEARCH;
        if (P && !tests5.some(r => r[0] === 'RS_TEST' && r[1] === PS)) f.push('no search of the bandit\'s own (the referee\'s P_SEARCH by its sheet): ' + JSON.stringify(tests5));
        this.notes = ['the bandit\'s tests in the search\'s game: ' + JSON.stringify(tests5), 'dig_t beyond the shut door: ' + JSON.stringify(F.digt[2]) + ', the open door: ' + JSON.stringify(F.digt[3])];
        return f;
      },
      sdcard: true
    },
    {
      // (DECISIONS.md's "Opening a portcullis", its open question 1: a denizen's opening a raise, timed, as the character's)
      name: 'dq0allyportc', meaning: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's portcullis opened by a denizen as the character's is (2026-11-17: DECISIONS.md's \"Opening a portcullis\", its open question 1: a denizen's PA_OPEN at a portcullis raised it at once, untimed), by the denizens' events and the portcullis's state: at seed 1 (dq0denportc's wary dwarf miners in their guardroom; its dice offset 4, dq0tunnel's: at the seed's own dice since leash's round 2, 2026-12-14, the dwarves keeping to their guardroom, their lair's room, one stands behind the character as it lets the portcullis down, and its step back meets \"A dwarf miner is in the way.\", so the dwarf's put before another door) the portcullis the character came in by let down behind it by its winch, the character a step back from it; a dwarf put before it on the winch's side, an ally sent to open it (the minds' aorder OR_OPEN, its square, an errand's: \"ask it to open the door\"): it winds the winch, its long work begun (E_DEN DE_WINDS: the world's timed raise, the character's own, half a minute), and raises it as it's asked again, its time up (DE_RAISES), the portcullis up; then follows again",
      init: 't_rc', cycles: 1500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Diggers | khuzmin | 0-0 | 96 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc -R 4',
        'open the door', 'go through it', 'turn around', 'close the door ahead', 'step back', 'wait', 'wait', 'wait', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        m.ally = null;
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, call: (h, L, K, at, named) => {
          const u16 = o => h[o] | h[o + 1] << 8, w16 = (o, v) => { h[o] = v & 255; h[o + 1] = v >> 8 & 255; };
          const px = u16(L.pcX), py = u16(L.pcY), sn = h[L.pcSn], f = h[L.pcFace], dx = [0, 1, 1, 1, 0, -1, -1, -1][f], dy = [-1, -1, 0, 1, 1, 1, 0, -1][f];
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && h[at(j) + L.aSn] === sn && named(j) === 'dwarf miner');
          if (k === undefined) { m.allyWhy = [...Array(L.nactors).keys()].map(j => [named(j), h[at(j) + L.aState], h[at(j) + L.aSn]]); return; }
          dq0Alone(m, h, L, K, at, k);
          const x = px + dx, y = py + dy, o = at(k), R = dq0Rec(m), q = R.at(h[o + L.aDen]);   // (Before the portcullis, its winch's side: where the character stood)
          w16(o + L.aX, x); w16(o + L.aY, y); h[o + L.aSn] = sn; h[o + L.aDoing] = 0; h[o + L.aState] = 1; h[o + L.aAttitude] = K.AT_ALLIED; h[o + L.aPos] = K.POS_STANDING;
          for (let i = 0; i < 4; i++) h[o + L.aReady + i] = h[L.hubNow + i];
          R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8; R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8; R.mem[q + R.SN] = sn;
          R.mem[q + R.ATTITUDE] = K.AT_ALLIED;
          const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
          const ad = dq0Ad(lbl), ram = dq0LaterRam(m);
          ram[ad('aorder') + k] = 5;            // (OR_OPEN, hub.h's)
          ram[ad('afetch') + 2 * k] = 0; ram[ad('afetch') + 2 * k + 1] = 0;
          const ux = px + 2 * dx, uy = py + 2 * dy;
          ram[ad('afx') + 2 * k] = ux & 255; ram[ad('afx') + 2 * k + 1] = ux >> 8;
          ram[ad('afy') + 2 * k] = uy & 255; ram[ad('afy') + 2 * k + 1] = uy >> 8;
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
          m.ally = { k, door: [ux, uy], sn, name: named(k) };
        } }]);
      },
      expect: ['% echo $status'],
      check(m) {
        const T = dq0Turns(m), f = [], { K } = m.dq0.layout(), A = m.ally;
        if (!A) return ['the scene not set: no dwarf miner near: ' + JSON.stringify(m.allyWhy)];
        const dens = T.flatMap(t => t.dens).filter(e => e.who === A.k + 1 && dq0DoorAct(K, e));
        const winds = dens.filter(e => dq0Act(K, e) === dq0Den(K, 'TASK.WIND')), raises = dens.filter(e => dq0Act(K, e) === dq0Den(K, 'PORTAL.RAISED'));
        this.notes = [A.name + ': ' + JSON.stringify(dens.map(e => [dq0Act(K, e), e.w1, e.w2, e.t]))];
        if (!winds.length) f.push('the winch never wound, its work begun (E_TASK:den LT_WIND): ' + JSON.stringify(dens.map(e => [dq0Act(K, e), e.t])));
        if (!raises.length) f.push('the portcullis never raised (E_PORTAL:den PO_RAISED)');
        if (winds.length && raises.length && raises[0].t - winds[0].t < 300) f.push('raised ' + (raises[0].t - winds[0].t) + ' tenths after its winding began, not half a minute');
        for (const e of dens) if (e.w1 !== A.door[0] || e.w2 !== A.door[1]) f.push('a portal worked not the portcullis: ' + [dq0Act(K, e), e.w1, e.w2]);
        const st = dq0Portal(m, A.sn, ...A.door);
        if (!st || !(st.b[st.state] & 1)) f.push('the portcullis not up at the end');
        return f;
      },
      sdcard: true
    },
    {
      // (The diagonal's own: a denizen's steps' time is the world's step_cost, the character's, 2026-11-17)
      name: 'dq0dendiag', meaning: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's diagonal step for every actor (GAME-CRITIQUE.md's E4, the user's of 2026-11-17: \"the 7/5 diagonal for every actor\"; one step_cost, dq0w.c's, the character's and a denizen's, wbody.c's), by the time an actor's steps take (its ready, the hub's, as each line's typed) and the squares it steps to (its E_DEN DE_MOVEDs): at seed 3, every built passage on the diagonal (dq0 -A, dq0slant's), the character gone east from the kitchen along the passage that bends away northeast; a denizen put at the kitchen's door the character set out from, hostile, drawn on to where it stands (the minds' drawn and last-sensed square poked), the others sent off: its steps up the passage on the diagonal each seven-fifths of a step on the flat (its jog's 10 tenths, 14), where they were a straight step's",
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | h | -' > /ram/g/theme.txt", 'dq0 -p t -s 3 -c /ram/c.hm -A -d /ram/g -S /ram/s.sc', 'look',
        'go through the door to the east', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        const a = m.acia, read = a.read;
        let typed = '';
        m.diag = { start: null, k: -1, at: [], why: '' };
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13 && m.dq0 && m.dq0.bank(0)) {
              const body = (h, L, K) => {     // (The scene's line's a scene: the hub's copy, the minds' own later; the others read as they are)
              const u16 = o => h[o] | h[o + 1] << 8, at = k => L.actor + k * L.actorSize;
              const w16 = (o, v) => { h[o] = v & 255; h[o + 1] = v >> 8 & 255; }, u32 = o => (u16(o) + u16(o + 2) * 65536) >>> 0;
              const px = u16(L.pcX), py = u16(L.pcY), sn = h[L.pcSn];
              if (typed === 'go through the door to the east') m.diag.start = [px, py, sn];
              if (typed === 'wait' && m.diag.k < 0 && m.diag.start) {   // (The scene: one put where the character set out from)
                const live = [...Array(L.nactors).keys()].filter(j => h[at(j) + L.aState] === 1 && h[at(j) + L.aSn] === sn);
                const k = live[0];
                m.diag.why = 'actors ' + live.length;
                if (k !== undefined) {
                  dq0Alone(m, h, L, K, at, k);
                  const [x, y] = m.diag.start, o = at(k), R = dq0Rec(m), q = R.at(h[o + L.aDen]);
                  w16(o + L.aX, x);
                  w16(o + L.aY, y);
                  h[o + L.aSn] = sn;
                  h[o + L.aAttitude] = K.AT_HOSTILE;
                  h[o + L.aDoing] = 0;
                  h[o + L.aPos] = K.POS_STANDING;
                  for (let i = 0; i < 4; i++) h[o + L.aReady + i] = h[L.hubNow + i];
                  R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8;
                  R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8;
                  R.mem[q + R.SN] = sn;
                  R.mem[q + R.ATTITUDE] = K.AT_HOSTILE;
                  const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
                  const ad = dq0Ad(lbl), ram = dq0LaterRam(m);
                  ram[ad('drawn') + k] = 8;
                  ram[ad('lsx') + 2 * k] = px & 255; ram[ad('lsx') + 2 * k + 1] = px >> 8;
                  ram[ad('lsy') + 2 * k] = py & 255; ram[ad('lsy') + 2 * k + 1] = py >> 8;
                  h[L.denSeq] = h[L.denSeq] + 1 & 255;
                  m.diag.k = k;
                  m.diag.name = (() => { let n = ''; for (let i = 0; h[o + L.aName + i] && i < 12; i++) n += String.fromCharCode(h[o + L.aName + i]); return n; })();
                }
              }
              if (m.diag.k >= 0 && (typed === 'wait' || typed === 'quit')) {   // (Where it is and when it's next free, as each line's typed)
                const o = at(m.diag.k);
                m.diag.at.push({ x: u16(o + L.aX), y: u16(o + L.aY), ready: u32(o + L.aReady), step: h[o + L.aReady + 4], doing: h[o + L.aDoing] });
              }
              };
              if (typed === 'wait' && m.diag.k < 0 && m.diag.start) dq0SceneNow(m, body, null, 'one put where the character set out from', true);
              else { const { L, K } = m.dq0.layout(); body(m.dq0.bank(0), L, K); }
            }
            if (c === 13) typed = ''; else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m) {
        const T = dq0Turns(m), f = [], D = m.diag;
        if (D.k < 0 || D.at.length < 2) return ['the scene not set: no actor on the stratum (' + D.why + ')'];
        // (Its first wait's steps, from the kitchen up the passage: each square it came to, the four ways' a straight
        // step, a corner's a diagonal; their time its ready's, the flat's, at its jog (hostile, coming at it: half its walk))
        const from = D.at[0], to = D.at[1], w = T.of('wait');
        let x = from.x, y = from.y, nd = 0, ns = 0;
        for (const e of w.dens) if ((e.kind === 'E_DEN' || /^E_(PORTAL|DIG|TASK)$/.test(e.kind)) && e.who === D.k + 1 && (e.sx !== x || e.sy !== y)) {   // (E_DEN, or an act's den form: its witness frame)
          if (Math.abs(e.sx - x) === 1 && Math.abs(e.sy - y) === 1) nd++; else ns++;
          x = e.sx; y = e.sy;
        }
        const s = from.step >> 1, d = s + Math.floor(2 * s / 5), want = ns * s + nd * d;
        this.notes = [D.name + ', its walk ' + from.step + ' tenths: ' + ns + ' straight steps, ' + nd + ' on the diagonal, ' + (to.ready - from.ready) + ' tenths'];
        if (nd < 3) f.push('fewer than three steps on the diagonal up the passage: ' + nd + ' (' + ns + ' straight)');
        if (to.ready - from.ready !== want) f.push('its steps took ' + (to.ready - from.ready) + ' tenths, not ' + want + ' (' + ns + ' straight at ' + s +
          ', ' + nd + ' on the diagonal at ' + d + '; ' + (ns + nd) * s + ' were every step a straight one\'s)');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0noise', outfit: true, near: ['denizens', 'parser'], what: 'Dingus Quest Zero\'s words said aloud, a knock, and the minds swayed (the verbs plan\'s B2 and B3, 2026-11-10: DECISIONS.md\'s "Words said, a knock, the minds swayed"; minds.c, the world\'s I_NOISE, the denizens\' s_minded), by the words, the denizens\' sway and the senses\' answers (dq0trade\'s hand-written theme, its bandits at seed 1; Rhetoric, Oratory and Acting 95): "say" to a bandit beside and facing it, taken as talk (SW_TALK); a whisper heard at loudness 1, a yell at 6 by every bandit in hearing, a line in quotes said; a knock on the door (walked to and faced) heard at 3; a knock along the north wall, a short search by ear; "wake" awake ("You\'re awake."); a hostile bandit asleep beside it shaken awake, turning on it (SW_WAKE); an indifferent one taunted (SW_TAUNT, Rhetoric) made hostile, coming for it; a speech (SW_PERSUADE | SWO_ALL, one Oratory test) swaying those in earshot; ignorance feigned, a tale spun (deceive\'s); death feigned, lying down, the bandit beside taken in (Acting) and treating it as helpless, a robber robbing it; then seed 7\'s hall, its doors made secret (dq0Poke\'s traps), the door behind found by knocking along the north wall, and a speech with no one to hear it',
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['echo ml rhe 95 >> /ram/c.hm', 'echo ml ora 95 >> /ram/c.hm', 'echo ml act 95 >> /ram/c.hm', 'mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc',
        'say "hello there"', 'whisper "psst"', 'yell "wake up!"', '"Hi"', 'knock on the door', 'knock on the north wall', 'wake', 'pretend ignorance', 'pretend dead',
        'wake the bandit', 'taunt the bandit', 'orate', 'quit',
        'echo ml awa 95 >> /ram/c.hm', 'dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc', 'open the door behind me', 's', 'knock on the north wall', 'orate', 'quit', 'echo $status'] })) },
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'say "hello there"', n: 1, name: 'bandit', set: { attitude: 3, doing: 1, face: 0 }, beside: 4 },
          { g: 1, line: 'yell "wake up!"', n: 1, name: 'bandit', set: { attitude: 3, doing: 10 } },
          { g: 1, line: 'wake the bandit', n: 1, name: 'bandit', set: { attitude: 0, doing: 10 }, beside: 4 },
          { g: 1, line: 'taunt the bandit', n: 1, name: 'bandit', set: { attitude: 3, doing: 1 }, beside: 4 },
          { g: 1, line: 'pretend dead', n: 1, name: 'bandit', set: { attitude: 0, doing: 1 }, beside: 4 },
          { g: 2, line: 'knock on the north wall', n: 1, traps: { hide: 0, plates: true },
            rig: [{ kind: 'TEST', a: 'P_NOTICE_SOUND', actor: -1, grade: 'pass' }] }]);   // (Its hearing's tests rigged, dice2: the hollow heard, the door found)
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), s = dq0Prose(out), f = [];
        inTurn(s, ['> say "hello there" You say, "hello there" You talk with the bandit.', '> whisper "psst" You whisper, "psst"',
          '> yell "wake up!" You yell, "wake up!"', '> "Hi" You say, "Hi"', '> knock on the door You knock on the door.',
          '> knock on the north wall You knock along the north wall, listening for a hollow...', '> wake You\'re awake.',
          '> pretend ignorance The bandit', '> pretend dead You lie still, feigning death. The bandit is taken in.',
          'goes through your things as you lie helpless', '> wake the bandit You shake the bandit awake. They come to with a snarl, and turn on you!',
          '> taunt the bandit You taunt the bandit. They\'re goaded: they come for you!', '> orate You hold', 'to those about you, in common.', '> knock on the north wall You knock along the north wall, listening for a hollow...',
          'You find a door hidden in the wall.', '> orate There\'s no one here to hear you.', '% echo $status'], f);
        if (/in this game yet/.test(s)) f.push('a "not yet" said: ' + (s.match(/> [^>]*in this game yet/) || [''])[0]);
        const sw = (line, want, what) => { const t = T.of(line); if (!t || !dq0Rep(t, 'sway', want).length) f.push(what + ' (' + JSON.stringify(t && t.replies.filter(r => r.req === 'sway')) + ')'); };
        sw('say "hello there"', { kind: 'SW_TALK', result: 'SR_OK' }, 'words to one facing it not taken as talk');
        sw('wake the bandit', { kind: 'SW_WAKE', result: 'SR_OK', now: 'AT_HOSTILE' }, 'the sleeper not woken');
        sw('taunt the bandit', { kind: 'SW_TAUNT', result: 'SR_OK', was: 'AT_INDIFFERENT', now: 'AT_HOSTILE' }, 'the bandit not goaded to hostile');
        sw('orate', { kind: 'SW_PERSUADE', result: 'SR_OK', grade: g => g > 0 }, 'no speech heard');
        sw('pretend dead', { kind: 'SW_DECEIVE', result: 'SR_OK' }, 'death not feigned to the foes');
        const heard = (line, loud) => { const t = T.of(line); return t ? dq0Rep(t, 'dsense', { noise: loud }).filter(r => r.res & 2).length : 0; };
        if (!heard('whisper "psst"', 1)) f.push('the whisper not heard (loudness 1)');
        if (heard('yell "wake up!"', 6) < 2) f.push('the yell not heard by the bandits about (loudness 6): ' + heard('yell "wake up!"', 6));
        if (!heard('knock on the door', 3)) f.push('the knock not heard (loudness 3)');
        sw('pretend ignorance', { kind: 'SW_DECEIVE', order: 'OR_NONE' }, 'ignorance feigned not a deception');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0tongue2', outfit: true, near: ['denizens'], what: "Dingus Quest Zero's tongues (the user's, 2026-11-03: \"Book, plus leaders\": HOUSE.md's words reach a creature): a hunter with Rhetoric 95: a dwarf out of its reach (SR_TONGUE), its elder not, who knows common too; with a file's language khuzdul=10, the dwarf reached, the skill through it capped at its mastery (its test's steps down to 10); and hmchar's Scribe has a language line, a hunter none",
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['echo ml rhe 95 >> /ram/c.hm', 'mkdir /ram/g', 'mkdir /ram/h', 'echo hour 128 >> /ram/s.sc', "echo 'faction | Hold | khuzwar | 0-0 | 96 | khuzeld | 0 | w | -' > /ram/g/theme.txt", 'cp /ram/g/theme.txt /ram/h/theme.txt',
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc', 'open the door', 'south', 'wait', 'persuade the dwarf', 'quit', 'cp /ram/c.hm /ram/d.hm', 'echo language khuzdul=10 >> /ram/d.hm', 'dq0 -p t -s 1 -c /ram/d.hm -T -d /ram/h -S /ram/s.sc', 'open the door', 'south', 'wait', 'persuade the dwarf', 'quit',
        'mkdir /ram/e', "echo 'faction | Hold | khuzeld | 0-0 | 96 | - | 0 | w | -' > /ram/e/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/e -S /ram/s.sc', 'open the door', 'south', 'wait', 'persuade the dwarf elder', 'quit',
        'hmchar -q -s 5 -u feudal -c scribe -o /ram/s.hm', 'cat /ram/s.hm', 'grep language /ram/c.hm', 'echo $status'] })) },
      start(m) {
        const put = (g, line) => [{ g, line, n: 1, name: line.slice(13), set: { attitude: 3, doing: 0 }, beside: 4 }];
        dq0Scene(m, [...put(1, 'persuade the dwarf'), ...put(2, 'persuade the dwarf'), ...put(3, 'persuade the dwarf elder')]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], C = require('../../../sim/lib/dq0meaning.js').constants().names;
        const sw = (t, want, what) => { if (!t || !dq0Rep(t, 'sway', want).length) f.push(what + ' (' + JSON.stringify(t && t.replies.filter(r => r.req === 'sway')) + ')'); };
        const d = T.filter(t => t.line === 'persuade the dwarf');
        sw(d[0], { result: 'SR_TONGUE' }, 'the dwarf reached with no khuzdul');
        sw(T.of('persuade the dwarf elder'), { result: 'SR_OK' }, 'its elder not reached in common');
        sw(d[1], { result: 'SR_OK' }, 'the dwarf not reached in khuzdul');
        const test = d[1] && dq0Rep(d[1], 'dslot', { kind: C.RS_TEST })[0];
        this.notes = [JSON.stringify(test && { steps: test.steps })];
        const sc = out.slice(out.indexOf('cat /ram/s.hm'));
        if (!/\nlanguage (khuzdul|sindarin)=\d+/.test(sc)) f.push('a feudal Scribe with no language line: ' + sc.slice(0, 600));
        return f;
      },
      sdcard: true
    },
    // ---- (Its end)
    {
      name: 'dq0trade', outfit: true, near: ['denizens', 'money'], what: "Dingus Quest Zero's market and entertaining (2026-11-02: DENIZENS.md's trading, HOUSE.md's the market, for review), by the denizens' sway, the things changing hands and the words: a hand-written theme's bandits (seed 1, dq0kit's), one put beside the character, friendly, at each command (dq0Poke's); given 8 pennies without a \"to\" (\"give the bandit 8 pennies\": the one given it the line's first word, SW_GIVE, taken); what it would give for the flask of oil asked (SW_OFFER, half its worth friendly: 'would give you 1 penny'); the oil sold to it (SW_SELL: it takes the oil, FT_GOT, and hands over its pennies, FT_GAVE, by the character's own way with things, the world's wfetch.c; the character's flask gone, its pennies one more); its price asked back (SW_PRICE: 'asks'), named Bob and bought back from it (SW_BUY, by the name given: the character's pennies taken, the oil handed over, the flask the character's again); a rope sold it and haggled for (SW_HAGGLE, the book's Rhetoric in its tongue, Rhetoric 95: its price under the price asked, that price paid); sung to, indifferent (SW_ENTERTAIN: Singing, the referee's); the name given held every way the bandit's told after it (WORLD-MODEL.md's section 7, only seen names: a stir's, the first words', its deeds', a look's, around's: Bob, not 'a bandit' from the senses' look before the naming, nor one come and one gone, fix5's)",
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['echo ml rhe 95 >> /ram/c.hm', 'echo wealth 6000 >> /ram/c.hm', 'mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k rope -S /ram/s.sc',
        'inventory', 'give the bandit 8 pennies', 'what will you give for the oil', 'sell the oil to the bandit', 'inventory', 'how much for the oil',
        'name the bandit bob', 'buy the oil from bob', 'inventory', 'drop the rope', 'sell the rope to bob', 'how much for the rope', 'inventory', 'haggle for the rope', 'inventory', 'sing to bob', 'look', 'around', 'quit', 'echo $status'] })) },
      start(m) {
        dq0Scene(m, ['inventory', 'give the bandit 8 pennies', 'what will you give for the oil', 'sell the oil to the bandit', 'how much for the oil', 'name the bandit bob'].map(line => ({ g: 1, line, n: 1, name: 'bandit', set: { attitude: 4, doing: 0 }, beside: 4,
          rig: line[0] === 'g' ? [{ kind: 'TEST', a: 'P_PERSUADE', grade: 'pass' }] : undefined }))   // (The gift's test the world's since one17c's, its keyed dice its own: passed, the market's coins to come)
          .concat(['buy the oil from bob', 'sell the rope to bob', 'how much for the rope', 'haggle for the rope', 'sing to bob'].map(line => ({ g: 1, line, n: 1, name: 'Bob', set: { attitude: line[1] === 'i' ? 3 : 4, doing: 0 }, beside: 4,
            call: (h, L, K, at, named) => { for (let k = 0; k < L.nactors; k++) if (named(k) === 'Bob') for (let i = 0; i < 4; i++) h[at(k) + L.aReady + i] = h[L.hubNow + i]; } }))));
        // (Bob free to act at once as each line's typed, dice2: its keyed waits had it hand the oil over a line late)
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out);
        const sw = (line, want, what) => { const t = T.of(line); if (!t || !dq0Rep(t, 'sway', want).length) f.push(what + ' (' + JSON.stringify(t && t.replies.filter(r => r.req === 'sway')) + ')'); return t; };
        const oil = st => dq0Carried(st).filter(i => i.name === 'flask of oil').length;
        const pennies = st => dq0Carried(st).filter(i => i.name === 'pennies').reduce((n, i) => n + i.qty, 0);
        const i0 = T.of('inventory');
        if (!i0 || !i0.after || !oil(i0.after)) return ['no flask of oil to trade at the start'];
        const g = T.of('give the bandit 8 pennies');     // (The gift the world's since one17c's: offered, E_TASK TE_GIFT)
        if (!g || !dq0Ev(g, 'E_TASK', { te: 'TE_GIFT', how: 'GF_OFFER' }).length) f.push('the pennies not given without "to" (' + (g && dq0Evs(g)) + ')');
        if (g && !dq0Ev(g, 'E_TASK', { te: 'TE_FETCHED', ft: 'FT_GOT' }).length) f.push('the gift not taken (' + dq0Evs(g) + ')');
        sw('what will you give for the oil', { kind: 'SW_OFFER', result: 'SR_OK' }, 'no offer for the oil');
        if (!/The bandit would give you \d+ penn(y|ies) for your oil\./.test(s)) f.push('the offer not told');
        const se = sw('sell the oil to the bandit', { kind: 'SW_SELL', result: 'SR_OK' }, 'the oil not sold');
        const evs = t => T.filter(u => u.k >= t.k && u.k <= t.k + 1).flatMap(u => dq0Ev(u, 'E_TASK', { te: 'TE_FETCHED' })).map(e => e.ft);
        if (se && (!evs(se).includes('FT_GOT') || !evs(se).includes('FT_GAVE'))) f.push('the sale\'s things not changing hands: ' + JSON.stringify(evs(se)));
        const i1 = T.after(se, 'inventory');
        if (!i1 || !i1.after || oil(i1.after) !== oil(i0.after) - 1) f.push('the oil still the character\'s after the sale');
        if (i1 && i1.after && pennies(i1.after) <= pennies(i0.after) - 8) f.push('no pennies for the oil: ' + pennies(i1.after));
        sw('how much for the oil', { kind: 'SW_PRICE', result: 'SR_OK' }, 'no price asked for the oil');
        if (!/The bandit asks \d+ penn(y|ies) for the oil\./.test(s)) f.push('the price not told');
        const b = sw('buy the oil from bob', { kind: 'SW_BUY', result: 'SR_OK' }, 'the oil not bought back (from one by the name it was given)');
        if (b && (!evs(b).includes('FT_GOT') || !evs(b).includes('FT_GAVE'))) f.push('the purchase\'s things not changing hands: ' + JSON.stringify(evs(b)));
        const i2 = T.after(b, 'inventory');
        if (!i2 || !i2.after || oil(i2.after) !== oil(i0.after)) f.push('the oil not the character\'s again');
        // (A haggle's price, Rhetoric 95: the rope sold it, its price asked, haggled down; the money paid the price agreed)
        sw('sell the rope to bob', { kind: 'SW_SELL', result: 'SR_OK' }, 'the rope not sold');
        const h = sw('haggle for the rope', { kind: 'SW_HAGGLE', result: 'SR_OK', grade: v => v > 0 }, 'not haggled down');
        const ask = /Bob asks (\d+) penn(?:y|ies) for the rope\./.exec(s), got = /Bob (?:gives way|gives a little), and agrees: (\d+) penn(?:y|ies) for the rope\./.exec(s);
        if (!ask || !got || +got[1] >= +ask[1]) f.push('the haggled price not under the price asked: ' + (ask && ask[1]) + ', ' + (got && got[1]));
        const before = T.after(T.of('how much for the rope'), 'inventory'), after = T.after(h, 'inventory');
        if (got && before && after && before.after && after.after && pennies(before.after) - pennies(after.after) !== +got[1])
          f.push('not the haggled price paid: ' + pennies(before.after) + ' then ' + pennies(after.after) + ', agreed ' + got[1]);
        if (after && after.after && !dq0Carried(after.after).some(i => i.name === 'rope')) f.push('the rope not bought back');
        sw('sing to bob', { kind: 'SW_ENTERTAIN', result: 'SR_OK' }, 'not sung to');   // (Indifferent: the referee's Singing tested)
        if (!/You sing for Bob\. (They're delighted|They're pleased|They're bored|They aren't moved)/.test(s)) f.push('the song not told');
        // (The name given held: after it the bandit's told as Bob every way, its stir's, the first words', a look's, around's;
        // not by its kind from the senses' look before the naming, nor the same one come and gone, fix5's)
        const nb = s.slice(s.indexOf('The bandit is Bob now.') + 22), ans = l => nb.split('> ' + l).slice(-1)[0].split('> ')[0];
        if (/\([A-Z]\) (A|The) bandit|[Tt]he bandit[^.]* is gone from sight|look for the bob/.test(nb)) f.push('the bandit told by its kind once named Bob: ' + nb.slice(0, 600));
        if (!/^\s*Something stirs\. \([A-Z]\) Bob, /.test(nb)) f.push('the stir after the naming not of Bob: ' + nb.slice(0, 200));
        if (!/You look for Bob\./.test(ans('sing to bob'))) f.push('the song\'s first words not of Bob: ' + ans('sing to bob'));
        if (!/\([A-Z]\) Bob, /.test(ans('look'))) f.push('the look not of Bob: ' + ans('look'));
        if (!/\([A-Z]\) Bob, /.test(ans('around'))) f.push('around not of Bob: ' + ans('around'));
        if (f.length) f.push(s.slice(s.indexOf('> buy the oil'), s.indexOf('> buy the oil') + 2500));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0allydoor', outfit: true, near: ['denizens'], what: "Dingus Quest Zero's ally's errand at a door (2026-11-02: DENIZENS.md's allies, its errands by the one path; the parser's order words open, close, unlock): seed 1's bandits (dq0denportal's), the character opens the door ahead and shuts it again; a bandit put beyond it (dq0DoorScene's) and made the character's ally (dq0Poke's, the same line); \"ask the bandit to open the door\" (SW_ORDER, OR_OPEN, the door the character's own command finds: its square) and waited for: the ally opens it by the character's code for every actor (its mind's I_PORTAL, the world's wport.c: E_DEN DE_OPENS at the door's square, 'The bandit opens the door.')",
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc',
        'open the door', 'close the door', 'look', 'ask the bandit to open the door', 'wait', 'wait', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'look', n: 1, name: 'bandit', set: { attitude: 5, doing: 0 } }, { g: 1, line: 'ask the bandit to open the door', n: 1, name: 'bandit', set: { attitude: 5 } }]);
        dq0DoorScene(m, 'look', 'bandit');
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), { K } = m.dq0.layout(), OPENS = dq0Den(K, 'PORTAL.OPENED');
        if (!m.door) return ['the scene not set: no bandit near, or no door ahead with a floor beyond it: ' + JSON.stringify(m.doorWhy)];
        const a = T.of('ask the bandit to open the door');
        if (!a || !dq0Rep(a, 'sway', { kind: 'SW_ORDER', order: 'OR_OPEN', result: 'SR_OK' }).length) f.push('the ally not asked to open the door (' + JSON.stringify(a && a.replies.filter(r => r.req === 'sway')) + ')');
        if (!/The bandit goes to the door\./.test(s)) f.push('its going not told: "The bandit goes to the door."');
        const opens = T.filter(t => a && t.k >= a.k).flatMap(t => t.dens).filter(e => e.who === m.door.k + 1 && dq0Act(K, e) === OPENS);
        if (!opens.length) f.push('the ally never opened the door (E_PORTAL:den PO_OPENED)');
        for (const e of opens) if (e.w1 !== m.door.door[0] || e.w2 !== m.door.door[1]) f.push('a door opened not the one asked: ' + [e.w1, e.w2]);
        if (!/The bandit opens the door\./.test(s)) f.push('its opening not seen: "The bandit opens the door."');
        if (f.length) f.push(s.slice(s.indexOf('> look'), s.indexOf('> look') + 1500));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0parbar', outfit: true, meaning: true, near: ['denizens'], what: "Dingus Quest Zero's one path for every actor, closures (ONE-PATH.md's stage 2, 2026-11-21: the act audit's G-5, a denizen's bar): a door barred and its bar lifted out by the character and by an ally, by the same code (wdoor.c's PA_BAR and PA_LIFT, the act table's bar and lift rows: their time, twice the actor's step, and their noise, quiet, at the door).  dq0allydoor's scene (seed 1's bandits, the door ahead opened and shut, a bandit put beyond it and made the character's ally, asked to wait), the door given brackets and barred from the character's side (its portal record's state, bar side and features poked as 'look' is typed), the character's bar (dq0 -k bar) made wide enough to span it: 'unbar the door' (PO_LIFTED: E_NOISE by the lift row at the door), 'bar the door' (PO_REBARRED: by the bar row); then the door unbarred again, its bar side the bandit's and the bar lying at the bandit's feet (poked as the first wait's typed): 'ask the bandit to bar the door' (OR_BAR, its errand's PA_BAR: the widest bar in its reach, wport.c's den_bar, the character's own rule) bars it (E_DEN DE_BARS at the door by the bar row: 'The bandit sets the bar in its brackets: the door is barred.', or a bar dropping; played as a bar, as the character's is); a denizen could set no bar before (wk.link was its picking)",
      init: 't_rc', cycles: 3000e6,
      machine: { ymLog: true, input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k bar -S /ram/s.sc',
        'open the door', 'close the door', 'look', 'ask the bandit to wait', 'unbar the door', 'bar the door', 'wait', 'ask the bandit to bar the door', 'wait', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'look', n: 1, item: { bar: { size: 15 } } }]);
        dq0ParScene(m, ['ask the bandit to wait', 'ask the bandit to bar the door'], (h, o, L, K) => {
          const f = h[L.pcFace], u16 = q => h[q] | h[q + 1] << 8;
          const x = u16(L.pcX) + [0, 1, 1, 1, 0, -1, -1, -1][f], y = u16(L.pcY) + [-1, -1, 0, 1, 1, 1, 0, -1][f];
          const live = !(f & 1) && dq0PortalAt(m, h[L.pcSn], x, y);   // (Its state, 3: barred; its bar's side, 7: the character's; its features, 12: brackets)
          if (live) { live.b[live.o + 3] = (live.b[live.o + 3] & ~1) | 4; live.b[live.o + 7] = ((f >> 1) + 2) & 3; live.b[live.o + 12] |= 4; m.par = { face: f, door: [x, y], sn: h[L.pcSn] }; }
        });
        dq0OnLine(m, 'wait', (h, L, K) => {   // (The door unbarred, its bar side the bandit's, the bar the character set in it at the bandit's feet)
          if (!m.par || !m.door || m.par.bar !== undefined) return;
          const live = dq0PortalAt(m, m.par.sn, ...m.par.door), per = Math.floor(0x2000 / L.itemSize);
          if (live) { live.b[live.o + 3] &= ~5; live.b[live.o + 7] = m.par.face >> 1; }
          for (let i = 1; i < L.nitems; i++) {
            const b = m.dq0.bank(L.item0 + Math.floor(i / per)), q = (i % per) * L.itemSize;
            if (b && b[q + L.iKind] === K.KI_BAR && b[q + L.iWhere] === K.IW_PORTAL) {
              b[q + L.iWhere] = K.IW_SQUARE; b[q + L.iSn] = m.par.sn;
              b[q + L.iX] = m.door.beyond[0] & 255; b[q + L.iX + 1] = m.door.beyond[0] >> 8; b[q + L.iY] = m.door.beyond[1] & 255; b[q + L.iY + 1] = m.door.beyond[1] >> 8;
              m.par.bar = i;
              break;
            }
          }
        });
        dq0Played(m);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), A = dq0Acts(), { K } = m.dq0.layout();
        if (!m.door || !m.par) return ['the scene not set: no bandit near, or no door ahead with a floor beyond it: ' + JSON.stringify(m.doorWhy)];
        const [dx, dy] = m.door.door;
        for (const [line, r, po] of [['unbar the door', A.lift, 'PO_LIFTED'], ['bar the door', A.bar, 'PO_REBARRED']]) {
          const t = T.of(line);
          if (!dq0Ev(t, 'E_PORTAL', { po }).length) { f.push('"' + line + '" not ' + po + ': ' + dq0Evs(t)); continue; }
          const me = dq0Ev(t, 'E_NOISE', { a: r.loud, b: r.nz });
          if (!me.length) f.push('"' + line + '" made no noise by its row (E_NOISE ' + r.loud + ', ' + r.nz + '): ' + dq0Evs(t));
          else if (me[0].w1 !== dx || me[0].w2 !== dy) f.push('"' + line + '"\'s noise not at the door: ' + [me[0].w1, me[0].w2]);
        }
        if (m.par.bar === undefined) f.push('the character\'s bar not found set in the door\'s brackets as the first wait was typed');
        const a = T.of('ask the bandit to bar the door');
        if (a.k < 0 || !dq0Rep(a, 'sway', { kind: 'SW_ORDER', order: 'OR_BAR', result: 'SR_OK' }).length) f.push('the ally not asked to bar the door (' + JSON.stringify(a.replies.filter(r => r.req === 'sway')) + ')');
        const dens = T.filter(t => a.k >= 0 && t.k >= a.k).flatMap(t => t.dens).filter(e => dq0Act(K, e) >= 0 && e.who === m.door.k + 1);
        const bars = dens.filter(e => dq0Act(K, e) === dq0Told(A.bar));
        if (!bars.length) f.push('the ally never barred the door (E_PORTAL:den PO_REBARRED): ' + JSON.stringify(dens.map(e => [dq0Act(K, e), e.b, e.w1, e.w2])));
        for (const e of bars) {
          if (e.b !== A.bar.loud) f.push('the ally\'s bar not by its row: loud ' + e.b + ' not ' + A.bar.loud);
          if (e.w1 !== dx || e.w2 !== dy) f.push('the ally barred a door not the one asked: ' + [e.w1, e.w2]);
        }
        if (bars.length && !/The bandit sets the bar in its brackets: the door is barred\.|a bar dropping/.test(s)) f.push('its barring neither seen nor heard');
        if (bars.length && !m.played.some(p => p.who === m.door.k + 1 && p.snd === WSND.bar)) f.push('its barring not played as a bar (the world\'s *bar), as the character\'s is: ' + JSON.stringify(m.played.filter(p => p.who)));
        this.notes = ['the ally after its order: ' + dens.map(e => e.a).join(' ')];
        if (f.length) f.push(s.slice(s.indexOf('> unbar the door'), s.indexOf('> unbar the door') + 1800));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0parpick', outfit: true, meaning: true, near: ['denizens'], what: "Dingus Quest Zero's one path for every actor, closures (ONE-PATH.md's stage 2, 2026-11-21: the act audit's B4, a lock picked only with lockpicks, every actor's): a door's lock picked by the character and by an ally by the same code (wdoor.c's PA_PICK: a minute's timed work, the act table's picking row its time and noise, quiet, at the door; the referee's P_PICKLOCK at the lock's steps): dq0allydoor's scene (seed 1's bandits, the character with lockpicks, dq0 -k), the door locked (its portal record's state and lock poked as 'look' is typed), the bandit asked to wait; 'pick the lock' (E_NOISE by the picking row at the door, RS_TEST P_PICKLOCK, actor 0); the door locked again (as the first wait's typed); 'ask the bandit to pick the door' (OR_PICK, its errand's PA_PICK, begun and done, with its own lockpicks, a bandit's purse's: outfits.txt) (E_DEN DE_PICKING by the row, RS_TEST P_PICKLOCK of its own sheet at the same steps); then every denizen's lockpicks taken from it and the door locked again (as the third wait's typed): asked again, it can't (PO_NO_PICKS, no test): a robber picked with none before",
      init: 't_rc', cycles: 4000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k lockpicks -S /ram/s.sc',
        'open the door', 'close the door', 'look', 'ask the bandit to wait', 'pick the lock', 'wait', 'ask the bandit to pick the door', 'wait 2 minutes', 'wait',
        'ask the bandit to pick the door', 'wait 2 minutes', 'quit', 'echo $status'] })) },
      start(m) {
        dq0ParScene(m, ['ask the bandit to wait', 'ask the bandit to pick the door'], (h, o, L, K) => {
          const f = h[L.pcFace], u16 = q => h[q] | h[q + 1] << 8;
          const x = u16(L.pcX) + [0, 1, 1, 1, 0, -1, -1, -1][f], y = u16(L.pcY) + [-1, -1, 0, 1, 1, 1, 0, -1][f];
          const live = !(f & 1) && dq0PortalAt(m, h[L.pcSn], x, y);   // (Its state, 3: locked; its lock, 4: three steps worse)
          if (live) { live.b[live.o + 3] = (live.b[live.o + 3] & ~1) | 2; live.b[live.o + 4] = 3; m.par = { door: [x, y], sn: h[L.pcSn], waits: 0 }; }
        });
        dq0OnLine(m, 'wait', (h, L, K) => {   // (Each wait: the door locked again; the second, every denizen's lockpicks a rope)
          if (!m.par) return;
          const live = dq0PortalAt(m, m.par.sn, ...m.par.door);
          if (live) live.b[live.o + 3] = (live.b[live.o + 3] & ~1) | 2;
          if (++m.par.waits === 2) {
            const per = Math.floor(0x2000 / L.itemSize);
            m.par.taken = 0;
            for (let i = 1; i < L.nitems; i++) {
              const b = m.dq0.bank(L.item0 + Math.floor(i / per)), q = (i % per) * L.itemSize;
              if (b && b[q + L.iKind] === K.KI_LOCKPICKS && b[q + L.iWhere] !== K.IW_ACTOR && b[q + L.iWhere] !== K.IW_SQUARE) { b[q + L.iKind] = K.KI_ROPE; m.par.taken++; }
            }
          }
        });
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), A = dq0Acts(), { K } = m.dq0.layout();
        if (!m.door || !m.par) return ['the scene not set: no bandit near, or no door ahead with a floor beyond it: ' + JSON.stringify(m.doorWhy)];
        const [dx, dy] = m.door.door, k = m.door.k + 1;
        const p = T.of('pick the lock'), me = dq0Ev(p, 'E_NOISE', { a: A.picking.loud, b: A.picking.nz });
        if (!me.length) f.push('the character\'s picking made no noise by its row (E_NOISE ' + A.picking.loud + ', ' + A.picking.nz + '): ' + dq0Evs(p));
        else if (me[0].w1 !== dx || me[0].w2 !== dy) f.push('the character\'s picking not heard at the door: ' + [me[0].w1, me[0].w2]);
        const tests = T.flatMap(t => t.replies.map(q => Object.assign({ line: t.k }, q))).filter(q => q.kind === K.RS_TEST && q.a === A.picking.p);
        const a1 = T.of('ask the bandit to pick the door'), a2 = a1.k < 0 ? a1 : T.of('ask the bandit to pick the door', a1.k + 1);
        const mine = tests.filter(q => q.actor === 0), theirs = tests.filter(q => q.actor === k && q.line >= a1.k && (a2.k < 0 || q.line < a2.k));
        const after = tests.filter(q => q.actor === k && a2.k >= 0 && q.line >= a2.k);
        if (!mine.length) f.push('the character\'s picking not tested (RS_TEST P_PICKLOCK, actor 0)');
        if (a1.k < 0 || !dq0Rep(a1, 'sway', { kind: 'SW_ORDER', order: 'OR_PICK', result: 'SR_OK' }).length) f.push('the ally not asked to pick the lock (' + JSON.stringify(a1.replies.filter(r => r.req === 'sway')) + ')');
        const dens = T.filter(t => a1.k >= 0 && t.k >= a1.k && (a2.k < 0 || t.k < a2.k)).flatMap(t => t.dens).filter(e => dq0Act(K, e) >= 0 && e.who === k);
        const picking = dens.filter(e => dq0Act(K, e) === dq0Told(A.picking));
        if (!picking.length) f.push('the ally never picked at the lock (E_TASK:den LT_PICK): ' + JSON.stringify(dens.map(e => [dq0Act(K, e), e.b])));
        for (const e of picking) {
          if (e.b !== A.picking.loud) f.push('the ally\'s picking not by its row: loud ' + e.b + ' not ' + A.picking.loud);
          if (e.w1 !== dx || e.w2 !== dy) f.push('the ally picked at a door not the one asked: ' + [e.w1, e.w2]);
        }
        if (!theirs.length) f.push('the ally\'s picking not tested by its own sheet (RS_TEST P_PICKLOCK, its actor)');
        if (mine.length && theirs.length && mine[0].steps !== theirs[0].steps) f.push('the same lock picked at different steps: the character\'s ' + mine[0].steps + ', the ally\'s ' + theirs[0].steps);
        if (!m.par.taken) f.push('no denizen\'s lockpicks found to take as the second wait was typed');
        if (after.length) f.push('the ally picked the lock with no lockpicks (RS_TEST P_PICKLOCK after they were taken)');
        if (a2.k >= 0 && T.filter(t => t.k >= a2.k).flatMap(t => t.dens).some(e => e.who === k && dq0Act(K, e) === dq0Told(A.picking))) f.push('the ally set to picking with no lockpicks (E_TASK:den LT_PICK)');
        this.notes = ['steps ' + (mine[0] && mine[0].steps) + ' ' + (theirs[0] && theirs[0].steps) + '; picked: the character ' + (mine.length > 0 && mine[mine.length - 1].grade > 0) + ', the ally ' + (theirs.length > 0 && theirs[theirs.length - 1].grade > 0)];
        if (f.length) f.push(s.slice(s.indexOf('> pick the lock'), s.indexOf('> pick the lock') + 2000));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0parsave', outfit: true, meaning: true, near: ['denizens', 'save'], what: "Dingus Quest Zero's actors' long tasks kept with the game (WORLD-MODEL.md's Ti3, the save is the whole state; the one-path plan's step 2, one2's, 2026-11-26: the hub's dtask, world.dat's after the strata, SAVE_FORMAT 47): dq0parpick's scene (seed 1's bandits, dq0allydoor's, the door ahead locked as 'look' is typed), the bandit asked to wait, then to pick the door: its lock half picked (its slot, a minute's timed work, under way as 'quit' is typed: the quit's save), the game carried on (the door locked again: a scene's, no change record), the bandit come again with its picking as it was (its slot's verb and end the same, by its denizen's number), and its end at its time: its slot let go at the kept end's clock (the hub's dtask written then), the referee's P_PICKLOCK asked (rigged to pass), the door unlocked",
      init: 't_rc', cycles: 4000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k lockpicks -S /ram/s.sc',
        'open the door', 'close the door', 'look', 'ask the bandit to wait', 'ask the bandit to pick the door', 'wait', 'quit',
        'dq0 -p t -d /ram/g', 'wait 2 minutes', 'look', 'quit', 'echo $status'] })) },
      start(m) {
        const H = require('../../../games/dq0/hubgen.js').load(), DT = H.off('hub', 'dtask'), DS = H.size('dtask');
        dq0ParScene(m, ['ask the bandit to wait', 'ask the bandit to pick the door'], (h, o, L, K) => {
          const f = h[L.pcFace], u16 = q => h[q] | h[q + 1] << 8;
          const x = u16(L.pcX) + [0, 1, 1, 1, 0, -1, -1, -1][f], y = u16(L.pcY) + [-1, -1, 0, 1, 1, 1, 0, -1][f];
          const live = !(f & 1) && dq0PortalAt(m, h[L.pcSn], x, y);   // (Its state, 3: locked; its lock, 4: three steps worse)
          if (live) { live.b[live.o + 3] = (live.b[live.o + 3] & ~1) | 2; live.b[live.o + 4] = 3; m.par = { door: [x, y], sn: h[L.pcSn] }; }
        });
        const slots = (h, L) => [...Array(L.nactors).keys()].map(k => {   // (Each actor's slot, the hub's dtask, and its number)
          const o = L.actor + k * L.actorSize;
          return { k, verb: h[DT + DS * k], end: h[DT + DS * k + 2] | h[DT + DS * k + 3] << 8, did: h[o + L.aDid] | h[o + L.aDid + 1] << 8, state: h[o + L.aState] };
        });
        m.kept = []; m.ends = [];
        const r = m.dq0, h0 = r.hook, { L } = m.dq0.layout();   // (Each slot's end, the world's: its verb let go, the clock then)
        let kk = null;
        r.hook = (k, o, v) => {
          h0(k, o, v);
          if (!m.g2 || v || o < DT || o >= DT + DS * L.nactors || (o - DT) % DS) return;
          const b0 = m.dq0.bank(0);
          if (kk === null) { const b = m.sharedBanks(); kk = Object.keys(b).map(Number).find(j => b[j] === b0); }
          if (k === kk) m.ends.push({ k: (o - DT) / DS, now: (b0[L.now] | b0[L.now + 1] << 8 | b0[L.now + 2] << 16 | b0[L.now + 3] << 24) >>> 0 });
        };
        dq0Scene(m, [{ g: 1, line: 'quit', n: 1, call: (h, L, K) => { m.kept.push(slots(h, L)); } },
          { g: 2, line: 'wait 2 minutes', n: 1, call: (h, L) => {   // (The slots as carried on; the door locked again, the scene's
            m.kept.push(slots(h, L));
            m.g2 = true;                //   poke of the cache in game 1 no change record of the save's)
            const q = m.par && dq0PortalAt(m, m.par.sn, ...m.par.door);
            if (q) { q.b[q.o + 3] = (q.b[q.o + 3] & ~1) | 2; q.b[q.o + 4] = 3; }
          }, rig: [{ kind: 'TEST', a: 'P_PICKLOCK', grade: 'pass' }] },
          { g: 2, line: 'look', n: 1, call: (h, L) => { const q = m.par && dq0PortalAt(m, m.par.sn, ...m.par.door); m.locked = q ? q.b[q.o + 3] & 2 : -1; } }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], A = dq0Acts(), { K } = m.dq0.layout(), [a, b] = m.kept || [];
        if (!m.door || !m.par) return ['the scene not set: no bandit near, or no door ahead with a floor beyond it: ' + JSON.stringify(m.doorWhy)];
        if (!a || !b) return ['the slots not read as it quit and as it was carried on: ' + JSON.stringify(m.kept)];
        const s = a.find(x => x.state && x.verb === K.PA_PICK + 1);
        if (!s) return ['no actor at its picking as it quit (the hub\'s dtask): ' + JSON.stringify(a)];
        const r = b.find(x => x.state && x.did === s.did);
        if (!r) return ['the bandit (denizen ' + s.did + ') not come again, carried on: ' + JSON.stringify(b)];
        if (r.verb !== s.verb || r.end !== s.end) f.push('its picking not carried on as it was kept: ' + JSON.stringify(s) + ' then ' + JSON.stringify(r));
        const g2 = T.find(t => /^dq0 -p t -d /.test(t.line)), later = T.filter(t => g2 && t.k > g2.k);
        const tests = later.flatMap(t => t.replies).filter(q => q.kind === K.RS_TEST && q.a === A.picking.p && q.actor === r.k + 1);
        const end = m.ends.find(e => e.k === r.k);
        if (!tests.length) f.push('its picking\'s test not made, carried on (RS_TEST P_PICKLOCK, its actor)');
        if (!end) f.push('its picking never ended, carried on (its slot not let go): ' + JSON.stringify(m.ends));
        else if ((end.now & 0xFFFF) !== s.end) f.push('its picking ended at ' + end.now + ', not at its kept end (' + s.end + ', the clock\'s low word)');
        if (m.locked !== 0) f.push('the door not unlocked after: ' + m.locked);
        this.notes = ['kept ' + JSON.stringify(s) + ', carried on ' + JSON.stringify(r) + ', ended at ' + (end && end.now) + ', ends ' + JSON.stringify(m.ends)];
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0parslam', outfit: true, meaning: true, near: ['denizens'], what: "Dingus Quest Zero's one path for every actor, closures (ONE-PATH.md's stage 2, 2026-11-21: the act audit's G-20, the character's slam): 'slam the door' (a new verb: PA_SLAM, wdoor.c's shut, every actor's) slams the door ahead shut by the act table's slam row, as a fleeing denizen's is (dq0denportal's bandit: PA_SLAM its mind's now, its noise the same row's): PO_SLAMMED, 'You slam the door shut.' (the piece @slam, DEN.slams' too), heard by the minds (E_NOISE by the row, louder than a shut, at the door) and played as a door shutting (the world's *shut); 'slam the case' shuts the case as 'close' does",
      init: 't_rc', cycles: 1500e6,
      machine: { ymLog: true, input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k case -S /ram/s.sc',
        'open the door', 'slam the door', 'drop the case', 'open the case', 'slam the case', 'quit', 'echo $status'] })) },
      start(m) {
        dq0Played(m);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), A = dq0Acts(), { K } = m.dq0.layout();
        const t = T.of('slam the door'), o = dq0Ev(T.of('open the door'), 'E_NOISE', { a: A.open.loud, b: A.open.nz });
        if (!dq0Ev(t, 'E_PORTAL', { po: 'PO_SLAMMED' }).length) f.push('"slam the door" not PO_SLAMMED: ' + dq0Evs(t));
        if (!/> slam the door[^>]*You slam the door shut\./.test(s)) f.push('"slam the door" not "You slam the door shut."');
        const me = dq0Ev(t, 'E_NOISE', { a: A.slam.loud, b: A.slam.nz });
        if (!me.length) f.push('the slam made no noise by its row (E_NOISE ' + A.slam.loud + ', ' + A.slam.nz + '): ' + dq0Evs(t));
        else if (o.length && (me[0].w1 !== o[0].w1 || me[0].w2 !== o[0].w2)) f.push('the slam not heard at the door: ' + [me[0].w1, me[0].w2]);
        if (A.slam.loud <= A.shut.loud) f.push('the slam row no louder than the shut row');
        if (dq0Told(A.slam) !== dq0Den(K, 'PORTAL.SLAMMED')) f.push('the slam row not the fleeing denizen\'s E_PORTAL:den PO_SLAMMED');
        if (!m.played.some(p => p.who === 0 && p.snd === WSND.shut)) f.push('the slam not played as a door shutting (the world\'s *shut)');
        if (!/> slam the case[^>]*You close the case\./.test(s)) f.push('"slam the case" not "You close the case."');
        if (f.length) f.push(s.slice(s.indexOf('> open the door'), s.indexOf('> open the door') + 1200));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0parwin', outfit: true, meaning: true, near: ['denizens'], what: "Dingus Quest Zero's one path for every actor, closures (ONE-PATH.md's stage 2, 2026-11-21: the act audit's G-6, a denizen at a window): a window's shutters opened and shut by the character and by an ally by the same code (wdoor.c's, a window's shutters a door's: the act table's wopen and wshut rows, a door's numbers, told as shutters), wport.c taking a window now (its shutters, its bars bent, its pane worked out; climbed through not yet, the climb's): dq0sky's window (seed 1, dq0sky=1: a window on the surface to the east, given shutters, shut, as 'open the window' is typed), a hand-written theme's bandits; 'open the window', 'close the window' (E_NOISE by the rows at the window), the character stepped back from it and a bandit put before the window (dq0Poke's beside, the way the character faces) and made its ally; 'ask the bandit to open the window' (OR_OPEN, the errand's window: E_DEN DE_WOPENS at the window by the wopen row, 'The bandit opens the shutters.' or shutters opening), 'ask the bandit to close the window' (DE_WSHUTS by the wshut row)",
      init: 't_rc', cycles: 3000e6,
      machine: { ymLog: true, input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo sky 1 >> /ram/s.sc', 'echo hour 12 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc',
        'look east', 'open the window', 'close the window', 'step back', 'look', 'ask the bandit to open the window', 'wait', 'ask the bandit to close the window', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        dq0OnLine(m, 'open the window', (h, L, K) => {   // (The nearest window given shutters, shut: its portal record's parts, 8, and state, 3)
          const u16 = q => h[q] | h[q + 1] << 8, px = u16(L.pcX), py = u16(L.pcY);
          for (let r = 1; r <= 3 && !m.win; r++) for (let dy = -r; dy <= r && !m.win; dy++) for (let dx = -r; dx <= r && !m.win; dx++) {
            const p = dq0PortalAt(m, h[L.pcSn], px + dx, py + dy);
            if (p && p.b[p.o + 2] === 1) { p.b[p.o + 8] |= 2; p.b[p.o + 3] &= ~1; m.win = [px + dx, py + dy]; }
          }
        });
        dq0Scene(m, [{ g: 1, line: 'look', n: 1, name: 'bandit', beside: 'face', set: { attitude: 5, doing: 0 } },
          ...['ask the bandit to open the window', 'ask the bandit to close the window'].map(line => ({ g: 1, line, n: 1, name: 'bandit', set: { attitude: 5 } }))]);
        dq0Played(m);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), A = dq0Acts(), { K } = m.dq0.layout();
        let win = null;
        for (const [line, r] of [['open the window', A.wopen], ['close the window', A.wshut]]) {
          const t = T.of(line), me = dq0Ev(t, 'E_NOISE', { a: r.loud, b: r.nz });
          if (!dq0Ev(t, 'E_PORTAL', { po: line[0] === 'o' ? 'PO_OPENED' : 'PO_CLOSED' }).length) f.push('"' + line + '" not done: ' + dq0Evs(t));
          if (!me.length) f.push('"' + line + '" made no noise by its row (E_NOISE ' + r.loud + ', ' + r.nz + '): ' + dq0Evs(t));
          else win = win || [me[0].w1, me[0].w2];
        }
        if (!win) return f.concat(['no window worked by the character: ' + s.slice(s.indexOf('> look southwest'), s.indexOf('> look southwest') + 1200)]);
        const dens = T.flatMap(t => t.dens).filter(e => dq0DoorAct(K, e));
        for (const [line, r, words] of [['ask the bandit to open the window', A.wopen, /The bandit opens the shutters\.|shutters opening/], ['ask the bandit to close the window', A.wshut, /The bandit closes the shutters\.|shutters shutting/]]) {
          const a = T.of(line);
          if (a.k < 0 || !dq0Rep(a, 'sway', { kind: 'SW_ORDER', result: 'SR_OK' }).length) f.push('"' + line + '" not taken (' + JSON.stringify(a.replies.filter(q => q.req === 'sway')) + ')');
          const e = dens.filter(e => dq0Act(K, e) === dq0Told(r));
          if (!e.length) f.push('the ally never ' + r.name + ' (its told ' + dq0Told(r) + '): ' + JSON.stringify(dens.map(e => [dq0Act(K, e), e.b, e.w1, e.w2])));
          for (const x of e) {
            if (x.b !== r.loud) f.push('the ally\'s ' + r.name + ' not by its row: loud ' + x.b + ' not ' + r.loud);
            if (x.w1 !== win[0] || x.w2 !== win[1]) f.push('the ally worked a window not the character\'s: ' + [x.w1, x.w2] + ' not ' + win);
          }
          if (e.length && r === A.wshut && !words.test(s)) f.push('the ally\'s ' + r.name + ' neither seen nor heard as shutters');   // (Its opening,
                                                //   quiet (2), told or not by the UI's hearing rule as a door's opening is: caps.c's den_heard)
        }
        if (/The bandit opens the door\.|The bandit closes the door\./.test(s)) f.push('the ally\'s shutters told as a door\'s');
        if (f.length) f.push(s.slice(s.indexOf('> look east'), s.indexOf('> step back') + 1500));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0letdens', near: ['denizens', 'parser'], what: "Dingus Quest Zero's designators, step 4 (the user's design, 2026-11-06, DECISIONS.md's: \"denizens numbered first\"): at seed 3 (-T) three giant rats in sight, each a capital before the things' (the bones'), shown in the look's sentences ((A, C) Two giant rats ... (B) A giant rat ...) and in around, one a line with where it is; a capital where a denizen's name goes (look at B: how it seems, the one named, the denizens' task told which; talk to C); two rats told apart and each attacked by its letter (the scene set: both senseless beside the character, A to its left, C to its right: attack C finishes C and not A, then attack A finishes A); a capital kept while it's remembered (B still B); each first letter within the user's 720,000 cycles",
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['echo att sta 99 >> /ram/c.hm', 'echo att wil 99 >> /ram/c.hm', 'echo b115200 >/dev/serctl', 'dq0 -p t -s 3 -c /ram/c.hm -k pick -T', ...LETDENS, 'quit',
        ...dq0Paces('dq0 -p t -s 3 -c /ram/c.hm -k pick -T', LETDENS), 'echo $status'] })) },
      start(m) {
        this.timer = dq0Timer(m);
        dq0Asks(m, [3]); dq0PlayLetters(m, 1, 3); dq0WhenFree(m); dq0FightPause(m);   // (Each line typed as the character's free; the played game's
                                                //   scene set by the test's own lines though its letters are that game's: dq0Poke's, 2026-11-20)
        const self = this;
        self.dead = {};
        // (The capital's actor: its record the UI bank's cap's id, CAP_DEN's, the actor's record the byte after its name)
        const capk = (h, L, at, c) => { const u = m.dq0.bank(L.uiBank), o = L.uCap + c * L.ucapSize, id = u[o] | u[o + 1] << 8;
          return id >= 0xFF00 && u[o + 2] === 2 ? [...Array(L.nactors).keys()].find(j => h[at(j) + L.aName] && h[at(j) + L.aDen] === (id & 255)) : undefined; };
        const wary = (h, L) => { for (let k = 0; k < L.nactors; k++) if (h[L.actor + k * L.actorSize + L.aName]) h[L.actor + k * L.actorSize + L.aAttitude] = 2; };
        // (Each game's scene the same: the test's own, and its lines typed again at the menacing pace and as the game is
        // played, dq0Paces', games 2 and 3)
        const scene = g => {
          const pa = { g, line: 'attack C', n: 1, beside: 0, senseless: 6000 }, pc = { g, line: 'attack C', n: 1, beside: 0, senseless: 6000 };
          const pb = { g, line: 'attack C', n: 1, senseless: 60000 };   // (B out of it, senseless where it is: no fight for the test's words)
          const at0 = { g, line: 'attack C', n: 1, call: (h, L, K, at) => { wary(h, L); pa.k = capk(h, L, at, 0); pb.k = capk(h, L, at, 1); pc.k = capk(h, L, at, 2); pa.beside = (h[L.pcFace] + 6) & 7; pc.beside = (h[L.pcFace] + 2) & 7; if (g === 1) { self.ka = pa.k; self.kc = pc.k; } } };
          return ['look', 'around', 'look at B', 'talk to C'].map(line => ({ g, line, n: 1, call: wary })).concat([at0, pa, pb, pc]);
        };
        const note = (line, n = 1) => ({ g: 1, line, n, call: (h, L, K, at, named) => { wary(h, L); self.dead[line] = [self.ka, self.kc].map(k => k === undefined ? '?' : named(k) ? 'up' : 'gone'); } });
        dq0Scene(m, [...scene(1), ...scene(2), ...scene(3), note('attack A'), note('around', 2), note('quit')]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], o = dq0Story(dq0Own(out)).replace(/\[?[#.]{2,}\]? ?/g, ' ').replace(/\s+/g, ' '), seg = [];
        let at = 0;
        for (const l of LETDENS) {
          let i = o.indexOf('> ' + l + ' ', at);
          if (i >= 0 && o.startsWith('> ' + l + ' ', i + l.length + 3)) i += l.length + 3;
          const e = o.indexOf('> ', i + 2);
          seg.push(i < 0 ? '' : o.slice(i + l.length + 3, e < 0 ? undefined : e));
          if (i >= 0) at = i + 2;
        }
        this.notes = LETDENS.map((l, i) => l + ': ' + seg[i].slice(0, 400)).concat(['actors A, C after each: ' + JSON.stringify(this.dead)]);
        const said = (k, re, from = 0) => { const n = LETDENS.indexOf(k, from); if (!re.test(seg[n])) f.push(k + ': not ' + re + ': ' + seg[n].slice(0, 300)); };
        said('look', /\(A, C\) Two giant rats are ahead to your left, 15 feet away\. \(B\) A giant rat is ahead, 10 feet away\./);
        said('look', /\(D\) some bones/);
        said('around', /^\(A\) a giant rat, ahead to your left, 15 feet away \(B\) a giant rat, ahead, 10 feet away \(C\) a giant rat, ahead to your left, 15 feet away \(D\) some bones, ahead to your right/);
        said('look at B', /^You look at the giant rat\. The giant rat seems wary of you\./);   // (Its first words at once, 2026-11-17)
        said('talk to C', /words won't reach it/);
        said('attack C', /You finish the giant rat where it lies\./);
        said('attack A', /You finish the giant rat where it lies\./);
        said('around', /\(D\) some bones, ahead to your right/, 6);   // (A thing's capital kept; the rats finished gone from it)
        if (/\((A|C)\) a giant rat/.test(seg[6])) f.push('around: a rat finished still told: ' + seg[6]);
        const d = this.dead;
        if (!d['attack A'] || d['attack A'][0] !== 'up' || d['attack A'][1] !== 'gone') f.push('attack C: not C finished and A left: ' + JSON.stringify(d));
        if (!d['around'] || d['around'][0] !== 'gone') f.push('attack A: A not finished: ' + JSON.stringify(d));
        // (Every line held, a blow too, in each typing (the test's own, the menacing pace's, the game as played: dq0Paces'):
        // an attack's first words its own, "You close with the giant rat.", not a stir's denizens told before it, 2026-11-17)
        dq0HeldPaces(this, f, this.notes, this.timer, [0, 1, 2], LETDENS.map(l => ({ line: l, want: /^attack/.test(l) ? 'You' : 'You|The|(' })));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0regard', near: ['denizens'], what: 'Dingus Quest Zero\'s gifts, reputation and an ally moving aside (slice 4.8: DENIZENS.md\'s allies and influence, HOUSE.md\'s fetching, gifts and reputation, D10), scenes set by pokes: at seed 21 (dq0fetch\'s game) a giant rat won over and named Grub, the character two squares on and turned round; Grub set in its way as it steps back (the hub\'s actor\'s square, the poke\'s): the step stopped short of it (E_NOWAY, N_DEN), Grub moving aside at once, the step taken again past it; Grub set wary of the character as a ration\'s given it (the poke\'s attitude): its attitude moved by the gift (food, to a beast, the house\'s steps for its worth); set beside the character again (an ally no more, it doesn\'t follow) and given another, its faction\'s regard raised by the two (dq0d\'s head, fatt: a step for its deeds\' points, four)',
      init: 't_rc', cycles: 1400e6,
      machine: { input: dq0Typed(dq0Game({ char: 'hmchar -q -s 5 -u feudal -c hunter -o /ram/a.hm', lines: ['echo ml ani 90 >> /ram/a.hm', 'dq0 -p t -s 21 -c /ram/a.hm -T',
        'befriend the rat', 'befriend the rat', 'name the rat grub', 'move east 2 squares', 'turn around', 'move west 1 square', 'move west 1 square',
        'give 1 ration to grub', 'give 1 ration to grub', 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'befriend the rat', n: 1, rig: RAT_WON }, { g: 1, line: 'befriend the rat', n: 2, call: COAXED(m) },   // (Grub won over in two coaxes: RAT_WON's; seen as it's coaxed again, COAXED's, fix3)
          { g: 1, line: 'move east 2 squares', n: 1, name: 'Grub', beside: 1 },   // (Grub north-east of it, out of its way east, dice2: come to its east side)
          { g: 1, line: 'give 1 ration to grub', n: 2, name: 'Grub', beside: 'face' }]);   // (Before it as the second gift's typed, seen: fix3, a social
          //   verb's hearer perceived, S1; given it behind the character, unseen, till then)
        // (Its scenes: Grub put ahead of the character as the first step back's typed; set wary as the first gift's; the
        // denizens' head's factions' attitudes read as the gifts' lines and the quit are typed)
        const a = m.acia, read = a.read, self = this;
        let typed = '', seen = {};
        self.fatt = {};
        a.read = (r, t) => {
          if (r === 0 && a.rdrf && a.rx === 13 && m.dq0) {
            seen[typed] = (seen[typed] || 0) + 1;
            const { L } = m.dq0.layout(), h = m.dq0.bank(0), at = k => L.actor + k * L.actorSize;
            const grub = h && [...Array(L.nactors).keys()].find(k => String.fromCharCode(...h.subarray(at(k) + L.aName, at(k) + L.aName + 4)) === 'Grub');
            if (h && grub !== undefined) dq0SceneNow(m, (h, L) => {   // (A scene: the hub's copy; a line writing none, none)
              const o = at(grub);
              if (typed === 'move west 1 square' && seen[typed] === 1) {
                const x = h[L.pcX] | h[L.pcX + 1] << 8, y = h[L.pcY] | h[L.pcY + 1] << 8;
                h[o + L.aX] = (x - 1) & 0xFF; h[o + L.aX + 1] = (x - 1) >> 8; h[o + L.aY] = y & 0xFF; h[o + L.aY + 1] = y >> 8;
                self.placed = { x: x - 1, y };
              }
              if (typed === 'give 1 ration to grub' && seen[typed] === 1) h[o + L.aAttitude] = 2;   // (AT_WARY)
              if (typed === 'give 1 ration to grub' && seen[typed] === 2) {   // (Beside it again, where the character was:
                const x = h[L.pcX] | h[L.pcX + 1] << 8;                         //   an ally no more, it doesn't follow)
                h[o + L.aX] = (x + 1) & 0xFF; h[o + L.aX + 1] = (x + 1) >> 8;
                h[o + L.aY] = h[L.pcY]; h[o + L.aY + 1] = h[L.pcY + 1];
              }
              self.fac = h[o + L.aFaction];
            }, null, 'Grub\'s "' + typed + '"', true);
            if (typed === 'give 1 ration to grub' || typed === 'quit') {
              const tk = h[12 + 2], lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
              const hd = parseInt(/^al ([0-9A-F]+) \._hd$/m.exec(lbl)[1], 16);
              self.fatt[typed + seen[typed]] = [...Array(16).keys()].map(f => m.taskRam[tk][hd + 4 + f]);
            }
          }
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) typed = ''; else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      check(m) {
        const T = dq0Turns(m), f = [];
        if (!T.filter(t => t.line === 'befriend the rat').some(t => dq0Rep(t, 'sway', { now: 'AT_ALLIED' }).length)) f.push('the rat not won over');
        const w = T.filter(t => t.line === 'move west 1 square');
        if (!this.placed) f.push('Grub not set in the way');
        dq0Need(f, w[0], 'E_NOWAY', {}, 'the step back not stopped short of Grub');
        const p0 = w[0] && w[0].after && w[0].after.pc, p1 = w[1] && w[1].after && w[1].after.pc;
        if (!p0 || !p1 || p1.x !== p0.x - 1) f.push('the step back not taken past Grub, moved aside (' + JSON.stringify([p0 && [p0.x, p0.y], p1 && [p1.x, p1.y]]) + ')');
        const gs = T.filter(t => t.line === 'give 1 ration to grub');
        const { K } = m.dq0.layout(), seem = gs[0] ? T.filter(t => t.k >= gs[0].k && (!gs[1] || t.k < gs[1].k)).flatMap(t => t.dens || []).filter(e => e.kind === 'E_DEN' && e.a >= K.DE_SEEM0 && e.a <= K.DE_SEEM5).map(e => e.a - K.DE_SEEM0) : [];
        if (seem.length !== 1 || seem[0] <= K.AT_WARY) f.push('the wary rat\'s attitude not moved by the gift (shown: ' + JSON.stringify(seem) + ')');   // (The gift the world's since one17c's, its
        //   taking to heart the minds' on its event: its attitude moved from wary, as shown, DE_SEEM0 + it; the sway's was and now before)
        const b = this.fatt['give 1 ration to grub1'], e = this.fatt['quit1'], k = (this.fac || 0) & 7;
        if (!b || !e || e[k] !== b[k] + 1) f.push('its faction\'s regard not raised a step by the two gifts (' + JSON.stringify([k, b, e, gs.map(t => t.replies.filter(r => r.req === 'sway'))]) + ')');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0denhands', near: ['denizens'], what: "Dingus Quest Zero's denizens and things by the character's rules, the rest of Phase 3C's one path (2026-11-04: DUNGEON.md's one path, DENIZENS.md's things handled, HOUSE.md's denizens handling things, for review), by the world's beats: dq0denfood's garrison (seed 2), rations the character's let fall, a soldier beside them, friendly, made hungry (dq0hungry's way): it takes them up (WB_PICKS), then eats them at its next look (WB_EATS: five minutes, its mind fed: the hub's dig_t TW_ATE, it wants no more); the next game, one takes them up and is fed, a fellow of its faction put beside it, made hungry: handed over (WB_HANDS_TO, the one hand of a thing, the receiver's take rule, the give row: it eats them at its own next look, hungry still); the third, one that's taken them up made to flee (the minds' fled): it lets them fall (WB_DROP), no time, lying where it stood",
      init: 't_rc', cycles: 4000e6,
      machine: { input: (() => {
        const game = d => ['dq0 -p t -s 2 -c /ram/c.hm -T -d /ram/' + d, 'drop the rations', ...Array(12).fill('wait 1 minute'), 'quit'];
        return dq0Typed(dq0Game({ lines: ['echo hour 128 >> /ram/s.sc', 'mkdir /ram/g', 'mkdir /ram/h', 'mkdir /ram/i', "echo 'faction | Guard | manarms | 0-0 | 12 | captain | 0 | u | -' > /ram/g/theme.txt", 'cp /ram/g/theme.txt /ram/h/theme.txt', 'cp /ram/g/theme.txt /ram/i/theme.txt', ...game('g'), ...game('h'), ...game('i'), 'echo $status'] }));
      })() },
      start(m) {
        const lbl = () => fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
        const ad = dq0Ad(lbl());
        const ramOf = () => dq0LaterRam(m);   // (The minds' own, as the scene's in place)
        const place = (h, L, K, at, R, k, x, y, att, fac) => {
          const o = R.at(h[at(k) + L.aDen]);
          h[at(k) + L.aX] = R.mem[o + R.X] = x & 255; h[at(k) + L.aX + 1] = R.mem[o + R.X + 1] = x >> 8; h[at(k) + L.aY] = R.mem[o + R.Y] = y & 255; h[at(k) + L.aY + 1] = R.mem[o + R.Y + 1] = y >> 8;
          h[at(k) + L.aSn] = h[L.pcSn];
          h[at(k) + L.aAttitude] = R.mem[o + R.ATTITUDE] = att;
          h[at(k) + L.aDoing] = K.DO_ROAM;
          if (fac !== undefined) h[at(k) + L.aFaction] = fac;
        };
        const set = g => (h, L, K, at, named, sc) => {
          const R = dq0Rec(m), ram = ramOf(h), px = h[L.pcX] | h[L.pcX + 1] << 8, py = h[L.pcY] | h[L.pcY + 1] << 8;
          const list = [...Array(L.nactors).keys()].filter(k => h[at(k) + L.aName] && h[at(k) + L.aState]);
          const aloot = ad('aloot');
          list.forEach((k, n) => {
            if (!n) {
              place(h, L, K, at, R, k, px + 1, py, K.AT_FRIENDLY);
              sc.want(k, { h: 2185, t: 0 });     // (Hungry: twenty of the minds' units, some 36 hours; its want the ruleset's, one19's)
              ram[aloot + k] = 0;
              m.taker = k;
            } else {
              h[at(k) + L.aAttitude] = K.AT_FRIENDLY;
              if (g === 2 && n === 1) m.fellow = k; else h[at(k) + L.aFaction] = 7;
            }
          });
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
        };
        const second = (h, L, K, at, named, sc) => {   // (Game 2: it's taken them up: fed, a fellow put beside it, hungry)
          const R = dq0Rec(m), ram = ramOf(h), aloot = ad('aloot'), k = m.taker, j = m.fellow;
          if (j === undefined) return;
          const x = (h[at(k) + L.aX] | h[at(k) + L.aX + 1] << 8), y = (h[at(k) + L.aY] | h[at(k) + L.aY + 1] << 8) + 1;
          place(h, L, K, at, R, j, x, y, K.AT_FRIENDLY);
          sc.want(k, { h: 0, t: 0 });
          sc.want(j, { h: 2185, t: 0 });
          ram[aloot + k] = 0;
        };
        const flee = (h, L, K, at) => {
          const ram = ramOf(h);
          ram[ad('fled') + m.taker] = 200;
          ram[ad('aloot') + m.taker] = 0;
        };
        dq0Scene(m, [
          { g: 1, line: 'wait 1 minute', n: 1, call: set(1) },
          { g: 2, line: 'wait 1 minute', n: 1, call: set(2) },
          { g: 2, line: 'wait 1 minute', n: 2, call: second },
          { g: 3, line: 'wait 1 minute', n: 1, call: set(3) },
          { g: 3, line: 'wait 1 minute', n: 2, call: flee }]);
      },
      sdcard: true,
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], beats = (g, w) => T.flatMap(t => [...t.events, ...t.dens]).filter(e => e.game === g && e.kind === 'E_BEAT' && e.beat === w);
        this.notes = [0, 1, 2].map(g => ['WB_PICKS', 'WB_EATS', 'WB_HANDS_TO', 'WB_DROP'].map(w => w + ' ' + beats(g, w).length).join(', '));
        if (!beats(0, 'WB_PICKS').length) f.push('the hungry soldier never took up the rations');
        if (!beats(0, 'WB_EATS').length) f.push('the hungry soldier, the rations in hand, never ate (WB_EATS)');
        if (!beats(1, 'WB_HANDS_TO').length) f.push('the fellow, hungry, was never handed the food (WB_HANDS_TO: the one hand of a thing, every actor\'s, wthings.c\'s I_HAND, 2026-11-23; WB_HANDS before)');
        if (!beats(2, 'WB_DROP').length) f.push('the one fleeing never let what it held fall (WB_DROP)');
        return f;
      },
    },
    {
      name: 'dq0allythrow', outfit: true, meaning: true, near: ['denizens'], what: "Dingus Quest Zero's ally's thing thrown by the character's own throw (2026-11-04: Phase 3C's one path, the things' rest; DENIZENS.md's things handled): dq0denportc's scene (its dice offset 4, dq0tunnel's), the portcullis let down between them: a dwarf miner made the character's ally, beyond it in its sight, brought back a thing of its own (its errand's state poked: OR_FETCH, taken up); no way nearer, it throws it (I_THROW: things.c's s_throw_at, its name 0; E_BEAT WB_THREW or WB_FELL, seen), the thing no more its own, lying on the character's square or by a band's end on the line",
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Diggers | khuzmin | 0-0 | 96 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc -R 4',
        'open the door', 'go through it', 'turn around', 'close the door ahead', 'wait', 'wait', 'wait 1 minute', 'quit', 'echo $status'] })) },
      start(m) {
        const lbl = () => fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
        const ad = dq0Ad(lbl());
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, call: (h, L, K, at, named) => {
          const u16 = o => h[o] | h[o + 1] << 8, w16 = (o, v) => { h[o] = v & 255; h[o + 1] = v >> 8 & 255; };
          const px = u16(L.pcX), py = u16(L.pcY), sn = h[L.pcSn], f = h[L.pcFace], dx = [0, 1, 1, 1, 0, -1, -1, -1][f], dy = [-1, -1, 0, 1, 1, 1, 0, -1][f];
          const k = [...Array(L.nactors).keys()].find(j => named(j) === 'dwarf miner');
          if (k === undefined) return;
          const x = px + 2 * dx, y = py + 2 * dy, o = at(k), R = dq0Rec(m), q = R.at(h[o + L.aDen]), did = u16(o + L.aDid);
          const per = Math.floor(0x2000 / L.itemSize);
          let thing = 0;
          for (let i = 1; i < L.nitems && !thing; i++) {
            const b = m.dq0.bank(L.item0 + Math.floor(i / per)), io = (i % per) * L.itemSize;
            if (b && b[io + L.iKind] && b[io + L.iWhere] === K.IW_DEN && (b[io + L.iOwner] | b[io + L.iHide] << 8) === did) thing = i;
          }
          if (!thing) return;
          w16(o + L.aX, x);
          w16(o + L.aY, y);
          h[o + L.aSn] = sn;
          h[o + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_ALLIED;
          R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8;
          R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8;
          R.mem[q + R.SN] = sn;
          const t = h[12 + 2], ram = dq0LaterRam(m);
          ram[ad('aorder') + k] = K.OR_FETCH;
          ram[ad('afetch') + 2 * k] = thing & 255;
          ram[ad('afetch') + 2 * k + 1] = (thing >> 8) | 0x80;
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
          m.thrower = { k, thing };
        } }]);
      },
      sdcard: true,
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], o = dq0Story(out);
        if (!m.thrower) return ['the scene not set: no dwarf miner, or none of its own things found'];
        const ev = T.flatMap(t => [...t.events, ...t.dens]).filter(e => e.kind === 'E_BEAT' && (e.beat === 'WB_THREW' || e.beat === 'WB_FELL'));
        if (!ev.length) f.push('it never threw the thing over (WB_THREW, WB_FELL): ' + o.slice(o.indexOf('> wait'), o.indexOf('> wait') + 900));
        if (!/throws you their/.test(o)) f.push('no words of it: ' + o.slice(o.indexOf('> wait'), o.indexOf('> wait') + 900));
        return f;
      },
    },
    {
      name: 'dq0denfood', near: ['denizens'], what: "Dingus Quest Zero's hungry denizen taking food (HOUSE.md's denizens taking things: what it wants, a hungry one food; dq0hungry has hunger's hunting), by the world's beats: dq0daily's garrison (seed 2, soldiers: folk, no robbers), one set beside rations the character's let fall, friendly and idle (dq0Poke's): fed lately, it leaves them; made hungry (its want the ruleset's, a scene's: dq0hungry's way), it takes them up (E_BEAT WB_PICKS, by the take rule)",
      init: 't_rc', cycles: 2000e6,
      machine: { input: (() => {
        const game = d => ['dq0 -p t -s 2 -c /ram/c.hm -T -d /ram/' + d, 'drop the rations', ...Array(5).fill('wait 1 minute'), 'quit'];
        return dq0Typed(dq0Game({ lines: ['echo hour 128 >> /ram/s.sc', 'mkdir /ram/g', 'mkdir /ram/h', "echo 'faction | Guard | manarms | 0-0 | 12 | captain | 0 | u | -' > /ram/g/theme.txt", 'cp /ram/g/theme.txt /ram/h/theme.txt', ...game('g'), ...game('h'), 'echo $status'] }));
      })() },
      start(m) {
        const set = hungry => (h, L, K, at, named, sc) => {
          const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'), ad = dq0Ad(lbl), ram = dq0LaterRam(m), px = h[L.pcX] | h[L.pcX + 1] << 8, py = h[L.pcY] | h[L.pcY + 1] << 8, nowU = h[L.now + 2] | h[L.now + 3] << 8, R = dq0Rec(m);
          let n = 0;
          for (let k = 0; k < L.nactors; k++) if (h[at(k) + L.aName] && h[at(k) + L.aState]) {
            if (!n++) {
              const x = px + 1, y = py, o = R.at(h[at(k) + L.aDen]);
              h[at(k) + L.aX] = R.mem[o + R.X] = x & 255; h[at(k) + L.aX + 1] = R.mem[o + R.X + 1] = x >> 8; h[at(k) + L.aY] = R.mem[o + R.Y] = y & 255; h[at(k) + L.aY + 1] = R.mem[o + R.Y + 1] = y >> 8;
              h[at(k) + L.aSn] = h[L.pcSn];
              h[at(k) + L.aAttitude] = R.mem[o + R.ATTITUDE] = K.AT_FRIENDLY; h[at(k) + L.aDoing] = K.DO_ROAM;
              sc.want(k, { h: hungry ? 2185 : 0, t: 0 });   // (Its want the ruleset's, one19's: some 36 hours' hunger, or none)
              ram[ad('aloot') + k] = 0;
            } else {
              h[at(k) + L.aAttitude] = K.AT_FRIENDLY; h[at(k) + L.aFaction] = 7;
            }
          }
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
        };
        dq0Scene(m, [1, 2].flatMap(g => [1, 2, 3, 4, 5].map(n => ({ g, line: 'wait 1 minute', n, call: n === 1 ? set(g === 2) : () => {} }))));
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], picks = g => T.flatMap(t => [...t.events, ...t.dens]).filter(e => e.game === g && e.kind === 'E_BEAT' && e.beat === 'WB_PICKS');
        const rations = (m.dq0.games[0] && T.of('drop the rations').after) ? T.of('drop the rations').after.items.find(i => i.name === 'rations') : null;
        if (!rations) return ['no rations'];
        const p0 = picks(0).filter(e => e.thing === rations.kind), p1 = picks(1).filter(e => e.thing === rations.kind);
        this.notes = [p0.length + ' taken fed, ' + p1.length + ' hungry'];
        if (p0.length) f.push('taken up, fed lately: ' + JSON.stringify(p0));
        if (!p1.length) f.push('not taken up, hungry: ' + JSON.stringify(picks(1)) + dq0Story(out).split('% dq0 ')[2].slice(-900));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0hoard', outfit: true, near: ['denizens', 'gear'], what: "Dingus Quest Zero's robbers' takings carried off (gear3's item 4, left; DENIZENS.md's a robber's takings, HOUSE.md's the denizens' belongings and the peoples): a hand-written theme's hostile giant rats with an orc king as their leader (seed 2: their home by the way down where the character starts, the king with them: popgen's, its own lair things made with the home since 2026-10-29, its hoard a chest beside it), the character poor and undefended with a dagger in hand: knocked senseless and robbed by the king (a robber since 2026-10-29: the tribe's spoils its hoard's), its dagger and its pennies put in the king's hoard (I_ROB's RB_HOARD: the chest marked OW_HOARD, its tribe's), found there (\"open the chest\", \"look in the chest\": unlocked, the house's), and taken back; and a tribe of brown orcs with no king (seed 1, south of the start): robbed by one, the takings hidden at its home (RB_HIDE: a brown orc keeps its things hidden, its mates not trusted), off the character's square, found by searching only (I_HIDDEN).  The scene set (since the denizens' day, 2026-10-31: brown orcs keep watches, a third asleep, a third on watch): the second game's with no day (the environment's dq0hour=128, rc's, before it: dq0d's), every orc about as before",
      init: 't_rc', cycles: 4000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['echo ml dge 5 >> /ram/c.hm', 'echo ml una 5 >> /ram/c.hm',
        'echo ml dag 5 >> /ram/c.hm', 'mkdir /ram/g', 'mkdir /ram/h', "echo 'faction | Tribe | rat | 0-0 | 5 | garking | 0 | h | -' > /ram/g/theme.txt", 'dq0 -p t -s 2 -c /ram/c.hm -T -d /ram/g -k dagger',
        'defend none', 'hold the dagger', ...Array(16).fill('wait'), 'stand up', 'open the chest', 'open the chest', 'look in the chest', 'take the dagger from the chest', 'quit',
        "echo 'faction | Tribe | hyeka | 0-0 | 96 | - | 0 | h | -' > /ram/h/theme.txt", 'echo hour 128 >> /ram/s.sc', 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -k dagger -S /ram/s.sc',
        'defend none', 'hold the dagger', 'open the door', 's 3', ...Array(22).fill('wait'), 'wait 1 minute', 'wait 1 minute', 'quit', 'echo $status'] })) },   // (Two
                                                // minutes more: the robber carries its takings home, the user's C10, 2026-11-23;
                                                // 22 waits, 20 before dice2: the orc comes on two waits later)
      start(m) {
        dq0Scene(m, [{ g: 2, line: 'wait 1 minute', n: 1, call: robberHome(m) }]);   // (Its way home clear: robberHome's, dice2)
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], I = DQ0_I, s = dq0Story(out);
        const robs = t0 => T.filter(t => t.k > t0.k).flatMap(t => dq0Ev(t, 'E_TASK', { te: 'TE_ROBBED' }));
        const h1 = T.of('hold the dagger'), o1 = T.of('open the chest'), tk = T.of('take the dagger from the chest');
        if (!h1.after || !o1.at || !tk.after) return ['the first game not played'];
        const b1 = dq0Carried(h1.after), dag = dq0Named(b1, 'dagger')[0], pen = dq0Named(b1, 'pennies')[0];
        if (!dag || !pen) return ['no dagger or pennies to begin with'];
        const r1 = robs(h1).filter(e => T.indexOf(T.find(t => t.events.includes(e) || t.dens.includes(e))) < o1.k);
        if (r1.length !== 1) f.push('the first game: not robbed once: ' + r1.length);
        else if (!o1.at.actors.some(a => a.k === r1[0].by && a.name === 'orc king')) f.push('not robbed by the orc king: ' + JSON.stringify(o1.at.actors.map(a => [a.k, a.name])) + ' ' + r1[0].by);
        const by = new Map(o1.at.items.map(i => [i.n, i])), box = n => { const i = by.get(n); return i && i.where === 'IW_ITEM' ? by.get(i.x) : null; };
        for (const t of [dag, pen]) {
          const c = box(t.n);
          if (!c || c.name !== 'chest' || !(c.owner & 0x80)) f.push('the ' + t.name + ' not in the king\'s hoard: ' + JSON.stringify(by.get(t.n)) + ' ' + JSON.stringify(c));
        }
        const look = s.slice(s.indexOf('> look in the chest'), s.indexOf('> take the dagger from the chest'));
        const shock = /open the chest You're in shock: you can do no more than rest/.test(s);   // (Slice 4.3's: come round in shock, it handles
                                                // nothing, the book's; the hoard's then the hub's alone, above)
        if (shock && !/take the dagger from the chest You're in shock: you can do no more than rest/.test(s)) f.push('in shock, the dagger taken from the chest');
        else if (!shock && (!/dagger/.test(look) || !/penn/.test(look))) f.push('the takings not found in the chest: ' + JSON.stringify(look.slice(0, 600)));
        if (!shock && !dq0Named(dq0Carried(tk.after), 'dagger').length) f.push('the dagger not taken back from the hoard: ' + JSON.stringify(s.slice(s.indexOf('> take the dagger from the chest'), s.indexOf('> take the dagger from the chest') + 300)));
        const h2 = T.of('hold the dagger', h1.k + 1), q2 = T.of('quit', h2.k + 1);
        if (!h2.after || !q2.at) return [...f, 'the second game not played'];
        const b2 = dq0Carried(h2.after), dag2 = dq0Named(b2, 'dagger')[0], pen2 = dq0Named(b2, 'pennies')[0];
        const r2 = robs(h2);
        if (r2.length !== 1) f.push('the second game: not robbed once: ' + r2.length);
        else if (!q2.at.actors.some(a => a.k === r2[0].by && a.name === 'brown orc') && !/A brown orc|The brown orc/.test(s.slice(s.lastIndexOf('% echo \'faction | Tribe | hyeka')))) f.push('not robbed by a brown orc');
        const by2 = new Map(q2.at.items.map(i => [i.n, i]));
        for (const t of [dag2, pen2].filter(Boolean)) {
          const i = by2.get(t.n);
          if (!i || i.where !== 'IW_SQUARE' || !(i.flags & I.HIDDEN) || !i.hide || (i.x === q2.at.pc.x && i.y === q2.at.pc.y))
            f.push('the ' + t.name + ' not hidden at the robber\'s home: ' + JSON.stringify(i));
        }
        if (!dag2 || !pen2) f.push('no dagger or pennies in the second game');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0peoples', outfit: true, near: ['denizens', 'gear'], what: "Dingus Quest Zero's peoples (Phase 4: the user's answer 11, the HarnWorld Bestiary's Khuzdul, Sindarin, men and Gargun; DENIZENS.md's the peoples, HOUSE.md's for review), each in a hand-written theme's faction on the top stratum (seed 1, south of the start; the dwarves' first game at dice offset 8, leash's round 2, 2026-12-14: at the seed's own dice the dwarves, keeping to their guardroom, their lair's room (WORLD-MODEL.md's P1), stand apart as the character comes in and waits, no two at one bearing and distance, so none are told together; of 1 to 14, 8, 10, 11 and 14 tell two together): dwarves wary, seen in mail and armed (\"A dwarf in mail, armed, ...\", \"Two dwarves\" (or three, as many as are told together: the dice by who asks, 2026-10-30): AG_MAIL, the plural), examined their arms and mail (outfits.txt's [role khuzwar]), deaf to the common tongue (\"doesn't speak any tongue you know\"), heard by a character who speaks khuzdul (its file's language line: the faction's tongue, factions.txt's); a tribe of brown orcs and black orcs under a king, hostile, seen armed, their own weapons made (a mankar or a mang: the catalogue's, Combat 3's (G)); elves keeping their distance (shy), a longknife at the belt and a hartbow worn; every one's sheet the referee's from its own key (RS_NEW_ACTOR answered 0: the bestiary's, beasts.c's).  The scene set (since the denizens' day, 2026-10-31: the dwarves, the brown orcs and the elves keep watches, the black orcs asleep by day): no day (the environment's dq0hour=128, rc's, before its games: dq0d's), every one about as before; and an elf put beside the character, keeping its distance, as it first waits (dq0Poke, 2026-11-01: the elves' wariness, not where a walk's beats happen to look about: the walk south, its jog told as one bend since a passage's heading, step 2 of the ways off the compass, met them at another moment)",
      init: 't_rc', cycles: 4000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['cp /ram/c.hm /ram/k.hm', 'echo hour 128 >> /ram/s.sc', 'echo language khuzdul >> /ram/k.hm',
        'mkdir /ram/g', 'mkdir /ram/g2', 'mkdir /ram/h', 'mkdir /ram/e',
        "echo 'faction | Hold | khuzwar | 0-0 | 96 | khuzeld | 0 | w | -' > /ram/g/theme.txt", 'cp /ram/g/theme.txt /ram/g2/theme.txt', 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc -R 8',
        'open the door', 'south', 'wait', 'examine the dwarf', 'talk to the dwarf', 'quit',
        'dq0 -p t -s 1 -c /ram/k.hm -T -d /ram/g2 -S /ram/s.sc', 'open the door', 'south', 'wait', 'talk to the dwarf', 'quit',
        "echo 'faction | Tribe | hyeka khanu | 0-0 | 96 | garking | 0 | h | -' > /ram/h/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -S /ram/s.sc',
        'open the door', 'south', ...Array(8).fill('wait'), 'quit',
        "echo 'faction | Wardens | sindwar | 0-0 | 96 | - | 0 | w | -' > /ram/e/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/e -S /ram/s.sc',
        'open the door', 'south', 'wait', 'wait', 'examine the elf', 'quit', 'echo $status'] })) },
      start(m) {                                  // (The elves' scene set, 2026-11-01: an elf put beside the character as it waits,
        dq0Scene(m, [{ g: 4, line: 'wait', n: 1, name: 'elf', beside: 2, set: { doing: m.dq0.layout().K.DO_SHY } }]);   //   keeping its distance: their
      },                                          //   wariness, not where a walk's beats happen to look)
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Story(out), K = m.dq0.layout().K;
        const games = s.split('% dq0 -p t').slice(1);
        if (games.length !== 4) return ['not four games: ' + games.length];
        const [dw, dk, or, el] = games;
        if (!/A dwarf in mail, armed, is /.test(dw)) f.push('no dwarf in mail, armed, seen');
        if (!/(Two|Three|Four|Five|Six) dwarves in mail/.test(dw)) f.push('no "Two dwarves" (or more) told');
        const ex = dw.slice(dw.indexOf('> examine the dwarf'), dw.indexOf('> talk to the dwarf'));
        if (!/seems wary/.test(ex) || !/mail byrnie|scale byrnie/.test(ex) || !/axe|warhammer|battleaxe/.test(ex)) f.push('the dwarf not examined wary, in mail, armed: ' + JSON.stringify(ex.slice(0, 300)));
        if (!/The dwarf doesn't speak any tongue you know\./.test(dw)) f.push('the dwarf understood the common tongue');
        const tk = dk.slice(dk.indexOf('> talk to the dwarf'));
        if (/doesn't speak any tongue you know/.test(tk) || !/> talk to the dwarf/.test(dk)) f.push('the dwarf not heard in khuzdul: ' + JSON.stringify(tk.slice(0, 200)));
        if (!/A (brown|black) orc, armed/.test(or)) f.push('no orc seen armed');
        const items = T.filter(t => t.after).flatMap(t => t.after.items);
        if (!items.some(i => i.name === 'mankar' || i.name === 'mang')) f.push('no mankar or mang made (the orcs\x27 own): ' + [...new Set(items.map(i => i.name))].join(', '));
        if (!/An elf/.test(el) || !/keeping their distance/.test(el)) f.push('no elf keeping their distance');
        const ee = el.slice(el.indexOf('> examine the elf'));
        if (!/longknife/.test(ee) || !/hartbow/.test(ee)) f.push('the elf\'s longknife and hartbow not seen: ' + JSON.stringify(ee.slice(0, 300)));
        const na = T.flatMap(t => t.replies).filter(r => r.kind === K.RS_NEW_ACTOR);
        if (!na.length || na.some(r => r.result !== 0)) f.push('a sheet not the bestiary\'s own (RS_NEW_ACTOR): ' + na.filter(r => r.result !== 0).length + ' of ' + na.length);
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0hungry', near: ['denizens'], what: "Dingus Quest Zero's denizens' hunger (2026-10-31, the brief's every actor's body: HOUSE.md's the denizens' bodies, for review), and a beast's prey by its kind (the user's, 2026-12-04: \"Each beast kind lists what it preys on, by size: no bigger than itself, and folk only where its nature says so (a wolf pack yes, a rat no)\": kinds.txt's prey, one19b's): seed 3's giant rats round the way down (dq0 -T, dq0denizens' scene: wary vermin, hunters by smell), fed lately as the game begins, none hostile through a minute's search; then each rat made very hungry as the second search is typed (its want the ruleset's, a scene's: some 36 hours): folk not its prey (a rat's 1-2, no folk), none hunts the character, none hostile; and a hand-written theme's cave bear in their place, the rats' leader (its home theirs, by the way down; its prey 2-5 and folk: the character a man's size, folk), fed lately, not hostile through a search, made very hungry as a wait is typed: it hunts the character (hostile, its attitude in the hub)",
      init: 't_rc', cycles: 1800e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 3 -c /ram/c.hm -T', 'search', 'search', 'quit', 'mkdir /ram/b',
        "echo 'faction | Pack | rat | 0-0 | 3 | bear | 0 | w | -' > /ram/b/theme.txt", 'dq0 -p t -s 3 -c /ram/c.hm -T -d /ram/b', 'search', 'wait', 'quit', 'echo $status'] })) },
      start(m) {   // (The beasts made very hungry as the first game's second search is typed, the second's wait: their want the referee's, a scene's)
        const a = m.acia, read = a.read;
        let typed = '', n = 0;
        m.hungered = [];
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if ((typed === 'search' && ++n === 2 || typed === 'wait') && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L, K, at, named, sc) => {   // (A scene: the referee's, its want, one19's)
                for (let k = 0; k < L.nactors; k++) {
                  const o = L.actor + k * L.actorSize;
                  let s = '';
                  for (let i = 0; h[o + L.aName + i] && i < 12; i++) s += String.fromCharCode(h[o + L.aName + i]);
                  if (s === 'giant rat' || s === 'cave bear') { sc.want(k, { h: 2185, t: 0 }); m.hungered.push(s); }
                }
              }, null, 'the beasts made hungry', true);
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m) {
        const T = dq0Turns(m), f = [], s1 = T.of('search'), s2 = T.of('search', s1.k + 1), s3 = T.of('search', s2.k + 1), s4 = T.of('wait', s3.k + 1);
        const of = (s, name) => s && s.actors ? s.actors.filter(x => x.name === name) : [];
        if (!of(s1.after, 'giant rat').length) return ['no giant rats about the way down: ' + JSON.stringify(s1.after && s1.after.actors)];
        if (of(s1.after, 'giant rat').some(x => x.attitude === 'AT_HOSTILE')) f.push('a rat hostile before it hungered: ' + JSON.stringify(of(s1.after, 'giant rat')));
        if (!m.hungered.includes('giant rat')) f.push('no rat made hungry');
        if (of(s2.after, 'giant rat').some(x => x.attitude === 'AT_HOSTILE')) f.push('a very hungry rat hunting the character, folk not its prey (hostile): ' + JSON.stringify(of(s2.after, 'giant rat')));
        if (!of(s3.after, 'cave bear').length) return [...f, 'no cave bear about the way down: ' + JSON.stringify(s3.after && s3.after.actors)];
        if (of(s3.after, 'cave bear').some(x => x.attitude === 'AT_HOSTILE')) f.push('the bear hostile before it hungered: ' + JSON.stringify(of(s3.after, 'cave bear')));
        if (!m.hungered.includes('cave bear')) f.push('no bear made hungry');
        if (!of(s4.after, 'cave bear').some(x => x.attitude === 'AT_HOSTILE')) f.push('no very hungry bear hunting the character, folk its prey (hostile): ' + JSON.stringify(of(s4.after, 'cave bear')));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0prey', near: ['denizens', 'fight'], what: "Dingus Quest Zero's beast's prey and a carcass's rot (one19b, 2026-12-04: WORLD-MODEL.md's B9, the user's: \"A beast eats as folk do, a meal eight hours of its hunger, from prey: a kill of its prey's size is so many meals (a rat a meal, a deer a week's), eaten where it lies, the rest left to rot\"; \"Each beast kind lists what it preys on, by size\"; \"Meat rots in three days (longer where it's cooler or deeper); rotten meat sickens whoever eats it. A beast eats it all the same; folk won't.\"): a hand-written theme's small orcs by the way down (seed 3) with a cave bear their leader (kinds.txt's prey 2-5 and folk), the day's hours off (every one about); the bear set beside the character, friendly to it, twelve hours hungry (the ruleset's want, a scene's), a small orc beside it of another faction (the hub's, a scene's: not its fellow), senseless.  It hunts it (its prey by its kind's list: a small orc's size 3, folk) and kills it (its blow, the referee's: one senseless finished; a hunter finishes its prey, killer or not); the small orc's body lies where it fell, a kill of its size three meals (the house's, tunable: items.h's carcass, its meals its fuel); the bear eats a meal of it where it lies (its take, the world's: E_BEAT WB_EATS), the rest left: two.  Then the bear made hungry again, the body's death put 39 of the clock's high-word units back (some three days less a little: fresh on the top stratum, ROT_U 40): a meal, no toxin in it (the world's poisoned bits, the referee's); hungry again, the death put 41 back: rotten, a meal all the same (\"A beast eats it all the same\"), sickened (spoiled food's toxin, AK_FOOD by the existing exposure, the referee's to judge, B4: its first rolls rigged to fail, the bodies' time's, so the toxin stays in it as it's told).  Last, a small orc of the bear's faction hungry (twenty hours, past a sitting missed) set beside the rotten body, the bear fed: folk won't eat it (its meat left as it was)",
      init: 't_rc', cycles: 4500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['echo hour 128 >> /ram/s.sc', 'mkdir /ram/p', "echo 'faction | Pack | arak | 0-0 | 4 | bear | 0 | w | -' > /ram/p/theme.txt",
        'dq0 -p t -s 3 -c /ram/c.hm -T -d /ram/p', 'wait', ...Array(3).fill('wait 30 minutes'), 'wait 20 minutes', ...Array(3).fill('wait 40 minutes'),
        'wait 10 minutes', ...Array(3).fill('wait 41 minutes'), 'wait 11 minutes', ...Array(3).fill('wait 42 minutes'), 'quit', 'echo $status'] })) },
      start(m) {
        const nm = (h, L, at, k) => { let n = ''; for (let i = 0; h[at(k) + L.aName + i] && i < 12; i++) n += String.fromCharCode(h[at(k) + L.aName + i]); return n; };
        const named = (h, L, at, n) => [...Array(L.nactors).keys()].filter(k => h[at(k) + L.aState] && nm(h, L, at, k) === n);
        const body = (m, L, K, fn) => {            // (The body lying: its record in the item store's copy)
          const per = Math.floor(0x2000 / L.itemSize);
          for (let i = 0; i < L.nitems; i++) {
            const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize;
            if (b && b[o + L.iKind] === K.KI_BODY && b[o + L.iWhere] === K.IW_SQUARE) { fn(b, o, i); return i; }
          }
          return 0;
        };
        const rot = back => (h, L, K, at, named0, sc) => {   // (The body's death put back, its meat three meals again; the bear hungry)
          const u = (h[L.now + 2] | h[L.now + 3] << 8) - back & 0xFFFF;
          body(m, L, K, (b, o) => { (m.fuels || (m.fuels = [])).push(b[o + L.iFuel]); b[o + L.iSize] = u & 255; b[o + L.iThick] = u >> 8; b[o + L.iFuel] = 3; b[o + L.iFuel + 1] = 0; });
          for (const k of named(h, L, at, 'cave bear')) sc.want(k, { h: 720, t: 0 });
        };
        const read = when => (h, L) => {           // (The world's poisoned bits as the line's typed: those with a toxin still)
          const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0w', 'dq0w.lbl'), 'latin1'), p = parseInt(/^al ([0-9A-F]+) \._poisoned$/m.exec(lbl)[1], 16);
          (m.pois || (m.pois = {}))[when] = m.taskRam[h[L.task + 1]][p];
        };
        dq0Scene(m, [
          { g: 1, line: 'wait', n: 1, name: 'cave bear', beside: 2, set: { attitude: 4 }, fuel: { torch: 6000 }, call: (h, L, K, at, n0, sc) => {
            const b = named(h, L, at, 'cave bear')[0];
            if (b === undefined) return;
            m.bear = b;
            sc.want(b, { h: 720, t: 0 });
          } },
          { g: 1, line: 'wait', n: 1, name: 'small orc', beside: 1, senseless: 60000, set: { faction: 2 }, call: (h, L, K, at) => {
            const o = named(h, L, at, 'small orc')[0];
            if (o !== undefined) m.prey = { k: o };
          } },
          { g: 1, line: 'wait 20 minutes', n: 1, call: rot(39) },
          { g: 1, line: 'wait 10 minutes', n: 1, rig: [{ kind: 'TIME', faces: [100, 100, 100, 100] }], call: (h, L, K, at, n0, sc) => { read('fresh')(h, L); rot(41)(h, L, K, at, n0, sc); } },
          { g: 1, line: 'wait 11 minutes', n: 1, rig: [], call: (h, L, K, at, n0, sc) => {   // (A fellow of the bear's, hungry, beside the rotten body; the bear fed)
            read('rotten')(h, L);
            for (const k of named(h, L, at, 'cave bear')) sc.want(k, { h: 0, t: 0 });
            const i = body(m, L, K, (b, o) => { m.left = b[o + L.iFuel]; (m.fuels || (m.fuels = [])).push(m.left); m.at = [b[o + L.iX] | b[o + L.iX + 1] << 8, b[o + L.iY] | b[o + L.iY + 1] << 8]; });
            const k = named(h, L, at, 'small orc').find(j => j !== (m.prey || {}).k && h[at(j) + L.aFaction] !== 2);
            if (!i || k === undefined) return;
            const R = dq0Rec(m), o = R.at(h[at(k) + L.aDen]), x = m.at[0] + 1, y = m.at[1];
            h[at(k) + L.aX] = R.mem[o + R.X] = x & 255; h[at(k) + L.aX + 1] = R.mem[o + R.X + 1] = x >> 8;
            h[at(k) + L.aY] = R.mem[o + R.Y] = y & 255; h[at(k) + L.aY + 1] = R.mem[o + R.Y + 1] = y >> 8;
            h[L.denSeq] = h[L.denSeq] + 1 & 255;
            sc.want(k, { h: 1200, t: 0 });
            m.folk = k;
          } },
        ]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], C = require('../../../sim/lib/dq0meaning.js').constants().names;
        const items = t => (t.after && t.after.items || []).filter(i => i.name === 'body' && i.where === 'IW_SQUARE');
        const eats = (t, k) => dq0Ev(t, 'E_BEAT', { beat: 'WB_EATS' }).filter(e => k === undefined || e.whose === k + 1);
        this.notes = [JSON.stringify({ bear: m.bear, prey: m.prey, pois: m.pois, fuels: m.fuels, folk: m.folk })];
        if (m.bear === undefined || !m.prey) return ['no cave bear, or no small orc, set: ' + JSON.stringify({ bear: m.bear, prey: m.prey })];
        const first = T.of('wait 20 minutes');
        if (first.k < 0 || T.of('wait 42 minutes').k < 0) return ['the game not played to its end: ' + T.map(t => t.line).join(' | ')];
        const kill = T.slice(T.of('wait').k, first.k).find(t => items(t).length);
        if (!kill) return ['the small orc not killed, no body lying: ' + JSON.stringify(T.of('wait 20 minutes').at && T.of('wait 20 minutes').at.actors)];
        const b = items(T[first.k - 1])[0] && Object.assign({}, items(T[first.k - 1])[0], { fuel: (m.fuels || [])[0] }), p0 = (T.of('wait').at && T.of('wait').at.actors || []).find(a => a.k === m.prey.k) || {};
        if (!b || b.x !== p0.x || b.y !== p0.y) f.push('its body not where it fell: ' + JSON.stringify(b) + ' ' + JSON.stringify(p0));
        const bearAte = T.slice(T.of('wait').k, first.k).flatMap(t => eats(t, m.bear));
        if (!bearAte.length) f.push('the bear not eating its kill (WB_EATS): ' + T.slice(T.of('wait').k, first.k).map(dq0Evs).join(' | '));
        if (!b || b.fuel !== 2) f.push('the kill not three meals, one eaten where it lies, the rest left (two): ' + JSON.stringify(b));
        if (!m.fuels || m.fuels[1] !== 2 || m.fuels[2] !== 2) f.push('the bear not eating a meal of the body again, fresh and rotten (its three meals two after each): ' + JSON.stringify(m.fuels));
        // (Sickened: the bodies' time told its exposure (RS_TIME's body[k], AK_FOOD: spoiled food's), the referee's reply a toxin in it (still))
        const AK_FOOD = 3, sick = (a, b) => T.slice(T.of(a).k, T.of(b).k).flatMap(t => dq0Rep(t, 'slot0', { rs: 'RS_TIME' })).filter(r => r.ask && r.ask.body && (r.ask.body[m.bear] & 7) === AK_FOOD);
        const sf = sick('wait 20 minutes', 'wait 10 minutes'), sr = sick('wait 10 minutes', 'wait 11 minutes');
        if (sf.length) f.push('the bear exposed to spoiled food by fresh meat (39 back): ' + JSON.stringify(sf.map(r => r.reply)));
        if (!sr.length || !sr.some(r => r.reply && (r.reply.still >> m.bear & 1))) f.push('the bear not sickened by rotten meat (41 back): its exposure ' + sr.length + ', ' + JSON.stringify(sr.map(r => r.reply)));
        const fresh = T.slice(first.k, T.of('wait 10 minutes').k).flatMap(t => eats(t, m.bear)), rotten = T.slice(T.of('wait 10 minutes').k, T.of('wait 11 minutes').k).flatMap(t => eats(t, m.bear));
        if (!fresh.length || !rotten.length) f.push('the bear not eating again, fresh and rotten: ' + JSON.stringify({ fresh: fresh.length, rotten: rotten.length }));
        if (m.folk === undefined) f.push('no small orc of the bear\'s set beside the rotten body');
        else {
          const last = items(T.filter(t => t.line === 'wait 42 minutes').pop())[0];
          if (!last || last.fuel !== m.left) f.push('folk eating rotten meat: its meals ' + m.left + ' then ' + JSON.stringify(last));
        }
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0tendwho', near: ['denizens', 'heal'], what: "Dingus Quest Zero's whom a mind tends (one19's, built by one19b, 2026-12-04: WORLD-MODEL.md's Ac4, the user's of 2026-12-03: \"Folk bind a fellow's bleeding as their own when beside it and not fighting; an ally binds the character's; beasts tend none\"), each bind the one rule (waid.c's tend: I_TEND, the referee's plan and roll, rigged to pass), the day's hours off (every one about): a hand-written theme's small orcs by the way down (seed 3), one set beside the character senseless and bleeding (a serious wound a bleeder, the referee's scene, and the world's bleeds), a fellow of its beside it (friendly to the character: a shy kind keeps its distance from it else): the fellow binds it (its I_TEND, the patient the bleeder), the bleeding stopped; the character with a bleeder of its own (its file's) and a small orc its ally beside it: the ally binds the character's (I_TEND at the character), its bleeding stopped; and the stand-in's giant rats (beasts), one bleeding, a fellow beside it: none tends it, its bleeding on",
      init: 't_rc', cycles: 3000e6,
      machine: { input: (() => {
        const game = (c, d) => ['dq0 -p t -s 3 -c /ram/' + c + '.hm -T' + (d ? ' -d /ram/' + d : ''), 'wait', ...Array(3).fill('wait 2 minutes'), 'quit'];
        return dq0Typed(dq0Game({ lines: ['cp /ram/c.hm /ram/d.hm', 'echo inj 6 2 2 2 0 1 >> /ram/d.hm', 'echo hour 128 >> /ram/s.sc',
          ...['p', 'q'].flatMap(d => ['mkdir /ram/' + d, "echo 'faction | Pack | arak | 0-0 | 4 | - | 0 | w | -' > /ram/" + d + '/theme.txt']),
          ...game('c', 'p'), ...game('d', 'q'), ...game('c'), 'echo $status'] }));
      })() },
      start(m) {
        const nm = (h, L, at, k) => { let n = ''; for (let i = 0; h[at(k) + L.aName + i] && i < 12; i++) n += String.fromCharCode(h[at(k) + L.aName + i]); return n; };
        const named = (h, L, at, n) => [...Array(L.nactors).keys()].filter(k => h[at(k) + L.aState] && nm(h, L, at, k) === n);
        const put = (h, L, at, k, d) => {          // (Actor k beside the character, heading d: the hub's and its record's)
          const R = dq0Rec(m), o = R.at(h[at(k) + L.aDen]), x = (h[L.pcX] | h[L.pcX + 1] << 8) + [0, 1, 1, 1, 0, -1, -1, -1][d], y = (h[L.pcY] | h[L.pcY + 1] << 8) + [-1, -1, 0, 1, 1, 1, 0, -1][d];
          h[at(k) + L.aX] = R.mem[o + R.X] = x & 255; h[at(k) + L.aX + 1] = R.mem[o + R.X + 1] = x >> 8;
          h[at(k) + L.aY] = R.mem[o + R.Y] = y & 255; h[at(k) + L.aY + 1] = R.mem[o + R.Y + 1] = y >> 8;
          h[at(k) + L.aSn] = R.mem[o + R.SN] = h[L.pcSn];
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
        };
        const wl = n => parseInt(new RegExp('^al ([0-9A-F]+) \\._' + n + '$', 'm').exec(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0w', 'dq0w.lbl'), 'latin1'))[1], 16);
        const bleeder = (g, kind, down) => (h, L, K, at, n0, sc) => {   // (One bleeding beside the character, a fellow beside it)
          const [a, b] = named(h, L, at, kind);
          if (a === undefined || b === undefined) return;
          put(h, L, at, a, 2);
          put(h, L, at, b, 1);
          const R = dq0Rec(m), ob = R.at(h[at(b) + L.aDen]);   // (The fellow friendly to the character: a shy kind keeps no distance from it)
          h[at(b) + L.aAttitude] = R.mem[ob + R.ATTITUDE] = K.AT_FRIENDLY;
          if (down) {
            const now = h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16 | h[L.now + 3] << 24, till = (now + 60000) >>> 0;
            sc.out(a, till);
            for (let i = 0; i < 4; i++) h[at(a) + L.aReady + i] = till >>> (8 * i) & 255;
            h[at(a) + L.aDoing] = K.DO_DOWN; h[at(a) + L.aPos] = K.POS_PRONE;
          }
          sc.bleed(a, 0);
          m.taskRam[h[L.task + 1]][wl('bleeds')] |= 1 << a;
          (m.who || (m.who = {}))[g] = { a, b };
        };
        const ally = (h, L, K, at) => {
          const [a] = named(h, L, at, 'small orc');
          if (a === undefined) return;
          put(h, L, at, a, 2);
          const R = dq0Rec(m), o = R.at(h[at(a) + L.aDen]);
          h[at(a) + L.aAttitude] = R.mem[o + R.ATTITUDE] = K.AT_ALLIED;
          (m.who || (m.who = {}))[2] = { a, pc: (h[L.pcsum + L.sCond] | h[L.pcsum + L.sCond + 1] << 8) & K.C_BLEEDING };
        };
        const read = g => (h, L, K) => { (m.end || (m.end = {}))[g] = { bleeds: m.taskRam[h[L.task + 1]][wl('bleeds')], pc: (h[L.pcsum + L.sCond] | h[L.pcsum + L.sCond + 1] << 8) & K.C_BLEEDING }; };
        const TREAT = [{ kind: 'TREAT', a: 1, grade: 'pass' }];
        dq0Scene(m, [
          { g: 1, line: 'wait', n: 1, rig: TREAT, call: bleeder(1, 'small orc', true) }, { g: 1, line: 'wait 2 minutes', n: 3, call: read(1) },
          { g: 2, line: 'wait', n: 1, rig: TREAT, call: ally }, { g: 2, line: 'wait 2 minutes', n: 3, call: read(2) },
          { g: 3, line: 'wait', n: 1, rig: TREAT, call: bleeder(3, 'giant rat', false) }, { g: 3, line: 'wait 2 minutes', n: 3, call: read(3) }]);
      },
      expect: ['% echo $status'],
      check(m) {
        const T = dq0Turns(m), f = [], C = require('../../../sim/lib/dq0meaning.js').constants().names, W = m.who || {}, E = m.end || {};
        const tends = g => T.filter(t => t.game === g).flatMap(t => t.intents).filter(i => i.kind === 'I_TEND');
        this.notes = [JSON.stringify({ who: W, end: E, tends: [0, 1, 2].map(g => tends(g).map(i => [i.who, i.raw.b])) })];
        if (!W[1] || !W[2] || !W[3]) return ['a scene not set: ' + JSON.stringify(W)];
        // (A fellow's: the fellow binds the senseless bleeder, its bleeding stopped)
        if (!tends(0).some(i => i.who === W[1].b + 1 && i.raw.b === W[1].a + 1)) f.push('the fellow beside the senseless bleeder not binding it (I_TEND): ' + JSON.stringify(tends(0).map(i => [i.who, i.raw.b])));
        if (tends(0).some(i => i.who === W[1].a + 1)) f.push('the senseless bleeder binding');
        if (!E[1] || (E[1].bleeds >> W[1].a & 1)) f.push('the small orc bleeding still, a fellow beside it: ' + JSON.stringify(E[1]));
        // (An ally's: it binds the character's bleeding)
        if (!W[2].pc) f.push('the character not bleeding as the ally was set beside it');
        if (!tends(1).some(i => i.who === W[2].a + 1 && i.raw.b === 0)) f.push('the ally not binding the character\'s bleeding (I_TEND at the character): ' + JSON.stringify(tends(1).map(i => [i.who, i.raw.b])));
        if (!E[2] || E[2].pc) f.push('the character bleeding still, its ally beside it: ' + JSON.stringify(E[2]));
        // (Beasts tend none)
        if (tends(2).length) f.push('a beast tending: ' + JSON.stringify(tends(2).map(i => [i.who, i.raw.b])));
        if (!E[3] || !(E[3].bleeds >> W[3].a & 1)) f.push('the rat\'s bleeding stopped, no tender: ' + JSON.stringify(E[3]));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0folkmeals', near: ['denizens'], what: "Dingus Quest Zero's hungry folk (one19's, built by one19b, 2026-12-04: WORLD-MODEL.md's Ac4, the user's of 2026-12-03: \"Folk eat three meals a day at their lair's larder, from it; with none there, they eat what they carry, then go out for food (forage, buy or rob, by their nature)\"): a hand-written theme's garrison of men-at-arms (seed 2, dq0daily's: their lair's larder a sack of rations at its home, outfits.txt's).  First, the day's hours off: a soldier at its lair's home, twelve hours hungry, the character's kit's rations its larder (laid at its lair's home: the lair's own not made yet), the character's other rations in its hand, its meal (I_EAT, posted as its mind posts it at a sitting): a ration begun from its larder (its rations one fewer), the one in hand untouched; the larder's rations put out of its reach, a meal again (its meals left of the ration begun none): the one it carries.  Then the day's hours (begun at dusk): one at its day's doings (on watch, at leisure, at work) made twenty hours hungry (past a sitting missed, the minds' W_OUT), nothing on it: it leaves them, out for food (about); and the garrison watched for a day (its game at dice offset 6, leash's round 2, 2026-12-14: at the seed's own dice, the soldiers about their whole room now (their lair's, WORLD-MODEL.md's P1), two each miss a sitting at the room's east end, their way to the larder through a fellow sitting or asleep on the square beside it, the way's step and the greedy step back taking each to and fro between two squares till the sitting's over (the leash report's section 11); of 1 to 8, 1 and 6 give three meals each here, and 2, 5 and 6 on the base, where at 1, 3, 4, 7 and 8 a soldier misses a sitting or has four in the day's hours), an hour at a time, every one twelve hours hungry as it begins, the character's rations (nine) its larder: each soldier that's an actor all day eats three meals in it (the world's, its want fed: one a sitting, as it wakes, halfway through its day or its second watch, and its supper), a watch-keeper's as other folk's",
      init: 't_rc', cycles: 6000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['echo hour 128 >> /ram/s.sc', 'echo sky 0 > /ram/t.sc', ...['g', 'h', 'i'].flatMap(d => ['mkdir /ram/' + d, "echo 'faction | Guard | manarms | 0-0 | 12 | captain | 0 | u | -' > /ram/" + d + '/theme.txt']),
        'dq0 -p t -s 2 -c /ram/c.hm -T -d /ram/g -k rations', ...Array(3).fill('wait 10 minutes'), 'quit',
        'dq0 -p t -s 2 -c /ram/c.hm -T -d /ram/h -S /ram/t.sc', ...Array(4).fill('wait 20 minutes'), 'wait 10 minutes', 'wait 10 minutes', 'quit',
        'dq0 -p t -s 2 -c /ram/c.hm -T -d /ram/i -S /ram/t.sc -R 6', 'wait 1 minute', ...Array(25).fill('wait 1 hour'), 'quit', 'echo $status'] })) },
      start(m) {
        const H = require('../../../games/dq0/hubgen.js').load(), HX = H.off('actor', 'hx'), HY = H.off('actor', 'hy'), DMEAL = H.off('uirec', 'dmeal');
        const u16 = (b, o) => b[o] | b[o + 1] << 8, w16 = (b, o, v) => { b[o] = v & 255; b[o + 1] = v >> 8 & 255; };
        const nm = (h, L, at, k) => { let n = ''; for (let i = 0; h[at(k) + L.aName + i] && i < 12; i++) n += String.fromCharCode(h[at(k) + L.aName + i]); return n; };
        const soldiers = (h, L, at) => [...Array(L.nactors).keys()].filter(k => h[at(k) + L.aState] === 1 && nm(h, L, at, k) === 'soldier');
        const items = (L, fn) => { const per = Math.floor(0x2000 / L.itemSize); for (let i = 1; i < L.nitems; i++) { const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize; if (b && b[o + L.iKind]) fn(i, b, o); } };
        const itemAt = (L, i) => { const per = Math.floor(0x2000 / L.itemSize); return [m.dq0.bank(L.item0 + Math.floor(i / per)), (i % per) * L.itemSize]; };
        const at0 = (L, k) => L.actor + k * L.actorSize;
        const root = (L, K, b, o) => { for (let d = 0; b[o + L.iWhere] === K.IW_ITEM && d < 6; d++) [b, o] = itemAt(L, u16(b, o + L.iX)); return [b, o]; };
        const mine = (L, K) => { const r = []; items(L, (i, b, o) => { const [rb, ro] = root(L, K, b, o); if (b[o + L.iKind] === K.KI_RATIONS && rb[ro + L.iWhere] === K.IW_ACTOR && u16(rb, ro + L.iX) === 0) r.push(i); }); return r; };
        const lay = (L, K, i, sn, x, y) => { const [b, o] = itemAt(L, i); b[o + L.iWhere] = K.IW_SQUARE; b[o + L.iSn] = sn; w16(b, o + L.iX, x); w16(b, o + L.iY, y); b[o + L.iFlags] &= ~6; };
        const qty = (L, i) => { const [b, o] = itemAt(L, i); return b[o + L.iKind] ? b[o + L.iQty] : 0; };   // (A lot used up: its record free)
        const eat = (h, L, K, at, k, sc) => { const ui = m.dq0.bank(K.UI_BANK); if (ui) ui[DMEAL + 1 + k] = 0; sc.want(k, { h: 720, t: 0 }); dq0Intent(h, L, K.I_EAT, k, { b: 1 }); };
        dq0Scene(m, [
          { g: 1, line: 'wait 10 minutes', n: 1, call: (h, L, K, at, n0, sc) => {   // (A soldier at its home, the character's rations in its hand: a meal)
            const k = soldiers(h, L, at)[0];
            if (k === undefined) return;
            const R = dq0Rec(m), o = R.at(h[at(k) + L.aDen]), hx = u16(h, at(k) + HX), hy = u16(h, at(k) + HY), [lr, r] = mine(L, K);   // (The character's
            if (!lr || !r) { m.meal = { k, lr, r }; return; }   //   kit's rations its larder, at its lair's home; dq0 -k's in its hand)
            lay(L, K, lr, h[at(k) + L.aSn], hx, hy);
            w16(h, at(k) + L.aX, hx); w16(h, at(k) + L.aY, hy); w16(R.mem, o + R.X, hx); w16(R.mem, o + R.Y, hy);
            h[at(k) + L.aDoing] = K.DO_WAIT;
            const [b, io] = itemAt(L, r), did = u16(h, at(k) + L.aDid);
            b[io + L.iWhere] = K.IW_DEN; b[io + L.iOwner] = did & 255; b[io + L.iHide] = did >> 8; b[io + L.iFlags] = (b[io + L.iFlags] | 2) & ~4; b[io + L.iSn] = 2;
            m.meal = { k, lr, r, l0: qty(L, lr), r0: b[io + L.iQty] };
            h[L.denSeq] = h[L.denSeq] + 1 & 255;
            eat(h, L, K, at, k, sc);
          } },
          { g: 1, line: 'wait 10 minutes', n: 2, call: (h, L, K, at, n0, sc) => {   // (Its larder put out of its reach: a meal again)
            const M = m.meal;
            if (!M || !M.lr || !M.r) return;
            M.l1 = qty(L, M.lr); M.r1 = qty(L, M.r);
            const [b, o] = itemAt(L, M.lr);
            w16(b, o + L.iX, u16(b, o + L.iX) + 6);
            eat(h, L, K, at, M.k, sc);
          } },
          { g: 1, line: 'wait 10 minutes', n: 3, call: (h, L) => { const M = m.meal; if (M && M.lr && M.r) { M.l2 = qty(L, M.lr); M.r2 = qty(L, M.r); } } },
          ...[1, 2, 3, 4].map(n => ({ g: 2, line: 'wait 20 minutes', n, call: (h, L, K, at, n0, sc) => {   // (One at its day's doings (on watch, at
            if (m.fo && m.fo.k !== undefined) return;                                                //   leisure, at work) twenty hours hungry, nothing on it)
            const day = [K.DO_GUARD, K.DO_LEISURE, K.DO_WORK], k = soldiers(h, L, at).find(j => day.includes(h[at(j) + L.aDoing]));
            m.fo = { k, doing: k === undefined ? null : h[at(k) + L.aDoing], n };
            if (k === undefined) return;
            const did = u16(h, at(k) + L.aDid);
            items(L, (i, b, o) => { if (b[o + L.iWhere] === K.IW_DEN && (b[o + L.iOwner] | b[o + L.iHide] << 8) === did) { b[o + L.iWhere] = K.IW_SQUARE; b[o + L.iSn] = 7; } });
            sc.want(k, { h: 1200, t: 0 });
          } })),
          { g: 3, line: 'wait 1 minute', n: 1, call: (h, L, K, at, n0, sc) => {   // (Its larder the character's rations, nine, at the lair's home)
            const ks = soldiers(h, L, at), [r] = mine(L, K);
            if (!ks.length || !r) return;
            lay(L, K, r, h[at(ks[0]) + L.aSn], u16(h, at(ks[0]) + HX), u16(h, at(ks[0]) + HY));
            const [b, o] = itemAt(L, r);
            b[o + L.iQty] = 9;
            m.homes = ks.map(k => [u16(h, at(k) + HX), u16(h, at(k) + HY)]);
            for (const k of [...Array(L.nactors).keys()].filter(j => h[at(j) + L.aState] === 1)) sc.want(k, { h: 720, t: 0 });
          } },
        ]);
      },
      expect: ['% echo $status'],
      check(m) {
        const T = dq0Turns(m), f = [], C = require('../../../sim/lib/dq0meaning.js').constants().names, M = m.meal || {}, O = m.fo || {};
        this.notes = [JSON.stringify({ meal: M, out: O })];
        // (The larder first, then what it carries)
        if (!M.lr || !M.r) f.push('no soldier with a larder and the character\'s rations: ' + JSON.stringify(M));
        else {
          if (M.l1 !== M.l0 - 1 || M.r1 !== M.r0) f.push('its meal not from its larder (a ration begun from the sack, the one in hand untouched): ' + JSON.stringify(M));
          if (M.l2 !== M.l1 || M.r2 !== M.r1 - 1) f.push('its larder out of reach, its meal not from what it carries: ' + JSON.stringify(M));
        }
        // (Out for food: off its day's doings)
        const g2 = T.filter(t => t.game === 1), last = g2[g2.length - 2], DAY = ['DO_GUARD', 'DO_LEISURE', 'DO_WORK'];
        if (O.k === undefined) f.push('no soldier at its day\'s doings: ' + JSON.stringify(O));
        else {
          const a = last && last.after && last.after.actors.find(x => x.k === O.k);
          if (!a || DAY.includes(a.doing)) f.push('the hungry one still at its day\'s doings, not out for food: ' + JSON.stringify(a));
        }
        // (Three meals a day: each soldier an actor all day, its sittings' meals over the day's 24 hours (the second hour's line on))
        const g3 = T.filter(t => t.game === 2 && t.line === 'wait 1 hour').slice(1), meals = {};
        for (const t of g3) for (const r of dq0Rep(t, 'slot0', { rs: 'RS_TIME' })) if (r.other && r.ask && r.ask.meals) meals[r.other - 1] = (meals[r.other - 1] || 0) + r.ask.meals;   // (Its meals eaten: the world's act, the ruleset's want fed)
        const all = g3.length !== 24 ? [] : [...Array(8).keys()].filter(k => g3.every(t => t.after && t.after.actors.some(a => a.k === k && a.state === 1 && a.name === 'soldier')));
        this.notes.push(JSON.stringify({ hours: g3.length, all, meals, homes: m.homes }));
        if (!all.length) f.push('no soldier an actor all day: ' + g3.length + ' hours');
        else if (all.some(k => meals[k] !== 3)) f.push('not three meals a day: ' + JSON.stringify(all.map(k => [k, meals[k] || 0])));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0robcoins', outfit: true, near: ['denizens', 'money'], what: "Dingus Quest Zero's robber takes coins of any kind (the check of HOUSE.md, 2026-11-03: its takes were pennies alone by the kind's number; crowns and farthings are the appraisal's metal; HOUSE.md's denizens taking things): a bandit, a robber by its kind, armed, put beside crowns the character's let fall: it takes them up by the take rule; farthings the same; and the character senseless (dq0PcShock's) with crowns and farthings carried and a bandit put beside it: it goes through its things and takes them as it takes its pennies (the same fault, 2026-11-03: a robbery's its pennies alone by the kind's number)",
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k crowns -S /ram/s.sc',
        'drop the crowns', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait', 'quit',
        'mkdir /ram/h', 'cp /ram/g/d1/theme.txt /ram/h/theme.txt', 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -k farthings -S /ram/s.sc', 'drop the farthings', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait', 'quit',
        'mkdir /ram/i', 'cp /ram/g/d1/theme.txt /ram/i/theme.txt', 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/i -k crowns,farthings -S /ram/s.sc', 'i', 'wait', 'wait', 'i', 'quit', 'echo $status'] })) },
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, name: 'bandit', beside: 'face' }, { g: 2, line: 'wait', n: 1, name: 'bandit', beside: 'face' },
          { g: 3, line: 'wait', n: 1, name: 'bandit', beside: 'face', engage: true }, { g: 3, line: 'wait', n: 1, call: () => dq0PcShock(m, 3000) }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), s = dq0Prose(out), G = s.split('% dq0 ').slice(1), f = [];
        const picks = g => T.flatMap(t => [...t.events, ...t.dens]).filter(e => e.game === g && e.kind === 'E_BEAT' && e.beat === 'WB_PICKS');
        if (G.length !== 3) return ['not three games: ' + G.length];
        for (const [g, w] of [[0, 'crowns'], [1, 'farthings']]) {
          if (!picks(g).length) f.push('the bandit never took the ' + w + ' up');
          else if (!new RegExp(w).test(G[g].slice(G[g].indexOf('> wait')))) f.push('not told of the ' + w + ' taken');
        }
        const i1 = T.filter(t => t.line === 'i')[0], i2 = T.filter(t => t.line === 'i')[1], has = (u, n) => u && u.after ? dq0Carried(u.after).some(i => i.name === n) : null;
        if (!has(i1, 'crowns') || !has(i1, 'farthings') || !has(i1, 'pennies')) f.push('the coins not carried to begin with');
        if (!/goes through your things/.test(G[2])) f.push('not robbed');
        for (const n of ['crowns', 'farthings', 'pennies']) if (has(i2, n)) f.push('robbed, its ' + n + ' left on it');
        return f;
      },
      sdcard: true
    },
    {
      // (dq0sky=0, 2026-11-03, a scene's: with seed 2's sky the dice other, a record on its rounds finds the body, not an actor: the faction's a step worse, no alarm heard, as the rule is)
      name: 'dq0daily', near: ['denizens'], what: "Dingus Quest Zero's daily life (2026-10-31: DENIZENS.md's daily life, HOUSE.md's the denizens' day, for review; dq0d.c's part 9): the denizens' days by their kinds (kinds.txt's day and work) and the game's clock (the game begun at dusk, 18 o'clock, the house's), by the actors' records and their events: a hand-written theme's garrison of men-at-arms (seed 2, their lair south of the start; soldiers keep watches) watched for four hours from the start, half an hour at a time: a third of them on watch, walking their rounds (moving between one look and the next), a third asleep, as the clock goes on, the third that wakes at its meal (folk, at their larder: fed, the bodies' want); the watch relieved as it changes at 20 o'clock (those on watch before it asleep after, others on watch: none the same); those on watch talking as they go and the sleepers snoring (their events, DE_TALK and DE_SNORE); and the stand-in's giant rats by the way down (seed 3), nocturnal, the character gone down the ladder (out of their senses: those watching it don't sleep) and its torch put out (so its burning out breaks no long wait), the day's hour poked to 10 o'clock as it goes (dq0Hour's), their records (dq0d's, away from the character: decided lazily, by the clock) read as each look is typed: asleep at their lair's home (its square or one beside it) ten minutes on, not looked at again till they wake (due after 16 o'clock: more than five hours on); up as they wake (16 o'clock: a beast's meal its prey, the bodies' want, no meal of the day's), and about by 18 o'clock (due a minute or so on, as ever); and the garrison again, a body of theirs found on the rounds: the scene set by pokes as the first line's typed (dq0Rec's: a soldier of another lair, away, its record made dead in the near lair's home, as killed: its faction's body not found yet, dq0d's unf), the alarm raised as one on watch comes by it (DE_ALARM), once, its faction's attitude to the character a step worse (unfriendly to hostile: the head's fatt)",
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(['bind -a /sd/0/games /bin', 'echo sky 0 >> /ram/s.sc', 'hmchar -q -s 5 -u feudal -c hunter -o /ram/c.hm', 'mkdir /ram/s',
        "echo 'faction | Guard | manarms | 0-0 | 12 | captain | 0 | u | -' > /ram/s/theme.txt",
        'dq0 -p t -s 2 -c /ram/c.hm -T -d /ram/s -S /ram/s.sc', ...Array(8).fill('wait 30 minutes'), 'quit',
        'dq0 -p t -s 3 -c /ram/c.hm -T -S /ram/s.sc', 'd', 'douse the torch', 'wait 10 minutes', 'look', 'wait 6 hours 30 minutes', 'look', 'wait 2 hours', 'look', 'quit',
        'mkdir /ram/t', 'cp /ram/s/d1/theme.txt /ram/t/theme.txt', 'dq0 -p t -s 2 -c /ram/c.hm -T -d /ram/t -S /ram/s.sc', 'wait 1 minute', ...Array(4).fill('wait 30 minutes'), 'quit', 'echo $status']) },
      start(m) {
        dq0Hour(m, [{ g: 2, line: 'd', n: 1, hour: 10 }]);   // (The rats' game at 10 o'clock: asleep by day)
        const a = m.acia, read = a.read;                      // (The rats' records as each look's typed: dq0Rec's)
        let typed = '';
        m.rats = [];
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (typed === 'wait 1 minute' && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, () => {   // (Game 3: a body of the garrison's in its near lair's home: a scene)
                const R = dq0Rec(m), u16 = o => R.mem[o] | R.mem[o + 1] << 8, w16 = (o, v) => { R.mem[o] = v & 255; R.mem[o + 1] = v >> 8; };
                const MANARMS = 28, at = [...Array(224).keys()].map(i => R.at(i)).filter(o => R.mem[o] === MANARMS);
                const near = at.find(o => R.mem[o + R.FLAGS] & 2), far = at.find(o => !(R.mem[o + R.FLAGS] & 6) && u16(o + 21) !== (near ? u16(near + 21) : -1));
                if (near && far) {
                  R.mem[far + R.FLAGS] = 4 | 8;               // (D_DEAD, D_MET: killed as an actor)
                  w16(far + 8, u16(near + 21));
                  w16(far + 10, u16(near + 23));
                  R.mem[far + R.SN] = R.mem[near + R.SN];
                  const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
                  dq0LaterRam(m)[parseInt(/^al ([0-9A-F]+) \._unf$/m.exec(lbl)[1], 16) + (R.mem[far + 25] & 7)] = 1;
                  m.body = { fac: R.mem[far + 25] };
                }
              }, null, 'a body of the garrison\'s', true);
              if (typed === 'wait 30 minutes' && m.dq0 && m.body) {   // (The faction's attitude to the character, the head's fatt)
                const h = m.dq0.bank(0), lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
                (m.body.fatt = m.body.fatt || []).push(m.taskRam[h[12 + 2]][parseInt(/^al ([0-9A-F]+) \._hd$/m.exec(lbl)[1], 16) + 4 + (m.body.fac & 7)]);
              }
              if (typed === 'look' && m.dq0) {
                const R = dq0Rec(m), h = m.dq0.bank(0), u16 = o => R.mem[o] | R.mem[o + 1] << 8, recs = [];
                for (let i = 0; i < 224; i++) {
                  const o = R.at(i);
                  if (R.mem[o] === 1 && (R.mem[o + R.FLAGS] & 3) === 1 && R.mem[o + R.SN] === 0)   // (A giant rat, out, not an actor)
                    recs.push({ id: u16(o + 4), x: u16(o + 8), y: u16(o + 10), hx: u16(o + 21), hy: u16(o + 23), ready: u16(o + 12) + u16(o + 14) * 65536 });
                }
                m.rats.push(recs);
              }
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m) {
        const T = dq0Turns(m), f = [], waits = T.filter(t => t.line === 'wait 30 minutes').slice(0, 8);
        const men = s => s ? s.actors.filter(a => a.state && a.name === 'soldier') : [], on = (s, d) => men(s).filter(a => a.doing === d);
        const show = s => JSON.stringify(men(s).map(a => [a.did, a.doing, a.x, a.y]));
        if (waits.length !== 8 || !waits.every(t => t.after && men(t.after).length >= 3)) f.push('the garrison not about the character as it waits: ' + waits.map(t => show(t.after)).join(' '));
        else {
          const both = waits.filter(t => on(t.after, 'DO_GUARD').length && on(t.after, 'DO_SLEEP').length);   // (One on its way to bed, now and then)
          if (both.length < 6) f.push('not some on watch and some asleep, at most looks: ' + waits.map(t => show(t.after)).join(' '));
          const walked = waits.slice(1).some((t, i) => on(t.after, 'DO_GUARD').some(a => { const b = men(waits[i].after).find(c => c.did === a.did && c.doing === 'DO_GUARD'); return b && (b.x !== a.x || b.y !== a.y); }));
          if (!walked) f.push('those on watch not walking their rounds: ' + waits.map(t => show(t.after)).join(' '));
          const g1 = new Set([0, 1].flatMap(i => on(waits[i].after, 'DO_GUARD').map(a => a.did))), g2 = new Set([5, 6].flatMap(i => on(waits[i].after, 'DO_GUARD').map(a => a.did)));
          if (!g1.size || !g2.size || [...g2].some(d => g1.has(d))) f.push('the watch not relieved at 20 o\'clock: before ' + [...g1] + ', after ' + [...g2]);
          const slept = [5, 6].flatMap(i => men(waits[i].after).filter(a => g1.has(a.did)));   // (Asleep, or on the way to bed: never on watch)
          if (!slept.some(a => a.doing === 'DO_SLEEP') || slept.some(a => a.doing === 'DO_GUARD')) f.push('those on watch before it not asleep after: ' + show(waits[5].after) + ' ' + show(waits[6].after));
          const evs = waits.flatMap(t => t.dens.filter(e => e.kind === 'E_DEN'));
          if (!evs.some(e => e.de === 'DE_TALK')) f.push('those on watch never talking as they go');
          if (!evs.some(e => e.de === 'DE_SNORE')) f.push('the sleepers never snoring');
          if (!waits.some(t => on(t.after, 'DO_EAT').length)) f.push('none of its third at its meal as it wakes: ' + waits.map(t => show(t.after)).join(' '));
        }
        const looks = T.filter(t => t.line === 'look'), home = r => Math.max(Math.abs(r.x - r.hx), Math.abs(r.y - r.hy)) <= 1, H = 36000;
        const rs = i => (looks[i] && looks[i].at ? looks[i].at.now : '?') + ' ' + JSON.stringify((m.rats[i] || []).map(r => [r.id, r.x - r.hx, r.y - r.hy, r.ready, looks[i] && looks[i].at ? r.ready - looks[i].at.now : r.ready]));
        if (looks.length !== 3 || m.rats.length !== 3 || m.rats.some(l => l.length < 2) || looks.some(t => !t.at)) f.push('the rats\' records not read as the looks were typed: ' + m.rats.length);
        else {
          const due = i => m.rats[i].map(r => r.ready - looks[i].at.now);
          if (!m.rats[0].every(home) || due(0).some(d => d < 5 * H)) f.push('the rats not asleep at home at 10 o\'clock, due as they wake: ' + rs(0));
          if (due(1).some(d => d > 6000)) f.push('the rats not up as they woke, past sixteen hours: ' + rs(1));
          if (due(2).some(d => d > 6000)) f.push('the rats not about at 18 o\'clock: ' + rs(2));
        }
        const g3 = T.filter(t => t.line === 'wait 30 minutes').slice(8), alarms = g3.flatMap(t => t.dens.filter(e => e.kind === 'E_DEN' && e.de === 'DE_ALARM'));
        if (!m.body) f.push('the body\'s scene not set: no soldier of another lair away');
        else {
          if (alarms.length !== 1) f.push('the alarm not raised once as the body was found: ' + alarms.length);
          if (!m.body.fatt || m.body.fatt[0] !== 1 || m.body.fatt[m.body.fatt.length - 1] !== 0) f.push('the garrison\'s attitude not a step worse as the body was found: ' + JSON.stringify(m.body.fatt));
        }
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0asleep', near: ['denizens'], meaning: true, what: "Dingus Quest Zero's sleepers lying down (2026-11-02: the minds' leftovers of slices 4.5-4.7; DENIZENS.md's ways, positions, bodies found, HOUSE.md's lying down to sleep, for review): dq0daily's garrison of men-at-arms (seed 2, their lair south of the start), watched for two hours from the start, ten minutes at a time: those asleep at their beds lying prone (the hub's actors' pos, POS_PRONE, I_RISE's: the world's), none of them standing asleep for long, and the snores still heard (an event told where a sleeper lies: not got up for)",
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/t',
        "echo 'faction | Guard | manarms | 0-0 | 12 | captain | 0 | u | -' > /ram/t/theme.txt",
        'dq0 -p t -s 2 -c /ram/c.hm -T -d /ram/t', ...Array(12).fill('wait 10 minutes'), 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      check(m) {
        const T = dq0Turns(m), f = [];
        const sleepers = T.flatMap(t => t.after ? t.after.actors.filter(a => a.state && a.name === 'soldier' && a.doing === 'DO_SLEEP') : []);
        if (!sleepers.length) f.push('none of the garrison near the character asleep at a look');
        else if (sleepers.filter(a => a.pos === 1).length * 2 < sleepers.length) f.push('the sleepers not lying prone: ' + JSON.stringify(sleepers.map(a => [a.did, a.pos])));
        if (!T.flatMap(t => t.dens).some(e => e.kind === 'E_DEN' && e.de === 'DE_SNORE')) f.push('the sleepers never snoring');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0rounds', near: ['denizens'], what: "Dingus Quest Zero's bodies found on the records' rounds (2026-11-02: the minds' leftovers; DENIZENS.md's ways, positions, bodies found, HOUSE.md's a body found on a record's rounds, for review; dq0d.c's part 17, rfound): dq0daily's garrison of men-at-arms and their captain (seed 2, their lair by the way down where the character starts), the character gone down the way (d: the garrison no actors after, their records going about their days, on watch walking their rounds); the scene set by pokes as the first wait's typed (dq0Rec's: a soldier of the placed lair, its rank poked a post's (D_RANK: a leader), made dead at its lair's home, as killed there: its faction's body not found yet, dq0d's unf; the lair's others put six squares from it, so a gathering's its own); waited for two hours, ten minutes at a time, the records read as each wait's typed: the body found by one of them on its rounds (its record's D_MET cleared), out of the character's hearing (no alarm told), its faction's attitude to the character a step worse (the head's fatt), every other of its lair gathered to it as it's found (each on a square beside it, none of them all there before), and, a leader's body, its loss known to them all (their records' D_LOST)",
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/t',
        "echo 'faction | Guard | manarms | 0-0 | 12 | captain | 0 | u | -' > /ram/t/theme.txt",
        'dq0 -p t -s 2 -c /ram/c.hm -T -d /ram/t', 'd', 'wait 1 minute', ...Array(12).fill('wait 10 minutes'), 'quit', 'echo $status'] })) },
      start(m) {
        const a = m.acia, read = a.read;
        let typed = '';
        m.samples = [];
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13 && m.dq0 && m.dq0.bank(0) && /^wait/.test(typed)) {
              const scene = typed === 'wait 1 minute' && !m.body, body = () => {   // (The scene's line a scene: the records' copy, the minds' own later)
              const R = dq0Rec(m), h = m.dq0.bank(0), u16 = o => R.mem[o] | R.mem[o + 1] << 8, w16 = (o, v) => { R.mem[o] = v & 255; R.mem[o + 1] = v >> 8; };
              const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1');
              const ad = dq0Ad(lbl), ram = scene ? dq0LaterRam(m) : m.taskRam[h[12 + 2]];
              const MANARMS = 28, all = [...Array(224).keys()].map(i => R.at(i)), out = all.filter(o => R.mem[o] && (R.mem[o + R.FLAGS] & 7) === 1);
              if (typed === 'wait 1 minute' && !m.body) {   // (A soldier with a post, dead at its lair's home, the rest away from it)
                const g = out.filter(o => out.some(p => p !== o && R.mem[p + 25] === R.mem[o + 25] && u16(p + 21) === u16(o + 21)));
                const o = g[0];
                m.outs = out.length;
                if (o) {
                  R.mem[o + R.FLAGS] = 4 | 8 | 1 << 5;      // (D_DEAD, D_MET: killed as an actor; D_RANK 1, a post)
                  for (const p of g) if (p !== o) w16(p + 8, u16(p + 21) + 6);
                  w16(o + 8, u16(o + 21));
                  w16(o + 10, u16(o + 23));
                  ram[ad('unf') + (R.mem[o + 25] & 7)] = 1;
                  m.body = { o, x: u16(o + 21), y: u16(o + 23), fac: R.mem[o + 25] };
                }
              }
              if (m.body) {
                const b = m.body.o, mine = out.filter(o => o !== b && R.mem[o + 25] === m.body.fac);
                m.samples.push({ met: R.mem[b + R.FLAGS] & 8, fatt: ram[ad('hd') + 4 + (m.body.fac & 7)],
                  near: mine.filter(o => Math.max(Math.abs(u16(o + 8) - m.body.x), Math.abs(u16(o + 10) - m.body.y)) <= 1).length,
                  lost: mine.filter(o => R.mem[o + R.FLAGS] & 16).length, n: mine.length });
              }
              };
              if (scene) dq0SceneNow(m, body, null, 'a soldier dead at its post', true); else body();
            }
            if (c === 13) typed = '';
            else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m) {
        const T = dq0Turns(m), f = [], S = m.samples;
        if (!m.body) return ['the scene not set: no lair of the garrison placed with its records out and not actors (' + m.outs + ' out)'];
        const i = S.findIndex(s => !s.met);
        if (i < 0) f.push('the body never found on the records\' rounds: ' + JSON.stringify(S));
        else {
          if (!(S[S.length - 1].fatt < S[0].fatt)) f.push('the garrison\'s attitude not a step worse as the body was found: ' + JSON.stringify(S.map(s => s.fatt)));
          if (!i || S.slice(0, i).some(s => s.near === s.n)) f.push('its faction all about the body before it was found: ' + JSON.stringify(S));
          if (S[i].near !== S[i].n || !S[i].n) f.push('its faction not gathered to the body as it was found: ' + JSON.stringify(S));
          if (S[i].lost !== S[i].n) f.push('the leader\'s loss not known to its faction (D_LOST): ' + JSON.stringify(S));
          if (S[i - 1].lost) f.push('its loss known before it was found: ' + JSON.stringify(S));
        }
        if (T.flatMap(t => t.dens).some(e => e.kind === 'E_DEN' && e.de === 'DE_ALARM')) f.push('an alarm told: the records\' finding is out of the character\'s hearing');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0leisure', near: ['denizens'], what: "Dingus Quest Zero's leisure (the user's, 2026-10-31: \"For what folk are doing, there should be a \\\"leisure time\\\" state where denizens sit around reading, dicing, talking, drinking, playing other games, etc.\"; DENIZENS.md's daily life, HOUSE.md's leisure, for review; dq0d.c's parts 9 and 10), by the actors' records and their events: dq0daily's garrison of men-at-arms (seed 2, their lair south of the start; soldiers keep watches, a third about, its meal then two hours' leisure) watched from the start, half an hour at a time till half past nine: some at leisure (DO_LEISURE and its pastime, one of a soldier's: dice, a board game, talk, song, drink, mending), those of a lair at a social pastime at it together (the same pastime, a few squares apart in the room they gather in), heard at it (DE_PASTIME's events: dice rattling, laughter, singing); one at its cups in drink after (its mood's AM_DRUNK, the hub's, as the next line's typed); then one at leisure put beside the character (a test's scene: its square the hub's and its record's) and struck at, rising to fight and letting its pastime go, told (DE_UP and its pastime); and the garrison's game begun at 13 o'clock (the environment's dq0hour=13), the third with the lair's two (ids 4 and 7) about, at leisure together after its meal",
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/s',
        "echo 'faction | Guard | manarms | 0-0 | 12 | captain | 0 | u | -' > /ram/s/theme.txt",
        'dq0 -p t -s 2 -c /ram/c.hm -T -d /ram/s', ...Array(7).fill('wait 30 minutes'), 'wait 1 minute', 'attack the soldier', 'quit',
        'mkdir /ram/u', 'cp /ram/s/d1/theme.txt /ram/u/theme.txt', 'echo hour 13 >> /ram/s.sc', 'dq0 -p t -s 2 -c /ram/c.hm -T -d /ram/u -S /ram/s.sc', ...Array(3).fill('wait 30 minutes'), 'quit', 'echo $status'] })) },
      start(m) {
        dq0Scene(m, []);                                       // (The actors' moods and doings at each line's Enter: m.hearts)
        const a = m.acia, read = a.read;                      // (One at leisure put beside the character as the first wait
        let typed = '', seen = 0;                             //   of a minute's typed)
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (typed === 'wait 1 minute' && !seen++ && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L, K, at) => {   // (A scene: the hub's copy, its record's)
                const w16 = (o, v) => { h[o] = v & 255; h[o + 1] = v >> 8 & 255; };
                const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && h[at(j) + L.aDoing] >= K.DO_LEISURE);
                if (k !== undefined) {
                  const d = h[L.pcFace] & 7, x = (h[L.pcX] | h[L.pcX + 1] << 8) + [0, 1, 1, 1, 0, -1, -1, -1][d], y = (h[L.pcY] | h[L.pcY + 1] << 8) + [-1, -1, 0, 1, 1, 1, 0, -1][d];
                  const R = dq0Rec(m), o = R.at(h[at(k) + L.aDen]);
                  w16(at(k) + L.aX, x);
                  w16(at(k) + L.aY, y);
                  h[at(k) + L.aSn] = h[L.pcSn];
                  h[at(k) + L.aPos] = K.POS_STANDING;
                  R.mem[o + R.X] = x & 255; R.mem[o + R.X + 1] = x >> 8;
                  R.mem[o + R.Y] = y & 255; R.mem[o + R.Y + 1] = y >> 8;
                  R.mem[o + R.SN] = h[L.pcSn];
                  h[L.denSeq] = h[L.denSeq] + 1 & 255;
                  m.risen = { k, past: h[at(k) + L.aDoing] - K.DO_LEISURE };
                }
              }, null, 'one at leisure beside the character', true);
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m) {
        const T = dq0Turns(m), f = [], C = require('../../../sim/lib/dq0meaning.js').constants().names, LEISURE = C.DO_LEISURE, PT = ['read', 'dice', 'game', 'talk', 'sing', 'drink', 'mend', 'whittle'];
        const waits = T.filter(t => t.line === 'wait 30 minutes'), num = d => typeof d === 'number' ? d : C[d];
        const men = s => s ? s.actors.filter(a => a.state && a.name === 'soldier') : [], at = s => men(s).filter(a => num(a.doing) >= LEISURE);
        const show = s => JSON.stringify(men(s).map(a => [a.did, a.doing, a.x, a.y]));
        const lei = waits.flatMap(t => at(t.after));
        if (!lei.length) f.push('none at leisure: ' + waits.map(t => show(t.after)).join(' '));
        if (lei.some(a => !['dice', 'game', 'talk', 'sing', 'drink', 'mend'].includes(PT[num(a.doing) - LEISURE]))) f.push('a pastime not a soldier\'s: ' + JSON.stringify(lei.map(a => a.doing)));
        const together = waits.some(t => at(t.after).some(a => { const p = num(a.doing) - LEISURE; return p >= 1 && p <= 5 &&
          at(t.after).some(b => b.did !== a.did && num(b.doing) === num(a.doing) && Math.max(Math.abs(a.x - b.x), Math.abs(a.y - b.y)) <= 4); }));
        if (!together) f.push('no two of a lair at a social pastime together: ' + waits.map(t => show(t.after)).join(' '));
        const evs = waits.flatMap(t => t.dens.filter(e => e.kind === 'E_DEN'));
        if (!evs.some(e => e.a > C.DE_PASTIME && e.a < C.DE_UP)) f.push('no pastime heard (DE_PASTIME)');
        const drinkers = (m.hearts || []).filter(h => h.acts.some(x => x.doing === LEISURE + 5));
        if (drinkers.length && !(m.hearts || []).some(h => h.acts.some(x => x.mood & 0x10))) f.push('one at its cups never in drink (AM_DRUNK)');
        if (!m.risen) f.push('none at leisure to put beside the character');
        else {
          const ups = T.filter(t => t.line === 'wait 1 minute' || t.line === 'attack the soldier').flatMap(t => t.dens.filter(e => e.kind === 'E_DEN' && e.a === C.DE_UP + m.risen.past));
          if (!ups.length) f.push('the one put beside the character not told letting its pastime go (DE_UP + ' + PT[m.risen.past] + ')');
        }
        return f;
      },
      sdcard: true
    },
    {
      // (Digging, every actor's: the one-path plan's stage 2, 2026-11-23, ONE-PATH.md's 2.1 and 2.7, the act audit's E1, G-13)
      name: 'dq0digact', outfit: true, meaning: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's digging, every actor's by the same code (ONE-PATH.md's 2.1 and 2.7: the one-path plan's stage 2, digging, 2026-11-23; the user's, 2026-11-17: \"the player and any agent's interaction with the world are handled the same, in all cases\"): the character with a pick digs the wall north of seed 374's start (\"dig north\": asked as it begins whether anything it has bites, the referee's RS_DIG_QUERY, actor 0; each spell the act table's dig row, ten minutes, its noise the row's, the referee's P_DIG test by its sheet, its rate the house's pick's by the grade, the pick worn), and dq0tunnel's dwarf miner digs round the portcullis let down (seed 1, dq0tunnel's dice offset 4: its own dig, the same spell, dq0w.c's dig_spell: asked as it begins, actor its own; each spell the row's ten minutes on its ready, its noise told at the row's loudness, the same test by its own sheet, the same rate by the grade for the same tool chosen by the referee among its things, its own pick worn); and a dwarf miner kept from the character by its cell's door made secret (its portal's state, PS_HIDDEN, poked; its search done already, the minds' asrch, so it's the dig that finds it) digs at the door as the wall it seems, and finds it as its facing comes off (E_DEN DE_DIGFOUND at the door, the act table's digfound row: the door no longer hidden, a find for every one, as the character's own dig finds one)",
      init: 't_rc', cycles: 4500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'mkdir /ram/h', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Diggers | khuzmin | 0-0 | 96 | - | 0 | w | -' > /ram/g/theme.txt", 'cp /ram/g/theme.txt /ram/h/theme.txt',
        'dq0 -p t -s 374 -c /ram/c.hm -k pick -T -S /ram/s.sc', 'dig north', 'quit',
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc -R 4', 'open the door', 'go through it', 'turn around', 'close the door ahead', 'wait', 'wait 2 hours', 'wait', 'quit',
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -S /ram/s.sc', 'open the door', 'close the door', 'wait 1 minute', 'wait 30 minutes', 'wait 30 minutes', 'look', 'quit',
        'echo $status'] })) },
      start(m) {
        dq0OnWords(m, [{ g: 2, line: 'wait 2 hours', n: 1, words: 'A fresh tunnel opens', text: 'stop\r' }]);   // (dq0tunnel's)
        const others = (h, L) => { for (let k = 0; k < L.nactors; k++) if (h[L.actor + k * L.actorSize + L.aName] && (!m.door || k !== m.door.k)) h[L.actor + k * L.actorSize + L.aAttitude] = 3; };
        dq0DoorScene(m, 'wait 1 minute', 'dwarf miner', (h, o, L, K) => {   // (Game 3's: the cell's door, shut, made secret; its search done)
          m.g2 = m.door;
          const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'), ad = dq0Ad(lbl), ram = dq0LaterRam(m);
          const k = (o - L.actor) / L.actorSize, f = h[L.pcFace], u16 = a => h[a] | h[a + 1] << 8;
          const x = u16(L.pcX) + [0, 1, 1, 1, 0, -1, -1, -1][f], y = u16(L.pcY) + [-1, -1, 0, 1, 1, 1, 0, -1][f], p = dq0Portal(m, h[L.pcSn], x, y);
          if (p) { p.b[p.state] |= 0x20; m.secret = { x, y, sn: h[L.pcSn] }; }
          ram[ad('asrch') + k] = 1;
        });
        dq0Scene(m, [{ g: 2, line: 'wait 2 hours', n: 1, call: others },   // (The other miners let be: this one's the scene)
          { g: 3, line: 'wait 30 minutes', n: 1, call: (h, L, K, at, named, sc) => {   // (Game 3's dwarf, come through, its blows rigged to miss
            if (m.door && m.door !== m.g2) sc.rig([{ kind: 'ATTACK', actor: m.door.k, faces: [99, 2] }]);   //   (its d100 99, the character's 2), dice2:
          } }]);                                                                                                //   the character alive for the look
        dq0DoorScene(m, 'wait', 'dwarf miner', (h, o, L, K) => {
          const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'), ad = dq0Ad(lbl), ram = dq0LaterRam(m);
          const k = (o - L.actor) / L.actorSize, f = h[L.pcFace];
          ram[ad('atry') + k] = ((f >> 1) + 2 & 3) | 3 << 2;   // (Its tries at the portcullis given up already: dq0tunnel's)
        });
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], A = dq0Acts(), { K } = m.dq0.layout(), s = dq0Prose(out);
        const C = require('../../../sim/lib/dq0meaning.js').constants().names;
        const PICK = [2, 4, 2, 6, 4], rate = (g, k) => g === 2 ? 2 * k : g === 1 ? k : g === -1 ? k >> 1 : 0;
        const digs = list => list.filter(q => q.kind === K.RS_TEST && q.a === A.dig.p);
        // (The character's: dig north, its query and its spells)
        const dg = T.of('dig north'), mine = digs(dg.replies).filter(q => q.actor === 0);
        if (!mine.some(q => q.steps === 127)) f.push('the character\'s dig not asked as it began (RS_DIG_QUERY): ' + JSON.stringify(mine.map(q => q.steps)));
        const ms = mine.filter(q => q.steps === 0);
        if (!ms.length) f.push('the character dug no spell: ' + dq0Evs(dg));
        for (const q of ms) if (q.w1 !== rate(q.grade, PICK[q.b > 4 ? 1 : q.b])) f.push('the character\'s spell\'s rate not the pick\'s by its grade: ' + JSON.stringify([q.b, q.grade, q.w1]));
        const spells = dq0Ev(dg, 'E_DIG').filter(e => /^D_(GOOD|POOR|SLIP|ROOF|THROUGH|FOUND)$/.test(e.how));
        for (let i = 1; i < spells.length; i++) if (spells[i].t - spells[i - 1].t !== A.dig.t) f.push('the character\'s spell not the row\'s ten minutes: ' + JSON.stringify(spells.map(e => [e.how, e.t])));
        const nz = dq0Ev(dg, 'E_NOISE');
        // (Begun heard, the digbegin row's; each spell's end the dig row's, the way through the dug row's: the dwarf's own,
        //   every actor's (the dig deed, one10's: the character's begin unheard and its way through the dig row's before)
        const thru = spells.some(e => e.how === 'D_THROUGH'), wantNz = [A.digbegin.loud, ...ms.map((q, i) => thru && i === ms.length - 1 ? A.dug.loud : A.dig.loud)];
        if (JSON.stringify(nz.map(e => e.loud)) !== JSON.stringify(wantNz)) f.push('the character\'s dig\'s noise not the rows\', its begin and one a spell: ' + JSON.stringify(nz.map(e => [e.loud, e.what])) + ' ' + JSON.stringify(wantNz));
        const pk = s0 => s0 ? dq0Carried(s0).find(i => i.name === 'pick') : null, p0 = pk(dg.at), p1 = pk(dg.after);
        if (ms.some(q => q.w2) && !(p0 && p1 && p1.wear > p0.wear)) f.push('the character\'s pick not worn by its spells: ' + JSON.stringify([p0 && p0.wear, p1 && p1.wear]));
        // (The dwarf's: dq0tunnel's scene)
        const D2 = m.g2;
        if (!D2) return [...f, 'the dwarf\'s scenes not set: ' + JSON.stringify(m.doorWhy)];
        const by = D2.k + 1, g2 = T.filter(t => t.game === T.of('wait 2 hours').game);
        const theirs = digs(g2.flatMap(t => t.replies)).filter(q => q.actor === by), ts = theirs.filter(q => q.steps === 0);
        if (!theirs.some(q => q.steps === 127)) f.push('the dwarf\'s dig not asked as it began (RS_DIG_QUERY, its actor): ' + JSON.stringify(theirs.map(q => q.steps)));
        if (!ts.length) f.push('the dwarf dug no spell by the referee\'s test');
        for (const q of ts) if (q.w1 !== rate(q.grade, PICK[q.b > 4 ? 1 : q.b])) f.push('the dwarf\'s spell\'s rate not the pick\'s by its grade: ' + JSON.stringify([q.b, q.grade, q.w1]));
        const de = g2.flatMap(t => t.dens).filter(e => e.who === by && e.den && e.kind === 'E_DIG' && e.out !== 'D_FOUND');   // (Begun, its spells, the roof, through)
        if (!de.length || de[0].out !== 'D_BEGUN') f.push('the dwarf\'s dig not begun (E_DIG:den D_BEGUN): ' + JSON.stringify(de.map(e => [e.out, e.t])));
        for (let i = 1; i < de.length; i++) if (de[i].t - de[i - 1].t < A.dig.t) f.push('the dwarf\'s spell sooner than the row\'s ten minutes: ' + JSON.stringify(de.map(e => [e.out, e.t])));
        if (de.filter(e => e.out !== 'D_THROUGH').some(e => e.b !== A.dig.loud)) f.push('the dwarf\'s spells\' noise not the row\'s: ' + JSON.stringify(de.map(e => [e.out, e.b])));
        if (!de.some(e => e.out === 'D_THROUGH')) f.push('the dwarf never through (E_DIG:den D_THROUGH)');
        // (The dwarf's pick as its dig ends, at the wait after its tunnel opens, not at the quit: by then the fight that
        // follows may have taken it out of the actors, the character knocked senseless (room7, 2026-11-23: climb1's minds
        // with dig1's scene))
        const fin = T.of('wait', T.of('wait 2 hours').k).at, all = fin ? fin.items.filter(i => i.name === 'pick' && i.did && fin.actors.some(a => a.k === D2.k && a.did === i.did)) : [];
        const st = T.of('wait 2 hours').at, was = st ? st.items.filter(i => all.some(j => j.n === i.n)) : [];
        if (ts.some(q => q.w2) && !(all.length && was.length && all[0].wear > was[0].wear)) f.push('the dwarf\'s own pick not worn by its spells: ' + JSON.stringify([was.map(i => i.wear), all.map(i => i.wear)]));
        // (Game 3's: a hidden door dug into, found)
        if (!m.door || m.door === D2 || !m.secret) f.push('the hidden door\'s scene not set: ' + JSON.stringify([m.doorWhy, m.secret]));
        else {
          const by3 = m.door.k + 1, w3 = T.of('wait 1 minute'), g3 = T.filter(t => t.k >= w3.k);
          const fd = g3.flatMap(t => t.dens).filter(e => e.den && e.kind === 'E_DIG' && e.who === by3 && e.out === 'D_FOUND');
          const t3 = digs(g3.flatMap(t => t.replies)).filter(q => q.actor === by3 && q.steps === 0);
          if (fd.length !== 1 || fd[0].w1 !== m.secret.x || fd[0].w2 !== m.secret.y) f.push('the dwarf\'s dig never found the hidden door, once, at the door (E_DIG:den D_FOUND): ' + JSON.stringify(fd.map(e => [e.w1, e.w2, e.t])) + ' ' + JSON.stringify(m.secret) + ' its tests ' + JSON.stringify(t3.map(q => [q.b, q.grade, q.w1])));
          else {
            if (fd[0].b !== A.digfound.loud) f.push('the find not as loud as the digfound row: ' + fd[0].b);
            const st = m.door.state(m.secret.x, m.secret.y);
            if (st < 0 || (st & 0x20)) f.push('the door still hidden after its find: ' + st);
            if (!/strikes a door behind the facing|a scraping in rock/.test(s.slice(s.lastIndexOf('> wait 1 minute')))) f.push('the find neither seen nor heard');
          }
        }
        this.notes = ['the character ' + JSON.stringify(ms.map(q => [q.b, q.grade, q.w1])), 'the dwarf ' + JSON.stringify(ts.map(q => [q.b, q.grade, q.w1]))];
        if (f.length) f.push(s.slice(s.indexOf('> dig north'), s.indexOf('> dig north') + 800));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0thingact', outfit: true, near: ['denizens', 'gear'], what: "Dingus Quest Zero's things handled, every actor's by the same rules and the same rows (ONE-PATH.md's 2.1 and 2.7: the one-path plan's stage 2, things and robbery, 2026-11-23; the act audit's C2, C6, G-9, G-10, G-11): at seed 1 (dq0denportal's wary bandits, dq0 -k dagger, cloak, chest; the chest set a square off, room beyond it) the character drops its kit's sack, puts the dagger in it (the act table's put row and its reach, a level, part 56's R_IN), takes it from the sack (the takeout row and the level), wears the cloak (the don row), and pushes the chest a square (the drag row: its time, its noise, the referee's P_FORCE by its weight); the same scene again, each game in its own folder, the things laid down, the character a step aside, a bandit put where it stood, made its own (its dagger and cloak, IW_DEN, held), the others sent away and the minds quiet: its intents posted as its mind would (I_PUT, I_FETCH, I_DON, I_DRAG: wthings.c's, wfetch.c's, wdrag.c's, the character's own code), each its time on its ready the character's, its noise the same row's (E_DEN DE_DRAGS, as loud as the character's E_NOISE), its test the same purpose at the same steps (its own sheet), its effect the character's (in the sack, out of it, worn, the chest a square on as its test went)",
      init: 't_rc', cycles: 3200e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'mkdir /ram/h', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'cp /ram/g/theme.txt /ram/h/theme.txt',
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k dagger,cloak,chest -S /ram/s.sc",
        'drop the chest', 'wait', 'drop the sack', 'hold the dagger', 'put the dagger in the sack', 'take the dagger from the sack', 'drop the dagger', 'hold the cloak', 'wear the cloak', 'push the chest', 'quit',
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -k dagger,cloak,chest -S /ram/s.sc",
        'drop the chest', 'wait', 'drop the sack', 'drop the dagger', 'drop the cloak', 'step south', 'wait', 'wait', 'wait', 'wait', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        const S = m.tact = { k: null, ready: [], items: {} };
        const u16 = (b, o) => b[o] | b[o + 1] << 8, w16 = (b, o, v) => { b[o] = v & 255; b[o + 1] = v >> 8 & 255; };
        const store = (L, fn) => { const per = Math.floor(0x2000 / L.itemSize); for (let i = 1; i < L.nitems; i++) { const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize; if (b && b[o + L.iKind] && fn(i, b, o) === false) return; } };
        const rd = (h, L) => { const o = L.actor + S.k * L.actorSize + L.aReady; return (h[o] | h[o + 1] << 8 | h[o + 2] << 16 | h[o + 3] << 24) >>> 0; };
        // (The chest set a square from the character, room beyond it both ways it'll be pushed: the character's way and a
        //   bandit's across it; the same square both games, the start's)
        const spot = (h, L, K) => {
          const px = u16(h, L.pcX), py = u16(h, L.pcY), sn = h[L.pcSn];
          const st = stratumRec(m, sn), tile = (x, y) => { const c = st && liveChunks(m, sn)[((x - st.x0) >> 5) + ',' + ((y - st.y0) >> 5)]; return c ? c[443 + ((y - st.y0) & 31) * 32 + ((x - st.x0) & 31)] & 15 : -1; };
          const ok = (x, y) => [1, 4].includes(tile(x, y)) && !(x === px && y === py);
          for (const [dx, dy] of [[-1, 0], [1, 0], [0, -1]]) {   // (Not south: the character steps that way in the second game, the bandit then where it stood, pushing the chest the same way)
            const cx = px + dx, cy = py + dy, perp = [0, 0];
            if (ok(cx, cy) && ok(cx + dx, cy + dy) && ok(px, py + 1)) {
              store(L, (i, b, o) => { if (b[o + L.iKind] === K.KI_CHEST && b[o + L.iWhere] === K.IW_SQUARE) { w16(b, o + L.iX, cx); w16(b, o + L.iY, cy); return false; } });
              S.chest = [cx, cy];
              S.perp = perp;
              S.p0 = [px, py];
              return;
            }
          }
        };
        // (The bandit beside the things laid down: its own dagger and cloak, the sack and chest lying; the minds quiet, its ready held)
        const scene = (h, L, K, at, named) => {
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
          if (k === undefined || !S.chest) return;
          dq0Alone(m, h, L, K, at, k);
          S.k = k;
          const sn = h[L.pcSn], x = S.p0[0], y = S.p0[1];   // (Where the character stood: it pushes the chest the same way, the character stepped aside)
          const o = at(k), R = dq0Rec(m), q = R.at(h[o + L.aDen]), did = u16(h, o + L.aDid);
          const far = 3000 + (h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16);
          for (let i = 0; i < 4; i++) h[o + L.aReady + i] = far >>> (8 * i) & 255;
          w16(h, o + L.aX, x); w16(h, o + L.aY, y); h[o + L.aSn] = sn; h[o + L.aState] = 1; h[o + L.aPos] = K.POS_STANDING; h[o + L.aDoing] = K.DO_WAIT;
          h[o + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_INDIFFERENT;
          R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8; R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8; R.mem[q + R.SN] = sn;
          store(L, (i, b, io) => {   // (A cloak of its own worn taken off: one of a kind worn at once, its don's the scene's)
            if (b[io + L.iKind] === K.KI_CLOAK && b[io + L.iWhere] === K.IW_DEN && (b[io + L.iOwner] | b[io + L.iHide] << 8) === did) b[io + L.iFlags] &= ~4;
          });
          store(L, (i, b, io) => {
            if (b[io + L.iWhere] !== K.IW_SQUARE || b[io + L.iSn] !== sn) return;
            const kd = b[io + L.iKind], ix = u16(b, io + L.iX), iy = u16(b, io + L.iY);
            if (kd === K.KI_CHEST) { if (ix === S.chest[0] && iy === S.chest[1]) S.items.chest = i; return; }
            if (ix !== S.p0[0] || iy !== S.p0[1]) return;   // (The things laid down where the character stood)
            if (kd === K.KI_DAGGER || kd === K.KI_CLOAK) {   // (Its own, held: IW_DEN at its lair's home, its number's)
              b[io + L.iWhere] = K.IW_DEN; b[io + L.iOwner] = did & 255; b[io + L.iHide] = did >> 8; b[io + L.iFlags] |= 2;
              S.items[kd === K.KI_DAGGER ? 'dagger' : 'cloak'] = i;
            }
            if (kd === K.KI_SACK) { S.items.sack = i; S.at = [u16(b, io + L.iX), u16(b, io + L.iY)]; }   // (At the character's feet, within its reach)
            if (kd === K.KI_CHEST) S.items.chest = i;
          });
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
        };
        const post = (what, f) => (h, L, K) => { if (S.k === null || !S.items.dagger) return; S.ready.push([what, rd(h, L)]); (o => dq0Intent(h, L, o.kind, S.k, o))(f(K)); };
        const mark = (h, L) => { if (S.k !== null) S.ready.push(['end', rd(h, L)]); };
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, call: spot }, { g: 2, line: 'wait', n: 1, call: spot }, { g: 2, line: 'wait', n: 2, call: scene },
          { g: 2, line: 'wait', n: 2, call: post('put', K => ({ kind: K.I_PUT, t: S.items.dagger, w1: S.items.sack, w2: 0 })) },
          { g: 2, line: 'wait', n: 3, call: post('takeout', K => ({ kind: K.I_FETCH, t: S.items.dagger, w1: S.at[0], w2: S.at[1] })) },
          { g: 2, line: 'wait', n: 4, call: post('don', K => ({ kind: K.I_DON, t: S.items.cloak })) },
          { g: 2, line: 'wait', n: 5, call: post('drag', K => ({ kind: K.I_DRAG, t: S.items.chest, w2: 0 })) },
          { g: 2, line: 'wait', n: 6, call: mark }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], A = dq0Acts(), { K } = m.dq0.layout(), S = m.tact;
        if (S.k === null || !S.items.dagger || !S.items.sack || !S.items.cloak || !S.items.chest || S.ready.length < 5) return ['the scene not set: ' + JSON.stringify(S)];
        const took = line => { const t = T.of(line); return t.at && t.after ? t.after.now - t.at.now : -1; };
        const R_IN = 20, r = Object.fromEntries(S.ready.map(([w, v], i) => [w, i + 1 < S.ready.length ? S.ready[i + 1][1] - v : 0]));
        // (Its time: the character's clock, the bandit's ready, by the same rows and the same reach)
        const want = { put: A.put.t + R_IN, takeout: A.takeout.t + R_IN, don: A.don.t, drag: A.drag.t };
        const mine = { put: took('put the dagger in the sack'), takeout: took('take the dagger from the sack'), don: took('wear the cloak'), drag: took('push the chest') };
        for (const w of Object.keys(want)) {
          if (mine[w] !== want[w]) f.push('the character\'s ' + w + ' not its row\'s time and its reach (' + want[w] + '): ' + mine[w]);
          if (r[w] !== want[w]) f.push('the bandit\'s ' + w + ' not the character\'s time (' + want[w] + '): ' + r[w]);
        }
        // (Its noise and its test: the drag row's for both)
        const pu = T.of('push the chest'), nz = dq0Ev(pu, 'E_NOISE', {});
        if (!nz.length || nz[0].loud !== A.drag.loud) f.push('the character\'s push not heard as the drag row says: ' + dq0Evs(pu) + ' ' + JSON.stringify(nz));
        const g2 = T.filter(t => t.game === 1), de = g2.flatMap(t => t.dens).filter(e => e.kind === 'E_DEN' && e.a === A.drag.de && e.who === S.k + 1);
        if (de.length !== 1 || (de[0].b & 15) !== A.drag.loud) f.push('the bandit\'s drag not told once as loud as the row (E_DEN DE_DRAGS): ' + JSON.stringify(de));
        const mt = pu.replies.filter(q => q.kind === K.RS_TEST && q.actor === 0 && q.a === A.drag.p), bt = g2.flatMap(t => t.replies).filter(q => q.kind === K.RS_TEST && q.actor === S.k + 1 && q.a === A.drag.p);
        if (mt.length !== 1 || bt.length !== 1 || mt[0].steps !== bt[0].steps) f.push('the drag\'s test not the same purpose at the same steps: ' + JSON.stringify([mt.map(q => q.steps), bt.map(q => q.steps)]));
        // (Its effect, the character's: in the sack, out of it, worn, the chest a square on as its test went)
        const last = T.filter(t => t.game === 1 && t.line === 'quit')[0], it = n => last && last.at && last.at.items.find(i => i.n === n);
        const d = it(S.items.dagger), c = it(S.items.cloak), ch = it(S.items.chest);
        if (!d || d.where !== 'IW_DEN') f.push('the dagger not the bandit\'s in hand again after its take: ' + JSON.stringify(d));
        if (!c || c.where !== 'IW_DEN' || !(c.flags & DQ0_I.WORN)) f.push('the cloak not worn by the bandit: ' + JSON.stringify(c));
        const moved = ch && S.chest && (ch.x !== S.chest[0] || ch.y !== S.chest[1]);
        if (bt.length && (bt[0].grade > 0) !== !!moved) f.push('the chest ' + (moved ? 'moved' : 'not moved') + ' though the bandit\'s test went ' + bt[0].grade);
        this.notes = ['times ' + JSON.stringify([mine, r]), 'drag steps ' + JSON.stringify([mt.map(q => [q.steps, q.grade]), bt.map(q => [q.steps, q.grade])])];
        return f;
      },
      sdcard: true
    },
    {
      // (The gift through the receiver's take rule, every giver's: one-path.md 4.2's step 4, one8's)
      name: 'dq0giveact', outfit: true, near: ['denizens', 'gear'], what: "Dingus Quest Zero's gift and handing over, every giver's through the receiver's one take rule (one-path.md 4.2's step 4, one8's: wtake.c's takes; wthings.c's hand its copy before, the character's gift none): at seed 1 (dq0thingact's wary bandits, dq0 -k dagger,cloak,sack) a bandit put beside the character, friendly, its own things laid at its feet and its hands full (the character's cloak and sack, made its own, held): the character's gift of its dagger refused by the bandit's take rule (FT_HANDS: its hands full, no room on it), the dagger still the character's; its rations given, one eaten as it's taken (FT_ATE, T3), the rest refused as the dagger was, still the character's (laid at the bandit's feet before, its carry failed); a hand freed (the sack laid down), the dagger taken (FT_GOT), in its hand.  The same receiver in the same scene, a second bandit beside it handing it the dagger, its own (I_HAND, its mind's): refused, its hands full, the dagger still the giver's; a hand freed, taken into it; the give row's time on the giver's ready, none on a refusal (Ti1).  And worn places, a denizen's as the character's (one8's: part worn's worn_at, every actor's): nine rings of its own, each worn by its intent (I_DON), four on its left hand (a right-handed body's off hand), four on its right, the ninth refused (no room left), each place its record's",
      init: 't_rc', cycles: 3200e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'mkdir /ram/h', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'cp /ram/g/theme.txt /ram/h/theme.txt',
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k dagger,cloak,sack -S /ram/s.sc',
        'wait', 'inventory', 'give the dagger to the bandit', 'give the rations to the bandit', 'inventory', 'wait', 'give the dagger to the bandit', 'quit',
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -k dagger,cloak,sack,ring,ring,ring,ring,ring,ring,ring,ring,ring -S /ram/s.sc',
        ...Array(15).fill('wait'), 'quit', 'echo $status'] })) },
      start(m) {
        const S = m.give = { R: null, G: null, did: {}, items: {}, ready: [] };
        const u16 = (b, o) => b[o] | b[o + 1] << 8, w16 = (b, o, v) => { b[o] = v & 255; b[o + 1] = v >> 8 & 255; };
        const store = (L, fn) => { const per = Math.floor(0x2000 / L.itemSize); for (let i = 1; i < L.nitems; i++) { const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize; if (b && b[o + L.iKind]) fn(i, b, o); } };
        const rd = (h, L, k) => { const o = L.actor + k * L.actorSize + L.aReady; return (h[o] | h[o + 1] << 8 | h[o + 2] << 16 | h[o + 3] << 24) >>> 0; };
        const put = (h, L, K, at, k, x, y) => {      // (Actor k at x, y, standing, quiet, friendly, its mind's record too)
          const o = at(k), R = dq0Rec(m), q = R.at(h[o + L.aDen]), far = 9000 + (h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16);
          for (let i = 0; i < 4; i++) h[o + L.aReady + i] = far >>> (8 * i) & 255;
          w16(h, o + L.aX, x); w16(h, o + L.aY, y); h[o + L.aSn] = h[L.pcSn]; h[o + L.aState] = 1; h[o + L.aPos] = K.POS_STANDING; h[o + L.aDoing] = K.DO_WAIT;
          h[o + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_FRIENDLY;
          R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8; R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8; R.mem[q + R.SN] = h[L.pcSn];
        };
        const ofPc = (L, K, b, o) => { for (let n = 0; n < 6 && b[o + L.iWhere] === K.IW_ITEM; n++) { const u = u16(b, o + L.iX), per = Math.floor(0x2000 / L.itemSize); b = m.dq0.bank(L.item0 + Math.floor(u / per)); o = (u % per) * L.itemSize; } return b[o + L.iWhere] === K.IW_ACTOR && !u16(b, o + L.iX); };
        const lay = (b, o, L, K, sn, x, y) => { b[o + L.iWhere] = K.IW_SQUARE; b[o + L.iSn] = sn; w16(b, o + L.iX, x); w16(b, o + L.iY, y); b[o + L.iOwner] = b[o + L.iHide] = 0; b[o + L.iFlags] &= ~6; };
        // (The receiver beside the character, the giver beside it (game 2's): the receiver's own things at its feet, its hands
        //   the character's cloak and sack made its own; the dagger the character's (game 1's), the giver's in its hand (game 2's))
        const scene = gi => (h, L, K, at, named) => {
          const bs = [...Array(L.nactors).keys()].filter(j => h[at(j) + L.aState] && named(j) === 'bandit');
          if (bs.length < 2) return;
          const px = u16(h, L.pcX), py = u16(h, L.pcY), sn = h[L.pcSn], st = stratumRec(m, sn);
          const fl = (x, y) => { const c = st && liveChunks(m, sn)[((x - st.x0) >> 5) + ',' + ((y - st.y0) >> 5)]; return c && [1, 4].includes(c[443 + ((y - st.y0) & 31) * 32 + ((x - st.x0) & 31)] & 15); };
          const ways = [[1, 0], [-1, 0], [0, 1], [0, -1]];
          const r = ways.find(([dx, dy]) => fl(px + dx, py + dy) && ways.some(([ex, ey]) => fl(px + dx + ex, py + dy + ey) && (dx + ex || dy + ey)));
          if (!r) return;
          const rx = px + r[0], ry = py + r[1], g = ways.map(([ex, ey]) => [rx + ex, ry + ey]).find(([x, y]) => fl(x, y) && !(x === px && y === py));
          S.R = bs[0]; S.G = bs[1]; S.items = {};
          dq0Alone(m, h, L, K, at, gi ? [S.R, S.G] : [S.R]);
          put(h, L, K, at, S.R, rx, ry);
          if (gi) put(h, L, K, at, S.G, g[0], g[1]);
          S.did = { R: u16(h, at(S.R) + L.aDid), G: u16(h, at(S.G) + L.aDid) };
          store(L, (i, b, o) => { if (b[o + L.iWhere] === K.IW_DEN && (b[o + L.iOwner] | b[o + L.iHide] << 8) === S.did.R) lay(b, o, L, K, sn, rx, ry); });
          store(L, (i, b, o) => {
            const kd = b[o + L.iKind], name = kd === K.KI_CLOAK ? 'cloak' : kd === K.KI_SACK ? 'sack' : kd === K.KI_DAGGER ? 'dagger' : null;
            if (!name || S.items[name] || !ofPc(L, K, b, o)) return;   // (The character's own, however deep)
            S.items[name] = i;
            const to = name === 'dagger' ? (gi ? S.did.G : 0) : S.did.R;
            if (to) { b[o + L.iWhere] = K.IW_DEN; b[o + L.iOwner] = to & 255; b[o + L.iHide] = to >> 8; b[o + L.iFlags] = (b[o + L.iFlags] | 2) & ~4; b[o + L.iSn] = sn; w16(b, o + L.iX, rx); w16(b, o + L.iY, ry); }
          });
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
        };
        const free = (h, L, K) => store(L, (i, b, o) => { if (i === S.items.sack) lay(b, o, L, K, h[L.pcSn], u16(h, L.pcX), u16(h, L.pcY)); });   // (A hand freed: the sack laid down)
        const hand = what => (h, L, K) => { if (S.G === null) return; S.ready.push([what, rd(h, L, S.G)]); dq0Intent(h, L, K.I_HAND, S.G, { t: S.items.dagger, w1: S.R + 1 }); };
        const PERS = [{ kind: 'TEST', a: 'P_PERSUADE', grade: 'pass' }];
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, call: scene(0) }, { g: 1, line: 'give the dagger to the bandit', n: 1, rig: PERS }, { g: 1, line: 'give the rations to the bandit', n: 1, rig: PERS },
          { g: 1, line: 'wait', n: 2, call: free }, { g: 1, line: 'give the dagger to the bandit', n: 2, rig: PERS },
          { g: 2, line: 'wait', n: 1, call: scene(1) }, { g: 2, line: 'wait', n: 2, call: hand('full') },
          { g: 2, line: 'wait', n: 3, call: (h, L, K) => { S.ready.push(['mid', rd(h, L, S.G)]); free(h, L, K); } }, { g: 2, line: 'wait', n: 4, call: hand('free') },
          { g: 2, line: 'wait', n: 5, call: (h, L) => S.ready.push(['end', rd(h, L, S.G)]) },
          { g: 2, line: 'wait', n: 6, call: (h, L, K) => {   // (Worn places, a denizen's as the character's: nine rings of the giver's own, carried,
            S.rings = [];                                  //   each worn by its intent, I_DON: four a hand, its off hand's first, then the other's, the ninth refused)
            store(L, (i, b, o) => { if (b[o + L.iKind] === K.KI_RING && b[o + L.iWhere] === K.IW_DEN && (b[o + L.iOwner] | b[o + L.iHide] << 8) === S.did.G) lay(b, o, L, K, h[L.pcSn], u16(h, L.pcX), u16(h, L.pcY)); });   // (Its own rings laid down: the kit's alone worn)
            store(L, (i, b, o) => { if (b[o + L.iKind] === K.KI_RING && S.rings.length < 9 && ofPc(L, K, b, o)) { S.rings.push(i); b[o + L.iWhere] = K.IW_DEN; b[o + L.iOwner] = S.did.G & 255; b[o + L.iHide] = S.did.G >> 8; b[o + L.iFlags] &= ~6; b[o + L.iSize] = 0; } });
            dq0Intent(h, L, K.I_DON, S.G, { t: S.rings[0] });
          } }].concat([1, 2, 3, 4, 5, 6, 7, 8].map(j => ({ g: 2, line: 'wait', n: 6 + j, call: (h, L, K) => { if (S.rings && S.rings[j]) dq0Intent(h, L, K.I_DON, S.G, { t: S.rings[j] }); } })),
          [{ g: 2, line: 'wait', n: 15, call: (h, L, K) => {   // (A handing to the character, its hands full and no room (one9's): its pack laid down,
            let th = 0;                                    //   its torch in one hand and the sack in the other; the receiver's dagger handed it, I_GIVE)
            store(L, (i, b, o) => { if (b[o + L.iKind] === K.KI_BACKPACK && ofPc(L, K, b, o)) lay(b, o, L, K, h[L.pcSn], u16(h, L.pcX), u16(h, L.pcY)); });
            store(L, (i, b, o) => { if (b[o + L.iWhere] === K.IW_ACTOR && !u16(b, o + L.iX) && (b[o + L.iFlags] & 2)) th = b[o + L.iSn] & 3 || 2; });
            store(L, (i, b, o) => { if (i === S.items.sack) { b[o + L.iWhere] = K.IW_ACTOR; w16(b, o + L.iX, 0); b[o + L.iSn] = th === 1 ? 2 : 1; b[o + L.iFlags] = (b[o + L.iFlags] & ~4) | 2; b[o + L.iOwner] = b[o + L.iHide] = 0; } });
            dq0Intent(h, L, K.I_GIVE, S.R, { t: S.items.dagger });
          } }]));
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], S = m.give, A = dq0Acts();
        if (S.R === null || !S.items.dagger || S.ready.length < 4) return ['the scene not set: ' + JSON.stringify(S)];
        const of = (gm, line, n) => T.filter(t => t.game === gm && t.line === line)[n - 1];
        const ft = t => t ? t.events.filter(e => e.kind === 'E_TASK' && e.te === 'TE_FETCHED').map(e => e.ft) : [];
        const holder = (t, n) => { const i = t && t.after && t.after.items.find(x => x.n === n); return !i ? 'gone' : i.where === 'IW_DEN' ? (i.did === S.did.R ? 'R' : i.did === S.did.G ? 'G' : 'den') + (i.flags & 2 ? ':held' : '') : dq0Carried(t.after).some(x => x.n === n) ? 'pc' : i.where; };
        const rations = t => dq0Carried(t && t.after).filter(i => i.name === 'rations').reduce((n, i) => n + i.qty, 0);
        // (The character's: refused, the bandit's hands full; the food one eaten, the rest refused; a hand free, taken)
        const i0 = of(0, 'inventory', 1), a = of(0, 'give the dagger to the bandit', 1), b = of(0, 'give the rations to the bandit', 1), c = of(0, 'give the dagger to the bandit', 2);
        if (!ft(a).includes('FT_HANDS') || holder(a, S.items.dagger) !== 'pc') f.push('the character\'s gift to full hands not refused by the take rule: ' + JSON.stringify([ft(a), holder(a, S.items.dagger)]));
        if (!ft(b).includes('FT_ATE')) f.push('the rations not eaten as given: ' + JSON.stringify(ft(b)));
        if (rations(i0) < 2 || rations(b) !== rations(i0) - 1) f.push('the rations\' rest not the character\'s (one eaten, the rest refused by the take rule): ' + rations(i0) + ' then ' + rations(b));
        if (!ft(c).includes('FT_GOT') || holder(c, S.items.dagger) !== 'R:held') f.push('the character\'s gift to a free hand not taken into it: ' + JSON.stringify([ft(c), holder(c, S.items.dagger)]));
        // (The giver's, the same receiver and the same rule: refused, then taken; the give row's time, none refused)
        const r = Object.fromEntries(S.ready.map(([w, v], i) => [w, i + 1 < S.ready.length ? S.ready[i + 1][1] - v : 0]));
        const d = of(1, 'wait', 2), e = of(1, 'wait', 4);
        if (holder(d, S.items.dagger) !== 'G:held') f.push('the bandit\'s handing to full hands not refused by the take rule: ' + holder(d, S.items.dagger));
        if (holder(e, S.items.dagger) !== 'R:held') f.push('the bandit\'s handing to a free hand not taken into it: ' + holder(e, S.items.dagger));
        if (r.full !== 0 || r.free !== A.give.t) f.push('the bandit\'s handing not the give row\'s time (' + A.give.t + '), none refused: ' + JSON.stringify(r));
        // (Worn places, the giver's: its rings by the character's rule, four on its left hand (its off hand's, a right-handed
        //   body's), four on its right, the ninth refused (no room left), each place its record's (WP_AT | PB_HAND, WP_RIGHT))
        const fin = of(1, 'quit', 1), rg = (S.rings || []).map(n => fin && fin.at && fin.at.items.find(x => x.n === n)).filter(Boolean);
        const at = rg.map(x => x.flags & 4 && x.did === S.did.G ? (x.size & 0x9F) : -1), left = at.filter(v => v === 0x17).length, right = at.filter(v => v === 0x97).length;
        // (A handing to the character, its hands full and no room: refused alike, the dagger still the giver's (I_GIVE's set at
        //   the character's feet before, one9's: every handing by the receiver's take rule)
        const g15 = of(1, 'wait', 15);
        if (!ft(g15).includes('FT_FULL') || holder(g15, S.items.dagger) !== 'R:held') f.push('the bandit\'s handing to the character\'s full hands not refused, the giver\'s still: ' + JSON.stringify([ft(g15), holder(g15, S.items.dagger)]));
        if (rg.length !== 9 || left !== 4 || right !== 4 || at.filter(v => v === -1).length !== 1) f.push('the bandit\'s rings not worn by the character\'s places and room (four a hand, its off hand first, the ninth refused): ' + JSON.stringify(at));
        this.notes = ['fetched ' + JSON.stringify([ft(a), ft(b), ft(c)]), 'times ' + JSON.stringify(r), 'rations ' + rations(i0) + ' ' + rations(b), 'rings ' + JSON.stringify(at)];
        return f;
      },
      sdcard: true
    },
    {
      // (The step and its hazards, every actor's: the one-path plan's stage 2, 2026-11-23, ONE-PATH.md's 2.1 and 2.7)
      name: 'dq0steptrap', outfit: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's trap underfoot, every actor's by the same code (ONE-PATH.md's 2.1 and 2.7: the one-path plan's stage 2, the step and its hazards, 2026-11-23; the act audit's G1 and G3): at seed 1 (wary giant rats) a covered pit, hidden at 20 and 6 feet deep, poked into the square ahead of the character (its chunk's trap records); the character steps onto it: the referee's P_NOTICE_SIGHT (a passing glance's, b 1) at its hiding's steps, then, not noticed, the pit given way (TRAP_STATE sprung) and the character's fall into it (RS_HARM HC_FALL, the floor, a clear fall, its depth); and the same scene with giant rats (hostile, no bow), one put two squares ahead, the pit between: coming on, the same test asked of it (its actor's, by its sheet), and, not noticed, the same pit given way and the same harm asked of it (RS_HARM at its actor: its sheet's wound, a blow's), told if seen ('The giant rat falls into a pit!'): the pit beside the character, its square in sight through the change of its kind (hold round 4's, the coordinator's Q4: a square in sight stays in sight through a change of its kind), the fall told seen, and the rat fighting from the pit named in its blows (the world's marks, EF_A_SEEN and EF_D_SEEN) for as long as the senses' list has it; in the pit, it climbs out a round at a time when it would leave it (the referee's P_CLIMB, its actor's), unless it fights from it, or lies senseless or dead",
      init: 't_rc', cycles: 9000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'mkdir /ram/h', 'echo hour 128 >> /ram/s.sc', 'echo sky 0 >> /ram/s.sc',
        "echo 'faction | Gnawers | rat | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'cp /ram/g/theme.txt /ram/h/theme.txt',
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc', 'wait', 'step forward', 'wait', 'quit',
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -S /ram/s.sc', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait 1 minute', 'quit', 'echo $status'] })) },
      start(m) {
        const S = m.step = { trap: {}, foe: undefined };
        const HEAD_X = [0, 1, 1, 1, 0, -1, -1, -1], HEAD_Y = [-1, -1, 0, 1, 1, 1, 0, -1];
        const [TILE, NTRAPS, TRAP, TSIZE] = require('../../../sim/lib/hubown.js').evaluate(['offsetof (struct chunk, tile)', 'offsetof (struct chunk, ntraps)',
          'offsetof (struct chunk, trap)', 'sizeof (struct trap)']);
        // (A covered pit, hidden at 20, 6 feet deep, on the square beside the character: its chunk's trap records, game g's;
        // the way it faces (game 1's, stepped onto), else the first of the four ways with floor two squares on (game 2's:
        // the rat's straight way to it through the pit)
        const pit = g => (h, L) => {
          const w = m.dq0.bank(WORLD_BANK_N), sn = h[L.pcSn], st = stratumRec(m, sn), px = h[L.pcX] | h[L.pcX + 1] << 8, py = h[L.pcY] | h[L.pcY + 1] << 8;
          const cell = (x, y) => {
            const ox = x - st.x0, oy = y - st.y0;
            for (let c = 0; c < 24; c++) {
              const sl = CSLOT_AT + c * 8, b = m.dq0.bank(5 + Math.floor(c / 3)), o = (c % 3) * 0xAA0;
              if (w[sl] && b && w[sl + 1] === sn && (w[sl + 2] | w[sl + 3] << 8) === ox >> 5 && (w[sl + 4] | w[sl + 5] << 8) === oy >> 5) return { b, o, lx: ox & 31, ly: oy & 31 };
            }
            return null;
          };
          const floor = (x, y) => { const q = cell(x, y); return q && (q.b[q.o + TILE + q.ly * 32 + q.lx] & 15) === T_FLOOR; };
          const d = g === 1 ? h[L.pcFace] & 7 : [0, 2, 4, 6].find(e => floor(px + HEAD_X[e], py + HEAD_Y[e]) && floor(px + 2 * HEAD_X[e], py + 2 * HEAD_Y[e]));
          if (d === undefined) return;
          const x = px + HEAD_X[d], y = py + HEAD_Y[d], q = cell(x, y);
          if (!q || !floor(x, y) || q.b[q.o + NTRAPS] >= 6) return;
          const r = q.o + TRAP + q.b[q.o + NTRAPS]++ * TSIZE;
          [q.lx, q.ly, 1, 0, 0x20, 20, 6].forEach((v, i) => { q.b[r + i] = v; });   // (TK_COVERED, TT_PLATE, TS_HIDDEN, its hiding, its feet)
          S.trap[g] = { x, y, sn, face: d };
        };
        // (Game 2's: a hostile giant rat two squares ahead of the character, the pit between: dq0oilpool's scene, a beast with no bow)
        const ahead = (h, L, K, at, named) => {
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j)), T2 = S.trap[2];
          if (k === undefined || !T2) return;
          dq0Alone(m, h, L, K, at, k);
          const x = T2.x + HEAD_X[T2.face], y = T2.y + HEAD_Y[T2.face];
          const R = dq0Rec(m), o = R.at(h[at(k) + L.aDen]), w16 = (a, v) => { h[a] = v & 255; h[a + 1] = v >> 8 & 255; }, r16 = (q, v) => { R.mem[o + q] = v & 255; R.mem[o + q + 1] = v >> 8 & 255; };
          w16(at(k) + L.aX, x); w16(at(k) + L.aY, y); h[at(k) + L.aSn] = h[L.pcSn]; h[at(k) + L.aPos] = K.POS_STANDING;
          r16(R.X, x); r16(R.Y, y); R.mem[o + R.SN] = h[L.pcSn];
          h[at(k) + L.aAttitude] = R.mem[o + R.ATTITUDE] = K.AT_HOSTILE;
          h[at(k) + L.aDoing] = 0;
          const px = h[L.pcX] | h[L.pcX + 1] << 8, py = h[L.pcY] | h[L.pcY + 1] << 8;   // (Drawn on to the character's square,
          const ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1')), ram = dq0LaterRam(m);   //   dq0DoorScene's: the pit on its way)
          ram[ad('drawn') + k] = 8;
          ram[ad('lsx') + 2 * k] = px & 255; ram[ad('lsx') + 2 * k + 1] = px >> 8;
          ram[ad('lsy') + 2 * k] = py & 255; ram[ad('lsy') + 2 * k + 1] = py >> 8;
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
          S.foe = k;
        };
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, call: pit(1) }, { g: 2, line: 'wait', n: 1, call: pit(2) }, { g: 2, line: 'wait', n: 2, call: ahead }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], S = m.step, s = dq0Prose(out);
        if (!S.trap[1] || !S.trap[2] || S.foe === undefined) return ['the scenes not set: ' + JSON.stringify(S)];
        const games = [], g = [];
        for (const t of T) { if (/^dq0 /.test(t.line)) games.push(g.splice(0)); g.push(t); }
        games.push(g.splice(0)); games.shift();
        if (games.length !== 2) return ['the two games not played: ' + games.length];
        const who = [0, S.foe + 1], name = ['the character', 'the rat'];
        const asks = (gm, w, rs, pred) => gm.flatMap(t => t.replies).filter(r => r.rs === rs && r.actor === w && pred(r.ask));
        const changes = gm => gm.flatMap(t => [t.at, t.after].filter(Boolean).flatMap(x => x.changes || []));
        const seen = [];
        for (let i = 0; i < 2; i++) {
          const gm = games[i], tr = S.trap[i + 1];
          const n = asks(gm, who[i], 'RS_TEST', q => q.purpose === 'P_NOTICE_SIGHT' && q.how === 1);
          const h = asks(gm, who[i], 'RS_HARM', q => q.cause === 'HC_FALL');
          seen.push({ notice: n.map(r => [r.ask.steps, r.grade]), harm: h.map(r => [r.ask.ground, r.ask.how, r.ask.feet, r.reply.band, r.reply.out]) });
          if (!n.length) { f.push(name[i] + ' asked no P_NOTICE_SIGHT (a passing glance\'s) stepping onto the hidden pit'); continue; }
          if (n[0].ask.steps !== -20) f.push(name[i] + '\'s notice test not at the trap\'s hiding (-20): ' + n[0].ask.steps);
          if (n[0].grade > 0) {
            if (h.length) f.push(name[i] + ' noticed the pit, but fell into it');
            continue;
          }
          if (h.length !== 1) { f.push(name[i] + ' not harmed once by the pit given way: ' + h.length); continue; }
          if (h[0].ask.ground !== 'GR_FLOOR' || h[0].ask.how !== 1 || h[0].ask.feet !== 6) f.push(name[i] + '\'s fall not the pit\'s (the floor, a clear fall, 6 feet): ' + JSON.stringify(h[0].ask));
          if (!changes(gm).some(c => c.what === 'TRAP_STATE' && c.x === tr.x && c.y === tr.y && (c.tile & 1))) f.push(name[i] + '\'s pit not kept sprung (TRAP_STATE)');
        }
        // (The two the same: the test's purpose, its how and its steps; the harm's cause, ground, how and feet)
        if (seen[0].notice.length && seen[1].notice.length && seen[0].notice[0][0] !== seen[1].notice[0][0]) f.push('the two notice tests not at the same steps: ' + JSON.stringify(seen));
        if (seen[0].harm.length && seen[1].harm.length && JSON.stringify(seen[0].harm[0].slice(0, 3)) !== JSON.stringify(seen[1].harm[0].slice(0, 3))) f.push('the two falls not the same harm: ' + JSON.stringify(seen));
        // (The rat in its pit: told if seen; climbing out a round at a time, unless it lies senseless or dead)
        this.notes = [JSON.stringify(seen)];
        const fell = seen[1].harm.length === 1, h1 = fell && seen[1].harm[0];
        const fought = games[1].flatMap(t => t.dens).some(e => e.kind === 'E_FIGHT' && (e.who === who[1] || e.def === who[1]) && !/HURT|252/.test(String(e.out)));
        const climbs = asks(games[1], who[1], 'RS_TEST', q => q.purpose === 'P_CLIMB');
        this.notes.push('the rat\'s climb rounds: ' + climbs.map(r => r.grade).join(' ') + (fought ? ' (it fought from the pit)' : ''));
        if (fell && !h1[4] && h1[3] < 4 && !fought && !climbs.length) f.push('the rat in the pit, not fighting, not climbing out (P_CLIMB, its actor\'s)');
        if (fell) pitSeen(f, games[1], S.foe, S.trap[2], s.slice(s.lastIndexOf('dq0 -p t -s 1')));   // (Told seen, named in its blows: hold round 4's)
        return f;
      },
      sdcard: true
    },
    {
      // (The step and its hazards' second round, the user's answers of 2026-11-23: each faction knows its own traps, a winged body over them)
      name: 'dq0trapknow', near: ['denizens', 'map'], what: "Dingus Quest Zero's traps known by faction, and a winged body over a floor's traps (the user's, 2026-11-23: \"each faction knows its own traps: its own walked round from the start; another's known only once found\"; \"a winged body passes over floor traps, pits and spilt oil\"): at seed 1 (a theme's Brigands, bandits; then its Bats) a covered pit, hidden at 20 and 6 feet deep, poked into the square beside the character with floor beyond it, as dq0steptrap's; a hostile bandit put two squares off, the pit between, drawn on to the character (dq0 -K: the denizens' kit none, so it comes on, no bow).  The pit its faction's own (its knowers' bit, struct trap's know: dq0d's wet_ok, ktrap.s): its ways go round it, no notice test asked of it at the pit, never on it, the pit left set.  Another's (know 0): the bandit coming on asked the passing glance's notice test at the pit's hiding (P_NOTICE_SIGHT, b 1, -20: its actor's), and, noticed, the pit its faction's to know from then on (TRAP_STATE, its bit in the knowers, still hidden from the character), else fallen into: told seen, the pit beside the character in its sight through the change of its kind, and named in its blows from the pit for as long as the senses' list has it (hold round 4's, as dq0steptrap's).  A bat (its body winged) drawn on across the same pit (know 0): no test, no fall, the pit left set.  And a lair of folk placed, the minds' I_KIT KT_TRAPS (its faction, its home square) sent the world (wstep.c's own_traps: the traps underfoot in its chunk its faction's)",
      init: 't_rc', cycles: 9000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'mkdir /ram/h', 'mkdir /ram/j', 'echo hour 128 >> /ram/s.sc', 'echo sky 0 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'cp /ram/g/theme.txt /ram/h/theme.txt',
        "echo 'faction | Bats | bat | 0-0 | 30 | - | 0 | w | -' > /ram/j/theme.txt",
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait 1 minute', 'quit',
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -S /ram/s.sc', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait 1 minute', 'quit',
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/j -S /ram/s.sc', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait 1 minute', 'quit', 'echo $status'] })) },
      start(m) {
        const S = m.tknow = { trap: {}, foe: {}, kb: {} };
        const HEAD_X = [0, 1, 1, 1, 0, -1, -1, -1], HEAD_Y = [-1, -1, 0, 1, 1, 1, 0, -1];
        const [TILE, NTRAPS, TRAP, TSIZE, KNOW] = require('../../../sim/lib/hubown.js').evaluate(['offsetof (struct chunk, tile)', 'offsetof (struct chunk, ntraps)',
          'offsetof (struct chunk, trap)', 'sizeof (struct trap)', 'offsetof (struct trap, know)']);
        // (The pit beside the character, the first of the four ways with floor two squares on: dq0steptrap's game 2)
        const pit = g => (h, L) => {
          const w = m.dq0.bank(WORLD_BANK_N), sn = h[L.pcSn], st = stratumRec(m, sn), px = h[L.pcX] | h[L.pcX + 1] << 8, py = h[L.pcY] | h[L.pcY + 1] << 8;
          const cell = (x, y) => {
            const ox = x - st.x0, oy = y - st.y0;
            for (let c = 0; c < 24; c++) {
              const sl = CSLOT_AT + c * 8, b = m.dq0.bank(5 + Math.floor(c / 3)), o = (c % 3) * 0xAA0;
              if (w[sl] && b && w[sl + 1] === sn && (w[sl + 2] | w[sl + 3] << 8) === ox >> 5 && (w[sl + 4] | w[sl + 5] << 8) === oy >> 5) return { b, bi: 5 + Math.floor(c / 3), o, lx: ox & 31, ly: oy & 31 };
            }
            return null;
          };
          const floor = (x, y) => { const q = cell(x, y); return q && (q.b[q.o + TILE + q.ly * 32 + q.lx] & 15) === T_FLOOR; };
          const d = [0, 2, 4, 6].find(e => floor(px + HEAD_X[e], py + HEAD_Y[e]) && floor(px + 2 * HEAD_X[e], py + 2 * HEAD_Y[e]));
          if (d === undefined) return;
          const x = px + HEAD_X[d], y = py + HEAD_Y[d], q = cell(x, y);
          if (!q || q.b[q.o + NTRAPS] >= 6) return;
          const r = q.o + TRAP + q.b[q.o + NTRAPS]++ * TSIZE;
          [q.lx, q.ly, 1, 0, 0x20, 20, 6].forEach((v, i) => { q.b[r + i] = v; });   // (TK_COVERED, TT_PLATE, TS_HIDDEN, its hiding, its feet)
          q.b[r + KNOW] = 0;
          S.trap[g] = { x, y, sn, face: d, bi: q.bi, r };   // (Its bank's number: the scene's copies are its own)
        };
        // (One of the theme's put two squares off, the pit between, hostile, drawn on to the character: dq0steptrap's;
        // game 1's pit its faction's own, its bit in the pit's knowers)
        const ahead = g => (h, L, K, at, named) => {
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j)), T2 = S.trap[g];
          if (k === undefined || !T2) return;
          dq0Alone(m, h, L, K, at, k);
          S.kb[g] = 1 << (h[at(k) + L.aFaction] & 7);
          if (g === 1) m.dq0.bank(T2.bi)[T2.r + KNOW] = S.kb[g];   // (This scene's copy of the pit's bank)
          const x = T2.x + HEAD_X[T2.face], y = T2.y + HEAD_Y[T2.face];
          const R = dq0Rec(m), o = R.at(h[at(k) + L.aDen]), w16 = (a, v) => { h[a] = v & 255; h[a + 1] = v >> 8 & 255; }, r16 = (q, v) => { R.mem[o + q] = v & 255; R.mem[o + q + 1] = v >> 8 & 255; };
          w16(at(k) + L.aX, x); w16(at(k) + L.aY, y); h[at(k) + L.aSn] = h[L.pcSn]; h[at(k) + L.aPos] = K.POS_STANDING;
          r16(R.X, x); r16(R.Y, y); R.mem[o + R.SN] = h[L.pcSn];
          h[at(k) + L.aAttitude] = R.mem[o + R.ATTITUDE] = K.AT_HOSTILE;
          h[at(k) + L.aDoing] = 0;
          const px = h[L.pcX] | h[L.pcX + 1] << 8, py = h[L.pcY] | h[L.pcY + 1] << 8;
          const ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1')), ram = dq0LaterRam(m);
          ram[ad('drawn') + k] = 8;
          ram[ad('lsx') + 2 * k] = px & 255; ram[ad('lsx') + 2 * k + 1] = px >> 8;
          ram[ad('lsy') + 2 * k] = py & 255; ram[ad('lsy') + 2 * k + 1] = py >> 8;
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
          S.foe[g] = k;
        };
        dq0Scene(m, [1, 2, 3].flatMap(g => [{ g, line: 'wait', n: 1, call: pit(g) }, { g, line: 'wait', n: 2, call: ahead(g) }]));
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], S = m.tknow;
        if ([1, 2, 3].some(g => !S.trap[g] || S.foe[g] === undefined)) return ['the scenes not set: ' + JSON.stringify({ trap: Object.keys(S.trap), foe: S.foe })];
        const games = [], g = [];
        for (const t of T) { if (/^dq0 /.test(t.line)) games.push(g.splice(0)); g.push(t); }
        games.push(g.splice(0)); games.shift();
        if (games.length !== 3) return ['the three games not played: ' + games.length];
        const name = ['the bandit (its own pit)', 'the bandit (another\'s pit)', 'the bat'];
        const notes = [];
        games.forEach((gm, i) => {
          const tr = S.trap[i + 1], w = S.foe[i + 1] + 1;
          const asks = (rs, pred) => gm.flatMap(t => t.replies).filter(r => r.rs === rs && r.actor === w && pred(r.ask));
          const n = asks('RS_TEST', q => q.purpose === 'P_NOTICE_SIGHT' && q.how === 1 && q.steps === -20), h = asks('RS_HARM', q => q.cause === 'HC_FALL');
          const ch = gm.flatMap(t => [t.at, t.after].filter(Boolean).flatMap(x => x.changes || [])).filter(c => c.what === 'TRAP_STATE' && c.x === tr.x && c.y === tr.y);
          const moved = gm.flatMap(t => t.dens).filter(e => e.kind === 'E_DEN' && e.who === w && e.de === 'DE_MOVED');
          const at0 = (gm[0].at || {}).changes || [], end = (gm[gm.length - 1].after || {}).changes || [];   // (The change records' cache: a game's own, past its first line's)
          const mine = l => l.filter(c => c.what === 'TRAP_STATE' && c.x === tr.x && c.y === tr.y && (c.tile & 1)).length;
          const on = moved.some(e => e.sx === tr.x && e.sy === tr.y), sprung = mine(end) > mine(at0);
          notes.push(name[i] + ': ' + JSON.stringify({ notice: n.map(r => r.grade), harm: h.length, steps: moved.length, on, changes: ch.map(c => [c.tile, c.elev]) }));
          if (!moved.length) f.push(name[i] + ' never stepped (the scene not played)');
          if (i !== 1) {
            if (n.length) f.push(name[i] + ' asked the notice test at the pit, as one that doesn\'t know of it (or isn\'t over it)');
            if (h.length || sprung) f.push(name[i] + ' fell into the pit');
            if (i === 0 && on) f.push(name[i] + ' stepped onto its own pit (not gone round)');
            return;
          }
          if (!n.length) { f.push(name[i] + ' asked no notice test coming onto another\'s pit'); return; }
          if (n[0].grade > 0) {
            if (h.length) f.push(name[i] + ' noticed the pit, but fell into it');
            if (!ch.some(c => (c.elev & S.kb[2]) && (c.tile & 0x20) && !(c.tile & 1))) f.push(name[i] + '\'s find not kept its faction\'s (TRAP_STATE: its bit in the knowers, still hidden from the character): ' + JSON.stringify(ch));
          } else if (h.length !== 1 || !sprung) f.push(name[i] + ' not fallen into the pit it didn\'t notice');
          else {
            const p = dq0Prose(out), g2 = p.indexOf('dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h');
            pitSeen(f, gm, S.foe[2], tr, p.slice(g2, p.indexOf('dq0 -p t -s 1', g2 + 1)));   // (Told seen, named in its blows: hold round 4's)
          }
        });
        // (A lair of folk placed: its traps its faction's, the minds' I_KIT KT_TRAPS)
        const kt = games[0].flatMap(t => t.intents).filter(e => e.kind === 'I_KIT' && (e.draw === 'KT_TRAPS' || e.draw === 0x40));
        notes.push('KT_TRAPS: ' + JSON.stringify(kt.map(e => [e.faction, e.x, e.y])));
        if (!kt.length) f.push('no lair of the Brigands told the world its traps (I_KIT KT_TRAPS)');
        else if (kt.some(e => (1 << (e.faction & 7)) !== S.kb[1])) f.push('a KT_TRAPS not the bandits\' faction: ' + JSON.stringify(kt));
        this.notes = notes;
        return f;
      },
      sdcard: true
    },
    {
      // (Hold round 5's, the coordinator's of 2026-12-15: the world's mark by the senses' rules of perception, not the sight
      // record's room; round 4's test reversed)
      name: 'dq0seeroom', outfit: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's body in plain view seen and named however many others are in sight (hold round 5's, the coordinator's of 2026-12-15: section 7's \"only seen names are used\" and P1; the world's judge goes by the senses' rules of perception, state, stratum, the square in sight, not hidden, the darkvision cut, and not by the sight record's room, SEE_DENS, OPEN.md's W10, a defect of the record: a dwarf beside the character fighting it is \"the dwarf miner\", never \"something\"; round 4's test, which asked the opposite, reversed): at seed 1 (giant rats, a theme's Gnawers) the live bodies taken in their slots' order, the first four put standing on floor or passage in the character's sight (T_VIS) near it, friendly, about their business and not free again for a while, the fifth put beside it, hostile, drawn on to it, the rest sent far off.  Each blow between the fifth and the character marked seen by the world (E_FIGHT's EF_A_SEEN, EF_D_SEEN), told by its name ('The giant rat bites at you'), never 'Something bites at you'; the senses' list as the line ends still the four and not it (four, W10's room, unchanged: the look's record leaves it out, the tellings name it).  The same scene with three put in sight: the attacker the list's fourth, its blows marked seen and told by its name.  Fails on round 4's code (the fifth's blows marked unseen by the list's rank, told as something's)",
      init: 't_rc', cycles: 6000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'mkdir /ram/h', 'echo hour 128 >> /ram/s.sc', 'echo sky 0 >> /ram/s.sc',
        "echo 'faction | Gnawers | rat | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'cp /ram/g/theme.txt /ram/h/theme.txt',
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc', 'wait', 'wait', 'wait', 'wait', 'quit',
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -S /ram/s.sc', 'wait', 'wait', 'wait', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        const S = m.step = { g: {} };
        const HEAD_X = [0, 1, 1, 1, 0, -1, -1, -1], HEAD_Y = [-1, -1, 0, 1, 1, 1, 0, -1];
        // (Game g's scene: the live bodies by their slots' order; the first n of them put standing on floor in the character's
        // sight (T_VIS) nearest it, friendly, about their business, not free again for some five minutes (DEN_AT's);
        // the fifth beside it (ahead if it can be), in sight, hostile, drawn on to it (dq0steptrap's ahead); the rest sent far off)
        const scene = (g, n) => (h, L, K, at, named) => {
          const ks = [...Array(L.nactors).keys()].filter(j => h[at(j) + L.aState] === 1 && named(j));
          const sn = h[L.pcSn], St = stratumRec(m, sn), C = St && liveChunks(m, sn);
          if (ks.length < 5 || !C) return;
          const u16 = o => h[o] | h[o + 1] << 8, px = u16(L.pcX), py = u16(L.pcY), d0 = h[L.pcFace] & 7;
          const tile = (x, y) => { const b = C[((x - St.x0) >> 5) + ',' + ((y - St.y0) >> 5)]; return b ? b[CK_TILE + ((y - St.y0) & 31) * 32 + ((x - St.x0) & 31)] : -1; };
          const sees = (x, y) => { const t = tile(x, y); return t >= 0 && [T_FLOOR, T_CORR].includes(t & 15) && !!(t & 0x40); };
          const near = [...Array(8).keys()].map(i => (d0 + i) & 7).map(d => [px + HEAD_X[d], py + HEAD_Y[d]]).find(([x, y]) => sees(x, y));
          if (!near) return;
          const far = [];
          for (let r = 1; r <= 8; r++) for (let dy = -r; dy <= r; dy++) for (let dx = -r; dx <= r; dx++)
            if (Math.max(Math.abs(dx), Math.abs(dy)) === r && sees(px + dx, py + dy) && (px + dx !== near[0] || py + dy !== near[1])) far.push([px + dx, py + dy]);
          if (far.length < n) return;
          const a = ks[4], by = ks.slice(0, n), R = dq0Rec(m), ready = 3000 + (h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16);
          dq0Alone(m, h, L, K, at, [...by, a]);
          by.forEach((k, i) => {
            const q = R.at(h[at(k) + L.aDen]);
            BANDIT_AT_K(m, h, L, K, at, k, far[i][0], far[i][1]);
            h[at(k) + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_FRIENDLY;
            h[at(k) + L.aDoing] = K.DO_ROAM;
            for (let j = 0; j < 4; j++) h[at(k) + L.aReady + j] = ready >>> (8 * j) & 255;
          });
          const q = R.at(h[at(a) + L.aDen]);
          BANDIT_AT_K(m, h, L, K, at, a, near[0], near[1]);
          h[at(a) + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_HOSTILE;
          h[at(a) + L.aDoing] = 0;
          const ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1')), ram = dq0LaterRam(m);
          ram[ad('drawn') + a] = 8;
          ram[ad('lsx') + 2 * a] = px & 255; ram[ad('lsx') + 2 * a + 1] = px >> 8;
          ram[ad('lsy') + 2 * a] = py & 255; ram[ad('lsy') + 2 * a + 1] = py >> 8;
          S.g[g] = { k: a, by, at: near, put: far.slice(0, n) };
        };
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, call: scene(1, 4) }, { g: 2, line: 'wait', n: 1, call: scene(2, 3) }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], S = m.step, s = dq0Prose(out), notes = [];
        if (!S.g[1] || !S.g[2]) return ['the scenes not set: ' + JSON.stringify(S)];
        const games = [], g = [];
        for (const t of T) { if (/^dq0 /.test(t.line)) games.push(g.splice(0)); g.push(t); }
        games.push(g.splice(0)); games.shift();
        if (games.length !== 2) return ['the two games not played: ' + games.length];
        const g1 = s.indexOf('dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g'), g2 = s.indexOf('dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h');
        const prose = [s.slice(g1, g2), s.slice(g2)];
        for (let i = 0; i < 2; i++) {
          const gm = games[i], G = S.g[i + 1], w = G.k + 1, listed = i === 1, tag = 'game ' + (i + 1) + ' (' + G.by.length + ' put in sight before it): ';
          const t0 = gm.find(t => t.at && t.at.actors.some(a => a.k === G.k)), nm = t0 ? t0.at.actors.find(a => a.k === G.k).name : '';
          if (!nm) { f.push(tag + 'the attacker (actor ' + G.k + ') not found in the game\'s records'); continue; }
          const The = (/^[A-Z]/.test(nm) ? '' : 'The ') + nm;
          // (Each blow between it and the character: the world's marks, seen in both games, the list's room no matter)
          const blows = gm.flatMap(t => t.dens.map(e => [t, e])).filter(([, e]) => e.kind === 'E_FIGHT' && e.words !== undefined && !/^FO_/.test(String(e.out)) &&
            ((e.who === w && !e.def) || (!e.who && e.def === w)));
          notes.push(tag + blows.length + ' blows, marks ' + blows.map(([, e]) => e.words & (e.who ? 0x10 : 0x20) ? 1 : 0).join(''));
          if (!blows.length) f.push(tag + 'no blow between the ' + nm + ' and the character (the scene not played as written)');
          for (const [t, e] of blows) if (!(e.words & (e.who ? 0x10 : 0x20)))
            f.push(tag + 'a blow between the ' + nm + ' in plain view and the character marked unseen by the world (line ' + t.k + ': ' + JSON.stringify({ who: e.who, def: e.def, out: e.out, words: e.words }) + ')');
          // (The senses' list as the scene's line ends: the four, not it (four: W10's room, the record's, unchanged); or the three and it)
          const t1 = gm.find(t => t.line === 'wait'), A = t1 && t1.after, list = A && A.sight ? A.sight.dens : null, me = A && A.actors.find(a => a.k === G.k);
          if (!list || !me) f.push(tag + 'no look as the scene\'s line ends');
          else {
            const has = (x, y) => list.some(d => d.x === x && d.y === y);
            notes.push(tag + 'the list ' + JSON.stringify(list.map(d => [d.x, d.y])) + ', it at ' + [me.x, me.y]);
            const put = G.by.map(k => A.actors.find(a => a.k === k)).filter(Boolean);
            if (put.length !== G.by.length || put.some(a => !has(a.x, a.y))) f.push(tag + 'the senses\' list without those put in sight: ' + JSON.stringify(list));
            if (me.state === 1 && has(me.x, me.y) !== listed) f.push(tag + 'the senses\' list ' + (listed ? 'without' : 'with') + ' the ' + nm + ': ' + JSON.stringify(list));
            if (!listed && list.length !== 4) f.push(tag + 'the senses\' list not four (W10\'s room): ' + JSON.stringify(list));
          }
          // (Its blows told by its name, never as something's (those put in sight join their kin's fight, in the list: named
          // too); its blows at the character the world marked seen, each one: SEEROOM_BLOWS, rs.h's outcomes told "... at you")
          const atme = gm.flatMap(t => t.dens).filter(e => e.kind === 'E_FIGHT' && e.who === w && !e.def && SEEROOM_BLOWS.includes(e.out));
          const some = (prose[i].match(/Something \w+s at you/g) || []).length, named = new RegExp(The + ' \\w+s at you').test(prose[i]);
          notes.push(tag + atme.length + ' blows at the character, ' + atme.filter(e => !(e.words & 0x10)).length + ' marked unseen, ' + some + ' told as something\'s');
          if (!atme.length) f.push(tag + 'no blow of the ' + nm + '\'s at the character');
          if (some || !named) f.push(tag + 'the ' + nm + ' in plain view not told by its name in its blows (' + some + ' told as something\'s): ' + prose[i].slice(0, 600));
        }
        this.notes = notes;
        return f;
      },
      sdcard: true
    },
    {
      // (The step and its hazards' second round, the user's answers of 2026-11-23: a trap's wound tests courage; a cry heard as any noise)
      name: 'dq0trapheart', outfit: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's creature hurt by a trap, its courage tested as a blow's wound tests it, and its cry told only where it's heard (the user's, 2026-11-23: \"a wound from a trap or a fall tests a creature's courage as a blow's does\"; \"'You hear a cry of pain' is told only where it can be heard, by the senses' hearing like any noise\"): dq0doortrap's scene (seed 1, a theme's Brigands; the character opens and shuts the door ahead), a scything blade, hidden at 10, its power 9, poked onto the door, a hostile bandit put beyond it, its heart poked low (-20 steps: the field and its bonds against it).  It opens the door, the blade goes off at it (P_DODGE_HAZARD), and struck: the referee's harm asked with its heart and its shyness (RS_HARM's x[0], x[1], a blow's RS_ATTACK's), the reply what its courage left it in (FF_FLEES: it flees, DO_FLEE, told 'They flee.' if seen; AF_CAUTIOUS: it holds back); its wound told E_FIGHT FO_HURT with it; its cry an E_DEN of its own (DE_CRY, DE_CRYCUT dead of it), the senses' hearing's to tell ('You hear a cry of pain ...'), not the wound's words unseen",
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/h', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/h/theme.txt",
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -k rope,shortsword -S /ram/s.sc', 'open the door', 'close the door', 'wait', 'wait', 'wait', 'wait 1 minute', 'quit', 'echo $status'] })) },
      start(m) {
        const S = m.theart = {};
        const HEAD_X = [0, 1, 1, 1, 0, -1, -1, -1], HEAD_Y = [-1, -1, 0, 1, 1, 1, 0, -1];
        const [NTRAPS, TRAP, TSIZE] = require('../../../sim/lib/hubown.js').evaluate(['offsetof (struct chunk, ntraps)', 'offsetof (struct chunk, trap)', 'sizeof (struct trap)']);
        const blade = (h, L) => {
          const w = m.dq0.bank(WORLD_BANK_N), sn = h[L.pcSn], st = stratumRec(m, sn), d = h[L.pcFace] & 7;
          const x = (h[L.pcX] | h[L.pcX + 1] << 8) + HEAD_X[d], y = (h[L.pcY] | h[L.pcY + 1] << 8) + HEAD_Y[d], ox = x - st.x0, oy = y - st.y0;
          for (let c = 0; c < 24; c++) {
            const sl = CSLOT_AT + c * 8, b = m.dq0.bank(5 + Math.floor(c / 3)), o = (c % 3) * 0xAA0;
            if (!w[sl] || !b || w[sl + 1] !== sn || (w[sl + 2] | w[sl + 3] << 8) !== ox >> 5 || (w[sl + 4] | w[sl + 5] << 8) !== oy >> 5) continue;
            if (b[o + NTRAPS] >= 6) return;
            const q = o + TRAP + b[o + NTRAPS]++ * TSIZE;
            [ox & 31, oy & 31, 4, 2, 0x20, 10, 9, 0].forEach((v, i) => { b[q + i] = v; });   // (TK_BLADE, TT_DOOR, TS_HIDDEN, its hiding, its power, no knowers)
            S.trap = { x, y, sn };
            return;
          }
        };
        const heart = (h, L) => { if (m.door) { h[L.actor + m.door.k * L.actorSize + L.aHeart] = 256 - 20; S.heart = -20; } };
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, call: blade }, { g: 1, line: 'wait', n: 1, call: heart }]);
        dq0DoorScene(m, 'wait', 'bandit');   // (After: its scene set first as the line's typed, then the blade and the heart)
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], S = m.theart, s = dq0Prose(out), { K } = m.dq0.layout();
        if (!S.trap || !m.door || S.heart === undefined) return ['the scene not set: ' + JSON.stringify([S, m.doorWhy])];
        const w = m.door.k + 1, all = T.filter(t => t.k >= 0);
        const dodge = all.flatMap(t => t.replies).filter(r => r.rs === 'RS_TEST' && r.actor === w && r.ask.purpose === 'P_DODGE_HAZARD');
        const h = all.flatMap(t => t.replies).filter(r => r.rs === 'RS_HARM' && r.actor === w);
        const fe = all.flatMap(t => t.dens).filter(e => e.kind === 'E_FIGHT' && e.who === w && /HURT|252/.test(String(e.out)));
        const cry = all.flatMap(t => t.dens).filter(e => e.kind === 'E_DEN' && e.who === w && /^DE_CRY/.test(String(e.de)));
        this.notes = [JSON.stringify({ dodge: dodge.map(r => r.grade), harm: h.map(r => [r.ask.heart, r.ask.shy, r.reply.band, r.reply.out, r.reply.left, r.reply.af]),
          fight: fe.map(e => e.ff), cry: cry.map(e => [e.de, e.seen, e.loud]) })];
        if (!dodge.length) return ['the bandit not asked to dodge the blade (the door not opened by it)'];
        if (dodge[0].grade > 0) { if (h.length) f.push('the blade dodged, but its harm asked'); return f; }
        if (h.length !== 1) return ['the bandit\'s strike not asked once: ' + h.length];
        const r = h[0];
        if ((r.ask.heart << 24 >> 24) !== S.heart) f.push('its harm not asked with its heart (' + S.heart + '): ' + r.ask.heart);
        if (!r.reply.band) return f;
        if (!fe.length) f.push('its wound not told (E_FIGHT FO_HURT)');
        const flees = (r.reply.left & 0x10) !== 0;
        if (fe.length && ((fe[0].ff & 0x10) !== 0) !== flees) f.push('its wound\'s telling not what its courage left it in: ' + JSON.stringify([fe[0].ff, r.reply.left]));
        if (flees) {
          const later = all.filter(t => t.at && t.at.dens).flatMap(t => t.at.dens).some(d => d.doing === 'DO_FLEE' || d.doing === K.DO_FLEE);
          this.notes.push('it fled: ' + later);
        }
        if (cry.length !== 1) f.push('its cry not an E_DEN of its own, once: ' + cry.length);
        else {
          const dead = fe.length && (fe[0].ff & 0x02);
          if ((cry[0].de === 'DE_CRYCUT') !== !!dead) f.push('its cry not cut short as it died, or cut short alive: ' + JSON.stringify([cry[0].de, fe[0] && fe[0].ff]));
          this.notes.push('its cry ' + (cry[0].seen ? 'seen' : /You hear (a |a muffled |muffled )?cry of pain/.test(s) ? 'heard' : 'not heard (by the senses\' rule: its loudness, the background, the hearing)'));
        }
        if (/You hear a cry of pain\.|that stops short\./.test(s)) f.push('the old words of a cry told, the wound\'s unseen: ' + s.slice(s.indexOf('cry of pain') - 100, s.indexOf('cry of pain') + 100));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0pitstep', meaning: true, near: ['map', 'body'], what: "Dingus Quest Zero's climb out of a pit ending with a step onto its edge, its time, for every actor (the user's, 2026-11-23: \"climbing out of a pit ends with a step onto its edge for every actor: the character pays the step's time too\"; a denizen's, wstep.c's, its I_STEP's): dq0stairtrap's scene (seed 38: the walk to the stairs stopped on a covered pit, fallen in, a slip back; climbed out again): the last round's time, from its E_CLIMB before to the K_UP, a round's and a step's more, where a round of the climb before it was a round's alone",
      init: 't_rc', cycles: 600e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 38 -c /ram/c.hm', 'se', 'walk to the door east',
        'u', 'climb up', 'climb up', 'u', 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      check(m) {
        const T = dq0Turns(m), f = [];
        const t = T.filter(u => u.k >= T.of('u').k).find(u => u.events.some(e => e.kind === 'E_CLIMB' && e.how === 'K_UP'));
        if (!t) return ['not climbed out of the pit (no K_UP)'];
        const up = t.events.find(e => e.kind === 'E_CLIMB' && e.how === 'K_UP'), a = t.after;
        const step = a && a.pc ? a.pc.ready - up.t : null;
        this.notes = ['out at ' + up.t + ', free at ' + (a && a.pc && a.pc.ready) + ': its step ' + step];
        if (step === null) return ['no state after the climb out'];
        if (step < 5 || step > 40) f.push('the climb out not ended by a step\'s time (5 to 40 tenths) after it: ' + step);
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0pcrob', outfit: true, near: ['denizens', 'gear'], what: "Dingus Quest Zero's character robbing and filching a living denizen (ONE-PATH.md's 2.7: the one-path plan's stage 2, things and robbery, 2026-11-23; the denizens' own robbery the other way about): at seed 1 (dq0denportal's wary bandits) a bandit put beside the character, senseless: 'rob the bandit' (its intent, I_ROB: wfight.c's s_den_rob, every robber's, one17b's) goes through its things, what it holds and its coins taken into the character's hands, pack or purse by the character's carry, each told ('You take the bandit's ...'), the bandit's record no longer holding them; and a bandit put beside it asleep: 'filch from the bandit' (SW_FILCH) tests the character's Legerdemain against its hearing (the referee's P_FILCH, actor 0, the user's, 2026-11-23; P_NOTICE_SOUND, its own sheet), its coins taken if the better is the character's, else caught ('wakes as your hand finds its purse'), as the tests went; a bandit awake refuses it",
      init: 't_rc', cycles: 2600e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'mkdir /ram/h', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'cp /ram/g/theme.txt /ram/h/theme.txt',
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k sack -S /ram/s.sc", 'wait', 'rob the bandit', 'i', 'quit',
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -k sack -S /ram/s.sc", 'wait', 'filch from the bandit', 'wait', 'filch from the bandit', 'quit', 'echo $status'] })) },
      start(m) {
        const S = m.prob = { k: {}, did: {} };
        const u16 = (b, o) => b[o] | b[o + 1] << 8;
        const put = g => (h, L, K, at, named) => {
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
          if (k === undefined) return;
          dq0Alone(m, h, L, K, at, k);
          S.k[g] = k;
          S.did[g] = u16(h, at(k) + L.aDid);
          const R = dq0Rec(m), q = R.at(h[at(k) + L.aDen]);
          h[at(k) + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_INDIFFERENT;
        };
        const far = (h, L, k) => { const v = 3000 + (h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16), o = L.actor + k * L.actorSize + L.aReady; for (let i = 0; i < 4; i++) h[o + i] = v >>> (8 * i) & 255; };
        const asleep = (h, L, K, at) => { if (S.k[2] !== undefined) { h[at(S.k[2]) + L.aDoing] = K.DO_SLEEP; far(h, L, S.k[2]); h[L.denSeq] = h[L.denSeq] + 1 & 255; } };
        // (Its dagger in its hand: out of its sheath, held, its own: what a robbery takes besides its coins)
        const armed = (h, L, K) => {
          if (S.k[1] === undefined) return;
          const per = Math.floor(0x2000 / L.itemSize), did = S.did[1], rec = i => { const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize; return { b, o }; };
          let home = null;
          for (let i = 1; i < L.nitems && !home; i++) { const { b, o } = rec(i); if (b && b[o + L.iKind] && b[o + L.iWhere] === K.IW_DEN && (b[o + L.iOwner] | b[o + L.iHide] << 8) === did) home = [b[o + L.iSn], u16(b, o + L.iX), u16(b, o + L.iY)]; }
          for (let i = 1; i < L.nitems && home; i++) {
            const { b, o } = rec(i);
            if (!b || b[o + L.iKind] !== K.KI_DAGGER || b[o + L.iWhere] !== K.IW_ITEM) continue;
            let j = u16(b, o + L.iX), r = rec(j), n = 0;
            while (r.b && r.b[r.o + L.iWhere] === K.IW_ITEM && n++ < 6) { j = u16(r.b, r.o + L.iX); r = rec(j); }
            if (!r.b || r.b[r.o + L.iWhere] !== K.IW_DEN || (r.b[r.o + L.iOwner] | r.b[r.o + L.iHide] << 8) !== did) continue;
            b[o + L.iWhere] = K.IW_DEN; b[o + L.iOwner] = did & 255; b[o + L.iHide] = did >> 8; b[o + L.iFlags] |= 2;
            b[o + L.iSn] = home[0]; b[o + L.iX] = home[1] & 255; b[o + L.iX + 1] = home[1] >> 8; b[o + L.iY] = home[2] & 255; b[o + L.iY + 1] = home[2] >> 8;
            S.armed = i;
            break;
          }
        };
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, call: put(1) }, { g: 1, line: 'wait', n: 1, name: 'bandit', beside: 'face', senseless: 3000 }, { g: 1, line: 'wait', n: 1, call: armed },
          { g: 2, line: 'wait', n: 1, call: put(2) }, { g: 2, line: 'wait', n: 1, name: 'bandit', beside: 'face' },
          { g: 2, line: 'wait', n: 1, call: asleep }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], { K } = m.dq0.layout(), S = m.prob, s = dq0Prose(out), G = s.split('% dq0 ').slice(1);
        if (S.k[1] === undefined || S.k[2] === undefined) return ['the scenes not set: ' + JSON.stringify(S)];
        const rob = T.of('rob the bandit'), r1 = T.after(rob, 'i');
        if (!S.armed) f.push('the bandit not armed for the scene');
        const theirs = (t, g) => t && t.at ? t.at.items.filter(i => dq0Root(t.at, i).where === 'IW_DEN' && dq0Root(t.at, i).did === S.did[g]) : [];
        const had = theirs(rob, 1).filter(i => ['pennies', 'farthings', 'crowns'].includes(i.name) || (i.where === 'IW_DEN' && (i.flags & DQ0_I.HELD) && !(i.flags & 1)));
        if (!/You go through the bandit's things\./.test(G[0])) f.push('the robbery not told: ' + G[0].slice(G[0].indexOf('> rob'), G[0].indexOf('> rob') + 300));
        const after = r1.after || r1.at, mine = dq0Carried(after).map(i => i.n);
        const left = had.filter(i => !mine.includes(i.n) && !(after && after.items.some(j => j.n === i.n && j.where === 'IW_SQUARE')));
        if (!had.length) f.push('the bandit had nothing to rob: ' + JSON.stringify(theirs(rob, 1).map(i => [i.name, i.where, i.flags])));
        if (left.length) f.push('robbed, its things left with it: ' + JSON.stringify(left.map(i => i.name)));
        for (const i of had) if (!new RegExp('You take the bandit\'s ' + i.name).test(G[0])) f.push('not told taking its ' + i.name);
        // (The filch: the character's Stealth against its hearing, as the tests went)
        const fi = T.of('filch from the bandit', T.of('quit').k + 1), reps = fi.replies.filter(q => q.kind === K.RS_TEST);
        const P_FILCH = K.P_FILCH, P_NOTICE_SOUND = 1;   // (Its Legerdemain, the user's, 2026-11-23: its Stealth before)
        const st = reps.find(q => q.actor === 0 && q.a === P_FILCH), no = reps.find(q => q.actor === S.k[2] + 1 && q.a === P_NOTICE_SOUND);
        if (!st || !no) f.push('the filch not the character\'s Legerdemain against its hearing: ' + JSON.stringify(reps.map(q => [q.actor, q.a, q.grade])));
        else {
          const caught = no.grade > st.grade, g2 = G[1].slice(G[1].indexOf('> filch'));
          if (caught !== /wakes as your hand finds its purse/.test(g2)) f.push('caught ' + caught + ' but told: ' + g2.slice(0, 200));
          if (!caught && !/You slip a hand into the bandit's purse\./.test(g2)) f.push('not caught, the filch not told: ' + g2.slice(0, 200));
          if (!caught && /You take the bandit's (?!pennies|farthings|crowns)/.test(g2.slice(0, g2.indexOf('> wait')))) f.push('a filch taking more than coins: ' + g2.slice(0, 300));
          const again = G[1].slice(G[1].lastIndexOf('> filch'));
          if (caught && !/is awake: it would feel your hand\./.test(again)) f.push('a bandit awake not refusing a filch: ' + again.slice(0, 200));
          this.notes = ['filch grades ' + JSON.stringify([st.grade, no.grade])];
        }
        return f;
      },
      sdcard: true
    },
    {
      // (Things and robbery, the user's decisions of 2026-11-23: robbing one held or asleep; a filch the character's
      //   Legerdemain; one that catches it, its attitude moved by its nature)
      name: 'dq0robheld', outfit: true, near: ['denizens', 'gear'], what: "Dingus Quest Zero's character robbing one held or asleep, as well as one senseless (the user's, 2026-11-23: DECISIONS.md's stage 2's questions, first round), a filch its Legerdemain against the victim's hearing, and one that catches it moved against it by its own nature: at seed 1 (dq0pcrob's wary bandits) a bandit put beside the character, awake and free: 'rob the bandit' refused ('isn't helpless'); the same bandit held (the world's grip and the world's gh[0], the character's grapple's, poked): 'rob the bandit' goes through its things (its I_ROB FE_ROBBED let through the hold, not made a try to break free), what it holds and its coins taken, each told; a bandit asleep beside it, robbed, each game its own (the character's Legerdemain 5, twice, the first game's dice rigged to catch it, then 95), caught in one game at least and not in another: the character's Legerdemain (the referee's P_FILCH, actor 0) against its hearing (P_NOTICE_SOUND, its own sheet), the better caught: 'wakes as you go through their things!', its attitude two steps the worse (a bandit neither shy nor bold nor a killer: kinds.txt's ways fr), told ('They seem ... now'); else its things taken, its attitude as it was",
      init: 't_rc', cycles: 5000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['cp /ram/c.hm /ram/d.hm', 'echo ml leg 5 >> /ram/c.hm',
        'echo ml leg 95 >> /ram/d.hm', 'mkdir /ram/g', 'mkdir /ram/h1', 'mkdir /ram/h2', 'mkdir /ram/i', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", ...['h1', 'h2', 'i'].map(d => 'cp /ram/g/theme.txt /ram/' + d + '/theme.txt'),
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k sack -S /ram/s.sc", 'wait', 'rob the bandit', 'wait', 'rob the bandit', 'quit',
        ...[1, 2].flatMap(r => ["dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h" + r + " -k sack -S /ram/s.sc", 'wait', 'rob the bandit', 'wait', 'quit']),
        "dq0 -p t -s 1 -c /ram/d.hm -T -d /ram/i -k sack -S /ram/s.sc", 'wait', 'rob the bandit', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        const S = m.prob = { k: {}, did: {} };
        const u16 = (b, o) => b[o] | b[o + 1] << 8;
        const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0w', 'dq0w.lbl'), 'latin1');
        const grip = parseInt(/^al ([0-9A-F]+) \._gh$/m.exec(lbl)[1], 16), gany = parseInt(/^al ([0-9A-F]+) \._gany$/m.exec(lbl)[1], 16);   // (The character's hold gh[0], and every hold's bits: one16b's holds per holder)
        const far = (h, L, k) => { const v = 3000 + (h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16), o = L.actor + k * L.actorSize + L.aReady; for (let i = 0; i < 4; i++) h[o + i] = v >>> (8 * i) & 255; };
        const put = g => (h, L, K, at, named) => {
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
          if (k === undefined) return;
          dq0Alone(m, h, L, K, at, k);
          S.k[g] = k;
          S.did[g] = u16(h, at(k) + L.aDid);
          const R = dq0Rec(m), q = R.at(h[at(k) + L.aDen]);
          h[at(k) + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_INDIFFERENT;
        };
        const held = (h, L) => {                    // (Held: the character's grapple's hold, the world's: gh by who, step 12's)
          if (S.k[1] === undefined) return;
          dq0LaterRam(m, 1)[grip] = dq0LaterRam(m, 1)[gany] = S.k[1] + 1;
          far(h, L, S.k[1]);
        };
        const asleep = g => (h, L, K, at) => { if (S.k[g] !== undefined) { h[at(S.k[g]) + L.aDoing] = K.DO_SLEEP; far(h, L, S.k[g]); h[L.denSeq] = h[L.denSeq] + 1 & 255; } };
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, call: put(1) }, { g: 1, line: 'wait', n: 1, name: 'bandit', beside: 'face' }, { g: 1, line: 'wait', n: 2, call: held },
          ...[2, 3, 4].flatMap(g => [{ g, line: 'wait', n: 1, call: put(g) }, { g, line: 'wait', n: 1, name: 'bandit', beside: 'face' }, { g, line: 'wait', n: 1, call: asleep(g) }]),
          { g: 2, line: 'rob the bandit', n: 1, call: (h, L, K, at, named, sc) => sc.rig([{ kind: 'TEST', a: 'P_FILCH', actor: -1, uses: 1, grade: 'fail' },   // (Caught,
            { kind: 'TEST', a: 'P_NOTICE_SOUND', actor: S.k[2], uses: 1, grade: 'pass' }]) }]);   //   dice2: its filch failed, the sleeper's hearing a pass; -R 1 and 2 before)
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], { K } = m.dq0.layout(), S = m.prob, s = dq0Prose(out), G = s.split('% dq0 ').slice(1), notes = [];
        if ([1, 2, 3, 4].some(g => S.k[g] === undefined) || G.length < 4) return ['the scenes not set: ' + JSON.stringify(S)];
        // (Awake and free: refused; held: robbed, its robbery not made a try to break free)
        const g1 = G[0], r1 = g1.indexOf('> rob the bandit'), r2 = g1.lastIndexOf('> rob the bandit');
        if (!/isn't helpless/.test(g1.slice(r1, r2))) f.push('one awake and free not refused: ' + g1.slice(r1, r1 + 200));
        const held = g1.slice(r2);
        if (!/You go through the bandit's things\./.test(held) || !/You take the bandit's |You find nothing on the bandit worth the taking\./.test(held)) f.push('one held not robbed: ' + held.slice(0, 300));
        const rb = T.filter(t => t.game === 0 && t.line === 'rob the bandit')[1];
        const brk = rb ? T.filter(t => t.game === 0 && t.k >= rb.k).flatMap(t => t.dens || []).filter(e => e.kind === 'E_FIGHT' && e.who === S.k[1] + 1) : [];
        if (!rb) f.push('no second robbery in the first game');
        if (brk.length) f.push('the robbery of one held made its try to break free: ' + JSON.stringify(brk));
        // (Asleep: its Legerdemain against its hearing; caught, moved by its nature)
        const seen = [];
        for (const g of [2, 3, 4]) {
          const q = T.filter(t => t.game === g - 1 && t.line === 'rob the bandit')[0];
          if (!q) { f.push('game ' + g + ': no robbery'); continue; }
          const reps = q.replies.filter(r => r.kind === K.RS_TEST), lg = reps.find(r => r.actor === 0 && r.a === K.P_FILCH), hr = reps.find(r => r.actor === S.k[g] + 1 && r.a === K.P_NOTICE_SOUND);
          const w = G[g - 1].slice(G[g - 1].indexOf('> rob the bandit'));
          if (!lg || !hr) { f.push('game ' + g + ': not its Legerdemain against its hearing: ' + JSON.stringify(reps.map(r => [r.actor, r.a, r.grade]))); continue; }
          const caught = hr.grade > lg.grade, a = q.after && q.after.actors.find(x => x.k === S.k[g]);
          seen.push(caught);
          notes.push('game ' + g + ': Legerdemain ' + lg.grade + ', hearing ' + hr.grade + (caught ? ', caught' : ', not caught'));
          if (caught) {
            if (!/You are caught going through the bandit's things![^>]*The bandit seems unfriendly now\./.test(w)) f.push('game ' + g + ': caught, not told so: ' + w.slice(0, 250));
            if (!a || a.attitude !== 'AT_UNFRIENDLY') f.push('game ' + g + ': caught, its attitude not two steps the worse (indifferent to unfriendly): ' + JSON.stringify(a && a.attitude));
          } else {
            if (!/You go through the bandit's things\./.test(w)) f.push('game ' + g + ': not caught, the robbery not told: ' + w.slice(0, 250));
            if (!a || a.attitude !== 'AT_INDIFFERENT') f.push('game ' + g + ': not caught, its attitude moved: ' + JSON.stringify(a && a.attitude));
          }
        }
        if (!seen.includes(true) || !seen.includes(false)) f.push('the robbery of a sleeper not both caught and not, as the dice went: ' + JSON.stringify(seen));
        this.notes = notes;
        return f;
      },
      sdcard: true
    },
    {
      // (The minds use the new errands: the user's, 2026-11-23, things1's question 1)
      name: 'dq0denerrands', outfit: true, near: ['denizens', 'gear'], what: "Dingus Quest Zero's denizens using their things by the character's rules (the user's, 2026-11-23: DECISIONS.md's stage 2's questions, first round: a denizen wears armour it finds that's better, stows its loot, gives a fellow food, a weapon or a light it needs, and drags furniture to brace a door), at seed 1 (dq0thingact's wary bandits).  The world's choice (I_ROB's thing 0, wthings.c's choose), its intents posted as its mind would: a bandit made the owner of a mail hauberk (hung at its belt, not worn), the character's crowns and dagger in its hands and two of its torches: I_DON 0 wears the hauberk (worth more than any armour it wears: the don row's time), I_STOW 0 puts the crowns in its pouch (its loot held), I_HAND 0 to a fellow beside it with PN_ARMS hands it a spare weapon (one not in hand, got out first: two of its own at least) and with PN_LIGHT a torch (one of two, not lit).  Its mind's own: a bandit with a spare dagger of its own, a mail hauberk lying at its feet and a fellow beside it with no weapon: its look posts I_DON 0, I_STOW 0 and I_PASS PN_ARMS (handed over), and takes the hauberk up (I_TAKE's TW_ARMOUR: better than it wears), wearing it at its next look.  A brace: a bandit on the square inside a shut door, a cask beside it: I_DRAG 0 drags the cask onto its square, as its test went (a creature's test by its own dice: in this quiet scene its strength failed it at each of -R 0 to 3) (the drag row's test, P_FORCE by its weight, told as heard, E_DEN DE_DRAGS): the door braced",
      init: 't_rc', cycles: 6000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'mkdir /ram/h', 'mkdir /ram/i', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'cp /ram/g/theme.txt /ram/h/theme.txt', 'cp /ram/g/theme.txt /ram/i/theme.txt',
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k 'dagger,mail hauberk,crowns' -S /ram/s.sc",
        'wait', 'drop the dagger', 'drop the mail hauberk', 'drop the crowns', 'step south', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait', 'quit',
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -k 'dagger,mail hauberk' -S /ram/s.sc",
        'wait', 'drop the dagger', 'drop the mail hauberk', 'step south', ...Array(10).fill('wait 1 minute'), 'quit',
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/i -k cask -S /ram/s.sc", 'close the door', 'go north', 'wait', 'drop the cask', 'wait', 'wait', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        const S = m.errs = { p0: {}, a: {}, b: {}, did: {}, items: {}, ready: [], brace: null };
        const u16 = (b, o) => b[o] | b[o + 1] << 8, w16 = (b, o, v) => { b[o] = v & 255; b[o + 1] = v >> 8 & 255; };
        const store = (L, fn) => { const per = Math.floor(0x2000 / L.itemSize); for (let i = 1; i < L.nitems; i++) { const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize; if (b && b[o + L.iKind] && fn(i, b, o) === false) return; } };
        const rd = (h, L, k) => { const o = L.actor + k * L.actorSize + L.aReady; return (h[o] | h[o + 1] << 8 | h[o + 2] << 16 | h[o + 3] << 24) >>> 0; };
        const far = (h, L, k) => { const v = 3000 + (h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16), o = L.actor + k * L.actorSize + L.aReady; for (let i = 0; i < 4; i++) h[o + i] = v >>> (8 * i) & 255; };
        const tileAt = (h, L, sn) => { const st = stratumRec(m, sn); return (x, y) => { const c = st && liveChunks(m, sn)[((x - st.x0) >> 5) + ',' + ((y - st.y0) >> 5)]; return c ? c[443 + ((y - st.y0) & 31) * 32 + ((x - st.x0) & 31)] & 15 : -1; }; };
        const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'), ad = dq0Ad(lbl);
        const ramOf = () => dq0LaterRam(m);   // (The minds' own, as the scene's in place)
        const here = g => (h, L) => { S.p0[g] = [u16(h, L.pcX), u16(h, L.pcY), h[L.pcSn]]; };
        // (An actor put on square x, y: the hub's and its record's)
        const place = (h, L, K, at, k, x, y, sn, att) => {
          const R = dq0Rec(m), o = at(k), q = R.at(h[o + L.aDen]);
          w16(h, o + L.aX, x); w16(h, o + L.aY, y); h[o + L.aSn] = sn; h[o + L.aState] = 1; h[o + L.aPos] = K.POS_STANDING; h[o + L.aDoing] = K.DO_WAIT;
          h[o + L.aAttitude] = R.mem[q + R.ATTITUDE] = att;
          R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8; R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8; R.mem[q + R.SN] = sn;
        };
        const own = (L, K, b, o, did, f) => { b[o + L.iWhere] = K.IW_DEN; b[o + L.iOwner] = did & 255; b[o + L.iHide] = did >> 8; b[o + L.iFlags] = (b[o + L.iFlags] & ~(2 | 4 | 16)) | f; };
        const hands = (L, K, did, f) => store(L, (i, b, o) => { if (b[o + L.iWhere] === K.IW_DEN && (b[o + L.iOwner] | b[o + L.iHide] << 8) === did) f(i, b, o); });
        // (Two bandits: A on the square the character left, B beside it, its hands empty; the rest away)
        const two = (g, att, quiet) => (h, L, K, at, named) => {
          const ks = [...Array(L.nactors).keys()].filter(j => h[at(j) + L.aState] && named(j) === 'bandit');
          if (ks.length < 2 || !S.p0[g]) return;
          const [a, b] = ks, [x, y, sn] = S.p0[g], T = tileAt(h, L, sn), px = u16(h, L.pcX), py = u16(h, L.pcY);
          const side = [[1, 0], [-1, 0], [0, -1], [1, -1], [-1, -1]].find(([dx, dy]) => [1, 4].includes(T(x + dx, y + dy)) && !(x + dx === px && y + dy === py));
          if (!side) return;
          dq0Alone(m, h, L, K, at, [a, b]);
          place(h, L, K, at, a, x, y, sn, K[att]);
          place(h, L, K, at, b, x + side[0], y + side[1], sn, K[att]);
          if (quiet) far(h, L, a);
          far(h, L, b);
          S.a[g] = a; S.b[g] = b; S.did[g] = [u16(h, at(a) + L.aDid), u16(h, at(b) + L.aDid)];
          hands(L, K, S.did[g][0], (i, b2, o) => { b2[o + L.iFlags] &= ~2; });   // (Their hands emptied: what they held hung at their belts)
          hands(L, K, S.did[g][1], (i, b2, o) => { b2[o + L.iFlags] &= ~2; });
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
        };
        // (Game 1: the things laid down made A's: the dagger and the crowns in hand, the hauberk hung, two of the character's torches)
        const kit1 = (h, L, K) => {
          if (S.a[1] === undefined) return;
          const did = S.did[1][0], [x, y, sn] = S.p0[1];
          let torches = 0;
          // (The two bandits' own torches, their outfits' since 2026-11-23 (build2: bandits carry a torch and a tinderbox,
          // a pouch of their own), made rations, as dq0lightden's are: A's torches the scene's two alone, B with no light
          // of its own; and the two the character's, none of a denizen's.  room8, 2026-11-24: with its kit's torch A
          // handed B that one and kept both of the scene's)
          const recs = new Map();
          store(L, (i, b, o) => { recs.set(i, [b, o]); });
          const rootDid = i => {
            let j = i;
            for (let n = 0; n < 8 && recs.has(j) && recs.get(j)[0][recs.get(j)[1] + L.iWhere] === K.IW_ITEM; n++) j = u16(recs.get(j)[0], recs.get(j)[1] + L.iX);
            const r = recs.get(j);
            return r && r[0][r[1] + L.iWhere] === K.IW_DEN ? r[0][r[1] + L.iOwner] | r[0][r[1] + L.iHide] << 8 : -1;
          };
          for (const [i, [b, o]] of recs) if (b[o + L.iKind] === K.KI_TORCH && S.did[1].includes(rootDid(i))) b[o + L.iKind] = K.KI_RATIONS;
          store(L, (i, b, o) => {
            const kd = b[o + L.iKind];
            if (b[o + L.iWhere] === K.IW_SQUARE && b[o + L.iSn] === sn && u16(b, o + L.iX) === x && u16(b, o + L.iY) === y) {
              if (kd === K.KI_DAGGER) { own(L, K, b, o, did, 2); S.items.dagger = i; }
              if (kd === K.KI_CROWNS) { own(L, K, b, o, did, 2); S.items.crowns = i; }
              if (kd === K.KI_MAIL_HAUBERK) { own(L, K, b, o, did, 0); S.items.hauberk = i; }
            } else if (kd === K.KI_TORCH && torches < 2 && !(b[o + L.iFlags] & 1) && b[o + L.iWhere] === K.IW_ITEM && rootDid(i) < 0) {
              own(L, K, b, o, did, 0); S.items['torch' + torches++] = i;
            }
          });
          // (Its own hauberk-worth armour none: worn armour of its outfit taken off, the hauberk the better)
          hands(L, K, did, (i, b, o) => { if (i !== S.items.hauberk && b[o + L.iKind] === K.KI_MAIL_HAUBERK) b[o + L.iFlags] &= ~4; });
        };
        const post = (what, f) => (h, L, K) => { if (S.a[1] === undefined || !S.items.hauberk) return; S.ready.push([what, rd(h, L, S.a[1])]); (o => dq0Intent(h, L, o.kind, S.a[1], o))(f(K)); };
        const mark = (h, L) => { if (S.a[1] !== undefined) S.ready.push(['end', rd(h, L, S.a[1])]); };
        // (Game 2: A's mind about: a dagger of its own spare, the hauberk lying at its feet, B unarmed; its look now, and again later)
        const kit2 = (h, L, K, at, named, sc) => {
          if (S.a[2] === undefined) return;
          const [did, bdid] = S.did[2], [x, y, sn] = S.p0[2];
          store(L, (i, b, o) => {
            if (b[o + L.iWhere] === K.IW_SQUARE && b[o + L.iSn] === sn && u16(b, o + L.iX) === x && u16(b, o + L.iY) === y && b[o + L.iKind] === K.KI_DAGGER) { own(L, K, b, o, did, 0); S.items.dagger2 = i; }
            if (b[o + L.iKind] === K.KI_MAIL_HAUBERK && b[o + L.iWhere] === K.IW_SQUARE) S.items.hauberk2 = i;
          });
          hands(L, K, bdid, (i, b, o) => { if ([K.KI_KNIFE, K.KI_DAGGER, K.KI_SHORTSWORD, K.KI_SPEAR, K.KI_CLUB, K.KI_HATCHET, K.KI_FALCHION, K.KI_SWORD].includes(b[o + L.iKind])) {
            b[o + L.iWhere] = K.IW_SQUARE; b[o + L.iSn] = sn; w16(b, o + L.iX, 32706); w16(b, o + L.iY, 32790); b[o + L.iOwner] = b[o + L.iHide] = 0; } });
          h[L.agear + S.b[2]] &= ~K.AG_ARMED;
          const ram = ramOf(h), now = h[L.now + 2];
          ram[ad('aloot') + S.a[2]] = 0;
          sc.want(S.a[2], { h: 0, t: 0 });           // (Fed: its want the ruleset's, one19's)
          sc.want(S.b[2], { h: 0, t: 0 });
        };
        const again = (h, L) => { if (S.a[2] !== undefined) ramOf(h)[ad('aloot') + S.a[2]] = 0; };
        // (Game 3: a door near (the start cell's has a wall beside the square inside it), the square inside it, a square
        //   beside that one, room behind: A there, the cask beside it; the door shut for the scene, its cached chunk's)
        const door = (h, L, K, at, named) => {
          const px = u16(h, L.pcX), py = u16(h, L.pcY), sn = h[L.pcSn], T = tileAt(h, L, sn), ok = (x, y) => [1, 4].includes(T(x, y)) && !(x === px && y === py);
          for (let dy = -16; dy <= 16 && !S.brace; dy++) for (let dx = -16; dx <= 16 && !S.brace; dx++) {
            const dX = px + dx, dY = py + dy, p = T(dX, dY) === 3 && dq0Portal(m, sn, dX, dY);
            if (!p || p.kind !== K.PK_DOOR) continue;
            for (const [ix, iy] of [[0, 1], [0, -1], [1, 0], [-1, 0]]) {
              const sx = dX + ix, sy = dY + iy;
              if (!ok(sx, sy) || !ok(dX - ix, dY - iy)) continue;
              for (const [cx, cy] of ix ? [[0, 1], [0, -1]] : [[1, 0], [-1, 0]]) if (ok(sx + cx, sy + cy) && ok(sx - cx, sy - cy)) { S.brace = { door: [dX, dY], s: [sx, sy], c: [sx + cx, sy + cy], sn }; p.b[p.state] &= ~1; break; }
              if (S.brace) break;
            }
          }
        };
        const scene3 = (h, L, K, at, named) => {
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
          if (k === undefined || !S.brace) return;
          dq0Alone(m, h, L, K, at, k);
          place(h, L, K, at, k, S.brace.s[0], S.brace.s[1], S.brace.sn, K.AT_INDIFFERENT);
          far(h, L, k);
          S.a[3] = k;
          store(L, (i, b, o) => { if (b[o + L.iKind] === K.KI_CASK && b[o + L.iWhere] === K.IW_SQUARE) { w16(b, o + L.iX, S.brace.c[0]); w16(b, o + L.iY, S.brace.c[1]); S.items.chest = i; return false; } });
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
          dq0Intent(h, L, K.I_DRAG, k, { t: 0, w2: 1 });
        };
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, call: here(1) }, { g: 1, line: 'wait', n: 2, call: two(1, 'AT_INDIFFERENT', true) }, { g: 1, line: 'wait', n: 2, call: kit1 },
          { g: 1, line: 'wait', n: 2, call: post('don', K => ({ kind: K.I_DON, t: 0 })) },
          { g: 1, line: 'wait', n: 3, call: post('stow', K => ({ kind: K.I_STOW, t: 0 })) },
          { g: 1, line: 'wait', n: 4, call: post('arms', K => ({ kind: K.I_HAND, t: 0, w1: S.b[1] + 1, w2: K.PN_ARMS })) },
          { g: 1, line: 'wait', n: 5, call: post('light', K => ({ kind: K.I_HAND, t: 0, w1: S.b[1] + 1, w2: K.PN_LIGHT })) },
          { g: 1, line: 'wait', n: 6, call: mark },
          { g: 2, line: 'wait', n: 1, call: here(2) }, { g: 2, line: 'wait 1 minute', n: 1, call: two(2, 'AT_FRIENDLY', false) }, { g: 2, line: 'wait 1 minute', n: 1, call: kit2 },
          { g: 2, line: 'wait 1 minute', n: 5, call: again },
          { g: 3, line: 'wait', n: 1, call: door }, { g: 3, line: 'wait', n: 2, call: scene3 }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], A = dq0Acts(), { K } = m.dq0.layout(), S = m.errs, notes = [];
        const last = g => T.filter(t => t.game === g - 1 && t.line === 'quit')[0], it = (g, n) => { const q = last(g); return q && q.at && q.at.items.find(i => i.n === n); };
        const root = (g, i) => dq0Root(last(g).at, i);
        // (Game 1: the world's choice, each its row's time)
        if (S.a[1] === undefined || !S.items.hauberk || !S.items.crowns || S.ready.length < 5) f.push('game 1: the scene not set: ' + JSON.stringify(S));
        else {
          const r = Object.fromEntries(S.ready.map(([w, v], i) => [w, i + 1 < S.ready.length ? S.ready[i + 1][1] - v : 0])), [ad, bd] = S.did[1];
          notes.push('game 1 times ' + JSON.stringify(r));
          const hb = it(1, S.items.hauberk), cr = it(1, S.items.crowns);
          if (!hb || hb.where !== 'IW_DEN' || hb.did !== ad || !(hb.flags & DQ0_I.WORN)) f.push('I_DON 0: the hauberk not worn: ' + JSON.stringify(hb));
          if (r.don < A.don.t) f.push('I_DON 0: not the don row\'s time (' + A.don.t + '): ' + r.don);
          const pouch = cr && cr.where === 'IW_ITEM' && last(1).at.items.find(i => i.n === cr.x);
          if (!pouch || pouch.name !== 'pouch' || root(1, cr).did !== ad) f.push('I_STOW 0: the crowns not put in its pouch: ' + JSON.stringify([cr, pouch]));
          if (r.stow < A.put.t) f.push('I_STOW 0: not the put row\'s time (' + A.put.t + '): ' + r.stow);
          const bh = last(1).at.items.filter(i => i.where === 'IW_DEN' && i.did === bd && (i.flags & DQ0_I.HELD));
          if (!bh.some(i => ['knife', 'dagger', 'shortsword', 'spear', 'club', 'hatchet', 'falchion', 'sword', 'shortbow'].includes(i.name))) f.push('I_HAND 0 PN_ARMS: no weapon handed the fellow: ' + JSON.stringify(bh.map(i => i.name)));
          if (!bh.some(i => i.name === 'torch')) f.push('I_HAND 0 PN_LIGHT: no torch handed the fellow: ' + JSON.stringify(bh.map(i => i.name)));
          const at = [S.items.torch0, S.items.torch1].map(n => it(1, n)).filter(Boolean);
          if (at.filter(i => i.did === ad).length !== 1) f.push('PN_LIGHT: one of its two torches not kept: ' + JSON.stringify(at.map(i => [i.where, i.did])));
          if (r.arms < A.give.t + A.takeout.t) f.push('I_HAND 0: not got out and given (' + (A.give.t + A.takeout.t) + '): ' + r.arms);
        }
        // (Game 2: its mind's own)
        if (S.a[2] === undefined || !S.items.dagger2 || !S.items.hauberk2) f.push('game 2: the scene not set: ' + JSON.stringify([S.a[2], S.items]));
        else {
          const g2 = T.filter(t => t.game === 1), mi = g2.flatMap(t => t.intents).filter(e => e.ring === 'den' && e.who === S.a[2] + 1);
          const er = e => mi.filter(i => K[i.kind] === e);
          if (!er(K.I_DON).some(i => !i.raw.t) || !er(K.I_STOW).some(i => !i.raw.t)) f.push('game 2: its look not its I_DON 0 and I_STOW 0: ' + JSON.stringify(mi.map(i => [i.kind, i.raw.t])));
          if (!er(K.I_PASS).some(i => i.raw.t === K.PN_ARMS && i.raw.b === S.b[2] + 1)) f.push('game 2: its fellow\'s want of a weapon not seen: ' + JSON.stringify(mi.map(i => [i.kind, i.raw.b, i.raw.t])));
          const [ad, bd] = S.did[2], hb = it(2, S.items.hauberk2), bh = last(2).at.items.filter(i => i.where === 'IW_DEN' && i.did === bd && (i.flags & DQ0_I.HELD));
          if (!bh.length) f.push('game 2: no weapon handed its fellow');
          if (!hb || root(2, hb).did !== ad) f.push('game 2: the hauberk lying not taken up (better than it wears): ' + JSON.stringify(hb));
          else if (!(hb.flags & DQ0_I.WORN)) f.push('game 2: the hauberk taken up, not worn at its next look: ' + JSON.stringify(hb));
        }
        // (Game 3: the brace)
        if (S.a[3] === undefined || !S.brace || !S.items.chest) f.push('game 3: the scene not set: ' + JSON.stringify([S.a[3], S.brace]));
        else {
          const ch = it(3, S.items.chest), g3 = T.filter(t => t.game === 2);
          const de = g3.flatMap(t => t.dens).filter(e => e.kind === 'E_DEN' && e.a === A.drag.de && e.who === S.a[3] + 1);
          const ts = g3.flatMap(t => t.replies).filter(q => q.kind === K.RS_TEST && q.actor === S.a[3] + 1 && q.a === A.drag.p);
          const ok = ts.some(q => q.grade > 0);
          if (ts.length !== 1 || de.length !== 1 || ts[0].steps !== A.drag.s - 1)   // (The drag row's steps, a cask's ten pounds a step the worse)
            f.push('game 3: the brace not the drag row\'s (its noise once, its test once at the row\'s steps for its weight): ' + JSON.stringify([de.length, ts.map(q => [q.steps, q.grade])]));
          const on = ch && ch.x === S.brace.s[0] && ch.y === S.brace.s[1];
          if (ok !== !!on) f.push('game 3: the cask ' + (on ? 'dragged' : 'not dragged') + ' onto the square inside the door though its tests went ' + JSON.stringify(ts.map(q => q.grade)) + ': ' + JSON.stringify([ch && [ch.x, ch.y], S.brace]));
          notes.push('brace ' + JSON.stringify([S.brace, ts.map(q => [q.steps, q.grade])]));
        }
        this.notes = notes;
        return f;
      },
      sdcard: true
    },
    {
      // (Climbing and links, every actor's: the one-path plan's stage 2, 2026-11-23, ONE-PATH.md's 2.1 and 2.7, the act audit's A11, G-1)
      name: 'dq0flightact', outfit: true, meaning: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's flights between strata crossed by every actor by the same rule (ONE-PATH.md's 2.1 and 2.7: the one-path plan's stage 2, climbing and links, 2026-11-23; the act audit's A11 and G-1): a stairway's, a ladder's or a long slope's crossing its time the flight's, the drop between the floors at the actor's own step (acts.h's FLIGHT_T: the character's s_climb, an actor's wlink.c den_flight), told as a step (the act table's flight row).  At seed 1 (dq0denportal's wary bandits; the character begun at a way down, dq0 -T) a bandit put beside the character and made its ally (the scene set as 'look' is typed: the hub's actor and its record; the others sent far off), the character goes down ('d': its time the flight's at its step, and its walk to the flight's foot); the ally comes along down the same flight (its mind's I_CLIMB, as it did) by the character's rule, not put beside it in a second: its time on its ready the flight's at its own step, and its walk to the flight's foot a step a square (three at most), out at the flight's other end or beside it, on the stratum below, told there as its step is (E_DEN DE_MOVED by the flight row's loudness)",
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc',
        'look', 'd', 'wait', 'wait', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        const S = m.flight = { ready: [], dbg: [] }, r32 = (h, o) => (h[o] | h[o + 1] << 8 | h[o + 2] << 16 | h[o + 3] << 24) >>> 0;
        const put = (h, L, K, at, named, sc) => {
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
          if (k === undefined) return;
          dq0Alone(m, h, L, K, at, k);
          const sq = dq0FloorBy(m, h, L, 1);
          if (!sq) return;
          const o = at(k), R = dq0Rec(m), q = R.at(h[o + L.aDen]), w16 = (a, v) => { h[a] = v & 255; h[a + 1] = v >> 8 & 255; };
          w16(o + L.aX, sq[0]); w16(o + L.aY, sq[1]); h[o + L.aSn] = h[L.pcSn]; h[o + L.aPos] = K.POS_STANDING; h[o + L.aDoing] = K.DO_FOLLOW;
          R.mem[q + R.X] = sq[0] & 255; R.mem[q + R.X + 1] = sq[0] >> 8; R.mem[q + R.Y] = sq[1] & 255; R.mem[q + R.Y + 1] = sq[1] >> 8; R.mem[q + R.SN] = h[L.pcSn];
          h[o + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_ALLIED;
          for (let i = 0; i < 4; i++) h[o + L.aReady + i] = h[L.hubNow + i];
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
          S.k = k; S.step = h[o + L.aStep]; S.sq = sq;
        };
        const ready = (h, L) => { if (S.k !== undefined) S.ready.push({ now: r32(h, L.hubNow), ready: r32(h, L.actor + S.k * L.actorSize + L.aReady) }); };
        const strata = h => { S.datum = [0, 1, 2, 3].map(sn => dq0Datum(m, sn)); };
        const dbg = (h, L) => { if (S.k !== undefined) { const o = L.actor + S.k * L.actorSize; S.dbg.push([h[o + L.aSn], h[o + L.aX] | h[o + L.aX + 1] << 8, h[o + L.aY] | h[o + L.aY + 1] << 8, r32(h, o + L.aReady), r32(h, L.hubNow)]); } };
        dq0Scene(m, [{ g: 1, line: 'look', n: 1, call: put }, { g: 1, line: 'd', n: 1, call: (h, L) => { dbg(h, L); } },
          { g: 1, line: 'wait', n: 1, call: (h, L) => { ready(h, L); strata(h); dbg(h, L); } }, { g: 1, line: 'wait', n: 2, call: ready }, { g: 1, line: 'wait', n: 3, call: ready }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], A = dq0Acts(), { K } = m.dq0.layout(), S = m.flight, s = dq0Prose(out);
        if (S.k === undefined) return ['the scene not set: no bandit, or no floor beside the character'];
        const d = T.of('d'), q = T.of('quit');
        if (!d.at || !d.after || d.after.pc.sn === d.at.pc.sn) return ['the character didn\'t go down: ' + dq0Evs(d)];
        const st = stratumRec(m, d.at.pc.sn), lk = st && st.links.find(l => l.x === d.after.pc.x && l.y === d.after.pc.y && l.to === d.after.pc.sn);
        if (!lk) return ['no link where the character came down: ' + JSON.stringify(st && st.links) + ' ' + JSON.stringify(d.after.pc)];
        const feet = Math.abs(S.datum[d.at.pc.sn] - S.datum[d.after.pc.sn]), up = [K.O_STAIRS_UP, K.O_LADDER_UP, K.O_RAMP_UP].includes(lk.kind);
        // (The character's: its walk to the foot and the flight, at its step)
        const ct = d.after.now - d.at.now, cf = dq0Flight(lk.kind, d.at.sum.step, feet, up);
        if (ct < cf) f.push('the character\'s crossing ' + ct + ' tenths, less than the flight\'s ' + cf + ' at its step ' + d.at.sum.step);
        // (The ally's: told where it came out, on the stratum below, by the flight row; its time the flight's at its own step)
        const de = T.flatMap(t => t.dens).filter(e => e.kind === 'E_DEN' && e.who === S.k + 1 && e.sn === d.after.pc.sn && e.t >= d.at.now);
        if (!de.length) f.push('the ally never told coming out below (E_DEN on stratum ' + d.after.pc.sn + ')');
        else {
          const e = de[0];
          if (e.a !== A.flight.de || e.b !== A.flight.loud) f.push('its coming out not by the flight row: ' + [e.a, e.b] + ' not ' + [A.flight.de, A.flight.loud]);
          if (Math.max(Math.abs(e.w1 - lk.x), Math.abs(e.w2 - lk.y)) > 1) f.push('it came out away from the flight\'s foot: ' + [e.w1, e.w2] + ' not by ' + [lk.x, lk.y]);
          const r = S.ready.find(x => x.ready > e.t), bt = r ? r.ready - e.t : -1, bf = dq0Flight(lk.kind, S.step, feet, up), walk = bt - bf;
          if (!r) f.push('its ready never past its coming out: ' + JSON.stringify(S.ready) + ' at ' + e.t);
          else if (walk < 0 || walk >= 4 * S.step) f.push('its crossing ' + bt + ' tenths not the flight\'s ' + bf + ' at its step ' + S.step + ' and a walk of a step a square (three at most)');
          this.notes = ['link ' + lk.kind + ' feet ' + feet + '; the character ' + ct + ' (flight ' + cf + ', step ' + d.at.sum.step + '); the ally ' + bt + ' (flight ' + bf + ', step ' + S.step + ')'];
        }
        const end = q.at && q.at.actors.find(a => a.k === S.k);
        if (!end || end.sn !== d.after.pc.sn) f.push('the ally not on the stratum below at the end: ' + JSON.stringify(end));
        if (f.length) f.push(s.slice(s.indexOf('> d'), s.indexOf('> d') + 800));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0dentakein', outfit: true, near: ['denizens', 'gear'], what: "Dingus Quest Zero's denizen taking a thing from an open container lying by it (the user's, 2026-11-17: a denizen takes from containers as the character can; H17, 2026-11-21: a thing in a container within reach to hand at any depth, a level's more time each; the one-path plan's stage 2, things and robbery, 2026-11-23: the act audit's C2, C9): at seed 1 (dq0denportal's wary bandits, dq0 -k crowns) the crowns put in the kit's sack, the sack set down open; a bandit put beside it, its own take posted (I_TAKE, its wants TW_LOOT, as its mind would): it sees the crowns in the open sack and takes them (the takeout row's time and the sack's level, the character's own), into its purse (coins to the purse, the character's carry), told ('The bandit takes the crowns from the sack.'); the sack tied shut instead, it takes nothing (what's in a closed thing unseen)",
      init: 't_rc', cycles: 2400e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'mkdir /ram/h', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'cp /ram/g/theme.txt /ram/h/theme.txt',
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k crowns -S /ram/s.sc", 'drop the sack', 'put the crowns in the sack', 'wait', 'wait', 'quit',
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -k crowns -S /ram/s.sc", 'drop the sack', 'put the crowns in the sack', 'close the sack', 'wait', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        const S = m.tin = { k: {}, did: {}, ready: {} };
        const u16 = (b, o) => b[o] | b[o + 1] << 8;
        const put = g => (h, L, K, at, named) => {
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
          if (k === undefined) return;
          dq0Alone(m, h, L, K, at, k);
          S.k[g] = k;
          S.did[g] = u16(h, at(k) + L.aDid);
          const R = dq0Rec(m), q = R.at(h[at(k) + L.aDen]);
          h[at(k) + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_INDIFFERENT;
          h[at(k) + L.aDoing] = K.DO_WAIT;
          const far = 3000 + (h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16);   // (Its mind quiet: free some five minutes on)
          for (let i = 0; i < 4; i++) h[at(k) + L.aReady + i] = far >>> (8 * i) & 255;
        };
        const rd = (h, L, k) => { const o = L.actor + k * L.actorSize + L.aReady; return (h[o] | h[o + 1] << 8 | h[o + 2] << 16 | h[o + 3] << 24) >>> 0; };
        const take = g => (h, L, K) => { if (S.k[g] === undefined) return; S.ready[g] = [rd(h, L, S.k[g])]; dq0Intent(h, L, K.I_TAKE, S.k[g], { a: 4, b: 0 }); };   // (TW_LOOT)
        const end = g => (h, L) => { if (S.k[g] !== undefined && S.ready[g]) S.ready[g].push(rd(h, L, S.k[g])); };
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, name: 'bandit', beside: 'face' }, { g: 1, line: 'wait', n: 1, call: put(1) }, { g: 1, line: 'wait', n: 1, call: take(1) }, { g: 1, line: 'wait', n: 2, call: end(1) },
          { g: 2, line: 'wait', n: 1, name: 'bandit', beside: 'face' }, { g: 2, line: 'wait', n: 1, call: put(2) }, { g: 2, line: 'wait', n: 1, call: take(2) }, { g: 2, line: 'wait', n: 2, call: end(2) }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], A = dq0Acts(), S = m.tin, s = dq0Prose(out), G = s.split('% dq0 ').slice(1);
        if (S.k[1] === undefined || S.k[2] === undefined) return ['the scenes not set: ' + JSON.stringify(S)];
        const q1 = T.filter(t => t.line === 'quit')[0], q2 = T.filter(t => t.line === 'quit')[1];
        const cr = t => t && t.at ? t.at.items.filter(i => i.name === 'crowns') : [];
        const c1 = cr(q1), c2 = cr(q2);
        const its = (t, i, g) => dq0Root(t.at, i).where === 'IW_DEN' && dq0Root(t.at, i).did === S.did[g];
        if (!c1.some(i => its(q1, i, 1))) f.push('the crowns in the open sack not taken by the bandit: ' + JSON.stringify(c1.map(i => [i.where, i.x])));
        else if (!c1.some(i => its(q1, i, 1) && i.where === 'IW_ITEM' && (dq0Holder(q1.at, i) || {}).name === 'pouch')) f.push('the crowns not put in its purse (coins to the purse): ' + JSON.stringify(c1.map(i => [i.where, (dq0Holder(q1.at, i) || {}).name])));
        const told = dq0Turns(m).filter(t => t.game === 0).flatMap(t => t.dens).filter(e => e.kind === 'E_BEAT' && e.whose === S.k[1] + 1);   // (Told if its square's in sight: E_BEAT:things WB_TAKES, the crowns from the sack)
        if (told.length && !told.some(e => e.beat === 'WB_TAKES' && e.thing === m.dq0.layout().K.KI_CROWNS && e.other === m.dq0.layout().K.KI_SACK)) f.push('the take from the sack told otherwise: ' + JSON.stringify(told));
        const t1 = S.ready[1] && S.ready[1][1] - S.ready[1][0];
        if (t1 !== A.takeout.t + 20) f.push('its take not the takeout row\'s time and the sack\'s level (' + (A.takeout.t + 20) + '): ' + t1);
        if (c2.some(i => its(q2, i, 2))) f.push('the crowns in the sack tied shut taken: unseen, they should be left');
        this.notes = ['its time ' + t1];
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0lockerrand', outfit: true, meaning: true, near: ['denizens', 'time'], what: "Dingus Quest Zero's lockstep turns pace as a test's scene sets a denizen to an errand (even2's, 2026-11-25: OPEN.md's L1, a scene's world part done, its pass gone on as the minds were at theirs, the look at the bodies the scene moved before the minds' intent was carried out or after it as the tasks' timing fell, so dq0denerrands' and dq0dentakein's turns-pace games parted between layouts of the code: now the scene whole, the look first, then its intents, wscene.c's whole): dq0dentakein's first game (seed 1, the crowns in the kit's sack set down open, a bandit put beside it, its take posted, I_TAKE TW_LOOT, as its mind would) played six times with the same lines, a task slowed through the scene's line in five of them (each of its instructions 3 or 20 cycles the longer in the minds, 3, 8 or 20 in the world: their parts of the scene, and the world's pass, at other moments of one another's, as another layout of the code has them: at db6be65d the world's 8 and 20 parted, the take untold); the six games' stories the same, sentence for sentence, and the world's events, the denizens' doings and the referee's answers in them, the crowns taken in each, told as seen",
      init: 't_rc', cycles: 6000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['echo hour 128 >> /ram/s.sc', 
        ...LOCK_ERRAND_SLOW.flatMap((x, k) => ['mkdir /ram/g', "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k crowns -S /ram/s.sc', 'drop the sack', 'put the crowns in the sack', 'wait', 'wait', 'quit', 'rm -r /ram/g']), 'echo $status'] })) },
      start(m) {
        const S = m.tin = { k: {} }, a = m.acia, read = a.read;
        let typed = '', g = -1;
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) { if (/^dq0 -p t/.test(typed)) ++g; typed = ''; } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
        let slow = null, line = '';
        a.read = (rd => (r, t) => {
          if (r === 0 && a.rdrf && a.rx === 13) { slow = line === 'wait' && !slow && g >= 0 && LOCK_ERRAND_SLOW[g][0] ? LOCK_ERRAND_SLOW[g] : null; line = ''; }
          else if (r === 0 && a.rdrf && a.rx >= 32 && a.rx < 127) line += String.fromCharCode(a.rx);
          return rd(r, t);
        })(a.read);
        const cpu = m.cpu, step = cpu.step.bind(cpu);
        cpu.step = v => {   // (The slowed task's instructions the longer, IRQs on: its timing against the others' another's)
          const i0 = cpu.P & 4, x = step(v), h = slow && m.dq0 && m.dq0.bank(0);
          if (h && !i0 && !(cpu.P & 4) && m.T === h[m.dq0.layout().L.task + m.dq0.layout().K[slow[0]]]) cpu.cyc += slow[1];
          return x;
        };
        const put = g => (h, L, K, at, named) => {   // (dq0dentakein's: the bandit beside the open sack, quiet, its take posted)
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
          if (k === undefined) return;
          dq0Alone(m, h, L, K, at, k);
          S.k[g] = k;
          const R = dq0Rec(m), q = R.at(h[at(k) + L.aDen]);
          h[at(k) + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_INDIFFERENT;
          h[at(k) + L.aDoing] = K.DO_WAIT;
          const far = 3000 + (h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16);
          for (let i = 0; i < 4; i++) h[at(k) + L.aReady + i] = far >>> (8 * i) & 255;
          dq0Intent(h, L, K.I_TAKE, k, { a: 4, b: 0 });   // (TW_LOOT)
        };
        dq0Scene(m, LOCK_ERRAND_SLOW.flatMap((x, i) => [{ g: i + 1, line: 'wait', n: 1, name: 'bandit', beside: 'face' }, { g: i + 1, line: 'wait', n: 1, call: put(i + 1) }]));
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], s = dq0Prose(out), gs = [], n = LOCK_ERRAND_SLOW.length, ks = LOCK_ERRAND_SLOW.map((x, k) => k).slice(1), G = m.dq0.games;
        for (let i = s.indexOf('D I N G U S'); i >= 0; i = s.indexOf('D I N G U S', i + 1)) gs.push(i);
        if (gs.length !== n || G.length !== n) return ['not ' + n + ' games: ' + gs.length + ', ' + G.length];
        const game = k => { const t = s.slice(gs[k], k + 1 < gs.length ? gs[k + 1] : s.length), q = t.indexOf('> quit'); return t.slice(0, q >= 0 ? q : t.length); };
        const sents = t => t.replace(/ ?\.{3,}/g, ' ...').replace(/(?:\s+\.)+/g, ' ...').split(/(?<=[.!?:])\s+/).map(x => x.trim()).filter(Boolean);   // (The start's dots its real time's: its spaced progress dots too, as many as its time gave, cmd2's)
        const g0 = sents(game(0));
        for (let k = 0; k < n; k++) {
          if (m.tin.k[k + 1] === undefined) f.push('game ' + (k + 1) + ': the scene not set');
          else if (!G[k].dens.some(e => e.kind === 'E_BEAT' && e.beat === 'WB_TAKES' && e.thing === m.dq0.layout().K.KI_CROWNS)) f.push('game ' + (k + 1) + ': the crowns not taken from the sack (E_BEAT WB_TAKES): the case not met');
        }
        if (!g0.some(x => /takes the crowns from the sack/.test(x))) f.push('the take not told in the first game: the bandit, put in sight, not seen as it took them');
        for (const k of ks) {
          const gk = sents(game(k));
          let i = 0;
          while (i < g0.length && i < gk.length && g0[i] === gk[i]) i++;
          if (i < g0.length || i < gk.length) f.push('game ' + (k + 1) + ' (' + JSON.stringify(LOCK_ERRAND_SLOW[k]) + ' slowed) not the first game\'s, from sentence ' + i + ': ' + JSON.stringify(g0.slice(i, i + 3)) + ' against ' + JSON.stringify(gk.slice(i, i + 3)));
        }
        const evs = k => G[k].events.map(e => [e.kind, e.t, e.a, e.b, e.w1, e.w2].join(':')), dens = k => G[k].dens.map(e => [e.kind, dq0DenWord(e) || e.beat, e.who, e.sx, e.sy, e.t].join(':'));
        const refs = k => G[k].replies.filter(r => /^d?slot/.test(r.req)).map(r => [r.rs, r.actor, r.a, r.b, r.w1, r.result, r.grade].join(':'));
        for (const k of ks) for (const [what, w] of [['the world\'s events', evs], ['the denizens\' doings', dens], ['the referee\'s answers', refs]]) {
          const x = w(0), y = w(k);
          let i = 0;
          while (i < x.length && i < y.length && x[i] === y[i]) i++;
          if (i < x.length || i < y.length) f.push('game ' + (k + 1) + ': ' + what + ' not the first game\'s, from ' + i + ': ' + x.slice(i, i + 2).join(' ') + ' against ' + y.slice(i, i + 2).join(' '));
        }
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0flightfoe', outfit: true, meaning: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's foe after the character up or down a flight, its mind's choice (ONE-PATH.md's 2.7: the one-path plan's stage 2, climbing and links, 2026-11-23; the act audit's G-1: a denizen went up or down a way only as an ally, before): at seed 1 (dq0flightact's scene: the character begun at a way down, a bandit beside it its ally, come along down the flight) the bandit put back at the flight's top, on the stratum above, hostile, coming at the character, near it as it went (the scene set as the first wait's typed: the hub's actor and its record, the minds' anear, drawn and last-sensed square poked); its mind goes after it (a foe that was coming at the character or fighting it, near it as it went up or down: its I_CLIMB, as an ally's), down the same flight by the character's rule (the world's den_flight: its walk to the flight's foot and the flight at its own step, on its ready; not roused from it), out at the other end or beside it on the stratum below, told there as its step (E_DEN by the flight row)",
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc',
        'look', 'd', 'wait', 'wait', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        const S = m.flight = { ready: [] }, r32 = (h, o) => (h[o] | h[o + 1] << 8 | h[o + 2] << 16 | h[o + 3] << 24) >>> 0;
        const ally = (h, L, K, at, named) => {
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
          if (k === undefined) return;
          dq0Alone(m, h, L, K, at, k);
          const sq = dq0FloorBy(m, h, L, 1);
          if (!sq) return;
          const o = at(k), R = dq0Rec(m), q = R.at(h[o + L.aDen]), w16 = (a, v) => { h[a] = v & 255; h[a + 1] = v >> 8 & 255; };
          w16(o + L.aX, sq[0]); w16(o + L.aY, sq[1]); h[o + L.aSn] = h[L.pcSn]; h[o + L.aPos] = K.POS_STANDING; h[o + L.aDoing] = K.DO_FOLLOW;
          R.mem[q + R.X] = sq[0] & 255; R.mem[q + R.X + 1] = sq[0] >> 8; R.mem[q + R.Y] = sq[1] & 255; R.mem[q + R.Y + 1] = sq[1] >> 8; R.mem[q + R.SN] = h[L.pcSn];
          h[o + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_ALLIED;
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
          S.k = k; S.step = h[o + L.aStep]; S.top = [h[L.pcSn], h[L.pcX] | h[L.pcX + 1] << 8, h[L.pcY] | h[L.pcY + 1] << 8];
        };
        const foe = (h, L, K, at) => {   // (Back at the flight's top, beside its foot, hostile, coming: near the character as it went)
          if (S.k === undefined || h[at(S.k) + L.aSn] === S.top[0]) return;
          const o = at(S.k), R = dq0Rec(m), q = R.at(h[o + L.aDen]), w16 = (a, v) => { h[a] = v & 255; h[a + 1] = v >> 8 & 255; };
          const x = S.top[1], y = S.top[2] + 1, px = h[L.pcX] | h[L.pcX + 1] << 8, py = h[L.pcY] | h[L.pcY + 1] << 8;
          w16(o + L.aX, x); w16(o + L.aY, y); h[o + L.aSn] = S.top[0]; h[o + L.aDoing] = K.DO_COMING;
          R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8; R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8; R.mem[q + R.SN] = S.top[0];
          h[o + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_HOSTILE;
          for (let i = 0; i < 4; i++) h[o + L.aReady + i] = h[L.hubNow + i];
          const ad = dq0Ad(fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1')), ram = dq0LaterRam(m);
          ram[ad('drawn') + S.k] = 8; ram[ad('anear') + S.k] = 1;
          ram[ad('lsx') + 2 * S.k] = px & 255; ram[ad('lsx') + 2 * S.k + 1] = px >> 8;
          ram[ad('lsy') + 2 * S.k] = py & 255; ram[ad('lsy') + 2 * S.k + 1] = py >> 8;
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
          S.put = r32(h, L.hubNow);
        };
        const ready = (h, L) => { if (S.k !== undefined) S.ready.push(r32(h, L.actor + S.k * L.actorSize + L.aReady)); };
        dq0Scene(m, [{ g: 1, line: 'look', n: 1, call: ally }, { g: 1, line: 'wait', n: 1, call: foe }, { g: 1, line: 'wait', n: 2, call: ready }, { g: 1, line: 'wait', n: 3, call: ready }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], A = dq0Acts(), S = m.flight, s = dq0Prose(out);
        if (S.k === undefined || S.put === undefined) return ['the scene not set: no bandit, no floor beside the character, or it never came along: ' + JSON.stringify(S)];
        const d = T.of('d'), w = T.of('wait'), q = T.of('quit');
        const de = T.flatMap(t => t.dens).filter(e => e.kind === 'E_DEN' && e.who === S.k + 1 && e.sn === d.after.pc.sn && e.t >= S.put && e.a === A.flight.de && e.b === A.flight.loud);
        if (!de.length) f.push('the foe never came down after the character (E_DEN by the flight row on stratum ' + d.after.pc.sn + ')');
        else {
          if (Math.max(Math.abs(de[0].w1 - S.top[1]), Math.abs(de[0].w2 - S.top[2])) > 1) f.push('it came out away from the flight\'s foot: ' + [de[0].w1, de[0].w2]);
          const st = stratumRec(m, S.top[0]), lk = st && st.links.find(l => l.x === S.top[1] && l.y === S.top[2]), feet = Math.abs(dq0Datum(m, S.top[0]) - dq0Datum(m, d.after.pc.sn));
          const bf = lk ? dq0Flight(lk.kind, S.step, feet, false) : 0, r = S.ready.find(v => v > de[0].t), walk = r === undefined ? -1 : r - de[0].t - bf;
          if (walk < 0) f.push('its crossing ' + (r - de[0].t) + ' tenths not the flight\'s ' + bf + ' at its step ' + S.step + ' and a walk of a step a square: ' + JSON.stringify(S.ready));
          this.notes = ['the foe\'s crossing ' + (r - de[0].t) + ' (flight ' + bf + ', step ' + S.step + ')'];
        }
        const end = q.at && q.at.actors.find(a => a.k === S.k);
        if (!end || end.sn !== d.after.pc.sn) f.push('the foe not on the stratum below at the end: ' + JSON.stringify(end));
        if (f.length) f.push(s.slice(s.indexOf('> wait'), s.indexOf('> wait') + 800));
        return f;
      },
      sdcard: true
    },
    {
      // (Lights, every actor's: the one-path plan's stage 2, 2026-11-23, ONE-PATH.md's 2.2 and 2.7, the act audit's G-4, the sense audit's S2, S3)
      name: 'dq0lightden', outfit: true, meaning: true, near: ['denizens', 'senses'], what: "Dingus Quest Zero's denizens' lights, every actor's by the character's rules (ONE-PATH.md's 2.2 and 2.7: the one-path plan's stage 2, lights, 2026-11-23; the act audit's G-4, the sense audit's S2 and S3): at seed 1 (dq0flightact's scene: a bandit beside the character made its ally, two of its own things in its purse made a torch and a tinderbox, as 'look' is typed: the item store's records, the hub's alight its AL_KIT) the character goes down the flight, the ally with it, and puts out its torch: the passage below dark.  Its mind (a kind that wants light, kinds.txt's l) lights it where it's dark to it (I_LIGHT; the world's wlink.c den_light): its tinderbox got out (a second), its tries the act table's kindle row (five seconds each, the referee's P_GROPE of its own sheet, 4 harder in the dark: the character's own), the torch got out of its purse into its hand, lit (told if seen: E_BEAT WB_LIGHTS, 'The bandit lights its torch.'; in the dark, not till its light shows it), its Dexterity poked to 18 (a deft one: its tries by its own die, RS_ASKER), its carried light the hub's alight, a lamp at its square for every looker (the senses': the character sees it by its light); its torch burning down as any light does (its fuel poked low as the second long wait's typed) and going out, told as one seen ('The torch gutters and goes out.'), its alight none after; and the character's own lighting in the same dark (the same P_GROPE at the same steps)",
      init: 't_rc', cycles: 4000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc',
        'look', 'd', 'put out the torch',
        'wait', 'wait', 'wait 2 minutes', 'wait 1 minute', 'wait 1 minute', 'wait 1 minute', 'light the torch', 'quit', 'echo $status'] })) },
      start(m) {
        const S = m.lit = { al: [] }, H = require(path.join(TESTS, '..', 'games', 'dq0', 'hubgen.js')).load(), AL = H.off('struct hub', 'alight') + 1;   // (The actors' entries, by who: the character's first)
        const own = (h, L, K, did) => {   // (The bandit's own things and what's in them: the store's records)
          const per = Math.floor(0x2000 / L.itemSize), rec = i => ({ b: m.dq0.bank(L.item0 + Math.floor(i / per)), o: (i % per) * L.itemSize });
          const top = [], inn = [];
          for (let i = 1; i < L.nitems; i++) { const { b, o } = rec(i); if (b && b[o + L.iKind] && b[o + L.iWhere] === K.IW_DEN && (b[o + L.iOwner] | b[o + L.iHide] << 8) === did) top.push(i); }
          for (let i = 1; i < L.nitems; i++) { const { b, o } = rec(i); if (b && b[o + L.iKind] && b[o + L.iWhere] === K.IW_ITEM && top.includes(b[o + L.iX] | b[o + L.iX + 1] << 8)) inn.push(i); }
          return { rec, top, inn };
        };
        const put = (h, L, K, at, named, sc) => {
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
          if (k === undefined) return;
          dq0Alone(m, h, L, K, at, k);
          const sq = dq0FloorBy(m, h, L, 1);
          if (!sq) return;
          const o = at(k), R = dq0Rec(m), q = R.at(h[o + L.aDen]), w16 = (a, v) => { h[a] = v & 255; h[a + 1] = v >> 8 & 255; };
          w16(o + L.aX, sq[0]); w16(o + L.aY, sq[1]); h[o + L.aSn] = h[L.pcSn]; h[o + L.aPos] = K.POS_STANDING; h[o + L.aDoing] = K.DO_FOLLOW;
          R.mem[q + R.X] = sq[0] & 255; R.mem[q + R.X + 1] = sq[0] >> 8; R.mem[q + R.Y] = sq[1] & 255; R.mem[q + R.Y + 1] = sq[1] >> 8; R.mem[q + R.SN] = h[L.pcSn];
          h[o + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_ALLIED;
          for (let i = 0; i < 4; i++) h[o + L.aReady + i] = h[L.hubNow + i];
          const did = h[o + L.aDid] | h[o + L.aDid + 1] << 8, { rec, top, inn } = own(h, L, K, did);
          if (inn.length < 2) { S.why = 'its purse holds ' + inn.length + ' things'; return; }
          const make = (i, kind, fuel) => { const { b, o: p } = rec(i); b[p + L.iKind] = kind; b[p + L.iFlags] = 0; b[p + L.iQty] = 1; b[p + L.iId] = 0xF0 + kind; b[p + L.iId + 1] = 0xFF; b[p + L.iFuel] = fuel & 255; b[p + L.iFuel + 1] = fuel >> 8; b[p + L.iShut] = 0; };
          make(inn[0], K.KI_TORCH, 60);
          make(inn[1], K.KI_TINDERBOX, 20);
          if (this.hands) {   // (dq0lighthands': two of its own things that hold nothing made a shortsword and a buckler in its hands)
            const con = new Set();
            for (let i = 1; i < L.nitems; i++) { const { b, o: p } = rec(i); if (b && b[p + L.iKind] && b[p + L.iWhere] === K.IW_ITEM) con.add(b[p + L.iX] | b[p + L.iX + 1] << 8); }
            const free = top.filter(i => !con.has(i));
            if (free.length < 3) { S.why = 'its own things that hold nothing: ' + free.length; return; }
            const hold = (i, kind, fl) => { const { b, o: p } = rec(i); b[p + L.iKind] = kind; b[p + L.iFlags] = fl; b[p + L.iQty] = 1; b[p + L.iShut] = 0; };
            hold(free[0], K.KI_SHORTSWORD, DQ0_I.HELD);
            hold(free[1], K.KI_BUCKLER, DQ0_I.HELD);
            hold(free[2], K.KI_SACK, 0);        // (And its torch in a sack it carries, not its purse at its belt: got out into a hand)
            { const { b, o: p } = rec(inn[0]); b[p + L.iX] = free[2] & 255; b[p + L.iX + 1] = free[2] >> 8; }
            S.sword = free[0]; S.buckler = free[1]; S.sack = free[2];
          }
          // (Its outfit's own torch, a bandit's since 2026-11-23 (the user's: bandits carry a torch and a tinderbox, a
          // pouch of their own), made its rations: the scene's torch its only light, so its burning out leaves it none)
          for (let i = 1; i < L.nitems; i++) {
            if (i === inn[0]) continue;
            let j = i;
            const { b, o: p } = rec(i);
            if (!b || b[p + L.iKind] !== K.KI_TORCH) continue;
            for (let n = 0; n < 8 && rec(j).b[rec(j).o + L.iWhere] === K.IW_ITEM; n++) j = rec(j).b[rec(j).o + L.iX] | rec(j).b[rec(j).o + L.iX + 1] << 8;
            const r = rec(j);
            if (r.b[r.o + L.iWhere] === K.IW_DEN && (r.b[r.o + L.iOwner] | r.b[r.o + L.iHide] << 8) === did) b[p + L.iKind] = K.KI_RATIONS;
          }
          sc.att(k, 2, 18);                     // (A deft one, its Dexterity 18: its sheet's att[2], the grope's: the referee's)
          h[AL + k] = 0x80;                     // (AL_KIT: its things as the world would have them told)
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
          S.k = k; S.torch = inn[0]; S.tinder = inn[1]; S.sq = sq;
        };
        const look = (h, L) => { if (S.k !== undefined) S.al.push(h[AL + S.k]); };
        const low = (h, L, K) => {   // (Its torch near its end: burnt out in the minute)
          look(h, L);
          if (S.k === undefined) return;
          const per = Math.floor(0x2000 / L.itemSize), b = m.dq0.bank(L.item0 + Math.floor(S.torch / per)), p = (S.torch % per) * L.itemSize;
          if (b[p + L.iFlags] & 1) { b[p + L.iFuel] = 1; b[p + L.iFuel + 1] = 0; S.low = 1; }
        };
        dq0Scene(m, [{ g: 1, line: 'look', n: 1, call: put }, { g: 1, line: 'wait', n: 1, call: look }, { g: 1, line: 'wait', n: 2, call: look }, { g: 1, line: 'wait 1 minute', n: 1, call: look },
          { g: 1, line: 'wait 1 minute', n: 2, call: low }, { g: 1, line: 'wait 1 minute', n: 3, call: look },
          { g: 1, line: 'light the torch', n: 1, call: look }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], A = dq0Acts(), { K } = m.dq0.layout(), S = m.lit, s = dq0Prose(out);
        if (S.k === undefined) return ['the scene not set: ' + (S.why || 'no bandit, or no floor by the character')];
        const w0 = T.of('put out the torch'), lt = T.of('light the torch'), all = T.filter(t => t.k >= w0.k);
        const grope = list => list.filter(q => q.kind === K.RS_TEST && q.a === A.kindle.p);
        const theirs = grope(all.filter(t => t.k < lt.k).flatMap(t => t.replies)).filter(q => q.actor === S.k + 1);
        const mine = grope(lt.replies).filter(q => q.actor === 0);
        if (!theirs.length) f.push('the bandit never tried its tinderbox (RS_TEST P_GROPE, its own sheet)');
        if (theirs.some(q => q.steps !== -4)) f.push('its tries not 4 harder in the dark: ' + JSON.stringify(theirs.map(q => q.steps)));
        if (mine.length && theirs.length && mine[0].steps !== theirs[0].steps) f.push('the same dark, other steps: the character\'s ' + mine[0].steps + ', the bandit\'s ' + theirs[0].steps);
        const lit = T.flatMap(t => t.dens).filter(e => e.kind === 'E_BEAT' && e.w1 % 256 === K.WB_LIGHTS);
        if (!lit.length) f.push('its lighting never told (E_BEAT WB_LIGHTS)');
        else if (lit[0].w1 >> 8 !== K.KI_TORCH) f.push('its lighting told of another thing: ' + (lit[0].w1 >> 8));
        // (Its lighting told only if seen: in the dark, not till its own light shows it, as any act unseen)
        const torchAt = t => t.at && t.at.items.find(i => i.n === S.torch);
        const mid = T.of('wait 1 minute', w0.k), tm = torchAt(T.of('wait 1 minute', mid.k + 1));
        if (!tm || !(tm.flags & DQ0_I.LIT) || (tm.where === 'IW_DEN') !== !!(tm.flags & DQ0_I.HELD)) f.push('its torch not lit, in its hand or hung at its belt, as the minute went on: ' + JSON.stringify(tm));
        if (!S.al.some(v => (v & 0x1F) > 0)) f.push('its carried light never the hub\'s (alight): ' + JSON.stringify(S.al));
        const lt0 = lit.length ? T.find(t => t.dens.includes(lit[0])) : null, seen = lt0 && T.filter(t => t.k > lt0.k && t.k < lt.k && t.at && t.at.sight && t.at.sight.dens.length);
        if (lit.length && (!seen || !seen.length)) f.push('the bandit never seen by its light after it lit it');
        if (!S.low) f.push('its torch not lit as the second minute began: not burnt down');
        else {
          const out1 = T.flatMap(t => t.events).filter(e => e.kind === 'E_TASK' && e.te === 'TE_OUT');
          if (!/The torch gutters and goes out\./.test(s)) f.push('its torch\'s going out not told as one seen: "The torch gutters and goes out." ' + JSON.stringify(out1.map(e => e.w1)));
          if ((S.al[S.al.length - 1] & 0x1F) !== 0) f.push('its carried light the hub\'s still, its torch burnt out: ' + JSON.stringify(S.al));
        }
        this.notes = ['its tries ' + JSON.stringify(theirs.map(q => [q.steps, q.grade])) + ', the character\'s ' + JSON.stringify(mine.map(q => [q.steps, q.grade])), 'alight ' + JSON.stringify(S.al)];
        if (f.length) f.push(s.slice(s.indexOf('> wait'), s.indexOf('> wait') + 1500));
        return f;
      },
      sdcard: true
    },
    {
      // (A denizen's hands as it lights a light: one3's, 2026-11-26; one2's finding, a bandit holding three things in two)
      name: 'dq0lighthands', hands: true, what: "Dingus Quest Zero's denizen's hand made free for a light, by the character's rule (WORLD-MODEL.md's B5: a hand holds one thing; to free a hand a body puts things home, the light last; P2, the character's things.c s_room): dq0lightden's scene (seed 1, an ally bandit, its tinderbox in its purse, the passage below dark) with three of its own things made a shortsword and a buckler in its hands and a sack its torch is in (the item store's records, I_HELD, as 'look' is typed: its torch got out of a carrier not at its belt).  The hands invariant (sim/lib/dq0inv.js) holds.  Its mind lights its torch where it's dark (wlink.c's den_light): the torch's hand, the left by its kind, holds the buckler, so the buckler is slung first (I_WORN, its time a sling's, told: E_BEAT WB_STOWS), then the torch got out into that hand and lit; the sword kept in the other.  At 525113b1 the torch came into a hand the buckler held: three things held in two hands.  And dq0lightden's checks of its lighting, its light and its burning out",
    },
    {
      // (A door's trap, every actor's: the one-path plan's stage 2, the step and its hazards, 2026-11-23; the act audit's B9)
      name: 'dq0doortrap', outfit: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's door's trap set off by whoever opens the door, every actor's by the same code (ONE-PATH.md's 2.1 and 2.7: the one-path plan's stage 2, 2026-11-23; the act audit's B9: workpart.h's front, the trap armed for every actor): at seed 1 (dq0denportal's wary bandits, the character with a rope and a shortsword) a scything blade, hidden at 10, its power 4, poked onto the door ahead (its chunk's trap records, TT_DOOR); the character opens the door: the trap set off (TRAP_STATE sprung), its dodge asked (the referee's P_DODGE_HAZARD, its power's half the steps worse), and, not dodged, its strike (RS_HARM HC_STRIKE: an edge's, at the middle, 2d6, its power more); and the same door, the character having opened and shut it, the blade poked on it, a hostile bandit put beyond it (dq0denportal's scene): it opens the door to come at the character, and the same trap goes off at it, the same dodge asked of it (its actor's, by its sheet), and, not dodged, the same strike (RS_HARM at its actor: its sheet's wound, a blow's)",
      init: 't_rc', cycles: 4000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'mkdir /ram/h', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'cp /ram/g/theme.txt /ram/h/theme.txt',
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k rope,shortsword -S /ram/s.sc', 'open the door', 'close the door', 'look', 'open the door', 'quit',
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/h -k rope,shortsword -S /ram/s.sc', 'open the door', 'close the door', 'wait', 'wait', 'wait', 'wait 1 minute', 'quit', 'echo $status'] })) },
      start(m) {
        const S = m.dtrap = {};
        const HEAD_X = [0, 1, 1, 1, 0, -1, -1, -1], HEAD_Y = [-1, -1, 0, 1, 1, 1, 0, -1];
        const [NTRAPS, TRAP, TSIZE] = require('../../../sim/lib/hubown.js').evaluate(['offsetof (struct chunk, ntraps)', 'offsetof (struct chunk, trap)', 'sizeof (struct trap)']);
        // (A scything blade on the door ahead of the character, hidden at 10, its power 4: its chunk's trap records, game g's)
        const blade = g => (h, L) => {
          const w = m.dq0.bank(WORLD_BANK_N), sn = h[L.pcSn], st = stratumRec(m, sn), d = h[L.pcFace] & 7;
          const x = (h[L.pcX] | h[L.pcX + 1] << 8) + HEAD_X[d], y = (h[L.pcY] | h[L.pcY + 1] << 8) + HEAD_Y[d], ox = x - st.x0, oy = y - st.y0;
          for (let c = 0; c < 24; c++) {
            const sl = CSLOT_AT + c * 8, b = m.dq0.bank(5 + Math.floor(c / 3)), o = (c % 3) * 0xAA0;
            if (!w[sl] || !b || w[sl + 1] !== sn || (w[sl + 2] | w[sl + 3] << 8) !== ox >> 5 || (w[sl + 4] | w[sl + 5] << 8) !== oy >> 5) continue;
            if (b[o + NTRAPS] >= 6) return;
            const q = o + TRAP + b[o + NTRAPS]++ * TSIZE;
            [ox & 31, oy & 31, 4, 2, 0x20, 10, 4].forEach((v, i) => { b[q + i] = v; });   // (TK_BLADE, TT_DOOR, TS_HIDDEN, its hiding, its power)
            S[g] = { x, y, sn };
            return;
          }
        };
        dq0DoorScene(m, 'wait', 'bandit');
        dq0Scene(m, [{ g: 1, line: 'look', n: 1, call: blade(1) }, { g: 2, line: 'wait', n: 1, call: blade(2) }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], S = m.dtrap;
        if (!S[1] || !S[2] || !m.door) return ['the scenes not set: ' + JSON.stringify([S, m.doorWhy])];
        if (S[2].x !== m.door.door[0] || S[2].y !== m.door.door[1]) return ['the blade not on the bandit\'s door: ' + JSON.stringify([S[2], m.door.door])];
        const games = [], g = [];
        for (const t of T) { if (/^dq0 /.test(t.line)) games.push(g.splice(0)); g.push(t); }
        games.push(g.splice(0)); games.shift();
        if (games.length !== 2) return ['the two games not played: ' + games.length];
        const who = [0, m.door.k + 1], name = ['the character', 'the bandit'];
        const asks = (gm, w, rs, pred) => gm.flatMap(t => t.replies).filter(r => r.rs === rs && r.actor === w && pred(r.ask));
        const changes = gm => gm.flatMap(t => [t.at, t.after].filter(Boolean).flatMap(x => x.changes || []));
        const seen = [];
        for (let i = 0; i < 2; i++) {
          const gm = games[i], tr = S[i + 1];
          const dodge = asks(gm, who[i], 'RS_TEST', q => q.purpose === 'P_DODGE_HAZARD');
          const h = asks(gm, who[i], 'RS_HARM', q => q.cause === 'HC_STRIKE');
          seen.push({ dodge: dodge.map(r => [r.ask.steps, r.grade]), harm: h.map(r => [r.ask.ground, r.ask.how, r.ask.feet, r.reply.band]) });   // (The request's b, c, w1 by the harm's default names: its aspect, its dice, its impact more)
          if (!changes(gm).some(c => c.what === 'TRAP_STATE' && c.x === tr.x && c.y === tr.y && (c.tile & 1))) { f.push(name[i] + ' opened the door, its blade not set off (TRAP_STATE sprung)'); continue; }
          if (dodge.length !== 1) { f.push(name[i] + ' not asked to dodge the blade once: ' + dodge.length); continue; }
          if (dodge[0].ask.steps !== -2) f.push(name[i] + '\'s dodge not at its power\'s half (-2): ' + dodge[0].ask.steps);
          if (dodge[0].grade > 0 ? h.length : h.length !== 1) f.push(name[i] + '\'s dodge ' + dodge[0].grade + ' but its strikes ' + h.length);
          if (h.length && (h[0].ask.how !== 2 || h[0].ask.feet !== 4)) f.push(name[i] + '\'s strike not the blade\'s (2d6, 4 more): ' + JSON.stringify(h[0].ask));
        }
        if (seen[0].dodge.length && seen[1].dodge.length && seen[0].dodge[0][0] !== seen[1].dodge[0][0]) f.push('the two dodges not at the same steps: ' + JSON.stringify(seen));
        if (seen[0].harm.length && seen[1].harm.length && JSON.stringify(seen[0].harm[0].slice(0, 3)) !== JSON.stringify(seen[1].harm[0].slice(0, 3))) f.push('the two strikes not the same: ' + JSON.stringify(seen));
        this.notes = [JSON.stringify(seen)];
        return f;
      },
      sdcard: true
    },
    {
      // (Building, every actor's: the user's, 2026-11-23, "The character builds anywhere, with materials"; build2)
      name: 'dq0buildact', outfit: true, meaning: true, near: ['denizens', 'map'], what: "Dingus Quest Zero's building, every actor's by the same code (the user's, 2026-11-23: \"The character builds anywhere, with materials\"; ONE-PATH.md's 2.7, the act audit's G-17): at seed 1 (a theme of dwarf miners, dq0 -k hammer) the character opens its cell's door, the door broken down (its portal's state poked, PS_WRECKED); with its hammer dropped, \"hang the door\" refused (\"You have no hammer.\"); with it, the door hung again (the things' IO_BUILD, wbuild.c's: the referee's Timbercraft, P_TIMBER, actor 0, the act table's hang row's steps; its noise the row's; its time the row's ten minutes, the UI's wait; done, the door's PORTAL_STATE shut and whole, else nothing); \"wall up\" facing the door refused; turned to the cell's wall, the square ahead made a passage (poked), \"wall up\" refused for want of stones, then with rubble poked beside it walled up (P_MASONRY, the wallup row's hour, the passage a wall, the rubble's square cleared); then a dwarf miner put beyond the door broken down again, its builder's intent posted as its mind would (I_KIT KT_BUILD at the door, then at a passage beyond it with rubble beside): the same test by its own sheet at the same steps, the same time on its ready, its noise the same row's (E_DEN DE_HANGS, DE_WALLS, told seen or heard), the same effects",
      init: 't_rc', cycles: 4500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Diggers | khuzmin | 0-0 | 96 | - | 0 | w | -' > /ram/g/theme.txt",
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k hammer -S /ram/s.sc', 'open the door', 'wait', 'drop the hammer', 'hang the door', 'take the hammer',
        'hang the door', 'wall up', 'turn left', 'wait', 'wall up', 'wait', 'wall up', 'turn right', 'wait', 'wait', 'wait', 'quit', 'echo $status'] })) },
      start(m) {
        const S = m.build = { notes: [] };
        const HX = [0, 1, 1, 1, 0, -1, -1, -1], HY = [-1, -1, 0, 1, 1, 1, 0, -1];
        const [TILE] = require('../../../sim/lib/hubown.js').evaluate(['offsetof (struct chunk, tile)']);
        const C = require('../../../sim/lib/dq0meaning.js').constants().names;
        const u16 = (h, o) => h[o] | h[o + 1] << 8, u32 = (h, o) => (h[o] | h[o + 1] << 8 | h[o + 2] << 16 | h[o + 3] << 24) >>> 0;
        const cell = (h, L, x, y) => {   // (Square x, y's tile byte in the chunks' cache: { b, i })
          const w = m.dq0.bank(WORLD_BANK_N), sn = h[L.pcSn], st = stratumRec(m, sn), ox = x - st.x0, oy = y - st.y0;
          for (let c = 0; c < 24; c++) {
            const sl = CSLOT_AT + c * 8, b = m.dq0.bank(5 + Math.floor(c / 3)), o = (c % 3) * 0xAA0;
            if (w[sl] && b && w[sl + 1] === sn && (w[sl + 2] | w[sl + 3] << 8) === ox >> 5 && (w[sl + 4] | w[sl + 5] << 8) === oy >> 5) return { b, i: o + TILE + (oy & 31) * 32 + (ox & 31) };
          }
          return null;
        };
        const tile = (h, L, x, y) => { const q = cell(h, L, x, y); return q ? q.b[q.i] & 15 : -1; };
        const set = (h, L, x, y, t) => { const q = cell(h, L, x, y); if (q) q.b[q.i] = q.b[q.i] & 0xF0 | t; return !!q; };
        const ahead = (h, L, n) => { const f = h[L.pcFace] & 7; return [u16(h, L.pcX) + n * HX[f], u16(h, L.pcY) + n * HY[f], f]; };
        const wreck = (h, L) => {   // (The door ahead broken down: PS_WRECKED | PS_OPEN)
          const [x, y, f] = ahead(h, L, 1), p = dq0Portal(m, h[L.pcSn], x, y);
          if (p && p.kind === 0) { p.b[p.state] = 0x81; S.door = { x, y, sn: h[L.pcSn], face: f }; }
          else S.notes.push('no door ahead: ' + JSON.stringify([x, y, tile(h, L, x, y)]));
        };
        const rubble = (h, L, x, y, not) => {   // (A square beside x, y made rubble: not the character's, not those given, no door)
          for (let d = 0; d < 8; d++) {
            const rx = x + HX[d], ry = y + HY[d];
            if ((rx === u16(h, L.pcX) && ry === u16(h, L.pcY)) || not.some(([a, b]) => a === rx && b === ry) || [3, 5, 6, 7, 8].includes(tile(h, L, rx, ry))) continue;
            set(h, L, rx, ry, 10);
            return [rx, ry];
          }
          return null;
        };
        const rd = (h, L) => u32(h, L.actor + S.k * L.actorSize + L.aReady);
        dq0Scene(m, [
          { g: 1, line: 'wait', n: 1, call: (h, L) => wreck(h, L) },
          { g: 1, line: 'wait', n: 2, call: (h, L) => {   // (Turned to the cell's wall: the square ahead a passage, none on it, no rubble by it)
            const [x, y] = ahead(h, L, 1);
            S.wall = { x, y, was: tile(h, L, x, y) };
            if (!set(h, L, x, y, T_CORR)) S.notes.push('no square ahead to make a passage');
          } },
          { g: 1, line: 'wait', n: 3, call: (h, L) => { if (S.wall) S.rubble = rubble(h, L, S.wall.x, S.wall.y, S.door ? [[S.door.x, S.door.y]] : []); } },
          { g: 1, line: 'wait', n: 4, call: (h, L, K, at, named) => {   // (The door broken down again; a dwarf miner beyond it, its builder's intent there)
            wreck(h, L);
            const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'dwarf miner');
            if (k === undefined || !S.door) { S.notes.push('no dwarf miner: ' + [...Array(L.nactors).keys()].map(named)); return; }
            dq0Alone(m, h, L, K, at, k);
            S.k = k;
            const [x, y, f] = ahead(h, L, 2), o = at(k), R = dq0Rec(m), q = R.at(h[o + L.aDen]);
            const w16 = (a, v) => { h[a] = v & 255; h[a + 1] = v >> 8 & 255; };
            w16(o + L.aX, x); w16(o + L.aY, y); h[o + L.aSn] = h[L.pcSn]; h[o + L.aState] = 1; h[o + L.aPos] = K.POS_STANDING; h[o + L.aDoing] = K.DO_WAIT;
            h[o + L.aFace] = (f + 4) & 7;
            h[o + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_INDIFFERENT;
            R.mem[q + R.X] = x & 255; R.mem[q + R.X + 1] = x >> 8; R.mem[q + R.Y] = y & 255; R.mem[q + R.Y + 1] = y >> 8; R.mem[q + R.SN] = h[L.pcSn];
            const far = 3000 + u32(h, L.now);
            for (let i = 0; i < 4; i++) h[o + L.aReady + i] = far >>> (8 * i) & 255;
            S.dwarf = { x, y, hang: { now: u32(h, L.now) } };
            h[L.denSeq] = h[L.denSeq] + 1 & 255;
            dq0Intent(h, L, C.I_KIT, k, { a: C.KT_BUILD, b: (f + 4) & 7, w1: S.door.x, w2: S.door.y });
          } },
          { g: 1, line: 'wait', n: 5, call: (h, L) => {   // (Its ready after the door; then a passage beyond it, rubble beside, walled up)
            if (S.k === undefined || !S.dwarf) return;
            S.dwarf.hang.ready = rd(h, L);
            const f = S.door.face, x = S.dwarf.x + HX[f], y = S.dwarf.y + HY[f];
            if (!set(h, L, x, y, T_CORR)) return;
            S.dwarf.wall = { x, y, now: u32(h, L.now), rubble: rubble(h, L, x, y, [[S.dwarf.x, S.dwarf.y], [S.door.x, S.door.y]]) };
            dq0Intent(h, L, C.I_KIT, S.k, { a: C.KT_BUILD, b: f, w1: x, w2: y });
          } },
          { g: 1, line: 'wait', n: 6, call: (h, L) => {   // (Its ready after the wall; the door as it stands)
            if (!S.dwarf || !S.dwarf.wall) return;
            S.dwarf.wall.ready = rd(h, L);
            const p = dq0Portal(m, S.door.sn, S.door.x, S.door.y);
            S.dwarf.door = p ? p.b[p.state] : -1;
            S.dwarf.tile = tile(h, L, S.dwarf.wall.x, S.dwarf.wall.y);
          } },
        ]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], A = dq0Acts(), s = dq0Prose(out), S = m.build;
        const C = require('../../../sim/lib/dq0meaning.js').constants().names;
        const tests = (t, who, p) => t.replies.filter(q => q.kind === C.RS_TEST && q.actor === who && q.a === p);
        const changes = T.of('quit').at ? T.of('quit').at.changes : [];
        const at = (c, x, y, what) => c.what === what && c.x === x && c.y === y;
        if (!S.door || !S.wall || !S.rubble) return ['the scenes not set: ' + JSON.stringify(S)];
        // (The character's: refused, no hammer; hung; refused, no passage; refused, no stones; walled up)
        const h1 = T.of('hang the door'), h2 = T.of('hang the door', h1.k + 1), w1 = T.of('wall up'), w2 = T.of('wall up', w1.k + 1), w3 = T.of('wall up', w2.k + 1);
        const words = t => dq0Prose(out).split('> ').filter(x => x.startsWith(t.line) && x.slice(t.line.length).trim())[T.filter(u => u.line === t.line && u.k <= t.k).length - 1] || '';   // (Its record's, not its echo's)
        if (!/You have no hammer\./.test(words(h1)) || tests(h1, 0, A.hang.p).length) f.push('"hang the door" not refused for want of a hammer: ' + words(h1));
        const ht = tests(h2, 0, A.hang.p);
        if (ht.length !== 1 || ht[0].steps !== A.hang.s) f.push('the character\'s hang not one Timbercraft test at the row\'s steps: ' + JSON.stringify(ht.map(q => [q.a, q.steps, q.grade])));
        const hn = dq0Ev(h2, 'E_NOISE');
        if (!hn.some(e => e.loud === A.hang.loud)) f.push('the character\'s hang\'s noise not the row\'s: ' + JSON.stringify(hn.map(e => e.loud)));
        const spent = (t, x) => t.replies.some(r => r.req === 'ireq' && r.spent && r.x === x);   // (Its time the
        // world's, spent as it answered: IO_SPENT, the one-path plan's step 1, the UI's I_WAIT once)
        if (!spent(h2, A.hang.t)) f.push('the character\'s hang not the row\'s time: ' + JSON.stringify(h2.replies.filter(r => r.req === 'ireq')));
        const hung = ht.length && ht[0].grade > 0;
        if (hung && !(/You mend the broken leaf and hang the door again\./.test(words(h2)) && h2.after && h2.after.changes.some(c => at(c, S.door.x, S.door.y, 'PORTAL_STATE') && !(c.tile & 0x81))))
          f.push('the door not hung though its test went ' + ht[0].grade + ': ' + words(h2));
        if (ht.length && !hung && !/The work goes badly/.test(words(h2))) f.push('the hang gone badly not told: ' + words(h2));
        if (!/no clear passage ahead to wall up/.test(words(w1))) f.push('"wall up" facing the door not refused: ' + words(w1));
        if (!/You have no stones to wall it up with\./.test(words(w2))) f.push('"wall up" with no stones not refused: ' + words(w2));
        const wt = tests(w3, 0, A.wallup.p);
        if (wt.length !== 1 || wt[0].steps !== A.wallup.s) f.push('the character\'s wall not one Masonry test at the row\'s steps: ' + JSON.stringify(wt.map(q => [q.a, q.steps, q.grade])));
        const wn = dq0Ev(w3, 'E_NOISE');
        if (!wn.some(e => e.loud === A.wallup.loud)) f.push('the character\'s wall\'s noise not the row\'s: ' + JSON.stringify(wn.map(e => e.loud)));
        if (!spent(w3, 6 * A.wallup.t)) f.push('the character\'s wall not six of the row\'s spells: ' + JSON.stringify(w3.replies.filter(r => r.req === 'ireq')));
        const walled = wt.length && wt[0].grade > 0, wa = w3.after ? w3.after.changes : [];
        if (walled && !(wa.some(c => at(c, S.wall.x, S.wall.y, 'SQUARE') && c.tile === T_WALL) && wa.some(c => at(c, S.rubble[0], S.rubble[1], 'SQUARE') && c.tile === T_CORR) &&
          /stones from the rubble/.test(words(w3)))) f.push('the way not walled up with the rubble\'s stones though its test went ' + wt[0].grade + ': ' + words(w3) + ' ' + JSON.stringify(wa.slice(-4)));
        if (wt.length && !walled && wa.some(c => at(c, S.wall.x, S.wall.y, 'SQUARE') && c.tile === T_WALL)) f.push('walled up though its test failed');
        // (The dwarf miner's: the same code)
        if (S.k === undefined || !S.dwarf || !S.dwarf.wall) return [...f, 'the dwarf\'s scenes not set: ' + JSON.stringify(S)];
        const by = S.k + 1, all = T.flatMap(t => t.replies), dens = T.flatMap(t => t.dens).filter(e => e.kind === 'E_DEN' && e.who === by);
        const dh = all.filter(q => q.kind === C.RS_TEST && q.actor === by && q.a === A.hang.p), dw = all.filter(q => q.kind === C.RS_TEST && q.actor === by && q.a === A.wallup.p);
        if (dh.length !== 1 || dh[0].steps !== A.hang.s) f.push('the dwarf\'s hang not one Timbercraft test by its sheet at the row\'s steps: ' + JSON.stringify(dh.map(q => [q.steps, q.grade])));
        if (dw.length !== 1 || dw[0].steps !== A.wallup.s) f.push('the dwarf\'s wall not one Masonry test by its sheet at the row\'s steps: ' + JSON.stringify(dw.map(q => [q.steps, q.grade])));
        const dt = (r, n) => r.ready - r.now >= n && r.ready - r.now < n + 50;
        if (!dt(S.dwarf.hang, A.hang.t)) f.push('the dwarf\'s hang not the row\'s time on its ready: ' + JSON.stringify(S.dwarf.hang));
        if (!dt(S.dwarf.wall, 6 * A.wallup.t)) f.push('the dwarf\'s wall not six of the row\'s spells on its ready: ' + JSON.stringify(S.dwarf.wall));
        const told = (de, x, y) => dens.filter(e => e.a === de && e.w1 === x && e.w2 === y);
        if (dh.length && dh[0].grade > 0) {
          const e = told(C.DE_HANGS, S.door.x, S.door.y);
          if (e.length !== 1 || (e[0].b & 15) !== A.hang.loud) f.push('the dwarf\'s door hung not told once at the hang row\'s loudness: ' + JSON.stringify(e.map(x => x.b)));
          if (S.dwarf.door !== 0) f.push('the dwarf\'s door not hung: its state ' + S.dwarf.door);
        } else if (dh.length && !told(C.DE_NOISE, S.door.x, S.door.y).length) f.push('the dwarf\'s hang gone badly not heard');
        if (dw.length && dw[0].grade > 0) {
          const e = told(C.DE_WALLS, S.dwarf.wall.x, S.dwarf.wall.y);
          if (e.length !== 1 || (e[0].b & 15) !== A.wallup.loud) f.push('the dwarf\'s wall not told once at the wallup row\'s loudness: ' + JSON.stringify(e.map(x => x.b)));
          if (S.dwarf.tile !== T_WALL || !changes.some(c => at(c, S.dwarf.wall.x, S.dwarf.wall.y, 'SQUARE') && c.tile === T_WALL)) f.push('the dwarf\'s way not walled up: ' + S.dwarf.tile);
          const r = S.dwarf.wall.rubble;
          if (!r || !changes.some(c => at(c, r[0], r[1], 'SQUARE') && c.tile === T_CORR)) f.push('the dwarf\'s stones not the rubble\'s: ' + JSON.stringify(r));
        }
        this.notes = ['the character ' + JSON.stringify([ht.map(q => q.grade), wt.map(q => q.grade)]), 'the dwarf ' + JSON.stringify([dh.map(q => q.grade), dw.map(q => q.grade)]), ...S.notes];
        return f;
      },
      sdcard: true
    },
  ],
};
lightHands(module.exports.tests);
