# Chapter 1. Welcome to the Hydra-16

Before you pick up a soldering iron or type your first command, let's look at what a computer *is*, and at the
particular computer you are about to meet. By the end of this chapter you will know the names of the Hydra's main
parts and what each one does. You'll also know how to read the strange numbers, like `$FF20`, that computer people
love.

> **IN THIS CHAPTER:** You'll learn what a computer is made of, meet the Hydra-16's parts and its software, and learn
> to read binary and hexadecimal numbers. **You need:** nothing. This is where everybody starts.

## 1.1 What is a computer?

A computer is a machine that **follows instructions**. That's all. A list of instructions is called a **program**,
and the computer works through a program one instruction at a time, very quickly, without getting bored or making
mistakes. Each instruction is tiny: "add these two numbers," "copy this number over there," "if this number is zero,
skip ahead." But a computer can follow millions of them every second, and from millions of tiny steps come games,
music, drawings, and everything else computers do.

Every computer, from a pocket calculator to a supercomputer, does the same four jobs:

| Job | What it means | On the Hydra |
|---|---|---|
| **Input** | Getting information in | The keyboard, files on a card, a mouse |
| **Processing** | Working on it | The 65C02 processor chip |
| **Memory** | Remembering it | RAM and ROM chips |
| **Output** | Showing the results | Text on a screen, sound, files |

Think of a computer as a cook in a kitchen. The **program** is the recipe. The **processor** is the cook, who reads
one step at a time and does it. The **memory** is the kitchen counter and the recipe book. And **input** and
**output** are the doors the groceries come in through and the plates go out through.

## 1.2 The parts of a computer

Open up almost any computer and you will find the same kinds of parts. The Hydra has all of them, and on the Hydra
they are big enough to see and touch.

### The processor

The **processor** is the chip that follows the instructions. It's also called the **CPU**, short for central
processing unit. The Hydra's processor is a **W65C02S**, made by the Western Design Center. It is a modern version
of the 6502, the processor that powered many famous home computers and game machines of the late 1970s and 1980s.
The 65C02 is small and simple enough for one person to learn every instruction it knows. There are only about
seventy of them, and that's one of the reasons the Hydra uses it. Part Five of this book teaches you to program it
directly.

### Memory

A computer needs somewhere to keep its programs and the information they work on. That's **memory**, and it comes
in two kinds.

**RAM**, or random-access memory, is like a whiteboard. The computer can write on it, read it back and wipe it
clean, as often as it likes. But RAM forgets everything when the power goes off.

**ROM**, or read-only memory, is like a printed book. The computer can read it but not change it, and it remembers
everything even with the power off. The Hydra keeps its operating system, its languages and its tools in ROM, so
they are ready the moment you switch on.

The Hydra's ROM chips are actually *flash* memory, a kind of ROM that a special programmer can rewrite.
Chapter 4 shows you how to put the software in them.

Memory is divided into **bytes**. A byte holds one small number, from 0 to 255. That's enough for one letter of
text, one colour, or one piece of a bigger number. Each byte has an **address**, a number that says where it is,
just as each house on a street has a number. When the processor wants a byte, it sends out the address, and the
memory answers with the byte that lives there.

### Input and output

Input and output, often written **I/O**, are how the computer connects to the world. Special chips handle each
kind of connection: one sends and receives text over a cable, another makes sound, another reads the keyboard. To
the processor, each I/O chip looks like a few bytes of memory at special addresses. Writing a byte to the sound
chip's address plays a note. Reading the serial chip's address gives you the key someone just typed.

### The clock

Inside every computer is a **clock**. It isn't the kind that tells the time of day. It's a steady beat, like a drummer
keeping time for a band, and on each beat the processor does one small step of its work. The Hydra's clock beats
7,159,090 times every second. That's written **7.16 MHz**, where MHz, or megahertz, means millions of beats a second.
When a program needs it, HydraOS can make the clock beat at half that speed, 3.58 MHz.

