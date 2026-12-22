# Unit 3. Power, ROMs and Chips

> **THIS STAGE:** Manual: sections 4.3 to 4.6, and 4.8. The board gets power for the first time, *before* any chip
> is in it; then the ROM chips and the GALs are programmed, every chip goes into its socket, and the battery into
> its holder.

## The power test

⚠ No chips in the sockets yet. If something is wrong with the power, this is when you want to find out.

**Before the power supply is connected** (section 4.3):

| ☐ | Check | What I measured |
|---|---|---|
| ☐ | Resistance from pin 8 to pin 21 of U1's socket: it should be *more* than about 100 ohms | |

✎ If the reading was close to zero, what did you find?

<div class="write l2"></div>

**With the power supply and a switch connected** (section 4.8), and switched on:

| ☐ | Red probe on | Should read | What I measured |
|---|---|---|---|
| ☐ | U1 socket, pin 8 | +4.75 to +5.25 V | |
| ☐ | U42 socket, pin 4 | about +12 V | |
| ☐ | U42 socket, pin 11 | about −12 V | |

| ☐ | And |
|---|---|
| ☐ | Nothing got hot, and nothing smells of burning. |
| ☐ | The power light lights (if it's wired). |
| ☐ | The power is switched off again, **and unplugged**, before I go on. |

## The ROM chips and the GALs

Skip this if your ROM chips and GALs came programmed and labelled (section 4.4).

⚠ First look at the serial chip, U3. The kernel ROM, U6, has a file for each kind: `bios_wdc.bin` for a WDC
W65C51N, `bios_rockwell.bin` for a Rockwell R65C51 (section 4.4). The paged ROM's files are the same for both.

| ☐ | Check |
|---|---|
| ☐ | U3 is a ________________, so U6's file is ________________. |

| Programmed | Verified | Labelled | File | Chip type | Goes in |
|---|---|---|---|---|---|
| ☐ | ☐ | ☐ | `bios_wdc.bin` or `bios_rockwell.bin` | SST39SF040 (PLCC) | U6 |
| ☐ | ☐ | ☐ | `prom0.bin` | SST39SF040 | U31 |
| ☐ | ☐ | ☐ | `prom1.bin` | SST39SF040 | U32 |
| ☐ | ☐ | ☐ | `prom2.bin` | SST39SF040 | U34 |

⚠ U8, U9, U27 and U29 must be ATF22V10C**-7**s. Label each GAL as it comes out of the programmer: once programmed,
they all look the same.

| Programmed | Verified | Labelled | File (`board/gal`) | Chip type | Goes in |
|---|---|---|---|---|---|
| ☐ | ☐ | ☐ | `DECA.jed` | ATF22V10C-7 | U8 |
| ☐ | ☐ | ☐ | `DECB.jed` | ATF22V10C-7 | U9 |
| ☐ | ☐ | ☐ | `IRQ.jed` | ATF22V10C | U10 |
| ☐ | ☐ | ☐ | `MEM.jed` | ATF22V10C-7 | U27 |
| ☐ | ☐ | ☐ | `CLK.jed` | ATF22V10C-7 | U29 |
| ☐ | ☐ | ☐ | `SPI.jed` | ATF22V10C | U47 |

✎ Which programmer did you use, on what date were the ROM images built, and from which version of HydraOS? (You'll
want to know this when you program them again.)

<div class="write l2"></div>

## The chips

⚠ Wrist strap on. Power unplugged. Read the number on each chip, and the number printed on the board beside its
socket, before the chip goes in: many of them look alike (section 4.5). The notch on the chip matches the notch on
the socket.

<!-- generated: 4.5/1 -->

| Fitted | Checked | Chip | Places | How many |
|---|---|---|---|---|
| ☐ | ☐ | W65C02S (processor) | U1 | 1 |
| ☐ | ☐ | W65C22N (VIA) | U2 | 1 |
| ☐ | ☐ | W65C51N, or an R65C51 (ACIA, serial) | U3 | 1 |
| ☐ | ☐ | MAX232 (serial levels) | U5 | 1 |
| ☐ | ☐ | SST39SF040, programmed with `bios_wdc.bin` or `bios_rockwell.bin` (U3's) | U6 | 1 |
| ☐ | ☐ | HM628512 (task RAM) | U7 | 1 |
| ☐ | ☐ | ATF22V10C (GAL), programmed with `DECA.jed`, `DECB.jed`, `IRQ.jed`, `MEM.jed`, `CLK.jed`, `SPI.jed` | U8, U9, U10, U27, U29, U47 | 6 |
| ☐ | ☐ | CY7C199C (the bank registers and the vector RAM) | U16, U39, U46 | 3 |
| ☐ | ☐ | SST39SF040, programmed with `prom0.bin`, `prom1.bin`, `prom2.bin` | U31, U32, U34 | 3 |
| ☐ | ☐ | YM2151 (sound) | U38 | 1 |
| ☐ | ☐ | YM3012 (sound converter) | U41 | 1 |
| ☐ | ☐ | TL074 (op-amps) | U42 | 1 |
| ☐ | ☐ | NJM4556A (headphone amplifier) | IC1 | 1 |
| ☐ | ☐ | SP720 (protection for the I/O header) | J28 | 1 |
| ☐ | ☐ | 74F138 | U4, U24 | 2 |
| ☐ | ☐ | 74ACT08 | U11 | 1 |
| ☐ | ☐ | 74F543 | U12, U13, U14, U15 | 4 |
| ☐ | ☐ | MCP7940N (the time chip) | U22 | 1 |
| ☐ | ☐ | 74ACT541 | U17, U28, U40 | 3 |
| ☐ | ☐ | 74F541 | U18, U21, U44 | 3 |
| ☐ | ☐ | 74LS154 | U19, U23 | 2 |
| ☐ | ☐ | 74ACT245 | U20 | 1 |
| ☐ | ☐ | 74ACT157 | U25 | 1 |
| ☐ | ☐ | 74F139 | U26 | 1 |
| ☐ | ☐ | 74F157 | U45 | 1 |

<!-- end generated: 4.5/1 -->

| ☐ | Afterwards |
|---|---|
| ☐ | I looked along every chip from the side: no leg is bent under, or outside its socket. |
| ☐ | The five empty sockets are U30, U33, U35, U36 and U37, and nothing else is empty. |
| ☐ | The CR2032 cell is in BT1, its + side up. |

✎ Who made the VIA in U2, and why does it matter (section 4.5)? And is U3 a W65C51N, or an R65C51?

<div class="write l2"></div>

## The jumpers

| ☐ | Jumper | Where it goes |
|---|---|---|
| ☐ | J4 | Pins 1 and 2 (or 2 and 3, for a three-wire serial cable) |
| ☐ | J5, slot 0 fast | A jumper on it (taken off again if a card in slot 0 misbehaves) |
| ☐ | J9 | **No** jumper |
| ☐ | J31, the switch register | **No** jumpers: it's for switches of your own |

## The power, the switch, the reset button and the light

| ☐ | Connection | To |
|---|---|---|
| ☐ | The ATX supply's 24-pin plug | J11 |
| ☐ | A power switch that stays on | J10, pins 11 and 9 |
| ☐ | A reset push button | J10, pins 7 and 5 |
| ☐ | A power light: the LED's longer leg to pin 12, its shorter leg to pin 10 | J10, pins 12 and 10 |

✎ Draw J10 as you've wired it, with pin 1 marked.

<div class="space s2"></div>
