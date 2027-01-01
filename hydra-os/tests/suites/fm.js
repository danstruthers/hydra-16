// The tests of fm (programs/fm, docs/design/plans/FM.md): its keys typed at a terminal and at the Vera X's screen; what it
// drew, looked at on the emulator's own terminal, and its files looked at on the PC afterwards
'use strict';
const fs = require('fs'), path = require('path');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { VT } = require('../../../base/sim/lib/vt.js');
const { CARD_DIR, imageCard, shellCard } = require('../lib/common.js');
const { make } = require('../fatimg.js'), { read } = require('../fatcheck.js');

const L = l => '\u0101' + l + '\r', P = '\u0100';
const K = (keys, n = 2) => keys + P.repeat(n);              // Keys, and 2M cycles n times for what they do
const UP = '\x1b[A', DOWN = '\x1b[B', HOME = '\x1b[H', END = '\x1b[F', PGUP = '\x1b[5~', PGDN = '\x1b[6~', TAB = '\t', BS = '\x7f', ESC = '\x1b';
const START = 5;                                            // (The program loaded, and its first screen drawn)
const since2000 = (...d) => (Date.UTC(d[0], d[1] - 1, ...d.slice(2)) - Date.UTC(2000, 0, 1)) / 1000;

// The card, /sd/0: rc its shell, fm in its bin, and files ([path, text (null: a folder), date])
function home(name, files, blocks = 16384) {
  const f = shellCard('/bin/rc -l', name)[0].file, v = new hydrafs.Volume(f);
  v.mkdir('bin');
  v.put('bin/fm', fs.readFileSync(path.join(__dirname, '..', '..', 'obj', 'programs', 'fm.hyx')));
  for (const [n, b, t] of files) {
    hydrafs.setNow(t || since2000(2026, 12, 30));
    if (b === null) v.mkdir(n); else v.put(n, Buffer.from(b));
  }
  v.close();
  hydrafs.setNow(0);
  return imageCard(0, f, blocks);
}
// A card's files under dir afterwards: { path: text (null: a folder) }
function kept(card, dir) {
  card.save();
  const v = new hydrafs.Volume(card.file, { readOnly: true }), out = {};
  const walk = (e, at) => { for (const x of v.entries(e).filter(x => !x.free)) { const n = at + x.name; if (x.isDir) { out[n] = null; walk(v.walk(dir + '/' + n), n + '/'); } else out[n] = v.read(v.walk(dir + '/' + n)).toString('latin1'); } };
  walk(v.walk(dir), '');
  v.close();
  return out;
}
const differ = (what, has, want) => {
  const a = JSON.stringify(Object.entries(has).sort()), b = JSON.stringify(Object.entries(want).sort());
  return a === b ? [] : [what + ': ' + a.slice(0, 900) + '\n      not ' + b.slice(0, 900)];
};

// What fm showed: the terminal's screen (its rows, their ends cut) each time it had written its message row, the last thing
// drawn for a key.  Its reversed cells are in ·s (the chosen row, the pane's name)
function screens(out, cols, rows) {
  const vt = new VT({ cols, rows, onlcr: false }), all = [], end = new RegExp('\\x1b\\[' + (rows - 1) + ';1H [^\\x1b]*\\x1b\\[K', 'g');
  let at = 0, m;
  while ((m = end.exec(out)) !== null) {
    vt.write(out.slice(at, end.lastIndex));
    at = end.lastIndex;
    all.push(vt.screen.map(r => r.map(c => String.fromCharCode(c.c)).join('').trimEnd()));
  }
  return all;
}
// The screens that should be seen, in their order: each a text, a pattern, or a list of them that one screen has
function seen(all, want) {
  let at = 0;
  const has = (s, w) => { const t = s.join('\n'); return Array.isArray(w) ? w.every(x => has(s, x)) : w instanceof RegExp ? w.test(t) : t.includes(w); };
  for (const w of want) {
    let k = at;
    while (k < all.length && !has(all[k], w)) k++;
    if (k === all.length) return ['not shown (after screen ' + at + ' of ' + all.length + '): ' + String(w) + '\n' + (all[at] || []).map(r => '      |' + r).join('\n')];
    at = k;
  }
  return [];
}
const show = all => { if (process.env.FM_SHOW) all.forEach((s, i) => console.log('--- ' + i + '\n' + s.join('\n'))); };
const checks = (t, m, cols = 80, rows = 24) => { const all = screens(m.out, cols, rows); show(all); return seen(all, t.shows); };

