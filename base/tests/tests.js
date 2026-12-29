// ****************************************************************************
// tests.js - the base's regression tests (sim/test.js runs them; HydraOS's runner too, before its own): each boots
// the base's paged ROM image (modules/rom.txt: ser, kdev, wozmon; less its without, with its own modules: tests/mod's, or
// one the base has and rom.txt doesn't name, storage; and a ROM disk of its romfs files, if it has any), or its own
// (image(): samples/tinyos's), its init, and is judged on its output (expect: every one of these in it; or its init's "PASS"/"FAIL" line, and its "ok"
// and "not ok" lines), its budgets, and its own checks (check).  Input: machine.input, as run.js --input's: ā waits
// for a prompt (the output ending with "> "), Ā for 2M cycles.
'use strict';
const fs = require('fs');
const path = require('path');

const BIOS_JS_ONLY = 'its BIOS ROM is bytes made here, and the danlang emulator reads a file';
const TINYOS_JS_ONLY = 'its prompt is its own, and the danlang emulator waits for HydraOS\'s';
const hydrafs = require('../tools/hydrafs.js');
const { card, imageCard } = require('./lib/cards.js');
const { noted, everyWrite } = require('./lib/pieces-cut.js');
const { unpack } = require('../tools/pack.js');
const images = require('../tools/images.js'), ROOT = require('path').join(__dirname, '..');
const bios20 = () => images.bios(ROOT, images.built(ROOT), '2.0A');   // (A 2.0A board's BIOS ROM, for the chip the tests' machines have)
const IRQ_OFF_MAX = 200;                                      // The longest IRQs-off stretch after the boot, in cycles

// A call's address, from the SDK's hydra.inc (sdk/asm: made from spec/), as hex digits (lo hi): for a program typed
// into wozmon
function call(name) {
  const inc = fs.readFileSync(path.join(__dirname, '..', 'sdk', 'asm', 'hydra.inc'), 'latin1');
  const m = inc.match(new RegExp('^' + name + '\\s+= \\$([0-9A-F]{4})', 'm'));
  if (!m) throw new Error('hydra.inc: no ' + name);
  return m[1].slice(2) + ' ' + m[1].slice(0, 2);
}

// The tick count (the kernel task's: K0_TICKS) set as "~" and a letter goes out on the serial port, { letter: ticks },
// each once
function ticksSet(m, at) {
  const a = m.acia, write = a.write, K0_TICKS = 0x22, left = new Map(Object.entries(at));
  let last = 0;
  a.write = (r, v, t) => {
    const c = String.fromCharCode(v);
    if (r === 0) {
      if (last === 0x7E && left.has(c)) { for (let i = 0; i < 4; i++) m.taskRam[0][K0_TICKS + i] = left.get(c) >>> 8 * i & 255; left.delete(c); }
      last = v;
    }
    return write(r, v, t);
  };
}

// The hardware test's output as the terminal shows it (its steps are rewritten in place, with backspaces), and which of
// these it hasn't: the checks of the tests of it (hwt...)
const shown = out => [...out].reduce((s, c) => c === '\b' ? s.slice(0, -1) : s + c, '');
const hwtShows = (out, lines) => lines.filter(l => !shown(out).includes(l)).map(l => 'not in its output: ' + JSON.stringify(l));
// A BIOS ROM's image with W line bit n stuck low, its pages of size bytes; or with a bad byte at a place
const wStuck = (b, n, size) => Buffer.concat([...Array(b.length / size).keys()].map(p => b.subarray((p & ~(1 << n)) * size, ((p & ~(1 << n)) + 1) * size)));
const badByte = (b, at) => { b[at] ^= 0x10; return b; };

// The disk tests' (storage: the disk driver, which their image has beside the base's own modules): its ROM disk's files,
// and its cards
const ROM_FILES = [{ path: '/README', src: 'tests.js', data: Buffer.from('The Hydra-16\'s ROM disk (a test\'s)\n') }];
const CARD_DIR = path.join(ROOT, 'obj', 'cards'), OLD_CARDS = path.join(__dirname, 'cards');
const DISK_CARDS = [card(0, 2048, false, (n, i) => n * 7 + i), card(1, 4096, true, (n, i) => n * 13 + i + 1)];

// The fs test's cards: 0, a HydraFS made by the PC tool (hello.txt, games/star.txt, big.bin: byte i is i * 7); 1, blank;
// 2 and 3, cards made long ago (cards/: a version 1 volume, a version 2 one), copies; 4, partitioned (a FAT
// partition first, the PC's, then the HydraFS: part.txt); 5, the version 1 card with a cluster marked in use that
// nothing uses (a lost one, for the check to find); 6, a blank 1 GB card
function fsCards() {
  fs.mkdirSync(CARD_DIR, { recursive: true });
  hydrafs.setNow(0x1000);
  const f0 = path.join(CARD_DIR, 'fs0.img'), f1 = path.join(CARD_DIR, 'fs1.img');
  const f2 = path.join(CARD_DIR, 'fs2.img'), f3 = path.join(CARD_DIR, 'fs3.img');
  hydrafs.mkfs(f0, 8, 'TESTS', undefined, true);
  const v = new hydrafs.Volume(f0);
  v.put('hello.txt', Buffer.from('hello, hydrafs\n'));
  v.mkdir('games');
  v.put('games/star.txt', Buffer.from('a star\n'));
  v.put('big.bin', Buffer.from(Array.from({ length: 9000 }, (_, i) => (i * 7) & 0xFF)));
  v.close();
  fs.writeFileSync(f1, Buffer.alloc(512));
  fs.copyFileSync(path.join(OLD_CARDS, 'tests-v1.img'), f2);
  fs.copyFileSync(path.join(OLD_CARDS, 'quick-v2.img'), f3);
  const f4 = path.join(CARD_DIR, 'fs4.img'), f5 = path.join(CARD_DIR, 'fs5.img'), f6 = path.join(CARD_DIR, 'fs6.img');
  hydrafs.mkfs(f4, 8, 'PART', undefined, true, 1);
  const v4 = new hydrafs.Volume(f4);
  v4.put('part.txt', Buffer.from('in a partition\n'));
  v4.close();
  fs.copyFileSync(path.join(OLD_CARDS, 'tests-v1.img'), f5);
  const v5 = new hydrafs.Volume(f5);
  let lost = 1000;
  while (v5.used(lost)) lost++;
  v5.setUsed(lost, true);
  v5.freeCount = v5.freeCount - 1;
  v5.close();
  fs.writeFileSync(f6, Buffer.alloc(512));
  return [imageCard(0, f0, 16384), imageCard(1, f1, 8192), imageCard(2, f2, 131072), imageCard(3, f3, 131072),
    imageCard(4, f4, 16384), imageCard(5, f5, 131072), imageCard(6, f6, 2097152)];
}

