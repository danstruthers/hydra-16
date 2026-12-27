# The parts

Every part on every board, with what to buy.  The tables between the markers are made from the schematics by
`node docs/build/bom.js` (from `board/`): don't edit them by hand, edit the schematic and run it again.  The prose
around them is written by hand.

## Contents

1. [Reading the tables](#reading-the-tables)
2. [Buying the parts](#buying-the-parts): the chips that need care, substitutes, sockets
3. [The main board](#the-main-board)
4. [The memory card](#the-memory-card)
5. [The bus breakout card](#the-bus-breakout-card)
6. [The Vera X glue board](#the-vera-x-glue-board)
7. [What each chip does](#what-each-chip-does)
8. [1.8D's memory daughter cards](#18ds-memory-daughter-cards) (through-hole and surface mount)

---

## Reading the tables

* **Qty** is how many of that part, value and package the board takes.
* **Part** is the schematic's value.  Capacitors and resistors are marked the way their bodies are, with the three-digit
  EIA code, and the plain value beside it: **104** is 10 x 10^4 pF, 100 nF; **103** is 10 x 10^3 ohms, 10K; **220** is
  22 ohms (22 x 10^0).  **NP** is a non-polar (bipolar) electrolytic.
* **Package** is the footprint's: DIP-n is a through-hole chip with n pins, 0.3" wide unless it says 0.6"; "ceramic,
  through-hole" a small disc or MLCC capacitor at 2.54 or 5.08 mm pitch; "radial" an electrolytic, its diameter given.
  The main board is all through-hole.  The memory card's parts are surface-mount (TSOP II-54 chips, 0603 and 0805
  resistors and capacitors), and the card comes assembled.
* **Socket** is the socket the footprint is drawn for.  Every chip on the main board is socketed but U43 (the reset
  chip, a TO-92), which makes a fault easy to fix and a chip easy to try in another place.  **Sockets to buy** totals
  them.
* **References** are the schematic's, in ranges: C1-C4 is C1, C2, C3 and C4.  [The board layout](layout.md) shows where
  each is.

---

## Buying the parts

Most of the board is ordinary 74-series logic, resistors and capacitors from any distributor.  A few parts need care.

**The CPU, W65C02S** (U1).  Buy the current WDC part, W65C02S6TPG-14 (DIP-40), from a distributor: it's still made.  An
old NMOS 6502 won't do: the software uses the 65C02's instructions throughout, the kernel's idle loop uses the
W65C02S's `WAI`, and DMA relies on its static core (it stops the CPU's clock).

**The VIA and the ACIA** (U2, U3).  The schematic has WDC's **W65C22N6TPG-14** and **W65C51N6TPG-14**, which are
current.  (1.8D's schematic has Rockwell's R65C22 and R65C51, long out of production; they fit a 1.8D board's
sockets.)

* **The VIA must be a WDC W65C22, -14** (S or N).  It runs on its own steady 7.16 MHz clock (`VIA_PHI2`, from U29),
  too fast for a Rockwell R65C22.  The W65C22N has an open-drain IRQ output, as the R65C22 has.
* **The W65C51N** has a known fault: its transmitter's status bit is stuck "empty" and it gives no transmitter
  interrupt.  The software allows for it: program U6 with `bios_wdc.bin` ([programming the ROMs](building.md#programming-the-roms)).
  (A Rockwell R65C51 takes `bios_rockwell.bin`.)  It runs on a steady 3.58 MHz (`IO_PHI2`), and its baud rates come
  from Y2.

Both WDC chips have run on a 1.8D (a W65C22 in U2 with no change, a W65C51N in U3 with the WDC
build).  U2's IRQ pin is the priority encoder's own input (`nIRQ0`), not a shared line, so the push-pull W65C22S works
there as well as the open-drain N.  But the W65C22S's inputs want CMOS levels, and CB2 is driven by a GAL's TTL-level
output (U47): with a W65C22S in U2, check CB2's high on a scope before using the shift register.

**The sound chips** (U38 YM2151, U41 YM3012).  These are only available used, pulled from old equipment, and
fakes are common: buy from a seller with a good record, and test them (the hardware test checks the YM2151's busy
flag and timers).  The board works without them; leave U38 and U41 out and the system just has no FM sound.
A modern alternative is the **OPM2151** (an FPGA re-implementation of the YM2151, pin-compatible and cycle-accurate,
sold on Tindie by Joe's Retro Sto'), with an optional I2S DAC board that fits U41's socket in place of a YM3012:
close the OPM2151's solder jumper JP2 ("I2S Mode") for that.  Untested on the Hydra at the time of writing.

**The GALs** (U8, U9, U10, U27, U29, U47): Microchip's (Atmel's) **ATF22V10C**, in DIP-24 (0.3"), current.  **U8,
U9, U27 and U29 must be the -7 grade** (ATF22V10C-7PX): the RAMs' write strobes (U8's, and U27's for the memory
slots) have to end within the CPU's hold time, the pseudo-registers latch on U9's strobes, and U29's outputs are the
clocks.  U10 and U47 can be -7, -10 or -15; six -7PX are simplest.  They're standard-power parts, some 100 mA each.
They're programmed before they go in ([programming the GALs](building.md#programming-the-roms)).

**The bank registers' and vectors' RAMs** (U16, U39, U46): Infineon's (Cypress's) **CY7C199C-15PXC**, 32K x 8 static
RAMs in a 0.3" DIP-28 (check the width: the CY7C199 came in 0.6" too).  The DIP part is sold only as -15.  Only 16 or
32 bytes of each are used.  An older CY7C199-35 works in U16 and U39, but U46 wants a -25 or faster.

**The pseudo-registers** (U12-U15): **74F543**, a registered transceiver in a 0.3" DIP-24.  A 74F652 is no drop-in
(it needs other wiring).

**On a 1.8D board, the 74LS219s** (1.8D's IC1-IC8): 16 x 4-bit RAMs, the bank registers and the vector RAM.  They're
out of production, and hard to find now.  The **74LS189** is the same chip with inverted outputs, and **won't** do.

**The task RAM** (U7), HM628512 (512K x 8, DIP-32): a **55 ns part**, the B part (HM628512BLP-5), or Alliance's
**AS6C4008-55**, which is current and pin compatible.  The original HM628512's write recovery (5 ns) is longer than a
write's end allows, and 70 ns parts are short of a write's data set-up.

**The memory card** (in memory slot 0, and up to three more in memory slots 1-3): four **CY7C1069G** (2M x 8, 10 ns,
5 V) in TSOP II-54, a surface-mount package too fine to solder by hand.  Order the card assembled, its chips fitted by
the maker ([the memory card](#the-memory-card)).  One card is needed: its first chip is the shared RAM and its others
are modules 0-2.  Each card in memory slots 1-3 adds four modules.

**The flash ROMs.**  Microchip's SST39SF040 (512K, 70 ns): in DIP-32 for the paged ROM, and in PLCC-32 for the BIOS
ROM (U6).  Both are current.  U6 can be a smaller SST39SF010A (128K) or '020A (256K), with fewer 4K pages: the ROM
image is the same, cut short.  Buy only as many paged-ROM SST39SF040s as the system needs: HydraOS uses three (U31,
U32, U34), and a fourth for the game (U36); the base alone uses one (U31).

**The time chip** (U22): Microchip's **MCP7940N-I/P** (DIP-8), a real-time clock on the I2C bus with 64 bytes of
battery-backed RAM.  Its crystal, **Y3**, is a 32.768 kHz watch crystal for a 6 pF load (Abracon AB26T-32.768KHZ-6 or
-6-B), with **C100 and C101** (5.6 pF C0G) its load capacitors.  **BT1** is a Keystone 103 holder for a **CR2032** coin
cell (buy the cell too).

**The reset supervisor** (U43): a **DS1813-5** (Dallas, now Analog Devices) in TO-92, which holds reset below
4.50-4.75 V.  (1.8D's schematic names a DM1813-10.)

**The mixer's op-amp** (IC1, NJM4556A; on a 1.8D board, IC9): a dual op-amp that drives headphones.  An LF353 fits the
socket but distorts into headphones (it's what 1.8C had).

**The ESD array** (J28, SP720): Littelfuse's SP720APP, in a DIP-16 socket.  Optional, but fit it if J27 is used.

**The oscillators** (Y1, Y2): 5 V oscillators in half-size 8-pin DIP cans (pins 1, 4, 5 and 8; pin 1 is tied high,
which enables one that has an enable pin).  **Y1** is 14.31818 MHz, the NTSC colour-burst frequency times four, so
it's cheap and common: U29 makes every clock from it.  **Y2** is 1.8432 MHz, the ACIA's, so its baud rates are exact.
(On a 1.8D board Y1 is a crystal at the same frequency, HC-18 or HC-49, and there is no Y2.)

**The fuses** (F1-F3): Bourns resettable fuses, radial: **MF-RHT200** (F1, 2 A, the slots' +3.3 V), **MF-RHT070** (F2,
0.7 A, the +5 V on cables), **MF-RHT050** (F3, 0.5 A, the slots' +12 V).

**The capacitors**: rated 16 V or more (25 V for C53, C56, C79, C80, C95 and C97, on ±12 V); the ceramics X7R, but C50,
C52, C76-C78, C100 and C101, which are C0G.  C59 and C65 (220 µF non-polar, 8 mm across at 3.5 mm pitch): a Panasonic
ECE-A1CN221U fits.

**The slots.**  The six expansion slots (J12-J17) are TE 7-5530843-0, 62 contacts.  The four memory slots (J1, J2,
J6, J7) are TE 5-5530843-4, 40 contacts; memory slot 0 (J1) is the one that's needed, but fitting all four costs
little and saves soldering later.

**Families.**  The schematic's families matter in a few places:

* **74F and 74ACT** where it says so: the decoding must be fast, and the board uses ACT where a part drives a CMOS
  input (U11: the CPU's clock and IRQ; U20: its data inputs) or needs ACT's speed (U17, U28 and U40, the 74ACT541s;
  U25, the 74ACT157 on the memory slots' address).  An F part in an ACT place works on most boards, but out of
  specification.
* **74LS** parts can be LS or ALS; **74F** parts mustn't be LS (they're too slow at 7.16 MHz).
* Don't substitute HC or HCT parts: they're slower than F and ACT.

**Jumper shunts** (2.54 mm): one for the CTS jumper (J4; on a 1.8D board, J30), one for J5 (*slot 0 fast*, normally fitted: slot 0's
card, the Vera X, runs at 7.16 MHz), and one for each switch to close on J8 if a program wants it (the switch
register, $FFF4: a shunt across a position reads 1; HydraOS needs none).  The CPU's clock has no jumper: U29 makes it.
(A 1.8D board needs one for its CPU clock, J7, and one for each memory module: one on a through-hole card, two on a
surface-mount card.)

**Power.**  Any ATX power supply with a 24-pin connector: the board needs far less than any of them gives.  Each
memory card's idle chips draw some standby current: up to 0.6 A in all with four cards.

---

## The main board

`board/hydra-16.kicad_sch`, revision 2.0A.  The memory card, the Vera X and its glue are separate (below).  A 1.8D
board's list is made the same way from the `V1.8D` branch's `board/`.

<!-- parts:main:begin -->

**ICs**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | 74ACT08 | DIP-14 | DIP-14 (0.3") | U11 |
| 1 | 74ACT157 | DIP-16 | DIP-16 (0.3") | U25 |
| 1 | 74ACT245 | DIP-20 | DIP-20 (0.3") | U20 |
| 3 | 74ACT541 | DIP-20 | DIP-20 (0.3") | U17, U28, U40 |
| 2 | 74F138 | DIP-16 | DIP-16 (0.3") | U4, U24 |
| 1 | 74F139 | DIP-16 | DIP-16 (0.3") | U26 |
| 1 | 74F157 | DIP-16 | DIP-16 (0.3") | U45 |
| 3 | 74F541 | DIP-20 | DIP-20 (0.3") | U18, U21, U44 |
| 4 | 74F543 | DIP-24 | DIP-24 (0.3") | U12-U15 |
| 2 | 74LS154 | DIP-24 | DIP-24 (0.6") | U19, U23 |
| 2 | ATF22V10C | DIP-24 | DIP-24 (0.3") | U10, U47 |
| 4 | ATF22V10C-7 | DIP-24 | DIP-24 (0.3") | U8, U9, U27, U29 |
| 3 | CY7C199C-15PXC | DIP-28 | DIP-28 (0.3") | U16, U39, U46 |
| 1 | DS1813-5 | TO-92 Inline Wide |  | U43 |
| 1 | HM628512BLP-5 | DIP-32 | DIP-32 (0.6") | U7 |
| 1 | MAX232 | DIP-16 | DIP-16 (0.3") | U5 |
| 1 | MCP7940N-I/P | DIP-8 | DIP-8 (0.3") | U22 |
| 1 | NJM4556AD | DIP-8 | DIP-8 (0.3") | IC1 |
| 1 | SST39SF040 | PLCC-32 | PLCC-32 | U6 |
| 8 | SST39SF040 | DIP-32 | DIP-32 (0.6") | U30-U37 |
| 1 | TL074 | DIP-14 | DIP-14 (0.3") | U42 |
| 1 | W65C22 | DIP-40 | DIP-40 (0.6") | U2 |
| 1 | W65C51 | DIP-28 | DIP-28 (0.6") | U3 |
| 1 | WDC65C02S | DIP-40 | DIP-40 (0.6") | U1 |
| 1 | YM2151 | DIP-24 | DIP-24 (0.6") | U38 |
| 1 | YM3012 | DIP-16 | DIP-16 (0.3") | U41 |

**Crystals and oscillators**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | 1.8432MHz | oscillator DIP-8 |  | Y2 |
| 1 | 14.31818MHz | oscillator DIP-8 |  | Y1 |
| 1 | 32.768kHz | crystal, cylinder 2.1 x 6.5 mm |  | Y3 |

**Capacitors**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | 103 (10 nF) | ceramic, through-hole |  | C81 |
| 68 | 104 (100 nF) | ceramic, through-hole |  | C1-C3, C5, C6, C11-C16, C23-C48, C57, C58, C60-C64, C66-C71, C73, C74, C82-C94, C96, C98, C99 |
| 5 | 105 (1 µF) | ceramic, through-hole |  | C4, C7-C10 |
| 3 | 106 (10 µF) | radial 5.0 mm |  | C21, C22, C75 |
| 5 | 107 (100 µF) | radial 6.3 mm |  | C51, C53-C56 |
| 2 | 226 (22 µF) | radial 5.0 mm |  | C79, C80 |
| 2 | 227 NP (220 µF) | radial 8.0 mm |  | C59, C65 |
| 2 | 332 C0G (3.3 nF) | ceramic, through-hole |  | C50, C52 |
| 1 | 470 C0G (47 pF) | ceramic, through-hole |  | C76 |
| 2 | 471 C0G (470 pF) | ceramic, through-hole |  | C77, C78 |
| 1 | 475 (4.7 µF) | ceramic, through-hole |  | C49 |
| 7 | 476 (47 µF) | radial 6.3 mm |  | C17-C20, C72, C95, C97 |
| 2 | 5R6 C0G (5.6 pF) | ceramic, through-hole |  | C100, C101 |

**Resistors and networks**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | 0 (a link) | axial resistor |  | R1 |
| 2 | 101 (100 Ω) | axial resistor |  | R3, R6 |
| 2 | 103 (10K) | SIP-9 network |  | RN4, RN5 |
| 14 | 103 (10K) | axial resistor |  | R4, R5, R7, R10-R13, R18, R20, R21, R28-R31 |
| 6 | 220 (22 Ω) | axial resistor |  | R19, R23-R27 |
| 4 | 330 (33 Ω) | axial resistor |  | R8, R9, R16, R17 |
| 1 | 331 (330 Ω) | axial resistor |  | R14 |
| 3 | 332 (3.3K) | SIP-9 network |  | RN1-RN3 |
| 1 | 332 (3.3K) | axial resistor |  | R22 |
| 1 | 471 (470 Ω) | axial resistor |  | R2 |
| 1 | 473 (47K) | axial resistor |  | R15 |

**Connectors, headers and jumpers**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 4 | 5-5530843-4 | card slot, 40 contacts (TE 5-5530843-4) |  | J1, J2, J6, J7 |
| 1 | ATX-24 | Molex Mini-Fit Jr 5566-24A2 2x12 P4.20mm Vertical |  | J11 |
| 1 | Audio Jack | Jack 3.5mm CUI SJ1-3525N Horizontal |  | J26 |
| 1 | CTS | header 1x03, 2.54 mm |  | J4 |
| 1 | DSUB_9 | L77SDE09SA4CH3R |  | J3 |
| 1 | Front Panel | header 2x06, 2.54 mm |  | J10 |
| 6 | SLOT 0-5 | card slot, 62 contacts (TE 7-5530843-0) |  | J12-J17 |
| 1 | SND CT1/2 | header 2x01, 2.54 mm |  | J9 |
| 1 | SP720APP | DIP-16 | DIP-16 (0.3") | J28 |
| 8 | SPI Device 0-7 | socket 1x06, 2.54 mm |  | J18-J25 |
| 1 | Slot 0 fast | header 2x01, 2.54 mm |  | J5 |
| 1 | Switch Register ($FFF4) | header 2x08, 2.54 mm |  | J8 |
| 1 | VIA Port A | header 2x06, 2.54 mm |  | J27 |

**Other**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | CR2032 | coin cell holder, 20 mm (Keystone 103) |  | BT1 |
| 1 | MF-RHT050 | Fuse Bourns MF-RHT050 |  | F3 |
| 1 | MF-RHT070 | Fuse Bourns MF-RHT070 |  | F2 |
| 1 | MF-RHT200 | Fuse Bourns MF-RHT200 |  | F1 |

**Sockets to buy**

| Qty | Socket |
| --: | :----- |
| 2 | DIP-14 (0.3") |
| 8 | DIP-16 (0.3") |
| 7 | DIP-20 (0.3") |
| 10 | DIP-24 (0.3") |
| 3 | DIP-24 (0.6") |
| 3 | DIP-28 (0.3") |
| 1 | DIP-28 (0.6") |
| 9 | DIP-32 (0.6") |
| 2 | DIP-40 (0.6") |
| 2 | DIP-8 (0.3") |
| 1 | PLCC-32 |

220 parts on the main board, from `board/hydra-16.kicad_sch`.

<!-- parts:main:end -->

---

## The memory card

`board/MemoryModuleCard/MemoryModuleCard.kicad_sch`: four CY7C1069G RAMs (2 MB each) on a 52.98 x 32.0 mm card with 40
gold fingers, which plugs into a memory slot.  Its chips are TSOP II-54s, so it's ordered assembled: two chips on
each side.  Each chip is a 2 MB module with its own select (the slot's contacts 32-38): in memory slot 0 the first
chip is the shared RAM and the others are modules 0-2; in memory slots 1-3 they're modules 3-6, 7-10 and 11-14.
R1-R8 (22 Ω) are in series on D0-D7, C1-C20 (100 nF) sit by the chips' VCC pins, one each, and C21 and C22 (10 µF)
hold up its +5 V.  The fingers (J1) are the card's copper, not a part to buy: odd contacts on the back, even on the
front.  [The board layout](layout.md#the-memory-card) shows the card.

<!-- parts:memory-card:begin -->

**ICs**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 4 | CY7C1069G-10ZSXI | TSOP II-54 |  | U1-U4 |

**Capacitors**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 20 | 100nF | 0603 SMD |  | C1-C20 |
| 2 | 10uF | 0805 SMD |  | C21, C22 |

**Resistors and networks**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 8 | 22R (22 Ω) | 0603 SMD |  | R1-R8 |

34 parts on the memory card, from `board/MemoryModuleCard/MemoryModuleCard.kicad_sch`.

<!-- parts:memory-card:end -->

---

## The bus breakout card

`board/HydraBusBreakoutCard/HydraBusBreakoutCard.kicad_sch`: a slot card with every bus signal on headers, for a logic
analyser or for wiring a prototype.  It has no chips.

<!-- parts:breakout:begin -->

**Connectors, headers and jumpers**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | Address Bus | header 1x16, 2.54 mm |  | J3 |
| 1 | Audio | header 1x03, 2.54 mm |  | J9 |
| 1 | Bus Control | header 1x06, 2.54 mm |  | J7 |
| 1 | Bus_Hydra_8bit | BUS Hydra 8Bit |  | J1 |
| 1 | Clocks | header 1x05, 2.54 mm |  | J6 |
| 1 | Data Bus | header 1x08, 2.54 mm |  | J2 |
| 1 | I2C | header 1x02, 2.54 mm |  | J10 |
| 1 | Interrupts & I/O | header 1x06, 2.54 mm |  | J5 |
| 1 | Power | header 1x05, 2.54 mm |  | J11 |
| 1 | Reset | header 1x01, 2.54 mm |  | J8 |
| 1 | SPI | header 1x08, 2.54 mm |  | J4 |

11 parts on the bus breakout card, from `board/HydraBusBreakoutCard/HydraBusBreakoutCard.kicad_sch`.

<!-- parts:breakout:end -->

---

## The Vera X glue board

`board/vera-x/vera-x.kicad_sch`: the protoboard that connects the Vera X to a breakout card in slot 0, with the
keyboard and mouse controller ([the cards](cards.md#the-vera-x)).  The Vera X card itself is bought (Joe Burks's VERA X
6.1), and isn't listed.

<!-- parts:vera-x:begin -->

**ICs**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | 74ACT00 | DIP-14 |  | U2 |
| 1 | 74AHCT138 | DIP-16 |  | U1 |
| 1 | ATtiny861 (x16-smc) | DIP-20 |  | U4 |

**Capacitors**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 5 | 100nF | ceramic, through-hole |  | C2-C6 |
| 1 | 10uF | radial 5.0 mm |  | C1 |

**Resistors and networks**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | 10K | axial resistor |  | R1 |

**Connectors, headers and jumpers**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | Breakout J10: I2C | header 1x02, 2.54 mm |  | J10 |
| 1 | Breakout J11: power (pin 3 is -5 V!) | header 1x05, 2.54 mm |  | J11 |
| 1 | Breakout J2: data bus | header 1x08, 2.54 mm |  | J2 |
| 1 | Breakout J3: address bus (A15 at 1) | header 1x16, 2.54 mm |  | J3 |
| 1 | Breakout J5: interrupts & I/O | header 1x06, 2.54 mm |  | J5 |
| 1 | Breakout J6: clocks | header 1x05, 2.54 mm |  | J6 |
| 1 | Breakout J7: bus control (pin 5 is /DMAB) | header 1x06, 2.54 mm |  | J7 |
| 1 | Breakout J8: reset | header 1x01, 2.54 mm |  | J8 |
| 1 | Breakout J9: audio | header 1x03, 2.54 mm |  | J9 |
| 1 | Data: 8 shunts (without U3) | header 2x08, 2.54 mm |  | JP1 |
| 1 | PS/2 keyboard |  |  | J12 |
| 1 | PS/2 mouse |  |  | J13 |
| 1 | VERA X 6.1 (2x13 socket) | socket 2x13, 2.54 mm |  | J1 |

**Switches**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | Power (press once at power-up) | SW PUSH 6mm |  | SW1 |

24 parts on the Vera X glue board, from `board/vera-x/vera-x.kicad_sch`.

<!-- parts:vera-x:end -->

---

## What each chip does

The main board's chips, by what they're for.  [The architecture](architecture.md) explains each part of the board.

| Chip | Part | What it does |
| :--- | :--- | :----------- |
| U1 | W65C02S | The CPU |
| U2 | W65C22 (-14) | The VIA: the tick, GPIO, I2C, SPI; on its own steady 7.16 MHz clock |
| U3 | W65C51N | The ACIA: the serial port |
| U4 | 74F138 | The SPI device select (headers J18-J25) |
| U5 | MAX232 | The serial port's RS-232 levels |
| U6 | SST39SF040 (PLCC-32) | The BIOS ROM: the kernel; its first 4K always at $F000, 4K pages at $E000 |
| U7 | HM628512 | Task RAM, 32K for each task |
| U8, U9 | ATF22V10C-7 | The address decoding (GALs): the selects, the RAMs' strobes, the bank and pseudo-registers' write strobes |
| U10 | ATF22V10C | The interrupt priority encoder (a GAL); `DMA` for the bus buffers |
| U11 | 74ACT08 | The CPU's clock, gated by DMA; IRQB; `HS_CLK` |
| U12-U15 | 74F543 | The pseudo-registers `T`, `U`, `V`, `W` |
| U16 | CY7C199C | The RAM bank register, `$00`: a byte for each task |
| U17 | 74ACT541 | U16's write buffer |
| U18, U44 | 74F541 | The address bus buffers |
| U19 | 74LS154 | The 16 I/O ports |
| U20 | 74ACT245 | The data bus transceiver |
| U21 | 74F541 | The memory slots' buffer: the RAM bank register's low nibble (the chips' A17-A20) |
| U22 | MCP7940N | The time chip (I2C), with Y3 and BT1 |
| U23 | 74LS154 | The memory slots' chip selects, from the RAM bank register's high nibble |
| U24 | 74F138 | The paged ROM's chip select |
| U25 | 74ACT157 | `U` (the shared RAM) or `T` (the modules) onto the memory chips' A13-A16 |
| U26 | 74F139 | The reads of $FFF0-$FFF4: the switch register's (U26A); which pseudo-register is read (U26B) |
| U27 | ATF22V10C-7 | The BIOS ROM's page address (a GAL); the memory slots' read and write strobes |
| U28 | 74ACT541 | The switch register ($FFF4): J8's switches onto the data bus |
| U29 | ATF22V10C-7 | The clocks (a GAL): the CPU's 7.16 or 3.58 MHz, the VIA's, the ACIA's and the YM2151's |
| U30-U37 | SST39SF040 | The paged ROM, 4 MB |
| U38 | YM2151 | FM sound |
| U39 | CY7C199C | The ROM bank register, `$01`: a byte for each task |
| U40 | 74ACT541 | U39's write buffer |
| U41 | YM3012 | The YM2151's DAC |
| U42 | TL074 | The DAC's buffers and filters |
| U43 | DS1813-5 | The reset supervisor |
| U45 | 74F157 | The vector RAM's index: the active line, or `V` |
| U46 | CY7C199C | The vector RAM |
| U47 | ATF22V10C | The SPI glue (a GAL): the VIA's shift register on the SPI bus; the R/W buffer |
| IC1 | NJM4556A | The audio mixer and headphone driver |
| Y1 | 14.31818 MHz oscillator | The clocks' source (U29 divides it) |
| Y2 | 1.8432 MHz oscillator | The ACIA's baud rate clock |
| Y3 | 32.768 kHz crystal | The time chip's |
| F1-F3 | MF-RHT200, 070, 050 | Resettable fuses: the slots' +3.3 V, the +5 V on cables, the slots' +12 V |
| J28 | SP720 | ESD protection for J27 and the SPI lines |

The shared RAM and the task RAM's modules are on [the memory card](#the-memory-card), in the memory slots.

On a 1.8D board the decoding is 74-series chips (1.8D's U8-U10 and U12-U16, U20, U56), the IRQ encoders are 74LS148s
(U17, U18, with U44), the pseudo-registers are 74F573 latches and 74F541 buffers (U48-U55, with U57), the bank
registers and the vector RAM are 74LS219s (IC1-IC8), the clock is a crystal oscillator on U39 and a 74F191 (U40),
U22 is a 74ACT240 (IRQB, PHI1, DMA and !RWB), U58-U60 are the bus buffers and U61 a 74F125 (the R/W buffers), and IC9
is the mixer.  Its shared RAM is four HM628512s in SOP-32 (U25, U27-U29), its memory cards plug into J1 and J2 (two
pin-socket strips, buffered by U21), U6 is paged 8K at a time over $E000-$FFFF, the ACIA's clock is Y1's divided, and it has no time chip:
[the quirks](quirks.md) have the whole list.

---

## 1.8D's memory daughter cards

On a 1.8D board the shared RAM is four SOP-32 chips on the main board, and the task RAM modules (2 MB each, 16 more
banks for each task) are on daughter cards that plug into J1 and J2, two pin-socket strips.  They don't fit a 2.0A
board, whose memory slots take [the memory card](#the-memory-card).  There are two versions:

### Through-hole

`board/MemoryDaughterCard/MemDaughterCard.kicad_sch`: four DIP-32 RAMs, one module, 2 MB.

<!-- parts:memory:begin -->

**ICs**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | 74F139 | DIP-16 |  | U1 |
| 4 | HM628512LP-7 | DIP-32 | DIP-32 (0.6") | IC1-IC4 |

**Capacitors**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 5 | .1uF | ceramic, through-hole |  | C1-C5 |

**Connectors, headers and jumpers**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | Conn_01x24 | header 1x24, 2.54 mm |  | J2 |
| 1 | Conn_01x32 | header 1x32, 2.54 mm |  | J1 |
| 1 | Conn_02x15_Odd_Even | header 2x15, 2.54 mm |  | J3 |

**Sockets to buy**

| Qty | Socket |
| --: | :----- |
| 4 | DIP-32 (0.6") |

13 parts on 1.8D's memory daughter card (through-hole), from `board/MemoryDaughterCard/MemDaughterCard.kicad_sch`.

<!-- parts:memory:end -->

### Surface mount

`board/MemoryDaughterCard/MemDaughterCard_SurfaceMount.kicad_sch`: eight SOP-32 RAMs, which make it **two** modules,
4 MB.  J3 chooses the first module's number (IC1-IC4) and J4 the second's (IC5-IC8): [the cards](cards.md#the-memory-daughter-card).

<!-- parts:memory-smd:begin -->

**ICs**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | 74F139 | DIP-16 |  | U1 |
| 8 | HM628512LFP-7 | SOIC127P1414X300-32N |  | IC1-IC8 |

**Capacitors**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 5 | .1uF | ceramic, through-hole |  | C1-C5 |

**Connectors, headers and jumpers**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | Conn_01x15_Pin | header 1x15, 2.54 mm |  | J4 |
| 1 | Conn_01x24 | header 1x24, 2.54 mm |  | J2 |
| 1 | Conn_01x32 | header 1x32, 2.54 mm |  | J1 |
| 1 | Conn_02x15_Odd_Even | header 2x15, 2.54 mm |  | J3 |

18 parts on 1.8D's memory daughter card (surface mount), from `board/MemoryDaughterCard/MemDaughterCard_SurfaceMount.kicad_sch`.

<!-- parts:memory-smd:end -->
