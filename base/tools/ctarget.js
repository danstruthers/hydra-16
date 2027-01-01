// ****************************************************************************
// ctarget.js - the C target: programs in C (cc65 -t none, sdk/c/hydra.cfg's link), the C library they're linked with,
// and bank programs in C, a program's children (sdk/c/include/bankprog.h).  build.js has the base's own; a system's
// build has one of its own, with its headers and its additions to the library (build.js's cTarget: ../hydra-os/build.js's).
//
// The library is cc65's none.lib with modules added, one named as one of cc65's (getenv, say) in its place: sdk/c/lib's,
// then the system's own, which can take the place of either (HydraOS's _printf, which writes the Hydra's numbers too).
//
// From Node: require('./ctarget.js')(tools, places).  tools: build.js's { tool, run, runAll, o65Bare }.  places:
//   root      the folder the tools are run from: the system's
//   gen       its generated files (obj/gen)
//   out       where its library goes (obj/sdk/c): out/hydra.lib, its own modules' objects in out/lib
//   include   its own headers' folders, looked in before sdk/c/include: a hydra.h there is the one its programs get
//   asm       its own assembly includes' folders, before sdk/asm
//   lib       the folders of its own library modules
//   core      the base's target (what this gives), whose objects its library takes; none: this is the base's
//   task      (dir, objdir, extra): a program's folder with a link of its own (NAME.cfg) built some other way (a game's,
//             in parts): { objs, cfg, again (out): more of the link's options, to link it once more, or null }; or null
//   def       the list of what its library has in its paged ROM (clib.def: romlib.js), for rom; none: it has none
// A program has its own copy of what it uses of the library, or uses the one in the paged ROM: program's kind.  Either is made
// again first if its sources have changed since it was made (hydra.lib.sum, hydra-rom.lib.sum: current).
// It gives { cflags, compile, objects, named, inputs, lib, rom, program, clibOf, child, exportsOf, readExports, usedExports, rooms, CHILD_ROOM, od65, cc65Home,
// csources, isC, CC65, LIB }: each below.
'use strict';
const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');
const { createHash } = require('crypto');
const check = require('./check.js');
const objcache = require('./objcache.js');
const romlib = require('./romlib.js');

const BASE = path.join(__dirname, '..'), SDK = path.join(BASE, 'sdk', 'c');
const mkdir = d => fs.mkdirSync(d, { recursive: true });
const csources = dir => fs.readdirSync(dir).filter(f => /\.[cs]$/.test(f)).sort().map(f => path.join(dir, f));
const isC = dir => fs.readdirSync(dir).some(f => f.endsWith('.c'));
const CHILD_ROOM = 7680;                                 // (A bank program's bytes, at most: child's)
// cc65's modules whose functions are in the library's under other names (stdio's: sdk/c/lib/hyfile.h)
const CC65_DROPPED = ['fputc', 'fputs', 'puts', 'ftell', 'freopen'];

// A C program's exports by name, for the bank programs it calls (bankprog.h: their imports found in them as they're
// loaded): NAME.exp beside NAME.hyx, from its link's map: "BX", 1, then each its name's length, its name and its
// address (two bytes), a 0 after the last.  more: [name, address] of others it has, after its map's (the C library's in
// the ROM: all of it, so a child can call what its caller doesn't).  OUT: the names
function writeExports(map, out, more = []) {
  const t = fs.readFileSync(map, 'latin1'), a = t.indexOf('Exports list by name:'), b = t.indexOf('Exports list by value:');
  const parts = [Buffer.from([0x42, 0x58, 1])], names = new Set();
  const its = [...t.slice(a, b).matchAll(/([A-Za-z_.][\w.]*)\s+([0-9A-F]{6})\s+R\w*/g)].map(([, n, v]) => [n, parseInt(v, 16)]);
  for (const [n, x] of [...its, ...more]) {
    if (names.has(n) || n.length > 31 || x > 0xFFFF) continue;
    names.add(n);
    parts.push(Buffer.from([n.length]), Buffer.from(n, 'latin1'), Buffer.from([x & 255, x >> 8]));
  }
  parts.push(Buffer.from([0]));
  fs.writeFileSync(out, Buffer.concat(parts));
  return names;
}

// A C program's exports as its NAME.exp has them (writeExports's file): its names
function readExports(file) {
  const b = fs.readFileSync(file), names = new Set();
  if (b.toString('latin1', 0, 2) !== 'BX' || b[2] !== 1) throw new Error(file + ': not an exports file');
  for (let p = 3; b[p]; p += 1 + b[p] + 2) names.add(b.toString('latin1', p + 1, p + 1 + b[p]));
  return names;
}

