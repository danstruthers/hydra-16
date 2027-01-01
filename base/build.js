#!/usr/bin/env node
// ****************************************************************************
// build.js - builds the base (docs/design/plans/BASE.md): the Hydra-16's kernel, the system calls
// and the parts every system on it shares:
//   1. tools/apigen.js     spec/api.def, errors.def -> the jump table, the error codes and texts, api.json (obj/gen),
//                          and the SDKs' hydra.inc (sdk/asm), hydracalls.h and oserrmap.inc (sdk/c), in Git
//   2. the kernel          kernel/*.s and the generated sources, built for each board (BOARD: the two differ in a few
//                          values, not in any address) -> the BIOS ROM's images (tools/biosimg.js), bin/bios.bin (a 2.0A
//                          board's, 512K) and bios18.bin (a 1.8D's, 128K), with the map, labels and debug information in
//                          obj/kernel/ (the same for both, but for those values; the 2.0A's own in obj/kernel20/)
//   3. the modules         modules/NAME/*.s -> obj/modules/NAME.bin: ser (the console's driver, task F), kdev (the
//                          kernel's devices, task E), wozmon (the monitor, init: task 1), and storage (the disks
//                          and HydraFS: for a system whose rom.txt names it); and the test modules,
//                          tests/mod/NAME/*.s -> obj/tests/NAME.bin, and test programs, tests/ram/NAME/*.s ->
//                          obj/tests/NAME.hyx (for a test's card)
//                          and first the C library, sdk/c/lib with cc65's none.lib (tools/ctarget.js) ->
//                          obj/sdk/c/hydra.lib, for those in C, and for a system's programs
//   4. the paged ROM       modules/rom.txt -> bin/prom0.bin (tools/romimg.js): the module directory, the hardware
//                          test in bank 1, the modules, the small ones packed (one 512K chip, as few banks as it
//                          needs; the rest $FF)
//   5. the samples         samples/NAME: a module's, obj/samples/NAME.bin (counter: a driver); a system's, by its own
//                          build.js (tinyos: the smallest there is, docs/09-programming/your-own-os.md)
//   6. the budgets         the BIOS ROM's pages, the modules: used, and room left (tools/budget.js)
// Only the kernel is built for a board: the modules ask the BIOS (BIOS_BOARD: hw.inc), so the paged ROM is one for both.
// And first, once, the emulator's WebAssembly core (sim/core65/make.js: sim/lib/core65.js, in Git), built again only
// when its source has changed and Rust is here (cargo, with the wasm32-unknown-unknown target); else the committed one.
// The kernel for each serial chip U3 can be (ACIA_CHIP, the kernel's alone: Rockwell's R65C51, WDC's W65C51N), the
// rest once (since 2026-11-17, GAME-CRITIQUE.md's 7.2: the modules, the tests' and the paged ROM aren't told the
// chip, and the paged ROM came out the same for both: its drivers ask the BIOS, and the BIOS's checksums are fixed
// at 0, tools/biosimg.js), and the images named for the chip where they differ (tools/images.js): the BIOS ROM's,
// bin/bios_rockwell.bin and bios_wdc.bin (a 1.8D board's bios18_rockwell.bin and bios18_wdc.bin); the paged ROM one
// file, bin/prom0.bin.  --both builds everything for each
// chip, as before, and names any other image that differs.  obj/ is the last build's: the Rockwell one's, unless
// --acia wdc.
// The assembler's runs are kept in obj/cache (tools/objcache.js: by a hash of everything each read), and a run whose
// inputs are all as they were isn't run again: --no-cache runs every one (and keeps none), --clean empties the cache
// first.
// A system on the base (samples/tinyos/build.js, ../hydra-os/build.js) runs this first, and builds its modules, its
// programs and its paged ROM with what this gives: buildModule (a module, or a RAM program, with the base's includes:
// sdk/asm, include, obj/gen, lib), program (a program that's a file: in C, or in assembly a RAM program or a bank
// program), cTarget (a C target with the system's own headers and library modules: tools/ctarget.js), readManifest (a
// rom.txt), pack (the small modules put together in as few banks as they need), hwtest (the hardware test), assemble,
// the cc65 tools.
// The cc65 tools: $CC65_BIN, else $CC65_HOME/bin (as the repository's CI sets it), else CC65_DIR/bin (on Windows),
// else the PATH.  CC65_DIR (below) is the one place the toolchain's folder is named: tools/cc65/win64_hydra, in the
// repository, cc65 as the Hydra builds with it, upstream's 6bd01e8a5 (October 2026) with four fixes of its code
// generator and optimizer (tools/cc65/*.patch: the cc65 clone's branch hydra-optfix), built for 64-bit Windows (its
// VERSION.txt says how; tools/cc65/README.md how to make it again).  Elsewhere, cc65 built from the same source with
// those patches (as the CI builds it), by CC65_HOME or the PATH.  Its ca65 knows WAI and STP as the W65C02's (--cpu
// W65C02), not the 65C02's (Rockwell's) as 2.19's did.  hydra-os/build.js, old/build.js and the tools
// (games/dq0/tests/lib/hubown.js, sim/measure/nprof.js) find the tools by tool () here, or the same way.
//
// Usage: node build.js [--acia rockwell|wdc] [--both] [--no-cache | --clean] [--quiet]
//   --acia: the chip whose build is the last, its objects left in obj/ for the tests (rockwell unless it's wdc: a WDC
//   W65C51N, with its TDRE bug's workaround)
//        node build.js prog DIR
//   a program from DIR, which can be anywhere, into DIR/NAME.hyx, NAME the folder's: in C, from its *.c and *.s (sdk/c/
//   README.md); or in assembly, from its *.s (docs/09-programming/assembly.md): a RAM program, or a bank program if DIR
//   has a file bank ("run", or "task" for a task of its own)
// From Node: require('./build.js').buildBoth(opts) does the same, and gives what the last build made; build(opts)
// builds for opts.acia alone, its images bin/bios.bin, bios18.bin, prom0.bin ... (buildBoth names them); kernels(opts)
// the BIOS ROMs alone.
'use strict';
const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');
const apigen = require('./tools/apigen.js');
const budget = require('./tools/budget.js');
const check = require('./tools/check.js');
const bankcheck = require('./tools/bankcheck.js');
const romimg = require('./tools/romimg.js');
const images = require('./tools/images.js');
const biosimg = require('./tools/biosimg.js');
const objcache = require('./tools/objcache.js');
const ctarget = require('./tools/ctarget.js');

