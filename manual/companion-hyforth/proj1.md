# Project 1. A Quiz

> **THIS PROJECT:** Three lessons, after Labs 20 and 21, and one more for the challenge. Manual: Chapter 21, and
> section 22.3. You need a Hydra. In HyForth, you'll use strings on the stack, `accept`, `if`, variables, and words built
> from smaller words.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `quiz.fs` is typed in and works. You've answered "Understand it first" | ☐ |
| 2 | Your own questions are in, and one more change works | ☐ |
| 3 | Four changes work, someone else has played it, and "Show it" is ticked | ☐ |

### Who does what

Four parts suit this program. Each one can be a word or two, in its owner's file.

| The part | Owner | Tester | Works on |
|---|---|---|---|
| The questions: eight or more, about something you all know | | | |
| Checking an answer: a second try, and near misses | | | |
| The score: the messages, and the best score in a file | | | |
| The start: the player's name, a different order, the time taken | | | |

### The starting point

Go to your own directory. Type this into `quiz.fs` with `edit`, and run it with `forth quiz.fs`.

<!-- listing samples/quiz.fs -->

```text
\ quiz.fs - a quiz: each question and its answer are a line of the word quiz
variable score   0 score !
variable asked   0 asked !

: upper ( c -- C )              \ A letter's capital
  dup [char] a [char] z 1+ within if 32 - then ;

: same? ( addr1 n1 addr2 n2 -- flag )   \ Are they the same, capitals or not?
  rot over <> if 2drop drop false exit then     \ (Different lengths)
  0 ?do  over i + c@ upper  over i + c@ upper
    <> if 2drop false unloop exit then
  loop 2drop true ;

: reply ( -- addr n ) pad  pad 40 accept ;      \ What somebody types

\ Ask one question, and check the answer
: ask ( question n answer n -- )
  1 asked +!  asked @ .  2swap type cr
  ."    Your answer: " reply
  2over same? if
    ."    Right!" 1 score +!  2drop
  else
    ."    No: it's " type ." ."
  then cr ;

: quiz ( -- )
  s" What chip is the Hydra's processor?"     s" 65C02"   ask
  s" How many tasks can a Hydra run at once?" s" 16"      ask
  s" CTRL and which key stops a program?"     s" C"       ask
  s" What is your Hydra's shell called?"      s" HyForth" ask
  cr ." You scored " score @ . ." out of " asked @ . cr ;

quiz
```

A string is two numbers on the stack: where its first letter is in memory, and how many letters it has. So `2swap`, `2over`
and `2drop` each work on a whole string. `upper` and `same?` are good tools. You can use them in any program that reads words.

A run looks like this:

<!-- session
cd /ram
!file samples/quiz.fs
-->

```session ___Your_answer:_
/ram> forth quiz.fs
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
   Your answer: hyforth
   Right!

You scored 3 out of 4
```

### Understand it first

1. ✎ The word `ask` takes four numbers from the stack. What are they? Draw the stack just before the first `ask`. What else
   must you change, if anything, when you add a question?

<div class="write l3"></div>

2. ✎ Why does `same?` use `upper` on both letters, and not just compare them? What does it do first, before it looks at any
   letter, and why?

<div class="write l2"></div>

3. ✎ Test `same?` by itself. Type `include quiz.fs`, play the quiz, and then try `s" cat" s" CAT" same? .` at the prompt.
   Write three more pairs that are worth testing.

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
| ☐ | Let an answer be right if it's *in* the reply, so that "the 65C02" counts. Use `search`, from `lib string` |
| ☐ | Ask the questions in a different order each time. Make each question a word, keep their execution tokens in a table (section 21.12), and pick with `random` |
| ☐ | Keep the best score in a file, and say when it's been beaten. Section 22.3 shows how |
| ☐ | Say how many seconds the player took. `sys-ticks`, from `lib hydra`, counts 200 a second |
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
> and its answer on each line, so that a new quiz needs no programming. You'll need `read-line`, from section 22.3, and
> `search`, from `lib string`, to find where the answer starts.
