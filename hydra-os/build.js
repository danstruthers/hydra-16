#!/usr/bin/env node
// ****************************************************************************
// build.js - builds HydraOS (docs/design/reimplementation-from-scratch.md, phase 0) on the base (../base: the kernel,
// the system calls, the parts every system on it shares; docs/design/plans/BASE.md):
//   1. the base            ../base/build.js: the jump table, the error codes, hydra.inc (../base/obj), and the kernel,
//                          ../base/bin/bios.bin, copied to bin/bios.bin (the same BIOS ROM, byte for byte)
//   2. tools/apigen.js     the languages' bindings to the calls, the reference, the libraries' (spec/numbers.def,
//                          asm.def, idml.def, sha.def)
//   3. the modules         the C library in the ROM, sdk/c/clib.def -> obj/modules/clib.bin, and obj/sdk/c/hydra-rom.lib and
//                          hydra-rom.cfg, a C program's link with it (../base/tools/romlib.js; docs/design/plans/CLIB.md:
//                          the ROM disk's C programs and the C samples use it, clibTests has a program each way);
//                          modules/NAME/*.s -> obj/modules/NAME.bin; tests/mod/NAME/*.s -> obj/tests/NAME.bin;
//                          the test RAM programs, tests/ram/NAME/*.s -> obj/tests/NAME.hyx (sdk/asm/hyx2.cfg); the
//                          ROM disk's programs (its bin), programs/NAME/*.s -> obj/programs/NAME.hyx; the SDK's
//                          samples (its sample), sdk/asm/samples/NAME/*.s -> obj/samples/NAME.hyx; each checked:
//                          only the kernel writes T, V and W (../base/tools/check.js); and HyForth's libraries,
//                          forthlib/NAME.s -> obj/forthlib/NAME.fl (tools/forthlib.js: the core's id patched into
//                          obj/modules/forth.bin first), for the ROM disk's /lib/forth; and hylang's snapshot,
//                          obj/modules/hysnap.bin (tools/hysnap.js: hylang's id patched into obj/modules/hylang.bin,
//                          then its heap with its library loaded, taken in the emulator), if rom.txt has it; and the number
//                          of its compiler of native functions in obj/modules/native.bin and obj/hylib/natload.hl (tools/nativeid.js)
//   4. the paged ROM       modules/rom.txt (and the games' own, ../games/rom.txt) -> bin/prom0.bin, prom1.bin ... (../base/tools/romimg.js): a 512K image for
//                          each socket it fills, in order, as many as it needs; with the hardware test in bank 1
//                          (../base/hwtest) and the ROMs' checksums for it, and the ROM
//                          disk's volume after the modules (romfs/romfs.txt: ../base/tools/romfs.js), each file read back;
//                          rom.txt's game modules in the game ROM chip, U36: bin/gamerom.bin (a game's change that
//                          chip's alone)
//   5. the budgets         sizes, and room left (../base/tools/budget.js); and the games' room (theirs to say: each C
//                          game's main RAM free, its overlays' and swapped parts'): the build failed if one of
//                          Dingus Quest Zero's tasks, or the theme compiler or generator, has less main RAM free
//                          than its floor (../games/dq0/tools/task.js's FLOORS)
//   6. the SDK             bin/sdk/asm: the assembly SDK whole, to take away (sdk/asm, the generated hydra.inc and
//                          numbers.inc, asmlib.inc, idmllib.inc, shalib.inc, the samples' sources); the C library, obj/sdk/c/hydra.lib (cc65's none.lib
//                          with sdk/c/lib's modules), and bin/sdk/c: the C SDK whole (sdk/c, the generated
//                          hydracalls.h, numdefs.h and asmdefs.h, the library, and the link with the one in the paged
//                          ROM, the samples' sources)
// What's in ../games is built with it if it's there (tools/addon.js: programs, bank programs, modules, a library for the
// SDK, files for the ROM disk and the card); without that folder, HydraOS alone.
// A program's folder (programs/, tests/ram/, a sample's) with a .c in it is a C program: its .c and .s files compiled
// (cc65 -t none) and linked with the C library and sdk/c/hydra.cfg (sdk/c/README.md); the C samples are
// sdk/c/samples/NAME -> obj/samples/c/NAME.hyx.
// and obj/build.json: the options it was built with ({ acia }: sim/test.js's budgets can depend on them).
// The kernel for each serial chip U3 can be (Rockwell's R65C51, WDC's W65C51N: the kernel's ACIA_CHIP, its alone), the
// rest once (GAME-CRITIQUE.md's 7.2, 2026-11-17: before, all of it twice, the rest coming out the same), and the images
// named for the chip where they differ (../base/tools/images.js): the BIOS ROM's,
// bin/bios_rockwell.bin and bios_wdc.bin (and a 1.8D board's, bios18_rockwell.bin and bios18_wdc.bin), and the base's the same way in ../base/bin; the rest one file each (prom0.bin, prom1.bin, prom2.bin,
// gamerom.bin, sdcard.img).  obj/ is the last build's: the Rockwell one's, unless --acia wdc.
// cc65's, ca65's and od65's runs are kept in obj/cache (../base/tools/objcache.js: each by a hash of everything it
// read, the tool's own file, its flags and the environment it reads), and a run whose inputs are all as they were
// isn't run again; cc65 and ca65 are given the repository's files by their names from here (../base's, from there),
// so what they make, and the cache, are the same wherever the tree is.
//
// Usage: node build.js [--acia rockwell|wdc] [--both] [--no-cache | --clean] [--quiet]
//   --acia: the chip whose build is the last, its objects left in obj/ for the tests (rockwell unless it's wdc: a WDC W65C51N, with its TDRE bug's workaround); --both: the whole build
//   for each chip, as before (the check that nothing but the BIOS ROM depends on the chip); --no-cache: every tool
//   run, nothing kept; --clean: the cache emptied first (every tool run, and kept)
//        node build.js games [--no-cache | --clean] [--quiet]
//   only what the games (../games) are made of, on the last whole build (buildGames): for a change there; the whole
//   build instead if there's none, or a module of the paged ROM changed (dq0lib is the game's)
//        node build.js prog DIR
//   a RAM program from DIR/*.s (with the SDK: sdk/asm/README.md), or DIR/*.c and *.s (a C program: sdk/c/README.md),
//   into DIR/NAME.hyx, NAME the folder's; with a file clib in DIR that says rom, a C program that uses the C library in
//   the paged ROM (docs/design/plans/CLIB.md: only on a ROM with this one or a later), not a copy of its own
// The cc65 tools: the base's (../base/build.js's tool (): $CC65_BIN, else $CC65_HOME/bin, else its CC65_DIR's bin on
// Windows, ../base/tools/cc65/win64_hydra/bin in the repository, else the PATH); cc65's own folders (include, asminc,
// lib): $CC65_HOME, else the folder above its tools'.  The assembler's CPU is the W65C02 (WAI, STP), the compiler's the 65C02.
// From Node: require('./build.js').buildBoth(opts) does the same, and gives what the last build made; build(opts)
// builds for opts.acia alone, its images bin/bios.bin, bios18.bin, prom0.bin ... (buildBoth names them); buildGames(opts) the
// games' build.
'use strict';
const fs = require('fs');
const path = require('path');
const base = require('../base/build.js');
const { addon, ...addons } = require('./tools/addon.js');   // (The games, if they're there: ../games)
const apigen = require('./tools/apigen.js');
const mantext = require('./tools/mantext.js');
const romimg = require('./tools/romimg.js');
const sdcard = require('./tools/sdcard.js');
const forthlib = require('./tools/forthlib.js');
const hysnap = require('./tools/hysnap.js');
const nativeid = require('./tools/nativeid.js');
const budget = require('../base/tools/budget.js');
const objcache = require('../base/tools/objcache.js');

