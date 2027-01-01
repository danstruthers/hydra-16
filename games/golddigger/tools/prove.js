// ****************************************************************************
// prove.js - the PC's model of the rules (model.js) proved against the game in the emulator, tick by tick: the gdmodel
// test's work (tests/golddigger.js), and by hand with more runs:
//   node games/golddigger/tools/prove.js [RUNS] [TICKS] [FILE]     RUNS made-up runs of TICKS ticks on every level
// The game runs with no screen; after each tick the emulator stops at a word of ours (tc) and the whole state (the
// actors' records, the live tiles, the holes, the variables) is read from the game's memory and compared with the
// model's after the same tick.  The first difference is printed with its tick.
'use strict';
const fs = require('fs');
const path = require('path');
const M = require('./model.js');

// The Forth the runs need (a line is at most 127 characters): tc the marker, t1 a tick with it, rp a log played with it, run a game
// from a level's start, more the same game on, .at where the state is
const WORDS = [': tc 0 drop ;', ': t1 ( act -- ) tick1 tc ;',
  ': rp ( -- ) begin log-act dup 0< 0= while t1 repeat drop ;',
  ': run ( c-addr u level seed safe -- ) safe ! 2>r log-load count-levels 2r> swap new-game seed ! rp .gd ;',
  ': more ( c-addr u safe -- ) safe ! log-load rp .gd ;',
  ': .m \' dup 4 + @ u. 3 + c@ u. ;',
  ': .at1 .m actors u. lv u. hole-o u. hole-t u. hole-s u. seed u. now u. score u. lives u. level u. ;',
  ': .at2 gold-left u. mode u. mtimer u. npur u. macc u. dig-o u. dig-t u. rx u. ry u. rf u. mo u. due u. ;',
  ': .at ." AT " .at1 .at2 [char] . emit ;'];
const NAMES = ['actors', 'lv', 'holeO', 'holeT', 'holeS', 'seed', 'now', 'score', 'lives', 'level', 'goldleft', 'mode', 'mtimer', 'npur', 'macc', 'digo', 'digt', 'rx', 'ry', 'rf', 'mo', 'due'];
const VARS = [['seed', M.SEED], ['now', M.NOW], ['score', M.SCORE], ['lives', M.LIVES], ['level', M.LEVEL], ['goldleft', M.GOLDLEFT], ['mode', M.MODE],
  ['mtimer', M.MTIMER], ['npur', M.NPUR], ['macc', M.MACC], ['digo', M.DIGO], ['rx', M.RX], ['ry', M.RY], ['rf', M.RF], ['mo', M.MO]];

