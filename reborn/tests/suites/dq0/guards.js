// ****************************************************************************
// guards.js - the emulator's guards' own test (sim/lib/guards.js: GAME-CRITIQUE.md's 6.1, E1): each guard made to fire
// in a game, by a poke that does no harm, and heard (the test's guards: the kinds it makes fire, noted not failed, each
// wanted).  (tests.js, the index: the suites in their order; ../../lib: the helpers they share)
'use strict';
const fs = require('fs');
const path = require('path');
const { dq0Typed, dq0Story, dq0Prose } = require('../../lib/dq0.js');
const TESTS = path.join(__dirname, '..', '..');   // (The tests' folder)

// dq0guards: at seed 3, the turns pace, a few commands; as the world runs (its task by its name, its facts the
// guards' own: guards.facts) each guard made to fire once, the game going on unharmed:
//   fetch  an RTS run from the hub's header's bank (a $60 put in its last byte, past struct hub: the bank's room no
//          one uses; its byte put back after), its return the instruction it was put before: as a return into the
//          window with the hub in it would (79083a98's crash)
//   store  one of the world's stores that name the hub's header run with a bank of the world's own that it never
//          used in the window; the byte it wrote put where it belonged after (79083a98's HUB->ireq.to)
//   load   one of the world's loads that name the hub's header (an LDA, LDX or LDY) run the same way, its register
//          and flags made the hub's byte's after (7a65b8eb's HUB->seed); and a read-modify-write that names it (an
//          INC or a DEC of the main code's: turn's ++HUB->den_go, advance's ++HUB->tick) run the same way, a load and a
//          store both, the hub's byte stepped after
//   swap   the swap stack's depth put at its SWDEPTH before sw_call's inc swsp, put right after it
//   stack  a write of the C library's to cc65's sp's high byte (sta, stx, sty, inc, dec sp+1: its first, crt0's as
//          the world starts) made to write the page under its floor (the register or the byte put so before it), what
//          it should have written put right after
// And the world's code in the paged ROM (games/dq0/OPEN.md's A1: its bank at $A000, dq0wrom), if it has some: a store
// and a load of its code there that name the hub's header run the same way (romstore, romload), and a JSR from its
// main RAM into it made to land with another bank at $A000 (the library's, as a routine it called back would: the
// fetch guard's, romjump), its own bank put back before the instruction there runs
// Each in the JS CPU (cpu.step's), the guards' JS ways; the WebAssembly core's are every other test's
function dq0GuardsTest() {
  const lines = ['bind -a /sd/0/games /bin', 'hmchar -q -s 5 -u feudal -c hunter -o /ram/c.hm', 'dq0 -p t -s 3 -c /ram/c.hm -T',
    'look', 'turn left', 'inventory', 'step forward', 'look', 'quit', 'echo $status'];
  return {
    name: 'dq0guards', near: ['dq0'], guards: ['fetch', 'store', 'load', 'swap', 'stack'],
    scene: false,                                     // (Typed from its start: its stack poke is the world's start's)
    what: 'The emulator\'s guards (sim/lib/guards.js, GAME-CRITIQUE.md\'s 6.1): in a game at seed 3, the world\'s task made, by pokes that do no harm, to fetch an RTS from the hub\'s header\'s bank, to run a store, a load and a read-modify-write that name the hub\'s header with a bank of its own in the window, to take its swap stack past its depth and its C stack below its floor: each guard\'s hit heard (noted, not failed; the read-modify-write a load and a store both), and the game going on to its quit',
    init: 't_rc', cycles: 1500e6,
    machine: { input: dq0Typed(lines) },
    expect: ['% echo $status'],
    start(m) {
      const guards = require('../../../sim/lib/guards.js'), f = guards.facts('dq0w'), R = this.R = {};
      const lbl = fs.readFileSync(path.join(TESTS, '..', 'obj', 'games', 'dq0w', 'dq0w.lbl'), 'latin1');
      const swCall = parseInt(/^al ([0-9A-F]+) \.sw_call$/m.exec(lbl)[1], 16);
      const stores = new Set(f.stores.main), PLAIN = { 0x8D: 0, 0x8E: 0, 0x8C: 0, 0x9C: 0, 0x9D: 'X', 0x9E: 'X', 0x99: 'Y' };
      const loads = new Set(f.loads.main.map(e => e[0])), LOADS = { 0xAD: 'A', 0xAE: 'X', 0xAC: 'Y' }, RMW = { 0xEE: 1, 0xCE: -1 };
      const cpu = m.cpu, step = cpu.step.bind(cpu), H = require('../../../games/dq0/hubgen.js').load().C;
      const nameOf = T => { let s = ''; for (let i = 0; i < 16 && m.taskRam[T][0x230 + i]; i++) s += String.fromCharCode(m.taskRam[T][0x230 + i]); return s; };
      let world = -1, incAt = -1;
      const SP_OPS = { 0x85: 'A', 0x86: 'X', 0x84: 'Y', 0xC6: -1, 0xE6: 1 };   // (Writes to sp + 1: the register, or a step)
      const header = () => {                                  // (The window's bank the hub's header: its shared bank's)
        const b = m.taskRam[world][0];
        if (b < 0xF0) return null;
        const k = m.U * 16 + (b & 15), bank = m.sharedBanks()[k];
        return bank && bank[0] === (H.HUB_MAGIC & 255) && bank[1] === H.HUB_MAGIC >> 8 ? { k, bank } : null;
      };
      let rts = null, back = null;
      const rom = this.rom = !!f.romb && f.stores.main.some(p => p >= 0xA000) && f.loads.main.some(e => e[0] >= 0xA000);
      cpu.step = v => {
        if (world < 0) {                                      // (The world's task, once the game's begun)
          if (!(m.dq0 && m.dq0.games.length)) return step(v);
          for (let T = 0; T < 16; T++) if (nameOf(T) === 'dq0w') world = T;
          if (world < 0) return step(v);
        }
        if (m.T !== world) return step(v);
        const r = m.taskRam[world], pc = cpu.PC;
        if (back) { r[1] = back; back = null; return step(v); }   // (romjump: its own bank back, the guard's look had)
        const own = rom && pc >= 0xA000 && pc < 0xE000 && r[1] && r[1] === r[f.romb];   // (Its code in the ROM, its bank
        const rd = a => a < 0x8000 ? r[a] : m.rd(a), st = own ? 'romstore' : 'store', ld = own ? 'romload' : 'load';   //   there)
        if (rom && !R.romjump && pc < 0x8000 && r[pc] === 0x20 && r[pc + 2] >= 0xA0 && r[pc + 2] < 0xE0 && r[1] && r[1] === r[f.romb]) {
          const out = step(v);                                // (romjump: a JSR into its code in the ROM, landing with
          back = r[1];                                        //   another bank there)
          r[1] = back - 1;
          R.romjump = { pc, to: cpu.PC, bank: back - 1 };
          return out;
        }
        if (pc === swCall && incAt < 0) {                     // (Its code's places, its code there: its first part call)
          for (let a = swCall; a < swCall + 64 && incAt < 0; a++) if (r[a] === 0xE6 && r[a + 1] === f.swsp) incAt = a;   // (inc swsp)
        }
        if (rts && pc === rts.from) { rts.bank[0x1FFF] = rts.was; rts = null; }   // (Back from the RTS: its byte put back)
        if (!R.fetch && incAt >= 0 && pc < f.swap[0] && header()) {   // (fetch: an RTS put in the hub's header's bank)
          const { bank } = header();
          rts = { from: pc, bank, was: bank[0x1FFF] };
          bank[0x1FFF] = 0x60;
          const ret = (pc - 1) & 0xFFFF;
          r[0x100 + cpu.S] = ret >> 8; cpu.S = (cpu.S - 1) & 0xFF; r[0x100 + cpu.S] = ret & 0xFF; cpu.S = (cpu.S - 1) & 0xFF;
          cpu.PC = 0x9FFF;
          R.fetch = { from: pc, to: cpu.PC };
          return;                                             // (Not stepped: the next is the fetch, the guards' look first)
        }
        if (!R[st] && stores.has(pc) && (pc < 0x8000 || own) && PLAIN[rd(pc)] !== undefined && header()) {   // (store: a bank of its own)
          let free = -1;
          for (let b = 0x2F; b > 0 && free < 0; b--) if (!m.taskBankMem(world, b)) free = b;
          if (free > 0) {
            const { bank } = header(), was = r[0], op = rd(pc), a = (rd(pc + 1) | rd(pc + 2) << 8) + (PLAIN[op] === 'X' ? cpu.X : PLAIN[op] === 'Y' ? cpu.Y : 0);
            r[0] = free;
            const out = step(v);
            r[0] = was;
            const v1 = m.taskBankMem(world, free)[a - 0x8000];
            bank[a - 0x8000] = v1;                            // (The byte where it belonged)
            R[st] = { pc, a, v: v1, bank: free };
            return out;
          }
        }
        if (!R[ld] && loads.has(pc) && (pc < 0x8000 || own) && LOADS[rd(pc)] && header()) {   // (load: a bank of its own, the register
          let free = -1;                                               //   and flags the hub's byte's after)
          for (let b = 0x2F; b > 0 && free < 0; b--) if (!m.taskBankMem(world, b)) free = b;
          if (free > 0) {
            const { bank } = header(), was = r[0], reg = LOADS[rd(pc)], a = rd(pc + 1) | rd(pc + 2) << 8;
            r[0] = free;
            const out = step(v);
            r[0] = was;
            R[ld] = { pc, a, read: cpu[reg], v: bank[a - 0x8000], bank: free };
            cpu[reg] = bank[a - 0x8000];
            cpu.P = (cpu.P & ~0x82) | (cpu[reg] & 0x80) | (cpu[reg] ? 0 : 2);
            return out;
          }
        }
        if (!R.rmw && pc < 0x8000 && loads.has(pc) && stores.has(pc) && RMW[r[pc]] && header()) {   // (read-modify-write: the same,
          let free = -1;                                                             //   the hub's byte stepped after)
          for (let b = 0x2F; b > 0 && free < 0; b--) if (!m.taskBankMem(world, b)) free = b;
          if (free > 0) {
            const { bank } = header(), was = r[0], a = r[pc + 1] | r[pc + 2] << 8, want = (bank[a - 0x8000] + RMW[r[pc]]) & 0xFF;
            r[0] = free;
            const out = step(v);
            r[0] = was;
            bank[a - 0x8000] = want;
            cpu.P = (cpu.P & ~0x82) | (want & 0x80) | (want ? 0 : 2);
            R.rmw = { pc, a, v: want, bank: free };
            return out;
          }
        }
        if (!R.swap && pc === incAt) {                        // (swap: its depth at SWDEPTH as inc swsp runs)
          const was = r[f.swsp];
          r[f.swsp] = f.swdepth;
          const out = step(v);
          r[f.swsp] = (was + 1) & 0xFF;
          R.swap = { was };
          return out;
        }
        if (!R.stack && pc < f.swap[0] && SP_OPS[r[pc]] !== undefined && r[pc + 1] === f.sp + 1) {   // (stack: sp's high byte
          const how = SP_OPS[r[pc]], lo = (f.floor >> 8) - 1, was = r[f.sp + 1];   //   written under its floor's page: its first, crt0's)
          let want, out;
          if (typeof how === 'number') {                      // (inc, dec: the byte put so the step lands under the floor)
            want = (was + how) & 0xFF;
            r[f.sp + 1] = (lo - how) & 0xFF;
            out = step(v);
            cpu.P = (cpu.P & ~0x82) | (want & 0x80) | (want ? 0 : 2);   // (Its flags the true result's)
          } else {                                            // (sta, stx, sty: the register so, put back after)
            const reg = cpu[how];
            want = reg;
            cpu[how] = lo;
            out = step(v);
            cpu[how] = reg;
          }
          r[f.sp + 1] = want;
          R.stack = { pc, how, was, want };
          return out;
        }
        return step(v);
      };
    },
    check(m, out) {
      const f = [], R = this.R, s = dq0Prose(out);
      for (const k of ['fetch', 'store', 'load', 'rmw', 'swap', 'stack', ...(this.rom ? ['romstore', 'romload', 'romjump'] : [])]) if (!R[k]) f.push('the ' + k + ' poke never made');
      const hits = m.guard ? m.guard.hits() : null, at = p => '$' + p.toString(16).toUpperCase().padStart(4, '0') + ')';   // (sim/test.js's
      if (hits && R.load && !hits.some(e => e.kind === 'load' && e.text.includes(at(R.load.pc)))) f.push('the load poke not heard');
      for (const k of ['romstore', 'romload']) if (hits && R[k] && !hits.some(e => e.kind === k.slice(3) && e.text.includes(at(R[k].pc)))) f.push('the ' + k + ' poke not heard');
      if (hits && R.romjump && !hits.some(e => e.kind === 'fetch' && e.text.includes('to $' + R.romjump.to.toString(16).toUpperCase().padStart(4, '0') + ' in the paged ROM'))) f.push('the romjump poke not heard');   //   guard;
      if (hits && R.rmw) for (const k of ['load', 'store']) if (!hits.some(e => e.kind === k && e.text.includes(at(R.rmw.pc)))) f.push('the read-modify-write not heard as a ' + k);   //   GUARDS=0 none)
      if (!/> quit[^%]*% echo \$status/.test(s) || /rc: (look|quit|turn|step): not found/.test(s)) f.push('the game ended before its quit');
      if (!/You carry/.test(s)) f.push('no inventory: the game not unharmed');
      this.notes = ['the pokes: ' + JSON.stringify(R)];
      return f;
    },
    sdcard: true
  };
}

