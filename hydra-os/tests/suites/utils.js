// ****************************************************************************
// utils.js - the tests of what goes through files and names: the utilities xargs, walk, test, seq, basename; man; the
// regular expressions (grep's and sed's); sed; diff; tar; and fat, a PC's cards.  The PC's side of the test checks what
// it can: JavaScript's expressions, a change applied, tar files and FAT disks made and read by code of its own.
// (tests.js, the index: the suites in their order; ../lib: the helpers they share)
'use strict';
const fs = require('fs');
const path = require('path');
const { CARD_DIR, imageCard } = require('../lib/common.js');
const { pack, unpack } = require('../../../base/tools/pack.js');
const OBJ = path.join(__dirname, '..', '..', 'obj');

// Lines typed at rc, each at its prompt, and what each prints (null: nothing; a third element true: how it starts)
const FAST_LINE = 'echo b115200 >/dev/serctl';
const input = lines => [[FAST_LINE], ...lines].map(l => {
  if (l[0].length > 127) throw new Error('a line longer than the console takes: ' + l[0]);
  return '\u0101' + l[0] + '\r';
}).join('');
const printed = lines => lines.map(l => '% ' + l[0] + '\n' + (l[2] ? l[1] : (l[1] === null ? '' : l[1] + '\n') + '%'));

// Numbers that look random and are the same each time
function dice(seed) {
  let s = seed;
  return n => { s = (Math.imul(s, 1103515245) + 12345) & 0x7fffffff; return (s >> 8) % n; };
}

// ---- xargs, walk, test, seq, basename
const NAME_LINES = [
  ['mkdir -p /ram/t/a/b; cd /ram/t; echo one >one; echo two >a/two; touch a/b/none; mkdir c', null],
  ['walk', 'a\na/b\na/b/none\na/two\none\nc'],
  ['walk -d a c; walk -f; walk one nope; echo $status', 'a/b\na/b/none\na/two\none\none\nwalk: nope: not found\n1'],
  ['walk /ram/t/a; walk -x; echo $status', '/ram/t/a/b\n/ram/t/a/b/none\n/ram/t/a/two\nusage: walk [-df] [name ...]\nusage'],
  ['seq 3; seq 4 6; seq 10 -5 0; seq 5 1; seq -1 1', '1\n2\n3\n4\n5\n6\n10\n5\n0\n-1\n0\n1'],
  ['seq -w 8 10; seq -w -- -5 5 5; seq 2147483646 2147483647; seq x; echo $status', '08\n09\n10\n-5\n00\n05\n2147483646\n2147483647\nusage: seq [-w] [first [step]] last\nusage'],
  ['for(i in `{seq 1 2 5}) echo -n $i^,; echo', '1,3,5,'],
  ['basename /a/b.txt; basename /a/b.txt .txt; basename a/ ; basename .txt .txt; basename /', 'b.txt\nb\na\n.txt\n/'],
  ['basename -d /a/b.txt; basename -d b; basename -d /b; basename -d a/b/; basename; echo $status', '/a\n.\n/\na\nusage: basename name [ending] | basename -d name\nusage'],
  ['fn t {if(test $*) echo -n y; if not echo -n n}', null],
  ['t -e one; t -e no; t -d a; t -d one; t -f one; t -f a; t -s one; t -s a/b/none; t -w one; t -w /rom/README; echo', 'ynynynynyn'],
  ['x=(); t -z $x; t -n $x; t -e $x; t -n x; t -z x; t x; t $x; t a = a; t a = b; t a != b; t -e = -e; echo', 'ynnynynynyy'],
  ['t 5 -eq 05; t 5 -ne 5; t -5 -lt 3; t 3 -lt -5; t 3 -le 3; t 4 -gt 3; t 2 -ge 3; t 70000 -gt 65536; echo', 'ynynyyny'],
  ["t ! -e no; t -e one -a -e no; t -e no -o -e one; t '(' -e no -o -e one ')' -a ! -d one; t ! ! -e one; echo", 'ynyyy'],
  ['t one -nt nothere; t nothere -nt one; t nothere -ot one; t one -ot one; echo', 'ynyn'],
  ['test 5 -eq x; echo $status; test a b; echo $status; if(test -d a) echo yes; if(! test -d one) echo no', 'test: x: not a number\nbad number\nusage: test expression\nusage\nyes\nno'],
  ['seq 5 | xargs -n 2 echo and; echo | xargs echo none; echo one two | xargs basename; echo $status', 'and 1 2\nand 3 4\nand 5\none two\n'],
  ["ls -U | xargs -n 1 echo '{}' is there", 'a/ is there\none is there\nc/ is there'],
  ['mkdir m; cd m; seq 1000 1149 | xargs touch; ls | wc -l; ls | xargs rm; ls | wc -l; cd ..', '    150\n      0'],
  ['seq 5000 | head -2; walk /rom | head -1; cat /rom/doc/api.md | head -1 | wc -l; ls -lU /rom/bin | sort | head -1 | wc -l', '1\n2\n/rom/README\n      1\n      1'],
  ['sed p /rom/doc/api.md | head -1 | wc -l; grep . /rom/doc/api.md | head -1 | wc -l; xd /rom/README | head -1 | wc -l', '      1\n      1\n      1'],
  ['echo nope | xargs cat; echo $status; echo x | xargs nosuch; echo $status; xargs; echo $status', 'cat: nope: not found\n1\nxargs: nosuch: not found\n1\nusage: xargs [-n N] command [argument ...]\nusage'],
];

