// ****************************************************************************
// golddigger.js - Gold Digger's tests (games/golddigger: the game in HyForth), run with the games' (../../dq0/tests/
// tests.js lists this file; hydra-os/tests/tests.js says what an entry has).  Each boots to rc, starts forth -l, loads
// the game from a card of its own (gdCard: the files as the build packs them, pack.js; tests/rules.txt, the rules'
// scenes; three key logs) and prints the rules' state (.gd: T the tick, L the level, M the miner's x,y,state, P the
// pursuers', G the gold left, S the score in tens, V the lives, X the mode: 0 play, 1 caught, 2 level done, 3 game
// over, 4 won, 5 getting ready).
//   gdreplay   three key logs replayed with no screen (gd-replay) to the states they reached when made
//   gdrules    the rules' scenes, tick by tick (gd-ticks): digging, refilling, a trap, climbing out, gold dropped,
//              a pursuer lost in a hole and back at the top, the way out, the next level, death and lives
//   gdtime     the rules' tick timed with six pursuers on the busiest level (8): the game task's own cycles
//              between the markers m-tick and m-end (the emulator's profile), mean, 99th percentile and worst
//   gdshow     a replay shown on a Vera X (gd-show): the screen's tiles and the sprites as the rules left them
//   gdstart    each level's start fair: its opening played with the miner not safe, starting 3/4 s after GO, gets
//              the miner up its nearest ladder alive; and standing still, the miner isn't caught in the first 2 s
//   gdcard     the one-word start from the SD card's image as built (bin/sdcard.img), with no Vera X: the quick
//              start taken (gd.img, the build's: image.js), then the claim refused and the shell back
//   gdimage    the quick start's other times, on a card without one: the source loaded and gd.img made; that taken; a
//              file of the game's changed, so the source again and gd.img made again; that taken; and a second script over
//              the same files (gd2, with its own image and its own start: gdstart.fs's gd-image and gd-main), both ways
//   gdsaved    gdreplay's logs, the game started from an image of itself (save-image, load-image): the same states
// With GD_IMAGE=1 every test that loads the game from its source does so from an image of it, made first.
'use strict';
const fs = require('fs');
const path = require('path');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { CARD_DIR, imageCard } = require('../../../hydra-os/tests/lib/common.js');
const { pack } = require('../pack.js');
const { makeLog } = require('./mklog.js');

// The key logs, (count, action) pairs: LOG1 steered through level 1 (all its gold, the escape ladder, the top: the
// next level begun), LOG3 through level 3 (digging into and out of its rock pockets; a pursuer took the last gold),
// both with the miner safe (safe: the pursuers can't catch it); LOG7 a run of mklog.js's on level 7, the miner not
// safe (caught, lives lost)
const LOG1 = [60, 0, 43, 1, 171, 2, 106, 3, 150, 1, 85, 3, 85, 2, 86, 3, 85, 1, 232, 2, 120, 0, 21, 1, 171, 2, 85, 3, 86, 2,
  85, 1, 85, 4, 107, 2, 85, 4, 128, 1, 107, 4, 85, 2, 86, 1, 106, 3, 128, 2, 86, 3, 106, 1, 128, 3, 120, 0];
const LOG3 = [60, 0, 86, 2, 42, 1, 192, 3, 64, 2, 22, 1, 24, 6, 16, 2, 80, 0, 24, 5, 16, 1, 82, 0, 80, 2, 60, 0, 86, 2, 248, 3,
  29, 3, 149, 1, 248, 2, 115, 2, 85, 4, 64, 1, 24, 5, 16, 1, 82, 0, 24, 6, 16, 2, 80, 0, 64, 2, 64, 4, 64, 2, 64, 1, 248, 3,
  29, 3, 248, 1, 179, 1];
const LOG7 = makeLog(7, 2000);

