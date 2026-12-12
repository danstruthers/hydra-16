# Hydra-16 V1.9A: what changed from 1.8D

Four things:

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

Everything else is 1.8D's. The schematic's spare gates are tied off one way throughout, and each IC has one 100 nF
capacitor.

## The GALs

The sources, fuse maps and a checker are in `gal/` (see `gal/README.md`).

| Part | Chip | Source | Sheet | Replaces (1.8D) |
| :--- | :--- | :--- | :--- | :--- |
| U8 | ATF22V10C**-7** | `deca.pld` | AddressDecode | the decode from A15-A4 and PHI2: 1.8D's U8, U9 (74LS260), U10 (74F20), U12 (74F86), U13 (74F32), U14 (74F30), U15 (74F00), U16 (74F32), U20 (74F138); also `RWB_M` (1.8D's U61B) and `DDIR_S` (U11B's) |
| U9 | ATF22V10C**-7** | `decb.pld` | AddressDecode | with U8: the selects in $FFFx, the OS ROM's select and the bank registers' write strobes, and 1.8D's U56 (74F32); also `!RWB_M` (1.8D's U61C) |
| U10 | ATF22V10C | `irq.pld` | IRQ_P_E | the IRQ priority encoder: 1.8D's U17, U18 (74LS148) and U44 (74F00) |
| U47 | ATF22V10C | `spi.pld` | SPI | the SPI glue (a 74HCT00 and a 74HCT126 in the first 1.9A draft), and its copy of the VIA's ACR bit 4; also the CPU's RWB onto the bus: 1.8D's U61 (74F125) |

