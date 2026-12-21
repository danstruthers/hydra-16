# 2.0A: the clock and the CPLD (a plan, for review)

Nothing here is drawn yet. It covers the clock that software sets (14.32, 7.16 or 3.58 MHz), the speed of each part of
the memory map, and the CPLD that makes them, with the GALs and chips it takes over.

## In short

* **One master oscillator, 28.636 MHz** (Y1, eight times the colour-burst frequency). Every clock on the board comes
  from it: one *tick* is 34.9 ns.
* **The CPU's clock is 14.32, 7.16 or 3.58 MHz**, set by software. A cycle is 2, 4 or 8 ticks, half low, half high.
  After a reset it is 3.58 MHz, so a 2.0A board starts as a 1.9A board at 3.58 MHz does.
* **Memory runs at the CPU's clock**, with a *wait* (extra ticks on PHI2's high phase) for the parts that need one:
  the ROMs, the $FFFx registers, and any memory card that asks for one.
* **The VIA, the ACIA, the YM2151 and the six slots run on clocks of their own**, fixed while the CPU's changes: 3.58
  or 7.16 MHz, set by software (the ACIA and the YM2151 always 3.58 MHz). A CPU access to one of them waits for the
  device's clock and ends with it, so the device sees an ordinary bus cycle at its own rate.
* **A CPLD makes all of this**, an ATF1508AS (128 macrocells, PLCC-84 in a through-hole socket, programmed in place
  through a JTAG header). It takes over U8, U9, U26, U22 and U11, and the clock jumpers J5-J8.

## Why not pick each cycle's speed from its address

The plan you chose before was: the clock logic reads each cycle's address and stretches that cycle as its device needs.
Two things found since then make the plan above better:

* **The address comes too late for the VIA at 14.32 MHz.** At 14 MHz the W65C22 needs its chip select 10 ns before
  PHI2 rises. The W65C02S gives the address up to 30 ns after PHI2 falls, and PHI2 rises 34.9 ns after it falls. The
  CPLD would have to decide to hold PHI2 low by then; with its own clock-to-output (5 ns) and setup (6-7 ns) times
  it is about 6 ns short at worst case. It would work on most boards, not on every one.
* **The VIA's timers would stop counting time.** They count their PHI2. The kernel's tick (timer 1, free running,
  `TICK_LATCH`) and the serial driver's character timing for the WDC ACIA (timer 2) both assume a fixed PHI2. With
  per-cycle speeds the tick and the serial timing would drift with what the CPU happens to be doing.

With the devices on clocks of their own, the CPLD has a whole tick to decode the address before it commits to
anything, the VIA's timers count real time at any CPU speed, and a slot card sees the same bus as on 1.9A.

## The clocks

| Clock | Goes to | Rate | After reset |
| :-- | :-- | :-- | :-- |
| CPU (P_PHI0) | the CPU's φ0 | 14.32, 7.16 or 3.58 MHz, stretched by waits and I/O | 3.58 MHz |
| PHI2 | U27, and inside the CPLD | the CPU's; a DMA master's slot clock during DMA | 3.58 MHz |
| VIA_PHI2 | U2's φ2, U47 | 3.58 or 7.16 MHz, steady | 3.58 MHz |
| ACIA_PHI2 | U3's φ2 | 3.58 MHz, steady (WDC's tables stop at 4 MHz) | 3.58 MHz |
| SLOT_PHI2, SLOT_PHI1 | the slots' PHI2 and PHI1 (R26, R27) | 3.58 or 7.16 MHz, steady | 3.58 MHz |
| HS_CLK_SRC | the slots' HS_CLK (R23) | 14.318 MHz, as 1.9A | |
| SND_CLK_SRC | the YM2151, the slots' SND_CLK (R24) | 3.579545 MHz, as 1.9A | |

**An I/O access.** The CPU's cycle starts as usual. One tick later PHI2 rises; one tick after that the CPLD knows the
address (with about 20 ns to spare). If the address is the VIA's, the CPLD keeps the CPU's PHI2 high and waits for
the VIA's clock: it asserts the VIA's chip select a tick before the VIA's clock rises (34.9 ns, against the 10 ns
needed), and the CPU's PHI2 falls on the same tick as the VIA's. The CPU is static, so a long high phase costs it
nothing; the wait is at most one cycle of the device's clock. The ACIA works the same way, and so do the slots, with
nIO_S (and so U19's port selects) asserted only during the slot clock's high phase, as on 1.9A. The YM2151's strobes
span one high phase of a 3.58 MHz clock (139.7 ns, against the 100 ns its writes need), as on 1.9A at 3.58 MHz.

At 3.58 MHz with no waits, the CPU's cycles stay in step with the 3.58 MHz device clocks, and the board behaves exactly
as 1.9A does at 3.58 MHz (its J7 setting).

**DMA.** While DMAB is low, the CPU's clock stops (low), and PHI2, and so every memory strobe, follows the slot clock
the DMA master runs on.

## Timing at 14.32 MHz

Taken from WDC's W65C02S, W65C22 and W65C51N datasheets (14 MHz columns; the W65C51N's tables give only 2 and 4 MHz),
Infineon's CY7C1069G, SST's SST39SF0x0 and Microchip's ATF1508AS (the -10: 10 ns pin to pin, 5 ns clock to output).
The address buffers are taken as 6 ns and U20 (74ACT245) as 8 ns. Each margin is for the slowest path (address, or
/OE) and is to be checked again against the fitter's timing report.