// dq0romstale, dq0romstaleui: a task's code in the paged ROM another build's (mod's HX_VERSION, its bytes' stamp,
// made another: a board's game ROM chip, U36, not programmed again after a build, games/dq0/OPEN.md's A1): the task
// says so as it starts (said: dq0w.c's ROM_STALE, main.c's ovl_in; dq0lib.inc's ovl_load 2) and runs none of that code
// (a jump into it the fetch guard's); status: the words of the shell's $status as the task's game ends (the UI's: it
// exits).  dq0romnone (mod null): no game ROM chip at all, U36 empty (a board built before a1b, 2026-12-09), its banks
// all $FF as the board reads them: the same said, none of its code run, dq0lib's either
function dq0RomStaleTest(mod, said, what, status) {
  const A = a => (a - 0xA000) ^ 0x2000, bank = b => ((b & 0xF3) | ((b & 0x04) << 1) | ((b & 0x08) >> 1)) * 0x4000;   // (The
  return {                                                                                  //   image's: base's run.js)
    near: ['dq0'], scene: false, what,
    init: 't_rc', cycles: 600e6,
    machine: { input: dq0Typed(['bind -a /sd/0/games /bin', 'hmchar -q -s 5 -u feudal -c hunter -o /ram/c.hm', 'dq0 -p t -s 3 -c /ram/c.hm -T', ...(status ? [] : ['quit']), 'echo $status']) },
    rom(img) {                                        // (Its stamp's low byte made another, in the module directory's bank)
      const { GAME_CHIP, CHIP } = require('../../../tools/romimg.js');
      if (!mod) {                                     // (U36 empty: its 512K all $FF)
        if (img.length >= (GAME_CHIP + 1) * CHIP) { img.fill(0xFF, GAME_CHIP * CHIP, (GAME_CHIP + 1) * CHIP); this.stamped = true; }
        return img;
      }
      const at = a => img[bank(0) + A(a)];
      for (let e = 0; e < at(0xA205); e++) {
        const b = 0xA208 + e * 16;
        let name = '';
        for (let i = 0; i < 12 && at(b + 4 + i); i++) name += String.fromCharCode(at(b + 4 + i));
        if (name === mod) { img[bank(at(b)) + A(0xA000 + 34)] ^= 0x5A; this.stamped = true; }
      }
      return img;
    },
    expect: status ? [said, '% echo $status\n' + status] : [said],
    check() {
      return this.stamped ? [] : [mod ? 'no ' + mod + ' in the paged ROM: its stamp not made another' : 'no game ROM chip (U36) in the image to empty'];
    },
    sdcard: true
  };
}

