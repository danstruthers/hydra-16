#!/usr/bin/env node
// ****************************************************************************
// prove.js - the rules in hylang (rules.hl, search.hl, start.hl, level.hl, files.hl, levels.hl) proved against the PC's model of them (../tools/model.js,
// itself proved the same as the HyForth game: ../tools/prove.js), tick by tick in the emulator, and timed:
//   node games/golddigger/hylang/prove.js [--board 1.8D|2.0A] [--from N] [--native|--check] [RUN...]       (built first: hydra-os/build.js)
// The rules run as ordinary hylang ((native-mode :plain)); --native: compiled, as the game has them (/lib/hylang/native.hl); --check:
// compiled the checking way, every index, byte and number looked at as they run, its mistake said.  That code's twice as big, and all of it is more than
// the 8 banks there can be: so the runs are played three times, a third of the files checked each time (PARTS).
// RUN: log1, log3    the HyForth game's recorded runs (../tests/golddigger.js), log7 its made-up one on level 7
//      winL          the winning run of level L (../tests/wins.txt: the miner not safe), its gloomers trapped and dug in
//      scenes        the HyForth game's tests of the rules one by one, on levels made for them (../tests/rules.txt)
//      wL[:TICKS]    level L with the miner wandering and never caught: the run ../tools/timing.js times (3000 ticks)
//      mL:S:T[:safe] T ticks of ../tests/mklog.js's made-up keys from seed S, on level L
//      levels[:T]    ... 400 (or T) of them on each level of levels.txt
// With none: log1 log3 log7 m8:45:2000:safe win8 scenes (between them, all that can happen in the mine).  After each tick the emulator stops and the whole state (the actors, the tiles, the holes, the
// game's variables) is read out of hylang's buffers and compared with the model's.  For each run: whether they were the
// same, and the cycles of a tick, hylang's task's alone: the mean, the 99th of 100 and the three worst (--from N: of the ticks from
// the Nth, when the functions have been compiled).  Its status: 1 if anything differed.
'use strict';
const fs = require('fs'), path = require('path'), os = require('os');
const { execFileSync } = require('child_process');
const GAME = path.join(__dirname, '..'), TREE = path.join(GAME, '..', '..'), OS = path.join(TREE, 'hydra-os');
const M = require('../tools/model.js');
const { makeLog } = require('../tests/mklog.js');
const { boot } = require(path.join(OS, 'sim', 'run.js'));
const hydrafs = require(path.join(TREE, 'base', 'tools', 'hydrafs.js'));
const FILES = ['rules.hl', 'search.hl', 'start.hl', 'level.hl', 'files.hl', 'levels.hl'];

// ---- The runs: { name, level, seed, safe, log: [count, action, ...], levels (their file, levels.txt if none), on (the game
// before it goes on, only safe changed) }; a name's: one run, or the scenes'
const tests = fs.readFileSync(path.join(GAME, 'tests', 'golddigger.js'), 'latin1');
const recorded = name => { const i = tests.indexOf('const ' + name + ' = ['); return Function('return ' + tests.slice(tests.indexOf('[', i), tests.indexOf('];', i) + 1))(); };
function wander(ticks) {                                   // (../tools/timing.js's keys: another every 40 ticks)
  const log = [];
  for (let t = 0, w = 5; t < ticks; t += 40) { w = (Math.imul(w, 31421) + 6927) & 0xFFFF; log.push(40, (w >> 8) % 6 + 1); }
  return log;
}
function scenes() {                                        // (Each a line for HyForth: LEVEL new-game, N ACTION gd-ticks, N safe !, N seed !)
  const runs = [], n = [];
  let safe = 0, at = null;
  const begin = (level, on) => runs.push(at = { name: 'scene ' + level, level, seed: 77, safe, log: [], levels: 'rules.txt', on });
  for (const w of recorded('SCENES').flatMap(s => s[0].split(' '))) {
    if (/^\d+$/.test(w)) n.push(+w);
    else if (w === 'new-game') { begin(n.pop(), false); n.length = 0; }
    else if (w === 'safe') { safe = n.pop(); if (at) begin(at.level, true); }
    else if (w === 'seed') at.seed = n.pop();
    else if (w === 'gd-ticks') { const act = n.pop(); for (let t = n.pop(); t > 0; t -= 255) at.log.push(Math.min(t, 255), act); }
  }
  return runs.filter(r => r.log.length);
}
function runOf(name) {
  if (name === 'scenes') return scenes();
  if (name === 'log1' || name === 'log3') return { name, level: +name[3], seed: 77, safe: 1, log: recorded(name.toUpperCase()) };
  const all = /^levels(?::(\d+))?$/.exec(name);
  if (all) return M.parse(fs.readFileSync(path.join(GAME, 'levels.txt'), 'latin1')).map((_, i) => runOf(`m${i + 1}:${45 + i}:${all[1] || 400}`));
  if (name === 'log7') return { name, level: 7, seed: 77, safe: 0, log: [...makeLog(7, 2000)] };
  let m = /^win(\d+)$/.exec(name);
  if (m) {
    const line = fs.readFileSync(path.join(GAME, 'tests', 'wins.txt'), 'latin1').split(/\r?\n/).find(l => l.startsWith(m[1] + ' ')).split(' ');
    return { name, level: +m[1], seed: +line[1], safe: 0, log: line.slice(3).map(Number) };
  }
  m = /^w(\d+)(?::(\d+))?$/.exec(name);
  if (m) return { name, level: +m[1], seed: 0, safe: 1, log: wander(+(m[2] || 3000)) };
  m = /^m(\d+):(\d+):(\d+)(:safe)?$/.exec(name);
  if (m) return { name, level: +m[1], seed: 1000 + +m[2], safe: m[4] ? 1 : 0, log: [...makeLog(+m[2], +m[3])] };
  throw new Error(name + ': no such run');
}

