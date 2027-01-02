# Card 4. HyForth

<!-- if hybasic hylang -->
Chapter 21 teaches it, and Appendix A lists every word. Start it with `forth -l`, and leave with `exit`. The
stack diagrams read ( *before* -- *after* ), with the top of the stack on the right.
<!-- if hyforth -->
Chapter 21 teaches it, and Appendix A lists every word. It's your Hydra's shell, so type it at the `0:/>` prompt.
`forth file.fs` runs a file. The stack diagrams read ( *before* -- *after* ), with the top of the stack on the right.
<!-- end if -->

### The stack

| Word | Stack | Word | Stack |
|---|---|---|---|
| `dup` | ( *a* -- *a a* ) | `swap` | ( *a b* -- *b a* ) |
| `drop` | ( *a* -- ) | `over` | ( *a b* -- *a b a* ) |
| `rot` | ( *a b c* -- *b c a* ) | `nip` | ( *a b* -- *b* ) |
| `2dup` | ( *a b* -- *a b a b* ) | `2drop` | ( *a b* -- ) |
| `.s` | Shows the stack | `depth` | ( -- *how many* ) |

### Arithmetic and tests

| Words | What they do |
|---|---|
| `+` `-` `*` `/` `mod` | ( *a b* -- *c* ): `7 2 mod` is 1 |
| `/mod` | ( *a b* -- *remainder quotient* ) |
| `1+` `1-` `2*` `2/` `negate` `abs` | ( *a* -- *b* ) |
| `min` `max` | ( *a b* -- *c* ) |
| `=` `<>` `<` `>` | ( *a b* -- *flag* ): -1 is true, 0 is false |
| `0=` `0<` `0>` | ( *a* -- *flag* ) |
| `and` `or` `xor` `invert` | On flags, and on bits |

### Printing

| Word | What it does |
|---|---|
| `.` | ( *n* -- ) Print a number |
| `4 .r` | ( *n* -- ) Print it in a column 4 wide |
| `."` *text*`"` | Print the text (in a definition) |
| `cr`, `space`, `5 spaces` | A new line, a space, or five spaces |
| `emit` | ( *code* -- ) Print a character: `65 emit`, `[char] * emit` |
| `s"` *text*`"`, `type` | ( -- *addr len* ) Make a string, and ( *addr len* -- ) print one |

### Definitions

```text
: square ( n -- n*n ) dup * ;         \ a new word: ( ... ) and \ are comments
variable score      10 score !   score @ .   5 score +!
42 constant answer
0 value lives       3 to lives
create row 10 , 20 , 30 ,             \ row 1 cells + @  is 20
```

### Decisions and loops (only inside a definition)

```text
: sign ( n -- ) 0< if ." negative" else ." not negative" then ;
: five ( -- ) 5 0 do i . loop ;                    \ 0 1 2 3 4
: evens ( -- ) 10 0 do i . 2 +loop ;               \ 0 2 4 6 8
: down ( n -- ) begin dup . 1- dup 0= until drop ; \ n ... 1
```

Use `?do` for a loop that might go round no times, and `leave` to leave a loop early. `exit` leaves a word, and
`recurse` lets a word call itself. `begin` ... `again` loops for ever.

### Waiting for several things at once (section 22.10)

```text
lib events
: tick ( -- ) ." tick " ;              ' tick 1000 every drop    \ every second
: typed ( source key -- ) nip emit ;   ' typed keys ev-press on-event
run-events                             \ until a word says stop-events
```

Use `after` in place of `every` to do something once.

### Libraries, and looking around

| Word | What it does |
|---|---|
| `include` *file* | Read a file of Forth, as if it were typed |
| `lib` *name* | Load a library: `random`, `facility`, `numbers`, `video`, `sound`, `hydra` ... |
| `words` | List every word |
| `see` *word* | Show a word's definition |
| `forth`, `bye` | Start a plain HyForth, where every line is Forth, or leave it |

### Turtle pictures (`lib video`, section 22.7)

| Word | What it does |
|---|---|
| `320 8 bitmap`, `bitmap-off` | Turn on a bitmap of 320 by 240 dots in 256 colours, under the text, or turn it off |
| `cs` | Clear the screen, and put the turtle in the middle, facing up |
| `fd`, `bk` | ( *n* -- ) Walk *n* dots forward, or back, drawing as it goes |
| `rt`, `lt` | ( *degrees* -- ) Turn right, or left |
| `pu`, `pd` | Lift the pen up, so that it stops drawing, or put it down |
| `pen` | ( *colour* -- ) Draw in this colour, 0 to 255 |

<!-- if hyforth -->
### Commands, keys and the screen (sections 22.2 and 22.4)

| Words | What they do |
|---|---|
| `s" ls /rom" sh` | ( -- *status* ) Run a command, and wait. 0 if it worked. Needs `lib hydra` |
| `s" date" sh-out` | ( -- *addr len* ) Run a command, and keep what it printed. Needs `lib shell` in a program |
| `argc`, `1 arg` | ( -- *n* ), ( -- *addr len* ) How many words a script was given, its own name too, and one of them. Needs `lib args` |
| `pad 40 accept` | ( -- *len* ) Wait for a line to be typed. Its letters are at `pad` |
| `key`, `key?` | ( -- *code* ), ( -- *flag* ) Wait for a key, or ask whether there is one. Needs `lib facility`, as all the rest do |
| `page`, `10 5 at-xy` | Clear the screen, or put the cursor at column 10 of row 5 |
| `red color`, `blue bgcolor`, `plain` | Colour the text, or what's behind it, or go back to the usual |
| `500 ms`, `beep` | Wait 500 milliseconds, or ring the bell |

<!-- end if -->
### Memory, files and the system

| Words | What they do |
|---|---|
| `create code 32 allot` | A name for 32 bytes of memory. `code` gives their address |
| `>r`, `r@`, `r>` | ( *n* -- ), ( -- *n* ), ( -- *n* ) Put a number aside on the return stack, copy it back, or take it back |
| `s" f" r/o open-file throw` | ( -- *fileid* ) Open a file to read (`w/o` to write). `throw` stops with an error if it failed |
| `read-file`, `write-file` | ( *addr u fileid* -- *u2 ior* ), ( *addr u fileid* -- *ior* ) Read up to *u* bytes, or write *u* bytes |
| `close-file` | ( *fileid* -- *ior* ) Close it. Section 22.3 has the rest |
| `sys-ticks` | ( -- *ticks* ) The ticks since the Hydra started, 200 a second. Needs `lib hydra` |
| `sys` | ( *addr a x y* -- *a x y p* ) Call machine code at *addr*, with A, X and Y. Needs `lib hydra` (section 31.21) |

### When it goes wrong (section 21.15)

| You see | It means |
|---|---|
| *word* `?` | HyForth doesn't know that word. A missing space? |
| `rc:` *word*`: not found` | The line's first word wasn't Forth, so rc had the line |
| No `0:/>`, and the line starts further in | A `:` has no `;` yet, so the prompt is a tab |
| `stack underflow` | A word wanted more numbers than there were |
| `if: compile only` | That word only works inside a definition |
