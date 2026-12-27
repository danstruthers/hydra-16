#!/usr/bin/env node
// ****************************************************************************
// test.js - HydraOS's regression tests (tests/tests.js), and the base's before them: the base's runner
// (../../base/sim/test.js: its options, -v, -j N, --seed, --build, --dl, --modules, are there) with HydraOS's images (its
// modules/rom.txt's modules, less a test's without, and the test's own; the ROM disk), its PC folders (/pc: a test's
// pc), the danlang emulator (sim/dl) and its build; and the hub writers' check (sim/lib/hubown.js: hub.h's owners'
// table) in every Dingus Quest Zero test (dq0...): a write to the hub's banks by a task its region doesn't allow, and
// not known (the table's moves), fails the test.  HUBOWN=1: each test's every violation said, known or not, and a
// summary of them all after the tests (grouped by the move that's to end them); HUBOWN=0: no check.  And in every dq0
// test (HUBOWN=0 too), nothing told twice in one answer, nor a chunk's door or trap made twice (tests.js's dq0Check);
// and what happened recorded, the hub's events, replies and state a line at a time (sim/lib/dq0meaning.js: m.dq0, for
// the tests' meaning checks, tests.js's dq0Turns); and the invariants held after every line (sim/lib/dq0inv.js: each
// thing in one place, the hands', a hoard's room, the dead post nothing, nobody on the rock, no sentence four times in a
// reply, no unseen denizen named ...: a broken one fails the test, one on tests/dq0/invknown.txt a note; INV=0 none).
// The guards in every test (sim/lib/guards.js: an instruction fetched from the bank window with no code there, a write
// or a read that names the hub's header with another bank there, the swap stack and the C stack past their room): the
// first hit stops the machine, and fails the test.  GUARDS=0: none; GUARDS=note: each hit noted, none stopping the
// run, and all of them after the tests.
// The window copies in every dq0 test (sim/lib/winargs.js: the UI's hub_mem given both its addresses in the bank
// window, its caller's own byte there, fails the test).  WINARGS=0: none; WINARGS=all: the maker's and the referee's
// bread and bwrite too (some 13% slower).  HYDRA_BANKFILL=0xNN: each bank's bytes that byte as it's first reached (the
// sim's own 0s otherwise; the board's RAM comes up random: ../base/sim/lib/machine.js's bankFill), a byte read before
// it's written shown up, as a hub bank's bytes past the hub's struct (winbyte's survey, 2026-12-16).
// RULES=NAME (null ...): the dq0 tests run with that ruleset's referee (games/dq0/RULESETS.md: dq0 -r NAME added to
// each dq0 line typed), and with no test named, those that are meaning checks (tests.js's meaning: true: their checks
// what happened, not its words) are the ones run (of --near's, or --changed's, with them).
// The tests a change can affect (--changed [REF], --near AREA, --list: the base's runner's, ../base/sim/select.js, with
// tests/areas.js's table), and the tiers of checks (--tier report|lead: sim/tiers.js, tests/TESTING.md).
//
// Usage: [GUARDS=0|note] [HUBOWN=0|1] [WINARGS=0|all] [HYDRA_BANKFILL=0xNN] [RULES=NAME] [HYDRA_MODULES=N] node sim/test.js [NAME ...] [--changed [REF]] [--near AREA,...]
//          [--list] [--build] [-v] [--seed N] [-j N] [--dl] [--modules N]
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
const romfs = require('../../base/tools/romfs.js');
const { readManifest, hwtest } = require('../build.js');
const { tests, files: testFiles, helpers: testHelpers, IRQ_OFF_MAX, dq0Check } = require('../tests/tests.js');
const hubown = require('./lib/hubown.js');
const guards = require('./lib/guards.js');
const winargs = require('./lib/winargs.js');
const trends = require('../tests/lib/trends.js');
const scenes = require('./lib/scenes.js');
const crypto = require('crypto');
const dq0meaning = require('./lib/dq0meaning.js');
const dq0inv = require('./lib/dq0inv.js');
const screen = require('./lib/screen.js');

const ROOT = path.join(__dirname, '..');
const bin = (dir, n) => fs.readFileSync(path.join(ROOT, 'obj', dir, n + '.bin'));

