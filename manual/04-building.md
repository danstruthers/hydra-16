# Chapter 4. Building the Hydra, Step by Step

This is the chapter where your Hydra comes to life. You'll fit the parts in a careful order and test the board
before any chips go in. Then you'll program the ROM chips and the GALs, put the chips in their sockets, plug in the
memory card, and connect the power. Read the whole chapter once before you start, then come back and follow it step
by step.

> **IN THIS CHAPTER:** You'll solder the main board in six steps, inspect it, and test its power. You'll program the
> ROM chips and the GALs, fit the chips and the battery, set the jumpers, plug in the memory card, and wire the
> power. **You need:** all of Chapter 3, the kit and the tools, and fifteen to twenty hours, a little at a time.

> **CAUTION:** Never solder, insert chips, or change jumpers while the power supply is plugged in. Unplug it first,
> every time.

> **NOTE:** This chapter builds the board's revision **2.0A**, which is printed on the board beside the designer's
> name. If yours says **1.8D**, the earlier revision, most of the work is the same, but its parts and their numbers
> differ, so follow the references printed on your board and the lists in Appendix I.5. A 1.8D board has four
> surface-mount shared RAM chips, U25, U27, U28 and U29, to solder first (they often come already soldered); a
> crystal (either way round) with two 33 pF capacitors, C47 and C48, in place of the oscillators; no fuses, no
> battery and no time chip; no GALs to program, but more chips and sockets, among them eight 74LS219s, IC1 to IC8;
> four clock jumpers, J5 to J8 (section 4.6); pin sockets J1 and J2 for its memory cards, in place of the memory
> slots (section 4.7); its CTS jumper is J30, not J4; and it has one more header, J29, *Audio In*, which gets no
> jumper. Its slots' pin 9 is −5 V, where 2.0A has +3.3 V.
>
> If yours says **1.8C**, the revision before that, follow the notes for a 1.8D board, and read Appendix I.6 too: its
> jumper J4 has a different job.

## 4.1 Getting ready

**Work in order.** The steps go from the lowest parts, the ones that sit closest to the board, to the tallest. A
tall part fitted first gets in the way of the iron when you solder the small parts around it. And when you turn the
board over to solder, it rests on the parts already fitted. With only short parts in, it lies nearly flat.

**Hold parts in place.** When you turn the board over to solder, parts can fall out. Bend their leads outward a
little on the back of the board, or hold them with a piece of masking tape. Or press the board face-down onto a
piece of foam, so the parts are held against it.

**Solder one pin, then check.** Anything with many pins, like a socket, a header or a connector, needs care. Solder
**one** pin at a corner first. Then look at the part from the side. Is it flat on the board, and straight? If not,
melt that one joint and push the part into place. Only when it's right, solder the opposite corner, and then all
the rest.

**Tick them off.** Appendix I has a complete parts list with a box beside each part, and the *Student Companion*'s
build log has a box for every step. Tick each box as you fit the part. It's the best way to make sure nothing is
forgotten.

**Check the kit.** Before you start, sort the parts into groups: resistors, ceramic capacitors, electrolytic
capacitors, sockets, chips and connectors. Check them against the parts list. Leave the chips in their anti-static
foam until section 4.5.

## 4.2 Soldering the main board

Each step below has a drawing of the board with the step's parts coloured, so you can find their places. Every
part's place is also marked on the board itself, with its reference, like **R22**, printed beside it.

### Step 1: The resistors and resistor networks

<figure>
<img src="figures/build-1.svg" alt="The board, with the resistors coloured">
<figcaption>Figure 4-1. Step 1: the resistors (red) and resistor networks (orange).</figcaption>
</figure>

Bend each resistor's leads at right angles, close to its body, so it fits its two holes. Push it down flat against
the board. Resistors can go either way round, but it's neat to point all their colour bands the same way.

