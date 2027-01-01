// The tests of sheet (programs/sheet, docs/design/plans/SHEET.md): what the cells of a file come to (sheet -p), after changes
// too, against the PC's own working out (../ref/sheetref.js), for sheets made at random; long chains; what's wrong
'use strict';
const fs = require('fs'), path = require('path');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { imageCard, shellCard } = require('../lib/common.js');
const { Sheet, random } = require('../ref/sheetref.js');

const L = l => '\u0101' + l + '\r';

// The card, /sd/0: rc its shell, sheet in its bin, and files ({ name: text })
function home(name, files, blocks = 16384) {
  const f = shellCard('/bin/rc -l', name)[0].file, v = new hydrafs.Volume(f);
  v.mkdir('bin');
  v.put('bin/sheet', fs.readFileSync(path.join(__dirname, '..', '..', 'obj', 'programs', 'sheet.hyx')));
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
      name: 'sheetkinds', what: 'sheet -p: a budget; each function and operator, each kind of number, text and mistake, shown whole and in 0 and 3 decimals; a changed price, a cell emptied, a circle made and broken',
      init: 'init', cycles: 1200e6,
      get machine() {
        const { files, want } = several({
          budget: { text: BUDGET }, dearer: { text: BUDGET, changes: [['B2', '0.30'], ['A6', 'With tax'], ['D6', '=round(D5*1.05, 2)'], ['C3', '']] }, kinds: { text: kinds },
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
      name: 'sheetwrong', what: 'a file that isn\'t there, or isn\'t a sheet, its line said; one from a PC (CR LF, no end to its last line); a cell and a line too long; no room (16 banks); the command line\'s own',
      init: 'init', cycles: 1200e6,
      get machine() {
        const { files, want } = several({ pc: { text: 'A1 2\nB1 =A1*A1' } });
        files.pc = 'A1 2\r\n\r\nB1 =A1*A1'; this.want = want;
        Object.assign(files, { bad: '# sheet 1\nA1 1\nHello there\nA2 2\n', far: 'A1000 1\n', wide: 'width A 0\n', shut: 'format BB 2\n', long: 'A1 ' + 'x'.repeat(200) + '\nA2 ' + 'x'.repeat(201) + '\n', line: 'A1 1\n' + '#'.repeat(300) + '\n',
          big: lines(9990, k => String.fromCharCode(65 + k % 10) + ((k / 10 | 0) + 1) + ' some text that takes room') });
        return { modules: 1, sd: [home('sheetwrong', files)], input: L('cd /sd/0; rc run') + ['none', 'bad', 'far', 'wide', 'shut', 'long', 'line', 'big'].map(n => L('sheet -p ' + n + '; echo $status')).join('') +
          L('sheet -p pc B2; sheet -p pc A1000=1; sheet -p pc; sheet; echo $status; sheet -p') + L('echo all done') };
      },
      expect: ['all done\n'],
      check(m) {
        const out = plain(m), all = printed(out, this.want);
        for (const w of ['sheet: none: not found\nnone: not found\n', 'sheet: bad: line 3: not a cell\nbad: line 3: not a cell\n', 'sheet: far: line 1: not a cell\n', 'sheet: wide: line 1: not a cell\n', 'sheet: shut: line 1: not a cell\n', 'sheet: long: line 2: not a cell\n',
          'sheet: line: line 2: not a cell\n', ': no room for any more\n', 'sheet: B2: not a cell and its text\n', 'sheet: A1000=1: not a cell and its text\n', '\n2\t4\n', 'usage: sheet -p file [cell=text ...]\nusage\n']) if (!out.includes(w)) all.push('not said: ' + w);
        return all;
      },
    },
  ],
};