### The bus

All these parts are joined by the **bus**. The bus is dozens of copper paths, called *traces*, that run between the
chips. The address bus carries addresses from the processor. The data bus carries bytes back and forth. And the
control lines say what's happening: "I'm reading," "I'm writing," "now!" On the Hydra's circuit board you can see
the bus as the many thin lines running side by side between the chips.

## 1.3 Meet the Hydra-16

The Hydra-16 is a computer you build yourself. It is a single large circuit board, about the size of a sheet of
paper, covered in chips that you put in their places one by one. Its name comes from the Hydra of Greek legend, a
monster with many heads. The Hydra-16 has sixteen "heads": it can run up to **sixteen programs at the same time**.
Each one has its own private part of the memory, so none of them gets in the others' way. HydraOS keeps five of
them for itself, and the shell you type at takes one more. That leaves ten for the programs you start.

Running many programs at once is called **multitasking**, and the home computers of the 1980s couldn't do it. A
Commodore 64 or an Apple II ran one program at a time. The Hydra is built from the same kind of chips as those
machines, but it adds a few clever extra chips that give every program its own memory. That lets its operating
system, **HydraOS**, juggle many programs at once, the way modern computers do.

Here is what's inside:

| Part | The Hydra-16 has |
|---|---|
| Processor | One W65C02S, at 7.16 MHz (or 3.58 MHz) |
| Programs at once | Up to 16 *tasks*, each with its own 32K of memory |
| RAM | 512K for the tasks. The memory cards add 2 MB shared between the tasks, and 2 MB more for each RAM module (3 modules on one card, up to 15 on four) |
| ROM | 512K for the kernel (the heart of HydraOS), and up to 4 MB for the rest of the system |
| Time | A time chip, with a battery, that keeps the date and time while the Hydra is switched off |
| Serial port | A DE-9 connector for a PC or terminal, which acts as the Hydra's keyboard and screen |
| Sound | A Yamaha YM2151 FM sound chip, with a stereo headphone/line output |
| Storage | Up to eight SD card readers, and RAM disks |
| Connectors | Six expansion slots, eight SPI device headers, and a 12-pin I/O header with six I/O pins, two handshake pins and the I²C bus |
| Video (optional) | The Vera X card, for a colour screen, sprites, a keyboard and a mouse |
| Power | A standard ATX computer power supply |

> **NOTE:** "K" means 1,024 bytes, and "MB", a megabyte, means 1,024 K, which is 1,048,576 bytes. Computers count in
> powers of two. 1,024 is ten twos multiplied together (2 × 2 × 2 × 2 × 2 × 2 × 2 × 2 × 2 × 2), so it's a "round
> number" to a computer. The Hydra's 32K for each task is 32,768 bytes.

## 1.4 A tour of the board

Figure 1-1 shows the Hydra-16's circuit board from above, with its main parts labelled. Every part on the board
has a name printed next to it in white letters. The name is a letter or two for the kind of part, then a number.
**U** is a chip, or integrated circuit. **R** is a resistor, **C** a capacitor, **J** a connector and **F** a fuse.
**Y** is an oscillator or a crystal, and **BT** is a battery holder. You will use these names all through the
building chapters.

<figure>
<img src="figures/board-tour.svg" alt="The Hydra-16 board, with its main parts labelled">
<figcaption>Figure 1-1. The Hydra-16's circuit board and its main parts.</figcaption>
</figure>

Let's take a walk around the board.

**The processor (U1).** The big 40-pin chip near the top of the board, next to the expansion slots, is the W65C02S.
Everything else on the board is there to help it.

**The clock (Y1, U29).** The little metal can marked *14.31818MHz* is the **oscillator**. Inside it, a sliver of
quartz crystal vibrates 14,318,180 times a second. A chip beside it, U29, divides that beat down into the clocks the
computer uses: 7.16 MHz for the processor, or 3.58 MHz when HydraOS slows it down.