| Value | Code | Parts |
|---|---|---|
| 22 Ω | 220 | R19, R23, R24, R25, R26, R27 |
| 33 Ω | 330 | R8, R9, R16, R17 |
| 100 Ω | 101 | R3, R6 |
| 330 Ω | 331 | R14 |
| 470 Ω | 471 | R2 |
| 3.3 kΩ | 332 | R22 |
| 10 kΩ | 103 | R4, R5, R7, R10, R11, R12, R13, R18, R20, R21, R28, R29, R30, R31 |
| 47 kΩ | 473 | R15 |
| 0 Ω | 0 | R1 |

Then fit the five **resistor networks**. The dotted end of each one is its *common pin*, and it goes in the
**square pad**:

| Value | Code | Parts |
|---|---|---|
| 3.3 kΩ | 332 | RN1, RN2, RN3 |
| 10 kΩ | 103 | RN4, RN5 |

### Step 2: The ceramic capacitors

<figure>
<img src="figures/build-2.svg" alt="The board, with the ceramic capacitors coloured">
<figcaption>Figure 4-2. Step 2: the ceramic capacitors.</figcaption>
</figure>

There are 82 small ceramic capacitors, and they can go either way round. Most are 104s (0.1 µF), one beside each
chip. Push each one down as far as its leads allow.

| Value | Code | Parts |
|---|---|---|
| 5.6 pF | 5R6 | C100, C101 |
| 47 pF | 470 | C76 |
| 470 pF | 471 | C77, C78 |
| 3.3 nF | 332 | C50, C52 |
| 10 nF | 103 | C81 |
| 100 nF | 104 | C1 to C3, C5, C6, C11 to C16, C23 to C48, C57, C58, C60 to C64, C66 to C71, C73, C74, C82 to C94, C96, C98, C99 (68 in all) |
| 1 µF | 105 | C4, C7, C8, C9, C10 |
| 4.7 µF | 475 | C49 |

C100 and C101, the two tiny 5.6 pF capacitors, sit on either side of the crystal Y3, which goes in at step 4.

> **NOTE:** The numbers missing from this list, such as C17 to C22, are the electrolytic capacitors, which go in at
> step 5.

### Step 3: The chip sockets

<figure>
<img src="figures/build-3.svg" alt="The board, with the chip sockets coloured">
<figcaption>Figure 4-3. Step 3: the chip sockets.</figcaption>
</figure>

Now the sockets. **Match each socket's notch to the notch on the board's outline.** The socket itself doesn't care
which way it goes in, but later its notch tells you which way the chip goes. Solder two opposite corner pins first,
check that the socket is flat on the board, then solder the rest.

| Socket | How many | Places |
|---|---|---|
| 8 pins | 2 | U22, IC1 |
| 14 pins | 2 | U11, U42 |
| 16 pins | 8 | U4, U5, U24, U25, U26, U41, U45, J28 |
| 20 pins | 7 | U17, U18, U20, U21, U28, U40, U44 |
| 24 pins | 10 | U8, U9, U10, U12, U13, U14, U15, U27, U29, U47 |
| 24 pins (wide) | 3 | U19, U23, U38 |
| 28 pins | 3 | U16, U39, U46 |
| 28 pins (wide) | 1 | U3 |
| 32 pins (wide) | 9 | U7, U30 to U37 |
| 40 pins (wide) | 2 | U1, U2 |
| PLCC 32 (square) | 1 | U6 |

The **wide** sockets have their two rows of pins 15.24 mm (0.6 inch) apart. The others have them 7.62 mm (0.3 inch)
apart. The 24-pin and 28-pin sockets come in both widths, so check each one against its outline on the board before
you solder it.

The square **PLCC socket** for U6 has a bevelled corner. Match it to the bevelled corner of U6's outline.

### Step 4: The oscillators, the crystal, the reset chip, and the headers

<figure>
<img src="figures/build-4.svg" alt="The board, with the oscillators, crystal, reset chip, pin headers and sockets coloured">
<figcaption>Figure 4-4. Step 4: the oscillators, the crystal and the reset chip (purple), the pin headers (blue), and the pin sockets (orange).</figcaption>
</figure>

