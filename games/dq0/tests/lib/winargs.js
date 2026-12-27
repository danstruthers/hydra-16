// ****************************************************************************
// winargs.js (sim/lib) - Dingus Quest Zero's window copies checked as a test runs (games/dq0/OPEN.md's W16,
// 2026-12-16).  A copy that puts another bank in the window ($8000-$9FFF) as it copies, given an address of its
// caller's own there too (an overlay's static, its string: its bank's), reaches the other bank's byte, not the
// caller's (way.c's cmd_hold, resolve.c's dig with no tool named, 994c7a99's o_rest_keeps: each a hub_mem with bank
// 0's byte copied).  The build's check (tools/winargs.js) reads the calls in the compiler's output; this one sees each
// copy as it's made, a pointer worked out as the game runs (a table's entry, a pointer handed on) as well.  One end of
// such a copy is the mapped bank's, in the window; the other its caller's, never there (bank.s's rule: "a function
// here that changes the window never reads or writes the caller's memory in it").  Both in the window is a fault.
//
// In every dq0 test, the UI's hub_mem (games/dq0/bank.s: the hub's bank in, its memcpy): each byte its memcpy writes
// into the hub's banks (machine.js's opt.sharedWrite, the hook the hub writers' check has: a write to a shared bank,
// before it's made), the write's instruction memcpy's and memcpy called from hub_mem (the return atop the stack), its
// source (memcpy's ptr1) in the window too.  A copy into the hub from an overlay's own byte writes the hub; one from
// the hub into an overlay's own byte writes the hub's bank where the overlay's byte would be: both are seen, at no cost
// to measure (dq0lookfar, 2026-12-16).  The UI's is the only copy of the class with an overlay's code its caller
// in the window (its overlays').
// With WINARGS=all, each copy at its first instruction too (machine.js's opt.pcWatches, the runner's BOOT_DONE and
// these three: at most four keep the WebAssembly core; some 13% more time, dq0lookfar's), in its own task (its name,
// the kernel's task record): the UI's hub_mem (to and from on the C stack, the bank under them; n in .A and .X), the
// maker's and the referee's copy (games/dq0m/bank.s, games/dq0harn/bank.s: bread's and bwrite's, ptr1 from, ptr2 to,
// ptr3 n; bwrite's swapped as it's called), their own banks the tasks' own, not shared: a survey's.
// A fault fails the test: "winargs: TASK's FUNCTION to $XXXX from $YYYY, ..., both in the window (bank B), called from
// WHERE", each caller's first.  WINARGS=0: no check.
//
// createCheck(name): null for a test not Dingus Quest Zero's, else { boot (sharedWrite; pcWatches and log with
// WINARGS=all), attach(m), judge(m) -> { failures, notes }, state(), restore(s), hits() }
// ****************************************************************************
'use strict';
const fs = require('fs');
const path = require('path');
const guards = require('../../../../hydra-os/sim/lib/guards.js');

const ROOT = require('../../../where.js').OS;                // (hydra-os/)
const REF = 'dq0' + (process.env.RULES || 'harn');            // (The referee's program, the ruleset's: hubown.js's)
const hx = (v, n = 4) => '$' + v.toString(16).toUpperCase().padStart(n, '0');
const inWin = a => a >= 0x8000 && a < 0xA000;
const word = (r, a) => r[a] | r[a + 1] << 8;
const pulled = (r, S, i) => word(r, 0x100 + ((S + i) & 0xFF));   // (The word i bytes up the stack: a return's)

// A program's labels (its .lbl: name -> address, the first of a name; all, by address)
const lbls = new Map();
function labels(name) {
  if (lbls.has(name)) return lbls.get(name);
  const f = path.join(ROOT, 'obj', 'games', name, name + '.lbl'), by = {}, all = [];
  if (fs.existsSync(f)) for (const [, a, n] of fs.readFileSync(f, 'latin1').matchAll(/^al ([0-9A-F]+) \.(\S+)$/gm)) {
    const v = parseInt(a, 16);
    if (by[n] === undefined) by[n] = v;
    all.push([v, n]);
  }
  const r = fs.existsSync(f) ? { by, all } : null;
  lbls.set(name, r);
  return r;
}

// WINARGS=all's copies: { task, fn, pc, read(r, A, X) -> { to, from, n }, caller(r, S) -> the call's address, via }
function watched() {
  const out = [], ui = labels('dq0');
  if (ui && ui.by._hub_mem !== undefined) out.push({ task: 'dq0', fn: 'hub_mem', pc: ui.by._hub_mem,
    read: (r, A, X) => ({ to: word(r, word(r, ui.by.c_sp) + 2), from: word(r, word(r, ui.by.c_sp)), n: A | X << 8 }),
    caller: (r, S) => pulled(r, S, 1) - 2 });
  for (const t of ['dq0m', REF]) {                            // (bank.s's copy: the label after bwrite's, its own module's)
    const L = labels(t);
    if (!L || L.by._bwrite === undefined) continue;
    const c = L.all.find(([v, n]) => n === 'copy' && v > L.by._bwrite && v < L.by._bwrite + 0x80);
    if (!c) continue;
    out.push({ task: t, fn: 'copy', pc: c[0],
      read: r => ({ from: word(r, L.by.ptr1), to: word(r, L.by.ptr2), n: word(r, L.by.ptr3) }),
      caller: (r, S) => pulled(r, S, 3) - 2,                  // (bread's or bwrite's caller: copy's return is into it)
      via: (r, S) => pulled(r, S, 1) < L.by._bwrite ? 'bread' : 'bwrite' });
  }
  return out;
}

