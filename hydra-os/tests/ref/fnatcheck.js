#!/usr/bin/env node
// ****************************************************************************
// fnatcheck.js - HyForth's native code library (native.fl: lib native) against the core's code, case by case: each
// case a colon definition's body (byte and address sequences: literals, constants, values and variables, + - and or
// xor, shifts, @ c@ ! c! +!, a table and an index, a pointer and an offset, the tests as values and with IF, UNTIL
// and WHILE, loops' I, short moves (a count of 1 to 128; and 129, the core's), overlapping ones too, and mixes of
// them with words the library doesn't know), compiled twice, a<k> with the library and b<k> with `false optimizing`
// (each word as it is), each run from the same state over edge values of its arguments (0, 1, $7F, $80, $FF, $100,
// $7FFF, $8000, $FFFF, -5; an index 0 to 63, a shift 0 to 15, a byte), and the two results compared: the stack and
// the memory they may change (a 384-byte table, variables, values). A difference prints FAIL, the case, its arguments
// and the two hashes; the end, DONE, the failures and the runs.
//
// Usage: node tests/ref/fnatcheck.js [OUT]      (the program, as the fnative test runs it: OUT, default stdout)
// As a module: program({ banks, every, from }) gives back { text, runs }: the program (code banks off: banks false;
// every Nth case from case from), the runs it makes
'use strict';
const fs = require('fs');

