# Hydra-16 V1.9A: what changed from 1.8D

Nine things:

* **The SPI bus can run through the VIA's shift register** (CB1 its clock, CB2 its data) in both directions, as well as
  bit-banged on port B as before. A byte takes at least 16 PHI2 cycles in the shift register (about 18-22 in a real
  loop), against some 130-145 bit-banged (a card block's loops; 220-300 a byte at a time). The direction comes from the VIA's own ACR, which the SPI glue copies off the
  bus, so no other VIA line is used: CA2 stays the user port's. With the shift register off (as at reset), the SPI is
  wired as 1.8D's.
* **GALs replace the glue logic:** the address decode, the IRQ priority encoder and the SPI glue are four programmable
  parts (ATF22V10C) in place of fourteen TTL chips. They give the same selects at the same
  addresses and the same IRQ priorities and vectors, so the same ROMs and software run on both boards.
* **The RAMs' /WE and /OE are gated with PHI2:** `RWB_M` (/WE) times their writes, and the banked RAMs' select is no
  longer gated, so it follows the address as the task RAM's does; `!RWB_M` (/OE) lets a RAM drive the bus only while
  PHI2 is high, so two RAMs never drive it at once as the address changes.
* **SRAMs replace the 74LS219s** (1.8D's IC1-IC8, hard to find now): the tasks' bank registers are two CY7C199s, each
  with a 74ACT541, and the IRQ vectors one CY7C199. They are the same registers at the same addresses, read and
  written the same way, so the software doesn't change.
* **Fewer chips** (*Fewer TTL chips*, below): the FFF registers T, U, V and W are four 74F543s, each a register and its
  read-back in one chip, in place of nine (four 74F573s, four 74F541s and a 74F02); the clock is a 14.31818 MHz
  oscillator can and a 74ACT161, in place of the crystal, a 74ACT14 and a 74F191; and the 74ACT240's inverters are in
  the GALs. The board has 18 74-series chips, not 25, and 48 ICs, not 55. The new parts are all through-hole (DIP).
* **Slot pin 9 is +3.3 V, not -5 V** (*Slot pin 9*, below): the ATX supply's +3.3 V through F1, a 2 A resettable
  fuse. The -5 V (ATX pin 20), which only the slots had, is left open.
* **The review's fixes** (*The review's fixes*, below): the ROMs start their access with the address, the data bus
  is driven through a write's hold, GNDA meets GND only at R1, CA1 and `nSPI_CS` have pull-ups, and the reset
  supervisor, the RAMs, the VIA and the ACIA have the values of the parts to use.
* **The review's small parts** (*The review's small parts*, below): a fuse (F2, 0.7 A) on the +5 V that leaves the
  board (`+5VF`), 22 Ω in series on the CPU's clock, a filter on the front panel's reset, resistors that hold CTS,
  PHI2 and slot 0's audio when nothing drives them, and the sound section's RB, compensation, roll-off and bulk
  capacitors. The line in (1.8D's J29, R6 and R19) is gone.
* **The slots' +12 V is fused** (*The slots' +12 V and decoupling*, below): F3 (0.5 A) feeds `+12VF`, each slot's
  pin 17, and the sound section stays before it. Each slot's +5 V pins have 100 nF, and the slots' +12 V and -12 V
  47 uF and 100 nF.

Everything else is 1.8D's. The schematic's spare gates are tied off one way throughout, and each IC has one 100 nF
capacitor.

## The GALs

The sources, fuse maps and a checker are in `gal/` (see `gal/README.md`).

| Part | Chip | Source | Sheet | Replaces (1.8D) |
| :--- | :--- | :--- | :--- | :--- |
| U8 | ATF22V10C**-7** | `deca.pld` | AddressDecode | the decode from A15-A4 and PHI2: 1.8D's U8, U9 (74LS260), U10 (74F20), U12 (74F86), U13 (74F32), U14 (74F30), U15 (74F00), U16 (74F32), U20 (74F138); also `RWB_M` (1.8D's U61B) and `DDIR_S` (U11B's) |
| U9 | ATF22V10C**-7** | `decb.pld` | AddressDecode | with U8: the selects in $FFFx, the OS ROM's select and the bank registers' write strobes, and 1.8D's U56 (74F32); also `!RWB_M` (1.8D's U61C), and the FFF registers' write strobes and read select (1.8D's U57, 74F02) |
| U10 | ATF22V10C | `irq.pld` | IRQ_P_E | the IRQ priority encoder: 1.8D's U17, U18 (74LS148) and U44 (74F00); also `DMA` from `DMAB` (1.8D's U22, 74ACT240, in part) |
| U47 | ATF22V10C | `spi.pld` | Buffers | the SPI glue (a 74HCT00 and a 74HCT126 in the first 1.9A draft), and its copy of the VIA's ACR bit 4; also the CPU's RWB onto the bus: 1.8D's U61 (74F125); and PHI1 (the rest of 1.8D's U22) |

