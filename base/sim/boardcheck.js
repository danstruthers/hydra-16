#!/usr/bin/env node
// ****************************************************************************
// boardcheck.js - the emulator's 2.0A board checked (base/sim/lib/machine.js's --board 2.0A), in its three cores:
//   the clock     instruction sequences run by the JS core, from an even count and an odd one, against U29's own fuse
//                 map (board/gal/CLK.jed, run a tick at a time by board/gal/jedsim.js): the same cycles, two ticks each
//   the map       the BIOS ROM's 4K pages by W0-W6, folded at the chip's end, page 0 at $F000; $FFF4-$FFF9; 1.8D's too
//   the time chip its registers, carries, address and RAM, told a transaction at a time
//   the SPI bus   the VIA's shift register and U47 (the glue): its times (the W65C22's datasheet), bytes both ways, the
//                 bus's lines against U47's fuse map (SPI.jed), a 1.8D board's bus left alone
//   the cores     random programs (every opcode, the ports, T, U, V, W and W7, the I2C and SPI buses and the time chip) run by
//                 the JS core and the WebAssembly one, on both boards: the same registers, RAM, cycles and devices
//   --dl          and by danlang's (hydra-os/sim/dl: $DANLANG, or ../danlang's build): the same cycles, output and devices
//
// Usage: node ../base/sim/boardcheck.js [--dl] [--runs N] [--seed N]      (from hydra-os; N random programs, 60, 12 of them in danlang)
'use strict';
const fs = require('fs');
const path = require('path');
const { spawn } = require('child_process');
const os = require('os');
const BASE = path.join(__dirname, '..'), GAL = path.join(BASE, '..', 'board', 'gal');
const { createMachine } = require(path.join(BASE, 'sim', 'lib', 'machine.js'));
const { createVia } = require(path.join(BASE, 'sim', 'lib', 'via.js')), { createSpi } = require(path.join(BASE, 'sim', 'lib', 'sd.js'));
const { createMcp7940n } = require(path.join(BASE, 'sim', 'lib', 'mcp7940n.js'));

const args = process.argv.slice(2), num = (n, d) => { const i = args.indexOf(n); return i >= 0 ? +args[i + 1] : d; };
const RUNS = num('--runs', 60), SEED = num('--seed', 1), DL = args.includes('--dl');
let checks = 0, bad = 0;
const ok = (what, got, want) => { checks++; if (JSON.stringify(got) !== JSON.stringify(want)) { if (bad++ < 20) console.log('not ok - ' + what + ': ' + JSON.stringify(got) + ', not ' + JSON.stringify(want)); } };
const rng = s => { let x = s >>> 0; return n => { x = (Math.imul(x, 1103515245) + 12345) >>> 0; return (x >>> 8) % n; }; };
const PROM = new Uint8Array(0x80000).fill(0xEA);

