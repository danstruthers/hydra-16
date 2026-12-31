# Chapter 7. Building the Vera X Card

Your Hydra works. It talks to your PC through a cable, and that's all it can do so far. In this chapter you'll give it
a screen, a keyboard and a mouse of its own.

> **IN THIS CHAPTER:** You'll solder the Vera X's carrier card, put it in slot 0, and bring it to life one stage at a
> time. Then you'll mount the video module on it, and type at the Hydra's own keyboard. **You need:** a Hydra that
> starts (Chapter 6), the carrier card's kit, its programmed chip (section 4.7), a VERA X module with its four
> standoffs, a VGA monitor, and a PS/2 keyboard and mouse. Allow about three hours.

> **CAUTION:** You can solder the card whenever you like. But don't put it in the Hydra until the Hydra works *without*
> it. Then, if something goes wrong, you know that the fault is in the card.

## 7.1 Two boards, one card

The Vera X is made of two boards, one on top of the other:

* The **VERA X module** makes the picture. It comes ready-made, with parts far too small to solder by hand. It was
  designed for the Commander X16.
* The **carrier card** joins it to the Hydra. It plugs into expansion slot 0. You solder all of it. It also has the
  sockets for the keyboard and the mouse, and the little computer that listens to them.

The carrier card is a much smaller job than the main board: **163 joints**, and every part goes through a hole. It has
three chips, all in sockets:

| Chip | What it is | Its job |
|---|---|---|
| U1 | 74AHCT138 | Notices when the processor is calling the VERA, by its address |
| U2 | 74ACT00 | Tells the VERA whether it's a read or a write, and when |
| U3 | ATtiny861, programmed | Reads the keyboard and the mouse, and passes them to the Hydra |

Appendix I has the full list of its parts, with a box to tick beside each one.

> **CAUTION:** U1 must be a 74**AHCT**138, and U2 a 74**ACT**00. A 74HC, 74HCT or 74LS chip with the same number fits
> the socket, but it's too slow, or it doesn't understand the main board's signals.

## 7.2 Before you solder

Lay the card in front of you with its gold contacts at the bottom. The side with the printing on it is the front, and
every part goes on it. The sockets for the keyboard and the mouse will be at the right.

1. **Put tape over the gold contacts,** front and back. Masking tape will do. One splash of solder there spoils the
   contact with the slot, and it's easy to miss. The tape stays on until the card is clean.
2. **Look the bare card over.** Are any pads damaged?
3. **Find the holes that stay empty.** The card has places for some parts that you don't need: D4 to D7, J7, J8, R8 and
   R9. They have no parts in the kit.
4. **Check for a short circuit.** Find the two long rows of holes marked J2. The first hole, at the top left, has a
   square pad. Just below it is pin 3, which is the card's +5 V, and to the right of that is pin 4, which is ground.
   Measure the resistance between those two. It should be too high for the meter to show.

> **TIP:** On this card a square pad always means the same thing: pin 1, or the *plus* of a capacitor, or the end of a
> diode with the band.

## 7.3 Soldering the card

As on the main board, start with the lowest parts, so that the card lies flat on the bench. Bend each part's leads
outward a little, solder it, and trim it.

### Steps 1 and 2: The resistors and the diodes

<figure>
<img src="figures/card-1.svg" alt="The carrier card, with the resistors and the diodes coloured">
<figcaption>Figure 7-1. Steps 1 and 2: the resistors and the diodes.</figcaption>
</figure>

**Step 1: the resistors.** They go either way round. Measure each one first. That's quicker than reading its
bands.

| Value | Code | Parts |
|---|---|---|
| 10 kΩ | 103 | R1, R2 |
| 22 kΩ | 223 | R3 |
| 1 kΩ | 102 | R4, R5 |
| 0 Ω | 0 | R6, R7 |

R6 and R7 are only links. They have one black band, and a piece of trimmed lead does the same job. They set how loud
the VERA's sound is.

**Step 2: the diodes.** A **diode** lets electricity through one way only. D1, D2 and D3 are small glass ones, marked
**BAT85**. Each has a **band** at one end. **The band goes to the square pad,** which has a **K** printed beside it.
Check all three twice. A diode the wrong way round is hard to find later.

### Step 3: The resistor network and the chip sockets

<figure>
<img src="figures/card-2.svg" alt="The carrier card, with the resistor network and the three chip sockets coloured">
<figcaption>Figure 7-2. Step 3: the resistor network and the sockets.</figcaption>
</figure>

