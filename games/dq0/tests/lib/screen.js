// screen.js - a Dingus Quest Zero test played on the Vera X (../runner.js's SCREEN=1): the same lines typed at the card's keyboard
// (the SMC's: smc.js), at the screen's console (cons screen, #k), its mouse moving as they're played; and what the
// screen's terminal was sent (vid's /term, a byte at a time as vid shows it) in the serial port's place, so a test's
// checks read it as they read the serial port's:
//   m.out         the window's bytes: the screen's chrome (its bar, the window's header and footer) left out, and the
//                 window's first row 1 again (the chrome's rows taken off a cursor's move and a region's)
//   m.acia.shown  each of them as it's shown (a wait for a prompt; a test's watch)
//   m.acia.read   each character typed as kdev has read its last code from the SMC (a test's watch on what's typed)
//   m.serial      what the serial port sent
//   m.unseen      a test's: true, what's painted left out of m.out (the scrollback's view, and the window again after it)
'use strict';
const fs = require('fs');
const path = require('path');

const { romBank } = require('../../../../base/sim/lib/machine.js');

const ROOT = require('../../../where.js').OS;                // (hydra-os/)
const SHELL = { path: '/lib/shell', src: 'screen.js', data: Buffer.from('/bin/rc -l\n') };   // (The ROM disk's in its place, the tests': the screen's shell rc)
const MOUSE = 2.5e6;                                           // (The mouse moved each this many cycles, a 1.8D's)
const TOP = 2;                                                 // (The bar and the window's header, above it)
const ROWS = 57;                                               // (The window's rows, of the screen's 60)

// vid's putc (a byte to the terminal, .A): its address, its labels', and vid's place in the paged ROM, the image's to say:
// its first bytes (LDX st, BNE, CMP #' ', BCC, CMP #$7F, BEQ) at that address in one bank alone (A13's inverted: machine.js)
function putcOf(prom) {
  const l = fs.readFileSync(path.join(ROOT, 'obj', 'modules', 'vid', 'vid.lbl'), 'latin1').match(/^al 00([0-9A-F]{4}) \.putc$/m), found = [];
  if (!l) throw new Error('vid has no putc (obj/modules/vid/vid.lbl)');
  const pc = parseInt(l[1], 16);
  for (let b = 0, o = (pc - 0xA000) ^ 0x2000; o + 10 < prom.length; b++, o += 0x4000)
    if (prom[o] === 0xA6 && prom[o + 4] === 0xC9 && prom[o + 5] === 0x20 && prom[o + 6] === 0x90 && prom[o + 8] === 0xC9 && prom[o + 9] === 0x7F) found.push(b);
  if (found.length !== 1) throw new Error('vid not found in the ROM: its putc in ' + found.length + ' banks');
  return { pc, bank: found[0] };
}

