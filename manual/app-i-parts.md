# Appendix I. Parts and Board Diagrams

This appendix lists every part of the Hydra-16 (board revision 1.9A) and its memory cards, in the order Chapter 4
fits them, with a box to tick as each one goes in. Then it says what each chip does, shows where every part is, and
lists the parts of a 1.8D board that differ.

## I.1 The main board's parts

**Resistors** (Chapter 4, step 2):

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
| ☐ | RN4 (a network of 8, 9 pins) | 10 kΩ | 103 |

**Ceramic capacitors** (step 3):

| ☐ | Parts | Value | Code |
|---|---|---|---|
| ☐ | C76 | 47 pF, C0G | 470 |
| ☐ | C77, C78 | 470 pF, C0G | 471 |
| ☐ | C50, C52 | 3.3 nF, C0G | 332 |
| ☐ | C81 | 10 nF | 103 |
| ☐ | C1 to C3, C5, C6, C11 to C16, C23 to C48, C57, C58, C60 to C64, C66 to C71, C73, C74, C82 to C94, C96, C98 (67) | 100 nF | 104 |
| ☐ | C4, C7, C8, C9, C10 | 1 µF | 105 |
| ☐ | C49 | 4.7 µF | 475 |

**Sockets** (step 4), and the chips that go in them (section 4.5):

| ☐ | Place | Socket | Chip |
|---|---|---|---|
| ☐ | U1 | 40 pins, wide | W65C02S6TPG-14 |
| ☐ | U2 | 40 pins, wide | W65C22N6TPG-14 |
| ☐ | U3 | 28 pins, wide | W65C51N6TPG-14 (or an R65C51: section 4.4) |
| ☐ | U4, U24 | 16 pins | 74F138 |
| ☐ | U5 | 16 pins | MAX232 |
| ☐ | U6 | PLCC-32 | SST39SF010A |
| ☐ | U7 | 32 pins, wide | HM628512BLP-5 or AS6C4008-55 (or a DS1747) |
| ☐ | U8, U9 | 24 pins | ATF22V10C-7 (a GAL), programmed with `DECA.jed` and `DECB.jed` |
| ☐ | U10, U47 | 24 pins | ATF22V10C-7 (a GAL; a slower ATF22V10C will do here), programmed with `IRQ.jed` and `SPI.jed` |
| ☐ | U11 | 14 pins | 74ACT08 |
| ☐ | U12, U13, U14, U15 | 24 pins | 74F543 |
| ☐ | U16, U39, U46 | 28 pins | CY7C199C-15PXC |
| ☐ | U17, U40 | 20 pins | 74ACT541 |
| ☐ | U18, U21, U44 | 20 pins | 74F541 |
| ☐ | U19, U23 | 24 pins, wide | 74LS154 |
| ☐ | U20 | 20 pins | 74ACT245 |
| ☐ | U22 | 16 pins | 74ACT161 |
| ☐ | U26 | 16 pins | 74F139 |
| ☐ | U30 to U37 | 32 pins, wide | SST39SF040 (U31, U32 and U34 programmed; the rest empty) |
| ☐ | U38 | 24 pins, wide | YM2151 |
| ☐ | U41 | 16 pins | YM3012 |
| ☐ | U42 | 14 pins | TL074 |
| ☐ | U45 | 16 pins | 74F157 |
| ☐ | IC1 | 8 pins | NJM4556AD |
| ☐ | J28 | 16 pins | SP720 |

**Soldered straight to the board** (steps 1, 5, 6 and 7):

