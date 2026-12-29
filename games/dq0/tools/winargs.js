// ****************************************************************************
// winargs.js - a game task's calls checked for an argument that is the address of an overlay's own byte, given to
// a function that maps another bank into the window ($8000-$9FFF) while it uses it (games/dq0/OPEN.md's W16,
// 2026-12-16).  An overlay's code, its literals and its data (a file's statics with "#pragma static-locals" on, its
// strings) are in its bank at $8000-$9FFF: a function that puts another bank there (hub_mem, bread, a stub into
// another overlay ...) and reads or writes through such an address reaches the other bank's byte, not the overlay's
// (way.c's cmd_hold, resolve.c's dig with no tool named, 994c7a99's o_rest_keeps: each a hub_mem with the overlay's
// own byte its source, which copied bank 0's byte there).
//
// From the compiler's output (objdir's .s of each .c; the hand-written assembly calls none of them with an address of
// its own), each function followed through its code: what each of .A, .X, the C stack's bytes and the static bytes
// it writes may hold (the addresses of the window's labels, by their segments as the task's config puts them; the
// function's own arguments, as "its argument i"), each call's arguments read off them as the callee's prototype
// lays them out (cc65's: the last in .A and .X, the rest on the C stack, a variadic call's all there, .Y their bytes).
// A label's address followed through what cc65 makes of a pointer (an add, a copy to the C stack and back, a static
// pointer) and lost where it reads through it.  A pointer only computed as it runs (a table's entry) isn't seen here:
// the tests' runner checks the calls as they're made (tests/lib/winargs.js).
//
// The functions that map (the hostile ones), and which of their arguments they use with the other bank there:
//   - the assembly's copies (COPIES, below: hub_mem's to and from, bread's to, bwrite's from, the hub's rings ...);
//   - an overlay's function called through its stub (ovcall's: its overlay's bank put in the window first): every
//     pointer, but one into that same overlay;
//   - a C function that passes its own argument on to one of those (followed: "its argument i" at the call);
//   - a C function that maps a bank itself (hub_map, setbank, cat_map: its code's calls) with a pointer argument:
//     every pointer, unless its source says which it uses only with the caller's bank in the window, a
//     "winargs: keeps NAME" in a comment in the function (NAME its argument's name, or "all").
// A call that gives one of those an address in the window but the callee's own bank's is a fault.  Faults are
// returned (task.js's winargsChecked throws them), each "file line N (function): callee's argument i, the address of
// LABEL (segment, bank's): why".
//
// node games/dq0/tools/winargs.js TASK [-v]   the check of a built task (obj/games/TASK), its faults and its counts; -v each
//                                   call given a window address, hostile or not
// ****************************************************************************
'use strict';
const fs = require('fs'), path = require('path');

// The assembly's functions that map a bank while they use a pointer argument: name -> the arguments (0 the first)
// whose addresses must not be in the window but the bank's own (said_b's: its overlays').  The hub's rings (hub.c's,
// each with bank 0 or DEN_BANK in the window as it copies the message) are C, found as they map (MAPPERS)
const COPIES = {
  hub_mem: [1, 2],      // (bank, to, from, n): one of them the hub's, in the window; neither an overlay's own
  bread: [1, 2],        // (bank, from, to, n): from the bank's, to the main RAM's
  bwrite: [1, 2],       // (bank, to, from, n)
  said_b: [0],          // (p): the phrase table's banks, overlays 28-31 (dq0.cfg), and only theirs
  m1: [1], m2: [1, 2],  // (f, a, b: the world's calls of f, the catalogue's code, with CAT_BANK in the window: dq0w/bank.s)
  bank_fn_: [0, 1], bank_setup: [0],   // (A bank program's names, kept and read with its bank in the window: bankprog.h)
};
const OWN = { said_b: /^OV(28|29|30|31)$/ };   // (A copy's own banks: an address in them is what it's given)
// The calls that map a bank: a C function that makes one (or its asm's own) is hostile for its pointer arguments
const MAPPERS = new Set(['hub_map', 'setbank', 'cat_map', 'hub_back', 'item_map', 'bank_map', 'hub0']);