| Region | Parts | Cycle | Margin |
| :-- | :-- | :-- | :-- |
| $0000-$7FFF task RAM | U7, a 10 ns SRAM | 2 ticks (69.8 ns) | about 5 ns |
| $8000-$9FFF RAM window | the memory cards (CY7C1069G-10) | 2 ticks | about 3.5 ns |
| $A000-$DFFF paged ROMs | SST39SF040-55 | 4 ticks (wait 2) | about 23 ns |
| $E000-$FEFF O/S ROM | U6, SST39SF040-55 | 4 ticks (wait 2) | about 23 ns |
| $FFF0-$FFFF registers | U12-U15 (74F543), U28, the vector RAM U46 | 3 ticks (wait 1) | about 25 ns |
| $FF00-$FF0F VIA | W65C22S-14 | its clock's high phase | select a tick early (10 ns needed) |
| $FF10-$FF1F ACIA | W65C51N-14 | a 3.58 MHz high phase | 70 ns |
| $FF40-$FF4F YM2151 | YM2151 | a 3.58 MHz high phase | as 1.9A |
| slot ports | cards | the slot clock's high phase | as 1.9A at that clock |

At 7.16 MHz nothing needs a wait (the ROMs' 4 ticks are the base cycle). The ZP bank registers (U16, U39,
CY7C199C-15) take their writes within an ordinary 2-tick cycle (/WE about 30 ns, data 12 ns ahead of its end).

**Two things to know:**

* **14.318 MHz is 0.2% over 14 MHz.** The W65C02S's 14 MHz figures ask for PHI2 35 ns low and 35 ns high; the CPLD
  gives 34.9 ns each. That is what a 14.318 MHz clock always meant; WDC's parts run well past 14 MHz in practice. The
  master can't be 28.0 MHz instead: the YM2151 must keep 3.579545 MHz, or every song plays out of tune.
* **The task RAM must be a 10 ns part** for 2-tick cycles. 1.9A's HM628512BLP-5 (55 ns) would need a wait of 2 ticks,
  like the ROMs.

## The registers

Three new registers in the FFF block, read and written, all zero after a reset. $FFF5-$FFF7 are free on 1.9A; V2.0's
clock register was at $FFF5.

| Address | Bits | What |
| :-- | :-- | :-- |
| $FFF5 | 1-0 | The CPU's clock: 0 3.58, 1 7.16, 2 14.32 MHz |
| $FFF5 | 3-2 | The VIA's clock: 0 3.58, 1 7.16 MHz |
| $FFF5 | 5-4 | The slots' clock: 0 3.58, 1 7.16 MHz, 2 1.79 MHz (for a slow card) |
| $FFF6 | 1-0 | The ROMs' wait, 0-3 ticks |
| $FFF6 | 3-2 | The task RAM's wait (U7, and $0000-$000F) |
| $FFF6 | 5-4 | The $FFF0-$FFFF registers' wait |
| $FFF7 | 7-0 | Each memory slot's wait, 2 bits a slot (J1 in bits 1-0 … J30 in bits 7-6) |

The CPLD tells a memory card's slot from the window's module number (RAMB4-RAMB7), which is set before the access, so
each slot can have its own wait. The kernel writes the waits first and then the clock: the code that does it runs from
the O/S ROM, which needs its wait before the clock goes up.

## The CPLD

**The part:** an ATF1508AS-10JU84 (in production, about $12; the -7 gives 2.5 ns more on the RAM paths if it can be
had) in a PLCC-84 socket. WinCUPL compiles it (Atmel's ATF1508 fitter comes with it). Programming is through a 2x5
JTAG header on the board: Microchip's ATDH1150USB, or any JTAG cable that plays SVF files (an FT232H board with
OpenOCD) after ATMISP turns the .jed into .svf. A TL866 or T48 can't program it.

**What it takes over:**

