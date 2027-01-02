# Topic 5. Lesson by Lesson

Here are notes for each of the Companion's twenty-six labs. Each says what the lab is really for, how to open it,
where students get stuck, and what to ask at the end. The answers are in Part Three.

## The shape of a lab lesson

The same shape works for nearly all of them, in a 50-minute lesson:

| Minutes | What | Why |
|---|---|---|
| 5 | **Open** with a demonstration or a question, at the front. Each lab's notes suggest one | To give the lab a reason |
| 5 | **Predict.** Students read the first table of the lab, and fill in the "guess" column, in pencil, before touching a key | The guess is where the learning is. A wrong guess, corrected by the machine, sticks |
| 25 | **Do.** Students work through the steps. You circulate, and call a change of jobs at about 12 minutes | So that nobody watches for a whole lesson |
| 10 | **Questions**, in writing. Two are marked **Alone**, for each student in silence. The team shares out the rest, one each, and explains them to each other | To find out who understood, and who only typed |
| 5 | **Close.** One student shows one thing, you ask the closing question, and students write the exit ticket | To hear it said aloud, and to see who has it |

Each sheet has a **Your team** box, for four students at one Hydra. It says who does what, and which steps to share
out. Topic 3 says what to look for in each job. For students with a computer each, or in twos, leave the box out.

Every lab's core fits this shape, in one lesson. A sheet's core is its steps up to an **EXTRA STEPS** box, or all its
steps if it has none. Students who reach the box go on to the Questions, and leave out any marked **Extra**. Where a
course has a second lesson for the lab, it opens with a two-minute recap, and then has the extra steps, the Extra
questions and the ★ challenge. The extras are optional. Lab 3's core is the one that takes two lessons, and an **END
OF LESSON ONE** box marks where the first ends. Each note below starts with its lab's lessons, and which steps are
core.

Every sheet's core has a prediction and an exit ticket, and some have a box for saving work:

* **A prediction.** One core step asks for a guess before any typing, in a "My guess" column or with the words
  "First, guess". Topics 11 to 14 answer each guess, and give the guesses students usually make.
* **"Before you go"**, the exit ticket: one short question, built from the lab's closing question below. Each
  note gives its answer. Read the tickets after the lesson. A minute's sorting shows who has the idea, and what to
  open the next lesson with.
* **A "Save your work" box**, where work has to last until the next lesson. It says what to copy to the SD card.
  On the web emulator, it also says to press **Save card**, and next time **Load…**. The words are the same on
  every sheet.

**At a shared Hydra**, four students have a job each, and the last five minutes include the end-of-lesson routine. So
ask for the exit ticket while the Recorder is running it. Topic 3 has the jobs and the routine.

Two habits make the difference between a class that learns from labs and a class that types them:

* **Pencils down, then keys.** Insist that the prediction is written first.
* **"What did it say, exactly?"** When a student says "it doesn't work", don't look at the screen. Ask them to
  read you the message. Nine times in ten, reading it aloud is the fix.

Reading comes before the lesson, not during it. The Companion names the sections. Set them as homework, and open
with a two-minute check that they were read.

## Labs 1 to 3: meeting the Hydra

### Lab 1. Meet the Computer

**Lessons:** one. Every step is core.

**It's for** the vocabulary (processor, memory, bus, ROM, RAM), and hexadecimal, which everything later leans on.

**Open with** a real board, or the manual's Figure 1-1 on the projector, and the question "which of these chips is
the computer?" (None of them is. All of them are.)

**Watch for** hex, which is new and slippery. The commonest error is reading `$10` as ten. Have the class count
aloud from `$08` to `$12`. Students who convert by long division get lost. The manual's way, a hex digit for each
four bits, is quicker and safer.

**Close with** "why do programmers bother with hex at all?" (Because two hex digits are exactly one byte.)

**Exit ticket:** "Why do programmers bother with hex at all, when the computer works in binary?" The answer: each
hex digit is exactly four bits, so two hex digits make one byte. Hex is binary, written short.

### Lab 2. A Hydra on Your PC

**Lessons:** one. Every step is core.

**It's for** getting every student to a prompt, and the one fact that saves a term's work: where files survive.

**Open with** nothing. Let them open the file and watch the start-up messages scroll. Then ask what they noticed.

**Watch for** the experiment in step 4. Students skip remaking the files after a reset, and then report that the
SD card "lost" one. Step 4 is also where the lesson's main point lands, so don't let it be rushed. Take the
class's results on the board.

**Before the lesson**, read Topic 3's warning about browser storage, and decide how students will keep their
cards.

**Close with** "where will you keep your work, from now on?"

**Exit ticket:** the same question. The answer: on the SD card, in `/sd/0`, and never only in `/ram`. On the web
emulator, also in a copy of the card made with **Save card**, which step 7 practises.

### Lab 3. First Steps

**Lessons:** two, for the core. The first ends after step 4, where the sheet says so. Every step is core.

**It's for** everything else. A student who can't do this lab can't do any other. Its core takes two lessons
because the cores of later labs need the editor and a directory of the student's own. The first lesson is
commands and their mistakes, steps 1 to 4. The second is the other programs' prompts, the editor, the SD card and
`chorus`, steps 5 to 8, and then the Questions. Keep each opening short.

**Open with** a deliberate mistake at the projector: type `dat`, and ask the class what the Hydra is telling you.
Establish at once that an error message is information, not a telling-off.

**Watch for:**

* Capitals. Students arriving from phones type `Ls` and `Date`. The Hydra says `not found`, and they conclude that
<!-- if hybasic -->
  the Hydra is broken. HyBASIC's own words, such as `PRINT`, work in capitals or small letters. Commands are always in
  small letters.
* A line that starts with a number. A student who types `2 + 3` gets no answer at all. HyBASIC has kept it, as line 2 of
  a program. Teach the whole class `LIST`, to see what's been kept, and `NEW`, to throw it away. Half of them will meet
  this by accident within the week.
<!-- if hylang -->
  the Hydra is broken. Commands are always in small letters, and so are hylang's own words, such as `print`.
* An expression that isn't finished. A student who leaves out a `)` gets a prompt of spaces, which ends with the bracket
  that's missing. Everything they type after that is taken as part of the expression. <kbd>CTRL</kbd>-<kbd>C</kbd> doesn't get
  them out. Teach the whole class to look at the prompt, and to type the bracket that it shows. Half of them will meet
  this by accident within the week.
<!-- if hyforth -->
  the Hydra is broken. Commands are always in small letters. HyForth's own words work in either, but teach small letters for them too.
* A definition that isn't finished. A student who leaves out a `;` loses the prompt, and every line after that starts further in.
  HyForth takes everything they type as part of the definition. Teach the whole class that no prompt means "type `;`". Half of them
  will meet this by accident within the week.
* Spaces. `2 3+ .` and `."Hello"` are both wrong, because HyForth tells one word from the next by the spaces, and by nothing else.
<!-- end if -->
* `edit`. Some terminals and browsers grab <kbd>CTRL</kbd>-<kbd>O</kbd> or <kbd>CTRL</kbd>-<kbd>W</kbd> for
  themselves. Try the editor on the students' own computers beforehand. In the web emulator, click in the console
  first.
* Whose directory. Each student makes a directory with their own name in step 7. The sheets call it `bob`. Check that
  all four are there, with `ls /sd/0`, and that nobody has made one called `bob` who isn't Bob.
* Saving into `/ram`. They will. Let one student lose a file to a reset, in public, early. It's the cheapest
  lesson of the course.

**Close with** "you've typed a command and nothing happens. What three things do you try?"