* **Y1** and **Y2** are the two oscillators. Y1 is marked 14.31818 MHz. Y2, the serial port's, is marked 1.8432 MHz.
  They look alike, so read each can's marking, and put it in its own place. **Each goes one way round.** Its sharp
  corner, pin 1, goes to the square corner of its outline (section 3.4). Push it down flat, and solder it quickly,
  without heating its can.
* **Y3** is the 32.768 kHz crystal for the time chip, a tiny metal tube with two thin legs. It goes either way
  round. Bend its legs at right angles, close to its body, so it lies flat on its outline, between C100 and C101.
  Solder it quickly, because its legs are thin and it doesn't like too much heat.
* **U43** is the DS1813 reset chip. Its **flat side** matches the flat side of its outline.
* **The pin headers** are J4 (the serial port's CTS, 3 pins), J5 (*slot 0 fast*, 2 pins), J8 (the switch header,
  2 rows of 8), J9 (2 pins), J10 (the front panel, 2 rows of 6) and J27 (the I/O header, 2 rows of 6). Solder one
  pin of each, check that it stands straight up, then solder the rest.
* **The pin sockets** are J18 to J25, for the SPI devices. They have 6 holes each.

### Step 5: The electrolytic capacitors and the fuses

<figure>
<img src="figures/build-5.svg" alt="The board, with the electrolytic capacitors and the fuses coloured">
<figcaption>Figure 4-5. Step 5: the electrolytic capacitors (red) and the fuses (blue).</figcaption>
</figure>

**The capacitors must go the right way round.** The longer leg is plus (+), and the stripe on the side marks minus
(−). Match the plus leg to the **+** on the board.

| Value | Code | Parts | Polarity |
|---|---|---|---|
| 10 µF | 106 | C21, C22, C75 | Yes |
| 22 µF | 226 | C79, C80 | Yes |
| 47 µF | 476 | C17, C18, C19, C20, C72, C95, C97 | Yes |
| 100 µF | 107 | C51, C53, C54, C55, C56 | Yes |
| 220 µF non-polarized | 227 NP | C59, C65 | No: either way |

Check every one twice before you solder it.

Then the three **fuses**. They go either way round, but each is a different size of fuse: read the type printed on
each one, and put it in its own place.

| Type | Parts | What it protects |
|---|---|---|
| MF-RHT200 | F1 | The slots' +3.3 V |
| MF-RHT070 | F2 | The +5 V that leaves the board: the SPI headers, the I/O header and the front panel |
| MF-RHT050 | F3 | The slots' +12 V |

### Step 6: The big connectors, the memory slots and the battery holder

<figure>
<img src="figures/build-6.svg" alt="The board, with the connectors, the memory slots and the battery holder coloured">
<figcaption>Figure 4-6. Step 6: the connectors (brown), the memory slots (blue) and the battery holder (red).</figcaption>
</figure>

Last come the tallest parts:

* **J1, J2, J6 and J7** are the four **memory slots**, at the board's left edge, where the memory cards plug in. The
  board names them *M Slot 0* to *M Slot 3*. This book calls them **memory slot 0** to **memory slot 3**, so you
  never mix them up with the expansion slots. Memory slot 0 is J1, the one nearest the chips. Each slot has 40 pins.
  Before you fit them, find each slot's contact 1, the square pad, and mark that side of the slot on the board with
  a pen. It tells you later which way round a memory card goes. Solder the two end pins first and check that the
  slot is flat and straight, then solder the rest.
* **J3** is the 9-pin serial connector. Solder its two big mounting lugs as well as its nine pins.
* **J26** is the audio jack.
* **J12 to J17** are the six expansion slots. Each has 62 pins. Solder the two end pins first and check that the
  slot is flat and straight, then solder the rest. Take your time: with the memory slots, that's 532 joints!
* **J11** is the 24-pin ATX power connector. Match its latch to the outline printed on the board. These pins carry
  the most current on the board, so make sure each joint is full and shiny.
* **BT1** is the holder for the time chip's battery. Match it to its outline on the board. Leave the battery out for
  now. It goes in with the chips (section 4.5).

