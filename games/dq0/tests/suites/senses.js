// ****************************************************************************
// senses.js - Dingus Quest Zero's tests: the senses: sight, sound, scent, light.  (tests.js, the index: the suites in
// their order; ../../lib: the helpers they share)
'use strict';
const fs = require('fs');
const path = require('path');
const { OS } = require('../../../where.js');
const { typed, clockOf } = require('../../../../hydra-os/tests/lib/common.js');
const {
  CHUNK_SIZE, CK_TILE, CK_ROOM, caveReport, CHUNK_BYTES, CHUNK_KEPT, WORLD_BANK_N, CSLOT_AT, liveChunks, stratumRec,
  dq0StatusRows, dq0Story, dq0Prose, inTurn, dq0Answers, dq0Turns, dq0Ev, dq0Rep, dq0Evs, dq0Need, dq0Never, dq0Carried,
  dq0Here, DQ0_I, passings, dq0Typed, dq0Game, dq0Rec, dq0Alone, dq0Scene, dq0SceneNow, dq0OnWords, dq0Timer, dq0Portal, dq0PortalAt, dq0Waits, dq0Held,
  DQ0_PLAYED, dq0Asks, dq0Intent
} = require('../lib/dq0.js');
const { trend, target, D17 } = require('../lib/trends.js');
const TESTS = path.join(__dirname, '..');   // (The tests' folder: their fixtures')
const SOUNDKEPT = ['d', 'douse the torch', 'inventory', 'inventory', 'inventory', 'inventory', 'inventory', 'inventory'];   // (dq0soundkept's lines: dq0heard's dark,
const QUIET_CYC = 49 * 17898;   // (dq0soundkept's: a quarter second's quiet, NEWS_QUIET's 50 ticks of 17,898 cycles, less a tick's grain, rt2's)
const SOUNDKEPT_T =['d', 'douse the torch', 'wait', 'inventory'];   //   each inventory typed as a rat's heard; the turns pace's its wait)
// (dq0keptfirst's, newsnow's, 2026-12-16: the line at 115,200 baud (D17's rate); a fresh dungeon and life for each real
// pace's game, a theme's bandits and rats;
// each game's look, then a wait and an inventory a cell: its first key the cell's scene, its other keys held till its blow's posted
// (KF_HOLD at most), then let go KF_AFTER after it, its words told mid-line)
const KF_PRE = ['echo b115200 >/dev/serctl', 'mkdir /ram/g', "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt",
  "echo 'faction | Vermin | rat | 0-0 | 30 | - | 0 | w | -' >> /ram/g/theme.txt", 'mkdir /ram/h', 'mkdir /ram/i', 'cp /ram/g/theme.txt /ram/h/theme.txt',
  'cp /ram/g/theme.txt /ram/i/theme.txt', 'cp /ram/c.hm /ram/c2.hm', 'cp /ram/c.hm /ram/c3.hm'];
const KF_PACES = ['r', 'n', 'm'], KF_PACES_NAME = ['relaxed', 'normal', 'menacing'], KF_DIRS = [['/ram/g', '/ram/c.hm'], ['/ram/h', '/ram/c2.hm'], ['/ram/i', '/ram/c3.hm']];
const KF_CELLS = ['melee', 'shot', 'search', 'dig', 'you'], KF_LINES = ['look', ...KF_CELLS.flatMap(() => ['wait 1 minute', 'inventory'])];   // (Each cell's wait before it: every
//   denizen sent far off, the last cell's fights ended; the first's, the minds' bodies about the character entered)
// (dq0waysoon's: its lines, those with a refusal it wants said first)
const WS_WANT = { 'go back': 'A giant rat is in the way.', 'go left': 'A giant rat is in the way.', 'go right': 'The door is shut: open it first.' };
const WS_LINES = ['look', 'step forward', 'step forward', 'wait 1 minute', 'wait', 'wait', 'go back', 'wait', 'wait', 'go left', 'inventory', 'go through the door', 'step left', 'turn left', 'go right'];
const KF_HOLD = 80e6, KF_AFTER = 1500000, KF_DIGACT = 1000;   // (KF_DIGACT: a dig's den form (E_DIG) among a cell's acts)
const KF_GAMES = KF_PACES.flatMap((p, i) => ['dq0 -p ' + p + ' -s 1 -c ' + KF_DIRS[i][1] + ' -T -d ' + KF_DIRS[i][0] + " -k 'sling,sling stones,pick'", ...KF_LINES, 'quit']);
// (The item store's things, each (i, b, o); one held by an actor (did), or laid on a square)
function kfStore(m, L, fn) {
  const per = Math.floor(0x2000 / L.itemSize);
  for (let i = 1; i < L.nitems; i++) { const b = m.dq0.bank(L.item0 + Math.floor(i / per)), o = (i % per) * L.itemSize; if (b && b[o + L.iKind]) fn(i, b, o); }
}
function kfHold(b, o, L, K, did) { b[o + L.iWhere] = K.IW_DEN; b[o + L.iOwner] = did & 255; b[o + L.iHide] = did >> 8; b[o + L.iFlags] = (b[o + L.iFlags] | 2) & ~4; }
// (A square's tile (world.h's T_*), its chunk's; 15 if its chunk's not in)
function kfTile(m, sn, x, y) {
  const st = stratumRec(m, sn), c = st && liveChunks(m, sn)[((x - st.x0) >> 5) + ',' + ((y - st.y0) >> 5)];
  return c ? c[CK_TILE + ((y - st.y0) & 31) * 32 + ((x - st.x0) & 31)] & 15 : 15;
}
function kfLay(b, o, L, K, sn, x, y) { b[o + L.iWhere] = K.IW_SQUARE; b[o + L.iSn] = sn; b[o + L.iX] = x & 255; b[o + L.iX + 1] = x >> 8; b[o + L.iY] = y & 255; b[o + L.iY + 1] = y >> 8; b[o + L.iFlags] &= ~6; }
// (dq0keptahead's, newsnow's: KF_PRE's folders; each game's look, a wait (the minds' bodies about the character entered),
// an inventory (as it's entered every denizen sent far off and quiet, the minds' too: dq0Alone's), then KA_N waits of a
// round, the second on typed ahead at once (KA_AHEAD: no prompt waited for), as each of the first three (KA_AT) begins a
// denizen put in the character's light (KA_AT: the world's bytes alone); then an inventory 140M cycles after the waits
// were typed (KA_LATE: past the last's round at the relaxed pace))
const KA_WAIT = 'wait', KA_N = 6, KA_AHEAD = '\u0105', KA_LATE = '\u0106', KA_ANSWER = /Time passes\./g;
const KA_AT = [[-1, 2, 2], [1, 2, 6], [0, 1, 0]];
const KA_LINES = ['look', 'wait 1 minute', 'inventory', ...Array(KA_N).fill(KA_WAIT), 'inventory'];
const KA_GAMES = KF_PACES.flatMap((p, i) => ['dq0 -p ' + p + ' -s 1 -c ' + KF_DIRS[i][1] + ' -T -d ' + KF_DIRS[i][0],
  ...KA_LINES.map((l, j) => (j > 3 && l === KA_WAIT ? KA_AHEAD : j === KA_LINES.length - 1 ? KA_LATE : '') + l), 'quit']);

// The YM2151's key-ons in a machine's log (machine: { ymLog: true }), each its channel and the speakers it's heard on
// as it came on (the register $20 + ch's RL bits, as the chip has them, crossed as the V1.8D board crosses them: the
// driver's fmswap): '4R', '5B', '6L' (B both, - none) in order
function YM_KEYPANS(m) {
  const r = new Uint8Array(256), ons = [], heard = m.ym.straight ? '-LRB' : '-RLB';
  for (const [, reg, v] of m.ym.writes) {
    r[reg] = v;
    if (reg === 0x08 && (v & 0x78)) ons.push((v & 7) + heard[r[0x20 + (v & 7)] >> 6]);
  }
  return ons;
}

// The senses' looks (dq0looks's): at each reply the senses give (dq0p's hub_reply: a look's, a denizen's senses'), the
// request (its first 16 bytes), the senses' record (SIGHT_BANK's first 2K) and each live chunk's seen and visible marks
// (its squares' T_SEEN, T_VIS, its rooms' R_VISITED; a chunk with none left out), hashed: a line each, "game request
// its-hash sight-hash sn:cx,cy=hash ...", game the games' count of "> quit" told before it.  looks.ref is a 1.8D board's:
// on a 2.0A, twice as fast, a look may be asked for once more or less, the requests' numbers with it, so there what's
// seen is compared (looksSeen): each line less its request, one the same as the last left out
const LOOKS_REF = path.join(TESTS, 'data', 'looks.ref');
const looksSeen = lines => lines.map(l => l.split(' ').filter((_, i) => i !== 1 && i !== 2).join(' ')).filter((l, i, a) => l !== a[i - 1]);
const lookHash = b => require('crypto').createHash('sha1').update(b).digest('hex').slice(0, 8);
function lookSnap(m, ptr, game) {
  const banks = m.sharedBanks(), keys = Object.keys(banks).map(Number).sort((a, b) => a - b);
  const hub = keys.find(k => banks[k][0] === 0x44 && banks[k][1] === 0x51);
  if (hub === undefined) return null;
  const w = banks[hub + WORLD_BANK_N], ch = [];
  for (let k = 0; k < 24; k++) {
    const s = CSLOT_AT + k * 8, b = banks[hub + 5 + Math.floor(k / 3)];
    if (!w[s] || !b) continue;
    const o = (k % 3) * CHUNK_SIZE, t = Buffer.alloc(1024 + 6);
    for (let i = 0; i < 1024; i++) t[i] = b[o + CK_TILE + i] & 0xC0;
    for (let r = 0; r < 6; r++) t[1024 + r] = b[o + CK_ROOM + r * 8 + 4] & 1;
    if (t.some(v => v)) ch.push(w[s + 1] + ':' + (w[s + 2] | w[s + 3] << 8) + ',' + (w[s + 4] | w[s + 5] << 8) + '=' + lookHash(t));
  }
  const { L } = require('../lib/dq0meaning.js').layout(), n = ptr - 0x8000 === L.dsenseAt ? L.dsenseSize : 16;   // (The
  // denizens' senses' request its own bytes: the hub's ui_cmd after it, 2026-10-20)
  const what = ptr - 0x8000 === L.dsenseAt ? 'dsense' : ptr - 0x8000 === L.lookAt ? 'look' : ptr.toString(16);   // (The request by
  // its name, not its place in the hub, which a layout change moves: ONE-PATH.md's stage 1, actor 0, 2026-11-17)
  return [game, what, lookHash(banks[hub].subarray(ptr - 0x8000, ptr - 0x8000 + n)), lookHash(banks[hub + 19].subarray(0, 0x800)),
    ...ch.sort()].join(' ');
}

// (dq0journalclr's, trailclr's, 2026-12-17: the traces' journal as the board's RAM might hold it before the hub's made.  The
// denizens' bank seeded as the UI first reaches it (its machine's bankFill, the UI's hub_cur that bank): its counts
// JC_COUNT, the denizens' ring a kobold's passings (kinds.txt's sixth, JC_KOBOLD: none in the hand-written theme) on the
// first room's squares, the character's ring JC_TRAIL (its last square the newest; the ring's older places its first
// square), every passing at time 0 (fresh to any nose); then the traces' store read as a game's first line is typed,
// its records' kinds and squares (the world's own banks: its paging bank's directory, tstore.h's thead at $9800, and its
// store's two banks, struct trace's four to a 32-byte bucket))
const JC_COUNT = 0x101, JC_KOBOLD = 6;
const JC_TRAIL = [[32719, 32721], [32719, 32722], [32720, 32721], [32720, 32722], [32721, 32722], [32722, 32722], [32723, 32722],
  [32723, 32723], [32723, 32724], [32722, 32724], [32721, 32724], [32720, 32724], [32719, 32724], [32718, 32724], [32717, 32724],
  [32716, 32724], [32715, 32724], [32715, 32725]];   // (From the room's far end, where the rats are held, to its doorway and along the passage west)
const JC = { m: null, cur: -1, seeded: null };
const jcName = (m, t) => { let n = ''; for (let i = 0; i < 12 && m.taskRam[t][0x230 + i]; i++) n += String.fromCharCode(m.taskRam[t][0x230 + i]); return n; };
function jcSeed(b, shared, k) {
  const m = JC.m;
  if (!shared || !m || !m.dq0 || JC.seeded || jcName(m, m.T) !== 'dq0') return;
  const { L } = m.dq0.layout();
  if (m.taskRam[m.T][JC.cur] !== L.denBank) return;
  const o = L.tjAt, w16 = (at, v) => { b[at] = v & 255; b[at + 1] = v >> 8 & 255; };
  const put = (ring, i, kind, [x, y]) => { const q = o + ring + i * L.tsSize; b[q + L.tsKind] = kind; b[q + L.tsSn] = 0; b[q + L.tsHead] = 6;
    b[q + L.tsStay] = 0; w16(q + L.tsX, x); w16(q + L.tsY, y); b.fill(0, q + L.tsT, q + L.tsT + 4); };
  w16(o + L.tjN, JC_COUNT); w16(o + L.tjPn, JC_COUNT);
  for (let i = 0; i < L.njournal; i++) put(L.tjE, i, JC_KOBOLD, [32720 + i % 4, 32721 + (i >> 2) % 2]);
  for (let j = 0; j < L.ntrail; j++) put(L.tjP, (JC_COUNT - 1 - j) & (L.ntrail - 1), 0, JC_TRAIL[Math.max(0, JC_TRAIL.length - 1 - j)]);
  JC.seeded = { k, n: JC_COUNT };
}
function jcStore(m) {
  const { L } = m.dq0.layout(), h = m.dq0.bank(0), wb = m.dq0.bank(L.worldBank), root = path.join(OS, 'obj', 'games', 'dq0w');
  if (!h || !wb) return { err: 'no hub' };
  const t = h[L.task + 1], ob = parseInt(/^al ([0-9A-F]+) \._ovbank$/m.exec(fs.readFileSync(path.join(root, 'dq0w.lbl'), 'latin1'))[1], 16);
  const nov = (fs.readFileSync(path.join(root, 'dq0w.cfg'), 'latin1').match(/^\s*OV\d+\s*:/gm) || []).length;   // (OVBANKS: the world's own banks after its overlays')
  const bank = i => m.taskBankMem(t, m.taskRam[t][ob + i]), own = bank(nov), st = [bank(nov + 2), bank(nov + 3)], D = 0x1800;
  if (!own || !st[0] || !st[1] || (own[D] | own[D + 1] << 8) !== 0x5254) return { err: 'the traces\' store not begun (its directory\'s magic)' };
  const w16 = (b, at) => b[at] | b[at + 1] << 8, recs = [];
  for (let bk = 0; bk < 512; bk++) for (let r = 0; r < 4; r++) {
    const s = st[bk >> 8], q = (bk & 255) * 32 + r * 8, c = s[q];
    if (!c) continue;
    const e = D + 16 + (c - 1) * 10, sn = own[e + 1], sq = w16(s, q + 2);
    let x0 = 0, y0 = 0;
    for (let i = 0; i < L.maxstrata; i++) { const so = L.wStrata + i * L.stSize; if (wb[so + L.stMade] && wb[so + L.stN] === sn) { x0 = w16(wb, so + L.stX0); y0 = w16(wb, so + L.stY0); } }
    recs.push({ k: s[q + 1], sn, x: x0 + w16(own, e + 4) * 32 + (sq & 31), y: y0 + w16(own, e + 6) * 32 + (sq >> 5 & 31), n: s[q + 6] });
  }
  return { recs, jn: w16(own, D + 2), jpn: w16(own, D + 4) };
}

// (dq0traces' budget: a square of a walk at the turns pace, its look every third square, the denizens' turn at each
// slice, the world's journal and its store's taking it in: cycles; measured 1,460,275 a square on its walk back across the
// cell, 5 squares; the same walks at seed 3 with no traces, the slice before, within 0.2-0.6% of them: the journal's
// entry a step, the store's taking 24 in a part's swap; 1,800,000 since 2026-10-29: the sound layer's pulse, once a
// denizens' turn after a step, and the denizens' senses' own part, slices 4.5 and 4.6); 1,900,000 since 2026-10-31
// (1,863,195: the minds' steps looking at each square's chunk for its bad air, a swimmer's too, the giant rats');
// 1,920,000 (1,950,000 for a day, 2026-11-02, part 14's some 30 bytes more, digs told why; 1,901,748 to 1,911,662 since
// the margins' pass, 2026-11-03, by the tasks' timing and the code's layout).  A trend since 2026-11-17 (the user's:
// tests/lib/trends.js, tests/trends.json's "a step's cost", a rise of more than 5% said, not failed)

// dq0lookfar: a look one way into new ground (the delays' round, 2026-11-05: the first look ahead of a game made every chunk its
// grid touched, up to nine, behind it as well, at the normal pace 12M cycles each, 28-55 s on the board, the world and the
// denizens stopped behind it; seed 3's five, 78.5M), by the maker's make_chunk and dq0Timer's times, at the normal pace.  At
// seed 3's start the wall a few squares ahead: nothing made; the map drawn with the maker first (16.3M before, 9.4M), its
// first words at once, then its rows as they're drawn (the user's, 2026-11-17); turned left, a look ahead again.  Then
// the character put, as it listens, where the line ahead reaches a chunk not made yet past a glance's reach (its sight
// poked to 0: a glance 4 squares, a look one way 8; a straight run of floor to the chunk's edge), and after a player's
// pause a look ahead: that chunk made ahead of its eyes meanwhile, in the background (the user's, 2026-11-17: the
// maker's chunks round it grown as it listened, the one on the line ahead not grown by the look, finished as the look
// asks for it; before, made as the eyes reached it, 12M-21M; the others its quarter ahead reaches made ahead as the
// pause allows, the nearest first: at the menacing pace the pause holds some two chunks' making, one may be grown by
// the look).  And the look at once (2026-11-17: the look across as it was, the worst a player meets, kept beside it): the
// character put as "look ahead" is typed, after the look across, where the line ahead reaches another chunk not made,
// nor made ahead, nor being made, the look typed by its typing's pattern with no pause, the chunk grown for its asking
// (16M; its last look doesn't stand there, so the whole look one way's made at once: a step or a turn to the spot would
// make the chunk first, a look about's glance and the walls round it reaching 5 squares, and seed 3's ground made by
// then has no straight run of floor longer than 5 squares to a chunk not made).  The user's D17 targets (rethought 2026-11-17, games/dq0/built/2026-11-17-d17.md): each command's first
// letter within 720,000 cycles, a look's and the map's words with no pause longer than 1.79M; the game typed three times,
// each line after 0-2 waits of 2M cycles by its typing's pattern (dq0Waits), the median of the three held (the map's first
// letter falls on the denizens' outfits being drawn as the game starts: 676,000-855,000 over six phases); each whole a
// trend.  And (the user's, 2026-11-17) typed once more at the menacing pace, and once as the game is played (the normal
// pace without the runner's switches: DQ0_PLAYED), each held to the same targets, its measures its own (", menacing",
// ", played"), the same scene set in each
//
// dq0lookrest (turns: 1): the same game at the turns pace, typed once (lock2's, 2026-11-25: the user's Ti4, "at the turns
// pace a look ahead's rest is told before the prompt, its first words at once"): the look at once's rest, its chunk grown
// for it, told in the look's own answer before the next prompt, with its lead-in ("Peering on, ..."), never after the prompt;
// each look's first letter and its longest pause held to D17 all the same; the two layouts' table holds it the same
function dq0LookFarTest(turns) {
  const pre = ['bind -a /sd/0/games /bin', 'hmchar -q -s 5 -u feudal -c hunter -o /ram/c.hm', 'echo b115200 >/dev/serctl'], game = 'dq0 -p ' + (turns ? 't' : 'n') + ' -s 3 -c /ram/c.hm -T', N = turns ? 1 : 3;
  const games = turns ? [game] : [...Array(N).fill(game), game.replace(' -p n', ' -p m'), DQ0_PLAYED + game], sfx = turns ? [''] : ['', '', '', ', menacing', ', played'];
  const cmds = [{ line: 'look ahead', want: 'You peer ahead', id: 'the first look ahead', read: 1 }, { line: 'map', want: 'The map', id: 'the map', read: 1 },
    { line: 'turn left', want: 'You turn', id: 'the turn left' }, { line: 'look ahead', want: 'You peer ahead', id: 'the look ahead turned', read: 1 },
    { line: 'listen', want: 'You listen', id: 'the listen' }, { line: 'look ahead', want: 'You peer ahead', id: 'the look across', read: 1, after: 16 },
    { line: 'look ahead', want: 'You peer ahead', id: 'the look at once', read: 1 }];
  const typed = [...pre.map(l => [l, 0]), ...games.flatMap((g, k) => [[g, 0], ...cmds.map((c, j) => [c.line, (k < N ? dq0Waits(k, j) : 0) + (c.after || 0)]), ['quit', 16]]),
    ['echo $status', 0]];   // (The look across a player's pause after the listen: sixteen waits more, 32M cycles, some nine seconds; the
                              //   quit the same after the look at once: its rest told meanwhile, the user's, 2026-11-18)
  return {
    name: turns ? 'dq0lookrest' : 'dq0lookfar', near: ['senses', 'time'], meaning: true, outfit: true,
    what: (turns ? "Dingus Quest Zero's look ahead's rest told before the prompt at the turns pace (lock2's, 2026-11-25: the user's Ti4): dq0lookfar's game at the turns pace, typed once; the look at once's rest, its chunk grown for it, in the look's own answer with its lead-in (\"Peering on, ...\"), never after the prompt; each look's first letter and longest pause held to D17. " : '') + 'Dingus Quest Zero\'s look one way into new ground (the delays\' round, 2026-11-05): the first look ahead makes only the chunks the eyes reach past a glance\'s: none with a wall in the way (seed 3\'s five before, 78.5M cycles), the map drawn with the maker first (16.3M before), a row at a time (2026-11-17), a chunk the line ahead does reach made ahead of the eyes as the character listens (2026-11-17), and a look into a chunk not made typed the moment the character\'s there, the chunk grown for it; the user\'s D17 targets (each first letter within 720,000 cycles, a look\'s and the map\'s words with no pause longer than 1.79M), the game typed three times at different moments, the median of the three held; and once at the menacing pace, and once as the game is played (without the tests\' switches), each held',
    init: 't_rc', cycles: 4400e6,
    machine: { input: typed.map(([l, w]) => '\u0101' + '\u0100'.repeat(w) + l + '\r').join('') },
    expect: ['% echo $status'],
    start(m) {
      this.timer = dq0Timer(m);
      dq0Asks(m, [games.length]);               // (The game as played: its soft questions, if any, answered)
      const lbl = fs.readFileSync(path.join(OS, 'obj', 'games', 'dq0m', 'dq0m.lbl'), 'latin1');
      const sym = n => parseInt(new RegExp('^al ([0-9A-F]+) \\.' + n + '$', 'm').exec(lbl)[1], 16), make = sym('_make_chunk'), grow = sym('_grow'), reply = sym('_hub_reply');
      const ahK = sym('_ah_k'), ahF = sym('_ah_f'), nSn = sym('_nsn'), nCx = sym('_ncx'), nCy = sym('_ncy'), csp = sym('sp');
      const cpu = m.cpu, step = cpu.step.bind(cpu), made = this.made = [], grown = this.grown = [], growK = this.growK = [], asked = this.asked = [], put = this.put = {}, put2 = this.put2 = {};
      let inMake = null;                        // (A grow in a reader's make_chunk, before its reply: the look's own, its chunk's place
                                                //   (make_chunk's cx on the C stack, its cy in A and X); else one made ahead)
      cpu.step = v => {
        const pc = cpu.PC;
        if ((pc === make || pc === grow || pc === reply) && m.dq0 && m.dq0.bank && m.dq0.bank(0) && m.T === m.dq0.bank(0)[12 + 5]) {
          const R = m.taskRam[m.T], s = R[csp] | R[csp + 1] << 8;
          if (pc === make) { made.push(cpu.cyc); inMake = (R[s] | R[s + 1] << 8) + ',' + (cpu.A | cpu.X << 8); } else if (pc === reply) inMake = null; else if (inMake) asked.push({ t: cpu.cyc, k: inMake }); else { grown.push(cpu.cyc); growK.push({ t: cpu.cyc, k: (R[nCx] | R[nCx + 1] << 8) + ',' + (R[nCy] | R[nCy + 1] << 8) }); }   // (A grow ahead: its chunk, the maker's choice, ahead.c's)
        }
        return step(v);
      };
      // (The chunks the maker's made ahead and not finished, and the one it's making or chose last: ahead.c's ah_k, ah_f,
      // nsn, ncx and ncy, in its own RAM)
      const ahead = (h, sn) => {
        const r = m.taskRam[h[12 + 5]], u16 = o => r[o] | r[o + 1] << 8, s = new Set();
        for (let k = 0; k < 24; k++) if (r[ahF + k] & 0x80 && r[ahK + k * 5] === sn) s.add(u16(ahK + k * 5 + 1) + ',' + u16(ahK + k * 5 + 3));
        if (r[nSn] === sn) s.add(u16(nCx) + ',' + u16(nCy));
        return s;
      };
      // (The character put 4 squares from a chunk's edge, facing it, on a straight run of floor to it (5 squares of one
      // room or passage), the chunk past it not made and none in skip; its sight 0)
      const place = (h, L, into, g, skip) => {
        const sn = h[L.pcSn], S = stratumRec(m, sn), live = liveChunks(m, sn), TILE = 443, FACE = { E: 2, W: 6, N: 0, S: 4 };
        const open = (b, x, y) => { const t = b[TILE + y * 32 + x] & 15; return t === 1 || t === 4; };
        for (const k of Object.keys(live)) {
          const [cx, cy] = k.split(',').map(Number), b = live[k];
          const tries = [['E', 1, 0], ['W', -1, 0], ['S', 0, 1], ['N', 0, -1]];
          for (const [nm, dx, dy] of tries) {
            const to = (cx + dx) + ',' + (cy + dy);
            if (live[to] || skip.has(to) || cx + dx < 0 || cy + dy < 0 || (cx + dx + 1) * 32 > S.w || (cy + dy + 1) * 32 > S.h) continue;
            for (let o = 2; o < 30 && !into[g]; o++) {
              let run = true;
              for (let d = 0; d <= 4 && run; d++) { const x = dx ? (dx > 0 ? 31 - d : d) : o, y = dy ? (dy > 0 ? 31 - d : d) : o; run = open(b, x, y) && (b[1467 + y * 32 + x] === b[1467 + (dy ? (dy > 0 ? 31 : 0) : y) * 32 + (dx ? (dx > 0 ? 31 : 0) : x)]); }
              if (!run) continue;
              const x = S.x0 + cx * 32 + (dx ? (dx > 0 ? 27 : 4) : o), y = S.y0 + cy * 32 + (dy ? (dy > 0 ? 27 : 4) : o);
              h[L.pcX] = x & 255; h[L.pcX + 1] = x >> 8; h[L.pcY] = y & 255; h[L.pcY + 1] = y >> 8; h[L.pcFace] = FACE[nm];
              into[g] = { k, to, x, y, nm };
            }
          }
        }
      };
      // (As it listens; and as the look at once is typed, the chunk past the edge not made ahead either, nor being made,
      // its light poked to 12 squares: the passage lit past the edge, its rest's words "Peering on, ...", L8's)
      // (Its sight 0 at those Enters too: the referee's summary, hub.pcsum, its RS_SCENE SCN_HUB's)
      // (The listen's chunk none the maker has made ahead or is making, ahead's (even1's, 2026-11-25: the scene chose among
      // the chunks not made, one made ahead already among them, and the check below counted any grow begun in the pause:
      // one begun just before it, the map's timing or any other's, made it fail.  Now the chunk on the line ahead is one the
      // making ahead has yet to come to; and a chunk the maker was growing ahead as the listen began is its work meanwhile too,
      // busy: the maker, not the look, at work on the chunks round it, as the check means)
      const busy = (h, sn) => {                 // (The chunk the maker's growing ahead now, not made yet: its place, or null)
        const r = m.taskRam[h[12 + 5]], u16 = o => r[o] | r[o + 1] << 8, k = u16(nCx) + ',' + u16(nCy);
        for (let j = 0; j < 24; j++) if (r[ahF + j] & 0x80 && r[ahK + j * 5] === sn && u16(ahK + j * 5 + 1) + ',' + u16(ahK + j * 5 + 3) === k) return null;
        return r[nSn] === sn && growK.length && growK[growK.length - 1].k === k ? k : null;
      };
      dq0Scene(m, games.flatMap((x, g) => [{ g: g + 1, line: 'listen', n: 1, call: (h, L) => { place(h, L, put, g, ahead(h, h[L.pcSn])); if (put[g]) put[g].busy = busy(h, h[L.pcSn]); h[L.pcsum + L.sSight] = 0; } },
        { g: g + 1, line: 'look ahead', n: 4, call: (h, L) => { place(h, L, put2, g, new Set()); h[L.pcLight] = 12; h[L.pcsum + L.sSight] = 0; } }]));
    },
    check(m, out) {
      const f = [], notes = this.notes = [], E = this.timer.enters, within = (a, b) => this.made.filter(c => c >= a && c < b).length, T = dq0Turns(m);
      // (The look across's way on to the chunk not made told so far, its rest as the maker's made it: the user's, 2026-11-18;
      // nothing told contradicted, the rest's own words only what's new, in this dark passage none)
      const sofar = (m.out.match(/feet of it so far\./g) || []).length;
      notes.push('the way on told "so far" ' + sofar + ' times');
      if (!turns && sofar < games.length) f.push('the look across\'s way on to a chunk not made not told "so far" in each typing (' + sofar + ')');
      // (The look at once's rest, its light poked further, told after the prompt with its lead-in, "Peering on, down the
      // passage ...": the user's, 2026-11-19, L8; never its sentence without it)
      const p = dq0Prose(out), on = (p.match(/> Peering on, (down|through) /g) || []).length, bare = (p.match(/> Down the passage ahead you see \d+ feet of it\./g) || []).length;
      notes.push('the rest told with its lead-in ' + on + ' times, without it ' + bare);
      if (turns) {                             // (Ti4: in the look's own answer, before the prompt; none after it)
        const inside = (p.match(/[^>] Peering on, (down|through) /g) || []).length;
        notes.push("the rest told in the look's answer " + inside + ' times');
        if (on || bare || !inside) f.push("the look's rest at the turns pace: in its answer " + inside + ' times, after the prompt ' + (on + bare) + ' (Ti4: before the prompt)');
      } else if (!on || bare) f.push('the look\'s rest: with its lead-in ' + on + ' times, without it ' + bare);
      // (Each typing's answers, by its game's place among those typed; its chunks made by the Enters' cycles, each command's
      // the next typed with its words, the game's quit after its last)
      const runs = games.map((x, g) => {
        const r = this.timer.game(g, cmds), e = [];
        let i = -1;
        for (let k = 0; k <= g; k++) for (i++; i < E.length && !/^dq0 /.test(E[i].line); i++);
        for (const c of [...cmds, { line: 'quit' }]) { while (++i < E.length && E[i].line !== c.line); e.push(E[i] ? E[i].t : Infinity); }
        const at = k => e[k], ahead = within(at(0), at(1)), across = within(at(5), at(6)), grew = (l, a, b) => l.filter(c => c >= a && c < b).length;
        const by = (a, b) => this.asked.filter(c => c.t >= a && c.t < b).map(c => c.k);   // (The chunks grown for a reader's asking, their places)
        const before = grew(this.grown, at(4), at(5)), by1 = by(at(5), at(6));   // (Grown ahead as it listened; grown for the look's asking)
        notes.push('typing ' + (g + 1) + ': chunks made by the first look ahead ' + ahead + '; put: ' + JSON.stringify(this.put[g] || null) + '; chunks grown as it listened ' +
          before + ' (ahead of its eyes); chunks made by the look across ' + across + ', grown by it ' + by1.length + (by1.length ? ' (' + by1.join(' ') + ')' : ''));
        if (turns) return r;                   // (The turns pace: its chunks made as its looks need them, the rest's in the answer)
        if (ahead) f.push('typing ' + (g + 1) + ': the first look ahead, a wall in the way, made ' + ahead + ' chunks');
        if (!this.put[g]) f.push('typing ' + (g + 1) + ': no straight run to a chunk\'s edge in the scene');
        else if (!(before || this.put[g].busy) || by1.includes(this.put[g].to)) f.push('typing ' + (g + 1) + ': the chunk on the line ahead, ' + this.put[g].to + ', not made ahead as the character listened (grown then ' + before + ', under way as it began ' + this.put[g].busy + ', by the look ' + by1.join(' ') + ')');
        // (The look at once: put as it's typed where the line ahead reaches a chunk not made, nor made ahead, nor being
        // made; that chunk grown for its asking, the whole look one way made at once, no last look standing there)
        const once = within(at(6), at(7)), by2 = by(at(6), at(7));
        const lk = T.filter(t => t.line === 'look ahead')[4 * g + 3], v = lk ? dq0Ev(lk, 'E_VIEW', { why: 'V_LOOKED' }).length : 0;
        notes.push('typing ' + (g + 1) + ': put as the look at once is typed: ' + JSON.stringify(this.put2[g] || null) + '; chunks made by it ' + once + ', grown by it ' + by2.length + (by2.length ? ' (' + by2.join(' ') + ')' : '') + '; told in ' + v + ' part(s)');
        if (!this.put2[g]) f.push('typing ' + (g + 1) + ': no straight run to a chunk\'s edge, not made nor made ahead, for the look at once');
        else if (by2.includes(this.put2[g].to)) f.push('typing ' + (g + 1) + ': the look at once along a run to a chunk not made, ' + this.put2[g].to + ': grown for its asking, the look waiting on it (made ' + once + ', grown ' + by2.join(' ') + ')');
        return r;
      });
      // (Each command's first letter held to D17.first, a look's and the map's longest pause to D17.pause, by the median
      // of the typings; their wholes trends: tests/lib/trends.js, 2026-11-17, their budgets FIRST, MAP, ACROSS and
      // 1,200,000 before, then the looks' wholes held to 1.79M, their trends over it: not failed)
      for (const s of turns ? [''] : ['', ', menacing', ', played']) cmds.forEach((c, k) => {   // (The first three's median; the others their own)
        const r = runs.filter((x, n) => sfx[n] === s).map(x => x[k]), id = c.id + s;
        r.forEach((x, n) => { if (x.busy) f.push(id + ': typed in typing ' + (n + 1) + ' while the character was busy (its answer the game\'s time, not the command\'s)'); });
        dq0Held(this, f, notes, id, 'first letter', r.map(x => x.first), D17.first);
        if (c.read) {
          dq0Held(this, f, notes, id, 'longest pause', r.map(x => x.pause), D17.pause);
          notes.push(id + ': its longest pause where ' + r.map(x => JSON.stringify(x.pauseAt)).join(', '));
          dq0Held(this, f, notes, id, 'whole', r.map(x => x.whole), 0);
        }
      });
      return f;
    },
    sdcard: true
  };
}