// The C runtime's helpers (cc65's), by what they do to the C stack and .A, .X: [bytes popped (negative: pushed),
// what .A and .X hold after: 'keep', 'none' (no address), 'pop' (what it popped: the tos* adds), or a special]
const HELPERS = (() => {
  const h = new Map();
  const set = (names, v) => names.split(/\s+/).filter(Boolean).forEach(n => h.set(n, v));
  set('incax1 incax2 incax3 incax4 incax5 incax6 incax7 incax8 incaxy decax1 decax2 decax3 decax4 decax5 decax6 decax7 decax8 decaxy inceaxy deceaxy axulong axlong', ['keep']);
  set('ldaxi ldaxidx ldaidx ldeaxi ldeaxidx aslax1 aslax2 aslax3 aslax4 aslax7 aslaxy asleax4 shlax1 shlax2 shlax3 shlax4 shlax7 shlaxy ' +
    'shleax1 shleax2 shleax3 shleax4 shrax1 shrax2 shrax3 shrax4 shrax7 shraxy shreax1 shreax2 shreax3 shreax4 asrax1 asrax2 asrax3 ' +
    'asrax4 asraxy mulax3 mulax5 mulax6 mulax7 mulax9 mulax10 bnega bnegax bnegeax booleq boolne boolult boolugt boolge boolule booluge ' +
    'boollt boolgt boolle negax complax utsteax laddeq laddeqa laddeq1 lsubeq ldptr1ysp ldptr10sp addeqysp addeq0sp subeqysp subeq0sp ' +
    'laddeqysp laddeq0sp lsubeq0sp lsubeqysp leaa0sp leaaxsp', ['none']);
  return h;
})();

