# Topic 16. A Bank of Questions

Sixty short-answer questions, in six sets of ten, with answers and marks. Each set goes with a stretch of the
course, and runs from recall (the first few) to explanation (the last few). Use them as a starter, an exit ticket,
a homework or a test. Topic 7 says how they fit, and Topic 2 gives each course shape its own paper, by question
number. "2.4" means Set 2, question 4.

## How to mark them

Each question has its marks, and each answer says what earns them. The answers are models. Any answer that shows
the same understanding is right, in the student's own words.

* **One mark a point.** Most questions have a mark for each thing they ask, so a two-part question has two marks.
  The answer says which part earns which.
* **Three-mark "why" questions** are marked on Topic 7's scale: 3 for right with the reason in the student's own
  words, 2 for right without the reason, 1 for the right idea with a mistake, and 0 for nothing that shows the
  idea. They're marked "on the scale" below.
* **Time.** Allow about two minutes for every three marks. A set of ten takes about 15 minutes, and a paper of 40
  marks about half an hour.

The table at the end of this topic tags every question: the lab or chapter it needs, its Passport skill, its kind,
and the shapes that teach it and use it.

## Set 1. The machine (Chapters 1 and 7; Labs 1 and 4)

| | Question | Marks | Answer, and how to mark it |
|---|---|---|---|
| 1 | What is the Hydra's processor called? | 1 | The W65C02S, a 65C02. Either name gets the mark. |
| 2 | How many bits are in a byte, and how many values can a byte hold? | 2 | Eight (1). 256, from 0 to 255 (1). |
| 3 | Write 255 in hex, and $10 in decimal. | 2 | $FF (1). 16 (1). Accept FF or 0xFF. "10" for the second is the commonest mistake, and gets nothing. |
| 4 | What's the difference between RAM and ROM? | 2 | RAM can be written, and forgets when the power goes off (1). ROM keeps its contents, and a program can't change it (1). A student who adds that the Hydra's ROMs are flash, which a programmer can rewrite (section 1.2), is right too. |
| 5 | How many tasks can the Hydra run at once, and how much memory of its own does each have? | 2 | Sixteen (1). 32K each, plus RAM banks from the memory cards (1). 32K alone gets the mark. |
| 6 | What is the bus? | 2 | The paths that join the processor to memory and to the other chips (1). They carry addresses, data and control signals: any two of the three for the second mark (1). |
| 7 | The 65C02 can address 64K. How does the Hydra give it megabytes? | 3 | On the scale. Parts of the 64K are windows onto bigger memories, and a register chooses which piece, or bank, shows through each. "It uses banks", with no register, is a 2. "It switches memory somehow" is a 1. |
| 8 | What is the kernel, and where is it kept? | 2 | The heart of HydraOS, which runs the other programs and shares the machine between them (1). In the kernel ROM, U6 (1). "In ROM" gets the mark. |
| 9 | What does the first program, `init`, do? | 2 | It sets the system up: the console, the RAM disks or the namespace, any one of them (1). Then it becomes the shell (1). The kernel starts `init` again if that shell ends, and for each new window, but that isn't needed for the marks. |
| 10 | What stops one task from spoiling another's memory? | 3 | On the scale. The T register chooses which 32K of the task RAM the processor sees, so no ordinary address in one task reaches another task's RAM. The kernel changes T at each switch, and HydraOS's own programs never write it. "Each task has its own memory" is a 2. A student who adds that nothing in the hardware stops a program writing T at $FFF0 on purpose has gone beyond the course: that's a 3, and Topic 17 says more. |

The set has 21 marks.

## Set 2. Using HydraOS (Chapters 6 and 8 to 11; Labs 3 and 5 to 9)

