# The parts

Every part on every board, with what to buy.  The tables between the markers are made from the schematics by
`node docs/build/bom.js` (from `board/`): don't edit them by hand, edit the schematic and run it again.  The prose
around them is written by hand.

## Contents

1. [Reading the tables](#reading-the-tables)
2. [Buying the parts](#buying-the-parts): the chips that need care, substitutes, sockets
3. [The main board](#the-main-board)
4. [The memory daughter card](#the-memory-daughter-card) (through-hole and surface mount)
5. [The bus breakout card](#the-bus-breakout-card)
6. [The Vera X glue board](#the-vera-x-glue-board)
7. [What each chip does](#what-each-chip-does)

---

## Reading the tables

* **Qty** is how many of that part, value and package the board takes.
* **Part** is the schematic's value.  Capacitors and resistors are marked the way their bodies are, with the three-digit
  EIA code, and the plain value beside it: **104** is 10 x 10^4 pF, 100 nF; **103** is 10 x 10^3 ohms, 10K; **220** is
  22 ohms (22 x 10^0).  **NP** is a non-polar (bipolar) electrolytic.
* **Package** is the footprint's: DIP-n is a through-hole chip with n pins, 0.3" wide unless it says 0.6"; SOP-32 a
  surface-mount chip; "ceramic, through-hole" a small disc or MLCC capacitor at 2.54 or 5.08 mm pitch; "radial" an
  electrolytic, its diameter given.
* **Socket** is the socket the footprint is drawn for.  Every DIP chip on the main board is socketed, which makes a
  fault easy to fix and a chip easy to try in another place.  **Sockets to buy** totals them.
* **References** are the schematic's, in ranges: C1-C4 is C1, C2, C3 and C4.  [The board layout](layout.md) shows where
  each is.

---

## Buying the parts

Most of the board is ordinary 74-series logic, resistors and capacitors from any distributor.  A few parts need care.

**The CPU, W65C02S** (U1).  Buy the current WDC part, W65C02S6TPG-14 (DIP-40), from a distributor: it's still made.  An
old NMOS 6502 won't do: the software uses the 65C02's instructions throughout, the kernel's idle loop uses the
W65C02S's `WAI`, and DMA relies on its static core (it stops the CPU's clock).

**The VIA and the ACIA** (U2, U3).  The schematic has WDC's **W65C22N6TPG-14** and **W65C51N6TPG-14**, which are
current.  (1.8D's schematic has Rockwell's R65C22 and R65C51, long out of production; they fit either board's sockets.)

* **The W65C22N** has an open-drain IRQ output, as the R65C22 has.  The board's timing is worked out for it.
* **The W65C51N** has a known fault: its transmitter's status bit is stuck "empty" and it gives no transmitter
  interrupt.  The software allows for it: program U6 with `bios_wdc.bin` ([programming the ROMs](building.md#programming-the-roms)).
  (A Rockwell R65C51 takes `bios_rockwell.bin`.)

Both WDC chips have run on a 1.8D (2026-10-13: a W65C22 in U2 with no change, a W65C51N in U3 with the WDC
build).  U2's IRQ pin is the priority encoder's own input (`nIRQ0`), not a shared line, so the push-pull W65C22S works
there as well as the open-drain N.  But the W65C22S's inputs want CMOS levels, and on 1.9A CB2 is driven by a GAL's
TTL-level output (U47): with a W65C22S in U2, check CB2's high on a scope before using the shift register.

**The sound chips** (U38 YM2151, U41 YM3012).  These are only available used, pulled from old equipment, and
fakes are common: buy from a seller with a good record, and test them (the hardware test checks the YM2151's busy
flag and timers).  The board works without them; leave U38 and U41 out and the system just has no FM sound.
A modern alternative is the **OPM2151** (an FPGA re-implementation of the YM2151, pin-compatible and cycle-accurate,
sold on Tindie by Joe's Retro Sto'), with an optional I2S DAC board that fits U41's socket in place of a YM3012:
close the OPM2151's solder jumper JP2 ("I2S Mode") for that.  Untested on the Hydra at the time of writing.

**The GALs** (U8, U9, U10, U47): Microchip's (Atmel's) **ATF22V10C**, in DIP-24 (0.3"), current.  **U8 and U9 must be
the -7 grade** (ATF22V10C-7PX): the RAMs' write strobe has to end within the CPU's hold time, and the pseudo-registers
latch on U9's strobes.  U10 and U47 can be -7, -10 or -15; four -7PX are simplest.  They're standard-power parts,
some 100 mA each.  They're programmed before they go in ([programming the GALs](building.md#programming-the-roms)).

**The bank registers' and vectors' RAMs** (U16, U39, U46): Infineon's (Cypress's) **CY7C199C-15PXC**, 32K x 8 static
RAMs in a 0.3" DIP-28 (check the width: the CY7C199 came in 0.6" too).  The DIP part is sold only as -15.  Only 16 or
32 bytes of each are used.  An older CY7C199-35 works in U16 and U39, but U46 wants a -25 or faster.

**The pseudo-registers** (U12-U15): **74F543**, a registered transceiver in a 0.3" DIP-24.  A 74F652 is no drop-in
(it needs other wiring).

**On a 1.8D board, the 74LS219s** (1.8D's IC1-IC8): 16 x 4-bit RAMs, the bank registers and the vector RAM.  They're
out of production, and hard to find now.  The **74LS189** is the same chip with inverted outputs, and **won't** do.

**The RAMs**, HM628512 (512K x 8): **55 ns parts**, the B part (HM628512BLP-5), or Alliance's **AS6C4008-55**, which is
current and pin compatible: the DIP-32 for U7 and the memory cards, the SOP-32 for the shared RAM (check that its body
fits the footprint, 11.3 mm wide).  The original HM628512's write recovery (5 ns) is longer than a write's end allows
on 1.9A, and 70 ns parts are short of a write's data set-up: the memory cards want 55 ns parts too, though their
schematics name 70 ns ones.  U7 can be a **DS1747** instead, for a clock that keeps time ([the
devices](devices.md#the-clock-chip)).

**The flash ROMs.**  Microchip's SST39SF040 (512K, DIP-32, 70 ns) for the paged ROM, and the SST39SF010A (128K) in
PLCC-32 for the BIOS ROM.  Both are current.  Buy only as many SST39SF040 as the system needs: HydraOS uses three (U31,
U32, U34), the base alone one (U31).

**The reset supervisor** (U43): a **DS1813-5** (Dallas, now Analog Devices) in TO-92, which holds reset below
4.50-4.75 V.  (1.8D's schematic names a DM1813-10.)

**The mixer's op-amp** (IC1, NJM4556A; on a 1.8D board, IC9): a dual op-amp that drives headphones.  An LF353 fits the
socket but distorts into headphones (it's what 1.8C had).

**The ESD array** (J28, SP720): Littelfuse's SP720APP, in a DIP-16 socket.  Optional, but fit it if J27 is used.

**The oscillator** (Y1): a 14.31818 MHz oscillator, 5 V, in a half-size 8-pin DIP can (pins 1, 4, 5 and 8; pin 1 is
tied high, which enables one that has an enable pin).  The NTSC colour-burst frequency times four, so it's cheap and
common.  (On a 1.8D board Y1 is a crystal at the same frequency, HC-18 or HC-49.)

**The fuses** (F1-F3): Bourns resettable fuses, radial: **MF-RHT200** (F1, 2 A, the slots' +3.3 V), **MF-RHT070** (F2,
0.7 A, the +5 V on cables), **MF-RHT050** (F3, 0.5 A, the slots' +12 V).

**The capacitors**: rated 16 V or more (25 V for C53, C56, C79, C80, C95 and C97, on ±12 V); the ceramics X7R, but C50,
C52 and C76-C78, which are C0G.  C59 and C65 (220 µF non-polar, 8 mm across at 3.5 mm pitch): a Panasonic ECE-A1CN221U
fits.

**Families.**  The schematic's families matter in a few places:

* **74F and 74ACT** where it says so: the decoding must be fast, and the board uses ACT where a part drives a CMOS
  input (U11: the CPU's clock and IRQ; U20: its data inputs) or needs ACT's speed (U17 and U40, U22).  An F part in an
  ACT place works on most boards, but out of specification.
* **74LS** parts can be LS or ALS; **74F** parts mustn't be LS (they're too slow at 7.16 MHz).
* Don't substitute HC or HCT parts: they're slower than F and ACT.

**Jumper shunts** (2.54 mm): one for the CPU clock (J7), one for the CTS jumper (J4; on a 1.8D board, J30), and one for
each memory card.

**Power.**  Any ATX power supply with a 24-pin connector: the board needs far less than any of them gives.

---

## The main board

`board/hydra-16.kicad_sch`, revision 1.9A.  The memory cards, the Vera X and its glue are separate (below).  A 1.8D
board's list is made the same way from the `V1.8D` branch's `board/`.

<!-- parts:main:begin -->

**ICs**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | 74ACT08 | DIP-14 | DIP-14 (0.3") | U11 |
| 1 | 74ACT161 | DIP-16 | DIP-16 (0.3") | U22 |
| 1 | 74ACT245 | DIP-20 | DIP-20 (0.3") | U20 |
| 2 | 74ACT541 | DIP-20 | DIP-20 (0.3") | U17, U40 |
| 2 | 74F138 | DIP-16 | DIP-16 (0.3") | U4, U24 |
| 1 | 74F139 | DIP-16 | DIP-16 (0.3") | U26 |
| 1 | 74F157 | DIP-16 | DIP-16 (0.3") | U45 |
| 3 | 74F541 | DIP-20 | DIP-20 (0.3") | U18, U21, U44 |
| 4 | 74F543 | DIP-24 | DIP-24 (0.3") | U12-U15 |
| 2 | 74LS154 | DIP-24 | DIP-24 (0.6") | U19, U23 |
| 2 | ATF22V10C | DIP-24 | DIP-24 (0.3") | U10, U47 |
| 2 | ATF22V10C-7 | DIP-24 | DIP-24 (0.3") | U8, U9 |
| 3 | CY7C199C-15PXC | DIP-28 | DIP-28 (0.3") | U16, U39, U46 |
| 1 | DS1813-5 | TO-92 Inline Wide |  | U43 |
| 1 | HM628512BLP-5 | DIP-32 | DIP-32 (0.6") | U7 |
| 4 | HM628512BLP-5 | SOP-32 |  | U25, U27-U29 |
| 1 | MAX232 | DIP-16 | DIP-16 (0.3") | U5 |
| 1 | NJM4556AD | DIP-8 | DIP-8 (0.3") | IC1 |
| 8 | SST39SF040 | DIP-32 | DIP-32 (0.6") | U30-U37 |
| 1 | SST39SF0x0A | PLCC-32 | PLCC-32 | U6 |
| 1 | TL074 | DIP-14 | DIP-14 (0.3") | U42 |
| 1 | W65C22 | DIP-40 | DIP-40 (0.6") | U2 |
| 1 | W65C51 | DIP-28 | DIP-28 (0.6") | U3 |
| 1 | WDC65C02S | DIP-40 | DIP-40 (0.6") | U1 |
| 1 | YM2151 | DIP-24 | DIP-24 (0.6") | U38 |
| 1 | YM3012 | DIP-16 | DIP-16 (0.3") | U41 |

**Crystals and oscillators**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | 14.31818MHz | oscillator DIP-8 |  | Y1 |

**Capacitors**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | 103 (10 nF) | ceramic, through-hole |  | C81 |
| 67 | 104 (100 nF) | ceramic, through-hole |  | C1-C3, C5, C6, C11-C16, C23-C48, C57, C58, C60-C64, C66-C71, C73, C74, C82-C94, C96, C98 |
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

**Resistors and networks**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | 0 (a link) | axial resistor |  | R1 |
| 2 | 101 (100 Ω) | axial resistor |  | R3, R6 |
| 14 | 103 (10K) | axial resistor |  | R4, R5, R7, R10-R13, R18, R20, R21, R28-R31 |
| 1 | 103 (10K) | SIP-9 network |  | RN4 |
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
| 1 | 0.89489MHz | header 2x01, 2.54 mm |  | J5 |
| 1 | 1.78977MHz | header 2x01, 2.54 mm |  | J6 |
| 1 | 3.57955MHz | header 2x01, 2.54 mm |  | J7 |
| 1 | 7.15909MHz | header 2x01, 2.54 mm |  | J8 |
| 1 | ATX-24 | Molex Mini-Fit Jr 5566-24A2 2x12 P4.20mm Vertical |  | J11 |
| 1 | Audio Jack | Jack 3.5mm CUI SJ1-3525N Horizontal |  | J26 |
| 1 | CTS | header 1x03, 2.54 mm |  | J4 |
| 1 | Conn_01x24 | socket 1x24, 2.54 mm |  | J2 |
| 1 | Conn_01x32 | socket 1x32, 2.54 mm |  | J1 |
| 1 | DSUB_9 | L77SDE09SA4CH3R |  | J3 |
| 1 | Front Panel | header 2x06, 2.54 mm |  | J10 |
| 6 | SLOT 0-5 | TE 7-5530843-0 |  | J12-J17 |
| 1 | SND CT1/2 | header 2x01, 2.54 mm |  | J9 |
| 1 | SP720APP | DIP-16 | DIP-16 (0.3") | J28 |
| 8 | SPI Device 0-7 | socket 1x06, 2.54 mm |  | J18-J25 |
| 1 | VIA Port A | header 2x06, 2.54 mm |  | J27 |

**Other**

| Qty | Part | Package | Socket | References |
| --: | :--- | :------ | :----- | :--------- |
| 1 | MF-RHT050 | Fuse Bourns MF-RHT050 |  | F3 |
| 1 | MF-RHT070 | Fuse Bourns MF-RHT070 |  | F2 |
| 1 | MF-RHT200 | Fuse Bourns MF-RHT200 |  | F1 |

**Sockets to buy**

| Qty | Socket |
| --: | :----- |
| 2 | DIP-14 (0.3") |
| 8 | DIP-16 (0.3") |
| 6 | DIP-20 (0.3") |
| 8 | DIP-24 (0.3") |
| 3 | DIP-24 (0.6") |
| 3 | DIP-28 (0.3") |
| 1 | DIP-28 (0.6") |
| 9 | DIP-32 (0.6") |
| 2 | DIP-40 (0.6") |
| 1 | DIP-8 (0.3") |
| 1 | PLCC-32 |

213 parts on the main board, from `board/hydra-16.kicad_sch`.

<!-- parts:main:end -->

---

## The memory daughter card

A task RAM module is 2 MB, which gives each task 16 more banks; the main board takes up to 15 modules.  There are two
versions of the card:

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

13 parts on the memory daughter card (through-hole), from `board/MemoryDaughterCard/MemDaughterCard.kicad_sch`.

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

18 parts on the memory daughter card (surface mount), from `board/MemoryDaughterCard/MemDaughterCard_SurfaceMount.kicad_sch`.

<!-- parts:memory-smd:end -->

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
| U2 | W65C22N | The VIA: the tick, GPIO, I2C, SPI |
| U3 | W65C51N | The ACIA: the serial port |
| U4 | 74F138 | The SPI device select (headers J18-J25) |
| U5 | MAX232 | The serial port's RS-232 levels |
| U6 | SST39SF010A | The BIOS ROM: the kernel |
| U7 | HM628512 or DS1747 | Task RAM, 32K for each task |
| U8, U9 | ATF22V10C-7 | The address decoding (GALs): the selects, the RAMs' strobes, the bank and pseudo-registers' write strobes |
| U10 | ATF22V10C | The interrupt priority encoder (a GAL); `DMA` for the bus buffers |
| U11 | 74ACT08 | The CPU's clock, gated by DMA; IRQB; `HS_CLK` |
| U12-U15 | 74F543 | The pseudo-registers `T`, `U`, `V`, `W` |
| U16 | CY7C199C | The RAM bank register, `$00`: a byte for each task |
| U17 | 74ACT541 | U16's write buffer |
| U18, U44 | 74F541 | The address bus buffers |
| U19 | 74LS154 | The 16 I/O ports |
| U20 | 74ACT245 | The data bus transceiver |
| U21 | 74F541 | The memory card connector's buffer |
| U22 | 74ACT161 | The clock divider |
| U23 | 74LS154 | The RAM window's module select |
| U24 | 74F138 | The paged ROM's chip select |
| U25, U27-U29 | HM628512 (SOP-32) | Shared RAM, 2 MB |
| U26 | 74F139 | The shared RAM's chip select (U26A); which pseudo-register is read (U26B) |
| U30-U37 | SST39SF040 | The paged ROM, 4 MB |
| U38 | YM2151 | FM sound |
| U39 | CY7C199C | The ROM bank register, `$01`: a byte for each task |
| U40 | 74ACT541 | U39's write buffer |
| U41 | YM3012 | The YM2151's DAC |
| U42 | TL074 | The DAC's buffers and filters |
| U43 | DS1813-5 | The reset supervisor |
| U45 | 74F157 | The vector RAM's index: the active line, or `V` |
| U46 | CY7C199C | The vector RAM |
| U47 | ATF22V10C | The SPI glue (a GAL): the VIA's shift register on the SPI bus; the R/W buffer; `PHI1` |
| IC1 | NJM4556A | The audio mixer and headphone driver |
| Y1 | 14.31818 MHz oscillator | The clocks' source |
| F1-F3 | MF-RHT200, 070, 050 | Resettable fuses: the slots' +3.3 V, the +5 V on cables, the slots' +12 V |
| J28 | SP720 | ESD protection for J27 and the SPI lines |

On a 1.8D board the decoding is 74-series chips (1.8D's U8-U10 and U12-U16, U20, U56), the IRQ encoders are 74LS148s
(U17, U18, with U44), the pseudo-registers are 74F573 latches and 74F541 buffers (U48-U55, with U57), the bank
registers and the vector RAM are 74LS219s (IC1-IC8), the clock is a crystal oscillator on U39 and a 74F191 (U40),
U22 is a 74ACT240 (IRQB, PHI1, DMA and !RWB), U58-U60 are the bus buffers and U61 a 74F125 (the R/W buffers), and IC9
is the mixer: [the quirks](quirks.md#what-changed-from-18d-to-19a) have the whole list.
