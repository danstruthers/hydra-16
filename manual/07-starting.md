# Chapter 7. How the Hydra Starts

Every time it's switched on, the Hydra takes about a second to start (section 5.3 shows what it prints as it does).
In that second, a lot happens. This chapter follows it
step by step, from the moment the power comes on to the prompt. On the way, you'll meet the most important ideas in
HydraOS: memory and its banks, tasks, the kernel, drivers and the shell.

> **IN THIS CHAPTER:** You'll learn how the 65C02 reaches megabytes of memory through "windows", what tasks, the
> kernel, drivers and init are, and what every line of the start-up messages means. **You need:** Chapter 6, and
> hexadecimal (section 1.6). This is the deepest chapter in Part Two. On a first reading, sections 7.1 to 7.3 and 7.5
> are enough: come back to section 7.4 when you want to know what a start-up message means, or when you reach Part
> Five.

## 7.1 Waking up

When the power comes on, the Hydra's memory chips are full of random numbers, and the processor knows nothing at
all, except one thing: where to find its first instruction.

Every 65C02 processor does the same thing when it starts. It reads two bytes from the very top of its memory, at
addresses $FFFC and $FFFD. Together they make the **address** of the first instruction: the **reset vector**. The
processor jumps there and starts work.

But the processor doesn't start straight away. The little three-legged **reset chip**, U43, watches the +5 V supply.
It holds the processor's *reset* pin down until the power is steady, and then for 150 milliseconds (thousandths of a
second) more. The reset button works through it too: while the button is pressed, the processor waits, and 150
milliseconds after it's let go, the processor starts again from the reset vector.

## 7.2 The memory map

The 65C02 can only see 65,536 bytes of memory at once (that's 64K, or $10000 in hex). Each byte has an **address**,
from $0000 to $FFFF. But the Hydra has far more memory than that: 512K of task RAM, 2 MB of shared RAM, 2 MB more
on each RAM module, and up to 4 MB of ROM. How does the 65C02 reach it all?

The answer is **windows**. Parts of the 64K are windows onto bigger memories behind them. A **register** (a small
memory of a few bits, which the processor writes like any other address) chooses which part of the bigger memory
shows through the window. It's like reading a long scroll through a hole in a card: you can only see a little of it
at once, but you can slide the scroll to see any part.

<figure>
<img src="figures/memmap.svg" alt="The 65C02's 64K: zero page, stack, OS area, program, RAM bank, paged ROM bank, kernel ROM page, I/O, registers; and the bigger memories behind the windows">
<figcaption>Figure 7-1. The Hydra's memory map: what the 65C02 sees, and the bigger memories behind its windows.</figcaption>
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
| $FFF4 | The **switch register**: the switches on J8 (section 4.6) | (fixed) |
| $FFFE-$FFFF | The **vector RAM**: where interrupts go | V, or the interrupt |

The four registers at $FFF0 to $FFF3 are the Hydra's own:

| Register | Address | What it chooses |
|---|---|---|
| T | $FFF0 | The **task**: which 32K of U7 is at $0000-$7FFF |
| U | $FFF1 | Which 16 of the shared RAM's 256 banks are banks $F0-$FF |
| V | $FFF2 | Which interrupt address the 65C02 reads when no interrupt is waiting |
| W | $FFF3 | The **kernel ROM page** at $E000-$EFFF, and the processor's speed |

W's lower seven bits, W0 to W6, choose one of the kernel ROM's 127 other pages, 1 to 127, for $E000-$EFFF. Its top
bit, **W7**, chooses the processor's speed: 0 for 7.16 MHz, and 1 for 3.58 MHz, called **slow mode**. (On a 1.8D
board, W chooses one of 16 pages of 8K, which fill all of $E000-$FEFF, and the speed is set by a jumper.)

Each task has a speed of its own, so one program can run in slow mode while the others run at full speed. In rc,
`speed slow` and a command run that command in slow mode (Chapter 11).