// ---- hylang's own addresses (its module linked again with its symbols), and its heap read from outside
function labels() {
  const objs = path.join(OS, 'obj', 'modules', 'hylang'), tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'gdhl'));
  try {
    execFileSync(require(path.join(TREE, 'base', 'build.js')).tool('ld65'), ['-C', path.join(OS, 'modules', 'hylang', 'hylang.cfg'), '-o', path.join(tmp, 'm.bin'),
      '--dbgfile', path.join(tmp, 'm.dbg'), ...fs.readdirSync(objs).filter(f => f.endsWith('.o')).map(f => path.join(objs, f))], { stdio: 'pipe' });
    const at = new Map();
    for (const [, name, value] of fs.readFileSync(path.join(tmp, 'm.dbg'), 'latin1').matchAll(/^sym\tid=\d+,name="([^"@]+)",.*val=0x([0-9A-F]+)/gm)) at.set(name, parseInt(value, 16));
    return at;
  } finally { fs.rmSync(tmp, { recursive: true, force: true }); }
}
// The values of the globals in names that are buffers: { name: its bytes }, where they are now
function buffers(m, task, at, names) {
  const PK_SYMBOL = 13, ram = m.taskRam[task], word = (b, o) => b[o] | b[o + 1] << 8, a = n => at.get(n);
  const bank = (n, addr) => m.taskBankMem(task, n).subarray(addr - 0x8000);
  const cell = r => bank(ram[a('bank_of') + (r >> 8)], (ram[a('ptr_hi') + (r >> 8)] << 8) + ((r & 255) << 1));
  const blob = b => bank(ram[a('blob_bank') + (b >> 12)], 0x8000 + ((b & 0xFFF) << 1));       // (Its size at 2, its bytes from 4)
  const got = {};
  for (let h = 0; h < 256; h++) {
    for (let r = ram[a('sym_lo') + h] | ram[a('sym_hi') + h] << 8, n = 0; r >= 0x800 && n < 999; n++) {
      const c = cell(r), b = blob(word(c, 0)), name = Buffer.from(b.subarray(4, 4 + word(b, 2))).toString('latin1');
      if (ram[a('pk') + (r >> 8)] === PK_SYMBOL && names.includes(name)) { const v = cell(word(c, 2)); got[name] = blob(word(v, 2)).subarray(4, 4 + word(v, 0)); }
      r = word(c, 4);
    }
  }
  for (const n of names) if (!got[n]) throw new Error(n + ': not found in the heap');
  return got;
}

// ---- The state compared: what differs, a line each.  The two keep some of it differently (rules.hl's comments say how)
const NAMES = ['state', 'way', 'togo', 'dx', 'dy', 'col', 'row', 'face', 'anim', 'gold', 'answer', 'dirty', 'sum', 'pace', 'now', 'wake', 'kind', 'here', 'live',
  'hole-stage', 'hole-col', 'hole-row', 'hole-due', 'mode', 'timer', 'score', 'lives', 'level', 'gold-left', 'seed', 'digs'];
