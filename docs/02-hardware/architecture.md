# The architecture

This page is how the board works: what the processor sees at each address, and which chips make it so.  The
[overview](../01-overview.md#the-ideas-behind-it) gave the ideas; here they're taken down to the gates.  The sheet named
under each heading is the schematic sheet to look at (`board/NAME.kicad_sch`).

## Contents

1. [The board at a glance](#the-board-at-a-glance)
2. [The memory map](#the-memory-map)
3. [The pseudo-registers T, U, V, W](#the-pseudo-registers-t-u-v-w)
4. [Task RAM and the bank registers](#task-ram-and-the-bank-registers)
5. [The RAM window](#the-ram-window)
6. [The paged ROM](#the-paged-rom)
7. [The BIOS ROM](#the-bios-rom)
8. [I/O space](#io-space)
9. [Interrupts](#interrupts)
10. [Clocks](#clocks)
11. [Reset, power and the bus](#reset-power-and-the-bus)
12. [The chips by function](#the-chips-by-function)

---

## The board at a glance

| | |
| :-- | :-- |
| **CPU** | WDC W65C02S (U1), 3.58 MHz as built (J5-J7 choose 0.89, 1.79 or 3.58 MHz; J8's 7.16 MHz: [clocks](#clocks)) |
| **Task RAM** | 512K (U7, HM628512, or a DS1747 for a clock that keeps time): 32K at `$0000-$7FFF` for each of 16 tasks |
| **The RAM window** | 8K at `$8000-$9FFF`.  **Task banks:** up to 15 memory cards of 2 MB, each giving every task 16 banks of its own.  **Shared banks:** 2 MB on the board (U25, U27-U29), the same for every task: 256 banks, 16 at a time |
| **Paged ROM** | 4 MB (U30-U37, eight SST39SF040), seen in 16K banks at `$A000-$DFFF` |
| **BIOS ROM** | U6, an SST39SF010A (128K; a '020A or '040 fits too), seen in 8K pages at `$E000-$FFFF` |
| **I/O** | 15 ports of 16 bytes at `$FF00-$FFEF`, and the system port at `$FFF0-$FFFF` |
| **Interrupts** | 16 IRQ lines in priority order, each with its own vector (a 16-entry vector RAM read at `$FFFE`) |
| **Devices** | A 65C22 VIA (timers, GPIO, I2C, SPI), a 65C51 ACIA (RS-232 on a DE-9), a YM2151 and YM3012 (stereo FM sound) with a mixer |
| **Expansion** | Six slots (62-pin card edge, 8-bit bus), eight SPI device headers, a GPIO and I2C header, the memory card connectors |
| **Video** | The Vera X in slot 0 ([the cards](cards.md#the-vera-x)) |
| **Power** | An ATX PC supply (+5 V, +3.3 V, +12 V, -12 V) |

**The glue logic** is 74-series chips and four **GALs** (U8, U9, U10 and U47, ATF22V10Cs): small programmable logic
chips, each programmed once from a fuse map, as a ROM is, with the equations of the gates it stands for.  U8 and U9 are
the address decoding, U10 the interrupt priority encoder, and U47 the SPI bus's glue and the R/W buffer.  Their sources
are in `board/gal` (`deca.pld`, `decb.pld`, `irq.pld`, `spi.pld`, with `README.md`), beside the fuse maps (`.jed`) to
program, and `verify.js` there checks each fuse map against the 74-series logic it replaced, over every combination of
its inputs.  So every signal can still be followed (from the equations) and probed on the board.  On a 1.8D board the
glue is all 74-series chips: this page says which, where they differ.

---

## The memory map

What the CPU sees at each address, and what chooses it:

| Addresses | What | Chosen by |
| :-------- | :--- | :-------- |
| `$0000` | RAM bank register (writes); task RAM (reads) | per task |
| `$0001` | ROM bank register (writes); task RAM (reads) | per task |
| `$0002-$7FFF` | Task RAM: page zero, the stack, the program's RAM | `T` |
| `$8000-$9FFF` | The RAM window: a task bank (`$00-$EF`) or a shared bank (`$F0-$FF`) | `$00`; and `T` for task banks, `U` for shared banks |
| `$A000-$DFFF` | Paged ROM, a 16K bank | `$01` |
| `$E000-$FEFF` | BIOS ROM, an 8K page | `W` |
| `$FF00-$FFEF` | I/O ports 0-14, 16 bytes each | |
| `$FFF0-$FFF3` | The pseudo-registers `T`, `U`, `V`, `W` | |
| `$FFF4-$FFF9` | Not decoded: reads give `$FF` (since 1.8D) | |
| `$FFFA-$FFFD` | BIOS ROM: the NMI and RESET vectors | `W` |
| `$FFFE-$FFFF` | The IRQ/BRK vector, from the vector RAM (16 entries) | the highest-priority active IRQ line, or `V` |

Every task has its own `$0000-$7FFF` and its own `$00` and `$01`.  All tasks share the I/O space, the shared RAM
banks, both ROMs, and the pseudo-registers themselves.

---

## The pseudo-registers T, U, V, W
*(Sheet `FFF_Registers`)*

Four 8-bit registers in the system port.  Each is a 74F543, a registered transceiver: two latches in one chip.  One
takes the CPU's byte at the register's write strobe (from U9, a write to its address while PHI2 is high) and drives the
register's lines from then on; the other passes the byte back onto the data bus when the register is read (U26B, the
74F139's second half, picks which register), so a read gives back all 8 bits last written.

| Address | Register | Chip | The bits the hardware uses |
| :------ | :------- | :--- | :------------------------- |
| `$FFF0` | `T`, the task | U12 | T0-T3: which task's RAM (U7's A15-A18; the memory cards' task lines) |
| `$FFF1` | `U`, the shared macro-page | U13 | U0-U3: the shared RAM's A13-A16 |
| `$FFF2` | `V`, the vector select | U14 | V0-V3: the vector RAM's entry when no IRQ line is active.  V4-V7 go nowhere: the kernel keeps a software interrupt's number there |
| `$FFF3` | `W`, the BIOS ROM page | U15 | W0-W5: the BIOS ROM's A13-A18 (16 pages on the '010A, 64 on a '040) |

On a 1.8D board each register is two chips, a 74F573 latch and a 74F541 to read it back: 1.8D's U48 and U49 (`T`), U50
and U51 (`U`), U52 and U53 (`V`), U54 and U55 (`W`), their strobes from U56 and U57.

* **They power up random.**  The registers have no reset: the boot code sets them all.  Pressing the reset button
  doesn't change them either.
* **The unused bits are kept.**  Bits 4-7 of `T` and `U`, and 6-7 of `W`, are stored and read back, but drive nothing.
* **`T` is the one that matters most.**  Writing it switches every per-task thing at once: the task RAM, the bank
  registers' outputs (so the RAM window's bank and the ROM bank), and the memory cards' task lines.

---

## Task RAM and the bank registers
*(Sheets `ZPMirrorRAM`, `AddressDecode`)*

**Task RAM** is one 512K static RAM (U7, an HM628512 or a DS1747) on the main board:

* CPU A0-A14 go straight to it; CPU A15 is its chip enable, low for `$0000-$7FFF`.
* `T0-T3` drive its A15-A18, so each value of `T` selects a different 32K.
* Page zero and the stack page are part of it, so every task has its own zero page and stack, and a task switch is a
  single write to `$FFF0`.

**The DS1747 option.**  U7's socket also takes a Dallas DS1747 (the 5 V part, not the 3.3 V DS1747W): a 512K
battery-backed RAM with a real-time clock, pin compatible, in a 600-mil module.  Its clock's registers are the chip's
top 8 bytes, which are **task F's `$7FF8-$7FFF`**.  The kernel looks for the clock at boot and sets the time from it;
the rest of the chip is task RAM as before, kept while the power's off.  [The devices](devices.md#the-clock-chip) say
more.

**The bank registers `$00` and `$01`** are two static RAMs (CY7C199C, 32K x 8, of which 16 bytes are used), addressed
by `T0-T3`: so each task has its own pair of registers, a byte each.

| Register | Chips | Drives |
| :------- | :---- | :----- |
| `$00`: the RAM bank | U16, written through U17 (74ACT541) | `RAMB0-7`: which bank is at `$8000-$9FFF` |
| `$01`: the ROM bank | U39, written through U40 (74ACT541) | `ROMB0-7`: which paged ROM bank is at `$A000-$DFFF` |

* A write to `$0000` or `$0001` stores the byte in the current task's entry.  The decoding (U8, U9) spots a write to
  `$0000` (or `$0001`) while PHI2 is high and takes that register's write strobe low (`nZPR0_W`, `nZPR1_W`): the SRAM's
  write enable, and the enable of its 74ACT541, which puts the data bus on the SRAM's pins for the write.
* The same write also goes to task RAM as usual.  The registers can't be read; a **read** of `$00` or `$01` comes from
  task RAM, which holds the same value.  So a program can read its own bank selections back.
* The SRAMs are always selected with their outputs on (but during a write), so the bank lines follow `T` at once: a
  task switch brings the new task's RAM bank and ROM bank in with no further writes.
* On a 1.8D board the registers are four 74LS219s, 16 x 4-bit RAMs: 1.8D's IC1 (bits 0-3) and IC2 (bits 4-7) for `$00`,
  IC3 and IC4 for `$01`.  They work the same way.
* On this board, bank bits 2 and 3 are crossed on their way to the memory.  The software never notices, but it
  matters when you trace a fault to a chip: see [the quirks](quirks.md#the-crossed-bank-bits).

---

## The RAM window
*(`$8000-$9FFF`; sheets `ZPMirrorRAM`, `SharedMem`, `AddressDecode`)*

`$8000-$9FFF` shows one 8K bank.  The **bank ID** is the current task's `$00`:

| Bank ID | What |
| :------ | :--- |
| `$m0-$mF` (m = `$0-$E`) | Memory card m: 16 banks **for each task** (the card's chips also get `T0-T3`) |
| `$F0-$FF` | Shared RAM: 16 banks, the same for every task, from shared macro-page `U` |

How it's decoded:

* **The module select.**  The bank ID's upper nibble (`RAMB4-7`) goes to a 74LS154 (U23), enabled by the window's
  select (`nBRA_S`: `$8000-$9FFF`, from U8).  Its outputs `nBRC0-nBRC14` go to the memory card connector (J1), one for
  each module; `nBRC15` selects the shared RAM on the board.
* **The strobes.**  The window's select follows the address, as the task RAM's does; what times a RAM's access is its
  write strobe, `RWB_M` (low only while PHI2 is high in a write, from U8), and its read strobe, `!RWB_M` (low only while
  PHI2 is high in a read, from U9).  The task RAM, the shared RAM, the memory cards and the vector RAM all take these
  two: so no RAM drives the data bus while the address is changing.  On a 1.8D board, `nBRA_S` is gated with PHI2 (and U23 with PHI1), and
  `RWB_M` and `!RWB_M` are only R/W and its inverse.
* **The memory card connector.**  The lower nibble and `T` are buffered to it by U21 (74F541), as `RAMB_M0-3` and
  `T_M0-3`, with the strobes `RWB_M` and `!RWB_M`.  J2 carries D0-D7, A0-A12 and +5 V.
* **A memory card** ([the cards](cards.md#the-memory-daughter-card)) is four HM628512, 2 MB, set to its module number
  by a jumper.  `T_M0-3` go to its chips' A13-A16, so each task has its own 16 banks; `RAMB_M0-1` go to A17-A18; and
  `RAMB_M2-3` pick the chip.  16 tasks x 16 banks x 8K is the card's 2 MB.
* **Shared RAM** is four HM628512 on the main board, U25, U27, U28 and U29 (surface mount, in SOP-32).  `RAMB_M2-3`
  pick the chip, through a 74F139 (U26) enabled by `nBRC15`.  `RAMB_M0-1` go to the chips' A17-A18, and `U0-U3` to
  A13-A16, so the 16 bank IDs `$F0-$FF` are seen in 16 macro-pages (`U` = 0-F): 256 shared banks, 2 MB.  The software
  numbers them **shared bank IDs**, `U << 4 | (bank & $0F)`.

| Bank IDs (`$00`) | Shared RAM chip | Shared bank IDs |
| :--------------- | :-------------- | :-------------- |
| `$F0-$F3` | U25 | `$x0-$x3` for each `U` = x |
| `$F4-$F7` | U28 (the crossed bits 2 and 3) | `$x4-$x7` |
| `$F8-$FB` | U27 (the crossed bits) | `$x8-$xB` |
| `$FC-$FF` | U29 | `$xC-$xF` |

A bank with no chip behind it, a missing memory card, reads `$FF` (the data bus's pull-ups, RN4, since 1.8D).  POST
finds the cards that are there (`RAM modules: 03` at boot), and the kernel hands out banks only on those.

The HM628512's pins, for tracing a bad line (POST and the hardware test report bad lines by number):

| Signal | Pin | Signal | Pin |
| :----- | :-- | :----- | :-- |
| A0-A7 | 12, 11, 10, 9, 8, 7, 6, 5 | D0-D2 | 13, 14, 15 |
| A8, A9, A10, A11, A12 | 27, 26, 23, 25, 4 | D3-D7 | 17, 18, 19, 20, 21 |
| A13-A16 (`U0-U3` on shared RAM; `T_M0-3` on a card) | 28, 3, 31, 2 | ~CE, ~OE, ~WE | 22, 24, 29 |
| A17, A18 (`RAMB_M0`, `RAMB_M1`) | 30, 1 | VCC, GND | 32, 16 |

(The SOP-32 package has the same pin numbers as the DIP.)

---

## The paged ROM
*(`$A000-$DFFF`; sheets `BankedROM`, `ZPMirrorRAM`)*

Eight SST39SF040 flash chips (512K each, U30-U37) make 4 MB, seen as 256 banks of 16K.  The bank is the current
task's `$01`:

* `ROMB0-4` go to the chips' A14-A18: 32 banks in each chip.
* `ROMB5-7` pick the chip through a 74F138 (U24), whose output is the chip's chip enable: so the chip is chosen as
  soon as the bank is.  The window's select (`nBRO_S`: a read of `$A000-$DFFF` while PHI2 is high, from U8) is every
  chip's output enable, so only the chosen one drives the bus, and only then.  (On a 1.8D board, `nBRO_S` enables U24
  instead.)

| Chip select (the 74F138's output) | Chip | Its image (HydraOS's build) |
| :-------------------------------- | :--- | :-------------------------- |
| 0 | U31 | `bin/prom0.bin` |
| 1 | U32 | `bin/prom1.bin` |
| 2 | U34 | `bin/prom2.bin` |
| 3 | U36 | |
| 4 | U30 | |
| 5 | U33 | |
| 6 | U35 | |
| 7 | U37 | |

* **The images are the chips' view, not the CPU's.**  Two things on the board shuffle the banks: each bank's two 8K
  halves are swapped (CPU `$A000` reads the chip's offset `$2000` in the bank, and `$C000` its offset `$0000`), and the
  bank number's bits 2 and 3 are crossed.  The build allows for both (`base/tools/romimg.js`), so you burn
  each `promN.bin` whole, at offset 0, in the socket the table gives, and never think about it.  [The
  quirks](quirks.md#the-paged-roms-swapped-halves) explain.
* **Only the sockets that are used need chips.**  HydraOS fills three (U31, U32, U34); the base alone fills one
  (U31).  The others can stay empty.
* **A card can take the window over.**  `nBROMD`, a slot pin pulled up on the board, disables the whole paged ROM when
  a card pulls it low, so the card can answer `$A000-$DFFF` itself.
* **The ROMs can't be written in circuit.**  Their ~WE is tied high: program them in a programmer ([building
  it](building.md#programming-the-roms)).

---

## The BIOS ROM
*(U6, the root sheet)*

An SST39SF010A in a PLCC-32 socket: 128K, 16 pages of 8K.  (The '020A, 32 pages, and the '040, 64 pages, fit the same
socket.)

* CPU A0-A12 go to the chip's A0-A12, and `W0-W5` to its A13-A18: each value of `W` selects an 8K page.
* It's read for `$E000-$FEFF` and for `$FFFA-$FFFD`, the NMI and RESET vectors (`nOSR_S`, from U9, its output enable;
  its chip enable is tied low).  The I/O space and the vector RAM take the rest of `$FF00-$FFFF`.
* The build's `bin/bios_rockwell.bin` and `bin/bios_wdc.bin` (one for each serial chip U3 can have) are 128K, the
  whole '010A.

**Changing `W` changes the code being run.**  The next instruction is fetched from the new page, at the same
address.  So the kernel keeps identical code at the same address on every page: the COMMON block at `$FD00` (the IRQ
entry and exit, and the far call between pages) and the reset stub at `$E000`.  And since `W` isn't reset, **every
page starts with the reset code**: the RESET vector on every page is `$E000`, which sets `W` to 0.  [The
kernel](../03-base/kernel.md) explains how the pages are used.

---

## I/O space
*(Sheet `AddressDecode`)*

`$FF00-$FFFF` is decoded when A8-A15 are all 1, while PHI2 is high (`nIO_S`, from U8; on a 1.8D board, 1.8D's U14, a
74F30, and its neighbours).  A 74LS154 (U19) splits it by A4-A7 into 16 ports of 16 bytes, `nIOP0_S-nIOP15_S`.  Ports
0-14 are for devices; port 15 is the system port.

| Port | Addresses | Use |
| :--- | :-------- | :-- |
| 0 | `$FF00-$FF0F` | VIA (65C22, U2) |
| 1 | `$FF10-$FF1F` | ACIA (65C51, U3): 4 registers, repeated every 4 bytes |
| 2 | `$FF20-$FF2F` | Slot 0, select A (the Vera X: its registers 0-15) |
| 3 | `$FF30-$FF3F` | Slot 0, select B (the Vera X: its registers 16-31) |
| 4 | `$FF40-$FF4F` | YM2151 (U38): `$FF40` address and status, `$FF41` data (repeated) |
| 5-9 | `$FF50-$FF9F` | Slots 1-5, select A |
| 10-14 | `$FFA0-$FFEF` | Slots 1-5, select B |
| 15 | `$FFF0-$FFFF` | The system port (below) |

**The system port** is decoded by U9 from A0-A3, while PHI2 is high:

| Address | Select | Use |
| :------ | :----- | :-- |
| `$FFF0-$FFF3` | `nFFF0_W-nFFF3_W` (writes); `nFFFR_S` (reads, through U26B: `nFFF0_R-nFFF3_R`) | `T`, `U`, `V`, `W` |
| `$FFF4-$FFF9` | none | Not decoded (reserved) |
| `$FFFA-$FFFD` | `nOSR_S` (the BIOS ROM) | The NMI and RESET vectors, from the current BIOS page |
| `$FFFE`, `$FFFF` | `nVEC_S` (A0 picks the byte) | The vector RAM, low and high bytes |

(On a 1.8D board a 74F138, 1.8D's U20, decodes it into `nIOB0-3`, `nIOB14` and `nIOB15`.)

Each slot's port selects (`nIOA_S`, `nIOB_S`) and its two IRQ lines are listed with [the slots](devices.md#the-expansion-slots).
A card can also decode addresses of its own from the whole I/O page, with `nIO_S` and A0-A7.

---

## Interrupts
*(Sheet `IRQ_P_E`, the IRQ priority encoder)*

Sixteen IRQ lines in priority order, line 0 the highest.  Lines 0-14 are active-low wires, `nIRQ0-nIRQ14`, each pulled
up (RN2, RN3); line 15 has no wire.

| Line | Source | Line | Source |
| ---: | :----- | ---: | :----- |
| 0 | VIA | 8 | Slot 4, A |
| 1 | ACIA | 9 | Slot 5, A |
| 2 | Slot 0, A (the Vera X) | 10 | Slot 1, B |
| 3 | Slot 0, B | 11 | Slot 2, B |
| 4 | YM2151 | 12 | Slot 3, B |
| 5 | Slot 1, A | 13 | Slot 4, B |
| 6 | Slot 2, A | 14 | Slot 5, B |
| 7 | Slot 3, A | 15 | Not connected: the software interrupt |

**How it works:**

* The priority encoder, U10 (a GAL), finds the highest-priority active line and gives its number as an index.
* Any active line takes U10's `nIRQ` low, which asserts the CPU's ~IRQ (through U11B).  The IRQ input is
  level-triggered: a device holds its line low until its handler clears the cause.
* A 74F157 (U45) forms a 4-bit index, `q0-q3`: the encoder's while any IRQ line is active, `V0-V3` otherwise.
* The index addresses the **vector RAM**, U46 (a CY7C199C static RAM, of which 32 bytes are used): a 16-entry table of
  16-bit vectors.  The CPU reads its IRQ/BRK vector from `$FFFE/$FFFF`, so it gets the entry for the active line: each
  line has its own handler.
* On a 1.8D board the encoder is two cascaded 74LS148s (1.8D's U17 for lines 0-7, U18 for 8-15), with 1.8D's U44 and
  U22 on the way to ~IRQ, and the vector RAM four 74LS219s (1.8D's IC5-IC8).  They work the same way.

```
 nIRQ0-14 --> U10 encoder --> index q0-q3 --> U45 '157 --> U46 vector RAM --> D0-D7 at $FFFE/$FFFF
                  |                            ^
                  +--> nIRQ --> U11B --> IRQB  +---- V0-V3 (when no line is active)
```

**The index is the line number XOR 7.**  The 74LS148s that did the encoding before U10 number their highest-priority
input 7, and U10 numbers the lines as they did, so line n gives index `n ^ 7`: line 0 is entry 7, line 7 entry 0,
line 8 entry 15, line 15 entry 8.  `hw.inc`'s `IRQ_INDEX(line)` is `line ^ 7` for this reason.

**Writing a vector.**  A write to `$FFFE` or `$FFFF` stores the low or high byte of entry `q`, which is `V0-V3` when
no IRQ line is active.  So: interrupts off, set `V` to the entry, write the two bytes.  The kernel's boot does this
once (`base/kernel/reset.s`): every line's entry is the kernel's one IRQ path, which then calls the line's driver.

**BRK.**  `BRK` also reads `$FFFE/$FFFF`, and with no IRQ line active that's entry `V0-V3`.  The kernel leaves `V` at
line 15's entry (line 15 has no hardware), so a `BRK` comes to the kernel by that vector: a program's stray `BRK`
is a note to it, and the debugger's breakpoints are `BRK`s.

**The lines can't be masked.**  There's no mask register: a line held low keeps interrupting until the device lets it
go.  So a driver must quiet its device in its handler, and a device that can only be quieted slowly (an I2C device,
say) mustn't be given a line.

**NMI** (`NMIB`, pulled up, on every slot) uses the BIOS ROM's `$FFFA` vector.  Nothing on the board drives it.

---

## Clocks
*(Sheet `Clocks`)*

A 14.31818 MHz oscillator (Y1, in an 8-pin DIP can), divided by a 74ACT161 counter (U22).  On a 1.8D board Y1 is a
crystal, in an oscillator on a 74ACT14 (1.8D's U39), and a 74F191 (1.8D's U40) divides it; the frequencies are the
same.

| Clock | Frequency | Goes to |
| :---- | :-------- | :------ |
| `HS_CLK` | 14.318 MHz | The slots (Y1's output, through U11C) |
| Q0 | 7.159 MHz | CPU clock jumper J8 |
| `SND_CLK` (Q1) | 3.580 MHz | The YM2151's clock; the slots; CPU clock jumper J7 |
| `SER_CLK` (Q2) | 1.790 MHz | The ACIA's clock (XTAL1); the slots; CPU clock jumper J6 |
| Q3 | 0.895 MHz | CPU clock jumper J5 |

* **The CPU clock** (`PHI2`) is whichever of J5-J8 is fitted: fit exactly one.  The software is built for **J7,
  3.58 MHz**.  0.89 and 1.79 MHz work electrically, but the software's timing (the tick, the serial port) isn't
  built for them.
* **3.58 MHz is the fastest speed shown to work.**  On a 1.8D board, at J8's 7.16 MHz the bank registers, the decoders
  and the RAMs don't make the shorter cycle (there are no wait states), and the power-on self test fails nearly
  every RAM test (measured 2026-10-13).  1.9A's RAM path, decoding and bank registers are timed for 7.16 MHz with its
  stated parts (the GALs' -7 grade, 55 ns RAMs), but no 1.9A board has run yet, and the YM2151 is too slow for that
  bus on either board.  J8, and the software's `node build.js --clock 2`, are for a board that makes the cycle.
* **DMA stops the clock.**  The CPU's PHI0 input is `PHI2` gated by `DMAB` (U11A), so a card pulling `DMAB` low
  stops the CPU (the W65C02S is fully static).
* **The selects are gated with PHI2**, inside the GALs: each is active only while PHI2 is high, but for the RAM
  window's and the paged ROM chips' (above), whose RAMs and ROMs wait for their strobes instead.
* **`PHI1`**, the inverse of `PHI2`, is made by U47 for the slots alone: nothing on the board uses it.  It's a GAL's
  output, so its highs are TTL levels (2.4 V at least), and it lags PHI2's edges by U47's delay.  (On a 1.8D board
  1.8D's U22, a 74ACT240, makes it, and it qualifies the decoding.)
* **The terminations.**  Each clock leaves its driver through a 22 ohm resistor (R23-R27, and R19 for the CPU's own
  clock from U11A): a clock's driver is the net `X_SRC`, and the board and the slots see `X`.  R31 holds `PHI2_SRC` low
  when no clock jumper is fitted.  (1.8D has R23-R27 alone; its R22, 330 ohms, limits the crystal's drive.)

---

## Reset, power and the bus

**Power** comes from an ATX-24 connector (J11):

* +5 V for the logic, +3.3 V for the slots, and +12 V and -12 V for the audio op-amps and the slots.
* **Three resettable fuses** guard what leaves the board: F1 (2 A) the slots' +3.3 V (pin 9, the net `+3.3VF`), F3
  (0.5 A) the slots' +12 V (pin 17, `+12VF`), and F2 (0.7 A) the +5 V that goes out on cables (`+5VF`: the SPI
  headers' pin 5, J27 pin 2, the SP720 and the front panel's J10 pin 8).  A short on a card or a cable trips its fuse,
  which resets itself once the short's gone.  The op-amps take their +12 V before F3.
* +5 V standby is brought out as `+5VA`.
* ATX pin 20 (-5 V, on older ATX 1.x supplies) isn't connected.  **On a 1.8D board** it feeds the slots' pin 9, where
  1.9A has +3.3 V; and 1.8D has no fuses.  So a card that takes -5 V from pin 9 must not go in a 1.9A slot.

**The front panel** (J10, 2 x 6):

| Pin | Signal |
| :-- | :----- |
| 7 | `RESB`, through R6 (100 ohms; C81 filters it): a push button from here to ground resets the machine |
| 8 | +5 V (through F2) |
| 11 | ATX `PS_ON#`: a switch from here to ground turns the supply on |
| 12 | The power LED's anode, through R2 (470 ohms) from +5 V (since 1.8D); its cathode to ground |
| 5, 6, 9, 10 | Ground |
| 1-4 | Not connected |

**Reset** (`RESB`):

* A DS1813-5 supervisor (U43) holds reset low at power-up and while +5 V is below some 4.5-4.75 V.  (1.8D's schematic
  names a DM1813-10, which lets go at 4.25-4.49 V, below the range of some of the chips.)
* The front panel's button and the slots (open-collector) can pull it low too.  (On a 1.8D board the button's pin
  goes straight to `RESB`, with no R6 or C81, and J10 pin 8's +5 V isn't fused.)
* It resets the CPU, the VIA, the ACIA, the YM2151 and the YM3012, and U47's copy of the VIA's ACR bit 4 ([the SPI
  bus](devices.md#the-spi-bus)).  It **doesn't** reset the pseudo-registers, the bank registers or any RAM: the boot
  code sets those.

**The bus:**

* **`RDY`** is pulled up by R22 (3.3K).  The W65C02S drives RDY low itself while it waits in `WAI`, so RDY must never be
  driven high directly.  (1.8C had a jumper, J4, for the pull-up; 1.8D has a 10K resistor, 1.8D's R28, instead.)
* **`BE`**, the bus enable, is pulled up, and on the slots.
* **DMA:** a card pulls **`DMAB`** low to take the bus.  That stops the CPU's clock and turns off the address buffers
  (U18, U44, 74F541) and the data transceiver (U20, 74ACT245), and U47 lets go of the R/W line, which R18 then holds
  high; the card then drives the address and data buses itself.  (On a 1.8D board: 1.8D's U58, U60, U59 and U61, a
  74F125.)  Nothing uses DMA yet.
* **The data bus's pull-ups** (RN4, 10K, since 1.8D) make a read that nothing answers, an empty slot or an unused port,
  give `$FF`.
* **`SYNC`**, the CPU's opcode-fetch signal, is on the slots, for single-stepping hardware or a logic analyser.
* `MLB` and `VPB` aren't used.  `SOB` is tied high.

---

## The chips by function

| Function | Parts |
| :------- | :---- |
| CPU | U1 W65C02S |
| Bus buffers | U18, U44 74F541 (address); U20 74ACT245 (data); U47 (R/W: a GAL, also the SPI glue) |
| Address decoding | U8, U9 ATF22V10C-7 (GALs); U11 74ACT08 (the CPU's clock gate, IRQB, `HS_CLK`); U19 74LS154 (the I/O ports); U21 74F541 (the memory card buffer) |
| Pseudo-registers | U12-U15 74F543; U26B (the 74F139's second half: which one is read) |
| Bank registers | U16, U39 CY7C199C; U17, U40 74ACT541; U23 74LS154 (the module select); U24 74F138 (the paged ROM's chip select) |
| Interrupts | U10 ATF22V10C (a GAL: the priority encoder); U45 74F157; U46 CY7C199C (the vector RAM); RN2, RN3 pull-ups |
| Task RAM | U7 HM628512 (or DS1747) |
| Shared RAM | U25, U27, U28, U29 HM628512 (SOP-32); U26A 74F139 |
| Paged ROM | U30-U37 SST39SF040 |
| BIOS ROM | U6 SST39SF010A (PLCC-32) |
| Clocks | Y1 14.31818 MHz oscillator; U22 74ACT161 |
| Reset, power | U43 DS1813-5; F1-F3 resettable fuses |
| VIA, SPI | U2 W65C22N; U4 74F138 (the SPI device select); U47 (the SPI glue) |
| Serial | U3 W65C51N; U5 MAX232 |
| Sound | U38 YM2151; U41 YM3012; U42 TL074; IC1 NJM4556A (the mixer) |

On a 1.8D board the decoding, the pseudo-registers, the bank registers, the interrupts and the clock are 74-series
chips that 1.9A no longer has (1.8D's U8-U10, U12-U18, U20, U22, U39, U40, U44, U48-U57, U61 and IC1-IC8), and some of
the rest have other numbers (1.8D's U58-U60 are 1.9A's U18, U20 and U44, and 1.8D's IC9 is IC1): [the
quirks](quirks.md#what-changed-from-18d-to-19a) list them.  [The parts](parts.md) has every part, with its value and
package.