const ROOT = __dirname;
const at = (...p) => path.join(ROOT, ...p);

const CC65_DIR = at('tools', 'cc65', 'win64_hydra');

function tool(name) {
  for (const dir of [process.env.CC65_BIN, process.env.CC65_HOME && path.join(process.env.CC65_HOME, 'bin'),
    process.platform === 'win32' && path.join(CC65_DIR, 'bin')]) {
    if (!dir) continue;
    for (const f of [path.join(dir, name + '.exe'), path.join(dir, name)]) if (fs.existsSync(f)) return f;
  }
  return name;
}
const CA65 = tool('ca65'), LD65 = tool('ld65');

// A tool run; its errors thrown.  cc65 and ca65 are given the repository's files by their names from cwd (so what
// they make names them so: the same wherever the tree is, objcache.js's relative), and run through the cache in
// use, if there's one
function run(exe, args, cwd = ROOT) {
  const cache = objcache.current(), own = objcache.knows(exe), a = own ? objcache.relative(args, cwd) : args;
  try {
    if (cache && own) cache.run(exe, a, cwd);
    else execFileSync(exe, a, { cwd, stdio: ['ignore', 'pipe', 'pipe'] });
  } catch (e) { throw new Error(path.basename(exe) + ' ' + args.filter(a => /\.(s|c|cfg)$/.test(a)).join(' ') + ':\n' + ((e.stderr || '') + (e.stdout || '') || e.message).toString().trim()); }
}
// A tool's runs (each its arguments), in turn; those the cache in use hasn't run first side by side (objcache.js's
// ahead: the runs then taken from it)
function runAll(exe, list, cwd = ROOT) {
  const cache = objcache.current();
  if (cache && objcache.knows(exe) && list.length > 1)
    try { cache.ahead(list.map(a => ({ exe, args: objcache.relative(a, cwd), cwd }))); } catch (e) { /* (Each run in turn, as ever) */ }
  for (const a of list) run(exe, a, cwd);
}
const mkdir = d => fs.mkdirSync(d, { recursive: true });
const folders = dir => fs.existsSync(dir) ? fs.readdirSync(dir, { withFileTypes: true }).filter(d => d.isDirectory()).map(d => d.name) : [];
const sources = dir => fs.readdirSync(dir).filter(f => f.endsWith('.s')).sort().map(f => path.join(dir, f));