const RESCHED = 25;                                        // (The model's variable: its next steps are about to be worked out again)
// clock: the model's time as play last went on: ours stops when it isn't play (a level's start clears all that's timed)
function differences(B, model, clock) {
  const A = model.A, V = model.V, bad = [], now = B.now[0];
  const same = (what, ours, its) => { if (ours !== its) bad.push(what + ' ' + ours + ', the model ' + its); };
  const until = tick => (tick - now + 480) % 240;          // The ticks from now to a tick of the 240
  for (let i = 0; i < 7; i++) {
    const r = i * M.REC, st = A[r + M.ST], go = B.togo[i], w = B.way[i];
    same('state ' + i, B.state[i], st);
    if (st >= 5) { if (st === 5) same('wake ' + i, until(B.wake[i]), ((A[r + M.WAKE] + 1 - clock) % 240 + 240) % 240); continue; }
    same('x ' + i, 16 * B.col[i] - 24 + B.dx[i] + (w === 1 ? go : w === 2 ? -go : 0), A[r + M.PX]);
    same('y ' + i, 16 * B.row[i] - 24 + B.dy[i] + (w === 3 ? go : w > 3 ? -go : 0), A[r + M.PY]);
    same('face ' + i, B.face[i], A[r + M.FACE]);
    same('anim ' + i, B.anim[i] - (w > 0 && w < 5 ? go : 0) & 255, A[r + M.ANIM] & 255);
    if (!i) continue;
    same('gold ' + i, B.gold[i], A[r + M.GOLD] < 0 ? 100 - A[r + M.GOLD] : A[r + M.GOLD]);
    same('answer ' + i, B.answer[i], A[r + M.ANS]);
    same('dirty ' + i, B.dirty[i], A[r + M.DIRTY] ? 1 : 0);
    if (st === 3) same('wake ' + i, until(B.wake[i]), ((A[r + M.WAKE] + 1 - clock) % 240 + 240) % 240);
    else if (V[M.MODE] === 0 && !V[RESCHED]) {             // The ticks to its next step
      const p = B.pace[1], sum = B.sum[i] + p * (now & 15) & 15;
      let k = 1;
      while (sum + k * p < 16) k++;
      same('next step ' + i, k, M.i16(model.due[i] - clock));
    }
  }
  for (let x = 0; x < 28; x++) for (let y = 0; y < 16; y++) {
    const t = model.lv[(x + 1) * 32 + y], o = (y + 1) * 32 + x + 1;
    same('tile ' + x + ',' + y, B.kind[o] + '/' + (B.live[o] & 8) + '/' + B.here[o], (t >> 4) + '/' + (t & 8) + '/' + (t & 7));
  }
  for (let i = 0; i < 16; i++) {
    const s = B['hole-stage'][i];
    same('hole ' + i, s ? B['hole-col'][i] * 32 + B['hole-row'][i] - 1 : 0, model.holeO[i]);
    if (s && model.holeO[i]) {
      same('hole stage ' + i, Math.max(0, s - 2), model.holeS[i]);
      same('hole time ' + i, (until(B['hole-due'][i]) || 240) + (s === 1 ? 210 : 0), model.holeT[i] - clock);
    }
  }
  same('mode', B.mode[0], V[M.MODE]);
  if (V[M.MODE] && V[M.MODE] !== 3 && V[M.MODE] !== 4) same('timer', B.timer[0], V[M.MTIMER]);
  same('score', B.score[0] | B.score[1] << 8, V[M.SCORE]);
  same('lives', B.lives[0], V[M.LIVES]);
  same('level', B.level[0], V[M.LEVEL]);
  same('gold left', B['gold-left'][0], V[M.GOLDLEFT]);
  same('seed', B.seed[0] | B.seed[1] << 8, V[M.SEED] & 0xFFFF);
  same('the miner\'s pace', B.sum[0] + B.pace[0] * (now & 15) & 15, V[M.MACC]);
  if (A[M.ST] === 2) same('digs', B.digs[0], V[M.DIGT]);
  return bad;
}