// The pieces test's: a card with files twice, plain and compressed (.z), among the holes left by others removed, so their
// clusters aren't in a row; one with a damaged piece (its matches run past its end); the ROM disk's, a compressed text
const lines = n => Buffer.from(Array.from({ length: n }, (_, i) => 'Line ' + i + ': the piece that holds it is ' + (i * 37 % 101) + ', or ' + (i * i % 997) + '.\n').join(''));
const noise = n => { let s = 12345; return Buffer.from(Array.from({ length: n }, () => (s = (s * 1103515245 + 12345) % 0x80000000) >> 16)); };
const PIECES_ROM = [...ROM_FILES, { path: '/doc/text', src: 'tests.js', data: lines(400), packed: true }];
function piecesCard() {
  fs.mkdirSync(CARD_DIR, { recursive: true });
  hydrafs.setNow(0x1000);
  const f = path.join(CARD_DIR, 'pieces0.img');
  hydrafs.mkfs(f, 8, 'PIECES', undefined, true);
  const v = new hydrafs.Volume(f), text = lines(800), code = fs.readFileSync(path.join(ROOT, 'obj', 'tests', 't_big.hyx'));
  for (let i = 0; i < 60; i++) v.put('gap' + i, Buffer.alloc(4096 * (1 + i % 3), i));
  for (let i = 0; i < 60; i += 2) v.remove('gap' + i);
  const mix = Buffer.concat([text, noise(9000), Buffer.alloc(9000), code, text], 97000), k4 = text.subarray(0, 4097);
  const files = { mix, k4: k4.subarray(0, 4096), k4b: k4, zeros: Buffer.alloc(20000), noise: noise(20000), one: text.subarray(0, 1), empty: Buffer.alloc(0),
    far: Buffer.concat(Array.from({ length: 200 }, (_, i) => Buffer.concat([Buffer.from('Part ' + i + '\n'), i % 9 ? mix.subarray(i * 300, i * 300 + 3900) : noise(3900)], 4000))),
    code: Buffer.concat([text, text], 24000), romtext: PIECES_ROM[1].data };
  for (const [n, b] of Object.entries(files)) { v.put(n, b); v.put(n + '.z', b, undefined, true); }
  const bad = v.put('bad.z', text.subarray(0, 12000), undefined, true), { block, form } = v.piece(bad, 1);
  v.writeRaw(bad, block * 512, Buffer.alloc((form & 15) * 512));
  v.close();
  return [imageCard(0, f, 16384)];
}

// The zwrite test's cards: 0 with text, and far and far.z, the same 800,000 bytes, among holes; 1 of version 2, empty; 2 with
// room for little.  (HYDRA_ZSEED=N: other writes)
const ZWRITE_SEED = +(process.env.HYDRA_ZSEED || 0xACE1);
function zwriteCards() {
  fs.mkdirSync(CARD_DIR, { recursive: true });
  hydrafs.setNow(0x1000);
  const at = i => path.join(CARD_DIR, 'zwrite' + i + '.img');
  hydrafs.mkfs(at(0), 8, 'ZWRITE', undefined, true);
  let v = new hydrafs.Volume(at(0));
  const text = lines(800);
  for (let i = 0; i < 60; i++) v.put('gap' + i, Buffer.alloc(4096 * (1 + i % 3), i));
  for (let i = 0; i < 60; i += 2) v.remove('gap' + i);
  const far = Buffer.concat(Array.from({ length: 200 }, (_, i) => Buffer.concat([Buffer.from('Part ' + i + '\n'), i % 9 ? text.subarray(i * 100, i * 100 + 3900) : noise(3900)], 4000)));
  v.put('text', text.subarray(0, 24000));
  v.put('seed', Buffer.from([ZWRITE_SEED & 255, ZWRITE_SEED >> 8, 200]));
  v.put('far', far);
  v.put('far.z', far, undefined, true);
  v.close();
  hydrafs.mkfs(at(1), 8, 'TWO', undefined, true);
  hydrafs.mkfs(at(2), 8, 'FULL', undefined, true);
  v = new hydrafs.Volume(at(2));
  v.put('fill', Buffer.alloc(8 * 0x100000 - 400000, 1));
  v.close();
  return [0, 1, 2].map(i => noted(imageCard(i, at(i), 16384)));
}

// The load test's card: hello.txt, and in bin the test RAM programs as built (tests/ram: obj/tests/NAME.hyx): t_ram,
// t_big, t_short (t_ram cut short: its header whole) and t_low (t_ram, its header saying it loads at $0400)
function loadCard() {
  fs.mkdirSync(CARD_DIR, { recursive: true });
  hydrafs.setNow(0x1000);
  const f = path.join(CARD_DIR, 'load0.img'), prog = n => fs.readFileSync(path.join(ROOT, 'obj', 'tests', n + '.hyx'));
  const ram = prog('t_ram'), low = Buffer.from(ram);
  low.writeUInt16LE(0x0400, 8);
  hydrafs.mkfs(f, 8, 'LOAD', undefined, true);
  const v = new hydrafs.Volume(f);
  v.put('hello.txt', Buffer.from('hello, hydrafs\n'));
  v.mkdir('bin');
  v.put('bin/t_ram', ram);
  v.put('bin/t_big', prog('t_big'));
  v.put('bin/t_short', ram.subarray(0, 300));
  v.put('bin/t_low', low);
  v.close();
  return [imageCard(0, f, 16384)];
}
const BIG_LENGTH = () => fs.statSync(path.join(ROOT, 'obj', 'tests', 't_big.hyx')).size;
// The runalarm test's: t_alprog (tests/ram), a bank program
function alarmCard() {
  fs.mkdirSync(CARD_DIR, { recursive: true });
  hydrafs.setNow(0x1000);
  const f = path.join(CARD_DIR, 'runal0.img');
  hydrafs.mkfs(f, 8, 'ALARM', undefined, true);
  const v = new hydrafs.Volume(f);
  v.put('t_alprog', fs.readFileSync(path.join(ROOT, 'obj', 'tests', 't_alprog.hyx')));
  v.close();
  return [imageCard(0, f, 16384)];
}