// dq0lookkeys: a look one way's rest at the turns pace told the same whatever the keys (hold's, 2026-12-14: WORLD-MODEL.md's Ti4,
// "a look ahead's rest is told before the prompt"; the senses' look at the hub's ui_keys, dq0p.c's v_may): dq0lookrest's game,
// its look at once's scene for the first look ahead (put 4 squares from a chunk's edge, facing it, on a straight run of floor,
// the chunk past it not made nor made ahead, its light 12 squares, its sight 0), played five times, "listen" typed after the
// prompt in the first and in the look's answer in the others, its first key 0, 30,000, 90,000 and 130,000 cycles after "You peer
// ahead" is out: the rest ("Peering on, ...") told in the look's own answer, before the listen's, in each, and the five games'
// sentences the same, the line typed and its echo left out (the base's too: the rest's chunk made by the time its look runs)
const LOOK_KEYS_LAGS = [0, 30000, 90000, 130000];
function dq0LookKeysTest() {
  const pre = ['bind -a /sd/0/games /bin', 'hmchar -q -s 5 -u feudal -c hunter -o /ram/c.hm', 'echo b115200 >/dev/serctl'], game = 'dq0 -p t -s 3 -c /ram/c.hm -T';
  const N = LOOK_KEYS_LAGS.length + 1, lines = [...pre, ...Array.from({ length: N }, (x, g) => [game, 'look ahead', ...(g ? [] : ['listen']), 'quit']).flat(), 'echo $status'];
  return {
    name: 'dq0lookkeys', near: ['senses', 'time'], meaning: true, outfit: true,
    what: "Dingus Quest Zero's look one way's rest at the turns pace told the same whatever the keys (hold's, 2026-12-14: WORLD-MODEL.md's Ti4, \"a look ahead's rest is told before the prompt\"; the senses' look at the hub's ui_keys, dq0p.c's v_may, its rest's own chunk left out of its look while a line was begun, at every pace: at the turns pace now only the real paces'): dq0lookrest's game (seed 3, a hunter), its look at once's scene set for the first look ahead (put 4 squares from a chunk's edge, facing it, on a straight run of floor, the chunk past it not made nor made ahead, its light 12 squares, its sight 0), played five times, \"listen\" typed after the prompt in the first and in the look's answer in the others, its first key 0, 30,000, 90,000 and 130,000 cycles after \"You peer ahead\" is out: the look's rest (\"Peering on, ...\") told in its own answer, before the listen's, in each, and the five games' sentences the same, the line as it's typed and its echo left out.  (A look's rest is one of the kinds of news a line is typed at, Ti4's hold's; the base passes it too: here the rest's own chunk is made by the time its look runs, so v_may's keys aren't asked)",
    init: 't_rc', cycles: 3000e6,
    machine: { input: dq0Typed(lines) },
    start(m) {
      const a = m.acia, read = a.read, shown = a.shown, norm = x => x.replace(/\s+/g, ' ');
      let typed = '', g = -1, armed = false, story = '';
      a.read = (r, t) => {
        if (r === 0 && a.rdrf) {
          const c = a.rx;
          if (c === 13) { if (/^dq0 -p t/.test(typed)) ++g; if (typed === 'look ahead' && g >= 1 && g < N) { armed = true; story = ''; } typed = ''; }
          else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
        }
        return read(r, t);
      };
      a.shown = (v, t) => {
        shown(v, t);
        if (!armed) return;
        story = norm(story + (v < 0x20 ? ' ' : String.fromCharCode(v))).slice(-200);
        if (story.includes('You peer ahead')) {
          armed = false;                        // (Typed in the look's answer, its first key so many cycles after its first words)
          a.rxQueue.unshift(...'listen\r');
          a.rxDelay = Math.max(1, LOOK_KEYS_LAGS[g - 1]);
          a.promptFrom = -1;
        }
      };
      const lbl = fs.readFileSync(path.join(OS, 'obj', 'games', 'dq0m', 'dq0m.lbl'), 'latin1');
      const sym = n => parseInt(new RegExp('^al ([0-9A-F]+) \\.' + n + '$', 'm').exec(lbl)[1], 16);
      const ahK = sym('_ah_k'), ahF = sym('_ah_f'), nSn = sym('_nsn'), nCx = sym('_ncx'), nCy = sym('_ncy'), put = this.put = {};
      // (The chunks the maker's made ahead and not finished, and the one it's making or chose last: ahead.c's, its own RAM)
      const ahead = (h, sn) => {
        const r = m.taskRam[h[12 + 5]], u16 = o => r[o] | r[o + 1] << 8, s = new Set();
        for (let k = 0; k < 24; k++) if (r[ahF + k] & 0x80 && r[ahK + k * 5] === sn) s.add(u16(ahK + k * 5 + 1) + ',' + u16(ahK + k * 5 + 3));
        if (r[nSn] === sn) s.add(u16(nCx) + ',' + u16(nCy));
        return s;
      };
      // (dq0lookrest's: the character put 4 squares from a chunk's edge, facing it, on a straight run of floor to it, the
      // chunk past it not made and none in skip)
      const place = (h, L, g, skip) => {
        const sn = h[L.pcSn], S = stratumRec(m, sn), live = liveChunks(m, sn), TILE = 443, FACE = { E: 2, W: 6, N: 0, S: 4 };
        const open = (b, x, y) => { const t = b[TILE + y * 32 + x] & 15; return t === 1 || t === 4; };
        for (const k of Object.keys(live)) {
          const [cx, cy] = k.split(',').map(Number), b = live[k];
          for (const [nm, dx, dy] of [['E', 1, 0], ['W', -1, 0], ['S', 0, 1], ['N', 0, -1]]) {
            const to = (cx + dx) + ',' + (cy + dy);
            if (live[to] || skip.has(to) || cx + dx < 0 || cy + dy < 0 || (cx + dx + 1) * 32 > S.w || (cy + dy + 1) * 32 > S.h) continue;
            for (let o = 2; o < 30 && !put[g]; o++) {
              let run = true;
              for (let d = 0; d <= 4 && run; d++) { const x = dx ? (dx > 0 ? 31 - d : d) : o, y = dy ? (dy > 0 ? 31 - d : d) : o; run = open(b, x, y) && (b[1467 + y * 32 + x] === b[1467 + (dy ? (dy > 0 ? 31 : 0) : y) * 32 + (dx ? (dx > 0 ? 31 : 0) : x)]); }
              if (!run) continue;
              const x = S.x0 + cx * 32 + (dx ? (dx > 0 ? 27 : 4) : o), y = S.y0 + cy * 32 + (dy ? (dy > 0 ? 27 : 4) : o);
              h[L.pcX] = x & 255; h[L.pcX + 1] = x >> 8; h[L.pcY] = y & 255; h[L.pcY + 1] = y >> 8; h[L.pcFace] = FACE[nm];
              put[g] = { k, to, x, y, nm };
            }
          }
        }
      };
      dq0Scene(m, Array.from({ length: N }, (x, g) => ({ g: g + 1, line: 'look ahead', n: 1, call: (h, L) => { place(h, L, g, ahead(h, h[L.pcSn])); h[L.pcLight] = 12; h[L.pcsum + L.sSight] = 0; } })));
    },
    expect: ['% echo $status'],
    check(m, out) {
      const f = [], notes = this.notes = [], typing = /\x1b\[\d+;(?:1H\x1b\[K(?:\x1b\[\?25h)?|\d+H(?:\x1b\[K)?\x1b\[\?25h)[^\x1b\n]*/g;
      const s = dq0Prose(out.replace(typing, '')).replace(/> listen\b/g, ' '), gs = [];   // (The line, as it's drawn and as it's entered, left out)
      for (let i = s.indexOf('D I N G U S'); i >= 0; i = s.indexOf('D I N G U S', i + 1)) gs.push(i);
      if (gs.length !== N) return ['not ' + N + ' games: ' + gs.length];
      const game = k => { const t = s.slice(gs[k], k + 1 < gs.length ? gs[k + 1] : s.length); return t.slice(0, t.indexOf('> quit')); };
      const sents = t => t.replace(/ ?\.{3,}/g, ' ...').replace(/(?:\s+\.)+/g, ' ...').split(/(?<=[.!?:])\s+/).map(x => x.trim()).filter(Boolean);
      const g0 = sents(game(0));
      for (let k = 0; k < N; k++) {
        const t = game(k), at = k ? 'its line ' + LOOK_KEYS_LAGS[k - 1] + ' cycles after the look\'s first words' : 'its line after the prompt';
        const look = t.lastIndexOf('You peer ahead'), rest = t.indexOf('Peering on, ', look), heard = t.indexOf('You listen', look);
        notes.push('game ' + (k + 1) + ' (' + at + '): put ' + JSON.stringify((this.put || {})[k] || null));
        if (!this.put || !this.put[k]) f.push('game ' + (k + 1) + ': no straight run to a chunk\'s edge not made, the scene not set');
        if (look < 0 || rest < 0 || heard < 0 || rest > heard || / > Peering on, /.test(t)) f.push('game ' + (k + 1) + ' (' + at + '): the look\'s rest not told in its answer before the listen\'s (look ' + look + ', rest ' + rest + ', the listen\'s ' + heard + ')');
        if (!k) continue;
        const gk = sents(t);
        let i = 0;
        while (i < g0.length && i < gk.length && g0[i] === gk[i]) i++;
        if (i < g0.length || i < gk.length) f.push('game ' + (k + 1) + ' (' + at + ') not the first game\'s, from sentence ' + i + ': ' + JSON.stringify(g0.slice(i, i + 3)) + ' against ' + JSON.stringify(gk.slice(i, i + 3)));
      }
      return f;
    },
    sdcard: true
  };
}

// dq0looknear: a look one way tells what's near first and goes on as the rest is worked out (the user's, 2026-11-17: the D17
// targets rethought; HOUSE.md's looking one way), by the hub's events, the senses' two records (WAY_NEAR, its near part's;
// WAY_SEEN, the whole) and the words.  Seed 7's dark hall below the lit kitchen (dq0lookway's scene: the kitchen lit by its
// sconce's torch, its south door open, the passage straight down to the hall's north door, open), a character of Eyesight
// 10 (HarnMaster's sight 4: a glance's reach 12 squares, a look one way's 24), at the hall's far side, 15 squares from the
// kitchen's floor: "look north" tells what a glance has seen of the hall first (the table ahead to its left), the open door's
// way held back (the lit kitchen past a glance's reach, within a look one way's), then the kitchen through it and the iron pot
// on its floor as the far part's worked out, each told once; "look east" (turned first) at the hall's closed door, nothing
// past a glance's reach lit that way: the near part all of it, the far part the same (nothing more said)
function dq0LookNearTest() {
  const lines = ['bind -a /sd/0/games /bin', 'echo sky 0 >> /ram/s.sc', 'hmchar -q -s 5 -u feudal -c clothier -o /ram/c.hm', 'cp /ram/c.hm /ram/e.hm',
    'echo att eye 10 >> /ram/e.hm', 'dq0 -p t -s 7 -c /ram/e.hm -S /ram/s.sc', 'light the torch in the sconce', 'face north', 'open the door behind me', 's',
    'turn around', 'move south 4 squares', 'face north', 'look north', 'look east', 'quit', 'echo $status'];
  return {
    name: 'dq0looknear', meaning: true, near: ['senses', 'map'],
    what: 'Dingus Quest Zero\'s look one way telling what\'s near first (the user\'s, 2026-11-17: "a look tells what\'s near first and goes on as the rest is worked out"), by the hub\'s events, the senses\' two records and the words: at seed 7\'s dark hall below the lit kitchen (dq0lookway\'s scene), a character of Eyesight 10 (a glance\'s 12 squares, a look one way\'s 24) at the hall\'s far side: "look north" tells the hall\'s table first, the open door\'s way held back (the lit kitchen past a glance\'s reach), then the kitchen through it and its iron pot as the far part\'s worked out, each told once, two E_VIEW V_LOOKED; "look east" at the closed door, nothing lit that way past a glance: the near part all of it, the far part the same, nothing more said',
    init: 't_rc', cycles: 900e6,
    machine: { input: dq0Typed(lines) },
    expect: ['% echo $status'],
    check(m) {
      const T = dq0Turns(m), f = [], notes = this.notes = [], A = dq0Answers(m.out);
      const ln = T.of('look north'), le = T.of('look east'), txt = l => (A.find(x => x.cmd === l) || { text: '' }).text;
      const once = (t, s, what) => { const n = t.split(s).length - 1; if (n !== 1) f.push(what + ': told ' + n + ' times'); };
      for (const t of [ln, le]) {
        if (!t.after || !t.after.wayNear || !t.after.way) { f.push(t.line + ': not typed, or no record'); continue; }
        notes.push(t.line + ': ' + txt(t.line), t.line + ': near ' + JSON.stringify(t.after.wayNear) + '; whole ' + JSON.stringify(t.after.way));
        if (dq0Ev(t, 'E_VIEW', { why: 'V_LOOKED' }).length !== 2) f.push(t.line + ': not its near part and its far part told (' + dq0Evs(t) + ')');
        const n = t.after.wayNear, w = t.after.way;
        if (!n.valid || !(n.more & 1) || n.id !== w.id || !(w.more & 4)) f.push(t.line + ': not a near part and its far part of one look (near more ' + n.more + ' id ' + n.id + ', whole more ' + w.more + ' id ' + w.id + ')');
        once(txt(t.line), 'You peer ahead', t.line + ': its first words');
      }
      if (ln.after && ln.after.wayNear) {
        const n = ln.after.wayNear, w = ln.after.way, s = txt('look north');
        const nd = n.beyond.find(b => b.rel === 0 && b.noun === 'BN_OPEN'), wd = w.beyond.find(b => b.rel === 0 && b.noun === 'BN_OPEN');
        if (!nd || !nd.held) f.push('look north: the open door\'s way not held back in its near part: ' + JSON.stringify(n.beyond));
        if (!wd || wd.what !== 'WB_ROOM' || wd.kind !== 8 || !wd.lit) f.push('look north: the lit kitchen not seen through the door in its far part: ' + JSON.stringify(w.beyond));
        if (!n.items.some(i => i.name === 'table') || n.items.some(i => i.name === 'iron pot')) f.push('look north: its near part not the hall\'s table alone: ' + JSON.stringify(n.items));
        if (!w.items.some(i => i.name === 'iron pot') || (w.more & 8)) f.push('look north: its far part without the kitchen\'s pot, or the same as its near part');
        const t1 = s.search(/lies \([A-Z]\) a table\./), k = s.indexOf('Through the open door ahead you see into the kitchen, lit'), p = s.search(/On the floor ahead lies \([A-Z]\) /);
        if (t1 < 0 || k < 0 || p < 0 || !(t1 < k && k < p)) f.push('look north: not the table first, then the kitchen through the door, then what lies in it: ' + s);
        once(s, 'a table.', 'look north: the table');
        once(s, 'into the kitchen', 'look north: the kitchen');
      }
      if (le.after && le.after.wayNear) {
        const n = le.after.wayNear, w = le.after.way, s = txt('look east');
        dq0Need(f, le, 'E_VIEW', { why: 'V_FACING' }, 'look east: not turned first');
        if (!n.beyond.some(b => b.rel === 0 && b.noun === 'BN_DOOR' && b.what === 'WB_SHUT' && !b.held)) f.push('look east: the closed door not told in its near part: ' + JSON.stringify(n.beyond));
        if (!(w.more & 8)) f.push('look east: its far part not the same as its near part (more ' + w.more + ')');
        once(s, 'You can\'t see past the door ahead: it\'s closed.', 'look east: the door');
      }
      return f;
    },
    sdcard: true
  };
}

// dq0lookstir: a denizen's stir held through a look one way's two parts (the user's, 2026-11-18: "a denizen's stir is held
// until a look's far part is told: the look reads as one piece"; winbyte's, 2026-12-16: way.c's hold, the hub's ui_cmd as
// the near part's told, had copied its own byte, uc, with the hub's bank 0 in the window: bank 0's byte copied, the hold
// never set).  dq0looknear's scene (seed 7's dark hall below the lit kitchen, "look north": the hall's table first, then
// the kitchen through the open door and what lies in it) at the real paces, relaxed, normal and menacing, a lantern lit,
// a character of Eyesight 7 (the kitchen seen, the far part's look cheaper than Eyesight 10's: a theme of rats, none of
// whose lairs is placed near the hall at 7, one of them put out beside the character by the minute's wait and made an
// actor): a wait, every other denizen sent far off and that one put beside the character (to its left, watching it);
// "look north"'s first key changes its doing (the world's bodies' look: a stir,
// E_VIEW V_STIR, held as the line's typed, main.c's stir_held), the line's other keys held till the stir's posted (LS_HOLD
// at most), then let go.  The look's near part told, its far part a while after it (the senses' look twice as far, past a
// real quiet of the Enter's: news_wait's quarter second): the stir told after the far part, never between the two.  At
// the turns pace it's told at the answer's end anyway, base or not (events' E_READY: the scene at the turns pace, the
// stir held at the Enter and told after the far part both ways; winbyte's, 2026-12-16), not checked here.  The look's first letter and
// its longest pause held to the user's D17.
//
// dq0lookwhole (V.whole; farlook's, 2026-12-17: W17's look one way at high Eyesight into a lit room): the same scene, the
// character of Eyesight 18 (V.eye: a glance's reach at its cap, 9, from 18; a look one way's at WAY_R, 31, from 13), and
// a light's change posted as the look's first key's typed (E_LIGHT, as a torch going out elsewhere would: the last look
// no longer stands, so the look's worked out whole, not its near part told from the last and its far part after it):
// the far look's dearest, the whole of it in one pause (farlook's report: the worst case the rules allow, and why).  Told
// as the base told it, a whole look's order: the kitchen through the open door, then the hall's table, then what lies
// ahead; the stir after it all
const LS_LINES = ['light the lantern', 'light the torch in the sconce', 'face north', 'open the door behind me', 's', 'turn around', 'move south 4 squares',
  'face north', 'wait 1 minute', 'wait', 'look north'], LS_HOLD = 80e6, LS_AFTER = 300000;
function dq0LookStirTest(V = {}) {
  const pre = ['bind -a /sd/0/games /bin', 'echo b115200 >/dev/serctl', 'echo sky 0 >> /ram/s.sc', 'hmchar -q -s 5 -u feudal -c clothier -o /ram/c.hm',
    'cp /ram/c.hm /ram/e.hm', 'echo att eye ' + (V.eye || 7) + ' >> /ram/e.hm', 'mkdir /ram/g', "echo 'faction | Vermin | rat | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt", 'mkdir /ram/h', 'mkdir /ram/i',
    'cp /ram/g/theme.txt /ram/h/theme.txt', 'cp /ram/g/theme.txt /ram/i/theme.txt'];
  const lines = [...pre, ...KF_PACES.flatMap((p, i) => ['dq0 -p ' + p + ' -s 7 -c /ram/e.hm -S /ram/s.sc -k lantern -d ' + KF_DIRS[i][0], ...LS_LINES, 'quit']), 'echo $status'];
  return {
    name: V.name || 'dq0lookstir', meaning: true, near: ['senses', 'denizens', 'time'],
    what: V.what || 'Dingus Quest Zero\'s stir held through a look one way\'s two parts (the user\'s, 2026-11-18: "a denizen\'s stir is held until a look\'s far part is told: the look reads as one piece"; way.c\'s hold of the hub\'s ui_cmd, set at last by winbyte, 2026-12-16): dq0looknear\'s scene (seed 7\'s dark hall below the lit kitchen, a character of Eyesight 7 at the hall\'s far side, a lantern lit) at the relaxed, normal and menacing paces, one of a theme\'s rats put out beside the character, the rest far off; "look north"\'s first key changing its doing, a stir posted and held as the line\'s typed (its other keys held till it is); the look\'s near part (the hall\'s table) and its far part (the kitchen through the open door) told with the stir after both, never between them; the look\'s first letter and longest pause within the user\'s D17',
    init: 't_rc', cycles: 2400e6,
    machine: { input: dq0Typed(lines) },
    expect: ['% echo $status'],
    start(m) {
      this.timer = dq0Timer(m);
      const H = require('../../hubgen.js').load(), a = m.acia;
      const lbl = fs.readFileSync(path.join(OS, 'obj', 'games', 'dq0', 'dq0.lbl'), 'latin1'), lab = n => { const x = new RegExp('^al ([0-9A-F]+) \\._' + n + '$', 'm').exec(lbl); return x ? parseInt(x[1], 16) : -1; };
      const STIR = lab('stir_held'), TASK = H.off('struct hub', 'task'), UICMD = H.off('hub', 'ui_cmd'), S = this.S = { looks: [], k: [] };
      const ui = () => { const h = m.dq0 && m.dq0.bank(0), t = h ? h[TASK] : 0; return t && m.taskRam[t]; };
      const D = n => H.off('den', n), LR = n => H.off('lair', n), LAIR = H.off('pop', 'lair'), LSIZE = H.size('lair');
      const dlbl = fs.readFileSync(path.join(OS, 'obj', 'games', 'dq0d', 'dq0d.lbl'), 'latin1'), OWE = parseInt(/^al ([0-9A-F]+) \._owe$/m.exec(dlbl)[1], 16);
      dq0Scene(m, KF_PACES.flatMap((p, i) => {  // (The minute's wait's: one of the theme's rats, its lair not placed yet (none
        const near = { g: i + 1, line: 'wait 1 minute', n: 1 };   //   is near the hall at Eyesight 7), put out beside the
        near.call = (h, L) => {                 //   character to its left as the minds' s_place would put it, its lair
          const R = dq0Rec(m), w16 = (o, v) => { R.mem[o] = v & 255; R.mem[o + 1] = v >> 8 & 255; };   //   placed; made an
          const x = (h[L.pcX] | h[L.pcX + 1] << 8) - 1, y = h[L.pcY] | h[L.pcY + 1] << 8;   //   actor in the minute, the
          const j = [...Array(224).keys()].find(j => R.mem[R.at(j) + D('kind')] && !(R.mem[R.at(j) + D('flags')] & 7));   //   minds owing
          if (j === undefined) return;          //   the denizens near their enlisting as after a move (dq0d.c's owe,
          m.taskRam[h[TASK + H.tasks.indexOf('denizens')]][OWE] = 1;   //   enlist_near's: within ACT_R))
          const o = R.at(j), lid = R.mem[o + D('lid')] | R.mem[o + D('lid') + 1] << 8;
          R.mem[o + D('flags')] |= 1;           // (D_OUT)
          R.mem[o + D('sn')] = R.mem[o + D('lsn')] = h[L.pcSn];
          w16(o + D('x'), x); w16(o + D('y'), y); w16(o + D('hx'), x); w16(o + D('hy'), y);
          R.mem[o + D('lrx')] = R.mem[o + D('lry')] = 7;
          R.mem[o + D('face')] = 2;
          for (let b = 0; b < 4; b++) R.mem[o + D('ready') + b] = h[L.now + b];
          for (let l = 0; l < 64; l++) {        // (Its lair placed: s_place never moves it)
            const q = LAIR + l * LSIZE;
            if (R.mem[q + LR('kind')] && (R.mem[q + LR('id')] | R.mem[q + LR('id') + 1] << 8) === lid) R.mem[q + LR('flags')] |= 1;
          }
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
        };
        const s = { g: i + 1, line: 'wait', n: 1, beside: 6, set: { attitude: 3, doing: 0 } };
        s.call = (h, L, K, at) => { s.k = [...Array(L.nactors).keys()].find(k => h[at(k) + L.aState] && h[at(k) + L.aName]); S.k[i] = s.k; if (s.k !== undefined) dq0Alone(m, h, L, K, at, s.k); };
        // (The door's dart trap, slowlook's: thrown clear of (at one lag it felled the character, no kitchen to look into); a
        //   whole look's hits it lightly: hurt, its body's time is told each minute, once in the look's way, a pause past D17)
        const grade = V.whole ? 'fail' : 'pass', rig = [{ kind: 'TEST', a: 'P_DODGE_HAZARD', actor: -1, grade }];
        if (V.whole) rig.push({ kind: 'HARM', a: 'HC_STRIKE', uses: 1, faces: [1, 55, 1] });   // (Its harm the least, no black-out, not a leg: no fall)
        return [{ g: i + 1, line: 'open the door behind me', n: 1, rig }, near, s];
      }));
      if (V.whole) {                            // (The bodies' time, the world's minute's, begun: part tend's stub entered, none
        const bled = parseInt(/^al ([0-9A-F]+) \._bled$/m.exec(fs.readFileSync(path.join(OS, 'obj', 'games', 'dq0w', 'dq0w.lbl'), 'latin1'))[1], 16);
        const cpu = m.cpu, step = cpu.step.bind(cpu), W = TASK + H.tasks.indexOf('world');   //   from the look's Enter to its parts posted)
        cpu.step = v => {
          if (cpu.PC === bled && m.dq0 && m.dq0.bank(0) && m.T === m.dq0.bank(0)[W]) {
            S.bled = (S.bled || 0) + 1;
            // (From the line's being the UI's, its ui_cmd set: on the wire yet, the world can't know; and a task's turn on, the
            //   world perhaps put off the CPU between its look at ui_cmd and the call)
            if (cur && cur.enter && !cur.parts && cur.took && cpu.cyc - cur.took > 20000 * clockOf(m)) cur.bled = cpu.cyc - cur.enter;
          }
          return step(v);
        };
      }
      const read = a.read;                      // (dq0Scene's, the timer's under it)
      let typed = '', g = 0, n = 0, cur = null;
      a.read = (r, t) => {
        if (r === 0 && a.rdrf) {
          const c = a.rx;
          if (c === 13) {
            if (/^(?:\S*\/)?dq0 -p /.test(typed)) { g++; n = 0; } else n++;
            if (cur && !cur.enter) { cur.enter = a.rxAt; const u = ui(); cur.held = u && STIR >= 0 ? u[STIR] : -1; }
            typed = '';
          } else if (c >= 32 && c < 127) {
            if (!typed && g > 0 && n === LS_LINES.indexOf('look north') && m.dq0 && m.dq0.bank(0) && S.looks.length < g) {   // (Its look's first key:
              cur = { g, key: a.rxAt, pos: m.out.length, stirAt: 0 };                                                     //   the stir, the rest held)
              S.looks.push(cur);
              const k = S.k[g - 1];
              if (k !== undefined) {
                a.rxDelay = LS_HOLD;
                dq0SceneNow(m, (h, L, K, at) => { h[at(k) + L.aDoing] = K.DO_WATCH; h[L.denSeq] = h[L.denSeq] + 1 & 255; }, null, 'dq0lookstir\'s stir', false);
                if (V.whole) dq0SceneNow(m, (h, L, K, at, named, sc) => { sc.event(K.E_LIGHT, { a: h[L.pcSn], w1: 1, w2: 1 }); sc.due('burn'); }, null, 'dq0lookwhole\'s light', false);   // (A whole look:
              }                                         //   the last look gone)
            }
            typed += String.fromCharCode(c);
          }
        }
        return read(r, t);
      };
      m.dq0Watch = (k, off, v) => {             // (The world's ring: its stir posted, the bodies' look's E_VIEW V_STIR, the keys let go;
        const h = m.dq0 && m.dq0.bank(0), { L } = m.dq0.layout();   //   the look's two parts posted, E_VIEW V_LOOKED)
        if (cur && cur.enter && !cur.took && v && off === UICMD && h && m.sharedBanks()[k] === h) cur.took = m.cpu.cyc;
        if (!cur || !h || m.sharedBanks()[k] !== h || off !== L.eqHead) return;
        const q = L.eq + ((v - 1) & (L.eqSize - 1)) * L.msg;
        if (cur.enter && h[q] === H.C.E_VIEW && !h[q + 1] && h[q + L.mW1] === H.C.V_LOOKED && (cur.parts = cur.parts || []).length < 2) cur.parts.push(m.cpu.cyc - cur.enter);
        if (cur.enter || cur.stirAt) return;
        if (h[q] === H.C.E_VIEW && !h[q + 1] && h[q + L.mW1] === H.C.V_STIR) { cur.stirAt = m.cpu.cyc; if (a.rxDelay > LS_AFTER) a.rxDelay = LS_AFTER; }
      };
    },
    check(m) {
      const f = [], notes = this.notes = [], S = this.S;
      if (S.looks.length !== KF_PACES.length) f.push(S.looks.length + ' looks typed, not ' + KF_PACES.length);
      if (V.whole && !S.bled) f.push('the bodies\' time never told: its hold tests nothing');
      if (S.k.length !== KF_PACES.length || S.k.some(k => k === undefined)) f.push('no denizen to keep beside the character in each game: ' + JSON.stringify(S.k));
      S.looks.forEach((c, i) => {
        const id = KF_PACES_NAME[c.g - 1], next = S.looks[i + 1], p = dq0Prose(m.out.slice(c.pos, next ? next.pos : undefined));
        const st = p.search(/Something stirs/), t = p.search(/lies \([A-Z]\) a table\./), k = p.indexOf('Through the open door ahead you see');
        const o = Math.max(...[...p.slice(0, (p.indexOf('> quit') + 1 || p.length + 1) - 1).matchAll(/On the floor ahead lies \([A-Z]\) /g)].map(x => x.index), -1);   // (The answer's last: a thing a denizen dropped
                                                //   nearer than the table is told before it)
        notes.push(id + ': stir posted ' + (c.stirAt ? c.stirAt - c.key : 'never') + ' after the first key, held ' + c.held + ' at the Enter; the look\'s two parts posted ' + JSON.stringify(c.parts || []) + ' after it; table ' + t + ', stir ' + st + ', kitchen ' + k);
        if (!c.stirAt) f.push(id + ': no stir posted with the line\'s keys held (' + LS_HOLD + ' cycles)');
        if (c.held < 1) f.push(id + ': the stir not held as the look was entered (stir_held ' + c.held + '): the scene tests nothing');
        if (c.bled !== undefined) f.push(id + ': the bodies\' time begun ' + c.bled + ' cycles after the look\'s Enter, before its words (burn_run\'s BA_BODIES: it waits for them)');
        if (V.whole) {                          // (A whole look's order, as the base's: the kitchen, the table, what lies ahead)
          if (k < 0 || t < 0 || o < 0 || !(k < t && t < o)) f.push(id + ': not the kitchen through the door, then the table, then what lies ahead: ' + p.slice(0, 500));
          if (st >= 0 && o >= 0 && st < o) f.push(id + ': the stir told in the look: ' + p.slice(0, 500));
        } else if (t < 0 || k < 0 || t > k) f.push(id + ': not the table, then what\'s through the door: ' + p.slice(0, 500));
        if (st < 0) f.push(id + ': the stir not told: ' + p.slice(0, 500));
        else if (!V.whole && t >= 0 && k >= 0 && st > t && st < k) f.push(id + ': the stir told between the look\'s near part and its far part: ' + p.slice(Math.max(0, t - 40), k + 80));
      });
      for (let gi = 0; gi < KF_PACES.length; gi++) {   // (The look's first letter and its longest pause: the user's D17)
        const T = this.timer.game(gi, LS_LINES.map(l => ({ line: l, want: l === 'look north' ? 'You peer ahead' : '*' })));
        const lt = T[LS_LINES.indexOf('look north')], id = KF_PACES_NAME[gi] + ' look north';
        if (!lt || lt.first === null) { f.push(id + ': no answer found'); continue; }
        if (target(this, id + ': first letter', lt.first, D17.first)) f.push(id + ': its first letter ' + lt.first + ' cycles from Enter (the user\'s ' + D17.first + ')');
        if (target(this, id + ': pause', lt.pause, D17.pause)) f.push(id + ': a pause of ' + lt.pause + ' cycles in its words (the user\'s ' + D17.pause + ')');
        notes.push(id + ': first letter ' + lt.first + ', pause ' + lt.pause + ' from ' + lt.pauseFrom + ' (' + JSON.stringify(lt.pauseAt) + ')');
      }
      return f;
    },
    sdcard: true
  };
}

// dq0askheld: a soft question standing as other news of the long task comes (the delays' round, fight soak's seed 358, on the
// tree before it: "Keep waiting?", then more of its news, "go on" taken for a command held till the character was free, the
// world waiting on the answer: no prompt again, a true hang).  At seed 3 digging, "You're tiring.  Keep digging?", a light's
// burning low told (E_TASK's TE_LOW, put in the world's ring as the question's told); "yes" still its answer: on it goes, and the
// next question's "no" stops it, the prompt back
function dq0AskHeldTest() {
  const lines = ['bind -a /sd/0/games /bin', 'hmchar -q -s 5 -u feudal -c hunter -o /ram/c.hm', 'dq0 -p t -s 3 -c /ram/c.hm -k pick -T', 'dig down', 'yes', 'no', 'inventory', 'quit', 'echo $status'];
  return {
    name: 'dq0askheld', near: ['time'], asks: true,
    what: 'Dingus Quest Zero\'s soft question standing as other news of the long task comes (seed 358\'s hang in the fight soak, the delays\' round): a torch burning low told as "Keep digging?" waits; "yes" goes on with the dig, "no" stops it, the prompt back',
    init: 't_rc', cycles: 1200e6,
    machine: { input: lines.map(l => '\u0101' + l + '\r').join('') },
    expect: ['% echo $status', 'You carry'],
    start(m) {
      dq0OnWords(m, [{ g: 1, line: 'dig down', n: 1, words: 'Keep digging?', call: () => dq0SceneNow(m, (h, L, K, at, named, sc) => {   // (A scene's: the world's
        //   ring, an event it posts as its own (sc.event, SO_EVENT): its bytes whole before the head moves.  A poke of the ring's
        //   head and its slot, two writes, was lost where the world was put off the CPU between them and the UI read the slot
        //   empty: at 91 bytes of filler at lag 0 (one15's), the base's at lag 1,000, one15c's)
        sc.event(K.E_TASK, { w1: K.TE_LOW, b: K.KI_TORCH });   // (Its light's kind, as the world's own TE_LOW names it, dq0w.c's evb: "Your is burning low." without)
        m.poked = true;
      }, null, 'dq0askheld\'s light burning low') }]);
    },
    check(m, out) {
      const f = [];
      if (!m.poked) f.push('the question never asked');
      if (!/low/.test(dq0Story(out))) f.push('its news not told');
      else if (!/Your torch is burning low\./.test(dq0Story(out))) f.push('its news told without its light: ' + (/Your[^.]*burning low\./.exec(dq0Story(out)) || [''])[0]);
      return f;
    },
    sdcard: true
  };
}

// dq0restbusy: an eight-hour rest near hostile folk it can't reach or that lie in wait (the delays' round, fight soak's seeds 326 and
// 136 on the tree before it: "hung" after "rest", none hung: robbers lying in wait a second at a time, or a hunter stuck on a scent
// asking each second, 93,000 and 440,000 cycles a time, kept the rest to ten-second slices, 4.9G cycles of it, 23 minutes on the
// board).  At the turns pace (a long wait's the same at the real paces), dq0lurk's bandits about in the dark: its cycles a minute
// of game time within budget.  Since 2026-11-06 (the user's: robbers come and rob a resting character) none lies in wait for one
// at rest, and those that reach it rob it: the scene a sleep, the character's Awareness 5, so one robs it unawares and it sleeps
// on, the rest of the band about it (an awake rest's seen them coming in the cell's light, and stopped, a third of a minute in)
function dq0RestBusyTest() {
  // (Cycles a game minute of the rest: 1.63M or 2.87M, by the power-up; more than 16M before, a game not over in 8,000M;
  // its budget 3,400,000 a trend since 2026-11-17: tests/lib/trends.js, a rise of more than 5% said, not failed)
  const lines = ['bind -a /sd/0/games /bin', 'echo sky 0 >> /ram/s.sc', 'hmchar -q -s 23 -u feudal -c hunter -o /ram/c.hm', 'echo ml awa 5 >> /ram/c.hm', 'mkdir /ram/g', 'echo hour 128 >> /ram/s.sc', "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | h | -' > /ram/g/theme.txt",
    'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc', 'douse the torch', 'wait', 'wait', 'wait', 'sleep', 'quit', 'echo $status'];
  return {
    name: 'dq0restbusy', near: ['time', 'denizens'], initiative: true,
    what: 'Dingus Quest Zero\'s long rest with hostile folk about that lie in wait or can\'t reach it (seeds 326 and 136 of the fight soak, the delays\' round): robbers about in the dark as an eight-hour sleep goes (since 2026-11-06 one comes and robs it unawares, and it sleeps on): thirty times the while between their decisions, its cycles a game minute within budget',
    init: 't_rc', cycles: 3000e6,
    machine: { input: lines.map(l => '\u0101' + l + '\r').join('') },
    expect: ['% echo $status'],
    start(m) {
      const a = m.acia, read = a.read, R = this.R = {}, cpu = m.cpu;
      let cur = '';
      a.read = (r, c) => {
        if (r === 0 && a.rdrf) {
          const ch = a.rx;
          if (ch === 13) {
            const h = m.dq0 && m.dq0.bank && m.dq0.bank(0);
            if (h && h[0] === 0x44) { const { L } = m.dq0.layout(), now = h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16; if (cur === 'sleep') { R.t0 = cpu.cyc; R.n0 = now; } if (cur === 'quit') { R.t1 = cpu.cyc; R.n1 = now; } }
            cur = '';
          } else if (ch >= 32 && ch < 127) cur += String.fromCharCode(ch);
        }
        return read(r, c);
      };
    },
    check() {
      const f = [], notes = this.notes = [], R = this.R, mins = (R.n1 - R.n0) / 600, per = (R.t1 - R.t0) / (mins || 1);
      notes.push('the rest: ' + Math.round(R.t1 - R.t0) + ' cycles, ' + mins.toFixed(1) + ' game minutes, ' + Math.round(per) + ' cycles a minute');
      if (!isFinite(per) || !(mins > 0)) f.push('the rest not timed: ' + Math.round(per) + ' cycles a game minute');
      const tn = trend(this, 'cycles a game minute of the rest', per);
      if (tn) notes.push(tn);
      return f;
    },
    sdcard: true
  };
}

module.exports = {
  tests: [
    {
      // (The by-seed sky left on since 2026-11-03: it passes with it, its step's cost budget measured with the sky's looks)
      name: 'dq0traces', meaning: true, what: 'Dingus Quest Zero\'s traces on the floor (slice 4.1, DUNGEON.md\'s traces on the floor, HOUSE.md\'s light and traces; the user\'s, 2026-10-16 and 21), by the world\'s reply (the UI bank\'s tread), its words and the denizens\' bodies: at seed 3 by the way down (a flagged cell, the stratum\'s dust deep), the floor examined (no test), the character\'s own prints read back after a walk across the room and back (its trodden dust; Tracking 80, its own bare feet), the giant rats\' tracks a while on (small clawed feet), their musky smell sniffed, the smoke its torch left on its trail smelt once it\'s put out and gone three hours on (a scent fading with time: its strength halving as its age doubles); a game kept (dq0 -d), its prints in the save folder\'s region file (trSXXYY.dat) and read back as it\'s carried on; a step\'s cost within its budget; at seed 4 with a cult in the theme, its lair\'s floor swept clean, no tracks there (dq0scent: the denizens following a scent)',
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['echo ml trk 80 >> /ram/c.hm', 'echo ml awa 80 >> /ram/c.hm',
        'dq0 -p t -s 3 -c /ram/c.hm -T', 'examine the floor', 'e', 'w', 'examine the floor', 'track', 'wait 5 minutes', 'track', 'sniff',
        'douse the torch', 'sniff', 'wait 3 hours', 'sniff', 'quit', 'dq0 -p t -s 3 -c /ram/c.hm -T -d /ram/kept', 'e', 'w', 'quit',
        'ls /ram/kept/d1', 'dq0 -d /ram/kept', 'examine the floor', 'quit',
        'mkdir /ram/g', "echo 'faction | Cult | cultist | 0-0 | 90 | priest | 0 | i | -' > /ram/g/theme.txt", 'dq0 -p t -s 4 -c /ram/c.hm -T -d /ram/g',
        'examine the floor', 'track', 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], rd = t => (t.after && t.after.tread) || {};
        const has = (t, k) => (rd(t).trails || []).some(e => e.kind === k);
        const x0 = T.of('examine the floor'), r0 = rd(x0);
        if (r0.how !== 'TRC_FLOOR' || r0.result !== 'TRR_OK' || r0.floor !== 'MAT_FLAGS' || r0.dust < 3 || !/^The floor here is flagged, (grey|deep) /.test(r0.text || ''))
          f.push('the floor examined: ' + JSON.stringify(r0));
        if (x0.after && x0.at && x0.after.now - x0.at.now !== 50) f.push('the floor examined in ' + (x0.after.now - x0.at.now) + ' tenths, not 50');
        const x1 = T.of('examine the floor', x0.k + 1), tr1 = T.after(x1, 'track'), r1 = rd(tr1);
        if (!rd(x1).trod || !/It's been trodden/.test(rd(x1).text || '')) f.push('its own walk not seen in the dust: ' + JSON.stringify(rd(x1)));
        if (!has(tr1, 0) || (r1.grade > 0 && !/your own/.test(r1.text || ''))) f.push('its own prints not read back: ' + JSON.stringify(r1));
        if (!tr1.replies.some(r => /^slot/.test(r.req) && r.a === m.dq0.layout().K.P_TRACK)) f.push('no Tracking test asked: ' + JSON.stringify(tr1.replies.map(r => [r.req, r.kind, r.a])));
        if (tr1.after && tr1.at && tr1.after.now - tr1.at.now !== 600) f.push('a track in ' + (tr1.after.now - tr1.at.now) + ' tenths, not a minute');
        const tr2 = T.after(tr1, 'track'), r2 = rd(tr2), rat = (rd(tr2).trails || []).find(e => e.kind === 1);
        if (!rat || rat.name !== 'giant rat' || rat.what !== 'small clawed feet' || (r2.grade > 0 && !/giant rat/.test(r2.text || ''))) f.push('the rats\' tracks not read: ' + JSON.stringify(r2));
        const sn = T.after(tr2, 'sniff'), rs = rd(sn), musk = (rs.trails || []).find(e => e.kind === 1);
        if (rs.how !== 'TRC_SMELL' || (rs.grade !== -2 && (!musk || musk.what !== 'a musky smell' || !/musky smell/i.test(rs.text || '')))) f.push('the rats\' smell not smelt: ' + JSON.stringify(rs));
        const s1 = T.after(sn, 'sniff'), s2 = T.after(s1, 'sniff');
        if (rd(s1).grade !== -2 && (!rd(s1).smoke || !/smoke/.test(rd(s1).text || ''))) f.push('its torch\'s smoke not smelt on its trail, put out: ' + JSON.stringify(rd(s1)));
        if (rd(s2).smoke) f.push('its torch\'s smoke still smelt three hours on: ' + JSON.stringify(rd(s2)));
        const e = T.of('w'), sq = e.at && e.after ? Math.abs(e.after.pc.x - e.at.pc.x) + Math.abs(e.after.pc.y - e.at.pc.y) : 0;
        const per = sq ? (e.after.cyc - e.at.cyc) / sq : Infinity;
        this.notes = ['a step\'s cost ' + Math.round(per) + ' cycles (' + sq + ' squares walked)'];
        if (!isFinite(per)) f.push(this.notes[0]);
        const tn = trend(this, 'a step\'s cost', per);
        if (tn) this.notes.push(tn);
        const k0 = T.of('dq0 -d /ram/kept'), kx = T.after(k0, 'examine the floor');
        if (!/tr0[0-9a-f]{4}\.da[t12]/.test(out)) f.push('no traces\' region file in the save folder');
        if (!rd(kx).trod) f.push('the game carried on, its walk\'s prints not read back from the save: ' + JSON.stringify(rd(kx)));
        const c0 = T.of('dq0 -p t -s 4 -c /ram/c.hm -T -d /ram/g'), cx = T.after(c0, 'examine the floor'), ct = T.after(cx, 'track');
        if (rd(cx).dust !== 7 || !/swept clean/.test(rd(cx).text || '')) f.push('the cult\'s lair\'s floor not swept clean: ' + JSON.stringify(rd(cx)));
        if ((rd(ct).trails || []).length) f.push('tracks read on a swept floor: ' + JSON.stringify(rd(ct)));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0scent', what: 'Dingus Quest Zero\'s denizens following a scent (slice 4.1, DENIZENS.md\'s a scent followed; the user\'s, 2026-10-21: keen noses follow a scent far longer than an hour), by their bodies: at seed 3 with the hand-written theme\'s hostile giant rats (a keen nose, 7: K_NOSE), the scene set (2026-11-03: the dice no longer fall on one; dq0Poke\'s): the rats held in the room, beside the squares the character walks, as it goes out through the doorway and round the corner along the passage west, there its torch put out, still there five minutes: the rats let go come after it through the doorway along the squares it walked (the world\'s journal of its squares, its store\'s older trail: from the room none of them can see it in the dark, nor go straight at it through the wall), two of them on the passage within four squares of it before the end (before the traces, they went back to the room and their lair); and the same walk with the rats held at the room\'s far end, none beside a square of its trail: there they stay, five minutes on (their noses its trail\'s, no sound or sight of it fetching them) (Club 60 in its file: its fights with them not the end of it)',
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'cp /sd/0/games/lib/dq0/inhabit.txt /ram/g/theme.txt', 'echo ml clu 60 >> /ram/c.hm',
        'mkdir /ram/h', 'cp /ram/g/theme.txt /ram/h/theme.txt',
        'dq0 -p t -s 3 -c /ram/c.hm -T -d /ram/g', 'step west', 's', 'go west', 'go west', 'douse the lit torch', ...Array(5).fill('wait 1 minute'), 'quit',
        'dq0 -p t -s 3 -c /ram/c.hm -T -d /ram/h', 'step west', 's', 'go west', 'go west', 'douse the lit torch', ...Array(5).fill('wait 1 minute'), 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      // (op2b's, 2026-11-21: the rats' store sniffs tested now, the character's sniff's test, three seconds each; the first on
      // its trail come on and fight it within one minute's wait.  Its pin, -R 3, gone with dice2's keyed dice, 2026-11-24: the
      // rats' bites rigged to miss (their d100 a marginal failure; the character's blows as they fall), so it isn't felled (felled,
      // they roam): the first down in the passage, the rats behind still coming on along its trail)
      start(m) {      // (The scene set, 2026-11-03: the rats put in the room and held, till it's round the corner, then on its trail)
        const hold = (h, L) => { const now = h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16, t = now + 900; for (let k = 0; k < L.nactors; k++) { const o = L.actor + k * L.actorSize + L.aReady; if (h[L.actor + k * L.actorSize + L.aName]) { h[o] = t & 255; h[o + 1] = t >> 8 & 255; h[o + 2] = t >> 16 & 255; h[o + 3] = 0; } } };
        const room = sq => (h, L) => { const R = dq0Rec(m); let n = 0; for (let k = 0; k < L.nactors; k++) if (h[L.actor + k * L.actorSize + L.aName]) { const a = L.actor + k * L.actorSize, o = R.at(h[a + L.aDen]), [x, y] = sq[n++ & 3]; h[a + L.aX] = R.mem[o + R.X] = x & 255; h[a + L.aX + 1] = R.mem[o + R.X + 1] = x >> 8; h[a + L.aY] = R.mem[o + R.Y] = y & 255; h[a + L.aY + 1] = R.mem[o + R.Y + 1] = y >> 8; } h[L.denSeq] = h[L.denSeq] + 1 & 255; hold(h, L); };
        const held = g => [{ g, line: 'douse the lit torch', n: 1, call: hold }, { g, line: 's', n: 1, call: hold }, { g, line: 'go west', n: 1, call: hold }, { g, line: 'go west', n: 2, call: hold }];
        dq0Scene(m, [{ g: 1, line: 'step west', n: 1, call: room([[32722, 32721], [32722, 32722], [32721, 32721], [32721, 32722]]) }, ...held(1),     // (Beside its trail)
          { g: 1, line: 'wait 1 minute', n: 1, rig: [{ kind: 'ATTACK', actor: -1, faces: [] }, { kind: 'ATTACK', faces: [99] }] },   // (Its fight's dice: above)
          { g: 2, line: 'step west', n: 1, call: room([[32719, 32721], [32720, 32721], [32719, 32722], [32720, 32722]]) }, ...held(2)]);              // (Not)
      },
      check(m) {
        const T = dq0Turns(m), f = [];
        const h0 = T.of('dq0 -p t -s 3 -c /ram/c.hm -T -d /ram/g'), waits = T.filter(t => t.k > h0.k && t.line === 'wait 1 minute'), w = waits.slice(0, 5), w1 = waits.slice(5), end = w.length ? w[w.length - 1].after : null;
        if (!end) return f.concat(['the hostile rats\' game not played']);
        // (The passage it walked, west along its row from the doorway, to the corner and round it: the map's, seed 3's)
        const walked = a => a.y === 32724 && a.x >= 32715 && a.x <= 32723;
        const nearAt = e => e.actors.filter(a => a.state && a.name === 'giant rat' && a.attitude === 'AT_HOSTILE' && a.doing !== 'DO_DOWN' &&
          Math.max(Math.abs(a.x - e.pc.x), Math.abs(a.y - e.pc.y)) <= 4 && walked(a));
        const near = w.map(t => t.at ? nearAt(t.at) : []).concat([nearAt(end)]).reduce((b, n) => n.length > b.length ? n : b, []);   // (As they come up; a fight may scatter them after)
        if (end.pc.light) f.push('the character not in the dark');
        // (Slices 4.5 and 4.6: the rats on its scent stalk it, their Stealth tested, the denizens' slot's, their steps
        // the quieter; every sound's way from the character to a rat no shorter than the line, round the corner longer)
        const g = m.dq0.games[0] || { replies: [], dens: [] }, rs = g.replies.filter(r => r.req === 'dsense' && r.cost !== 255 && !r.whom);   // (The character the target: another actor's noise heard along the line, gw2's)
        if (!g.replies.some(r => r.req === 'dslot' && r.kind === m.dq0.layout().K.RS_TEST && r.a === 4 && r.actor)) f.push("no rat's Stealth tested, stalking");
        if (!g.dens.some(e => e.kind === 'E_DEN' && e.de === 'DE_MOVED' && e.b === 0)) f.push("no rat's step silent, stalking");
        const short = rs.filter(r => r.cost < Math.max(Math.abs(r.x - r.pc.x), Math.abs(r.y - r.pc.y)));
        if (short.length) f.push("a sound's way shorter than the line: " + JSON.stringify(short[0]));
        if (!rs.some(r => r.cost > Math.max(Math.abs(r.x - r.pc.x), Math.abs(r.y - r.pc.y)))) f.push('no sound round the corner, the long way');
        if (near.length < 2) f.push('the rats not come after it along the passage: the character at ' + end.pc.x + ',' + end.pc.y + ', the rats ' + JSON.stringify(end.actors.map(a => [a.x, a.y, a.doing])));
        if (!w.some(t => t.at && t.at.actors.concat(t.after ? t.after.actors : []).some(a => a.name === 'giant rat' && a.doing === 'DO_COMING' && walked(a)))) f.push('no rat coming on along the passage (DO_COMING): ' + JSON.stringify(end.actors.map(a => [a.x, a.y, a.doing])));
        // (Held where no square of its trail's beside them: still in the room, its trail their way out)
        if (w1.length !== 5 || !w1.every(t => t.after)) f.push('the second game not played');
        else {
          const out = w1.flatMap(t => t.after.actors).filter(a => a.name === 'giant rat' && (a.y > 32722 || a.x > 32721));
          if (out.length) f.push('rats with no trail beside them come out all the same: ' + JSON.stringify(out.map(a => [a.x, a.y, a.doing])));
        }
        return f;
      },
      sdcard: true
    },
    {
      // (dq0journalclr: trailclr's, 2026-12-17, W17's first item: the traces' journal's counts (TJ_AT's n and pn, in the
      // denizens' bank) were read before anything wrote them: hub_create cleared the shared records' banks from the senses'
      // on, not the denizens' bank below them, so a game began with whatever the board's RAM, or the game before it, left
      // there: its first take-in put up to 128 passings never made in the traces' store, and a hunter by smell sniffed
      // them.  Seeded here as the board's RAM might hold it (JC_*), then a second game on the same banks, the first's
      // journal left in them)
      name: 'dq0journalclr', near: ['senses', 'denizens'], what: 'Dingus Quest Zero\'s traces\' journal begun empty with each game (slice 4.1\'s journal; W17\'s first item, trailclr\'s, 2026-12-17: the UI\'s hub_create clears the denizens\' bank as it clears the shared records\' banks): at seed 3 with the hand-written theme\'s hostile giant rats (dq0scent\'s scene), the journal seeded as the UI first reaches its bank, as the board\'s RAM might hold it (its counts 257; a kobold\'s passings on the first room\'s squares; the character\'s, a trail from the room\'s far end out of its doorway and along the passage west, all at time 0): as the first line is typed, the journal\'s counts the game\'s own (the character\'s none) and the traces\' store after its first take-in holding no kobold\'s trace and none of the character\'s; the rats held at the room\'s far end, the character gone round the corner in the dark and five minutes waited: none of them come out (no real trail beside them, the seeded one never theirs to follow); then a second game on the same banks, the first\'s journal left in them: as its first line is typed, its counts its own and its store holding none of the first game\'s passings',
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'cp /sd/0/games/lib/dq0/inhabit.txt /ram/g/theme.txt', 'echo ml clu 60 >> /ram/c.hm',
        'dq0 -p t -s 3 -c /ram/c.hm -T -d /ram/g', 'step west', 's', 'go west', 'go west', 'douse the lit torch', ...Array(5).fill('wait 1 minute'), 'quit',
        'dq0 -p t -s 3 -c /ram/c.hm -T', 'quit', 'echo $status'] })), bankFill: jcSeed },
      start(m) {      // (The seed's hook, the store read at each game's first line, and dq0scent's second scene: the rats at the far end, held)
        JC.m = m; JC.seeded = null;
        JC.cur = parseInt(/^al ([0-9A-F]+) \._hub_cur$/m.exec(fs.readFileSync(path.join(OS, 'obj', 'games', 'dq0', 'dq0.lbl'), 'latin1'))[1], 16);
        this.jc = { stores: [] };
        const a = m.acia, read = a.read;
        let typed = '', last = '';
        a.read = (r, t) => {                    // (At each game's first line's first key: the store as its first take-in left it)
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) { last = typed; typed = ''; }
            else if (c >= 32 && c < 127) {
              if (!typed && /^dq0 /.test(last) && this.jc.stores.length < 2) { try { this.jc.stores.push(jcStore(m)); } catch (e) { this.jc.stores.push({ err: e.message }); } }
              typed += String.fromCharCode(c);
            }
          }
          return read(r, t);
        };
        const hold = (h, L) => { const now = h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16, t = now + 900; for (let k = 0; k < L.nactors; k++) { const o = L.actor + k * L.actorSize + L.aReady; if (h[L.actor + k * L.actorSize + L.aName]) { h[o] = t & 255; h[o + 1] = t >> 8 & 255; h[o + 2] = t >> 16 & 255; h[o + 3] = 0; } } };
        const room = sq => (h, L) => { const R = dq0Rec(m); let n = 0; for (let k = 0; k < L.nactors; k++) if (h[L.actor + k * L.actorSize + L.aName]) { const a = L.actor + k * L.actorSize, o = R.at(h[a + L.aDen]), [x, y] = sq[n++ & 3]; h[a + L.aX] = R.mem[o + R.X] = x & 255; h[a + L.aX + 1] = R.mem[o + R.X + 1] = x >> 8; h[a + L.aY] = R.mem[o + R.Y] = y & 255; h[a + L.aY + 1] = R.mem[o + R.Y + 1] = y >> 8; } h[L.denSeq] = h[L.denSeq] + 1 & 255; hold(h, L); };
        dq0Scene(m, [{ g: 1, line: 'step west', n: 1, call: room([[32719, 32721], [32720, 32721], [32719, 32722], [32720, 32722]]) },
          ...['douse the lit torch', 's', 'go west'].map(line => ({ g: 1, line, n: 1, call: hold })), { g: 1, line: 'go west', n: 2, call: hold }]);
      },
      expect: ['% echo $status'],
      check(m) {
        const T = dq0Turns(m), f = [], jc = this.jc || { stores: [] };
        if (!JC.seeded) return ['the denizens\' bank not seeded as the UI first reached it'];
        const g1 = T.of('dq0 -p t -s 3 -c /ram/c.hm -T -d /ram/g'), g2 = T.of('dq0 -p t -s 3 -c /ram/c.hm -T');
        this.notes = ['the denizens\' bank (shared bank ' + JC.seeded.k + ') seeded: the journal\'s counts ' + JC.seeded.n + ', its rings\' passings'];
        [['the first game', g1, 'step west'], ['the second game', g2, 'quit']].forEach(([name, g, line], i) => {
          const s = jc.stores[i], l = g ? T.of(line, g.k) : null, j = l && l.at && l.at.journal;
          if (!j) f.push(name + ': its first line\'s journal not read');
          else if (j.pn !== 0 || j.n >= JC_COUNT) f.push(name + ': its journal\'s counts not its own as its first line is typed: ' + j.n + ', ' + j.pn);
          if (!s || s.err) { f.push(name + ': the traces\' store not read as its first line was typed' + (s ? ': ' + s.err : '')); return; }
          const kob = s.recs.filter(r => r.k === JC_KOBOLD), pc = s.recs.filter(r => r.k === 0);
          if (kob.length) f.push(name + ': a kobold\'s traces, never made, in the store after its first take-in: ' + JSON.stringify(kob.slice(0, 4)));
          if (pc.length) f.push(name + ': the character\'s traces in the store before it has moved: ' + JSON.stringify(pc.slice(0, 4)));
          this.notes.push(name + ': the store after its first take-in ' + s.recs.length + ' records, its journal taken in to ' + s.jn + ' and ' + s.jpn);
        });
        const w = T.filter(t => g1 && t.k > g1.k && t.line === 'wait 1 minute').slice(0, 5);
        if (w.length !== 5 || !w.every(t => t.after)) f.push('the first game\'s waits not played');
        else {
          const out = w.flatMap(t => t.after.actors).filter(a => a.name === 'giant rat' && (a.y > 32722 || a.x > 32721));
          if (out.length) f.push('rats held where no real trail is beside them come out (the seeded one followed): ' + JSON.stringify(out.map(a => [a.x, a.y, a.doing])));
        }
        return f;
      },
      sdcard: true
    },

    {
      name: 'dq0pose', meaning: true, what: 'Dingus Quest Zero\'s body positions (slice 4.6, HOUSE.md\'s body position, for review), by the hub\'s state and the words: at seed 3 by the way down the character crouches ("You crouch.", a second, the status line\'s CROUCHED), is told it\'s crouching already, kneels (the grammar\'s "kneel", the UI\'s by the word), sits, stands ("You get to your feet."), is told it\'s on its feet already, lies down, gets up (the book\'s Rise), crouches and steps forward crouched (a low walk: still crouched, a slow walk\'s pace), sits and steps forward (up first, a moment: "You get to your feet.", standing after)',
      init: 't_rc', cycles: 560e6,   // (400e6 till 2026-10-30: 398.6M with the answers' work, the budget some 10% over it)
      machine: { input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 3 -c /ram/c.hm -T', 'crouch', 'crouch', 'kneel',
        'sit', 'stand', 'stand', 'lie down', 'get up', 'crouch', 'step forward', 'sit', 'step forward', 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], o = dq0Story(out), at = l => T.of(l), pos = t => t.after ? t.after.pc.pos : -1;
        const want = [['crouch', 2], ['kneel', 3], ['sit', 4], ['stand', 0], ['lie down', 1], ['get up', 0]];
        for (const [l, p] of want) if (pos(at(l)) !== p) f.push(l + ': the position ' + pos(at(l)) + ', not ' + p);
        const c2 = T.of('crouch', at('crouch').k + 1), s2 = T.of('stand', at('stand').k + 1), c3 = T.of('crouch', at('get up').k);
        if (pos(c2) !== 2) f.push('crouch again: not crouching');
        if (pos(s2) !== 0) f.push('stand again: not standing');
        const st1 = T.of('step forward', c3.k), si2 = T.of('sit', st1.k), st2 = T.of('step forward', si2.k);
        if (pos(st1) !== 2) f.push('a step crouched: not crouching after it (' + pos(st1) + ')');
        if (st1.after && st1.at && st1.after.pc.x === st1.at.pc.x && st1.after.pc.y === st1.at.pc.y) f.push('a step crouched: no step');
        if (pos(st2) !== 0) f.push('a step sitting: not standing after it (' + pos(st2) + ')');
        if (at('crouch').after && at('crouch').at && at('crouch').after.now - at('crouch').at.now < 10) f.push('crouching took no time');
        for (const w of ['You crouch.', 'You are crouching already.', 'You kneel.', 'You sit down.', 'You get to your feet.',
          'You are on your feet already.', 'You lie down.'])
          if (!o.includes(w)) f.push('not said: ' + w);
        if (!out.includes('CROUCHED')) f.push('the status line never CROUCHED');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0quiet', meaning: true, what: 'Dingus Quest Zero\'s moving quietly (slice 4.6, D15: Stealth tested as it starts, again as something changes; HOUSE.md\'s sound and stealth, for review), by the referee\'s replies and the hub\'s state: at seed 3 by the way down, a step at a walk as loud as its pace (the senses\' to reckon, the hub\'s pc_noise 0xFF, no Stealth test); creeping, its first step tested (the world\'s slot: RS_TEST, P_STEALTH), its loudness the grade\'s (a critical success 0, a marginal 1, a marginal failure 2, a critical 3), its next not tested again, the same loudness; crouched, tested again (its position changed); a walk again, the senses\' to reckon, no test',
      init: 't_rc', cycles: 750e6,   // (400e6 till 2026-10-30: 399.4M at the morale's merge, over it with succession's parts; 2026-11-03, a creep again and a stair)
      machine: { input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 3 -c /ram/c.hm -T', 'step forward', 'creep',
        'step back', 'step forward', 'crouch', 'step back', 'stand', 'walk', 'step forward', 'wait', 'creep', 'step back', 'step forward', 'd', 'step forward', 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      check(m) {
        const T = dq0Turns(m), f = [], STEALTH = 4, RS_TEST = m.dq0.layout().K.RS_TEST;
        const tests = t => dq0Rep(t, 'slot0', { kind: RS_TEST, a: STEALTH }), loud = g => g >= 2 ? 0 : g === 1 ? 1 : g === -1 ? 2 : 3;
        const s0 = T.of('step forward'), cr = T.of('creep'), s1 = T.of('step back', cr.k), s2 = T.of('step forward', s1.k), cd = T.of('crouch', s2.k);
        const s3 = T.of('step back', cd.k), wk = T.of('walk', s3.k), s4 = T.of('step forward', wk.k), w = T.of('wait', s4.k), nz = t => t.after ? t.after.pc.noise : -1;
        if (nz(s0) !== 255 || tests(s0).length) f.push('a walk\'s step: its noise ' + nz(s0) + ', ' + tests(s0).length + ' Stealth tests');
        const t1 = tests(s1);
        if (t1.length !== 1) f.push('the first creeping step: ' + t1.length + ' Stealth tests');
        else if (nz(s1) !== loud(t1[0].grade)) f.push('the first creeping step: its noise ' + nz(s1) + ', its grade ' + t1[0].grade);
        if (tests(s2).length) f.push('the second creeping step tested again');
        if (t1.length && nz(s2) !== nz(s1)) f.push('the second creeping step not as loud as the first');
        const t3 = tests(s3);
        if (t3.length !== 1) f.push('the crouched creeping step: ' + t3.length + ' Stealth tests (its position changed)');
        else if (t3[0].steps !== 1) f.push('the crouched creeping step: its test ' + t3[0].steps + ' steps, not 1');
        if (nz(s4) !== 255 || tests(s4).length) f.push('a walk again: its noise ' + nz(s4) + ' (not the senses), ' + tests(s4).length + ' Stealth tests');
        const c2 = T.of('creep', w.k), s5 = T.of('step back', c2.k), s6 = T.of('step forward', s5.k), dn = T.of('d', s6.k), s7 = T.of('step forward', dn.k);   // (HOUSE.md's D15: as it starts after a walk, and on a new stratum, the check of 2026-11-03)
        if (tests(s5).length !== 1) f.push('creeping again after a walk: ' + tests(s5).length + ' Stealth tests, not 1');
        if (tests(s6).length) f.push('the next creeping step tested again');
        if (tests(dn).length + tests(s7).length < 1) f.push('creeping on a new stratum: not tested again');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0hide', meaning: true, near: ['senses'], what: 'Dingus Quest Zero\'s hiding oneself (A12: HOUSE.md\'s hiding oneself; the book\'s Stealth, Skills 9), the character\'s side, by the hub and its words: with a light on it, refused, no time; a lit torch laid down, no cover, refused; in the dark, begun with its words at once, the time its ten seconds, hidden then and crouched, said by "status", its first words before it\'s done; a look, a listen, a wait, an inventory don\'t end it; a creep keeps it, a walk ends it; a thing handled ends it; standing up ends it; "stop hiding" ends it; a hide stopped as it\'s begun isn\'t hidden; a cask, a heap of straw named and walked to, behind it in the light, its steps the cover\'s; lit afterwards ends it; kept with the game',
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(['bind -a /sd/0/games /bin', 'echo sky 0 >> /ram/s.sc', 'hmchar -q -s 5 -u feudal -c hunter -o /ram/c.hm', 'mkdir /ram/g',
        "dq0 -p t -s 7 -c /ram/c.hm -T -d /ram/g -k 'heap of straw' -S /ram/s.sc", 'hide', 'drop the torch', 'hide', 'drop the straw', 'hide', 'status', 'look', 'hide', 'stand', 'take the torch', 'douse the torch', 'hide', 'look', 'listen', 'wait', 'i', 'search', 'creep', 'step forward', 'step back', 'walk', 'step forward', 'hide',
        'stop hiding', 'hide', 'drop the dagger', 'hide', 'stand', 'hide', 'status', 'quit', 'dq0 -d /ram/g -S /ram/s.sc', 'status', 'quit', "dq0 -p t -s 7 -c /ram/c.hm -T -k cask -S /ram/s.sc", 'drop the torch', 'drop the cask', 'hide', 'creep', 'step forward', 'step forward', 'hide behind the sofa', 'walk', 'hide behind the cask', 'status', 'quit', 'echo $status']) },
      expect: ['% echo $status'],
      start(m) {
        // (The third game's scene its creeping: the giant rats' looks spent, none to find it)
        const none = (h, L) => { for (let k = 0; k < L.nactors; k++) h[L.hlook + k] = 4; };
        dq0Scene(m, [{ g: 3, line: 'creep', n: 1, call: none }, { g: 3, line: 'step forward', n: 1, call: none }, { g: 3, line: 'step forward', n: 2, call: none }]);
      },
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), hid = t => t && t.after ? t.after.pc.hid : -1, pos = t => t.after ? t.after.pc.pos : -1, now = t => t.after ? t.after.now : 0;
        const h0 = T.of('hide');
        if (hid(h0) !== 0) f.push('hidden with a light on it');
        if (!/Not with a light on you/.test(s)) f.push('with a light: not told why');
        const h1 = T.after(T.of('drop the torch'), 'hide');
        if (hid(h1) !== 0) f.push('hidden on a lit square, no cover');
        if (!/nothing here to hide behind/.test(s)) f.push('no cover, lit: not told why');
        const h2 = T.after(T.of('drop the straw'), 'hide');
        if (hid(h2) !== 3) f.push('in a heap, lit: its hiding ' + hid(h2) + ', not 3 (2 steps)');
        if (!/You set to hiding/.test(s)) f.push('its first words not told');
        if (!/You get down into the straw, out of sight/.test(s)) f.push('in the heap: not told');
        if (pos(h2) !== 2) f.push('hidden, not crouched: ' + pos(h2));
        if (!/You are hidden/.test(s)) f.push('status: not told it\'s hidden');
        if (hid(T.after(h2, 'look')) !== 3) f.push('a look ended it');
        if (!/You're hidden already/.test(s)) f.push('hidden already: not told');
        const st = T.after(h2, 'stand');
        if (hid(st) !== 0) f.push('standing up: still hidden');
        const dk = T.after(st, 'douse the torch'), h3 = T.after(dk, 'hide');
        if (hid(h3) !== 5) f.push('in the heap in the dark: its hiding ' + hid(h3) + ', not 5 (2 + 2 steps)');
        for (const l of ['look', 'listen', 'wait', 'i', 'search']) if (hid(T.after(h3, l)) !== 5) f.push('"' + l + '" ended it');
        const cr = T.after(T.after(h3, 'creep'), 'step forward');
        if (hid(cr) !== 3) f.push('crept on in the dark: its hiding ' + hid(cr) + ', not 3');
        const wk = T.after(T.after(cr, 'walk'), 'step forward');
        if (hid(wk) !== 0) f.push('a walk: still hidden');
        const h4 = T.after(wk, 'hide'), sp = T.after(h4, 'stop hiding');
        if (hid(h4) !== 3) f.push('in the dark alone: its hiding ' + hid(h4) + ', not 3');
        if (!/You keep still in the dark, out of sight/.test(s)) f.push('in the dark: not told');
        if (hid(sp) !== 0) f.push('stop hiding: still hidden');
        const h5 = T.after(sp, 'hide'), dr = T.after(h5, 'drop the dagger');
        if (hid(h5) === 0) f.push('hide 5: not hidden');
        if (hid(dr) !== 0) f.push('a thing handled: still hidden');
        if (!/You come out of hiding/.test(s)) f.push('out of hiding: not told');
        const h6 = T.after(dr, 'hide');
        if (hid(h6) === 0) f.push('hide 6: not hidden');
        const h7 = T.after(T.after(h6, 'stand'), 'hide'), g3 = T.after(T.after(h7, 'status'), 'status');
        if (!hid(h7) || hid(g3) !== hid(h7)) f.push('kept with the game: hidden ' + hid(h7) + ', then ' + hid(g3));
        const h8 = T.after(T.of('drop the cask'), 'hide');
        if (hid(h8) !== 3) f.push('behind a cask, lit: its hiding ' + hid(h8) + ', not 3');
        if (!/You crouch behind the cask, out of sight/.test(s)) f.push('behind the cask: not told');
        const c1 = T.after(T.after(h8, 'creep'), 'step forward'), c2 = T.after(c1, 'step forward');
        if (hid(c1) !== 3) f.push('crept to beside the cask: its hiding ' + hid(c1) + ', not 3');
        if (hid(c2) !== 0) f.push('crept out into the light: still hidden');
        if (!/There's no cover here/.test(s)) f.push('crept into the open: not told');
        if (!/You see no(ne of those| [a-z ]+) here/.test(s)) f.push('a thing not there named: not told');
        const c4 = T.after(c2, 'hide behind the cask');
        if (hid(c4) !== 3) f.push('behind the cask, walked over to: its hiding ' + hid(c4) + ', not 3');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0hidelook', near: ['senses', 'denizens'], what: 'Dingus Quest Zero\'s hiding oneself, the denizens\' looks (A12: HOUSE.md\'s; the book\'s Stealth, its EML by the distance and the cover, any failure detection, a marginal failure the observer\'s Awareness), by the denizens\' slot\'s replies and the hub: a lair of hostile bandits (dq0kit\'s theme) about, the character hidden in a doorway-less dark behind a cask, one bandit put in its line three squares off: its look tests the character\'s Stealth (the denizens\' slot, actor 0, P_STEALTH) at the cover\'s steps, near harder; good at it (Stealth 95): not found, the bandit doesn\'t come at it or engage it; bad at it (Stealth 5): found, told ("has seen you"), the character no longer hidden; a blow from hiding at a bandit unaware (RS_ATTACK\'s w2 RS_ASLEEP, the book\'s Ignore), out of hiding, told; a watched character can\'t hide (the bandit\'s watching it); a denizen hidden isn\'t among those seen, and it leaps out with a blow from hiding as the character stands beside it (its w2 RS_ASLEEP; told)',
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(['bind -a /sd/0/games /bin', 'echo sky 0 >> /ram/s.sc', 'hmchar -q -s 23 -u feudal -c hunter -o /ram/c.hm', 'cp /ram/c.hm /ram/d.hm', 'echo ml stl 95 >> /ram/c.hm', 'echo ml stl 5 >> /ram/d.hm', 'mkdir /ram/g', 'mkdir /ram/h', 'mkdir /ram/i', 'mkdir /ram/j',
        'echo hour 128 >> /ram/s.sc', "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | h | -' > /ram/g/theme.txt", 'cp /ram/g/theme.txt /ram/h/theme.txt', 'cp /ram/g/theme.txt /ram/i/theme.txt', 'cp /ram/g/theme.txt /ram/j/theme.txt',
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -k 'cask' -S /ram/s.sc", 'drop the cask', 'drop the torch', 'hide', 'wait 1 minute', 'wait 1 minute', 'status', 'quit',
        "dq0 -p t -s 1 -c /ram/d.hm -T -d /ram/h -k 'cask' -S /ram/s.sc", 'drop the cask', 'drop the torch', 'hide', 'wait', 'wait', 'wait', 'wait', 'wait', 'wait', 'status', 'quit',
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/i -k 'cask,sword' -S /ram/s.sc", 'drop the cask', 'drop the torch', 'hold the sword', 'hide', 'attack', 'status', 'quit',
        "dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/j -S /ram/s.sc", 'look', 'wait 1 minute', 'look', 'status', 'quit', 'echo $status']) },
      expect: ['% echo $status'],
      start(m) {
        // (A bandit put where the scene wants it, a square or three off the way the character faces, facing it, unaware; its doing poked)
        const put = (d, dist, extra = {}) => (h, L, K, at, named) => {
          const k = [...Array(L.nactors).keys()].find(j => h[at(j) + L.aState] && named(j) === 'bandit');
          if (k === undefined) return;
          const w16 = (o, v) => { h[o] = v & 255; h[o + 1] = v >> 8 & 255; }, u16 = o => h[o] | h[o + 1] << 8, DX = [0, 1, 1, 1, 0, -1, -1, -1], DY = [-1, -1, 0, 1, 1, 1, 0, -1];
          const fc = h[L.pcFace] & 7;
          w16(at(k) + L.aX, u16(L.pcX) + DX[fc] * dist);
          w16(at(k) + L.aY, u16(L.pcY) + DY[fc] * dist);
          h[at(k) + L.aDoing] = extra.doing || 0;
          h[at(k) + L.aFace] = fc + 4 & 7;     // (Facing the character, its eyes its way: the senses see only before them, gw2's, 2026-11-19)
          h[L.hlook + k] = 0;                  // (A fresh look)
          if (extra.attitude !== undefined) h[at(k) + L.aAttitude] = extra.attitude;
          if (extra.state) h[at(k) + L.aState] = extra.state;
        };
        dq0Scene(m, [{ g: 1, line: 'wait 1 minute', n: 1, call: put(0, 2) }, ...[1, 2, 3, 4, 5, 6].map(n => ({ g: 2, line: 'wait', n, call: put(0, n & 1 ? 1 : 2) })), ...[0, 1, 2, 3, 4, 5].map(k => ({ g: 3, line: 'drop the cask', n: 1, k, set: { attitude: 2 } })), { g: 3, line: 'attack', n: 1, call: put(0, 1, { attitude: 0 }) }, { g: 4, line: 'wait 1 minute', n: 1, call: put(0, 1, { state: 3 }) },
          { g: 2, line: 'hide', n: 1, rig: [{ kind: 'ATTACK', actor: -1, faces: [1, 99] }, { kind: 'ATTACK', faces: [99] }] },
          { g: 3, line: 'attack', n: 1, rig: [{ kind: 'ATTACK', actor: -1, uses: 1, faces: [99, 1] }] }]);
        // (Its fights rigged, dice2: found, the bandits' blows missing (their d100 a marginal failure) and its own fists landing,
        // none parried and struck back (a marginal success, the defence a marginal failure), so it lives to its status; the blow
        // from hiding a marginal failure, the Ignore table's one die a 1: the bandit not felled.  Its RS_ASLEEP read from the
        // request's own flags (its ask), not the reply's w2, which a felling overwrites with its tenths out: fix3)
      },
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), STEALTH = 4, RS_TEST = m.dq0.layout().K.RS_TEST, RS_ATTACK = m.dq0.layout().K.RS_ATTACK;
        const hid = t => t && t.after ? t.after.pc.hid : -1, gs = T.filter(t => /^dq0 -p t/.test(t.line));
        const from = n => gs[n] ? gs[n].k : 0, tests = (a, b) => T.filter(t => t.k >= a && t.k < b).flatMap(t => dq0Rep(t, 'dslot', { kind: RS_TEST, a: STEALTH, actor: 0 }));
        const t0 = tests(from(0), from(1)), t1 = tests(from(1), from(2));
        if (!t0.length) f.push('Stealth 95: its look tested no Stealth');
        if (t0.length > 3) f.push('Stealth 95: ' + t0.length + ' tests, not one a nearness');
        if (hid(T.of('status', from(0))) === 0) f.push('Stealth 95: found');
        if (!t1.length) f.push('Stealth 5: its look tested no Stealth');
        if (hid(T.of('status', from(1))) !== 0) f.push('Stealth 5: not found');
        if (!/has seen you/.test(s)) f.push('found: not told');
        const at = T.of('attack', from(2));
        if (hid(at) !== 0) f.push('a blow from hiding: still hidden');
        if (!dq0Rep(at, 'slot0', { kind: RS_ATTACK }).some(e => e.ask.asleep)) f.push('a blow from hiding: not the book\'s Ignore (RS_ASLEEP)');
        if (!/You strike from hiding/.test(s)) f.push('a blow from hiding: not told');
        const lk = T.of('look', from(3)), l2 = T.after(lk, 'look');
        const wt = T.after(lk, 'wait 1 minute');
        if (!dq0Rep(wt, 'slot0', { kind: RS_ATTACK }).some(e => e.ask.asleep)) f.push('a blow from hiding at the character: not the book\'s Ignore (RS_ASLEEP)');
        if (!/leaps out of hiding/.test(s)) f.push('one hidden beside it: no blow from hiding told');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0stay', meaning: true, what: 'Dingus Quest Zero\'s scents strengthened by passing and by staying (the user\'s, 2026-10-22: "repeated passage or occupancy should enhance prior smells"; HOUSE.md\'s light and traces, DUNGEON.md\'s a stay counts as passings), by the world\'s reply (the UI bank\'s tread), its words and the traces\' journal: at seed 3 the giant rats\' lair by the way down where the character starts, its keepers\' scent journalled where they live as it\'s placed (each rat a passing at its home square, with the most stays: the denizens\' ring), sniffed at once and heavy ("A musky smell hangs heavy here: giant rats, by the smell of it.": its strength 6, TR_HEAVY); the rats standing about as the character waits 50 minutes a step off, their stays journalled where each stood (I_TROD\'s TS_STAY, a TQ each); and the character\'s own stay there, its torch lit: once it\'s stepped back (and looked for tracks: the journal taken in as its torch burns, the store\'s smoke a torch\'s) and put its torch out, its smoke still smelt three hours on (faint), where a passing\'s is gone by then (dq0traces)',
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['echo ml awa 80 >> /ram/c.hm',
        'dq0 -p t -s 3 -c /ram/c.hm -T', 'sniff', 'step forward', 'wait 50 minutes', 'step back', 'track', 'douse the torch', 'wait 3 hours', 'sniff', 'sniff', 'sniff', 'quit',
        'echo $status'] })) },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], rd = t => (t.after && t.after.tread) || {}, RAT = 1;
        const s0 = T.of('sniff'), r0 = rd(s0), j0 = s0.after && s0.after.journal, pc0 = s0.after && s0.after.pc;
        if (!j0 || !pc0) return ['the game not played'];
        const lair = j0.e.filter(e => e.kind === RAT && !e.stay && e.stays === 255);
        if (lair.length < 2 || lair.some(e => e.x !== pc0.x || e.y !== pc0.y))
          f.push('the rats\' lair\'s scent not journalled where they live, at the way down (' + pc0.x + ',' + pc0.y + '): ' + JSON.stringify(j0.e.filter(e => e.stays)));
        const musk = (r0.trails || []).find(e => e.kind === RAT);
        if (r0.grade !== -2 && (!musk || musk.strength < 6 || !/^A musky smell hangs heavy here/.test(r0.text || '') || (r0.grade > 0 && !/giant rats, by the smell of it/.test(r0.text || ''))))
          f.push('the rats\' lair not smelt heavy at once: ' + JSON.stringify(r0));
        const w = T.of('wait 50 minutes'), jw = w.after && w.after.journal, t0 = w.at ? w.at.now : 0;
        const stays = jw ? jw.e.filter(e => e.kind === RAT && e.stay && e.stays >= 1 && e.t >= t0) : [];
        if (stays.length < 6) f.push('the rats standing about, their stays not journalled: ' + JSON.stringify(jw ? jw.e.slice(-12) : null));
        const b = T.of('step back'), jb = b.after && b.after.journal, last = jb && jb.p[jb.p.length - 1], before = jb && jb.p[jb.p.length - 2];
        if (!last || !before || !last.lit || last.x !== pc0.x - 1 || last.t - before.t < 11 * 2400)
          f.push('its stay a step off with its torch lit not in its ring: ' + JSON.stringify(jb ? jb.p.slice(-2) : null));
        const ends = T.filter(t => t.line === 'sniff' && t.k > b.k).map(rd), told = ends.filter(r => r.grade !== -2);
        if (!told.length) f.push('no sniff three hours on but a critical failure: ' + JSON.stringify(ends.map(r => r.grade)));
        for (const r of told) if (!r.smoke || !/A faint smell of smoke/.test(r.text || '')) f.push('its torch\'s smoke where it stayed not smelt three hours on: ' + JSON.stringify(r));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0prints', outfit: true, near: ['senses'], what: "Dingus Quest Zero's prints by footwear (the user's, 2026-11-03, \"Build it\": HOUSE.md's the traces): the same walk at seed 3's flagged cell read back (the world's tread): barefoot its faintest and told bare feet, in sandals clearer, in hobnailed boots the clearest and told hobnailed boots; and a floor in a young stratum (the user's: a place of no age has little or no dust; seed 5's): a skin of dust",
      init: 't_rc', cycles: 2600e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['echo ml trk 95 >> /ram/c.hm',
        'dq0 -p t -s 3 -c /ram/c.hm -T', 'take off the sandals', 'e', 'w', 'track', 'quit',
        'dq0 -p t -s 3 -c /ram/c.hm -T', 'take off the sandals', 'wear the sandals', 'e', 'w', 'track', 'quit',
        'dq0 -p t -s 3 -c /ram/c.hm -T -k \'hobnail boots\'', 'take off the sandals', 'wear the hobnail boots', 'e', 'w', 'track', 'quit',
        'dq0 -p t -s 5 -c /ram/c.hm -T', 'examine the floor', 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], rd = t => (t.after && t.after.tread) || {}, tracks = T.filter(t => t.line === 'track'), own = t => (rd(t).trails || []).find(e => e.kind === 0);
        if (tracks.length !== 3 || tracks.some(t => !own(t))) return ['its own prints not read back: ' + JSON.stringify(tracks.map(t => rd(t)))];
        const [b, s, h] = tracks.map(own);
        this.notes = [JSON.stringify([b, s, h])];
        if (!/bare feet/.test(b.what)) f.push('barefoot: ' + b.what);
        if (!/sandalled feet/.test(s.what)) f.push('in sandals: ' + s.what);
        if (!/hobnailed boots/.test(h.what)) f.push('in hobnails: ' + h.what);
        if (!(b.strength < s.strength && s.strength < h.strength)) f.push('the prints not clearer by footwear: ' + [b.strength, s.strength, h.strength]);
        const fl = rd(T.of('examine the floor'));
        if (fl.dust > 2 || !fl.dust || !/under a skin of dust/.test(fl.text || '')) f.push('no skin of dust in a place of no age: ' + JSON.stringify(fl));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0sleepsenses', outfit: true, asks: true, near: ['senses', 'time'], what: "Dingus Quest Zero's sleeping senses (the user's, 2026-11-03: \"half awareness asleep\": HOUSE.md's sleep and rest): a hostile bandit put in the character's sight as it sleeps: asleep it sees nothing, so nothing stops or asks; and as it wakes what's there is told; at rest (awake), the same bandit in sight stops it or asks, a rest lying down all the same; the senses' look blind as it sleeps (the bandit not among what it sees), its eyes open after",
      init: 't_rc', cycles: 2500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc', "echo 'faction | Brigands | bandit | 0-0 | 30 | - | 0 | w | -' > /ram/g/theme.txt",
        'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc', 'look', 'close the door', 'sleep for an hour', 'look', 'rest for an hour', 'look', 'quit', 'echo $status'] })) },
      start(m) {
        // (Each bandit friendly and away from the sleeper; as the rest's begun one comes into sight)
        const away = line => [0, 1, 2].map(k => ({ g: 1, line, n: 1, k, set: { attitude: 4, doing: 0 } }));
        dq0Scene(m, [...away('look'), ...away('close the door'), ...away('sleep for an hour'),
          { g: 1, line: 'look', n: 2, k: 0, call: (h, L) => { h[L.actor + L.aSn] = h[L.pcSn] + 1; h[L.denSeq] = h[L.denSeq] + 1 & 255; } }]);   // (Out of its sight before the rest, so it's new)
        // (As it's told it's settled down, and the world's begun its wait (its task the hub's pc_task: the UI's words
        //  can come before the world takes the line, a race the rest lost at times, 2026-11-17): a friendly bandit put
        //  beside it, a denizen come into sight as it rests, not one there as it began)
        const near = () => {
          const { L } = m.dq0.layout(), a = m.acia, shown = a.shown;
          if (m.dq0.bank(0)[L.pcTask]) return beside();
          a.shown = (v, t) => { shown(v, t); if (m.dq0.bank(0)[L.pcTask]) { a.shown = shown; beside(); } };
        };
        const beside = () => dq0SceneNow(m, (h, L) => {   // (A scene's: the world's and the minds' own)
          const o = L.actor, R = dq0Rec(m), r = R.at(h[o + L.aDen]), w = (q, v) => { h[q] = v & 255; h[q + 1] = v >> 8 & 255; };
          const x = (h[L.pcX] | h[L.pcX + 1] << 8) + 1, y = h[L.pcY] | h[L.pcY + 1] << 8;
          w(o + L.aX, x); w(o + L.aY, y); h[o + L.aSn] = h[L.pcSn]; R.mem[r + R.X] = x & 255; R.mem[r + R.X + 1] = x >> 8; R.mem[r + R.Y] = y & 255; R.mem[r + R.Y + 1] = y >> 8; R.mem[r + R.SN] = h[L.pcSn];
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
        }, null, 'dq0sleepsenses\'s bandit beside it');
        dq0OnWords(m, [{ g: 1, line: 'sleep for an hour', n: 1, words: 'You settle down to sleep', call: near }, { g: 1, line: 'rest for an hour', n: 1, words: 'You settle down to rest', call: near }]);
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), a = s.indexOf('> sleep for an hour'), b = s.indexOf('> rest for an hour');
        const sleep = s.slice(a, b), rest = s.slice(b);
        this.notes = [JSON.stringify(sleep.slice(0, 300)), JSON.stringify(rest.slice(0, 300))];
        if (/Keep sleeping\?/.test(sleep)) f.push('asleep, a denizen seen: asked');
        if (!/A bandit[^.]*\./.test(sleep)) f.push('woken, what\'s beside it not told: ' + JSON.stringify(sleep.slice(0, 500)));
        if (!/Keep (resting|waiting)\?/.test(rest)) f.push('at rest, awake, a denizen seen not asked: ' + JSON.stringify(rest.slice(0, 500)));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0waysoon', near: ['senses', 'denizens', 'map'], what: "Dingus Quest Zero's walk refused at once (the user's D17; dq0felled's find, 2026-12-27: \"> go left\" with a rat there answered 4,604,080 cycles after its Enter on a 2.0A): the character turned to face what stopped it and looked before the words, and the look slept half a second for the UI, which waited on the world, which waited on the look (dq0w.c's s_across and s_go, the words first now; dq0p.c's give_way, no sleep for a UI with nothing in hand), at each real pace, every other denizen far off: a rat behind the character, then one to its left, each \"A giant rat is in the way.\", and a locked door to its right, \"The door is shut: open it first.\": the refusal the answer's first words, its first letter within D17's",
      init: 't_rc', cycles: 1500e6,
      machine: { input: dq0Typed(dq0Game({ lines: [...KF_PRE, ...KF_PACES.flatMap((p, i) => ['dq0 -p ' + p + ' -s 1 -c ' + KF_DIRS[i][1] + ' -T -d ' + KF_DIRS[i][0], ...WS_LINES, 'quit']), 'echo $status'] })) },
      start(m) {
        this.timer = dq0Timer(m);
        const u16 = (h, o) => h[o] | h[o + 1] << 8, DX = [0, 1, 1, 1, 0, -1, -1, -1], DY = [-1, -1, 0, 1, 1, 1, 0, -1];
        // (The first rat there on the square rel eighths round from the character's face, friendly, not free for ten minutes: at
        // two waits, a step its mind had sent done in the first, the second's looks seeing it where it stays, a body the
        // character knows of; and at the walk's own Enter)
        const put = rel => (h, L, K, at, named) => {
          const k = [...Array(L.nactors).keys()].findIndex(j => named(j) === 'giant rat' && h[at(j) + L.aState]);
          dq0Alone(m, h, L, K, at, k);
          if (k < 0) return;
          const R = dq0Rec(m), o = R.at(h[at(k) + L.aDen]), t = (u16(h, L.now) | h[L.now + 2] << 16) + 6000, d = h[L.pcFace] + rel & 7;
          const x = u16(h, L.pcX) + DX[d], y = u16(h, L.pcY) + DY[d];
          h[at(k) + L.aX] = R.mem[o + R.X] = x & 255; h[at(k) + L.aX + 1] = R.mem[o + R.X + 1] = x >> 8;
          h[at(k) + L.aY] = R.mem[o + R.Y] = y & 255; h[at(k) + L.aY + 1] = R.mem[o + R.Y + 1] = y >> 8;
          h[at(k) + L.aSn] = R.mem[o + R.SN] = h[L.pcSn];
          h[at(k) + L.aAttitude] = R.mem[o + R.ATTITUDE] = K.AT_FRIENDLY; h[at(k) + L.aDoing] = K.DO_ROAM; h[at(k) + L.aPos] = K.POS_STANDING;
          for (let i = 0; i < 4; i++) h[at(k) + L.aReady + i] = t >>> (8 * i) & 255;
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
        };
        // (The rats sent off, the doors within three squares shut and locked: the cache's own bytes, a record's kind and its state)
        const lock = (h, L, K, at) => {
          dq0Alone(m, h, L, K, at, 99);
          for (let y = -3; y <= 3; y++) for (let x = -3; x <= 3; x++) {
            const p = dq0Portal(m, h[L.pcSn], u16(h, L.pcX) + x, u16(h, L.pcY) + y);
            if (p && p.kind === 0) p.b[p.state] = 2;
          }
        };
        dq0Scene(m, [1, 2, 3].flatMap(g => [['wait', 1, put(4)], ['wait', 2, put(4)], ['go back', 1, put(4)], ['wait', 3, put(6)], ['wait', 4, put(6)], ['go left', 1, put(6)],
          ['inventory', 1, lock]].map(([line, n, call]) => ({ g, line, n, call }))));
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], notes = this.notes = [], said = dq0Answers(m.out).filter(x => WS_WANT[x.cmd]);
        KF_PACES_NAME.forEach((p, g) => {
          const lines = this.timer.game(g, WS_LINES.map(l => ({ line: l, want: '*' }))).filter(r => WS_WANT[r.line]);
          if (lines.length !== 3) f.push(p + ': ' + lines.length + ' of its three walks timed');
          for (const r of lines) {
            const a = said.shift(), id = r.line + ', ' + p;
            notes.push(id + ': first letter ' + r.first + ' "' + (a ? a.text.slice(0, 60) : '') + '"');
            if (!a || a.cmd !== r.line || !a.text.startsWith(WS_WANT[r.line])) f.push(id + ': not answered "' + WS_WANT[r.line] + '": ' + (a ? a.cmd + ': ' + a.text.slice(0, 160) : 'nothing'));
            if (target(this, id + ': first letter', r.first, D17.first)) f.push(id + ': its first letter ' + r.first + ' cycles from Enter (the user\'s ' + D17.first + ')');
          }
        });
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0stironce', near: ['senses', 'denizens'], what: "Dingus Quest Zero's stir told as a look waits to be taken, once (the user's \"nothing told twice\"; dq0throwheld's find, 2026-12-27: \"> look\" answered \"Something stirs. (D) A giant rat is ahead to your left, 5 feet away, fighting you. The giant rat scrabbles, but can't get up.\", then the look, saying the first again: the stir kept while the line was typed, told as its Enter came before what's told at once, the told list begun again as the line was taken; main.c's ans): at the normal pace, every denizen far off but a rat before the character, held still; its doing changed at a look's first key, the line's other keys held till the world's stir is posted, then an event told at once (an E_TIME, \"Time passes.\") put in at its Enter: the stir told after the look's echo, before the look, whose words don't say the rat again",
      init: 't_rc', cycles: 1500e6,
      machine: { input: dq0Typed(dq0Game({ lines: [...KF_PRE, 'dq0 -p n -s 1 -c ' + KF_DIRS[1][1] + ' -T -d ' + KF_DIRS[1][0], 'look', 'wait 1 minute', 'inventory', 'look', 'quit', 'echo $status'] })) },
      start(m) {
        const H = require('../../hubgen.js').load(), a = m.acia, HOLD = LS_HOLD * clockOf(m), AFTER = LS_AFTER * clockOf(m);
        let typed = '', looks = 0, held = false, rat = -1;
        // (The first rat there a square ahead of the character, doing what's given, friendly, not free for ten minutes)
        const put = (h, L, K, at, doing) => {
          const R = dq0Rec(m), o = R.at(h[at(rat) + L.aDen]), t = (h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16) + 6000, d = h[L.pcFace] & 7;
          const x = (h[L.pcX] | h[L.pcX + 1] << 8) + [0, 1, 1, 1, 0, -1, -1, -1][d], y = (h[L.pcY] | h[L.pcY + 1] << 8) + [-1, -1, 0, 1, 1, 1, 0, -1][d];
          h[at(rat) + L.aX] = R.mem[o + R.X] = x & 255; h[at(rat) + L.aX + 1] = R.mem[o + R.X + 1] = x >> 8;
          h[at(rat) + L.aY] = R.mem[o + R.Y] = y & 255; h[at(rat) + L.aY + 1] = R.mem[o + R.Y + 1] = y >> 8;
          h[at(rat) + L.aSn] = R.mem[o + R.SN] = h[L.pcSn];
          h[at(rat) + L.aAttitude] = R.mem[o + R.ATTITUDE] = K.AT_FRIENDLY; h[at(rat) + L.aDoing] = doing; h[at(rat) + L.aPos] = K.POS_STANDING;
          for (let i = 0; i < 4; i++) h[at(rat) + L.aReady + i] = t >>> (8 * i) & 255;
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
        };
        dq0Scene(m, [{ g: 1, line: 'inventory', n: 1, call: (h, L, K, at, named) => {
          rat = [...Array(L.nactors).keys()].findIndex(k => named(k) === 'giant rat' && h[at(k) + L.aState]);
          dq0Alone(m, h, L, K, at, rat);
          if (rat >= 0) put(h, L, K, at, K.DO_ROAM);
        } }, { g: 1, line: 'look', n: 2, call: (h, L, K, at, named, sc) => sc.event(H.C.E_TIME, { w1: 100 }) }]);
        const read = a.read;
        a.read = (r, t) => {
          let hold = false;
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) typed = ''; else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
            if (typed === 'l' && m.dq0.games.length && ++looks === 2 && rat >= 0) {
              dq0SceneNow(m, (h, L, K, at) => put(h, L, K, at, K.DO_WATCH), null, 'dq0stironce\'s stir', false);
              hold = held = true;
            }
          }
          const v = read(r, t);
          if (hold) a.rxDelay = HOLD;
          return v;
        };
        m.dq0Watch = (k, off, v) => {             // (The stir posted, the world's E_VIEW: the line's other keys, once the UI's kept it)
          const h = m.dq0 && m.dq0.bank(0), { L } = m.dq0.layout();
          if (!held || !h || m.sharedBanks()[k] !== h || off !== L.eqHead) return;
          const o = L.eq + ((v - 1) & (L.eqSize - 1)) * L.msg;
          if (h[o] !== H.C.E_VIEW || h[o + 1] || h[o + L.mW1] !== H.C.V_STIR) return;
          held = false;
          a.rxDelay = AFTER;
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], look = dq0Answers(m.out).filter(x => x.cmd === 'look').pop(), t = look ? look.text : '', at = t.indexOf('You are '), said = t.match(/A giant rat is /g) || [];
        void out;
        this.notes = [t.slice(0, 500)];
        if (at < 0) f.push('the look not told: ' + t);
        else if (!/Something stirs\.[^.]*A giant rat is .*Time passes/.test(t.slice(0, at))) f.push('no stir told as the look waited: the case not met: ' + t);
        else if (said.length !== 1) f.push('the rat told ' + said.length + ' times in the look\'s answer: ' + t);
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0stirtyped', near: ['senses', 'denizens'], what: "Dingus Quest Zero's stir as a line's being typed at the turns pace (the life soak's seed 5, 2026-11-04: \"> look at the rat\" answered \"Something stirs.  A giant rat is to your right, 5 feet away, keeping its distance.\" then the look, saying it again: the stir's words after the echo, the told list begun again as the line was taken): its doing changed as the line's first keys come: held for the answer, the look saying it once; a line that doesn't say it (inventory) gets the stir after its answer",
      init: 't_rc', cycles: 1500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['mkdir /ram/g', 'echo hour 128 >> /ram/s.sc',
        "echo 'faction | Vermin | rat | 0-0 | 30 | - | 0 | h | -' > /ram/g/theme.txt", 'dq0 -p t -s 1 -c /ram/c.hm -T -d /ram/g -S /ram/s.sc', 'look', 'wait', 'look', 'inventory', 'quit', 'echo $status'] })) },
      start(m) {
        const a = m.acia, read = a.read;
        let typed = '', looks = 0, invs = 0;
        const stirred = doing => dq0SceneNow(m, (h, L, K, at) => {   // (A scene's: the world's, its doing.  Tied to its
          h[at(0) + L.aDoing] = K[doing];                          //   line's Enter (SCENE_LINE: the line waits for it,
          h[L.denSeq] = h[L.denSeq] + 1 & 255;                     //   main.c's scene_wait), not left to the world's next
        }, null, 'dq0stirtyped\'s ' + doing, true);                //   pass: at 37 that came after the look was answered, bw's)
        dq0Scene(m, [{ g: 1, line: 'wait', n: 1, call: (h, L, K, at) => dq0Alone(m, h, L, K, at, 0) }, { g: 1, line: 'wait', n: 1, k: 0, beside: 2, set: { attitude: 3, doing: 0 } }]);
        const read2 = a.read;
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) typed = ''; else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
            if (typed === 'l' && m.dq0.games.length && ++looks === 2) stirred('DO_WATCH');
            if (typed === 'i' && m.dq0.games.length && !invs++) stirred('DO_SHY');
          }
          return read2(r, t);
        };
        void read;
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], A = dq0Answers(m.out), look = A.filter(x => x.cmd === 'look').pop(), inv = A.find(x => x.cmd === 'inventory');
        this.notes = [look ? look.text.slice(0, 400) : 'no look', inv ? inv.text.slice(0, 400) : 'no inventory'];
        void out;
        if (!look || !/giant rat/.test(look.text)) f.push('the look doesn\'t say the rat: the scene not set');
        else if ((look.text.match(/A giant rat is /g) || []).length !== 1) f.push('the rat told more than once in the look\'s answer: ' + look.text);
        if (look && /Something stirs/.test(look.text.slice(0, look.text.indexOf('You are ') < 0 ? 0 : look.text.indexOf('You are ')))) f.push('the stir told before the look: ' + look.text);
        if (!inv || !/You carry[\s\S]*Something stirs/.test(inv.text)) f.push('the stir not told after the inventory: ' + (inv ? inv.text : ''));
        return f;
      },
      sdcard: true
    },
    dq0LookFarTest(),
    dq0LookFarTest(true),
    dq0LookKeysTest(),
    dq0LookNearTest(),
    dq0LookStirTest(),
    dq0LookStirTest({ name: 'dq0lookwhole', eye: 18, whole: true, what: 'Dingus Quest Zero\'s look one way whole at Eyesight 18 into a lit room (W17\'s, farlook\'s, 2026-12-17): dq0lookstir\'s scene (seed 7\'s dark hall below the lit kitchen, a lantern lit, a rat beside the character) with a character of Eyesight 18 (a glance\'s reach and a look one way\'s both at their caps), at the relaxed, normal and menacing paces, a light\'s change posted as "look north"\'s first key\'s typed (the last look not standing: the look worked out whole); told as the base told it, the kitchen through the open door, then the hall\'s table, then what lies ahead, the stir after it; the look\'s first letter and longest pause within the user\'s D17' }),
    dq0AskHeldTest(),
    dq0RestBusyTest(),
    (() => {
      const LINES = ['walk to the door ahead to my left', 'open the door', 'close the door', 'listen', 'wait 1 minute', 'take the sack from the backpack', 'put the rope in the sack', 'take the rope from the sack',
        'stow the rope', 'drop the sack', 'take the sack', 'take the pumpkin', 'dig down', 'stop', 'look at the floor', 'douse the torch', 'dig down', 'stop', 'quit'];
      return {
        name: 'dq0firstword', outfit: true, near: ['parser', 'time'], what: "Dingus Quest Zero's slow commands saying a word as they begin (the user's, 2026-11-04: \"Word as they begin.\"; HOUSE.md's the first word), by the words: each told once, in its order, before what comes of it, true whatever comes of it: a door tried and found open, closed; a listen; a thing reached for, taken from a sack, put in it, dropped, taken up; a dig's floor; a wait told at once and not again; no reach for a thing it doesn't see lying about; in the dark, felt, not looked at",
        init: 't_rc', cycles: 1500e6,
        machine: { input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 3 -c /ram/c.hm -T', ...LINES, 'echo $status'] })) },
        expect: ['% echo $status'],
        check(m, out) {
          const f = [], o = dq0Prose(out), said = (l, want, from = 0) => {
            const i = o.indexOf('> ' + l + ' ', from), e = o.indexOf('> ' + LINES[LINES.indexOf(l) + 1] + ' ', i + 1), s = o.slice(i, e < 0 ? undefined : e);
            inTurn(s, want, f, l + ': ');
            if (s.split(want[0]).length !== 2) f.push(l + ': "' + want[0] + '" told ' + (s.split(want[0]).length - 1) + ' times: ' + s);
            return s;
          };
          said('walk to the door ahead to my left', ['You head for the door.']);
          said('open the door', ['You try the door.', 'It stands open already.']);
          said('close the door', ['You reach for the door.', 'You close the door.']);
          said('listen', ['You listen.', 'You hear']);
          said('wait 1 minute', ['You wait a minute.']);
          said('take the sack from the backpack', ['You reach for your backpack.', 'You take the sack in your right hand.']);
          said('put the rope in the sack', ['You reach for your backpack.', 'You put the rope in the sack.']);
          said('take the rope from the sack', ['You reach into the sack.']);
          if (/Put down\./.test(said('drop the sack', ['You put down the sack.']))) f.push('drop the sack: Put down. after its first words');
          said('take the sack', ['You reach for the sack.', 'Taken.'], o.indexOf('> drop the sack'));
          const none = said('take the pumpkin', ['You look for the pumpkin.', 'You see no pumpkin here.']);
          if (/You reach/.test(none)) f.push('a thing it doesn\'t see reached for: ' + none);
          said('dig down', ['You look at the floor.', 'flagstones']);
          said('look at the floor', ['You look at the floor.', 'The floor here']);
          inTurn(o.slice(o.indexOf('> douse the torch')), ['> dig down', 'You feel the floor.'], f, 'in the dark: ');
          return f;
        },
        sdcard: true
      };
    })(),
    {
      scene: false,   // (Its watchers keep the looks' replies from the game's first: none taken up, tests/lib/scenes.js)
      name: 'dq0looks', what: 'Dingus Quest Zero\'s looks the same as they were (the look quickened, reborn-game-look: its grid kept and moved, its marks put only where they reach, the store gone through once): eight games at the turns pace (seeds 3, 5, 7, 12, 4, 517: turns, steps, walks, a walk\'s chosen door, a stairway down, a torch put out and lit again, one put down and taken up, a portcullis lowered and raised, a window broken (punched bare-handed, as the old code\'s run struck it: the torch in hand would strike it now, the user\'s, 2026-10-22) and climbed through, a weak-eyed character; each dungeon dry, dq0 -W: the looks before the water, slice 4.9\'s), every look of the character\'s with the same request, the same record of what the character perceives and the same squares seen and visible in every live chunk as tests/data/looks.ref, in order (DQ0LOOKS=write: written afresh from this run); the denizens\' senses (their number and place the minds\' timing\'s, since the hearing, 2026-11-20) each asked by a live denizen of the character or another live one, answered with the SN_* kinds alone, and every one asked answered',
      init: 't_rc', cycles: 4100e6,
      machine: { input: 'ābind -a /sd/0/games /bin\rāhmchar -q -s 5 -u feudal -c hunter -o /ram/c.hm\rāecho furn 0 >> /ram/s.sc\rācp /ram/c.hm /ram/w.hm\rāecho att eye 4 >> /ram/w.hm\r' +
        [['dq0 -p t -s 3 -c /ram/c.hm -T -W -k sword',['look','turn left','turn right','walk to the door ahead to my left','2','look','turn around','turn left','turn right','map','d','look','sw','look']],['dq0 -p t -s 5 -c /ram/c.hm -T -W',['d','wait','go right','turn left','look','turn around','wait','look']],['dq0 -p t -s 7 -c /ram/w.hm -W',['open the door behind me','s','move south 4 squares','face north','look','douse the torch','z','z','z','look','light the torch','z','look','turn around','n']],['dq0 -p t -s 3 -c /ram/c.hm -T -W',['drop the torch','turn around','step forward','look','turn around','step forward','get torch','look']],['dq0 -p t -s 12 -c /ram/c.hm -T -W',['e','wait','e','wait','e','turn around','lower portcullis','w','look','raise portcullis','w','turn left']],['dq0 -p t -s 12 -c /ram/c.hm -W',['n','turn around','punch the window','climb through window','turn around','look','turn right']],['dq0 -p t -s 4 -c /ram/c.hm -W',['open door','3','look','go through the door','look','turn left']],['dq0 -p t -s 517 -c /ram/c.hm -W',['look','turn left','turn right','turn around','look']]].map(([g, c]) => 'ā' + g + ' -S /ram/s.sc\r' + c.concat('quit').map(l => 'ā' + l + '\r').join('')).join('') + 'āecho $status\r' },
      expect: ['% echo $status'],
      // (The senses' task found by its code, dq0p.hyx's at its main; its hub_reply's calls snapped, as the game it's in
      // the quits told so far)
      start(m) {
        const dir = path.join(OS, 'obj', 'games'), hyx = fs.readFileSync(path.join(dir, 'dq0p.hyx'));
        const lbl = fs.readFileSync(path.join(dir, 'dq0p', 'dq0p.lbl'), 'latin1'), at = n => parseInt(new RegExp('^al ([0-9A-F]+) \\.' + n + '$', 'm').exec(lbl)[1], 16);
        const main = at('_main'), reply = at('_hub_reply'), lines = this.lines = [], senses = this.senses = [], cpu = m.cpu, step = cpu.step.bind(cpu);
        const { L } = require('../lib/dq0meaning.js').layout(), posts = this.posts = [];
        let lastT = -1, isP = false, game = 0, qpos = 0, out = m.out, was = 0;
        const hubBank = () => { const b = m.sharedBanks(); return Object.keys(b).map(Number).sort((a, c) => a - c).map(k => b[k]).find(x => x[0] === 0x44 && x[1] === 0x51); };
        cpu.step = v => {
          const T = m.T;
          if (T !== lastT) {
            lastT = T; const r = m.taskRam[T]; isP = true; for (let i = 0; i < 24; i++) if (r[main + i] !== hyx[main - 0x800 + i]) { isP = false; break; }
            const h = hubBank(), st = h ? h[L.dsenseAt] : 0;   // (The denizens' senses' request posted: counted as it's seen posted, each its own)
            if (st === 1 && was !== 1) posts[game] = (posts[game] || 0) + 1;
            was = st;
          }
          if (isP && cpu.PC === reply) {
            const ptr = cpu.A | cpu.X << 8, l = lookSnap(m, ptr, game);
            if (l && / look /.test(l)) lines.push(l);
            else if (l && ptr - 0x8000 === L.dsenseAt) {   // (A denizen's senses' reply: who asked, of whom, and what it says)
              const h = hubBank(), who = h[L.dsWho], whom = h[L.dsWhom], a = k => L.actor + k * L.actorSize;
              senses.push({ game, who, whom, res: h[L.dsRes], live: !!(h[a(who) + L.aName] && h[a(who) + L.aState]),
                target: whom === 0 || (whom - 1 !== who && !!(h[a(whom - 1) + L.aName] && h[a(whom - 1) + L.aState])) });
            }
          }
          step(v);
        };
        Object.defineProperty(m, 'out', { get: () => out, set: v => { let i; while ((i = v.indexOf('> quit', qpos)) >= 0) { game++; qpos = i + 6; } out = v; } });
      },
      // (The character's looks (each look reply: its request, the record of what the character perceives, the squares
      // seen and visible in every live chunk) compared with tests/data/looks.ref in order, exactly.  The denizens' senses'
      // replies vary in number and place with when the denizens hear (the minds' timing, hear1 and hear2, 2026-11-20): each
      // held to what it must say instead: asked by a live denizen, of the character or another live one, its answer of
      // the SN_* kinds alone; and every request posted answered, each game)
      check(m, out) {
        const its = this.lines || [], same = clockOf(m) === 1 ? l => l : looksSeen, senses = this.senses || [], posts = this.posts || [], f = [];
        if (process.env.DQ0LOOKS === 'write') {
          if (clockOf(m) !== 1) return ['looks.ref is written on a 1.8D board'];
          fs.writeFileSync(LOOKS_REF, its.join('\n') + '\n');
          return [];
        }
        const now = same(its), ref = same(fs.readFileSync(LOOKS_REF, 'utf8').split(/\r?\n/).filter(l => l));
        if (now.length !== ref.length) f.push(now.length + ' looks, ' + ref.length + ' in tests/data/looks.ref');
        for (let i = 0; i < Math.min(now.length, ref.length) && f.length < 4; i++) {
          if (now[i] !== ref[i]) f.push('look ' + i + ': ' + now[i].slice(0, 120) + ' (looks.ref: ' + ref[i].slice(0, 120) + ')');
        }
        if (!senses.length) f.push('no denizen\'s senses asked');
        const SN = 0x0F;   // (SN_SEEN, SN_HEARD, SN_SMELT, SN_LOOK: hub.h's)
        for (const x of senses) {
          if (!x.live) f.push('game ' + x.game + ': senses asked for actor ' + x.who + ', not a live denizen');
          if (!x.target) f.push('game ' + x.game + ': actor ' + x.who + '\'s senses asked of ' + x.whom + ', not the character nor another live denizen');
          if (x.res & ~SN) f.push('game ' + x.game + ': actor ' + x.who + '\'s senses answered ' + x.res + ', not of SN_*');
          if (f.length > 8) break;
        }
        const answered = []; for (const x of senses) answered[x.game] = (answered[x.game] || 0) + 1;
        posts.forEach((n, g) => { if (n && (answered[g] || 0) < n) f.push('game ' + g + ': ' + n + ' senses asked, ' + (answered[g] || 0) + ' answered'); });
        this.notes = ['looks ' + now.length + '; the denizens\' senses asked and answered by game: ' + posts.map((n, g) => g + ':' + (n || 0) + '/' + (answered[g] || 0)).filter((x, g) => posts[g]).join(' ')];
        return f;
      },
      sdcard: true
    },
    {
      // (A sound heard as a line's typed or its answer's to come, at the real paces: kept and told after the answer's first
      // words, one5's, 2026-11-27: dq0answer's "played put the whetstone in the sack" 111%, a rat's squeak told before the
      // line was taken; dq0letcmd's "inventory, played" a squeak told as it was typed, the Enter in its words)
      name: 'dq0soundkept', meaning: true, near: ['senses', 'time'], what: "Dingus Quest Zero's sound heard as a line is typed (one5's, 2026-11-27: a sound told as it came, its part copied in and its words made, some 184,000 cycles, under a line's keys and its Enter: dq0answer's \"played put the whetstone in the sack\" 797,427, 111%): dq0heard's dark (seed 5, down the ladder, the torch put out, the giant rats heard about), at the normal and the menacing paces and as played, each inventory's first key held after its prompt till the world tells a rat's loud step unseen on the character's stratum (the den ring's E_DEN, the shared writes), then typed: a sound heard as the line's on the line or its answer's to come is kept (main.c's snd_kept) and told after the answer's first words (You carry ... then You hear ...), never before them nor in the line's echo; every one kept told, none lost; each first letter within the user's 720,000 cycles.  At the turns pace nothing is kept (the sounds told before the prompt, as ever)",
      init: 't_rc', cycles: 2100e6,      // (1800e6 till one11: its played game's last lines at 1,741M then, past 1,800M since)
      machine: { input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 5 -c /ram/c.hm -T', ...SOUNDKEPT_T, 'quit',
        ...['dq0 -p n -s 5 -c /ram/c.hm -T', 'dq0 -p m -s 5 -c /ram/c.hm -T', DQ0_PLAYED + 'dq0 -p n -s 5 -c /ram/c.hm -T'].flatMap(g => [g, ...SOUNDKEPT, 'quit']),
        'echo $status'] })) },
      start(m) {
        this.timer = dq0Timer(m);
        dq0Asks(m, [4]);
        const H = require('../../hubgen.js').load(), L = m.dq0.layout().L, a = m.acia, read = a.read, cpu = m.cpu, step = cpu.step.bind(cpu);
        const lbl = fs.readFileSync(path.join(OS, 'obj', 'games', 'dq0', 'dq0.lbl'), 'latin1');
        const kl = /^al ([0-9A-F]+) \._snd_kept$/m.exec(lbl), KEPT = kl ? parseInt(kl[1], 16) : -1, TASK = H.off('struct hub', 'task');
        const S = this.S = { lines: [], kept: [], keys: [] };   // (lines: each inventory held for a sound { g, n, at, sound, key, enter }; kept: each sound kept { g, at, told }; keys: each key's cycle)
        let typed = '', g = -1, n = 0, last = '', w = null, was = 0;
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            S.keys.push(a.rxAt);
            if (c === 13) {
              if (/^(?:\S*\/)?dq0 -p /.test(typed)) { ++g; n = 0; }
              if (w && typed === 'inventory') { w.enter = a.rxAt; w = null; }
              last = typed;
              typed = '';
            } else if (c >= 32 && c < 127) {
              if (!typed && w && !w.key) w.key = a.rxAt;
              typed += String.fromCharCode(c);
            }
          }
          return read(r, t);
        };
        a.linePause = () => {                   // (An inventory's prompt at a real pace: its keys held till a rat's heard, 11 s at most)
          if (g < 1 || (last !== 'douse the torch' && last !== 'inventory') || n >= SOUNDKEPT.length - 2) return 0;
          w = { g, n: n++, at: cpu.cyc, sound: 0, key: 0, enter: 0 };
          S.lines.push(w);
          return 40000000;
        };
        m.dq0Watch = (k, off, v, T) => {        // (A loud step of a rat's unseen, on the character's stratum: the line's keys now)
          const h = m.dq0 && m.dq0.bank(0);
          if (!w || w.sound || !h || m.sharedBanks()[k] !== h || off !== L.dqHead) return;
          const b = m.sharedBanks()[k + L.denBank], o = ((v - 1) & (L.dqSize - 1)) * L.msg;
          if (!b || b[o] !== H.C.E_DEN || !b[o + 1] || !b[o + 3] || b[o + 14] || b[o + 12] !== h[L.pcSn]) return;
          w.sound = cpu.cyc;
          if (a.rxDelay > 1) a.rxDelay = 1;
        };
        cpu.step = v => {
          const h = m.dq0 && m.dq0.bank(0), ui = h ? h[TASK] : 0, r = ui && m.taskRam[ui];
          const x = r && KEPT >= 0 ? r[KEPT] : 0;
          if (x !== was) {                      // (snd_kept a count since rt2, the sounds kept in order: one kept a rise, the oldest told a fall)
            for (let i = was; i < x; i++) S.kept.push({ g, at: cpu.cyc, told: 0 });
            for (let i = x; i < was; i++) { const k = S.kept.find(e => !e.told); if (k) k.told = cpu.cyc; }
            was = x;
          }
          return step(v);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], notes = this.notes = [], S = this.S, pace = ['turns', 'normal', 'menacing', 'played'];
        const o = dq0Story(out).replace(/\s+/g, ' '), games = o.split('Type help for the commands.').slice(1);   // (Each game's, from its start)
        if (!/You hear [^.]*\./.test(games[0] || '')) f.push('turns: no rat heard in the dark');
        for (const k of S.kept) {
          const id = pace[k.g] + ': a sound kept at ' + k.at;
          if (k.g < 1) f.push(id + ': kept at the turns pace (told there before the prompt, as ever)');
          else if (!k.told) f.push(id + ': never told (lost)');
          else {                                // (Told in a real quiet, the user's, 2026-11-27: no key for a quarter second, rt2's)
            const last = S.keys.filter(x => x < k.told).pop();
            if (last !== undefined && k.told - last < QUIET_CYC) f.push(id + ': told ' + (k.told - last) + ' cycles after the last key, not in a quarter second\'s quiet (' + QUIET_CYC + ')');
          }
        }
        const T = [0, 1, 2, 3].map(gi => this.timer.game(gi, SOUNDKEPT.map(l => ({ line: l, want: l === 'inventory' ? 'You carry' : '*' }))));
        let kn = 0;
        for (const r of S.lines) {
          const id = pace[r.g] + ' inventory ' + (r.n + 1);
          const k = S.kept.find(x => x.g === r.g && x.at >= (r.key || r.at) && (!r.enter || x.at < r.enter + D17.first));
          const t = T[r.g].filter(x => x.line === 'inventory')[r.n];
          notes.push(id + ': a rat ' + (r.sound ? 'heard ' + (r.sound - r.at) + ' cycles after the prompt' : 'not heard in 40M') + (k ? ', kept ' + (k.at - (r.key || r.at)) + ' after its first key, told ' + (k.told ? k.told - r.enter + ' after its Enter' : 'never') : ', none kept') + '; first letter ' + (t && t.first));
          if (!r.key) { f.push(id + ': never typed'); continue; }
          if (!t || t.first === null) { f.push(id + ': no answer found (You carry)'); continue; }
          if (target(this, id + ': first letter', t.first, D17.first)) f.push(id + ': its first letter ' + t.first + ' cycles from Enter (the user\'s ' + D17.first + ')');
          if (k && k.told) {
            ++kn;
            if (k.told - r.enter < t.first) f.push(id + ': the sound kept told ' + (k.told - r.enter) + ' cycles after the Enter, before the answer\'s first letter (' + t.first + ')');
          }
        }
        for (const gi of [1, 2, 3]) {
          for (const seg of (games[gi] || '').split('> inventory ').slice(1)) {
            const a = seg.indexOf('You carry'), h = seg.indexOf('You hear');
            if (!seg.trim()) continue;   // (The line's echo after its prompt's own, redrawn: one typing)
            if (a < 0) f.push(pace[gi] + ': an inventory with no You carry: ' + seg.slice(0, 120));
            else if (h >= 0 && h < a) f.push(pace[gi] + ': a sound told between the line\'s echo and its answer: ' + seg.slice(0, 160));
          }
        }
        notes.push('sounds kept ' + S.kept.length + ', told after an inventory\'s answer ' + kn);
        if (!kn) f.push('no sound kept as a line was typed and told after its answer: the scene tests nothing');
        return f;
      },
      sdcard: true
    },
    {
      // (newsnow, 2026-12-16: news kept as a line's typed waits no longer than it must, WORLD-MODEL.md's 7, the user's
      // "Should be told as soon as possible": a heard act kept goes out before the blow it led to, which is told at once)
      name: 'dq0keptfirst', meaning: true, near: ['senses', 'fight', 'denizens'], what: "Dingus Quest Zero's news kept as a line is typed told before what's told at once (newsnow's, 2026-12-16: WORLD-MODEL.md's 7, \"a heard act goes out before the blow it led to, which is told at once\"; main.c's o_news_at and s_news_out): seed 1, at the relaxed, normal and menacing paces, each inventory's first key setting a scene in the character's light (every other denizen far off) and its other keys held till the scene's blow is posted: a bandit's blow at a giant rat (its close-in, \"The bandit closes with the giant rat.\"), its sling's shot at it (\"The bandit takes aim at the giant rat.\"), a bandit searching about and a rat's bite at it (\"The bandit starts searching about.\", \"The giant rat closes with the bandit.\"), a bandit digging at a wall with a pick and a rat's bite at it (\"The bandit sets to digging.\", a dig's den form, E_DIG), a rat's bite at the character (\"The giant rat closes with you.\"); every blow rigged to miss.  Each act and the stir as the two come into sight are kept as the line's typed (snd_kept, stir_held); the blow, told at once mid-line, comes after them, the kept news told first in the world's order; each line's first letter within the user's 720,000 cycles",
      init: 't_rc', cycles: 3600e6,
      machine: { input: dq0Typed(dq0Game({ lines: [...KF_PRE, ...KF_GAMES, 'echo $status'] })) },
      start(m) {
        this.timer = dq0Timer(m);
        const H = require('../../hubgen.js').load(), a = m.acia, read = a.read;
        const lbl = fs.readFileSync(path.join(OS, 'obj', 'games', 'dq0', 'dq0.lbl'), 'latin1'), lab = n => { const x = new RegExp('^al ([0-9A-F]+) \\._' + n + '$', 'm').exec(lbl); return x ? parseInt(x[1], 16) : -1; };
        const KEPT = lab('snd_kept'), STIR = lab('stir_held'), TASK = H.off('struct hub', 'task');
        const S = this.S = { cells: [], why: [], map: null };
        const ui = () => { const h = m.dq0 && m.dq0.bank(0), t = h ? h[TASK] : 0; return t && m.taskRam[t]; };
        let typed = '', g = -1, n = 0, cur = null;
        // (Each cell's scene: the two in the character's light (the rest far off), its blow rigged to miss, its intents)
        const scene = c => (h, L, K, at, named, sc) => {
          const live = [...Array(L.nactors).keys()].filter(k => h[at(k) + L.aState] && h[at(k) + L.aName]);
          const b = live.find(k => named(k) === 'bandit'), r = live.find(k => named(k) === 'giant rat');
          if (b === undefined || r === undefined) { S.why.push([c.g, c.cell, live.map(named)]); return; }
          const R = dq0Rec(m), x0 = h[L.pcX] | h[L.pcX + 1] << 8, y0 = h[L.pcY] | h[L.pcY + 1] << 8, now = (h[L.now] | h[L.now + 1] << 8 | h[L.now + 2] << 16 | h[L.now + 3] << 24) >>> 0;
          const put = (k, dx, dy, face) => {
            const o = at(k), q = R.at(h[o + L.aDen]), x = x0 + dx, y = y0 + dy;
            h[o + L.aX] = R.mem[q + R.X] = x & 255; h[o + L.aX + 1] = R.mem[q + R.X + 1] = x >> 8;
            h[o + L.aY] = R.mem[q + R.Y] = y & 255; h[o + L.aY + 1] = R.mem[q + R.Y + 1] = y >> 8;
            h[o + L.aSn] = R.mem[q + R.SN] = h[L.pcSn];
            h[o + L.aState] = 1; h[o + L.aPos] = K.POS_STANDING; h[o + L.aDoing] = K.DO_WAIT; h[o + L.aFace] = face;
            h[o + L.aAttitude] = R.mem[q + R.ATTITUDE] = K.AT_INDIFFERENT;
            const far = (now + 9000) >>> 0;     // (Its mind quiet: the intent the test's alone)
            for (let i = 0; i < 4; i++) h[o + L.aReady + i] = far >>> (8 * i) & 255;
          };
          const who = c.cell === 'you' ? [r] : [b, r], DX = [0, 1, 1, 1, 0, -1, -1, -1], DY = [-1, -1, 0, 1, 1, 1, 0, -1];
          let dg = null;
          if (c.cell === 'dig') {               // (A floor square near the character with a wall or rock beside it, the bandit's to dig at,
            //   and a floor square beside it, the rat's: the nearest found)
            const sn = h[L.pcSn], fl = (dx, dy) => (dx || dy) && [K.T_FLOOR, K.T_CORR].includes(kfTile(m, sn, x0 + dx, y0 + dy));
            for (const [dx, dy] of [[0, 1], [1, 0], [0, -1], [-1, 0], [1, 1], [-1, 1], [1, -1], [-1, -1], [0, 2], [2, 0], [0, -2], [-2, 0]]) {
              const hw = fl(dx, dy) && [0, 2, 4, 6].find(d => [K.T_WALL, K.T_ROCK].includes(kfTile(m, sn, x0 + dx + DX[d], y0 + dy + DY[d])));
              const hr = hw !== false && hw !== undefined ? [0, 2, 4, 6].find(d => d !== hw && fl(dx + DX[d], dy + DY[d])) : undefined;
              if (hr !== undefined) { dg = { dx, dy, hw, hr, wx: x0 + dx + DX[hw], wy: y0 + dy + DY[hw] }; break; }
            }
            if (!dg) { S.why.push([c.g, c.cell, 'no floor beside a wall near the character']); return; }
          }
          dq0Alone(m, h, L, K, at, who);
          if (c.cell === 'you') put(r, 0, 1, 0);   // (Before the character, facing it)
          else if (dg) { put(b, dg.dx, dg.dy, dg.hw); put(r, dg.dx + DX[dg.hr], dg.dy + DY[dg.hr], (dg.hr + 4) & 7); }   // (The bandit facing its wall, the rat facing it)
          else { put(b, -1, 2, 2); put(r, 0, 2, 6); }   // (Side by side ahead of it, in its light, facing each other)
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
          sc.rig([{ kind: 'ATTACK', faces: [99, 99] }]);   // (Every blow a marginal failure: missed or blocked)
          sc.well(b); sc.well(r);               // (Each well: a cell before's fall undone)
          c.b = b; c.r = r; c.foe = c.cell === 'you' ? 0 : c.cell === 'search' || c.cell === 'dig' ? b + 1 : r + 1;
          if (c.cell === 'melee') { c.striker = b; c.attack = (h, L, K) => dq0Intent(h, L, K.I_ATTACK, b, { a: r + 1, b: K.Z_MID }); }   // (Its attack a scene of its own, once its stir's posted: the watch's)
          else if (c.cell === 'shot') {         // (The sling in its hand, the stones on it, its own things laid down)
            const did = h[at(b) + L.aDid] | h[at(b) + L.aDid + 1] << 8;
            let sling = null, stones = null;
            kfStore(m, L, (i, ib, io) => {
              if (ib[io + L.iWhere] === K.IW_DEN && (ib[io + L.iOwner] | ib[io + L.iHide] << 8) === did && (ib[io + L.iFlags] & 2)) kfLay(ib, io, L, K, h[L.pcSn], x0 - 1, y0 + 2);
              if (ib[io + L.iKind] === K.KI_SLING && !sling) sling = [ib, io];
              if (ib[io + L.iKind] === K.KI_STONES && !stones) stones = [ib, io];
            });
            if (!sling || !stones) { S.why.push([c.g, c.cell, 'no sling or stones']); return; }
            kfHold(...sling, L, K, did);
            kfHold(...stones, L, K, did); stones[0][stones[1] + L.iFlags] &= ~2;
            c.striker = b;
            dq0Intent(h, L, K.I_ATTACK, b, { a: r + 1, b: K.Z_MID | K.AIM_SHOT });
          } else if (c.cell === 'search') {
            c.striker = r;
            dq0Intent(h, L, K.I_TAKE, b, { a: K.TW_SEARCH, b: 0, w1: x0 - 1, w2: y0 + 2, t: 0 });
            dq0Intent(h, L, K.I_ATTACK, r, { a: b + 1, b: K.Z_MID });
          } else if (c.cell === 'dig') {        // (The pick in its hands, its own things laid down; its dig at the wall (a folk's: its tools
            //   the world's to look at), the rat's attack at it)
            const did = h[at(b) + L.aDid] | h[at(b) + L.aDid + 1] << 8;
            let pick = null;
            kfStore(m, L, (i, ib, io) => {
              if (ib[io + L.iWhere] === K.IW_DEN && (ib[io + L.iOwner] | ib[io + L.iHide] << 8) === did && (ib[io + L.iFlags] & 2)) kfLay(ib, io, L, K, h[L.pcSn], x0 + dg.dx, y0 + dg.dy);
              if (ib[io + L.iKind] === K.KI_PICK && !pick) pick = [ib, io];
            });
            if (!pick) { S.why.push([c.g, c.cell, 'no pick']); return; }
            kfHold(...pick, L, K, did);
            c.striker = r;
            dq0Intent(h, L, K.I_KIT, b, { a: K.KT_DIG, b: dg.hw, w1: dg.wx, w2: dg.wy, x: [0xFF, 0xFF, 0, 0] });
            dq0Intent(h, L, K.I_ATTACK, r, { a: b + 1, b: K.Z_MID });
          } else { c.striker = r; dq0Intent(h, L, K.I_ATTACK, r, { a: 0, b: K.Z_MID }); }
        };
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (/^(?:\S*\/)?dq0 -p /.test(typed)) { ++g; n = 0; }
              else if (g >= 0) {
                if (typed === 'wait 1 minute' && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, (h, L, K, at) => dq0Alone(m, h, L, K, at, []), null, 'dq0keptfirst\'s wait', true);
                n++;
              }
              if (cur && !cur.enter) cur.enter = a.rxAt;
              cur = null;
              typed = '';
            } else if (c >= 32 && c < 127) {
              if (!typed && g >= 0 && n >= 2 && !(n & 1) && n <= 2 * KF_CELLS.length && m.dq0 && m.dq0.bank(0)) {   // (A cell's line's first key: its scene, the rest held)
                cur = { g, cell: KF_CELLS[(n - 2) >> 1], key: a.rxAt, pos: m.out.length, blow: 0, kept: -1, stir: -1, acts: [] };
                S.cells.push(cur);
                a.rxDelay = KF_HOLD;
                dq0SceneNow(m, scene(cur), null, 'dq0keptfirst ' + cur.cell, false);
              }
              typed += String.fromCharCode(c);
            }
          }
          return read(r, t);
        };
        m.dq0Watch = (k, off, v) => {             // (The cell's den ring: its acts, its striker's first blow: the keys let go after it;
          //   the world's ring: its first stir posted, the bodies' look's E_VIEW V_STIR)
          const h = m.dq0 && m.dq0.bank(0), { L } = m.dq0.layout();
          if (!cur || cur.enter || !h || m.sharedBanks()[k] !== h) return;
          if (off === L.eqHead) {
            const q = L.eq + ((v - 1) & (L.eqSize - 1)) * L.msg;
            if (h[q] === H.C.E_VIEW && !h[q + 1] && h[q + L.mW1] === H.C.V_STIR && !cur.stirAt) {
              cur.stirAt = m.cpu.cyc;
              if (cur.attack) { dq0SceneNow(m, cur.attack, null, 'dq0keptfirst melee\'s attack', false); cur.attack = null; }   // (The minds, the senses and the world at work again at once: else its blow could be first)
            }
            return;
          }
          if (off !== L.dqHead) return;
          const b = m.sharedBanks()[k + L.denBank], o = ((v - 1) & (L.dqSize - 1)) * L.msg;
          if (!b) return;
          if ((b[o] === H.C.E_DEN || b[o] === H.C.E_DIG) && (b[o + 1] === cur.b + 1 || b[o + 1] === cur.r + 1)) cur.acts.push([b[o + 1] - 1, b[o] === H.C.E_DIG ? KF_DIGACT : b[o + 2], m.cpu.cyc]);
          if (b[o] === H.C.E_FIGHT && cur.striker !== undefined && b[o + 1] === cur.striker + 1 && b[o + 2] === cur.foe && !cur.blow) {
            cur.blow = m.cpu.cyc;
            const r = ui();
            cur.kept = r && KEPT >= 0 ? r[KEPT] : -1;
            cur.stir = r && STIR >= 0 ? r[STIR] : -1;
            if (a.rxDelay > KF_AFTER) a.rxDelay = KF_AFTER;   // (Its words told mid-line; the line's other keys after them)
          }
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], notes = this.notes = [], S = this.S, { K } = m.dq0.layout();
        if (S.why.length) f.push('a scene not set: ' + JSON.stringify(S.why));
        const ACTS = {                          // (Each cell's acts, its blow: the words told)
          melee: { acts: [['DE_FIGHTS', /The bandit closes with the giant rat\./]], blow: /The bandit strikes at the giant rat/ },
          shot: { acts: [['DE_AIMS', /The bandit takes aim at the giant rat\./]], blow: /The bandit shoots at the giant rat/ },
          search: { acts: [['DE_SEARCHES', /The bandit starts searching about\./], ['DE_FIGHTS', /The giant rat closes with the bandit\./]], blow: /The giant rat bites at the bandit/ },
          dig: { acts: [['E_DIG', /The bandit sets to digging\./], ['DE_FIGHTS', /The giant rat closes with the bandit\./]], blow: /The giant rat bites at the bandit/ },
          you: { acts: [['DE_CLOSES', /The giant rat closes with you\./]], blow: /The giant rat bites at you/ }
        };
        const DE = n => n === 'E_DIG' ? KF_DIGACT : K[n] !== undefined ? K[n] : require('../../hubgen.js').load().C[n];
        S.cells.forEach((c, i) => {
          const id = KF_PACES_NAME[c.g] + ' ' + c.cell, A = ACTS[c.cell], next = S.cells[i + 1];
          const p = dq0Prose(m.out.slice(c.pos, next ? next.pos : undefined));   // (m.out's: the cells' places in it)
          if (!c.blow) { f.push(id + ': no blow posted with its line\'s keys held (' + KF_HOLD + ' cycles)'); return; }
          if (c.kept < 1) f.push(id + ': nothing kept as its blow was posted (snd_kept ' + c.kept + '): the scene tests nothing');
          const bi = p.search(A.blow);
          if (bi < 0) { f.push(id + ': its blow not told: ' + A.blow + ': ' + p.slice(0, 300)); return; }
          // (The acts in the world's order, the den ring's; each told, in that order, before the blow)
          const order = A.acts.map(([de, re]) => ({ de, re, at: c.acts.findIndex(e => e[1] === DE(de)), told: p.search(re) }));
          for (const x of order) {
            if (x.at < 0) f.push(id + ': its act ' + x.de + ' not posted: ' + JSON.stringify(c.acts));
            if (x.told < 0) f.push(id + ': its act not told: ' + x.re);
            else if (x.told > bi) f.push(id + ': an act kept told after the blow told at once (' + x.re + ' after ' + A.blow + '): ' + JSON.stringify(p.slice(Math.max(0, bi - 60), x.told + 60)));
          }
          const byWorld = order.filter(x => x.at >= 0 && x.told >= 0).sort((x, y) => x.at - y.at);
          for (let j = 1; j < byWorld.length; j++) if (byWorld[j].told < byWorld[j - 1].told) f.push(id + ': the acts kept told out of the world\'s order: ' + byWorld[j - 1].re + ' came first');
          // (The stir as the two come into sight: posted before the blow (the world's ring is read first), or held as the blow
          //   came, told before it; posted after it, after it; the melee's two come into sight, its stir posted)
          const si = p.search(/Something stirs/), sb = (c.stirAt && c.stirAt < c.blow) || c.stir > 0;
          if (c.cell === 'melee' && !c.stirAt && c.stir < 1) f.push(id + ': no stir posted as the two came into sight');
          if (sb && (si < 0 || si > bi)) f.push(id + ': the stir posted before the blow told after it (' + si + ', ' + bi + '): ' + p.slice(0, 400));
          notes.push(id + ': blow ' + (c.blow - c.key) + ' after the first key, kept ' + c.kept + ', stir held ' + c.stir + ', stir posted ' + (c.stirAt ? c.stirAt - c.blow : 'none') + ' from the blow, acts ' + JSON.stringify(c.acts.map(e => e.slice(0, 2))));
        });
        if (S.cells.length !== KF_PACES.length * KF_CELLS.length) f.push(S.cells.length + ' cells, not ' + KF_PACES.length * KF_CELLS.length);
        for (let gi = 0; gi < KF_PACES.length; gi++) {   // (Each line's first letter: the user's 720,000)
          const T = this.timer.game(gi, KF_LINES.map(l => ({ line: l, want: l === 'inventory' ? 'You carry' : '*' })));
          T.forEach((t, j) => {
            const id = KF_PACES_NAME[gi] + ' ' + KF_LINES[j] + ' ' + j;
            if (/^wait/.test(KF_LINES[j])) return;   // (The scene's own waits: a minute's)
            if (!t || t.first === null) f.push(id + ': no answer found');
            else if (target(this, id + ': first letter', t.first, D17.first)) f.push(id + ': its first letter ' + t.first + ' cycles from Enter (the user\'s ' + D17.first + ')');
            else notes.push(id + ': first letter ' + t.first + ', pause ' + t.pause);
          });
        }
        return f;
      },
      sdcard: true
    },
    {
      // (newsnow, 2026-12-16: news kept through lines typed ahead told after each line's answer, WORLD-MODEL.md's 7, the
      // user's "Again, should be told right away")
      name: 'dq0keptahead', meaning: true, near: ['senses', 'denizens'], what: "Dingus Quest Zero's news kept through lines typed ahead told after each line's answer (newsnow's, 2026-12-16: WORLD-MODEL.md's 7, \"with lines typed ahead the news is told after each line's answer, not kept to the last\"; main.c's o_line_free and news_wait): seed 1, at the relaxed, normal and menacing paces, every denizen sent far off, six waits of a round each typed ahead at once, and as each of the first three begins a denizen put in the character's light (each a stir as the world looks at the bodies, its look held for the lines typed ahead three seconds at most, dq0w.c's keys_hold); each thing the UI keeps for its quiet (a stir, a sound, a look's rest) told after the answer of the line it came in (\"Time passes.\"), before the next line's answer, not after the last line's, at least one of them kept before the last line; each in a real quiet (no key for a quarter second); then an inventory, its first letter within the user's 720,000 cycles",
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: [...KF_PRE, ...KA_GAMES, 'echo $status'] })).split('\u0101' + KA_AHEAD).join('').split('\u0101' + KA_LATE).join('\u0100'.repeat(70)) },
      start(m) {
        this.timer = dq0Timer(m);
        const H = require('../../hubgen.js').load(), a = m.acia, read = a.read, cpu = m.cpu, step = cpu.step.bind(cpu);
        const lbl = fs.readFileSync(path.join(OS, 'obj', 'games', 'dq0', 'dq0.lbl'), 'latin1'), lab = n => { const x = new RegExp('^al ([0-9A-F]+) \\._' + n + '$', 'm').exec(lbl); return x ? parseInt(x[1], 16) : -1; };
        const KEPT = [lab('snd_kept'), lab('stir_held'), lab('rest_kept')], WHAT = ['sound', 'stir', 'look\'s rest'], TASK = H.off('struct hub', 'task');
        const S = this.S = { takes: [], why: [], keys: [], eps: [], group: [] };   // (takes: each wait begun (its E_TIME) { g, at }; eps: each thing kept { g, what, at, pos, told })
        let typed = '', g = -1, n = 0, on = false, j = 0, was = [0, 0, 0];
        // (The set line's scene (its inventory's Enter, the line waiting for it): every denizen far off and quiet, the minds'
        //   records too; then as each of the first three waits begins (its E_TIME), one of them put in the character's
        //   light, the world's own bytes alone (its body's square, its facing: its mind's record far off still, quiet), a
        //   stir as the world looks at the bodies)
        const live = (h, L, at) => [...Array(L.nactors).keys()].filter(k => h[at(k) + L.aState] && h[at(k) + L.aName]);
        const set = gi => (h, L, K, at) => {
          if (live(h, L, at).length < KA_AT.length) { S.why.push([gi, 'set', live(h, L, at).length]); return; }
          dq0Alone(m, h, L, K, at, []);
        };
        const scene = (gi, jj) => (h, L, K, at, named) => {
          const k = live(h, L, at)[jj], x0 = h[L.pcX] | h[L.pcX + 1] << 8, y0 = h[L.pcY] | h[L.pcY + 1] << 8;
          if (k === undefined) { S.why.push([gi, jj]); return; }
          const o = at(k), x = x0 + KA_AT[jj][0], y = y0 + KA_AT[jj][1];
          h[o + L.aX] = x & 255; h[o + L.aX + 1] = x >> 8; h[o + L.aY] = y & 255; h[o + L.aY + 1] = y >> 8;
          h[o + L.aSn] = h[L.pcSn]; h[o + L.aPos] = K.POS_STANDING; h[o + L.aFace] = KA_AT[jj][2];
          h[L.denSeq] = h[L.denSeq] + 1 & 255;
        };
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            S.keys.push(a.rxAt);
            if (c === 13) {
              if (/^(?:\S*\/)?dq0 -p /.test(typed)) { ++g; n = 0; on = false; }
              else if (g >= 0) {
                if (typed === 'inventory' && n === 2 && m.dq0 && m.dq0.bank(0)) dq0SceneNow(m, set(g), null, 'dq0keptahead\'s inventory', true);
                if (typed === KA_WAIT && !on && n === 3) { on = true; j = 0; S.group.push({ g, pos: m.out.length }); }   // (The first wait's Enter)
                n++;
              }
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
        m.dq0Watch = (k, off, v) => {             // (Each wait begun (the world's E_TIME, the character's): the first three (KA_AT) their scenes then
          const h = m.dq0 && m.dq0.bank(0), { L } = m.dq0.layout();
          if (!h || m.sharedBanks()[k] !== h || off !== L.eqHead) return;
          const o = L.eq + ((v - 1) & (L.eqSize - 1)) * L.msg;
          if (h[o] !== H.C.E_TIME || h[o + 1] || !on || j >= KA_N) return;
          S.takes.push({ g, at: cpu.cyc });
          if (j < KA_AT.length) dq0SceneNow(m, scene(g, j), null, 'dq0keptahead ' + j, false);
          if (++j === KA_N) on = false;
        };
        cpu.step = vv => {                        // (Each thing the UI keeps for its quiet, and its telling: snd_kept's count (oldest
          //   told first), stir_held's, rest_kept's; from the first wait's Enter)
          const h = m.dq0 && m.dq0.bank(0), ui = h ? h[TASK] : 0, r = ui && m.taskRam[ui];
          if (r) {
            const x = KEPT.map(z => z >= 0 ? r[z] : 0);
            for (let i = 0; i < 3; i++) {
              const c = i ? !!x[i] - !!was[i] : x[i] - was[i];
              for (let z = 0; z < c; z++) S.eps.push({ g, what: WHAT[i], at: cpu.cyc, pos: m.out.length, told: null, on: S.group.some(q => q.g === g) });
              for (let z = 0; z < -c; z++) { const e = S.eps.find(q => q.what === WHAT[i] && !q.told); if (e) e.told = { at: cpu.cyc, pos: m.out.length }; }
            }
            was = x;
          }
          return step(vv);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], notes = this.notes = [], S = this.S;
        if (S.why.length) f.push('a scene not set: ' + JSON.stringify(S.why));
        for (let gi = 0; gi < KF_PACES.length; gi++) {
          const id = KF_PACES_NAME[gi], tk = S.takes.filter(t => t.g === gi), G = S.group.find(x => x.g === gi), end = S.group.find(x => x.g > gi);
          if (!G || tk.length !== KA_N) { f.push(id + ': ' + tk.length + ' waits begun, not ' + KA_N); continue; }
          // (The waits' answers, "Time passes." each (the first as it's parsed, the rest as the world's E_TIME comes: task.c's),
          //   counted in the story from the first wait's Enter; each thing kept from then told after the answer of the line it
          //   came in (the line begun: its answer told, or its E_TIME posted), before the next line's answer, the last
          //   line's before the inventory typed after it)
          const said = pos => (dq0Prose(m.out.slice(G.pos, pos)).match(KA_ANSWER) || []).length;
          const inv = dq0Prose(m.out.slice(G.pos, end ? end.pos : undefined)).indexOf('> inventory'), invAt = x => dq0Prose(m.out.slice(G.pos, x)).length - 1;
          let early = 0;
          for (const e of S.eps.filter(q => q.g === gi && q.on)) {
            const line = Math.max(said(e.pos), tk.filter(t => t.at <= e.at).length), told = e.told && said(e.told.pos);
            notes.push(id + ': a ' + e.what + ' kept at ' + e.at + ' in wait ' + line + '\'s, told at ' + (e.told ? e.told.at + ' after ' + told + ' answers' : 'none'));
            if (line < KA_N) early++;
            if (!e.told) f.push(id + ': a ' + e.what + ' kept in wait ' + line + '\'s never told');
            else if (told > line) f.push(id + ': a ' + e.what + ' kept in wait ' + line + '\'s told after ' + told + ' waits\' answers, kept past the next line\'s: ' + JSON.stringify(dq0Prose(m.out.slice(G.pos, e.told.pos)).slice(-400)));
            else if (inv >= 0 && invAt(e.told.pos) > inv) f.push(id + ': a ' + e.what + ' kept in the last wait told after the next line\'s echo');
          }
          if (!early) f.push(id + ': nothing kept before the last line (the test\'s scene not met)');
        }
        for (const e of S.eps.filter(q => q.on && q.told)) {   // (Told in a real quiet, rt2's: no key for a quarter second)
          const k = S.keys.filter(x => x < e.told.at).pop();
          if (k !== undefined && e.told.at - k < QUIET_CYC) f.push(KF_PACES_NAME[e.g] + ': a ' + e.what + ' kept told ' + (e.told.at - k) + ' cycles after the last key, not in a quarter second\'s quiet');
        }
        for (let gi = 0; gi < KF_PACES.length; gi++) {
          const T = this.timer.game(gi, KA_LINES.map(l => ({ line: l, want: l === 'inventory' ? 'You carry' : '*' })));
          T.forEach((t, jj) => {
            const id = KF_PACES_NAME[gi] + ' ' + KA_LINES[jj] + ' ' + jj;
            if (KA_LINES[jj] !== 'look' && KA_LINES[jj] !== 'inventory') return;   // (The waits' answers at their ends)
            if (!t || t.first === null) f.push(id + ': no answer found');
            else if (target(this, id + ': first letter', t.first, D17.first)) f.push(id + ': its first letter ' + t.first + ' cycles from Enter (the user\'s ' + D17.first + ')');
            else notes.push(id + ': first letter ' + t.first + ', pause ' + t.pause);
          });
        }
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0heard', what: 'Dingus Quest Zero\'s denizens\' events perceived by some and not others (DENIZENS.md: events), by the denizens\' events, what the character perceives and the YM2151\'s key-ons: down the ladder at seed 5, the torch put out: in the dark the giant rats move about unseen (their steps told, none on a square the character sees; none seen, nothing told as stirring) but heard, near enough for the character\'s hearing (the referee\'s), by the way they lie (SOUND.md: the UI\'s "You hear a scurrying to your right."), and played as they\'re heard (the sound task\'s: the YM2151\'s channels 4-6, on the side they lie: a rat to the right on the right speaker); the turns pace, the denizens kept up a slice at a time; its cave, seed 5\'s small stratum, irregular, every square reached',
      init: 't_rc', cycles: 700e6,
      machine: { ymLog: true, input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 5 -c /ram/c.hm -T', 'd',
        'douse the torch', 'wait', 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], x = T.of('douse the torch'), w = T.of('wait'), ons = YM_KEYPANS(m);
        if (!x.after || !x.after.sight || !x.after.sight.dark) f.push('not dark, the torch put out');
        const dark = [x, w], steps = dark.flatMap(t => dq0Ev(t, 'E_DEN', { de: 'DE_MOVED' }));
        if (!steps.length) f.push('the rats not moving about in the dark');
        if (steps.some(e => e.seen)) f.push('a rat\'s step on a square the character sees, in the dark');
        for (const t of dark) {
          if (t.after && t.after.sight && t.after.sight.dens.length) f.push(t.line + ': a rat seen in the dark');
          dq0Never(f, t, 'E_VIEW', { why: 'V_STIR' }, t.line + ': a stirring told in the dark');
        }
        const o = dq0Prose(out), seg = o.slice(o.indexOf('> douse the torch'), o.indexOf('> quit'));
        if (!/You hear [^.]* to your right\./.test(seg)) f.push('the rats not heard to the right');
        if (o.includes('You hear something')) f.push('a sound told without its words (the sound task\'s table not in the hub)');
        if (!ons.some(k => k === '4R' || k === '5R' || k === '6R')) f.push('no rat played on the right: ' + ons.join(' '));
        if (ons.some(k => !/^[456]/.test(k))) f.push('a key-on off the sound task\'s channels: ' + ons.join(' '));
        this.notes = ['the YM2151\'s key-ons: ' + ons.join(' ')];
        f.push(...caveReport(m, 1, 1));
        return f;
      },
      sdcard: true
    },
    {
      // (Seed 7: the kitchen the character begins in lit by its own torches; its south door's dart trap set off as
      // it's opened, then down the passage into a dark hall and to its far side, 14 squares from the kitchen's door,
      // facing back up the passage: a weak-eyed character's look reaches 4)
      name: 'dq0glow', what: 'Dingus Quest Zero\'s lights seen far off and eyes adapting to the dark (DUNGEON.md: perception as layers; the user\'s, 2026-10-16: "if I am standing in the dark, I should be able to see other light sources from much further away"; eyes take minutes to the dark), by what the character perceives (the senses\' record: the lights far off, the eyes dazzled): at seed 7, a weak-eyed character (Eyesight 4: its look reaches 4 squares) in a dark hall 14 squares from the lit kitchen\'s open door (lit by its sconce\'s torch, the character\'s first: nobody keeps it lit, slice 4.1\'s), up a straight passage: holding its torch, no light far off (its eyes used to the torch\'s light); its torch put out: at once nothing far off (its eyes still used to the torch), after 2 minutes still nothing, after 3 minutes and 20 seconds a faint glow far off ahead, after 5 minutes a light (16 b / (4 + a): 19 squares, its eyes used to the dark; the eyes the senses\', a 16th of a light level each 1.9 s darker); its torch lit again, dazzled a moment, and the light lost (dq0dark\'s, in it)',
      init: 't_rc', cycles: 700e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['cp /ram/c.hm /ram/w.hm', 'echo att eye 4 >> /ram/w.hm',
        'dq0 -p t -s 7 -c /ram/w.hm', 'light the torch in the sconce', 'face north', 'open the door behind me', 's', 'move south 4 squares', 'face north', 'look', 'douse the torch', 'where',
        ...Array(12).fill('z'), 'where', ...Array(8).fill('z'), 'where', ...Array(10).fill('z'), 'where', 'light the torch', 'z', 'look', 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      check(m) {
        const T = dq0Turns(m), f = [], looks = T.filter(t => t.line === 'look' || t.line === 'where'), x = T.of('douse the torch'), lt = T.of('light the torch');
        if (looks.length !== 6) return ['the looks not typed'];
        const glows = t => t.after && t.after.sight ? t.after.sight.glows : [{ how: '?' }], ahead = (t, how) => glows(t).some(g => g.rel === 0 && g.how === how);
        const at = ['holding the torch', 'at once in the dark', 'after 2 minutes'];
        looks.slice(0, 3).forEach((t, i) => { if (glows(t).length) f.push('a light far off seen ' + at[i] + ': ' + JSON.stringify(glows(t))); });
        if (!x.after || !x.after.sight || !x.after.sight.dark) f.push('not dark, the torch put out');
        if (!ahead(looks[3], 'GL_GLOW')) f.push('no faint glow ahead after 3 minutes 20: ' + JSON.stringify(glows(looks[3])));
        if (!ahead(looks[4], 'GL_LIGHT')) f.push('no light far off ahead after 5 minutes: ' + JSON.stringify(glows(looks[4])));
        if (!lt.after || !lt.after.sight || !lt.after.sight.dazzled) f.push('not dazzled, the torch lit again');
        if (glows(lt).length || glows(looks[5]).length) f.push('the light far off still seen, the torch lit');
        if (!looks[5].after || looks[5].after.sight.dazzled) f.push('still dazzled a round after');
        return f;
      },
      sdcard: true
    },
    {
      // (The sound task's scene, dq0s -t: the character faces north, its hearing 5; then the YM2151's key-ons, each
      // with its speakers: the rat's three hits on the right, the squeak on the left, the growl on both, the
      // yapping on the right, the bear's tread in its place on the left; nothing on 0-3 or 7, the music's and bell's)
      name: 'dq0sound', what: 'Dingus Quest Zero\'s sound (SOUND.md, the user: "if I am facing N and the sound is coming from the E, then I hear it in my right ear"; dq0s -t, its scene): a giant rat\'s step two squares east of a character facing north played on the right speaker (the YM2151\'s channel 4, its RL bits); then five sources at once, more than the three channels: the three loudest played (the squeak to the left on the left, the growl ahead on both, the yapping behind a shut door muffled, on the right), the two quietest not; and a bear\'s tread beside it, louder, in the quietest\'s place; the music\'s and the bell\'s channels left alone',
      meaning: true,
      init: 't_rc', cycles: 200e6,
      machine: { ymLog: true, input: 'ā/sd/0/games/lib/dq0/dq0s -t /sd/0/games/lib/dq0\rāecho $status\r' },
      expect: ['1 a scurrying: channel 4, right, level 48\n3 a squeak: channel 4, left, level 76\n' +
        '2 a low growl: channel 5, both, level 64\n6 a yapping: channel 6, right, muffled, level 52\n' +
        '4 a shuffling tread: not played, level 39\n5 a dry clatter: not played, level 36\n' +
        '7 a heavy tread: channel 6, left, in place of 6, level 97\n%', '% echo $status\n\n%'],
      check(m) {
        const ons = YM_KEYPANS(m), f = [], want = ['4R', '4L', '5B', '6R', '6L'];
        let i = 0;
        for (const o of ons) if (o === want[i]) i++;
        if (ons[0] !== '4R') f.push('the rat to the east not first, on the right: ' + ons.join(' '));
        if (i < want.length) f.push('the key-ons not ' + want.join(', ') + ' in turn: ' + ons.join(' '));
        if (ons.some(o => !/^[456]/.test(o))) f.push('a key-on off the sound task\'s channels: ' + ons.join(' '));
        if (m.ym.lost) f.push(m.ym.lost + ' writes to the YM2151 while it was busy');
        this.notes = ['the YM2151\'s key-ons: ' + ons.join(' ')];
        return f;
      },
      sdcard: true
    },
    {
      // (With a Vera X: the noises on the PSG's voices first (20-23: voices 12-15), so all five played and the
      // bear's tread on a voice free; the voices' speakers as they were last: the rat east's 12, then the
      // tread's behind (both); the clatter's (east: right) on 13, the bear's tread (west: left) on 14)
      name: 'dq0soundx', what: 'Dingus Quest Zero\'s sound with a Vera X (dq0s -t): the PSG\'s voices 12-15 the sound task\'s too, seven channels: a rat\'s scurrying to the east on voice 12 on the right, the five sources at once all played (the noises on the PSG, the tones on the YM2151), the bear\'s tread on a voice free, on the left',
      meaning: true,
      init: 't_rc', cycles: 200e6,
      machine: { ymLog: true, vera: true, input: 'ā/sd/0/games/lib/dq0/dq0s -t /sd/0/games/lib/dq0\rāecho $status\r' },
      expect: ['1 a scurrying: channel 20, right, level 48\n3 a squeak: channel 4, left, level 76\n' +
        '2 a low growl: channel 5, both, level 64\n6 a yapping: channel 6, right, muffled, level 52\n' +
        '4 a shuffling tread: channel 20, both, level 39\n5 a dry clatter: channel 21, right, level 36\n' +
        '7 a heavy tread: channel 22, left, level 97\n%', '% echo $status\n\n%'],
      check(m) {
        const f = [], lr = v => '-LRB'[m.vera.psg[4 * v + 2] >> 6], ons = v => m.vera.psgOns.filter(k => k.startsWith('voice ' + v + ' ')).length;
        for (const [v, n, s] of [[12, 4, 'B'], [13, 3, 'R'], [14, 2, 'L']]) {
          if (ons(v) < n) f.push('PSG voice ' + v + ' on ' + ons(v) + ' times, not ' + n);
          if (lr(v) !== s) f.push('PSG voice ' + v + '\'s speakers ' + lr(v) + ', not ' + s);
        }
        if (ons(15)) f.push('PSG voice 15 on: nothing played there');
        this.notes = ['the PSG\'s voices on: ' + m.vera.psgOns.map(k => k.split(' ')[1]).join(' ')];
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0darklook', asks: true, initiative: true, reach: true, bearings: true, outfit: true, near: ['senses', 'gear'], what: 'Dingus Quest Zero\'s look in the dark (the user\'s, 2026-11-03, DECISIONS.md\'s: "if I say `look around` it should really fell around, looking for things in the environment (on the floor, the walls)"; asked, the same as feel around, in the light as they are, blind as dark, things on walls as well as the floor, and what it finds taken next): at seed 3 in a kitchen, its torch put out: a look and a look around each what its hands tell at once, then the search nearby, its minute, finding the pot and the well on the floor and the sconce on the wall; "look for the pot" by touch; taken next, the sconce\'s torch to a free hand, a second, no pack off (the user\'s, any thing from a fixture), the pack only with both hands full.  Blind in the light the same; in the light a look takes no time; in shock or busy, not here',
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ char: 'hmchar -q -s 3 -o /ram/c.hm', lines: ['dq0 -p t -s 3 -c /ram/c.hm -a', 'look', 'look around', 'put out the torch', 'look', 'look around', 'look for the pot', 'take the torch from the sconce', 'inventory', 'quit',
        'dq0 -p t -s 3 -c /ram/c.hm -a', 'look', 'blinded', 'turn around', 'look', 'quit',
        'dq0 -p t -s 3 -c /ram/c.hm -a -k sword', 'take the torch from the sconce', 'inventory', 'quit',
        'dq0 -p t -s 3 -c /ram/c.hm -a', 'take the torch', 'inventory', 'quit',
        'echo $status'] })) },
      start(m) {
        const a = m.acia, read = a.read;
        let typed = '', on = 0;
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            if (a.rx === 13) { if (typed === 'blinded') on = 1; if (/^quit/.test(typed)) on = 0; typed = ''; } else if (a.rx >= 32) typed += String.fromCharCode(a.rx);
            const h = on && m.dq0 && m.dq0.bank(0);
            if (h) { const { L } = m.dq0.layout(); h[L.pcsum + L.sCond + 1] |= require('../../hubgen.js').load().C.C_BLINDED >> 8; }   // (rs.h's C_BLINDED, its high byte: held on, as dq0blind's)
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out);
        const games = []; for (let i = s.indexOf('% dq0 '); i >= 0; i = s.indexOf('% dq0 ', i + 1)) games.push(i);
        const seg = (g, line, n = 1) => { const e = '> ' + line + ' > ' + line; let i = games[g - 1]; for (let k = 0; k < n && i >= 0; k++) i = s.indexOf(e, i + 1);
          if (i < 0) { f.push('game ' + g + ': "' + line + '" not answered'); return ''; } const j = s.indexOf(' > ', i + e.length); return s.slice(i + e.length, j < 0 ? s.length : j); };
        const has = (g, line, w, n) => { if (!(w.test ? w.test(seg(g, line, n)) : seg(g, line, n).includes(w))) f.push('game ' + g + ', ' + line + ': not told ' + w + ': ' + seg(g, line, n).slice(0, 400)); };
        const never = (g, line, w, n) => { if (seg(g, line, n).includes(w)) f.push('game ' + g + ', ' + line + ': told ' + w); };
        const gk = {}; T.forEach((t, k) => { if (/^dq0 /.test(t.line)) gk[Object.keys(gk).length + 1] = k; });
        const dt = (g, line, tenths, n = 1) => { let k = gk[g], t; for (let i = 0; i < n; i++) { t = T.of(line, k); k = t.k + 1; } const d = t.at && t.after ? t.after.now - t.at.now : null; if (d !== tenths) f.push('game ' + g + ', ' + line + ' (' + n + '): ' + d + ' tenths, not ' + tenths); };
        // (In the light, as they were)
        for (const l of ['look', 'look around']) { never(1, l, 'You feel about'); dt(1, l, 0); }
        // (In the dark, feel around: the hands' words, then the search; floor and wall)
        for (const [l, n] of [['look', 2], ['look around', 2]]) {
          inTurn(seg(1, l, n), ['You feel a wall', 'You feel about you in the dark...', 'Your hands find', 'iron pot', 'well', 'sconce'], f, 'dark ' + l + ': ');
          dt(1, l, 600, n);
        }
        has(1, 'look for the pot', 'You feel about in the dark for the pot');
        // (Taken next: a free hand, the sconce's)
        has(1, 'take the torch from the sconce', 'It\'s in your hand.');
        never(1, 'take the torch from the sconce', 'backpack');
        has(1, 'inventory', 'in your right hand');
        // (Blind, in a lit room)
        inTurn(seg(2, 'look', 2), ['You can\'t see.', 'You feel about you in the dark...', 'Your hands find'], f, 'blind: ');
        // (Both hands full: the pack)
        has(3, 'take the torch from the sconce', 'You take off the backpack');
        has(3, 'take the torch from the sconce', 'in your backpack');
        // (A plain take of the sconce's: the hand too)
        never(4, 'take the torch', 'backpack');
        return f;
      },
      sdcard: true
    },
    {
      // (Seed 7, dq0glow's dungeon: the kitchen the character begins in, its torch put out (nobody keeps the kitchen lit:
      // its sconce's torch cold), the kitchen's south door seen by the torch as the game began, then down the straight
      // passage into the dark hall (its doorway square 32785,32851; its floor 32781-32786 by 32851-32855; a table at
      // 32784,32853; its east door, closed, at 32787,32855); seed 517's kobold gatehouse, its ledge 10 feet up, dark
      // with the torch out (dq0harm's); seed 3's passage east from the first room, its bend (dq0tasks' walk east))
      // (dq0sky=0, 2026-11-03, a scene's: seed 7's kitchen has a skylight and a window, its daylight lights it with the torch out: the dark's what it's about)
      name: 'dq0dark', meaning: true, what: 'Dingus Quest Zero\'s walking in the dark (the user\'s playtest, 2026-10-22: "you should not auto-adjust your movement direction toward an opening you cannot see ... half-walk speed; anything faster can be explicitly stated, but stumbles over large objects in your path, or running headlong into a pit, a wall, a door, or off a cliff are real dangers"; HOUSE.md\'s walking and searching in the dark), by the world\'s events and where the character ends: at seed 7 the kitchen\'s south door opened (its dart trap set off) and its torch put out, south through the door it saw (a walk to a door it knows of: "You feel your way south.", WB_FEEL at the cautious pace) into the dark hall; east, not turned toward the hall\'s east door it hasn\'t seen, but straight across to the wall (WB_FELT, FA_WALL: "Your hands meet a wall."); two steps west and south, its foot finding the table it didn\'t know of a square short of it (WB_THING, the table known after: "Your foot finds something on the floor: a table."); south again past it, known (gone round, as in the light), to the far wall; east along the far side to the closed east door (FA_DOOR: "You feel a door before you."); the status line "by feel", no "You cross the room." in the dark; then another game the same way to the table, and "run south" (said outright in the dark: WB_FEEL at a run, the status line "blind", the status command\'s pace a run, not held to a slow walk): the stumble roll over the table (the referee\'s P_STUMBLE), kept its feet and on into the far wall (WB_HIT, a blow, HC_STRIKE), or fallen short of it (WB_TRIP); at seed 517 the ledge up felt, not walked into (FA_RISE), climbed, and run back off it: stopped short at the edge (WB_SHORT) or over it (WB_OFF, a fall of its 10 feet, the character at its foot); at seed 3 the passage east walked in the dark straight on to its bend, unknown, and stopped there (FA_WALL, no WB_TURN), where the lit walk (dq0tasks\') goes round it',
      init: 't_rc', cycles: 2600e6,
      machine: { input: dq0Typed(['bind -a /sd/0/games /bin', 'echo sky 0 >> /ram/s.sc', 'hmchar -q -s 5 -u feudal -c hunter -o /ram/c.hm',
        'dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc', 'face north', 'open the door behind me', 'douse the torch', 's', 'e', 'step west', 'step west', 's', 's', 'e',
        'quit', 'dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc', 'face north', 'open the door behind me', 'douse the torch', 's', 'step west', 'run south', 'status', 'quit',
        'dq0 -p t -s 517 -c /ram/c.hm -S /ram/s.sc', 'ne', 'douse the torch', 'e', 'u', 'step east', 'step east', 'turn around', 'run west', 'quit',
        'dq0 -p t -s 3 -c /ram/c.hm -S /ram/s.sc', 'douse the torch', 'e', 'quit', 'echo $status']) },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), K = m.dq0.layout().K;
        const beats = (t, b) => dq0Ev(t, 'E_BEAT', { beat: b });
        const at = (t, x, y, what) => { if (!t.after || t.after.pc.x !== x || t.after.pc.y !== y) f.push(what + ': at ' + (t.after ? t.after.pc.x + ',' + t.after.pc.y : '?') + ', not ' + x + ',' + y); };
        const g1 = T.of('dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc'), s1 = T.after(g1, 's'), e1 = T.after(s1, 'e'), w2 = T.after(T.after(e1, 'step west'), 'step west');
        const s2 = T.after(w2, 's'), s3 = T.after(s2, 's'), e2 = T.after(s3, 'e');
        if (!beats(s1, 'WB_FEEL').some(e => e.head === 4 && !e.gait)) f.push('the walk south not set out on feeling its way (' + dq0Evs(s1) + ')');
        dq0Need(f, s1, 'E_BEAT', { beat: 'WB_DOOR' }, 'the walk south not through the door it knew of');
        at(s1, 32785, 32851, 'the walk south into the dark hall');
        if (!beats(e1, 'WB_FELT').some(e => e.fa === 'FA_WALL')) f.push('the walk east not stopped by the wall, felt (' + dq0Evs(e1) + ')');
        at(e1, 32786, 32851, 'the walk east: straight across, not to the east door it hadn\'t seen');
        if (!beats(s2, 'WB_THING').some(e => e.thing === K.KI_TABLE)) f.push('the table in the way not found by its foot (' + dq0Evs(s2) + ')');
        at(s2, 32784, 32852, 'the walk south stopped short of the table');
        const table = s2.after && s2.after.items.find(i => i.name === 'table' && i.x === 32784 && i.y === 32853);
        if (!table || !(table.flags & 0x20)) f.push('the table not known after its foot found it: ' + JSON.stringify(table));
        if (!beats(s3, 'WB_FELT').some(e => e.fa === 'FA_WALL') || beats(s3, 'WB_THING').length) f.push('the walk south past the known table not to the far wall (' + dq0Evs(s3) + ')');
        at(s3, 32784, 32855, 'the walk south past the table');
        if (!beats(e2, 'WB_FELT').some(e => e.fa === 'FA_DOOR')) f.push('the closed east door not felt (' + dq0Evs(e2) + ')');
        at(e2, 32786, 32855, 'the walk east to the closed door');
        for (const t of [e1, s2, s3, e2]) if (dq0Ev(t, 'E_ARRIVE', { how: 'A_CROSSED' }).length) f.push('"' + t.line + '" told as a room crossed, in the dark');
        const g = s.slice(s.indexOf('-s 7 -c /ram/c.hm'), s.indexOf('> quit'));
        inTurn(g, ['You feel your way south.', 'Your hands meet a wall.', 'Your foot finds something on the floor: a table.', 'Your hands meet a wall.',
          'You feel a door before you.'], f, 'the dark walk\'s words: ');
        if (/You cross the room\./.test(g.slice(g.indexOf('> e')))) f.push('"You cross the room." said in the dark');
        if (!/by feel \[/.test(out)) f.push('the status line not "by feel" as it felt its way');
        const g2 = T.after(e2, 'dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc'), r = T.after(g2, 'run south'), st = T.after(r, 'status');
        if (!beats(r, 'WB_FEEL').some(e => e.head === 4 && e.gait === K.GA_RUN)) f.push('"run south" in the dark not at a run (' + dq0Evs(r) + ')');
        if (!r.replies.some(q => /^slot/.test(q.req) && q.kind === K.RS_TEST && q.a === K.P_STUMBLE)) f.push('no stumble roll over the table (P_STUMBLE)');
        const kept = beats(r, 'WB_STUMBLE').length, fell = beats(r, 'WB_TRIP').length;
        if (kept + fell !== 1) f.push('not stumbled over the table once, kept or fallen (' + dq0Evs(r) + ')');
        if (kept && (!beats(r, 'WB_HIT').some(e => e.fa === 'FA_WALL' && e.gait === K.GA_RUN) || !dq0Ev(r, 'E_HARM', { hc: 'HC_STRIKE' }).length)) f.push('kept its feet, but not run into the far wall, a blow (' + dq0Evs(r) + ')');
        if (kept) at(r, 32784, 32855, 'the run on to the far wall');
        if (fell) at(r, 32784, 32852, 'fallen short of the table');
        if (fell && (!r.after || r.after.pc.pos !== 1)) f.push('fallen over the table, not lying prone (slice 4.1b)');
        if (!/blind \[/.test(out)) f.push('the status line not "blind" as it ran');
        const sw = s.slice(s.indexOf('> status', s.indexOf('> run south')));
        if (!/Pace: a run/.test(sw) || /held to a slow walk in the dark/.test(sw.slice(0, 200))) f.push('the status not a run, said outright in the dark: ' + sw.slice(0, 160));
        const g3 = T.of('dq0 -p t -s 517 -c /ram/c.hm -S /ram/s.sc'), e3 = T.after(g3, 'e'), rw = T.after(g3, 'run west');
        if (!beats(e3, 'WB_FELT').some(e => e.fa === 'FA_RISE')) f.push('the ledge up not felt in the dark (' + dq0Evs(e3) + ')');
        if (e3.at && e3.after && (e3.at.pc.x !== e3.after.pc.x || e3.at.pc.y !== e3.after.pc.y)) f.push('moved, the ledge up met in the dark');
        dq0Never(f, e3, 'E_LEDGE', {}, 'the ledge\'s height told, unseen');
        const short = beats(rw, 'WB_SHORT').some(e => e.fa === 'FA_DROP'), over = beats(rw, 'WB_OFF').some(e => e.fa === 'FA_DROP');
        if (short === over) f.push('the run west at the ledge\'s edge not stopped short of it, nor over it (' + dq0Evs(rw) + ')');
        if (!rw.replies.some(q => /^slot/.test(q.req) && q.kind === K.RS_TEST && q.a === K.P_DODGE_HAZARD)) f.push('no dodge at the edge (P_DODGE_HAZARD)');
        if (over && !dq0Ev(rw, 'E_HARM', { hc: 'HC_FALL' }).length) f.push('over the edge, no fall');
        if (rw.at && rw.after && over && rw.after.pc.x >= rw.at.pc.x - 2) f.push('over the edge, not at its foot');
        const g4 = T.of('dq0 -p t -s 3 -c /ram/c.hm -S /ram/s.sc'), e4 = T.after(g4, 'e');
        if (beats(e4, 'WB_TURN').length) f.push('the walk east in the dark turned round the unknown bend (' + dq0Evs(e4) + ')');
        if (!beats(e4, 'WB_FELT').some(e => e.fa === 'FA_WALL')) f.push('the walk east in the dark not stopped at the bend, its wall felt (' + dq0Evs(e4) + ')');
        return f;
      },
      sdcard: true
    },
    {
      // (Seed 7's kitchen, as dq0dark's, its torch put out: two iron pots beside the character, at 32785,32839 and 32784,32839,
      // the south door's dart trap; the hall's table at 32784,32853, walked over to in the light)
      // (dq0sky=0, 2026-11-03, a scene's: as dq0dark's)
      name: 'dq0darksearch', meaning: true, what: 'Dingus Quest Zero\'s searching in the dark and the search\'s forms (the user\'s playtest, 2026-10-22: "search around in the dark with your hands ... search nearby or search the east wall, or search around for a/an item ... You fumble around in the dark and find nothing ... search around on the floor/table"; HOUSE.md\'s walking and searching in the dark), by the world\'s events, the things\' replies and the words: at seed 7 in the dark kitchen a search by touch, nearby (its reach 3, E_PORTAL\'s b 1: "You feel about you in the dark...", the iron pots within reach felt and known: "Your hands find an iron pot"); a search for the sack not within reach ("Your hands find no sack here.", a minute); the floor nearby; the north wall out of reach (no search: "Your hands find no wall within reach that way."); a search for the iron pot, stopped as it comes to it (the things\' IO_SEEK: 3 seconds and 3.2 more for its distance squared, 6.4 seconds, "Your hands find an iron pot"); the pot searched, closed, gone over for traps by examine\'s check ("It\'s closed", "shows no sign of a trap"); then in the light the hall\'s table searched (walked over to first: IO_SEEK\'s IR_NOT_HERE, "There\'s nothing on the table.", its trap examine\'s check), "search the table for traps" examine\'s alone (IO_LOOK, LM_TRAPS), the east wall searched (a wall\'s, its reach), nearby (reach 3); the pouch hidden where it stands, the torch put out, a step away, and a search by touch finding it (known, hidden still), and a search for it by touch found as it comes to it',
      init: 't_rc', cycles: 2400e6,
      machine: { input: dq0Typed(['bind -a /sd/0/games /bin', 'echo sky 0 >> /ram/s.sc', 'hmchar -q -s 5 -u feudal -c hunter -o /ram/c.hm',
        'dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc', 'douse the torch', 'search', 'search for the sack', 'search the floor', 'search the north wall',
        'search around for the iron pot', 'search the pot', 'quit',
        'dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc', 'face north', 'open the door behind me', 's', 'step west', 'search the table', 'search the table for traps',
        'search the east wall', 'search nearby', 'hide the pouch', 'step east', 'douse the torch', 'search', 'search for the pouch', 'quit', 'echo $status']) },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), K = m.dq0.layout().K;
        const portal = t => dq0Ev(t, 'E_PORTAL', {}).filter(e => ['PO_NOTHING', 'PO_FOUND', 'PO_FOUND_TRAP'].includes(e.po));
        const took = t => t.at && t.after ? t.after.now - t.at.now : -1;
        const g1 = T.of('dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc'), se = T.after(g1, 'search'), sk = T.after(se, 'search for the sack'), fl = T.after(sk, 'search the floor');
        const nw = T.after(fl, 'search the north wall'), fp = T.after(nw, 'search around for the iron pot'), sp = T.after(fp, 'search the pot');
        for (const [t, what] of [[se, 'search'], [fl, 'the floor']]) {
          const p = portal(t);
          if (p.length !== 1 || p[0].a !== 3 || p[0].b !== 1) f.push(what + ' in the dark not by touch, within reach (E_PORTAL a 3, b 1): ' + JSON.stringify(p.map(e => [e.po, e.a, e.b])));
        }
        const pots = se.after ? se.after.items.filter(i => i.name === 'iron pot' && i.y === 32839 && (i.x === 32785 || i.x === 32784)) : [];
        if (pots.length !== 2 || !pots.every(i => i.flags & 0x20)) f.push('the iron pots within reach not felt and known: ' + JSON.stringify(pots));
        if (took(sk) !== 600) f.push('the search for the sack not a whole minute: ' + took(sk));
        if (!dq0Rep(sk, 'ireq', { kind: 'IO_SEEK' }).length) f.push('the sack not sought (IO_SEEK)');
        if (portal(nw).length || !dq0Ev(nw, 'E_BEAT', { beat: 'WB_FELT', fa: 'FA_NONE' }).length) f.push('the north wall out of reach searched (' + dq0Evs(nw) + ')');
        if (took(fp) !== 62) f.push('the search for the iron pot not stopped as it came to it (6.2 seconds): ' + took(fp));
        if (took(sp) !== 600) f.push('the pot\'s search not a minute: ' + took(sp));
        const g = s.slice(s.indexOf('> search'), s.indexOf('> quit'));
        inTurn(g, ['You feel about you in the dark...', 'Your hands find an iron pot', 'You feel about in the dark for the sack...', 'Your hands find no sack here.',
          'You feel over the floor about you in the dark...', 'Your hands find no wall within reach that way.', 'Your hands find an iron pot',
          'It\'s closed: you go over the outside of it.'], f, 'the dark search\'s words: ');
        if (g.includes('shows no sign of a trap')) f.push('a thing searched, no traps asked for, told of traps');
        const g2 = T.after(sp, 'dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc'), tb = T.after(g2, 'search the table'), tt = T.after(tb, 'search the table for traps');
        const ew = T.after(tt, 'search the east wall'), nb = T.after(ew, 'search nearby'), sd = T.after(nb, 'search'), sf = T.after(sd, 'search for the pouch');
        if (!dq0Rep(tb, 'ireq', { kind: 'IO_SEEK', result: 'IR_NOT_HERE' }).length || !dq0Ev(tb, 'E_ARRIVE', { how: 'A_WENT_TO' }).length) f.push('the table out of reach not walked over to first (' + dq0Evs(tb) + ')');
        if (!dq0Rep(tt, 'ireq', { kind: 'IO_LOOK' }).length || portal(tt).length) f.push('"search the table for traps" not examine\'s check alone');
        const pe = portal(ew), pn = portal(nb);
        if (pe.length !== 1 || pe[0].b) f.push('the east wall not searched, in the light: ' + JSON.stringify(pe));
        if (pn.length !== 1 || pn[0].a !== 3 || pn[0].b) f.push('nearby not searched within reach (a 3), in the light: ' + JSON.stringify(pn));
        const pouch = st => st && st.items.find(i => i.name === 'pouch' && i.where === 'IW_SQUARE');
        const p1 = pouch(sd.after);
        if (!p1 || !(p1.flags & 0x08)) f.push('the pouch not hidden where it was: ' + JSON.stringify(p1));
        if (portal(sd).length !== 1 || portal(sd)[0].b !== 1) f.push('the search after the torch went out not by touch');
        if (took(sf) !== 62) f.push('the search for the pouch by touch not stopped as it came to it (6.2 seconds): ' + took(sf));
        const p2 = pouch(sf.after);
        if (!p2 || !(p2.flags & 0x08) || !(p2.flags & 0x20)) f.push('the pouch it hid, felt, not hidden still: ' + JSON.stringify(p2));
        if (!/Your hands find [^.]*\bpouch\b/.test(s.slice(s.indexOf('> step east')))) f.push('the search by touch not finding the pouch it hid, in words');
        const g3 = s.slice(s.indexOf('> search the table'));
        inTurn(g3, ['You search the table...', 'There\'s nothing on the table.', 'The table shows no sign of a trap', 'You search the east wall...',
          'You search about you, within reach...', 'You feel about you in the dark...', 'You feel about in the dark for the pouch...',
          'Your hands find a pouch.'], f, 'the searches\' words: ');
        return f;
      },
      sdcard: true
    },
    {
      // (dq0sky=0, 2026-11-03, a scene's: as dq0dark's)
      name: 'dq0roomsearch', meaning: true, near: ['senses'], what: 'Dingus Quest Zero\'s searching a thing, and searching a whole room (the user\'s playtest, 2026-11-02: "When searching a pile of straw, it says "no sign of a trap", but I am not looking for traps, but for anything hidden in the straw.  Also, I would like `search the room` to take time to search around the whole room, poking through piles of straw, taking a closer look at the items, etc., not just searching for hidden doors or traps.  It should report incrementally what you are doing as well."; HOUSE.md\'s the search\'s forms and a room searched whole), by the world\'s events, the clock and the words.  At seed 7 (Awareness 95, a heap of straw and an iron key to hand, the key hidden under the straw where it lies and made unknown, dq0Poke\'s): the straw searched, a minute, "You poke through the heap of straw...", the key found in it and no words of traps; searched again, "You find nothing in the straw."; the table, the dagger the same, no traps; then the hall searched whole: its stages in order, its words a line each (along the wall to its left, round the corners by the compass), each thing in turn (its look over, the straw poked through), the clock on as much as the stops\' and things\' times and a slow walk, the character on another square at each corner, a long task LT_SEARCH (its bar\'s done counting the clock, never the squares); stopped at the first corner ("You stop searching."), a second search goes on from there ("You go on searching the room."), the things before the stop not gone through again, to its end ("You\'ve been over the whole room."); a third says it\'s done, in no time; kept with the game (dq0 -d: quit, carried on, still done).  In the dark (the first room, its torch doused) by touch, a thing\'s time twice, the block\'s 30 seconds.  In the light, the same first room, its door\'s hidden dart trap, its hiding 0 (the chunk poked), tested as a stop comes to it.  With a ghoul (seed 7, dq0 -T) put beside it, engaging it, stopped hard.  In a passage, stopped at the door behind it, a search about it.  In a great cavern (dq0 -V), refused kindly, no time.  And in the hall again with hidden plates poked onto each stop\'s middle but its first, its doors made secret (dq0Poke\'s traps): each plate noticed underfoot at a search\'s chance and gone round, or sprung and the search stopped there; a secret door found as a stop comes to it, told as found',
      init: 't_rc', cycles: 5200e6,
      machine: { input: dq0Typed(['bind -a /sd/0/games /bin', 'echo sky 0 >> /ram/s.sc', 'hmchar -q -s 5 -u feudal -c hunter -o /ram/c.hm', 'echo ml awa 95 >> /ram/c.hm', 'mkdir /ram/g',
        "dq0 -p t -s 7 -c /ram/c.hm -d /ram/g -k 'heap of straw,iron key' -S /ram/s.sc", 'face north', 'open the door behind me', 's', 'drop the straw', 'hide the key', 'search the straw', 'search the straw',
        'search the table', 'search the dagger', 'search the room', 'search the room', 'search the room', 'search the whole room', 'search this room', 'search the entire room', 'search the chamber', 'search the hall', 'quit', 'dq0 -d /ram/g -S /ram/s.sc', 'search the room', 'quit',
        'dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc', 'douse the torch', 'search the room', 'quit',
        'dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc', 'search the room', 'quit',
        'dq0 -p t -s 7 -c /ram/c.hm -T -S /ram/s.sc', 'search the room', 'quit',
        'dq0 -p t -s 3 -c /ram/c.hm -T -V -S /ram/s.sc', 'd', 'search the room', 'quit',
        'dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc', 'open the door behind me', 's', 'search the room', 'quit',
        'dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc', 'open the door behind me', 's', 'search the room', 'quit',
        'mkdir /ram/h', 'dq0 -p t -s 7 -c /ram/c.hm -d /ram/h -S /ram/s.sc', 'search the room', 'dq0 -d /ram/h -S /ram/s.sc', 'status', 'quit', 'echo $status']) },
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'search the straw', n: 1, item: { 'iron key': { clear: 0x20, hide: 0 } } }, { g: 4, line: 'search the room', n: 1, traps: { hide: 0 } },
          { g: 5, line: 'search the room', n: 1, name: 'ghoul', beside: 'face', engage: true }, { g: 8, line: 'search the room', n: 1, traps: { hide: 0, plates: true } }]);
        dq0OnWords(m, [{ g: 1, line: 'search the room', n: 1, words: 'You turn the corner', text: 'stop\r' }, { g: 7, line: 's', n: 1, words: 'You go through a doorway', text: 'stop\r' },
          { g: 9, line: 'search the room', n: 1, words: 'You work along', text: 'quit\r' }]);   // (Typed as it's told)
      },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), K = m.dq0.layout().K;
        const took = t => t.at && t.after ? t.after.now - t.at.now : -1;
        const said = (a, b) => { const i = s.indexOf(a), j = b ? s.indexOf(b, i + a.length) : -1; return i < 0 ? '' : s.slice(i, j < 0 ? undefined : j); };
        const g1 = T.of("dq0 -p t -s 7 -c /ram/c.hm -d /ram/g -k 'heap of straw,iron key' -S /ram/s.sc");
        const st1 = T.after(g1, 'search the straw'), st2 = T.after(st1, 'search the straw'), tb = T.after(st2, 'search the table'), dg = T.after(tb, 'search the dagger');
        const r1 = T.after(dg, 'search the room'), r2 = T.after(r1, 'search the room'), r3 = T.after(r2, 'search the room');
        const key = st => st && st.items.find(i => i.name === 'iron key' && i.where === 'IW_SQUARE');
        if (!key(st1.at) || !(key(st1.at).flags & 0x08)) f.push('the key not hidden under the straw: ' + JSON.stringify(key(st1.at)));
        if (took(st1) !== 600 || took(st2) !== 600) f.push('a heap\'s search not a minute: ' + took(st1) + ', ' + took(st2));
        const k1 = key(st1.after);
        const bookish = !process.env.RULES;      // (HarnMaster's Awareness 95; another referee's chance its own: the things' test made, its find not looked for)
        if (bookish && (!k1 || (k1.flags & 0x08) || !(k1.flags & 0x20))) f.push('the key in the straw not found and known: ' + JSON.stringify(k1));
        const things = said('> search the straw', '> search the room');
        if (/trap/.test(things)) f.push('a thing searched told of traps: ' + things.slice(0, 300));
        inTurn(things, ['You poke through the heap of straw...', bookish ? 'You find an iron key in the straw.' : ' the straw.', '> search the straw', 'You poke through the heap of straw...', bookish ? 'You find nothing in the straw.' : ' the straw.',
          '> search the table', 'You search the table...', 'There\'s nothing on the table.', '> search the dagger', 'You look the dagger over...', 'You find nothing hidden about the dagger.'], f, 'a thing searched: ');
        // (The hall searched whole, stopped at its first corner, gone on with, done)
        const ww = t => dq0Ev(t, 'E_BEAT', { beat: 'WB_SEARCH' });
        const bar = T.after(r1, 'stop');
        if (bar.k < 0 || bar.at.task && bar.at.task.kind !== 'LT_SEARCH') f.push('the search not a long task as it\'s stopped: ' + JSON.stringify(bar.at && bar.at.task));
        inTurn(s.slice(s.indexOf('> search the room')), ['You set about searching the whole room.', 'You work along the wall to your left.', 'You turn the corner, and work along the',
          'You stop searching.', '> search the room', 'You go on searching the room.', 'You work along the wall to your left.', 'You poke through the straw.', 'You look over the', 'You\'ve been over the whole room.',
          '> search the room', 'You\'ve been all over this room already', '> quit'], f, 'the room\'s stages: ');
        if (took(r1) + took(bar) < 100 || took(r2) < 300) f.push('the room\'s search no time: ' + took(r1) + ', ' + took(r2));
        if (took(r2) > 3000) f.push('the room\'s search too long: ' + took(r2));
        if (took(r3) !== 0) f.push('a room done, its search not told at once: ' + took(r3));
        if (r2.at && r2.after && r2.at.pc.x === r2.after.pc.x && r2.at.pc.y === r2.after.pc.y) f.push('the search of the room walked nowhere');
        const rs = T.of('search the room', r3.k + 1);
        inTurn(s.slice(s.indexOf('> search the room', s.indexOf('dq0 -d /ram/g -S /ram/s.sc'))), ['You\'ve been all over this room already'], f, 'kept with the game: ');
        if (took(rs) !== 0) f.push('kept with the game, its search not told at once: ' + took(rs));
        // (In the dark, by touch)
        const g2 = T.after(rs, 'dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc'), d2 = T.after(g2, 'search the room');
        const dw = s.slice(s.indexOf('> douse the torch'), s.indexOf('> quit', s.indexOf('> douse the torch')));
        inTurn(dw, ['You set about feeling your way round the whole room.', 'You feel along the wall to your left.', 'You feel over the', 'You\'ve been over the whole room.'], f, 'by touch: ');
        if (/You work along|You look over|You poke through/.test(dw)) f.push('words of sight in the dark');
        // (In the light: a door's trap found as it comes to it)
        const g3 = T.after(d2, 'dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc'), l3 = T.after(g3, 'search the room');
        const found = dq0Ev(l3, 'E_TRAP', { to: 'TO_FOUND' });
        if (!l3.replies.some(e => e.req === 'slot0' && e.a === K.P_SEARCH && e.steps === 0)) f.push('the door\'s hidden trap not tested: ' + JSON.stringify(l3.replies.slice(0, 3)));
        if (took(d2) < took(l3) + 300) f.push('by touch, not the longer: ' + took(d2) + ' against ' + took(l3));
        if (found.length && !/You find a[^.]*trap[^]*You've been over the whole room/.test(s.slice(s.indexOf('> search the room', s.indexOf('> quit', s.indexOf('> douse the torch')))))) f.push('the trap\'s find not told before the search\'s end');
        // (Hard, a ghoul)
        const g4 = T.after(l3, 'dq0 -p t -s 7 -c /ram/c.hm -T -S /ram/s.sc'), h4 = T.after(g4, 'search the room');
        if (!/You stop searching\./.test(s.slice(s.indexOf('-T -a'), s.indexOf('-T -V'))) && !dq0Ev(h4, 'E_TASK', {}).some(e => e.task === 'LT_SEARCH' && e.te !== 'TE_STOPPED')) f.push('the ghoul not stopping the search: ' + dq0Evs(h4));
        // (A great cavern, refused; a passage, about it)
        const g5 = T.after(h4, 'dq0 -p t -s 3 -c /ram/c.hm -T -V -S /ram/s.sc'), c5 = T.after(g5, 'search the room');
        if (took(c5) !== 0 || !s.includes('This cavern is too vast to go over from end to end')) f.push('a great cavern not refused: ' + took(c5));
        const g6 = T.after(c5, 'dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc'), p6 = T.after(g6, 'search the room');
        if (took(p6) !== 600 || ww(p6).length) f.push('a passage\'s not a search about it: ' + took(p6) + ', ' + dq0Evs(p6));
        // (Traps underfoot: hidden plates about it, noticed as it comes to one and gone round, or set off, and it stops there)
        const g7 = T.after(p6, 'dq0 -p t -s 7 -c /ram/c.hm -S /ram/s.sc'), u7 = T.after(g7, 'search the room'), tu = dq0Ev(u7, 'E_TRAP', {}), su = dq0Ev(u7, 'E_TRAP', { to: 'TO_SPRUNG' });
        if (!tu.some(e => e.to === 'TO_NOTICED' || e.to === 'TO_SPRUNG')) f.push('no plate met underfoot: ' + dq0Evs(u7));
        if (bookish && !dq0Ev(u7, 'E_PORTAL', { po: 'PO_FOUND' }).length) f.push('no hidden door found as a stop came to it: ' + dq0Evs(u7));
        const uw2 = s.slice(s.lastIndexOf('> search the room', s.lastIndexOf('mkdir /ram/h')));
        if (su.length ? !uw2.includes('You stop searching.') : !uw2.includes('You\'ve been over the whole room.')) f.push('after the plates: ' + uw2.slice(0, 500));
        // (Quit part way, the watch as it was, carried on)
        if (!/> status[^>]*Watching: nothing in particular/.test(s)) f.push('the search\'s watch kept with the game: ' + s.slice(s.lastIndexOf('> status'), s.lastIndexOf('> status') + 200));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0light', what: 'Dingus Quest Zero\'s lights burning down (slice 4.1: the world\'s, a game minute at a time, each its fuel left in the item store, struct item\'s fuel; HOUSE.md\'s light and traces): the kit\'s spare torch and flask of oil (D5), a lantern more (dq0 -k); at seed 3 its torch lit, an hour\'s (the house rule\'s), over three waits: none told at 45 minutes, its minutes left the status line\'s ("torch 15m"); "Your torch is burning low." at its last ten (TE_LOW); "Your torch gutters and goes out: you stop waiting." at the hour (TE_OUT, its only light: the wait stopped hard, at the hour), the character in the dark (the look: "It is dark."), the torch kept, spent; the lantern lit, burnt 20 minutes, filled from the flask (the oil moved: the lantern whole again, the flask the less), its six hours the status line\'s; the spent torch put down, the spare lit (the spent one passed over), the spent one taken up and dipped in the oil (renewed, an hour\'s again, the flask the less); at seed 7 a chapel\'s candle stubs found with some life left (the maker\'s, by the stratum\'s age: less than a whole one\'s), lit, put down, and seen to gutter and go out (TE_OUT, one seen lying there: E_LIGHT at its square, the stubs gone, burnt away; the wait not stopped)',
      init: 't_rc', cycles: 2600e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 3 -c /ram/c.hm -T -k lantern',
        'wait 45 minutes', 'wait 10 minutes', 'wait 10 minutes', 'look', 'light the lantern', 'wait 20 minutes', 'fill the lantern', 'drop the torch',
        'light torch', 'get the torch', 'dip the torch in the oil', 'quit',
        'dq0 -p t -s 7 -c /ram/c.hm -T', 'look', 'wait 2 minutes', 'get the candle stubs', 'light the candle stubs', 'drop the candle stubs', 'wait 15 minutes', 'quit',
        'echo $status'] })) },
      expect: ['% echo $status'],
      check(m, out) {
        const T = dq0Turns(m), f = [], s = dq0Prose(out), K = m.dq0.layout().K, I = DQ0_I;
        const named = (st, n) => dq0Carried(st).filter(i => i.name === n);
        const g = T.of('dq0 -p t -s 3 -c /ram/c.hm -T -k lantern');
        if (!g.after) return ['the first game not begun'];
        const kit = g.after, torches = named(kit, 'torch'), flask = named(kit, 'oil')[0], lantern = named(kit, 'lantern')[0];   // (The flask's oil a liquid in it, its measure its own: H16, 2026-11-21)
        if (torches.length !== 2 || torches.filter(i => i.flags & I.LIT).length !== 1 || !torches.every(i => i.fuel === 60)) f.push('the kit not a torch lit and a spare, an hour each: ' + JSON.stringify(torches.map(i => [i.flags, i.fuel])));
        if (!flask || flask.fuel !== 360) f.push('the kit\'s flask of oil not a lantern\'s fill (360 minutes): ' + (flask && flask.fuel));
        if (!lantern || lantern.fuel !== 360) f.push('the lantern not full: ' + (lantern && lantern.fuel));
        const w1 = T.of('wait 45 minutes'), w2 = T.after(w1, 'wait 10 minutes'), w3 = T.after(w2, 'wait 10 minutes');
        if (dq0Ev(w1, 'E_TASK', { te: v => v === 'TE_LOW' || v === 'TE_OUT' }).length) f.push('a light told before its last ten minutes (' + dq0Evs(w1) + ')');
        if (!w1.after || w1.after.pc.fuel !== 15) f.push('the torch\'s minutes left not 15 at 45 minutes: ' + (w1.after && w1.after.pc.fuel));
        dq0Need(f, w2, 'E_TASK', { te: 'TE_LOW', lamp: K.KI_TORCH, seen: false }, 'the torch not told burning low');
        dq0Never(f, w2, 'E_TASK', { te: 'TE_OUT' }, 'the torch out before the hour');
        const out1 = dq0Ev(w3, 'E_TASK', { te: 'TE_OUT', lamp: K.KI_TORCH, task: 'LT_WAIT' });
        if (out1.length !== 1) f.push('the torch not gone out at the hour, the wait stopped with it (' + dq0Evs(w3) + ')');
        else if (out1[0].t < 36000 || out1[0].t > 36010) f.push('the torch out at ' + out1[0].t + ' tenths, not the hour');   // (Within a
        // second of it: the turns pace moves the clock a slice at a time, the denizens' turns its slices, 36003 with their
        // dice by who asks, 2026-10-30)
        dq0Need(f, w3, 'E_VIEW', { why: 'V_DARK' }, 'no look in the dark as it went out');
        const spent = w3.after && named(w3.after, 'torch').find(i => !i.fuel);
        if (!w3.after || w3.after.pc.light || !w3.after.sight || !w3.after.sight.dark) f.push('the character not in the dark, its only light gone');
        if (!spent || (spent.flags & I.LIT)) f.push('the torch not kept, spent and out');
        if (w3.after && w3.after.now >= 36600) f.push('the wait not stopped as the torch went out: the clock at ' + w3.after.now);
        inTurn(s, ['> wait 10 minutes', 'Your torch is burning low.', '> wait 10 minutes', 'Your torch gutters and goes out: you stop waiting.', 'It is dark.',
          '> look', 'It is dark.'], f, 'the torch\'s words: ');
        const lit = T.of('light the lantern'), w4 = T.after(lit, 'wait 20 minutes'), fl = T.of('fill the lantern');
        const lan = st => st && named(st, 'lantern')[0], fla = st => st && named(st, 'oil')[0];   // (The flask's oil: H16's)
        if (!lan(w4.after) || lan(w4.after).fuel !== 340 || !(lan(w4.after).flags & I.LIT)) f.push('the lantern not burnt 20 minutes: ' + JSON.stringify(lan(w4.after)));
        if (!dq0Rep(fl, 'ireq', { kind: 'IO_FILL', result: 'IR_OK' }).length) f.push('the lantern not filled (' + JSON.stringify(fl.replies.filter(r => r.req === 'ireq').map(r => r.kind + ' ' + r.result)) + ')');
        if (!lan(fl.after) || lan(fl.after).fuel !== 360 || !fla(fl.after) || fla(fl.after).fuel !== 340) f.push('the oil not moved to the lantern: ' + JSON.stringify([lan(fl.after), fla(fl.after)].map(i => i && i.fuel)));
        inTurn(s, ['> fill the lantern', 'You fill the lantern from the flask of oil.'], f, 'the fill\'s words: ');
        const st = dq0StatusRows(out);
        if (!/lantern 6h00m/.test(st)) f.push('the status line not the lantern\'s six hours ("lantern 6h00m")');
        if (!/torch 1h00m/.test(st) || !/torch 15m/.test(st)) f.push('the status line not the torch\'s minutes ("torch 1h00m", "torch 15m")');
        const dr = T.of('drop the torch'), lt = T.of('light torch'), gt = T.of('get the torch'), dip = T.of('dip the torch in the oil');
        if (!dq0Here(dr.after).some(i => i.name === 'torch' && !i.fuel)) f.push('the spent torch not put down');
        const lt2 = lt.after && named(lt.after, 'torch')[0];
        if (!lt2 || !(lt2.flags & I.LIT) || lt2.fuel < 59) f.push('the spare torch not lit: ' + JSON.stringify(lt2));   // (Its
        // minute's tick may fall in its reach, got out of the pack: HOUSE.md's reach, 2026-10-26)
        if (!dq0Rep(gt, 'ireq', { kind: 'IO_GET', result: 'IR_OK' }).length) f.push('the spent torch not taken up');
        // (The spent one renewed, a whole hour's; the spare lit burning meanwhile, its minute or two: the reach's, a torch
        // got out of the pack to light it, and the spent one stowed, HOUSE.md's reach, 2026-10-26)
        const both = dip.after ? named(dip.after, 'torch') : [];
        if (!dq0Rep(dip, 'ireq', { kind: 'IO_FILL', result: 'IR_OK' }).length || both.length !== 2 ||
          !both.some(i => !(i.flags & I.LIT) && i.fuel === 60) || !both.some(i => (i.flags & I.LIT) && i.fuel >= 57) ||
          !fla(dip.after) || fla(dip.after).fuel !== 280) f.push('the spent torch not renewed from the oil: ' + JSON.stringify([...both, fla(dip.after)].map(i => i && i.fuel)));
        inTurn(s, ['> dip the torch in the oil', 'You soak the torch in the flask of oil.'], f, 'the dip\'s words: ');
        const g2 = T.of('dq0 -p t -s 7 -c /ram/c.hm -T'), lk = T.after(g2, 'look'), stub = st => st && st.items.find(i => i.name === 'candle stubs' && (i.where !== 'IW_SQUARE' || i.sn === st.pc.sn));   // (A held thing's sn its hand: slice 4.1b's)
        const found = stub(lk.after);
        if (!found || !found.id || found.where !== 'IW_SQUARE' || !(found.fuel > 0 && found.fuel < 25)) f.push('the chapel\'s candle stubs not found with some life left, less than a whole one\'s: ' + JSON.stringify(found));
        const ls = T.of('light the candle stubs'), ds = T.of('drop the candle stubs'), w5 = T.after(ds, 'wait 15 minutes');   // (15 minutes, not 10: the stubs' life by their number, each thing's one more since the flask's oil is a record of its own, H16, 2026-11-21: more life left in them)
        if (!stub(ls.after) || !(stub(ls.after).flags & I.LIT)) f.push('the stubs not lit');
        if (!dq0Here(ds.after).some(i => i.name === 'candle stubs' && (i.flags & I.LIT))) f.push('the stubs not put down lit');
        dq0Need(f, w5, 'E_TASK', { te: 'TE_OUT', lamp: K.KI_STUBS, seen: true }, 'the stubs lying there not seen to go out');
        dq0Need(f, w5, 'E_LIGHT', { w1: ds.after && ds.after.pc.x, w2: ds.after && ds.after.pc.y }, 'no E_LIGHT at their square, the light layer out of date');
        if (stub(w5.after)) f.push('the stubs not burnt away: ' + JSON.stringify(stub(w5.after)));
        if (!w5.after || w5.after.now - ds.after.now < 6000) f.push('the wait stopped by a light it doesn\'t carry');
        inTurn(s, ['> wait 15 minutes', 'The candle stubs gutter and go out.'], f, 'the stubs\' words: ');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0relight', what: 'Dingus Quest Zero\'s look as a light is lit or put out, only if the light it sees by has changed (the user\'s, 2026-11-14: "When you light a new torch from a burning one, it should not re-look since the light state has not changed"; DECISIONS.md\'s "No look when the light\'s the same"): at seed 3 (dq0 -T, the cell dark but for its torch) a second torch held and lit from the burning one, its words and no look; one of the two put out, no look; the other put out, the dark told ("It is dark."); one lit again in the dark, the place seen by it; "light a new torch" and "light the unlit torch with the lit torch" no look; one of two lit burning out ("One of your torches gutters and goes out."), no look; a lantern lit beside the torch, a greater light (its reach, the catalogue\'s: 6 squares to the torch\'s 4), the place seen by it; two torches lit and put down, burning out as it rests, the dark told',
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 3 -c /ram/c.hm -T', 'hold another torch', 'light the torch', 'douse the torch', 'douse the torch', 'light the torch', 'quit',
        'dq0 -p t -s 3 -c /ram/c.hm -T', 'light a new torch', 'quit',
        'dq0 -p t -s 3 -c /ram/c.hm -T', 'hold another torch', 'light the unlit torch with the lit torch', 'quit',
        'dq0 -p t -s 3 -c /ram/c.hm -T', 'wait 20 minutes', 'hold another torch', 'light the torch', 'wait 45 minutes', 'quit',
        'dq0 -p t -s 3 -c /ram/c.hm -T -k lantern', 'light the lantern', 'quit',
        'dq0 -p t -s 3 -c /ram/c.hm -T', 'hold another torch', 'light the torch', 'drop the torch', 'drop the torch', 'rest for 2 hours', 'quit',
        'echo $status'] })) },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], s = dq0Prose(out), LOOK = 'You can see part of a cell';
        const games = []; for (let i = s.indexOf('% dq0 '); i >= 0; i = s.indexOf('% dq0 ', i + 1)) games.push(i);
        const seg = (g, line, n = 1) => { const e = '> ' + line + ' > ' + line; let i = games[g - 1]; for (let k = 0; k < n && i >= 0; k++) i = s.indexOf(e, i + 1);
          if (i < 0) { f.push('game ' + g + ': "' + line + '" not answered'); return ''; } const j = s.indexOf(' > ', i + e.length); return s.slice(i + e.length, j < 0 ? s.length : j); };
        const has = (g, line, w, n) => { if (!seg(g, line, n).includes(w)) f.push('game ' + g + ', ' + line + ' (' + (n || 1) + '): not told ' + w + ': ' + seg(g, line, n).slice(0, 400)); };
        const never = (g, line, w, n) => { if (seg(g, line, n).includes(w)) f.push('game ' + g + ', ' + line + ' (' + (n || 1) + '): told ' + w); };
        // (A torch lit from a burning one: its words, no look)
        has(1, 'light the torch', 'You light the unlit torch.', 1);
        never(1, 'light the torch', LOOK, 1);
        // (One of two put out: no look; the last: the dark)
        has(1, 'douse the torch', 'You put out the torch.', 1);
        never(1, 'douse the torch', LOOK, 1);
        has(1, 'douse the torch', 'It is dark.', 2);
        never(1, 'douse the torch', LOOK, 2);
        // (Lit in the dark: the place seen by it)
        has(1, 'light the torch', 'You light the torch.', 2);
        has(1, 'light the torch', LOOK + ', by the light of your torch.', 2);
        // (A new torch, one lit with another: no look)
        has(2, 'light a new torch', 'You light the unlit torch.');
        never(2, 'light a new torch', LOOK);
        has(3, 'light the unlit torch with the lit torch', 'You light the unlit torch.');
        never(3, 'light the unlit torch with the lit torch', LOOK);
        // (One of two burnt out: no look)
        never(4, 'light the torch', LOOK);
        has(4, 'wait 45 minutes', 'One of your torches gutters and goes out.');
        never(4, 'wait 45 minutes', LOOK);
        // (A greater light: looked about by it)
        has(5, 'light the lantern', 'You are at the near end of a long, narrow cell, by the light of your lantern.');
        // (Lights lying on the floor burnt out, none carried: the dark told)
        has(6, 'rest for 2 hours', 'It is dark.');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0felt', meaning: true, near: ['senses'], what: 'Dingus Quest Zero feeling its way (the user\'s playtest, 2026-11-02, DECISIONS.md: "It might be better to just say You feel a wall to your left, and nothing to your right"; HOUSE.md\'s feeling your way), by the words: at seed 3 its torch put out in the kitchen it has seen, what its hands find, and the kitchen remembered; walked out of it by the door it knows, along a passage it has never seen: its hands\' words, its feet\'s ("The way turns ..."), nothing of a passage named, no ways told, no slope ahead, no fork; a look and "where am I" the same; a look one way; come back into the kitchen, remembered again; a way not felt never told',
      init: 't_rc', cycles: 1500e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 3 -c /ram/c.hm', 'douse the torch', 'look',
        'go through the door to the east', 'look', 'where am i', 'look north', 'go back to the kitchen', 'look', 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], ans = dq0Answers(out), a = l => (ans.filter(y => y.cmd === l)[0] || { text: '' }).text, g = {}, nth = (l, n) => (ans.filter(y => y.cmd === l)[n] || { text: '' }).text;
        const leak = /You are in a passage|It goes |The passage |You go on down|forks here|comes to a door|You can see|rising|falling|by the light/;
        const felt = /You feel [^.]*\./;
        if (!felt.test(a('douse the torch')) || !a('douse the torch').includes('This should be the kitchen.')) f.push('its torch out: not its hands\' words, the kitchen remembered: ' + a('douse the torch').slice(0, 160));
        for (const [l, n] of [['go through the door to the east', 0], ['look', 1], ['where am i', 0]]) {
          const x = nth(l, n);
          if (!felt.test(x) && l !== 'go through the door to the east') f.push(l + ': not its hands\' words: ' + x.slice(0, 160));
          if (leak.test(x)) f.push(l + ': the place told in the dark: ' + x.slice(0, 200));
          if (l !== 'go through the door to the east' && x.includes('This should be')) f.push(l + ': a place it has never been named: ' + x.slice(0, 160));
        }
        if (!a('look north').includes('You peer ahead into the dark.')) f.push('look north not into the dark: ' + a('look north').slice(0, 120));
        const back = nth('look', 2);
        if (!felt.test(back) || !back.includes('This should be the kitchen.')) f.push('back in the kitchen: not remembered: ' + back.slice(0, 160));
        if (!a('go through the door to the east').includes('The wall to your left ends.')) f.push('the walk\'s hands not told as the wall to its left ended (WB_SIDES): ' + a('go through the door to the east').slice(0, 200));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0blind', meaning: true, near: ['senses'], what: 'Dingus Quest Zero\'s blind character (HOUSE.md\'s in the dark: the referee\'s summary, C_BLINDED, held on by the test, as nothing in play sets it yet), its lit torch no help: at seed 2 "You can\'t see." and its hands in a look; the walks over told at once and felt, to a door and to a thing remembered; nothing read; the status "by feel"',
      init: 't_rc', cycles: 900e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['echo furn 0 >> /ram/s.sc', 'dq0 -p t -s 2 -c /ram/c.hm -T -S /ram/s.sc', 'look', 'blinded', 'go to the door', 'look', 'go to the sack', 'read the sconce', 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      start(m) {
        const a = m.acia, rd = a.read;
        let on = 0, typed = '';
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            if (a.rx === 13) { if (typed === 'blinded') on = 1; typed = ''; } else if (a.rx >= 32) typed += String.fromCharCode(a.rx);
          }
          const h = on && m.dq0 && m.dq0.bank(0);
          if (h) { const { L } = m.dq0.layout(); h[L.pcsum + L.sCond + 1] |= require('../../hubgen.js').load().C.C_BLINDED >> 8; }   // (rs.h's C_BLINDED, its high byte)
          return rd.call(a, r, t);
        };
      },
      check(m, out) {
        const f = [], ans = dq0Answers(out), x = (l, n) => (ans.filter(y => y.cmd === l)[n || 0] || { text: '' }).text;
        const has = (l, n, w) => { if (!x(l, n).includes(w)) f.push(l + ': not "' + w + '": ' + x(l, n).slice(0, 200)); };
        if (!x('look').includes('by the light of your torch')) f.push('not seeing to begin with: ' + x('look').slice(0, 120));
        has('go to the door', 0, 'You head for the door.');
        has('go to the door', 0, 'You feel your way');
        has('look', 1, 'You can\'t see. You feel ');
        if (/by the light|It is dark/.test(x('look', 1))) f.push('seen, or told of the dark, blind: ' + x('look', 1).slice(0, 160));
        has('go to the sack', 0, 'You go over to the sack.');
        has('go to the sack', 0, 'You feel your way');
        has('read the sconce', 0, 'You can\'t see to read.');
        if (!/by feel \[/.test(out)) f.push('the status line not "by feel" as it felt its way');
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0watch', what: 'Dingus Quest Zero\'s watchfulness and fatigue (the user\'s, 2026-10-16), by the world\'s events and the referee\'s summary (HarnMaster\'s fatigue, the book\'s): a keen-eyed character (Awareness 95, hmchar\'s file) at seed 16 (dq0 -T) searching for traps as it goes, the search where it stops finding the cave\'s hidden plate first (dq0traps\' walk onto it, not searching, sets it off), and the walk going round it; then a character a level tired and nearly another (pc.hm\'s vol and pace lines: the pace a run) running down a passage, tired a level more (its universal penalty one more); one two levels tired resting ten minutes (61 rounds waited), a level gone',
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['cp /ram/c.hm /ram/r.hm', 'cp /ram/c.hm /ram/t.hm', 'echo ml awa 95 >> /ram/c.hm',
        'dq0 -p t -s 16 -c /ram/c.hm -T', 'face east', 'force', 'e', 'force', 'force', 'search for traps as I go', 'e', 'e', 'quit',
        'echo vol 1 0 0 0 0 >> /ram/t.hm', 'echo pace 4 0 5990 >> /ram/t.hm', 'dq0 -p t -s 16 -c /ram/t.hm -T', 'face east', 'force', 'e', 'quit',
        'echo vol 2 0 0 0 0 >> /ram/r.hm', 'dq0 -p t -s 16 -c /ram/r.hm -T', ...Array(61).fill('z'), 'quit', 'echo $status'] })) },
      expect: ['% echo $status'],
      start(m) {   // (The door east forced and its blade dodged, dice2: the walks beyond it the test's, not in shock nor shut out)
        const dodge = { kind: 'TEST', a: 'P_DODGE_HAZARD', actor: -1, grade: 'pass' };
        dq0Scene(m, [{ g: 1, line: 'force', n: 1, rig: [dodge] }, { g: 2, line: 'force', n: 1, rig: [{ kind: 'TEST', a: 'P_FORCE', actor: -1, grade: 'pass' }, dodge] }]);
      },
      check(m) {
        const T = dq0Turns(m), f = [], s = T.of('search for traps as I go'), e1 = T.after(s, 'e'), e2 = T.after(e1, 'e');
        if (!s.after || !(s.after.pc.watch & 1)) f.push('not searching for traps as it goes');
        dq0Need(f, e1, 'E_TRAP', { tk: 'TK_BLADE', tt: 'TT_PLATE', to: 'TO_FOUND' }, 'the plate not found by the search as it went');
        for (const t of [e1, e2]) dq0Never(f, t, 'E_TRAP', { to: 'TO_SPRUNG' }, 'the plate set off, searching');
        dq0Need(f, e2, 'E_ARRIVE', {}, 'the walk not gone on round the plate');
        // (The referee's universal penalty, the status line's "UP n": fatigue's here, no wounds)
        const up = x => x ? +((x.status.match(/UP (\d+)/) || [])[1]) : NaN;
        const t0 = T.of('dq0 -p t -s 16 -c /ram/t.hm -T'), te = T.after(t0, 'e');
        if (!t0.after || t0.after.pc.gait !== 4) f.push('the tired character\'s pace not its file\'s run');
        if (!(up(t0.after) === 1 && up(te.after) === 2)) f.push('running not tiring a level more: UP ' + up(t0.after) + ', then ' + up(te.after));
        const r0 = T.of('dq0 -p t -s 16 -c /ram/r.hm -T'), rz = T.of('quit', r0.k + 1);
        if (!(up(r0.after) === 2 && up(rz.at) === 1)) f.push('resting ten minutes not a level less tired: UP ' + up(r0.after) + ', then ' + up(rz.at));
        return f;
      },
      sdcard: true
    },
    {
      name: 'dq0grille', near: ['senses'], what: 'Dingus Quest Zero\'s looking through a door\'s little window (the user\'s, 2026-11-14: "I still can\'t look through a little window in a door"; DECISIONS.md\'s looking through a door\'s little window): at seed 1 the door ahead of the start, closed, given a little window with a grille (its record\'s feat, PF_GRILLE: the chunk poked as "look" is typed), examined; looked through by its names ("the little window", "peer through the grille", "the door", "the window" with no window in the room, "the grille"): its eye at it ("look south" beside it a look that way as ever, not through it), what\'s beyond told ("Through the little window in the door you see ..."), not the room\'s other doors; from the far side the same, walked up to first; then given a spy-hole, its cover on the passage\'s side (its bar\'s, the record\'s): looked through, opened (looked through), closed ("The spy-hole\'s cover is closed."); its cover then on the far side: not seen through ("The spy-hole\'s cover is on the far side: you can\'t see through it."); a spy-hole asked for where there\'s none: "You haven\'t seen a spy-hole here."',
      init: 't_rc', cycles: 3000e6,
      machine: { input: dq0Typed(dq0Game({ lines: ['dq0 -p t -s 1 -c /ram/c.hm -T',
        'look through the spy-hole', 'close the door', 'look', 'turn around', 'turn around', 'examine the door', 'look through the little window',
        'peer through the grille', 'look through the door', 'look through the window', 'look south', 'close the little window', 'open the door',
        // (The denizens sent off as the door's opened, gw2's, 2026-11-19: no rat coming into sight to stop a walk where it
        // might, the minds hearing another's noise by the senses' rule; go south to the guardroom's doorway, its door shut
        // behind it as the wait's typed, go north walked back along the passage to it)
        'go south', 'wait', 'go north', 'look through the grille', 'look through the little window', 'turn left', 'examine the door',
        'look through the spy-hole', 'open the spy-hole', 'close the spy-hole', 'turn right', 'look through the spy-hole', 'examine the door',
        'quit', 'echo $status'] })) },
      start(m) {
        dq0Scene(m, [{ g: 1, line: 'open the door', n: 1, call: (h, L, K, at) => dq0Alone(m, h, L, K, at, []) }]);   // (The rats incidental: sent off)
        const a = m.acia, read = a.read, [FEAT, BAR, STATE, PARTS] = require('../lib/hubown.js').evaluate(['offsetof (struct portal, feat)',
          'offsetof (struct portal, bar)', 'offsetof (struct portal, state)', 'offsetof (struct portal, parts)']), PF_GRILLE = 1, PF_PEEP = 2;
        let typed = '', n = 0;
        a.read = (r, t) => {
          if (r === 0 && a.rdrf) {
            const c = a.rx;
            if (c === 13) {
              if (['look', 'wait', 'turn left', 'turn right'].includes(typed) && m.dq0 && !(m.grille && m.grille.set.includes(typed))) {   // (The door's record set, as the line's typed: the next look's; a scene's, the chunk's owner's)
                const line = typed;
                dq0SceneNow(m, (h, L) => {
                  const u16 = o => h[o] | h[o + 1] << 8;
                  if (!m.grille) {              // (The door ahead, closed, the start's: the cell's south door)
                    const px = u16(L.pcX), py = u16(L.pcY), f = h[L.pcFace];
                    m.grille = { sn: h[L.pcSn], x: px + [0, 1, 1, 1, 0, -1, -1, -1][f], y: py + [-1, -1, 0, 1, 1, 1, 0, -1][f], f, set: [] };
                  }
                  const g = m.grille, P = dq0PortalAt(m, g.sn, g.x, g.y), k = n++;
                  if (P) {
                    if (k === 0) P.b[P.o + FEAT] = PF_GRILLE;   // (A little window, a grille across it)
                    if (k === 1) {              // (In the guardroom: shut behind it, not known, so the walk back stops at it)
                      P.b[P.o + STATE] &= ~1;
                      P.b[P.o + PARTS] &= ~0x80;
                    }
                    if (k >= 2) {               // (A spy-hole, its cover on the passage's side, then the cell's)
                      P.b[P.o + FEAT] = PF_PEEP;
                      P.b[P.o + BAR] = k === 2 ? g.f >> 1 : ((g.f >> 1) + 2) & 3;
                    }
                    g.set.push(line);
                  }
                }, null, 'dq0grille\'s door at "' + line + '"', true);
              }
              typed = '';
            } else if (c >= 32 && c < 127) typed += String.fromCharCode(c);
          }
          return read(r, t);
        };
      },
      expect: ['% echo $status'],
      check(m, out) {
        const f = [], s = dq0Prose(out), g = m.grille;
        if (!g || g.set.length !== 4 || g.f & 1) return ['the scene not set: no door ahead at the start, faced square on: ' + JSON.stringify(g)];
        // (Each answer, in order of the lines, its words: what it must say, what it mustn't)
        const A = dq0Answers(out).filter(x => x.cmd), see = 'Through the little window in the door you see ', hole = 'Through the spy-hole in the door you see ';
        const want = [
          ['look through the spy-hole', ["You haven't seen a spy-hole here."]],
          ['examine the door', ['A little window is cut in it, a grille across it.']],
          ['look through the little window', ['You peer ahead.', see + 'a passage, 5 feet of it.']],
          ['peer through the grille', [see + 'a passage, 5 feet of it.']],
          ['look through the door', [see + 'a passage, 5 feet of it.']],
          ['look through the window', [see + 'a passage, 5 feet of it.']],   // (No window in the cell: the door's little one)
          ['look south', ["You can't see past the door ahead: it's closed."]],   // (A look that way, not asked through it: as ever)
          ['close the little window', ['The little window has no shutter: only its grille.']],
          ['look through the grille', ['You turn to face north.', see + 'into the cell.']],   // (The far side: turned to it first)
          ['look through the little window', [see + 'into the cell.']],
          ['examine the door', ['A spy-hole is cut in it, its cover on this side.']],
          ['look through the spy-hole', [hole + 'into the cell.']],
          ['open the spy-hole', [hole + 'into the cell.']],
          ['close the spy-hole', ["The spy-hole's cover is closed."]],
          ['look through the spy-hole', ["The spy-hole's cover is on the far side: you can't see through it."]],
          ['examine the door', ['A spy-hole is cut in it, its cover on the far side.']]
        ];
        let at = 0;
        for (const [cmd, words] of want) {
          const i = A.findIndex((x, k) => k >= at && x.cmd === cmd);
          if (i < 0) { f.push('no answer to "' + cmd + '" (after answer ' + at + ')'); continue; }
          at = i + 1;
          inTurn(A[i].text, words, f, cmd + ': ');
          if (/^(look|peer)/.test(cmd) && cmd !== 'look south' && /can't see past the door/.test(A[i].text)) f.push(cmd + ": the door's little window not looked through: " + A[i].text);
          if (/^(look|peer)/.test(cmd) && /Through the (little window|spy-hole)/.test(A[i].text) && /You can't see past|Down the passage|Through the (open|door)/.test(A[i].text))
            f.push(cmd + ': more than the door looked through told: ' + A[i].text);
        }
        if (process.env.DQ0SHOW) f.push(s.slice(s.indexOf('> look through the spy-hole')));
        return f;
      },
      sdcard: true
    },
  ],
};
