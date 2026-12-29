# Unit 3. Power, ROMs and Chips

> **THIS STAGE:** Manual: sections 4.3 to 4.6, and 4.8. The board gets power for the first time *before* any chip
> is in it. Then you program the ROM chips and the GALs, put every chip into its socket, and put the battery in its
> holder.

> **YOUR TEAM:** The power test has four measurements, so take one each. Before the power goes on, somebody else counts
> the pins too, and says whether the probe is on the right one. At the programmer and the sockets, one of you does the
> job, and one reads the numbers aloud and checks. Swap at every row.

## The power test

⚠ No chips in the sockets yet. If something is wrong with the power, this is when you want to find out.

**Before you connect the power supply** (section 4.3):

| Check | What we measured | Measured by |
|---|---|---|
| The resistance from pin 8 to pin 21 of U1's socket. It should be *more* than about 100 ohms. | | |

✎ If the reading was close to zero, what did you find?

<div class="write l2"></div>

**Connect the power supply and a switch now** (section 4.8). The supply goes to J11, and a switch to J10, pins 11
and 9. As you connect them, tick their two rows in "The power, the switch, the reset button and the light", at the
end of this unit. Then switch on:

| Red probe on | Should read | What we measured | Measured by |
|---|---|---|---|
| U1 socket, pin 8 | +4.75 to +5.25 V | | |
| U42 socket, pin 4 | about +12 V | | |
| U42 socket, pin 11 | about −12 V | | |

| ☐ | And |
|---|---|
| ☐ | Nothing got hot, and nothing smells of burning. |
| ☐ | The power light lights, if you've wired one. |
| ☐ | The power is switched off again, **and unplugged**, before we go on. |

> **SIGNED:** The power test was done with safety glasses on, faces back from the board, and an adult there.
>
> <p class="fields">1 <span></span> 2 <span></span></p>
>
> <p class="fields">3 <span></span> 4 <span></span></p>
>
> <p class="fields">Adult <span></span> Date <span class="short"></span></p>

## The ROM chips and the GALs

Skip this if your ROM chips and GALs came programmed and labelled (section 4.4).

⚠ First look at the serial chip, U3, because there are two kinds. The kernel ROM, U6, has a file for each kind:
`bios_wdc.bin` for a WDC W65C51N, and `bios_rockwell.bin` for a Rockwell R65C51 (section 4.4). The paged ROM's files
are the same for both.

| ☐ | Check |
|---|---|
| ☐ | U3 is a ________________, so U6's file is ________________. |

| Programmed | Verified | Labelled | By | File | Chip type | Goes in |
|---|---|---|---|---|---|---|
| ☐ | ☐ | ☐ | | `bios_wdc.bin` or `bios_rockwell.bin` | SST39SF040 (PLCC) | U6 |
| ☐ | ☐ | ☐ | | `prom0.bin` | SST39SF040 | U31 |
| ☐ | ☐ | ☐ | | `prom1.bin` | SST39SF040 | U32 |
| ☐ | ☐ | ☐ | | `prom2.bin` | SST39SF040 | U34 |
| ☐ | ☐ | ☐ | | `gamerom.bin`, the game ROM chip | SST39SF040 | U36 |

⚠ U8, U9, U27 and U29 must be ATF22V10C**-7**s. Label each GAL as it comes out of the programmer, because the six
look exactly alike once they're programmed. Their files are in the folder `board/gal`.

| Programmed | Verified | Labelled | By | File | Chip type | Goes in |
|---|---|---|---|---|---|---|
| ☐ | ☐ | ☐ | | `DECA.jed` | ATF22V10C-7 | U8 |
| ☐ | ☐ | ☐ | | `DECB.jed` | ATF22V10C-7 | U9 |
| ☐ | ☐ | ☐ | | `IRQ.jed` | ATF22V10C | U10 |
| ☐ | ☐ | ☐ | | `MEM.jed` | ATF22V10C-7 | U27 |
| ☐ | ☐ | ☐ | | `CLK.jed` | ATF22V10C-7 | U29 |
| ☐ | ☐ | ☐ | | `SPI.jed` | ATF22V10C | U47 |

