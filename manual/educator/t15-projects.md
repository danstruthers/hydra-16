# Topic 15. The Projects

This topic covers the Companion's eleven projects. For each one, it gives:

- the answers to "Understand it first";
- what to look for under each row of the rubric;
- the snags to expect;
- worked solutions to some of the changes, and to the challenge.

The rubric is Topic 7's. The students' version is on the sheet "How Projects Work", which comes before Project 1. Hand
it out with the first project, and have them read it before they start. Each project sheet ends with a short form of
it, for the students to mark themselves. The notes below follow its four rows: **It works**, **The student's own
part**, **It can be read** and **It can be explained**. The last row is assessed by talking, as Topic 7 says. The
sheet's "hardest bug" question is the second question you'll ask.

A general rule for Projects 1 to 10 is that **the starting listing is not the project.** A student who has typed it
in and run it has done the equivalent of a lab. The project is what they do to it next. Project 11 has no listing,
so the first thing to agree is the student's starting point.

**A team's project.** Four people type in the starting listing together, and then own one part each. Look at the "Who
does what" table before lesson 2, and initial it. An empty box there is the usual reason for a student with nothing to
show. These are the places where a team most often goes wrong:

| Project | Watch for |
|---|---|
| 1 A Quiz | Four sets of questions, and nobody on the scoring. Questions are a good start, but not a whole part |
| 2 Turtle Pictures | {{hybasic: A `SUB` ~ hylang: A function ~ hyforth: A word}} that leaves the turtle somewhere else. It moves the next person's drawing. Each one should end where it began |
| 3 A Round for Two Voices | Voices in different tempos or keys. Agree on both before anybody writes a note |
| 4 Your Own Command | {{hybasic: Two parts that both open the notebook as `#1`, with one of them never closing it. Each `SUB` should close what it opens ~ hylang: Two parts that both use the name `words`, and mean different things by it. Each function should be given what it needs ~ hyforth: Two parts that leave something on the stack for each other. Each word should keep the promise of its stack diagram}} |
| 5 A Program in the Background | A program that somebody left running. Have the team type `ps` at the end of each lesson. And `slay {{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}`, which stops everybody's shell |
| 6 A Traffic Light | The pair at the program never touching a wire. They must swap at lesson 2 |
| 7 Faster, with Machine Code | A crash at the Hydra that stops all four. New routines are tried on the emulator first |
| 8 A Game: Catch the Stars | Four changes to one loop. Give each its own {{hybasic: `SUB` ~ hylang: function ~ hyforth: word}}, and one line in the loop that calls it |
| 9 Secret Codes | The breakers seeing the makers' key. Keep it off the SD card |
| 10 Who's Quickest? | Only two of the four playing. Swap after each game |
| 11 Your Own | One keen student with the whole program in their head. The contract on the sheet gives each student a part before anybody types |

Each sheet's box gives one figure of lessons, the same as Topic 2's table. Where there's a challenge to add, the
sheet says "one more for the challenge". The milestones in each sheet's plan add up to the
lower figure.

## Project 1. A Quiz

**Understand it first.**

<!-- if hybasic -->
1. It's the number of questions. `READ COUNT` takes it, and the loop runs that many times. Add a question, and the
   4 must become a 5, or the new one is never asked. A better design, and a good extension, is to end the data
   with a marker, such as `"end"`, and loop until it's read.
2. So that capitals don't matter. `65c02` and `65C02` both count.
3. `INPUT` treats a comma as the end of an answer, so "Paris, France" is two answers where it wants one. It says
   `?Redo from start`, and asks again. `LINE INPUT` takes the whole line, commas and all.
<!-- if hylang -->
1. `(nth 0 questions)` is the first item, which is a list of the first question and its answer. `fst` of that is the
   question. Nothing else has to change when a question is added, because `dotimes` and the last line both use
   `(len questions)`.
2. So that capitals don't matter. `65c02` and `65C02` both count.
3. It's 0. `=(score (+ score 1))` makes a new name, `ask`'s own, and gives it 1. The whole program's `score` is a different
   one, and nothing has changed it. `set!` changes the name that's there already.

<!-- if hyforth -->
1. The question, which is its address and its length, and then the answer, which is two numbers more. The length of the answer is
   on top. Nothing else has to change when a question is added. `ask` counts the questions in `asked` as it goes, and the last line uses that.
2. So that capitals don't matter. `65c02` and `65C02` both count. Before that, `same?` compares the lengths. If they're different the
   strings can't be the same, and the loop would run past the end of the shorter one.
3. Good pairs are two that are the same, two with one letter different, two of different lengths, and an empty one. `s" cat" s" CAT" same? .`
   prints -1, and `s" cat" s" cow" same? .` prints 0.
<!-- end if -->

**Against the rubric.**

* *It works:* it copes with a blank answer, and with spaces round an answer ({{hybasic: `LTRIM$` and `RTRIM$` ~ hylang: `str-trim` ~ hyforth: `-trailing`, for the spaces at the end}}).
* *The student's own part:* the questions are about something the student cares about, and the messages have a
  voice.
* *It can be read:* the {{hybasic: `DATA` lines are ~ hylang: list of questions is ~ hyforth: lines of `quiz` are}} laid out so that a question can be added without reading the program.
<!-- if hybasic -->
* *It can be explained:* ask what the first `DATA` line is for, and what happens if it's wrong.

**Expect** the `DATA` count to be wrong after questions are added. That gives an error from `READ`, or a question
that's never asked. Expect commas *inside* a question too. They split it in two unless the question is in quotes.

**A worked change** makes an answer right if it's anywhere in the reply.

```session
> A$ = "it is the 65c02, I think" : B$ = "65C02"
> IF INSTR(UCASE$(A$), UCASE$(B$)) > 0 THEN PRINT "Right!" ELSE PRINT "No."
Right!
```

In the program, that's one changed line:
`IF INSTR(UCASE$(REPLY$), UCASE$(ANSWER$)) > 0 THEN`.
<!-- if hylang -->
* *It can be explained:* ask what `q` is the second time round the loop, and what `(snd q)` is.

**Expect** a missing brace or quotation mark after questions are added. A missing `}` shows up as an error
about the line where the list should have ended, because hylang is still looking for it there. A missing `"` makes the next question part of this one. Adding one
question at a time, and running it each time, finds both.

**A worked change** makes an answer right if it's anywhere in the reply.

```session
0:/> (def {reply} "it is the 65c02, I think")
=> NIL
0:/> (if (contains? (str-upper reply) "65C02") "Right!" "No.")
=> "Right!"
```

In the program, that's one changed line:
`(if (contains? (str-upper reply) (str-upper answer))`.

<!-- if hyforth -->
* *It can be explained:* ask for a drawing of the stack just before `same?`.

**Expect** `s"` with no space after it, and a question with `"` inside it, which ends the string there. Expect, too, a word that leaves
something on the stack. The score is right, but `.s` shows numbers that grow with each question. Adding one question at a time, and
running it each time, finds them.

**A worked change** makes an answer right if it's anywhere in the reply. `search` looks for one string in another:

```session
0:/> lib string
0:/> s" IT IS THE 65C02" s" 65C02" search nip nip .
-1
```

In the program, a new word turns the reply into capitals, and one line changes. The answers in `quiz` have to be in capitals:

```text
: capitals ( addr n -- ) over + swap ?do  i c@ upper i c!  loop ;

  2dup capitals  2over search nip nip if
```
<!-- end if -->

**The challenge** puts the questions in a file. Each line holds a question, a `|` and its answer. The program
takes the file's name as its argument, {{hybasic: `ARG$(1)` (section 26.3) ~ hylang: `(snd args)` (section 24.2) ~ hyforth: `1 arg` (section 22.9)}}.

<!-- if hybasic -->
<!-- listing samples/quizf.bas -->

```text
' quizf.bas - a quiz from a file: each line a question, a | and its answer
' basic quizf.bas questions.txt
SCORE = 0 : COUNT = 0
OPEN ARG$(1) FOR INPUT AS #1
DO UNTIL EOF(1)
  LINE INPUT #1, L$
  BAR = INSTR(L$, "|")
  IF BAR > 0 THEN
    COUNT = COUNT + 1
    PRINT COUNT; LEFT$(L$, BAR - 1)
    LINE INPUT "   Your answer: "; REPLY$
    IF UCASE$(REPLY$) = UCASE$(MID$(L$, BAR + 1)) THEN
      PRINT "   Right!"
      SCORE = SCORE + 1
    ELSE
      PRINT "   No: it's "; MID$(L$, BAR + 1); "."
    END IF
  END IF
LOOP
CLOSE #1
PRINT
PRINT "You scored"; SCORE; "out of"; COUNT
```

<!-- session
cd /ram
!file samples/quizf.bas
echo 'What is 6 times 7?|42' >questions.txt
echo 'Which planet is nearest the Sun?|Mercury' >>questions.txt
-->

```session ___Your_answer:_
/ram> basic quizf.bas questions.txt
 1 What is 6 times 7?
   Your answer: 42
   Right!
 2 Which planet is nearest the Sun?
   Your answer: venus
   No: it's Mercury.

You scored 1 out of 2
```

The line `IF BAR > 0` skips a blank line or a line with no answer, so a stray empty line at the end of the file does
no harm. The count is no longer needed, because the file's end is the end of the quiz.
<!-- if hylang -->
<!-- listing samples/quizf.hl -->

```text
; quizf.hl - a quiz from a file: each line a question, a | and its answer
; hylang quizf.hl questions.txt
(def {score} 0)
(def {count} 0)

(fun {ask question answer} {do
  (set! {count} (+ count 1))
  (print count question)
  (write "   Your answer: ")
  (if (== (str-upper (read-line)) (str-upper answer))
    (do
      (print "   Right!")
      (set! {score} (+ score 1)))
    (print (+ "   No: it's " answer ".")))})

(each {line (read-lines (snd args))}
  (do
    =(parts (str-split line "|"))
    (if (== (len parts) 2) (ask (fst parts) (snd parts)))))
(print "\nYou scored" score "out of" count)
```

<!-- session
cd /ram
!file samples/quizf.hl
echo 'What is 6 times 7?|42' >questions.txt
echo 'Which planet is nearest the Sun?|Mercury' >>questions.txt
-->

```session ___Your_answer:_
/ram> hylang quizf.hl questions.txt
1 What is 6 times 7?
   Your answer: 42
   Right!
2 Which planet is nearest the Sun?
   Your answer: venus
   No: it's Mercury.

You scored 1 out of 2
```

The test `(== (len parts) 2)` skips a blank line or a line with no answer, so a stray empty line at the end of the file does
no harm. `read-lines` gives the whole file as a list, so the program needs no count of its own to know when to stop.

<!-- if hyforth -->
<!-- listing samples/quizf.fs -->

