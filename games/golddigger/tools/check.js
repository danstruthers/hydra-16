// ****************************************************************************
// check.js - Gold Digger's level checker: is each level well formed, can it be won, and is its start fair?  Everything is
// played on the PC's model of the rules (model.js, the same as the game's tick by tick) by a bot (bot.js), the miner NOT
// safe.
//   node games/golddigger/tools/check.js [FILE] [LEVEL] [--seeds N] [--hands N] [--log] [--wins FILE]
//     FILE     a levels file (levels.txt beside this folder if left out); LEVEL one level's number (1,4,7 or 9-20 too)
//     --seeds  the random seeds a way out is looked for on (6); --hands those played with unsteady hands (4)
//     --log    print each level's winning key log: (count, action) pairs, as gd-replay reads them
//     --wins   write the winning logs to FILE (tests/wins.txt: the tests replay them in the emulator)
// For each level:
//   form    16 rows of 28 letters it knows, one miner, 0-6 gloomers, some gold, an escape ladder to the top row
//   won     on how many seeds a whole way was found from 45 ticks (3/4 s) after GO to the next level's start, no change
//           of key needing to be right within 6 ticks (bot.js).  Under half: not fair
//   hands   on how many the bot, its keys late by up to 6 ticks at random and one life, still won: how hard it is (a
//           level that wins few of these is hard, not impossible)
//   latest  the latest start (ticks after GO, at most 300) that still gets to some gold and lives; 45 at least
//   still   the miner standing still isn't caught in the first 120 ticks (2 s)
// The exit code is 1 if any level fails.
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const { Worker, isMainThread, parentPort, workerData } = require('worker_threads');
const M = require('./model.js');
const { Bot } = require('./bot.js');

const REACT = 45, STILL = 120, LAST = 300;
const seedOf = k => 77 + 1000 * k;

