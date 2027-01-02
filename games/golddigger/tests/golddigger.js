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
//   gdmodel    the PC's model of the rules (tools/model.js) against the game, the whole state after every tick
//   gdtime     the rules' tick timed with six pursuers on the busiest level (8): the game task's own cycles
//              between the markers m-tick and m-end (the emulator's profile), mean, 99th percentile and worst
//   gdshow     a replay shown on a Vera X (gd-show): the screen's tiles and the sprites as the rules left them
//   gdstart    each level's start fair: its opening played with the miner not safe, starting 3/4 s after GO, gets
//              the miner up its nearest ladder alive; and standing still, the miner isn't caught in the first 2 s
//   gdmusic    a replay shown with the music on and with it off: the same state; notes on the music's channels only when
//              it's on; every channel off after
//   gdpause    a game played at the keyboard: paused (silent, no ticks, none owed after), the music turned off; its
//              recording replayed to the same state; then a score's initials typed into the table
//   gdscores   the ten best: a damaged file read, scores put in order, the file written and read again, one left half
//              way through its writing, one that can't be written, a levels' file's own; the score's top
//   gdwin1-5   each level's whole winning log (tests/wins.txt, found by tools/check.js) replayed, the miner not safe, to the
//              next level's start: the state it ends in as the PC's model said
//   gdedit     the level editor (gdedit.fs) on a Vera X: a level typed in, undone, named, its pace set, tried, saved
//   gdmine     that level's file read again by the editor and copied, then played by the game to its end, and given to the
//              game by name (golddigger FILE LEVEL)
//   gdrefuse   files that aren't the player's levels refused, by the editor and the game, and left as they were
//   gdfull     the editor's save on a card with no room: said, the work still there, the file as it was
//   gdcard     the one-word start from the SD card's image as built (bin/sdcard.img), with no Vera X: the quick
//              start taken (gd.img, the build's: image.js), then the claim refused and the shell back
//   gdimage    the quick start's other times, on a card without one: the source loaded and gd.img made; that taken; a
//              file of the game's changed, so the source again and gd.img made again; that taken; and a second script over
//              the same files (gd2, with its own image and its own start: gdstart.fs's gd-image and gd-main), both ways
//   gdsaved    gdreplay's logs, the game started from an image of itself (save-image, load-image): the same states
//   gdnative   the rules in hylang (../hylang), compiled, beside the model; gdchecked, gdcheckedstart, gdcheckedlevel: their checks on,
//              in a third of the files each
// With GD_IMAGE=1 every test that loads the game from its source does so from an image of it, made first.
'use strict';
const fs = require('fs');
const path = require('path');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { CARD_DIR, imageCard, clockOf } = require('../../../hydra-os/tests/lib/common.js');
const { pack } = require('../pack.js');
const nat = require('../hylang/nat.js');
const { STAMP } = require('../../../hydra-os/tools/sdcard.js');
const { makeLog } = require('./mklog.js');
const model = require('../tools/model.js');
const prove = require('../tools/prove.js');
const hyprove = require('../hylang/prove.js');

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
// (Levels 9 on: the first OPEN ticks of their winning logs, which start as late; where the miner is then, the model's to say)
const OPEN = 300;
const still = l => '0 safe ! ' + l + ' new-game 77 seed ! ' + (60 + STILL) + ' 0 gd-ticks .gd';
const START_LINES = STARTS.flatMap(s => ['0 safe ! s" /sd/0/gds' + s.l + '.log" ' + s.l + ' 77 gd-replay', still(s.l)]);

const GD = path.join(__dirname, '..');
// (a card and a folder each: the tests run side by side; extra: more files, by path; room: only so many bytes left free; hl: the game in hylang on it too, its
// compiled code the build's: { show: more for its game.hl, in place of what it does; named: more of its buffers' names, for that })
function gdCard(name, extra = {}, room = 0, hl = null) {
  fs.mkdirSync(CARD_DIR, { recursive: true });
  const dir = path.join(CARD_DIR, name);
  pack(dir);
  hydrafs.setNow(0x1000);
  const f = path.join(CARD_DIR, name + '.img');
  hydrafs.mkfs(f, 8, 'GD', undefined, true);
  const v = new hydrafs.Volume(f);
  v.mkdir('games'); v.mkdir('games/lib'); v.mkdir('games/lib/golddigger');
  if (hl) hylangFiles(v, dir, hl);
  for (const n of fs.readdirSync(dir).filter(n => !/\.(hl|nat)$|-hl$/.test(n))) v.put(n === 'golddigger' || n === 'gdedit' ? 'games/' + n : 'games/lib/golddigger/' + n, fs.readFileSync(path.join(dir, n)));
  v.put('games/gd2', Buffer.from(SECOND));
  v.put('save.fs', Buffer.from(SAVE));
  v.put('games/lib/golddigger/rules.txt', fs.readFileSync(path.join(GD, 'tests', 'rules.txt')));
  v.put('gd1.log', Buffer.from(LOG1)); v.put('gd3.log', Buffer.from(LOG3)); v.put('gd7.log', LOG7);
  v.put('gd1s.log', Buffer.from(LOG1.slice(0, 18)));   // (its first 871 ticks: gdshow's)
  for (const s of STARTS) v.put('gds' + s.l + '.log', Buffer.from(s.log));
  for (const [n, d] of Object.entries(extra)) v.put(n, Buffer.from(d, 'latin1'));
  if (room) v.put('fill', Buffer.alloc(v.freeCount * v.cluster - room));
  v.close();
  return [imageCard(0, f, 16384)];
}