| | Question | Marks | Answer, and how to mark it |
|---|---|---|---|
| 1 | What does the prompt `/>` tell you? | 2 | HyForth, the shell, is ready for a line (1). The current directory is `/` (1). |
| 2 | Which key stops a running program? Which says "my typing has ended"? | 2 | <kbd>CTRL</kbd>-<kbd>C</kbd> (1). <kbd>CTRL</kbd>-<kbd>D</kbd> (1). |
| 3 | Why is `/ram` a poor place to keep work? Where is a good one? | 2 | It's memory, emptied at every reset and power-off (1). The SD card, `/sd/0` (1). On a Hydra with no card, `/pc` gets the mark. |
| 4 | What's the difference between `>` and `>>`? | 2 | `>` sends output to a file, replacing what was there (1). `>>` adds it to the file's end (1). |
| 5 | What does `ls /rom/bin \| wc -l` do? | 2 | It counts the names in `/rom/bin` (1). `ls`'s output goes through the pipe into `wc -l`, which counts lines (1). |
| 6 | In rc, `x=(a b c)`. What are `$#x` and `$x(2)`? | 2 | 3 (1). `b` (1). |
| 7 | How does the shell decide whether a line is HyForth's or rc's? | 2 | By the line's first word (1). A Forth word or a number makes it Forth, and anything else goes to rc (1). |
| 8 | What's a path? Give a full one and a relative one. | 3 | The directories that lead to a file (1). A full one starts from the root, like `/sd/0/work/a.txt` (1). A relative one starts from the current directory, like `work/a.txt` (1). |
| 9 | What does `sleep 60 &` do, and how would you stop it? | 2 | It starts `sleep` in the background, so the prompt comes straight back (1). Find its task with `ps`, and `kill` that number (1). |
| 10 | What's a script, and how do you make one into a command? | 3 | A file of commands (1). Start it with `#!/bin/rc` (1). Put it in a directory that's part of `/bin`, and in `/sd/0/bin` to keep it (1). `/bin` alone gets the third mark. |

The set has 22 marks.

## Set 3. Devices (Chapters 12 to 17; Labs 10 to 14)

| | Question | Marks | Answer, and how to mark it |
|---|---|---|---|
| 1 | What is a driver? | 2 | A program that looks after a device (1), and offers it to other programs as files (1). |
| 2 | What are the two things you can do with a control file? | 2 | Read it, to see the device's settings (1). Write a line to it, to give the device a command (1). |
| 3 | What does `invalid argument` mean, from a device? | 1 | The driver didn't understand the command, or a number was out of range. Either half gets the mark. |
| 4 | Name the Hydra's three kinds of disk. Which keeps its files when the power is off? | 3 | SD cards, RAM disks and the ROM disk: 2 for all three, or 1 for two. The SD cards (1). A student who adds the ROM disk, which keeps its files and can't be changed, is right too. |
| 5 | What's a block? What's HydraFS? | 2 | 512 bytes, the unit a disk is read and written in (1). The Hydra's file system, its way of arranging files on a disk (1). |
| 6 | What note is number 60? How much higher is note 72? | 2 | Middle C (1). An octave, or twelve semitones (1). |
| 7 | In MML, what do `o4`, `l8` and `r` mean? | 3 | Octave 4 (1). Notes are eighth notes unless they say otherwise (1). A rest (1). |
| 8 | On the Vera X's bitmap, where is the dot (0, 0)? Which way does *y* go? | 2 | The top left (1). Down (1). |
| 9 | Why does an LED on a pin need a resistor, and why is it wired from +5 V to the pin? | 3 | To limit the current (1). A pin can take in more current than it can give out (1), so the LED is wired to light when the pin is 0 (1). |
| 10 | "On the Hydra, everything is a file." What does that buy? | 3 | On the scale. One set of commands, and every language's file words, reach everything: disks, devices, even the tasks. There's nothing new to learn for each device. "You can use `cat` on devices" is a 2. |

The set has 23 marks.

## Set 4. Numbers and programming (Chapters 18 to 25; Labs 15 to 23)