// Assemble files into objdir.  OUT: the objects
function assemble(files, objdir, includes, defines) {
  mkdir(objdir);
  const objs = files.map(f => path.join(objdir, path.basename(f, '.s') + '.o'));
  runAll(CA65, files.map((f, i) => ['--cpu', 'W65C02', '-g', ...includes.flatMap(i => ['-I', i]), ...defines.flatMap(d => ['-D', d]),
    '-l', objs[i].replace(/\.o$/, '.lst'), '-o', objs[i], f]));
  return objs;
}

// The base's includes, for a module or a program: the SDK's (hydra.inc, made from spec/, and its core), the
// hardware's, the generated errors.inc, and the sources the base's modules share with HydraOS's (lib: serial.inc ...)
const INCLUDES = [at('sdk', 'asm'), at('include'), at('obj', 'gen'), at('lib')];

// A module's link: modules/module.cfg, or moduleN.cfg for N banks
const moduleCfg = banks => at('modules', banks > 1 ? 'module' + banks + '.cfg' : 'module.cfg');

// A module: the .s files in dir, linked with modules/module.cfg (moduleN.cfg, for N banks), or with dir's own
// NAME.cfg if it has one, whose files %O.LIBRARY are library modules of its own (hylang's: put in libs, by name); or
// a RAM program (ram: assembled with HYX2_RAM, linked with sdk/asm/hyx2.cfg, NAME.hyx).  Its includes: includes
// (the base's, INCLUDES, by default), its own folder and the one above it.  OUT: its image (a Buffer)
function buildModule(dir, objdir, defines, ram = false, libs = {}, includes = INCLUDES) {
  const name = path.basename(dir), od = path.join(objdir, name);
  const objs = assemble(sources(dir), od, [...includes, dir, path.dirname(dir)], ram ? [...defines, 'HYX2_RAM'] : defines);
  const bin = path.join(objdir, name + (ram ? '.hyx' : '.bin'));
  const banks = Math.max(1, ...sources(dir).map(f => Math.max(0, ...[...fs.readFileSync(f, 'latin1').matchAll(/\.segment\s+"CODE([2-8])"/gi)]
    .map(m => +m[1]))));                                      // (Its last bank's CODEn: moduleN.cfg)
  const own = path.join(dir, name + '.cfg');
  const cfg = ram ? at('sdk', 'asm', 'hyx2.cfg') : fs.existsSync(own) ? own : moduleCfg(banks);
  const dbg = path.join(od, name + '.dbg');
  run(LD65, ['-C', cfg, '-o', bin, '-m', path.join(od, name + '.map'), '-Ln', path.join(od, name + '.lbl'), ...(ram ? [] : ['--dbgfile', dbg]), ...objs]);
  const data = fs.readFileSync(bin);
  check.checkModule(name, data, ram ? 0x0800 : data.readUInt16LE(8));       // (Only the kernel writes T, V and W)
  if (!ram) {                                                   // (A module of banks: none uses another's directly)
    const bad = bankcheck.check(fs.readFileSync(dbg, 'latin1'), { root: ROOT });   // (Its sources named from here: run's)
    if (bad.length) throw new Error(name + ': an instruction in one bank uses a label in another (tools/bankcheck.js):\n' +
      bad.map(b => '  ' + path.relative(ROOT, path.resolve(ROOT, b.file)) + ':' + b.line + ': bank ' + b.from + ', ' + b.label + ' bank ' + b.to + ': ' + b.text).join('\n'));
  }
  if (cfg === own) for (const [, lib] of fs.readFileSync(own, 'latin1').matchAll(/"%O\.(\w+)"/g)) {
    const file = path.join(objdir, lib + '.bin');               // (A library module of its own: NAME.bin, as any module)
    fs.renameSync(bin + '.' + lib, file);
    libs[lib] = fs.readFileSync(file);
    check.checkModule(lib, libs[lib], 0xA000);
  }
  return data;
}

