# Unit 2. Programming the Chips

> **THIS STAGE:** Manual: Chapter 4. It needs no soldering iron and no board, so do it on any day when the bench is
> busy. But finish it before Unit 4, because that's when the chips go in.

> **YOUR TEAM:** Work in pairs. One is at the PC. The other handles the chips, reads both names aloud, and writes the
> label. Swap at every row, so that each of you programs at least one ROM chip and one GAL.

## Before you start

| ☐ | Check |
|---|---|
| ☐ | The programmer is plugged in, and its software finds it. We have the PLCC-32 adapter. |
| ☐ | We have the files: the folders `hydra-os/bin` and `board/gal`. |
| ☐ | Whoever handles the chips has a wrist strap on. |

✎ Which programmer is it? Which version of HydraOS are the files from, and what's their date? You'll want to know this
when you program the chips again.

<div class="write l2"></div>

## What's in the file?

Load `bios_wdc.bin`, and look at the buffer (section 4.2). Take one question each.

✎ How many bytes long is it, in hex? What are its first two bytes?

<div class="write"></div>

✎ What are the two bytes at 00FFC? Which address do they make, and what happens at that address?

<div class="write l2"></div>

✎ Find a part of the file that's all FF. What does FF mean in a flash chip?

<div class="write"></div>

## The ROM chips

⚠ First read the number on the main board's serial chip, U3. U6 has a file for each kind (section 4.4).

| ☐ | Check |
|---|---|
| ☐ | Our U3 is a ________________, so U6's file is ________________. |

Write initials under **By** and **Checked by**. The checker sees the software say that the chip verified, and reads the
label. They're never the same person.

| File | Chip type | Goes in | Verified | Labelled | By | Checked by |
|---|---|---|---|---|---|---|
| `prom0.bin` | SST39SF040 | U31 | ☐ | ☐ | | |
| `prom1.bin` | SST39SF040 | U32 | ☐ | ☐ | | |
| `prom2.bin` | SST39SF040 | U34 | ☐ | ☐ | | |
| `bios_wdc.bin` or `bios_rockwell.bin` | SST39SF040 (PLCC) | U6 | ☐ | ☐ | | |
| `gamerom.bin`, if you want the game | SST39SF040 | U36 | ☐ | ☐ | | |

## The GALs

⚠ They're all ATF22V10C**-7**s, and they look exactly alike once they're programmed. Label each one before you put it
down.

| File | Goes in | Verified | Labelled | By | Checked by |
|---|---|---|---|---|---|
| `DECA.jed` | U8 | ☐ | ☐ | | |
| `DECB.jed` | U9 | ☐ | ☐ | | |
| `IRQ.jed` | U10 | ☐ | ☐ | | |
| `MEM.jed` | U27 | ☐ | ☐ | | |
| `CLK.jed` | U29 | ☐ | ☐ | | |
| `SPI.jed` | U47 | ☐ | ☐ | | |

## Think like a GAL

This is one of U27's equations (section 4.6). WOE is 1 when a memory card must put a byte on the data lines.

```text
WOE  = PHI2 & RWB & A15 & !A14 & !A13 ;
```

Each of you takes a row. PHI2 is 1 in all of them. Write the three address bits, and then WOE. Then swap, and check
each other's.

| Who | What the processor does | RWB | A15 | A14 | A13 | WOE |
|---|---|---|---|---|---|---|
| | Reads the byte at $8000 | | | | | |
| | Writes a byte to $8000 | | | | | |
| | Reads the byte at $A000 | | | | | |
| | Reads the byte at $1FFF | | | | | |

✎ What would happen in the Hydra if somebody put `DECA`'s chip in U27's socket?

<div class="write l2"></div>

## The keyboard's controller

The ATtiny861 is for the Vera X's carrier card (section 4.7).

⚠ Stop before you press the button. One of you reads the three fuses aloud from the screen. An adult checks them.

| Fuse | It must be | On the screen | Read back from the chip |
|---|---|---|---|
| Low | F1 | | |
| High | D4 | | |
| Extended | FE | | |

| ☐ | Check |
|---|---|
| ☐ | An adult saw the three fuses on the screen, before the chip was programmed. |
| ☐ | The chip verified, and it's labelled: SMC, card U3. |

<p class="fields">Release of the firmware: r <span class="short"></span> Programmed by <span class="short"></span> Adult's initials <span class="short"></span></p>

## All the chips, together

| ☐ | Check |
|---|---|
| ☐ | We have four labelled ROM chips (five with the game ROM chip), six labelled GALs, and one labelled ATtiny861. |
| ☐ | No two labels are the same. |
| ☐ | They're all back in their anti-static foam. |

✎ Did any chip fail to verify? What did you do about it?

<div class="write l2"></div>

<p class="fields">Unit 2 finished on <span class="short"></span> Hours <span class="short"></span> Looked over by <span class="short"></span> Adult's initials <span class="short"></span></p>
