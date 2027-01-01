// ****************************************************************************
// task.js - the build's steps of the game's own, HydraOS's build.js's (../../hydraos.js's build; hydra-os/tools/addon.js
// says when each is called; kit: build.js's functions they use).  Until December 2026 they were in build.js itself.
//   card       what the card has that the built system makes (Gold Digger's image, its quick start)
//   generate   the generated files, before anything's compiled (dq0build.js's)
//   task       a program with a link config of its own (NAME.cfg: one of the game's tasks, with its overlays and its
//              swapped parts): compiled, and checked (overlaysCounted, partsChecked, windowChecked, winargsChecked,
//              romChecked); its code in the paged ROM stamped (romStamp)
//   modules    the tasks' code in the paged ROM, as modules
//   room       the programs' room, said; a task below its floor fails the build
'use strict';
const fs = require('fs');
const path = require('path');
const { GAMES } = require('../../where.js');

const DQ0 = path.join(__dirname, '..');

// Dingus Quest Zero's generated files, before its tasks and their make.js files (dq0build.js's generate: the hub's
// numbers for the other languages, from the C headers as cc65 sees them, and the records' header, games/dq0/hubgen.js;
// its phrase table, games/dq0/saidgen.js), cc65 as the C target has it; and Gold Digger's files for the SD card
// (games/golddigger/pack.js: its HyForth without the comments, into obj/games/golddigger)
function generate(kit, say = () => {}) {
  require('../../golddigger/pack.js').pack(kit.at('obj', 'games', 'golddigger'));   // (Gold Digger's HyForth, packed for the card)
  require('../../golddigger/image.js').start(kit);   // (Its quick start: none yet)
  const home = kit.cc65Home(), own = d => fs.existsSync(path.join(home, d)) ? ['-I', path.join(home, d)] : [];
  return require('./dq0build.js').generate({ say, cc65: { bin: kit.CC65, flags: ['-t', 'none', '--cpu', '65C02',
    '-I', kit.at('sdk', 'c', 'include'), '-I', path.join(GAMES, 'lib', 'c', 'include'), '-I', kit.atBase('sdk', 'c', 'include'), ...own('include'), '-I', DQ0, '-I', kit.at('obj', 'gen')] } });
}

