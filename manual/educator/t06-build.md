# Topic 6. Running a Build

A Hydra-16 is 2,133 solder joints on the main board, 163 on the Vera X's carrier card, and 44 chips to seat. Then
there's a memory card and a video module to plug in, and a day or two of fault-finding. If the main board's sockets
were fitted at the factory, 1,136 of those joints are done already.

One determined adult can do it in a week or two of evenings. Six teams of four, with one adult, take a term.

## Is the class ready?

Don't begin on the Hydra. Begin on something that doesn't matter.

| Before the Hydra | Why |
|---|---|
| Every student has made twenty joints on scrap, to the standard of the manual's Figure 3-3 | The Hydra's board is not for learning on |
| Every student has cleared a bridge, and removed a part, on scrap | They will need to, and the first time shouldn't be on a 62-pin slot |
| Every student has signed the safety rules in the Team Build Log (Unit 1), and so has an adult | Topic 4 says why |
| You have built a Hydra yourself (below) | You can't supervise what you haven't done |

Give each student an inexpensive "learn to solder" kit to build in the week before. It covers the first three
rows, and gives every student something to take home.

## Your own rehearsal

**Build one complete Hydra before the class does**, the term before, with the same tools, solder and parts. It's the
best preparation you can make, and it pays for itself three times:

* You find what's missing from the kit, and what the books don't say, while there's time to put it right.
* You have your own times for each step. Put them in place of this topic's estimates.
* You have a Hydra that works. It's the one at the front, the place to test a doubtful chip, and the spare for a team
  whose board has a fault.

As you go, keep a *Team Build Log* like the students'. Don't skip these, because each one is a place where a class can
lose a week:

| ☐ | Rehearse | Because |
|---|---|---|
| ☐ | Program one of each chip: the kernel ROM, a paged ROM, a GAL, and the carrier card's ATtiny861 | The programmer's software and its settings are new to everybody. So is the PLCC adapter. Read the ATtiny861's fuses back: some programmers don't set the extended one properly (section 4.7) |
| ☐ | The first power test, with your class's own power supply | Some supplies don't hold their voltages with nothing connected. Then your students' readings would look wrong |
| ☐ | The carrier card and the VERA X module, on and off | The card can go into its slot backwards, and that puts the supply on the wrong pins. You'll check every team's |
| ☐ | A PS/2 keyboard and mouse of the model you'll buy | Not every one works |
| ☐ | A photograph of each stage | It's the quickest answer to "is this right?" |
| ☐ | One fault, on purpose: take out U10, and see what the Hydra does | You'll have met a dead Hydra before twenty-four people are watching |

## Sharing one board

A board has room for one iron at a time. So a build shared by a class is a relay, and the question is how to
make the relay fair, and how to make the board come out working.

**The team.** A team of four has a job for everybody: solderer, reader, inspector and log keeper. The manual's section
5.1 describes them. When only two are at the bench, one solders. The other reads, places the parts, checks each joint
and keeps the log. Change jobs every fifteen minutes, on a timer. With one board for a whole class, run it as shifts of
three or four.

**The reader matters as much as the solderer.** The commonest cause of a dead Hydra isn't a bad joint: it's a
wrong part in the right place. The student with the manual, checking each value against the table before it
goes in, is the quality control. Say so, often.

**One log for the board.** The *Team Build Log* is one copy for each Hydra, and it lives with the board. It records who
fitted what, and who checked it. Those are always two different people. Each student still keeps their own logbook, in
the Companion.

**The shift log**, at its back, has a row for each turn at the bench: who did each job, for how long, and where they
stopped. Read its last row before each shift starts. It also shows you, at a glance, who hasn't held the iron lately.
If several groups share one board, the numbered columns in Unit 1 are too few. Copy that unit for each group.