function createCheck(name) {
  if (process.env.WINARGS === '0' || !/^dq0/.test(name)) return null;
  const ui = labels('dq0');
  if (!ui || ui.by._hub_mem === undefined || ui.by._memcpy === undefined) return null;
  const W = process.env.WINARGS === 'all' ? watched() : [], k = guards.kernel(), hits = [], seen = new Set();
  const next = a => Math.min(...ui.all.map(e => e[0]).filter(v => v > a));   // (A function's end: the next label; memcpy's
                                                              //   its parameters' helper, its loop memcpy_upwards)
  const mc = [ui.by._memcpy, ui.by.memcpy_getparams || next(ui.by._memcpy)], hm = [ui.by._hub_mem, next(ui.by._hub_mem)];
  let m = null, writes = 0, count = 0, calls = 0;
  const nameOf = T => { const r = m.taskRam[T]; let s = ''; for (let i = 0; i < 16 && r[k.TA_NAME + i]; i++) s += String.fromCharCode(r[k.TA_NAME + i]); return s; };
  const where = (task, pc) => pc >= 0x8000 ? hx(pc) + ' (in the window)' : guards.where(guards.facts(task), pc, null);
  const hit = h => {
    const key = h.task + ' ' + h.at;
    if (seen.has(key)) return;
    seen.add(key);
    hits.push(Object.assign(h, { where: where(h.task, h.at), cyc: m.cpu.cyc }));
  };
  // The UI's hub_mem's memcpy writing the hub's banks: its instruction memcpy's, its return into hub_mem (hub_mem's
  // stack under it: the window it keeps, two bytes, then its caller's return)
  const sharedWrite = (key, o, v, T, pc) => {
    if (pc < mc[0] || pc >= mc[1] || !m || nameOf(T) !== 'dq0') return;
    const r = m.taskRam[T], S = m.cpu.S, ret = pulled(r, S, 1) + 1;
    if (ret < hm[0] || ret >= hm[1]) return;
    writes++;
    const from = word(r, ui.by.ptr1), to = word(r, ui.by.ptr2);
    if (inWin(from)) hit({ task: 'dq0', fn: 'hub_mem', to, from, n: 0, bank: r[0], at: pulled(r, S, 5) - 2 });
  };
  const log = s => {                                          // ("pc: W:PPPP T=t A=aa X=xx Y=yy S=ss ...": machine.js's)
    const x = /^pc: [0-9A-F]+:\$?([0-9A-F]{4}) T=\$?([0-9A-F]+) A=\$?([0-9A-F]+) X=\$?([0-9A-F]+) Y=\$?[0-9A-F]+ S=\$?([0-9A-F]+)/.exec(s);
    if (!x || !m) return;
    const pc = parseInt(x[1], 16), T = parseInt(x[2], 16);
    calls++;
    for (const c of W) {
      if (c.pc !== pc || nameOf(T) !== c.task) continue;
      const r = m.taskRam[T], S = parseInt(x[5], 16), a = c.read(r, parseInt(x[3], 16), parseInt(x[4], 16));
      count++;
      if (a.n && inWin(a.to) && inWin(a.from)) hit({ task: c.task, fn: c.via ? c.via(r, S) : c.fn, to: a.to, from: a.from, n: a.n, bank: r[0], at: c.caller(r, S) });
    }
  };
  const line = h => 'winargs: ' + h.task + '\'s ' + h.fn + ' to ' + hx(h.to) + ' from ' + hx(h.from) + (h.n ? ', ' + h.n + ' byte(s)' : '') +
    ', both in the window (bank ' + hx(h.bank, 2) + '), called from ' + h.where + ' at cycle ' + h.cyc;
  return {
    boot: Object.assign({ sharedWrite }, W.length ? { pcWatches: W.map(c => ({ pc: c.pc, page: -1 })), log } : {}),
    attach: mm => { m = mm; },
    judge: () => ({ failures: hits.map(line), notes: ['window copies: ' + writes + ' of hub_mem\'s bytes into the hub checked' +
      (W.length ? ', ' + count + ' copies (' + W.map(c => c.task + '\'s ' + c.fn).join(', ') + '; ' + calls + ' watches met)' : '') + ', ' + hits.length + ' fault(s)'] }),
    state: () => ({ hits: hits.map(h => Object.assign({}, h)), seen: [...seen], writes, count, calls }),
    restore: s => { hits.length = 0; hits.push(...s.hits); seen.clear(); s.seen.forEach(x => seen.add(x)); ({ writes, count, calls } = s); },
    hits: () => hits,
  };
}

module.exports = { createCheck, watched };