And two more registers belong to each task: the **RAM bank register**, written at address $00, and the **ROM bank
register**, written at $01. Each task has its own pair, so each task can look at a different bank. (On the board,
two memory chips keep every task's bank registers: U16 the RAM bank registers, and U39 the ROM bank registers. A
third, U46, is the vector RAM. On a 1.8D board, eight 74LS219 chips, IC1 to IC8, do these jobs.)

> **HOW IT WORKS:** Addresses $00 and $01 are also the first two bytes of each task's zero page. Writing them sets
> both the bank register and the RAM behind it, so a program can read back the bank it chose from the same address.

The I/O ports are the chips that do the Hydra's input and output:

| Port | Addresses | Chip | What it does |
|---|---|---|---|
| 0 | $FF00-$FF0F | 65C22 VIA (U2) | The tick (a timer), the SPI devices, the I/O header J27 |
| 1 | $FF10-$FF1F | 65C51 ACIA (U3) | The serial port |
| 2, 3 | $FF20-$FF3F | The card in slot 0 | The Vera X: screen, sound, SD card, keyboard |
| 4 | $FF40-$FF4F | YM2151 (U38) | Sound |
| 5-9 | $FF50-$FF9F | Slots 1 to 5 | Expansion cards (select A) |
| 10-14 | $FFA0-$FFEF | Slots 1 to 5 | Expansion cards (select B) |

## 7.3 Tasks: sixteen computers in one

The Hydra can run sixteen programs at once. Each program runs in a **task**, and each task has its own 32K of
memory at $0000-$7FFF, chosen by the T register. Each task has its own zero page, its own stack, its own bank
registers and its own program. A program in one task can't see or spoil the memory of another. It's almost like
having sixteen small computers, sharing one processor.

But the processor can only do one thing at a time, so the tasks take turns. Two hundred times a second, a timer
in the VIA gives the processor a nudge, called an **interrupt**, and the **scheduler** in the kernel decides whose
turn it is next. It saves where the running task was, writes the next task's number into T, and carries on with
that task where it left off. The turns are so short and so quick that the tasks seem to run all at once.

The tasks are numbered from 0 to 15, or in hex, 0 to F:

* **Task 0** is the **kernel's**: the heart of HydraOS, which looks after all the others. When nothing else needs
  to run, it puts the processor to sleep until the next interrupt.
* **Task 1** is **init**, the first program.
* **Programs** take the lowest free task: 2, 3, 4, and so on.
* **Drivers** take the highest: F, E, D, and so on down.

A task's 32K is laid out like this:

| Addresses | What's there |
|---|---|
| $00-$01 | The bank registers |
| $02-$21 | r0 to r15, sixteen 2-byte **call registers**: how a program passes values to HydraOS and gets answers back |
| $22-$7F | The program's own zero page |
| $80-$FF | HydraOS's zero page for this task |
| $0100-$01FF | The stack |
| $0200-$03FF | HydraOS's area for this task: its open files, its name, and more |
| $0400-$7FFF | The program's memory: its code (unless it runs from ROM) and its data |

## 7.4 Step by step

Here is everything the Hydra does, from the reset to the prompt.

### Step 1: The reset

The reset vector points into page 0 of the kernel ROM, at $F000-$FFFF, which is always there, whatever W holds. W
isn't cleared by a reset, so it could hold anything: any page at $E000, and either speed. So the kernel sets W
first, choosing its speed and its page.

> **NOTE:** On a 1.8D board, W chooses the page for all of $E000-$FFFF, reset vector and all, so every page has the
> same first instruction at $E000: `STZ W_REGISTER`, which stores zero in W. The very next instruction comes from
> page 0, wherever the processor started, and page 0 goes on with the start.

The kernel turns off interrupts, chooses task 0 (it stores 0 in T), and sets up its stack.

### Step 2: Every task made ready

