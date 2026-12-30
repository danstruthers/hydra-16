#!/usr/bin/env node
// ****************************************************************************
// test.js - HydraOS's regression tests (tests/tests.js), and the base's before them: the base's runner
// (../../base/sim/test.js: its options, -v, -j N, --seed, --build, --emulator, --modules, are there) with HydraOS's images (its
// modules/rom.txt's modules, less a test's without, and the test's own; the ROM disk), its PC folders (/pc: a test's
// pc) and its build; and the games' tests, if they're there (tools/addon.js), with what
// watches the machine in theirs, their options (RULES=NAME, SCREEN=1, HUBOWN, WINARGS ...), their scenes and their trends
// (../../games/dq0/tests/runner.js's header).
// The guards in every test (sim/lib/guards.js: an instruction fetched from the bank window with no code there, a write
// or a read that names the hub's header with another bank there, the swap stack and the C stack past their room): the
// first hit stops the machine, and fails the test.  GUARDS=0: none; GUARDS=note: each hit noted, none stopping the
// run, and all of them after the tests.
// HYDRA_BANKFILL=0xNN: each bank's bytes that byte as it's first reached (the
// sim's own 0s otherwise; the board's RAM comes up random: ../base/sim/lib/machine.js's bankFill), a byte read before
// it's written shown up, as a hub bank's bytes past the hub's struct (winbyte's survey, 2026-12-16).
// The tests a change can affect (--changed [REF], --near AREA, --list: the base's runner's, ../base/sim/select.js, with
// tests/areas.js's table), and the tiers of checks (--tier report|lead: sim/tiers.js, tests/TESTING.md).
//
// Usage: [GUARDS=0|note] [HYDRA_BANKFILL=0xNN] [HYDRA_MODULES=N] node sim/test.js [NAME ...] [--changed [REF]] [--near AREA,...]
//          [--list] [--build] [-v] [--seed N] [-j N] [--emulator FILE] [--modules N]
//        node sim/test.js --tier report|lead [--changed REF] [-j N] [--seed N] [--list]
'use strict';
const fs = require('fs');
const path = require('path');
const runner = require('../../base/sim/test.js');
const { createPcHost } = require('./lib/pchost.js');
const hydrafs = require('../../base/tools/hydrafs.js');
const romimg = require('../tools/romimg.js');
const images = require('../../base/tools/images.js');
const { defaultBoard } = require('../../base/sim/lib/machine.js');
const addons = require('../tools/addon.js');
const { hwtest } = require('../build.js');
const { tests, files: testFiles, helpers: testHelpers, IRQ_OFF_MAX } = require('../tests/tests.js');
const guards = require('./lib/guards.js');
const crypto = require('crypto');

const ROOT = path.join(__dirname, '..');
const bin = (dir, n) => fs.readFileSync(path.join(ROOT, 'obj', dir, n + '.bin'));

