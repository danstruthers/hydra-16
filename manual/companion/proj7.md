# Project 7. Faster, with Machine Code

> **THIS PROJECT:** Three lessons, after Labs 24 and 25, and Lab 21 (HyBASIC) or Lab 17 (HyForth). Manual: sections
> 25.6, 28.17, 28.20 and 28.21. You need a Hydra. You'll write the slow part of a program in the processor's own
> language, and measure what that buys.

<p class="fields">Name <span></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `fast.bas`, or `count.s` and `fast.fs`, are typed in and run. You've answered questions 1 and 2, and read "How it's marked" at the end | ☐ |
| 2 | You've run the routine by hand, on paper, and answered questions 3 to 5. Two changes work | ☐ |
| 3 | Four changes work, each routine has been run by hand, and "Show it" is ticked | ☐ |

Keep your work in `/sd/0/work`, or in your own directory if you share a Hydra. End each lesson with Card 10's steps. On
the web emulator, that's **Save card**, and **Load…** next time (section 2.1). Missed a lesson? Your files are where
you left them. Carry on from the first milestone you haven't ticked.

### The starting point

There are two ways in. Take the HyBASIC route if you've done Lab 21, or the HyForth route if you've done Lab 17.
Both race the same routine, and the questions after them fit both.

**The HyBASIC route.** A HyBASIC program can hold assembly language between `ASM` and `END ASM`, as section 28.20
shows. This program counts to ten thousand twice, once in HyBASIC and once in machine code. Type it into
`/sd/0/work/fast.bas`.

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
HyBASIC counted to 10000 in 0.685 seconds
Machine code counted to 10000 in 0.025 seconds
```

**The HyForth route.** HyForth can't hold assembly language. But it can load machine code from a file, and call it
with `sys`, as section 28.21 shows. So the routine goes in a file of its own. Type it into `/sd/0/work/count.s`:

<!-- listing samples/count.s -->

```text
; count.s - count to 10,000 in X (the low byte) and Y (the high byte).
; as -b count.s makes count: the routine's bytes alone, for HyForth to load
count:  ldx #0
        ldy #0
again:  inx             ; Add 1 to the low byte ...
        bne skip
        iny             ; ... and when it goes round to 0, to the high byte
skip:   cpx #$10        ; 10,000 is $2710: stop when X is $10 and Y is $27
        bne again
        cpy #$27
        bne again
        rts
```

Then type this into `/sd/0/work/fast.fs`. It reads the routine's bytes into memory, and races them against a
HyForth loop:

<!-- listing samples/fast.fs -->

```text
\ fast.fs - the same job in HyForth and in machine code: count to 10,000.
\ It loads the routine from the file count, which as -b count.s makes
lib hydra

create code 32 allot                    \ Room for the routine's bytes
: load-code ( -- )
  s" count" r/o open-file throw >r
  code 32 r@ read-file throw drop  r> close-file throw ;

: count-up ( n -- count ) 0 swap 0 do 1+ loop ;

: forth-race ( -- )
  sys-ticks  10000 count-up
  ." HyForth counted to " .  ." in " sys-ticks swap - . ." ticks" cr ;

: code-race ( -- )
  sys-ticks  code 0 0 0 sys             \ ( ticks a x y p )
  drop 256 * +  nip                     \ ( ticks count ): X and Y made one
  ." Machine code counted to " .  ." in " sys-ticks swap - . ." ticks" cr ;

load-code  forth-race  code-race
```

Go to `/sd/0/work`, because `fast.fs` looks for `count` in the directory you're in. `as -b` makes `count`. It
holds only the routine's bytes, with no header, as section 28.17 explains. HyForth measures time in **ticks**, and
there are 200 in a second.

<!-- session
mkdir /sd/0/work
cd /sd/0/work
!file samples/count.s
!file samples/fast.fs
-->

```session
0:/work> as -b count.s
0:/work> forth fast.fs
HyForth counted to 10000 in 20 ticks
Machine code counted to 10000 in 4 ticks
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

5. ✎ On the HyBASIC route: what does `RREG A, X, Y, P` do? How does the line after it turn X and Y back into one
   number? On the HyForth route: what's on the stack after `sys`? What does `drop 256 * +  nip` do to it?

<div class="write l2"></div>

### Make it yours

Make at least four of these changes, and tick each one when it works. For the top mark, one of the four should be
an idea of your own. Write it in the last row.

| ☐ | Change |
|---|---|
| ☐ | Count to 30,000 in both. Predict both times first. Why not 50,000 in HyForth? Section 19.3 has a clue |
| ☐ | Pass the number to count to *into* the routine. `CALL ASM count, 0, LOW, HIGH` puts values in X and Y, and so does `code 0 low high sys`. In HyForth the routine has nowhere to keep the number, so count *down* from it to 0 instead |
| ☐ | Write a routine that prints a row of *X* stars, and use it to draw a triangle. Section 28.20 has one |
| ☐ | Write a routine that adds up the numbers 1 to *X* in A, and check it against HyBASIC or HyForth for X = 10 |
| ☐ | Find the biggest X that routine gets right. What goes wrong after that, and which flag would tell you? |
| ☐ | My own idea: |

✎ Write one of your routines here, with a comment on every line.

<div class="write l8"></div>

> **CHALLENGE:** ★ In the race in section 25.6, HyForth took about a tenth of a second for this job, and machine
> code is faster still. But the HyBASIC loop took seconds to *write*, and the routine took much longer. For each of
> these, say which you'd use, and why:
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

Your teacher marks a project on these four rows. In each row, circle the box that you think fits your project.

| | 4 | 3 | 2 | 1 |
|---|---|---|---|---|
| **It works** | It does everything you planned, and copes with mistakes and silly input | It does what you planned, when it's used in the normal way | It runs, but with faults | It doesn't run, or it's still the starting listing |
| **It's yours** | Four or more changes, and at least one is your own idea | The changes you chose from the list | One or two small changes | No changes yet |
| **It can be read** | Clear names, comments that say *why*, and a tidy layout. It's built from small pieces, each one tested | A classmate could follow it | It's hard to follow | No comments, and all one lump |
| **You can explain it** | You can explain any line, and say what you'd do differently next time | You can explain how it works overall | You can say what it does, but not how | You can't explain it yet |