// The game in hylang put on a card's volume v, from dir, where pack put it: stamped as the build stamps the SD card's, for its compiled code is of files of that time
const HL = path.join(GD, '..', '..', 'hydra-os', 'obj', 'games');
function hylangFiles(v, dir, { show, named }) {
  hydrafs.setNow(STAMP);
  v.put('games/golddigger-hl', fs.readFileSync(path.join(dir, 'golddigger-hl')));
  v.mkdir(nat.HOME + 'hl');
  for (const n of fs.readdirSync(dir).filter(n => /\.hl$/.test(n))) {
    const text = fs.readFileSync(path.join(dir, n), 'latin1'), own = '(if keys (if (load-native) (begin-game)) (no-screen))';
    if (show && n === 'game.hl' && !text.includes(own)) throw new Error('game.hl: not ended by ' + own);
    v.put(nat.HOME + 'hl/' + n, Buffer.from(show && n === 'game.hl' ? text.replace(own, () => show + own) : text, 'latin1'));
  }
  v.put(nat.HOME + 'hl/' + nat.SAVED, named ? nat.packed(fs.readFileSync(path.join(HL, 'golddigger-hl.whole')), named) : fs.readFileSync(path.join(HL, 'golddigger', nat.SAVED)));
  hydrafs.setNow(0x1000);
}

// The lines typed at forth -l (each after its prompt) and the start: the game loaded
const LOAD = ['forth -l', 'include /sd/0/games/lib/golddigger/gd.fs'];
// The same from an image (save.fs: the game loaded by a script, as its start is, for there's no room for lib image beside
// lib shell, and saved with no first word), at forth's own prompt: " ok", none before the first line (so that's typed after
// a pause)
const SAVED = ['forth /sd/0/save.fs', 'forth /sd/0/gd.img'];
const SAVE = 'include /sd/0/games/lib/golddigger/gd.fs\nlib image\n0 s" /sd/0/gd.img" save-image throw\n';
// Another script over the game's files (as the level editor's would be): the game's, its image and its start others
const SECOND = fs.readFileSync(path.join(GD, 'golddigger'), 'latin1').replace(/\r/g, '').replace('" gd.img"', '" gd2.img"').replace('" gd-play"', '" 3 new-game .gd"');
const OK_TOO = { prompts: ['% ', '> ', ' ok\r\n'] };
const fromImage = lines => ({ ...OK_TOO, input: typed(SAVED) + '\u0100'.repeat(24) + '\r' + typed(lines) });
const IMAGE = !!process.env.GD_IMAGE, loaded = lines => IMAGE ? fromImage(lines) : { input: typed([...LOAD, ...lines]) };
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

// ---- The levels' winning logs (tests/wins.txt, found by tools/check.js --wins): { level: { seed, line, log } }, line the
// state it ends in, as .gd prints it
function wins() {
  const r = {}, f = path.join(GD, 'tests', 'wins.txt');
  if (fs.existsSync(f)) for (const l of fs.readFileSync(f, 'latin1').split(/\r?\n/)) {
    if (!/^\d/.test(l)) continue;
    const [n, seed, line, ...log] = l.split(' ');
    r[n] = { seed: +seed, line: line.replace(/_/g, ' '), log: log.map(Number) };
  }
  return r;
}

// ---- gdmodel: the PC's model of the rules (tools/model.js) against the game, tick by tick (tools/prove.js): the two
// steered logs, a made-up run on every level, and the rules' scenes, each as a run (a scene's ticks a log; one whose
// miner stops being safe on the way goes on as another)
const LEVELS = model.parse(fs.readFileSync(path.join(GD, 'levels.txt'), 'latin1'));
const SCENE_LEVELS = model.parse(fs.readFileSync(path.join(GD, 'tests', 'rules.txt'), 'latin1'));
const MODEL_RUNS = [{ level: 1, seed: 77, safe: true, log: LOG1 }, { level: 3, seed: 77, safe: true, log: LOG3 },
  ...LEVELS.map(L => ({ level: L.n, seed: 300 + L.n, safe: L.n % 3 === 0, log: [...makeLog(40 + L.n, 500)] }))];
const SCENE_RUNS = (() => {
  const runs = []; let safe = false, at = null, n = [];
  for (const w of SCENES.flatMap(s => s[0].split(' '))) {
    if (/^\d+$/.test(w)) n.push(+w);
    else if (w === 'new-game') { runs.push(at = { level: n.pop(), seed: 77, safe, log: [], levels: SCENE_LEVELS }); n = []; }
    else if (w === 'gd-ticks') { const act = n.pop(); for (let t = n.pop(); t; t -= Math.min(t, 255)) at.log.push(Math.min(t, 255), act); }
    else if (w === 'safe') { safe = n.pop() === 1; if (at) runs.push(at = { level: at.level, seed: 77, safe, log: [], levels: SCENE_LEVELS, on: true }); }
    else if (w === 'seed') at.seed = n.pop();
  }
  return runs.filter(r => r.log.length);
})();

