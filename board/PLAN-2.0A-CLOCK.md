# 2.0A: the clock and the time chip

The GALs are written and checked (`gal/clk.pld`, and U8's, U9's and U47's changes), and the schematic is drawn
(2026-12-21: Clocks, the root, Address Decode, Buffers and FFF Registers); the PCB isn't laid out yet. The plan
replaces the CPLD plan: no CPLD, no new oscillator, no new programmer. Every programmable part is still a GAL the T48
programs.

## In short

* **The CPU runs at 7.16 MHz**, or at 3.58 MHz when W7 is set (W's spare bit, U15's B7). 3.58 MHz is exactly 1.9A's
  timing; software can switch between the two at any time.
* **Memory runs at the CPU's clock.** Every memory part is in spec at 7.16 MHz with no waits: U7 stays the 55 ns
  HM628512, and the ROMs stay the 55 ns SST39SF0x0.
* **The VIA runs at 7.16 MHz all the time**, on a clock of its own that is never stretched. Its timers count the same
  rate in both modes, and its shift register (the SPI bus on CB1 and CB2) runs at 3.58 MHz, twice 1.9A's 1.79.
* **Slot 0's ports, the Vera X card's, run at 7.16 MHz too** with J5 fitted. The VERA is built for the X16's 8 MHz
  bus. Without J5 they are slow, as the other slots'.
* **The ACIA, the YM2151 and the other slots stay at 3.58 MHz.** A CPU access to one of them waits for the 3.58 MHz
  clock and then takes one full 3.58 MHz cycle, the same cycle 1.9A gives them. Cards see the bus they see now in
  their own accesses.
* **One new GAL makes every clock**: U29 (the empty number), an ATF22V10C-7 clocked by Y1's 14.31818 MHz. It
  replaces U22 (the 74ACT161 divider) and J5-J8 (the speed jumpers; J5 is reused as *slot 0 fast*).
* **Small changes to U8, U9 and U47**, all ATF22V10C-7s already on the board.
* **The time chip is an MCP7940N** on the I2C bus, with its own 32.768 kHz crystal and a CR2032 cell: U22, the number
  the divider leaves. U7 becomes a plain 512K SRAM; a DS1747 in U7's socket still works.

## The clocks

One *tick* is a cycle of Y1, 69.8 ns. U29's clocks are registered: they all change on Y1's rising edge.

| Clock | U29 pin | Goes to | Rate |
| :-- | :-- | :-- | :-- |
| PHI2 | 23 | U8, U9, U27, U11 (P_PHI0, the CPU's φ0, gated by DMAB as on 1.9A), the slots' PHI2 (R26) | 7.16 MHz; a 3.58 MHz cycle for a slow access; 3.58 MHz in slow mode and DMA |
| PHI1 | 20 | the slots' PHI1 (R27) | PHI2 inverted, on the same edge (1.9A's U47 inverted it) |
| VIA_PHI2 | 22 | U2's φ2, U47 | 7.16 MHz, steady |
| IO_PHI2 | 21 | U3's φ2 (the ACIA) | 3.58 MHz, steady |
| SND_CLK_SRC | 19 | the YM2151, the slots' SND_CLK (R24) | 3.579545 MHz, steady, as 1.9A; the same clock as IO_PHI2 |
| HS_CLK_SRC | | the slots' HS_CLK (R23) | 14.318 MHz, from U11 as 1.9A |

VIA_PHI2 and IO_PHI2 are lined up so that IO_PHI2 rises and falls only as VIA_PHI2 falls. Each 3.58 MHz cycle
is four ticks, k0-k3:

```
tick                k0 k1 k2 k3 k0 k1 k2 k3 k0 k1 k2 k3
VIA_PHI2             0  1  0  1  0  1  0  1  0  1  0  1
IO_PHI2              1  1  0  0  1  1  0  0  1  1  0  0
PHI2, memory         0  1  0  1  0  1  0  1  0  1  0  1
PHI2, slot from k2   0  1 [0  0  1  1] 0  1  0  1  0  1    a memory cycle, then a slow access in 4 ticks
PHI2, slot from k0  [0  0  0  0  1  1] 0  1  0  1  0  1    a slow access in 6 ticks
PHI2, slow mode      1  1  0  0  1  1  0  0  1  1  0  0    every cycle as 1.9A's at 3.58 MHz
```

## The cycles

**A fast cycle**: PHI2 is VIA_PHI2, one tick low and one tick high, 139.7 ns. Memory, the VIA ($FF00-$FF0F), the
FFF registers and the vectors ($FFF0-$FFFF), and slot 0's ports ($FF20-$FF3F) with J5.

**A slow access** (the rest of $FF10-$FFEF: the ACIA, the slots, the YM2151). At the end of the cycle's first tick
(PHI2 low), U29 looks at the address. If the access is slow, it holds PHI2 low until IO_PHI2 rises, keeps it high
while IO_PHI2 is high, and lets it fall with IO_PHI2. So the CPU's cycle ends with exactly one 3.58 MHz high phase,
and PHI2 has been low for at least two ticks before it, as on 1.9A. nIO_S and U19's port selects stay gated with PHI2,
so a card's select is only ever active during that high phase. A slow access takes 4 or 6 ticks instead of 2.

**The slots' PHI2 is the CPU's**, as on 1.9A: a card sees PHI2 high for one 3.58 MHz phase in each of its own
accesses, and at 7.16 MHz between them. A card that needs a steady clock (a 65C22 counting time) takes SND_CLK
(pin 22): every slow access's high phase is SND_CLK's high phase.

**The VIA** gets an ordinary 7.16 MHz cycle. Its selects come from the address without PHI2, so they are ready before
VIA_PHI2 rises (it needs them 10 ns early): CS2B is U8's new nIOU (pin 22, $FF00-$FFEF), CS1 is U29's VIA_EN. In
fast mode VIA_EN is just port 0 (A7-A4 = 0). In slow mode and during DMA it is port 0 while PHI2 is high, so the VIA
sees only the VIA_PHI2 pulse that ends with the CPU's cycle (k1): exactly one access. A second one would clear
interrupt flags, lose a shift, or write before the data is there. VIA_EN stays on for half a tick after that pulse
(VH, PHI2 a tick late, ANDed with Y1's clock itself), so the VIA's select is held past its clock's fall for as long
as the CPU holds the address (it wants 10 ns), and is off 35 ns before VIA_PHI2 rises again.

**Slot 0 at 7.16 MHz** (J5 fitted). The Vera X card decodes its select from nIO_S and A7-A5, and its RD# and WR#
from the slots' PHI2, so a fast cycle to $FF20-$FF3F gives the VERA one 70 ns access, as the X16 gives it a 62.5 ns
one at 8 MHz. The card is unchanged. Take J5 off to run slot 0 slow if a card there can't keep up.

**Slow mode** (W7 = 1): every cycle is a slow access, so PHI2 is IO_PHI2, a steady 3.58 MHz, and the board behaves
as 1.9A at 3.58 MHz, except that the VIA's clock stays at 7.16. W7 changes during the write to $FFF3; U29 copies it
into its FAST flag as VIA_PHI2 falls and uses it from the next cycle, so no phase of PHI2 is ever short.

**DMA.** While DMAB is low, PHI2 follows IO_PHI2, the CPU's φ0 is held low by U11 as on 1.9A, and VIA_EN is gated
as in slow mode. A card changes DMAB just after PHI2 falls (with PHI1's rise, as on 1.9A); U29 sees DMAB at the end of
that tick (it must have settled within 60 ns) and runs the card's cycles in step with IO_PHI2. After DMA, the CPU's
first cycle is a slow one.

**Power-up.** From any state, the clocks, the wait flag and FAST are in step within six ticks, so U29 needs no reset.
W7 comes up at random (the 74F543 has no reset); both speeds are safe for every part, and the BIOS sets it.

## U29, the clock GAL

An ATF22V10C-7 (`gal/clk.pld`, `CLK.jed`): 9 inputs, 9 outputs, 5 pins spare.

| Pin | Signal | |
| :-- | :-- | :-- |
| 1 | OSC | Y1, 14.31818 MHz: the clock, and an input for VIA_EN's half tick |
| 2 | nIOU | from U8 pin 22: $FF00-$FFEF, not gated with PHI2 |
| 3-6 | A7-A4 | the port number |
| 7 | W7 | U15's B7 (unconnected on 1.9A): 1 for 3.58 MHz |
| 8 | DMAB | |
| 9 | nVFAST | J5 to GND, with R31 (10K) its pull-up: fitted, slot 0's ports are fast |
| 23 | PHI2 | registered, through R26 to the CPU's side and the slots |
| 22 | VIA_PHI2 | registered |
| 21 | IO_PHI2 | registered |
| 20 | PHI1 | registered (active low: PHI2's terms, inverted) |
| 19 | SND_CLK_SRC | registered, through R24 |
| 18 | WT | registered: a slow access is waiting, or in its high phase |
| 17 | FAST | registered: !W7 & DMAB, taken as VIA_PHI2 falls |
| 16 | VIA_EN | combinational: U2's CS1 (on +5 V on 1.9A) and U47 pin 3 |
| 15 | VH | registered: PHI2 a tick late |
| 10, 11, 13 | | spare inputs, tied to GND as U9's are |
| 14 | | spare I/O, open (clk.pld leaves its output off; the 22V10's pins hold their level) |

The equations, as in `clk.pld`:

```
PORT0 = !A7 & !A6 & !A5 & !A4 ;
SLOT0 = !A7 & !A6 & A5 ;                        /* $FF2x, $FF3x */
SLOW  = !FAST # !DMAB # IOU & !PORT0 & !(VFAST & SLOT0) ;
VIA_PHI2.d = !VIA_PHI2 ;
IO_PHI2.d  = IO_PHI2 $ VIA_PHI2 ;               /* SND.d the same */
FAST.d     = VIA_PHI2 & !W7 & DMAB  #  !VIA_PHI2 & FAST ;
P2D        = !WT & !VIA_PHI2 & !SLOW            /* a fast cycle's first tick ends: rise */
           #  WT & !PHI2 & VIA_PHI2 & !IO_PHI2  /* waiting: rise with IO_PHI2 */
           #  WT & PHI2 & !(VIA_PHI2 & IO_PHI2) ;   /* high until IO_PHI2 falls */
PHI2.d = P2D ;   PHI1.d = !P2D ;
WT.d       = !WT & !VIA_PHI2 & SLOW  #  WT & !PHI2  #  WT & PHI2 & !(VIA_PHI2 & IO_PHI2) ;
VH.d       = PHI2 ;
VIA_EN     = PORT0 & FAST & DMAB  #  PORT0 & PHI2  #  PORT0 & VH & OSC ;
```

## The other changes

| Part | Change |
| :-- | :-- |
| U8 (deca.pld) | Pin 22 (open on 2.0A) becomes nIOU: $FF00-$FFEF, not gated. nIO_S becomes ports 1-14 only ($FF10-$FFEF, still gated), so it, U19's selects and the slots' pin 25 are active only in the cycles the slots and the ACIA are given (U19's outputs 0 and 15 go unused). ROMH and SYS lose their PHI2 term (U9 gates them instead), which takes one GAL delay out of the O/S ROM's /OE (below). Done. |
| U9 (decb.pld) | PHI2 added to OSR, FFFR and VEC (the FFF write strobes and RAMOE have it already). Done. |
| U47 (spi.pld) | Pin 1 becomes VIA_PHI2; pin 3 becomes VIA_EN (active high); pin 20, no longer PHI1, becomes an input, nIOU. The ACR write it copies is then VIA_EN & IOU & $B & !RWB & VIA_PHI2, the VIA's own. Done. |
| U2 (VIA) | φ2 from VIA_PHI2; CS1 from VIA_EN; CS2B from nIOU. Must be a WDC W65C22 (S or N) -14: a Rockwell R65C22 is a 4 MHz part, and the VIA is at 7.16 MHz in both modes. |
| U3 (ACIA) | φ2 from IO_PHI2. Its select stays U19's port 1. A Rockwell R65C51 still works. |
| U11 | Unchanged: P_PHI0 = PHI2 & DMAB, HS_CLK, IRQB. Its fourth gate is still spare. |
| R26, R27 | PHI2 from U29 pin 23 (R26 on the PHI2 net, as 1.9A's PHI2_SRC); PHI1 from U29 pin 20. |
| J5 | A 2-pin jumper, U29 pin 9 to GND, with a pull-up: slot 0 fast. |
| U22 | The MCP7940N (below), in place of the 74ACT161. |
| J6-J8 | Removed (gaps to close at the end of 2.0A). |

All of these are drawn on the schematic (2026-12-21).

## Timing at 7.16 MHz

Worst case, every delay at its datasheet maximum: the GALs 7.5 ns through, 5 ns clock to output, 4.5 ns setup (1 ns
at the least); U11 9 ns; the address buffers 6 ns; U20 8.5 ns; the W65C02S's and W65C22's 14 MHz figures; the
SST39SF0x0-55's 55 ns address and 35 ns /OE access.

| Path | Spare |
| :-- | :-- |
| U29 seeing a slow address (the CPU's address, the buffers, U8, U29's setup) | about 8 ns |
| The VIA's selects before VIA_PHI2 rises | 13-17 ns (10 needed) |
| A VIA read (20 ns access) / write (data 10 ns before VIA_PHI2 falls) | about 30 ns / about 14 ns |
| Task RAM U7, HM628512BLP-5: address / /OE | about 30 ns / about 20 ns |
| U7 as a DS1747-70: address / /OE / write data | about 15 ns / about 10 ns / 1 ns short of its 30 ns setup if every delay is at its worst |
| O/S ROM U6: address (through U27) / /OE | about 23 ns / about 10 ns (about 3 ns without the U8 and U9 change) |
| Paged ROMs: address (through U24) / /OE | about 22 ns / about 10 ns |
| The FFF registers' reads (U9, U26, the 74F543s) | about 22 ns |
| The memory cards (CY7C1069G-10) | tens of ns |
| The Vera X in a fast cycle: CS# (U8, the card's 74AHCT138) 18 ns after PHI2 rises, the CPU needing data 61 ns after | about 34 ns less the module's read time: some 10-15 ns. On the X16 at 8 MHz the module has about 45 ns, its select ready early |
| The Vera X's strobe, as the VERA's 25 MHz clock samples it | about 50 ns (more than 40 needed; the X16 gives 62.5) |
| The ACIA, the YM2151, the other slots | as 1.9A at 3.58 MHz |

The VERA's own figures: its gateware (vera-module's `vera_module.sdc`) is constrained for a 125 ns bus cycle, it
takes a write's data as WR# rises, and it samples each access with its 25 MHz clock. Typical delays are about half
these maximums, so J5 is expected to work; if it doesn't, take it off.

## The time chip

**U22, an MCP7940N-I/P** (Microchip, PDIP-8, 1.8-5.5 V, the Commander X16's RTC) on the I2C bus at $6F, with 64 bytes
of battery-backed SRAM ($20-$5F) and a digital trim (±129 ppm in 1 ppm steps). U7 becomes a plain HM628512 (task F's
$7FF8-$7FFF are RAM again); a DS1747 in U7's socket still works, for those who have one.

| Pin | | |
| :-- | :-- | :-- |
| 1, 2 | X1, X2 | Y3, a 32.768 kHz tuning-fork crystal, 6 pF load (Abracon AB26T-32.768KHZ-6 or -6-B, a 2 x 6 mm cylinder; an ECS-.327-6-13X fits too), C100 and C101 to GND (5.6 pF C0G, "5R6 C0G" on the schematic: 3 pF of each pin and about 2 of the board make the 6 pF; the trim takes up the rest) |
| 3 | VBAT | BT1, a CR2032 in a through-hole holder (Keystone 103) |
| 4 | VSS | GND |
| 5, 6 | SDA, SCL | I2C_SDA, I2C_SCL (VIA PA1, PA0; RN1's pull-ups, as for J27 and the slots) |
| 7 | MFP | not connected (open drain; the datasheet lets it float) |
| 8 | VCC | +5 V, C99 100 nF |

Crystals with a 12.5 pF load are not recommended for it. The crystal and its capacitors sit next to U22, on a ground
pour of their own with no other tracks under them, as Microchip's layout notes ask.

**Software.** kdev's clock reads U22 over `/dev/i2c` at boot (registers $00-$06, BCD; OSCRUN says whether it was
kept), and writes it when the time is set (setting ST, the oscillator's start bit, and VBATEN, the battery's, both 0
at power-up). The RTC call ($F986, 8 BCD bytes) and `date` stay as they are. If nothing answers at $6F, kdev looks
for a DS1747 in U7 as now. The emulator's `i2c.js` gets an MCP7940N; hwtest's clock test reads whichever is there.
The trim is set by comparing the clock with the PC's over a few days (a `date` option to write OSCTRIM, $08).

## Software for the clock

* **W7**: 0 is 7.16 MHz, 1 is 3.58 MHz. Every write to W keeps bit 7 (W reads back). The BIOS sets it first; a
  command and system call read and set it, named alike in rc, C, hylang and HyForth.
* **The VIA's clock is always 7.16 MHz**: `TICK_LATCH` and the serial driver's timer 2 counts take their
  `CPU_CLOCK_MULT=2` values in both modes. `CPU_CLOCK_MULT` splits into the VIA's clock (fixed) and the CPU's.
* **Delay loops** that count CPU cycles are timed for 7.16 MHz (in slow mode they take twice as long, which is safe for
  a minimum delay): the I2C bit timing, the YM2151's write spacing where it doesn't poll the busy flag, the SD card's
  start-up, hwtest's clock test.
* **SPI**: the shift register runs at VIA_PHI2 / 2, 3.58 MHz (the CB1/CB2 driver is still to be written).
* **hwtest**: both speeds against the VIA's timer, W7, a slow port's wait, slot 0's speed.
* **The emulator**: a 7.16 MHz base; slow accesses take 4 or 6 ticks; slot 0 fast or slow; slow mode; the VIA counting
  7.16 MHz.
* **Speed**: code runs about twice as fast as 1.9A at 3.58 MHz, and so do the VIA's and (with J5) the VERA's accesses;
  the ACIA, the YM2151 and the other cards as now.

## How it is checked

`node verify.js` in `gal/` (and `--doc`) checks U8, U9, U10, U47 and U27 over every input combination, as before,
with U8's new nIO_S and nIOU and U47's new pins; and runs U29's fuse map tick by tick (jedsim.js now steps the
22V10's registers): 40,073 CPU cycles of random accesses (memory, $FFFx, the VIA, the ACIA, slot 0, other slots) with
J5 on and off, W7 changing at random ticks, DMA in and out, both together, slow mode alone; and power-up from all 512
states of its registers. It checks that VIA_PHI2 toggles every tick; that IO_PHI2 and SND_CLK_SRC change only as
VIA_PHI2 falls; that PHI1 is PHI2 inverted; that each fast cycle is a tick low and a tick high, and each slow one two
or four ticks low and IO_PHI2's two high ticks, PHI2 falling with IO_PHI2; and that every VIA access is one VIA_PHI2
pulse, the cycle's last tick, its select on in the half tick before and held into the half tick after, and the VIA
never selected in any other tick VIA_PHI2 is high. It finds five deliberate faults in the equations (no hold term,
PHI1 not inverted, J5 ignored, a slow phase cut short in some power-up states, FAST taken on the wrong edge). All
match, and all 512 power-up states are in step by tick 6.

**The schematic** (2026-12-21). Its ERC is as before, with nothing new (J6-J8's three library warnings went with
them; VBAT has a power flag, since BT1 is passive). Its netlist, pin by pin against the step before, changes only
these:

* PHI2 keeps the CPU's side (U11), U8, U9, U27 and the slots (R26), and loses U2, U3 and U47: U2's φ2 and U47 pin 1
  are VIA_PHI2, U3's φ2 IO_PHI2.
* nIOU is U8 pin 22, U2's CS2B, U47 pin 20 and U29 pin 2. VIA_EN is U2's CS1 (off +5 V) and U47 pin 3. nIOP0_S is
  gone, U19's S0 open.
* W7 is U15's B7 to U29 pin 7. PHI2_SRC, PHI1_SRC and SND_CLK_SRC come from U29 (R26, R27, R24). J5 and R31 make
  nVFAST.
* U22 (the MCP7940N) on I2C_SCL and I2C_SDA, with Y3, C100, C101, BT1 and C99. U22 (the '161) and J6-J8 are gone.

Each changed sheet was rendered and looked over.

## Decided

1. **J5** stays: a jumper for slot 0's speed, fast when fitted (2026-12-21).
2. **The crystal**: Y3 is an Abracon AB26T-32.768KHZ-6 or -6-B (Mouser has both).