// ---- the clock.  A sequence: its bytes, and its cycles: m memory ($FFFx, the ROMs, RAM), v the VIA, r slot 0 (fast
// with J5), s any other port; > the cycle after which W7 is 1, < after which it's 0
function clock() {
  const file = path.join(GAL, 'CLK.jed');
  if (!fs.existsSync(file)) { console.log('no ' + file + ': the clock not checked (board/gal/build)'); return; }
  const cwd = process.cwd();
  process.chdir(GAL);
  const clk = require(path.join(GAL, 'jedsim.js')).g22v10seq('CLK.jed');
  process.chdir(cwd);
  const ADDR = { m: [1, 0], v: [0, 0], r: [0, 2], s: [0, 9] };
  // The ticks a run of cycles takes, from a cycle starting with the 3.58 MHz clock high (even) or low (odd)
  function ticks(cycles, odd, w7, vfast) {
    const inp = (k, w) => { const [niou, p] = ADDR[k]; return { 1: 1, 2: niou, 3: p >> 3 & 1, 4: p >> 2 & 1, 5: p >> 1 & 1, 6: p & 1, 7: w, 8: 1, 9: 1 - vfast, 10: 0, 11: 0, 13: 0, 14: 0 }; };
    let q = Object.fromEntries(clk.regs.map(p => [p, 0])), t = 0;
    const cycle = (k, w, after) => {                            // (To PHI2's fall; W7 written: through its latch, as PHI2 is high)
      for (let up = false; ;) {
        const high = clk.pins(q, inp(k, w))[23] === 1;
        if (high) { up = true; w = after; } else if (up) return;
        q = clk.clock(q, inp(k, w)); t++;
        if (up && clk.pins(q, inp(k, w))[23] === 0) return;
      }
    };
    for (let i = 0; i < 8; i++) cycle('m', w7, w7);
    for (let i = 0; !w7 && clk.pins(q, inp('m', 0))[21] !== (odd ? 0 : 1); i++) { if (i > 4) throw new Error('U29: no such start'); cycle('m', 0, 0); }
    t = 0;
    let w = w7;
    for (const c of cycles.match(/[mvrs][<>]?/g)) { const n = c[1] === '>' ? 1 : c[1] === '<' ? 0 : w; cycle(c[0], w, n); w = n; }
    return t;
  }
  const SEQ = [
    ['nop; lda #; nop', [0xEA, 0xA9, 1, 0xEA], 'mmmmmm'],
    ['lda VIA', [0xAD, 0x04, 0xFF], 'mmmv'], ['sta VIA', [0x8D, 0x03, 0xFF], 'mmmv'], ['inc VIA', [0xEE, 0x03, 0xFF], 'mmmvmv'],
    ['lda slot 0', [0xAD, 0x20, 0xFF], 'mmmr'], ['sta slot 0 twice', [0x8D, 0x3F, 0xFF, 0x8D, 0x20, 0xFF], 'mmmrmmmr'],
    ['lda ACIA', [0xAD, 0x12, 0xFF], 'mmms'], ['lda YM', [0xAD, 0x41, 0xFF], 'mmms'], ['sta slot 5', [0x8D, 0xEF, 0xFF], 'mmms'],
    ['nop; lda; lda', [0xEA, 0xAD, 0x50, 0xFF, 0xAD, 0x51, 0xFF], 'mmmmmsmmms'], ['lda; nop; nop; nop; sta', [0xAD, 0x50, 0xFF, 0xEA, 0xEA, 0xEA, 0x8D, 0x50, 0xFF], 'mmmsmmmmmmmmms'],
    ['inc slot', [0xEE, 0x50, 0xFF], 'mmmsms'], ['tsb slot', [0x0C, 0x50, 0xFF], 'mmmsms'], ['lda slot,x', [0xA2, 0, 0xBD, 0x50, 0xFF], 'mmmmms'],
    ['sta W: slow', [0xA9, 0x81, 0x8D, 0xF3, 0xFF, 0xEA, 0xEA, 0xA9, 1], 'mmmmmm>mmmmmm'],
    ['slow: every port', [0xA9, 0x81, 0x8D, 0xF3, 0xFF, 0xAD, 0x50, 0xFF, 0xEA, 0xAD, 0x04, 0xFF, 0xAD, 0x20, 0xFF], 'mmmmmm>mmmsmmmmmvmmmr'],
    ['slow, then fast', [0xA9, 0x81, 0x8D, 0xF3, 0xFF, 0xA9, 0x01, 0x8D, 0xF3, 0xFF, 0xEA, 0xAD, 0x50, 0xFF, 0xEA], 'mmmmmm>mmmmmm<mmmmmsmm'],
  ];
  const osrom = new Uint8Array(0x20000).fill(0xEA);
  for (const j5 of [true, false]) for (const [name, code, cycles] of SEQ) for (const odd of [0, 1]) {
    const m = createMachine({ board: '2.0A', osrom, pagedrom: PROM, seed: 1, core: 'js', trace: 0, j5 });
    m.cpu.PC = 0x1000; m.cpu.P = 0x34; m.cpu.slow = false;
    m.taskRam[m.T].set([...code, 0xDB], 0x1000);
    m.cpu.cyc = 1000 + odd;
    while (m.cpu.PC < 0x1000 + code.length) m.cpu.step(() => 0);
    ok('the clock: ' + name + (odd ? ', from an odd count' : ', from an even count') + (j5 ? '' : ', no J5') + ': ticks', 2 * (m.cpu.cyc - 1000 - odd), ticks(cycles, odd, 0, j5 ? 1 : 0));
  }
}