const ROOT = __dirname;
const at = (...p) => path.join(ROOT, ...p);
const atBase = (...p) => path.join(base.ROOT, ...p);

const { tool, folders, sources } = base;
const CA65 = tool('ca65'), LD65 = tool('ld65');

// A tool run, or several (the base's), the repository's files named from here
const run = (exe, args) => base.run(exe, args, ROOT), runAll = (exe, list) => base.runAll(exe, list, ROOT);
const mkdir = d => fs.mkdirSync(d, { recursive: true });

// Assemble files into objdir.  OUT: the objects
function assemble(files, objdir, includes, defines) {
  mkdir(objdir);
  const objs = files.map(f => path.join(objdir, path.basename(f, '.s') + '.o'));
  runAll(CA65, files.map((f, i) => ['--cpu', 'W65C02', '-g', ...includes.flatMap(i => ['-I', i]), ...defines.flatMap(d => ['-D', d]),
    '-l', objs[i].replace(/\.o$/, '.lst'), '-o', objs[i], f]));
  return objs;
}

// HydraOS's includes, then the base's (its hydra.inc, the SDK's core, the hardware's, errors.inc): a module's, a
// program's; a test module's, the base's testlib.inc too
const INCLUDES = [at('sdk', 'asm'), at('lib'), ...base.INCLUDES, at('obj', 'gen'), atBase('tests', 'mod')];

// A module or a RAM program (the base's buildModule: ../base/modules/moduleN.cfg, ../base/sdk/asm/hyx2.cfg), with
// HydraOS's includes and the base's, and what apigen makes (forth's sys- words: obj/gen/forthsys.inc); a test RAM
// program's, tests/mod's too (testlib.inc).  OUT: its image (a Buffer)
function buildModule(dir, objdir, defines, ram = false, libs = {}) {
  return base.buildModule(dir, objdir, defines, ram, libs, ram ? [...INCLUDES, at('tests', 'mod')] : INCLUDES);
}

// ---- The C target (the base's: ../base/tools/ctarget.js, its library ../base/sdk/c/lib), with HydraOS's headers (sdk/c/
// include: its hydra.h, conio's keys and the windows' calls with the base's) and its library modules (sdk/c/lib: conio,
// sound, the Vera X, system, the numbers and a printf that writes them ...), the add-on's too: obj/sdk/c/hydra.lib
const CLIB = addon.clib || {};
const C = base.cTarget({ root: ROOT, gen: at('obj', 'gen'), out: at('obj', 'sdk', 'c'), asm: [at('sdk', 'asm')],
  include: [at('sdk', 'c', 'include'), CLIB.include].filter(Boolean), lib: [at('sdk', 'c', 'lib'), CLIB.lib].filter(Boolean),
  def: at('sdk', 'c', 'clib.def'),
  task: (dir, objdir, extra) => addon.build && ofAddon(dir) ? addon.build.task(KIT, dir, objdir, extra) : null });
