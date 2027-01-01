// ****************************************************************************
// files.js - the kernel's files, the disk's and the drivers' tests.  (../tests.js takes them in after its own; what an entry has is told there)
'use strict';
const fs = require('fs');
const path = require('path');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { imageCard } = require('../../../base/tests/lib/cards.js');
const N9 = require('../../pc/lib/ninep.js');
const { createPcHost } = require('../../sim/lib/pchost.js');

// Lines typed at rc, each when it waits for one; and what's expected: a line [typed, its output] with the prompts round
// it (output null: none; a third thing: the output as it is, no prompt put after it)
const typed = lines => lines.map(l => '\u0101' + l[0] + '\r').join('');
const expected = lines => lines.map(l => '% ' + l[0] + '\n' + (l[2] ? l[1] : (l[1] === null ? '' : l[1] + '\n') + '%'));

// A HydraFS card of 8 MB in device dev (obj/cards/NAME.img), its files { name: text }.  fault(op, n, card): what goes
// wrong at a read ('r') or a write ('w') of block n (base/sim/lib/sd.js's faults)
const FAULTS_JS = 'the danlang emulator\'s cards don\'t go wrong';
const CARDS = path.join(__dirname, '..', '..', 'obj', 'cards');
function card(dev, name, files, fault) {
  fs.mkdirSync(CARDS, { recursive: true });
  hydrafs.setNow(0x1000);
  const f = path.join(CARDS, name + '.img');
  hydrafs.mkfs(f, 8, name.toUpperCase(), undefined, true);
  const v = new hydrafs.Volume(f);
  for (const [n, text] of Object.entries(files)) v.put(n, Buffer.from(text));
  v.close();
  const base = fs.readFileSync(f), written = new Map();
  const c = { dev, blocks: 16384, file: f, log: [],
    read: n => written.get(n) || Buffer.concat([n * 512 < base.length ? base.subarray(n * 512, n * 512 + 512) : Buffer.alloc(0)], 512),
    write: (n, b) => { c.log.push(n); written.set(n, Buffer.from(b)); } };
  if (fault) c.fault = (op, n) => fault(op, n, c);
  return c;
}

// The zfiles test's card: compressed files made by the PC tool, among them programs (one that runs in its shell's task, one
// loaded in a task's RAM) and scripts
function zCard(name) {
  const c = card(0, name, {}), v = new hydrafs.Volume(c.file), obj = (...p) => fs.readFileSync(path.join(__dirname, '..', '..', 'obj', ...p));
  const text = fs.readFileSync(path.join(__dirname, '..', '..', '..', 'base', 'kernel', 'file.s')).subarray(0, 50000);
  const z = { 'text.z': text, ls: obj('programs', 'ls.hyx'), as: obj('programs', 'as.hyx'), 'hi.s': Buffer.from(' .org $400\n .byte "hi, from as", 10\n'),
    script: Buffer.from('#!/bin/rc\n' + '# a comment that makes it longer\n'.repeat(300) + '\necho the script, $*\n') };
  v.put('text', text);
  v.put('api.md', obj('gen', 'api.md'));
  for (const [n, b] of Object.entries(z)) v.put(n, b, undefined, true);
  v.close();
  return imageCard(0, c.file, 16384);
}
const Z_LINES = [
  ['cd /sd/0; ./ls | sort', 'api.md\nas\nhi.s\nls\nscript\ntext\ntext.z'],
  ['cmp text text.z && cmp /rom/doc/api.md api.md && echo same', 'same'],
  ['cp text.z /ram/t && cmp /ram/t text && echo same', 'same'],
  ['./as -b hi.s /ram/hi && cat /ram/hi', 'hi, from as'],
  ['./script one two; rc script three', 'the script, one two\nthe script, three'],
  ['tail -1 text >/ram/a; tail -1 text.z >/ram/b; cmp /ram/a /ram/b && echo same; wc -c <text.z', 'same\n  50000'],
  ['mv text.z t2 && cmp t2 text && echo moved; echo x >t2; cat t2', 'moved\nx'],
  ['rm t2; fsck 0 | tail -1', 'check: lost 0, unmarked 0, twice 0'],
];