// A test's image (t.rom(image): its own changes to it, a copy's, after it's made or kept; t.romDisk(files): its own to
// the ROM disk's files, the list's form romfs.js's)
function image(t) {
  const img = imageOf(t);
  return t.rom ? t.rom(Buffer.from(img)) : img;
}
function imageOf(t) {
  const sys = addons.manifest().modules.filter(n => !(t.without || []).includes(n));
  const own = [...(t.modules || [])];
  if (!sys.includes(t.init) && !own.includes(t.init)) own.unshift(t.init);
  const own_ = n => {                                     // (A test's, the SDK's, HydraOS's; or the base's: a test
    const d = ['tests', 'samples', 'modules'].find(d => fs.existsSync(path.join(ROOT, 'obj', d, n + '.bin')));   //   module, a module
    if (d) return bin(d, n);
    const b = ['tests', 'samples', 'modules'].find(d => fs.existsSync(path.join(ROOT, '..', 'base', 'obj', d, n + '.bin')));
    return fs.readFileSync(path.join(ROOT, '..', 'base', 'obj', b || 'modules', n + '.bin'));
  };
  const mods = [...sys.map(n => ({ file: n, data: bin('modules', n) })), ...own.map(n => ({ file: n, data: own_(n) }))];
  const hw = hwtest(), disk = addons.romDisk(), rf = t.romDisk ? t.romDisk(disk) : disk;
  const h = crypto.createHash('sha1').update(imageTools()).update(JSON.stringify([t.init, mods.map(x => [x.file, x.data.length]), rf.map(f => [f.path, f.data.length, !!f.packed]), hw ? hw.length : -1]));
  for (const x of [...mods.map(x => x.data), ...(hw ? [hw] : []), ...rf.map(f => f.data)]) h.update(x);
  const file = path.join(ROOT, 'obj', 'imgcache', h.digest('hex') + '.bin');
  if (fs.existsSync(file)) { hydrafs.setNow(0); return fs.readFileSync(file); }   // (As the ROM disk's making leaves hydrafs: its stamps 0)
  const made = files => romimg.build({ modules: mods, init: t.init, hwtest: hw, romfs: files }).image;
  let img;
  try { img = made(rf); }
  catch (e) {                                            // (Too full with the test's own modules: the calls' reference left out)
    if (!own.length || !/full|at most/.test(e.message)) throw e;
    img = made(rf.filter(f => f.path !== '/doc/api.md' && f.path !== 'doc/api.md'));
  }
  try {
    fs.mkdirSync(path.dirname(file), { recursive: true });
    fs.writeFileSync(file + '.' + process.pid, img); fs.renameSync(file + '.' + process.pid, file);
    const all = fs.readdirSync(path.dirname(file)).filter(n => n.endsWith('.bin'));       // (The newest 64 kept)
    if (all.length > 64) all.map(n => [n, fs.statSync(path.join(path.dirname(file), n)).mtimeMs]).sort((a, b) => a[1] - b[1]).slice(0, all.length - 64)
      .forEach(([n]) => fs.rmSync(path.join(path.dirname(file), n), { force: true }));
  } catch (e) { /* (Not kept: made again next time) */ }
  return img;
}
// The image tools' sources (an image kept is theirs: a change to them, every image made again)
let toolsHash = null;
function imageTools() {
  return toolsHash || (toolsHash = crypto.createHash('sha1').update(['tools/romimg.js', '../base/tools/romimg.js', '../base/tools/romfs.js', '../base/tools/hydrafs.js',
    'tools/addon.js', 'modules/rom.txt', ...(addons.addon.rom ? [addons.addon.rom] : [])]
    .map(f => fs.readFileSync(path.resolve(ROOT, f), 'latin1')).join('\0')).digest('hex'));
}