// A game's swapped parts and overlays checked in its sources: the compiler's output (objdir's .s of each .c) and its
// own assembly (the folder's .s, and what they .include of its own: ../dq0w/at.s ...); a label's place the segment
// it's defined in, the C's and the assembly's together (a C function in the main RAM calling a part's assembly,
// cast.s's, or the assembly a part's C).  The stubs (swap.inc's SWFN: the macro builds the part's name) and what's in
// a macro's body aren't references.  Throws, with each:
// - a part (its config's SW_name segments: code in the main RAM's area only while it's called, through its stub;
//   games/dq0/swap.inc): no reference to a function or data of one from outside it (the main code's, an overlay's,
//   another part's), which would find another part's there;
// - an overlay (the config's OVn in the bank window, OVnT the rest of OVn's bank; not the world's KIN and CAT, the
//   hub's banks, which their callers put in first: cat_map): no reference to its function, literal, table or data
//   from a part's or another overlay's code or data (2026-11-19: fight.c's literals, cc65's all in the read-only data named at the file's
//   end, overlay 2's, copied by overlay 10's code with its own bank in the window).  The main RAM's code may name
//   them (bread, the stubs' ...).  The sanctioned way, a read through a call that maps the bank (said.c's RB, bank.s's
//   said_b; hub_mem), is a source's "bankcheck: banked NAME ..." (the label's name, C's without its _)
function partsChecked(sources, objdir, cfg) {
  const part = seg => (/^SW_(\w+)_(CODE|RODATA)$/.exec(seg) || [])[1] || '';   // (A part's segment: its name)
  const areas = new Map(), runs = new Map(), block = k => (cfg.split(new RegExp('^' + k + '\\s*\\{', 'm'))[1] || '').split('}')[0];
  for (const l of block('MEMORY').split(/\r?\n/)) {          // (Each area of the window: its bank's name)
    const m = /^\s*(\w+)\s*:[^;]*\bstart\s*=\s*\$([0-9A-Fa-f]+)/.exec(l.replace(/#.*/, ''));
    if (m && /^OV\d+/.test(m[1]) && parseInt(m[2], 16) >= 0x8000 && parseInt(m[2], 16) < 0xA000) areas.set(m[1], m[1].replace(/^(OV\d+)\D+$/, '$1'));
  }
  for (const l of block('SEGMENTS').split(/\r?\n/)) {
    const m = /^\s*(\w+)\s*:([^;]*);/.exec(l.replace(/#.*/, ''));
    if (m) runs.set(m[1], (/\brun\s*=\s*(\w+)/.exec(m[2]) || /\bload\s*=\s*(\w+)/.exec(m[2]) || [])[1]);
  }
  const bank = seg => part(seg) || areas.get(runs.get(seg)) || '';   // (A part's, a window area's, or '': the main RAM's)
  const banked = new Set();
  for (const f of sources) for (const [, l] of fs.readFileSync(f, 'latin1').matchAll(/bankcheck:\s*banked\b([\w ]*)/g))
    l.trim().split(/\s+/).filter(Boolean).forEach(n => banked.add(n));
  const read = (file, seen) => {                        // (An assembly source's lines, its own .includes in place)
    if (seen.has(file)) return [];
    seen.add(file);
    const out = [];
    fs.readFileSync(file, 'latin1').split(/\r?\n/).forEach((l, i) => {
      const m = /^\s*\.include\s+"([^"]+)"/.exec(l), inc = m && path.resolve(path.dirname(file), m[1]);
      if (inc && fs.existsSync(inc)) out.push(...read(inc, seen));
      else out.push({ l, at: path.basename(file) + ' line ' + (i + 1) });
    });
    return out;
  };
  const files = sources.map(f => {                      // (Each label's segment: a C function's own, in its .proc;
    const asm = f.endsWith('.s');                       //   the file's; the program's, exported)
    const lines = asm ? read(f, new Set()) : fs.readFileSync(path.join(objdir, path.basename(f, '.c') + '.s'), 'latin1').split(/\r?\n/)
      .map((l, i) => ({ l, at: path.basename(f, '.c') + '.s line ' + (i + 1) }));
    const defs = new Map(), exported = new Set(), procOf = [], segOf = [], stack = [];
    let seg = 'CODE', proc = null, inMacro = false;
    lines.forEach(({ l }, i) => {
      let m;
      if (/^\s*\.macro\b/i.test(l)) inMacro = true;
      else if (/^\s*\.endmacro\b/i.test(l)) { inMacro = false; segOf[i] = null; return; }
      if (inMacro) { segOf[i] = null; return; }
      if ((m = /^\s*\.segment\s+"(\w+)"/.exec(l))) seg = m[1];
      else if ((m = /^\s*\.(code|rodata|data|bss|zeropage)\b/i.exec(l))) seg = m[1].toUpperCase();
      else if (/^\s*\.pushseg\b/i.test(l)) stack.push(seg);
      else if (/^\s*\.popseg\b/i.test(l)) seg = stack.pop() || 'CODE';
      else if ((m = /^\s*\.export\s+(.*)/.exec(l))) m[1].replace(/;.*/, '').split(',').forEach(n => exported.add(n.trim()));
      else if ((m = /^\.proc\s+(\w+)/.exec(l))) { defs.set(m[1], seg); proc = new Map(); }
      else if (/^\.endproc/.test(l)) proc = null;
      else if ((m = /^(\w+)\s*:/.exec(l))) (proc || defs).set(m[1], seg);
      procOf[i] = proc;
      segOf[i] = seg;
    });
    return { f, asm, lines, defs, exported, procOf, segOf };
  });
  const global = new Map();
  for (const { defs, exported } of files) for (const [n, s] of defs) if (exported.has(n)) global.set(n, s);
  const faults = [];
  for (const { f, asm, lines, defs, procOf, segOf } of files) {
    lines.forEach(({ l, at: where }, i) => {
      const seg = segOf[i];
      if (seg === null || /^\s*\.(dbg|proc|endproc|export|import|importzp|exportzp|fopt|setcpu|smart|autoimport|case|debuginfo|macpack|forceimport|segment|include|global|globalzp)\b/i.test(l)) return;
      const body = l.replace(/^\w+\s*:=?/, '').replace(/^\s*@\w+\s*:/, '').replace(/;.*/, '').replace(/"[^"]*"/g, '');
      if (asm && /^\s*(SWFN|SWPART)\b/.test(body)) return;      // (The stubs, the parts' records: swap.inc's)
      for (const [, n] of body.matchAll(asm ? /\b([A-Za-z_]\w*)\b/g : /\b(_\w+|[LMS][0-9A-F]{4})\b/g)) {
        const own = procOf[i], s = own && own.has(n) ? own.get(n) : defs.has(n) ? defs.get(n) : global.get(n), p = part(s || '');
        if (p && p !== part(seg)) faults.push(path.basename(f) + ': ' + n + ' (' + s + '\'s) used from ' + seg + ' (' + where + ')');
        else if (!p && s && bank(s) && bank(seg) && bank(s) !== bank(seg) && !banked.has(n.replace(/^_/, '')))
          faults.push(path.basename(f) + ': ' + n + ' (' + s + '\'s, ' + bank(s) + ') used from ' + seg + ' (' + bank(seg) + ', ' + where + ')');
      }
    });
  }
  if (faults.length) throw new Error('a swapped part\'s code or data reached from outside it, not through its stub, or an overlay\'s from ' +
    'another bank\'s code or data (task.js\'s partsChecked):\n  ' + faults.join('\n  '));
}

// A game's overlays' calls into its swapped parts checked for the window (savecrash's, 2026-11-19: "save", overlay 7's,
// called part 14's s_save_game, which left the hub's bank in the window, and the part's return went on into the hub's
// header as code).  A part's stub returns into the overlay's code at the window: the part, and what it calls, must
// leave the window as it found it.  From the C alone (its functions by their #pragma code-name: OVn's an overlay's,
// SW_name's a part's, s_NAME the part's function its stub NAME calls; a file's static functions its own): each call from
// an overlay's function to a part's stub, its part followed through what it calls (C functions; another part's
// through its stub) for a hub_map with no hub_back in the same function (hub_here ... hub_back puts the window back;
// hub_mem and the assembly's own aren't followed).  A call known to be safe (a path that maps nothing) is a source's
// "windowcheck: NAME" on its line or the two after.  Throws, with each
function windowChecked(sources) {
  const fns = new Map(), local = new Map();
  for (const f of sources.filter(f => f.endsWith('.c'))) {
    const lines = fs.readFileSync(f, 'latin1').split(/\r?\n/), stack = [], mine = new Map();
    let seg = 'CODE', m;
    local.set(f, mine);
    for (let i = 0; i < lines.length; i++) {
      const l = lines[i];
      if ((m = /^#pragma\s+code-name\s*\(\s*push\s*,\s*"(\w+)"\s*\)/.exec(l))) { stack.push(seg); seg = m[1]; continue; }
      if (/^#pragma\s+code-name\s*\(\s*pop\s*\)/.test(l)) { seg = stack.pop() || 'CODE'; continue; }
      if ((m = /^#pragma\s+code-name\s*\(\s*"(\w+)"\s*\)/.exec(l))) { seg = m[1]; continue; }
      if ((m = /^(static\s+)?(?!const\b|extern\b|typedef\b|#)[A-Za-z_][\w\s*]*?\b(\w+)\s*\(([^;{}]*)\)\s*$/.exec(l)) && lines[i + 1] === '{') {
        let j = i + 2;
        const body = [];
        while (j < lines.length && lines[j] !== '}') body.push(lines[j++]);
        const text = body.join('\n').replace(/\/\*[\s\S]*?\*\//g, ' ').replace(/"(?:[^"\\]|\\.)*"/g, '""');
        const fn = { name: m[2], seg, text, file: f, raw: body, at: i + 3 };
        (m[1] ? mine : fns).set(m[2], fn);
        i = j;
      }
    }
  }
  const find = (f, n) => local.get(f.file).get(n) || fns.get(n);
  const part = n => { const p = fns.get('s_' + n); return p && /^SW_/.test(p.seg) ? p : null; };
  const calls = t => [...new Set([...t.matchAll(/\b([A-Za-z_]\w*)\s*\(/g)].map(m => m[1]))];
  const memo = new Map();
  const leaves = (f, seen) => {                  // (Why f may return with another bank in the window; or null)
    if (memo.has(f)) return memo.get(f);
    if (seen.has(f)) return null;
    seen.add(f);
    let why = null;
    if (!/\bhub_back\s*\(/.test(f.text)) {
      if (/\bhub_map\s*\(/.test(f.text)) why = f.name + ' (hub_map)';
      else for (const c of calls(f.text)) {
        const g = part(c) || find(f, c), w = g && g !== f ? leaves(g, seen) : null;
        if (w) { why = f.name + ' -> ' + w; break; }
      }
    }
    memo.set(f, why);
    return why;
  };
  const faults = [];
  let n = 0;
  for (const f of [...fns.values(), ...[...local.values()].flatMap(m => [...m.values()])]) {
    if (!/^OV\d+/.test(f.seg)) continue;
    for (const c of calls(f.text)) {
      const p = local.get(f.file).has(c) ? null : part(c), w = p ? leaves(p, new Set()) : null;
      n += p ? 1 : 0;
      if (!w) continue;
      const k = f.raw.findIndex(l => new RegExp('\\b' + c + '\\s*\\(').test(l.replace(/\/\*.*?\*\//g, '')));
      if (new RegExp('windowcheck:\\s*' + c + '\\b').test(f.raw.slice(k, k + 3).join('\n'))) continue;
      faults.push(path.basename(f.file) + ':' + (f.at + k) + ' ' + f.name + ' (' + f.seg + ') calls ' + c + ' (' + p.seg + '\'s s_' + c + '): ' + w);
    }
  }
  if (faults.length) throw new Error('an overlay\'s call into a swapped part that may leave another bank in the window (task.js\'s windowChecked; ' +
    'put it back, hub_here ... hub_back, or mark a call known safe "windowcheck: NAME"):\n  ' + faults.join('\n  '));
  return n;
}

// A game's task's calls that give an overlay's own byte (its bank's, $8000-$9FFF: its statics, its strings) to a
// function that puts another bank in the window as it uses it (hub_mem, bread, a stub into another overlay ...):
// winargs.js's, from the compiler's output in objdir (games/dq0/OPEN.md's W16, 2026-12-16: way.c's cmd_hold,
// resolve.c's dig with no tool named, each bank 0's byte copied).  Throws, with each
function winargsChecked(kit, dir, objdir, cfg) {
  const fl = kit.cflags().cc, include = fl.flatMap((a, i) => a === '-I' ? [fl[i + 1]] : []);
  const r = require('./winargs.js').check(dir, objdir, cfg, include);
  if (r.faults.length) throw new Error('an overlay\'s own byte given to a function that maps another bank in as it uses it ' +
    '(task.js\'s winargsChecked, winargs.js: put it in the main RAM or on the C stack):\n  ' + r.faults.join('\n  '));
  return r;
}

// A game's task's code in the paged ROM (its config's ROMCODE: games/dq0/OPEN.md's A1; its bank at $A000 for the
// task's life, dq0lib.inc's ovl_load) checked in the compiler's output (objdir's .s of each .c): nothing the game's
// library calls back may be there or reach it, as the library's own bank is at $A000 while it calls: at.s's imports
// (the library's own vectors and tables: its hub_map, ask_maker ...), a function whose address is put in line.h's
// ln_way or walk.h's wk_reach, a record store's keep routine (a struct rpt's: rp.h's); each followed through its calls
// (a part's through its stub, NAME to s_NAME) and the functions whose addresses it takes.  Nor main (it runs before
// ovl_load has found the bank: itself, not what it calls after).  Only code goes there: no ROMRODATA (the ROM's bytes read with another bank at
// $A000 by the library or the kernel, through a pointer).  Throws, with each.  OUT: the ROM's functions, counted
function romChecked(dir, sources, objdir, cfg) {
  if (!/^\s*ROMCODE\s*:/m.test(cfg)) return 0;
  if (/^\s*ROMRODATA\s*:/m.test(cfg)) throw new Error(path.basename(dir) + '.cfg: ROMRODATA in the paged ROM, only code goes there (task.js\'s romChecked)');
  const fns = new Map(), rpts = new Set(), roots = new Map();
  for (const c of sources.filter(f => f.endsWith('.c'))) {
    for (const [, n] of fs.readFileSync(c, 'latin1').matchAll(/\bstruct\s+rpt\s+(\w+)\s*[=;[]/g)) rpts.add('_' + n);
    const s = path.join(objdir, path.basename(c, '.c') + '.s');
    let seg = 'CODE', fn = null, data = '', took = null, since = 99, m;
    for (const l of fs.readFileSync(s, 'latin1').split(/\r?\n/)) {
      const code = l.replace(/;.*/, '');
      if ((m = /^\s*\.segment\s+"(\w+)"/.exec(code))) { seg = m[1]; data = ''; continue; }
      if ((m = /^\.proc\s+(\w+)/.exec(code))) { fn = { name: m[1], seg, calls: new Set(), file: path.basename(c) }; fns.set(fn.name, fn); continue; }
      if (/^\.endproc/.test(code)) { fn = null; continue; }
      if (!fn) {                                                // (Data: a struct rpt's initializer's routines)
        if ((m = /^(\w+):/.exec(code))) data = m[1];
        if (rpts.has(data)) for (const [, n] of code.matchAll(/^\s*\.(?:addr|word)\s+(.*)$/g)) n.split(',').forEach(x => /^_\w+$/.test(x.trim()) && roots.set(x.trim(), 'a struct rpt\'s keep (' + data + ')'));
        continue;
      }
      if ((m = /\b(?:jsr|jmp)\s+(_\w+)/.exec(code))) fn.calls.add(m[1]);
      if ((m = /#[<>]\(\s*(_\w+)/.exec(code))) { fn.calls.add(m[1]); took = m[1]; since = 0; } else since++;
      if ((m = /\bst[axyz]\s+(_\w+)/.exec(code)) && took && since <= 4) {
        if (/^_(ln_way|wk_reach)$/.test(m[1])) roots.set(took, m[1].slice(1));
        else if (rpts.has(m[1])) roots.set(took, 'a struct rpt\'s keep (' + m[1] + ')');
      }
    }
  }
  const at = path.join(dir, 'at.s');
  if (fs.existsSync(at)) for (const l of fs.readFileSync(at, 'latin1').split(/\r?\n/)) {
    const m = /^\s*\.import\s+([^;]*)/.exec(l);
    if (m) m[1].split(',').map(x => x.trim()).filter(x => fns.has(x)).forEach(x => roots.set(x, 'at.s\'s, the library\'s'));
  }
  const faults = [], seen = new Map();
  if (fns.has('_main') && fns.get('_main').seg === 'ROMCODE') faults.push(fns.get('_main').file + ' main, in the ROM: it runs before ovl_load has found the bank');
  for (const [r, why] of roots) {
    const q = [[r, r.replace(/^_/, '') + ' (' + why + ')']];
    while (q.length) {
      const [n, way] = q.shift(), f = fns.get(n) || (!fns.has(n) && fns.get(n.replace(/^_/, '_s_')));
      if (!f || seen.has(f.name)) continue;
      seen.set(f.name, way);
      if (f.seg === 'ROMCODE') faults.push(f.file + ' ' + f.name.replace(/^_/, '') + ', in the ROM, reached: ' + way);
      for (const c of f.calls) q.push([c, way + ' -> ' + c.replace(/^_/, '')]);
    }
  }
  if (faults.length) throw new Error('a task\'s code in the paged ROM that the game\'s library may reach as it calls back, its own bank at $A000 then ' +
    '(task.js\'s romChecked):\n  ' + faults.join('\n  '));
  return [...fns.values()].filter(f => f.seg === 'ROMCODE').length;
}

// A link's stamp for its code in the paged ROM (romChecked's): the hash of the ROM's own bytes as a first link made them
// (rom: its file, the stamp 0 in it), 16 bits, not 0; the module's HX_VERSION and the task's, the link made again with
// it (games/dq0/dq0lib.inc's ovl_load: the ROM's code the card's task's).  The same bytes, the same stamp: a build that
// leaves the ROM's code as it was (a part's change, an overlay's) leaves the board's ROM good, no new flashing (A1's,
// 2026-12-08: the ROM's code holds every address of the main RAM it uses, so its bytes the same are the task's the
// same).  With them the game ROM chip's libraries (rom.txt's modules built from dq0/modules: dq0lib), as they're in
// that chip too (a1b, 2026-12-09: its own chip, U36): a chip of another build said, whichever of its modules changed.
// Not $FFFF either, an empty socket's.  OUT: ld65's -D for it
function romStamp(kit, rom) {
  const h = require('crypto').createHash('sha1').update(fs.readFileSync(rom));
  for (const n of kit.romGame()) if (fs.existsSync(path.join(DQ0, 'modules', n))) h.update(fs.readFileSync(kit.at('obj', 'modules', n + '.bin')));
  const k = h.digest().readUInt16LE(0), stamp = k === 0 || k === 0xFFFF ? 1 : k;
  return ['-D', '__ROMSTAMP__=$' + stamp.toString(16).toUpperCase().padStart(4, '0')];
}

// The games' room: each C program of games/ (its map, obj/games/NAME/NAME.map, and its link, its own NAME.cfg or
// sdk/c/hydra.cfg): its main RAM free, from its BSS's end to its swapped parts' area (__SWAP_START__: games/dq0/
// swap.inc), or, with none, to the C stack's least room (__RAMTOP__ - __STACKMIN__); each overlay's bytes free (OVn,
// of its own size: 8K as a rule) and each swapped part's (SW_name, of the area's: __SWAPSIZE__, by name in their order:
// parts.txt's).  One table of them all;
// a program with less main RAM free than its floor fails the build (floorOf, the user's floors: GAME-CRITIQUE.md's
// 6.2 and 7.4; the UI's, dq0's, 3,000; every other task of Dingus Quest Zero's, dq0*, 2,048, as they run together and
// grow; the theme compiler and the theme generator 512, tools run alone between dungeons and by the build, not in
// play beside the tasks, the user's of 2026-11-13; hmchar too, the game's character generator, run alone before a
// game's world starts and on its own: the same class, even2's, 2026-11-25); another game's program short of TASK_FLOOR,
// only a warning.  And the headroom (the user's standing rule, 2026-11-17: a part or
// bank under 64 bytes free has its room won back before the next feature): each main RAM within HEADROOM of its
// floor, each overlay's and swapped part's bank with under HEADROOM free (marked !), listed.  Nothing else of a
// task's is past its BSS's end: no heap (a dq0 task that takes in malloc fails: cc65's heap runs from the BSS's end
// to the stack's, over the swap area, and isn't counted), the C stack's least room (__STACKMIN__) above the measure's
// top, its arguments at TASK_ARGS ($0350).  OUT: { text, faults }
const TASK_FLOOR = 2048, FLOORS = { dq0: 3000, themec: 512, themegen: 512, hmchar: 512 }, HEADROOM = 64;
const floorOf = name => FLOORS[name] !== undefined ? FLOORS[name] : TASK_FLOOR;
const floored = name => /^dq0/.test(name) || FLOORS[name] !== undefined;     // (Below its floor, the build fails)
function room(kit, names) {
  const { at, atBase, isC } = kit;
  const rows = [], faults = [], warns = [], lows = [], hex = n => '$' + n.toString(16).toUpperCase();
  const byNumber = (a, b) => parseInt(a[0].slice(2)) - parseInt(b[0].slice(2));
  for (const name of names) {
    const map = at('obj', 'games', name, name + '.map'), made = at('obj', 'games', name, name + '.cfg'),   // (A task's made
      own = fs.existsSync(path.join(GAMES, name, 'parts.txt')) && fs.existsSync(made) ? made : path.join(GAMES, name, name + '.cfg');   //   config, parts.js's)
    if (!fs.existsSync(map) || !isC(path.join(GAMES, name))) continue;   // (An assembly program's room: its own, hyx2.cfg's)
    const m = fs.readFileSync(map, 'latin1'), cfg = fs.readFileSync(fs.existsSync(own) ? own : atBase('sdk', 'c', 'hydra.cfg'), 'latin1');
    const seg = {}, sym = {}, size = {}, load = {}, run = {};
    const list = (m.split('Segment list:')[1] || '').split('Exports list')[0];
    for (const [, n, e, z] of list.matchAll(/^(\w+)\s+[0-9A-F]{6}\s+([0-9A-F]{6})\s+([0-9A-F]{6})/gm)) seg[n] = { end: parseInt(e, 16), size: parseInt(z, 16) };
    for (const [, n, v] of m.matchAll(/\b(__\w+__)\s+([0-9A-F]{6})\s+R/g)) sym[n] = parseInt(v, 16);
    const block = k => (cfg.split(new RegExp('^' + k + '\\s*\\{', 'm'))[1] || '').split('}')[0];
    for (const [, n, z] of block('MEMORY').matchAll(/^\s*(\w+):[^;]*\bsize\s*=\s*\$([0-9A-Fa-f]+)/gm)) size[n] = parseInt(z, 16);
    for (const [, n, l, r] of block('SEGMENTS').matchAll(/^\s*(\w+):\s*load\s*=\s*(\w+)(?:,\s*run\s*=\s*(\w+))?/gm)) { load[n] = l; if (r) run[n] = r; }
    if (!seg.BSS || sym.__RAMTOP__ === undefined) throw new Error('games/' + name + ': no BSS, or no __RAMTOP__, in its map');
    const top = sym.__SWAP_START__ !== undefined ? sym.__SWAP_START__ : sym.__RAMTOP__ - sym.__STACKMIN__;
    const free = top - (seg.BSS.end + 1), task = /^dq0/.test(name), floor = floorOf(name);
    if (/\((_heap|malloc|calloc|realloc|free|_heapadd)\.o\)/.test(m) && task)   // (cc65's heap: from the BSS's end
      faults.push(name + ' takes in the heap (malloc: from its BSS\'s end up, into the swap area, uncounted)');   //   to the stack's)
    const used = by => { const u = {}; for (const [n, s] of Object.entries(seg)) if (by[n]) u[by[n]] = (u[by[n]] || 0) + s.size; return u; };
    const ov = Object.entries(used(load)).filter(([a]) => /^OV\d+$/.test(a) && size[a]).sort(byNumber);
    const order = [...block('MEMORY').matchAll(/^\s*(\w+):/gm)].map(m => m[1]), sw =Object.entries(used(run)).filter(([a]) => /^SW_\w+$/.test(a))   // (The parts in their
      .sort((a, b) => order.indexOf(a[0]) - order.indexOf(b[0]));                                         //   order, the config's)
    const short = [];                                   // (Its main RAM near its floor, its overlays and parts under HEADROOM)
    if (floored(name) && free >= floor && free - floor < HEADROOM) short.push('main RAM ' + free + ' (' + (free - floor) + ' over its ' + floor + ')');
    const left = (what, list, of) => {
      const s = [];
      const text = list.map(([a, u]) => {
        const free = of(a) - u;
        const n = what === 'part' ? a.slice(3) : a.slice(2);   // (A part by its name, SW_name's; an overlay by its number)
        if (free < HEADROOM) s.push(n + ' (' + free + ')');
        return n + ' ' + free + (of(a) !== 0x2000 && what === 'overlay' ? ' of ' + of(a) : '') + (free < HEADROOM ? '!' : '');
      }).join(', ');
      if (s.length) short.push(what + (s.length > 1 ? 's ' : ' ') + s.join(', '));
      return text;
    };
    if (free < floor) (floored(name) ? faults : warns).push(name + "'s main RAM: " + free + ' bytes free, under ' + floor);
    rows.push('  ' + name.padEnd(9) + String(free).padStart(6) + (free < floor ? '!' : ' ') + ' (' + hex(seg.BSS.end + 1) + '-' +
      hex(top - 1) + (sw.length ? '; the swap area ' + hex(top) + ', ' + sym.__SWAPSIZE__ + ' bytes)' : ')'));
    if (ov.length) rows.push('             overlays (of 8192):  ' + left('overlay', ov, a => size[a]));
    if (sw.length) rows.push('             parts (of ' + sym.__SWAPSIZE__ + '):' + ' '.repeat(Math.max(1, 6 - String(sym.__SWAPSIZE__).length)) + left('part', sw, () => sym.__SWAPSIZE__));
    const placed = at('obj', 'games', name, 'placed.txt'), moved = fs.existsSync(placed) && own === made ?   // (Parts the build
      fs.readFileSync(placed, 'latin1').split('\n').filter(Boolean).map(l => l.split(' ')) : [];               //   put in banks
    if (moved.length) rows.push('             parts not in parts.txt\'s banks (theirs full): ' +                //   not parts.txt's:
      moved.map(([n, f, t]) => n + ' in ' + t + ', not ' + f).join(', '));                                      //   games/dq0/parts.js)
    const fns = at('obj', 'games', name, 'moved.txt'), fmoved = fs.existsSync(fns) && own === made ?   // (Functions the build
      fs.readFileSync(fns, 'latin1').split('\n').filter(Boolean).map(l => l.split(' ')) : [];          //   moved from a part
    if (fmoved.length) rows.push('             moved from parts past the swap area: ' +               //   past the area: pack.js)
      fmoved.map(([n, f, t, b]) => n + ' (' + b + ') from ' + f + ' to ' + t).join(', '));
    if (short.length) lows.push(name + "'s " + short.join(' and '));
  }
  const text = ["The games' room (bytes free: the main RAM's, from the BSS's end; at least " + FLOORS.dq0 + " for the UI, " + TASK_FLOOR +
    " for dq0's other tasks, " + FLOORS.themec + ' for themec, themegen and hmchar; ! short, or an ' +
    'overlay or a part under ' + HEADROOM + '):', ...rows, ...warns.map(w => '  warning: ' + w),
    ...(lows.length ? ['  headroom (the standing rule: room won back before the next feature), under ' + HEADROOM + ' bytes free or within ' +
      HEADROOM + ' of a floor:', ...lows.map(l => '    ' + l)] : [])].join('\n');
  return { text, faults };
}

// A game's task's overlays' count, one source: its config's (cfg) OVn areas (OV5T, the rest of OV5's bank, not one),
// given its C and its assembly as OVLS (critique 6.2: the count once kept by hand in three files, 2026-11-19; a 22nd
// overlay with bank.s's table left short overran it, 2026-10-31).  Throws at a count its sources keep by hand: an
// assembly's OVMAX, OVL_BANKS or OVBANKS a number, or its _ovbank's room; the C's ovbank[] a number, or OVLS,
// OVBANKS or ACCT_NOV #defined as one.  OUT: the compilers' arguments (-D OVLS=n)
function overlaysCounted(dir, cfg) {
  const mem = (fs.readFileSync(cfg, 'latin1').split(/^MEMORY\s*\{/m)[1] || '').split('}')[0];
  const n = (mem.replace(/#.*/g, '').match(/^\s*OV\d+\s*:/gm) || []).length, faults = [];
  for (const f of fs.readdirSync(dir).filter(f => /\.(s|inc|c|h)$/.test(f))) {
    fs.readFileSync(path.join(dir, f), 'latin1').split(/\r?\n/).forEach((l, i) => {
      const s = /\.(s|inc)$/.test(f) ? l.replace(/;.*/, '') : l.replace(/\/\*.*?(\*\/|$)/g, '').replace(/\/\/.*/, '');
      if (/\.(s|inc)$/.test(f) ? /^\s*(OVMAX|OVL_BANKS|OVBANKS)\s*=\s*\d|^_ovbank:\s*\.res\s+\d/.test(s) :
        /\bovbank\s*\[\s*\d+\s*\]\s*;/.test(s) && /\bextern\b/.test(s) || /^\s*#\s*define\s+(OVLS|OVBANKS|ACCT_NOV)\s+\d/.test(s))
        faults.push(f + ' line ' + (i + 1) + ': ' + l.trim());
    });
  }
  if (faults.length) throw new Error(path.basename(dir) + ': its overlays\' count kept by hand (its config\'s ' + n + ' OVn, OVLS: task.js\'s ' +
    'overlaysCounted):\n  ' + faults.join('\n  '));
  return ['-D', 'OVLS=' + n];
}

// One of the game's tasks (its folder has a link config of its own, NAME.cfg): its C and assembly compiled into objdir, its
// overlays' count, OVLS, given to both (overlaysCounted); with a parts.txt, its swapped parts and its config made by
// the build (dq0build.js's swappedParts); its sources and the compiler's output checked.  extra: more of cc65's
// arguments.  OUT: { objs, cfg: its link's config, again(out): once it's linked into out, ld65's arguments to link it
// again with, its code in the paged ROM stamped (romStamp's), or null if it has none there }
function task(kit, dir, objdir, extra = []) {
  const { csources, compileC, run, runAll, CC65 } = kit;
  let own = path.join(dir, path.basename(dir) + '.cfg'), objs;
  const ovls = overlaysCounted(dir, own), cc = [...extra, ...ovls];
  if (fs.existsSync(path.join(dir, 'parts.txt'))) {
    objs = require('./dq0build.js').swappedParts(dir, objdir, cc, { cc65: args => run(CC65, args), cc65all: list => runAll(CC65, list),
      od65: kit.od65, csources, flags: kit.cflags(), compileC: (files, od, ex, asEx = []) => compileC(files, od, ex, [...asEx, ...ovls]) });
    own = path.join(objdir, path.basename(dir) + '.cfg');
  } else {
    objs = compileC(csources(dir), objdir, cc, ovls);
  }
  const sources = csources(dir), cfg = fs.readFileSync(own, 'latin1');
  partsChecked(sources, objdir, cfg);
  windowChecked(sources);
  winargsChecked(kit, dir, objdir, cfg);
  return { objs, cfg: own, again: out => romChecked(dir, sources, objdir, cfg) ? romStamp(kit, out + '.rom') : null };
}

// A game's code in the paged ROM (A1, 2026-12-08: games/dq0/OPEN.md's A1): a task's link's ROM area (its NAME.cfg's
// ROM, file "%O.rom": obj/games/NAME.hyx.rom), a library module whose header its own code makes (games/dq0w/rom.s);
// rom.txt lists it by its header's name, after the system's; obj/modules/NAME.bin its image, as a module's is.  OUT: {
// its name: its image }
function modules(kit) {
  const dir = kit.at('obj', 'games'), out = {};
  for (const f of fs.existsSync(dir) ? fs.readdirSync(dir).filter(f => f.endsWith('.hyx.rom')) : []) {
    const data = fs.readFileSync(path.join(dir, f));
    if (data.length < 48 || data.toString('latin1', 0, 4) !== 'HYX2') throw new Error('obj/games/' + f + ': no module header (ROMHDR first)');
    const name = data.toString('latin1', 36, 48).replace(/\0.*$/s, '');
    out[name] = data;
    fs.writeFileSync(kit.at('obj', 'modules', name + '.bin'), data);   // (Where the tests' images find it: sim/test.js's)
  }
  return out;
}

// What the card has that only the built system makes: Gold Digger as HyForth keeps it once it's loaded (its quick start)
const card = (kit, machine, image, say) => require('../../golddigger/image.js').make(kit, machine, image, say);

module.exports = { generate, task, modules, card, room };