// May the module in dir move (be packed in a bank with others: romimg.js's plan)?  A program or a driver of a bank,
// linked by modules/module.cfg; or one whose own link says so (a line "# packable": a library whose callers look for it at
// its page, ME_PAGE; the others are called at $A030)
function packable(dir, data) {
  if (data[33] !== 1) return false;
  const own = path.join(dir, path.basename(dir) + '.cfg');
  return fs.existsSync(own) ? /^# packable\b/m.test(fs.readFileSync(own, 'latin1')) : data[5] === 1 || data[5] === 2;
}

// The module in dir (buildModule's objects in objdir) linked again at page `page` of its bank ($A000 + 256 * page:
// romimg.js's plan), its image, map and labels into outdir.  OUT: its image (as long as it was: the same code, at
// another address)
function relinkModule(dir, objdir, outdir, page, length) {
  const name = path.basename(dir), od = path.join(objdir, name), out = path.join(outdir, name);
  const objs = sources(dir).map(f => path.join(od, path.basename(f).replace(/\.s$/, '.o')));
  mkdir(out);
  const own = path.join(dir, name + '.cfg'), from = fs.existsSync(own) ? own : moduleCfg(1);
  const base = fs.readFileSync(from, 'latin1'), start = 0xA000 + page * 256;
  const text = base.replace(/(ROM:\s+start = )\$A000, size = \$4000/, '$1$' + start.toString(16).toUpperCase() + ', size = $' +
    (0x4000 - page * 256).toString(16).toUpperCase());
  if (page && text === base) throw new Error(from + ': no ROM at $A000 to move');
  const cfg = path.join(out, name + '.cfg'), bin = path.join(outdir, name + '.bin'), dbg = path.join(out, name + '.dbg');
  fs.writeFileSync(cfg, text);
  run(LD65, ['-C', cfg, '-o', bin, '-m', path.join(out, name + '.map'), '-Ln', path.join(out, name + '.lbl'), '--dbgfile', dbg, ...objs]);
  const data = fs.readFileSync(bin);
  if (data.length !== length) throw new Error(name + ': ' + data.length + ' bytes linked at $' + start.toString(16) + ', ' + length + ' at $A000');
  check.checkModule(name, data, start);
  return data;
}

// A paged ROM's modules packed, in as few banks as they need: each program or driver of a bank (packable) linked again
// at the page romimg.js's plan finds it room at (bank 0's, the top of another module's bank, or a bank of its own),
// into outdir; one that's at its page already is left as it is.  modules: { NAME: its image }, the packed ones' put in
// their places; names: the ROM's, in its order (its rom.txt's); where(NAME): { dir, objdir }, its sources' folder and the
// one buildModule put its objects in; plan: romimg.js's, or a system's own (HydraOS's, with its game's chip)
function pack(modules, names, where, outdir, plan = romimg.plan) {
  const pages = plan(names.map(n => ({ file: n, data: modules[n], pack: packable(where(n).dir, modules[n]) })));
  for (const [n, page] of Object.entries(pages)) {
    if (modules[n].readUInt16LE(8) === 0xA000 + page * 256) continue;   // (HX_LOAD: where it's linked now)
    const { dir, objdir } = where(n);
    modules[n] = relinkModule(dir, objdir, outdir, page, modules[n].length);
  }
}

// An o65 file's bytes without ld65's options (its name and version, and the time: an image the same each build; a
// bank program's loader, in its own task, reads its header and text at once)
function o65Bare(m) {
  let p = 26;
  while (m[p]) p += m[p];
  return Buffer.concat([m.subarray(0, 26), Buffer.from([0]), m.subarray(p + 1)]);
}

