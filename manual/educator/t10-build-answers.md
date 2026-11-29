# Topic 10. The Build Log

Most of the build log is a record, not a test. It holds ticks, initials, readings and dates. This topic answers
the questions the log does ask, and says what to look for in the rest.

**The initials.** Each row of parts has a "Fitted by" and a "Checked by" column. The builders write their initials
there, not ticks. The kit count, the fault diary and the first switch-on's checklist have columns for initials too.
Each stage ends with a line for an adult's initials. The stages are the kit count, each of Unit 2's eight steps,
the power test, the end of Unit 3, the memory card and the first switch-on. Initial a stage only after you've
looked at the work. Topic 7 assesses each student's part from these columns. If one student's initials are on
every row, you know who did the soldering, and who didn't. The logbook's "Seen" column is for your initials when
you've read it.

## Unit 1. Before You Build

**Which solder, and what does that change?** Lead-free solder needs a hotter iron, about 370 °C. Its joints look a
little duller even when they're good, and it wets a little more slowly. Solder with lead makes an easier joint,
but it needs stricter hygiene: no food or drink, and hands washed without fail. Either answer is right if it
matches what's on the bench.

**Iron temperature.** About 330 °C for tin-lead solder, and about 370 °C for lead-free (section 3.5). A student who doesn't know
hasn't looked.

**A good joint and a bad one.** A good joint is a small, shiny cone or volcano. It rises smoothly from the pad up
the lead, and wets both. The bad ones are these:

- a ball sitting on the pad, because the pad wasn't hot;
- a dull, grainy lump, which is a cold joint, because it moved as it cooled or wasn't hot enough;
- a blob joining two pads, which is a bridge;
- a hole round the lead, from too little solder.

Look for a side view, and for an answer that mentions *both* the pad and the lead.

**Brown, black, orange, gold.** That's 1, 0, then three zeros: 10,000 ohms, or 10 kΩ. Gold is the tolerance, 5%.

**104, and 330.** The code is two digits, then a count of zeros, in picofarads. 104 is 10 and four zeros. That's
100,000 pF, which is 100 nF. 330 is 33 and no zeros, so 33 pF. The commonest mistake is 330 pF, from reading the
code as a plain number.

**Pin 1.** On a chip, pin 1 is beside the notch at one end, or marked by a dot. The pins are counted anticlockwise
from there, seen from above. On a socket, pin 1 is at the notched end. On a header, it's the square pad on the
board.

**Parts that must go the right way round.** These are:

- the electrolytic capacitors, except the two that aren't polarized;
- every chip and its socket;
- the resistor networks;
- the reset chip, U43;
- the LEDs;
- the keyed connectors, such as the power connector, which goes by its latch.

Resistors, ceramic capacitors and the crystal go either way.

**The kit count** has no right answer except the kit's own. What matters is that it's done before the iron is on,
and that anything missing is written down.

**The plan.** The table has twelve sessions, which follow Topic 6's order of work, and two more for faults. Look
for sessions short enough to be real, of one or two hours each. The total should be somewhere near twenty hours,
with Step 4 spread over several sessions. Come back to this table at the end. Comparing "planned" with "took" is
one of the more useful things the build teaches.

## Unit 2. Soldering the Main Board

The ticks are the record. These are the questions.

**Where I stopped (Step 4).** Any note is right if someone else could carry on from it: "sockets done to U24; U26
has one corner tacked".

**What did the inspection find?** It always finds something. An empty answer means the inspection wasn't done. On
a first board, these are the typical finds:

- three to ten unsoldered pins, most often on the long sockets and the slots;
- one or two bridges;
- a few dull joints to reflow;
- now and then, a socket the wrong way round.

A student who lists what they found, and what they did about each, has done this page properly.

## Unit 3. Power, ROMs and Chips

**The resistance from +5 V to ground.** It should be more than about 100 ohms, usually a few hundred to a few
thousand. It climbs as the meter charges the capacitors. A reading near zero is a short. That's almost always a
solder bridge, and sometimes an electrolytic capacitor in backwards.

**The power test's signature.** The signature says the test was done with glasses on, faces back and an adult
there. That's Topic 4's rule for every first power-up. Don't sign it for a test you didn't see.

**The voltages.** U1's pin 8 should read +4.75 to +5.25 V. U42's pins 4 and 11 should read about +12 V and −12 V.
If the +5 V is good but the ±12 V is missing, look at the supply's own rails, or the joints at J11. This fault
hides, because the Hydra still starts without those rails. They feed only the sound circuit and the slots.

**Which programmer, and when were the images built?** This is a record, for the day the ROMs are programmed again.
What matters is that it's filled in.

**DS1747 or HM628512? R65C51 or W65C51N?** The answer is whatever is fitted. It matters later. Without a DS1747,
the date starts at 2000 every time. A WDC W65C51N needs its own kernel ROM, `bios_wdc.bin` (the manual's section
4.4).

**The drawing of J10.** It shows two rows of six pins, with pin 1 at the square pad. The switch goes across pins 11
and 9, and the reset button across 7 and 5. The LED goes from 12, its longer leg, to 10.

## Unit 4. The Memory Card

**How J1 and J2 were kept straight.** The manual's method is to push the headers' long pins into the main board's
own J1 and J2 sockets. Then lower the card over their short ends, and solder from the top. Any method works if the
pins end up square to the card, but only this one guarantees they fit the sockets.

**The module numbers.** A first card is module 0. With more than one module, the numbers must all be different.

**What `RAM modules:` will print.** It prints `01` for one module. The count is in hex, so eleven would be `0B`.

## Unit 5. First Switch-On

**The start-up lines.** A board that works, with one module, prints these:

```text
Hydra-16: kernel 0.1, ABI 1
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000
POST ok
RAM modules: 01
```

Zeros everywhere, and `SH:S`, mean there are no faults. The manual's section 7.4 explains every field, and section
5.7 says which chip each one points at.

**`date`.** Without a clock chip, it prints `2000-01-01` and a few seconds.

**`free`.** It prints `128 KB a task (1 module)` for one module, 256 KB for two, and 384 KB for three. The shared
line is `shared  1024 KB, 512 KB in segments (1), 512 KB free`.

**First joint to first prompt, against the plan.** Nearly every build takes longer than planned, mostly in Step 4
and in fault-finding. The good answers say *where* the plan was wrong.

**When it finally worked: what was the fault, and how could you have caught it sooner?** This is the most
valuable answer in the build log. Hope for something like "A chip in backwards; I'd have caught it if I'd checked
every notch before the power went on". Read these answers aloud to next year's class.

**The hardware test.** Every line should say `ok`, with the CPU clock near 3.58 MHz. The SD card is listed if
there is one. On a bare Hydra, the I²C bus says "no devices" and the slots say "all empty". The manual's section
5.7 shows a whole passing run.
