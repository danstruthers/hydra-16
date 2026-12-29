# Chapter 3. Tools, Parts and Soldering

Building a Hydra means soldering about 2,100 connections on the main board, one at a time. That sounds like a lot,
and it is. This is a big project, not an afternoon's. But each joint takes only a few seconds, and more than half of
them are in neat rows along the chip sockets. After the first fifty or so, your hands will know what to do.

This chapter gets you ready. It covers the tools you need, how to stay safe, and how to recognise every kind of part
in the kit. Then it shows you how to make a good solder joint, and how to fix a bad one.

> **IN THIS CHAPTER:** You'll learn the tools and the safety rules. You'll learn to recognise each kind of part and
> read its value, and to make, judge and repair a solder joint. **You need:** nothing yet. Read this chapter before
> you buy tools or open the kit.

**How long will it take?** At a careful beginner's pace, the soldering alone takes seven to nine hours. Fitting the
parts, checking your work and cleaning up take about as long again. So plan on **fifteen to twenty hours**, in
sessions of an hour or two. Don't hurry. A joint made in a rush is the one you'll be hunting for later.

| Stage (Chapter 5) | Parts | Joints |
|---|---|---|
| Step 1: the resistors and resistor networks | 36 | 107 |
| Step 2: the ceramic capacitors | 82 | 164 |
| Step 3: the chip sockets | 48 | 1,136 |
| Step 4: the oscillators, the crystal, the reset chip, the pin headers and sockets | 18 | 108 |
| Step 5: the electrolytic capacitors and the fuses | 22 | 44 |
| Step 6: the connectors, the memory slots and the battery holder | 14 | 574 |
| **The main board** | **220** | **2,133** |

The memory card comes ready-made, with nothing to solder (section 5.7).

> **FOR TEACHERS:** A Hydra is a term's project for a small group, not a lesson's. Before students touch the Hydra's
> board, have each one practise on a scrap circuit board or an inexpensive "learn to solder" kit. They're ready when
> their joints look like the good one in Figure 3-3. The *Educator's Course Guide* has a plan for sharing the build
> among a group, and a safety policy to adapt. The *Team Build Log* has a place for initials beside every part.

## 3.1 Safety first

> **CAUTION:** A soldering iron's tip is about 330 °C (630 °F), or 370 °C (700 °F) for lead-free solder. That's hot
> enough to burn you badly in an instant. Always put the iron back in its stand when you aren't using it, never
> touch its metal parts, and never leave it on when you walk away. Younger builders should work with an adult nearby.

Follow these rules every time you solder:

* **Protect your eyes.** Wear safety glasses. Wire leads can fly off fast when you clip them, so hold the end of the
  lead as you cut it, or point it away from people.
* **Don't breathe the smoke.** The smoke comes from the *flux* inside the solder. Work in a room with fresh air, and
  use a small fan or a fume extractor to move the smoke away from your face.
* **Wash your hands** when you finish, and don't eat or drink while you solder. This matters most if your solder
  contains lead.
* **Choose your solder with care.** Solder with lead in it ("63/37" or "60/40") flows more easily, but lead is a
  poison if it gets into your body. **Lead-free** solder is the safer choice, and the right one for a school or
  for a young builder. It needs a slightly hotter iron, about 370 °C, and a little more patience.
* **Keep your workspace clear.** Use a heat-proof mat, keep cables away from the hot iron, and keep a damp sponge or
  brass tip cleaner ready. Tie back long hair, and roll up loose sleeves.
* **Never catch a falling iron.** Step back and let it fall. A mark on the floor is better than a burn on your hand.
* **The power supply stays off and unplugged** whenever you are soldering, inserting chips or changing jumpers.

**If you burn yourself**, put the burn under cool running water straight away, and keep it there for at least ten
minutes. Don't use ice, and don't put cream or butter on it. Tell an adult. A burn bigger than a coin, or one that
blisters, needs a doctor or a nurse to look at it.

## 3.2 The tools you need

