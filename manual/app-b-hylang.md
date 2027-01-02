# Appendix B. hylang Reference

This appendix lists all of hylang: its syntax, its special forms, its built-in functions, and its library. You can
leave out an argument in square brackets, and `...` means as many as you like.

## B.1 Syntax

| Written | Is |
|---|---|
| `(f a b ...)` | An **S-expression**: a call of *f* with the values of *a*, *b* ... |
| `{a b ...}` | A **Q-expression**: a list, not worked out (code to run later, or names) |
| `[a b ...]` | `(list a b ...)`: a list of the values |
| `42`, `-3`, `2/3`, `1.25`, `2i`, `1+2i`, `1_000`, `#xFF` ... | Numbers, in any of Chapter 20's forms; read in the current base |
| `"text"` | A string; escapes `\n` `\t` `\r` `\0` `\a` `\b` `\f` `\v` `\e` `\\` `\"` and `\x`*HH* |
| `"""text"""` | A here string: the text as it is (as many quotes close it as opened it) |
| `\a`, `\space`, `\newline`, `\tab` | A character, written as itself or by its name |
| `:name` | An atom |
| `name` | A symbol (in small letters); `T` and `NIL` are true and false |
| `$name` | `(env "name")`: an environment variable |
| `; text` | A comment, to the end of the line |
| `:(`...`)` `=(`...`)` `?(`...`)` `@(`...`)` `#(`...`)` `.(`...`)` `~(`...`)` | `(def ...)`, `(set ...)`, `(if ...)`, `(fn ...)`, `(hash-create ...)`, `(unpack ...)`, `(format ...)` |
| `&_` | In a function: its arguments beyond its formals, as a list |
| `&1`, `&2` ... | In a function: the same arguments, one at a time (all of them, if it has no formals) |
| `&0` | In a method: the hash |

For example:

```session
hylang> (+ 1 2)
=> 3
hylang> {+ 1 2}
=> {+ 1 2}
hylang> [1 (+ 1 1) "three"]
=> {1 2 "three"}
hylang> (len "Hydra")
=> 5
hylang> \a
=> \a
hylang> :(lives 3)
=> NIL
hylang> ?((> lives 0) "playing" "game over")
=> "playing"
hylang> ((fn {} {+ &1 &2}) 3 4)
=> 7
```

A prefix can go before `{` instead of `(`. It then makes a Q-expression of the call: `?{a b c}` is `{if a b c}`.

## B.2 Special forms

These get their arguments as they're written, and decide themselves what to work out.

| Form | What it does |
|---|---|
| `(def {names} values ...)` | Give names values, globally, and give `NIL` |
| `(set {names} values ...)` | The same, in this scope |
| `(set! {names} values ...)` | The same, where each name was made |
| `(let {{name value} ...} body ...)` | The body in a scope of its own, with the names given values |
| `(fn {formals} {body})` | A function |
| `(fun {name formals ...} {body})` | Define a named function |
| `(fexpr {formals} {body})` | A function that gets its arguments as they're written |
| `(if test then [else])` | *then* if *test* isn't `NIL`; otherwise *else* |
| `(do x ...)` | Work out each in turn, and give the last one's value |
| `(and x ...)`, `(or x ...)` | `and`: the first `NIL`, or else the last value. `or`: the first value that isn't `NIL` |
| `(while test body ...)` | Repeat the body while *test* isn't `NIL` |
| `(each {x list} body ...)`, `(each f list)` | Run the body with *x* set to each item (or character) in turn; or call *f* with each |
| `(dotimes {i n} body ...)`, `(dotimes n f)` | Run the body *n* times, with *i* from 0 to *n* - 1 |
| `(<=> n {test value} ...)` | The value of the first case whose test (`=` `<>` `<` `>` `<=` `>=`) is true of *n*'s sign |
| `(try x [handler])` | *x*'s value. If that's an error: the handler's value (it can use `&err` and `&code`), or `NIL` if there's no handler |
| `(eval x)` | Run a Q-expression as code |
| `(output-of x ...)` | What the expressions print, as a string |
| `(defined? x)`, `(expr? x)` | Is *x* a name in use here? Is it an expression? |
| `(hold body ...)` | Run the body without giving any other task a turn |
| `(load path ...)` | Run each file's expressions |
| `(newns)` | Build the namespace again |
| `(exit [n])` | Leave hylang, with status *n* |