```text
\ quizf.fs - a quiz from a file: each line a question, a | and its answer
\ forth quizf.fs questions.txt
lib args  lib string
variable score   0 score !
variable asked   0 asked !
variable file
create line 120 allot

: upper ( c -- C ) dup [char] a [char] z 1+ within if 32 - then ;
: same? ( addr1 n1 addr2 n2 -- flag )
  rot over <> if 2drop drop false exit then
  0 ?do  over i + c@ upper  over i + c@ upper
    <> if 2drop false unloop exit then
  loop 2drop true ;

: ask ( question n answer n -- )
  1 asked +!  asked @ .  2swap type cr
  ."    Your answer: " pad pad 40 accept
  2over same? if ."    Right!" 1 score +!  2drop
  else ."    No: it's " type ." ." then cr ;

: split ( addr n -- question n answer n )       \ At the |
  2dup s" |" search drop  dup >r  2swap r> -  2swap 1 /string ;

: quiz ( -- )
  1 arg r/o open-file throw file !
  begin line 120 file @ read-line throw while
    line swap  2dup s" |" search nip nip
    if split ask else 2drop then        \ (No |: not a question)
  repeat drop
  file @ close-file throw
  cr ." You scored " score @ . ." out of " asked @ . cr ;

quiz
```

<!-- session
cd /ram
!file samples/quizf.fs
echo 'What is 6 times 7?|42' >questions.txt
echo 'Which planet is nearest the Sun?|Mercury' >>questions.txt
-->

```session ___Your_answer:_
/ram> forth quizf.fs questions.txt
1 What is 6 times 7?
   Your answer: 42
   Right!
2 Which planet is nearest the Sun?
   Your answer: venus
   No: it's Mercury.

You scored 1 out of 2
```

`quiz` looks for a `|` before it asks, so a blank line or a line with no answer does no harm. `split` makes two strings of the line, and neither
is copied. They're two addresses in the same place in memory, each with its own length.
<!-- end if -->

## Project 2. Turtle Pictures

**Understand it first.**

1. 120 degrees for a triangle, and 60 for a hexagon. On its way round any closed shape, the turtle turns through a
   full circle, 360 degrees. So each corner is 360 divided by the number of sides. In {{hybasic: `POLYGON` ~ hylang: `polygon` ~ hyforth: `polygon`}}, that's
   {{hybasic: `RT 360 / SIDES` ~ hylang: `(rt (/ 360 sides))` ~ hyforth: `360 over /`, which `dup rt` uses each time round}}.
<!-- if hybasic -->
2. `SIZE` is 60, and `SIDES` is 4. The turtle turns 90 degrees each time round the loop, so `HEADING` is 90, 180, 270
   and then 0. It ends where it began, and facing the way it began.
3. `SHARED` makes them the whole program's variables. A variable inside a `SUB` is normally the `SUB`'s own, and
   begins at 0 on every call. Without the line, `FD` would start each line from the corner of the screen, with a
   `HEADING` of 0, and in colour 0, which is black. So there'd be nothing to see at all.
<!-- if hylang -->
2. `size` is 60, and `sides` is 4. The turtle turns 90 degrees each time round the loop, so its heading is 90, 180, 270
   and then 0. It ends where it began, and facing the way it began. `(heading)`, at the prompt, says which way it's facing.
3. They go from 1 to 15, and start again at 1, twice over. Those are 15 colours that can be seen. `(pen n)` would
   start with colour 0, which is black, so the first square wouldn't show. And from 16 on, the colours would be the
   palette's other ones, which begin with a run of greys.

<!-- if hyforth -->
2. `60 90` when the loop starts: how far, and the turn. The 4 has gone to `do`. `over fd` uses a copy of the 60, and `dup rt` a copy of the 90, so the stack
   is the same after each. The turtle faces right, down, left and then up. It ends where it began, and facing the way it began. `2drop` clears the stack.
3. They go from 1 to 15, and start again at 1, twice over. Those are 15 colours that can be seen. `i pen` would
   start with colour 0, which is black, so the first square wouldn't show. And from 16 on, the colours would be the
   palette's other ones, which begin with a run of greys.
<!-- end if -->

**Against the rubric.**

* *It works:* each {{hybasic: `SUB` ~ hylang: function ~ hyforth: word}} leaves the turtle facing the way it found it, so a picture can be drawn twice in a row.
* *The student's own part:* the student planned the picture, rather than stumbled on it.
<!-- if hybasic -->
* *It can be read:* `SUB`s are built on `SUB`s, each with a comment. For example, `FLOWER` uses `POLYGON`, which uses
  `FD` and `RT`.
* *It can be explained:* ask where the turtle is, and which way it's facing, after each line of one of the student's own
  `SUB`s. Have them walk it on the floor.

**Expect** a turtle that has lost its way. Something left `HEADING` or `X` changed, and the next shape is in the wrong
place. The cure is to print them: `PRINT X; Y; HEADING`, before and after the `SUB`. Expect `HEADING` to be a fraction,
too, when `SIDES` doesn't divide 360. HyBASIC keeps it exactly, so seven turns of 360/7 still come back to 0.

**Worked changes.** Call them with `STAR 80` and `SPIRAL 91`, in place of `FLOWER`.

```text
SUB STAR (SIZE)
  FOR I = 1 TO 5
    FD SIZE
    RT 144
  NEXT I
END SUB

SUB SPIRAL (TURN)
  FOR I = 1 TO 100
    FD I * 2
    RT TURN
  NEXT I
END SUB
```
<!-- if hylang -->
* *It can be read:* functions are built on functions, each with a comment. For example, `flower` uses `polygon`, which
  uses `fd` and `rt`.
* *It can be explained:* ask where the turtle is, and which way it's facing, after each line of one of the student's own
  functions. Have them walk it on the floor.

**Expect** a turtle that has lost its way. Something left it turned or moved, and the next shape is in the wrong place. The
cure is to print `(heading)` before and after the function. Expect the heading to be a fraction, too, when
`sides` doesn't divide 360. hylang keeps it exactly, so seven turns of 360/7 still come back to 0.

**Worked changes.** Call them with `(star 80)` and `(spiral 91)`, in place of `(flower)`.

```text
(fun {star size} {
  dotimes {n 5} (do (fd size) (rt 144))})

(fun {spiral turn} {
  each {n (range 1 101)} (do (fd (* n 2)) (rt turn))})
```

<!-- if hyforth -->
* *It can be read:* words are built on words, each with a comment. For example, `flower` uses `square`, which uses `polygon`.
* *It can be explained:* ask where the turtle is, and which way it's facing, after each line of one of the student's own
  words. Have them walk it on the floor.

**Expect** a turtle that has lost its way. Something left it turned or moved, and the next shape is in the wrong place. The
cure is to type `heading .` before and after the word. Expect shapes that don't quite close, too, when the number of sides doesn't divide 360. HyForth
throws the remainder away, so a heptagon turns 51 degrees seven times, which is 357. `home`, or `0 seth`, puts the turtle straight.

**Worked changes.** Call them with `80 star` and `91 spiral`, in place of `flower`.

```text
: star   ( size -- ) 5 0 do dup fd 144 rt loop drop ;
: spiral ( turn -- ) 101 1 do i 2* fd dup rt loop drop ;
```
<!-- end if -->

**The challenge.** With sides of one length, the turtle is back where it started when its turns add up to a whole
number of full circles. A turn of 360 divided by *n* makes a polygon of *n* sides, in one trip round. A turn of 144
makes a five-pointed star, because five turns of 144 make 720, which is two trips round. Every whole-number turn
closes in the end, after 360 ÷ gcd(turn, 360) sides. Even 91 closes, though it needs 360 sides and 91 trips round.

A spiral never closes, because its sides keep growing. So the turn only decides its shape:

* 90 makes a square spiral. 91 is one degree more, so every four sides end 4 degrees further round, and the
  squares slowly twist.
* 120 makes a triangle spiral, and 121 twists it in the same way.
* 144 makes a spiral of five-pointed stars.
* 170 is nearly a U-turn every time. Since gcd(170, 360) is 10, it makes a star of 36 spikes, which grows as it
  goes.

The "why" a student should reach is this. The turtle's heading repeats when the turns add up to a multiple of 360,
and a turn just past a neat one makes the pattern rotate.

## Project 3. A Round for Two Voices

**Understand it first.**

1. Line `B` starts with `r1 r1`, two whole-note rests, and it has another instrument. So the second voice comes
   in two bars after the first, with the same tune.
2. Each piece of MML means this:

| MML | What it means |
|---|---|
| `l4` | Notes are quarter notes unless they say otherwise |
| `g2` | A G for a half note |
| `g8` | A G for an eighth |
| `[c d e c]2` | Play what's in the brackets twice |
| `<g>` | Go down an octave, play a G, and go up again |
| `r1` | A rest for a whole note, four beats |

3. Four eighths are two beats, and two quarters are two more. That's four beats, a whole bar.
4. 73 is the flute and 71 the clarinet. These are General MIDI's numbers, counted from 0 (section 17.4).

**Against the rubric.**

* *It works:* the bars add up in every voice, all the way through, so the voices stay together.
* *The student's own part:* the tune is the student's own, and it has some shape, such as a phrase that comes back.
* *It can be read:* the score is laid out so that the bars can be seen. The `|` is there for that.
* *It can be explained:* ask how long a bar is, and where the second voice comes in.

**Expect** voices that drift apart, from a bar with too many or too few beats in it. Have the student count each
bar aloud. `play -o` will turn a score into a ZSM file without playing it. That catches spelling mistakes in the
MML, and reports the line, before a class of thirty all press play.

**A worked change** adds a third voice, two bars later still, and puts each voice in its own speaker.

```text
A p l I73 o4 l4 [c d e c]2 [e f g2]2 [g8 a8 g8 f8 e c]2 [c <g> c2]2
B p r I71 o4 l4 r1 r1 [c d e c]2 [e f g2]2 [g8 a8 g8 f8 e c]2 [c <g> c2]2
C p c I0 o3 l4 r1 r1 r1 r1 [c d e c]2 [e f g2]2 [g8 a8 g8 f8 e c]2 [c <g> c2]2
```

<!-- if hybasic -->
**The challenge** is done here in HyBASIC. `play -o` makes the song file. `SHELL` starts `play` in the
background, with `&`, so the program goes on at once (section 26.3). At `#tempo 120`, a four-beat bar takes 2
seconds. So once a bar, the program prints a line of words and sleeps for 2 seconds. Line `A` is eight bars long.

<!-- listing samples/sing.bas -->

```text
' sing.bas - play frere.zsm in the background, and print its words in time:
' at #tempo 120, a bar of four beats takes 2 seconds
SHELL "play frere.zsm &"
FOR BAR = 1 TO 8
  READ L$
  PRINT L$
  SLEEP 2
NEXT
DATA "Frere Jacques,", "Frere Jacques,", "Dormez-vous?", "Dormez-vous?"
DATA "Sonnez les matines,", "Sonnez les matines,", "Ding, dang, dong.", "Ding, dang, dong."
```

<!-- session
cd /ram
!file samples/frere.mml
!file samples/sing.bas
-->

```session
/ram> play -o frere.mml frere.zsm
/ram> basic sing.bas
Frere Jacques,
Frere Jacques,
Dormez-vous?
Dormez-vous?
Sonnez les matines,
Sonnez les matines,
Ding, dang, dong.
Ding, dang, dong.
```
<!-- if hylang -->
**The challenge** is done here in hylang. `play -o` makes the song file. `sh` starts `play` in the background, with
`&`, so the program goes on at once (section 24.3). At `#tempo 120`, a four-beat bar takes 2
seconds. So once a bar, the program prints a line of words and sleeps for 2 seconds. Line `A` is eight bars long.

<!-- listing samples/sing.hl -->

