// ****************************************************************************
// options.js - the tests of the utilities' options for every day: cp's and mv's, ls's, more's, grep -r.
// (tests.js, the index: the suites in their order; ../lib: the helpers they share)
'use strict';
const fs = require('fs');
const path = require('path');
const { CARD_DIR, imageCard } = require('../lib/common.js');
const hydrafs = require('../../../base/tools/hydrafs.js');

const K = '\x1b[K';             // (A line wiped: the prompt follows on it)

// Lines typed at rc: [the line, what it prints (null: anything), what's typed as it runs, how it starts (with null)]
const input = lines => lines.map(l => {
  if (l[0].length > 127) throw new Error('a line longer than the console takes: ' + l[0]);
  return '\u0101' + l[0] + '\r' + (l[2] ? '\u0100' + l[2] : '');
}).join('');
const printed = lines => lines.filter(l => l[1] !== null || l[3]).map(l => l[3] ? '% ' + l[0] + '\n' + l[3] : '% ' + l[0] + '\n' + (l[1] ? l[1] + (l[1].endsWith(K) ? '' : '\n') : '') + '%');

// An empty card, or one with only left bytes free, and with files on it
function emptyCard(name, left, files) {
  const f = path.join(CARD_DIR, name + '0.img');
  fs.mkdirSync(CARD_DIR, { recursive: true });
  hydrafs.setNow(0x1000);
  hydrafs.mkfs(f, 8, 'OPT', undefined, true);
  const v = new hydrafs.Volume(f);
  for (const n in files || {}) v.put(n, files[n]);
  if (left) v.put('fill', Buffer.alloc((v.freeCount * v.cluster - left) >> 9 << 9));
  v.close();
  return [imageCard(0, f, 16384)];
}

const COPY = [
  ['cd /ram; mkdir a a/s b; echo one >a/x; echo two >a/y; echo deep >a/s/z; cp -rv a b', 'a/s/z -> b/a/s/z\na/x -> b/a/x\na/y -> b/a/y'],
  ['cp -ruv a b; echo three >a/x; echo ---; cp -ruv a b; cat b/a/x', '---\na/x -> b/a/x\nthree'],
  ['sleep 2; echo TWO >a/y; cp -ruv a b; cat b/a/y; echo new >a/n; cp -ruv a b', 'a/y -> b/a/y\nTWO\na/n -> b/a/n'],
  ['sleep 2; echo ME2 >b/y; cp -uv a/y b; cat b/y; cp a/y b/y; cat b/y', 'ME2\nTWO'],         // (b's is newer: left; and with no -u, not)
  ['cp -i a/x b/y; cat b/y', 'replace b/y? n\nTWO', 'n\r'],
  ['cp -i a/x b/y; cat b/y', 'replace b/y? yes, please do that\nthree', 'yes, please do that\r'],
  ['cp -i a/x b/new; cat b/new; cp -q a b; echo $status', 'three\nusage: cp [-riuv] from to, or cp [-riuv] from ... dir\nusage'],
];
const MOVE = [
  ['cd /ram; mkdir -p t/a/b t/e; for(i in 1 2 3 4 5 6 7 8 9) echo $i >t/a/f$i; cp /rom/README t/a/b/r; cp -r t keep', ''],
  ['mv t /sd/0/moved && ls -U; diff -r keep /sd/0/moved && echo same', 'bin/\nlib/\nkeep/\nsame'],
  ['mv -v /sd/0/moved/a/ back && ls /sd/0/moved; diff -r keep/a back && echo same',
    ['b/r', 1, 2, 3, 4, 5, 6, 7, 8, 9].map(n => n > 0 ? 'f' + n : n).map(n => '/sd/0/moved/a/' + n + ' -> back/' + n + '\n').join('') + '/sd/0/moved/a -> back\ne/\nsame'],
  ['ls -U /sd/0/moved /ram; diff -r keep/a back && echo same', 'e/\nbin/\nlib/\nback/\nkeep/\nsame'],
  ['mkdir /sd/0/z; compress /sd/0/z; cp -r keep/a /sd/0/z; ls -ld /sd/0/z/a | sed \'s/ .*//\'', 'dzrw-rw-rw-'],
  ['mkdir /sd/0/w; mv /sd/0/z/a /sd/0/w; ls -l /sd/0/w | sed \'s/ .*//\'; ls -l /sd/0/w/a | grep -c z; ls /sd/0/z', 'dzrw-rw-rw-\n10'],
  ['mv /sd/0/w/a/b/r r; mv r /sd/0/w; ls -l /sd/0/w | grep -c z; diff -r keep/a/b/r /sd/0/w/r && echo same', '1\nsame'],         // (Out of a compressed folder: not compressed)
  // What isn't moved stays: onto something, into itself, a disk's root, a bound folder in it
  ['mkdir q o o/q; mv keep/a q; mkdir q/x; mv q o; echo $status; mv q q/x; echo $status; mv /sd/0 q; echo $status', 'mv: o/q: already exists\n1\n' +
    'mv: q/x/q: a directory can\'t go into itself\n1\nmv: /sd/0: another disk, or a mount point: not removed\n1'],
  ['mv back q/a; ls q/a/back | wc -l; diff -r q/a/b q/a/back/b && ls -U o/q q', '     10\na/\nx/'],
  ['bind /rom/lib q/x; mv q /sd/0/q; echo $status; unmount q/x; ls -U q; ls q/a | wc -l; ls /sd/0/q',
    'mv: q/x: another disk, or a mount point: not removed\nmv: q: not moved: some of it can\'t be copied\n1\na/\nx/\n     11\na/'],
  ['cd q/a; mv -i f1 f2; cat f1; mv -iv f1 f2; cat f2', 'replace f2? n\n1\nreplace f2? y\nf1 -> f2\n1', 'n\r\u0100\u0100y\r'],
  ['mv -i f3 /sd/0/w/r; ls f3; mv -i f3 /sd/0/w/r; cat /sd/0/w/r', 'replace /sd/0/w/r? n\nf3\nreplace /sd/0/w/r? y\n3', 'n\r\u0100\u0100y\r'],
];
// A card with no room for all of it: nothing's lost
const FULL = [
  ['cd /ram; mkdir d; for(i in 1 2 3 4 5 6 7 8 9) cat /rom/README /rom/README >d/$i; cp -r d keep; mv d /sd/0; echo $status', null],
  ['diff -r d keep && echo all here', 'all here'], ['mv d/8 d/9 /sd/0; echo $status; ls d | wc -l; cmp d/8 keep/8', null, '', 'mv: /sd/0/8: disk full\nmv: /sd/0/9: disk full\n1\n      9\n%'],
];