For example:

```session
hylang> (def {x y} 3 4)
=> NIL
hylang> (let {{a 10} {b 20}} (* a b))
=> 200
hylang> (fun {hyp2 a b} {+ (* a a) (* b b)})
=> NIL
hylang> (hyp2 x y)
=> 25
hylang> (if (> x y) "x is bigger" "y is bigger")
=> "y is bigger"
hylang> (and (> x 0) (> y 0))
=> T
hylang> (do (print "one") (print "two") 3)
one
two
=> 3
hylang> (try (/ 1 0) (+ "caught: " &err))
=> "caught: Division by zero."
hylang> (eval {+ 1 2})
=> 3
hylang> (output-of (print "hello"))
=> "hello\n"
hylang> (defined? {x})
=> T
```

## B.3 Lists

| Function | Gives |
|---|---|
| `(list x ...)` | A list of the values |
| `(len l)` | Its length (a string's too) |
| `(head l)`, `(tail l)` | A list of the first item; all but the first |
| `(init l)`, `(end l)` | All but the last; a list of the last |
| `(fst l)` `(snd l)` `(thd l)` `(last l)`, `(nth n l)` | An item, counting from 0 |
| `(item-at l i)` | Item *i*, as it's written |
| `(subset l i [n])` | *n* items from *i* |
| `(cons x l)` | *x* in front of *l* |
| `(join l ...)` | The lists joined |
| `(take n l)`, `(drop n l)` | The first *n*; all but them |
| `(reverse l)` | Backwards (a string's too) |
| `(range to)`, `(range from to [step])` | Numbers, up to (not including) *to* |
| `(sort l [less])` | In order (by `cmp`, or by *less*) |
| `(elem? x l)`, `(in? x l)` | Is *x* in *l*? |
| `(map f l)` | *f* of each item |
| `(filter f l)` | The items *f* is true of |
| `(foldl f init l)`, `(foldr f init l)` | Combine the items, from the left, from the right |
| `(any? f l)`, `(all? f l)` | Is *f* true of any item? Of every one? |
| `(find f l)`, `(count f l)` | The first item *f* is true of; how many |
| `(sum l)`, `(product l)` | All the items added; multiplied |
| `(min x ...)`, `(max x ...)` | The smallest; the largest |

For example:

```session
hylang> (def {l} {5 3 8 1})
=> NIL
hylang> (len l)
=> 4
hylang> (fst l)
=> 5
hylang> (nth 2 l)
=> 8
hylang> (tail l)
=> {3 8 1}
hylang> (cons 9 l)
=> {9 5 3 8 1}
hylang> (join l {7 7})
=> {5 3 8 1 7 7}
hylang> (take 2 l)
=> {5 3}
hylang> (reverse l)
=> {1 8 3 5}
hylang> (sort l)
=> {1 3 5 8}
hylang> (range 2 11 3)
=> {2 5 8}
hylang> (map (fn {n} {* n n}) l)
=> {25 9 64 1}
hylang> (filter (fn {n} {> n 2}) l)
=> {5 3 8}
hylang> (foldl + 0 l)
=> 17
hylang> (any? (fn {n} {> n 7}) l)
=> T
hylang> (count (fn {n} {> n 2}) l)
=> 3
hylang> (sum l)
=> 17
hylang> (max 5 3 8 1)
=> 8
hylang> (elem? 8 l)
=> T
```

## B.4 Numbers

| Function | Gives |
|---|---|
| `(+ x ...)`, `(- x ...)`, `(* x ...)`, `(/ x ...)` | Sum, difference, product, quotient (exact) |
| `(quot a b)`, `(rem a b)` | Whole-number division of integers, rounding toward zero; its remainder (the sign of *a*), as BASIC's `\` and `MOD` and Forth's `/` and `mod` |
| `(div a b)`, `(mod a b)` | Division rounding down (toward minus infinity); its remainder (the sign of *b*). On any real numbers, `div` gives the whole number below *a*/*b* |
| `(1+ x)`, `(1- x)`, `(abs x)` | Plus one; minus one; its size (a complex number's distance from 0) |
| `(truncate x)` | The whole part (toward zero) |
| `(to-fixed x [places])`, `(to-rational x)` | As a fixed decimal; as a fraction |
| `(rational.n x)`, `(rational.d x)` | Its top; its bottom |
| `(complex re im)` | A complex number |
| `(val s)` | The number a string holds |
| `(fib n)` | The *n*th Fibonacci number |
| `(random n)`, `(random-seed s)` | A random whole number from 0 to *n* - 1. After `random-seed`, the same *s* (0 to 32767) gives the same numbers again; 0 starts them from the clock |
| `(base)`, `(base b)` | The base; set it (giving the one before) |
| `(digits)`, `(digits n)` | The math functions' precision; set it |
| `(sqrt x)` `(exp x)` `(log x)` `(sin x)` `(cos x)` `(tan x)` `(atan x)` `(pi)` `(pow x y)` | The math functions |
| `(number-bytes n)`, `(bytes-number b)` | A number as bytes, and back |
| `(== x y)`, `(eq x y)`, `(neq x y)` | Equal; not equal |
| `(< x y)` `(> x y)` `(<= x y)` `(>= x y)`, `(cmp x y)` | Comparisons; -1, 0 or 1 |
| `(neg? x)` `(pos? x)` `(zero? x)` `(one? x)` `(not x)` | Tests |
| `(bit-and n ...)` `(bit-or n ...)` `(bit-xor n ...)` `(bit-not n)` | Bits |
| `(shl n k)`, `(shr n k)`, `(bit? n k)` | Shifts; a bit |
| `(hex n [width])`, `(bin n [width])` | Its digits, in hex or binary |
| `(lo n)`, `(hi n)`, `(word lo hi)` | Its low byte; its high byte; a word made of two bytes |
| `(bytes s)`, `(from-bytes l)` | A string's bytes; a string from bytes |

For example:

```session
hylang> (/ 22 7)
=> 22/7
hylang> (to-fixed (/ 22 7) 4)
=> 3.1428
hylang> (truncate 22/7)
=> 3
hylang> (list (quot -7 2) (rem -7 2) (div -7 2) (mod -7 2))
=> {-3 -1 -4 1}
hylang> (quot (pow 10 20) 7)
=> 14285714285714285714
hylang> (quot 7.5 2)
=> Error: Cannot perform 'quot' on non-integers
hylang> (* 1.5 4)
=> 6
hylang> (pow 2 100)
=> 1267650600228229401496703205376
hylang> (sqrt -4)
=> 2i
hylang> (fib 40)
=> 102334155
hylang> (cmp 3 7)
=> -1
hylang> (bit-and 12 10)
=> 8
hylang> (shl 1 10)
=> 1024
hylang> (hex 255)
=> "FF"
hylang> (bin 10 8)
=> "00001010"
hylang> (word 52 18)
=> 4660
hylang> (val "2/3")
=> 2/3
```

## B.5 Strings and characters

| Function | Gives |
|---|---|
| `(+ s x ...)` | The values joined, as `print` shows them |
| `(substring s i [n])`, `(char-at s i)` | Part of a string; a character |
| `(index-of s sub)`, `(last-index-of s sub)` | Where *sub* is first; where it is last (-1 if it isn't there) |
| `(str-split s [sep])`, `(str-join l [sep])`, `(str-chars s)` | Split; join; its characters |
| `(str-upper s)`, `(str-lower s)`, `(str-trim s)` | Capitals; small letters; trimmed |
| `(str-replace s old new)`, `(str-repeat s n)` | Replaced; repeated |
| `(str-pad-left s n [c])`, `(str-pad-right s n [c])` | Padded to *n* characters |
| `(format text x ...)` | The text, with each `{}` replaced by the next value |
| `(char-code c)`, `(code-char n)` | A character's code; the character for a code |
| `(alpha? c)` `(digit? c)` `(space? c)` `(upper? c)` `(lower? c)` | Is it a letter? A digit? A space? A capital? A small letter? |
| `(to-str x [base])`, `(repr x)` | As `print` shows it; as the prompt shows it |
| `(to-sym x)`, `(to-atom x)` | A symbol; an atom |
| `(read text)` | The expressions in the text, not worked out |
| `(gensym [prefix])` | A new symbol, unlike any other |

For example:

```session
hylang> (+ "Hydra" "-" 16)
=> "Hydra-16"
hylang> (substring "Hydra-16" 0 5)
=> "Hydra"
hylang> (index-of "Hydra-16" "-")
=> 5
hylang> (str-split "one two three" " ")
=> {"one" "two" "three"}
hylang> (str-join {"a" "b" "c"} "-")
=> "a-b-c"
hylang> (str-upper "Hydra")
=> "HYDRA"
hylang> (str-replace "a-b-c" "-" "+")
=> "a+b+c"
hylang> (str-repeat "ab" 3)
=> "ababab"
hylang> (str-pad-left "7" 3 "0")
=> "007"
hylang> (format "{} is {} years old" "Sam" 12)
=> "Sam is 12 years old"
hylang> (char-code \A)
=> 65
hylang> (code-char 66)
=> \B
hylang> (to-str 255 "x")
=> "FF"
hylang> (read "(+ 1 2)")
=> {(+ 1 2)}
```

## B.6 Types

`(type-of x)` gives `:number`, `:string`, `:char`, `:atom`, `:symbol`, `:function`, `:error`, `:t`, `:list`, `:sexpr`,
`:hash`, `:buffer` or `:stream`. And each kind has a test: `t?`, `nil?`, `num?`, `int?`, `fixed?`, `rational?`, `complex?`, `atom?`,
`symbol?`, `string?`, `char?`, `function?`, `error?`, `qexpr?`, `sexpr?`.

For example:

```session
hylang> (type-of 42)
=> :number
hylang> (type-of "42")
=> :string
hylang> (type-of {4 2})
=> :list
hylang> (num? 42)
=> T
hylang> (rational? 2/3)
=> T
hylang> (string? 42)
=> NIL
hylang> (nil? {})
=> T
```

## B.7 Hashes

| Function | What it does |
|---|---|
| `(hash-create [entries])`, `(to# entries)` | A hash, from a list of `{key value}` entries |
| `(from# h)` | A hash as a list of entries |
| `(h key)`, `(hash-get h key)` | A key's value (`NIL` if none) |
| `(hash-put h {key value} ...)` | Add or change entries |
| `(hash-key? h key)`, `(hash-keys h)`, `(hash-values h)` | Is the key there? The keys; the values |
| `(hash-remove h key)` | Take an entry out |
| `(hash-call h key x ...)`, `(h key x ...)` | Call a method, with `&0` the hash |
| `(hash-clone h [override ...])` | A copy |
| `(hash-add-tag h tag ...)`, `(hash-tag? h tag)` | Tags, on the hash or an entry |
| `(hash-lock h [key ...])`, `(hash-make-const ...)`, `(hash-make-private ...)`, `(hash-make-not-nil ...)` | Protect the hash, or entries |
| `(hash-locked? h [key])`, `(hash-private? ...)`, `(hash-const? ...)` | Are they protected? |

For example:

```session
hylang> (def {pet} #({{:name "Rex"} {:legs 4}}))
=> NIL
hylang> (pet :name)
=> "Rex"
hylang> (hash-put pet {:legs 3} {:colour "brown"})
=> {4 NIL}
hylang> (hash-keys pet)
=> {:name :legs :colour}
hylang> (hash-key? pet :wings)
=> NIL
hylang> (hash-remove pet :colour)
=> "brown"
hylang> (from# pet)
=> {{:name "Rex"} {:legs 3}}
hylang> (def {twin} (hash-clone pet))
=> NIL
hylang> (hash-put twin {:name "Max"})
=> "Rex"
hylang> (twin :name)
=> "Max"
hylang> (pet :name)
=> "Rex"
```

## B.8 Errors, output and input

| Function | What it does |
|---|---|
| `(error message [code])` | An error |
| `(error-message e)`, `(error-code e)` | Its message; its code |
| `(print x ...)` | Print the values, spaces between, and a new line |
| `(write x ...)` | Print them, without the new line |
| `(save x [path mode ...])` | Print *x* as it reads back, or write it to a file |
| `(read-line [s])`, `(read-byte [s])`, `(read-all [s])` | Read a line, a byte, the rest (from the keyboard, or a stream) |
| `(key)`, `(key?)` | The next key, as it's pressed; is one waiting? |

For example:

```session
hylang> (def {e} (error "out of cheese" :cheese))
=> NIL
hylang> (error-message e)
=> "out of cheese"
hylang> (error-code e)
=> :cheese
hylang> (print "one" 2 {3})
one 2 {3}
=> NIL
hylang> (write "no new line")
no new line=> NIL
hylang> (save "a string")
"a string"
=> NIL
```

## B.9 Files and streams

| Function | What it does |
|---|---|
| `(open path [mode [:compressed]])` | A stream on a file: `:read`, `:write`, `:append` or `:update` |
| `(close s)` | Close it |
| `(print-to s x ...)`, `(write-to s x ...)` | Write to it |
| `(read-bytes s n)`, `(write-bytes s bytes [i [n]])` | Read bytes; write bytes |
| `(seek s n)`, `(tell s)` | Move to a place in the stream; where it is now |
| `(ready streams [secs])` | Those of the streams that have something to read. If none has, wait up to *secs* seconds for the first that does |
| `(read-file p)`, `(read-lines p)` | A whole file; its lines |
| `(write-file p x ...)`, `(append-file p x ...)` | Write a file; add to it |
| `(ls [p])`, `(dir [p])`, `(stat p)`, `(glob pattern)` | A directory's names; their details; one file's details; the paths that match a pattern |
| `(exists? p)`, `(dir? p)`, `(file? p)` | Tests |
| `(mkdir p)`, `(remove p)`, `(rename p q)`, `(copy-file p q)` | Make a directory; remove, rename, copy a file |
| `(cd [p])`, `(cwd)` | The current directory |

For example:

```session
hylang> (write-file "/ram/pets.txt" "Rex\nMax")
=> NIL
hylang> (append-file "/ram/pets.txt" "\nTiddles")
=> NIL
hylang> (read-lines "/ram/pets.txt")
=> {"Rex" "Max" "Tiddles"}
hylang> (exists? "/ram/pets.txt")
=> T
hylang> ((stat "/ram/pets.txt") :length)
=> 15
hylang> (def {s} (open "/ram/pets.txt"))
=> NIL
hylang> (read-line s)
=> "Rex"
hylang> (tell s)
=> 4
hylang> (close s)
=> NIL
hylang> (rename "/ram/pets.txt" "/ram/cats.txt")
=> NIL
hylang> (ls "/ram")
=> {"bin" "cats.txt" "lib"}
hylang> (remove "/ram/cats.txt")
=> NIL
```

## B.10 Buffers

A **buffer** is a block of bytes. Call it with an index to get that byte: `(b 3)`.

| Function | What it does |
|---|---|
| `(buffer n [fill])`, `(buffer s)`, `(buffer l)` | A buffer of *n* bytes; of a string's bytes; of a list's |
| `(buffer? x)` | Is it one? |
| `(buffer-get b i)`, `(buffer-put b i byte)` | A byte; set one |
| `(buffer-fill b byte [i [n]])`, `(buffer-copy to at from [i [n]])` | Fill; copy |
| `(read-buffer s b [at [n]])` | Read a stream into it |
| `(buffer-cmp b at x [i [n]])` | Compare with another buffer or string |

For example:

```session
hylang> (def {b} (buffer 4 0))
=> NIL
hylang> (buffer-put b 0 65)
=> 0
hylang> (buffer-put b 1 66)
=> 0
hylang> (b 0)
=> 65
hylang> (buffer-get b 1)
=> 66
hylang> (buffer? b)
=> T
```

## B.11 Programs, time and the system

| Function | What it does |
|---|---|
| `(run prog x ...)`, `(spawn prog x ...)`, `(wait task)`, `(kill task)` | Programs |
| `(sh line [input])`, `(sh-out line [input])` | Run a command line, giving its status; giving its output |
| `(sh-open line)` | Start a command line, and give its output as a stream, to read while it runs |
| `(pid)` | This task's number |
| `(env [name])`, `(setenv name value)`, `(unsetenv name)` | The environment |
| `(time)`, `(date [t])`, `(date-parts [t])`, `(seconds-of y m d [h mi s])` | The clock |
| `(ticks)`, `(tick-rate)`, `(clock)` | The ticks (0-32,767); how many a second (200); the seconds since hylang started |
| `(sleep s)`, `(sleep-until tick)`, `(yield)` | Wait |
| `(platform)`, `(hydra?)` | `:hydra`; `T` |
| `(sysinfo)`, `(mods)`, `(ps)`, `(task-info task)`, `(errstr code)`, `(free)` | The system |
| `(peek a)` `(poke a b)` `(peek-word a)` `(poke-word a n)` | Memory |
| `(banks)` `(bank-alloc n)` `(bank-free b n)` `(bank-read b off n)` `(bank-write b off bytes)` | RAM banks |
| `(seg-create n)` `(seg-attach s)` `(seg-detach s)` `(seg-read s b off n)` `(seg-write s b off bytes)` | Shared segments |
| `(bind new old ...)`, `(mount dev old ...)`, `(unmount old [new])`, `(ns)` | Change the namespace (with `:before`, `:after`, `:create`, `:compressed`) |
| `(note task n)`, `(note-group g n)`, `(on-note f)` | Notes |
| `(sys name x ...)`, `(sys-`*name* `x ...)` | A system call (Appendix K) |

For example:

```session
hylang> (run "echo" "hello" "from" "hylang")
hello from hylang
=> 0
hylang> (sh-out "echo hi")
=> "hi\n"
hylang> (sh "ls /nowhere")
ls: /nowhere: not found
=> 1
hylang> (setenv "colour" "blue")
=> NIL
hylang> (env "colour")
=> "blue"
hylang> (date)
=> "2026-10-12 09:41:25"
hylang> (tick-rate)
=> 200
hylang> (platform)
=> :hydra
hylang> (hex (peek-word 65532) 4)
=> "F000"
hylang> (sys-getpid)
=> 3
```

## B.12 Stopped runs, closed scopes, and values as text

| Function | What it does |
|---|---|
| `(prompt code ...)` | Run the code. If it comes to a `pause`, the value is the value of `pause`'s function (section 24.12) |
| `(pause f)` | Stop, and call `f` with a function: the rest of the run, as far as the `prompt` |
| `(new-scope names [options])` | A closed scope: a function that runs code with those names and no others (section 24.13). Options: `:library`, `:ms`, `:kb`, `:mb` |
| `(freeze x)` | *x* as text (section 24.14) |
| `(thaw text [scope])` | The value again. Code in it needs a closed scope to live in |
| `(seal text key)`, `(unseal sealed key)` | The text with a seal; the text, if the seal is right (section 24.15) |
| `(new-key)` | A key, 64 characters by chance |

For example:

```session
hylang> (prompt (* 2 (pause (fn {rest} {def {double} rest}))))
=> NIL
hylang> (double 21)
=> 42
hylang> ((new-scope {+ *}) {(* 6 (+ 3 4))})
=> 42
hylang> (thaw (freeze {1 "two" :three}))
=> {1 "two" :three}
hylang> (unseal (seal "hello" "sixteen letters!") "sixteen letters!")
=> "hello"
```

## B.13 The library

hylang's library (`globals`, loaded as it starts) adds:

| Function | What it does |
|---|---|
| `math.pi` `math.e` `math.phi` `math.gamma` | Constants, to many places |
| `(square n)`, `(cube n)`, `(recip n)` (`inverse`) | *n*², *n*³, 1/*n* |
| `(floor a)` `(ceil a)` `(round a)` `(trunc a)` | Whole numbers |
| `(divmod a b)` | Division, rounding down, as a list of `div` and `mod` (B.4) |
| `(fdiv a b [places])` | *a* / *b* as a decimal, cut off after *places* places (10 if you don't say) |
| `(odd? n)` `(even? n)` `(positive? a)` `(negative? a)` | Tests |
| `(xor a b)`, `(<> a b)` (`!=`) | Logic; not equal |
| `(=0 n)` `(=1 n)` `(>0 n)` `(<0 n)` `(>=0 n)` `(<=0 n)` `(!=0 n)` `(!=1 n)` | Comparisons with 0 and 1 |
| `first` ... `tenth` | Items 1 to 10 of a list |
| `(split n l)`, `(zip a b)`, `(flatten l)`, `(distinct l)`, `(avg l)` | Lists |
| `(minimum l)`, `(maximum l)`, `(sort-desc l)`, `(best-of n l)`, `(worst-of n l)` | Order |
| `(remove-fst x l)`, `(remove-all x l)`, `(remove-min l)`, `(remove-max l)` | *l* without the first *x*, or any *x*; without its least item, or its greatest |
| `(between? lo hi x)` (`><?`), `(not-between? ...)` and others | Is *x* between *lo* and *hi*? |
| `(starts-with? s sub)`, `(ends-with? s sub)`, `(contains? s sub)` | Strings |
| `(repeat n d)` (`times`) | A list of *d*'s value *n* times |
| `(cond {test value} ...)`, `(case x {value result} ...)` | Choices |
| `(flip f a b)`, `(comp f g x)`, `(unpack f l)` (`apply`, `curry`), `(pack f ...)` (`uncurry`) | Functions on functions |
| `(?? a ...)` | The first argument that isn't `NIL` |
| `(use "name")` | Load a library once |
| `(buffer-cmp ...)` | (B.10) |

For example:

```session
hylang> (square 12)
=> 144
hylang> (round 7/2)
=> 4
hylang> (divmod 17 5)
=> {3 2}
hylang> (even? 10)
=> T
hylang> (third {10 20 30})
=> 30
hylang> (zip {1 2 3} {"a" "b" "c"})
=> {{1 "a"} {2 "b"} {3 "c"}}
hylang> (distinct {1 2 2 3 1})
=> {1 2 3}
hylang> (avg {1 2 3 4})
=> 5/2
hylang> (contains? "Hydra-16" "dra")
=> T
hylang> (cond {(> 1 2) "no"} {T "yes"})
=> "yes"
hylang> (case 2 {1 "one"} {2 "two"})
=> "two"
hylang> (?? NIL NIL 7)
=> 7
```

The other libraries are loaded with `(use "name")` (Chapter 24). The device libraries are `gpio`, `i2c`, `spi`,
`clock`, `disk`, `cons`, `proc`, `pc`, `screen`, `snd` and `video`, and `dev` has what they share. Their functions
are in sections 24.5 to 24.7. `native` makes functions of machine code: `native`, `native-buffer`, `native-load` and `native-mode` are in section 24.17. `dice` has dice for games: `(d6)`, `(d20)`, `(dice n sides)` and more. The functions of
`events` and `talk` are in section B.14.

## B.14 Events and conversations (`events`, `talk`)

After `(use "events")` (sections 24.9 and 24.11):

| Function | What it does |
|---|---|
| `(on source event f)` | Call `f`, as `(f source data)`, when that source's event comes. Source `T` means any |
| `(off source event [f])` | Stop calling it |
| `(signal source event [data [default]])` | Say that the event has happened. `default` is called if nobody handles it |
| `(after secs f)`, `(every secs f)` | Call `(f)` once; again and again. Both give the timer |
| `(cancel timer)` | Stop the timer |
| `(run-events [secs])` | Wait, and call the handlers |
| `(stop-events)`, `(clear-events)` | End `run-events`; forget everything |
| `(start {code})` | Run code that can wait in the middle |
| `(await source event)`, `(await-any {{source event} ...} [secs])`, `(nap secs)` | Wait there: for an event; for the first of several; for a time |

| Source | Event | Data |
|---|---|---|
| `:keys` | `:press` | The key |
| A stream | `:ready` | `NIL`: there's something to read, or the end has come |
| `:notes` | `:interrupt`, `:hangup`, `:alarm`, `:brk`, 16 to 31 | `NIL` |
| Any | `:error`: a handler's error | A hash: `:event`, `:message`, `:code` |

After `(use "talk")` (sections 24.10 and 28.10), these as well:

| Function | What it does |
|---|---|
| `(answer name f)` | Make the file `/dev/ask/`*name*, whose questions `f` answers |
| `(grid-talk code key [names])` | A conversation of many pages, as a function for `answer` |
| `(ask page)` | In a conversation, send a page, and wait. The value is a hash of what was filled in |

For example:

```session
hylang> (use "events")
=> NIL
hylang> (on :bell :ring (fn {source data} {print "Ding," data}))
=> NIL
hylang> (signal :bell :ring "dong!")
=> NIL
hylang> (run-events)
Ding, dong!
=> NIL
```
