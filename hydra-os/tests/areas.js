// ****************************************************************************
// areas.js - HydraOS's tests' areas, for sim/test.js's --changed, --near and --list (../base/sim/select.js; the
// tiers: TESTING.md).  rules: the paths a change can be in, each the areas it affects (the first rule that matches;
// select.js has their kinds: '*', 'none', 'entries', 'word:NAME', an area); areasOf(t, text): a test's areas.  Erring
// on the side of running more: a path no rule names runs every test, and so does a word no test has.
//
// A test's areas:
//   mod:NAME      its init and its modules (tests/mod/NAME)
//   sdcard        those with the SD card's image (sdcard: true: the samples, the games, the songs, the benchmarks)
//   pc            those with a PC folder at /pc (pc)
//   c             those that run a C program: the SD card's, or a .hyx of their own (the C SDK's)
//   basic, forth, hylang, asm, numbers, sound     those whose entries (and helpers) have the language's or the
//                 library's words (WORDS)
//   native        those of hylang's native functions and their compiler (their own area: suites/native.js, Gold Digger's in hylang)
//   layout        those that see the ROM's layout: its modules, its banks, the ROM disk's files (LAYOUT)
//   tiers         the selector's own test (tiers)
//   the games'    theirs (../../games/dq0/tests/areas.js, by tools/addon.js, if they're there: dq0, hmchar, and the finer
//                 areas of dq0's for --near), its rules before the ones here
//   area          a test's own (t.area: a word or a list)
'use strict';
const base = require('../../base/tests/areas.js');
const { addon } = require('../tools/addon.js');
const its = addon.tests ? addon.tests.areas : null;           // (The games' tests')