**Exit ticket:** the same question, at the end of lesson two. The answer: <kbd>CTRL</kbd>-<kbd>C</kbd>, to stop the
program; <kbd>CTRL</kbd>-<kbd>D</kbd>, to end the typing a program like `cat` is waiting for; and a look at the
prompt, to see which program is listening. {{hybasic: A student who adds that the line started with a number, so HyBASIC kept it, ~ hylang: A student who adds that a prompt of spaces means an unfinished expression ~ hyforth: A student who adds that no prompt at all means an unfinished definition}}
has thought about it well.

**Lesson one's ticket** is the sheet's question 4, which the END OF LESSON ONE box asks for: "You type a command,
and the Hydra says `not found`. Give three things that might be wrong." Topic 11 has the answer. A student who
names only spelling has the idea. One who also names capitals, or a missing path, has it fully.

## Labs 4 to 9: inside HydraOS

### Lab 4. From Power to Prompt

**Lessons:** one, for the core, steps 1 to 4. Steps 5 and 6 are extra, for a second lesson.

**It's for** the idea of a task, and the picture of the system as a few programs co-operating.

**Open with** the terminal emulator at the projector, and <kbd>CTRL</kbd>-<kbd>A</kbd> <kbd>S</kbd>: every task and
what it's doing, live. Or with `top` on any Hydra.

**Watch for** the task numbers in step 4. The number to kill is whatever *their* `ps` shows for `sleep`. It's 3 on the
manual's Hydra, where tasks 1 and 2 are the two consoles' shells. With two pairs at work, there are two `sleep`s, 3
and 4, and only the "parent" column says whose is whose. Killing the other console's shell does no lasting harm: the
kernel starts `init` again, and `init` becomes a new shell. But whoever was typing there loses the program they hadn't
saved. Show it once at the front, on your own Hydra, and ask why another shell came.

The reading, Chapter 9, is the hardest in Part Two. Don't set section 9.4 for everyone. The lab and its questions
need only 9.1 to 9.3 and 9.5.

**Close with** "is the Hydra really doing sixteen things at once?" (No. It does one thing at a time, with two
hundred turns a second.)

**Exit ticket:** "Is the Hydra really doing sixteen things at once? How do you know?" The answer: no. It has one
processor, which runs one task at a time, and the kernel can give another task its turn on every tick, 200 times a
second (section 9.3). And `ps` listed only a few tasks, not sixteen, most of them idle.

### Lab 5. Talking to the Shell

**Lessons:** one, for the core, steps 1 to 3. Steps 4 to 6 are extra, for a second lesson.

**It's for** the two kinds of line that the shell takes, and then redirection and pipes: the grammar of a command line.

**Open with** a question: "how many programs does the Hydra have?" Take guesses, then type
`ls /rom/bin | wc -l`, and let the answer raise the next question: what was that `|`?

**Watch for:**

<!-- if hybasic -->
* Which of the two is listening. `PRINT pets + 1` prints 4, because it's HyBASIC, which knows about `pets`. `echo pets
  + 1` prints the words back, because it's a command. A command knows nothing of HyBASIC's variables. It's worth
  asking the whole class to explain that pair.
* A misspelt `PRINT`. The line isn't HyBASIC's any more, so rc gets it, and says `not found`. The message looks as if a
  file is missing.
* Quotes. HyBASIC's strings go in double quotes, and a command's in single ones.
<!-- if hylang -->
* Which of the two is listening. `(+ pets 1)` gives 4, because it's hylang, which knows about `pets`. `echo pets
  + 1` prints the words back, because it's a command. A command knows nothing of hylang's names. It's worth
  asking the whole class to explain that pair.
* A forgotten parenthesis. `print pets` isn't hylang's any more, so rc gets it, and says `not found`. The message looks as
  if a file is missing. hylang's own message, for a word it doesn't know, is `Unbound Symbol`. So the message says
  which of the two was listening.
* Quotes. hylang's strings go in double quotes, and a command's in single ones.
<!-- if hyforth -->
* Which of the two is listening. `pets @ 1+ .` prints 4, because it's HyForth, which knows about `pets`. `echo pets @ 1+`
  prints the words back, because it's a command. A command knows nothing of HyForth's words. It's worth
  asking the whole class to explain that pair.
* A misspelt first word. The line isn't HyForth's any more, so rc gets it, and says `not found`. The message looks as if a
  file is missing. HyForth's own message, for a word it doesn't know later in the line, is the word and a `?`. So the message says
  which of the two was listening.
* Quotes. HyForth's strings start with `s"` and a space, and end with `"`. A command's go in single quotes.
<!-- end if -->
* **The limit on pipes,** in the manual's section 10.7. Each program in a pipeline is a task, and there are sixteen
  tasks for everything. That leaves six on the manual's Hydra, with a shell at each console, and nine on one with no
  Vera X. One program more gets `no free task`. Nothing breaks: the rest of the line runs without it, and the answer
  is wrong or missing. It's a good moment to run `ps` and count.

**Close with** "what's the difference between `>` and `|`?"

**Exit ticket:** the same question. The answer: `>` sends a program's output to a file, and `|` sends it into
another program.

### Lab 6. Scripts

**Lessons:** one, for the core, steps 1 to 4. Steps 5 and 6 are extra, for a second lesson.

**It's for** joining the two halves of what they know: a {{language}} program that runs commands, and then becomes a command
itself. It comes after Lab 20, because it needs {{hybasic: a `FOR` loop, `IF` ~ hylang: names, `if` ~ hyforth: definitions, `do`, `if`}} and strings.

**Open with** "what do you type most often? Wouldn't you rather type one word?"

**Watch for:**

* The first line. `#!/bin/{{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}` must be the very first line of the file, with nothing before it, not even a space.
  Without it, the Hydra gives the script to rc, which makes no sense of it.
<!-- if hybasic hylang -->
* The space in {{hybasic: `"ls " + D$` ~ hylang: `(+ "ls " d)`}}. Without it, the command is `ls/rom`, and there's no such thing. Question 2 asks about it.
<!-- if hyforth -->
* The libraries. A script starts with HyForth's own words, and not the shell's. So it needs `lib hydra` for `sh`, and `lib shell` for
  `sh-out` and `setenv`, though the prompt has the second of those already. Question 2 asks about it.
* `."` at the prompt. It works only in a definition, so lines that print are in words of their own.
<!-- end if -->
* The name. `tour` works as a command. `tour.{{hybasic: bas ~ hylang: hl ~ hyforth: fs}}` would too, but only with its whole name.
* Step 5's question has a sting. The script copied to `/bin` is really in `/ram/bin`, so it's gone at the next
  reset. Let them find that out, and then teach `/sd/0/bin`, which is part of `/bin` too, and is on the card. The class's
  card has one. On a card without it, `mkdir` makes it, and it joins `/bin` after a reset or a `newns`.

**Close with** "when is a script better than a line typed at the prompt?" (When you'll want it tomorrow, or when it's
too long to type twice.)

**Exit ticket:** "What does the line `#!/bin/{{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}` do, at the top of a file?" The answer: it says which program runs
the rest of the file. So the file can be run by its name, like any command.

### Lab 7. The Tree of Files

**Lessons:** one. Every step is core.

**It's for** paths, and the Hydra's best idea: one tree of names for everything.

**Open with** a drawing on the board of the tree as far as the class can dictate it from Lab 3, and add to it as
the lesson goes.

**Watch for** relative paths. `cd ../songs` is the first time many students meet `..`, and the commonest wrong
picture is that `..` means "back to where I was before". It means "the directory above".

Step 6 (`bind`) is the conceptual high point. A student who sees that `/mnt` showed the songs *without anything
being copied* has understood what a name is. Then the other seat's `/mnt` is still empty, on the same computer at the
same moment. Make sure both pairs look, because question 5 is about it.