Questions 3 to 8 come in pairs, one pair for each language. A student who learned two languages answers their two
pairs, and each pair has 4 marks.

| | Question | Marks | Answer, and how to mark it |
|---|---|---|---|
| 1 | What does `calc '10 / 4'` print, and why isn't it 2.5? | 2 | `5/2` (1). The Hydra keeps fractions exactly, as fractions (1). |
| 2 | Write 10 in binary and in hex. | 2 | 1010 (1). A, or $A (1). |
| 3 | In HyForth, what does `2 3 + 4 * .` print? | 1 | 20. |
| 4 | What do `dup`, `swap` and `drop` do? | 3 | Copy the top of the stack (1). Exchange the top two (1). Throw the top away (1). |
| 5 | In hylang, what's the value of `(* 2 (+ 3 4))`? | 1 | 14. |
| 6 | In hylang, what's the difference between `{+ 1 2}` and `(+ 1 2)`? | 3 | The first is a list, left as it is (1). The second is a call, which is worked out (1), to 3 (1). |
| 7 | In HyBASIC, what does `A = A + 1` mean? | 2 | Work out `A + 1` (1), and put the answer back in `A` (1). "Add one to `A`" gets both. "A equals A plus one", read as algebra, gets nothing: that's the point of the question. |
| 8 | What's the difference between a `FOR` loop and a `DO` loop? | 2 | `FOR` counts a known number of times (1). `DO` goes on while, or until, a test is true (1). |
| 9 | A variable, a loop and a decision: write one line of each, in any one of the three languages. | 3 | One mark for each line that would really run. For example, in HyBASIC: `N = 5`; `FOR I = 1 TO 10 : PRINT I : NEXT`; `IF N > 3 THEN PRINT "big"`. |
| 10 | HyForth counts to ten thousand more than ten times faster than HyBASIC. Why, and what does it cost? | 3 | On the scale. HyForth's numbers are 16-bit cells, which the 65C02 adds in a few instructions. HyBASIC's numbers can be any size, or fractions, so every sum has to check what it has (section 25.6). The cost: no big numbers or fractions without extra work. A 3 needs both the reason and the cost. |

The set has 22 marks.

## Set 5. Machine language (Chapters 26 to 29; Labs 24 to 26)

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

## Set 6. Building (Chapters 3 to 5; the build log)

| | Question | Marks | Answer, and how to mark it |
|---|---|---|---|
| 1 | Name three safety rules for soldering. | 3 | Any three, one mark each: glasses on; the iron in its stand; don't breathe the fumes; no food or drink; wash your hands; the power unplugged before touching the board. |
| 2 | What do you do for a burn? | 2 | Cool running water, at once, for at least ten minutes (1). Tell an adult (1). |
| 3 | A resistor's bands are brown, black, orange. What's its value? | 1 | 10 kΩ: 1, 0, and three zeros. 10,000 ohms gets the mark. |
| 4 | A capacitor is marked 104. What's its value? | 1 | 100 nF: 10, and four zeros, in picofarads. 0.1 µF or 100,000 pF gets the mark. |
| 5 | Which parts must go in the right way round? | 3 | Electrolytic capacitors (1). Chips and their sockets (1). One more of resistor networks, the reset chip and LEDs (1). |
| 6 | What does a good solder joint look like? | 2 | A small, shiny cone (1) that has flowed onto both the pad and the lead (1). |
| 7 | Why is the power tested before any chip goes in? | 2 | A power fault found then harms nothing (1). With the chips in, it could destroy them (1). |
| 8 | What are the terminal's settings for a Hydra? | 3 | 9600 baud (1). 8 data bits, no parity, 1 stop bit (1). Flow control XON/XOFF (1). |
| 9 | The power light is on, and nothing appears on the terminal. Name the first three things to check. | 3 | One mark each: the port and the speed; the cable, which must be RS-232, not TTL, and not null-modem; press reset. The jumpers and the chips come next, and earn a mark only in place of one of these. |
| 10 | Why change only one thing at a time when finding a fault? | 3 | On the scale. So that you know which change made the difference. Change two things, and whatever happens, you've learned nothing. "Because the manual says so" is a 0. |