const { isC, csources, exportsOf, rooms: childRooms, CHILD_ROOM, program: cprog, child: buildChild, lib: clib } = C;

// The C library in the paged ROM (sdk/c/clib.def: ../base/tools/romlib.js), the module clib: into obj/modules, its map
// and labels too, as any module's.  OUT: its image
function clibRom(say) {
  const r = C.rom(), dir = at('obj', 'modules', 'clib'), { data, bss } = r.ram;
  mkdir(dir);
  fs.writeFileSync(at('obj', 'modules', 'clib.bin'), r.data);
  for (const [f, x] of [[r.map, '.map'], [r.lbl, '.lbl']]) fs.copyFileSync(f, path.join(dir, 'clib' + x));
  say('The C library in the ROM (clib): ' + r.entries + ' entries, ' + r.parts.length + ' of the library\'s parts, ' + r.used + ' bytes (' + r.free +
    ' of its bank free); its RAM ' + (data.used + bss.used) + ' bytes (free: ' + data.free + ' of its data\'s, ' + bss.free + ' of its BSS\'s)');
  return r.data;
}

// What the add-on's steps use of this (tools/addon.js: build)
const KIT = { at, atBase, run, runAll, od65: C.od65, CC65: C.CC65, cc65Home: C.cc65Home, cflags: C.cflags, compileC: C.compile, csources, isC,
  romGame: () => addons.manifest().game };
const ofAddon = dir => { const r = addons.folder && path.relative(addons.folder, path.resolve(dir)); return !!r && !r.startsWith('..') && !path.isAbsolute(r); };

// bin/sdk/asm: the assembly SDK, to take away: sdk/asm's files, the generated hydra.inc, the samples' sources
function sdk() {
  const out = at('bin', 'sdk', 'asm');
  fs.rmSync(out, { recursive: true, force: true });
  mkdir(path.join(out, 'samples'));
  for (const d of [atBase('sdk', 'asm'), at('sdk', 'asm')])     // (The base's, hydra.inc with it, then HydraOS's)
    for (const f of fs.readdirSync(d).filter(f => /\.(inc|s|cfg|md)$/.test(f))) fs.copyFileSync(path.join(d, f), path.join(out, f));
  for (const f of ['module.cfg', 'module2.cfg', 'module3.cfg', 'module4.cfg']) fs.copyFileSync(atBase('modules', f), path.join(out, f));   // (A module's links)
  for (const s of [...folders(at('sdk', 'asm', 'samples')).map(n => at('sdk', 'asm', 'samples', n)), atBase('samples', 'counter')]) {   // (And the base's driver)
    mkdir(path.join(out, 'samples', path.basename(s)));
    for (const f of sources(s)) fs.copyFileSync(f, path.join(out, 'samples', path.basename(s), path.basename(f)));
  }
  // bin/sdk/c: the C SDK (its README, the links, the headers, the base's and then HydraOS's (whose hydra.h takes the
  // place of the base's), lib/hydra.lib, samples; hydra-rom.cfg and lib/hydra-rom.lib, the link with the C library in
  // the paged ROM)
  const c = at('bin', 'sdk', 'c');
  fs.rmSync(c, { recursive: true, force: true });
  for (const d of ['include', 'lib', 'samples']) mkdir(path.join(c, d));
  fs.copyFileSync(at('sdk', 'c', 'README.md'), path.join(c, 'README.md'));
  for (const f of ['hydra.cfg', 'child.cfg']) fs.copyFileSync(atBase('sdk', 'c', f), path.join(c, f));
  for (const d of [atBase('sdk', 'c', 'include'), at('sdk', 'c', 'include'), CLIB.include].filter(Boolean)) for (const f of fs.readdirSync(d)) fs.copyFileSync(path.join(d, f), path.join(c, 'include', f));
  for (const f of ['hydra.lib', 'hydra-rom.lib']) fs.copyFileSync(at('obj', 'sdk', 'c', f), path.join(c, 'lib', f));
  fs.copyFileSync(at('obj', 'sdk', 'c', 'hydra-rom.cfg'), path.join(c, 'hydra-rom.cfg'));
  for (const s of csamples()) {
    mkdir(path.join(c, 'samples', path.basename(s)));
    for (const f of csources(s)) fs.copyFileSync(f, path.join(c, 'samples', path.basename(s), path.basename(f)));
  }
}

// The folders in one, whole; the C SDK's samples (the add-on's too)
const inside = dir => dir ? folders(dir).map(n => path.join(dir, n)) : [];
const csamples = () => [at('sdk', 'c', 'samples'), CLIB.samples].flatMap(inside);

