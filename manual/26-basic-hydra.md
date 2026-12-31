# Chapter 26. Programming the Hydra in HyBASIC

This chapter shows how HyBASIC works the Hydra: its files, the terminal, other programs, sound, graphics, the
numbers, and machine code. It ends with events, which let a program wait for several things at once. Everything here is
built into HyBASIC, so there are no libraries to load.

> **IN THIS CHAPTER:** You'll use HyBASIC to work the Hydra's files, terminal, programs, sound and graphics, and to
> call machine code. **You need:** Chapter 25. Each section leans on the chapter about its device (Chapters 15 to 19),
> which you can read alongside.

## 26.1 Files

You open a file with a **file number**, and then read or write it by that number:

```text
OPEN "name" FOR INPUT AS #1     ' read it
OPEN "name" FOR OUTPUT AS #1    ' write it (made, or emptied first)
OPEN "name" FOR APPEND AS #1    ' write on to its end (made if it isn't there)
OPEN "name" FOR BINARY AS #1    ' read and write bytes, anywhere in it
```

A `'` starts a comment, as `REM` does. With `COMPRESSED` after `OUTPUT`, the new file is a compressed one (section 16.8).

```session
> 10 OPEN "/ram/data.txt" FOR OUTPUT AS #1
> 20 PRINT #1, "apple"
> 30 PRINT #1, "banana"
> 40 CLOSE #1
> 50 OPEN "/ram/data.txt" FOR INPUT AS #1
> 60 DO UNTIL EOF(1)
> 70   LINE INPUT #1, L$
> 80   PRINT "read: "; L$
> 90 LOOP
> 100 CLOSE #1
> RUN
read: apple
read: banana
```

| Statement or function | What it does |
|---|---|
| `PRINT #n, items`, `WRITE #n, items` | Write to a file (`WRITE` puts strings in quotes, and commas between) |
| `INPUT #n, v, ...`, `LINE INPUT #n, v$` | Read items, or a whole line |
| `INPUT$(k, #n)` | Read *k* bytes (255 at most) |
| `GET #n, [pos], v`, `PUT #n, [pos], v` | Read or write a value at a place in a binary file |
| `SEEK #n, pos`, `SEEK(n)` | Move to a place, or say where it is |
| `EOF(n)`, `LOF(n)`, `LOC(n)` | Whether it's at the end, its length, and the bytes before the place |
| `CLOSE [#n, ...]` | Close files (with none named, all of them) |
| `FREEFILE` | A file number not in use |
| `KILL f$`, `NAME old$ AS new$` | Remove, rename a file |
| `MKDIR d$`, `RMDIR d$`, `CHDIR d$` | Make, remove, change to a directory |
| `FILES [path$]` | List a directory |
| `DIR$(path$)`, `DIR$` | A directory's first name, then each next one ("" after the last) |

```session
> FILES "/rom/lib"
as/             bank/           basic/          boot            edit/
font/           forth/          hylang/         man/            namespace
profile         shell           surf/           textsurf/       windows
```

## 26.2 The terminal

