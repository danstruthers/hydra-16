// ****************************************************************************
// timing.js - how long the rules' tick takes on each level, as the gdtime test measures it: the game task's own cycles
// between the markers m-tick and m-end over 3,000 ticks of a made-up run (gd-wander), the miner safe so that every gloomer
// stays near it; and, if tests/wins.txt has the level's winning log, over that too.
//   node games/golddigger/tools/timing.js [LEVELS] [--board 1.8D]     LEVELS: 9-20 (all if left out); a line each
// The budget: mean 12,000 at most, 99th percentile and worst 20,000, by the made-up run (gdtime's measure).  A won game's
// single worst ticks (a dig, a pursuer trapped or gone) go over on the busiest levels, at most half a frame: printed, not
// failed; and the one tick that shows the escape ladders (the search's tables made again: GD-DESIGN.md) by itself.  Run it over a few levels at a time, side by side.
'use strict';
const fs = require('fs');
const path = require('path');
const M = require('./model.js');
const T = require('../tests/golddigger.js');
const { boot } = require('../../../hydra-os/sim/run.js');

const av = process.argv.slice(2), bi = av.indexOf('--board'), board = bi < 0 ? undefined : av.splice(bi, 2)[1];
const levels = M.parse(fs.readFileSync(path.join(__dirname, '..', 'levels.txt'), 'latin1'));
const want = av[0] ? av[0].split(',').flatMap(s => { const [p, q] = s.split('-').map(Number); return Array.from({ length: (q || p) - p + 1 }, (_, k) => p + k); }) : levels.map(L => L.n);
const wins = T.wins(), logs = want.filter(n => wins[n]);
const runs = want.flatMap(n => [[n, 'wander', '1 safe ! 5 wseed ! count-levels ' + n + ' new-game 3000 gd-wander .gd'],
  ...(wins[n] ? [[n, 'win', '0 safe ! s" /sd/0/w' + n + '.log" ' + n + ' ' + wins[n].seed + ' gd-replay']] : [])]);
Object.assign(T.timing, { m: null, seen: 0, at: null, T: -1, own: 0, o0: 0, ticks: [] });
const m = boot(Object.assign({ sd: T.gdCard('gdtiming' + process.pid, Object.fromEntries(logs.map(n => ['w' + n + '.log', wins[n].log]))), log() {}, pcWatches: [], seed: 1, profile: 0, profileStep: T.timeStep,
  input: T.typed([...T.LOAD, ...T.MARKS, ...runs.map(r => r[2]), 'bye']) }, board ? { board } : {}));
T.timing.m = m;
let bad = 0, seen = 0;
while (seen < runs.length) {
  m.run(m.cpu.cyc + 2e6);
  const n = (m.out.match(/T=\d+ L=.*X=\d/g) || []).length;
  if (n <= seen) continue;
  const r = runs[seen], t = T.timing.ticks.slice(), shown = r[1] === 'win' ? t.splice(t.indexOf(Math.max(...t)), 1)[0] : 0;
  const s = T.stats(t), over = s.mean > T.BUDGET.mean || s.p99 > T.BUDGET.p99 || r[1] === 'wander' && s.max > T.BUDGET.max;
  if (over) bad++;
  console.log(('level ' + r[0] + ' ' + levels[r[0] - 1].name).padEnd(30) + r[1].padEnd(8) + 'mean ' + String(s.mean).padStart(6) + '  99th ' + String(s.p99).padStart(6) + '  worst ' + String(s.max).padStart(6) + '  (' + s.n + ' ticks)' + (shown ? '  the ladders shown ' + shown : '') + (over ? '  OVER' : ''));
  T.timing.ticks = []; seen = n;
}
process.exitCode = bad ? 1 : 0;
