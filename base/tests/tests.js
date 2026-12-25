// ****************************************************************************
// tests.js - the base's regression tests (sim/test.js runs them; HydraOS's runner too, before its own): each boots
// the base's paged ROM image (modules/rom.txt: ser, wozmon; less its without, with its own modules: tests/mod's), its
// init, and is judged on its output (expect: every one of these in it; or its init's "PASS"/"FAIL" line, and its "ok"
// and "not ok" lines), its budgets, and its own checks (check).  Input: machine.input, as run.js --input's: ā waits
// for a prompt (the output ending with "> "), Ā for 2M cycles.
'use strict';
const fs = require('fs');
const path = require('path');

const BIOS_JS_ONLY = 'its BIOS ROM is bytes made here, and the danlang emulator reads a file';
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

module.exports = {
  IRQ_OFF_MAX,
  tests: [
    {
      name: 'base', what: 'the base boots: POST, ser in task F, wozmon (the monitor) in task 1 as init, its prompt',
      init: 'wozmon', cycles: 20e6,
      expect: ['Hydra-16: kernel 0.1, ABI 2', 'POST ok', 'task F: ser', 'task 1: wozmon', 'Hydra-16 monitor (Woz\'s)', '\nT1 00> '],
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
      name: 'speed', what: 'SPEED: this task\'s speed asked, set and put back, kept through far calls and switches; twice the work in the same ticks fast as slow; a slow task\'s children slow (SPAWN, EXEC), a child\'s own speed no other task\'s, a driver fast whoever started it (a 1.8D board: always slow)',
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
  ],
};