// ---- the map
function map() {
  for (const size of [0x20000, 0x40000, 0x80000]) for (const core of ['js', 'wasm']) {
    const pages = size / 0x1000, osrom = new Uint8Array(size);
    for (let p = 0; p < pages; p++) osrom.fill(p, p * 0x1000, (p + 1) * 0x1000);
    // (A program in RAM: for W = 127 to 0: W, then $E123, $F123, $FFFC at $2000, $2100, $2200 + W; $FFF4 and $FFF5)
    const code = [0xA2, 0x7F, 0x8E, 0xF3, 0xFF, 0xAD, 0x23, 0xE1, 0x9D, 0, 0x20, 0xAD, 0x23, 0xF1, 0x9D, 0, 0x21, 0xAD, 0xFC, 0xFF, 0x9D, 0, 0x22, 0xCA, 0x10, 0xE8,
      0xAD, 0xF4, 0xFF, 0x8D, 0, 0x23, 0xAD, 0xF5, 0xFF, 0x8D, 1, 0x23, 0xDB];
    const m = createMachine({ board: '2.0A', osrom, pagedrom: PROM, seed: 1, core, trace: 0, switches: 0xA5 });
    m.taskRam[m.T].set(code, 0x1000);
    m.cpu.PC = 0x1000;
    m.run(100000);
    const r = m.taskRam[m.T], what = 'the map: ' + size / 1024 + 'K, ' + core + ': ';
    ok(what + 'halted', /^STP/.test(m.cpu.halted), true);
    ok(what + '$E123 by W', [...r.subarray(0x2000, 0x2080)], [...Array(128).keys()].map(w => w % pages));
    ok(what + '$F123, $FFFC by W', [...r.subarray(0x2100, 0x2180), ...r.subarray(0x2200, 0x2280)].every(v => v === 0), true);
    ok(what + '$FFF4, $FFF5', [r[0x2300], r[0x2301]], [0xA5, 0xFF]);
  }
}

// ---- the time chip
function timeChip() {
  let now = 0;
  const S = 7159090, chip = t => createMcp7940n({ time: t, clock: 7.15909, now: () => now, rnd: () => 0x5A });
  const wr = (c, a, ...v) => { c.addr(0); return [a, ...v].map(x => c.put(x) !== false); };
  const rd = (c, a, n) => { c.addr(0); c.put(a); c.addr(1); return Array.from({ length: n }, () => c.get()); };
  const hex = l => l.map(v => v.toString(16).padStart(2, '0')).join(' ');
  let c = chip('unset');
  ok('time: a new chip', hex(rd(c, 0, 9)), '00 00 00 01 01 21 00 80 00');
  ok('time: its RAM', rd(c, 0x20, 1), [0x5A]);
  ok('time: an address past $5F', wr(c, 0x60), [false]);
  ok('time: $1F back to $00, $5F to $20', [wr(c, 0x5F, 1, 2).length, hex(rd(c, 0x5F, 2)), hex(rd(c, 0x1F, 2))], [3, '01 02', '00 00']);
  wr(c, 0, 0x00); wr(c, 1, 0x59, 0x23, 0x0F, 0x28, 0x02, 0x28, 0x00); wr(c, 0, 0xD8);
  ok('time: set, just started', hex(rd(c, 0, 7)), 'd8 59 23 0f 28 22 28');
  now += S / 1000 + 1;
  ok('time: OSCRUN a millisecond on', hex(rd(c, 3, 1)), '2f');
  now += 2 * S;
  ok('time: into the leap day, Saturday to Sunday', hex(rd(c, 0, 7)), '80 00 00 29 29 22 28');
  now += 86400 * S;
  ok('time: into March', hex(rd(c, 0, 7)), '80 00 00 2a 01 23 28');
  c.addr(0); c.put(0); c.addr(1);
  const first = c.get(); now += 5 * S;
  ok('time: a read is as it was when it began', hex([first, c.get(), c.get()]), '80 00 00');
  wr(c, 0, 0x05); now += 100 * S;
  ok('time: ST clear, stopped', hex(rd(c, 0, 4)), '05 00 00 0a');
  now = 0;
  c = chip(Date.UTC(2099, 11, 31, 23, 59, 59) / 1000);
  ok('time: kept by the battery', hex(rd(c, 0, 7)), 'd9 59 23 3d 31 12 99');
  now = S;
  ok('time: 99 to 00', hex(rd(c, 0, 7)), '80 00 00 3e 01 21 00');
  wr(c, 3, 0x0E);
  ok('time: RTCWKDAY written: PWRFAIL cleared', hex(rd(c, 3, 1)), '2e');
}