const WORK = [['work', null], ['work/week1', null], ['work/week1/one.txt', 'one\n'], ['work/week1/deep', null], ['work/week1/deep/two.txt', 'two\n'], ['work/Race.bas', 'PRINT 6*7\n', since2000(2026, 12, 28)],
  ['work/song.zsm', 'x'.repeat(18020), since2000(2026, 12, 1)], ['work/letter.txt', 'Dear Hydra,\n', since2000(2024, 2, 29)], ["work/it's -odd [1].txt", 'odd\n', since2000(2000, 1, 1, 1)], ['work/-r', 'dash\n'],
  ['to', null], ['to/letter.txt', 'the old one\n'], ['to/apple', 'a\n']];

// Each kind of file, for Enter
const KINDS = [['k', null], ['k/a prog', fs.readFileSync(path.join(__dirname, '..', '..', 'obj', 'samples', 'hi.hyx'))], ['k/b.bas', 'PRINT 6*7\n'], ['k/c.sh', '#!/bin/rc\necho a script of mine\n'],
  ['k/d.txt', 'just a text\n'], ['k/e.bin', Buffer.from([0, 1, 2, 3, 0xFE])], ['k/f.fs', '6 9 * . cr\n'], ['k/g.hl', '(print (* 5 11))\n'], ['k/h.mml', '@@@\n'], ['k/i.idml', '# A page of mine\n'], ['k/j.csv', 'a,b\n3,=A2*2\n'],
  ['lib/sheet', null], ...['programs/sheet.hyx', 'bank/sheet.exp', 'bank/sheetscr.bp', 'bank/sheetops.bp', 'bank/sheetio.bp'].map(f => [f.startsWith('prog') ? 'bin/sheet' : 'lib/sheet/' + path.basename(f), fs.readFileSync(path.join(__dirname, '..', '..', 'obj', f))])];
// A card with room for little more than 40K, and one to be pulled out
const small = name => { const c = shellCard('/bin/rc -l', name)[0], v = new hydrafs.Volume(c.file); v.mkdir('in'); v.put('fill', Buffer.alloc(v.freeCount * v.cluster - 45000)); v.close(); return imageCard(1, c.file, 16384); };
const MANY = Array.from({ length: 2000 }, (_, i) => ['many/file ' + (i * 7919 % 2000), 'x'.repeat(i % 5)]);
const PCS = [['README.TXT', Buffer.from('Hello from a PC\r\n')], ['Photos', null]];

