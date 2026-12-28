// ****************************************************************************
// romlib.js - a system's C library in its paged ROM (docs/design/plans/CLIB.md): the module clib, from the parts of the
// system's library that its list names (clib.def, whose head says its form and its rules: hydra-os/sdk/c/clib.def), and
// what a C program is linked with to use it.  ctarget.js's rom () calls it: a library that has no list has none of this.
//
// From Node: require('./romlib.js')(tools, places).  tools: { run, od65, compile } (ctarget.js's, the tools run
// from its root) and { LD65, AR65 }, those tools' files.  places:
//   def       the list
//   parts     the library's parts: a Map, each one's name ("printf.o") and its object's file
//   lib       the library (hydra.lib), those parts in it
//   out       where all this goes: hydra-rom.lib and hydra-rom.cfg; and in out/clib the module, clib.bin, its map and
//             labels, its start's and its table's objects, and in out/clib/names the names'
//   prelink   the usual link (hydra.cfg), which hydra-rom.cfg is made from
//   bank      true: the module alone, made and held to the list's rules (no names, no hydra-rom: the test clibrom's)
// It gives { data (the module), entries (how many), parts (the names of those in it), used, free (the bank's bytes),
// ram: { data, bss (each { used, free }) }, bin, map, lbl, lib, cfg (their files) }.
//
// hydra-rom.lib is hydra.lib with each part that's in the ROM replaced by one of the same name that only says where
// its names are; so a program that has a function of its own by a library's name links as it does with hydra.lib.
// (The compiler's own routines are one part, clib.o.)  Of the parts start.s stands in for, cc65's callmain.o and _hextab.o
// are gone from it, and crt0.o is the one for a program that uses the ROM's (sdk/c/clib/crt0.s); and signal.o is
// sdk/c/lib's assembled for one (HY_CLIB).
//
// The build fails here if the list's rules are broken (an entry out of its place, a variable not at its address, a
// name of a part's not in the list, a name kept from the parts outside that one of them uses, a name that a release
// fixed changed or gone), or if the bank or the library's RAM is full (ld65 says by how much).
'use strict';
const fs = require('fs');
const path = require('path');
const { createHash } = require('crypto');
const check = require('./check.js');

const SRC = path.join(__dirname, '..', 'sdk', 'c', 'clib');
const TABLE = 0xA048, ENTRY = 3, BANK = 0x4000;           // (The entries' table: after start.s's head of it)
const hx = (v, n = 4) => '$' + v.toString(16).toUpperCase().padStart(n, '0');
const mkdir = d => fs.mkdirSync(d, { recursive: true });

// What a release fixed, as eight hex digits: each name so far that a program can have in it (all but "own"), with its
// kind and its address, in the list's order
const sumOf = names => createHash('sha256').update([...names].filter(([, d]) => d.kind !== 'own')
  .map(([n, d]) => d.kind + ' ' + hx(d.at) + ' ' + n + '\n').join(''), 'latin1').digest('hex').slice(0, 8).toUpperCase();

