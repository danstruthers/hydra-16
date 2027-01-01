# Chapter 21. Learning HyForth

**Forth** is a programming language that Charles Moore invented around 1970, to control radio telescopes. It's
small, fast and simple enough to fit in a tiny computer, which made it popular on the home computers of the 1980s.
**HyForth** is the Hydra's Forth. It follows the 2012 standard for the language, and adds words for the Hydra's own
features. This chapter teaches you Forth from the beginning. You've met HyForth already, because it's the shell you
type at.

> **IN THIS CHAPTER:** You'll learn Forth from the beginning: the stack, making new words, decisions, loops,
> variables, strings and memory. **You need:** Chapter 8. You don't need to have programmed before.

## 21.1 Talking to HyForth

At the `0:/>` prompt, any line that starts with a Forth word, or a number, is Forth (section 10.1). Everything else is a
command for rc. If you'd rather every line was Forth, type `forth` to start a plain HyForth. It says `ok` after
each line it has done. Type `bye` to leave it.

Forth reads a line as **words**, separated by spaces, and does each one in turn, from left to right. A word is any
group of characters without a space, so `+`, `dup`, `."` and `2/` are all words. Capital and small letters are the
same, so `DUP` and `dup` are the same word. A word that's a number puts that number on the **stack**.

## 21.2 The stack

The **stack** is the heart of Forth. It's a pile of numbers. Each number you type goes on the top. Most words take
their numbers off the top, and put their answers back there. `.s` shows the whole stack, without changing it. The
number in angle brackets is how many numbers are on it, and the top is on the right. `.` ("dot") takes the top
number off, and prints it:

```session
0:/> 1 2 3 .s
<3> 1 2 3
0:/> . . .
3 2 1
0:/> .s
<0>
```

The numbers come off in the opposite order to the one they went on. The last one on is the first one off. Think of a
pile of plates: you put plates on the top, and take them off the top.

## 21.3 Arithmetic

The numbers are on the stack, so a word like `+` doesn't need anything after it. It takes two numbers off the
stack, adds them, and puts the answer back. So in Forth, you write the numbers first, and then what to do with them:

```session
0:/> 2 3 + .
5
0:/> 10 3 - .
7
0:/> 6 7 * .
42
0:/> 20 4 / .
5
0:/> 7 2 mod .
1
```

`/` divides, and throws away any remainder. `mod` gives the remainder. `/mod` gives both, with the remainder under
the answer:

```session
0:/> 7 2 /mod . .
3 1
```

This way of writing sums is called **postfix**, or **reverse Polish**, notation. It never needs parentheses, because
the order of the words says what's done first:

```session
0:/> 2 3 + 4 * .
20
0:/> 2 3 4 * + .
14
```

The first line adds 2 and 3, then multiplies by 4. The second multiplies 3 by 4, then adds 2. When a line of Forth
puzzles you, do what Forth does. Go along it a word at a time, and keep track of the stack. Here's the first line,
worked that way:

| The word | What it does | The stack afterwards |
|---|---|---|
| `2` | Goes on the stack | 2 |
| `3` | Goes on the stack | 2 3 |
| `+` | Takes 2 and 3, puts back 5 | 5 |
| `4` | Goes on the stack | 5 4 |
| `*` | Takes 5 and 4, puts back 20 | 20 |
| `.` | Takes 20, and prints it | (empty) |

To turn a sum from school into Forth, work from the inside out, and do the parts in parentheses first. For
(3 + 4) × (5 − 2), make the 7, then make the 3, then multiply them:

```session
0:/> 3 4 + 5 2 - * .
21
```

> **TRY THIS:** Work these out in your head, then ask HyForth: `10 2 3 + * .` and `10 2 * 3 + .` Now write (8 − 2) ×
> (1 + 1) in Forth. It should print 12. If a line goes wrong half way, `.s` shows what's left on the stack, and a
> few `drop`s clear it.

> **NOTE:** Each number on Forth's stack is a **cell** of 16 bits, so it holds -32,768 to 32,767 (or 0 to 65,535). A
> sum that goes past those limits wraps round, so `32767 1 + .` prints `-32768`. For big numbers, fractions and
> decimals, use HyForth's numbers library instead (section 22.8).

## 21.4 Moving things on the stack

These words rearrange the stack. Each comes with a **stack diagram**, in parentheses. It shows what the word takes
from the stack, then `--`, then what it leaves, with the top on the right.