// A prototype's parameter: its bytes and whether it's a pointer (cc65's sizes: char 1, int 2, long 4, a pointer 2)
function param(t, typedefs) {
  t = t.replace(/\b(const|volatile|register|__near__|__far__|signed|static)\b/g, ' ').replace(/\s+/g, ' ').trim();
  if (/\*|\[|\(/.test(t)) return { size: 2, ptr: true };   // (A pointer, an array, a function pointer)
  if (/^(struct|union|enum)\b/.test(t)) return /^enum\b/.test(t) ? { size: 2 } : null;
  const w = t.split(' ');
  if (w.length > 1 && !/^(char|int|short|long|unsigned|void)$/.test(w[w.length - 1])) w.pop();   // (Its name)
  const s = w.join(' ');
  if (/\blong\b/.test(s)) return { size: 4 };
  if (/\bchar\b/.test(s)) return { size: 1 };
  if (/\b(int|short|unsigned)\b/.test(s)) return { size: 2 };
  if (w.length === 1 && typedefs.has(w[0])) return typedefs.get(w[0]);
  return null;
}
function proto(text, typedefs) {                // (A prototype's parameter list: { params, variadic, cdecl } or null)
  text = text.replace(/;?\s*$/, '');
  if (!text.endsWith(')')) return null;
  let d = 0, at = -1;                           // (Its last parenthesis's match: the list, a function pointer's own in it)
  for (let i = text.length - 1; i >= 0; i--) { d += text[i] === ')' ? 1 : text[i] === '(' ? -1 : 0; if (!d) { at = i; break; } }
  if (at < 0) return null;
  const list = text.slice(at + 1, -1).trim(), out = { params: [], variadic: false, cdecl: /__cdecl__/.test(text) }, parts = [];
  if (list === '' || list === 'void') return out;
  d = 0;
  let from = 0;
  for (let i = 0; i <= list.length; i++) {
    if (i === list.length || list[i] === ',' && !d) { parts.push(list.slice(from, i).trim()); from = i + 1; }
    else d += list[i] === '(' ? 1 : list[i] === ')' ? -1 : 0;
  }
  for (const p of parts) {
    if (p === '...') { out.variadic = true; continue; }
    const q = param(p, typedefs);
    if (!q) return null;
    out.params.push(q);
  }
  return out;
}

// The C's declarations a task may call: its .c files' (at the line's start: the file's own, a stub's) and those of
// every header they include, found in the include folders (the compiler's -I list) as cc65 finds them.  name ->
// proto, or null where two disagree.  Typedefs of a plain type first
function declarations(cfiles, include) {
  const files = [], seen = new Set();
  const add = f => {
    if (seen.has(f)) return;
    seen.add(f);
    files.push(f);
    for (const [, q, n] of fs.readFileSync(f, 'latin1').matchAll(/^\s*#\s*include\s*([<"])([^>"]+)[>"]/gm)) {
      const at = [...(q === '"' ? [path.dirname(f)] : []), ...include].map(d => path.join(d, n)).find(p => fs.existsSync(p));
      if (at && /\.[hc]$/.test(at)) add(at);   // (A .c included: the task's from another's folder)
    }
  };
  cfiles.forEach(add);
  const texts = files.map(f => {
    let t = fs.readFileSync(f, 'latin1').replace(/\/\*[\s\S]*?\*\//g, ' ').replace(/\/\/.*$/gm, '');
    if (f.endsWith('.c')) t = t.split(/\r?\n/).filter(l => /^[A-Za-z_]/.test(l) && !/^(typedef|struct|union|enum|static\s+const)\b/.test(l)).map(l => l.replace(/[;{]?\s*$/, ';')).join('\n');
    return t;
  });
  const typedefs = new Map();
  for (const t of texts) for (const [, ty, n] of t.matchAll(/typedef\s+([\w\s]+?)\s+(\w+)\s*;/g)) {
    const q = param(ty, typedefs);
    if (q) typedefs.set(n, q);
  }
  const decl = new Map([['__bzero', { params: [{ size: 2, ptr: true }, { size: 2 }], variadic: false, cdecl: false }]]);
  for (const t of texts) {
    const flat = t.replace(/^\s*#.*$/gm, ' ').replace(/\s+/g, ' ').replace(/__attribute__\s*\(\([^()]*\)\)/g, ' ');
    for (const st of flat.split(/[;{}]/)) {    // (Each declaration: its type, its name, its parameters (balanced))
      const m = /^\s*(?:extern\s+)?([A-Za-z_][\w\s\*]*?)\b(\w+)\s*\((.*)\)\s*$/.exec(st);
      if (!m || /^(if|while|for|switch|return|sizeof)$/.test(m[2]) || /\b(static|typedef)\b/.test(m[1])) continue;
      const n = m[2], p = proto('(' + m[3] + ')', typedefs);
      if (!p) continue;
      const k = JSON.stringify(p);
      if (!decl.has(n)) decl.set(n, p);
      else if (decl.get(n) && JSON.stringify(decl.get(n)) !== k) decl.set(n, null);
    }
  }
  return { decl, typedefs, files };
}

// The task's config: the window's areas (an overlay's OVn and OVnT, the world's KIN and CAT; the phrase table's
// OV29 ... too, read at $8000 by said_b) by their banks' names, and each segment's area
function layout(cfg) {
  const block = k => (cfg.split(new RegExp('^' + k + '\\s*\\{', 'm'))[1] || '').split('}')[0];
  const areas = new Map(), runs = new Map();
  for (const l of block('MEMORY').split(/\r?\n/)) {
    const m = /^\s*(\w+)\s*:[^;]*\bstart\s*=\s*\$([0-9A-Fa-f]+)/.exec(l.replace(/#.*/, ''));
    if (!m) continue;
    const a = parseInt(m[2], 16);
    if (/^OV\d+/.test(m[1]) || a >= 0x8000 && a < 0xA000) areas.set(m[1], m[1].replace(/^(OV\d+)\D+$/, '$1'));
  }
  for (const l of block('SEGMENTS').split(/\r?\n/)) {
    const m = /^\s*(\w+)\s*:([^;]*);/.exec(l.replace(/#.*/, ''));
    if (m) runs.set(m[1], (/\brun\s*=\s*(\w+)/.exec(m[2]) || /\bload\s*=\s*(\w+)/.exec(m[2]) || [])[1]);
  }
  return seg => areas.get(runs.get(seg)) || '';
}

// A compiled C file read: its lines, each label's segment (a .proc's own labels its own), its aliases (S0013 :=
// S0012+0), its functions' prototypes (cc65's comment before each) and their lines
function readAsm(file, typedefs) {
  const lines = fs.readFileSync(file, 'latin1').split(/\r?\n/);
  const defs = new Map(), alias = new Map(), exported = new Set(), procs = [];
  let seg = 'CODE', proc = null, last = '';
  lines.forEach((l, i) => {
    let m;
    if ((m = /^\.segment\s+"(\w+)"/.exec(l))) seg = m[1];
    else if ((m = /^\s*\.export\s+(.*)/.exec(l))) m[1].replace(/;.*/, '').split(',').forEach(n => exported.add(n.trim().replace(/:.*/, '')));
    else if ((m = /^\.proc\s+(\w+)/.exec(l))) {
      const c = /^;\s*(.*\b\w+\s*\(.*\))\s*$/.exec(last);
      proc = { name: m[1], seg, from: i, to: lines.length, own: new Map(), proto: c ? proto(c[1], typedefs) : null };
      procs.push(proc);
      defs.set(m[1], seg);
    } else if (/^\.endproc/.test(l)) { proc.to = i; proc = null; }
    else if ((m = /^(\w+)\s*:=\s*(\w+)/.exec(l))) (proc ? proc.own : alias).set(m[1], { alias: m[2] });
    else if ((m = /^(\w+)\s*:/.exec(l))) (proc ? proc.own : defs).set(m[1], seg);
    if (/^;\s*\S/.test(l) && !/^; -+$/.test(l)) last = l;
  });
  for (const [n, a] of alias) defs.set(n, a);
  return { file, lines, defs, exported, procs };
}

// One function followed: its calls, each with what its arguments may be (sets of tags: "W bank label" an address in
// the window, "P i" the function's own argument i)
function follow(asm, proc, ctx) {
  const { lines, defs } = asm, calls = [];
  const none = () => new Set(), uni = (...s) => { const o = new Set(); s.forEach(x => x && x.forEach(v => o.add(v))); return o; };
  const fresh = () => ({ A: none(), X: none(), Y: null, cells: [], hw: [] });
  const copy = s => ({ A: s.A, X: s.X, Y: s.Y, cells: s.cells.slice(), hw: s.hw.slice() });
  const merge = (a, b) => {
    if (!a) return b;
    if (!b) return a;
    const n = Math.max(a.cells.length, b.cells.length), cells = [];
    for (let i = 0; i < n; i++) cells.push(uni(a.cells[i], b.cells[i]));
    const ys = [...new Set([a.Y, b.Y].flat())];   // (.Y: a variadic call's bytes, its paths' each, cc65's tails merged)
    return { A: uni(a.A, b.A), X: uni(a.X, b.X), Y: ys.includes(null) ? null : ys.length > 1 ? ys : ys[0], cells, hw: a.hw.length === b.hw.length ? a.hw.map((v, i) => uni(v, b.hw[i])) : [] };
  };
  const tagOf = expr => {                       // (An operand's label: its tag if it's the window's)
    const m = /([A-Za-z_]\w*)/.exec(expr);
    if (!m) return null;
    let n = m[1], s = proc.own.has(n) ? proc.own.get(n) : defs.has(n) ? defs.get(n) : ctx.global.get(n);
    for (let k = 0; s && typeof s === 'object' && k < 8; k++) { n = s.alias; s = proc.own.has(n) ? proc.own.get(n) : defs.has(n) ? defs.get(n) : ctx.global.get(n); }
    const b = typeof s === 'string' ? ctx.bank(s) : '';
    return b ? 'W ' + b + ' ' + m[1] + ' ' + s : null;
  };
  const mem = new Map();                        // (What a static byte, or the zero page's, was given: its name+offset)
  const memKey = op => { const m = /^\s*([A-Za-z_]\w*)\s*(?:\+\s*(\d+))?\s*$/.exec(op); return m ? m[1] + '+' + (m[2] || 0) : null; };
  // Its arguments as the function begins: those on the C stack, the last in .A and .X (fastcall)
  let st = fresh();
  const pr = proc.proto;
  if (pr) {
    const n = pr.params.length, last = !pr.variadic && !pr.cdecl && n ? n - 1 : -1;
    for (let i = 0; i < n; i++) {
      if (i === last) { st.A = new Set(['P ' + i]); st.X = new Set(['P ' + i]); continue; }
      for (let b = 0; b < pr.params[i].size; b++) st.cells.unshift(new Set(['P ' + i]));
    }
  }
  const pending = new Map(), seen = new Set();
  let line = path.basename(asm.file, '.s') + '.c', dead = false;
  const push = (n, sets) => { for (let i = n - 1; i >= 0; i--) st.cells.unshift(sets[i] || none()); };
  const pop = n => st.cells.splice(0, Math.max(0, n));
  const cellsAt = (y, n) => { const o = []; for (let i = 0; i < n; i++) o.push(st.cells[y + i] || none()); return o; };
  const call = (name, at) => {                  // (A call of a C function or a stub: its arguments read, then popped)
    const p = ctx.protoOf(name, asm);
    if (!p) { calls.push({ name, at, line, unknown: true }); st = fresh(); return; }
    const n = p.params.length, args = [];
    if (p.variadic || p.cdecl) {                // (All on the C stack, the first deepest; a variadic call's .Y their bytes)
      const totals = p.variadic ? [st.Y].flat() : [p.params.reduce((a, q) => a + q.size, 0)];
      if (totals.includes(null)) { calls.push({ name, at, line, unknown: true }); st = fresh(); return; }
      for (const total of totals) {
        let off = total, k = 0;
        const put = s => { args[k] = uni(args[k], s); k++; };
        for (let i = 0; i < n; i++) { off -= p.params[i].size; put(uni(...cellsAt(off, p.params[i].size))); }
        for (; off >= 2; off -= 2) put(uni(...cellsAt(off - 2, 2)));   // (The variadic arguments, by twos)
      }
      calls.push({ name, at, line, args, params: p.params });
      if (totals.length > 1) st = fresh(); else pop(totals[0]);   // (Paths of two depths: what's under them not known)
      st.A = none(); st.X = none(); st.Y = null;
      return;
    } else {
      let off = 0;
      const stacked = p.params.slice(0, Math.max(0, n - 1)).reduce((a, q) => a + q.size, 0);
      off = stacked;
      for (let i = 0; i < n - 1; i++) { off -= p.params[i].size; args.push(uni(...cellsAt(off, p.params[i].size))); }
      if (n) args.push(p.params[n - 1].size === 1 ? st.A : uni(st.A, st.X));
      pop(stacked);
    }
    calls.push({ name, at, line, args, params: p.params });
    st.A = none(); st.X = none(); st.Y = null;
  };
  const helper = (name, at) => {                // (A runtime helper; false if it isn't one known)
    let m;
    const h = HELPERS.get(name);
    if (h) { if (h[0] === 'none') { st.A = none(); st.X = none(); } return true; }
    if (name === 'pushax') push(2, [st.A, st.X]);
    else if (name === 'pusha') push(1, [st.A]);
    else if (name === 'pusha0' || name === 'pushaFF') push(2, [st.A, none()]);
    else if (/^push[0-7]$/.test(name) || name === 'pushw' || name === 'pushwidx' || /^pushc[0-2]$/.test(name)) push(/^pushc/.test(name) ? 1 : 2, []);
    else if (name === 'pusheax' || name === 'push0ax') push(4, [st.A, st.X, none(), none()]);
    else if (name === 'pushl0') push(4, []);
    // (cc65's runtime: pushwysp's .Y the word's high byte's offset after the C stack is lowered by 2, ldaxysp's the
    // high byte's, ldeaxysp's the long's highest byte's; staxysp's and steaxysp's the low byte's)
    else if (name === 'pushw0sp' || name === 'pushwysp') push(2, cellsAt(name === 'pushw0sp' ? 0 : (st.Y || 3) - 3, 2));
    else if (name === 'ldaxysp' || name === 'ldax0sp') { const c = cellsAt(name === 'ldax0sp' ? 0 : (st.Y || 1) - 1, 2); st.A = c[0]; st.X = c[1]; }
    else if (name === 'ldeaxysp' || name === 'ldeax0sp') { const c = cellsAt(name === 'ldeax0sp' ? 0 : (st.Y || 3) - 3, 2); st.A = c[0]; st.X = c[1]; }
    else if (name === 'staxysp' || name === 'stax0sp' || name === 'steaxysp' || name === 'steax0sp') {
      const y = /0sp$/.test(name) ? 0 : st.Y || 0; st.cells[y] = st.A; st.cells[y + 1] = st.X;
    } else if (name === 'staspidx' || name === 'staxspidx' || name === 'steaxspidx' || name === 'popptr1') pop(2);
    else if ((m = /^incsp([1-8])$/.exec(name))) pop(+m[1]);
    else if (name === 'addysp') pop(st.Y || 0);
    else if ((m = /^decsp([1-8])$/.exec(name))) push(+m[1], []);
    else if (name === 'subysp') push(st.Y || 0, []);
    else if (name === 'popax') { const c = cellsAt(0, 2); st.A = c[0]; st.X = c[1]; pop(2); }
    else if (name === 'popa') { st.A = cellsAt(0, 1)[0]; pop(1); }
    else if (name === 'popeax') { const c = cellsAt(0, 2); st.A = c[0]; st.X = c[1]; pop(4); }
    else if (name === 'toslong' || name === 'tosulong') push(2, []);
    else if (/^tos/.test(name)) {
      const n = /eax$/.test(name) ? 4 : 2, c = cellsAt(0, n);
      pop(n);
      if (/^tos(add|sub)/.test(name)) { st.A = uni(st.A, ...c); st.X = uni(st.X, ...c); } else { st.A = none(); st.X = none(); }
    } else if (name === 'enter') push(1, []);
    else if (name === 'callax' || name === 'callptr4' || name === 'jmpvec') { calls.push({ name, at, line, unknown: true }); st = fresh(); }
    else if (name === 'leave' || name === 'leavey') dead = true;
    else return false;
    st.Y = null;
    return true;
  };
  for (let i = proc.from + 1; i < proc.to; i++) {
    let l = lines[i], m;
    if ((m = /^\s*\.dbg\s+line,\s*"([^"]*)",\s*(\d+)/.exec(l))) { line = path.basename(m[1].replace(/\\/g, '/')) + ' line ' + m[2]; continue; }
    if ((m = /^(\w+):/.exec(l))) {             // (A label: what its jumps brought, with what falls into it)
      const p = pending.get(m[1]);
      seen.add(m[1]);
      st = dead ? (p ? copy(p) : fresh()) : merge(st, p);
      dead = false;
      l = l.slice(m[0].length);
    }
    const ins = /^\s+([a-z]{3,4})\b\s*(.*?)\s*(;.*)?$/.exec(l);
    if (!ins || dead) continue;
    const [, op, arg] = ins;
    if (/^(b(cc|cs|eq|ne|mi|pl|vc|vs|ra)|j(cc|cs|eq|ne|mi|pl|vc|vs|ra))$/.test(op) || op === 'jmp' && /^L\w+$/.test(arg)) {
      if (!seen.has(arg)) pending.set(arg, merge(pending.get(arg), copy(st)));
      if (op === 'bra' || op === 'jra' || op === 'jmp') dead = true;
      continue;
    }
    if (op === 'jsr' || op === 'jmp') {
      if (/^_\w+$/.test(arg)) call(arg.slice(1), i);
      else if (!helper(arg, i)) { calls.push({ name: arg, at: i, line, unknown: true, helper: true }); st = fresh(); }
      if (op === 'jmp') dead = true;
      continue;
    }
    if (op === 'rts' || op === 'rti') { dead = true; continue; }
    if (op === 'lda' || op === 'ldx') {
      let v = none();
      if ((m = /^#[<>]\((.*)\)$/.exec(arg))) { const t = tagOf(m[1]); if (t) v = new Set([t]); }
      else if (!/^#|\(|,/.test(arg)) { const k = memKey(arg); if (k && mem.has(k)) v = mem.get(k); }
      if (op === 'lda') st.A = v; else st.X = v;
    } else if (op === 'ldy') st.Y = (m = /^#\$?([0-9A-Fa-f]+)$/.exec(arg)) ? parseInt(m[1], /\$/.test(arg) ? 16 : 10) : null;
    else if (op === 'sta' || op === 'stx' || op === 'stz' || op === 'sty') {
      if (/^\$0+$/.test(arg)) proc.writesBank = true;   // (The bank register, $00: hydra.h's hy_bank)
      const k = memKey(arg);
      if (k) mem.set(k, op === 'sta' ? st.A : op === 'stx' ? st.X : none());
    } else if (op === 'tax') st.X = st.A;
    else if (op === 'txa') st.A = st.X;
    else if (op === 'tya') st.A = none();
    else if (op === 'tay') st.Y = null;
    else if (op === 'iny' || op === 'dey') st.Y = st.Y === null ? null : (st.Y + (op === 'iny' ? 1 : -1)) & 255;
    else if (op === 'pha') st.hw.push(st.A);
    else if (op === 'phx') st.hw.push(st.X);
    else if (op === 'phy') st.hw.push(none());
    else if (op === 'pla') st.A = st.hw.pop() || none();
    else if (op === 'plx') st.X = st.hw.pop() || none();
    else if (op === 'ply') { st.hw.pop(); st.Y = null; }
  }
  return calls;
}

// A task checked: dir its sources, objdir the compiler's output, cfg its config's text.  OUT: { calls (with a window
// address given), hostile (the functions found hostile), unknown (calls not followed), faults }
function check(dir, objdir, cfg, include) {
  const cfiles = fs.readdirSync(dir).filter(f => f.endsWith('.c')).map(f => path.join(dir, f));
  const { decl, typedefs, files: read } = declarations(cfiles, include);
  const bank = layout(cfg);
  const sources = fs.readdirSync(dir).filter(f => f.endsWith('.c')).map(f => path.join(objdir, f.replace(/\.c$/, '.s'))).filter(f => fs.existsSync(f));
  const files = sources.map(f => readAsm(f, typedefs));
  const global = new Map(), fns = new Map();   // (fns: the exported functions; a file's static ones its own)
  for (const a of files) {
    a.fns = new Map();
    for (const [n, s] of a.defs) if (a.exported.has(n)) global.set(n, s);
    for (const p of a.procs) { p.asm = a; a.fns.set(p.name, p); if (a.exported.has(p.name)) fns.set(p.name, p); }
  }
  // A callee from a file: its own function, an exported one, or a stub's (NAME, its overlay's o_NAME or its part's
  // s_NAME)
  const fnOf = (n, a) => a.fns.get('_' + n) || fns.get('_' + n) || fns.get('_o_' + n) || fns.get('_s_' + n) || null;
  const protoOf = (n, a) => { const f = fnOf(n, a); return f && f.proto || decl.get(n) || null; };
  // The callee's bank as it runs: an overlay's function's (its own, or o_NAME through its stub NAME), or '' (the main
  // RAM's, the ROM's, a swapped part's: the caller's bank in the window)
  const homeOf = (n, a) => { const f = a.fns.get('_' + n) || fns.get('_' + n) || fns.get('_o_' + n); return f ? bank(f.seg) : ''; };
  const ctx = { global, bank, protoOf };
  const all = [];
  for (const a of files) for (const p of a.procs) {
    p.calls = follow(a, p, ctx);
    for (const c of p.calls) all.push(Object.assign(c, { fn: p, asm: a }));
  }
  // The hostile: name -> Map(argument -> why)
  const hostile = new Map(), mark = (n, i, why) => {
    if (!hostile.has(n)) hostile.set(n, new Map());
    if (hostile.get(n).has(i)) return false;
    hostile.get(n).set(i, why);
    return true;
  };
  for (const [n, list] of Object.entries(COPIES)) list.forEach(i => mark(n, i, 'the assembly\'s copy'));
  const keeps = new Map(), banked = new Map();   // (A C function's "winargs: keeps NAME", "winargs: banked LABEL"
  for (const f of read.filter(f => f.endsWith('.c'))) {   //   in its body: its sources')
    const t = fs.readFileSync(f, 'latin1');
    for (const [, fn, body] of t.matchAll(/^\w[^\n;]*?\b(\w+)\s*\([^;{]*\)\s*\r?\n\{([^]*?)\r?\n\}/gm)) {
      for (const [, ks] of body.matchAll(/winargs:\s*keeps\s+([\w ,]+)/g)) keeps.set(fn, ks.split(/[\s,]+/).filter(Boolean));
      for (const [, ks] of body.matchAll(/winargs:\s*banked\s+([\w ,]+)/g)) banked.set(fn, ks.split(/[\s,]+/).filter(Boolean));
    }
  }
  const names = f => {                          // (A C function's arguments' names, from its prototype's comment)
    const c = f && f.asm.lines.slice(Math.max(0, f.from - 6), f.from).reverse().find(l => /^;\s*.*\(.*\)\s*$/.test(l));
    return c ? /\(([^()]*)\)\s*$/.exec(c)[1].split(',').map(s => (/(\w+)\s*$/.exec(s) || [])[1] || '') : [];
  };
  for (const f of files.flatMap(a => a.procs)) {   // (A C function that maps a bank itself: its pointers)
    if (!f.proto || !f.writesBank && !f.calls.some(c => MAPPERS.has(c.name))) continue;
    const n = f.name.slice(1), k = keeps.get(n) || [], nm = names(f);
    f.proto.params.forEach((q, i) => { if (q.ptr && !k.includes('all') && !k.includes(nm[i])) mark(n, i, 'it maps a bank'); });
  }
  for (let more = true; more;) {               // (Its own argument given on to a hostile one: followed to a fixed point)
    more = false;
    for (const c of all) {
      if (!c.args) continue;
      const h = hostile.get(c.name) || (homeOf(c.name, c.asm) && homeOf(c.name, c.asm) !== bank(c.fn.seg) ? 'stub' : null);
      if (!h) continue;
      c.args.forEach((s, i) => {
        if (h !== 'stub' && !h.has(i)) return;
        for (const t of s) if (/^P /.test(t)) {
          const j = +t.slice(2), q = c.fn.proto && c.fn.proto.params[j];
          if (q && q.ptr && mark(c.fn.name.slice(1), j, 'given to ' + c.name + '\'s argument ' + i)) more = true;
        }
      });
    }
  }
  // The faults: an address in the window, not the callee's own bank's, given to a hostile argument
  const faults = [], given = [];
  for (const c of all) {
    if (!c.args) continue;
    const home = homeOf(c.name, c.asm), stub = home && home !== bank(c.fn.seg);
    c.args.forEach((s, i) => {
      for (const t of s) {
        if (!/^W /.test(t)) continue;
        const [, b, label, seg] = t.split(' ');
        const where = c.line + ' (' + c.fn.name.slice(1) + ')', from = bank(c.fn.seg), own = OWN[c.name] && OWN[c.name].test(b);
        const h = hostile.get(c.name), ok = (banked.get(c.fn.name.slice(1)) || []).includes(label.replace(/^_/, ''));
        const why = stub ? (b !== home ? 'its function runs with ' + home + ' in the window' : '') :
          h && h.has(i) && !own ? h.get(i) : from !== b && !own && !ok ? 'given by ' + (from || 'the main RAM\'s') + ' code (' + c.fn.seg + ')' : '';
        given.push({ where, callee: c.name, i, label, seg, b, from, fseg: c.fn.seg, bad: !!why, why: why || (h && h.get(i)) || '' });
        if (why) faults.push(where + ': ' + c.name + '\'s argument ' + (i + 1) + ', the address of ' + label + ' (' + seg + ', ' + b + '\'s): ' + why);
      }
    });
  }
  const unknown = all.filter(c => c.unknown);
  return { given, faults: [...new Set(faults)], hostile, unknown, calls: all.length };
}

module.exports = { check };

if (require.main === module) {
  const task = process.argv[2], v = process.argv.includes('-v'), { GAMES, OS } = require('../../where.js');
  const dir = path.join(GAMES, task), objdir = path.join(OS, 'obj', 'games', task);
  const cfgf = fs.existsSync(path.join(objdir, task + '.cfg')) ? path.join(objdir, task + '.cfg') : path.join(dir, task + '.cfg');
  const cc65 = path.resolve(path.dirname(require('../../../base/build.js').tool('ca65')), '..');
  const include = [path.join(OS, 'sdk', 'c', 'include'), path.join(GAMES, 'lib', 'c', 'include'), path.join(OS, '..', 'base', 'sdk', 'c', 'include'), path.join(cc65, 'include'), path.join(OS, 'obj', 'gen')];
  const t0 = Date.now(), r = check(dir, objdir, fs.readFileSync(cfgf, 'latin1'), include);
  console.log(task + ': ' + r.calls + ' calls followed, ' + r.unknown.length + ' not (' + [...new Set(r.unknown.map(c => c.name))].slice(0, 30).join(' ') + '), ' +
    r.hostile.size + ' hostile functions, ' + r.given.length + ' window addresses given, ' + r.faults.length + ' faults; ' + (Date.now() - t0) + ' ms');
  if (v) for (const g of r.given) console.log((g.bad ? 'FAULT ' : '      ') + g.where + ': ' + g.callee + '(' + (g.i + 1) + ') ' + g.label + ' ' + g.seg + ' ' + (g.why || ''));
  else r.faults.forEach(f => console.log('  ' + f));
}
