# Chapter 8. First Steps

You have a Hydra in front of you. It might be a real one you've just switched on (Chapter 6), or the emulator on a
PC (Chapter 2). Either way, it's showing you this, and waiting:

```text
0:/>
```

If you see `press Enter for a shell` instead, press <kbd>RETURN</kbd>, and the `0:/>` comes. If you see `/ram>`, your Hydra has
no SD card in it. Everything in this chapter but the SD card's own files works just the same. A Hydra with a Vera X and
its keyboard does that, because its main console is the Vera X's screen.

This chapter is your first hour with it. There's almost no theory here, just things to type. The chapters after
this one explain *why* it all works. This one makes sure you can find your way around, fix a mistake, save your work
and get out of trouble.

> **IN THIS CHAPTER:** You'll type your first commands, see what a mistake looks like and how to get out of one, make
> a file and keep it, run the sample programs, and say hello in three programming languages. You'll also see how four
> people can share one Hydra. **You need:** a Hydra at its `0:/>` prompt. Nothing else.

## 8.1 The prompt

The `0:/>` is the **prompt**. It's the Hydra's way of saying "your turn". You type a line and press
<kbd>RETURN</kbd>. The Hydra does what the line says, prints its answer, and shows the prompt again. That's the
whole conversation, and everything in this book is built from it.

The program that prints the prompt and reads your lines is called the **shell**. The `0:/` in the prompt tells you
where you are among the Hydra's files. It means "at the top of SD card number 0" (section 8.5). The `>` just points to
where your typing goes.

> **NOTE:** You can't hurt the Hydra by typing. Its system is kept in ROM chips, which a program can't change. If
> you get into a muddle that you can't get out of, press the reset button. In the web emulator, it's the **Reset**
> button. The Hydra starts again, as good as new. So try things!

## 8.2 Your first commands

Type `date` and press <kbd>RETURN</kbd>:

```session
0:/> date
2026-10-12 09:41:21
```

`date` is a **command**, which is the name of a program. The Hydra found the program and ran it, and the program
printed the date and the time.

If yours says it's the year 2000, its clock hasn't been set yet. Chapter 13 shows how to set it. It doesn't matter for
anything in this chapter.

Most commands take more words after their name, to tell them what to work on. These words are called
**arguments**, and there's a space between each one. `echo` prints its arguments back to you:

```session
0:/> echo Hello, Hydra!
Hello, Hydra!
```

`ls` lists files. With no arguments, it lists the files where you are, which is on the SD card:

```session
0:/> ls
bench/   bin/     games/   lib/     pages/   sample/  songs/
```

Each name that ends with a `/` is a **directory**. That's a folder, with more files inside. Give `ls` the name of a
directory, and it lists what's in there. The ROM disk, which holds the Hydra's own files, is the directory `/rom`:

```session
0:/> ls /rom
bin/    doc/    lib/    README  songs/
```

The Hydra can do arithmetic too. Its shell is also a programming language called HyForth. In HyForth the numbers
come first, then what to do with them, and `.` ("dot") prints the answer:

```session
0:/> 2 3 + .
5
```

That looks back to front, but there's a good reason for it, which Chapter 21 explains. For now, notice the spaces.
Each number and each sign is a separate word.

> **NOTE:** Your Hydra's shell may be another language. A class that learns HyBASIC or hylang has an SD card that
> starts in that language, and its prompt is `0:/>` too. Commands such as `date` and `ls` work just the same there. Only the
> lines of HyForth are different:
>
> * To add two and three, type `PRINT 2 + 3` in HyBASIC, or `(+ 2 3)` in hylang.
> * In HyBASIC, a line that starts with a number, such as `2 3 + .`, gets no answer. HyBASIC keeps it as part of a program. Type
>   `NEW` to throw it away.
> * To try this book's HyForth examples as they're printed, type `forth -l` first. `exit` takes you back.
>
> Section 10.16 shows how a Hydra is given its shell.