T, U, V, the bank registers and all the RAM start with random values, so the kernel sets every one before it's used.
It visits each of the sixteen tasks in turn, writing T, and clears its bank registers and HydraOS's part of its zero
page. Then it marks each task "free", and clears its own tables.

### Step 3: The self test

Next the kernel starts a simple way of printing on the serial port, the **bring-up console**, and prints its
greeting:

```text
Hydra-16: kernel 0.1, ABI 1
```

(*ABI 1* is the version of the way programs call HydraOS, so that a program can check it's talking to a kernel it
understands.)

Then it runs the **power-on self test**, or **POST**, which checks the memory and the registers that everything
else depends on, and prints what it found:

```text
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000 20:0/00/0000
POST ok
```

The first line tests the task registers and the kernel ROM pages:

| Item | What POST did | What's printed |
|---|---|---|
| `ZP` | Tasks 8, 4, 2, 1 and 0 each wrote their own number into address $00FF, in their zero page, then read it back | The T lines (in hex: bit 0 is T0) that didn't keep the tasks apart. 0 is good. |
| `ST` | The same, at $0100, in the stack | The same |
| `OS` | The same, at $03FF, in HydraOS's area | The same |
| `HI` | The same, at $7FF0, near the top of the task's 32K | The same |
| `SH` | Shared bank $F0, written by task 0 and read by task 1 | `S` if it's shared, as it should be; `X` if not |
| `W` | Each kernel ROM page has its own number in it; POST chose each page with W and read it | The W lines that didn't choose their page. 0 is good. |

The second line tests the RAM banks. `U:` is the U register's lines. Then comes one item for each RAM chip and
module it tested: the first bank of each quarter of the shared RAM (banks $F0, $F4, $F8 and $FC) and the first
bank of each RAM module it found ($00 for module 0, $10 for module 1, and so on). Each item looks like `bb:x/dd/aaaa`:

| Part | What it shows |
|---|---|
| `bb` | The bank tested |
| `x` | The bank register's lines that don't work |
| `dd` | The **data lines** (D0 to D7, one bit each) that don't work |
| `aaaa` | The **address lines** (A0 to A12, one bit each) that don't work |

So `F4:0/00/0000` means "bank $F4: all good." If POST finds a fault it prints `POST found faults:` and names them
(Chapter 5 has a table of where to look), and leaves any bad memory unused.

> **HOW IT WORKS:** Testing the lines one at a time finds the faults a builder is most likely to make: a missing
> joint or a bridge between two pins. A data line that doesn't work changes the same bit of every byte, so writing
> $01, $02, $04 ... and reading them back finds it. An address line that doesn't work makes two addresses into one,
> so writing different values to address $0000 and address $0001, $0002, $0004 ... and reading them back finds it.

POST also counts the RAM modules on the memory cards (it tries each of the 15 possible module numbers), and prints
how many it found, in hex:

```text
RAM modules: 03
```

If a <kbd>T</kbd> was typed while POST ran, the Hydra starts the **hardware test** now, instead of HydraOS (section
5.7).

The kernel keeps a copy of everything it prints from here on. Any time later, you can read it again:

<!-- session --modules 3
-->

```session
/> cat /dev/kmesg

Hydra-16: kernel 0.1, ABI 1
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000 20:0/00/0000
POST ok
RAM modules: 03
task F: storage
task E: kdev
task 1: init
```

### Step 4: Interrupts

An **interrupt** is a signal from a chip that says "I need attention now": a key has arrived at the serial port, a
timer has run out, the sound chip has finished a note. The Hydra has sixteen interrupt lines, numbered 0 to 15;
nothing is wired to line 15, so the kernel uses its entry for `BRK`. When one is active, a chip on the board (the GAL
U10 finds the most urgent line) makes the 65C02 read the interrupt's own
address from the vector RAM, so each line goes straight to its own code. The lower the number, the more urgent:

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