// The list read.  OUT: a Map, each name's { kind, at (its address), line }, in the list's order
function readDef(file) {
  const names = new Map(), base = path.basename(file);
  let next = TABLE;
  fs.readFileSync(file, 'latin1').split(/\r?\n/).forEach((text, i) => {
    const w = text.replace(/#.*/, '').trim().split(/\s+/), kind = w[0], line = i + 1;
    const fail = msg => { throw new Error(base + ':' + line + ': ' + msg); };
    if (!kind) return;
    const add = (name, at) => {
      if (!/^[A-Za-z_]\w*$/.test(name || '')) fail('not a name: ' + name);
      if (names.has(name)) fail(name + ' is in the list twice (line ' + names.get(name).line + ')');
      names.set(name, { kind, at, line });
    };
    if (kind === 'own' && w.length > 1) { for (const n of w.slice(1)) add(n, null); return; }
    if (kind === 'name' && w.length === 2) { add(w[1], 0); return; }
    if (kind === 'release' && w.length === 3) {
      const sum = sumOf(names);
      if (w[2] !== sum) fail('the names above aren\'t those that release ' + w[1] + ' fixed: their sum is ' + sum + ', not ' + w[2] +
        ' (programs linked since that release have their addresses: change none of them; a new name goes after this line)');
      return;
    }
    if (!['entry', 'ram', 'zp', 'rom'].includes(kind) || w.length !== 3 || !/^\$[0-9A-Fa-f]{2,4}$/.test(w[1])) fail('not a line of the list\'s: ' + text.trim());
    const at = parseInt(w[1].slice(1), 16);
    if (kind === 'entry') {
      if (at !== next) fail('the entry ' + w[2] + ' is at ' + hx(at) + ', and its place in the table is ' + hx(next) +
        ' (an entry is never moved or taken away; a new one goes at the end)');
      next += ENTRY;
    }
    add(w[2], at);
  });
  if (next === TABLE) throw new Error(base + ': no entries');
  return names;
}

// A link's map: its segments ({ NAME: [start, end, size] }) and its exports that something uses ({ name: value })
function readMap(file) {
  const t = fs.readFileSync(file, 'latin1'), segs = {}, exps = {};
  const part = (a, b) => t.slice(t.indexOf(a), t.indexOf(b));
  for (const [, n, a, e, z] of part('Segment list:', 'Exports list by name:').matchAll(/^(\w+)\s+([0-9A-F]{6})\s+([0-9A-F]{6})\s+([0-9A-F]{6})/gm))
    segs[n] = [a, e, z].map(x => parseInt(x, 16));
  for (const [, n, v] of part('Exports list by name:', 'Exports list by value:').matchAll(/([A-Za-z_.][\w.]*)\s+([0-9A-F]{6})\s+R\w*/g)) exps[n] = parseInt(v, 16);
  return { segs, exps };
}

module.exports = ({ run, od65, compile, LD65, AR65 }, { def, parts, lib, out, prelink, bank = false }) => {
  const base = path.basename(def), dir = path.join(out, 'clib'), at = (...p) => path.join(dir, ...p);
  const names = readDef(def), of = kind => [...names].filter(([, d]) => d.kind === kind).map(([n]) => n);
  const fail = msg => { throw new Error('the C library in the ROM: ' + msg); };
  const listed = n => base + ':' + names.get(n).line + ': ';
  mkdir(at('names'));

  // What each part has (exps) and uses (imps), od65's: many objects at a time, a command's length the limit
  const exps = new Map(), imps = new Map();
  const dump = objs => {
    const files = new Map(objs.map(([n, f]) => [f, n]));
    let part = null, to = null;
    for (const l of od65(['--dump-exports', '--dump-imports', ...files.keys()]).split(/\r?\n/)) {
      const m = /^\s+Name:\s+"([^"]+)"/.exec(l);
      if (m) to.get(part).push(m[1]);
      else if (/^\s+(Ex|Im)ports:$/.test(l)) to = l.includes('Ex') ? exps : imps;
      else if (l.endsWith(':') && files.has(l.slice(0, -1))) { part = files.get(l.slice(0, -1)); exps.set(part, []); imps.set(part, []); }
    }
    for (const n of files.values()) if (!exps.has(n)) fail('od65 said nothing of ' + n);
  };
  for (let i = 0, list = [...parts]; i < list.length; i += 100) dump(list.slice(i, i + 100));
  const [start] = compile([path.join(SRC, 'start.s')], dir);
  dump([['start.s', start]]);
  const starts = new Set(exps.get('start.s')), uses = imps.get('start.s');
  exps.delete('start.s');
  imps.delete('start.s');
  const home = new Map();                                 // (Each name's part; none for start.s's)
  const gone = new Set([...exps].filter(([, e]) => e.some(n => starts.has(n))).map(([n]) => n));   // (Those it stands in for)
  for (const [p, e] of exps) if (!gone.has(p)) for (const n of e) if (!home.has(n)) home.set(n, p);

  // The parts in the ROM: those with a name in the list, those with a variable at a set address first, in the list's
  // order; and all they and start.s use
  const first = [], rom = new Set(), todo = uses.filter(n => home.has(n)).map(n => home.get(n));
  for (const [n, d] of names) {
    if (starts.has(n)) continue;
    const p = home.get(n);
    if (!p) fail(listed(n) + 'no part of the library has ' + n);
    if (d.kind === 'ram' && !first.includes(p)) first.push(p);
    if (d.kind !== 'own') todo.push(p);
  }
  while (todo.length) {
    const p = todo.pop();
    if (rom.has(p)) continue;
    rom.add(p);
    for (const n of imps.get(p)) if (home.has(n) && !rom.has(home.get(n))) todo.push(home.get(n));
  }

  // Every name of theirs in the list; and none that's their own used outside
  const lost = [['start.s', [...starts].filter(n => n !== '_exit')], ...[...rom].map(p => [p, exps.get(p)])]   // (_exit: a program's own start has it)
    .flatMap(([p, e]) => e.filter(n => !names.has(n)).map(n => n + ' (' + p + ')'));
  if (lost.length) fail('names not in ' + base + ', of parts that are in the ROM: ' + lost.join(', ') + ' (a new entry goes at the table\'s end; own, if nothing outside uses it)');
  for (const [n, d] of names) if (d.kind === 'own' && !starts.has(n) && !rom.has(home.get(n))) fail(listed(n) + n + ' is own, of ' + home.get(n) + ', which isn\'t in the ROM');
  const taken = [...imps].filter(([p]) => !rom.has(p) && !gone.has(p)).flatMap(([p, i]) => i.filter(n => names.has(n) && names.get(n).kind === 'own').map(n => n + ' (' + p + ')'));
  if (taken.length) fail('own in ' + base + ', and used by parts outside the ROM: ' + taken.join(', '));

  // The table, and the module's link
  const entries = of('entry'), zp = of('zp'), set = [...of('ram'), ...of('rom')], w = (f, lines) => fs.writeFileSync(f, lines.join('\r\n') + '\r\n', 'latin1');
  w(at('table.s'), ['; Made by tools/romlib.js from ' + base + ': the entries of the C library in the ROM',
    '            .export     __CLIB_COUNT__ : absolute = ' + entries.length,
    ...set.map(n => '            .forceimport ' + n), ...zp.map(n => '            .forceimport ' + n + ':zp'), ...entries.map(n => '            .import     ' + n),
    '            .segment    "TABLE"', ...entries.map(n => '            jmp         ' + n)]);
  const [table] = compile([at('table.s')], dir);
  const bin = at('clib.bin'), map = at('clib.map'), lbl = at('clib.lbl');
  const rest = [...rom].filter(p => !first.includes(p)).sort();
  run(LD65, ['-C', path.join(SRC, 'clib.cfg'), '-o', bin, '-m', map, '-Ln', lbl, start, table, ...[...first, ...rest].map(p => parts.get(p))]);
  const { segs, exps: made } = readMap(map), data = fs.readFileSync(bin);
  check.checkModule('clib', data, 0xA000);

  // Each name where the list says
  if (made[entries[0]] === undefined || segs.TABLE[0] + segs.TABLE[2] !== TABLE + ENTRY * entries.length)
    fail('its table doesn\'t end at ' + hx(TABLE + ENTRY * entries.length) + ' (start.s\'s TABLE, or an entry\'s line)');
  const moved = [...set, ...zp].filter(n => made[n] !== names.get(n).at);
  if (moved.length) fail('names that have moved (a program linked before has the old address):\n' +
    moved.map(n => '  ' + listed(n) + n + ' is at ' + (made[n] === undefined ? 'no address' : hx(made[n])) + ', and the list has it at ' + hx(names.get(n).at)).join('\n'));
  const code = ['CODE', 'ONCE', 'LOWCODE'].map(s => segs[s]).filter(s => s && s[2]);
  const bad = entries.filter(n => !code.some(([a, e]) => made[n] >= a && made[n] <= e));
  if (bad.length) fail('entries that aren\'t code: ' + bad.map(n => listed(n) + n).join(', '));

  const areas = fs.readFileSync(path.join(SRC, 'clib.cfg'), 'latin1');
  const room = (area, list) => {
    const size = parseInt(new RegExp(area + ':[^;]*size = \\$([0-9A-F]+)').exec(areas)[1], 16), used = list.reduce((n, s) => n + (segs[s] ? segs[s][2] : 0), 0);
    return { used, free: size - used };
  };
  const it = { data, entries: entries.length, parts: [...rom], used: data.length, free: BANK - data.length,
    ram: { data: room('RAMD', ['DATA']), bss: room('RAMB', ['BSS', 'INIT']) }, bin, map, lbl };
  if (bank) return it;

  // The names' parts: one for each part in the ROM with a C name to give; and clib.o, with start.s's, how many entries
  // there are (a program's start holds the ROM's count to it), and the names of the parts that are only the compiler's
  // (no function in C can have one of those, so they needn't be apart, and a build has half as many to make)
  const own = (p, has) => ['; Made by tools/romlib.js from ' + base + ': ' + p + ', in the ROM', ...has.flatMap(n => {
    const d = names.get(n), at = d.kind === 'entry' ? d.at : d.kind === 'name' ? 0 : made[n];
    return ['            .export' + (d.kind === 'zp' ? 'zp   ' : '     ') + n + (d.kind === 'name' ? ' : absolute' : ''), n.padEnd(11) + ' = ' + hx(at, d.kind === 'zp' ? 2 : 4)];
  })];
  const gives = list => list.filter(n => names.has(n) && names.get(n).kind !== 'own');
  const apart = [...rom].sort().filter(p => gives(exps.get(p)).some(n => n.startsWith('_'))), src = p => at('names', p.replace(/\.o$/, '.s'));
  const inOne = [...rom].sort().filter(p => !apart.includes(p));
  for (const p of apart) w(src(p), own(p, gives(exps.get(p))));
  w(src('clib.o'), [...own('start.s', gives([...starts])), '            .export     __CLIB_COUNT__ : absolute = ' + entries.length,
    ...inOne.flatMap(p => own(p, gives(exps.get(p))))]);
  const objs = compile([...apart, 'clib.o'].map(src), at('names'));
  objs.push(...compile([path.join(SRC, 'crt0.s')], dir));
  if (parts.has('signal.o')) {                            // (In a bank it would be the ROM's, set up in every program)
    if (rom.has('signal.o')) fail('signal.o is in the ROM: it has to be the program\'s own');
    objs.push(...compile([path.join(SRC, '..', 'lib', 'signal.s')], dir, [], ['-D', 'HY_CLIB=1']));
  }
  const romlib = path.join(out, 'hydra-rom.lib');
  fs.copyFileSync(lib, romlib);
  run(AR65, ['d', romlib, ...gone, ...inOne]);
  for (let i = 0; i < objs.length; i += 100) run(AR65, ['r', romlib, ...objs.slice(i, i + 100)]);

  // The program's link: hydra.cfg's, its zero page after the compiler's and its RAM's top under the library's
  const cfg = path.join(out, 'hydra-rom.cfg'), zend = segs.ZEROPAGE[1] + 1, top = segs.DATA[0];
  let text = fs.readFileSync(prelink, 'latin1');
  const put = (re, to) => { if (!re.test(text)) fail(path.basename(prelink) + ' has no ' + re.source); text = text.replace(re, to); };
  const [, hxtop] = /__RAMTOP__:[^;]*value = (\$[0-9A-F]+);/.exec(text) || fail(path.basename(prelink) + ' has no __RAMTOP__');
  put(/(__RAMTOP__:[^;]*value = )\$[0-9A-F]+;/, '$1' + hx(top) + ';');
  put(/(\r?\n)( *)__STACKMIN__:/, '$1$2__HXTOP__:      type = weak,    value = ' + hxtop + ';      # (Its task\'s break: the library\'s RAM under it)$1$2__STACKMIN__:');
  put(/(ZP:[^;]*start = )\$[0-9A-F]+(, size = )\$[0-9A-F]+/, '$1' + hx(zend) + '$2' + hx(0x80 - zend));
  text = '# Made by tools/romlib.js: a C program\'s link with the C library in the paged ROM (hydra-rom.lib).  It is hydra.cfg\r\n' +
    '# but for the zero page, the program\'s alone from ' + hx(zend, 2) + ', and the C stack\'s top, ' + hx(top) + ', the library\'s RAM above it.\r\n' + text;
  fs.writeFileSync(cfg, text, 'latin1');
  return Object.assign(it, { lib: romlib, cfg });
};
module.exports.readDef = readDef;
// What a list gives the parts and programs outside the ROM: [name, address] each
module.exports.gives = file => [...readDef(file)].filter(([, d]) => d.at).map(([n, d]) => [n, d.at]);