`node gal/verify.js` checks each fuse map over every input combination: the decode pair (2^18 cases) and the IRQ encoder
(2^16) against a gate-by-gate model of the 1.8D logic they replace, the SPI glue (2^17, its latch's state among them)
against the VIA's ACR as the VIA keeps it, and its RWB buffer against 1.8D's U61A. It also checks that the SPI's latch and `SPI_MOSI` have no static hazard.

**Parts gone (1.8D's numbers):** U8, U9, U10, U12, U13, U14, U15, U16, U17, U18, U20, U44, U56 and U61, IC1-IC8; the
FFF registers' U48-U55 and U57; U22 (74ACT240), U39 (74ACT14) and U40 (74F191); the crystal Y1 with R1, R22, C47 and
C48; and the capacitors C13, C16-C22, C26, C46, C58-C61, C66-C75 and C79. Some of these numbers are used again (*Renumbered*,
below). Each IC has one 100 nF capacitor: AddressDecode's five (C14, C15, C23-C25) for U8, U9, U11, U19 and U21;
ZPMirrorRAM's C27-C30 for U16, U17, U39 and U40; FFF_Registers' C66-C69 for U12-U15; IRQ_P_E's three (C57, C62, C63)
for U46, U10 and U45; C70 for U47; Clocks' C64 for U22 and C46 for the oscillator, Y1. Place each at its chip when the PCB is laid
out.

### Renumbered

Part numbers in this document are 1.9A's; a part that is gone is named as 1.8D's ("1.8D's U8"). The 1.9A numbers have
no gaps: U1-U47, C1-C98, R1-R31, J1-J28, F1-F3, Y1, IC1. To close them, only the parts numbered above each count moved, each into a gap
(the GALs into the numbers of the decode and IRQ chips they replace), so every other part keeps its 1.8D number:

| Prefix | 1.8D or first 1.9A draft → 1.9A |
| :--- | :--- |
| U | U63 → U8, U64 → U9, U65 → U10 (the GALs); U58 → U18, U59 → U20, U60 → U44, U62 → U47 (Buffers); the bank registers (ZPMirrorRAM; U51-U54 in the first CY7C199 draft) into the FFF registers' and the clock's old numbers: U16 and U17 (the RAM banks' SRAM and 74ACT541), U39 and U40 (the ROM banks'); U55 → U46 (IRQ_P_E's vector SRAM) |
| C | C83 → C11, C84 → C13, C85 → C16, C86-C89 → C17-C20, C90 → C21, C91 → C22, C92 → C59, C93 → C65 (all 1.8D's); C94 → C70 (U47's, Buffers); C80 → C58, C81 → C60, C82 → C61 (Sound); C76 → C48, C77 → C47, C78 → C26 (Buffers) |
| R | R30-R33 → R8-R11 (Sound); R34 → R12, R36 → R14, R37 → R15, R38 → R16, R39 → R17, R40 → R18 (Buffers); R28 → R22 (RDY's pull-up, Clocks); R29 → R1 (GNDA's tie to GND, Sound); R32 → R6 and R33 → R19 (the review's small parts, Clocks and AddressDecode, into the numbers of 1.8D's line-in resistors) |
| J | J30 → J4 (the ACIA's CTS jumper; 1.8C's J4 was RDY's jumper, which 1.8D's R28, now R22, replaced) |
| IC | IC9 → IC1 (the mixer's NJM4556A, on Sound: 1.8D's IC1-IC8 are gone) |

U16, U17, U39, U40 and U46 are new: the bank registers' SRAMs and buffers, and the vectors' SRAM. So are U12-U15 (the
74F543s), U22 (the 74ACT161), Y1 (the oscillator) and its C46, and C66-C69, in numbers 1.8D's parts had; F1 and C71-C74 (the slots' +3.3 V) are
new numbers. F3 and C83-C98 (the slots' +12 V fuse and decoupling) are new parts too; 1.8D's C83-C93, and the
first draft's C94, are renumbered above.

The docs (`docs/`, `manual/`) describe the 1.9A board and use its numbers, with a note where 1.8D differs.

### Signals

* **U8** makes `nIO_S`, `nBRA_S` and `nBRO_S` (as 1.8D's U8-U16 did), and three partial selects that only U9 uses:
  `nROMH_S` (PHI2 high, $E000-$FEFF), `nSYS_S` (PHI2 high, $FFF0-$FFFF) and `nZPW_S` (a write to $0000-$000F, PHI2
  high). `nBRA_S` ($8000-$9FFF) is not gated with PHI2 (below). It also makes `RWB_M` (below) and `DDIR_S`, the
  data transceiver U20's direction: PHI2 AND NOT RWB, as U11B made it, but held after PHI2 falls in a write until
  RWB rises (*The review's fixes*, below).
* **U9** makes `nOSR_S` (as 1.8D's U20 and U56 did), `nVEC_S` (pin 18: $FFFE-$FFFF while PHI2 is high, 1.8D's
  `nFFFE_S` and `nFFFF_S` in one, for U46) and `nZPR0_W` and `nZPR1_W`, the bank registers' write strobes on
  ZPMirrorRAM (1.8D's U16, units 2 and 4), and `!RWB_M`, the RAMs' /OE, from PHI2 and RWB (pins 8 and 9; *The RAMs'
  reads*, below). For the FFF registers it makes `nFFF0_W`-`nFFF3_W` (pins 22-19: a write to $FFF0-$FFF3 while PHI2
  is high), where 1.8D's U20 and U56 made selects `nFFF0_S`-`nFFF3_S` and U57 (74F02) NORed each with RWB into a
  latch enable, and `nFFFR_S` (pin 17: a read of $FFF0-$FFF3 while PHI2 is high), U26B's enable. Its spare inputs
  (pins 10, 11 and 13) are tied low.
* **U10** takes `nIRQ0`-`nIRQ14` and gives `nIRQ` (low while any line is asserted) and `IRQE0`-`IRQE3`, the vector index
  (the most urgent line's number XOR 7), into U45 (74F157) as the outputs of 1.8D's U17 and U18 went. 1.8D's U44 gave
  `IRQ`, high, to U45's select and, through U22, the CPU's IRQB; `nIRQ` goes to U45's select (its inputs swapped to
  match: the index on I0, V on I1) and, through U11B, to IRQB. Pin 17 takes `DMAB` and pin 23 gives `DMA`, the bus
  buffers' enable, as U22 did. `nIRQ15` had no source (RN3's pull-up only; RN3 pin 9 is `nSPI_CS`'s pull-up now), so IRQs 0-14
  are all the board's, as before.
* **U47** (Buffers): `SR_OUT` (pin 19, not brought out) is a copy of the VIA's ACR bit 4, the shift register's direction (1:
  a shift-out mode, the VIA drives CB2). U47 takes D4 at each CPU write to the ACR ($FF0B: `nIOP0_S` low, A3-A0 1011,
  RWB low, PHI2 high), as the VIA does, and RESB clears it, as the VIA's reset clears its ACR. `SPI_CLK = VIA_SCLK AND
  CB1`; `SPI_MOSI` is CB2 while `SR_OUT` is 1, else `VIA_MOSI`; `MISO_BUF` (to CB2 through R14) is `SPI_MISO`, driven
  only while `SR_OUT` is 0. Consensus terms (`D4 AND SR_OUT`, `VIA_MOSI AND CB2`) hold the latch steady as PHI2 falls
  and `SPI_MOSI` steady while `SR_OUT` changes. U47 also drives `RWB` (pin 18) from the CPU's `P_RWB` (pin 17) while
  `DMAB` (pin 16) is high, and lets go of it while a DMA master has the bus, as 1.8D's U61A (74F125, DMA on its /OE)
  did: some 1.5 ns slower (7.5 ns at most for a -7). Pin 20 gives `PHI1_SRC`, NOT PHI2, to the slots' PHI1 through
  R27, as 1.8D's U22 did.
* **`nIOP15_S`**, U19's last output, went to 1.8D's U16 only to be ORed away. U19 pin 17 has a no-connect mark now.
* The address lines reach U8 and U9 as they reached the 1.8D chips: A15-A4 by local labels off the `A[0..15]` bus, A3-A0
  by global labels.

### Spares

Every unused gate is drawn and tied off the same way: its inputs to a rail, its output with a no-connect mark.

* **U11** (74ACT08): U11A is still the CPU's clock gate (`P_PHI0` = DMAB AND PHI2), which wants the ACT part's CMOS
  levels. U11B gives IRQB from U10's `nIRQ` (both its inputs), for the same reason: CMOS highs at the CPU. U11C gives
  `HS_CLK_SRC` from the oscillator (*Fewer TTL chips*, below). U11D's inputs are on GND.
* **1.8D's U22** (74ACT240) is gone: it inverted RWB (`!RWB`, which nothing takes now), DMAB (`DMA`, now U10's), PHI2
  (`PHI1_SRC`, now U47's) and IRQ (IRQB, now `nIRQ` through U11B).
* **1.8D's U61** (74F125) is gone: U61A's RWB buffer is in U47, and U61B and U61C, which made `RWB_M` and `!RWB_M`,
  are U8's and U9's.

### The RAMs' writes

In 1.8D, `RWB_M`, the RAMs' /WE (U7, U25, U27, U28, U29 and the memory card's J1 pin 13), was RWB through 1.8D's
U61B, and the banked RAMs' /CS was gated twice: by PHI2 in `nBRA_S` and by PHI1 at U23's ~E1. Now:

* **/WE is gated:** U8 drives `RWB_M = NOT (PHI2 AND NOT RWB)`, so a write happens only while PHI2 is high.
* **The banked RAMs' /CS follows the address:** `nBRA_S` is not gated, and U23's ~E1 is tied to GND. The write is the
  overlap of /CS and /WE, so it is now /WE's whole pulse, as it always was for the task RAM U7 (its CE is A15).

With /CS still gated, the gated /WE would have cut the banked RAMs' write window to about 14 ns worst case (40 typical)
on the board and about 4 ns on the memory card, against tWP 40-50. With /CS on the address, the window is PHI2's high
time less U8's delay, some 60 ns, and banked-RAM reads get the whole cycle too.

The 65C02 holds the address and data for 10 ns after PHI2 falls (tAH, tDHW), and /WE has to be back high by then. On
its load (some 130-150 pF: five RAMs, J1 and the card's RAMs) an ATF22V10C-7 is back at PHI2's fall + 9.5-11.5 ns,
before the address can move (+12.5 ns at the RAMs); a -10 is not. **U8 must be an ATF22V10C-7 (DIP: -7PX).** **So
must U9:** the FFF registers latch on its strobes (*Fewer TTL chips*, below), it gates the RAMs' /OE (below), and its
selects come through U8 and then U9 (15 ns with two -7s).
U10 and U47 can be a -10 or -15 (with a -15, RWB through U47 still settles some 15 ns before PHI2 rises).

U47's latch has the VIA's own timing: it takes D4 until PHI2 falls, and the 65C02 holds D4 for 10 ns after that, as the
VIA needs it held too. What matters is that PHI2 doesn't reach U47 later than D4 changes, not U47's speed.

**R18** (10K) pulls RWB up. U47 lets go of RWB while a DMA master has the bus; in 1.8D the floating RWB went into
U61B, an F125, whose open input reads high, but now it goes into U8, and an input left near the threshold could make /WE
chatter.

The memory card (`MemoryDaughterCard`) uses J1 pin 13 only as its RAMs' /WE, so it takes the gated signal unchanged.

### The RAMs' reads

In 1.8D, `!RWB_M`, the RAMs' /OE (U7, U25, U27, U28, U29 and the memory card's J1 pin 14), was !RWB through 1.8D's
U61C, low through the whole of a read cycle, PHI1 too. A RAM selected by the address drove the bus all the while, and
as the address moved from one RAM to another, the old one let go (its select's delay plus tCHZ) while the new one
started (tCLZ, 10 ns): the task RAM U7 always did this, and so do the banked RAMs now that their select follows the
address. A banked read followed by a read of U7 (the next opcode, most often) had the two driving at once for some
10 ns typically, at worst about 50 (1.8D: up to some 57, its banked /CS rising late after PHI1's RC and the LS154).

Now U9 drives `!RWB_M = NOT (PHI2 AND RWB)`: /OE is low only for a read while PHI2 is high, as the ROMs', the I/O's and
the slots' selects are, so nothing drives the data bus while PHI2 is low but U20 (a write's data, from PHI2's rise).
`!RWB_M` is also U46's /OE and the YM2151's /RD (1.8D: `!RWB`, from U22): two more inputs on U9 pin 14, a fraction of
a ns.

* **The end of a read:** a RAM lets go by PHI2's fall + U9 (at most some 10 ns on its load) + tOHZ (25 ns, -7 grade),
  some 35 ns into PHI1. The next driver starts after PHI2 rises again, some 70 ns after it fell.
* **The read's data:** /OE falls at PHI2's rise + U9 (some 10 ns), the data are on the bus tOE (35 ns) later, and
  reach the 65C02 through U20 (74ACT245, at most 9 ns): some 54 ns after PHI2 rises, against the 59.8 ns PHI2's
  high time (69.8 ns at 7.16 MHz) leaves after the 65C02's 10 ns of set-up, and the CPU's clock is U11A's delay
  later still. The memory card's RAMs (HM628512-7, no buffer on the card) take the same /OE and put their data on
  the same bus. The address and select (tAA, tACS 70 ns) were already the slower path for most reads; the RAMs' /OE
  is now about as slow. With a -10 at U9 there are some 3 ns to spare; with the -7, some 6.
* **The hold:** the 65C02 takes the data as PHI2 falls and wants them for 10 ns after. A RAM's outputs stay on for
  U9's delay after PHI2 falls and then fade (tOHZ), and with nothing else driving the bus, its charge (and RN4's
  pull-ups, far too weak to move it in 10 ns) holds the level. That is how the ROMs, whose selects end as PHI2 falls,
  have always been read on this board.

### The bank and vector registers

1.8D's eight 74LS219s (16 x 4 RAMs, their data in and out on separate pins) are three CY7C199s (32K x 8 SRAMs, data in
and out on the same pins) and two 74ACT541s. Only 16 or 32 bytes of each SRAM are used; the address lines above them
are tied low.

**The bank registers** (ZPMirrorRAM): U16 holds the tasks' RAM banks and U39 their ROM banks, one byte a task, at the
address T0-T3. /CE and /OE are tied low, so each one's I/O drives `RAMB0`-`RAMB7` (or `ROMB0`-`ROMB7`) all the time, as
the LS219s' outputs did. A write to $0000 (or $0001) takes `nZPR0_W` (`nZPR1_W`) low while PHI2 is high; that is U16's
/WE and U17's (U40's) enable. With /WE low the SRAM turns its outputs off (the datasheet's write cycle "WE controlled,
OE LOW"), U17 puts D0-D7 on U16's I/O, and U16 stores them as the strobe ends. D2 goes to bit 3 and D3 to bit 2, as on
1.8D (U17's and U40's inputs are crossed, as IC1's and IC3's were). (The first CY7C199 draft had the strobe on /OE
too, so the SRAMs drove the bank lines only during a write, when /WE kept their outputs off: never.)

* **During the strobe** the bank lines carry the byte being written, not the old one. That is harmless: a cycle that
  writes $0000 or $0001 selects neither bank window.
* **The write's timing:** the CPU's data is on D0-D7 some 34 ns after PHI2 rises (tMDS 25 ns, U20 9) and at U16 9 ns
  after that (the ACT541); /WE rises as PHI2 falls, plus U8 and U9: some 25 ns of set-up, against tSD 15-20 ns for a
  -35. The write pulse is some 55 ns against tPWE 20-30.
* **As the strobe starts,** U16 turns its outputs off (tHZWE: at most 7 ns for a CY7C199C-15, 9 for a -20, longer for
  the older -35s) as U17 turns its on (2-9 ns), so the two can both drive for a few ns, with different values if the
  register changes: a -15 or -20 keeps that short. As it ends, U16 drives again the byte U17 was driving, so they
  agree.
* **A task switch** (a write to T) changes the bank lines tAA after T settles: 35 ns for a -35 (the LS219: 35-50).

**The vectors** (IRQ_P_E): U46 holds 16 vectors at A1-A4 = q0-q3 (U45: V, or the IRQ index while `nIRQ` is low), A0
the byte ($FFFE the low, $FFFF the high). /CE is `nVEC_S` ($FFFE-$FFFF while PHI2 is high), /OE `!RWB_M`, and /WE
`RWB_M`, the RAMs' gated /WE.

* **A read:** `nVEC_S` falls up to 15 ns after PHI2 rises (U8, then U9), the data are on the bus tACE later and at
  the CPU 9 ns after that (U20): 49 ns with a -25, against the 59.8 ns PHI2's high time leaves after the CPU's 10 ns
  of set-up (and the CPU's clock is U11A's delay later still). **U46 should be a -25 or faster:** a -35 leaves only
  some 1-2 ns at worst case.
* **A write:** A0 picks the byte, and it is the CPU's address line, so the write has to end before A0 can move. /WE
  is `RWB_M`, which is back high 9.5-11.5 ns after PHI2 falls, before the address moves (12.5 ns at the RAMs), as
  for the other RAMs; /CE (`nVEC_S`) may stay low a few ns longer, which is only a read. /OE is `!RWB_M`, so U46's
  outputs stay off through a write cycle.
* As on 1.8D, a vector is written at the entry V selects only while no IRQ line is active (the kernel's `IRQ_INIT`
  does that): with a line active, q is that line's index.

### Levels

The GALs' outputs are TTL-level (2.4 V minimum high). Everything they drive takes that: the 74LS, 74F and 74ACT parts,
the HM628512 RAMs (VIH 2.2 V), the SST39SF ROMs and the W65C22N. A **W65C22S** (CMOS inputs, 0.8 VDD for a high) on CB2
would want `MISO_BUF` checked on a scope. At so light a load the GAL's output goes close to 5 V, but that is not
guaranteed.

The four GALs draw some 0.2-0.3 A more than the TTL they replace (an ATF22V10C: 65 mA typical, 115 mA at most). The
CY7C199s' outputs and inputs are TTL-level too (VIH 2.2 V). U16 and U39 are always selected, so they draw their
operating current (see the datasheet's ICC for the grade used); U46 is in standby but while $FFFE-$FFFF is read or
written.

## SPI: the new parts (on Buffers)

| Part | Value | What |
| :--- | :--- | :--- |
| U47 | ATF22V10C | `SPI_CLK`, `SPI_MOSI`, `MISO_BUF` and `SR_OUT`, as above; and `RWB` from `P_RWB` (1.8D's U61A, on Buffers). |
| R12 | 10K | CB1 pulled up: while the shift register is off, CB1 is an input and `SPI_CLK` follows PB0. |
| R14 | 330 Ω (331) | `MISO_BUF` to CB2. It limits the current if CB2 drives while U47 does (a software mistake), and slows the edge at CB2, which helps the shift-in's hold. (It was 470 Ω: *The review's fixes*, below.) |
| R15 | 47K (473) | `SPI_MISO` pulled up: an idle line reads 1. 47K feeds little current into a 3.3 V device's output. |
| R16, R17 | 33 Ω (330) | In series with `SPI_CLK` and `SPI_MOSI` at U47's outputs. The GAL's edges (2-3 ns) are quicker than PB0's were, into six slots, eight headers and their cables: unterminated, they can ring and clock a card twice. |
| C70 | 100 nF | U47's decoupling. |

Resistor values are in the board's three-digit code (471 = 470 Ω). U47's inputs have TTL thresholds, so a 3.3 V card's
MISO reads as a 1.

### How it works

| Shift register (ACR bits 4-2) | `SR_OUT` | `SPI_CLK` | `SPI_MOSI` | CB2 | |
| :--- | :--- | :--- | :--- | :--- | :--- |
| off (000) | 0 | PB0 | PB2 | `SPI_MISO` | bit-banged, as 1.8D (MISO read on PB7) |
| shift in under PHI2 (010) | 0 | CB1 | PB2 (held 1: the card is sent $FF) | `SPI_MISO` | a read |
| shift out under PHI2 (110) | 1 | CB1 | CB2 | the VIA drives it | a write |

* In both shift modes PB0 is held high, so `SPI_CLK` is CB1. CB1 idles high, so the shift register runs SPI mode 3. SD
  cards are specified for mode 0; most take mode 3 as well, but not every card is bound to. Bit-banging stays mode 0.
* **Direction:** the ACR alone sets it. U47 copies bit 4 in the same write the VIA takes it from, so CB2 changes hands
  in one bus cycle. Going to shift out (110), U47 lets go of CB2 while PHI2 is high, before the VIA drives it from
  PHI2's fall. Going back (010 or 000), U47 drives CB2 once the data is on the bus, and the VIA lets go at PHI2's
  fall: some 35-70 ns with both driving, through R14.
* **Write the ACR only between bytes.** While a write to $FF0B has PHI2 high, U47's copy follows D4 before the CPU's
  data is on the bus. In an `sta $FF0B` the bus still holds $FF, the address's high byte, so a value with bit 4 clear
  makes `SR_OUT` 1 for up to some 30 ns. Between bytes nothing clocks and it doesn't matter. During a byte, `SPI_MOSI`
  could glitch at a clock edge, or CB2 lose `SPI_MISO` as the VIA samples it.
* **Switching between bit-banging and the shift register:** do it only with every device deselected (PB1 high).
  Mode-0 bit-banging leaves PB0 low, and PB0 going high is a rising edge on `SPI_CLK`. (A mode-3 bit-bang path, PB0 high
  between bytes, would switch with no edge.)
* **Bytes:** reading or writing SR starts 8 bits, and IFR bit 2 sets when they're done. In mode 010 a read of SR starts
  the next byte too: to collect the last byte without 8 more clocks, set the ACR to 000 first. Don't touch SR, or change
  the ACR's mode, before IFR bit 2 is set: switched to 000 mid-byte, CB1 becomes an input and R12 pulls it up, a stray
  clock edge.
* **PCR:** while the shift register is off, CB2's field must be an input mode (U47 drives CB2 from `SPI_MISO` then). CA2
  is free: the user port's, as in 1.8D.
* **Card start-up** (400 kHz or less) stays bit-banged. The T2-controlled shift modes (001, 101) would do it too, but
  timer 2 is the console's and the serial driver's (`LINE_VIA_T2`): a driver using them would have to own that line for
  the whole transfer.
* A full-duplex device, one that answers during the bits it is still being sent (an MCP3008-style ADC), still works
  bit-banged.

### Wiring

* U2's PB0 is `VIA_SCLK` and its PB2 `VIA_MOSI`, both only into U47. `SPI_CLK` and `SPI_MOSI` are U47's
  outputs, through R16 and R17.
* U2's CB1 and CB2 (unconnected in 1.8D) go to U47 (pins 11 and 14);
  R12 pulls CB1 up, and R14 drives CB2 from `MISO_BUF`.
* U47 reads the VIA's own select (`nIOP0_S`), register select (A0-A3), D4, RWB, PHI2 and RESB: the nets the VIA reads.
* U2's CA2 goes to the user port, J27 pin 12 and J28 pin 11, as in 1.8D.
* `SPI_MISO` still goes to PB7.
* The CPU's RWB (`P_RWB`, U1 pin 34) and `DMAB` go to U47 (pins 17 and 16), and U47 pin 18 drives `RWB`, where 1.8D's
  U61A did (on Buffers).
* Every sheet's revision is 1.9A. The SPI's parts (U47, R12, R14-R17 and C70) are on Buffers, now "Buffers, SPI &
  Mixer"; the first drafts had them on a sheet of their own.

## Fewer TTL chips

The board had 25 74-series chips; it has 18. Three changes take out seven chips; the new parts are all through-hole
(DIP).

### The FFF registers (`FFF_Registers.kicad_sch`)

T, U, V and W ($FFF0-$FFF3, written and read back) were each a 74F573 latch and a 74F541 read-back buffer, with a
74F02 making the latches' enables: nine chips (1.8D's U48-U55 and U57). Each is now one **74F543** (U12 T, U13 U, U14
V, U15 W), a registered transceiver: an A-to-B latch and a B-to-A latch in one DIP-24, each with its own latch enable,
chip enable and output enable.

* **Wiring:** the A side is on D0-D7, the B side gives the register's bits (`T0`-`T3`, `U0`-`U3`, `V0`-`V3`,
  `W0`-`W5`), driven all the time (/EAB and /OEAB low). The B pins nothing takes have no-connect marks.
* **A write:** U9's `nFFFx_W` (a write to $FFFx while PHI2 is high) is the register's /LEAB. The A-to-B latch follows
  D0-D7 while it is low and closes as it rises, one U9 delay after PHI2 falls. The 543 wants the data held 0-3 ns
  after that; with a -7 at U9 (7.5 ns at most, on one input) it is inside the 65C02's 10 ns, and nothing else drives
  D0-D7 until PHI2 rises again. 1.8D's latch enable came later, through the 74F02 too.
* **A read:** U26B (the 74F139's spare half, moved from SharedMemory) decodes A0-A1 while U9's `nFFFR_S` (a read of
  $FFF0-$FFF3 while PHI2 is high) enables it, and takes that register's /OEBA low (`nFFF0_R`-`nFFF3_R`). The B-to-A
  latch is transparent (/EBA and /LEBA low), so the stored byte goes onto D0-D7: all eight bits, the ones nothing
  takes too, as in 1.8D. It is on the bus some 45 ns after PHI2 rises (U8 and U9 15 ns, U26B 9, the 543's /OEBA 12,
  U20 9), against the 59.8 ns a read has.
* Same addresses, same bits, read and written the same way: the software doesn't change.

### The clock (`Clocks.kicad_sch`)

1.8D's clock was a 14.31818 MHz crystal (Y1) in an oscillator on U39A (74ACT14) with R1, R22, C47 and C48; U40
(74F191) divided it, and four more of U39's inverters drove the jumpers. Now **Y1 is a 14.31818 MHz oscillator can**
(5 V, 8-pin DIP), its output `OSC`, and **U22 is a 74ACT161** counting `OSC`'s rising edges (D0-D3, /PE, CEP, CET and
/MR all high): Q0-Q3 are OSC/2, /4, /8 and /16.

| Jumper | Frequency | Also |
| :--- | :--- | :--- |
| J8 | 7.16 MHz (Q0) | |
| J7 | 3.58 MHz (Q1) | `SND_CLK_SRC`, the YM2151's clock |
| J6 | 1.79 MHz (Q2) | `SER_CLK_SRC`, the ACIA's |
| J5 | 0.89 MHz (Q3) | |

PHI2 is the one jumpered, as before. The jumpers and nets are 1.8D's; only the clocks' phase changed (1.8D's went
through an inverter each), which matters to nothing on the board. **HS_CLK** (slot pin 59) is `OSC` through U11C (an
ACT gate, as 1.8D's U39 was), so it now rises as PHI2 changes; in 1.8D it fell then. No card on hand uses it (the
Vera X card leaves pin 59 unconnected). Keep Y1, U22 and U11 close together.

### The 74ACT240 (1.8D's U22)

Its four inverters are gone (*Spares*, above): `DMA` is U10's (pin 23), `PHI1_SRC` U47's (pin 20), and IRQB is
`nIRQ` through U11B. `!RWB` is gone:

* The ROMs' /OE (U30-U37 and U6, pin 24) no longer take `!RWB`. Their selects are reads only, while PHI2 is high:
  `nOSR_S` always had RWB in it, and `nBRO_S` has it now (`deca.pld`). U24's ~E1 (PHI1 in 1.8D) is tied low:
  `nBRO_S` already ends with PHI2. (This step tied the ROMs' /OE low and kept the selects on their /CE; since the
  review the selects are their /OE, and their /CE follow the address: *The review's fixes*, below.)
* U46's /OE and the YM2151's /RD take `!RWB_M` (U9).

**PHI1** is now a GAL's output: TTL-level (2.4 V high at least), and it lags PHI2's edges by U47's delay (up to 10 or
15 ns for a -10 or -15, against the 74ACT240's 5 or so). A card that wants a CMOS high on PHI1 should take it through
an HCT gate, and one that times anything off its edges wants U47 a -7. No card on hand uses PHI1 (the Vera X card
leaves pin 37 unconnected), and nothing on the board does now.

## Slot pin 9: +3.3 V (`Clocks.kicad_sch`, `Connectors.kicad_sch`)

1.8D brought the ATX supply's -5 V (J11 pin 20) to pin 9 of each slot, and nothing on the board used it. 1.9A brings
+3.3 V there instead, for cards with 3.3 V parts: J11's +3.3 V pins (1, 2, 12 and 13) go through **F1**, a 2 A
resettable fuse (Bourns MF-RHT200), to the net `+3.3VF`, each slot's pin 9. **C71** (100 nF) is before F1;
after it, **C72** (47 uF) and **C73** and **C74** (100 nF) are at the slots, C73 at slot 0 and C74 at slot 5. J11
pin 20 is left unconnected. A card made for 1.8D that takes -5 V from pin 9 must not go in a 1.9A slot.

On the PCB, +3.3 V runs on In4 from J11 to F1 (J11 pins 1 and 2 on the strip, pin 12 by a 1 mm track on B.Cu to
C55 and pin 13 to pin 1), and `+3.3VF` along the slots' pin-9 row. The -12 V and +12 V strips cross between them
on In4, so F1's pin 2 reaches the row by a 2 mm track on B.Cu, to C73's pin 1.

## The review's fixes

A review of 1.9A's timing and power (December 2026) found these. All are in the schematic, and the PCB is updated
from it.

* **The ROMs start their access with the address** (BankedROM, ZPMirrorRAM and the root sheet). Their /CE waited for
  PHI2 (through `nBRO_S` and U24, or `nOSR_S` at U6) and their /OE was on GND, so a read had tCE (70 ns) from
  PHI2's rise: some 33 ns more than worst case allows. Now /CE follows the address and /OE waits for PHI2:
  * U24's ~E0 (pin 4, was `nBRO_S`) is on GND, as its ~E1 is, so U24 decodes only ROMB5-ROMB7 and `nBROMD`;
  * U30-U37's /OE (pin 24) take `nBRO_S`;
  * U6's /CE (pin 22) is on GND, and its /OE (pin 24) takes `nOSR_S`.

  Both selects are reads only while PHI2 is high, as before, so a write to a ROM's window enables none. A read then
  waits only tOE (35 ns) from PHI2's rise: worst case passes, by some 7 ns for a banked ROM and 2 ns for the OS
  ROM. The cost: two ROMs are always selected (U6 and one banked ROM), some 40 mA more. No GAL or software change.
* **The data bus is driven through a write's hold** (`gal/deca.pld`). `DDIR_S` (U20's direction) fell with PHI2,
  so U20 let go of D some 4 ns after PHI2 fell, while the RAMs, the 74F543s, the VIA, the YM2151 and the cards were
  still taking their hold: D floated (a low bit drifts up some 15-19 mV/ns). Now `DDIR = PHI2 & !RWB # !RWB & DDIR`:
  U20 keeps driving until RWB rises in the next cycle (18 ns at the least, some 30-45 typically). The held term is
  true on both sides of PHI2's fall, so DDIR has no static hazard; reads are as before, and a DMA turns U20 off (its
  /OE). `DECA.jed` is made again; `verify.js` checks U8 with DDIR's state fed back (2^19 cases) and DDIR's hazards.
* **GNDA meets GND only at R1** (Clocks). J11 pin 24 and C53 and C56 (the ±12 V bulk capacitors) were on GNDA, so
  GNDA met GND both at R1 and inside the supply, a loop. They are on GND now. The ATX-24 symbol's pin 24 is named
  GND, and its pin 3 is a power output, as in KiCad's own symbol (ERC saw nothing driving GND but U43). GNDA's
  PWR_FLAG is at R1 (Sound).
* **Pull-ups:** CA1 (the W65C22N has no pull-up on it, so it floated with the user port empty) takes RN1 pin 7, a
  spare 3.3K; `nSPI_CS` takes RN3 pin 9, a spare (it matters with a W65C22S, whose port B has no pull-ups).
  **R22**, RDY's pull-up, is 3.3K (332), not 10K: RDY rises three times quicker.
* **R14** (`MISO_BUF` to CB2) is 330 Ω (331), not 470: with the W65C22N's CB2 sinking up to 1.6 mA, 470 Ω left
  CB2's low at some 0.95 V, above VIL (0.8 V); 330 Ω gives 0.73 V, and a 15 mA short is within the GAL's 16 mA.
* **U43 is a DS1813-5.** It was drawn with an LM334's symbol (pins R, V+ and V-) and valued "DM1813-10"; it has a
  symbol of its own in the project's library now (1 RST, 2 VCC, 3 GND: the TO-92's pins, and the wiring was right).
  The -5 holds RESB low below 4.50-4.75 V; the -10's 4.25-4.49 V let the GALs, the W65C22N and the 74LS154 (4.75 V
  at the least) run below their range.
* **Values** (*Parts*, below): U2 W65C22 and U3 W65C51 (the parts W65C22N6TPG-14 and W65C51N6TPG-14; 1.8D's values
  were Rockwell's 2 MHz R65C22-P2 and R65C51-P2); the RAMs HM628512BLP-5; U16, U39 and U46 CY7C199C-15PXC. A note on
  Clocks gives the capacitors' ratings: 16 V or more (25 V better for C53 and C56, on ±12 V), and ceramics X7R; C50
  and C52, the YM3012's sample-and-hold, are C0G, which their value says.
* **Each sheet has its own title** again (since the SPI moved onto Buffers, every sheet had Buffers' title), and
  Sound's note names GNDA's tie R1 (1.8D's R29). C71-C74's descriptions name F1 (F3 was its draft number), and
  C73's and C74's say which slot each is at.

## The review's small parts

The same review's cheap additions: fifteen parts. They are in the schematic, and on the PCB placed and routed
(*The PCB*, below). And the line in is gone.

* **Sound** (`Sound.kicad_sch`):
  * **C75** (10 uF) from the YM3012's RB (pin 15) to GNDA, as in Yamaha's basic circuit; RB was open.
  * **C76** (47 pF C0G), U42A's Cc, from its output (MP) to its - input (BC): phase compensation, as the YM3012's
    pin 14 note asks. Fit it after a look on a scope (*On the bench*).
  * **C77** and **C78** (470 pF C0G) across R20 and R21: with their 10K the left and right summers roll off at 34 kHz
    (the DAC steps at 55.9 kHz).
  * **C79** and **C80** (22 uF, 25 V): bulk on +12 V and -12 V for IC1 and U42.
  * **R28** and **R29** (10K) from slot 0's audio (`SND_CL0`, `SND_CR0`) to GNDA: they hold the mixer's inputs when
    the slot is empty.
  * **No line in:** 1.8D's J29 (Audio In, two pins and no ground) is gone, with its R6 and R19 (10K), which mixed it into
    IC1's left and right summers. Their nets went with them; R5, R7 and R20 (left) and R4, R13 and R21 (right) are as
    they were. (A first draft gave J29 a third pin, GNDA.)
* **CTS** (root sheet): **R30** (10K) from J4 pin 2 to GND holds the ACIA's CTS on (low) when J4 has no jumper.
* **The clock** (`Clocks.kicad_sch`): **R31** (10K) holds `PHI2_SRC` low when no clock jumper (J5-J8) is fitted, so
  PHI2 doesn't float.
* **The front panel's reset** (Clocks): **R6** (100 Ω) in series from J10 pin 7 to RESB, and **C81** (10 nF) from
  J10 pin 7 to GND, keep the button's cable off RESB; the button still takes RESB to about 0.3 V.
* **`+5VF`** (Clocks and Connectors): **F2**, a Bourns MF-RHT070 (0.7 A hold), feeds the +5 V that leaves the board:
  the user port (J27 pin 2, and J28's V+, pin 16), the SPI sockets (J18-J25 pin 5) and the front panel's J10 pin 8.
  A short on a cable trips F2, not the board's +5 V. **C82** (100 nF) decouples J28 (the SP720), V+ to GND, as its
  datasheet asks.
* **The CPU's clock** (AddressDecode): **R19** (22 Ω) in series at U11 pin 3. U11 drives `P_PHI0_SRC`, and R19
  `P_PHI0` to the CPU (U1 pin 37): its overshoot is tamed, as R26 does for PHI2 and R27 for PHI1.
* **Two notes corrected:** AddressDecode's and ZPMirrorRAM's said the ROMs' /OE were tied low; since *The review's
  fixes* they take their selects.

## The slots' +12 V and decoupling

1.8D's slots took the ATX supply's +12 V straight from In4's strip: a short on a card had the supply's whole +12 V
behind it, through a 3 mm strip of inner copper. And the slot field had no capacitors of its own. Seventeen parts, on
Clocks (the slots' labels on Connectors):

* **F3**, a Bourns MF-RHT050 (0.5 A hold), feeds **`+12VF`**, the slots' +12 V (pin 17 of J12-J17: Connectors' six
  `+12V` labels there are `+12VF`). IC1 and U42 stay on +12 V, before F3. A power flag marks `+12VF` as driven, as
  F1's `+3.3VF`. Only +12 V is fused: the slots' +5 V is the board's plane, and the ATX supply's -12 V is a small
  rail with its own limit.
* **C83-C94** (100 nF): each slot's +5 V pins, 5 and 57, to GND (C83 and C84 at slot 0, J12, up to C93 and C94 at
  slot 5, J17).
* **C95** (47 uF, 25 V) and **C96** (100 nF) on `+12VF`, after F3; **C97** (47 uF, 25 V, its + to GND) and **C98**
  (100 nF) on -12 V.

## The PCB

Set up for JLCPCB's six-layer process (0.09 mm track and space). The layers are 1.8D's:

| Layer | Carries |
| :--- | :--- |
| F.Cu, B.Cu | Signals |
| In1 (`In1_+5V`) | The +5 V plane |
| In2 (`In2_GND`) | The GND plane |
| In3 (`In3_Sig`) | Signals, and GNDA under the sound section |
| In4 (`In4_Power`) | The +12 V and -12 V strips (1.8D's; +12 V's part from F3 to the slots is `+12VF`), +3.3 V from J11 to F1, `+3.3VF` along the slots' pin-9 row, `+5VF` along the SPI sockets (J18-J25) and round F2, GND elsewhere |

* **The layers' names:** In1 was named `In1_GND` though it carried +5 V, and In2 `In2_+5V` though it carried GND. Only
  the names changed: +5 V on In2 would lie 0.12 mm under In3's GNDA pour. In4 is a power layer now (it was mixed).
* **Net classes:** GND and Power have 0.2 mm clearance (was 0.3), and Power has +12 V, -12 V, +3.3 V, `+3.3VF`,
  +5VA and `+5VF` as well as +5 V. A new **Clock** class (0.3 mm tracks, 0.3 mm clearance) has `OSC`, `OSC_DIV2`,
  `OSC_DIV16`, `PHI2_SRC`, `PHI2`, `PHI1_SRC`, `PHI1`, `P_PHI0_SRC`, `P_PHI0`, `HS_CLK_SRC`, `HS_CLK`, `SND_CLK_SRC`,
  `SND_CLK`, `SER_CLK_SRC`, `SER_CLK`, `SPI_CLK`, `RWB_M` and `!RWB_M`. The slot bus runs between the slots' pins
  0.2 mm from them, so `hydra-16.kicad_dru` keeps 0.2 mm for the clock nets at J12-J17.
* **Minimums:** 0.1 mm for clearance, track width and a zone's connection (they were 0: no check), and at least two
  spokes for a thermal relief (was one). The zones' reliefs have a 0.3 mm gap and 0.5 mm spokes; J11's power pins and
  the mounting holes connect solid.
* **Inner layers:** a through-hole pad (but the mounting holes) has copper only on the inner layers it connects on,
  leaving more of each plane between the pins.
* **Mounting holes** are at the ATX positions (H1, H3 and H5 at y 190.5). Tracks and vias on F.Cu and B.Cu keep 5 mm
  from each plated hole's centre (3.5 mm at H2), for screw heads and standoffs.
* **ATX position J** (by J11's PS_ON) has no hole on this board: the silk on both sides says NO CASE STANDOFF UNDER J11
  (PS_ON). Take a case's standoff out there, or it presses on the board's underside.
* **Moved:** R7 and R13 (the mixer's inputs) from slot 0 to IC1; C5 to U6 (pin 32), C64 to U22 (pin 16), and R27
  (PHI1's series resistor) to U47 pin 20, its source. F1, C71 and C73 are by slot 0, at the end of +3.3 V's run
  from J11, and C72 and C74 among the slots.
* **J2** (the memory card's second header) is 0.23 mm nearer J1 and 0.04 mm across: its pin 1 is 10.12 mm across and
  61.50 mm down from J1's, as on the card (`MemoryDaughterCard`: 10.12 by 61.50; its surface-mount layout 10.12 by
  61.48). 1.8D had 10.16 by 61.73.
* **The review's small parts** are placed, each by what it serves (a script placed them, and the sound corner was
  then arranged by hand around them): R19 by U11 pin 3; C76 at U42 pins 1-2; C75 by U41 pin 15; C77 and C78 by IC1;
  R28 and R29 by R7 and R13; C79 and C80 on the +12 V and -12 V strips (In4) where they come into the sound section;
  R30 by J4, R31 by R26, R6 and C81 by J10, C82 by J28 pin 16 and F2 by J27. Their GNDA pads are on In3's GNDA pour,
  their ±12 V pads on the strips and F2 pin 1 on the +5 V plane. No silkscreen lies over a pad. Their connections:
  * **`+5VF`** is two zones on In4, set as the ±12 V strips are: a strip along the SPI sockets (x -10.4 to -7.6,
    y 46 to 152.8, priority 6) with J18-J25 pin 5, and one round F2 (x -45.7 to -24.5, y 146.3 to 153.9, priority
    7) with F2 pin 2, J27 pin 2, J28 pin 16 and C82. The +12 V strip (J11 up to the sound section) lies between
    them, so a 1 mm track on B.Cu, with two vias at each end, joins them across it (some 17 mm, at y 151.0). J10
    pin 8, walled off below J11, has a 0.75 mm track on B.Cu from the join (some 90 mm);
  * routed with the rest (*Routed*, below): `P_PHI0_SRC` (U11 pin 3 to R19), `P_PHI0` (R19 to U1 pin 37) and J10
    pin 7's net (J10, R6 and C81).
* **F3 and the slots' capacitors** are placed by the same script, and need no routing (each pad is on its plane or
  strip):
  * **F3** is on the +12 V strip between the sound section and the CPU (x -97 to -102, y 60), where the strip is
    cut: from there to the slots it is a `+12VF` zone (the +12 V zone's settings, its own name), 0.5 mm from the
    +12 V part, and F3's pins are one each side of the cut. Only the slots draw from that stretch: IC1 and U42 take
    their +12 V nearer J11.
  * **C83-C94** each by its slot's pin 5 or 57 (some 4 mm; slot 5's, by the board's edge, some 10 mm), in the rows
    the bus's tracks leave free between the slots.
  * **C95 and C96** on the wide part of `+12VF` beside the CPU, and **C97 and C98** on -12 V by slot 0: between the
    slots there is no room on the strips clear of the bus's tracks for a pad whose partner is GND.
* **Routed** (by the user, 2026-12-17 to 19: Freerouting, then by hand): 5,539 tracks, 41.0 m, on F.Cu (2,092
  tracks, 13.5 m, with 1.8D's slot bus, kept and locked), In3 (1,767, 14.2 m) and B.Cu (1,680, 13.4 m); none on
  In1, In2 or In4 (`hydra-16.kicad_dru`'s *No tracks on the plane layers*: Freerouting takes a keepout as one for
  vias too, so the plane layers are unticked in Freerouting and kept clear by the DRC). 284 vias with a 0.3 mm
  drill: 0.5 mm (252), 0.6 mm on the clock nets (24) and 0.75 mm on +5 V and GND (8). The tracks are 0.3 mm (the
  Default and Clock classes) and 0.75 mm (Power and GND), and by hand 1 mm (J11's +3.3 V, `+5VF`'s join) and 2 mm
  (F1 to C73). KiCad's teardrops are on the pads and vias (2,931). The zones are filled: each one piece, but In4's
  GND (13).
* **The silkscreen's revision** reads 1.9A (it read 1.8D).
* **Plots** go to `Hydra-16-Gerber-1-9A/`.

## Checked

* **The logic, pin by pin:** every kept part's gates (from the 1.8D netlist) and the GALs (from their `.jed` fuse maps)
  simulated over every input combination (2^18 for the decode, 2^16 for the IRQs), on both boards, and every pin of every
  kept part compared. The only differences are the ones meant: `RWB_M` and `!RWB_M` high while PHI2 is low, `nBRA_S` low at
  $8000-$9FFF while PHI2 is low, U23's ~E1 low, and `nVEC_S` for `nFFFE_S` and `nFFFF_S`. `DDIR_S`, now from U8,
  matched U11B's in every case (since the review it is held after PHI2 falls in a write). The SPI glue,
  which 1.8D hasn't, is checked by `verify.js` (above), and each of U47's pins is on the net `spi.pld` gives it.
* **The netlist** differs from 1.8D's only by the changes above (every kept part's pins keep their partners; each GAL pin
  is on the net it should be on). The SRAMs' pins were checked one by one: each bank bit comes from the same data line
  as through 1.8D's LS219s (bits 2 and 3 crossed), and every unused address line is on GND.
* **ERC:** 112 messages against 1.8D's 127 (eight more gone with the LS219s, whose symbol KiCad's library no longer
  has). Gone: CB1's and CB2's dangling labels and CB1's undriven pin (the SPI), the
  `nIOB12_S` and `nIOB13_S` dangling labels and the library mismatches of 1.8D's U8 and U9 (the decode). None names U8, U9,
  U10 or U47.
* **The fuse maps:** both checksums (the fuses' and the file's) are right in all four. `.gitattributes` keeps the `.jed`
  files CR LF on every checkout, as CUPL wrote them, since the file's checksum counts the line ends.
* **The leading edges:** every select is as quick as 1.8D's or quicker (the I/O, banked and ROM selects some 10-30 ns).
* **Fewer TTL chips:** the netlist differs from the one before it only as meant: the FFF registers' and clock's nets,
  U22's gone, `!RWB` and `nIRQ15` gone, `nIRQ`, `DMA`, `DMAB` and `PHI1_SRC` at their new pins, U24 pin 5 and the ROMs'
  /OE on GND (the ROMs' /OE since on their selects: *The review's fixes*), the bank registers' /OE on GND, U26B's nets, and the renumbered parts. Each GAL pin is on the net its
  `.pld` names. ERC: 110 messages, none new (two fewer of the local and global labels with one name). `verify.js`
  checks U9's strobes and read select against 1.8D's latch enables and read selects, and U10's `DMA` and U47's PHI1
  against U22's inverters: all match, on the fuse maps and on CUPL's equations. The PCB, updated from the schematic
  (*Not changed*, below), has its parts, references, values, footprints and pad nets.
* **Slot pin 9 and the PCB's set-up:** the netlist differs from the one before only by F1, C71-C74, `+3.3V`'s and
  `+3.3VF`'s pins and J11 pin 20 (open). ERC: 113 messages before and after, none new. DRC with the schematic, on a
  copy with the zones filled: no errors and no parity issues; 18 silk warnings (the moved parts' and H3's labels, to
  tidy) and the unrouted connections.
* **The review's fixes:** the netlist differs from the one before only as meant: U24 pin 4, U6 pin 22, J11 pin 24,
  C53 and C56 to GND; U30-U37 pin 24 to `nBRO_S`, U6 pin 24 to `nOSR_S`; RN1 pin 7 to CA1 and RN3 pin 9 to
  `nSPI_CS` (their unconnected nets gone); and the values. ERC: 106 messages, 109 before; gone are U43's undriven
  V+ and library issue (the LM334's symbol) and #PWR030's undriven GNDA; none new. `verify.js`: all match, on the
  fuse maps (with DDIR's hazards) and on CUPL's equations; `DECA.jed`'s two checksums are right, and `DECB.jed`
  made again from its `.pld` (comments only changed) has the same fuses. The PCB, updated from the schematic, has its
  values, fields and pad nets (U43's Digi-Key fields gone, the LM334's): a script compared each of its 195 footprints
  with the schematic (reference, value, footprint, fields and pad nets) and found no differences. To route:
  `nBRO_S` to U30-U37 pin 24 (U24 pin 4 no longer), `nOSR_S` to U6 pin 24 (pin 22 no longer), CA1 to RN1 pin 7 and
  `nSPI_CS` to RN3 pin 9. U24 pin 4, U6 pin 22, J11 pin 24, C53 and C56 join GND through the planes.
* **The review's small parts:** the netlist differs from the one before only by the fifteen new parts and their nets,
  J29's footprint and its pin 3 (GNDA), and the pins moved onto new nets: J10 pin 7 (to R6 and C81), J10 pin 8,
  J18-J25 pin 5, J27 pin 2 and J28 pin 16 (to `+5VF`), and U11 pin 3 (to `P_PHI0_SRC`). ERC: 104 messages, 106
  before; gone are U41's undriven RB (pin 15) and J29's library mismatch; none new. The two corrected notes change
  nothing else. The PCB, updated from the schematic: a script compared each of its 210 footprints with the schematic
  (reference, value, footprint, fields and pad nets) and found no differences. U11 is linked to its symbol's first
  unit as KiCad now lists it (R19 on its sheet changed the order), as *Update PCB from Schematic* would do. No
  courtyard overlaps, and no track or via touches a pad whose net changed; tracks, vias, zones and drawings are as
  before, the zones not filled.
* **The sound corner by hand, and no line in:** the netlist differs from the one before only by 1.8D's J29, R6 and
  R19 gone, with their two nets; ERC 104, none new. On the PCB, 22 parts moved (none of the tracks, vias or zones
  changed): every moved pad of a plane's net is still on its plane, and none comes within 0.2 mm of another net's
  track or via. 1.8D's R6 and R19 are off the board (no track was on them), J29's two nets with them. Then R32 and
  R33 renumbered R6 and R19: the netlist differs only by the two names, ERC 104 still; on the PCB the two references
  and C81's description (which names R6) changed. A script finds no difference from the schematic in the board's 207
  footprints; no courtyard overlaps, no silkscreen over a pad (24 before); zones not filled.
* **The `+5VF` strip:** filled on a copy, it is one piece of 1,348 mm² that holds all eight sockets' pin 5, each
  with three spokes; only In4's GND fill lost area (the same 1,348 mm² and its clearances), every other zone's fill
  is as before. The board differs only by the zone, saved unfilled.
* **The zones by hand:** the +3.3 V strip moved (y 73 to 84, and x -55.5 to -45.9 on its way down), clear of C82;
  the slots' `+3.3VF` strip is y 58.1 to 63.9 (to x -184.0); by the slots the -12 V band ends at y 68.1 and the
  +12 V band starts at y 68.5; and `+5VF` is two zones joined by two tracks (*The PCB*, above). F1 moved up to the
  +3.3 V strip, its pin 2 to C73 pin 1 by a 2 mm track on B.Cu (the old track, which F1's pin 1 then lay on, is
  gone); C82 moved a little; C82's and F2's values are on the silkscreen. Filled on a copy, each zone is one piece
  that holds its net's pads, but for `+5VF`'s J10 pin 8 and +3.3 V's J11 pins 12 and 13 (off the strip before as
  well); In4's GND is 14 pieces (was 15). The `+5VF` zones fill 283 and 146 mm², and their pads have three or four
  spokes. DRC with the schematic, on the filled copy: no violations and no parity issues. No silkscreen over a pad,
  no courtyard overlaps; saved unfilled.
* **J11's +3.3 V pins by hand:** pins 12 and 13 routed on B.Cu (1 mm), pin 12 to C55 pin 1 on the +3.3 V strip and
  pin 13 to pin 1; R6 moved 1.27 mm, its labels on the silkscreen; the -12 V, +3.3 V and `+5VF` strips' ends by J11
  trimmed (`+5VF`'s to y 152.8). Filled on a copy: +3.3 V is one piece with all seven of its pads, every zone one
  piece (In4's GND 13 pieces); DRC with the schematic: no violations, no parity issues. No silkscreen over a pad, no
  courtyard overlaps; saved unfilled.
* **The slots' +12 V and decoupling:** the netlist differs from the one before only by F3 and C83-C98 with their
  nets, and J12-J17 pin 17 on `+12VF` (from +12V). ERC: 104 messages, none new. The PCB, updated from the
  schematic: a script finds no difference from the schematic in its 224 footprints. Filled on a copy: +12V is one
  piece (J11, the sound section, F3 pin 1), `+12VF` one piece (F3 pin 2, the six slots' pin 17, C95 and C96), -12V
  one piece with C97 and C98; each new pad on a strip has four spokes; every zone one piece (In4's GND 13 pieces).
  DRC with the schematic: no violations, no parity issues. No silkscreen over a pad, no courtyard overlaps; saved
  unfilled.
* **The routing:** the user's DRC (2026-12-19): clean. On the saved board, the last unrouted connections of *The
  PCB* are routed (`P_PHI0_SRC`, `P_PHI0`, J10 pin 7's net and J10 pin 8), no track is on a plane layer, and every
  zone that isn't a keepout or a teardrop is filled.

## On the bench

Check these on a scope at 7.16 MHz, with slot cards in:

* **PHI2 at U8 pin 1, U9 pin 8 and U47 pin 1.** R26 (22 Ω) drives PHI2 into six slots, the VIA, the ACIA, U11,
  U47, U8 and U9; PHI2 now gates /WE and /OE directly and closes U47's latch, and the GALs' inputs have no hysteresis. If its edges are slow
  or ring, try 33-47 Ω for R26.
* **The clock:** `OSC` at U22 pin 2 (14.318 MHz, one clean edge each way: it clocks the counter) and U22's Q0-Q3
  (pins 14-11) at 7.16, 3.58, 1.79 and 0.89 MHz; PHI2 at the frequency J5-J8 select.
* **A banked RAM's read:** PHI2 at U11A pin 3 (the CPU's clock), `!RWB_M` (U9 pin 14) and a data line at the CPU
  (U1) for a read of $8000-$9FFF, the memory card in and out: the data steady 10 ns before the CPU's clock falls.
* **A bank register's write:** `nZPR0_W` (U9 pin 16), a bank line (U16 pin 11) and D0 for a write to $0000: the new
  byte on the bank line as the strobe ends, and only a few ns of U16 and U17 both driving as it starts.
* **An FFF register's write and read:** PHI2, `nFFF0_W` (U9 pin 22, U12's /LEAB) and D0 at U12 pin 3 for a write to
  $FFF0: D0 still steady a few ns after /LEAB rises; then T0 (U12 pin 22) holds it, and a read of $FFF0 gives it back.
* **A vector read:** PHI2 at U11A pin 3, `nVEC_S` (U9 pin 18) and a data line at the CPU while an IRQ is taken: the
  data steady 10 ns before the CPU's clock falls.
* **RWB during DMA:** with DMAB held low, U47 pin 18 lets go and R18 holds RWB high; with it high, RWB follows the
  CPU's (U1 pin 34) some 5-7.5 ns later.
* **`SR_OUT` (U47 pin 19)** should follow ACR bit 4: PHI2, D4 and pin 19 across writes to $FF0B, with no change after
  PHI2 falls.
* **`SPI_CLK` at the far header**, with a card on its cable: one clean edge each way.
* **The shift-in's hold:** PHI2, CB1, CB2 and the card's DO together. The read's set-up has a wide margin (some 280 ns,
  less the round trip); the hold at the sample edge is only the round trip itself (CB1's delay, U47, the card, U47, R14).
  The write side gives the card some 35-55 ns of set-up: plenty for an SD card, but check a slower device.
* **The VIA's CS hold** (10 ns after PHI2 falls): `nIO_S` now ends 3-7.5 ns after PHI2 falls, plus the LS154, sooner
  than 1.8D's.
* **`P_PHI0` at U1 pin 37**, through R19 (22 Ω): if its edges still overshoot or ring, try 33-47 Ω, as for R26.
* **U42A's output (pin 1, MP)** while the YM2151 plays, before C76 is fitted: if it rings or oscillates, fit C76
  (47 pF).
* **The front panel's reset:** RESB (U1 pin 40) low, at some 0.3 V, while the button is held, and no glitch on it
  from the cable when the button isn't pressed.

## Parts

* **U8 and U9: ATF22V10C-7PX** (both a must: U8 for the RAMs' /WE, U9 for the FFF registers' strobes and the reads'
  margin, above). U10 and U47 -10 or -15. One part for all four: -7PX. Each is a standard-power 22V10, on the order
  of 100 mA (see its datasheet's ICC); each has its 100 nF capacitor.
* **U16, U39 and U46: CY7C199C-15PXC** (the DIP CY7C199C is sold only as -15): the bank registers and the vectors.
  U16 and U39 work with a CY7C199-35PC, but the -15 shortens the overlap as a write starts (above); U46 wants a -25 or
  faster (above). The footprint is a 300 mil DIP-28; check the parts' width. (1.8D's 74LS219s were past their datasheet at 7.16 MHz besides: a 70 ns write and 60 ns of data set-up
  wanted, against a strobe of at most some 70 ns and 32 ns of set-up.)
* **U17, U40: 74ACT541** (the ACT part for its speed: the bank registers' data set-up, above).
* **U12-U15: 74F543** (DIP-24, 300 mil), the FFF registers. A 74F652 (both output enables, DIP-24 too) would do with
  other wiring; a 74F646 would not (one enable and a direction pin: it can't drive B all the time and A for a read).
* **U22: 74ACT161** (CD74ACT161E), the clock divider. **Y1: a 14.31818 MHz oscillator, 5 V, in an 8-pin DIP can**
  (half-size, pins 1, 4, 5 and 8; pin 1 is tied high, which enables an oscillator that has an enable).
* **U2: W65C22N6TPG-14, U3: W65C51N6TPG-14** (WDC, CMOS); the timing above is the W65C22N's. The W65C51N wants the
  BIOS made for it (`bios_wdc.bin`); its datasheet covers only 4 MHz.
* **U7, U25, U27-U29: HM628512BLP-5** (the B part, or an AS6C4008-55: check its SOP-32's width against U25-U29's
  footprint). The original HM628512's tWR (5 ns) is longer than a write's end allows (`RWB_M` rises at most some
  11.5 ns after PHI2 falls, and the address may move at 12.5); the B part's tWR is 0. The memory card wants the same
  (its -7s are short on a write's data set-up too: use -55s).
* **U43: DS1813-5** (TO-92), the reset supervisor (*The review's fixes*, above).
* **Capacitors:** 16 V or more (25 V better for C53 and C56, on ±12 V; 25 V for C79 and C80, 22 uF); ceramics X7R;
  C50, C52 and C76-C78 C0G. C59 and C65 (220 uF bipolar, an 8 mm footprint at 3.5 mm pitch): a Panasonic
  ECE-A1CN221U fits.
* **F1: Bourns MF-RHT200** (2 A hold, radial), the slots' +3.3 V fuse. **C72:** 47 uF electrolytic, 6.3 mm, 2.5 mm
  pitch.
* **F2: Bourns MF-RHT070** (0.7 A hold, radial), the `+5VF` fuse.
* **F3: Bourns MF-RHT050** (0.5 A hold, radial), the slots' +12 V fuse. **C95 and C97:** 47 uF, 25 V electrolytic,
  6.3 mm, 2.5 mm pitch.

## Not changed (as 1.8D)

* **IRQ vector mixing.** If a more urgent line asserts between the CPU's reads of $FFFE and $FFFF, U10's index changes
  and the two bytes come from different vectors. That is harmless while all 16 vectors share a high byte. Latching
  the index when $FFFE is read would want a spare GAL output, and none is left (U10's pin 23 is `DMA` now).
* **The PCB** (`hydra-16.kicad_pcb`) is updated from the schematic (parts matched by their symbols' UUIDs, as
  *Tools > Update PCB from Schematic* does), placed and routed for 1.9A: every part is on the board, 1.8D's slot bus
  on F.Cu kept and the rest routed again, the zones filled. The BOM is made from the PCB. Its set-up and routing are
  under *The PCB*, above.

## Software

The decode and the IRQs are 1.8D's, and with the shift register off (as at reset) the SPI is 1.8D's too, so the same
ROMs run, gpio's `ca2` with them. But:

* **The kernel's `T2_ON`** (`base/kernel/irq.s`) writes the ACR each time a task takes timer 2, to clear bit 5 (pulse
  counting), which nothing sets. It can come in the middle of a shift-register byte (see *Write the ACR only between
  bytes*). Drop the write: the boot (`reset.s`) already clears bit 5. Then only the storage driver writes the ACR after
  the boot.
* **The storage driver** needs a shift-register path for reads and writes, and a way to know it works. Try it once a
  card has started (bit-banged): send a command that answers at once, such as CMD58, through the shift register, then
  read up to 8 bytes for its R1. A 1.9A board gets the answer (bit 7 clear). A 1.8D board gets $FF: CB1 and CB2 go
  nowhere there, so no clock reaches the card, and CB2 floats where the command's last bit (an end bit, 1) left it.
  The same test finds a card that won't take mode 3, which stays bit-banged too.
* **The emulator** would need the VIA's shift register and the SPI glue to test a 1.9A path.
* **The docs** describe 1.9A (2026-12-19): `docs/02-hardware/devices.md` has CB1, CB2 and the shift register (not
  used yet), `architecture.md` the GALs, and the manual the GALs' programming and the new parts.
