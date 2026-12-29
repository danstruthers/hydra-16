# Lab 24. The 65C02, on Paper

> **THIS LAB:** One lesson, and a second for the extra steps, after Labs 1 and 15. Manual: Chapter 27. You need a
> pencil, the manual, and Appendix D. You don't need a Hydra. In this lab, *you* are the processor.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** This lab is on paper. In step 3, *be* the processor. One of you is A, one is X, and one is the flag
> Z. Each holds a slip of paper with a number on it. The fourth is the PC, and reads out each instruction. Change
> places for step 4. In a team of three, the PC looks after Z too.

> **BY THE END** of this lab, you can:
>
> * name the 65C02's registers, and say what each one is for;
> * add two bytes in hex, with the carry;
> * follow a short program by hand, flags and all.
>
> **Words to know:** A **register** is a place inside the processor that holds one number while it works. A
> **flag** is one bit that remembers something about the last result, such as whether it was zero. The **carry**
> is the "one to carry" when a sum is too big for a byte.

### Do

1. ✎ Fill in the table of the 65C02's registers. Section 27.3 describes them.

| Register | How many bits | What it's for |
|---|---|---|
| A | | |
| X | | |
| Y | | |
| S | | |
| PC | | |
| P | | |

2. Now do some hex arithmetic the way the processor does it, in one byte, with a carry. ✎ Work these out.

| The sum | The byte left in A | The carry (0 or 1) |
|---|---|---|
| $10 + $20 | | |
| $0F + $01 | | |
| $80 + $80 | | |
| $FF + $01 | | |
| $F0 + $20 | | |

3. Run this program in your head. After each instruction, write what A and X hold, and the Z flag. Z is 1 if the
   instruction's result was zero.

| The instruction | A | X | Z | What it did |
|---|---|---|---|---|
| `lda #$03` | | | | |
| `tax` | | | | |
| `clc` | | | | |
| `adc #$04` | | | | |
| `dex` | | | | |
| `dex` | | | | |
| `dex` | | | | |

4. This one has a loop. ✎ First, guess: what will be in A when it reaches `rts`? Then run it by hand until it gets
   there. How many times does it go round? What's in A at the end?

```text
        lda #$00
        ldx #$04
loop:   clc
        adc #$05
        dex
        bne loop
        rts
```

<div class="write l2"></div>

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, start at step 5.

5. ✎ What does that program work out? Change it so that it works out 7 × 6.

<div class="write"></div>

6. Each instruction has an **addressing mode**. That's its way of saying which byte it means, and section 27.6
   explains them. ✎ Name the mode of each instruction, and say where the byte comes from.

| The instruction | Its addressing mode | The byte it loads is |
|---|---|---|
| `lda #$41` | | |
| `lda $22` | | |
| `lda $1234` | | |
| `lda $1234,x` | | |
| `lda ($22),y` | | |

7. Be the assembler. Use Appendix D to turn these three instructions into bytes, in hex.

| The instruction | Its bytes |
|---|---|
| `lda #$41` | |
| `sta $22` | |
| `rts` | |

### Questions

1. ✎ What's the difference between machine code and assembly language?

<div class="write l2"></div>

2. ✎ **Alone.** What does the program counter do? What changes it, besides just going on to the next instruction?

<div class="write l2"></div>

3. ✎ **Alone.** `lda #$41` and `lda $41` differ by one character. What's the difference in what they do?

<div class="write l2"></div>

4. ✎ A branch like `bne` can only reach instructions close by. How far? What do you use to go further?

<div class="write l2"></div>

5. ✎ **Extra.** What's the zero page? Why do programs like to keep their variables there?

<div class="write l2"></div>

6. ✎ The 65C02 can't multiply. How did the program in step 4 manage?

<div class="write"></div>

> **BEFORE YOU GO:** The 65C02 has no instruction to multiply. Is that a problem? Why not?

<div class="write l2"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | name the registers, and say what each is for | 1 |
| ☐ | add two bytes in hex, with the carry | 2 |
| ☐ | follow a short program by hand, flags and all | 3 |
| ☐ | follow a loop by hand, and count the times round | 4 |
| | **Extra steps** | |
| ☐ | change a program, to work out something else | 5 |
| ☐ | tell the addressing modes apart | 6 |
| ☐ | look up an instruction's bytes in Appendix D | 7 |

> **CHALLENGE:** ★ On paper, write a program that leaves the sum 1 + 2 + 3 + ... + 10 in A. Use X as the counter.
> Run it by hand to check it. What's the answer in hex? What would go wrong if you added up to 30 instead? How
> could the program find out?

</div>