| Tool | Why you need it |
|---|---|
| **Soldering iron** with temperature control (about 40 to 60 watts) and a fine conical or small chisel tip | To heat the joints. A cheap iron with no temperature control makes the job much harder. |
| **Iron stand** with a sponge or brass tip cleaner | To hold the hot iron safely, and to keep its tip clean |
| **Solder**: thin (0.5 to 0.8 mm) rosin-core solder | The metal that makes the joints. Lead-free solder is safer, and "63/37" tin-lead solder is easier to use |
| **Flux pen** | Extra flux helps solder flow, and helps you mend a bad joint |
| **Desoldering braid** (solder wick) and/or a **solder sucker** | To remove solder when you make a mistake |
| **Flush cutters** | To trim the wire leads after soldering |
| **Needle-nose pliers** | To bend leads and hold parts |
| **Tweezers** | To hold small parts, like the crystal, while you solder them |
| **Magnifier**, or a magnifying lamp | To inspect your joints |
| **Multimeter** | To check for short circuits and measure voltages |
| **Anti-static wrist strap** | To protect the chips from static electricity |
| **IC insertion and extraction tools** (or careful fingers) | To put chips into their sockets, and take them out |
| **Isopropyl alcohol** and an old toothbrush | To clean flux off the board when you're done |
| **Safety glasses** | To protect your eyes |

## 3.3 Static electricity

When you walk across a carpet and get a shock from a doorknob, that's static electricity. The spark is thousands of
volts. You can feel a spark of about 3,000 volts, but a spark too small to feel can still destroy a chip.

The Hydra's processor, its memory chips, its input and output chips and its GALs are made with **CMOS** technology.
That's the "C" in 65C02. CMOS uses very little power, but static damages it easily. Most of the small logic chips, the ones
whose names start with 74F or 74LS, are an older and tougher kind. The few marked 74ACT are CMOS too. It's simplest,
and safest, to treat every chip the same careful way.

To protect the chips:

* Wear an **anti-static wrist strap** clipped to a grounded metal object. Or touch a grounded metal object, such as
  the metal case of a plugged-in PC, before you handle chips.
* Keep chips in their **anti-static foam or tubes** until you are ready to put them in.
* Hold chips by their plastic bodies, not their pins.
* Don't work on a carpet, and avoid wool sweaters.

## 3.4 Knowing your parts

Every part in the kit has a **reference**, printed on the circuit board where it goes. The letters say what kind of
part it is: **R** for resistors, **C** for capacitors, **U** and **IC** for chips (integrated circuits), **J** for
connectors, **Y** for the oscillators and the crystal, **F** for fuses, **RN** for resistor networks, and **BT** for
the battery holder. Appendix I lists every part, with its reference and its value.

<figure>
<img src="figures/parts.svg" alt="Drawings of the kinds of parts in the kit">
<figcaption>Figure 3-1. The kinds of parts in the Hydra kit, and how to tell which way round they go.</figcaption>
</figure>

### Resistors

A **resistor** limits how much electricity flows through a wire. Resistors are small tan or blue cylinders with a
wire at each end. Coloured **bands** on them tell you their value in **ohms** (Ω). Resistors can go in either way
round.

Read the bands from the end where they are bunched up. The first two bands are digits, and the third says how many
zeros to add. A fourth band, gold or silver, is the *tolerance*, which says how accurate the value is. Some
resistors have five bands: three digits, then the zeros, then the tolerance.

| Colour | Black | Brown | Red | Orange | Yellow | Green | Blue | Violet | Grey | White |
|---|---|---|---|---|---|---|---|---|---|---|
| Digit | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |

For example, **brown, black, orange** is 1, 0 and three zeros. That's 10,000 ohms, or **10 kΩ** ("10K").

The Hydra's parts list writes resistor values in a three-digit code that works the same way: two digits, then the
number of zeros. Here are all the resistor values in the kit:

| Code | Value | Bands | Parts |
|---|---|---|---|
| 220 | 22 Ω | red, red, black | R19, R23 to R27 |
| 330 | 33 Ω | orange, orange, black | R8, R9, R16, R17 |
| 101 | 100 Ω | brown, black, brown | R3, R6 |
| 331 | 330 Ω | orange, orange, brown | R14 |
| 471 | 470 Ω | yellow, violet, brown | R2 |
| 332 | 3.3 kΩ | orange, orange, red | R22 |
| 103 | 10 kΩ | brown, black, orange | R4, R5, R7, R10 to R13, R18, R20, R21, R28 to R31 |
| 473 | 47 kΩ | yellow, violet, orange | R15 |
| 0 | 0 Ω | one black band | R1, a "zero-ohm" resistor that is just a wire |

> **TIP:** If you're not sure about a resistor's colours, measure it with your multimeter set to ohms (Ω). Do this
> *before* you solder it in.

### Resistor networks

A **resistor network** (RN1 to RN5) is several resistors in one flat package, with a row of nine pins. Eight of the
resistors share one pin, called the *common* pin. A **dot** or a line marks it, at one end. **The common pin goes in
the square pad** marked "1" on the board. A resistor network put in backwards won't work.

| Code | Value | Parts |
|---|---|---|
| 332 | 3.3 kΩ (8 resistors) | RN1, RN2, RN3 |
| 103 | 10 kΩ (8 resistors) | RN4, RN5 |

### Ceramic capacitors

A **capacitor** stores a tiny amount of electricity, like a very small, very fast battery. Ceramic capacitors are
small, flat discs, usually yellow, orange or blue, with a code printed on them. They can go in either way round.

The code works like the resistor code, but in **picofarads** (pF): two digits and the number of zeros. So **104** is
10 followed by four zeros. That's 100,000 pF, which is 100 nF or 0.1 µF. An **R** in a code is a decimal point, so
**5R6** is 5.6 pF.

| Code | Value | Parts |
|---|---|---|
| 5R6 | 5.6 pF | C100, C101 (beside the crystal Y3) |
| 470 | 47 pF | C76 (in the sound circuit) |
| 471 | 470 pF | C77, C78 (in the sound circuit) |
| 332 | 3.3 nF | C50, C52 (in the sound circuit) |
| 103 | 10 nF | C81 (by the front-panel header) |
| 104 | 100 nF (0.1 µF) | C1 to C3, C5, C6, C11 to C16, C23 to C48, C57, C58, C60 to C64, C66 to C71, C73, C74, C82 to C94, C96, C98, C99: 68 of them |
| 105 | 1 µF | C4, C7 to C10 (around the serial chip) |
| 475 | 4.7 µF | C49 |

Most of the 104 capacitors are **decoupling capacitors**. Each chip has one beside it, between its power pins. When
the chip suddenly needs a little extra current, its capacitor supplies it instantly, and so the chip's power stays
steady. The slots have their own, two beside each slot.

Seven capacitors are a steadier kind of ceramic capacitor, called **C0G** (or NP0). Its value doesn't drift as it
warms up. They are the five in the sound circuit, C50, C52 and C76 to C78, and the two beside the crystal, C100 and
C101. The parts list says which to buy.

### Electrolytic capacitors

**Electrolytic capacitors** are bigger cylinders, usually black or blue. They store much more electricity than
ceramic ones, and most of them **must go in the right way round**. An electrolytic capacitor has a **minus stripe**
down one side of its body, and its **longer leg is the plus (+)** side. The board marks the plus side with a "+",
and usually shades the minus side of the circle.

> **CAUTION:** An electrolytic capacitor put in backwards can get hot, bulge, or even burst with a pop when the
> power comes on. Always check its stripe against the board's markings before you solder it.

| Code | Value | Parts | Polarity |
|---|---|---|---|
| 106 | 10 µF | C21, C22, C75 | Yes: stripe to minus |
| 226 | 22 µF | C79, C80 | Yes: stripe to minus |
| 476 | 47 µF | C17 to C20, C72, C95, C97 | Yes: stripe to minus |
| 107 | 100 µF | C51, C53 to C56 | Yes: stripe to minus |
| 227 NP | 220 µF, non-polarized | C59, C65 | **No**: either way round |

