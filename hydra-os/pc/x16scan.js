#!/usr/bin/env node
// x16scan.js: a Commander X16 program's sources read for what the Hydra does another way: a list of what to change, where it is,
// and what to use instead.  It changes nothing.  How a port is made: docs/09-programming/x16.md.
//
// Usage: node x16scan.js FOLDER|FILE ... [--all]
//
//   --all     every place it's found (else the first five of each)
//
// It reads C (.c .h), ca65's assembly (.s .asm .inc) and BASIC (.bas .bpp), in the folders' folders too, passing over comments.  It
// goes by the text, not by what a program does: an address worked out as the program runs isn't seen, and a number that only looks
// like an address is.
'use strict';
const fs = require('fs');
const path = require('path');

// ---- The KERNAL's calls, by address: name, and what the Hydra has for it
const FILES = 'files: open, read, write, close (OPEN, READ, WRITE, CLOSE in assembly)';
const DRAW = 'draw it yourself with the chip claimed, or before that with the vid_ calls (vera.h)';
const KERNAL = {
  FEA8: ['extapi16', '65816 only: no equivalent'], FEAB: ['extapi', 'no equivalent'],
  FEB1: ['MCIOUT', FILES], FEB4: ['i2c_batch_read', '/dev/i2c'], FEB7: ['i2c_batch_write', '/dev/i2c'], FEBA: ['BSAVE', FILES],
  FEBD: ['kbdbuf_peek', 'kbhit'], FEC0: ['kbdbuf_get_modifiers', 'vid_keys: its mods'], FEC3: ['kbdbuf_put', 'no equivalent'],
  FEC6: ['i2c_read_byte', '/dev/i2c'], FEC9: ['i2c_write_byte', '/dev/i2c'], FECC: ['monitor', 'no equivalent'],
  FECF: ['entropy_get', 'rand, seeded from hy_time () ^ hy_ticks () as the player starts'], FED2: ['keymap', 'no equivalent: the US layout'],
  FED5: ['console_set_paging_message', 'stdio'], FED8: ['console_put_image', DRAW], FEDB: ['console_init', 'stdio'],
  FEDE: ['console_put_char', 'putchar'], FEE1: ['console_get_char', 'cgetc'],
  FEE4: ['memory_fill', 'memset; into VRAM, a loop on VERA.data0'], FEE7: ['memory_copy', 'memcpy; into VRAM, a loop on VERA.data0'],
  FEEA: ['memory_crc', 'your own'], FEED: ['memory_decompress', 'your own LZSA2, or files made plain on the PC'],
  FEF0: ['sprite_set_image', 'VERA.data0 at the sprite\'s attributes'], FEF3: ['sprite_set_position', 'VERA.data0 at the sprite\'s attributes'],
  FF44: ['MACPTR', FILES], FF47: ['enter_basic', 'x16_quit, or exit'], FF4A: ['CLOSE_ALL', FILES],
  FF4D: ['clock_set_date_time', '/dev/time'], FF50: ['clock_get_date_time', 'time, localtime'],
  FF53: ['joystick_scan', 'nothing: joy_read looks for itself'], FF56: ['joystick_get', 'joy_read (0), or vid_keys'],
  FF5F: ['screen_mode', 'videomode (the scale), with the layers set yourself'], FF62: ['screen_set_charset', 'a font of your own in VRAM'],
  FF68: ['mouse_config', '/dev/vid/mousectl; a claimed chip needs a pointer sprite of your own'], FF6B: ['mouse_get', 'vid_mouse'],
  FF6E: ['JSRFAR', 'XCALL, or a bank program'], FF71: ['mouse_scan', 'nothing'], FF74: ['fetch', 'x16_bank, then read'],
  FF77: ['stash', 'x16_bank, then write'], FF7A: ['cmpare', 'x16_bank, then compare'], FF7D: ['PRIMM', 'cputs'],
  FF81: ['CINT', 'nothing'], FF84: ['IOINIT', 'nothing'], FF87: ['RAMTAS', 'nothing'], FF8A: ['RESTOR', 'nothing'],
  FF8D: ['VECTOR', 'no vectors: see interrupts'], FF90: ['SETMSG', 'nothing'], FF99: ['MEMTOP', 'hy_banks for the RAM banks; malloc'],
  FF9C: ['MEMBOT', 'malloc'], FF9F: ['kbd_scan', 'nothing'], FFB7: ['READST', 'read\'s and write\'s values, errno'],
  FFBA: ['SETLFS', FILES], FFBD: ['SETNAM', FILES], FFC0: ['OPEN', FILES], FFC3: ['CLOSE', FILES], FFC6: ['CHKIN', FILES],
  FFC9: ['CHKOUT', FILES], FFCC: ['CLRCHN', FILES], FFCF: ['CHRIN', 'getchar, or read'], FFD2: ['CHROUT', 'cputc, putchar, or write'],
  FFD5: ['LOAD', 'x16_load_bank, x16_load_vram, or read (mind the file\'s 2-byte address)'], FFD8: ['SAVE', FILES],
  FFDB: ['SETTIM', 'nothing: count from hy_ticks'], FFDE: ['RDTIM', 'hy_ticks (200 a second, not 60), or waitvsync for a frame'],
  FFE1: ['STOP', 'nothing: Ctrl-C ends a program'], FFE4: ['GETIN', 'kbhit and cgetc (cgetc waits: GETIN doesn\'t)'],
  FFE7: ['CLALL', FILES], FFEA: ['UDTIM', 'nothing'], FFED: ['SCREEN', 'screensize'], FFF0: ['PLOT', 'gotoxy'], FFF3: ['IOBASE', 'nothing'],
};
const kernal = a => {
  const n = parseInt(a, 16);
  if (KERNAL[a]) return KERNAL[a];
  if (n >= 0xFEF6 && n <= 0xFF1D && (n - 0xFEF6) % 3 === 0) return ['FB_* (the framebuffer)', DRAW];
  if (n >= 0xFF20 && n <= 0xFF41 && (n - 0xFF20) % 3 === 0) return ['GRAPH_*', DRAW];
  if ((n >= 0xFF93 && n <= 0xFFB4 && (n - 0xFF93) % 3 === 0) || n === 0xFF59 || n === 0xFF5C) return ['the serial bus', 'no equivalent: files'];
  return null;
};

