# Topic 10. The Build Log

There's one *Team Build Log* for each Hydra. Most of it is a record, not a test. It holds ticks, initials, readings and
dates. This topic answers the questions the log does ask, and says what to look for in the rest.

**The initials.** Each row of parts has a "Fitted by" and a "Checked by" column. The builders write their initials
there, not ticks, and never the same person's in both. The kit count, the power test, the fault diary and the first
switch-on's checklist have columns for initials too. In Unit 1, the columns numbered 1 to 4 are the four builders. In
its practice and parts tables, the initials in a student's column are those of whoever checked them. Each stage ends
with a line for an adult's initials. The stages are the kit count, each of Unit 2's seven steps, the power test, the
end of Unit 3, the memory card and the first switch-on. Initial a stage only after you've looked at the work. Topic 7
assesses each student's part from these columns. If one student's initials are on every row, you know who did the
soldering, and who didn't. The shift log says the same, week by week, so look at it early enough to put it right. The
"Seen" column in each student's own logbook, in the Companion, is for your initials when you've read it.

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

Look for a side view, and for answers that mention *both* the pad and the lead. Each student adds one way to tell the
two apart, so there should be four sets of initials.

**Brown, black, orange, gold.** That's 1, 0, then three zeros: 10,000 ohms, or 10 kΩ. Gold is the tolerance, 5%.

**104, and 470.** The code is two digits, then a count of zeros, in picofarads. 104 is 10 and four zeros. That's
100,000 pF, which is 100 nF. 470 is 47 and no zeros, so 47 pF. The commonest mistake is 470 pF, from reading the
code as a plain number. The kit has both kinds. C76 is marked 470, and C77 and C78, which are 470 pF, are marked 471.

**Pin 1.** On a chip, pin 1 is beside the notch at one end, or marked by a dot. The pins are counted anticlockwise
from there, seen from above. On a socket, pin 1 is at the notched end. On a header, it's the square pad on the
board.

**Parts that must go the right way round.** These are:

- the electrolytic capacitors, except the two that aren't polarized;
- every chip and its socket;
- the resistor networks;
- the reset chip, U43;
- the two oscillators, Y1 and Y2;
- the battery holder, BT1, and its cell;
- the LEDs;
- the keyed connectors, such as the power connector, which goes by its latch.

Resistors, ceramic capacitors, the fuses and the crystal, Y3, go either way.

**The four questions on parts** are one each. Ask a student about one that somebody else answered. They explained the
answers to each other, so they should know it.

**The kit count** has no right answer except the kit's own. What matters is that it's done before the iron is on,
and that anything missing is written down.

**The plan.** The table has twelve sessions, which follow Topic 6's order of work, and two more for faults. Look
for sessions short enough to be real, of one or two hours each. The total should be somewhere near twenty hours,
with Step 3 spread over several sessions. If the sockets came fitted, there are fewer sessions, and a shorter total.
Come back to this table at the end. Comparing "planned" with "took" is
one of the more useful things the build teaches.

## Unit 2. Soldering the Main Board

The initials are the record. This is what to look at besides.

**Where they stopped (the shift log).** Any note is right if someone else could carry on from it: "sockets done to U14;
U15 has one corner tacked".

**Sockets that came fitted (Step 3).** "Factory" goes under Fitted by, and two students' initials under Checked by. A
socket the wrong way round can stay, if a note on the board and in the log says so. The chip must follow the outline on
the board, not the socket. Pins without solder, and bridges, must be put right before Step 1.

**What did the inspection find?** It always finds something. An empty answer means the inspection wasn't done. On
a first board, these are the typical finds:

- three to ten unsoldered pins, most often on the long sockets and the slots;
- one or two bridges;
- a few dull joints to reflow;
- now and then, a socket the wrong way round.

A team that lists what it found, and what it did about each, has done this page properly.

## Unit 3. Power, ROMs and Chips

**The four measurements** are one for each student, with their initials under "Measured by". They're the evidence for
the meter row of Topic 7's rubric.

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

**Who made the VIA, and why does it matter?** U2 must be WDC's W65C22N. The VIA runs at 7.16 MHz all the time, and
Rockwell's R65C22 is too slow for that (the manual's section 4.5).

**W65C51N or R65C51?** The answer is whatever is fitted in U3. It matters, because a WDC W65C51N needs its own kernel
ROM, `bios_wdc.bin` (section 4.4).

**The drawing of J10.** It shows two rows of six pins, with pin 1 at the square pad. The switch goes across pins 11
and 9, and the reset button across 7 and 5. The LED goes from 12, its longer leg, to 10.

## Unit 4. The Memory Card

**Which memory slot, and why.** Memory slot 0, which is J1. The card there holds the shared RAM as well as the first
three RAM modules, and the Hydra must have the shared RAM. Cards in memory slots 1 to 3 hold only RAM modules, four
each. A student who says "because the board says it's required" has read the board, which is a start. Ask what the card
in that slot does that the others don't.

**What `RAM modules:` will print.** It prints `03` for one card, which has three modules. With a second card, in memory
slot 1, it prints `07`. The count is in hex, so all four cards, with fifteen modules, would be `0F`.

## Unit 5. First Switch-On

**The start-up lines.** A board that works, with one memory card, prints these:

```text
Hydra-16: kernel ABI 2
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000 20:0/00/0000
POST ok
RAM modules: 03
```

Zeros everywhere, and `SH:S`, mean there are no faults. The manual's section 7.4 explains every field, and section
5.7 says which chip each one points at.

**`date`.** On a new board, it prints `2000-01-01` and a few seconds, because the time chip, U22, hasn't been set yet.
Once it has been set (Lab 14), it prints the date and time. The CR2032 keeps the clock going while the Hydra is off.

**`free`.** It prints `384 KB a task (3 modules)` for one card. Two cards, with 7 modules, give 896 KB, and all four,
with 15, give 1,920 KB. The shared line is `shared  1024 KB, 512 KB in segments (1), 512 KB free`.

**First joint to first prompt, against the plan.** Nearly every build takes longer than planned, mostly in Step 3
and in fault-finding. The good answers say *where* the plan was wrong. The shift log's hours show it.

**When it finally worked: what was the fault, and how could you have caught it sooner?** This is the most
valuable answer in the build log. Hope for something like "A chip in backwards; I'd have caught it if I'd checked
every notch before the power went on". Read these answers aloud to next year's class.

**The hardware test.** Every line should say `ok`, with the CPU clock near 7.16 MHz. The SD card is listed if there is
one, and the I²C bus lists the time chip, at $6F. On a bare Hydra, the slots say "all empty". The manual's section 5.7
shows a whole passing run.