// A test's PC folder (t.pc: { files: { name: text or bytes (or a function giving them), 'dir/': '' } (or a function
// giving that), readOnly, damage, ninep: the 9P bridge's options, if the test has one, drives: { letter: files }
// in place of files: a folder for each, served as the PC tool's --drives serves the PC's drives, grid: a function giving
// /grid's options ({ dial }: tests/gridhost.js's hosts), plain: no files in pieces }), made afresh in
// obj/pc/NAME, its files stamped 2026-10-03 15:04:05; and the PC tool for it (sim/lib/pchost.js).  OUT: { dir, host }
// With t.pc.image ({ mb, label }): the files in a HydraFS image instead, obj/pc/NAME.img, which the PC tool serves
// as it does a folder (pc/lib/pcfs.js); what's written to it in the test is stamped the same.  OUT: { dir: the
// image file, image: the same, host }
function pcFolder(t, opt) {
  const dir = path.join(ROOT, 'obj', 'pc', t.name), when = new Date(2026, 9, 3, 15, 4, 5);
  fs.rmSync(dir, { recursive: true, force: true });
  const files = t.pc.drives ? Object.fromEntries(Object.entries(t.pc.drives).flatMap(([l, fs]) => Object.entries(fs).map(([n, d]) => [l + '/' + n, d]))) :
    typeof t.pc.files === 'function' ? t.pc.files() : t.pc.files || {};
  if (t.pc.image) {
    const img = dir + '.img';
    fs.mkdirSync(path.dirname(img), { recursive: true });
    const now = Date.UTC(2026, 9, 3, 15, 4, 5) / 1000 - Date.UTC(2000, 0, 1) / 1000;
    hydrafs.setNow(now);
    hydrafs.mkfs(img, t.pc.image.mb || 1, t.pc.image.label || '', undefined, true);
    const v = new hydrafs.Volume(img);
    for (const [n, data] of Object.entries(files)) {
      if (n.endsWith('/')) v.mkdir(n);
      else { if (n.includes('/')) v.mkdir(path.posix.dirname(n)); v.put(n, Buffer.from(typeof data === 'function' ? data() : data)); }
    }
    v.close();
    const host = createPcHost({ dir: img, readOnly: !!t.pc.readOnly, damage: t.pc.damage || [], ninep: t.pc.ninep, now,
      log: opt.verbose ? s => console.log('  [pc] ' + s) : undefined });
    return { dir: img, image: img, host };
  }
  fs.mkdirSync(dir, { recursive: true });
  for (const [n, data] of Object.entries(files)) {
    const f = path.join(dir, n);
    if (n.endsWith('/')) fs.mkdirSync(f, { recursive: true });
    else { fs.mkdirSync(path.dirname(f), { recursive: true }); fs.writeFileSync(f, typeof data === 'function' ? data() : data); }
  }
  const stamp = d => { for (const n of fs.readdirSync(d)) { const f = path.join(d, n); if (fs.statSync(f).isDirectory()) stamp(f); fs.utimesSync(f, when, when); } };
  stamp(dir);
  const drives = t.pc.drives && Object.fromEntries(Object.keys(t.pc.drives).map(l => [l, path.join(dir, l)]));
  const grid = t.pc.grid && t.pc.grid();
  const host = createPcHost({ dir: drives ? undefined : dir, drives, readOnly: !!t.pc.readOnly, damage: t.pc.damage || [], ninep: t.pc.ninep, grid, plain: t.pc.plain,
    log: opt.verbose ? s => console.log('  [pc] ' + s) : undefined });
  return { dir, host, grid };
}

// A test's instrument: the guards' (guardInstrument), a game's test's own (its runner's parts), and its transcript,
// together (each its part of the boot's options, the machine, the judging and a scene's state), and a tool's
// (addInstrument(f): f(t) a part, or null; the game's lineprof.js's)
const extra = [];
function instrument(t) {
  const parts = [...(its ? its.parts(t, image) : []), guardInstrument(t), ...extra.map(f => f(t))].filter(Boolean);
  if (!parts.length && !TRANSCRIPTS) return null;
  const shared = parts.map(p => p.boot && p.boot.sharedWrite).filter(Boolean);   // (Each part's look at a write to a shared bank)
  return {
    boot: Object.assign({}, ...parts.map(p => p.boot), shared.length > 1 ? { sharedWrite: (k, o, v, T, pc, W) => { for (const h of shared) h(k, o, v, T, pc, W); } } : {}),
    attach: mm => parts.forEach(p => p.attach(mm)),
    judge: m => { transcript(t, m); const r = parts.map(p => p.judge(m)); return { failures: r.flatMap(x => x.failures), notes: r.flatMap(x => x.notes) }; },
    state: () => parts.map(p => p.state()), restore: s => parts.forEach((p, i) => p.restore(s[i])),
  };
}

// TRANSCRIPTS=DIR: each test's screen, the bytes the serial line sent as they came, in DIR/NAME.txt (made by the
// judging, after its run): the game's two runs' compared by its sentdiff.js, sentence by sentence
const TRANSCRIPTS = process.env.TRANSCRIPTS || '';
function transcript(t, m) {
  if (!TRANSCRIPTS) return;
  try { fs.mkdirSync(TRANSCRIPTS, { recursive: true }); fs.writeFileSync(path.join(TRANSCRIPTS, t.name + '.txt'), m.out, 'latin1'); }
  catch (e) { console.error('TRANSCRIPTS: ' + t.name + ': ' + e.message); }
}