// ---- compress: streams made here and unpacked on the PC, and the other way (the kernel's own test: the base's pack)
const PLAIN = {
  text: () => fs.readFileSync(path.join(__dirname, '..', '..', '..', 'base', 'kernel', 'file.s')).subarray(0, 30000),
  code: () => fs.readFileSync(path.join(OBJ, 'programs', 'ls.hyx')),
  noise: () => { const r = dice(5); return Buffer.from(Array.from({ length: 6000 }, () => r(256))); },
  zeros: () => Buffer.alloc(9000),
};
const COMPRESS_LINES = [
  ['fn e {echo $status}; cd /pc; for(i in text code noise zeros) {compress <$i >$i.hz; e; compress -d <$i.pc >$i.out; e}', '\n\n\n\n\n\n\n'],
  ['cat /rom/bin/ls | compress | compress -d >/ram/ls; cmp /ram/ls /rom/bin/ls; e', ''],
  ['compress </dev/null | wc -c; compress </dev/null | compress -d | wc -c; compress -d </dev/null | wc -c', '     10\n      0\n      0'],
  ['{echo one | compress; echo two} | {compress -d; cat}', 'one\ntwo'],
  ['r=/rom/README; cd /ram; {compress <$r; compress <$r} >z; {compress -d; compress -d >b} <z >a; cmp a $r; cmp b $r; e; cd /pc', ''],
  ['echo hello | compress -d; e; compress -d <cut >/dev/null; e; compress -d <bad >/dev/null; e',
    'compress: not a compressed stream\n1\ncompress: the stream is damaged, or its end is missing\n1\ncompress: the stream is damaged, or its end is missing\n1'],
  ['compress -r; e; compress -x x; e; compress <text | head -1 >/dev/null; e', 'usage: compress [-d] <in >out, or compress [-d] name ...\nusage\nusage: compress [-d] <in >out, or compress [-d] name ...\nusage\n'],
  ['{sleep 100 | compress >/ram/k}&', null],
  ['sleep 1; slay compress sleep; sleep 1; compress -d </ram/k; e; ls -lU /ram/k | wc -l', '\n      1'],
];

// ---- The regular expressions: patterns made up, each tried on lines made up, on both sides
const EXPRESSIONS = 48;
function expressions() {
  const r = dice(11), lines = Array.from({ length: 90 }, () => Array.from({ length: r(11) }, () => 'abcA '[r(5)]).join(''));
  const atom = d => { const k = r(d ? 9 : 7); return k < 4 ? 'abc'[r(3)] : k === 4 ? '.' : k === 5 ? '[ab]' : k === 6 ? '[^a ]' : '(' + either(d - 1) + ')'; };
  const row = d => Array.from({ length: 1 + r(3) }, () => atom(d) + ['', '', '', '*', '+', '?'][r(6)]).join('');
  const either = d => r(3) ? row(d) : row(d) + '|' + row(d);
  const list = [];
  for (let i = 0; i < EXPRESSIONS; i++) {
    const e = either(2);
    list.push({ e, grep: r(4) ? e : r(2) ? '^' + e : '(' + e + ')$', fold: r(4) === 0 });
  }
  return { lines, list };
}
// sed's s/e/<&>/g of a line, as POSIX has it: the first place it matches, the longest there
function marked(e, fold, s) {
  const whole = new RegExp('^(?:' + e + ')$', fold ? 'i' : '');
  let out = '', from = 0, end = -1;                           // (end: where the last one ended)
  while (from <= s.length) {
    let len = -1;
    for (let n = s.length - from; n >= 0 && len < 0; n--) if (whole.test(s.slice(from, from + n))) len = n;
    if (len < 0 || (len === 0 && from === end)) { out += s[from] || ''; from++; continue; }
    out += '<' + s.slice(from, from + len) + '>';
    if (len === 0) { out += s[from] || ''; from++; } else { from += len; end = from; }
  }
  return out;
}