**The task RAM (U7).** One 512K RAM chip, near the bottom left, holds sixteen separate 32K blocks, one for each
task. When the Hydra switches from one program to another, it simply switches which block the processor sees.

**The memory slots (J1, J2, J6, J7).** Four card-edge sockets in the bottom left corner take the **memory cards**.
They are called **memory slot 0** to **memory slot 3**. Each card holds four RAM chips of 2 MB. Every Hydra has a
card in memory slot 0. Its first chip is the **shared RAM**, 2 MB that any program can use, a piece at a time. Its
other three are **RAM modules**. A card in memory slots 1 to 3 holds four more modules. Every module gives every task
128K more memory of its own.

**The kernel ROM (U6).** The square chip in the middle of the board, in a socket with pins on all four sides, holds
the **kernel**. The kernel is the heart of HydraOS, the part that runs the other programs.

**The paged ROM (U30 to U37).** Eight sockets along the bottom right hold up to eight more ROM chips, 512K each.
They hold the rest of HydraOS: its drivers, shells, languages and tools, and a whole disk's worth of files. One of
them, the game ROM chip in U36, holds the code of the game on the SD card.

**The registers and mirrors.** The rows of smaller chips in the middle of the board are the Hydra's special trick.
Four of them are labelled **T**, **U**, **V** and **W Register**. Between them, they choose which task's memory the
processor sees, which part of the shared memory, which interrupt, and which page of the kernel ROM. The W Register
sets the processor's speed too. An **interrupt** is a chip's signal that it needs attention now. Other chips, the
**mirror RAMs**, remember which bank of memory each task has chosen. A **bank** is one piece of a memory that is too
big for the processor to see all at once. The processor looks at one bank at a time, and can switch to another.
Chapter 9 tells you how all these chips work together.

**The logic.** Most of the other chips are the glue that joins the parts together. Six of them, U8, U9, U10, U27,
U29 and U47, are **GALs**. A GAL is a chip full of logic gates, and programming it wires them up, much as
programming a ROM chip fills it. Two of the GALs work out, from each address, which chip should answer. One works
out which interrupt is the most urgent. One chooses the kernel ROM's pages and times the memory cards. And one, U29,
makes the clocks.

**The VIA (U2).** The W65C22 *Versatile Interface Adapter* has two timers and two 8-bit ports. One timer makes the
steady tick that HydraOS uses to switch between programs. One port runs the **SPI bus**, which talks to SD cards
and other gadgets through the eight **SPI device headers** (J18 to J25). The other port goes to the **I/O header**
(J27), where you can connect switches, lights and I²C sensors.

**The serial port (U3, U5, Y2, J3).** The W65C51 *ACIA* chip sends and receives characters one bit at a time. Its
own oscillator, Y2, sets the speed. The MAX232 chip changes the characters into the voltages of a standard serial
cable. The DE-9 connector at the top, J3, is where your PC plugs in. This cable is how you type to the Hydra and see
its answers.

**The sound (U38, U41, U42, IC1, J26).** The Yamaha **YM2151** is an FM synthesizer, the same kind of chip that made
the music in many 1980s arcade games. It has eight voices. The YM3012 turns its numbers into sound waves, and the
mixer adds in the sound from slot 0. Plug headphones or a speaker into the jack, J26.

**The time chip (U22, Y3, BT1).** A small 8-pin chip keeps the date and time, counting the beats of its own tiny
crystal, Y3. A coin-shaped battery in the holder BT1 keeps it counting while the Hydra is switched off.

**The expansion slots (J12 to J17).** Six long card-edge sockets let you plug in extra boards. **Slot 0** is
special. It's the one for the **Vera X**, a video card that gives the Hydra a colour screen, a keyboard and a mouse.