* **RN1**, 2.2 kΩ (222), has five legs in a row, and a dot at one end. **The dot goes to the square pad,** at the left.
* **The sockets** are U1 (16 pins), U2 (14 pins) and U3 (20 pins). Their **notches go to the left**, to match the
  outlines. Solder two opposite corners of each, check that it's flat, and then do the rest.

Leave the chips out for now.

### Steps 4 and 5: The ceramic capacitors, the LEDs and the headers

<figure>
<img src="figures/card-3.svg" alt="The carrier card, with the ceramic capacitors, the LEDs and the pin headers coloured">
<figcaption>Figure 7-3. Steps 4 and 5: the ceramic capacitors, the LEDs and the pin headers.</figcaption>
</figure>

**Step 4: the ceramic capacitors.** They go either way round. **C2** to **C6** and **C11** are 100 nF (104). **C7** is
1 µF (105). It's the one whose two holes are closest together.

**Step 5: the LEDs and the headers.**

* **D8** is the green LED, and **D9** the yellow one. An LED is a kind of diode, so it matters which way round it goes.
  **The short leg goes to the square pad.** The rim of the LED is flat on that side too.
* **J5** and **J6** are headers with 2 rows of 3 pins. **JP1**, **JP2**, **JP3** and **JP4** have 2 pins each. For each
  one, solder one pin, check that it stands up straight, and then solder the rest.

### Steps 6 and 7: The tall parts

<figure>
<img src="figures/card-4.svg" alt="The carrier card, with J2, the electrolytic capacitors, the fuse and the PS/2 sockets coloured">
<figcaption>Figure 7-4. Steps 6 and 7: J2, the electrolytic capacitors, the fuse and the PS/2 sockets.</figcaption>
</figure>

**Step 6: J2, the electrolytic capacitors and the fuse.**

* **J2** has 2 rows of 13 pins, and the module plugs onto it. **It must stand up perfectly straight,** or the module
  won't fit. Solder two pins at opposite corners. Look at it from the front and from the side. Only then do the other
  24.
* **C1** (100 µF, 107) and **C10** (10 µF, 106) must go the right way round. **The long leg, plus, goes to the square
  pad.** The stripe on the can is at the other side.
* **C8** and **C9** (10 µF, 106 NP) are the non-polarized kind, marked **NP** or **BP**. They go either way round. Make
  sure you haven't mixed them up with C10.
* **F1** is a resettable fuse, marked **MF-RHT050**. It goes either way round. It protects the keyboard's and the
  mouse's supply.

**Step 7: the PS/2 sockets.** **J3**, at the top, is the keyboard's, and **J4** is the mouse's. Press each one in until
it's flat on the card. Solder its six pins and its wide metal tab. The tab takes more heat, so give it time.

### Clean it, and check it again

Take the tape off the gold contacts. Clean the flux off the back with isopropyl alcohol, let the card dry, and look at
every joint with a magnifier. Then measure for a short circuit once more, this time in U1's empty socket: from pin 16,
at the top left, to pin 8, at the bottom right. Those are +5 V and ground. The reading should be more than about 100
ohms. It may climb while the meter charges C1.

## 7.4 Stage 1: the empty card in slot 0

Now bring the card to life, a stage at a time. In the first stage it has no chips and no module, so a mistake costs
very little. That's the reason for doing it.

<figure>
<img src="figures/card-slot.svg" alt="The main board from above: the card stands in slot 0, its parts facing the processor and its sockets at the back panel">
<figcaption>Figure 7-5. The card in slot 0, from above.</figcaption>
</figure>

> **CAUTION:** The slot doesn't stop you from putting the card in backwards. If you do, the wrong voltages reach the
> wrong pins, and chips can die. So this takes two people, every time, even when you're in a hurry.

1. **Switch the Hydra off, and unplug it.** Put your safety glasses on.
2. One person holds the card over **slot 0** (J12). It's the innermost of the six, beside the processor. No other slot
   will do.
3. The other person checks two things, and says them aloud: **"The parts face the processor. The sockets are at the
   back panel."**
4. Press the card straight down, evenly, until it stops.
5. Set your meter to DC volts. Put the red probe in U1's empty socket at **pin 16**, and the black one at **pin 8**.
   They're at opposite corners, so the probes can't touch each other.
6. Start your terminal program. While one of you holds the probes still, the other plugs the Hydra in and switches it
   on.

| What you should find | If you don't |
|---|---|
| The Hydra starts, just as it did without the card | Switch off at once. Is the card the right way round? |
| The meter shows +4.75 to +5.25 V | The card is in backwards, or isn't pushed down, or a joint is missing |
| Both of the card's LEDs are dark | They have nothing to light them yet, so this is right |