| Word | Stack | What it does |
|---|---|---|
| `dup` | ( *a* -- *a a* ) | Copy the top |
| `drop` | ( *a* -- ) | Throw away the top |
| `swap` | ( *a b* -- *b a* ) | Swap the top two |
| `over` | ( *a b* -- *a b a* ) | Copy the second to the top |
| `rot` | ( *a b c* -- *b c a* ) | Bring the third to the top |
| `nip` | ( *a b* -- *b* ) | Throw away the second |
| `tuck` | ( *a b* -- *b a b* ) | Copy the top under the second |
| `2dup` | ( *a b* -- *a b a b* ) | Copy the top two |
| `2drop` | ( *a b* -- ) | Throw away the top two |

```session
0:/> 1 2 swap .s
<2> 2 1
0:/> drop drop
0:/> 1 2 3 rot .s
<3> 2 3 1
```

## 21.5 Making new words

This is where Forth comes alive. You can make new words out of old ones, and use them just like the built-in ones. A
**definition** starts with `:` and the new word's name, and ends with `;`:

```session
0:/> : square dup * ;
0:/> 5 square .
25
```

Now `square` is a word, as good as `dup` or `*`. You can use it to make more words:

<!-- session
: square dup * ;
-->

```session
0:/> : cube ( n -- n^3 ) dup square * ;
0:/> 3 cube .
27
```

The `( n -- n^3 )` is a **comment**. Forth skips everything from `(` to `)`. It's good to give each word a comment
with its stack diagram, so that you and others know what it takes and leaves. A `\` makes the rest of the line a
comment.

`see` shows how a word was defined:

<!-- session
: square dup * ;
: cube ( n -- n^3 ) dup square * ;
-->

```session
0:/> see cube
: cube dup square * ;
```

A Forth program is just a collection of words, each built from the ones before, until the last one does the whole
job. Give your words names that say what they do, and keep each one short, a line or two. You can define a word
again, and the new definition is used from then on. But the words you already made with the old one keep using the
old one.

**A definition on several lines.** A definition doesn't have to fit on one line. Until its `;`, HyForth is still
**compiling** it. That means it adds each word you type to the new word, instead of doing it. To show this, the
prompt changes. There's no `0:/>`, and the line starts further in, because the prompt is a tab:

```session
0:/> : half
        2 /
        ;
0:/> 10 half .
5
```

So if the `0:/>` ever disappears when you didn't expect it, you've left out a `;`. Type one, and the normal prompt
comes back. A line can be 127 characters long at most, so a long definition *has* to be on several lines.

> **TRY THIS:** Define `double` ( *n* -- *2n* ), and then `quadruple`, using `double` twice. Check them: `5 quadruple
> .` should print 20. Then ask `see quadruple`.

## 21.6 Printing

| Word | Stack | What it does |
|---|---|---|
| `.` | ( *n* -- ) | Print a number, and a space |
| `."` *text*`"` | ( -- ) | Print the text (in a definition) |
| `.(` *text*`)` | ( -- ) | Print the text at once (outside a definition) |
| `cr` | ( -- ) | Start a new line |
| `emit` | ( *char* -- ) | Print the character whose code is *char* |
| `space` | ( -- ) | Print a space |
| `spaces` | ( *n* -- ) | Print *n* spaces |
| `type` | ( *c-addr u* -- ) | Print a string (section 21.11) |

```session
0:/> : hello ." Hello, world!" cr ;
0:/> hello
Hello, world!
```

The space after `."` isn't part of the text. It just separates the word from the text.

## 21.7 True and false

A **comparison** takes two numbers, and leaves a **flag**: -1 for true, or 0 for false.

```session
0:/> 5 3 > .
-1
0:/> 5 3 < .
0
0:/> 5 5 = .
-1
```

| Word | Stack | True if |
|---|---|---|
| `=` | ( *a b* -- *flag* ) | *a* equals *b* |
| `<>` | ( *a b* -- *flag* ) | They differ |
| `<`, `>` | ( *a b* -- *flag* ) | *a* is less, or more, than *b* |
| `0=` | ( *a* -- *flag* ) | *a* is 0 |
| `0<`, `0>` | ( *a* -- *flag* ) | *a* is below, or above, 0 |
| `within` | ( *n lo hi* -- *flag* ) | *lo* ≤ *n* < *hi* |

`and`, `or` and `xor` combine flags. They work on each bit of the numbers. `0=` turns true into false, and false
into true.

## 21.8 Making decisions

In a definition, `if` takes a flag from the stack. If the flag is true, which means anything but 0, the words up to
`then` are done. If it's false, they're skipped. With an `else`, the words between `else` and `then` are done when
the flag is false:

```session
0:/> : test ( n -- ) 0< if ." negative" else ." not negative" then cr ;
0:/> -4 test
negative
0:/> 7 test
not negative
```