// The exports in the file EXP (writeExports's) that the children CHILDREN (their o65 files' bytes) use, written to OUT:
// what its caller's put on a disk with, when it has no other children (each child's loading reads all of it)
function usedExports(exp, children, out) {
  const b = fs.readFileSync(exp), used = new Set(), parts = [b.subarray(0, 3)];
  for (const bp of children) {
    const w = o => bp[o] | bp[o + 1] << 8;
    let p = 26;
    while (bp[p]) p += bp[p];
    p += 1 + w(10) + w(14);
    for (let n = w(p), q = p + 2; n; n--) {
      const e = bp.indexOf(0, q);
      used.add(bp.toString('latin1', q, e));
      q = e + 1;
    }
  }
  for (let p = 3, q; b[p]; p = q) {
    q = p + 1 + b[p] + 2;
    if (used.has(b.toString('latin1', p + 1, q - 2))) parts.push(b.subarray(p, q));
  }
  fs.writeFileSync(out, Buffer.concat([...parts, Buffer.from([0])]));
}

// A child's o65 file as the o65 spec has it: an import's HIGH relocation entry given the low byte ld65 leaves out
// (the spec has one after every HIGH entry, whatever its segment, and the loader reads one: without it the table's
// misread from there on, and the child refused, BE_FORMAT); every other entry kept as it is, so a loader may put the
// child anywhere.  OUT: the file's bytes
function childRelocs(bp) {
  const w = o => bp[o] | bp[o + 1] << 8;
  let p = 26;
  while (bp[p]) p += bp[p];
  p += 1 + w(10) + w(14);                               // (Past its options, its text and data)
  const nimp = w(p);
  p += 2;
  for (let i = 0; i < nimp; i++) { while (bp[p]) p++; p++; }   // (Past its imports' names)
  const head = bp.subarray(0, p), tables = [];
  for (let k = 0; k < 2; k++) {                         // (Its text's table, then its data's)
    const out = [];
    for (;;) {
      let c = bp[p++];
      out.push(c);
      if (!c) break;
      while (c === 255) { c = bp[p++]; out.push(c); }
      const t = bp[p++], seg = t & 15, extra = (seg === 0 ? 2 : 0) + ((t & 0xE0) === 0x40 && seg !== 0 ? 1 : 0);
      out.push(t, ...bp.subarray(p, p + extra));
      p += extra;
      if (seg === 0 && (t & 0xE0) === 0x40) out.push(0);     // (An import's HIGH: its low byte, 0, the guard's: an
    }                                                   //   offset's low byte is 0, child's check)
    tables.push(Buffer.from(out));
  }
  return Buffer.concat([head, ...tables, bp.subarray(p)]);
}

