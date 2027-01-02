# Topic 16. A Bank of Questions

This topic has seventy-one short-answer questions, in seven sets, with answers and marks. Set 4 has eleven questions,
and the others have ten. Each of the first six sets goes with a stretch of the course. Its first few questions test
recall, and its last few ask for an explanation. Set 7 runs through the whole course. Each of its questions shows what
the Hydra printed, and asks what it means. Use the questions as a starter, an exit ticket, a homework or a test. Topic
7 says how they fit, and Topic 2 has the year's three papers, by question number, and Topic 18 has one for each shorter
course. "2.4" means Set 2, question 4.

## How to mark them

Each question has its marks, and each answer says what earns them. The answers are models. Any answer that shows
the same understanding is right, in the student's own words.

* **One mark a point.** Most questions have a mark for each thing they ask, so a two-part question has two marks.
  The answer says which part earns which.
* **Three-mark "why" questions** are marked on Topic 7's scale, and they say "on the scale" below. The scale is:
  - 3 for a right answer, with the reason in the student's own words;
  - 2 for a right answer without the reason;
  - 1 for the right idea with a mistake;
  - 0 for nothing that shows the idea.
* **Time.** Allow about two minutes for every three marks. Each of Sets 1 to 6 takes about 15 minutes, and a paper
  of 40 marks takes about half an hour.

The table at the end of this topic tags every question. It gives the lab or chapter the question needs, its
Passport skill, its kind, and the courses that teach it and use it.

## Set 1. The machine (Chapters 1 and 9; Labs 1 and 4)

| | Question | Marks | Answer, and how to mark it |
|---|---|---|---|
| 1 | What is the Hydra's processor called? | 1 | The W65C02S, a 65C02. Either name gets the mark. |
| 2 | How many bits are in a byte, and how many values can a byte hold? | 2 | Eight (1). 256, from 0 to 255 (1). |
| 3 | Write 255 in hex, and $10 in decimal. | 2 | $FF (1). 16 (1). Accept FF or 0xFF. "10" for the second is the commonest mistake, and gets nothing. |
| 4 | What's the difference between RAM and ROM? | 2 | RAM can be written, and forgets when the power goes off (1). ROM keeps its contents, and a program can't change it (1). A student who adds that the Hydra's ROMs are flash, which a programmer can rewrite (section 1.2), is right too. |
| 5 | How many tasks can the Hydra run at once, and how much memory of its own does each have? | 2 | Sixteen (1). 32K each, plus RAM banks from the memory cards (1). 32K alone gets the mark. |
| 6 | What is the bus? | 2 | The paths that join the processor to memory and to the other chips (1). They carry addresses, data and control signals. Any two of the three earn the second mark (1). |
| 7 | The 65C02 can address 64K. How does the Hydra give it megabytes? | 3 | On the scale. Parts of the 64K are windows onto bigger memories, and a register chooses which piece, or bank, shows through each. "It uses banks", with no register, is a 2. "It switches memory somehow" is a 1. |
| 8 | What is the kernel, and where is it kept? | 2 | The heart of HydraOS, which runs the other programs and shares the machine between them (1). In the kernel ROM, U6 (1). "In ROM" gets the mark. |
| 9 | What does the first program, `init`, do? | 2 | It sets the system up, such as the console, the RAM disks or the namespace. Naming any one of them earns the mark (1). Then it becomes the shell (1). The kernel starts `init` again if that shell ends, and for each new window, but that isn't needed for the marks. |
| 10 | What stops one task from spoiling another's memory? | 3 | On the scale. The T register chooses which 32K of the task RAM the processor sees, so no ordinary address in one task reaches another task's RAM. The kernel changes T at each switch, and HydraOS's own programs never write it. "Each task has its own memory" is a 2. Some students add that nothing in the hardware stops a program writing T at $FFF0 on purpose. That goes beyond the course, and it's a 3. Topic 19 says more. |

The set has 21 marks.

## Set 2. Using HydraOS (Chapters 8 and 10 to 13; Labs 3 and 5 to 9)

| | Question | Marks | Answer, and how to mark it |
|---|---|---|---|
| 1 | What does the prompt `0:/>` tell you? | 2 | {{language}}, the shell, is ready for a line (1). The current directory is the top of the SD card, `/sd/0` (1). |
| 2 | Which key stops a running program? Which says "my typing has ended"? | 2 | <kbd>CTRL</kbd>-<kbd>C</kbd> (1). <kbd>CTRL</kbd>-<kbd>D</kbd> (1). |
| 3 | Why is `/ram` a poor place to keep work? Where is a good one? | 2 | It's memory, emptied at every reset and power-off (1). The SD card, `/sd/0` (1). On a Hydra with no card, `/pc` gets the mark. |
| 4 | What's the difference between `>` and `>>`? | 2 | `>` sends output to a file, replacing what was there (1). `>>` adds it to the file's end (1). |
| 5 | What does `ls /rom/bin | wc -l` do? | 2 | It counts the names in `/rom/bin` (1). `ls`'s output goes through the pipe into `wc -l`, which counts lines (1). |
| 6 | You type {{hybasic: `pets = 3` ~ hylang: `(def {pets} 3)` ~ hyforth: `variable pets`, then `3 pets !`}}, and then `echo pets`. What does the Hydra print, and why isn't it 3? | 2 | `pets` (1). `echo` is a command, and {{hybasic: commands know nothing of HyBASIC's variables, so it only prints the word (1). `PRINT pets` would print 3. ~ hylang: commands know nothing of hylang's names, so it only prints the word (1). `(print pets)` would print 3. ~ hyforth: commands know nothing of HyForth's words, so it only prints the word (1). `pets @ .` would print 3.}} |
| 7 | How does the shell decide whether a line is {{language}}'s or a command? | 2 | By {{hybasic: how the line starts ~ hylang: how the line starts ~ hyforth: its first word}} (1). {{hybasic: A number, one of HyBASIC's own words, or a name with an `=` after it makes it HyBASIC's, and anything else ~ hylang: A bracket of any kind makes it hylang's, and anything else ~ hyforth: A number, or a word that HyForth knows, makes it HyForth's, and anything else}} is a command, which goes to rc (1). |
| 8 | What's a path? Give a full one and a relative one. | 3 | The directories that lead to a file (1). A full one starts from the root, like `/sd/0/bob/a.txt` (1). A relative one starts from the current directory, like `work/a.txt` (1). |
| 9 | What does `sleep 60 &` do, and how would you stop it? | 2 | It starts `sleep` in the background, so the prompt comes straight back (1). Find its task with `ps`, and `kill` that number (1). |
| 10 | What's a script, and how do you make one into a command? | 3 | A file of commands (1). Start it with `#!/bin/{{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}` (1). `#!/bin/rc` gets the mark too, for a script of commands alone. Put it in a directory that's part of `/bin`, and in `/sd/0/bin` to keep it (1). `/bin` alone gets the third mark. |