// ---- gdstart: each level's opening, the miner not safe.  The player is given 3/4 of a second (45 ticks) after the
// GET READY pause (60) to react: the half second a player needs and a quarter more, so that a start winnable only by
// the quickest hands fails too.  Then the obvious route, (count, action) pairs (1 left, 2 right, 3 up), to where the
// miner is out of the gloomers' reach for now (x, y in pixels: up its nearest ladder; on level 8, up and along the
// middle floor to its two nuggets).  The latest starts (ticks after GO) at which each route still worked when this was
// made: 145 300+ 300+ 95 140 100 75 120 (levels 1-8; before the starts were mended, 40 300+ 300+ none 140 20 75 40)
const REACT = 45, STILL = 120;
const STARTS = [
  [1, [127, 2, 107, 3], [160, 160]],             // right to the ladder at column 10, up to the floor above
  [2, [42, 2, 107, 3], [80, 160]],               // right to the ladder at column 5, up
  [3, [42, 2, 64, 3], [48, 192]],                // right to the ladder at column 3, up past the rock floor
  [4, [85, 2, 106, 3], [160, 160]],              // right to the ladder at column 10, up
  [5, [85, 2, 106, 3], [80, 160]],               // right to the ladder at column 5, up
  [6, [127, 2, 64, 3], [224, 192]],              // right to the shaft's ladder at column 14 (the only way up), up
  [7, [42, 2, 64, 3], [64, 192]],                // right to the ladder at column 4, up
  [8, [21, 2, 128, 3, 64, 2], [224, 144]],       // right to the ladder at column 11, up to the middle floor, right
].map(([l, moves, at]) => ({ l, at, log: [60 + REACT, 0, ...moves] }));
const START_LINES = STARTS.flatMap(s => ['0 safe ! s" /sd/0/gds' + s.l + '.log" ' + s.l + ' 77 gd-replay',
  '0 safe ! ' + s.l + ' new-game 77 seed ! ' + (60 + STILL) + ' 0 gd-ticks .gd']);

const GD = path.join(__dirname, '..');
function gdCard(name) {   // (a card and a folder each: the tests run side by side)
  fs.mkdirSync(CARD_DIR, { recursive: true });
  const dir = path.join(CARD_DIR, name);
  pack(dir);
  hydrafs.setNow(0x1000);
  const f = path.join(CARD_DIR, name + '.img');
  hydrafs.mkfs(f, 8, 'GD', undefined, true);
  const v = new hydrafs.Volume(f);
  v.mkdir('games'); v.mkdir('games/lib'); v.mkdir('games/lib/golddigger');
  for (const n of fs.readdirSync(dir)) v.put(n === 'golddigger' ? 'games/golddigger' : 'games/lib/golddigger/' + n, fs.readFileSync(path.join(dir, n)));
  v.put('games/gd2', Buffer.from(SECOND));
  v.put('save.fs', Buffer.from(SAVE));
  v.put('games/lib/golddigger/rules.txt', fs.readFileSync(path.join(GD, 'tests', 'rules.txt')));
  v.put('gd1.log', Buffer.from(LOG1)); v.put('gd3.log', Buffer.from(LOG3)); v.put('gd7.log', LOG7);
  v.put('gd1s.log', Buffer.from(LOG1.slice(0, 18)));   // (its first 871 ticks: gdshow's)
  for (const s of STARTS) v.put('gds' + s.l + '.log', Buffer.from(s.log));
  v.close();
  return [imageCard(0, f, 16384)];
}