module.exports = {
  home, WORK,
  tests: [
    {
      name: 'fmpanes', what: 'fm\'s panes at a terminal: folders first, sizes, dates; the keys that move; into a folder and out; marks and their sum; the orders; finding by name; the other side; going to a place',
      init: 'init', cycles: 1500e6,
      get machine() {
        this.cards = [home('fmpanes', WORK)];
        return { sd: this.cards, input: L('cd /sd/0/work; fm . ../to') + K('', START) + K(DOWN) + K('\r') + K(BS) + K(' ') + K(' ') + K(' ') + K('*') + K('*') + K('*') + K(END) + K(HOME) +
          K('s') + K('s') + K('s') + K('/') + K('so') + K('\r') + K(TAB) + K('g') + K('4', 4) + K('g') + K('../sd/0/to\r', 4) + K('g') + K('/none\r') + 'q' + P + '\r' + L('pwd; echo all done') };
      },
      shows: [
        [/^ \/sd\/0\/work +\| \/sd\/0\/to$/m, /^>  ?\.\. +\|>  ?\.\.$/m, /^  week1\/ +2026-12-30\|  apple +2 2026-12-30$/m, /^  -r +5 2026-12-30\|  letter.txt +12 2026-12-30$/m, /^  it's -odd \[1\]\.t~ +4 2000-01-01\|$/m,
          /^  letter.txt +12 2024-02-29\|$/m, /^  Race.bas +10 2026-12-28\|$/m, /^  song.zsm +18,020 2026-12-01\|$/m, /^ 5 files, 18K +[\d.]+[KM] free \| 2 files, 14 +[\d.]+[KM] free$/m, ' Copy  Move  Rename'],
        /^> week1\//m,
        [/^ \/sd\/0\/work\/week1 +\|/m, /^  deep\/ .*\|/m, /^  one.txt +4 /m, /^ 1 file, 4 /m],
        [/^ \/sd\/0\/work +\|/m, /^> week1\//m],
        [/^ \*week1\//m, /^> -r/m, /^ 1 marked, 0 /m], [/^ \*-r/m, /^ 2 marked, 5 /m], [/^ 3 marked, 9 /m, /^> letter/m],
        [/^ 5 files, 18K/m], [/^ 6 marked, 18K/m], [/^ 5 files, 18K/m], /^> song/m, /^>  ?\.\./m,
        [/week1.*\n.*song.*\n.*Race.*\n.*letter|week1.*\n  -r.*\n  Race.*\n  song.*\n  letter.*\n  it's/m, 'By date, the newest first'],
        [/week1.*\n  song.*\n  letter.*\n  Race.*\n  -r.*\n  it's/m, 'By size, the largest first'], [/week1.*\n  -r.*\n  it's.*\n  letter/m, 'By name'],
        ['Find: so', /^> song/m], '1 /sd/0  2 /sd/1  3 /ram  4 /rom  5 /pc  6 /  or type a path',
        /\| \/rom$/m, [/\| \/sd\/0\/to$/m, /\|  apple/m], '/none: not found'],
      expect: ['/sd/0/work\nall done\n'],
      check(m) { return checks(this, m); },
    },
    {
      name: 'fmfiles', what: 'copied, moved, renamed and removed, folders too, and names of odd characters; one there already replaced, skipped, left; a new folder; Esc at each question; what went wrong said, and its file still marked',
      init: 'init', cycles: 2400e6,
      get machine() {
        this.cards = [home('fmfiles', [...WORK, ['sums', null]])];
        return { sd: this.cards, input: L('cd /sd/0/work; fm . ../to') + K('', START) + K('*') + K('c') + K('s', 9) + K('/') + K('le') + K('\r') + K('c') + K(ESC) + K('c') + K('r', 4) +
          K('r') + K('\x15new name.txt\r', 4) + K('r') + K('\x15Race.bas\r') + K('n') + K('made\r', 4) + K('\r') + K(BS) + K('d') + K('n') + K('d') + K('y', 5) + K('/') + K('w') + K('\r') + K('m') + K('r', 5) +
          K(TAB) + K('/') + K('w') + K('\r') + K('d') + K('y', 6) + K('/') + K('-') + K('\r') + K('m') + K('r', 5) + K('g') + K('4', 5) + K('/') + K('READ') + K('\r') + K('d') + K('y', 5) + 'q' + P + '\r' + L('echo all done') };
      },
      shows: ['1 is there already: Replace, Skip, or Esc', [/^ 5 files/m, '5 done'], /^> letter.txt/m, '1 is there already', '1 is there already', '1 done', 'Its new name: letter.txt', /^> new name.txt/m, 'Race.bas: there\'s one of that name already',
        'The new folder\'s name: made', /^> made\//m, 'Delete made/, with all that\'s in it? (y, n)', '1 done', /^> week1/m, '1 is there already', 'mv: ', [/^>\*week1/m, 'already exists'],
        /\|> week1/m, 'Delete week1/, with all that\'s in it? (y, n)', '1 done', /\|> -r/m, '1 is there already', '1 done', /\| \/rom$/m, 'Delete README? (y, n)', [/\|>\*README/, 'rm: README: read-only']],
      expect: ['all done\n'],
      check(m) {
        const odd = "it's -odd [1].txt", W = Object.fromEntries(WORK.map(x => [x[0], x[1]])), song = W['work/song.zsm'];
        return [...checks(this, m),
          ...differ('work', kept(this.cards[0], 'work'), { week1: null, 'week1/one.txt': 'one\n', 'week1/deep': null, 'week1/deep/two.txt': 'two\n', 'Race.bas': 'PRINT 6*7\n', 'song.zsm': song, 'new name.txt': 'Dear Hydra,\n', [odd]: 'odd\n', '-r': 'dash\n' }),
          ...differ('to', kept(this.cards[0], 'to'), { apple: 'a\n', 'letter.txt': 'Dear Hydra,\n', 'Race.bas': 'PRINT 6*7\n', 'song.zsm': song, [odd]: 'odd\n' })];
      },
    },
    {
      name: 'fmopen', what: 'Enter on each kind of file: a program, a script, BASIC, HyForth and hylang run or edited, text and bytes shown, a song, a page, a spreadsheet; V and E; a command typed; a device\'s file left alone; help',
      init: 'init', cycles: 3000e6,
      get machine() {
        const N = K(DOWN), X = K(' ', 3);
        return { sd: [home('fmopen', KINDS)], input: L('fm /sd/0/k /dev') + K('', START) + N + K('\r', 4) + X + N + K('\r') + K('r', 5) + X + N + K('\r') + K('r', 5) + X + N + K('\r', 5) + X + N + K('\r', 5) + X +
          N + K('\r') + K('r', 7) + X + N + K('\r') + K('r', 9) + X + N + K('\r', 6) + X + N + K('\r', 14) + K('q', 4) + N + K('\r', 12) + K('/q', 3) + K(UP) + K('v', 5) + X + K(HOME) + N + K('e') + K('n') + K('/') + K('d') + K('\r') + K('e', 7) + K('Z') + K('\x13', 4) + K('\x18', 5) +
          K('!') + K('echo in `{pwd}; cat d.txt\r', 6) + X + K('h', 3) + K(' ', 3) + K('\t') + K('/') + K('cons') + K('\r') + K('\r') + 'q' + P + '\r' + L('echo all done') };
      },
      shows: ['> a prog', 'Run it, or Edit it? (r, e)', '> b.bas', 'A script: Run it, or Edit it? (r, e)', '> c.sh', '> d.txt', '> e.bin', 'Run it, or Edit it? (r, e)', '> f.fs', 'Run it, or Edit it? (r, e)', '> g.hl', '> h.mml', '> i.idml', '> j.csv', '> i.idml',
        'That isn\'t text: edit it all the same? (y, n)', '> d.txt', '% echo in', '> d.txt', /\|> cons/, "a device's file"],
      expect: ['42 \n\n-- press a key --', 'a script of mine\n\n-- press a key --', 'just a text\n', '0000000  00 01 02 03 fe', '54 \n\n-- press a key --', '55\n\n-- press a key --', 'play: ', 'A page of mine', 'in /sd/0/k\nZjust a text\n\n-- press a key --', 'Esc stops a copy', 'all done\n'],
      check(m) { return [...checks(this, m), ...(/j\.csv[^]*Type to fill it in[^]*j\.csv/.test(m.out) ? [] : ['the sheet not shown'])]; },
    },
    {
      name: 'fmscreen', what: 'fm at the Vera X\'s screen by its keyboard, in each size: two panes, and one at 40 columns, which asks before it copies; the window\'s size changed under it',
      init: 'init', cycles: 2400e6,
      get machine() {
        const T = (t, n = 2) => '\u0102' + t + '\u0103' + P.repeat(n), see = '\r' + L("cat '#k/text'");
        this.cards = [home('fmscreen', WORK)];
        return { vera: true, smc: true, sd: this.cards, input: P.repeat(12) + '\r' + P + T('fm /sd/0/work /sd/0/to\r', 6) + see + T('!') + T('echo mode 80x30 >/dev/vid/ctl\r', 4) + T(' ', 5) + see + T('!') + T('echo mode 40x30 >/dev/vid/ctl\r', 4) + T(' ', 5) + see +
          T('/ra', 3) + T('\r') + T('c', 3) + see + P.repeat(3) + T('y', 6) + T('\t', 3) + see + T('q') + '\r' + L('echo all done') };
      },
      expect: ['> ..                                   |> ..', '5 files, 18K               8080K free | 2 files, 14                8080K free', ' H: the keys   Q: leave', 'Copy Race.bas to /sd/0/to? (y, n)', ' /sd/0/to', '  Race.bas ', 'all done\n'],
      check() { return differ('to', kept(this.cards[0], 'to'), { apple: 'a\n', 'letter.txt': 'the old one\n', 'Race.bas': 'PRINT 6*7\n' }); },
    },
    {
      name: 'fmmany', what: 'fm with a folder of 2,000 files: read, sorted, gone through, all marked; and an empty one',
      init: 'init', cycles: 1800e6,
      get machine() {
        this.cards = [home('fmmany', [['many', null], ['none', null], ...MANY])];
        return { sd: this.cards, input: L('fm /sd/0/many /sd/0/none') + K('', 30) + K(PGDN) + K(END) + K(PGUP) + K('/') + K('file 777') + K('\r') + K('*', 12) + K('s', 14) + K('\t') + K('\r') + 'q' + P + '\r' + L('echo all done') };
      },
      shows: [[/^> \.\. +\|> \.\.$/m, /^  file 0 .*\|  nothing in it$/m, /^  file 1000 /m, /^ 2000 files, 4K .*\| 0 files, 0 /m], [/^  file 1000 .*\n(.*\n)*.*file 1009/m, '> file '], /^> file 999 .*\|$/m, '> file ', [/^> file 777 /m, 'Find: file 777'], ' 2000 marked, 4K', 'By date, the newest first', /\|> none\//],
      expect: ['all done\n'],
      check(m) { return checks(this, m); },
    },
    {
      name: 'fmcard', what: 'P: files copied to a PC\'s card, to its top and to a folder; no card of a PC\'s in the slot; a folder that isn\'t there',
      init: 'init', cycles: 1600e6,
      get machine() {
        const img = make({ bits: 32, files: PCS, mbr: true }), f = path.join(CARD_DIR, 'fmcard1.img');
        this.home = home('fmcard', WORK);
        fs.writeFileSync(f, img);
        this.pc = imageCard(1, f, img.length / 512);
        return { sd: [this.home, this.pc], input: L('fm /sd/0/work /sd/0/to') + K('', START) + K('/') + K('ra') + K('\r') + K('p') + K('1') + K('\r', 6) + K('/') + K('we') + K('\r') + K('p') + K('1') + K('photos\r', 8) + K('p') + K('0') + K('\r', 4) + K('p') + K('1') + K('none\r', 5) +
          K('p') + K(ESC) + 'q' + P + '\r' + L('echo all done') };
      },
      shows: ['Which card is the PC\'s?', 'Its folder (a file there is replaced): :', ['1 done', /^> Race/m], ['1 done', /^> week1/m], [/^>\*week1/m, 'fat: ', 'not a FAT disk'], [/^>\*week1/m, 'fat: :none: not found']],
      expect: ['all done\n'],
      check(m) {
        this.pc.save();
        const x = read(fs.readFileSync(this.pc.file)), has = Object.fromEntries([...x.files].map(([n, b]) => [n, b && b.toString('latin1')]));
        return [...checks(this, m), ...x.faults, ...differ('the PC\'s card', has, { 'README.TXT': 'Hello from a PC\r\n', Photos: null, 'Race.bas': 'PRINT 6*7\n', 'Photos/week1': null, 'Photos/week1/one.txt': 'one\n', 'Photos/week1/deep': null, 'Photos/week1/deep/two.txt': 'two\n' })];
      },
    },
    {
      name: 'fmvera', what: 'P to the card in the Vera X\'s own socket (v): a file to its top, a folder to one there; a letter that\'s no card\'s',
      init: 'init', cycles: 1600e6,
      get machine() {
        const img = make({ bits: 32, files: PCS, mbr: true }), f = path.join(CARD_DIR, 'fmvera1.img');
        this.home = home('fmvera', WORK);
        fs.writeFileSync(f, img);
        this.pc = imageCard(0, f, img.length / 512);
        return { sd: [this.home], vera: { sd: this.pc }, input: L('fm /sd/0/work /sd/0/to') + K('', START) + K('/') + K('ra') + K('\r') + K('p') + K('w') + K('p') + K('v') + K('\r', 6) + K('/') + K('we') + K('\r') + K('p') + K('V') + K('photos\r', 8) + 'q' + P + '\r' + L('echo all done') };
      },
      shows: ['the Vera X\'s v)', 'Its folder (a file there is replaced): :', ['1 done', /^> Race/m], ['1 done', /^> week1/m]],
      expect: ['all done\n'],
      check(m) {
        this.pc.save();
        const x = read(fs.readFileSync(this.pc.file)), has = Object.fromEntries([...x.files].map(([n, b]) => [n, b && b.toString('latin1')]));
        return [...checks(this, m), ...x.faults, ...differ('the card in v', has, { 'README.TXT': 'Hello from a PC\r\n', Photos: null, 'Race.bas': 'PRINT 6*7\n', 'Photos/week1': null, 'Photos/week1/one.txt': 'one\n', 'Photos/week1/deep': null, 'Photos/week1/deep/two.txt': 'two\n' })];
      },
    },
    {
      name: 'fmfaults', what: 'a card that fills up; a copy stopped by Esc; a card pulled out under fm, and a folder removed under it; the command line\'s own; what isn\'t marked still there',
      init: 'init', cycles: 2400e6,
      get machine() {
        const big = [['big', null], ['big/a', 'a'.repeat(20000)], ['big/b', 'b'.repeat(40000)], ['big/c', 'c'.repeat(9000)]], one = small('fmfaults1'), two = shellCard('/bin/rc -l', 'fmfaults2')[0];
        const gone = Object.assign(imageCard(2, two.file, 16384), { fault: () => this.out ? 'gone' : 0 }), w = gone.write;
        gone.write = (n, b) => { w(n, b); this.out = true; };              // (Pulled out as it's first written)
        this.home = home('fmfaults', [...big, ['much', null], ['much/x', 'x'.repeat(200000)], ['much/y', 'y'.repeat(200000)], ['away', null], ['away/in', null]]);
        this.out = false;
        return { sd: [this.home, one, gone], input: L('fm -x; fm /none; fm a b c') + L('fm /sd/0/big /sd/1/in') + K('', START) + K('*') + K('c', 12) + 'q' + P + '\r' + L('fm /sd/0/much /ram') + K('', START) + K('*') + K('c', 1) + K(ESC, 40) + 'q' + P + '\r' +
          L('fm /sd/0/away/in /sd/2/lib') + K('', START) + K('!') + K('rmdir /sd/0/away/in; echo pull >/sd/2/pull\r', 9) + K(' ', 9) + K('\t') + K('c') + K('\t') + K('n') + K('new\r', 6) + K('g') + K('/ram\r', 4) + 'q' + P + '\r' + L('echo all done') };
      },
      shows: [[' 3 files, 68K', /\| 0 files, 0 /], 'Copying ...', [/^ \*b /m, /^  a .*\|  a /m, 'disk full'], [' 2 files, 391K'], 'Stopped: what\'s still marked may not be done', [/^ \/sd\/0\/away +\| \/sd\/2\/lib/m], /\|  medium error/, /^ 1 folder +7/m, /^ \/ram +\|/m],
      expect: ['usage: fm [folder [folder]]\n', 'fm: /none: not found\n', 'usage: fm [folder [folder]]\n', 'all done\n'],
      check(m) { return checks(this, m); },
    },
  ],
};