// The zwritten test's: compress NAME, marked directories, and what programs write in them.  Card 1 has little room
function fullCard() {
  const c = card(1, 'zfull', { big: noise(60000) }), v = new hydrafs.Volume(c.file);
  v.put('fill', Buffer.alloc((v.freeCount - 4) * v.cluster));
  v.close();
  return imageCard(1, c.file, 16384);
}
const noise = n => { let s = 99; return Buffer.from(Array.from({ length: n }, () => (s = (s * 1103515245 + 12345) % 0x80000000) >> 16)); };
const MODES = 'fn m {ls -lU $* | sed \'s/ .* / /\'}; fn e {echo $status}';
const ZW_LINES = [
  ['cd /sd/0; ' + MODES + '; compress text; e; m text; cmp text text.z; e', '\n-zrw-rw-rw- text\n'],
  ['compress text; e; compress -d text.z; e; m text.z; cmp text text.z; e', '\n\n--rw-rw-rw- text.z\n'],
  ['mkdir box; echo old >box/old; compress box; ls -ldU box | sed \'s/ .* / /\'; echo hi >box/a; cp text.z box/b', 'dzrw-rw-rw- box'],
  ['mkdir box/c; echo in >box/c/d; m box; m box/c; echo there >>box/a; cat box/a; cmp box/b text; e', '-zrw-rw-rw- a\n-zrw-rw-rw- old\n-zrw-rw-rw- b\ndzrw-rw-rw- c\n-zrw-rw-rw- d\nhi\nthere\n'],
  ['compress -d box/a; e; compress box; e; m box/old; cat box/old', 'compress: box/a: its folder\'s files are all compressed\n1\n\n-zrw-rw-rw- box/old\nold'],
  ['./as -b hi.s box/hi && cat box/hi; tar -cf box/t box/a box/b && tar -tf box/t; cp ls box/ls; cd box; ./ls c; cd ..', 'hi, from as\nbox/a\nbox/b\nd'],
  ['mv box/b out; m out; mv out box/b; echo x | tee box/x | cat', '--rw-rw-rw- out\nx'],
  ['{cat text; echo; echo end} >box/long; tail -1 box/long; wc -c <box/long', 'end\n  50005'],
  ['compress -d box; e; m box | sort; cmp box/b text; e', '\n--rw-rw-rw- a\n--rw-rw-rw- b\n--rw-rw-rw- hi\n--rw-rw-rw- long\n--rw-rw-rw- ls\n--rw-rw-rw- old\n--rw-rw-rw- t\n--rw-rw-rw- x\nd-rw-rw-rw- c\n'],
  ['compress nosuch; e; v=1; compress /env/v; e; echo $v; ls -U /env | grep tmp', 'compress: nosuch: not found\n1\ncompress: /env/v: this disk can\'t have compressed files\n1\n1'],
  ['echo r >/ram/r; compress /ram/r; m /ram/r; cat /ram/r; compress /rom/README; e', '-zrw-rw-rw- /ram/r\nr\ncompress: /rom/README: read-only\n1'],
  ['cd /sd/1; compress big; e; ls -U; echo small >s; compress s; e; cat s', 'compress: big: disk full\n1\nbig\nfill\n\nsmall'],
  ['cp big /sd/0/b1; compress /sd/0/b1; cp /sd/0/b1 b1; e; rm b1; compress .; e', 'cp: b1: disk full\n1\ncompress: ./big: disk full\ncompress: ./fill: disk full\n1'],
  ['cp /sd/0/b1 b1; e; rm b1; cp s s2; m s2; cmp s s2; e', 'cp: b1: disk full\n1\n-zrw-rw-rw- s2\n'],
  ['fsck 0 | tail -1; fsck 1 | tail -1', 'check: lost 0, unmarked 0, twice 0\ncheck: lost 0, unmarked 0, twice 0'],
];