**The power (J11, J10, U43, F1 to F3).** The big 24-pin connector, J11, takes a standard ATX computer power supply.
The front-panel header, J10, is for the power switch, the reset button and the power light. U43 makes sure the
computer starts cleanly every time the power comes on or you press the reset button. Three **fuses**, F1 to F3, guard
the power that goes out to the slots and the headers. If a card or a cable shorts it, a fuse cuts it off.

## 1.5 HydraOS, the Hydra's software

A computer without software is just a pile of chips. The Hydra's software is called **HydraOS**, and it lives in
the ROM chips, so it starts the moment you switch on. HydraOS is an **operating system**, which is the program that
runs the other programs. It decides which program gets the processor next, gives each one its memory, and lets them
use the files and devices without fighting over them.

HydraOS gives you:

* **Shells**: programs that read the commands you type and do them. The Hydra greets you with **HyForth**, a shell
  that understands both commands and the Forth programming language. There's also **rc**, a classic command shell.
* **Files**: folders and files on SD cards, in ROM and in RAM disks, all joined into one tree.
* **Windows**: up to sixteen text windows on one screen, each with its own program. You switch between them with a
  couple of keys.
* **About sixty commands**: for listing, copying and editing files, watching the programs that are running,
  calculating, playing music, and much more.
* **Three programming languages**: **HyForth**, **hylang** and **HyBASIC**. There's also an **assembler**, a
  **disassembler** and a **debugger** for programming the 65C02 itself.

Part Two of this book is all about using HydraOS. Part Four teaches the languages.

## 1.6 Decimal, binary and hexadecimal

Sooner or later every computer book shows you a number like **$FF20** or `01000001`. These are ordinary numbers,
written in a different way. This section shows you how to read them. Take it slowly. The rest of the book leans on
it, and it is much easier than it looks.

### Decimal: the way you already count

Take the number 3,405. You read it without thinking, but look at what each digit is doing:

| Place | Thousands | Hundreds | Tens | Ones |
|---|---|---|---|---|
| Worth | 1,000 | 100 | 10 | 1 |
| Digit | 3 | 4 | 0 | 5 |

Three thousands, four hundreds, no tens and five ones: 3,000 + 400 + 0 + 5. A digit's **place** says what it's
worth, and each place is worth *ten times* the one to its right.

That's why there are ten digits, 0 to 9. When you've counted up to 9 in a place, you've run out of digits. So you
put that place back to 0 and add 1 to the place on its left. That's how 9 is followed by 10, and 99 by 100.

This way of writing numbers is called **decimal**, or **base 10**. There's nothing special about ten, except that
people have ten fingers. Any number can be the base, and computers use two others all the time.

### Binary: counting with two digits

Everything inside a computer is kept in millions of tiny switches, and a switch can only be *off* or *on*. So a
computer has just two digits to count with: **0** for off, and **1** for on. Counting with two digits is called
**binary**, or **base 2**.

It works exactly like decimal, except that you run out of digits much sooner. After 0 comes 1, and then you've run
out already. So you go back to 0, and add 1 to the place on the left. That gives `10`, which is two. Next comes
`11`, which is three. Now both places have run out, so the next number is `100`, which is four.

| Decimal | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|---|
| Binary | `0` | `1` | `10` | `11` | `100` | `101` | `110` | `111` | `1000` |

In decimal each place is worth ten times the one to its right. In binary each place is worth *twice* the one to
its right: 1, 2, 4, 8, 16, 32, 64, 128, and so on.

One binary digit is called a **bit**, short for "binary digit". Eight bits in a row make a **byte**, and a byte is
the size of thing the Hydra's processor works with.

**To read a binary number**, write the place values over its bits, and add up the ones with a 1 under them:

| Worth | 128 | 64 | 32 | 16 | 8 | 4 | 2 | 1 |
|---|---|---|---|---|---|---|---|---|
| `01000001` | 0 | 1 | 0 | 0 | 0 | 0 | 0 | 1 |

