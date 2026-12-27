// acia.js - the 65C51 ACIA (port 1): Rockwell R65C51 (TDRE status and the TX interrupt) or WDC W65C51N (its bug:
// TDRE always reads 1, no TX interrupt; a byte written while one is still being sent waits in its TDR, and one
// written over that is lost, as on the chip: txLost counts them).  Either chip counts a byte written while one is
// still being sent (overruns: the Rockwell model has no TDR of its own, so its driver keeps a gap).  A character takes the time its baud rate, word length, parity and stop bits give, from
// its clock (1.790 MHz; a 2.0A board's 1.8432: env.crystal).  What it sends goes to env.onTx; what it receives comes from its input queue (keys, and
// '\u0100': wait 2M cycles before the next one; '\u0104': the same, but 2M of the CPU's on either board (work done, not time
// gone: a scene's line typed as the program is part way through); '\u0101': wait for a prompt, the output (grown since) ending with
// one of the system's (env.prompts, a list of strings: "> " alone, the base's monitor's, if it's not given; HydraOS's:
// hydra-os/sim/lib/prompts.js), and quiet for a while; '\u0102' to '\u0103': typed at the keyboard instead, env.keyboard's (the input
// controller's: smc.js), a key every KBD_DELAY cycles), a key every 20000 cycles from cycle 200000 (a 1.8D board's cycles: twice as many on a 2.0A, whose
// clock is twice as fast, so the typist and its waits keep the same time on both: env.clock), or as fast as the line goes (env.paste: then a byte
// arriving while the last is unread is lost, as on the chip).  send(bytes): what the PC sends on its own (a /pc reply: hydrasim.js
// --pc-dir), back to back at the line's rate, ahead of the keys (a byte arriving while the last is unread is lost, and counted).
//   The terminal's flow control (env.flow: 'xon' unless it's 'none'): it honours the XOFF and XON the Hydra sends
// (serial.inc's: HydraOS's console, x1).  They aren't shown, nor passed on (env.onTx); an XOFF heard (its character's
// time over) holds the keys back, after env.flowLag more (2: what a terminal has on its way out), till an XON.  The
// PC's own bytes (send: /pc's replies) and the keyboard's keys aren't held.  With 'none' the terminal knows nothing
// of them: they come out with the rest, as bytes a terminal doesn't show, and the keys go on.
'use strict';

const XON = 0x11, XOFF = 0x13;
const PROMPT_LAG = +(typeof process === 'object' && process.env.SIM_PROMPT_LAG || 0);   // (A line's first key this many cycles later after its prompt: the
                                                           //   phase of a line against the background's work, games/dq0/tools/lineprof.js's sweeps)

// The rates (the control register's low 4 bits: 0 = the external clock / 16), named for 1.8432 MHz.  The ACIA's
// clock (SER_CLK) on a 1.8D board is the 14.318 MHz crystal / 8, 1.790 MHz, so every rate is 2.9% slow, as on the
// board; a 2.0A's is a crystal of its own, 1.8432 MHz (env.crystal), so they're exact
const RATES = [1843200 / 16, 50, 75, 109.92, 134.58, 150, 300, 600, 1200, 1800, 2400, 3600, 4800, 7200, 9600, 19200];

const PROMPTS = ['> '];                                       // (The base's: the monitor's, the hardware test's)

const KBD_DELAY = 150000;                                    // (A key at the keyboard: 24 a second; the SMC holds 15 codes)