// A program anywhere (node build.js prog DIR), into dir/NAME.hyx: a C program (dir/*.c and *.s: HYC_CFLAGS, if set, go
// to cc65), or one in assembly, as the base's prog makes it, with HydraOS's includes too.  OUT: its file
function prog(dir) {
  dir = path.resolve(dir);
  apigen.generate(ROOT);
  generated();
  const name = path.basename(dir), od = at('obj', 'prog', name), bin = path.join(dir, name + '.hyx');
  if (isC(dir)) {
    cprog(dir, od, bin, (process.env.HYC_CFLAGS || '').split(/\s+/).filter(Boolean));
    return bin;
  }
  return base.prog(dir, at('obj', 'prog'), INCLUDES);
}

// What the add-on makes before anything of it is compiled, if there's one
const generated = say => addon.build && addon.build.generate(KIT, say);

// The hardware test (paged ROM bank 1) and a rom.txt's list: the base's
const { hwtest, readManifest } = base;

// A program's folder built into objdir: a C program, or one in assembly (the base's program: a RAM program, or a bank
// program if its folder has a file bank).  usual: the C library a C program has if its folder doesn't say (ctarget.js's
// clibOf): "rom" for the ROM disk's and the samples, which are made with the ROM they run on.  A bank program of
// programs/, HydraOS's tools, uses toollib in the paged ROM (TL_ROM: ../base/sdk/asm/toolrom.inc).  OUT: its image
function ramProgram(dir, objdir, defines, usual = 'own') {
  if (path.dirname(dir) === at('programs') && fs.existsSync(path.join(dir, 'bank'))) defines = [...defines, 'TL_ROM'];
  return isC(dir) ? cprog(dir, path.join(objdir, path.basename(dir)), path.join(objdir, path.basename(dir) + '.hyx'), [], C.clibOf(dir, usual))
    : base.program(dir, objdir, defines, [...INCLUDES, at('tests', 'mod')]);
}
// The test RAM programs (tests/ram/NAME, the add-on's too: obj/tests/NAME.hyx).  OUT: { NAME: its image }
function testPrograms(defines) {
  const progs = {};
  for (const d of [at('tests', 'ram'), ...(addon.ram || [])].flatMap(inside)) progs[path.basename(d)] = ramProgram(d, at('obj', 'tests'), defines);
  return progs;
}
// The C library's tests' programs linked the other way too (tests/suites/clib.js runs both): t_clib, t_printf and t_bank
// with the library in the paged ROM (obj/clib/rom/NAME.hyx), the samples ctest and ntest with a copy of their own (obj/clib/own)
const CLIB_TESTS = [...['t_clib', 't_printf', 't_bank'].map(n => ['rom', at('tests', 'ram', n)]), ...['ctest', 'ntest'].map(n => ['own', at('sdk', 'c', 'samples', n)])];
function clibTests() {
  for (const [kind, d] of CLIB_TESTS) {
    const n = path.basename(d), out = at('obj', 'clib', kind), had = exportsOf.get(n);
    cprog(d, path.join(out, n), path.join(out, n + '.hyx'), [], kind);
    if (had) exportsOf.set(n, new Set([...had].filter(x => exportsOf.get(n).has(x))));   // (Its children have to suit both)
  }
}
// The games (the add-on's programs, ../games/NAME: on the SD card), each a C program, and its make.js's data files, if it has one; then each
// make.js's after, if it has one: what wants another game built (dq0's themes, themec's).  bios: the 1.8D board's
// BIOS ROM, which the make.js files run themec on.  OUT: { NAME: its image }
function gamesMade(say, bios, defines) {
  const games = {}, list = addons.programs();
  for (const { name, dir } of list) {
    games[name] = ramProgram(dir, at('obj', 'games'), defines);
    const make = path.join(dir, 'make.js');
    if (fs.existsSync(make)) require(make).build({ dir, objdir: at('obj', 'games', name), say, bios });
  }
  for (const { name, dir } of list) {
    const make = path.join(dir, 'make.js');
    if (fs.existsSync(make) && require(make).after) require(make).after({ dir, objdir: at('obj', 'games', name), say, bios });
  }
  return games;
}
// The bank programs (children: bankprog.h), their callers built: HydraOS's own (bank/), the tests' (hello, the ROM disk's, one of them), then the add-on's; with ready, only those
// whose callers (its parents file) are built already, the rest left for a call after (a clean tree's build: the ROM
// disk's bankrun's hello.bp before the games, whose themes themec compiles in the emulator, its ROM disk read whole:
// romfs/romfs.txt).  What HydraOS's own use of each caller is in obj/bank/CALLER.exp, for the SD card (short: each
// one's loading reads it).  OUT: { NAME: its file }
function childrenMade(ready = false) {
  const children = {}, callers = {};
  for (const [src, od] of [[at('bank'), at('obj', 'bank')], [at('tests', 'bank'), at('obj', 'tests')], ...(addon.banks || []).map(d => [d, at('obj', 'bank')])])
    for (const d of inside(src)) {
      const parents = path.join(d, 'parents');
      if (ready && fs.existsSync(parents) && fs.readFileSync(parents, 'latin1').split(/\s+/).some(p => p && !exportsOf.has(p))) continue;
      const child = children[path.basename(d)] = buildChild(d, od);
      if (src === at('bank')) for (const p of fs.readFileSync(parents, 'latin1').split(/\s+/).filter(Boolean)) (callers[p] = callers[p] || []).push(child);
    }
  for (const p in callers) C.usedExports(at('obj', 'programs', p + '.exp'), callers[p], at('obj', 'bank', p + '.exp'));
  return children;
}
// The games' room said (the add-on's own table), and the bank programs'; a task below its floor fails the build
const HEADROOM = 64;                                     // (Under this many bytes free, room's to be won back: the standing rule)
function roomChecked(games, say) {
  const room = addon.build ? addon.build.room(KIT, Object.keys(games)) : { text: null, faults: [] };
  if (room.text) say(room.text);
  const kids = [...childRooms].sort((a, b) => a[0] < b[0] ? -1 : 1), low = kids.filter(([, r]) => r < HEADROOM);
  say('The bank programs\' room (of a child\'s ' + CHILD_ROOM + ' bytes; ! under ' + HEADROOM + '): ' + kids.map(([n, r]) => n + ' ' + r + (r < HEADROOM ? '!' : '')).join(', ') +
    (low.length ? '\n  headroom: ' + low.map(([n]) => n).join(', ') + ' under ' + HEADROOM + ' bytes free' : ''));
  if (room.faults.length) throw new Error('a game\'s task short of main RAM (below its floor): ' + room.faults.join('; '));
}