`node gal/verify.js` checks each fuse map over every input combination: the decode pair (2^18 cases) and the IRQ encoder
(2^16) against a gate-by-gate model of the 1.8D logic they replace, the SPI glue (2^17, its latch's state among them)
against the VIA's ACR as the VIA keeps it, and its RWB buffer against 1.8D's U61A. It also checks that the SPI's latch and `SPI_MOSI` have no static hazard.

**Parts gone (1.8D's numbers):** U8, U9, U10, U12, U13, U14, U15, U16, U17, U18, U20, U44, U56 and U61, IC1-IC8, and
the capacitors C13, C16, C17, C18, C19, C20, C21, C22, C58, C59, C60, C61, C72 and C79. Each sheet has one 100 nF capacitor an
IC: AddressDecode's six (C14, C15, C23-C26) for U8, U9, U11, U19, U21 and U22; ZPMirrorRAM's C27-C30 for U51-U54;
IRQ_P_E's three (C57, C62, C63) for U46, U10 and U45; C72 for U47. Place them at their chips when the PCB is updated.

### Renumbered

Part numbers in this document are 1.9A's; a part that is gone is named as 1.8D's ("1.8D's U8"). The 1.9A numbers have
no gaps: U1-U54, C1-C78, R1-R29, J1-J29, IC1. To close them, only the parts numbered above each count moved, each into a gap
(the GALs into the numbers of the decode and IRQ chips they replace), so every other part keeps its 1.8D number:

| Prefix | 1.8D or first 1.9A draft → 1.9A |
| :--- | :--- |
| U | U63 → U8, U64 → U9, U65 → U10 (the GALs); U51 → U12, U52 → U13, U53 → U14, U54 → U15, U55 → U16, U57 → U17 (FFF_Registers); U58 → U18, U59 → U20, U60 → U44 (Buffers); U62 → U47 (SPI); U55 → U46 (IRQ_P_E's vector SRAM, U55 in the first CY7C199 draft) |
| C | C83 → C11, C84 → C13, C85 → C16, C86-C89 → C17-C20, C90 → C21, C91 → C22, C92 → C59, C93 → C65 (all 1.8D's); C94 → C72 (SPI); C80 → C58, C81 → C60, C82 → C61 (Sound) |
| R | R30-R33 → R8-R11 (Sound); R34 → R12, R36 → R14, R37 → R15, R38 → R16, R39 → R17 (SPI); R40 → R18 (Buffers) |
| J | J30 → J4 (the ACIA's CTS jumper; 1.8C's J4 was RDY's jumper, which R28 replaced in 1.8D) |
| IC | IC9 → IC1 (the mixer's NJM4556A, on Sound: 1.8D's IC1-IC8 are gone) |

U51-U54 and U46 are new: the bank registers' SRAMs and buffers, and the vectors' SRAM.

The docs (`docs/`, `manual/`) describe the 1.8D board and keep its numbers.

### Signals

* **U8** makes `nIO_S`, `nBRA_S` and `nBRO_S` (as 1.8D's U8-U16 did), and three partial selects that only U9 uses:
  `nROMH_S` (PHI2 high, $E000-$FEFF), `nSYS_S` (PHI2 high, $FFF0-$FFFF) and `nZPW_S` (a write to $0000-$000F, PHI2
  high). `nBRA_S` ($8000-$9FFF) is not gated with PHI2 (below). It also makes `RWB_M` (below) and `DDIR_S`, the
  data transceiver U20's direction (PHI2 AND NOT RWB, as U11B made it).
* **U9** makes `nOSR_S`, `nFFF0_S`-`nFFF3_S` (as 1.8D's U20 and U56 did), `nVEC_S` (pin 18: $FFFE-$FFFF while PHI2 is
  high, 1.8D's `nFFFE_S` and `nFFFF_S` in one, for U46; pin 17 is unused) and `nZPR0_W` and `nZPR1_W`,
  the bank registers' write strobes on ZPMirrorRAM (1.8D's U16, units 2 and 4), and `!RWB_M`, the RAMs' /OE, from PHI2
  and RWB (pins 8 and 9; *The RAMs' reads*, below). Its spare inputs (pins 10, 11 and 13) are tied low.
* **U10** takes `nIRQ0`-`nIRQ15` and gives `IRQ` (high while any line is asserted, as 1.8D's U44 gave it) and `IRQE0`-`IRQE3`,
  the vector index (the most urgent line's number XOR 7), into U45 (74F157) as the outputs of 1.8D's U17 and U18 went.
* **U47** (SPI): `SR_OUT` (pin 19, not brought out) is a copy of the VIA's ACR bit 4, the shift register's direction (1:
  a shift-out mode, the VIA drives CB2). U47 takes D4 at each CPU write to the ACR ($FF0B: `nIOP0_S` low, A3-A0 1011,
  RWB low, PHI2 high), as the VIA does, and RESB clears it, as the VIA's reset clears its ACR. `SPI_CLK = VIA_SCLK AND
  CB1`; `SPI_MOSI` is CB2 while `SR_OUT` is 1, else `VIA_MOSI`; `MISO_BUF` (to CB2 through R14) is `SPI_MISO`, driven
  only while `SR_OUT` is 0. Consensus terms (`D4 AND SR_OUT`, `VIA_MOSI AND CB2`) hold the latch steady as PHI2 falls
  and `SPI_MOSI` steady while `SR_OUT` changes. U47 also drives `RWB` (pin 18) from the CPU's `P_RWB` (pin 17) while
  `DMAB` (pin 16) is high, and lets go of it while a DMA master has the bus, as 1.8D's U61A (74F125, DMA on its /OE)
  did: some 1.5 ns slower (7.5 ns at most for a -7). Pin 20 is unused.
* **`nIOP15_S`**, U19's last output, went to 1.8D's U16 only to be ORed away. U19 pin 17 has a no-connect mark now.
* The address lines reach U8 and U9 as they reached the 1.8D chips: A15-A4 by local labels off the `A[0..15]` bus, A3-A0
  by global labels.

### Spares

Every unused gate is drawn and tied off the same way: its inputs to a rail, its output with a no-connect mark.

* **U11B, U11C, U11D** (74ACT08): inputs to GND. U11A is still the CPU's clock gate (`P_PHI0` = DMAB AND PHI2), which
  wants the ACT part's CMOS levels.
* **U22** (74ACT240): the !A0 and !A3 buffers' inputs (pins 13 and 17) to GND, their outputs (7 and 3) unconnected. U22
  still inverts RWB, DMAB, PHI2 and IRQ.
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
before the address can move (+12.5 ns at the RAMs); a -10 is not. **U8 must be an ATF22V10C-7 (DIP: -7PX).** U9
should be a -7 too: it gates the RAMs' /OE (below), and its selects come through U8 and then U9 (15 ns with two -7s).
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

**The bank registers** (ZPMirrorRAM): U51 holds the tasks' RAM banks and U53 their ROM banks, one byte a task, at the
address T0-T3. /CE is tied low, so each one's I/O drives `RAMB0`-`RAMB7` (or `ROMB0`-`ROMB7`) all the time, as the
LS219s' outputs did. A write to $0000 (or $0001) takes `nZPR0_W` (`nZPR1_W`) low while PHI2 is high; that is U51's
/OE and /WE, and U52's (U54's) enable, so U52 puts D0-D7 on U51's I/O while U51's outputs are off, and U51 stores them
as the strobe ends. D2 goes to bit 3 and D3 to bit 2, as on 1.8D (U52's and U54's inputs are crossed, as IC1's and
IC3's were).

* **During the strobe** the bank lines carry the byte being written, not the old one. That is harmless: a cycle that
  writes $0000 or $0001 selects neither bank window.
* **The write's timing:** the CPU's data is on D0-D7 some 34 ns after PHI2 rises (tMDS 25 ns, U20 9) and at U51 9 ns
  after that (the ACT541); /WE rises as PHI2 falls, plus U8 and U9: some 25 ns of set-up, against tSD 15-20 ns for a
  -35. The write pulse is some 55 ns against tPWE 20-30.
* **As the strobe starts,** U51 turns its outputs off (tHZOE, up to some 15 ns for a -35) as U52 turns its on (2-9
  ns), so the two can both drive for a few ns, with different values if the register changes. As it ends, U51 drives
  again the byte U52 was driving, so they agree.
* **A task switch** (a write to T) changes the bank lines tAA after T settles: 35 ns for a -35 (the LS219: 35-50).

**The vectors** (IRQ_P_E): U46 holds 16 vectors at A1-A4 = q0-q3 (U45: V, or the IRQ index while IRQ is high), A0 the
byte ($FFFE the low, $FFFF the high). /CE is `nVEC_S` ($FFFE-$FFFF while PHI2 is high), /OE `!RWB`, and /WE `RWB_M`,
the RAMs' gated /WE.

* **A read:** `nVEC_S` falls up to 15 ns after PHI2 rises (U8, then U9), the data are on the bus tACE later and at
  the CPU 9 ns after that (U20): 49 ns with a -25, against the 59.8 ns PHI2's high time leaves after the CPU's 10 ns
  of set-up (and the CPU's clock is U11A's delay later still). **U46 should be a -25 or faster:** a -35 leaves only
  some 1-2 ns at worst case.
* **A write:** A0 picks the byte, and it is the CPU's address line, so the write has to end before A0 can move. /WE
  is `RWB_M`, which is back high 9.5-11.5 ns after PHI2 falls, before the address moves (12.5 ns at the RAMs), as
  for the other RAMs; /CE (`nVEC_S`) may stay low a few ns longer, which is only a read. /OE is `!RWB`, so U46's
  outputs stay off through a write cycle.
* As on 1.8D, a vector is written at the entry V selects only while no IRQ line is active (the kernel's `IRQ_INIT`
  does that): with a line active, q is that line's index.

### Levels

The GALs' outputs are TTL-level (2.4 V minimum high). Everything they drive takes that: the 74LS, 74F and 74ACT parts,
the HM628512 RAMs (VIH 2.2 V), the SST39SF ROMs and the W65C22N. A **W65C22S** (CMOS inputs, 0.8 VDD for a high) on CB2
would want `MISO_BUF` checked on a scope. At so light a load the GAL's output goes close to 5 V, but that is not
guaranteed.

The four GALs draw some 0.2-0.3 A more than the TTL they replace (an ATF22V10C: 65 mA typical, 115 mA at most). The
CY7C199s' outputs and inputs are TTL-level too (VIH 2.2 V). U51 and U53 are always selected, so they draw their
operating current (see the datasheet's ICC for the grade used); U46 is in standby but while $FFFE-$FFFF is read or
written.

## SPI: the new sheet (`SPI.kicad_sch`)

| Part | Value | What |
| :--- | :--- | :--- |
| U47 | ATF22V10C | `SPI_CLK`, `SPI_MOSI`, `MISO_BUF` and `SR_OUT`, as above; and `RWB` from `P_RWB` (1.8D's U61A, on Buffers). |
| R12 | 10K | CB1 pulled up: while the shift register is off, CB1 is an input and `SPI_CLK` follows PB0. |
| R14 | 470 Ω (471) | `MISO_BUF` to CB2. It limits the current if CB2 drives while U47 does (a software mistake), and slows the edge at CB2, which helps the shift-in's hold. |
| R15 | 47K (473) | `SPI_MISO` pulled up: an idle line reads 1. 47K feeds little current into a 3.3 V device's output. |
| R16, R17 | 33 Ω (330) | In series with `SPI_CLK` and `SPI_MOSI` at U47's outputs. The GAL's edges (2-3 ns) are quicker than PB0's were, into six slots, eight headers and their cables: unterminated, they can ring and clock a card twice. |
| C72 | 100 nF | U47's decoupling. |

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

* U2's PB0 is `VIA_SCLK` and its PB2 `VIA_MOSI`, both only into the SPI sheet. `SPI_CLK` and `SPI_MOSI` are U47's
  outputs, through R16 and R17.
* U2's CB1 and CB2 (unconnected in 1.8D) go to the SPI sheet.
* U47 reads the VIA's own select (`nIOP0_S`), register select (A0-A3), D4, RWB, PHI2 and RESB: the nets the VIA reads.
* U2's CA2 goes to the user port, J27 pin 12 and J28 pin 11, as in 1.8D.
* `SPI_MISO` still goes to PB7.
* The CPU's RWB (`P_RWB`, U1 pin 34) and `DMAB` go to U47 (pins 17 and 16), and U47 pin 18 drives `RWB`, where 1.8D's
  U61A did (on Buffers).
* Every sheet's revision is 1.9A. The root sheet has an SPI box, between SharedMemory and FFF_Registers.

## Checked

* **The logic, pin by pin:** every kept part's gates (from the 1.8D netlist) and the GALs (from their `.jed` fuse maps)
  simulated over every input combination (2^18 for the decode, 2^16 for the IRQs), on both boards, and every pin of every
  kept part compared. The only differences are the ones meant: `RWB_M` and `!RWB_M` high while PHI2 is low, `nBRA_S` low at
  $8000-$9FFF while PHI2 is low, U23's ~E1 low, and `nVEC_S` for `nFFFE_S` and `nFFFF_S`. `DDIR_S`, now from U8,
  matches U11B's in every case. The SPI glue,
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

## On the bench

Check these on a scope at 7.16 MHz, with slot cards in:

* **PHI2 at U8 pin 1, U9 pin 8 and U47 pin 1.** R26 (22 Ω) drives PHI2 into six slots, the VIA, the ACIA, U22, U11,
  U47, U8 and U9; PHI2 now gates /WE and /OE directly and closes U47's latch, and the GALs' inputs have no hysteresis. If its edges are slow
  or ring, try 33-47 Ω for R26.
* **A banked RAM's read:** PHI2 at U11A pin 3 (the CPU's clock), `!RWB_M` (U9 pin 14) and a data line at the CPU
  (U1) for a read of $8000-$9FFF, the memory card in and out: the data steady 10 ns before the CPU's clock falls.
* **A bank register's write:** `nZPR0_W` (U9 pin 16), a bank line (U51 pin 11) and D0 for a write to $0000: the new
  byte on the bank line as the strobe ends, and only a few ns of U51 and U52 both driving as it starts.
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

## Parts

* **U8 and U9: ATF22V10C-7PX** (U8 a must; U9 for the reads' margin, above). U10 and U47 -10 or -15. One part for all
  four: -7PX. Each is a standard-power 22V10, on the order of 100 mA (see its datasheet's ICC); each has its 100 nF
  capacitor.
* **U51, U53: CY7C199-35PC** (or faster), the bank registers. **U46: CY7C199-25PC or faster**, the vectors (above).
  The footprint is a 300 mil DIP-28; check the parts' width. (1.8D's 74LS219s were past their datasheet at 7.16 MHz
  besides: a 70 ns write and 60 ns of data set-up wanted, against a strobe of at most some 70 ns and 32 ns of set-up.)
* **U52, U54: 74ACT541** (the ACT part for its speed: the bank registers' data set-up, above).
* **U2's value** is still R65C22-P2 (a 2 MHz Rockwell part, from 1.8D); the timing above is a W65C22N's.

## Not changed (as 1.8D)

* **IRQ vector mixing.** If a more urgent line asserts between the CPU's reads of $FFFE and $FFFF, U10's index changes
  and the two bytes come from different vectors. That is harmless while all 16 vectors share a high byte. U10's spare
  pin 23 could latch the index when $FFFE is read.
* **Reads are close at 7.16 MHz.** The DIP SST39SF040 is sold only as -70 (tCE 70 ns, against a gated window of 69.8),
  so the ROMs run on typical parts, not worst case. 1.9A's quicker selects help.
* **The PCB** (`hydra-16.kicad_pcb`) is updated from the schematic, as *Tools > Update PCB from Schematic* does (parts
  matched by their symbols' UUIDs), but not yet placed or routed. The parts listed above are gone; U8, U9, U10 and U47
  (DIP-24), U51, U53 and U46 (DIP-28), U52 and U54 (DIP-20), C27-C30, C57 and C72 (at their new chips), and R12 and
  R14-R18 wait in two rows under the board's bottom edge. The renumbered parts (Sound's C80-C82 now C58, C60 and C61,
  IC9 IC1, and the rest) keep their places and tracks, and a net whose name changed keeps its tracks. The tracks
  of the parts that are gone are left, dangling, for KiCad's *Cleanup Tracks & Vias*; some still reach a pad whose net
  changed (U11's spare inputs, now on GND) and show as shorts in DRC. The BOM (`hydra-16-1.8D.csv`)
  comes from the PCB, so it is made again once the board is done.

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
* **The docs** that mention CB1 and CB2 or the board's TTL decode: `docs/02-hardware/devices.md` (CB1 and CB2 not
  brought out) and `architecture.md` (no programmable logic; the TTL decode chips).