> **TRY THIS:** Type `free` to see how much memory your Hydra has, `ps` to see the programs that are running right
> now, and `ls /rom/bin` to see the names of all the programs on the Hydra's ROM disk. Every one of those names is a
> command you can type. Chapter 13 has a page or so about each.

## 8.3 Typing, and fixing what you typed

Nothing happens until you press <kbd>RETURN</kbd>. Until then you can change the line as much as you like:

| Keys | What they do |
|---|---|
| <kbd>BACKSPACE</kbd> or <kbd>DELETE</kbd> | Rub out the letter before the cursor |
| <kbd>←</kbd> and <kbd>→</kbd> | Move along the line |
| <kbd>HOME</kbd> or <kbd>CTRL</kbd>-<kbd>A</kbd> | Go to the start of the line |
| <kbd>END</kbd> or <kbd>CTRL</kbd>-<kbd>E</kbd> | Go to the end of the line |
| <kbd>CTRL</kbd>-<kbd>U</kbd> | Rub out the whole line, and start again |
| <kbd>↑</kbd> and <kbd>↓</kbd> | Bring back the lines you typed before |
| <kbd>RETURN</kbd> | Send the line to the Hydra |

You'll use the <kbd>↑</kbd> key most. When a line was nearly right, bring it back, fix it, and press
<kbd>RETURN</kbd> again.

Two more keys work at any time, whatever the Hydra is doing:

| Keys | What they do |
|---|---|
| <kbd>CTRL</kbd>-<kbd>C</kbd> | Stop the program that's running |
| <kbd>CTRL</kbd>-<kbd>]</kbd> | The **window key**, which starts one of the console's own commands (Chapter 12) |

> **TIP:** With the Hydra PC tool and the terminal emulator, <kbd>CTRL</kbd>-<kbd>A</kbd> is the tool's own key. To
> go to the start of a line, press it twice, or use <kbd>HOME</kbd>.

## 8.4 When the Hydra doesn't understand

Everybody mistypes. The Hydra can't guess what you meant, so it tells you what it didn't understand, and gives you
the prompt back. Nothing is harmed. Here are the mistakes everyone makes in their first hour:

```session
0:/> dat
rc: dat: not found
0:/> LS
rc: LS: not found
0:/> 2 3 plus .
plus ?
0:/> 2 3+ .
3+ ?
```

* **`rc: dat: not found`** means there's no program called `dat`. Press <kbd>↑</kbd>, fix the name, and try again.
  The `rc` at the start is the part of the shell that looks for programs (Chapter 10).
* **`rc: LS: not found`** means that capital letters count. `ls` and `LS` are different names, and the Hydra's
  commands are in small letters.
* **`plus ?`** is HyForth asking "what's `plus`?". When a line starts with a number, or with a word that HyForth
  knows, the line belongs to HyForth. Then every word in it has to be one that HyForth knows.
* **`3+ ?`** happens because, without the space, `3+` is one word, and HyForth doesn't know it. Spaces matter!

If your shell is HyBASIC, the first two messages are the same. A misspelled `PRINT` gives one like them too, `rc:
PRNT: not found`, because the line isn't HyBASIC's any more. A line of HyBASIC that's wrong further along gives
`syntax error`. If your shell is hylang, a misspelled word after a `(` gives `Unbound Symbol`.

Other programs say what's wrong in their own way. Usually they give their name, the file's name, and the trouble:

```session
0:/> cat /ram/nothing.txt
cat: /ram/nothing.txt: not found
```

Appendix G lists the messages, and what each one means.

### When the prompt doesn't come back

If you've pressed <kbd>RETURN</kbd> and there's no prompt, a program is still running. Either it's busy, or it's
waiting for *you*.

**It's busy.** `sleep 100` does nothing for a hundred seconds. <kbd>CTRL</kbd>-<kbd>C</kbd> stops it:

<!-- session-script
sleep 100
!wait 10
!raw ^C
!quiet
-->

```session
0:/> sleep 100

0:/>
```

**It's waiting for you.** Some programs read what you type. `cat` with no arguments copies each line you type back
to you. It stops when you press <kbd>CTRL</kbd>-<kbd>D</kbd> at the start of a line, which means "that's the end of
my typing".

<!-- session-script
cat
!line Is anybody there?
!raw ^D
!quiet
-->

```session
0:/> cat
Is anybody there?
Is anybody there?
0:/>
```

### When the prompt looks different

The prompt tells you which program is listening. If it isn't `0:/>`, you've started another program that reads lines,
and it's waiting for *its* kind of line:

| The prompt | Who's listening | To get back |
|---|---|---|
| `0:/>`, `/ram>`, `0:/bob>` | HyForth, the Hydra's shell. This is home. | |
| A tab (the line starts further in), and no `>` | HyForth, in the middle of a definition you began with `:` | Type `;` |
| `%` | rc, the command shell (Chapter 10) | Type `exit` |
| `>` | HyBASIC (Chapter 25) | Type `SYSTEM` |
| `hylang>` | hylang (Chapter 23) | Type `exit` or `(exit)` |
| `*` | `ed`, the line editor (Chapter 13) | Type `q` |
| `db>` | `db`, the debugger (Chapter 33) | Type `q` |

Some programs take over the whole screen. Leave `edit` with <kbd>CTRL</kbd>-<kbd>X</kbd>, leave `more` with
<kbd>Q</kbd>, and stop `top` with <kbd>CTRL</kbd>-<kbd>C</kbd>. Two more, `textsurf` and
`surf`, show the pages of Chapter 28. Leave them with <kbd>Q</kbd>.

> **TIP:** Lost? Try <kbd>CTRL</kbd>-<kbd>C</kbd> first, then <kbd>CTRL</kbd>-<kbd>D</kbd>, then the table above. If
> nothing brings the prompt back, press the reset button. You'll lose what was in memory, but not what's on the SD
> card.

## 8.5 Looking around