// The paged ROM's modules (modules/NAME, the add-on's, and the base's) made again in place, as the whole build makes them (base.buildModule's
// assemble: their objects from the cache, or made anew), and held to what that build left: the first whose objects
// aren't the same byte for byte (an object made anew carries the time of its making), or null.  The games'
// dq0lib .includes games/dq0's lnzp.inc and the hub's numbers (obj/gen/dq0hub_*.inc): a change in games/ can change it
function moduleChanged(defines) {
  for (const [dir, where, inc] of [...[at('modules'), ...(addon.modules || [])].flatMap(inside).map(d => [d, at, INCLUDES]), ...inside(atBase('modules')).map(d => [d, atBase, base.INCLUDES])]) {
    const name = path.basename(dir), od = where('obj', 'modules', name), files = sources(dir);
    const objs = files.map(f => path.join(od, path.basename(f, '.s') + '.o')), was = objs.map(o => fs.existsSync(o) ? fs.readFileSync(o) : null);
    base.assemble(files, od, [...inc, dir, path.dirname(dir)], defines);
    if (objs.some((o, i) => !was[i] || !was[i].equals(fs.readFileSync(o)))) return name;
  }
  return null;
}

// Only what the games are made of, on the last whole build (for a change in ../games): the generated headers, the
// C library, the test RAM programs (the game's t_rules reads its hub.h), the games and their make.js files,
// the bank programs, the games' room, the SD card's image and the browser's page; the BIOS ROM and the paged ROM as
// that build left them, and its chip (obj/build.json).  It's the whole build instead if there's none to
// build on (or it failed), or if a module of the paged ROM is no longer what it was made of (moduleChanged: dq0lib
// is the game's).  OUT: { games } (or buildBoth's)
function buildGames(opt = {}) {
  const say = opt.quiet ? () => {} : s => console.log(s);
  let was = null;
  try { was = JSON.parse(fs.readFileSync(at('obj', 'build.json'), 'utf8')); } catch (e) { /* (None) */ }
  const whole = why => {
    say('(The whole build: ' + why + ')');
    try { return buildBoth(Object.assign({}, opt, was ? { acia: was.acia } : {})); } catch (e) { e.whole = true; throw e; }
  };
  const images = require('../base/tools/images.js'), bad = lastBuildFailed();
  if (!was || (bad && !bad.startsWith(GAMES_FAILED)) || !images.file(ROOT, 'bios', was.acia) || !images.file(ROOT, 'prom0', was.acia) ||
    !fs.existsSync(at('obj', 'tests', 't_rc.bin')))
    return whole('no whole build to build the games on' + (bad && !bad.startsWith(GAMES_FAILED) ? ': the last one failed' : ''));
  const c = base.useCache(at('obj', 'cache'), opt), defines = [];   // (The modules' and programs': none)
  apigen.generate(ROOT);
  generated(say);
  const moved = moduleChanged(defines);
  if (moved) return whole('the paged ROM\'s ' + moved + ' isn\'t what the last whole build made it of');
  clib();
  const rom = at('obj', 'modules', 'clib.bin'), had = fs.existsSync(rom) ? fs.readFileSync(rom) : null;
  if (!had || !clibRom(() => {}).equals(had)) return whole('the C library in the paged ROM (clib) isn\'t what the last whole build made it of');
  testPrograms(defines);
  clibTests();
  for (const dir of ['programs', 'games', 'tests'].map(d => at('obj', d)))   // (The callers the bank programs name:
    for (const f of fs.existsSync(dir) ? fs.readdirSync(dir).filter(f => f.endsWith('.exp')) : [])   //   the whole
      if (!exportsOf.has(f.slice(0, -4))) exportsOf.set(f.slice(0, -4), C.readExports(path.join(dir, f)));   //   build's)
  const games = gamesMade(say, images.bios(ROOT, was.acia, '1.8D'), defines);
  childrenMade();
  roomChecked(games, say);
  const roms = addon.build ? addon.build.modules(KIT) : {};
  if (Object.keys(roms).length) {                       // (A game's code in the paged ROM: the image made again with
    const manifest = addons.manifest(), modules = {};                        //   it, the rest the whole build's)
    for (const n of manifest.modules) if (fs.existsSync(at('obj', 'modules', n + '.bin'))) modules[n] = fs.readFileSync(at('obj', 'modules', n + '.bin'));
    const r = promWritten(Object.assign(modules, roms), manifest, hwtest());
    say('Paged ROM: made again with the games\' code (' + Object.keys(roms).join(', ') + '): ' + romSaid(r));
  }
  sdcard.build(ROOT);
  const card = cardWhole({ bios: images.bios(ROOT, was.acia, '1.8D'), acia: was.acia }, say);
  say('SD card: ' + card.files.length + ' files, ' + card.bytes + ' bytes: bin/sdcard.img, ' + card.size / 1048576 + ' MB');
  const page = require('./sim/web.js').build(at('bin', 'hydra-16.html'));
  say('The emulator in a browser: bin/hydra-16.html, ' + (page.size / 1048576).toFixed(1) + ' MB (sim/web.js); the BIOS ROM and the paged ROM the last whole build\'s');
  const said = base.cacheDone(c);
  if (said) say(said);
  return { games };
}

