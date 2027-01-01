# Chapter 9. How the Hydra Starts

Every time it's switched on, the Hydra takes about a second to start. Section 6.3 shows what it prints as it does.
In that second, a lot happens. This chapter follows it step by step, from the moment the power comes on to the
prompt. On the way, you'll meet the most important ideas in HydraOS: memory and its banks, tasks, the kernel,
drivers and the shell.

> **IN THIS CHAPTER:** You'll learn how the 65C02 reaches megabytes of memory through "windows", what tasks, the
> kernel, drivers and init are, and what every line of the start-up messages means. **You need:** Chapter 8, and
> hexadecimal (section 1.6). This is the deepest chapter in Part Two. On a first reading, sections 9.1 to 9.3 and 9.5
> are enough. Come back to section 9.4 when you want to know what a start-up message means, or when you reach Part
> Five.

## 9.1 Waking up

When the power comes on, the Hydra's memory chips are full of random numbers. The processor knows nothing at all,
except one thing: where to find its first instruction.

Every 65C02 processor does the same thing when it starts. It reads two bytes from the very top of its memory, at
addresses $FFFC and $FFFD. Together they make the **address** of the first instruction, called the **reset
vector**. The processor jumps there and starts work.

But the processor doesn't start straight away. The little three-legged **reset chip**, U43, watches the +5 V supply.
It holds the processor's *reset* pin down until the power is steady, and then for 150 milliseconds (thousandths of a
second) more. The reset button works through it too. While the button is pressed, the processor waits. 150
milliseconds after you let it go, the processor starts again from the reset vector.

## 9.2 The memory map

The 65C02 can only see 65,536 bytes of memory at once. That's 64K, or $10000 in hex. Each byte has an **address**,
from $0000 to $FFFF. But the Hydra has far more memory than that: 512K of task RAM, 2 MB of shared RAM, 2 MB more
on each RAM module, and up to 4 MB of ROM. How does the 65C02 reach it all?

The answer is **windows**. Parts of the 64K are windows onto bigger memories behind them. A **register** chooses
which part of the bigger memory shows through the window. A register is a small memory of a few bits, which the
processor writes like any other address. It's like reading a long scroll through a hole in a card. You can only see
a little of it at once, but you can slide the scroll to see any part.

<figure>
<img src="figures/memmap.svg" alt="The 65C02's 64K: zero page, stack, OS area, program, RAM bank, paged ROM bank, kernel ROM page, I/O, registers; and the bigger memories behind the windows">
<figcaption>Figure 9-1. The Hydra's memory map: what the 65C02 sees, and the bigger memories behind its windows.</figcaption>
</figure>

| Addresses | What's there | Chosen by |
|---|---|---|
| $0000-$7FFF | **Task RAM**: 32K of U7, the running task's own | T |
| $8000-$9FFF | A **RAM bank**: 8K of the memory cards or the shared RAM | The RAM bank register ($00), and U |
| $A000-$DFFF | A **paged ROM bank**: 16K of the paged ROM chips | The ROM bank register ($01) |
| $E000-$EFFF | A **kernel ROM page**: 4K of U6 | W |
| $F000-$FEFF | The kernel ROM's **page 0**: the first 4K of U6, always there | (fixed) |
| $FF00-$FFEF | The **I/O ports**: the chips that talk to the world | (fixed) |
| $FFF0-$FFF3 | The registers **T, U, V, W** | (fixed) |
| $FFF4 | The **switch register**: the switches on J8 (section 5.6) | (fixed) |
| $FFFE-$FFFF | The **vector RAM**: where interrupts go | V, or the interrupt |

The four registers at $FFF0 to $FFF3 are the Hydra's own:

| Register | Address | What it chooses |
|---|---|---|
| T | $FFF0 | The **task**: which 32K of U7 is at $0000-$7FFF |
| U | $FFF1 | Which 16 of the shared RAM's 256 banks are banks $F0-$FF |
| V | $FFF2 | Which interrupt address the 65C02 reads when no interrupt is waiting |
| W | $FFF3 | The **kernel ROM page** at $E000-$EFFF, and the processor's speed |

W's lower seven bits, W0 to W6, choose one of the kernel ROM's 127 other pages, 1 to 127, for $E000-$EFFF. Its top
bit, **W7**, chooses the processor's speed: 0 for 7.16 MHz, and 1 for 3.58 MHz, called **slow mode**.

