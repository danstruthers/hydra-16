# Chapter 33. The Debugger

A **bug** is a mistake in a program, and **debugging** is finding it. The hardest part is usually seeing what the
program is really doing, rather than what you meant it to do. A **debugger** shows you. It runs a program an
instruction at a time, or up to a place you choose. On the way, it lets you look at the program's registers and
memory, and change them. The Hydra's debugger is `db`.

> **IN THIS CHAPTER:** You'll run a program an instruction at a time, set breakpoints, look at its registers and
> memory and change them, and hunt down a real bug. **You need:** Chapters 30 and 31, because this chapter uses their
> programs `stars` and `show`.

```text
db program [arg ...]
db -p task
```

`db program` starts the program, with any arguments you give it, in a task of its own. The program is stopped at its
first instruction. `db` looks for a name with no `/` in it in `/bin`, so for a program in this directory, type
`./name`. `db -p task` stops a task that's already running, wherever it is, and debugs that.

## 33.1 The commands

`db` shows the registers, then waits at its prompt, `db>`, for a command:

| Command | What it does |
|---|---|
| `r` | Show the registers, and the next instruction |
| `s` [*n*] | **Step**: run one instruction, or *n*. A `jsr` steps into the subroutine |
| `n` [*n*] | **Next**: the same, but a `jsr` runs the whole subroutine as one step |
| `c` | **Continue**: run until a breakpoint, a `BRK`, the program's end, or <kbd>CTRL</kbd>-<kbd>C</kbd> |
| `u` *addr* | **Until**: step, as `n` does, until the program reaches *addr* |
| `b` [*addr*] | Set a **breakpoint** at *addr*. With no *addr*, list the breakpoints |
| `x` [*addr*] | Clear the breakpoint at *addr*. With no *addr*, clear them all |
| `d` [*addr*] [*n*] | **Disassemble** *n* instructions (12 if you don't say) from *addr*. Without *addr*, start at the program counter, or where the last `d` ended |
| `m` [*addr*] [*n*] | Show *n* bytes of **memory** (64 if you don't say) from *addr*, in hex and as characters |
| `w` *addr* *byte* ... | **Write** bytes, in hex, into memory from *addr* |
| `l` *file* | Load names from a labels file, or from `hydra.inc` |
| `q` | **Quit**. A program that `db` started is ended, but a task it stopped with `-p` runs on |

Any other line shows a short list of the commands.

An **address** is a number in hex, with or without a `$` in front, or a name from a labels file. You can add `+` or
`-` and a distance in hex after it. So `0842`, `$0842`, `line` and `main+9` are all addresses. A count, *n*, is in
decimal.

## 33.2 Starting

This chapter debugs Chapter 31's `stars`. Assemble it with `-l`, so that there's a labels file, and start it in
`db`:

<!-- session
cd /ram
!file samples/stars.s
-->

```session
/ram> as -l stars.s
/ram> db ./stars
task 4
PC=0830 A=30 X=03 Y=00 S=FD P=nv--dizc W=1 U=0 RAM=00 ROM=00
0830  A9 01     lda #$01
db> l /lib/as/hydra.inc
120 symbols
db> l stars.lbl
4 symbols
```

`stars` is running in task 4, stopped before its first instruction. The line of registers shows:

| Part | What it is |
|---|---|
| `PC=0830` | The program counter. The next instruction is at $0830 |
| `A=30 X=03 Y=00` | The registers A, X and Y |
| `S=FD` | The stack pointer |
| `P=nv--dizc` | The flags. A capital letter is a flag that's 1, and a small one a flag that's 0 (section 30.3) |
| `W=1 U=0` | The Hydra's W and U registers, as the task sees them. W is 1 while a program's own code runs (section 9.2) |
| `RAM=00 ROM=00` | The task's RAM bank and ROM bank registers ($00 and $01) |

Under it is the next instruction: its address, its bytes, and what it is.

`l` loads names. `/lib/as/hydra.inc` has the names of the system calls and the call registers. `stars.lbl` has the
program's own labels. With both, `db` can write `jsr PUTC` and `sta row` instead of `jsr $F950` and `sta $22`.

## 33.3 Looking at the program

`d` disassembles. Here is all of `stars`:

<!-- session
cd /ram
!file samples/stars.s
as -l stars.s
db ./stars
l /lib/as/hydra.inc
l stars.lbl
-->

```session
db> d main 19
0830  A9 01     lda #$01                 ; main
0832  85 22     sta row                  ; main+2
0834  A5 22     lda row                  ; main+4
0836  20 42 08  jsr line                 ; main+6
0839  E6 22     inc row                  ; main+9
083B  A5 22     lda row                  ; main+B
083D  C9 06     cmp #$06                 ; main+D
083F  D0 F3     bne main+4               ; main+F
0841  60        rts                      ; main+11
0842  85 23     sta count                ; line
0844  A9 2A     lda #$2A                 ; line+2
0846  20 50 F9  jsr PUTC                 ; line+4
0849  C6 23     dec count                ; line+7
084B  D0 F7     bne line+2               ; line+9
084D  A9 0A     lda #$0A                 ; line+B
084F  20 50 F9  jsr PUTC                 ; line+D
0852  60        rts                      ; line+10
0853  EE 9D 4E  inc $4E9D                ; line+11
0856  EB        .byte $EB                ; line+14
```

After each instruction, `db` says where it is, by the nearest label before it. The last two lines aren't code. `d`
doesn't know where the program ends, and the bytes after the last `rts` are whatever was in memory.

## 33.4 Stepping

`s` runs one instruction, and shows the registers after it:

<!-- session
cd /ram
!file samples/stars.s
as -l stars.s
db ./stars
l /lib/as/hydra.inc
l stars.lbl
-->

```session
db> s
PC=0832 A=01 X=03 Y=00 S=FD P=nv--dizc W=1 U=0 RAM=00 ROM=00
0832  85 22     sta row                  ; main+2
db> s
PC=0834 A=01 X=03 Y=00 S=FD P=nv--dizc W=1 U=0 RAM=00 ROM=00
0834  A5 22     lda row                  ; main+4
db> m row 2
0022  01 AE                    ..
db> s 3
0836  20 42 08  jsr line                 ; main+6
0842  85 23     sta count                ; line
PC=0844 A=01 X=03 Y=00 S=FB P=nv--dizc W=1 U=0 RAM=00 ROM=00
0844  A9 2A     lda #$2A                 ; line+2
```

* The first `s` ran `lda #$01`, so A is 1. The second ran `sta row`.
* `m row 2` shows 2 bytes of memory from `row`. `row` is 1, as it should be. `count` is $03, which is whatever was
  left in that byte, since the program hasn't set it yet.
* `s 3` ran three instructions, showing each one as it went: `lda row`, the `jsr`, and `sta count` inside `line`.
  S went from $FD to $FB, because the `jsr` pushed its return address, two bytes, on the stack.

## 33.5 Breakpoints

Stepping through a whole program would take forever. A **breakpoint** stops the program when it gets to a place:

<!-- session
cd /ram
!file samples/stars.s
as -l stars.s
db ./stars
l /lib/as/hydra.inc
l stars.lbl
s
s
s 3
-->

```session
db> b line
db> b
1 0842  85 23     sta count                ; line
db> c
*
breakpoint 1
PC=0842 A=02 X=03 Y=00 S=FB P=nv--dizc W=1 U=0 RAM=00 ROM=00
0842  85 23     sta count                ; line
```

`b line` set a breakpoint at `line`, and `b` alone listed it. `c` let the program run. It finished the first row,
printing its star, and stopped when it called `line` again, for the second row. A is 2, the number of stars for this
row.

You can have 16 breakpoints, but only in RAM. `db` makes a breakpoint by putting a `BRK` instruction in the program
while it runs, and taking it out again when the program stops. It can't do that in ROM.

## 33.6 Until, and next

`u` runs the program, a step at a time, until it reaches an address. `u main+9` runs to the instruction after
`jsr line`, which finishes this call of `line`:

<!-- session
cd /ram
!file samples/stars.s
as -l stars.s
db ./stars
l /lib/as/hydra.inc
l stars.lbl
s
s
s 3
b line
c
-->

```session
db> u main+9
**
PC=0839 A=0A X=03 Y=00 S=FD P=nv--dizc W=1 U=0 RAM=00 ROM=00
0839  E6 22     inc row                  ; main+9
db> x
db> n 4
083B  A5 22     lda row                  ; main+B
083D  C9 06     cmp #$06                 ; main+D
083F  D0 F3     bne main+4               ; main+F
PC=0834 A=03 X=03 Y=00 S=FD P=Nv--dizc W=1 U=0 RAM=00 ROM=00
0834  A5 22     lda row                  ; main+4
db> n 2
0836  20 42 08  jsr line                 ; main+6
***
PC=0839 A=0A X=03 Y=00 S=FD P=nv--dizc W=1 U=0 RAM=00 ROM=00
0839  E6 22     inc row                  ; main+9
```

* `u main+9` printed the second row's two stars, and stopped back in `main`. A is $0A, the code of the new line that
  `line` printed last.
* `x` cleared the breakpoint.
* `n 4` stepped four times: `inc row`, `lda row`, `cmp #$06` and `bne main+4`, which went back to `main+4`. Look at
  the flags. `cmp` compared 3 with 6, and 3 - 6 is negative, so N is 1. C is 0, because 3 is less than 6.
* `n 2` stepped over `lda row`, and then over the whole `jsr line` as one step. It printed the third row, and stopped
  after it. `s` would have gone into `line`.

`s` and `n` both run a system call whole, because HydraOS's own code can't be stepped. A system call is a `jsr` to
HydraOS's jump table.

`u` steps as `n` does. So it only stops at an address in the same subroutine, or in one it returns to. From `main`,
`u line` would run straight past, because `n` runs `line` whole.

## 33.7 Changing the program

`w` writes bytes into the program's memory while it's stopped. The star is the operand of `lda #$2A`, the byte at
$0845. Write $23, the code of `#`, there, and let the program run on:

<!-- session
cd /ram
!file samples/stars.s
as -l stars.s
db ./stars
l /lib/as/hydra.inc
l stars.lbl
s
s
s 3
b line
c
u main+9
x
n 4
n 2
-->

```session
db> w 0845 23
db> c
####
#####
task 4 ended: code 0
```

The last two rows are made of `#`. The program ended, and so did `db`. The change was only in memory, so the file
`stars` is just as it was. When you've found a fix this way, put it in the source, and assemble it again. `db` can
change memory, but not the registers.

## 33.8 Finding a bug

Here's a real bug. Chapter 31's `show` was first written without its `pha` and `pla`. That first version is
`show1.s`, and section 33.12 shows how to make it. It worked, except when the file wasn't there:

<!-- session
cd /ram
!file samples/show1.s
-->

```session
/ram> as -l show1.s
/ram> ./show1 nothing
show: bad address
```

That's wrong. The file isn't there, so it should say `not found`. The message comes from `ERRSTR`, at `@fail`. So
stop the program there, and look at what it gives `ERRSTR`:

<!-- session
cd /ram
!file samples/show1.s
as -l show1.s
-->

```session
/ram> db ./show1 nothing
task 4
PC=0830 A=30 X=03 Y=20 S=FD P=nv--dizc W=1 U=0 RAM=00 ROM=00
0830  B2 02     lda ($02)
db> l /lib/as/hydra.inc
120 symbols
db> l show1.lbl
4 symbols
db> d main+29 3
0859  A9 00     lda #$00                 ; main+29
085B  20 C0 F8  jsr OPEN                 ; main+2B
085E  B0 38     bcs main+68              ; main+2E
db> b main+68
db> c
breakpoint 1
PC=0898 A=20 X=24 Y=04 S=FD P=nv--dizC W=1 U=0 RAM=00 ROM=00
0898  A9 D1     lda #$D1                 ; main+68
db> s 4
089A  85 02     sta r0                   ; main+6A
089C  A9 09     lda #$09                 ; main+6C
089E  85 03     sta r0+1                 ; main+6E
PC=08A0 A=09 X=24 Y=04 S=FD P=nv--dizC W=1 U=0 RAM=00 ROM=00
08A0  20 03 F8  jsr ERRSTR               ; main+70
db> q
```

* `d main+29 3` found the `OPEN`. If it fails, `bcs main+68` goes to `@fail`. A cheap local label isn't in the
  labels file, so `db` names it by how far it is from `main`.
* `b main+68` and `c` stopped the program there. C is 1, because `OPEN` failed, and A is $20. Appendix G says that's
  `not found`. Right so far.
* `s 4` stepped through the four instructions of `LDR r0, msg`. Now, just before `jsr ERRSTR`, A is $09. `LDR`'s
  `lda #>msg` put the high byte of the address of `msg` in A. And $09 is `bad address`. Found it!

The fix keeps A safe on the stack while `LDR` works, with `pha` before it and `pla` after, as `show.s` has. Most
bugs are like this one. Something changed that you didn't expect to change, and the debugger shows you exactly
where.

## 33.9 Stopping a running program

`c` runs until something stops the program. If nothing ever does, <kbd>CTRL</kbd>-<kbd>C</kbd> will. The program runs
in a note group of its own, so the note goes to `db` and not to the program. Then `db` stops the program wherever it
is. The `tick` sample prints a dot a second, for ever:

<!-- session-script
!line db /sd/0/sample/tick
!line c
!wait 30
!raw ^C
!quiet
!line q
-->

```session
0:/> db /sd/0/sample/tick
task 4
PC=0830 A=30 X=03 Y=02 S=FD P=nv--dizc W=1 U=0 RAM=00 ROM=00
0830  9C 95 08  stz $0895
db> c
........PC=F672 A=06 X=1B Y=04 S=FA P=nv--dIzc W=1 U=0 RAM=00 ROM=00 (in a call: its state 6)
F672  24 A2     bit $A2
db> q

0:/>
```

After eight dots, <kbd>CTRL</kbd>-<kbd>C</kbd> stopped it. `(in a call: its state 6)` means it was inside a system
call, `SLEEP`, and state 6 is sleeping. The PC, $F672, is in HydraOS's kernel. You can't step there, but `c` runs
the program on, and `q` ends it.

<kbd>CTRL</kbd>-<kbd>C</kbd> also stops an `n` or a `u` that's taking too long. So does a breakpoint inside a
subroutine that `n` is running. If the program stops in a subroutine of its own, carry on from there as you like,
with `s`, `n` or `c`. If it stops inside a system call that you were stepping over, `s` or `n` lets the call finish
and stops after it, and `c` runs on.

## 33.10 Debugging a running task

`db -p` stops a task that's already running, so you can look at it. Here a `sleep` runs in the background, and
`ps` gives its task number, 3:

<!-- session
-->

```session
0:/> sleep 100 &
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         18.5     0  kernel
   1  ready   -          0.2     1  forth
   2  event   -          0.2     2  forth
   3  sleep    1         0.0     3  sleep
  10  sleep   -          0.3    10  cons
  11  event   -          0.1    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.6    15  storage
0:/> db -p 3
task 3
PC=F672 A=06 X=5E Y=03 S=F9 P=nv--dIzc W=1 U=0 RAM=00 ROM=04 (in a call: its state 6)
F672  24 A2     bit $A2
db> q
```

`q` lets a task that `db` stopped run on, as if nothing had happened.

> **CAUTION:** Use the number that your own `ps` shows for `sleep`. Here, task 2 is the shell on the Vera X's screen.
> `db -p 2` would stop that shell, and nobody could type there until you typed `q`.

## 33.11 How db works

`db` uses the files in `/proc` (section 19.8):

* `/proc/3/ctl` takes the commands `stop`, `start`, `step`, `next`, `break` and `nobreak`. It also takes `kill`,
  which `q` uses.
* `/proc/3/mem` is the memory of task 3, which `db` reads and writes like a file.

While a task is being debugged, its `BRK` instructions stop it instead of ending it, and that's how breakpoints work.
HydraOS keeps a stopped task's registers where `db` can read them.

So `db` is an ordinary program with no special powers. It uses only files and system calls that any program can use.
That's the Plan 9 way of doing things, which HydraOS follows (Chapter 11).

## 33.12 Making show1.s

`show1.s` is `show.s` (section 31.14) with three small changes, so you don't need to type it all again. Copy
`show.s` to `show1.s`, and open the copy in `edit`:

1. In the first line's comment, and in the `HYX2_PROGRAM` line, change `show` to `show1`:

```text
; show1 file - show.s, as it was first written (it has a mistake)
```

```text
            HYX2_PROGRAM "show1", main
```

2. Near the end, find the three lines that start at `@fail`:

```text
@fail:      pha                 ; The error's text (LDR changes .A: kept)
            LDR r0, msg
            pla
```

and make them one line, without the `pha` and the `pla`:

```text
@fail:      LDR r0, msg         ; The error's text
```

That missing pair is the bug that section 33.8 hunts down.
