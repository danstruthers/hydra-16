// ****************************************************************************
// areas.js - HydraOS's tests' areas, for sim/test.js's --changed, --near and --list (../base/sim/select.js; the
// tiers: TESTING.md).  rules: the paths a change can be in, each the areas it affects (the first rule that matches;
// select.js has their kinds: '*', 'none', 'entries', 'word:NAME', an area); areasOf(t, text): a test's areas.  Erring
// on the side of running more: a path no rule names runs every test, and so does a word no test has.
//
// A test's areas:
//   mod:NAME      its init and its modules (tests/mod/NAME)
//   dq0           Dingus Quest Zero's tests (dq0...): the game, its tasks, its makers, its data (games/, bank/)
//   hmchar        hmchar's (hmchar...)
//   sdcard        those with the SD card's image (sdcard: true: the samples, the games, the songs, the benchmarks)
//   pc            those with a PC folder at /pc (pc)
//   c             those that run a C program: the SD card's, or a .hyx of their own (the C SDK's)
//   basic, forth, hylang, asm, numbers, sound     those whose entries (and helpers) have the language's or the
//                 library's words (WORDS)
//   layout        those that see the ROM's layout: its modules, its banks, the ROM disk's files (LAYOUT)
//   tiers         the selector's own test (tiers)
//   NEAR's        the game's finer areas, for --near (a dq0 test's near: [...] too)
//   area          a test's own (t.area: a word or a list)
'use strict';
const base = require('../../base/tests/areas.js');

