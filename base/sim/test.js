#!/usr/bin/env node
// ****************************************************************************
// test.js - the regression tests, in the emulator: the base's (tests/tests.js), or a system's on the base (HydraOS's:
// hydra-os/sim/test.js runs this with its own, the base's first).  Each test boots its own paged ROM image (the
// system's modules and its own, its init), runs, and is judged on its output ("ok"/"not ok" lines and "PASS"), its
// time budgets (cycles between marks), the longest IRQs-off stretch after the boot, and its own checks.  A test of the
// base's (system: 'base') boots the base's image: modules/rom.txt's modules (ser, kdev, wozmon), less its without, and
// its own (tests/mod's: obj/tests), its init.  A test with an image() of its own boots that (samples/tinyos/test.js's).
//
// Usage: node sim/test.js [NAME ...] [--changed [REF]] [--near AREA,...] [--list] [--build] [-v] [--seed N] [-j N] [--emulator FILE] [--modules N] [--board B]
//   NAME      only these tests (default: all).  One that's no test's stops the run before it starts
//   --changed [REF]  of those, only the ones what's changed since REF can affect (sim/select.js: the files changed
//             since REF's merge base with HEAD, committed or not, and the new ones, each mapped to areas by the
//             system's tests/areas.js; a path it doesn't know runs every test).  REF: the system's (none set:
//             sim/select.js's defaultRef, the repository's main branch, main, else HEAD~1), or --changed=REF
//   --near AREA,...  the tests of these areas (areas.js's: fight, parser, map, basic, mod:t_rc ...) or of these names,
//             as well as the NAMEs: an agent's working loop
//   --list    what would run, and why (the files changed and their areas, each test's reason), without running
//   --build   build first (node build.js)
//   -v        each test's output, and its "ok" lines
//   --seed N  the power-up's random RAM (default 1: the same each run)
//   -j N      N tests at a time, each in a process of its own (default: the CPU's cores; -j 1, one after another
//             here).  The reports come in the list's order either way
//   --modules N  the RAM modules installed in each test's machine, 1 to 15 (default 3: sim/lib/machine.js's
//             DEFAULT_MODULES), as HYDRA_MODULES=N does (the environment's, which the tests' processes and the soaks
//             inherit); a test's own machine.modules still wins
//   --board B  the board each test's machine is: 2.0A (the default, or HYDRA_BOARD's), 1.8D, or both, the whole run on 1.8D,
//             then on 2.0A.  A test's cycles are the board's clock's, twice as many a second on a 2.0A: its limit
//             is twice as many there; its budgets, the CPU's work, are the same but where a test says otherwise
//   --emulator FILE  in another emulator, not sim/lib's, judged the same way: danlang's, say, in danlang's repository
//             (hydra/bridge.js).  FILE, a Node module, plugs it in: module.exports = ({ base, root }) => run, given the
//             base's folder and the system's; run(t, machine, opt, extra) runs test t on a machine with those options
//             (sim/lib/machine.js's), extra: { cycles (its limit), image (the paged ROM), marks (the strings whose cycles
//             are wanted), bootDone (BOOT_DONE's address), peer (the PC's end of the serial line: push(byte, cycle), send) },
//             and gives (a promise) { m (the machine as judge and the test's check look at it), marks: { string: cycle } };
//             run.skips(t), if there is one: why it can't run test t, or null.
//             A test marked jsOnly (its reason: the sound, which danlang's doesn't make) is skipped there, and said so (SKIP)
// A test marked skip (its reason: not to be run for now) is skipped everywhere, and said so (SKIP); one marked skip20
// (its reason) on a 2.0A board
// From Node: setup(env) gives the runner a system: { root (its folder: obj/build.json's options), tests, IRQ_OFF_MAX,
// image(t) (its own; the base's tests still the base's), build(), pcFolder(t, opt),
// prompts (its prompts, for a test's input that waits for one: sim/lib/acia.js), base (false: its own tests alone, not
// the base's first), self (the file a test's process runs: its --one; if not given, the program started), instrument(t, opt) (or none: a test's own watch on the machine,
// { boot: its boot's options (its pcWatches added to the run's, its log called after the run's), attach(m) as it's
// booted, judge(m) -> { failures, notes } }, sim/lib's emulator's alone), summary(list, opt) (after the tests,
// before the count), areas (its tests/areas.js: { rules, areasOf }),
// testFiles (its tests files: { path from the repository's top: the tests it makes }), testHelpers (the helper modules
// their entries use: [path from the top]: select.js's testTexts), ref (--changed's default; none, select.js's defaultRef),
// restrict(list, opt) (the list when no NAME's given, the system's narrowing of it: HydraOS's RULES=NAME, the meaning
// checks), trend(t, what, value) (a budget marked trend: true, a measure kept, never a failure: its note or null,
// the game's games/dq0/tests/lib/trends.js) }; then main(argv).  After the tests, obj/testtimes.json: each one's wall time and
// cycles.
// The emulator runs as fast as the host can, never paced to the Hydra's clock (run.js -i is): the cycles a test
// reports, and its budgets, are the emulated machine's.
'use strict';
const fs = require('fs');
const path = require('path');
const { boot, labels } = require('./run.js');
const { BOARDS, defaultBoard } = require('./lib/machine.js');
const romimg = require('../tools/romimg.js');
const images = require('../tools/images.js');
const { readManifest, hwtest } = require('../build.js');