| ☐ | Parts | What |
|---|---|---|
| ☐ | U25, U27, U28, U29 | HM628512BLP-5 or AS6C4008-55 RAM chips, surface-mount (SOP-32) |
| ☐ | Y1 | 14.31818 MHz oscillator, 5 V, in a half-size 8-pin metal can |
| ☐ | U43 | DS1813-5 reset chip (TO-92) |
| ☐ | J4 | 3-pin header: the serial port's CTS |
| ☐ | J5, J6, J7, J8 | 2-pin headers: the clock jumpers (0.89, 1.79, 3.58 and 7.16 MHz) |
| ☐ | J9 | 2-pin header: the sound chip's CT1/CT2 |
| ☐ | J10 | 2 × 6 header: the front panel |
| ☐ | J27 | 2 × 6 header: the I/O header (the VIA's port A) |
| ☐ | J18 to J25 | 6-hole pin sockets: SPI devices 0 to 7 |
| ☐ | J1, J2 | 32-hole and 24-hole pin sockets: the memory card |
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
| ☐ | J12 to J17 | 62-pin card edge connectors: slots 0 to 5 |
| ☐ | J11 | 24-pin ATX power connector |

The electrolytic capacitors must be rated for 16 V or more, and the six on the 12-volt supplies, C53, C56, C79, C80,
C95 and C97, for 25 V.

**Jumpers** (section 4.6): one on J7 (the clock), one on J4 (pins 1 and 2), and one for each RAM module (section
4.7). J9 gets none.

## I.2 What each chip does

| Chips | Part | Its job |
|---|---|---|
| U1 | W65C02S | The processor (Chapter 26) |
| U2 | 65C22 VIA | The tick (its timer), the SPI bus, and the I/O header J27 |
| U3 | 65C51 ACIA | The serial port |
| U4 | 74F138 | Chooses one of the eight SPI devices, on J18 to J25 |
| U5 | MAX232 | Turns the ACIA's 5-volt signals into the serial cable's RS-232 ones, and back |
| U6 | SST39SF010A | The kernel ROM: 16 pages of 8K |
| U7 | HM628512 | The task RAM: 512K, 32K for each of the 16 tasks |
| U25, U27, U28, U29 | HM628512 | The shared RAM: 2 MB |
| U26 | 74F139 | Chooses one of the shared RAM chips, and which of T, U, V and W is read back |
| U30 to U37 | SST39SF040 | The paged ROM: up to 4 MB |
| U8, U9, U19 | ATF22V10C-7 (GALs), 74LS154 | The **address decoder**: works out, from each address, which chip answers |
| U11 | 74ACT08 | The processor's clock (stopped during DMA) and its interrupt line |
| U12, U13, U14, U15 | 74F543 | The registers T, U, V and W, each one written and read back in its own chip |
| U16, U17 | CY7C199C, 74ACT541 | The RAM bank registers, at $00: one for every task |
| U39, U40 | CY7C199C, 74ACT541 | The ROM bank registers, at $01: one for every task |
| U23, U24 | 74LS154, 74F138 | Choose the RAM module and the paged ROM chip that a bank is in |
| U10, U45 | ATF22V10C (a GAL), 74F157 | The interrupts' priority encoder: U10 finds the most urgent line, and U45 picks its entry in the vector RAM (or V's) |
| U46 | CY7C199C | The vector RAM: an interrupt handler's address for each line |
| U18, U20, U44 | 74F541, 74ACT245, 74F541 | The buffers: they drive the processor's address and data lines to the rest of the board and the six slots |
| U47 | ATF22V10C (a GAL) | The SPI bus's glue, and the processor's read/write line to the board |
| U21 | 74F541 | The memory card connector's buffer |
| Y1, U22 | Oscillator, 74ACT161 | The clock: the oscillator's 14.31818 MHz, divided by 4 (or 16, 8 or 2) for the processor |
| U43 | DS1813 | The reset: holds the processor in reset at power-up, and when RESET is pressed |
| U38 | YM2151 | The FM sound chip |
| U41 | YM3012 | Turns the YM2151's sound into a voltage |
| U42, IC1 | TL074, NJM4556 | The sound's mixer and headphone amplifier |
| J28 | SP720 | Protects the I/O header's pins from static |

## I.3 The memory cards

The through-hole card (Figure 4-8):

| ☐ | Parts | What |
|---|---|---|
| ☐ | C1 to C5 | 100 nF ceramic capacitors (104) |
| ☐ | U1 | 74F139 (a 16-pin socket) |
| ☐ | IC1 to IC4 | HM628512BLP-5 or AS6C4008-55 RAM chips (55 ns), in 32-pin wide sockets: one RAM module |
| ☐ | J1, J2 | 32-pin and 24-pin headers, under the card: they plug into the main board |
| ☐ | J3 | 2 × 15 header: the module number's jumper (section 4.7) |

