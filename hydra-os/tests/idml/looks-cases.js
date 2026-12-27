// ****************************************************************************
// looks-cases.js - the documents the looks' test reads (tests.js's looks; lib/idml/looks.inc): the first looks alone,
// danlang's own cases (its tests/grid/looks.dl) and where the two could differ.  What danlang's looks.dl makes of each is
// looks-expect.txt, by make.js.  random(seed, n): more, for make.js --random
'use strict';
const bad = ['text: loud', 'kind: sideways', 'space: x', 'space: 1 2 3', 'space: -1', 'pad: 1.5', 'edge: thick', 'rule: ab', 'width: 0', 'width: 2/0', 'width: -3',
  'align: justify', 'lines: long', 'flow: over', 'share: 1 x', 'share: 0 1', 'columns: 0', 'gap: -1', 'size: 12', 'ink: a b', 'ink: #12', 'ink: 256', 'space: 21', 'pad: 1 21',
  'text: ', 'text: ""', 'edge: bar red x', 'edge: bar #12', 'width: 1/2/3', 'width: 3/2', 'width: 1/', 'width: /2', 'width: 12345', 'marks: ""', 'marks: 123456789', 'marks: "a\nb"',
  'rule: ""', 'rule: " "', 'ink: ""', 'ink: -a', 'ink: 1a', 'ink: #12345g', 'share: ""', 'share: "1\n2"', 'kind: ""', 'text: "bold\titalic"', 'paper: 00001', 'gap: 10000'];
const good = ['text: bold underline', 'text: plain', 'kind: none', 'space: 1', 'space: 1 0', 'pad: 0 2', 'edge: line', 'edge: bar alarm', 'edge: double #102030', 'rule: =', 'width: 40',
  'width: 1/2', 'align: centre', 'lines: kept', 'flow: across', 'share: 2 1', 'columns: 3', 'gap: 0', 'ink: bright-red', 'paper: 200', 'ink: #a0b0c0', 'ink: leaf', 'marks: number',
  'text: Strike  PLAIN bold bold', 'pad: 3', 'space: " 20  0 "', 'edge: NONE', 'edge: Bar DEFAULT', 'width: 9999', 'width: 0012/12', 'marks: "* "', 'marks: NONE', 'marks: "\xb7\x02 12345"',
  'rule: \xb7', 'ink: DEFAULT', 'ink: 007', 'ink: Leaf-2', 'share: 1 2 3 4 5 6 7 8 9999', 'gap: 9999', 'ink: ink', 'columns: 0003'];
const cases = ['', ...bad.map(p => '~look(name: x, ink: red, text: bold, space: 3, ' + p + ')'), ...good.map(p => '~look(name: x, ' + p + ')'),
  '~look(name: x, like: quote, text: bold)', '~look(name: b, ink: red)', '~look(name: h1, like: h1, ink: red)', '~look(name: x, like: b)~look(name: b, ink: red)',
  '~look(name: x, like: nosuch, ink: red)', '~look(name: X, Ink: RED)', '~look(name: c, flow: across, gap: 3)~look(name: c, when: narrow, flow: down)~look(name: c, when: pressed, gap: 1)',
  '~look(name: c, when: pressed, gap: 1)~look(name: c, gap: 2)', '~look(name: c, when: pressed, ink: red)~look(name: c, when: narrow, ink: blue)', '~look(name: c, when: raining, ink: red)',
  '~look(name: c, when: "", ink: red)', '~look(name: c, when, ink: red)', '~look(name: x, like: link)', '~look(name: x, like: link)~look(name: x, when: chosen, ink: red)', '~look(name: link, like: link, paper: 3)',
  '~look(name: link, like: b)', '~look(name: x, when: chosen, like: b, ink: red)~look(name: y-1, like: x)~look(name: x)', '~look(name: x, name: c, text: bold)', '~look(name: x, ink: red, ink: blue, ink: a b)',
  '~look(name: x, when: chosen, ink: red, gap: 1)~look(name: x, when: chosen, ink: blue)', '~look(ink: red)', '~look(name: "", ink: red)', '~look(name: a b, ink: red)', '~look(like: b)', '~look()', '~look(name: x, like: "", ink: red)',
  '~palette(accent: bright-cyan, leaf: "#2e8b57", red: blue, twice: leaf, loop: pool, pool: loop)', '~look(name: x, ink: alarm)~palette(alarm: green)', '~palette(ink: 200, accent: 255, leaf: 16, x: #080808, twice: #0a0500)',
  '~palette(leaf: a, a: b, b: c, c: d, d: e, e: f, f: red)', '~palette(leaf: a, a: b, b: c, c: d, d: e, e: f, f: g, g: red)', '~palette(leaf: x)~palette(x: 3)~palette(leaf: a b)', '~palette(default: red, ink: DEFAULT, leaf: "")',
  '~palette(leaf: #ffffff, loop: #7f7f7f, twice: #808080, x: #767676, accent: #5f5f87, alarm: #af0000)', '~palette(leaf: 232, loop: 244, twice: 196, x: 102, accent: 8, alarm: 93)',
  '~idml{~metadata{~look(name: x, ink: red)~looks(surf: house.idml)~looks(surf: b.idml)}~document{~look(name: x, ink: blue)~p{~looks(surf: no.idml)}}}',
  '~idml{~document{~look(name: x, ink: blue)~p{~looks(surf: a:b)~looks()~looks(surf: "")~q{~look(name: c, ink: 1){~look(name: b)~looks(surf: in)}}}}}',
  '~metadata{~list{~metadata{~look(name: x, when: chosen, ink: 4)~look(name: x, like: b)~looks(surf: z)}}~look(name: x, text: dim)}~metadata{~look(name: c, text: dim)}', '~metadata{}~look(name: x, ink: red)~looks(surf: a)',
  '~p{' + 'word '.repeat(4000) + '}~look(name: x, ink: red)' + '~look(name: c, marks: "* ")'.repeat(700) + '~look(name: y-1, like: list)~looks(surf: end)', '~metadata{' + '~look(name: x, like: link)~look(name: link, like: x)'.repeat(300) + '}',
  // More than there's room for: what's before it stays
  '~look(name: x, ink: leaf)~look(name: x, when: chosen, gap: 3)~palette(leaf: 4)' + Array.from({ length: 300 }, (_, i) => `~look(name: n${i}, ink: c${i}, share: ${i + 1} 2)~palette(p${i}: 7)`).join('')];