// The zbind test's: names bound with -z, and the languages' ways to open a file compressed, on a card whose lib/namespace
// has such a bind
function bindCard() {
  const c = card(0, 'zbind', { old: Buffer.from('plain\n'),
    'f.fs': Buffer.from(': put >r s" from forth" r@ write-file throw r> close-file throw ;\n' +
      's" /mnt/f" w/o compressed create-file throw put\n' +
      's" /mnt/f" r/o open-file throw pad 80 2 pick read-file throw pad swap type cr close-file throw bye\n'),
    'h.hl': Buffer.from('(def {s} (open "/mnt/h" :write :compressed)) (print-to s "from hylang") (close s)\n' +
      '(def {s} (open "/mnt/h" :append :compressed)) (print-to s "again") (close s)\n' +
      '(def {s} (open "/mnt/h")) (print (read-all s)) (close s)\n' +
      '(try (open "/mnt/h" :read :zipped) (print &err))\n(bind "/mnt" "/n" :before :compressed)\n' +
      '(print (map (fn {h} {list (h :old) (h :create) (h :compressed)}) (filter (fn {h} {h :compressed}) (ns))))\n' +
      '(newns)\n(print (map (fn {h} {list (h :old) (h :create) (h :compressed)}) (filter (fn {h} {h :compressed}) (ns))))\n'),
    'b.bas': Buffer.from('10 OPEN "/mnt/b" FOR OUTPUT COMPRESSED AS #1: PRINT #1, "from basic": CLOSE #1\n' +
      '20 OPEN "/mnt/b" FOR APPEND COMPRESSED AS #1: PRINT #1, "again": CLOSE\n' +
      '30 OPEN "/mnt/b" FOR INPUT AS #1\n40 LINE INPUT #1, A$: PRINT A$: IF NOT EOF(1) THEN 40\n50 CLOSE: OPEN "/sd/0/old" FOR APPEND COMPRESSED AS #1\n') });
  const v = new hydrafs.Volume(c.file);
  v.mkdir('lib'); v.mkdir('logs');
  v.put('lib/namespace', Buffer.from("bind -cz '#f/0/logs' /logs\n"));
  v.close();
  return imageCard(0, c.file, 16384);
}
const ZB_LINES = [
  ['cd /sd/0; ' + MODES + '; mkdir d; bind -z d /mnt; ns | grep /mnt', "bind -z '#f/0/d' /mnt"],
  ['echo hi >/mnt/a; echo more >>/mnt/a; cat /mnt/a d/a; cp old /mnt; m d', 'hi\nmore\nhi\nmore\n-zrw-rw-rw- a\n-zrw-rw-rw- old'],
  ['rm d/a d/old; cp old d; cat /mnt/old; e; echo x >>/mnt/old; cat d/old', 'cat: /mnt/old: invalid argument\n1\nrc: /mnt/old: invalid argument\nplain'],
  ['echo new >/mnt/old; m d; cat d/old; >d/e; m d/e; echo y >>/mnt/e; m d/e; cat d/e', '-zrw-rw-rw- old\nnew\n--rw-rw-rw- d/e\n-zrw-rw-rw- d/e\ny'],
  ['{echo one; sleep 1; echo two} >d/w & sleep 1; echo x >>/mnt/w; wait; cat d/w; rm d/w', 'rc: /mnt/w: invalid argument\none\ntwo'],
  ['{echo one; echo two >>/mnt/v; echo three} >/mnt/v; m d/v; cat d/v; rm d/v', '-zrw-rw-rw- d/v\none\nthree'],
  ['mkdir /mnt/s; m d; echo in >d/s/f; m d/s; cat /mnt/s/f; rm -r d/s', '-zrw-rw-rw- old\n-zrw-rw-rw- e\ndzrw-rw-rw- s\n-zrw-rw-rw- f\nin'],
  ['bind /mnt /tmp; bind /mnt/old /ram/bin; bind d /mnt/s; ns | grep 0/d; unmount /tmp', "bind -z '#f/0/d' /mnt\nbind -z '#f/0/d' /tmp\nbind -z '#f/0/d/old' /ram/bin\nbind '#f/0/d' /mnt/s"],
  ['mkdir u v; echo 1 >v/1; bind -z u /n; bind -a v /n; cat /n/1; echo 2 >/n/2; m u v; cat /n/2', '1\n-zrw-rw-rw- 2\n--rw-rw-rw- 1\n2'],
  ['bind -z /dev/snarf /dev/zs; echo hi there >/dev/zs; cat /dev/zs; wc -c </dev/snarf; compress -d </dev/snarf', 'hi there\n     25\nhi there'],
  ['rm d/*; bind d /mnt; forth f.fs; hylang h.hl', "from forth\n\nfrom hylang\nagain\n\n'open' mode must be :read, :write, :append or :update, and :compressed, not :zipped\n{{\"/n\" NIL T} {\"/dev/zs\" NIL T} {\"/ram/bin\" NIL T} {\"/n\" NIL T} {\"/logs\" T T}}\n{{\"/logs\" T T}}"],
  ['basic b.bas; m d; cat old', 'from basic\nagain\nb.bas:5: invalid argument\n-zrw-rw-rw- f\n-zrw-rw-rw- h\n-zrw-rw-rw- b\nplain'],
  ['newns; ns | grep logs; echo log >/logs/l; m logs; bind -z /none /mnt; bind -zx d /mnt', "bind -cz '#f/0/logs' /logs\n-zrw-rw-rw- l\nbind: not found\nusage: bind [-abcz] new old"],
  ['fsck 0 | tail -1', 'check: lost 0, unmarked 0, twice 0'],
];

