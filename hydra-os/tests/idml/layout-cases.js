// ****************************************************************************
// layout-cases.js - the documents the layout's test reads (tests.js's layout; lib/idml/layout.inc): danlang's own cases (its
// tests/grid/layout.dl) and where the two could differ.  What danlang's layout.dl makes of each is layout-expect.txt, by
// make.js.  random(seed, n): more, for make.js --random
'use strict';
const as = (looks, body) => '~idml{~metadata{' + looks + '}~document{' + body + '}}';
const x = (props, body = '~x{b}') => as('~look(name: x, kind: block, ' + props + ')', body);
const long = 'the quick brown fox jumps over the lazy dog and runs on and on through the woods to its home';
const cols = '~look(name: c, kind: block, flow: across, gap: 2)', k = '~look(name: k, kind: block)';
const cases = ['', 'one two three four', 'a\n\nb', 'a~b{b}c d', 'a  ~b{ b }  c', 'abcdefghijklmnopqrstuvwxyz0123456789 ij', 'a~br()b', '~nosuch{shown}', '~p{}~p{a}', long, long + '\n\n' + long,
  // The first looks' blocks
  '~h1{Head}text~h3{Three}', '~h1{}~h2{Two ~i{it}}~h4{4}~h5{5}~h6{6}', '~pre{ a  b\n  c}', '~pre{}', '~pre{\n}', '~pre{' + long + '\n\n' + long + '}', '~code{(fn {x} {x})\n  y}', '~quote{one two}', '~quote{a\n\nb}',
  '~quote{' + long + '}', '~list{~item{a b c}~item{d}}', '~list{~item{' + long + '}~item{d}}', '~steps{' + '~item{x}'.repeat(10) + '}', '~steps{' + '~item{x}'.repeat(9) + '~item{}~item{y}}',
  '~list{~item{a ~list{~item{b}}}}', '~list{~item{a~list{~item{b}~item{c}}d}~item{e}}', '~steps{~item{~p{a}~steps{~item{b}}}~item{~quote{c~list{~item{d}}}~list{~item{e}}~h3{f}}}', 'a~list{~item{b}~list{~item{c}}}d',
  '~list{~item{a~table{~row{~cell{b~list{~item{c}}}}}}}', as('~look(name: list, kind: block, space: 3 1, marks: "* ")~look(name: o, kind: block, flow: across, space: 1)', '~list{~item{a~list{~item{b}}~o{~list{~item{c}}~p{d}}~o{~list{~item{e}}}}}f'),
  as('~look(name: list, kind: block, space: 1, marks: none)', '~list{~item{a~list{~item{b}}}}'), as('~look(name: x, kind: block, space: 2, marks: "- ")', '~x{a~x{b}~hr()~list{~item{c}}}'), 'a~hr()b', '~hr()~hr()', '~metadata{a}b', '~form{a}',
  // Tables
  '~table{~row{~head{Name}~head{N}}~row{~cell{a}~cell{10}}}', '~table{~row{~cell{aaa bbb}~cell{c}}}', '~table{~row{~cell{a}}~row{~cell{b}~cell{c}}}', '~table{~row{~cell{' + long + '}~cell{' + long + '}~cell{x}}~row{~cell{1}}}',
  '~table{}', '~table{~row{}}', '~table{text ~row{~cell{a}}}', '~table{~row{text}~hr()~row{~cell{a}}}', '~table{' + '~row{' + '~cell{ab}'.repeat(30) + '}' + '}',
  '~table{~row{~cell{'.repeat(14) + 'x' + '}}}'.repeat(14), '~table{~row{~cell{a~table{~row{~cell{b c}~cell{d}}}}~cell{e}}~row{~cell{f}}}', '~table{~row{~cell{~list{~item{a}~item{b c}}}~cell{~pre{a\nbcd}}~cell{~quote{q}}~cell{~hr()}}}',
  as('~look(name: cell, kind: block, pad: 0 1)~look(name: row, kind: block, edge: line)', '~table{~row{~cell{a}~cell{b}}~row{~cell{cc}}}'), as('~look(name: head, kind: block, edge: line)~look(name: cell, kind: block, edge: bar, paper: 4, pad: 1)', '~table{~row{~head{a}~cell{b}}~row{~cell{cc}~head{}}}'),
  as('~look(name: table, kind: block, flow: table, gap: 0, edge: double)', '~table{~row{~cell{a}~cell{b}}}'), as('~look(name: cell, kind: block, align: right)', '~table{~row{~cell{long one}~cell{b}}~row{~cell{a}~cell{b}}}'),
  // Space, pad, edge, rule, width, align
  as('~look(name: x, kind: block, space: 2)', 'a~x{b}c'), x('space: 0 2'), as('~look(name: x, kind: block, space: 2)~look(name: y, kind: block, space: 3)', '~x{b}~y{c}~x{}~y{}~x{d}'),
  ...['edge: line', 'edge: double red', 'edge: bar', 'edge: none', 'edge: line, pad: 1', 'edge: line, width: 4', 'edge: line, width: 1/2', 'align: right', 'align: centre', 'edge: bar, pad: 1, paper: 3', 'pad: 1', 'pad: 1, edge: bar',
    'paper: blue', 'paper: blue, pad: 1', 'paper: blue, edge: line, pad: 0 3, space: 1 2', 'width: 9999', 'width: 1', 'width: 1, edge: line', 'width: 2/3, align: right, paper: 1', 'lines: kept, align: right', 'lines: kept', 'rule: =',
    'rule: -, align: centre, pad: 0 2', 'space: 20 20', 'pad: 20', 'pad: 0 9, edge: line, space: 1 3', 'marks: "- "', 'marks: number', 'text: bold, ink: 7, edge: line, paper: 3', 'space: 9999, pad: 9999'].flatMap(p => [x(p), x(p, 'a~x{' + long + ' ~b{bold}}~x{}c')]),
  as('~look(name: h1, kind: block, align: right, rule: -)', '~h1{ab}'), x('lines: kept', '~x{a  b\n\n c}'), x('lines: kept', '~x{a  b\n\n c  \n \n}~x{}'), as('~look(name: x, kind: none)', 'a ~x{b}c'), x('marks: "- "', '~x{a\n\nb}'),
  x('align: centre', '~x{a~p{b}~h4{c}}'), x('edge: line', '~x{~x{~x{~x{~x{~x{' + long + '}}}}}}'),
  // An element the reader didn't know for a block, and a paragraph with a block in it
  as('~look(name: x, like: quote)', 'one ~x{two\n\nthree} four'), as('~look(name: b, kind: block)', 'one ~b{two} three'), x('gap: 1', '~x{ one\ntwo ~b{t} \n \n\n ~i{three}\n~h2{four}\n ~x{five} six \n}'),
  x('gap: 1', '~p(id: a){one ~p{two ~x{three} four ~x{}} five ~hr() six}'), x('gap: 1', '~x{one ~x{two ~x{three}\n\nfour} five}'), x('gap: 1', '~x{\n\n}~x{~x{}}~x{ ~x{a} }'), x('gap: 1', '~item{a~x{b}c}~h1{a~x{b}c}~b{a~x{b}c}'),
  as('~look(name: x, kind: block)~look(name: p, kind: block, lines: kept, space: 1)', '~x{ one  two\n three \n \n  four  \n~h2{x} five }a  b\nc'), as('~look(name: x, kind: block)~look(name: quote, kind: inline)', '~x{one ~quote{two} ~quote{three} four}a~quote{b}'),
  '~idml{~document{~p{a ~quote{b ~p{c ~hr() d}} e}}}', '~p{ ~hr() }', '~p{~p{~p{~p{~p{~p{a~hr()b}}}}}}',
  // Flow
  ...['~c{~p{one}~p{two}}', '~c{~p{one}}', '~c{}', '~c{one\n\n~p{' + long + '}~h1{three}}', 'a~c{~p{}~p{two}}~c{~p{}}b', '~c{' + '~p{x}'.repeat(5) + '}'].map(b => as(cols, b)), as('~look(name: c, kind: block, flow: across, share: 2 1, gap: 0)', '~c{~p{' + long + '}~p{b}}'),
  as(cols + '~look(name: c, when: narrow, flow: down)', '~c{~p{one}~p{two}}'), as('~look(name: g, kind: block, flow: grid, columns: 2, gap: 0)' + k, '~g{~k{a}~k{b}~k{c}}'), as('~look(name: g, kind: block, flow: grid, gap: 3)' + k, 'a~g{~k{a}~h1{b}~hr()~k{c}~quote{' + long + '}}b'),
  as('~look(name: g, kind: block, flow: grid, columns: 3, share: 9999 9998 9000, gap: 1, edge: line, paper: 3)' + k, '~g{' + '~k{a}'.repeat(7) + '}'), as('~look(name: g, kind: block, flow: grid, columns: 9999, gap: 9999)' + k, '~g{~k{a}~k{b}}'),
  as('~look(name: g, kind: block, flow: grid, columns: 1)' + k, '~g{~k{a}~k{b}}'), as(cols + '~look(name: d, kind: block, flow: grid, gap: 0, edge: line)', '~c{~d{~p{a}~p{b}~p{c}~p{d}}~d{x ~d{y} z}}'), as('~look(name: list, kind: block, flow: across, gap: 1, marks: "* ")', '~list{~item{a}~item{b}}~table{~row{~cell{~list{~item{a}~item{b}}}}}'),
  // Styles
  '~b{one ~u{two}} ~u{one ~b{two}} ~dim{d}~i{i}~blink{k}~rev{r}~hide{h}~s{s}', as('~look(name: x, text: plain)~look(name: y, text: plain italic)', '~b{one ~x{two} ~y{three}}'), as('~look(name: x, ink: red)~look(name: y, paper: #102030)', '~x{one ~b{two ~y{three}}}'),
  x('paper: blue', '~x{one ~b{two}}'), '~b{}~i{} a ~b{ } b~u{ c}', 'a~b{b}~i{c}~u{d} e', '~link(surf: /b){a b}', '~b{abcdefghijklmnopqrstu}~i{vwxyzabcdefghijklmnopqrstu}~u{vwxyzabcdefgh}',
  // What can be acted on, and where ids are
  '~h1(id: a){Top}~p{a ~link(id: b, surf: /b){b}}~form{~input(name: c, value: Dan){Name}~input(type: check, name: d){Big}~input(type: button, id: e){OK}~input(type: hidden, name: f)}~p(id: f){end}', '~p{~link(surf: /b, id: a){a} ~link(surf: /c, id: b){z}~link(surf: /v){v}}',
  as('~look(name: x, text: hidden)~look(name: x, when: pressed, text: plain)~look(name: x, when: plain, ink: red)', '~x(id: b){word} ~x{two} ~x(id: a){w}'), x('gap: 1', '~x(id: a){b}') + '~look(name: x, when: pressed, kind: none)',
  as('~look(name: x, kind: block, edge: line)~look(name: x, when: pressed, gap: 1)', '~x(id: b){word\n\ntwo}~x{}~x{three~hr()}'), as('~look(name: x, kind: block, rule: =)~look(name: x, when: pressed, kind: inline)~look(name: x, when: chosen, text: reverse)', 'a~x(id: b){word}~x(id: a){z}'),
  '~table{~row(id: a){~cell{~link(id: b, surf: /){x}}~cell{~link(id: c, surf: /){y}}}}', '~span(id: a){}b ~span(id: b){}', '~span(id: a){}', '~p(id: a){}~p(id: b){x ~br() ~span(id: c){}}', long + ' ~span(id: a){}~b(id: b){x} ' + long + '~span(id: c){}',
  '~b(id: A){x}~link(id: F){y}', '~quote(id: a){~list(id: b){~item(id: c){~link(id: d){x}}}}', '~link(id: ""){x}~input(name: ""){y}~input(id: "", name: a){z}~b(id: ""){w}', 'a ~input(){}~input(type: text, value: "a  b\nc"){}~input(type: check, value: NIL){ }~input(type: check, value: x){ A  b }~input(type: Button){x}~input(type: button){}',
  '~p{Say ~input(name: a, value: "' + long + '"){it now} ~input(type: button, name: b){Go on} ~input(type: hidden, name: c){no}.}', '~h2{~input(name: a){x}}~item{~input(name: b){y}}', x('edge: line', '~x{~input(name: a){x}~input(type: button){y}}~input(name: b)'), as('~look(name: input, kind: block, pad: 1, space: 1, edge: line, paper: 2, rule: =)', '~form{~input(name: a){x}~input(name: b){y}}'),
  '~pre{a ~link(surf: x){b\nc} ~input(value: "x y"){q r}}', '~link(surf: a){one ~link(surf: b){two} three}', '~p{' + '~link(surf: a){a} '.repeat(60) + '}', '~p{' + Array.from({ length: 30 }, (_, i) => '~link(id: n' + i + '){x}').join('') + ' ~link(id: n3){again}}',
  // Characters
  'caf\xc3\xa9 \xe2\x80\x9cq\xe2\x80\x9d \xe2\x80\xa6 \xe2\x82\xac5 \xe2\x86\x92 \xe4\xb8\xad \xf0\x9f\x98\x80 \xef\xbb\xbfx', 'a\x01b\x03c\x1bd\te\x7ff\x85g\xa0h', '\xe9 \xc3 \xc3a \xe2\x80 \xe2\x80a \xff\xfe \xc2\x80 \xc2\xa0x \xf4\x8f\xbf\xbf \xe0\x80\x80z', '~b{caf\xc3}\xa9', '~input(value: "caf\xc3\xa9 \xe2\x80\xa6 \xe9"){\xe2\x80\x94}',
  // Long, deep
  '~quote{'.repeat(8) + 'abc def' + '}'.repeat(8), '~quote{'.repeat(30) + 'abc' + '}'.repeat(30), '~b{'.repeat(60) + 'x' + '}'.repeat(60), ('~p{' + long + '}').repeat(60), 'x'.repeat(3000), ('~h2{H}~list{~item{' + long + '}~item{~b{x} ~link(surf: y){z}}}').repeat(30), ('word ~b{x}\n').repeat(900),
  as('~look(name: x, kind: block, edge: line red, paper: 4)', '~x{' + 'a ~u{b}\n\n'.repeat(80) + '}')];