The set has 22 marks.

## Set 3. Devices (Chapters 14 to 19; Labs 10 to 14)

| | Question | Marks | Answer, and how to mark it |
|---|---|---|---|
| 1 | What is a driver? | 2 | A program that looks after a device (1), and offers it to other programs as files (1). |
| 2 | What are the two things you can do with a control file? | 2 | Read it, to see the device's settings (1). Write a line to it, to give the device a command (1). |
| 3 | What does `invalid argument` mean, from a device? | 1 | The driver didn't understand the command, or a number was out of range. Either half gets the mark. |
| 4 | Name the Hydra's three kinds of disk. Which keeps its files when the power is off? | 3 | SD cards, RAM disks and the ROM disk. Give 2 for all three, or 1 for two. The SD cards (1). A student who adds the ROM disk, which keeps its files and can't be changed, is right too. |
| 5 | What's a block? What's HydraFS? | 2 | 512 bytes, the unit a disk is read and written in (1). The Hydra's file system, its way of arranging files on a disk (1). |
| 6 | What note is number 60? How much higher is note 72? | 2 | Middle C (1). An octave, or twelve semitones (1). |
| 7 | In MML, what do `o4`, `l8` and `r` mean? | 3 | Octave 4 (1). Notes are eighth notes unless they say otherwise (1). A rest (1). |
| 8 | On the Vera X's bitmap, where is the dot (0, 0)? Which way does *y* go? | 2 | The top left (1). Down (1). |
| 9 | Why does an LED on a pin need a resistor, and why is it wired from +5 V to the pin? | 3 | To limit the current (1). A pin can take in more current than it can give out (1), so the LED is wired to light when the pin is 0 (1). |
| 10 | "On the Hydra, everything is a file." What does that buy? | 3 | On the scale. One set of commands, and every language's file words, reach everything, including disks, devices and even the tasks. There's nothing new to learn for each device. "You can use `cat` on devices" is a 2. |

The set has 23 marks.

## Set 4. Numbers and programming (Chapters 20, {{hybasic: 25 and 26 ~ hylang: 23 and 24 ~ hyforth: 21 and 22}}; Labs 6, 15 and 20 to 22; Project 7)

