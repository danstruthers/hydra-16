// The tests of sheet (programs/sheet, docs/design/plans/SHEET.md): what the cells of a file come to (sheet -p), after changes
// too, against the PC's own working out (../ref/sheetref.js), for sheets made at random; long chains; what's wrong.  And its
// screen: keys typed at a terminal and at the Vera X's, what it drew, and the files it saved; the menu's changes, undone and
// done again, for sheets made at random and one that's nearly full; CSV files, and the power cut as one's saved
'use strict';
const fs = require('fs'), path = require('path');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { VT } = require('../../../base/sim/lib/vt.js');
const { imageCard, shellCard } = require('../lib/common.js');
const { Sheet, random, changed, fromCsv, toCsv, randomCsv } = require('../ref/sheetref.js');

const L = l => '\u0101' + l + '\r', P = '\u0100';
const K = (keys, n = 1) => keys + P.repeat(n);              // Keys, and 2M cycles n times for what they do
const UP = '\x1b[A', DOWN = '\x1b[B', RIGHT = '\x1b[C', LEFT = '\x1b[D', HOME = '\x1b[H', END = '\x1b[F', PGUP = '\x1b[5~', PGDN = '\x1b[6~', DEL = '\x1b[3~', BS = '\x7f', F2 = '\x1bOQ', ESC = '\x1b';
const E = l => P + '\r' + L(l);                             // (A line after the screen's left: a prompt that came already isn't waited for)
const CZ = '\x1a';                                          // (Undo)
const START = 7;                                            // (The program loaded, and its first screen drawn: on a 1.8 board, before its others are loaded)