// ---- What to look for: its part of the list, a pattern (g; its first group, if any, is what's named), where (c, s: C, assembly),
// what to do.  A note may be a function of the match: null passes it over
const HEX = '(?:0x|\\$)';
const RULES = [
  ['Headers', /#\s*include\s*[<"]((?:cx16|cbm|c64|joystick|mouse|_6522|peekpoke)\.h)[>"]/g, 'c', m =>
    ({ 'cx16.h': '#include "x16.h"', 'joystick.h': 'x16.h has joy_read', 'mouse.h': 'vera.h\'s vid_mouse', 'peekpoke.h': 'it works, but look at each address' }[m[1]] || 'none on the Hydra: files are open, read, write, close')],
  ['Headers', /#\s*include\s*[<"]((?:.*\/)?vera\.h)[>"]/g, 'c', () => 'if it\'s the program\'s or a library\'s own, give it another name: vera.h is the Hydra\'s'],
  ['Headers', /\.include\s+"((?:cx16|cbm_kernal|c64)\.inc)"/g, 's', () => 'hydra.inc and hw.inc, or for a C program\'s .s file the names it uses'],

  ['Files', /\b(cbm_(?:load|save|open|close|read|write|opendir|readdir|closedir|k_(?:load|save|open|close|setnam|setlfs|readst|chkin|ckout|clrch|macptr))\w*)\s*\(/g, 'c', () => 'x16_load_vram, x16_load_bank, or open, read, write, close.  A file made for LOAD starts with a 2-byte address to skip'],
  ['Files', /\b(v?load_(?:bank_)?host|vload\w*|load_bank\w*|bload\w*)\s*\(/g, 'c', () => 'x16_load_vram or x16_load_bank'],

  ['RAM banks', /\b(RAM_BANK)\s*=(?!=)/g, 'c', () => 'x16_bank (n): a task\'s banks don\'t start at 0'],
  ['RAM banks', /\b(RAM_BANK)\b(?!\s*=[^=])/g, 'c', () => 'keep the bank in a variable: the register has the Hydra\'s number'],
  ['RAM banks', /\b(BANK_RAM)\b/g, 'c', () => 'X16_BANK_RAM ($8000)'],
  ['RAM banks', new RegExp('(' + HEX + '[aAbB][0-9a-fA-F]{3})\\b(?![0-9a-fA-F])', 'g'), 'cs', () => 'if it\'s an address in the banks\' window: $8000-$9FFF here'],
  ['RAM banks', /\bst[axyz]\s+(\$00|\$0|0|RAM_BANK|X16::Reg::RAMBank)\s*$/gm, 's', () => 'the bank\'s number and the first one BANKS_ALLOC gave'],
  ['ROM banks', /\b(ROM_BANK)\b/g, 'cs', () => 'none of the X16\'s ROMs are here.  $01 is the paged ROM\'s: leave it to XCALL and the C library'],
  ['ROM banks', /\bst[axyz]\s+(\$01|\$1|1)\s*$/gm, 's', () => 'none of the X16\'s ROMs are here.  $01 is the paged ROM\'s: leave it to XCALL and the C library'],

  ['The VERA', new RegExp('(' + HEX + '9[fF][23][0-9a-fA-F])\\b', 'g'), 'cs', () => 'the VERA is at $FF20 here: $FF for $9F, and the chip claimed first'],
  ['The VERA', /\b(videomode)\s*\(/g, 'c', () => 'x16.h\'s sets only the scale: the layers\' maps and tiles are the program\'s to set'],
  ['The VERA', /\b(vera_layer_enable)\s*\(/g, 'c', () => 'x16_show (X16_LAYER0 | X16_LAYER1 | X16_SPRITES)'],
  ['The VERA', /\b(get_tv|set_tv)\s*\(/g, 'c', () => 'leave the output as it is'],
  ['The VERA', /\b(VERA\s*\.\s*display\s*\.\s*fx\w+)/g, 'c', () => 'the same register by address ($FF29-$FF2C, DCSEL 2-6): vera.h has no fx names.  The card\'s gateware has FX'],
  ['The VERA', /\b(VERA\s*\.\s*irq_enable)\s*[|&]?=/g, 'c', () => 'the driver has the interrupts: wait with waitvsync, look at x16_lines, or poll VERA.irq_flags'],
  ['The VERA', /\b(VERA\s*\.\s*spi)\b/g, 'c', () => 'cards are files, /sd/N: leave the VERA\'s own card alone'],

  ['Sound', new RegExp('(' + HEX + '9[fF]4[01])\\b', 'g'), 'cs', () => 'the YM2151 is the sound driver\'s: x16_ym (reg, val), or a write to /dev/snd'],
  ['Sound', /\b(YM2151)\b\s*\./g, 'c', () => 'x16_ym (reg, val); no waiting for the busy flag'],
  ['Sound', /\b(VERA\s*\.\s*audio)\b/g, 'c', () => 'the same with the chip claimed: fill its FIFO a little each frame, as there\'s no interrupt for it'],
  ['Sound', /\b(zsm(?:kit)?_\w+|zsm_\w+)/gi, 'cs', () => 'ZSM songs play with snd_play, in a task of their own; effects need channels the song doesn\'t have'],
  ['Sound', /\b(ym_\w+|psg_\w+|bas_fm\w+|bas_psg\w+|audio_init)\b(?=\s*[(;\s]|$)/gm, 's', () => 'the X16\'s audio ROM: snd.h has the same things (notes, patches, volumes, drums)'],

  ['Keys, joystick, mouse', /\b(joy_install|joy_load_driver|joy_uninstall)\s*\(/g, 'c', () => 'take it out'],
  ['Keys, joystick, mouse', /\b(joy_read)\s*\(/g, 'c', () => 'x16.h\'s: joystick 0, the keyboard\'s.  The player must be at the Vera X\'s keyboard'],
  ['Keys, joystick, mouse', /\b(mouse_\w+)\s*\(/g, 'c', () => 'vid_mouse (&x, &y, &buttons), with a pointer sprite of your own'],
  ['Keys, joystick, mouse', /\b(kbrepeat|cbm_k_getin|cbm_k_kbd\w*)\s*\(/g, 'c', () => 'kbhit and cgetc; vid_keys for the keys held'],
  ['Keys, joystick, mouse', /\bcase\s+(0x[0-9a-fA-F]{2}|1[2-5]\d|2[89]|1[79]|3)\s*:/g, 'c', () => 'if it\'s a key: X16 key codes are PETSCII, the Hydra\'s are CH_* (arrows CH_CURS_UP ..., Enter CH_ENTER)'],

  ['Time and interrupts', /\b(waitvsync)\s*\(/g, 'c', () => 'x16.h\'s'],
  ['Time and interrupts', /\b(clock)\s*\(\s*\)/g, 'c', () => 'counts from the program\'s start, 200 a second, not 60: no good to seed rand with'],
  ['Time and interrupts', /\b(_randomize)\s*\(/g, 'c', () => 'srand ((unsigned) hy_time () ^ (unsigned) hy_ticks ()) as the player starts'],
  ['Time and interrupts', /\b(set_irq|reset_irq|SEI|CLI)\s*\(/g, 'c', () => 'a program has no interrupts of its own: do the work after waitvsync'],
  ['Time and interrupts', new RegExp('(' + HEX + '031[4-9])\\b', 'g'), 'cs', () => 'no vectors: do the interrupt\'s work after waitvsync'],
  ['Time and interrupts', /^\s*(?:@?\w+:)?\s*(sei|cli|wai|rti)\s*$/gmi, 's', () => 'don\'t hold interrupts off, and don\'t stop the CPU: other tasks are running.  The next frame is a read of /dev/vid/frame'],

  ['The board', new RegExp('(' + HEX + '9[fF][01][0-9a-fA-F])\\b', 'g'), 'cs', () => 'the X16\'s VIAs: no equivalent.  An old program\'s VIA1.pra ($9F01) is its RAM bank: x16_bank (n).  A timer read for a seed: hy_time () ^ hy_ticks ()'],
  ['The board', /\b(VIA[12])\b\s*\./g, 'c', () => 'the X16\'s VIAs: no equivalent.  An old program\'s VIA1.pra ($9F01) is its RAM bank: x16_bank (n).  A timer read for a seed: hy_time () ^ hy_ticks ()'],
  ['The board', new RegExp('(' + HEX + '9[fF][bB][0-9a-fA-F])\\b', 'g'), 'cs', () => 'the X16 emulator\'s registers: take it out'],
  ['The board', /\b(EMULATOR|get_ostype|get_numbanks)\b/g, 'c', m => m[1] === 'get_numbanks' ? 'hy_banks' : 'take it out'],

  ['The build', /(\.p816|\bxba\b|\bphb\b|\bplb\b|\bmvn\b|\bmvp\b|\brep\s+#|\bsep\s+#)/gi, 's', () => 'a 65816\'s: the Hydra has a 65C02'],
  ['The build', new RegExp('\\.org\\s+(' + HEX + '0?80[01]|2049)', 'gi'), 's', () => 'a HYX2 file, from $0800, with no BASIC line: node build.js prog makes it'],
  ['The build', /\.segment\s+"(EXEHDR|LOADADDR|ONCE|HEADER)"/g, 's', () => 'the Hydra\'s link has no such segment'],

  ['Slow in a frame (3.58 MHz)', /\b(s?n?printf)\s*\([^;]*%0?\d*l?u?[du]/g, 'c', m => m[1] === 'printf' ? null : 'a number to text: a long takes half a frame.  Keep the digits, and add to them'],
  ['Slow in a frame (3.58 MHz)', /\b(vpoke|vpeek)\s*\(/g, 'c', () => 'one a time is slow: set VERA.address once, then VERA.data0 again and again'],
];

// ---- Reading
const EXT = { '.c': 'c', '.h': 'c', '.s': 's', '.asm': 's', '.inc': 's', '.bas': 'b', '.bpp': 'b' };
const SKIP = /^(node_modules|\.git|\.vscode)$/;
function files(p) {
  const st = fs.statSync(p);
  if (!st.isDirectory()) return [p];
  return fs.readdirSync(p).filter(n => !SKIP.test(n)).sort().flatMap(n => {
    const f = path.join(p, n);
    return fs.statSync(f).isDirectory() ? files(f) : EXT[path.extname(n).toLowerCase()] ? [f] : [];
  });
}

// The text with its comments blank (as long as it was, line for line): a string's left alone
function bare(s, kind) {
  const blank = t => t.replace(/[^\n]/g, ' ');
  return kind === 'c' ? s.replace(/"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'|\/\*[^]*?\*\/|\/\/[^\n]*/g, t => t[0] === '/' ? blank(t) : t)
    : kind === 's' ? s.replace(/"[^"\n]*"|'.'?|;[^\n]*/g, t => t[0] === ';' ? blank(t) : t) : s;
}

// A KERNAL call's address given a name (NAME = $FFD2, #define NAME 0xFFD2): the name's uses count, not its giving.  Where s has it
const NAMED = /(?:^|[\n:])[ \t]*(?:#[ \t]*define[ \t]+)?(\w+)[ \t]*(?::=|=|[ \t])[ \t]*(?:0x|\$)([fF][eEfF][0-9a-fA-F]{2})\b/g;

function scan(list, root = '') {
  const found = new Map(), out = { c: 0, s: 0, b: 0, lines: 0, bytes: 0, found };
  const add = (part, what, note, place) => {
    const key = part + '\0' + what.replace(/\s+/g, '').toLowerCase() + '\0' + note;
    if (!found.has(key)) found.set(key, { part, what: what.replace(/\s+/g, ' '), note, at: [] });
    found.get(key).at.push(place);
  };
  const texts = [], names = new Map();
  for (const f of list) {
    const kind = EXT[path.extname(f).toLowerCase()];
    if (!kind) continue;
    const raw = fs.readFileSync(f, 'latin1').replace(/\r\n?/g, '\n'), s = bare(raw, kind);
    const starts = [0];
    for (let i = s.indexOf('\n'); i >= 0; i = s.indexOf('\n', i + 1)) starts.push(i + 1);
    const place = i => { let a = 0, b = starts.length; while (b - a > 1) { const c = (a + b) >> 1; if (starts[c] <= i) a = c; else b = c; } return (root ? path.relative(root, f) : f).split(path.sep).join('/') + ':' + (a + 1); };
    out[kind]++;
    out.lines += starts.length;
    if (kind === 'b') continue;
    for (const [part, re, where, note] of RULES) {
      if (!where.includes(kind)) continue;
      for (const m of s.matchAll(re)) {
        const n = note(m);
        if (n) add(part, m[1], n, place(m.index + m[0].indexOf(m[1])));
      }
    }
    const given = new Set();
    for (const m of s.matchAll(NAMED)) {
      if (!kernal(m[2].toUpperCase())) continue;
      names.set(m[1], m[2].toUpperCase());
      given.add(m.index + m[0].length - 4);
    }
    texts.push([s, place]);
    for (const m of s.matchAll(/(?:0x|\$)([fF][eEfF][0-9a-fA-F]{2})\b/g)) {
      if (given.has(m.index + m[0].length - 4)) continue;
      const k = kernal(m[1].toUpperCase());
      if (k) add('The KERNAL', '$' + m[1].toUpperCase() + ' ' + k[0], k[1], place(m.index));
    }
  }
  for (const [s, place] of texts) {
    for (const m of names.size ? s.matchAll(/\b[A-Za-z_]\w*\b(?![ \t]*(?::=|=[^=]))/g) : []) {
      const a = names.get(m[0]);
      if (!a || /#[ \t]*define[ \t]+$/.test(s.slice(Math.max(0, m.index - 20), m.index)) || /\.(?:import|export)\w*[^\n]*$/.test(s.slice(Math.max(0, m.index - 80), m.index))) continue;
      const k = kernal(a);
      add('The KERNAL', '$' + a + ' ' + k[0], k[1], place(m.index));
    }
  }
  return out;
}

function report(r, all) {
  const say = s => console.log(s);
  say(`${r.c} C files, ${r.s} assembly, ${r.b} BASIC: ${r.lines} lines`);
  if (r.b) say('\nBASIC isn\'t looked through: it\'s written again, in HyBASIC (docs/06-languages/hybasic.md)');
  const order = [...new Set(RULES.map(x => x[0]))];
  order.splice(1, 0, 'The KERNAL');
  for (const part of order) {
    const rows = [...r.found.values()].filter(x => x.part === part);
    if (!rows.length) continue;
    say('\n' + part);
    const notes = new Map();                    // (Things with one answer are told together)
    for (const x of rows) notes.set(x.note, (notes.get(x.note) || []).concat(x));
    for (const [note, xs] of notes) {
      const at = xs.flatMap(x => x.at), show = all ? at : at.slice(0, 5);
      const names = xs.map(x => x.what), few = all ? names : names.slice(0, 6);
      say(`  ${few.join(', ')}${few.length < names.length ? ` and ${names.length - few.length} more` : ''}: ${note}`);
      say(`      ${at.length === 1 ? '' : at.length + ' places: '}${show.join('  ')}${show.length < at.length ? '  ...' : ''}`);
    }
  }
  if (!r.found.size) say('\nNothing of the X16\'s found');
}

if (require.main === module) {
  const a = process.argv.slice(2), all = a.includes('--all'), what = a.filter(x => x !== '--all');
  if (!what.length || what.some(x => x.startsWith('-'))) { console.error('usage: node x16scan.js FOLDER|FILE ... [--all]'); process.exit(2); }
  let list;
  try { list = what.flatMap(files); } catch (e) { console.error('x16scan: ' + e.message); process.exit(1); }
  report(scan(list, what.length === 1 && fs.statSync(what[0]).isDirectory() ? what[0] : ''), all);
}
module.exports = { scan, files };