C59 and C65 are a special **non-polarized** kind, also called "NP" or "bipolar". They have no stripe, and can go in
either way.

### Chips

Most of the Hydra's chips come in **DIP** packages, short for dual in-line package. A DIP chip has a black plastic
body with two rows of legs. At one end of the body is a **notch** or a small **dot**. The dot marks **pin 1**. From
there the pins are numbered counter-clockwise, looking down on the chip.

On the circuit board, each chip's outline has a matching notch, and its pin 1 has a **square pad**. **The chip's
notch must match the board's notch.** A chip in backwards will not work, and may be damaged when the power comes on.

You don't solder the Hydra's DIP chips in. You solder their **sockets** in. You solder in an empty socket, and plug
the chip into it at the end. That way the soldering iron never hurts a chip, and you can change a chip easily. The
sockets have notches too. Match them to the board, so that later you'll know which way the chip goes.

Six of the 24-pin chips, U8, U9, U10, U27, U29 and U47, are **GALs**: chips full of logic gates whose wiring is set by
programming them. They come blank, and like the ROM chips, they must be programmed before they go in (Chapter 4).

Two other kinds of chip packages are on the main board:

* **U6**, the kernel ROM, is a square **PLCC** chip with legs on all four sides. It goes in a square socket. One
  corner of the chip, and of the socket, is cut off, and the two corners must match.
* **U43**, the reset chip, is a small black **TO-92** package, like a transistor, with three legs and one flat side.
  Its flat side matches the flat side of its outline on the board.

The memory card's RAM chips are **surface-mount** chips: flat chips with short legs that solder directly to pads on
the card's surface, with no holes. They're far too small to solder by hand, so the card comes with them already
fitted (section 5.7).

### The oscillators and the crystal

**Y1** and **Y2**, the oscillators, are small metal cans, about 13 mm square, with four legs. Y1 is marked
**14.31818MHz**, and Y2 **1.8432MHz**. Inside each are a sliver of quartz, called a **crystal**, which vibrates at an
exact rate, and a tiny circuit that turns its vibration into a steady beat: Y1's beat is the one the Hydra's clocks
are made from, and Y2's sets the speed of the serial port. **Each must go in the right way round.** Three corners of
the can are rounded, and one is sharp, often with a dot beside it: that corner is pin 1. It goes to the corner of
the outline that is square, where pin 1's pad is square too. Don't let the iron rest on a can for long; a crystal
doesn't like too much heat.

**Y3** is a bare crystal, with no circuit of its own: a tiny metal tube, about 2 mm across and 6 mm long, with two
thin legs. It vibrates 32,768 times a second, and the time chip, U22, counts its beats to keep the time. It goes
either way round, lying flat on the board.

### The battery holder

**BT1** holds a coin-shaped **CR2032** battery, which keeps the time chip counting while the Hydra is switched off.
The holder fits its holes only one way. The battery goes in at the very end (section 5.5).

### Fuses

**F1, F2 and F3** are **resettable fuses**. They are small flat parts with two legs, rather like a large ceramic
capacitor, with their type printed on them. A fuse protects the power that leaves the board, for the slots and the
headers. If something on a card or a cable shorts the power to ground, its fuse warms up and cuts the current off.
When the fault is gone and the fuse has cooled, it lets the power through again. Fuses go in either way round. But
each of the three is a different size, so check each one's type before you solder it (section 5.2, step 5).

### Connectors

The kit has many kinds of connectors:

* **Pin headers** are rows of square pins: J4, J5, J8 (the switch header), J9, J10 (the front panel) and J27 (the
  I/O header). Small **jumpers**, also called shunts, push onto pairs of pins to connect them.
* **Pin sockets** are rows of little holes: J18 to J25 (the SPI devices).
* **Card-edge sockets** take a card's row of gold contacts. J12 to J17 are the six long expansion slots. J1, J2, J6
  and J7 are the four shorter **memory slots**, for the memory cards.
* **J11** is the 24-pin power connector, **J3** the 9-pin serial connector, and **J26** the audio jack.

All of these go in only one way, because their pins fit only one pattern of holes. But make sure each one sits flat
and straight on the board before you solder all its pins.

