// ****************************************************************************
// tests.js - the tests sim/test.js runs, in order: the index of the suites (suites/: the system's, the languages',
// the sound's, the screen's ...), their helpers in lib/ (common.js); then the games', if they're there (tools/addon.js:
// ../../games/dq0/tests/tests.js).  Each boots a paged ROM of the system's modules and its own (tests/mod), with one of them as init, and runs till init says "NAME: PASS" or "NAME: FAIL" (or the cycles run
// out).  A test module's lines are "ok - ..." or "not ok - ..." (tests/mod/testlib.inc).
//
//   name, what       the test
//   init             the module started as init (a test module, or the system's init)
//   modules          more modules for the image (the system's are always there, but those in without)
//   without          system modules left out (a test that owns the serial port itself, or needs its driver as
//                    task F)
//   cycles           at most this many (3.58 MHz: 3579545 a second; twice as many on a 2.0A board, at 7.16)
//   expect           lines the output must have (for a test without "PASS")
//   machine          the emulator's options for it (sim/lib/machine.js): faults, keys typed (input), modules
//   send             { after: a mark, bytes: [...] }: the PC sends them, back to back, when the mark is out
//   pc               { files, readOnly, damage, drives }: a folder at /pc, the emulator the PC tool (sim/test.js: pcFolder);
//                    check(m) has it as m.pc ({ dir, host })
//   budgets          [{ what, from, to, minus, per, max }]: the cycles between two marks (less those between the
//                    two marks in minus, a baseline), divided by per, at most max (a number, or a function of the
//                    build's and the machine's options: { acia, board, clock: 1, or 2 on a 2.0A board })
//   check(m, out)    more checks on the machine afterwards: gives a list of failures
//   start(m)         the machine as it's made, before it runs (to listen to its sound, say)
//   guards           [kinds]: a test of the emulator's guards (sim/lib/guards.js): the kinds it makes fire on
//                    purpose (fetch, store, swap, stack), each wanted, noted not failed
// Every test also checks the longest IRQs-off stretch after the boot (IRQ_OFF_MAX).
'use strict';
const { IRQ_OFF_MAX, sdcardOf } = require('./lib/common.js');
const { addon } = require('../tools/addon.js');

// The suites, in their order (sim/test.js runs them so; the selector, ../../base/sim/select.js, reads each as a tests file:
// files, its path from the repository's top -> the tests it makes; helpers, the modules whose helpers they use)
const SUITES = [
  'suites/system.js',
  'suites/files.js',
  'suites/holes.js',
  'suites/folders.js',
  'suites/utils.js',
  'suites/fatwrite.js',
  'suites/setup.js',
  'suites/fm.js',
  'suites/sheet.js',
  'suites/limits.js',
  'suites/options.js',
  'suites/replace.js',
  'suites/clib.js',
  'suites/shells.js',
  'suites/forth.js',
  'suites/basic.js',
  'suites/hylang.js',
  'suites/native.js',
  'suites/numbers.js',
  'suites/sound.js',
  'suites/pc.js',
  'suites/hybase.js',
  'suites/hybase-write.js',
  'suites/hybase-cut.js',
  'suites/hybase-packed.js',
  'suites/hybase-trans.js',
  'suites/hybase-links.js',
  'suites/hybase-tools.js',
  'suites/screen.js',
  'suites/events.js'
];
const files = {}, tests = [];
for (const f of SUITES) { const list = require('./' + f).tests; files['hydra-os/tests/' + f] = list; tests.push(...list); }
const its = addon.tests || { files: {}, helpers: [] };
for (const [f, list] of Object.entries(its.files)) { files[f] = list; tests.push(...list); }

module.exports = { IRQ_OFF_MAX, tests, files, helpers: ['base/tests/lib/cards.js', 'hydra-os/tests/lib/common.js', ...its.helpers] };

// The tests that run a sample, or play a song of the SD card's: its image in SD device 0
for (const t of tests) if (t.sdcard) sdcardOf(t);