// ---- sed
const T = 'one apple\ntwo pears\nthree plums\n\nfour figs\nfive dates';
const SED_LINES = [
  ['cd /ram; cp /pc/t /pc/sc .; fn e {echo status $status}', null],
  ["sed 's/e/E/' t; e", 'onE apple\ntwo pEars\nthrEe plums\n\nfour figs\nfivE dates\nstatus'],
  ["sed -n '2p;$p' t; sed '2,4d' t; sed '/two/,/^$/d' t; sed '3q' t", 'two pears\nfive dates\none apple\nfour figs\nfive dates\none apple\nfour figs\nfive dates\none apple\ntwo pears\nthree plums'],
  ["sed 's/([a-z]+) ([a-z]+)/\\2 \\1/' t", 'apple one\npears two\nplums three\n\nfigs four\ndates five'],
  ["sed 's/[aeiou]/<&>/g;3q' t; echo abc | sed 's/x*/-/g'; echo baaac | sed 's/a*/x/g'", '<o>n<e> <a>ppl<e>\ntw<o> p<e><a>rs\nthr<e><e> pl<u>ms\n-a-b-c-\nxbxcx'],
  ["sed 's/e/E/2;s/$/./' t; sed -n 's/P/Q/ip' t", 'one applE.\ntwo pears.\nthreE plums.\n.\nfour figs.\nfive datEs.\none aQple\ntwo Qears\nthree Qlums'],
  ['sed -f sc t', 'one Apple\n2 peArs\n2 peArs\nthree plums\n\nfour figs\nfive dAtes\nthe end'],
  ["sed '=;s/ .*//' t | sed 6q; sed 'y/abc/xyz/;1!d' t; sed '1i before' t | sed '2a after' | head -4", '1\none\n2\ntwo\n3\nthree\none xpple\nbefore\none apple\nafter\ntwo pears'],
  ["sed '2,3c changed' t; sed '$!N;s/\\n/+/' t", 'one apple\nchanged\n\nfour figs\nfive dates\none apple+two pears\nthree plums+\nfour figs+five dates'],
  ["sed -n '1!G;h;$p' t; seq 5 | sed -n 'x;p'; seq 3 | sed 'H;$!d;x;s/\\n/,/g'", 'five dates\nfour figs\n\nthree plums\ntwo pears\none apple\n\n1\n2\n3\n4\n,1,2,3'],
  ["echo ab | sed ':a;s/^(.?.?.?.?.?.?.?)$/ \\1/;ta'; seq 6 | sed '$!N;P;D' | wc -l; seq 9 | sed '3,5{/4/!d};/7/b;s/$/!/'", '      ab\n      6\n1!\n2!\n4!\n6!\n7\n8!\n9!'],
  ["seq 5 | sed '2n;d'; seq 6 | sed 'n;n;s/./x/'; seq 4 | sed -e 1d -e '3s/3/three/'; seq 10 12 | sed -n '//p;/1$/p'; e", '2\n1\n2\nx\n4\n5\nx\n2\nthree\n4\nsed: bad script: no expression before an empty one\nstatus bad script'],
  ["echo /a/b/c | sed 's|/|:|g;s/:/\\//2'; echo a.b | sed 's/\\./[.]/;s/[/.]/-/2'; echo aXbxc | sed 's/x/_/2i;s//+/i'", ':a/b:c\na[.]b\na+b_c'],
  ["sed 's/a' t; e; sed k t; e; sed '{p' t; e; sed 'p}' t; e; sed 's/(/x/' t; e; sed 'b x' t; e", ['an ending missing', 'no such command', 'a { without its }', 'a } without its {', 'no )', 'no such label'].map(w => 'sed: bad script: ' + w + '\nstatus bad script').join('\n')],
  ['sed; e; sed p nothere; e; sed -n 1p t nothere; e; sed 1q - <t', 'usage: sed [-in] [-e script] [-f file] [script] [file ...]\nstatus usage\nsed: nothere: not found\nstatus 1\none apple\nsed: nothere: not found\nstatus 1\none apple'],
];

