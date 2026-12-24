// ****************************************************************************
// hyfuzz.js - texts for hylang's thaw that whoever wrote them meant no good by (docs/design/plans/FREEZE.md, 8d): good ones (a run
// stopped in each kind of frame, functions, data), each changed in a place or three, as chance has it: a part of it gone, twice, or
// another's; a number, a name, a bracket another; a letter.  scripts(seed, count) is hylang scripts of 240 texts each.  In them each
// text is thawed into a closed scope, called if it's a function (a run's rest is), then frozen, thawed and frozen again, which must
// be the same text; and every 60 texts, and at the end, a good run is thawed, gone on with and frozen, to see that hylang is right
// still.  They print what's wrong, and at the end how many texts came to what (tests.js's hydamaged).
// HYDAMAGED='SEED COUNT' in the environment has the test run others, or more.
'use strict';

const GOOD = String.raw`
(run 1 {{30 2}} {})
(run 1 {{14 "lost"}} {})
(run 1 {{4 1 {3}}} {(env 0)})
(run 1 {{5 1 {4}}} {(env 0)})
(run 1 {{6 1 {4}}} {(env 0)})
(run 1 {{13 1 {5}}} {(env 0)})
(run 1 {{3 1 {(asks 2)}}} {(env 0)})
(run 1 {{29 1 {(asks 2)}}} {(env 0)})
(run 1 {{1 1 {2 (asks 3)}} {1 1 NIL}} {(env 0)})
(run 1 {{4 2 {{+ z 1}}} {7 2}} {(env 0) (env 1 {z 9})})
(run 1 {{25 7 2 NIL 1 {3} (fun 1 {x} {asks x})}} {(env 0)})
(run 1 {{27 2 {{1 2}}} {12 2 {s}}} {(env 0) (env 1 {s NIL})})
(run 1 {{23 1 {{< :less} {= (asks 2)} {(asks 3)}}}} {(env 0)})
(run 1 {{32 1 NIL (at 2)}} {(env 0) (hash {:a 1} {:b {2 3}})})
(run 1 {{10 0 1 NIL {hyr-h}} {4 1 {(list hyr-g hyr-h)}}} {(env 0)})
(run 1 {{11 a 2 {(list a b c)} {{b (+ a (asks 2))} {c a}}}} {(env 0) (env 1)})
(run 1 {{19 2 x {(set! {s} (cons x s))}} {12 2 {s}}} {(env 0) (env 1 {s NIL})})
(run 1 {{22 2 i {(set! {s} (cons i s))}} {12 2 {s}}} {(env 0) (env 1 {s NIL})})
(run 1 {{16 2 NIL {(< n 2) (set {n} (+ n 1)) (asks 2)}}} {(env 0) (env 1 {n 1})})
(run 1 {{4 2 {{p q}}} {9 1 2 {1 2}} {12 2 {(list p q z)}}} {(env 0) (env 1 {z 9})})
(run 1 {{28 (fun 2 {x} {set! {s} (cons x s)})} {12 2 {s}}} {(env 0) (env 1 {s NIL})})
(run 1 {{15 2 NIL {(asks n) (asks 2) (set {n} (+ n 1))}} {12 2 {n}}} {(env 0) (env 1 {n 0})})
(run 1 {{21 3 i {(asks 0) (set! {s} (cons (+ i (asks 1)) s))} {(set! {s} (cons (+ i (asks 1)) s))} 2 0} {12 2 {s}}} {(env 0) (env 1 {s NIL}) (env 2 {i 0})})
(run 1 {{2 3 NIL (the *) 0} {2 3 NIL (the +) 0} {10 2 3 NIL {s}} {20 3 0 (fun 2 {i} {set! {s} (+ s (* i (asks i)))})} {12 2 {s}}} {(env 0) (env 1 {s 0}) (env 2 {i 0})})
(run 1 {{2 3 NIL (the *) 1} {2 3 NIL (the +) 0} {10 2 3 NIL {s}} {17 {2 3} (fun 2 {x} {set! {s} (+ s (* x (asks x)))})} {12 2 {s}}} {(env 0) (env 1 {s 0}) (env 2 {x 1})})
(run 1 {{18 3 x {(set! {s} (cons x s)) (asks x) (set! {s} (cons (asks 2) s))} {(set! {s} (cons (asks 2) s))} {{2 3} "c"}} {12 2 {s}}} {(env 0) (env 1 {s {1}}) (env 2 {x 1})})
(run 1 {{8}} {})
(fn {x} {list (* 2 x) x} {k 2} {l {1 \b}})
(fn {n} {if (zero? n) :done (me (- n 1))} {me})
(fn NIL {list a b (e 1)} {a 1} {b {2 (hash {:x 3})}} {e (fn {x} {+ x a} {a 9})})
{1 -3 1/3 123456789012345678901234567890 :atom \rcurly "a\n" {1 {:three NIL}} (hash {:a 1} {"b" {2 3}})}
{1 (run 1 {{2 0 NIL (the +) 10}} {})}
(run 1 {{2 1 {r} (the list) 1}} {(env 0 {r (rest {{2 0 NIL (the +) 10}})})})
(run 1 {{2 1 {(eval q) (len q)} (the list)}} {(env 0 {n 4} {q (in 1 {+ n 1 ("value" (at 2)) ("value" (the +))})}) (hash {:a (self 2)} {:f (fun 1 {x} {list x &0 (&0 :a)})})})
(run 1 {{25 2 1 NIL 0 {2 3} (bound (the +) 1)}} {(env 0 {e (error "kept" :why)} {c (code (+ 1 2))})})
(run 1 {{2 0 NIL (the join) {(error "e" :c) 2}} {2 1 NIL (the list) (error "e" :c) 2}} {(env 0 {a (error "x" NIL)})})
(run 1 {{2 0 NIL (rest {{2 0 NIL (the cons) 1}})} {12 1 {(eval c) (h :up 1)}}} {(env 0 {c (in 1 (list 1 "a"))} {h (at 2)}) (hash {:up (fun 1 {by} {(&0 :n)})} {:n 1 :__private})})
`.trim().split('\n');
const NUMBERS = ['0', '1', '-1', '2', '3', '4', '7', '8', '25', '39', '40', '127', '128', '255', '256', '16383', '16384', '-16384', '-16385',
  '1.5', '1/2', '99999999999', 'NIL', 'T', '()', '{}'];