`then` is where the paths join up again: "if this, do that, *then* carry on". `if`, `else` and `then` only work
inside definitions, and so do the loops of the next section. If you type one at the prompt, you get this answer:

```session
0:/> if
if: compile only
```

To choose between several cases, use `case`:

```text
: day ( n -- )
  case
    0 of ." Sunday" endof
    6 of ." Saturday" endof
    ." a weekday"
  endcase cr ;
```

## 21.9 Loops

`do` ... `loop` counts. It takes two numbers, the end and then the start. Each time round, `i` puts the count on the
stack:

```session
0:/> : count-up 10 0 do i . loop cr ;
0:/> count-up
0 1 2 3 4 5 6 7 8 9
```

The loop stops before it reaches the end, so 10 0 counts from 0 to 9. `+loop` counts in steps of the number it
takes:

```session
0:/> : evens 10 0 do i . 2 +loop cr ;
0:/> evens
0 2 4 6 8
```

`begin` ... `until` repeats until a flag is true:

```session
0:/> : countdown ( n -- ) begin dup . 1- dup 0= until drop cr ;
0:/> 5 countdown
5 4 3 2 1
```

`begin` ... `while` ... `repeat` tests at the start of each time round, and goes on while the flag is true.

| Loop | How it works |
|---|---|
| *end start* `do` ... `loop` | Counts from *start* to *end* - 1. `i` is the count, and `j` the outer loop's count |
| *end start* `do` ... *n* `+loop` | Counts in steps of *n* |
| `begin` ... *flag* `until` | Repeats until the flag is true |
| `begin` ... *flag* `while` ... `repeat` | Repeats while the flag is true |
| `begin` ... `again` | Repeats for ever (press <kbd>CTRL</kbd>-<kbd>C</kbd>) |
| `leave` | Leaves a `do` loop at once |

A `do` loop always goes round at least once. If its start and its end are the same, it goes round 65,536 times, all
the way round the numbers and back to where it began. `?do` is `do` with a check, and skips the loop when they're the
same. Use `?do` whenever the count might be 0.

> **TRY THIS:** `+loop` can count down: `: threes 0 30 do i . -3 +loop cr ;` prints 30 27 24 ... 0. When it counts
> down, the loop *does* reach its end. Write `countdown-by` ( *n* -- ), which counts down from 100 in steps of *n*.

## 21.10 Variables and constants

A **variable** is a named place in memory that holds a number. `variable score` makes one. Saying its name puts its
**address**, which is where it is, on the stack. `!` ("store") puts a number there, and `@` ("fetch") gets it back:

```session
0:/> variable score
0:/> 10 score !
0:/> score @ .
10
0:/> 5 score +!
0:/> score ?
15
```

`+!` adds to a variable, and `?` prints it. `?` is the same as `@ .`.

A **constant** has a fixed value, which its name puts on the stack:

```session
0:/> 42 constant answer
0:/> answer .
42
```

A **value** is between the two. Its name gives its value, like a constant, but `to` changes it:

```session
0:/> 0 value lives
0:/> 3 to lives
0:/> lives .
3
```

## 21.11 Characters and strings

Every character has a number, called its **code**. Appendix E has them all. `char` gives a character's code, and
`emit` prints the character for a code:

```session
0:/> char A .
65
0:/> 65 emit cr
A
```

In a definition, `[char] A` does the same as `char A`:

```session
0:/> : stars ( n -- ) 0 do [char] * emit loop cr ;
0:/> 5 stars
*****
```

A **string** is a row of characters in memory. Forth keeps a string as two numbers on the stack, its address and its
length. Stack diagrams write them as *c-addr u*. `s"` makes a string, and `type` prints one:

```session
0:/> s" hello" type cr
hello
0:/> : greet ( c-addr u -- ) ." Hello, " type ." !" cr ;
0:/> s" Sam" greet
Hello, Sam!
```

## 21.12 Memory

A variable is one cell of memory. For more, `create` makes a name for the place where the next things go. `,`
("comma") puts a number there, in the next cell:

```session
0:/> create primes 2 , 3 , 5 , 7 , 11 ,
0:/> primes 3 cells + @ .
7
```

`primes` gives the address of the first number. `3 cells +` moves three cells on, and a cell is two bytes. Then `@`
fetches the fourth prime. Counting starts at 0, so that's item number 3.