```text
; sing.hl - play frere.zsm in the background, and print its words in time:
; at #tempo 120, a bar of four beats takes 2 seconds
(sh "play frere.zsm &")
(each {line {"Frere Jacques," "Frere Jacques," "Dormez-vous?" "Dormez-vous?"
             "Sonnez les matines," "Sonnez les matines," "Ding, dang, dong." "Ding, dang, dong."}}
  (do (print line) (sleep 2)))
```

<!-- session
cd /ram
!file samples/frere.mml
!file samples/sing.hl
-->

```session
/ram> play -o frere.mml frere.zsm
/ram> hylang sing.hl
Frere Jacques,
Frere Jacques,
Dormez-vous?
Dormez-vous?
Sonnez les matines,
Sonnez les matines,
Ding, dang, dong.
Ding, dang, dong.
```

<!-- if hyforth -->
**The challenge** is done here in HyForth. `play -o` makes the song file. `sh` starts `play` in the background, with
`&`, so the program goes on at once (section 22.2). At `#tempo 120`, a four-beat bar takes 2
seconds. So once a bar, the program prints a line of words and waits for 2,000 milliseconds. Line `A` is eight bars long.

<!-- listing samples/sing.fs -->

```text
\ sing.fs - play frere.zsm in the background, and print its words in time:
\ at #tempo 120, a bar of four beats takes 2 seconds
lib hydra  lib facility
: bar ( addr n -- ) type cr 2000 ms ;
: sing ( -- )
  s" play frere.zsm &" sh drop
  2 0 do s" Frere Jacques," bar loop
  2 0 do s" Dormez-vous?" bar loop
  2 0 do s" Sonnez les matines," bar loop
  2 0 do s" Ding, dang, dong." bar loop ;

sing
```

<!-- session
cd /ram
!file samples/frere.mml
!file samples/sing.fs
-->

```session
/ram> play -o frere.mml frere.zsm
/ram> forth sing.fs
Frere Jacques,
Frere Jacques,
Dormez-vous?
Dormez-vous?
Sonnez les matines,
Sonnez les matines,
Ding, dang, dong.
Ding, dang, dong.
```
<!-- end if -->

The words follow the first voice. On a real Hydra, check it by ear. If the words run ahead of the music or behind
it, change the {{hybasic: `SLEEP` ~ hylang: `sleep` ~ hyforth: `2000 ms`}}.

## Project 4. Your Own Command

**Understand it first.**

<!-- if hybasic -->
1. `COMMAND$` holds everything typed after the script's name: `Feed the cat`. It's `""` when `jot` is typed alone. The
   program tests for that, and shows the notebook instead of adding a line.
2. `APPEND` writes on to the end of the file. `OUTPUT` would empty the notebook first, every time. `#1` is the number
   the program calls the open file by, in `PRINT #1` and `CLOSE #1`.
<!-- if hylang -->
1. `words` is `"Feed the cat"`. It's `""` when `jot` is typed alone. The program tests for that, and shows the notebook
   instead of adding a line. `(tail args)` is the list of the words after the script's name. `str-join` makes one string of
   them, with a space between each two.
2. `append-file` writes on to the end of the file. `write-file` would empty the notebook first, every time. The `"\n"`
   ends the line. Without it, the next entry would go on the same line.
<!-- if hyforth -->
1. 4, which is the script's name and three words. It's 1 when `jot` is typed alone. The program tests for that, and shows the notebook
   instead of adding a line. `0 arg` is the script's name, as a string.
2. `create-file` would empty the notebook first, every time. `open-book` uses it only when there's no notebook to open. `write-line` ends the line, and
   `put` doesn't. Without it, the next entry would go on the same line.
<!-- end if -->
3. Into `/ram/bin`. New files in `/bin` go to the RAM disk, and are gone at the next reset. To keep the command,
   put the script in `/sd/0/bin`, which is on the card, and is part of `/bin` too. A card without that directory needs
   `mkdir /sd/0/bin` first, and then a reset, or the command `newns`.

**Against the rubric.**

* *It works:* it's sensible when the notebook doesn't exist yet, and it still runs by name after a reset.
* *The student's own part:* the student chose the options, or wrote a second command of their own for the
  challenge.
* *It can be read:* a first comment says how to use the command, and there's a usage message.
* *It can be explained:* ask what `{{hybasic: COMMAND$ ~ hylang: args ~ hyforth: argc}}` is, and why the command is still there tomorrow.

**Expect** trouble with an apostrophe, as in `jot it's raining`. The words pass through rc, where a `'` starts a
quotation, so rc says `eof in quotes`. `jot 'it''s raining'` is the way (section 10.3). Expect a script that runs with
`{{hybasic: basic ~ hylang: hylang ~ hyforth: forth}} jot` but not with `jot`. Its first line isn't exactly `#!/bin/{{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}`, or something comes before it.

<!-- if hybasic -->
**A worked change** adds three options and a usage line, with a `SUB` for each of the longer jobs:

<!-- listing samples/basic/jot2 -->

```text
#!/bin/basic
' jot - a notebook.  jot words ... adds a line; jot alone shows them all;
' jot -n counts them; jot -l shows the last five; jot -f word finds the ones with a word in
DIM SHARED BOOK$
BOOK$ = "/sd/0/bob/notebook"
SELECT CASE ARG$(1)
  CASE ""
    SHELL "cat " + BOOK$
  CASE "-n"
    SHELL "wc -l <" + BOOK$
  CASE "-l"
    SHELL "tail -5 " + BOOK$
  CASE "-f"
    FIND ARG$(2)
  CASE ELSE
    IF LEFT$(ARG$(1), 1) = "-" THEN USAGE ELSE ADDLINE COMMAND$
END SELECT
END

SUB ADDLINE (TEXT$)
  OPEN BOOK$ FOR APPEND AS #1
  PRINT #1, DATE$; " "; TIME$; " "; TEXT$
  CLOSE #1
END SUB

SUB FIND (WORD$)
  OPEN BOOK$ FOR INPUT AS #1
  DO UNTIL EOF(1)
    LINE INPUT #1, L$
    IF INSTR(UCASE$(L$), UCASE$(WORD$)) > 0 THEN PRINT L$
  LOOP
  CLOSE #1
END SUB

SUB USAGE
  PRINT "usage: jot [-n] [-l] [-f word] [words ...]"
END SUB
```

<!-- session
mkdir /sd/0/bob
cd /ram
!file samples/basic/jot2
jot2 Feed the cat
jot2 Buy solder
-->

```session
/ram> jot2 -n
      2
/ram> jot2 -f solder
2026-10-12 09:43:17 Buy solder
/ram> jot2 -z
usage: jot [-n] [-l] [-f word] [words ...]
```
<!-- if hylang -->
**A worked change** adds three options and a usage line, with a function for each of the longer jobs:

<!-- listing samples/hylang/jot2 -->

```text
#!/bin/hylang
; jot - a notebook.  jot words ... adds a line; jot alone shows them all;
; jot -n counts them; jot -l shows the last five; jot -f word finds the ones with a word in
(def {book} "/sd/0/bob/notebook")
(def {words} (tail args))

(fun {add-line text} {append-file book (date) " " text "\n"})
(fun {has? word line} {>= (index-of (str-upper line) (str-upper word)) 0})
(fun {find-lines word} {
  each {line (read-lines book)} (if (has? word line) (print line))})
(fun {usage} {print "usage: jot [-n] [-l] [-f word] [words ...]"})

(def {option} (if words (fst words) ""))
(cond
  {(== option "") (sh (+ "cat " book))}
  {(== option "-n") (print (len (read-lines book)))}
  {(== option "-l") (sh (+ "tail -5 " book))}
  {(and (== option "-f") (== (len words) 2)) (find-lines (snd words))}
  {(== (char-at option 0) \-) (usage)}
  {T (add-line (str-join words " "))})
```

<!-- session
mkdir /sd/0/bob
cd /ram
!file samples/hylang/jot2
jot2 Feed the cat
jot2 Buy solder
-->

```session
/ram> jot2 -n
2
/ram> jot2 -f solder
2026-10-12 09:42:34 Buy solder
/ram> jot2 -z
usage: jot [-n] [-l] [-f word] [words ...]
```

<!-- if hyforth -->
**A worked change** adds three options and a usage line, with a word for each of the longer jobs:

<!-- listing samples/forth/jot2 -->

```text
#!/bin/forth
\ jot - a notebook.  jot words ... adds a line; jot alone shows them all;
\ jot -n counts them; jot -l shows the last five; jot -f word finds the ones with a word in
lib hydra  lib shell  lib string
: book ( -- addr n ) s" /sd/0/bob/notebook" ;
variable out

: open-book ( -- )              \ Ready to write after the last line
  book r/w open-file if drop  book w/o create-file throw  then out !
  out @ file-size throw  out @ reposition-file throw ;
: put ( addr n -- ) out @ write-file throw ;
: add ( -- )                    \ The date, and then each word
  open-book  s" date" sh-out 1- put
  argc 1 ?do  s"  " put  i arg put  loop
  s" " out @ write-line throw
  out @ close-file throw ;

: on-book ( addr n -- )         \ A command line, with the notebook as $book
  s" book" book setenv  sh drop ;
: find-lines ( -- ) s" word" 2 arg setenv  s" grep -i $word $book" on-book ;
: usage ( -- ) ." usage: jot [-n] [-l] [-f word] [words ...]" cr ;
: option? ( addr n -- flag ) 1 arg compare 0= ;         \ Is it the first argument?

: jot ( -- )
  argc 1 = if s" cat $book" on-book exit then
  s" -n" option? if s" wc -l <$book" on-book exit then
  s" -l" option? if s" tail -5 $book" on-book exit then
  s" -f" option? argc 3 = and if find-lines exit then
  1 arg drop c@ [char] - = if usage else add then ;

jot
```

<!-- session
mkdir /sd/0/bob
cd /ram
!file samples/forth/jot2
jot2 Feed the cat
jot2 Buy solder
-->

```session
/ram> jot2 -n
      2
/ram> jot2 -f solder
2026-10-12 09:43:05 Buy solder
/ram> jot2 -z
usage: jot [-n] [-l] [-f word] [words ...]
```
<!-- end if -->

**The challenge** here is `backup`, one of the sheet's ideas. `mkdir -p` makes every directory in the path, and doesn't
complain about one that's there already.

<!-- if hybasic -->
<!-- listing samples/basic/backup -->

```text
#!/bin/basic
' backup - copy everything in /sd/0/bob into a directory named after today's date
D$ = "/sd/0/backup/" + DATE$
SHELL "mkdir -p " + D$
SHELL "cp /sd/0/bob/* " + D$
IF STATUS = 0 THEN PRINT "copied to "; D$ ELSE PRINT "not all copied"
```

<!-- session
mkdir /sd/0/bob
cd /ram
!file samples/basic/backup
echo hello >/sd/0/bob/a.txt
echo there >/sd/0/bob/b.txt
-->

```session
/ram> backup
copied to /sd/0/backup/2026-10-12
/ram> ls /sd/0/backup/2026-10-12
a.txt  b.txt
```

`STATUS` says whether the copy worked. A backup that says "copied" when it wasn't is worse than none. That's worth
asking about.
<!-- if hylang -->
<!-- listing samples/hylang/backup -->

