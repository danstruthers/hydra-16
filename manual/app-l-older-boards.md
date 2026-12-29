# Appendix L. The 1.8C and 1.8D Boards

The rest of this book is about revision **2.0A** of the board. Two earlier revisions, 1.8C and 1.8D, run the same
HydraOS, and nearly everything in the book is true of them too. This appendix has everything that isn't. If your board
is a 2.0A, you don't need any of it.

The revision is printed on the board, beside the designer's name. A 1.8C and a 1.8D are almost the same board, so
**what this appendix says about a 1.8D board is true of a 1.8C too**, except where it says otherwise. Section L.6 lists
what's different on a 1.8C.

> **CAUTION:** Two things don't move between a 2.0A board and an older one. Each needs its own kernel ROM (section L.3).
> And an expansion card made for an older board may use −5 V from pin 9 of its slot. A 2.0A has +3.3 V on that pin, so
> such a card mustn't go in it.

## L.1 What's different, at a glance

| | A 2.0A board | A 1.8D board |
|---|---|---|
| The processor's speed | 7.16 MHz, or 3.58 in slow mode | 3.58 MHz, always |
| Time chip and battery | Yes | No |
| Shared RAM | On the memory card in memory slot 0 | Four chips on the main board |
| RAM modules | On memory cards, in memory slots | On memory daughter cards, stacked on J1 and J2 |
| The kernel ROM, U6 | An SST39SF040, with `bios_wdc.bin` or `bios_rockwell.bin` | An SST39SF010A, with `bios18_wdc.bin` or `bios18_rockwell.bin` |
| GALs to program | Six | None |
| Fuses | Three | None |
| The serial port's CTS jumper | J4 | J30 |
| Clock jumpers | None. J5 is for slot 0 | J5 to J8: fit one, on J7 |
| Switch header | J8 | None |
| Audio In header | None | J29 |
| An expansion slot's pin 9 | +3.3 V | −5 V |
| Main board parts and joints | 220 parts, 2,133 joints | 216 parts, 2,234 joints |

## L.2 Using HydraOS on a 1.8D board

You can follow Parts Two to Five just as they are. A few answers will be different from the book's.

**Speed.** The processor runs at 3.58 MHz all the time, which is a 2.0A's slow mode. So programs take about twice as
long as the times in this book. That goes for the races in section 25.6, for example. A page of the grid whose program
is the first to use hylang takes about twice as long to start, too.

You can still set a speed, in rc, HyForth, hylang and HyBASIC, but it changes nothing. The answer is always `slow`:

<!-- session --board 1.8D --no-vera
rc
-->

```session
% speed
slow
% speed fast
% speed
slow
```

HyForth's `slow?` is always true, hylang's `(speed)` is always `:slow`, and HyBASIC's `SPEED$` is always `"slow"`.

**The date.** There's no time chip, so the Hydra forgets the date when it's switched off. Its clock starts at midnight
on January 1, 2000 each time you switch it on. You can set it by writing to `/dev/time`, as section 17.5 shows, and it
stays right until you switch off. `date trim` has no chip to trim.

<!-- session --board 1.8D --no-vera
-->

```session
/> cat /dev/rtc
none
/> date
2000-01-01 00:00:06
```

**The serial port's speeds.** The serial chip has no oscillator of its own. Its clock is 1.79 MHz, a little slower than
the speeds' names assume, so every speed is 2.9% slow. That's close enough for a PC's serial port, which allows for
small differences like this.

| Command | Speed | Really |
|---|---|---|
| `b300` | 300 baud | 291 |
| `b600` | 600 baud | 583 |
| `b1200` | 1200 baud | 1,165 |
| `b2400` | 2400 baud | 2,330 |
| `b4800` | 4800 baud | 4,661 |
| `b9600` | 9600 baud (as the Hydra starts) | 9,322 |
| `b19200` | 19200 baud | 18,644 |
| `b115200` | 115200 baud | 111,861 |

**SD cards.** The processor sends and receives every card's bytes itself, one bit at a time. So the Hydra reads a file
at under 20 kilobytes a second, and writes one at about half that. (A card in a Vera X is as fast as on a 2.0A.)