The set has 23 marks.

## The questions by tag

**Needs** is the lab, unit or chapter section a student must have done. **Kind** is recall, reading a transcript
(saying what something the Hydra shows means), predicting (saying what a line will do), explaining, or writing.
**Taught in** is the shapes whose plans teach what the question needs. "By language" means only for students who
learned that language. Shape E isn't in that column, because its routes between them reach every lab. **Papers** is
the shapes whose papers in Topic 2 use the question: "C0" is Shape C's start-of-course check, "C1" its first paper,
and "D2" Shape D's second.

| Q | Needs | Passport | Kind | Marks | Taught in | Papers |
|---|---|---|---|---|---|---|
| 1.1 | Lab 1 | Understanding 1 | Recall | 1 | A B C D F | A B C0 C1 D1 E |
| 1.2 | Lab 1 | Programming 1 | Recall | 2 | A B C D F | B C0 C1 D1 |
| 1.3 | Labs 1, 15 | Programming 1 | Recall | 2 | A B C D F | A B C1 D1 E |
| 1.4 | Lab 1 | Understanding 1 | Recall | 2 | A B C D F | A B C0 C1 D1 |
| 1.5 | Labs 1, 4 | Understanding 2 | Recall | 2 | A B C D F | B C1 D1 F |
| 1.6 | Lab 1 | Understanding 1 | Recall | 2 | A B C D F | C1 D1 |
| 1.7 | Lab 4; 7.2 | Understanding 1 | Explaining | 3 | B C D F | C1 D1 F |
| 1.8 | Labs 1, 4 | Understanding 3 | Recall | 2 | A B C D F | C1 D1 |
| 1.9 | Lab 4; 7.5 | Understanding 6 | Recall | 2 | B C D F | C1 D1 |
| 1.10 | Lab 4; 7.3 | Understanding 2 | Explaining | 3 | B C D F | C1 D1 |
| 2.1 | Lab 3 | Using 3 | Reading a transcript | 2 | A B C D | A B C0 C1 D1 |
| 2.2 | Lab 3 | Using 3 | Recall | 2 | A B C D | A B C1 D1 E |
| 2.3 | Labs 2, 3 | Using 6 | Explaining | 2 | A B C D | A B C1 D1 E |
| 2.4 | Labs 3, 5 | Using 9 | Recall | 2 | A B C D | A B C1 D1 |
| 2.5 | Lab 5 | Using 9 | Predicting | 2 | A B C D | A B C1 D1 |
| 2.6 | Lab 5 | | Predicting | 2 | A B C D | C1 D1 |
| 2.7 | Lab 5 | | Recall | 2 | A B C D | C1 D1 |
| 2.8 | Lab 7 | Using 4 | Recall | 3 | A B C D F | A B C1 D1 |
| 2.9 | Lab 4 | Using 11 | Recall | 2 | A B C D F | B C1 D1 |
| 2.10 | Lab 6's extras, or Project 4 | Using 10 | Recall | 3 | B C D, and A with Project 4 | A B C1 D1 |
| 3.1 | Lab 10 | Devices 1 | Recall | 2 | B C D F | B C1 D2 |
| 3.2 | Lab 10 | Devices 1 | Recall | 2 | B C D F | B C1 D2 |
| 3.3 | Lab 10 | Devices 1 | Reading a transcript | 1 | B C D F | B C1 D2 |
| 3.4 | Lab 11 | Devices 2 | Recall | 3 | C D | C1 D2 |
| 3.5 | Lab 11 | Devices 2 | Recall | 2 | C D | C1 D2 |
| 3.6 | Lab 12 | Devices 3 | Recall | 2 | A C D | A C1 D2 E |
| 3.7 | Lab 12 | Devices 3 | Recall | 3 | A C D | A C1 D2 |
| 3.8 | Lab 13 | Devices 4 | Recall | 2 | A C D | A C1 D2 E |
| 3.9 | Lab 14 | Devices 5 | Explaining | 3 | C D F | C1 D2 |
| 3.10 | Labs 10, 14 | Understanding 4 | Explaining | 3 | B C D F | C1 D2 |
| 4.1 | Lab 15 | | Predicting | 2 | B C D | B C2 D2 |
| 4.2 | Labs 1, 15 | Programming 1 | Recall | 2 | A B C D F | B C0 C2 D2 |
| 4.3 | Lab 16 | Programming 3 | Predicting | 1 | C D, by language | C2 D2 E |
| 4.4 | Lab 16 | Programming 3 | Recall | 3 | C D, by language | C2 D2 |
| 4.5 | Lab 18 | Programming 4 | Predicting | 1 | C D, by language | C2 D2 E |
| 4.6 | Lab 19 | Programming 4 | Explaining | 3 | C D, by language | C2 D2 |
| 4.7 | Lab 20 | Programming 2 | Explaining | 2 | A B, and C D by language | A B C2 D2 E |
| 4.8 | Lab 21 | Programming 2 | Recall | 2 | A B, and C D by language | A B C2 D2 |
| 4.9 | Lab 17, 19 or 21 | Programming 5 | Writing | 3 | A B C D | C2 D2 |
| 4.10 | Lab 23's extras; 25.6 | Understanding 5 | Explaining | 3 | C D | C2 D2 |
| 5.1 | Lab 24 | Machine language 1 | Recall | 1 | C D F | C2 D3 F |
| 5.2 | Lab 24 | Machine language 1 | Recall | 1 | C D F | C2 D3 F |
| 5.3 | Lab 24 | Machine language 2 | Recall | 2 | C D F | C2 D3 F |
| 5.4 | Lab 24 | Machine language 1 | Predicting | 2 | C D F | C2 D3 |
| 5.5 | Lab 24 | Machine language 2 | Recall | 2 | C D F | C2 D3 |
| 5.6 | Lab 25 | Machine language 2 | Recall | 2 | C D F | C2 D3 |
| 5.7 | Labs 24, 25 | Machine language 3 | Explaining | 3 | C D F | C2 D3 F |
| 5.8 | Labs 25, 26 | Machine language 3 and 4 | Recall | 2 | C D F | C2 D3 |
| 5.9 | Lab 26, with its extras | Machine language 5 | Recall | 3 | C D F | C2 D3 |
| 5.10 | Lab 26 | Machine language 5 | Explaining | 3 | C D F | C2 D3 |
| 6.1 | Unit 1 | Building 1 | Recall | 3 | D | D1 E |
| 6.2 | Unit 1 | Building 1 | Recall | 2 | D | D1 E |
| 6.3 | Unit 1 | Building 2 | Recall | 1 | D | D1 E |
| 6.4 | Unit 1 | Building 2 | Recall | 1 | D | D1 |
| 6.5 | Unit 1 | Building 5 | Recall | 3 | D | D1 |
| 6.6 | Unit 1 | Building 3 | Recall | 2 | D | D1 |
| 6.7 | Unit 3 | Building 6 | Explaining | 2 | D | D2 |
| 6.8 | Unit 5 | | Recall | 3 | D | D2 |
| 6.9 | Unit 5 | Building 7 | Recall | 3 | D | D2 |
| 6.10 | Unit 5 | Building 7 | Explaining | 3 | D | D2 |

The bank leans on recall. Of its 60 questions, 39 are recall, 12 ask for an explanation, 6 for a prediction and 1 for
code, and only 2 ask what something the Hydra shows means. The lab questions that Topic 7 samples, and the exit
tickets, ask for more explaining.