// ---- gdwin1 to gdwin5: the winning logs replayed, four levels each
const WINS = wins();
const WIN_TESTS = [1, 2, 3, 4, 5].map(k => {
  const ls = LEVELS.map(L => L.n).filter(n => (n - 1) % 5 === k - 1), line = n => '0 safe ! s" /sd/0/w' + n + '.log" ' + n + ' ' + WINS[n].seed + ' gd-replay';
  return {
    name: 'gdwin' + k, what: 'Gold Digger\'s levels ' + ls.join(', ') + ' won, the miner not safe: each one\'s winning key log (tests/wins.txt: found by the level checker on the PC\'s model, its first key 3/4 s after GO) replayed with no screen from its start to the next level\'s (20: to the game won), no life lost, ending as the model said',
    init: 't_rc', cycles: 450e6,
    get machine() { return { sd: gdCard('gdwin' + k, Object.fromEntries(ls.map(n => ['w' + n + '.log', WINS[n].log]))), input: typed([...LOAD, ...ls.map(line), 'bye']) }; },
    expect: [...ls.map(n => line(n) + '\n' + WINS[n].line), 'bye\n'],
    check(m, out) {
      const f = [], s = states(out);
      ls.forEach((n, i) => { const e = s[i] || {}, won = n === LEVELS.length ? e.x === 4 : e.l === n + 1 && e.x === 5;
        if (!won || e.v < 5) f.push('level ' + n + ' not won: ' + e.line); });
      return f;
    },
  };
});

// ---- The editor: keys as a terminal sends them, a level typed as its rows are in the file, and the file it makes
const WAIT = n => '\u0104'.repeat(n), ESC = '\x1b', UP_ED = 84;   // (UP_ED: the editor loaded, its image saved for the next time, and its screen up: 2M cycles each)
const row = s => s.padEnd(28, '.');
const MINE = [...Array(11).fill('^'), '^.....$', '###H####', '...H', '...H', 'M..H.$..............G'].map(row);
const MINE_LOG = [105, 0, 98, 2, 40, 1, 78, 3, 59, 2, 119, 1, 216, 3, 120, 0];   // (its winning log: tools/check.js's, seed 77)
const level = (n, name) => 'level ' + n + ' ' + name + '\npace 13 5\n' + MINE.join('\n') + '\n\n';
const MY_HEAD = '; Gold Digger\'s levels, made with gdedit; golddigger FILE plays them\n\n';
const MY = 'games/lib/golddigger/mylevels.txt';
// The lettering on the screen, row y of 40
const lettering = (m, y) => Array.from({ length: 40 }, (_, x) => { const a = (y * 64 + x) * 2, c = m.vera.vram[a], p = m.vera.vram[a + 1] >> 4; return p > 3 && p < 6 && c > 31 && c < 96 ? String.fromCharCode(c) : ' '; }).join('').trim();
// The screen's rows taken whenever the typing at the keyboard comes to an \u0400 (snaps: a list of 30 rows each)
const snapper = t => m => { const type = m.smc.type, snaps = t.snaps = []; m.smc.type = c => c === '\u0400' ? snaps.push(Array.from({ length: 30 }, (_, y) => lettering(m, y))) : type(c); };
const SNAP = '\u0102\u0400\u0103', ESC_KEY = '\u0102\u036E' + '\u0100'.repeat(3) + '\u03EE\u0103';   // (the Esc key held a while)
const snapped = (t, want) => { const s = t.snaps || [], f = s.length === want.length ? [] : [want.length + ' looks at the screen wanted, ' + s.length + ' taken'];
  want.forEach((w, i) => { for (const [y, text] of Object.entries(w)) if (s[i] && !s[i][y].includes(text)) f.push('look ' + (i + 1) + ', row ' + y + ': ' + JSON.stringify(s[i][y]) + ', not ' + JSON.stringify(text)); });
  return f; };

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
const MARKS = [': mk ." MK " ; : .m \' dup 4 + @ u. 3 + c@ u. ;', 'mk .m m-tick .m m-end'];   // (where they are, printed for timeStep)
let prover = null;
const stats = a => { const s = a.slice().sort((x, y) => x - y); return { n: a.length, mean: Math.round(a.reduce((x, y) => x + y, 0) / (a.length || 1)), p99: s[Math.floor(0.99 * (s.length - 1))], max: s[s.length - 1] }; };