```text
#!/bin/hylang
; backup - copy everything in /sd/0/bob into a directory named after today's date
(def {d} (+ "/sd/0/backup/" (substring (date) 0 10)))
(sh (+ "mkdir -p " d))
(if (== 0 (sh (+ "cp /sd/0/bob/* " d)))
  (print "copied to" d)
  (print "not all copied"))
```

<!-- session
mkdir /sd/0/bob
cd /ram
!file samples/hylang/backup
echo hello >/sd/0/bob/a.txt
echo there >/sd/0/bob/b.txt
-->

```session
/ram> backup
copied to /sd/0/backup/2026-10-12
/ram> ls /sd/0/backup/2026-10-12
a.txt  b.txt
```

`sh` gives the command's status, which is 0 when the copy worked. A backup that says "copied" when it wasn't is worse than
none. That's worth asking about.

<!-- if hyforth -->
<!-- listing samples/forth/backup -->

```text
#!/bin/forth
\ backup - copy everything in /sd/0/bob into a directory named after today's date
lib hydra  lib shell
: today ( -- addr n ) s" date" sh-out drop 10 ;
: backup ( -- )
  s" day" today setenv
  s" mkdir -p /sd/0/backup/$day" sh drop
  s" cp /sd/0/bob/* /sd/0/backup/$day" sh
  if ." not all copied" else ." copied to /sd/0/backup/" today type then cr ;

backup
```

<!-- session
mkdir /sd/0/bob
cd /ram
!file samples/forth/backup
echo hello >/sd/0/bob/a.txt
echo there >/sd/0/bob/b.txt
-->

```session
/ram> backup
copied to /sd/0/backup/2026-10-12
/ram> ls /sd/0/backup/2026-10-12
a.txt  b.txt
```

`sh` leaves the command's status, which is 0 when the copy worked. A backup that says "copied" when it wasn't is worse than
none. That's worth asking about.
<!-- end if -->

## Project 5. A Program in the Background

**Understand it first.** The ticker is one line of `ps`, named `{{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}`, because that's the program that is running the
script. Its state is `sleep`: it's waiting for its five seconds to end. The other tasks called `{{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}` are the shells.
`ps` shows the ticker's parent too, which is the shell that started it.

1. Two hundred times a second, the kernel gives each task that's ready a short turn at the processor, and takes it
   away again at the next tick. The shell gets turns between the ticker's.
2. Almost none, because a task that's asleep isn't given turns at all. The `cpu` column, in seconds, hardly moves
   from 0.
3. <kbd>CTRL</kbd>-<kbd>C</kbd> at the prompt goes to the program in the foreground. A command started with `&`
   isn't in the foreground. It has a note group of its own, so the ticker carries on. A reset stops everything,
   the ticker with it.

**Against the rubric.**

* *It works:* it can be started, found and stopped, and it doesn't fill the disk if it's left running.
* *The student's own part:* the student added the delay as an argument, a count of ticks, or an alarm of their
  own.
* *It can be read:* the script's first comment says what it does and how to stop it.
* *It can be explained:* ask what `&` does, and what a task is. The written answer about two tasks and one file is
  the heart of it.

**Expect** forgotten tickers. A week later, three of them may still be running in a student's long-lived emulator.
`ps` at the start of each lesson is a good habit. Expect "which number do I kill?" as well. It's the `{{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}` whose
state is `sleep`. A student who kills the wrong one ends a shell. A new one starts, but whatever was in its memory has
gone. `slay {{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}` ends them all, at both seats.

**Two tickers, one file.** In practice their lines don't get mixed. Each {{hybasic: `PRINT #1` ~ hylang: `append-file` ~ hyforth: `date`}} writes its whole line in one go,
and the file is opened for adding to its end. That's the contrast with `chorus`, where each task writes a *letter*
at a time. Whether tasks tread on each other depends on how big a step each one takes with the thing they share.
That's the whole idea of a lock.

**The challenge** is `race`. Adding 1 takes three steps: read the counter, add 1, and write it back. Suppose one
task is stopped after its read, and another task then reads the same value. Both write back the same number, and
two additions have counted as one. A lock makes the three steps into one. A task that holds it finishes its read,
add and write before any other task can begin.

## Project 6. A Traffic Light

**A model circuit.** Each LED and its resistor go in a line from the header's +5 V to a pin. The LED's long leg,
the anode, goes to the resistor's side. The short leg, the cathode, by the flat on the LED's rim, goes to the pin.

| LED | From | Through | To the header's pin |
|---|---|---|---|
| Red | Pin 2, +5 V | A 2.2K resistor, then the LED | Pin 5, PA2 |
| Amber | Pin 2, +5 V | A 2.2K resistor, then the LED | Pin 6, PA3 |
| Green | Pin 2, +5 V | A 2.2K resistor, then the LED | Pin 7, PA4 |

Nothing goes to pins 3 and 4, which are PA0 and PA1, the I²C bus. Nothing goes to pin 1, ground. The resistor can
be on either side of its LED, as long as each LED has its own.

**Understand it first.**

<!-- if hybasic -->
1. `LIGHTON 2` calls `TELL "2", "0"`. That opens `/dev/gpio/2`, and writes a 0 to it. The LEDs are wired from +5 V to
   the pins. So current flows, and an LED lights, when its pin is *low*.
2. It makes pins 2, 3 and 4 outputs, and switches all three LEDs off. Then the lights start from a known state,
   whatever was there before.
<!-- if hylang -->
1. `(light-on red)` calls `(gpio! 2 0)`, which makes pin 2 an output, and sets it to 0. The LEDs are wired from +5 V to
   the pins. So current flows, and an LED lights, when its pin is *low*.
2. It goes through the three pins, and switches each LED off. That makes each pin an output too. Then the lights
   start from a known state, whatever was there before.
<!-- if hyforth -->
1. `red-pin` leaves 2. `light-on` puts a 0 on top of it. So the stack is `2 0` when `gpio!` makes pin 2 an output, and sets it to 0. The LEDs are wired from +5 V to
   the pins. So current flows, and an LED lights, when its pin is *low*.
2. It switches each LED off, one after another. That makes each pin an output too. Then the lights
   start from a known state, whatever was there before.
<!-- end if -->
3. Red for 4 seconds, then red and amber together for 1, green for 4, amber for 1, and round again.{{hyforth:  With the loop in a word of its own, `stop-go` can be tested once, at the prompt, and it stops.}}

**Before any power goes on,** check each circuit yourself (Topic 4, and the lesson notes for Lab 14). Look for a
resistor for every LED, nothing on the header's pins 3 and 4, and no stray wire across +5 V and ground.

**Against the rubric.**

* *It works:* it runs for five minutes without a mistake in the order, and there's a `lightsoff` for when it's
  stopped.
* *The student's own part:* the student copied the lights where they live, or added a button, or a crossroads.
* *It can be read:* a drawing matches the wiring, and the program's order can be seen at a glance.
* *It can be explained:* ask why each LED needs a resistor, and why it lights on a 0. In the crossroads version,
  look for a student who has *argued* that the two roads can never both be green, and not just watched it for a
  while.

**Expect** an LED in backwards. It simply doesn't light, so turn it round. Expect lights left on, too, when the
program is stopped with <kbd>CTRL</kbd>-<kbd>C</kbd> half way through.

<!-- if hybasic -->
Expect `invalid argument` from a `PRINT #1, P`. A number brings spaces with it, and the driver
doesn't want them. That's why the program uses `LTRIM$(STR$(P))` for a pin's name, and strings for the 0 and the 1.

**A worked change** is `lightsoff.bas`.

```text
' lightsoff.bas - put the traffic light out
FOR P = 2 TO 4
  SHELL "echo 1 >/dev/gpio/" + LTRIM$(STR$(P))
NEXT P
```

**The challenge** puts the order in `DATA` lines. Each has the seconds, and a string with the pins to light. The last
line, with 0 seconds, marks the end, and `RESTORE` goes back to the first.

<!-- listing samples/lights2.bas -->

```text
' lights2.bas - a traffic light whose order is in the DATA lines.  Each one has
' the seconds to wait, and the pins to light: 2 is red, 3 amber, 4 green
FOR P = 2 TO 4
  TELL "ctl", "out" + STR$(P)
NEXT P
DO
  READ SECS, PINS$
  IF SECS = 0 THEN RESTORE : READ SECS, PINS$
  FOR P = 2 TO 4
    PIN$ = LTRIM$(STR$(P))
    IF INSTR(PINS$, PIN$) > 0 THEN TELL PIN$, "0" ELSE TELL PIN$, "1"
  NEXT P
  SLEEP SECS
LOOP
DATA 4, "2"
DATA 1, "23"
DATA 4, "4"
DATA 1, "3"
DATA 0, ""

' Write a line of text into one of the pins' files
SUB TELL (FILE$, TEXT$)
  OPEN "/dev/gpio/" + FILE$ FOR OUTPUT AS #1
  PRINT #1, TEXT$
  CLOSE #1
END SUB
```
<!-- if hylang -->
Expect the 0 and the 1 to be the wrong way round, too. All the lights that should be off are on. The cure belongs in
`light-on` and `light-off`, once each, and not in every line of the loop. That's a good moment to ask what the two
functions are for.

**A worked change** is `lightsoff.hl`.

```text
; lightsoff.hl - put the traffic light out
(use "gpio")
(each {pin {2 3 4}} (gpio! pin 1))
```

**The challenge** puts the order in a list. Each item has the seconds, and then the pins to light. `while` goes through
the whole list again and again.

<!-- listing samples/lights2.hl -->

```text
; lights2.hl - a traffic light whose order is in a list.  Each item has the
; seconds to wait, and the pins to light: 2 is red, 3 amber, 4 green
(use "gpio")
(def {steps} {{4 2} {1 2 3} {4 4} {1 3}})

(while T
  (each {step steps}
    (do
      (each {pin {2 3 4}} (gpio! pin (if (elem? pin (tail step)) 0 1)))
      (sleep (fst step)))))
```

<!-- if hyforth -->
Expect the 0 and the 1 to be the wrong way round, too. All the lights that should be off are on. The cure belongs in
`light-on` and `light-off`, once each, and not in every line of `stop-go`. That's a good moment to ask what the two
words are for. Expect the pin and the level the wrong way round as well. `0 2 gpio!` is about pin 0, which the clock needs.

**A worked change** is `lightsoff.fs`.

```text
\ lightsoff.fs - put the traffic light out
lib gpio
: lights-off ( -- ) 5 2 do i 1 gpio! loop ;
lights-off
```

**The challenge** puts the order in a table. Each row has the seconds, and then a 1 for each light that's on. `item` finds a number in it, by its row and its
column.

<!-- listing samples/lights2.fs -->

```text
\ lights2.fs - a traffic light whose order is in a table.  Each row has the
\ seconds to wait, and then a 1 for each light that's on: red, amber, green
lib gpio  lib facility
create steps
\ seconds  red  amber  green
  4 ,      1 ,  0 ,    0 ,
  1 ,      1 ,  1 ,    0 ,
  4 ,      0 ,  0 ,    1 ,
  1 ,      0 ,  1 ,    0 ,
4 constant rows

: item ( row column -- n ) swap 4 * + cells steps + @ ;
: set-light ( row light -- )            \ Light 1 is on pin 2, and so on
  2dup item  0=  1 and                  \ An LED lights when its pin is 0
  swap 1+ swap gpio!  drop ;
: step ( row -- )
  4 1 do dup i set-light loop
  0 item 1000 * ms ;
: lights ( -- ) begin rows 0 do i step loop again ;

lights
```
<!-- end if -->