### Step 7: Inspect and clean

Now go over the whole back of the board with a magnifier, slowly, row by row. Look for joints you forgot, bridges
between neighbouring pins, and dull or lumpy joints. Fix anything you find. Then clean the flux off with isopropyl
alcohol and let the board dry.

## 4.3 The first power test

Before any chips go in, test the power. If something is wrong, a test now protects your chips.

**Check for short circuits.** Set your multimeter to measure resistance, in ohms. Touch one probe to pin 8 of the U1
socket, which is the processor's +5 V pin. Touch the other to pin 21, its ground pin. You should read *more* than
about 100 ohms. The reading may slowly climb as the capacitors charge from the meter. A reading close to zero means
a short circuit between +5 V and ground. Before you go on, look for a solder bridge, or an electrolytic capacitor in
backwards.

**Connect the power supply and a switch.** Section 4.8 shows how. Turn to it now, plug the ATX power supply into
J11, connect a power switch to J10, and come back here.

**Measure the voltages.** Switch on, and set the multimeter to DC volts. Hold the black probe on pin 21 of the U1
socket, which is ground. Then touch the red probe to each of these socket pins in turn:

| Red probe on | Measures | Should read |
|---|---|---|
| U1 socket, pin 8 | +5 V, for the chips | +4.75 to +5.25 V |
| U42 socket, pin 4 | +12 V, for the sound circuit | about +12 V |
| U42 socket, pin 11 | −12 V, for the sound circuit | about −12 V |

If you've wired up the power light (section 4.8), it lights.

Switch off again. If anything got hot or smelled of burning, or a voltage was missing, find the problem before you
go on. Appendix I and Chapter 5's troubleshooting section can help.

## 4.4 Programming the ROM chips and the GALs

HydraOS lives in four flash ROM chips, and the board's own logic in six GALs. If your kit's ROM chips and GALs
came already programmed (they should have labels on them), skip to section 4.5. The game on HydraOS's SD card has a
fifth ROM chip of its own, the **game ROM chip**.

To program the chips yourself, you need a **programmer** that connects to your PC by USB, and its software. It must
support SST39SF chips and the ATF22V10C. The XGecu TL866II Plus and the T48 both do. For the PLCC chip you'll also
need the programmer's **PLCC-32 adapter**.

### The ROM chips

The files are in the HydraOS folder `hydra-os/bin` (see Chapter 2):

| File | Chip type | Goes in | What it holds |
|---|---|---|---|
| `bios_rockwell.bin` or `bios_wdc.bin` | SST39SF040 (512K, PLCC-32) | **U6** | The kernel, the heart of HydraOS. Use the one for your serial chip (below) |
| `prom0.bin` | SST39SF040 (512K, DIP-32) | **U31** | The paged ROM, part 1 |
| `prom1.bin` | SST39SF040 (512K, DIP-32) | **U32** | The paged ROM, part 2 |
| `prom2.bin` | SST39SF040 (512K, DIP-32) | **U34** | The paged ROM, part 3 |
| `gamerom.bin` | SST39SF040 (512K, DIP-32) | **U36** | The game ROM chip: the game's own code |

Together, the first three paged ROM chips hold the drivers, the shells, the languages and the ROM disk's files. The
game ROM chip holds only the game's code. The game in `/sd/0/games` needs it, and nothing else does.

> **CAUTION:** Look at the serial chip, U3, before you program U6. The parts list's serial chip is WDC's
> **W65C51N**. That chip has a fault in the way it reports that it's ready to send, and the kernel must work around
> it. For a W65C51N, program `bios_wdc.bin`. The Hydra was first designed for Rockwell's **R65C51**, which Rockwell
> stopped making long ago. If your U3 is one of those, program `bios_rockwell.bin`.
>
> Only U6 depends on the serial chip. The paged ROM chips are the same for both. With the wrong kernel ROM, the
> Hydra starts, but its serial port sends nothing, or sends nonsense. If you change the serial chip later, reprogram
> U6 alone.

