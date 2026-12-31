// ****************************************************************************
// basic.js - BASIC's tests.  (tests.js, the index: the suites in
// their order; ../lib: the helpers they share)
'use strict';
const fs = require('fs');
const path = require('path');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { CARD_DIR, imageCard, shellCard, typed, clockOf } = require('../lib/common.js');
const TESTS = path.join(__dirname, '..');   // (The tests' folder: their fixtures')

// BASIC's suite (the bsuite test's card): tests/basic's files, each as itself: the programs that check themselves
// (NAME.bas: its checks counted, a FAIL line for each one wrong, then "NAME: n checks, m failed"; BSUITE_PROGS, each
// one's count), the scripts piped into basic (NAME.txt) and what they print (NAME.out; BSUITE_SCRIPTS).  hydra.bas
// reads rc's $greet (hi) and its arguments (one two); files.bas and errors.bas write their files on the card;
// procs.bas INCLUDEs inc.bas, prompt.txt LOADs lab.bas; asm.bas's ASM blocks .include /lib/as's hydra.inc
const BASIC_DIR = path.join(TESTS, 'basic');
const BSUITE_PROGS = { arith: 68, funcs: 82, logic: 64, strings: 55, arrays: 37, flow: 34, procs: 28, records: 46, data: 27,
  errors: 30, files: 24, hydra: 32, asm: 23, events: 88, joined: 55, places: 66 };
