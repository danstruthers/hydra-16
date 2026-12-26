// via.js - the 65C22 VIA (port 0, IRQ line 0): timer 1 (one-shot or free-running, IFR/IER: the scheduler's tick),
// timer 2 (one-shot), the shift register (modes 1, 2, 5 and 6: a bit at a time, as its clock rises), port B (the SPI
// bus: env.portB(v) is told its lines, env.miso() gives PB7; with env.glue, a 2.0A board's, they go through U47
// (board/gal/spi.pld): SCLK is PB0 and CB1 together, and MOSI is CB2 while ACR bit 4 is set (shifting out), PB2
// otherwise; CB2 has MISO as it shifts in.  A 1.8D's are PB0 and PB2, its CB1 and CB2 not brought out), port A's inputs (env.portAIn: their levels, the I2C pull-ups' FF if none given; with
// env.i2c, an I2C bus on PA0 and PA1 (i2c.js): told the lines the port drives low after each write to it or its DDR,
// and their levels read back),
// CA1 (env's v.ca1(level): its active edge, PCR bit 0, sets IFR bit 1; reading or writing ORA with the handshake,
// register 1, clears CA1's and CA2's flags, as the chip does); the other registers are plain storage.
'use strict';

function createVia(env) {
  const v = {
    r: new Uint8Array(16),
    t1: 0xFFFF, t1Latch: 0xFFFF, t1On: false, ifr: 0, ier: 0,
    t2: 0xFFFF, t2LatchL: 0xFF, t2On: false,
    // The shift register: shifting (cycles until its 8 bits are done: its IFR flag), or -1; the shift's mode, its
    // length and its bits done.  Mode 4 (free-running) and modes 3 and 7 (CB1's clock) shift nothing and never finish.
    // srEarly: how often SR or the ACR was touched before a shift had finished, which a driver mustn't
    srLeft: -1, srMode: 0, srTime: 0, srBit: 0, srEarly: 0,
  };
  let cb1 = 1, cb2 = 1;                                       // CB1 (high but in a shift's clock), CB2 as the VIA drives it
  const r = v.r;
  const portB = () => {
    let p = (r[0] & r[2]) | (~r[2] & 0x7F);
    if (env.glue) { if (!cb1) p &= ~1; if (r[0x0B] & 0x10) p = (p & ~4) | (cb2 << 2); }
    env.portB(p);
  };
  const pinsA = () => {
    const p = env.portAIn === undefined ? 0xFF : env.portAIn;
    if (!env.i2c) return p;
    const l = env.i2c.levels();
    return (p & ~3) | l.scl | (l.sda << 1);
  };
  const portA = () => {                                        // (A pin low: an output at 0)
    if (!env.i2c) return;
    const low = r[3] & ~r[1];
    env.i2c.bus(low & 1 ? 0 : 1, low & 2 ? 0 : 1);
  };
  let ca1Level = 1;
  v.ca1 = level => {                                          // CA1's input changed: its active edge sets the flag
    if (level === ca1Level) return;
    ca1Level = level;
    if (level === (r[0x0C] & 1)) v.ifr |= 0x02;
  };
  // A shift register access: it clears the flag, and starts 8 shifts.  The W65C22's datasheet (figures 2-7 and 2-11):
  // under PHI2, CB1 rises 3.5 cycles after the access, shifting in, and 2.5, shifting out, then every 2; the flag's
  // set 19.5 and 16.5 after it.  So the next access may come 21 cycles after this one, or 18
  function srStart() {
    const m = (r[0x0B] >> 2) & 7;
    if (v.srLeft >= 0) v.srEarly++;
    v.ifr &= ~0x04;
    v.srLeft = v.srTime = m === 2 ? 20 : m === 6 ? 17 : m === 1 || m === 5 ? 16 * (v.t2LatchL + 2) : -1;
    v.srMode = m; v.srBit = 0;
  }
  const srRise = i => v.srMode === 2 ? 4 + 2 * i : v.srMode === 6 ? 3 + 2 * i : 2 * (i + 1) * (v.srTime / 16);
  // The bits whose clock has risen by now, each: CB1 low (a bit out on CB2, SR's top one, which goes round to its
  // bottom), CB1 high (the device samples; a bit in, from CB2)
  function srShift() {
    const gone = v.srTime - v.srLeft;
    for (; v.srBit < 8 && srRise(v.srBit) <= gone; v.srBit++) {
      const out = v.srMode & 4;
      if (out) cb2 = r[0x0A] >> 7;
      if (env.glue) { cb1 = 0; portB(); cb1 = 1; portB(); }
      r[0x0A] = (r[0x0A] << 1) | (out ? cb2 : env.glue ? env.miso() : 1);
    }
  }
  v.read = n => {
    if (n === 0) { const ddr = r[2], pins = 0x7F | (env.miso() << 7); return (r[0] & ddr) | (pins & ~ddr); }
    if (n === 1 || n === 0x0F) {                              // Port A: its outputs, and its inputs' levels
      if (n === 1) v.ifr &= ~0x03;
      return (r[1] & r[3]) | (pinsA() & ~r[3] & 0xFF);
    }
    if (n === 0x0A) { srStart(); return r[0x0A]; }
    if (n === 4) { v.ifr &= ~0x40; return v.t1 & 0xFF; }     // T1C-L: clears the T1 flag
    if (n === 5) return v.t1 >> 8;
    if (n === 8) { v.ifr &= ~0x20; return v.t2 & 0xFF; }     // T2C-L: clears the T2 flag
    if (n === 9) return (v.t2 >> 8) & 0xFF;
    if (n === 6) return v.t1Latch & 0xFF;
    if (n === 7) return v.t1Latch >> 8;
    if (n === 0x0D) return v.ifr | ((v.ifr & v.ier & 0x7F) ? 0x80 : 0);
    if (n === 0x0E) return v.ier | 0x80;
    return r[n];
  };
  v.write = (n, b) => {
    if (n === 4 || n === 6) v.t1Latch = (v.t1Latch & 0xFF00) | b;
    else if (n === 5) { v.t1Latch = (v.t1Latch & 0xFF) | (b << 8); v.t1 = v.t1Latch; v.t1On = true; v.ifr &= ~0x40; }
    else if (n === 7) { v.t1Latch = (v.t1Latch & 0xFF) | (b << 8); v.ifr &= ~0x40; }
    else if (n === 8) v.t2LatchL = b;
    else if (n === 9) { v.t2 = (b << 8) | v.t2LatchL; v.t2On = true; v.ifr &= ~0x20; }   // Load and start
    else if (n === 0x0D) v.ifr &= ~(b & 0x7F);
    else if (n === 0x0E) { if (b & 0x80) v.ier |= b & 0x7F; else v.ier &= ~(b & 0x7F); }
    else if (n === 0x0A) { r[0x0A] = b; srStart(); }
    else if (n === 0x0F) { r[1] = b; portA(); }
    else if (n === 1) { r[1] = b; v.ifr &= ~0x03; portA(); }
    else if (n === 0x0B) {
      if (v.srLeft >= 0) v.srEarly++;
      r[0x0B] = b;
      if (!(b & 0x1C)) v.srLeft = -1;
      if (env.glue) portB();                                  // (U47's copy of bit 4)
    }
    else { r[n] = b; if (n === 0 || n === 2) portB(); if (n === 3) portA(); }
  };
  v.tick = d => {                                            // (d can span several T1 periods: a WAI skipped ahead)
    if (v.srLeft >= 0) { v.srLeft -= d; srShift(); if (v.srLeft < 0) v.ifr |= 0x04; }
    if (v.t2On) { v.t2 -= d; if (v.t2 < 0) { v.ifr |= 0x20; v.t2On = false; v.t2 &= 0xFFFF; } }
    if (!v.t1On) return;
    v.t1 -= d;
    while (v.t1 < 0) {
      v.ifr |= 0x40;
      if (r[0x0B] & 0x40) v.t1 += v.t1Latch + 2; else { v.t1 = 0xFFFF; v.t1On = false; }
    }
  };
  v.irqActive = () => !!(v.ifr & v.ier & 0x7F);
  v.nextEvent = () => {
    let n = Infinity;
    if (v.t1On) n = Math.min(n, v.t1 + 1);
    if (v.t2On) n = Math.min(n, v.t2 + 1);
    if (v.srLeft >= 0) n = Math.min(n, v.srLeft + 1);
    return n;
  };
  v.reset = () => { r.fill(0); v.ifr = 0; v.ier = 0; v.t1On = false; v.t2On = false; v.srLeft = -1; cb1 = cb2 = 1; portB(); };   // (Port B: all inputs)
  // Its state, and put back (machine.js's snapshot): the registers, the timers, CA1's, CB1's and CB2's levels (what's on its
  // ports, theirs)
  const F = ['t1', 't1Latch', 't1On', 'ifr', 'ier', 't2', 't2LatchL', 't2On', 'srLeft', 'srMode', 'srTime', 'srBit', 'srEarly'];
  v.state = () => { const s = { r: r.slice(), ca1Level, cb1, cb2 }; for (const k of F) s[k] = v[k]; return s; };
  v.restore = s => { r.set(s.r); for (const k of F) v[k] = s[k]; ca1Level = s.ca1Level; cb1 = s.cb1; cb2 = s.cb2; };
  return v;
}

module.exports = { createVia };