// The card, /sd/0: rc its shell, sheet in its bin, its bank programs in its lib, and files ({ name: text })
const built = f => fs.readFileSync(path.join(__dirname, '..', '..', 'obj', f));
function home(name, files, blocks = 16384) {
  const f = shellCard('/bin/rc -l', name)[0].file, v = new hydrafs.Volume(f);
  for (const d of ['bin', 'lib/sheet']) v.mkdir(d);
  v.put('bin/sheet', built('programs/sheet.hyx'));
  for (const b of ['bank/sheet.exp', 'bank/sheetscr.bp', 'bank/sheetops.bp', 'bank/sheetio.bp']) v.put('lib/sheet/' + path.basename(b), built(b));
  for (const [n, t] of Object.entries(files)) v.put(n, Buffer.from(t, 'latin1'));
  v.close();
  return imageCard(0, f, blocks);
}
// Several sheets, one after another: { file: { text, changes: [[cell, text] ...] } } as files, and a script that prints each
// after its name; and what each should print
const quote = t => /[^A-Za-z0-9.:]/.test(t) ? "'" + t.replace(/'/g, "''") + "'" : t;
function several(sheets) {
  const files = {}, want = {};
  let run = '';
  for (const [n, { text, changes = [] }] of Object.entries(sheets)) {
    const s = new Sheet(text);
    files[n] = text;
    s.work();
    for (const [c, t] of changes) { s.put(c, t); s.work(); }
    want[n] = s.print();
    run += 'echo ==' + n + '\nsheet -p ' + n + changes.map(([c, t]) => ' ' + quote(c + '=' + t)).join('') + '\n';
  }
  files.run = run + 'echo ==\n';
  return { files, want };
}
// What was printed for each, against what should have been: the cells that differ
function printed(out, want) {
  const all = [];
  for (const [n, w] of Object.entries(want)) {
    const at = out.indexOf('\n==' + n + '\n'), end = out.indexOf('\n==', at + 1);
    if (at < 0 || end < 0) { all.push(n + ': not printed'); continue; }
    const a = out.slice(at + n.length + 4, end + 1).split('\n').map(l => l.split('\t')), b = w.split('\n').map(l => l.split('\t'));
    for (let r = 0; r < Math.max(a.length, b.length); r++) for (let c = 0; c < Math.max((a[r] || []).length, (b[r] || []).length); c++) {
      const x = (a[r] || [])[c], y = (b[r] || [])[c];
      if (x !== y) all.push(n + ' ' + String.fromCharCode(65 + c) + (r + 1) + ': ' + JSON.stringify(x) + ', not ' + JSON.stringify(y));
    }
  }
  return all.slice(0, 12);
}
const plain = m => m.out.replace(/\r\n/g, '\n');

// What the screen showed: a terminal's rows (their ends cut) each time its first line or its last had been written, the last
// things drawn for a key; the chosen cell's (and the letters') reversed characters are in [ ]
function screens(out, cols = 80, rows = 24) {
  const vt = new VT({ cols, rows, onlcr: false }), all = [], end = new RegExp('\\x1b\\[(?:' + rows + ';1H [^\\x1b]*\\x1b\\[K|1;(?!1H)\\d+H[^\\x1b]*)', 'g');
  let at = 0, m;
  while ((m = end.exec(out)) !== null) {
    vt.write(out.slice(at, end.lastIndex));
    at = end.lastIndex;
    all.push(vt.screen.map(r => r.map((c, i) => (c.f & 16 && !(i && r[i - 1].f & 16) ? '[' : '') + String.fromCharCode(c.c) + (c.f & 16 && !(r[i + 1] && r[i + 1].f & 16) ? ']' : '')).join('').trimEnd()));
  }
  return all;
}
// The screens that should be seen, in their order: each a text, a pattern, or a list of them that one screen has
function seen(all, want) {
  let at = 0;
  const has = (t, w) => Array.isArray(w) ? w.every(x => has(t, x)) : w instanceof RegExp ? w.test(t) : t.includes(w);
  if (process.env.SHEET_SHOW) all.forEach((s, i) => console.log('--- ' + i + '\n' + s.join('\n')));
  for (const w of want) {
    let k = at;
    while (k < all.length && !has(all[k].join('\n'), w)) k++;
    if (k === all.length) return ['not shown (after screen ' + at + ' of ' + all.length + '): ' + String(w) + '\n' + (all[at] || []).map(r => '      |' + r).join('\n')];
    at = k;
  }
  return [];
}
// A CSV file's cells, as a sheet
function csvSheet(text) {
  const { cells, sep } = fromCsv(text), s = new Sheet();
  for (const [n, t] of cells) s.put(n, t);
  s.sep = sep;
  return s.work();
}
// What a line printed, from its echo to the next prompt
const after = (out, line) => { const k = out.indexOf('% ' + line + '\n'), at = k + line.length + 3; return k < 0 ? null : out.slice(at, out.indexOf('\n% ', at - 1) + 1); };

// The card's files afterwards, against what they should have been (null: it isn't there)
function files(card, want) {
  card.save();
  const v = new hydrafs.Volume(card.file, { readOnly: true }), all = [];
  for (const [n, t] of Object.entries(want)) {
    let e = null, has = null;
    try { e = v.walk(n); } catch { /* (It isn't there) */ }
    if (e) has = v.read(e).toString('latin1');
    if (has !== t) all.push(n + ': ' + JSON.stringify(has) + '\n      not ' + JSON.stringify(t));
  }
  v.close();
  return all;
}

const BUDGET = `# sheet 1
width A 14
format D 2
A1 Item
B1 Price
C1 Number
D1 Cost
A2 Pencils
B2 0.25
C2 30
D2 =B2*C2
A3 Paper
B3 4.99
C3 2
D3 =b3*$C$3
A4 Card
B4 1.20
C4 12
D4 = B4 * C4
A5 Total
C5 =sum(C2:C4)
D5 =SUM(D2:D4)
`;
// Each function and operator, each thing that goes wrong, and a circle and what needs one
const KINDS = ['12', '-3', '2/3', '4.990', '.5', '-0', "'2026", 'Pencils', '1,000', '-', '2026-12-31', '', '=1/3', '=2/3*3', '=0.1+0.2', '=2^10', '=2^-1', '=-2^2', '=2^3^2', '=17%5', '=(1+2)*3', '=1/0', '=A8+1', '=foo(1)', '=2*(3', '=A25', '=B1+1',
  '=A27+1', '=if(A1>10,"many","few")', '=if(A1>10,1,A25)', '=if(0,1/0,"ok")', '=A8="PENCILS"', '=A1<>12', '=and(A1>1,A2<0)', '=or(0,0)', '=not(0)', '=not A1', '=sqrt 2^2', '=sqrt(16)^2', '=sqrt 2', '=round(2.345,2)', '=round(-2.5)', '=round(1234,-2)',
  '=fixed(2/3,3)', '=pi', '=sin(1)', '=exp(1)-e', '=log(0)', '=sum(A1:A6)', '=average(A1:A7,3)', '=min(A1:A6)', '=max(A1:A6)', '=count(A1:A24)', '=average(A7:A8)', '=sum(A20:A22)', '=gcd(12,18)', '=10^300', '=10^700', '=1/10^20', '=99999999999999*3', '=1/7*10^9',
  '=sqrt(-4)', '=abs(-2/3)', '=A12', '=A12=""', '="say ""hi"""', '=1<2', '="a"<"B"', '=2>"a"', '=(1+(2+(3+(4+(5+(6+(7+(8+(9+(10))))))))))', '=1e5', '=1.2.3', '=A1000', '=BA1', '=A1:A2', '=sum()', '=numerator(6/4)', '=floor(-1.5)', '=truncate(-1.5)', '=99.99999999999999'];
const kinds = 'format B 0\nformat C 3\n' + KINDS.map((t, k) => t && 'A' + (k + 1) + ' ' + t + '\nB' + (k + 1) + ' =A' + (k + 1) + '\nC' + (k + 1) + ' =if(1,A' + (k + 1) + ',0)\n').join('');
const lines = (n, f) => Array.from({ length: n }, (_, k) => f(k)).join('\n') + '\n';

module.exports = {
  home,
  tests: [
    {
      name: 'sheetkinds', what: 'sheet -p: a budget; each function and operator, each kind of number, text and mistake, shown whole and in 0 and 3 decimals; a changed price, a cell emptied, a circle made and broken; 500 characters of changes',
      init: 'init', cycles: 1200e6,
      get machine() {
        const { files, want } = several({
          budget: { text: BUDGET }, dearer: { text: BUDGET, changes: [['B2', '0.30'], ['A6', 'With tax'], ['D6', '=round(D5*1.05, 2)'], ['C3', '']] }, kinds: { text: kinds },
          many: { text: BUDGET, changes: Array.from({ length: 24 }, (_, k) => ['F' + (k + 1), '=D2*' + k + '+sum(B2:B4)']) },
          round: { text: 'A1 1\nB1 =A1+1\nC1 =B1+1\nD1 =C1\nE1 5\nF1 =sum(E1:E3)\n', changes: [['A1', '=C1'], ['E3', '=D1']] },
          and: { text: 'A1 =C1\nB1 =A1+1\nC1 =B1+1\nD1 =if(1,2,C1)\nE1 =sum(A1:C1)\nA2 =A2\nA3 =sum(A1:A5)\n', changes: [['A1', '7'], ['A3', ''], ['A2', '=A1']] },
        });
        this.want = want;
        return { sd: [home('sheetkinds', files)], input: L('cd /sd/0; rc run') + L('echo all done') };
      },
      expect: ['all done\n'],
      check(m) {
        const all = printed(plain(m), this.want);
        // (The reference itself looked at: what a person would write)
        const b = this.want.budget.split('\n').slice(1, 5), want = ['Pencils\t0.25\t30\t7.50', 'Paper\t4.99\t2\t9.98', 'Card\t1.2\t12\t14.40', 'Total\t\t44\t31.88'];
        if (b.join() !== want.join()) all.push('the reference: ' + b.join(' / '));
        if (!this.want.round.startsWith('#circle\t#circle\t#circle\t#circle\t5\t#circle\n') || !this.want.and.startsWith('7\t8\t9\t2\t24\n7\n')) all.push('the reference: ' + this.want.round + this.want.and);
        return all;
      },
    },
    {
      name: 'sheetrandom', what: '40 sheets made at random, their numbers, formulas and mistakes, with 8 changes to each: what every cell comes to, against the PC\'s own working out',
      init: 'init', cycles: 1500e6,
      get machine() {
        const { files, want } = several(Object.fromEntries(Array.from({ length: 40 }, (_, k) => ['s' + k, random(9000 + k, { rows: k % 8 ? 8 : 40, cols: k % 8 ? 5 : 2, changes: 8 })])));
        this.want = want;
        return { sd: [home('sheetrandom', files)], input: L('cd /sd/0; rc run') + L('echo all done') };
      },
      expect: ['all done\n'],
      check(m) { return printed(plain(m), this.want); },
    },
    {
      name: 'sheetlong', what: 'a chain of 999 formulas, each needing the next, and the other way; its end changed; a circle of 999; the last cell there is; a sum of 900, and 60 that overlap',
      init: 'init', cycles: 1500e6,
      get machine() {
        const { files, want } = several({
          down: { text: 'A1 1\n' + lines(998, k => `A${k + 2} =A${k + 1}+1`) }, up: { text: lines(998, k => `A${k + 1} =A${k + 2}+1`) + 'A999 5\n', changes: [['A999', '1/2']] },
          whole: { text: lines(998, k => `A${k + 1} =A${k + 2}+1`) + 'A999 =A1\n' }, corner: { text: 'AZ999 7\nA1 =AZ999*2\nZ1 =sum(AY1:AZ999)\nAA1 =count(A1:AZ999)\n' },
          sums: { text: lines(900, k => `A${k + 1} ${k % 50}.25`) + lines(60, k => `B${k + 1} =sum(A${k + 1}:A${k * 3 + 1})`) + 'C1 =sum(A1:A900)\n', changes: [['A900', '-1000'], ['A30', '']] },
        });
        this.want = want;
        return { sd: [home('sheetlong', files)], input: L('cd /sd/0; rc run') + L('echo all done') };
      },
      expect: ['all done\n'],
      check(m) { return printed(plain(m), this.want); },
    },
    {
      name: 'sheetwrong', what: 'a file that isn\'t there, or isn\'t a sheet, its line said; one from a PC (CR LF, no end to its last line); a cell and a line too long; no room (16 banks); the command line\'s own; its lib/sheet another sheet\'s, gone, and without one that\'s loaded after the screen is drawn',
      init: 'init', cycles: 1200e6,
      get machine() {
        const { files, want } = several({ pc: { text: 'A1 2\nB1 =A1*A1' } });
        files.pc = 'A1 2\r\n\r\nB1 =A1*A1'; this.want = want;
        Object.assign(files, { 'x.csv': '1\n', bad: '# sheet 1\nA1 1\nHello there\nA2 2\n', far: 'A1000 1\n', wide: 'width A 0\n', shut: 'format BB 2\n', long: 'A1 ' + 'x'.repeat(200) + '\nA2 ' + 'x'.repeat(201) + '\n', line: 'A1 1\n' + '#'.repeat(300) + '\n',
          // (Its exports, one of them moved: another build's)
          stale: (() => { const b = Buffer.from(built('bank/sheet.exp')), k = b.indexOf('\x04_act'); b[k + 5]++; return b.toString('latin1'); })(),
          big: lines(9990, k => String.fromCharCode(65 + k % 10) + ((k / 10 | 0) + 1) + ' some text that takes room') });
        return { modules: 1, sd: [home('sheetwrong', files)], input: L('cd /sd/0; rc run') + ['none', 'bad', 'far', 'wide', 'shut', 'long', 'line', 'big'].map(n => L('sheet -p ' + n + '; echo $status')).join('') +
          L('sheet -p pc B2; sheet -p pc A1000=1; sheet -p pc; sheet -p; echo $status; sheet a b; sheet -x; sheet bad') + L('rm lib/sheet/sheetio.bp; sheet pc; echo $status') + L('cp stale lib/sheet/sheet.exp; sheet pc; echo $status; rm -r lib/sheet; sheet; sheet -p pc; sheet -p x.csv') + L('echo all done') };
      },
      expect: ['all done\n'],
      check(m) {
        const out = plain(m), all = printed(out, this.want);
        for (const w of ['sheet: none: not found\nnone: not found\n', 'sheet: bad: line 3: not a cell\nbad: line 3: not a cell\n', 'sheet: far: line 1: not a cell\n', 'sheet: wide: line 1: not a cell\n', 'sheet: shut: line 1: not a cell\n', 'sheet: long: line 2: not a cell\n',
          'sheet: line: line 2: not a cell\n', ': no room for any more\n', 'sheet: B2: not a cell and its text\n', 'sheet: A1000=1: not a cell and its text\n', '\n2\t4\n', 'usage: sheet [file]\n       sheet -p file [cell=text ...]\n       sheet -c file [cell=text ...]\nusage\n',
          "sheet: its lib/sheet isn't there\nits lib/sheet isn't there\n", "Opening pc ...\nsheet: lib/sheet is another sheet's\nlib/sheet is another sheet's\nsheet: its lib/sheet isn't there\n2\t4\nsheet: its lib/sheet isn't there\n"]) if (!out.includes(w)) all.push('not said: ' + w);
        return all;
      },
    },
    {
      name: 'sheetkeys', what: 'the screen at a terminal: a budget, a price changed and what comes of it; a cell changed with F2, left with Esc, emptied; Ctrl-C passed over; text longer than its column; a formula that can\'t be read, put right; the keys that move, and Go to',
      init: 'init', cycles: 1500e6,
      get machine() {
        this.card = home('sheetkeys', { 'b.sht': BUDGET });
        return { sd: [this.card], input: L('cd /sd/0; sheet b.sht') + K('', START) + K(RIGHT) + K(DOWN) + K('0.30\r') + K('\x03') + K(F2) + K(HOME + '\x03x' + ESC) + K(F2) + K('\x7f\x7f5\r') + K(DEL) + K('=b2*2\t') + K('3' + UP) +
          K('\x01') + K('/') + K('g') + K('a7\r') + K('A long text, over three columns\t') + K(RIGHT + RIGHT + RIGHT) + K('=foo(1)\r') + K('\r') + K(HOME + RIGHT + DEL + DEL + DEL + 'sqrt\r') + K('=2*(3\r') + K('\r') + K(')\r') + K('/') + K('g') + K('b0\r') + K('/') + K('q') + K('n') + E('echo all done') };
      },
      shows: [[/^ A1   Item +b.sht$/m, /^\[ {11}A {11}B {9}C {9}D {9}E {9}F {9}G {5}\]$/m, /^  1 \[Item +\]Price +Number +Cost$/m, /^  2 Pencils +0.25 +30 +7.50$/m, /^  5 Total +44 +31.88$/m, /^ 21$/m, 'Type to fill it in'], / B1   Price/, [/^ B2   0.25/m, /^  2 Pencils +\[ +0.25 \] +30 +7.50$/m],
        [/^ B3   4.99 +b.sht, changed$/m, /^  2 Pencils +0.3 +30 +9.00$/m, /^  3 Paper +\[ +4.99 \]/m, /^  5 Total +44 +33.38$/m], /^ B3   x4.99$/m,
        [/^ B4   1.20/m, /^  3 Paper +4.5 +2 +9.00$/m, /32.40$/m], [/^ B4 +b.sht/m, /^  4 Card +\[ +\] +12 +0.00$/m, /18.00$/m], [/^ C4   12/m, /^  4 Card +0.6 +\[ +12 \] +7.20$/m], [/^ C3   2 /m, /^  4 Card +0.6 +3 +1.80$/m],
        ['Open  Save  Copy  Fill  Insert  Delete', 'Undo  Redo  Width  Places  Go to  Quit'], 'Go to:', [/^ A7 /m, '  7 [              ]'], [/^ B7 /m, /^  7 A long text, o\[ver three \]columns$/m], [/^ C7 /m, / three \[columns +\]$/m], / E7 /, [/^ E7   =foo\(1\)/m, /\[#name +\]$/m, 'No such function: Enter to change it'], [/^ E8 /m, /columns +1$/m],
        [/^ E8   =2\*\(3 /m, /\[#formula +\]$/m, "That can't be read: Enter to change it"], [/^ E9 /m, /^  8 +6$/m], 'Go to:', "That isn't a cell: A1 to AZ999", 'Save it first? (y, n)'],
      expect: ['all done\n'],
      check(m) { return [...seen(screens(m.out), this.shows), ...files(this.card, { 'b.sht': BUDGET, 'b.sht.new': null })]; },
    },
    {
      name: 'sheetmove', what: 'the screen gone through: down past its end and up again a row at a time, a page at a time, right to the last column, its corners; each row and column as it should be, a wide column, and the letters',
      init: 'init', cycles: 1500e6,
      get machine() {
        this.card = home('sheetmove', { m: 'width C 30\nwidth E 90\n' + lines(120, k => 'A' + (k + 1) + ' r' + (k + 1)) + lines(52, k => (k > 25 ? 'A' : '') + String.fromCharCode(65 + k % 26) + '50 c' + (k + 1)) });
        return { sd: [this.card], input: L('cd /sd/0; sheet m') + K('', START) + K(DOWN.repeat(22), 3) + K(UP.repeat(3)) + K(UP.repeat(19), 3) + K(PGDN) + K(PGDN) + K(PGUP) + K(END) + K(END) + K(HOME) + K('/gA50\r') + K(RIGHT.repeat(3)) + K(RIGHT) + K(RIGHT) + K(LEFT.repeat(4)) +
          K('/gaz999\r') + K(RIGHT + DOWN) + K(PGDN) + K(PGUP) + K(HOME) + K(HOME) + K('/q') + E('echo all done') };
      },
      check(m) {
        const all = screens(m.out), wrong = [];
        // Every screen whose first line says where it is: its rows are the sheet's (but while it's being drawn)
        let n = 0;
        for (const s of all) {
          const rows = s.slice(2, 23), first = parseInt(rows[0], 10);
          if (/^ [A-Z]+\d+ .* m$/.test(s[0]) && rows.every((r, k) => parseInt(r, 10) === first + k || first + k > 999 && r === '')) n++;
          for (const r of rows) { const x = /^ *(\d+) +\[?r(\d+) /.exec(r + ' '); if (x && x[1] !== x[2]) wrong.push('row ' + r); }
        }
        if (n < 60) wrong.push('only ' + n + ' screens of ' + all.length + ' whole');
        return [...wrong.slice(0, 5), ...seen(all, this.shows)];
      },
      shows: [[/^  1 \[r1 +\]$/m, /^ 21 r21$/m], [/^ A23 /m, /^  3 r3$/m, /^ 23 \[r23 +\]$/m], [/^ A20 /m, /^  3 r3$/m], [/^ A1 /m, /^  1 \[r1/m, /^ 21 r21$/m], [/^ A22 /m, /^ 22 \[r22/m, /^ 42 r42$/m], [/^ A43 /m, /^ 43 \[/m], [/^ A22 /m, /^ 22 \[/m], [/^ AZ22 /m, /AY +AZ/], [/^ AZ120 /m, /^120 +\[ +\]$/m], [/^ A120 /m, /^120 \[r120/m, /^100 r100$/m],
        [/^ A50 /m, /^ 50 \[c1 +\]c2 +c3 +c4$/m], [/^ D50 /m, /^\[ +A {5} +B +C +D +\]$/m, /c3 +\[c4 +\]$/m], [/^ E50 /m, /^\[ +E +\]$/m, /^ 50 \[c5 +\]$/m], [/^ F50 /m, /^\[ +F +G +/m], [/^ B50 /m, /^\[ +B +C +D +\]$/m, /^ 50 \[c2 /m],
        [/^ AZ999 /m, /^999 +\[ +\]$/m, /^979$/m], [/^ A978 /m, /^978 \[ +\]$/m], [/^ A1 /m, /^  1 \[r1/m]],
      expect: ['all done\n'],
    },
    {
      name: 'sheetsave', what: 'saved: a new sheet, its name asked; another name; one that\'s there already, left and then replaced; a folder that isn\'t there; saved as it\'s left; a card with no room, the old file whole; the files themselves',
      init: 'init', cycles: 2000e6,
      get machine() {
        this.card = home('sheetsave', { old: 'an old file\n', 'b.sht': BUDGET, pad: '' });
        const tight = shellCard('/bin/rc -l', 'sheettight')[0].file, w = new hydrafs.Volume(tight);
        w.put('t', Buffer.from(this.t = lines(60, k => 'B' + (k + 1) + ' ' + 'y'.repeat(150))));
        w.put('fill', Buffer.alloc((w.freeCount - 1) * w.cluster));
        w.close();
        this.tight = imageCard(1, tight, 16384);
        return { sd: [this.card, this.tight], input: L('cd /sd/0; sheet') + K('', START) + K('Name\t') + K("'2026\r") + K('2/3\t') + K('\t') + K('=A2*3\r') + K('/') + K('s') + K('new one.sht\r', 3) + K('7\r') + K('\x0f') + K('\x15old\r') + K('n') + K('\x0f') + K('\x15old\r') + K('y', 3) + K('8\r') + K('\x0f') + K('\x15none/x\r', 2) +
          K('\x18') + K('n') + E("sheet -p old; sheet -p 'new one.sht'; sheet b.sht") + K('', START) + K('Things\r') + K('/') + K('q') + K('x') + K('\x18') + K('y', 3) + E('sheet /sd/1/t') + K('', START) + K('/gb61\r') + K('z\r') + K('/') + K('s', 6) + K('/q') + K('n') + E('ls /sd/1') + L('echo all done') };
      },
      shows: [[/ no name$/m], [/^ A2 +no name, changed$/m, /^  1 Name {6}2026$/m], [/^ B2 +no name, changed$/m, /^  2  ?0.666666+7 \[ +\]$/m], [/^ A3 +no name, changed$/m, /^  2 +0.66666+7 +2$/m], 'Save it as:', [/ new one.sht$/m, 'Saved'], [/^ A4 +new one.sht, changed$/m, /^  3 +7$/m], 'Save it as:', "It's there already: replace it? (y, n)", / new one.sht, changed$/m, [/ old$/m, 'Saved'], 'sheet: not saved: not found', 'Save it first? (y, n)', [/^ B62 .* \/sd\/1\/t, changed$/m, /^ 61 +z$/m], /^ sheet: not saved: .*(full|room|space)/m, 'Save it first? (y, n)'],
      expect: ['all done\n'],
      check(m) {
        return [...seen(screens(m.out), this.shows), ...files(this.card, { 'b.sht': BUDGET.replace('A1 Item', 'A1 Things'), 'new one.sht': "# sheet 1\nA1 Name\nB1 '2026\nA2 2/3\nC2 =A2*3\n", 'new one.sht.new': null, 'old.new': null }), ...files(this.tight, { t: this.t, 't.new': null })];
      },
    },
    {
      name: 'sheetanswer', what: 'a question with an answer in it: what\'s typed first takes its place (rows, a width, decimals, a file\'s name), Backspace, an arrow or End first changes it, and Enter alone takes it; the window\'s size changed meanwhile; a cell\'s own text is still added to',
      init: 'init', cycles: 1600e6,
      get machine() {
        this.card = home('sheetanswer', { m: 'A1 1\nA2 2\nB1 7.5\nC1 8\n' });
        const as = s => K('\x0f') + K(s + '\r', 3);
        return { sd: [this.card], input: L('cd /sd/0; sheet m') + K('', START) + K('/ga2\r') + K('/ir2\r') + as('two.sht') + K('/dr\r') + as(BS.repeat(4) + 'B') + K('/gb1\r') + K('/p2\r') + K('/w12\r') + as('over') +
          K('/gc1\r') + K('/w12\r') + K('/w' + BS + '5\r') + K('/p3\r') + K('/pall\r') + as('changed') + K('/w' + LEFT + BS + '3\r') + K('/w' + END + BS + '9\r') + as(HOME + 'x') +
          K('/w') + K('\x1b[8;20;80t') + K('11\r') + K('/ga1\r') + K('\r2\r') + as('sized') + K('/q') + E('echo all done') };
      },
      expect: ['all done\n'],
      check() {
        const f = (w, a1, a) => '# sheet 1\n' + w + 'A1 ' + a1 + '\nB1 7.5\nC1 8\n' + a + ' 2\n', b = 'width B 12\n', p = 'format B 2\n';
        return files(this.card, { m: 'A1 1\nA2 2\nB1 7.5\nC1 8\n', 'two.sht': f('', 1, 'A4'), twoB: f('', 1, 'A3'), over: f(b + p, 1, 'A3'), changed: f(b + p + 'width C 15\n', 1, 'A3'), xchanged: f(b + p + 'width C 39\n', 1, 'A3'), sized: f(b + p + 'width C 11\n', 12, 'A3') });
      },
    },
    {
      name: 'sheetmenu', what: 'the menu: a block marked and copied, its formulas\' cells moving but for a $; filled down and right; rows and columns put in and taken out, a formula\'s cell gone; a width, decimals; a block emptied; undone and done again; what\'s refused; Esc at each question',
      init: 'init', cycles: 2400e6,
      get machine() {
        const D = n => DOWN.repeat(n), R = n => RIGHT.repeat(n), as = n => K('\x0f') + K('\x15' + n + '\r', 3);
        const text = 'A1 2\nB1 =A1*3\nC1 =$A$1+a1+A$1\nD1 =sum(A1:B2)\nA2 5\nA4 =B1\n', long = 'A1 1\nB1 =' + Array.from({ length: 65 }, () => 'A9').join('+') + '\n';
        this.card = home('sheetmenu', { m: text, long });
        return { sd: [this.card], input: L('cd /sd/0; sheet m') + K('', START) + K('/c') + K(R(3)) + K('\r') + K(D(5) + RIGHT) + K('\r') + as('copied') + K('/gb1\r') + K('/f' + D(2) + '\r') + as('down') + K('/f' + R(1) + D(2) + '\r') + K('r') + as('right') +
          K('\x1a') + K('\x1a') + K('\x1a') + K('\x1a') + K('/r') + K('\x19') + K('/u') + K('/u') + K('/ga2\r/ir') + K('\x152\r') + as('rows') + K('/gb1\r/dc\r') + as('column') + K('/gc1\r/w\x15x\r') + K('/w\x1515\r') + K('/p\x151\r') + K('/ic\r') + as('wide') + K('/pall\r') + K('/db' + R(1) + D(1) + '\r') + K('\x1a'.repeat(7), 2) + as('back') +
          K('/gaz2\rlast\r') + K('/gb2\r/ic\r') + K('/c' + R(1) + '\r' + END + '\r') + K('/c' + ESC + '/cX' + ESC + '/c\r' + ESC + '/f' + ESC + '/i' + ESC + '/ir' + ESC + '/d' + ESC + '/w' + ESC, 2) + as('edge') + K('/q') + E('sheet long') + K('', START) + K('/ga1\r/ir\r', 2) + K('/s', 2) + K('/ga30\rdeep\r') + K('/ga1\r') + K(CZ) + K(DOWN + CZ) + K('/c\r' + D(3) + '\r') + K('/q') + E('sheet -p wide') + L('echo all done') };
      },
      shows: [[/^ A1:A1 /m, 'Copy from here to: arrows, then Enter'], [/^ A1:D1 /m, /^  1 \[ +2 +6 +6 +13 \]$/m], [/^ B6 /m, 'Copy it to: arrows, then Enter'], [/^ B6   2 +m, changed$/m, /^  6 +\[ +2 \] +6 +10 +8$/m], 'Fill: Down  Right', 'From 3 to 99', "Nothing to undo", [/^ A2   5 .* back$/m, "Saved"], [/^ B2 /m, "It'd go past the sheet's edge"], [/^ AZ2 /m, 'Copy it to'], "It'd go past the sheet's edge", 'A formula would be too long', [/^ A31 .* long, changed$/m, /^ 30 deep$/m], [/^ A1   1 /m, /^  1 \[ +1 \]/m], [/^ A30 .* long$/m, /^ 10\n 11\n/m, /^ 30 \[ +\]$/m, /^ 30.*\n.*\? help$/m], [/^ A31 .* long$/m, /^ 31 \[ +\]$/m, 'Nothing to undo']],
      expect: ['all done\n'],
      check(m) {
        const t = '# sheet 1\nA1 2\nB1 =A1*3\nC1 =$A$1+a1+A$1\nD1 =sum(A1:B2)\nA2 5\nA4 =B1\n', long = '# sheet 1\nA1 1\nB1 =' + Array.from({ length: 65 }, () => 'A9').join('+') + '\n', row6 = 'B6 2\nC6 =B6*3\nD6 =$A$1+B6+B$1\nE6 =sum(B6:C7)\n';
        const all = [...seen(screens(m.out), this.shows), ...files(this.card, { m: t.slice(10), long,
          copied: t + row6,
          down: t.replace('A2 5\n', 'A2 5\nB2 =A2*3\nB3 =A3*3\n') + row6,
          right: t.replace('C1 =$A$1+a1+A$1', 'C1 =B1*3').replace('A2 5\n', 'A2 5\nB2 =A2*3\nC2 =B2*3\nB3 =A3*3\nC3 =B3*3\n') + row6,
          rows: '# sheet 1\nA1 2\nB1 =A1*3\nC1 =$A$1+a1+A$1\nD1 =sum(A1:B4)\nA4 5\nA6 =B1\n',
          column: '# sheet 1\nA1 2\nB1 =$A$1+a1+A$1\nC1 =sum(A1:A4)\nA4 5\nA6 =#ref\n',
          wide: '# sheet 1\nwidth D 15\nformat D 1\nA1 2\nB1 =$A$1+a1+A$1\nD1 =sum(A1:A4)\nA4 5\nA6 =#ref\n',
          back: t, edge: t.replace('A4', 'AZ2 last\nA4') })];
        if (!plain(m).includes('\n2\t6\t\t7.0\n\n\n5\n\n#ref\n')) all.push('wide not printed as it should be');
        return all;
      },
    },
    {
      name: 'sheetchanged', what: 'six sheets made at random, and 20 things done to each at the screen by the menu and the keys, undo and redo among them: the file after each, then all undone, and all done again, against the PC\'s own changes',
      init: 'init', cycles: 4000e6,
      get machine() {
        this.want = {};
        const files = {}, as = n => K('\x0f\x15' + n + '\r', 3);
        let input = L('cd /sd/0; mkdir o');
        for (let k = 0; k < 6; k++) {
          const w = changed(5100 + k, 20, k % 3 ? {} : { rows: 40, cols: 3 }), put = (n, t) => { this.want['o/' + k + n] = t; return as('o/' + k + n); };
          files['c' + k] = w.text;
          input += E('sheet c' + k) + K('', START) + w.steps.map((s, i) => K(s.keys, 2) + put('s' + i, s.file)).join('') + K('\x1a'.repeat(w.undone), 2 + (w.undone >> 1)) + put('undone', w.first) + K('\x19'.repeat(w.undone), 2 + (w.undone >> 1)) + put('redone', w.steps[19].file) + K('/q') + K('n');
        }
        this.card = home('sheetchanged', files, 65536);
        return { sd: [this.card], input: input + E('echo all done') };
      },
      expect: ['all done\n'],
      check() { return files(this.card, this.want).slice(0, 2); },
    },
    {
      name: 'sheetfull', what: 'a sheet that nearly fills 16 banks: a copy and a row that there\'s no room for, and the sheet as it was before them; changes that fit, undone and done again; rows taken out, and back',
      init: 'init', cycles: 6000e6,
      get machine() {
        const text = lines(1640, k => 'ABCDEF'[k % 6] + ((k / 6 | 0) + 1) + (k % 6 === 5 ? ' =E' + ((k / 6 | 0) + 1) : k % 6 === 4 ? ' ' + k : ' some text that takes room ' + k)), s = new Sheet(text), D = n => DOWN.repeat(n);
        const as = n => K('\x0f\x15' + n + '\r', 14), full = s.file(), step = f => { f(); return s.file(); };
        this.want = { copied: full, row: full };
        this.want.typed = step(() => s.put('H1', 'some new text here'));
        this.want.emptied = step(() => s.empty([0, 0, 4, 30]));
        Object.assign(this.want, { undone: this.want.typed, more: full, again: this.want.typed });
        const t = new Sheet(this.want.typed);
        t.lines(true, true, 1, 4);
        Object.assign(this.want, { out: t.file(), back: this.want.typed });
        this.card = home('sheetfull', { f: text }, 65536);
        return { modules: 1, sd: [this.card], input: L('cd /sd/0; sheet f') + K('', 40) + K('/c' + D(40) + RIGHT.repeat(5) + '\r' + RIGHT.repeat(7) + '\r', 20) + as('copied') + K('/ga3\r/ir\r', 30) + as('row') + K('/gh1\rsome new text here\r', 6) + as('typed') +
          K('/ga1\r/db' + D(30) + RIGHT.repeat(4) + '\r', 12) + as('emptied') + K('\x1a', 12) + as('undone') + K('\x1a', 6) + as('more') + K('\x19', 6) + as('again') + K('/gb2\r/dr\x154\r', 40) + as('out') + K('\x1a', 50) + as('back') + K('/q', 2) + E('echo all done') };
      },
      shows: ['No room for any more', 'No room for any more'],
      expect: ['all done\n'],
      check(m) { return [...seen(screens(m.out), this.shows), ...files(this.card, this.want).map(l => l.slice(0, 300))]; },
    },
    {
      name: 'sheetcsv', what: 'CSV files as PCs write them, printed (sheet -p) and made anew (-c): a mark for UTF-8, quotes, a cell of two lines, money, %, an exponent, 007 and 3/4 kept, formulas; semicolons, tabs, Latin-1; what\'s too long or past the sheet\'s edge, its line said; empty cells past it; a sheet made one',
      init: 'init', cycles: 1500e6,
      get machine() {
        const pc = '\xEF\xBB\xBFItem,Price,Number,Zip,Date,Note\r\n"Pencils, red",$0.25,30,02134,3/4,"He said ""no"""\r\nPaper,"$1,234.56",2,98101,12/31/2026,caf\xC3\xA9 \xE2\x80\x93 \xE2\x80\x9Cgood\xE2\x80\x9D \xE2\x82\xAC5\r\nCard, (5.00) ,12%,1.5E+03,1e-05,"two\r\nlines"\r\n' + ','.repeat(80) + "\r\nTotal,=SUM(B2:B4),=average(C2:C3),'tis,-$3.50,+5,,,\r\n" + ',"1,23","12,345,678.9","1,2345",007.5,0.50\r\n' + ',,\r\n'.repeat(1200);
        this.want = { pc, semi: 'a;b;c\n1,5;"x;y";3\n', tab: 'a,b\tb\n1\t2', latin: 'caf\xE9,\xA35\n"say ""hi""", x ' };
        this.card = home('sheetcsv', { ...Object.fromEntries(Object.entries(this.want).map(([n, t]) => [n + '.csv', t])), 'b.sht': BUDGET, 'long.csv': 'a,b\n1,2\n3,"' + 'x\n'.repeat(101) + '"\n', 'far.CSV': ',,,\n'.repeat(999) + 'x\n', 'wide.csv': ','.repeat(52) + 'x\n', 'none.csv': '' });
        return { sd: [this.card], input: L('cd /sd/0') + Object.keys(this.want).map(n => L('sheet -p ' + n + '.csv') + L('sheet -c ' + n + '.csv')).join('') + L('sheet -c b.sht B2=2') + L('sheet -c b.sht >b.csv') + L('sheet -p b.csv') + L('sheet -c none.csv; echo $status') +
          ['long.csv', 'far.CSV', 'wide.csv', 'gone.csv'].map(n => L('sheet -p ' + n + '; echo $status')).join('') + L('echo all done') };
      },
      expect: ['all done\n'],
      check(m) {
        const out = plain(m), all = [], same = (l, want) => { const has = after(out, l); if (has !== want) all.push(l + ': ' + JSON.stringify(has) + '\n      not ' + JSON.stringify(want)); };
        for (const [n, t] of Object.entries(this.want)) { const s = csvSheet(t); same('sheet -p ' + n + '.csv', s.print()); same('sheet -c ' + n + '.csv', toCsv(s)); }
        // (And, not by the reference: what the first comes to)
        same('sheet -p pc.csv', 'Item\tPrice\tNumber\tZip\tDate\tNote\nPencils, red\t0.25\t30\t02134\t3/4\tHe said "no"\nPaper\t1234.56\t2\t98101\t12/31/2026\tcaf\xE9 - "good" \xA45\nCard\t-5\t0.12\t1500\t0.00001\ttwo lines\n\n' + "Total\t1229.81\t16\t'tis\t-3.5\t5\n\t1,23\t12345678.9\t1,2345\t007.5\t0.5\n");
        const b = new Sheet(BUDGET).work(), c = new Sheet(BUDGET);
        c.put('B2', '2');
        same('sheet -c b.sht B2=2', toCsv(c.work()));
        same('sheet -p b.csv', csvSheet(toCsv(b)).print());
        same('sheet -c none.csv; echo $status', '\n');
        for (const [n, w] of [['long.csv', 'line 3: text too long'], ['far.CSV', 'line 1000: past AZ999'], ['wide.csv', 'line 1: past AZ999'], ['gone.csv', 'not found']]) same('sheet -p ' + n + '; echo $status', 'sheet: ' + n + ': ' + w + '\n' + n + ': ' + w + '\n');
        return [...all, ...files(this.card, { 'b.csv': toCsv(b) })];
      },
    },
    {
      name: 'sheetcsvs', what: 'ten CSV files made at random, as PCs write them: printed, and made anew; opened on the screen, saved with their formulas, and as a sheet; against the PC\'s own reading of them',
      init: 'init', cycles: 4000e6,
      get machine() {
        this.want = {}; this.said = {};
        const f = {};
        let input = L('cd /sd/0; mkdir o');
        for (let k = 0; k < 10; k++) {
          const text = f['r' + k + '.csv'] = randomCsv(8200 + k, { rows: 5 + k * 2, cols: 3 + k % 6, sep: [',', ',', ';', '\t'][k % 4] }), s = csvSheet(text);
          this.said['sheet -p r' + k + '.csv'] = s.print(); this.said['sheet -c r' + k + '.csv'] = toCsv(s);
          this.want['o/' + k + '.csv'] = toCsv(s, true, s.sep); this.want['o/' + k + '.sht'] = s.file();
          input += E('sheet -p r' + k + '.csv') + L('sheet -c r' + k + '.csv') + L('sheet r' + k + '.csv') + K('', START) + K('\x0f\x15o/' + k + '.csv\r', 2) + ([...s.cells.values()].some(x => x.typed[0] === '=') ? K('f', 3) : '') + K('\x0f\x15o/' + k + '.sht\r', 3) + K('/q');
        }
        this.card = home('sheetcsvs', f, 65536);
        return { sd: [this.card], input: input + E('echo all done') };
      },
      expect: ['all done\n'],
      check(m) {
        const out = plain(m).replace(/\x1b\[H%/g, '\n%'), all = [];
        for (const [l, want] of Object.entries(this.said)) { const has = after(out, l); if (has !== want) all.push(l + ': ' + JSON.stringify(has) + '\n      not ' + JSON.stringify(want)); }
        return [...all, ...files(this.card, this.want)].slice(0, 3);
      },
    },
    {
      name: 'sheetopen', what: 'Open: the sheet saved first, or not; a file that isn\'t there, and one that isn\'t a sheet; nothing of the old sheet left, nor to undo; CSV: formulas or values, a copy, the sheet\'s name kept, a CSV file\'s own; and a file that the power cut left under its new name alone',
      init: 'init', cycles: 2400e6,
      get machine() {
        this.card = home('sheetopen', { 'b.sht': BUDGET, 'c.csv': 'x;y\n2;=A2*3\n', bad: 'A1 1\nnot one\n', 'cut.sht.new': 'A1 whole\n' });
        return { sd: [this.card], input: L('cd /sd/0; sheet b.sht') + K('', START) + K('5\r') + K('/o' + ESC) + K('/onnone\r') + K('/on' + ESC) + K('/oyc.csv\r', 3) + K(CZ) + K('/gb3\r') + K('=B2+1\r') + K('/s') + K('f', 2) + K('\x0f\x15v.csv\r') + K('v', 2) + K('\x0f\x15s.sht\r', 2) + K('9\r') +
          K('\x0f\x15copy.csv\r') + K('x') + K('\x0f\x15copy.csv\r') + K('v', 2) + K('/on\x15bad\r', 2) + K('new\r') + K('/s') + K(ESC) + K('/oncut.sht\r', 2) + K('/w\x1520\r') + K('/s', 2) + K('/o\x15b.sht\r', 3) + K('/q') + E('sheet cut.sht') + K('', START) + K('/q') + E('echo all done') };
      },
      shows: ['Save it first? (y, n)', [/^ A2   Pencils .* b.sht, changed$/m, 'sheet: none: not found'], 'Open:', [/^ A1   x +c.csv$/m, /^  1 \[x +\]y$/m, /^  2 +2 +6$/m, /^  3$/m, 'Type to fill'], 'Nothing to undo', 'CSV: Formulas  Values', [/^ B4 .* c.csv$/m, 'Saved'], 'CSV: Formulas  Values', [/ v.csv$/m, 'Saved'], [/ s.sht$/m, 'Saved'],
        / s.sht, changed$/m, 'CSV: Formulas  Values', [/ s.sht, changed$/m, 'Type to fill'], [/ s.sht, changed$/m, 'Saved, as a copy: the sheet keeps its name'], 'Save it first? (y, n)', [/^ A1 +no name$/m, /^  1 \[ +\]$/m, 'sheet: bad: line 2: not a cell'], [/^ A2 +no name, changed$/m, /^  1 new$/m], 'Save it as:', [/^ A1   whole +cut.sht$/m, 'The last save was cut off: look it over'], [/^ A1   whole +cut.sht$/m, 'Saved'], [/^ A1   5 +b.sht$/m, /^  5 Total/m], [/^ A1   whole +cut.sht$/m, 'Type to fill']],
      expect: ['all done\n'],
      check(m) {
        return [...seen(screens(m.out), this.shows), ...files(this.card, { 'b.sht': BUDGET.replace('A1 Item', 'A1 5'), 'c.csv': 'x;y\n2;=A2*3\n;=B2+1\n', 'v.csv': 'x;y\n2;6\n;7\n', 's.sht': '# sheet 1\nA1 x\nB1 y\nA2 2\nB2 =A2*3\nB3 =B2+1\n', 'copy.csv': 'x,y\n2,6\n,7\n,9\n', bad: 'A1 1\nnot one\n', 'cut.sht': '# sheet 1\nwidth A 20\nA1 whole\n', 'cut.sht.new': null })];
      },
    },
    {
      name: 'sheetcut', what: 'the power cut after each block written as a sheet is saved, and a CSV file: the old file or the new, whole, under its name or (as it\'s opened) the new one\'s',
      init: 'init', cycles: 900e6,
      get machine() {
        const text = '# sheet 1\n' + lines(60, k => 'A' + (k + 1) + ' row ' + (k + 1) + ', as it was'), c = this.card = home('sheetcut', { 'b.sht': text, 'b.csv': toCsv(new Sheet(text)) }), write = c.write;
        this.was = fs.readFileSync(c.file); this.log = []; this.text = text;
        c.write = (n, b) => { this.log.push([n, Buffer.from(b)]); write(n, b); };
        return { sd: [c], input: L('cd /sd/0; sheet b.sht') + K('', START) + K('new\r') + K('/s', 3) + K('/ob.csv\r', 3) + K('new\r') + K('/s', 3) + K('/q') + E('echo all done') };
      },
      expect: ['all done\n'],
      check() {
        const now = new Sheet(this.text);
        now.put('A1', 'new');
        const want = { 'b.sht': [this.text, now.file()], 'b.csv': [toCsv(new Sheet(this.text)), toCsv(now)] };
        const img = Buffer.from(this.was), f = [], card = { read: n => img.subarray(n * 512, n * 512 + 512), write() {} }, last = {};
        this.log.forEach(([n, b], i) => {
          b.copy(img, n * 512);
          const v = new hydrafs.Volume(card, { readOnly: true });
          for (const [n, w] of Object.entries(want)) {
            const e = v.tryWalk(n) || v.tryWalk(n + '.new'), t = last[n] = e && v.read(e).toString('latin1');
            if (!w.includes(t)) f.push(n + ' cut after block ' + (i + 1) + ' of ' + this.log.length + ': ' + JSON.stringify(t && t.slice(-60)));
          }
        });
        for (const [n, w] of Object.entries(want)) if (last[n] !== w[1]) f.push(n + ' at the end: ' + JSON.stringify(last[n]));
        if (this.log.length < 16) f.push('only ' + this.log.length + ' blocks written');
        return f.slice(0, 8);
      },
    },
    {
      name: 'sheetbig', what: 'a CSV file of 3,000 cells, 500 of them formulas, opened, saved as a sheet, opened again and saved as CSV: the files against the PC\'s',
      init: 'init', cycles: 3000e6,
      get machine() {
        const text = 'Day,Item,Number,Price,Cost,Note\r\n' + lines(500, k => (k + 2) + ',Item ' + k + ',' + k * 7 % 50 + ',$' + k * 13 % 90 + '.' + String(k % 100).padStart(2, '0') + ',=C' + (k + 2) + '*D' + (k + 2) + ',"a note, ' + k + '"\r').replace(/\r\n$/, ''), s = csvSheet(text);
        this.want = { 'b.sht': s.file(), 'v.csv': toCsv(s), 'f.csv': toCsv(s, true) };
        this.card = home('sheetbig', { 'big.csv': text }, 65536);
        return { sd: [this.card], input: L('cd /sd/0; sheet big.csv') + K('', 24) + K('\x0f\x15b.sht\r', 14) + K('/ob.sht\r', 24) + K('\x0f\x15v.csv\r', 4) + K('v', 14) + K('\x0f\x15f.csv\r', 4) + K('f', 14) + K('/q') + E('echo all done') };
      },
      shows: [[/^ A1   Day +big.csv$/m, /^  2 +2 Item 0 /m], [/ b.sht$/m, 'Saved'], [/^ A1   Day +b.sht$/m, /^  2 +2 Item 0 /m], 'Saved, as a copy', 'Saved, as a copy'],
      expect: ['all done\n'],
      check(m) { return [...seen(screens(m.out), this.shows), ...files(this.card, this.want).map(l => l.slice(0, 300))]; },
    },
    {
      name: 'sheettyped', what: 'two sheets made at random changed on the screen, 30 cells each, and saved: what each comes to, against the PC\'s own working out',
      init: 'init', cycles: 2400e6,
      get machine() {
        const { files, want } = several({ t1: { ...random(7101, { rows: 12, cols: 6, changes: 30 }) }, t2: { ...random(7102, { rows: 30, cols: 3, changes: 30 }) } });
        this.want = want;
        files.after = 'echo ==t1\nsheet -p t1\necho ==t2\nsheet -p t2\necho ==\n';
        const type = n => E('sheet ' + n) + K('', START) + random(n === 't1' ? 7101 : 7102, n === 't1' ? { rows: 12, cols: 6, changes: 30 } : { rows: 30, cols: 3, changes: 30 }).changes.map(([c, t]) => K('/g' + c + '\r') + (t === '' ? K(DEL, 2) : K('\r\x15' + t + '\r', 2) + K('\x1b'))).join('') + K('/s', 3) + K('/q');
        return { sd: [home('sheettyped', files)], input: L('cd /sd/0') + type('t1') + type('t2') + E('rc after') + L('echo all done') };
      },
      expect: ['all done\n'],
      check(m) { return printed(plain(m), this.want); },
    },
    {
      name: 'sheetscreen', what: 'at the Vera X\'s screen by its keyboard, in each size, the size changed under it: how many columns and rows there are, the chosen cell in sight, a cell typed',
      init: 'init', cycles: 2400e6,
      get machine() {
        const T = (t, n = 2) => '\u0102' + t + '\u0103' + P.repeat(n), see = '\r' + L("cat '#k/text'") + P.repeat(6);
        this.card = home('sheetscreen', { 'b.sht': BUDGET });
        return { vera: true, smc: true, sd: [this.card], input: P.repeat(12) + '\r' + P + T('sheet /sd/0/b.sht\r', 6) + T('/gg40\r') + see + E('echo mode 80x30 >/dev/vid/ctl') + K('', 3) + see + E('echo mode 40x30 >/dev/vid/ctl') + K('', 3) + see +
          T('=6*7\r', 3) + see + T('/', 3) + see + T('\x1b', 3) + T('?', 3) + see + T(' ', 3) + T('/gb2\r', 3) + T('0.30\r', 3) + see + T('/s', 4) + T('/q', 3) + '\r' + L('echo all done') };
      },
      expect: [' G40 ', ' 54', ' 40', ' Open  Save  Copy  Fill  Insert  Delete', ' Undo  Redo  Width  Places  Go to  Quit', '#big      a number t', ' B3   4.99', 'all done\n'],
      check() { return files(this.card, { 'b.sht': BUDGET.replace('0.25', '0.30') + 'G40 =6*7\n' }); },
    },
  ],
};