const EACH = 240, MOST = 900;                                 // (Texts a script; a text's most characters)

const open = t => t === '(' || t === '{', close = t => t === ')' || t === '}', word = t => !open(t) && !close(t);
const tokens = s => s.match(/"(?:[^"\\]|\\.)*"|[(){}]|[^\s(){}"]+/g) || [];
const text = t => t.map((x, i) => (i && !open(t[i - 1]) && !close(x) ? ' ' : '') + x).join('');
// Where the part of t from i on ends
function partEnd(t, i) {
  if (!open(t[i])) return i;
  for (let j = i, deep = 0; j < t.length; j++) {
    if (open(t[j])) deep++;
    else if (close(t[j]) && --deep === 0) return j;
  }
  return t.length - 1;
}

// A generator of its own, so the texts are the same each run
function damaged(seed, count) {
  let state = (seed * 7919 + 1) >>> 0;
  const rnd = n => { state = (Math.imul(state, 1103515245) + 12345) >>> 0; return (state >>> 8) % n; };
  const pick = a => a[rnd(a.length)];
  const good = GOOD.map(tokens), words = [...new Set(good.flat().filter(word))];
  const part = t => {                                         // (One of its parts: from, to)
    for (let k = 0; k < 50; k++) { const i = rnd(t.length); if (!close(t[i])) return [i, partEnd(t, i)]; }
    return [0, 0];
  };
  const cut = t => { const [i, j] = part(t); return t.slice(i, j + 1); };
  const kind = t => open(t[0]) ? t[0] + (t[0] === '(' ? t[1] : '') : /^-?\d+$/.test(t[0]) ? 'n' : t[0][0] === '"' ? '"' : t[0][0] === ':' ? ':' : 'a';
  const places = (t, f) => t.map((x, i) => f(x) ? i : -1).filter(i => i >= 0);
  const change = [
    (t, i, j) => { t.splice(i, j - i + 1); },
    (t, i, j) => { t.splice(i, 0, ...t.slice(i, j + 1)); },
    (t, i, j) => { t.splice(i, j - i + 1, ...cut(pick(good))); },
    (t, i) => { t.splice(i, 0, ...cut(pick(good))); },
    t => { const p = places(t, x => /^-?\d+$/.test(x)); if (p.length) t[pick(p)] = pick(NUMBERS); },
    t => { const p = places(t, word); if (p.length) t[pick(p)] = pick(words); },
    t => { const p = places(t, word); if (p.length) t[pick(p)] = pick(NUMBERS); },
    (t, i, j) => {                                            // (Two parts, the other's place each)
      const [a, b] = part(t);
      if (b < i || a > j) {
        const [p, q] = a < i ? [[a, b], [i, j]] : [[i, j], [a, b]];
        t.splice(0, t.length, ...t.slice(0, p[0]), ...t.slice(q[0], q[1] + 1), ...t.slice(p[1] + 1, q[0]), ...t.slice(p[0], p[1] + 1), ...t.slice(q[1] + 1));
      }
    },
    t => {                                                    // (A list's brackets the other kind)
      const p = places(t, open);
      if (p.length) { const i = pick(p), e = partEnd(t, i), was = t[i]; t[i] = was === '(' ? '{' : '('; t[e] = was === '(' ? '}' : ')'; }
    },
    t => { const s = text(t).split(''); s[rnd(s.length)] = String.fromCharCode(32 + rnd(95)); t.splice(0, t.length, ...tokens(s.join(''))); },
    ...Array(4).fill((t, i, j) => {                           // (A part, another of its own kind)
      for (let k = 0; k < 40; k++) { const o = cut(pick(good)); if (kind(o) === kind(t.slice(i, j + 1))) { t.splice(i, j - i + 1, ...o); return; } }
    }),
  ];
  const out = [];
  while (out.length < count) {
    const t = pick(good).slice();
    for (let n = 1 + rnd(3); n; n--) { pick(change)(t, ...part(t)); if (!t.length) t.push('1'); }
    const s = text(t);
    if (s.length < MOST) out.push(s);
  }
  return out;
}

