// ****************************************************************************
// limits.js - the tests of the utilities' limits: folders of many files and big texts, a command's history, and the small
// commands help, reboot and date.  (tests.js, the index: the suites in their order; ../lib: the helpers they share)
'use strict';
const fs = require('fs');
const path = require('path');
const { CARD_DIR, imageCard, shellCard } = require('../lib/common.js');
const hydrafs = require('../../../base/tools/hydrafs.js');

const input = lines => lines.map(l => {
  if (l[0].length > 127) throw new Error('a line longer than the console takes: ' + l[0]);
  return '\u0101' + l[0] + '\r';
}).join('');
const printed = lines => lines.map(l => '% ' + l[0] + '\n' + (l[1] ? l[1] + '\n' : '') + '%');

// A card: big, 400 files and a folder of 200 in it; sizes, folders of just as many files as a program reads at a time, one
// fewer and one more; and files to sort, each with what sort should make of it (NAME.WAY, WAY its flags)
const NUMS = Array.from({ length: 5000 }, (_, i) => 'line ' + (i * 1237) % 5000);
const MIXED = Array.from({ length: 1500 }, (_, i) => [' ', '', '-', '\t'][i % 4] + (i * 37) % 200 + ['', ' a', ' A', ' b'][i % 3]);
const LONG = Array.from({ length: 1000 }, (_, i) => String((i * 387) % 1000).padStart(4, '0').repeat(50));
const bytes = (a, b) => (a < b ? -1 : a > b ? 1 : 0), number = l => parseInt(l, 10) || 0;
const byNumber = (a, b) => number(a) - number(b) || bytes(a, b), folded = (a, b) => bytes(a.toLowerCase(), b.toLowerCase());
const once = (list, by) => list.filter((l, i) => !i || by(list[i - 1], l));
const SORTS = {
  nums: { '': l => l.sort(bytes), r: l => l.sort((a, b) => bytes(b, a)) },
  mixed: { n: l => l.sort(byNumber), nru: l => once(l.sort((a, b) => byNumber(b, a)), byNumber), f: l => l.sort(folded), fu: l => once(l.sort(folded), folded) },
  long: { '': l => l.sort(bytes) },
};
const LISTS = { nums: NUMS, mixed: MIXED, long: LONG }, text = l => Buffer.from(l.map(x => x + '\n').join(''));
const SIZES = [31, 32, 33, 64, 65];
function cards(name, sorts) {
  const f = path.join(CARD_DIR, name + '0.img');
  fs.mkdirSync(CARD_DIR, { recursive: true });
  hydrafs.setNow(0x1000);
  hydrafs.mkfs(f, 8, 'BIG', undefined, true);
  const v = new hydrafs.Volume(f), n3 = i => String(i).padStart(3, '0');
  if (sorts) {
    for (const [n, l] of Object.entries(LISTS)) {
      v.put(n, text(l));
      for (const [w, sorted] of Object.entries(SORTS[n])) v.put(n + '.' + w, text(sorted(l.slice())));
    }
  } else {
    v.mkdir('big'); v.mkdir('sizes');
    for (let i = 0; i < 400; i++) v.put('big/f' + n3((i * 7) % 400), Buffer.from('x'.repeat(i % 50)));
    v.mkdir('big/sub');
    for (let i = 0; i < 200; i++) v.put('big/sub/g' + n3(i), Buffer.from('y'));
    for (const n of SIZES) { v.mkdir('sizes/' + n); for (let i = 0; i < n; i++) v.put('sizes/' + n + '/' + n3(i), Buffer.from('z')); }
  }
  v.close();
  return [imageCard(0, f, 16384)];
}
// The card's folder at p, every name in it with its bytes (a folder's: null), as the PC reads it
function tree(v, p, at = '') {
  const out = {};
  for (const e of v.entries(v.walk(p)).filter(e => !e.free)) {
    const n = at + e.name, q = p + '/' + e.name;
    if (e.isDir) Object.assign(out, { [n]: null }, tree(v, q, n + '/')); else out[n] = v.read(v.walk(q)).toString('latin1');
  }
  return out;
}