// The closelost test's: files of 600 bytes and more, written to a card that refuses each one's second block
const LOST_LINES = [
  ['cp /sd/0/a.txt /sd/0/b; echo $status', 'cp: /sd/0/b: medium error\n1'],
  ['cp /sd/0/a.txt /ram/x; mv /ram/x /sd/0/y; echo $status; cmp /sd/0/a.txt /ram/x && echo kept', 'mv: /sd/0/y: medium error\n1\nkept'],
  ['tee /sd/0/t </sd/0/a.txt >/dev/null; echo $status', 'tee: /sd/0/t: medium error\n1'],
  ['{echo w /sd/0/e; echo q} | ed /sd/0/a.txt', '/sd/0/a.txt: 10 lines\n*? /sd/0/e: medium error\n*%', true],
  ['as /sd/0/h.s /sd/0/o; echo $status', 'as: /sd/0/o: medium error\n1'],
  ['basic </sd/0/save', 'medium error'],
  ['basic </sd/0/close', 'line 20: medium error'],
  ['basic </sd/0/end', 'medium error'],
  ['hylang </sd/0/hy | grep Err', 'hylang> => Error: <stream>: medium error\nhylang> => Error: /sd/0/s: medium error'],
];
const lostCard = name => card(0, name + '0', {                  // (name: the test's)
  'a.txt': ('a'.repeat(59) + '\n').repeat(10),
  'h.s': ' .res 600, 1\n',
  save: [1, 2, 3].map(i => i + ' REM ' + 'x'.repeat(200) + '\n').join('') + 'SAVE "/sd/0/p.bas"\n',
  close: '10 OPEN "/sd/0/q" FOR OUTPUT AS #1: FOR i = 1 TO 3: PRINT #1, STRING$(200, "x"): NEXT\n20 CLOSE #1: PRINT "not here"\nRUN\n',
  end: '10 OPEN "/sd/0/r" FOR OUTPUT AS #1: FOR i = 1 TO 3: PRINT #1, STRING$(200, "x"): NEXT\nRUN\n',
  hy: '(do (def {text} (read-all (open "/sd/0/a.txt"))) (def {f} (open "/sd/0/l" :write)) (write-to f text) (close f))\n(save text "/sd/0/s")\n',
}, (op, n) => (op === 'w' && n >= 26 && n % 8 === 3 ? 'refuse' : 0));
const LOSTC_LINES = [
  ['cp /pc/t_clib.hyx /ram/t_clib', null],
  ['/ram/t_clib close /sd/0/c', 'write 10, close -1, errno 11, closed 1\nfputs 0, fclose -1, errno 11, closed 1'],
];
const KEPT_LINES = [
  ['{cat /sd/0/a.txt; cp /sd/1/big /sd/1/r; echo cp $status >/ram/st} >/sd/0/x', 'rc: write error: medium error'],
  ['cat /ram/st; cmp /sd/1/big /sd/1/r && echo whole', 'cp\nwhole'],
  ['cp /sd/1/big /sd/0/z', 'cp: /sd/0/z: medium error'],
];
const SLOW_LINES = [
  ['echo slow >/sd/0/x; cat /sd/0/x', 'slow'],
  ['echo slow too >/sd/v/x; cat /sd/v/x', 'slow too'],
  ['cp /sd/1/a.txt /sd/1/b; echo $status; cat /sd/1/b', '\na line'],
  ['cp /rom/README /sd/2/r; echo $status', 'cp: /sd/2/r: medium error\n1'],
];