| | Question | Marks | Answer, and how to mark it |
|---|---|---|---|
| 1 | What does `calc '10 / 4'` print, and why isn't it 2.5? | 2 | `5/2` (1). The Hydra keeps fractions exactly, as fractions (1). |
| 2 | Write 10 in binary and in hex. | 2 | 1010 (1). A, or $A (1). |
<!-- if hybasic -->
| 3 | In HyBASIC, what does `PRINT 2 + 3 * 4` print? | 1 | 14. The `*` is done first. 20 gets nothing. |
<!-- if hylang -->
| 3 | In hylang, what does `(+ 2 (* 3 4))` give? | 1 | 14. The inner call is worked out first. 20 gets nothing. |
<!-- if hyforth -->
| 3 | In HyForth, what does `2 3 4 * + .` print? | 1 | 14. The `*` is done first, on the 3 and the 4. 20 gets nothing. |
<!-- end if -->
<!-- if hybasic -->
| 4 | `A$` is `"Hydra"`. What do `LEN(A$)`, `UCASE$(A$)` and `MID$(A$, 2, 3)` give? | 3 | 5 (1). `HYDRA` (1). `ydr`: three letters, starting at the second (1). |
<!-- if hylang -->
| 4 | `s` is `"Hydra"`. What do `(len s)`, `(str-upper s)` and `(substring s 1 3)` give? | 3 | 5 (1). `"HYDRA"` (1). `"ydr"`: three letters, starting at place 1, because the first letter is at place 0 (1). |
<!-- if hyforth -->
| 4 | In HyForth, what do `s" Hydra" type`, `s" Hydra" . drop` and `s" Hydra" drop c@ emit` print? | 3 | `Hydra` (1). 5, because the length is on top (1). `H`, the letter at the string's address (1). |
<!-- end if -->
<!-- if hybasic -->
| 5 | What does `PRINT X` print, if nothing has been put in `X`? | 1 | 0. |
<!-- if hylang -->
| 5 | What does `(print x)` do, if nothing has been given the name `x`? | 1 | It gives an error, `Unbound Symbol 'x'`. Any answer that says hylang doesn't know `x` gets the mark. |
<!-- if hyforth -->
| 5 | What does `drop` do, if the stack is empty? | 1 | It gives an error, `stack underflow`. Any answer that says there was nothing to take gets the mark. |
<!-- end if -->
| 6 | What's the difference {{hybasic: between `SHELL "date"` and `SHELL$("date")`? ~ hylang: between `(sh "date")` and `(sh-out "date")`? ~ hyforth: between `s" date" sh` and `s" date" sh-out`?}} When would you want the second? | 3 | The first runs the command, and its output goes to the screen (1). The second gives the program the output, as a string (1). It's for when the program needs to use the answer: to keep it, cut it up or count it. Any one use gets the mark (1). |
<!-- if hybasic -->
| 7 | In HyBASIC, what does `A = A + 1` mean? | 2 | Work out `A + 1` (1), and put the answer back in `A` (1). "Add one to `A`" gets both. "A equals A plus one", read as algebra, gets nothing. That's the point of the question. |
<!-- if hylang -->
| 7 | In hylang, what does `(def {a} (+ a 1))` do? | 2 | It works out `(+ a 1)` (1), and gives the answer the name `a` (1). "Adds one to `a`" gets both. |
<!-- if hyforth -->
| 7 | In HyForth, `a` is a variable. What does `a @ 1+ a !` do? | 2 | It fetches the number in `a`, and adds 1 (1), and stores the answer back in `a` (1). "Adds one to `a`" gets both. |
<!-- end if -->
<!-- if hybasic -->
| 8 | What's the difference between a `FOR` loop and a `DO` loop? | 2 | `FOR` counts a known number of times (1). `DO` goes on while, or until, a test is true (1). |
<!-- if hylang -->
| 8 | What's the difference between `dotimes` and `while`? | 2 | `dotimes` goes round a known number of times, and counts them (1). `while` goes on as long as a test is true (1). |
<!-- if hyforth -->
| 8 | What's the difference between `do` ... `loop` and `begin` ... `until`? | 2 | `do` goes round a known number of times, and counts them (1). `begin` ... `until` goes on until a test is true (1). |
<!-- end if -->
<!-- if hybasic -->
| 9 | A variable, a loop and a decision: write one line of each, in HyBASIC. | 3 | One mark for each line that would really run. For example, `N = 5`, then `FOR I = 1 TO 10 : PRINT I : NEXT`, then `IF N > 3 THEN PRINT "big"`. |
<!-- if hylang -->
| 9 | A name, a loop and a decision: write one line of each, in hylang. | 3 | One mark for each line that would really run. For example, `(def {n} 5)`, then `(dotimes {i 10} (print i))`, then `(if (> n 3) "big" "small")`. |
<!-- if hyforth -->
| 9 | A variable, a loop and a decision: write one line of each, in HyForth. | 3 | One mark for each line that would really run. For example, `variable n  5 n !`, then `: count ( -- ) 10 0 do i . loop ;`, then `: big? ( n -- ) 3 > if ." big" then ;`. A loop or a decision with no definition round it gets nothing. |
<!-- end if -->
<!-- if hybasic -->
| 10 | Machine code counts to ten thousand more than twenty times faster than HyBASIC. Why, and what does it cost? | 3 | On the scale. The processor runs machine code directly. HyBASIC is a program itself, which has to read each statement and see what kind of number it has, because its numbers can be any size, or fractions. The cost is that machine code is longer, harder to write and easier to get wrong, and its numbers are only one or two bytes unless the program does more. A 3 needs both the reason and the cost. |
<!-- if hylang -->
| 10 | Machine code counts to ten thousand more than twenty times faster than hylang. Why, and what does it cost? | 3 | On the scale. The processor runs machine code directly. hylang is a program itself, which has to follow each expression and see what kind of number it has, because its numbers can be any size, or fractions. The cost is that machine code is longer, harder to write and easier to get wrong, and its numbers are only one or two bytes unless the program does more. A 3 needs both the reason and the cost. |
<!-- if hyforth -->
| 10 | Machine code counts to ten thousand about four times faster than HyForth. Why, and what does it cost? | 3 | On the scale. The processor runs machine code directly. HyForth does each word by calling a routine, which takes its numbers from the stack, and puts the answer back. The machine code keeps the count in the processor's own registers. The cost is that machine code is longer, harder to write and easier to get wrong. A 3 needs both the reason and the cost. |
<!-- end if -->
| 11 | An egg timer has to count the seconds and watch the keys. Why can't it just wait for a key? What does it do instead? | 3 | While it waits for the key, it can't count (1). It asks for both as events, and waits for whichever comes first (1). Then it calls that one's handler (1). |

The set has 25 marks.

## Set 5. Machine language (Chapters 30 to 33; Labs 24 to 26)

| | Question | Marks | Answer, and how to mark it |
|---|---|---|---|
| 1 | Name the 65C02's three 8-bit registers for data. | 1 | A, X and Y. All three for the mark. |
| 2 | What does the program counter hold? | 1 | The address of the next instruction. |
| 3 | What's the difference between `lda #$10` and `lda $10`? | 2 | The first loads the number $10 (1). The second loads the byte stored at address $10 (1). |
| 4 | $FF + $01, in one byte: what's the result, and what's the carry? | 2 | $00 (1), with a carry of 1 (1). |
| 5 | What does `bne loop` do? | 2 | It goes to `loop` if the last result wasn't zero, which is when the Z flag is 0 (1). Otherwise it carries on with the next instruction (1). |
| 6 | What do `jsr` and `rts` do? | 2 | `jsr` calls a subroutine, and keeps on the stack the place to come back to (1). `rts` returns from one (1). |
| 7 | What's the zero page, and why is it special? | 3 | Addresses $0000 to $00FF (1). Instructions that use it are shorter and quicker (1). Pointers must be kept there (1). |
| 8 | What does an assembler do? And a disassembler? | 2 | An assembler turns assembly language into machine code (1). A disassembler turns machine code back into assembly language (1). |
| 9 | In `db`, what do `s`, `b` and `c` do? | 3 | `s` steps one instruction (1). `b` sets a breakpoint (1). `c` continues, to the next breakpoint or the end (1). |
| 10 | A program assembles with no errors, and prints the wrong thing. What does that tell you, and what do you do? | 3 | On the scale. The assembler only checks that the program is written correctly, not that it does what you meant. Step through it in `db`, and compare each register with what you expected. A 2 says "use the debugger" without saying what to look for. |