// The SD card's image, whole: what an add-on's card has that only the built system can make (addon.js's build.card, on
// the machine: boot's bios, prom and acia, and the card's image as it is), then the image again with it.  OUT: sdcard.build's
function cardWhole(machine, say) {
  if (addon.build && addon.build.card) addon.build.card(KIT, machine, at('bin', 'sdcard.img'), say);
  return sdcard.build(ROOT);
}

// The paged ROM's image (romimg.js's) from the modules in rom.txt's order, written to bin/prom0.bin ... (the system's
// chips, U31, U32, U34) and bin/gamerom.bin (the game ROM chip, U36: the games' rom.txt's modules; images.js's chipFile):
// the whole build's, and the games' (a game's code in the paged ROM: made again with it).  An empty socket
// between them has no file.  OUT: romimg.build's
function promWritten(modules, manifest, hwt) {
  for (const n of manifest.modules) if (!modules[n]) throw new Error('modules/rom.txt: no module ' + n);
  const r = romimg.build({ modules: manifest.modules.map(n => ({ file: n, data: modules[n] })), init: manifest.init,
    hwtest: hwt, romfs: addons.romDisk() });
  const { retry, chipFile } = require('../base/tools/images.js');   // (An image held a moment, by a reader or a scanner: again)
  for (const f of fs.readdirSync(at('bin')).filter(f => /^(prom\d*|gamerom)\.bin$/.test(f))) retry(() => fs.rmSync(at('bin', f)));   // (The last build's)
  for (let k = 0; k < r.chips; k++) if (k < r.sysChips || k === romimg.GAME_CHIP)
    retry(() => fs.writeFileSync(at('bin', chipFile(k) + '.bin'), r.image.subarray(k * romimg.CHIP, (k + 1) * romimg.CHIP)));
  return r;
}

// What the paged ROM's image holds, said (romimg.build's): its chips, their files and sockets; the game's modules
// listed in U36 alone (romimg.js's GD_*: the user's, 2026-12-21)
function romSaid(r) {
  const { chipFile } = require('../base/tools/images.js'), SOCKETS = ['U31', 'U32', 'U34'];
  const sys = [...Array(r.sysChips)].map((_, k) => 'bin/' + chipFile(k) + '.bin (' + (SOCKETS[k] || '?') + ')').join(', ');
  const game = r.entries.filter(e => e.game);
  if (!game.length) return r.banks + ' banks of 256, ' + r.chips + ' chip' + (r.chips === 1 ? '' : 's') + ' of 512K: ' + sys;
  return 'the system\'s ' + r.banks + ' banks of ' + romimg.GAME_BANK + ' in ' + sys + '; the game\'s ' + game.reduce((n, e) => n + e.banks, 0) +
    ' of 32 (' + game.map(e => e.name).join(', ') + ') in bin/' + chipFile(romimg.GAME_CHIP) + '.bin, the game ROM chip (U36), its own list of them ' +
    'at $' + romimg.GD_BASE.toString(16).toUpperCase() + ' of bank $' + romimg.GD_BANK.toString(16).toUpperCase() + ' (the module directory, prom0\'s, names none)';
}

// A module's folder, HydraOS's own or the add-on's; none for the base's, and a game's code in the paged ROM
const moduleDir = n => [at('modules'), ...(addon.modules || [])].map(d => path.join(d, n)).find(d => fs.existsSync(d));

