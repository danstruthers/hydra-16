# Topic 10. The Build Log

Most of the build log is a record, not a test: ticks, readings and dates. These are the answers to the questions
it does ask, and what to look for in the rest.

## Unit 1. Before You Build

**Which solder, and what does that change?** Lead-free: a hotter iron (about 370 °C), joints that look a little
duller even when they're good, and slightly slower wetting. Solder with lead: an easier joint, and stricter
hygiene: no food or drink, and hands washed without fail. Either answer is right if it matches what's on the
bench.

**Iron temperature.** About 330 °C for tin-lead solder, about 370 °C for lead-free (the manual's section 3.5). A student who doesn't know
hasn't looked.

**A good joint and a bad one.** Good: a small, shiny cone or volcano, rising smoothly from the pad up the lead,
wetting both. Bad: a ball sitting on the pad (the pad wasn't hot); a dull, grainy lump (a cold joint: it moved
as it cooled, or wasn't hot enough); a blob joining two pads (a bridge); a hole round the lead (too little
solder). Look for a side view, and for *both* the pad and the lead being mentioned.

**Brown, black, orange, gold.** 1, 0, then three zeros: 10,000 ohms, or 10 kΩ. Gold is the tolerance, 5%.

**104, and 470.** Two digits, then a count of zeros, in picofarads. 104 is 10 and four zeros: 100,000 pF, which is
100 nF. 470 is 47 and no zeros: 47 pF. (A student who says 470 pF has read it as a plain number: the commonest
mistake. The kit has both: C76 is marked 470, and C77 and C78, which are 470 pF, are marked 471.)

**Pin 1.** On a chip: beside the notch at one end, or marked by a dot; pins are counted anticlockwise from there,
seen from above. On a socket: at the notched end. On a header: the square pad on the board.

**Parts that must go the right way round.** Electrolytic capacitors (except the two non-polarized ones); every
chip and its socket; resistor networks; the reset chip, U43; the two oscillators, Y1 and Y2; the battery holder,
BT1, and its cell; LEDs; and the keyed connectors (the power connector, by its latch). Resistors, ceramic
capacitors, the crystal, Y3, and the fuses go either way.

**The kit count** has no right answer but the kit's own. The point is that it's done before the iron is on, and
that anything missing is written down.

**The plan.** Look for sessions short enough to be real (one or two hours), a total somewhere near twenty hours,
and Step 3 spread over several sessions. Come back to this table at the end: the comparison of "planned" and
"took" is one of the more useful things the build teaches.

## Unit 2. Soldering the Main Board

The ticks are the record. The questions:

**Where I stopped (Step 3).** Any note that would let someone else carry on: "sockets done to U24; U26 has one
corner tacked".

**What did the inspection find?** Something, always. An empty answer means it wasn't done. Typical finds on a
first board: three to ten unsoldered pins (most often on the long sockets and the slots), one or two bridges, a
few dull joints to reflow, and now and then a socket the wrong way round. A student who lists what they found,
and what they did about each, has done this page properly.

## Unit 3. Power, ROMs and Chips

**The resistance from +5 V to ground.** More than about 100 ohms, usually a few hundred to a few thousand, and
climbing as the meter charges the capacitors. Near zero is a short: almost always a solder bridge, sometimes an
electrolytic capacitor in backwards.

**The voltages.** +4.75 to +5.25 V on U1's pin 8; about +12 V and −12 V on U42's pins 4 and 11. A missing ±12 V
with a good +5 V means the supply's own rails, or the joints at J11: the Hydra will still start without them
(they feed only the sound circuit and the slots), which makes it a fault that hides.

**Which programmer, and when were the images built?** A record, for the day the ROMs are programmed again. What
matters is that it's filled in.

**Who made the VIA, and why it matters? W65C51N or R65C51?** U2 must be WDC's W65C22N: the VIA runs at 7.16 MHz
all the time, and Rockwell's R65C22 is too slow a chip for that (the manual's section 4.5). U3 is
whatever is fitted, but it matters: a WDC W65C51N needs its own kernel ROM, `bios_wdc.bin` (section 4.4).

**The drawing of J10.** Two rows of six, pin 1 at the square pad; the switch across 11 and 9; the reset button
across 7 and 5; the LED from 12 (its longer leg) to 10.

## Unit 4. The Memory Card

**Which memory slot, and why.** Memory slot 0, J1. The card there holds the shared RAM as well as the first three
RAM modules, and the Hydra must have the shared RAM; cards in memory slots 1 to 3 hold only RAM modules, four each.
A student who says "because the board says it's required" has read the board, which is a start: ask what the card
in it does that the others don't.

**What `RAM modules:` will print.** `03`, for one card: three modules. With a second card, in memory slot 1,
`07`; in hex, so all four cards, fifteen modules, would be `0F`.

## Unit 5. First Switch-On

**The start-up lines.** For a board that works, with one memory card:

```text
Hydra-16: kernel 0.1, ABI 2
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000 20:0/00/0000
POST ok
RAM modules: 03
```

Zeros everywhere (and `SH:S`) mean no faults. The manual's section 7.4 explains every field, and section 5.7 says
which chip each one points at.

**`date`.** `2000-01-01` and a few seconds, on a new board: its time chip, U22, hasn't been set yet. Once it has
(Lab 14), the date and time, which the CR2032 keeps while the Hydra is off.

**`free`.** `384 KB a task (3 modules)` for one card; 896 KB for two (7 modules), and 1,920 KB with all four (15);
and `shared  1024 KB, 512 KB in segments (1), 512 KB free`.

**First joint to first prompt, against the plan.** Nearly every build takes longer than planned, mostly in Step 3
and in fault-finding. The good answers say *where* the plan was wrong.

**When it finally worked: what was the fault, and how could you have caught it sooner?** The most valuable
answer in the build log. "A chip in backwards; I'd have caught it if I'd checked every notch before the power
went on" is the kind of thing to hope for. Read these aloud to next year's class.

**The hardware test.** Every line `ok`, with the CPU clock near 7.16 MHz, the SD card listed if there is one, the
time chip (at $6F) on the I²C bus, and "all empty" for the slots on a bare Hydra. The manual's section 5.7 shows a
whole passing run.