// A bank program (docs/design/plans/RUN.md: dir/bank says so, "run", or "task" for one that runs only in a task of its
// own): dir/*.s assembled with HYX2_BANK and linked by sdk/asm/bank.cfg into an o65 module at $8000, its file
// (objdir/NAME.hyx) a copy of its own HYX2 header (HF_BANK set, and HF_TASK) then the module.  OUT: its file's bytes
const HF_BANK = 0x04, HF_TASK = 0x08;
function bankProgram(dir, objdir, defines, includes = INCLUDES) {
  const name = path.basename(dir), od = path.join(objdir, name), kind = fs.readFileSync(path.join(dir, 'bank'), 'latin1').trim().split(/\s+/)[0];
  if (kind !== 'run' && kind !== 'task') throw new Error(name + '/bank: "run" or "task", not "' + kind + '"');
  const objs = assemble(sources(dir), od, [...includes, dir, path.dirname(dir)], [...defines, 'HYX2_BANK']);
  const o65 = path.join(od, name + '.o65');
  run(LD65, ['-C', at('sdk', 'asm', 'bank.cfg'), '-o', o65, '-m', path.join(od, name + '.map'), '-Ln', path.join(od, name + '.lbl'), ...objs]);
  const m = fs.readFileSync(o65);
  let p = 26;                                                   // (Its text: past the o65 header and its options)
  while (m[p]) p += m[p];
  const hdr = Buffer.from(m.subarray(p + 1, p + 49));
  if (hdr.toString('latin1', 0, 4) !== 'HYX2') throw new Error(name + ': a bank program\'s text starts with its HYX2 header');
  hdr[6] |= HF_BANK | (kind === 'task' ? HF_TASK : 0);
  const w = i => m[i] | m[i + 1] << 8, room = w(10) + w(14) + w(18) + 41 + w(22) + w(14);   // (In its bank: its image, BSS,
  hdr.writeUInt16LE(48 + 27 + w(10) + w(14), 10);               // (HX_LENGTH: its file's bytes to its data's end)
  if (room > 0x1E00) throw new Error(name + ": a bank program, its frame and its data's copy are " + room + " bytes, past a bank's 7,680");   //   frame and data's copy)
  const out = Buffer.concat([hdr, o65Bare(m)]);
  fs.writeFileSync(path.join(objdir, name + '.hyx'), out);
  return out;
}

// The C target (tools/ctarget.js): the base's own, its library obj/sdk/c/hydra.lib; and one for a system on the base, with
// its places (its headers, its additions to the library)
const TOOLS = { tool, run, runAll, o65Bare };
const C = ctarget(TOOLS, { root: ROOT, gen: at('obj', 'gen'), out: at('obj', 'sdk', 'c') });
const cTarget = places => ctarget(TOOLS, Object.assign({ core: C }, places));

// A program that's a file (not a module in the paged ROM), built from dir into objdir/NAME.hyx: a C program if it has a
// .c file (its .c and .s files, with the base's C library); else from its .s files, a bank program if the folder has a
// file bank, or a RAM program.  OUT: its file's bytes
function program(dir, objdir, defines = [], includes = INCLUDES) {
  if (C.isC(dir)) return C.program(dir, path.join(objdir, path.basename(dir)), path.join(objdir, path.basename(dir) + '.hyx'));
  if (!sources(dir).length) throw new Error(dir + ': no .c or .s files');
  return fs.existsSync(path.join(dir, 'bank')) ? bankProgram(dir, objdir, defines, includes) : buildModule(dir, objdir, defines, true, {}, includes);
}

// node build.js prog DIR: the program in dir, which can be anywhere, into dir/NAME.hyx, NAME the folder's (its objects
// in objdir).  OUT: its file
function prog(dir, objdir = at('obj', 'prog'), includes = INCLUDES) {
  dir = path.resolve(dir);
  apigen.generate(ROOT);
  const file = path.join(dir, path.basename(dir) + '.hyx');
  fs.writeFileSync(file, program(dir, objdir, [], includes));
  return file;
}

// The hardware test (hwtest/: hwtest.s, which includes the others), paged ROM bank 1 whole: built, into obj/hwtest; and
// as the last build left it
const HWTEST_IMAGE = at('obj', 'hwtest', 'hwtest.bin');
function buildHwtest() {
  const od = at('obj', 'hwtest'), objs = assemble([at('hwtest', 'hwtest.s')], od, [at('include'), at('hwtest')], []);
  run(LD65, ['-C', at('hwtest', 'hwtest.cfg'), '-o', HWTEST_IMAGE, '-m', path.join(od, 'hwtest.map'), '-Ln', path.join(od, 'hwtest.lbl'),
    '--dbgfile', path.join(od, 'hwtest.dbg'), ...objs]);
}
const hwtest = () => fs.readFileSync(HWTEST_IMAGE);

// A rom.txt: { init, modules: [names], game: [names] } ("game NAME": a game's module, in modules too, in its own
// chip, U36: romimg.js's game)
function readManifest(file) {
  const m = { init: null, modules: [], game: [] };
  fs.readFileSync(file, 'latin1').split(/\r?\n/).forEach((raw, i) => {
    const line = raw.replace(/;.*/, '').trim();
    if (!line) return;
    const [what, name] = line.split(/\s+/);
    if (what === 'init') m.init = name;
    else if (what === 'module') m.modules.push(name);
    else if (what === 'game') { m.modules.push(name); m.game.push(name); }
    else throw new Error(file + ':' + (i + 1) + ': "init NAME", "module NAME" or "game NAME"');
  });
  return m;
}