// A line typed in two halves, a job that reads a console file killed between them; then one that Ctrl-C ends
const NOTE_KEYS = "\u0101cat '#c/ser9p' >/dev/null &\r" + "\u0101x=$apid; {sleep 1; kill $x} &\r" + "\u0101echo ABC" + "\u0100".repeat(8) + "DEF\r" + "\u0101echo gone\u0100\x03" + "\u0101echo after\r";
const SER_KEYS = '\u0101cat /rom/doc/api.md & x=$apid; {sleep 3; kill $x} &\r' + '\u0100'.repeat(3) + 'echo ABC' + '\u0100'.repeat(20) + 'DEF\r';
// The ctlnums test's: numbers written to ctl files
const INVAL = 'echo: write error: invalid argument\n';
const NUM_LINES = [
  ['echo volume 0x32 >/dev/sndctl; grep vol /dev/sndctl', 'volume 50'],
  ["echo volume '$28' >/dev/sndctl; grep vol /dev/sndctl", 'volume 40'],
  ['echo volume loud >/dev/sndctl; echo volume 65546 >/dev/sndctl; echo volume 0x >/dev/sndctl; grep vol /dev/sndctl', INVAL.repeat(3) + 'volume 40'],
  ['cat /sd/0/bad >/dev/sndctl; grep vol /dev/sndctl', 'cat: write error: invalid argument\nvolume 62'],
  ['rc /sd/0/echo; grep vol /dev/sndctl', INVAL + 'volume 63'],
  ['echo out red >/dev/gpio/ctl; echo in 2x >/dev/gpio/ctl; grep in /dev/gpio/ctl', INVAL.repeat(2) + [0, 1, 2, 3, 4, 5, 6, 7].map(i => i + ' in 1').join('\n') + '\nca2 in'],
  ['echo out 0x3 >/dev/gpio/ctl; cat /sd/0/two >/dev/gpio/ctl; grep out /dev/gpio/ctl', '3 out 1\n4 out 1\n5 out 1'],
  ["echo border 0x5 >'#v/ctl'; echo border 65541 >'#v/ctl'; echo border red >'#v/ctl'; grep border '#v/ctl'", INVAL.repeat(2) + 'border 5'],
  ["echo pen 300 >'#v/draw'; echo pen red >'#v/draw'; cat '#v/draw'; echo pen 0x1F >'#v/draw'; cat '#v/draw'", INVAL.repeat(2) + 'pen 15\npen 31'],
  ["echo m 100 y >'#v/mouse'; echo rate red >'#v/pcmctl'", INVAL.repeat(2).trim()],
  ['echo history off >/dev/wctl; echo current one >/dev/wctl; echo float x 0 10 10 >/dev/wctl; cat /dev/wctl', INVAL.repeat(3) + '0 0 80 24 *'],
];
const TREE_LINES = [
  ['mkdir /ram/d /ram/d/s; echo hi >/ram/d/f; cp -r /ram/d /ram/d/sub; echo $status; ls -U /ram/d', "cp: /ram/d/sub: a directory can't go into itself\n1\ns/\nf"],
  ['cp -r /ram/d /ram/d; cp -r /ram/d/. /ram/d/s; cd /ram/d; cp -r . s/t; cd /ram; ls -U d d/s', "cp: /ram/d/d: a directory can't go into itself\ncp: /ram/d/s/.: a directory can't go into itself\ncp: s/t: a directory can't go into itself\ns/\nf"],
  ['cp -r /ram/d /ram/dd; echo $status; ls -U /ram/dd; cp -r /ram/d /ram/dd; ls -U /ram/dd/d; mv /ram/d /ram/d/s; ls -U /ram/d', '\ns/\nf\ns/\nf\nmv: /ram/d/s/d: a directory can\'t go into itself\ns/\nf'],
  ['mkdir -p /ram/' + 'e/'.repeat(14) + 'e; mkdir /ram/' + 'e/'.repeat(15) + 'e', 'mkdir: /ram/' + 'e/'.repeat(15) + 'e: name too long'],
  ['rm -r /ram/e /ram/dd; echo $status; ls -U /ram', '\nbin/\nlib/\nd/'],
];
// (cmp reads its two files a piece of each at a time: they differ past the first)
const NSFD_LINES = [
  ['{newns; sleep 60} &', null],
  ['a=$apid; {newns; unmount /grid; sleep 60} &', null],
  ['b=$apid; sleep 1; cat /proc/$a/ns >/ram/a; cat /proc/$b/ns >/ram/b; cmp /ram/a /ram/b', '/ram/a /ram/b differ: byte 339'],
  ['cmp /proc/$a/ns /proc/$b/ns', '/proc/3/ns /proc/4/ns differ: byte 339'],
  ['cmp /proc/$a/ns /ram/a && cmp /proc/$b/ns /ram/b && echo same', 'same'],
];
const RAMD_LINES = [
  ["echo stop >'#d/s/ctl'; echo init >'#d/s/ctl'; cat '#d/s/ctl'", INVAL + 'none'],
  [`echo '(do (use "disk") (disk-start "s"))' | hylang | grep Err`, 'hylang> => Error: invalid argument'],
  ["echo start 128 >'#d/s/ctl'; cat '#d/s/ctl'", 'echo: write error: out of memory\nnone'],   // (All of the shared RAM: compressed files, /bin/grep say, need a bank)
  ["echo start 124 >'#d/s/ctl'; echo init >'#d/s/ctl'; grep sram '#d/s/ctl'; echo stop >'#d/s/ctl'", 'sram 992 KB 1984 blocks'],
  ["echo start 128 0x80-0xFF >'#d/s/ctl'; grep sram '#d/s/ctl'", 'rc: grep: out of memory'],
];
const DATE_LINES = [
  ['echo 2100-02-28 23:59:59 >/dev/time; sleep 2; echo a >/ram/a; ls -lU /ram/a', '--rw-rw-rw- fr        2 2100-03-01 00:00 /ram/a'],
  [`echo 'PRINT DATE$' | basic`, '2100-03-01'],
  ['echo 2101-01-01 00:00:00 >/dev/time; echo a >/ram/b; ls -lU /ram/b', '--rw-rw-rw- fr        2 2101-01-01 00:00 /ram/b'],
  [`echo 'PRINT DATE$' | basic`, '2101-01-01'],
  ['echo 2096-02-28 23:59:59 >/dev/time; sleep 2; echo a >/ram/c; ls -lU /ram/c', '--rw-rw-rw- fr        2 2096-02-29 00:00 /ram/c'],
  [`echo 'PRINT DATE$' | basic`, '2096-02-29'],
];