64 + 1 = 65, so the byte `01000001` is the number 65. It's also the code for the letter **A**, because a computer
keeps letters as numbers too. Appendix E has the whole list.

**To write a number in binary**, go the other way. Start at the biggest place value, and at each one ask: does it
fit into what's left? If it does, write a 1 and take it away. If it doesn't, write a 0. Here is 200:

| Worth | 128 | 64 | 32 | 16 | 8 | 4 | 2 | 1 |
|---|---|---|---|---|---|---|---|---|
| Does it fit? | yes | yes | no | no | yes | no | no | no |
| What's left | 72 | 8 | 8 | 8 | 0 | 0 | 0 | 0 |
| Bit | 1 | 1 | 0 | 0 | 1 | 0 | 0 | 0 |

128 fits into 200, leaving 72. 64 fits into 72, leaving 8. 32 and 16 don't fit into 8. 8 fits, leaving nothing. So
200 is `11001000`.

The smallest byte is `00000000`, which is 0. The biggest is `11111111`, which is 128 + 64 + 32 + 16 + 8 + 4 + 2 + 1
= 255. So a byte can hold any whole number from 0 to 255, which is 256 different values. Each bit you add doubles
that:

| Bits | How many values | The biggest number |
|---|---|---|
| 1 | 2 | 1 |
| 4 | 16 | 15 |
| 8 (one byte) | 256 | 255 |
| 16 (two bytes) | 65,536 | 65,535 |

### Hexadecimal: binary made shorter

Binary is what the computer uses, but it's hard on people. `1111111100100000` is easy to copy wrongly and
impossible to say aloud. So programmers write binary numbers in a shorter way, called **hexadecimal**, or **hex**.
Hex is **base 16**: each place is worth *sixteen times* the one to its right.

Base 16 needs sixteen digits, and there are only ten. So after 9, hex carries on with letters: **A** is ten, **B**
eleven, **C** twelve, **D** thirteen, **E** fourteen and **F** fifteen.

| Decimal | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Hex | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | A | B | C | D | E | F |
| Binary | `0000` | `0001` | `0010` | `0011` | `0100` | `0101` | `0110` | `0111` | `1000` | `1001` | `1010` | `1011` | `1100` | `1101` | `1110` | `1111` |

Look at the bottom row. Four bits make sixteen different patterns, and there are sixteen hex digits, so **each hex
digit stands for exactly four bits**. That's the whole reason hex is used. To turn binary into hex, split it into
groups of four bits from the right, and write each group's digit:

| Binary | `1100` | `1000` |
|---|---|---|
| Hex | C | 8 |

So `11001000` is **$C8**. To turn hex into binary, do the opposite: write the four bits for each digit. A byte is
always exactly two hex digits, from **$00** to **$FF**.

**To read a hex number** as decimal, use the place values again. In a two-digit number the left digit counts
sixteens and the right one counts ones:

| Hex | Worked out | Decimal |
|---|---|---|
| $C8 | 12 × 16 + 8 | 200 (the same 200 as before) |
| $FF | 15 × 16 + 15 | 255 |
| $10 | 1 × 16 + 0 | 16 (not ten!) |

With four digits, the places are worth 4,096, 256, 16 and 1:

| Worth | 4,096 | 256 | 16 | 1 |
|---|---|---|---|---|
| $FF20 | F (15) | F (15) | 2 | 0 |

15 × 4,096 + 15 × 256 + 2 × 16 + 0 = 61,440 + 3,840 + 32 = 65,312.

**To write a number in hex**, divide it by 16. The answer is the left digit and the remainder is the right one.
200 ÷ 16 is 12, remainder 8, and 12 is C, so 200 is $C8.

You will rarely need to do these sums. What matters is to recognise hex when you see it, to know that two hex
digits are one byte, and to remember a handful of sizes.

### How this book writes numbers

* A plain number, like 200, is decimal.
* A number with a **$** in front, like **$C8**, is hexadecimal, as it was on many computers of the 1980s. So
  **$10** is sixteen, not ten.