The Hydra's files are arranged like a family tree, upside down. At the top is the **root**, written `/`. In it are
directories, in them are more directories and files, and so on. You're always *in* one directory, called your
**current directory**, and the prompt shows which one. `cd` ("change directory") moves you, and `pwd` ("print
working directory") tells you where you are:

```session
0:/> pwd
/sd/0
0:/> cd sample
0:/sample> ls
as/      c/       either   events/  hi       hybase/  hylang/  nsum     tick
upper
0:/sample> cd /
/> ls
bin/   dev/   env/   lib/   mnt/   pc/    proc/  ram/   rom/   sd/    sram/
tmp/
/> cd
```

You start on the SD card, in `/sd/0`. `cd sample` goes into the directory `sample` there. `cd /` goes to the root, at the very
top of the tree, and its listing shows the places where all the disks and devices are. `cd` on its own brings you back to
where you started: the SD card, or `/ram` if there was no card when the Hydra started.

A file's full name is its **path**. The path lists the directories you go through to reach the file from the root, with a
`/` between them. So `/sd/0/sample/hi` is the file `hi`, in `sample`, on card 0. On an SD card, the prompt is short: it shows
`/sd/0/sample` as `0:/sample`.

These are the places you'll use most:

| Directory | What's there |
|---|---|
| `/rom` | The ROM disk: HydraOS's own programs and libraries. You can read it, but nothing can change it. |
| `/ram` | A RAM disk. It's fast, and empty each time the Hydra starts. Use it as a scratch pad. |
| `/sd/0` | The first SD card. What you put here is kept. |
| `/bin` | Every program the Hydra can find, gathered from all the disks into one directory |
| `/pc` | A folder on your PC, if you're using the PC tool or the terminal emulator's `--pc-dir` |

Chapter 11 explores the whole tree.

## 8.6 Making a file

The quickest way to make a file is to send a command's output into one. A `>` and a file's name after a command
mean "don't print it, put it in this file". `cat` shows what's in a file:

```session
0:/> echo Remember the milk >/ram/note.txt
0:/> cat /ram/note.txt
Remember the milk
0:/> echo Feed the cat >>/ram/note.txt
0:/> cat /ram/note.txt
Remember the milk
Feed the cat
```

`>` starts the file afresh each time. `>>` adds to the end of it.

### The screen editor

For anything longer than a line, use `edit`, the Hydra's **screen editor**. It works like a simple word processor.
Type `edit` and the name of the file you want to make or change:

```text
0:/> edit /ram/poem.txt
```

The screen clears. Type your text. The arrow keys move around it, <kbd>BACKSPACE</kbd> rubs out, and
<kbd>RETURN</kbd> starts a new line:

<figure>
<img src="figures/first-edit2.svg" alt="The screen editor with a four-line poem typed into it, and its keys listed at the bottom of the screen">
<figcaption>Figure 8-1. A poem in the screen editor. The star after the file's name means there are changes that haven't been saved.</figcaption>
</figure>

The two lines at the bottom of the screen remind you of the editor's keys. `^O` means <kbd>CTRL</kbd>-<kbd>O</kbd>.
You need only three to begin with:

| Keys | What they do |
|---|---|
| <kbd>CTRL</kbd>-<kbd>O</kbd>, then <kbd>RETURN</kbd> | **Save**: write the text out to the file. It asks for the name, and <kbd>RETURN</kbd> keeps the one it has. |
| <kbd>CTRL</kbd>-<kbd>X</kbd> | **Leave** the editor. If you haven't saved, it asks whether you want to. |
| <kbd>CTRL</kbd>-<kbd>G</kbd> | Show **all** the keys, for finding, cutting and pasting, undo, and more |

<figure>
<img src="figures/first-edit3.svg" alt="The editor asking Write to: /ram/poem.txt after CTRL-O was pressed">
<figcaption>Figure 8-2. Saving. After <kbd>CTRL</kbd>-<kbd>O</kbd>, the editor asks for the file's name.</figcaption>
</figure>

Back at the prompt, `cat /ram/poem.txt` shows your poem, and `edit /ram/poem.txt` opens it again to change it. The
`edit` entry in Chapter 13 has the whole story.

> **TRY THIS:** Write a four-line poem of your own with `edit`, save it, and leave. Show it with `cat`. Then open it
> again, change one word, and save it again.

### Tidying up

| Command | What it does |
|---|---|
| `ls -l` *directory* | List a directory the long way, with each file's size and date |
| `cp` *from* *to* | Copy a file |
| `mv` *from* *to* | Move a file, or give it a new name |
| `rm` *file* | Remove a file. There's no way to get it back! |
| `mkdir` *directory* | Make a new directory |

## 8.7 Keeping your work

Here's the most important thing in this chapter: **the RAM disk forgets**. `/ram` is made of memory, and it's
emptied whenever the Hydra is switched off or reset. It's a fine place to try things. It's a terrible place to keep
them.

Work you want to keep goes on the SD card, `/sd/0`. Make a directory of your own there, and copy your files into it.
This one is Bob's. Give yours your own name, in small letters, wherever this book says `bob`:

<!-- session
echo Remember the milk >/ram/note.txt
-->

```session
0:/> mkdir /sd/0/bob
0:/> cp /ram/note.txt /sd/0/bob/note.txt
0:/> ls /sd/0/bob
note.txt
```

Better still, make your files there in the first place: `edit /sd/0/bob/poem.txt`.

Where the SD card really is depends on your Hydra:

| Your Hydra | `/sd/0` is | Kept until |
|---|---|---|
| A real Hydra with an SD card reader | The card in the reader | You erase it |
| A real Hydra with no reader | Not there. Use `/pc`, a folder on your PC (section 6.2). | |
| The web emulator | A card kept inside your browser, on that one computer | You press **New** or **Samples** in Setup, or clear the browser's stored data. **Save card** makes a copy you can keep anywhere. |
| The terminal emulator | The sample card, with your changes kept only until you quit | You quit. To keep your work, give it a card image of your own (section 2.6), or use `/pc` (section 2.5). |

> **CAUTION:** Before you switch off, reset, or close the emulator, ask yourself: is everything I want in `/sd/0`, or
> in `/pc`? If it's only in `/ram`, it's about to disappear.

**Working from your PC.** You might rather write your programs in an editor on your PC. Then let the Hydra see a
folder of yours as `/pc`. For a real Hydra, the PC tool does this (section 6.2). For the terminal emulator, use
`--pc-dir` (section 2.5). You can then run and copy the folder's files like any others.

Pasting a program into the Hydra works too. Set your terminal program's flow control to XON/XOFF (section 6.2), so
that the Hydra can ask it to wait. With no flow control, paste a few lines at a time. If more than about 300 keys
arrive before the Hydra can read them, the rest are lost.

## 8.8 Running programs

A program is a file, and you run it by typing its name. For the programs in `/bin`, the name alone is enough. That's
how `date` and `ls` worked. For any other program, type its path. The SD card that comes with HydraOS has a
directory of sample programs:

```session
0:/> /sd/0/sample/hi
Hello, you!
I'm task 3, in /sd/0, in window 0.
0:/> /sd/0/sample/hi Ann Bob
Hello, Ann!
Hello, Bob!
I'm task 3, in /sd/0, in window 0.
```

Or go to the program's directory first. The shell looks for a program where you are, and then in `/bin`:

```session
0:/> cd /sd/0/sample/c
0:/sample/c> hello world
hello from C, world
```

Here are the samples that are fun to watch. <kbd>CTRL</kbd>-<kbd>C</kbd> stops any of them.

| In `/sd/0/sample` | What it does |
|---|---|
| `hi` *names* | Says hello, and which of the Hydra's sixteen tasks it's running in |
| `tick` | Prints a dot each second until you press <kbd>CTRL</kbd>-<kbd>C</kbd>, then says how long that was |
| `upper` | Prints what you type in capitals, until <kbd>CTRL</kbd>-<kbd>D</kbd> |
| `either` | Waits for two things at once. It shows each key you press, and prints a dot for each second without one. <kbd>Q</kbd> ends it. |
| `nsum` *numbers* | Adds its arguments exactly (try `nsum 1/3 0.5 2`), and finds the square root of the sum |
| `c/chorus` | Four programs at once print a line each of a song, a letter at a time. First they tangle. Then they learn to take turns. |
| `c/race` | Four programs add to the same counter, and lose count, until they use a lock |
| `c/philo` | Five philosophers share five forks, in a famous puzzle about sharing |
| `c/prodcons` | Two programs make things, two use them up, and nobody drops anything |
| `c/keys` | Shows the code of each key you press, and the terminal's colours. <kbd>Q</kbd> ends it. |
| `c/tones` | Plays scales, chords and drums on the sound chip. Turn the sound on! |
| `c/round` | Four programs sing "Row, Row, Row Your Boat" as a round, a voice each |
| `c/shapes -w` | Draws shapes on the Vera X's screen. It needs a Vera X. |
| `c/sketch` | A drawing program for the Vera X's mouse. It needs the Vera X's keyboard and mouse. |

The first five were written in assembly language. Their sources are there to read, in `/sd/0/sample/as` (Chapter 31).
The others were written in C, on a PC. The ones with four or five programs at once show off what the Hydra is named
for, **multitasking** (Chapter 9). Programs in the Hydra's three languages are in `events`: Chapters 22, 24 and 26 say
what they do.

And there's music. `play` plays a song file. In the emulator, press the **Sound** button first:

```text
0:/> play /rom/songs/scom.zsm
```

With a Vera X there are pictures too. On its own screen, `surf` shows a gallery of them. Click on one to see it bigger,
and press <kbd>Q</kbd> to leave (Chapter 28 has the rest):

```text
0:/> surf /sd/0/pages/gallery
```

> **TRY THIS:** Run `/sd/0/sample/c/chorus` and watch what happens to the song when four programs print at once with
> nothing to keep them apart. Then watch the same four take turns. Chapter 9 explains what a task is, and why
> sharing takes care.

**Races.** `/sd/0/bench` holds **benchmarks**. These are programs that do the same work in each language and time
it, to see which language is quickest. `mandel.bas`, `mandel.fs` and `mandel.hl` draw the same picture, a
Mandelbrot set made of letters, using whole numbers. `mandel-ex.bas`, `mandel-ex.fs` and `mandel-ex.hl` draw it
again with exact numbers (Chapter 20), which takes longer. Run one with its language, and wait. Each one says how
many seconds it took:

```text
0:/> basic /sd/0/bench/mandel.bas
0:/> forth /sd/0/bench/mandel.fs
0:/> hylang /sd/0/bench/mandel.hl
```

`bench.bas`, `bench.fs` and `bench.hl` each time twenty smaller jobs. `benchasm.bas` times the same twenty, written
in assembly language inside HyBASIC (section 30.12).

## 8.9 A taste of three languages

The Hydra has three programming languages built in. Part Four teaches each of them properly. Here's the same
little job in all three, so you can see how they feel. The job is to print the squares of some numbers.

**HyForth** is the language of the shell itself, so you're already in it. You define a new word with `:`, and end
it with `;`. This one makes a copy of the number on top (`dup`), and multiplies the two together (`*`):

```session
0:/> : square dup * ;
0:/> 7 square .
49
0:/> : hi ." Hello, I'm a Hydra!" ;
0:/> hi
Hello, I'm a Hydra!
```

**HyBASIC** is the language most home computers of the 1980s had. Type `basic` to start it. It says its name, and
then shows its prompt, `>`. Lines that begin with a number are kept as a program. `RUN` runs it, and `SYSTEM` goes
back to the shell:

```session
0:/> basic
HyBASIC (QuickBASIC's kind), BYE to end
> 10 FOR I = 1 TO 5
> 20 PRINT I; "squared is"; I * I
> 30 NEXT I
> RUN
 1 squared is 1
 2 squared is 4
 3 squared is 9
 4 squared is 16
 5 squared is 25
> SYSTEM
0:/>
```

**hylang** is the Hydra's own language. Everything in it is written in parentheses, with what to do first. It grew
from **danlang**, a language its author wrote earlier, for PCs, and that's the name in its greeting. Type `hylang`
to start it, and `(exit)` to leave:

```session
0:/> hylang
hylang (danlang on the Hydra-16)
Type 'exit' to Exit

hylang> (print "Hello!")
Hello!
=> NIL
hylang> (* 7 7)
=> 49
hylang> (exit)
=> exit
0:/>
```

Which should you learn first? If you've never programmed before, start with **HyBASIC** (Chapter 25). It reads
almost like English, and it's the gentlest. **HyForth** (Chapter 21) is the one you'll meet all through this book,
because it's the shell. **hylang** (Chapter 23) suits people who like mathematics and lists. And when you want to
know what the processor itself is doing, Part Five is waiting. If you'd like to compare the languages before you
choose, Chapter 27 writes one game in all three, side by side.

## 8.10 Finding help

Type `help`, and the Hydra shows a screen of the commands to start with. For the rest, it points you to `man`, which
is short for "manual". The *Technical Reference*'s page about every command is on the Hydra itself:

| Typed | What it shows |
|---|---|
| `help` | The commands to start with, on one screen |
| `man` | Every command, with a line about each |
| `man cp` | All about one command, `cp` |
| `man -k disk` | The commands that have to do with a word, "disk" |

This book says more, and it's arranged for looking things up:

| You want to know | Look in |
|---|---|
| What a command does, and its options | Chapter 13, which has every command in alphabetical order |
| What an error message means | Appendix G |
| What a computer word means | Appendix J, the glossary |
| A word of HyForth, hylang or HyBASIC | Appendices A, B and C |
| Where anything is explained | The index, at the very back |

The Hydra can tell you a few more things itself. A command with the wrong arguments usually shows its **usage**. That's
a list of the arguments it takes, with the ones you can leave out in square brackets. And `whatis` says where the
program for a command is:

```session
0:/> cp
usage: cp [-riuv] from to, or cp [-riuv] from ... dir
0:/> whatis date
/bin/date
```

`ls /bin` lists every command there is. In HyForth, `words` lists every word it knows.

## 8.11 Stopping for the day

1. Save what you're working on, and leave the editor.
2. Copy anything worth keeping from `/ram` to `/sd/0` (section 8.7).
3. Switch off. On a real Hydra, use the power switch (section 6.6). In the web emulator, close the page, and your
   SD card stays in the browser. In the terminal emulator, press <kbd>CTRL</kbd>-<kbd>A</kbd> and then
   <kbd>X</kbd>.

If you share your Hydra, section 8.12 has a longer list, for a whole team.

## 8.12 Sharing one Hydra

A Hydra with a Vera X and its keyboard has two places to type, so two people can use it at the same time. This book
calls each one a **seat**:

| The seat | You type at | You read |
|---|---|---|
| **The screen** | The keyboard that's plugged into the Vera X's card | The Vera X's own screen |
| **The PC** | The PC's keyboard | The terminal program's window. If it says `press Enter for a shell`, press <kbd>RETURN</kbd> |

What you type at one seat never shows at the other. But there's still only one computer behind them:

| Each seat has its own | Both seats share |
|---|---|
| Prompt, and current directory | The SD card, `/sd/0`, and the PC's folder, `/pc` |
| `/ram`. A file you make there isn't there at the other seat | The processor. A big job at one seat makes the other one slower |
| HyForth words and HyBASIC programs that you've typed in | The sound chip, and its channels |
| <kbd>CTRL</kbd>-<kbd>C</kbd>, which stops only your own seat's program | The power switch and the reset button |

A Hydra with no Vera X has one seat, the PC. The web emulator shows both seats on one page. But they share the PC's
keyboard, so only one person can type at a time.

### Four people, four jobs

A team of four has a job for everybody:

| Job | What you do |
|---|---|
| **Screen** | Type at the Vera X's keyboard. Say what you're going to type before you type it |
| **PC** | Do the same at the PC |
| **Navigator** | Keep the book open. Read each step aloud, and check each line before <kbd>RETURN</kbd> is pressed |
| **Recorder** | Write down what everybody thinks will happen, and then what does. Keep the team's log, and watch the time |

Change jobs at every numbered step of a lab, or when your teacher says so. Screen moves to PC, PC to Navigator,
Navigator to Recorder, and Recorder to Screen. In a team of three, one person is both Navigator and Recorder. In a
team of two, whoever is typing reads the step, and the other person checks it and writes.

**Or a pair at each seat.** When everybody has the same thing to learn, make two pairs instead. In each pair, one
person types. The other reads the step aloud, checks the line before <kbd>RETURN</kbd> is pressed, and writes down what
happens. Swap at every step. The Companion's lab sheets say which way suits each lab.

### A directory each, and one for the team

Make a directory on the SD card for each person, with their name in small letters. Make one more, called `team`, for
the work you do together:

```session
0:/> mkdir /sd/0/bob
0:/> mkdir /sd/0/team
0:/> cd /sd/0/bob
0:/bob> echo My first file >first.txt
0:/bob> ls
first.txt
```

Now the prompt shows whose directory you're in. A seat keeps its directory when a new person sits down at it. So
`cd` to your own directory is the first thing to type, each time you change seats. And `/ram` stays with the seat,
not with you. Copy what you want from it to your own directory before you get up.

* **Change files only in your own directory.** To use someone else's file, copy it to yours, and change the copy.
* **One person at a time changes a file in `team`.** If both seats have the same file open in `edit`, the last one to
  save wins, and the other one's changes are lost. The Hydra doesn't warn you.
* **Where a book or a lab sheet says `bob`, type your own name.**

### Say it before you do it

Some commands reach the other seat. Say what you're going to do, and wait until everybody says "yes":

| Before you | Remember |
|---|---|
| Switch off, press reset, or type `reboot` or `hwtest` | It stops both seats, and empties `/ram` |
| Take the SD card out | Everybody's work is on it |
| Type `mkfs` | It erases the whole card, and doesn't ask first (section 16.2). In a class, it's a job for the teacher |
| Play a sound | The whole room hears it. And if the other seat is using the same channels, `play` says `channels busy` (section 17.3) |
| Change the serial line's speed (section 6.5) | The PC shows nonsense until its terminal program changes too |
| Close windows with <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>X</kbd> (section 12.3) | It stops every program in that group of windows |
| Change a file in `/sd/0/lib` (section 10.16), or a setting with `setup` (Chapter 13) | It holds the Hydra's settings and the shells', for all of you |
| Stop a program with `kill` or `slay` | It might be the other seat's |

> **CAUTION:** Never `kill` a program until you've read its name aloud. `ps` lists every program that's running, at
> both seats, with its number (section 9.5). Two of them are called `forth`. Those are your two shells.
> `kill` needs the number, so look it up every time, because it changes. `slay sleep` needs no number, but it stops
> every `sleep` there is, the other seat's too.

### The end of the lesson

Leave five minutes for this, and do it the same way every time. The Recorder reads the steps aloud:

1. **Save.** At both seats, save your file and leave the editor. Copy what you want to keep from `/ram` to your own
   directory. Use `ls` to see that it's there.
2. **Say "saved".** Each seat says it aloud, when its prompt is back.
3. **Log.** The Recorder writes what works now, and the very next thing to do.
4. **Copy.** Once a week, copy everybody's directory to the PC. A card can be lost or broken, and then a year's work
   goes with it.
5. **Switch off**, but only when both seats have said "saved". Leave the SD card in its reader.

For step 4, start the PC tool with a folder (section 6.2). Make a directory there named after the day, and copy into
it:

```text
0:/> mkdir /pc/2026-10-12
0:/> cp -r /sd/0/ann /sd/0/bob /sd/0/team /pc/2026-10-12
```

`cp -r` copies a directory, with everything in it. To get Bob's work back, copy it the other way, with
`cp -r /pc/2026-10-12/bob /sd/0`. That puts the old files back over any newer ones with the same names.

In the web emulator, use **Save card** at step 4 instead, and do it every lesson (section 2.1).

## 8.13 What you can do now

You can now:

* type a command and its arguments, and fix a line before and after you send it;
* tell from a message what the Hydra didn't understand;
* stop a program, end your input, and tell from the prompt which program is listening;
* move around the files with `ls`, `cd` and `pwd`;
* make a file with `echo` or `edit`, look at it with `cat`, and copy, rename and remove it;
* keep your work on the SD card, where it's safe;
* share one Hydra with a team, without losing each other's work;
* run a program by its name or its path;
* start and leave each of the three languages.

That's enough to follow everything else in this book. **Chapter 9** goes back to the moment of switching on, and
explains what the Hydra did in its first second. If you'd rather get on with *using* it, skip to the shells in
**Chapter 10**, and come back to Chapter 9 when you're curious. And if you can't wait to program, jump to **Part
Four**. You know enough already.