The set has 21 marks.

## Set 6. Building (Chapters 3 to 6; the Team Build Log)

| | Question | Marks | Answer, and how to mark it |
|---|---|---|---|
| 1 | Name three safety rules for soldering. | 3 | Any three, one mark each. Wear glasses. Keep the iron in its stand. Don't breathe the fumes. No food or drink. Wash your hands. Unplug the power before touching the board. |
| 2 | What do you do for a burn? | 2 | Cool running water, at once, for at least ten minutes (1). Tell an adult (1). |
| 3 | A resistor's bands are brown, black, orange. What's its value? | 1 | 10 kΩ, from 1, 0, and three zeros. 10,000 ohms gets the mark. |
| 4 | A capacitor is marked 104. What's its value? | 1 | 100 nF, from 10 and four zeros, in picofarads. 0.1 µF or 100,000 pF gets the mark. |
| 5 | Which parts must go in the right way round? | 3 | Electrolytic capacitors (1). Chips and their sockets (1). One more of resistor networks, the reset chip, the oscillators, the battery and its holder, and LEDs (1). |
| 6 | What does a good solder joint look like? | 2 | A small, shiny cone (1) that has flowed onto both the pad and the lead (1). |
| 7 | Why is the power tested before any chip goes in? | 2 | A power fault found then harms nothing (1). With the chips in, it could destroy them (1). |
| 8 | What are the terminal's settings for a Hydra? | 3 | 9600 baud (1). 8 data bits, no parity, 1 stop bit (1). Flow control XON/XOFF (1). |
| 9 | The power light is on, and nothing appears on the terminal. Name the first three things to check. | 3 | One mark each. Check the port and the speed. Check the cable, which must be RS-232, not TTL, and not null-modem. Press reset. The jumpers and the chips come next, and earn a mark only in place of one of these. |
| 10 | Why change only one thing at a time when finding a fault? | 3 | On the scale. So that you know which change made the difference. Change two things, and whatever happens, you've learned nothing. "Because the manual says so" is a 0. |

The set has 23 marks.

## Set 7. Reading what the Hydra printed (the whole course)

Every lesson, students read what the Hydra says back to them. These questions test that skill. Each one shows a
real transcript, the Hydra's own output, and asks what it means or what happened. Each goes with a lab, so choose
the ones your students have done. The table at the end of this topic says which lab each needs.

To make a paper, copy each question with its transcript, and leave out the answer. Four questions, 2, 4, 9 and 10,
test working out what was typed from what the Hydra printed. For these, **the paper shows the output alone**. Each
says which typed line to blank, and what the paper prints in its place, and the student writes the line in. The
transcript here stays whole, so that you can check the answer.

The set has 30 marks.

**1.** A student typed three lines, and the Hydra answered each one. What went wrong in each line? *(3 marks)*

<!-- if hybasic -->
```session
0:/> dat
rc: dat: not found
0:/> PRNT 2 + 3
rc: PRNT: not found
0:/> cat /ram/notes.txt
cat: /ram/notes.txt: not found
```

*Answer.* One mark for each line (section 8.4):

* There's no program called `dat`. It's `date`, mistyped.
* `PRNT` is `PRINT`, mistyped. HyBASIC has no such word, so the line went to rc, which looked for a program of that
  name.
* There's no file `/ram/notes.txt`. Either the name is wrong, or the file has gone, because `/ram` is emptied at
  every reset. Either reason gets the mark.
<!-- if hylang -->
```session
0:/> dat
rc: dat: not found
0:/> (plus 2 3)
=> Error: Unbound Symbol 'plus'
0:/> cat /ram/notes.txt
cat: /ram/notes.txt: not found
```

*Answer.* One mark for each line (section 8.4):

* There's no program called `dat`. It's `date`, mistyped.
* hylang has no function called `plus`. It's `+`. The line starts with a parenthesis, so hylang took it, and the message is
  hylang's.
* There's no file `/ram/notes.txt`. Either the name is wrong, or the file has gone, because `/ram` is emptied at
  every reset. Either reason gets the mark.

<!-- if hyforth -->
```session
0:/> dat
rc: dat: not found
0:/> 2 3 plus .
plus ?
0:/> cat /ram/notes.txt
cat: /ram/notes.txt: not found
```

*Answer.* One mark for each line (section 8.4):

* There's no program called `dat`. It's `date`, mistyped.
* HyForth has no word called `plus`. It's `+`. The line starts with a number, so HyForth took it, and the message is
  HyForth's.
* There's no file `/ram/notes.txt`. Either the name is wrong, or the file has gone, because `/ram` is emptied at
  every reset. Either reason gets the mark.
<!-- end if -->

**2.** A student typed `sleep 60 &`, and then a command that listed the tasks. What did they type at the blank?
Which task is `sleep`, and what would you type to stop it? Why wouldn't <kbd>CTRL</kbd>-<kbd>C</kbd> stop it?
*(3 marks)*

*The paper shows the output alone.* It prints `/> ______` in place of `/> ps`.

<!-- if hybasic -->
```session
0:/> sleep 60 &
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         18.8     0  kernel
   1  wait    -          0.1     1  basic
   2  event   -          0.1     2  basic
   3  sleep    1         0.0     3  sleep
   4  ready    1         0.0     1  ps
  10  sleep   -          0.3    10  cons
  11  event   -          0.1    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.1    15  storage
```
<!-- if hylang -->
```session
0:/> sleep 60 &
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         14.1     0  kernel
   1  wait    -          4.4     1  hylang
   2  event   -          4.1     2  hylang
   3  sleep    1         0.0     3  sleep
   4  ready    1         0.0     1  ps
  10  sleep   -          0.3    10  cons
  11  event   -          0.1    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.6    15  storage
```