const BASE = path.join(__dirname, '..');
// The system the tests are run for (setup): the base's own, unless a system on it says otherwise
const env = { root: BASE, tests: null, IRQ_OFF_MAX: 200, image: null, build: null, pcFolder: null,
  self: require.main ? require.main.filename : __filename, prompts: null, base: true,
  instrument: null, summary: null, areas: null, testFiles: null, testHelpers: null, scenes: null, ref: null, restrict: null, trend: null };
function setup(e) { Object.assign(env, e); }
const baseTests = () => require('../tests/tests.js').tests.map(t => Object.assign(t, { system: 'base' }));

// The options the image was built with (build.js: obj/build.json).  Its acia is the chip the tests' machines have,
// and their BIOS's (images.js's bios: obj/kernel's labels are its, on either board)
function built() {
  try { return JSON.parse(fs.readFileSync(path.join(env.root, 'obj', 'build.json'), 'utf8')); }
  catch (e) { return { acia: 'rockwell' }; }
}

// A board's clock against a 1.8D's: 1, or 2 on a 2.0A
const multOf = board => Math.round(BOARDS[board] / BOARDS['1.8D']);

const bin = (dir, n) => fs.readFileSync(path.join(BASE, 'obj', dir, n + '.bin'));

// A base test's image: the base's modules (modules/rom.txt's, less its without), its own (obj/tests, or the base's
// obj/modules), its init, and a ROM disk of its files, if it has any (t.romfs: tools/romfs.js's).  A system's test: the system's image(t)
function baseImage(t) {
  const sys = readManifest(path.join(BASE, 'modules', 'rom.txt')).modules.filter(n => !(t.without || []).includes(n));
  const own = [...(t.modules || [])];
  if (!sys.includes(t.init) && !own.includes(t.init)) own.unshift(t.init);
  const own_ = n => bin(fs.existsSync(path.join(BASE, 'obj', 'tests', n + '.bin')) ? 'tests' : 'modules', n);
  const mods = [...sys.map(n => ({ file: n, data: bin('modules', n) })), ...own.map(n => ({ file: n, data: own_(n) }))];
  return romimg.build({ modules: mods, init: t.init, hwtest: hwtest(), romfs: t.romfs }).image;
}
const image = t => t.image ? t.image() : t.system === 'base' || !env.image ? baseImage(t) : env.image(t);

// A test's marks: its budgets' and its send's
const markNamesOf = t => [...new Set([...(t.budgets || []).flatMap(b => [b.from, b.to, ...(b.minus || [])]), ...(t.send ? [t.send.after] : [])])];

