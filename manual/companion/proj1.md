# Project 1. A Quiz

> **THIS PROJECT:** Three lessons, after Labs 20 and 21, and one more for the challenge. Manual: Chapter 25, and
> section 26.1. You need a Hydra. In HyBASIC, you'll use `DATA` and `READ`, `LINE INPUT`, `IF` blocks, strings and a
> score.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `quiz.bas` is typed in and works. You've answered "Understand it first" | ☐ |
| 2 | Your own questions are in, and one more change works | ☐ |
| 3 | Four changes work, someone else has played it, and "Show it" is ticked | ☐ |

### Who does what

Four parts suit this program. Each one can be a `SUB` in its owner's file, except the questions, which are `DATA`
lines.

| The part | Owner | Tester | Works on |
|---|---|---|---|
| The questions: eight or more, about something you all know | | | |
| Checking an answer: a second try, and near misses | | | |
| The score: the messages, and the best score in a file | | | |
| The start: the player's name, a different order, the time taken | | | |

### The starting point

Go to your own directory. Type this into `quiz.bas` with `edit`, and run it with `basic quiz.bas`.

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
DATA "What is your Hydra's shell called?", "HyBASIC"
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
 4 What is your Hydra's shell called?
   Your answer: hybasic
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

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Change |
|---|---|
| ☐ | Write your own questions, at least eight, about something you know well |
| ☐ | Ask the player's name at the start, and use it in the messages |
| ☐ | Give a second try before saying the answer |
| ☐ | Say something different at the end, depending on the score |
| ☐ | Let an answer be right if it's *in* the reply, so that "the 65C02" counts. Use `INSTR` |
| ☐ | Ask the questions in a different order each time. Use `RND`, and an array |
| ☐ | Keep the best score in a file, and say when it's been beaten. Section 26.1 shows how |
| ☐ | Say how many seconds the player took. Use `TIMER` |
| ☐ | My own idea: |

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Someone else has played it, without your help |
| ☐ | It copes with a silly answer, and with no answer at all |
| ☐ | The program has comments, and its lines are indented |
| ☐ | The team's copy is in `/sd/0/team`, and each part is in its owner's directory |

✎ What was the hardest bug, and how did you find it?

<div class="write l4"></div>

<p class="fields">Seen running by <span></span> Date <span class="short"></span></p>

### How it's marked

"How Projects Work", at the start of the projects, has the four rows in full. In each column, circle the number that
you think fits.

| It works (the team) | Your own part | It can be read | You can explain it |
|---|---|---|---|
| 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 |

> **CHALLENGE:** ★ Take the questions out of the program altogether. Keep them in a text file, with one question
> and its answer on each line, so that a new quiz needs no programming. You'll need `OPEN`, `LINE INPUT #` and
> `EOF`, from section 26.1.