const BIG = [
  ['cd /sd/0; ls -U big >/ram/n; echo $status; wc -l /ram/n; sort -u /ram/n | wc -l', '\n    401 /ram/n\n    401'],
  ['ls -lU big | wc -l; ls -dU big; ls -U big/sub nosuch >/ram/n; echo $status; wc -l /ram/n', '    401\nbig/\nls: nosuch: not found\n1\n    200 /ram/n'],
  ['walk big >/ram/n; echo $status; wc -l /ram/n; sort -u /ram/n | wc -l', '\n    601 /ram/n\n    601'],
  ['for(n in ' + SIZES.join(' ') + ') walk sizes/$n | wc -l', SIZES.map(n => String(n).padStart(7)).join('\n')],
  ['cp -r big copy && echo ok', 'ok'],
  ['tar -cf t.tar copy; echo $status; tar -tf t.tar | sort -u | wc -l', '\n    602'],
  ['rm -r copy && ls -U; mkdir x; cd x; tar -xf ../t.tar && echo ok; cd ..', 'big/\nsizes/\nt.tar\nok'],
  // (/bin a union: its parts one after another, each name once in its own)
  ['ls -U /bin | wc -l >/ram/a; walk /bin | wc -l >/ram/b; cmp /ram/a /ram/b && echo same', 'same'],
];
const GONE = [
  ['cd /sd/0; cp -r big copy; compress big; echo $status; walk big | wc -l; ls -lU big | grep -c z', '\n    601\n401'],
  ['compress -d big; echo $status; ls -lU big big/sub | grep -c z', '\n0'],
  ['rm -r sizes && ls -U', 'big/\ncopy/'],
];
const SORTING = [
  ['cd /sd/0', ''],
  ...Object.entries(SORTS).flatMap(([n, ways]) => Object.keys(ways).map(w => ['sort ' + (w ? '-' + w + ' ' : '') + n + ' >/ram/s; echo $status; cmp /ram/s ' + n + '.' + w + ' && echo same', '\nsame'])),
  ['seq 5300 | sort -n | tail -1', '5300'],
  ['seq 20000 | sort; echo $status', 'sort: too big: out of memory\ntoo big'],
  ['sort nosuch /dev/null; echo $status; echo -n b >/ram/b; echo a | sort /ram/b | wc -l', 'sort: nosuch: not found\n1\n      1'],
];

const SMALL = [
  ['date 2026-12-28 10:07; date | sed \'s/..$/SS/\'', '2026-12-28 10:07:SS'],
  ['date 23:59:30; date | sed \'s/.$/S/\'; date 2028-02-29; date | sed \'s/ .*//\'', '2026-12-28 23:59:3S\n2028-02-29'],
  ['date 2027-02-29 >[2=1] | sed \'s/:..: /:SS: /\'; echo 1; date 24:00; echo $status', 'date: 2027-02-29 23:59:SS: invalid argument\n1\ndate: 2028-02-29 24:00:00: invalid argument\n1'],
  ['date 10; echo $status; date 1-2-3; echo $status; date 2026-12-28 x; echo $status', Array(3).fill('usage: date [-n | [YYYY-MM-DD] [hh:mm[:ss]] | trim [N]]\nusage').join('\n')],
  ['date \'2026-12-28 10:07\'; date | sed \'s/..$/SS/\'; date -n 10:00; echo $status', '2026-12-28 10:07:SS\nusage: date [-n | [YYYY-MM-DD] [hh:mm[:ss]] | trim [N]]\nusage'],
  ['echo hi >/note; mkdir /x; touch /y; rm /dev/null; echo hi >/dev/x', 'rc: /note: read-only\nmkdir: /x: read-only\ntouch: /y: read-only\nrm: /dev/null: read-only\nrc: /dev/x: read-only'],
  ['help me; echo $status; help | sed 1q; help | wc -l; reboot now; echo $status', 'usage: help  (about one command: man NAME)\nusage\nType a command, then Enter.  Some to start with:\n     17\nusage: reboot\nusage'],
];

// The history: lines typed, then the arrows: n lines back
const up = n => '\u0101' + '\x1b[A'.repeat(n) + '\r';
const TYPED = Array.from({ length: 24 }, (_, i) => 'echo line ' + (i + 10));

