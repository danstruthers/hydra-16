# The quirks

What the board does that you wouldn't expect.  None of it matters to a program that goes through the system's calls:
the kernel and the build allow for all of it.  It matters when you write your own kernel, trace a fault to a chip, or
design a card.

## Contents

1. [The crossed bank bits](#the-crossed-bank-bits)
2. [The paged ROM's swapped halves](#the-paged-roms-swapped-halves)
3. [Registers that power up random](#registers-that-power-up-random)
4. [Write-only bank registers](#write-only-bank-registers)
5. [Changing W changes the code](#changing-w-changes-the-code)
6. [Interrupts: XOR 7, and no masks](#interrupts-xor-7-and-no-masks)
7. [No wait states](#no-wait-states)
8. [The serial port's clock](#the-serial-ports-clock)
9. [The YM2151's timer B](#the-ym2151s-timer-b)
10. [The clock chip in task F's RAM](#the-clock-chip-in-task-fs-ram)
11. [Only slot 0's audio is mixed](#only-slot-0s-audio-is-mixed)
12. [The power rails](#the-power-rails)
13. [The schematic's own quirks](#the-schematics-own-quirks)
14. [What changed from 1.8C to 1.8D](#what-changed-from-18c-to-18d)
15. [What changed from 1.8D to 1.9A](#what-changed-from-18d-to-19a)

---

## The crossed bank bits

On the board, one pair of bank bits trades places between the bank registers and the memory, in **both** bank
registers (`$00` for RAM, `$01` for ROM): **bits 2 and 3**.  Data bit 2 drives `RAMB3`/`ROMB3`, and bit 3 drives
`RAMB2`/`ROMB2`: the registers' buffers, U17 and U40, take D3 and D2 crossed.  Bits 4 to 7 reach the memory straight.
So a bank number's bit 5 is chip-select bit 0, bit 6 is bit 1 and bit 7 is bit 2, and chip k in the decoder's order
holds banks 32k to 32k + 31.  1.9A crosses bits 2 and 3 as 1.8D does, so that the same ROM images serve both.

On a 1.8D board the crossing is at the low nibbles' 74LS219s (1.8D's IC1 and IC3).  Its drawing also has data bits 7
and 6 crossed into the high nibbles' chips (IC2 and IC4) *and* their outputs labelled `RAMB6`/`RAMB7` the other way
round, two crossings that cancel.  (So bits 6 and 7 were thought crossed too, until 2026-10-13, when the first ROM to
put files in a third chip read an empty socket on the board: bank `$40` reaches U34, bank `$80` nothing.)

So the bank a program selects as `b` is the hardware's bank `swap(b)`, with bits 2 and 3 exchanged.  It's always the
same memory for the same `b`, so **the software never needs to care**, with two exceptions:

* **Tracing a fault to a chip.**  Shared bank IDs `$F4-$F7` are on **U28**, and `$F8-$FB` on **U27** (not the other way
  round).  IDs whose bits 2 and 3 are equal (`$F0-$F3`, `$FC-$FF`) aren't affected, and a memory card answers the
  module number it's jumpered as (bits 4 to 7 are straight).
* **Building a ROM image.**  Paged ROM bank `b` sits at bank `swap(b)` in the chips: within a chip, banks 4-7 and 8-11
  change places.  The build (`base/tools/romimg.js`) writes the chips' view, and the emulator (`base/sim/lib/machine.js`)
  reads it the same way, so a `promN.bin` is burned as it is, and chip k (U31, U32, U34 ... in the architecture's
  table) holds banks 32k to 32k + 31.

The schematic shows the board as it is; don't "fix" it, or every ROM image would have to change.

---

## The paged ROM's swapped halves

The paged ROM's window, `$A000-$DFFF`, is 16K: CPU A13 picks the half.  But in the window, `$A000-$BFFF` has A13 = 1 and
`$C000-$DFFF` has A13 = 0, and A13 goes to the chips unchanged.  So **CPU `$A000` reads the chip's offset `$2000` in the
bank, and CPU `$C000` its offset `$0000`**: each bank's two halves are swapped in the chip.

The build writes each bank's halves swapped, so the CPU sees them in order.  Anything else that writes a paged ROM image
must do the same.

---

## Registers that power up random

`T`, `U`, `V` and `W` are 74F543 registers, and the bank registers and the vector RAM are static RAMs (on a 1.8D board,
74F573 latches and 74LS219 RAMs): none has a reset.  They power up random, and **pressing reset doesn't change them**.
So:

* The CPU may start with any BIOS page in place.  That's why **every BIOS page starts with the reset code**, and every
  page's RESET vector points to it: it sets `W` to 0 first.
* The boot code sets `T`, `U` and `V`, every task's bank registers, and all 16 vectors, before it turns interrupts on.
* After a reset, RAM keeps what it had (it isn't cleared), which the hardware test and the debugger can use.

---

## Write-only bank registers

The bank registers `$00` and `$01` can't be read: a read of `$0000` or `$0001` comes from task RAM.  But a write goes to
both, so task RAM holds the same value, and a program reads its own bank selections back from there.  Only a DMA card
writing `$0000` or `$0001` could make the two differ.

---

## Changing W changes the code

`W` chooses the BIOS ROM's page at `$E000-$FFFF`, where the code that changes `W` is running.  After `STA W_REGISTER`
the next instruction comes from the new page, at the same address.  So code that changes `W` must be at the same
address, with the same bytes, on every page: the kernel's COMMON block at `$FD00` does all its page changes ([the
kernel](../03-base/kernel.md)).

---

## Interrupts: XOR 7, and no masks

* **The vector RAM's index is the line number XOR 7**: line 0's handler is in entry 7, line 7's in entry 0, line 8's
  in entry 15.  It's how the 74LS148s of a 1.8D board encode, and the GAL that does it on 1.9A (U10) encodes the
  same way; `hw.inc`'s `IRQ_INDEX(line)` does the arithmetic.
* **There's no mask register.**  Each line is wired straight to the encoders, so a device that holds its line low keeps
  interrupting until its handler quiets it.  A driver's handler must always clear its device's interrupt, and a device
  that can't be quieted quickly (an I2C device) must be polled instead of given a line.
* **Line 15 has no hardware**, so its entry is free for `BRK`: the kernel sets `V` to it.

---

## No wait states

`RDY` has only a pull-up: nothing on the board stretches a bus cycle.  Every device must answer within the CPU's cycle.
On a 1.8D board, at 7.16 MHz neither the YM2151 nor the RAM path (the bank registers, the decoders, the RAMs) can:
**3.58 MHz is the fastest speed shown to work** (at J8's 7.16 MHz the power-on self test fails nearly every RAM test:
measured 2026-10-13).  1.9A's RAM path is timed for 7.16 MHz, but no 1.9A board has run yet, and the YM2151 is still
too slow at that speed.  A card in a slot can pull
RDY low to add wait states of its own, but RDY must never be driven high (the W65C02S pulls it low during `WAI`): use an
open-collector output.

---

## The serial port's clock

The ACIA runs from 1.790 MHz, not the 1.8432 MHz its baud rates are made for, so every rate is **2.9% slow**: 9600 is
about 9,320, 115200 about 111,860.  Terminals accept it.  But at 115200, characters sent back to back have too little
margin, so the serial driver paces its sending by VIA timer 2, with idle bits between characters ([the
devices](devices.md#the-acia-65c51-and-the-serial-port)).

**The WDC W65C51N** has a hardware fault of its own: its "transmitter empty" status bit is always set and it never
interrupts for sending.  The BIOS ROM built for it (`bios_wdc.bin`) times each character instead, and tells the
paged ROM's serial drivers (`BIOS_ACIA`), which do the same.

---

## The YM2151's timer B

On the board, the YM2151's timer B didn't keep its period when it was re-armed every tick (its flag reset through
register `$14`, which seems to restart it): songs timed by it ran up to twice as fast, by a different amount each run.
So the sound driver times songs by the system's tick (VIA timer 1).  The hardware test's timer checks (one period from a
clean start) pass.

---

## The clock chip in task F's RAM

A DS1747 in U7's socket puts its clock's registers at the chip's top 8 bytes, which are task F's `$7FF8-$7FFF`.  So task
F's program must keep out of its own last 8 bytes, and only the kernel's `RTC` call should touch them.  The base and
HydraOS run their serial driver in task F, and keep its RAM below `$7F00`.

---

## Only slot 0's audio is mixed

Every slot has an audio pair (`SND_CL`, `SND_CR`, pins 26 and 24), but only **slot 0's** reaches the mixer, with the
YM2151's (and, on a 1.8D board, the line input, J29).  1.8C mixed all six slots' audio, each through a 10K resistor;
1.8D and 1.9A keep only slot 0's, R7 and R13, and on 1.9A R28 and R29 hold them at 0 V while the slot is empty.  A sound
card goes in slot 0, or brings its audio out on a connector of its own.

The mixer's inputs are DC-coupled: a card whose outputs sit at a DC level (a DAC biased at half its supply) should
couple them through a capacitor.

---

## The power rails

* **+3.3 V** comes in on the ATX connector (with a bulk capacitor, C55) and goes only to the slots' pin 9, through F1:
  nothing on the board uses it.
* **-5 V**, ATX pin 20, isn't connected.  **On a 1.8D board** it's slot pin 9, there only from an old ATX 1.x supply
  (newer ones leave the pin unconnected), and +3.3 V reaches only C55.  A card made to take -5 V from pin 9 must not
  go in a 1.9A slot.
* **+5 V standby** (`+5VA`) only reaches C51.
* **The fuses** (F1-F3, resettable) are on what leaves the board: the slots' +3.3 V and +12 V, and the +5 V on the
  SPI headers, J27 and the front panel.  The slots' +5 V is the board's own, unfused.  A 1.8D board has no fuses.

---

## The schematic's own quirks

Things in the KiCad files that don't match what's on the board, or look wrong but aren't:

* **J28 is a chip**, the SP720 ESD array, drawn with a DIP-16 socket's symbol.
* **The bus breakout card's labels** disagree with the main board's slot on two pins: J11 pin 3, "+5VA", is slot pin 9,
  **+3.3 V** (**-5 V** on a 1.8D board), and J7 pin 5, "!RWB", is **`DMAB`** ([the
  cards](cards.md#the-bus-breakout-card)).
* **J1 pin 4**, on the memory card connector, isn't connected.
* **`board/Mixer.kicad_sch`** is an old sheet that no other sheet uses: the mixer is on `Sound`.  And the `Buffers`
  sheet's title says "Buffers, SPI & Mixer", but it has the bus buffers and the SPI's glue, not the mixer.
* **The pseudo-registers' unused bits** (`T` and `U` 4-7, `W` 6-7, `V` 4-7) are latched and read back, but drive
  nothing: the software uses `V`'s top bits to remember a software interrupt's number.

---

## What changed from 1.8C to 1.8D

**Reliability changes only.**  The address map, the decoding, every register and every timing a program can see are
1.8C's, so the same ROMs and software run on both boards.  (`board/CHANGES-1.8D.md`, on the repository's `V1.8D`
branch, has the designer's notes.)  The part numbers in this section are 1.8D's.

**Parts swapped** (the same footprints and pinouts):

| Part | 1.8C | 1.8D | Why |
| :--- | :--- | :--- | :-- |
| U11 | 74F08 | 74ACT08 | It drives the CPU's clock input; the W65C02S wants a CMOS high (0.7 VDD), and an F part guarantees only about 2.5 V |
| U22 | 74F240 | 74ACT240 | It drives IRQB, PHI1, DMA and !RWB |
| U59 | 74F245 | 74ACT245 | It drives the CPU's data bus on every read |
| IC9 | LF353 | NJM4556A | The mixer drives the headphone jack: the LF353 current-limits into 16-32 ohm headphones and distorts; the 4556A drives about 70 mA |

**Parts added:**

| Part | Value | What |
| :--- | :---- | :--- |
| R22 | 330 ohms | Limits the crystal's drive (between U39's output, the crystal and C48) |
| R23-R27 | 22 ohms | Series terminations at the source of HS_CLK, SND_CLK, SER_CLK, PHI2 and PHI1 |
| R28 | 10K | A fixed pull-up on RDY, in place of 1.8C's jumper J4 |
| C86-C89 | 47 µF | Bulk capacitance on +5 V, spread over the board |
| C80-C85 | 100 nF | Decoupling at the YM2151, the YM3012, and the op-amps' supplies |
| R29 | 0 ohms | Joins the audio ground to the logic ground once, beside the YM3012 |
| C90, C91 | 10 µF | Keep the YM3012's 2.5 V out of the mixer |
| R30, R31 | 33 ohms | In series with each output: the op-amp stable into a cable, safe from a shorted plug |
| C92, C93 | 220 µF non-polar | AC-couple each output to the jack |
| R32, R33 | 10K | Hold the jack's side of C92/C93 at 0 V, so a plug going in doesn't click |
| RN4 | 10K x 8 | Pull-ups on D0-D7: a read nothing answers gives `$FF` |
| J30 | 1 x 3 header | The ACIA's CTS: 1-2 from the RS-232 line (as 1.8C), 2-3 always clear |

**Parts removed:** J4 (the RDY jumper: R28 instead), and the mixer inputs for slots 1-5 ([above](#only-slot-0s-audio-is-mixed)).

**Wiring:**

* The headphone jack (J26) has left on its tip and right on its ring, the usual way.  1.8C had them swapped.
* The power LED (J10 pin 12) is lit from +5 V through R2, not from the ATX supply's PWR_OK (a logic signal, not meant to
  drive an LED).
* ATX pin 20 feeds the slots' -5 V pin.
* U26's unused second half has its inputs tied, and U22's spare inputs are grounded.
* The unused pins are marked no-connect.

**What software sees:** only that a read of an empty slot or an unused I/O port gives `$FF` every time, instead of
whatever the bus last held.  Nothing relied on that.

**At 7.16 MHz**, ACT parts are a few ns slower than F parts; the faster clock fails on 1.8D with the stated parts
(POST's RAM tests): 3.58 MHz is the fastest valid speed.

---

## What changed from 1.8D to 1.9A

**The same machine to a program.**  The address map, the selects, every register, the IRQ priorities and vectors, and
the crossed bank bits are 1.8D's, so the same ROMs and software are meant to run on both boards.  The one thing new to
software is the SPI bus's shift register path ([the devices](devices.md#the-spi-bus)), which nothing uses yet.
`board/CHANGES-1.9A.md` is the designer's whole account: the timing, the renumbering, what was checked, and what to
check on the bench.  1.9A is designed, its GALs' fuse maps checked, and routed (December 2026); none has been made yet.

**Chips replaced** (1.8D's numbers on the left; 55 ICs became 48, and 25 74-series chips 18):

| What | 1.8D | 1.9A |
| :--- | :--- | :--- |
| The address decoding | U8, U9 (74LS260), U10 (74F20), U12 (74F86), U13, U16 (74F32), U14 (74F30), U15 (74F00), U20 (74F138), U56 (74F32) | U8, U9: GALs (ATF22V10C-7) |
| The IRQ priority encoder | U17, U18 (74LS148), U44 (74F00) | U10: a GAL |
| The inverters | U22 (74ACT240) | in U10 and U47, and U11B |
| The R/W buffer | U61 (74F125) | U47: a GAL, also the SPI's glue; and U8, U9 (the RAMs' strobes) |
| The bank registers | IC1-IC4 (74LS219) | U16, U39 (CY7C199C SRAMs), with U17, U40 (74ACT541) |
| The vector RAM | IC5-IC8 (74LS219) | U46 (a CY7C199C) |
| `T`, `U`, `V`, `W` | U48-U55 (74F573 and 74F541), U57 (74F02) | U12-U15 (74F543) |
| The clock | Y1 (a crystal), U39 (74ACT14), U40 (74F191) | Y1 (an oscillator can), U22 (74ACT161) |

**Renumbered:** 1.8D's U58, U59 and U60 (the bus buffers) are U18, U20 and U44; IC9 (the mixer) is IC1; J30 (the CTS
jumper) is J4; and some capacitors and resistors, among them the audio output's (1.8D's C90-C93 and R29-R33 are C21,
C22, C59, C65, R1 and R8-R11).  `board/CHANGES-1.9A.md` has the whole table.  Every other part keeps its number.

**Wiring:**

* The RAMs' write and read strobes, `RWB_M` and `!RWB_M`, are gated with PHI2, and the RAM window's select follows
  the address: no two RAMs drive the data bus at once as the address changes.
* The ROMs' chip enables follow the address and their output enables wait for PHI2 (1.8D: the other way round).
* The data transceiver keeps driving the bus through a write's hold time.
* The SPI bus can run through the VIA's shift register, CB1 its clock and CB2 its data (1.8D: not brought out).
* Slot pin 9 is **+3.3 V** through F1, not -5 V: ATX pin 20 isn't connected.  A card that takes -5 V from pin 9 must
  not go in a 1.9A slot.
* Fuses: F1 (the slots' +3.3 V), F2 (the +5 V on the SPI headers, J27 and J10) and F3 (the slots' +12 V); and each
  slot's +5 V and the slots' ±12 V decoupled (C83-C98).
* The line input (1.8D's J29, with its R6 and R19) is gone.  The sound section gained C75-C78 (RB, compensation, the
  summers' roll-off) and C79-C80 (bulk), and R28-R29 hold slot 0's audio inputs when the slot is empty.
* GNDA meets GND only at R1 (1.8D: at its R29 and at the ATX connector).
* Pull-ups on CA1 (RN1) and `nSPI_CS` (RN3); R22, `RDY`'s pull-up, is 3.3K (1.8D's R28, 10K); R30 holds ~CTS on when
  J4 has no jumper; R31 holds `PHI2_SRC` low when no clock jumper is fitted; R18 holds R/W high during DMA.
* 22 ohms (R19) in series with the CPU's clock; R6 and C81 filter the front panel's reset.
* U43 is a DS1813-5; U2 and U3 are WDC's W65C22N and W65C51N (1.8D's schematic named Rockwell's R65C22 and R65C51);
  the RAMs are 55 ns parts.

**The PCB** is still six layers, 304.8 x 243.8 mm, set up for JLCPCB's process (0.09 mm track and space): In1 the
+5 V plane, In2 GND, In3 signals with GNDA under the sound section, In4 the power strips.  The memory card's J2 sits
exactly where the card's own J2 is (10.12 x 61.50 mm from J1; 1.8D's was 10.16 x 61.73), and there's no ATX standoff
hole under J11: the silkscreen says NO CASE STANDOFF UNDER J11 (PS_ON).

**What software sees:** nothing new, until it uses the shift register.  The storage driver still bit-bangs the SPI
bus on both boards; the shift register's path, a change to the kernel's `T2_ON` (which writes the ACR) and the
emulator's shift register are still to do.
