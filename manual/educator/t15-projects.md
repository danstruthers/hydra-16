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
| 2 Turtle Pictures | A word that leaves the turtle somewhere else. It moves the next person's drawing. Each word should end where it began |
| 3 A Round for Two Voices | Voices in different tempos or keys. Agree on both before anybody writes a note |
| 4 Your Own Command | Two functions with one name. The last one read wins, and rc doesn't say so |
| 5 A Program in the Background | A program that somebody left running. Have the team type `ps` at the end of each lesson |
| 6 A Traffic Light | The pair at the script never touching a wire. They must swap at lesson 2 |
| 7 Faster, with Machine Code | A crash at the Hydra that stops all four. New routines are tried on the emulator first |
| 8 A Game: Catch the Stars | Four changes to one loop. Give each its own `SUB`, and one line in the loop that calls it |
| 9 Secret Codes | The breakers seeing the makers' key. Keep it off the SD card |
| 10 Who's Quickest? | Only two of the four playing. Swap after each game |
| 11 Your Own | One keen student with the whole program in their head. The contract on the sheet gives each student a part before anybody types |

Each sheet's box gives one figure of lessons, the same as Topic 2's table. Where Topic 2 gives a range, the sheet
plans for the lower figure and says "one more for the challenge". The milestones in each sheet's plan add up to the
lower figure.

## Project 1. A Quiz

**Understand it first.**

1. It's the number of questions. `READ COUNT` takes it, and the loop runs that many times. Add a question, and the
   4 must become a 5, or the new one is never asked. A better design, and a good extension, is to end the data
   with a marker, such as `"end"`, and loop until it's read.
2. So that capitals don't matter. `65c02` and `65C02` both count.
3. `INPUT` treats a comma as the end of an answer, so "Paris, France" is two answers where it wants one. It says
   `?Redo from start`, and asks again. `LINE INPUT` takes the whole line, commas and all.

**Against the rubric.**

* *It works:* it copes with a blank answer, and with spaces round an answer (`LTRIM$` and `RTRIM$`).
* *The student's own part:* the questions are about something the student cares about, and the messages have a
  voice.
* *It can be read:* the `DATA` lines are laid out so that a question can be added without reading the program.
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

**The challenge** puts the questions in a file. Each line holds a question, a `|` and its answer. The program
takes the file's name as its argument, `ARG$(1)` (section 24.3).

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

## Project 2. Turtle Pictures

**Understand it first.**

1. 120 degrees for a triangle, and 60 for a hexagon. On its way round any closed shape, the turtle turns through a
   full circle, 360 degrees. So each corner is 360 divided by the number of sides. In `polygon`, that's
   `360 over /`.
2. For `60 4 polygon`:

| The word | The stack afterwards |
|---|---|
| To begin with | 60 4 |
| `360` | 60 4 360 |
| `over` | 60 4 360 4 |
| `/` | 60 4 90 |
| `swap` | 60 90 4 |
| `0` | 60 90 4 0 |
| `do` | 60 90, because the loop has taken the 4 and the 0 |

3. It chooses the pen's colour from the loop's count. `i 15 mod` runs from 0 to 14 and round again, and `1+` makes
   that 1 to 15. Without the `1+`, one square in fifteen would be drawn in colour 0, which is black, and wouldn't be
   seen.

**Against the rubric.**

* *It works:* each word leaves the stack as its diagram says, so a picture can be drawn twice in a row.
* *The student's own part:* the student planned the picture, rather than stumbled on it.
* *It can be read:* words are built on words, each with a stack diagram. For example, `flower` uses `square`, which
  uses `polygon`.
* *It can be explained:* ask for the stack, a word at a time, through one of the student's own words.

**Expect** stack trouble inside loops. A word that leaves a number behind each time round overflows the stack by
the end of a flower. The cure is the stack diagram, checked against the word a step at a time, as in the table
above.

**Worked changes.**

```text
: star ( size -- ) 5 0 do dup fd 144 rt loop drop ;
: spiral ( turn -- ) 100 1 do i 2 * fd dup rt loop drop ;
cs 80 star
cs 91 spiral
```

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
4. 73 is the flute and 71 the clarinet. These are General MIDI's numbers, counted from 0 (section 15.4).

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

**The challenge** is done here in HyBASIC. `play -o` makes the song file. `SHELL` starts `play` in the
background, with `&`, so the program goes on at once (section 24.3). At `#tempo 120`, a four-beat bar takes 2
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