✎ Which programmer did you use? On what date were the ROM images built, and from which version of HydraOS? You'll
want to know this when you program them again.

<div class="write l2"></div>

## The chips

⚠ Wrist strap on. Power unplugged. Many of the chips look alike (section 4.5). So before each chip goes in, read the
number on it, and the number printed on the board beside its socket. The notch on the chip matches the notch on the
socket.

<!-- generated: 4.5/1 -->

| Fitted by | Checked by | Chip | Places | How many |
|---|---|---|---|---|
| | | W65C02S (processor) | U1 | 1 |
| | | W65C22N (VIA) | U2 | 1 |
| | | W65C51N, or an R65C51 (ACIA, serial) | U3 | 1 |
| | | MAX232 (serial levels) | U5 | 1 |
| | | SST39SF040, programmed with the kernel ROM for U3's chip: `bios_wdc.bin` or `bios_rockwell.bin` | U6 | 1 |
| | | HM628512 (task RAM) | U7 | 1 |
| | | ATF22V10C (GAL), programmed with `DECA.jed`, `DECB.jed`, `IRQ.jed`, `MEM.jed`, `CLK.jed`, `SPI.jed` | U8, U9, U10, U27, U29, U47 | 6 |
| | | CY7C199C (the bank registers and the vector RAM) | U16, U39, U46 | 3 |
| | | SST39SF040, programmed with `prom0.bin`, `prom1.bin`, `prom2.bin` | U31, U32, U34 | 3 |
| | | SST39SF040, programmed with `gamerom.bin` (the game ROM chip) | U36 | 1 |
| | | YM2151 (sound) | U38 | 1 |
| | | YM3012 (sound converter) | U41 | 1 |
| | | TL074 (op-amps) | U42 | 1 |
| | | NJM4556A (headphone amplifier) | IC1 | 1 |
| | | SP720 (protection for the I/O header) | J28 | 1 |
| | | 74F138 | U4, U24 | 2 |
| | | 74ACT08 | U11 | 1 |
| | | 74F543 | U12, U13, U14, U15 | 4 |
| | | MCP7940N (the time chip) | U22 | 1 |
| | | 74ACT541 | U17, U28, U40 | 3 |
| | | 74F541 | U18, U21, U44 | 3 |
| | | 74LS154 | U19, U23 | 2 |
| | | 74ACT245 | U20 | 1 |
| | | 74ACT157 | U25 | 1 |
| | | 74F139 | U26 | 1 |
| | | 74F157 | U45 | 1 |

<!-- end generated: 4.5/1 -->

| ☐ | Afterwards |
|---|---|
| ☐ | We looked along every chip from the side. No leg is bent under, or outside its socket. |
| ☐ | The four empty sockets are U30, U33, U35 and U37, and nothing else is empty. |
| ☐ | The CR2032 cell is in BT1, with its + side up. |

✎ Who made the VIA in U2, and why does it matter (section 4.5)? And is U3 a W65C51N, or an R65C51?

<div class="write l2"></div>

## The jumpers

| ☐ | Jumper | Where it goes |
|---|---|---|
| ☐ | J4 | Pins 1 and 2. For a three-wire serial cable, pins 2 and 3. |
| ☐ | J5, slot 0 fast | A jumper on it. Take it off again if a card in slot 0 misbehaves. |
| ☐ | J9 | **No** jumper |
| ☐ | J8, the switch register | **No** jumpers. It's for switches of your own. |

## The power, the switch, the reset button and the light

| ☐ | Connection | To |
|---|---|---|
| ☐ | The ATX supply's 24-pin plug | J11 |
| ☐ | A power switch that stays on | J10, pins 11 and 9 |
| ☐ | A reset push button | J10, pins 7 and 5 |
| ☐ | A power light. The LED's longer leg goes to pin 12, and its shorter leg to pin 10. | J10, pins 12 and 10 |

✎ Draw J10 as you've wired it, with pin 1 marked.

<div class="space s2"></div>

<p class="fields">Unit 3 finished on <span class="short"></span> Hours <span class="short"></span> Looked over by <span class="short"></span> Adult's initials <span class="short"></span></p>