// ---- diff: files changed at random, and random ones
function changedFiles() {
  const r = dice(7), words = n => Array.from({ length: n }, (_, i) => i % 7 === 3 ? '' : 'line ' + r(4000) + (r(3) ? '' : ' and more'));
  const change = (ls, times) => {
    ls = ls.slice();
    for (let i = 0; i < times; i++) {
      const at = r(ls.length + 1), n = 1 + r(4), what = r(4), made = t => Array.from({ length: n }, (_, j) => t + ' ' + i + ' ' + j);
      if (what === 0) ls.splice(at, n); else if (what === 1) ls.splice(at, 0, ...made('new')); else if (what === 2) ls.splice(at, n, ...made('changed')); else ls.splice(at, 0, ls[r(ls.length)] || 'x');
    }
    return ls;
  };
  const text = (ls, end = '\n') => ls.join('\n') + (ls.length ? end : ''), out = {};
  const a1 = words(260), a2 = Array.from({ length: 160 }, () => 'l' + r(9)), pairs = [];
  const pair = (a, b) => { const n = String(pairs.length); out['a' + n] = a; out['b' + n] = b; pairs.push([a, b]); };
  pair(text(a1), text(change(a1, 14)));                       // (As they mostly are)
  pair(text(a2), text(Array.from({ length: 150 }, () => 'l' + r(9))));   // (Little the same, much twice)
  pair(text(a1.slice(0, 40), ''), text(change(a1.slice(0, 40), 3)));     // (No new line at one's end)
  pair(text(a1.slice(0, 40)), text(change(a1.slice(0, 39), 2), ''));
  pair('', text(a1.slice(0, 3)));
  pair(text(a1.slice(0, 5)), '');
  pair(text(a1.slice(0, 9)) + 'x', text(a1.slice(0, 9)) + 'x\n');
  pair('a'.repeat(1500) + '\nb\n' + 'c'.repeat(511) + '\n', 'a'.repeat(1499) + 'z\nb\n' + 'c'.repeat(511) + '\n');   // (Lines across the buffers)
  for (let i = 0; i < 12; i++) { const n = () => Array.from({ length: r(9) }, () => 'xyz'[r(3)]); pair(text(n(), r(3) ? '\n' : ''), text(n(), r(3) ? '\n' : '')); }
  return { files: out, pairs };
}
// diff's output for a and b looked at: it changes a into b, and says so few lines (the fewest, or up to `over` more)
function diffFaults(said, a, b, over) {
  const f = [], lines = t => { const l = t.split('\n'), nl = l[l.length - 1] === ''; if (nl) l.pop(); return l.map((x, i) => x + (nl || i < l.length - 1 ? '\n' : '')); };
  const A = lines(a), B = lines(b), ls = said.split('\n'), out = [];
  if (ls.pop() !== '') f.push('its last line has no end');
  let ai = 0, n = 0, i = 0;
  const take = mark => {                                      // A line of its own, with the file's end as it was
    if (ls[i] === undefined || ls[i][0] !== mark || ls[i][1] !== ' ') { f.push('line ' + (i + 1) + ': not a ' + mark + ' line'); i++; return ''; }
    const s = ls[i++].slice(2);
    if (ls[i] === '\\ No newline at end of file') { i++; return s; }
    return s + '\n';
  };
  while (i < ls.length && f.length < 3) {
    const m = /^(\d+)(?:,(\d+))?([acd])(\d+)(?:,(\d+))?$/.exec(ls[i++]);
    if (!m) { f.push('line ' + i + ': not a change: ' + ls[i - 1]); break; }
    const x1 = +m[1], x2 = +(m[2] || x1), y1 = +m[4], y2 = +(m[5] || y1), k = m[3];
    while (ai < (k === 'a' ? x1 : x1 - 1)) out.push(A[ai++]);
    if (k !== 'a') for (let l = x1; l <= x2; l++, n++) if (take('<') !== A[ai++]) f.push('line ' + l + ' of the first isn\'t what it says');
    if (k === 'c' && ls[i++] !== '---') f.push('no --- in ' + m[0]);
    if (k !== 'd') { if (out.length !== y1 - 1) f.push(m[0] + ': not where it goes in the second'); for (let l = y1; l <= y2; l++, n++) out.push(take('>')); }
    else if (out.length !== y1) f.push(m[0] + ': not where it was in the second');
  }
  while (ai < A.length) out.push(A[ai++]);
  if (out.join('') !== b) f.push('it doesn\'t make the second of the first');
  let L = new Uint16Array(B.length + 1);                      // (The longest row of lines in both)
  for (const l of A) { let d = 0; for (let j = 1; j <= B.length; j++) { const o = L[j]; L[j] = l === B[j - 1] ? d + 1 : Math.max(L[j], L[j - 1]); d = o; } }
  const least = A.length + B.length - 2 * L[B.length];
  if (n > least + over) f.push(n + ' lines said: ' + least + ' would do');
  return f;
}
const DIFFS = changedFiles();