<!-- if hyforth -->
```session
0:/> sleep 60 &
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         18.5     0  kernel
   1  ready   -          0.2     1  forth
   2  event   -          0.2     2  forth
   3  sleep    1         0.0     3  sleep
  10  sleep   -          0.3    10  cons
  11  event   -          0.1    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.6    15  storage
```
<!-- end if -->

*Answer.* `ps`, which lists the tasks (1). Task 3, and `kill 3` stops it (1). Both halves are needed for the mark.
<kbd>CTRL</kbd>-<kbd>C</kbd> goes only to the group of the window you're typing in. That's the group of the shell,
task 1, `{{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}`, which is group 1. `sleep` was started with `&`, so it has a group of its own, 3 (1). "Because it's
in the background" gets the mark. Section 9.5 explains groups.

**3.** A group has just built its Hydra. Its one memory card has three RAM modules, and its Vera X isn't in
yet. When they switched it on, it printed this, and then they typed `free`. Did the power-on self test find a fault?
How many RAM modules did the Hydra find? What should the group check? *(3 marks)*

<!-- if hybasic -->
<!-- session --boot --modules 2 --no-vera --no-rtc
-->

```session
Hydra-16: kernel ABI 2
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000
POST ok
RAM modules: 02
task F: storage
task E: kdev
task 1: init
HydraOS 2.0 for the Hydra-16
init: up in task 01
T ST FL PA CPU    NAME
0 01 00 FF 000054 kernel
1 01 00 FF 000012 init
C 08 01 FF 000019 cons
D 04 01 FF 000003 snd
E 06 01 FF 000010 kdev
F 04 01 FF 000067 storage
hello, from init
init: hello ended: code $07 (bye)
HyBASIC (QuickBASIC's kind), BYE to end
0:/> free
ram     256 KB a task (2 modules)
shared  1024 KB, 512 KB in segments (1), 512 KB free
```
<!-- if hylang -->
<!-- session --boot --modules 2 --no-vera --no-rtc
-->

```session
Hydra-16: kernel ABI 2
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000
POST ok
RAM modules: 02
task F: storage
task E: kdev
task 1: init
HydraOS 2.0 for the Hydra-16
init: up in task 01
T ST FL PA CPU    NAME
0 01 00 FF 000054 kernel
1 01 00 FF 000012 init
C 08 01 FF 000019 cons
D 04 01 FF 000003 snd
E 06 01 FF 000010 kdev
F 04 01 FF 000067 storage
hello, from init
init: hello ended: code $07 (bye)
hylang (danlang on the Hydra-16)
Type 'exit' to Exit

0:/> free
ram     256 KB a task (2 modules)
shared  1024 KB, 512 KB in segments (1), 512 KB free
```

<!-- if hyforth -->
<!-- session --boot --modules 2 --no-vera --no-rtc
-->

```session
Hydra-16: kernel ABI 2
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000
POST ok
RAM modules: 02
task F: storage
task E: kdev
task 1: init
HydraOS 2.0 for the Hydra-16
init: up in task 01
T ST FL PA CPU    NAME
0 01 00 FF 000054 kernel
1 01 00 FF 000012 init
C 08 01 FF 000019 cons
D 04 01 FF 000003 snd
E 06 01 FF 000010 kdev
F 04 01 FF 000067 storage
hello, from init
init: hello ended: code $07 (bye)
HyForth (Forth 2012), bye to end
0:/> free
ram     256 KB a task (2 modules)
shared  1024 KB, 512 KB in segments (1), 512 KB free
```
<!-- end if -->

*Answer.* There's no fault. It says `POST ok`, and every number on the `POST` and `RAM` lines is 0 (1). It found
two modules, as `RAM modules: 02` and `free` both show (1). So one module isn't being found. Take the
card out, check that its gold contacts are clean, and push it in again, fully down (section 6.7). Any one of those
checks gets the mark (1). A student who hasn't built a Hydra gets it for saying that one module isn't working, or
that the card isn't fully in.

**4.** A student wanted a file with two lines in it, `one` and `two`, but the file held only `two`. What did they
type at the blank, and why was `one` lost? What should they have typed? *(2 marks)*

*The paper shows the output alone.* It prints `/> ______` in place of `/> echo two >/ram/n.txt`.

```session
0:/> echo one >/ram/n.txt
0:/> echo two >/ram/n.txt
0:/> cat /ram/n.txt
two
```

*Answer.* They typed `echo two >/ram/n.txt`. Its single `>` replaced what was in the file, so `one` was lost (1).
Any line that writes `two` with a single `>` gets the mark. They should have typed `echo two >>/ram/n.txt`,
because `>>` adds to the end of the file (1).

**5.** A student tried out the control file of the I/O header's pins. Both error messages start with `echo`. Which
program refused each line? Why was each one refused? Which pin is an output now, and is it on or off? *(3 marks)*

```session
0:/> echo fly >/dev/gpio/ctl
echo: write error: invalid argument
0:/> echo out 2 >/dev/gpio/ctl
0:/> echo 1 >/dev/gpio/2
0:/> echo 9 >/dev/gpio/2
echo: write error: invalid argument
0:/> cat /dev/gpio/ctl
0 in 1
1 in 1
2 out 1
3 in 1
4 in 1
5 in 1
6 in 1
7 in 1
ca1 fall 0
ca2 in
```

*Answer.* The pins' driver refused both, and `echo` only reported that its write had failed (1). The driver doesn't
know a command `fly`, and a pin can only be set to 0 or 1, so 9 is out of range. Both reasons are needed for the
mark (1). Pin 2 is an output, and it's on, because its line says `2 out 1` (1). Sections 14.5 and 19.2 have more.

**6.** A student made a tiny file on the SD card, and looked at the free space before and after. How long is the
file? How much less free space is there on the card? Why aren't the two the same? *(3 marks)*