// ---- the SPI bus: the VIA's shift register and U47
function spiBus() {
  const SR = 10, ACR = 11, IFR = 13, IN = 0x48, OUT = 0x58, OFF = 0x40;
  const bus = glue => { const lines = [], s = createSpi([], [3]);   // (An echo device on 3: each byte back at the next)
    const v = createVia({ portB: p => { lines.push(p); s.portB(p); }, miso: s.miso, glue });
    v.write(2, 0x7F); v.write(0, 0x1F); v.write(0, 0x1D); lines.length = 0;   // (Its number and SCLK high, then selected: mode 3)
    return { v, lines, flag: () => { for (let n = 1; n < 40; n++) { v.tick(1); if (v.read(IFR) & 4) return n; } return 0; } }; };
  let { v, lines, flag } = bus(true);
  v.write(ACR, OUT); v.write(SR, 0x96); lines.length = 0;
  // (The flag's in the 17th cycle after the access, or the 20th: sure to be there in the one after)
  ok('spi: a byte out: its flag', flag(), 18);
  ok('spi: its bits, as SCLK rises', lines.filter((p, i) => p & 1 && !(lines[i - 1] & 1)).map(p => p >> 2 & 1), [1, 0, 0, 1, 0, 1, 1, 0]);
  ok('spi: SR gone round', v.read(SR), 0x96); v.tick(30);
  v.write(ACR, IN); v.read(SR);
  ok('spi: a byte in: its flag', flag(), 21);
  v.write(ACR, OFF);
  ok('spi: the byte the device had last', v.read(SR), 0x96);
  v.write(ACR, IN); v.read(SR); v.tick(24);
  ok('spi: MOSI high meanwhile ($FF sent)', v.read(SR), 0xFF);
  ok('spi: no access too soon', v.srEarly, 0);
  v.tick(20);
  v.read(SR);
  ok('spi: 20 cycles after the last, too soon', v.srEarly, 1);
  v.write(ACR, OFF); lines.length = 0; v.tick(40);
  ok('spi: off, port B alone', [lines.length, v.srLeft], [0, -1]);
  ({ v, lines, flag } = bus(false));
  v.write(ACR, OUT); v.write(SR, 0x96); lines.length = 0;
  ok('spi: 1.8D: a byte out: its flag, and nothing on the bus', [flag(), lines.length], [18, 0]);
  v.write(ACR, IN); v.read(SR); flag(); v.write(ACR, OFF);
  ok('spi: 1.8D: a byte in: CB2 floats high', v.read(SR), 0xFF);
  // U47's lines, by its fuse map: SCLK and MOSI for port B's bits, CB1, CB2 and ACR bit 4
  const cwd = process.cwd(); process.chdir(GAL);
  const jed = require(path.join(GAL, 'jedsim.js')).g22v10('SPI.jed'); process.chdir(cwd);
  const u47 = (sr, pb, cb1, cb2) => { const o = jed({ 1: 0, 2: 1, 3: 0, 4: 0, 5: 0, 6: 0, 7: 0, 8: 0, 9: 1, 10: pb & 1, 11: cb1, 13: 1, 14: cb2, 15: pb >> 2 & 1, 16: 1, 17: 1, 19: sr, 20: 1 });
    return o[23] | o[22] << 2; };
  for (const sr of [0, 1]) for (const cb2 of [0, 1]) for (const pb of [0, 1, 4, 5]) {
    ({ v, lines, flag } = bus(true));
    v.write(ACR, OUT); v.write(SR, cb2 ? 0xFF : 0); flag();     // (CB2 left at a level)
    v.write(ACR, sr ? OUT : IN); lines.length = 0;
    v.write(0, 0x18 | pb);
    ok('spi: U47, ' + [sr, cb2, pb], lines.pop() & 5, u47(sr, pb, 1, cb2));
    if (sr) v.write(SR, cb2 ? 0xFF : 0); else v.read(SR);
    lines.length = 0; v.tick(6);
    ok('spi: U47, CB1 low, ' + [sr, cb2, pb], lines[0] & 5, u47(sr, pb, 0, cb2));
  }
}