The words follow the first voice. On a real Hydra, check it by ear. If the words run ahead of the music or behind
it, change the `SLEEP`.

## Project 4. Your Own Command

**Understand it first.**

1. `$*` is the list of the script's arguments, and `$#*` is how many there are. It's 0 when `jot` is typed alone.
2. It runs `date`, and puts its output into the line as words, the date and the time. `>>` adds the line to the
   end of the notebook. `>` would empty the notebook first, every time.
3. Into `/ram/bin`. New files in `/bin` go to the RAM disk, and are gone at the next reset. To keep the command,
   make the directory `/sd/0/bin` and put the script there. It joins `/bin` when the namespace is next built. That
   happens at a reset, or straight away with the command `newns`.

**Against the rubric.**

* *It works:* it's sensible when the notebook doesn't exist yet, and it still runs by name after a reset.
* *The student's own part:* the student chose the options, or wrote a second command of their own for the
  challenge.
* *It can be read:* a first comment says how to use the command, and there's a usage message.
* *It can be explained:* ask what `$#*` is, and why the command is still there tomorrow.

**Expect** the usage message to want quotes. In rc, `[` and `]` make a pattern, and `[-n]` would be replaced by the
name of any file in the current directory that it matched. When nothing matches, rc leaves the word alone, so the
mistake hides until it bites. Keep the message in quotes. It's a good moment to ask what else rc has been doing to
their words all along.

**A worked change** adds three options and a usage line:

<!-- listing samples/jot2 -->

```text
#!/bin/rc
# jot - a notebook.  jot words ... adds a line; jot alone shows them all;
# jot -n counts them; jot -l shows the last five; jot -f word finds the ones with a word in
book=/sd/0/bob/notebook
if(~ $#* 0) {
	cat $book
	exit
}
switch($1){
case -n
	wc -l <$book
case -l
	tail -5 $book
case -f
	grep $2 $book
case -*
	echo 'usage: jot [-n] [-l] [-f word] [words ...]'
case *
	echo `{date} $* >>$book
}
```

<!-- session
mkdir /sd/0/bob
cd /ram
!file samples/jot2
rc jot2 Feed the cat
rc jot2 Buy solder
-->

```session
/ram> rc jot2 -n
      2
/ram> rc jot2 -f solder
2026-10-12 09:42:28 Buy solder
/ram> rc jot2 -z
usage: jot [-n] [-l] [-f word] [words ...]
```

**The challenge** here is `backup`, one of the sheet's ideas. `` `{date} `` gives two words, the date and the
time, and `$today(1)` is the first of them. `>[2]/dev/null` hides `mkdir`'s complaint when a directory is already
there.

<!-- listing samples/backup -->