const BSUITE_SCRIPTS = ['errors', 'print', 'prompt', 'input', 'asm'];
const bsuiteLine = n => (n === 'hydra' ? 'greet=hi; ' : '') + 'basic ' + n + '.bas' + (n === 'hydra' ? ' one two' : '');
// The bevents test's programs, typed at BASIC's prompt: each its lines, then what's typed at RUN, and what comes after it
// ('\u0100': 2M cycles, 0.56 s, before the next key; \x1bOP is F1, \x1bOQ F2, \x1bOR F3, \x1b[A the up arrow)
const AHEAD = 'Ann and all of this typed ahead of the ?';
const BEVENTS = [
  // Keys in a loop: those asked for to their handlers, the rest INKEY$'s, one STOPped kept
  { p: ['10 ON KEY(1) GOSUB 100: ON KEY(11) GOSUB 200: ON KEY(2) GOSUB 300: KEY(1) ON: KEY(11) ON: KEY(2) STOP',
    '20 DO: k$ = INKEY$: IF k$ <> "" THEN PRINT "inkey"; ASC(RIGHT$(k$, 1)); LEN(k$)', '30 LOOP UNTIL k$ = "q": KEY(2) ON: PRINT "end": END',
    '100 PRINT "F1": RETURN', '200 PRINT "up": RETURN', '300 PRINT "F2": RETURN'],
  runs: [['\u0100x\u0100\x1bOP\u0100\x1b[A\x1b[A\u0100\x1bOQ\u0100\x1bOR\u0100q', 'inkey 120  1 \nF1\nup\nup\ninkey 61  2 \ninkey 113  1 \nF2\nend\n']] },
  // SLEEP: ended by a handler, and by a key nobody asked for; INPUT$ passes over a key that's asked for
  { p: ['10 ON KEY(1) GOSUB 100: KEY(1) ON: DO: SLEEP: c = c + 1: PRINT "sleep"; c: LOOP UNTIL c = 2', '20 PRINT INPUT$(2): GOSUB 200: END',
    '100 PRINT "F1": RETURN', '200 RETURN'],
  runs: [['\u0100\x1bOP\u0100x\u0100a\x1bOPb', 'F1\nsleep 1 \nsleep 2 \nab\nF1\n']] },
  // Ctrl-C asked for, in a loop and in SLEEP; not any more: Break, and CONT
  { p: ['10 ON NOTE(1) GOSUB 100: NOTE(1) ON: DO: LOOP UNTIL c = 1', '20 SLEEP 60: PRINT "slept": NOTE(1) OFF', '30 DO: LOOP', '100 c = c + 1: PRINT "caught"; c: RETURN'],
  runs: [['\u0100\x03\u0100\x03\u0100\x03', 'caught 1 \ncaught 2 \nslept\nBreak in line 30\n'], ['\u0100\x03', 'Break in line 30\n', 'CONT']] },
  // A second Ctrl-C while the first waits is Break: with the event STOPped, and in its own handler (the third)
  { p: ['10 ON NOTE(1) GOSUB 100: NOTE(1) STOP: DO: LOOP', '100 RETURN'], runs: [['\u0100\x03\u0100\x03', 'Break in line 10\n']] },
  { p: ['10 ON NOTE(1) GOSUB 100: NOTE(1) ON: DO: LOOP', '100 PRINT "in it": DO: LOOP'], runs: [['\u0100\x03\u0100\x03\u0100\x03', 'in it\nBreak in line 100\n']] },
  // INPUT meanwhile: no handler till it's done, a note doesn't end it; the keys raw again after
  { p: ['10 ON TIMER(0.1) GOSUB 100: ON KEY(1) GOSUB 200: ON NOTE(16) GOSUB 300: TIMER ON: KEY(1) ON: NOTE(16) ON',
    '20 SYS "GETPID": RREG me: SHELL "{sleep 1; echo note 16 >/proc/" + LTRIM$(STR$(me)) + "/ctl} &"',
    '30 INPUT "Name"; n$: PRINT "hi "; n$; c: TIMER OFF: DO: LOOP UNTIL k: PRINT "done": END', '100 c = c + 1: RETURN', '200 k = 1: PRINT "F1": RETURN', '300 PRINT "note": RETURN'],
  runs: [['\u0100\u0100\u0100\u0100Bo\r\u0100\x1bOP', 'Name? Bo\nhi Bo 0 \nnote\nF1\ndone\n']] },
  // CA1's edges (a button's), waited for; and the timer with them
  { p: ['10 OPEN "/dev/gpio/ca1" FOR INPUT AS #2: ON INPUT(#2) GOSUB 100: INPUT(#2) ON: ON TIMER(2) GOSUB 200: TIMER ON', '20 DO: SLEEP: LOOP UNTIL c = 3 AND t > 0: PRINT "edges": END',
    '100 INPUT #2, x: IF c < 3 THEN c = c + 1', '110 RETURN', '200 t = t + 1: RETURN'], runs: [['', 'edges\n']] },
  // The console's lines, an event each
  { p: ['10 OPEN "/dev/cons" FOR INPUT AS #1: ON INPUT(#1) GOSUB 100: INPUT(#1) ON', '20 DO: SLEEP: LOOP UNTIL a$ = "end": END', '100 LINE INPUT #1, a$: PRINT "line "; a$: RETURN'],
  runs: [['\u0100one\r\u0100two\rend\r', 'one\nline one\ntwo\nline two\nend\nline end\n']] },
  // STOP in a handler, then CONT; an error in one with no ON ERROR; no events once it's ended
  { p: ['10 ON TIMER(0.1) GOSUB 100: TIMER ON: DO: LOOP UNTIL c = 2: PRINT "end": END', '100 c = c + 1: STOP', '110 RETURN'],
  runs: [['', 'Break in line 100\n'], ['', 'Break in line 100\n', 'CONT'], ['', 'end\n', 'CONT'], ['', '', 'SLEEP 0.5: FOR i = 1 TO 100: NEXT']] },
  { p: ['10 ON TIMER(0.1) GOSUB 100: TIMER ON: DO: LOOP', '100 PRINT "x": PRINT 1 / 0: RETURN'], runs: [['', 'x\nline 100: division by zero\n']] },
  { p: ['10 ON TIMER(0.1) GOSUB nowhere: TIMER ON'], runs: [['', 'line 10: label not defined\n']] },
  // Ctrl-C at NEXT: CONT goes on with the next turn; in ON GOTO's loop, and ON ERROR's; an error taken in PRINT #
  { p: ['10 FOR i = 1 TO 300000: IF i <> p + 1 THEN PRINT "lost"; i', '20 p = i: NEXT'],
  runs: [['\u0100\x03', null], ...Array.from({ length: 9 }, () => ['\u0100\x03', null, 'CONT'])] },
  { p: ['10 ON 1 GOTO 10'], runs: [['\u0100\x03', 'Break in line 10\n']] },
  { p: ['10 ON ERROR GOTO 30', '20 ERROR 5', '30 RESUME 20'], runs: [['\u0100\x03', null]] },
  { p: ['10 OPEN "o.txt" FOR OUTPUT AS #1: ON ERROR GOTO 30', '20 PRINT #1, "in it"; 1 / 0', '25 PRINT "after": CLOSE #1: SHELL "cat o.txt; echo; rm o.txt": END', '30 PRINT "the handler": RESUME NEXT'],
  runs: [['', 'the handler\nafter\nin it\n']] },
  // Keys typed ahead while there's an event on aren't lost: SLEEP takes one, INPUT the line after it, as with none on; with
  // a key asked for among them, INPUT its line and INPUT$ what's after it; an INPUT that begins part-way through a key's
  // sequence (F1's, six of them: each turn as it falls) has neither its letters nor an arrow's; and the prompt has what the
  // program didn't take, a character rubbed out in it too
  { p: ['10 ON TIMER(60) GOSUB 100: TIMER ON: FOR i = 1 TO 20000: NEXT', '20 SLEEP: INPUT "Name"; n$: PRINT "hi "; n$: END', '100 RETURN'],
  runs: [['\u0104x' + AHEAD + '\r', 'Name? ' + AHEAD + '\nhi ' + AHEAD + '\n']] },
  { p: ['10 ON KEY(1) GOSUB 100: KEY(1) ON: FOR i = 1 TO 20000: NEXT', '20 INPUT "Name"; n$: PRINT "hi "; n$: PRINT INPUT$(2): END', '100 PRINT "F1": RETURN'],
  runs: [['\u0104' + AHEAD + '\x1bOP!\rxy', 'F1\nName? ' + AHEAD + '!\nhi ' + AHEAD + '!\nxy\n']] },
  { p: ['10 ON KEY(1) GOSUB 100: KEY(1) ON: FOR j = 1 TO 4: c = 0', '20 DO: LOOP UNTIL c >= j: INPUT "Name"; n$: PRINT "hi "; n$: NEXT: END', '100 c = c + 1: RETURN'],
  runs: [[('\u0104A' + '\x1bOP'.repeat(6) + 'n\r').repeat(4), 'Name? An\nhi An\n'.repeat(4)]] },
  { p: ['10 ON KEY(1) GOSUB 100: KEY(1) ON: FOR i = 1 TO 20000: NEXT: END', '100 RETURN'], runs: [['\u0104PRINT 6 * 8\b7\r', '> PRINT 6 * 8\b\x1b[K7\n 42 \n']] },
];
const BEVENTS_RUNS = BEVENTS.flatMap(t => t.runs.map(([keys, out, line], i) => ({ keys, out, line: line === undefined ? 'RUN' : line, before: i ? [] : ['NEW', ...t.p] })));