// The lines typed at forth -l (each after its prompt) and the start: the game loaded
const SOURCE = ['forth -l', 'include /sd/0/games/lib/golddigger/gd.fs'];
// The same from an image (save.fs: the game loaded by a script, as its start is, for there's no room for lib image beside
// lib shell, and saved with no first word), at forth's own prompt: " ok", none before the first line (so that's typed after
// a pause)
const SAVED = ['forth /sd/0/save.fs', 'forth /sd/0/gd.img'];
const SAVE = 'include /sd/0/games/lib/golddigger/gd.fs\nlib image\n0 s" /sd/0/gd.img" save-image throw\n';
// Another script over the game's files (as the level editor's would be): the game's, its image and its start others
const SECOND = fs.readFileSync(path.join(GD, 'golddigger'), 'latin1').replace(/\r/g, '').replace('" gd.img"', '" gd2.img"').replace('" gd-play"', '" 3 new-game .gd"');
const OK_TOO = { prompts: ['% ', '> ', ' ok\r\n'] };
const fromImage = lines => ({ ...OK_TOO, input: typed(SAVED) + '\u0100'.repeat(24) + '\r' + typed(lines) });
const IMAGE = !!process.env.GD_IMAGE, loaded = lines => IMAGE ? fromImage(lines) : { input: typed([...SOURCE, ...lines]) };
const typed = lines => lines.map(l => '\u0101' + l + '\r').join('');
// A .gd line read: { t, l, m: [x, y, st], p: [[x, y, st] ...], g, s, v, x }
const ST = /T=(\d+) L=(\d+) M=(\S+) P=(.*?)G=(\d+) S=(\d+) V=(\d+) X=(\d+)/;
function states(out) {
  if (process.env.GD_DUMP) fs.appendFileSync(process.env.GD_DUMP, out + '\n----\n');
  const r = [];
  for (const k of out.matchAll(new RegExp(ST, 'g'))) {
    const xy = s => s.split(',').map(Number);
    r.push({ t: +k[1], l: +k[2], m: xy(k[3]), p: k[4].trim() ? k[4].trim().split(/\s+/).map(xy) : [], g: +k[5], s: +k[6], v: +k[7], x: +k[8], line: k[0] });
  }
  return r;
}

// ---- gdreplay: the logs' end states (as each was when made: a change to the rules that moves them is a change to see)
const REPLAYS = [
  ['1 safe ! s" /sd/0/gd1.log" 1 77 gd-replay', 'T=3028 L=2 M=48,240,0 P=208,240,0 336,240,0 G=8 S=170 V=6 X=5'],
  ['1 safe ! s" /sd/0/gd3.log" 3 77 gd-replay', 'T=3074 L=3 M=48,32,0 P=100,32,0 292,32,0 G=1 S=70 V=5 X=0'],
  ['0 safe ! s" /sd/0/gd7.log" 7 77 gd-replay', null],
];

// ---- gdrules: the scenes (tests/rules.txt) and what each line must show; .h: a tile's kind/hole bit (kind: 0 open,
// 1 earth, 2 rock, 3 ladder, 5 gold, 6 escape ladder not yet shown); .p: a pursuer's gold count (> 0 carried, < 0
// just dropped) and wake tick; .st: a hole's stage of filling; .row: a row's kinds
const HELPERS = [': .h ( x y -- ) swap 1+ 32 * + lv + c@ dup 4 rshift 0 .r [char] / emit 8 and 0<> 1 and . ;',
  ': .p ( n -- ) rec dup 12 + @ . 10 + @ . ;', ': .st ( x y -- ) swap 1+ 32 * + hole-stage . ;',
  ': .row ( y -- ) 28 0 do i over swap 1+ 32 * + lv + c@ 4 rshift [char] 0 + emit loop drop space ;',
  's" rules.txt" gd-levels count-levels nlev ?'];
