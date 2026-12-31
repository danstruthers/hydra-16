// ****************************************************************************
// clib.js - the C library's tests.  (../tests.js takes them in after its own; what an entry has is told there)
'use strict';
const fs = require('fs');
const path = require('path');

// t_clib (tests/ram: the library at its edges; or t_printf, prog), copied to /ram first, then each of lines typed at rc: [the line, what's
// under it (null: nothing), and keys typed after it (else none)].  clib 'rom': the one linked with the library in the
// paged ROM (obj/clib/rom: build.js's clibTests), else with its own copy
const built = (n, clib) => () => fs.readFileSync(path.join(__dirname, '..', '..', 'obj', ...(clib ? ['clib', clib] : ['tests']), n));
const at = (lines, clib, prog = 't_clib') => ({
  init: 't_rc', clib,
  pc: { files: { [prog + '.hyx']: built(prog + '.hyx', clib) } },
  machine: { input: [['cp /pc/' + prog + '.hyx /ram/' + prog + '; cd /ram; echo copied'], ...lines].map(l => '\u0101' + l[0] + '\r' + (l[2] || '')).join('') },
  expect: lines.map(l => '% ' + l[0] + '\n' + (l[1] === null ? '' : l[1] + '\n') + '%')
});

// The lines, for the tests of both
const ARGS = [
  ['./t_clib args', 'argc 2, the last args, NULL 1'],
  ['x=(a b c d e f g h i j k l m n o p q r s t u v w x y z); ./t_clib args $x $x $x', 'argc 80, the last z, NULL 1'],
];
const PRINTF = [['./t_printf', 't_printf: 0 wrong']];
const FILES = [
  ['./t_clib files | grep -v \'^ok\'', 'files: 0 failed'],
  ['./t_clib close z', 'write 10, close 0, errno 0, closed 1\nfputs 0, fclose 0, errno 0, closed 1'],
  ['./t_clib bye 2 >o; cat o', 'main, 0 refused\nbye\nbye'],
  ['./t_clib bye 6 >o; cat o', 'main, 1 refused\nbye\nbye\nbye\nbye\nbye'],
  ['./t_clib bye 1', 'main, 0 refused\nbye'],
  ['./t_clib none | grep -v \'^ok\'', 'none: 0 failed'],
  ['./t_clib mine; ./t_clib heap', 'x\nmine: 2\nheap: used up, 0 wrong'],
  ['./t_clib abort; echo $status', 'ABNORMAL PROGRAM TERMINATION\nbye\n3'],
];
// (num's handler sees the bank its signal came in, the numbers'; in the ROM's the C library's, put there for it)
const signals = bank => [
  ['./t_clib note', 'note: 0 wrong'],
  ['./t_clib out', Array.from({ length: 100 }, (_, i) => (i + 1) + ' a line of the output').join('\n') + '\nout: ferror 0, notes 1'],
  ['./t_clib sys', 'sys: 3, notes 1'],
  ['./t_clib num', 'num: 0 wrong, 0 of the handler\'s; signals; in ' + bank + ' bank'],
  ['./t_clib in', 'one\n[111]ready\n-1, EINTR 1, ferror 0, feof 0\ntwo\ntwo\n', '\u0100one\r\u0100\u0100\x03\u0100two\r'],
];
// A program linked with the library in the ROM, on a ROM that hasn't it, or has an older one
const REFUSED = [
  ['./t_clib args', 'needs a newer ROM\'s C library'],
  ['echo $status', 'needs a newer ROM\'s C library'],
  ['./t_clib args >o; wc -c o', 'needs a newer ROM\'s C library\n      0 o'],
];