A new sequence is a few new {{hybasic: `DATA` lines ~ hylang: items in the list ~ hyforth: rows in the table, and the number of `rows`}}, and nothing else changes. It runs in the emulator too, where `/dev/gpio` is
there to read back. Two seconds after it starts, `cat /dev/gpio/2` shows 0, for red.

## Project 7. Faster, with Machine Code

**Understand it first.**

<!-- if hybasic -->
1. On the manual's Hydra, more than twenty times: 0.7 seconds against 0.02 or 0.03. The short time is only about five of the
   clock's ticks, so it changes a little from run to run.
2. By using two registers together. X is the low byte of a 16-bit count, and Y the high byte.
<!-- if hylang -->
1. On the manual's Hydra, about twelve times: 2.9 seconds against 0.24. About 0.1 of a second of the short time goes on
   starting the program `fast`, so the counting itself is more than twenty times faster.
2. By using two registers together. X is the low byte of a 16-bit count, and Y the high byte.
<!-- if hyforth -->
1. On the manual's Hydra, about four times: 560 thousandths of a second against 150. The clock ticks every 5 thousandths, so the times change a little
   from run to run.
2. By using two registers together. X is the low byte of a 16-bit count, and Y the high byte.
<!-- end if -->
3. `inx` adds 1 to X every time round. `iny` happens only when X goes round from $FF to $00. That's first on the
   256th time round.
4. 10,000 is $2710. The count has reached it when the low byte is $10 and the high byte is $27. X is $10 once in
   every 256 counts, so the routine must also check that Y is $27. Only then is it the right $10.
<!-- if hybasic -->
5. `RREG` copies the registers, as the routine left them, into four HyBASIC variables. `Y * 256 + X`
   puts the two bytes back together, because the high byte is worth 256 times as much.
<!-- if hylang -->
5. The low byte is first, and then the high byte. So the list is `{16 39}`, which is $10 and $27. `(snd xy)` is the high byte,
   and it's worth 256 times as much. 39 × 256 + 16 is 10,000.

<!-- if hyforth -->
5. HyForth keeps its place on the stack in X. If a `code` word doesn't put X back, HyForth looks for its numbers in the wrong place, and the next word goes wrong, or
   the whole program does. The answer goes in the variable `result`. Its low byte is first, and then the high byte, which is the order that the 65C02 and HyForth
   both expect. So `result @` puts the two back together.
<!-- end if -->

**Against the rubric.**

* *It works:* both versions give the same answer, and the student has timed them.
* *The student's own part:* the student wrote a routine of their own, such as the stars or the sum.
* *It can be read:* every line of each routine has a comment.
* *It can be explained:* the routines were run by hand, on paper, before they were typed, and the student can say
  what each register is for.

<!-- if hybasic -->
**Expect** crashes. A machine-code routine that never reaches its `rts`, or that writes where it shouldn't, can
take HyBASIC down with it, and sometimes needs a reset. That's normal at this level, and it's why the
work should be saved before every run. <kbd>CTRL</kbd>-<kbd>C</kbd> stops a HyBASIC loop, but it doesn't stop a
machine-code routine that never ends. <kbd>CTRL</kbd>-<kbd>\\</kbd> does. It ends HyBASIC and the shell too, and a new
shell starts.

**A worked change** passes in the number to count to. The registers arrive already loaded, so the
routine keeps the target in two bytes of a HyBASIC variable, and counts until it gets there.

```text
T = 0
LIMIT = 50000
ASM
count:  stx t + 1       ; The target's low and high bytes, kept in the variable T
        sty t + 2
        ldx #0
        ldy #0
again:  inx
        bne skip
        iny
skip:   cpx t + 1
        bne again
        cpy t + 2
        bne again
        rts
END ASM
CALL ASM count, 0, LIMIT MOD 256, LIMIT \ 256
```

**Counting down** needs no variable to keep the target in. The number arrives in X and Y, and the routine counts from it
to 0. That takes the same number of steps.

```text
ASM
down:   cpx #0          ; Is the low byte 0?
        bne low
        cpy #0          ; ... and the high byte too? Then the count is done
        beq done
        dey             ; The low byte is about to go round from 0 to $FF: take 1 from the high byte
low:    dex
        bra down
done:   rts
END ASM
CALL ASM down, 0, 10000 MOD 256, 10000 \ 256
```

**The biggest X.** A routine that adds 1 to *X* in A gets 22 right, with 253. At 23 the sum is 276, which doesn't
fit in 8 bits. The carry flag, C, tells you, because an `adc` that goes past 255 sets it. This routine stops as
soon as C is set. The program prints X, then A, then the right answer, then C:

<!-- listing samples/sum.bas -->

```text
' sum.bas - add up the numbers 1 to X in A
N = 0
ASM
sum:    stx n + 1       ; The count, kept in N's low byte
        lda #0
again:  clc
        adc n + 1       ; Add the count to A ...
        bcs over        ; ... and stop, with C set, if A went past 255
        dec n + 1       ; One less
        bne again
over:   rts
END ASM
FOR X = 20 TO 24
  CALL ASM sum, 0, X
  RREG A, R, Y, P
  PRINT X; A; X * (X + 1) / 2; P AND 1
NEXT
```

<!-- session
cd /ram
!file samples/sum.bas
-->

```session
/ram> basic sum.bas
 20  210  210  0
 21  231  231  0
 22  253  253  0
 23  5  276  1
 24  8  300  1
```

`RREG` puts X into `R`, not `X`, because `X` is the loop's own variable. Bit 0 of the flags, `P AND 1`, is C.

**The challenge.** For a loop that runs once at start-up, use HyBASIC, since nobody will notice the time. For a
loop over every dot of a picture, all 76,800 of them, use machine code, or the wait is minutes. For a program to
run once and throw away, use HyBASIC, every time. The time that matters is the programmer's.
<!-- if hylang -->
**Expect** crashes. A machine-code program that writes where it shouldn't can stop the Hydra, and then only a reset brings
it back. That's normal at this level, and it's why the work should be saved before every run. A program that never reaches
its `rts` is less trouble, because <kbd>CTRL</kbd>-<kbd>C</kbd> stops it.

Expect `{laps}` where the student meant `[laps]`, too. `(call "./fast" {laps})` gives the program a list with the
*name* `laps` in it, and not its value. `[laps]` works out each item first. And expect a change to
`fast.s` that seems to do nothing, because nobody typed `as fast.s` again.

**Fifty laps, and one.** On the manual's Hydra, the machine code takes 0.11 seconds for one lap, 0.22 for ten, and 0.81 for
fifty. So each lap takes about 0.015 of a second, and the rest, about 0.1, goes on starting the program. For one lap, that's
nearly all of it. hylang takes about 0.3 seconds a lap. To make a task and load a program for a very
small job isn't worth it.

**Letting hylang do it.** With `(use "native")` at the top, `count-to` becomes this:

```text
(native {count-to n} {do =(c 0) (while (< c n) (set! c (+ c 1))) c})
```

It's the same function, and hylang turns it into machine code. Ten laps take about 0.6 seconds: five times as quick as before, but not as quick
as the student's own routine. The compiler has to be ready for any number, and the student's routine keeps its count in two registers and nowhere else. But it took
a minute to write, and it can't stop the Hydra. A team that finds this has a good answer to the challenge, too.

**A worked change** passes in the number of laps. Take out the line `LAPS = 10`, and read a byte in its place:

```text
main:   jsr GETC        ; The number of laps, from the program that ran this one
        sta laps
```

In `fast.hl`, the call becomes `(call "./fast" [laps])`. One byte can hold 255 at most, and 0 would run for 256 laps.
Ask why. `dec` takes 1 from 0, and gets 255.

**Another way to count** goes down to 0, which is easy to test for:

```text
count:  ldx #$10        ; 10,000 is $2710
        ldy #$27
down:   cpx #0          ; Is the low byte 0?
        bne low
        cpy #0          ; ... and the high byte too? Then the count is done
        beq done
        dey             ; The low byte is about to go round from 0 to $FF: take 1 from the high byte
low:    dex
        bra down
done:   rts
```

**The biggest X.** A routine that adds 1 to *X* in A gets 22 right, with 253. At 23 the sum is 276, which doesn't
fit in 8 bits. The carry flag, C, tells you, because an `adc` that goes past 255 sets it. This routine stops as
soon as C is set:

<!-- listing samples/hylang/sum.s -->

```text
; sum.s - add up the numbers 1 to X in A. X comes in as a byte, and A goes back
.include "hydra.inc"
.include "hyx2.inc"

        HYX2_PROGRAM "sum", main

.code
main:   jsr GETC        ; X, from the program that ran this one
        tax
        jsr sum
        jsr PUTC        ; The answer
        rts

sum:    stx n           ; The count, kept in n
        lda #0
again:  clc
        adc n           ; Add the count to A ...
        bcs over        ; ... and stop, with C set, if A went past 255
        dec n           ; One less
        bne again
over:   rts

.bss
n:      .res 1
```

At the prompt, once `call` from `fast.hl` has been typed there, this line prints X, then the routine's answer, then the right one:

<!-- session
cd /ram
!file samples/hylang/sum.s
as sum.s
(fun {call program bytes} {do =(text (sh-out program (str-join (map code-char bytes) ""))) (map char-code (str-chars text))})
-->

```session
/ram> (each {x (range 20 25)} (print x (fst (call "./sum" [x])) (/ (* x (+ x 1)) 2)))
20 210 210
21 231 231
22 253 253
23 5 276
24 8 300
=> NIL
```

A student who wants to see C itself can send it back as a second byte. `php` before the first `jsr PUTC`, and `plp` after it,
keep the flags safe. Then `lda #0` and `rol a` put C in A, and another `jsr PUTC` sends it.

**The challenge.** For a loop that runs once at start-up, use hylang, since nobody will notice the time. For a
loop over every dot of a picture, all 76,800 of them, use machine code, or the wait is long. For a program to
run once and throw away, use hylang, every time. The time that matters is the programmer's.

<!-- if hyforth -->
**Expect** crashes. A `code` word that writes where it shouldn't, or forgets to put X back, can stop the Hydra, and then only a reset brings
it back. That's normal at this level, and it's why the work should be saved before every run.

Expect stars that come out before the words that HyForth printed first. HyForth saves up what it prints, and sends it a line at a time, but `PUTC` prints at once. A
routine that prints its own new line, as the sheet asks, keeps the two apart.

**Fifty laps, and one.** On the manual's Hydra, HyForth takes about 2.8 seconds for fifty laps, and the machine code about 0.74. For one lap it's 55 thousandths
of a second against 15. So the machine code is about four times faster, however many laps there are. For one lap, nobody could tell.

**A worked change** takes the number to count to from the stack:

```text
variable target

code count-to ( n -- )
        lda $22,x       ; The target's low byte ...
        sta {target}
        lda $42,x       ; ... and its high byte
        sta {target}+1
        inx             ; n is off the stack now
        stx {old-x}
        ldx #0
        ldy #0
again:  inx
        bne skip
        iny
skip:   cpx {target}
        bne again
        cpy {target}+1
        bne again
        stx {result}
        sty {result}+1
        ldx {old-x}
        end-code
```