* A binary number is written out as its bits, like `11001000`, and the words around it say that it's binary.

Inside a program, each of the Hydra's languages has its own way to write a hex or a binary number. Their own
chapters explain them. Here they are side by side, each writing the number 200:

| Where | Hex | Binary |
|---|---|---|
| The assembler and HyForth | `$C8` | `%11001000` |
| HyBASIC | `&HC8` | `&B11001000` |
| hylang and `calc` | `#xC8` | `#b11001000` |

### Sizes worth knowing

| Decimal | Hex | What it is |
|---|---|---|
| 255 | $FF | The biggest number in a byte |
| 256 | $100 | How many values a byte can have |
| 1,024 | $400 | 1K: a kilobyte of memory |
| 8,192 | $2000 | 8K: one of the Hydra's RAM banks |
| 65,535 | $FFFF | The biggest number in 16 bits |
| 65,536 | $10000 | 64K: all the memory the processor can see at once |

The Hydra numbers each byte of its memory, and that number is the byte's **address**. An address is 16 bits long,
so addresses run from **$0000** to **$FFFF**. They are always four hex digits.

### Let the Hydra do it

Once you have a Hydra running, or the emulator from the next chapter, the `calc` command will convert numbers for
you. Add `-b b` to get the answer in binary, or `-b x` to get it in hex. To type a hex number, put `#x` in front of
it, and for a binary number put `#b`. Put the number inside single quotes:

```session
0:/> calc -b b 200
11001000
0:/> calc -b x 200
C8
0:/> calc '#xFF20'
65312
0:/> calc '#b01000001'
65
```

> **TRY THIS:** Work these out on paper. What is `00101010` in decimal? What is 100 in binary? What is $20 in
> decimal? What is $7F in binary? Then check your answers with `calc` when your Hydra is running. The answers are
> 42, `01100100`, 32 and `01111111`.

Chapter 20 has much more about the Hydra's numbers: other bases, fractions, and numbers too big for any
calculator.

## 1.7 What you need

**To use the Hydra on a PC**, all you need is a web browser and one file, the emulator's page `hydra-16.html`. It's
ready to use in the project's `hydra-os/bin` folder, or someone may give you a copy. Chapter 2 shows you where it
comes from, and how to use it.

**To build and use a real Hydra-16**, you will need:

* The Hydra-16 kit: the main circuit board, its parts, and at least one memory card. A kit is planned. Until there
  is one, section 3.8 says how to get a board and the parts.
* A soldering iron and a few other tools. Chapter 3 lists them.
* An **ATX power supply**, the kind used in desktop PCs, with a 24-pin connector.
* A **power switch**, the kind of toggle switch that stays on. If you like, add a reset button and a power light.
* A PC (Windows, Mac or Linux) and a **USB-to-serial adapter** with a DE-9 plug. It must be an "RS-232" adapter,
  the kind with a 9-pin connector, not a bare "TTL" cable.
* A chip programmer, such as a T48 or a TL866II Plus, with a PLCC-32 adapter. You use it to put HydraOS into the ROM
  chips and the logic into the GALs (Chapter 4).
* An **SD card reader module** for the SPI headers, and an SD card. A Hydra works without one, but the card is
  where your files are kept. Without it, you can only save your work on your PC, through the serial cable.
* Optional: headphones or speakers.
* Optional: the **Vera X** and its carrier card, a VGA monitor, and a PS/2 keyboard and mouse. With them the Hydra is a
  whole computer, and doesn't need the PC. Chapter 7 shows how to build the card.

## 1.8 Where to go next

* If you want to try the Hydra right away, turn to **Chapter 2** and run it on your PC.
* If you are building a Hydra, read **Chapters 3, 5 and 6** in order, carefully, before you start.
* If your Hydra is already built and working, skip ahead to **Part Two** and learn your way around HydraOS.