## 3.5 How to solder

Solder is a soft metal that melts at about 190 °C, or about 220 °C for lead-free solder. Melted solder flows over a
part's lead and the copper pad around its hole. When it cools, it joins them together, both mechanically and
electrically. The **flux** inside the solder cleans the metal as it melts, so the solder can stick.

<figure>
<img src="figures/soldering.svg" alt="The four steps of soldering a joint">
<figcaption>Figure 3-2. Soldering a joint: heat, feed, remove the solder, remove the iron.</figcaption>
</figure>

To solder a lead:

1. **Prepare.** Set the iron to about 330 °C, or 370 °C for lead-free solder. Wipe its tip on the sponge, and melt
   a little solder onto the tip so it's shiny. This is called *tinning* the tip.
2. **Heat.** Place the tip so it touches **both** the copper pad **and** the lead at the same time. Hold it there
   for about one second.
3. **Feed.** Touch the end of the solder wire to the joint, on the opposite side from the iron, not to the iron
   itself. The solder should melt and flow around the lead and across the pad. Feed in just enough to fill the hole
   and make a little cone. This takes a second or two.
4. **Remove the solder**, then...
5. **Remove the iron.** Lift the tip straight away. Don't move the part until the solder has cooled, which takes
   about two seconds.

The whole joint takes about three to five seconds. Sometimes the solder doesn't flow nicely after five seconds. Then
take the iron away and let everything cool. Clean and re-tin the tip, and try again.

## 3.6 Good joints and bad joints

<figure>
<img src="figures/joints.svg" alt="Good and bad solder joints">
<figcaption>Figure 3-3. A good joint, and the common problems.</figcaption>
</figure>

A **good joint** is smooth and shiny, though lead-free solder is a little duller. It's shaped like a small cone or
volcano, with the lead sticking up out of its middle. The solder flows smoothly onto the pad all the way round.

Here are the common problems, and how to fix them:

| Problem | What it looks like | Fix |
|---|---|---|
| **Too little solder** | The hole isn't filled. You can see a gap around the lead | Heat it again and add a little more solder |
| **Too much solder** | A big round blob that hides the lead | Remove the extra with desoldering braid |
| **Cold joint** | Dull, grey, lumpy or cracked. It's often a ball that sits on the pad without flowing onto it | Heat it again until the solder flows, adding a touch of flux |
| **Bridge** | Solder joining two pads that should be separate | Drag the iron between the pads, or remove the extra with braid |
| **Lifted pad** | A copper pad peeling off the board, from too much heat | Ask for help. It can be fixed with a short wire |

**Desoldering braid** is a ribbon of fine copper wire that soaks up melted solder. Lay it on the joint and press the
hot iron onto the braid. As the solder melts, the braid draws it in. Lift both away together, and cut off the used
part of the braid.

After soldering a few joints, **clip the leads**. Use flush cutters to cut each lead just above the top of its solder
cone. Hold the end of the lead, or cover it with your hand, so the clipped piece doesn't fly away.

> **TRY THIS:** After every group of parts, inspect every joint with your magnifier, from two or three angles. It
> takes a few minutes. Finding a bad joint now is much easier than finding it later, when the Hydra doesn't work and
> you don't know why.

## 3.7 Cleaning up

Flux leaves a sticky brown residue on the board. When you finish a section of the board, scrub it gently with an old
toothbrush dipped in isopropyl alcohol, and let it dry completely. A clean board is easier to inspect, and the flux
won't collect dust.

## 3.8 Getting a board and the parts

A Hydra-16 kit is planned. Until there is one, you can build a Hydra from the design itself. This section says where
everything comes from.

**The boards.** The circuit boards are designed with KiCad, version 9. The designs are in the `board` folder of the
Hydra's files (section 2.3):

* `hydra-16.kicad_pro` is the main board.
* `MemoryModuleCard` is the memory card.
* `HydraVeraXCard` is the Vera X's carrier card, which you build in Chapter 7. The files to send to a board maker are
  ready in its `Gerber` folder.
