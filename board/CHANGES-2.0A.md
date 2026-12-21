# Hydra-16 V2.0A: what changed from 1.9A

2.0A starts from 1.9A (branch V1.9A at 0bde62c6). These are the settled parts, the clock and the time chip among
them (`PLAN-2.0A-CLOCK.md` has the clock's design and timing). The PCB isn't laid out yet (see *Not done yet*, below).

* **Memory slots:** four 40-contact card slots (TE 5-5530843-4: J1, J2, J29, J30). They replace 1.9A's memory card
  headers (J1, J2) and its shared RAM (U25, U27-U29, four HM628512s).
  * Each slot takes a card of four CY7C1069Gs (2 MB, 10 ns, 5 V), one chip for each module select.
  * Slot 0's chip 0 is the shared RAM (banks $F0-$FF); its other three chips are modules 0-2. Slot 1 holds modules
    3-6, slot 2 modules 7-10, and slot 3 modules 11-14.
  * With all four cards there are 15 modules: 240 banks (1,920K) per task, plus the shared RAM's 16 banks. With one
    card there are three modules, 48 banks, as on the board in use now.
* **The modules' selects are static:**
  * U23 (ZPMirrorRAM) decodes the RAM bank register's high nibble with both its enables tied low (~E0 was U8's
    `nBRA_S`). So `nBRC0_S`-`nBRC15_S` follow $00 alone.
  * A new GAL, U27, makes the window's strobes, `nWOE` and `nWWE`: a read or a write of $8000-$9FFF while PHI2 is
    high. They are the slots' /OE and /WE.
  * U25 (now a 74ACT157) puts U0-U3 on the chips' A13-A16 for the shared RAM (`nBRC15_S` low), and T0-T3
    otherwise. RAMB0-RAMB3 are their A17-A20.
