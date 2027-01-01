# Card 5. hylang

<!-- if hybasic -->
Chapter 23 teaches it, and Appendix B lists every function. Start it with `hylang`, and leave with `(exit)`. Run a
file with `hylang file.hl`.
<!-- if hylang -->
Chapter 23 teaches it, and Appendix B lists every function. It's your Hydra's shell, so type it at the `0:/>` prompt. A
line of it starts with `(`, `{` or `[`, or with a short form such as `:(`. Run a file with `hylang file.hl`.
<!-- if hyforth -->
Chapter 23 teaches it, and Appendix B lists every function. Start it with `hylang`, and leave with `(exit)`. Run a
file with `hylang file.hl`.
<!-- end if -->

### The shapes of things

| Written | Is |
|---|---|
| `(f a b)` | A call: work out `a` and `b`, then call `f` with them |
| `{a b c}` | A list, left as it is: data, or code to run later |
| `[a b c]` | A list of the *values* of `a`, `b` and `c` |
| `42`, `2/3`, `1.5`, `#xFF` | Numbers: whole, fractions, decimals, in other bases |
| `"text"` | A string. `\n` inside it is a new line |
| `:name` | An atom: a name that stands for itself |
| `T`, `NIL` | True, and false. `NIL` is also "nothing", and the empty list |
| `; text` | A comment |

### Names and functions

```text
(def {x} 10)                       ; a global name          short: :(x 10)
(fun {square n} {* n n})           ; a named function
(fn {n} {* n 2})                   ; a function with no name  short: @({n} {* n 2})
(let {{a 1} {b 2}} (+ a b))        ; names for one expression
(do =(a 5) (print a) (* a a))      ; several things in turn: =( makes a name of this function's own
(set! {x} 11)                      ; change a name where it was made
```

### Numbers and tests

| Functions | What they give |
|---|---|
| `(+ a b ...)` `(- a b)` `(* a b ...)` `(/ a b)` | Exact answers: `(/ 10 4)` is `5/2` |
| `(mod a b)`, `(div a b)` | The remainder, and the whole part, rounded down |
| `(rem a b)`, `(quot a b)` | The same, rounded toward zero, for whole numbers |
| `(sqrt x)`, `(pow x y)`, `(abs x)` | |
| `(to-fixed x 2)`, `(truncate x)`, `(round x)` | A decimal to 2 places, the whole part, and the nearest whole number |
| `(random n)`, `(random-seed s)` | A whole number from 0 to *n* − 1, by chance. The same seed, from 0 to 32767, gives the same numbers again |
| `(== a b)` `(!= a b)` `(< a b)` `(> a b)` `(<= a b)` `(>= a b)` | `T` or `NIL` |
| `(and a b)` `(or a b)` `(not a)` | |

### Decisions and loops

```text
(if (> x 5) "big" "small")
(cond {(< x 0) "negative"} {(== x 0) "zero"} {T "positive"})
(dotimes {i 3} (print i))                    ; 0 1 2
(each {x {1 2 3}} (print x))
(while (< x 20) (set! {x} (+ x 1)))
(fun {fact n} {if (< n 2) 1 (* n (fact (- n 1)))})    ; a function that calls itself
```

### Lists

| Functions | What they give |
|---|---|
| `(len l)`, `(fst l)`, `(snd l)`, `(thd l)`, `(last l)` | How many items, and the first, second, third and last |
| `(nth 2 l)` | Item 2, counting from 0 |
| `(head l)`, `(tail l)`, `(cons x l)`, `(join l m)` | A list of the first item, the rest, *x* put in front, and two lists joined |
| `(range 5)`, `(range 1 11)` | `{0 1 2 3 4}`, and `{1 2 ... 10}` |
| `(map f l)`, `(filter f l)` | *f* of every item, and the items *f* is true of |
| `(any? f l)`, `(all? f l)` | Is *f* true of any item? Of every one? |
| `(sum l)`, `(sort l)`, `(reverse l)`, `(elem? x l)` | |
| `(eval {+ 1 2})` | Run a list as code. This one gives 3 |

### Strings, hashes, printing

| Functions | What they do |
|---|---|
| `(+ "a" "b" 3)` | Join them, into `"ab3"`. A string must come first |
| `(len s)`, `(substring s 0 5)`, `(str-upper s)` | |
| `(str-split s " ")`, `(str-join l " ")` | A string to a list of words, and back |
| `(format "{} is {}" a b)` | Fill each `{}` with the next value |
| `(val s)`, `(to-str x)` | A string to a number, and anything to a string |
| `(def {h} #({{:name "Rex"} {:legs 4}}))` | A hash, which keeps values under names |
| `(h :name)`, `(hash-put h {:legs 3})`, `(hash-keys h)` | Look up a value, change one, and list the names |
| `(print a b)`, `(write a b)` | Print with a new line, and without one |
| `(read-line)` | A line typed at the keyboard, as a string |

### Characters (section 23.11)

| Functions | What they give |
|---|---|
| `(str-chars s)` | A list of the string's characters |
| `(char-code \A)`, `(code-char 66)` | A character's code, 65, and the character for a code, `\B` |
| `(alpha? c)` `(digit? c)` `(upper? c)` `(lower? c)` | Is it a letter? A digit? A capital? A small letter? |
| `(str-lower s)` | The string in small letters |

### Files, programs, and the rest

| Written | What it does |
|---|---|
| `args` | In a program run from a file: a list of the file's name and its arguments |
| `(load "f.hl")` | Run a file's expressions, so that its functions are yours to try |
| `(read-file p)`, `(read-lines p)` | A whole file as a string, and its lines as a list |
| `(write-file p x)`, `(append-file p x)` | Write a file, made or emptied first, and add to a file's end |
| `(sh "ls /rom")`, `(sh-out "date")` | Run a command line with rc, and the same, giving back what it printed |

Chapter 24 has the rest of the Hydra: the time, the screen, sound and drawing.

### Waiting for several things at once (sections 24.9 and 24.11)

```text
(use "events")
(every 1 (fn {} {write "tick "}))                 ; every second (once: after)
(on :keys :press (fn {source key} {print key}))
(start {do (print "one") (nap 2) (print "two")})  ; code that waits in the middle
(run-events)                                      ; until one says (stop-events)
```

### When it goes wrong (section 23.13)

| You see | It means |
|---|---|
| `Unbound Symbol 'x'` | A name hylang doesn't know. A spelling slip? |
| A prompt of spaces | A `(`, `{` or `"` isn't closed yet |
| `<function>` for an answer | Too few arguments |
| `Unbound Symbol 'n'`, defining a function | The body is in `( )`, and it should be in `{ }` |