const SCENES = [
  // 1: dig left into rock refused; dig right; the hole open, filling, filled; dug again, the miner in it as it fills
  ['1 new-game 60 0 gd-ticks 20 5 gd-ticks .gd space 4 15 .h', 'T=80 L=1 M=80,224,0 P=G=1 S=0 V=5 X=0 2/0 '],
  ['30 6 gd-ticks .gd space 6 15 .h', 'T=110 L=1 M=80,224,0 P=G=1 S=0 V=5 X=0 1/1 '],
  ['410 0 gd-ticks .gd space 6 15 .h 6 15 .st', 'T=520 L=1 M=80,224,0 P=G=1 S=0 V=5 X=0 1/1 0 '],
  ['20 0 gd-ticks .gd space 6 15 .h 6 15 .st', 'T=540 L=1 M=80,224,0 P=G=1 S=0 V=5 X=0 1/1 2 '],
  ['30 0 gd-ticks .gd space 6 15 .h', 'T=570 L=1 M=80,224,0 P=G=1 S=0 V=5 X=0 1/0 '],
  ['30 6 gd-ticks 24 2 gd-ticks .gd space 6 15 .h', 'T=624 L=1 M=96,234,1 P=G=1 S=0 V=5 X=0 1/1 '],
  ['440 0 gd-ticks .gd', 'T=1064 L=1 M=96,240,0 P=G=1 S=0 V=5 X=1'],
  ['90 0 gd-ticks .gd', 'T=1154 L=1 M=80,224,0 P=G=1 S=0 V=4 X=5'],
  // 2: a gloomer takes gold, falls into the miner's hole (trapped, 50 points), the gold left above the hole; climbs
  // out; then, the miner no longer safe, its touch
  ['1 safe ! 2 new-game 60 0 gd-ticks 30 6 gd-ticks .gd space 1 .p 3 15 .h', 'T=90 L=2 M=32,224,0 P=138,224,0 G=2 S=0 V=5 X=0 0 0 1/1 '],
  ['80 0 gd-ticks .gd space 1 .p', 'T=170 L=2 M=32,224,0 P=78,224,0 G=2 S=0 V=5 X=0 44 0 '],
  ['80 0 gd-ticks .gd space 1 .p 3 14 .h', 'T=250 L=2 M=32,224,0 P=48,240,3 G=2 S=5 V=5 X=0 0 373 5/0 '],
  ['150 0 gd-ticks .gd space 1 .p', 'T=400 L=2 M=32,224,0 P=45,224,4 G=2 S=5 V=5 X=0 0 373 '],
  ['50 0 gd-ticks .gd space 1 .p 3 14 .h', 'T=450 L=2 M=32,224,0 P=32,224,0 G=2 S=5 V=5 X=0 0 373 5/0 '],
  ['0 safe ! 1 0 gd-ticks .gd', 'T=451 L=2 M=32,224,0 P=32,224,0 G=2 S=5 V=5 X=1'],
  // 3: a gloomer trapped late, still in the hole as it fills: gone (100 points), back at the top later, falling
  ['1 safe ! 3 new-game 60 0 gd-ticks 30 6 gd-ticks 300 0 gd-ticks .gd space 1 .p', 'T=390 L=3 M=32,224,0 P=54,226,1 G=1 S=0 V=5 X=0 0 0 '],
  ['100 0 gd-ticks .gd space 1 .p', 'T=490 L=3 M=32,224,0 P=48,240,3 G=1 S=5 V=5 X=0 0 578 '],
  ['50 0 gd-ticks .gd space 1 .p 3 15 .h', 'T=540 L=3 M=32,224,0 P=48,240,5 G=1 S=15 V=5 X=0 0 659 1/0 '],
  ['150 0 gd-ticks .gd space 1 .p', 'T=690 L=3 M=32,224,0 P=48,11,1 G=1 S=15 V=5 X=0 0 659 '],
  // 4: the last gold taken: the escape ladder shown; up it to the top: the level done (1,000 points), the next level
  // (a life more)
  ['0 safe ! 4 new-game 60 0 gd-ticks .gd space 6 5 .h', 'T=60 L=4 M=32,224,0 P=G=1 S=0 V=5 X=0 6/0 '],
  ['50 2 gd-ticks .gd space 6 5 .h 6 14 .h', 'T=110 L=4 M=69,224,0 P=G=0 S=10 V=5 X=0 3/0 3/0 '],
  ['36 2 gd-ticks 320 3 gd-ticks .gd', 'T=466 L=4 M=96,0,0 P=G=0 S=110 V=5 X=2'],
  ['120 0 gd-ticks .gd', 'T=586 L=5 M=0,224,0 P=432,224,0 G=1 S=110 V=6 X=5'],
  // 5: a gloomer takes gold, carries it a while and drops it on a free floor; catches the miner: a life lost
  ['5 new-game 8 seed ! 120 0 gd-ticks .gd space 1 .p 14 .row', 'T=120 L=5 M=0,224,0 P=387,224,0 G=1 S=0 V=5 X=0 19 0 0000000000000000000000000000 '],
  ['400 0 gd-ticks .gd space 1 .p 14 .row', 'T=520 L=5 M=0,224,0 P=87,224,0 G=1 S=0 V=5 X=0 -20 0 0000005000000000000000000000 '],
  ['190 0 gd-ticks .gd', 'T=710 L=5 M=0,224,0 P=7,224,0 G=1 S=0 V=5 X=1'],
  ['90 0 gd-ticks .gd', 'T=800 L=5 M=0,224,0 P=415,224,0 G=1 S=0 V=4 X=0'],
];