* **The O/S ROM in 4K pages** (V2.0's paging):
  * $F000-$FFFF is always the ROM's first 4K, page 0: the vectors (the reset vector points into it) and the kernel's
    common code.
  * $E000-$EFFF is the 4K page that W0-W6 pick: pages 1-127 (page 0 there is the fixed 4K again).
  * U27 makes U6's A12-A18 (V2.0's GAL G, which fixed page 1). U6 is an SST39SF040 (512K, as 1.9A's U6). With page 0
    at the bottom of the chip, a smaller chip takes the same image cut short: an SST39SF010A has pages 1-31, an '020A
    1-63 (pin 1, A18, is not connected inside either, nor the '010A's pin 30, A17).
  * W6 is U15's B6, not connected on 1.9A. A '040 is the largest of these ROMs, so W7 (B7) is free for the clock's
    slow mode (below).
  * 1.9A paged all of $E000-$FFFF, 8K at a time, so the kernel's ROM layout changes (see *Software*).
* **A switch register at $FFF4** (V2.0's Z register):
  * J31 is a 2 x 8 header: the odd contacts are bits 7-0, the even ones +5 V.
  * RN5 holds 10k pull-downs, and U28 (74ACT541) puts the switches on D0-D7. A closed switch reads 1.
  * U9's `nFFFR_S` now covers $FFF4 too, and U26A splits it on A2. $FFF0-$FFF3 go to U26B (`nTUVW_R`), and $FFF4 to
    U28 (`nFFF4_R`).
* **The ACIA's own clock:** Y2, a 1.8432 MHz oscillator can, is `SER_CLK`, so the baud rates are exact. 1.9A's
  OSC/8 (1.78977 MHz, from its U22) was 2.9% slow.
* **The clock:** U29, a new GAL (`clk.pld`, an ATF22V10C-7 clocked by Y1's 14.31818 MHz), makes every clock. It
  replaces U22 (the 74ACT161 divider) and J6-J8 (1.9A's PHI2 jumpers).
  * The CPU, the memory and slot 0's ports run at 7.16 MHz, or at 3.58 MHz while W7 (U15's B7) is set or a DMA master
    has the bus. An access to $FF10-$FFEF (the ACIA and the other slots' ports) waits for `IO_PHI2` and takes one
    3.58 MHz cycle, as on 1.9A. The slots' PHI2 and PHI1 are the CPU's, as before.
  * J5 is now *slot 0 fast*: fitted, it pulls U29's `nVFAST` low and slot 0's ports ($FF20-$FF3F, the Vera X card's)
    run at 7.16 MHz. R31 is its pull-up.
  * The VIA (U2) runs on `VIA_PHI2`, a steady 7.16 MHz, in both modes. Its CS1 is U29's `VIA_EN` (it was tied to
    +5 V) and its CS2B is U8's `nIOU` ($FF00-$FFEF; it was U19's `nIOP0_S`). It must be a WDC W65C22 (S or N) -14.
  * The ACIA (U3) runs on `IO_PHI2`, a steady 3.58 MHz, and the YM2151's `SND_CLK_SRC` is the same clock.
* **The time chip:** U22 is now an MCP7940N (PDIP-8) on the I2C bus at $6F, with 64 bytes of battery-backed SRAM. Y3
  (32.768 kHz, 6 pF load: Abracon AB26T-32.768KHZ-6 or -6-B) has C100 and C101 (5.6 pF C0G) for its load, BT1 is a
  CR2032 in a Keystone 103 holder, and C99 decouples U22. MFP is not connected. U7 is a plain 512K SRAM; a DS1747
  there still works.

The sheet `SharedMem.kicad_sch` is now `MemorySlots.kicad_sch` ("Memory Slots and Switch Register"). Its sheet name is
MemorySlots.

## The slots

Odd contacts are one row and even contacts the other.

| Contact | Signal | Contact | Signal |
| :-- | :-- | :-- | :-- |
| 1 | +5V | 2 | GND |
| 3 | A0 | 4 | D0 |
| 5 | A1 | 6 | D1 |
| 7 | A2 | 8 | D2 |
| 9 | A3 | 10 | D3 |
| 11 | A4 | 12 | D4 |
| 13 | A5 | 14 | D5 |
| 15 | A6 | 16 | D6 |
| 17 | A7 | 18 | D7 |
| 19 | A8 | 20 | GND |
| 21 | A9 | 22 | `nWOE`: /OE, a read of $8000-$9FFF while PHI2 is high |
| 23 | A10 | 24 | `RAMB_M0`: A17 |
| 25 | A11 | 26 | `RAMB_M1`: A18 |
| 27 | A12 | 28 | `RAMB_M2`: A19 |
| 29 | `TU_M0`: A13 (U0 for the shared RAM, else T0) | 30 | `RAMB_M3`: A20 |
| 31 | `TU_M1`: A14 | 32 | chip 0's /CE |
| 33 | `TU_M2`: A15 | 34 | chip 1's /CE |
| 35 | `TU_M3`: A16 | 36 | chip 2's /CE |
| 37 | `nWWE`: /WE, a write of $8000-$9FFF while PHI2 is high | 38 | chip 3's /CE |
| 39 | GND | 40 | +5V |

| Slot | Ref | Chip 0 | Chip 1 | Chip 2 | Chip 3 |
| :-- | :-- | :-- | :-- | :-- | :-- |
| 0 (required) | J1 | `nBRC15_S` (the shared RAM) | `nBRC0_S` (module 0) | `nBRC1_S` | `nBRC2_S` |
| 1 | J2 | `nBRC3_S` | `nBRC4_S` | `nBRC5_S` | `nBRC6_S` |
| 2 | J29 | `nBRC7_S` | `nBRC8_S` | `nBRC9_S` | `nBRC10_S` |
| 3 | J30 | `nBRC11_S` | `nBRC12_S` | `nBRC13_S` | `nBRC14_S` |

* **Footprint:** `hydra-16:TE_5-5530843-4`, in the new project library `res/hydra-16.pretty` (the project's new
  `fp-lib-table`). It is drawn as the 62-contact slots' TE_7-5530843-0 is:
  * Rows 4.85 mm apart, and 1.64 mm pads on 1.09 mm holes.
  * Odd contacts on one row, with contact 1's pad square.
  * The body runs 0.18 in past the end contacts.
* **Reversed card:** power survives a card put in backwards (contacts 1 and 40 are both +5 V, 2 and 39 both GND). But
  contact 20 (GND) would meet A9, and the chips' pins would meet bus lines. So the card needs a polarizing key or a
  clear mark (see *Not done yet*).

**The card** is in `MemoryModuleCard/`, designed and placed but not routed. It has:
* U1-U4, CY7C1069G-10ZSXI in TSOP II-54.
* R1-R8, 22R in series on D0-D7.
* A 100 nF capacitor on each VCC pin (C1-C20), and C21-C22, 10 uF.
* 40 gold fingers: odd contacts on B.Cu, even on F.Cu.
* Six layers: an In1 GND plane and an In4 +5V plane.
* A size of 52.98 x 32.0 mm. The slot's card opening is 2.100 in, and TE puts the outer contacts 0.093 in in from the
  card's sides.

Its ERC is clean, and its DRC shows only the unrouted pads and the bare planes.

## The GALs

The sources, fuse maps and checker are in `gal/`.

* **U27** (`mem.pld`, `MEM.jed`, an ATF22V10C**-7**, root sheet) is new: U6's A12-A18 (pins 23-17), and `nWOE` and `nWWE`
  (pins 16, 15); W0-W6 come in on pins 7-11, 13 and 14. It must be a -7: a write's /WE rises one GAL delay after PHI2
  falls, inside the 65C02's 10 ns of hold. Every pin is used.
* **U29** (`clk.pld`, `CLK.jed`, an ATF22V10C**-7**, Clocks) is new: PHI2, PHI1, `VIA_PHI2`, `IO_PHI2`, `SND_CLK_SRC`
  and `VIA_EN` (pins 23-19 and 16) from OSC, `nIOU`, A7-A4, W7, DMAB and `nVFAST` (pins 1-9). Pins 15, 17 and 18 are
  registers it uses inside; 10, 11 and 13 are tied low and 14 is open.
* **U9** (`decb.pld`) has one more term: `nFFFR_S` is a read of $FFF0-$FFF4. PHI2 now gates OSR, FFFR and VEC, since
  U8's ROMH and SYS no longer do.
* **U8** (`deca.pld`): pin 22 (1.9A's `nBRA_S`) is `nIOU`, $FF00-$FFEF, not gated. `nIO_S` covers $FF10-$FFEF
  alone, so U19's S0 (`nIOP0_S`, the VIA's select) is open. ROMH and SYS lose their PHI2 term.
* **U47** (`spi.pld`): pin 1 is `VIA_PHI2`, pin 3 `VIA_EN`, and pin 20, which made PHI1 on 1.9A, is an input, `nIOU`.

`node gal/verify.js` (the fuse maps) and `node gal/verify.js --doc` (CUPL's equations) both print `all match`. They now
model the $FFF4 read through U26A and U26B, and check U27's ROM address (page 0 fixed at $F000, page W at $E000)
and the window's strobes (2^13 cases). And they run U29's fuse map tick by tick (`jedsim.js` steps the 22V10's
registers): random accesses with J5 on and off, slow mode and DMA, and power-up from all 512 register states.

## Parts

* **Gone:**
  * U25, U27, U28 and U29 (HM628512BLP-5, the shared RAM).
  * J1 (1 x 32) and J2 (1 x 24), the memory card headers.
  * U22 (74ACT161, the clock divider) and J6-J8 (1.9A's PHI2 jumpers).
* **Numbers used again:**
  * U25 is now the 74ACT157, U27 the ATF22V10C-7 and U28 the 74ACT541.
  * C34-C37 decouple U25, U27, U28 and Y2. C33 stays U26's and moved with U26A.
  * J1 and J2 are slots 0 and 1.
  * U22 is the MCP7940N and U29 the clock GAL (ATF22V10C-7).
  * J5 is *slot 0 fast* (1.9A's PHI2 jumper for OSC/16), and R31 its pull-up (1.9A's pull-down on `PHI2_SRC`).
* **New:**
  * J29 and J30, slots 2 and 3. These numbers have been free since 1.9A.
  * J31, the switch header (2 x 8, 2.54 mm).
  * RN5, 10k x 8, SIP-9.
  * Y2, the 1.8432 MHz oscillator (8-pin DIP can).
  * Y3, a 32.768 kHz crystal (Abracon AB26T-32.768KHZ-6 or -6-B), with C100 and C101 (5R6 C0G).
  * BT1, a CR2032 holder (Keystone 103), and C99 (104).
* **Changed:** U6's value is SST39SF040 (1.9A's was SST39SF0x0A).

J6-J8 are gaps in the numbers for now. Any gaps are closed at the end of 2.0A, as they were for 1.9A.

## Checked

* **ERC:** as 1.9A's, with nothing new. The +5V net keeps its
  name: U27's VCC takes a +5V global label, as 1.9A's J2 did. KiCad ranks global labels above power symbols, so the
  root's SOB label (tied to +5 V) would otherwise have named the net. VBAT (U22's battery pin) has a power flag, since
  BT1 is passive.
* **The netlist, pin by pin against 1.9A's:** every change is one of these:
  * The slots, as tabled above.
  * U25's select and outputs.
  * U26A, U28, J31 and RN5.
  * Y2 on R25 (`SER_CLK_SRC`).
  * U6's A12-A18 from U27; W6 (U15's B6) to U27.
  * U23's ~E0 on GND.
  * The clock: U29's pins; U2's φ2 on `VIA_PHI2`, CS1 on `VIA_EN` and CS2B on `nIOU`; U3's φ2 on `IO_PHI2`; U47's
    pins 1, 3 and 20; U8's pin 22 `nIOU`; U19's S0 open; W7 (U15's B7) to U29; J5 and R31 on `nVFAST`.
  * The time chip: U22, Y3, C99-C101 and BT1, U22 on `I2C_SCL` and `I2C_SDA`.
* **Each changed sheet:** rendered and looked over (Memory Slots, the root, ZPMirrorRAM, AddressDecode, Buffers, FFF
  Registers, Clocks). Their notes say what changed, under "2.0A".

## Not done yet

* **The PCB:**
  * The four slots, U25, U27, U28, J31, RN5, Y2 and C34-C37 have to be placed, and U29, U22 (the MCP7940N), Y3,
    C99-C101 and BT1. Y3, C100 and C101 sit by U22 on a ground pour of their own, with no tracks under them.
  * J1 and J2 have new footprints.
  * 1.9A's U25, U27-U29, U22 and J6-J8 come off.
* **The card:**
  * **JLCPCB's limit:** it bevels no gold-finger board smaller than 50 x 50 mm. Either the card grows to 50 mm, or
    it's ordered as a panel of two.
  * **Bevel:** 30 or 45 degrees. JLCPCB recommends 30.
  * **Fingers:** TE's card drawing may want 1.65 mm fingers, not 1.78 mm. That comes from a poor text copy of the
    drawing and is not confirmed.
  * **The key:** TE's 650025-2 key plug sits in the slot between two contacts, so no contact is lost. The card would
    need a matching cut, with the pads beside it narrowed.
* **Power:** the selects are static, so every chip but the selected one is in standby. The CY7C1069G draws up to
  40 mA in standby at TTL levels (ISB1) and 20-30 mA at CMOS levels (ISB2). For 15 idle chips with all four cards,
  that is up to 0.6 A, which belongs in the power budget.

## Software

Nothing in the software knows 2.0A yet.

* **The kernel's O/S ROM layout:** the fixed 4K (page 0, at $F000) and 4K pages at $E000, in place of 8K pages over all
  of $E000-$FFFF.
* **The ROM image:** built to match the new layout.
* **Memory:** modules 0-14 at 2 MB each, up to 240 banks a task.
* **hwtest:**
  * Its module probe names 1.9A's J1 and J2 pins; on 2.0A these are slot contacts.
  * Its shared RAM tests name U25 and U27-U29.
* **The emulator:** the 4K pages, the switch register at $FFF4, and up to 15 modules.
* **The clock** (`PLAN-2.0A-CLOCK.md` has the list): W7 to set and read; `CPU_CLOCK_MULT` split into the VIA's clock
  (7.16 MHz in both modes) and the CPU's; delay loops timed for 7.16 MHz; the SPI driver for the VIA's shift register;
  hwtest's speed tests; the emulator's 7.16 MHz base, slow accesses and slot 0's speed.
* **The time chip:** kdev's clock reads U22 over `/dev/i2c` (and looks for a DS1747 in U7 when nothing answers);
  the emulator's `i2c.js` gets an MCP7940N; hwtest's clock test; a `date` option to set its trim (OSCTRIM).
* **The serial port:** its baud rates are now exact, and a byte takes 2.9% less time to send. The W65C51N's wait while
  it sends, counted in CPU cycles, can be that much shorter.