function basicCard(name) {                                  // (name: the test's, its card a file of its own)
  fs.mkdirSync(CARD_DIR, { recursive: true });
  hydrafs.setNow(0x1000);
  const f = path.join(CARD_DIR, name + '0.img');
  fs.rmSync(f, { force: true });
  hydrafs.mkfs(f, 8, 'BASIC', undefined, true);
  const v = new hydrafs.Volume(f);
  for (const n of fs.readdirSync(BASIC_DIR)) v.put(n, fs.readFileSync(path.join(BASIC_DIR, n)));
  v.close();
  return [imageCard(0, f, 16384)];
}

module.exports = {
  tests: [
    {
      name: 'basic', what: 'BASIC (docs/06-languages/hybasic.md) at the console: its prompt, PRINT, exact numbers, keywords in either case, a program typed by its line numbers (LIST, RUN; GOSUB, DATA, READ, INPUT, DIM, a FUNCTION), Ctrl-C (Break in) in a GOTO\'s loop and a FOR\'s, and CONT (a FOR\'s pass neither lost nor run twice), INKEY$\'s key (a string of one character), errors (at the prompt; a typed program\'s by its line\'s number), BYE (code 0); a pipeline into it (no prompt; an error\'s line ended, its end at stdin\'s); in /ram: SAVE, LOAD, RUN "name", a file not there (by its name), the text cat; scripts (basic file, #!/bin/basic: status 0 and 1, a file not there); files: OPEN\'s modes, PRINT #, INPUT #, LINE INPUT #, EOF, APPEND, CLOSE, the cat; a file not open, open, not there; INPUT\'s Redo from start; sound: SOUND\'s notes (a patch, a volume, off), SLEEP between them (timed), BEEP (the bell), a line for /dev/sndctl (the volume kept; the driver\'s error), a channel past 23, a patch past 127; SYS: calls by name (GETPID, TICKS, BANKS_ALLOC; one not there) and RREG; memory: FRE, an array of 10001, 301 strings; the shell (basic -l at rc\'s prompt): BASIC\'s lines and rc\'s by the rule, cd and the prompt, $status, %, a usage, ENV$, a program line, exit',
      init: 't_rc', cycles: 900e6,
      machine: {
        input: '\u0101basic\r' + '\u0101PRINT "Hello, World"; 2 + 3 * 4; 10 / 4; 2 ^ 70\r' +
          '\u0101print not 0; 5 and 3; 5 or 2; left$("abcd", 2); chr$(65); sqr(-4)\r' +
          '\u010110 FOR i = 1 TO 3: GOSUB 100: NEXT: PRINT "done"\r' + '\u010120 END\r' +
          '\u0101100 PRINT i; i * i;: RETURN\r' + '\u0101LIST\r' + '\u0101RUN\r' + '\u0101NEW\r' +
          '\u010110 DATA 3, "two": READ a, b$: PRINT a; b$\r' + '\u010120 INPUT "Name"; n$: PRINT "Hi "; n$\r' +
          '\u010130 DIM x(9): x(9) = 7: PRINT twice(x(9))\r' +
          '\u010140 FUNCTION twice (z): twice = z * 2: END FUNCTION\r' + '\u0101RUN\r' + '\u0100Ann\r' +
          '\u0101NEW\r' + '\u010110 i = i + 1: GOTO 10\r' + '\u0101RUN\r\u0100\u0003' + '\u0101CONT\r\u0100\u0003' +
          '\u0101PRINT i > 100\r' + '\u0101NEW\r' + '\u010110 FOR i = 1 TO 20000: c = c + 1: NEXT: PRINT i - c\r' +
          '\u0101RUN\r\u0100\u0003' + '\u0101CONT\r\u0100\u0003' + '\u0101CONT\r' + '\u0101NEW\r' +
          '\u010110 DO: k$ = INKEY$: LOOP UNTIL k$ <> ""\r' +
          '\u010120 PRINT "key "; k$; ASC(k$); LEN(k$); k$ = "k"\r' + '\u0101RUN\r\u0100k' + '\u0101PRINT 1 / 0\r' + '\u0101x\r' +
          '\u0101NEW\r' + '\u010110 PRINT "a"\r' + '\u010120 PRINT 1 / 0\r' + '\u0101RUN\r' + '\u0101BYE\r' +
          '\u0101echo $status\r' +
          '\u0101{echo \'10 FOR i=1 TO 3\'; echo \'20 ? i*10\'; echo \'30 NEXT\'; echo RUN; echo \'? 1/0\'; echo \'? "end"\'} | basic; echo st $status\r' +
          '\u0101cd /ram\r' + '\u0101basic\r' + '\u010110 FOR i = 1 TO 3: PRINT "line"; i: NEXT\r' +
          '\u010120 PRINT "Done": END\r' + '\u0101SAVE "p.bas"\r' + '\u0101NEW\r' + '\u0101LOAD "p.bas"\r' +
          '\u0101LIST\r' + '\u0101NEW\r' + '\u0101RUN "p.bas"\r' + '\u0101LOAD "nofile"\r' + '\u0101BYE\r' +
          '\u0101cat p.bas\r' +
          '\u0101echo \'#!/bin/basic\' >s; echo \'PRINT "script"; 6 * 7\' >>s; echo \'x = 1 / 0\' >>s\r' +
          '\u0101basic p.bas; echo status $status\r' + '\u0101./s; echo status $status\r' +
          '\u0101basic none.bas; echo status $status\r' + '\u0101basic\r' +
          '\u010110 OPEN "d.txt" FOR OUTPUT AS #1: FOR i = 1 TO 3: PRINT #1, i; ","; i * i: NEXT: PRINT #1, "end": CLOSE #1\r' +
          '\u010120 OPEN "d.txt" FOR INPUT AS #2: FOR i = 1 TO 3: INPUT #2, a, b: PRINT a; b: NEXT\r' +
          '\u010130 LINE INPUT #2, s$: PRINT s$; EOF(2): CLOSE #2\r' +
          '\u010140 OPEN "d.txt" FOR APPEND AS #3: PRINT #3, "more": CLOSE #3\r' + '\u0101RUN\r' +
          '\u0101PRINT #2, 5\r' + '\u0101OPEN "x" FOR OUTPUT AS #1: OPEN "y" FOR OUTPUT AS #1\r' + '\u0101CLOSE\r' +
          '\u0101OPEN "nope" FOR INPUT AS #4\r' + '\u0101NEW\r' + '\u010110 INPUT x: PRINT x * 2\r' + '\u0101RUN\r' +
          '\u0100abc\r' + '\u01005\r' + '\u0101BYE\r' + '\u0101cat d.txt\r' + '\u0101basic\r' +
          '\u0101SOUND "volume 150"\r' + '\u010110 SOUND 2, 60, 0, 100: SLEEP 0.5: SOUND 2, 64: SLEEP 0.1: SOUND 2\r' +
          '\u010120 BEEP: SOUND 1, 67\r' + '\u0101RUN\r' + '\u0101SOUND 24, 60\r' + '\u0101SOUND 0, 60, 163\r' +
          '\u0101SOUND "frob"\r' + '\u0101BYE\r' + '\u0101cat /dev/sndctl\r' + '\u0101basic\r' +
          '\u0101SYS "getpid": RREG a: PRINT a > 0\r' + '\u0101SYS "Ticks": RREG l, h: PRINT h * 256 + l > 0\r' +
          '\u0101SYS "nosuch"\r' + '\u0101SYS "banks_alloc", 1: RREG b, , , p: PRINT p AND 1\r' +
          '\u0101PRINT FRE() > 10000\r' + '\u0101DIM x(10000): x(10000) = 7: PRINT x(10000)\r' +
          '\u0101DIM s$(300): FOR i = 0 TO 300: s$(i) = STR$(i) + "abcdefghijklmnopqrstuvwxyz": NEXT: PRINT s$(300)\r' +
          '\u0101BYE\r' + '\u0101basic -l\r' + '\u0101print 1 + 1\r' + '\u0101echo hello from rc\r' + '\u0101x = 5\r' +
          '\u0101? x * 2\r' + '\u0101ls -U /rom/lib/basic\r' + '\u0101cd /rom\r' + '\u0101echo $status\r' +
          '\u0101cd /none\r' + '\u0101echo s=$status\r' + '\u0101%echo forced\r' + '\u0101bind\r' +
          '\u0101? ENV$("window") = "0"\r' + '\u010110 print "prog"\r' + '\u0101run\r' + '\u0101exit\r' +
          '\u0101echo $status\r',
      },
      expect: ['% basic\nHyBASIC (QuickBASIC\'s kind), BYE to end\n> PRINT "Hello, World"; 2 + 3 * 4; 10 / 4; 2 ^ 70\nHello, World 14  5/2  1180591620717411303424 \n> ',
        'sqr(-4)\n-1  1  7 abA 2i \n> ',
        '> LIST\n10 FOR i = 1 TO 3: GOSUB 100: NEXT: PRINT "done"\n20 END\n100 PRINT i; i * i;: RETURN\n> RUN\n 1  1  2  4  3  9 done\n> ',
        '> RUN\n 3 two\nName? Ann\nHi Ann\n 14 \n> ',
        '> 10 i = i + 1: GOTO 10\n> RUN\nBreak in line 10\n> CONT\nBreak in line 10\n> PRINT i > 100\n-1 \n> ',
        '> RUN\nBreak in line 10\n> CONT\nBreak in line 10\n> CONT\n 1 \n> ',
        '> RUN\nkey k 107  1 -1 \n> PRINT 1 / 0\ndivision by zero\n> x\nsyntax error\n> ',
        '> RUN\na\nline 20: division by zero\n> BYE\n',
        '% echo $status\n\n%',
        '| basic; echo st $status\n 10 \n 20 \n 30 \ndivision by zero\nend\nst\n%',
        '> LOAD "p.bas"\n> LIST\n10 FOR i = 1 TO 3: PRINT "line"; i: NEXT\n20 PRINT "Done": END\n> NEW\n> RUN "p.bas"\nline 1 \nline 2 \nline 3 \nDone\n> LOAD "nofile"\nnofile: not found\n> BYE\n',
        '% cat p.bas\n10 FOR i = 1 TO 3: PRINT "line"; i: NEXT\n20 PRINT "Done": END\n%',
        '% basic p.bas; echo status $status\nline 1 \nline 2 \nline 3 \nDone\nstatus\n%',
        '% ./s; echo status $status\nscript 42 \n./s:3: division by zero\nstatus 1\n%',
        '% basic none.bas; echo status $status\nnone.bas: not found\nstatus 1\n%',
        '> RUN\n 1  1 \n 2  4 \n 3  9 \nend-1 \n> PRINT #2, 5\nbad file number\n> OPEN "x" FOR OUTPUT AS #1: OPEN "y" FOR OUTPUT AS #1\nfile already open\n> CLOSE\n> OPEN "nope" FOR INPUT AS #4\nfile not found\n> ',
        '> RUN\n? abc\n?Redo from start\n? 5\n 10 \n> BYE\n',
        '% cat d.txt\n 1 , 1 \n 2 , 4 \n 3 , 9 \nend\nmore\n%',
        '> SOUND 24, 60\nillegal function call\n> SOUND 0, 60, 163\nillegal function call\n> SOUND "frob"\ninvalid argument\n> BYE\n',
        '% cat /dev/sndctl\nvolume 150\nchannels 8\nfmswap on\nclaimed\n%',
        'RREG a: PRINT a > 0\n-1 \n',
        'PRINT h * 256 + l > 0\n-1 \n',
        '> SYS "nosuch"\nno such call\n',
        'PRINT p AND 1\n 0 \n',
        '> PRINT FRE() > 10000\n-1 \n',
        'PRINT x(10000)\n 7 \n',
        'PRINT s$(300)\n 300abcdefghijklmnopqrstuvwxyz\n> BYE\n',
        '% basic -l\nHyBASIC (QuickBASIC\'s kind), BYE to end\n/ram> print 1 + 1\n 2 \n/ram> echo hello from rc\nhello from rc\n/ram> x = 5\n/ram> ? x * 2\n 10 \n/ram> ls -U /rom/lib/basic\nhybase.bas\nprofile.bas\n/ram> cd /rom\n/rom> ',
        '/rom> echo $status\n0\n/rom> cd /none\n/none: not found\n/rom> echo s=$status\ns=not found\n/rom> %echo forced\nforced\n',
        '/rom> bind\nusage: bind [-a|-b] [-cz] new old\n/rom> ? ENV$("window") = "0"\n-1 \n/rom> 10 print "prog"\n/rom> run\nprog\n/rom> exit\n% echo $status\n1\n%'],
      check(m) {
        // (SOUND's notes on the YM2151, and SLEEP .5 between two: 0.5 s at 3.58 MHz; BEEP: the bell, channel 7)
        const f = [], on = ch => m.ym.keyOns.filter(k => k.startsWith('ch ' + ch + ' ')).map(k => +k.match(/at cycle (\d+)/)[1]);
        const two = on(2), keys = m.ym.keyOns.join(', ');
        if (two.length !== 2) f.push('SOUND: ' + two.length + ' key-ons on channel 2, not 2: ' + keys);
        else if (Math.abs((two[1] - two[0]) / 3579545 / clockOf(m) - 0.5) > 0.02) f.push('SLEEP .5: ' + ((two[1] - two[0]) / 3579545 / clockOf(m)).toFixed(3) + ' s between the notes');
        if (!on(7).length) f.push('BEEP: no bell (no key-on on channel 7): ' + keys);
        if (!on(1).length) f.push('SOUND 1,67: no key-on on channel 1: ' + keys);
        return f;
      },
    },
    {
      name: 'bsuite', what: 'BASIC\'s suite (tests/basic, docs/06-languages/hybasic.md), from a card: programs that check themselves, each its checks and none failed (arithmetic: the operators and their order, exact numbers, complex numbers, literals: E notation, &H, the # forms, .5; suffixes; a base; the number functions: exact when they can be, else DIGITS digits, RND, fractions\' and complex numbers\' parts, GCD, FIB, shifts, VAL, STR$ in a base, MKN$; comparisons, the bitwise operators on big integers, IF\'s forms, SELECT CASE; strings: their functions, MID$ =, fixed lengths, past 255, the garbage collector; arrays: TO, dimensions, used before DIM, REDIM PRESERVE, ERASE, LBOUND, SWAP; FOR\'s exact steps, DO, WHILE, EXIT, GOTO, GOSUB, RETURN label, ON, line numbers, _; the statements joined into one op, against the same worked out another way; SUBs and FUNCTIONs: by reference and by value, recursion, STATIC, SHARED, CONST, a call among a call\'s arguments, one calling another, INCLUDE; TYPE: nested records, arrays of them, copies, a field by reference, SWAP of records and elements; the places a value can be in, given to SWAP, MID$ = and procedures: fixed-length strings, arrays of them, fields, records in records, an element whose array is REDIMmed meanwhile; DATA, READ, RESTORE, CONST, OPTION BASE, DEFSTR; ON ERROR, RESUME\'s forms, ERR, ERL, ERR$, the system\'s errors; files: OPEN\'s modes, PRINT #, WRITE #, INPUT #, LINE INPUT #, INPUT$, LOF, LOC, SEEK, GET, PUT, FREEFILE, directories; the Hydra\'s: SYS and RREG, a bank of its own, machine code, FRE, SLEEP, TIMER, DATE$, TIME$, ENV$, ARG$, COMMAND$, SHELL, SHELL$, STATUS; inline assembly: ASM blocks, CALL ASM\'s labels and registers, the program\'s variables and CONSTs by name, data, a block in a SUB, a later block\'s label, a macro, .if, cheap and unnamed labels, .include and a system call, the blocks\' own bank and .bss); scripts piped into basic, their output tests/basic\'s: the errors\' messages (at the prompt, a typed program\'s by its line numbers; ASM\'s: the assembler\'s at its line, a label not there, a block not ended, past 8K, ASM at the prompt; CALL ASM at the prompt), PRINT\'s layout (zones, TAB, SPC, POS, numbers\' forms, PRINT USING\'s pictures and {} fields, WRITE, a base), the prompt (lines typed, replaced, taken out; LIST\'s ranges, labels; DELETE, CLEAR, SAVE, LOAD, RUN "f", STOP, CONT, SYSTEM), INPUT\'s answers (Redo from start, quotes, an empty line, LINE INPUT, INPUT ;)',
      init: 't_rc', cycles: 780e6,
      get machine() {
        return { sd: basicCard('bsuite'), input: 'ācd /sd/0\r' + Object.keys(BSUITE_PROGS).map(n => 'ā' + bsuiteLine(n) + '\r').join('') +
          BSUITE_SCRIPTS.map(n => 'ābasic <' + n + '.txt\r').join('') };
      },
      get expect() {
        return [...Object.entries(BSUITE_PROGS).map(([n, c]) => '% ' + bsuiteLine(n) + '\n' + n + ': ' + c + ' checks, 0 failed\n%'),
          ...BSUITE_SCRIPTS.map(n => '% basic <' + n + '.txt\n' + fs.readFileSync(path.join(BASIC_DIR, n + '.out'), 'latin1') + '% ')];
      },
    },
    {
      name: 'bevents', what: 'BASIC\'s ON events (docs/design/plans/EVENTS.md, step 5) with keys typed: programs typed at its prompt and RUN: ON KEY\'s function keys and arrows in a loop, SLEEP and INPUT$, the rest INKEY$\'s; ON NOTE\'s Ctrl-C, a second one while the first waits (Break); INPUT with a timer and a note meanwhile; ON INPUT\'s edges of CA1 and the console\'s lines; STOP in a handler and CONT, an error in one; Ctrl-C at NEXT and CONT (no turn lost), in ON GOTO\'s loop, in ON ERROR\'s; an error in PRINT #, its handler\'s output the console\'s; keys typed ahead with an event on, SLEEP\'s, INPUT\'s, INPUT$\'s and the prompt\'s after (tests/basic/events.bas, the bsuite test\'s, has what needs no typing)',
      init: 't_rc', cycles: 900e6,
      machine: { ca1: Array.from({ length: 170 }, (_, i) => 50e6 + i * 5e6),
        input: '\u0101cd /ram; basic\r' + BEVENTS_RUNS.map(t => t.before.map(l => '\u0101' + l + '\r').join('') + (t.line ? '\u0101' + t.line + '\r' : '\u0101') + t.keys).join('') + '\u0101BYE\r' },
      get expect() {
        return [...BEVENTS_RUNS.filter(t => t.out !== null).map(t => '> ' + t.line + '\n' + t.out + '> '), '> 30 RESUME 20\n> RUN\nBreak in line ', '> BYE\n'];
      },
      check(m) {
        const loop = m.out.slice(m.out.indexOf('IF i <> p + 1'), m.out.indexOf('> 10 ON 1 GOTO 10')), n = loop.split('Break in line ').length - 1;
        return [...(/\nlost/.test(loop) ? ['a turn of FOR lost at Ctrl-C and CONT: ' + /\nlost.*/.exec(loop)[0].slice(1)] : []), ...(n === 10 ? [] : ['Ctrl-C ten times in FOR: ' + n + ' Breaks'])];
      },
    },
    {
      name: 'unread', what: 'consctl\'s unread: keys (their codes, four at most) put back at the head of the window\'s keys, the next line read having them, the first one first, ahead of those typed since (a program that read them raw and didn\'t use them: BASIC\'s, bevents); its queue full, the last one typed makes room; none, a code over 255, one that isn\'t a number: refused, and none of them put back',
      init: 't_rc', cycles: 120e6,
      // (The queue full: 127 keys, two lines' while sleep runs, the last four of them giving way.  \u0104: 2M cycles, for a key or two put back to come to the prompt, or for sleep to have begun)
      machine: { input: 'āecho unread 101 \'$63\' 104 111 >/dev/consctl\r' + '\u0104\u0104 back\r' + 'āsleep 1; echo unread 101 99 104 >/dev/consctl\r' + '\u0104o ahead\r' +
        'āecho unread >/dev/consctl; echo unread 65 256 >/dev/consctl; echo unread 65 x >/dev/consctl\r' + 'āecho none\r' +
        'āsleep 2; echo unread 101 99 104 111 >/dev/consctl\r' + '\u0104 ' + '9876543210'.repeat(6) + 'ab\r' + 'echo ' + '0123456789'.repeat(5) + '012345zz' + '\u0100\u0100\u0100\r' + 'āecho last\r' },
      expect: ['>/dev/consctl\n% echo back\nback\n% ', '>/dev/consctl\n% echo ahead\nahead\n% ',
        'x >/dev/consctl\n' + 'echo: write error: invalid argument\n'.repeat(3) + '% echo none\nnone\n% ',
        '111 >/dev/consctl\n% echo ' + '9876543210'.repeat(6) + 'ab\n' + '9876543210'.repeat(6) + 'ab\n% echo ' + '0123456789'.repeat(5) + '0123\n' + '0123456789'.repeat(5) + '0123\n% echo last\nlast\n% '],
    },
    {
      name: 'bintr', what: 'Ctrl-C at BASIC\'s prompt: a new one, with nothing typed and with part of a line (dropped: not run), the program and its variables kept; three at once; one that comes before the prompt\'s read (the line before sends it to itself) doesn\'t stop the next program; in INPUT Break as ever; basic -l\'s the same; Ctrl-D still its end, and Ctrl-C the end of one that reads a pipe',
      init: 't_rc', cycles: 200e6,
      machine: { input: '\u0101cd /ram; basic\r' + '\u010110 n = n + 1: FOR i = 1 TO 300: NEXT: PRINT "ran"; i\r' + '\u0101n = 5\r' + '\u0101\u0100\x03' +
        '\u0101PRINT "not this"\u0100\x03' + '\u0101PRINT n\r' + '\u010120 PRINT "nor this"\u0100\x03' + '\u0101LIST\r' + '\u0101\u0100\x03\x03\x03' + '\u0101SYS "GETPID": RREG me: SYS "NOTE", me, 1\r' + '\u0101RUN\r' +
        '\u010110 INPUT "A"; a: PRINT "no"\r' + '\u0101RUN\r\u01007\u0100\x03' + '\u0101PRINT "still"\r' + '\u0101\u0100\x04' +
        '\u0101basic -l\r' + '\u0101\u0100\x03' + '\u0101ech\u0100\x03' + '\u0101echo shell\r' + '\u0101exit\r' +
        '\u0101sleep 30 | basic; echo piped\r\u0100\x03' + '\u0101echo last\r' },
      expect: ['> n = 5\n> \n> PRINT "not this"\n> PRINT n\n 5 \n> 20 PRINT "nor this"\n> LIST\n10 n = n + 1: FOR i = 1 TO 300: NEXT: PRINT "ran"; i\n> \n',
        '> SYS "GETPID": RREG me: SYS "NOTE", me, 1\n> RUN\nran 301 \n> ', '> RUN\nA? 7\nBreak in line 10\n> PRINT "still"\nstill\n> ', '% basic -l\nHyBASIC (QuickBASIC\'s kind), BYE to end\n/ram> \n/ram> ech\n/ram> echo shell\nshell\n/ram> exit\n\n% ', '% echo last\nlast\n% '],
    },
    {
      name: 'bacmds', what: 'The shell (basic -l) and the words that are both a keyword and a command (shell.inc\'s kw_cmd): MKDIR, RMDIR, KILL, PLAY, SLEEP, EDIT and AS as commands, by what follows them (a path, an option, a number, ; & |), and as BASIC\'s with a string, a variable, an expression or a comment; a name such as new-window, which isn\'t NEW; a program\'s line; and basic without -l, where they\'re BASIC\'s alone',
      init: 't_rc', cycles: 300e6,
      machine: { input: '\u0101basic -l\r' + '\u0101cd /ram\r' + '\u0101mkdir /ram/a b 2026-10-12\r' + '\u0101mkdir "q d"\r' + '\u0101n$ = "v" : mkdir n$\r' +
        '\u0101mkdir "s" + "t"\r' + '\u0101mkdir chr$(65)\r' + '\u0101ls -U\r' + '\u0101rmdir a b\r' + '\u0101rmdir "q d" : rmdir n$\r' +
        '\u0101ls -U\r' + '\u0101sleep 1 &\r' + '\u0101sleep 0; echo slept\r' + '\u0101sleep .1 : print "woke"\r' + '\u0101echo x >f; echo x >g\r' +
        '\u0101kill "f" : f$ = "g" : kill f$ : print "gone"\r' + '\u0101kill 99\r' + '\u0101play none.mml\r' + '\u0101play "l64 c" \' not a pipe | or > a file\r' + '\u0101c = 1 : play c, "l64 c" : print "played"\r' +
        '\u0101as none.s\r' + '\u010110 mkdir /x\r' + '\u0101list\r' + '\u0101new-nothing\r' + '\u0101n = 5 : print n\r' + '\u0101list\r' + '\u0101print-n\r' + '\u0101exit\r' +
        '\u0101basic\r' + '\u0101mkdir /ram/z\r' + '\u0101kill 99\r' + '\u0101BYE\r' },
      expect: ['> ls -U\nbin/\nlib/\na/\nb/\n2026-10-12/\nq d/\nv/\nst/\nA/\n', '> ls -U\nbin/\nlib/\n2026-10-12/\nst/\nA/\n', '; echo slept\nslept\n', 'print "woke"\nwoke\n', 'print "gone"\ngone\n',
        'kill: 99: no such task\n', 'play: none.mml: not found\n', 'or > a file\n/ram> ', 'print "played"\nplayed\n', 'as: not found: none.s\n', '> list\n10 mkdir /x\n/ram> new-nothing\nrc: new-nothing: not found\n', 'print n\n 5 \n/ram> list\n10 mkdir /x\n', '> print-n\n-5 \n/ram> exit\n',
        '> mkdir /ram/z\nsyntax error\n> kill 99\ntype mismatch\n> BYE\n'],
    },
    {
      name: 'bgfx', what: 'BASIC\'s graphics on a Vera X (tests/basic/gfx.bas, from a card: it checks itself, by POINT): SCREEN 13, PSET, LINE (a line, B a box, BF a filled one), CIRCLE (and F a disc); the same through a WINDOW, which kept none of their kinds (every LINE a filled box, every CIRCLE a disc: the scale\'s slot took the statement\'s scratch), and GPRINT\'s whole text through one (4 characters of it)',
      init: 't_rc', cycles: 400e6,
      get machine() { return { vera: true, sd: basicCard('bgfx'), input: 'ācd /sd/0\r' + 'ābasic gfx.bas\r' }; },
      expect: ['gfx: 21 checks, 0 failed'],
    },
    {
      name: 'bdivs', what: 'BASIC\'s division and product of integers (tests/basic/divs.bas and divs.dat, from a card: it checks itself): FIX(a / b), INT(a / b), a / b, a * b, a \\ b and a MOD b over 876 pairs (every pair of 26 integers: 0, 1, -1, the bytes\' edges, -2^31, 2^31 and past 32 bits; and 200 random pairs of every kind: integers to 30 digits, fixed decimals, fractions, complex numbers), each result\'s bytes (MKN$) as the numbers library gave them before the interpreter took the integers\' cases (7dfff75a), division by zero\'s error and FIX\'s of a complex number too',
      init: 't_rc', cycles: 1200e6,
      get machine() { return { sd: basicCard('bdivs'), input: 'ācd /sd/0\r' + 'ābasic divs.bas\r' }; },
      expect: ['divs: 5256 checks, 0 failed'],
    },
    {
      name: 'bplay', what: 'BASIC\'s PLAY: a line of MML on channel 0 and on another (play -m), a score file (play name.mml), its time waited for (the program goes on after); play\'s error (its message as BASIC\'s, in its line; BASIC\'s status 1), a channel past 23 (illegal function call); SOUND\'s text commands (sndctl\'s: a note, a level)',
      init: 't_rc', cycles: 160e6, ymLog: true,
      get machine() {
        return { ymLog: true, input: ['echo patch 0 0 >/dev/sndctl; echo patch 1 0 >/dev/sndctl', 'echo \'@p { gm 0 }\' >/ram/s.mml; echo \'B @p o3 g\' >>/ram/s.mml',
          'echo \'10 play "t240 o4 l16 c d e"\' >/ram/p.bas', 'echo \'20 play 2, "t240 o5 l16 c": print "on"\' >>/ram/p.bas',
          'echo \'30 play "/ram/s.mml": print "after"\' >>/ram/p.bas', 'echo \'40 play "c Z"\' >>/ram/p.bas', 'basic /ram/p.bas; echo status $status',
          'echo \'10 play 24, "c"\' >/ram/q.bas; basic /ram/q.bas', 'echo \'10 sound "note 3 72": sound "level 3 90"\' >/ram/r.bas; basic /ram/r.bas; echo r $status'
        ].map(l => '\u0101' + l + '\r').join('') };
      },
      expect: ['basic /ram/p.bas; echo status $status\non\nafter\nplay: c Z: channel 0: what is Z\n/ram/p.bas:4: channel 0: what is Z\nstatus 1\n%',
        'basic /ram/q.bas\n/ram/q.bas:1: illegal function call\n%', 'echo r $status\nr\n%'],
      // (The key-ons, each with its channel's key code then: C4 D4 E4 on 0 a 16th apart at 240 (12.5 ticks), C5 on
      // 2, the score's G3 on 1 (B), SOUND's C5 on 3)
      check(m) {
        const kc = [], ons = [];
        for (const [, r, v] of m.ym.writes) { if (r >= 0x28 && r < 0x30) kc[r & 7] = v; if (r === 0x08 && (v & 0x78)) ons.push((v & 7) + ':' + (kc[v & 7] || 0).toString(16)); }
        const want = ['0:3e', '0:41', '0:44', '2:4e', '1:38', '3:4e'], got = ons.slice(-want.length);
        return got.join(' ') === want.join(' ') ? [] : ['the key-ons (channel:key code): ' + got.join(' ') + ', not ' + want.join(' ')];
      },
    },
    {
      name: 'bawin', what: 'BASIC as a window\'s shell: a card\'s /lib/shell naming /bin/basic -l, init\'s in window 0 and in a window made (Ctrl-] c: $window, ENV$): the prompt, a BASIC line and an rc line in each',
      init: 'init', cycles: 200e6,
      get machine() {
        return { sd: shellCard('/bin/basic -l', 'shellbas'), input: '\u0101? 1+2\r' + '\u0101echo $window\r' + '\u0101\x1dc' +
          '\u0101echo $window\r' + '\u0101? env$("window")\r' + '\u0101x=2: ? x*21\r' };
      },
      expect: ['0:/> ? 1+2\n 3 \n0:/> echo $window\n\n0:/> ', '0:/> echo $window\n1\n0:/> ? env$("window")\n1\n0:/> x=2: ? x*21\n 42 \n0:/> '],
    },
  ],
};