// The guards (sim/lib/guards.js: the bank window's code, the hub's header's stores and loads, the swap stack, the C
// stack), every test's: GUARDS=0 none; GUARDS=note each hit noted, none stopping the run (each a failure still), and
// after the tests all of them (obj/guards/NAME.json each); else (the default) the first new hit stops the machine
// there.  The guard is the machine's m.guard too (a test's check: its hits)
const GUARDS = process.env.GUARDS || '1';
const guardDir = path.join(ROOT, 'obj', 'guards');
function guardInstrument(t) {
  if (GUARDS === '0') return null;
  const g = guards.createGuard({ mode: GUARDS === 'note' ? 'note' : 'stop', expect: t.guards, clib: t.clib });   // (t.guards: a test of them;
                                                              //   t.clib: which build of a program linked two ways it runs)
  const judge = m => {
    const r = g.judge(m);
    if (GUARDS === 'note') try { fs.mkdirSync(guardDir, { recursive: true }); fs.writeFileSync(path.join(guardDir, t.name + '.json'), JSON.stringify(g.hits())); } catch (e) { /* (No summary) */ }
    return r;
  };
  return { boot: { guard: g }, attach: mm => { g.attach(mm); mm.guard = g; }, judge, state: () => g.state(), restore: s => g.restore(s) };
}

// After the tests (GUARDS=note): every guard's hit, the tests' together
function guardSummary(list) {
  const all = new Map();
  for (const t of list) {
    let h = [];
    try { h = JSON.parse(fs.readFileSync(path.join(guardDir, t.name + '.json'), 'utf8')); } catch (e) { continue; }
    for (const e of h) { const a = all.get(e.key) || { e, tests: [] }; a.tests.push(t.name); all.set(e.key, a); }
  }
  console.log('guards: ' + all.size + ' hit(s) over ' + list.length + ' tests');
  for (const { e, tests } of [...all.values()].sort((x, y) => x.e.key.localeCompare(y.e.key)))
    console.log('  ' + (e.known ? '(known: ' + e.known + ') ' : '') + e.text.replace(/ at cycle \d+$/, '') + ': ' + tests.length + ' test(s), ' + tests.slice(0, 6).join(', ') + (tests.length > 6 ? ' ...' : ''));
}
// The games' tests' part of all this, if they're there: their dq0 lines' options, their instruments, scenes and trends
const its = addons.addon.runner ? addons.addon.runner({ tests, bios: () => images.bios(ROOT, images.built(ROOT), defaultBoard()), built: () => images.built(ROOT), board: defaultBoard() }) : null;
const { scenes = null, trend = null, restrict = null } = its || {};
// After the tests: theirs (the hub's writers, the trends), and every guard's hit (GUARDS=note)
function summary(list) {
  if (its) its.summary(list);
  if (GUARDS === 'note') guardSummary(list);
}

runner.setup({ root: ROOT, tests, IRQ_OFF_MAX, image, prompts: require('./lib/prompts.js'), pcFolder, self: __filename, instrument, summary, trend, scenes,
  build: () => require('../build.js').buildBoth({ quiet: true }),
  areas: require('../tests/areas.js'), restrict,              // (--changed's REF: select.js's defaultRef)
  testFiles: Object.assign({ 'base/tests/tests.js': require('../../base/tests/tests.js').tests }, testFiles), testHelpers });

module.exports = { runTest: runner.runTest, image, tests, addInstrument: f => extra.push(f) };   // (First: a test may ask for them as it runs)
if (require.main === module) {
  const argv = process.argv.slice(2), k = argv.indexOf('--tier'), bad = require('../build.js').lastBuildFailed();
  if (bad && !argv.includes('--build')) {             // (The images the last good build's: none tested, 2026-11-06)
    console.error('the last build failed (' + bad + '): build again (node build.js) before testing');
    process.exit(2);
  }
  if (k >= 0) require('./tiers.js').main(argv[k + 1], [...argv.slice(0, k), ...argv.slice(k + 2)]);
  else runner.main(argv);
}