// ---- tar and fat: a tree of files
const LONG = 'dir/sub/a-long-directory-name-number-1/a-long-directory-name-number-2/a-long-directory-name';
function tree() {
  const r = dice(5), bytes = n => Buffer.from(Array.from({ length: n }, () => r(256)));
  return [['dir', null], ['dir/a.txt', Buffer.from('hello\n')], ['dir/none', Buffer.alloc(0)], ['dir/sub', null], ['dir/sub/k1', bytes(1024)], ['dir/sub/deep', null],
    ['dir/sub/deep/five', bytes(5000)], [LONG.split('/').slice(0, 3).join('/'), null], [LONG.split('/').slice(0, 4).join('/'), null], [LONG, null], [LONG + '/file-with-long-name.txt', Buffer.from('long\n')], ['empty', null]];
}
const listed = list => list.map(([n, b]) => n + (b ? '' : '/')).join('\n');
// What's in a folder that isn't the tree list says, or the other way about
function treeFaults(dir, list) {
  const f = [], has = new Set(), walk = (d, p) => { for (const n of fs.readdirSync(d)) { has.add(p + n); if (fs.statSync(path.join(d, n)).isDirectory()) walk(path.join(d, n), p + n + '/'); } };
  if (!fs.existsSync(dir)) return ['no ' + dir];
  walk(dir, '');
  for (const [n, b] of list) {
    if (!has.delete(n)) f.push(n + ': not there');
    else if (b ? !fs.readFileSync(path.join(dir, n)).equals(b) : !fs.statSync(path.join(dir, n)).isDirectory()) f.push(n + ': not as it was');
  }
  return [...f, ...[...has].map(n => n + ': there too')];
}
const TAR_LINES = [
  ['cd /ram; fn e {echo status $status}; mkdir u g p x n; cd u; tar xf /pc/u.tar; e; cd ../g; tar xf /pc/g.tar; e', 'status\nstatus'],
  ['cd ../p; tar xvf /pc/p.tar; e; cd ../x; cat /pc/x.tar | tar -x; e; cd ..', listed(tree()) + '\nstatus\nstatus'],
  ['diff -r u g; diff -r u p; diff -r u x; e; cp -r u /pc/out; e', 'status\nstatus'],
  ['tar tvf /pc/u.tar dir/sub/k1 dir/none empty; tar tf /pc/u.tar', '        0 2026-12-25 13:45 dir/none\n     1024 2026-12-25 13:45 dir/sub/k1\n        0 2026-12-25 13:45 empty/\n' + listed(tree())],
  ['cd u; tar cvf /pc/mine.tar dir ./empty /ram/g/dir/a.txt; e; tar c ../u/dir/a.txt | tar t; cd ..', listed(tree().slice(0, -1)) + '\n./empty/\n/ram/g/dir/a.txt\nstatus\nu/dir/a.txt', true],
  ['cd n; tar tf /pc/cut.tar | tail -2; tar xf /pc/cut.tar dir/none; e; tar xf /pc/t; e; tar tf nope; e', 'tar: /pc/cut.tar: ends too soon\ndir/sub/deep/\ndir/sub/deep/five\ntar: /pc/cut.tar: ends too soon\nstatus 1\ntar: /pc/t: not a tar file\nstatus 1\ntar: nope: not found\nstatus 1'],
  ['tar xf /pc/odd.tar; e; walk; tar tf /pc/u.tar nothere; e', 'tar: link: not a file or a directory\ntar: dir/../../up: not in the current directory\nstatus 1\ndir\ndir/none\nroot\ntar: nothere: not found\nstatus 1'],
  ['tar; e; tar xc; e; tar c; e; cd ..; mkdir s; echo one >s/one; cd s; tar cf in.tar .; e; tar tf in.tar', ('usage: tar c|x|t[v][f file] [name ...]\nstatus usage\n').repeat(3) + 'status\none'],
];

const PHOTOS = Array.from({ length: 40 }, (_, i) => ['Photos/shot number ' + i + '.txt', Buffer.from('shot ' + i + '\n')]);
function fatFiles() {
  const r = dice(3), bytes = n => Buffer.from(Array.from({ length: n }, () => r(256)));
  return [['README.TXT', Buffer.from('Hello from a PC\r\n')], ['My Letter to Hydra.txt', Buffer.from('Dear Hydra,\n')], ['notes.txt', bytes(511)], ['Photos', null], ['Photos/Holiday 2026', null],
    ['Photos/Holiday 2026/beach.bmp', bytes(9000)], ['Photos/a very long name that no Hydra file could have.dat', bytes(2048)], ['empty', Buffer.alloc(0)], ['big.bin', bytes(20001)], ...PHOTOS];
}
const FAT_LIST = '       17 2026-12-25 13:45 README.TXT\n       12 2026-12-25 13:45 My Letter to Hydra.txt\n      511 2026-12-25 13:45 notes.txt\n        0 2026-12-25 13:45 Photos/\n        0 2026-12-25 13:45 empty\n    20001 2026-12-25 13:45 big.bin';
const TOO_LONG = 'fat: a very long name that no Hydra file could have.dat: copied as AVERYL~1.DAT (the name\'s too long)';
const FAT_USAGE = 'usage: fat [-l] disk [path ...]\n       fat -c disk path ... to\n       fat -w[v] disk path ... [:folder]\n       fat -m disk folder ...\n       fat -d[r] disk path ...';
const FAT_LINES = [
  ['cd /ram; fn e {echo status $status}; fat -l 1; e; fat -l 2; fat -l /pc/f12.img', FAT_LIST + '\nstatus\n' + FAT_LIST + '\n' + FAT_LIST],
  ['for(d in 1 2 /pc/f12.img) {fat $d photos | wc; fat $d PHOTOS/HOLIDA~1/BEACH.BMP | wc -c}', ('     42     132     815\n   9000\n').repeat(3).trimEnd()],
  ["fat 1 readme.txt 'my letter to hydra.txt' mylett~1.txt nothere readme.txt/y /photos/'holiday 2026'; e", 'Hello from a PC\nDear Hydra,\nDear Hydra,\nfat: nothere: not found\nfat: readme.txt/y: not a directory\nbeach.bmp\nstatus 1'],
  ['mkdir a b; fat -c 1 / a; e; fat -c 2 / b; e; diff -r a b; e; walk a | wc -l', TOO_LONG + '\nstatus\n' + TOO_LONG + '\nstatus\nstatus\n     49'],
  ["mkdir c; fat -c /pc/f12.img photos/'holiday 2026' notes.txt BIG.BIN c; e; cmp c/big.bin a/big.bin; e", 'status\nstatus'],
  ['fat -c 2 notes.txt c/n2; cmp c/n2 c/notes.txt; e; walk c', 'status\nc/Holiday 2026\nc/Holiday 2026/beach.bmp\nc/notes.txt\nc/big.bin\nc/n2'],
  ['cp a/big.bin a/notes.txt a/README.TXT /pc; rm -r a b', null],
  ['fat 0; e; fat 3; e; fat; e; fat -c 1 big.bin; e; fat -c 1 notes.txt big.bin c/n2; e',
    'fat: /dev/sd/0/data: not a FAT disk\nstatus not a FAT disk\nfat: /dev/sd/3/data: no such device\nstatus 1\n' + (FAT_USAGE + '\nstatus usage\n').repeat(2) + 'fat: c/n2: not a directory\nstatus 1'],
  ['fat /pc/exfat.img; e; fat /pc/bad.img big.bin >/dev/null; e', 'fat: /pc/exfat.img: exFAT: format it as FAT32\nstatus exFAT: format it as FAT32\nfat: big.bin: damaged\nstatus 1'],
];
const fatImage = o => require('../fatimg.js').make(Object.assign({ files: fatFiles() }, o));

