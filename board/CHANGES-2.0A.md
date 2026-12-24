# Hydra-16 V2.0A: what changed from 1.9A

2.0A starts from 1.9A (branch V1.9A at 0bde62c6). These are the settled parts, the clock and the time chip among
them (`PLAN-2.0A-CLOCK.md` has the clock's design and timing). The main board and the memory card are routed (see
*The PCB* and *Not done yet*, below).

* **Memory slots:** four 40-contact card slots (TE 5-5530843-4: J1, J2, J6, J7). They replace 1.9A's memory card
  headers (J1, J2) and its shared RAM (U25, U27-U29, four HM628512s).
  * Each slot takes a card of four CY7C1069Gs (2 MB, 10 ns, 5 V), one chip for each module select.
  * Memory slot 0's chip 0 is the shared RAM (banks $F0-$FF); its other three chips are modules 0-2. Memory slot 1
    holds modules 3-6, memory slot 2 modules 7-10, and memory slot 3 modules 11-14.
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
  * J8 is a 2 x 8 header: the odd contacts are bits 7-0, the even ones +5 V.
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
  CR2032 in a Keystone 103 holder, and C99 decouples U22. MFP is not connected. U7 is a plain 512K SRAM.

The sheet `SharedMem.kicad_sch` is now `MemorySlots.kicad_sch` ("Memory Slots and Switch Register"). Its sheet name is
MemorySlots.

## The memory slots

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

| Memory slot | Ref | Chip 0 | Chip 1 | Chip 2 | Chip 3 |
| :-- | :-- | :-- | :-- | :-- | :-- |
| 0 (required) | J1 | `nBRC15_S` (the shared RAM) | `nBRC0_S` (module 0) | `nBRC1_S` | `nBRC2_S` |
| 1 | J2 | `nBRC3_S` | `nBRC4_S` | `nBRC5_S` | `nBRC6_S` |
| 2 | J6 | `nBRC7_S` | `nBRC8_S` | `nBRC9_S` | `nBRC10_S` |
| 3 | J7 | `nBRC11_S` | `nBRC12_S` | `nBRC13_S` | `nBRC14_S` |

* **Footprint:** `hydra-16:TE_5-5530843-4`, in the new project library `res/hydra-16.pretty` (the project's new
  `fp-lib-table`). It is drawn as the 62-contact slots' TE_7-5530843-0 is:
  * Rows 4.85 mm apart, and 1.64 mm pads on 1.09 mm holes.
  * Odd contacts on one row, with contact 1's pad square.
  * The body runs 0.18 in past the end contacts.
* **Reversed card:** power survives a card put in backwards (contacts 1 and 40 are both +5 V, 2 and 39 both GND). But
  contact 20 (GND) would meet A9, and the chips' pins would meet bus lines. So the card needs a polarizing key or a
  clear mark (see *Not done yet*).

**The card** is in `MemoryModuleCard/`, designed, placed and routed, with teardrops. It has:
* U1-U4, CY7C1069G-10ZSXI in TSOP II-54.
* R1-R8, 22R in series on D0-D7.
* A 100 nF capacitor on each VCC pin (C1-C20), and C21-C22, 10 uF.
* 40 gold fingers: odd contacts on B.Cu, even on F.Cu.
* Six layers: an In1 GND plane and an In4 +5V plane.
* A size of 52.98 x 32.0 mm. The slot's card opening is 2.100 in, and TE puts the outer contacts 0.093 in in from the
  card's sides.

Its ERC and its DRC, with the schematic parity check, are clean. No via or plane reaches the fingers.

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
  * J1 and J2 are memory slots 0 and 1.
  * U22 is the MCP7940N and U29 the clock GAL (ATF22V10C-7).
  * J6-J8 are two memory slots and the switch header (below).
  * J5 is *slot 0 fast* (1.9A's PHI2 jumper for OSC/16), and R31 its pull-up (1.9A's pull-down on `PHI2_SRC`).