function build(opt = {}) {
  const say = opt.quiet ? () => {} : s => console.log(s);
  const defines = [];                                         // (The modules' and programs': none)

  // The base: the kernel, its BIOS ROM's images (../base/bin/bios.bin, bios18.bin) ours too
  const baseBuilt = base.build(Object.assign({}, opt, { noReport: true }));
  apigen.generate(ROOT);
  mantext.generate(ROOT);
  generated(say);                                         // (The game's numbers, before the test RAM programs (its t_rules
  mkdir(at('bin'));                                       //   reads hub.h) and the games)
  for (const f of ['bios.bin', 'bios18.bin']) fs.copyFileSync(atBase('bin', f), at('bin', f));

  // The C library (the C programs need it), the modules, the test modules and the test RAM programs
  clib();
  const ram = (dir, objdir) => ramProgram(dir, objdir, defines, 'rom');
  const modules = {}, tests = {}, programs = {}, samples = {};
  mkdir(at('obj', 'modules'));                          // The base's modules (storage, kdev, ser, wozmon) as HydraOS's too:
  for (const [n, data] of Object.entries(baseBuilt.modules)) {  //   in obj/modules with its own, for the tools that read them
    modules[n] = data;                                          //   there, each one's labels and map with it
    fs.writeFileSync(at('obj', 'modules', n + '.bin'), data);
    fs.rmSync(at('obj', 'modules', n), { recursive: true, force: true });
    mkdir(at('obj', 'modules', n));
    for (const x of ['.lbl', '.map', '.dbg']) fs.copyFileSync(atBase('obj', 'modules', n, n + x), at('obj', 'modules', n, n + x));
  }
  modules.clib = clibRom(say);
  for (const d of [at('modules'), ...(addon.modules || [])].flatMap(inside)) modules[path.basename(d)] = buildModule(d, at('obj', 'modules'), defines, false, modules);
  if (fs.existsSync(at('tests', 'mod')))
    for (const d of fs.readdirSync(at('tests', 'mod'), { withFileTypes: true }).filter(d => d.isDirectory()))
      tests[d.name] = buildModule(at('tests', 'mod', d.name), at('obj', 'tests'), defines);
  const progs = testPrograms(defines);
  if (fs.existsSync(at('programs')))
    for (const d of fs.readdirSync(at('programs'), { withFileTypes: true }).filter(d => d.isDirectory()))
      programs[d.name] = ram(at('programs', d.name), at('obj', 'programs'));
  for (const d of fs.readdirSync(at('sdk', 'asm', 'samples'), { withFileTypes: true }).filter(d => d.isDirectory())) {
    samples[d.name] = ram(at('sdk', 'asm', 'samples', d.name), at('obj', 'samples'));
  }
  for (const s of csamples()) samples['c/' + path.basename(s)] = ram(s, at('obj', 'samples', 'c'));
  clibTests();
  // What the ROM disk has of the build's (romfs/romfs.txt: HyForth's libraries, obj/forthlib; the bank programs whose
  // callers are built, tests/bank's hello) before the games: themec boots a ROM with it to compile their themes (a
  // clean tree's build failed there, 2026-11-19)
  nativeid.build({ root: ROOT, modules });                   // (The compiler of hylang's native functions: its number, in the files it saves)
  forthlib.build({ root: ROOT, modules, assemble: (files, od, inc) => assemble(files, od, inc, defines), ld65: args => run(LD65, args) });
  childrenMade(true);
  const games = gamesMade(say, baseBuilt.bios, defines);
  childrenMade();
  roomChecked(games, say);
  if (addon.build) Object.assign(modules, addon.build.modules(KIT));   // (A game's code in the paged ROM: its rom.txt names its module)
  sdk();
  sdcard.build(ROOT);                                       // The SD card's image (bin/sdcard.img): the samples, the songs, the benchmarks

  // hylang's snapshot (the module hysnap: its heap with its library loaded, taken in the emulator), then the paged ROM
  const manifest = addons.manifest();
  const hwt = hwtest(), bios = baseBuilt.bios;                // (The 1.8D's BIOS: the snapshot's machine is one)
  if (manifest.modules.includes('hysnap')) {
    const s = hysnap.build({ root: ROOT, modules, names: manifest.modules, rc: tests.t_rc, hwtest: hwt, bios });
    say('hylang\'s snapshot (hysnap): ' + s.bytes + ' bytes, ' + s.pages + ' pages of cells and ' + s.blobBytes + ' bytes of blobs; hylang\'s id $' +
      s.id.toString(16).toUpperCase().padStart(4, '0'));
  }
  for (const n of manifest.modules) if (!modules[n]) throw new Error('modules/rom.txt: no module ' + n);
  // The small modules packed (the base's pack; after the snapshot, so its banks are known too), into obj/modules (a
  // base module's too: kdev's)
  base.pack(modules, manifest.modules, n => moduleDir(n) ? { dir: moduleDir(n), objdir: at('obj', 'modules') }
    : { dir: atBase('modules', n), objdir: atBase('obj', 'modules') }, at('obj', 'modules'), romimg.plan);
  // The default namespace, whole: nslib.s reads no more of the file than its buffer's bytes, and nothing would say so
  // (December 2026: two branches' lines, each within it, put together weren't, and /grid was gone)
  const nsMax = +/^NS_BUF_MAX\s*=\s*(\d+)/m.exec(fs.readFileSync(at('sdk', 'asm', 'nslib.s'), 'latin1'))[1];
  const nsSize = fs.statSync(at('romfs', 'lib', 'namespace')).size;
  if (nsSize > nsMax) throw new Error('romfs/lib/namespace: ' + nsSize + ' bytes, and nslib.s reads ' + nsMax + ' (NS_BUF_MAX)');
  const rom = promWritten(modules, manifest, hwt), { entries, disk } = rom;
  fs.writeFileSync(at('obj', 'build.json'), JSON.stringify({ acia: opt.acia || 'rockwell' }) + '\n');
  const card = cardWhole({ bios, prom: rom.image, acia: opt.acia }, say);

  const report = budget.report(base.ROOT, { modules, tests, progs, programs, samples, games, entries });
  say(report.text);
  if (disk) {
    const bytes = disk.files.reduce((n, f) => n + f.size, 0), used = disk.volume.length / 512, first = disk.start / 32;
    say('ROM disk: ' + disk.files.length + ' files, ' + bytes + ' bytes; its volume uses ' + used + ' of ' + disk.blocks + ' blocks (paged ROM banks ' +
      first + '-' + (first + disk.blocks / 32 - 1) + ', in socket order); every file read back as its source');
  }
  say('SD card: ' + card.files.length + ' files, ' + card.bytes + ' bytes (the samples, the songs, the pages, the benchmarks): bin/sdcard.img, ' + card.size / 1048576 + ' MB');
  say('Paged ROM: ' + romSaid(rom));
  return { modules, tests, progs, programs, samples, games, manifest, report };
}