// A test's image (t.rom(image): its own changes to it, a copy's, after it's made or kept: dq0romstale's)
function image(t) {
  const img = imageOf(t);
  return t.rom ? t.rom(Buffer.from(img)) : img;
}
function imageOf(t) {
  const sys = readManifest(path.join(ROOT, 'modules', 'rom.txt')).modules.filter(n => !(t.without || []).includes(n));
  const own = [...(t.modules || [])];
  if (!sys.includes(t.init) && !own.includes(t.init)) own.unshift(t.init);
  const own_ = n => {                                     // (A test's, the SDK's, HydraOS's; or the base's: a test
    const d = ['tests', 'samples', 'modules'].find(d => fs.existsSync(path.join(ROOT, 'obj', d, n + '.bin')));   //   module, a module
    if (d) return bin(d, n);
    const b = ['tests', 'samples', 'modules'].find(d => fs.existsSync(path.join(ROOT, '..', 'base', 'obj', d, n + '.bin')));
    return fs.readFileSync(path.join(ROOT, '..', 'base', 'obj', b || 'modules', n + '.bin'));
  };
  const mods = [...sys.map(n => ({ file: n, data: bin('modules', n) })), ...own.map(n => ({ file: n, data: own_(n) }))];
  const hw = hwtest(), rf = romfs.manifest(path.join(ROOT, 'romfs', 'romfs.txt')).map(f => t.onScreen && f.path === screen.SHELL.path ? screen.SHELL : f);
  const h = crypto.createHash('sha1').update(imageTools()).update(JSON.stringify([t.init, mods.map(x => [x.file, x.data.length]), rf.map(f => [f.path, f.data.length]), hw ? hw.length : -1]));
  for (const x of [...mods.map(x => x.data), ...(hw ? [hw] : []), ...rf.map(f => f.data)]) h.update(x);
  const file = path.join(ROOT, 'obj', 'imgcache', h.digest('hex') + '.bin');
  if (fs.existsSync(file)) { hydrafs.setNow(0); return fs.readFileSync(file); }   // (As the ROM disk's making leaves hydrafs: its stamps 0)
  const img = romimg.build({ modules: mods, init: t.init, hwtest: hw, romfs: rf }).image;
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
    'modules/rom.txt']
    .map(f => fs.readFileSync(path.join(ROOT, f), 'latin1')).join('\0')).digest('hex'));
}

// A test's PC folder (t.pc: { files: { name: text or bytes (or a function giving them), 'dir/': '' } (or a function
// giving that), readOnly, damage, ninep: the 9P bridge's options, if the test has one, drives: { letter: files }
// in place of files: a folder for each, served as the PC tool's --drives serves the PC's drives, grid: a function giving
// /grid's options ({ dial }: tests/gridhost.js's hosts) }), made afresh in
// obj/pc/NAME, its files stamped 2026-10-03 15:04:05; and the PC tool for it (sim/lib/pchost.js).  OUT: { dir, host }
// With t.pc.image ({ mb, label }): the files in a HydraFS image instead, obj/pc/NAME.img, which the PC tool serves
// as it does a folder (sim/tools/pcfs.js); what's written to it in the test is stamped the same.  OUT: { dir: the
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
  const host = createPcHost({ dir: drives ? undefined : dir, drives, readOnly: !!t.pc.readOnly, damage: t.pc.damage || [], ninep: t.pc.ninep, grid,
    log: opt.verbose ? s => console.log('  [pc] ' + s) : undefined });
  return { dir, host, grid };
}

// A test's instrument: the guards' (guardInstrument), a dq0 test's own (dq0Instrument), its window copies'
// (sim/lib/winargs.js), and its transcript, together
// (each its part of the boot's options, the machine, the judging and a scene's state), and a tool's (addInstrument(f):
// f(t) a part, or null; sim/tools/lineprof.js's)
const extra = [];
function instrument(t) {
  const parts = [t.onScreen ? screen.createScreen(image(t)) : null, dq0Instrument(t), guardInstrument(t), winargs.createCheck(t.name), ...extra.map(f => f(t))].filter(Boolean);
  if (!parts.length && !TRANSCRIPTS) return null;
  const shared = parts.map(p => p.boot && p.boot.sharedWrite).filter(Boolean);   // (Each part's look at a write to the hub's banks)
  return {
    boot: Object.assign({}, ...parts.map(p => p.boot), shared.length > 1 ? { sharedWrite: (k, o, v, T, pc, W) => { for (const h of shared) h(k, o, v, T, pc, W); } } : {}),
    attach: mm => parts.forEach(p => p.attach(mm)),
    judge: m => { transcript(t, m); const r = parts.map(p => p.judge(m)); return { failures: r.flatMap(x => x.failures), notes: r.flatMap(x => x.notes) }; },
    state: () => parts.map(p => p.state()), restore: s => parts.forEach((p, i) => p.restore(s[i])),
  };
}