module.exports = {
  tests: [
    {
      name: 'bigfolders', what: 'folders of 400 and 200 files, and of as many as are read at a time, one more and one fewer: ls, walk, cp -r, tar, rm -r, each name once; /bin, a union',
      init: 't_rc', cycles: 9000e6,
      get machine() { this.card = cards('bigfolders'); return { sd: this.card, input: input(BIG) }; },
      expect: printed(BIG),
      check() {
        this.card[0].save();
        const v = new hydrafs.Volume(this.card[0].file), big = JSON.stringify(Object.entries(tree(v, 'big')).sort());
        return ['x/copy'].filter(n => JSON.stringify(Object.entries(tree(v, n)).sort()) !== big).map(n => n + ' isn\'t big');
      },
    },
    {
      name: 'bigfolders2', what: 'folders of 400 and 200 files changed as they\'re read: compress, and back, every file as it was',
      init: 't_rc', cycles: 9000e6,
      get machine() { this.card = cards('bigfolders2'); return { sd: this.card, input: input(GONE) }; },
      expect: printed(GONE),
      check() {
        this.card[0].save();
        const v = new hydrafs.Volume(this.card[0].file), t = tree(v, 'big');
        const same = JSON.stringify(Object.entries(t).sort()) === JSON.stringify(Object.entries(tree(v, 'copy')).sort());
        return Object.keys(t).length === 601 && same ? [] : ['big has ' + Object.keys(t).length + ' names' + (same ? '' : ', and isn\'t as it was')];
      },
    },
    {
      name: 'bigsort', what: 'sort of 5,000 lines, of 1,000 of 200 characters (more than its memory), and by -n, -r, -u and -f, each as the PC sorts them; more lines than its table: too big',
      init: 't_rc', cycles: 9000e6,
      get machine() { return { sd: cards('bigsort', true), input: input(SORTING) }; },
      expect: printed(SORTING),
    },
    {
      name: 'smalltools', what: 'date sets the clock: a date, a time or both, and what isn\'t one refused; what can\'t be made in / or /dev is read-only; help and reboot\'s usages',
      init: 't_rc', cycles: 600e6,
      machine: { input: input(SMALL) },
      expect: printed(SMALL),
    },
    {
      name: 'longhistory', what: 'the console\'s history: twenty-four lines and more back, a line the same as the last kept once, the oldest dropped for a long one',
      init: 't_rc', cycles: 600e6,
      machine: { input: input([...TYPED.map(l => [l]), ['echo again'], ['echo again'], ['echo again']]) + up(2) + up(24) + input([['echo ' + 'x'.repeat(120)]]) + up(2) + up(60) },
      expect: ['% echo line 33\nline 33\n%'],
    },
    {
      name: 'homeboot', what: 'reboot: the system started again; $home, where the shell starts and cd goes: the card',
      init: 'init', cycles: 200e6,
      get machine() { return { sd: shellCard('/bin/rc -l', 'home1'), input: input([['pwd; echo $home; cd /rom; cd; pwd'], ['reboot'], ['echo up again; pwd']]) }; },
      expect: ['% pwd; echo $home; cd /rom; cd; pwd\n/sd/0\n/sd/0\n/sd/0\n%', '% reboot\nreboot: the system starts again\n', 'HydraOS 2.0', '% echo up again; pwd\nup again\n/sd/0\n%'],
      start(m) {                                                // (The second boot runs with IRQs off: a boot's, not a driver's)
        const run = m.run;
        m.run = (...a) => { const r = run.apply(m, a); for (let i = m.iOffTop.length - 1; i >= 0; i--) if (m.iOffTop[i][0] > 5e5) m.iOffTop.splice(i, 1); return r; };
      },
    },
    {
      name: 'homeram', what: '$home with no card, where the shell starts and cd goes: /ram, at HyForth\'s prompt',
      init: 'init', cycles: 120e6,
      machine: { input: '\u0101pwd\r\u0101cd /rom\r\u0101cd\r\u0101pwd\r' },
      expect: ['/ram> pwd\n/ram\n/ram> cd /rom\n/rom> cd\n/ram> pwd\n/ram\n'],
    },
  ],
};