// The paths: from the repository's top.  Most specific first
const rules = [
  // The tests' own files
  ['hydra-os/tests/tests.js', ['*']],                           // (The index: the suites, their order)
  [/^hydra-os\/tests\/(?:suites|lib)\/.*\.js$/, ['entries', 'tiers']],   // (The suites, by entry; their shared helpers, by the entries using them)
  ['hydra-os/tests/areas.js', ['*']],
  ['hydra-os/tests/TESTING.md', ['none']],
  [/^hydra-os\/tests\/mod\/([^/]+)\//, ['mod:$1']],
  [/^hydra-os\/tests\/(?:ram|bank)\/([^/]+)\//, ['word:$1']],   // (tests/ram/t_rules: dq0rules; tests/bank/count: bankprog)
  ['hydra-os/tests/basic/', ['basic']],
  ['hydra-os/tests/forth/', ['forth']],
  ['hydra-os/tests/hylang/', ['hylang']],
  ['hydra-os/tests/hyhydra/', ['hylang']],
  ['hydra-os/tests/scores/', ['word:PSG_SCORES']],
  ['hydra-os/tests/dq0/', ['word:LOOKS_REF']],
  ['hydra-os/tests/speed/', ['none']],                          // (sim/speed.js's, not the suite's)
  ['hydra-os/tests/idml/', ['word:t_idml', 'word:t_looks', 'word:t_layout']],
  ['hydra-os/tests/grid/', ['word:TC_SITE']],                   // (danlang's demo site's pages, for textsurf's)
  ['hydra-os/tests/bmx.js', ['word:bmxOf', 'word:toolChecks']],
  ['hydra-os/tests/numtest.js', ['word:numtest']],
  ['hydra-os/tests/noise.txt', ['none']],                       // (The transcripts' known noise: sim/tools/sentdiff.js's, no test's)
  ['hydra-os/tests/trends.json', ['dq0']],                      // (The trends kept: the dq0 tests' measures, tests/lib/trends.js)
  ['hydra-os/tests/', ['*']],
  // The game: its programs, tasks, data and bank programs (the SD card's)
  [/^hydra-os\/games\/.*\.md$/, ['none']],                      // (DUNGEON.md, HOUSE.md ...: the design's)
  ['hydra-os/games/', ['dq0', 'hmchar']],
  [/^hydra-os\/bank\/([^/]+)\//, ['dq0', 'hmchar', 'word:$1']],   // (bank/hello: bankrun's)
  // HydraOS's ROM: the modules every boot runs (init, the shell, the drivers' tasks) every test's; the languages and
  // the libraries their tests', and the layout's
  ['hydra-os/modules/basic/', ['basic', 'layout']],
  ['hydra-os/modules/forth/', ['forth', 'layout']],
  ['hydra-os/forthlib/', ['forth', 'layout']],
  ['hydra-os/modules/hylang/', ['hylang', 'layout']],
  ['hydra-os/modules/asm/', ['asm', 'basic', 'forth', 'layout']],   // (BASIC's ASM blocks, HyForth's disasm)
  ['hydra-os/modules/math/', ['numbers', 'basic', 'forth', 'hylang', 'c', 'layout']],
  ['hydra-os/modules/numbers/', ['numbers', 'basic', 'forth', 'hylang', 'c', 'layout']],
  ['hydra-os/modules/play/', ['sound', 'layout']],
  ['hydra-os/modules/sha/', ['word:sha', 'hylang', 'layout']],    // (SHA-256: hylang's seal)
  ['hydra-os/modules/unpack/', ['dq0', 'layout']],                // (The unpack library: the game's overlays read as it starts)
  ['hydra-os/modules/dq0lib/', ['dq0', 'layout']],                // (The game's own library: its overlays read, its numbers)
  ['hydra-os/surfer/', ['word:textsurf', 'word:surf', 'layout']],   // (The grid's browsers' sources: modules textsurf, surf)
  ['hydra-os/modules/textsurf/', ['word:textsurf', 'layout']],
  ['hydra-os/modules/surf/', ['word:surf', 'layout']],
  ['hydra-os/idml/', ['word:textsurf', 'word:surf', 'word:t_idml', 'word:t_looks', 'word:t_layout', 'layout']],   // (The IDML libraries' sources: modules idml, layout)
  ['hydra-os/modules/idml/', ['word:textsurf', 'word:surf', 'word:t_layout', 'layout']],
  ['hydra-os/modules/layout/', ['word:textsurf', 'word:surf', 'word:t_layout', 'layout']],
  ['hydra-os/modules/', ['*']],                                 // (init, rc, cons, snd, vid, rom.txt)
  ['hydra-os/spec/asm.def', ['asm', 'basic', 'forth']],
  ['hydra-os/spec/idml.def', ['word:textsurf', 'word:surf', 'word:t_idml', 'word:t_looks', 'word:t_layout']],
  ['hydra-os/spec/sha.def', ['word:sha', 'hylang']],
  ['hydra-os/spec/numbers.def', ['numbers', 'basic', 'forth', 'hylang', 'c']],
  // The ROM disk's programs: the tests that name them (else every test), and the layout's
  [/^hydra-os\/programs\/([^/.]+)/, ['word:$1', 'layout']],
  [/^hydra-os\/romfs\/bin\/([^/.]+)/, ['word:$1', 'layout']],
  [/^hydra-os\/romfs\/lib\/hylang\/(?:page|events)\.hl$/, ['hylang', 'word:textsurf', 'word:surf', 'layout']],
  ['hydra-os/romfs/songs/', ['sound', 'layout']],
  ['hydra-os/romfs/README', ['none']],
  ['hydra-os/romfs/', ['*']],                                   // (romfs.txt, lib/: the profile, the namespace ...)
  // The SDKs: the assembly one's includes every module's; the C one's library the C programs'
  ['hydra-os/sdk/c/', ['c', 'dq0', 'hmchar']],
  ['hydra-os/sdk/idml/', ['word:tourSaid', 'word:GALLERY']],    // (The IDML tour's pages, its gallery's, and their host)
  ['hydra-os/sdk/', ['*']],
  // The SD card's files; the built images none: the build makes them from the sources, whose rules run the tests
  // (the tests' ROM is made from obj/, their card is bin/sdcard.img, as the build made them)
  ['hydra-os/sdcard/', ['sdcard']],
  ['hydra-os/bin/', ['none']],
  // The emulator and its tools: the dq0 tests' watchers, the PC tool's, the danlang emulator (--dl's)
  ['hydra-os/sim/lib/dq0meaning.js', ['dq0']],
  ['hydra-os/sim/lib/hubown.js', ['dq0']],
  ['hydra-os/sim/lib/scenes.js', ['dq0']],                     // (The dq0 tests' scenes: theirs alone)
  ['base/sim/lib/pointer.js', ['word:createPointer']],
  ['hydra-os/sim/lib/pchost.js', ['pc', 'word:pcHost']],
  ['hydra-os/tests/gridhost.js', ['word:gridOf']],
  ['hydra-os/sim/lib/gridfs.js', ['word:gridOf']],
  ['hydra-os/sim/lib/pcserve.js', ['pc', 'word:pcHost']],
  ['hydra-os/sim/lib/pcproto.js', ['pc', 'word:pcHost']],
  ['hydra-os/sim/lib/xmpeer.js', ['word:createXmodemPeer']],
  [/^hydra-os\/sim\/lib\/(ninep|p9bridge)\.js$/, ['word:p9Host']],         // (9P: the tests' client, the bridge)
  ['hydra-os/sim/tools/pcfs.js', ['pc', 'word:pcHost']],
  ['hydra-os/sim/tools/hydrapc.js', ['pc']],
  ['hydra-os/sim/tools/hydra9p.js', ['word:p9Tool']],         // (9P's client for Windows: its test's steps)
  ['hydra-os/sim/tools/hysong.js', ['sound', 'word:hysong']],
  ['hydra-os/sim/tools/png2bmx.js', ['word:toolChecks']],
  [/^hydra-os\/sim\/tools\/(numref|numfmt|numxcheck)\.js$/, ['numbers', 'basic', 'forth', 'hylang', 'c']],
  [/^hydra-os\/sim\/tools\/(command[\w-]*\.js|cmdmatch\/)/, ['dq0']],   // (the parser's tables: dq0c's, dq0w's make.js)
  [/^hydra-os\/sim\/tools\/(soak|sdwrite|nprof|sentdiff|trends|boardcheck)\.js$/, ['none']],   // (the soaks: a tier's own; the card writer; the transcripts' and the trends' tools; the emulator's own check)
  ['hydra-os/sim/tiers.js', ['none']],                         // (The tiers' steps: --tier's, no test's)
  ['hydra-os/sim/dl/', ['dl']],                                 // (--dl's: every test then)
  [/^hydra-os\/sim\/(web\.js|web\/|bench\.js|speed\.js|consbench\.js|run\.js)/, ['none']],   // (Not the tests')
  ['hydra-os/sim/', ['*']],
  ['hydra-os/tools/', ['*']],
  [/^hydra-os\/[^/]+\.md$/, ['none']],
  ['hydra-os/', ['*']],                                         // (build.js, package.json ...)
  // The base's (its kernel, modules, emulator: every test), and the rest of the repository
  ...base.rules,
  ['old/', ['none']],
  ['docs/', ['none']],
  ['manual/', ['none']],
  ['board/', ['none']],
  ['README.md', ['none']],
];

// The language's and library's words, in a test's entry (and its helpers'): the tests of them
const WORDS = {
  basic: /(?<![\/\w])basic\b|\bBASIC\b|hybasic|\w\.bas\b/,      // (Not /lib/basic, a path: the layout's)
  forth: /(?<![\/\w])forth\b|HyForth|\w\.fs\b|\w\.fl\b/,
  hylang: /(?<![\/\w])hylang\b|[ā ']hy [-\w\/'"]|\w\.hl\b|hysuite|HYSUITE|\bhysh\b/,
  asm: /[ā\r']as |\bASM\b|\bdis\b|disasm|\bdb\b|\/lib\/as\b|\bas, the assembler/,
  numbers: /\bnumbers\b|numtest|\bmath\b|\bcnum\b/,
  sound: /\bplay\b|\bsnd\w*|\bmml\b|\.zsm\b|\bpsg\b|\bymLog\b|voices|\bsongs?\b|\bsound\b/i,
  c: /\.hyx\b|sample\/c\b|sdk\/c\b|\bC program|cc65/,
};

// The tests that see the ROM's layout (its modules and banks, the ROM disk's files and sizes)
const LAYOUT = ['boot', 'init', 'rom', 'bootsize', 'tools', 'rc', 'hwtest', 'hwtestrom', 'hwtestnogame', 'hwtool', 'hwtreset', 'standing', 'bankrun'];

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
const nearOf = new Map();
for (const [a, names] of Object.entries(NEAR)) for (const n of names) { if (!nearOf.has(n)) nearOf.set(n, []); nearOf.get(n).push(a); }

// A test's areas (text: its entry's and its helpers', select.js's parseTests: null, unknown)
function areasOf(t, text) {
  if (t.system === 'base') return base.areasOf(t);
  const a = new Set();
  for (const m of [t.init, ...(t.modules || [])]) if (m) a.add('mod:' + m);
  if (/^dq0/.test(t.name)) a.add('dq0');
  if (/^hmchar/.test(t.name)) a.add('hmchar');
  if (t.sdcard) a.add('sdcard').add('c');
  if (t.pc) a.add('pc');
  if (LAYOUT.includes(t.name)) a.add('layout');
  for (const [w, re] of Object.entries(WORDS)) if (text == null || re.test(text)) a.add(w);
  for (const n of [...(nearOf.get(t.name) || []), ...[].concat(t.near || [])]) a.add(n);
  for (const x of [].concat(t.area || [])) a.add(x);
  return a;
}

// The parser's own checks (TESTING.md's report tier: when the grammar's changed): these paths
const GRAMMAR = [/^hydra-os\/games\/dq0\/commands\./, /^hydra-os\/games\/dq0c\//, /^hydra-os\/sim\/tools\/(command\w*\.js|cmdmatch\/)/,
  /^hydra-os\/games\/dq0\/resolve\.c$/];

// The selector's own check (the tiers test's: nothing a tier skips can break silently): the tests files read as
// entries, every test with its text; paths to the tests they run (CASES: '*' every test, 'none' none, or the tests
// that must run, has, and those that mustn't, not; a NAME* every test of that start); lines of the suites and their
// helper modules to their tests; every area a rule names some test's; NEAR's names tests.  OUT: { failures, notes }
const CASES = [
  ['base/kernel/sched.s', '*'], ['base/sim/lib/cpu65c02.js', '*'], ['base/tests/tests.js', { has: ['tiers'], not: ['dq0'] }],
  ['base/samples/tinyos/init/init.s', { has: ['tinyos'], not: ['boot', 'base', 'dq0*'] }],
  ['base/samples/counter/counter.s', { has: ['tinyos', 'tools'], not: ['boot', 'base'] }],
  ['base/tests/ram/t_big/t_big.s', { has: ['load'], not: ['boot', 'runalarm'] }],
  ['hydra-os/modules/rc/rc.s', '*'], ['hydra-os/modules/cons/cons.s', '*'], ['hydra-os/sim/test.js', '*'], ['hydra-os/tools/romimg.js', '*'],
  ['hydra-os/build.js', '*'], ['hydra-os/sdk/asm/include/hydra.inc', '*'], ['hydra-os/tests/areas.js', '*'], ['base/sim/select.js', '*'],
  ['a/path/no/rule/names.txt', '*'], ['hydra-os/tests/newfile.js', '*'], ['hydra-os/tests/tests.js', '*'],
  ['hydra-os/games/dq0w/wfight.c', { has: ['dq0*', 'hmchar*'], not: ['boot', 'basic', 'forth', 'hylang', 'rc', 'race', 'base'] }],
  ['hydra-os/games/dq0/commands.ebnf', { has: ['dq0*'], not: ['boot', 'basic'] }],
  ['hydra-os/bank/popgen/popgen.c', { has: ['dq0*', 'dq0popgen'], not: ['boot'] }],
  ['hydra-os/games/dq0/HOUSE.md', 'none'], ['docs/x.md', 'none'], ['manual/x.md', 'none'], ['board/x.kicad_pcb', 'none'],
  ['hydra-os/modules/basic/basic.s', { has: ['basic', 'bsuite', 'bplay', 'rom'], not: ['dq0*', 'forth', 'task', 'base'] }],
  ['hydra-os/modules/forth/forth.s', { has: ['forth', 'hyforth', 'flib'], not: ['dq0*', 'basic', 'base'] }],
  ['hydra-os/forthlib/double.s', { has: ['forth'], not: ['dq0*'] }],
  ['hydra-os/modules/hylang/hylang.s', { has: ['hylang', 'hysuite1', 'hyhydra'], not: ['dq0*', 'basic'] }],
  ['hydra-os/modules/asm/asm.s', { has: ['as', 'dis', 'bsuite', 'forth'], not: ['dq0*'] }],
  ['hydra-os/modules/unpack/unpack.s', { has: ['dq0starttime', 'dq0answer'], not: ['bsuite', 'hylang'] }],
  ['hydra-os/modules/numbers/num.s', { has: ['numbers', 'basic', 'hylang', 'forth', 'cnum', 'dq0'], not: ['task', 'base'] }],
  ['hydra-os/tests/mod/t_task/t_task.s', { has: ['task'], not: ['dq0*', 'boot'] }],
  ['hydra-os/tests/ram/t_rules/rules.txt', { has: ['dq0rules'], not: ['boot', 'dq0fight'] }],
  ['hydra-os/tests/basic/arith.bas', { has: ['bsuite'], not: ['dq0*'] }],
  ['hydra-os/tests/hylang/x.hl', { has: ['hysuite1'], not: ['dq0*'] }],
  ['hydra-os/tests/bmx.js', { has: ['png2bmx', 'surf-pic', 'surf-pic-bad', 'surf-pic-stop', 'surf-pic-more'], not: ['dq0*', 'boot', 'surf-code'] }],
  ['hydra-os/sim/tools/png2bmx.js', { has: ['png2bmx'], not: ['dq0*', 'boot', 'surf'] }],
  ['hydra-os/tests/numtest.js', { has: ['numbers'], not: ['dq0*', 'boot'] }],
  ['hydra-os/programs/edit/edit.s', { has: ['edit', 'rom', 'init'], not: ['dq0fight', 'basic'] }],
  ['hydra-os/sdk/idml/text.idml', { has: ['textsurf-tour', 'textsurf-tour-code', 'surf-gallery'], not: ['dq0*', 'boot', 'surf'] }],
  ['hydra-os/sdk/c/lib/dice.c', { has: ['dq0*', 'race', 'c'], not: ['boot', 'forth'] }],
  ['hydra-os/sdcard/songs/vera.mml', { has: ['dq0*', 'race', 'tools'], not: ['boot', 'forth'] }],
  ['hydra-os/bin/sdcard.img', 'none'], ['hydra-os/bin/prom0.bin', 'none'], ['base/bin/bios_rockwell.bin', 'none'],
  ['hydra-os/sim/lib/dq0meaning.js', { has: ['dq0*'], not: ['boot', 'race'] }],
  ['hydra-os/sim/lib/pchost.js', { has: ['pc', 'pc-img', 'dq0rules'], not: ['boot'] }],
  ['hydra-os/sim/lib/p9bridge.js', { has: ['9p', '9p-two', '9p-none'], not: ['boot', 'pc'] }],
  ['hydra-os/programs/exportfs/exportfs.s', { has: ['9p', '9p-damage'], not: ['pc', 'dq0fight'] }],
  ['hydra-os/sim/tools/hydra9p.js', { has: ['9p-tool'], not: ['9p', '9p-two', 'pc', 'boot'] }],
  ['hydra-os/sim/lib/ninep.js', { has: ['9p', '9p-tool', '9p-none'], not: ['pc', 'boot'] }],
  ['hydra-os/sim/dl/cpu.dl', 'none'], ['hydra-os/sim/tools/soak.js', 'none'], ['hydra-os/sim/tiers.js', 'none'],
  ['hydra-os/tests/noise.txt', 'none'], ['hydra-os/sim/tools/sentdiff.js', 'none'], ['hydra-os/sim/lib/guards.js', '*'],
];
function selfCheck() {
  const path = require('path'), sel = require('../../base/sim/select.js');
  const top = path.join(__dirname, '..', '..');
  const bt = require('../../base/tests/tests.js').tests.map(t => Object.assign(t, { system: 'base' })), idx = require('./tests.js'), rt = idx.tests;
  const tests = [...bt, ...rt], failures = [], notes = [];
  const tt = sel.testTexts(top, Object.assign({ 'base/tests/tests.js': bt }, idx.files), idx.helpers);
  if (!tt.ok) failures.push('a tests file not read as entries (select.js parseTests): --changed runs every test for it');
  const unread = tests.filter(t => !tt.texts.has(t.name)).map(t => t.name);
  if (unread.length) failures.push('no entry found for ' + unread.join(', ') + ' (select.js parseTests)');
  if (new Set(tests.map(t => t.name)).size !== tests.length) failures.push('two tests of one name');
  const of = sel.areasFn(module.exports, tt), ctx = { rules, areasOf: of, texts: tt.texts, entries: () => ({ names: new Set(['tiers']), all: null }) };
  const match = (p, n) => p.endsWith('*') ? n.startsWith(p.slice(0, -1)) : n === p;
  for (const [file, want] of CASES) {
    const run = sel.select(tests, Object.assign({ files: [file] }, ctx)).run;
    if (want === '*') { if (run.size !== tests.length) failures.push(file + ': ' + run.size + ' of ' + tests.length + ' tests, not every one'); continue; }
    if (want === 'none') { if (run.size) failures.push(file + ': ' + run.size + ' tests, not none'); continue; }
    for (const p of want.has) { const t = tests.filter(t => match(p, t.name)); if (!t.length || t.some(x => !run.has(x.name))) failures.push(file + ': not all of ' + p + ' run'); }
    for (const p of want.not) if (tests.some(t => match(p, t.name) && run.has(t.name))) failures.push(file + ': ' + p + ' run');
  }
  // The suites' lines (suites/, lib/: tests.js's index's files and helpers): an entry's its test's; a helper's the tests
  // that use it (a suite's own, or a helper module's); a header's comment none; the exports' and the requires every test's
  const parsed = [...Object.keys(idx.files), ...idx.helpers].map(f => [f, tt.parsed[f]]).filter(([, p]) => p);
  const at = (re, only) => { for (const [f, p] of parsed) if (!only || only.test(f)) { const k = p.lines.findIndex(l => re.test(l)); if (k >= 0) return { f, p, n: k + 1 }; } return null; };
  const one = (re, want, what, only) => {
    const w = at(re, only);
    if (!w) { failures.push('the suites\' ' + what + ': no such line'); return; }
    const r = sel.namesForLines(w.p, [w.n]), got = r.all ? '*' : [...r.names].sort().join(' ');
    if (!want(got, r)) failures.push(w.f + '\'s ' + what + ': ' + (got.length > 80 ? got.slice(0, 80) + '...' : got || 'none'));
  };
  one(/^      name: 'dq0shield'/, g => g === 'dq0shield', 'dq0shield\'s entry');
  one(/^function hylangCard/, g => /\bhysuite1\b/.test(g) && /\bhyhydra\b/.test(g) && !/\bdq0\b/.test(g), 'hylangCard (a shared helper)');
  one(/^const DQ0_ANSWERS/, g => g === 'dq0answer', 'DQ0_ANSWERS (a helper of a test made by code)');
  one(/^function dq0Scene\(/, g => /\bdq0cmd\b/.test(g) && /\bdq0shield\b/.test(g) && !/\bboot\b|\bbasic\b|\bdq0parse\b/.test(g), 'dq0Scene (a dq0 helper)');
  one(/^\/\/ \w+\.js - /, (g, r) => !r.all && !g, 'header comment', /suites\/dq0\//);
  one(/^\/\/ \w+\.js - /, (g, r) => !r.all && !g, 'header comment', /lib\//);
  one(/^const fs = require/, (g, r) => !!r.all, 'require line', /suites\//);
  one(/^module\.exports = \{/, (g, r) => !!r.all, 'exports', /lib\//);
  one(/^      name: 'tiers'/, g => /\btiers\b/.test(g), 'tiers entry');
  // Every area a rule names, some test's; NEAR's names, tests
  const sets = tests.map(of), special = a => ['*', 'none', 'entries', 'dl'].includes(a) || /^word:|\$/.test(a);
  for (const r of rules) for (const a of r[1]) if (!special(a) && !sets.some(s => s.has(a))) failures.push('rule ' + r[0] + ': no test of area ' + a);
  for (const [a, ns] of Object.entries(NEAR)) for (const n of ns) if (!tests.some(t => t.name === n)) failures.push('NEAR ' + a + ': no test ' + n);
  const bare = rt.filter(t => /^dq0/.test(t.name) && !Object.keys(NEAR).some(a => of(t).has(a))).map(t => t.name);
  if (bare.length) notes.push('dq0 tests in no NEAR area (tests/areas.js, or the entry\'s near: [...]): ' + bare.join(', '));
  notes.push(CASES.length + ' paths checked; ' + tests.length + ' tests read as entries');
  return { failures, notes };
}

module.exports = { rules, areasOf, WORDS, LAYOUT, NEAR, GRAMMAR, CASES, selfCheck };
