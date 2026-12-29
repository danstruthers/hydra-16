# The Hydra Vera X card

*Rev 0.1, 2026-11-30.  Drawn, routed and checked in KiCad 9.  **Made** (Gerbers of 2026-12-01) **and working** on a 1.8C
Hydra since 2026-12-17, its picture and its keyboard; not yet tried on a 2.0A board.  Read [Before you order
boards](#before-you-order-boards) before you order more.*

A slot card for the Hydra-16's **slot 0** that carries Joe Burks's **VERA X 6.1** video module and the Commander X16's
keyboard and mouse controller (its **SMC**, an ATtiny861 running `x16-smc`).  It is the "carrier card to come" in
`docs/02-hardware/cards.md` (VIDEO.md's option A): the glue board in `board/vera-x` made into one printed card that
plugs into the slot, with nothing changed for the software.  `vid`, `snd`, `kdev` and the storage driver's disk `v`
find it exactly as they find the glue board.

| | |
| :-- | :-- |
| **Slot** | Slot 0 only: its port selects, IRQ A (line 2) and audio pair are the ones the software expects |
| **Registers** | The VERA's 32 at `$FF20-$FF3F`: `CS#` from `nIO_S` and A7-A5 = 001 (a 74AHCT138), as the glue board |
| **Strobes** | `RD#` = NAND(PHI2, R/W), `WR#` = NAND(PHI2, NOT R/W) (a 74ACT00): `WR#` ends within a gate's delay of PHI2 falling |
| **Interrupt** | The VERA's `IRQ#` to IRQ line 2 through a Schottky diode (D1), so it only ever pulls the line low |
| **Sound** | The VERA's line outputs, AC coupled, into slot 0's mixer inputs; R6-R9 set the level |
| **Keyboard, mouse** | Two PS/2 sockets at the back edge, the SMC on the I2C bus at `$42`, polled; it switches itself on |
| **Power** | +5 V from the slot only: about 0.3 A with the module, plus the keyboard and mouse (F1 limits them to 0.5 A) |
| **Board** | 106.68 x 106.68 mm with the tab (the bus breakout card's length, 2.3 mm taller), 2 layers, 1.6 mm |

## The files

| File | What |
| :--- | :--- |
| `HydraVeraXCard.kicad_pro` | The project: net classes (Default 0.25 mm, Power 0.6 mm for +5V, GND, PS2_5V) and the design rules |
| `HydraVeraXCard.kicad_sch` | The schematic, one A3 sheet, with notes on each block |
| `HydraVeraXCard.kicad_pcb` | The board, routed, with a GND fill on both sides |
| `HydraVeraXCard.kicad_sym`, `HydraVeraXCard.pretty/` | The project's own symbols and footprints (in the project's library tables) |
| `HydraVeraXCard-bom.csv` | The parts list, exported from the schematic |
| `HydraVeraXCard-sch.pdf`, `HydraVeraXCard-pcb.pdf` | The schematic and the board's layers (1:1), for reading without KiCad |
| `HydraVeraXCard-3d.png` | KiCad's 3D view of the front (no model for the PS/2 sockets or the module) |
| `BUILD.md`, `guide/` | The build guide and its drawings |
| `Gerber/` | The Gerbers rev 0.1 was made from |

The project's own library has three footprints:

* **`BUS_Hydra_8Bit`**: the edge connector, copied from the bus breakout card's board (it is in no library).
* **`VERA_X_Module`**: the 2 x 13 header, the module's four M3 holes, its outline (F.Fab) and what hangs under it
  (Dwgs.User).  The holes are in the header's footprint so the two can't drift apart.
* **`MiniDIN-6_PS2_Horizontal`**: a right-angle PS/2 socket, CUI (Same Sky) **MD-60S**, its layout for date codes after
  2022-03-03.  Older MD-60S and other makes have other layouts: check the socket you buy against it.

## The circuit

**The chip select and strobes** are the glue board's, part for part: U1 (74AHCT138) decodes `nIO_S` (the I/O page,
low only while PHI2 is high) and A7-A5 into `CS#`; U2 (74ACT00) makes `RD#` and `WR#` from PHI2 and R/W.  Use the
ACT and AHCT parts, not HC or LS: they take the bus's TTL levels and are fast, which the write strobe needs (the VERA
latches a write's data as `WR#` rises, and the bus holds it only about 10 ns after PHI2 falls).

**The data bus** goes straight from the slot to the module: on the Hydra a read is taken by the main board's U59, a
74ACT245 with TTL inputs, so the module's 3.3 V highs are in order.  (The glue board's optional 74AHCT245 isn't here:
U59 does that job.)

