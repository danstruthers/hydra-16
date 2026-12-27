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
8. [I/O space](#io-space), and [the switch register](#the-switch-register)
9. [Interrupts](#interrupts)
10. [Clocks](#clocks)
11. [Reset, power and the bus](#reset-power-and-the-bus)
12. [The chips by function](#the-chips-by-function)

---

## The board at a glance

| | |
| :-- | :-- |
| **CPU** | WDC W65C02S (U1), 7.16 MHz, or 3.58 MHz in slow mode (W7); an access to the ACIA, the YM2151 or a slot takes one 3.58 MHz cycle ([clocks](#clocks)) |
| **Task RAM** | 512K (U7, HM628512): 32K at `$0000-$7FFF` for each of 16 tasks |
| **The RAM window** | 8K at `$8000-$9FFF`.  **Task banks:** up to 15 modules of 2 MB on memory cards in four memory slots, each module giving every task 16 banks of its own (240 banks a task with all four cards).  **Shared banks:** 2 MB, memory slot 0's first chip, the same for every task: 256 banks, 16 at a time |
| **Paged ROM** | 4 MB (U30-U37, eight SST39SF040), seen in 16K banks at `$A000-$DFFF` |
| **BIOS ROM** | U6, an SST39SF040 (512K; a '010A or '020A fits too): a fixed 4K at `$F000-$FFFF`, and 4K pages at `$E000-$EFFF` |
| **I/O** | 15 ports of 16 bytes at `$FF00-$FFEF`, and the system port at `$FFF0-$FFFF` (with a switch register at `$FFF4`) |
| **Interrupts** | 16 IRQ lines in priority order, each with its own vector (a 16-entry vector RAM read at `$FFFE`) |
| **Devices** | A 65C22 VIA (timers, GPIO, I2C, SPI), a 65C51 ACIA (RS-232 on a DE-9), a YM2151 and YM3012 (stereo FM sound) with a mixer, an MCP7940N time chip on the I2C bus |
| **Expansion** | Six slots (62-pin card edge, 8-bit bus), eight SPI device headers, a GPIO and I2C header, a switch header, the four memory slots |
| **Video** | The Vera X in slot 0 ([the cards](cards.md#the-vera-x)) |
| **Power** | An ATX PC supply (+5 V, +3.3 V, +12 V, -12 V); a CR2032 cell for the time chip |

**The glue logic** is 74-series chips and six **GALs** (U8, U9, U10, U27, U29 and U47, ATF22V10Cs): small
programmable logic chips, each programmed once from a fuse map, as a ROM is, with the equations of the gates it stands
for.  U8 and U9 are the address decoding, U10 the interrupt priority encoder, U27 the BIOS ROM's page address and the
RAM window's strobes, U29 the clocks, and U47 the SPI bus's glue and the R/W buffer.  Their sources are in `board/gal`
(`deca.pld`, `decb.pld`, `irq.pld`, `mem.pld`, `clk.pld`, `spi.pld`, with `README.md`), beside the fuse maps (`.jed`)
to program, and `verify.js` there checks each fuse map over every combination of its inputs: the decoding, the encoder
and the SPI's glue against the 74-series logic they replaced, U27 against the ROM's pages and the window's strobes, and
U29 tick by tick against the clocks it must make.  So every signal can still be followed (from the equations) and
probed on the board.  On a 1.8D board the glue is all 74-series chips: this page says which, where they differ.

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
| `$E000-$EFFF` | BIOS ROM, a 4K page | `W` |
| `$F000-$FEFF` | BIOS ROM, the fixed 4K (page 0) | |
| `$FF00-$FFEF` | I/O ports 0-14, 16 bytes each | |
| `$FFF0-$FFF3` | The pseudo-registers `T`, `U`, `V`, `W` | |
| `$FFF4` | The switch register (reads) | the switches on J8 |
| `$FFF5-$FFF9` | Not decoded: reads give `$FF` (since 1.8D) | |
| `$FFFA-$FFFD` | BIOS ROM's fixed 4K: the NMI and RESET vectors | |
| `$FFFE-$FFFF` | The IRQ/BRK vector, from the vector RAM (16 entries) | the highest-priority active IRQ line, or `V` |

Every task has its own `$0000-$7FFF` and its own `$00` and `$01`.  All tasks share the I/O space, the shared RAM
banks, both ROMs, and the pseudo-registers themselves.

On a 1.8D board, `W` pages all of `$E000-$FFFF` in 8K pages, the vectors included, and `$FFF4` isn't decoded
([the BIOS ROM](#the-bios-rom)).

---

## The pseudo-registers T, U, V, W
*(Sheet `FFF_Registers`)*

Four 8-bit registers in the system port.  Each is a 74F543, a registered transceiver: two latches in one chip.  One
takes the CPU's byte at the register's write strobe (from U9, a write to its address while PHI2 is high) and drives the
register's lines from then on; the other passes the byte back onto the data bus when the register is read (U26B, the
74F139's second half, picks which register, for the reads of `$FFF0-$FFF3` that U26A passes it), so a read gives back
all 8 bits last written.

| Address | Register | Chip | The bits the hardware uses |
| :------ | :------- | :--- | :------------------------- |
| `$FFF0` | `T`, the task | U12 | T0-T3: which task's RAM (through U21, as `T_M0-3`: U7's A15-A18 and the memory slots' task lines) |
| `$FFF1` | `U`, the shared macro-page | U13 | U0-U3: the shared RAM's A13-A16 (through U25) |
| `$FFF2` | `V`, the vector select | U14 | V0-V3: the vector RAM's entry when no IRQ line is active.  V4-V7 go nowhere: the kernel keeps a software interrupt's number there |
| `$FFF3` | `W`, the BIOS ROM page and the speed | U15 | W0-W6: the BIOS ROM's page at `$E000-$EFFF` (through U27: 128 pages of 4K on the '040).  W7: the CPU's speed, 1 for slow mode, 3.58 MHz (U29) |

On a 1.8D board each register is two chips, a 74F573 latch and a 74F541 to read it back: 1.8D's U48 and U49 (`T`), U50
and U51 (`U`), U52 and U53 (`V`), U54 and U55 (`W`), their strobes from U56 and U57.  Its `W0-W5` are the BIOS ROM's
A13-A18, for 8K pages, and `W6` and `W7` drive nothing.

* **They power up random.**  The registers have no reset: the boot code sets them all.  Pressing the reset button
  doesn't change them either.  So the CPU may start at either speed (`W7`): both are safe for every part, and the BIOS
  sets it first.
* **The unused bits are kept.**  Bits 4-7 of `T`, `U` and `V` are stored and read back, but drive nothing.  `W` uses
  all eight.
* **`W` is the page and the speed.**  A write that changes the BIOS ROM's page keeps bit 7 as it was (`W` reads
  back), and one that changes the speed keeps the page.
* **`T` is the one that matters most.**  Writing it switches every per-task thing at once: the task RAM, the bank
  registers' outputs (so the RAM window's bank and the ROM bank), and the memory slots' task lines.

---

## Task RAM and the bank registers
*(Sheets `ZPMirrorRAM`, `AddressDecode`)*

**Task RAM** is one 512K static RAM (U7, an HM628512) on the main board:

* CPU A0-A14 go straight to it; CPU A15 is its chip enable, low for `$0000-$7FFF`.
* `T0-T3`, buffered by U21 as `T_M0-3`, drive its A15-A18, so each value of `T` selects a different 32K.
* Page zero and the stack page are part of it, so every task has its own zero page and stack, and a task switch is a
  single write to `$FFF0`.
* Its writes and reads are timed by `RWB_M` (low only while PHI2 is high in a write, from U8) and `!RWB_M` (low only
  while PHI2 is high in a read, from U9), its ~WE and ~OE, as the vector RAM's are.  (On a 1.8D board they're R/W and its
  inverse, buffered by U61: levels that don't wait for PHI2 ([the quirks](quirks.md#task-ram-isnt-timed-by-phi2)).)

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
  matters when you trace a fault to a line: see [the quirks](quirks.md#the-crossed-bank-bits).

---

## The RAM window
*(`$8000-$9FFF`; sheets `MemorySlots`, `ZPMirrorRAM`, and the root sheet for U27)*

`$8000-$9FFF` shows one 8K bank.  The **bank ID** is the current task's `$00`:

| Bank ID | What |
| :------ | :--- |
| `$m0-$mF` (m = `$0-$E`) | Module m: 16 banks **for each task** (the module's chip also gets `T0-T3`) |
| `$F0-$FF` | Shared RAM: 16 banks, the same for every task, from shared macro-page `U` |

The memory is on **memory cards** in four **memory slots**, J1, J2, J6 and J7: memory slots 0 to 3, 40-contact card
edge connectors.  Each card is four CY7C1069G static RAMs (2 MB each, 10 ns), one chip for each of the slot's four
selects ([the cards](cards.md#the-memory-card)).  A **module** is one chip: 2 MB, 16 banks for each of the 16 tasks.

| Memory slot | Ref | Chip 0 | Chip 1 | Chip 2 | Chip 3 |
| :---------- | :-- | :----- | :----- | :----- | :----- |
| 0 (required) | J1 | the shared RAM (`nBRC15_S`) | module 0 (`nBRC0_S`) | module 1 | module 2 |
| 1 | J2 | module 3 | module 4 | module 5 | module 6 |
| 2 | J6 | module 7 | module 8 | module 9 | module 10 |
| 3 | J7 | module 11 | module 12 | module 13 | module 14 |

So one card, in memory slot 0, is the shared RAM and three modules (48 banks a task); all four make 15 modules, 240
banks a task.  Memory slot 0 must have its card: the system needs the shared RAM.

How it's decoded:

* **The module selects are static.**  The bank ID's upper nibble (`RAMB4-7`) goes to a 74LS154 (U23) with both its
  enables tied low, so its outputs `nBRC0_S-nBRC15_S` follow the RAM bank register alone, and change only when `$00` or
  `T` does.  Each is one chip's ~CE in the slots: `nBRC0-nBRC14` the modules', `nBRC15` the shared RAM's.  Every chip
  but the selected one waits in standby.
* **The strobes.**  U27 (a GAL) makes the window's own, `nWOE` and `nWWE`: low for a read, or a write, of `$8000-$9FFF`
  while PHI2 is high.  They're every slot's ~OE and ~WE, so the selected chip drives the data bus only during a read's
  high phase, and takes a write's data as PHI2 falls.  U27 must be a -7 part: ~WE has to rise within the 65C02's 10 ns
  of hold after PHI2 falls.
* **The lines to the slots.**  U21 (74F541) buffers the bank ID's lower nibble and `T`, as `RAMB_M0-3` and `T_M0-3`.
  U25 (74ACT157) puts `U0-U3` on `TU_M0-3` while the shared RAM is selected (`nBRC15_S` low), and `T_M0-3` otherwise:
  they're the chips' A13-A16, and `RAMB_M0-3` their A17-A20.  A0-A12 and D0-D7 go to every slot from the system's
  buses.  16 tasks x 16 banks x 8K is a chip's 2 MB.
* **Shared RAM** is memory slot 0's chip 0.  With `U0-U3` on its A13-A16, the 16 bank IDs `$F0-$FF` are seen in 16
  macro-pages (`U` = 0-F): 256 shared banks, 2 MB.  The software numbers them **shared bank IDs**,
  `U << 4 | (bank & $0F)`.
* **Power.**  A CY7C1069G in standby draws up to 40 mA (20-30 mA at CMOS levels), and the selects keep all but one in
  standby: with all four cards, some 0.6 A of the +5 V supply.

A bank with no chip behind it, a module whose card isn't there, reads `$FF` (the data bus's pull-ups, RN4, since
1.8D).  POST finds the modules that are there (`RAM modules: 03` at boot, with one card), and the kernel hands out
banks only on those.

**On a 1.8D board** the window has the same bank IDs and shared bank IDs, from other parts:

* The modules are memory daughter cards, stacked on the board's memory card headers, J1 (1 x 32) and J2 (1 x 24)
  ([the cards](cards.md#the-memory-daughter-card)): four HM628512 a module, one or two modules to a card,
  `RAMB_M2-3` picking the chip, `RAMB_M0-1` on its A17-A18 and `T_M0-3` on A13-A16.
* The shared RAM is four HM628512 on the board (1.8D's U25, U27, U28 and U29, surface mount, in SOP-32), one picked
  by `RAMB_M2-3` through a 74F139 (U26) enabled by `nBRC15`, with `RAMB_M0-1` on their A17-A18 and `U0-U3` on A13-A16.
* U23 is enabled by the window's select (`nBRA_S`: `$8000-$9FFF`, gated with PHI2) and by PHI1, and every RAM's ~WE and
  ~OE are R/W and its inverse (`RWB_M` and `!RWB_M`, through U61's buffers): levels, not strobes, so it's the module
  select that PHI2 times.

| Bank IDs (`$00`) | 1.8D's shared RAM chip | Shared bank IDs |
| :--------------- | :--------------------- | :-------------- |
| `$F0-$F3` | U25 | `$x0-$x3` for each `U` = x |
| `$F4-$F7` | U28 (the crossed bits 2 and 3) | `$x4-$x7` |
| `$F8-$FB` | U27 (the crossed bits) | `$x8-$xB` |
| `$FC-$FF` | U29 | `$xC-$xF` |

**The memory slots' contacts**, for tracing a bad line (POST and the hardware test report bad lines by name; a card's
chips may have their address pins, and their data pins, in any order among themselves, as the card was routed, so a
line is traced by its contact):

| Contact | Signal | Contact | Signal |
| :------ | :----- | :------ | :----- |
| 1 | +5 V | 2 | GND |
| 3, 5, 7 ... 27 | A0, A1, A2 ... A12 | 4, 6, 8 ... 18 | D0, D1, D2 ... D7 |
| 29, 31, 33, 35 | `TU_M0-3`: A13-A16 (`U0-U3` for the shared RAM, `T0-T3` otherwise) | 20 | GND |
| 37 | `nWWE`: ~WE | 22 | `nWOE`: ~OE |
| 39 | GND | 24, 26, 28, 30 | `RAMB_M0-3`: A17-A20 |
| | | 32, 34, 36, 38 | Chip 0, 1, 2 and 3's ~CE |
| | | 40 | +5 V |

The HM628512's pins, for tracing a line on U7 (and on a 1.8D board's shared RAM and memory cards):

| Signal | Pin | Signal | Pin |
| :----- | :-- | :----- | :-- |
| A0-A7 | 12, 11, 10, 9, 8, 7, 6, 5 | D0-D2 | 13, 14, 15 |
| A8, A9, A10, A11, A12 | 27, 26, 23, 25, 4 | D3-D7 | 17, 18, 19, 20, 21 |
| A13, A14 | 28, 3 | ~CE, ~OE, ~WE | 22, 24, 29 |
| A15-A18 (`T0-T3` on U7) | 31, 2, 30, 1 | VCC, GND | 32, 16 |

(The SOP-32 package has the same pin numbers as the DIP.  On a 1.8D board's shared RAM, A13-A16 are `U0-U3` and A17-A18
`RAMB_M0-1`; on its cards, A13-A16 are `T_M0-3`.)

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
| 3 | U36 | `bin/gamerom.bin`, the game ROM chip: the game's modules alone |
| 4 | U30 | |
| 5 | U33 | |
| 6 | U35 | |
| 7 | U37 | |

* **The images are the chips' view, not the CPU's.**  Two things on the board shuffle the banks: each bank's two 8K
  halves are swapped (CPU `$A000` reads the chip's offset `$2000` in the bank, and `$C000` its offset `$0000`), and the
  bank number's bits 2 and 3 are crossed.  The build allows for both (`base/tools/romimg.js`), so you burn
  each `promN.bin` (and `gamerom.bin`) whole, at offset 0, in the socket the table gives, and never think about it.  [The
  quirks](quirks.md#the-paged-roms-swapped-halves) explain.
* **Only the sockets that are used need chips.**  HydraOS fills three (U31, U32, U34), and a game's code a
  fourth (U36: the modules `hydra-os/modules/rom.txt` names with `game`, so a change to the game reprograms that
  chip alone); the base alone fills one (U31).  The others can stay empty.
* **A card can take the window over.**  `nBROMD`, a slot pin pulled up on the board, disables the whole paged ROM when
  a card pulls it low, so the card can answer `$A000-$DFFF` itself.
* **The ROMs can't be written in circuit.**  Their ~WE is tied high: program them in a programmer ([building
  it](building.md#programming-the-roms)).

---

## The BIOS ROM
*(U6 and U27, the root sheet)*

An SST39SF040 in a PLCC-32 socket: 512K, 128 pages of 4K.  (An SST39SF010A, 32 pages, or an '020A, 64, fits the same
socket.)

* **`$F000-$FFFF` is always the chip's first 4K, page 0**: the fixed page.  **`$E000-$EFFF` is the page that `W0-W6`
  pick**, 1-127 (`W` = 0 there gives the fixed page again).
* U27 (a GAL, `mem.pld`) makes the chip's A12-A18: all 0 for `$F000-$FFFF`, and `W0-W6` for `$E000-$EFFF`.  CPU A0-A11
  go to its A0-A11.
* It's read for `$E000-$FEFF` and for `$FFFA-$FFFD`, the NMI and RESET vectors (`nOSR_S`, from U9, gated with PHI2:
  its output enable; its chip enable is tied low).  The I/O space, the system port and the vector RAM take the rest of
  `$FF00-$FFFF`.
* **A smaller chip takes the same image cut short.**  Page 0 is at the bottom of the chip, so an '010A holds pages
  0-31 and an '020A 0-63 (pin 1, A18, isn't connected inside either, nor the '010A's pin 30, A17).  A page past the
  chip's end reads as a page it has: page 32 on an '010A is page 0, the fixed page, which tells the chip's size.  (So POST doesn't
  take W6, or W6 and W5, for bad lines when they're the only high ones that pick no page of their own.)
* The build's `bin/bios_wdc.bin` and `bin/bios_rockwell.bin` (one for each serial chip U3 can have) are burned from
  offset 0.

**The fixed page** holds the vectors (the RESET vector points into it) and the kernel's common code: the IRQ entry and
exit, the scheduler, the jump table, and the far call between pages.  `W` changes only `$E000-$EFFF`, so code in the fixed page can change pages
freely, and since `W` isn't reset, the CPU starts there whatever page `W` left in place.  (Code in `$E000-$EFFF` that
writes `W` has its next instruction fetched from the new page: [the quirks](quirks.md#changing-w-changes-the-code).)
[The kernel](../03-base/kernel.md) explains how the pages are used.

**On a 1.8D board** U6 is an SST39SF010A (128K, 16 pages of 8K) paged over all of `$E000-$FFFF`: CPU A0-A12 go to its
A0-A12 and `W0-W5` to A13-A18, and the vectors are on every page.  So the build gives every
8K page the same upper half, the fixed page's 4K: `$F000-$FFFF`, with the reset stub and the vectors, is the same
whatever `W` holds, and only `$E000-$EFFF` changes, as on a 2.0A.  Its images are `bin/bios18_wdc.bin` and
`bin/bios18_rockwell.bin`.  An '020A (32 pages of 8K) or '040 (64) fits its socket too, but only with the 128K image
repeated to fill the chip: twice in an '020A, four times in an '040.  `W4` and `W5` power up random, so the CPU may
start in any copy.

---

## I/O space
*(Sheet `AddressDecode`)*

U8 makes two selects for the I/O ports:

* **`nIOU`**: `$FF00-$FFEF`, from the address alone.  It's the VIA's CS2B (with U29's `VIA_EN`, port 0, its CS1), and
  U29 uses it to decide which accesses are slow ([clocks](#clocks)).
* **`nIO_S`**: ports 1-14, `$FF10-$FFEF`, while PHI2 is high.  A 74LS154 (U19) splits it by A4-A7 into the ports'
  selects, `nIOP1_S-nIOP14_S` (U19's outputs 0 and 15 aren't used).

Ports 0-14 are for devices; port 15 is the system port.

| Port | Addresses | Use | Speed |
| :--- | :-------- | :-- | :---- |
| 0 | `$FF00-$FF0F` | VIA (65C22, U2) | fast |
| 1 | `$FF10-$FF1F` | ACIA (65C51, U3): 4 registers, repeated every 4 bytes | slow |
| 2 | `$FF20-$FF2F` | Slot 0, select A (the Vera X: its registers 0-15) | slow; fast with J5 |
| 3 | `$FF30-$FF3F` | Slot 0, select B (the Vera X: its registers 16-31) | slow; fast with J5 |
| 4 | `$FF40-$FF4F` | YM2151 (U38): `$FF40` address, `$FF41` data and status (repeated) | slow |
| 5-9 | `$FF50-$FF9F` | Slots 1-5, select A | slow |
| 10-14 | `$FFA0-$FFEF` | Slots 1-5, select B | slow |
| 15 | `$FFF0-$FFFF` | The system port (below) | fast |

A fast access is an ordinary 7.16 MHz cycle; a slow one waits for the 3.58 MHz clock and takes one 3.58 MHz cycle
([clocks](#clocks)).  In slow mode every access is slow.

**The system port** is decoded by U9 from A0-A3, while PHI2 is high:

| Address | Select | Use |
| :------ | :----- | :-- |
| `$FFF0-$FFF3` | `nFFF0_W-nFFF3_W` (writes); `nFFFR_S` (reads, through U26A's `nTUVW_R` and U26B: `nFFF0_R-nFFF3_R`) | `T`, `U`, `V`, `W` |
| `$FFF4` | `nFFFR_S` (reads, through U26A: `nFFF4_R`) | The switch register (below); writes go nowhere |
| `$FFF5-$FFF9` | none | Not decoded (reserved) |
| `$FFFA-$FFFD` | `nOSR_S` (the BIOS ROM) | The NMI and RESET vectors, from the BIOS ROM's fixed page |
| `$FFFE`, `$FFFF` | `nVEC_S` (A0 picks the byte) | The vector RAM, low and high bytes |

On a 1.8D board `nIO_S` is all of `$FF00-$FFFF` (1.8D's U14, a 74F30, and its neighbours), split by U19 into 16
ports, port 0 the VIA's select; every access is at the CPU's one speed; and a 74F138, 1.8D's U20, decodes the system
port into `nIOB0-3`, `nIOB14` and `nIOB15`, with nothing at `$FFF4`.

Each slot's port selects (`nIOA_S`, `nIOB_S`) and its two IRQ lines are listed with [the slots](devices.md#the-expansion-slots).
A card can also decode addresses of its own from ports 1-14, with `nIO_S` and A0-A7.

### The switch register
*(Sheet `MemorySlots`)*

A read of `$FFF4` gives eight switches, wired to **J8**, a 2 x 8 header: its odd contacts are bits 7-0 (bit 7 on
contact 1, bit 0 on 15), and its even contacts are +5 V, so a switch (or a jumper) goes across a pair.  RN5 pulls each
bit down (10K), and U28 (74ACT541) puts them on D0-D7 for the read: **a closed switch reads 1**, an open one 0.  The
switches are there for programs to read; the hardware gives them no meaning.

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

A 14.31818 MHz oscillator (Y1, in an 8-pin DIP can) clocks **U29**, a GAL (`clk.pld`, an ATF22V10C-7) that makes every
clock on the board but the serial port's.  U29's clocks are registered: each changes on Y1's rising edge, one *tick*
(69.8 ns) at a time.  The serial port has an oscillator of its own, Y2.  On a 1.8D board Y1 is a crystal, in an
oscillator on a 74ACT14 (1.8D's U39), and a 74F191 (1.8D's U40) divides it: one of four jumpers, J5-J8, picks the CPU's
clock from 0.89, 1.79, 3.58 (J7, as built) and 7.16 MHz, and every device runs on it.

| Clock | Frequency | Goes to |
| :---- | :-------- | :------ |
| `PHI2` | 7.16 MHz; one 3.58 MHz cycle for a slow access; 3.58 MHz in slow mode and during DMA | The CPU (through U11A and R19), U8, U9, U27, the slots |
| `PHI1` | `PHI2` inverted | The slots |
| `VIA_PHI2` | 7.159 MHz, steady | The VIA (U2), U47 |
| `IO_PHI2` | 3.580 MHz, steady | The ACIA (U3) |
| `SND_CLK` | 3.580 MHz, steady (the same clock as `IO_PHI2`) | The YM2151's clock; the slots |
| `HS_CLK` | 14.318 MHz | The slots (Y1's output, through U11C) |
| `SER_CLK` | 1.8432 MHz (Y2) | The ACIA's clock (XTAL1); the slots |

* **The CPU runs at 7.16 MHz.**  A fast cycle is a tick low and a tick high, 140 ns: memory (task RAM, the RAM window,
  both ROMs), the VIA, the system port, and slot 0's ports with J5.
* **Slow accesses.**  An access to the rest of `$FF10-$FFEF` (the ACIA, the YM2151, the slots' ports) is slow.  At the
  end of the cycle's first tick U29 looks at the address (U8's `nIOU` and A4-A7); for a slow one it holds PHI2 low
  until `IO_PHI2` rises, and lets it fall with `IO_PHI2`.  So the access ends with exactly one 3.58 MHz high phase, the
  cycle those parts and cards get on a board running at 3.58 MHz, and takes 4 or 6 ticks in place of 2.  `nIO_S` and
  the port selects are gated with PHI2, so a card's select is active only in that high phase.
* **Slow mode.**  With `W7` set (`W`'s bit 7), every cycle is slow: PHI2 is a steady 3.58 MHz, the board as it would
  be at 3.58 MHz throughout, but for the VIA's clock.  U29 takes `W7` as `VIA_PHI2` falls and uses it from the next
  cycle, so no phase of PHI2 is ever cut short: software can change speed at any time.  `W7` powers up at random; the
  BIOS sets it.
* **J5, slot 0 fast.**  Fitted, it pulls U29's `nVFAST` low, and slot 0's ports (`$FF20-$FF3F`, the Vera X card's) get
  fast cycles too: one 70 ns access for the VERA, as the X16 gives it a 62.5 ns one at 8 MHz.  Take it off to run
  slot 0 slow, if a card there can't keep up.  R31 pulls `nVFAST` up.
* **The VIA's clock** is `VIA_PHI2`, a steady 7.16 MHz in both modes: its timers count the same rate whatever the
  CPU's speed, and its shift register runs at 3.58 MHz.  Its selects come from the address without PHI2 (CS2B U8's
  `nIOU`, CS1 U29's `VIA_EN`), so they're ready before `VIA_PHI2` rises.  In slow mode and during DMA, `VIA_EN` lets the
  VIA see only the `VIA_PHI2` pulse that ends the CPU's cycle: each access is one access to the VIA, never two (a
  second would clear its interrupt flags, or lose a shift).  So U2 must be a WDC W65C22 (-14): a Rockwell R65C22 is a
  4 MHz part.
* **The ACIA** runs on `IO_PHI2`, and the YM2151 on `SND_CLK`, the same 3.58 MHz.  The ACIA's baud rates come from
  `SER_CLK`, Y2's 1.8432 MHz, the frequency its table is made for, so every rate is exact.  (On a 1.8D board
  `SER_CLK` is Y1 divided by 8, 1.790 MHz: [the quirks](quirks.md#the-serial-ports-clock).)
* **The timing.**  `board/PLAN-2.0A-CLOCK.md` works out every path at 7.16 MHz with the stated parts (the GALs' -7
  grade, 55 ns task RAM and ROMs, the memory cards' 10 ns chips, the WDC VIA's 14 MHz figures): each has some time to
  spare.  No 2.0A board has run yet.  On a 1.8D board, 3.58 MHz is the fastest speed shown to work: at J8's 7.16 MHz the
  bank registers, the decoders and the RAMs don't make the shorter cycle, and the power-on self test fails nearly
  every RAM test (measured); nor could its YM2151 keep up, with no slow accesses to give it its cycle.
* **DMA stops the CPU.**  The CPU's PHI0 input is `PHI2` gated by `DMAB` (U11A), so a card pulling `DMAB` low stops
  the CPU (the W65C02S is fully static).  During DMA, PHI2 follows `IO_PHI2`, 3.58 MHz, and after it the CPU's first
  cycle is a slow one.
* **The selects are gated with PHI2**, inside the GALs: each is active only while PHI2 is high, but for task
  RAM's (CPU A15 itself), the RAM window's and the paged ROM chips' (above), whose RAMs and ROMs wait for their strobes
  instead, and the VIA's.  (On a 1.8D board task RAM's strobes don't wait for PHI2 either: [the
  quirks](quirks.md#task-ram-isnt-timed-by-phi2).)
* **`PHI1`**, the inverse of `PHI2`, is made by U29 on the same tick, for the slots alone: nothing on the board uses
  it.  It's a GAL's output, so its highs are TTL levels (2.4 V at least).  (On a 1.8D board 1.8D's U22, a 74ACT240,
  makes it, and it qualifies the decoding.)
* **The terminations.**  Each clock leaves its driver through a 22 ohm resistor (R23 `HS_CLK`, R24 `SND_CLK`, R25
  `SER_CLK`, R26 `PHI2`, R27 `PHI1`, and R19 for the CPU's own clock from U11A): a clock's driver is the net `X_SRC`,
  and the board and the slots see `X`.  (1.8D has R23-R27 alone; its R22, 330 ohms, limits the crystal's drive.)

---

## Reset, power and the bus

**Power** comes from an ATX-24 connector (J11):

* +5 V for the logic, +3.3 V for the slots, and +12 V and -12 V for the audio op-amps and the slots.
* **Three resettable fuses** guard what leaves the board: F1 (2 A) the slots' +3.3 V (pin 9, the net `+3.3VF`), F3
  (0.5 A) the slots' +12 V (pin 17, `+12VF`), and F2 (0.7 A) the +5 V that goes out on cables (`+5VF`: the SPI
  headers' pin 5, J27 pin 2, the SP720 and the front panel's J10 pin 8).  A short on a card or a cable trips its fuse,
  which resets itself once the short's gone.  The op-amps take their +12 V before F3.
* +5 V standby is brought out as `+5VA`, but it only reaches a capacitor, C51: nothing uses it.
* **BT1**, a CR2032 cell in a holder, keeps the time chip (U22) counting while the power's off.
* ATX pin 20 (-5 V, on older ATX 1.x supplies) isn't connected.  **On a 1.8D board** it feeds the slots' pin 9, where
  2.0A has +3.3 V; and 1.8D has no fuses.  So a card that takes -5 V from pin 9 must not go in a 2.0A slot.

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
  bus](devices.md#the-spi-bus)).  It **doesn't** reset the pseudo-registers (the speed, `W7`, among them), the bank
  registers or any RAM: the boot code sets those.  U29 needs no reset: from any state its clocks are in step within six
  ticks.

**The bus:**

* **`RDY`** is pulled up by R22 (3.3K).  The W65C02S drives RDY low itself while it waits in `WAI`, so RDY must never be
  driven high directly.  (1.8C had a jumper, J4, for the pull-up; 1.8D has a 10K resistor, 1.8D's R28, instead.)
* **`BE`**, the bus enable, is pulled up, and on the slots.
* **DMA:** a card pulls **`DMAB`** low to take the bus.  That stops the CPU's clock and turns off the address buffers
  (U18, U44, 74F541) and the data transceiver (U20, 74ACT245), and U47 lets go of the R/W line, which R18 then holds
  high; the card then drives the address and data buses itself, in step with `IO_PHI2`.  A card changes `DMAB` just
  after PHI2 falls, and it must settle within 60 ns.  (On a 1.8D board: 1.8D's U58, U60, U59 and U61, a 74F125.)
  Nothing uses DMA yet.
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
| Address decoding | U8, U9 ATF22V10C-7 (GALs); U11 74ACT08 (the CPU's clock gate, IRQB, `HS_CLK`); U19 74LS154 (the I/O ports); U27 ATF22V10C-7 (a GAL: the BIOS ROM's address, the RAM window's strobes) |
| Pseudo-registers | U12-U15 74F543; U26 74F139 (which one is read, and `$FFF4`) |
| Switch register | U28 74ACT541; RN5; J8 |
| Bank registers | U16, U39 CY7C199C; U17, U40 74ACT541; U23 74LS154 (the module select); U24 74F138 (the paged ROM's chip select) |
| Memory slots | J1, J2, J6, J7; U21 74F541 (their buffer); U25 74ACT157 (`T` or `U` on A13-A16) |
| Interrupts | U10 ATF22V10C (a GAL: the priority encoder); U45 74F157; U46 CY7C199C (the vector RAM); RN2, RN3 pull-ups |
| Task RAM | U7 HM628512 |
| Shared RAM | Memory slot 0's chip 0 (a CY7C1069G on the memory card) |
| Paged ROM | U30-U37 SST39SF040 |
| BIOS ROM | U6 SST39SF040 (PLCC-32) |
| Clocks | Y1 14.31818 MHz oscillator; U29 ATF22V10C-7 (a GAL); Y2 1.8432 MHz oscillator (the ACIA's) |
| Time | U22 MCP7940N; Y3 32.768 kHz crystal; BT1 (a CR2032) |
| Reset, power | U43 DS1813-5; F1-F3 resettable fuses |
| VIA, SPI | U2 W65C22 (-14); U4 74F138 (the SPI device select); U47 (the SPI glue) |
| Serial | U3 W65C51N; U5 MAX232 |
| Sound | U38 YM2151; U41 YM3012; U42 TL074; IC1 NJM4556A (the mixer) |

On a 1.8D board the decoding, the pseudo-registers, the bank registers, the interrupts and the clock are 74-series
chips that 2.0A no longer has (1.8D's U8-U10, U12-U18, U20, U22, U39, U40, U44, U48-U57, U61 and IC1-IC8), the shared
RAM is on the board (1.8D's U25, U27-U29, with U26A), its modules are on daughter cards on the headers J1 and J2, and
some of the rest have other numbers (1.8D's U58-U60 are 2.0A's U18, U20 and U44, and 1.8D's IC9 is IC1): [the
quirks](quirks.md#what-changed-from-18d-to-20a) list them.  [The parts](parts.md) has every part, with its value and
package.