`50000 count-to result @ u.` prints 50000. `u.` is for numbers over 32,767.

**Another way to count** goes down to 0, which is easy to test for. It needs no variable to keep the target in:

```text
code count-down ( n -- )
        ldy $42,x       ; The high byte
        lda $22,x       ; The low byte, which goes in X last
        inx
        stx {old-x}
        tax
down:   cpx #0          ; Is the low byte 0?
        bne low
        cpy #0          ; ... and the high byte too? Then the count is done
        beq done
        dey             ; The low byte is about to go round from 0 to $FF: take 1 from the high byte
low:    dex
        bra down
done:   ldx {old-x}
        end-code
```

**A row of stars** is this. `: triangle ( n -- ) 1+ 1 do i stars loop ;` makes the triangle:

```text
code stars ( n -- )
PUTC = $F950
next:   lda #'*'
        jsr PUTC
        dec $22,x       ; One less to print
        bne next
        inx             ; n is off the stack now
        lda #10         ; A new line
        jsr PUTC
        end-code
```

**The biggest n.** A routine that adds 1 to *n* in A gets 22 right, with 253. At 23 the sum is 276, which doesn't
fit in 8 bits. The carry flag, C, tells you, because an `adc` that goes past 255 sets it. This routine stops as
soon as C is set. The program prints *n*, then the routine's answer, then the right one, then C:

<!-- listing samples/sum.fs -->

```text
\ sum.fs - add up the numbers 1 to n in A
lib asm
variable carry   0 carry !

code sum ( n -- sum )
        lda #0          ; n itself is the count: it's at $22,x
again:  clc
        adc $22,x       ; Add the count to A ...
        bcs over        ; ... and stop, with C set, if A went past 255
        dec $22,x       ; One less
        bne again
over:   sta $22,x       ; The answer goes back in n's place
        lda #0
        rol a           ; C, as a 0 or a 1
        sta {carry}
        end-code

: show ( -- )                   \ n, the routine's answer, the right one, and C
  25 20 do  i .  i sum .  i i 1+ * 2/ .  carry @ . cr  loop ;

show
```

<!-- session
cd /ram
!file samples/sum.fs
-->

```session
/ram> forth sum.fs
20 210 210 0
21 231 231 0
22 253 253 0
23 5 276 1
24 8 300 1
```

**The challenge.** For a loop that runs once at start-up, use HyForth, since nobody will notice the time. For a
loop over every dot of a picture, all 76,800 of them, use machine code. HyForth might do, if nobody minds waiting. For a program to
run once and throw away, use HyForth, every time. The time that matters is the programmer's.
<!-- end if -->

## Project 8. A Game: Catch the Stars

**Understand it first.**

<!-- if hybasic -->
1. `INPUT` waits for a whole line and <kbd>RETURN</kbd>, so the star would hang in the air until the player typed
   one. `INKEY$` looks, and goes on at once, so the star keeps falling whether a key has been pressed or not.
2. It waits `SPEED` seconds for the star's next step. While it waits, it reads the keys and moves the basket. A
   smaller `SPEED` is a shorter wait between steps, so the star falls faster. Each star's `SPEED` is 9/10 of the
   last one's.
3. A SUB's variables are its own (section 25.12). Without `SHARED`, `X`, `H` and `W` inside `BASKET` are new
   variables, all 0. Then `LOCATE 0, ...` stops the program with `illegal function call`.
4. The basket's middle is column `X`, and it covers `X - 1` to `X + 1`. A star in any of those three columns is
   caught.
<!-- if hylang -->
1. The star would hang in the air until somebody pressed a key, because `key` waits for one. `key?` only looks, and goes on
   at once, so the star keeps falling whether a key has been pressed or not.
2. It waits `speed` seconds for the star's next step. While it waits, it reads the keys and moves the basket. A
   smaller `speed` is a shorter wait between steps, so the star falls faster. Each star's `speed` is 9/10 of the
   last one's.
3. `x` can be used everywhere, because `def` made it for the whole program. `press` moves the basket, `basket` draws it and
   `catch` tests it, so they all need the same one. `sy` is `fall`'s own. Nothing else needs it, and each new star
   starts with a new one.
4. The basket's middle is column `x`, and it covers `x - 1` to `x + 1`. A star in any of those three columns is
   caught.
<!-- if hyforth -->
1. The star would hang in the air until somebody pressed a key, because `key` waits for one. `key?` only looks, and goes on
   at once, so the star keeps falling whether a key has been pressed or not.
2. It waits `speed` milliseconds for the star's next step, 10 at a time. While it waits, it reads the keys and moves the basket. A
   smaller `speed` is a shorter wait between steps, so the star falls faster. Each star's `speed` is 9/10 of the
   last one's.
3. `left` and `right` change `x`, `basket` draws with it, and `caught?` tests it, so they all need the same one, from one star to the next. Only `fall` and
   `land` need the star's column. `game` leaves it on the stack for them, and each new star has a new one.
4. The basket's middle is column `x`, and it covers `x - 1` to `x + 1`. `abs` takes away a minus sign, so the test is true when the star is less than 2 columns
   away on either side. A star in any of those three columns is caught.
<!-- end if -->
5. So that the star doesn't leave a trail. The screen keeps whatever was printed on it until something is printed
   over it.

**Against the rubric.**

* *It works:* someone else can play it from what's on the screen, and the screen stays tidy as it's played.
* *The student's own part:* the student chose levels, colours, sounds or a second star.
* *It can be read:* each thing that's drawn has a {{hybasic: SUB ~ hylang: function ~ hyforth: word}} of its own, and the loops are indented.
<!-- if hybasic -->
* *It can be explained:* ask what `INKEY$` gives when no key has been pressed, and why the star is rubbed out.

The "1 star" change is a small `IF`, and a good first one. For the arrow keys, the student needs to find out what
`INKEY$` gives for them, which is two characters. That's worth doing at the prompt first:
`10 K$ = INKEY$ : IF K$ = "" THEN 10`, then `20 PRINT LEN(K$), ASC(K$), ASC(RIGHT$(K$, 1))`.
<!-- if hylang -->
* *It can be explained:* ask what `key?` gives when no key has been pressed, and why the star is rubbed out.

The "1 star" change is a small `if`, and a good first one. For the arrow keys, have the student type `(key)` at the
prompt, and press one. It gives `:left`, which is an atom and not a character. That's worth seeing first.

<!-- if hyforth -->
* *It can be explained:* ask what `key?` leaves when no key has been pressed, and why the star is rubbed out.

The "1 star" change is a small `if`, and a good first one. For the arrow keys, have the student type `lib facility` and `ekey . k-left .` at the
prompt, and press the left arrow. The two numbers are the same. That's worth seeing first.
<!-- end if -->

**Expect** a basket that flickers or lags on a slow terminal, because each move prints a whole row. Expect students
who move the basket by more than one column at a time, and then wonder why it leaves pieces behind. Expect {{hybasic: a SUB written without `SHARED` ~ hylang: `=(` where `set!` was needed, so that a score or a position never changes ~ hyforth: a word that leaves something on the stack every time the star moves, so that the game stops with an error after a while}}. The game's timing is in seconds, so it plays the same on a real Hydra and in the emulator
at **Real time**. At **As fast as it goes**, it plays faster than intended.

**A worked change** adds the arrow keys, and "1 star".

<!-- if hybasic -->
```text
      K$ = UCASE$(INKEY$)
      IF K$ = CHR$(0) + "K" THEN K$ = "J"
      IF K$ = CHR$(0) + "M" THEN K$ = "L"
      ...
IF SCORE = 1 THEN S$ = "star." ELSE S$ = "stars."
LOCATE H + 4, 1 : PRINT "Game over! You caught"; SCORE; S$
```
<!-- if hylang -->
```text
  {(and (elem? k {\j \J :left}) (> x 2)) (do (set! {x} (- x 1)) (basket))}
  {(and (elem? k {\l \L :right}) (< x (- w 1))) (do (set! {x} (+ x 1)) (basket))}
      ...
(print "Game over! You caught" score (if (== score 1) "star." "stars."))
```

<!-- if hyforth -->
```text
    k-left  of left  endof
    k-right of right endof
      ...
: play ( ms -- )
  10 / 0 ?do  key? if ekey press then  10 ms  loop ;
      ...
  0 h 4 + at-xy ." Game over! You caught " score @ .
  score @ 1 = if ." star." else ." stars." then cr ;
```

The first two lines go in `press`, among the other keys.
<!-- end if -->

**The challenge.** On the bitmap (section {{hybasic: 26.6 ~ hylang: 24.7 ~ hyforth: 22.7}}), a star is a {{hybasic: `CIRCLE` ~ hylang: `disc` ~ hyforth: `disc`}} and the basket a {{hybasic: `LINE` ~ hylang: `line` ~ hyforth: `line`}} or a box. Each is
drawn at a position in dots, not in rows and columns. The game's shape stays the same. The one new idea is rubbing
out. The student draws the old star again in the background colour, colour 0, before drawing the new one, just as
the text version prints a space. Look for a {{hybasic: SUB ~ hylang: function ~ hyforth: word}} for each thing that's drawn, with its rubbing out inside it. A
student may make a different game with the same parts: a key read without waiting, a timer, a score, and a {{hybasic: SUB ~ hylang: function ~ hyforth: word}} for
each thing drawn. That meets the challenge just as well.

## Project 9. Secret Codes

**Understand it first.**

<!-- if hybasic -->
1. `Z` is a capital, so `A` is 65, the code of A. `N` is 90 − 65, which is 25, Z's place. Adding the key makes 26.
   `MOD` gives the remainder after dividing by 26, which is 0, and `CHR$(65 + 0)` is `A`. Without `MOD`, a letter moved
   past Z would become a character that isn't a letter at all.
2. It goes through unchanged. `ENCODE$` calls `SHIFT$` only for a character between A and Z, once it's a capital.
3. A value can be used again. It can be put into code a second time, compared with another string, or written to a file.
   Printing can only be read. To put a whole file into code, a program calls `ENCODE$` for each line, and prints the
   answer to another file.
4. The key 3 moves each letter 3 places on, and -3 moves it the same 3 places back. The key 26 moves every letter
   all the way round to itself, so the "code" is the message. 29 is the same as 3, because 29 `MOD` 26 is 3. `N` is less
   than 0 when a letter moves back past A. HyBASIC's `MOD` leaves a negative number negative, so the program adds 26.
5. `3` and `Hi there`. Without the quotes, `ARG$(2)` is just `Hi`, and `there` is `ARG$(3)`. An argument is always a
   string. `VAL` turns `"3"` into the number 3, which `+` and `MOD` need.
<!-- if hylang -->
1. `Z` is a capital, so `a` is 65, the code of A. `n` is 90 − 65, which is 25, Z's place. Adding the key makes 26.
   `mod` gives the remainder after dividing by 26, which is 0, and `(code-char 65)` is `\A`. Without `mod`, a letter moved
   past Z would become a character that isn't a letter at all.