A **driver** is a program that looks after a device: the serial port, the SD cards, the sound chip. Programs don't
touch the devices themselves; they ask the drivers. The kernel starts the two **boot drivers** that everything else
needs, each in its own task, from the highest down, and prints each one's name:

| Task | Driver | What it looks after |
|---|---|---|
| F | `storage` | The SPI bus, the SD cards, the RAM disks and the ROM disk, and their files |
| E | `kdev` | The kernel's own devices: the top of the file tree, the tasks (`/proc`), pipes, and more; and the I/O header J27, the I²C bus on it, and a Vera X's keyboard and mouse |

The other drivers are started in step 7, by a list that you can change.

There are only sixteen tasks, so HydraOS keeps few of them standing: small jobs share a driver's task (the I/O
header's pins are `kdev`'s), and a program that would only wait gets out of the way (as init does, below).

Like most of HydraOS, the drivers live in the paged ROM, in **modules**. A module runs *in place*: its task's ROM
bank register shows its bank at $A000-$DFFF, so its code never needs copying into RAM. A big module has a bank (or
several) of its own; small ones share a bank, each in its own part of it.

Chapter 12 explains how drivers work, and Part Three describes each one.

### Step 6: The tick, and init

The kernel starts timer 1 in the VIA, set to interrupt **200 times a second**: the **tick**, which drives the
scheduler and the clock. It turns interrupts on, and the drivers run their start-up code. When they're ready, the
kernel starts the first program, **init**, in task 1, and then becomes the **idle task**: whenever no other task
needs the processor, it lets the processor sleep (the 65C02's `WAI` instruction) until the next interrupt.

### Step 7: init sets up the system

init does everything needed to make the Hydra ready for you:

1. It starts the two **RAM disks**: `r`, 256K of RAM banks on the memory cards, and `s`, 512K of the shared RAM.
   (With less memory, it makes them smaller.)
2. It builds its **namespace**, its tree of files, from the file `/rom/lib/namespace` (and from `/lib/namespace` on
   an SD card, if there is one). Chapter 9 explains namespaces.
3. It runs the **boot script**, `/lib/boot`: a file of commands, which starts the rest of the drivers:

| Task | Driver | What it looks after |
|---|---|---|
| D | `snd` | The sound chips: the YM2151, and the Vera X's |
| C | `cons` | The serial port's **console**: the serial port, its windows, and `/pc` |

   With a Vera X there are two more: `vid`, the screen's driver, which takes task C, and a second `cons`, for the
   screen, in task A (the serial port's is then in B). With no Vera X, those two find nothing to look after, and end.

4. It opens window 0 of the console. Its output now goes there.
5. It sets up the console's **windows** from `/lib/windows` (Chapter 10).
6. It prints `HydraOS 1.0 for the Hydra-16`, and which task it's in, and lists the tasks:

```text
init: up in task 01
T ST FL PA CPU    NAME
0 01 00 FF 0000BC kernel
1 01 00 FF 00001C init
C 08 01 FF 000030 cons
D 04 01 FF 000005 snd
E 04 01 FF 000023 kdev
F 04 01 FF 0000EF storage
```

The columns are all in hex:

| Column | What it shows |
|---|---|
| `T` | The task's number |
| `ST` | Its **state**: 01 ready to run, 02 waiting, 03 calling a driver, 04 a driver waiting for work, 06 asleep, 07 waiting for a busy driver, 08 waiting for a driver to have news |
| `FL` | Its **flags**: 01 means it's a driver |
| `PA` | Its **parent**, the task that started it (FF: none) |
| `CPU` | How much of the processor's time it has had, in ticks (200 a second) |
| `NAME` | The program running in it |

(`cons` is waiting for news of its own: a key from you. The other drivers are waiting for work.)

7. It runs a small program, **hello**, and waits for it to end. hello greets its arguments, `from init`, and ends
   with the code 7 and the message `bye`. It's a quick check that programs can start, run and end:

```text
hello, from init
init: hello ended: code $07 (bye)
```

8. It **becomes the shell** in window 0. Which shell? The one named in `/lib/shell`. On the ROM disk, that file
   says `/bin/forth -l`: HyForth, as a login shell. init doesn't start the shell in another task and wait for it: it
   asks the kernel to put the shell *in its own place* (the `EXEC` call), so task 1, with its console and its files,
   is the shell's from then on, and init is gone.

So no task is used up just waiting. Two jobs that a waiting init would do are the kernel's instead:

* **If the shell in window 0 ends**, the kernel starts init again in a free task, and init becomes a new shell there
  (this time it skips steps 1, 3, 5, 6 and 7). There's always a shell to type at.
* **When you ask for a new window** (Chapter 10), the console's driver makes the window and asks the kernel to start
  init for it; init opens that window's console, and becomes its shell.

> **HOW IT WORKS:** With a Vera X, the Hydra has two consoles, the screen and the serial port, and each has a window
> 0 and a shell of its own. The screen's shell starts first. If the Vera X has a keyboard, the serial port's waits
> for you to press <kbd>RETURN</kbd> at the terminal; if it hasn't, both start (section 16.2).

> **CHANGING WHAT STARTS:** To change what the Hydra starts, put a `boot` file of your own in your SD card's `lib`
> directory: init runs it *in place of* the ROM disk's. Begin with a copy: `cp /rom/lib/boot /sd/0/lib/boot`, and
> change that. `start` (Chapter 11) starts a driver. If your script goes wrong, take the card out, or hold
> <kbd>S</kbd> down on the terminal's keyboard while the Hydra starts, and the ROM disk's is used.

### Step 8: The shell starts

HyForth starts, and loads its start-up file, `/lib/forth/startup.fs`. A Forth language knows a list of **words**
(its commands), called its **dictionary**, and the start-up file adds four sets of them: the Core Extension,
Exception, File Access and Programming-Tools word sets (Chapter 19 begins Forth). Because it
was started with `-l`, as a **login shell**, it then reads `/lib/forth/profile.fs`, which turns HyForth into a
shell: it loads `shell.fl`, the words that let it run commands, and sets up the window. Then it says hello, and
prints its prompt:

```text
HyForth (Forth 2012), bye to end
/>
```

The prompt shows where you are in the file tree: `/` is the top. The Hydra is ready.

## 7.5 What's running now

The `ps` command lists the tasks, in a friendlier form than init's table, with the task numbers in decimal:

```session
/> ps
task  state   parent     cpu group  name
   0  ready   -          2.0     0  kernel
   1  ready   -          0.5     1  forth
  12  event   -          0.4    12  cons
  13  idle    -          0.0    13  snd
  14  idle    -          0.2    14  kdev
  15  idle    -          2.0    15  storage
```

You can see the kernel (task 0), the shell, `forth` (task 1: it's where init was), and the four drivers in tasks 12
to 15 (C to F). `ps` isn't there, because it didn't need a task of its own: a command like this one runs inside the
shell's own task, which is why `forth` is `ready` (it was running `ps`). Most of the commands work that way, and
each one stays loaded in the shell's memory, so it starts at once the next time you type it. That leaves ten tasks
free for your programs and for more windows. The `cpu` column is in seconds.

The `group` column is each task's **note group**. A **note** is a short message that HydraOS, or another task, sends
a task. <kbd>CTRL</kbd>-<kbd>C</kbd> is one: it sends the note `interrupt` to every task in the group of the window
you're typing in, and that's how it stops the program you're running. A program starts in the group of the shell
that started it, unless it's started in the background (with `&`, Chapter 8): then it has a group of its own, and
<kbd>CTRL</kbd>-<kbd>C</kbd> leaves it alone. Most notes end the program they're sent to, but a program can catch
them, and carry on (section 27.16 shows how).

> **TRY THIS:** Run `ps` again. Has anything changed? Which task do you think did most of the work while the Hydra
> started?