// [signature, body]: an argument each (n any value, i an index 0-63, s a shift count 0-15, b a byte)
const CASES = [
  ['', '5 7 +'], ['', '$FFFF 1 +'], ['', 'k1 k2 -'], ['', 'xv va @ +'], ['', 'xv 2* xv +'], ['', 'va @ vb @ and'],
  ['', 'va @ vb @ or xv xor'], ['', 'tb c@ tb 1+ c@ +'], ['', '$8000 2/'], ['', '0 invert'], ['nn', '+'],
  ['nn', '-'], ['nn', 'and'], ['nn', 'or'], ['nn', 'xor'], ['n', '5 +'], ['n', '5 -'], ['n', '$FF and'],
  ['n', '$FF00 and'], ['n', '$80 or'], ['n', '-1 xor'], ['n', '1 swap -'], ['n', 'va @ +'], ['n', 'va @ swap -'],
  ['n', 'xv -'], ['n', 'xv swap -'], ['n', 'tb c@ +'], ['n', '1+'], ['n', '1-'], ['n', 'cell+'], ['n', 'char+'],
  ['n', 'invert'], ['nn', '+ 1+ invert'], ['nnn', '+ -'], ['nnn', '- +'], ['nnn', 'and or'], ['nnn', 'xor xor'],
  ['nn', 'over + +'], ['nn', 'dup + +'], ['nn', 'over over + -'], ['nn', 'swap -'], ['nn', 'drop 1+'],
  ['nn', '1+ swap 1- -'], ['nnn', 'rot + +'], ['nn', '>r 3 + r> -'], ['n', 'dup dup + +'],
  ['n', 'dup 1+ swap 1- xor'], ['n', '2*'], ['n', 'cells'], ['n', '2/'], ['n', '2* 2*'], ['n', '2/ 2/'],
  ['ns', 'lshift'], ['ns', 'rshift'], ['n', '3 lshift'], ['n', '8 lshift'], ['n', '8 rshift'], ['n', '7 rshift'],
  ['n', '1 rshift'], ['n', '15 lshift'], ['n', '4 rshift 3 lshift'], ['ns', 'va @ swap lshift'],
  ['n', '$FF and 3 lshift'], ['n', '1+ 2*'], ['', 'va @'], ['', 'va c@'], ['i', 'tb + c@'], ['i', 'tb + @'],
  ['i', 'cells tb + @'], ['i', 'tb swap + c@'], ['i', 'tb + 1+ c@'], ['i', 'tb + 3 + c@'], ['i', 'tb + 3 + @'],
  ['i', 'dup tb + c@ swap tb2 + c@ +'], ['i', 'xp + c@'], ['i', 'xp swap + c@'], ['i', 'xp + @'], ['', 'xp @'],
  ['', 'xp c@ xp 1+ c@ -'], ['i', 'tb + c@ tb +'], ['i', 'tb + c@ tb + c@'], ['i', 'tb + c@ cells tb2 + @'],
  ['', 'xi tb + c@'], ['', 'xi tb + c@ xi tb2 + c@ xor'], ['i', '2* tb + @'], ['i', 'tb + @ 1+'],
  ['i', 'tb + dup c@ swap 1+ c@ 8 lshift or'], ['b', 'tb + c@'], ['', 'tb @ tb2 @ +'], ['i', 'tb + c@ $10 and'],
  ['ii', 'tb + + c@'], ['ii', '+ tb + c@'], ['ii', 'tb + swap tb2 + c@ swap c@ -'], ['n', 'va !'], ['n', 'va c!'],
  ['n', 'va +!'], ['', '1 va +!'], ['', '-1 va +!'], ['', '$100 va +!'], ['n', 'tb !'], ['ni', 'tb + c!'],
  ['ni', 'tb + !'], ['ni', 'cells tb + !'], ['ni', 'tb + +!'], ['i', 'tb + c@ 1+ tb2 c!'],
  ['i', 'dup tb + c@ swap tb2 + c!'], ['i', 'tb + dup c@ 3 + swap c!'], ['i', 'tb + c@ va !'], ['n', 'xp !'],
  ['ni', 'xp + c!'], ['ni', 'xp swap + c!'], ['n', 'va @ + va !'], ['n', 'dup va ! vb !'], ['n', 'xi tb + c!'],
  ['i', 'va @ swap tb + !'], ['', 'xv vb !'], ['', 'vb @ va ! 0 vb !'], ['ni', 'tb2 + c! tb2 c@ tb2 1+ c@ +'],
  ['n', '5 tb 3 + c! tb 3 + c@ +'], ['i', 'tb + c@ tb + c@ tb2 c!'], ['nn', 'va ! vb +!'], ['b', 'tb c@ + tb c!'],
  ['n', '0='], ['n', '0<>'], ['n', '0<'], ['nn', '='], ['nn', '<>'], ['nn', '<'], ['nn', '>'], ['nn', 'u<'],
  ['nn', 'u>'], ['n', '5 ='], ['n', '5 <'], ['n', '5 >'], ['n', '5 u<'], ['n', '5 u>'], ['n', '-1 <'],
  ['n', '$8000 u<'], ['n', '$8000 <'], ['n', 'va @ <'], ['n', 'va @ u>'], ['n', 'xv ='], ['i', 'tb + c@ 0='],
  ['i', 'tb + c@ $80 u<'], ['n', '0= 0='], ['n', '$FF and 0='], ['nn', 'xor 0='], ['nn', '- 0<'],
  ['n', 'dup 0< swap 0= or'], ['n', '1+ 0='], ['n', '5 swap <'], ['n', '0 swap u<'], ['nn', '< 0='],
  ['nn', 'u< invert'], ['n', 'if 1 else 2 then'], ['n', '0= if 1 else 2 then'], ['n', '0< if 1 else 2 then'],
  ['nn', '= if 1 else 2 then'], ['nn', '<> if 1 else 2 then'], ['nn', '< if 1 else 2 then'],
  ['nn', '> if 1 else 2 then'], ['nn', 'u< if 1 else 2 then'], ['nn', 'u> if 1 else 2 then'],
  ['n', '5 < if 1 else 2 then'], ['n', '5 u> if 1 else 2 then'], ['n', '$8000 < if 1 else 2 then'],
  ['n', 'va @ = if 1 else 2 then'], ['n', 'xv u< if 1 else 2 then'], ['i', 'tb + c@ if 1 else 2 then'],
  ['i', 'tb + c@ $80 and if 1 else 2 then'], ['i', 'tb + c@ 0= if 1 else 2 then'], ['n', 'dup 0= if drop 7 then'],
  ['n', 'dup 5 < if 1+ then'], ['n', '$FF and dup 9 > if 9 - then'], ['nn', 'over over < if swap then -'],
  ['n', 'begin 1+ dup 3 and 0= until'], ['n', '$FF and begin dup 0= 0= while 1- repeat'],
  ['n', '15 and begin dup va @ $F and u< while 1+ repeat'], ['n', 'begin dup 2/ swap 1 and over 0= or until'],
  ['n', 'va ! va @ 1 = va @ $FF = or if 1 else 2 then'], ['n', 'va ! va @ 0< va @ 1 and 0= and if 1 else 2 then'],
  ['nn', 'vb ! va ! va @ 1 = vb @ or if 1 else 2 then'], ['n', 'va ! 0 begin 1+ dup 9 > va @ 1 and 0<> or until'],
  ['n', 'va ! 0 begin dup 5 < va @ 0< 0= and while 1+ repeat'], ['nn', 'vb ! va ! va @ 1 = vb @ 0= or va @ $FF = vb @ 0< and or if 1 else 2 then'],
  ['nn', 'vb ! va ! va @ 1 = vb @ 0= and va @ $7F > vb @ 0< or and if 1 else 2 then'], ['nn', '1 = swap 0< or if 1 else 2 then'],
  ['nn', 'vb ! va ! va @ vb @ < va @ vb @ = or 0= if 1 else 2 then'], ['n', 'dup 3 = swap 5 = or if 1 else 2 then'],
  ['i', 'tb + dup c@ 3 + swap c!'], ['i', 'xp + dup @ swap 1+ !'], ['nn', 'swap'], ['nn', 'over over swap - swap'], ['nn', '+ dup swap 1+'],
  ['n', 'dup 1+ swap 1- swap'], ['i', 'tb + dup 2 + swap c@ swap c!'], ['n', 'va ! va @ dup 1+ swap 2* +'], ['nn', 'va ! va @ swap dup 2* swap 1+ +'],
  ['i', 'tb + dup 1+ c@ swap c@ - 3 swap'], ['nn', 'vb ! dup vb @ swap - swap vb @ +'],
  ['nn', 'vb ! va ! va @ vb @ u< va @ 0= and vb @ 0<> or if 1 else 2 then'], ['n', 'va ! begin 1 va +! va @ 7 and 0= va @ 1 and 0= and va @ 3 and 2 = or until'],
  ['n', 'xv = if va @ else vb @ then'], ['nn', '- 0< if 1 else 2 then'], ['n', '0<> if 1 else 2 then'],
  ['n', 'va @ u< 0= if 1 else 2 then'], ['n', '5 = 0= if 1 else 2 then'], ['', '8 0 do tb i + c@ va +! loop'],
  ['', '0 16 0 do tb2 i + c@ + loop'], ['', '8 0 do i tb i + c! loop'], ['', '4 0 do i cells tb + @ vb +! loop'],
  ['', '10 0 do i 3 and tb2 i + c! loop'], ['', '0 8 0 do i 2* + loop'],
  ['', '6 0 do tb i + c@ tb2 i + c@ = if 1 va +! then loop'], ['', 'tb tb2 5 move'], ['', 'tb tb 3 + 7 move'],
  ['', 'tb 3 + tb 7 move'], ['', 'tb tb 3 + 7 cmove'], ['', 'tb 3 + tb 7 cmove'], ['', 'tb tb 3 + 7 cmove>'],
  ['', 'tb 3 + tb 7 cmove>'], ['', 'tb tb2 0 move'], ['', 'tb tb2 1 cmove'], ['', 'tb tb2 190 move'],
  ['i', 'tb + tb2 4 move'], ['i', 'tb2 swap tb + 6 move'], ['i', 'tb + tb2 3 + 5 cmove'],
  ['ii', 'tb + swap tb + 9 move'], ['', 'xp tb2 8 move'], ['i', 'cells tb + tb2 2 move'],
  ['ii', 'tb + swap tb2 + 3 cmove>'], ['', 'tb tb 1+ 30 cmove'], ['', 'tb 1+ tb 30 cmove>'], ['', 'tb tb 1+ 128 move'], ['', 'tb 1+ tb 128 cmove'],
  ['', 'tb tb 1+ 128 cmove>'], ['', 'tb tb2 129 move'],
  ['i', '3 and cells pt + @ tb2 24 move'], ['i', 'tb2 swap 3 and cells pt + @ 24 move'], ['i', '2 and pt + @ tb2 12 move'],
  ['', 'tb tb 3 + 8 move'], ['', 'tb 3 + tb 8 move'], ['', 'tb tb 2 + 6 cmove'], ['', 'tb 2 + tb 6 cmove>'], ['', 'tb tb 1+ 4 cmove'],
  ['', 'tb 1+ tb 4 cmove>'], ['', 'tb tb 4 + 24 move'], ['', 'tb 4 + tb 24 move'], ['i', 'tb + tb2 24 move'], ['i', 'tb2 + tb 16 move'],
  ['ii', 'tb + swap tb + 12 move'], ['ii', 'tb + swap tb + 6 cmove'], ['i', 'xp swap tb + 24 move'], ['i', 'tb + 2 + tb 10 move'],
  ['', 'tb tb 120 + 1 move'], ['ii', '5 lshift + tb + c@'], ['ii', '5 lshift + tb + c@ $0F and 3 ='],
  ['i', 'tb + c@ 7 and cells tb2 + @'], ['ii', 'swap 5 lshift or tb + c@ 2 = if 1 else 0 then'],
  ['i', 'dup tb + c@ swap 1+ tb + c@ or 0='], ['ii', '2dup tb + + c@ rot rot tb2 + + c!'],
  ['n', 'xv + $3F and tb + c@'], ['i', 'tb + c@ 1- 0< if 1 else 2 then'], ['n', 'va @ xv - 0< if va @ else xv then'],
  ['i', 'tb2 + dup c@ 1+ $1F and swap c!'], ['nn', 'va @ + $FF and swap vb @ - $FF and 8 lshift or'],
  ['i', 'xp + c@ 4 rshift xp 1+ c@ 4 lshift or'],
];

