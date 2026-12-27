# Chapter 6. First Steps

You have a Hydra in front of you. It might be a real one you've just switched on (Chapter 5), or the emulator on a
PC (Chapter 2). Either way, it's showing you this, and waiting:

```text
/>
```

This chapter is your first hour with it. There's almost no theory here, just things to type. The chapters after
this one explain *why* it all works. This one makes sure you can find your way around, fix a mistake, save your work
and get out of trouble.

> **IN THIS CHAPTER:** You'll type your first commands, see what a mistake looks like and how to get out of one, make
> a file and keep it, run the sample programs, and say hello in three programming languages. **You need:** a Hydra
> at its `/>` prompt. Nothing else.

## 6.1 The prompt

The `/>` is the **prompt**. It's the Hydra's way of saying "your turn". You type a line and press
<kbd>RETURN</kbd>. The Hydra does what the line says, prints its answer, and shows the prompt again. That's the
whole conversation, and everything in this book is built from it.

The program that prints the prompt and reads your lines is called the **shell**. The `/` in the prompt tells you
where you are among the Hydra's files (section 6.5). The `>` just points to where your typing goes.

> **NOTE:** You can't hurt the Hydra by typing. Its system is kept in ROM chips, which a program can't change. If
> you get into a muddle that you can't get out of, press the reset button. In the web emulator, it's the **Reset**
> button. The Hydra starts again, as good as new. So try things!

## 6.2 Your first commands

Type `date` and press <kbd>RETURN</kbd>:

```session
/> date
2000-01-01 00:00:03
```

`date` is a **command**, which is the name of a program. The Hydra found the program and ran it, and the program
printed the date and the time.

A Hydra whose time chip hasn't been set, or that has none, starts its clock at midnight on January 1, 2000. If yours
shows today's date, its time chip has been set, or it's the web emulator's Hydra.

Most commands take more words after their name, to tell them what to work on. These words are called
**arguments**, and there's a space between each one. `echo` prints its arguments back to you:

```session
/> echo Hello, Hydra!
Hello, Hydra!
```

`ls` lists files. With no arguments, it lists the files where you are:

```session
/> ls
bin/
dev/
env/
lib/
mnt/
pc/
proc/
ram/
rom/
sd/
sram/
tmp/
```

Each name that ends with a `/` is a **directory**. That's a folder, with more files inside. Give `ls` the name of a
directory, and it lists what's in there. The SD card is the directory `/sd/0`:

```session
/> ls /sd/0
bench/
games/
pages/
sample/
songs/
```

The Hydra can do arithmetic too. Its shell is also a programming language called HyForth. In HyForth the numbers
come first, then what to do with them, and `.` ("dot") prints the answer:

```session
/> 2 3 + .
5
```

That looks back to front, but there's a good reason for it, which Chapter 19 explains. For now, notice the spaces.
Each number and each sign is a separate word.

> **TRY THIS:** Type `free` to see how much memory your Hydra has, `ps` to see the programs that are running right
> now, and `ls /rom/bin` to see the names of all the programs on the Hydra's ROM disk. Every one of those names is a
> command you can type. Chapter 11 has a page or so about each.

## 6.3 Typing, and fixing what you typed

Nothing happens until you press <kbd>RETURN</kbd>. Until then you can change the line as much as you like:

| Keys | What they do |
|---|---|
| <kbd>BACKSPACE</kbd> or <kbd>DELETE</kbd> | Rub out the letter before the cursor |
| <kbd>←</kbd> and <kbd>→</kbd> | Move along the line |
| <kbd>HOME</kbd> or <kbd>CTRL</kbd>-<kbd>A</kbd> | Go to the start of the line |
| <kbd>END</kbd> or <kbd>CTRL</kbd>-<kbd>E</kbd> | Go to the end of the line |
| <kbd>CTRL</kbd>-<kbd>U</kbd> | Rub out the whole line, and start again |
| <kbd>↑</kbd> and <kbd>↓</kbd> | Bring back the last four lines you typed |
| <kbd>RETURN</kbd> | Send the line to the Hydra |

You'll use the <kbd>↑</kbd> key most. When a line was nearly right, bring it back, fix it, and press
<kbd>RETURN</kbd> again.

Two more keys work at any time, whatever the Hydra is doing:

| Keys | What they do |
|---|---|
| <kbd>CTRL</kbd>-<kbd>C</kbd> | Stop the program that's running |
| <kbd>CTRL</kbd>-<kbd>]</kbd> | The **window key**, which starts one of the console's own commands (Chapter 10) |

> **TIP:** With the Hydra PC tool and the terminal emulator, <kbd>CTRL</kbd>-<kbd>A</kbd> is the tool's own key. To
> go to the start of a line, press it twice, or use <kbd>HOME</kbd>.

## 6.4 When the Hydra doesn't understand

Everybody mistypes. The Hydra can't guess what you meant, so it tells you what it didn't understand, and gives you
the prompt back. Nothing is harmed. Here are the mistakes everyone makes in their first hour:

```session
/> dat
rc: dat: not found
/> LS
rc: LS: not found
/> 2 3 plus .
plus ?
/> 2 3+ .
3+ ?
```

* **`rc: dat: not found`** means there's no program called `dat`. Press <kbd>↑</kbd>, fix the name, and try again.
  The `rc` at the start is the part of the shell that looks for programs (Chapter 8).
* **`rc: LS: not found`** means that capital letters count. `ls` and `LS` are different names, and the Hydra's
  commands are in small letters.
* **`plus ?`** is HyForth asking "what's `plus`?". When a line starts with a number, or with a word that HyForth
  knows, the line belongs to HyForth. Then every word in it has to be one that HyForth knows.
* **`3+ ?`** happens because, without the space, `3+` is one word, and HyForth doesn't know it. Spaces matter!

Other programs say what's wrong in their own way. Usually they give their name, the file's name, and the trouble:

```session
/> cat /ram/nothing.txt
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
/> sleep 100

/>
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
/> cat
Is anybody there?
Is anybody there?
/>
```

### When the prompt looks different

The prompt tells you which program is listening. If it isn't `/>`, you've started another program that reads lines,
and it's waiting for *its* kind of line:

| The prompt | Who's listening | To get back |
|---|---|---|
| `/>`, `/ram>`, `0:/work>` | HyForth, the Hydra's shell. This is home. | |
| A tab (the line starts further in), and no `>` | HyForth, in the middle of a definition you began with `:` | Type `;` |
| `%` | rc, the command shell (Chapter 8) | Type `exit` |
| `>` | HyBASIC (Chapter 23) | Type `SYSTEM` |
| `hylang>` | hylang (Chapter 21) | Type `exit` or `(exit)` |
| `*` | `ed`, the line editor (Chapter 11) | Type `q` |
| `db>` | `db`, the debugger (Chapter 30) | Type `q` |

Some programs take over the whole screen. Leave `edit` with <kbd>CTRL</kbd>-<kbd>X</kbd>, leave `more` with
<kbd>Q</kbd> and <kbd>RETURN</kbd>, and stop `top` with <kbd>CTRL</kbd>-<kbd>C</kbd>. Two more, `textsurf` and
`surf`, show the pages of Chapter 26. Leave them with <kbd>Q</kbd>.

> **TIP:** Lost? Try <kbd>CTRL</kbd>-<kbd>C</kbd> first, then <kbd>CTRL</kbd>-<kbd>D</kbd>, then the table above. If
> nothing brings the prompt back, press the reset button. You'll lose what was in memory, but not what's on the SD
> card.

## 6.5 Looking around

