// machine.js - the Hydra-16 itself, for hydrasim.js or anything else (no Node.js: it runs in a browser too):
//   * the W65C02S (cpu65c02.js);
//   * T (task) register: each task has its own $0000-$7FFF (ZP, stack, task RAM) and $00/$01 bank registers;
//   * RAM bank window $8000-$9FFF: banks $00-$EF per task (only the installed modules; others float), banks
//     $F0-$FF shared, 16 macro-pages selected by U;
//   * paged ROM $A000-$DFFF (16K banks by $01), with the A13 half-swap of the board, and the V1 board's swap of the
//     bank number's bits 2 and 3, and 6 and 7;
//   * BIOS ROM $E000-$FFFF (8K pages by W); I/O at $FF00-$FFEF; T/U/V/W at $FFF0-$FFF3;
//   * or a 2.0A board's (opt.board '2.0A'; by default, or HYDRA_BOARD's; '1.8D'): BIOS ROM pages of 4K, the one W0-W6 pick
//     at $E000 and page 0 fixed at $F000; the switch register at $FFF4 (opt.switches); two speeds (cpu65c02.js): the
//     memory, the VIA and slot 0 (with J5 fitted: opt.j5 false for not) at 7.16 MHz, the other ports' accesses, and
//     everything while W7 is set, at 3.58; the ACIA's own 1.8432 MHz crystal; and an MCP7940N on the I2C bus at $6F
//     (mcp7940n.js: opt.rtc its time; a 1.8D board has one only if opt.rtc is given, wired to its
//     bus).  A 2.0A's cycle is the VIA's: opt.clock is 7.15909, whatever W7 says;
//   * IRQ vector RAM ($FFFE/F): written at index V[0..3]; read at index IRQ_NUMBER(n) = n ^ 7 of the lowest active
//     IRQ line, or V[0..3] when no line is active (and for BRK);
//   * the devices: the ACIA (port 1, acia.js), the VIA (port 0, via.js) with SD cards on its SPI port (sd.js) and
//     an I2C bus on port A (i2c.js: opt.i2c, its devices), the YM2151 (port 4, ym2151.js), a
//     Vera X card in slot 0 (vera.js: opt.vera, true or its options; ports 2 and 3, IRQ line 2), and
//     its input controller, the X16's SMC on the I2C bus at $42 (smc.js: opt.smc, true or its options; keys typed at
//     it from the input's \u0102 to its \u0103, acia.js).
// RAM and the pseudo-registers power up random, like the hardware (seeded: opt.seed >= 0, the same each time).
//
// createMachine(opt): opt.osrom, opt.pagedrom (the images, Uint8Arrays) and the options hydrasim.js documents
// (modules, sharedU, model, ramFault, u7Fault, u7Clock (U7 a DS1747: its clock at the top of task F's RAM), aciaLine, stuckIrq, acia, paste, input, sd: block devices, rtc,
// clock, trace, watches, pcWatches, marks, profile, profileTo, profileStep(task, page, pc, cycles, at): each instruction in the profile's window, ymLog, fmStraight (a board with the YM2151's left and right straight,
// not V1.8D's crossed: ym2151.js), vera), and opt.log(text) for the watches and marks.  opt.sound: the chips' sound made (audio.js: m.audio, its listeners given what each run made).  opt.pcHost: what the serial port sends goes through its push(byte, cycle), which gives back the bytes that
// are the console's (the rest are /pc's and 9P's frames: pchost.js, run.js --pc-dir and --9p), and its send(bytes) is what the PC
// sends; its tick(cycle), if it has one, is called after each run.  opt.pcHist: count the instructions run at each page:PC (pcHist).  run(limit) runs to a cycle; the rest is
// its state, for a report.  For a debugger: opt.breaks ({ pc, page, bank, banks }: -1 for any; bank, the first of
// banks of the task's paged ROM bank): run stops before the instruction at one, m.breakHit says which, and m.skipBreak = true goes past it the next
// time; opt.readWatches ({ addr, task }), as opt.watches are for writes; opt.sharedWrite(id, offset, value, task,
// pc, page): called with each write to a shared bank before it's made (its ID, U * 16 + the bank's low four bits, as
// sharedBanks keys it; the offset in it, the byte; the task, T, writing it; the instruction's PC and BIOS page: the
// test runner's hub writers' check, games/dq0/tests/lib/hubown.js); opt.calls (a Map: a jump table slot's
// address -> its call's name), opt.errNames (code -> name) and opt.callFilter (a Set of names and "tN", or none):
// each call a program makes logged, with its registers, and what it gives back as it returns.  opt.guard: the
// guards (hydra-os/sim/lib/guards.js: a system's, which knows its programs), { flags (1 fetch, 2 store, 4 watch, 8
// load; all four if none), sync(m) (as each run starts: its tables made right for the tasks there), hit(m, kind, a, v)
// }, the tables in m.guards ({ code, store, load, watch, hubKey }, the WebAssembly core's or the JS's): kind 0, an
// instruction fetched at a in the bank window ($8000-$9FFF) whose page the code table doesn't mark for the task's slot
// v (its bank $00-$EF, 256 + U * 16 + a shared bank's low four bits, or 512: none there), before it runs; 1, a write of
// v at a in the window by an instruction the stores' table marks for the task (by its PC, below $8000), the window's
// bank not the shared bank m.guards.hubKey names; 3, a read of v at a in the window by an instruction the loads' table
// marks (the same: a read-modify-write's read is one, its write a 1); 2, a write of v to one of the task's four watched
// bytes (watch: 4 bytes each, the address, a kind, 1 a most or 2 a least, and the limit; 3 any: the stores' and the
// loads' tables follow it) past its limit, by the task's own code (its PC below $8000), the watches on with 2, 4 or 8.
// hit may set m.cpu.halted (the run stops there; a fetch's instruction not run).  The loop that runs each instruction allocates nothing, so the emulator runs as fast as the
// host can (with the WebAssembly core, core.js: some 90 MHz of the Hydra's cycles in a dq0 test on a 2019 desktop, 190 MHz
// on plain code; the JS's alone about half that): keep it that way.
'use strict';
const { createCpu, FLAGS } = require('./cpu65c02.js');
const { createAcia } = require('./acia.js');
const { createVia } = require('./via.js');
const { createI2c } = require('./i2c.js');
const { createSmc } = require('./smc.js');
const { createSpi } = require('./sd.js');
const { createYm } = require('./ym2151.js');
const { createMcp7940n } = require('./mcp7940n.js');
const { createVera } = require('./vera.js');
const { createAudio } = require('./audio.js');
const { createCore, available: coreAvailable, G_SLOTS } = require('./core.js');

const hx = (v, n = 2) => v.toString(16).toUpperCase().padStart(n, '0');
const LINES = 16;                                             // The IRQ lines (0 the highest priority)
// The paged ROM bank $01 selects, as the V1 board wires it: bits 2 and 3 trade places before they reach the chips
// (so the image holds bank b at bank swap(b)'s place: base/tools/romimg.js).  Bits 5 to 7 reach the chip select
// straight (measured on the board, 2026-10-13: bank $40 reads the third chip, U34); the model swapped 6 and 7 too
// until then, and the first ROM to use a third chip read an empty socket.
const romBank = b => (b & 0xF3) | ((b & 0x04) << 1) | ((b & 0x08) >> 1);
// The RAM modules installed (16 banks, 128K, each), when opt.modules doesn't say: the board's three (48 banks, 384K a
// task), or HYDRA_MODULES=N's in Node (so a whole test suite can run with 1, 2 or 3; a test's own machine.modules
// still wins).  run.js's --modules, the test runners, the browser's worker and danlang's emulator all
// default to this
const DEFAULT_MODULES = 3;
function defaultModules() {
  const env = typeof process === 'object' && process.env && process.env.HYDRA_MODULES;
  return env && /^\d+$/.test(env.trim()) ? +env : DEFAULT_MODULES;
}

// The boards there are, each one's clock (MHz: its cycles'), and the one opt.board doesn't say: HYDRA_BOARD's in Node
const BOARDS = { '1.8D': 3.579545, '2.0A': 7.15909 };
function defaultBoard() { return (typeof process === 'object' && process.env && process.env.HYDRA_BOARD) || '2.0A'; }