// TRANSCRIPTS=DIR: each test's screen, the bytes the serial line sent as they came, in DIR/NAME.txt (made by the
// judging, after its run): two runs' compared by sim/tools/sentdiff.js, sentence by sentence, the known noise marked
// (tests/noise.txt)
const TRANSCRIPTS = process.env.TRANSCRIPTS || '';
function transcript(t, m) {
  if (process.env.DQ0DUMP && m.dq0) try {                // (DQ0DUMP=DIR: what happened, m.dq0's games, in DIR/NAME.json: two
    fs.mkdirSync(process.env.DQ0DUMP, { recursive: true });   //   layouts' compared, the first record where a game parts)
    fs.writeFileSync(path.join(process.env.DQ0DUMP, t.name + '.json'), JSON.stringify({ lines: m.dq0.lines, games: m.dq0.games.map(g =>
      ({ events: g.events, dens: g.dens, intents: g.intents, replies: g.replies, snaps: g.snaps })) }));
  } catch (e) { console.error('DQ0DUMP: ' + t.name + ': ' + e.message); }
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
  const g = guards.createGuard({ mode: GUARDS === 'note' ? 'note' : 'stop', expect: t.guards });   // (t.guards: a test of them)
  const judge = m => {
    const r = g.judge(m);
    if (GUARDS === 'note') try { fs.mkdirSync(guardDir, { recursive: true }); fs.writeFileSync(path.join(guardDir, t.name + '.json'), JSON.stringify(g.hits())); } catch (e) { /* (No summary) */ }
    return r;
  };
  return { boot: { guard: g }, attach: mm => { g.attach(mm); mm.guard = g; }, judge, state: () => g.state(), restore: s => g.restore(s) };
}

// HUBTRACE=f1,f2[:len],...: each write to those hub fields (hubgen's offsets, struct hub's, its bank 0) logged with
// its cycle, task, PC, the return address atop its stack (a memcpy's caller) and its swapped part (the zero page's
// swapped, $24, or HUBTRACE_SW's), to obj/hubtrace/NAME.txt; HUBTRACE_WIN=FROM,TO,TASK each write to any shared bank in
// those cycles by that task (-1 any) too.  A debugging aid, sim/test.js --one NAME (lock2's, 2026-11-25: who writes
// what, when; it found lock1's "unseen" late writes of the bodies the world's part scene's, a test's scene's own)
function hubTrace(t, M, key0) {
  const spec = process.env.HUBTRACE;
  if (!spec) return null;
  const H = require('../games/dq0/hubgen.js').load(), at = new Map();
  for (const f of spec.split(',')) { const [n, l] = f.split(':'); const o = H.off('hub', n); for (let i = 0; i < (+l || 1); i++) at.set(o + i, n + (i ? '+' + i : '')); }
  let m = null; const out = [], win = process.env.HUBTRACE_WIN ? process.env.HUBTRACE_WIN.split(',').map(Number) : null;
  return { attach: mm => { m = mm; }, hook: (k, o, v, T, pc, W) => {
    if (win && m && m.cpu.cyc >= win[0] && m.cpu.cyc < win[1] && (win[2] < 0 || T === win[2])) out.push(m.cpu.cyc + ' T' + T + ' ' + W.toString(16) + ':' + pc.toString(16) + ' k' + k + ' @' + o + '=' + v + ' sw ' + m.taskRam[T][0x24]);
    if (k !== key0() || !at.has(o)) return;
    out.push((m ? m.cpu.cyc : 0) + ' T' + T + ' ' + W.toString(16) + ':' + pc.toString(16) + ' ' + at.get(o) + '=' + v + ' ret ' + ((r => (r[0x100 + ((m.cpu.S + 1) & 0xFF)] | r[0x100 + ((m.cpu.S + 2) & 0xFF)] << 8) - 2)(m.taskRam[T])).toString(16) + ' sw ' + m.taskRam[T][+(process.env.HUBTRACE_SW || 0x24)]);
  }, flush: () => { fs.mkdirSync(path.join(ROOT, 'obj', 'hubtrace'), { recursive: true }); fs.writeFileSync(path.join(ROOT, 'obj', 'hubtrace', t.name + '.txt'), out.join('\n')); }, out };
}

