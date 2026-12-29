# Project 7. Faster, with Machine Code

> **THIS PROJECT:** Three lessons, after Labs 21, 24 and 25. Manual: sections 27.6 and
> 30.20. You need a Hydra. You'll write the slow part of a program in the processor's own
> language, and measure what that buys.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `fast.bas` is typed in and runs. You've answered questions 1 and 2 | ☐ |
| 2 | You've run the routine by hand, on paper, and answered questions 3 to 5. Two changes work | ☐ |
| 3 | Four changes work, each routine has been run by hand, and "Show it" is ticked | ☐ |

### Who does what

Write one routine each. A mistake in machine code can stop the whole Hydra, and only a reset brings it back. So write
and test on the web emulator, at the PC, where nobody else gets stopped. When a routine works there, copy it to the
Hydra to time it. While you time it, nobody at the other seat runs anything.

| The part | Owner | Tester | Works on |
|---|---|---|---|
| The race: both versions, timed three times each | | | |
| The number to count to, passed into the routine | | | |
| The row of stars, and the triangle | | | |
| The sum of 1 to *X*, and the biggest *X* it gets right | | | |

### The starting point

A HyBASIC program can hold assembly language between `ASM` and `END ASM`, as section 30.20
shows. This program counts to ten thousand twice, once in HyBASIC and once in machine code. Type it into
`fast.bas`, in your own directory.

<!-- listing samples/fast.bas -->

```text
' fast.bas - the same job in HyBASIC and in machine code: count to 10,000
T = TIMER
C = 0
FOR I = 1 TO 10000 : C = C + 1 : NEXT
PRINT "HyBASIC counted to"; C; "in"; TIMER - T; "seconds"

ASM
count:  ldx #0          ; X and Y together: a 16-bit count
        ldy #0
again:  inx             ; Add 1 to the low byte ...
        bne skip
        iny             ; ... and when it goes round to 0, to the high byte
skip:   cpx #$10        ; 10,000 is $2710: stop when X is $10 and Y is $27
        bne again
        cpy #$27
        bne again
        rts
END ASM

T = TIMER
CALL ASM count
RREG A, X, Y, P
PRINT "Machine code counted to"; Y * 256 + X; "in"; TIMER - T; "seconds"
```

<!-- session
cd /ram
!file samples/fast.bas
-->

```session
/ram> basic fast.bas
HyBASIC counted to 10000 in 0.69 seconds
Machine code counted to 10000 in 0.025 seconds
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

5. ✎ What does `RREG A, X, Y, P` do? How does the line after it turn X and Y back into one number?

<div class="write l2"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Change |
|---|---|
| ☐ | Count to 30,000 in both. Predict both times first. What's the most that X and Y can count to? |
| ☐ | Pass the number to count to *into* the routine. `CALL ASM count, 0, LOW, HIGH` puts values in X and Y. Then count *down* from it to 0 |
| ☐ | Write a routine that prints a row of *X* stars, and use it to draw a triangle. Section 30.20 has one |
| ☐ | Write a routine that adds up the numbers 1 to *X* in A, and check it against HyBASIC for X = 10 |
| ☐ | Find the biggest X that routine gets right. What goes wrong after that, and which flag would tell you? |
| ☐ | My own idea: |

✎ Write one of your routines here, with a comment on every line.

<div class="write l8"></div>

> **CHALLENGE:** ★ Machine code is far faster than HyBASIC at this job. But the HyBASIC loop took seconds to *write*,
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