// A C program made from bin/sdk/c alone, as docs/09-programming/c.md says to (its three commands, but for the paths),
// linked each way: obj/sdkc/sdkown.hyx and sdkrom.hyx.  OUT: { NAME: its image }
function sdkMade() {
  const HERE = path.join(__dirname, '..', '..'), OUT = path.join(HERE, 'obj', 'sdkc'), SDK = path.join(HERE, 'bin', 'sdk', 'c');
  const { CC65, cc65Home } = require('../../build.js'), { execFileSync } = require('child_process'), env = Object.assign({}, process.env, { CC65_HOME: cc65Home() });
  const run = (tool, ...args) => execFileSync(CC65.replace(/cc65(?=(\.exe)?$)/, tool), args, { cwd: OUT, env, stdio: 'pipe' });
  fs.mkdirSync(OUT, { recursive: true });
  fs.copyFileSync(path.join(SDK, 'samples', 'hello', 'hello.c'), path.join(OUT, 'hello.c'));
  run('cc65', '-t', 'none', '--cpu', '65C02', '-O', '-I', path.join(SDK, 'include'), 'hello.c');
  run('ca65', '--cpu', '65C02', 'hello.s');
  run('ld65', '-C', path.join(SDK, 'hydra.cfg'), '-o', 'sdkown.hyx', 'hello.o', path.join(SDK, 'lib', 'hydra.lib'));
  run('ld65', '-C', path.join(SDK, 'hydra-rom.cfg'), '-o', 'sdkrom.hyx', 'hello.o', path.join(SDK, 'lib', 'hydra-rom.lib'));
  return Object.fromEntries(['sdkown.hyx', 'sdkrom.hyx'].map(f => [f, fs.readFileSync(path.join(OUT, f))]));
}

// The list of the C library in the ROM (sdk/c/clib.def) as it is, and changed: the module made from each (obj/clibrom).
// OUT: { failures, notes }
function clibLists() {
  const HERE = path.join(__dirname, '..', '..'), OUT = path.join(HERE, 'obj', 'clibrom'), failures = [], notes = [];
  const build = require('../../build.js'), list = fs.readFileSync(path.join(HERE, 'sdk', 'c', 'clib.def'), 'latin1').split(/\r?\n/);   // (LF on a Linux checkout)
  const was = fs.readFileSync(path.join(HERE, 'obj', 'modules', 'clib.bin'));
  const ends = list.map(l => /^entry \$(\w+)/.exec(l)).filter(Boolean), next = parseInt(ends[ends.length - 1][1], 16) + 3;
  const open = list.filter(l => !/^release /.test(l));   // (The list with nothing fixed yet: the other rules, each tried)
  const more = names => [...list, ...names.map((n, i) => 'entry $' + (next + 3 * i).toString(16).toUpperCase() + ' ' + n)];
  const at = (re, from) => { const i = from.findIndex(l => re.test(l)); if (i < 0) throw new Error('clibrom: clib.def has no line like ' + re); return i; };
  const but = (re, line, from = list) => from.flatMap((l, i) => i !== at(re, from) ? [l] : line === null ? [] : [line]);
  const swapped = [/ _strlen$/, / _strcpy$/].map(re => list[at(re, list)]), other = l => swapped[1 - swapped.indexOf(l)].replace(/\$\w+/, /\$\w+/.exec(l)[0]);
  const FIXED = /the names above aren't those that release 2\.0 fixed: their sum is [0-9A-F]{8}, not [0-9A-F]{8} /;
  const make = (name, lines) => {
    const def = path.join(OUT, name, 'clib.def');
    fs.mkdirSync(path.dirname(def), { recursive: true });
    fs.writeFileSync(def, lines.join('\r\n'), 'latin1');
    try { return build.clibRom({ def, out: path.dirname(def), bank: true }); } catch (e) { return e.message; }
  };
  const same = make('same', list), one = make('more', more(['_strstr']));
  if (typeof same === 'string') failures.push('the list as it is: ' + same);
  else {
    if (!same.data.equals(was)) failures.push('the module made again isn\'t the build\'s');
    notes.push(same.entries + ' entries, ' + same.free + ' bytes of the bank free, ' + same.ram.data.free + ' and ' + same.ram.bss.free + ' of its RAM\'s');
  }
  if (typeof one === 'string') failures.push('an entry more: ' + one);
  else if (one.entries !== ends.length + 1) failures.push('an entry more: ' + one.entries + ' entries');
  for (const [name, lines, says] of [
    ['gone', but(/ _close$/, null), /the entry _read is at \$A04E, and its place in the table is \$A04B/],
    ['skip', [...list, 'entry $' + (next + 3).toString(16).toUpperCase() + ' _strstr'], /the entry _strstr is at .*, and its place/],
    ['twice', more(['_open']), /_open is in the list twice/],
    ['moved', but(/ ___errno$/, 'ram   $7C82 ___errno', open), /names that have moved[^]*___errno is at \$7C81, and the list has it at \$7C82/],
    ['none', more(['_nosuch']), /no part of the library has _nosuch/],
    ['unlisted', list.map(l => l.replace(/^(own .*) __filetab/, '$1')), /names not in clib\.def, of parts that are in the ROM: __filetab \(_file\.o\)/],
    ['kept', but(/ __hy_r$/, 'own   __hy_r', open), /own in clib\.def, and used by parts outside the ROM: .*__hy_r/],
    ['fixed', list.map(l => swapped.includes(l) ? other(l) : l), FIXED],   // (Two entries' names swapped: each address right, and every program wrong)
    ['fixedram', but(/ ___errno$/, 'ram   $7C82 ___errno'), FIXED],
    ['fixedname', but(/^name /, null), FIXED],
    ['full', more(['_qsort', '_strstr', '_strtol', '_strtok']), /overflows memory area .+ROM.+ by \d+ bytes/],
    ['ram', more(['_getenv']), /overflows memory area .+RAM[DB].+ by \d+ bytes/],
  ]) {
    const got = make(name, lines);
    if (typeof got !== 'string') failures.push(name + ': made, and it should have been refused');
    else if (!says.test(got)) failures.push(name + ': refused, but for ' + got.slice(0, 300));
  }
  const second = require('../../tools/addon.js').manifest().modules[1];
  if (second !== 'clib') failures.push('modules/rom.txt: ' + second + ' is second, not clib (every C program that uses it looks for it from the first on)');
  return { failures, notes };
}

