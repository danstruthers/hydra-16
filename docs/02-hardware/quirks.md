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
7. [Slow accesses, and no wait states](#slow-accesses-and-no-wait-states)
8. [Task RAM isn't timed by PHI2 (1.8D)](#task-ram-isnt-timed-by-phi2)
9. [The serial port's clock](#the-serial-ports-clock)
10. [The YM2151's timer B](#the-ym2151s-timer-b)
11. [The YM2151's left and right swapped](#the-ym2151s-left-and-right-swapped)
12. [Only slot 0's audio is mixed](#only-slot-0s-audio-is-mixed)
13. [The power rails](#the-power-rails)
14. [The schematic's own quirks](#the-schematics-own-quirks)
15. [What changed from 1.8C to 1.8D](#what-changed-from-18c-to-18d)
16. [What changed from 1.8D to 2.0A](#what-changed-from-18d-to-20a)

---

## The crossed bank bits

On the board, one pair of bank bits trades places between the bank registers and the memory, in **both** bank
registers (`$00` for RAM, `$01` for ROM): **bits 2 and 3**.  Data bit 2 drives `RAMB3`/`ROMB3`, and bit 3 drives
`RAMB2`/`ROMB2`: the registers' buffers, U17 and U40, take D3 and D2 crossed.  Bits 4 to 7 reach the memory straight.
So a paged ROM bank number's bit 5 is chip-select bit 0, bit 6 is bit 1 and bit 7 is bit 2, and chip k in the
decoder's order holds banks 32k to 32k + 31.  2.0A crosses bits 2 and 3 as 1.8D does, so that the paged ROM's images
are laid out the same for both.

On a 1.8D board the crossing is at the low nibbles' 74LS219s (1.8D's IC1 and IC3).  Its drawing also has data bits 7
and 6 crossed into the high nibbles' chips (IC2 and IC4) *and* their outputs labelled `RAMB6`/`RAMB7` the other way
round, two crossings that cancel: bank `$40` is in U34, the third chip, there too.

So the bank a program selects as `b` is the hardware's bank `swap(b)`, with bits 2 and 3 exchanged.  It's always the
same memory for the same `b`, so **the software never needs to care**, with two exceptions:

* **Tracing a fault to a line.**  In the RAM window, bank bit 2 is `RAMB_M3`, a memory slot's contact 30, and bit 3
  is `RAMB_M2`, contact 28: the hardware test names the line by the slot's ([the
  architecture](architecture.md#the-ram-window)).  Each module, and the shared RAM, is one chip, so the crossing only
  moves banks about inside it; and a module is where the slot table puts it (bits 4 to 7 are straight).  On a 1.8D
  board, whose shared RAM is four chips, bank IDs `$F4-$F7` (shared bank IDs `$x4-$x7`) are on **1.8D's U28**, and
  `$F8-$FB` (`$x8-$xB`) on **U27**, not the other way round; IDs whose bits 2 and 3 are equal (`$F0-$F3`,
  `$FC-$FF`) aren't affected, and a memory daughter card answers the module number it's jumpered as.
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

* The CPU may start with any BIOS page in place at `$E000-$EFFF`, and at either speed (`W7`).  The vectors and the
  reset code are in the fixed page at `$F000-$FFFF`, which `W` doesn't move, so they're always there; both speeds are
  safe for every part, and the reset code sets `W` first.  (On a 1.8D board `W` pages all of `$E000-$FFFF`: that's
  why **every 1.8D BIOS page starts with the reset code**, and every page's RESET vector points to it: it sets `W` to 0
  first.)
* The boot code sets `T`, `U` and `V`, every task's bank registers, and all 16 vectors, before it turns interrupts on.
* After a reset, RAM keeps what it had (it isn't cleared), which the hardware test and the debugger can use.

---

## Write-only bank registers

The bank registers `$00` and `$01` can't be read: a read of `$0000` or `$0001` comes from task RAM.  But a write goes to
both, so task RAM holds the same value, and a program reads its own bank selections back from there.  Only a DMA card
writing `$0000` or `$0001` could make the two differ.

---

## Changing W changes the code

`W` chooses the BIOS ROM's page at `$E000-$EFFF`.  Code there that writes `W` has its next instruction fetched from
the new page, at the same address.  So the kernel changes pages from the fixed page at `$F000-$FFFF`, which `W` never
moves: its common code is there, the IRQ entry and exit and the far call between pages ([the
kernel](../03-base/kernel.md)).

`W`'s bit 7 is the CPU's speed, not a page line, so a write to `W` keeps bit 7 as it was (`W` reads back): a page
change that wrote it 0 would put the CPU at 7.16 MHz, and one that wrote it 1 at 3.58.

On a 1.8D board `W` pages all of `$E000-$FFFF`, where the code that changes `W` is running.  So code that changes
`W` must be at the same address, with the same bytes, on every page: every page of the build's image has a copy of the
fixed page at `$F000-$FFFF`, where the kernel does all its page changes.

---

## Interrupts: XOR 7, and no masks

* **The vector RAM's index is the line number XOR 7**: line 0's handler is in entry 7, line 7's in entry 0, line 8's
  in entry 15.  It's how the 74LS148s of a 1.8D board encode, and the GAL that does it on 2.0A (U10) encodes the
  same way; `hw.inc`'s `IRQ_INDEX(line)` does the arithmetic.
* **There's no mask register.**  Each line is wired straight to the encoders, so a device that holds its line low keeps
  interrupting until its handler quiets it.  A driver's handler must always clear its device's interrupt, and a device
  that can't be quieted quickly (an I2C device) must be polled instead of given a line.
* **Line 15 has no hardware**, so its entry is free for `BRK`: the kernel sets `V` to it.

---

## Slow accesses, and no wait states

`RDY` has only a pull-up: nothing on the board holds the CPU with it.  The board slows its slow parts by stretching
PHI2 instead: U29 gives every access to `$FF10-$FFEF` (the ACIA, the YM2151 and the slots' ports; slot 0's are fast
with J5) one 3.58 MHz cycle, 4 or 6 ticks of Y1 in place of a fast cycle's 2 ([the
architecture](architecture.md#clocks)).  So:

* **A program can't count cycles across a slow access.**  A loop that touches the ACIA, the YM2151 or a card runs a
  little slower than its instructions' cycles say, by an amount that depends on where the 3.58 MHz clock was.  Time
  things with the VIA's timers, whose clock is a steady 7.16 MHz.
* **Cards see a 3.58 MHz bus in their own accesses**, with PHI2 at 7.16 MHz between them.  A card that needs a steady
  clock (a 65C22 counting time) takes `SND_CLK` (slot pin 22): every slow access's high phase is one of its high phases.
* Every other device answers within a 7.16 MHz cycle: `board/PLAN-2.0A-CLOCK.md` has the timing, and no 2.0A board
  has run yet.

On a 1.8D board nothing stretches a cycle, and at 7.16 MHz neither the YM2151 nor the RAM path (the bank registers,
the decoders, the RAMs) can keep up: **3.58 MHz is the fastest speed shown to work there** (at J8's 7.16 MHz the
power-on self test fails nearly every RAM test).

A card in a slot can pull RDY low to add wait states of its own, but RDY must never be driven high (the W65C02S pulls
it low during `WAI`): use an open-collector output.

---

## Task RAM isn't timed by PHI2

On a 1.8D board every other select is active only while PHI2 is high (the decoders are qualified by `PHI1`), but task
RAM's isn't.  U7's ~CE is CPU A15 itself, and its ~WE is `RWB_M`, the CPU's R/W through a buffer (U61), with
`!RWB_M` its ~OE: so U7 is selected and written for as long as A15 and R/W are low, whatever PHI2 is doing.  A write
cycle may disturb task RAM while the address settles.

On a 2.0A board U7's ~CE is still A15 itself, but its ~WE and ~OE are strobes from the GALs U8 and U9, low only while
PHI2 is high.

---

## The serial port's clock

The ACIA's baud rates come from Y2, an oscillator of its own at 1.8432 MHz, the frequency the ACIA's table is made for,
so every rate is exact.  Its bus clock is `IO_PHI2`, a steady 3.58 MHz, whatever the CPU's speed.

**On a 1.8D board** the ACIA runs from 1.790 MHz (Y1 divided by 8), so every rate is **2.9% slow**: 9600 is about
9,320, 115200 about 111,860.  Terminals accept it.  But at 115200, characters sent back to back have too little
margin, so the serial driver paces its sending by VIA timer 2, with idle bits between characters ([the
devices](devices.md#the-acia-65c51-and-the-serial-port)), on both boards.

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

## The YM2151's left and right swapped

The YM2151's two outputs come out of the jack the wrong way round, on a 2.0A board and a 1.8D alike.  The YM3012 (U41)
makes the chip's two channels: **CH1**, the chip's left (the L bit, bit 6 of a channel's register `$20`-`$27`), and
**CH2**, its right (the R bit, bit 7).  On the board CH1 goes through U42's third op-amp, C22 and R4 to IC1's second
summer, which drives `AUDIO_R`, the jack's ring; and CH2 through U42's fourth op-amp, C21 and R5 to IC1's first
summer, `AUDIO_L`, the jack's tip.  (On a 1.8D board C22 is C91, C21 is C90 and IC1 is IC9.)  So **a channel the chip
plays on the left is heard on the right**, and the other way round.

* **On the chip itself,** a channel's register `$20 + ch` bits 7-6 at `01` (`$40`, L) play on the **right** speaker,
  `10` (`$80`, R) on the **left**, `11` on both, `00` on neither (bits 5-0 the feedback and the algorithm).  A
  program that writes the chip's ports itself (`YM_REG`, `YM_DATA`) has to cross them.
* **The sound driver makes up for it,** by default.  Its setting `fmswap`, on as it starts, swaps the L and R bits of
  every `$20 + ch` it writes to the chip, whatever asked for it: `pan CH left` (`SND_PAN_LEFT`, HyForth's `1 snd-pan`,
  hylang's `:left`, C's `snd_pan`, BASIC's `SOUND "pan 0 left"`), MML's `p l`, a patch, a song's registers written
  to `/dev/snd`.  So through the driver `left` (and the L bit) is the left speaker on the YM2151's channels, 0-7, as on
  the PSG's, 8-23; `/dev/snd` reads the bits back as they were written.
* **A board with them straight** (a later revision) wants it off: `echo fmswap off >/dev/sndctl` (`cat /dev/sndctl`
  says `fmswap on` or `fmswap off`).  To keep it off across boots, build the ROM with `YM_LR_SWAPPED = 0` in
  `base/include/hw.inc`, the board's facts the driver starts from; or give your login shell a profile of your own on a
  card that sets it ([the shell's profile](../05-rc.md#how-a-shell-starts-the-profile)): for HyForth's, a copy of
  `/rom/lib/forth/profile.fs` at `/sd/0/lib/forth/profile.fs` with
  `s" /dev/sndctl" w/o open-file throw  dup s" fmswap off" rot write-file throw  close-file throw` added.
* Only the YM2151 is swapped.  Slot 0's audio (`SND_CL0` to the left summer, `SND_CR0` to the right: the Vera X's
  PSG and PCM) comes out on its own side, and so does a 1.8D board's line input (J29: pin 1 left, pin 2 right).  So a
  PSG voice's bit 6 (`$40` in its register 4*v* + 2) is the left speaker; the driver leaves the PSG's bits alone.
* The emulator crosses them the same way (`base/sim/lib/ym2151.js`), so a program sounds the same on both;
  `run.js --fm-straight` (the browser page's Setup has it too) is a board with them straight.

---

## Only slot 0's audio is mixed

Every slot has an audio pair (`SND_CL`, `SND_CR`, pins 26 and 24), but only **slot 0's** reaches the mixer, with the
YM2151's (and, on a 1.8D board, the line input, J29).  1.8C mixed all six slots' audio, each through a 10K resistor;
1.8D and 2.0A keep only slot 0's, R7 and R13, and on 2.0A R28 and R29 hold them at 0 V while the slot is empty.  A sound
card goes in slot 0, or brings its audio out on a connector of its own.

The mixer's inputs are DC-coupled: a card whose outputs sit at a DC level (a DAC biased at half its supply) should
couple them through a capacitor.

---

## The power rails

* **+3.3 V** comes in on the ATX connector (with a bulk capacitor, C55) and goes only to the slots' pin 9, through F1:
  nothing on the board uses it.
* **-5 V**, ATX pin 20, isn't connected.  **On a 1.8D board** it's slot pin 9, there only from an old ATX 1.x supply
  (newer ones leave the pin unconnected), and +3.3 V reaches only C55.  A card made to take -5 V from pin 9 must not
  go in a 2.0A slot.
* **+5 V standby** (`+5VA`) only reaches C51.
* **The memory cards' standby current**: the module selects are static, so every memory chip but the one selected
  waits in standby, at up to 40 mA each: some 0.6 A of +5 V with all four cards in.
* **The fuses** (F1-F3, resettable) are on what leaves the board: the slots' +3.3 V and +12 V, and the +5 V on the
  SPI headers, J27 and the front panel.  The slots' +5 V is the board's own, unfused.  A 1.8D board has no fuses.

---

## The schematic's own quirks

Things in the KiCad files that don't match what's on the board, or look wrong but aren't:

* **J28 is a chip**, the SP720 ESD array, drawn with a DIP-16 socket's symbol.
* **The bus breakout card's labels** disagree with the main board's slot on two pins: J11 pin 3, "+5VA", is slot pin 9,
  **+3.3 V** (**-5 V** on a 1.8D board), and J7 pin 5, "!RWB", is **`DMAB`** ([the
  cards](cards.md#the-bus-breakout-card)).
* **J6, J7 and J8 aren't clock jumpers**, as they are on a 1.8D board: 2.0A has none, and gives the numbers to memory
  slots 2 and 3 and the switch register's header.
* **The memory slots' sheet** is `MemorySlots.kicad_sch`, titled "Memory Slots and Switch Register": it has U26A and
  the switch register as well as the slots.
* **`board/Mixer.kicad_sch`** (revision 1.2B) is an old sheet that no other sheet uses: the mixer is on `Sound`.
  Its part names (R4-R7 and RN4 among them) clash with the board's; ignore it.  And the `Buffers` sheet's
  title says "Buffers, SPI & Mixer", but it has the bus buffers and the SPI's glue, not the mixer.
* **The pseudo-registers' unused bits** (`T`, `U` and `V` 4-7) are latched and read back, but drive nothing: the
  software uses `V`'s top bits to remember a software interrupt's number.
* **The `.csv` parts lists are old boards'.**  `board/hydra-16-1.8D.csv` is 1.8D's, and `board/hydra-16.csv` is from
  before 1.8C: neither is 2.0A's.  [The parts](parts.md) is made from the schematics themselves.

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

* The headphone jack (J26) has left on its tip and right on its ring, the usual way.  1.8C had them swapped.  (The
  YM2151's own two channels still reach the mixer crossed: [above](#the-ym2151s-left-and-right-swapped).)
* The power LED (J10 pin 12) is lit from +5 V through R2, not from the ATX supply's PWR_OK (a logic signal, not meant to
  drive an LED).
* ATX pin 20 feeds the slots' -5 V pin.
* U26's unused second half has its inputs tied, and U22's spare inputs are grounded.
* The unused pins are marked no-connect.

**What software sees:** only that a read of an empty slot or an unused I/O port gives `$FF` every time, instead of
whatever the bus last held.  Nothing relied on that.

**At 7.16 MHz**, ACT parts are a few ns slower than F parts; the faster clock fails on 1.8D with the stated parts
(POST's RAM tests): 3.58 MHz is the fastest valid speed.

### HydraOS on a 1.8C board

**A 1.8C takes 1.8D's images**: `bios18_wdc.bin` or `bios18_rockwell.bin` in U6, by the serial chip in U3, and the
same `prom0.bin`, `prom1.bin` and `prom2.bin` (and the game's `gamerom.bin`) as every board, all from one build ([programming the
ROMs](building.md#programming-the-roms)).  Wherever these documents say "on a 1.8D board", a 1.8C is the same, but for
the changes above and these:

* **J4 is the RDY pull-up: fit it.**  Nothing else holds the CPU's RDY high (1.8D has R28), and with RDY floating the
  CPU may stop, or never start.  It isn't 2.0A's J4, which is the CTS jumper.
* **The clock is J7** (3.58 MHz), with J5, J6 and J8 left off, as on a 1.8D.
* **The serial cable must carry pin 7, and the terminal must assert RTS.**  The ACIA's ~CTS always comes from the line:
  there's no jumper to hold it clear (1.8D's J30).  With a three-wire cable the Hydra sends nothing, and the terminal
  stays blank.
* **The headphones' left and right are swapped**, by the board's wiring.
* **A read nothing answers gives whatever the bus last held**, not `$FF`: there are no pull-ups on D0-D7.  HydraOS
  relies on neither.  The hardware test's `M`, for a RAM module that isn't there, may say that all eight data lines are
  wrong in place of "nothing answers".
* **The power LED is lit from the supply's PWR_OK**, so it may be dim, or dark with a supply that can't drive it.

U11, U22 and U59 can be changed for 1.8D's 74ACT08, 74ACT240 and 74ACT245 in the same sockets, which gives the CPU's
clock and data the levels it wants: worth trying on a 1.8C that starts only now and then.

The emulator has no 1.8C of its own: `--board 1.8D` stands for one.

---

## What changed from 1.8D to 2.0A

**Much the same machine to a program.**  The address map below `$E000`, the selects, the bank registers, `T`, `U` and
`V`, the IRQ priorities and vectors, and the crossed bank bits are 1.8D's.  What's new to software:

* **The BIOS ROM's pages are 4K**: the fixed page (page 0) always at `$F000-$FFFF`, with the vectors and the kernel's
  common code, and the page `W0-W6` pick at `$E000-$EFFF` (1.8D: 8K pages over all of `$E000-$FFFF`, by `W0-W5`).
* **The speed**: the CPU at 7.16 MHz, or 3.58 MHz with `W7` set; the ACIA, the YM2151 and the slots' ports in slow
  accesses; the VIA's timers counting a steady 7.16 MHz in both modes (1.8D: the CPU and every device at J7's
  3.58 MHz).
* **The serial port's rates are exact** (1.8D: 2.9% slow).
* **The time chip** is U22, an MCP7940N on the I2C bus at `$6F` (1.8D: none).
* **The switch register** at `$FFF4` (1.8D: not decoded).
* **The memory** is up to 15 modules on four memory cards in slots, the shared RAM on the first (1.8D: daughter cards
  stacked on headers, the shared RAM on the board).  The bank IDs are the same.
* **The SPI bus's shift register path** ([the devices](devices.md#the-spi-bus)), which the SD cards use (1.8D: bit-banged).

So a 1.8D board and a 2.0A board take their own BIOS ROM images.  2.0A was designed from 1.9A, a revision that was
designed but never made: `board/CHANGES-1.9A.md` (1.8D to 1.9A) and `board/CHANGES-2.0A.md` (1.9A to 2.0A) are the
designer's whole account, with the timing, the renumbering and what was checked, and `board/PLAN-2.0A-CLOCK.md` is
the clock's design.  2.0A is designed, its GALs' fuse maps checked, and its board routed (December 2026); none has been made
yet.

**Chips replaced** (1.8D's numbers on the left):

| What | 1.8D | 2.0A |
| :--- | :--- | :--- |
| The address decoding | U8, U9 (74LS260), U10 (74F20), U12 (74F86), U13, U16 (74F32), U14 (74F30), U15 (74F00), U20 (74F138), U56 (74F32) | U8, U9: GALs (ATF22V10C-7) |
| The IRQ priority encoder | U17, U18 (74LS148), U44 (74F00) | U10: a GAL |
| The inverters | U22 (74ACT240) | in U10, U29 and U11B |
| The R/W buffer | U61 (74F125) | U47: a GAL, also the SPI's glue; and U8, U9 (the RAMs' strobes) |
| The bank registers | IC1-IC4 (74LS219) | U16, U39 (CY7C199C SRAMs), with U17, U40 (74ACT541) |
| The vector RAM | IC5-IC8 (74LS219) | U46 (a CY7C199C) |
| `T`, `U`, `V`, `W` | U48-U55 (74F573 and 74F541), U57 (74F02) | U12-U15 (74F543) |
| The clock | Y1 (a crystal), U39 (74ACT14), U40 (74F191), J5-J8 | Y1 (an oscillator can), U29 (a GAL); Y2 (an oscillator can) for the ACIA |
| The shared RAM | U25, U27, U28, U29 (HM628512, SOP-32), U26A | Memory slot 0's chip 0, on the memory card |
| The memory card connectors | J1 (1 x 32), J2 (1 x 24) | J1, J2, J6, J7: memory slots 0-3 (40-contact card edge); U25 (74ACT157) and U27 (a GAL: their strobes) |
| The BIOS ROM's address | `W0-W5` straight to U6 | U27, from `W0-W6` |
| The time chip | none | U22 (MCP7940N), Y3, BT1 |
| (new) | | The switch register: U28 (74ACT541), RN5, J8 |

**Renumbered:** 1.8D's U58, U59 and U60 (the bus buffers) are U18, U20 and U44; IC9 (the mixer) is IC1; J30 (the CTS
jumper) is J4; and some capacitors and resistors, among them the audio output's (1.8D's C90-C93 and R29-R33 are C21,
C22, C59, C65, R1 and R8-R11).  1.8D's numbers U22, U25, U27-U29, J1, J2 and J5-J8 are other parts on 2.0A (the table
above).  `board/CHANGES-1.9A.md` and `board/CHANGES-2.0A.md` have the whole tables.  Every other
part keeps its number.

**Wiring:**

* The task RAM's and the vector RAM's write and read strobes, `RWB_M` and `!RWB_M`, are gated with PHI2; the memory
  slots' are U27's `nWOE` and `nWWE`, gated the same way, and their selects are static, from the RAM bank register
  alone: no two RAMs drive the data bus at once as the address changes.
* The ROMs' chip enables follow the address and their output enables wait for PHI2 (1.8D: the other way round).
* The data transceiver keeps driving the bus through a write's hold time.
* The clocks: U29 makes PHI2 (7.16 MHz, or 3.58 in slow mode and DMA, with slow accesses), PHI1, the VIA's steady
  `VIA_PHI2`, the ACIA's `IO_PHI2` and `SND_CLK`; J5 makes slot 0's ports fast; the VIA's selects are `nIOU` and
  `VIA_EN`, and `nIO_S` covers ports 1-14 alone (1.8D: one clock for everything, chosen by J5-J8; `nIO_S` all of
  `$FF00-$FFFF`).
* `SER_CLK` is Y2's 1.8432 MHz (1.8D: Y1 divided by 8).
* The switch register reads at `$FFF4`, through U26A.
* U22, the time chip, is on the I2C bus, with its crystal Y3 and its cell BT1; U7 is a plain 512K RAM.
* The SPI bus can run through the VIA's shift register, CB1 its clock and CB2 its data (1.8D: not brought out).
* Slot pin 9 is **+3.3 V** through F1, not -5 V: ATX pin 20 isn't connected.  A card that takes -5 V from pin 9 must
  not go in a 2.0A slot.
* Fuses: F1 (the slots' +3.3 V), F2 (the +5 V on the SPI headers, J27 and J10) and F3 (the slots' +12 V); and each
  slot's +5 V and the slots' ±12 V decoupled (C83-C98).
* The line input (1.8D's J29, with its R6 and R19) is gone.  The sound section gained C75-C78 (RB, compensation, the
  summers' roll-off) and C79-C80 (bulk), and R28-R29 hold slot 0's audio inputs when the slot is empty.
* GNDA meets GND only at R1 (1.8D: at its R29 and at the ATX connector).
* Pull-ups on CA1 (RN1) and `nSPI_CS` (RN3); R22, `RDY`'s pull-up, is 3.3K (1.8D's R28, 10K); R30 holds ~CTS on when
  J4 has no jumper; R31 is J5's pull-up; R18 holds R/W high during DMA.
* 22 ohms (R19) in series with the CPU's clock; R6 and C81 filter the front panel's reset.
* U43 is a DS1813-5; U2 is a WDC W65C22 (-14, for its 7.16 MHz clock) and U3 a WDC W65C51N (1.8D's schematic named
  Rockwell's R65C22 and R65C51); U6 is an SST39SF040; the task RAM is a 55 ns part.

**The PCB** is still six layers, 304.8 x 243.8 mm, set up for JLCPCB's process (0.09 mm track and space): In1 the
+5 V plane, In2 GND, In3 signals with GNDA under the sound section, In4 the power strips.  The four memory slots stand
in a row at the board's left edge, where 1.8D's shared RAM was, and the main board has no surface-mount parts.  There's
no ATX standoff hole under J11: the silkscreen says NO CASE STANDOFF UNDER J11 (PS_ON).
