# Appendix I. Parts and Board Diagrams

This appendix lists every part of the Hydra-16 (board revision 2.0A), its memory card and its Vera X card, in the order
Chapter 5 fits them, with a box to tick as each one goes in. Then it says what each chip does, and shows where every
part is.

## I.1 The main board's parts

**Resistors** (Chapter 5, step 1):

| ☐ | Parts | Value | Code |
|---|---|---|---|
| ☐ | R19, R23, R24, R25, R26, R27 | 22 Ω | 220 |
| ☐ | R8, R9, R16, R17 | 33 Ω | 330 |
| ☐ | R3, R6 | 100 Ω | 101 |
| ☐ | R14 | 330 Ω | 331 |
| ☐ | R2 | 470 Ω | 471 |
| ☐ | R22 | 3.3 kΩ | 332 |
| ☐ | R4, R5, R7, R10, R11, R12, R13, R18, R20, R21, R28, R29, R30, R31 | 10 kΩ | 103 |
| ☐ | R15 | 47 kΩ | 473 |
| ☐ | R1 | 0 Ω (a link) | 0 |
| ☐ | RN1, RN2, RN3 (networks of 8, 9 pins) | 3.3 kΩ | 332 |
| ☐ | RN4, RN5 (networks of 8, 9 pins) | 10 kΩ | 103 |

**Ceramic capacitors** (step 2):

| ☐ | Parts | Value | Code |
|---|---|---|---|
| ☐ | C100, C101 | 5.6 pF, C0G | 5R6 |
| ☐ | C76 | 47 pF, C0G | 470 |
| ☐ | C77, C78 | 470 pF, C0G | 471 |
| ☐ | C50, C52 | 3.3 nF, C0G | 332 |
| ☐ | C81 | 10 nF | 103 |
| ☐ | C1 to C3, C5, C6, C11 to C16, C23 to C48, C57, C58, C60 to C64, C66 to C71, C73, C74, C82 to C94, C96, C98, C99 (68) | 100 nF | 104 |
| ☐ | C4, C7, C8, C9, C10 | 1 µF | 105 |
| ☐ | C49 | 4.7 µF | 475 |

**Sockets** (step 3), and the chips that go in them (section 5.5):

| ☐ | Place | Socket | Chip |
|---|---|---|---|
| ☐ | U1 | 40 pins, wide | W65C02S6TPG-14 |
| ☐ | U2 | 40 pins, wide | W65C22N6TPG-14 (a WDC W65C22, -14: no other will do) |
| ☐ | U3 | 28 pins, wide | W65C51N6TPG-14 (or an R65C51: section 4.4) |
| ☐ | U4, U24 | 16 pins | 74F138 |
| ☐ | U5 | 16 pins | MAX232 |
| ☐ | U6 | PLCC-32 | SST39SF040 |
| ☐ | U7 | 32 pins, wide | HM628512BLP-5 or AS6C4008-55 |
| ☐ | U8, U9 | 24 pins | ATF22V10C-7 (a GAL), programmed with `DECA.jed` and `DECB.jed` |
| ☐ | U10, U47 | 24 pins | ATF22V10C-7 (a GAL; a slower ATF22V10C will do here), programmed with `IRQ.jed` and `SPI.jed` |
| ☐ | U27 | 24 pins | ATF22V10C-7 (a GAL), programmed with `MEM.jed` |
| ☐ | U29 | 24 pins | ATF22V10C-7 (a GAL), programmed with `CLK.jed` |
| ☐ | U11 | 14 pins | 74ACT08 |
| ☐ | U12, U13, U14, U15 | 24 pins | 74F543 |
| ☐ | U16, U39, U46 | 28 pins | CY7C199C-15PXC |
| ☐ | U17, U28, U40 | 20 pins | 74ACT541 |
| ☐ | U18, U21, U44 | 20 pins | 74F541 |
| ☐ | U19, U23 | 24 pins, wide | 74LS154 |
| ☐ | U20 | 20 pins | 74ACT245 |
| ☐ | U22 | 8 pins | MCP7940N-I/P |
| ☐ | U25 | 16 pins | 74ACT157 |
| ☐ | U26 | 16 pins | 74F139 |
| ☐ | U30 to U37 | 32 pins, wide | SST39SF040 (U31, U32, U34 and U36 programmed; the rest empty) |
| ☐ | U38 | 24 pins, wide | YM2151 |
| ☐ | U41 | 16 pins | YM3012 |
| ☐ | U42 | 14 pins | TL074 |
| ☐ | U45 | 16 pins | 74F157 |
| ☐ | IC1 | 8 pins | NJM4556AD |
| ☐ | J28 | 16 pins | SP720 |

That's 48 sockets: two of 8 pins, two of 14, eight of 16, seven of 20, ten of 24, three of 24 (wide), three of 28,
one of 28 (wide), nine of 32 (wide), two of 40 (wide), and one PLCC-32.