**Close with** "is `/dev/time` a file?" (It behaves like one. That's all "file" means, here.)

**Exit ticket:** "Is `/dev/time` a file? Why do you think so?" The answer: yes, in the way that matters. `cat`
reads it like any other file. It isn't on a disk: a driver makes up its text each time it's read.

### Lab 8. Two Consoles, and Windows

**Lessons:** one. Every step is core.

**It's for** seeing multitasking, rather than being told about it. It needs Lab 4's tasks, so do it straight after Lab
4 if you can. From then on, students know what the other seat is.

**Open with** two windows side by side at the projector, a slow command running in one while you type in the
other.

**Watch for** the quotes in step 1. Without them, the shell takes `#` as the start of a comment, and gets no file name.

**Watch for** the window key, too. <kbd>CTRL</kbd>-<kbd>]</kbd> is awkward on some keyboard layouts. On many European
layouts, `]` needs another modifier key. A few terminal programs also take the key for themselves, so try it on the
students' machines first. Pressing it twice sends one through to the program (section 12.3).

Students with small browser windows can't see tiled windows properly. Set the console's size to at least 80
columns first.

**Close with** "you have two windows. How many shells are running? How many tasks?"

**Exit ticket:** "You have two windows. How many shells are running? How could you check?" The answer: two, one in
each window. `ps` shows a `{{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}` task for each. On the manual's Hydra it shows a third, for the Vera X's screen, which
has a window and a shell of its own. {{hybasic: With `ps` itself, that makes eleven tasks: ~ hylang: With `ps` itself, that makes eleven tasks: ~ hyforth: HyForth runs `ps` in its own task, so that makes ten:}}

<!-- if hybasic -->
<!-- session
new-window
-->

```session
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         19.1     0  kernel
   1  event   -          0.1     1  basic
   2  event   -          0.1     2  basic
   3  ready    4         0.0     4  ps
   4  wait    -          0.0     4  basic
  10  sleep   -          0.3    10  cons
  11  event   -          0.1    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.3    15  storage
```
<!-- if hylang -->
<!-- session
new-window
-->

```session
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         14.0     0  kernel
   1  event   -          4.4     1  hylang
   2  event   -          4.1     2  hylang
   3  ready    4         0.0     4  ps
   4  wait    -          4.1     4  hylang
  10  sleep   -          0.3    10  cons
  11  event   -          0.1    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          2.0    15  storage
```

<!-- if hyforth -->
<!-- session
new-window
-->

```session
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         18.8     0  kernel
   1  event   -          0.2     1  forth
   2  event   -          0.2     2  forth
   4  ready   -          0.1     4  forth
  10  sleep   -          0.3    10  cons
  11  event   -          0.1    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          2.1    15  storage
```
<!-- end if -->

### Lab 9. A Command Hunt

**Lessons:** one. Every step is core.

**It's for** learning to look things up: the skill that outlasts every particular command.

**Open with** nothing but the rule: the manual is allowed, asking the teacher is not.

**Watch for** students who guess options from other systems, such as `head -n 3` or `grep -r`. The Hydra's commands
are smaller than Linux's, and the usage line is the authority. Type the command wrongly, and it prints its usage.

This lab works well as a race in pairs, one with the manual and one at the keyboard, swapping at half time.

**Close with** "which command did you find that you didn't know you wanted?"

**Exit ticket:** "Name one command you found today that you didn't know you wanted. What would you use it for?"
Any honest answer with a use is right. For example: `xd`, to see a file's bytes; `slay`, to stop a program by its
name; or `top`, to see what's busy.

## Labs 10 to 14: devices

### Lab 10. Devices Are Files

**Lessons:** one, for the core, steps 1 to 5. Steps 6 and 7 are extra, for a second lesson.

**It's for** the idea that reading and writing files is the *only* interface there is.

**Open with** `echo b115200 >/dev/serctl` on a real Hydra at the projector, and watch the terminal turn to
nonsense. Then change the terminal's speed, and it comes back. A device was reconfigured by writing a word into a
file.

**Watch for** the shared pins in step 4. The pair that only reads sees the other pair's 1 and 0, from another shell.
Ask how the news got there. (One driver looks after the pins, for the whole Hydra.)

**Watch for** step 5, the escape sequences. They must be typed *exactly*. The usual casualties are the `[`, and the
`m` at the end of each number. If a colour won't go away, {{hybasic: `PRINT E$; "[0m"` puts it right. If `E$` has gone, the line prints the codes as text, so type the step's first line again. ~ hylang: `(print "\e[0m")` puts it right. ~ hyforth: `lib facility`, and then `plain`, puts it right.}}

**Close with** "what would you have to know to control a device nobody's told you about?"

**Exit ticket:** "What would you need to know to control a device that nobody has told you about?" The answer: the
names of its files in `/dev`, and the words its control file understands. Reading the control file shows its
settings, and the driver's errors say when a word is wrong.

### Lab 11. Disks

**Lessons:** one. Every step is core.

**It's for** what "saving" really means: where bytes go, how much room they take, and what survives.

**Open with** the question "your file is two bytes long. How much room does it take up?" and let step 3 answer.

**Watch for** the emulator. Its SD card "is" a file on the PC, and students ask whether it's real. It's a good
question. The honest answer is that the Hydra can't tell, and that this is what "emulate" means.

**Before the lesson**, start the PC tool with the team's folder, for step 7. This lab makes the first weekly copy, so
that every student has done it once. After that, the Recorder does it (Topic 3). Classes on the web emulator use
**Save card**.

**Close with** "which of the Hydra's disks would you trust with your project? In what order?"

**Exit ticket:** the same question. The answer: the SD card first, because it keeps its files when the power is
off. A copy of it, made with **Save card** or kept on a PC, is better still. The RAM disks lose everything at
every start. The ROM disk can't be written at all.

### Lab 12. Sound

**Lessons:** one, for the core, steps 1 to 4. Steps 5 to 8 are extra, for a second lesson.

**It's for** fun, mostly, and it earns its place, because it's the lab that students show their friends.
Underneath, it's about representing something that isn't a number, such as a tune, as numbers and text.

**Open with** `play /rom/songs/scom.zsm`, loud.

**Watch for:**

* No sound. In the web emulator the **Sound** button must be pressed, because browsers won't play sound until the
  user clicks. The speed must be **Real time**. On a real Hydra, check the plug is fully in J26.
* Headphones. Insist.
* The two pairs on one chip. The PC's pair must type 4 where the sheet says 0. If they forget, the two seats change
  each other's instrument, or `play` says `channels busy`. Two teams near each other need headphones even more.
* Bars that don't add up, in step 6. A student whose two voices drift apart has miscounted beats: have them
  count each bar aloud.

Students who play an instrument will race ahead. Pair them with those who don't, and let the musician dictate
while the other types.

**Close with** "what's the difference between writing down a tune and recording one?" (The score, and the ZSM
file: a description, and a list of events.)

**Exit ticket:** "What's the difference between writing a tune down and recording it?" The answer: writing it
down, in MML or a score, describes the music: which notes, how long, and on which instrument. A recording keeps
what happened, moment by moment. The Hydra's kind is a ZSM file, which holds every value written to the sound
chips, and when (section 17.7).

### Lab 13. Pictures

**Lessons:** one, for the core, steps 1 to 4. Steps 5 to 7 are extra, for a second lesson.

**It's for** coordinates, and again the same idea: a picture described in text.

**Open with** the question "where is the point (0, 0)?" Most will say the bottom left, from mathematics. On a
screen it's the top left, and *y* grows downwards.

**Watch for** both pairs typing. There's one Vera X screen, and the last `clear` wins. One pair draws, and the other
sketches what's coming. That's the better job of the two, because a wrong sketch shows the mistake at once.

**Watch for** the house in step 5. Students who plan on squared paper first finish in half the time of those who
type and hope. Hand out squared paper.