// ---- the cores, and random programs
// A BIOS ROM of random code: every opcode but STP (and WAI, but now and then), its absolute addresses often the I/O
// page's, $FFF0-$FFF3's, or near $F000 and the bank window; its zero page writes a few places; and a routine of its
// own for the time chip on the I2C bus, called now and then
function randomRom(r, board) {
  const rom = new Uint8Array(0x20000), LEN = new Uint8Array(256).fill(1);
  for (let o = 0; o < 256; o++) {
    const lo = o & 15, hi = o >> 4;
    if (lo === 1 || lo === 2 && (o === 0xA2 || hi % 2 || [0, 2, 4, 6, 8, 12, 14].includes(hi)) || lo >= 4 && lo <= 7) LEN[o] = 2;
    if (lo === 0 && (hi % 2 || [8, 10, 12, 14].includes(hi)) || lo === 9 && hi % 2 === 0) LEN[o] = 2;
    if (lo >= 12 || lo === 9 && hi % 2 || o === 0x20) LEN[o] = 3;
  }
  const page = board === '2.0A' ? 0x1000 : 0x2000, W = 0xFFF3;
  const addr = () => { const k = r(16);
    return k < 4 ? 0xFF00 + r(0xF0) : k < 5 ? 0xFFF0 + r(6) : k < 6 ? 0xFF00 + r(16) : k < 7 ? 0xFF10 + r(4) : k < 9 ? 0x8000 + r(0x2000) :
      k < 10 ? 0xEFF0 + r(32) : k < 11 ? 0xA000 + r(0x4000) : k < 12 ? 0xFE00 + r(0xF0) : 0x200 + r(0x7C00); };
  for (let at = 0; at < rom.length;) {
    if (r(24) === 0) {                                          // (W: a page, slow mode or not)
      rom.set([0xA9, r(4) ? r(128) | (r(2) << 7) : r(256), 0x8D, W & 255, W >> 8].slice(0, rom.length - at), at); at += 5; continue;
    }
    if (r(20) === 0) { rom.set([0x20, 0x00, 0xF8].slice(0, rom.length - at), at); at += 3; continue; }   // (jsr the I2C routine)
    let o = r(256);
    while (o === 0xDB || o === 0xCB && r(4) || [0x00, 0x40, 0x60, 0x6C, 0x7C].includes(o) && r(3)) o = r(256);
    rom[at] = o;
    if (LEN[o] === 2) rom[at + 1] = r(3) ? r(256) : r(8);
    if (LEN[o] === 3) {
      const a = o === 0x4C || o === 0x20 ? (r(3) ? 0xE000 + r(0x1E00) : 0xA000 + r(0x4000)) : (o & 15) === 15 ? r(65536) : addr();
      rom[at + 1] = a & 255; if (at + 2 < rom.length) rom[at + 2] = a >> 8;
    }
    at += LEN[o];
  }
  // The I2C routine, $F800: start, $DE, the address, two bytes; start, $DF, three bytes read; stop.  (PA0 SCL, PA1 SDA:
  // low by DDRA's bit, A = the DDR's; ORA's two bits 0)
  const c = [], put = (...b) => c.push(...b);
  const ddr = v => put(0xA9, v, 0x8D, 0x03, 0xFF);              // lda #v; sta DDRA
  const start = () => { ddr(0); ddr(2); ddr(3); }, stop = () => { ddr(3); ddr(2); ddr(0); };
  const bit = b => { const d = b ? 0 : 2; ddr(d | 1); ddr(d); ddr(d | 1); };
  const byte = v => { for (let i = 7; i >= 0; i--) bit(v >> i & 1); ddr(1); ddr(0); put(0xAD, 0x01, 0xFF, 0x9D, 0x00, 0x30); ddr(1); };
  put(0x48, 0x08, 0x78, 0xA9, 0, 0x8D, 0x01, 0xFF); start(); byte(0xDE); byte(r(2) ? 0 : r(0x62)); byte(r(256)); byte(r(256)); start(); byte(0xDF);
  for (let i = 0; i < 2; i++) { for (let k = 0; k < 8; k++) { ddr(0); put(0xAD, 0x01, 0xFF, 0x4A, 0x4A, 0x2E, 0x00, 0x30); ddr(1); } bit(i); }
  stop();
  // The SPI bus's: a device selected, a byte out and one in by the shift register, its accesses sometimes too soon
  const at = (v, a) => put(0xA9, v, 0x8D, a, 0xFF), wait = n => { for (let i = 0; i < n; i++) put(0xEA); };
  const dev = r(16) << 3 & 0x78;
  at(0x7F, 2); at(dev | 7, 0); at(dev | (r(4) ? 5 : 4), 0); at(0x58, 11); at(r(256), 10); wait(r(3) ? 12 : r(10));
  at(0x48, 11); put(0xAD, 0x0A, 0xFF); wait(r(3) ? 12 : r(12)); put(0xAD, 0x0A, 0xFF, 0x8D, 0x01, 0x30); wait(12); at(0x40, 11); put(0xAD, 0x0A, 0xFF, 0x8D, 0x02, 0x30);
  at(dev | 7, 0);
  put(0x28, 0x68, 0x60);
  for (let p = 0; p < rom.length; p += page) {
    if (board === '1.8D') { rom.set(c, p + 0x1800); rom.set([0, 0xF0, 0, 0xF0], p + 0x1FFA); }   // (All in each page, the vectors)
    else if (p === 0) { rom.set(c, 0x800); rom.set([0, 0xF0, 0, 0xF0], 0xFFA); }
  }
  if (c.length > 0x6F0) throw new Error('the I2C routine: ' + c.length + ' bytes');
  return rom;
}
const LIMIT = 300000;
function machineOf(board, seed, osrom, core) {
  const r = rng(seed * 77 + 5);
  const opt = { board, osrom, pagedrom: randomProm, seed, core, trace: 0, aciaLine: 1, stuckIrq: -1, sharedU: 16, clock: board === '2.0A' ? 7.15909 : 3.579545, i2c: { 0x50: 256 },
    modules: [1, 3, 15][seed % 3], input: 'the quick brown fox', acia: seed & 1 ? 'wdc' : 'rockwell', spiEcho: [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15], vera: seed % 4 === 0,
    rtc: seed % 5 === 0 ? undefined : Date.UTC(2027, r(12), 1 + r(28), r(24), r(60), r(60)) / 1000 };
  if (board === '2.0A') Object.assign(opt, { switches: r(256), j5: r(4) !== 0 });
  return opt;
}
const randomProm = (() => { const r = rng(99), p = new Uint8Array(0x80000); for (let i = 0; i < p.length; i++) { p[i] = r(256); if (p[i] === 0xDB) p[i] = 0xEA; } return p; })();
const devices = m => ({ out: m.out, ier: m.via.ier, pcr: m.via.r ? m.via.r[12] : 0, sr: m.via.r ? m.via.r[10] : 0, ym: [...m.ym.regs], overruns: m.acia.overruns, stats: m.i2c.stats, cycles: m.cpu.cyc, halted: m.cpu.halted });
const same = (a, b) => Object.keys(a).filter(k => JSON.stringify(a[k]) !== JSON.stringify(b[k]));
function cores() {
  let slow = 0, cyc = 0;
  for (const board of ['2.0A', '1.8D']) for (let k = 0; k < RUNS; k++) {
    const seed = SEED + k, osrom = randomRom(rng(seed), board), ms = ['js', 'wasm'].map(core => createMachine(machineOf(board, seed, osrom, core)));
    const state = m => ({ A: m.cpu.A, X: m.cpu.X, Y: m.cpu.Y, S: m.cpu.S, P: m.cpu.P, PC: m.cpu.PC, waiting: m.cpu.waiting, slow: m.cpu.slow, T: m.T, U: m.U, V: m.V, W: m.W,
      ram: m.taskRam.map(x => Buffer.from(x).toString('latin1')).join(''), rtc: m.rtc ? m.rtc.regs() : 0, ...devices(m) });
    for (let to = 1000; to <= LIMIT; to = to < 20000 ? to + 1000 : to + 20000) {
      ms.forEach(m => m.run(to));
      const [a, b] = ms.map(state), d = same(a, b);
      slow += a.slow ? 1 : 0;
      ok('the cores: ' + board + ', seed ' + seed + ', to cycle ' + to + ': the same', d.map(x => x + (x === 'ram' ? '' : ' ' + JSON.stringify(a[x]).slice(0, 60) + ' / ' + JSON.stringify(b[x]).slice(0, 60))), []);
      if (d.length || a.halted) break;
    }
    cyc += ms[0].cpu.cyc;
  }
  console.log('the cores: ' + 2 * RUNS + ' random programs, ' + (cyc / 1e6).toFixed(1) + 'M cycles, seen in slow mode ' + slow + ' times');
}