```text
#!/bin/rc
# backup - copy everything in /sd/0/bob into a directory named after today's date
today=`{date}
dir=/sd/0/backup/$today(1)
mkdir /sd/0/backup $dir >[2]/dev/null
cp /sd/0/bob/* $dir
echo copied to $dir
```

<!-- session
mkdir /sd/0/bob
cd /ram
!file samples/backup
echo hello >/sd/0/bob/a.txt
echo there >/sd/0/bob/b.txt
-->

```session
/ram> rc backup
copied to /sd/0/backup/2026-10-12
/ram> ls /sd/0/backup/2026-10-12
a.txt
b.txt
```

`mkdir` complains when the directory is there already, so the script hides its errors. A student may ask first instead,
with `test`: `if(test ! -d $dir) mkdir -p $dir`. That's as good, and it doesn't hide other errors.

## Project 5. A Program in the Background

**Understand it first.** The ticker is one line of `ps`. It's an `rc`, running the script, in the state `sleep`.
There's no task for `date` or `sleep`. They're bank programs, which `rc` runs inside its own task, as the shell
runs `ps` (section 7.5). So the script's task spends nearly all its time asleep, in `sleep`'s five seconds.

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

**Expect** forgotten tickers. A week later, three of them may still be running in a student's long-lived
emulator. `ps` at the start of each lesson is a good habit. Expect "which number do I kill?" as well. It's the
`rc` task's number, the one on the ticker's line.

**Two tickers, one file.** In practice their lines don't get mixed. Each `date` writes its whole line in one go,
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

1. `on 2` writes a 0 to `/dev/gpio/2`. The LEDs are wired from +5 V to the pins. So current flows, and an LED
   lights, when its pin is *low*.
2. It makes pins 2, 3 and 4 outputs, and switches all three LEDs off. Then the lights start from a known state,
   whatever was there before.
3. Red for 4 seconds, then red and amber together for 1, green for 4, amber for 1, and round again.

**Before any power goes on,** check each circuit yourself (Topic 4, and the lesson notes for Lab 14). Look for a
resistor for every LED, nothing on the header's pins 3 and 4, and no stray wire across +5 V and ground.

**Against the rubric.**

* *It works:* it runs for five minutes without a mistake in the order, and there's a `lightsoff` for when it's
  stopped.
* *The student's own part:* the student copied the lights where they live, or added a button, or a crossroads.
* *It can be read:* a drawing matches the wiring, and the script's order can be seen at a glance.
* *It can be explained:* ask why each LED needs a resistor, and why it lights on a 0. In the crossroads version,
  look for a student who has *argued* that the two roads can never both be green, and not just watched it for a
  while.

**Expect** an LED in backwards. It simply doesn't light, so turn it round. Expect lights left on, too, when the
script is stopped with <kbd>CTRL</kbd>-<kbd>C</kbd> half way through.

**A worked change** is `lightsoff`.

```text
#!/bin/rc
# lightsoff - put the traffic light out
for(p in 2 3 4) echo 1 >/dev/gpio/$p
```

**The challenge** puts the order in a list. Each item is a quoted string of the seconds, then the pins to light.
`` `{echo $s} `` splits an item into words. `step` takes the first word as the seconds and `shift`s it away, which
leaves the pins.

<!-- listing samples/lights2 -->

```text
#!/bin/rc
# lights2 - a traffic light whose order is a list at the top.  Each item is the
# seconds to wait, then the pins to light: 2 is red, 3 amber, 4 green
seq=('4 2' '1 2 3' '4 4' '1 3')
fn on { echo 0 >/dev/gpio/$1 }
fn off { echo 1 >/dev/gpio/$1 }
fn step {
	secs=$1
	shift
	for(p in 2 3 4) off $p
	for(p in $*) on $p
	sleep $secs
}
for(p in 2 3 4) { echo out $p >/dev/gpio/ctl; off $p }
while(~ 1 1) for(s in $seq) step `{echo $s}
```

A new sequence is a new `seq` line, and nothing else changes. It runs in the emulator too, where `/dev/gpio` is
there to read back. Two seconds after it starts, `cat /dev/gpio/2` shows 0, for red.

## Project 7. Faster, with Machine Code

The sheet has two routes in, HyBASIC and HyForth. Both race the same routine, so the questions are the same.

**Understand it first.**

1. On the manual's Hydra, the HyBASIC route shows about twenty-seven times, with 0.7 seconds against a fortieth of a
   second. The HyForth route shows about five or six times, with 19 or 20 ticks against 3 or 4. HyForth's own loop is about
   seven times faster than HyBASIC's to begin with.
2. By using two registers together. X is the low byte of a 16-bit count, and Y the high byte.
3. `inx` adds 1 to X every time round. `iny` happens only when X goes round from $FF to $00. That's first on the
   256th time round.
4. 10,000 is $2710. The count has reached it when the low byte is $10 and the high byte is $27. X is $10 once in
   every 256 counts, so the routine must also check that Y is $27. Only then is it the right $10.
5. In HyBASIC, `RREG` copies the registers, as the routine left them, into four HyBASIC variables. `Y * 256 + X`
   puts the two bytes back together, because the high byte is worth 256 times as much. In HyForth, after `sys` the
   stack holds A, X, Y and the flags, with the flags on top. `drop` takes the flags away, `256 * +` does the same
   sum as HyBASIC's, and `nip` drops A from under the count.

**Against the rubric.**

* *It works:* both versions give the same answer, and the student has timed them.
* *The student's own part:* the student wrote a routine of their own, such as the stars or the sum.
* *It can be read:* every line of each routine has a comment.
* *It can be explained:* the routines were run by hand, on paper, before they were typed, and the student can say
  what each register is for.

**Expect** crashes. A machine-code routine that never reaches its `rts`, or that writes where it shouldn't, can
take HyBASIC or HyForth down with it, and sometimes needs a reset. That's normal at this level, and it's why the
work should be saved before every run. <kbd>CTRL</kbd>-<kbd>C</kbd> stops a HyBASIC loop, but it doesn't stop a
machine-code routine that never ends. <kbd>CTRL</kbd>-<kbd>\\</kbd> does. It ends HyBASIC and the shell too, and a new
shell starts. On the HyForth route, a routine that jumps to its own labels fails when it's loaded. That's because
`as -b` assembles it for $0800, and it runs wherever `code` is. Routines made of relative branches, like
`count.s`, are safe.

**A worked change**, in HyBASIC, passes in the number to count to. The registers arrive already loaded, so the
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

**The same, in HyForth.** There's no variable to keep the target in, so the routine counts *down* from it to 0.
That takes the same number of steps.

<!-- listing samples/down.s -->

```text
; down.s - count down to 0 from the number in X (the low byte) and Y (the high
; byte): as many steps as counting up to it.  as -b down.s makes down
down:   cpx #0          ; Is the low byte 0?
        bne low
        cpy #0          ; ... and the high byte too? Then the count is done
        beq done
        dey             ; The low byte is about to go round from 0 to $FF: take 1 from the high byte
low:    dex
        bra down
done:   rts
```

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/down.s
-->

```session
0:/bob> as -b down.s
0:/bob> lib hydra
0:/bob> create code 32 allot
0:/bob> s" down" r/o open-file throw value fd
0:/bob> code 32 fd read-file throw .
13
0:/bob> fd close-file throw
0:/bob> : timed ( n -- ) sys-ticks swap  code 0 rot 256 /mod sys  2drop 2drop  sys-ticks swap - . ." ticks" cr ;
0:/bob> 10000 timed
3 ticks
0:/bob> 30000 timed
8 ticks
```

`256 /mod` splits the number into its low byte, for X, and its high byte, for Y.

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

## Project 8. A Game: Catch the Stars

**Understand it first.**

1. `INPUT` waits for a whole line and <kbd>RETURN</kbd>, so the star would hang in the air until the player typed
   one. `INKEY$` looks, and goes on at once, so the star keeps falling whether a key has been pressed or not.
2. It waits `SPEED` seconds for the star's next step. While it waits, it reads the keys and moves the basket. A
   smaller `SPEED` is a shorter wait between steps, so the star falls faster. Each star's `SPEED` is 9/10 of the
   last one's.
3. A SUB's variables are its own (section 23.12). Without `SHARED`, `X`, `H` and `W` inside `BASKET` are new
   variables, all 0. Then `LOCATE 0, ...` stops the program with `illegal function call`.
4. The basket's middle is column `X`, and it covers `X - 1` to `X + 1`. A star in any of those three columns is
   caught.
5. So that the star doesn't leave a trail. The screen keeps whatever was printed on it until something is printed
   over it.

**Against the rubric.**

* *It works:* someone else can play it from what's on the screen, and the screen stays tidy as it's played.
* *The student's own part:* the student chose levels, colours, sounds or a second star.
* *It can be read:* each thing that's drawn has a SUB of its own, and the loops are indented.
* *It can be explained:* ask what `INKEY$` gives when no key has been pressed, and why the star is rubbed out.

The "1 star" change is a small `IF`, and a good first one. For the arrow keys, the student needs to find out what
`INKEY$` gives for them, which is two characters. That's worth doing at the prompt first:
`10 K$ = INKEY$ : IF K$ = "" THEN 10`, then `20 PRINT LEN(K$), ASC(K$), ASC(RIGHT$(K$, 1))`.

**Expect** a basket that flickers or lags on a slow terminal, because each move prints a whole row. Expect students
who move the basket by more than one column at a time, and then wonder why it leaves pieces behind. Expect a SUB
written without `SHARED`. The game's timing is in seconds, so it plays the same on a real Hydra and in the emulator
at **Real time**. At **As fast as it goes**, it plays faster than intended.

**A worked change** adds the arrow keys, and "1 star".

```text
      K$ = UCASE$(INKEY$)
      IF K$ = CHR$(0) + "K" THEN K$ = "J"
      IF K$ = CHR$(0) + "M" THEN K$ = "L"
      ...
IF SCORE = 1 THEN S$ = "star." ELSE S$ = "stars."
LOCATE H + 4, 1 : PRINT "Game over! You caught"; SCORE; S$
```

**The challenge.** On the bitmap (section 24.6), a star is a `CIRCLE` and the basket a `LINE` or a box. Each is
drawn at a position in dots, not in rows and columns. The game's shape stays the same. The one new idea is rubbing
out. The student draws the old star again in the background colour, colour 0, before drawing the new one, just as
the text version prints a space. Look for a SUB for each thing that's drawn, with its rubbing out inside it. A
student may make a different game with the same parts: a key read without waiting, a timer, a score, and a SUB for
each thing drawn. That meets the challenge just as well.

## Project 9. Secret Codes

**Understand it first.**

1. `Z` is a capital, so `a` is 65, the code of A. `n` is 90 − 65, which is 25, Z's place. Adding the key makes 26.
   `mod` gives the remainder after dividing by 26, which is 0, and `code-char` of 65 + 0 is `\A`. Without `mod`, a
   letter moved past Z would become a character that isn't a letter at all. `mod` also works for a negative key.
   `(mod -1 26)` is 25, so a letter moved back past A goes round to Z.
2. It goes through unchanged. In `encode`, the function given to `map` tests `(alpha? c)`, and anything that isn't
   a letter is given back as it is.
3. A value can be used again. It can be put into code a second time, compared with another string, written to a
   file, or tried at the prompt. Printing can only be read. It's the same advice as section 21.16's times table:
   functions give values, and the caller prints.
4. The key 3 moves each letter 3 places on, and -3 moves it the same 3 places back. The key 26 moves every letter
   all the way round to itself, so the "code" is the message. 29 is the same as 3, because 29 `mod` 26 is 3.
5. `{"codes.hl" "3" "Hi there"}`. That's the file's name as it was typed, then each argument as a string. The key
   arrives as the string `"3"`, and `val` turns it into the number 3, which `+` and `mod` need.

**Against the rubric.**

* *It works:* someone else's coded message, with its key, comes out as English. A missing argument gives the usage
  line, not an error.
* *The student's own part:* the student chose a decoder, a code breaker, five-letter groups or a keyword code.
* *It can be read:* the functions are small, each gives a value, and each has a comment saying what it gives.
* *It can be explained:* ask the student to work one letter through `shift` aloud, with a key of their choice.

**Expect** these, which every hylang beginner meets here:

* `t` can't be a name, because hylang reads it as `T`, true. `=(t ...)` says `'set' cannot define non-symbols`.
* A character can't be a hash's key. hylang says `Unsupported key type Character`. Turn it into a string first,
  with `(+ "" c)`.
* A key that isn't a number gives `Error: 'val': "x" isn't a number`. Catching it with `try` (section 21.13) is a
  good change.
* An apostrophe inside rc's quotes must be doubled: `'it''s here'` (section 8.3).
* A long function typed at the prompt is cut short at 127 characters (section 13.2). Put it in the file instead.

**A worked change** is a code breaker that tries every key. The message is moved back by each key in turn, and the
student reads down the list for the English.

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/codes.hl
hylang
(load "codes.hl")
-->

```session
hylang> (fun {crack text} {each {k (range 1 26)} (print k (encode text (- 0 k)))})
=> NIL
hylang> (crack "Wkh hdjoh odqgv")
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

**The challenge** is breaking a code with no key. `tally` counts each letter in a hash, with the letters as
strings. `commonest` finds the letter with the biggest count, and `guess-key` measures how far it is from E.

<!-- listing samples/crack.hl -->

```text
; crack.hl - break a Caesar code without its key.  The commonest letter in
; English is e, so the commonest letter in a long secret is probably e, moved
; on by the key.  It needs codes.hl's encode: (load "codes.hl") first

(fun {tally text} {do                       ; A hash: each letter, and how many
  =(h (hash-create))
  (each {c (str-chars (str-lower text))}
    (if (alpha? c)
      (do =(k (+ "" c))
          (hash-put h [k (+ 1 (?? (h k) 0))]))))
  h})

(fun {commonest h} {do                      ; The letter with the biggest count
  =(ks (hash-keys h))
  =(most .(max (map (fn {k} {h k}) ks)))
  (find (fn {k} {== (h k) most}) ks)})

(fun {guess-key text} {do                   ; How far e has moved
  =(c (fst (str-chars (commonest (tally text)))))
  (mod (- (char-code c) (char-code \e)) 26)})
```

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/codes.hl
!file samples/crack.hl
hylang
(load "codes.hl")
(load "crack.hl")
-->

```session
hylang> (tally "Hello there")
=> <hash>{{"h" 2} {"e" 3} {"l" 2} {"o" 1} {"t" 1} {"r" 1}}
hylang> (def {secret} (encode "Meet me by the tree when the sun sets" 11))
=> NIL
hylang> secret
=> "Xppe xp mj esp ecpp hspy esp dfy dped"
hylang> (guess-key secret)
=> 11
hylang> (encode secret (- 0 (guess-key secret)))
=> "Meet me by the tree when the sun sets"
```

The sheet's last question has no single answer. A sentence or two is usually enough, but a short message can have
another letter as its commonest, and then the guess is wrong. That's why real code breakers want long messages. A
student who tries the breaker on a whole file will find it slow. hylang takes many seconds over a file as long as
`/rom/README`.

## Project 10. A Game for Two: Who's Quickest?

**Understand it first.**

1. `=(dots (every 0.5 ...))` asks for them. It makes a timer, whose function prints one dot. `run-events` calls that
   function. It can, because `await-any`, in `first-key`, stops only the game, not the program. With `(sleep secs)`,
   nothing else would get a turn. There'd be no dots, and no look at the keys until the time was up. Then `(key)` would
   wait for ever if nobody pressed.
2. The first time, `NIL` is good. Nobody was too early, so it's time for `GO!`. The second time, it means that nobody
   has pressed in three seconds.
3. The slower player's key is still waiting to be read. The next round finds it at once, and says "Too soon". The line
   reads what's left over, and throws it away.
4. `(clock)` is the time in seconds since hylang started. The program notes it at `GO!`, and takes that from the time
   when the key came.
5. `(start {game})` runs the game until it first waits, which is the `nap` before round 1. `(run-events)` does the
   waiting, and goes on with the game each time. Without it, the program prints its first line and comes to its end,
   and the prompt is back.

**Against the rubric.**

* *It works:* the game is fair, so the quicker player always wins the point, and the wrong key does no harm.
* *The student's own part:* the student added names, a sound, a `STOP!`, a third player or a best time.
* *It can be read:* every function has a comment that says what it's for.
* *It can be explained:* the student can say which parts of the program are going on at the same time, and what each
  one is waiting for.

**Expect** `'pause': there's no prompt round it`. It means that `nap` or `await-any` was called outside the `start`.
Often that's in a handler, or at the prompt, when a function was being tried by itself. `(start {round 1})` and then
`(run-events)` tries one round. Expect a `sleep` where a `nap` was meant, too. It works, but the dots stop.

**A worked change** mends the wrong keys. In the starting listing, `await-any` ends at *any* key, so an <kbd>X</kbd> in
the middle of the dots brings `GO!` at once. This `first-key` goes on waiting, for whatever is left of the time:

```text
(fun {first-key secs} {do               ; Who presses first?  NIL: nobody, in that time
  =(end (+ (clock) secs))
  =(who NIL)
  (while (and (not who) (< (clock) end)) (do
    =(event (await-any {{:keys :press}} (max 0 (- end (clock)))))
    (if event (set! {who} (player (thd event))))))
  who})
```

**The challenge.** The points are a hash, and `freeze` writes a hash as text. The two lines below that use `freeze` and
`thaw` are the heart of it. The rest is asking `(exists? "/sd/0/bob/match")` when the game starts, and removing the
file when somebody has won.

```session
hylang> (def {points} #({{"A" 1} {"L" 2}}))
=> NIL
hylang> (write-file "/ram/match" (freeze points))
=> NIL
hylang> (def {points} (thaw (read-file "/ram/match")))
=> NIL
hylang> (points "L")
=> 2
```

## Project 11. Your Own

This sheet is for Shape D's term 3, a club's project wall, or any student who has finished a project and wants
their own. It has the same parts as the others, with the student writing what the others print.

**Agreeing the idea.** The sheet has an "Idea agreed by" line. Use it. Agree a starting point that's small enough
to work in the first lesson, of ten or twenty lines. Then agree four changes that grow it, each one testable on its
own. The commonest mistake is an idea too big to finish. A text adventure with fifty rooms is a year's work. One
with three rooms and a lamp is a good project. The plan's rows should name what will *work*, not what will be
*worked on*.

**Against the rubric.**

* *It works:* the things the student listed under "What could go wrong" are handled.
* *The student's own part:* this row is easy here. Look instead at whether the student carried out the four
  changes they planned, or replaced them on the way, and why.
* *It can be read:* hold it to the same standard as the other projects, in the language the student chose.
* *It can be explained:* ask what they'd do differently, now that it's done. That question means most here.

**Expect** a plan that changes. That's fine, as long as the student writes down the new plan, and the reason. A
student who gets stuck can fall back on a listing project in the same language, with their own idea as its "My
own idea" row.

**The challenge** asks the student to write a sheet for someone else. If it works, keep it. A club's best sheets
are the next year's projects.