## 7.5 Stage 2: the three chips

Switch off and unplug the Hydra. **Take the card out,** and lay it flat on the bench. Never push a chip into a card
that's standing in its slot.

1. Put on your wrist strap.
2. Fit **U1**, **U2** and **U3**, with their notches to the left. Section 5.5 shows how to straighten their legs.
3. Find **J5**, at the top left. Push a jumper onto its **left-hand pair** of pins, over the word **PWR**. The jumper
   holds down the power button of the little computer in U3, so it switches itself on.
4. Put the card back in slot 0, with the same two-person check, and switch on.

**The green light, D8, comes on about a second later.** That's U3's own program running. The Hydra starts as before.
Now ask it what's on its I²C bus, the pair of wires that U3 is listening on:

```session
0:/> ls /dev/i2c
42   6f   ctl
```

`42` is your U3. (`6f` is the main board's time chip.)

> **CAUTION:** J5's other two pairs, over **RST** and **NMI**, are for push buttons. Never put a jumper on them.

### If U3 wasn't programmed, or its fuses are wrong

You can program U3 where it is, through **J6**. This needs a different programmer, called an **AVR ISP** programmer. A
**USBasp** is one, and an Arduino Uno can act as one. It also needs a free program for your PC, called **avrdude**.

1. **Take the card out of the Hydra.** The programmer gives the card its power.
2. Plug the programmer's 6-pin cable onto J6. Its pin 1, on the side with the red stripe, goes to the square pad.
3. Set the fuses, and get somebody else to check the three values before you press <kbd>ENTER</kbd>:

```text
avrdude -c usbasp -p attiny861 -U lfuse:w:0xF1:m -U hfuse:w:0xD4:m -U efuse:w:0xFE:m
```

4. Then the program:

```text
avrdude -c usbasp -p attiny861 -U flash:w:firmware_with_bootloader.hex:i
```

avrdude reads back what it wrote, and says `verified`. With an Arduino Uno, `-c usbasp` changes to something longer.
The X16 project's own guide, `doc/recovery-with-arduino.md`, explains how to set one up.

## 7.6 Stage 3: the VERA X module

The module stands above the card on four brass pillars, called **standoffs**. Its socket goes down onto J2.

<figure>
<img src="figures/card-side.svg" alt="The stack from the side: the card, washers, standoffs, and the module on top, its socket on J2">
<figcaption>Figure 7-6. The module on the card, from the side.</figcaption>
</figure>

<figure>
<img src="figures/card-top.svg" alt="The card from the front, with the module's place marked by a dashed line over its right-hand half">
<figcaption>Figure 7-7. Where the module goes, from the front.</figcaption>
</figure>

You need the four M3 standoffs, 18 mm long, four nylon washers, 1 mm thick, and eight M3 screws. The washers
matter. Together with the standoffs they make 19 mm, which is just right for the module's socket.

1. Switch off and unplug the Hydra. Take the card out, and lay it on the bench. Put on your wrist strap.
2. Put a washer on each of the four holes in Figure 7-7, on the front of the card. Stand a standoff on each, and screw
   it on from the back with a 6 mm screw. Firm is enough.
3. Hold the module over the card with its parts facing up. **Its VGA socket goes to the right,** at the same end as the
   PS/2 sockets. There's only one way round that puts its four holes over the four standoffs.
4. Lower it onto J2, and look from the side. Is every one of the 26 pins going into the socket? Press it down evenly,
   both ends together, until it rests on the standoffs. If it won't go all the way, don't force it. Take it off, and
   look for a bent pin.
5. Put in the four top screws, a few turns each at a time, so that the module doesn't bend.
6. Look between the two boards from each side. Nothing on one may touch anything on the other.
7. Put the card back in slot 0, with the two-person check. Look along the module's lower edge as you press. It must
   clear the parts on the main board.
8. Plug the monitor's cable into the VGA socket. **Hold the module with your other hand** as you push, because nothing
   else does. Then tie the cable to something on the bench, so that its weight can't lever the card out of the slot.
9. Turn on the monitor, and then the Hydra.

**The screen lights up, and there's the Hydra.** The start-up messages, the bar at the top and the prompt are all on
it. The terminal now says `press Enter for a shell`. That isn't a fault. The Hydra has seen the card's keyboard
controller, so it takes the screen for the main place to work. Press <kbd>RETURN</kbd> in the terminal, and it has a
prompt too.

There's no keyboard on the card yet, so type this at the terminal:

```session
0:/> cat /dev/vid/ctl
vera 47.0.2
mode 80x60
cursor blink
border 0
bitmap off
text on
output vga
claimed
0:/> echo border 4 >/dev/vid/ctl
0:/> echo border 0 >/dev/vid/ctl
```

The first line is the version of the module's own program, and yours may be a later one. The two `echo` commands turn
the border around the picture blue, and then black again. You're giving orders to a chip that you wired up yourself.

## 7.7 Stage 4: the keyboard, the mouse and the sound

**The keyboard and the mouse.** Switch the Hydra off first. U3 looks for them as it starts, so plug them in with the
power off: the keyboard in **J3**, the upper socket, and the mouse in **J4**. Switch on.

* The keyboard's Num Lock light comes on.
* Type `date` at the new keyboard. The answer is on the screen.
* Type `cat /dev/vid/mouse`, and move the mouse. A new line comes each time it moves, and a pointer follows it across
  the screen. Stop with <kbd>CTRL</kbd>-<kbd>C</kbd>.

**The sound.** The VERA has a sound chip as well, and it plays through the main board's audio jack. Plug headphones or
a speaker into the jack, and type:

```session
0:/> echo note 8 69 >/dev/sndctl
0:/> echo off 8 >/dev/sndctl
```

The first command starts a note, and the second one stops it. If you've connected the SD card, with HydraOS's sample
card in it (section 5.9), play a whole tune. It uses both of the Hydra's sound chips at once:

```text
0:/> play /sd/0/songs/vera.mml
```

The module has an SD card socket of its own as well, along its top edge. A card in it is `/sd/v` (section 16.2).

Your Hydra is finished. It has a screen, a keyboard, a mouse and two sound chips, and it doesn't need the PC any more.
Keep the PC's cable plugged in, though. Two people can use the Hydra at once, one at each. Chapter 18 has much more
about the screen, and how to draw on it.

## 7.8 When something goes wrong

**Switch off and unplug the Hydra before you touch the card.** Change one thing at a time.

| What you see | What to look at |
|---|---|
| The Hydra doesn't start with the card in, but starts without it | Is the card the right way round? If it is, take U1, U2 and U3 out and try again. If it starts now, one of the chips is backwards or in the wrong socket. If it still doesn't, look for a bridge, most of all along J2 and just above the gold contacts |
| No +5 V in stage 1 | Is the card pushed all the way down, in slot 0? Are its gold contacts clean? |
| The green light never comes on | Is the jumper on J5's left-hand pair? Is U3 programmed, with its fuses F1, D4 and FE? Is D8 the right way round? Is C7 the 105, and R3 the 22 kΩ? |
| The green light is on, but there's no `42` | Is U3's notch to the left, with no bent legs? Are JP1 and JP2 empty? Look at the joints of U3's pins 1 and 3 |
| `42` is there, but no picture | Is the monitor on, with its cable in the module's socket? Is the module all the way down on J2? Then look at U1 and U2: a 74AHCT138 and a 74ACT00, the right way round. Look at every joint of J2 |
| The picture has wrong characters in it, or the card is only found sometimes | Take the jumper off the main board's J5, *slot 0 fast*. That gives the card more time for each byte (section 5.6). If this cures it, leave the jumper off, and look again at U1 and U2: they may be the wrong kind |
| A picture, but the keyboard does nothing | Was it plugged in, in the upper socket, before you switched on? Is it a PS/2 keyboard? A USB one with an adapter often isn't. Is RN1's dot at the square pad? |
| The Hydra keeps resetting, or never starts | Is there a jumper on JP3? Take it off |
| The VERA's sound is far louder than the other sound chip's | Change R6 and R7 from 0 Ω to 10 kΩ. That halves it |

## 7.9 The card's jumpers

| Header | Jumper | What it does |
|---|---|---|
| J5, **PWR** | **On** | U3 switches itself on with the Hydra |
| J5, **RST** and **NMI** | None, ever | They're for push buttons |
| J6, **ISP** | None | It's for programming U3 where it is |
| JP1, JP2 | None | They'd join the module's own I²C wires to the Hydra's. HydraOS doesn't use them |
| JP3, **KBD RESET** | None. Fit one if you like, when everything works | <kbd>CTRL</kbd>-<kbd>ALT</kbd>-<kbd>DELETE</kbd> resets the Hydra. Only fit it if J5's PWR jumper is on, or the Hydra never starts |
| JP4, **KBD NMI** | None | HydraOS doesn't use it |

Now the Hydra is complete, and it's time to learn how to use it. That's what Part Two is for.
