// ****************************************************************************
// shells.js - rc's, HyForth's shell's and the commands' tests.  (../tests.js takes them in after its own; what an entry has is told there)
'use strict';
const fs = require('fs');
const path = require('path');
const hydrafs = require('../../../base/tools/hydrafs.js');

// Lines typed at a prompt, each once the prompt before it is out; and what each prints, for expect
const typed = lines => lines.map(l => '\u0101' + l[0] + '\r').join('');
const said = lines => lines.map(l => '% ' + l[0] + '\n' + (l[1] ? l[1] + '\n' : '') + '%');
// (A file made a line at a time: rc's echo, a word of many lines being more than the console's line)
const file = (name, lines) => lines.map((l, i) => ["echo '" + l.replace(/'/g, "''") + "' " + (i ? '>>' : '>') + name, '']);

// ---- What rc says when there's no task for what it would run as a program of its own: its first word
const RC_BUSY = [
  ['fn f {echo in f}; for(i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14) {sleep 200 &} >[2]/dev/null', ''],
  ['{echo a; echo b} &', 'rc: {echo: no free task'],
  ['echo hi &', 'rc: echo: no free task'],
  ['f &', 'rc: f: no free task'],
  ['sleep 1 &', 'rc: sleep: no free task'],
  ['echo hi | cat; echo $status', 'rc: echo: no free task\nrc: cat: no free task\nno free task'],
  ["x=`{echo hi}; echo $#x", 'rc: echo: no free task\n0'],
  ['if(~ a a) echo in this one', 'in this one'],
];

// ---- rc's faults of the December 2026 review (docs/design/plans/REVIEW.md, 1.8 and 1.9)

const BAD = 'rc: mismatched lists';             // (What every (a b)^(c d e) says)
const RC_FAULTS = [
  ['fn bad {echo (a b)^(c d e)}; fn good {echo fine}', ''],
  ...Array.from({ length: 9 }, () => ['bad', BAD]),
  ['good', 'fine'],                             // "Too deep" no more, after errors in functions
  ['if(~ a b) echo no', ''], ['bad', BAD], ['if not echo stale', ''],   // (An if's "not" isn't kept past an error)
  ['sleep 0 | nosuch && echo WRONG; echo $status', 'rc: nosuch: not found\nnot found'],
  ['sleep 0 | cat >/none/x || echo caught $status', 'rc: /none/x: read-only\ncaught read-only'],
  ['nosuch | cat; echo $#status', 'rc: nosuch: not found\n0'],
  ["/bin/echo a '' b; echo $status", 'rc: /bin/echo: empty argument\nempty argument'],
  ["x=''; wc $x /rom/README || echo refused", 'rc: wc: empty argument\nrefused'],
  ["sleep 0 | cat ''; echo $status", 'rc: cat: empty argument\nempty argument'],
  ["fn count {echo $#*}; count a '' b", '3'],   // (A function's arguments aren't a program's)
  // A file run by rc -i goes on after an error, from its next line: not from the middle of one, nor past others
  ...file('/ram/s', ['echo one', 'echo (a b)^(c d e); echo WRONG', 'echo two', ...Array.from({ length: 6 }, (_, i) => '# ' + 'x'.repeat(40) + i),
    'echo ) echo wrong; echo echo wrong echo wrong echo wrong echo wrong', 'echo three', 'nosuch', 'echo $status']),
  ['rc -i /ram/s', 'one\n' + BAD + '\ntwo\nrc: syntax error\nthree\nrc: nosuch: not found\nnot found'],
];

// bind, mount, unmount and newns: programs that change the shell's own namespace, wherever it runs them itself
const RC_NS = [
  ['whatis bind mount unmount newns', '/bin/bind\n/bin/mount\n/bin/unmount\n/bin/newns'],
  ["builtin bind '#n' /mnt; ls -U /mnt; echo $status", 'null\nzero\nkmesg\n'],
  ['unmount /mnt; echo status $status; ls -U /mnt', 'status'],
  ['unmount /mnt; echo $status', 'unmount: not found\nnot found'],
  ["fn b {bind -a '#n' /mnt}; b; ls -U /mnt; unmount '#n' /mnt; ls -U /mnt; fn b", 'null\nzero\nkmesg'],
  ["echo 'bind /rom/songs /mnt' >/ram/b; . /ram/b; ls -U /mnt; unmount /mnt", 'scom.zsm'],
  ["if(bind /rom/songs /mnt) ls /mnt; unmount /mnt", 'scom.zsm'],
  ['rc /ram/b; ls -U /mnt; bind /rom/songs /mnt | cat; ls -U /mnt; bind /rom/songs /mnt & wait; ls -U /mnt', ''],   // (A child's: its own)
  ["mount -c '#f' /mnt x; ls -U /mnt/songs; unmount /mnt", 'scom.zsm'],
  ['bind /none /mnt; echo $status', 'bind: not found\nnot found'],
  ["mount '#Z' /mnt; echo $status", 'mount: no such device\nno such device'],
  ['bind /mnt; mount /mnt; mount x /mnt; unmount',
    "usage: bind [-abcz] new old\nusage: mount [-abcz] '#x' old [spec]\nusage: mount [-abcz] '#x' old [spec]\nusage: unmount [new] old"],
  ['echo kept >/ram/k; bind /rom/songs /bin; cat /bin/scom.zsm | wc -l', 'rc: cat: not found\nrc: wc: not found'],
  ["/rom/bin/unmount /bin; '#fx/bin/newns'; ls -U /mnt; cat /ram/k; whatis cat", 'kept\n/bin/cat'],
];

// A card with folders to glob: many (300 files), long (300 with names of 31), and tree (three folders of 20, and a file).
// name: the test's, its card a file of its own
function globCard(name) {
  const dir = path.join(__dirname, '..', '..', 'obj', 'cards'), f = path.join(dir, name + '0.img');
  fs.mkdirSync(dir, { recursive: true });
  hydrafs.setNow(0x1000);
  hydrafs.mkfs(f, 8, 'GLOB', undefined, true);
  const v = new hydrafs.Volume(f), n3 = i => String(i).padStart(3, '0');
  for (const d of ['many', 'long', 'tree', 'tree/a', 'tree/b', 'tree/c']) v.mkdir(d);
  for (let i = 0; i < 300; i++) {               // (Not in their order)
    v.put('many/f' + n3((i * 7) % 300), Buffer.from('x'));
    v.put('long/' + n3(i) + 'n'.repeat(28), Buffer.from('x'));
  }
  for (const d of ['a', 'b', 'c']) for (let i = 0; i < 20; i++) v.put('tree/' + d + '/' + d + n3(i), Buffer.from('x'));
  v.put('tree/file', Buffer.from('z'.repeat(2000)));
  v.close();
  const base = fs.readFileSync(f), written = new Map();
  return [{ dev: 0, blocks: 16384, read: n => written.get(n) || base.subarray(n * 512, n * 512 + 512), write: (n, b) => written.set(n, Buffer.from(b)) }];
}
const RC_GLOB = [
  ['cd /sd/0/many; x=(*); echo $#x $x(1)', '300 f000'], ['echo $x(255) $x(256) $x(257)', 'f254 f255 f256'],
  ['echo $x(300) $x(301) $x(298-)', 'f299 f297 f298 f299'], ['echo $x(299-300) $x(255-257)', 'f298 f299 f254 f255 f256'],
  ['y=$x^.c; echo $#y $y(300); fn n {shift 298; echo $#* $1 $2}; n $x', '300 f299.c\n2 f298 f299'],
  ['echo f29[0-3] f00? *8[79] none*', 'f290 f291 f292 f293 f000 f001 f002 f003 f004 f005 f006 f007 f008 f009 f087 f089 f187 f189 f287 f289 none*'],
  ['echo f00* | wc -w; for(l in 28 29) echo $l `{ls -U f$l^* | wc -l}; echo f28* & wait', '     10\n28 10\n29 10\nf280 f281 f282 f283 f284 f285 f286 f287 f288 f289'],
  ['cd /sd/0/tree; x=(*/*); echo $#x $x(1) $x(20) $x(21) $x(60)', '60 a/a000 a/a019 b/b000 c/c019'],
  ['echo */?01[89] file/* */', 'a/a018 a/a019 b/b018 b/b019 c/c018 c/c019 file/* a/ b/ c/'],   // (A file isn't a folder)
  ['x=kept; x=(/sd/0/long/*); echo WRONG', 'rc: out of memory'],
  ['echo $x; cd; echo /rom/s*/*', 'kept\n/rom/songs/scom.zsm'],
];

// ---- Long lists of arguments (ARGS_LONG: 4096 bytes for a program in a task of its own)

// Programs in tasks of their own (a pipeline's, the background's, an exec's, a C program's, a script)
const LONG_ARGS = [
  ['cd /sd/0/many; echo f* | wc', '      1     300    1500'],
  ['x=(f0[0-4]*); echo $#x; grep -l x $x | wc -l; sort $x | wc; cat $x >/ram/n & wait; wc -c /ram/n', '50\n     50\n     50      50     100\n     50 /ram/n'],
  ['rc -c \'exec cat f0[0-4]*\' | wc -c; rc -c \'exec grep x f0[0-4]*\' | wc -l', '     50\n     50'],
  ['echo \'#!/bin/rc\' >/ram/s; echo \'echo $#* $1 $300\' >>/ram/s; /ram/s f*; /ram/s f* | cat; rc /ram/s f*', '300 f000 f299\n300 f000 f299\n300 f000 f299'],
  // 120 names of 31: 3846 bytes; 130: 4166, refused, but by a program in a task of its own only
  // HyForth and HyBASIC, whose own memory starts past the list
  ['echo \'require hydra.fl argc . 299 arg type 300 arg type bye\' >/ram/g.fs; forth /ram/g.fs f* ok', '302 f298f299'],
  ['echo \'print arg$(299); arg$(300); arg$(302); len(command$)\' >/ram/b.bas; basic /ram/b.bas f* ok', 'f298f299 255 '],
  ['cd /sd/0/long; cat 0* 1[01]* | wc -c; x=(0* 1[01]*); grep -l x $x | wc -l', '    120\n    120'],
  ['cat 0* 1[0-2]* | wc -c; grep x 0* 1[0-2]*', 'rc: cat: args too long\n      0\nrc: grep: args too long'],
  ['echo $status; echo 0* 1[0-2]* >/ram/n; wc /ram/n', 'args too long\n      1     130    4160 /ram/n'],
];
// Programs in the shell's task, with more names than a byte counts (cp's and mv's last the directory); tar has room for 254
const LONG_LISTS = [
  ['cd /ram; echo x >a; echo y >b; x=(a a a a a a a a a a); x=($x $x $x $x $x $x $x $x $x $x); x=($x $x $x); echo $#x', '300'],
  ['mkdir d e; cp $x b d; echo $status; ls -U d; cd d; mv $x b ../e >[2]../n; echo $status; cd ..; wc -l n; ls -U d; ls -U e', '\na\nb\n1\n    299 n\na\nb'],
  ['tar -cf t.tar a b; tar -tf t.tar $x b; echo $status; tar -tf t.tar b', 'tar: t.tar: too many names (254 at most)\n1\nb'],
  ['cd /sd/0/many; ls -U * | wc -l; wc -c * | tail -1', '    300\n    300 total'],
  ['cd /ram; rm -f $x b; echo $status; ls -U', '\nbin/\nlib/\nd/\ne/\nn\nt.tar'],
];

// ---- HyForth's faults of the same review (1.4, 1.5 and 1.10), at its shell's prompt

const FTH_FAULTS = [
  [': foo 42 . ;', ''], ['5 to foo', 'invalid name argument'], ['3 constant c3', ''], ['9 to c3', 'invalid name argument'],
  ['variable v', ''], ['9 to v', 'invalid name argument'], ['9 to dup', 'invalid name argument'], [': t 9 to foo ;', 'invalid name argument'],
  ["' dup is foo", 'invalid name argument'], ["' dup is dup", 'invalid name argument'], [': t2 is foo ;', 'invalid name argument'],
  ["' foo defer@", 'invalid name argument'], ["' dup ' foo defer!", 'invalid name argument'], ['action-of c3', 'invalid name argument'],
  ['foo c3 .', '42 3 '],
  // (And on the right kind)
  ['1 value a a . 2 to a a . : ta to a ; 3 ta a .', '1 2 3 '], ['lib double lib numbers', ''],
  ['1. 2value d 2. to d d d. : td to d ; 3. td d d.', '2 3 '], ['1/2 nvalue q 2/3 to q q n.', '2/3 '],
  ["defer e ' foo is e e : te is e ; ' cr te action-of e ' cr = .", '42 -1 '],
  // quit while a word's output is taken: the prompt back, the pipeline's program ended; an error there, said
  [': q ." taken" quit ;', ''], ["' q output-of", ''], ["' q catch", 'taken'], ['depth .', '0 '],
  [": q2 ['] q catch ; ' q2 output-of", ''], ["' q2 | cat", 'taken', 1], ["' q | cat", 'taken', 1],   // (1: the prompt straight after it)
  ['ps | grep cat', ''],
  [': bad ." some" -10 throw ;', ''], ["' bad output-of", 'division by zero'], ["' bad | cat", 'somedivision by zero'], ['s" still here" type', 'still here'],
];
// A word for the notes, and one from another task
const FTH_NOTE = [['lib hydra'], [': h ." note " . true ;'], ["' h on-note"], ["echo 'lib hydra sys-getppid 16 note' >/ram/n.fs"],
  ['s" forth /ram/n.fs" spawn drop']];
// (A block changed, and the shell left without FLUSH: the next one reads it from the file)
const FTH_BLOCKS = [
  ['cd /sram; forth -l'], ['lib block'], ['1 block 1024 char a fill update'], ['exit'],
  ['forth -l'], ['lib block'], ['1 block 1023 + c@ emit', 'a'], ['1 block 1024 char b fill update'], ['0 exits'],
  ['forth -l'], ['lib block'], ['1 block 1023 + c@ emit', 'b'], ['bye'], ['rm blocks.fb'],
];

// ---- Something written and lost as its file's closed (1.1): rc's > and >>, and HyForth's close-file

const LOST = [
  ['{echo a; echo b} >>/sd/0/c'], ['echo status $status'],
  ['forth -l'], ['s" /sd/0/f" w/o create-file . constant f', '0 '], ['s" hi" f write-file drop f close-file .', '-560 '], ['f close-file .', '-549 '],
  ['echo zz >/sd/0/c'], ['status .', '1 '], ['bye'],
];

// ---- rm -r's own tree, and no other: a disk's root, or what's mounted or bound (given, or met on the way), kept and said

const KEPT = n => 'rm: ' + n + ': another disk, or a mount point: not removed';
const RM_DISK = [                               // (/pc left out of the ones in /: a look at it calls a PC, on the console's line)
  ['mkdir -p /ram/t/a/b /ram/u; echo hi >/ram/t/a/f; echo k >/sram/k', ''],
  ['rm -r /ram; echo $status; cat /ram/t/a/f', KEPT('/ram') + '\n1\nhi'],
  ['rm -rf /ram/ /sram /sd/0 /sd/0// /sd /rom /bin /; echo $status; cat /sram/k; ls -U /sd/0',
    ['/ram', '/sram', '/sd/0', '/sd/0', '/sd', '/rom', '/bin', '/'].map(KEPT).join('\n') + '\n1\nk\nmany/\nlong/\ntree/'],
  ['cd /; rm -rf [a-oq-z]* proc >[2]/ram/said; grep -v dev/ /ram/said; ls -dU /ram/t/a/f /sram/k /sd/0/tree/file /bin/rm',
    ['bin', 'env', 'lib', 'ram', 'rom', 'sd', 'sram', 'proc'].map(KEPT).join('\n') + '\n/ram/t/a/f\n/sram/k\n/sd/0/tree/file\n/bin/rm'],
  ['cd /ram; rm -r . .. t/. t/a/..; echo $status; ls -U t', ['.', '..', 't/.', 't/a/..'].map(n => 'rm: ' + n + ': invalid argument').join('\n') + '\n1\na/'],
  // Bound inside the tree: a card, a directory of the same disk, a file
  ['mkdir t/m; bind /sd/0/tree t/m; rm -r t; echo $status; ls -U t t/m; unmount t/m',
    KEPT('t/m') + '\nrm: t: directory not empty\n1\nm/\na/\nb/\nc/\nfile'],
  ['echo u >u/f; bind u t/m; rm -rf t; echo $status; unmount t/m; cat u/f; ls -U t', KEPT('t/m') + '\n1\nu\nm/'],
  ['echo own >t/g; bind /sd/0/tree/file t/g; rm -rf t; echo $status; unmount t/g; cat t/g; wc -c /sd/0/tree/file', KEPT('t/g') + '\n1\nown\n   2000 /sd/0/tree/file'],
  // And trees that are what they're called: every form of a name, in a big directory, a union's, on each disk
  ['rm -r t; echo $status; mkdir -p t/a t2/a; rm -r t/ ../ram/t2//; echo $status; ls -dU t t2', '\n\nls: t: not found\nls: t2: not found'],
  ['mkdir -p /ram/lib/x/y; rm -r /lib/x; echo $status; ls -dU /ram/lib/x', '\nls: /ram/lib/x: not found'],
  ['mkdir -p /sram/d/e /sd/0/many/zz/y; rm -r /sram/d /sd/0/many/zz /sd/0/tree; echo $status; ls -U /sram /sd/0', '\nbin/\nlib/\nk\nmany/\nlong/'],
  ['rm -r none; rm -rf none; echo $status', 'rm: none: not found\n'],
];

// ---- A cd in a line of more than one command: the login shell's too, whichever shell it is (rc -C)

// [typed, said, the directory after it (left out: as it was), keys typed while it runs]
const CD_LINES = [
  ['cd /ram; mkdir cc; cd cc', '', '/ram/cc'], ['pwd', '/ram/cc'], ['cd /rom/lib; pwd', '/rom/lib', '/rom/lib'], ['cd /ram && pwd', '/ram', '/ram'],
  ['cd /none; echo on', 'rc: cd: not found\non'], ['cd /none || cd /rom', 'rc: cd: not found', '/rom'],
  ['cd /ram | cat', ''], ['cd /ram &', ''], ['echo $#apid; {cd /ram} | cat', '1'], ['cd /ra*', '', '/ram'],   // (A child's cd: its own)
  ['cd /rom; ls -dU lib', 'lib/', '/rom'], ['fn up {cd ..}; cd /rom/lib/forth; up; up', '', '/rom'],
  ["echo 'cd /ram/cc' >/ram/go; . /ram/go", '', '/ram/cc'], ['cd ..; exit 3', '', '/ram'], ['echo $status', '3'],
  ['cd /rom; nosuch', 'rc: nosuch: not found', '/rom'], ['cd /ram/cc; {echo b >[1=3]} >[3]/ram/y; cat /ram/y', 'b', '/ram/cc'],
  ['cd /ram; cat', '', '/ram', '\x03'], ['echo $status', 'interrupt'], ['cd /; bind /ram /mnt; cd /mnt/cc; pwd', '/mnt/cc'],   // (/mnt/cc: rc's alone)
  ["/bin/mkdir '/ram/a;b'", ''], ["cd '/ram/a;b'", '', '/ram/a;b'], ['echo x | cat | cat | cat', 'x'], ['cd /', '', '/'], ['cd /ram/cc', '', '/ram/cc'],
];
function cdShell(name, cmd, banner) {
  return {
    name, what: 'a cd in a line of more than one command, at ' + cmd + '\'s prompt: its own directory too (after ;, &&, ||, a function, a file read with ., an exit, an error, Ctrl-C, and a program last), not a pipeline\'s nor the background\'s; and one that isn\'t there for the shell leaves it where it was',
    init: 't_rc', cycles: 500e6,
    machine: { input: '\u0101' + cmd + '\r' + CD_LINES.map(l => '\u0101' + l[0] + '\r' + (l[3] ? '\u0100' + l[3] : '')).join('') + '\u0101exit\r' },
    get expect() {
      let at = '/';
      return [banner + '/> ', ...CD_LINES.map(l => { const p = at + '> '; at = l[2] || at; return p + l[0] + '\n' + (l[1] || l[3] ? l[1] + '\n' : '') + at + '> '; })];
    },
  };
}

module.exports = {
  tests: [
    {
      name: 'rmdisk', what: 'rm -r keeps to its tree: a disk\'s root, a mount point, and what\'s bound inside the tree are said and kept, with -f too (rm -rf of all in / empties nothing); . and .. refused; trees by any form of their name removed as before',
      init: 't_rc', cycles: 600e6,
      get machine() { return { sd: globCard('rmdisk'), input: typed(RM_DISK) }; },
      expect: said(RM_DISK),
    },
    cdShell('fthcd', 'forth -l', ''),
    cdShell('hycd', 'hylang -l', ''),
    cdShell('bascd', 'basic -l', ''),
    {
      name: 'rcfaults', what: 'rc\'s faults of the review: errors in functions, any number, and functions still run; a pipeline whose last stage can\'t start is a failure; an empty argument for a program refused; rc -i file goes on from the line after an error',
      init: 't_rc', cycles: 300e6,
      machine: { input: typed(RC_FAULTS) },
      expect: said(RC_FAULTS),
    },
    {
      name: 'rcbusy', what: 'rc with no free task: a block, a built-in, a function and a program in the background, a pipeline and a backquote each an error that says which, and what runs in rc\'s own task still runs',
      init: 't_rc', cycles: 300e6,
      machine: { input: typed(RC_BUSY) },
      expect: said(RC_BUSY),
    },
    {
      name: 'rcns', what: 'bind, mount, unmount and newns, programs that rc runs in its own task: what they change is the shell\'s, from a line, a function, an if and a . file, and a child\'s own in a pipeline, a script or the background; their errors, statuses and usages; newns with no /bin',
      init: 't_rc', cycles: 300e6,
      machine: { input: typed(RC_NS) },
      expect: said(RC_NS),
    },
    {
      name: 'rcglob', what: 'rc\'s wildcards in big folders: 300 names all there and in order, $#x and $x(n) past 255; folders in a folder, a file among them not read as one; more names than fit an error, the command not run',
      init: 't_rc', cycles: 1200e6,
      get machine() { return { sd: globCard('rcglob'), input: typed(RC_GLOB) }; },
      expect: said(RC_GLOB),
    },
    {
      name: 'longargs', what: 'long lists of arguments for programs in tasks of their own: 300 names, and 120 long ones, given to ones in pipelines, the background, C programs, rc -c\'s, a script; a list longer than 4096 bytes refused, though a program in the shell\'s task has it',
      init: 't_rc', cycles: 3500e6,
      get machine() { return { sd: globCard('longargs'), input: typed(LONG_ARGS) }; },
      expect: said(LONG_ARGS),
    },
    {
      name: 'longlists', what: 'more names than a byte counts: 301 copied and moved by one cp and mv, 301 removed by one rm, 300 files listed and counted by one ls and wc; tar\'s more than 254 names refused',
      init: 't_rc', cycles: 2500e6,
      get machine() { return { sd: globCard('longlists'), input: typed(LONG_LISTS) }; },
      expect: said(LONG_LISTS),
    },
    {
      name: 'fthfaults', what: 'HyForth\'s faults of the review: to, is, defer! and defer@ on the wrong kind of word say so and change nothing; quit and an error in a word whose output is taken (output-of, piped); a note for on-note\'s word while the prompt waits, taken by the next word; Ctrl-C at the prompt a new prompt',
      init: 't_rc', cycles: 500e6,
      // (Then a note from another task, a forth that's started and gone while the prompt waits (\u0100: a moment); and Ctrl-C
      // at the prompt)
      get machine() {
        return { input: '\u0101forth -l\r' + FTH_FAULTS.concat(FTH_NOTE).map(l => '\u0101' + l[0] + '\r').join('') + '\u0100'.repeat(16) +
          '8 .\r\u0101\x03\u01019 .\r' };
      },
      expect: [...FTH_FAULTS.map(l => '/> ' + l[0] + '\n' + l[1] + (l[1] && !l[2] ? '\n' : '') + '/> '),
        FTH_NOTE[4][0] + '\n/> 8 .\nnote 16 8 \n/> \n/> 9 .\n9 \n/>'],
    },
    {
      name: 'fthblocks', what: 'HyForth\'s changed blocks written as its shell ends, by exit and exits as by bye',
      init: 't_rc', cycles: 200e6,
      machine: { input: typed(FTH_BLOCKS) },
      expect: FTH_BLOCKS.filter(l => l[1]).map(l => '> ' + l[0] + '\n' + l[1] + '\n'),
    },
    {
      name: 'lostwrites', jsOnly: 'the danlang emulator\'s cards don\'t go wrong', what: 'something written to a file and lost as it\'s closed (a card that refuses its data): rc\'s > and >> say so, and $status; HyForth\'s close-file gives the error, and closes it; its shell\'s status',
      init: 't_rc', cycles: 200e6,
      get machine() {
        const [c] = globCard('lostwrites');
        c.fault = (op, n) => (op === 'w' && n > 1000 ? 'refuse' : 0);   // (The files' blocks: not the folders' or the map's)
        return { sd: [c], input: typed(LOST) };
      },
      expect: LOST.filter(l => l[1]).map(l => '> ' + l[0] + '\n' + l[1] + '\n').concat(['rc: write error: medium error\n% echo status $status\nstatus write error\n%']),
    },
  ],
};
