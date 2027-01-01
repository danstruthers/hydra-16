# Lab 10. Devices Are Files

> **THIS LAB:** One lesson, and a second for the extra steps, after Labs 7 and 20. Manual: Chapter 14, and sections 15.4,
> 15.6 and 15.7. You need a Hydra at its `0:/>` prompt.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat.** The pins belong to the whole Hydra. So in step 4, one pair types the lines
> that start with `echo`, and the other pair types the `cat` lines. Then swap.

> **BY THE END** of this lab, you can:
>
> * find a device's files, and read its settings;
> * give a device a command by writing to its control file;
> * change the screen's colours with an escape sequence.
>
> **Words to know:** A **driver** is the program that looks after a device. A **control file** is the file you
> read to see a device's settings, and write to give it a command. An **escape sequence** is a few characters,
> starting with ESC, that the screen takes as a command.

### Do

1. Type `ls /dev`. ✎ Pick four names, and say which device you think each belongs to. The table in section 14.3
   tells you whether you're right.

<div class="write l3"></div>

2. A control file can be read, to see a device's settings. ✎ What does each of these say?

| I typed | It said |
|---|---|
| `cat /dev/serctl` | |
| `cat /dev/consctl` | |
| `cat /dev/sd/0/ctl` | |
| `cat /dev/time` | |

3. A control file can be written, to give the device a command. First, a command it doesn't know:

```text
0:/> echo fly >/dev/gpio/ctl
```

   ✎ First, guess. What will happen when you send the pins' driver a word it doesn't know? Then type the line.
   What did the Hydra say? Who said it: `echo`, or the driver?

<div class="write l2"></div>

4. Now a command it does know. This one makes pin 2 of the I/O header an output, and switches it on and off:

```text
0:/> echo out 2 >/dev/gpio/ctl
0:/> echo 1 >/dev/gpio/2
0:/> cat /dev/gpio/2
0:/> echo 0 >/dev/gpio/2
0:/> cat /dev/gpio/2
```

   ✎ What did the two `cat`s show?

<div class="write"></div>

5. The screen is a device too. It takes its commands *inside* the text sent to it, as escape sequences
<!-- if hybasic -->
   (section 15.7). ESC is the character with the code 27, so the first line keeps one in `E$`. Type these three lines:
<!-- if hylang -->
   (section 15.7). ESC is the character with the code 27. In a hylang string, you write it `\e`. Type these two lines:
<!-- if hyforth -->
   (section 15.7). ESC is the character with the code 27, so the first line makes a word that sends one. Type these five lines:
<!-- end if -->

```text
<!-- if hybasic -->
0:/> E$ = CHR$(27)
0:/> PRINT E$; "[31mred "; E$; "[32mgreen "; E$; "[34mblue "; E$; "[0m"
0:/> PRINT E$; "[1;33;44m Hello, Hydra! "; E$; "[0m"
<!-- if hylang -->
0:/> (print "\e[31mred \e[32mgreen \e[34mblue \e[0m")
0:/> (print "\e[1;33;44m Hello, Hydra! \e[0m")
<!-- if hyforth -->
0:/> : esc ( -- ) 27 emit ;
0:/> : colours ( -- ) esc ." [31mred " esc ." [32mgreen " esc ." [34mblue " esc ." [0m" cr ;
0:/> colours
0:/> : sign ( -- ) esc ." [1;33;44m Hello, Hydra! " esc ." [0m" cr ;
0:/> sign
<!-- end if -->
```

   ✎ What did {{hybasic: the second line ~ hylang: the first line ~ hyforth: `colours`}} print, and in which colours? What does `ESC [0m` do? Try leaving it off the end.

<div class="write l2"></div>

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
<!-- if hybasic -->
> The steps below are for a second lesson, if you have one. In it, type the first line of step 5 again, because a
> variable goes when its shell ends. Then start at step 6.
<!-- if hylang -->
> The steps below are for a second lesson, if you have one. In it, start at step 6.
<!-- if hyforth -->
> The steps below are for a second lesson, if you have one. In it, type the first line of step 5 again, because a
> word goes when its shell ends. Then start at step 6.
<!-- end if -->

6. ✎ Using the tables in section 15.7, write the escape sequence that does each job.

| The job | The sequence |
|---|---|
| Clear the whole screen | |
| Move the cursor to row 5, column 10 | |
| Text in bright green | |
| Reversed text, dark on light | |

<!-- if hybasic -->
7. Each person makes a sign for the team. In your own directory, write a program `banner.bas` that clears the screen,
   moves to the middle, and prints your name in yellow on blue. Do it all with escape sequences. The first and third
   lines of step 5 show how to start. Run it with `basic banner.bas`. ✎ Write your program.
<!-- if hylang -->
7. Each person makes a sign for the team. In your own directory, write a program `banner.hl` that clears the screen,
   moves to the middle, and prints your name in yellow on blue. Do it all with escape sequences. The second line
   of step 5 shows how to start. Run it with `hylang banner.hl`. ✎ Write your program.
<!-- if hyforth -->
7. Each person makes a sign for the team. In your own directory, write a program `banner.fs` that clears the screen,
   moves to the middle, and prints your name in yellow on blue. Do it all with escape sequences. The words `esc` and `sign`
   in step 5 show how to start. Run it with `forth banner.fs`. ✎ Write your program.
<!-- end if -->

<div class="write l4"></div>

### Questions

1. ✎ **Alone.** What does a driver do? Why don't programs just talk to the chips themselves?

<div class="write l3"></div>

2. ✎ **Alone.** A control file "works in two directions". What are they?

<div class="write l2"></div>

3. ✎ Every device is a file, so commands that work on files work on devices. Give one example you've used.

<div class="write l2"></div>

4. ✎ **Extra.** What do these error messages mean, when a device gives them: `invalid argument`, `busy`,
   `no such device`?

<div class="write l3"></div>

5. ✎ Section 6.5 sped up the serial line with `echo b115200 >/dev/serctl`. What else has to change when you do
   that, and why?

<div class="write l2"></div>

> **BEFORE YOU GO:** What would you need to know to control a device that nobody has told you about?

<div class="write l2"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | find a device's files in `/dev` | 1 |
| ☐ | read a control file | 2 |
| ☐ | write a command to a control file, and tell the driver's error from a typing mistake | 3 |
| ☐ | switch a pin on and off through its file | 4 |
| ☐ | change the screen's colours with an escape sequence | 5 |
| | **Extra steps** | |
| ☐ | find the escape sequence for a job in the manual's tables | 6 |
| ☐ | put escape sequences together in a program of my own | 7 |

> **CHALLENGE:** ★ Make your `banner` flash, with the blinking from the table in section 15.7. Last, draw a box round
> your name with the line-drawing characters of DEC Special Graphics, under "Character sets" in section 15.7.

</div>