const TABLES = { n: ['nv', 10], i: ['iv', 5], s: ['sv', 5], b: ['bv', 5], m: ['mv', 5] };   // (m: n's, for three)

function program({ banks = true, every = 1, from = 0 } = {}) {
  const ks = CASES.map((c, k) => k).filter(k => k >= from && (k - from) % every === 0);
  const sig = k => CASES[k][0].length === 3 ? CASES[k][0].replace(/n/g, 'm') : CASES[k][0];
  const L = ['require tools.fl require string.fl require hydra.fl' + (banks ? '' : ' false code-banks'),
    'create nv 0 , 1 , $7F , $80 , $FF , $100 , $7FFF , $8000 , $FFFF , -5 ,',
    'create iv 0 , 1 , 5 , 31 , 63 ,  create sv 0 , 1 , 7 , 8 , 15 ,',
    'create bv 0 , 1 , $7F , $80 , $FF ,  create mv 0 , 1 , $7FFF , $8000 , $FFFF ,',
    ': nv@ cells nv + @ ; : iv@ cells iv + @ ; : sv@ cells sv + @ ; : bv@ cells bv + @ ; : mv@ cells mv + @ ;',
    'create tb 384 allot  tb 192 + constant tb2  tb 384 + constant tbe  create tsave 384 allot',
    'create pt tb , tb2 , tb 5 + , tb2 3 + ,',
    ': fl 384 0 do i 37 * 11 + i 8 rshift xor tsave i + c! loop ; fl',
    'variable va variable vb 3 constant k1 $8001 constant k2 0 value xv 0 value xp 0 value xi',
    'create ab 8 cells allot variable an variable xa variable xb variable d0 variable id variable fails 0 fails !',
    'variable lp variable runs 0 runs !',
    ': >args ( args n -- ) dup an ! 0 ?do ab an @ 1- i - cells + ! loop ;',
    ': args> an @ 0 ?do ab i cells + @ loop ;',
    ': init tsave tb 384 move $1234 va ! $8001 vb ! $00F0 to xv tb 7 + to xp 5 to xi ;',
    ': hs depth d0 @ - $1000 * begin depth d0 @ 1+ > while 2* xor repeat ;',
    ': mh 0 tbe tb do dup 2* swap 0< - i @ xor 2 +loop ;',
    ': one ( xt -- h ) >r depth d0 ! args> init r> execute hs mh xor va @ xor vb @ 2* xor xv xor xp xor xi xor ;',
    ': fail ( ha hb -- ) 1 fails +! ." FAIL " id @ . ." args " an @ 0 ?do ab i cells + @ u. loop swap u. u. cr ;',
    ': go 1 runs +! xa @ one xb @ one 2dup <> if fail else 2drop then ;',
    ': setx xb ! xa ! id ! ;'];
  let runs = 0;
  for (const s of new Set(ks.map(sig))) {
    const t = s.split('').map(c => TABLES[c]), d = ': d-' + (s || '0') + ' ';
    if (s.length === 0) L.push(d + '0 an ! go ;');
    if (s.length === 1) L.push(d + t[0][1] + ' 0 do i ' + t[0][0] + '@ 1 >args go loop ;');
    if (s.length === 2) L.push(d + t[1][1] + ' 0 do ' + t[0][1] + ' 0 do i ' + t[0][0] + '@ j ' + t[1][0] + '@ 2 >args go loop loop ;');
    if (s.length === 3) L.push(d + t[2][1] + ' 0 do i lp ! ' + t[1][1] + ' 0 do ' + t[0][1] + ' 0 do i ' + t[0][0] + '@ j ' + t[1][0] +
      '@ lp @ ' + t[2][0] + '@ 3 >args go loop loop loop ;');
  }
  L.push('lib native');
  for (const k of ks) L.push(': a' + k + ' ' + CASES[k][1] + ' ;');
  L.push('false optimizing');
  for (const k of ks) L.push(': b' + k + ' ' + CASES[k][1] + ' ;');
  L.push('true optimizing');
  for (const k of ks) {
    L.push(k + " ' a" + k + " ' b" + k + ' setx d-' + (sig(k) || '0'));
    runs += sig(k).split('').reduce((n, c) => n * TABLES[c][1], 1);
  }
  L.push('.( DONE ) fails @ . runs @ . cr');
  return { text: L.join('\n') + '\n', runs };
}

if (require.main === module) {
  const p = program();
  if (process.argv[2]) fs.writeFileSync(process.argv[2], p.text); else process.stdout.write(p.text);
}

module.exports = { CASES, program };
