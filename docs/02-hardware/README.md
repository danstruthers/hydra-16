# 2. The hardware

This chapter is the Hydra-16's board, from the outside in.  It starts with how the board works as a whole: what the
processor sees at each address, and which chips make each part of that happen.  Then come the devices on the board, the
parts you need to build one, how to build it and bring it up, where everything is on the board, what it does that you
wouldn't expect, and the cards that plug into it.

It describes **board revision 1.9A**, the schematic in `board/` (`board/hydra-16.kicad_sch` and its sheets; KiCad 9),
with 1.9A's part numbers.  1.9A is designed and routed but not yet made (December 2026); the board in use is a 1.8D.
The two have the same addresses, registers and interrupts, so the same ROMs and software are meant for both: 1.9A puts
the glue logic in four programmable chips, swaps the hard-to-find 74LS219s for static RAMs, and fixes what a review of
1.8D found.  Where a 1.8D board differs in something you'd build, program or see, a short note says so ("on a 1.8D
board, ..."), and a 1.8D part is named with its own number ("1.8D's U48").  [The
quirks](quirks.md#what-changed-from-18d-to-19a) list what changed (1.8C to 1.8D, too), and `board/CHANGES-1.9A.md` has
the designer's whole account.

Reference designators (U25, J18, R28) are the schematic's.  The registers' names (`T_REGISTER`, `VIA_T1CL`, ...) are
those of `base/include/hw.inc`, which every program on the Hydra includes.

## Contents

1. [The architecture](architecture.md): how the board works, part by part.
   * [The memory map](architecture.md#the-memory-map) and [the pseudo-registers `T`, `U`, `V`, `W`](architecture.md#the-pseudo-registers-t-u-v-w)
   * [Task RAM and the bank registers](architecture.md#task-ram-and-the-bank-registers), [the RAM window](architecture.md#the-ram-window),
     [the paged ROM](architecture.md#the-paged-rom), [the BIOS ROM](architecture.md#the-bios-rom)
   * [I/O space](architecture.md#io-space), [interrupts](architecture.md#interrupts), [clocks](architecture.md#clocks),
     [reset, power and the bus](architecture.md#reset-power-and-the-bus)
2. [The devices](devices.md): the VIA and its GPIO, I2C and SPI buses, the ACIA and the serial port, the YM2151 and the
   audio path, the clock chip, the expansion slots.
3. [The parts](parts.md): every part on every board, generated from the schematics, with what to buy.
4. [Building it](building.md): assembly, the first power-up, programming the ROMs, POST, the hardware test, and finding
   faults.
5. [The board layout](layout.md): a drawing of each board, where each part is, and the connectors' pins.
6. [The quirks](quirks.md): what the board does that you wouldn't expect, and what changed from 1.8C to 1.8D and from
   1.8D to 1.9A.
7. [The cards](cards.md): the memory daughter card, the bus breakout card, and the Vera X video card.

## The board in one picture

```
                    +-----------------------------------------------------------+
  ATX power  ----> | J11  power, fuses (F1-F3), reset (U43), clocks (Y1, U22)  |
  front panel ---> | J10                                                       |
                    |                                                           |
  serial (DE-9) <->| J3  ACIA U3 + MAX232 U5         VIA U2  ---> J27 GPIO/I2C |
                    |                                   |                       |
                    |  CPU U1 (W65C02S)                 +--> SPI glue U47 -----+--> SPI J18-J25 (SD)
                    |    |                                                      |
                    |  buffers U18, U20, U44, U47 --- the system bus -----------+--> slots J12-J17
                    |    |                                                      |
                    |  decode (U8, U9, U11, U19, U21)                           |
                    |    |                                                      |
                    |  T U V W registers (U12-U15)   bank registers (U16, U39)  |
                    |    |                              |                       |
                    |  task RAM U7   shared RAM U25,U27-U29   memory cards J1/J2 |
                    |  BIOS ROM U6   paged ROM U30-U37                          |
                    |  IRQ encoder U10 + vector RAM U46                         |
                    |  YM2151 U38 -> YM3012 U41 -> TL074 U42 -> mixer IC1 -> J26 audio out
                    +-----------------------------------------------------------+
```

[The board layout](layout.md) has the real drawing, made from the PCB.
