# hylang

hylang is **danlang on the Hydra-16**: a lisp with integers of any size, exact fractions, hashes and closures, and the
Hydra's files, tasks, memory and devices a function away.  The language is danlang's exactly: its specification is
danlang's `reference.md` (<https://github.com/SNSTRUTHERS/danlang>), and danlang's own regression suite (1,530
checks) runs on the Hydra unchanged.  It's written in 65C02 assembly (`hydra-os/modules/hylang/`), eight banks of the
paged ROM, with a bytecode machine and native code.

## Contents

1. [Starting it](#starting-it)
2. [The basics](#the-basics)
3. [Numbers](#numbers)
4. [Lists, strings and hashes](#lists-strings-and-hashes)
5. [Control](#control)
6. [Files and programs](#files-and-programs)
7. [Events](#events)
8. [Waiting in the middle](#waiting-in-the-middle)
9. [Runs stopped in the middle](#runs-stopped-in-the-middle)
10. [Closed scopes](#closed-scopes)
11. [Values as text](#values-as-text)
12. [Conversations with a page's reader](#conversations-with-a-pages-reader)
13. [The Hydra's built-ins](#the-hydras-built-ins)
14. [The device libraries](#the-device-libraries)
15. [Native functions](#native-functions)
16. [Every system call](#every-system-call)
17. [Errors and Ctrl-C](#errors-and-ctrl-c)
18. [hylang as a shell](#hylang-as-a-shell)
19. [Where hylang differs from danlang](#where-hylang-differs-from-danlang)
20. [How it's built](#how-its-built)

---

## Starting it

| Typed at the shell's prompt | What runs |
| :--- | :--- |
| `hylang` | The REPL: each expression typed is evaluated, its value shown after `=> `; `exit` ends it |
| `hylang file.hl a b` | A script: the file run, then hylang ends (`args` is `{"file.hl" "a" "b"}`); a file whose first line is `#!/bin/hylang` runs by its name too |
| `hylang -l` | hylang as a login shell, over rc ([below](#hylang-as-a-shell)) |

```
0:/> hylang
hylang (danlang on the Hydra-16)
Type 'exit' to Exit

hylang> (+ 1 2)
=> 3
```

At the REPL the console edits the line (Up and Down for the last ones), and an expression that isn't closed asks for
another line.  `(exit n)` ends a script with a status.

---

## The basics

An **S-expression** `(f a b)` calls `f` with the values of `a` and `b`; a **Q-expression** `{a b}` is a list, as it's
written (data, or code to run later); `[a b]` is a list of the values.  Names are case-insensitive.

```
hylang> (def {x} 5)
=> NIL
hylang> (* x x)
=> 25
hylang> (fun {sq n} {* n n})
=> NIL
hylang> (sq 12)
=> 144
hylang> (map (fn {n} {* n n}) {1 2 3})
=> {1 4 9}
```

* `def` binds globally, `set` in the current scope, `set!` changes the nearest binding.
* `fn` makes a function (a closure); `fun` defines one by name.
* A function given fewer arguments than its formals is **partially applied**: with `(fun {add a b} {+ a b})`, `(map (add
  10) {1 2 3})` is `{11 12 13}`.  Extra arguments past the formals are `&1`, `&2` ...
* **Seven prefixes** are shorthand for a call: `?(c a b)` is `(if c a b)`, and `=` `set`, `:` `def`, `#` `hash-create`,
  `@` `fn`, `.` `unpack`, `~` `format`.

---

## Numbers

Integers have no fixed size (on the Hydra, up to 255 bytes: some 614 digits), **division is exact**, and a decimal
written with a point is a fixed decimal, exact too:

```
hylang> (pow 2 100)
=> 1267650600228229401496703205376
hylang> (/ 1 3)
=> 1/3
hylang> (+ 1/3 1/6)
=> 1/2
hylang> (+ 0.1 0.2)
=> 0.3
```

**Bases** are read with `#` (`#xFF`, `#b101`, `#16rFF`) and written with `(to-str n "x")` (`FF`; `"#x"` writes `#xFF`)
or `format`'s `{x}`.  A fraction in another base has a radix point where it ends (`(to-str 1/2 "#b")` is `#b0.1`), and
complex numbers are written as they're read, `1+2i`.  `(base "x")` makes a base the one everywhere: numbers are printed
in it and read in it, a program's too (there a bare number starts with a digit: `0FF`), until `(base "d")`.

```
hylang> (base "x")
=> "d"
hylang> (+ 0FF 1)
=> 100
hylang> (base "d")
=> "x"
```

`hex`, `bin`, the bit functions (`bit-and`, `shl` ...), `lo`, `hi` and `word` are for bytes and words.  Complex numbers,
`random`, `truncate` and `to-fixed` are there too (`(random-seed n)` starts `random` again from n, a whole number 1 to
32767, so the same numbers come after it each time; 0, from the ticks and the clock, as hylang does as it starts;
below 0 or past 32767, an error), and
`(number-bytes n)` and `(bytes-number b)` give a number's bytes in the stored format every language of the Hydra shares.

**Whole-number division** is built in: `(quot a b)` divides two integers rounding toward zero and `(rem a b)` gives its
remainder, with the sign of *a* (BASIC's `\` and `MOD`, Forth's `/` and `mod`); `(div a b)` rounds down instead and `(mod a b)`
gives that remainder, with the sign of *b*.  Fixnums are divided where they're met, larger integers by the numbers
library; `quot` and `rem` of anything but integers are an error (`Cannot perform 'quot' on non-integers`), as a divisor
of 0 is (`Division by zero.`), while `div` and `mod` take any real numbers (the whole number below *a*/*b*, and *a* less
*b* times it):

```
hylang> (list (quot -7 2) (rem -7 2) (div -7 2) (mod -7 2))
=> {-3 -1 -4 1}
hylang> (list (quot 100000 -7) (div 7.5 2) (mod 7.5 2))
=> {-14285 3 1.5}
```

**The math functions**, `sqrt`, `exp`, `log`, `sin`, `cos`, `tan`, `atan`, `(pi)` and `pow` of any real power, are exact
when their answer is, and otherwise a fixed decimal of `(digits)` significant digits (12 at the start; `(digits n)`
sets it, 1 to 100), correctly rounded:

```
hylang> (list (sqrt 9/4) (sqrt 2) (pow 8 1/3) (pow 2 0.5))
=> {3/2 1.41421356237 2 1.41421356237}
hylang> (list (sin 1) (log -1) (exp 100))
=> {0.841470984808 3.14159265359i 26881171418200000000000000000000000000000000}
hylang> (digits 30)
=> 12
hylang> (pi)
=> 3.14159265358979323846264338328
```

---

## Lists, strings and hashes

```
hylang> (filter even? (range 1 10))
=> {2 4 6 8}
hylang> (len "hydra")
=> 5
hylang> (def {h} #({{:name "hydra"} {:tasks 16}}))
=> NIL
hylang> (h :name)
=> "hydra"
hylang> (format "{} has {} tasks" (h :name) (h :tasks))
=> "hydra has 16 tasks"
```

* **Lists**: `head`, `tail`, `join`, `nth`, `take`, `drop`, `reverse`, `sort`, `map`, `filter`, `foldl`, `find`, `zip` ...
  Lists, strings and numbers are immutable and shared, never copied.
* **Strings** are bytes: `substring`, `index-of`, `str-split`, `str-join`, `str-replace`, `str-upper` ...; `+` of a string
  joins what follows as `print` shows it (`(+ "n=" 5)`).
* **Hashes** are called with a key to look it up, and a function in one is a method (`(obj :add 3)`, `&0` the hash).
* **Buffers** are bytes changed in place: `(buffer 16)`, `buffer-get`, `buffer-put`, `buffer-fill`, `buffer-copy`.

---

## Control

`if`, `cond`, `case`, `and`, `or`, `while`, `each`, `dotimes`, `do`, `let`:

```
hylang> (if (> 5 3) "bigger" "smaller")
=> "bigger"
hylang> (dotimes {i 3} (print "line" i))
line 0
line 1
line 2
=> NIL
hylang> (fun {fact n} {if (zero? n) 1 (* n (fact (- n 1)))})
=> NIL
hylang> (fact 30)
=> 265252859812191058636308480000000
```

A branch of `if` written as a Q-expression is that data, not run: write `(if c (a) (b))`, not `{a}`.  A call in tail
position takes its caller's place, so a tail-recursive loop runs in constant space; other calls nest 2,500 deep at most.

---

## Files and programs

```
hylang> (write-file "/ram/x.txt" "hello file")
=> NIL
hylang> (read-file "/ram/x.txt")
=> "hello file"
hylang> ((stat "/ram/x.txt") :length)
=> 10
hylang> (sh-out "ls /rom/bin | wc -l")
=> "     73\n"
hylang> (run "ls" "/rom")
README
bin/
doc/
lib/
songs/
=> 0
```

| Area | Functions |
| :--- | :-------- |
| Files | `read-file`, `read-lines`, `write-file`, `append-file`, `ls`, `dir`, `stat` (a hash: `:name`, `:length`, `:dir`, `:mtime`, `:mode`, `:qid`, `:dev`), `exists?`, `dir?`, `file?`, `mkdir`, `remove`, `rename`, `copy-file`, `glob`, `cd`, `cwd` |
| Streams | `open`, `read-line`, `read-byte`, `read-bytes`, `write-bytes`, `seek`, `close`; `stdin`, `stdout`, `stderr` are fds 0-2; `(ready [s1 s2] 5)`: those of them with something to read, waited for up to 5 seconds (NIL: none) |
| Programs | `(run prog args...)` (its exit code), `(sh line)` (rc's), `(sh-out line)` (its output), `(sh-open line)` (its output as a stream, read while it runs: `close` it), `(spawn prog args...)`, `(wait task)`, `(kill task)` |
| The environment | `$name`, `(env name)`, `(env)` (all of it), `setenv`, `unsetenv`: rc's variables |
| The clock | `(time)` (seconds since 2000-01-01), `(date)`, `(ticks)`, `(tick-rate)` (200), `(sleep 1/10)`, `(clock)` |
| Keys | `(key)` (the next key, raw: a character, or `:up`, `:f1` ...), `(key?)` |
| Events | `(use "events")`, then `(on :keys :press f)`, `(every 0.5 f)`, `(run-events)` ...: [below](#events) |
| Waiting in the middle | `(start {... (nap 0.5) ... (await :keys :press) ...})`: [below](#waiting-in-the-middle) |
| A run stopped part-way | `(prompt code...)`, and `(pause f)` in it: [below](#runs-stopped-in-the-middle) |
| Code that isn't yours | `(new-scope names options)`: [below](#closed-scopes) |
| Values as text | `freeze` and `thaw`: [below](#values-as-text) |
| Text nobody can change | `seal`, `unseal`, `new-key`: [below](#values-as-text) |
| A conversation of many pages | `(use "talk")`, then `(grid-talk code key)`: one function, `talk`, that asks a page's reader for one thing after another (`ask`), and keeps nothing between their answers.  `(answer "hello.idml" f)` puts it at `/dev/ask/hello.idml`, for programs here and, through `exportfs`, on a PC ([below](#conversations-with-a-pages-reader)) |
| Libraries | `(load "file")` runs a file; `(use "name")` loads a library once, from `/lib/hylang` |

---

## Events

`(use "events")` is for a program that waits for several things at once: keys, times, a command's output, notes, and events of
its own.  You say which function handles what, then `run-events` waits, and calls each function as its event comes.

```
hylang> (use "events")
=> NIL
hylang> (on :keys :press (fn {source key} {if (eq key \q) (stop-events) (write key)}))
=> NIL
hylang> (every 1 (fn {} {write "tick "}))
=> 3
hylang> (run-events)
tick htick itick tick => NIL
```

(`h`, `i` and `q` were typed: `q` stopped it.)  An event has a source (any value), a name (an atom, a string or a whole number) and
its data.

| Function | Does |
| :--- | :--- |
| `(on source event f)` | `f` called, `(f source data)`, when that source's event comes; source `T`: any source's |
| `(off source event [f])` | `f` no longer; without it, none of that event's handlers |
| `(signal source event [data [default]])` | It has happened: its handlers are called when `run-events` gets to it.  `default`, a function like a handler, is called after them when there are none, or one's value is `T` |
| `(after secs f)`, `(every secs f)` | `(f)` called once, that long from now, or again and again (once for the turns a slow one missed); the timer, a number.  To the tick, 5 ms; 15 days off at most |
| `(cancel timer)` | That timer, not any more |
| `(run-events [secs])` | Wait and call them, till `stop-events`, or nothing more can come, or the time's over |
| `(stop-events)`, `(clear-events)` | The run ended, after this handler; every handler, timer and waiting event gone |

What signals itself, while there's a handler for it:

| Source and event | Comes | Data |
| :--- | :--- | :--- |
| `:keys :press` | At a key | The key, as `(key)` gives it: `\a`, `:up` |
| A stream, `:ready` | While there's something to read, or its end has come | `NIL` |
| `:notes`, `:interrupt` (Ctrl-C), `:hangup`, `:alarm`, `:brk` or 16-31 | At that note | `NIL` |
| Any source, `:error` | When a handler of that source's fails | A hash: `:event`, `:message`, `:code` |

A handler runs to its end before the next is called.  Its error ends `run-events`, and is its value, unless you asked for that
source's `:error`.  A note nobody asked for does what it always does; so does a second Ctrl-C while the first still waits to be
handled, so a program stuck in a loop can be stopped.

**Everything has its turn.**  What's signalled goes in rounds, those waiting now, in their order; between two rounds, every 4 ticks
(20 ms), a timer whose time has come, a key and the streams have theirs.  So a long job can be done a piece at a time, by a handler
that signals its own event again (`/sd/0/sample/events/primes.hl`), and nothing else is kept waiting.  The other examples there:
`stopwatch.hl`, `jobs.hl` (commands side by side), `react.hl` (a game, with `start` and `await-any`).

**Streams.**  `(sh-open line)` is a command line's output as a stream, read while the command runs; a device's file is a stream too
(`/dev/gpio/ca1`: an edge on that pin).  `:ready` comes again till what's there has been read, and at the end till the handler is
taken off:

```
hylang> (fun {got s data} {do =(line (read-line s)) (if line (print "It said:" line) (do (off s :ready) (close s)))})
=> NIL
hylang> (def {cmd} (sh-open "echo one; sleep 1; echo two"))
=> NIL
hylang> (on cmd :ready got)
=> NIL
hylang> (run-events)
It said: one
It said: two
=> NIL
```

`(close s)` of such a stream waits for the command, and gives its exit code.  `(ready streams [secs])`, a built-in, is the wait by
itself: those of the streams with something to read (`:keys` may be one), or `NIL` after that long.

**Tables of their own.**  `(new-events)` makes a table of events apart from the program's, for a page's or a library's:
`events-on`, `events-signal`, `events-run` and so on take it first, and all their other arguments.  The library's source,
[/lib/hylang/events.hl](../../hydra-os/romfs/lib/hylang/events.hl), lists them.
A [closed scope](#closed-scopes) gets a copy of a table, as of any hash, and an empty one: give it a function that signals in yours.

---

## Waiting in the middle

A handler can't wait.  Code begun by `start` can, on its next line, and what else there is goes on meanwhile:

```
hylang> (fun {light name secs} {start {dotimes {i 3} (do (print name) (nap secs))}})
=> NIL
hylang> (light "red" 1)
red
=> NIL
hylang> (light "green" 0.7)
green
=> NIL
hylang> (run-events)
red
green
green
red
=> NIL
```

| Function | Does |
| :--- | :--- |
| `(start {code})` | The code run till it first waits (`NIL`), or ends, or fails (its error).  The rest is run by `run-events`, as what it waits for comes |
| `(await source event)` | The event's data, once it comes |
| `(await-any {{source event} ...} [secs])` | The first of several, `{source event data}`; `NIL`: none in that time |
| `(nap secs)` | `NIL`, after that long |

They wait in code begun by `start` and in all it calls, but not in a function that a built-in (`sort`, say) is calling.  A handler
that's to wait says `start` itself.  Code in a `start` is evaluated, not run compiled: 2 to 15 times slower, so what's long to work
out goes before it, or in a handler of its own.

---

## Runs stopped in the middle

`await` is made of two built-ins.  `(prompt code...)` runs its code; `(pause f)`, in it, stops the run there, and calls `f` with the
rest of it, as far as the `prompt`, as a function.  `f`'s value is `prompt`'s.

```
hylang> (prompt (+ 1 (pause (fn {rest} {def {later} rest}))))
=> NIL
hylang> (later 10)
=> 11
hylang> (later 100)
=> 101
```

Called with a value, the rest goes on as if that had been the `pause`'s, up to the end of its `prompt`; a `pause` it comes to
stops it again.  It can be called as often as you like, and starts from the same place each time: variables it changed with
`set!` stay changed, though.  `(pause f)` outside a `prompt`, or in a function that a built-in is calling, is an error.

---

## Closed scopes

`(new-scope names [options])` makes a place to run code that isn't yours: a function, which runs code with the names it's given and
no others.

```
hylang> (def {room} (new-scope {+ * print def fun}))
=> NIL
hylang> (room {(* 6 7)})
=> 42
hylang> (room {(remove "/sd/0/diary.txt")})
=> Error: Unbound Symbol 'remove'
hylang> (room {(fun {double n} {* 2 n}) (double 21)})
=> 42
```

* **`names`** is a list: each a name, with the value it has in the program, or `{name value}`.  250 at most.
* **`(room {x...})`** runs the expressions there in turn, and gives the last one's value.  `(room f x...)` calls the function `f` there.
  What's defined there stays there, for the next run.
* **A function runs where it was made**, whoever calls it.  So a function of yours among the names is how code in there reaches
  anything else, and it does so with your rights, not the scope's.
* **Data and functions cross, code doesn't.**  A hash crosses as a copy, a buffer or a stream as itself.  A list with a symbol or an
  S-expression in it is the error `Code can't pass into a scope or out of it`.

| Option | |
| :--- | :--- |
| `:library T` | hylang's library is there too, a copy of its own, for the built-ins that were given |
| `:ms n` | The milliseconds a run there may take; then `Out of time: more than n ms` (`:time`) |
| `:kb n`, `:mb n` | The memory it may add to what's in use; then `Out of memory: more than n KB` (`:nomem`) |

`(new-scope {map + *} #({{:library T} {:ms 2000} {:kb 16}}))` has all three.  `try` there can catch a limit's error, but the next call is that
error again, till the run has ended; Ctrl-C is as firm.  A limit doesn't end a wait (a `sleep`, a read), so the error comes after it.
`exit` and `on-note` are refused there.  Some built-ins are a way out for whoever is given them: the files', of course, and
`poke`, `poke-word`, `bank-write` and `sys`, which can change hylang's own memory.

Making a scope takes about 1 ms for each name, and a call into it 4 ms, at 3.58 MHz; code there runs as fast as the program's.

---

## Values as text

`(freeze x)` is a value as text, to keep in a file or to send, and `(thaw text [scope])` the value again.  Nothing in the text is run.

```
hylang> (freeze {1 "two" :three 4/5})
=> "{1 \"two\" :three 4/5}"
hylang> (thaw (freeze #({{:name "Ann"} {:age 12}})))
=> <hash>{{:name "Ann"} {:age 12}}
hylang> (freeze (let {{n 5}} (fn {x} {+ x n})))
=> "(fn {x} {+ x n} {n 5})"
hylang> ((thaw "(fn {x} {+ x n} {n 5})" (new-scope {+})) 3)
=> 8
```

* **Data**: numbers, strings, characters, atoms, lists and hashes, in danlang's text, so the Hydra and a PC can send each other
  either.
* **A function** goes with the variables it uses, and the functions it calls by their names.  It needs a closed scope to be thawed
  into: it has that scope's names, and its limits.
* **The rest of a run** that `pause` stopped goes too, so a program can stop in the middle, end, and go on when it's next started.
  Only a hylang of the same version can go on with it.  About 220 calls deep is the most.
* **What can't be sent** is an error: a built-in by itself, a buffer, a stream, a list with code in it.
* 8,184 characters are the most, and a string in it can have 4,096.

**Seals.**  `(seal text key)` is the text with 64 characters before it that only the key makes (HMAC-SHA-256); `(unseal sealed key)` is
the text again, or the error `'unseal': it isn't as it was sealed`.  A seal hides nothing: anyone can read the text.  The key is any
text of 16 characters or more; `(new-key)` makes one of 64, to be kept in a file.  A run that's been out of your hands should
be unsealed before it's thawed.

---

## Conversations with a page's reader

A page that asks its reader something, then something else because of the answer, is one function here, `talk`, however many
pages it takes.  `ask` sends a page, and its value is what the reader put in the page's form:

```
(use "talk")
(def {key-file} "/sd/0/talk.key")
(if (not (exists? key-file)) (write-file key-file (new-key)))
(def {hello} (grid-talk {
  (fun {talk} {do
    =(said (ask {{:form NIL {:input {{:name "who"}} "Your name?"} {:input {{:type "button"} {:action "submit"}} "Say it"}}}))
    =(name (hash-get said :who))
    (while (eq name "")
      =(name (hash-get (ask {{:p NIL "I didn't hear that."} {:form NIL {:input {{:name "who"}} "Your name?"} {:input {{:type "button"} {:action "submit"}} "Say it"}}}) :who)))
    [[:h1 NIL "Hello, " name]]})} (read-file key-file)))
(answer "hello.idml" hello)
(run-events)
```

Run that (`hylang hello.hl &`), and `/dev/ask/hello.idml` is its first page.  A reader's program writes an answer to it and reads
the next page ([how](../04-drivers/kdev.md#files-whose-questions-a-program-answers)).  On a PC, `exportfs` serves it with
the Hydra's other files.

An answer is a hash as `freeze` writes it, `(hash {:who "Ann"} {:talk-rest "..."})`: each input's value by its name, the hidden
one's (`talk-rest`) as it came.  A hash without that one, or the empty text, begins the conversation again.

* **A page** is a list of texts and elements: `{:h1 NIL "Hello"}` is `~h1{Hello}` in IDML, and the list after the name holds
  attributes, `{:name "who"}`.  `talk`'s own value is the last page; it may be a string too, a page's text as it is.
* **The program keeps nothing** for its readers.  What `talk` has still to do goes out in the page, in a hidden input, and comes
  back with the answer.  So a reader can go back a page and answer otherwise, and can answer after hylang, or the Hydra, was
  started again.
* **It's sealed with the key**, so a reader can't change it.  They can read it, though: what they mustn't see doesn't belong in
  `talk`'s variables.  Whoever has the key can make one, so the key stays in its file.
* **The code runs in a closed scope**: it has most of the language, but no files and nothing of the machine.  Functions of yours it
  may call go in a third argument, as `new-scope` has them: `{name ...}`, or `{{name function} ...}`.
* **`answer`** takes any function of a text, not only a conversation: `(answer "time" (fn {q} {date}))`.  An error is the
  answer `Error: ...`.  Several files can be answered at once, with timers and keys beside them, all in `(run-events)`.
* **Limits**: 4,032 characters of what's still to do (a hundred calls deep or so), 8,184 of a page, 5 seconds to make one.  At
  7.16 MHz an answer takes about half a second, at 3.58 a whole one.

---

## The Hydra's built-ins

What isn't a file is built in:

| Area | Functions |
| :--- | :-------- |
| **Tasks** | `(ps)` (a hash each: `:task`, `:name`, `:state`, `:parent`, `:cpu`, `:group`, `:args`), `(task-info t)`, `(pid)`, `(yield)`, `(sleep-until tick)`, `(hold body...)` (no task switch meanwhile) |
| **Notes** | `(note task :interrupt)` (or `:kill`, `:hangup`, `:alarm`, `:brk`, or 16-31), `(note-group g n)`, `(on-note f)`: each note (but a kill) given to `f`, which returns T to go on |
| **Namespaces** | `(bind new old [:before \| :after] [:create] [:compressed])`, `(mount "#f" old [spec])`, `(unmount old [new])`, `(ns)` (a list of hashes), `(newns)` |
| **Memory** | `(peek a)`, `(poke a b)`, `(peek-word a)`, `(poke-word a n)`; `(banks)`, `(bank-alloc n)`, `(bank-free bank n)`, `(bank-read bank ofs n)`, `(bank-write bank ofs bytes)`; shared segments: `(seg-create banks)`, `(seg-attach seg)`, `(seg-detach seg)`, `(seg-read seg bank ofs n)`, `(seg-write seg bank ofs bytes)`; `(free)` |
| **The system** | `(sysinfo)`, `(mods)`, `(errstr :noent)`, `(platform)` (`:hydra`), `(hydra?)` |

A page of the grid can have hylang in it too, with events and in a closed scope: [the grid](../10-grid.md#a-pages-code).

---

## The device libraries

Each device has a library in hylang over its files (`/lib/hylang/NAME.hl`), loaded by `use`; each is also a working
example of driving the device by hand:

| `(use ...)` | For |
| :---------- | :-- |
| `"cons"` | The windows: `(window)`, `(windows)`, `(new-window [cmd])`, `(new-group [cmd])`, `(show-window n)`, `(shown-window)`, `(window-size)`, `(window-label s)`, `(window-status s)`, `(window-ctl s)`, `(snarf)`, `(snarf! s)`, `(raw-on)`, `(raw-off)`, `(beep)` |
| `"gpio"` | `(gpio pin)`, `(gpio! pin level)`, `(gpio-in pin)`, `(gpio-out pin)`, `(gpio-port)`, `(gpio-port! byte)`, `(gpio-ddr! byte)`, `(gpio-ca1! :rise)`, `(gpio-ca2! 1)`, `(gpio-wait)`, `(gpio-state)` |
| `"i2c"` | `(i2c-devices)`, `(i2c-read addr n [reg])`, `(i2c-write addr bytes [reg])`, `(i2c-speed khz)`, `(i2c-reg-size n)` |
| `"spi"` | `(spi dev bytes)`, `(spi-read dev n)`, `(spi-mode dev 3)` |
| `"snd"` | `(snd-claim ch...)`, `(snd-patch ch n)`, `(snd-note ch 60)`, `(snd-off ch)`, `(snd-level ch v)`, `(snd-wave 8 :saw)`, `(tune {{60 1} {64 1} {67 2}})`, `(note-of "C4")`, `(snd-mml 0 "t180 o4 l8 c d e")`, `(snd-chord 0 "o4 c e g")`, `(play path)` ... ([sound](../04-drivers/sound.md#from-each-language)) |
| `"disk"` | `(disks)`, `(df)`, `(cards)`, `(disk-start d)`, `(disk-stop d)` |
| `"proc"` | `(task-args t)`, `(task-cwd t)`, `(task-env t)`, `(task-ns t)`, `(task-regs t)`, `(task-mem t addr n)`, `(task-ram t bank ofs n)`; this task's own speed, `(speed)`: `:fast` (7.16 MHz) or `:slow` (3.58), and `(speed :slow)`, set: what it was |
| `"hybase"` | [Databases](../04-drivers/hybase.md#in-a-program-the-libraries): `(db-open name)`, `(db-get q)`, `(db-rows q)`, `(db-each f q)`, `(db-put name #({{:column value}}))`, `(db-drop name)`, `(db-save f)`, `(db-do line)`, `(db-key k)`, `(db-path name)` |
| `"native"` | [Native functions](#native-functions): `(native {f x} {body})`, `(native-buffer {b} n [fill])`, `(native-load files [saved])`, `(native-mode way)`, `(fd-read fd b)`, `(fd-write fd b)`, `(fd-seek fd n)` |
| `"clock"` | `(set-date "2026-10-04 12:00:00")`, `(rtc)` |
| `"pc"` | `(pc?)`: whether the PC tool answers |
| `"screen"` | The terminal: `cls`, `at`, `color`, `bold`, `plain`, `clear-line`, `cursor-off`, `cursor-on` |
| `"video"` | The Vera X: `(bitmap 320 8)`, `(pen c)`, `(plot x y)`, `(line ...)`, `(box ...)`, `(bar ...)`, `(circle x y r)`, `(disc ...)`, `(text x y s)`, `(clear)`; the turtle; `(vpeek a)`, `(vpoke a v)`, `(palette! i rgb)`, `(sprite-at n x y)`, `(vsync)`, `(mouse)`, `(keys)`, `(held? code)` ([video](../04-drivers/video.md#drawing)) |

`(use "harn")` loads HarnMaster's rules for a character (`harn.hl`, the card's `hmchar`'s: a character a hash, the
dice, its skills), and `(use "harntest")` its tests, penalties and development.

```
hylang> (use "cons")
=> NIL
hylang> (window)
=> 0
```

---

## Native functions

A function of whole numbers can be compiled to the 65C02's own code, five to fifteen times as quick as the same one in ordinary hylang:

```
hylang> (use "native")
=> NIL
hylang> (native-buffer {board} 64)
=> NIL
hylang> (native {clear n} {buffer-fill board n})
=> NIL
hylang> (clear 7)
=> NIL
hylang> (board 3)
=> 7
```

A native function knows numbers from -32768 to 32767, T and NIL, and the bytes of native buffers; no lists, strings or fractions, and
it can't call itself.  Its numbers wrap, and an index isn't looked at, unless `(native-mode :check)` comes before it.
`(native-load "rules.hl")` compiles a file of them once and keeps the code in `rules.nat`, compiled again when the file
changes; the command `native` does it by hand.  The compiler is a program of its own in the paged ROM (banks 24-25).  It
has run in the emulator only, so far.

The manual's section 24.17 teaches it, the Technical Reference has every word, limit and message, and
[the design](../design/plans/NATIVE.md) says how it's made.  Examples: `sieve.hl`, `sort.hl`, `letters.hl` and `count.hl`, in
`/sd/0/sample/hylang`.

---

## Every system call

Each call a program makes is a function, `sys-` and its name in lower case: `(sys-getpid)`, `(sys-open "/rom/README" 0)`.
Its arguments are the registers the call takes, and its value what it gives (one, or a list; NIL for none); a failure is
the system's error.  [The call reference](../09-programming/calls-reference.md) gives each call's hylang form (its
arguments by kind: `s` a string, `n` a number, `buf(N)` a buffer the call fills).  `(sys :name args...)` makes any call
by name.

---

## Errors and Ctrl-C

An error is a value: it stops what it reaches, and the REPL shows it (`=> Error: ...`).  `(try x handler)` catches one,
`&err` its message and `&code` its code; a system failure's code is an atom (`:noent`, `:exist` ...: the names of the
error codes, lower case, without `E_`).

```
hylang> (try (/ 1 0) {+ "caught: " &err})
=> "caught: Division by zero."
hylang> (error-code (read-file "/nosuch"))
=> :noent
```

Ctrl-C is the error `interrupted` (`:intr`) at the next call or loop step, which `try` can catch; `(on-note f)` gives it
to a function instead.

---

## hylang as a shell

`hylang -l` is a login shell over rc, by the same rule as HyForth's: **a line that starts with `(`, `{` or `[` (or a
character right against `(` or `{`: `?(`, `=(`, `#(`) is hylang's; any other is an rc command line**, run whole by an rc
of its own (`rc -c`).  So `ls -l | wc` works as in rc, and `(map print (ls "/bin"))` as lisp.

* `cd`, `bind`, `mount`, `unmount` and `newns`, as a line's one command, are done by hylang itself (with rc's quoting), so
  they change the shell's own directory and namespace; `exit` ends it.  A `cd` in a longer line (`mkdir /ram/new; cd
  /ram/new`) is hylang's too, once the line's done; the other four, there, change only that line's rc.
* A line ending in `&` isn't waited for: its task is `$apid`.
* The prompt is the directory and `> ` (`/rom/lib> `; on a card, its number and the path there, `0:/games> `); a function of yours bound to `shell-prompt` replaces it.
* `hylang -l` runs `/lib/hylang/login.hl` first (its namespace made), then `/lib/hylang/profile.hl` (a card's in the ROM's
  place).

Name `/bin/hylang -l` in a card's `/lib/shell` to have it in every window.

---

## Where hylang differs from danlang

| Area | hylang | danlang |
| :--- | :----- | :------ |
| Integers | Up to 255 bytes (about 614 digits): past that, the error `Too big` | No limit |
| Call depth | 2,500 frames nested | 10,000 |
| Reading | 255 brackets open at once; a name or number of 255 bytes; an expression at the REPL of 4,096 bytes | |
| Strings made | 8,184 bytes at most for one string made by `+`, `format`, `repr` ... | |
| Buffers | 8,184 bytes at most | |
| `load` and `use` | A bare name is the current directory's file or, if it has none, `/lib/hylang`'s; `.hl` can be left off | Its own folder |
| Streams | Over the system's fds | The PC's |
| `random` | A 16-bit xorshift, seeded by the tick count | |
| `clock` | To the tick (5 ms) | To the millisecond |
| A file read | Run an item at a time as it's read | Read whole first |
| Errors | In a file, its name; and the line, if it can't be read (a bracket left open) | The file, the line and the calls |
| Files | `.hl` | `.dl` |

---

## How it's built

* **Values** are 16-bit words: a fixnum (15 bits), or a reference to a cell in a **heap of 128K** in the task's RAM banks.
  Strings, big numbers and names are blobs in banks of their own.  A **mark-and-sweep collector** frees what isn't
  reachable, sharing its cost across the cells made.
* **The evaluator** is a machine with its own stack of frames (6K in RAM, spilled to banks), never the 65C02's stack, so
  calls in tail position push nothing and Ctrl-C can stop anything.
* **The bytecode machine**: a function `fun` defines is compiled as it's defined (any other at its second call) to the
  code of a small machine, kept in an arena of up to eight RAM banks.  **Native code** then makes the hot paths 65C02
  instructions.  Together they make hylang 2.2 times HyForth's time over twenty benchmarks ([how fast](README.md#how-fast)).
* **The snapshot**: the library of functions written in hylang (`globals.hl`) is loaded at the build and kept in the ROM
  as a snapshot of the heap (the module `hysnap`), so hylang starts in 0.08 s instead of 2.3 (at 3.58 MHz).
* **Eight banks** of the paged ROM: the evaluator, the reader and printer, the built-ins, the collector, the compiler, the
  bytecode machine; `freeze` and `thaw` are in a module of their own, `hywire`; the number system is the shared `numbers`
  and `math` libraries', and a seal's hash (SHA-256) the library `sha`'s.
* The design in full is `docs/design/hylang.md`.