module.exports = {
  tests: [
    { name: 'dq0guards', ...dq0GuardsTest() },
    { name: 'dq0romstale', ...dq0RomStaleTest('dq0wrom', "dq0w: the game ROM chip (U36) doesn't match this game: program it again",
      "Dingus Quest Zero's world's code in the paged ROM another build's (games/dq0/OPEN.md's A1, 2026-12-08: dq0wrom's stamp, HX_VERSION, its bytes' hash, not the world's own, as a board's game ROM chip, U36, not programmed again after a build changed the world's code, a1b's): the world started says so (\"the game ROM chip (U36) doesn't match this game: program it again\") and runs none of it (the fetch guard's ROM jump)") },
    { name: 'dq0romstaleui', ...dq0RomStaleTest('dq0rom', "dq0: the game ROM chip (U36) doesn't match this game: program it again",
      "Dingus Quest Zero's UI's code in the paged ROM another build's (games/dq0/OPEN.md's A1's stage 2, 2026-12-08: dq0rom's stamp, HX_VERSION, not the UI's own, a1b's U36): the game says so as it starts (\"dq0: the game ROM chip (U36) doesn't match this game: program it again\"), before any other task's started, and runs none of it (the fetch guard's ROM jump); the shell's $status \"dq0: U36 chip doesn't match\" (the kernel keeps 31 characters of it)", "dq0: U36 chip doesn't match") },
    { name: 'dq0romnone', ...dq0RomStaleTest(null, "dq0: the game ROM chip (U36) doesn't match this game: program it again",
      "Dingus Quest Zero with no game ROM chip (U36 empty, a board built before a1b, 2026-12-09: its banks all $FF, the module directory in U31 still naming dq0lib, dq0wrom and dq0rom there): the game says so as it starts, the stamp it reads $FFFF (build.js's romStamp never makes it), and runs none of U36's code, dq0lib's either (the fetch guard's ROM jump); the shell's $status \"dq0: U36 chip doesn't match\"", "dq0: U36 chip doesn't match") },
  ]
};