**The interrupt**: the VERA drives `IRQ#` both ways, and a slot's IRQ lines must only be pulled low.  D1 (BAT85) does
that; the main board's RN2 pulls the line up.

**Sound**: C8, C9 (10 uF, non-polar) couple the VERA's outputs into slot 0's mixer inputs, which are 10K into a virtual
ground: gain 1.  R6, R7 in series and R8, R9 to ground set the level:

| R6, R7 | R8, R9 | The VERA's level |
| :----- | :----- | :--------------- |
| 0-ohm link (as built) | not fitted | 1 (its own) |
| 10K | not fitted | 1/2 |
| 10K | 4.7K | about 1/4 (the docs' divider) |

**The SMC** is the X16's, unchanged: an ATtiny861 with `x16-smc` (its default pin build).  Two things are new:

* **It switches itself on.**  The firmware is a power supply's controller first: its keyboard and mouse only run once
  the power button has started its power-on, and it faults unless `PWR_OK` rises 1-750 ms after it pulls `PWR_ON`
  low.  Here U2's spare gate inverts `PWR_ON`, and R3 with C7 delays it about 20 ms into `PWR_OK`; a shunt on **J5
  pins 1-2** holds the power button down, so a second after power-up the firmware sees a long press and switches on.
  D8 (green) lights when it has.  The glue board's "press SW1 once after switching on" is gone.
* **Reset and NMI from the keyboard, optional.**  With **JP3** fitted, Ctrl+Alt+Del resets the Hydra, and the SMC holds
  the Hydra in reset at power-up until it is on (about 1.5 s).  With **JP4**, Ctrl+Alt+PrtScr is an NMI (the kernel
  ignores NMIs today).  D2, D3 let the SMC pull the lines low only.  Fit JP3 only with J5's shunt on, or the Hydra
  never leaves reset.

Its IRQ pin (PB1) is used only as the ISP's MISO: the Hydra polls the SMC.  J5 pins 3-4 and 5-6 are for reset and NMI
push buttons (never shunts: a held reset button starts the SMC's bootloader's recovery mode).

**PS/2**: RN1 (2.2K) pulls the four lines up to the keyboard's supply, which F1 (0.5 A resettable fuse) feeds; D4-D7
(P4KE6.8CA) are optional ESD protection.  J7 has the same lines, for sockets on a panel instead of J3 and J4.

**The module's I2C pins** (SCL and SDA, on its 2 x 13 header's pins 1 and 2, for its daughterboard header) reach the
Hydra's I2C bus only with JP1 and JP2 fitted.  Leave them open.

## The mechanics

**The VERA X** stands 19 mm above the card on four M3 x 18 mm brass standoffs, each on a 1 mm nylon washer, exactly as
on the OtterX (whose board, RetroRemake/OtterX `Vega_EV1`, gave the header's and the holes' positions).  Its 2 x 13
OtterX-style extended socket plugs onto J2, a plain 2 x 13 male header.  It is turned so that **its VGA socket faces
the back panel**, at the card's back edge, low down; its SD card slot is at the top.

* **Under the module**: only low parts.  Nothing at all under the module's own J7 and J8 sockets (they hang 8.5 mm
  down): the board's rule areas keep footprints out of both.  The PS/2 sockets (12.8 mm) sit under the module's SD card
  corner, which has nothing underneath it.
* **The standoffs**: the board has no copper under a screw head on the back (r 3.3 mm), and only fill under the
  washers on the front.  Put the nylon washers between the standoffs and the card.
