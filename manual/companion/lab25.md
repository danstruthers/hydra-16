# Lab 25. Your First Machine Code

> **THIS LAB:** One lesson, and a second for the extra steps, after Lab 24. Manual: Chapter 30, sections 30.1 to 30.9,
> and 30.18. You need a Hydra. Work in `/ram` while you experiment, and copy what you want to keep to your
> own directory.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat**: one types, and one checks. Each seat has its own `/ram`, so both pairs can
> have a `stars.s`. In step 4, each person makes one of the four mistakes while the others guess what `as` will say.

> **BY THE END** of this lab, you can:
>
> * type in a program in assembly language, assemble it, and run it;
> * read the assembler's messages, and fix what they point at;
> * say why a program can be correctly written and still wrong.
>
> **Words to know:** The **source** is the file you type, which the assembler reads. A **label** is a name for a
> place in a program, like `main:`. A **constant** is a name for a number that doesn't change, like `ROWS`.

### Do

1. Use `edit` to type in `stars.s` from section 30.1. Assemble it, and run it:

```text
/ram> as stars.s
/ram> ./stars
```

   ✎ What did `as` print? What does that mean?

<div class="write"></div>

2. ✎ Find each of these in your `stars.s`, and copy the line.

| Find | The line |
|---|---|
| A comment | |
| A constant being made | |
| A variable being made | |
| A label | |
| A system call | |
| The instruction that ends the program | |

3. Change `ROWS` to 8, then assemble and run the program. Then change the `'*'` to another character. ✎ How many
   lines did you have to change each time? Why is `ROWS` a constant, and not just a 5 in the code?

<div class="write l2"></div>

4. Break it on purpose, one mistake at a time. First, guess what `as` will say to each. Then make the mistake,
   assemble, and write what `as` really said. Put each mistake right before you make the next.

| The mistake | My guess | What `as` said |
|---|---|---|
| Spell `lda` as `lad` | | |
| Take the `#` off `lda #1` | | It assembles! What does the program do now, and why? |
| Jump to a label that isn't there: `jsr lime` | | |
| Leave out `.include "hydra.inc"` | | |

> **SAVE YOUR WORK:** `/ram` forgets, so keep your `stars.s`. Copy it to your own directory with
> `cp /ram/stars.s /sd/0/bob`, but with your name. Next time, `cp /sd/0/bob/stars.s /ram` brings it back. End the
> lesson with Card 10's five steps. On the web emulator, that means **Save card**, and next time **Load…** and
> **Power cycle with these** (section 2.1).

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, copy `stars.s` back, as the box above says,
> and start at step 5.

5. Ask `as` for a labels file, and look at it:

```text
/ram> as -l stars.s
/ram> cat stars.lbl
```

   ✎ At what address does `main` start? And `line`? Why isn't `main` at $0800, where a program starts?

<div class="write l2"></div>

6. ✎ How big is the program `stars`, in bytes? `ls -l` tells you. How big is its source, `stars.s`? What's in the
   source that isn't in the program?

<div class="write l2"></div>

7. Make it your own. Change `stars.s` so that the triangle points the other way, with the longest row first.
   ✎ Write the lines you changed.

<div class="write l5"></div>

### Questions

1. ✎ What does an assembler do? What goes in, and what comes out?

<div class="write l2"></div>

2. ✎ **Extra.** Why does `line` keep its count in the variable `count`, and not in the X register?

<div class="write l2"></div>

3. ✎ **Extra.** `row` and `count` are on the zero page. How does the source say so? Where exactly do they end
   up? Your labels file knows.

<div class="write l2"></div>

4. ✎ **Alone.** What's a system call? Which one does `stars` use? What does it need, and in which register?

<div class="write l2"></div>

5. ✎ **Alone.** `lda #1` and `lda 1` both assemble. Why is the second one almost always a bug?

<div class="write l2"></div>

> **BEFORE YOU GO:** What's in `stars.s` that isn't in the program `stars`?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | type in a source file, assemble it and run it | 1 |
| ☐ | find a comment, a constant, a variable, a label and a system call in a source file | 2 |
| ☐ | change a constant, and assemble the program again | 3 |
| ☐ | read `as`'s error messages, and fix what they point at | 4 |
| | **Extra steps** | |
| ☐ | make and read a labels file | 5 |
| ☐ | compare a program's size with its source's | 6 |
| ☐ | change what a program does | 7 |

> **CHALLENGE:** ★ Write `count.s`, which prints the digits 0 to 9 on one line. The character code of a digit is
> $30 plus the digit. Then make it print 00 to 99, ten to a line. You'll want two counters, and a subroutine that
> prints one digit.

</div>