**A button on CA1** (section 17.2). Add a 10K resistor from CA1 (pin 11 of J27) to +5 V (pin 2). A 2.0A has one on the
board already.

**Audio In.** The **Audio In** header, J29, mixes sound from another device in with the Hydra's own. Pin 1 takes one
channel, and pin 2 the other. Each goes into the mixer through a 10K resistor, as the YM2151's and slot 0's sound do.
You must also connect the other device's ground to the Hydra's ground. Pin 1 of the I/O header, J27, is one place to do
it. Keep the sound at line level, like a PC's line output. Never connect a speaker output.

**An emulator.** To make the terminal emulator a 1.8D board, start it with `--board 1.8D`. In the web emulator, choose
it in **Setup…**. The emulator has no 1.8C, because a program can't tell the two apart. Some of Appendix H's numbers are
for a 2.0A. On a 1.8D, `--cycles`'s 30,000,000 cycles are about 8.4 seconds. `--input` types a key every 20,000 cycles,
from cycle 200,000, and `\w` waits 2 million. Put five `\w` before the first key, not three.

## L.3 Building a 1.8D board

The steps are much the same as Chapter 4's, but many parts are different, and many of the references name other parts
than a 2.0A's do. So follow the references printed on your board, and use this table in place of Chapter 4's lists and
Appendix I's. The ROM chips, VIA, serial chip, sound chips, resistor networks RN1 to RN4, task RAM and big connectors
are in the same places as a 2.0A's.

