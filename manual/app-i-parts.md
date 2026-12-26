# Appendix I. Parts and Board Diagrams

This appendix lists every part of the Hydra-16 (board revision 2.0A) and its memory card, in the order Chapter 4
fits them, with a box to tick as each one goes in. Then it says what each chip does, shows where every part is, and
lists the parts of a 1.8D board that differ.

## I.1 The main board's parts

**Resistors** (Chapter 4, step 1):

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

**Sockets** (step 3), and the chips that go in them (section 4.5):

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

**Jumpers** (section 4.6): fit one on J4 across pins 1 and 2, and one on J5. J8 and J9 get none.

In all, the main board has 220 parts and 2,133 soldered joints. Every one of them goes through a hole, so there's
nothing surface-mount on it.

## I.2 What each chip does

| Chips | Part | Its job |
|---|---|---|
| U1 | W65C02S | The processor (Chapter 27) |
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

The memory card (Figure 4-7) comes ready-made, so there's nothing on it to solder: tick it off when it arrives.

| ☐ | Parts | What |
|---|---|---|
| ☐ | U1 to U4 | CY7C1069G RAM chips, 2 MB each, surface-mount (TSOP II, 54 pins): U1 and U2 on the front, U3 and U4 on the back |
| ☐ | R1 to R8 | 22 Ω resistors, surface-mount, on the data lines |
| ☐ | C1 to C20 | 100 nF capacitors, surface-mount, one at each RAM power pin |
| ☐ | C21, C22 | 10 µF capacitors, surface-mount |
| ☐ | J1 | The gold contacts along its bottom edge (part of the card itself): the odd ones on the back, the even ones on the front |

In memory slot 0, U1 is the shared RAM, and U2, U3 and U4 are RAM modules 0, 1 and 2. In memory slots 1 to 3, a
card's four chips are four more modules.

## I.4 The board

<figure>
<img src="figures/board-parts.svg" alt="The Hydra-16's circuit board, every part named, coloured by kind">
<figcaption>Figure I-1. Every part of the main board, by kind.</figcaption>
</figure>

Figure 1-1 shows the board by what its parts do, Figures 4-1 to 4-6 each step of building it, and Figure 4-7 the
memory card.

## I.5 A 1.8D board's parts that differ

A board of the earlier revision, 1.8D, is built in much the same steps. Its ROM chips, VIA, serial chip, sound chips,
resistor networks RN1 to RN4, task RAM and big connectors are in the same places as 2.0A's. The rest differs, and
many of its references name other parts than 2.0A's do, so for a 1.8D board, use this table in place of the lists
above. A 1.8D board has 216 parts and 2,234 joints.

