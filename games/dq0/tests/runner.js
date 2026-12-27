// ****************************************************************************
// runner.js - what HydraOS's test runner (hydra-os/sim/test.js) does with Dingus Quest Zero's tests (dq0...), and with
// no other: what watches the machine as each runs, its dq0 lines' options, the scenes, the trends, and what's said after them
// all.  (hydra-os/tools/addon.js: runner; until December 2026 it was in sim/test.js itself.)
//
// The hub writers' check (lib/hubown.js: hub.h's owners' table) in every dq0 test: a write to the hub's banks by a
// task its region doesn't allow, and not known (the table's moves), fails the test.  HUBOWN=1: each test's every
// violation said, known or not, and a summary of them all after the tests (grouped by the move that's to end them);
// HUBOWN=0: no check.  And in every dq0 test (HUBOWN=0 too), nothing told twice in one answer, nor a chunk's door or
// trap made twice (lib/dq0.js's dq0Check); and what happened recorded, the hub's events, replies and state a line at a
// time (lib/dq0meaning.js: m.dq0, for the tests' meaning checks, dq0Turns); and the invariants held after every line
// (lib/dq0inv.js: each thing in one place, the hands', a hoard's room, the dead post nothing, nobody on the rock, no
// sentence four times in a reply, no unseen denizen named ...: a broken one fails the test, one on data/invknown.txt a
// note; INV=0 none).
// The window copies in every dq0 test (lib/winargs.js: the UI's hub_mem given both its addresses in the bank
// window, its caller's own byte there, fails the test).  WINARGS=0: none; WINARGS=all: the maker's and the referee's
// bread and bwrite too (some 13% slower).
// RULES=NAME (null ...): the dq0 tests run with that ruleset's referee (games/dq0/RULESETS.md: dq0 -r NAME added to
// each dq0 line typed), and with no test named, those that are meaning checks (meaning: true: their checks what
// happened, not its words) are the ones run (of --near's, or --changed's, with them).
// SCREEN=1, DQ0_ROLLS=N, HUBTRACE=..., DQ0DUMP=DIR: below.
//
// OUT: runner(o) (o: { tests: the tests, changed here; bios(), built(), board: the images' }) -> { parts(t, image): the
// test's instruments' parts; summary(list); restrict(list); trend(t, what, value); scenes(t, tm, prom, opt) }
'use strict';
const fs = require('fs');
const path = require('path');
const { OS } = require('../../where.js');
const { dq0Check } = require('./lib/dq0.js');
const hubown = require('./lib/hubown.js');
const winargs = require('./lib/winargs.js');
const trends = require('./lib/trends.js');
const scenes = require('./lib/scenes.js');
const dq0meaning = require('./lib/dq0meaning.js');
const dq0inv = require('./lib/dq0inv.js');
const screen = require('./lib/screen.js');

// HUBTRACE=f1,f2[:len],...: each write to those hub fields (hubgen's offsets, struct hub's, its bank 0) logged with
// its cycle, task, PC, the return address atop its stack (a memcpy's caller) and its swapped part (the zero page's
// swapped, $24, or HUBTRACE_SW's), to obj/hubtrace/NAME.txt; HUBTRACE_WIN=FROM,TO,TASK each write to any shared bank in
// those cycles by that task (-1 any) too.  A debugging aid, sim/test.js --one NAME (lock2's, 2026-11-25: who writes
// what, when; it found lock1's "unseen" late writes of the bodies the world's part scene's, a test's scene's own)
function hubTrace(t, M, key0) {
  const spec = process.env.HUBTRACE;
  if (!spec) return null;
  const H = require('../hubgen.js').load(), at = new Map();
  for (const f of spec.split(',')) { const [n, l] = f.split(':'); const o = H.off('hub', n); for (let i = 0; i < (+l || 1); i++) at.set(o + i, n + (i ? '+' + i : '')); }
  let m = null; const out = [], win = process.env.HUBTRACE_WIN ? process.env.HUBTRACE_WIN.split(',').map(Number) : null;
  return { attach: mm => { m = mm; }, hook: (k, o, v, T, pc, W) => {
    if (win && m && m.cpu.cyc >= win[0] && m.cpu.cyc < win[1] && (win[2] < 0 || T === win[2])) out.push(m.cpu.cyc + ' T' + T + ' ' + W.toString(16) + ':' + pc.toString(16) + ' k' + k + ' @' + o + '=' + v + ' sw ' + m.taskRam[T][0x24]);
    if (k !== key0() || !at.has(o)) return;
    out.push((m ? m.cpu.cyc : 0) + ' T' + T + ' ' + W.toString(16) + ':' + pc.toString(16) + ' ' + at.get(o) + '=' + v + ' ret ' + ((r => (r[0x100 + ((m.cpu.S + 1) & 0xFF)] | r[0x100 + ((m.cpu.S + 2) & 0xFF)] << 8) - 2)(m.taskRam[T])).toString(16) + ' sw ' + m.taskRam[T][+(process.env.HUBTRACE_SW || 0x24)]);
  }, flush: () => { fs.mkdirSync(path.join(OS, 'obj', 'hubtrace'), { recursive: true }); fs.writeFileSync(path.join(OS, 'obj', 'hubtrace', t.name + '.txt'), out.join('\n')); }, out };
}