| Word | Stack | What it does |
|---|---|---|
| `@`, `!` | ( *addr* -- *x* ), ( *x addr* -- ) | Fetch, store a cell |
| `c@`, `c!` | ( *addr* -- *char* ), ( *char addr* -- ) | Fetch, store a byte |
| `+!` | ( *n addr* -- ) | Add to a cell |
| `,`, `c,` | ( *x* -- ), ( *char* -- ) | Put a cell, a byte, in the next place |
| `allot` | ( *n* -- ) | Leave room for *n* bytes |
| `cells` | ( *n* -- *n×2* ) | How many bytes *n* cells take |
| `here` | ( -- *addr* ) | The next free place |
| `fill`, `erase` | ( *addr u char* -- ), ( *addr u* -- ) | Fill memory with a byte, or zeros |
| `move` | ( *from to u* -- ) | Copy *u* bytes |
| `dump` | ( *addr u* -- ) | Show memory, in hex |

## 21.13 Numbers in other bases

HyForth reads and prints numbers in the base held in the variable `base`, usually 10. `hex` sets it to 16, and
`decimal` sets it back to 10:

```session
0:/> 255 hex . decimal
FF
```

A number can also say its own base. Put `$` in front for hex, `%` for binary and `#` for decimal. A character in
single quotes is its code:

```session
0:/> $FF . %1010 . #99 . 'A' .
255 10 99 65
```

With the numbers library (section 22.8), HyForth reads all of Chapter 20's numbers too.

## 21.14 Words that call themselves

A word can use itself, with `recurse`. The **factorial** of a number is that number times every number below it:
5 × 4 × 3 × 2 × 1. Put another way, the factorial of *n* is *n* times the factorial of *n* - 1:

```session
0:/> : fact ( n -- n! ) dup 1 > if dup 1- recurse * then ;
0:/> 5 fact .
120
```

Give such a word a way to stop, as the `if` does here. HyForth has room for about a hundred calls inside one another,
and doesn't check: a word that calls itself for ever hangs, and even <kbd>CTRL</kbd>-<kbd>C</kbd> won't stop it. If it
happens, open another window (Chapter 12), look for `forth` in `ps`, and `kill` that task.

## 21.15 When things go wrong

When HyForth doesn't know a word, it prints the word and a `?`:

```session
0:/> : oops nothere ;
nothere ?
```

Other mistakes give a message. HyForth empties its stack and carries on with the next line:

```session
0:/> 1 0 / .
division by zero
0:/> drop
stack underflow
```

**Stack underflow** means a word wanted more numbers than the stack had. Nothing is harmed.

Here are the mistakes everyone makes when they start, and what to do about each:

| What you see | What happened | What to do |
|---|---|---|
| `3+ ?` | There was no space, so `3+` was read as one word | Put a space between every two words |
| `rc: sqare: not found` | The line's first word wasn't a Forth word, so the whole line went to rc as a command (section 10.1) | Check the first word's spelling |
| No `0:/>`, and the line starts further in | You're inside a definition. There was a `:` with no `;` | Type `;`, then define the word again, properly |
| `if: compile only` | You typed `if`, a loop or `."` outside a definition | Put it in a definition |
| `stack underflow` | A word needed more numbers than there were | Count what each word takes, and write its stack diagram |
| A wrong answer, with no message | Numbers left on the stack by an earlier line got used | Type `.s` to look, and `drop` what shouldn't be there |
| `-32768` after `32767 1 +` | The number went past the end of a 16-bit cell | Use the big numbers (section 22.8) |
| A loop that prints for ever | A `do` loop had equal start and end, or a `begin` loop's flag never came true | Press <kbd>CTRL</kbd>-<kbd>C</kbd>, and use `?do` |

