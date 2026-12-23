# BASIC: its design

BASIC is the Hydra-16's BASIC: a structured BASIC in QuickBASIC's way, on the Hydra's numbers.
[using/basic.md](../06-languages/hybasic.md) is its reference (every statement and function), [design/plans/BASIC.md](plans/BASIC.md)
the plan it was built to and why, [design/plans/NUMBERS.md](plans/NUMBERS.md) the numbers it shares with
hylang, HyForth and C.  This is how it's made: `modules/basic`, a module of the paged ROM run in place (`/bin/basic`).

Contents: [The module](#the-module) · [Memory](#memory) · [Values](#values) · [Compiling](#compiling) ·
[Running](#running) · [Numbers](#numbers) · [The heap](#the-heap) · [Input and output](#input-and-output) ·
[The prompt and the shell](#the-prompt-and-the-shell) · [The Hydra's](#the-hydras) · [The tests](#the-tests) ·
[Against hylang and HyForth](#against-hylang-and-hyforth)

## The module

A program is compiled whole, its text read once for its procedures and types and again for its code, into the code
of a stack machine, which the interpreter runs.  A line typed at the prompt is compiled the same way, into a region
of its own, and run at once.

BASIC is a module of five banks (`HYX2_PROGRAM "basic", main, 5`; `modules/module5.cfg`), each 16K at `$A000` in
turn.  (It was eight, half full on average; as a bank's code calls another's only by `FARN`, whole banks were
merged, and `fn_call` and `st_call` find a group's bank in a table, `fn_banks` and `st_banks`.)  A call between banks goes through the module's trampolines in its RAM (`FARN bank, routine`; the third bank
calls the second's with `C2`, which passes `.A`, `.X`, `.Y` and C).

| Bank | Files | What | Used |
| :--- | :--- | :--- | :--- |
| 1 | `run.inc`, `main.inc`, `fn.inc`, nslib | The interpreter: its ops, calls and frames, errors' way to a handler; the top (the prompt's loop, a script, `RUN`, `CONT`); the statements' and functions' groups and their banks; the SDK's `newns` for `basic -l` | 62% |
| 2 | `lex.inc`, `comp.inc`, `expr.inc`, `stmt.inc`, `procs.inc` | The compiler: tokens, symbols, labels and their fixups, the line table, `INCLUDE`; expressions; statements; `SUB` and `FUNCTION`, calls and their arguments | 85% |
| 3 | `stmt3.inc`, `rec.inc`, `asm.inc`, `io.inc` | The compiler's other statements (`DIM`, `DATA`, `INPUT`, files, the console, `SYSTEM` ...); `TYPE`, fields and records' copies; `ASM`'s blocks (the asm library's assembler) and `CALL ASM`; `PRINT` (zones, `TAB`, `PRINT USING`), `INPUT`, `READ`, the console's sequences and keys, files | 88% |
| 4 | `num.inc`, `fns4.inc`, `shell.inc`, `machine.inc`, `gfx.inc` | The numbers: the libraries' calls, the operators, the number functions, `VAL` (E notation), `STR$`; `basic -l`'s rule and its own commands; `SOUND`, `PLAY`, `SYS`, `RREG`; the graphics, as `/dev/vid/draw`'s commands | 89% |
| 5 | `heap.inc`, `gc.inc`, `fns5.inc`, `sys.inc`, `prog.inc` | The heap: strings, numbers past 32 bits, arrays and records; the collector; the string functions; `DIM`, `REDIM`, `ERASE`, `MID$ =`; the errors' messages; the system's functions (`TIMER`, `ENV$`, `SHELL`, `PEEK` ...); the program's text: `LOAD`, `SAVE`, `LIST`, `EDIT`, `DELETE`, numbered lines typed | 78% |

What every bank calls is in the task's RAM (`ram.inc`, the `DATA` segment): the far memory's cursors, the output's
buffer, `b_error` (an error from any bank to the first's `err_entry`), `run_exit`.

## Memory

The task's RAM (`$0400` on) holds the interpreter's state (`BSS`, 8.0K), the globals (5 bytes each) and the value
stack (`stk_base` on: frames, `GOSUB`'s returns, `FOR`'s state and the expressions' values, 5 bytes each).
Everything else is in the task's RAM banks, seen at `$8000`-`$9FFF` one at a time through a table of logical banks
(`ltab`: a logical bank's physical one, taken from the system when it's first used) in regions:

| Logical banks | Region |
| :--- | :--- |
| 0-6 | The program's code; 7, the line typed at the prompt's |
| 8-15 | The program's text: the buffer the prompt keeps (a line: its length, its bytes; `$FF` the end), and `INCLUDE`'s files after it while it's compiled |
| 16-19 | The symbols: names (hashed, by scope), labels and their fixups |
| 20-21 | The line table: each statement's code address and line (an error's line, `ERL`, `Break in`) |
| 22-23 | `DATA`'s items |
| 24-25 | The numbers' scratch (their operands and results), a number's text |
| 26-63 | The heap |

A far address is a logical bank and an address in the window (3 bytes); in the code, text and symbol regions a
16-bit region address (its bank in the region, then 13 bits) says the same.  `BANK n` names a bank of the program's
own for `PEEK`, `POKE` and `SYS` at `$8000`-`$9FFF`.

## Values

A value is 5 bytes: a tag and 4 more (`basic.inc`).

| Tag | |
| :--- | :--- |
| `VT_INT` | An integer of 32 bits, in the value itself: most numbers a program uses |
| `VT_FIX` | A fixed decimal of 0-15 places whose digits fit in 32 bits, in the value itself: its tag the stored format's (`$B0` + its places), its digits signed |
| `VT_NUM` | Any other number, in the stored format of the numbers library (spec/numbers.def), in the heap (or the code's: a literal) |
| `VT_STR` | A string in the heap (bank `$FF`: `""`) |
| `VT_ARR`, `VT_REC` | An array or a record: its heap block (bank `$FF`: not made yet) |
| `VT_REF` | A slot given by reference (a parameter's) |
| `VT_LOC` | An element or a field given by reference: its array's or record's slot and the value's offset in its block |
| `VT_FRM`, `VT_GOS`, `VT_ERR`, `VT_EVT` | A procedure's frame (its return, the caller's frame), `GOSUB`'s return, an error handler's mark, an event's handler's (where the program was, the frame that was running) |

## Compiling

`compile_prog` reads the text twice.  Pass 1 (`c_scan`) finds each `SUB` and `FUNCTION` (its parameters' kinds, its
entry), each `TYPE` (its fields, flattened: a record of another type's fields among them) and `DEFtype`'s letters,
so a procedure is known wherever it's written.  Pass 2 (`c_line`) compiles each line's statements.

* **The lexer** (`lex.inc`): keywords (a table by first letter), names (letters, digits, `_` and `.`; a suffix `$
  % & ! #` taken), strings, and numbers read by the numbers library in the program's base (`BASE`: a bare number
  starts with a digit), with QuickBASIC's `&H`, `&O`, `&B`, E notation in decimal (`e_conv` writes `1.5E-2` again
  as `0.015`, so it's exact), `.5`, and the Hydra's `#` forms (`#xFF`, `#b0.1`: the longest start that's one).  In a
  file's statements (`PRINT #`, `CLOSE #` ...) a `#` number form is taken back (`is_hash`), so `#x1` is the
  variable `x1`.
* **Symbols** (`comp.inc`): hashed by name and class (a number, a string, an array of each, a record, a label, a
  constant, a procedure) and scope (the main program, or a procedure); a global is an address in the RAM, a local a
  slot in its procedure's frame.
* **Labels** (a name and a colon, or a line's number) are addresses; one used before it's defined leaves a fixup,
  done at the end (`fix_all`: one never defined is `Label not defined`, at the line that named it).  At the prompt a
  label must be the program's already.
* **Blocks** (`IF`, `FOR`, `DO`, `WHILE`, `SELECT`, `SUB` ...) are a stack while they're compiled, each entry its
  jumps' chains and its line, so one left open is said at its start (`FOR without NEXT` at its `FOR`).
* **Calls** (`procs.inc`): an argument that's a variable, an array's element or a record's field goes by
  reference: a variable as `VT_REF`; an element or a field by its place (`AREF`, `FREF`: `VT_LOC`), its value
  loaded (`LDLOC`) and written back after the call (`WBK`).  Anything else is a copy.  A call keeps the state of the
  call or procedure it's compiled in (`call_save`, `call_load`): a `FUNCTION`'s call among a call's arguments, a
  `SUB`'s call in a procedure's body.
* **`INCLUDE "f"`** (or `'$INCLUDE: 'f'`), a line of its own: `line_next` reads f's lines there.  Pass 1 loads f
  into the text region after the program's (`inc_load`: the program's directory, else `/lib/basic`), pass 2 finds it
  by the `INCLUDE`s' order.  Its lines are numbered `$4000 + n * $800` on, so an error in it says its file and line.
* **`ASM` ... `END ASM`** (`asm.inc`, the third bank): both passes pass a block's lines by (`asm_skip`).  After the
  code, `asm_build` gives them to the asm library a line at a time (`spec/asm.def`'s `BEGIN`, then for each of its
  three passes `PASS`, `DEFINE`, `LINE` and `END`; `IMAGE`, `SYMBOL`, `DONE`), each pass's symbols first: each
  global number variable's value's address and each integer `CONST`, in capitals and in lower case (the symbol
  table's buckets walked).  The image's first bank becomes the program's (`asm_bank`, given back at the next
  compile), and each label a `CALL ASM` named (a symbol of its own class, `M`: its number, its line) is looked up
  into `asm_tab`; `ST_ASMCALL` calls it as `SYS` calls an address.  The library's state is in `$5000`-`$7DFF` while
  it runs (the value stack's top, which nothing holds while a program's compiled), its zero page BASIC's, kept and
  put back by each call; its messages come back as `ER_ASM`'s text (`asm_msg`).
* **Errors** at compile time go to `err_entry` with the line (`file:line: message`; a typed program's by its line's
  number, `line 20: ...`).

## Running

The interpreter (`run.inc`) runs the code from `ip`, an op a byte and its operands after it, by a table of ops:
jumps (`JMP`, `JF`, `JT`; Ctrl-C and the events looked for after each jump taken, so `CONT` goes on at its target), `GOSUB` and
`RETURN`, `CALL` and `RET`/`RETF`, `FORT` and `FORN` (`FOR`'s test and `NEXT`, its variable, limit and step in
slots), loads and stores (`LDV`, `STV`, `REFV`), arrays' and records' elements and fields (`AGET`, `APUT`, `AREF`,
`FGET`, `FPUT`, `AGETF`, `APUTF`, `FREF`), the operators, and `OP_FN` and `OP_ST`: a function or a statement by its
number, in the bank its group is in (`fn.inc`'s `F_B4` ... and `ST_B4` ...).

* **A procedure's frame** (`CALL p`): its arguments (its parameters, first), the frame's mark (`VT_FRM`: the
  return, the caller's frame), then its locals, each its kind's default (`""`, 0, an array or record not made yet).
* **Errors** (`err_entry`): its code and line (the line table's, from the statement's code address, while code
  runs); to the program's `ON ERROR` handler if it has one (the value stack as the failing statement began, `RESUME`'s
  three ways from there), else said and back to the prompt (CONT's state kept), or a script's end (status 1).
  QuickBASIC's codes, and the system's errors (256 + its code, those QuickBASIC has a code for as QuickBASIC's).
* **Events** (`events.inc`; the language's side is [the reference's](../06-languages/hybasic.md#events), the plan
  [EVENTS.md](plans/EVENTS.md)): each `ON ... GOSUB` has a place in a table of 24 (its kind, number, state, times it has
  happened, handler), a signal one of 16 in a queue with its data.  Every jump taken tests one byte, `look`, set by
  Ctrl-C's note and while any event is on: so with none on it costs nothing.  Set, `ev_here` breaks for Ctrl-C, or
  takes the tick count: at a new tick it looks at the clock, and every 4 ticks at the keys and the files, by `FD_WAIT`
  with no time (nothing is read when nothing has changed) and `READ_NOW` into the file's own read buffer.  Keys nobody
  asked for wait in a queue of 16 for `INKEY$`.  Notes are counted in the table by the note's handler.
* **A handler's start** puts a mark on the value stack (`VT_EVT`: where the program was, the frame that was running)
  and makes the frame the main program's; its `RETURN` finds the mark on top.  `SLEEP` with events on waits by `FD_WAIT`
  for the shortest of its own time, the timer's and a second (a note that came between the look and the wait doesn't
  end it), then `LOOK`, the op after it, runs the handler.  The events' names and data are the collector's roots too.

## Numbers

Every number is the numbers library's (`modules/numbers`, the stored format of spec/numbers.def), called through
its bank of RAM (`num.inc`): an integer that fits 32 bits stays a `VT_INT` (the operators try that first), a fixed
decimal whose digits do a `VT_FIX` (a literal's `PUSHF`; `+`, `-`, `*`, the comparisons, `FOR`'s step and `IF` of those
and integers worked by the interpreter as the library has them, past 31 bits the library's), any other lives in the
heap.  The math library (`modules/math`) gives `SQR` ... `ATN` and `^` of a power that isn't whole,
exact when the answer is, else `DIGITS` significant digits.  `BASE` sets the library's base for `PRINT`, `STR$`,
`VAL`, `INPUT` and `READ`, and the compiler's (`cbase`) for the program's text after it; `RUN` starts in decimal.

## The heap

Strings, numbers past 32 bits, arrays and records are blocks in the heap (logical banks 26 on): a kind, a size, a
forwarding address, then its contents.  An array's block holds its dimensions (each its lowest index and count),
each element's values (a record's fields), then the values; a record's is an array's with no dimensions.  The
collector (`gc.inc`) marks and slides (Lisp 2's way): what the globals, the value stack and the events reach is live, each live
block is given its new place, every value pointing at one is made to point there, and the blocks slide down.

## Input and output

Output goes through a buffer to stdout (`ofd`), its column followed for `PRINT`'s zones, `TAB`, `POS` and wrapping;
an error's message goes to stderr on a line of its own.  The console's sequences (`CLS`, `LOCATE`, `COLOR`) are
VT100's, keys come raw for `INKEY$` and `INPUT$`.  Files are fds of the system's, eight open at once (`#1` to
`#255`), each with its mode, its column and a read buffer.  `PRINT USING` reads its picture as QuickBASIC's (`#`,
`.`, `,`, `+`, `-`, `$$`, `**`, `!`, `\ \`, `&`, `_`) and the Hydra's `{}` fields.

## The prompt and the shell

The prompt keeps the program's text (the text region): a line typed with a number first goes in at its number, any
other is compiled and run at once, with the program's procedures and variables there after a `RUN`.  `LIST`, `SAVE`,
`LOAD`, `DELETE` and `RUN "f"` work on the text; `EDIT` writes it to `/ram/basicNN.bas`, runs `edit +N` on it, and
reads it again.  Ctrl-C while a line is typed gives a new prompt (BASIC's end, if stdin is a pipe); one from before
the line came is forgotten, so it doesn't stop what the line runs.  `basic -l` (`shell.inc`) is a login shell: its
namespace made (`newns`), `/lib/basic/profile.bas` run, then a line is BASIC's if it's a program line, `?`, a
statement's keyword first, an assignment or a call of the program's `SUB`, else rc's (`rc -c`, waited for); `cd`,
`bind`, `mount`, `unmount` and `newns` are its own.

## The Hydra's

* **Sound** (`machine.inc`): `SOUND` writes the sound driver's lines (`/dev/sndctl`); `PLAY` runs `play` with the
  line or the file, and waits for it.
* **The system**: `SYS "NAME"` finds a call in a table the build makes from the system's specification
  (`obj/gen/basicsys.inc`), `SYS addr` and `CALL ABSOLUTE` call machine code (at `$8000`-`$9FFF` in `BANK`'s bank),
  `CALL ASM` an `ASM` block's label (in the blocks' own bank), `RREG` reads the registers after.  `SHELL` and `SHELL$`
  run rc (`SHELL$` through a pipe, its last new lines dropped).
* **Graphics** (`gfx.inc`): `SCREEN`, `PSET`, `LINE`, `CIRCLE`, `PAINT`, `DRAW`, `GPRINT`, `PALETTE`, `SPRITE`,
  `WINDOW` and `VIEW` are the Vera X driver's commands (`/dev/vid/draw`); `PAINT` and `POINT` read the bitmap in VRAM.

## The tests

`tests/basic` is BASIC's suite (the bsuite test): fourteen programs that check themselves (613 checks: arithmetic,
the number functions, logic, strings, arrays, control, procedures, records, data, errors, files, the Hydra's, inline
assembly, events) and five scripts piped into it, checked against their output (the errors' messages, `PRINT`'s layout, the
prompt, `INPUT`, `ASM`'s errors).  The basic test is BASIC at the console and as a shell; bevents the events with keys
typed; bintr Ctrl-C at the prompt; bplay `PLAY`; bawin `basic -l`
in the windows; bench `sdcard/bench/bench.bas` against hylang's and HyForth's.  Writing the suite found bugs of BASIC's,
among them: `GOTO` a label never defined ran on (`ca_rd`'s flags), a `SUB` that called another `SUB` took its entry, a
`FUNCTION`'s call among a call's arguments, an exit's status always 0, an array's lowest index below 0.

## Against hylang and HyForth

`sdcard/bench/bench.bas` has all twenty of the benchmarks (`sim/bench.js`), the same algorithms, sizes and results as
hylang's (`bench.hl`) and HyForth's (`bench.fs`), each in BASIC's own way: a `FUNCTION` each, its parameters (by
reference) and locals its own, recursion where they recurse, arrays where hylang has lists and HyForth memory, a
`FUNCTION`'s call where they call a function given (`map`, `filter`, `foldl`; `EXECUTE`).  `basic bench.bas
[reps [q|f [name...]]]` runs them (q: the bench test's quick sizes).  At 3.58 MHz, one run of each (`node
sim/bench.js`, October 2026: hylang 1 rep each in a hylang of its own, HyForth 5, BASIC 1):

| Kind | Benchmark | Result | HyForth ms | hylang ms | BASIC ms | BASIC/HyForth | BASIC/hylang |
| :--- | :-------- | -----: | ---------: | --------: | -------: | ------------: | -----------: |
| calls | `calls` | 2000 | 65 | 540 | 1,755 | 27.0x | 3.3x |
| calls | `fib` | 987 | 182 | 520 | 2,690 | 14.8x | 5.2x |
| calls | `tak` | 36 | 201 | 310 | 1,565 | 7.8x | 5.0x |
| calls | `ack` | 168 | 116 | 260 | 1,855 | 16.0x | 7.1x |
| loops | `loop` | 4000 | 77 | 395 | 1,450 | 18.8x | 3.7x |
| loops | `while` | 6000 | 423 | 730 | 3,135 | 7.4x | 4.3x |
| loops | `dotimes` | 6000 | 214 | 750 | 1,935 | 9.0x | 2.6x |
| loops | `nested` | 1800 | 312 | 825 | 2,560 | 8.2x | 3.1x |
| arith | `gcd` | 880 | 353 | 480 | 2,070 | 5.9x | 4.3x |
| arith | `collatz` | 1457 | 291 | 425 | 1,595 | 5.5x | 3.8x |
| arith | `hash` | 4072 | 673 | 715 | 1,960 | 2.9x | 2.7x |
| bytes | `sieve` | 172 | 334 | 1,110 | 2,700 | 8.1x | 2.4x |
| bytes | `sort` | 407 | 484 | 1,825 | 4,870 | 10.1x | 2.7x |
| bytes | `matrix` | 1375 | 1,088 | 970 | 2,410 | 2.2x | 2.5x |
| bytes | `queens` | 40 | 1,308 | 2,515 | 10,715 | 8.2x | 4.3x |
| lists | `mapf` | 9880 | 208 | 1,025 | 1,210 | 5.8x | 1.2x |
| lists | `fold` | 964 | 716 | 1,270 | 2,790 | 3.9x | 2.2x |
| lists | `each` | 700 | 210 | 450 | 1,830 | 8.7x | 4.1x |
| text | `chars` | 7 | 204 | 780 | 3,625 | 17.8x | 4.6x |
| text | `digits` | 2890 | 2,143 | 1,800 | 2,375 | 1.1x | 1.3x |
| All | | | 9,602 | 17,695 | 55,095 | 7.4x | 3.2x |

The last row's ratios are the geometric means; by kind, BASIC/HyForth: calls 14.9x, loops 10.1x, arithmetic 4.5x,
arrays (bytes) 6.2x, lists 5.8x, text 4.4x; BASIC/hylang 5.0x, 3.4x, 3.5x, 2.9x, 2.2x and 2.5x.  Over the six
benchmarks the first BASIC had (calls, fib, loop, gcd, sieve, sort), 12.4 times HyForth's time and 3.5 times hylang's,
where the first BASIC (EhyBASIC, Microsoft's 2A, retired for this one) was 44 and 12.3 times.  (Before the numbers'
speed work, [NUMSPEED.md](plans/NUMSPEED.md), all twenty took 69,345 ms: 9.2 and 4.0 times.)

BASIC is nearest where a statement does much or a call is hylang's own cost too: `mapf` (1.2 times hylang's: its
`map` and `filter` make lists, BASIC calls a `FUNCTION` on integers), `fold` (2.2), and next to HyForth `digits`
(1.1: a number's text is the library's in both), `matrix` (2.2) and `hash` (2.9).  It's farthest where a step is
small: an empty `FOR` loop's pass is some 360 cycles (`loop`, 19 times HyForth's `DO LOOP`), a `FUNCTION`'s call
(`calls`, 27 times a `JSR`), a recursion's call deeper (`ack` 7.1 times hylang's), and `MID$`'s new string for
each character (`chars`, 18 times `C@`).  A call's frame (its arguments by reference, its mark, its locals' defaults)
is the most of the interpreter's own time now.

### And in its inline assembly

`sdcard/bench/benchasm.bas` has the twenty again in BASIC's inline assembly
([using/basic.md](../06-languages/hybasic.md)): the same algorithms, sizes and results, each benchmark's work a
routine in an `ASM` block that `CALL ASM` calls, in 16 bits (every value of these sizes fits), with recursion where the
others recurse (on the 6502's stack), a subroutine called where they call a function, a multiplication by shifts and
adds, and the arrays bytes in the blocks' `.bss`.  Each benchmark's reps are a loop of their own around its `CALL ASM`.
`sim/bench.js` runs it with the others, 50 reps each (`--asm-reps N`; `--no-asm` leaves it out), and the bench test
checks its results at the quick sizes.  One run of each (October 2026, the same run's HyForth and BASIC):

| Kind | Benchmark | Result | HyForth ms | BASIC ms | ASM ms | ASM/HyForth | BASIC/ASM |
| :--- | :-------- | -----: | ---------: | -------: | -----: | ----------: | --------: |
| calls | `calls` | 2000 | 65 | 1,755 | 35.9 | 0.55x | 49x |
| calls | `fib` | 987 | 182 | 2,690 | 41.6 | 0.23x | 65x |
| calls | `tak` | 36 | 201 | 1,570 | 25.1 | 0.12x | 63x |
| calls | `ack` | 168 | 116 | 1,855 | 13.1 | 0.11x | 142x |
| loops | `loop` | 4000 | 77 | 1,450 | 36.5 | 0.47x | 40x |
| loops | `while` | 6000 | 423 | 3,135 | 46.2 | 0.11x | 68x |
| loops | `dotimes` | 6000 | 214 | 1,935 | 55.7 | 0.26x | 35x |
| loops | `nested` | 1800 | 312 | 2,560 | 27.2 | 0.09x | 94x |
| arith | `gcd` | 880 | 353 | 2,070 | 22.1 | 0.06x | 94x |
| arith | `collatz` | 1457 | 291 | 1,595 | 21.0 | 0.07x | 76x |
| arith | `hash` | 4072 | 673 | 1,960 | 127.2 | 0.19x | 15x |
| bytes | `sieve` | 172 | 334 | 2,695 | 66.4 | 0.20x | 41x |
| bytes | `sort` | 407 | 484 | 4,865 | 25.1 | 0.05x | 194x |
| bytes | `matrix` | 1375 | 1,088 | 2,410 | 75.0 | 0.07x | 32x |
| bytes | `queens` | 40 | 1,308 | 10,730 | 54.1 | 0.04x | 198x |
| lists | `mapf` | 9880 | 208 | 1,205 | 31.0 | 0.15x | 39x |
| lists | `fold` | 964 | 716 | 2,775 | 61.1 | 0.09x | 45x |
| lists | `each` | 700 | 210 | 1,825 | 16.4 | 0.08x | 111x |
| text | `chars` | 7 | 204 | 3,625 | 13.6 | 0.07x | 267x |
| text | `digits` | 2890 | 2,143 | 2,375 | 355.6 | 0.17x | 7x |
| All | | | 9,602 | 55,080 | 1,150 | 0.12x | 61x |

The last row's ratios are the geometric means: the assembly takes 0.12 of HyForth's time (8.2 times as fast), 0.053 of
hylang's (19 times) and a 61st of BASIC's.  By kind, ASM/HyForth: calls 0.21x, loops 0.19x, arithmetic 0.095x, arrays
0.074x, lists 0.10x, text 0.11x; BASIC/ASM 73x, 55x, 48x, 84x, 58x and 42x.

It's nearest HyForth where HyForth's own code is nearly the machine's, a `JSR` for each word and some words inline:
`calls` (0.55: a call is a `JSR` in both), `loop` (0.47: a `DO LOOP`'s step against a 16-bit count), `dotimes` (0.26)
and `fib` (0.23).  It's farthest where a step is many words: `queens` (0.04), `sort` (0.05), `gcd` and `collatz` (0.06,
0.07).  Against BASIC it gains least where BASIC's time was the numbers library's, native already: `digits` (7 times:
`STR$`) and `hash` (15: its multiplication BASIC's own, the assembly's a loop of shifts and adds); most where BASIC does
much for each small step: `chars` (267 times: `MID$`'s string for each character), `queens` (198: three arrays' elements
found for each square, a call for each queen placed) and `sort` (194: an element found for each read and write).  A
`CALL ASM` itself takes some 1,500 cycles (0.41 ms: its arguments pushed and taken off the value stack, the statement's
way to the eighth bank), about 1% of the shortest of these, so a routine called often should do a few thousand cycles'
work for each call.