// The cbase test's: t_c, a C program (tests/ram), its exports, and its bank program (tests/bank/t_ckid); and t_printf
function cCard() {
  fs.mkdirSync(CARD_DIR, { recursive: true });
  hydrafs.setNow(0x1000);
  const f = path.join(CARD_DIR, 'c0.img');
  hydrafs.mkfs(f, 8, 'C', undefined, true);
  const v = new hydrafs.Volume(f);
  v.put('t_c', fs.readFileSync(path.join(ROOT, 'obj', 'tests', 't_c.hyx')));
  v.put('t_printf', fs.readFileSync(path.join(ROOT, 'obj', 'tests', 't_printf.hyx')));
  for (const n of ['t_c.exp', 't_ckid.bp']) v.put(n, fs.readFileSync(path.join(ROOT, 'obj', 'tests', n)));
  v.close();
  return [imageCard(0, f, 16384)];
}
const C_CHECKS = 34;                                          // (t_c's)

// The test runner (sim/test.js) run with args, its output slow to go (lib/slowout.js), and its tests' processes'.  OUT:
// what's wrong: its status not 0, or its last line not `last`
function runnerSaid(args, last) {
  const slow = '--require "' + path.join(__dirname, 'lib', 'slowout.js').replace(/\\/g, '/') + '"';
  const p = require('child_process').spawnSync(process.execPath, [path.join(ROOT, 'sim', 'test.js'), ...args],
    { encoding: 'utf8', env: Object.assign({}, process.env, { NODE_OPTIONS: ((process.env.NODE_OPTIONS || '') + ' ' + slow).trim() }) });
  const end = p.stdout.trimEnd().split(/\r?\n/).pop();
  return p.status === 0 && end.startsWith(last) ? [] : ['sim/test.js ' + args.join(' ') + ': status ' + p.status + ', its last line "' + end.slice(0, 200) + '", not "' + last + '"' + (p.stderr ? '; ' + p.stderr.slice(0, 300) : '')];
}