// The kernel, for a board (BOARD: hw.inc's BOARD_18 or BOARD_20) and opt.acia's chip, in obj/NAME.  OUT: its link (4K
// pages: kernel/bios.cfg), and its labels' file's text
function kernel(opt, board, name) {
  const kobj = at('obj', name);
  const kfiles = [...sources(at('kernel')), at('obj', 'gen', 'jumptable.s'), at('obj', 'gen', 'errtext.s')];
  const objs = assemble(kfiles, kobj, [at('include'), at('obj', 'gen'), at('kernel')], ['ACIA_CHIP=' + (opt.acia === 'wdc' ? 1 : 0), 'BOARD=' + board]);
  const link = path.join(kobj, 'pages.bin'), kdbg = path.join(kobj, 'bios.dbg'), lbl = path.join(kobj, 'bios.lbl');
  run(LD65, ['-C', at('kernel', 'bios.cfg'), '-o', link, '-m', path.join(kobj, 'bios.map'), '-Ln', lbl, '--dbgfile', kdbg, ...objs]);
  const bad = bankcheck.kernelCheck(fs.readFileSync(kdbg, 'latin1'), { root: ROOT });   // (No page uses another's directly)
  if (bad.length) throw new Error('the kernel: an instruction on one BIOS ROM page uses a label on another (tools/bankcheck.js; 100: the fixed page):\n' +
    bad.map(b => '  ' + path.relative(ROOT, path.resolve(ROOT, b.file)) + ':' + b.line + ': page ' + b.from + ', ' + b.label + ' page ' + b.to + ': ' + b.text).join('\n'));
  return { link: fs.readFileSync(link), labels: fs.readFileSync(lbl, 'latin1') };
}

// A label file's addresses in the ROM (its constants, a board's values, left out)
const romLabels = text => text.split(/\r?\n/).filter(l => /^al 00[EF]/.test(l) && !/ \.(TICK_LATCH|CHAR_CYCLES)$/.test(l)).sort().join('\n');

// The kernel for opt.acia's chip, for each board: the same addresses, so the tests and the tools read either's labels
// (obj/kernel's).  OUT: the BIOS ROMs' images, by their files' names in bin/, written there too
function kernels(opt = {}) {
  apigen.generate(ROOT);
  mkdir(at('bin'));
  const k20 = kernel(opt, 0x80, 'kernel20'), k18 = kernel(opt, 0, 'kernel');
  if (romLabels(k20.labels) !== romLabels(k18.labels)) throw new Error('the kernel: its addresses are not the same for the two boards (BOARD: values may depend on it, no routine\'s length)');
  const out = { 'bios.bin': biosimg.image20(k20.link), 'bios18.bin': biosimg.image18(k18.link) };
  for (const f of Object.keys(out)) fs.writeFileSync(at('bin', f), out[f]);
  return out;
}