When the bitmap goes on, the console's text becomes 40 columns wide. It isn't broken, and `bitmap off` puts it
back. A second lesson that starts with the bitmap gone turns it on again first, with the first two lines of step 3.

**Close with** "why keep the drawing as a file of commands, when you could save the picture?"

**Exit ticket:** "Why keep a drawing as a file of commands, when you could keep the picture?" The answer: the file
is short, and each line is one shape, so you can change it with the editor and draw it again. A script, or a
program in any language, can make one. A picture is only dots.

### Lab 14. Pins, and the System's Own Files

**Lessons:** one, for the core, steps 1 to 6. Steps 7 and 8 are extra, for a second lesson.

**It's for** two things. Part A is the moment when software moves the physical world. Part B shows the operating
system through its own files.

**Open with** an LED on the front-bench Hydra, lit by `echo 0 >/dev/gpio/2` at the projector.

**Watch for:**

* The team that splits. While the power is off for step 3, the other pair can do step 6 on the web emulator, at the PC.
  In the next lesson they swap, so that everybody has wired the LED once.
* The wiring. Keep the power *off* while wiring. Check each circuit before its power goes on, for an LED straight
  across a pin and ground with no resistor, or a wire that shorts +5 V to ground. The manual's caution in section
  19.1 is not decoration.
* "It lights when I write 0." Yes. The LED is wired from +5 V to the pin, so the pin has to go *low* to light it.
  The manual explains why: a pin can sink more current than it can supply. It's worth five minutes at the board.
* On an emulator, Part A stops at step 2. Those students go straight to Part B, and do all of it in the core.

The core runs to step 6, so that it has both halves of the lab: a pin that lights an LED, and a task seen
through `/proc`. A class with wiring to do will be short of time. Have the circuits checked as they're built, not
at the end.

**Close with** "the LED, the clock and the task list are all files. What isn't a file, on the Hydra?"

**Exit ticket:** "The LED's pin is a file. Name two other things on the Hydra that you've used as files." The
answer: any two. For example: the clock, `/dev/time`, and the count of ticks, `/dev/ticks` (Labs 4 and 7); the
serial port's settings, `/dev/serctl` (Lab 10); and the sound driver, `/dev/sndctl` (Lab 12). A student on an
emulator, who did Part B, can name `/proc` and `/env`.

## Labs 15 to 23: numbers and programming

### One language, and two extras

<!-- if hybasic -->
This edition of the guide has one language, **HyBASIC**. It's the shell as well, so nobody has to learn a second
language to run a program. It's a gentle start, with readable programs, and exact fractions that delight mathematics
teachers. Labs 20, 21 and 22 teach it, and Lab 6 uses it for scripts. The numbers on the sheets aren't the order to do
them in. Lab 20 comes before Labs 6 and 10, and Topic 2 has the whole order.

**Labs 16 to 19 and Lab 23 are extras.** They're for a student who has finished, or for a class with weeks in hand, and
nothing else in the course needs them.

* **HyForth**, in Labs 16 and 17, shows most plainly that a language is a *way of thinking*. It has a shell of its own,
  which the sheets start with `forth -l`.
* **hylang**, in Labs 18 and 19, is for a student with a mathematical bent. Its ideas, such as functions as values,
  lists and recursion, are the ones a later computer science course will build on.
* **Lab 23** sets all three side by side.
<!-- if hylang -->
This edition of the guide has one language, **hylang**. It's the shell as well, so nobody has to learn a second
language to run a program. It has few rules, and every one of them is used in the first lesson: the function comes first,
and its arguments follow. Its fractions are exact, which delights mathematics teachers. Its ideas, such as functions as
values, lists and recursion, are the ones a later computer science course will build on. Labs 20, 21 and 22 teach it, and
Lab 6 uses it for scripts. The numbers on the sheets aren't the order to do them in. Lab 20 comes before Labs 6 and 10,
and Topic 2 has the whole order.

**The parentheses are the price.** Beginners lose more time to them than to anything else, and nearly all of it in the first
two lessons. Three habits help. Type a `)` straight after its `(`, and then fill in between. Count them from the inside
out, with a finger. And in a program, use `edit`, and move the lines in, so that the shape can be seen.

**Labs 16 to 19 and Lab 23 are extras.** They're for a student who has finished, or for a class with weeks in hand, and
nothing else in the course needs them.

* **HyForth**, in Labs 16 and 17, shows most plainly that a language is a *way of thinking*. It has a shell of its own,
  which the sheets start with `forth -l`.
* **HyBASIC**, in Labs 18 and 19, is a BASIC, the kind of language that most home computers of the 1980s started in. It's
  written as steps, one under another, and a student who has hylang will see how differently the same job can be put.
* **Lab 23** sets all three side by side.

<!-- if hyforth -->
This edition of the guide has one language, **HyForth**. It's the shell as well, and the one that every Hydra starts with, so
nobody has to learn a second language to run a program. It's small enough to know all of it. It shows more plainly than any
other how a computer works: numbers go on a stack, and words take them off. And it's quick, seven times as quick as hylang or more. Labs 20, 21 and 22 teach it, and Lab 6 uses it for scripts. The numbers on the sheets aren't the
order to do them in. Lab 20 comes before Labs 6 and 10, and Topic 2 has the whole order.

**The stack is the price.** Nothing in a line of HyForth says which number a word will take. The student has to know what's on
the stack. Three habits help. Draw the stack on paper, beside each word, for as long as it's useful. Write a stack diagram for every
word, and keep its promise. And test each word at the prompt, with `.s` after it, before writing the next one.

**Its numbers are the other.** A whole number goes up to 32,767, and then wraps round. There are no fractions, and `10 4 /` is 2. Most
of the course never needs more, and where it does, the sheets say so. Section 22.8 has HyForth's library for bigger numbers.

**Labs 16 to 19 and Lab 23 are extras.** They're for a student who has finished, or for a class with weeks in hand, and
nothing else in the course needs them.

* **HyBASIC**, in Labs 16 and 17, is a BASIC, the kind of language that most home computers of the 1980s started in. It's
  written as steps, one under another, and a student who has HyForth will see how differently the same job can be put.
* **hylang**, in Labs 18 and 19, is for a student with a mathematical bent. Its ideas, such as functions as values,
  lists and recursion, are the ones a later computer science course will build on.
* **Lab 23** sets all three side by side.
<!-- end if -->

Topic 13 has the answers to them all.

### Lab 15. Numbers and Bases

**Lessons:** one. Every step is core.

**It's for** breaking the belief that a computer's numbers are the calculator's numbers.

**Open with** "what's 0.1 + 0.2?" Have someone try it in a spreadsheet, or in another language, if one's to
hand, and then on the Hydra.

**Watch for** the quotes around `calc`'s sums. Without them, the shell takes `*` and `(` for its own, and the
error comes from rc, not from `calc`.

**Close with** "is a third a number the Hydra can hold exactly? Is the square root of two?"

**Exit ticket:** the same question. The answer: a third, yes. The Hydra keeps it as the fraction 1/3, so 1/3 × 3
is exactly 1. The square root of two, no. Its decimals never end, so `sqrt 2` is cut off at the precision that
`calc -d` sets (step 3).

**The second challenge** makes a small spreadsheet with `sheet`, and then asks "what if?" with `sheet -p`. It suits a pair who
have finished early. It also makes a good lesson of its own, with a budget that the class cares about. The manual's
Chapter 13 has the keys, the menu and the formulas. A team that gets tired of typing formulas can look up **Fill** there. To open
a team's sheet in a spreadsheet on the PC, save it under a name that ends in `.csv`. If the class's card is an older one, it has
no `sheet`.

<!-- if hybasic hylang -->
### Lab 16. HyForth: The Stack

