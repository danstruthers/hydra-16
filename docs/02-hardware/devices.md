# The devices

The chips on the board that do I/O, and the connectors they reach.  Each section gives the chip's port and IRQ line,
how it's wired, and which driver serves it: [chapter 4](../04-drivers/README.md) is the software side.

## Contents

1. [The VIA (65C22): timers, GPIO, I2C, SPI](#the-via-65c22)
2. [The SPI bus and its device headers](#the-spi-bus)
3. [The I2C bus](#the-i2c-bus)
4. [The ACIA (65C51) and the serial port](#the-acia-65c51-and-the-serial-port)
5. [The YM2151 and the audio path](#the-ym2151-and-the-audio-path)
6. [The clock chip](#the-clock-chip)
7. [The expansion slots](#the-expansion-slots)

---

## The VIA (65C22)
*U2, a WDC W65C22 (-14).  Port 0, `$FF00-$FF0F`; IRQ line 0, the highest priority.*

The VIA is the board's general-purpose I/O chip: two 8-bit ports, two timers, and two handshake lines on each port.
Its clock is `VIA_PHI2`, a steady 7.16 MHz whatever the CPU's speed, so its timers count 7.16 MHz in slow mode too,
and its shift register runs at 3.58 MHz ([clocks](architecture.md#clocks)).  It must be WDC's part, rated for 14 MHz:
a Rockwell R65C22 is a 4 MHz part.  (On a 1.8D board the VIA runs on the CPU's PHI2, 3.58 MHz, and a Rockwell R65C22,
which 1.8D's schematic names, works too.)  On the Hydra:

| Part of the VIA | Used for |
| :-------------- | :------- |
| **Port A**, PA0-PA1 | The I2C bus: PA0 is SCL, PA1 is SDA (bit-banged) |
| **Port A**, PA2-PA7, CA1, CA2 | General-purpose I/O, on header J27 |
| **Port B** | The SPI bus (bit-banged): its clock, data, select and device number |
| **Timer 1** | The kernel's tick: free-running, 200 interrupts a second, which drives the scheduler and the clock (its count the same at either CPU speed) |
| **Timer 2** | The serial driver's send pacing ([below](#the-acia-65c51-and-the-serial-port)) |
| **CB1, CB2**, the shift register | The SPI bus's clock and data, when the shift register runs it ([below](#the-spi-bus)): the SD cards'.  On a 1.8D board, not brought out |

**J27, the VIA port A header** (2 x 6, 2.54 mm):

| Pin | Signal | Pin | Signal |
| :-- | :----- | :-- | :----- |
| 1 | GND | 2 | +5 V (through F2) |
| 3 | PA0: `I2C_SCL` | 4 | PA1: `I2C_SDA` |
| 5 | PA2 | 6 | PA3 |
| 7 | PA4 | 8 | PA5 |
| 9 | PA6 | 10 | PA7 |
| 11 | CA1 | 12 | CA2 |

Every pin of J27, and the SPI bus's clock and data lines, pass through **J28**, an SP720 ESD protection array (a
chip in a DIP-16 socket, though the schematic calls it a connector).  It clamps static from fingers and cables to the
supply rails.  The board works without it, but fit it if anything's ever plugged into J27.

CA1 is pulled up (RN1), so it reads high with nothing on J27.  On a 1.8D board it floats, and pin 2's +5 V isn't
fused.

HydraOS serves the pins as files (in `kdev`): `/dev/gpio/0` to `/dev/gpio/7`, the whole port as `port`, `ctl` to
set each pin's direction, and `ca1`, which can interrupt ([GPIO, I2C, SPI and the clock](../04-drivers/gpio.md)).
PA0 and PA1 belong to the I2C bus, so don't use them as GPIO.

---

## The SPI bus
*VIA port B, bit-banged, or the VIA's shift register; U4 (74F138) decodes the device select, and U47 (a GAL) is the
glue between the VIA and the bus.*

| Port B bit | Signal |
| :--------- | :----- |
| PB0 | `SPI_CLK`: the clock (SCLK), through U47 |
| PB1 | `nSPI_CS`: low selects the device given by PB3-PB6 (pulled up by RN3) |
| PB2 | `SPI_MOSI`: data out, through U47 |
| PB3-PB5 | `SPI_A0-A2`: the device, 0-7 |
| PB6 | `SPI_A3`: 0 for the board's devices 0-7 (U4); 1 for devices 8-15, which a card in a slot decodes itself |
| PB7 | `SPI_MISO`: data in |

So a transfer is: set PB3-PB6 to the device, take PB1 low, clock bits out on PB2 and in from PB7 by toggling PB0,
then take PB1 high.  U4 turns `nSPI_CS` and `SPI_A0-A3` into one select line for each of the eight headers.  Every
slot carries the whole bus, `nSPI_CS` and `SPI_A0-A3` included, so a card can be devices 8-15.

**The shift register.**  The VIA's shift register can run the bus too, a byte at a time in either direction, CB1 its
clock and CB2 its data.  U47 joins them to the bus.  It keeps a copy of the VIA's ACR bit 4, the shift register's
direction, taken off the data bus as the CPU writes the ACR (`$FF0B`) and cleared by reset, as the VIA's own is; from
it, U47 sends CB2 out as `SPI_MOSI` when shifting out, and brings `SPI_MISO` in on CB2 when shifting in.  `SPI_CLK` is
PB0 and CB1 together, so with PB0 held high the shift register clocks the bus.  With the shift register off (as at
reset), the bus is port B's alone, wired as on a 1.8D board.  The shift register runs SPI mode 3 (its clock idles
high) at 3.58 MHz, half `VIA_PHI2`.  A byte starts as the CPU reads or writes SR, and neither SR nor the ACR may be
touched again until it's done: 21 of the VIA's cycles later for a byte in, 18 for one out (IFR bit 2 says so too).  The
storage driver's loops take 24 and 21, against 130-145 bit-banged.  To switch between port B's bits and the shift
register, deselect every device first.

HydraOS uses it for the SD cards ([storage](../04-drivers/storage.md#how-it-works)); `/dev/spi/N`, which sends and
receives at once, bit-bangs.  After the boot only the storage driver writes the ACR: a program that writes it itself can
spoil a card's byte.  On a 1.8D board CB1 and CB2 go nowhere, and PB0 and PB2 are the bus's clock and data themselves.

**The eight SPI device headers**, J18-J25 for devices 0-7, are each 1 x 6, 2.54 mm:

| Pin | Signal |
| :-- | :----- |
| 1 | ~CS (the device's select) |
| 2 | SCLK |
| 3 | MOSI |
| 4 | MISO |
| 5 | +5 V (through F2; on a 1.8D board, not fused) |
| 6 | GND |

**SD cards.**  An SD card goes on a header through a common SD card module, one with its own 3.3 V regulator and
level shifter: the headers give +5 V and 5 V logic, which would destroy a bare card.  Device 0 (J18) is the usual
place.  The storage driver serves a card on any device as `/dev/sd/N` (N the device, in hex) and its file system at
`/sd/N` ([storage](../04-drivers/storage.md)).  Any SPI device can also be used raw, as `/dev/spi/N`.

---

## The I2C bus
*VIA PA0 (SCL) and PA1 (SDA), bit-banged; pull-ups in RN1.*

The I2C bus goes to J27 (pins 3 and 4) and to every slot (pins 28 and 30), with its pull-ups on the board, so a device
on a card needs none of its own.  HydraOS serves it as `/dev/i2c`: its `ctl`, and a file for each device that
answers.  The board's time chip, U22, is on it at `$6F` ([below](#the-clock-chip)), and the Vera X's input controller
(the keyboard and mouse) at `$42`.

Being bit-banged, it's slow (some tens of kHz; its bit timing is counted in CPU cycles at 7.16 MHz, so in slow mode
it runs at half that, which every I2C device takes), and an I2C device can't be given an interrupt line: the board's
lines can't be masked, and a device can only be quieted by an I2C transaction, too slow for an interrupt handler.  So
I2C devices are polled.

---

## The ACIA (65C51) and the serial port
*U3, a WDC W65C51N (or a Rockwell R65C51, which 1.8D's schematic names).  Port 1, `$FF10-$FF13` (repeated through
`$FF1F`); IRQ line 1.  A slow port: each access takes a 3.58 MHz cycle.*

The serial port is the Hydra's console: everything in this book is typed at a terminal on it.

**The chip and its clock:**

* The ACIA's baud clock is **`SER_CLK`, 1.8432 MHz**, from Y2, an oscillator of its own: the frequency its baud rate
  table is made for, so every rate is exact.  Its bus clock is `IO_PHI2`, a steady 3.58 MHz, at either CPU speed.
* **On a 1.8D board** `SER_CLK` is 1.790 MHz (Y1 divided by 8), so every rate there is 2.9% slow: 9600 baud is really
  about 9,320.  Terminals and USB serial adapters accept that.
* The rates the board has are the ACIA's table's: 300, 600, 1200, 2400, 4800, 9600, 19200, and 115200 (the ACIA's
  clock divided by 16).  Both the base and HydraOS start at **9600 baud, 8 data bits, no parity, 1 stop bit**.
  HydraOS can change the rate (`echo b115200 >/dev/serctl`).
* **Flow control** is **XON/XOFF**, HydraOS's console's ([the serial
  console](../04-drivers/serial.md#the-serial-line)): with 96 bytes unread it sends XOFF, and at 32 XON (`/serctl`'s
  `x1`, as it starts; `x0` turns it off).  The base's driver has none.  It isn't RTS/CTS: the ACIA's ~CTS (J4, below)
  only lets the terminal stop the Hydra's own sending.
* DCD and DSR are tied active (to ground).
* **~RTS is always on** (low): the drivers never raise it, because the 65C51 turns its transmitter off while its ~RTS
  is high.  So the Hydra holds a terminal back with XOFF, not with RTS, and a terminal should be set to XON/XOFF, not
  to hardware flow control.
* The **WDC W65C51N** wants the BIOS ROM made for it (`bios_wdc.bin`): its transmitter's status bit and interrupt
  don't work, so the drivers time each byte instead.  A Rockwell R65C51 takes `bios_rockwell.bin`.

**Sending is paced.**  At 115200 the MAX232's slow edges (and on a 1.8D board the 2.9% error) leave the receiver
little margin, so long output sent back to back loses characters.  So the serial driver sends each byte from VIA
timer 2, not from the ACIA's "transmitter empty" interrupt: a character's time and two idle bits at 115200, one at the
other rates.  Every build does this, on either chip; timer 2 counts the VIA's steady clock, so the pacing is the same
at either CPU speed.

**The DE-9 connector** (J3, a female socket) is driven by a MAX232 (U5), and wired like a modem (DCE):

| DE-9 pin | Signal | Direction |
| :------- | :----- | :-------- |
| 2 | The Hydra transmits (ACIA TxD) | out |
| 3 | The Hydra receives (ACIA RxD) | in |
| 5 | Ground | |
| 7 | ACIA ~CTS, from the terminal's RTS (through J4) | in |
| 8 | ACIA ~RTS, to the terminal's CTS (always on) | out |
| 1, 4, 6, 9 | Not connected | |

**The cable.** A USB serial adapter's male plug goes straight into J3. An extension between them is a
**straight-through** male-to-female cable (pin 2 to pin 2, 3 to 3, and so on), not a null-modem cable.

**J4, the CTS jumper** (on a 1.8D board, J30).  The ACIA only transmits while its ~CTS is low:

* **1-2** (fit this): ~CTS comes from the line's pin 7, so the terminal's RTS can stop the Hydra.  The cable must
  carry pin 7, and the terminal must assert RTS (they do by default).
* **2-3**: ~CTS is held low: the Hydra always sends.  For a three-wire cable (pins 2, 3 and 5 only).
* With no jumper, R30 holds ~CTS low, as 2-3 does.  On a 1.8D board ~CTS floats then, and the Hydra may send nothing
  at all.
* A 1.8C board has no CTS jumper: it's always wired as 1-2, so a three-wire cable won't do.

---

## The YM2151 and the audio path
*U38, a Yamaha YM2151 (OPM).  Port 4: `$FF40` address, `$FF41` data and status (repeated through `$FF4F`); IRQ line
4.  A slow port.  Sheet `Sound`, the mixer too.*

**The chip.**  The YM2151 is an 8-channel, 4-operator FM synthesizer, the chip in many 1980s arcade machines and the
Commander X16.  It's clocked by `SND_CLK`, 3.58 MHz, its design frequency, and each CPU access to it is a slow one,
a 3.58 MHz cycle, which it's fast enough for: it couldn't keep up with a 7.16 MHz cycle.

* Writing `$FF40` selects a register; writing `$FF41` writes it.  Reading `$FF41` gives the status: bit 7 is busy,
  bits 0 and 1 are timer A's and timer B's flags.
* After a data write the chip is busy for 64 of its clocks, about 18 µs, and a write while it's busy is lost: so the
  driver checks bit 7 before each write.
* Its two timers can interrupt on line 4.  The sound driver doesn't use them for timing songs (the system's tick is
  steadier: [the quirks](quirks.md#the-ym2151s-timer-b)).
* **CT1 and CT2**, its two general-purpose outputs, are on header J9.

**The audio path:**

```
 YM2151 U38 --serial--> YM3012 U41 (DAC) --> TL074 U42 (buffers, filters) --> C21/C22 --+
                                                                                        |
 slot 0's SND_CL0 / SND_CR0 (the Vera X) ---------------------------------------------- +--> mixer IC1 --> R8/R9 --> C59/C65 --> J26
                                                                                            (NJM4556A,
                                                                                             ±12 V)
```

* The **YM3012** (U41) turns the YM2151's serial output into two analog channels, centred on its COM pin (about
  2.5 V); C75 (10 µF) is on its RB pin, as in Yamaha's circuit.  A **TL074** (U42) buffers and filters them (C76, 47 pF,
  is U42A's phase compensation, as the YM3012's pin 14 note asks).  C21 and C22 (10 µF) keep that 2.5 V out of the
  mixer.
* The **mixer** (IC1, an NJM4556A on ±12 V) is two inverting summers, one for each channel, each at unity gain (10K in,
  10K feedback, with C77 and C78, 470 pF, across the feedback: it rolls off above some 34 kHz).  Each adds two inputs:
  the YM3012's channel and **slot 0's** audio (`SND_CL0`, `SND_CR0`: the Vera X's PSG and PCM), which R28 and R29
  hold at 0 V while the slot is empty.  The other slots' audio pins aren't connected; 1.8C mixed all six slots ([the
  quirks](quirks.md#only-slot-0s-audio-is-mixed)).  **On a 1.8D board** the mixer is 1.8D's IC9, and each summer has a
  third input, the line input on **J29** (pin 1 left, pin 2 right; it has no ground pin), which 2.0A
  doesn't have.
* **Left and right are swapped** for the YM2151: the YM3012's CH1, the chip's left (bit 6, L, of register
  `$20 + ch`), goes to the mixer's right channel, and CH2, its right (bit 7, R), to the left.  So a channel the chip
  plays on the left is heard on the right: `$40` in bits 7-6 is the right speaker and `$80` the left.  The sound
  driver makes up for it (its `fmswap`, on by default, crosses the bits it writes), so its `pan CH left` is the left
  speaker.  Slot 0's audio (and 1.8D's line input) isn't swapped
  ([the quirks](quirks.md#the-ym2151s-left-and-right-swapped)).
* **The output:** through R8/R9 (33 ohms, which keep the op-amp stable into a cable and safe from a shorted plug), and
  C59/C65 (220 µF, non-polar), to the 3.5 mm stereo jack **J26**: left on the tip, right on the ring.  R10 and R11
  hold the jack's side at 0 V so a plug going in doesn't click.  The NJM4556A drives headphones (16-32 ohms) directly.
  (1.8D's numbers: C90/C91, R30/R31, C92/C93 and R32/R33.)
* **The grounds.**  The audio's ground, GNDA, meets the logic's ground once, at R1 (0 ohms) beside the YM3012.  On a
  1.8D board that's 1.8D's R29, and they meet at the ATX connector too.

The sound driver serves the YM2151 and the Vera X's PSG as one synthesizer, `/dev/snd` ([sound](../04-drivers/sound.md)).

---

## The clock chip
*U22, a Microchip MCP7940N (PDIP-8), on the I2C bus at `$6F`; Y3 its crystal, BT1 its cell.  Sheet `Clocks`.*

The time chip is the Commander X16's: a real-time clock that counts seconds to years, with 64 bytes of SRAM (`$20-$5F`)
kept by its cell, and a digital trim for its rate.

* **Its crystal**, Y3, is a 32.768 kHz tuning fork for a 6 pF load (an Abracon AB26T-32.768KHZ-6, or -6-B), with C100
  and C101 (5.6 pF C0G) its load capacitors.  They sit by U22 on a ground pour of their own, with no other tracks under
  them.
* **Its cell**, BT1, is a CR2032 in a holder: it keeps the clock (and the 64 bytes) going while the power's off.
* **Its trim** corrects the crystal's rate by up to ±129 ppm, 1 ppm a step (its register `$08`, OSCTRIM), found by
  comparing the clock with the PC's over a few days; `date trim N` sets it: a second a day is about 12 ppm, so
  `date trim 12` for a clock that loses one, `date trim -12` for one that gains one.
* **MFP**, its open-drain output, isn't connected: the clock is read, never given an interrupt line (I2C devices are
  polled, [above](#the-i2c-bus)).
* **The software:** the kernel's `RTC` call reads and writes U22's registers `$00-$07` on the I2C bus (in BCD; its ST
  and OSCRUN bits say whether it kept time).  `kdev` sets the system's clock from it as it starts, and `/dev/time`
  (`date`) sets both the system's clock and the chip's.
* **A new chip** has its oscillator and its cell both off (ST and VBATEN, 0 at power-up): setting the time once starts
  it, and turns the cell on.

Until the chip is set (or after its cell has gone flat), the clock starts at 2000-01-01 at each boot.  A 1.8D
board has no time chip, so there it always does, unless an MCP7940N is wired to its I2C bus (header J27): the software
finds one there too.

---

## The expansion slots
*J12-J17, slots 0-5: 62-pin card edge connectors, the "Hydra bus 8-bit".  Sheet `Connectors`.*

All six slots carry the same bus, except for each slot's two port selects and its two IRQ lines (and its audio pair,
of which only slot 0's reaches the mixer):

| Slot | Connector | `nIOA_S` (pin 51) | `nIOB_S` (pin 49) | `IRQA` (pin 55) | `IRQB` (pin 53) |
| :--- | :-------- | :---------------- | :---------------- | :-------------- | :-------------- |
| 0 | J12 | port 2, `$FF20` | port 3, `$FF30` | line 2 | line 3 |
| 1 | J13 | port 5, `$FF50` | port 10, `$FFA0` | line 5 | line 10 |
| 2 | J14 | port 6, `$FF60` | port 11, `$FFB0` | line 6 | line 11 |
| 3 | J15 | port 7, `$FF70` | port 12, `$FFC0` | line 7 | line 12 |
| 4 | J16 | port 8, `$FF80` | port 13, `$FFD0` | line 8 | line 13 |
| 5 | J17 | port 9, `$FF90` | port 14, `$FFE0` | line 9 | line 14 |

Slot 0's lines have the highest priority of the slots, which is why the video card goes there; the B lines of slots
1-5 have the lowest.  Slot 0's ports are also the only ones that can be fast: with J5 fitted, an access to
`$FF20-$FF3F` is an ordinary 7.16 MHz cycle, and every other slot's is a slow one ([clocks](architecture.md#clocks)).

**The pinout**, the same on every slot (`~` active low):

| Pin | Signal | Pin | Signal |
| :-- | :----- | :-- | :----- |
| 1 | GND | 2 | ~`nBROMD`: disable the paged ROM |
| 3 | ~`RESB` | 4 | D7 |
| 5 | +5 V | 6 | D6 |
| 7 | ~`NMIB` | 8 | D5 |
| 9 | +3.3 V (through F1; -5 V on a 1.8D board) | 10 | D4 |
| 11 | `BE` | 12 | D3 |
| 13 | -12 V | 14 | D2 |
| 15 | `SER_CLK` (1.8432 MHz; 1.79 MHz on a 1.8D board) | 16 | D1 |
| 17 | +12 V (through F3) | 18 | D0 |
| 19 | GND | 20 | `RDY` |
| 21 | R/~W | 22 | `SND_CLK` (3.58 MHz) |
| 23 | ~`DMAB` | 24 | `SND_CR`: audio in, right (slot 0 only) |
| 25 | ~`nIO_S`: I/O ports 1-14 | 26 | `SND_CL`: audio in, left (slot 0 only) |
| 27 | `SYNC` | 28 | `I2C_SDA` |
| 29 | `SPI_SCLK` | 30 | `I2C_SCL` |
| 31 | `SPI_MOSI` | 32 | A15 |
| 33 | `SPI_MISO` | 34 | A14 |
| 35 | ~`nSPI_CS` | 36 | A13 |
| 37 | `PHI1` | 38 | A12 |
| 39 | `PHI2` | 40 | A11 |
| 41 | `SPI_A3` | 42 | A10 |
| 43 | `SPI_A2` | 44 | A9 |
| 45 | `SPI_A1` | 46 | A8 |
| 47 | `SPI_A0` | 48 | A7 |
| 49 | ~`nIOB_S`: the slot's port B | 50 | A6 |
| 51 | ~`nIOA_S`: the slot's port A | 52 | A5 |
| 53 | ~`IRQB` | 54 | A4 |
| 55 | ~`IRQA` | 56 | A3 |
| 57 | +5 V | 58 | A2 |
| 59 | `HS_CLK` (14.318 MHz) | 60 | A1 |
| 61 | GND | 62 | A0 |

**Designing a card:**

* **Select your registers** with `nIOA_S` or `nIOB_S`: each is low for the slot's 16 bytes, only while PHI2 is high,
  with the address already steady.  Decode A0-A3 for the register.  For more than 32 bytes, decode `nIO_S` (ports
  1-14, `$FF10-$FFEF`) and A0-A7 yourself, at addresses no other card uses.
* **Interrupts:** drive `IRQA`/`IRQB` open-collector (pull low, or let go): the board pulls each line up.  Hold the
  line until the handler clears the cause, and give the card a way to be quieted from a register.
* **Timing:** a card's own accesses are slow ones: PHI2 is low for at least two ticks of Y1 (140 ns) and then high for
  one 3.58 MHz phase, about 140 ns, the bus a board at 3.58 MHz gives.  A read's data must be on the bus 10 ns before
  PHI2 falls, and a write's data is held only 10 ns after PHI2 falls, so latch it with a strobe that ends with PHI2.
  Between a card's accesses PHI2 runs at the CPU's 7.16 MHz, so **a card mustn't count PHI2 as time**: one that needs
  a steady clock (a 65C22's timers, say) takes `SND_CLK` (pin 22), whose high phases are the slow accesses' high
  phases.  Slot 0's ports with J5 get a fast cycle, PHI2 high for 70 ns.
* **`PHI1`** (pin 37) is a GAL's output (U29's, PHI2 inverted on the same tick): its highs are TTL levels (2.4 V at
  least).  A card that wants a CMOS high from it should take it through an HCT gate.  **`HS_CLK`** (pin 59) rises as
  PHI2 changes (on a 1.8D board, it falls then).
* **DMA:** a card that takes the bus with `DMAB` runs its cycles in step with `SND_CLK` (PHI2 follows it then): change
  `DMAB` just after PHI2 falls, settled within 60 ns.
* **An empty slot reads `$FF`** (the data bus's pull-ups), so software can look for a card by reading its registers.
* **Power:** +5 V, +3.3 V (pin 9, from F1: 2 A shared by the six slots), +12 V (pin 17, from F3: 0.5 A shared) and
  -12 V.  **On a 1.8D board** pin 9 is -5 V, there only with an old ATX supply, and there's no +3.3 V on the slots:
  so a card made to take -5 V from pin 9 must not go in a 2.0A slot.  And on a 1.8D board every access is at the
  CPU's one speed, PHI2 a steady 3.58 MHz (J7), with no slow accesses.

[The cards](cards.md) describes the cards made so far.