| Now | What it does | In the CPLD |
| :-- | :-- | :-- |
| U8 (deca.pld) | the first-stage decode, RWB_M, DDIR_S | yes |
| U9 (decb.pld) | the O/S ROM's /OE, the FFF strobes, the bank registers' strobes, the RAMs' /OE | yes |
| U26 (74F139) | the FFF reads, $FFF4 | yes |
| U22 (74ACT161), J5-J8 | the clock divider and the speed jumpers | yes |
| U11 (74ACT08) | P_PHI0 (PHI2 and DMAB), the HS_CLK buffer, the IRQB buffer | yes; IRQB wired straight to nIRQ (U10's output), to check |
| U19 port 0, 1 | the VIA's and ACIA's selects | yes (nVIA_CS, nACIA_CS, set a tick early) |

**What stays outside, and why:**

* **U27** (mem.pld): the O/S ROM's pages take 7 W inputs and 7 RA outputs, more pins than are left. It keeps PHI2
  from the CPLD for the window's strobes.
* **U10** (the IRQ encoder): 15 IRQ inputs.
* **U47** (the SPI glue): unchanged, but its PHI2 becomes the VIA's clock and its port-0 select nVIA_CS; its PHI1
  output is no longer used (the CPLD makes the slots' PHI1 from the slot clock).
* **U19, U23, U24** (the port, module and paged-ROM decoders): 15, 16 and 8 outputs. U23's and U24's inputs are
  static during an access, and U19's selects are timed by the slot clock, so their speed doesn't matter.

**Pins** (the PLCC-84 has 60 I/O pins with JTAG on, and 4 input-only pins):

| Signals | Pins |
| :-- | :-- |
| 28.636 MHz in, RESB (the registers' clear), DMAB, the CPU's own RWB (valid 7 ns sooner than the bus's) | the 4 input-only pins |
| A0-A15 | 16 |
| D0-D7 (the registers, read back) | 8 |
| RWB (the bus's, for DMA), RAMB4-RAMB7 (the slots' waits) | 5 |
| P_PHI0, PHI2, VIA_PHI2, ACIA_PHI2, SLOT_PHI2, SLOT_PHI1, HS_CLK_SRC, SND_CLK_SRC | 8 |
| nIO_S, nBRO_S, RWB_M, !RWB_M, DDIR_S, nOSR_S, nFFF0_W-nFFF3_W, nVEC_S, nZPR0_W, nZPR1_W, nFFF0_R-nFFF3_R, nFFF4_R | 18 |
| nVIA_CS, nACIA_CS | 2 |
| **Used** | **57 of 60**, and the 4 inputs |

So the CPLD can't take U27 or U10 as well, nor give each slot a clock of its own (six more pins).

## The parts

* **Added:** the ATF1508AS and its PLCC-84 socket; a 2x5 JTAG header; four or five 100 nF capacitors for its VCC pins.
* **Removed:** U8, U9, U11, U22, U26; J5-J8.
* **Changed:**
  * Y1 becomes a 28.63636 MHz oscillator.
  * U7 becomes a 10 ns SRAM: a CY7C1049G-10VXI (512K x 8, 5 V, SOJ-36, soldered), or the cards' CY7C1069G (TSOP-II-54,
    A19 and A20 on GND), so one SRAM is bought for both.
  * U2 and U3 are WDC's W65C22S6TPG-14 and W65C51N6TPG-14, as on your board now.

## Software

* **Starting up:** nothing changes. The board starts at 3.58 MHz, with every device clock at 3.58 MHz.
* **The clock:** the kernel sets the waits, then the CPU's clock, from a table for the parts fitted; a command (and
  system call) to read and set it, named alike in rc, C, hylang and HyForth. One switch on J31 could hold the board at
  3.58 MHz, as a safe mode.
* **Timing:** `TICK_LATCH` and the serial driver's timer 2 counts follow the VIA's clock, not the CPU's. They are
  1.9A's values while the VIA stays at 3.58 MHz. `CPU_CLOCK_MULT` (a build-time setting now) goes. Any delay loop
  that counts CPU cycles has to be found and timed with the VIA instead (I2C, the SD card's start-up, hwtest's clock
  test).
* **hwtest:** each CPU clock and wait, the device clocks, the new registers.
* **The emulator:** the registers, the waits, and the VIA's timers counting the VIA's clock rather than the CPU's
  cycles.
* **Speed:** code in RAM runs about four times as fast as on 1.9A at 3.58 MHz; code in the ROMs about twice as fast;
  the VIA and the slots as fast as their own clocks.

## How it would be checked

As the GALs are: the CPLD's equations in CUPL, and a JavaScript model of the clock's state machine run against them
cycle by cycle, for every region, CPU clock, device clock and wait, through resets and DMA, with the timing table
checked against the fitter's report. Then the schematic, ERC and the netlist, pin by pin.

## For you to decide

1. **The I/O on clocks of its own** (above), in place of choosing each cycle's speed from its address.
2. **One clock for all six slots.** A clock for each slot needs six more pins than the CPLD has left.
3. **Every wait set by software** (above), or the on-board waits fixed in the CPLD for the parts on the parts list,
   leaving only the memory slots' to software.
4. **U7:** the CY7C1049G-10VXI (SOJ-36), or the cards' CY7C1069G.
5. **A JTAG programmer:** the ATDH1150USB or an FT232H board, unless you have one that does the ATF15xx.