function runTest(t, opt) {
  const bootDone = labels().byName.get('BOOT_DONE');          // (The boot's cli: IRQs-off stretches count from it)
  const marks = {};
  const markNames = markNamesOf(t);
  let m = null;
  const log = s => {
    const p = s.match(/^pc: .* at cycle (\d+)$/);
    if (p) { if (!(m.acia.typedAt >= 0)) m.acia.typedAt = +p[1]; return; }
    const k = s.match(/^mark: (".*") at cycle (\d+)$/);
    if (!k) { if (opt.verbose) console.log('  [sim] ' + s); return; }
    const name = JSON.parse(k[1]), at = +k[2];
    if (!(name in marks)) marks[name] = at;
    if (t.send && name === t.send.after) m.acia.send(t.send.bytes);
  };
  const pc = t.pc ? env.pcFolder(t, opt) : null, ins = env.instrument ? env.instrument(t, opt) : null;
  const prom = image(t), tm = t.machine || {};                // (A getter's, once)
  const sc = env.scenes ? env.scenes(t, tm, prom, opt) : null;   // (The system's scenes: the test taken up where one like it was left)
  const o = Object.assign({ root: env.root, acia: built().acia, prom, prompts: t.system === 'base' ? null : env.prompts, seed: opt.seed, marks: markNames, log, trace: 0,
    pcWatches: bootDone === undefined ? [] : [{ pc: bootDone, page: 1 }] }, tm, pc ? { pcHost: pc.host } : {}), ib = ins ? ins.boot || {} : {};
  m = boot(Object.assign(o, ib, ib.pcWatches ? { pcWatches: [...(o.pcWatches || []), ...ib.pcWatches] } : {},   // (An instrument's PC
    ib.log ? { log: (f => s => { f(s); ib.log(s); })(o.log) } : {}));                                            //   watches beside the run's, its log after)
  if (bootDone !== undefined) m.acia.typedAt = NaN;           // (Not from a key typed as POST runs: from the boot's end)
  m.pc = pc;
  if (sc) sc.watch(m);
  if (ins) ins.attach(m);
  if (!(sc && sc.restore(m, ins)) && t.start) t.start(m);     // (Put back: its start(m) the scene's, given what came before)
  const done = new RegExp('^' + t.init + ': (PASS|FAIL)', 'm');
  const target = t.expect ? null : done;
  const limit = t.cycles * multOf(m.board);
  let status = '';
  while (m.cpu.cyc < limit && !m.cpu.halted) {
    m.run(Math.min(limit, m.cpu.cyc + 200000));
    if (sc) sc.after(m, ins);
    const out = m.out.replace(/\r/g, '');
    if (target) { const r = out.match(target); if (r) { status = r[1]; break; } }
    else if (t.expect.every(e => out.includes(e))) { status = 'PASS'; break; }
  }
  const r = judge(t, m, marks, pc, status, ins);
  if (sc) sc.end(m, r);
  return r;
}

// Test t run in another emulator (opt.emulator: --emulator's FILE), judged as runTest's is.  OUT: (a promise) runTest's
let other = null;
const emulatorOf = opt => other || (other = require(opt.emulator)({ base: BASE, root: env.root }));
async function runTestOther(t, opt) {
  const bootDone = labels().byName.get('BOOT_DONE');
  const pc = t.pc ? env.pcFolder(t, opt) : null;
  const machine = Object.assign({ acia: built().acia }, t.machine || {});   // (A getter's, once: its cards, its peer)
  const { m, marks } = await emulatorOf(opt)(t, machine, opt,
    { cycles: t.cycles * multOf(machine.board || defaultBoard()), image: image(t), marks: markNamesOf(t), bootDone, peer: pc ? pc.host : machine.pcHost || null });
  m.pc = pc;
  const out = m.out.replace(/\r/g, ''), r = out.match(new RegExp('^' + t.init + ': (PASS|FAIL)', 'm'));
  const status = t.expect ? (t.expect.every(e => out.includes(e)) ? 'PASS' : '') : r ? r[1] : '';
  return judge(t, m, marks, pc, status);
}