**Lessons:** an extra lab. One, for the core, steps 1 to 3. Steps 4 to 6 are extra, for a second lesson.

**It's for** the stack: a simple idea that takes an hour to believe.

**Open with** a real stack: five numbered cards or plates. Act out `1 2 3 swap` with a volunteer. Then act out
`+`, with the volunteer taking two cards and putting one back. It looks childish, and it works on university
students too.

**Watch for:**

* Missing spaces: `2 3+`. The message `3+ ?` is HyForth's "I don't know that word".
* Leftovers. A student whose answers are wrong "for no reason" has numbers on the stack from an earlier line.
  Teach `.s` as the first thing to type when puzzled.
* Step 1's table is the lab. Don't let them type before they've filled in the guesses.

**Close with** "why doesn't Forth need brackets?"

**Exit ticket:** "Write (2 + 3) × 4 in Forth. Why doesn't Forth need the brackets?" The answer: `2 3 + 4 *`, which
leaves 20. The order of the words is the order things are done in. Each word takes its numbers from the stack, so
nothing needs grouping, and no rule says which sum comes first.

### Lab 17. HyForth: Decisions, Loops and Programs

**Lessons:** an extra lab. One, for the core, steps 1 to 5. Steps 6 and 7 are extra, for a second lesson.

**It's for** building a program out of small tested words: the most transferable habit in programming.

**Open with** FizzBuzz, played aloud round the room, to 30. Then: "how would you teach the Hydra to play?"

**Watch for:**

* `if` typed at the prompt, which gives `if: compile only`. Decisions and loops live inside definitions.
* Stack imbalance across `if` ... `else` ... `then`, where one branch uses the number and the other doesn't. The
  cure is the stack diagram. Have them write one for every word, and check both branches against it.
* `do` loops with the limit and the start the wrong way round.

**Close with** "you've written `triangle` using `stars`. Which did you test first? Why?"

**Exit ticket:** the same question. The answer: `stars`, because `triangle` is made from it. Once `stars` works,
any fault in `triangle` must be in the new part. That's the habit the lab is for.

<!-- if hylang hyforth -->
### Lab {{hylang: 18 ~ hyforth: 16}}. HyBASIC: First Programs

**Lessons:** an extra lab. One, for the core, steps 1 to 6. Step 7 is extra, for a second lesson.

**It's for** the fundamentals: a variable, a sequence, a loop, a decision, input and output.

**Open with** a three-line program that asks your name and insults you politely. Then change one line, in front
of them, and run it again. The edit-run cycle is the lesson.

Step 6 is about choosing what to test. Ages 17 and 18 show whether line 30 is right, and 12 and 40 don't. Ask for the
two numbers before anybody runs it.

**Watch for:**

* `AGE = AGE + 1` read as an equation ("that's impossible"). Say "becomes", never "equals".
* A variable's name misspelled. It isn't an error in BASIC: the new name is a new variable, worth 0. The
  symptom is a mysterious 0.
* Students who learned to renumber by retyping. Show them that a line typed again replaces the old one, and
  that `EDIT` exists.

**Close with** "what's the difference between `PRINT A` and `PRINT "A"`?"

**Exit ticket:** the same question. The answer: `PRINT A` prints the value of the variable `A`, which is 0 if it's
never been given one. `PRINT "A"` prints the letter A.

### Lab {{hylang: 19 ~ hyforth: 17}}. HyBASIC: Bigger Programs

**Lessons:** an extra lab. One, for the core, steps 1 to 3. Steps 4 to 7 are extra, for a second lesson.

**It's for** structure: loops that end on a condition, data in arrays, and procedures.

**Open with** the question "how many times do you have to double 1 to pass a million?" Take guesses. (Twenty.)

**Watch for** whose variable it is. The variables of a `SUB` or a `FUNCTION` are its own (the manual's section
25.12). So a student who adds to `TOTAL` inside a `SUB` finds the main program's `TOTAL` unchanged, and decides
that HyBASIC is broken. `SHARED TOTAL` in the `SUB` is one cure. The better one is to pass the value in, and give
the answer back with a `FUNCTION`.

The lab's programs have no line numbers. They're kept in files, and run from the shell with `basic file.bas`. Make
that the class's habit from this lab on.

**Close with** "what does a `SUB` give you that copying out the same lines each time doesn't?"

**Exit ticket:** the same question. The answer: one place to mend it or change it, values passed in when it's
called (`BOX 3, 5`), and variables of its own, which can't spoil the rest of the program's.

The core is the three programs in files: a `DO` loop, an array filled from `DATA`, and a `SUB`. The string
functions and the `FUNCTION` are extra. Students who type slowly can be given the three files on a card image
(Topic 3), and spend the lesson changing them.

<!-- if hybasic hyforth -->
### Lab 18. hylang: Expressions and Functions

**Lessons:** an extra lab. One, for the core, steps 1 to 4. Steps 5 to 7 are extra, for a second lesson.

**It's for** the idea of a *value*: everything you type is worth something.

**Open with** `(+ 1 2 3 4 5)`, and "what's odd about that plus sign?"

**Watch for:**

* Parentheses, of course. Teach counting them from the inside out, and teach the prompt of spaces as the sign
  of one missing.
* Braces against parentheses in `fun`. The body goes in braces because it mustn't be worked out yet. A body in
  parentheses gives `Unbound Symbol 'n'` at once, which is baffling until explained.
* `(square)` returning a function. Students think it's an error. It's one of the best ideas in the language,
  and a quick student can be set loose on it.

**Close with** "what's the value of `(def {x} 5)`? And of `x`, afterwards?"

**Exit ticket:** the same question. The answer: `(def {x} 5)` is worth `NIL`, as every `def` in step 3 showed.
Afterwards, `x` is worth 5.

### Lab 19. hylang: Lists, Decisions and Programs

**Lessons:** an extra lab. One, for the core, steps 1 to 5. Steps 6 and 7 are extra, for a second lesson.

**It's for** working on a whole collection at once, and for recursion.

**Open with** "add up the numbers from 1 to 100", by any means, timed. Then `(sum (range 1 101))`.

**Watch for** recursion without a stopping case. `fact` without its `if` runs until memory is gone. Ask every
student, of every recursive function: "which line stops it?"

**Close with** "you wrote no loop in step 3. Where did the loop go?"

**Exit ticket:** the same question. The answer: into `range`, `sum` and `map`. They go through the list
themselves, so the expression says what to do with the items, and not how to visit each one.

<!-- if hybasic -->
### Lab 20. HyBASIC: First Programs

**Lessons:** one, for the core, steps 1 to 6. Step 7 is extra, for a second lesson.

**It's for** the fundamentals: a variable, a sequence, a loop, a decision, input and output.

**Open with** a three-line program that asks your name and insults you politely. Then change one line, in front
of them, and run it again. The edit-run cycle is the lesson.

Step 6 is about choosing what to test. Ages 17 and 18 show whether line 30 is right, and 12 and 40 don't. Ask for the
two numbers before anybody runs it.

**Watch for:**

* `AGE = AGE + 1` read as an equation ("that's impossible"). Say "becomes", never "equals".
* A variable's name misspelled. It isn't an error in BASIC: the new name is a new variable, worth 0. The
  symptom is a mysterious 0.
* Students who learned to renumber by retyping. Show them that a line typed again replaces the old one, and
  that `EDIT` exists.

**Close with** "what's the difference between `PRINT A` and `PRINT "A"`?"

**Exit ticket:** the same question. The answer: `PRINT A` prints the value of the variable `A`, which is 0 if it's
never been given one. `PRINT "A"` prints the letter A.

### Lab 21. HyBASIC: Bigger Programs

**Lessons:** one, for the core, steps 1 to 3. Steps 4 to 7 are extra, for a second lesson.