// ---- gdmusic, gdpause: the YM2151's key ons and offs, by channel, as they're written; and the keyboard
const sound = { on: new Map(), runs: [], last: [], gaps: [] };
function listen(m) {   // (runs: each shown replay's key ons, the music's (0-3) and the effects' (4-7), a state printed between)
  const w = m.ym.write; Object.assign(sound, { on: new Map(), runs: [], last: [] });
  m.ym.write = (v, t) => {
    if (m.ym.reg === 8) {
      const ch = v & 7, n = (m.out.match(/ X=\d/g) || []).length, run = sound.runs[n] = sound.runs[n] || [0, 0];
      if (v & 0x78) { run[ch >> 2]++; sound.on.set(ch, t); } else sound.on.delete(ch);
      sound.last.push([t, v]);
    }
    return w(v, t);
  };
}
const MAP = { P: 26, M: 52, D: 33, A: 31, N: 51, SPACE: 61, ENTER: 43, BACK: 15, RIGHT: 89, ESC: 110 };   // (keynum.js's numbers)
// (Each held 5 frames: the keyboard is looked at 20 times a second once it's been quiet 2 s, kdev's input.inc, and /dev/vid/keys
// tells the keys held then, so a tap shorter than 50 ms can go by unseen; \u03ac: the left shift let go, which changes nothing)
const press = (...k) => '\u0102' + k.map(n => String.fromCharCode(0x300 + MAP[n]) + '\u03ac' + String.fromCharCode(0x380 + MAP[n])).join('') + '\u0103';
const W = n => '\u0100'.repeat(n);   // (2 million cycles each: 34 frames; twice that on a 2.0A, the same time)
const SHOW = '1 safe ! s" /sd/0/gd1s.log" 1 77 gd-show .gd';

// ---- gdscores: a damaged table (two scores out of order, one in small letters, one with no number, one too big, a
// line of bytes, a score of 0), and what's read of it
const BAD_HI = '; notes\nabc 500 2 1\n\nXYZ 12340 8 3\nNO SCORE HERE\nBIG 99999999 1 1\n\u0001\u0002\u00ff\u00fe\u0003\u0004\u0005\u0006\nA;! 70 500 0\nZIP 0 1 1\nQQQ 655350 20 1';
const GDH = '/sd/0/games/lib/golddigger/';
const HS = [[': .hs hn @ . hn @ 0 ?do i hr dup 3 type space dup 6 + @ u. dup 3 + c@ . 4 + c@ . loop ;', ''],
  [': put-hs drop hini 3 move hput . ;', ''], [': at-home dup gd-home c! gd-home 1+ swap move ;', ''],
  ['hs-read .hs', '4 QQQ 65535 20 1 XYZ 1234 8 3 ABC 50 2 1 A-- 7 99 1 '],
  ['1 4 50 s" TIE" put-hs 2 9 2000 s" NEW" put-hs .hs', '3 1 6 QQQ 65535 20 1 NEW 2000 9 2 XYZ 1234 8 3 ABC 50 2 1 TIE 50 4 1 A-- 7 99 1 '],
  ['hs-write hbad ? 0 hn ! hs-read .hs', '0 6 QQQ 65535 20 1 NEW 2000 9 2 XYZ 1234 8 3 ABC 50 2 1 TIE 50 4 1 A-- 7 99 1 '],
  ['mv ' + GDH + 'levels.hi ' + GDH + 'levels.hn', null], ['hs-read hn ? hs-write hbad ?', '6 0 '],
  [': fill-hs 10 0 do 1 1 100 i + s" ZED" put-hs loop ;', ''], ['fill-hs hn ? 7 hplace .', '3 3 3 3 3 3 3 3 3 3 10 10 '],
  ['s" /rom/" at-home hs-write hbad ? hn ?', '-1 10 '], ['hs-read hn ?', '0 '],
  ['s" mine.txt" gd-levels char i hfile type', 'mine.hi'],
  ['s" /sd/0/my.box/caves" gd-levels char i hfile type', '/sd/0/my.box/caves.hi'], ['s" x.hi" gd-levels char i hfile type', 'x.hi.hi'],
  ['65530 score ! 10 points score @ u.', '65535 '],
  ['ls ' + GDH + 'levels.h*', GDH + 'levels.hi'], ['cat ' + GDH + 'levels.hi', '; Gold Digger: initials, score, level reached, level begun at\nQQQ 655350 20 1\nNEW 20000 9 2\nXYZ 12340 8 3\nABC 500 2 1\nTIE 500 4 1\nA-- 70 99 1\n']];