// The boot's options, and the machine's watchers.  OUT: { boot, attach(m) }
function createScreen(prom) {
  const { pc, bank } = putcOf(prom);
  let m = null, st = 0, seq = '';
  const at = { row: 1, col: 1, sgr: '0' }, sent = { row: 0, col: 0, sgr: '0' };   // (The screen's cursor and colours; those m.out leaves)
  function put(s) { for (const c of s) { m.out += c; m.acia.shown(c.charCodeAt(0), m.cpu.cyc); } }
  // (The console paints a window by placing the cursor and the colours ahead of each piece of text, and goes to the chrome's
  //  rows and back: a move, and colours, given as the next byte that needs them comes, if they're not those m.out has)
  function pass(s, moves = 0) {
    if (at.row <= TOP || at.row > TOP + ROWS || m.unseen) { if (moves) moved(s.charCodeAt(0)); return; }
    const col = () => { if (at.sgr !== sent.sgr) put('\x1b[' + (sent.sgr = at.sgr) + 'm'); };
    if (at.sgr === '0') col();                                   // (As the game sends them: plain again, then the move; the move, then reversed)
    if (at.row === sent.row && at.col === 1 && sent.col !== 1) put('\r');   // (The row's start: the serial port's CR)
    else if (at.row !== sent.row || at.col !== sent.col) put('\x1b[' + (at.row - TOP) + ';' + at.col + 'H');
    col();
    put(s);
    if (moves) moved(s.charCodeAt(0));
    sent.row = at.row; sent.col = at.col;
  }
  function moved(v) {
    if (v === 13) at.col = 1;
    else if (v === 10) { if (at.row < TOP + ROWS && at.row !== bottom) at.row++; }
    else if (v === 8) at.col--;
    else if (v >= 0x20) at.col++;
  }
  let bottom = TOP + ROWS;
  function sequence(p, c) {
    const n = p[0] || 1;
    if (c === 'H') { at.row = n; at.col = p[1] || 1; }
    else if (c === 'G') at.col = n;
    else if (c === 'C') at.col += n;
    else if (c === 'D') at.col -= n;
    else if (c === 'A') at.row -= n;
    else if (c === 'B') at.row += n;
    else if (c === 'm') at.sgr = seq.slice(2, -1).replace(/^0;(?=.)/, '') || '0';   // (Reversed from plain, 0;7: the game's own, 7)
    else if (c === 'r') {
      bottom = p[1] || 60;
      if (p[1] && p[1] <= TOP + ROWS) put('\x1b[' + Math.max(1, n - TOP) + ';' + (p[1] - TOP) + 'r');
      at.row = at.col = 1; sent.row = 0;
    } else if (/^\x1b\[\?/.test(seq)) put(seq);
    else if (c === 'K' && !p[0]) { sent.row = 0; pass('\x1b[K'); }   // (The console's ESC [ 0 K: the game's own form, its move before it)
    else pass(seq);
  }
  function byte(v) {
    const c = String.fromCharCode(v);
    if (st === 1) {
      seq += c; st = c === '[' ? 2 : 0;
      if (!st) pass(c === 'D' ? '\n' : seq, c === 'D' ? 1 : 0);   // (The cursor down, the region scrolled: ESC D, the serial port's LF)
      return;
    }
    if (st === 2) {
      seq += c;
      if (v < 0x40 || v > 0x7E) return;
      st = 0;
      sequence(seq.slice(2, -1).split(';').map(x => +x || 0), c);
      return;
    }
    if (v === 0x1B) { st = 1; seq = c; return; }
    if (at.row <= TOP || at.row > TOP + ROWS) moved(v); else pass(c, 1);
  }
  return {
    boot: { serialOut: true, pcWatches: [{ pc, page: -1, on: () => { if (m && romBank(m.taskRam[m.T][1]) === bank) byte(m.cpu.A); } }] },
    attach(mm) {
      m = mm;
      // (Each key typed, given the serial port's watchers as kdev reads its last code)
      const s = m.smc, a = m.acia, type = s.type, addr = s.addr, due = [];
      let put = 0, got = 0, moves = 0, next = MOUSE * (m.clock / 3.579545);
      s.type = ch => {
        const n = s.keys.length;
        type(ch);
        put += s.keys.length - n;
        if (ch.charCodeAt(0) < 0x100) due.push([put, ch.charCodeAt(0), m.cpu.cyc]);
      };
      s.addr = rw => {
        if (m.cpu.cyc >= next && s.mouseId >= 0) {             // (The mouse: about the screen, a click now and then)
          const k = moves++ % 12;
          next = m.cpu.cyc + MOUSE * (m.clock / 3.579545);
          if (k === 10) s.move(0, 0, 1); else if (k === 11) s.move(0, 0, 0); else s.move(k < 5 ? 37 : -37, k & 1 ? 23 : -23, 0);
        }
        const n = s.keys.length, r = addr(rw);
        got += n - s.keys.length;
        while (due.length && due[0][0] <= got) {
          const [, v, t] = due.shift();
          a.rx = v; a.rdrf = 1; a.rxAt = t;
          a.read(0, m.cpu.cyc);
        }
        return r;
      };
    },
    judge(m) {
      const s = m.smc, f = [];
      if (s.lost) f.push('the keyboard: ' + s.lost + ' key codes lost on the SMC');
      if (s.mouseLost) f.push('the mouse: ' + s.mouseLost + ' packets lost on the SMC');
      return { failures: f, notes: ['played on the Vera X, at its keyboard, its mouse moving'] };
    },
    state: () => null, restore: () => {},
  };
}

// The tests that say nothing of the screen, by why: what they check is the serial port's bytes or another chip's.  A test
// that fails there for a reason not known, or for one that's the game's or the system's, isn't put here: it's left to fail
const SERIAL = {};
for (const [reason, names] of [
  ['it reads a file back from the terminal\'s bytes: the screen\'s console paints what\'s newest, not every byte that went by',
    'popgen peoplegen why themegen world goals cut themec history handtheme styles scholar'],
  ['it reads the shell\'s lines from the terminal\'s bytes, each after the last: the screen\'s are painted by place', 'romstale romstaleui romnone'],
  ['it reads the YM2151\'s key-ons: with a Vera X the noises are the PSG\'s first (dq0s.c)', 'denportc denportal denkey parbar parslam heard sound soundx'],
  ['it watches the serial chip, or times its line at 9,600 baud', 'housefaults prompt'],
  ['it puts a key so many cycles after the serial port\'s last byte: here kdev reads the keys, polled, and the screen shows a word when it can',
    'lockquiet stephold reachstop reachflee reachflee2 stopsweep felled soundkept'],
  ['it is itself the game on the serial port, with the card and its keyboard there', 'veraserial'],
]) for (const n of names.split(' ')) SERIAL['dq0' + n] = reason;

// Why test t isn't played on the screen, or '' (it is): the lines it types a string, on the card's games alone
function why(t) {
  if (t.skip) return 'skipped';
  if (SERIAL[t.name]) return SERIAL[t.name];
  if (t.pc) return 'a /pc, the serial port' + "'s";
  if (t.init !== 't_rc') return 'its own init';
  return '';
}
// Test t put on the screen: HydraOS's own boot (init, its shell the screen's: rc, SHELL's), its lines typed at the keyboard
function put(t) {
  const d = Object.getOwnPropertyDescriptor(t, 'machine');
  t.onScreen = true;
  t.romDisk = files => files.map(f => f.path === SHELL.path ? SHELL : f);
  t.init = 'init';
  t.cycles = t.cycles * 1.5 + 200e6;                           // (The boot's time, and the keyboard's: a key 150,000 cycles, not 20,000)
  Object.defineProperty(t, 'machine', { configurable: true, enumerable: true, get() {
    const m = d ? (d.get ? d.get.call(this) : d.value) : {};
    return Object.assign({ vera: true, smc: true }, m, { input: '\u0102' + m.input });
  } });
}

module.exports = { createScreen, why, put, TOP, ROWS };