// Both chips' builds, and their images (the base's buildBoth): HydraOS's bin (its card's image too) and the base's
const IMAGE_NAMES = /^(bios(18)?|prom\d+|gamerom)(_(rockwell|wdc))?\.bin$|^sdcard(_(rockwell|wdc))?\.img$/;
function buildBoth(opt = {}) {
  const c = base.useCache(at('obj', 'cache'), opt);
  const r = base.buildBoth(opt, build, [[at('bin'), IMAGE_NAMES], [atBase('bin'), base.IMAGE_NAMES]]);
  const page = require('./sim/web.js').build(at('bin', 'hydra-16.html'));   // (The emulator in one page, from them)
  if (!opt.quiet) console.log('The emulator in a browser: bin/hydra-16.html, ' + (page.size / 1048576).toFixed(1) + ' MB (sim/web.js)');
  for (const edition of Object.keys(sdcard.EDITIONS)) {       // (Each class's card, and its page: no games, and the class's language the shell)
    sdcard.build(ROOT, undefined, edition);
    require('./sim/web.js').build(at('bin', sdcard.pageFile(edition)), edition);
    if (!opt.quiet) console.log('For a ' + sdcard.EDITIONS[edition].language + ' class: bin/' + sdcard.cardFile(edition) + ' and bin/' + sdcard.pageFile(edition));
  }
  const said = base.cacheDone(c);
  if (said && !opt.quiet) console.log(said);
  return r;
}

// The last build's failure kept (obj/build.failed, its error), so no test, tier or soak runs on the images it left
// behind, the last good build's (sim/test.js's and soak.js's built check, 2026-11-06: the lead's, 47 tests run on a
// stale dq0); a good build takes it away.  A C, assembler or linker error fails the build (run's: their tools' status)
function failed(why) {
  const f = at('obj', 'build.failed');
  if (why === null) { if (fs.existsSync(f)) fs.unlinkSync(f); return; }
  mkdir(at('obj'));
  fs.writeFileSync(f, why + '\n');
}
const GAMES_FAILED = '(the games\' build) ';             // (Its failure's mark: a games' build may go on from it)
function lastBuildFailed() {
  const f = at('obj', 'build.failed');
  return fs.existsSync(f) ? fs.readFileSync(f, 'utf8').split('\n')[0] : null;
}

if (require.main === module) {
  const a = process.argv.slice(2), opt = {};
  if (a[0] === 'prog') {
    if (a.length !== 2) { console.error('usage: node build.js prog DIR'); process.exit(2); }
    try { base.useCache(at('obj', 'cache')); console.log(path.relative(process.cwd(), prog(a[1]))); base.cacheDone(objcache.current()); }
    catch (e) { console.error('build: ' + e.message); process.exit(1); }
    process.exit(0);
  }
  const games = a[0] === 'games';
  if (games && !addons.folder) { console.error('build: no games to build (no ../games/hydraos.js)'); process.exit(2); }
  const usage = 'usage: node build.js [--acia rockwell|wdc] [--both] [--no-cache | --clean] [--quiet]\n' +
    '       node build.js games [--no-cache | --clean] [--quiet]\n       node build.js prog DIR';
  for (let i = games ? 1 : 0; i < a.length; i++) {
    if (a[i] === '--acia' && !games) opt.acia = a[++i];
    else if (a[i] === '--both' && !games) opt.both = true;
    else if (a[i] === '--quiet') opt.quiet = true;
    else if (a[i] === '--no-cache') opt.cache = false;
    else if (a[i] === '--clean') opt.clean = true;
    else { console.error(usage); process.exit(2); }
  }
  try { if (games) buildGames(opt); else buildBoth(opt); }
  catch (e) { failed((games && !e.whole ? GAMES_FAILED : '') + e.message); console.error('build: ' + e.message); process.exit(1); }
  failed(null);
}

module.exports = { build, buildBoth, buildGames, buildModule, childrenMade, readManifest, hwtest, prog, clib, clibRom: C.rom, cprog, CC65: C.CC65, cc65Home: C.cc65Home, lastBuildFailed };