// The runs compared, in the order the game plays them: each { level, seed, safe, log: [count, action, ...], levels (the
// model's, if of another file), on (the game before it goes on: only safe changed) }.
// step is the emulator's profileStep; faults what differed.
class Prover {
  constructor(levels, runs) {
    this.runs = runs; this.levels = levels; this.at = null; this.seen = 0; this.m = null;
    this.faults = []; this.ticks = 0; this.ri = -1; this.q = null; this.model = null; this.step = this.step.bind(this);
  }
  actions(log) { const a = []; for (let i = 0; i < log.length; i += 2) for (let k = 0; k < log[i]; k++) a.push(log[i + 1]); return a; }
  next() {
    const r = this.runs[++this.ri];
    if (!r) { this.q = null; return; }
    if (!r.on) { this.model = new M.Model(r.levels || this.levels); this.model.V[M.SAFE] = r.safe ? 1 : 0; this.model.newGame(r.level, r.seed); } else this.model.V[M.SAFE] = r.safe ? 1 : 0;
    this.q = this.actions(r.log); this.qi = 0; this.bad = false;
  }
  step(task, page, pc) {
    const m = this.m;
    if (!m) return;
    if (!this.at) {
      if (m.out.length === this.seen) return;
      this.seen = m.out.length;
      const k = m.out.match(/AT ([\d ]+) \./);
      if (k) { const n = k[1].trim().split(/\s+/).map(Number); this.at = { pc: n[0], bank: n[1] }; NAMES.forEach((w, i) => { this.at[w] = n[i + 2]; }); this.next(); }
      return;
    }
    if (pc !== this.at.pc || m.taskRam[task][0] !== this.at.bank) return;
    while (this.q && this.qi === this.q.length) this.next();
    if (!this.q) { this.faults.push('more ticks played than the runs have'); this.at.pc = -1; return; }
    this.model.tick(this.q[this.qi++]); this.ticks++;
    if (!this.bad) this.compare(m.taskRam[task]);
  }
  compare(ram) {
    const md = this.model, at = this.at, d = [], w = a => M.i16(ram[a] | ram[a + 1] << 8);
    for (const [n, i] of VARS) if (w(at[n]) !== md.V[i]) d.push(n + ' ' + w(at[n]) + ', the model ' + md.V[i]);
    for (let i = 0; i < 7; i++) for (let j = 0; j < M.REC; j++) {
      const g = w(at.actors + i * 24 + 2 * j), v = md.A[i * M.REC + j];
      if (g !== v) d.push('actor ' + i + '\'s cell ' + j + ' ' + g + ', the model ' + v);
    }
    for (let o = 0; o < 960; o++) if (ram[at.lv + o] !== md.lv[o]) d.push('tile ' + ((o >> 5) - 1) + ',' + (o & 31) + ' ' + ram[at.lv + o] + ', the model ' + md.lv[o]);
    for (let i = 0; i < 16; i++) {
      if (w(at.holeO + 2 * i) !== md.holeO[i]) d.push('hole ' + i + ' at ' + w(at.holeO + 2 * i) + ', the model ' + md.holeO[i]);
      else if (md.holeO[i] && (w(at.holeT + 2 * i) !== md.holeT[i] || w(at.holeS + 2 * i) !== md.holeS[i])) d.push('hole ' + i + '\'s time or stage');
    }
    if (md.V[M.DIGO] && w(at.digt) !== md.V[M.DIGT]) d.push('dig-t');
    if (!d.length) return;
    this.bad = true;
    const r = this.runs[this.ri];
    this.faults.push('run ' + this.ri + ' (level ' + r.level + ', seed ' + r.seed + (r.safe ? ', safe' : '') + ') at tick ' + md.V[M.NOW] + ': ' + d.slice(0, 6).join('; ') + (d.length > 6 ? ' and ' + (d.length - 6) + ' more' : ''));
  }
  // What's wrong at the end: the differences, and runs not played
  end() {
    const f = this.faults.slice(), want = this.runs.reduce((n, r) => n + this.actions(r.log).length, 0);
    if (!this.at) f.push('the addresses not printed');
    else if (this.ticks !== want) f.push(this.ticks + ' ticks compared, not ' + want);
    return f;
  }
}

// The lines typed for the runs whose logs are on the card (names[i] the i'th's file)
const play = (r, name) => 's" /sd/0/' + name + '" ' + (r.on ? '' : r.level + ' ' + r.seed + ' ') + (r.safe ? 1 : 0) + (r.on ? ' more' : ' run');
const lines = (runs, names) => [...WORDS, '.at tc', ...runs.map((r, i) => play(r, names[i]))];

module.exports = { Prover, WORDS, lines, play };

if (require.main === module) {
  const T = require('../tests/golddigger.js'), { makeLog } = require('../tests/mklog.js');
  const { boot } = require('../../../hydra-os/sim/run.js');
  const [n, t, file] = [+(process.argv[2] || 2), +(process.argv[3] || 2000), process.argv[4] || path.join(__dirname, '..', 'levels.txt')];
  const text = fs.readFileSync(file, 'latin1'), levels = M.parse(text), runs = [];
  for (let k = 0; k < n; k++) for (const L of levels) runs.push({ level: L.n, seed: 1000 * k + 7 * L.n, safe: k & 1, log: [...makeLog(100 * k + L.n, t)] });
  const extra = { 'games/lib/golddigger/levels.txt': text };
  runs.forEach((r, i) => { extra['r' + i + '.log'] = Buffer.from(r.log); });
  const P = new Prover(levels, runs), want = P.runs.length * t;
  const m = boot({ sd: T.gdCard('gdprove' + process.pid, extra), input: T.typed([...T.LOAD, ...lines(runs, runs.map((r, i) => 'r' + i + '.log')), 'bye']), log() {}, pcWatches: [], seed: 1, profile: 0, profileStep: P.step });
  P.m = m;
  const t0 = Date.now();
  while (!/> bye\r?\n/.test(m.out.slice(-200)) && Date.now() - t0 < 1200e3) m.run(m.cpu.cyc + 5e6);
  const f = P.end();
  if (process.env.GD_DUMP) fs.writeFileSync(process.env.GD_DUMP, m.out);
  console.log(f.length ? f.join('\n') : 'the same: ' + P.ticks + ' ticks of ' + want + ', ' + runs.length + ' runs on ' + levels.length + ' levels');
  process.exitCode = f.length ? 1 : 0;
}