Each task has a speed of its own, so one program can run in slow mode while the others run at full speed. In rc,
`speed slow` and a command run that command in slow mode (Chapter 13).

Two more registers belong to each task. They are the **RAM bank register**, written at address $00, and the **ROM bank
register**, written at $01. Each task has its own pair, so each task can look at a different bank. On the board, two
memory chips keep every task's bank registers. U16 has the RAM bank registers, and U39 the ROM bank registers. A third
chip, U46, is the vector RAM.

> **HOW IT WORKS:** Addresses $00 and $01 are also the first two bytes of each task's zero page. Writing them sets
> both the bank register and the RAM behind it. So a program can read back the bank it chose from the same address.

The I/O ports are the chips that do the Hydra's input and output:

| Port | Addresses | Chip | What it does |
|---|---|---|---|
| 0 | $FF00-$FF0F | 65C22 VIA (U2) | The tick (a timer), the SPI devices, the I/O header J27 |
| 1 | $FF10-$FF1F | 65C51 ACIA (U3) | The serial port |
| 2, 3 | $FF20-$FF3F | The card in slot 0 | The Vera X: screen, sound, SD card, keyboard |
| 4 | $FF40-$FF4F | YM2151 (U38) | Sound |
| 5-9 | $FF50-$FF9F | Slots 1 to 5 | Expansion cards (select A) |
| 10-14 | $FFA0-$FFEF | Slots 1 to 5 | Expansion cards (select B) |

## 9.3 Tasks: sixteen computers in one

The Hydra can run sixteen programs at once. Each program runs in a **task**, and each task has its own 32K of
memory at $0000-$7FFF, chosen by the T register. Each task has its own zero page, its own stack, its own bank
registers and its own program. No ordinary address in one task reaches another task's memory, so a program can't
spoil another's by accident. It's almost like
having sixteen small computers, sharing one processor.

But the processor can only do one thing at a time, so the tasks take turns. Two hundred times a second, a timer
in the VIA gives the processor a nudge, called an **interrupt**. Then the **scheduler** in the kernel decides whose
turn it is next. It saves where the running task was, writes the next task's number into T, and carries on with
that task where it left off. The turns are so short and so quick that the tasks seem to run all at once.

The tasks are numbered from 0 to 15, or in hex, 0 to F:

* **Task 0** is the **kernel's**. The kernel is the heart of HydraOS, and looks after all the others. When nothing
  else needs to run, it puts the processor to sleep until the next interrupt.
* **Task 1** is **init**, the first program.
* **Programs** take the lowest free task: 2, 3, 4, and so on.
* **Drivers** take the highest: F, E, D, and so on down.

A task's 32K is laid out like this:

| Addresses | What's there |
|---|---|
| $00-$01 | The bank registers |
| $02-$21 | r0 to r15, sixteen 2-byte **call registers**. A program uses them to pass values to HydraOS and get answers back. |
| $22-$7F | The program's own zero page |
| $80-$FF | HydraOS's zero page for this task |
| $0100-$01FF | The stack |
| $0200-$03FF | HydraOS's area for this task: its open files, its name, and more |
| $0400-$7FFF | The program's memory: its code (unless it runs from ROM) and its data |

## 9.4 Step by step

Here is everything the Hydra does, from the reset to the prompt.

### Step 1: The reset

The reset vector points into page 0 of the kernel ROM, at $F000-$FFFF, which is always there, whatever W holds. But
a reset doesn't clear the W register, so it could hold anything. Any page could be at $E000, and the processor could
be at either speed. So the kernel sets W first, to choose its speed and its page.

The kernel turns off interrupts, chooses task 0 by storing 0 in T, and sets up its stack.

### Step 2: Every task made ready

T, U, V, the bank registers and all the RAM start with random values, so the kernel sets every one before it's used.
It visits each of the sixteen tasks in turn, by writing T, and clears the task's bank registers and HydraOS's part
of its zero page. Then it marks each task "free", and clears its own tables.

### Step 3: The self test

Next the kernel starts a simple way of printing on the serial port, called the **bring-up console**, and prints its
greeting:

```text
Hydra-16: kernel ABI 2
```

*ABI 2* is the version of the way programs call HydraOS. The kernel runs only the programs built for its own version.

Then it runs the **power-on self test**, or **POST**. POST checks the memory and the registers that everything else
depends on, and prints what it found:

```text
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000 20:0/00/0000
POST ok
```