// The closelost9p test's: a 9P client at exportfs (../tests.js's p9Host, made small), its messages sent once exportfs has
// started, then 'echo 9p-done' typed.  A file of 600 bytes written to lostCard: its Tclunk has CLOSE's error, and its
// fid is gone all the same
const nine = (type, msg, got, more) => ({ send: Object.assign({ type }, msg), check: r => (r.type !== got || more && !more(r) ? 'got ' + N9.summary(r) : '') });
const LOST_9P = [
  nine('Tversion', { msize: 8192, version: '9P2000' }, 'Rversion'),
  nine('Tattach', { fid: 0, afid: N9.NOFID, uname: 'dan', aname: '' }, 'Rattach'),
  nine('Twalk', { fid: 0, newfid: 1, names: ['sd', '0'] }, 'Rwalk'),
  nine('Tcreate', { fid: 1, name: 'n', perm: 0o644, mode: N9.OWRITE }, 'Rcreate'),
  nine('Twrite', { fid: 1, offset: 0, data: Buffer.alloc(600, 'a') }, 'Rwrite', r => r.count === 600),
  nine('Tclunk', { fid: 1 }, 'Rerror', r => /I\/O|medium/i.test(r.ename)),
  nine('Tclunk', { fid: 1 }, 'Rerror', r => !/I\/O|medium/i.test(r.ename)),
];
// The z9p test's: a marked directory by 9P, which knows nothing of the mark: files made in it, written here and there, their lengths set;
// and the directory's mode set, its mark kept
const noStat = more => Object.assign(N9.dontTouch(), more);
const Z9P_TEXT = Buffer.from('A line of text, and one more.\n'.repeat(200));
const Z_9P = [
  nine('Tversion', { msize: 8192, version: '9P2000' }, 'Rversion'),
  nine('Tattach', { fid: 0, afid: N9.NOFID, uname: 'dan', aname: '' }, 'Rattach'),
  nine('Twalk', { fid: 0, newfid: 1, names: ['sd', '0', 'box'] }, 'Rwalk'),
  nine('Twstat', { fid: 1, stat: noStat({ mode: (0x80000000 | 0o755) >>> 0 }) }, 'Rwstat'),
  nine('Tcreate', { fid: 1, name: 'f', perm: 0o644, mode: N9.ORDWR }, 'Rcreate'),
  nine('Twrite', { fid: 1, offset: 0, data: Z9P_TEXT.subarray(0, 400) }, 'Rwrite', r => r.count === 400),
  nine('Twrite', { fid: 1, offset: 5000, data: Buffer.from('far') }, 'Rwrite', r => r.count === 3),
  nine('Twrite', { fid: 1, offset: 400, data: Z9P_TEXT.subarray(400, 800) }, 'Rwrite', r => r.count === 400),
  nine('Tread', { fid: 1, offset: 4998, count: 100 }, 'Rread', r => Buffer.from(r.data).equals(Buffer.from('\0\0far'))),
  nine('Tstat', { fid: 1 }, 'Rstat', r => Number(r.stat.length) === 5003),
  nine('Twstat', { fid: 1, stat: noStat({ length: 700 }) }, 'Rwstat'),
  nine('Twstat', { fid: 1, stat: noStat({ length: 9000 }) }, 'Rwstat'),
  nine('Tread', { fid: 1, offset: 690, count: 20 }, 'Rread', r => Buffer.from(r.data).equals(Buffer.concat([Z9P_TEXT.subarray(690, 700), Buffer.alloc(10)]))),
  nine('Tclunk', { fid: 1 }, 'Rclunk'),
];
function boxCard() {
  const c = card(0, 'z9p', {}), v = new hydrafs.Volume(c.file);
  v.mkdir('box');
  v.setPacked(v.walk('box'), true);
  v.close();
  return imageCard(0, c.file, 16384);
}
function nineHost(steps) {
  const host = createPcHost({ ninep: {} }), n = { host, results: null }, push = host.push, tick = host.tick;
  let text = '', at = -1;
  host.push = (b, t) => {
    const out = push(b, t);
    if (at < 0 && out.length) { text = (text + String.fromCharCode(...out)).slice(-200); if (/exportfs &\r?\n(.|\r|\n)*% $/.test(text)) at = t + 2e6; }
    return out;
  };
  host.tick = t => {
    tick(t);
    if (at <= 0 || t < at) return;
    at = 0;
    let conn = null;
    const client = N9.createClient(bytes => conn.message(bytes));
    conn = host.bridge.connect({ send: bytes => client.recv(bytes) });
    N9.runScript(client, steps, results => { n.results = results; host.send(Array.from('echo 9p-done\r', c => c.charCodeAt(0))); }, {});
  };
  return n;
}