// A test's run judged (m the machine afterwards, marks the cycles of its marks, status PASS, FAIL or '' as its result
// came out): its "ok" lines, its result, a halt, its budgets, the longest IRQs-off stretch, its own checks, an
// instrument's (ins: env.instrument's).  OUT: { m, out, lines, failures, budgets, notes }
function judge(t, m, marks, pc, status, ins) {
  const failures = [], lines = [];
  const out = m.out.replace(/\r/g, '');
  for (const line of out.split('\n')) if (/^(not )?ok - /.test(line)) lines.push(line);
  for (const l of lines) if (l.startsWith('not ok')) failures.push(l);
  if (m.cpu.halted) failures.push('the CPU halted: ' + m.cpu.halted);
  if (!status) failures.push(t.expect ? 'missing: ' + t.expect.filter(e => !out.includes(e)).map(e => JSON.stringify(e)).join(', ')
    : 'no result in ' + t.cycles * multOf(m.board) + ' cycles');
  else if (status === 'FAIL' && !failures.length) failures.push(t.init + ': FAIL');
  const budgets = [], trends = [], options = Object.assign(built(), { board: m.board, clock: multOf(m.board) });   // (A budget's max may ask them)
  for (const b of t.budgets || []) {
    if (![b.from, b.to, ...(b.minus || [])].every(k => k in marks)) { failures.push('budget ' + b.what + ': no marks'); continue; }
    const v = (marks[b.to] - marks[b.from] - (b.minus ? marks[b.minus[1]] - marks[b.minus[0]] : 0)) / b.per;
    if (b.trend) {                                              // (A trend, not a budget: the system's env.trend says
      budgets.push({ what: b.what, value: v, trend: true });   //   a rise, never a failure)
      const n = env.trend ? env.trend(t, b.what, v) : null;
      if (n) trends.push(n);
      continue;
    }
    const max = typeof b.max === 'function' ? b.max(options) : b.max;
    budgets.push({ what: b.what, value: v, max });
    if (v > max) failures.push(b.what + ': ' + v.toFixed(1) + ' cycles (budget ' + max + ')');
  }
  const ioff = m.iOffTop[0];
  if (ioff) budgets.push({ what: 'longest IRQs-off stretch (' + ioff[1] + ' - ' + ioff[2] + ')', value: ioff[0], max: env.IRQ_OFF_MAX, total: true });
  if (ioff && ioff[0] > env.IRQ_OFF_MAX) failures.push('IRQs off for ' + ioff[0] + ' cycles at ' + ioff[1] + ' - ' + ioff[2] + ' (budget ' + env.IRQ_OFF_MAX + ')');
  if (m.acia.txLost) failures.push(m.acia.txLost + ' byte(s) lost on the WDC ACIA: written while one was going and another waiting (two writers, or the pacing)');
  if (t.check) failures.push(...t.check(m, out));
  const notes = [...(t.notes || []), ...trends, ...(pc ? [pc.host.report() + '; ' + m.acia.pcLost + ' reply byte(s) lost'] : [])];
  if (ins) { const x = ins.judge(m); failures.push(...x.failures); notes.push(...x.notes); }
  return { m, out, lines, failures, budgets, notes };
}

// A test's report: its result, its budgets, its notes and failures, and its output (with -v, or when it failed).
// OUT: { ok, text }
function report(t, r, opt, lbl) {
  const ok = !r.failures.length, out = [];
  out.push((ok ? 'PASS ' : 'FAIL ') + (t.name + ' ').padEnd(8) + t.what + '  (' + r.lines.length + ' checks, ' + (r.m.cpu.cyc / 1e6).toFixed(1) + 'M cycles)');
  if (opt.verbose) out.push(r.out.split('\n').map(l => '    | ' + l).join('\n'));
  for (const b of r.budgets) {
    const at = b.what.replace(/(\w):([0-9A-F]{4})/g, (_, w, pc) => w + ':' + pc + ' ' + lbl.at(parseInt(pc, 16), parseInt(w, 16)));
    out.push('       ' + (b.value > b.max ? 'OVER ' : '     ') + at + ': ' + (Number.isInteger(b.value) ? b.value : b.value.toFixed(1)) + ' cycles (' + (b.trend ? 'a trend' : 'budget ' + b.max) + ')');
  }
  for (const n of r.notes) out.push('       ' + n);
  for (const f of r.failures) out.push('       ! ' + f);
  if (!ok && !opt.verbose) {
    out.push('       the output\'s end:');
    out.push(r.out.split('\n').slice(-12).map(l => '    | ' + l).join('\n'));
  }
  return { ok, text: out.join('\n') };
}

// A test's time noted (opt.times: its name's { ms, cpu, mcycles }, the wall time of its run, its process's; the CPU
// time it took, its process's own (its report's last line, CPU_MARK's: a machine others are busy on stretches the wall
// time, not this); and its report's cycles), for obj/testtimes.json (main's, after the tests: the tiers' measures,
// tests/TESTING.md)
const CPU_MARK = '\u0001cpu ';
const cpuMs = (u = process.cpuUsage()) => Math.round((u.user + u.system) / 1000);
function times(opt, t, text, ms, cpu) {
  const c = text.match(/ checks, ([\d.]+)M cycles\)/);
  if (opt.times) opt.times[t.name] = { ms, cpu: cpu === undefined ? null : cpu, mcycles: c ? +c[1] : null, ok: text.startsWith('PASS ') };
}