The first line tests the task registers and the kernel ROM pages:

| Item | What POST did | What's printed |
|---|---|---|
| `ZP` | Tasks 8, 4, 2, 1 and 0 each wrote their own number into address $00FF, in their zero page, then read it back | The T lines that didn't keep the tasks apart, in hex, with bit 0 for T0. 0 is good. |
| `ST` | The same, at $0100, in the stack | The same |
| `OS` | The same, at $03FF, in HydraOS's area | The same |
| `HI` | The same, at $7FF0, near the top of the task's 32K | The same |
| `SH` | Task 0 wrote shared bank $F0, and task 1 read it | `S` if it's shared, as it should be, or `X` if not |
| `W` | Each kernel ROM page has its own number in it. POST chose each page with W and read it. | The W lines that didn't choose their page. 0 is good. |

The second line tests the RAM banks. `U:` is the U register's lines. Then comes one item for each RAM chip and
module that POST tested. It tests the first bank of each quarter of the shared RAM (banks $F0, $F4, $F8 and $FC) and
the first bank of each RAM module it found ($00 for module 0, $10 for module 1, and so on). Each item looks like
`bb:x/dd/aaaa`:

| Part | What it shows |
|---|---|
| `bb` | The bank tested |
| `x` | The bank register's lines that don't work |
| `dd` | The **data lines** (D0 to D7, one bit each) that don't work |
| `aaaa` | The **address lines** (A0 to A12, one bit each) that don't work |

So `F4:0/00/0000` means "bank $F4: all good." If POST finds a fault, it prints `POST found faults:` and names them,
and it leaves any bad memory unused. It tests each bank 64 times, because a poor joint may work one moment and not the
next. Chapter 6 has a table of where to look.

> **HOW IT WORKS:** Testing the lines one at a time finds the faults a builder is most likely to make, such as a
> missing joint or a bridge between two pins. A data line that doesn't work changes the same bit of every byte. So
> writing $01, $02, $04 ... and reading them back finds it. An address line that doesn't work makes two addresses
> into one. So writing different values to address $0000 and address $0001, $0002, $0004 ... and reading them back
> finds it.

POST also counts the RAM modules on the memory cards, by trying each of the 15 possible module numbers. It prints
how many it found, in hex:

```text
RAM modules: 03
```

If you typed a <kbd>T</kbd> while POST ran, the Hydra now starts the **hardware test** instead of HydraOS (section
6.7).

From here on, the kernel keeps a copy of everything it prints. You can read it again at any time:

<!-- session --modules 3
-->

```session
0:/> cat /dev/kmesg

Hydra-16: kernel ABI 2
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000 20:0/00/0000
POST ok
RAM modules: 03
task F: storage
task E: kdev
task 1: init
```

### Step 4: Interrupts

An **interrupt** is a signal from a chip that says "I need attention now". A key has arrived at the serial port,
say, or a timer has run out, or the sound chip has finished a note. The Hydra has sixteen interrupt lines, numbered
0 to 15. Nothing is wired to line 15, so the kernel uses its entry for `BRK`.

When a line is active, a chip on the board, the GAL U10, finds the most urgent one. Then the 65C02 reads that line's
own address from the vector RAM, so each line goes straight to its own code. The lower the number, the more
urgent the line:

| Line | Comes from |
|---|---|
| 0 | The VIA: its timers (the tick) and CA1 |
| 1 | The ACIA: the serial port |
| 2, 3 | Slot 0: the Vera X |
| 4 | The YM2151: its timers |
| 5-9 | Slots 1 to 5 (select A) |
| 10-14 | Slots 1 to 5 (select B) |
| 15 | Nothing: used for `BRK` |

The kernel sets up the vector RAM, and gives itself line 0, for the tick.

### Step 5: The drivers

A **driver** is a program that looks after a device, such as the serial port, the SD cards or the sound chip.
Programs don't touch the devices themselves. They ask the drivers. The kernel starts the two **boot drivers** that
everything else needs, each in its own task, from the highest task down, and prints the name of each one:

| Task | Driver | What it looks after |
|---|---|---|
| F | `storage` | The SPI bus, the SD cards, the RAM disks and the ROM disk, and their files |
| E | `kdev` | The kernel's own devices, such as the top of the file tree, the tasks (`/proc`) and pipes. Also the I/O header J27, the I²C bus on it, and a Vera X's keyboard and mouse. |

The other drivers are started in step 7, by a list that you can change.