function random(seed, n) {
  let r = seed >>> 0 || 1;
  const rnd = k => { r ^= r << 13; r >>>= 0; r ^= r >>> 17; r ^= r << 5; r >>>= 0; return r % k; }, pick = l => l[rnd(l.length)];
  const names = ['b', 'h1', 'link', 'list', 'steps', 'quote', 'table', 'x', 'y-1', 'c', 'input', 'code', 'X', 'nosuch'], states = ['narrow', 'plain', 'visited', 'chosen', 'pressed', 'Pressed', 'late'];
  const pal = ['ink', 'accent', 'alarm', 'leaf', 'loop', 'twice', 'x', 'red', 'default'];
  const hex = () => '#' + Array.from({ length: 6 }, () => '0123456789abcdefABCDEF'[rnd(22)]).join(''), colour = () => pick([() => pick(pal), hex, hex, () => '' + rnd(270), () => 'bright-blue', () => 'a b'])();
  const prop = () => rnd(3) ? pick(good) : rnd(3) ? pick(['ink', 'paper']) + ': ' + colour() : pick(bad);
  const look = () => '~look(' + ['name: ' + pick(names), ...(rnd(3) ? [] : ['like: ' + pick(names)]), ...(rnd(3) ? [] : ['when: ' + pick(states)]), ...Array.from({ length: rnd(5) }, prop)].sort(() => rnd(3) - 1).join(', ') + ')';
  const palette = () => '~palette(' + Array.from({ length: 1 + rnd(5) }, () => pick(pal) + ': ' + colour()).join(', ') + ')';
  return Array.from({ length: n }, () => (rnd(4) ? '~metadata{' : '~q{') + Array.from({ length: 1 + rnd(12) }, () => rnd(3) ? look() : rnd(4) ? palette() : pick(['~looks(surf: a)', '~metadata{', 'text }', '~p{x}'])).join('') + '}'.repeat(12));
}
// looks-expect.txt has a . for a line that's the first document's in the same place: them all again
function whole(text) {
  const docs = text.replace(/\r/g, '').split(/^(?=== )/m).filter(d => d), first = docs[0].split('\n');
  return docs.map((d, k) => k ? d.split('\n').map((l, i) => l === '.' ? first[i] : l).join('\n') : d);
}
function short(text) {
  const docs = text.split(/^(?=== )/m).filter(d => d), first = docs[0].split('\n');
  return docs.map((d, k) => k ? d.split('\n').map((l, i) => l && l === first[i] ? '.' : l).join('\n') : d).join('');
}
module.exports = { cases, random, whole, short };