**It's for** structure: loops that end on a condition, data in arrays, and procedures.

**Open with** the question "how many times do you have to double 1 to pass a million?" Take guesses. (Twenty.)

**Watch for** whose variable it is. The variables of a `SUB` or a `FUNCTION` are its own (the manual's section
25.12). So a student who adds to `TOTAL` inside a `SUB` finds the main program's `TOTAL` unchanged, and decides
that HyBASIC is broken. `SHARED TOTAL` in the `SUB` is one cure. The better one is to pass the value in, and give
the answer back with a `FUNCTION`.

The lab's programs have no line numbers. They're kept in files, and run from the shell with `basic file.bas`. Make
that the class's habit from this lab on.

**Close with** "what does a `SUB` give you that copying out the same lines each time doesn't?"

**Exit ticket:** the same question. The answer: one place to mend it or change it, values passed in when it's
called (`BOX 3, 5`), and variables of its own, which can't spoil the rest of the program's.

The core is the three programs in files: a `DO` loop, an array filled from `DATA`, and a `SUB`. The string
functions and the `FUNCTION` are extra. Students who type slowly can be given the three files on a card image
(Topic 3), and spend the lesson changing them.

### Lab 22. HyBASIC Meets the Hydra

**Lessons:** one, for the core, steps 1 to 4. Steps 5 to 9 are extra, for a second lesson.

**It's for** using a manual as a programmer does: the job is set, and the student finds the means.

**Open with** the list of eight jobs, and nothing else. This lab is deliberately unscaffolded. The sheet gives no
help beyond "start with the chapter's headings".

**Watch for** frustration, at first, from students used to being given the code. Hold your nerve. Point at the
chapter's headings, not at the line. A student who is still stuck after ten minutes gets this list. It says which
section has each job, and nothing more. Put it on the board, or copy it and cut it up.

| Step | The section |
|---|---|
| 1. Run a command | 26.3 |
| 2 and 3. A file | 26.1 |
| 4. The screen | 26.2 |
| 5. Sound | 26.5 |
| 6. Time | 26.2 |
| 7. Two things at once | 26.9 |
| 8. A picture | 26.6 |

**The seventh job**, two things at once, is the hardest for most. The chapter answers it with events. A student who
writes a loop that looks for a key, and then sleeps half a second, has a right answer too. Ask how soon it notices the
key, and what they'd do if there were three things to wait for.

**Close with** "which job did HyBASIC make easy? Which did it make you work for?"

**Exit ticket:** "Which of today's jobs did HyBASIC make easy? Write the line that did it." The answer: the student's
own choice, with a real line from steps 1 to 4. For example, `CLS`, or `PRINT SHELL$("date")`. Topic 13 has lines for
each job.

<!-- if hylang -->
### Lab 20. hylang: First Programs

**Lessons:** one, for the core, steps 1 to 5. Steps 6 to 8 are extra, for a second lesson.

**It's for** the fundamentals: an expression and its value, a name, a function, a decision, input and output.

**Open with** `(+ 1 2 3 4 5)`, and "what's odd about that plus sign?" Then put one sum inside another, and have the class
say which is worked out first.

Step 4 is about choosing what to test. Ages 17 and 18 show whether `price` is right, and 12 and 40 don't. Ask for the
two numbers before anybody runs it.

**Watch for:**

* Parentheses, of course. Teach counting them from the inside out, and teach the prompt of spaces as the sign
  of one missing.
* Braces against parentheses in `fun`. The body goes in braces because it mustn't be worked out yet. A body in
  parentheses gives `Unbound Symbol 'n'` at once, which is baffling until explained.
* A function that's gone. What's typed at the prompt goes when the shell ends. What's in a file stays. Once a student has
  typed a function twice, they'll believe it.
* `(square)`, in step 7, which gives back a function. Students think it's an error. It's one of the best ideas in the language,
  and a quick student can be set loose on it.

**Close with** "what's the difference between `(print age)` and `(print "age")`?"

**Exit ticket:** the same question. The answer: `(print age)` prints the value that has the name `age`, or gives an error
if nothing has. `(print "age")` prints the word.

### Lab 21. hylang: Lists, Loops and Bigger Programs

**Lessons:** one, for the core, steps 1 to 3. Steps 4 to 8 are extra, for a second lesson.

**It's for** working on a whole collection at once, and for loops that end on a test.

**Open with** the question "how many times do you have to double 1 to pass a million?" Take guesses. (Twenty.)

**Watch for:**

* `range`, which stops before its second number. `(range 1 12)` ends at 11. Ask what the last item is before they
  type it.
* A `while` whose test never changes. `(set! {n} (* n 2))` is what ends the loop in `double.hl`.
  <kbd>CTRL</kbd>-<kbd>C</kbd> stops one that doesn't end. Ask, of every loop: "which line stops it?"
* A loop with two things to do, and no `do`. That's the first thing to look for when only part of it happens.
* Recursion without a stopping case, in step 7. `fact` without its `if` runs until memory is gone.

Programs are kept in files from this lab on, and run with `hylang file.hl`. Make that the class's habit.

**Close with** "what does a function of your own give you that copying out the same lines each time doesn't?"

**Exit ticket:** the same question. The answer: one place to mend it or change it, a name that says what it's for, and
values given to it when it's called, as in `(box 3 5)`.

The core is the lists, the loops, and the two programs in files. Strings, recursion and hashes are extra. Students who type
slowly can be given the two files on a card image (Topic 3), and spend the lesson changing them.

### Lab 22. hylang Meets the Hydra

**Lessons:** one, for the core, steps 1 to 4. Steps 5 to 9 are extra, for a second lesson.

**It's for** using a manual as a programmer does: the job is set, and the student finds the means.

**Open with** the list of eight jobs, and nothing else. This lab is deliberately unscaffolded. The sheet gives no
help beyond "start with the chapter's headings".

**Watch for** frustration, at first, from students used to being given the code. Hold your nerve. Point at the
chapter's headings, not at the line. A student who is still stuck after ten minutes gets this list. It says which
section has each job, and nothing more. Put it on the board, or copy it and cut it up.

| Step | The section |
|---|---|
| 1. Run a command | 24.3 |
| 2 and 3. A file | 24.2 |
| 4. The screen | 24.5 |
| 5. Sound | 24.6 |
| 6. Time | 24.4 |
| 7. Two things at once | 24.9 |
| 8. A picture | 24.7 |

**Watch for** a library that hasn't been loaded. `(cls)` gives `Unbound Symbol 'cls'` until `(use "screen")` has been typed.
Each section's first lines say which library it needs.

**The seventh job**, two things at once, is the hardest for most. The chapter answers it with events. A student who
writes a loop that looks for a key, and then sleeps half a second, has a right answer too. Ask how soon it notices the
key, and what they'd do if there were three things to wait for.

**Close with** "which job did hylang make easy? Which did it make you work for?"

**Exit ticket:** "Which of today's jobs did hylang make easy? Write the line that did it." The answer: the student's
own choice, with a real line from steps 1 to 4. For example, `(cls)`, or `(print (sh-out "date"))`. Topic 13 has lines for
each job.

<!-- if hyforth -->
### Lab 20. HyForth: First Words

**Lessons:** one, for the core, steps 1 to 5. Steps 6 to 8 are extra, for a second lesson.

**It's for** the stack, which is a simple idea that takes an hour to believe, and then for the fundamentals: a word of your
own, a decision, input and output.

**Open with** a real stack: five numbered cards or plates. Act out `1 2 swap` with a volunteer. Then act out `+`, with the
volunteer taking two cards and putting one back. It looks childish, and it works on university students too.

Step 4 is about choosing what to test. Ages 17 and 18 show whether `price` is right, and 12 and 40 don't. Ask for the
two numbers before anybody runs it.