There are only sixteen tasks, so HydraOS uses as few of them as it can. Small jobs share a driver's task. For
example, the I/O header's pins belong to `kdev`. And a program that would only wait gets out of the way, as init
does (below).

Like most of HydraOS, the drivers live in the paged ROM, in **modules**. A module runs *in place*. Its task's ROM
bank register shows the module's bank at $A000-$DFFF, so its code never needs copying into RAM. A big module has a
bank, or several, of its own. Small ones share a bank, each in its own part of it.

Chapter 14 explains how drivers work, and Part Three describes each one.

### Step 6: The tick, and init

The kernel starts timer 1 in the VIA, set to interrupt **200 times a second**. This is the **tick**, which drives
the scheduler and the clock. The kernel turns interrupts on, and the drivers run their start-up code. When they're
ready, the kernel starts the first program, **init**, in task 1. Then the kernel becomes the **idle task**. Whenever
no other task needs the processor, it lets the processor sleep until the next interrupt, with the 65C02's `WAI`
instruction.

### Step 7: init sets up the system

init does everything needed to make the Hydra ready for you:

1. It starts the two **RAM disks**: `r`, 256K of RAM banks on the memory cards, and `s`, 512K of the shared RAM.
   With less memory, it makes them smaller.
2. It builds its **namespace**, its tree of files, from the file `/rom/lib/namespace`. If there's an SD card, it
   reads `/lib/namespace` on the card too. Chapter 11 explains namespaces.
3. It runs the **boot script**, `/lib/boot`. This is a file of commands, which starts the rest of the drivers:

| Task | Driver | What it looks after |
|---|---|---|
| D | `snd` | The sound chips: the YM2151, and the Vera X's |
| C | `vid` | The Vera X's screen: its text and pictures |
| B | `cons` | The serial port's **console**: the serial port, its windows, and `/pc` |
| A | `cons` | The Vera X's console: its windows, and what's typed on its keyboard |

   With no Vera X, `vid` and the second `cons` find nothing to look after, and end. The serial port's `cons` is then in
   task C.

4. It opens window 0 of the console. Its output now goes there.
5. It sets up the console's **windows** from `/lib/windows` (Chapter 12). Then it runs `/sd/0/lib/settings`, if
   there is one: the settings you've kept with `setup` (Chapter 13).
6. It prints `HydraOS 2.0 for the Hydra-16`, and which task it's in, and lists the tasks:

```text
init: up in task 01
T ST FL PA CPU    NAME
0 01 00 FF 000050 kernel
1 01 00 FF 000015 init
A 06 01 FF 00002E cons
B 08 01 FF 00000E cons
C 04 01 FF 000014 vid
D 04 01 FF 000002 snd
E 06 03 FF 00000E kdev
F 04 01 FF 00006F storage
```

The columns are all in hex:

| Column | What it shows |
|---|---|
| `T` | The task's number |
| `ST` | Its **state**: 01 ready to run, 02 waiting, 03 calling a driver, 04 a driver waiting for work, 06 asleep, 07 waiting for a busy driver, 08 waiting for a driver to have news |
| `FL` | Its **flags**, added together. 01 means it's a driver. 02 means it's in the **foreground**, so the scheduler picks it first whenever it can run. A program puts itself, or a task it started, in the foreground with `TASKFORE` (Appendix K). 80 means the debugger has stopped it. |
| `PA` | Its **parent**, the task that started it. FF means none. |
| `CPU` | How much of the processor's time it has had, in ticks (200 a second) |
| `NAME` | The program running in it |

The serial port's `cons`, in task B, is waiting for news of its own, which is a key from you. The screen's `cons` and
`kdev` are asleep, but only for a moment. They wake many times a second. One looks at the time, for the clock at the
top of the screen, and the other looks at the Vera X's keyboard and mouse. The other drivers are waiting for work.

7. It runs a small program, **hello**, and waits for it to end. hello greets its arguments, `from init`, and ends
   with the code 7 and the message `bye`. It's a quick check that programs can start, run and end:

```text
hello, from init
init: hello ended: code $07 (bye)
```

8. It **becomes the shell** in window 0. Which shell? The one named in `/lib/shell`. On the ROM disk, that file
   says `/bin/forth -l`, which is HyForth, as a login shell. init doesn't start the shell in another task and wait
   for it. Instead it asks the kernel to put the shell *in its own place*, with the `EXEC` call. From then on, task
   1, with its console and its files, belongs to the shell, and init is gone. Just before that, init sets `$home` to
   `/sd/0`, or to `/ram` if there's no SD card, and goes there. So that's where the shell starts, and where `cd` on its own
   goes back to (section 10.4).