module.exports = {
  IRQ_OFF_MAX,
  tests: [
    {
      name: 'base', what: 'the base boots: POST, ser in task F, wozmon (the monitor) in task 1 as init, its prompt',
      init: 'wozmon', cycles: 20e6,
      expect: ['Hydra-16: kernel ABI 2', 'POST ok', 'task F: ser', 'task 1: wozmon', 'Hydra-16 monitor (Woz\'s)', '\nT1 00> '],
    },
    {
      name: 'runout', what: 'the test runner\'s own end (sim/test.js\'s leave): with its output slow to go, as a full pipe\'s on Linux, all of it is out before its process ends (its last reports and the count were lost, 2026-12-28): a test in its process, two in processes of their own, and --list',
      init: 'wozmon', cycles: 20e6, expect: ['POST ok'],
      check: () => [...runnerSaid(['base', '-j', '1'], 'all 1 tests passed'), ...runnerSaid(['base', 'post-15', '-j', '2'], 'all 2 tests passed'),
        ...runnerSaid(['base', 'post-15', '--list'], '2 of ')],
    },
    {
      name: 'post-15', what: 'POST and the kernel\'s count with fifteen RAM modules (a 2.0A board\'s four memory cards), each one\'s first bank tested',
      init: 'wozmon', cycles: 20e6, machine: { modules: 15 },
      expect: [' 00:0/00/0000 10:0/00/0000 20:0/00/0000 30:0/00/0000 40:0/00/0000 50:0/00/0000 60:0/00/0000 70:0/00/0000 80:0/00/0000 ' +
        '90:0/00/0000 A0:0/00/0000 B0:0/00/0000 C0:0/00/0000 D0:0/00/0000 E0:0/00/0000\nPOST ok', 'RAM modules: 0F', 'T1 00> '],
    },
    {
      name: 'rom128', what: 'a 2.0A board with a 128K BIOS ROM chip (an SST39SF010A: the image cut short): its page 32 is page 0 and its page 64 too, and POST finds no W line bad for it',
      init: 'wozmon', cycles: 20e6, jsOnly: BIOS_JS_ONLY, get machine() { return { board: '2.0A', bios: bios20().subarray(0, 0x20000) }; },
      expect: [' W:0\n', 'POST ok', 'T1 00> '],
    },
    {
      name: 'post-w', what: 'POST on a 2.0A board: a W line above W3 (W4: its page reads as page 0, the page number\'s byte) is bad, and said in two digits',
      init: 'wozmon', cycles: 20e6, jsOnly: BIOS_JS_ONLY, get machine() { const b = bios20(); b[17 * 4096 - 1] = 0; return { board: '2.0A', bios: b }; },
      expect: [' W:10\n', 'POST found faults: W lines', 'T1 00> '],
    },
    {
      name: 'hwt', what: 'the hardware test (a T typed during POST), all its tests, quick, on the board as it is: every one passes; a 2.0A\'s 128 BIOS pages, both its speeds, its ports\' and its time chip',
      init: 'wozmon', cycles: 100e6, machine: { input: 'TāA' },
      expect: ['Hydra-16 hardware test', 'hwtest: all passed'],
      check: (m, out) => hwtShows(out, ['CPU ................ ok', 'shared RAM ......... ok', 'task RAM ........... ok', 'RAM modules ........ 0 1 2 ', 'paged ROM .......... ok',
        ...(m.board === '2.0A' ? ['BIOS ROM ........... 128 pages ok', 'CPU clock .......... 7.16 MHz, slow 3.58, slot 0 7.16 ok', 'devices 6F (time chip ']
          : ['BIOS ROM ........... ok', 'CPU clock .......... 3.58 MHz ', 'no devices ok'])]),
    },
    {
      name: 'hwtwdc', what: 'the hardware test with a WDC W65C51N, whose TDRE is always set: a character\'s time after each at either board\'s clock (its menu whole), and slot 0 slow without J5',
      init: 'wozmon', cycles: 20e6, machine: { acia: 'wdc', j5: false, input: 'TāSāKāC' },
      expect: ['X  slot cards            H  hold a task (probe)    M  probe a RAM module', 'serial port (ACIA) . WDC 65C51 (TDRE always set) ok', 'I2C bus ............ '],
      check: (m, out) => m.board === '2.0A' ? hwtShows(out, ['slow 3.58, slot 0 3.58 ok']) : [],
    },
    {
      name: 'hwtprobe', what: 'the hardware test\'s M, a RAM module that isn\'t there: its select named by its memory slot\'s contact, or a 1.8D\'s card header\'s pin',
      init: 'wozmon', cycles: 20e6, machine: { modules: 3, input: 'TāMĀ4Ā Ā' },
      expect: ['nothing answers: it reads 80 whatever is written', 'released', 'hwtest: failed: 1'],
      check: (m, out) => hwtShows(out, m.board === '2.0A' ? ['4 memory slot 1 (J2), chip 1\n  data lines (contacts 4-18, even): nothing', 'check its select, contact 34 (nBRC4_S)']
        : ['data lines (J2 pins 1-8): nothing', 'check its select, J1 pin 22 (nBRC4_S)']),
    },
    {
      name: 'hwtbios', what: 'the hardware test\'s 7 on a 2.0A: a W line stuck low (W5: each page above reads as another, whole), eight pages told',
      init: 'wozmon', cycles: 20e6, jsOnly: BIOS_JS_ONLY, get machine() { return { board: '2.0A', bios: wStuck(bios20(), 5, 4096), input: 'Tā7' }; },
      expect: ['hwtest: failed: 1'],
      check: (m, out) => hwtShows(out, ['FAIL page 20 (W line 5) page 21 (W line 5)', 'page 27 (W line 5) (stopped at 8 faults)\n']),
    },
    {
      name: 'hwtbios128', what: 'the hardware test\'s 7 on a 2.0A with a 128K chip (32 pages) and a bad byte in a page the kernel doesn\'t use',
      init: 'wozmon', cycles: 20e6, jsOnly: BIOS_JS_ONLY, get machine() { return { board: '2.0A', bios: badByte(bios20(), 0x1F800).subarray(0, 0x20000), input: 'Tā7' }; },
      expect: ['hwtest: failed: 1'],
      check: (m, out) => hwtShows(out, ['FAIL page 1F\n']),
    },
    {
      name: 'hwtbios18', what: 'the hardware test\'s 7 on a 1.8D: a bad byte in the upper half of a page (the fixed page\'s copy there)',
      init: 'wozmon', cycles: 20e6, jsOnly: BIOS_JS_ONLY, get machine() { return { board: '1.8D', bios: badByte(images.bios(ROOT, images.built(ROOT), '1.8D'), 0x177F0), input: 'Tā7' }; },
      expect: ['hwtest: failed: 1'],
      check: (m, out) => hwtShows(out, ['FAIL page B (F000-FEFF)\n']),
    },
    {
      name: 'wozmon', what: 'the monitor on ser (raw): examine (the reset vector), store and a block, L\'s instructions and K\'s bytes, R (a program calling PUTC), Ctrl-C out of a loop and a BRK\'s note (the prompt again), Escape, Backspace, lower case',
      init: 'wozmon', cycles: 120e6,
      // (ā: a prompt.  1040: lda #$48, jsr PUTC, lda #$49, jsr PUTC, rts; 1050: jmp 1050; 1060: brk)
      get machine() {
        return { input: 'āFFFC.FFFD\r' + 'ā1000: 11 22 33\r' + 'ā1000.1002\r' +
          'ā1010: A9 41 8D 00 20 60\r' + 'āL 1010.1015\r' + 'āK 1010\r' +
          'ā1040: A9 48 20 ' + call('PUTC') + ' A9 49 20 ' + call('PUTC') + ' 60\r' + 'ā1040R\r' +
          'ā1050: 4C 50 10\r' + 'ā1050R\rĀ\x03' + 'ā1060: 00 00\r' + 'ā1060R\r' +
          'ā123\x1b' + 'ā1000.100X\b2\r' + 'ā2bcd: 5a\r' + 'ā2BCD\r' };
      },
      expect: ['T1 00> FFFC.FFFD\nFFFC: 00 F0\n', '1000.1002\n1000: 11 22 33\n',
        'L 1010.1015\n1010: A9 41     lda #$41\n1012: 8D 00 20  sta $2000\n1015: 60        rts\n', 'K 1010\n1010: A9\n',
        '1040R\n1040: A9HI\nT1 00> ', '1050R\n1050: 4C\nT1 00> 1060', '1060R\n1060: 00\nT1 00> 123\\\nT1 00> ',
        '\n1000: 11 22 33\nT1 00> 2bcd: 5a', '2BCD\n2BCD: 5A\nT1 00> '],
    },
    {
      name: 'wozpolled', what: 'the monitor with no console driver (no ser): the kernel\'s polled bring-up console; examine, store, a block, R',
      init: 'wozmon', without: ['ser'], cycles: 60e6,
      get machine() {
        return { input: 'āFFFC.FFFD\r' + 'ā1000: 11 22 33\r' + 'ā1000.1002\r' + 'ā1040: A9 48 20 ' + call('PUTC') + ' 60\r' + 'ā1040R\r' + 'ā' };
      },
      expect: ['task 1: wozmon', 'T1 00> FFFC.FFFD\nFFFC: 00 F0\n', '1000.1002\n1000: 11 22 33\n', '1040R\n1040: A9H\nT1 00> '],
      check: (m, out) => out.includes(': ser') ? ['ser started'] : [],
    },
    // ---- The kernel's (HydraOS's until the base had its own: a test module as init, kdev and ser around it)
    {
      name: 'note', what: 'notes: the defaults, handlers, a note to oneself, WAIT ended by one, one taken as each quick call ends (not with IRQs off, nor while the task holds the CPU), a kill in a handler, note groups',
      init: 't_note', modules: ['t_child'], cycles: 40e6,
    },
    {
      name: 'exec', what: 'EXEC: its errors (the caller goes on), a program replaced in its task (its parent\'s WAIT gets the new one\'s status), the fds kept, the old note handler gone',
      init: 't_exec', modules: ['t_child'], cycles: 30e6,
    },
    {
      name: 'args', what: 'long argument lists, to ARGS_LONG bytes, by SPAWN and by EXEC (the list moved up, down or not at all): each whole in the new program\'s own memory, its break past it, TASKREAD\'s copy cut to fit; one too long, or a program with no room for it, refused, and the caller goes on',
      init: 't_args', modules: ['t_argc', 't_argf'], cycles: 60e6,
    },
    {
      name: 'drvstart', what: 'DRIVER_START: a driver started after the boot, its device there as the call ends, its arguments (a boot driver\'s none); its errors (not there, a program, the arguments, its init\'s, no task) and its task free again; an init that goes on (SRV_NAP), its naps their length though it\'s called as they begin, and one that never ends',
      init: 't_drvstart', modules: ['t_late'], cycles: 60e6,
    },
    {
      name: 'file', what: 'files and servers: OPEN, READ, WRITE, SEEK, STAT, DUP; text, ctl, data, directories; waiting',
      init: 't_file', modules: ['t_child', 't_srv'], cycles: 40e6,
    },
    {
      name: 'fdwait', what: 'FD_WAIT: a look, a time, a byte in a pipe (and one that came just before the wait), no limit, two servers at once, a note, no files, each error, 16 files, 4 servers, a server that ends; a thousand kicks at odd moments, none missed',
      init: 't_fdwait', modules: ['t_srv', 't_late'], cycles: 160e6,
      budgets: [
        { what: 'FD_WAIT, a look at one file', from: '<look1', to: 'look1>', per: 1000, max: 500 },
        { what: 'FD_WAIT, a look at four files of four servers', from: '<look4', to: 'look4>', per: 1000, max: 1080 },
      ],
    },
    {
      name: 'alarm', what: 'ALARM (docs/design/plans/SCOPES.md, step 7b): the note alarm at its time, in a loop that makes no call and in one that only sleeps; one in place of another, and none; SLEEP, SEM_WAIT, WAIT and FD_WAIT not ended by one; another note beside it; the tick count\'s turns, a time long past; the default (142); gone after EXEC; its error; what one that\'s on costs a tick',
      init: 't_alarm', modules: ['t_child'], cycles: 120e6,
      budgets: [{ what: 'a task whose alarm is on, a tick', from: '<on', to: 'on>', minus: ['<off', 'off>'], per: 40, max: 150 }],
      start(m) { ticksSet(m, { a: 0xFFC0, b: 0xFFFFC0, c: 0x12345, d: 0x12345 + 40000 }); },
    },
    {
      name: 'readnow', what: 'READ_NOW: a read of what\'s there now, of a fd opened to wait (E_AGAIN, at once), a pipe\'s end among them; the fd still waits in a READ; a pipe and a server waited for at once; each error; a thousand bytes from a busy child, in order',
      init: 't_readnow', modules: ['t_srv'], cycles: 60e6,
    },
    {
      name: 'pack', what: 'compressed streams (docs/design/plans/COMPRESS.md, step 1): COMPRESS and O_COMPRESS, a pipe packed at one end and unpacked at the other; READ_NOW and FD_WAIT; its end, and the bytes after it; the PC\'s streams read, and the PC reading its; not a stream, cut short, damaged; a note as it waits; buffers in the window; the errors, no memory; 28,000 bytes from children in pieces of all sizes; two tasks at one stream; the time it takes',
      init: 't_pack', modules: ['t_srv'], cycles: 200e6,
      budgets: [
        { what: 'a compressed stream written, 4096 bytes of code (1024 a WRITE), a byte', from: '<pack', to: 'pack>', minus: ['<b0', 'b0>'], per: 4096, max: 145 },
        { what: 'through a pipe, 4096 bytes of code (512 at a time), packed and unpacked, a byte', from: '<pipe', to: 'pipe>', minus: ['<b0', 'b0>'], per: 4096, max: 340 },
        { what: 'a byte written to one and read from it', from: '<small', to: 'small>', minus: ['<b0', 'b0>'], per: 64, max: 21500 },
      ],
      check(_, out) {
        const m = /stream: ([0-9A-F]+)/.exec(out), want = 'One fish, two fish, red fish, blue fish. This one has a little star, this one has a little car.\n';
        if (!m) return ['no stream for the PC'];
        try { const got = unpack(Buffer.from(m[1], 'hex')).toString('latin1'); return got === want ? [] : ['the PC reads the Hydra\'s stream as ' + JSON.stringify(got)]; }
        catch (e) { return ['the PC can\'t read the Hydra\'s stream: ' + e.message]; }
      },
    },
    {
      name: 'ns', what: 'namespaces: BIND, MOUNT, UNMOUNT, unions and union directories, CHDIR, clean names, inheritance',
      init: 't_ns', modules: ['t_child', 't_srv'], cycles: 40e6,
    },
    {
      name: 'path', what: 'paths of 127 characters (PATH_MAX): OPEN, STAT, CREATE, REMOVE, CHDIR, a relative name after a long current directory, a child\'s; FD2PATH, TR_FD and /proc/N/fd with one; 128 refused; a mount point and a bound path of 63 (MOUNT_MAX), and 64 refused with the namespace as it was; what an OPEN and a SPAWN take',
      init: 't_path', modules: ['t_child', 't_srv', 't_long'], cycles: 60e6,
      budgets: [
        { what: 'OPEN and CLOSE, a name of 12 characters', from: '<open12', to: 'open12>', per: 32, max: 30500 },
        { what: 'OPEN and CLOSE, a name of 60 characters', from: '<open60', to: 'open60>', per: 32, max: 41000 },
        { what: 'OPEN and CLOSE, a relative name (5 characters, in a directory of 7)', from: '<openrel', to: 'openrel>', per: 32, max: 32500 },
        { what: 'OPEN and CLOSE, a # name of 9 characters', from: '<opendev', to: 'opendev>', per: 32, max: 15500 },
        { what: 'SPAWN and WAIT, a program that ends at once', from: '<spawn', to: 'spawn>', per: 8, max: 58500 },
        { what: 'SPAWN and WAIT, from a directory of 100 characters', from: '<spawnlong', to: 'spawnlong>', per: 8, max: 65000 },
      ],
    },
    {
      name: 'proc', what: '/proc/N\'s mem (its RAM, bank, ROMs, the I/O area), ram (its banks), regs, env, note and fd (FD2PATH, TR_FD); ctl\'s stop and start; the kernel task\'s and a driver\'s refused',
      init: 't_proc', modules: ['t_child'], cycles: 40e6,
      machine: { modules: 3 },                                // (Its ram's length and end: three RAM modules', the board's, whatever HYDRA_MODULES says)
    },
    {
      name: 'env', what: 'environments: ENV_GET, ENV_PUT, ENV_DEL, ENV_NAME, a child\'s copy, #e (/env) as files',
      init: 't_env', modules: ['t_child'], cycles: 40e6,
    },
    {
      name: 'kmesg', what: 'the kernel\'s messages: KMESG (the boot\'s banner first, at offsets, the ring full: its last KMESG_SIZE) and /dev/kmesg (kdev\'s #n/kmesg) read in parts',
      init: 't_kmesg', cycles: 60e6,
    },
    {
      name: 'mem', what: 'memory: BREAK, pages, banks, a shared segment between tasks (and kcopy from it); #r (raw RAM, init\'s); #s (a segment by name)',
      init: 't_mem', modules: ['t_child'], cycles: 30e6,
      machine: { modules: 3 },                                // (BANKS and BANKS_ALLOC's limits: three RAM modules', the board's)
    },
    {
      name: 'sem', what: 'semaphores: counts and mutexes, waits ended by a release, a free and a note, a task\'s end; one given to a task that waits, its own before it runs: the giver can\'t take it back, and a note, a kill, a free or its time come just then; a timed wait (SEM_WAIT), its time come and ended by a release; GETPPID',
      init: 't_sem', cycles: 30e6,
    },
    {
      name: 'speed', jsOnly: 'its check reads the tasks\' RAM, which the danlang emulator doesn\'t give', what: 'SPEED: this task\'s speed asked, set and put back, kept through far calls and switches; twice the work in the same ticks fast as slow; a slow task\'s children slow (SPAWN, EXEC), a child\'s own speed no other task\'s, a driver fast whoever started it (a 1.8D board: always slow)',
      init: 't_speed', modules: ['t_late'], cycles: 30e6,
      // (Each task's W in its frame, FR_W past its stack pointer (TK_SP): layout.inc.  Init has ended)
      check(m) {
        const f = [];
        let late = 0;
        for (let t = 1; t < 16; t++) {
          const r = m.taskRam[t], name = String.fromCharCode(...r.subarray(0x230, 0x23C)).split('\0')[0];
          if (name === 't_late') { late++; if (r[0x100 + r[0x80] + 3] & 0x80) f.push('t_late, started by a slow task, is slow'); }
        }
        if (late !== 1) f.push('t_late not there (' + late + ')');
        return f;
      },
    },
    {
      name: 'fore', what: 'the foreground (TASKFORE, TF_FORE): itself, a child, not the kernel task, a driver, a free task or its parent; the flag in TASKINFO; a foreground task busy for good beside one in the background, which still has its turns (a tick in every FORE_RUN + 1) and ends; the flag gone with the task; a foreground task calling a server for good (the console, kept in the foreground FORE_SRV ticks after each call), the background still ending in its time',
      init: 't_fore', cycles: 80e6,
    },
    {
      name: 'fair', what: 'a server\'s callers take turns: a task that waits for a busy server beside one that calls it again and again, beside two, and beside one in the foreground, has it within a call or so of each (the foreground\'s: its turn), though the server is busy at every tick; and they have their turns',
      init: 't_fair', modules: ['t_srv'], cycles: 40e6,
    },
    {
      name: 'semfair', what: 'the tasks waiting for a semaphore take turns: a mutex beside a task that takes it again as soon as it gives it back, beside two, and beside one in the foreground, though it\'s held at every tick; a count given one by one to two that wait: half each',
      init: 't_semfair', cycles: 40e6,
    },
    {
      name: 'xcall', what: 'XCALL: a library module\'s routines (t_lib), registers and flags both ways, its bank and back, a system call from it',
      init: 't_xcall', modules: ['t_lib'], cycles: 10e6,
    },
    {
      name: 'banks', what: 'a module of two banks: calls between them (FAR2, FAR1), registers and C, each bank\'s data',
      init: 't_bank2', cycles: 10e6,
    },
    {
      name: 'banks3', what: 'a module of three banks: calls from any bank to any (FARN), registers and C, each bank\'s data, each bank set again',
      init: 't_bank3', cycles: 10e6,
    },
    {
      name: 'kcopy', what: 'spike S2: copying between tasks',
      init: 't_kcopy', cycles: 40e6,
      budgets: [{ what: 'kcopy, 4096 bytes (DBG_KCOPY)', from: '<kc', to: 'kc>', per: 4096, max: 40.1 }],
    },
    {
      name: 'spi', what: 'SPI and #S (storage): transactions, kept bytes, modes 0 and 3, one open at a time, the time a byte takes',
      init: 't_spi', modules: ['storage'], cycles: 30e6, machine: { spiEcho: [3, 9] },
      // (The bit loops, on either board: 18 cycles a bit in, 33 out; the rest is the request and the copy to or from the client.  At
      // 7.16 MHz the receive loop is padded, 8 cycles a bit, to keep SCLK under an SD card's 400 kHz)
      budgets: [{ what: 'SPI, 256 bytes clocked in (READ), a byte', from: '<rx', to: 'rx>', minus: ['<b0', 'b0>'], per: 256,
        max: o => o.clock === 2 ? 280 + 64 : 280 },
        { what: 'SPI, 256 bytes sent (WRITE), a byte', from: '<tx', to: 'tx>', minus: ['<b0', 'b0>'], per: 256, max: 430 }],
    },
    {
      // (A card: the bit loops, 144 cycles a byte in; the old system's was 298 cycles a byte, in 256-byte reads.  A 2.0A's
      // shift register, 24)
      name: 'disk', what: 'the disks (storage): #d, the ROM disk, SD cards (SDHC and SDSC), RAM disks, their ctl files, the time a byte takes',
      init: 't_disk', modules: ['storage'], romfs: ROM_FILES, cycles: 60e6, machine: { sd: DISK_CARDS, spiEcho: [3] },
      // (A card's block read is kept in the storage driver's cache too: about 16 cycles a byte more)
      budgets: [{ what: 'a card, 4096 bytes read (8 blocks), a byte', from: '<card', to: 'card>', minus: ['<b0', 'b0>'], per: 4096,
        max: o => o.clock === 2 ? 115 : 300 },
        { what: 'the same again, from the cache, a byte', from: '<hit', to: 'hit>', minus: ['<b0', 'b0>'], per: 4096, max: 80 },
        { what: 'a RAM disk, 4096 bytes read, a byte', from: '<ram', to: 'ram>', minus: ['<b0', 'b0>'], per: 4096, max: 70 }],
      check() {
        const f = [], c0 = DISK_CARDS[0].data, c1 = DISK_CARDS[1].data;
        const has = (d, at, text) => [...text].every((ch, i) => d[at + i] === ch.charCodeAt(0));
        if (!has(c0, 508, '0123456789')) f.push('card 0: not 0123456789 at 508 (across blocks 0 and 1)');
        if (!c0.subarray(4096, 4608).every(b => b === 0x5A)) f.push('card 0: block 8 not all Z');
        if (!has(c0, 2048 * 512 - 2, 'en')) f.push('card 0: not "en" at its end');
        if (c0[512 + 10] !== ((7 + 10) & 0xFF)) f.push('card 0: block 1 changed past the write');
        if (!has(c1, 5 * 512 + 10, 'sdsc')) f.push('card 1: not sdsc at byte 10 of block 5');
        return f;
      },
    },
    {
      name: 'fs', what: 'HydraFS (#f): files and directories, create, write, holes, remove, rename, a length, format, label, check, old cards, mounts',
      init: 't_fs', modules: ['storage'], romfs: ROM_FILES, cycles: 600e6,
      get machine() { this.cards = fsCards(); return { sd: this.cards }; },
      budgets: [{ what: 'a HydraFS file, 8192 bytes read from a card (512 a READ), a byte', from: '<file', to: 'file>', minus: ['<b0', 'b0>'],
        per: 8192, max: o => o.clock === 2 ? 110 : 290 }],
      check() {
        const f = [];
        for (const c of this.cards) c.save();
        const text = (v, p) => { const e = v.tryWalk(p); return e ? v.read(e).toString('latin1') : null; };
        const each = (i, what) => { const v = new hydrafs.Volume(this.cards[i].file); for (const p of v.check()) f.push('card ' + i + ': ' + p); what(v); v.close(); };
        each(0, v => {
          if (text(v, 'renamed.txt') !== 'trunc') f.push('card 0: renamed.txt isn\'t "trunc"');
          if (v.tryWalk('new.txt') || v.tryWalk('dir')) f.push('card 0: new.txt or dir is still there');
          if (text(v, 'hello.txt') !== 'hello, hydrafs\n') f.push('card 0: hello.txt changed');
        });
        each(1, v => {
          if (v.label !== 'NEW NAME') f.push('card 1: its label is "' + v.label + '"');
          if (v.version !== 1) f.push('card 1: version ' + v.version + ' (a full format makes version 1)');
          if (text(v, 'a.txt') !== 'on card 1') f.push('card 1: a.txt isn\'t "on card 1"');
        });
        for (const i of [2, 3]) each(i, v => { if (text(v, 'hydra.txt') !== 'from reborn') f.push('card ' + i + ': hydra.txt isn\'t "from reborn"'); });
        each(4, () => {});
        each(5, () => {});
        each(6, v => {
          if (v.label !== 'BIG' || v.version !== 2) f.push('card 6: label "' + v.label + '", version ' + v.version + ' (BIG, 2)');
          if (text(v, 'big.txt') !== 'on a big card') f.push('card 6: big.txt isn\'t "on a big card"');
        });
        return f;
      },
    },
    {
      name: 'pieces', what: 'compressed files (docs/design/plans/COMPRESS.md, step 2): read from start to end, in pieces of all sizes, from anywhere, against the same files plain; a buffer in the window; none, 1, 4,096, 4,097 bytes, zeros, noise; a map in two parts; the ROM disk\'s; its stat, its bank, no memory; a mode set; a damaged piece; the time it takes',
      init: 't_pieces', modules: ['storage'], romfs: PIECES_ROM, cycles: 900e6,
      get machine() { this.cards = piecesCard(); return { sd: this.cards }; },
      budgets: [{ what: 'a compressed file, 16K of text read from a card (512 a READ), a byte', from: '<pz', to: 'pz>', minus: ['<b0', 'b0>'],
        per: 16384, max: o => o.clock === 2 ? 130 : 200 }],
      check() {
        this.cards[0].save();
        const v = new hydrafs.Volume(this.cards[0].file), f = v.check().filter(p => !/^\/bad\.z: piece 1 is damaged/.test(p));
        if (v.version !== 3) f.push('the card is version ' + v.version);
        if (v.tryWalk('zeros.z')) f.push('zeros.z is still there');
        if (!v.walk('k4.z').packed) f.push('k4.z isn\'t compressed any more');
        v.close();
        return f;
      },
    },
    {
      name: 'zwrite', what: 'compressed files written (docs/design/plans/COMPRESS.md, step 3): 200 writes, lengths and reads done to a file and its plain twin; writes all over a long one; a far end; two fds, one bank; append-only; directories whose files are compressed; a version 2 card made version 3; a full card; the time it takes; and the cards as they were after each block written: sound, every piece there',
      init: 't_zwrite', modules: ['storage'], cycles: 4000e6,
      get machine() { this.cards = zwriteCards(); return { sd: this.cards }; },
      budgets: [{ what: 'a compressed file, 16K of text written to a card (512 a WRITE), a byte', from: '<zw', to: 'zw>', minus: ['<rd', 'rd>'],
        per: 16384, max: o => o.clock === 2 ? 220 : 350 }],
      check() {
        const f = [];
        this.notes = [];
        this.cards.forEach((c, i) => {
          f.push(...everyWrite(c, this.notes).map(x => 'card ' + i + ': ' + x));
          c.save();
          const v = new hydrafs.Volume(c.file);
          for (const p of v.check()) f.push('card ' + i + ': ' + p);
          if (v.version !== 3) f.push('card ' + i + ' is version ' + v.version);
          if (!i) for (const [n, z] of [['p', 'p.z'], ['far', 'far.z'], ['gap', 'gap.z']]) {
            const p = v.walk(n), q = v.walk(z);
            if (p.packed || !q.packed) f.push(z + ' isn\'t compressed, or ' + n + ' is');
            if (!v.read(p).equals(v.read(q))) f.push(n + ' and ' + z + ' differ');
          }
          v.close();
        });
        return f;
      },
    },
    {
      name: 'runalarm', what: 'ALARM and RUN (docs/design/plans/SCOPES.md, step 7b): the caller\'s alarm waits while a program runs in its task and comes once it has ended; a program\'s own ends it (142), and is not its caller\'s; one it leaves on is gone with it',
      init: 't_runal', modules: ['storage'], cycles: 100e6,
      get machine() { return { sd: alarmCard() }; },
    },
    {
      name: 'load', what: 'SPAWN by path and the loader: modules in place (#m/bin), RAM programs from a card (arguments, fd maps), errors',
      init: 't_load', modules: ['storage', 't_child'], cycles: 200e6,
      get machine() { return { sd: loadCard() }; },
      // (A name through /bin looks in the card's bin first: its directories come from the storage driver's cache)
      get budgets() {
        const n = BIG_LENGTH();
        return [{ what: 'a RAM program loaded from a card (t_big, ' + n + ' bytes: SPAWN to its first instruction), a byte', from: '<big', to: 'big>',
          per: n, max: o => o.clock === 2 ? 320 + 64 : 320 },
        { what: 'the same from the RAM disk, a byte', from: '<rbig', to: 'rbig>', per: n, max: 90 },
        // (A mark is seen as its text goes out on the line, at the boot's 9600, from the kernel's console (t_load has no
        // fds).  That waits a character's time after each byte (5,120 cycles; on a 2.0A board 8,960, its clock twice as
        // fast) once the console driver has the ACIA's receive interrupt on, so a time here is the work's own, and one such
        // wait more for each character its end mark has past the baseline's (msp> four, b0> three).  SPAWN's own grows with
        // the ROM's modules, a hundred cycles or more each: with the base's it's 42,601 with the wait, 45,574 on a 2.0A
        // (2026-12-27; in HydraOS's ROM, where this test was, 50,656 and 53,542, or some 1,500 more by what else fell in it))
        { what: 'SPAWN of a module in place (#m/t_child), the caller\'s time', from: '<msp', to: 'msp>', minus: ['<b0', 'b0>'],
          per: 1, max: o => o.clock === 2 ? 48000 : 45000 },
        { what: 'the same by /bin/t_child (the card\'s bin first, then #m/bin)', from: '<sp', to: 'sp>', minus: ['<b0', 'b0>'], per: 1,
          max: 80000 }];
      },
    },
    {
      name: 'cbase', area: 'cbase', what: 'the C library\'s core (sdk/c) on the base alone (tests/ram/t_c, from a card, on samples/tinyos): arguments, printf and ' +
        'scanf, files, directories, errors, the heap, the time, the environment, tasks, semaphores, the namespace, a signal, RAM banks, a bank program, a segment; printf\'s width, precision and flags as C has them (tests/ram/t_printf)',
      jsOnly: TINYOS_JS_ONLY, init: 'init', cycles: 160e6,
      image: () => fs.readFileSync(path.join(ROOT, 'samples', 'tinyos', 'bin', 'prom0.bin')),
      get machine() { return { prompts: ['$ '], sd: cCard(), input: '\u0101/sd/0/t_c a bc\r\u0101/sd/0/t_printf\r\u0101' }; },
      expect: ['\nt_c: 0 failed\n$ ', '/t_printf\nt_printf: 0 wrong\n$ '],
      check: (m, out) => {
        const t = out.replace(/\r/g, ''), n = (t.match(/^ok - /gm) || []).length, bad = t.match(/^not ok - .*/gm) || [];
        return [...bad, ...(n === C_CHECKS ? [] : [n + ' checks passed, not ' + C_CHECKS])];
      },
    },
    ...require('../samples/tinyos/test.js').tests.map(t => Object.assign(t, { jsOnly: TINYOS_JS_ONLY })),   // (The sample system: its own ROM, its test)
  ],
};
