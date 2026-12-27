// mcp7940n.js - the time chip: an MCP7940N on the I2C bus at $6F, a device of i2c.js's (a 2.0A board's U22; on a
// 1.8D's bus if opt.rtc is given: machine.js).  Its registers,
// $00-$1F: the time ($00-$06: seconds with ST in bit 7, minutes, hours, the day of the week with OSCRUN, PWRFAIL and
// VBATEN, the date, the month with LPYR, the year; BCD), CONTROL ($07), OSCTRIM ($08), the alarms ($0A-$16) and the
// power-fail times ($18-$1F); and 64 bytes of RAM, $20-$5F.
//   A write's first byte sets the address (one past $5F isn't acknowledged), the rest are written from it on; a read
// gives bytes from it on, the time's as it was when the read began.  The address goes from $1F back to $00, and from $5F
// to $20.  The time counts while ST is set (its oscillator runs); OSCRUN follows ST a millisecond later (32 cycles of
// the crystal).  A date it can't be carries as the calendar does; the chip's datasheet doesn't say what it does.
//   Not modelled: 12-hour time (bit 6 of the hours reads 0), the alarms' matches and the MFP pin, OSCTRIM's effect, and
// the power-fail times (0: only PWRFAIL).
//
// createMcp7940n({ time, clock, now, rnd }): time is seconds since 1970 (UTC fields; day 1 = Sunday), or 'now' (this
// computer's local time): the battery kept it as the power was off, so VBATEN and PWRFAIL are set; 'stopped' (the
// same, at 2000-01-01, its oscillator off); or 'unset' (a new chip, never set: 2000-01-01, day 1, and junk in its RAM,
// rnd's).  now() gives the CPU's cycle count.  regs(): the time's registers and CONTROL, as they are;
// trim(): OSCTRIM.
'use strict';

const bcd = n => ((n / 10) | 0) << 4 | n % 10, unbcd = b => (b >> 4) * 10 + (b & 15);
const MASKS = [0x7F, 0x7F, 0x3F, 0x07, 0x3F, 0x1F, 0xFF];     // The time's bits in each register

function createMcp7940n(env) {
  const cps = Math.round(env.clock * 1e6), startUp = Math.round(cps / 1000), now = env.now;
  const c = { t: [0, 0, 0, 1, 1, 1, 0], at: 0, osc: false, oscAt: -Infinity, bat: false, fail: false,   // (t: the time at cycle at)
    mem: new Uint8Array(0x60), ptr: 0, first: false, held: null };
  c.mem[7] = 0x80;
  // The time from seconds since 1970, day of the week wk (1-7)
  function set(s, wk) {
    const d = new Date(s * 1000);
    c.t = [bcd(d.getUTCSeconds()), bcd(d.getUTCMinutes()), bcd(d.getUTCHours()), wk, bcd(d.getUTCDate()), bcd(d.getUTCMonth() + 1), bcd(d.getUTCFullYear() % 100)];
  }
  const time = env.time;
  if (time === 'unset') for (let i = 0x20; i < 0x60; i++) c.mem[i] = env.rnd(256);
  else {
    const d = new Date();                                     // (now: this computer's local time, as the clock's fields)
    const s = typeof time === 'number' ? time : time === 'now' ? Date.UTC(d.getFullYear(), d.getMonth(), d.getDate(),
      d.getHours(), d.getMinutes(), d.getSeconds()) / 1000 : Date.UTC(2000, 0, 1) / 1000;
    set(s, (Math.floor(s / 86400) + 4) % 7 + 1);              // (1970-01-01 was a Thursday, day 5)
    c.osc = time !== 'stopped'; c.bat = c.fail = true;
  }
  // The time carried on to now: whole seconds, the rest left to come
  function tick() {
    const n = c.osc ? Math.floor((now() - c.at) / cps) : 0;
    if (n <= 0) return;
    const t = c.t.map(unbcd), day0 = Date.UTC(2000 + t[6], Math.max(1, t[5]) - 1, Math.max(1, t[4])) / 1000;
    const s = day0 + t[2] * 3600 + t[1] * 60 + t[0] + n;
    c.at += n * cps;
    set(s, (c.t[3] + 6 + Math.floor((s - day0) / 86400)) % 7 + 1);
  }
  const oscRun = () => (now() - c.oscAt >= startUp ? c.osc : !c.osc);
  c.regs = () => {
    tick();
    const t = c.t;
    return [(c.osc ? 0x80 : 0) | t[0], t[1], t[2], (oscRun() ? 0x20 : 0) | (c.fail ? 0x10 : 0) | (c.bat ? 0x08 : 0) | t[3], t[4],
      (unbcd(t[6]) % 4 === 0 ? 0x20 : 0) | t[5], t[6], c.mem[7]];
  };
  c.trim = () => c.mem[8];
  function write(r, v) {
    if (r > 6) { if (r !== 9 && (r < 0x17 || r > 0x1F)) c.mem[r] = v; return; }
    tick();
    c.t[r] = v & MASKS[r];
    if (r === 3) { c.bat = (v & 8) !== 0; c.fail = false; }
    if (r === 0) {                                              // The seconds: a whole second from now, and ST
      const on = v >= 0x80;
      c.at = now();
      if (on !== c.osc) { c.osc = on; c.oscAt = c.at; }
    }
  }
  const next = () => { c.ptr = c.ptr === 0x1F ? 0 : c.ptr === 0x5F ? 0x20 : c.ptr + 1; };
  c.addr = rw => { if (rw) c.held = c.regs(); else c.first = true; return true; };
  c.put = v => {
    if (c.first) { if (v > 0x5F) return false; c.ptr = v; c.first = false; return true; }
    write(c.ptr, v); next();
    return true;
  };
  c.get = () => {
    const v = c.ptr < 7 ? c.held[c.ptr] : c.mem[c.ptr];
    next();
    if (c.ptr === 0) c.held = c.regs();
    return v;
  };
  // Its state, and put back (machine.js's snapshot)
  const F = ['at', 'osc', 'oscAt', 'bat', 'fail', 'ptr', 'first'];
  c.state = () => { const s = { t: c.t.slice(), mem: c.mem.slice(), held: c.held && c.held.slice() }; for (const k of F) s[k] = c[k]; return s; };
  c.restore = s => { c.t = s.t.slice(); c.mem.set(s.mem); c.held = s.held && s.held.slice(); for (const k of F) c[k] = s[k]; };
  return c;
}

module.exports = { createMcp7940n };