// ls in order: a small folder, then one of more than are kept at a time (LSMANY: 100), and /bin (a union)
const LS = [
  ['cd /ram; mkdir d d/Sub; echo 1 >d/b; sleep 2; echo 333 >d/C; sleep 2; echo 22 >d/a; ls -1 d', 'a\nb\nC\nSub/'],
  ['ls -1r d; echo; ls -1S d; echo; ls -1Sr d', 'Sub/\nC\nb\na\n\nC\na\nb\nSub/\n\nSub/\nb\na\nC'],
  ['rmdir d/Sub; ls -1t d; echo; ls -1tr d; ls -lt d | sed \'s/.*:.. //\'', 'a\nC\nb\n\nb\nC\na\na\nC\nb'],
  ['cd d; ls -1t b C a none; ls -tC a b C /ram/d; ls -ldt . | sed \'s/.* //\'', 'ls: none: not found\na\nC\nb\na  C  b\na  C  b\n.'],
  ['cd /ram; mkdir m; for(i in `{seq 100}) echo $i >m/n$i; ls -C m',
    Array.from({ length: 100 }, (_, i) => 'n' + (i + 1)).sort().map((n, i) => i % 13 === 12 || i === 99 ? n + '\n' : n.padEnd(6)).join('').trimEnd()],
  ['ls m >1; ls m | sort >2; cmp 1 2 && ls -r m | sort >3; cmp 2 3 && ls -r m | sort -r >1; ls -r m >2; cmp 1 2 && echo same', 'same'],
  ['ls d; ls d | cat; ls -C d | cat; ls -U d | wc -l; ls -lU d | wc -l', 'a  b  C\na\nb\nC\na  b  C\n      3\n      3'],
  ['ls /bin >1; ls /bin | sort >2; cmp 1 2 && ls -C /bin', null],
  ['ls -C d/a; ls -C /none; echo $status; mkdir e; ls -C e; ls -1 e; ls -1tS d', 'd/a\nls: /none: not found\n1\na\nC\nb'],
  ['echo all done', 'all done'],
];