// The paths: from the repository's top.  Most specific first
const rules = [
  ...(its ? its.rules : []),
  // The tests' own files
  ['hydra-os/tests/tests.js', ['*']],                           // (The index: the suites, their order)
  [/^hydra-os\/tests\/(?:suites|lib)\/.*\.js$/, ['entries', 'tiers']],   // (The suites, by entry; their shared helpers, by the entries using them)
  ['hydra-os/tests/areas.js', ['*']],
  ['hydra-os/tests/TESTING.md', ['none']],
  [/^hydra-os\/tests\/mod\/([^/]+)\//, ['mod:$1']],
  [/^hydra-os\/tests\/(?:ram|bank)\/([^/]+)\//, ['word:$1']],   // (tests/bank/count: bankprog)
  ['hydra-os/tests/basic/', ['basic']],
  ['hydra-os/tests/forth/', ['forth']],
  ['hydra-os/tests/hylang/', ['hylang']],
  ['hydra-os/tests/hyhydra/', ['hylang']],
  ['hydra-os/tests/scores/', ['word:PSG_SCORES', 'word:MML_SCORES']],
  ['hydra-os/tests/speed/', ['none']],                          // (sim/measure/speed.js's, not the suite's)
  ['hydra-os/tests/idml/', ['word:t_idml', 'word:t_looks', 'word:t_layout']],
  ['hydra-os/tests/grid/', ['word:TC_SITE']],                   // (danlang's demo site's pages, for textsurf's)
  ['hydra-os/tests/bmx.js', ['word:bmxOf', 'word:toolChecks']],
  ['hydra-os/tests/hybase.js', ['word:hybaseChanges', 'word:hybaseLinks', 'word:hybaseRest', 'word:hybase']],
  ['hydra-os/tests/numtest.js', ['word:numtest']],
  ['hydra-os/tests/gridhost.js', ['word:gridOf']],
  ['hydra-os/tests/evfuzz.js', ['word:evfuzz']],
  [/^hydra-os\/tests\/events\/([^/.]+)\./, ['word:$1']],       // (The events' programs: suites/events.js's entries name them)
  ['hydra-os/tests/fatimg.js', ['word:fatImage']],
  ['hydra-os/tests/tarfile.js', ['word:tarfile']],
  ['hydra-os/tests/gridhostcheck.js', ['word:gridhostcheck']],
  // The references the number system's checked against (numref.js makes the math library's constants too), and what checks by them
  [/^hydra-os\/tests\/ref\/(numref|numfmt)\.js$/, ['numbers', 'basic', 'forth', 'hylang', 'c']],
  ['hydra-os/tests/ref/fnumxcheck.js', ['word:FNUMQ']],
  ['hydra-os/tests/ref/fnatcheck.js', ['word:FNAT']],
  ['hydra-os/tests/ref/sheetref.js', ['word:sheet']],
  [/^hydra-os\/tests\/ref\/native\w*\.js$/, ['native']],
  [/^hydra-os\/tests\/ref\/(callxcheck|danlang|hyxcheck|numxcheck)\.js$/, ['none']],   // (Run by hand)
  ['hydra-os/tests/', ['*']],
  // HydraOS's ROM: the modules every boot runs (init, the shell, the drivers' tasks) every test's; the languages and
  // the libraries their tests', and the layout's
  ['hydra-os/modules/basic/', ['basic', 'layout']],
  ['hydra-os/modules/forth/', ['forth', 'layout']],
  ['hydra-os/forthlib/', ['forth', 'layout']],
  ['hydra-os/modules/hylang/', ['hylang', 'native', 'layout']],
  ['hydra-os/modules/native/', ['native', 'layout']],             // (The compiler of hylang's native functions)
  ['hydra-os/modules/asm/', ['asm', 'basic', 'forth', 'layout']],   // (BASIC's ASM blocks, HyForth's disasm)
  ['hydra-os/modules/math/', ['numbers', 'basic', 'forth', 'hylang', 'c', 'layout']],
  ['hydra-os/modules/numbers/', ['numbers', 'basic', 'forth', 'hylang', 'c', 'layout']],
  ['hydra-os/modules/play/', ['sound', 'layout']],
  ['hydra-os/modules/sha/', ['word:sha', 'hylang', 'layout']],    // (SHA-256: hylang's seal)
  ['hydra-os/modules/hybase/', ['word:hybase', 'layout']],
  ['hydra-os/modules/unpack/', ['layout']],                       // (The unpack library: packed banks, a game's overlays say)
  ['hydra-os/lib/diskctl.s', ['word:mkfs', 'word:fsck', 'layout']],         // (What programs share: the disk tools, mkfs, fsck and label ...)
  ['hydra-os/lib/regexp/', ['word:grep', 'word:sed', 'layout']],            // (... the regular expressions, grep's and sed's ...)
  ['hydra-os/lib/nsctl.s', ['word:bind', 'word:mount', 'word:unmount', 'layout']],   // (... and the namespace's)
  ['hydra-os/lib/surfer/', ['word:textsurf', 'word:surf', 'layout']],   // (The grid's browsers' sources: modules textsurf, surf)
  ['hydra-os/modules/textsurf/', ['word:textsurf', 'layout']],
  ['hydra-os/modules/surf/', ['word:surf', 'layout']],
  ['hydra-os/lib/idml/', ['word:textsurf', 'word:surf', 'word:t_idml', 'word:t_looks', 'word:t_layout', 'layout']],   // (The IDML libraries' sources: modules idml, layout)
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
  ['hydra-os/romfs/lib/hylang/native.hl', ['native', 'layout']],
  ['hydra-os/romfs/lib/hylang/natload.hl', ['native', 'layout']],
  ['hydra-os/romfs/songs/', ['sound', 'layout']],
  ['hydra-os/romfs/README', ['none']],
  ['hydra-os/romfs/', ['*']],                                   // (romfs.txt, lib/: the profile, the namespace ...)
  [/^hydra-os\/bank\/sheet/, ['word:sheet', 'sdcard']],        // (sheet's bank programs, on the SD card)
  // The SDKs: the assembly one's includes every module's; the C one's library the C programs'
  ['base/sdk/c/', ['c', 'cbase', 'tinyos']],                    // (Its core: the base's)
  ['hydra-os/sdk/c/', ['c']],
  ['hydra-os/sdk/idml/', ['word:tourSaid', 'word:GALLERY']],    // (The IDML tour's pages, its gallery's, and their host)
  ['hydra-os/sdk/', ['*']],
  // The SD card's files; the built images none: the build makes them from the sources, whose rules run the tests
  // (the tests' ROM is made from obj/, their card is bin/sdcard.img, as the build made them)
  ['hydra-os/sdcard/bench/hybase.fs', ['word:BENCH_LINES', 'sdcard']],   // (HyBase's for a real card: their tests read the sources)
  ['hydra-os/sdcard/bench/hycut.fs', ['word:HYCUT', 'sdcard']],
  ['hydra-os/sdcard/sample/hylang/', ['native', 'sdcard']],       // (The samples of native functions: suites/native.js reads them)
  ['hydra-os/sdcard/', ['sdcard']],
  ['hydra-os/bin/', ['none']],
  // The emulator and its tools: the PC tool's
  ['base/sim/lib/pointer.js', ['word:createPointer']],
  ['hydra-os/sim/lib/pchost.js', ['pc', 'word:pcHost']],
  ['hydra-os/pc/lib/gridfs.js', ['word:gridOf']],
  ['hydra-os/pc/lib/pcserve.js', ['pc', 'word:pcHost']],
  ['hydra-os/pc/lib/pcproto.js', ['pc', 'word:pcHost']],
  ['hydra-os/sim/lib/xmpeer.js', ['word:createXmodemPeer']],
  [/^hydra-os\/pc\/lib\/(ninep|p9bridge)\.js$/, ['word:p9Host']],         // (9P: the tests' client, the bridge)
  ['hydra-os/pc/lib/pcfs.js', ['pc', 'word:pcHost']],
  ['hydra-os/pc/hydrapc.js', ['pc']],
  ['hydra-os/pc/hydra9p.js', ['word:p9Tool']],                 // (9P's client for Windows: its test's steps)
  ['hydra-os/pc/hysong.js', ['sound', 'word:hysong']],
  ['hydra-os/pc/png2bmx.js', ['word:toolChecks']],
  ['hydra-os/pc/hybase.js', ['word:hybaseChanges', 'word:hybaseLinks', 'word:hybaseRest', 'word:hybase']],
  ['hydra-os/pc/gridhost.js', ['word:gridhostcheck', 'word:gridOf']],
  [/^hydra-os\/pc\/package.*\.json$/, ['none']],
  ['hydra-os/pc/', ['pc', 'word:pcHost', 'word:p9Host']],
  ['hydra-os/sim/tools/', ['none']],                          // (Short files at the PC tools' old names)
  ['hydra-os/sim/measure/', ['none']],                        // (The benchmarks and the profilers)
  ['hydra-os/sim/tiers.js', ['none']],                         // (The tiers' steps: --tier's, no test's)
  [/^hydra-os\/sim\/(web\.js|web\/|run\.js)/, ['none']],   // (Not the tests')
  ['hydra-os/sim/', ['*']],
  ['hydra-os/tools/', ['*']],
  [/^hydra-os\/[^/]+\.md$/, ['none']],
  ['hydra-os/', ['*']],                                         // (build.js, package.json ...)
  // The base's (its kernel, modules, emulator: every test), and the rest of the repository
  ...base.rules,
  ['old/', ['none']],
  ['docs/', ['none']],
  [/^manual\/reference\/r2-commands[^/]*\.md$/, ['word:mantext', 'layout']],   // (man's text: tools/mantext.js)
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

// Finer areas (--near AREA): the games' tests', by their names
const NEAR = its ? its.near : {};
const nearOf = new Map();
for (const [a, names] of Object.entries(NEAR)) for (const n of names) { if (!nearOf.has(n)) nearOf.set(n, []); nearOf.get(n).push(a); }

// A test's areas (text: its entry's and its helpers', select.js's parseTests: null, unknown)
function areasOf(t, text) {
  if (t.system === 'base') return base.areasOf(t);
  const a = new Set();
  for (const m of [t.init, ...(t.modules || [])]) if (m) a.add('mod:' + m);
  if (its) for (const x of its.areasOf(t)) a.add(x);
  if (t.sdcard) a.add('sdcard').add('c');
  if ('pc' in t) a.add('pc');                                 // (Not its value: gridhost's makes its folder each time)
  if (LAYOUT.includes(t.name)) a.add('layout');
  for (const [w, re] of Object.entries(WORDS)) if (text == null || re.test(text)) a.add(w);
  for (const n of [...(nearOf.get(t.name) || []), ...[].concat(t.near || [])]) a.add(n);
  for (const x of [].concat(t.area || [])) a.add(x);
  return a;
}

// The selector's own check (the tiers test's: nothing a tier skips can break silently): the tests files read as
// entries, every test with its text; paths to the tests they run (CASES: '*' every test, 'none' none, or the tests
// that must run, has, and those that mustn't, not; a NAME* every test of that start); lines of the suites and their
// helper modules to their tests; every area a rule names some test's; NEAR's names tests; and the games' own cases and
// lines.  OUT: { failures, notes }
const CASES = [
  ['base/kernel/sched.s', '*'], ['base/sim/lib/cpu65c02.js', '*'], ['base/tests/tests.js', { has: ['tiers'], not: [] }],
  ['base/samples/tinyos/init/init.s', { has: ['tinyos'], not: ['boot', 'base'] }],
  ['base/samples/counter/counter.s', { has: ['tinyos', 'tools'], not: ['boot', 'base'] }],
  ['base/tests/ram/t_big/t_big.s', { has: ['load'], not: ['boot', 'runalarm'] }],
  ['hydra-os/modules/rc/rc.s', '*'], ['hydra-os/modules/cons/cons.s', '*'], ['hydra-os/sim/test.js', '*'], ['hydra-os/tools/romimg.js', '*'],
  ['hydra-os/build.js', '*'], ['hydra-os/sdk/asm/include/hydra.inc', '*'], ['hydra-os/tests/areas.js', '*'], ['base/sim/select.js', '*'],
  ['a/path/no/rule/names.txt', '*'], ['hydra-os/tests/newfile.js', '*'], ['hydra-os/tests/tests.js', '*'],
  ['docs/x.md', 'none'], ['manual/x.md', 'none'], ['board/x.kicad_pcb', 'none'],
  ['hydra-os/modules/basic/basic.s', { has: ['basic', 'bsuite', 'bplay', 'rom'], not: ['forth', 'task', 'base'] }],
  ['hydra-os/modules/forth/forth.s', { has: ['forth', 'hyforth', 'flib'], not: ['basic', 'base'] }],
  ['hydra-os/forthlib/double.s', { has: ['forth'], not: [] }],
  ['hydra-os/modules/hylang/hylang.s', { has: ['hylang', 'hysuite1', 'hyhydra'], not: ['basic'] }],
  ['hydra-os/modules/asm/asm.s', { has: ['as', 'dis', 'bsuite', 'forth'], not: [] }],
  ['hydra-os/modules/unpack/unpack.s', { has: ['rom'], not: ['bsuite', 'hylang'] }],
  ['hydra-os/modules/numbers/num.s', { has: ['numbers', 'basic', 'hylang', 'forth', 'cnum'], not: ['task', 'base'] }],
  ['hydra-os/tests/mod/t_task/t_task.s', { has: ['task'], not: ['boot'] }],
  ['hydra-os/tests/basic/arith.bas', { has: ['bsuite'], not: [] }],
  ['hydra-os/tests/hylang/x.hl', { has: ['hysuite1'], not: [] }],
  ['hydra-os/tests/bmx.js', { has: ['png2bmx', 'surf-pic', 'surf-pic-bad', 'surf-pic-stop', 'surf-pic-more'], not: ['boot', 'surf-code'] }],
  ['hydra-os/pc/png2bmx.js', { has: ['png2bmx'], not: ['boot', 'surf'] }],
  ['hydra-os/modules/hybase/pages.s', { has: ['hybase', 'hybase-whole', 'hybase-big', 'hybase-damage', 'hybase-cut-again', 'hybase-packed-saves'], not: ['pc', 'sha'] }],
  ['hydra-os/modules/hybase/ask.s', { has: ['hybase-ask', 'hybase-follow-ask', 'hybase-names', 'hybase-langs', 'hybase-turns', 'hybase-many'], not: ['pc', 'sha'] }],
  ['hydra-os/modules/hybase/change.s', { has: ['hybase-write', 'hybase-changes1', 'hybase-full', 'hybase-saves', 'hybase-new', 'hybase-bulk', 'hybase-index', 'hybase-trans1'], not: ['pc', 'sha'] }],
  ['hydra-os/modules/hybase/follow.s', { has: ['hybase-followed', 'hybase-follow-ask', 'hybase-links-big'], not: ['pc', 'sha'] }],
  ['hydra-os/modules/hybase/link.s', { has: ['hybase-linked', 'hybase-links1', 'hybase-links2', 'hybase-links-trans', 'hybase-links-cut', 'hybase-links-ask', 'hybase-follow-ask', 'hybase-followed', 'hybase-links-full', 'hybase-links-big', 'hybase-links-jobs'], not: ['pc', 'sha'] }],
  ['hydra-os/modules/hybase/log.s', { has: ['hybase-log', 'hybase-log1'], not: ['pc', 'sha'] }],
  ['hydra-os/modules/hybase/write.s', { has: ['hybase-write', 'hybase-changes2', 'hybase-full', 'hybase-saves', 'hybase-cut1', 'hybase-cut2', 'hybase-cut-trans', 'hybase-index', 'hybase-packed', 'hybase-packed-cut1', 'hybase-packed-room'], not: ['pc', 'sha'] }],
  ['hydra-os/programs/hybase/hybase.s', { has: ['hybase-tool', 'hybase-libs', 'hybase-samples'], not: ['pc', 'sha'] }],
  ['hydra-os/sdcard/sample/hybase/watch.hl', { has: ['hybase-samples'], not: ['boot', 'hybase-pc'] }],
  ['hydra-os/sdcard/bench/hybase.fs', { has: ['hybase-bench'], not: ['boot', 'hybase-pc'] }],
  ['hydra-os/sdcard/bench/hycut.fs', { has: ['hybase-hycut'], not: ['boot', 'hybase-pc'] }],
  ['hydra-os/tests/hybase.js', { has: ['hybase-pc', 'hybase-check', 'hybase-whole'], not: ['boot', 'pc'] }],
  ['hydra-os/pc/hybase.js', { has: ['hybase-pc', 'hybase-check', 'hybase'], not: ['boot', 'pc'] }],
  ['hydra-os/tests/numtest.js', { has: ['numbers'], not: ['boot'] }],
  ['hydra-os/programs/edit/edit.s', { has: ['edit', 'rom', 'init'], not: ['basic'] }],
  ['hydra-os/bank/sheetops/sheetops.c', { has: ['sheetmenu', 'sheetchanged', 'sheetfull'], not: ['boot', 'basic'] }],
  ['hydra-os/sdk/idml/text.idml', { has: ['textsurf-tour', 'textsurf-tour-code', 'surf-gallery'], not: ['boot', 'surf'] }],
  ['hydra-os/sdk/c/lib/dice.c', { has: ['race', 'c'], not: ['boot', 'forth', 'cbase'] }],
  ['base/sdk/c/lib/fileio.s', { has: ['race', 'c', 'cbase', 'tinyos'], not: ['boot', 'forth'] }],
  ['base/tests/bank/t_ckid/t_ckid.c', { has: ['cbase'], not: ['boot', 'tinyos'] }],
  ['hydra-os/sdcard/songs/vera.mml', { has: ['race', 'tools'], not: ['boot', 'forth'] }],
  ['hydra-os/bin/sdcard.img', 'none'], ['hydra-os/bin/prom0.bin', 'none'], ['base/bin/bios_rockwell.bin', 'none'],
  ['hydra-os/sim/lib/pchost.js', { has: ['pc', 'pc-img'], not: ['boot'] }],
  ['hydra-os/pc/lib/p9bridge.js', { has: ['9p', '9p-two', '9p-none'], not: ['boot', 'pc'] }],
  ['hydra-os/programs/exportfs/exportfs.s', { has: ['9p', '9p-damage'], not: ['pc'] }],
  ['hydra-os/pc/hydra9p.js', { has: ['9p-tool'], not: ['9p', '9p-two', 'pc', 'boot'] }],
  ['hydra-os/pc/lib/ninep.js', { has: ['9p', '9p-tool', '9p-none'], not: ['pc', 'boot'] }],
  ['hydra-os/sim/tiers.js', 'none'], ['base/sim/boardcheck.js', 'none'], ['hydra-os/sim/measure/nprof.js', 'none'], ['hydra-os/tests/ref/hyxcheck.js', 'none'],
  ['hydra-os/tests/ref/numref.js', { has: ['numbers', 'cnum'], not: ['boot'] }],
  ['hydra-os/tests/ref/fnumxcheck.js', { has: ['fnumquick'], not: ['boot', 'numbers'] }],
  ['hydra-os/tests/gridhost.js', { has: ['gridhost'], not: ['boot', 'pc'] }],
  ['hydra-os/pc/gridhost.js', { has: ['gridhost'], not: ['boot', 'pc'] }],
  ['hydra-os/tests/scores/test.mml', { has: ['mml', 'psgmml'], not: ['boot', 'forth'] }],
  ['hydra-os/lib/diskctl.s', { has: ['tools', 'rom'], not: ['basic', 'pc'] }],
  ['hydra-os/lib/surfer/code.inc', { has: ['surf', 'textsurf'], not: ['basic', 'pc'] }],
  ['hydra-os/sim/lib/guards.js', '*'],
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
  const areas = sel.areasFn(module.exports, tt), known = new Map();   // (A test's areas, worked out once: each path asks for them all)
  const of = t => { if (!known.has(t.name)) known.set(t.name, areas(t)); return known.get(t.name); };
  const ctx = { rules, areasOf: of, texts: tt.texts, entries: () => ({ names: new Set(['tiers']), all: null }) };
  const match = (p, n) => p.endsWith('*') ? n.startsWith(p.slice(0, -1)) : n === p;
  const cases = [...CASES, ...(its ? its.cases : [])];
  for (const [file, want] of cases) {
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
  one(/^      name: 'hwtest'/, g => g === 'hwtest', 'hwtest\'s entry');
  one(/^function hylangCard/, g => /\bhysuite1\b/.test(g) && /\bhyhydra\b/.test(g) && !/\brace\b/.test(g), 'hylangCard (a shared helper)');
  one(/^\/\/ \w+\.js - /, (g, r) => !r.all && !g, 'header comment', /suites\//);
  one(/^\/\/ \w+\.js - /, (g, r) => !r.all && !g, 'header comment', /lib\//);
  one(/^const fs = require/, (g, r) => !!r.all, 'require line', /suites\//);
  one(/^module\.exports = \{/, (g, r) => !!r.all, 'exports', /lib\//);
  one(/^      name: 'tiers'/, g => /\btiers\b/.test(g), 'tiers entry');
  if (its) its.lines(one);
  // Every area a rule names, some test's; NEAR's names, tests
  const sets = tests.map(of), special = a => ['*', 'none', 'entries'].includes(a) || /^word:|\$/.test(a);
  for (const r of rules) for (const a of r[1]) if (!special(a) && !sets.some(s => s.has(a))) failures.push('rule ' + r[0] + ': no test of area ' + a);
  for (const [a, ns] of Object.entries(NEAR)) for (const n of ns) if (!tests.some(t => t.name === n)) failures.push('NEAR ' + a + ': no test ' + n);
  if (its) notes.push(...its.notes(rt, of));
  notes.push(cases.length + ' paths checked; ' + tests.length + ' tests read as entries');
  return { failures, notes };
}

module.exports = { rules, areasOf, WORDS, LAYOUT, NEAR, CASES, selfCheck };