// ---- gdtime: the markers' code (stub, code address, bank) found; the ticks counted in the game task's own cycles
const BUDGET = { mean: 12000, p99: 20000, max: 20000 };
const timing = { m: null, seen: 0, at: null, T: -1, own: 0, o0: 0, ticks: [] };
function timeStep(task, page, pc, cyc) {
  const s = timing, m = s.m;
  if (!m) return;
  if (!s.at) {
    if (m.out.length === s.seen) return;
    s.seen = m.out.length;
    const k = m.out.match(/MK (\d+) (\d+) (\d+) (\d+) /);
    if (k) s.at = k.slice(1).map(Number);
    return;
  }
  if (task === s.T) s.own += cyc;
  if (pc === s.at[0] && m.taskRam[task][0] === s.at[1]) { s.T = task; s.o0 = s.own; }
  else if (pc === s.at[2] && m.taskRam[task][0] === s.at[3] && task === s.T) s.ticks.push(s.own - s.o0);
}
const stats = a => { const s = a.slice().sort((x, y) => x - y); return { n: a.length, mean: Math.round(a.reduce((x, y) => x + y, 0) / (a.length || 1)), p99: s[Math.floor(0.99 * (s.length - 1))], max: s[s.length - 1] }; };

// ---- gdcard, gdimage: the one-word start, from the image and from the source, where there's no Vera X
const GOLD = '/sd/0/games/golddigger', GOLD2 = '/sd/0/games/gd2';
const START_LINE = fs.readFileSync(path.join(GD, 'golddigger'), 'latin1').split('\n').findIndex(l => l.trim() === 'gd-start') + 1;
const QUICK = '% ' + GOLD + '\nGold Digger: loading \nnot found\n';
const PARTS = (fs.readFileSync(path.join(GD, 'gd.fs'), 'latin1').match(/" gd-part/g) || []).length;   // (gd.fs's: a dot each)
const SLOW = '% ' + GOLD + '\nGold Digger: loading ' + '.'.repeat(PARTS) + '\n' + GOLD + ':' + START_LINE + ': not found\n';

// (The selector, base/sim/select.js, reads the entries from module.exports's tests list, as it is written here)
module.exports = {
  tests: [
    {
      name: 'gdreplay', what: 'Gold Digger\'s key logs replayed with no screen (gd-replay, a fixed seed): level 1 steered to its end (all the gold, the escape ladder, the top, level 2 begun), level 3 into and out of its rock pockets by digging, level 7 a made-up run where the miner is caught; each to the tick count, positions, gold left, score, lives and mode it reached when it was made',
      init: 't_rc', cycles: 400e6,
      get machine() { return { sd: gdCard('gdreplay'), ...loaded([...REPLAYS.map(r => r[0]), 'bye']) }; },
      expect: [...REPLAYS.filter(r => r[1]).map(r => r[0] + '\n' + r[1]), 'T=2000 L=7 ', 'bye\n'],
      check(m, out) {
        const f = [], s = states(out);
        if (s.length !== 3) return ['3 states wanted, ' + s.length + ' printed'];
        if (s[0].l !== 2 || s[0].s < 170) f.push('level 1\'s log didn\'t finish the level: ' + s[0].line);
        if (s[1].g >= 8 || s[1].s < 70) f.push('level 3\'s log didn\'t find gold: ' + s[1].line);
        if (s[2].v >= 5) f.push('level 7\'s log: the miner never caught: ' + s[2].line);
        if (s[2].p.length !== 5) f.push('level 7: 5 pursuers wanted: ' + s[2].line);
        return f;
      },
    },
    {
      name: 'gdsaved', what: 'Gold Digger saved once it\'s loaded (lib image: save-image, no first word) and started from that in another forth (load-image): gdreplay\'s logs to the same states',
      init: 't_rc', cycles: 500e6,
      get machine() { return { sd: gdCard('gdsaved'), ...fromImage([...REPLAYS.map(r => r[0]), 'bye']) }; },
      expect: [...REPLAYS.filter(r => r[1]).map(r => r[0] + '\n' + r[1]), 'T=2000 L=7 ', 'bye\n'],
    },
    {
      name: 'gdrules', what: 'Gold Digger\'s rules in small scenes (tests/rules.txt), tick by tick: a dig into rock refused, one into earth made; the hole open 420 ticks, filling in three stages, filled; the miner in a hole as it fills (a life lost); a pursuer taking gold, falling into a hole (trapped, its gold left above it), climbing out after 150 ticks; one still in a hole as it fills (gone, then back at the top); the last gold found (the escape ladder shown), the top reached (the level done, the next begun, a life more); gold carried and dropped on a free floor; death by a pursuer\'s touch',
      init: 't_rc', cycles: 300e6,
      get machine() { return { sd: gdCard('gdrules'), ...loaded([...HELPERS, ...SCENES.map(s => s[0]), 'bye']) }; },
      expect: [...SCENES.map(s => s[0] + '\n' + s[1]), 'bye\n'],
      check(m, out) {
        const f = [], s = states(out);
        const at = t => s.slice(8).find(x => x.t === t) || {};   // (scene 1's are the first 8)
        if (s[7].v !== 4) f.push('the miner buried in a filled hole: no life lost');
        if (!(at(250).p || [[]])[0] || at(250).p[0][2] !== 3) f.push('the gloomer not trapped');
        if (!(at(400).p || [[]])[0] || at(400).p[0][2] !== 4) f.push('the gloomer not climbing out');
        if (!(at(540).p || [[]])[0] || at(540).p[0][2] !== 5) f.push('the gloomer not gone in the filled hole');
        if (at(466).x !== 2 || at(586).l !== 5) f.push('the way out: the level not done, or the next not begun');
        if (at(710).x !== 1) f.push('the gloomer\'s touch: the miner not caught');
        return f;
      },
    },
    {
      name: 'gdtime', what: 'Gold Digger\'s rules\' tick timed on level 8 with six pursuers, 3000 ticks of a made-up run (gd-wander) with the miner safe (so all six stay near it): the game task\'s own cycles between the markers m-tick and m-end, each play tick; mean at most ' + BUDGET.mean + ', 99th percentile ' + BUDGET.p99 + ', worst ' + BUDGET.max + ' (the brief\'s budget: about 20,000 a tick, a 1.8D frame 59,659)',
      init: 't_rc', cycles: 500e6,
      get machine() {
        Object.assign(timing, { m: null, seen: 0, at: null, T: -1, own: 0, o0: 0, ticks: [] });
        return { sd: gdCard('gdtime'), profile: 0, profileStep: timeStep,
          ...loaded([': mk ." MK " ; : .m \' dup 4 + @ u. 3 + c@ u. ;', 'mk .m m-tick .m m-end',
            '1 safe ! 5 wseed ! count-levels 8 new-game 3000 gd-wander .gd', 'bye']) };
      },
      start(m) { timing.m = m; },
      expect: ['T=3000 L=8 ', 'bye\n'],
      check(m, out) {
        const f = [], st = stats(timing.ticks), s = states(out);
        if (!timing.at) return ['the markers\' addresses not printed'];
        if (s.length !== 1 || s[0].p.length !== 6) f.push('six pursuers wanted: ' + (s[0] || {}).line);
        if (st.n < 2800) f.push('too few play ticks timed: ' + st.n);
        for (const k of ['mean', 'p99', 'max']) if (!(st[k] <= BUDGET[k])) f.push('the tick\'s ' + k + ' ' + st[k] + ' cycles, over ' + BUDGET[k]);
        timing.result = st;
        if (process.env.GD_DUMP) fs.appendFileSync(process.env.GD_DUMP, 'gdtime ' + JSON.stringify(st) + '\n');
        return f;
      },
    },
    {
      name: 'gdshow', what: 'Gold Digger on a Vera X: the first 871 ticks of level 1\'s log replayed with no screen, then shown (gd-show-run: the Vera X claimed, the art read, the font made, the sound opened, the ticks a frame owes run, each from the log): the same state both ways (the drawing never puts the rules off); the map\'s tiles (the frame, the level\'s earth, ladders and gold, the gold found gone) and the miner\'s and the gloomer\'s sprites where the rules left them',
      init: 't_rc', cycles: 300e6,
      get machine() { return { vera: true, sd: gdCard('gdshow'), ...loaded(['1 safe ! s" /sd/0/gd1s.log" 1 77 gd-replay',
        '1 safe ! s" /sd/0/gd1s.log" log-load 1 77 gd-show-run .gd', '0 drop']) }; },
      expect: ['gd-replay\nT=871 L=1 ', 'gd-show-run .gd\nT=871 L=1 ', (IMAGE ? '' : '> ') + '0 drop'],   // (the end: the chip still claimed, as the rules left it)
      check(m, out) {
        const f = [], v = m.vera.vram, s = states(out);
        if (s.length !== 2) return ['2 states wanted, ' + s.length + ' printed'];
        if (s[0].line !== s[1].line) f.push('shown, the replay came out otherwise: ' + s[1].line + ', not ' + s[0].line);
        const tile = (x, y) => v[(y * 64 + x) * 2], at = (x, y) => tile(x + 6, y + 5);
        if (tile(5, 4) !== 14 || tile(34, 21) !== 11) f.push('the frame\'s corners: ' + tile(5, 4) + ', ' + tile(34, 21));
        // level 1: row 3 earth, a ladder at column 7; the gold at 2,15 found (open), the gold at 24,15 not
        if (at(0, 3) !== 1 || at(7, 3) !== 4) f.push('level 1\'s row 3 on the screen: ' + at(0, 3) + ' ' + at(7, 3));
        if (at(2, 15) !== 0 || at(24, 15) !== 6) f.push('level 1\'s gold on the screen: ' + at(2, 15) + ' ' + at(24, 15));
        const spr = n => v.subarray(0x1FC00 + n * 8, 0x1FC00 + n * 8 + 8), xy = n => [spr(n)[2] | spr(n)[3] << 8, spr(n)[4] | spr(n)[5] << 8];
        const st = s[1];
        for (const [n, a] of [[0, st.m], [1, st.p[0]]]) {
          const [x, y] = xy(n);
          if (x !== a[0] + 96 || y !== a[1] + 80) f.push('sprite ' + n + ' at ' + x + ',' + y + ', not ' + (a[0] + 96) + ',' + (a[1] + 80));
          // (shown: in front of the layers, 16 x 16, its image one of the actor's own: the miner's 0-6, a gloomer's 7-13)
          const sp = spr(n), img = (sp[0] | sp[1] << 8) - 512;
          if ((sp[6] & 12) !== 12 || sp[7] >> 4 !== 5) f.push('sprite ' + n + ' not shown in front at 16 x 16: ' + [...sp].join(' '));
          if (img % 4 || (n ? img < 28 || img > 52 : img < 0 || img > 24)) f.push('sprite ' + n + '\'s image not its own: ' + [...sp].join(' '));
        }
        return f;
      },
    },
    {
      name: 'gdstart', what: 'Gold Digger\'s level starts fair, the miner not safe: on each level 1-8, its opening (a key log) started ' + REACT + ' ticks (3/4 s) after GO takes the miner up its nearest ladder (level 8: on to the middle floor\'s gold) alive, lives unchanged; and a miner standing still isn\'t caught in the first ' + STILL + ' ticks (2 s)',
      init: 't_rc', cycles: 300e6,
      get machine() { return { sd: gdCard('gdstart'), ...loaded([...START_LINES, 'bye']) }; },
      expect: ['bye\n'],
      check(m, out) {
        const f = [], s = states(out);
        if (s.length !== 2 * STARTS.length) return [2 * STARTS.length + ' states wanted, ' + s.length + ' printed'];
        STARTS.forEach((g, i) => {
          const r = s[2 * i], w = s[2 * i + 1];
          if (r.l !== g.l || r.x !== 0 || r.v !== 5) f.push('level ' + g.l + '\'s start: the miner caught on the way out: ' + r.line);
          else if (r.m[0] !== g.at[0] || r.m[1] !== g.at[1]) f.push('level ' + g.l + '\'s start: the miner not at ' + g.at + ': ' + r.line);
          if (w.l !== g.l || w.x !== 0 || w.v !== 5) f.push('level ' + g.l + ': the miner standing still caught within ' + STILL + ' ticks: ' + w.line);
        });
        return f;
      },
    },
    {
      name: 'gdcard', what: 'Gold Digger\'s one-word start from the SD card\'s image as the build made it (/sd/0/games/golddigger, the packed files in games/lib/golddigger), on a board with no Vera X: the quick start the build made taken (gd.img: no dots), then the Vera X\'s claim refused and the shell back',
      init: 't_rc', cycles: 200e6, sdcard: true,
      machine: { input: typed([GOLD, 'echo back']) },
      expect: [QUICK + '% echo back\nback\n'],   // (gd-play's claim: no /dev/vid)
    },
    {
      name: 'gdimage', what: 'Gold Digger\'s one-word start on a card with no quick start, and no Vera X: its files loaded (a dot each) and its image saved; the image taken the next time; one of its files changed: loaded as text again, its image saved again, and that taken; then a second script over the same files, with an image of its own, both ways, and the first\'s image still taken',
      init: 't_rc', cycles: 900e6,
      get machine() { return { sd: gdCard('gdimage'), input: typed([GOLD, GOLD, 'echo >>/sd/0/games/lib/golddigger/gdrules.fs', GOLD, GOLD, GOLD2, GOLD2, GOLD, 'echo back']) }; },
      expect: [SLOW + QUICK + '% echo >>/sd/0/games/lib/golddigger/gdrules.fs\n' + SLOW + QUICK, '% echo back\nback\n'],
      check(m, out) {   // (the second script: its own start's line both times, from the source and from its image; gd.img as it was)
        const k = out.match(new RegExp('% ' + GOLD2 + '\nGold Digger: loading (\\.*)\n(T=0 L=3 .*)\n% ' + GOLD2 + '\nGold Digger: loading (\\.*)\n(T=0 L=3 .*)\n([^]*)$'));
        if (!k) return ['the second script\'s lines aren\'t there'];
        return [...(k[1].length !== PARTS ? ['the second script didn\'t load the source'] : []), ...(k[3] ? ['the second script didn\'t take its image'] : []),
          ...(k[2] !== k[4] ? ['the second script\'s start differs: ' + k[2] + ' / ' + k[4]] : []),
          ...(k[5].startsWith(QUICK + '% echo back\nback\n') ? [] : ['the first script\'s image isn\'t taken after: ' + k[5].slice(0, 200)])];
      },
    },
  ],
  states, gdCard, timing, STARTS,
};