```session
0:/> df
disk  kind   size        free        label
0     sdhc   16380 KB    14308 KB    HYDRA-16
x     rom    591 KB      5 KB        ROM
r     ram    255 KB      252 KB      RAM
s     sram   511 KB      510 KB      SRAM
0:/> echo x >/sd/0/tiny
0:/> ls -l /sd/0/tiny
--rw-rw-rw- f0        2 2026-10-12 09:41 /sd/0/tiny
0:/> df
disk  kind   size        free        label
0     sdhc   16380 KB    14304 KB    HYDRA-16
x     rom    591 KB      5 KB        ROM
r     ram    255 KB      252 KB      RAM
s     sram   511 KB      510 KB      SRAM
```

*Answer.* Two bytes, the `x` and the end of the line (1). There's 4 KB less: the free columns of the two `df` lines
differ by 4 KB (1). A disk gives space to a file a cluster at a time, and a cluster on a card is 4K (section 16.5).
"The disk gives out space in whole pieces" gets the mark (1).

<!-- if hybasic -->
**7.** What does `type mismatch` mean? The student then put the line right in two ways. How does each one work?
*(3 marks)*

```session
0:/> N = 3
0:/> PRINT "I have " + N
type mismatch
0:/> PRINT "I have"; N
I have 3
0:/> PRINT "I have" + STR$(N)
I have 3
```

*Answer.* The line tried to add a number to a string, and HyBASIC won't (1). A `;` prints one thing after another, of
any kind, so nothing has to be added (1). `STR$` turns the number into a string, and two strings can be joined with `+`
(1).

**8.** This program printed three names, and then stopped with an error. What does the message mean? Give two different
ways to put the program right. *(3 marks)*

```session
0:/> 10 FOR I = 1 TO 4
0:/> 20 READ N$
0:/> 30 PRINT N$
0:/> 40 NEXT
0:/> 50 DATA Ana, Bob, Cy
0:/> RUN
Ana
Bob
Cy
line 20: out of DATA
```

*Answer.* The `READ` in line 20 wanted another name, and there were none left (1). There are only three names, but the
loop goes round four times. So make line 10 `FOR I = 1 TO 3` (1), or add a fourth name to line 50 (1). A loop that ends
at a special last name, such as `end`, gets a mark too.

**9.** What went wrong at the first `RUN`? What did the student type at the blank to put it right, and
why does that work? Why does the program print 10? *(3 marks)*

*The paper shows the output alone.* It prints `/> ______` in place of `/> 50 PRINT T`.

```session
0:/> 10 T = 0
0:/> 20 FOR I = 1 TO 4
0:/> 30 T = T + I
0:/> 40 NEXT
0:/> 50 PRNT T
0:/> RUN
line 50: syntax error
0:/> 50 PRINT T
0:/> RUN
 10
```

*Answer.* Line 50 has `PRNT`, a mistyped `PRINT`, which HyBASIC doesn't understand (1). The student typed
`50 PRINT T`, line 50 again, and a line with the same number replaces the old one. Both halves are needed for the
mark (1). `T = T + I` adds each `I` to the total in turn, and 1 + 2 + 3 + 4 is 10 (1).
<!-- if hylang -->
**7.** What does the error mean? The student then put the line right in two ways. How does each one work?
*(3 marks)*

```session
0:/> (def {n} 3)
=> NIL
0:/> (print (+ n " apples"))
Error: '+' adds numbers, or joins values to a string
=> NIL
0:/> (print n "apples")
3 apples
=> NIL
0:/> (print (+ "I have " n " apples"))
I have 3 apples
=> NIL
```

*Answer.* `n` is a number, so `+` was adding numbers, and it can't add a string to one (1). `print` shows one thing
after another, of any kind, so nothing has to be added (1). When the first thing that `+` is given is a string, it
joins the others to it, numbers too (1).

**8.** This line was meant to print three names. Which one is missing, and why? What does the error mean? Put the line
right. *(3 marks)*

```session
0:/> (def {names} {"Ana" "Bob" "Cy"})
=> NIL
0:/> (each {i (range 1 4)} (print (nth i names)))
Bob
Cy
Error: 'nth': the list has no such item
=> NIL
```

*Answer.* `Ana` is missing, because `nth` counts from 0, and the loop started at 1 (1). The last time round, `i` was 3, and
the last item is number 2, so there was no such item (1). `(range 0 3)` puts it right, and so does `(each {n names}
(print n))`, which needs no numbers at all (1).

**9.** What went wrong with the first line? What did the student type at the blank to put it right, and
why does that work? Why does the last line give 20? *(3 marks)*

*The paper shows the output alone.* It prints `/> ______` in place of `/> (fun {double n} {* n 2})`.

```session
0:/> (fun {double n} (* n 2))
=> Error: Unbound Symbol 'n'
0:/> (fun {double n} {* n 2})
=> NIL
0:/> (double (double 5))
=> 20
```

*Answer.* The body is in parentheses, so hylang tried to work it out at once, when `n` had no value yet (1). The student typed
`(fun {double n} {* n 2})`. Braces keep the body as it is, until the function is called. Both halves are needed for the
mark (1). The inner `double` gives 10, and the outer one doubles that (1).

<!-- if hyforth -->
**7.** This word was meant to print how many apples there are. What does the first answer mean? The student then put it right.
What was missing? What's the third line for? *(3 marks)*

```session
0:/> variable apples  3 apples !
0:/> apples .
16167
0:/> : how-many ( -- ) apples @ . ." apples" cr ;
0:/> how-many
3 apples
```

*Answer.* `apples` leaves the address of the variable, which is where the number is kept in memory, and not the number (1). `@` fetches
the number that's there (1). The third line makes a new word, `how-many`, which fetches the number and prints it with the word "apples" after it (1).

**8.** This word was meant to print the numbers from 1 to 5. Which one is missing, and why? Put the word right. What does the error
mean, and how do you get round it? *(3 marks)*

```session
0:/> : five ( -- ) 5 1 do i . loop ;
0:/> five
1 2 3 4
0:/> 6 1 do i . loop
do: compile only
```