**Sockets fitted at the factory.** If your boards came with their sockets soldered in, 997 joints are left, and
sessions 3 to 6 below aren't needed. Unit 3's Step 3 becomes a careful inspection instead, and it's done first. Look
for a missed pin, a bridge, and above all a socket with its notch the wrong way round. The manual's order, lowest parts
first, still works, but the sockets hold the board off the bench. So stand its corners on blocks.

## The order of work, with a class

The manual's order, lowest parts first, is right. Here it is as sessions of 90 minutes, with what to watch at
each. The bench time is about 20 hours for a first build, with bare sockets. With a relay, allow twelve sessions. The
carrier card comes after them (below).

| Session | What gets done (the Build Log's Unit 3) | Joints | Watch for |
|---|---|---|---|
| 0 | Practice kits; safety; the kit counted (Unit 1). The chips can be programmed at any time from now to session 11 (Unit 2) | | The kit's count: find missing parts *now* |
| 1 | Step 1: the resistors and resistor networks | 107 | Resistor values. Have every one read aloud, and measured if in doubt |
| 2 | Step 2: the 82 ceramic capacitors | 164 | Tedium. This is the session where joints get careless, so keep the shifts short |
| 3 to 6 | Step 3: the 48 sockets | 1,136 | Orientation, for every single socket. A socket in backwards still works, but the chip then goes in backwards. The 24-pin and 28-pin sockets come in two widths. Unsoldered pins, too: a 40-pin socket with 39 joints looks finished |
| 7 | Step 4: the oscillators, the crystal, the reset chip, headers and pin sockets. Step 5: the electrolytic capacitors and the fuses | 152 | U43 and the two oscillators the right way round. Y1 and Y2 each in its own place, because they look alike. **Polarity.** Stop the room, and check all seventeen polarized capacitors together before any is soldered. Each fuse in its own place |
| 8 | Step 6 begun: the four memory slots, J3 and J26 | 176 | Memory slots sitting flat and square, because a memory card must go in straight. Bridges between their close pins |
| 9 | Step 6 finished: the six slots, J11 and BT1 | 398 | Slots sitting flat. Bridges between the slots' close pins. BT1 matching its outline, with no battery in it yet |
| 10 | Step 7: inspect and clean. The first power test (Unit 4) | | Everyone inspects. You do the power test, with glasses on and faces back |
| 11 | Chips and the battery in (Unit 4). The memory card into memory slot 0 (Unit 5) | | Chip families: 74F is not 74LS, or 74ACT. Each GAL in the place its label says. The battery's + side up. The card in memory slot 0, J1, and in no other |
| 12 | First switch-on (Unit 6) | | See below |
| 13 and 14 | The Vera X's carrier card: soldered, and then brought up a stage at a time (Unit 7) | 163 | The card the right way round in slot 0. See "The Vera X's carrier card", below |

## A board for each team

The year in Topic 2 gives a board to each team of four: six boards for a class of 24. A board has room for one iron,
and Topic 4 lets one adult supervise eight students soldering. So with one adult, four boards can be at the bench at
once, with two students at each.

**The bench time.** Count it in **shifts** of 45 minutes. These are estimates. The main board's come from the sessions
above, and the carrier card's from its joints. Your own rehearsal will give you better ones.

| The job | Shifts, sockets fitted | Shifts, no sockets |
|---|---|---|
| The sockets inspected | 1 | |
| Step 1, the resistors | 2 | 2 |
| Step 2, the ceramic capacitors | 2 | 2 |
| Step 3, the sockets | | 8 |
| Steps 4 and 5, the oscillators, headers, electrolytics and fuses | 2 | 2 |
| Step 6, the memory slots, slots and connectors | 4 | 4 |
| Step 7, inspect and clean, and the first power test | 2 | 2 |
| The chips, the battery and the memory card | 2 | 2 |
| The first switch-on | 2 | 2 |
| Lost to changing shifts | 1 | 2 |
| **The main board** | **18** | **26** |
| The carrier card, soldered | 2 | 2 |
| The carrier card, brought up a stage at a time | 2 | 2 |
| **For each team** | **22** | **30** |

Then allow up to four more shifts a team for faults.

| Adults who can solder | Bench time each week | Shifts a team gets each week | Weeks, sockets fitted | Weeks, no sockets |
|---|---|---|---|---|
| One | The 90-minute workshop | 1⅓ | 17 | 23 |
| One | The workshop, and one 50-minute bench lesson | 2 | 11 | 15 |
| Two | The workshop | 2, and the carrier card beside it | 10 | 14 |
| Two | The workshop, and one bench lesson | 3, and the carrier card beside it | 7 | 10 |

With two adults, eight benches run at once. All six main boards are at a bench the whole time, and two teams can solder
their carrier cards beside them. Only the bringing-up has to wait. The year's plan uses the second row. Add two weeks
of practice before, and up to three weeks for faults after.

**To work it out for your own class**, multiply the shifts for each team by the number of teams, and divide by the
benches you can run in a week. Six teams at 22 shifts are 132. Four benches, three times a week, are 12. So that's 11
weeks.

**The rotation**, with one adult, is the same every week. A pair from each team comes to each shift:

| When | At the benches | Doing their own work |
|---|---|---|
| The workshop, first half | Teams 1, 2, 3 and 4 | Teams 5 and 6, and the other pair of each team |
| The workshop, second half | Teams 1, 2, 5 and 6 | Teams 3 and 4, and the other pairs |
| The bench lesson | Teams 3, 4, 5 and 6 | Teams 1 and 2, and the other pairs |
| The taught lesson | Nobody | The whole class: the week's lab |

**Who goes to the bench.** One pair takes the team's first shift of the week, and the other pair takes its second. So
every student has one shift a week. One solders, and one reads, places the parts and checks. They swap every fifteen
minutes. Every four weeks, make new pairs. There are three ways to do it, so everybody works with everybody (Topic 3).

**The changeover at half time.** The first pairs stop five minutes before half time. They inspect what they did, and
tick the log. If their team is at the bench again, they tell the second pair what's next. If not, they put the board
away with its parts, and the next team's board comes to the same bench. The iron stays hot. The second pairs stop
fifteen minutes before the end, as Topic 4 says, and the irons go off.

**Own work** is what students do at the keyboards while others solder. You're at the benches, so it must be work they
can do alone from the sheets: a lab's extra steps, a project, the reading, the chips to program, or writing up their
logbooks. Don't give them a lab's core, because that needs you. Topic 2's plan says what own work is each week.

**Your jobs, six times over.** You're there for every team's power test, for its first switch-on, and for the first
time its Vera X card goes into the slot. You also check the settings for each team's ATtiny861. Plan these in, because
in weeks 10 and 12 six teams may all want you at once. A team that's waiting can inspect another team's board.

**The boards drift apart.** After a few weeks, some teams are a session ahead of others. That's fine. Keep a chart
on the wall of each board's session. A team that finishes first solders its carrier card, or wires its SD card module
(section 16.2). Then its members can help another team as readers and inspectors, but never at another team's iron.

**The logs.** Each board has its own *Team Build Log*, kept with it. The two at the bench initial each row they did,
one under Fitted by and the other under Checked by. They fill in their row of the shift log before they leave. That's
how Topic 7 can assess each student's part.

## The Vera X's carrier card

The carrier card is a second, smaller build: 163 joints, all of them through-hole. A team can solder it at any time.
But it goes into the Hydra **only after the Hydra works without it**. Then a fault can only be in one place. The
manual's Chapter 7 has every step, and the Build Log's Unit 7 records them. These are the places to watch:

* **Stage 1 has no chips on the card,** and that's on purpose. A card that's in backwards gets no +5 V where it should,
  so the meter shows the mistake before there's anything on the card to lose. Don't let a team skip it to save time.
* **The slot isn't keyed.** The card can go in backwards, and that puts the supply on the wrong pins. The Hydra is
  switched off and unplugged. One student holds the card. Another points to the CPU and says "parts face the CPU", and
  to the back edge and says "sockets to the back". Then *you* say yes, the first time.
* **Bring it up one stage at a time.** Only a picture proves that U1 and U2 work. So if the module shows none, look at
  those two first: the right chips, and the right way round. If you have an oscilloscope or a logic probe, and that
  doesn't find it, solder a 6-pin header in J8. It brings out the signals between the chips and the module. The design
  files' own guide, `board/HydraVeraXCard/BUILD.md`, says what each should do.
* **The ATtiny861 is programmed once**, with three settings called *fuses*. A wrong one can leave it waiting for a
  crystal that the card doesn't have, and an ordinary programmer can't get it back. So you read the three values from
  the screen against section 4.7's table before the button is pressed.
* **Tie the monitor's cable down.** The card has no bracket, and a stiff cable can lever it out of its slot.

## The first switch-on

Make an occasion of it. Everyone who worked on the board should be in the room.

1. **Before the power:** the Build Log's "Before the switch" list, read aloud, each item answered by a named
   student who goes and looks.
2. **The terminal first,** at 9600 baud. Then the power. With a class's one board, put the terminal on the projector.
3. **If it starts:** let the students read out the messages. Type `free`. Then hand the keyboard to the class.
4. **If it doesn't**, and it very often doesn't, that's the next two lessons, and they're good ones. Say out loud,
   right away, that this is normal and expected, and that now the interesting part starts.

## Fault-finding as a lesson

A board that doesn't start is the best teaching material you'll have all year. Treat it that way.

* **One fault diary, for the whole class to see.** The Build Log's Unit 6 has one, so copy it large. Every check
  that anyone makes is written up, with what was found. Nothing is tried twice. Nothing is tried without being
  written down first.
* **One change at a time.** The student who reseats six chips "to be safe" has destroyed the evidence. Make the
  rule explicit.
* **Divide the problem.** The manual's section 6.7 is in the right order: power, then the serial line, then the
  chips the Hydra needs to start, then the address decoder, then joints. Have the class say what each check
  *rules out*.
* **The usual suspects**, roughly in the order they turn out to be the answer:
  * a chip in the wrong socket, or the wrong way round;
  * a bent leg folded under a chip;
  * a socket pin never soldered;
  * a solder bridge on a slot or a socket;
  * the wrong serial adapter, TTL instead of RS-232, or the wrong baud rate;
  * the two oscillators, Y1 and Y2, in each other's places;
  * a ROM chip or a GAL not programmed, or in the wrong socket.
* **When it starts but `POST` reports faults,** the numbers on the `POST` and `RAM` lines point at a chip. The
  manual's section 6.7 has the table, and section 9.4 explains every field. This is where the students who read
  Chapter 9 properly get to be the experts.
* **Then the hardware test.** Type `hwtest` at the serial terminal, or hold <kbd>T</kbd> there at reset. Its menu
  never comes to a Vera X's screen. It tests each part in turn, and names
  what fails.

Budget two sessions for faults. If the board works first time, spend them on the SD card reader and Lab 14.

## What the students keep

A single class Hydra belongs to the room. That's a pity, and worth softening:

* A photograph of each student with the board, at the first prompt.
* Their name on a label under the board, or in a file on its SD card that says who built it.
* A copy of the Build Log's signed "This Hydra started on" box.
* Their own SD card, or card image, with their work: the same files run on the emulator at home.

## A build without a class

For a club (Topic 18's Shape D) or a single group, drop the sessions and keep the rules:

* Practise first.
* One person reads while another solders.
* Keep the Team Build Log as you go.
* Stop fifteen minutes before you have to.
* Inspect with someone else's eyes.
* Write the fault diary, even when you're sure you'll remember.