// The hub writers' check, a dq0 test's (HUBOWN=0: none): its violations each in obj/hubown/NAME.json, for the summary
const HUBOWN = process.env.HUBOWN || '';
const hubDir = path.join(ROOT, 'obj', 'hubown');
function dq0Instrument(t) {
  if (!/^dq0/.test(t.name)) return null;
  const r = dq0meaning.createRecorder(), on = mm => { r.attach(mm); mm.dq0 = r; };   // (What happened: m.dq0, tests.js's dq0Turns)
  const inv = m => dq0inv.check(t.name, m);              // (The invariants: sim/lib/dq0inv.js)
  if (HUBOWN === '0') return { boot: { sharedWrite: r.hook }, attach: on, judge: m => { const v = inv(m); return { failures: [...dq0Check(t.name, m), ...v.failures], notes: v.notes }; },
    state: () => ({ r: r.state() }), restore: s => r.restore(s.r) };   // (A scene's: sim/lib/scenes.js)
  const M = hubown.map(), c = hubown.createCheck(M);
  const tr = hubTrace(t, M, () => c.state().key0);
  if (tr) { const h0 = c.hook, a0 = c.attach; c.hook = (k, o, v, T, pc, W) => { tr.hook(k, o, v, T, pc, W); h0(k, o, v, T, pc, W); }; c.attach = mm => { tr.attach(mm); a0(mm); }; }
  return { boot: { sharedWrite: (k, o, v, T, pc, W) => { c.hook(k, o, v, T, pc, W); r.hook(k, o, v, T); } }, attach: mm => { c.attach(mm); on(mm); },
    state: () => ({ r: r.state(), c: c.state() }), restore: s => { r.restore(s.r); c.restore(s.c); }, judge: m => {
    if (tr) tr.flush();
    const r = c.result(), { known, fresh } = hubown.judge(r), v = inv(m), notes = [...v.notes], failures = [...fresh.map(e => 'hub: ' + hubown.line(e)), ...dq0Check(t.name, m), ...v.failures];
    try { fs.mkdirSync(hubDir, { recursive: true }); fs.writeFileSync(path.join(hubDir, t.name + '.json'), JSON.stringify(r)); } catch (e) { /* (No summary) */ }
    if (!r.found) return { failures, notes: ['hub writers: no hub made'] };
    const moves = [...new Set(known.map(e => e.known))].sort();
    notes.push('hub writers: ' + r.writes + ' writes checked, ' + known.length + ' known violation(s)' + (moves.length ? ' (moves ' + moves.join(', ') + ')' : '') +
      ', ' + fresh.length + ' new' + (r.stray.length ? '; ' + r.stray.map(e => e.count + ' by ' + e.task).join(', ') + ' (no role)' : ''));
    if (HUBOWN === '1') for (const e of known) notes.push('  ' + hubown.line(e));
    return { failures, notes };
  } };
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
// After the tests (HUBOWN=1): every violation seen, the tests' together, by the move that's to end it (NEW: none),
// and the table's known ones none of the tests showed.  And always: the trends that rose, the D17 targets' measures
// past 90% of them (tests/lib/trends.js), this run's
function summary(list) {
  trends.summary(list.map(t => t.name));
  if (GUARDS === 'note') guardSummary(list);
  if (HUBOWN !== '1') return;
  const all = new Map();
  for (const t of list) {
    let r = null;
    try { r = JSON.parse(fs.readFileSync(path.join(hubDir, t.name + '.json'), 'utf8')); } catch (e) { continue; }
    for (const e of r.regions) {
      const k = e.line + ' ' + e.region.replace(/\[\d+\]/g, '[*]') + ' ' + e.writer, a = all.get(k);
      if (a) { a.count += e.count; a.tests.add(t.name); if (!a.pcs.includes(e.pc)) a.pcs.push(e.pc); }
      else all.set(k, Object.assign({}, e, { region: e.region.replace(/\[\d+\]/g, '[*]'), tests: new Set([t.name]), pcs: [e.pc] }));
    }
  }
  const by = new Map();
  for (const e of all.values()) { const k = e.known || 'NEW'; if (!by.has(k)) by.set(k, []); by.get(k).push(e); }
  console.log('hub writers: ' + all.size + ' violation(s) over ' + list.filter(t => /^dq0/.test(t.name)).length + ' dq0 tests');
  for (const k of [...by.keys()].sort()) {
    console.log('  ' + (k === 'NEW' ? 'NEW (not in hub.h\'s table)' : 'move ' + k) + ':');
    for (const e of by.get(k).sort((x, y) => x.line - y.line || x.writer.localeCompare(y.writer)))
      console.log('    ' + e.region + ' (' + e.owner + '\'s) by the ' + e.writer + ': ' + e.count + ' writes in ' + e.tests.size +
        ' test(s), at ' + e.pcs.slice(0, 4).join(', ') + (e.pcs.length > 4 ? ' ...' : ''));
  }
  const seen = new Set([...all.values()].map(e => e.line + ' ' + e.writer));
  const idle = hubown.table().flatMap(l => l.known.filter(k => !seen.has(l.line + ' ' + k.task)).map(k => l.region + ' by the ' + k.task + ' (move ' + k.move + ')'));
  if (idle.length) console.log('  known, but none of these tests wrote it: ' + idle.join('; '));
}

// RULES=NAME: each dq0 test's machine with dq0 -r NAME typed (its input's dq0 lines, after a prompt), and the list
// to run, if none's named, the meaning checks
const RULES = process.env.RULES || '';
function rulesOf(t) {
  const d = Object.getOwnPropertyDescriptor(t, 'machine');
  Object.defineProperty(t, 'machine', { configurable: true, enumerable: true, get() {
    const m = d ? (d.get ? d.get.call(this) : d.value) : {};
    if (typeof m.input !== 'string') return m;
    return Object.assign({}, m, { input: m.input.replace(/(\u0101dq0(?: [^\r]*)?)\r/g, '$1 -r ' + RULES + '\r') });
  } });
}
if (RULES) for (const t of tests) if (/^dq0/.test(t.name)) rulesOf(t);

// Every dq0 test's dq0 lines with -a (games/dq0: a long task goes on at every soft question, "Keep walking?", unasked:
// slice 4.0's questions only in the tests about them, those with asks: true), so a test's next line isn't taken for
// an answer
function asksOf(t) {
  const d = Object.getOwnPropertyDescriptor(t, 'machine');
  Object.defineProperty(t, 'machine', { configurable: true, enumerable: true, get() {
    const m = d ? (d.get ? d.get.call(this) : d.value) : {};
    if (typeof m.input !== 'string') return m;
    return Object.assign({}, m, { input: m.input.replace(/(\u0101dq0(?: [^\r]*)?)\r/g, '$1 -a\r') });
  } });
}
for (const t of tests) if (/^dq0/.test(t.name) && !t.asks) asksOf(t);
// And with -I (no engage initiative test, nor a grope's test while engaged: HOUSE.md's, the user's way to keep the
// tests' fights' dice as they were), but in the tests of them, those with initiative: true
function initiativeOf(t) {
  const d = Object.getOwnPropertyDescriptor(t, 'machine');
  Object.defineProperty(t, 'machine', { configurable: true, enumerable: true, get() {
    const m = d ? (d.get ? d.get.call(this) : d.value) : {};
    if (typeof m.input !== 'string') return m;
    return Object.assign({}, m, { input: m.input.replace(/(\u0101dq0(?: [^\r]*)?)\r/g, '$1 -I\r') });
  } });
}
for (const t of tests) if (/^dq0/.test(t.name) && !t.initiative) initiativeOf(t);
// And with -J (the reach in one lump, untold: the tests' games as they were before its steps, 2026-11-02), but in the
// tests of them, those with reach: true (the soak plays them)
function reachOf(t) {
  const d = Object.getOwnPropertyDescriptor(t, 'machine');
  Object.defineProperty(t, 'machine', { configurable: true, enumerable: true, get() {
    const m = d ? (d.get ? d.get.call(this) : d.value) : {};
    if (typeof m.input !== 'string') return m;
    return Object.assign({}, m, { input: m.input.replace(/(\u0101dq0(?: [^\r]*)?)\r/g, '$1 -J\r') });
  } });
}
for (const t of tests) if (/^dq0/.test(t.name) && !t.reach) reachOf(t);
// And with -N (the character's bearings never tested, as one that knows north's: slice 4.2's, the tests' compass words
// going where they went), but in the tests of them, those with bearings: true
function bearingsOf(t) {
  const d = Object.getOwnPropertyDescriptor(t, 'machine');
  Object.defineProperty(t, 'machine', { configurable: true, enumerable: true, get() {
    const m = d ? (d.get ? d.get.call(this) : d.value) : {};
    if (typeof m.input !== 'string') return m;
    return Object.assign({}, m, { input: m.input.replace(/(\u0101dq0(?: [^\r]*)?)\r/g, '$1 -N\r') });
  } });
}
for (const t of tests) if (/^dq0/.test(t.name) && !t.bearings) bearingsOf(t);
// And with -K (the kit as it was before the outfits, the denizens with none of theirs: the tests' kit, their dice as
// they were, 2026-10-27), but in the tests of the outfits, those with outfit: true
function kitOf(t) {
  const d = Object.getOwnPropertyDescriptor(t, 'machine');
  Object.defineProperty(t, 'machine', { configurable: true, enumerable: true, get() {
    const m = d ? (d.get ? d.get.call(this) : d.value) : {};
    if (typeof m.input !== 'string') return m;
    return Object.assign({}, m, { input: m.input.replace(/(\u0101dq0(?: [^\r]*)?)\r/g, '$1 -K\r') });
  } });
}
for (const t of tests) if (/^dq0/.test(t.name) && !t.outfit) kitOf(t);
// And with -F (the outfit as it's drawn, unfitted to the character's strength: HOUSE.md's an outfit that fits, 2026-11-03: their
// games as they were), but in the tests of it, those with fit: true (the soak plays it)
function fitOf(t) {
  const d = Object.getOwnPropertyDescriptor(t, 'machine');
  Object.defineProperty(t, 'machine', { configurable: true, enumerable: true, get() {
    const m = d ? (d.get ? d.get.call(this) : d.value) : {};
    if (typeof m.input !== 'string') return m;
    return Object.assign({}, m, { input: m.input.replace(/(\u0101dq0(?: [^\r]*)?)\r/g, '$1 -F\r') });
  } });
}
for (const t of tests) if (/^dq0/.test(t.name) && !t.fit) fitOf(t);
// And with -E (the game begins at dusk, not at its seed's hour: 2026-11-03, the user's "vary by game": their games as they were), but
// in the tests of it, those with hours: true (the soak plays it)
function duskOf(t) {
  const d = Object.getOwnPropertyDescriptor(t, 'machine');
  Object.defineProperty(t, 'machine', { configurable: true, enumerable: true, get() {
    const m = d ? (d.get ? d.get.call(this) : d.value) : {};
    if (typeof m.input !== 'string') return m;
    return Object.assign({}, m, { input: m.input.replace(/(\u0101dq0(?: [^\r]*)?)\r/g, '$1 -E\r') });
  } });
}
for (const t of tests) if (/^dq0/.test(t.name) && !t.hours) duskOf(t);
// SCREEN=1: the dq0 tests played on the Vera X, at its keyboard, its mouse moving (sim/lib/screen.js), those that can be
// (screen.why: a reason why not); with no test named, those alone.  A test marked screen: true, always
const SCREEN = process.env.SCREEN === '1';
for (const t of tests) if (t.screen || (SCREEN && /^dq0/.test(t.name) && !screen.why(t))) screen.put(t);
// DQ0_ROLLS=N: every dq0 line typed with -R N (the dice's own offset: the same dungeon, other rolls), to find again
// the rolls a test was written for when the dice change (the dice by who asks, 2026-10-30); a test's own -R kept.
// DQ0_ROLLS=A-B: each dq0 test once more for each N from A to B, named NAME@N (node sim/test.js dq0cmd@1 dq0cmd@2 ...)
// DQ0_ROLL_LINE=K as well: only the test's K'th dq0 line (from 1) given -R N, its others as written (a test of several
// games, each game's rolls found in turn)
function rollsOf(t, n) {
  if (!(+n >= 0 && +n <= 252)) throw new Error('DQ0_ROLLS: an offset 0 to 252 (dq0 -R\'s, rshouse.h\'s DICE_BEGIN: 3 + n a byte)');
  const d = Object.getOwnPropertyDescriptor(t, 'machine'), only = +(process.env.DQ0_ROLL_LINE || 0);
  Object.defineProperty(t, 'machine', { configurable: true, enumerable: true, get() {
    const m = d ? (d.get ? d.get.call(this) : d.value) : {};
    if (typeof m.input !== 'string') return m;
    let k = 0;
    return Object.assign({}, m, { input: m.input.replace(/(ādq0(?: [^\r]*)?)\r/g, (l, c) => (++k, only && k !== only) || / -R \d/.test(c) ? l : c + ' -R ' + n + '\r') });
  } });
  return t;
}
if (/^\d+$/.test(process.env.DQ0_ROLLS || '')) for (const t of tests) if (/^dq0/.test(t.name)) rollsOf(t, process.env.DQ0_ROLLS);
if (/^\d+-\d+$/.test(process.env.DQ0_ROLLS || '')) {
  const [a, b] = process.env.DQ0_ROLLS.split('-').map(Number), more = [];
  for (const t of tests.filter(t => /^dq0/.test(t.name))) for (let n = a; n <= b; n++) {
    const c = Object.defineProperties(Object.create(Object.getPrototypeOf(t)), Object.getOwnPropertyDescriptors(t));
    c.name = t.name + '@' + n;
    more.push(rollsOf(c, n));
  }
  tests.push(...more);
}
// RULES=NAME and no test named: of the list (all, or --near's), the meaning checks (the runner's restrict)
function meaningOf(list) {
  if (SCREEN) list = list.filter(t => t.onScreen);
  if (!RULES) return list;
  if (!tests.some(t => /^dq0/.test(t.name) && t.meaning)) { console.error('RULES=' + RULES + ': no dq0 test is a meaning check (meaning: true)'); process.exit(2); }
  return list.filter(t => /^dq0/.test(t.name) && t.meaning);
}

if (!process.env.TRENDS_RUN) process.env.TRENDS_RUN = String(Date.now());   // (This run's measures, its tests' processes'
                                                                             //   too: tests/lib/trends.js)
runner.setup({ root: ROOT, tests, IRQ_OFF_MAX, image, prompts: require('./lib/prompts.js'), pcFolder, self: __filename, instrument, summary, trend: (t, what, v) => trends.trend(t, what, v),
  scenes: (t, tm, prom, opt) => scenes.of(t, tm, prom, opt, images.bios(ROOT, images.built(ROOT), defaultBoard()), images.built(ROOT), defaultBoard()),
  build: () => require('../build.js').buildBoth({ quiet: true }),
  runDl: (...a) => require('./dl/bridge.js').runDl(...a),
  areas: require('../tests/areas.js'), restrict: meaningOf,   // (--changed's REF: select.js's defaultRef)
  testFiles: Object.assign({ 'base/tests/tests.js': require('../../base/tests/tests.js').tests }, testFiles), testHelpers });

module.exports = { runTest: runner.runTest, runTestDl: runner.runTestDl, image, tests, addInstrument: f => extra.push(f) };   // (First: a test may ask for them as it runs)
if (require.main === module) {
  const argv = process.argv.slice(2), k = argv.indexOf('--tier'), bad = require('../build.js').lastBuildFailed();
  if (bad && !argv.includes('--build')) {             // (The images the last good build's: none tested, 2026-11-06)
    console.error('the last build failed (' + bad + '): build again (node build.js) before testing');
    process.exit(2);
  }
  if (k >= 0) require('./tiers.js').main(argv[k + 1], [...argv.slice(0, k), ...argv.slice(k + 2)]);
  else runner.main(argv);
}
