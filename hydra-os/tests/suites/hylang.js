// ****************************************************************************
// hylang.js - hylang's tests.  (tests.js, the index: the suites in
// their order; ../lib: the helpers they share)
'use strict';
const fs = require('fs');
const path = require('path');
const crypto = require('crypto');
const hyfuzz = require('../hyfuzz.js');
const { MODULES, RC_LINES, shellCard, hylangCard, typed, clockOf, ticksAt } = require('../lib/common.js');
const TESTS = path.join(__dirname, '..');   // (The tests' folder: their fixtures')

// hylang as the shell (hysh): the rc test's lines that stand alone at hylang -l's prompt (each runs in an rc of its own:
// not those that use what an earlier line set, $x or greet, nor $task, rc's own, nor a block first, which is hylang's);
// then the shell's own: hylang's lines, cd (the prompt follows), $status and status, bind and unmount in hylang's own
// namespace (an rc line after sees it), a usage, rc's not found, & and $apid, Ctrl-C to cat (rc's), exit
const HYSH_RC = RC_LINES.filter(([l]) => l[0] !== '{' &&
  !/^(echo \$"x|echo x\^|echo \$x\(2-\)|rc -c 'echo sub|whatis greet|whatis echo x|eval echo evaled|echo \$task)/.test(l));
const HYSH_LINES = [
  ['(+ 1 2)', '=> 3'], ['(map (fn {x} {* x x}) {1 2 3})', '=> {1 4 9}'], ['cd /rom/lib', null, '/rom/lib'], ['pwd', '/rom/lib'],
  ['ls | wc -l', '     15'], ['cmp namespace profile >/dev/null', null], ['(+ status 0)', '=> 1'], ['echo $status', '1'],
  ['cd /none', '/none: not found'], ['bind -x a b', 'usage: bind [-abcz] new old'], ["bind -a '#n' /mnt", null], ['ls -U /mnt', 'null\nzero\nkmesg'],
  ['unmount /mnt', null], ['ls -U /mnt', null], ['nosuch', 'rc: nosuch: not found'], ['sleep 1 &', null], ['echo $#apid', '1'],
  ['cd', null, '/'],
];

// danlang's suite in parts (the hysuite tests), so that -j runs them side by side: each part is run.dl itself with
// its list of the suite's files cut to the part's (its harness, its counting and its status are run.dl's own), and
// the parts' files together are run.dl's, in its order.  Nearly all the suite's time is eval.dl's tail loops (50,000
// steps each, 0.2-0.8 billion cycles apiece), so eval.dl is cut too, on the card (the file itself unchanged): eval1.dl
// up to its first cut, then a piece from each cut (a line that starts with it, found once) to the next.  checks: a
// part's count (the suite's: 1,337); about: more of what it checks
const HYSUITE_CUTS = { eval: ['(fun {ev-loop n}', '(fun {ev-loop-do n}', '(fun {ev-loop-let n}', '(fun {ev-loop-eval n}', '(fun {ev-sum-to n acc}'] };
const HYSUITE_PARTS = [
  { files: ['reader', 'eval1', 'eval2'], checks: 187, about: 'run.dl a script, args its name, its status; with its harness, loaded from a card: load reads a file an item at a time, refilled as it goes; a load nested in another' },
  { files: ['eval3'], checks: 1 },
  { files: ['eval4'], checks: 1 },
  { files: ['eval5'], checks: 3 },
  { files: ['eval6', 'scope', 'control', 'errors', 'lists', 'strings', 'numbers', 'math', 'hashes', 'types', 'io', 'system', 'bits', 'buffers', 'library'], checks: 1348,
    about: 'danlang\'s library, hylang\'s from its snapshot (globals.dl) and the ROM disk\'s /lib/hylang (dice.dl and screen.dl, where load finds a bare name, and use); files written on the card, programs run, the clock the time chip\'s' },
];
// A part's own files for the card: part.dl (run.dl with the part's list) and the pieces it names of a file that's cut
function hysuiteFiles(part) {
  const dir = path.join(TESTS, 'hylang'), run = fs.readFileSync(path.join(dir, 'run.dl'), 'latin1'), list = /\{"reader" [^}]*\}/;
  if (!list.test(run)) throw new Error('tests/hylang/run.dl: its list of files ({"reader" ...}) not found');
  const all = run.match(list)[0].slice(1, -1).split(' ').map(s => s.replace(/"/g, ''));
  const pieces = {};                                          // ('eval3': its text)
  for (const [f, cuts] of Object.entries(HYSUITE_CUTS)) {
    const lines = fs.readFileSync(path.join(dir, f + '.dl'), 'latin1').split('\n');
    const at = cuts.map(c => {
      const k = lines.map((l, i) => l.startsWith(c) ? i : -1).filter(i => i >= 0);
      if (k.length !== 1) throw new Error('tests/hylang/' + f + '.dl: the cut "' + c + '" found ' + k.length + ' times, not once');
      return k[0];
    });
    if (at.some((k, i) => i && k <= at[i - 1])) throw new Error('HYSUITE_CUTS.' + f + ': not in the file\'s order');
    [0, ...at, lines.length].forEach((k, i, a) => { if (i < a.length - 1) pieces[f + (i + 1)] = lines.slice(k, a[i + 1]).join('\n'); });
  }
  const named = HYSUITE_PARTS.flatMap(p => p.files).map(n => n.replace(/\d+$/, ''));
  const whole = named.filter((n, i) => n !== named[i - 1]);
  if (whole.join(' ') !== all.join(' ') || HYSUITE_PARTS.flatMap(p => p.files).filter(n => /\d$/.test(n)).join(' ') !== Object.keys(pieces).join(' '))
    throw new Error('HYSUITE_PARTS: not run.dl\'s files (' + all.join(' ') + ') in its order, each cut file\'s pieces in theirs');
  const files = { 'part.dl': run.replace(list, '{' + part.files.map(f => '"' + f + '"').join(' ') + '}') };
  for (const n of part.files) if (pieces[n] !== undefined) files[n + '.dl'] = pieces[n];
  return files;
}

// hyready's, typed at hylang: keys, the console's lines and a command's output waited for at once ([what's typed, what's
// printed, its value, the keys typed at it])
const HYREADY_LINES = [
  ['(use "events")', '', 'NIL'],
  ['(ready [:keys] 0.1)', '', 'NIL'],
  ['(list (ready [:keys] 20) (key))', '', '{{:keys} \\k}', '\u0100k'],
  ['(ready [:keys])', '', 'NIL'],
  ['(do (def {l} (ready [stdin] 20)) (list (len l) (read-line (fst l)) (ready [stdin])))', 'a line\n', '{1 "a line" NIL}', '\u0100a line\r'],
  ['(ready [stdin :keys] 0.1)', '', 'NIL'],
  ['(def {p} (sh-open "sleep 2; echo hi"))', '', 'NIL'],
  ['(on p :ready (fn {s d} {do =(l (read-line s)) (print l) (if l NIL (do (off s :ready) (close s) (stop-events)))}))', '', 'NIL'],
  ['(on :keys :press (fn {s k} {print k}))', '', 'NIL'],
  ['(run-events)', 'x\nhi\nNIL\n', 'NIL', '\u0100x'],
  ['(run-events)', '', 'Error: interrupted', '\u0100\x03'],
  ['(off :keys :press)', '', 'NIL'],
  ['(def {p} (sh-open "sleep 2"))', '', 'NIL'],
  ['(ready [p] 20)', '', 'Error: interrupted', '\u0100\x03'],
  ['(close p)', '', '130'],
  ['(run-events)', '', 'NIL'],
];

// hylang's lines (the hylang test's): each typed at its prompt, what it prints (=> ...; none: it wants more), and its
// prompt if it isn't hylang> (the closers wanted)
const HYLANG_LINES = [
  ['42', '42'], ['', 'NIL'], ['1 2 3', 'Error: S-Expression starts with incorrect type. Got Number, Expected Function.'],
  ['(+ 1 2)', '3'], ['+ 1 2', '3'],
  ['{a B :C T nil exit () {} [] [1 2]}', '{a b :c T NIL exit NIL NIL (list) (list 1 2)}'],
  ['{"a\\nb" "\\e[1m\\x01\\x7f" """x"y""" "" """""" "\\x41\\x4a2" "tab\\there" "\\\\\\""}',
    '{"a\\nb" "\\e[1m\\x01\\x7F" "x\\"y" "" "" "AJ2" "tab\\there" "\\\\\\""}'],
  ['{\\a \\A \\space \\( \\] \\lf \\LineFeed \\line-feed \\null \\\\ \\" \\; \\escape \\del \\x}',
    '{\\a \\A \\space \\lparen \\rbracket \\lf \\lf \\lf \\null \\backslash \\quote \\semicolon \\escape \\delete \\x}'],
  ['{?(c a b) ?{c} =(x 1) :(y 2) #(z) @({x} {x}) .(f l) ~("s") ?x a:b :}',
    '{(if c a b) {if c} (set x 1) (def y 2) (hash-create z) (fn {x} {x}) (unpack f l) (format "s") ?x a:b :}'],
  ['{$HOME $Mixed_Case $}', '{(env "HOME") (env "Mixed_Case") $}'],
  ['{1 -2 +3 16383 -16384 1_000 1_ +_1 007 -0 - + 1+ -_ 1a _1 #x10 1.5}', '{1 -2 3 16383 -16384 1000 1 1 7 0 - + 1+ -_ 1a _1 16 1.5}'],
  ['{a ; a comment'], ['b}', '{a b}', '\t} <'], ['(list 1'], ['{b', undefined, '\t) <'], ['c})', '{1 {b c}}', '\t)} <'],
  ['"""x'], ['y"""', '"x\\ny"', '\t""" <'],
  ['(1 2]', 'Error: Closed a list without opening: )'], [')', 'Error: Closed a SExpr without opening: '],
  ['{a)', 'Error: Closed a SExpr without opening: }'], ['[a}', 'Error: Closed a QExpr without opening: ]'],
  ['f(x)', 'Error: \'f\' touches \'(\': put a space between them'], ['x[1]', 'Error: \'x\' touches \'[\': put a space between them'],
  ['+#(a)', 'Error: \'+#\' touches \'(\': put a space between them'],
  ['$(x)', 'Error: \'$(\' isn\'t danlang: $name is the environment\'s variable'], ['"\\q"', 'Error: Unknown escape sequence \\q'],
  ['"abc', 'Error: Newlines are not allowed in regular strings'], ['"\\x"', 'Error: \\x needs a hex digit'],
  ['\\zzz', 'Error: Unknown character name \\zzz'], ['\\', 'Error: A character needs a name'],
  ['70000', '70000'], ['{1/2 6/4 -#b101 #[01]11 #16rff 0.50 1/x #<x01 #c+-}', '{1/2 3/2 -5 3 255 0.5 1/x 16 -2}'],
  ['1/0', 'Error: Division by zero: 1/0'],
  ['('.repeat(100)], ['('.repeat(100), undefined, '\t' + ')'.repeat(100) + ' <'],
  ['('.repeat(55) + '1' + ')'.repeat(55), undefined, '\t' + ')'.repeat(200) + ' <'],
  [')'.repeat(100), undefined, '\t' + ')'.repeat(200) + ' <'], [')'.repeat(100), '1', '\t' + ')'.repeat(100) + ' <'],
  ['('.repeat(100)], ['('.repeat(100), undefined, '\t' + ')'.repeat(100) + ' <'],
  ['('.repeat(56), 'Error: Too deep: more than 255 brackets open', '\t' + ')'.repeat(200) + ' <'],
  ['(def {x} 10)', 'NIL'], ['(* x x)', '100'],
  ['(fun {fact n} {if (zero? n) 1 (* n (fact (- n 1)))})', 'NIL'], ['(fact 7)', '5040'],
  ['(fun {loop n} ?{(zero? n) :done (loop (- n 1))})', 'NIL'], ['(loop 16000)', ':done'],
  ['(fun {deep n} ?{(zero? n) 0 (+ 1 (deep (- n 1)))})', 'NIL'], ['(deep 1000)', '1000'],
  ['(deep 3000)', 'Error: Too deep: more than 2500 calls nested'],
  ['undefined-thing', 'Error: Unbound Symbol \'undefined-thing\''],
  ['((fn {a b c} {+ a b c}) 1)', '<function>(fn {b c} {+ a b c})'], ['(((fn {a b c} {+ a b c}) 1) 2 3)', '6'],
  ['((eq 1) 1)', 'T'], ['(repr (eq 1))', '"<function>(eq 1)"'], ['eq', '<function>(eq)'],
  ['(len {1} 2)', 'Error: \'len\' takes 1 argument, not 2'], ['((fn {x} {x}) 1 2)', 'Error: The function takes 1 argument, not 2'],
  ['((fn {x} {&_}) 1 2 3)', '{2 3}'], ['((fn {} {&2}) :a :b)', ':b'],
  ['(let {{a 1} {b (+ a 1)}} (+ a b))', '3'], ['(do (def {wi} 0) (while (< wi 5) =(wi (+ wi 1))) wi)', '5'],
  ['(output-of (dotimes {i 3} (write i)) (each print {:a :b}))', '"012:a\\n:b\\n"'],
  ['(try (error "x" :e) (list &err &code))', '{"x" :e}'], ['(try (+ 1 2) 0)', '3'],
  ['(map (fn {x} {* x x}) (range 5))', '{0 1 4 9 16}'], ['(format "{} + {} = {}" 1 2 (+ 1 2))', '"1 + 2 = 3"'],
  ['(+ "n=" 5 \\space :a)', '"n=5 :a"'], ['(cmp {1 2} {1 3})', '-1'], ['(eq {1 "a" (b)} {1 "a" (b)})', 'T'],
  ['(fun {mk n} {fn {x} {+ x n}})', 'NIL'], ['((mk 5) 1)', '6'],
  ['(def {my-if} (fexpr {c a b} {if (eval c) (eval a) (eval b)}))', 'NIL'], ['(my-if NIL (error "no") 2)', '2'],
  ['(/ 7 0)', 'Error: Division by zero.'], ['(* 200 200)', '40000'],
  ['(fun {inf} {inf})', 'NIL'],
  ['(filter (fn {x} {> x 1}) {1 2 3})', '{2 3}'], ['(foldr - 0 {1 2 3})', '2'], ['((foldl +) 0 {1 2})', '3'],
  ['(list (any? neg? {1 -1}) (all? pos? {}) (find neg? {1 -2}) (count neg? {-1 2 -3}) (sum {1 2 3}) (product {2 3}))', '{T T -2 2 6 6}'],
  ['(map 5 {1})', 'Error: S-Expression starts with incorrect type. Got Number, Expected Function.'],
  ['(sort {T {2} :c 1 {1 2} {1} x "s"})', '{1 "s" :c x {1} {1 2} {2} T}'], ['(sort (range 12) >)', '{11 10 9 8 7 6 5 4 3 2 1 0}'],
  ['(sort {{1 :a} {0 :x} {1 :b}} (fn {x y} {< (fst x) (fst y)}))', '{{0 :x} {1 :a} {1 :b}}'], ['(sort {1 2} (fn {x y} {error "cmp"}))', 'Error: cmp'],
  ['(list (subset {1 2 3 4} 1 2) (index-of "hello" \\l) (last-index-of {1 2 3 2} 2))', '{{2 3} 2 3}'],
  ['(list (gensym) (gensym "TMP") (to-atom "AB") (to-atom 5) (< (random 6) 6))', '{g__1 tmp__2 :ab :5 T}'],
  ['(* 99999999999 99999999999)', '9999999999800000000001'],
  ['(list (/ 7 2) (* 1.5 2) (+ 1/2 0.5) (- 0 12345678901234567890) (* (complex 0 1) (complex 0 1)))', '{7/2 3 1 -12345678901234567890 -1}'],
  ['(list (to-str 255 "x") (to-str -7 "#m") (val "#zHYDRA") (to-fixed 2/3) (truncate -7/2) (fib 100))', '{"FF" "#mst" 30157606 0.6666666666 -3 354224848179261915075}'],
  ['(list (shl 1 40) (bit-and -1 #xffff) (hex 255 4) (bin 5) (lo -1) (word 52 18))', '{1099511627776 65535 "00FF" "101" 255 4660}'],
  ['(error-code (bit-and 1.5 1))', ':inval'], ['(< (random 100000000000000000000000) 100000000000000000000000)', 'T'],
  ['(list (str-split "a,b;;c" {"," ";"}) (str-upper "hi") (char-at "abc" 1) (str-pad-left "7" 3 "0") (code-char 66))',
    '{{"a" "b" "" "c"} "HI" \\b "007" \\B}'],
  ['(list (str-trim " x ") (str-replace "a-b" "-" "+") (str-join {1 "a" :b} ",") (str-repeat "ab" 2) (alpha? "ab"))',
    '{"x" "a+b" "1,a,:b" "abab" T}'],
  ['(def {h} (hash-create {{:a 1} {"s" (+ 1 1)} {2 :two} :t}))', 'NIL'], ['h', '<hash>{{:a 1} {"s" 2} {2 :two} :t}'],
  ['(list (h "s") (hash-get h 2.0) (hash-keys h) (len h) (from# (hash-clone h {:b 3})))',
    '{2 :two {:a "s" 2} 3 {{:a 1} {"s" 2} {2 :two} {:b 3} :t}}'],
  ['(def {o} (to# {{:n 1} {:inc (fn {} {hash-put &0 {:n (+ (&0 :n) 1)}})} {:k 7 :__private}}))', 'NIL'],
  ['(list (o :inc) (hash-call o :inc) (o :n) (eq o (hash-clone o)))', '{1 2 3 T}'],
  ['(o :k)', 'Error: hash-get error: cannot access private hash entry'],
  ['(do (hash-lock h) (hash-put h {:new 1}))', 'Error: hash-put error: cannot add new entries to a locked hash'],
  ['(list (read "1 {2} (+ 3)") (platform) (hydra?) (tick-rate) (date 0) (seconds-of 2024 2 29))',
    '{{1 {2} (+ 3)} :hydra T 200 "2000-01-01 00:00:00" 762480000}'],
  ['(list (sh-out "echo hi there") (sh "exit 3") (sh-out "sort" "b\\na\\n"))', '{"hi there\\n" 3 "a\\nb\\n"}'],
  ['(output-of (print-to stdout "a" 1) (write-to stdout "b") (save {1 "s" {} #({{:k 2}})}))',
    '"a 1\\nb{1 \\"s\\" {} (hash-create {{:k 2}})}\\n"'],
  ['(do (setenv :hyt "v") (list (env "hyt") $hyt (unsetenv "hyt") (env "hyt")))', '{"v" "v" NIL NIL}'],
  ['(list (error-code (read-file "/nope")) (error-message (open "/nope")) (type-of stdin))', '{:noent "/nope: not found" :stream}'],
];
// hylang -g's lines (a collection before every allocation)
const HYLANG_G = [
  ['{"a" "b" (c d) [e f] $G :h \\i 123 "c\\x41"}', '{"a" "b" (c d) (list e f) (env "G") :h \\i 123 "cA"}'],
  ['(fun {fact n} {if (zero? n) 1 (* n (fact (- n 1)))})', 'NIL'], ['(fact 7)', '5040'],
  ['(map (fn {x} {* x x}) (range 5))', '{0 1 4 9 16}'], ['(let {{a 1} {b (+ a 1)}} (list a b))', '{1 2}'],
  ['(output-of (each {c "ab"} (write c ".")))', '"a.b."'], ['(try (error "x") &err)', '"x"'],
  ['(sort {3 1 2} >)', '{3 2 1}'], ['(filter (fn {x} {> x 1}) {1 2 3})', '{2 3}'], ['(foldr cons {} {1 2})', '{1 2}'],
  ['(list (subset {1 2 3} 1) (to-atom "x"))', '{{2 3} :x}'],
  ['(list (* 99999999999 99999999999) (/ 7 2) (+ 0.5 0.25) (/ (complex 1 2) (complex 3 4)) (to-str 1/2 "#b"))', '{9999999999800000000001 7/2 0.75 11/25+2/25i "#b0.1"}'],
  ['(list (val "#[01]101") (fib 100) (shl -3 70) (to-fixed 1/3 5))', '{5 354224848179261915075 -3541774862152233910272 0.33333}'],
  ['(def {g} (to# {{:a "x"} {:b {1 2}} :t}))', 'NIL'],
  ['(list (g :b) (from# (hash-clone g {:c 3})) (str-split "a b" " ") (str-upper \\q))', '{{1 2} {{:a "x"} {:b {1 2}} {:c 3} :t} {"a" "b"} \\Q}'],
  ['(do (def {bg} (buffer "abc")) (buffer-copy bg 1 (buffer {9 8})) (bytes bg))', '{97 9 8}'],
  ['(list (from-bytes (buffer {104 105})) (bg 2) (buffer 2 7))', '{"hi" 8 <buffer>{7 7}}'],
];
// hyspeed's: functions to time, then pairs of lines, each timed from its echo to its value (the same length), so
// the REPL's work and the serial line's drop out of their difference
const HYBUDGET_SETUP = ['(fun {two a b} {a})', '(fun {id x} {x})', '(fun {tl n} {if (zero? n) :done (tl (- n 1))})',
  '(fun {c2 n} {if (zero? n) :done (do (two 1 2) (c2 (- n 1)))})', '(fun {c0 n} {if (zero? n) :done (do 1 (c0 (- n 1)))})',
  '(fun {pl n} {if (zero? n) :done (do n n n n n n n n n n (pl (- n 1)))})',
  '(fun {pc n} {if (zero? n) :done (do 1 1 1 1 1 1 1 1 1 1 (pc (- n 1)))})', '(def {l1k} (range 1000))', '(def {l10} (range 10))'];
// (:w2 an untimed call of c2 just before its pair: its first, which may need a page of frames of two (a collection),
// so the pair's c2 is a call's cost alone; :wm, an untimed map of l1k before map's pair, for the same: the bytecode
// machine makes no frames, so its collections come at other lines)
const HYBUDGET_LINES = [['(list :t0 (tl 100))', '{:t0 :done}'], ['(list :t1 (tl 1100))', '{:t1 :done}'],
  ['(list :w2 (c2 500))', '{:w2 :done}'], ['(list :c0 (c0 500))', '{:c0 :done}'], ['(list :c2 (c2 500))', '{:c2 :done}'],
  ['(list :p0 (pc 500))', '{:p0 :done}'], ['(list :p1 (pl 500))', '{:p1 :done}'], ['(list :wm (zero? (len (map id l1k))))', '{:wm NIL}'],
  ['(list :m0 (zero? (len (map id l10))))', '{:m0 NIL}'], ['(list :m1 (zero? (len (map id l1k))))', '{:m1 NIL}'],
  // (The events', a library loaded here, after the rest are timed: a collection's longer with it)
  ['(list :u0 (use "events"))', '{:u0 NIL}'], ['(list :u1 (on :door :open (fn {s d} {NIL})))', '{:u1 NIL}'],
  ['(list :u2 (fun {sg n} {dotimes {i n} (signal :door :open i)}))', '{:u2 NIL}'], ['(list :u3 (sg 3) (run-events))', '{:u3 NIL NIL}'],
  ['(list :s0 (sg 10))', '{:s0 NIL}'], ['(list :s1 (sg 60))', '{:s1 NIL}'], ['(list :we (run-events))', '{:we NIL}'],
  ['(list :e0 (sg 10) (run-events))', '{:e0 NIL NIL}'], ['(list :e1 (sg 60) (run-events))', '{:e1 NIL NIL}'],
  ['(list :kw (num? (clock)))', '{:kw T}'], ['(list :k0 (dotimes {i 1} (clock)))', '{:k0 NIL}'], ['(list :k1 (dotimes {i 21} (clock)))', '{:k1 NIL}'],
  // (A closed scope of 50 names, a page's having some 180, twice: what the system does now and then is 600 cycles a
  // name of one, and 300 of two, and more of them come to a collection; a run in one)
  ['(def {nms} {+ - * / def fun fn if do let and or while each dotimes eval read list cons join head tail take drop len})', 'NIL'],
  ['(def {nms} (join nms {fst snd last map filter min max sum eq cmp not zero? abs sort try error 1+ 1- in? nth repr}))', 'NIL'],
  ['(list :n0 (dotimes {i 2} (last      nms)))', '{:n0 NIL}'], ['(list :n1 (dotimes {i 2} (new-scope nms)))', '{:n1 NIL}'], ['(def {sc} (new-scope nms))', 'NIL'],
  ['(list :wr (dotimes {i 9} (sc {(+ 1 2)})))', '{:wr NIL}'],   // (Untimed, for the same as :w2: the collection these come to, here)
  ['(list :r0 (dotimes {i 1} (sc {(+ 1 2)})))', '{:r0 NIL}'], ['(list :r1 (dotimes {i 201} (sc {(+ 1 2)})))', '{:r1 NIL}']];
const hyBudget = (what, k0, k1, per, max) => ({ what, from: HYBUDGET_LINES[k1][0], to: '=> ' + HYBUDGET_LINES[k1][1],
  minus: [HYBUDGET_LINES[k0][0], '=> ' + HYBUDGET_LINES[k0][1]], per, max });
// hylabels': a function of N tests one after another, 3 of the compiler's labels each and 1 more (VC_LABS, vm.inc: 200; 80
// till January 2027), run for every value, and timed beside one of 26 (79 labels): it's compiled if each of its tests
// takes no longer.  67 are past the limit (202): right still, but left to the evaluator
const HYLABELS = [26, 27, 42, 43, 66, 67];
const hyLabels = () => HYLABELS.map(n => '(fun {f' + n + ' x} {do =(r 0)\n' +
  Array.from({ length: n }, (_, i) => '  (if (== x ' + i + ') (set! {r} ' + (1000 + 7 * i) + '))').join('\n') + '\n  r})\n').join('') +
  '(fun {bad f n} {do =(b 0) (dotimes {x (+ n 2)} (if (not (== (f x) (if (< x n) (+ 1000 (* 7 x)) 0))) (set! {b} (+ b 1)))) b})\n' +
  '(fun {time f k} {do =(from (ticks)) (dotimes {i k} (f i)) (- (ticks) from)})\n' +
  HYLABELS.map(n => '(print "wrong" ' + n + ' (bad f' + n + ' ' + n + '))\n').join('') +
  '(def {t26} (time f26 900))\n' +
  HYLABELS.slice(1, -1).map(n => '(print "as quick" ' + n + ' (< (* 26 (time f' + n + ' 900)) (* ' + n + ' t26 1.5)))\n').join('');
// The hyread test's card files: big9.txt (CR LF lines, over 8K, its last line with no end), big20.txt (LF lines, over
// 16K: some empty, some with a CR inside, its last ended by a CR alone), long.txt (a line past a string's 8,184
// bytes); big.hl, a large source (100 definitions, each with a comment, a long name, a long string: 32K, so the
// reader's text, 4K, is refilled in all of them), and comm.hl (16K of comments); rl.hl, the script
function hyReadFiles() {
  let a = '', b = '', i = 0;
  while (a.length < 9500) { a += 'Line ' + i + ' of the first file, CR LF ended: ' + 'abcdefghij'.repeat(i % 5) + '\r\n'; i++; }
  a += 'the last, no end';
  for (i = 0; b.length < 20000; i++) b += (i % 7 === 3 ? '' : 'second ' + i + (i % 11 === 5 ? ' a lone \r CR inside' : '') + ' ' + 'xyz'.repeat(i % 13)) + '\n';
  b += 'ends with a CR\r';
  let s = '; big.hl - the hyread test\'s large source (tests.js: hyReadFiles), read and defined; its check at its end\n';
  for (i = 0; i < 100; i++) {
    s += '; ' + ('Function ' + i + ' of the large source, its comment long enough to cross a refill now and then. ').repeat(1 + i % 3) + '\n';
    s += '(def {' + HYREAD_NAME(i) + '} (fn {a} {list a ' + i + ' "' + HYREAD_TEXT(i) + '" :k' + i + ' ' + (i * 37 % 1000) + '.5}))\n';
  }
  s += '(def {big-check} (list ' + HYREAD_CALLS.map(k => '(' + HYREAD_NAME(k) + ' 7)').join(' ') + '))\n';
  let c = '';
  while (c.length < 16000) c += '; A comment line of about sixty characters, every one of them read.\n';
  return {
    'big9.txt': a, 'big20.txt': b, 'long.txt': 'short\n' + 'L'.repeat(9000) + '\nafter\n', 'big.hl': s, 'comm.hl': c + '(def {comm-check} :read)\n',
    'rl.hl': ['(def {show} (fn {p} {do =(ls (read-lines p)) (print "==" p (len ls)) (each (fn {l} {print (len l) l}) ls) (print "==end")}))',
      '(show "big9.txt")', '(show "big20.txt")',
      '(print "==long" (try (read-lines "long.txt") (list "caught" &err)))',
      '(dotimes {i 20} (try (read-lines "long.txt") NIL))',
      '(print "==after" (len (read-lines "big9.txt")))',
      '(print "==file" (try (read-file "big9.txt") (list "caught" &err)))',
      '(write-file "e.txt" "")', '(print "==empty" (read-lines "e.txt"))',
      '(print "==dir" (try (read-lines "/sd/0") (list "caught" &err)))',
      '(print "==none" (try (read-lines "nothere.txt") (list "caught" &err)))',
      '(print-to stderr "<big")', '(load "big.hl")', '(print-to stderr "big>")', '(print "==big" big-check)',
      '(print-to stderr "<comm")', '(load "comm.hl")', '(print-to stderr "comm>")', '(print "==comm" comm-check)', '(print "==done")',
      ''].join('\n'),
  };
}
const HYREAD_NAME = i => 'big-' + 'x'.repeat(i * 7 % 90) + '-' + i;
const HYREAD_TEXT = i => ('text ' + i + ' ').repeat(1 + i % 12);
const HYREAD_CALLS = [0, 1, 57, 98, 99];
// Its output checked: each file's lines as read-lines gave them (the count, then each line's length and text) against
// the file's own (LF or CR LF ends, a CR before a LF dropped; the console's output has no CRs)
function hyReadCheck(out, files) {
  const f = [];
  for (const n of ['big9.txt', 'big20.txt']) {
    const t = files[n], want = t.split('\n');
    if (want[want.length - 1] === '') want.pop();
    want.forEach((l, k) => { if (l.endsWith('\r') && (k < want.length - 1 || t.endsWith('\n'))) want[k] = l.slice(0, -1); });
    const lines = out.split('\n'), at = lines.findIndex(l => l.startsWith('== ' + n + ' '));
    if (at < 0) { f.push(n + ': not read'); continue; }
    const count = +lines[at].split(' ')[2];
    if (count !== want.length) f.push(n + ': ' + count + ' lines, not ' + want.length);
    let bad = 0;
    for (let k = 0; k < want.length; k++) {
      const got = lines[at + 1 + k] || '', sp = got.indexOf(' ');
      if (+got.slice(0, sp) !== want[k].length || got.slice(sp + 1) !== want[k].replace(/\r/g, '')) {
        if (bad++ < 3) f.push(n + ': line ' + (k + 1) + ': ' + JSON.stringify(got) + ', not ' + want[k].length + ' ' + JSON.stringify(want[k]));
      }
    }
    if (bad > 3) f.push(n + ': ' + bad + ' lines wrong');
    if (lines[at + 1 + want.length] !== '==end') f.push(n + ': more lines than the file has');
  }
  const big = '==big {' + HYREAD_CALLS.map(k => '{7 ' + k + ' "' + HYREAD_TEXT(k) + '" :k' + k + ' ' + (k * 37 % 1000) + '.5}').join(' ') + '}\n';
  if (!out.includes(big)) f.push('big.hl\'s check not ' + JSON.stringify(big));
  return f;
}
// hyhydra's lines with a collection before every allocation (hylang -g): each Hydra built-in that makes values, and
// sys- functions (bound as they're looked up, their values made); a third item, what's written before the value
const HYHYDRA_G = [
  ['(list ((sysinfo) :abi) (errstr :noent))', '{2 "not found"}'],
  ['(list ((task-info (pid)) :name) (any? (fn {x} {== (x :name) "cons"}) (ps)))', '{"hylang" T}'],
  ['(do (def {b} (bank-alloc 1)) (bank-write b 0 {1 2 3}) (bank-read b 0 3))', '{1 2 3}'],
  ['(list ((find (fn {e} {== (e :old) "/rom"}) (ns)) :new) ((free) :ram) (hold (list 1 2)))', '{"#fx/" ' + MODULES * 128 + ' {1 2}}'],
  ['(list (== (sys-getpid) (pid)) (sys-env-put 255 "hy-g" "gv") (sys-env-get 255 "hy-g") ((sys-stat "hydra.hl") :name) sys-ticks)',
    '{T NIL {2 "gv"} "hydra.hl" <function>(sys :ticks)}'],
  ['(do (sys-puts "put, ") (sys-putc \\s) (sys-puthex 171) (sys-putc 10))', 'NIL', 'put, sAB\n'],
  ['(sys-write 1 {104 105 10})', '3', 'hi\n'],
];
// hyevents' lines at the prompt, after its script (tests/hyhydra/hyevents.hl: not events.hl, which use would find in the script's folder): [what's typed, what's shown before its value (null: no
// value shown), its value, what's typed while it runs (each \u0100 a pause), the tick count as its Enter is read].  Keys as events, raw;
// what's printed seen while the program waits (for events, a time, a key: before what another task says meanwhile);
// Ctrl-C as one, asked for: while the program waits, and during a loop, where the first waits for run-events and a second is the ordinary
// error; not asked for, the ordinary error; the program's own note.  Then the tick count's turns: past what (ticks) can say (15 bits) and
// past the count's own low 16, a sleep-until and timers over each; and a timer due while nothing looked, 200 s on (its two lines 100 s
// each: a sleeper's wake time is within 16 bits), and one 500 s on, more than the 16 bits' turn: neither sooner nor later
const HYEVENTS_LINES = [
  ['(use "events")', '', 'NIL'],
  ['(fun {hy-loop n} {if (zero? n) :done (hy-loop (- n 1))})', '', 'NIL'],
  ['(on :keys :press (fn {s k} {do (print s (repr k)) (if (eq k \\q) (stop-events))}))', '', 'NIL'],
  ['(run-events)', ':keys \\a\n:keys :up\n:keys \\q\n', 'NIL', '\u0100a\u0100\x1b[A\u0100q'],
  ['(run-events)', '', 'Error: interrupted', '\u0100\x03'],
  ['(run-events 0.1)', '', 'NIL'],
  ['(fun {soon} {do (sh "{sleep 1; echo between} &") NIL})', '', 'NIL'],
  ['(do (soon) (signal :keys :press \\w) (run-events))', ':keys \\w\nbetween\n:keys \\q\n', 'NIL', '\u0100\u0100\u0100\u0100\u0100\u0100\u0100\u0100\u0100q'],
  ['(do (soon) (after 0 (fn {} {print :one})) (run-events 3))', ':one\nbetween\n', 'NIL'],
  ['(do (soon) (print :one) (sleep 3))', ':one\nbetween\n', 'NIL'],
  ['(do (soon) (print :one) (sleep-until (+ (ticks) 600)))', ':one\nbetween\n', 'NIL'],
  ['(do (soon) (print :one) (while (not (key?)) 1) (key))', ':one\nbetween\n', '\\k', '\u0100\u0100\u0100\u0100\u0100\u0100\u0100\u0100\u0100k'],
  ['(off :keys :press)', '', 'NIL'],
  ['(run-events)', '', 'NIL'],
  ['(on :notes :interrupt (fn {s d} {do (print s d) (stop-events)}))', '', 'NIL'],
  ['(run-events)', ':notes NIL\n', 'NIL', '\u0100\x03'],
  ['(on :keys :press (fn {s k} {print k}))', '', 'NIL'],
  ['(run-events)', 'a\n:notes NIL\n', 'NIL', '\u0100a\u0100\x03'],
  ['(off :keys :press)', '', 'NIL'],
  ['(on :keys :press (fn {s k} {do (print k) (stop-events)}))', '', 'NIL'],
  ['(run-events)', 'b\n', 'NIL', '\u0100b'],
  ['(off :keys :press)', '', 'NIL'],
  ['(hy-loop 30000)', '', ':done', '\u0100\x03'],
  ['(run-events)', ':notes NIL\n', 'NIL'],
  ['(hy-loop 120000)', '', 'Error: interrupted', '\u0100\x03\u0100\x03'],
  ['(run-events)', ':notes NIL\n', 'NIL'],
  ['(off :notes :interrupt)', '', 'NIL'],
  ['(on :notes 16 (fn {s d} {do (print :sixteen) (stop-events)}))', '', 'NIL'],
  ['(do (note (pid) 16) (run-events))', ':sixteen\n', 'NIL'],
  ['(run-events)', '', 'Error: interrupted', '\u0100\x03'],
  ['(clear-events)', '', 'NIL'],
  ['(def {c} 0)', '', 'NIL'],
  ['(fun {took a b} {do =(d (- (clock) c)) (and (>= d a) (< d b))})', '', 'NIL'],
  ['(fun {nap-until n} {do (def {c} (clock)) (sleep-until (+ (ticks) n)) (took 0.19 1.2)})', '', 'NIL'],     // (Up to a second more: a collection)
  ['(fun {say-in s x} {after s (fn {} {print x})})', '', 'NIL'],
  ['(fun {two} {do (def {c} (clock)) (say-in 0.3 :late) (say-in 0.1 :soon) (run-events) (took 0.3 1.3)})', '', 'NIL'],
  ['(two)', ':soon\n:late\n', 'T'],
  ['(nap-until 40)', '', 'T', '', 32750],
  ['(nap-until 41)', '', 'T'],
  ['(two )', ':soon\n:late\n', 'T', '', 65510],
  ['(nap-until 42)', '', 'T', '', 98290],
  ['(two  )', ':soon\n:late\n', 'T', '', 98290],
  ['(after 200 (fn {} {print :long}))', '', null],
  ['(list 1)', '', '{1}', '', 118800],
  ['(run-events 1)', ':long\n', 'NIL', '', 138900],
  ['(do (after 500 (fn {} {print :far})) (after 700 (fn {} {print :further})) NIL)', '', 'NIL', '', 139500],
  ['(list 2)', '', '{2}', '', 169500],
  ['(list 3)', '', '{3}', '', 199500],
  ['(list 4)', '', '{4}', '', 229500],
  ['(run-events 0.5)', '', 'NIL', '', 237500],
  ['(list 5)', '', '{5}', '', 238000],
  ['(run-events 1 )', ':far\n', 'NIL', '', 240100],
  ['(run-events  1)', '', 'NIL', '', 260000],
];
// hyscopes' lines at the prompt, after its script (docs/design/plans/SCOPES.md): [what's typed, its value, 1: Ctrl-C while it
// runs].  What's typed is the program's, whatever a scope's code came to: an error deep in one, Ctrl-C
const HYSCOPES_LINES = [
  ['(def {ps} (new-scope {+ def fn while < list}))', 'NIL'],
  ['(ps {(def {n} 4) (+ n 1)})', '5'],
  ['n', 'Error: Unbound Symbol \'n\''],
  ['(def {n} 9)', 'NIL'],
  ['(ps {(def {deep} (fn {n} {+ 1 (deep n)})) (deep 1)})', 'Error: Too deep: more than 2500 calls nested'],
  ['(list n (ps {n}))', '{9 4}'],
  ['(ps {(while 1 {+ 1 1})})', 'Error: interrupted', 1],
  ['(list n (ps {n}))', '{9 4}'],
  ['deep', 'Error: Unbound Symbol \'deep\''],
  ['(ps {(def {spin} (fn {x} {+ 1 (list-of x)})) (spin 1)})', 'Error: Unbound Symbol \'list-of\''],
  // (try there can't put Ctrl-C off, in one scope's run or in another's inside it; the program's own can)
  ['(def {tr} (new-scope {try while + {in (fn {} {ps {(while 1 1)}})}}))', 'NIL'],
  ['(tr {(while 1 (try (while 1 1)))})', 'Error: interrupted', 1],
  ['(tr {(while 1 (try (in)))})', 'Error: interrupted', 1],
  ['(tr {(+ 1 2)})', '3'],
  ['(list (try (tr {(while 1 1)}) {list &err &code}) (+ 1 2))', '{{"interrupted" :intr} 3}', 1],
  ['(def {tl} (new-scope {try while +} (hash-create {{:ms 60000}})))', 'NIL'],
  ['(tl {(while 1 (try (while 1 1)))})', 'Error: interrupted', 1],
  // (More than one alarm's time, 163 s: the tick count set on, twice, as it runs)
  ['(def {tl} (new-scope {try while +} (hash-create {{:ms 200000}})))', 'NIL'],
  ['(tl {(while 1 (try (while 1 2)))})', 'Error: Out of time: more than 200000 ms'],
  ['(tl {(+ 1 2)})', '3'],
  ['ps', '<function>(scope)'],
];
// Values as text and back (docs/design/plans/FREEZE.md), with a collection before every allocation (hylang -g)
const HYWIRE_G = [
  ['(def {f} (freeze [1 -3 1/3 123456789012345678901234567890 :atom \\} "a\\n" {1 {:three NIL}} (hash-create {{:a 1} {"b" {2 3}}})]))', 'NIL'],
  ['f', '"{1 -3 1/3 123456789012345678901234567890 :atom \\\\rcurly \\"a\\\\n\\" {1 {:three NIL}} (hash {:a 1} {\\"b\\" {2 3}})}"'],
  ['(eq (freeze (thaw f)) f)', 'T'],
  ['(thaw "(hash {:a 1} {1.5 2} {:b 1})")', 'Error: A hash key must be an atom, a string or an integer, not 1.5'],
  ['(thaw "{1 (hash {:a (def {x} T)})}")', 'Error: \'thaw\': there\'s code in it, and no scope to put it in: (def {x} T)'],
  ['(freeze [1 (to-atom "a b")])', 'Error: \'freeze\': it has a name that can\'t be written: :a b'],
  ['(def {s} (new-scope {+ * list if zero? -}))', 'NIL'],
  ['(def {f} (freeze (let {{k 2} {l {1 \\b}}} (fn {x} {list (* k x) l x}))))', 'NIL'],
  ['f', '"(fn {x} {list (* k x) l x} {k 2} {l {1 \\\\b}})"'],
  ['(def {b} (thaw f s))', 'NIL'],
  ['(b 4)', '{8 {1 \\b} 4}'],
  ['(eq (freeze b) f)', 'T'],
  ['((thaw "(fn {n} {if (zero? n) :done (me (- n 1))} {me})" s) 3)', ':done'],
  ['((thaw "(fn {} {list a b c d (e 1)} {a 1} {b {2 (hash {:x 3})}} {c 5} {d 6} {e (fn {x} {+ x a} {a 9})})" s))', '{1 {2 <hash>{{:x 3}}} 5 6 10}'],
  ['(thaw "(fn {x} {x} {a (f 1)})" s)', 'Error: \'thaw\': there\'s code in it that isn\'t a function: (f 1)'],
];
// Stopped runs as text and back, with a collection before every allocation (hylang -g)
// Scripts of more than 64K (hylong's): lines that say which they are, every eighth using the reader's text for its own, so load has
// to find its place in the file again; .end: what comes after them, near the 75,000th byte
function hyLong(counter, end) {
  const lines = ['(def {' + counter + '} 0)', '(def {' + counter + '-out} 0)',
    '(fun {' + counter + '-line k x} {do (if (eq k (+ ' + counter + ' 1)) NIL (set! {' + counter + '-out} (+ ' + counter + '-out 1))) (set! {' + counter + '} k)})'];
  for (let k = 1; k <= 1100; k++) lines.push(('(' + counter + '-line ' + k + (k % 8 ? ' 1)' : ' (read "1"))') + ' ; ').padEnd(67, '.'));
  return [...lines, ...end(lines.length + 1), ''].join('\n');
}
const hySaid = counter => '(print "' + counter + '" ' + counter + ' "lines," ' + counter + '-out "out of order")';
// hylang's seal of a text with a key (strings of characters 0-255), as danlang's: HMAC-SHA256's of them as UTF-8, in hex
const sealOf = (text, key) => crypto.createHmac('sha256', Buffer.from(key, 'utf8')).update(text, 'utf8').digest('hex').toUpperCase();
const HYATOMS_G = [
  ['(def {h} (hash-create {{:a :b :__read-only} {:c {:d}}}))', 'NIL'],
  ['(def {e} (error "an error" :e))', 'NIL'],
  ['(fun {f x} {if (eq x :f) :g :h})', 'NIL'],
  ['(list (f 1) (f 2) (f :f) (f :g))', '{:h :h :g :h}'],
  ['(len (fst (read "{:x1 :x2 :x3 :x4 :x5 :x6}")))', '6'],
  ['(list (hash-get h :a) (hash-get h :c) (f :f) (f :a))', '{:b {:d} :g :h}'],
  ['(try (hash-put h {:a 1}) &err)', '"hash-put error: cannot modify read-only hash entry"'],
  ['(try (read-file "/rom/none") &code)', ':noent'],
  ['(eq (fst (read ":x3")) :x3)', 'T'],
  ['(error-code e)', ':e'],
];
// Pages of hytalk.hl's (hytalk), as talk.hl writes them: danlang's idml-read had the documents they were made of from each (24 December
// 2026), so one written otherwise is to be read by it again
const HYTALK_PAGES = [
  '~form{\n~input(type: "hidden", name: "talk-rest", value: "...")\n~input(type: "text", name: "said"){Say something}\n~input(type: "button", action: "submit"){Say it}\n}\n',
  '~h1{2+2}\n~form{\n~input(type: "hidden", name: "talk-rest", value: "...")\n~input(name: "a"){}\n}\n',
  '~h1{a ~~ ~{b~} \\}\nloose\n~form(id: "f"){\ntext ~}\n~input(type: "text", name: "n", value: "\\"a\\\\b, c)"){N}\n}\n~quote{\n~p{q ~link(surf: "/x?a=1"){x}.}\n}\n~metadata{\n~code{(fun {f} {"}"}) ; {\n}\n}\n',
];
const HYSEAL_G = [
  ['(def {k} "0123456789abcdef")', 'NIL'],
  ['(seal "abc" k)', JSON.stringify(sealOf('abc', '0123456789abcdef') + 'abc')],
  ['(unseal (seal (str-repeat "some text " 3) k) k)', '"some text some text some text "'],
  ['(def {s} (seal (str-repeat "abcd" 300) (str-repeat k 5)))', 'NIL'],
  ['(list (len s) (len (unseal s (str-repeat k 5))) (substring s 0 8))', '{1264 1200 "' + sealOf('abcd'.repeat(300), '0123456789abcdef'.repeat(5)).slice(0, 8) + '"}'],
  ['(try (unseal s k) &code)', ':perm'],
  ['(try (seal "abc" "short") &err)', '"\'seal\': its key is too short (new-key makes one)"'],
  ['(map len (list (new-key) (new-key)))', '{64 64}'],
];
const HYRUNS_G = [
  ['(def {s} (new-scope {+ list cons len each hash-put def fn pause}))', 'NIL'],
  ['(def {ask} (fn {x} {pause (fn {k} {k})}))', 'NIL'],
  ['(s {(def {ask} (fn {x} {pause (fn {k} {k})}))})', 'NIL'],
  ['(def {h} (hash-create {{:n 1 :t} :u}))', 'NIL'],
  ['(fun {go h} {let {{q {ask ("b" 1)}} {c (cons 1)}} (each {x {1 2}} (hash-put h {:me h}) (list (ask x) c)) (c q)})', 'NIL'],
  ['(def {k} (prompt (go (hash-create {{:n 1 :t} :u}))))', 'NIL'],
  ['(def {f} (freeze k))', 'NIL'],
  ['f', '"(run 1 {{2 3 {c} (the list)} {18 3 x {(hash-put h {:me h}) (list (ask x) c)} NIL {2}} {12 2 {(c q)}}} {(env 0 {h (at 4)}) (env 1 {q (in 2 {ask (\\"b\\" 1)})} {c (bound (the cons) 1)}) (env 2 {x 1}) (hash {:n 1 :t} {:me (at 4)} :u)})"'],
  ['(def {b} ((thaw f s) 5))', 'NIL'],
  ['(eq (freeze b) (freeze (k 5)))', 'T'],
  ['(thaw "(run 1 {{2 0 NIL (the +) x}} {(hash {:a 1} {:a 2})})" s)', 'Error: \'thaw\': it isn\'t a run that was frozen'],
  ['(thaw "(run 1 {} {(hash {:a 1} {:a 2})})" s)', 'Error: \'thaw\': it isn\'t a run that was frozen'],
  ['((thaw "(run 1 {{2 0 NIL (bound (the +) 1) 3 2}} {(env 0 {a 1})})" s) 4)', '10'],
];
// What a stopped run's text has: the frames' codes and their words (eval.inc's K_*, forms.inc's W_*), as runs.inc last had them
// (FRAMES_CRC, with RUN_VERSION: another whenever they change, or a text from before would be read wrong); and the words it says
// each frame has, as many as eval.inc does.  What's wrong, a list
function hyFrames() {
  const dir = path.join(TESTS, '../modules/hylang'), src = n => fs.readFileSync(path.join(dir, n), 'latin1'), bad = [];
  const frames = [...src('eval.inc').matchAll(/^(K_[A-Z0-9]+) += (\d+) +; (\[[^\]]*\])/gm)].map(m => m.slice(1, 4));
  const walks = [...src('forms.inc').matchAll(/^(W_[A-Z]+) += (\d+)/gm)].map(m => m.slice(1, 3));
  const text = Buffer.from([...frames, ...walks].map(f => f.join(' ') + '\n').join('')), crc = require('../../tools/romimg.js').crc16(i => text[i], text.length);
  const runs = src('runs.inc'), last = parseInt(/^FRAMES_CRC += \$([0-9A-F]{4})/m.exec(runs)[1], 16);
  if (crc !== last) bad.push("hylang's frames aren't those runs.inc has: another RUN_VERSION (and its fz_kinds), then FRAMES_CRC = $" + crc.toString(16).toUpperCase().padStart(4, '0'));
  const words = {}; for (const m of runs.matchAll(/FRAME +"([a-z0-9]+)".*\r?\n +\.byte +(.*)/g)) words['fzo_' + m[1]] = m[2].match(/RW_[A-Z0-9]+/g).length - 1;
  const at = runs.slice(runs.indexOf('fz_offs:'), runs.indexOf('* - fz_offs')).replace(/;.*/g, '').match(/\$FF|fzo_[a-z0-9]+/g);
  if (at.length !== frames.length) bad.push('runs.inc has ' + at.length + ' frames, eval.inc ' + frames.length);
  frames.forEach(([name, , w], i) => {
    const n = name === 'K_ARG' ? 3 : w.slice(1, -1).split(' ').filter(x => x).length;   // (A call's: ee, cr and cf, its arguments as they come)
    if (at[i] !== '$FF' && words[at[i]] !== n) bad.push(name + ': ' + words[at[i]] + ' words in runs.inc, not ' + n);
  });
  return bad;
}
// The closed scopes' lines with a collection before every allocation (hylang -g)
const HYSCOPES_G = [
  ['(def {page} (new-scope {+ def fn hash-create hash-get {give (fn {x} {def {got} x})} {ask (fn {f x} {f x})}}))', 'NIL'],
  ['(page {(def {add} (fn {x} {+ x 5})) (give (hash-create {{:a {1 2}}})) (ask add 4)})', '9'],
  ['(list (hash-get got :a) ((page {add}) 1))', '{{1 2} 6}'],
  ['(map (page {add}) {1 2 3})', '{6 7 8}'],
  ['(page {(give {1 {2 x}})})', 'Error: Code can\'t pass into a scope or out of it: x'],
  ['(new-scope {{a (fexpr {x} {x})}})', 'Error: \'new-scope\': a: An fexpr can\'t pass into a scope or out of it'],
  ['(page {(def {add} (fn {x} {def {z} (+ x 1)})) (add 1) (add 2) (add 3) (add 4) z})', '5'],
  ['(def {has} (hash-create {{:library T}}))', 'NIL'],
  ['(def {lib} (new-scope {+ * / if eq eval join drop len sum nth fst head tail list cons do defined?} has))', 'NIL'],
  ['(lib {(list (cube 3) (first {4 5}) (skip 1 {4 5}) (avg {1 2 3}))})', '{27 4 {5} 2}'],
  ['(lib {(cond {NIL 1} {T (unpack + {1 2})})})', '3'],
  ['(lib {(sort-desc {1})})', 'Error: Unbound Symbol \'reverse\''],
  ['(def {tk} (new-scope {while fn try cons + set! str-repeat} (hash-create {{:kb 8}})))', 'NIL'],
  ['(tk {((fn {l} {while 1 (try (while 1 (set! {l} (cons (str-repeat "x" 4000) l))))}) {})})', 'Error: Out of memory: more than 8 KB'],
  ['(tk {(+ 1 2)})', '3'],
  ['((new-scope {while try} (hash-create {{:ms 3000}})) {(while 1 (try (while 1 1)))})', 'Error: Out of time: more than 3000 ms'],
];
// hyprompt's lines at the prompt, after its scripts (as hyevents': [what's typed, what's shown before its value, its value, what's
// typed while it runs]): a rest kept from one line to the next; keys and Ctrl-C waited for in the middle of a run, a run's Ctrl-C (a
// loop in a prompt: the error, and nothing left of the prompt), and a program's exit from one
const HYPROMPT_LINES = [
  ['(def {k} NIL)', '', 'NIL'],
  ['(prompt (+ 1 (pause (fn {r} {do (def {k} r) :asked}))))', '', ':asked'],
  ['(k 5)', '', '6'],
  ['k', '', '<function>(rest)'],
  ['(fun {hy-loop n} {if (zero? n) :done (hy-loop (- n 1))})', '', 'NIL'],
  ['(prompt (hy-loop 30000))', '', 'Error: interrupted', '\u0100\x03'],
  ['(pause k)', '', 'Error: \'pause\': there\'s no prompt round it, or a built-in is calling the function it\'s in'],
  ['(prompt (try (hy-loop 30000) (+ 1 (pause (fn {r} {r &err})))))', '', 'Error: \'+\' adds numbers, or joins values to a string', '\u0100\x03'],
  ['(k 6)', '', '7'],
  ['(use "events")', '', 'NIL'],
  ['(fun {two-keys} {start {do =(a (await :keys :press)) (print :first (repr a)) =(b (await :keys :press)) (print (repr [a b]))}})', '', 'NIL'],
  ['(do (two-keys) (run-events))', ':first \\a\n{\\a \\b}\n', 'NIL', '\u0100a\u0100b'],
  ['(do (start {do (await :notes :interrupt) (print :stopped)}) (run-events))', ':stopped\n', 'NIL', '\u0100\x03'],
  ['(do (start {do (await :keys :press) (print :never)}) (run-events))', '', 'Error: interrupted', '\u0100\x03'],
  ['(clear-events)', '', 'NIL'],                          // (What waited still would: the q its key)
  ['(do (start {print (await-any {{:keys :press} {:notes :interrupt}} 20)}) (run-events))', '{:keys :press \\q}\n', 'NIL', '\u0100q'],
  ['(clear-events) ', '', 'NIL'],
];
// hystop's lines, typed at hylang: [what's typed, its value, whether it's given Ctrl-C (0.6 s after its Enter)]: built-ins whose own work
// never ends, or takes minutes or more (h and g: two hashes, each holding itself; l and k: 60 levels, each the one below twice; a and b:
// 8,000 letters, and 4,001 not found in them), each stopped by it, the error its value whatever is done with it; those that make a
// string, ended by a string's most; and after them all, the session as it was
const HYSTOP_LINES = [
  ['(do (def {h} #()) (hash-put h {:me h}) (def {g} #()) (hash-put g {:me g}) 0)', '0'],
  ['(do (def {l} {1}) (dotimes {i 60} (def {l} [l l])) (def {k} {1}) (dotimes {i 60} (def {k} [k k])) 0)', '0'],
  ['(do (def {a} (str-repeat "a" 8000)) (def {b} (+ (str-repeat "a" 4000) "b")) (def {c} (str-repeat "b" 3000)) 0)', '0'],
  ...['(eq h g)', '(neq h g)', '(cmp h g)', '(< h g)', '(max h g)', '(elem? h [g])', '(index-of [g] h)', '(len (sort [h g]))', '(eq l k)', '(cmp l k)', '(list 1 (eq h g))',
    '(range 1000000)', '(range 0 -1000000 -1)', '(range 0 1000 0.0001)', '(index-of a b)', '(last-index-of a b)', '(len (str-split a b))', '(len (str-split a [b "x"]))',
    '(len (str-replace a b ""))', '(copy-file "/dev/zero" "/dev/null")', '(try (eq h g) (+ "caught: " &err))'].map(l => [l, l[1] === 't' ? '"caught: interrupted"' : 'Error: interrupted', 1]),
  ...['(repr l)', '(to-str l)', '(len (+ "" l))', '(format "{}" l)', '(str-replace (str-repeat "a" 3000) "a" c)', '(str-repeat a 16000)', '(str-join (map (fn {x} {a}) (range 1000)) b)', '(output-of (print l))', '(output-of (write l) (write l))']
    .map(l => [l, 'Error: Too long: a string of more than 8184 bytes']),
  ['(len (hash-keys h))', '1'], ['(+ 1 2)', '3'], ['(eq a (+ (substring a 1) "a"))', 'T'], ['(str-replace "abcabc" "bc" "-")', '"a-a-"'], ['(str-split "a,b,,c" ",")', '{"a" "b" "" "c"}'], ['(range 3)', '{0 1 2}'],
];
// hytext's lines: hylang without its snapshot, its library loaded as text (globals.dl's definitions), a tail loop
const HYTEXT_LINES = [
  ['(list (square 7) (cube 3) (xor t nil) (flip - 1 10))', '{49 27 T 9}'], ['math.e', '2.71828182845904523536028747135266249775724709369995'],
  ['(map square {1 2 3})', '{1 4 9}'], ['(fun {hy-tail n} {if (zero? n) :done (hy-tail (- n 1))})', 'NIL'], ['(hy-tail 50000)', ':done'],
];

// The hyblocks test's: what's named in a loop or a handler, in a function, when the part that comes first (its list, its count, what's
// tried) has a block of its own: [a line, its value, what it writes]
const HYBLOCKS_LINES = [
  ['(fun {ea n} {each {x (let {{k n} {j 9}} (list k j))} (write x ",")})', 'NIL'], ['(ea 2)', 'NIL', '2,9,'],
  ['(fun {dt n} {dotimes {i (let {{k n}} (+ k 1))} (write i ",")})', 'NIL'], ['(dt 2)', 'NIL', '0,1,2,'],
  ['(fun {h1} {try (do (each {x {1 2}} (write x)) (error "one")) (+ "got " &err)})', 'NIL'], ['(h1)', '"got one"', '12'],
  ['(fun {h2} {try (do (each {x (let {{k 3}} (list k k))} (write x)) (error "two")) (+ "got " &err)})', 'NIL'], ['(h2)', '"got two"', '33'],
  ['(fun {h3} {try (do (dotimes {i (let {{k 2}} k)} (write i)) (error "three" :mine)) (list &err &code)})', 'NIL'], ['(h3)', '{"three" :mine}', '01'],
  // (One in another; a line's 127 characters at most)
  ['(fun {in x n} {try (do (each {y (let {{q n}} (list q x))} (write y)) (error "in")) (write &err x n ";")})', 'NIL'],
  ['(fun {mid x b} {dotimes {i (let {{k (- x 1)}} (- k 1))} (do (in x i) (write b))})', 'NIL'],
  ['(fun {out n} {let {{a n} {b 7}} (do (each {x (let {{c 5}} (list a c))} (mid x b)) (list a b))})', 'NIL'],
  ['(out 3)', '{3 7}', '03in30;705in50;715in51;725in52;7'],
  ['(fun {tt n} {try (each {x (let {{k n}} (list k))} (dotimes {i (let {} 2)} (if (> i 0) (error x) (write i)))) (+ "out " &err)})', 'NIL'],
  ['(tt "a")', '"out a"', '0'],
  ['(fun {ma n} {map (fn {z} {do (each {x (let {{k z}} (list k n))} (write x)) (+ z n)}) (let {{m 1}} (list m 2))})', 'NIL'], ['(ma 8)', '{9 10}', '1828'],
];

module.exports = {
  tests: [
    {
      name: 'hylang', what: 'hylang\'s REPL, evaluator, built-ins, numbers, strings, hashes, streams and system library (phases 3 to 7): the reader\'s every form (in Q-expressions, printed as they\'re read) and its errors, an expression over lines, 255 brackets open; lines evaluated: def, fn, fun, recursion 1,000 deep (2,500 the most: deeper, an error), a tail loop, errors, partial application, too many arguments, &_, let, the loops, output-of, try, map, format, + of strings, cmp, closures, fexprs; numbers past a fixnum, fractions, fixed decimals and complex numbers, read in bases and written in them, to-fixed, truncate, fib, random, the bits; the string built-ins; hashes (made with their values evaluated, called, a method with &0, a private entry, a locked hash, cloned, listed); read, the clock, rc\'s lines run (their output, their exit status), print-to and write-to stdout, save, the environment, a system error\'s code; filter, the folds, any?, all?, find, count, sum, product, sort (by cmp, by a function, its error), subset, index-of, gensym, to-atom, random; Ctrl-C at the prompt and in a loop; (exit 3); stdin a pipe, its end; hylang -g (a collection before every allocation)',
      init: 't_rc', cycles: 1500e6,
      // (Each line typed at a prompt: hylang> and, for more lines, the closers it wants then " <")
      get machine() {
        const lines = HYLANG_LINES.map(l => l[0]);
        return { input: '\u0101hylang\r' + lines.map(l => '\u0101' + l + '\r').join('') +
          '\u0101(list 1\r\u0101\x03' + '\u0101(inf)\r\u0100\x03' + '\u0101(exit 3)\r' + '\u0101echo $status\r' +
          '\u0101echo \'(1 2) $x {a\' | hylang; echo \'(* 6 7)\' | hylang; echo $status\r' +
          '\u0101hylang -g\r' + HYLANG_G.map(l => '\u0101' + l[0] + '\r').join('') + '\u0101(list 1 (list 2 (list 3)) {5\r\u0101"""6\r\u01017"""})\r' +
          '\u0101exit\r' + '\u0101echo $status\r' };
      },
      expect: ['hylang (danlang on the Hydra-16)\nType \'exit\' to Exit\n\n',
        HYLANG_LINES.map(l => (l[2] || 'hylang> ') + l[0] + '\n' + (l[1] === undefined ? '' : '=> ' + l[1] + '\n')).join(''),
        'hylang> (list 1\n\t) <\nhylang> (inf)\n=> Error: interrupted\nhylang> (exit 3)\n\n% echo $status\n3\n%',
        'hylang> \t} <=> Error: missing }\n', 'hylang> => 42\nhylang> => exit\n\n%',
        HYLANG_G.map(l => 'hylang> ' + l[0] + '\n=> ' + l[1] + '\n').join('') +
          'hylang> (list 1 (list 2 (list 3)) {5\n\t)} <"""6\n\t)}""" <7"""})\n=> {1 {2 {3}} {5 "6\\n7"}}\n' +
          'hylang> exit\n=> exit\n% echo $status\n\n%'],
    },
    ...HYSUITE_PARTS.map((p, i) => ({
      name: 'hysuite' + (i + 1), what: 'hylang\'s suite, part ' + (i + 1) + ' of ' + HYSUITE_PARTS.length + ': danlang\'s run.dl with ' +
        p.files.map(f => f + '.dl').join(', ') + (p.about ? ' (' + p.about + ')' : ''),
      init: 't_rc', cycles: 3000e6,
      get machine() { return { sd: hylangCard(this.name, hysuiteFiles(p)), rtc: Date.UTC(2026, 9, 5, 12, 0, 0) / 1000, input: '\u0101cd /sd/0; hylang part.dl; echo status $status\r' }; },
      expect: [(p.checks === undefined ? '' : p.checks) + ' checks, 0 failed\nstatus\n%'],
    })),
    {
      name: 'hytext', what: 'hylang without its snapshot (a ROM without the module hysnap): its library loaded as text as it starts (/lib/hylang/globals.hl, the ROM disk\'s), the same banner, the library\'s definitions there; a tail loop of 50,000 steps',
      init: 't_rc', without: ['hysnap'], cycles: 1200e6,
      get machine() {
        return { input: '\u0101hylang\r' + HYTEXT_LINES.map(l => '\u0101' + l[0] + '\r').join('') + '\u0101exit\r' };
      },
      expect: ['hylang (danlang on the Hydra-16)\nType \'exit\' to Exit\n\n' +
        HYTEXT_LINES.map(l => 'hylang> ' + l[0] + '\n=> ' + l[1] + '\n').join('') + 'hylang> exit\n=> exit\n%'],
    },
    {
      name: 'hyspeed', what: 'hylang\'s budgets (phase 8\'s, at 3.58 MHz, its library loaded): a parameter looked up, a call of a function of two arguments, a tail loop\'s step (if, zero?, -, the call), map with a function of one argument, an item; an event signalled, and one signalled and given to its handler (events.hl), and (clock); each the difference of two lines\' times, from the echo to the value',
      init: 't_rc', cycles: 200e6,
      get machine() {
        return { input: 'āhylang\r' + [...HYBUDGET_SETUP, ...HYBUDGET_LINES.map(l => l[0])].map(l => 'ā' + l + '\r').join('') + 'āexit\r' };
      },
      expect: [HYBUDGET_LINES.map(l => 'hylang> ' + l[0] + '\n=> ' + l[1] + '\n').join('') + 'hylang> exit\n=> exit\n%'],
      budgets: [hyBudget('hylang, a parameter looked up', 5, 6, 5000, 300), hyBudget('hylang, a call of a function of two arguments', 3, 4, 500, 4000),
        hyBudget('hylang, a tail loop\'s step', 0, 1, 1000, 6500), hyBudget('hylang, map with a function of one argument, an item', 8, 9, 990, 4000),
        hyBudget('hylang, an event signalled', 14, 15, 50, 19500), hyBudget('hylang, an event signalled and given to its handler', 17, 18, 50, 47000), hyBudget('hylang, (clock)', 20, 21, 20, 16000),
        hyBudget('hylang, a closed scope made, a name', 24, 25, 94, 4500), hyBudget('hylang, a run in a closed scope', 28, 29, 200, 15000)],   // (200: over 20, what the system does now and then, 50,000 cycles of it, told more than the run)
    },
    {
      name: 'hyread', what: 'hylang reading files and source: read-lines on a file past 8K (CR LF lines, its last with no end) and one past 16K (LF lines, empty ones, a CR inside, its last ended by a CR alone), every line as the file has it (it read a file past 8K as heap memory); a line past a string\'s 8,184 bytes an error, the file closed (twenty times, then another read), read-file\'s past 8K an error, an empty file NIL, a directory and a file not there errors; a large source loaded (32K: comments, long names, long strings, the reader\'s text refilled in each), its definitions right, and 16K of comments, each timed a byte',
      init: 't_rc', cycles: 600e6,
      get machine() { return { sd: hylangCard(this.name, hyReadFiles()), input: '\u0101cd /sd/0; hylang rl.hl; echo status $status\r' }; },
      expect: ['==long {"caught" "Too long: a string of more than 8184 bytes"}\n==after 155\n' +
        '==file {"caught" "Too long: a string of more than 8184 bytes"}\n==empty NIL\n==dir {"caught" "/sd/0: is a directory"}\n' +
        '==none {"caught" "nothere.txt: not found"}\n', '==comm :read\n==done\nstatus\n%'],
      check(m, out) { return hyReadCheck(out, hyReadFiles()); },
      // (At 31021b54, before the reader's scans and the heap's growth, the script without its read-lines: 727 and 383)
      budgets: [{ what: 'hylang, a large source loaded from a card (32K), a byte', from: '<big', to: 'big>', per: hyReadFiles()['big.hl'].length, max: 560 },
        { what: 'hylang, 16K of comments loaded from a card, a byte', from: '<comm', to: 'comm>', per: hyReadFiles()['comm.hl'].length, max: 330 }],
    },
    {
      name: 'hytoolong', what: 'text longer than a string can be (8,184 bytes) in hylang, given to what writes it or passes it on: hytoolong.hl as a script (write-file, append-file, print-to, write-to, write-bytes, save, setenv, a program\'s arguments, a command line\'s input, an error\'s message, a script\'s error on stderr, two long hashes or functions in order, by the whole of them and in little room; too long inside output-of, caught there; and the same with little room left in what\'s captured): each the error, nothing written, changed, made or kept; exactly 8,184 bytes written whole',
      init: 't_rc', cycles: 2400e6,
      get machine() { return { sd: hylangCard(this.name), input: '\u0101cd /sd/0; hylang hytoolong.hl; echo status $status\r' }; },
      expect: ['hytoolong.hl; echo status $status\n89 checks, 0 failed\nstatus\n%'],
    },
    {
      name: 'hypipes', what: 'hylang\'s sh-out given text to read, longer than the pipes it goes through hold (512 bytes): hypipes.hl as a script (through cat and back, about each size a chunk or a pipe ends at, up to 8,184 bytes; a command that says more, or nothing, or reads none of it, or its start; none left over; a pipe\'s length, fstat\'s, the bytes in it); then at the prompt Ctrl-C, with the text half written and nothing said',
      init: 't_rc', cycles: 1500e6,
      get machine() {
        return { sd: hylangCard(this.name), input: '\u0101cd /sd/0; hylang hypipes.hl; echo status $status\r' +
          '\u0101hylang\r' + '\u0101(sh-out "sleep 60" (str-repeat "x" 3000))\r\u0100\u0100\x03' +
          '\u0101(try (sh-out "sleep 60") &code)\r\u0100\u0100\x03' + '\u0101(len (ps))\r' + '\u0101(sh-out "echo on" "x")\r' + '\u0101exit\r' };
      },
      expect: ['hypipes.hl; echo status $status\n24 checks, 0 failed\nstatus\n%',
        'hylang> (sh-out "sleep 60" (str-repeat "x" 3000))\n=> Error: sleep 60: interrupted\nhylang> (try (sh-out "sleep 60") &code)\n=> :intr\n' +
        'hylang> (len (ps))\n=> 8\nhylang> (sh-out "echo on" "x")\n=> "on\\n"\nhylang> exit'],
    },
    {
      name: 'hyhydra', what: 'hylang\'s Hydra built-ins and system calls (the plan\'s phases 9 and 10): hydra.hl as a script (sysinfo, mods, errstr; ps, task-info, yield, sleep-until; peek and poke, the task\'s banks, a shared segment, free; bind, mount, unmount, ns, newns; note, on-note; hold; key?; sys- functions of each group of calls, and their errors), and again with a collection before every allocation (sys- names bound, the calls\' values made, puts and putc); at the prompt, raw keys (key: a character, the terminal\'s up key; key?) and Ctrl-C given to on-note\'s function',
      init: 't_rc', cycles: 2400e6,
      get machine() {
        return { sd: hylangCard(this.name), input: '\u0101cd /sd/0; hylang hydra.hl; echo status $status\r' +
          '\u0101hylang -g\r' + HYHYDRA_G.map(l => '\u0101' + l[0] + '\r').join('') + '\u0101exit\r' +
          '\u0101hylang\r' + '\u0101(key)\r\u0100q' + '\u0101(key)\r\u0100\x1b[A' + '\u0101(list (key?) (key))\r\u0100z' +
          '\u0101(on-note (fn {n} {do (print n) T}))\r' + '\u0101(fun {hy-loop n} {if (zero? n) :done (hy-loop (- n 1))})\r' +
          '\u0101(hy-loop 30000)\r\u0100\x03' + '\u0101exit\r' };
      },
      expect: ['140 checks, 0 failed\nstatus\n%', HYHYDRA_G.map(l => 'hylang> ' + l[0] + '\n' + (l[2] || '') + '=> ' + l[1] + '\n').join('') + 'hylang> exit\n=> exit\n%',
        'hylang> (key)\n=> \\q\nhylang> (key)\n=> :up\nhylang> (list (key?) (key))\n=> {NIL \\z}\n',
        'hylang> (hy-loop 30000)\n:interrupt\n=> :done\nhylang> exit\n=> exit\n\n%'],          // (rc had the Ctrl-C too: a new line)
    },
    {
      name: 'hyquot', what: 'hylang\'s quot and rem (whole numbers\' division toward 0, the remainder a\'s sign) and div and mod (rounded down, built in since: as globals.hl\'s were): tests/hyhydra/quot.hl, every pair of 52 values of every kind (fixnums of both signs, 0, a fixnum\'s edges -16384 and 16383, integers past one, big ones, fixed decimals, rationals, complex numbers, non-numbers): quot and rem against truncate of / and a - b * it, div and mod against the old definitions (values, types, error messages and codes); the errors (non-integers, a divisor of 0); results past a fixnum; called from a compiled function and partially applied; random-seed: the same numbers after the same seed, 0 the clock\'s, a negative one an error',
      init: 't_rc', cycles: 2400e6,
      get machine() { return { sd: hylangCard(this.name), input: 'ācd /sd/0; hylang quot.hl; echo status $status\r' }; },
      expect: ['pairs 2704 bad 0\n',
        'quot errors {:error "Error: Cannot perform \'quot\' on non-integers"} {:error "Error: Cannot perform \'rem\' on non-integers"} {:error "Error: Division by zero."} {:error "Error: Division by zero."}\n',
        'div errors {:error "Error: Cannot perform \'div\' on non-numbers"} {:error "Error: Cannot perform \'div\' on non-numbers"} {:error "Error: Cannot perform \'mod\' on non-numbers"} {:error "Error: Cannot perform \'mod\' on non-numbers"} {:error "Error: Division by zero."} {:error "Error: \'truncate\' expects a real number"} {:error "Error: \'truncate\' expects a real number"}\n',
        'codes T T T\n',
        'signs {3 1 -3 -1 -3 1 3 -1}\n', 'floor {3 1 -4 1 -4 -1 3 -1}\n',
        'edges {16384 16384 0 -16383 -16384 -1 -2 -1}\n',
        'past {14285 -5 -14286 2 -142857142857142857142857142857 1 -142857142857142857142857142858 -6}\n',
        'library {{3 1} {-4 1} 2 T T 3 1.5 1/2}\n',
        'compiled {-142 6 -143 -1} {450 0 450 0} {-450 0 -450 0} 14\n', 'seed T NIL Error: \'random-seed\' expects a whole number, 0 to 32767\n', 'seeds {T T T T "\'random-seed\' expects a whole number, 0 to 32767" "\'random-seed\' expects a whole number, 0 to 32767" "\'random-seed\' expects a whole number, 0 to 32767" "\'random-seed\' expects a whole number, 0 to 32767" "\'random-seed\' expects a whole number, 0 to 32767" "\'random-seed\' expects a whole number, 0 to 32767" "\'random-seed\' expects a whole number, 0 to 32767"}\n', 'status :ok\nstatus\n%'],
    },
    {
      name: 'hyevents', what: 'hylang\'s events (docs/design/plans/EVENTS.md, step 1: /lib/hylang/events.hl): hyevents.hl as a script (danlang\'s checks of on, off, signal, run-events, after, every, cancel, a handler\'s error, a table of one\'s own; the Hydra\'s notes, timers\' order, tables run inside each other), and at the prompt: typed keys, Ctrl-C asked for (while it waits, during a loop, a second one) and not, a program\'s note, timers and sleep-until over the tick count\'s turns, a timer past due by more than the count can say',
      init: 't_rc', cycles: 2400e6,
      get machine() {
        return { sd: hylangCard(this.name), input: '\u0101cd /sd/0; hylang hyevents.hl; echo status $status\r' +
          '\u0101hylang\r' + HYEVENTS_LINES.map(l => '\u0101' + l[0] + '\r' + (l[3] || '')).join('') + '\u0101exit\r' };
      },
      start(m) { ticksAt(m, HYEVENTS_LINES.filter(l => l[4]).map(l => [l[0], l[4]])); },
      expect: ['54 checks, 0 failed\nstatus\n%',
        ...HYEVENTS_LINES.filter(l => l[2] !== null).map(l => 'hylang> ' + l[0] + '\n' + l[1] + '=> ' + l[2] + '\n'), 'hylang> exit\n=> exit\n'],
    },
    {
      name: 'hylabels', what: 'long functions in hylang: of 26 to 67 tests one after another (79 to 202 of the compiler\'s labels): the right answer for every value, and those of up to 199 labels compiled, as quick a test as the one of 79 (80 was the most)',
      init: 't_rc', cycles: 600e6,
      get machine() { return { sd: hylangCard(this.name, { 'labels.hl': hyLabels() }), input: '\u0101cd /sd/0; hylang labels.hl\r\u0101echo end\r' }; },
      get expect() { return [HYLABELS.map(n => 'wrong ' + n + ' 0\n').join('') + HYLABELS.slice(1, -1).map(n => 'as quick ' + n + ' T\n').join('')]; },
    },
    {
      name: 'hycalls', what: 'compiled hylang calling what it calls itself since the events went native (docs/design/plans/EVENTNATIVE.md), not through the evaluator: built-ins with values of their own already, and those of the second table; as many values as they take, fewer, more, an error among them, in tail position, 200 deep, each compiled and not: what the evaluator\'s calls gave, line for line (hycalls.txt), and the errors\' texts too',
      init: 't_rc', cycles: 600e6,
      get machine() { return { sd: hylangCard(this.name), input: '\u0101cd /sd/0; hylang hycalls.hl\r\u0101echo end\r' }; },
      get expect() { return [fs.readFileSync(path.join(__dirname, '..', 'hyhydra', 'hycalls.txt'), 'utf8')]; },
    },
    {
      name: 'hyprompt', what: 'a run stopped part-way in hylang, and gone on with (docs/design/plans/EVENTS.md, step 6): hyprompt.hl as a script (danlang\'s checks of prompt and pause: a rest called, again, never, in every form; map\'s and filter\'s lists made twice, a run deep in the banks, compiled functions round a prompt, what can\'t be stopped in), hywait.hl (start, await, await-any, nap: danlang\'s checks, a command\'s output, notes, tables), and at the prompt: a rest kept from line to line, keys and Ctrl-C waited for, Ctrl-C in a prompt',
      init: 't_rc', cycles: 900e6,
      get machine() {
        return { sd: hylangCard(this.name), input: '\u0101cd /sd/0; hylang hyprompt.hl; echo status $status\r' +
          '\u0101hylang hywait.hl; echo status $status\r' +
          '\u0101hylang\r' + HYPROMPT_LINES.map(l => '\u0101' + l[0] + '\r' + (l[3] || '')).join('') + '\u0101exit\r' };
      },
      expect: ['hyprompt.hl; echo status $status\n84 checks, 0 failed\nstatus\n%', 'hywait.hl; echo status $status\n30 checks, 0 failed\nstatus\n%',
        ...HYPROMPT_LINES.map(l => 'hylang> ' + l[0] + '\n' + l[1] + '=> ' + l[2] + '\n'), 'hylang> exit\n=> exit\n'],
    },
    {
      name: 'hyscopes', what: 'closed scopes in hylang (docs/design/plans/SCOPES.md): hyscopes.hl as a script (danlang\'s checks of new-scope: names given and no others, what passes the wall between a scope and the program, and what can\'t; compiled code on both sides, a scope in a scope, prompts, notes, deep values, scopes dropped), and at the prompt: an error deep in one, Ctrl-C, the program\'s names after',
      init: 't_rc', cycles: 600e6,
      get machine() {
        return { sd: hylangCard(this.name), input: '\u0101cd /sd/0; hylang hyscopes.hl; echo status $status\r' +
          '\u0101hylang\r' + HYSCOPES_LINES.map(l => '\u0101' + l[0] + '\r' + (l[2] ? '\u0100\x03' : '')).join('') + '\u0101exit\r' };
      },
      // (The limit past an alarm's 163 s: the tick count set on by 32,700, then by 7,300, while it runs)
      start(m) {
        const run = m.run, on = [[5e6, 32700], [20e6, 7300]], K0_TICKS = 0x22;
        let from = 0;
        m.run = limit => {
          if (!from && m.out.slice(-200).includes('(try (while 1 2))')) from = m.cpu.cyc;
          if (from && on.length && m.cpu.cyc >= from + on[0][0]) {
            const at = [0, 1, 2, 3], t = at.reduce((n, i) => n + m.taskRam[0][K0_TICKS + i] * 2 ** (8 * i), 0) + on.shift()[1];
            for (const i of at) m.taskRam[0][K0_TICKS + i] = Math.floor(t / 2 ** (8 * i)) & 255;
          }
          return run.call(m, limit);
        };
      },
      expect: ['hyscopes.hl; echo status $status\n214 checks, 0 failed\nstatus\n%',
        ...HYSCOPES_LINES.map(l => 'hylang> ' + l[0] + '\n=> ' + l[1] + '\n'), 'hylang> exit\n=> exit\n'],
    },
    {
      name: 'hyscopesg', what: 'closed scopes in hylang with a collection before every allocation (hylang -g): one made, values across both ways, what can\'t cross, a function of its own compiled',
      init: 't_rc', cycles: 1500e6,
      machine: { input: '\u0101hylang -g\r' + HYSCOPES_G.map(l => '\u0101' + l[0] + '\r').join('') + '\u0101exit\r' },
      expect: [...HYSCOPES_G.map(l => 'hylang> ' + l[0] + '\n=> ' + l[1] + '\n'), 'hylang> exit\n=> exit\n'],
    },
    {
      name: 'hywire', what: 'hylang\'s values as text and back, with nothing run (docs/design/plans/FREEZE.md): hywire.hl as a script (danlang\'s checks of freeze and thaw, and what it says of the odd ones, word for word: data, code refused, functions into a scope; texts longer than the reader\'s room, strings and lists at their most, a file\'s too; what a text leaves behind)',
      init: 't_rc', cycles: 500e6,
      get machine() {
        return { sd: hylangCard(this.name), input: '\u0101cd /sd/0; hylang hywire.hl; echo status $status\r' };
      },
      expect: ['hywire.hl; echo status $status\n161 checks, 0 failed\nstatus\n%'],
    },
    {
      name: 'hyblocks', what: 'in a function of hylang\'s, a loop\'s name and a handler\'s &err and &code when the loop\'s list or count, or what\'s tried, has a let or a loop in it: each, dotimes, try, one in another, round a function in a function (the names were lost: Unbound Symbol)',
      init: 't_rc', cycles: 200e6,
      machine: { input: '\u0101hylang\r' + HYBLOCKS_LINES.map(l => '\u0101' + l[0] + '\r').join('') + '\u0101exit\r' },
      expect: [HYBLOCKS_LINES.map(l => 'hylang> ' + l[0] + '\n' + (l[2] || '') + '=> ' + l[1] + '\n').join('') + 'hylang> exit\n=> exit\n'],
    },
    {
      name: 'hywireg', what: 'hylang\'s values as text and back with a collection before every allocation (hylang -g): data, a function and its variables, one that calls itself, errors part-way',
      init: 't_rc', cycles: 1500e6,
      machine: { input: '\u0101hylang -g\r' + HYWIRE_G.map(l => '\u0101' + l[0] + '\r').join('') + '\u0101exit\r' },
      expect: [...HYWIRE_G.map(l => 'hylang> ' + l[0] + '\n=> ' + l[1] + '\n'), 'hylang> exit\n=> exit\n'],
    },
    {
      name: 'hyruns', what: 'hylang\'s stopped runs as text and back (docs/design/plans/FREEZE.md): hyruns.hl as a script: danlang\'s checks; a run stopped in each kind of frame, in memory and through text into a scope each time it stops; values of every kind, what\'s shared, code with values in it; some 170 texts that aren\'t runs; then one hylang\'s run gone on with by another; and the frames as the text\'s version has them',
      init: 't_rc', cycles: 500e6,
      get machine() {
        const files = {
          'save.hl': '(write-file "run.tmp" (freeze (prompt (let {{a {1 2}} {n 3}} (cons (+ n (pause (fn {k} {k}))) a)))))\n',
          'more.hl': '(print ((thaw (read-file "run.tmp") (new-scope {+ cons})) 4))\n' };
        return { sd: hylangCard(this.name, files), input: '\u0101cd /sd/0; hylang hyruns.hl; echo status $status; hylang save.hl; hylang more.hl\r' };
      },
      expect: ['hylang more.hl\n277 checks, 0 failed\nstatus\n{7 1 2}\n%'],
      check: () => hyFrames(),
    },
    {
      name: 'hyrunsg', what: 'hylang\'s stopped runs as text and back with a collection before every allocation (hylang -g): a loop\'s, with a hash that\'s in itself, code, a partially applied built-in; one that isn\'t a run',
      init: 't_rc', cycles: 1500e6,
      machine: { input: '\u0101hylang -g\r' + HYRUNS_G.map(l => '\u0101' + l[0] + '\r').join('') + '\u0101exit\r' },
      expect: [...HYRUNS_G.map(l => 'hylang> ' + l[0] + '\n=> ' + l[1] + '\n'), 'hylang> exit\n=> exit\n'],
    },
    {
      name: 'hyseal', what: 'text sealed with a key in hylang (docs/design/plans/SEAL.md): hyseal.hl as a script: danlang\'s checks, the published HMAC-SHA256 examples, what danlang sealed, a sealed text changed or cut at each of its places, keys too short, the longest string, a time limit in the midst of a seal, new-key\'s keys; then seals of 17 lengths, 0 to 4,032, against Node\'s; run twice, another key each time',
      init: 't_rc', cycles: 1500e6,
      get machine() { return { sd: hylangCard(this.name), input: '\u0101cd /sd/0; hylang hyseal.hl; hylang hyseal.hl; echo status $status\r' }; },
      expect: ['\nstatus\n%'],
      check(m, out) {
        const f = [], done = out.split('39 checks, 0 failed\n').length - 1, keys = [...out.matchAll(/^key ([0-9A-F]{64})$/gm)].map(k => k[1]), seals = [...out.matchAll(/^seal (\d+) (\d+) (.*)$/gm)];
        const bytes = n => String.fromCharCode(...Array.from({ length: n }, (x, i) => 73 * i + 41 & 255));
        if (done !== 2) f.push(done + ' of the two runs had 39 checks, none failed');
        if (keys.length !== 2 || keys[0] === keys[1]) f.push('the two runs\' keys: ' + keys);
        if (seals.length !== 34) f.push(seals.length + ' seals said, not 34');
        for (const [, n, k, seal] of seals) if (seal !== sealOf(bytes(+n), bytes(+k))) f.push('a wrong seal: ' + n + ' characters, a key of ' + k);
        return f;
      },
    },
    {
      name: 'hysealg', what: 'seal, unseal and new-key with a collection before every allocation (hylang -g)',
      init: 't_rc', cycles: 1500e6,
      machine: { input: '\u0101hylang -g\r' + HYSEAL_G.map(l => '\u0101' + l[0] + '\r').join('') + '\u0101exit\r' },
      expect: [...HYSEAL_G.map(l => 'hylang> ' + l[0] + '\n=> ' + l[1] + '\n'), 'hylang> exit\n=> exit\n'],
    },
    {
      // (A program starts on a tick, whenever its line was typed: the clocks alone gave the same key again, 24 December 2026)
      name: 'hynewkey', jsOnly: 'its check reads the machine\'s RAM, which the danlang emulator doesn\'t give', what: 'new-key\'s keys not to be guessed from the time they\'re made: they\'re of what\'s in RAM nobody has used since the power came on; the same machine again makes the same key, and with one bit of that RAM otherwise, another',
      init: 't_rc', cycles: 60e6,
      machine: { seed: 1, input: '\u0101echo \'(print (new-key))(exit 0)\' >/ram/k.hl; hylang /ram/k.hl; echo status $status\r' },
      expect: ['\nstatus\n%'],
      check(m, out) {
        const { boot } = require('../../sim/run.js'), { image } = require('../../sim/test.js'), acia = require('../../../base/tools/images.js').built(path.join(TESTS, '..')).acia;
        const key = s => (/^[0-9A-F]{64}$/m.exec(s.replace(/\r/g, '')) || ['none'])[0], first = key(out), f = [];
        let task = 0, bank = 0;                               // (The bank it hashed: a RAM module's first, of a task's that uses nothing so high)
        for (let b = 0xE0; b && !task; b -= 16) for (let t = 1; t < 16; t++) if (m.taskBankMem(t, b)) { task = t; bank = b; }
        const again = change => {
          const n = boot(Object.assign({ root: path.join(TESTS, '..'), acia, prom: image(this), log: () => {}, marks: [], trace: 0 }, this.machine));
          while (key(n.out) === 'none' && n.cpu.cyc < m.cpu.cyc + 2e6) {   // (In steps of one size: where a run stops moves things a little,
                                                              //   the key's end past m's own, some times)
            n.run(n.cpu.cyc + 2000);
            if (change && n.taskBankMem(task, bank)) { n.taskBankMem(task, bank)[1000] ^= 1; change = false; }   // (Its first bytes read, not yet those)
          }
          return key(n.out);
        };
        if (first === 'none') f.push('no key');
        if (!task) return [...f, 'no bank of unused RAM looked at'];
        const one = again(false), same = again(false), another = again(true);
        if (same !== one || one === 'none') f.push('the same machine again: another key, ' + same + ', not ' + one);
        if (another === one || another === 'none') f.push('a bit of bank ' + bank.toString(16) + ' of task ' + task + ' otherwise: ' + another);
        return f;
      },
    },
    {
      name: 'hytalk', what: 'conversations of many pages in hylang (docs/design/plans/SEAL.md; /lib/hylang/talk.hl): hytalk.hl as a script: danlang\'s checks that need no network, damaged answers, pages written with every character that needs care, a conversation too deep to send; its pages as danlang\'s idml-read has them, and the time of an answer',
      init: 't_rc', cycles: 1500e6,
      get machine() { return { sd: hylangCard(this.name), input: '\u0101cd /sd/0; hylang hytalk.hl; echo status $status\r' }; },
      expect: ['\n36 checks, 0 failed\nstatus\n%'],
      check(m, out) {
        const f = [], pages = [...out.matchAll(/^page (".*")$/gm)].map(p => JSON.parse(p[1])), took = [...out.matchAll(/^answer (\d+) ms$/gm)].map(a => +a[1] * clockOf(m));
        HYTALK_PAGES.forEach((p, i) => { if (pages[i] !== p) f.push('page ' + i + ': ' + JSON.stringify(pages[i]) + ', not ' + JSON.stringify(p)); });
        // (At 3.58 MHz, 24 December 2026: 565 for the first page, then 1,045, 960 and 930; a second more for one the heap's collected in)
        const then = took.slice(1);
        if (then.length !== 3) f.push(then.length + ' answers timed, not 3');
        if (Math.min(...then) > 1100 || Math.max(...took) > 2300) f.push('the pages took ' + took.join(', ') + ' ms');
        return f;
      },
    },
    {
      name: 'ask', what: '/dev/ask, files whose questions a program answers (docs/design/plans/SEAL.md; #q, in kdev): hyask.hl as a script: names, questions and answers in every order, readers who go, long ones, eight at once, the program ended; then talk.hl\'s answer (hyanswer.hl) with readers of their own: one, two at once, an error, Ctrl-C on one that waits, the program killed as one waits',
      init: 't_rc', cycles: 900e6,
      get machine() {
        return { sd: hylangCard(this.name), input: '\u0101cd /sd/0; hylang hyask.hl; echo status $status\r' + '\u0101hylang hyanswer.hl &\r' + '\u0101talk=$apid; sleep 12; ls -U /dev/ask; cat /dev/ask/hi\r' +
          '\u0101cat /dev/ask/hi & cat /dev/ask/hi; wait $apid; cat /dev/ask/bad\r' + '\u0101cat /dev/ask/slow\r\u0100\x03' + '\u0101cat /dev/ask/hi\r' +
          '\u0101cat /dev/ask/slow &\r' + '\u0101sleep 1; kill $talk; wait $apid; ls -U /dev/ask; echo ended\r' };
      },
      expect: ['\n69 checks, 0 failed\nstatus\n%', 'answering\nnew\narc.idml\nbad\nslow\nhi\nhi 1: <>\n%', ': <>\nError: no good\n%', 'cat /dev/ask/hi\nhi 4: <>\n%', '\nnew\nended\n'],
    },
    {
      name: 'hyatoms', what: 'atoms nobody uses are forgotten by hylang\'s collector (docs/design/plans/FREEZE.md): hyatoms.hl as a script: 20,000 read, thawed and given to a closed scope\'s functions, more than the heap holds; those held by a hash, its tags, a list, compiled code, an error, a closed scope, a stopped run and hylang itself as they were',
      init: 't_rc', cycles: 1500e6,
      get machine() { return { sd: hylangCard(this.name), input: '\u0101cd /sd/0; hylang hyatoms.hl; echo status $status\r' }; },
      expect: ['hyatoms.hl; echo status $status\n22 checks, 0 failed\nstatus\n%'],
    },
    {
      name: 'hyatomsg', what: 'atoms held and forgotten, with a collection before every allocation (hylang -g): a hash\'s and its tags, an error\'s, compiled code\'s, a system error\'s',
      init: 't_rc', cycles: 1500e6,
      machine: { input: '\u0101hylang -g\r' + HYATOMS_G.map(l => '\u0101' + l[0] + '\r').join('') + '\u0101exit\r' },
      expect: [...HYATOMS_G.map(l => 'hylang> ' + l[0] + '\n=> ' + l[1] + '\n'), 'hylang> exit\n=> exit\n'],
    },
    {
      name: 'hydamaged', what: 'thaw given 480 damaged texts (tests/hyfuzz.js; docs/design/plans/FREEZE.md): good ones, runs above all, each changed in a place or three; each one thawed into a scope, called if it can be, frozen and thawed again; hylang right after every 60',
      init: 't_rc', cycles: 900e6,
      get machine() {
        const [seed, count] = (process.env.HYDAMAGED || '1 480').split(' ').map(Number);
        this.files = hyfuzz.scripts(seed, count);
        return { sd: hylangCard(this.name, this.files), input: '\u0101cd /sd/0; ' + Object.keys(this.files).map(n => 'hylang ' + n).join('; ') + '; echo status $status\r' };
      },
      expect: [' wrong\nstatus\n%'],
      check(m, out) {
        const s = hyfuzz.said(out), scripts = Object.keys(this.files).length, bad = [];
        if (s.ended !== scripts) bad.push((scripts - s.ended) + ' of the scripts didn\'t come to their end');
        if (s.wrong) bad.push(s.wrong + ' wrong');
        if (s.called < s.refused / 10 || !s.values) bad.push('only ' + s.called + ' texts could be called, ' + s.values + ' were data: are hyfuzz.js\'s good ones good still?');
        return bad;
      },
    },
    {
      name: 'hylong', what: 'hylang scripts of more than 64K, each line run once and in its order, though what they run uses the reader too (read, load, use: load goes back to its place in the file then): one that loads another past its own 64K, twice, and goes on; a bracket left open past 64K, on its own line',
      init: 't_rc', cycles: 900e6,
      get machine() {
        return { sd: hylangCard(this.name, { 'long.hl': hyLong('long', () => [hySaid('long')]),
          'outer.hl': hyLong('outer', () => ['(load "long.hl")', '(use "long")', '(outer-line 1101 1)', '(print (read "{2 3}"))', '(outer-line 1102 1)', hySaid('outer')]),
          'open.hl': hyLong('open', at => ['(open-line 1101 (read "1"))', '(print (list "line" ' + (at + 1) + ')', '(open-line 1102 1)']) }),
          input: '\u0101cd /sd/0; hylang outer.hl; echo status $status; hylang open.hl; echo status $status\r' };
      },
      expect: ['echo status $status\nlong 1100 lines, 0 out of order\nlong 1100 lines, 0 out of order\n{{2 3}}\nouter 1102 lines, 0 out of order\nstatus\n' +
        'Error: open.hl:1105: missing )\nstatus 1\n%'],
    },
    {
      name: 'hystop', what: 'Ctrl-C to hylang\'s built-ins whose own work never ends or takes minutes (docs/design/plans/SCOPES.md, step 7a): eq, neq, cmp, <, max, elem?, index-of and sort of values that hold themselves, or of 60 levels each the one below twice; range, a long string not found (index-of, str-split, str-replace), copy-file of a file with no end: each the error interrupted; strings that grow past the most (repr, format, str-repeat, str-join ...) ended by it, with no Ctrl-C; a value with no end printed, stopped; then the session as it was',
      init: 't_rc', cycles: 900e6,
      machine: { input: '\u0101hylang\r' + HYSTOP_LINES.map(l => '\u0101' + l[0] + '\r' + (l[2] ? '\u0100\x03' : '')).join('') +
        '\u0101(do (print l) (def {c} 7))\r\u0100\x03' + '\u0101l\r\u0100\x03' + '\u0101(len c)\r' + '\u0101exit\r' },
      expect: [...HYSTOP_LINES.map(l => 'hylang> ' + l[0] + '\n=> ' + l[1] + '\n'), '=> Error: interrupted\nhylang> l\n=> {{{{{{', '\nhylang> (len c)\n=> 3000\nhylang> exit\n=> exit\n'],
    },
    {
      name: 'hyready', what: 'what there is to read, in hylang (docs/design/plans/EVENTS.md, step 3): hyready.hl as a script: a stream keeps what\'s read past a line; sh-open, a command\'s output as a stream; ready, those of several that have something (a pipe a child writes, its end, a file, the PC\'s); :ready\'s events, CA1\'s edges among them; stdin a pipe; then keys, lines and Ctrl-C typed while it waits',
      init: 't_rc', cycles: 1200e6, pc: { files: { 'hi.txt': 'hi from the PC\n', 'two.txt': 'first\nsecond\n' } },
      get machine() {
        return { ca1: Array.from({ length: 200 }, (_, i) => 100e6 + i * 5e6),
          sd: hylangCard(this.name, { 'stdin.hl': '(print (ready [stdin]))\n(print (len (ready [stdin] 20)))\n(print (read-line))\n(print (read-line))\n' +
            '(print (ready [stdin] 0.1))\n(print (len (ready [stdin] 20)))\n(print (len (ready [stdin])))\n(print (read-line))\n' }),
          input: '\u0101cd /sd/0; hylang hyready.hl; echo status $status\r' +
            '\u0101{sleep 1; echo one; echo two; sleep 2} | hylang stdin.hl\r' +
            '\u0101hylang\r' + HYREADY_LINES.map(l => '\u0101' + l[0] + '\r' + (l[3] || '')).join('') + '\u0101exit\r' };
      },
      get expect() {
        return ['checks, 0 failed\nstatus\n%', 'stdin.hl\nNIL\n1\none\ntwo\nNIL\n1\n1\nNIL\n%',
          ...HYREADY_LINES.map(l => 'hylang> ' + l[0] + '\n' + l[1] + '=> ' + l[2] + '\n'), 'hylang> exit\n=> exit\n'];
      },
    },
    {
      name: 'hysh', what: 'hylang as the shell (the plan\'s phase 12: hylang -l, login.hl, profile.hl, shell.hl): the rc test\'s lines that stand alone, each an rc line at hylang\'s prompt (rc -c), as at rc\'s; hylang\'s lines by their first character; cd and the prompt; $status and status; bind and unmount in hylang\'s namespace; a usage; & and $apid; Ctrl-C to cat, rc\'s; exit',
      init: 't_rc', cycles: 400e6,
      machine: {
        input: '\u0101hylang -l\r' + HYSH_RC.map(l => '\u0101' + l[0] + '\r').join('') + HYSH_LINES.map(l => '\u0101' + l[0] + '\r').join('') +
          '\u0101cat\r\u0100\x03' + '\u0101echo $status\r' + '\u0101exit\r',
      },
      get expect() {
        let at = '/', out = ['hylang (danlang on the Hydra-16)\nType \'exit\' to Exit\n\n/> '];
        for (const [l, o] of HYSH_RC) out.push('/> ' + l + '\n' + o + '\n/> ');
        for (const [l, o, cd] of HYSH_LINES) { const p = at + '> '; if (cd) at = cd; out.push(p + l + '\n' + (o === null ? '' : o + '\n') + at + '> '); }
        out.push('/> cat\n\n/> echo $status\ninterrupt\n/> exit\n');
        return out;
      },
    },
    {
      name: 'hyintr', what: 'Ctrl-C in a sleep, in a loop that calls nothing (a native function\'s too), at an empty prompt and in an rc line at hylang -l\'s prompt: one "interrupted", and none left for the next prompt or the next line (with shell-prompt a function, and a string)',
      init: 't_rc', cycles: 200e6,
      machine: {
        input: '\u0101hylang -l\r' + '\u0101(sleep 60)\r\u0100\x03' + '\u0101(+ 1 2)\r' + '\u0101(sh "sleep 60")\r\u0100\x03' + '\u0101(+ 2 2)\r' +
          '\u0101(def {shell-prompt} "me> ")\r' + '\u0101(sleep 60)\r\u0100\x03' + '\u0101(+ 3 2)\r' +
          '\u0101(while T NIL)\r\u0100\x03' + '\u0101\u0100\x03' + '\u0101(+ 4 2)\r' + '\u0101sleep 60\r\u0100\x03' + '\u0101(while T NIL)\r\u0100\x03' + '\u0101(+ 5 2)\r' +
          '\u0101(use "native")\r' + '\u0101(native {spin x} {while T (set! x (+ x 1))})\r' + '\u0101(spin 1)\r\u0100\x03' + '\u0101(+ 6 2)\r' + '\u0101(exit)\r',
      },
      expect: ['/> (sleep 60)\n=> Error: interrupted\n/> (+ 1 2)\n=> 3\n/> (sh "sleep 60")\n=> Error: sleep 60: interrupted\n/> (+ 2 2)\n=> 4\n/> (def',
        'me> (sleep 60)\n=> Error: interrupted\nme> (+ 3 2)\n=> 5\nme> (while T NIL)\n=> Error: interrupted\nme> \nme> (+ 4 2)\n=> 6\nme> sleep 60\n\nme> (while T NIL)\n=> Error: interrupted\nme> (+ 5 2)\n=> 7\nme> (use "native")\n=> NIL\n',
        'me> (spin 1)\n=> Error: interrupted\nme> (+ 6 2)\n=> 8\nme> (exit)\n'],
    },
    {
      name: 'hywin', what: 'hylang as a window\'s shell: a card\'s /lib/shell naming /bin/hylang -l, init\'s in window 0 and in a window made (Ctrl-] c: $window, cons.hl\'s window)',
      init: 'init', cycles: 200e6,
      get machine() {
        return { sd: shellCard('/bin/hylang -l', 'shellhy'), input: '\u0101(+ 1 2)\r' + '\u0101echo $window\r' + '\u0101\x1dc' +
          '\u0101echo $window\r' + '\u0101(use "cons")\r' + '\u0101(window)\r' };
      },
      expect: ['0:/> (+ 1 2)\n=> 3\n0:/> echo $window\n\n0:/> ', 'hylang (danlang on the Hydra-16)\nType \'exit\' to Exit\n\n0:/> echo $window\n1\n' +
        '0:/> (use "cons")\n=> NIL\n0:/> (window)\n=> 1\n0:/> '],
    },
  ],
};