**Watch for:**

* Missing spaces: `2 3+`. The message `3+ ?` is HyForth's "I don't know that word".
* Leftovers. A student whose answers are wrong "for no reason" has numbers on the stack from an earlier line, or from the
  last person at that seat. Teach `.s` as the first thing to type when puzzled.
* Step 1's table. Don't let them type before they've filled in the guesses.
* A word that's gone. What's typed at the prompt goes when the shell ends. What's in a file stays. Once a student has
  typed a definition twice, they'll believe it.
* `ask-number`, in step 5. It's the one line of the lab that nobody is asked to understand. Say so, and say that Project 9
  takes it apart.

**Close with** "why doesn't HyForth need brackets?"

**Exit ticket:** "Write (2 + 3) × 4 in HyForth. Why doesn't HyForth need the brackets?" The answer: `2 3 + 4 *`, which
leaves 20. The order of the words is the order things are done in. Each word takes its numbers from the stack, so
nothing needs grouping, and no rule says which sum comes first.

### Lab 21. HyForth: Loops, Variables and Bigger Programs

**Lessons:** one, for the core, steps 1 to 3. Steps 4 to 8 are extra, for a second lesson.

**It's for** building a program out of small tested words, which is the most transferable habit in programming. On the way
come the two kinds of loop, and variables.

**Open with** the question "how many times do you have to double 1 to pass ten thousand?" Take guesses. (Fourteen.)

**Watch for:**

* `do` or `if` typed at the prompt, which gives `do: compile only`. Decisions and loops live inside definitions.
* Loops that stop one short. `11 1 do` counts from 1 to 10. Ask what the last number is before they type it.
* A variable without its `@`. `score .` prints where the number is kept, and not the number. It's the commonest mistake of the
  lesson, and the answer is always a strange big number.
* Something left on the stack by one half of an `if`, and not by the other. The cure is the stack diagram. Have them write one for
  every word, and check both halves against it.
* A `begin` loop that never ends. <kbd>CTRL</kbd>-<kbd>C</kbd> stops it. Ask, of every loop: "what makes it stop?"

Programs are kept in files from this lab on, and run with `forth file.fs`. Make that the class's habit. A definition that's
typed at the prompt can be spread over several lines, and has to be if it's longer than 128 characters.

**Close with** "what does a word of your own give you that copying out the same lines each time doesn't?"

**Exit ticket:** the same question. The answer: one place to mend it or change it, a name that says what it's for, and
a piece that can be tested by itself before anything else uses it.

The core is the loops, the variable, and the two programs in files. Strings, `box` and the word that calls itself are extra.
Students who type slowly can be given the two files on a card image (Topic 3), and spend the lesson changing them.

### Lab 22. HyForth Meets the Hydra

**Lessons:** one, for the core, steps 1 to 4. Steps 5 to 9 are extra, for a second lesson.

**It's for** using a manual as a programmer does: the job is set, and the student finds the means.

**Open with** the list of eight jobs, and nothing else. This lab is deliberately unscaffolded. The sheet gives no
help beyond "start with the chapter's headings".

**Watch for** frustration, at first, from students used to being given the code. Hold your nerve. Point at the
chapter's headings, not at the line. A student who is still stuck after ten minutes gets this list. It says which
section has each job, and nothing more. Put it on the board, or copy it and cut it up.

| Step | The section |
|---|---|
| 1. Run a command | 22.2 |
| 2 and 3. A file | 22.3 |
| 4. The screen | 22.4 |
| 5. Sound | 22.6 |
| 6. Time | 22.4 |
| 7. Two things at once | 22.10 |
| 8. A picture | 22.7 |

**Watch for** a library that hasn't been loaded. `page` gives `rc: page: not found` until `lib facility` has been typed, as if it
were a command that's missing. Each section's first lines say which library it needs.

**The seventh job**, two things at once, is the hardest for most. The chapter answers it with events. A student who
writes a loop that looks for a key, and then waits half a second with `ms`, has a right answer too. Ask how soon it notices the
key, and what they'd do if there were three things to wait for.

**Close with** "which job did HyForth make easy? Which did it make you work for?"

**Exit ticket:** "Which of today's jobs did HyForth make easy? Write the line that did it." The answer: the student's
own choice, with a real line from steps 1 to 4. For example, `page`, or `s" date" sh-out type`. Topic 13 has lines for
each job.

<!-- end if -->

### Lab 23. Three Languages

**Lessons:** an extra lab. One, for the core, steps 1 to 3. Steps 4 to 6 are extra, for a second lesson.

**It's for** reading code you didn't write, in a language you don't know: what programmers actually do all day.

**Open with** the guessing game, played against the class at the projector. Then ask for the best strategy, and
why seven guesses is always enough for a hundred numbers.

**Watch for** the other seat, in step 5. The two seats share one processor, so a program at one makes the other's times
longer. Have one seat run the race while the other keeps still. Then let them spoil it on purpose, and explain.

**Watch for** step 6, where HyForth counts to 40,000 and prints -25536. It's the 16-bit cell overflowing into
the sign bit, and a perfect, unplanned-looking introduction to Lab 24.

**Close with** "is there a best programming language?"

**Exit ticket:** "Is there a best programming language? Give a reason." The answer: not one for everything. It
depends on the job, and on the person. A good answer names a job that suits one language better: {{hybasic: HyBASIC for a quiz anyone can read, hylang for big numbers and lists ~ hylang: hylang for big numbers and lists, HyBASIC for a quiz anyone can read ~ hyforth: hylang for big numbers and lists, HyBASIC for a quiz anyone can read}}, HyForth for speed.

## Labs 24 to 26: machine language

### Lab 24. The 65C02, on Paper

**Lessons:** one, for the core, steps 1 to 4. Steps 5 to 7 are extra, for a second lesson.

**It's for** the bottom layer: there is nothing underneath this but electronics.

**Open with** "be the processor": three students at the front, as A, X and the flag Z, each holding a card with a
number, and a fourth, the program counter, reading out instructions. Then each team does step 3 the same way.

**Watch for:**

* `#`. `lda #$03` loads the number 3. `lda $03` loads whatever is in memory at address 3. It's the classic
  beginner's bug, and Lab 25 has them make it on purpose.
* The carry. `$FF + $01` gives `$00` and a carry of 1, like an odometer rolling over.
* `bne` after `dex`: "branch if the result wasn't zero". Students need to say that sentence aloud a few times.

No Hydra is needed, which makes this a good lab for a day when the computers are down.

**Close with** "the 65C02 has no multiply instruction. Is that a problem?"

**Exit ticket:** "The 65C02 has no instruction to multiply. Is that a problem? Why not?" The answer: not really.
It multiplies by adding in a loop, as step 4's program does: 5, four times, makes 20. That's slower than one
instruction would be, but a few simple instructions can do anything that a bigger processor does in one.

### Lab 25. Your First Machine Code

**Lessons:** one, for the core, steps 1 to 4. Steps 5 to 7 are extra, for a second lesson.

**It's for** the whole cycle: source, assembler, program, run.

**Open with** `./stars`, and then `xd stars`: the program as bytes. "Somewhere in there is the instruction that
prints a star. Next lesson we'll find it."

**Watch for** typing. `stars.s` is thirty lines, and one wrong character stops it. Have students assemble after
the first few lines, to catch errors early. Or give the file out on a card image (Topic 3) to those who would
otherwise lose the whole lesson to typing.

Step 4, the deliberate mistakes, is the centre of the lab. The one that assembles without complaint, `lda 1`,
matters most. The assembler can't tell you about a program that's valid but wrong.

**Close with** "what's in `stars.s` that isn't in `stars`?"