// ---- danlang's
function firstIo(m, limit) {
  const io = a => (a & 0xFFFF) >= 0xFEFD && (a & 0xFFFF) < 0xFFF0, step = m.cpu.step;
  let at = 0;
  m.cpu.step = vector => {
    const pc = m.cpu.PC, op = io(pc) ? -1 : m.rd(pc);
    if (!at && (op < 0 || (op === 0x6C || op === 0x7C) && io((m.rd(pc + 1) | m.rd(pc + 2) << 8) + (op === 0x7C ? m.cpu.X : 0)))) at = m.cpu.cyc;
    step(vector);
  };
  while (!at && m.cpu.cyc < limit && !m.cpu.halted) m.run(Math.min(limit, m.cpu.cyc + 2000));
  return at || limit + 100;
}
async function danlang() {
  const its = path.join(BASE, '..', 'hydra-os', 'sim', 'dl', 'bridge.js');   // (The danlang emulator is HydraOS's)
  if (!fs.existsSync(its)) { console.error('boardcheck: --dl needs HydraOS beside the base (hydra-os/sim/dl)'); process.exit(1); }
  const bridge = require(its), jobs = [], dir = path.join(BASE, '..', 'hydra-os', 'obj', 'dl', 'boardcheck');
  fs.mkdirSync(dir, { recursive: true });
  for (const board of ['2.0A', '1.8D']) for (let k = 0; k < Math.min(RUNS, 12); k++) jobs.push([board, SEED + k]);
  const one = async ([board, seed]) => {
    const osrom = randomRom(rng(seed), board), opt = machineOf(board, seed, osrom, 'js'), bios = path.join(dir, board + '-' + seed + '.bin');
    fs.writeFileSync(bios, osrom);
    // (To 40,000 cycles, or before it runs code in the I/O page, or jumps through it: danlang reads that at other times)
    const j = createMachine(Object.assign({}, opt)), at = firstIo(createMachine(Object.assign({}, opt)), 40000), cycles = Math.max(500, at - 100);
    while (j.cpu.cyc < cycles && !j.cpu.halted) j.run(Math.min(cycles, j.cpu.cyc + 200000));
    const machine = Object.assign({}, opt, { bios });
    delete machine.osrom; delete machine.pagedrom;
    const { m } = await bridge.runDl({ name: 'boardcheck-' + board + '-' + seed, cycles, expect: ['\x01never\x01'] }, machine, { seed },
      { image: Buffer.from(randomProm), marks: [], bootDone: undefined, peer: null });
    const a = devices(j), b = devices(m);
    a.halted = !!a.halted; b.halted = !!b.halted;
    a.rtc = j.rtc ? j.rtc.regs() : 0; b.rtc = m.rtc ? m.rtc.regs() : 0;
    ok('danlang: ' + board + ', seed ' + seed + ': the same', same(a, b).map(x => x + ' ' + JSON.stringify(a[x]).slice(0, 90) + ' / ' + JSON.stringify(b[x]).slice(0, 90)), []);
  };
  const next = async () => { while (jobs.length) await one(jobs.shift()); };
  const n = jobs.length;
  await Promise.all(Array.from({ length: Math.min(8, os.cpus().length) }, next));
  console.log('danlang: ' + n + ' random programs');
}

if (require.main !== module) module.exports = { randomRom, machineOf, rng, devices };
else (async () => {
  clock(); map(); timeChip(); spiBus(); cores();
  if (DL) await danlang();
  console.log(bad ? bad + ' of ' + checks + ' checks failed' : 'all ' + checks + ' checks passed');
  process.exit(bad ? 1 : 0);
})();