// A program linked again after its library's source, or a header of it, changes (../base/tools/ctarget.js's current): a C
// target of its own (obj/clibstale), its library the base's as built and one function more; opened afresh for each
// link, as each build.js prog opens it.  OUT: { failures, notes }
function clibStale() {
  const OUT = path.join(__dirname, '..', '..', 'obj', 'clibstale'), base = require('../../../base/build.js'), failures = [], LIB = path.join(OUT, 'out', 'hydra.lib');
  const put = (f, text) => { fs.mkdirSync(path.dirname(path.join(OUT, f)), { recursive: true }); fs.writeFileSync(path.join(OUT, f), text); };
  const link = () => base.cTarget({ root: OUT, gen: path.join(OUT, 'gen'), out: path.join(OUT, 'out'), include: [path.join(OUT, 'include')], lib: [path.join(OUT, 'lib')],
    core: { objects: base.C.named, named: base.C.named, inputs: () => [] } }).program(path.join(OUT, 'prog'), path.join(OUT, 'obj'), path.join(OUT, 'prog.hyx'));
  const gives = n => Buffer.from([0xA2, n >> 8, 0xA9, n & 255]);   // (ldx #>n, lda #<n)
  const is = (what, n) => { if (!link().includes(gives(n))) failures.push(what + ': the program hasn\'t the library\'s function as it is now'); };
  fs.rmSync(OUT, { recursive: true, force: true });
  put('include/stale.h', '#define STALE 0x1234\n');
  put('lib/stale.c', '#include "stale.h"\nint stale (void) { return STALE; }\n');
  put('prog/prog.c', 'int stale (void);\nint main (void) { return stale (); }\n');
  is('made', 0x1234);
  const time = () => fs.statSync(LIB).mtimeMs, was = time();
  is('linked again', 0x1234);
  if (time() !== was) failures.push('nothing changed, and the library was made again');
  put('include/stale.h', '#define STALE 0x5678\n');
  is('a header changed', 0x5678);
  put('lib/stale.c', '#include "stale.h"\nint stale (void) { return STALE + 0x0101; }\n');
  is('its source changed', 0x5779);
  fs.rmSync(LIB + '.sum', { force: true });
  is('not known when it was made', 0x5779);
  if (!fs.existsSync(LIB + '.sum')) failures.push('a library with no sum of its sources wasn\'t made again');
  return { failures, notes: [] };
}