// ---- The program: the rules loaded, each run's log played, a byte at $7FFF (MARK) telling the emulator where it is: 1 a tick
// begins, 2 it's done, 3 a run begins, 4 it's done; $A5 (with $5A and $C3 before it) that it's our program at all
const MARK = 0x7FFF;
// (settle 0: the miner's steps to go, worked out while it couldn't be caught, are worked out again)
const program = (runs, mode) => `(use "native") (native-mode :${mode})
(native-load {${[...FILES, 'settle.hl'].map(f => '"' + f + '"').join(' ')}})
(fun {replay name} {do
  =(acts (buffer 2000)) =(s (open name)) =(n (read-buffer s acts)) =(k 0) =(c 0) =(a 0)
  (close s)
  (poke ${MARK} 3)
  (while (< k n) (do
    (set! c (acts k)) (set! a (acts (+ k 1))) (set! k (+ k 2))
    (while (> c 0) (do (poke ${MARK} 1) (tick a) (poke ${MARK} 2) (set! c (- c 1))))))
  (poke ${MARK} 4)})
(poke ${MARK - 1} 90) (poke ${MARK - 2} 195) (poke ${MARK} 165)
(def {levels.txt rules.txt} (sys-open "levels.txt" 0) (sys-open "rules.txt" 0))
${runs.map((r, i) => `(buffer-put safe 0 ${r.safe})
${r.on ? '(settle 0)' : `(count-levels ${r.levels || 'levels.txt'})\n(new-game ${r.level} ${r.seed & 255} ${r.seed >> 8})`}
(replay "run${i}")`).join('\n')}
(print "played")
`;
function card(files) {
  const file = path.join(os.tmpdir(), 'gdhl-' + process.pid + '.img');
  hydrafs.setNow(WHEN); hydrafs.mkfs(file, 8, 'GDHL', undefined, true);
  const v = new hydrafs.Volume(file);
  for (const [name, data] of Object.entries(files)) v.put(name, Buffer.from(data));
  v.close();
  const base = fs.readFileSync(file), written = new Map();
  fs.rmSync(file, { force: true });
  return { dev: 0, blocks: 16384, read: n => written.get(n) || Buffer.concat([base.subarray(n * 512, n * 512 + 512)], 512), write: (n, b) => written.set(n, Buffer.from(b)) };
}

// The files compiled with the functions of some of them checked: rules.nat, as hylang would have saved it, so it's taken for their code.  It's made
// here by the PC's own compiler (hydra-os/tests/ref/native.js, which makes the Hydra's very bytes), the one that can check only some.  A bank
// that's too full is ended sooner, before the function that said so
const PARTS = { rules: ['rules.hl'], start: ['search.hl', 'start.hl'], level: ['level.hl', 'files.hl', 'levels.hl'] };
const WHEN = 0x1000;                                       // (The card's files' time)
function checked(files, part) {
  const ref = require(path.join(OS, 'tests', 'ref', 'native.js')), { id } = require(path.join(OS, 'tests', 'ref', 'nativeimage.js'));
  class Some extends ref.Unit {
    compile(f) { this.check = part.includes(f.at.file); return super.compile(f); }
  }
  const before = (text, name) => text.replace(new RegExp('\\(native(-buffer)? \\{' + name + '[ }]'), m => '(native-bank) ' + m);
  files = files.map(f => f.name === 'levels.hl' ? { name: f.name, text: f.text.replace(/^\(native-bank\)/m, ' '.repeat(13)) } : f);   // (In files.hl's, without the screen's: room enough)
  for (const ends = []; ;) {
    const unit = new Some({ check: true });
    try { unit.add(files.map(f => ({ name: f.name, text: ends.reduce(before, f.text) }))); }
    catch (e) {
      const full = /(\S+): bank \d+ is full/.exec(e.message) || /no room for (\S+):/.exec(e.message);
      if (!full || ends.includes(full[1])) throw e;
      ends.push(full[1]);
      continue;
    }
    unit.check = true;
    return ref.file(unit, files.map(f => ({ name: f.name, length: f.text.length, time: WHEN })), id());
  }
}

