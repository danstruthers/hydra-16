# Lab 19. HyBASIC: Bigger Programs

> **THIS LAB:** An extra, for anyone who wants a second language. One lesson, and a second for the extra steps, after
> Lab 18. Manual: Chapter 25, sections 25.8 to 25.14. You need a Hydra at its `0:/>` prompt. The programs in this lab
> have no line numbers. Write each one in a file with `edit`. Run it by typing `basic` and the file's name.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat**: one types, and one checks. To save typing, one pair makes `double.bas`
> while the other makes `marks.bas`. Then copy each other's file into your own directory with `cp`. Everybody does
> step 3.

> **BY THE END** of this lab, you can:
>
> * write a loop that goes on until its test says stop;
> * keep a list of values in an array;
> * write a procedure of your own, and give it values to work on.
>
> **Words to know:** An **array** is a numbered list of values under one name, like `MARK(1)`, `MARK(2)` and so
> on. A **procedure** is a piece of program with a name of its own, which the rest of the program can call. A
> program in a file needs no line numbers. HyBASIC runs its lines from the top.

### Do

1. This loop doesn't know how long it will go on. Go to your own directory, and make `double.bas` with `edit`:

```text
' double.bas - how many doublings to a million?
N = 1
COUNT = 0
DO WHILE N < 1000000
  N = N * 2
  COUNT = COUNT + 1
LOOP
PRINT COUNT; "doublings make"; N
```

   ✎ First, guess: how many doublings will it take to pass a million? Then run it with
   `basic double.bas`. What did it print? Why is a `DO` loop better here than a `FOR`?

<div class="write l2"></div>

2. This program fills an array from its data. Make `marks.bas`:

```text
' marks.bas - the average of some marks
DIM MARK(5)
TOTAL = 0
FOR I = 1 TO 5
  READ MARK(I)
  TOTAL = TOTAL + MARK(I)
NEXT I
PRINT "The average is"; TOTAL / 5
DATA 7, 9, 4, 8, 10
```

   ✎ What does it print? Is that what you'd expect from a calculator? Change it to print a decimal instead.
   Look up `FIXED` in Appendix C.

<div class="write l2"></div>

3. Now make a procedure of your own. Make `box.bas`:

```text
' box.bas - boxes of stars
BOX 3, 5
BOX 2, 10
END

SUB BOX (ROWS, COLS)
  FOR R = 1 TO ROWS
    PRINT STRING$(COLS, "*")
  NEXT R
  PRINT
END SUB
```

   ✎ What does it print? What are `ROWS` and `COLS`, inside the `SUB`?

<div class="write l2"></div>

> **SAVE YOUR WORK:** Your programs are on the SD card, in your own directory, so they're kept. End the lesson with
> Card 10's five steps. On the web emulator, that means **Save card**, and next time **Load…** and **Power cycle with
> these** (section 2.1).

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, start at step 4.

4. Now take some strings apart. Type `basic`, and try these at its prompt. ✎ What does each print?

| I typed | It printed |
|---|---|
| `A$ = "Hydra-16"` | (nothing) |
| `PRINT LEN(A$)` | |
| `PRINT LEFT$(A$, 5)` | |
| `PRINT RIGHT$(A$, 2)` | |
| `PRINT MID$(A$, 2, 3)` | |
| `PRINT UCASE$(A$)` | |
| `PRINT INSTR(A$, "-")` | |

5. ✎ Write a program that asks for a word, and prints it backwards. You'll need `MID$`, and a `FOR` loop that
   counts *down*, with `STEP -1`.

<div class="write l5"></div>

6. ✎ Add to `marks.bas`: after the average, print the highest mark, and the lowest. Write the lines you added.

<div class="write l5"></div>

7. ✎ Add a `FUNCTION AREA(ROWS, COLS)` to `box.bas`, and make the program print each box's area under it.

<div class="write l4"></div>

### Questions

1. ✎ **Alone.** When would you choose a `FOR` loop? When would you choose `DO WHILE`, and when `DO` ... `LOOP UNTIL`?

<div class="write l3"></div>

2. ✎ How many places does `DIM MARK(5)` make? It isn't five.

<div class="write"></div>

3. ✎ **Extra.** What's the difference between a `SUB` and a `FUNCTION`?

<div class="write l2"></div>

4. ✎ **Alone.** A variable inside a `SUB` is the `SUB`'s own. Why is that a good thing in a big program?

<div class="write l2"></div>

5. ✎ Why do the programs in this lab have their lines moved in by two spaces inside loops and `SUB`s? Does HyBASIC
   care?

<div class="write l2"></div>

> **BEFORE YOU GO:** What does a `SUB` give you that copying out the same lines each time doesn't?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | write a `DO` loop that stops when its test says so | 1 |
| ☐ | write a program in a file, without line numbers, and run it | 1 |
| ☐ | keep a list of values in an array, and fill it from `DATA` | 2 |
| ☐ | write a `SUB`, and pass it values | 3 |
| | **Extra steps** | |
| ☐ | take a string apart, and put strings together | 4 |
| ☐ | write a `FOR` loop that counts down | 5 |
| ☐ | work through an array to find its biggest and smallest values | 6 |
| ☐ | write a `FUNCTION`, and use its answer | 7 |

> **CHALLENGE:** ★ Write a quiz. Keep five questions and their answers in `DATA` lines. Ask each question, check
> the answer, and keep score. Use `UCASE$` so that `Paris`, `paris` and `PARIS` all count. At the end, say how
> many were right, and something kind or cheeky depending on the score.

</div>
