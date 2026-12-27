// ****************************************************************************
// cases.js - the documents the IDML reader's test reads (tests.js's idml; lib/idml/read.inc): danlang's own
// (its tests/grid/idml.dl), what's wrong in every way, and where the reader could go astray (a chunk's end, a bank's).
// What danlang's idml-read makes of each is expect.txt, by make.js.  random(seed, n): more, for make.js --random.
'use strict';
const D = 'a ~b{bold} word';
const doc = `~idml(lang: en){
  ~metadata{
    ~title{It's IDML, Jim}
  }
  ~document{
    ~h1{Hello, World!}
    ~p{Using IDML, we can ~link(surf:grid!cern.ch/hello.idml){link} to others}

    Loose text here
    on two lines.

    ~img(surf:grid!cern.ch/images/test.jpg){Test Image}
    ~form(method: SUBMIT, id: main-form){
      ~input(type: text){What's your name?}
      ~input(type: button, action: submit){Go!}
    }
  }
}
`;
const cases = ['', 'Hello', 'One\ntwo\n\nthree\n', '\n\n  One\n  \n\t\nTwo  \n\n', 'One\r\n\r\nTwo',
  'f{x} = {a < b} > c, about ~5 km, ~/bin, ~user and a } or { alone', '~h1{Hello, World!}', '~H1{It\'s}', '~hr()', '~h1{}',
  '~h1(id: top){Hi}', D, '~h1{Title}\nText\n~h2{More}', '~p{One\n\ntwo ~i{three ~b{four}}}',
  '~x(type=text/hylang, Id : main-form,on){}', '~link(surf:grid!cern.ch/hello.idml){link}',
  '~link(surf: grid!localhost:4743/a?b=c#d){x}', '~x(a: "1, (2)", b: " q\\"\\\\ "){}', '~hr( )',
  '~b{a ~} ~{ ~~x{y}}', '~pre{if (x) { y(); }}', '~code{ (print "}" \\} """}""") ; }\n (fn {x} {~{a b} x}) }',
  '~code(type: text/hylang){(a "\\"}" \\\\ )}', doc, '~table{\n ~row{ ~head{N} ~cell{1} }\n}',
  '~steps{ ~item{a} }~metadata{ ~look(name: x)~palette(a: red) ~looks(surf: y) }', 'a~br()b',
  // Wrong
  'a\nb ~p{c\nd', '~code{(a "}', '\n~p(a: b', '~p(a: "b){}', '~p(a b: c){}', '~p(', '~p(a', '~p(a:', '~p(a: "b"', '~p(a: "b" ',
  '~p(a: "b" c){}', '~p(,){}', '~p(a,){}', '~p(: b){}', '~p(:){}', '~p(a::b){}', '~p(a:=b){}', '~p(=)x', '~p(a=1,=){}', '~list{~item{a', '~zork{a ~b{c',
  '~code{', '~code{\\', '~code{;x', '~code{"\\', '~code{"""a""', '~code{a\n{b}', '~code(a: b){', '~p(a\nb: c){}', '~P(A\\: c){}',
  // Text
  '~', '~~', '~{', '~}', 'a ~', '~a', '~a b', '~1(x)', '~-a{x}', '~a-1(x: y)', '~1a{b}', '~~b{x}', '}', '}}a{', '{', '~b{{}}', '~b{{a}{b}}', '~b{}}',
  'a\n', ' a', 'a \n b ', 'a \n\n b ', 'a\n \t \n\n\nb\n', 'a ~b{x} ', ' ~b{x} \n ~i{y} ', '~b{x}\n\n~i{y}', '~b{x} \n~i{y}\n ', '~b{x}  \n  \n  y',
  '~hr() a ~hr()  ~hr()', 'a\n~hr()\nb', 'a \n\n~b{x}', '\r', 'a\r', '\ra', 'a\rb', 'a\r\r\nb', 'a \r \nb', 'a\n\r\nb', 'a\n\r\n', 'a\n\v\nb', '\v~b{x}',
  '\v \n\n\f', 'a\n\f', 'a \v ', '~b{ x }', '~b{\n\n}', '~p{ ~hr() }', '~quote{a\n\nb ~b{c} d\n\n~b{e}\n}', '~item{a\n\nb}', '~form{~quote{x}}', '~b{~quote{x\n\ny}}',
  '\0', 'a\0b', '\x01\x02\x03 \x07\x08', '~b{\x02}', '~code{\x05}', '~x(a: \x04b)', 'caf\xe9 \xff\x80', '~\xe9{x}', '~p(\xe9: x)',
  '\n\n\r\r\n\x03 ~br()', '\n\r\nb', '\r\nb', '\r\r\nb', '\n\v\n', '~hr()\r\r\nb', '\n~hr()\v\nb', 'a\n\n\v\nb', '\n\v~b{x}', '\n\v\n~b{x}', ' \n \f \n\f b',
  // Attributes
  '~x(a: "")', '~x(a: "" )', '~x(a: """b"c""")', '~x(a: """b\\"""")', '~x(a: """b\\\\""")', '~x(a: """"""")', '~x(a: """b""',
  '~x(a: "b\\c\\"d\\\\")', '~x( a :  b c  , d = e )', '~x(a: \n b\n)', '~x(a: \r"b")', '~x(a: b"c")', '~x(a, a: 1, A: 2){}', '~x(a: b=c:d)', '~x(a:,b:)', '~x(a: "b"\n,\nc: d)',
  '~X-Y(A-1: Z){q}', '~x(a: ~b{c})', '~x()y', '~x() {y}', '~x(a:b){y}', '~code(a){}', '~code()x', '~code{""}', '~code{"""}"""}', '~code{""""""}',
  // Long
  'a'.repeat(5000), ('word '.repeat(12) + '\n').repeat(60), ' '.repeat(3000) + 'x' + ' '.repeat(3000) + '\n', '\r\n'.repeat(1500) + 'x', '~b{'.repeat(60) + 'x' + '}'.repeat(60),
  '~x(' + 'a: b, '.repeat(400) + 'c: d)', '~x(a: "' + 'q\\"'.repeat(1000) + '")', '~code{' + '(a "}" {b}) ; }\n'.repeat(400) + '}', '{'.repeat(700) + '}'.repeat(701),
  ('~p{x ~b{y}}\n').repeat(1100), 'x'.repeat(2047) + '~b{y}', 'x'.repeat(2046) + '\r\ny', 'x'.repeat(2047) + '\r\ny', 'x'.repeat(2048) + '\r', 'x'.repeat(8180) + ' \n \n~b{y} z',
  ('~quote{a \n\n b}  ').repeat(500)];

function random(seed, n) {
  let r = seed >>> 0 || 1;
  const rnd = k => { r ^= r << 13; r >>>= 0; r ^= r >>> 17; r ^= r << 5; r >>>= 0; return r % k; };
  const bits = ['a', 'word', ' ', '  ', '\n', '\n\n', '\r\n', '\t', '\r', '\v', '{', '}', '}', '}', '~', '~~', '~{', '~}', '"', '"""', '\\', ';', ',', ':', '=', '(', ')',
    '~b{', '~i{', '~p{', '~quote{', '~list{', '~item{', '~code{', '~hr()', '~x(a: b)', '~X(a="q", b){', '~form(', '~h1{', '~br()', 'id: x', '\x03', '\xe9', '-', '5'];
  return Array.from({ length: n }, () => Array.from({ length: 1 + rnd(30) }, () => bits[rnd(bits.length)]).join('') + (rnd(3) ? '}'.repeat(rnd(5)) : ''));
}
module.exports = { cases, random };