| Statement or function | What it does |
|---|---|
| `CLS` | Clear the screen |
| `LOCATE row, col` | Move the cursor (from 1, 1 at the top left) |
| `COLOR fg [, bg]` | The text's colour and the background's (0 to 15) |
| `CSRLIN`, `POS(0)` | The cursor's row and column |
| `WIDTH n` | The screen's width, for `PRINT`'s zones |
| `INKEY$` | The key pressed, or `""` if none (it doesn't wait) |
| `KEYS$` | All the keys being held down now on the Vera X's keyboard (below) |
| `INPUT$(n)` | Wait for *n* keys |
| `SLEEP [s]` | Wait *s* seconds. With no *s*, wait until a key, or an event (section 26.9) |
| `BEEP` | Ring the bell |
| `SPEED$` | The program's speed, `"fast"` or `"slow"`. `SPEED$ = "slow"` sets slow mode (section 9.2) |
| `TIMER`, `TIME$`, `DATE$` | Seconds since midnight, the time, the date |

`INKEY$` tells a program that a key was typed. `KEYS$` tells it which keys are down at this moment, which is what a game wants
(section 18.9). It's a string, with every key that's down in it, so `INSTR` finds one. This line of a game's loop moves a ship while
<kbd>Z</kbd> or <kbd>X</kbd> is held:

```text
IF INSTR(KEYS$, "z") THEN X = X - 1 ELSE IF INSTR(KEYS$, "x") THEN X = X + 1
```

An arrow or a function key is two characters, as in `INKEY$`: `INSTR(KEYS$, CHR$(0) + "H")` looks for the up arrow. The keys are typed as
well. So before the game ends, empty them with `DO : LOOP UNTIL INKEY$ = ""`.

`PRINT USING` prints numbers in a fixed form. Each `#` is a digit, and `.` places the decimal point. `,` puts commas
in, and `$$` puts a dollar sign in front:

```session
> PRINT USING "###.##"; 3.14159
  3.14
> PRINT USING "Total: $$#,###.##"; 1234.5
Total:  $1,234.50
```

## 26.3 Other programs

| Statement or function | What it does |
|---|---|
| `SHELL [line$]` | Run a command line with rc, and wait. With no line, start an rc of its own |
| `SHELL$(line$)` | Run it, and give its output, as a string |
| `STATUS` | The last `SHELL`'s status |
| `ENV$(name$)` | An environment variable |
| `ENVIRON "name=value"` | Set one |
| `ARG$(n)`, `COMMAND$` | In a program run from a file, its argument *n* (0 is its name), or all its arguments |
| `SYSTEM [n]`, `BYE [n]` | Leave HyBASIC, with status *n* |

```session
> PRINT SHELL$("date")
2026-10-12 09:41:22
> PRINT ENV$("path")
. /bin
```

A program run from a file gets its arguments:

```session
0:/> echo 'PRINT "args:"; COMMAND$' >/ram/args.bas
0:/> echo 'PRINT ARG$(0); " "; ARG$(1)' >>/ram/args.bas
0:/> basic /ram/args.bas red blue
args:red blue
/ram/args.bas red
```

`INCLUDE "file"` puts another file's lines into the program. So you can keep procedures in a file of their own, and
share them between programs.

## 26.4 Records

`TYPE` makes a new kind of variable, called a **record**, with named **fields**:

```session
> 10 TYPE PLAYER
> 20   NAME AS STRING * 8
> 30   SCORE AS INTEGER
> 40 END TYPE
> 50 DIM P AS PLAYER
> 60 P.NAME = "Sam" : P.SCORE = 42
> 70 PRINT P.NAME; P.SCORE
> RUN
Sam      42
```

`STRING * 8` is a string of exactly 8 characters. You can make arrays of records too: `DIM TEAM(10) AS PLAYER`. To
keep a record in a file, write its fields one at a time, because `PUT` and `GET` don't take a whole record.

## 26.5 Sound

| Statement | What it does |
|---|---|
| `SOUND ch, note [, patch [, vol]]` | Play a note (a MIDI number: 60 is middle C) on channel *ch* |
| `SOUND ch` | Let it go |
| `SOUND "text"` | Send the sound driver a command, as `sndctl` takes them (section 17.3) |
| `PLAY [ch,] mml$` | Play a line of MML (section 17.6) on channel 0 (or *ch*), and wait for it to finish |
| `PLAY "file"` | Play a song file: a ZSM file or a score |

```text
SOUND 0, 60, 0, 100   ' middle C, on the piano, loud
SLEEP 1
SOUND 0               ' let it go
PLAY "o4 l8 c d e f g a b > c"
PLAY "/rom/songs/scom.zsm"
```

## 26.6 Graphics

With a Vera X, HyBASIC has QuickBASIC's graphics statements. They draw on the bitmap under the text. First, `SCREEN`
chooses a mode:

| Mode | Dots | Colours |
|---|---|---|
| `SCREEN 0` | (Text only: no bitmap) | |
| `SCREEN 1` | 320 by 240 | 4 |
| `SCREEN 2` | 640 by 480 | 2 |
| `SCREEN 7` | 320 by 240 | 16 |
| `SCREEN 12` | 640 by 480 | 4 |
| `SCREEN 13` | 320 by 240 | 256 |

| Statement | What it does |
|---|---|
| `PSET (x, y) [, c]`, `PRESET (x, y)` | Set a dot (in colour *c*), or clear one |
| `LINE (x1, y1)-(x2, y2) [, c [, B | BF]]` | A line. With `B` it's a box, and with `BF` a filled box |
| `CIRCLE (x, y), r [, c]` | A circle |
| `PAINT (x, y) [, c [, border]]` | Fill the area around a point |
| `DRAW s$` | Draw with a little language of moves (below) |
| `GPRINT (x, y), text$` | Write text on the bitmap |
| `PALETTE n, rgb` | Change colour *n* |
| `POINT(x, y)` | A dot's colour |
| `WINDOW (x1, y1)-(x2, y2)` | Use your own coordinates |
| `VIEW (x1, y1)-(x2, y2)` | Count from the corner (*x1*, *y1*); a `WINDOW` after it fills the rectangle |
| `SPRITE n, x, y [, image$]`, `SPRITE n OFF` | Show, move or hide a sprite |
| `COLOR c`, `CLS` | With a bitmap, `COLOR` sets the pen's colour, and `CLS` clears the bitmap too |

`STEP (x, y)` instead of `(x, y)` means "this far from the last point drawn".

`DRAW`'s language moves a pen from the last point drawn. For example, `DRAW "C2 R40 D40 L40 U40"` draws a green
square. The moves are:

* `U`, `D`, `L` and `R` for up, down, left and right, each followed by a distance.
* `E`, `F`, `G` and `H` for the diagonals: up and right, down and right, down and left, and up and left. Each is
  followed by a distance too.
* `M x,y` moves to a point, or by so much if you put `+` or `-` in front.
* `B` before a move doesn't draw it, and `N` before a move comes back after it.
* `C n` sets the colour, and `S n` the scale, in *n* quarter-dots a step.
* `A n` turns *n* quarter turns, and `TA n` turns *n* degrees.

The screen's own text stays on top of the picture. If you're typing at the serial terminal, hide it before you start
BASIC, with `echo text off >/dev/vid/ctl`, and the picture is seen alone. `echo text on >/dev/vid/ctl` brings the text
back. Don't do it at the screen itself, where you couldn't see what you type.

```text
SCREEN 13
CLS
FOR R = 10 TO 100 STEP 10 : CIRCLE (160, 110), R, R / 10 + 1 : NEXT
LINE (20, 20)-(300, 200), 14, B
LINE (20, 200)-(300, 20), 11
GPRINT (96, 216), "HyBASIC graphics"
```

<figure>
<img src="figures/basic-gfx.png" alt="Ten circles of many colours inside a cyan box, with a yellow diagonal, and the words HyBASIC graphics">
<figcaption>Figure 26-1. HyBASIC's graphics, in SCREEN 13.</figcaption>
</figure>

## 26.7 Numbers

HyBASIC's numbers are Chapter 20's. You can write a number in a program in any of their forms, such as `2/3`,
`1.5`, `2i`, `1_000` or `#xFF`. You can also write it QuickBASIC's way: `&HFF` (hex), `&O17` (octal), `&B101`
(binary), and `1E3` (1000). Straight after `PRINT`, though, a `#` means a file's number. So write `PRINT &HFF`, or
`PRINT (#xFF)`.

| Statement or function | What it does |
|---|---|
| `BASE b$`, `BASE$` | Set the base for reading and showing numbers, or say what it is |
| `DIGITS n`, `DIGITS()` | Set the precision of `SQR`, `EXP`, `LOG`, `SIN` ..., or say what it is |
| `FIXED(x, n)` | *x* as a fixed decimal of *n* places |
| `RATIONAL(x)`, `NUMERATOR(x)`, `DENOMINATOR(x)` | *x* as a fraction, its top, its bottom |
| `COMPLEX(re, im)`, `REAL(z)`, `IMAG(z)` | A complex number, and its parts |
| `FIB(n)`, `GCD(a, b)` | A Fibonacci number, and the greatest common divisor |
| `BIT(x, n)`, `SHL(x, n)`, `SHR(x, n)` | A bit of *x*, and *x* shifted left or right |
| `HEX$(x)`, `OCT$(x)`, `STR$(x [, base$])` | A number's text in hex, octal, or any base |
| `MKN$(x)`, `CVN(s$)` | A number as bytes (to keep in a file), and back |
| `RND`, `RANDOMIZE n` | A random number from 0 to 1, and starting the random numbers from *n* |
| `INT(x)`, `FIX(x)`, `SGN(x)`, `ABS(x)` | `INT` rounds down. `FIX` drops the fraction. `SGN` gives -1, 0 or 1. `ABS` gives the size. |
| `SQR`, `EXP`, `LOG`, `SIN`, `COS`, `TAN`, `ATN`, `PI` | The math functions |

```session
> PRINT &HFF, &B101, &O17
 255           5             15
> PRINT FIXED(1/3, 4), RATIONAL(0.25), NUMERATOR(6/8)
 0.3333        1/4           3
> PRINT COMPLEX(1, 2) * COMPLEX(1, -2)
 5
> DIGITS 30 : PRINT SQR(2)
 1.41421356237309504880168872421
```

## 26.8 Memory and machine code

| Statement or function | What it does |
|---|---|
| `PEEK(addr)`, `POKE addr, b` | Read or write a byte of the task's memory |
| `BANK n`, `BANK()` | Which of the task's RAM banks `PEEK` and `POKE` see at $8000 |
| `SYS addr [, a [, x [, y]]]` | Call machine code at *addr*, with the processor's A, X and Y registers set |
| `SYS "NAME" [, a [, x [, y]]]` | Make a system call by its name (Appendix K) |
| `RREG a, x, y, p` | The registers after the last `SYS` |
| `ASM` ... `END ASM` | Assembly language, inside the program (Chapter 31) |
| `CALL ASM label`, `CALL ABSOLUTE (addr)` | Call an `ASM` block's code, or machine code |

## 26.9 Waiting for several things: events

`INPUT$(1)` waits for a key, and `SLEEP 1` waits for a second. An egg timer has to wait for both at once: for the next
second, and for your finger on a key, whichever comes first.

Something that happens while a program waits is an **event**: a key pressed, a time come. With `ON` ... `GOSUB` a
program says, once, what to do about an event. The routine that does it is the event's **handler**. After that, the
program can get on with its work, or sleep, and whenever the event comes, HyBASIC does the `GOSUB` by itself:

<!-- session-script
basic
10 ON TIMER(1) GOSUB 100
20 TIMER ON
30 DO UNTIL N = 3 : SLEEP : LOOP
40 PRINT "Ding!" : END
100 N = N + 1 : PRINT "tick "; : RETURN
RUN
!wait 14
-->

```session
0:/> basic
HyBASIC (QuickBASIC's kind), BYE to end
> 10 ON TIMER(1) GOSUB 100
> 20 TIMER ON
> 30 DO UNTIL N = 3 : SLEEP : LOOP
> 40 PRINT "Ding!" : END
> 100 N = N + 1 : PRINT "tick "; : RETURN
> RUN
tick tick tick Ding!
```

* Line 10 says what to do: every second, `GOSUB 100`. Line 20 starts looking for it.
* Line 30 waits. `SLEEP` with no number sleeps until something happens, and it ends when a handler has run. So it goes
  in a loop, which asks each time whether that was the last. Ask straight before the `SLEEP`, with nothing in between:
  "Ask, then sleep", below, says why.
* No line of the program asks "is it time yet?", and while it's asleep it takes no processor time at all, so the
  Hydra's other tasks go at full speed.

Here's the whole egg timer, with keys as well as time. The up arrow gives the egg ten more seconds, and the down arrow
gives up:

<!-- listing samples/egg.bas -->

```text
' egg.bas - an egg timer, in HyBASIC: the up arrow adds ten seconds, the down one stops
SECS = 10
ON TIMER(1) GOSUB TICK
ON KEY(11) GOSUB MORE
ON KEY(14) GOSUB QUIT
TIMER ON : KEY(11) ON : KEY(14) ON
DO UNTIL DONE
  SLEEP
LOOP
END

TICK:                           ' A second has gone
  SECS = SECS - 1
  PRINT SECS;
  IF SECS = 0 THEN PRINT : PRINT "Ding!" : BEEP : DONE = -1
  RETURN

MORE:                           ' The up arrow has been pressed
  SECS = SECS + 10
  PRINT " +10";
  RETURN

QUIT:                           ' The down arrow has been pressed
  PRINT : PRINT "Stopped."
  DONE = -1
  RETURN
```

Run it, press the up arrow after three seconds, and the down arrow when you've had enough:

<!-- session-shown
cd /ram
!file samples/egg.bas
---
basic egg.bas
!wait 12
!raw \e[A
!wait 8
!raw \e[B
-->

```text
/ram> basic egg.bas
 9  8  7  +10 16  15
Stopped.
```

These are the events that HyBASIC knows:

| Statement | When the event comes |
|---|---|
| `ON TIMER(s) GOSUB label` | Every *s* seconds (`TIMER(0.25)`: four times a second). There's only one timer |
| `ON KEY(n) GOSUB label` | A key is pressed: 1 to 10 are <kbd>F1</kbd> to <kbd>F10</kbd>, 30 and 31 <kbd>F11</kbd> and <kbd>F12</kbd>, 11 up, 12 left, 13 right, 14 down |
| `ON INPUT(#n) GOSUB label` | File *n* has something to read, or has come to its end |
| `ON NOTE(n) GOSUB label` | A note comes (section 9.5): 1 is <kbd>CTRL</kbd>-<kbd>C</kbd>, and 16 to 31 are for programs to send each other |
| `ON SIGNAL(name$) GOSUB label` | The program itself says `SIGNAL name$` |

Each is switched by its own name and a word:

| Statement | What it does |
|---|---|
| `TIMER ON`, `KEY(11) ON`, `INPUT(#1) ON` ... | Look for it (a `SIGNAL` is on from the start) |
| `TIMER STOP`, `KEY(11) STOP` ... | Don't run its handler for now, but remember it, for the next `ON` |
| `TIMER OFF`, `KEY(11) OFF` ... | Don't look for it |

**A program that's busy.** A handler can also run while the program works. HyBASIC looks for events each time the
program jumps: at a loop's next turn, a `GOTO`, a `GOSUB`, or a call. So a long calculation can have a clock ticking
beside it. While a handler runs, no other does: what happens then waits for its `RETURN`. Events wait during an `INPUT`
as well.

**Ask, then sleep.** That's why the test goes straight before the `SLEEP`. In `DO : SLEEP : LOOP UNTIL DONE` the
program asks, and then jumps back to the `DO`. A handler can run at that jump and set `DONE`, too late for the
question, and the `SLEEP` then waits for an event that may never come. Most runs go well, which makes the mistake hard
to find. If the loop has work to do as well, ask again after the work:

```text
DO
  GOSUB WORK
  IF NOT DONE THEN SLEEP
LOOP UNTIL DONE
```

**Events of your own.** `SIGNAL name$, data$` tells the rest of the program that something has happened. In the
handler, `EVENT$` is the data:

<!-- session
basic
-->

```session
> 10 ON SIGNAL("part") GOSUB 100
> 20 FOR I = 1 TO 3
> 30   FOR J = 1 TO 1000 : T = T + J : NEXT J
> 40   SIGNAL "part", STR$(I)
> 50 NEXT I
> 60 PRINT "All done." : END
> 100 PRINT "Part"; EVENT$; " done" : RETURN
> RUN
Part 1 done
Part 2 done
Part 3 done
All done.
```

That's most useful with a `SUB`. A `SUB` that does the work needn't know what the program wants to show, and a program
needn't know how the `SUB` works. A handler always sees the main program's variables, even when it has interrupted a
`SUB`.

A handler can `SIGNAL` its own event again. So it can do a little of a long job each time it's called, and timers and
keys still have their turns in between.

**Ctrl-C.** `ON NOTE(1)` lets a program put things in order before it stops. A second <kbd>CTRL</kbd>-<kbd>C</kbd>,
before the handler has had its turn, stops the program as usual, so you can always get out.

`RETURN label` ends a handler too, but goes on from the label, wherever the program was. `ON TIMER(1) GOSUB 0` takes a
handler away for good.

**More to read.** Two bigger programs are on the SD card, in `/sd/0/sample/events`. `lights.bas` is a set of traffic
lights, with a button for people on foot. `snake.bas` is a game. Run one with `basic` and its path.

> **TRY THIS:** Make the egg timer pause at the left arrow, and go on at the right arrow. (Which is better for that,
> `TIMER OFF` or `TIMER STOP`? Try both.)

## 26.10 HyBASIC as your shell

`basic -l` makes HyBASIC a login shell (section 10.16). A line is BASIC's if it starts with a line number, `?`, a
keyword, an assignment, or the name of one of the program's SUBs. Any other line is a command for rc, and a `%` at
the start makes any line rc's. The prompt shows where you are.

A few words are both a statement of HyBASIC's and a command: `MKDIR`, `RMDIR`, `KILL`, `PLAY`, `SLEEP` and `EDIT`. At
this prompt, HyBASIC looks at what comes next. If it couldn't be a statement, the line is a command:

| HyBASIC's | A command |
|---|---|
| `MKDIR "/ram/a"` | `mkdir /ram/a` |
| `KILL "old.txt"`, `KILL F$` | `kill 3` |
| `PLAY "c d e"`, `PLAY 2, T$` | `play tune.mml` |
| `SLEEP 2` | `sleep 60 &`, `sleep 2; date` |
| `EDIT`, `EDIT 100` | `edit notes.txt`, `edit /ram/x` |

A line with a `|`, `;`, `<` or `>` after one of these words is a command too. So is a name with a `-` in it, such as
`new-window`, although `NEW` is HyBASIC's. If a line goes the wrong way, put a `%` in front of it.

To make HyBASIC your shell, type
`setup shell basic`, which writes `/sd/0/lib/shell`, and put your own settings in `/sd/0/lib/basic/profile.bas`. (`mkdir -p /sd/0/lib/basic` makes both
directories, if the card hasn't got them.)
