#!/usr/bin/env node
// ****************************************************************************
// evbench.js - what the events cost, in each language (docs/design/plans/EVENTLIB.md): sdcard/bench/events.hl, events.fs and
// events.bas (on HydraOS's SD card, /sd/0/bench: they run on the board too), run in the emulator, and compared by the
// event, in cycles; then what a program can't measure of itself: a key from the serial line to its handler (its first
// letter out), and how much of the CPU a program that only waits takes, against the prompt's.  Each language's run and
// each of those is a process of its own, side by side.
//
// Usage: node sim/measure/evbench.js [--only NAME,...] [--lang hylang,forth,basic] [--no-live] [--tree DIR] [--vs FILE] [--json FILE]
//   --only NAME,...   those benchmarks alone (events.hl says what each is)
//   --lang L,...      those languages alone
//   --no-live         not the keys and the waiting
//   --tree DIR        another tree's build (its hydra-os folder: an older commit's), running this one's benchmarks
//   --json FILE       the results into FILE; --vs FILE: a table's of such a file beside these, each its times as many
// Build first (node build.js).  HYDRA_BOARD is the board, as sim/test.js's (a 2.0A).  Its status: 1 if one didn't finish.
'use strict';
const fs = require('fs');
const path = require('path');
const os = require('os');
const { spawn } = require('child_process');

const HERE = path.join(__dirname, '..', '..');
const ROOT = process.env.EVBENCH_TREE || HERE;                // (--tree's, a child's)
const LANGS = { hylang: 'hylang /sd/0/bench/events.hl', forth: 'forth /sd/0/bench/events.fs', basic: 'basic /sd/0/bench/events.bas' };
const NAMES = ['load', 'round', 'burst', 'unasked', 'fan', 'wide', 'chain', 'timed', 'pending', 'waits', 'lines', 'pipe', 'idle', 'looks', 'ticks'];
// The live ones: a program that prints each key it's given, and waits for keys, a timer (an hour's) and a note besides
const KEYS = 'abcdefghijklmnop';
const LIVE = {
  hylang: ['(use "events")', '(on :keys :press (fn {s k} {write k}))', '(after 3600 (fn {} {NIL}))', '(on :notes 16 (fn {s d} {NIL}))', '(run-events)'],
  forth: ['lib events', ': k nip emit ;  : n ;  : w 2drop ;', "' k keys ev-press on-event  ' n 60000 every drop  ' w 16 ev-note on-event", 'run-events'],
  basic: ['10 FOR i = 1 TO 12: ON KEY(i) GOSUB 30: KEY(i) ON', '20 NEXT: ON TIMER(3600) GOSUB 40: TIMER ON: DO: SLEEP: LOOP',
    '30 PRINT "x";: RETURN', '40 RETURN', 'RUN'],
};
const START = { hylang: 'hylang', forth: 'forth -l', basic: 'basic' };

// Its SD card, these benchmarks on it whatever the tree
function card() {
  if (ROOT === HERE) return fs.readFileSync(path.join(ROOT, 'bin', 'sdcard.img'));
  const { Volume } = require('../../../base/tools/hydrafs.js'), f = path.join(os.tmpdir(), 'evbench-' + process.pid + '.img');
  fs.copyFileSync(path.join(ROOT, 'bin', 'sdcard.img'), f);
  try {
    const v = new Volume(f);
    for (const x of ['hl', 'fs', 'bas']) v.put('bench/events.' + x, fs.readFileSync(path.join(HERE, 'sdcard', 'bench', 'events.' + x)));
    v.close();
    return fs.readFileSync(f);
  } finally { fs.unlinkSync(f); }
}
function machine(input) {
  const { boot } = require(path.join(ROOT, 'sim', 'run.js'));
  const img = card(), written = new Map();
  const m = boot({ seed: 1, input, sd: [{ dev: 0, blocks: img.length / 512, write: (n, b) => written.set(n, Buffer.from(b)),
    read: n => written.get(n) || Buffer.from(img.subarray(n * 512, n * 512 + 512)) }] });
  return m;
}
const say = o => process.stdout.write('@' + JSON.stringify(o) + '\n');

// A language's benchmarks: { name: { n, cycles } } (cycles for each event)
function bench(lang, only) {
  const m = machine('\u0101' + LANGS[lang] + (only ? ' ' + only.split(',').join(' ') : '') + '\r');
  const end = 'ev ' + lang + ' done\n', got = {};
  while (m.cpu.cyc < 6e9 && !m.out.replace(/\r/g, '').includes(end)) m.run(m.cpu.cyc + 5e6);
  const out = m.out.replace(/\r/g, '');
  for (const [, name, n, t] of out.matchAll(/^ev \w+ (\w+) +(\d+) +(\d+) *$/gm)) got[name] = { n: +n, cycles: t / 200 * m.clock * 1e6 / n };
  say({ lang, got, done: out.includes(end), out: out.includes(end) ? undefined : out.slice(-600) });
}