function createMachine(opt) {
  const log = opt.log || (() => {});
  const osrom = opt.osrom, pagedrom = opt.pagedrom;
  const board = opt.board || defaultBoard();
  if (!BOARDS[board]) throw new Error('no board ' + board + ': ' + Object.keys(BOARDS).join(' or '));
  const v20 = board === '2.0A', clock = opt.clock || BOARDS[board], j5 = opt.j5 !== false, switches = (opt.switches || 0) & 0xFF;
  const osPages = osrom.length / 0x1000;                      // (2.0A's U6: a 128K, 256K or 512K chip)
  if (v20 && ![32, 64, 128].includes(osPages)) throw new Error('a 2.0A board\'s BIOS ROM is 128K, 256K or 512K, not ' + osrom.length + ' bytes');
  const modules = opt.modules === undefined ? defaultModules() : opt.modules;
  let seed = opt.seed === undefined ? -1 : opt.seed;          // A repeatable power-up (mulberry32)
  const random = seed < 0 ? Math.random : () => { seed = (seed + 0x6D2B79F5) | 0; let t = Math.imul(seed ^ (seed >>> 15), 1 | seed);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t; return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
  const rnd = n => (random() * n) | 0;

  // ---- The WebAssembly core (core.js: the CPU and the memory map, run by runWasm), unless something's on that only
  // the JS has (a model's what-if, a RAM fault, read watches, a BIOS image short of 128K), or opt.core is 'js' (or
  // HYDRA_CORE=js): then the JS's alone (cpu65c02.js and rd, wr).  With it, the memory is in its memory (task RAM,
  // the banks, the vector RAM, the trace's ring: views of it), the JS's ways reading and writing the same bytes
  const coreWanted = opt.core || (typeof process === 'object' && process.env && process.env.HYDRA_CORE) || 'wasm';
  const coreBanks = Math.max(0, Math.min(240, modules * 16 || 0));
  const core = coreWanted !== 'js' && coreAvailable() && !opt.model && !opt.u7Fault && !opt.u7Clock && !opt.ramFault && !(opt.readWatches || []).length &&
    osrom.length >= 0x20000 ? createCore(coreEnv(), { banks: coreBanks, promLen: pagedrom.length, osromLen: osrom.length,
      ringLen: opt.trace === undefined ? 25 : opt.trace }) : null;
  const coreFlags = core ? new Uint8Array(core.buf, core.FLAGS, 16 * 256 + 256) : null;
  if (core && v20) { core.si[44] = 1; core.si[45] = osPages - 1; core.si[46] = j5 ? 1 : 0; core.si[47] = switches; }
  if (core) { new Uint8Array(core.buf, core.PROM, pagedrom.length).set(pagedrom); new Uint8Array(core.buf, core.OSROM, osrom.length).set(osrom); }
  // The guards (opt.guard): their tables, the core's or the JS's, and the hub's header's shared bank (-1: not known)
  const guard = opt.guard || null, gFlags = guard ? (guard.flags === undefined ? 15 : guard.flags) : 0;
  const gFetch = (gFlags & 1) !== 0, gStoreOn = (gFlags & 2) !== 0, gWatchOn = (gFlags & 14) !== 0, gLoadOn = (gFlags & 8) !== 0;
  const gCode = core ? new Uint32Array(core.buf, core.GCODE, 16 * G_SLOTS) : new Uint32Array(16 * G_SLOTS);
  const gStore = core ? new Uint8Array(core.buf, core.GSTORE, 16 * 6144) : new Uint8Array(16 * 6144);   // (A task's
  const gLoad = core ? new Uint8Array(core.buf, core.GLOAD, 16 * 6144) : new Uint8Array(16 * 6144);     //   32K PCs, then
  const gWatch = core ? new Uint8Array(core.buf, core.GWATCH, 256) : new Uint8Array(256);              //   each's 16K in
  const gRom = core ? new Uint8Array(core.buf, core.GROM, 32) : new Uint8Array(32);                    //   the paged ROM)
  let gHubKey = -1, gw0 = -1, gw1 = -1, gw2 = -1, gw3 = -1;

  // ---- memory, the pseudo-registers, the devices (in this order: the power-up's random numbers)
  const taskRam = [];
  for (let i = 0; i < 16; i++) {
    const r = core ? new Uint8Array(core.buf, core.TR + i * 0x8000, 0x8000) : new Uint8Array(0x8000);
    for (let j = 0; j < 0x8000; j++) r[j] = rnd(256);
    taskRam.push(r);
  }
  let cpu = null;
  const mcp = v20 || opt.rtc !== undefined ? createMcp7940n({ time: opt.rtc === undefined ? 'unset' : opt.rtc, clock, now: () => cpu.ioAt, rnd }) : null;
  const taskBank = {}, sharedBank = {};
  const vecRam = core ? new Uint16Array(core.buf, core.VEC, 16) : new Uint16Array(16);
  for (let i = 0; i < 16; i++) vecRam[i] = rnd(65536);
  // T/U/V/W are 8-bit latches (74F573) read back through a 74F541: a read gives the whole byte written.  Only
  // T0-T3 select the task, U0-U3 the shared macro-page and W0-W3 the BIOS ROM page (the socket wires W0-W5
  // for up to a 512K chip; with a 128K image, W4-W5 fold back, as on a 39SF010).  On a 2.0A, W0-W6 (a page past the
  // chip's end folds back) and W7, slow mode
  let regT = rnd(256), regU = rnd(256), V = rnd(256), regW = rnd(256);
  const wBits = v20 ? 0x7F : 15;
  let T = regT & 15, U = regU & 15, W = regW & wBits;
  const m = { out: '' };                                      // The serial output (the ACIA's)
  const smc = opt.smc ? createSmc(Object.assign({ log, now: () => cpu.cyc }, opt.smc === true ? {} : opt.smc)) : null;
  const acia = createAcia({ clock, crystal: v20 ? 1843200 : undefined, wdc: opt.acia === 'wdc', paste: opt.paste, flow: opt.flow, flowLag: opt.flowLag, input: opt.input, prompts: opt.prompts, consoleOnly: !!opt.pcHost || !!opt.serialOut, kbdDelay: opt.kbdDelay,
    keyboard: smc ? c => smc.type(c) : null,
    onTx: (v, t) => { for (const b of opt.pcHost ? opt.pcHost.push(v, t) : [v]) out(b, t); } });
  // (opt.serialOut: the serial port's output in m.serial, m.out and a.shown another's: games/dq0/tests/lib/screen.js's)
  function out(v, t) {
    if (opt.serialOut) { m.serial = (m.serial || '') + String.fromCharCode(v); return; }
    if (opt.pcHost) acia.shown(v, t); m.out += String.fromCharCode(v); for (const k of opt.marks || []) if (m.out.endsWith(k)) log('mark: ' + JSON.stringify(k) + ' at cycle ' + t);
    // (opt.termSize: [rows, columns]: the terminal answers the size asked, ESC [ 18 t, at once and at the line's rate,
    // as the PC tool does: ESC [ 8 ; rows ; columns t)
    if (opt.termSize && v === 0x74 && m.out.endsWith('\x1b[18t')) acia.send([...('\x1b[8;' + opt.termSize[0] + ';' + opt.termSize[1] + 't')].map(c => c.charCodeAt(0)));
  }
  if (opt.pcHost) opt.pcHost.send = bytes => acia.send(bytes);   // (The PC's replies: on the line, at its rate)
  const spi = createSpi(opt.sd || [], opt.spiEcho || [], () => cpu.cyc / (clock * 1000));
  const i2c = opt.i2c || smc || mcp ? createI2c({ devices: Object.assign({}, opt.i2c, smc ? { 0x42: smc } : {}, mcp ? { 0x6F: mcp } : {}) }) : null;   // (opt.i2c: { address: size }, memories)
  const via = createVia({ portB: spi.portB, miso: spi.miso, glue: board === '2.0A', portAIn: opt.gpioIn, i2c });
  // CA1's pulses (opt.ca1: cycles): low at each, high again 500 cycles on (its edges, in order)
  const ca1Edges = [];
  for (const t of (opt.ca1 || []).slice().sort((a, b) => a - b)) ca1Edges.push([t, 0], [t + 500, 1]);
  let ca1At = 0;
  const ym = createYm({ clock, log: !!opt.ymLog, resetDelay: opt.ymResetDelay || 0, straight: !!opt.fmStraight });
  const vera = opt.vera ? createVera(Object.assign({ clock, rnd }, opt.vera === true ? {} : opt.vera)) : null;   // (Its VRAM: random)
  const audio = opt.sound ? createAudio({ ym, vera }) : null;   // (The sound: what each run makes, mixed)

  // Which task's copy of $0000-$7FFF an access uses (the model what-ifs change this)
  const model = opt.model || '', u7 = opt.u7Fault, ramFault = opt.ramFault, u7clk = opt.u7Clock ? createU7Clock() : null, plain = !model && !u7 && !u7clk;
  // A DS1747's clock, task F's $7FF8-$7FFF: the control ($80 W: the others written, and set as it's cleared; $40 R: they stand
  // still), then the time as BCD, the seconds' bit 7 stopping it.  (Its seconds alone count here, from 0 again after 59)
  function createU7Clock() {
    const r = [0, 0x80, 0, 0, 1, 1, 1, 0];
    let at = 0, sec = 0;
    const secs = () => (r[1] & 0x80 ? sec : (sec + Math.floor((cpu.cyc - at) / (clock * 1e6))) % 60);
    return {
      read: i => (i === 1 && !(r[0] & 0xC0) ? (r[1] & 0x80) | Math.floor(secs() / 10) << 4 | secs() % 10 : r[i]),
      write(i, v) {
        const w = r[0] & 0x80;
        if (i) { if (w) r[i] = v; return; }
        r[0] = (v & 0xC0) | ((v | w) & 0x80 ? v & 0x3F : r[0] & 0x3F);
        if (w && !(v & 0x80)) { sec = (r[1] >> 4 & 7) * 10 + (r[1] & 15); at = cpu.cyc; }
      },
    };
  }
  const tsel = a => plain ? T : model === 'sharedlow' ? 0 : (model === 'zponly' && a >= 0x200) ? 0
    : (model === 'nostack' && a >= 0x100 && a < 0x200) ? 0
    : u7 ? (u7.high ? T | u7.mask : T & ~u7.mask) : T;
  const fillEnv = typeof process === 'object' && process.env && process.env.HYDRA_BANKFILL;
  const fillFn = typeof opt.bankFill === 'function' ? opt.bankFill : null;
  const bankFill = typeof opt.bankFill === 'number' ? opt.bankFill & 255 : fillEnv && /^(0x[0-9a-f]+|\d+)$/i.test(fillEnv.trim()) ? Number(fillEnv.trim()) & 255 : null;
  const bankInstalled = b => b >= 0xF0 ? (model !== 'noshared' && U < opt.sharedU) : b < modules * 16;
  function bankMem(b) {
    if (b >= 0xF0) { const k = U * 16 + (b & 15); return sharedBank[k] || (sharedBanks_[k] = sharedBank[k] = newBank(1, k)); }
    const k = T * 256 + b; return taskBank[k] || (taskBanks[k] = taskBank[k] = newBank(0, k));
  }
  // A bank's bytes, first reached (shared: 1, k = U * 16 + its low four bits; a task's: k = T * 256 + b): the core's,
  // marked reached there too.  Fresh (not a snapshot's restored), its bytes opt.bankFill's (or HYDRA_BANKFILL's, in
  // Node: a byte, 0x.. or decimal) if it's given: the RAM's power-up, never 0s on the board, so a read of a bank's byte
  // never written shows (winbyte's survey, 2026-12-16); none, 0s.  opt.bankFill a function (bytes, shared, k): a test's
  // own power-up bytes, seeded as the bank's first reached, after HYDRA_BANKFILL's (trailclr's, 2026-12-17: the traces'
  // journal as the board's RAM might hold it)
  function newBank(shared, k, fresh = true) {
    const b = !core ? new Uint8Array(0x2000) : (coreFlags[shared ? 16 * 256 + k : k] = 1,
      new Uint8Array(core.buf, shared ? core.SB + k * 0x2000 : core.TB + ((k >> 8) * coreBanks + (k & 255)) * 0x2000, 0x2000));
    if (fresh && bankFill !== null) b.fill(bankFill);
    if (fresh && fillFn) fillFn(b, shared, k);
    return b;
  }
  // A RAM fault: the offset in the window that the chip holding bank b actually sees
  const sameChip = (b, f) => b >= 0xF0 ? f >= 0xF0 && ((b ^ f) & 0x0C) === 0 : f < 0xF0 && (b >> 4) === (f >> 4);
  function ramOfs(b, a) {
    const o = a - 0x8000, f = ramFault;
    if (!f || !sameChip(b, f.bank)) return o;
    return f.high ? o | f.mask : o & ~f.mask;
  }
  const readWatches = opt.readWatches || [], rWatch = readWatches.length > 0, sharedWrite = opt.sharedWrite || null;
  // The quick ways (the same answers): task RAM read or written straight, below lowRd and lowWr (none if a model's
  // what-if, a read watch, a write watch is on; the RTC's registers at the top of its task's); the bank window and
  // the paged ROM by the task's $00 and $01 (bankRam: its copy of $0000-$7FFF); the BIOS ROM's page (wBase, and
  // fBase from $F000: the same page on a 1.8D, page 0 on a 2.0A).  Set
  // again as T, U or W changes, and as a run starts (opt.watches may have changed)
  let ram = null, bankRam = null, lowRd = 0, lowWr = 0, wBase = 0, fBase = 0, sharedOn = false;
  const bankLimit = modules * 16, promLen = pagedrom.length;
  const romBase = new Float64Array(256).map((_, b) => romBank(b) * 0x4000);
  const taskBanks = new Array(16 * 256).fill(null), sharedBanks_ = new Array(256).fill(null);
  function quick() {
    ram = taskRam[T]; bankRam = taskRam[tsel(0)];
    lowRd = plain && !rWatch ? 0x8000 : 0;
    lowWr = plain && !(opt.watches || []).length ? 0x8000 : 0;
    if (v20) { wBase = (W & (osPages - 1)) * 0x1000 - 0xE000; fBase = -0xF000; } else wBase = fBase = W * 0x2000 - 0xE000;
    sharedOn = model !== 'noshared' && U < opt.sharedU;
    if (gWatchOn) {                                           // (The task's watched bytes: the guards', -1 none)
      const o = T * 16, at = i => gWatch[o + i * 4 + 2] ? gWatch[o + i * 4] | gWatch[o + i * 4 + 1] << 8 : -1;
      gw0 = at(0); gw1 = at(1); gw2 = at(2); gw3 = at(3);
    }
  }
  // The guards' ways, for the JS's CPU (the core's are lib.rs's, the same): a fetch from the window, the slot's page
  // not code (the guard asked); a write or a read in the window by a marked PC, not in the hub's header's bank; a
  // watched byte written past its limit by the task's own code.  The task's own code: below $8000, and its code in the
  // paged ROM ($A000-$DFFF) with its own bank there (gRom: the address of the byte that holds the bank, its _romb, 0
  // none; the bank 0 not yet found), its marks after every task's main RAM's, 2048 bytes a task
  function fetchCheck() {
    const b = bankRam[0], slot = b >= 0xF0 ? (sharedOn ? 256 + U * 16 + (b & 15) : 512) : b < bankLimit ? b : 512;
    if (!(gCode[T * G_SLOTS + slot] >>> ((cpu.PC >> 8) & 31) & 1)) guard.hit(m, 0, cpu.PC, slot);
  }
  // A jump or a call from the task's main RAM into the paged ROM (JSR, JMP), its bank there not its own code's, it
  // having some (a routine the game's library called back, its bank at $A000, reaching the task's code in the ROM; or
  // its code there called before its bank's found, _romb still 0): the guard's kind 4, a fetch's
  function romCheck(pc) {
    const at = gRom[T * 2] | gRom[T * 2 + 1] << 8;
    if (!at) return;
    const r = taskRam[T], k = r[at], op = r[cpu.lastPC];
    if ((!k || r[1] !== k) && (op === 0x20 || op === 0x4C || op === 0x6C || op === 0x7C)) guard.hit(m, 4, pc, r[1]);
  }
  const markAt = pc => {                                      // (A PC's byte in the marks' tables, -1 not the task's)
    if (pc < 0x8000) return T * 4096 + (pc >> 3);
    if (pc < 0xA000 || pc >= 0xE000) return -1;
    const at = gRom[T * 2] | gRom[T * 2 + 1] << 8, r = taskRam[T];
    return at && r[at] && r[1] === r[at] ? 16 * 4096 + T * 2048 + ((pc - 0xA000) >> 3) : -1;
  };
  function storeCheck(a, v, b) {
    const pc = cpu.lastPC, o = markAt(pc);
    if (o < 0 || !(gStore[o] >> (pc & 7) & 1)) return;
    if (b >= 0xF0 && sharedOn && U * 16 + (b & 15) === gHubKey) return;
    guard.hit(m, 1, a, v);
  }
  function loadCheck(a, v, b) {
    const pc = cpu.lastPC, o = markAt(pc);
    if (o < 0 || !(gLoad[o] >> (pc & 7) & 1)) return v;
    if (b >= 0xF0 && sharedOn && U * 16 + (b & 15) === gHubKey) return v;
    guard.hit(m, 3, a, v);
    return v;
  }
  function watchWrite(a, v) {
    if (markAt(cpu.lastPC) < 0) return;
    const o = T * 16;
    for (let i = 0; i < 4; i++) {
      if ((gWatch[o + i * 4] | gWatch[o + i * 4 + 1] << 8) !== a || !gWatch[o + i * 4 + 2]) continue;
      const k = gWatch[o + i * 4 + 2], lim = gWatch[o + i * 4 + 3];
      if ((k === 1 && v > lim) || (k === 2 && v < lim) || k === 3) guard.hit(m, 2, a, v);
      return;
    }
  }
  function rd(a) {
    if (a < lowRd) return ram[a];
    if (a >= 0x8000 && a < 0xA000 && !ramFault) {
      const b = bankRam[0];
      if (b >= 0xF0) {
        if (!sharedOn) return gLoadOn ? loadCheck(a, a >> 8, b) : a >> 8;
        const k = U * 16 + (b & 15); let mem = sharedBanks_[k];
        if (mem === null) mem = bankMem(b);
        return gLoadOn ? loadCheck(a, mem[a - 0x8000], b) : mem[a - 0x8000];
      }
      if (!(b < bankLimit)) return gLoadOn ? loadCheck(a, a >> 8, b) : a >> 8;
      let mem = taskBanks[T * 256 + b];
      if (mem === null) mem = bankMem(b);
      return gLoadOn ? loadCheck(a, mem[a - 0x8000], b) : mem[a - 0x8000];
    }
    if (a >= 0xA000 && a < 0xE000) { const off = romBase[bankRam[1]] + ((a - 0xA000) ^ 0x2000); return off < promLen ? pagedrom[off] : 0xFF; }
    if (a >= 0xE000 && a < 0xFF00) return osrom[(a < 0xF000 ? wBase : fBase) + a];
    return rdSlow(a);
  }
  function rdSlow(a) {
    if (a < 0x8000) {
      if (rWatch) for (const w of readWatches) if (w.addr === a && (w.task < 0 || w.task === tsel(a)))
        log('read: $' + hx(a, 4) + ' (task ' + hx(tsel(a), 1) + ') ' + hx(taskRam[tsel(a)][a]) + ' by ' + hx(W, 1) + ':' + hx(cpu.PC, 4) + ' at cycle ' + cpu.cyc);
      return u7clk && a >= 0x7FF8 && T === 15 ? u7clk.read(a - 0x7FF8) : taskRam[tsel(a)][a];
    }
    if (a < 0xA000) { const b = taskRam[tsel(0)][0], v = bankInstalled(b) ? bankMem(b)[ramOfs(b, a)] : (a >> 8); return gLoadOn ? loadCheck(a, v, b) : v; }  // floating bus
    if (a < 0xE000) { const off = romBank(taskRam[tsel(1)][1]) * 0x4000 + ((a - 0xA000) ^ 0x2000); return off < pagedrom.length ? pagedrom[off] : 0xFF; }
    if (a >= 0xFF00 && a < 0xFFF0) { if (v20) ioWait(a); return ioRead(a); }
    if (a === 0xFFF0) return regT; if (a === 0xFFF1) return regU; if (a === 0xFFF2) return V; if (a === 0xFFF3) return regW;
    if (a === 0xFFFE || a === 0xFFFF) { const v = vecRam[V & 15]; return a === 0xFFFE ? v & 0xFF : v >> 8; }
    if (v20 && a >= 0xFFF4 && a < 0xFFFA) return a === 0xFFF4 ? switches : 0xFF;   // ($FFF5-$FFF9: not decoded, floating)
    return osrom[(a < 0xF000 ? wBase : fBase) + a];
  }
  // A 2.0A's slow access (U29): it ends with a whole high half of the 3.58 MHz clock, so from an odd count (its low half)
  // it takes two, from an even one three; the next cycle always starts at an odd one.  In slow mode every cycle does
  function ioWait(a) {
    if (a < 0xFF10 || cpu.slow || j5 && a >= 0xFF20 && a < 0xFF40) return;
    const n = 2 - (cpu.ioAt & 1);
    cpu.wait += n; cpu.ioAt += n;
  }
  function setW(v) { regW = v; W = v & wBits; cpu.slow = v20 && v >= 0x80; }
  // The I/O page ($FF00-$FFEF), read and written: the devices, as of the access's cycle
  function ioRead(a) {
    const t = cpu.ioAt;
    sync(t);
    if (a >= 0xFF10 && a < 0xFF14) { flushAcia(); const b = acia.read(a - 0xFF10, t); settleAcia(); return b; }
    if (a < 0xFF10) { const was = viaAccess(); const b = via.read(a - 0xFF00); viaDone(was); return b; }
    if (a === 0xFF41) { flushYm(); const b = ym.readStatus(t); settleYm(); return b; }
    if (vera && a >= 0xFF20 && a < 0xFF40) { flushVera(); const b = vera.read(a - 0xFF20, t); settleVera(); return b < 0 ? 0xFF : b; }   // (Configuring: floating)
    return 0xFF;
  }
  function ioWrite(a, v) {
    const t = cpu.ioAt;
    sync(t);
    if (a >= 0xFF10 && a < 0xFF14) { flushAcia(); acia.write(a - 0xFF10, v, t); settleAcia(); return; }
    if (a < 0xFF10) { const was = viaAccess(); via.write(a - 0xFF00, v); viaDone(was); return; }
    if (a === 0xFF40) { ym.select(v); return; }                 // YM2151: register, then data
    if (a === 0xFF41) { flushYm(); ym.write(v, t); settleYm(); return; }
    if (vera && a >= 0xFF20 && a < 0xFF40) { flushVera(); vera.write(a - 0xFF20, v, t); settleVera(); return; }
  }
  function wr(a, v) {
    v &= 0xFF;
    if (gWatchOn && (a === gw0 || a === gw1 || a === gw2 || a === gw3)) watchWrite(a, v);
    if (a < lowWr) { ram[a] = v; return; }
    if (a >= 0x8000 && a < 0xA000 && !ramFault) {
      const b = bankRam[0];
      if (gStoreOn) storeCheck(a, v, b);
      if (b >= 0xF0) {
        if (!sharedOn) return;
        const k = U * 16 + (b & 15);
        if (sharedWrite) sharedWrite(k, a - 0x8000, v, T, cpu.lastPC, W);
        let mem = sharedBanks_[k];
        if (mem === null) mem = bankMem(b);
        mem[a - 0x8000] = v; return;
      }
      if (!(b < bankLimit)) return;
      let mem = taskBanks[T * 256 + b];
      if (mem === null) mem = bankMem(b);
      mem[a - 0x8000] = v; return;
    }
    wrSlow(a, v);
  }
  function wrSlow(a, v) {
    if (a < 0x8000) {
      for (const w of opt.watches || []) if (w.addr === a && (w.task < 0 || w.task === tsel(a)))
        log('watch: $' + hx(a, 4) + ' (task ' + hx(tsel(a), 1) + ') ' + hx(taskRam[tsel(a)][a]) + ' -> ' + hx(v) + ' by ' + hx(W, 1) + ':' + hx(cpu.lastPC, 4) + ' at cycle ' + cpu.cyc);
      if (model === 'task-f-top' && a === 0x7FF9 && T === 15) v &= 0xFD;   // (A bad cell there: D1 always 0)
      if (u7clk && a >= 0x7FF8 && T === 15) u7clk.write(a - 0x7FF8, v); else taskRam[tsel(a)][a] = v;
      return;
    }
    if (a < 0xA000) {
      const b = taskRam[tsel(0)][0];
      if (gStoreOn) storeCheck(a, v, b);
      if (!bankInstalled(b)) return;
      if (sharedWrite && b >= 0xF0) sharedWrite(U * 16 + (b & 15), ramOfs(b, a), v, T, cpu.lastPC, W);
      bankMem(b)[ramOfs(b, a)] = v; return;
    }
    if (a < 0xFF00) return;
    if (a < 0xFFF0) { if (v20) ioWait(a); ioWrite(a, v); return; }
    if (a === 0xFFF0) { regT = v; T = v & 15; quick(); return; } if (a === 0xFFF1) { regU = v; U = v & 15; quick(); return; }
    if (a === 0xFFF2) { V = v; return; } if (a === 0xFFF3) { setW(v); quick(); return; }
    if (a === 0xFFFE) { vecRam[V & 15] = (vecRam[V & 15] & 0xFF00) | v; return; }
    if (a === 0xFFFF) { vecRam[V & 15] = (vecRam[V & 15] & 0xFF) | (v << 8); return; }
  }
  // Lowest numbered active IRQ line, or -1
  function irqLine() {                                          // (Asked before every instruction: no allocation)
    let n = LINES;
    if (acia.irqActive() && opt.aciaLine < n) n = opt.aciaLine;
    if (via.irqActive()) n = 0;                                 // VIA: IRQ line 0
    if (vera && vera.irqActive() && 2 < n) n = 2;              // The VERA: line 2 (slot 0's IRQ A)
    if (ym.irqActive() && 4 < n) n = 4;                         // YM2151: line 4
    if (opt.stuckIrq >= 0 && opt.stuckIrq < n) n = opt.stuckIrq;
    return n < LINES ? n : -1;
  }
  const irqVector = () => { const n = irqLine(); return vecRam[n >= 0 ? (n ^ 7) : (V & 15)]; };

  // ---- the CPU, and what's watched as it runs
  const stackLow = new Array(16).fill(0x100), stackLowAt = new Array(16).fill(null);    // Per task: lowest S, and where (W:PC, cycle)
  cpu = createCpu({ rd, wr, where: pc => hx(W, 1) + ':' + hx(pc, 4) + ' (task ' + T + ')',
    pushed: s => { if (s < stackLow[T & 15]) { stackLow[T & 15] = s; stackLowAt[T & 15] = [W, cpu.lastPC, cpu.cyc]; } } });
  // The longest stretches with IRQs off (the I flag set), from the first key typed: [cycles, from, to, at, from's key]
  // (the places as page:PC; noted as keys, page << 16 | PC, and written out only for a stretch kept)
  // One that began or ended in slow mode is as long as half its count: against the same limit, what a 1.8D's time is
  let iOffAt = -1, iOffFrom = 0;
  const SLOW = 1 << 30;                                       // (In a key: slow as it began)
  const iOffTop = [], place = k => hx(k >> 16, 1) + ':' + hx(k & 0xFFFF, 4);
  function iOffNote(n, from, to, at) {
    if (cpu.slow || from & SLOW) { n = Math.ceil(n / 2); from &= ~SLOW; }
    const k = iOffTop.findIndex(e => e[4] === from);           // (One entry per starting place)
    if (k >= 0) { if (iOffTop[k][0] >= n) return; iOffTop[k] = [n, place(from), place(to), at, from]; }
    else if (iOffTop.length >= 8 && iOffTop[7][0] >= n) return;
    else iOffTop.push([n, place(from), place(to), at, from]);
    iOffTop.sort((a, b) => b[0] - a[0]); if (iOffTop.length > 8) iOffTop.pop();
  }
  const pcHist = new Map(), profHist = new Map(), profCyc = new Map(), profTask = new Array(16).fill(0);
  let profCount = 0, profCycles = 0;
  const coreStep = cpu.step;                                  // (The CPU's own step: one put in its place runs the JS's)
  setW(regW); quick();
  cpu.PC = rd(0xFFFC) | (rd(0xFFFD) << 8); cpu.P |= FLAGS.I;  // RESET

  // The devices, brought up to cycle t (at the start of each instruction, and at each I/O access: the access's cycle).
  // A tick that only counts a device's timers down can wait: devSeen is the last cycle the devices were brought up
  // to; each device's ticks wait until the first cycle it may do more than count down (its idleTo: viaNext ...,
  // devNext the soonest), and are then taken together, as one (the ticks before, its own since viaAt or aciaAt),
  // and the tick that does more is given its own cycles, as if every tick had come.  A device read, written or told
  // something from outside is brought up to devSeen first (its flush), and ticks at the next instruction.  (The
  // YM2151's and the VERA's ticks are to a cycle, not by one: a tick that does nothing is left out)
  let devSeen = 0, devNext = 0, viaAt = 0, viaNext = 0, ymNext = 0, veraNext = vera ? 0 : Infinity, aciaAt = 0, aciaNext = 0, irqN = -1, irqDirty = true;
  function sync(t) {
    if (t <= devSeen) return;
    const prev = devSeen; devSeen = t;
    if (t < devNext) return;
    if (t >= viaNext) {
      if (prev > viaAt) via.tick(prev - viaAt);                 // (The ticks that only counted down, as one)
      via.tick(t - prev); viaAt = t;
      while (ca1At < ca1Edges.length && ca1Edges[ca1At][0] <= t) via.ca1(ca1Edges[ca1At++][1]);
      viaNext = t + via.nextEvent();
      if (ca1At < ca1Edges.length && ca1Edges[ca1At][0] < viaNext) viaNext = ca1Edges[ca1At][0];
      irqDirty = true;
    }
    if (t >= ymNext) { ym.tick(t); ymNext = ym.idleTo(); irqDirty = true; }
    if (vera && t >= veraNext) { vera.tick(t); veraNext = vera.idleTo(t); irqDirty = true; }
    if (t >= aciaNext) {
      if (prev > aciaAt) acia.tick(prev - aciaAt, prev);
      acia.tick(t - prev, t); aciaAt = t;
      aciaNext = acia.idleTo(t); irqDirty = true;
    }
    devNext = Math.min(viaNext, ymNext, veraNext, aciaNext);
  }
  // A device brought up to devSeen, to be read or changed: it ticks again at the next instruction (or, read or written
  // by the CPU, its settle works out when)
  function flushVia() { if (devSeen > viaAt) { via.tick(devSeen - viaAt); viaAt = devSeen; } viaNext = devNext = 0; irqDirty = true; }
  function flushAcia() { if (devSeen > aciaAt) { acia.tick(devSeen - aciaAt, devSeen); aciaAt = devSeen; } aciaNext = devNext = 0; irqDirty = true; }
  function flushYm() { ymNext = devNext = 0; irqDirty = true; }
  function flushVera() { if (!vera) return; vera.tick(devSeen); veraNext = devNext = 0; irqDirty = true; }
  function flush() { flushVia(); flushAcia(); flushYm(); flushVera(); }
  // A device read or written (brought up to devSeen first): its idleTo, as it is now
  const settled = () => { devNext = Math.min(viaNext, ymNext, veraNext, aciaNext); irqDirty = true; };
  function settleVia() {
    viaNext = viaAt + via.nextEvent();
    if (ca1At < ca1Edges.length && ca1Edges[ca1At][0] < viaNext) viaNext = ca1Edges[ca1At][0];
    settled();
  }
  // (The VIA's, its port B the SD cards' bit-banged SPI: the most often; the IRQ lines asked again only if its own changed)
  function viaAccess() { if (devSeen > viaAt) { via.tick(devSeen - viaAt); viaAt = devSeen; } return via.irqActive(); }
  function viaDone(was) {
    viaNext = viaAt + via.nextEvent();
    if (ca1At < ca1Edges.length && ca1Edges[ca1At][0] < viaNext) viaNext = ca1Edges[ca1At][0];
    devNext = Math.min(viaNext, ymNext, veraNext, aciaNext);
    if (via.irqActive() !== was) irqDirty = true;
  }
  function settleAcia() { aciaNext = acia.idleTo(aciaAt); settled(); }
  function settleYm() { ymNext = ym.idleTo(); settled(); }
  function settleVera() { veraNext = vera.idleTo(devSeen); settled(); }
  // Cycles to the next device event (for a WAI: the CPU sleeps until then)
  const nextEvent = () => { flush(); return Math.min(via.nextEvent(), ym.nextEvent(devSeen), acia.nextEvent(), vera ? vera.nextEvent(devSeen) : Infinity,
    ca1At < ca1Edges.length ? Math.max(1, ca1Edges[ca1At][0] - devSeen) : Infinity); };
  // (What's typed or sent from outside: the devices up to date first)
  for (const k of ['send', 'type']) { const f = acia[k]; acia[k] = x => { flushAcia(); f(x); }; }

  // Run until cycle limit (or a halt)
  const traceLen = opt.trace === undefined ? 25 : opt.trace, pcWatches = opt.pcWatches || [], profileFrom = opt.profile === undefined ? -1 : opt.profile,
    profileTo = opt.profileTo === undefined ? Infinity : opt.profileTo, profileStep = opt.profileStep || null;
  const profiling = limit => profileFrom >= 0 && limit > profileFrom && cpu.cyc < profileTo;   // (The profile's window met in this run: till it, the quick
                                                                                              //   runs, the same step for step)
  const I = FLAGS.I;
  const ring = core ? new Uint16Array(core.buf, core.RING, Math.max(1, traceLen) * 8) : new Uint16Array(Math.max(1, traceLen) * 8);   // The trace: the last traceLen instructions, a ring
  let ringAt = 0, ringN = 0;                                  //   (W T PC A X Y S P each), m.trace's list
  const breaks = opt.breaks || [];
  m.breakHit = null; m.skipBreak = false;
  // The call trace: a call when the PC reaches a jump table slot (page 0), its return when the PC is back at the
  // caller's (its task, its stack as it was)
  const calls = opt.calls || null, errNames = opt.errNames || new Map(), callFilter = opt.callFilter || null;
  const pend = new Array(64).fill(null);
  let pendN = 0, pendAt = 0;
  const stringAt = (t, a) => {                                  // (A string in task t's view, as it runs: its RAM, its
    let str = '';                                             //   banks, the paged ROM; if a is one: printable, ended)
    for (let i = 0; i < 48 && a + i < 0xE000; i++) {
      const c = a + i < 0x8000 ? taskRam[t][a + i] : rd(a + i);
      if (c === 0) return str.length ? str : null;
      if (c < 0x20 || c > 0x7E) return null;
      str += String.fromCharCode(c);
    }
    return null;
  };
  function callTrace(PC) {
    if (pendN) for (let i = 0; i < pend.length; i++) {
      const p = pend[i];
      if (p && p.task === T && p.ret === PC && p.s === cpu.S) {
        log('  ' + p.name + ' T' + hx(T, 1) + ': ' + (cpu.P & FLAGS.C ? (errNames.get(cpu.A) || 'error $' + hx(cpu.A)) :
          'ok A=' + hx(cpu.A) + ' X=' + hx(cpu.X) + ' Y=' + hx(cpu.Y)) + ' at cycle ' + cpu.cyc);
        pend[i] = null; pendN--;
      }
    }
    if (PC < 0xF800 || PC >= 0xFA40) return;
    const name = calls.get(PC);
    if (!name || callFilter && !callFilter.has(name) && !callFilter.has('t' + T)) return;
    const r = taskRam[T], sp = cpu.S;
    const ret = ((r[0x100 + ((sp + 2) & 0xFF)] << 8 | r[0x100 + ((sp + 1) & 0xFF)]) + 1) & 0xFFFF;
    let text = 'call T' + hx(T, 1) + ' ' + name + ' A=' + hx(cpu.A) + ' X=' + hx(cpu.X) + ' Y=' + hx(cpu.Y);
    for (let k = 0; k < 4; k++) text += ' r' + k + '=' + hx(r[2 + 2 * k] | r[3 + 2 * k] << 8, 4);
    const str = stringAt(T, r[2] | r[3] << 8);
    log(text + (str ? ' (r0: "' + str + '")' : '') + ', from ' + hx(ret, 4) + ' at cycle ' + cpu.cyc);
    if (pend[pendAt]) pendN--;                                  // (The oldest given up: a call that never returns, EXITS)
    pend[pendAt] = { task: T, ret, s: (sp + 2) & 0xFF, name };
    pendAt = (pendAt + 1) % pend.length; pendN++;
  }
  function run(limit) {
    if (guard && guard.sync) guard.sync(m);                   // (The guards' tables, for the tasks there now)
    quick();
    flush();
    if (core && cpu.step === coreStep && !breaks.length && !calls && !opt.pcHist && !profiling(limit) && !(opt.watches || []).length && pcWatches.length <= 4) runWasm(limit);   // (A step of its own: a test's look at each, nprof.js's)
    else runTo(limit);
    flush();
    if (audio) audio.pump(cpu.cyc);
    if (opt.pcHost && opt.pcHost.tick) opt.pcHost.tick(cpu.cyc);   // (Its time looked at: the 9P bridge's resends)
  }
  function runTo(limit) {
    if (!breaks.length && !calls && !traceLen && !opt.pcHist && !profiling(limit)) { runQuick(limit); return; }
    while (cpu.cyc < limit && !cpu.halted) {
      sync(cpu.cyc);
      if (irqDirty) { irqN = irqLine(); irqDirty = false; }
      if (irqN >= 0) {
        cpu.waiting = false;
        if (!(cpu.P & I)) {                                     // (Taken: an IRQs-off stretch ends here, and the
          if (iOffAt >= 0) { iOffNote(cpu.cyc - iOffAt, iOffFrom, W << 16 | cpu.lastPC, iOffAt); iOffAt = -1; }   //   service starts its own)
          cpu.interrupt(irqVector()); continue;
        }
      }
      if (cpu.waiting) { cpu.cyc += Math.max(1, Math.min(nextEvent(), limit - cpu.cyc)); continue; }
      const PC = cpu.PC, P = cpu.P;
      if (breaks.length) {
        let hit = null;
        for (const b of breaks) if (b.pc === PC && (b.page < 0 || b.page === W) && (b.bank < 0 || taskRam[T][1] - b.bank >>> 0 < (b.banks || 1))) hit = b;
        if (hit) { if (m.skipBreak) m.skipBreak = false; else { m.breakHit = hit; return; } }
      }
      if (calls) callTrace(PC);
      if (acia.typedAt >= 0) {                                  // IRQs-off stretches, from the first key typed
        if (P & I) { if (iOffAt < 0) { iOffAt = cpu.cyc; iOffFrom = (cpu.slow ? SLOW : 0) | W << 16 | PC; } }
        else if (iOffAt >= 0) { iOffNote(cpu.cyc - iOffAt, iOffFrom, W << 16 | cpu.lastPC, iOffAt); iOffAt = -1; }
      }
      if (traceLen) {
        const o = ringAt * 8;
        ring[o] = W; ring[o + 1] = T; ring[o + 2] = PC; ring[o + 3] = cpu.A; ring[o + 4] = cpu.X; ring[o + 5] = cpu.Y; ring[o + 6] = cpu.S; ring[o + 7] = P;
        ringAt = (ringAt + 1) % traceLen; if (ringN < traceLen) ringN++;
      }
      if (pcWatches.length) for (const w of pcWatches) if (w.pc === PC && (w.page < 0 || w.page === W)) if (w.on) w.on(); else
        log('pc: ' + hx(W, 1) + ':' + hx(PC, 4) + ' T=' + hx(T, 1) + ' A=' + hx(cpu.A) + ' X=' + hx(cpu.X) + ' Y=' + hx(cpu.Y) + ' S=' + hx(cpu.S) + ' P=' + hx(P) + ' at cycle ' + cpu.cyc);
      if (gFetch && (PC & 0xE000) === 0x8000) { fetchCheck(); if (cpu.halted) break; }
      else if (gFetch && PC >= 0xA000 && PC < 0xE000 && cpu.lastPC < 0x8000) { romCheck(PC); if (cpu.halted) break; }
      const pT = T, pW = W, c0 = cpu.cyc;                      // (The profile's: the instruction's task, page and cycles)
      cpu.step(irqVector);
      if (opt.pcHist) { const k = W * 65536 + cpu.PC; pcHist.set(k, (pcHist.get(k) || 0) + 1); }
      if (profileFrom >= 0 && c0 >= profileFrom && c0 < profileTo) {
        const pk = pT * 1048576 + pW * 65536 + cpu.lastPC, dc = cpu.cyc - c0;
        profHist.set(pk, (profHist.get(pk) || 0) + 1); profCyc.set(pk, (profCyc.get(pk) || 0) + dc); profTask[pT]++; profCount++; profCycles += dc;
        if (profileStep) profileStep(pT, pW, cpu.lastPC, dc, c0);   // (A profiler's own look at each: games/dq0/tools/lineprof.js)
      }
    }
  }

  // runTo's loop with none of the debugger's and the profile's things on (the tests' runs): the same, step for step
  function runQuick(limit) {
    const nW = pcWatches.length;
    for (;;) {
      const cyc = cpu.cyc;
      if (cyc >= limit || cpu.halted) return;
      if (cyc > devSeen) { if (cyc < devNext) devSeen = cyc; else sync(cyc); }
      if (irqDirty) { irqN = irqLine(); irqDirty = false; }
      if (irqN >= 0) {
        cpu.waiting = false;
        if (!(cpu.P & I)) {
          if (iOffAt >= 0) { iOffNote(cyc - iOffAt, iOffFrom, W << 16 | cpu.lastPC, iOffAt); iOffAt = -1; }
          cpu.interrupt(irqVector()); continue;
        }
      }
      if (cpu.waiting) { cpu.cyc += Math.max(1, Math.min(nextEvent(), limit - cyc)); continue; }
      if (acia.typedAt >= 0) {                                  // IRQs-off stretches, from the first key typed
        if (cpu.P & I) { if (iOffAt < 0) { iOffAt = cyc; iOffFrom = (cpu.slow ? SLOW : 0) | W << 16 | cpu.PC; } }
        else if (iOffAt >= 0) { iOffNote(cyc - iOffAt, iOffFrom, W << 16 | cpu.lastPC, iOffAt); iOffAt = -1; }
      }
      if (nW) {
        const PC = cpu.PC;
        for (let i = 0; i < nW; i++) { const w = pcWatches[i]; if (w.pc === PC && (w.page < 0 || w.page === W)) if (w.on) w.on(); else
          log('pc: ' + hx(W, 1) + ':' + hx(PC, 4) + ' T=' + hx(T, 1) + ' A=' + hx(cpu.A) + ' X=' + hx(cpu.X) + ' Y=' + hx(cpu.Y) + ' S=' + hx(cpu.S) + ' P=' + hx(cpu.P) + ' at cycle ' + cyc); }
      }
      if (gFetch && (cpu.PC & 0xE000) === 0x8000) { fetchCheck(); if (cpu.halted) return; }
      else if (gFetch && cpu.PC >= 0xA000 && cpu.PC < 0xE000 && cpu.lastPC < 0x8000) { romCheck(cpu.PC); if (cpu.halted) return; }
      cpu.step(irqVector);
    }
  }

  // runQuick's loop in the WebAssembly core (core65's lib.rs: run): each instruction's start seen to here when the
  // devices want a tick, an interrupt's to be taken or the CPU waits, the rest there; its state to it and back (toCore,
  // fromCore), the JS CPU's (cpu65c02.js) the state between.  Its imports (coreEnv) take the state as it is at their
  // call, the instruction's (cyc its first cycle), and give back what changes the core's next steps (the devices'
  // next tick, the IRQ line, a key typed)
  function toCore(limit) {
    const si = core.si, sf = core.sf;
    si[0] = cpu.A; si[1] = cpu.X; si[2] = cpu.Y; si[3] = cpu.S; si[4] = cpu.P; si[5] = cpu.PC; si[6] = cpu.lastPC; si[7] = cpu.waiting ? 1 : 0; si[8] = 0;
    si[9] = regT; si[10] = regU; si[11] = V; si[12] = regW;
    if (irqDirty) { irqN = irqLine(); irqDirty = false; }
    si[13] = irqN; si[14] = acia.typedAt >= 0 ? 1 : 0; si[15] = iOffFrom; si[16] = traceLen; si[17] = ringAt; si[18] = ringN;
    si[19] = pcWatches.length;
    for (let i = 0; i < pcWatches.length; i++) { si[20 + 2 * i] = pcWatches[i].pc; si[21 + 2 * i] = pcWatches[i].page; }
    si[30] = sharedWrite ? 1 : 0;
    si[32] = opt.sharedU > 0 ? Math.min(16, Math.ceil(opt.sharedU)) : 0; si[33] = 0;
    for (let i = 0; i < 16; i++) si[48 + i] = stackLow[i];
    si[28] = core.GWATCH; si[66] = gFlags; si[67] = core.GCODE; si[68] = core.GSTORE; si[69] = gHubKey; si[64] = core.GLOAD; si[65] = core.GROM;
    sf[0] = cpu.cyc; sf[1] = limit; sf[2] = devNext; sf[3] = devSeen; sf[4] = iOffAt; sf[5] = cpu.ioAt;
  }
  function fromCore() {
    const si = core.si, sf = core.sf;
    cpu.A = si[0]; cpu.X = si[1]; cpu.Y = si[2]; cpu.S = si[3]; cpu.P = si[4]; cpu.PC = si[5]; cpu.lastPC = si[6];
    cpu.cyc = sf[0]; cpu.ioAt = sf[5];
    V = si[11];
    if (si[9] !== regT || si[10] !== regU || si[12] !== regW) { regT = si[9]; regU = si[10]; setW(si[12]); T = regT & 15; U = regU & 15; quick(); }
  }
  function afterImport() {
    if (irqDirty) { irqN = irqLine(); irqDirty = false; }
    core.si[13] = irqN; core.si[14] = acia.typedAt >= 0 ? 1 : 0; core.sf[2] = devNext;
    if (cpu.halted) core.si[8] = 1;                           // (Stopped from outside: hysnap.js's PC watch)
  }
  function coreEnv() {
    return {
      // (The VIA's: nothing it and what's on it do reads the CPU's registers, only the access's cycle)
      io_rd: (a, ioAt, c0) => { if (a < 0xFF10) { cpu.cyc = c0; cpu.ioAt = ioAt; } else fromCore(); if (c0 > devSeen) devSeen = c0; const v = ioRead(a); afterImport(); return v; },
      io_wr: (a, v, ioAt, c0) => { if (a < 0xFF10) { cpu.cyc = c0; cpu.ioAt = ioAt; } else fromCore(); if (c0 > devSeen) devSeen = c0; ioWrite(a, v); afterImport(); },
      shared_write: (k, off, v) => { fromCore(); sharedWrite(k, off, v, T, cpu.lastPC, W); afterImport(); },
      reached: (shared, k) => {
        if (shared) { if (!sharedBank[k]) sharedBanks_[k] = sharedBank[k] = newBank(1, k); }
        else if (!taskBank[k]) taskBanks[k] = taskBank[k] = newBank(0, k);
      },
      stack_low: (t, s) => { fromCore(); stackLow[t] = s; stackLowAt[t] = [W, cpu.lastPC, cpu.cyc]; afterImport(); },
      brk_vector: () => { fromCore(); const v = irqVector(); afterImport(); return v; },
      ioff_note: (n, from, to, at) => { fromCore(); iOffNote(n, from, to, at); afterImport(); },
      pc_watch: pc => {                                        // (A watch with a way of its own, w.on: that, no line)
        fromCore();
        const own = pcWatches.filter(w => w.on && w.pc === pc && (w.page < 0 || w.page === W));
        if (own.length) { for (const w of own) w.on(); afterImport(); return; }
        log('pc: ' + hx(W, 1) + ':' + hx(pc, 4) + ' T=' + hx(T, 1) + ' A=' + hx(cpu.A) + ' X=' + hx(cpu.X) + ' Y=' + hx(cpu.Y) + ' S=' + hx(cpu.S) + ' P=' + hx(cpu.P) + ' at cycle ' + cpu.cyc);
        afterImport();
      },
      guard_hit: (kind, a, v) => {                             // (The ring as it is: a fetch's is its own, written)
        fromCore(); ringAt = core.si[17]; ringN = core.si[18];
        guard.hit(m, kind, a, v);
        core.si[69] = gHubKey; afterImport();
      },
    };
  }
  function runWasm(limit) {
    for (;;) {
      const cyc = cpu.cyc;
      if (cyc >= limit || cpu.halted) return;
      if (cyc > devSeen) { if (cyc < devNext) devSeen = cyc; else sync(cyc); }
      if (irqDirty) { irqN = irqLine(); irqDirty = false; }
      if (irqN >= 0) {
        cpu.waiting = false;
        if (!(cpu.P & I)) {
          if (iOffAt >= 0) { iOffNote(cyc - iOffAt, iOffFrom, W << 16 | cpu.lastPC, iOffAt); iOffAt = -1; }
          cpu.interrupt(irqVector()); continue;
        }
      }
      if (cpu.waiting) { cpu.cyc += Math.max(1, Math.min(nextEvent(), limit - cyc)); continue; }
      toCore(limit);
      const why = core.x.run(1);
      fromCore();
      const si = core.si, sf = core.sf;
      if (sf[3] > devSeen) devSeen = sf[3];                    // (The last instruction's start: the devices seen to it)
      iOffAt = sf[4]; iOffFrom = si[15]; ringAt = si[17]; ringN = si[18];
      if (why === 3) cpu.waiting = true;
      else if (why === 4) cpu.halted = 'STP at ' + cpu.where((cpu.PC - 1) & 0xFFFF);
    }
  }

  // The reset button (RESB): the CPU, the VIA, the ACIA and the YM2151 reset, and the VERA configures itself again;
  // RAM, the pseudo-registers (plain latches), VRAM and the SD cards keep their state, as on the board
  function hwReset() {
    flush();
    via.reset();
    acia.reset();
    ym.reset();
    if (vera) vera.reset(cpu.cyc);
    cpu.reset();
    flush();
  }

  // (A task's RAM bank b, as it is: undefined if it was never written; tools/hysnap.js reads hylang's heap with it)
  const taskBankMem = (t, b) => taskBank[t * 256 + b];
  // (The shared segments' banks, as they are: { U * 16 + bank: its bytes }, those ever reached; the dq0 tests read the hub's)
  const sharedBanks = () => sharedBank;

  // ---- A snapshot (the tests' scenes: games/dq0/tests/lib/scenes.js): state(), the whole machine as a run left it
  // (between two runs: its devices brought up to date); restore(s), put back in a machine made with the same options
  // (its images, its RAM modules, its cards), which then runs on as the first would have.  Not with what's kept outside
  // it, or not here (the VERA, the input controller, an I2C memory, a time chip at a time given, the sound, a /pc host,
  // CA1's pulses, a card whose blocks can't say their state, the debugger's and the profile's things): then null
  const copy = v => Array.isArray(v) ? v.map(copy) : v instanceof Uint8Array ? v.slice() : v && typeof v === 'object' ? Object.assign({}, v) : v;
  function state() {
    if (vera || smc || opt.i2c || opt.rtc !== undefined || audio || opt.pcHost || ca1Edges.length || breaks.length || calls || opt.pcHist || profileFrom >= 0) return null;
    const devs = { acia: acia.state(), via: via.state(), ym: ym.state(), spi: spi.state(), i2c: i2c && i2c.save(), mcp: mcp && mcp.state() };
    if (!devs.ym || !devs.spi) return null;
    let mem;
    if (core) { const all = new Uint8Array(core.buf); mem = { low: all.slice(0, core.PROM), high: all.slice(core.VEC) }; }
    else mem = { taskRam: taskRam.map(r => r.slice()), vec: vecRam.slice(), ring: ring.slice(),
      task: Object.keys(taskBank).map(k => [+k, taskBank[k].slice()]), shared: Object.keys(sharedBank).map(k => [+k, sharedBank[k].slice()]) };
    return { board, core: !!core, mem, regs: [regT, regU, V, regW],
      cpu: { A: cpu.A, X: cpu.X, Y: cpu.Y, S: cpu.S, P: cpu.P, PC: cpu.PC, lastPC: cpu.lastPC, cyc: cpu.cyc, ioAt: cpu.ioAt, wait: cpu.wait, waiting: cpu.waiting, halted: cpu.halted },
      dev: [devSeen, devNext, viaAt, viaNext, ymNext, veraNext, aciaAt, aciaNext, irqN, irqDirty, ca1At], iOff: [iOffAt, iOffFrom], ringAt: [ringAt, ringN],
      iOffTop: copy(iOffTop), stackLow: stackLow.slice(), stackLowAt: copy(stackLowAt), out: m.out, devs };
  }
  function restore(s) {
    if (s.board !== board) throw new Error('a snapshot of a ' + s.board + ' board\'s');
    if (s.core !== !!core) throw new Error('a snapshot of the ' + (s.core ? 'WebAssembly' : 'JS') + ' core\'s');
    if (core) {
      const all = new Uint8Array(core.buf);
      all.set(s.mem.low, 0); all.set(s.mem.high, core.VEC);
      for (let k = 0; k < 16 * 256; k++) if (coreFlags[k] && !taskBank[k]) taskBanks[k] = taskBank[k] = newBank(0, k, false);
      for (let k = 0; k < 256; k++) if (coreFlags[16 * 256 + k] && !sharedBank[k]) sharedBanks_[k] = sharedBank[k] = newBank(1, k, false);
    } else {
      s.mem.taskRam.forEach((r, i) => taskRam[i].set(r)); vecRam.set(s.mem.vec); ring.set(s.mem.ring);
      for (const [k, b] of s.mem.task) taskBanks[k] = taskBank[k] = Uint8Array.from(b);
      for (const [k, b] of s.mem.shared) sharedBanks_[k] = sharedBank[k] = Uint8Array.from(b);
    }
    [regT, regU, V, regW] = s.regs; T = regT & 15; U = regU & 15; setW(regW);
    Object.assign(cpu, s.cpu);
    [devSeen, devNext, viaAt, viaNext, ymNext, veraNext, aciaAt, aciaNext, irqN, irqDirty, ca1At] = s.dev;
    [iOffAt, iOffFrom] = s.iOff; [ringAt, ringN] = s.ringAt;
    iOffTop.splice(0, iOffTop.length, ...copy(s.iOffTop));
    s.stackLow.forEach((v, i) => { stackLow[i] = v; }); s.stackLowAt.forEach((v, i) => { stackLowAt[i] = copy(v); });
    m.out = s.out;
    acia.restore(s.devs.acia); via.restore(s.devs.via); ym.restore(s.devs.ym); spi.restore(s.devs.spi);
    if (i2c) i2c.restore(s.devs.i2c);
    if (mcp) mcp.restore(s.devs.mcp);
    quick();
  }
  // (The guards' tables and the hub's header's bank, for opt.guard's sync and hit)
  const guards = { flags: gFlags, slots: G_SLOTS, code: gCode, store: gStore, load: gLoad, watch: gWatch, rom: gRom,
    get hubKey() { return gHubKey; }, set hubKey(k) { gHubKey = k; if (core) core.si[69] = k; } };
  Object.assign(m, { board, clock, cpu, acia, via, i2c, smc, ym, vera, audio, rtc: mcp, taskRam, vecRam, pcHist, iOffTop, stackLow, stackLowAt, profHist, profCyc, profTask, run, hwReset, rd, taskBankMem, sharedBanks, state, restore, guards });
  Object.defineProperties(m, {                                // (The pseudo-registers, the trace and the profile's count, as they are now)
    trace: { get: () => {                                     // (The ring, oldest first: [W, T, PC, A, X, Y, S, P] each)
      const out = [];
      for (let i = ringN; i > 0; i--) { const o = ((ringAt - i + traceLen) % traceLen) * 8; out.push(Array.from(ring.subarray(o, o + 8))); }
      return out;
    } },
    T: { get: () => T }, U: { get: () => U }, V: { get: () => V }, W: { get: () => W }, profCount: { get: () => profCount }, profCycles: { get: () => profCycles },
  });
  return m;
}

module.exports = { createMachine, romBank, DEFAULT_MODULES, defaultModules, BOARDS, defaultBoard };
