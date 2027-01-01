// ****************************************************************************
// areas.js - the games' tests' areas, put with HydraOS's (hydra-os/tests/areas.js, by hydra-os/tools/addon.js: tests; what each
// kind of rule means is said there): for sim/test.js's --changed, --near and --list.
//   dq0       Dingus Quest Zero's tests (dq0...): the game, its tasks, its makers, its data, its bank programs
//   hmchar    hmchar's (hmchar...)
//   golddigger  Gold Digger's (gd...: games/golddigger/tests)
//   NEAR's    dq0's finer areas, for --near (a dq0 test's near: [...] too)
// rules: before HydraOS's (the first that matches), HydraOS's folders the game's made of among them; areasOf(t): a
// test's; cases, lines(one), notes(tests, of): the selector's own check's (HydraOS's tiers test)
'use strict';

const rules = [
  // The tests' own files: the suites by entry, their shared helpers by the entries using them; what watches them, all
  ['games/dq0/tests/tests.js', ['dq0', 'hmchar', 'tiers']],
  ['games/dq0/tests/areas.js', ['dq0', 'hmchar', 'tiers']],
  ['games/dq0/tests/runner.js', ['dq0']],
  ['games/dq0/tests/tiers.js', ['none']],                       // (The tiers' steps: --tier's, no test's)
  [/^games\/dq0\/tests\/lib\/(dq0meaning|dq0inv|hubown|hubfacts|scenes|screen|winargs)\.js$/, ['dq0']],
  [/^games\/dq0\/tests\/(?:suites|lib)\/.*\.js$/, ['entries', 'tiers']],
  [/^games\/dq0\/tests\/ram\/([^/]+)\//, ['word:$1']],         // (t_rules: dq0rules)
  ['games/dq0/tests/data/invknown.txt', ['dq0']],               // (The invariants' known list: lib/dq0inv.js's)
  ['games/dq0/tests/data/', ['word:LOOKS_REF']],
  ['games/dq0/tests/noise.txt', ['none']],                      // (The transcripts' known noise: tools/sentdiff.js's, no test's)
  ['games/dq0/tests/trends.json', ['dq0']],                     // (The trends kept: the dq0 tests' measures, lib/trends.js)
  // What's in the ROM, what HydraOS builds of this folder: every test's
  ['games/hydraos.js', ['*']],
  ['games/rom.txt', ['*']],
  ['games/romfs.txt', ['*']],
  ['games/sdcard.txt', ['sdcard']],
  // Gold Digger (in HyForth, on the SD card): its tests (gd...); its design note, none
  ['games/golddigger/GD-DESIGN.md', ['none']],
  ['games/golddigger/hylang/', ['golddigger', 'native']],        // (Its rules in hylang: gdnative; suites/native.js spoils a file of them now and then)
  ['games/golddigger/', ['golddigger']],
  [/^games\/.*\.md$/, ['none']],                                // (DUNGEON.md, HOUSE.md ...: the design's)
  // The programs, tasks, data, bank programs, their library in the paged ROM, the parser's tables; the tools no build
  // and no test runs, none
  [/^games\/dq0\/tools\/(soak|sentdiff|trends|lineprof|cmdcover)\.js$/, ['none']],
  [/^games\/dq0\/bank\/([^/]+)\//, ['dq0', 'hmchar', 'word:$1']],
  ['games/dq0/modules/', ['dq0', 'layout']],
  ['games/lib/c/', ['c', 'dq0', 'hmchar']],
  ['games/lib/', ['hmchar', 'layout']],                         // (HyForth's and hylang's rules: on the ROM disk)
  ['games/', ['dq0', 'hmchar']],
  // HydraOS's that the game's made of: the C library, the unpack library (its overlays read as it starts)
  ['base/sdk/c/', ['c', 'cbase', 'tinyos', 'dq0', 'hmchar']],
  ['hydra-os/sdk/c/', ['c', 'dq0', 'hmchar']],
  ['hydra-os/modules/unpack/', ['dq0', 'layout']],
];

// The game's finer areas (--near AREA, an agent's working loop): by the dq0 tests' names (a test's near: [...] too)
const NEAR = {
  fight: ['dq0fight', 'dq0disarm', 'dq0shield', 'dq0armour', 'dq0senseless', 'dq0helpless', 'dq0finished', 'dq0robbed',
    'dq0disengage', 'dq0strike', 'dq0engage', 'dq0fighton', 'dq0flee', 'dq0batter', 'dq0battering', 'dq0break', 'dq0harm',
    'dq0rules', 'dq0rather', 'dq0dens'],
  parser: ['dq0cmd', 'dq0parse', 'dq0alias', 'dq0words', 'dq0wordsfix', 'dq0wordsthings', 'dq0choose', 'dq0prompt',
    'dq0answer', 'dq0several', 'dq0walkwords', 'dq0talk', 'dq0rather', 'dq0names', 'dq0sweep', 'dq0notyet'],
  map: ['dq0', 'dq0deep', 'dq0fog', 'dq0mapturn', 'dq0dig', 'dq0dug', 'dq0vast', 'dq0lookway', 'dq0layers', 'dq0plan',
    'dq0gate', 'dq0start0', 'dq0start1', 'dq0bearing', 'dq0travel', 'dq0stairtrap', 'dq0traps', 'dq0pure', 'dq0rebar',
    'dq0portc', 'dq0break', 'dq0soak', 'dq0kept', 'dq0steps', 'dq0walkwords'],
  gear: ['dq0outfit', 'dq0kit', 'dq0keys', 'dq0lair', 'dq0dens', 'dq0items', 'dq0equip', 'dq0money', 'dq0load', 'dq0usedup',
    'dq0examine', 'dq0inside', 'dq0handy', 'dq0hands', 'dq0shield', 'dq0armour', 'dq0robbed', 'dq0reach', 'dq0several',
    'dq0names', 'dq0rebar', 'dq0strike', 'dq0rip', 'dq0dress'],
  money: ['dq0whotrades', 'dq0money', 'dq0outfit', 'dq0kit', 'dq0lair', 'dq0dens', 'dq0robbed', 'dq0load'],
  senses: ['dq0looks', 'dq0heard', 'dq0glow', 'dq0dark', 'dq0darksearch', 'dq0light', 'dq0relight', 'dq0scent', 'dq0traces', 'dq0stay',
    'dq0sound', 'dq0soundx', 'dq0watch', 'dq0lookway', 'dq0kept', 'dq0fog', 'dq0quiet', 'dq0pose'],
  denizens: ['dq0denizens', 'dq0popgen', 'dq0inhab', 'dq0reach', 'dq0sway', 'dq0talk', 'dq0names', 'dq0stay', 'dq0dens',
    'dq0traces', 'dq0lair', 'dq0robbed', 'dq0finished', 'dq0helpless'],
  theme: ['dq0theme', 'dq0pieces', 'dq0themegen', 'dq0world', 'dq0goals', 'dq0themec', 'dq0history', 'dq0layers', 'dq0quest',
    'dq0handtheme', 'dq0plan', 'dq0inhab', 'dq0popgen', 'dq0styles'],
  time: ['dq0time', 'dq0longwait', 'dq0tasks', 'dq0timed', 'dq0pace', 'dq0steps', 'dq0tiring', 'dq0watch', 'dq0rather', 'dq0stay',
    'dq0usedup', 'dq0answer', 'dq0jobs', 'dq0hold'],
  body: ['dq0limbs', 'dq0legs', 'dq0hands', 'dq0handy', 'dq0harm', 'dq0tiring', 'dq0senseless', 'dq0helpless', 'dq0disarm', 'dq0venom', 'dq0air', 'dq0tend',
    'dq0pose', 'dq0quiet', 'dq0dress'],
  save: ['dq0save', 'dq0kept', 'dq0soak', 'dq0quest', 'dq0vast'],
  screen: ['dq0vera', 'dq0veraplain', 'dq0veraserial', 'dq0prompt', 'dq0sound', 'dq0soundx', 'dq0answer', 'dq0mapturn'],
};

// A test's areas of these (NEAR's by name, and its near, HydraOS's areas.js puts in)
const areasOf = t => /^dq0/.test(t.name) ? ['dq0'] : /^hmchar/.test(t.name) ? ['hmchar'] : /^gd/.test(t.name) ? ['golddigger'] : [];

// The selector's own check: paths to the tests they run, as HydraOS's CASES; lines of the suites and their helpers to
// their tests; the dq0 tests NEAR leaves out, noted
const cases = [
  ['base/tests/tests.js', { has: [], not: ['dq0'] }],
  ['base/samples/tinyos/init/init.s', { has: [], not: ['dq0*'] }],
  ['games/dq0w/wfight.c', { has: ['dq0*', 'hmchar*'], not: ['boot', 'basic', 'forth', 'hylang', 'rc', 'race', 'base'] }],
  ['games/dq0/commands.ebnf', { has: ['dq0*'], not: ['boot', 'basic'] }],
  ['games/dq0/bank/popgen/popgen.c', { has: ['dq0*', 'dq0popgen'], not: ['boot'] }],
  ['games/dq0/HOUSE.md', 'none'],
  ['hydra-os/modules/basic/basic.s', { has: [], not: ['dq0*'] }],
  ['hydra-os/modules/forth/forth.s', { has: [], not: ['dq0*'] }],
  ['hydra-os/forthlib/double.s', { has: [], not: ['dq0*'] }],
  ['hydra-os/modules/hylang/hylang.s', { has: [], not: ['dq0*'] }],
  ['hydra-os/modules/asm/asm.s', { has: [], not: ['dq0*'] }],
  ['hydra-os/modules/unpack/unpack.s', { has: ['dq0starttime', 'dq0answer'], not: [] }],
  ['hydra-os/modules/numbers/num.s', { has: ['dq0'], not: [] }],
  ['hydra-os/tests/mod/t_task/t_task.s', { has: [], not: ['dq0*'] }],
  ['games/dq0/tests/ram/t_rules/rules.txt', { has: ['dq0rules'], not: ['boot', 'dq0fight'] }],
  ['hydra-os/tests/basic/arith.bas', { has: [], not: ['dq0*'] }],
  ['hydra-os/tests/hylang/x.hl', { has: [], not: ['dq0*'] }],
  ['hydra-os/tests/bmx.js', { has: [], not: ['dq0*'] }],
  ['hydra-os/pc/png2bmx.js', { has: [], not: ['dq0*'] }],
  ['hydra-os/tests/numtest.js', { has: [], not: ['dq0*'] }],
  ['hydra-os/programs/edit/edit.s', { has: [], not: ['dq0fight'] }],
  ['hydra-os/sdk/idml/text.idml', { has: [], not: ['dq0*'] }],
  ['hydra-os/sdk/c/lib/dice.c', { has: ['dq0*'], not: [] }],
  ['base/sdk/c/lib/fileio.s', { has: ['dq0*'], not: [] }],
  ['hydra-os/sdcard/songs/vera.mml', { has: ['dq0*'], not: [] }],
  ['games/dq0/tests/lib/dq0meaning.js', { has: ['dq0*'], not: ['boot', 'race'] }],
  ['hydra-os/sim/lib/pchost.js', { has: ['dq0rules'], not: [] }],
  ['hydra-os/programs/exportfs/exportfs.s', { has: [], not: ['dq0fight'] }],
  ['games/dq0/tools/soak.js', 'none'],
  ['games/dq0/tests/noise.txt', 'none'],
  ['games/dq0/tools/sentdiff.js', 'none'],
  ['games/lib/c/lib/harn.c', { has: ['dq0*', 'hmchar*'], not: ['boot', 'basic'] }],
  ['games/dq0/modules/dq0lib/dq0lib.s', { has: ['dq0*', 'rom'], not: ['basic', 'hmcharhl'] }],
  ['games/dq0/tests/runner.js', { has: ['dq0*'], not: ['boot', 'race'] }],
  ['games/dq0/tests/tests.js', { has: ['dq0*', 'hmchar*', 'tiers'], not: ['boot', 'race'] }],
  ['games/rom.txt', '*'], ['games/hydraos.js', '*'], ['games/README.md', 'none'],
];
function lines(one) {
  one(/^      name: 'dq0shield'/, g => g === 'dq0shield', 'dq0shield\'s entry');
  one(/^const DQ0_ANSWERS/, g => g === 'dq0answer', 'DQ0_ANSWERS (a helper of a test made by code)');
  one(/^function dq0Scene\(/, g => /\bdq0cmd\b/.test(g) && /\bdq0shield\b/.test(g) && !/\bboot\b|\bbasic\b|\bdq0parse\b/.test(g), 'dq0Scene (a dq0 helper)');
  one(/^\/\/ \w+\.js - /, (g, r) => !r.all && !g, 'header comment', /games\/dq0\/tests\/suites\//);
}
function notes(tests, of) {
  const bare = tests.filter(t => /^dq0/.test(t.name) && !Object.keys(NEAR).some(a => of(t).has(a))).map(t => t.name);
  return bare.length ? ['dq0 tests in no NEAR area (games/dq0/tests/areas.js, or the entry\'s near: [...]): ' + bare.join(', ')] : [];
}

module.exports = { rules, areasOf, near: NEAR, cases, lines, notes };