*Answer.* The 5 is missing, because `do` stops before its limit (1). `: five ( -- ) 6 1 do i . loop ;` puts it right (1). `do` works only while
a word is being made, so the loop has to be inside a `:` ... `;` (1).

**9.** What went wrong with the first line? What did the student type at the blank to put it right, and
why does that work? Why does the last line print 20? *(3 marks)*

*The paper shows the output alone.* It prints `/> ______` in place of `/> : double ( n -- n*2 ) 2* ;`.

```session
0:/> : double ( n -- n*2 ) 2*;
2*; ?
0:/> : double ( n -- n*2 ) 2* ;
0:/> 5 double double .
20
```

*Answer.* There's no space before the `;`, so HyForth read `2*;` as one word, and it knows no such word (1). The student typed
`: double ( n -- n*2 ) 2* ;`. With the space, `2*` and `;` are two words, and the definition can end. Both halves are needed for the
mark (1). The first `double` leaves 10 on the stack, and the second takes that and leaves 20 (1).
<!-- end if -->

**10.** *Machine language.* A student loaded `stars` into the debugger, with its labels, and listed its first nine
instructions. What did they type at the blank? Which instruction jumps back, and to which one? What value of `row`
ends the loop, and so how many times is `line` called? How many bytes is `jsr line`, and how can you tell?
*(4 marks)*

*The paper shows the output alone.* It prints `db> ______` in place of `db> d main 9`.

<!-- session
cd /ram
!file samples/stars.s
as -l stars.s
db ./stars
l /lib/as/hydra.inc
l stars.lbl
-->

```session
db> d main 9
0830  A9 01     lda #$01                 ; main
0832  85 22     sta row                  ; main+2
0834  A5 22     lda row                  ; main+4
0836  20 42 08  jsr line                 ; main+6
0839  E6 22     inc row                  ; main+9
083B  A5 22     lda row                  ; main+B
083D  C9 06     cmp #$06                 ; main+D
083F  D0 F3     bne main+4               ; main+F
0841  60        rts                      ; main+11
```

*Answer.* `d main 9`, which disassembles nine instructions from `main`. `d 0830 9` gets the mark too. `d main` alone
doesn't: it lists twelve, as section 33.1 says (1). `bne main+4` jumps back to `lda row`, at 0834 (1). The loop ends
when `row` is 6, from `cmp #$06`. `row` starts at 1, so `line` is called five times, for rows 1 to 5 (1). `jsr line`
is three bytes, `20 42 08`, because the next instruction starts three bytes on, at 0839 (1).

## The questions by tag

The table's columns are these.

- **Needs** is the lab, unit or chapter section a student must have done.
- **Kind** is recall, reading a transcript, predicting, explaining, or writing. Reading a transcript means saying
  what something the Hydra shows means. Predicting means saying what a line will do.
- **Taught in** is the courses whose plans teach what the question needs. "Y" is the year in Topic 2. A, B, C and E are
  the shapes in Topic 18. Shape D, the club, isn't in
  that column, because its routes between them reach every lab.
- **Papers** is the papers that use the question. "Y1", "Y2" and "Y3" are the year's three. "C0" is Shape C's
  start-of-course check, and "C1" its first paper.