const string = s => '"' + s.replace(/[\\"]/g, c => '\\' + c) + '"';
const RUN = '(run 1 {{2 3 {c} (the list)} {18 3 x {(hash-put h {:me h}) (list (asks x) c)} NIL {2}} {12 2 {(c q)}}} {(env 0 {h (at 4)}) ' +
  '(env 1 {q (in 2 {asks ("b" 1)})} {c (bound (the cons) 1)}) (env 2 {x 1}) (hash {:n 1 :t} {:me (at 4)} :u)})';
const HEAD = `(def {names} {+ - * / < > def set set! fun fn if do let and or while each dotimes <=> eval list cons len nth fst snd last map filter foldl foldr
  any? all? find count min max eq neq zero? one? reverse try error error? error-message error-code hash-create hash-put hash-get hash-locked?
  pause prompt str-upper to-str str-chars from-bytes nil? join 1+})
(def {lib} NIL)
(fun {fresh} {do
  (def {lib} (new-scope names #({{:ms 150} {:kb 40}})))
  (lib {(do (def {asks} (fn {x} {pause (fn {k} {list :asks k})})) (def {two-of} (fn {a b} {list a b}))
    (def {n-calls} (fn {n} {if (zero? n) (asks 0) (+ 1 (n-calls (- n 1)))})))})})
(def {good} ${string(RUN)})
(def {after} ${string(RUN.replace('NIL {2}}', 'NIL NIL}').replace('{x 1}', '{x 2}'))})
(fun {right?} {do (fresh) (and (eq (freeze (thaw good lib)) good) (eq (freeze (snd ((thaw good lib) 5))) after)
  (eq (try (thaw "(run 1 {{2 0 NIL}} {})" lib) :no) :no) (eq (len (range 100)) 100))})
(def {refused called values wrong} 0 0 0 0)
(fun {one text} {do
  =(v (try (thaw text lib) :refused))
  (cond {(eq v :refused) (def {refused} (+ refused 1))} {(not (function? v)) (def {values} (+ values 1))} {T (called-too text v)})})
(fun {called-too text f} {do
  (def {called} (+ called 1))
  (try (do (f 5) NIL) NIL)
  =(again (try (freeze f) NIL))
  (if again (if (eq (try (freeze (thaw again lib)) &err) again) NIL (is-wrong text)))})
(fun {is-wrong what} {do (def {wrong} (+ wrong 1)) (print "wrong:" what)})
(fun {still at} {if (right?) NIL (is-wrong (+ "hylang, by " (to-str at)))})
(fresh)
`;
function scripts(seed, count) {
  const texts = damaged(seed, count), files = {};
  for (let at = 0; at < texts.length; at += EACH) {
    const lines = texts.slice(at, at + EACH).map((t, i) => '(one ' + string(t) + ')' + (i % 60 === 59 ? '(still ' + (at + i + 1) + ')' : ''));
    files['bad' + at / EACH + '.hl'] = HEAD + lines.join('\n') + '\n(still :last)\n(print (format "{} refused, {} called, {} values, {} wrong" refused called values wrong))\n';
  }
  return files;
}
// What the scripts said: { ended, refused, called, values, wrong }
function said(out) {
  const each = [...out.matchAll(/^(\d+) refused, (\d+) called, (\d+) values, (\d+) wrong\r?$/gm)], sum = i => each.reduce((n, m) => n + +m[i], 0);
  return { ended: each.length, refused: sum(1), called: sum(2), values: sum(3), wrong: sum(4) };
}

module.exports = { scripts, said };