function build(opt = {}) {
  const say = opt.quiet ? () => {} : s => console.log(s);

  // The kernel, for each board (the 1.8D's: the checksums' table is its, the same for every BIOS)
  const bios = kernels(opt)['bios18.bin'];
  fs.writeFileSync(at('obj', 'build.json'), JSON.stringify({ acia: opt.acia || 'rockwell' }) + '\n');

  buildHwtest();

  // The base's modules (modules/NAME/*.s: obj/modules/NAME.bin)
  const modules = {};
  for (const n of folders(at('modules'))) modules[n] = buildModule(at('modules', n), at('obj', 'modules'), [], false, modules);
  // The C library (sdk/c: obj/sdk/c/hydra.lib)
  C.lib();
  // Its test modules (tests/mod/NAME: obj/tests/NAME.bin; testlib.inc theirs, and HydraOS's test modules'), its test
  // programs (tests/ram/NAME: obj/tests/NAME.hyx, on the tests' cards), and the bank programs of the C ones (tests/bank/
  // NAME: obj/tests/NAME.bp)
  const tests = {}, progs = {};
  for (const n of folders(at('tests', 'mod'))) tests[n] = buildModule(at('tests', 'mod', n), at('obj', 'tests'), []);
  for (const n of folders(at('tests', 'ram'))) progs[n] = program(at('tests', 'ram', n), at('obj', 'tests'), [], [...INCLUDES, at('tests', 'mod')]);
  for (const n of folders(at('tests', 'bank'))) C.child(at('tests', 'bank', n), at('obj', 'tests'));

  // The base's paged ROM: its rom.txt's modules, packed, and its init
  const manifest = readManifest(at('modules', 'rom.txt'));
  for (const n of manifest.modules) if (!modules[n]) throw new Error('modules/rom.txt: no module ' + n);
  pack(modules, manifest.modules, n => ({ dir: at('modules', n), objdir: at('obj', 'modules') }), at('obj', 'modules'));
  const { image, chips } = romimg.build({ modules: manifest.modules.map(n => ({ file: n, data: modules[n] })), init: manifest.init,
    hwtest: hwtest() });
  for (const f of fs.readdirSync(at('bin')).filter(f => /^prom\d*\.bin$/.test(f))) fs.rmSync(at('bin', f));   // (The last build's)
  for (let k = 0; k < chips; k++) fs.writeFileSync(at('bin', 'prom' + k + '.bin'), image.subarray(k * romimg.CHIP, (k + 1) * romimg.CHIP));
  const made = { bios, modules, tests, progs, manifest };

  // The samples (samples/NAME): a module (counter, a driver: obj/samples/NAME.bin), or a whole system, which has a
  // build.js (tinyos: its own bin/)
  made.samples = {};
  for (const n of folders(at('samples')))
    if (fs.existsSync(at('samples', n, 'build.js'))) require(at('samples', n, 'build.js')).build(made);
    else made.samples[n] = buildModule(at('samples', n), at('obj', 'samples'), []);
  if (!opt.noReport) {
    say(budget.report(ROOT, { modules: Object.assign({}, modules, Object.fromEntries(Object.entries(made.samples).map(([n, d]) => ['sample ' + n, d]))), tests, progs }).text);
    say('Paged ROM: ' + manifest.modules.join(', ') + ' (init ' + manifest.init + '): bin/prom0.bin');
  }
  return made;
}

// A build's images in dir (names: a RegExp), its plain ones (NAME.bin, not NAME_rockwell.bin ...), read and removed
const IMAGE_NAMES = /^(bios(18)?|prom\d+)(_(rockwell|wdc))?\.bin$/;
function takeImages(dir, names) {
  const out = {};
  for (const f of fs.readdirSync(dir).filter(f => names.test(f) && !/_(rockwell|wdc)\./.test(f))) {
    out[f] = images.retry(() => fs.readFileSync(path.join(dir, f)));
    images.retry(() => fs.rmSync(path.join(dir, f)));
  }
  return out;
}

// The builds for both serial chips, the other's first and opts.acia's (rockwell's) last, and the images written for
// both (images.js).  The other's is its BIOS ROMs alone (kernels: the kernel's alone is told the chip), its other
// images the last's; with opt.both, a whole build for each, as before 2026-11-17 (each image the chip's own: the
// check that the rest doesn't depend on the chip, any that differs named).  dirs: each folder of images (the base's
// bin; HydraOS's adds its own) and its names; each one's bios.bin and bios18.bin are the BIOS ROMs'.  OUT: the last build's result
function buildBoth(opt = {}, buildOne = build, dirs = [[at('bin'), IMAGE_NAMES]]) {
  const core = require('./sim/core65/make.js').make();         // (The emulator's core: said when it was built, or couldn't be)
  if (core) console.log(core);
  const last = opt.acia || 'rockwell';
  if (!images.ACIAS.includes(last)) throw new Error('--acia rockwell or wdc');
  const other = images.ACIAS.find(a => a !== last), made = dirs.map(() => ({}));
  const chip = a => a === 'wdc' ? 'WDC W65C51N' : 'Rockwell R65C51';
  let result;
  if (opt.both) {
    for (const acia of [other, last]) {
      if (!opt.quiet && acia !== last) console.log('(Built for the ' + chip(acia) + ' first: its images only)');
      result = buildOne(Object.assign({}, opt, { acia, quiet: opt.quiet || acia !== last }));
      dirs.forEach(([dir, names], i) => { made[i][acia] = takeImages(dir, names); });
    }
    const differ = dirs.flatMap(([dir], i) => Object.keys(made[i][last]).filter(f => !/^bios(18)?\.bin$/.test(f) && made[i][other][f] &&
      !made[i][other][f].equals(made[i][last][f])).map(f => (path.relative(process.cwd(), dir) || '.').split(path.sep).join('/') + '/' + f));
    if (!opt.quiet) console.log(differ.length ? 'The chips\' builds differ past the BIOS ROM: ' + differ.join(', ') : 'The chips\' builds the same but the BIOS ROM');
  } else {
    if (!opt.quiet) console.log('(The kernel built for the ' + chip(other) + ' first: its BIOS ROM; the rest once, the same for both)');
    const bios = kernels(Object.assign({}, opt, { acia: other }));
    result = buildOne(Object.assign({}, opt, { acia: last }));
    dirs.forEach(([dir, names], i) => {
      made[i][last] = takeImages(dir, names);
      made[i][other] = Object.assign({}, made[i][last], made[i][last]['bios.bin'] ? bios : {});
    });
  }
  const files = dirs.map(([dir, names], i) => images.write(dir, made[i], names).map(f => (path.relative(process.cwd(), dir) || '.').split(path.sep).join('/') + '/' + f));
  if (!opt.quiet) console.log('Images (R65C51 and W65C51N): ' + files.flat().join(', '));
  return result;
}