// ---- A level's form: what's wrong with it, in words (the editor's warnings say the same: gdedit.fs)
function form(L) {
  const f = [], count = c => L.rows.reduce((n, r) => n + r.split(c).length - 1, 0);
  if (L.rows.length !== 16) f.push(L.rows.length + ' rows, not 16');
  L.rows.forEach((r, y) => {
    if (r.length !== 28) f.push('row ' + (y + 1) + ' has ' + r.length + ' letters, not 28');
    const bad = [...new Set(r.replace(/[.#=~H\-$^MG]/g, ''))];
    if (bad.length) f.push('row ' + (y + 1) + ': unknown letters ' + bad.join(' '));
  });
  if (L.extra.length) f.push('lines after its 16 rows: ' + L.extra[0]);
  if (!L.name) f.push('no name');
  if (!(L.pace[0] >= 1 && L.pace[0] <= 16 && L.pace[1] >= 1 && L.pace[1] <= 16)) f.push('a pace is 1 to 16');
  if (count('M') !== 1) f.push(count('M') ? count('M') + ' miners' : 'no miner');
  if (count('G') > 6) f.push(count('G') + ' gloomers: 6 at most');
  if (!count('$')) f.push('no gold');
  // the way out: an escape ladder in the top row, and down from it (ladder on ladder) to where a miner can step on to it
  const at = (x, y) => (L.rows[y] || '')[x] || '.';
  let out = false;
  for (let x = 0; x < 28; x++) {
    if (at(x, 0) !== '^' && at(x, 0) !== 'H') continue;
    let y = 0; while (y < 15 && /[\^H]/.test(at(x, y + 1))) y++;
    if (y === 15 || /[#=]/.test(at(x, y + 1)) || y > 1) out = true;
  }
  if (!out) f.push('no escape ladder to the top row');
  return f;
}

// ---- One piece of work on a level (a worker's): { kind: 'win' | 'hands' | 'start', level, k }
function work(levels, w) {
  if (w.kind === 'start') {
    const b = new Bot(levels, { strict: true }), { m } = b;
    m.newGame(w.level, 77); m.run(60 + STILL, 0);
    const still = m.V[M.MODE] === 0;
    let latest = -1, miss = 0;       // (two starts running with no way found: no later one looked at)
    for (let d = 0; d <= LAST && miss < 2; d += 15) {
      m.newGame(w.level, 77); m.run(60 + d, 0);
      if (!m.V[M.MODE] && b.think(m.save(), 0, 2)) { latest = d; miss = 0; } else miss++;
    }
    return { still, latest };
  }
  const hands = w.kind === 'hands', b = new Bot(levels, { strict: !hands });
  const r = b.play(w.level, seedOf(w.k), REACT, hands ? w.k + 1 : 0);
  return Object.assign(r, { seed: seedOf(w.k), line: b.m.line(), rows: undefined });
}

// ---- The work shared out over the processor's cores (half of them: others work here too)
function runAll(file, jobs, each) {
  return new Promise((done, fail) => {
    const n = Math.min(jobs.length, Math.max(1, Math.floor(os.availableParallelism() * 0.6)));
    let next = 0, left = jobs.length;
    for (let i = 0; i < n; i++) {
      const w = new Worker(__filename, { workerData: { file } });
      const give = () => { if (next < jobs.length) { const j = jobs[next++]; w.job = j; w.postMessage(j); } else w.terminate(); };
      w.on('message', r => { w.job.r = r; each(w.job); if (!--left) done(); give(); });
      w.on('error', fail);
      give();
    }
  });
}

function args(av) {
  const a = { file: path.join(__dirname, '..', 'levels.txt'), levels: null, seeds: 6, hands: 4, log: false, wins: null };
  for (let i = 0; i < av.length; i++) {
    if (av[i] === '--seeds') a.seeds = +av[++i];
    else if (av[i] === '--hands') a.hands = +av[++i];
    else if (av[i] === '--log') a.log = true;
    else if (av[i] === '--wins') a.wins = av[++i];
    else if (/^[\d,-]+$/.test(av[i])) a.levels = av[i].split(',').flatMap(s => { const [p, q] = s.split('-').map(Number); return Array.from({ length: (q || p) - p + 1 }, (_, k) => p + k); });
    else a.file = av[i];
  }
  return a;
}

async function main() {
  const a = args(process.argv.slice(2)), levels = M.parse(fs.readFileSync(a.file, 'latin1')), t0 = Date.now();
  const want = a.levels || levels.map(L => L.n), jobs = [], res = new Map();
  let bad = 0;
  for (const n of want) {
    const L = levels[n - 1], f = L ? form(L) : ['no such level'];
    res.set(n, { f, win: [], hands: [], start: null });
    if (f.length) continue;
    jobs.push({ kind: 'start', level: n });
    for (let k = 0; k < a.seeds; k++) jobs.push({ kind: 'win', level: n, k });
    for (let k = 0; k < a.hands; k++) jobs.push({ kind: 'hands', level: n, k });
  }
  const order = { start: 0, win: 1, hands: 2 }; jobs.sort((x, y) => order[x.kind] - order[y.kind]);
  const wins = [];
  const show = n => {
    const r = res.get(n), L = levels[n - 1];
    if (r.f.length) { bad++; console.log('level ' + n + (L ? ' ' + L.name : '') + ': ' + r.f.join('; ')); return; }
    const won = r.win.filter(x => x.won), f = [];
    if (won.length * 2 < a.seeds) f.push(won.length ? 'won on too few seeds' : 'NO WIN FOUND');
    if (r.start.latest < REACT) f.push('its start isn\'t fair: no getting away ' + REACT + ' ticks after GO');
    if (!r.start.still) f.push('standing still is caught within ' + STILL + ' ticks');
    if (f.length) bad++;
    const best = won.slice().sort((x, y) => x.ticks - y.ticks)[0];
    console.log(('level ' + n + ' ' + L.name).padEnd(28) + 'won ' + won.length + ' of ' + a.seeds + (a.hands ? ', hands ' + r.hands.filter(x => x.won).length + ' of ' + a.hands : '')
      + ', latest start ' + r.start.latest + (r.start.latest >= LAST ? '+' : '') + (best ? ', ' + Math.round(best.ticks / 60) + ' s' : '') + (f.length ? '   ' + f.join('; ') : ''));
    for (const x of r.win) if (!x.won) console.log('    seed ' + x.seed + ': ' + x.why + ' at tick ' + x.ticks);
    if (best && a.log) console.log('    seed ' + best.seed + ', log ' + best.log.join(' '));
    if (best) wins.push({ n, seed: best.seed, line: best.line, log: best.log });
  };
  let at = 0;
  const flush = () => { while (at < want.length) { const r = res.get(want[at]); if (!r.f.length && (!r.start || r.win.length < a.seeds || r.hands.length < a.hands)) break; show(want[at++]); } };
  if (jobs.length) await runAll(a.file, jobs, j => { const r = res.get(j.level); if (j.kind === 'start') r.start = j.r; else { r[j.kind].push(j.r); r[j.kind].sort((x, y) => x.seed - y.seed); } flush(); });
  flush();
  if (a.wins) {
    const keep = fs.existsSync(a.wins) ? fs.readFileSync(a.wins, 'latin1').split(/\r?\n/).filter(l => /^\d/.test(l) && !wins.some(w => w.n === parseInt(l, 10))) : [];
    const all = keep.concat(wins.map(w => [w.n, w.seed, w.line.replace(/ /g, '_'), ...w.log].join(' '))).sort((x, y) => parseInt(x, 10) - parseInt(y, 10));
    fs.writeFileSync(a.wins, '; A way to win each level, found by tools/check.js --wins: the level, the seed, the state it ends in (the next level\'s\n; start, or the game won; _ for a space), then the log: (count, action) pairs.  The gdwin tests replay them.\n' + all.join('\n') + '\n');
  }
  console.log((bad ? bad + ' of ' + want.length + ' levels not right' : 'all ' + want.length + ' levels right') + ' (' + Math.round((Date.now() - t0) / 1000) + ' s)');
  process.exitCode = bad ? 1 : 0;
}

module.exports = { form, work, REACT, STILL };

if (!isMainThread && workerData && workerData.file) {
  const levels = M.parse(fs.readFileSync(workerData.file, 'latin1'));
  parentPort.on('message', j => parentPort.postMessage(work(levels, j)));
} else if (require.main === module) main();