// The tests, opt.jobs at a time, each in a process of its own (this file, with --one NAME), the longest started first
// (by its wall time the last time it ran, obj/testtimes.json's, or testtimes20.json's; else by its cycles, at some 50M a second); each report
// shown in the list's order once it and those before it are in.  OUT: (a promise) how many failed.
// (The board's is HYDRA_BOARD's, which they inherit)
function parallel(list, opt) {
  const { spawn } = require('child_process');
  const last = lastTimes(), weight = t => last[t.name] && last[t.name].ms > 0 ? last[t.name].ms : t.cycles / 50e3;
  const order = list.map((t, i) => i).sort((x, y) => weight(list[y]) - weight(list[x]));
  const done = new Array(list.length).fill(null);
  let next = 0, shown = 0, running = 0, failed = 0;
  return new Promise(resolve => {
    const show = () => {
      for (; shown < list.length && done[shown]; shown++) { console.log(done[shown].text); if (!done[shown].ok) failed++; }
      if (shown === list.length) resolve(failed);
    };
    const start = () => {
      for (; running < opt.jobs && next < order.length; next++) {
        const i = order[next], t = list[i], args = [env.self, '--one', t.name, '--seed', String(opt.seed)];
        if (opt.verbose) args.push('-v');
        if (opt.emulator) args.push('--emulator', opt.emulator);
        const p = spawn(process.execPath, args, { stdio: ['ignore', 'pipe', 'inherit'] }), t0 = Date.now();
        let text = '';
        running++;
        p.stdout.setEncoding('utf8');
        p.stdout.on('data', d => { text += d; });
        p.on('close', code => {                                 // (A process that ended without its report: a FAIL)
          running--;
          text = text.replace(/\r?\n$/, '');
          let cpu;                                              // (Its CPU time: its last line, taken off)
          const k = text.lastIndexOf(CPU_MARK);
          if (k >= 0) { cpu = +text.slice(k + CPU_MARK.length); text = text.slice(0, k).replace(/\r?\n$/, ''); }
          const log = /^(?: {2}\[pc\] .*\r?\n)+/.exec(text);     // (-v: the PC's log, written as the test runs, comes before its report: put after it)
          if (log) text = text.slice(log[0].length) + '\n' + log[0].replace(/\r?\n$/, '');
          if (!/^(PASS|FAIL) /.test(text)) text = 'FAIL ' + (t.name + ' ').padEnd(8) + t.what + '\n       ! its process ended (code ' + code + ')' + (text ? '\n' + text : '');
          else if (code !== 0 && text.startsWith('PASS ')) text = 'FAIL' + text.slice(4) + '\n       ! its process ended (code ' + code + ') after its report';   // (Its exit failed)
          done[i] = { ok: code === 0 && text.startsWith('PASS '), text };
          times(opt, t, text, Date.now() - t0, cpu);
          show();
          start();
        });
      }
    };
    start();
  });
}

// The tests' times' file: a board's own (the 2.0A's testtimes20.json)
const timesFile = board => path.join(env.root, 'obj', board === '2.0A' ? 'testtimes20.json' : 'testtimes.json');
// Each test's wall time the last time it ran on this board (the file's all: { name: { ms, mcycles, ok } }), or none
function lastTimes() {
  try { const j = JSON.parse(fs.readFileSync(timesFile(defaultBoard()), 'utf8')); return Object.assign({}, j.tests, j.all); }
  catch (e) { return {}; }
}

const USAGE = 'usage: node sim/test.js [NAME ...] [--changed [REF]] [--near AREA,...] [--list] [--build] [-v] [--seed N] [-j N] [--emulator FILE] [--modules N] [--board 1.8D|2.0A|both]';

// The selector's view of the system (sim/select.js): its top, its tests, its tests files, its areas
function selectorOf(tests, opt) {
  const sel = require('./select.js'), top = sel.topOf(env.root);
  const files = env.testFiles || { [path.relative(top, path.join(BASE, 'tests', 'tests.js')).split(path.sep).join('/')]: tests };
  return { sel, o: { top, tests, files, helpers: env.testHelpers || [path.relative(top, path.join(BASE, 'tests', 'lib', 'cards.js')).split(path.sep).join('/')], areas: env.areas || require('../tests/areas.js') } };
}

