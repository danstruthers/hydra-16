# Project 7. Faster, with Machine Code

> **THIS PROJECT:** Three lessons, after Labs 21, 24 and 25. Manual: sections 27.6, 31.1
> and 31.13. You need a Hydra. You'll write the slow part of a program in the processor's own
> language, run it from hylang, and measure what that buys.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `fast.s` and `fast.hl` are typed in and run. You've answered questions 1 and 2 | ☐ |
| 2 | You've run the routine by hand, on paper, and answered questions 3 to 5. Two changes work | ☐ |
| 3 | Four changes work, each routine has been run by hand, and "Show it" is ticked | ☐ |

### Who does what

Write one routine each. A mistake in machine code can stop the whole Hydra, and only a reset brings it back. So write
and test on the web emulator, at the PC, where nobody else gets stopped. When a routine works there, copy it to the
Hydra to time it. While you time it, nobody at the other seat runs anything.

| The part | Owner | Tester | Works on |
|---|---|---|---|
| The race: both versions, timed three times each | | | |
| The number of laps, passed into the routine | | | |
| The row of stars, and the triangle | | | |
| The sum of 1 to *X*, and the biggest *X* it gets right | | | |

### The starting point

A hylang program can run a program in machine code, give it some bytes, and read the bytes that it sends back. So the
slow part can be a small program of its own. This one counts to ten thousand, ten times over. Type it into `fast.s`, in
your own directory, and assemble it with `as fast.s`:

<!-- listing samples/hylang/fast.s -->

```text
; fast.s - count to 10,000 in machine code, ten times, and send the answer back
.include "hydra.inc"
.include "hyx2.inc"

        HYX2_PROGRAM "fast", main

LAPS = 10

.code
main:   lda #LAPS
        sta laps
lap:    jsr count       ; Count to 10,000 ...
        dec laps
        bne lap         ; ... again, until there are no laps left
        phy             ; Put Y aside, because PUTC can change it
        txa
        jsr PUTC        ; Send the low byte of the answer ...
        pla
        jsr PUTC        ; ... and then the high byte
        rts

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

.bss
laps:   .res 1          ; How many laps are left
```

The hylang program does the same job twice, once in hylang and once by running `fast`. Type it into `fast.hl`:

<!-- listing samples/hylang/fast.hl -->

```text
; fast.hl - the same job in hylang and in machine code: count to 10,000, ten times
(def {laps} 10)
(fun {seconds from} {to-fixed (- (clock) from) 2})

; Run a program. It's given a list of bytes, and gives a list of bytes back
(fun {call program bytes} {do
  =(text (sh-out program (str-join (map code-char bytes) "")))
  (map char-code (str-chars text))})

(fun {count-to n} {do =(c 0) (while (< c n) (set! {c} (+ c 1))) c})

(def {from} (clock))
(def {c} 0)
(dotimes {k laps} (set! {c} (count-to 10000)))
(print "hylang counted to" c "in" (seconds from) "seconds")

(def {from} (clock))
(def {xy} (call "./fast" {}))
(def {c} (+ (* (snd xy) 256) (fst xy)))
(print "Machine code counted to" c "in" (seconds from) "seconds")
```

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/hylang/fast.s
!file samples/hylang/fast.hl
as fast.s
-->

```session
0:/bob> hylang fast.hl
hylang counted to 10000 in 2.94 seconds
Machine code counted to 10000 in 0.24 seconds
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

5. ✎ `fast` sends two bytes back. Which one is first? What list does `(call "./fast" {})` give, and how does the line
   after it turn the list back into one number?

<div class="write l2"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Change |
|---|---|
| ☐ | Count 50 laps in both. Predict both times first. Then count one lap. How much of the machine code's time goes on starting the program? |
| ☐ | Pass the number of laps *into* the program. `(call "./fast" {20})` gives it one byte, and `jsr GETC` reads that byte into A |
| ☐ | Write a program that's given a byte, and prints that many stars. Use it from hylang to draw a triangle. Section 31.1 has a loop that prints a row |
| ☐ | Write a program that's given a byte, X, and adds up the numbers 1 to X in A. It sends A back. Check it against `(sum (range 1 11))`, for X = 10 |
| ☐ | Find the biggest X that program gets right. What goes wrong after that, and which flag would tell you? |
| ☐ | hylang can make machine code for you (section 24.17). Write `(use "native")`, change `fun` to `native` in `count-to`, and take the braces off `c` in the `set!`. Predict where its time will come, between the other two |
| ☐ | My own idea: |

✎ Write one of your routines here, with a comment on every line.

<div class="write l8"></div>

> **CHALLENGE:** ★ Machine code is far faster than hylang at this job. But the hylang loop took seconds to *write*,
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