The Hydra's files are arranged like a family tree, upside down. At the top is the **root**, written `/`. In it are
directories, in them are more directories and files, and so on. You're always *in* one directory, called your
**current directory**, and the prompt shows which one. `cd` ("change directory") moves you, and `pwd` ("print
working directory") tells you where you are:

```session
/> cd /sd/0/sample
0:/sample> ls
as/
c/
hi
hylang/
nsum
tick
upper
0:/sample> pwd
/sd/0/sample
0:/sample> cd /
/>
```

On an SD card, the prompt is short. `0:/sample` means "card 0, in `/sample`". A file's full name is its **path**.
The path lists the directories you go through to reach the file from the root, with a `/` between them. So
`/sd/0/sample/hi` is the file `hi`, in `sample`, on card 0.

These are the places you'll use most:

| Directory | What's there |
|---|---|
| `/rom` | The ROM disk: HydraOS's own programs and libraries. You can read it, but nothing can change it. |
| `/ram` | A RAM disk. It's fast, and empty each time the Hydra starts. Use it as a scratch pad. |
| `/sd/0` | The first SD card. What you put here is kept. |
| `/bin` | Every program the Hydra can find, gathered from all the disks into one directory |
| `/pc` | A folder on your PC, if you're using the PC tool or the terminal emulator's `--pc-dir` |

Chapter 9 explores the whole tree.

## 6.6 Making a file

The quickest way to make a file is to send a command's output into one. A `>` and a file's name after a command
mean "don't print it, put it in this file". `cat` shows what's in a file:

```session
/> echo Remember the milk >/ram/note.txt
/> cat /ram/note.txt
Remember the milk
/> echo Feed the cat >>/ram/note.txt
/> cat /ram/note.txt
Remember the milk
Feed the cat
```

`>` starts the file afresh each time. `>>` adds to the end of it.

### The screen editor

For anything longer than a line, use `edit`, the Hydra's **screen editor**. It works like a simple word processor.
Type `edit` and the name of the file you want to make or change:

```text
/> edit /ram/poem.txt
```

The screen clears. Type your text. The arrow keys move around it, <kbd>BACKSPACE</kbd> rubs out, and
<kbd>RETURN</kbd> starts a new line:

<figure>
<img src="figures/first-edit2.svg" alt="The screen editor with a four-line poem typed into it, and its keys listed at the bottom of the screen">
<figcaption>Figure 6-1. A poem in the screen editor. The star after the file's name means there are changes that haven't been saved.</figcaption>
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
<figcaption>Figure 6-2. Saving. After <kbd>CTRL</kbd>-<kbd>O</kbd>, the editor asks for the file's name.</figcaption>
</figure>

Back at the prompt, `cat /ram/poem.txt` shows your poem, and `edit /ram/poem.txt` opens it again to change it. The
`edit` entry in Chapter 11 has the whole story.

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

## 6.7 Keeping your work

Here's the most important thing in this chapter: **the RAM disk forgets**. `/ram` is made of memory, and it's
emptied whenever the Hydra is switched off or reset. It's a fine place to try things. It's a terrible place to keep
them.

Work you want to keep goes on the SD card, `/sd/0`. Make a directory of your own there, and copy your files into it:

<!-- session
echo Remember the milk >/ram/note.txt
-->

```session
/> mkdir /sd/0/work
/> cp /ram/note.txt /sd/0/work/note.txt
/> ls /sd/0/work
note.txt
```

Better still, make your files there in the first place: `edit /sd/0/work/poem.txt`.

Where the SD card really is depends on your Hydra:

| Your Hydra | `/sd/0` is | Kept until |
|---|---|---|
| A real Hydra with an SD card reader | The card in the reader | You erase it |
| A real Hydra with no reader | Not there. Use `/pc`, a folder on your PC (section 5.2). | |
| The web emulator | A card kept inside your browser, on that one computer | You press **New** or **Samples** in Setup, or clear the browser's stored data. **Save card** makes a copy you can keep anywhere. |
| The terminal emulator | The sample card, with your changes kept only until you quit | You quit. To keep your work, give it a card image of your own (section 2.6), or use `/pc` (section 2.5). |

> **CAUTION:** Before you switch off, reset, or close the emulator, ask yourself: is everything I want in `/sd/0`, or
> in `/pc`? If it's only in `/ram`, it's about to disappear.

**Working from your PC.** You might rather write your programs in an editor on your PC. Then let the Hydra see a
folder of yours as `/pc`. For a real Hydra, the PC tool does this (section 5.2). For the terminal emulator, use
`--pc-dir` (section 2.5). You can then run and copy the folder's files like any others.

Pasting a program into the Hydra works too. Set your terminal program's flow control to XON/XOFF (section 5.2), so
that the Hydra can ask it to wait. With no flow control, paste a few lines at a time. If more than about 300 keys
arrive before the Hydra can read them, the rest are lost.

## 6.8 Running programs

A program is a file, and you run it by typing its name. For the programs in `/bin`, the name alone is enough. That's
how `date` and `ls` worked. For any other program, type its path. The SD card that comes with HydraOS has a
directory of sample programs:

```session
/> /sd/0/sample/hi
Hello, you!
I'm task 2, in /.
/> /sd/0/sample/hi Ann Bob
Hello, Ann!
Hello, Bob!
I'm task 2, in /.
```

Or go to the program's directory first. The shell looks for a program where you are, and then in `/bin`:

```session
/> cd /sd/0/sample/c
0:/sample/c> hello world
hello from C, world
```

Here are the samples that are fun to watch. <kbd>CTRL</kbd>-<kbd>C</kbd> stops any of them.

| In `/sd/0/sample` | What it does |
|---|---|
| `hi` *names* | Says hello, and which of the Hydra's sixteen tasks it's running in |
| `tick` | Prints a dot each second until you press <kbd>CTRL</kbd>-<kbd>C</kbd>, then says how long that was |
| `upper` | Prints what you type in capitals, until <kbd>CTRL</kbd>-<kbd>D</kbd> |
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

The first four were written in assembly language. Their sources are there to read, in `/sd/0/sample/as` (Chapter
28). The others were written in C, on a PC. The ones with four or five programs at once show off what the Hydra is
named for, **multitasking** (Chapter 7).

And there's music. `play` plays a song file. In the emulator, press the **Sound** button first:

```text
/> play /rom/songs/scom.zsm
```

With a Vera X there are pictures too. On its own screen, `surf` shows a gallery of them. Click on one to see it bigger,
and press <kbd>Q</kbd> to leave (Chapter 26 has the rest):

```text
/> surf /sd/0/pages/gallery
```

> **TRY THIS:** Run `/sd/0/sample/c/chorus` and watch what happens to the song when four programs print at once with
> nothing to keep them apart. Then watch the same four take turns. Chapter 7 explains what a task is, and why
> sharing takes care.

**A character for a game.** In `/sd/0/games`, `hmchar` makes a character for a **role-playing game** of the
HarnMaster kind. In such a game, each player plays one person in an imagined world, and that person's strengths and
skills are numbers. `hmchar` rolls the character's **attributes**, such as Strength, Eyesight and Intelligence, as
dice would, and shows them. Then it asks you, in turn:

1. Keep this character, or roll again? A human's culture (feudal, imperial, viking or tribal) is rolled with it.
2. Which deity? Choose any of the ten it lists, using the Morality each one favours as a guide. Or press
   <kbd>RETURN</kbd> alone for none.
3. Which occupation? Choose one that the character's class and sex allow. A serf can be a ratter, but only a noble
   can be a knight. Or make your own, by spending 11 points on its skills.
4. Spend five more points on skills, and give a name.

Last of all, it rolls the family's wealth, the tongues the character speaks and the scripts it writes. Then it
writes the character to a text file, *name*`.hm`, with a line for each fact, for a game to read. `att str 5` is a
Strength of 5, `ml cli 30` is the Climbing skill at 30, and lines such as `name`, `occupation` and `wealth` say the
rest.

```text
hmchar [-s seed] [-o file] [-q] [-p species] [-c occupation] [-u culture]
```

| Option | What it does |
|---|---|
| `-s` *seed* | Rolls from the number *seed*, so the same seed makes the same character every time |
| `-o` *file* | Writes the character to *file*, instead of to *name*`.hm` in the current directory |
| `-q` | Asks nothing. It keeps the first roll, takes no deity, chooses an occupation and spends the points at random, and makes up a name. |
| `-p` *species* | Sets the species instead of rolling it: `human`, `elf` or `dwarf`. The first letter is enough. |
| `-c` *occupation* | Sets this occupation, by its name or the start of it, whatever the character's class or sex |
| `-u` *culture* | Sets a human's culture instead of rolling it: `feudal`, `imperial`, `viking` or `tribal` |

The same program is there in HyForth and in hylang, as `hmchar.fs` and `hmchar.hl`, with the same questions,
options and file. Go to the directory and run whichever you like: `cd /sd/0/games`, then `hmchar -q`, `hmchar.fs
-q` or `hmchar.hl -q`. From the same seed, `hmchar.fs` makes the same character as `hmchar`, but `hmchar.hl` rolls
its own. What they share is in `/sd/0/games/lib/hmchar`, including the list of occupations, `occupations.txt`,
which you can read. The other files in `/sd/0/games` belong to a game that this book doesn't cover.

**Races.** `/sd/0/bench` holds **benchmarks**. These are programs that do the same work in each language and time
it, to see which language is quickest. `mandel.bas`, `mandel.fs` and `mandel.hl` draw the same picture, a
Mandelbrot set made of letters, using whole numbers. `mandel-ex.bas`, `mandel-ex.fs` and `mandel-ex.hl` draw it
again with exact numbers (Chapter 18), which takes longer. Run one with its language, and wait. Each one says how
many seconds it took:

```text
/> basic /sd/0/bench/mandel.bas
/> forth /sd/0/bench/mandel.fs
/> hylang /sd/0/bench/mandel.hl
```

`bench.bas`, `bench.fs` and `bench.hl` each time twenty smaller jobs. `benchasm.bas` times the same twenty, written
in assembly language inside HyBASIC (section 27.12).

## 6.9 A taste of three languages

The Hydra has three programming languages built in. Part Four teaches each of them properly. Here's the same
little job in all three, so you can see how they feel. The job is to print the squares of some numbers.

**HyForth** is the language of the shell itself, so you're already in it. You define a new word with `:`, and end
it with `;`. This one makes a copy of the number on top (`dup`), and multiplies the two together (`*`):

```session
/> : square dup * ;
/> 7 square .
49
/> : hi ." Hello, I'm a Hydra!" ;
/> hi
Hello, I'm a Hydra!
```

**HyBASIC** is the language most home computers of the 1980s had. Type `basic` to start it. It says its name, and
then shows its prompt, `>`. Lines that begin with a number are kept as a program. `RUN` runs it, and `SYSTEM` goes
back to the shell:

```session
/> basic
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
/>
```

**hylang** is the Hydra's own language. Everything in it is written in parentheses, with what to do first. It grew
from **danlang**, a language its author wrote earlier, for PCs, and that's the name in its greeting. Type `hylang`
to start it, and `(exit)` to leave:

```session
/> hylang
hylang (danlang on the Hydra-16)
Type 'exit' to Exit

hylang> (print "Hello!")
Hello!
=> NIL
hylang> (* 7 7)
=> 49
hylang> (exit)
=> exit
/>
```

Which should you learn first? If you've never programmed before, start with **HyBASIC** (Chapter 23). It reads
almost like English, and it's the gentlest. **HyForth** (Chapter 19) is the one you'll meet all through this book,
because it's the shell. **hylang** (Chapter 21) suits people who like mathematics and lists. And when you want to
know what the processor itself is doing, Part Five is waiting. If you'd like to compare the languages before you
choose, Chapter 25 writes one game in all three, side by side.

## 6.10 Finding help

The Hydra has no `help` command. This book is its help, and it's arranged for looking things up:

| You want to know | Look in |
|---|---|
| What a command does, and its options | Chapter 11, which has every command in alphabetical order |
| What an error message means | Appendix G |
| What a computer word means | Appendix J, the glossary |
| A word of HyForth, hylang or HyBASIC | Appendices A, B and C |
| Where anything is explained | The index, at the very back |

The Hydra can tell you a few things itself. A command with the wrong arguments usually shows its **usage**. That's
a list of the arguments it takes, with the ones you can leave out in square brackets. And `whatis` says where the
program for a command is:

```session
/> cp
usage: cp [-r] from to, or cp [-r] from ... dir
/> whatis date
/bin/date
```

`ls /bin` lists every command there is. In HyForth, `words` lists every word it knows.

## 6.11 Stopping for the day

1. Save what you're working on, and leave the editor.
2. Copy anything worth keeping from `/ram` to `/sd/0` (section 6.7).
3. Switch off. On a real Hydra, use the power switch (section 5.6). In the web emulator, close the page, and your
   SD card stays in the browser. In the terminal emulator, press <kbd>CTRL</kbd>-<kbd>A</kbd> and then
   <kbd>X</kbd>.

## 6.12 What you can do now

You can now:

* type a command and its arguments, and fix a line before and after you send it;
* tell from a message what the Hydra didn't understand;
* stop a program, end your input, and tell from the prompt which program is listening;
* move around the files with `ls`, `cd` and `pwd`;
* make a file with `echo` or `edit`, look at it with `cat`, and copy, rename and remove it;
* keep your work on the SD card, where it's safe;
* run a program by its name or its path;
* start and leave each of the three languages.

That's enough to follow everything else in this book. **Chapter 7** goes back to the moment of switching on, and
explains what the Hydra did in its first second. If you'd rather get on with *using* it, skip to the shells in
**Chapter 8**, and come back to Chapter 7 when you're curious. And if you can't wait to program, jump to **Part
Four**. You know enough already.
