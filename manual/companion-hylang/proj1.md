# Project 1. A Quiz

> **THIS PROJECT:** Three lessons, after Labs 20 and 21, and one more for the challenge. Manual: Chapter 23, and
> section 24.2. You need a Hydra. In hylang, you'll use a list of lists, `read-line`, `if`, strings, a function of your
> own and a score.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `quiz.hl` is typed in and works. You've answered "Understand it first" | ☐ |
| 2 | Your own questions are in, and one more change works | ☐ |
| 3 | Four changes work, someone else has played it, and "Show it" is ticked | ☐ |

### Who does what

Four parts suit this program. Each one can be a function in its owner's file, except the questions, which are a list.

| The part | Owner | Tester | Works on |
|---|---|---|---|
| The questions: eight or more, about something you all know | | | |
| Checking an answer: a second try, and near misses | | | |
| The score: the messages, and the best score in a file | | | |
| The start: the player's name, a different order, the time taken | | | |

### The starting point

Go to your own directory. Type this into `quiz.hl` with `edit`, and run it with `hylang quiz.hl`.

<!-- listing samples/quiz.hl -->

```text
; quiz.hl - a quiz: each question and its answer are a list, in the list of them all
(def {questions} {
  {"What chip is the Hydra's processor?" "65C02"}
  {"How many tasks can a Hydra run at once?" "16"}
  {"CTRL and which key stops a program?" "C"}
  {"What is your Hydra's shell called?" "hylang"}})
(def {score} 0)

; Ask one question, and check the answer
(fun {ask number question answer} {do
  (print number question)
  (write "   Your answer: ")
  =(reply (read-line))
  (if (== (str-upper reply) (str-upper answer))
    (do
      (print "   Right!")
      (set! {score} (+ score 1)))
    (print (+ "   No: it's " answer ".")))})

(dotimes {i (len questions)}
  (do
    =(q (nth i questions))
    (ask (+ i 1) (fst q) (snd q))))
(print "\nYou scored" score "out of" (len questions))
```

`do` holds several things to do, one after another. `=(` gives a value a name inside one function, or one time round a loop.

A run looks like this:

<!-- session
cd /ram
!file samples/quiz.hl
-->

```session ___Your_answer:_
/ram> hylang quiz.hl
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
   Your answer: hylang
   Right!

You scored 3 out of 4
```

### Understand it first

1. ✎ `questions` is a list of lists. What does `(nth 0 questions)` give? And `(fst (nth 0 questions))`? To try them,
   type the list's lines at the prompt. What else must you change, if anything, when you add a question?

<div class="write l2"></div>

2. ✎ Why does the program compare `(str-upper reply)` with `(str-upper answer)`, and not just the two strings?

<div class="write l2"></div>

3. ✎ `ask` changes the score with `set!`. Put `=(score (+ score 1))` there instead, and play again. What's the score at
   the end? Why?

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
| ☐ | Let an answer be right if it's *in* the reply, so that "the 65C02" counts. Use `contains?` |
| ☐ | Ask the questions in a different order each time. Pick one with `nth` and `random`, and take it out of the list with `remove-fst` |
| ☐ | Keep the best score in a file, and say when it's been beaten. Section 24.2 shows how |
| ☐ | Say how many seconds the player took. Use `(clock)` |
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
> and its answer on each line, so that a new quiz needs no programming. You'll need `read-lines`, from section 24.2, and
> `str-split`, from section 23.11.