A program can catch errors itself. `catch` runs a word, and leaves 0 if it worked, or the error's number if the word
**threw** one. You give `catch` the word's **execution token**, which `'` or `[']` gives you:

```session
0:/> : safe-div ( a b -- ) ['] / catch if 2drop ." can't divide" cr else . cr then ;
0:/> 10 2 safe-div
5
0:/> 10 0 safe-div
can't divide
```

`throw` ( *n* -- ) throws error *n*, unless *n* is 0. The standard's errors are -1 to -255, and HyForth's system
errors are -512 and below. So give your own errors positive numbers.

## 21.16 Keeping your words

Words you type at the prompt are gone when HyForth ends. To keep them, write them in a file with `edit` (Chapter
13), and **include** it:

```session
0:/> echo ': twice ( n -- 2n ) 2 * ;' >/ram/my.fs
0:/> echo '21 twice . cr' >>/ram/my.fs
0:/> include /ram/my.fs
42
0:/> 4 twice .
8
```

`include` reads the file as if you'd typed it. `require` does the same, but only once, so a file that's been included
already isn't read again. A file that couldn't be opened doesn't count, so you can fix the problem and `require` it
again.

You can also run a file of Forth as a program, called a **script**, with `forth file.fs` and any arguments. If its
first line is `#!/bin/forth`, it runs by its name, like any program. In a script, `argc` and `arg` give its arguments
(section 22.9). The script ends at `bye`, or when it reaches the end.

Put your Forth files on an SD card, so they're there next time.

## 21.17 Whole programs

Here are three small programs that use what this chapter has taught. Type them in, run them, and then change them.
That's how a language is learned.

### A times table

`.r` prints a number at the right-hand end of a column. `4 .r` uses four characters, so the columns line up.
`table` prints one row, and `tables` uses it for nine:

```session
0:/> : table ( n -- ) 11 1 do dup i * 4 .r loop drop cr ;
0:/> 7 table
   7  14  21  28  35  42  49  56  63  70
0:/> : tables ( -- ) 10 1 do i table loop ;
0:/> tables
   1   2   3   4   5   6   7   8   9  10
   2   4   6   8  10  12  14  16  18  20
   3   6   9  12  15  18  21  24  27  30
   4   8  12  16  20  24  28  32  36  40
   5  10  15  20  25  30  35  40  45  50
   6  12  18  24  30  36  42  48  54  60
   7  14  21  28  35  42  49  56  63  70
   8  16  24  32  40  48  56  64  72  80
   9  18  27  36  45  54  63  72  81  90
```

Look at how `table` treats its stack. Its diagram, ( *n* -- ), promises to take one number and leave none. Inside
the loop, `dup i *` makes a copy of *n* to multiply, so *n* itself is still there for the next time round. After
the loop, *n* is no longer wanted, and `drop` keeps the promise. A word that leaves the stack different from what
its diagram says is the commonest bug in Forth.

### Dice

The `random` library has `random` ( *n* -- *r* ), which gives a number from 0 to *n* − 1, chosen by chance. A die
has six faces, numbered from 1:

```session
0:/> lib random
0:/> : die ( -- n ) 6 random 1+ ;
0:/> : roll ( -- ) die die 2dup . . + ." makes " . cr ;
0:/> roll
3 2 makes 5
0:/> roll
1 5 makes 6
```

Yours will fall differently, because the library shakes its dice with the clock as it loads. `roll` throws two dice,
copies them both with `2dup`, prints the copies, and then adds the two that are left.

### FizzBuzz, in a file

In the game of FizzBuzz, you count aloud. But instead of every number that 3 goes into, you say "Fizz". For those
that 5 goes into, you say "Buzz", and for both, "FizzBuzz". This program is long enough to belong in a file. Go to
`/ram`, start `edit fizz.fs`, and type:

<!-- listing samples/fizz.fs -->

```text
\ fizz.fs - the game of FizzBuzz: count, but say Fizz for the threes,
\ Buzz for the fives, and FizzBuzz for both

: fizz? ( n -- flag ) 3 mod 0= ;
: buzz? ( n -- flag ) 5 mod 0= ;

: say ( n -- )
  dup fizz? over buzz? and if drop ." FizzBuzz " exit then
  dup fizz? if drop ." Fizz " exit then
  dup buzz? if drop ." Buzz " exit then
  . ;

: fizzbuzz ( n -- ) 1+ 1 do i say loop cr ;
```

Save it, leave the editor, and `include` it:

<!-- session
cd /ram
!file samples/fizz.fs
-->

```session
/ram> include fizz.fs
/ram> 15 fizzbuzz
1 2 Fizz 4 Buzz Fizz 7 8 Fizz Buzz 11 Fizz 13 14 FizzBuzz
/ram> 6 say
Fizz
```

The program is built the Forth way, from the bottom up:

* `fizz?` and `buzz?` are tests. Each takes a number, and leaves a flag. By custom, a word that asks a question has a
  `?` at the end of its name.
* `say` says one number. It tries the three special cases in turn. In each, `drop` throws the number away, the word
  is printed, and `exit` leaves `say` at once. Only if none of them fits does it reach the `.` at the end.
* `fizzbuzz` is the loop. `1+ 1 do` counts from 1 up to the number it was given.

Each word does one small job, so you can try each one alone, as `6 say` was. When a Forth program doesn't work,
test its smallest words first.

> **TRY THIS:** Change `fizz.fs` so that numbers 7 goes into say "Whizz". You'll need a `whizz?`, and one more line
> in `say`. What should 21 say? And 35? After each change, `include fizz.fs` again.

Chapter 22 shows how to use HyForth to work the Hydra's devices, and Appendix A lists every word.