// The cache the build's runs use (objcache.js): dir's (the one in use already, if it's dir's), emptied first if
// opt.clean; none if opt.cache is false, or the environment's HYDRA_BUILD_CACHE is 0.  OUT: it, or null
function useCache(dir, opt = {}) {
  const off = opt.cache === false || process.env.HYDRA_BUILD_CACHE === '0', now = objcache.current();
  if (!off && !opt.clean && now && path.resolve(now.dir) === path.resolve(dir)) return now;
  const c = objcache.use(off ? null : dir);
  if (c && opt.clean) c.clear();
  return c;
}
// After a build: the cache held to its size; a line of what it did (or null, none)
function cacheDone(c) {
  if (!c) return null;
  const s = c.stats;
  let pruned = '';
  try { const p = c.prune(); if (p.removed) pruned = '; ' + p.removed + ' old files of it removed'; } catch (e) { pruned = '; not pruned (' + e.message + ')'; }
  return 'The cache (' + path.relative(process.cwd(), c.dir).split(path.sep).join('/') + '): ' + s.hits + ' runs taken from it, ' + s.runs + ' run (' + s.kept + ' kept' +
    (s.unkept ? ', ' + s.unkept + ' not: HYDRA_BUILD_CACHE_DEBUG=1 says why' : '') + '), ' + s.plain + ' run outside it' + pruned;
}

// (Before the command line: a sample's build.js requires this file while it runs)
module.exports = { build, buildBoth, kernels, takeImages, IMAGE_NAMES, buildModule, program, bankProgram, prog, C, cTarget, o65Bare, pack, packable, relinkModule, assemble,
  run, runAll, tool, sources, folders, readManifest, hwtest, moduleCfg, useCache, cacheDone, INCLUDES, CA65, LD65, ROOT, HWTEST_IMAGE, CC65_DIR };

if (require.main === module) {
  const a = process.argv.slice(2), opt = {}, usage = 'usage: node build.js [--acia rockwell|wdc] [--both] [--no-cache | --clean] [--quiet]\n       node build.js prog DIR';
  if (a[0] === 'prog') {
    if (a.length !== 2) { console.error(usage); process.exit(2); }
    try { const c = useCache(at('obj', 'cache')); console.log(path.relative(process.cwd(), prog(a[1]))); cacheDone(c); }
    catch (e) { console.error('build: ' + e.message); process.exit(1); }
    process.exit(0);
  }
  for (let i = 0; i < a.length; i++) {
    if (a[i] === '--acia') opt.acia = a[++i];
    else if (a[i] === '--quiet') opt.quiet = true;
    else if (a[i] === '--both') opt.both = true;
    else if (a[i] === '--no-cache') opt.cache = false;
    else if (a[i] === '--clean') opt.clean = true;
    else { console.error(usage); process.exit(2); }
  }
  const c = useCache(at('obj', 'cache'), opt);
  try { buildBoth(opt); } catch (e) { console.error('build: ' + e.message); process.exit(1); }
  const said = cacheDone(c);
  if (said && !opt.quiet) console.log(said);
}