module.exports = {
  tests: [
    {
      name: 'simsize', what: 'the emulator\'s console (sim/run.js -i) tells the Hydra how big its terminal is: the report, typed as one string',
      init: 't_rc', cycles: 20e6, machine: { input: 'ā' },
      // (As run.js's tellSize types it; then a line at the prompt)
      start(m) { m.acia.type('\x1b[8;50;100t'); m.acia.type('ācat /dev/consctl\r'); },
      expect: ['\nsize 100 50\n'],
    },
    {
      name: 'zfiles', what: 'compressed files on a card (docs/design/plans/COMPRESS.md, step 2), as anything reads them: programs run from them, as, scripts, cp, cmp, tail, wc; the ROM disk\'s documents; one renamed, written over, removed; the disk\'s check',
      init: 't_rc', cycles: 400e6,
      get machine() { return { sd: [zCard('zfiles')], input: typed(Z_LINES) }; },
      get expect() { return expected(Z_LINES); },
    },
    {
      name: 'zwritten', what: 'compress NAME and compress -d NAME; directories marked, all in them done, their new files made compressed, by the shell, cp, as, tar, tee, mv; ls -l\'s z; what can\'t be; a disk with no room: said, the file as it was; the disk\'s check, and the PC\'s',
      init: 't_rc', cycles: 2000e6,
      get machine() { return { sd: this.cards = [zCard('zwritten'), fullCard()], input: typed(ZW_LINES) }; },
      get expect() { return expected(ZW_LINES); },
      check() {
        return this.cards.flatMap(c => {
          c.save();
          const v = new hydrafs.Volume(c.file), f = v.check().map(p => 'card ' + c.dev + ': ' + p);
          v.close();
          return f;
        });
      },
    },
    {
      name: 'zbind', what: 'names bound with -z (docs/design/plans/COMPRESS.md, step 5): what a program that knows nothing of it makes, empties or writes there is compressed, a device\'s bytes packed; a plain file there not read, nor added to (its bytes kept); its directories, its unions, a bind of it; ns, newns and a card\'s lib/namespace; HyForth\'s compressed, hylang\'s :compressed, BASIC\'s COMPRESSED; the disk\'s check',
      init: 't_rc', cycles: 1500e6,
      get machine() { return { sd: [bindCard()], input: typed(ZB_LINES) }; },
      get expect() { return expected(ZB_LINES); },
    },
    {
      name: 'closelost', jsOnly: FAULTS_JS, what: 'a write the disk loses after the program\'s last WRITE (a file\'s last block, kept back till it\'s closed) is its CLOSE\'s error: cp says it and ends with 1, mv leaves the source, tee, ed, as, BASIC (SAVE, CLOSE, a program\'s end) and hylang (close, save) say it',
      init: 't_rc', cycles: 400e6,
      get machine() {
        return { sd: [lostCard('closelost')], input: typed(LOST_LINES) };
      },
      get expect() { return expected(LOST_LINES); },
    },
    {
      name: 'closelost9p', jsOnly: FAULTS_JS, what: 'the same through exportfs: a 9P client\'s Tclunk of a file whose last block the disk lost gets the error (Rerror), and the fid is gone',
      init: 't_rc', cycles: 200e6,
      get machine() { this.nine = nineHost(LOST_9P); return { sd: [lostCard('closelost9p')], pcHost: this.nine.host, input: '\u0101exportfs &\r' }; },
      expect: ['\n9p-done\n'],
      check() { return this.nine.results ? this.nine.results.filter(x => x.fault).map(x => x.what + ': ' + x.fault) : ['the 9P messages didn\'t end']; },
    },
    {
      name: 'z9p', what: 'a marked directory and exportfs: files a 9P client makes in it are compressed, written and read anywhere, their lengths set; the directory keeps its mark when its mode is set',
      init: 't_rc', cycles: 200e6,
      get machine() { this.nine = nineHost(Z_9P); return { sd: [this.card = boxCard()], pcHost: this.nine.host, input: '\u0101exportfs &\r' }; },
      expect: ['\n9p-done\n'],
      check() {
        if (!this.nine.results) return ['the 9P messages didn\'t end'];
        const f = this.nine.results.filter(x => x.fault).map(x => x.what + ': ' + x.fault);
        this.card.save();
        const v = new hydrafs.Volume(this.card.file), e = v.tryWalk('box/f');
        f.push(...v.check());
        if (!(v.walk('box').mode & hydrafs.MODE_PACKED)) f.push('the directory has lost its mark');
        if (!e || !e.packed) f.push('box/f isn\'t compressed');
        else if (!v.read(e).equals(Buffer.concat([Z9P_TEXT.subarray(0, 700)], 9000))) f.push('box/f isn\'t what was written');
        v.close();
        return f;
      },
    },
    {
      name: 'closelostc', jsOnly: FAULTS_JS, what: 'the same in a C program (tests/ram/t_clib): close and fclose give -1 and errno, and the fd and the FILE are free',
      init: 't_rc', cycles: 200e6,
      pc: { files: { 't_clib.hyx': () => fs.readFileSync(path.join(__dirname, '..', '..', 'obj', 'tests', 't_clib.hyx')) } },
      get machine() {
        return { sd: [card(0, 'lostc', {}, (op, n) => (op === 'w' && n >= 10 ? 'refuse' : 0))], input: typed(LOSTC_LINES) };
      },
      expect: expected(LOSTC_LINES),
    },
    {
      name: 'keptback', jsOnly: FAULTS_JS, what: 'a block kept back for one file that can\'t be written when another file needs the buffer: the loss is the first file\'s, not the other\'s, which is written whole',
      init: 't_rc', cycles: 100e6,
      get machine() {
        return { sd: [lostCard('keptback'), card(1, 'keptback1', { big: '0123456789abcdef'.repeat(512) })], input: typed(KEPT_LINES) };
      },
      get expect() { return expected(KEPT_LINES); },
    },
    {
      name: 'slowcard', jsOnly: FAULTS_JS, what: 'an SD card that takes its time over a write (busy 480 ms, on the board\'s bus and on the Vera X\'s: the wait\'s in ticks, not in tries), one that refuses a write or a read once (tried again), and one that stops answering (an error, not a wait for good)',
      init: 't_rc', cycles: 400e6,
      get machine() {
        const once = new Set();
        const busy = (op, n) => (op === 'w' && n >= 10 ? 480 : 0);
        return { vera: { sd: card(0, 'slowv', {}, busy) }, sd: [
          card(0, 'slow0', {}, busy),
          card(1, 'slow1', { 'a.txt': 'a line\n' }, (op, n) => { if (n < 10 || once.has(op + n)) return 0; once.add(op + n); return 'refuse'; }),
          card(2, 'slow2', {}, (op, n, c) => { if (op === 'w' && n >= 10) c.gone = true; return c.gone ? 'gone' : 0; }),
        ], input: typed(SLOW_LINES) };
      },
      get expect() { return expected(SLOW_LINES); },
    },
    {
      name: 'noteline', what: 'a note that ends another program\'s read of a console file (a job in the background, killed) leaves the line being typed at the prompt; Ctrl-C there still drops its own',
      init: 't_rc', cycles: 100e6,
      machine: { input: NOTE_KEYS },
      expect: ['ABCDEF\nABCDEF\n%', '\nafter\n%'],
    },
    {
      name: 'notelineser', what: 'the same, at the base\'s console (ser): the job writes there, more than it takes at once',
      init: 'init', without: ['cons'], modules: ['ser'], cycles: 200e6,
      machine: { input: '\u0101rc\r' + SER_KEYS },
      expect: ['\nABCDEF\n%'],
    },
    {
      name: 'ctlnums', what: 'numbers written to the drivers\' ctl files: decimal, $hex and 0xhex; a word that isn\'t one, or one too big, is an error, and changes nothing; several lines in a write, each done, up to one that fails',
      init: 't_rc', cycles: 200e6,
      get machine() { return { vera: true, sd: [card(0, 'nums', { two: 'out 4\nout 5\n', bad: 'volume 62\nnote x 60\nvolume 63\n', echo: "echo 'volume 63\nnote x 60\nvolume 64' >/dev/sndctl\n" })], input: typed(NUM_LINES) }; },
      expect: expected(NUM_LINES),
    },
    {
      name: 'intoitself', what: 'cp -r of a directory into itself refused (by any name for it), and mv\'s; a directory made deeper than HydraFS walks (16) refused, and nothing left of it, so that rm -r can take away any tree there is',
      init: 't_rc', cycles: 400e6, machine: { input: typed(TREE_LINES) },
      expect: expected(TREE_LINES),
    },
    {
      name: 'nsfd', what: 'two tasks\' /proc/N/ns read a piece at a time, in turn (cmp): each its own',
      init: 't_rc', cycles: 100e6, machine: { input: typed(NSFD_LINES) },
      expect: expected(NSFD_LINES),
    },
    {
      name: 'ramstopped', what: 'init written to a stopped RAM disk\'s ctl: an error, not a silent nothing; started again, it\'s taken',
      init: 't_rc', cycles: 200e6, machine: { input: typed(RAMD_LINES) },
      expect: expected(RAMD_LINES),
    },
    {
      name: 'date2100', what: 'dates from March 2100 (2100 has no 29 February) as ls -l and BASIC show them; and 2096\'s 29 February',
      init: 't_rc', cycles: 200e6, machine: { input: typed(DATE_LINES) },
      expect: expected(DATE_LINES),
    },
  ],
};