// The hub writers' check, a dq0 test's (HUBOWN=0: none): its violations each in obj/hubown/NAME.json, for the summary
const HUBOWN = process.env.HUBOWN || '';
const hubDir = path.join(OS, 'obj', 'hubown');
function dq0Instrument(t) {
  if (!/^dq0/.test(t.name)) return null;
  const r = dq0meaning.createRecorder(), on = mm => { r.attach(mm); mm.dq0 = r; };   // (What happened: m.dq0, lib/dq0.js's dq0Turns)
  const inv = m => dq0inv.check(t.name, m);              // (The invariants: lib/dq0inv.js)
  if (HUBOWN === '0') return { boot: { sharedWrite: r.hook }, attach: on, judge: m => { const v = inv(m); return { failures: [...dq0Check(t.name, m), ...v.failures], notes: v.notes }; },
    state: () => ({ r: r.state() }), restore: s => r.restore(s.r) };   // (A scene's: lib/scenes.js)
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

// DQ0DUMP=DIR: what happened, m.dq0's games, in DIR/NAME.json: two layouts' compared, the first record where a game parts
function dumped(t, m) {
  if (process.env.DQ0DUMP && m.dq0) try {
    fs.mkdirSync(process.env.DQ0DUMP, { recursive: true });
    fs.writeFileSync(path.join(process.env.DQ0DUMP, t.name + '.json'), JSON.stringify({ lines: m.dq0.lines, games: m.dq0.games.map(g =>
      ({ events: g.events, dens: g.dens, intents: g.intents, replies: g.replies, snaps: g.snaps })) }));
  } catch (e) { console.error('DQ0DUMP: ' + t.name + ': ' + e.message); }
}

// A test's instruments' parts (sim/test.js's instrument: the screen's, if it's played there; the hub's; its window
// copies').  image: the test's image, made
function parts(t, image) {
  const hub = dq0Instrument(t);
  if (hub) { const judge = hub.judge; hub.judge = m => { dumped(t, m); return judge(m); }; }
  return [t.onScreen ? screen.createScreen(image(t)) : null, hub, winargs.createCheck(t.name)].filter(Boolean);
}

// After the tests (HUBOWN=1): every violation seen, the tests' together, by the move that's to end it (NEW: none),
// and the table's known ones none of the tests showed.  And always: the trends that rose, the D17 targets' measures
// past 90% of them (lib/trends.js), this run's
function summary(list) {
  trends.summary(list.map(t => t.name));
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

function runner({ tests, bios, built, board }) {
  // Each dq0 line test t types (its input's, after a prompt), with option more
  function typedWith(t, more) {
    const d = Object.getOwnPropertyDescriptor(t, 'machine');
    Object.defineProperty(t, 'machine', { configurable: true, enumerable: true, get() {
      const m = d ? (d.get ? d.get.call(this) : d.value) : {};
      if (typeof m.input !== 'string') return m;
      return Object.assign({}, m, { input: m.input.replace(/(\u0101dq0(?: [^\r]*)?)\r/g, '$1 ' + more + '\r') });
    } });
  }
  // RULES=NAME: each dq0 test's machine with dq0 -r NAME typed (its input's dq0 lines, after a prompt), and the list
  // to run, if none's named, the meaning checks
  const RULES = process.env.RULES || '';
  if (RULES) for (const t of tests) if (/^dq0/.test(t.name)) typedWith(t, '-r ' + RULES);

  // Every dq0 test's dq0 lines with -a (games/dq0: a long task goes on at every soft question, "Keep walking?", unasked:
  // slice 4.0's questions only in the tests about them, those with asks: true), so a test's next line isn't taken for
  // an answer
  for (const t of tests) if (/^dq0/.test(t.name) && !t.asks) typedWith(t, '-a');
  // And with -I (no engage initiative test, nor a grope's test while engaged: HOUSE.md's, the user's way to keep the
  // tests' fights' dice as they were), but in the tests of them, those with initiative: true
  for (const t of tests) if (/^dq0/.test(t.name) && !t.initiative) typedWith(t, '-I');
  // And with -J (the reach in one lump, untold: the tests' games as they were before its steps, 2026-11-02), but in the
  // tests of them, those with reach: true (the soak plays them)
  for (const t of tests) if (/^dq0/.test(t.name) && !t.reach) typedWith(t, '-J');
  // And with -N (the character's bearings never tested, as one that knows north's: slice 4.2's, the tests' compass words
  // going where they went), but in the tests of them, those with bearings: true
  for (const t of tests) if (/^dq0/.test(t.name) && !t.bearings) typedWith(t, '-N');
  // And with -K (the kit as it was before the outfits, the denizens with none of theirs: the tests' kit, their dice as
  // they were, 2026-10-27), but in the tests of the outfits, those with outfit: true
  for (const t of tests) if (/^dq0/.test(t.name) && !t.outfit) typedWith(t, '-K');
  // And with -F (the outfit as it's drawn, unfitted to the character's strength: HOUSE.md's an outfit that fits, 2026-11-03: their
  // games as they were), but in the tests of it, those with fit: true (the soak plays it)
  for (const t of tests) if (/^dq0/.test(t.name) && !t.fit) typedWith(t, '-F');
  // And with -E (the game begins at dusk, not at its seed's hour: 2026-11-03, the user's "vary by game": their games as they were), but
  // in the tests of it, those with hours: true (the soak plays it)
  for (const t of tests) if (/^dq0/.test(t.name) && !t.hours) typedWith(t, '-E');
  // SCREEN=1: the dq0 tests played on the Vera X, at its keyboard, its mouse moving (lib/screen.js), those that can be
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
                                                                               //   too: lib/trends.js)

  return { parts, summary, restrict: meaningOf, trend: (t, what, v) => trends.trend(t, what, v),
    scenes: (t, tm, prom, opt) => scenes.of(t, tm, prom, opt, bios(), built(), board) };
}

module.exports = { runner };