module.exports = {
  tests: [
    {
      name: 'cargs', what: 'a C program\'s arguments, all that a command line can bring: 79 of them; sort and grep given a folder of 40 files (they read 30 and 29)',
      cycles: 400e6,
      ...at([
        ...ARGS,
        ['mkdir m; cd m; for(a in 0 1 2 3) for(b in 0 1 2 3 4 5 6 7 8 9) echo x >$a$b', null],
        ['cat * | wc -l; sort * | wc -l; grep x * | wc -l', '     40\n     40\n     40'],
      ])
    },
    {
      name: 'cfiles', what: 'the C library\'s files at their edges: open\'s O_EXCL leaves a file that\'s there alone (O_TRUNC emptied it), rename refuses another directory (it renamed in the old one), what\'s appended goes at the end after a seek and from two writers, fopen with the table full leaves main\'s variables alone, a FILE whose close fails is closed all the same; what atexit\'s functions print, and main before them, however many there are; a FILE* of 0 (a failed fopen\'s) refused by all of stdio; a putchar of the program\'s own; the heap used up; abort',
      cycles: 300e6,
      ...at(FILES)
    },
    {
      name: 'cprintf', what: 'printf\'s width, precision and flags as C has them: a number\'s zeros (0\'s, a precision\'s) between its sign or 0x and its digits, for C\'s integers and for the Hydra\'s numbers (%N, %{base}d); - before 0; the flags in any order; a width or a precision below 0 from the arguments; %#o of 0 (the program ended there); a text\'s precision of 0',
      cycles: 200e6,
      ...at(PRINTF, undefined, 't_printf')
    },
    {
      name: 'cprintfrom', what: 'cprintf\'s, linked with the C library in the paged ROM: its printf',
      cycles: 200e6,
      ...at(PRINTF, 'rom', 't_printf')
    },
    {
      name: 'csignal', what: 'a C program goes on after a signal it catches: a handler that makes calls of its own leaves main\'s calls, errno and _oserror alone (400 signals); what\'s printed as signals come is all there; standard input is read on after Ctrl-C (the read it stopped: -1 and EINTR, no error kept); system waits for its command to the end; a handler that prints, its signals come as main works with the numbers',
      cycles: 500e6,
      ...at(signals('the numbers\''))
    },
    {
      name: 'cargsrom', what: 'cargs\'s program linked with the C library in the paged ROM (obj/clib/rom; docs/design/plans/CLIB.md): its arguments',
      cycles: 400e6,
      ...at(ARGS, 'rom')
    },
    {
      name: 'cfilesrom', what: 'cfiles\'s, linked with the C library in the paged ROM: files, a full table of FILEs, atexit and abort (the program\'s own functions called by the ROM\'s, and its end), a FILE* of 0 (its flags would be $01, the library\'s bank), a putchar of its own, the heap up to the C stack\'s room',
      cycles: 400e6,
      ...at(FILES, 'rom')
    },
    {
      name: 'csignalrom', what: 'csignal\'s, linked with the C library in the paged ROM: its handler finds the library\'s bank at $A000, whichever the signal came in (the numbers\', here), and what was there is put back',
      cycles: 600e6,
      ...at(signals('main\'s'), 'rom')
    },
    {
      name: 'csdkown', what: 'the C SDK\'s test (ctest) and the numbers\' (ntest) linked with a copy of the C library of their own (obj/clib/own), as the SD card\'s aren\'t (the tests c and cnum run those)',
      init: 't_rc', cycles: 600e6, clib: 'own',
      pc: { files: { 'ctest.hyx': built('ctest.hyx', 'own'), 'ntest.hyx': built('ntest.hyx', 'own') } },
      machine: { input: ['cp /pc/ctest.hyx /ram/ctest; cp /pc/ntest.hyx /ram/ntest; cd /ram; echo copied', './ctest a \'b c\'', './ntest'].map(l => '\u0101' + l + '\r').join('') },
      expect: ['\nctest: 0 failed\n%', '\nntest: 0 failed\n%'],
      sdcard: true
    },
    {
      name: 'csdkfolder', what: 'a C program made from the SDK\'s folder alone (bin/sdk/c), by the commands in docs/09-programming/c.md: with a copy of the C library of its own, and with the one in the paged ROM, which is much smaller',
      init: 't_rc', cycles: 200e6,
      pc: { files: () => sdkMade() },
      machine: { input: ['cp /pc/sdkown.hyx /ram/o; cp /pc/sdkrom.hyx /ram/r; cd /ram; echo copied', './o Ann; ./r Bob'].map(l => '\u0101' + l + '\r').join('') },
      expect: ['% ./o Ann; ./r Bob\nhello from C, Ann\nhello from C, Bob\n%'],
      check() {
        const size = n => fs.statSync(path.join(__dirname, '..', '..', 'obj', 'sdkc', n)).size, own = size('sdkown.hyx'), rom = size('sdkrom.hyx');
        return rom < 600 && own > 5000 ? [] : ['hello.hyx: ' + own + ' bytes with its own library, ' + rom + ' with the ROM\'s'];
      }
    },
    {
      name: 'cbankrom', what: 'bank programs (the test bankprog\'s, t_bank) whose caller is linked with the C library in the paged ROM: the children as they were built for the other, their calls of the library\'s in its bank; and the caller\'s exports file, which has all the library gives (clib.def), not only what the caller uses',
      init: 't_rc', cycles: 600e6, clib: 'rom',
      pc: { files: Object.assign({ 't_bank.hyx': built('t_bank.hyx', 'rom'), 't_bank.exp': built('t_bank.exp', 'rom') },
        ...[['count'], ['fill'], ['bigzp'], ['nosuch'], ['big', 'b1'], ['big', 'b2']].map(([f, n]) => ({ [(n || f) + '.bp']: built(f + '.bp') }))) },
      machine: { input: '\u0101for (f in `{ls -U /pc}) cp /pc/$f /ram/$f\r\u0101/ram/t_bank.hyx\r' },
      expect: ['t_bank: PASS'],
      check() {
        const has = built('t_bank.exp', 'rom')().toString('latin1'), list = fs.readFileSync(path.join(__dirname, '..', '..', 'sdk', 'c', 'clib.def'), 'latin1');
        const lack = [...list.matchAll(/^(entry|ram|zp|rom)\s+\$\w+\s+(\w+)/gm)].map(m => m[2]).filter(n => !has.includes(String.fromCharCode(n.length) + n));
        return lack.length ? ['t_bank.exp hasn\'t ' + lack.join(', ')] : [];
      }
    },
    {
      name: 'cromnone', what: 'a program linked with the C library in the paged ROM, on a ROM without one: it says so, and its exit message does',
      cycles: 200e6, without: ['clib'],
      ...at(REFUSED, 'rom')
    },
    {
      name: 'cromold', what: 'the same on a ROM whose C library is older (an entry fewer than the program was linked with)',
      cycles: 200e6,
      rom(img) {                                        // (Its count of entries, the table's head's at $A036, one less)
        const lib = fs.readFileSync(path.join(__dirname, '..', '..', 'obj', 'modules', 'clib.bin')), at = img.indexOf(lib.subarray(0, 0x40));
        if (at < 0) throw new Error('cromold: no clib in the paged ROM\'s image');
        img.writeUInt16LE(img.readUInt16LE(at + 0x36) - 1, at + 0x36);
        return img;
      },
      ...at(REFUSED, 'rom')
    },
    {
      name: 'clibrom', what: 'the C library in the paged ROM (sdk/c/clib.def, ../base/tools/romlib.js; CLIB.md): the module made again from the list, the same as the build\'s; one more entry, at the table\'s end; and lists the build must refuse: an entry taken away or out of its place, a variable not at its address, a name no part has, a name of a part in the ROM not listed, a name kept from the parts outside that one of them uses, a name that release 2.0 fixed changed, moved or gone, more than the bank holds, more than its RAM holds; and the module second in rom.txt',
      init: 'init', cycles: 3e6, expect: ['POST ok'],
      check() {
        const r = clibLists();
        this.notes = r.notes;
        return r.failures;
      },
    },
    {
      name: 'clibstale', what: 'a C program linked with the library as its sources are now: made again when a source or a header of it has changed since (node build.js prog linked the old one), and not when nothing has',
      init: 'init', cycles: 3e6, expect: ['POST ok'],
      check: () => clibStale().failures,
    },
  ],
};
