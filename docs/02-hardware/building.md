# Building it

How to go from a bare board to a Hydra-16 at a shell prompt: the tools, the order to solder in, the checks before
power, programming the ROMs, the first boot, what POST tells you, the hardware test, and what to do when something's
wrong.

No 2.0A board has been made yet (December 2026: it's designed and routed): these steps are the ones a 1.8D
board was built and brought up by, with 2.0A's parts and numbers, and the notes say where a 1.8D board differs.
`board/CHANGES-1.9A.md` (*On the bench*) lists what to check on a scope when the first board is up, for the design
2.0A grew from; 2.0A's clock is U29's, and `board/PLAN-2.0A-CLOCK.md` has its timing.

## Contents

1. [What you need](#what-you-need)
2. [Assembly](#assembly)
3. [Before the chips go in](#before-the-chips-go-in)
4. [Programming the ROMs](#programming-the-roms)
5. [Fitting the chips and jumpers](#fitting-the-chips-and-jumpers)
6. [The first boot](#the-first-boot)
7. [POST: the power-on self test](#post-the-power-on-self-test)
8. [The hardware test](#the-hardware-test)
9. [When something's wrong](#when-somethings-wrong)

---

## What you need

* **The parts**: [the parts list](parts.md), and the board (`board/hydra-16.kicad_pcb`; it's a six-layer board,
  304.8 x 243.8 mm, with +5 V and ground planes and the ±12 V, +3.3 V and fused +5 V strips inside, set up for
  JLCPCB's six-layer process, 0.09 mm track and space).  Its manufacturing files (the Gerbers) are plotted from it in
  KiCad; they aren't made yet.
* **A soldering iron** with a fine tip, solder, flux, and desoldering braid.  Everything on the main board is
  through-hole.
* **A multimeter.**  A logic probe or an oscilloscope helps a lot if something doesn't work.
* **A programmer** that handles the SST39SF040 (in DIP-32 for the paged ROM, and in PLCC-32 for the BIOS ROM, with a
  PLCC-32 adapter) and the ATF22V10C GALs (DIP-24), such as the XGecu T48 or TL866II+.
* **An ATX power supply**, and a switch, a push button and an LED for the front panel (J10), or a PC case's.
* **A terminal**: a PC with a serial port or a USB serial adapter (its male plug goes straight into J3, or through a
  **straight-through** DE-9 extension, male to female), and a terminal program (PuTTY, Tera Term, `screen`, `minicom`).
* **A memory card** ([the cards](cards.md#the-memory-card)), ordered assembled, its memory chips fitted by the board's
  maker: one, in memory slot 0, is the shared RAM and three modules, all HydraOS needs.  Up to three more add modules.
* **A CR2032 cell** for the time chip.
* **An SD card module** for J18 (one with its own 3.3 V regulator and level shifter), for HydraOS's file system.
* **The Vera X**, for a screen, keyboard and mouse: optional; the serial console is all you need.

---

## Assembly

Solder from the flattest parts up, so the board lies flat on the bench while you work: six steps, 220 parts and 2,133
joints, none of them surface mount (`manual/tools/joints.js` counts them from the PCB).  **Don't put any chips in
their sockets yet.**

1. **The resistors and resistor networks** (36 parts): R1-R31 as the list gives them (R1 is a 0 ohm link: a piece of
   wire does), and RN1-RN5, whose pin 1, the common pin, is marked with a dot on the part and a square pad on the
   board.
2. **The ceramic capacitors** (82 parts): the 100 nF decoupling capacitors (104) at every chip and slot, C81 (10 nF,
   at J10), C50 and C52 (3.3 nF), C77 and C78 (470 pF), C76 (47 pF, by U42), C49 (4.7 µF), C4 and C7-C10 (1 µF, at
   the MAX232), and C100 and C101 (5.6 pF C0G, beside Y3).
3. **The chip sockets** (48): all the DIP sockets (U1-U42, U44-U47, IC1, and J28 for the SP720), with the PLCC-32
   socket for U6.  Line each socket's notch up with the notch on the silkscreen: the socket is your guide when the
   chips go in.  Solder two opposite corners first, check it sits flat, then the rest.
4. **The oscillators, the crystal, the reset chip, and the pin headers and sockets** (18 parts): Y1 (14.31818 MHz)
   and Y2 (1.8432 MHz), 8-pin DIP cans: each one's pin 1, marked by a dot or the can's square corner, to pin 1 on the
   silkscreen, and each in its own place (their frequencies are printed on them).  Y3, the time chip's 32.768 kHz
   crystal (a small cylinder; its two leads go either way).  **U43**, the reset supervisor (TO-92: match the flat side
   to the silkscreen).  The headers J4, J5, J8, J9, J10 and J27, and the SPI headers J18-J25 (sockets).
5. **The electrolytics and the fuses** (22 parts): C51 and C53-C56 (100 µF), C17-C20, C72, C95 and C97 (47 µF), C79
   and C80 (22 µF), C21, C22 and C75 (10 µF): the long lead, +, to the square pad.  (C97 is on -12 V, so its + is the
   ground side.)  C59 and C65 (220 µF) are non-polar and go either way, and so do the fuses F1-F3.
6. **The connectors, the memory slots and the battery holder** (14 parts): the DE-9 (J3), the audio jack (J26), the
   ATX connector (J11), BT1 (the CR2032's holder: its + to the silkscreen's +), the four memory slots (J1, J2, J6,
   J7), and last the six slots (J12-J17), which stand tallest.  Solder one pin of each slot, memory slots too, check
   it's square to the board, then the rest.

Then look over the whole board for unsoldered pins, bridges and splashes, and clean off the flux.

**On a 1.8D board** the list differs: first its four shared RAM chips (1.8D's U25, U27, U28 and U29, SOP-32: tack two
opposite corners, check the alignment, solder the rest, and check each pin under a magnifier); R1-R33, with R29 the 0
ohm link; RN1-RN4; a crystal for Y1, with C47 and C48 (33 pF) beside it, and no Y2, Y3 or BT1; C86-C89 (47 µF), C90
and C91 (10 µF) and the non-polar C92 and C93; the headers J5-J8 (the clock jumpers), J29 (the line input) and J30
(CTS) where 2.0A has J4 and J5, and no switch register header; the memory card sockets J1 and
J2 in place of the memory slots; and no fuses.  Its parts list is made the same way from the `V1.8D` branch's
`board/`.

---

## Before the chips go in

With **no chips** in their sockets and **no jumpers**:

1. **No shorts.**  Measure the resistance from +5 V to GND (a socket's VCC pin to its GND pin, or J10 pin 8 to pin 5):
   it should be well above a few ohms (the capacitors charge, so it rises).  Do the same for +12 V and -12 V (slot
   pins 17 and 13) to GND.  A dead short means a bridge: find it before power.
2. **The power.**  Plug in the ATX supply and turn it on by connecting J10 pin 11 to ground (the front panel's switch).
   Measure:
   * +5 V at every socket's VCC pin (pin 14 of a DIP-14, 16 of a DIP-16, 20 of a DIP-20, 32 of the RAMs and ROMs, 40
     of the CPU and VIA, and so on).  4.75 to 5.25 V.
   * +12 V and -12 V at IC1 (pins 8 and 4) and U42 (pins 4 and 11), and at slot pins 17 and 13.
   * +3.3 V at slot pin 9.
   * The power LED on J10 pin 12 lights.
3. Turn it off.

---

## Programming the ROMs

The ROM images are already built, in the repository:

| System | BIOS ROM (U6, SST39SF040) | Paged ROM (SST39SF040) |
| :----- | :------------------------ | :--------------------- |
| **HydraOS** (`hydra-os/bin/`) | `bios_wdc.bin` or `bios_rockwell.bin` | `prom0.bin` in **U31**, `prom1.bin` in **U32**, `prom2.bin` in **U34**, and the game's `gamerom.bin` in **U36** |
| **The base alone** (`base/bin/`) | `bios_wdc.bin` or `bios_rockwell.bin` | `prom0.bin` in **U31** |

The BIOS ROM is the one image that depends on the serial chip in U3: `bios_wdc.bin` for a **WDC W65C51N**, the part
the parts list gives ([its fault](quirks.md#the-serial-ports-clock)), `bios_rockwell.bin` for a **Rockwell R65C51**
(what 1.8D's schematic names).  **A 1.8D board has its own**, `bios18_wdc.bin` or `bios18_rockwell.bin` (below).  The paged ROM is the same for both: its serial drivers
ask the BIOS which chip it's built for (`BIOS_ACIA`, `$FDFE`).  Changing the chip in U3 means reprogramming U6 alone.

* Burn each file from offset 0, and verify it.  A paged ROM image is exactly one chip, 512K.  The BIOS ROM's image
  fills U6 from its first page; an SST39SF010A or '020A in U6 takes the same image cut short, as much of it as the chip
  holds.
* The other paged ROM sockets stay empty.
* Mark each chip with its file and socket before it leaves the programmer: the three paged ROMs look alike.
* The images run the CPU at **7.16 MHz**: the BIOS sets `W7` as it starts, and a program can switch to slow mode,
  3.58 MHz, and back (`speed` at rc, the `SPEED` call).  The VIA's timers count 7.16 MHz either way.
* **A 1.8D board takes the BIOS ROM built for it**: `bios18_wdc.bin` or `bios18_rockwell.bin`, 128K, for its
  SST39SF010A: 8K pages, and the counts of a 3.58 MHz clock (jumper J7; the board's RAM path doesn't make J8's 7.16 MHz).
  Neither board starts with the other's.  The paged ROM's images are the same for both.  **A 1.8C board takes the
  1.8D's** ([HydraOS on a 1.8C board](quirks.md#hydraos-on-a-18c-board)).
* The paged ROM's images already allow for the board's swapped bank halves and crossed bank bits: burn them as they
  are.
* The BIOS ROM and the paged ROM must come from the **same build**: the modules are built against that kernel's calls,
  and the hardware test checks every chip against the checksums the build stored.  (The BIOS ROM's pages carry their own:
  two bytes in each that make its checksum 0.  So the test passes any good BIOS image, for either serial chip or board.)
* So must **all the paged ROM chips**: after a new build, burn every `prom` file again, not just the one whose code
  changed.  (A change to the game alone changes `gamerom.bin` alone: only U36 is burned again, and
  the hardware test doesn't check it.)  The checksums of all of them are in `prom0.bin`, and the system's modules and ROM disk run across the
  chips.  An older chip shows in the hardware test as `U32: 31 of 32 banks wrong`.
* **HydraOS's SD card goes with its ROMs**: write `sdcard.img`, from the same `bin/`, to the card when you burn a
  new build ([sdwrite.js](../08-emulator.md#sdwritejs-an-image-onto-a-card)).  It replaces all that's on the card, so
  copy your own files off first.  The kernel runs only programs built for its own ABI: an older card's give
  `not a program`.

**The PLCC socket.**  U6's chip has one bevelled corner and a dot over pin 1; the socket has the same bevelled corner.
Press the chip in evenly.  To take it out, use a PLCC extractor (or two thin hooks in the socket's corner slots), never
a screwdriver.

**The GALs.**  The six ATF22V10Cs are programmed from the fuse maps in `board/gal`, one for each socket, with the same
programmer (its ATF22V10C entry), and verified:

| Socket | Fuse map | What it is | Its grade |
| :----- | :------- | :--------- | :-------- |
| U8 | `DECA.jed` | The address decoding (first half) | **-7** (ATF22V10C-7PX) |
| U9 | `DECB.jed` | The address decoding (second half), the system port's strobes and reads | **-7** |
| U10 | `IRQ.jed` | The interrupt priority encoder | -7, -10 or -15 |
| U27 | `MEM.jed` | The BIOS ROM's page address; the RAM window's strobes | **-7** |
| U29 | `CLK.jed` | The clocks | **-7** |
| U47 | `SPI.jed` | The SPI glue, the R/W buffer | -7, -10 or -15 |

* U8, U9, U27 and U29 must be the -7 grade: the RAMs' write strobes and the registers' write strobes depend on it, and
  U29's outputs are the clocks.  Buying six -7s is simplest.
* The six look alike: mark each with its socket before it leaves the programmer.  A GAL in the wrong socket leaves
  the machine dead.
* The fuse maps don't change with the software: program them once.  (`node board/gal/verify.js` checks them, if you
  ever make them again from their sources: `board/gal/README.md`.)
* A 1.8D board has no GALs.

---

## Fitting the chips and jumpers

With the power off:

1. **Every chip** in its socket, pin 1 to the notch: the CPU (U1), the VIA and ACIA (U2, U3: the VIA a WDC W65C22,
   -14, since a Rockwell R65C22 can't take its 7.16 MHz clock), all the logic, the GALs in their own sockets, U7 (an
   HM628512), U22 (the time chip), the ROMs, the sound chips.  The board works without the sound chips
   (U38, U41, U42, IC1) and without J28 (the SP720), if you don't have them yet.  It doesn't work without U29 (every
   clock), U27 (the BIOS ROM's address) or U47 (it drives the R/W line).
2. **The cell**: a CR2032 in BT1, + side up.
3. **The jumpers**: **J4 on 1-2** (the serial port's CTS), and **J5** (slot 0 fast) if the Vera X card is in slot 0:
   take J5 off if the card is found only now and then.  On a 1.8D board: **J7** (3.58 MHz), and J30 on 1-2; only one
   of J5-J8, ever.  On a 1.8C board: **J7**, and **J4**, which is its RDY pull-up.
4. **The memory card** in memory slot 0 (J1), which must have one ([the cards](cards.md#the-memory-card)); more cards
   in memory slots 1-3 (J2, J6, J7), in any of them.  Mind which way round each goes: a card put in backwards won't
   work.  (On a 1.8D board, daughter cards on J1 and J2, the first set to **module 0**, more modules as 1, 2, and so
   on, a surface-mount card carrying two, each with its own number: [the cards](cards.md#the-memory-daughter-card).)
5. **An SD card module** on J18 (device 0), with a card, if you have one.
6. **The serial cable** from J3 to the terminal.

**The terminal's settings:** 9600 baud, 8 data bits, no parity, 1 stop bit (9600 8N1), flow control XON/XOFF
(not hardware, RTS/CTS: [the ACIA](devices.md#the-acia-65c51-and-the-serial-port)), and VT100 or xterm emulation.

---

## The first boot

Turn the power on.  Within a second the terminal shows the kernel's banner and POST's results.  With HydraOS's ROMs, the
drivers then start, one task each, and the login shell's prompt comes up:

```
Hydra-16: kernel ABI 2
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000 20:0/00/0000
POST ok
RAM modules: 03
task F: storage
task E: kdev
task 1: init
HydraOS 2.0 for the Hydra-16
init: up in task 01
...
HyForth (Forth 2012), bye to end
0:/>
```

(The other drivers, the console's among them, are started by [the boot
script](../03-base/boot.md#hydraoss-boot-script).  With a Vera X and its keyboard controller, the shell comes up on the
screen instead, and the terminal says `press Enter for a shell`.)  With the base's ROMs, Woz's monitor comes up instead:

```
Hydra-16: kernel ABI 2
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000 20:0/00/0000
POST ok
RAM modules: 03
task F: ser
task E: kdev
task 1: wozmon

Hydra-16 monitor (Woz's): XXXX examine, XXXX.YYYY a block, XXXX: BB store, XXXXR run;
L instructions, K bytes; Escape the line, Ctrl-C back here.
T1 00>
```

Try it: `ls /rom` lists HydraOS's ROM disk, `ps` the tasks; `FF00.FF0F` in the monitor dumps the VIA's registers.
[Chapter 1's first hour](../01-overview.md#a-first-hour) goes on from here.

If nothing appears, or something's wrong, read on.

---

## POST: the power-on self test

POST runs first at every reset, before anything else: in task 0, with interrupts off, and with its own polled output,
so it works when little else does.  It checks what the task system depends on, then the paged RAM's lines.  All zeros
is good.

**The first line: the task system.**

| Field | Good | Checks |
| :---- | :--- | :----- |
| `ZP:` | `0` | Page zero (`$00FF`) is each task's own.  Tasks 8, 4, 2, 1 and 0 each write their number there, then read it back.  The value is a mask of the `T` lines (bit n = Tn) that don't keep them apart |
| `ST:` | `0` | The same for the stack page (`$0100`) |
| `OS:` | `0` | The same at `$03FF` |
| `HI:` | `0` | The same at `$7FF0`, the top of task RAM |
| `SH:` | `S` | Shared bank `$F0` is **S**hared between tasks 0 and 1 (`X`: it isn't: the bank registers or the shared RAM are at fault) |
| `W:` | `0` | A mask of the `W` page lines (`W0-W6`) that don't select their BIOS ROM page (each page holds its own number); two digits if one of W4-W6 is bad.  A chip smaller than 512K shows nothing here (a 1.8D board's test is of `W0-W3`) |

A bad `T` line (the same bits in `ZP`, `ST`, `OS` and `HI`) is U12 (the `T` register; on a 1.8D board, 1.8D's U48), U21
(its buffer to the memory slots) or U7's A15-A18 (pins 31, 2, 30, 1).  A bad `W` line is U15 (the `W` register), U27
(which takes `W0-W6` to U6) or U6's A12-A18 (on a 1.8D board, 1.8D's U54, or U6's A13-A18).

**The second line: the paged RAM.**  Each field is a hex mask of **bad** lines (bit n set = line n bad):

* `U:x`: the `U` register's lines U0-U3, tested on shared bank `$F0`.
* `bb:x/dd/aaaa`: bank `bb`, tested at `$8000-$9FFF`:
  * `x`: the bank register's lines 0-3 (writes to bank `bb` XOR 1, 2, 4 and 8 mustn't land in `bb`);
  * `dd`: the data lines D0-D7 (a walking one);
  * `aaaa`: the address lines A0-A12 (`$8000 + 2^n` for each line n).

The banks tested are four of the shared RAM's (`F0`, `F4`, `F8`, `FC`, with U = 0), then the first bank of each
module (`00`, `10`, `20`, ...).  A missing chip shows as bad lines.  The test overwrites paged RAM, which doesn't
matter at reset.

Each of these banks is tested 64 times over, and a line that was bad in any of them is shown, so a joint that comes and
goes is caught too, and its chip left unused.  A fault like that can make good lines of the same chip look bad as well, and
show different ones at each reset: look for the line that's always there.

**The third line** is `POST ok`, or `POST found faults:` and what they are: `T lines`, `shared RAM`, `W lines`, `RAM
(left unused)`.  The system starts anyway, as far as it can:

* A bad module is treated as not there, and bad shared RAM banks are never handed out.
* A bad `T` or `W` line is beyond help: tasks or BIOS pages land on each other, and the system may not start.

**Finding the chip and the line.**  The shared RAM is memory slot 0's chip 0 (U1 on its card), and module m is the
chip the slot table gives ([the architecture](architecture.md#the-ram-window)): modules 0-2 are U2-U4 on memory slot
0's card, 3-6 U1-U4 on memory slot 1's, and so on.  A0-A12 and D0-D7 reach every chip in every slot, so a line that's
bad on one chip is that chip (or its card's joints), and one that's bad on every chip of a card is that card's
contact, or its slot's; the architecture lists the contacts.  For example:

* `F0:0/00/0001` is A0 (contact 3) for the shared RAM;
* `F8:0/04/0000` is D2 (contact 8) for the shared RAM;
* `10:0/00/0400` is A10 (contact 23) on module 1, memory slot 0's chip 2 (U3 on its card).

On a 1.8D board the shared RAM chips by bank are `F0` 1.8D's U25, `F4` U28, `F8` U27 and `FC` U29 (the crossed bank
bits swap the middle two: [the quirks](quirks.md#the-crossed-bank-bits)), and the HM628512's pins are in [the
architecture](architecture.md#the-ram-window): `F0:0/00/0001` is A0 (pin 12) on 1.8D's U25, `F8:0/04/0000` D2 (pin
15) on U27, and `10:0/00/0400` A10 (pin 23) on the card jumpered as module 1.

**The line after POST**, `RAM modules: 03`, is how many modules were found (in hex) and are good: three is one memory
card.

For a closer look at any fault, run the hardware test.

---

## The hardware test

A test of as much of the board as software can reach, for bringing a board up or chasing a fault.  It's a program of
its own in paged ROM bank 1 (`base/hwtest`), the same in the base's and HydraOS's ROMs, and for both boards: the BIOS tells
it which it's on.  It takes the machine over: interrupts off, its own polled
serial I/O at 9600 8N1 (it finds out for itself whether the serial chip is a Rockwell R65C51 or a WDC W65C51N, so
the one image serves both, whatever the system was built for), no calls into the system.  Its memory tests overwrite everything, so it ends with a reset.

**Starting it:**

* **From POST**: hold down `T` as you press reset (or type it while POST runs).  This works even when the system can't
  start: bad shared RAM, an IRQ line held active.
* **From HydraOS**: `hwtest` at the shell.  The menu and the results are on the serial port, and only there: from a Vera X's
  console the screen just stops, after a line that says so.

**The menu.**  Type a test's key to run that test, or:

| Key | Does |
| :-- | :--- |
| `A` | All the tests, quick: every bank's marks, and every byte of a sample of the memory (about 25 seconds, measured at 3.58 MHz on a 1.8D; some 10 on a 2.0A, in the emulator) |
| `F` | All the tests, full: every byte of every bank, in every task (about 4 minutes, measured at 3.58 MHz on a 1.8D with three modules; a minute and a half on a 2.0A with one memory card, in the emulator) |
| `L` | All the quick tests, again and again until a key: a count of passes and failures after each (for an intermittent fault) |
| `R` | Reset: the machine starts again, through POST |

Each test prints its name, what it found, then `ok` or `FAIL` and the fault.  A run ends with `hwtest: all passed` or
`hwtest: failed: N`:

```
CPU ................ ok
RAM modules ........ 0 1 2 ok
shared RAM ......... FAIL bank 04 8000 bits 08
CPU clock .......... 7.16 MHz, slow 3.58, slot 0 7.16 ok
SPI devices ........ SD cards 0 ok
hwtest: failed: 1
```

A long test shows where it has got to, after its name, while it runs: `marks` while it marks every bank and checks
them, then the task it's testing (`task 5`: the task RAM test, and each module in a full run), the bank (`bank 3A`:
the paged ROM and the shared RAM) or the page (`page 5`: the BIOS ROM).  Each step is written over the last (with
backspaces), and the result takes its place.  A test that hangs leaves its last step on the screen: that's where it
stopped.

**The tests**, in the order `A` runs them.  The memory tests write a pattern that depends on the address, so a stuck or
crossed address line shows up as well as a bad data line.  "Bits" are hex masks of the bad bits.

| Key | Test | Checks | A fault shows |
| :-- | :--- | :----- | :------------ |
| `1` | CPU | A sample of the W65C02S's instructions and flags: binary and decimal arithmetic, and the 65C02's own (`STZ`, `TSB`/`TRB`, `BRA`, `PHX`, `RMB`/`SMB`, `BBR`/`BBS`, `(zp)`) | `check N` |
| `2` | T U V W registers | Each stores and reads back all 8 bits | the register and its bad bits |
| `3` | shared RAM | Each of the 256 banks (`U` 0-F, IDs `$F0-$FF`) has its own mark; every byte of banks `$F0`, `$F4`, `$F8` and `$FC` (full: of every bank) | Address faults: the lines the chip doesn't see, with their contacts on memory slot 0: A13-A16, the `U` lines (`TU_M0-3`, contacts 29-35), and A17-A20, the bank lines (`RAMB_M0-3`, contacts 24-30).  An A13-A16 fault here but not in the modules (test 6) is U25's `U` side or the `U` register itself (test 2).  These come from the marks, which find the bank lines, and end the test before the byte check that finds A0-A12's faults: run it again once they're fixed (POST's `RAM` line has A0-A12 for four of its banks).  `no mark`: a data fault or no chip (no card in memory slot 0?).  Otherwise a byte fault: `bank UB`, where, the bad bits.  (On a 1.8D board, the chip and its pins: `U29: A18 (pin 1)`, 1.8D's U29; the same A13-A16 line on all four chips is the `U` register's) |
| `4` | RAM bank registers | Each task's `$00` (U16 and U17; on a 1.8D board, 1.8D's IC1 and IC2): set to each bank and read at once; then all 16 tasks set to their own banks first and read afterwards; then lines 4-7 | `at once: task F: D>F` (set to `$FD`, it read bank `$FF`'s mark: a cell that doesn't hold its value); `all set, then read: ...` (right at once, wrong later: writing one register disturbs another).  `skipping banks ...` is information: task 0 alone reads those wrong, so the shared RAM is at fault (test 3) |
| `5` | task RAM | Each task's RAM is its own (a mark in each), then every task's page zero, stack page and `$0200-$7FFF`, tasks 0 to F.  A DS1747 (RAM with a clock in it) can be in U7 in place of the HM628512: its clock is in task F's `$7FF8-$7FFF`, which aren't tested then, and it says `DS1747 in U7 (its clock runs)`.  The test sets that clock to 1 January 2000.  Task 0's page zero and stack are kept in shared bank `$F0` while they're tested: the copy is read back before they're touched, and read back again after they're put back | the task, where, the bad bits; or `task F has task B's mark: U7 A17 (pin 30)`; or `task 0: its copy in shared bank F0 (test 3) at 8105 bits 10` (the shared RAM didn't keep the copy: task 0's page zero and stack aren't tested); or `task 0: page 0 and stack not put back: 01FE (U7, or the shared RAM: test 3)` (they didn't come back right in 8 tries: the test can't go on, and the menu comes back).  (On a 1.8D board the shared bank's chip is named: U25) |
| `6` | RAM modules | Which modules there are; each bank of each has its mark in each task (at `$8000`, and its complement at `$9FFF`); every byte of each module's first bank (full: every bank, in every task) | the bank, the task, where, the bad bits: `bank 20 task B 9FFF bits 80`.  It goes on after a fault, each one after the first on a line of its own, up to 8 (`stopped at 8 faults`): what they have in common is the clue (the same bit: a data line; always `9FFF`: an address line; one task: a T line; one module's banks: that chip; every module on one card: that card or its slot; `M` and the module's number names the contact) |
| `7` | BIOS ROM | A CRC of each 4K page, which the build makes 0, and its number; the fixed page's at `$F000` too (on a 1.8D board, with every page).  On a 2.0A it shows how many pages the chip has: `128 pages`, or 64 or 32 for a smaller one (an '040 that shows 64 has `W6` stuck low) | `page N`, and `(W line n)` if what's there is another page, whole; `fixed page` (on a 1.8D board, `page N (F000-FEFF)`).  It stops at 8 faults |
| `8` | paged ROM | A CRC of each 16K bank in use, in every chip (U31, U32, U34), and the bank lines | `bank NN`, each chip's bad banks followed by its socket: `bank 22 bank 2A (U32)`; `U32: 31 of 32 banks wrong: not this build's prom1.bin, or not seen` if more than half the chip's banks are bad (burn all the paged ROMs from one build; or the chip isn't seated, or its select is bad); `bank line n` |
| `I` | interrupts | No IRQ line active with the devices quiet (a Vera X's VERA too: `vid` leaves its VSYNC on); the vector RAM (all 16 entries, two patterns); `BRK` through entry `V`; the VIA's, the ACIA's (a Rockwell's: a WDC chip's transmitter can't interrupt) and the YM2151's interrupts on their lines, one at a time, then all at once in priority order | `an IRQ line is held active: IRQ on line N`; `vector entry N wrote .. read ..`; the device and `no IRQ` or the line it came on; `unasked: IRQ on line N` |
| `V` | VIA | Timer 1's latches, the shift register and IER read back; the timers counting and their flags | the part |
| `Y` | sound chip | The YM2151's busy flag (set by a write, then clear), and its timers' flags | `always busy (no chip?)`, `never busy`, `timer A`, ... |
| `K` | CPU clock | The VIA's clock against the YM2151's (`SND_CLK`), then the CPU's against the VIA's timer, at both speeds (7.16 MHz, and 3.58 MHz with `W7` set); a slow port's wait (the YM2151's); slot 0's speed, which it shows: 7.16 with J5 fitted, else 3.58.  On a 1.8D board, against the YM2151's (`SND_CLK`): it shows 0.89, 1.79, 3.58 or 7.16 MHz, which must be what the ROM is built for | the part that's wrong and the cycles it took: `full speed`, `slow mode (W7)`, `a slow port's wait`, `the VIA's clock`.  On a 1.8D board, the clock and what it should be, or `not a clock the board has` |
| `S` | serial port | DCD and DSR active; the control and command registers; a programmed reset; a character's time at 9600 baud (on a Rockwell chip; a WDC chip, whose TDRE never clears, is named instead) | the register, or the character's time in cycles |
| `P` | SPI devices | Information: each of devices 0-7 is sent an SD card's reset (CMD0); the SD cards that answer are shown | |
| `C` | I2C bus | SCL and SDA high when released and each low alone when pulled low; then information: the devices that answer, at `$08-$77`.  `$6F` is the time chip, U22, which a 2.0A must have: it's shown running, or stopped (never set) | the lines' levels; `no time chip at 6F (U22)`; `the time chip's oscillator doesn't run (its crystal)` |
| `X` | slot cards | Information: the slot ports (`1A` = slot 1, select A) that don't read as empty | |
| `H` | hold a task (probe) | Not a test, and not in `A`, `F` or `L`: every task's RAM bank register set to `$F0` + the task, then the task you type (0-F) held in `T`, its bank read over and over until a key.  Meanwhile, measure T0-T3 (U16 and U39 pins 21, 23, 24, 25) and `RAMB0-7` (U16 pins 11, 12, 13, 15, 16, 17, 18, 19) with a probe; on a 1.8D board, T0-T3 at 1.8D's IC1-IC4 pins 1, 15, 14, 13 and `RAMB0-7` at IC1 and IC2 (IC1's pins 5, 7, 11 and 9 are `RAMB0-3`, IC2's the same pins `RAMB4-7`) | |
| `M` | probe a RAM module | Not a test, and not in `A`, `F` or `L`: the module you type (0-E), on its card.  Its data lines (bank `$m0`'s first byte written and read back: walking ones and zeros, `$00`, `$FF`, `$55`, `$AA`); its address lines A0-A12, as POST tests them; its bank lines (`RAMB0-3`: banks `$m8`, `$m4`, `$m2` and `$m1` each their own); its task lines (`T0-T3`: tasks 8, 4, 2 and 1 each their own).  Then bank `$m0` read over and over until a key: the module's select (`nBRCm_S`, its chip's ~CE: contact 32, 34, 36 or 38 of its memory slot) stays low, and `nWOE` (contact 22) pulses with each read.  A module that works in one slot but not another is the slot's contacts or joints | each bad line and its memory slot contact: `D3 (contact 10) reads 1`, `A5 (contact 13)`, `RAMB3 (contact 30)` (bank bit 2: [the crossed bits](quirks.md#the-crossed-bank-bits)), `T1 (contact 31)`; or `nothing answers: it reads 80 whatever is written` (no chip drives the data lines, and the bus keeps the address's high byte: the card in its slot, its select, `nWOE` and `nWWE` (contacts 22 and 37), +5 V (1, 40) and GND (2, 20, 39)).  On a 1.8D board the pins are the card headers': J1 pin 18 + m the select, pulsing on every card in the stack it reaches; J2 pins 1-8 the data lines, 12-24 the address lines; J1 pins 9-12 the bank lines, 5-8 the task lines |

The CPU clock and serial tests time things with VIA timer 1, so a bad VIA shows up there too: run the tests in order
when chasing a fault.

---

## When something's wrong

Work from the bottom up: power, then reset and the clock, then the CPU fetching from the BIOS ROM, then the serial
port.  Every step can be checked with a multimeter or a logic probe.

**Nothing on the terminal at all:**

1. **Power**: +5 V at U1 pin 8 (VDD) and pin 21 (VSS, 0 V).
2. **Reset**: U1 pin 40 (RESB) low for a moment at power-up, then high.  If it stays low, U43 or the front panel's
   button (J10 pin 7) is holding it.
3. **The clock**: a square wave at U1 pin 37 (PHI2 in, through R19), 7.16 MHz, or 3.58 MHz (`W7` powers up at random,
   and a slow access stretches a cycle).  None: check Y1 (its output, pin 5, 14.318 MHz), U29, programmed with
   `CLK.jed` and in its own socket (pin 23 PHI2, 22 `VIA_PHI2` at a steady 7.16 MHz, 21 `IO_PHI2` at 3.58, 20 PHI1, 19
   `SND_CLK`), U11 (pin 3), R19 and R23-R27.  Y2's output (pin 5, 1.8432 MHz) is the ACIA's alone.  (On a 1.8D board:
   J7 fitted, one jumper only; the crystal Y1 and 1.8D's U39, whose pin 2 oscillates, U40 and R22-R27.)
4. **RDY** (U1 pin 2) high (on a 1.8C board, only with its J4 fitted), and **BE** (pin 36) high.
5. **The CPU running**: SYNC (U1 pin 7) pulses.  If it doesn't, or the address lines don't change, the CPU isn't
   fetching: check the BIOS ROM (U6's orientation, that it's programmed, its OE at pin 24 pulsing), U27 (U6's A12-A18:
   all low while the CPU is in `$F000-$FFFF`), the address and data buffers (U18, U20, U44), U47 (R/W at its pin 18
   following the CPU's, U1 pin 34), and the decoding: U8 and U9.  Each GAL must be programmed with its own fuse map and
   be in its own socket.  (On a 1.8D board: 1.8D's U58-U61, and U6's CE at pin 22.)
6. **The serial port**: the terminal's settings (9600 8N1), the cable (straight-through, not null-modem), **J4 on
   1-2** (on a 1.8D board, J30) with a cable that carries pin 7 (or 2-3 for a three-wire cable; a 1.8C board has no
   such jumper, and always needs pin 7), the MAX232's
   capacitors (C4, C7-C10: check their polarity, if they're electrolytics) and its ±8 V or so at pins 2 and 6.  Probe
   U3 pin 10 (TxD) for activity, and its clocks: `SER_CLK` at pin 6 (1.8432 MHz, from Y2 through R25), and `IO_PHI2`
   at pin 27 (3.58 MHz).

**Garbled characters**: the terminal's rate isn't 9600, or `SER_CLK` isn't Y2's 1.8432 MHz (a 1.8432 MHz can in Y1's
place, or Y1's in Y2's: they look alike).  At other rates than 9600, set both ends.  (On a 1.8D board: or the CPU clock
isn't the ROM's, J7 for the standard images.)

**POST reports faults**: [POST](#post-the-power-on-self-test) says which chip and pin; reseat the chip, check its
socket's solder joints, swap it with a known-good one of the same kind.  A fault on a memory card: take it out and
put it back, try it in another slot (memory slot 0 for the shared RAM), and look over the slot's joints; the card's
own chips are the maker's.  (On a 1.8D board, an SOP shared RAM chip: reflow its pins.)

**It stops after POST**, or a driver doesn't start: run the [hardware test](#the-hardware-test) (`T` at reset), `A` for
all the tests.  An IRQ line held active (test `I` names it) stops the system as soon as interrupts go on: it's usually a device
that isn't reset or a slot card.  Take the cards out and try again.

**A memory card isn't found** (its modules are missing from the hardware test's `RAM modules` line, or `RAM modules:`
counts too few: three for the card in memory slot 0, four for each other): first, is it the right way round, and all
the way in?  Then in the hardware test type `M` and one of its module numbers, and it names each of the module's lines
that's wrong, with its contact.  The same lines wrong on every module of the card are its contacts, or the slot's
joints: try the card in another memory slot.  One module's alone are that chip.  With no card in memory slot 0, or a bad
one, there's no shared RAM (POST's `SH:` shows `X`), and the system can't start.

On a 1.8D board, a card that works alone but not stacked on another has a pin that doesn't pass through the stacking
headers: with `M` reading its bank, probe its select (J1 pin 18 + the module) on each card, and check the 56 pins'
continuity from the main board's J1/J2 to the top card's.  Each card's jumper must select only its own module(s):
if `M` finds many lines wrong on a card that was good alone, two cards are answering the one select.

**No sound**: the YM2151's test (`Y`) passes but nothing comes out: check U41, U42, IC1 (±12 V at their supply pins),
and the jack's wiring.  `Y` says `always busy`: U38 isn't there or isn't seen (its CS from port 4).

**No SD card** (`ls /sd/0` fails): the hardware test's `P` shows which devices answer.  Check the module's power (+5 V
on its header's pin 5: none on any header, and F2 has tripped, or isn't fitted) and that it has a 3.3 V regulator and
level shifter, and that the card is formatted ([storage](../04-drivers/storage.md) says how to make a card).  The
clock and data reach the headers from U47 (the clock from pin 23 through R16, the data from pin 22 through R17).

**Intermittent faults**: the hardware test's `L` runs the tests until a key, with a count of passes and failures.
Warm the board (a hair dryer) or tap chips while it runs, to find a bad joint.