| Where | On a 1.8D board |
|---|---|
| First, before step 1 | The shared RAM: U25, U27, U28 and U29, HM628512BLP-5 or AS6C4008-55 RAM chips, surface-mount (SOP-32), soldered straight to the board. |
| Step 1: resistors | R23 to R27: 22 Ω (220). R30, R31: 33 Ω (330). R3: 100 Ω (101). R22: 330 Ω (331). R2: 470 Ω (471). R4 to R7, R13, R19 to R21, R28, R32, R33: 10 kΩ (103). R1: 1 MΩ (105). R29: 0 Ω (a link). No RN5. |
| Step 2: ceramic capacitors | C47, C48: 33 pF (330), beside the crystal. C50, C52: 3.3 nF (332). C1 to C3, C5, C6, C12 to C46, C57 to C64, C66 to C85: 100 nF (104). C4, C7 to C10: 1 µF (105). C49: 4.7 µF (475). 78 in all. |
| Step 3: sockets | 8 pins: IC9. 14 pins: U8 to U16, U39, U42, U44, U56, U57, U61. 16 pins: IC1 to IC8, U4, U5, U17, U18, U20, U24, U26, U40, U41, U45, J28. 20 pins: U21, U22, U48 to U55, U58 to U60. 24 pins, wide: U19, U23, U38. 28 pins, wide: U3. 32 pins, wide: U7, U30 to U37. 40 pins, wide: U1, U2. PLCC-32: U6. 64 in all. |
| Step 4 | Y1 is a 14.31818 MHz crystal, which goes either way round; there's no Y2 or Y3. The headers: J5 to J8 (2 pins each, the clock jumpers), J29 (2 pins, *Audio In*) and J30 (3 pins, the serial port's CTS); no J4, and no switch header (2.0A's J8). J1 and J2 are pin sockets of 32 and 24 holes, for the memory daughter cards. |
| Step 5 | C90, C91: 10 µF (106). C86 to C89: 47 µF (476). C51, C53 to C56: 100 µF (107). C92, C93: 220 µF NP (227 NP). No fuses. |
| Step 6 | J3, J26, J12 to J17 and J11 only: no memory slots and no battery holder. |
| The chips (section 4.5) | 74F138: U4, U20, U24. 74LS260: U8, U9. 74F20: U10. 74ACT08: U11. 74F86: U12. 74F32: U13, U16, U56. 74F30: U14. 74F00: U15, U44. 74LS148: U17, U18. 74LS154: U19, U23. 74F541: U21, U49, U51, U53, U55, U58, U60. 74ACT240: U22. 74F139: U26. 74ACT14: U39. 74F191: U40. 74F157: U45. 74F573: U48, U50, U52, U54. 74F02: U57. 74ACT245: U59. 74F125: U61. 74LS219: IC1 to IC8 (not the 74LS189, which looks the same). NJM4556A: IC9. U6 is an SST39SF010A. No time chip and no GALs. 59 chips in all. |
| Jumpers | One on J7 (3.58 MHz), and J30 on pins 1 and 2, in place of J4. No jumper on J29. |
| The slots | Pin 9 is the supply's −5 V, not +3.3 V. |
| The memory | Memory daughter cards, stacked on J1 and J2, in place of the memory card. |

**1.8D's memory daughter cards.** A through-hole card is one RAM module:

| ☐ | Parts | What |
|---|---|---|
| ☐ | C1 to C5 | 100 nF ceramic capacitors (104) |
| ☐ | U1 | 74F139 (soldered straight to the card, or in a 16-pin socket if you have one) |
| ☐ | IC1 to IC4 | HM628512BLP-5 or AS6C4008-55 RAM chips (55 ns), in 32-pin wide sockets |
| ☐ | J1, J2 | 32-pin and 24-pin headers, under the card: they plug into the main board |
| ☐ | J3 | 2 × 15 header: the module number's jumper |

A surface-mount card is two RAM modules:

| ☐ | Parts | What |
|---|---|---|
| ☐ | C1 to C5 | 100 nF ceramic capacitors (104) |
| ☐ | U1 | 74F139 |
| ☐ | IC1 to IC8 | 512K RAM chips, surface-mount, 55 ns (HM628512B or AS6C4008) |
| ☐ | J1, J2 | 32-pin and 24-pin headers, under the card |
| ☐ | J3 | 2 × 15 header: the first module's number (IC1 to IC4) |
| ☐ | J4 | 15-pin header: with J3, the second module's number (IC5 to IC8) |

Every module needs its own number, from 0 to 14, set by its card's jumper. The design documents' page about the
cards, `docs/02-hardware/cards.md`, shows how.

## I.6 A 1.8C board

The revision before 1.8D, 1.8C, is almost the same board. Its memory, its chips' addresses and its connections are the
same, so it runs the same HydraOS as a 1.8D board, from the same ROM files. Wherever this book has a note for a 1.8D
board, follow it for a 1.8C board too, except for these differences:

| What | On a 1.8C board |
|---|---|
| The kernel ROM, U6 | `bios18_wdc.bin` or `bios18_rockwell.bin`, for your serial chip, as on a 1.8D board (section 4.4). |
| Jumpers | One on J7 (3.58 MHz), and one on J4, which keeps the processor's RDY line on. Without J4's jumper, the processor may never start. |
| The serial cable | It must have the wire for pin 7. There's no CTS jumper (1.8D's J30), so with a three-wire cable the terminal stays blank. |
| The sound | The headphones' left and right are the wrong way round. That's how the board is wired, so nothing is broken. All six slots' sound reaches the jack, not only slot 0's. |
| The power light | It's lit by a signal from the power supply. So with some supplies it's dim, or doesn't light at all, though the Hydra works. |
| Parts it doesn't have | R22 to R33, RN4, C80 to C93 and J30. |
| Parts of its own | J4, and R8 to R12 and R14 to R18 (10 kΩ, 103), for the other slots' sound. |
| Chips of another kind | U11 is a 74F08, U22 a 74F240, U59 a 74F245, and IC9 an LF353. |
| The hardware test | For a RAM module that isn't there, its `M` may say that all eight data lines are wrong, not that nothing answers. |

> **TIP:** If a 1.8C board starts only now and then, try 1.8D's chips in the same sockets: a 74ACT08 in U11, a 74ACT240
> in U22 and a 74ACT245 in U59. They give the processor a stronger clock. An NJM4556A in IC9 makes headphones sound
> clearer.