**Soldered straight to the board** (steps 4, 5 and 6):

| ☐ | Parts | What |
|---|---|---|
| ☐ | Y1 | 14.31818 MHz oscillator, 5 V, in a half-size 8-pin metal can |
| ☐ | Y2 | 1.8432 MHz oscillator, 5 V, in a half-size 8-pin metal can |
| ☐ | Y3 | 32.768 kHz crystal, a tiny can that lies flat (for a 6 pF load) |
| ☐ | U43 | DS1813-5 reset chip (TO-92) |
| ☐ | J4 | 3-pin header: the serial port's CTS |
| ☐ | J5 | 2-pin header: *slot 0 fast* |
| ☐ | J8 | 2 × 8 header: the switch register |
| ☐ | J9 | 2-pin header: the sound chip's CT1/CT2 |
| ☐ | J10 | 2 × 6 header: the front panel |
| ☐ | J27 | 2 × 6 header: the I/O header (the VIA's port A) |
| ☐ | J18 to J25 | 6-hole pin sockets: SPI devices 0 to 7 |
| ☐ | C21, C22, C75 | 10 µF electrolytic (106) |
| ☐ | C79, C80 | 22 µF electrolytic (226) |
| ☐ | C17, C18, C19, C20, C72, C95, C97 | 47 µF electrolytic (476) |
| ☐ | C51, C53, C54, C55, C56 | 100 µF electrolytic (107) |
| ☐ | C59, C65 | 220 µF non-polarized electrolytic (227 NP) |
| ☐ | F1 | MF-RHT200 resettable fuse (2 A): the slots' +3.3 V |
| ☐ | F2 | MF-RHT070 resettable fuse (0.7 A): the +5 V for the headers and the front panel |
| ☐ | F3 | MF-RHT050 resettable fuse (0.5 A): the slots' +12 V |
| ☐ | J3 | 9-pin D socket (female): the serial port |
| ☐ | J26 | 3.5 mm stereo audio jack |
| ☐ | J12 to J17 | 62-contact card slots: expansion slots 0 to 5 |
| ☐ | J1, J2, J6, J7 | 40-contact card slots: memory slots 0 to 3 |
| ☐ | J11 | 24-pin ATX power connector |
| ☐ | BT1 | Coin cell holder (Keystone 103), and a CR2032 cell for it |

The electrolytic capacitors must be rated for 16 V or more, and the six on the 12-volt supplies, C53, C56, C79, C80,
C95 and C97, for 25 V.

**Jumpers** (section 5.6): fit one on J4 across pins 1 and 2, and one on J5. J8 and J9 get none.

In all, the main board has 220 parts and 2,133 soldered joints. Every one of them goes through a hole, so there's
nothing surface-mount on it.

## I.2 What each chip does

| Chips | Part | Its job |
|---|---|---|
| U1 | W65C02S | The processor (Chapter 29) |
| U2 | 65C22 VIA | The tick (its timer), the SPI bus, the I2C bus, and the I/O header J27 |
| U3 | 65C51 ACIA | The serial port |
| U4 | 74F138 | Chooses one of the eight SPI devices, on J18 to J25 |
| U5 | MAX232 | Turns the ACIA's 5-volt signals into the serial cable's RS-232 ones, and back |
| U6 | SST39SF040 | The kernel ROM: its first 4K always at $F000, and pages of 4K at $E000 |
| U27 | ATF22V10C-7 (a GAL) | Picks U6's page, and times the memory card's reads and writes |
| U7 | HM628512 | The task RAM: 512K, 32K for each of the 16 tasks |
| U30 to U37 | SST39SF040 | The paged ROM: up to 4 MB |
| U8, U9, U19 | ATF22V10C-7 (GALs), 74LS154 | The **address decoder**: works out, from each address, which chip answers |
| U11 | 74ACT08 | The processor's clock (stopped during DMA) and its interrupt line |
| U12, U13, U14, U15 | 74F543 | The registers T, U, V and W, each one written and read back in its own chip |
| U26 | 74F139 | Chooses which of T, U, V, W and the switch register is read back |
| U28 | 74ACT541 | The switch register, at $FFF4: puts J8's eight switches on the data lines |
| U16, U17 | CY7C199C, 74ACT541 | The RAM bank registers, at $00: one for every task |
| U39, U40 | CY7C199C, 74ACT541 | The ROM bank registers, at $01: one for every task |
| U23 | 74LS154 | Chooses the RAM chip, on a memory card, that a bank is in |
| U21, U25 | 74F541, 74ACT157 | Pass the bank's number (and T or U) to the memory slots |
| U24 | 74F138 | Chooses the paged ROM chip that a bank is in |
| U10, U45 | ATF22V10C (a GAL), 74F157 | The interrupts' priority encoder: U10 finds the most urgent line, and U45 picks its entry in the vector RAM (or V's) |
| U46 | CY7C199C | The vector RAM: an interrupt handler's address for each line |
| U18, U20, U44 | 74F541, 74ACT245, 74F541 | The buffers: they drive the processor's address and data lines to the rest of the board and the six slots |
| U47 | ATF22V10C (a GAL) | The SPI bus's glue, and the processor's read/write line to the board |
| Y1, U29 | Oscillator, ATF22V10C-7 (a GAL) | The clocks: the oscillator's 14.31818 MHz, divided by 2 for the processor (7.16 MHz, or 3.58 MHz when slowed) and the VIA, and by 4 for the serial chip and the sound chip |
| Y2 | Oscillator | The serial port's own clock, 1.8432 MHz, for exact speeds |
| U22, Y3, BT1 | MCP7940N, crystal, battery | The time chip: a clock that keeps the date and time, on the battery, while the power is off |
| U43 | DS1813 | The reset: holds the processor in reset at power-up, and when RESET is pressed |
| U38 | YM2151 | The FM sound chip |
| U41 | YM3012 | Turns the YM2151's sound into a voltage |
| U42, IC1 | TL074, NJM4556 | The sound's mixer and headphone amplifier |
| J28 | SP720 | Protects the I/O header's pins from static |