// The tests to run: the NAMEs and --near's (or all), the system's narrowing (restrict) when no NAME's given, then of
// those --changed's.  OUT: { list, why: Map (name -> [why]) or null, changes: forChanges's or null }
function choose(tests, opt) {
  const none = opt.names.filter(n => !tests.some(t => t.name === n));
  if (none.length) { console.error('no such test: ' + none.join(', ') + ' (--list names them all)'); process.exit(2); }   // (Any of them: the rest aren't run without it)
  let named = opt.names.length ? tests.filter(t => opt.names.includes(t.name)) : tests;
  const why = new Map(named === tests ? [] : named.map(t => [t.name, ['named']]));
  let S = null;
  if (opt.near.length || opt.changed !== undefined) S = selectorOf(tests, opt);
  if (opt.near.length) {
    const n = S.sel.near(S.o, opt.near);
    if (n.unknown.length) { console.error('--near: no test of ' + n.unknown.join(', ') + ' (an area of tests/areas.js, or a test\'s name)'); process.exit(2); }
    named = tests.filter(t => (opt.names.length && opt.names.includes(t.name)) || n.list.includes(t));
    for (const t of n.list) if (!why.has(t.name)) why.set(t.name, ['near ' + opt.near.join(',')]);
  }
  if (!opt.names.length && env.restrict) named = env.restrict(named, opt);
  let changes = null;
  if (opt.changed !== undefined) {
    try { changes = S.sel.forChanges(Object.assign({ ref: opt.changed || env.ref || S.sel.defaultRef(S.o.top) }, S.o)); }
    catch (e) { console.error(e.message); process.exit(2); }
    named = named.filter(t => changes.run.has(t.name));
    for (const t of named) why.set(t.name, changes.run.get(t.name));
  }
  return { list: named, why: why.size || changes ? why : null, changes };
}

// --list: what's changed and its areas, and each test that would run, and why
function listing(tests, c, opt) {
  if (c.changes) {
    const ch = c.changes;
    console.log('--changed ' + ch.ref + ': since ' + ch.base.slice(0, 10) + ', ' + ch.files.length + ' file(s) changed');
    for (const x of ch.changed) console.log('  ' + x.file + '  -> ' + x.said.join('; '));
  }
  for (const t of c.list) {
    const w = c.why ? c.why.get(t.name) || ['all'] : ['all'];
    console.log('RUN  ' + (t.name + ' ').padEnd(16) + w.slice(0, 2).join('; ') + (w.length > 2 ? '; and ' + (w.length - 2) + ' more' : ''));
  }
  console.log(c.list.length + ' of ' + tests.length + ' tests would run' + (process.env.RULES ? ' (RULES=' + process.env.RULES + ')' : ''));
}

// The process ended with this status, once all it has printed is out: a pipe's writes can wait (on Linux, when it's
// full), and process.exit drops those that do.  OUT: a promise never kept: nothing after it runs
function leave(code) {
  return new Promise(() => process.stdout.write('', () => process.stderr.write('', () => process.exit(code))));
}