| Where | On a 1.8D board |
|---|---|
| First, before step 1 | The shared RAM: U25, U27, U28 and U29, HM628512BLP-5 or AS6C4008-55 RAM chips, surface-mount (SOP-32), soldered straight to the board. |
| Step 1: resistors | R23 to R27: 22 Ω (220). R30, R31: 33 Ω (330). R3: 100 Ω (101). R22: 330 Ω (331). R2: 470 Ω (471). R4 to R7, R13, R19 to R21, R28, R32, R33: 10 kΩ (103). R1: 1 MΩ (105). R29: 0 Ω (a link). No RN5. |
| Step 2: ceramic capacitors | C47, C48: 33 pF (330), beside the crystal. C50, C52: 3.3 nF (332). C1 to C3, C5, C6, C12 to C46, C57 to C64, C66 to C85: 100 nF (104). C4, C7 to C10: 1 µF (105). C49: 4.7 µF (475). 78 in all. |
| Step 3: sockets | 8 pins: IC9. 14 pins: U8 to U16, U39, U42, U44, U56, U57, U61. 16 pins: IC1 to IC8, U4, U5, U17, U18, U20, U24, U26, U40, U41, U45, J28. 20 pins: U21, U22, U48 to U55, U58 to U60. 24 pins, wide: U19, U23, U38. 28 pins, wide: U3. 32 pins, wide: U7, U30 to U37. 40 pins, wide: U1, U2. PLCC-32: U6. 64 in all. |
| Step 4 | Y1 is a 14.31818 MHz crystal, which goes either way round; there's no Y2 or Y3. The headers: J5 to J8 (2 pins each, the clock jumpers), J29 (2 pins, *Audio In*) and J30 (3 pins, the serial port's CTS); no J4, and no switch header (2.0A's J8). J1 and J2 are pin sockets of 32 and 24 holes, for the memory daughter cards. |
| Step 5 | C90, C91: 10 µF (106). C86 to C89: 47 µF (476). C51, C53 to C56: 100 µF (107). C92, C93: 220 µF NP (227 NP). No fuses. |
| Step 6 | J3, J26, J12 to J17 and J11 only: no memory slots and no battery holder. |
| The chips (section 4.5) | 74F138: U4, U20, U24. 74LS260: U8, U9. 74F20: U10. 74ACT08: U11. 74F86: U12. 74F32: U13, U16, U56. 74F30: U14. 74F00: U15, U44. 74LS148: U17, U18. 74LS154: U19, U23. 74F541: U21, U49, U51, U53, U55, U58, U60. 74ACT240: U22. 74F139: U26. 74ACT14: U39. 74F191: U40. 74F157: U45. 74F573: U48, U50, U52, U54. 74F02: U57. 74ACT245: U59. 74F125: U61. 74LS219: IC1 to IC8 (not the 74LS189, which looks the same). NJM4556A: IC9. U6 is an SST39SF010A. No time chip and no GALs. 59 chips in all. |
| Jumpers | One on J7 (3.58 MHz), and J30 on pins 1 and 2, in place of J4. No jumper on J29. |
| The slots | Pin 9 is the supply's −5 V, not +3.3 V. Only old ATX supplies have a −5 V. |
| The memory | Memory daughter cards, stacked on J1 and J2, in place of the memory card. |

> **NOTE:** The 74LS219s, IC1 to IC8, are out of production, but easy to find as surplus. The 74LS189 looks the same
> and **won't** do. For the VIA, U2, Rockwell's **R65C22** works as well as WDC's W65C22N, with no change to HydraOS.

**The kernel ROM.** Program U6 with `bios18_wdc.bin` for a W65C51N serial chip, or `bios18_rockwell.bin` for an R65C51.
It won't start with a 2.0A's file. The paged ROM's files are the same for every board.

**The clock jumpers, J5 to J8,** choose the processor's speed. Fit **one** jumper, on **J7**, for the normal speed,
3.58 MHz. J5 (0.89 MHz) and J6 (1.79 MHz) are for testing, and the Hydra's clock and serial port then run slow. J8's
7.16 MHz is too fast for this board's memory chips and bank registers, and the self test then fails nearly every RAM
test. Never fit two clock jumpers, because they would connect two different clocks together.

**The serial port's CTS jumper, J30,** does the job of a 2.0A's J4. Fit it on pins **1 and 2**, or on pins 2 and 3 for a
cable with only three wires.

**The Audio In header, J29,** gets no jumper.

## L.4 The memory daughter cards

A 1.8D board's shared RAM is on the main board. Its RAM modules are on **memory daughter cards**, which plug into the
pin sockets J1 and J2 and stack one on another. Their designs are in the `board/MemoryDaughterCard` folder. With one
module, the Hydra prints `RAM modules: 01` as it starts.

A through-hole card is one RAM module:

| ☐ | Parts | What |
|---|---|---|
| ☐ | C1 to C5 | 100 nF ceramic capacitors (104) |
| ☐ | U1 | 74F139 (soldered straight to the card, or in a 16-pin socket if you have one) |
| ☐ | IC1 to IC4 | HM628512BLP-5 or AS6C4008-55 RAM chips (55 ns), in 32-pin wide sockets |
| ☐ | J1, J2 | 32-pin and 24-pin headers, under the card: they plug into the main board |
| ☐ | J3 | 2 × 15 header: the module number's jumper |

A surface-mount card is two RAM modules:

| ☐ | Parts | What |
|---|---|---|
| ☐ | C1 to C5 | 100 nF ceramic capacitors (104) |
| ☐ | U1 | 74F139 |
| ☐ | IC1 to IC8 | 512K RAM chips, surface-mount, 55 ns (HM628512B or AS6C4008) |
| ☐ | J1, J2 | 32-pin and 24-pin headers, under the card |
| ☐ | J3 | 2 × 15 header: the first module's number (IC1 to IC4) |
| ☐ | J4 | 15-pin header: with J3, the second module's number (IC5 to IC8) |

**The module's number.** Every module needs a number of its own, from 0 to 14, set by a jumper on its card. Set your
first module to 0. Put the jumper on J3, across its two rows, in the column with the module's number. The columns are
marked in hex. A surface-mount card's second module has its jumper from J4 to the J3 pin beside it.

<figure>
<img src="figures/memjump.svg" alt="The module-number jumpers on each kind of card">
<figcaption>Figure L-1. Setting the modules' numbers.</figcaption>
</figure>

The design documents' page about the cards that plug into the board, `docs/02-hardware/cards.md`, says more about how
they work.

## L.5 When a 1.8D board doesn't work

Follow section 5.7, but its chip numbers are a 2.0A's. These are the checks that differ:

| What you see | Check |
|---|---|
| Nothing appears in the terminal | Was U6 programmed with a `bios18` file, the right one for your serial chip? Is there exactly one clock jumper, on J7? Try J30's jumper on pins 2 and 3 |
| Letters appear, but they're nonsense | The clock jumper. On J5 or J6 the Hydra runs slower, and so does its serial port |
| POST finds a fault in `ZP`, `ST`, `OS` or `HI` | U7 (the task RAM) and U48 (the task register) |
| POST finds a fault in `U` | U50 (the U register), and the shared RAM chips |
| POST finds a fault in `W` | U6 and U54 (the W register) |
| POST finds a fault in `F0:`, `F4:`, `F8:` or `FC:` | The shared RAM chip for that quarter: U25 for `F0:`, U28 for `F4:`, U27 for `F8:` and U29 for `FC:` |
| POST finds a fault in `00:`, `10:` ... | The daughter card with that module, and its RAM chips |
| `RAM modules: 00` | Is the card pushed all the way into J1 and J2? Is there a jumper on its J3? Are its RAM chips in their sockets the right way round? |

In the hardware test (section 5.7), three lines are different, and they're right. The numbers in brackets change a
little from run to run. With a Vera X's keyboard, the last line says `devices 42`:

```text
BIOS ROM ........... ok
CPU clock .......... 3.58 MHz (first 16397, next 135) ok
I2C bus ............ no devices ok
```

## L.6 What's different on a 1.8C board

The revision before 1.8D is 1.8C. Its memory, its chips' addresses and its connections are the same, so it runs the
same HydraOS, from the same `bios18` files. These are the differences:

| What | On a 1.8C board |
|---|---|
| Jumpers | One on J7 (3.58 MHz), as on a 1.8D. And one on J4, which has two pins and isn't for the serial port. It keeps the processor's RDY line on. Without J4's jumper, the processor may never start. |
| The serial cable | It must have the wire for pin 7. There's no CTS jumper (1.8D's J30), so with a three-wire cable the terminal stays blank. Use a terminal program that turns RTS on (section 5.2). |
| The sound | The headphones' left and right are the wrong way round. That's how the board is wired, so nothing is broken. All six slots' sound reaches the jack, not only slot 0's. |
| The power light | It's lit by a signal from the power supply. So with some supplies it's dim, or doesn't light at all, though the Hydra works. |
| Parts it doesn't have | R22 to R33, RN4, C80 to C93 and J30. |
| Parts of its own | J4, and R8 to R12 and R14 to R18 (10 kΩ, 103), for the other slots' sound. |
| Chips of another kind | U11 is a 74F08, U22 a 74F240, U59 a 74F245, and IC9 an LF353. |
| The hardware test | For a RAM module that isn't there, its `M` may say that all eight data lines are wrong, not that nothing answers. |

> **TIP:** If a 1.8C board starts only now and then, try 1.8D's chips in the same sockets: a 74ACT08 in U11, a 74ACT240
> in U22 and a 74ACT245 in U59. They give the processor a stronger clock. An NJM4556A in IC9 makes headphones sound
> clearer.

## L.7 For programmers

A program sees the same memory and the same addresses on every board. These are the differences behind them, for
Chapter 7, Chapter 27 and Appendix F.

* **The kernel ROM.** U6 is 16 pages of 8K, not 128 of 4K. W chooses which page is at $E000-$FFFF, reset vector and
  all, so only W0 to W3 matter. The lower half of each page is one of the kernel's pages. The upper half, at
  $F000-$FFFF, is a copy of page 0. So whatever W holds at a reset, the start is the same.
* **Slow mode.** W7 does nothing. The clock jumper sets the processor's speed, and the serial chip, the sound chip and the
  slots run at that speed too. So the processor never waits for them.
* **The registers.** T, U, V and W are U48, U50, U52 and U54.
* **The bank registers and the vector RAM** are eight 74LS219 chips, IC1 to IC8. IC5 to IC8 are the vector RAM.
* **The priority encoder** is U17 and U18.
* **The switch register**, at $FFF4, isn't there.