## I.3 The memory card

The memory card (Figure 5-7) comes ready-made, so there's nothing on it to solder: tick it off when it arrives.

| ☐ | Parts | What |
|---|---|---|
| ☐ | U1 to U4 | CY7C1069G RAM chips, 2 MB each, surface-mount (TSOP II, 54 pins): U1 and U2 on the front, U3 and U4 on the back |
| ☐ | R1 to R8 | 22 Ω resistors, surface-mount, on the data lines |
| ☐ | C1 to C20 | 100 nF capacitors, surface-mount, one at each RAM power pin |
| ☐ | C21, C22 | 10 µF capacitors, surface-mount |
| ☐ | J1 | The gold contacts along its bottom edge (part of the card itself): the odd ones on the back, the even ones on the front |

In memory slot 0, U1 is the shared RAM, and U2, U3 and U4 are RAM modules 0, 1 and 2. In memory slots 1 to 3, a
card's four chips are four more modules.

## I.4 The Vera X's carrier card

These are the parts of the card you build in Chapter 7, in the order of its steps. Tick each one as it goes in.

| ☐ | Parts | What | Which way round |
|---|---|---|---|
| ☐ | R1, R2 | 10 kΩ resistors (103) | Either |
| ☐ | R3 | 22 kΩ resistor (223) | Either |
| ☐ | R4, R5 | 1 kΩ resistors (102) | Either |
| ☐ | R6, R7 | 0 Ω links | Either |
| ☐ | D1, D2, D3 | BAT85 diodes | The band to the square pad, **K** |
| ☐ | RN1 | 2.2 kΩ network (222), 5 pins | The dot to the square pad |
| ☐ | U1, U2, U3 | Sockets with 16, 14 and 20 pins | The notch to the left |
| ☐ | C2 to C6, C11 | 100 nF ceramic capacitors (104) | Either |
| ☐ | C7 | 1 µF ceramic capacitor (105), with its leads 2.5 mm apart | Either |
| ☐ | D8, D9 | 3 mm LEDs, green and yellow | The short leg to the square pad |
| ☐ | J5, J6 | Pin headers, 2 rows of 3 | Either |
| ☐ | JP1 to JP4 | Pin headers, 2 pins | Either |
| ☐ | J2 | Pin header, 2 rows of 13 | Either, but perfectly straight |
| ☐ | C1 | 100 µF, 16 V electrolytic capacitor (107) | Plus to the square pad |
| ☐ | C10 | 10 µF, 16 V electrolytic capacitor (106) | Plus to the square pad |
| ☐ | C8, C9 | 10 µF non-polarized capacitors (106 NP) | Either |
| ☐ | F1 | MF-RHT050 resettable fuse (0.5 A) | Either |
| ☐ | J3, J4 | PS/2 sockets (6-pin mini-DIN, MD-60S) | They fit one way |

**Its chips:** a 74AHCT138 (U1), a 74ACT00 (U2), and an ATtiny861A-PU or ATtiny861-20PU, programmed (U3, section 4.7).
**One jumper** goes on J5, on the pair marked PWR. The places marked D4 to D7, J7, J8, R8 and R9 stay empty.

In all, the card has 163 soldered joints.

**For the module:** a VERA X 6.1 with its extended 2 by 13 socket, four M3 brass standoffs, 18 mm long and threaded at
both ends, four M3 nylon washers, 1 mm thick, and eight M3 screws, 5 mm long, or 6 mm for the four under the card.

## I.5 The board

<figure>
<img src="figures/board-parts.svg" alt="The Hydra-16's circuit board, every part named, coloured by kind">
<figcaption>Figure I-1. Every part of the main board, by kind.</figcaption>
</figure>

Figure 1-1 shows the board by what its parts do, Figures 5-1 to 5-6 each step of building it, and Figure 5-7 the
memory card.