module.exports = ({ tool, run, runAll, o65Bare }, { root, gen, out: OUT, include = [], asm = [], lib: LIBS = [], core = null, task = null, def = null }) => {
  const CC65 = tool('cc65'), CA65 = tool('ca65'), LD65 = tool('ld65'), AR65 = tool('ar65'), OD65 = tool('od65');
  const LIB = path.join(OUT, 'hydra.lib'), ROMLIB = path.join(OUT, 'hydra-rom.lib'), ROMCFG = path.join(OUT, 'hydra-rom.cfg');
  const od65 = args => objcache.current() ? objcache.current().output(OD65, args) : execFileSync(OD65, args, { encoding: 'latin1' });   // (Its stdout, the cache's too)
  const exportsOf = new Map(), rooms = new Map();        // (Each C program's exports, for its children's check; each child's room left)

  // cc65's home: $CC65_HOME, else the folder above the one its tools are in
  function cc65Home() {
    if (process.env.CC65_HOME) return process.env.CC65_HOME;
    let bin = path.dirname(CA65);
    if (!path.isAbsolute(CA65))       // (On the PATH)
      bin = (process.env.PATH || '').split(path.delimiter).find(d => d && (fs.existsSync(path.join(d, 'ca65.exe')) || fs.existsSync(path.join(d, 'ca65')))) || '.';
    return path.dirname(bin);
  }

  // The options of cc65 and of ca65: the system's own folders first, then the base's, then cc65's
  function cflags() {
    const I = dirs => dirs.flatMap(d => ['-I', d]), own = d => [path.join(cc65Home(), d)].filter(d => fs.existsSync(d));
    return {
      cc: ['-g', '-t', 'none', '--cpu', '65C02', '-O', ...I([...include, path.join(SDK, 'include'), ...own('include'), gen])],
      as: ['-g', '--cpu', 'W65C02', ...I([...asm, path.join(BASE, 'sdk', 'asm'), ...LIBS, path.join(SDK, 'lib'), ...include, path.join(SDK, 'include'), ...own('asminc'), gen])],
    };
  }

  // C and assembly sources into objdir (a .c: cc65 makes its .s there, then ca65).  OUT: the objects
  function compile(files, objdir, extra = [], asExtra = []) {
    mkdir(objdir);
    const fl = cflags(), name = f => path.basename(f).replace(/\.[cs]$/, ''), s = f => f.endsWith('.c') ? path.join(objdir, name(f) + '.s') : f;
    runAll(CC65, files.filter(f => f.endsWith('.c')).map(f => [...fl.cc, ...extra, '-o', s(f), f]), root);   // (The C, then all of it
    runAll(CA65, files.map(f => [...fl.as, ...asExtra, '-l', path.join(objdir, name(f) + '.lst'), '-o', path.join(objdir, name(f) + '.o'), s(f)]), root);   //   assembled)
    return files.map(f => path.join(objdir, name(f) + '.o'));
  }

  // The library's own modules, compiled once: the base's, or the system's.  OUT: the objects (named: where they are,
  // made or not)
  let made = null;
  const own = () => (core ? LIBS : [path.join(SDK, 'lib')]).flatMap(csources);
  const objects = () => made = made || compile(own(), path.join(OUT, 'lib'));
  const named = () => own().map(f => path.join(OUT, 'lib', path.basename(f).replace(/\.[cs]$/, '.o')));

  // The library (LIB), made: cc65's none.lib, the base's modules and the system's put in it in their names' order,
  // whosever they are; less cc65's CC65_DROPPED.  OUT: its file
  const both = (own, base) => {
    const by = f => path.basename(f), names = new Set(own.map(by));
    return [...base.filter(o => !names.has(by(o))), ...own].sort((a, b) => by(a) < by(b) ? -1 : 1);
  };
  function noneLib() {
    const none = [path.join(cc65Home(), 'lib'), '/usr/share/cc65/lib', '/usr/local/share/cc65/lib'].map(d => path.join(d, 'none.lib')).find(fs.existsSync);
    if (!none) throw new Error('cc65\'s none.lib not found: set CC65_HOME to cc65\'s folder');
    return none;
  }
  function lib() {
    const sum = libSum();                                 // (Before it's made: a change while it is makes it out of date)
    fs.rmSync(LIB + '.sum', { force: true });
    const objs = both(objects(), core ? core.objects() : []);
    fs.copyFileSync(noneLib(), LIB);
    run(AR65, ['d', LIB, ...CC65_DROPPED.map(m => m + '.o')], root);
    run(AR65, ['r', LIB, ...objs], root);
    fs.writeFileSync(LIB + '.sum', sum);
    fresh.lib = true;
    return LIB;
  }

  // What the library is made of: its sources, all that's in the folders they include from, cc65's own library and the
  // tools; and this file.  OUT: the files (the base's too)
  const under = d => fs.existsSync(d) ? fs.readdirSync(d, { withFileTypes: true }).flatMap(x => x.isDirectory() ? under(path.join(d, x.name)) : [path.join(d, x.name)]) : [];
  function inputs() {
    const fl = cflags(), dirs = [...fl.cc, ...fl.as].filter((a, i, all) => all[i - 1] === '-I');
    return [...new Set([...own(), ...dirs.flatMap(under), noneLib(), CC65, CA65, AR65, __filename, ...(core ? core.inputs() : [])])].filter(f => fs.existsSync(f)).sort();
  }
  const sumOf = files => { const h = createHash('sha1'); for (const f of files) h.update(path.relative(root, f) + '\0').update(createHash('sha1').update(fs.readFileSync(f)).digest()); return h.digest('hex'); };
  const libSum = () => sumOf(inputs());
  const romSum = () => sumOf([...inputs(), def, path.join(SDK, 'hydra.cfg'), ...under(path.join(SDK, 'clib')), LD65, OD65, require.resolve('./romlib.js')].filter(f => fs.existsSync(f)));
  const isSum = (file, sum) => { try { return fs.existsSync(file) && fs.readFileSync(file + '.sum', 'latin1') === sum(); } catch (e) { return false; } };

  // The library a program's linked with (kind: "own" or "rom") made again if it isn't there, or isn't what its sources are
  // now: looked at once a run of the build, which makes them first (a `prog` alone after a change to one, say)
  const fresh = { lib: false, rom: false };
  function current(kind) {
    if (!fresh.lib && !isSum(LIB, libSum)) lib();
    fresh.lib = true;
    if (kind !== 'rom') return;
    if (!fresh.rom && !isSum(ROMLIB, romSum)) rom();
    fresh.rom = true;
  }

  // cc65's own parts of the library, each a file (ar65's: OUT/cc65), taken out of none.lib when it isn't the one they
  // were taken from last.  OUT: a Map, each one's name and its file
  function cc65Parts(none) {
    const dir = path.join(OUT, 'cc65'), mark = path.join(dir, 'none.sha1'), sum = createHash('sha1').update(fs.readFileSync(none)).digest('hex');
    const names = execFileSync(AR65, ['t', none], { encoding: 'latin1' }).split(/\r?\n/).filter(Boolean);
    mkdir(dir);
    if (!fs.existsSync(mark) || fs.readFileSync(mark, 'latin1') !== sum || names.some(n => !fs.existsSync(path.join(dir, n)))) {
      for (let i = 0; i < names.length; i += 200) run(AR65, ['x', none, ...names.slice(i, i + 200)], dir);
      fs.writeFileSync(mark, sum);
    }
    return new Map(names.map(n => [n, path.join(dir, n)]));
  }

  // The library in the paged ROM (romlib.js), of LIB's parts as they were made last, from what def lists: the module
  // clib, and hydra-rom.lib and hydra-rom.cfg, beside LIB, that a program is linked with to use it.  its: another list
  // or place (def, out), or the module alone (bank).  OUT: romlib.js's, or null (a system with no list)
  function rom(its = {}) {
    if (!def) return null;
    if (!fs.existsSync(LIB)) lib();
    const parts = cc65Parts(noneLib());
    for (const m of CC65_DROPPED) parts.delete(m + '.o');
    for (const o of both(named(), core ? core.named() : [])) parts.set(path.basename(o), o);
    const usual = !Object.keys(its).length, sum = usual && romSum();
    if (usual) fs.rmSync(ROMLIB + '.sum', { force: true });
    const r = romlib({ run: (exe, args) => run(exe, args, root), od65, compile, LD65, AR65 },
      Object.assign({ def, parts, lib: LIB, out: OUT, prelink: path.join(SDK, 'hydra.cfg') }, its));
    if (usual) { fs.writeFileSync(ROMLIB + '.sum', sum); fresh.rom = true; }
    return r;
  }

  // Which C library a program has: its own copy of what it uses ("own": hydra.lib), or the one in the paged ROM ("rom":
  // hydra-rom.lib).  Its folder's file clib says so (one of those words); without one, usual
  function clibOf(dir, usual) {
    const f = path.join(dir, 'clib');
    if (!fs.existsSync(f)) return usual;
    const kind = fs.readFileSync(f, 'latin1').trim().split(/\s+/)[0];
    if (kind !== 'own' && kind !== 'rom') throw new Error(f + ': "own" or "rom", not "' + kind + '"');
    return kind;
  }

  // A C program: dir's .c and .s files, linked with the library (current's) and sdk/c/hydra.cfg into out (a
  // RAM program; its map and labels in objdir, its exports beside it: NAME.exp); or with the folder's own NAME.cfg, if it
  // has one (its overlays, say: files beside out that the cfg names), and then maybe built the system's way (task).
  // extra: more options for cc65.  kind: which library, "own" or "rom" (clibOf: the folder's, if not given).  OUT: its
  // image
  function program(dir, objdir, out, extra = [], kind = clibOf(dir, 'own')) {
    const name = path.basename(out).replace(/\.hyx$/, ''), own = path.join(dir, path.basename(dir) + '.cfg'), has = fs.existsSync(own), inRom = kind === 'rom';
    if (inRom && !def) throw new Error(name + ': this system has no C library in its paged ROM');
    if (inRom && has) throw new Error(name + ': a program with a link of its own (' + path.basename(own) + ') can\'t use the C library in the paged ROM');
    current(kind);
    const its = has && task ? task(dir, objdir, extra) : null;
    const objs = its ? its.objs : compile(csources(dir), objdir, extra), cfg = its ? its.cfg : has ? own : inRom ? ROMCFG : path.join(SDK, 'hydra.cfg');
    const link = more => run(LD65, ['-C', cfg, '-o', out, '-m', path.join(objdir, name + '.map'),
      '-Ln', path.join(objdir, name + '.lbl'), ...more, ...objs, inRom ? ROMLIB : LIB], root);
    link([]);
    const more = its && its.again(out);
    if (more) link(more);
    exportsOf.set(name, writeExports(path.join(objdir, name + '.map'), out.replace(/\.hyx$/, '') + '.exp', inRom ? romlib.gives(def) : []));
    const data = fs.readFileSync(out);
    check.checkModule(name, data, 0x0800);
    return data;
  }

  // A bank program (a child: sdk/c/include/bankprog.h, sdk/c/child.cfg), dir's .c and .s files, into objdir/NAME.bp:
  // an o65 module at $8000, its imports what its objects use and don't have (od65's --dump-imports), its exports
  // their globals (--dump-exports); checked against each caller its parents file names (its exports: exportsOf), the
  // build failing if one hasn't something the child uses.  OUT: its file's bytes
  function child(dir, objdir) {
    const name = path.basename(dir), od = path.join(objdir, name);
    const objs = compile(csources(dir), od);
    const names = (opt, re) => [...new Set(objs.flatMap(o => [...od65([opt, o]).matchAll(re)].map(m => m[1])))];
    const exps = names('--dump-exports', /Name:\s+"([^"]+)"/g), own = new Set(exps);
    const imps = names('--dump-imports', /Name:\s+"([^"]+)"/g).filter(n => !own.has(n));
    const hi = [];                                        // (The high byte of an import's address and an offset whose
    for (const f of csources(dir)) {                      //   low byte isn't 0: ld65's o65 has no room for that low
      const s = f.endsWith('.c') ? path.join(od, path.basename(f).replace(/\.c$/, '.s')) : f;   //   byte, so the loader
      for (const [x, n, sg, v] of fs.readFileSync(s, 'latin1').matchAll(/>\(\s*([A-Za-z_.@][\w.@]*)\s*([+-])\s*(\$?[0-9A-Fa-f]+)\s*\)/g))
        if (imps.includes(n) && (sg === '-' || parseInt(v.replace('$', ''), v.startsWith('$') ? 16 : 10) % 256)) hi.push(path.basename(s) + ': ' + x);
    }                                                     //   can't carry from it: refused)
    if (hi.length) throw new Error('bank program ' + name + ': the high byte of an import\'s address and an offset, which o65 can\'t carry: ' + [...new Set(hi)].join(', '));
    const list = [...exps.map(n => 'export = ' + n), ...imps.map(n => 'import = ' + n)];
    const cfg = fs.readFileSync(path.join(SDK, 'child.cfg'), 'latin1').replace(', IMPORTS_AND_EXPORTS;', list.length ? ', ' + list.join(', ') + ';' : ';');
    fs.writeFileSync(path.join(od, name + '.cfg'), cfg);
    const out = path.join(objdir, name + '.bp');
    run(LD65, ['-C', path.join(od, name + '.cfg'), '-o', out, ...objs], root);   // (No map: ld65's fails on an o65's imports)
    const bp = o65Bare(fs.readFileSync(out));             // (ld65's options gone: its date of making and its own version,
                                                          //   "V2.19" or "V2.19 - Git ..." as it was built, the images
                                                          //   the same each build, on every machine)
    // Its room: the kernel's for a child (base/include/layout.inc's RB_TOP - RB_MODS, 7,680 bytes, not child.cfg's bank)
    // less its text, data and BSS (the o65 header's) and its exports' table (each its name, a 0, its address; a 0 after
    // the last: run.s's RE_TABLE).  Past it BANK_LOAD refuses it as the game runs (BL_BANK, 7): histgen's at 7,774 bytes,
    // 2026-11-21, the build none the wiser
    const room = CHILD_ROOM - bp.readUInt16LE(10) - bp.readUInt16LE(14) - bp.readUInt16LE(18) - exps.reduce((n, e) => n + e.length + 3, 1);
    if (room < 0) throw new Error('bank program ' + name + ': ' + -room + ' bytes past a child\'s room, ' + CHILD_ROOM + ' (its text, data, BSS and exports\' table)');
    rooms.set(name, room);
    fs.writeFileSync(out, childRelocs(bp));
    const parents = path.join(dir, 'parents');
    if (fs.existsSync(parents)) {
      for (const p of fs.readFileSync(parents, 'latin1').split(/\s+/).filter(Boolean)) {
        const has = exportsOf.get(p);
        if (!has) throw new Error('bank program ' + name + ': its caller ' + p + ' isn\'t built (or isn\'t a C program)');
        const lack = imps.filter(n => !has.has(n));
        if (lack.length) throw new Error('bank program ' + name + ': its caller ' + p + ' hasn\'t ' + lack.join(', '));
      }
    }
    return fs.readFileSync(out);
  }

  return { cflags, compile, objects, named, inputs, lib, rom, program, clibOf, child, exportsOf, readExports, usedExports, rooms, CHILD_ROOM, od65, cc65Home, csources, isC, CC65, LIB };
};