function createAcia(env) {
  const wdc = !!env.wdc, paste = !!env.paste, clock = env.clock;
  const mult = Math.max(1, Math.round(clock / 3.579545));     // (The typist's cycles, against a 1.8D board's)
  const KEY = 20000 * mult, KBD = (env.kbdDelay || KBD_DELAY) * mult, WAIT = 2000000 * mult;
  const ACIA_BAUD = RATES.map(r => r * (env.crystal || 14318180 / 8) / 1843200);
  const flow = env.flow !== 'none', flowLag = env.flowLag === undefined ? 2 : env.flowLag;
  const a = {
    cmd: 0, ctrl: 0, tdre: 1, txTimer: 0, txHold: null, txLost: 0, irq: 0, rdrf: 0, rx: 0, ovr: 0, overruns: 0,
    // The line's idle time between characters sent: when the last one ended, and the shortest gap (in bits, at
    // the rate of the character after it; 0 = back to back or overlapping), counted once 8 have gone at the rate
    // last set
    txEnd: -Infinity, txSent: 0, gapMin: Infinity,
    rxQueue: [...(env.input || '')], rxDelay: 200000 * mult, rxLost: 0, typedAt: -1, typedLast: -1, wdc, kbd: false,
    pcQueue: [], pcDelay: 0, pcLost: 0,                       // (What the PC sends on its own: send)
    held: false, lag: 0, flowByte: 0, xoffs: 0, xons: 0,      // (Flow control: the keys held, those still to come, the byte going, counts)
    sent: 0, tail: '', sentAt: 0, promptFrom: -1,             // (Bytes sent, the last few, when: for a wait for a prompt)
    rxAt: 0, rxLat: { min: Infinity, max: 0, sum: 0, n: 0 },  // (Each byte received: the cycles till the CPU read it)
  };
  // A prompt: sent since the wait began, and nothing after it for PROMPT_QUIET cycles (lines typed ahead are still
  // running until the output goes quiet)
  const PROMPT_QUIET = 300000 * mult;
  const prompts = env.prompts || PROMPTS, TAIL = Math.max(...prompts.map(p => p.length));
  const atPrompt = () => a.sent > a.promptFrom && prompts.some(p => a.tail.endsWith(p));
  const prompted = t => atPrompt() && t - a.sentAt >= PROMPT_QUIET;
  // The character time in CPU cycles: the baud rate, the word length and stop bits, and parity
  a.charCycles = () => {
    const bits = 1 + (8 - ((a.ctrl >> 5) & 3)) + ((a.cmd & 0x20) ? 1 : 0) + ((a.ctrl & 0x80) ? 2 : 1);
    return Math.round(bits * clock * 1e6 / ACIA_BAUD[a.ctrl & 15]);
  };
  a.read = (r, t) => {
    if (r === 0) {
      if (a.rdrf && t !== undefined) { const l = a.rxLat, n = t - a.rxAt; l.min = Math.min(l.min, n); l.max = Math.max(l.max, n); l.sum += n; l.n++; }
      a.rdrf = 0; a.ovr = 0; return a.rx;
    }
    if (r === 1) { const s = (a.irq ? 0x80 : 0) | (a.tdre || wdc ? 0x10 : 0) | (a.rdrf ? 0x08 : 0) | (a.ovr ? 0x04 : 0); a.irq = 0; return s; }   // (ovr: a byte lost since the last read: the chip's overrun bit)
    return r === 2 ? a.cmd : a.ctrl;
  };
  const emit = (v, t) => {                                  // A byte into the transmitter, at cycle t
    if (++a.txSent > 8) a.gapMin = Math.min(a.gapMin, a.txTimer > 0 ? 0 : (t - a.txEnd) * ACIA_BAUD[a.ctrl & 15] / (clock * 1e6));
    if (flow && (v === XON || v === XOFF)) a.flowByte = v;    // (The terminal's own: heard at its time's end)
    else { if (!env.consoleOnly) a.shown(v, t); env.onTx(v, t); }
    a.tdre = 0; a.txTimer = a.charCycles();
  };
  a.write = (r, v, t) => {
    if (r === 0) {
      if (a.txTimer > 0) {
        a.overruns++;
        if (wdc) { if (a.txHold !== null) a.txLost++; a.txHold = v; return; }   // (The WDC chip: it waits in the TDR; one there is lost)
      }
      emit(v, t);
    } else if (r === 1) { a.cmd &= 0xE0; a.irq = 0; }       // Programmed reset
    else if (r === 2) a.cmd = v;                              // (The TX interrupt comes as TDRE goes on, as on the
                                                              //   board: turning it on with TDRE on is nothing)
    else { a.ctrl = v; a.txSent = 0; a.gapMin = Infinity; }   // (A new rate: the gaps from here)
  };
  // d cycles have gone, to cycle t: a character sent, a key in
  a.tick = (d, t) => {
    if (a.txTimer > 0 && (a.txTimer -= d) <= 0) {             // (A character's time)
      a.txEnd = t + a.txTimer; a.txTimer = 0; a.tdre = 1; if (!wdc && (a.cmd & 0x0C) === 0x04) a.irq = 1;
      if (a.txHold !== null) { const v = a.txHold; a.txHold = null; emit(v, a.txEnd); a.txTimer -= t - a.txEnd; }   // (The byte waiting: from the last one's end)
      if (a.flowByte === XOFF) { a.xoffs++; if (!a.held) { a.held = true; a.lag = flowLag; } }
      else if (a.flowByte === XON) { a.xons++; a.held = false; }
      a.flowByte = 0;
    }
    if (a.pcQueue.length) {                                   // The PC's own bytes: back to back, the keys wait
      if ((a.pcDelay -= d) > 0) return;
      const c = a.pcQueue.shift();
      if (a.rdrf) { a.pcLost++; a.ovr = 1; }
      else { a.rx = c; a.rdrf = 1; a.rxAt = t; if (!(a.cmd & 2)) a.irq = 1; }
      a.pcDelay = a.charCycles();
      if (!a.pcQueue.length && a.rxDelay < a.pcDelay) a.rxDelay = a.pcDelay;   // (A key after them: a character's time on)
      return;
    }
    if (a.rxQueue[0] === '\u0101') {                           // \p: a prompt (one sent since the wait began), then on
      if (a.promptFrom < 0) a.promptFrom = a.sent;
      if (!prompted(t)) return;
      a.rxQueue.shift(); a.promptFrom = -1; a.rxDelay = KEY + (PROMPT_LAG + (a.linePause ? a.linePause(t) : 0)) * mult; if (!a.rxQueue.length) a.typedLast = t;
      // (a.linePause, a test's: a player's pause before the line's first key, its cycles (a 1.8D board's: the same time on
      // a 2.0A), as the prompt's come: 0 none)
    }
    // (Held back by an XOFF: the serial port's keys, once what was on its way has gone; not a wait, nor the keyboard's)
    const stopped = a.held && !a.kbd && a.rxQueue.length && a.rxQueue[0] < '\u0100' && a.lag <= 0;
    if (stopped) { if (a.rxDelay - d <= 0) a.rxDelay = 1; else a.rxDelay -= d; return; }
    if (a.rxQueue.length && (a.rxDelay -= d) <= 0 && (!a.rdrf || paste || a.kbd || a.rxQueue[0] === '\u0102')) {
      if (a.held && !a.kbd && a.rxQueue[0] < '\u0100') a.lag--;
      const c = a.rxQueue.shift();
      if (!a.rxQueue.length) a.typedLast = t;                  // (The input's end: --stop-after-input counts from here)
      if (c === '\u0102' || c === '\u0103') { a.kbd = c === '\u0102' && !!env.keyboard; a.rxDelay = a.kbd ? KBD : KEY; }
      else if (a.kbd && c !== '\u0100' && c !== '\u0104') { env.keyboard(c); a.rxDelay = KBD; }
      else if (c === '\u0100' || c === '\u0104') { a.rxDelay = c === '\u0100' ? WAIT : 2000000; if (!a.rxQueue.length) a.typedLast = t + a.rxDelay; }   // \w: wait before the next key
      else if (a.rdrf) { a.rxLost++; a.ovr = 1; a.rxDelay = a.charCycles(); }   // (--paste: an overrun: the ACIA keeps the old byte, and says so)
      else { if (a.typedAt < 0) a.typedAt = t; a.rx = c.charCodeAt(0); a.rdrf = 1; a.rxAt = t; if (!(a.cmd & 2)) a.irq = 1; a.rxDelay = paste ? a.charCycles() : KEY; }
    }
  };
  // After a tick at cycle t: the first cycle a tick may do more than count its timers down (a character's time over,
  // a byte in, a prompt waited for come): until then the machine's ticks can wait, taken together (machine.js's sync)
  a.idleTo = t => {
    let n = a.txTimer > 0 ? t + a.txTimer : Infinity;
    if (a.pcQueue.length) return Math.min(n, t + Math.max(1, a.pcDelay));
    const q = a.rxQueue;
    if (!q.length) return n;
    const c = q[0];
    if (c === 'ā') {
      if (a.promptFrom < 0) return t + 1;
      if (atPrompt())
        return Math.min(n, Math.max(t + 1, a.sentAt + PROMPT_QUIET));
      return n;
    }
    if (a.held && !a.kbd && c < 'Ā' && a.lag <= 0) return n;
    if (!a.rdrf || paste || a.kbd || c === 'Ă') return Math.min(n, t + Math.max(1, a.rxDelay));
    return n;
  };
  a.irqActive = () =>!!(a.irq && ((!wdc && (a.cmd & 0x0C) === 0x04 && a.tdre) || (!(a.cmd & 2) && a.rdrf)));
  a.nextEvent = () => {
    let n = Infinity;
    if (a.txTimer > 0) n = Math.min(n, a.txTimer);
    if (a.pcQueue.length) n = Math.min(n, Math.max(1, a.pcDelay));
    // (A wait for a prompt: the output wakes it.  Keys held back by an XOFF: the XON's time does)
    if (a.rxQueue.length && a.rxQueue[0] !== '\u0101' && !(a.held && !a.kbd && a.rxQueue[0] < '\u0100' && a.lag <= 0)) n = Math.min(n, Math.max(1, a.rxDelay));
    return n;
  };
  // A byte of the console's output (for a wait for a prompt): every byte sent, or with env.consoleOnly (a /pc host
  // takes its frames out first: machine.js) only the ones its caller says are the console's
  // (The tail: the printable characters'.  An escape sequence, and a control but CR and LF, aren't in it, so a window
  // painted again just after its prompt, its cursor put back, leaves the prompt the tail still)
  let esc = 0;
  a.shown = (v, t) => {
    a.sent++; a.sentAt = t;
    if (esc === 1) { esc = v === 0x5B ? 2 : v >= 0x20 && v <= 0x2F ? 3 : 0; return; }
    if (esc === 2) { if (v >= 0x40 && v <= 0x7E) esc = 0; return; }
    if (esc === 3) { if (v >= 0x30 && v <= 0x7E) esc = 0; return; }
    if (v === 0x1B) { esc = 1; return; }
    if (v < 0x20 && v !== 0x0A && v !== 0x0D) return;
    a.tail = (a.tail + String.fromCharCode(v)).slice(-TAIL);
  };
  a.type = keys => a.rxQueue.push(...keys);                   // Keys typed (interactive): a character each
  a.send = bytes => { if (!a.pcQueue.length) a.pcDelay = a.charCycles(); a.pcQueue.push(...bytes); };   // The PC's own bytes
  a.reset = () => { a.cmd = 0; a.ctrl = 0; a.tdre = 1; a.txTimer = 0; a.txHold = null; a.irq = 0; a.rdrf = 0; a.ovr = 0; };
  // Its state, and put back (machine.js's snapshot): its fields but its ways (and the ways put in their places, a test's
  // watch on what's read), and the escape sequence it's in
  const copy = v => Array.isArray(v) ? v.slice() : v && typeof v === 'object' ? Object.assign({}, v) : v;
  a.state = () => { const s = { esc }; for (const k of Object.keys(a)) if (typeof a[k] !== 'function') s[k] = copy(a[k]); return s; };
  a.restore = s => { for (const k of Object.keys(s)) if (k !== 'esc') a[k] = copy(s[k]); esc = s.esc; };
  return a;
}

module.exports = { createAcia };