module.exports = {
  PLAIN,
  tests: [
    {
      name: 'names', what: 'what a script goes through names with, at rc: walk, seq, basename, test, xargs (its lines as many at a time as fit, {}, -n; 150 files made and removed), and their statuses; and a pipe whose reader has gone, which no tool complains of',
      init: 't_rc', cycles: 400e6,
      get machine() { return { input: input(NAME_LINES) }; },
      get expect() { return printed(NAME_LINES); },
    },
    {
      name: 'man', what: 'man: every entry of the Technical Reference\'s commands, as the build packed them (tools/mantext.js), word for word; its list and -k; a name it hasn\'t; at the console, a window\'s width and a screen at a time',
      init: 't_rc', cycles: 900e6,
      pc: { files: { 'm/': '' } },
      machine: { input: [FAST_LINE, 'cd /ram; man >list; man -k disk; man -k xyzzy; echo $status; man nope; echo $status; man -k; echo $status',
        "for(i in `{sed -n 's/^([a-z][^ ]*) .*/\\1/p' list}) man $i >/pc/m/$i; man . >/pc/m/dot", 'cp list /pc/list; echo $status'].map(l => '\u0101' + l + '\r').join('') + '\u0101man textsurf\r\u0100q\r' + '\u0101echo done\r' },
      expect: ['\nman: nope: no entry\n1\nusage: man [name ...] | man -k word\nusage\n%', '\nno matches\n', '% man textsurf\ntextsurf - ', '--more--', '% echo done\ndone\n%'],
      check(m) {
        const { entries } = require('../../tools/mantext.js'), f = [], words = s => s.replace(/\s+/g, ' ').trim(), list = fs.readFileSync(path.join(m.pc.dir, 'list'), 'latin1');
        const all = entries();
        for (const e of all) {
          const file = path.join(m.pc.dir, 'm', e.name === '.' ? 'dot' : e.name), said = fs.existsSync(file) ? fs.readFileSync(file, 'latin1') : '';
          if (words(said) !== words(e.text)) f.push(e.name + ': its entry isn\'t what the book has' + (said ? '' : ' (nothing)'));
          if (said.split('\n').some(l => l.length > 79)) f.push(e.name + ': a line of more than 79 characters');
          if (!words(list).includes(words(e.name + ' ' + e.summary))) f.push(e.name + ': not in the list');
        }
        this.notes = [all.length + ' entries'];
        return f.slice(0, 5);
      },
    },
    {
      name: 'compress', what: 'compress: text, code, noise and zeros packed on the Hydra and unpacked on the PC (base/tools/pack.js, compress.js\'s), and the other way; through a pipe and back; nothing; what comes after a stream, two streams in one file; not a stream, damaged, cut short; its reader gone; ended as it works, its stream with its end',
      init: 't_rc', cycles: 900e6,
      pc: {
        files: () => {
          const files = Object.fromEntries(Object.entries(PLAIN).flatMap(([n, b]) => [[n, b()], [n + '.pc', pack(b())]])), bad = Buffer.from(files['text.pc']);
          bad[5000] ^= 4;
          return Object.assign(files, { bad, cut: files['text.pc'].subarray(0, 5000) });
        },
      },
      get machine() { return { input: input(COMPRESS_LINES) }; },
      get expect() { return printed(COMPRESS_LINES); },
      check(m) {
        const f = [], at = n => fs.readFileSync(path.join(m.pc.dir, n));
        this.notes = [];
        for (const [n, b] of Object.entries(PLAIN)) {
          if (!at(n + '.out').equals(b())) f.push(n + '.pc: the Hydra unpacks it wrong');
          try { if (!unpack(at(n + '.hz')).equals(b())) f.push(n + ".hz: the PC unpacks it wrong"); } catch (e) { f.push(n + '.hz: ' + e.message); }
          this.notes.push(n + ' ' + b().length + ' to ' + at(n + '.hz').length + ' (the PC: ' + at(n + '.pc').length + ')');
        }
        return f;
      },
    },
    {
      name: 'regexp', what: 'the regular expressions (lib/regexp), ' + EXPRESSIONS + ' made up, on 90 lines made up: grep\'s lines and their count (-n, -c, -i, a ^ and a $ too), and sed\'s s/e/<&>/g, the first and longest match each time, as JavaScript\'s have them',
      init: 't_rc', cycles: 1500e6,
      pc: {
        files: () => {
          const { lines, list } = expressions();
          return { lines: lines.join('\n') + '\n', run: ['cp /pc/lines /ram/l; cd /ram', ...list.flatMap((x, i) => ["grep -n" + (x.fold ? 'i' : '') + " -e '" + x.grep + "' l >>g; echo '#" + i + "' >>g",
            "sed 's/" + x.e + '/<&>/g' + (x.fold ? 'i' : '') + "' l >>s; echo '#" + i + "' >>s"]), 'cp g s /pc', ''].join('\n') };
        },
      },
      machine: { input: input([['. /pc/run; echo ran']]) },
      expect: ['% . /pc/run; echo ran\nran\n%'],
      check(m) {
        const { lines, list } = expressions(), f = [], parts = n => fs.readFileSync(path.join(m.pc.dir, n), 'latin1').split(/^#\d+\n/m), g = parts('g'), s = parts('s');
        list.forEach((x, i) => {
          const re = new RegExp(x.grep, x.fold ? 'i' : ''), want = lines.map((l, n) => re.test(l) ? (n + 1) + ':' + l + '\n' : '').join('');
          if (g[i] !== want) f.push('grep ' + (x.fold ? '-i ' : '') + x.grep + ': ' + g[i].split('\n').length + ' lines, not ' + want.split('\n').length);
          const made = lines.map(l => marked(x.e, x.fold, l) + '\n').join('');
          if (s[i] !== made) { const a = s[i].split('\n'), b = made.split('\n'), n = b.findIndex((l, k) => l !== a[k]); f.push('sed ' + (x.fold ? 'i ' : '') + x.e + ' of "' + lines[n] + '": ' + a[n] + ', not ' + b[n]); }
        });
        return f.slice(0, 6);
      },
    },
    {
      name: 'sed', what: 'sed at rc: its addresses, each of its commands, s\'s flags and groups, a script in a file, what\'s wrong with a script said',
      init: 't_rc', cycles: 400e6,
      pc: { files: { t: T, sc: 's/a/A/g\n# a remark\n/two/{\n  s/two/2/;p\n}\n$a\\\nthe end\n' } },
      get machine() { return { input: input(SED_LINES) }; },
      get expect() { return printed(SED_LINES); },
    },
    {
      name: 'diff', what: 'diff on ' + DIFFS.pairs.length + ' pairs of files (changed here and there, little the same, empty, without a last new line, with long lines): its output changes the first into the second, in the fewest lines or nearly; -b, -q, -r, a directory, files that aren\'t text, its statuses',
      init: 't_rc', cycles: 900e6,
      pc: { files: () => Object.assign({ 'o/': '' }, DIFFS.files) },
      get lines() {
        return [['cd /ram; fn e {echo status $status}; for(i in `{seq 0 ' + (DIFFS.pairs.length - 1) + '}) diff /pc/a$i /pc/b$i >/pc/o/$i; e', 'status differ'],
          ['mkdir x y x/s y/s; echo same >x/t; cp x/t y; echo j >x/s/k; echo k >y/s/k; echo q >y/z; echo p >x/o', null],
          ['diff -r x y; e; diff -rq x y; diff x/t y; e; diff x y; e; diff x/t nope; e; diff x; e', 'diff x/s/k y/s/k\n1c1\n< j\n---\n> k\nOnly in x: o\nOnly in y: z\nstatus differ\nx/s/k y/s/k differ\nOnly in x: o\nOnly in y: z\nstatus\n' +
            'diff: x: is a directory\nstatus 1\ndiff: nope: not found\nstatus 1\nusage: diff [-bqr] file1 file2\nstatus usage'],
          ['diff /rom/bin/seq /rom/bin/man; e; diff /rom/bin/seq /rom/bin/seq; e', '/rom/bin/seq /rom/bin/man differ\nstatus differ\nstatus'],
          ["echo 'a  b ' >p; echo ' c' >>p; echo 'a b' >q; echo 'c' >>q; diff p q; diff -b p q; e", '1,2c1,2\n< a  b \n<  c\n---\n> a b\n> c\n2c2\n<  c\n---\n> c\nstatus differ']];
      },
      get machine() { return { input: input(this.lines) }; },
      get expect() { return printed(this.lines); },
      check(m) {
        return DIFFS.pairs.flatMap(([a, b], i) => diffFaults(fs.readFileSync(path.join(m.pc.dir, 'o', String(i)), 'latin1'), a, b, 6).map(x => 'pair ' + i + ': ' + x)).slice(0, 6);
      },
    },
    {
      name: 'tar', what: 'tar: tar files as a PC makes them (ustar, GNU\'s, pax; names of more than 100 characters; one with a XMODEM\'s end, from a pipe) taken out and listed; one made, read on the PC; one cut short, one that isn\'t one, a link, a name with a .. in it; itself not put in itself',
      init: 't_rc', cycles: 900e6,
      pc: {
        files: () => {
          const tar = require('../tarfile.js'), t = tree(), u = tar.make(t);
          return { 'u.tar': u, 'g.tar': tar.make(t, { long: 'gnu' }), 'p.tar': tar.make(t, { long: 'pax' }), 'x.tar': Buffer.concat([u, Buffer.alloc(100, 0x1A)]), 'cut.tar': u.subarray(0, 8192), t: 'not one\n',
            'odd.tar': tar.make([['link', { link: 'dir/a.txt' }], ['dir/../../up', Buffer.from('no')], ['/root', Buffer.from('yes')]]) };
        },
      },
      get machine() { return { input: input(TAR_LINES) }; },
      get expect() { return printed(TAR_LINES); },
      check(m) {
        const tar = require('../tarfile.js'), f = treeFaults(path.join(m.pc.dir, 'out'), tree());
        try {
          const got = tar.read(fs.readFileSync(path.join(m.pc.dir, 'mine.tar'))), want = [...tree(), ['ram/g/dir/a.txt', Buffer.from('hello\n')]];
          if (got.length !== want.length) f.push('mine.tar has ' + got.length + ' files, not ' + want.length);
          for (const [n, b] of want) { const g = got.find(x => x.name === n + (b ? '' : '/')); if (!g || !g.bytes.equals(b || Buffer.alloc(0))) f.push('mine.tar: ' + n + (g ? ': not as it was' : ': not there')); }
          if (got.some(g => g.time < Date.UTC(2000, 0, 1) / 1000)) f.push('mine.tar: a time before 2000');
        } catch (e) { f.push('mine.tar: ' + e.message); }
        return f.slice(0, 6);
      },
    },
    {
      name: 'fat', what: 'fat: PCs\' cards (../fatimg.js): FAT16 and FAT32 in SD devices 1 and 2, their files\' clusters scattered, in a partition, and FAT12, an image in a file: listed, read, copied (long names, short ones, folders; the two copies the same, and as they were made); a HydraFS card, exFAT, a chain that\'s damaged',
      init: 't_rc', cycles: 900e6,
      pc: {
        files: () => {
          const f12 = fatImage({ bits: 12 }), bad = Buffer.from(f12), ex = Buffer.alloc(8192);
          for (let i = 512 + 40; i < 512 * 4; i++) bad[i] = 0;  // (Its FAT's end: zeros)
          ex.set([0xEB, 0x76, 0x90]); ex.write('EXFAT   ', 3); ex.writeUInt16LE(0xAA55, 510);
          return { 'f12.img': f12, 'bad.img': bad, 'exfat.img': ex };
        },
      },
      get machine() {
        fs.mkdirSync(CARD_DIR, { recursive: true });
        const card = (dev, bits) => { const f = path.join(CARD_DIR, 'fat' + bits + '.img'), b = fatImage({ bits, mbr: true, scatter: true }); fs.writeFileSync(f, b); return imageCard(dev, f, b.length / 512); };
        const { SDCARD } = require('../lib/common.js');
        return { input: input(FAT_LINES), sd: [imageCard(0, SDCARD, fs.statSync(SDCARD).size / 512), card(1, 16), card(2, 32)] };
      },
      get expect() { return printed(FAT_LINES); },
      check(m) {
        const f = [], want = new Map(fatFiles());
        for (const n of ['big.bin', 'notes.txt', 'README.TXT']) if (!fs.readFileSync(path.join(m.pc.dir, n)).equals(want.get(n))) f.push(n + ': its copy isn\'t the card\'s');
        return f;
      },
    },
  ],
};