// ---- gdcard, gdimage: the one-word start, from the image and from the source, where there's no Vera X
const GOLD = '/sd/0/games/golddigger', GOLD2 = '/sd/0/games/gd2';
const START_LINE = fs.readFileSync(path.join(GD, 'golddigger'), 'latin1').split('\n').findIndex(l => l.trim() === 'gd-start') + 1;
const QUICK = '% ' + GOLD + '\nGold Digger: loading \nnot found\n';
const PARTS = (fs.readFileSync(path.join(GD, 'gd.fs'), 'latin1').match(/" gd-part/g) || []).length - 1;   // (gd.fs's, but the editor's: a dot each)
const SLOW = '% ' + GOLD + '\nGold Digger: loading ' + '.'.repeat(PARTS) + '\n' + GOLD + ':' + START_LINE + ': not found\n';

// A test of the rules in hylang (../hylang), runs of them beside the model's: prove.js's, mode how they're made (native.hl's), most the
// cycles 99 ticks of 100 may take
const hyRules = (name, runs, mode, most, what) => ({
  name, what, init: 't_rc', cycles: 1800e6, area: 'native',
  get machine() { this.said = []; this.player = hyprove.player(runs.flatMap(hyprove.runOf), mode, 60, s => this.said.push(s)); return this.player.opt; },
  start(m) { this.player.watch(m); },
  expect: ['\n%%END%%\n'],
  check() {
    const bad = this.player.faults(), last = /99th (\d+)/.exec(this.said[this.said.length - 1]);
    return [...(bad ? this.said.filter(s => !/the same/.test(s)) : []), ...(!bad && +last[1] > most ? [this.said[this.said.length - 1] + ': more than ' + most] : [])];
  },
});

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
      name: 'gdmodel', what: 'the PC\'s model of Gold Digger\'s rules (games/golddigger/tools/model.js, the level checker\'s) the same as the game: after every tick the actors, the tiles, the holes and the variables in the game\'s memory compared with the model\'s, over level 1\'s and level 3\'s steered logs, a made-up run of 500 ticks on every level, and the rules\' scenes',
      init: 't_rc', cycles: 600e6,
      get machine() {
        const runs = [...MODEL_RUNS, ...SCENE_RUNS], name = i => 'r' + i + '.log', n = MODEL_RUNS.length;
        prover = new prove.Prover(LEVELS, runs);
        return { sd: gdCard('gdmodel', Object.fromEntries(runs.map((r, i) => [name(i), r.log]))), profile: 0, profileStep: prover.step,
          input: typed([...LOAD, ...prove.lines(MODEL_RUNS, MODEL_RUNS.map((r, i) => name(i))), 's" rules.txt" gd-levels',
            ...SCENE_RUNS.map((r, i) => prove.play(r, name(n + i))), 'bye']) };
      },
      start(m) { prover.m = m; },
      expect: ['bye\n'],
      check() { return prover.end(); },
    },
    {
      name: 'gdtime', what: 'Gold Digger\'s rules\' tick timed on level 8 with six pursuers, 3000 ticks of a made-up run (gd-wander) with the miner safe (so all six stay near it): the game task\'s own cycles between the markers m-tick and m-end, each play tick; mean at most ' + BUDGET.mean + ', 99th percentile ' + BUDGET.p99 + ', worst ' + BUDGET.max + ' (the brief\'s budget: about 20,000 a tick, a 1.8D frame 59,659)',
      init: 't_rc', cycles: 500e6,
      get machine() {
        Object.assign(timing, { m: null, seen: 0, at: null, T: -1, own: 0, o0: 0, ticks: [] });
        return { sd: gdCard('gdtime'), profile: 0, profileStep: timeStep,
          ...loaded([...MARKS,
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
      name: 'gdstart', what: 'Gold Digger\'s level starts fair, the miner not safe: on each level, its opening (a key log) started ' + REACT + ' ticks (3/4 s) after GO takes the miner up its nearest ladder (level 8: on to the middle floor\'s gold) alive, lives unchanged; and a miner standing still isn\'t caught in the first ' + STILL + ' ticks (2 s)',
      init: 't_rc', cycles: 600e6,
      get machine() {
        const later = LEVELS.filter(L => L.n > STARTS.length).map(L => L.n), open = n => { const r = [], w = WINS[n].log; for (let i = 0, t = OPEN; t > 0; i += 2) { const k = Math.min(t, w[i]); r.push(k, w[i + 1]); t -= k; } return r; };
        return { sd: gdCard('gdstart', Object.fromEntries(later.map(n => ['gds' + n + '.log', open(n)]))), ...loaded([...START_LINES,
          ...later.flatMap(n => ['0 safe ! s" /sd/0/gds' + n + '.log" ' + n + ' ' + WINS[n].seed + ' gd-replay', still(n)]), 'bye']) };
      },
      expect: ['bye\n'],
      check(m, out) {
        const f = [], s = states(out);
        if (s.length !== 2 * LEVELS.length) return [2 * LEVELS.length + ' states wanted, ' + s.length + ' printed'];
        STARTS.forEach((g, i) => {
          const r = s[2 * i], w = s[2 * i + 1];
          if (r.l !== g.l || r.x !== 0 || r.v !== 5) f.push('level ' + g.l + '\'s start: the miner caught on the way out: ' + r.line);
          else if (r.m[0] !== g.at[0] || r.m[1] !== g.at[1]) f.push('level ' + g.l + '\'s start: the miner not at ' + g.at + ': ' + r.line);
          if (w.l !== g.l || w.x !== 0 || w.v !== 5) f.push('level ' + g.l + ': the miner standing still caught within ' + STILL + ' ticks: ' + w.line);
        });
        LEVELS.slice(STARTS.length).forEach((L, i) => {
          const [r, w] = s.slice(2 * (STARTS.length + i));
          if (r.l !== L.n || r.x !== 0 || r.v !== 5 || r.t !== OPEN) f.push('level ' + L.n + '\'s start: the miner caught on the way: ' + r.line);
          if (w.l !== L.n || w.x !== 0 || w.v !== 5) f.push('level ' + L.n + ': the miner standing still caught within ' + STILL + ' ticks: ' + w.line);
        });
        return f;
      },
    },
    ...WIN_TESTS,
    {
      name: 'gdedit', what: 'Gold Digger\'s level editor on a Vera X (/sd/0/games/gdedit, its file not there yet): a level typed in by its tiles\' letters, two put and undone, the miner moved and put back, the name and the pace set, what\'s missing said till it\'s there, tried and come back from, saved; mylevels.txt then just as it was typed, nothing else left beside it',
      init: 't_rc', cycles: 420e6,
      start(m) { snapper(this)(m); },
      get machine() {
        return { vera: true, smc: true, sd: gdCard('gdedit'), input: typed(['/sd/0/games/gdedit']) + WAIT(UP_ED) + SNAP +
          MINE.slice(0, 15).map(r => r.replace(/\.+$/, '') + '\r').join('') + WAIT(4) + SNAP + MINE[15].replace(/H/g, 'h').replace(/\.+$/, '') + '##uumu' + WAIT(4) +
          'nFirst Try\rp' + ESC + '[C' + ESC + '[B\r' + WAIT(6) + SNAP + 't' + WAIT(8) + SNAP + ESC + WAIT(8) + 's' + WAIT(8) + SNAP + ESC +
          typed(['cat /sd/0/' + MY, 'ls /sd/0/games/lib/golddigger']) + typed(['echo do^ne']) };
      },
      expect: ['mylevels.txt: 1 level\n', 'cat /sd/0/' + MY + '\n' + MY_HEAD + level(1, 'First Try'), '\ndone\n'],
      check(m, out) {
        const f = snapped(this, [{ 1: 'MYLEVELS.TXT', 2: 'LEVEL 01 (NEW)', 22: 'MY LEVEL', 24: 'NO MINER. NO GOLD. NO WAY OUT.' }, { 2: 'CHANGED', 23: 'GOLD 001', 24: 'NO MINER.' },
          { 22: 'FIRST TRY', 23: 'GOLD 002  GLOOMERS 01  PACE 13 05' }, { 23: 'SCORE 000000  LIVES 05  LEVEL 01' }, { 2: 'LEVEL 01 OF 01', 3: 'SAVED' }]);
        if (this.snaps && this.snaps[2] && this.snaps[2][24]) f.push('something still said to be missing: ' + this.snaps[2][24]);
        if (/mylevels\.txt\.new/.test(out)) f.push('mylevels.txt.new left on the card');
        return f;
      },
    },
    {
      name: 'gdmine', what: 'a level made with the editor (gdedit\'s file) read again by it (gdedit FILE LEVEL) and copied as a new level: both the same in the file; then played by the game\'s rules to its end, the miner not safe (its winning log: the next level begun), and the file given to the game by name (golddigger FILE LEVEL: its name on the title, that level to start at)',
      init: 't_rc', cycles: 900e6,
      start(m) { snapper(this)(m); },
      get machine() {
        return { vera: true, smc: true, sd: gdCard('gdmine', { [MY]: MY_HEAD + level(1, 'First Try'), 'mine.log': MINE_LOG }),
          input: typed(['/sd/0/games/gdedit mylevels.txt 1']) + WAIT(UP_ED) + 'c' + WAIT(3) + 's' + WAIT(8) + SNAP + ESC +
            typed(['cat /sd/0/' + MY, ...LOAD, 's" mylevels.txt" gd-levels 0 safe ! s" /sd/0/mine.log" 1 77 gd-replay', 'bye', '/sd/0/games/golddigger mylevels.txt 2']) +
            WAIT(84) + SNAP + ESC_KEY + WAIT(10) + 'echo do^ne\r' };   // (the prompt's there before the key's let go)
      },
      get expect() {
        const g = new model.Model(model.parse(MY_HEAD + level(1, 'First Try') + level(2, 'First Try')));
        g.newGame(1, 77); for (let i = 0; i < MINE_LOG.length; i += 2) g.run(MINE_LOG[i], MINE_LOG[i + 1]);
        return ['cat /sd/0/' + MY + '\n' + MY_HEAD + level(1, 'First Try') + level(2, 'First Try'), 'gd-replay\n' + g.line(), '\ndone\n'];
      },
      check(m, out) {
        const s = states(out), f = snapped(this, [{ 2: 'LEVEL 02 OF 02', 3: 'SAVED' }, { 18: 'MYLEVELS.TXT', 22: 'START AT LEVEL 02' }]);
        if (!s[0] || s[0].l !== 2 || s[0].v !== 6) f.push('the level made not won: ' + (s[0] || {}).line);
        return f;
      },
    },
    {
      name: 'gdrefuse', what: 'files Gold Digger\'s editor won\'t touch, said plainly: the game\'s own levels.txt, a level with 15 rows, one with 17, text that\'s no levels; a good one taken, and one whose save was cut short (FILE.new alone); and the game given a file with no levels in it, or that isn\'t there; on a board with no Vera X, the editor says it needs one',
      init: 't_rc', cycles: 500e6,
      get machine() {
        const rows = n => '..\n'.repeat(n);
        const mine = ': gd-editor ;\n' + LOAD[1] + '\n: mine ( c-addr u -- ) cr 2dup type [char] : emit cr gd-levels mine? . ;\n' +   // (a script: forth -l hasn't room for the editor)
          ['short', 'long', 'junk', 'good', 'none', 'cut'].map(n => 's" /sd/0/' + n + '.txt" mine\n').join('') + 'bye\n';
        return { sd: gdCard('gdrefuse', { 'mine.fs': mine, 'short.txt': 'level 1 A\n' + rows(16) + '\nlevel 2 B\n' + rows(15), 'long.txt': 'level 1 A\n' + rows(17), 'junk.txt': 'a list of things\n', 'good.txt': '; mine\nlevel 1 A\n' + rows(16), 'cut.txt.new': '; cut\nlevel 1 A\n' + rows(16) }),
          input: typed(['/sd/0/games/gdedit levels.txt', 'forth /sd/0/mine.fs',
            '/sd/0/games/golddigger /sd/0/junk.txt', '/sd/0/games/gdedit /sd/0/good.txt', 'cat /sd/0/junk.txt', 'cat /sd/0/cut.txt', 'echo do^ne']) };
      },
      expect: ['\nlevels.txt: the game\'s own levels; yours go in another file (mylevels.txt)\n', '\n/sd/0/short.txt: its level 2 hasn\'t 16 rows\n0 ', '\n/sd/0/long.txt: its level 1 hasn\'t 16 rows\n0 ',
        '\n/sd/0/junk.txt: not a file of levels\n0 ', '/sd/0/good.txt:\n-1 ', '/sd/0/none.txt:\n-1 ', '/sd/0/cut.txt:\n-1 ', 'cat /sd/0/cut.txt\n; cut\nlevel 1 A\n',
        '\n/sd/0/junk.txt: no levels to play in it\n', '\ngdedit: it needs the Vera X\'s screen\n', '\na list of things\n', '\ndone\n'],
    },
    {
      name: 'gdfull', what: 'Gold Digger\'s editor saving on a card with no room for it: NOT SAVED said, the work still on the screen and still changed, the file on the card as it was and nothing left beside it',
      init: 't_rc', cycles: 400e6,
      start(m) { snapper(this)(m); },
      get machine() {
        return { vera: true, smc: true, sd: gdCard('gdfull', { [MY]: MY_HEAD + level(1, 'First Try') }, 2048), input: typed(['/sd/0/games/gdedit']) + WAIT(UP_ED) +
          'a' + WAIT(2) + 'mg$' + WAIT(2) + 's' + WAIT(8) + SNAP + ESC + WAIT(2) + 'd' + typed(['cat /sd/0/' + MY, 'ls /sd/0/games/lib/golddigger', 'echo do^ne']) };
      },
      expect: ['cat /sd/0/' + MY + '\n' + MY_HEAD + level(1, 'First Try'), '\ndone\n'],
      check(m, out) {
        const f = snapped(this, [{ 2: 'CHANGED', 3: 'NOT SAVED: THE CARD\'S FULL OR READ-ONLY', 23: 'GOLD 001  GLOOMERS 01' }]);
        if (/mylevels\.txt\.new/.test(out)) f.push('mylevels.txt.new left on the card');
        return f;
      },
    },
    {
      name: 'gdmusic', what: 'Gold Digger\'s music and the rules: the first 871 ticks of level 1\'s log shown on a Vera X with the music on, then off: the same state (and the one gdshow reaches); key ons on the YM2151\'s channels 0-3 with it on, none with it off, the effects\' (4-7) the same both times; every channel off at the end, a THROW in the middle of the title\'s tune too',
      init: 't_rc', cycles: 600e6,
      get machine() { return { vera: true, sd: gdCard('gdmusic'), input: typed([...LOAD, SHOW, 'false music-on ! ' + SHOW,
        ': boom gd-open true music-on ! 1 mus-play 90 0 do wait1 loop -99 throw ;', '\' boom catch gd-end .', 'bye']) }; },
      start(m) { listen(m); },
      expect: [SHOW + '\nT=871 L=1 ', 'gd-end .\n-99 ', 'bye\n'],
      check(m, out) {
        const f = [], s = states(out), [a, b, c] = sound.runs;
        if (s.length !== 2) return ['2 states wanted, ' + s.length + ' printed'];
        if (s[0].line !== s[1].line) f.push('with the music on, the replay came out otherwise: ' + s[0].line + ', not ' + s[1].line);
        if (!a || a[0] < 30) f.push('the music on: only ' + (a || [0])[0] + ' notes');
        if (!b || b[0] !== 0) f.push('the music off: ' + (b || ['?'])[0] + ' notes of it');
        if (!c || !c[0]) f.push('the title\'s tune before the THROW: no notes');
        if (a && b && (a[1] !== b[1] || !a[1])) f.push('the effects\' notes: ' + a[1] + ' with the music, ' + b[1] + ' without');
        if (sound.on.size) f.push('channels still on at the end: ' + [...sound.on.keys()].join(' '));
        return f;
      },
    },
    {
      name: 'gdpause', what: 'Gold Digger played at the Vera X\'s keyboard (level 1, recorded): right, then P: nothing sounded and no tick run for some 4 s, none owed when P is pressed again; M: no music after; Esc; the recording replayed with no screen to the same state; then a score among the ten best: its initials typed (one taken back), the table written and shown',
      init: 't_rc', cycles: 500e6,
      // (A Return after the game's last key: the prompt the next line waits for may have come as the key was still held)
      get machine() { return { vera: true, smc: true, sd: gdCard('gdpause'), input: W(12) + '\r' + typed([...LOAD,
        ': play1 gd-open 1 new-game 77 seed ! 0 rpos ! true recording ! playing false recording ! gd-end .gd ;',
        ': again rpos @ rlen ! 0 rpos ! 0 rleft ! 1 new-game 77 seed ! begin log-act dup 0< 0= while tick1 repeat drop .gd ;',
        ': enter1 gd-open hs-read 0 safe ! 1 begun ! 777 score ! hs-enter gd-end ;',
        '1 safe ! play1']) + W(6) + press('RIGHT', 'P') + W(9) + press('P') + W(2) + press('M') + W(2) + press('ESC') + W(1) + '\r' +
        typed(['music-on ? again', 'enter1']) + W(12) + press('D', 'N', 'BACK', 'A', 'N', 'ENTER') + W(2) + press('SPACE') + W(1) + '\r' +
        typed(['hn ? hs 3 type hbad ?', 'cat ' + GDH + 'levels.hi', 'bye']) }; },
      start(m) { listen(m); },
      expect: ['music-on ? again\n0 T=', 'hn ? hs 3 type hbad ?\n1 DAN0 ', 'begun at\nDAN 7770 1 1\n', 'bye\n'],
      check(m, out) {
        const f = [], s = states(out), k = sound.last;
        if (s.length !== 2) return ['2 states wanted, ' + s.length + ' printed'];
        if (s[0].line !== s[1].line) f.push('the recording replayed came out otherwise: ' + s[1].line + ', not ' + s[0].line);
        // The pause: the longest time with nothing keyed on or off; the ticks, no more than the frames before and after it
        // (from the first note, a tick or two after the level's start, to Esc's eight channels keyed off)
        const first = k.findIndex(([, v]) => v & 0x78), F = 59659 * clockOf(m);
        let gap = 0, at = 0;
        for (let i = first + 1; i < k.length; i++) if (k[i][0] - k[i - 1][0] > gap) { gap = k[i][0] - k[i - 1][0]; at = i; }
        const end = k.findIndex((_, i) => i > at && i + 8 <= k.length && k.slice(i, i + 8).every(([, v]) => v < 8));
        const frames = end < 0 ? 0 : Math.round((k[end][0] - k[first][0] - gap) / F);
        if (s[0].t > frames + 20 || s[0].t < 120) f.push(s[0].t + ' ticks in ' + frames + ' frames outside the pause');
        gap /= clockOf(m);
        if (gap < 14e6) f.push('no silence of 4 s in the pause: the longest ' + gap + ' cycles');
        if (sound.on.size) f.push('channels still on at the end: ' + [...sound.on.keys()].join(' '));
        return f;
      },
    },
    {
      name: 'gdscores', what: 'Gold Digger\'s ten best with no screen: a damaged, hand-edited levels.hi read (what can\'t be read passed over, the rest in order), scores put in (a tie after the one before it), the file written and read back, read from levels.hn when a power cut left only that, ten and no more; a folder that can\'t be written (the table kept, hbad set); another levels\' file\'s own table; the score stopping at its most',
      init: 't_rc', cycles: 300e6,
      get machine() { return { sd: gdCard('gdscores', { 'games/lib/golddigger/levels.hi': Buffer.from(BAD_HI, 'latin1') }), input: typed([...LOAD, ...HS.map(h => h[0]), 'bye']) }; },
      expect: [...HS.filter(h => h[1]).map(h => h[0] + '\n' + h[1]), 'bye\n'],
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
    hyRules('gdnative', ['scenes', 'm8:45:300'], 'fast', 12500, 'Gold Digger\'s rules in hylang\'s native functions (hylang/rules.hl ...), compiled on the Hydra: the small scenes and 300 ticks of made-up keys on level 8, the whole state the model\'s after each tick, and a tick\'s cycles'),
    hyRules('gdchecked', ['m6:50:400', 'm13:57:300'], 'check:rules', 33000, 'the same with rules.hl compiled the checking way, every index, byte and number looked at: levels 6 and 13, with no mistake, the model\'s'),
    hyRules('gdcheckedstart', ['m6:50:400', 'm13:57:300'], 'check:start', 60000, 'the same with search.hl, start.hl and levels.hl checked'),
    hyRules('gdcheckedlevel', ['m6:50:400', 'm13:57:300'], 'check:level', 33000, 'the same with level.hl and files.hl checked'),
  ],
  states, gdCard, lettering, timing, timeStep, stats, BUDGET, MARKS, STARTS, LOAD, typed, wins,
};