So no task is used up just waiting. The kernel does the two jobs that a waiting init would do:

* **If the shell in window 0 ends**, the kernel starts init again in a free task, and init becomes a new shell
  there. This time it skips steps 1, 3, 5, 6 and 7. There's always a shell to type at.
* **When you ask for a new window** (Chapter 12), the console's driver makes the window and asks the kernel to start
  init for it. init opens that window's console, and becomes its shell.

> **HOW IT WORKS:** With a Vera X, the Hydra has two consoles, the screen and the serial port, and each has a window
> 0 and a shell of its own. The screen's shell starts first. If the Vera X has a keyboard, the serial port's waits
> for you to press <kbd>RETURN</kbd> at the terminal; if it hasn't, both start (section 18.2).

> **CHANGING WHAT STARTS:** To change what the Hydra starts, put a `boot` file of your own in your SD card's `lib`
> directory: init runs it *in place of* the ROM disk's. If the card has no `lib` directory yet, make it, with
> `mkdir -p /sd/0/lib`. Begin with a copy: `cp /rom/lib/boot /sd/0/lib/boot`, and change that. `start` (Chapter 13)
> starts a driver. If your script goes wrong, take the card out, or hold <kbd>S</kbd> down on the terminal's keyboard
> while the Hydra starts, and the ROM disk's is used. The settings kept by `setup` are left out then too.

### Step 8: The shell starts

HyForth starts, and loads its start-up file, `/lib/forth/startup.fs`. A Forth language knows a list of commands
called **words**. The list is called its **dictionary**. The start-up file adds four sets of words to it: the Core
Extension, Exception, File Access and Programming-Tools word sets. Chapter 21 begins Forth.

HyForth was started with `-l`, as a **login shell**, so it then reads `/lib/forth/profile.fs`. This file turns
HyForth into a shell. It loads `shell.fl`, the words that let HyForth run commands, and sets up the window. Then
HyForth says hello, and prints its prompt:

```text
HyForth (Forth 2012), bye to end
0:/>
```

The prompt shows where you are in the file tree, and `/` is the top. The Hydra is ready.

## 9.5 What's running now

The `ps` command lists the tasks. It's friendlier than init's table, and shows the task numbers in decimal:

```session
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         17.9     0  kernel
   1  ready   -          0.2     1  forth
   2  event   -          0.2     2  forth
  10  sleep   -          0.3    10  cons
  11  event   -          0.1    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.6    15  storage
```

You can see the kernel (task 0), two shells, and the six drivers in tasks 10 to 15 (A to F). Each shell is a `forth`.
Task 1, where init was, is the terminal's. Task 2 is the shell on the Vera X's screen, which is waiting for somebody
to type there. `ps` itself isn't there, because it didn't need a task of its own. A command like this one runs inside
the shell's own task. That's why task 1's `forth` is `ready`: it was running `ps`. Type `ps` on the Vera X's screen,
and it's task 2 that's `ready`.

> **NOTE:** On a Hydra whose shell is HyBASIC or hylang (section 10.16), the two shells are called `basic` or `hylang`. Each of
> those gives every command a task of its own. So `ps` is in its own list, usually as task 3, and the shell that's waiting for it is in
> the state `wait`.

Most of the commands work that way. Each one stays loaded in the shell's memory, so it starts at once the next time
you type it. That leaves seven tasks free for your programs and for more windows. The `cpu` column is in seconds.

The `group` column is each task's **note group**. A **note** is a short message that HydraOS, or another task,
sends to a task. <kbd>CTRL</kbd>-<kbd>C</kbd> is one. It sends the note `interrupt` to every task in the group of
the window you're typing in, and that's how it stops the program you're running. A program starts in the group of
the shell that started it. But a program started in the background, with `&` (Chapter 10), has a group of its own,
and <kbd>CTRL</kbd>-<kbd>C</kbd> leaves it alone. Most notes end the program they're sent to, but a program can
catch them and carry on. Sections 22.10, 24.9, 26.9 and 31.16 show how, each in its own language.

> **TRY THIS:** Run `ps` again. Has anything changed? Which task do you think did most of the work while the Hydra
> started?
