# Project 1. A Quiz

> **THIS PROJECT:** Three lessons, after Labs 20 and 21, and one more for the challenge. Manual: Chapter 23, and
> section 24.1. You need a Hydra. In HyBASIC, you'll use `DATA` and `READ`, `LINE INPUT`, `IF` blocks, strings and a
> score.

<p class="fields">Name <span></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `quiz.bas` is typed in and works. You've answered "Understand it first", and read "How it's marked" at the end | ☐ |
| 2 | Your own questions are in, and one more change works | ☐ |
| 3 | Four changes work, someone else has played it, and "Show it" is ticked | ☐ |

Keep your work in `/sd/0/work`, or in your own directory if you share a Hydra. End each lesson with Card 10's steps. On
the web emulator, that's **Save card**, and **Load…** next time (section 2.1). Missed a lesson? Your files are where
you left them. Carry on from the first milestone you haven't ticked.

### The starting point

Type this into `/sd/0/work/quiz.bas` with `edit`, and run it with `basic /sd/0/work/quiz.bas`.

<!-- listing samples/quiz.bas -->

```text
' quiz.bas - a quiz: its questions and answers are in the DATA lines
SCORE = 0
READ COUNT
FOR Q = 1 TO COUNT
  READ QUESTION$, ANSWER$
  PRINT Q; QUESTION$
  LINE INPUT "   Your answer: "; REPLY$
  IF UCASE$(REPLY$) = UCASE$(ANSWER$) THEN
    PRINT "   Right!"
    SCORE = SCORE + 1
  ELSE
    PRINT "   No: it's "; ANSWER$; "."
  END IF
NEXT Q
PRINT
PRINT "You scored"; SCORE; "out of"; COUNT

DATA 4
DATA "What chip is the Hydra's processor?", "65C02"
DATA "How many tasks can a Hydra run at once?", "16"
DATA "CTRL and which key stops a program?", "C"
DATA "What is the Hydra's shell called?", "HyForth"
```

A run looks like this:

<!-- session
cd /ram
!file samples/quiz.bas
-->

```session ___Your_answer:_
/ram> basic quiz.bas
 1 What chip is the Hydra's processor?
   Your answer: 65c02
   Right!
 2 How many tasks can a Hydra run at once?
   Your answer: 8
   No: it's 16.
 3 CTRL and which key stops a program?
   Your answer: c
   Right!
 4 What is the Hydra's shell called?
   Your answer: hyforth
   Right!

You scored 3 out of 4
```

### Understand it first

1. ✎ The first `DATA` line holds just a 4. What's it for? What must you remember when you add a question?

<div class="write l2"></div>

2. ✎ Why does the program compare `UCASE$(REPLY$)` with `UCASE$(ANSWER$)`, and not just the two strings?

<div class="write l2"></div>

3. ✎ Why does it use `LINE INPUT`, and not `INPUT`? Try an answer with a comma in it, both ways.

<div class="write l2"></div>

### Make it yours

Make at least four of these changes, and tick each one when it works. For the top mark, one of the four should be
an idea of your own. Write it in the last row.

| ☐ | Change |
|---|---|
| ☐ | Write your own questions, at least eight, about something you know well |
| ☐ | Ask the player's name at the start, and use it in the messages |
| ☐ | Give a second try before saying the answer |
| ☐ | Say something different at the end, depending on the score |
| ☐ | Let an answer be right if it's *in* the reply, so that "the 65C02" counts. Use `INSTR` |
| ☐ | Ask the questions in a different order each time. Use `RND`, and an array |
| ☐ | Keep the best score in a file, and say when it's been beaten. Section 24.1 shows how |
| ☐ | Say how many seconds the player took. Use `TIMER` |
| ☐ | My own idea: |

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Someone else has played it, without your help |
| ☐ | It copes with a silly answer, and with no answer at all |
| ☐ | The program has comments, and its lines are indented |
| ☐ | It's saved in `/sd/0/work` |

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

> **CHALLENGE:** ★ Take the questions out of the program altogether. Keep them in a text file, with one question
> and its answer on each line, so that a new quiz needs no programming. You'll need `OPEN`, `LINE INPUT #` and
> `EOF`, from section 24.1.