> **CAUTION:** A 1.8C or 1.8D board needs its own kernel ROM: `bios18_wdc.bin` for a W65C51N, or
> `bios18_rockwell.bin` for an R65C51. Its U6 is an SST39SF010A (128K). It won't start with a 2.0A board's file, and
> a 2.0A board won't start with its file. The paged ROM files are the same for every board.

For each chip:

1. In the programmer's software, choose the chip type, for example *SST39SF040*.
2. Load the file.
3. Put the chip in the programmer, with pin 1 where the programmer's picture shows it. The PLCC chip goes in its
   adapter.
4. **Program** the chip, with *Verify* turned on. The software erases it, writes it, and reads it back to check.
5. Put a **label** on the chip with its file's name and its place, for example "prom1 → U32".

> **NOTE:** When the game changes, program the game ROM chip again, with the new `gamerom.bin`. The other chips stay
> as they are. If the chip doesn't match the game on the SD card, the game says so as it starts, and stops. With no
> game ROM chip at all, HydraOS works just the same. Only the game won't start.

> **NOTE:** The other four paged ROM sockets, U30, U33, U35 and U37, stay empty. They are there for HydraOS to grow
> into. The board can hold up to 4 MB of ROM.

> **CAUTION:** If you're putting a newer HydraOS into a Hydra that already works, program its four ROM chips again.
> Do the game ROM chip too, if you have one. Then write the new sample card, `sdcard.img` from the same folder, to
> the SD card (section 2.6). HydraOS may refuse to run the programs on an older card, and say `not a program`.
> Writing the card erases it, so copy your own files off it first.

> **TIP:** A smaller chip works in U6 too: an SST39SF010A (128K) or an SST39SF020A (256K), in the same PLCC package.
> The kernel fills only the start of its 512K file. So program as much of the file as the chip holds, from its
> beginning. Your programmer's software may warn that the file is bigger than the chip.

### The GALs

The six GALs, U8, U9, U10, U27, U29 and U47, are ATF22V10C chips. A GAL comes blank. Its file, called a **fuse
map**, sets thousands of tiny switches inside it, which wire up its gates into the logic that its place needs. Each
place has its own file. The files are in the `board/gal` folder of the Hydra's files (section 2.3):

| File | Chip type | Goes in | What it does |
|---|---|---|---|
| `DECA.jed` | ATF22V10C-7 (DIP-24) | **U8** | The address decoder, part 1: which chip answers each address |
| `DECB.jed` | ATF22V10C-7 (DIP-24) | **U9** | The address decoder, part 2: the registers, the kernel ROM and the vector RAM |
| `IRQ.jed` | ATF22V10C (DIP-24) | **U10** | The interrupts' priority encoder |
| `MEM.jed` | ATF22V10C-7 (DIP-24) | **U27** | The kernel ROM's pages, and the memory slots' reads and writes |
| `CLK.jed` | ATF22V10C-7 (DIP-24) | **U29** | The clocks: the processor's, the VIA's and the serial chip's |
| `SPI.jed` | ATF22V10C (DIP-24) | **U47** | The SPI bus's glue, and the processor's read/write line |

Program each one the same way as a ROM chip. Choose the chip type *ATF22V10C*, load its `.jed` file, and program it
with *Verify* turned on. Label it straight away, for example "DECA → U8". Once programmed, the six look exactly
alike, and only their labels tell them apart.

> **CAUTION:** U8, U9, U27 and U29 must be the fast kind, marked **ATF22V10C-7**. The "-7" says how quickly the chip
> answers. A slower one there can make the memory or the clocks fail. Appendix I's parts list has six -7s, one part
> for all six places. So any of your GALs can go in any place, as long as it's programmed with that place's file. A
> GAL with the wrong file, or a blank one, keeps the Hydra from starting.

## 4.5 Putting in the chips

> **CAUTION:** Put on your anti-static wrist strap. And check twice that the power supply is unplugged.