**Exit ticket:** "What's in `stars.s` that isn't in the program `stars`?" The answer: the comments, the names of
the constants and labels, and the layout: everything that's there for people. The program holds only the bytes
the processor needs.

### Lab 26. Taking Programs Apart

**Lessons:** one, for the core, steps 1 to 5. Steps 6 to 9 are extra, for a second lesson.

**It's for** closing the loop: the program from Lab 25, opened up and watched from inside.

**Open with** the single-step at the projector: `db ./stars`, and `s`, `s`, `s`, with the class calling out what
A will hold next. They traced by hand in Lab 24. Now the machine shows its working.

**Watch for** `c` with no breakpoint set. The program runs to its end and `db` exits, so the student thinks it
crashed.

In step 8, the students change a running program's memory. Make sure the questions that follow are answered:
the file on disk hasn't changed, and neither has the source.

**Close with** "you've now seen the same program as its source, as `dis`'s assembly, as bytes, and running. Which
one *is* the program?"

**Exit ticket:** the same question, with "Why?" The answer: the bytes, because they're what the processor reads
and obeys. The source and `dis`'s listing are ways of writing those bytes for people, and running is what the
bytes do. A student who answers "all of them, seen in different ways" has a good answer too, if they say which
one the processor uses.

## A workshop with no lab sheet: the mouse and sprites

**Lessons:** one 90-minute workshop, after Lab {{hybasic: 20 ~ hylang: 21 ~ hyforth: 21}}. The year's plan has it in week 20. Manual: sections 18.8, 18.9 and
{{hybasic: 26.6 ~ hylang: 24.7 ~ hyforth: 22.7}}. Each team needs its own Hydra, with its mouse.

**It's for** the idea that a mouse is only numbers. The picture that moves is something a program does with them.

**A pair at each seat, for 30 minutes.** At the screen, one pair types `cat /dev/vid/mouse` and moves the mouse. They
work out what each of the five numbers means, and what the buttons do to the fourth. At the PC, the other pair shows a
<!-- if hybasic -->
sprite. This makes a square, 16 dots each way, and puts it at 100 across and 80 down. They change
its place, its colour and its number:

```text
SPRITE 2, 100, 80, STRING$(256, CHR$(2))
```
<!-- if hylang -->
sprite. Put `square.hl` on their card first. It has one function, which makes a square, 16 dots each way. These lines
put it at 100 across and 80 down. They change its place, its colour and its number:

<!-- listing educator/samples/square.hl -->

```text
; square.hl - a square sprite, 16 dots each way: (make-square 2 100 80 7) puts sprite 2
; at 100 across and 80 down, in colour 7.  (sprite-at 2 x y) moves it, and (sprite-off 2) takes it away
(use "video")
(fun {make-square n x y colour} {do
  =(place (+ #x13000 (* 256 n)))          ; Its picture: 256 dots, past the bitmap's
  (vram! place (repeat 256 colour))
  (sprite! n [(lo (shr place 5)) (+ 128 (shr place 13)) (lo x) (hi x) (lo y) (hi y) 12 80])})
```

```text
(load "square.hl")
(make-square 2 100 80 2)
```

<!-- if hyforth -->
sprite. Put `square.fs` on their card first. It has one word, which makes a square, 16 dots each way. These lines
put it at 100 across and 80 down. They change its place, its colour and its number:

<!-- listing educator/samples/square.fs -->

```text
\ square.fs - a square sprite, 16 dots each way: 2 100 80 7 make-square puts sprite 2
\ at 100 across and 80 down, in colour 7.  2 x y sprite-at moves it, and 2 sprite-off takes it away
lib video
create dots 256 allot                   \ Its picture: 256 dots, all one colour
create about 8 allot                    \ The eight bytes that say how to show it

: make-square ( n x y colour -- )
  dots 256 rot fill
  about 4 + !  about 2 + !              \ How far down, and how far across
  dup 256 * $3000 +  1 dots 256 vram!   \ The picture goes past the bitmap's
  dup 8 * $8980 +  about !              \ Where the picture is
  $500C about 6 + !                     \ In front of everything, and 16 dots each way
  about sprite! ;
```

```text
include square.fs
2 100 80 2 make-square
```
<!-- end if -->

**Then swap, and explain** for 10 minutes. Each pair shows the other what it found.

**Then join the two, for 30 minutes.** Everybody types this in, or you give it out on the card. The square follows the
mouse, until somebody presses the left button:

<!-- if hybasic -->
<!-- listing educator/samples/follow.bas -->

```text
' follow.bas - a square that follows the mouse; press the left button to stop
SPRITE 2, 0, 0, STRING$(256, CHR$(2))
OPEN "/dev/vid/mouse" FOR BINARY AS #1
M$ = SPACE$(49)
DO
  GET #1, , M$
  X = VAL(MID$(M$, 2, 12)) : Y = VAL(MID$(M$, 14, 12)) : B = VAL(MID$(M$, 26, 12))
  SPRITE 2, X + 8, Y + 8
LOOP UNTIL B = 1
SPRITE 2 OFF
CLOSE #1
PRINT "Clicked at"; X; Y
```

Ask the team to explain the line with three `VAL`s. Each number is 11 characters wide, with a space after it, and
`MID$` cuts one out. Then let them change something: a sprite of their own design, a square that stays a long way from
the mouse, or one that jumps to where they click.
<!-- if hylang -->
<!-- listing educator/samples/follow.hl -->

```text
; follow.hl - a square that follows the mouse; press the left button to stop
(load "square.hl")
(make-square 2 0 0 2)
(def {m} (mouse))
(while (!= (thd m) 1)
  (do
    (set! {m} (mouse-wait))
    (sprite-at 2 (+ (fst m) 8) (+ (snd m) 8))))
(sprite-off 2)
(print "Clicked at" (fst m) (snd m))
```

Ask the team to explain `(fst m)`, `(snd m)` and `(thd m)`. `(mouse)` gives a list: how far across, how far down, and the
buttons. Then let them change something: a sprite of their own design, a square that stays a long way from
the mouse, or one that jumps to where they click.

<!-- if hyforth -->
<!-- listing educator/samples/follow.fs -->

```text
\ follow.fs - a square that follows the mouse; press the left button to stop
include square.fs
variable across   variable down

: look ( -- buttons ) mouse-wait  rot across !  swap down ! ;
: put ( -- ) 2  across @ 8 +  down @ 8 +  sprite-at ;
: follow ( -- )
  2 0 0 2 make-square
  begin look put 1 = until
  2 sprite-off
  ." Clicked at " across @ . down @ . cr ;

follow
```

Ask the team to explain `look`. `mouse-wait` leaves three numbers: how far across, how far down, and the buttons. `look` puts
two of them away, and leaves the third. Then let them change something: a sprite of their own design, a square that stays a long way from
the mouse, or one that jumps to where they click.
<!-- end if -->

**Watch for** three things:

* **Sprite 1 is the pointer.** A team that uses number 1 loses its mouse pointer. That's why these use 2.
* **The program waits for the mouse.** {{hybasic: `GET` ~ hylang: `mouse-wait` ~ hyforth: `mouse-wait`}} doesn't come back until the mouse moves, or a button changes. So a game
  that has to keep moving by itself can't read the mouse like this.
<!-- if hybasic -->
* **`FOR BINARY`, not `FOR INPUT`.** A file opened for `INPUT` is read in large pieces. The program would sit there
  until the mouse had moved many times.
<!-- if hylang -->
* **`mouse` doesn't wait.** It gives the mouse's place at once, so that's the one for a game that keeps moving.

<!-- if hyforth -->
* **`mouse` doesn't wait.** It gives the mouse's place at once, so that's the one for a game that keeps moving.
<!-- end if -->

**Close with** "where is the mouse pointer kept?" It's in the video driver, and any program can ask, by reading a file.