// The CPU in use while m does nothing but wait, over a second: looked at every so often, asleep (WAI) or not
function used(m) {
  const end = m.cpu.cyc + m.clock * 1e6;
  let n = 0, busy = 0;
  while (m.cpu.cyc < end) { m.run(m.cpu.cyc + 911); n++; if (!m.cpu.waiting) busy++; }
  return busy / n;
}
// Keys typed at the program, one by one: from each one's last bit in to the first letter its handler wrote on its way out
function live(lang) {
  const m = machine('\u0101' + START[lang] + '\r'), go = (s, limit = 1.2e9) => {
    const from = m.cpu.cyc, at = m.out.length;
    while (!m.out.slice(at).replace(/\r/g, '').includes(s) && m.cpu.cyc < from + limit) m.run(m.cpu.cyc + 2e5);
  };
  const prompt = { hylang: 'hylang> ', forth: '> ', basic: 'Ok\n' }[lang], sec = m.clock * 1e6;
  for (const l of LIVE[lang]) { m.run(m.cpu.cyc + 2 * sec); if (l === LIVE[lang][0]) m.run(m.cpu.cyc + 8 * sec); m.acia.type([...l + '\r']); m.run(m.cpu.cyc + 6 * sec); }
  const lat = [], alone = used(m);
  for (let i = 0; i < 16; i++) {
    m.run(m.cpu.cyc + Math.round(sec * (0.05 + i * 0.00137)));   // (At odd moments of the tick)
    const at = m.out.length, was = m.acia.rxLat.n, keys = lang === 'basic' ? '\x1b[A' : KEYS[i];
    m.acia.type([...keys]);
    let t0 = 0;
    while (m.out.length === at && m.cpu.cyc < 1e11 && (!t0 || m.cpu.cyc < t0 + sec)) {
      m.run(m.cpu.cyc + 200);
      if (m.acia.rxLat.n - was < keys.length) t0 = m.cpu.cyc;
    }
    lat.push(m.cpu.cyc - t0 - m.acia.charCycles());
  }
  lat.sort((a, b) => a - b);
  say({ lang, live: { key: lat[8], keyMost: lat[15], used: alone } });
}

let TREE = ROOT;
function child(args) {
  return new Promise(res => {
    const p = spawn(process.execPath, [__filename, ...args], { stdio: ['ignore', 'pipe', 'inherit'], env: { ...process.env, EVBENCH_TREE: TREE } });
    let out = '';
    p.stdout.on('data', d => { out += d; });
    p.on('close', () => { const l = out.split('\n').find(l => l.startsWith('@')); res(l ? JSON.parse(l.slice(1)) : { lang: args[1], failed: true }); });
  });
}

async function main(argv) {
  if (argv[0] === '--bench') return bench(argv[1], argv[2]);
  if (argv[0] === '--live') return live(argv[1]);
  const opt = {}, list = s => (s || '').split(',').filter(Boolean);
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === '--only') opt.only = argv[++i];
    else if (a === '--lang') opt.lang = list(argv[++i]);
    else if (a === '--no-live') opt.noLive = true;
    else if (a === '--vs') opt.vs = argv[++i];
    else if (a === '--tree') TREE = path.resolve(argv[++i]);
    else if (a === '--json') opt.json = argv[++i];
    else { console.error('usage: node sim/measure/evbench.js [--only NAME,...] [--lang L,...] [--no-live] [--tree DIR] [--vs FILE] [--json FILE]'); process.exit(2); }
  }
  const langs = opt.lang || Object.keys(LANGS);
  const got = await Promise.all([...langs.map(l => child(['--bench', l, opt.only || ''])), ...(opt.noLive ? [] : langs.map(l => child(['--live', l])))]);
  const all = {}, bad = got.filter(g => g.failed || g.done === false);
  for (const g of got) all[g.lang] = Object.assign(all[g.lang] || {}, g.got || {}, g.live ? { live: g.live } : {});
  const vs = opt.vs ? JSON.parse(fs.readFileSync(opt.vs, 'utf8')) : null;
  const { defaultBoard } = require('../../../base/sim/lib/machine.js');
  const cell = (v, w, f) => (v === undefined ? '-' : Math.round(v) + (w && f !== undefined ? ' (' + (w / v).toFixed(2) + 'x)' : '')).padStart(18);
  console.log('Events: cycles for each (1,000 are 0.28 ms at 3.58 MHz), on a ' + defaultBoard() + (vs ? '; (how many times quicker than ' + opt.vs + ')' : ''));
  console.log(''.padEnd(10) + langs.map(l => l.padStart(18)).join(''));
  for (const n of NAMES.filter(n => langs.some(l => all[l][n])))
    console.log(n.padEnd(10) + langs.map(l => { const w = vs && vs[l] && vs[l][n]; return cell((all[l][n] || {}).cycles, w && w.cycles, w ? 1 : undefined); }).join(''));
  if (!opt.noLive) {
    console.log('a key     ' + langs.map(l => cell((all[l].live || {}).key, vs && vs[l] && vs[l].live && vs[l].live.key, vs ? 1 : undefined)).join('') + '   from its last bit to the handler\'s first letter (the most:' +
      langs.map(l => ' ' + Math.round((all[l].live || {}).keyMost)).join(',') + ')');
    console.log('waiting   ' + langs.map(l => (((all[l].live || {}).used * 100).toFixed(1) + '%').padStart(18)).join('') + '   of the CPU in use, the system\'s own with it');
  }
  if (opt.json) fs.writeFileSync(opt.json, JSON.stringify(all, null, 2) + '\n');
  for (const b of bad) console.log(b.lang + ' didn\'t finish:\n' + (b.out || ''));
  process.exit(bad.length ? 1 : 0);
}
if (require.main === module) main(process.argv.slice(2));