The surface-mount card (Figure 4-10):

| ☐ | Parts | What |
|---|---|---|
| ☐ | C1 to C5 | 100 nF ceramic capacitors (104) |
| ☐ | U1 | 74F139 |
| ☐ | IC1 to IC8 | 512K RAM chips, surface-mount, 55 ns (HM628512B or AS6C4008): two RAM modules |
| ☐ | J1, J2 | 32-pin and 24-pin headers, under the card |
| ☐ | J3 | 2 × 15 header: the first module's number (IC1 to IC4) |
| ☐ | J4 | 15-pin header: with J3, the second module's number (IC5 to IC8) |

## I.4 The board

<figure>
<img src="figures/board-parts.svg" alt="The Hydra-16's circuit board, every part named, coloured by kind">
<figcaption>Figure I-1. Every part of the main board, by kind.</figcaption>
</figure>

Figure 1-1 shows the board by what its parts do, and Figures 4-1 to 4-7 each step of building it.

## I.5 A 1.8D board's parts that differ

A board of the earlier revision, 1.8D, is built in the same steps, with the same memory cards. Its memory chips,
ROM chips, VIA, serial chip, sound chips, resistor networks and connectors are in the same places as 1.9A's. The
rest differs, and many of its references name other parts than 1.9A's do, so for a 1.8D board, use this table in
place of the lists above. A 1.8D board has 216 parts and 2,234 joints.

| Where | On a 1.8D board |
|---|---|
| Step 2: resistors | R23 to R27: 22 Ω (220). R30, R31: 33 Ω (330). R3: 100 Ω (101). R22: 330 Ω (331). R2: 470 Ω (471). R4 to R7, R13, R19 to R21, R28, R32, R33: 10 kΩ (103). R1: 1 MΩ (105). R29: 0 Ω (a link). |
| Step 3: ceramic capacitors | C47, C48: 33 pF (330), beside the crystal. C50, C52: 3.3 nF (332). C1 to C3, C5, C6, C12 to C46, C57 to C64, C66 to C85: 100 nF (104). C4, C7 to C10: 1 µF (105). C49: 4.7 µF (475). 78 in all. |
| Step 4: sockets | 8 pins: IC9. 14 pins: U8 to U16, U39, U42, U44, U56, U57, U61. 16 pins: IC1 to IC8, U4, U5, U17, U18, U20, U24, U26, U40, U41, U45, J28. 20 pins: U21, U22, U48 to U55, U58 to U60. 24 pins, wide: U19, U23, U38. 28 pins, wide: U3. 32 pins, wide: U7, U30 to U37. 40 pins, wide: U1, U2. PLCC-32: U6. 64 in all. |
| Step 5 | Y1 is a 14.31818 MHz crystal, which goes either way round. The headers: J29 (2 pins, *Audio In*) and J30 (3 pins, the serial port's CTS), and no J4. |
| Step 6 | C90, C91: 10 µF (106). C86 to C89: 47 µF (476). C51, C53 to C56: 100 µF (107). C92, C93: 220 µF NP (227 NP). No fuses. |
| The chips (section 4.5) | 74F138: U4, U20, U24. 74LS260: U8, U9. 74F20: U10. 74ACT08: U11. 74F86: U12. 74F32: U13, U16, U56. 74F30: U14. 74F00: U15, U44. 74LS148: U17, U18. 74LS154: U19, U23. 74F541: U21, U49, U51, U53, U55, U58, U60. 74ACT240: U22. 74F139: U26. 74ACT14: U39. 74F191: U40. 74F157: U45. 74F573: U48, U50, U52, U54. 74F02: U57. 74ACT245: U59. 74F125: U61. 74LS219: IC1 to IC8 (not the 74LS189, which looks the same). NJM4556A: IC9. No GALs. 59 chips in all. |
| Jumpers | J30 on pins 1 and 2, in place of J4. No jumper on J29. |
| The slots | Pin 9 is the supply's −5 V, not +3.3 V. |
