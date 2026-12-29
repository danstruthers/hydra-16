# Building the Hydra Vera X card

How to build the card in `board/HydraVeraXCard`: solder its parts, program its keyboard and mouse controller, mount
the VERA X module on it, put it in the Hydra's slot 0, and bring it up a stage at a time.  The card is rev 0.1, the
boards made from the Gerbers of 2026-12-01 (`Gerber/HydraVeraXCard-0.1.zip`).  What the card does and why is in the
[README](README.md); this page is only the building.

Every part is through-hole.  Allow an evening for the soldering and another for programming and bringing it up.

**The first card is also the design's first test.**  The VERA X's header and its four holes are confirmed: they line
up on the made boards.  Everything else (the strobes on a real bus, the controller switching itself on, the sound
level) is tried for the first time on this card, so build it in the order below and check each stage before the next.

## Contents

1. [What you need](#what-you-need)
2. [Before you start](#before-you-start)
3. [Soldering, step by step](#soldering-step-by-step)
4. [Programming the keyboard and mouse controller](#programming-the-keyboard-and-mouse-controller)
5. [Mounting the VERA X module](#mounting-the-vera-x-module)
6. [Putting the card in slot 0](#putting-the-card-in-slot-0)
7. [Bringing it up](#bringing-it-up)
8. [If something's wrong](#if-somethings-wrong)
9. [The settings](#the-settings)

![The card, front](HydraVeraXCard-3d.png)

---

## What you need

### The parts

| Ref | Qty | Part | How to tell it | Which way round |
| :-- | :-: | :--- | :------------- | :-------------- |
| R1, R2 | 2 | 10K, 1/4 W | brown black orange (5-band: brown black black red) | either |
| R3 | 1 | 22K | red red orange (5-band: red red black red) | either |
| R4, R5 | 2 | 1K | brown black red (5-band: brown black black brown) | either |
| R6, R7 | 2 | 0-ohm link (or a wire) | one black band | either |
| R8, R9 | | **not fitted** | | |
| RN1 | 1 | 2.2K x 4, bussed, SIP-5 | marked `A222` or `4X-1-222` | **its dot to the square pad** |
| D1, D2, D3 | 3 | BAT85 Schottky diode | small glass diode | **its band to the square pad (`K`)** |
| D4-D7 | 4 | P4KE6.8CA (optional: ESD protection) | black, `6V8CA` | either (the `CA` is two-way) |
| D8 | 1 | 3 mm LED, green | | **short lead (flat side) to the square pad** |
| D9 | 1 | 3 mm LED, yellow | | **short lead (flat side) to the square pad** |
| C2-C6, C11 | 6 | 100 nF ceramic, 5 mm pitch | `104` | either |
| C7 | 1 | 1 uF ceramic, 2.5 mm pitch | `105` | either |
| C1 | 1 | 100 uF 16 V electrolytic, 6.3 mm | | **+ to the square pad**, its stripe away from it |
| C10 | 1 | 10 uF 16 V electrolytic, 5 mm | | **+ to the square pad** |
| C8, C9 | 2 | 10 uF non-polar (bipolar) electrolytic, 5 mm, 2 mm pitch | `NP` or `BP` | either |
| F1 | 1 | Resettable fuse, 0.5 A hold (Bourns MF-RHT050) | yellow disc | either |
| U1 | 1 | 74AHCT138, in a 16-pin socket | | **notch to the left, pin 1 at the square pad** |
| U2 | 1 | 74ACT00, in a 14-pin socket | | **notch to the left** |
| U3 | 1 | ATtiny861A-PU (or ATtiny861-20PU), in a 20-pin socket, programmed | | **notch to the left** |
| J2 | 1 | 2 x 13 male pin header, 2.54 mm, standard (6 mm pins) | | either (keep it square to the card) |
| J3, J4 | 2 | 6-pin mini-DIN socket, right angle: CUI (Same Sky) MD-60S | | fits one way |
| J5, J6 | 2 | 2 x 3 male pin header | | either |
| JP1-JP4 | 4 | 1 x 2 male pin header | | either |
| J7, J8 | 2 | 1 x 6 male pin header (optional: PS/2 off the card, test points) | | either |
| | 1 | Shunt (jumper), 2.54 mm | | J5 pins 1-2 |

Only the ACT and AHCT chips will do for U1 and U2: not HC, LS or HCT.  Their inputs take the bus's TTL levels, and
they are fast enough for the VERA's write strobe.

### For the module

The **VERA X 6.1** with its **2 x 13 extended header (OtterX style)** on its underside, and:

| Qty | Part |
| :-: | :--- |
| 4 | M3 x 18 mm brass hex standoff, female-female |
| 4 | M3 nylon washer, 1 mm thick |
| 8 | M3 pan-head screw, 5 or 6 mm (6 mm for the four under the card: they pass through the card and a washer) |

These are the OtterX kit's own: the module is mounted exactly as on an OtterX.

### For the controller's firmware

The X16 community's SMC firmware, release r48.0.0 or later (github.com/X16Community/x16-smc, its Releases page:
`X16-SMC_r48.0.0.zip`), and either a chip programmer that does the ATtiny861 (a TL866 or T48), or an AVR ISP
programmer (a USBasp, or an Arduino Uno as ISP) for the card's ISP header, J6.

### Tools

A temperature-controlled iron, 0.7-1 mm solder, flush cutters, a multimeter, and a strip of Kapton (or masking)
tape.  A scope or a logic probe for stage 2 of the bring-up helps, but isn't required.

---

## Before you start

1. **Look the board over** against the drawings below: no damaged pads, and the fingers along the bottom clean and
   gold.
2. **Tape over the gold fingers** (the edge connector).  Solder or flux on a finger spoils the contact with the slot,
   and one splash is easy to miss.  Leave the tape on until you've cleaned the board.
3. **Check for a short**: from J2's pin 3 (+5 V, the second pad down on the left of J2) to pin 4 (GND, beside it).
   The meter should read open (megohms).  The two pads are the card's supply; a short here on a bare board is a
   board fault.
4. The ATtiny861 and the 74ACT/AHCT chips are static-sensitive: touch something earthed before handling them, and
   leave them in their tubes until their stage of the bring-up.

The drawings show the card's front (its part side) with the edge connector at the bottom and the back panel's end on
the right, as you'll hold it.  In each one **orange** is that step's parts, **blue dashed** optional ones, **grey** the
parts already done.  A ring marks pin 1, a `K` a diode's cathode, a `+` an electrolytic's positive lead: always the
**square pad**.

---

## Soldering, step by step

Lowest parts first, so the board lies flat on the bench each time.  Bend each lead out a little on the back to hold
the part, solder, and trim.

### Step 1: the resistors

![Step 1: the resistors](guide/step1-resistors.png)

* **R1, R2**: 10K.  **R3**: 22K.  **R4, R5**: 1K.  Either way round.
* **R6, R7**: 0-ohm links, or a bit of trimmed lead.  They set the VERA's sound level: as built, its own level
  ([The settings](#the-settings) has the others).
* **R8, R9**: leave the holes empty.

A meter on each resistor before it goes in is quicker than reading 5-band colours.

### Step 2: the diodes

![Step 2: the diodes](guide/step2-diodes.png)

* **D1, D2, D3**: BAT85.  **The band goes to the square pad**, the end marked `K` on the board.  D1 is the
  interrupt's, D2 and D3 the keyboard's reset and NMI; one in backwards is a fault that's hard to find later.
* **D4-D7** (optional): P4KE6.8CA, ESD protection for the PS/2 lines.  Either way round.  If you leave them out, leave
  the holes empty.

### Step 3: the resistor network and the chip sockets

![Step 3: the sockets](guide/step3-sockets.png)

* **RN1**: 2.2K x 4.  **Its dot (pin 1) goes to the square pad**, the left end.  It's the four PS/2 lines' pull-ups;
  backwards, it pulls them to the wrong pin.
* **U1** (16 pins), **U2** (14 pins), **U3** (20 pins): sockets, **notch to the left**, matching the outline.  Solder
  two opposite corner pins, check the socket is flat on the board, then the rest.

Don't put the chips in yet.

### Step 4: the ceramic capacitors

![Step 4: the ceramic capacitors](guide/step4-capacitors.png)

* **C2, C3, C4, C5, C6, C11**: 100 nF (`104`).  **C7**: 1 uF (`105`), the one with its leads close together.
  Either way round.

C7 (with R3) delays the controller's "power good" signal by about 20 ms after it switches on, as its firmware
expects of a power supply.

### Step 5: the LEDs and the small headers

![Step 5: the LEDs and headers](guide/step5-leds-headers.png)

* **D8**: the green LED (`KBD`: the keyboard and mouse are running).  **D9**: the yellow (`ACT`).  **The short lead,
  the flat side of the rim, goes to the square pad.**  Stand them at the height you like: they're at the card's top
  edge, to be seen from above.
* **J5** (2 x 3: the controller's buttons) and **J6** (2 x 3: its ISP header).
* **JP1, JP2** (`VERA SCL`, `VERA SDA`) and **JP3, JP4** (`KBD RESET`, `KBD NMI`): 1 x 2 headers.
* **J7** (PS/2 lines, for sockets off the card) and **J8** (test points: GND, PHI2, CS, RD, WR, IRQ) are optional.
  J8 is worth fitting for the first card.

For a header, solder one pin, check it stands square, reheat that pin to straighten it if not, then the rest.

### Step 6: J2, the electrolytics and the fuse

![Step 6: J2 and the electrolytics](guide/step6-j2-electrolytics.png)

* **J2**: the 2 x 13 header for the module.  **It must be straight and square to the card**, or the module won't sit
  flat.  Solder two pins at opposite corners, check it from two sides, and only then the other 24.  (Or fit the
  standoffs first and use the module to hold J2 straight while you solder it from the back: see
  [Mounting the VERA X module](#mounting-the-vera-x-module).)
* **C1** (100 uF) and **C10** (10 uF): **the + lead to the square pad (`+`)**; the stripe on the can is the minus
  side.
* **C8, C9**: 10 uF non-polar.  Either way round.  Check they really are non-polar (`NP` or `BP`): an ordinary
  electrolytic here is backwards half the time.
* **F1**: the 0.5 A resettable fuse.  Either way.

### Step 7: the PS/2 sockets

![Step 7: the PS/2 sockets](guide/step7-ps2.png)

* **J3** (the keyboard, at the top) and **J4** (the mouse): press each in until it sits flat, its face along the card's
  back edge.  Solder the six pins and the shield's tab; the tab takes a good deal of heat.

Last: take the tape off the fingers, clean the flux off the back with isopropyl alcohol, and look over every joint.
Repeat the short check (J2 pin 3 to pin 4): it should still read high (with C1 in, it climbs as the meter charges it).

---

## Programming the keyboard and mouse controller

U3 is the Commander X16's SMC: an ATtiny861 running the X16 community's firmware, unchanged.  It has to be
programmed once, with the fuses below, before it goes in the card.  Two ways:

**In a chip programmer** (a TL866 or T48, with its own software): choose the ATtiny861 (or 861A), load
`firmware_with_bootloader.hex` from the release's zip, set the fuses **low `F1`, high `D4`, extended `FE`**, and
program.  Then put it in U3's socket, notch to the left.

**On the card, through J6** (a standard 6-pin AVR ISP header: pin 1, MISO, at the square pad):

1. The card **out of the Hydra** and **without the module** (the programmer powers the card).  U3 in its socket; U1
   and U2 may be in or out.
2. The programmer's cable on J6, its pin 1 (the red stripe or the arrow) to the square pad.
3. The fuses first, then the firmware, with avrdude.  With a USBasp:

   ```
   avrdude -c usbasp -p attiny861 -U lfuse:w:0xF1:m -U hfuse:w:0xD4:m -U efuse:w:0xFE:m
   avrdude -c usbasp -p attiny861 -U flash:w:firmware_with_bootloader.hex:i
   ```

   With an Arduino Uno as ISP, `-c stk500v1 -P <its port> -b 19200` in place of `-c usbasp` (the firmware's own guide,
   `doc/recovery-with-arduino.md` in the repository, walks through it).

**Don't change the fuse values.**  `F1` runs the chip from its own 16 MHz clock; another value can leave it waiting
for a crystal the card hasn't got, and then only a high-voltage programmer brings it back.

Then put the **shunt on J5's pins 1-2**: the left-hand pair, over the `PWR` label.  It holds the controller's power
button down, so it switches itself on a second after power-up.  Without it the keyboard and mouse never start.

---

## Mounting the VERA X module

The module stands on the card the way it stands on an OtterX: on four brass standoffs, 19 mm above the card, its
socket plugged onto J2.  Its VGA socket faces the back panel, beside the PS/2 sockets, and its SD card slot is along
the top.

![Where the module sits](guide/mount-top.png)

![The stack from the side](guide/mount-side.png)

**The stack**, from the card up:

* **On the card**: J2, a plain 2 x 13 male header (the OtterX's J1 is the same part).
* **Under each standoff, a 1 mm nylon washer**, on the card's front.  The washers bring the standoffs to the height
  the module's extended socket is made for (18 mm + 1 mm = 19 mm, as the OtterX's), and they keep the brass off the
  card's copper.  They go on the card's side so they stay with the card when the module comes off.
* **Four M3 x 18 mm brass standoffs**, held by M3 screws from the back of the card.  The board has no copper under the
  screw heads.
* **The module**, its 2 x 13 extended socket plugged onto J2, held by four M3 screws from the top.

**To mount it:**

1. Do this after [stage 3 of the bring-up](#bringing-it-up), so the card's own parts are proven first.
2. Put a washer on each of the four holes around the module's area (on the front), stand a standoff on it, and screw
   it from the back.  Firm, not tight.
3. Hold the module over the card, parts up, **its VGA socket toward the PS/2 sockets' end** and its SD card slot
   along the card's top edge.  Only one way puts its four holes over the four standoffs, and its socket's pin 1 (SCL)
   over J2's square pad.
4. Lower it straight onto J2 and press it home evenly, both ends together, until it rests on the standoffs.  If the
   header bottoms out before the module meets all four standoffs (or the module meets them first and the header
   isn't home), don't force it: a washer more or less under a standoff evens it out.
5. The four top screws, gently and in turn: the module mustn't bow.
6. Look under it from each side: nothing on the module touches anything on the card.  The tallest parts under it are
   the PS/2 sockets (12.8 mm) and F1; the module's own underside headers, if it has them, hang over a part of the
   card kept clear for them.

**To take it off**: the four top screws out, then lift it straight up, rocking it gently end to end.  The standoffs and
washers stay on the card.

A tip for J2: if it isn't soldered yet, fit the standoffs, put J2 in its holes, plug the module onto it and screw the
module down; then solder J2 from the back of the card.  The module holds J2 exactly where its socket wants it.

---

## Putting the card in slot 0

![The card in slot 0, from above](guide/slot0-from-above.png)

* **Slot 0 only** (J12: the innermost slot, beside the CPU).  In any other slot its registers, interrupt and sound are
  the wrong ones.
* **The Hydra switched off** whenever the card goes in or comes out.
* **The card's parts face the CPU** (away from slot 1), and **its PS/2 and VGA end goes toward the back panel**, the
  edge with the serial port and the audio jack.  The slot isn't keyed: the card would go in the other way round, and
  that puts the supply on the wrong pins.
* Press it down evenly until its shoulders sit on the connector.  With the module on, look along the slot: the
  module's lower edge stands about 16 mm above the main board, clear of the chips beside slot 0.
* The card has no bracket yet.  With the module on, don't let the VGA cable lever the card: hold the module while
  plugging the cable in, and support the cable.

---

## Bringing it up

A stage at a time; if one fails, see [If something's wrong](#if-somethings-wrong) before going on.  The software needs
nothing new: the Hydra finds the card itself.  Commands are typed at the Hydra's shell, over the serial terminal until
the screen comes up.

**Stage 1: no chips, no module.**  Card in slot 0, Hydra on.

* The Hydra starts as it does without the card (its banner on the serial terminal).
* About 5 V from J2 pin 3 to pin 4, and on J7 pin 1 (the PS/2 supply, through F1) if J7 is fitted.
* Both LEDs off.

**Stage 2: U1 and U2.**  Hydra off, the two chips in (notch to the left), Hydra on.

* It still starts as before.
* In HyBASIC: `10 POKE 65313,85: X=PEEK(65313): GOTO 10`, then `RUN` (Ctrl-C stops it).  On J8, with a scope or logic
  probe: **CS** (pin 3) pulses on every pass, **WR** (pin 5) on the POKE, **RD** (pin 4) on the PEEK, each only while
  **PHI2** (pin 2) is high.  The loop touches `$FF21`, the VERA's second register.

**Stage 3: U3** (programmed), J5's shunt on pins 1-2.  Hydra off, U3 in, Hydra on.

* **D8 (green) lights about a second after power-up**: the controller has switched itself on.
* `ls /dev/i2c` lists `42`: the controller is on the I2C bus.
* `ps` shows `kdev` in the state `sleep` (looking at the controller), not `idle`.

**Stage 4: the module.**  Hydra off; [mount the VERA X](#mounting-the-vera-x-module); a VGA monitor on it; Hydra on.

* The console comes up on the monitor as well as the serial terminal.
* `cat /dev/vid/ctl` starts `vera 47.0.2` (or a later version: the module's gateware).
* `echo border 4 >/dev/vid/ctl` colours the border.
* `echo note 8 69 >/dev/sndctl` plays an A from the VERA's PSG through the Hydra's audio jack; `echo off 8
  >/dev/sndctl` stops it.

**Stage 5: the keyboard and mouse.**  Hydra off, the PS/2 keyboard in J3 (the top socket) and the mouse in J4; Hydra
on.  Plug them in with the power off: the controller starts them as it switches on.

* The keyboard's Num Lock light comes on as the controller starts it.  Keys typed reach the shell, on the screen.
* `cat /dev/vid/mouse` prints a line each time the mouse moves, and the pointer follows it on the screen (Ctrl-C ends
  it).

**Stage 6: the sound level.**  Play something using both sound chips: `play /sd/0/songs/vera.mml` (from the Hydra's SD
card image).  If the VERA is far louder than the YM2151, change R6-R9 ([The settings](#the-settings)).

---

## If something's wrong

| What you see | Look at |
| :----------- | :------ |
| The Hydra doesn't start with the card in | Is the card the right way round, its parts toward the CPU?  Take the chips out: if it starts then, a chip is in backwards or wrong; if not, look for a solder bridge, especially along J2 and the fingers' tracks. |
| No CS pulses (stage 2) | U1 the right way round, and a 74AHCT138 (not HC).  Its pins 1-3 (A5-A7) and 4 (nIO_S) from the fingers. |
| CS pulses but no RD or WR | U2 the right way round, and a 74ACT00. |
| No screen, no `/dev/vid` (stage 4) | The module fully home on J2.  5 V at J2 pin 3.  J2 pin 14 (the module's reset) high once the Hydra is running.  The monitor on the module's VGA socket, and on. |
| D8 never lights (stage 3) | U3 programmed, with the fuses `F1 D4 FE`.  The shunt on J5 pins 1-2 (the `PWR` pair).  C7 is 1 uF (`105`) and R3 22K.  With a meter: U3 pin 13 goes low a second after power-up, and pin 17 follows it high some 20 ms later. |
| No `42` in `/dev/i2c` | U3 in, the right way round.  JP1 and JP2 open.  U3 pins 1 and 3 (SDA, SCL) to the fingers. |
| `42` there, but no keys | D8 lit?  If not, as above.  5 V on the PS/2 socket's supply (J7 pin 1).  RN1's dot to the square pad.  The keyboard plugged in before power-up. |
| The Hydra keeps resetting, or never leaves reset | JP3 fitted without J5's shunt: take JP3 off. |
| The sound is too loud or too quiet | R6-R9 ([The settings](#the-settings)). |

---

## The settings

| Where | As built | What it does |
| :---- | :------- | :----------- |
| **J5 pins 1-2** (`PWR`) | **shunt on** | Holds the controller's power button: it switches itself on at power-up.  Pins 3-4 (`RST`) and 5-6 (`NMI`) are for push buttons, **never shunts** (a held reset button starts the controller's firmware-recovery mode). |
| **JP1, JP2** (`VERA SCL`, `VERA SDA`) | open | Put the module's own I2C pins on the Hydra's I2C bus.  Leave open. |
| **JP3** (`KBD RESET`) | open | Fitted: Ctrl+Alt+Del resets the Hydra, and the controller holds it in reset at power-up until it's on (about 1.5 s).  **Only with J5's shunt on**, or the Hydra never starts. |
| **JP4** (`KBD NMI`) | open | Fitted: Ctrl+Alt+PrtScr is an NMI (the kernel ignores NMIs today). |
| **R6, R7** and **R8, R9** | 0-ohm links; not fitted | The VERA's sound level into the mixer.  0-ohm and nothing: its own level.  10K and nothing: a half.  10K and 4.7K: about a quarter. |