A chip's legs are made a little wider apart than its socket, so that they grip it firmly. Straighten them before you
put the chip in. Hold the chip by its ends, rest one whole row of legs flat on the table, and gently roll the chip
until the legs are straight up and down. Do the other side the same way. Then:

1. Turn the chip so **its notch matches the socket's notch**.
2. Line up all its legs with the socket's holes, and check that none are folded under.
3. Press it straight down, firmly, with your thumb on the middle of the chip.
4. Look at all the legs from the side. Each one should be in its hole, with none bent outward or under.

Put each chip in the socket with its reference:

| Chip | Places |
|---|---|
| W65C02S (processor) | U1 |
| W65C22N (VIA) | U2 |
| W65C51N, or an R65C51 (ACIA, serial) | U3 |
| MAX232 (serial levels) | U5 |
| SST39SF040, programmed with the kernel ROM for U3's chip: `bios_wdc.bin` or `bios_rockwell.bin` | U6 |
| HM628512 (task RAM) | U7 |
| ATF22V10C (GAL), programmed with `DECA.jed`, `DECB.jed`, `IRQ.jed`, `MEM.jed`, `CLK.jed`, `SPI.jed` | U8, U9, U10, U27, U29, U47 |
| CY7C199C (the bank registers and the vector RAM) | U16, U39, U46 |
| SST39SF040, programmed with `prom0.bin`, `prom1.bin`, `prom2.bin` | U31, U32, U34 |
| SST39SF040, programmed with `gamerom.bin` (the game ROM chip) | U36 |
| YM2151 (sound) | U38 |
| YM3012 (sound converter) | U41 |
| TL074 (op-amps) | U42 |
| NJM4556A (headphone amplifier) | IC1 |
| SP720 (protection for the I/O header) | J28 |
| 74F138 | U4, U24 |
| 74ACT08 | U11 |
| 74F543 | U12, U13, U14, U15 |
| MCP7940N (the time chip) | U22 |
| 74ACT541 | U17, U28, U40 |
| 74F541 | U18, U21, U44 |
| 74LS154 | U19, U23 |
| 74ACT245 | U20 |
| 74ACT157 | U25 |
| 74F139 | U26 |
| 74F157 | U45 |

That's 44 chips in 48 sockets, with the game ROM chip. The four paged ROM sockets U30, U33, U35 and U37 stay empty
(section 4.4).

> **NOTE:** U3, the serial chip, can be WDC's **W65C51N** or a Rockwell **R65C51**, as long as U6 was programmed
> with the kernel ROM for it (section 4.4). U2, the VIA, must be WDC's **W65C22N**, which is fast enough for the
> clock it runs on. On a 1.8D board, Rockwell's **R65C22** works too, with no change to HydraOS.

> **CAUTION:** Read each chip's markings carefully: some chips look alike. A 74F08 isn't a 74ACT08, a 74F541 isn't
> a 74ACT541, a 74F157 isn't a 74ACT157, and a 74LS139 isn't a 74F139, even though they have the same number of
> pins. The letters between the "74" and the number tell you the chip's *family*, and the Hydra needs exactly the
> families in this table. And check each GAL's label: U8, U9, U10, U27, U29 and U47 each need their own file.

**The battery.** U22, the **time chip**, keeps the date and time. It counts the beats of its own crystal, Y3. While
the Hydra is switched off, it runs from a coin-shaped battery, a **CR2032**, in the holder BT1. The battery's **+**
side is the side with the writing. Slide the battery into the holder with that side facing up, away from the board.
A CR2032 keeps the clock going for years.

> **NOTE:** On a 1.8D board there's no time chip or battery holder, so the Hydra's clock starts at midnight on
> January 1, 2000 every time you switch on.

## 4.6 Setting the jumpers

A **jumper** is a tiny plastic cap with a metal clip inside. Pushed onto two pins of a header, it connects them.

**The processor's speed** needs no jumper. The processor runs at 7.16 MHz. HydraOS can slow it to half that,
3.58 MHz, whenever a program needs it. That's the speed of the earlier boards. The GAL U29 makes the processor's
clock, and the VIA's and the serial chip's, from Y1's beat.