| Q | Needs | Passport | Kind | Marks | Taught in | Papers |
|---|---|---|---|---|---|---|
| 1.1 | Lab 1 | Understanding 1 | Recall | 1 | Y A B C E | Y1 A B C0 C1 D |
| 1.2 | Lab 1 | Programming 1 | Recall | 2 | Y A B C E | Y1 B C0 C1 |
| 1.3 | Labs 1, 15 | Programming 1 | Recall | 2 | Y A B C E | Y1 A B C1 D |
| 1.4 | Lab 1 | Understanding 1 | Recall | 2 | Y A B C E | Y1 B C0 C1 |
| 1.5 | Labs 1, 4 | Understanding 2 | Recall | 2 | Y A B C E | Y1 B C1 E |
| 1.6 | Lab 1 | Understanding 1 | Recall | 2 | Y A B C E | |
| 1.7 | Lab 4; 9.2 | Understanding 1 | Explaining | 3 | Y B C E | Y1 C1 E |
| 1.8 | Labs 1, 4 | Understanding 3 | Recall | 2 | Y A B C E | |
| 1.9 | Lab 4; 9.5 | Understanding 5 | Recall | 2 | Y B C E | Y1 C1 |
| 1.10 | Lab 4; 9.3 | Understanding 2 | Explaining | 3 | Y B C E | Y1 C1 |
| 2.1 | Lab 3 | Using 3 | Reading a transcript | 2 | Y A B C | Y1 A B C0 C1 |
| 2.2 | Lab 3 | Using 3 | Recall | 2 | Y A B C | Y1 A B C1 D |
| 2.3 | Labs 2, 3 | Using 6 | Explaining | 2 | Y A B C | Y1 A B C1 D |
| 2.4 | Labs 3, 5 | Using 9 | Recall | 2 | Y A B C | |
| 2.5 | Lab 5 | Using 9 | Predicting | 2 | Y A B C | Y1 A B C1 |
| 2.6 | Lab 5 | | Predicting | 2 | Y A B C | Y1 C1 |
| 2.7 | Lab 5 | | Recall | 2 | Y A B C | Y1 |
| 2.8 | Lab 7 | Using 4 | Recall | 3 | Y A B C E | Y1 A B C1 |
| 2.9 | Lab 4 | Using 11 | Recall | 2 | Y A B C E | |
| 2.10 | Lab 6's extras, or Project 4 | Using 10 | Recall | 3 | Y B C, and A with Project 4 | Y1 A B C1 |
| 3.1 | Lab 10 | Devices 1 | Recall | 2 | Y B C E | Y2 B C1 |
| 3.2 | Lab 10 | Devices 1 | Recall | 2 | Y B C E | B C1 |
| 3.3 | Lab 10 | Devices 1 | Reading a transcript | 1 | Y B C E | |
| 3.4 | Lab 11 | Devices 2 | Recall | 3 | Y C | Y2 C1 |
| 3.5 | Lab 11 | Devices 2 | Recall | 2 | Y C | |
| 3.6 | Lab 12 | Devices 3 | Recall | 2 | Y A C | Y2 A C1 D |
| 3.7 | Lab 12 | Devices 3 | Recall | 3 | Y A C | A C1 |
| 3.8 | Lab 13 | Devices 4 | Recall | 2 | Y A C | Y2 A C1 D |
| 3.9 | Lab 14 | Devices 5 | Explaining | 3 | Y C E | Y2 C1 |
| 3.10 | Labs 10, 14 | Understanding 4 | Explaining | 3 | Y B C E | Y2 C1 |
| 4.1 | Lab 15 | | Predicting | 2 | Y B C | Y2 B C2 |
| 4.2 | Labs 1, 15 | Programming 1 | Recall | 2 | Y A B C E | B C0 C2 |
| 4.3 | Lab 20 | Programming 2 | Predicting | 1 | Y A B C | Y2 C2 D |
| 4.4 | Lab 21's extras | Programming 2 | Recall | 3 | Y A C | Y2 |
| 4.5 | Lab 20 | Programming 3 | Predicting | 1 | Y A B C | D |
| 4.6 | Lab 6 | Programming 6 | Explaining | 3 | Y A B C | |
| 4.7 | Lab 20 | Programming 3 | Explaining | 2 | Y A B C | Y2 A B C2 D |
| 4.8 | Lab 21 | Programming 3 | Recall | 2 | Y A B C | Y2 B C2 |
| 4.9 | Lab 20 | Programming 3 | Writing | 3 | Y A B C | Y2 C2 |
| 4.10 | Project 7; 27.6 | Machine language 3 | Explaining | 3 | Y C | Y3 C2 |
| 4.11 | Lab 22's extras, or Project 10; {{hybasic: 26.9 ~ hylang: 24.9 ~ hyforth: 22.10}} | Programming 7 | Explaining | 3 | Y C | Y2 C2 |
| 5.1 | Lab 24 | Machine language 1 | Recall | 1 | Y C E | Y3 C2 E |
| 5.2 | Lab 24 | Machine language 1 | Recall | 1 | Y C E | E |
| 5.3 | Lab 24 | Machine language 2 | Recall | 2 | Y C E | Y3 C2 E |
| 5.4 | Lab 24 | Machine language 1 | Predicting | 2 | Y C E | Y3 C2 |
| 5.5 | Lab 24 | Machine language 2 | Recall | 2 | Y C E | Y3 C2 |
| 5.6 | Lab 25 | Machine language 2 | Recall | 2 | Y C E | Y3 |
| 5.7 | Labs 24, 25 | Machine language 3 | Explaining | 3 | Y C E | Y3 C2 E |
| 5.8 | Labs 25, 26 | Machine language 3 and 4 | Recall | 2 | Y C E | |
| 5.9 | Lab 26, with its extras | Machine language 5 | Recall | 3 | Y C E | Y3 C2 |
| 5.10 | Lab 26 | Machine language 5 | Explaining | 3 | Y C E | Y3 C2 |
| 6.1 | Unit 1 | Building 1 | Recall | 3 | Y | Y1 D |
| 6.2 | Unit 1 | Building 1 | Recall | 2 | Y | Y1 D |
| 6.3 | Unit 1 | Building 2 | Recall | 1 | Y | Y1 D |
| 6.4 | Unit 1 | Building 2 | Recall | 1 | Y | Y1 |
| 6.5 | Unit 1 | Building 5 | Recall | 3 | Y | Y1 |
| 6.6 | Unit 1 | Building 3 | Recall | 2 | Y | Y1 |
| 6.7 | Unit 4 | Building 6 | Explaining | 2 | Y | Y2 |
| 6.8 | Unit 6 | | Recall | 3 | Y | Y2 |
| 6.9 | Unit 6 | Building 7 | Recall | 3 | Y | Y2 |
| 6.10 | Unit 6 | Building 7 | Explaining | 3 | Y | Y2 |
| 7.1 | Lab 3 | Using 2 | Reading a transcript | 3 | Y A B C | Y1 A D |
| 7.2 | Lab 4 | Using 11 | Reading a transcript | 3 | Y A B C E | Y1 B C1 E |
| 7.3 | Lab 4; Unit 5, or section 5.7 | Understanding 5 | Reading a transcript | 3 | Y B C E | Y2 C1 |
| 7.4 | Lab 5 | Using 9 | Reading a transcript | 2 | Y A B C | Y1 A B C1 |
| 7.5 | Lab 10 | Devices 1 | Reading a transcript | 3 | Y B C E | B C1 |
| 7.6 | Lab 11 | Devices 2 | Reading a transcript | 3 | Y C | Y2 C1 |
| 7.7 | Labs 6, 20 | Programming 8 | Reading a transcript | 3 | Y A B C | Y2 C2 |
| 7.8 | Lab 21 | Programming 8 | Reading a transcript | 3 | Y A B C | |
| 7.9 | Lab 20 | Programming 8 | Reading a transcript | 3 | Y A B C | Y2 A B C2 |
| 7.10 | Lab 26 | Machine language 4 | Reading a transcript | 4 | Y C E | Y3 C2 |

Sets 1 to 6 lean on recall. Of the bank's 71 questions, 39 are recall. Twelve ask what something the Hydra printed
means: Set 7's ten, and 2.1 and 3.3. Four of Set 7's, 7.2, 7.4, 7.9 and 7.10, show the output alone, and also ask
what was typed. Thirteen more ask for an explanation, 6 for a prediction and 1 for code. Each paper in Topics 2 and 18
takes a few of Set 7's questions in place of recall ones. The lab questions that Topic 7 samples, and the exit
tickets, ask for more explaining. 