2. It goes through unchanged. `encode` calls `shift` only for a character that `alpha?` says is a letter.
3. A value can be used again. It can be put into code a second time, compared with another string, or written to a file.
   Printing can only be read. To put a whole file into code, a program calls `encode` on the text from `read-file`,
   and gives the answer to `write-file`.
4. The key 3 moves each letter 3 places on, and -3 moves it the same 3 places back. The key 26 moves every letter
   all the way round to itself, so the "code" is the message. 29 is the same as 3, because `(mod 29 26)` is 3. `map` goes
   through the message. It calls its function for each character of the list that `str-chars` makes.
5. `args` is `{"codes.hl" "3" "Hi there"}`. Without the quotes, it has four items, because `Hi` and `there` are two. So
   `(len args)` isn't 3, and the program prints its usage line. An argument is always a string. `val` turns
   `"3"` into the number 3, which `+` and `mod` need.

<!-- if hyforth -->
1. `char Z` leaves 90. `capital?` uses a copy, and is true, so `[char] A` leaves 65 on top: `90 65`. `move-from` puts the 65 aside, and takes it from 90,
   which leaves 25, Z's place. Adding the key makes 26. `round` makes that 0, and the 65 is added back, which is the code of A. Without `round`, a letter moved
   past Z would become a character that isn't a letter at all.
2. It goes through unchanged. `shift` decides, with `capital?` and `small?`. When both are false, the character is still on the stack, and nothing has touched it.
3. The message can be used again. It can be put into code a second time, compared with another string, or written to a file.
   Printing can only be read. To put a whole file into code, a program reads each line into memory, calls `encode` on it, and
   writes it to another file.
4. The key 3 moves each letter 3 places on, and -3 moves it the same 3 places back. The key 26 moves every letter
   all the way round to itself, so the "code" is the message. 29 is the same as 3, because `29 26 mod` is 3. A letter that moves back past A has
   a place less than 0. HyForth's `mod` leaves a negative number negative, so `round` adds 26.
5. `argc` is 3, `1 arg` is `3`, and `2 arg` is `Hi there`. Without the quotes, `argc` is 4, because `Hi` and `there` are two. So
   the program prints its usage line. An argument is always a string. `number-of` turns
   `3` or `-3` into the number that `places` needs.
<!-- end if -->

**Against the rubric.**

* *It works:* someone else's coded message, with its key, comes out as English. A missing argument gives the usage
  line, not an error.
* *The student's own part:* the student chose a decoder, a code breaker, five-letter groups or a keyword code.
* *It can be read:* {{hybasic: the functions are small, each gives a value, and each has a comment saying what it gives. ~ hylang: the functions are small, each gives a value, and each has a comment saying what it gives. ~ hyforth: the words are small, and each has a stack diagram that says what it takes and what it leaves.}}
* *It can be explained:* ask the student to work one letter through `{{hybasic: SHIFT$ ~ hylang: shift ~ hyforth: shift}}` aloud, with a key of their choice.

**Expect** these:

<!-- if hybasic -->
* `type mismatch`, from a function whose name has lost its `$`. A function that gives a string has a name that ends in
  one.
* A function that always gives `""`. Its answer has to be put in its own name, as in `ENCODE$ = OUT$`, before
  `END FUNCTION`.
* A key that isn't a number. `VAL("x")` is 0, so the message comes out unchanged, with no error. Testing for it is a
  good change.
<!-- if hylang -->
* `"PHHW"` joined to nothing else, where the student wanted groups of five. A string can't be changed in place. The program
  has to build a new one from its pieces, with `str-join`.
* A list of characters, such as `{\P \h}`, printed where the student wanted a string. `(str-join l "")` makes the string.
* A key that isn't a number. `(val "x")` is an error, which stops the program. `(try (val (snd args)) 0)` gives 0 in its place.
  Testing for it is a good change.
<!-- if hyforth -->
* A message that's in code when the program goes on to use it again. `encode` changes the message itself. A program that needs the old one too
  must copy it first, with `move`.
* A `?do` loop that reads one letter too many, or one too few. `over + swap` is the pattern to copy. It turns an address and a length into the
  limit and the start.
* A key that isn't a number. `number-of` leaves 0 for `x`, so the message comes out unchanged, with no error. Testing for it is a
  good change.
<!-- end if -->
* An apostrophe inside the quotes. It must be doubled: `'it''s here'` (section 10.3).

<!-- if hybasic -->
**A worked change** is a code breaker that tries every key. With the program loaded, and run once, a line at the prompt
does it. The student reads down the list for the English.

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/codes.bas
LOAD "codes.bas"
RUN
-->

```session
0:/bob> FOR K = 1 TO 25 : PRINT K; ENCODE$("Wkh hdjoh odqgv", -K) : NEXT K
 1 Vjg gcing ncpfu
 2 Uif fbhmf mboet
 3 The eagle lands
 4 Sgd dzfkd kzmcr
 5 Rfc cyejc jylbq
 6 Qeb bxdib ixkap
 7 Pda awcha hwjzo
 8 Ocz zvbgz gviyn
 9 Nby yuafy fuhxm
 10 Max xtzex etgwl
 11 Lzw wsydw dsfvk
 12 Kyv vrxcv creuj
 13 Jxu uqwbu bqdti
 14 Iwt tpvat apcsh
 15 Hvs souzs zobrg
 16 Gur rntyr ynaqf
 17 Ftq qmsxq xmzpe
 18 Esp plrwp wlyod
 19 Dro okqvo vkxnc
 20 Cqn njpun ujwmb
 21 Bpm miotm tivla
 22 Aol lhnsl shukz
 23 Znk kgmrk rgtjy
 24 Ymj jflqj qfsix
 25 Xli iekpi perhw
```
<!-- if hylang -->
**A worked change** is a code breaker that tries every key. With the program loaded, a line at the prompt
does it. The student reads down the list for the English.

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/codes.hl
(load "codes.hl")
-->

```session
0:/bob> (each {k (range 1 26)} (print k (encode "Wkh hdjoh odqgv" (- 0 k))))
1 Vjg gcing ncpfu
2 Uif fbhmf mboet
3 The eagle lands
4 Sgd dzfkd kzmcr
5 Rfc cyejc jylbq
6 Qeb bxdib ixkap
7 Pda awcha hwjzo
8 Ocz zvbgz gviyn
9 Nby yuafy fuhxm
10 Max xtzex etgwl
11 Lzw wsydw dsfvk
12 Kyv vrxcv creuj
13 Jxu uqwbu bqdti
14 Iwt tpvat apcsh
15 Hvs souzs zobrg
16 Gur rntyr ynaqf
17 Ftq qmsxq xmzpe
18 Esp plrwp wlyod
19 Dro okqvo vkxnc
20 Cqn njpun ujwmb
21 Bpm miotm tivla
22 Aol lhnsl shukz
23 Znk kgmrk rgtjy
24 Ymj jflqj qfsix
25 Xli iekpi perhw
=> NIL
```

<!-- if hyforth -->
**A worked change** is a code breaker that tries every key. With the program included at the prompt, one more word
does it. `encode` changes the message where it is, so moving it back 1 place, 25 times over, tries every key. The student reads down the list for the English.

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/codes.fs
include codes.fs
-->

```session
0:/bob> : breaker ( addr n -- ) -1 places !  26 1 do 2dup encode  i . 2dup type cr loop 2drop ;
0:/bob> s" Wkh hdjoh odqgv" breaker
1 Vjg gcing ncpfu
2 Uif fbhmf mboet
3 The eagle lands
4 Sgd dzfkd kzmcr
5 Rfc cyejc jylbq
6 Qeb bxdib ixkap
7 Pda awcha hwjzo
8 Ocz zvbgz gviyn
9 Nby yuafy fuhxm
10 Max xtzex etgwl
11 Lzw wsydw dsfvk
12 Kyv vrxcv creuj
13 Jxu uqwbu bqdti
14 Iwt tpvat apcsh
15 Hvs souzs zobrg
16 Gur rntyr ynaqf
17 Ftq qmsxq xmzpe
18 Esp plrwp wlyod
19 Dro okqvo vkxnc
20 Cqn njpun ujwmb
21 Bpm miotm tivla
22 Aol lhnsl shukz
23 Znk kgmrk rgtjy
24 Ymj jflqj qfsix
25 Xli iekpi perhw
```
<!-- end if -->

<!-- if hybasic -->
**The challenge** is breaking a code with no key. The program counts each letter in an array, finds the biggest count,
and works out how far that letter is from E.

<!-- listing samples/crack.bas -->

```text
' crack.bas - guess the key of a message in Caesar's code.  The commonest letter
' in English is E, so the commonest in a long secret is probably E, moved on
DIM TALLY(25)                           ' How many of each letter: 0 for A ... 25 for Z
TEXT$ = UCASE$(ARG$(1))
FOR I = 1 TO LEN(TEXT$)
  N = ASC(MID$(TEXT$, I, 1)) - ASC("A")
  IF N >= 0 AND N <= 25 THEN TALLY(N) = TALLY(N) + 1
NEXT I
BEST = 0
FOR N = 1 TO 25
  IF TALLY(N) > TALLY(BEST) THEN BEST = N
NEXT N
PRINT "The commonest letter is "; CHR$(ASC("A") + BEST)
PRINT "So the key is probably"; (BEST - 4 + 26) MOD 26
```

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/codes.bas
!file samples/crack.bas
-->

```session
0:/bob> basic codes.bas 11 'Meet me by the tree when the sun sets'
Xppe xp mj esp ecpp hspy esp dfy dped
0:/bob> basic crack.bas 'Xppe xp mj esp ecpp hspy esp dfy dped'
The commonest letter is P
So the key is probably 11
0:/bob> basic codes.bas -11 'Xppe xp mj esp ecpp hspy esp dfy dped'
Meet me by the tree when the sun sets
```
<!-- if hylang -->
**The challenge** is breaking a code with no key. The program counts each letter of the alphabet in turn, keeps the biggest
count, and works out how far that letter is from E.

<!-- listing samples/crack.hl -->

```text
; crack.hl - guess the key of a message in Caesar's code.  The commonest letter
; in English is E, so the commonest in a long secret is probably E, moved on
(def {letters} (str-chars (str-upper (snd args))))
(def {best} 0)                          ; The commonest letter's place: 0 for A ... 25 for Z
(def {most} 0)                          ; How many of it there are
(dotimes {n 26}
  (do
    =(letter (code-char (+ 65 n)))
    =(many (count (fn {c} {== c letter}) letters))
    (if (> many most) (do (set! {most} many) (set! {best} n)))))
(print "The commonest letter is" (+ "" (code-char (+ 65 best))))
(print "So the key is probably" (mod (- best 4) 26))
```

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/codes.hl
!file samples/crack.hl
-->

```session
0:/bob> hylang codes.hl 11 'Meet me by the tree when the sun sets'
Xppe xp mj esp ecpp hspy esp dfy dped
0:/bob> hylang crack.hl 'Xppe xp mj esp ecpp hspy esp dfy dped'
The commonest letter is P
So the key is probably 11
0:/bob> hylang codes.hl -11 'Xppe xp mj esp ecpp hspy esp dfy dped'
Meet me by the tree when the sun sets
```

<!-- if hyforth -->
**The challenge** is breaking a code with no key. The program goes through the message once, and adds 1 to a letter's count each time it comes. Then it finds the
biggest count, and works out how far that letter is from E.