* `HydraBusBreakoutCard` is a breakout card. It brings a slot's wires out to pins, for experiments of your own.

Boards are made to order from those designs. Open a project in KiCad, plot its **Gerber** files, and send them to
any circuit-board maker. Many makers can also solder the chip sockets in for you. They're more than half of the main
board's joints, so ask for a price (section 5.1).

**The memory card** is made the same way, but order it **assembled**. Makers such as JLCPCB fit the parts to a board
as they make it, from the design's parts list and a file that says where each part goes. The card's four RAM chips
are Infineon (Cypress) CY7C1069G chips of 2 MB each. They and their small capacitors and resistors are all
surface-mount parts, which the maker's machines place and solder.

**The parts.** Appendix I lists every part by its place, value and package. The design documents have the same list
in `docs/02-hardware/parts.md`, with the part numbers to order and the sockets to buy. It also has a section on
buying, so read it before you order. A few parts need care:

| Part | What to know |
|---|---|
| The processor, U1 | Buy WDC's current part, the W65C02S6TPG-14. It's still made |
| The VIA and the serial chip, U2 and U3 | WDC's W65C22N6TPG-14 and W65C51N6TPG-14, both current. The VIA must be WDC's -14, which is fast enough for the Hydra's clock. The W65C51N needs the kernel ROM made for it (section 4.4). The Hydra was first designed for Rockwell's R65C22 and R65C51, which are long out of production |
| The task RAM, U7 | Hitachi's HM628512BLP-5 is surplus now. It must be the B kind, 55 ns. Alliance's AS6C4008-55 is current, and fits the same socket |
| The memory card | Order it assembled (above), with its four CY7C1069G RAM chips fitted. You need one, in memory slot 0 |
| The GALs, U8, U9, U10, U27, U29 and U47 | Microchip's ATF22V10C. U8, U9, U27 and U29 must be the fast ATF22V10C-7, so buy six ATF22V10C-7PX, one kind for all six places. You also need a programmer that takes them (section 4.3) |
| The mirror RAMs, U16, U39 and U46 | The CY7C199C-15PXC, a memory chip in a narrow (0.3 inch) 28-pin package. Check that it's the narrow kind |
| The oscillators, Y1 and Y2 | 5-volt oscillators in half-size, 8-pin metal cans. Y1 is 14.31818 MHz, four times the frequency of an American colour TV's colour signal. Y2 is 1.8432 MHz, a common speed for serial ports. Both are common |
| The time chip, U22, and its crystal, Y3 | Microchip's MCP7940N-I/P, in an 8-pin DIP package, and a 32.768 kHz crystal made for a 6 pF load, Abracon's AB26T-32.768KHZ-6. With a crystal made for a different load, the clock runs a little fast or slow |
| The battery, BT1 | A CR2032 coin cell, and Keystone's 103 holder |
| The sound chips, U38 and U41 | Fake YM2151s are common. Buy from a seller with a good record, and let the hardware test check them (section 6.7). Or fit an **OPM2151**, a modern pin-compatible replacement, with its own DAC board in U41's socket |
| The logic chips | Buy the families Appendix I names (74F, 74LS, 74ACT). Don't use 74HC or 74HCT parts instead, because they are slower |
| The ROM chips | Five SST39SF040, all current: four in DIP packages, and one in a PLCC package. The fourth DIP one is the game ROM chip, which only the game needs. You also need a programmer with a PLCC-32 adapter (section 4.3) |

**The Vera X.** The module on the carrier card is a **VERA X 6.1**, made for the Commander X16's community. Buy it
ready-made, with its *extended* header: a socket of 2 rows of 13 holes on its underside. You also need a VGA monitor,
and a PS/2 keyboard and mouse. Buy real PS/2 ones. Many USB keyboards don't work through a USB-to-PS/2 adapter.

The Hydra works without its sound chips, without an SD card reader and without a Vera X. If a part is hard to find,
build without it and add it later.

Now you know your tools and your parts, and where to get them. Some of the chips are still blank, though. In the next
chapter you'll fill them.