* **New:**
  * J6 and J7, memory slots 2 and 3.
  * J8, the switch header (2 x 8, 2.54 mm).
  * RN5, 10k x 8, SIP-9.
  * Y2, the 1.8432 MHz oscillator (8-pin DIP can).
  * Y3, a 32.768 kHz crystal (Abracon AB26T-32.768KHZ-6 or -6-B), with C100 and C101 (5R6 C0G).
  * BT1, a CR2032 holder (Keystone 103), and C99 (104).
* **Changed:** U6's value is SST39SF040 (1.9A's was SST39SF0x0A).

There are no gaps in the J numbers. 1.9A's J6-J8 (the PHI2 jumpers) left three, closed on 2026-12-22 once the board
was routed: J29 became J6, J30 became J7 and J31 became J8. The commits and drafts before then use the old numbers.

## Checked

* **ERC:** as 1.9A's, with nothing new. The +5V net keeps its
  name: U27's VCC takes a +5V global label, as 1.9A's J2 did. KiCad ranks global labels above power symbols, so the
  root's SOB label (tied to +5 V) would otherwise have named the net. VBAT (U22's battery pin) has a power flag, since
  BT1 is passive.
* **The netlist, pin by pin against 1.9A's:** every change is one of these:
  * The memory slots, as tabled above.
  * U25's select and outputs.
  * U26A, U28, J8 and RN5.
  * Y2 on R25 (`SER_CLK_SRC`).
  * U6's A12-A18 from U27; W6 (U15's B6) to U27.
  * U23's ~E0 on GND.
  * The clock: U29's pins; U2's φ2 on `VIA_PHI2`, CS1 on `VIA_EN` and CS2B on `nIOU`; U3's φ2 on `IO_PHI2`; U47's
    pins 1, 3 and 20; U8's pin 22 `nIOU`; U19's S0 open; W7 (U15's B7) to U29; J5 and R31 on `nVFAST`.
  * The time chip: U22, Y3, C99-C101 and BT1, U22 on `I2C_SCL` and `I2C_SDA`.
* **Each changed sheet:** rendered and looked over (Memory Slots, the root, ZPMirrorRAM, AddressDecode, Buffers, FFF
  Registers, Clocks). Their notes say what changed, under "2.0A".

## The PCB

The board is updated from the schematic, placed and routed, with teardrops. Its DRC, with the schematic parity check, is clean.

* **Off:** 1.9A's U25, U27-U29, U22 and J6-J8, and the memory card headers' footprints.
* **Placed:**
  * The memory slots are in 1.9A's shared RAM area at the board's left edge, on 12.7 mm centres in a row, contact 1
    at the bottom: J1 (memory slot 0) nearest the logic, then J2, J6 and J7.
  * U23, U25 and U26 sit around the slots, with U21. U28, RN5 and J8 are at the left edge.
  * U29 is by Y1 and J5, with Y2 beside them, and U27 by U6.
  * U22 is by U39 and U47, with BT1 and C99 to its right. Y3 is above it, between C101 and C100.
* **1.9A's tracks:** what ran through the new parts was cut, along with the dead ends of the routes through the old RAM
  area and the teardrops they left.
* **The crystal:** X1 and X2 are routed on F.Cu and locked. A keepout over Y3, C100 and C101 allows no tracks or vias
  on B.Cu or In3, and they have a GND pour of their own on B.Cu (priority 20).
* **The Clock class:** `VIA_PHI2` and `IO_PHI2` are in it. No Clock net reaches the memory slots, so the DRC rule
  for Clock nets at J12-J17 needed no more connectors.
* **Silk:** "Revision: 2.0A"; "M Slot 0" to "M Slot 3" under the memory slots; "Banked RAM ($8000-$9FFF)", over a line
  saying memory slot 0 is required and holds the shared RAM ($F0-$FF). 1.9A's labels for the banked task RAM and the
  shared RAM are gone.

## The docs

The design documents (`docs/`) and the books (`manual/`: the manual, the Student Companion, the Course Guide)
describe 2.0A, with notes where a 1.8D board, the one in use, differs. 1.9A, never made, has no notes of its own.

* **Building:** the memory card comes ready-made (ordered with its RAMs fitted), so the main board has no
  surface-mount parts. There are six steps, 220 parts and 2,133 joints (`manual/tools/joints.js`).
* **Made from the board:** the parts and layout tables and drawings (`docs/build/bom.js`, `layout.js`) and the manual's
  board figures (`manual/tools/figures.sh`; `board.js` draws both sides of the card). Run them again if a
  part moves.
* **Names:** memory slots 0-3 (J1, J2, J6, J7) and the expansion slots 0-5 (J12-J17).
* **The software:** described as done; *Software*, below, lists what that assumes.
* The PDFs aren't made again.

## Not done yet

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

The software is being written by the steps of `docs/design/plans/BOARD_2.0A.md`: the kernel's pages, the emulator, and a
kernel that boots on 2.0A are done (what follows says so where it's settled). The docs and the books describe 2.0A with its software done (the user's choice,
2026-12-21), with notes where a 1.8D board differs. This is what they assume, so the software is written to match (or
the docs corrected where it turns out otherwise):

* **The BIOS ROM in 4K pages** (`bios.cfg`):
  * Page 0, fixed at $F000-$FFFF, holds the vectors and the reset stub. It also holds the COMMON block (the interrupt
    entry and exit, `K_FAR`), the jump table (still at $F800), `BIOS_ACIA` (still at $FDFE), and as much of the
    hot path as fits. Pages 1-127, at $E000-$EFFF, hold the rest.
  * The reset stub needs no copy in every page: the reset vector points into page 0, whatever W holds. It writes W
    first (`stz W_REGISTER`: page 0 at $E000 too, and full speed).
  * Each page still holds its number (its last byte), and before it two bytes that make its checksum 0 (the fixed page's
    are at $FEFE), which hwtest's test 7 checks (built). POST's W test masks W0-W6 (built). W6, or W6 and W5, picking no page of
    their own is a smaller chip, not a fault.
  * The images keep their names (`bios_wdc.bin`, `bios_rockwell.bin`). They fit an SST39SF040, and an '010A or
    '020A takes the same image cut short.
  * A 1.8D board's are `bios18_wdc.bin` and `bios18_rockwell.bin` (8K pages over $E000-$FFFF, 128K). `node build.js`
    makes all four, from the same source; the kernel's addresses are the same on both boards.
  * `BIOS_BOARD` ($FDFF, beside `BIOS_ACIA`) is the board: $80 a 2.0A, 0 a 1.8D. The paged ROM is one for both, and
    its drivers ask it.
* **W7, slow mode:**
  * The reset stub clears it (7.16 MHz).
  * Every write of W by the kernel keeps bit 7: page changes, and the interrupt stub, which saves the whole of W.
  * A program switches its own speed with the kernel's `SPEED` call, and the other tasks keep theirs; what it starts has
    its speed. rc has `speed fast`, `speed slow` and `speed slow COMMAND`; C, HyForth, hylang and HyBASIC have names for
    it. A 1.8D board always answers slow.
* **Timing** (built, but for the measurements):
  * `CPU_CLOCK_MULT` is gone: `VIA_CPS` and `CPU_CPS` in its place (and the build's `--clock 2` with it). The tick and timer 2's serial pacing count the VIA's steady 7.16 MHz, the same in
    both modes.
  * Delay loops are counted for 7.16 MHz, and so is the I2C bit timing (half the rate in slow mode).
  * The docs' measured cycle counts were made at 3.58 MHz, and they say so: the interrupt path's 111 cycles of 200, the
    serial driver's work, the benchmarks. A slow port's wait adds cycles at 7.16 MHz, so measure them again.
* **Memory:**
  * Modules 0-14, up to 240 banks a task: in BANKS, BANKS_ALLOC and SYSINFO ("RAM modules"), and in POST
    (`RAM modules: 03` for one card, `07` for two, `0F` for four).
  * The RAM disk's `start FROM-TO` counts modules, environments come from the first good module, and `free` shows
    384, 896 or 1,920 KB a task.
  * POST's shared RAM test keeps its format and its F0/F4/F8/FC items (now quarters of the one shared RAM chip), and
    `free` keeps its "shared" line.
* **hwtest**, built (step 7: its source is in `base/hwtest`; one image for both boards):
  * Test 3 names lines by memory slot 0's contacts, not chip pins, and test 5's messages drop U25.
  * Test 6 and `M` name memory slot contacts: `D3 (contact 10)`, `A5 (contact 13)`, `RAMB3 (contact 30)`,
    `T1 (contact 31)`. Under `M` the select stays low and nWOE pulses.
  * Test 7 checks 4K pages, and shows how many the chip has ("128 pages").
  * `K` tests both speeds against the VIA's timer, a slow port's wait and expansion slot 0's speed ("7.16 MHz, slow 3.58,
    slot 0 7.16 ok").
  * `C` lists the time chip at $6F, running or stopped. On a 2.0A it fails if there's none, or its crystal doesn't run.
* **The time chip**, built (step 5; nothing drives a DS1747 now):
  * The kernel's RTC call reads and writes U22's registers $00-$07 (BCD) in one transfer on the I2C bus, and returns
    E_NODEV when nothing answers at $6F. A write clears ST, waits for OSCRUN to clear, writes $01-$07 with VBATEN
    set, then the seconds with ST set. It's in `kernel/rtc.s`, the same on both boards (a 1.8D with
    an MCP7940N wired to J27 has its time too).
  * kdev (the base's and HydraOS's) sets the clock from it at start-up and writes it when the time is set, through
    RTC. Only kdev calls RTC: HydraOS's kdev runs the same bus as `/dev/i2c`, so another task's
    call gets E_BUSY.
  * Task F's RAM goes to $7FFF, as every task's: BREAK's top there is no longer $7EFF (`kernel/mem.s`), and the
    serial drivers needn't stop below $7F00.
  * `/dev/rtc` says running, stopped or none (no "battery low": the MCP7940N has no battery flag), and so do HyForth's
    and hylang's `rtc`. Its SRAM is at `/dev/i2c/6f`, and `/dev/i2c` lists `6f`.
  * A chip never set starts at 2000-01-01, and `date trim N` sets its trim, OSCTRIM.
  * `date`, `/lib/forth/clock.fs` and the tests' clock test use the MCP7940N's registers.
* **The serial port:**
  * The rates are exact, with the same `serctl` commands.
  * Its pacing (timer 2, two idle bits at 115200) is unchanged; it wasn't decided again.
  * The W65C51N's wait while it sends, counted in CPU cycles, can be 2.9% shorter.
* **The storage driver:** SPI through the VIA's shift register (mode 3) on 2.0A for the SD cards, each tried with it as it
  starts and left bit-banged if it won't take it; bit-banged on a 1.8D. `/dev/spi`'s devices stay bit-banged. The kernel's
  `T2_ON` no longer writes the ACR.
* **The switch register:** programs read it at $FFF4, and HydraOS gives the switches no meaning, so none need setting.
* **The emulator** (and the danlang emulator), built (`--board 2.0A`) but for the default
  board, still 1.8D:
  * A 7.16 MHz base, with W7's slow mode.
  * Slow accesses take 4 or 6 of Y1's ticks, and expansion slot 0 is fast, as with J5 fitted.
  * The VIA runs at 7.16 MHz, with its shift register on the SPI bus through U47.
  * The 4K pages, $FFF4, and an MCP7940N in `i2c.js` (and `i2c.dl`) in place of `ds1747.js` (`rtc.dl`).
  * `--modules` takes 1-15 (default 3), and `--clock` takes 7.15909 (2.0A) or 3.579545 (1.8D).
  * The web page's Setup has 1-15 modules and the time chip.
* **Captures to make again** on a 2.0A board or the emulator, since they show 1.8D's:
  * `docs/03-base/monitor.md`'s jump-table targets.
  * `docs/04-drivers/kdev.md`'s kmesg and POST lines.
  * The manual's 5.3 boot and 5.7 hwtest (3.58 MHz, no I2C devices).
  * `docs/design/status.md`'s test run (its clock and hylang lines name the DS1747).
