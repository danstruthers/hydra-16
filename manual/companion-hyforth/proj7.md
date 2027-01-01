# Project 7. Faster, with Machine Code

> **THIS PROJECT:** Three lessons, after Labs 21, 24 and 25. Manual: sections 27.6, 31.1
> and 31.21. You need a Hydra. You'll write the slow part of a program in the processor's own
> language, as a HyForth word, and measure what that buys.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `fast.fs` is typed in and runs. You've answered questions 1 and 2 | ☐ |
| 2 | You've run the routine by hand, on paper, and answered questions 3 to 5. Two changes work | ☐ |
| 3 | Four changes work, each routine has been run by hand, and "Show it" is ticked | ☐ |

### Who does what

Write one routine each. A mistake in machine code can stop the whole Hydra, and only a reset brings it back. So write
and test on the web emulator, at the PC, where nobody else gets stopped. When a routine works there, copy it to the
Hydra to time it. While you time it, nobody at the other seat runs anything.

| The part | Owner | Tester | Works on |
|---|---|---|---|
| The race: both versions, timed three times each | | | |
| The number of laps, and where the count stops | | | |
| The row of stars, and the triangle | | | |
| The sum of 1 to *X*, and the biggest *X* it gets right | | | |

### The starting point

HyForth can have words written in assembly language. Between `code` and `end-code`, each line is an instruction for the
processor. The new word is used like any other. This program counts to ten thousand, ten times over, once in HyForth and once
in machine code. In your own directory, type it into `fast.fs`, and run it with `forth fast.fs`:

<!-- listing samples/forth/fast.fs -->

```text
\ fast.fs - the same job in HyForth and in machine code: count to 10,000, ten times
lib hydra  lib asm
10 constant laps
variable result
variable old-x

: count-up ( -- ) 0  10000 0 do 1+ loop  result ! ;

code count-fast ( -- )
        stx {old-x}     ; HyForth needs X, so put it aside
        ldx #0          ; X and Y together: a 16-bit count
        ldy #0
again:  inx             ; Add 1 to the low byte ...
        bne skip
        iny             ; ... and when it goes round to 0, to the high byte
skip:   cpx #$10        ; 10,000 is $2710: stop when X is $10 and Y is $27
        bne again
        cpy #$27
        bne again
        stx {result}    ; The low byte of the answer ...
        sty {result}+1  ; ... and the high byte
        ldx {old-x}
        end-code

: race ( xt -- )                \ Run a word ten times, and time it
  sys-ticks swap
  laps 0 do dup execute loop drop
  sys-ticks swap -
  ." counted to " result @ .  ." in " 5 * . ." thousandths of a second" cr ;

.( HyForth ) ' count-up race
.( Machine code ) ' count-fast race
```

In the curly brackets, `{result}` is the address of the variable `result`. Inside `code`, a comment starts with `;`, as it does
in every assembly language program.

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/forth/fast.fs
-->

```session
0:/bob> forth fast.fs
HyForth counted to 10000 in 560 thousandths of a second
Machine code counted to 10000 in 150 thousandths of a second
```

All these times were measured at the Hydra's full speed, 7.16 MHz. Yours may be a little different. So compare how
many times faster one is than the other, not the times themselves.

### Understand it first

1. ✎ How many times faster is the machine code, on your Hydra?

<div class="write"></div>

2. ✎ The 65C02's registers hold 8 bits, and 10,000 doesn't fit in 8 bits. How does the routine count that high?
   What are X and Y, together?

<div class="write l2"></div>

3. ✎ Run the routine by hand for its first three times round. When does `iny` first happen?

<div class="write l2"></div>

4. ✎ Why is $2710 the number to stop at? How does the routine test for it? Why does it check X *and* Y?

<div class="write l2"></div>

5. ✎ The routine puts X aside at the start, and gets it back at the end. Why? What do you think would happen without that?
   Where does it leave its answer, and in which order do the two bytes go?

<div class="write l2"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Change |
|---|---|
| ☐ | Count 50 laps in both, and then 1 lap. Predict all four times first. For 1 lap, would anybody notice the difference? |
| ☐ | Count to a number other than 10,000. Which three lines must change? |
| ☐ | Write a `code` word ( *n* -- ) that prints a row of *n* stars, and then a new line, which is character 10. Put the line `PUTC = $F950` first, and then `jsr PUTC` prints the character in A. Use your word from HyForth to draw a triangle. `PUTC` keeps X but not Y or A. Section 31.1 has a loop that prints a row |
| ☐ | Write a `code` word ( *n* -- *sum* ) that adds up the numbers 1 to *n* in A. The top of the stack is at `$22,x`, and its high byte at `$42,x`. Check it against a `do` loop, for *n* = 10 |
| ☐ | Find the biggest *n* that word gets right. What goes wrong after that, and which flag would tell you? |
| ☐ | My own idea: |

✎ Write one of your routines here, with a comment on every line.

<div class="write l8"></div>

> **CHALLENGE:** ★ Machine code is faster than HyForth at this job. But the HyForth loop took seconds to *write*,
> and the routine took much longer. For each of these, say which you'd use, and why:
>
> * a loop that runs once when a program starts;
> * a loop that draws every dot of a picture;
> * a program you'll run once and throw away.

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Every routine has been run by hand, on paper, for a small case |
| ☐ | Both versions give the same answer, and you've timed them |
| ☐ | You can say what each register is used for in your routine |

✎ What was the hardest bug, and how did you find it?

<div class="write l4"></div>

<p class="fields">Seen running by <span></span> Date <span class="short"></span></p>

### How it's marked

"How Projects Work", at the start of the projects, has the four rows in full. In each column, circle the number that
you think fits.

| It works (the team) | Your own part | It can be read | You can explain it |
|---|---|---|---|
| 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 |