// more's keys, a file of 100 lines; lines longer than the screen's wide, tabs and controls; a text longer than its memory; a
// pipe's; two files; its output not the console.  (Each key after what the one before shows)
const LINES = (f, n) => String(n + fs.readFileSync(path.join(__dirname, '../..', f), 'latin1').split('\n').length - 1).padStart(3);
const KEYS = s => [...s].map(k => '\u0100' + k).join('');
const M = '--more--' + K, E = '--end--' + K, C = '\x1b[H\x1b[2J';
const rows = (a, b, w = '') => { let s = ''; for (; a <= b; a++) s += w + a + '\n'; return s; };
const HELP = 'space: on  b: back  j k: a line  g G: start, end  /word n: find  q: stop ';
const LONG = Array.from({ length: 30 }, (_, i) => i + 1 + ':' + 'x'.repeat(i * 10) + (i % 3 ? '\t|\r\n' : '\x07\x1b[7mrev\x1b[0m\n')).join('');
// LONG's rows as they should be shown, 80 wide
const LONG_ROWS = LONG.split('\n').slice(0, -1).flatMap(l => {
  const out = [''];
  let col = 0;
  for (const t of l.match(/\x1b\[\d*m|[^]/g)) {
    if (t.length > 1) { out[out.length - 1] += t; continue; }
    if (t < ' ' && t !== '\t') continue;
    if (col === 80) { out.push(''); col = 0; }
    const n = t === '\t' ? 8 - col % 8 : 1;
    out[out.length - 1] += t === '\t' ? ' '.repeat(n) : t;
    col += n;
  }
  return out;
}).map(l => l + '\n');
const MORE = [
  ['cd /ram; seq 100 >n; more n', rows(1, 23) + M + rows(24, 46) + M + C + rows(1, 23) + M + rows(24, 24) + M + C + rows(1, 23) + M + C + rows(78, 100) + E + C +
    rows(55, 77) + M + C + rows(78, 100) + E + C + rows(1, 23) + M + '/7.' + K + C + rows(70, 92) + M + C + rows(71, 93) + M + C + rows(72, 94) + M +
    '/none such' + K + 'not found: ' + M + HELP + M, KEYS(' bjkGbGg') + '\u0100/7.\r' + KEYS('nn') + '\u0100/none such\r' + KEYS('hq')],
  ['more n', rows(1, 23) + M + rows(24, 46) + M + rows(47, 69) + M + rows(70, 92) + M + rows(93, 100).trimEnd(), KEYS('  \r ')],
  ['more /sd/0/long', LONG_ROWS.slice(0, 23).join('') + M + LONG_ROWS.slice(23, 46).join('') + M + C + LONG_ROWS.slice(0, 23).join('') + M, KEYS(' bq')],
  ['more /sd/0/big', null, KEYS('Ggq'), rows(1, 23, 'L') + M + C + rows(149978, 150000, 'L') + E + C + 'L'],     // (Its start is lost, its memory full)
  ['cat n n | more', rows(1, 23) + M + C + rows(78, 100) + E + C + rows(55, 77) + M, KEYS('Gbq')],
  ['more n none /rom/lib/namespace | wc -l; more none; echo $status; more -x; seq 5 >s; more s s',
    'more: none: not found\n    ' + LINES('romfs/lib/namespace', 100) + '\nmore: none: not found\n1\nusage: more [file ...]\n' + (rows(1, 5) + rows(1, 5)).trimEnd()],
  ['echo all done', 'all done'],
];
// grep -r: a tree with a folder of another disk's in it, and a file that isn't text
const GREP = [
  ['cd /ram; mkdir d d/a d/a/b d/r; echo one two >d/x; echo two three >d/a/y; echo Two >d/a/b/z; cp /bin/ls d/a/ls', ''],
  ['grep -r two d; echo $status; grep -ril TWO d; grep -rh two d; grep -rc two d',
    'd/a/y:two three\nd/x:one two\n\nd/a/b/z\nd/a/y\nd/x\ntwo three\none two\nd/a/b/z:0\nd/a/y:1\nd/a/ls:0\nd/x:1'],
  ['cd d; grep -r two; grep -r two . a x; grep -rn none; echo $status; cd ..',
    'a/y:two three\nx:one two\n./a/y:two three\n./x:one two\na/y:two three\nx:one two\nno matches'],
  ['bind /rom/lib d/r; grep -r two d; grep -rs two d; unmount d/r; grep two d d/x; echo $status',
    'd/a/y:two three\ngrep: d/r: another disk: not looked in\nd/x:one two\nd/a/y:two three\nd/x:one two\ngrep: d: a directory (-r: what\'s in it)\nd/x:one two\n'],
  ['cd /sd/0; grep two *; grep -v two bin; grep -l two bin; cat bin | grep -c two',
    'bin: not text, but it matches\ntext:\x1b[1mtwo\x1b[0m\tthree\none\nbin\n1'],
  ['echo all done', 'all done'],
];

// The smaller tools' options
const LINES1 = [
  ['cd /ram; seq 30 >n; head -n 2 n; head -n3 n; head -1 n; head -n n; echo $status', '1\n2\n1\n2\n3\n1\nusage: head [-N | -n N] [file ...]\nusage'],
  ['tail -n 2 n; tail -n1 n; tail +29 n; tail -n +30 n; tail +31 n; tail -n 0 n; seq 5 | tail +4', '29\n30\n30\n29\n30\n30\n4\n5'],
  ['tail -n x n; tail -f2 n; echo $status; tail +5x n',
    'usage: tail [-N | +N | -n N | -n +N] [-f] [file]\nusage: tail [-N | +N | -n N | -n +N] [-f] [file]\nusage\nusage: tail [-N | +N | -n N | -n +N] [-f] [file]'],
  ['{sleep 1; echo more >>n; sleep 1; echo end >>n} & tail -n 1 -f n', '30\nmore\nend\n', '\u0100'.repeat(6) + '\x03'],
  ['seq 3 | tail -f; {echo a; echo b; echo b; echo c; echo c; echo c} >u; uniq -d u; uniq -u u; uniq -cd u; uniq -du u', '1\n2\n3\nb\nc\na\n      2 b\n      3 c'],
  ['date >1; sleep 0.5; sleep .25; sleep 1.5; date >2; sleep 1.x; echo $status; sleep .; sleep 0.129; echo $status', 'usage: sleep seconds\nusage\nusage: sleep seconds\n'],
  ['mkdir t t/a t/b; cp n t/a; cp n t/b; cp n t; du t; du -s t; du -s t/a t/b; du -as t', '1\tt/a\n1\tt/b\n3\tt\n3\tt\n1\tt/a\n1\tt/b\n3\tt'],
  ['{df; df /ram; df . n; df /dev; df none /rom} >[2]/dev/null | sed \'s/ .*//\'; df /dev none; echo $status',
    'disk\nx\nr\ns\ndisk\nr\ndisk\nr\nr\ndisk\ndisk\nx\ndisk  kind   size        free        label\ndf: /dev: not on a disk\ndf: none: not found\n1'],
  ['echo all done', 'all done'],
];
const LINES2 = [
  ['cd /ram; {echo pear 10 x; echo fig 9 b; echo apple 10 a; echo kiwi 100 c} >f; sort -k 2 f; sort -nk2 f',
    'apple 10 a\npear 10 x\nkiwi 100 c\nfig 9 b\nfig 9 b\napple 10 a\npear 10 x\nkiwi 100 c'],
  ['sort -k3 f; sort -n -k 2,2 -r f; sort -nuk2,2 f',
    'apple 10 a\nfig 9 b\nkiwi 100 c\npear 10 x\nkiwi 100 c\npear 10 x\napple 10 a\nfig 9 b\nfig 9 b\npear 10 x\nkiwi 100 c'],
  ['{echo b:2:z; echo a::y; echo c:10:x} >c; sort -t : -k2 c; sort -t: -nk2,2 c; sort -t: -k3 c',
    'c:10:x\nb:2:z\na::y\na::y\nb:2:z\nc:10:x\nc:10:x\na::y\nb:2:z'],
  ['sort -o f f; cat f; sort -t ab f; echo $status; sort -k 0 f; sort -k 2,1 f; sort -o /none/x f; echo $status',
    'apple 10 a\nfig 9 b\nkiwi 100 c\npear 10 x\nusage: sort [-bfnru] [-k N[,M]] [-t C] [-o out] [file ...]\nusage\nusage: sort [-bfnru] [-k N[,M]] [-t C] [-o out] [file ...]\nusage: sort [-bfnru] [-k N[,M]] [-t C] [-o out] [file ...]\nsort: /none/x: read-only\n1'],
  ['sed -i s/1/one/ f c; cat f c; ls -U; cp f g; sed -i -e 1d -e \'$s/$/!/\' f g; cat f g; sed -in 2p g; cat g; sed -i 1q f; cat f',
    'apple one0 a\nfig 9 b\nkiwi one00 c\npear one0 x\nb:2:z\na::y\nc:one0:x\nbin/\nlib/\nc\nf\nfig 9 b\nkiwi one00 c\npear one0 x!\n' +
    'fig 9 b\nkiwi one00 c\npear one0 x!\nkiwi one00 c\nfig 9 b'],
  ['mkdir d; sed -i s/a/b/ d none; echo $status; ls d; sed -i p; echo $status; sed -i s/b/B/ /ram/c /rom/README; ls -U; cat c',
    'sed: d: a directory\nsed: none: not found\n1\nusage: sed [-in] [-e script] [-f file] [script] [file ...]\nusage\nsed: /rom/sed.tmp: read-only\nbin/\nlib/\ng\nf\nd/\nc\nB:2:z\na::y\nc:one0:x'],
  ['echo all done', 'all done'],
];

// play's songs one after another
const SONGS = [
  ['cd /ram; {echo \'@p { gm 0 }\'; echo \'A @p l8 c d\'} >a.mml; {echo \'@p { gm 0 }\'; echo \'B @p l8 e\'} >b.mml', ''],
  ['play a.mml nosuch /rom/README b.mml; echo $status', 'play: nosuch: not found\nplay: /rom/README: not a song\n1'],
  ['play b.mml a.mml; echo $status; play -l nosuch none; echo $status', '\nplay: nosuch: not found\nplay: none: not found\n1'],
  ['play -l a.mml b.mml', null, '\u0100'.repeat(40) + '\x03'],
  ['echo all done', 'all done'],
];

// The small programs: cal, tr, time, sum, file
const SMALL1 = [
  ['cal 2 2028; cal -m 12 2026', '   February 2028\nSu Mo Tu We Th Fr Sa\n       1  2  3  4  5\n 6  7  8  9 10 11 12\n13 14 15 16 17 18 19\n20 21 22 23 24 25 26\n27 28 29\n   December 2026\nMo Tu We Th Fr Sa Su\n    1  2  3  4  5  6\n 7  8  9 10 11 12 13\n14 15 16 17 18 19 20\n21 22 23 24 25 26 27\n28 29 30 31'],
  ['cal 2100 | head -13', '                              2100\n\n      January               February               March\nSu Mo Tu We Th Fr Sa  Su Mo Tu We Th Fr Sa  Su Mo Tu We Th Fr Sa\n                1  2      1  2  3  4  5  6      1  2  3  4  5  6\n 3  4  5  6  7  8  9   7  8  9 10 11 12 13   7  8  9 10 11 12 13\n10 11 12 13 14 15 16  14 15 16 17 18 19 20  14 15 16 17 18 19 20\n17 18 19 20 21 22 23  21 22 23 24 25 26 27  21 22 23 24 25 26 27\n24 25 26 27 28 29 30  28                    28 29 30 31\n31\n\n       April                  May                   June\nSu Mo Tu We Th Fr Sa  Su Mo Tu We Th Fr Sa  Su Mo Tu We Th Fr Sa'],
  ['cal 9 1583; cal 1582; echo $status; cal 13 2000; cal 0; cal x; cal 8 | wc -l', '   September 1583\nSu Mo Tu We Th Fr Sa\n             1  2  3\n 4  5  6  7  8  9 10\n11 12 13 14 15 16 17\n18 19 20 21 22 23 24\n25 26 27 28 29 30\nusage: cal [-m] [month] [year]\nusage\nusage: cal [-m] [month] [year]\nusage: cal [-m] [month] [year]\nusage: cal [-m] [month] [year]\n      7'],
  ['echo 2026-08-05 10:00:00 >/dev/time; cal; cal 8; cal -m; echo 2026-08-31 10:00:00 >/dev/time; cal', '    August 2026\nSu Mo Tu We Th Fr Sa\n                   1\n 2  3  4 \x1b[7m 5\x1b[27m  6  7  8\n 9 10 11 12 13 14 15\n16 17 18 19 20 21 22\n23 24 25 26 27 28 29\n30 31\n    August 2026\nSu Mo Tu We Th Fr Sa\n                   1\n 2  3  4 \x1b[7m 5\x1b[27m  6  7  8\n 9 10 11 12 13 14 15\n16 17 18 19 20 21 22\n23 24 25 26 27 28 29\n30 31\n    August 2026\nMo Tu We Th Fr Sa Su\n                1  2\n 3  4 \x1b[7m 5\x1b[27m  6  7  8  9\n10 11 12 13 14 15 16\n17 18 19 20 21 22 23\n24 25 26 27 28 29 30\n31\n    August 2026\nSu Mo Tu We Th Fr Sa\n                   1\n 2  3  4  5  6  7  8\n 9 10 11 12 13 14 15\n16 17 18 19 20 21 22\n23 24 25 26 27 28 29\n30 \x1b[7m31\x1b[27m'],
  ['echo Hello, World | tr a-z A-Z; echo Hello | tr -d l; echo aabbcc | tr -s a-b; echo a-b:c | tr -c a-z\\n _', 'HELLO, WORLD\nHeo\nabcc\na_b_c'],
  ['echo one  two | tr -s [:space:] \\n; echo Hi 5 | tr [:upper:][:digit:] x; seq 3 | tr \\n ,; echo; echo abc | tr -ds b c', 'one\ntwo\nxi x\n1,2,3,\nac'],
  ['tr; echo $status; tr a; tr -d a b; tr z-a x; tr [:foo:] x; echo $status; seq 400 | tr 0-9 a-j | tail -1', 'usage: tr [-cds] set1 [set2]\nusage\nusage: tr [-cds] set1 [set2]\nusage: tr [-cds] set1 [set2]\ntr: a range the wrong way round\ntr: no such kind of character\nbad set\neaa'],
  ['time sleep 0.5 >[2]/ram/t; sed \'s/^0.[56]. s/S/\' /ram/t; time ls /nosuch >[2=1] | head -1', 'S\nls: /nosuch: not found'],
  ['time nosuch; time cd; time; time scom x >[2=1] | head -1', 'time: nosuch: not found\ntime: cd: not found\nusage: time command [argument ...]\nplay: x: not found'],
  ['cd /ram; echo hi >a; time test -f nosuch >[2]/dev/null; echo $status; time test -f a >[2]/dev/null; echo $status', 'false\n'],
  ['echo -n 123456789 >n; sum n; sum <n; seq 2000 >s; sum s n nosuch /ram; echo $status', 'cbf43926         9 n\ncbf43926         9\n5af99da9      8893 s\ncbf43926         9 n\nsum: nosuch: not found\nsum: /ram: a directory\n1'],
  ['sum s n >l; sum -c l; echo $status; echo x >>s; echo y >l2; sum -c l l2 none; echo $status; rm n; sum -c l', 's: ok\nn: ok\n\ns: differs\nn: ok\nsum: l2: not a list of sums: y\nsum: none: not found\n1\ns: differs\nsum: n: not found'],
  ['echo all done', 'all done'],
];
const SMALL2 = [
  ['cd /sd/0; file *', 'crlf: text, its lines ended as a PC\'s\ndata: data\ndb: a HyBase database\nempty: empty\nesc: text\nimg: a disk\'s image, with partitions\nlatin: data\npng: a PNG picture\nprg: a Commodore or X16 program\ntar: a tar archive\nutf8: text, in UTF-8\nwav: a WAV sound\nzsm: a ZSM song'], ['file /bin/ls /bin/sed /bin/rc /bin/scom /ram /dev/cons /rom/README none; echo $status; file', '/bin/ls: a program: ls, run in a bank\n/bin/sed: a program\n/bin/rc: a program: rc, in the ROM\n/bin/scom: a script\n/ram: a directory\n/dev/cons: a device\'s file (#c)\n/rom/README: text\nfile: none: not found\n1\nusage: file name ...'],
  ['echo all done', 'all done'],
];
const KINDS = { empty: '', crlf: 'a\r\nb\r\n', utf8: 'caf\u00c3\u00a9\n', latin: 'caf\u00e9\n', data: 'a\0b', png: '\x89PNG\r\n\x1a\n', wav: 'RIFF\0\0\0\0WAVEfmt ', zsm: 'zm\x01' + '\0'.repeat(13), db: 'HYBASE\x01\0\0',
  tar: 'x'.padEnd(257, '\0') + 'ustar' + '\0'.repeat(250), img: '\0'.repeat(510) + '\x55\xaa', prg: '\x01\x08\0\0', esc: '\x1b[1mbold\x1b[0m\n' };

module.exports = {
  tests: [
    {
      name: 'smallprogs', what: 'cal: months and years, leap years, today; tr: sets, ranges, kinds, -c, -d, -s; time; sum, and its lists looked at again',
      init: 't_rc', cycles: 2000e6,
      machine: { input: input(SMALL1) },
      expect: printed(SMALL1),
    },
    {
      name: 'filekinds', what: 'file: what each is, by what is in it: programs, sounds, pictures, disks, texts of each kind, data; a device is not read',
      init: 't_rc', cycles: 900e6,
      get machine() { return { sd: emptyCard('filekinds', 0, Object.fromEntries(Object.entries(KINDS).map(([n, t]) => [n, Buffer.from(t, 'latin1')]))), input: input(SMALL2) }; },
      expect: printed(SMALL2),
    },
    {
      name: 'playlist', what: 'play of several songs, one after another; one that can\'t be played said, the rest played; -l, over again till Ctrl-C',
      init: 't_rc', cycles: 1500e6,
      get machine() { return { ymLog: true, input: input(SONGS) }; },
      expect: printed(SONGS),
      check(m) {
        const n = m.ym.keyOns.length;
        this.notes = [n + ' key-ons'];
        return n >= 10 ? [] : ['only ' + n + ' key-ons: a list of songs should have six, and -l at least four more'];
      },
    },
    {
      name: 'smallopts', what: 'head -n, tail -n +N -f, uniq -d -u, sleep of a part of a second, du -s, df of a name',
      init: 't_rc', cycles: 4000e6,
      machine: { input: input(LINES1) },
      expect: printed(LINES1),
    },
    {
      name: 'sortsed', what: 'sort by a field (-k, -t), into a file (-o, one it reads too); sed -i: files changed themselves, each on its own, a directory and one that can\'t be left as they were',
      init: 't_rc', cycles: 1500e6,
      machine: { input: input(LINES2) },
      expect: printed(LINES2),
    },
    {
      name: 'morekeys', what: 'more: a screen, back, a line, the ends, a word found; long lines and controls; a text longer than its memory; a pipe; not a console',
      init: 't_rc', cycles: 1500e6,
      get machine() {
        return { sd: emptyCard('morekeys', 0, {
          long: Buffer.from(LONG),
          big: Buffer.from(Array.from({ length: 150000 }, (_, i) => 'L' + (i + 1)).join('\n') + '\n') }), input: input(MORE) };
      },
      expect: printed(MORE),
    },
    {
      name: 'greptree', what: 'grep -r: the files in a tree, not another disk bound in it; -h, -c, -l with it; a directory without it, and what isn\'t text',
      init: 't_rc', cycles: 900e6,
      get machine() {
        return { sd: emptyCard('greptree', 0, { bin: Buffer.from('one\ntwo\x01\x02\n'), text: Buffer.from('\x1b[1mtwo\x1b[0m\tthree\r\n') }), input: input(GREP) };
      },
      expect: printed(GREP),
    },
    {
      name: 'lsorder', what: 'ls: by name, -t, -S and -r: by time and length, and the other way; columns at a console, lines in a pipe, -1, -C; -U; folders of many, and a union',
      init: 't_rc', cycles: 1500e6,
      machine: { input: input(LS) },
      expect: printed(LS),
    },
    {
      name: 'cpoptions', what: 'cp -u (only what is newer, or as long no more), -v (said), -i (asked)',
      init: 't_rc', cycles: 600e6,
      machine: { input: input(COPY) },
      expect: printed(COPY),
    },
    {
      name: 'mvfolders', what: 'mv of folders to another folder and another disk and back: all of it there and none left behind, compressed ones still so; onto something, into itself, a disk, one with another disk bound in it: refused, nothing lost; -i and -v',
      init: 't_rc', cycles: 1500e6,
      get machine() { return { sd: emptyCard('mvfolders'), input: input(MOVE) }; },
      expect: printed(MOVE),
    },
    {
      name: 'mvfull', what: 'mv of a folder to a card without the room: it stays, whole',
      init: 't_rc', cycles: 1500e6,
      get machine() { return { sd: emptyCard('mvfull', 65536), input: input(FULL) }; },
      expect: printed(FULL),
    },
  ],
};