// Runs to play, mode 'plain', 'fast' or 'check:' and one of PARTS (native.hl's).  OUT: { opt: the emulator's options for it (its card, what's typed, its watch);
// watch(m): its machine; ended(m); faults(m): how many runs differed, or weren't played }.  say(line) is given each run's report
function player(runs, mode, from = 0, say = console.log) {
  const files = { 'levels.txt': fs.readFileSync(path.join(GAME, 'levels.txt')), 'rules.txt': fs.readFileSync(path.join(GAME, 'tests', 'rules.txt')) };
  const at = labels();
  for (const f of FILES) files[f] = fs.readFileSync(path.join(__dirname, f));
  files['settle.hl'] = '(native-export {settle})\n';       // (What the program above calls, and the game doesn't)
  const [way, part] = mode.split(':');
  if (part) files['rules.nat'] = checked([...FILES, 'settle.hl'].map(name => ({ name, text: files[name].toString('latin1') })), PARTS[part]);
  files['a.hl'] = program(runs, way);
  runs.forEach((r, i) => { files['run' + i] = Buffer.from(r.log); });
  let m = null, prog = -1, own = 0, last = 0, t0 = 0, n = -1, model = null, acts = null, times = null, fault = '', faults = 0, clock = 0;
  const mark = (k, task) => {
    if (k === 1) t0 = own;
    else if (k === 2) {
      times.push(own - t0);
      const play = model.V[M.MODE] === 0;
      model.tick(acts[times.length - 1]);
      if (play) clock = model.V[M.NOW];
      if (!fault) fault = differences(buffers(m, task, at, NAMES), model, clock).slice(0, 8).map(d => 'tick ' + times.length + ': ' + d).join('\n  ');
    } else if (k === 3) {
      const r = runs[++n];
      if (!r.on) { model = new M.Model(M.parse(files[r.levels || 'levels.txt'].toString('latin1'))); clock = 0; }
      model.V[M.SAFE] = r.safe;
      if (!r.on) model.newGame(r.level, r.seed);
      acts = []; times = []; fault = '';
      for (let i = 0; i < r.log.length; i += 2) for (let j = 0; j < r.log[i]; j++) acts.push(r.log[i + 1]);
    } else if (k === 4) {
      const t = times.slice(from < times.length ? from : 0).sort((a, b) => a - b);
      say(runs[n].name.padEnd(16) + times.length + ' ticks ' + (fault ? 'DIFFER' : 'the same') + '; cycles a tick: mean ' + Math.round(t.reduce((a, b) => a + b, 0) / t.length) +
        ', 99th ' + t[Math.floor(t.length * 0.99)] + ', worst ' + t.slice(-3).reverse().join(' ') + '; ' + model.line() + (fault ? '\n  ' + fault : ''));
      if (fault) faults++;
    }
  };
  const step = (task, page, pc, cyc) => {
    if (!m || prog >= 0 && task !== prog) return;
    const ram = m.taskRam[task], k = ram[MARK];
    own += cyc;
    if (k === last) return;
    if (prog < 0) { if (k !== 165 || ram[MARK - 1] !== 90 || ram[MARK - 2] !== 195) return; prog = task; }
    last = k;
    mark(k, task);
  };
  const out = () => m.out.replace(/\r/g, '');
  return {
    opt: { sd: [card(files)], profile: 0, profileStep: step, input: ['cd /sd/0', 'hylang a.hl', "echo %%E''ND%%"].map(l => '\u0101' + l + '\r').join('') },
    watch: its => { m = its; },
    ended: () => /^%%END%%/m.test(out()),
    faults() {
      if (n + 1 === runs.length && /^played/m.test(out())) return faults;
      say(out().slice(-800));
      return faults + 1;
    },
  };
}
function prove(runs, board, from, mode) {
  const p = player(runs, mode, from), m = boot(Object.assign({ seed: 1, log() {}, pcWatches: [] }, p.opt, board ? { board } : {}));
  p.watch(m);
  while (!p.ended()) m.run(m.cpu.cyc + 2e6);
  return p.faults();
}

if (require.main === module) {
  const args = process.argv.slice(2), take = k => { const i = args.indexOf(k); return i < 0 ? undefined : args.splice(i, 2)[1]; };
  const board = take('--board'), from = +(take('--from') || 0), has = k => { const i = args.indexOf(k); return i >= 0 && !!args.splice(i, 1); };
  const modes = has('--native') ? ['fast'] : has('--check') ? Object.keys(PARTS).map(p => 'check:' + p) : ['plain'];
  const runs = (args.length ? args : ['log1', 'log3', 'log7', 'm8:45:2000:safe', 'win8', 'scenes']).flatMap(runOf);
  for (const mode of modes) {
    if (modes.length > 1) console.log(mode);
    if (prove(runs, board, from, mode)) process.exitCode = 1;
  }
}
module.exports = { prove, player, runOf, differences, NAMES };