**J5, slot 0 fast.** Fit a jumper on **J5** (the normal setting). Then a card in expansion slot 0, such as the Vera X,
works at the processor's full speed, 7.16 MHz. The Vera X is made for a bus as fast as that. The other slots always
work at 3.58 MHz. If you ever have a card in slot 0 that can't keep up, take the jumper off, and slot 0 works at
3.58 MHz too.

> **NOTE:** On a 1.8D board, four **clock jumpers**, J5 to J8, choose the processor's speed. Fit **one** jumper, on
> **J7**, for the normal speed, 3.58 MHz. J5 (0.89 MHz) and J6 (1.79 MHz) are for testing, and the clock and the
> serial port then run slow (section 5.7). J8's 7.16 MHz is too fast for that board's memory chips and bank
> registers, and the self test then fails nearly every RAM test. Never fit two clock jumpers, because they would
> connect two different clocks together. A 1.8C board has the same four.

**J4, the serial port's CTS.** Fit a jumper on pins **1 and 2** (the normal setting). If your serial cable has only
three wires (send, receive and ground), move the jumper to pins 2 and 3. (With no jumper at all, a resistor holds CTS
on, as pins 2 and 3 do.)

> **NOTE:** On a 1.8D board, this jumper is J30. A 1.8C board has no CTS jumper, so its cable must have the CTS wire (pin
> 7). It does have a J4, with two pins, for something else: it keeps the processor's *RDY* ("ready") line on. **Fit a
> jumper on it**, or the processor may never start.

**J9: no jumper.** J9 brings out two spare outputs of the sound chip, called CT1 and CT2, for your own experiments.
Never put a jumper on it.

**J8, the switch header: no jumpers.** Its two rows of eight pins make eight switches that a program can read, at
address $FFF4 (the **switch register**). A jumper across a pair of pins (pins 1 and 2, 3 and 4, and so on) turns a
switch on, and an empty pair is off. HydraOS needs none of them set, so leave J8 empty. You can wire real switches
to it later, for your own programs.

## 4.7 The memory card

The **memory card** is a small board that plugs into a memory slot, and holds the Hydra's RAM: four RAM chips, of
2 MB each. Its chips are tiny surface-mount parts, much too small to solder by hand, so you buy the card
**ready-made**, with its chips already fitted (section 3.8 says where from). There's nothing to solder, and nothing
to set.

<figure>
<img src="figures/memmodule.svg" alt="The memory card, front and back: two RAM chips on each side, and the gold contacts along its bottom edge">
<figcaption>Figure 4-7. The memory card, front and back.</figcaption>
</figure>

The Hydra needs one card, in **memory slot 0** (J1). Its first chip is the **shared RAM**, 2 MB that all the tasks
share. Its other three chips are **RAM modules** 0, 1 and 2. A RAM module is 2 MB, and gives each of the Hydra's
sixteen tasks 128K more memory of its own. So one card gives each task 384K.

**More cards** add more memory. Memory slots 1, 2 and 3 each take another card, and each card adds four modules:

| Memory slot | Part | Its card's chips |
|---|---|---|
| 0 (always needed) | J1 | The shared RAM, and modules 0 to 2 |
| 1 | J2 | Modules 3 to 6 |
| 2 | J6 | Modules 7 to 10 |
| 3 | J7 | Modules 11 to 14 |

The cards are all alike. The slot tells each chip its module number. With all four cards, the Hydra has 15 modules,
which is 1,920K for each task.

### Plugging in the card

With the power off, hold the card over memory slot 0, J1, with its gold contacts down. **Only one way round is
right.** The card's back is the side with U3 and U4 and the odd-numbered contacts. It faces the side of the slot
where the slot's contact 1 is (Figure 4-7, and step 6 of section 4.2). A card turned the wrong way round doesn't
work, and its chips could be damaged. Push the card straight down, evenly, until it's fully seated. More cards go in
memory slots 1 to 3 the same way.

When the Hydra starts, it tests every module it finds, and counts them. With one card, it prints:

```text
RAM modules: 03
```

The count is in hex (section 1.6), so with two cards it prints `07`, and with all four, `0F`.

> **NOTE:** On a 1.8D board, the shared RAM is four chips on the main board, and the RAM modules are on **memory
> daughter cards**, which plug into its pin sockets J1 and J2 and stack one on another. A through-hole card has one
> module, four 512K chips in sockets; a surface-mount card has two. Each module's number, from 0 to 14, is set by a
> jumper on its card, and every module needs a different one. The design documents' page about the cards that plug
> into the board, `docs/02-hardware/cards.md`, shows how to build and set them. With one module, a 1.8D board
> prints `RAM modules: 01`.

## 4.8 Power, switch, reset and light

### The power supply

The Hydra uses a standard **ATX power supply**, the kind found in desktop PCs. Plug its 24-pin connector into
**J11**. A supply with a "20+4" connector works too, if you keep its two parts together. The Hydra uses the
supply's +5 V for everything. It uses the +12 V and −12 V for the sound circuit and the expansion slots. The +3.3 V
is for the slots alone, on pin 9 of each slot.

An ATX supply doesn't turn on just because it's plugged into the wall. Its **PS_ON** wire must be connected to
ground. On the Hydra, that wire comes to the front-panel header, J10.

### The front-panel header, J10

J10 has two rows of six pins. Pin 1 has a square pad. The odd-numbered pins are in one row, and the even-numbered
pins are in the other:

| Pins | What to connect |
|---|---|
| **11 and 9** | **Power switch.** A switch that *stays on*, such as a toggle or latching switch, between pins 11 and 9 turns the supply on and off. |
| **7 and 5** | **Reset button.** A push button between pins 7 and 5 resets the Hydra. |
| **12 (+) and 10 (−)** | **Power light.** An LED, with its longer leg (+) to pin 12 and its shorter leg (−) to pin 10. Its resistor is already on the board. |
| 8 | +5 V, for your own front-panel gadgets, through the fuse F2 |
| 5, 6, 9, 10 | Ground |
| 1, 2, 3, 4 | Not used |

> **NOTE:** Use a switch that stays in place, not a push button. A PC's push button only "taps" its motherboard,
> and the motherboard remembers whether the power should be on. The Hydra needs the switch to *stay* closed for as
> long as it's on. If you have no switch yet, a jumper across pins 11 and 9 works too. Then use the switch on the
> back of the power supply.

> **CAUTION:** An ATX power supply has dangerous voltages inside. Never open its case.

> **CAUTION:** A card made for the 1.8D board that uses its slots' −5 V (pin 9) mustn't go in a 2.0A board's slot,
> which has +3.3 V on that pin.

### In a case

The board's mounting holes are in the places of an ATX motherboard's, so it can sit on the standoffs (the little
pillars) of a PC case made for one, but for one place: there's no hole by J11, where the words NO CASE STANDOFF
UNDER J11 are printed on the board. If the case has a standoff there, unscrew it and leave it out, or it presses on
the back of the board.

## 4.9 Ready to go

Before you switch on for the first time, check:

* Every chip is in the right socket, the right way round, with no legs bent.
* The ROM chips are programmed and in U6, U31, U32, U34 and U36.
* The GALs are programmed, each with its own file, and in U8, U9, U10, U27, U29 and U47.
* The battery is in BT1, its + side up.
* The J5 jumper is fitted, the J4 jumper is on pins 1 and 2, and J8 is empty.
* The memory card is in memory slot 0, the right way round and pushed fully down.
* The power supply is plugged into J11, and the power switch into J10.

**The SD card reader.** If you have an SD card module, this is the time to connect it. It takes six wires, to the
SPI header J18. Section 14.2 has the wiring, and shows how to get a new card ready. You can start with HydraOS's
sample card, with its example programs, songs and pages. To do that, first use your PC to write the card's image,
`hydra-os/bin/sdcard.img`, onto a card (section 2.6).

Now turn to Chapter 5, connect the Hydra to your PC, and switch it on!