async function main(argv) {
  const tests = [...(env.base ? baseTests() : []), ...(env.tests || [])];
  const opt = { seed: 1, verbose: false, names: [], jobs: require('os').cpus().length, one: null, near: [], changed: undefined };
  for (let i = 0; i < argv.length; i++) {
    if (argv[i] === '-v') opt.verbose = true;
    else if (argv[i] === '--seed') opt.seed = +argv[++i];
    else if (argv[i] === '--build') opt.build = true;
    else if (argv[i] === '-j') opt.jobs = Math.max(1, Math.floor(+argv[++i]) || 1);
    else if (argv[i] === '--one') opt.one = argv[++i];        // (parallel's: one test, its report, its status)
    else if (argv[i] === '--emulator') {
      opt.emulator = path.resolve(argv[++i] || '');
      if (!fs.existsSync(opt.emulator) || !fs.statSync(opt.emulator).isFile()) { console.error('--emulator: no file ' + (argv[i] || 'given')); process.exit(2); }
    }
    else if (argv[i] === '--modules') process.env.HYDRA_MODULES = String(+argv[++i]);   // (The tests' processes inherit it)
    else if (argv[i] === '--board') {
      const b = (argv[++i] || '').toLowerCase() === 'both' ? Object.keys(BOARDS) : [(argv[i] || '').toUpperCase()];
      if (!b.every(x => BOARDS[x])) { console.error('--board: ' + Object.keys(BOARDS).join(', ') + ' or both'); process.exit(2); }
      opt.boards = b;
    }
    else if (argv[i] === '--list') opt.list = true;
    else if (argv[i] === '--near') opt.near.push(...String(argv[++i] || '').split(',').filter(Boolean));
    else if (argv[i].startsWith('--changed=')) opt.changed = argv[i].slice(10);
    else if (argv[i] === '--changed') {                       // (Its REF: the next word, if it's no test's name and git knows it)
      opt.changed = '';
      const n = argv[i + 1];
      if (n && !n.startsWith('-') && !tests.some(t => t.name === n) && isRef(n)) { opt.changed = n; i++; }
    }
    else if (argv[i].startsWith('-')) { console.error(USAGE); process.exit(2); }
    else opt.names.push(argv[i]);
  }
  if (opt.one) {
    const t = tests.find(x => x.name === opt.one), r = report(t, await (opt.emulator ? runTestOther : runTest)(t, opt), opt, labels());
    console.log(r.text + '\n' + CPU_MARK + cpuMs());           // (Its CPU time: parallel's, taken off)
    await leave(r.ok ? 0 : 1);
  }
  if (opt.build) (env.build || (() => require('../build.js').buildBoth({ quiet: true })))();
  const c = choose(tests, opt), named = c.list;
  if (opt.list) { listing(tests, c, opt); await leave(0); }
  if (!named.length) { console.log('no test to run: ' + (opt.changed !== undefined ? 'none depends on what\'s changed' : 'none of these')); await leave(0); }
  const cant = opt.emulator && emulatorOf(opt).skips || (() => null);
  const whyNot = new Map(named.map(t => [t, t.skip || (opt.emulator ? t.jsOnly || cant(t) : null)]));
  const list = named.filter(t => !whyNot.get(t));
  const skipped = (t, why) => console.log('SKIP ' + (t.name + ' ').padEnd(8) + t.what + '  (' + why + ')');
  for (const t of named) if (whyNot.get(t)) skipped(t, whyNot.get(t));
  let bad = 0;
  for (const board of opt.boards || [defaultBoard()]) {
    process.env.HYDRA_BOARD = board;
    if (opt.boards && opt.boards.length > 1) console.log('---- the ' + board + ' board');
    const its = list.filter(t => !(board === '2.0A' && t.skip20));
    for (const t of list) if (!its.includes(t)) skipped(t, t.skip20);
    if (await runAll(its, opt, board)) bad++;
  }
  await leave(bad ? 1 : 0);
}

// The tests run on a board, reported, their times noted.  OUT: (a promise) how many failed
async function runAll(list, opt, board) {
  let failed = 0;
  opt.times = {};
  const t0 = Date.now();
  if (opt.jobs > 1 && list.length > 1) failed = await parallel(list, opt);
  else {
    const lbl = labels();
    for (const t of list) {
      const s = Date.now(), c0 = cpuMs(), r = report(t, await (opt.emulator ? runTestOther : runTest)(t, opt), opt, lbl);
      console.log(r.text);
      times(opt, t, r.text, Date.now() - s, cpuMs() - c0);
      if (!r.ok) failed++;
    }
  }
  try {                                                         // (The times: obj/testtimes.json, the last run's; a 2.0A's testtimes20.json; and in
    fs.mkdirSync(path.join(env.root, 'obj'), { recursive: true });   //   all, each test's last, parallel's order)
    fs.writeFileSync(timesFile(board), JSON.stringify({ at: new Date().toISOString(), board, jobs: opt.jobs,
      wall: Date.now() - t0, rules: process.env.RULES || '', tests: opt.times, all: Object.assign(lastTimes(), opt.times) }, null, 1));
  } catch (e) { /* (No record) */ }
  if (env.summary) env.summary(list, opt);
  console.log((failed ? failed + ' of ' + list.length + ' tests failed' : 'all ' + list.length + ' tests passed') +
    ' (a ' + board + ' board)' + (process.env.HYDRA_MODULES ? ' (HYDRA_MODULES=' + process.env.HYDRA_MODULES + ')' : ''));
  return failed;
}

// A git ref the repository knows (--changed's REF)
function isRef(r) {
  try { require('child_process').execFileSync('git', ['rev-parse', '--verify', '--quiet', r + '^{commit}'], { cwd: env.root, stdio: 'ignore' }); return true; }
  catch (e) { return false; }
}

if (require.main === module) main(process.argv.slice(2));
module.exports = { setup, main, runTest, image, baseImage, choose, selectorOf, leave };