function random(seed, n) {
  let r = seed >>> 0 || 1;
  const rnd = k => { r ^= r << 13; r >>>= 0; r ^= r >>> 17; r ^= r << 5; r >>>= 0; return r % k; }, pick = l => l[rnd(l.length)], some = (m, f) => Array.from({ length: rnd(m + 1) }, f);
  const props = ['space: 1', 'space: 2', 'space: 0 2', 'space: 1 1', 'pad: 1', 'pad: 0 1', 'pad: 2 0', 'edge: line', 'edge: bar', 'edge: double red', 'edge: none', 'edge: bar quiet', 'paper: 4', 'paper: leaf', 'ink: 3', 'ink: accent', 'text: bold', 'text: plain',
    'text: plain underline', 'rule: =', 'width: 12', 'width: 1/2', 'width: 30', 'align: right', 'align: centre', 'align: left', 'lines: kept', 'marks: "* "', 'marks: number', 'marks: none', 'flow: across', 'flow: grid', 'flow: table', 'flow: down', 'share: 2 1', 'columns: 3', 'gap: 0', 'gap: 2'];
  const own = ['x', 'y', 'z', 'k'], blocks = ['quote', 'list', 'steps', 'item', 'form', 'table', 'row', 'cell', 'head', 'h1', 'h3', 'p', 'pre'];
  return Array.from({ length: n }, () => {
    let ids = 0;
    const id = () => rnd(6) || ids >= 6 ? '' : 'id: ' + 'abcdef'[ids++];
    const look = name => '~look(' + ['name: ' + name, ...(own.includes(name) ? ['kind: ' + pick(['block', 'block', 'block', 'inline', 'none'])] : []), ...some(4, () => pick(props))].join(', ') + ')';
    const when = () => '~look(' + ['name: ' + pick([...own, 'link', 'input']), 'when: ' + pick(['narrow', 'plain', 'visited', 'chosen', 'pressed', 'pressed']), pick(props), ...(rnd(4) ? [] : ['kind: ' + pick(['block', 'inline', 'none'])])].join(', ') + ')';
    const words = () => Array.from({ length: 1 + rnd(7) }, () => pick(['a', 'be', 'word', 'longer', 'of', 'x', 'extraordinarily', 'the'])).join(pick([' ', ' ', '  ', '\n']));
    const text = () => pick(['', ' ', '\n']) + words() + pick(['', ' ', '\n', '\n\n']);
    const inline = d => pick([() => '~b(' + id() + '){' + inside(d) + '}', () => '~i{' + inside(d) + '}', () => '~link(' + [id() || 'surf: b', 'surf: ' + pick(['/v', '/w'])].join(', ') + '){' + words() + '}', () => '~br()', () => '~span(' + id() + '){' + pick(['', words()]) + '}', input])();
    const input = () => '~input(' + ['type: ' + pick(['text', 'check', 'button', 'hidden']), 'value: ' + pick(['', 'on', 'two words'])].join(', ') + '){' + pick(['', ' ', words()]) + '}';
    const block = d => pick([() => { const name = pick([...own, ...own, ...blocks]); return '~' + name + '(' + id() + '){' + inside(d) + '}'; }, () => '~hr()', () => '~list{' + some(3, () => '~item{' + inside(d) + '}').join('') + '}',
      () => '~table{' + some(3, () => '~row{' + some(3, () => '~cell{' + inside(d) + '}').join('') + '}').join('') + '}', input])();
    const inside = d => d <= 0 ? words() : some(4, () => pick([text, text, () => inline(d - 1), () => block(d - 1)])()).join('');
    return as([...own.map(look), ...some(3, () => look(pick(blocks.filter(b => b !== 'p')))), ...some(3, when), '~palette(leaf: 2)'].join(''), Array.from({ length: 1 + rnd(4) }, () => pick([text, () => block(3), () => block(4)])()).join(''));
  });
}
// layout-expect.txt has a . for a line that's its document's first layout's in the same place: them all again
const views = (doc, f) => { let first; return doc.split(/^(?=- )/m).map((v, k) => { const l = v.split('\n'); if (k === 1) first = l; return k > 1 ? l.map((x, i) => i ? f(x, first[i]) : x).join('\n') : v; }).join(''); };
const docs = text => text.replace(/\r/g, '').split(/^(?=== )/m).filter(d => d);
const short = text => docs(text).map(d => views(d, (x, was) => x && x === was ? '.' : x)).join('');
const whole = text => docs(text).map(d => views(d, (x, was) => x === '.' ? was : x));
module.exports = { cases, random, whole, short };