* **In the slot**: the card's shoulder sits on the connector, at least 15.5 mm above the main board (its 3D model), so
  the module's lower edge clears the main board's parts beside slot 0 (sockets and capacitors, about 10 mm).  The card's
  outline is the breakout card's (which is used in slot 0 now), 2.3 mm taller: 106.68 mm (4.2") overall.
* **At the back panel**: the PS/2 sockets are on the card; the VGA socket is 20-33 mm off it, on the module, so a
  bracket for this card is two slots wide.  There's room for that: slot 0 is the innermost, with no slot on that side.
  H1 and H2 are M3 holes by the back edge for such a bracket, which isn't designed.

## Parts

See `HydraVeraXCard-bom.csv`.  In short:

| Ref | Part |
| :-- | :--- |
| U1 | 74AHCT138 (DIP-16, socketed) |
| U2 | 74ACT00 (DIP-14, socketed) |
| U3 | ATtiny861-20PU (DIP-20, socketed), programmed with `x16-smc` |
| J1 | The card edge: gold fingers, bevelled |
| J2 | 2 x 13 male pin header, 2.54 mm (as the OtterX's J1) |
| J3, J4 | 6-pin mini-DIN socket, right angle: CUI MD-60S |
| J5, J6 | 2 x 3 pin header; one shunt on J5 1-2 |
| J7, J8 | 1 x 6 pin header (optional) |
| JP1-JP4 | 1 x 2 pin header (open; shunts to hand) |
| D1-D3 | BAT85 |
| D4-D7 | P4KE6.8CA (optional) |
| D8, D9 | 3 mm LED, green and yellow |
| F1 | Bourns MF-RHT050 (0.5 A) |
| RN1 | 2.2K x 4, bussed SIP-5 |
| R1, R2 | 10K; R3 22K; R4, R5 1K; R6, R7 0-ohm link; R8, R9 not fitted |
| C1 | 100 uF 16 V; C10 10 uF; C8, C9 10 uF non-polar; C7 1 uF; C2-C6, C11 100 nF |
| Hardware | 4 x M3 x 18 mm brass standoff (female-female), 4 x M3 1 mm nylon washer, 8 x M3 x 5 mm screw |

## Building it

**[BUILD.md](BUILD.md)** is the build guide: the parts and which way round, the soldering step by step with a drawing
for each step, programming the keyboard and mouse controller, mounting the VERA X module, putting the card in slot 0,
and bringing it up a stage at a time.

## Before you order boards

*Rev 0.1 is made (Gerbers of 2026-12-01).  On the made boards the module's 2 x 13 socket and its four holes line up
with J2 and the card's holes, so item 1 below is confirmed; the rest are checked as the first card is built.*

The schematic is checked (ERC clean, its netlist compared pin by pin with the design) and the board is routed and
checked: DRC with the schematic's parity finds no errors, no unconnected pads and (since the silkscreen was tidied)
no warnings.
Tracks are 0.25 mm (0.6 mm for +5V, GND and the PS/2 supply), with one necked to 0.19 mm beside the lower left
standoff; clearance 0.2 mm; vias 0.8/0.4 mm.  These were taken from drawings and photographs, not measured on the
module, and need checking against the real parts:

1. **The module's header and holes.**  From the OtterX's board: J2's pin 1 and the four holes.  Print the board's
   F.Fab layer 1:1 and lay the VERA X on it: its socket's pin 1 over J2's pin 1 (`SCL`), the holes over the holes.
2. **What hangs under the module**: its J7 and J8 sockets' places are estimated from the maker's photographs (with a
   margin).  Look at the module's underside against the Dwgs.User layer.
3. **The PS/2 socket's footprint** against the socket you buy (date code, make).
4. **In the slot**: that the card's shoulder rests on the connector as the breakout card's does, and the module's lower
   edge clears the main board's parts beside slot 0.
5. **The audio level** (R6-R9), and whether the VERA X's outputs sit at 0 V (C8, C9 make it not matter).