<!-- listing samples/crack.fs -->

```text
\ crack.fs - guess the key of a message in Caesar's code.  The commonest letter
\ in English is E, so the commonest in a long secret is probably E, moved on
lib args
create counts 26 cells allot   counts 26 cells erase
variable best   0 best !                \ The commonest letter's place: 0 for A ... 25 for Z

: upper ( c -- C ) dup [char] a [char] z 1+ within if 32 - then ;
: tally ( c -- )                        \ One more of that letter
  upper [char] A -  dup 0 26 within if cells counts + 1 swap +! else drop then ;
: many ( place -- n ) cells counts + @ ;
: find-best ( -- ) 26 0 do i many best @ many > if i best ! then loop ;

: crack ( addr n -- )
  over + swap ?do i c@ tally loop  find-best
  ." The commonest letter is " best @ [char] A + emit cr
  ." So the key is probably " best @ 4 - 26 + 26 mod . cr ;

1 arg crack
```

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/codes.fs
!file samples/crack.fs
-->

```session
0:/bob> forth codes.fs 11 'Meet me by the tree when the sun sets'
Xppe xp mj esp ecpp hspy esp dfy dped
0:/bob> forth crack.fs 'Xppe xp mj esp ecpp hspy esp dfy dped'
The commonest letter is P
So the key is probably 11
0:/bob> forth codes.fs -11 'Xppe xp mj esp ecpp hspy esp dfy dped'
Meet me by the tree when the sun sets
```
<!-- end if -->

E is letter 4, counting from 0, so the program takes 4 away. {{hybasic: It adds 26 before the `MOD`, for the same reason as `SHIFT$` does. ~ hylang: hylang's `mod` never gives a negative number here, so a letter before E comes out right too. ~ hyforth: It adds 26 before the `mod`, for the same reason as `round` does.}} The sheet's last question has no single answer. A sentence or two is usually enough, but a short
message can have another letter as its commonest, and then the guess is wrong. That's why real code breakers want long
messages.

## Project 10. A Game for Two: Who's Quickest?

**Understand it first.**

<!-- if hybasic -->
1. `ON TIMER(0.5) GOSUB DOT` says what to do every half second, and `TIMER ON` starts it. HyBASIC looks for the event
   between one statement and the next, so the dots come while `FIRSTKEY$` goes round its loop. `SLEEP SECS` would look
   at no keys at all until it ended. And with a timer on, it ends at the first event (section 26.9), so `GO!` would
   always come after one dot.
2. The first time, `""` is good. Nobody was too early, so it's time for `GO!`. The second time, it means that nobody
   has pressed in three seconds.
3. The slower player's key is still waiting to be read. The next round finds it at once, and says "Too soon". The line
   reads what's left over, and throws it away.
4. `TIMER` is the number of seconds since midnight. The program keeps it at `GO!`, and takes that from the time when the
   key came.
5. `TIMER ON` starts the dots, and `TIMER OFF` stops them. Without `TIMER OFF`, they go on through `GO!` and the
   score, and the pause of two seconds between rounds ends at the first of them.
<!-- if hylang -->
1. `(every 0.5 (fn {} {write "."}))` asks for a dot every half second. `await-any` waits for a key, and lets the other events
   happen while it waits. With `(sleep secs)` and then `(key)`, the program wouldn't know that somebody had pressed too early
   until the time was up. And then `key` would wait for ever, if nobody had.
2. The first time, `NIL` is good. Nobody was too early, so it's time for `GO!`. The second time, it means that nobody
   has pressed in three seconds.
3. The slower player's key is still waiting to be read. The next round finds it at once, and says "Too soon". The line
   reads what's left over, and throws it away.
4. `(clock)` is the number of seconds since hylang started. The program keeps it at `GO!`, and takes that from the time when
   the key came.
5. It stops the dots. Without it, they go on through `GO!` and the score. Each new round starts some more, so the dots
   come faster and faster. `run-events` never ends either, because there's still something left to happen.

<!-- if hyforth -->
1. `['] dot 500 every` asks for a dot every half second. `await-event` waits for a key, and lets the other events
   happen while it waits. With `ms` and then `key`, the program wouldn't know that somebody had pressed too early
   until the time was up. And then `key` would wait for ever, if nobody had.
2. The first time, 0 is good. Nobody was too early, so it's time for `GO!`. The second time, it means that nobody
   has pressed in three seconds.
3. The slower player's key is still waiting to be read. The next round finds it at once, and says "Too soon". The line
   reads what's left over, and throws it away.
4. `sys-ticks` leaves the number of ticks since the Hydra started. The program keeps it at `GO!`, and takes that from the number when
   the key came. There are 200 ticks a second, so each one is 5 thousandths of a second.
5. It's the timer's number, and `cancel` stops that timer. Without it, the dots go on through `GO!`. Each new round starts another timer, so the dots
   come faster and faster.
<!-- end if -->

**Against the rubric.**

* *It works:* the game is fair, so the quicker player always wins the point, and the wrong key does no harm.
* *The student's own part:* the student added names, a sound, a `STOP!`, a third player or a best time.
* *It can be read:* {{hybasic: every `SUB` and `FUNCTION` ~ hylang: every function ~ hyforth: every word}} has a comment that says what it's for.
* *It can be explained:* the student can say which parts of the program are going on at the same time, and what each
  one is waiting for.

<!-- if hybasic -->
**Expect** a score that's always 0. `APOINTS` is changed inside a `SUB`, so it must be in the `DIM SHARED` line at the
top. The same goes for a new variable, such as the best time. Expect a `SLEEP` inside `FIRSTKEY$`, put there to save
the processor's time. It makes the game miss keys, or time them badly.

**A worked change** says so when a wrong key is pressed. In `FIRSTKEY$`, the test for a key grows two lines:

```text
    IF K$ = "A" OR K$ = "L" THEN
      FIRSTKEY$ = K$
      EXIT FUNCTION
    ELSEIF K$ <> "" THEN
      PRINT " Wrong key! ";
    END IF
```

**The challenge.** Three numbers are enough to go on with a match: the round, and each player's points. This writes them
to a file, and reads them back. The commas let `INPUT #` tell one number from the next.

```session
0:/> N = 4 : APOINTS = 1 : LPOINTS = 2
0:/> OPEN "/ram/match" FOR OUTPUT AS #1
0:/> PRINT #1, N; ","; APOINTS; ","; LPOINTS
0:/> CLOSE #1
0:/> OPEN "/ram/match" FOR INPUT AS #1
0:/> INPUT #1, A, B, C
0:/> CLOSE #1
0:/> PRINT A; B; C
 4  1  2
0:/> SHELL "test -f /ram/match" : PRINT STATUS
 0
```

The last line shows how the game finds out whether there's an old match. `STATUS` is 0 when the file is there. When
somebody wins, the file should be removed, with `KILL`. Otherwise tomorrow's game starts with a match that's over.
<!-- if hylang -->
**Expect** `sleep` where `nap` was needed. `sleep` stops the whole program, its dots as well. `nap` stops only the function
that calls it, and lets the events go on. Expect a `read-line` for the names put inside `game`, too. While it waits
for a line, nothing else happens. Before `(start {game})`, it does no harm.

**A worked change** says so when a wrong key is pressed, and goes on waiting for the rest of the time:

```text
(fun {first-key secs} {do               ; Who presses first?  NIL: nobody, in that time
  =(until (+ (clock) secs))
  =(left secs)
  =(who NIL)
  (while (and (not who) (> left 0))
    (do
      =(event (await-any {{:keys :press}} left))
      (if event
        (do
          (set! {who} (player (thd event)))
          (if (not who) (write " Wrong key! "))))
      (set! {left} (- until (clock)))))
  who})
```

**The challenge.** Three numbers are enough to go on with a match: the round, and each player's points. This writes them
to a file, and reads them back. The spaces let `str-split` tell one number from the next.

```session
0:/> (def {n} 4)
=> NIL
0:/> (def {points} #({{"A" 1} {"L" 2}}))
=> NIL
0:/> (write-file "/ram/match" n " " (points "A") " " (points "L") "\n")
=> NIL
0:/> (map val (str-split (fst (read-lines "/ram/match")) " "))
=> {4 1 2}
0:/> (exists? "/ram/match")
=> T
```

The last line shows how the game finds out whether there's an old match. When somebody wins, the file should be removed,
with `(remove "/ram/match")`. Otherwise tomorrow's game starts with a match that's over.

<!-- if hyforth -->
**Expect** `ms` or `key` where `await-event` was needed. Both stop the whole program, its dots as well. Expect `accept` for the names put inside
`game`, too. Before `game` runs, it does no harm. Expect a program that stops with `stack underflow` after a few rounds, because one way through `round` leaves less than
the other. Draw the stack for both.

**A worked change** says so when a wrong key is pressed, and goes on waiting for the rest of the time:

```text
variable until-tick
: left ( -- ms )                \ How much of the time is left; 0: none
  until-tick @ sys-ticks - 5 *  0 max ;
: first-key ( ms -- player|0 )
  5 / sys-ticks + until-tick !
  begin left dup while
    keys ev-press await-event if
      player ?dup if exit then  ."  Wrong key! "
    else drop then
  repeat ;
```

**The challenge.** Three numbers are enough to go on with a match: the round, and each player's points. This writes them
to a file, one on a line. A file of numbers is good HyForth, so `include` puts them back on the stack:

```session
0:/> variable match
0:/> : put ( n -- ) 0 <# #s #> match @ write-line throw ;
0:/> : save ( l a round -- )
        s" /ram/match" w/o create-file throw match !
        put put put  match @ close-file throw ;
0:/> 2 1 4 save
0:/> include /ram/match  .s
<3> 4 1 2
0:/> : old? ( -- flag ) s" /ram/match" file-status nip 0= ;
0:/> old? .
-1
```

The last line shows how the game finds out whether there's an old match. When somebody wins, the file should be removed,
with `s" /ram/match" delete-file drop`. Otherwise tomorrow's game starts with a match that's over.
<!-- end if -->

## Project 11. Your Own

This sheet is for the last weeks of the year, a club's project wall, or any student who has finished a project and
wants their own. It has the same parts as the others, with the student writing what the others print.

**Agreeing the idea.** The sheet has an "Idea agreed by" line. Use it. Agree a starting point that's small enough
to work in the first lesson, of ten or twenty lines. Then agree four changes that grow it, each one testable on its
own. The commonest mistake is an idea too big to finish. A text adventure with fifty rooms is a year's work. One
with three rooms and a lamp is a good project. The plan's rows should name what will *work*, not what will be
*worked on*.

**Against the rubric.**

* *It works:* the things the student listed under "What could go wrong" are handled.
* *The student's own part:* this row is easy here. Look instead at whether the student carried out the four
  changes they planned, or replaced them on the way, and why.
* *It can be read:* hold it to the same standard as the other projects, in the language the team chose.
* *It can be explained:* ask what they'd do differently, now that it's done. That question means most here.

**Expect** a plan that changes. That's fine, as long as the student writes down the new plan, and the reason. A
student who gets stuck can fall back on a listing project, with their own idea as its "My
own idea" row.

**The challenge** asks the student to write a sheet for someone else. If it works, keep it. A club's best sheets
are the next year's projects.
