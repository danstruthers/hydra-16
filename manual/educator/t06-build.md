# Topic 6. Running a Build

A Hydra is 2,133 solder joints on the main board, 44 chips to seat, a memory card to plug in, and a day or two of
fault-finding. One determined adult can do it in a week of evenings. A class sharing one board can do it in a term.
A class with a board for each group takes longer, and this topic shows how much.

## Is the class ready?

Don't begin on the Hydra. Begin on something that doesn't matter.

| Before the Hydra | Why |
|---|---|
| Every student has made twenty joints on scrap, to the standard of the manual's Figure 3-3 | The Hydra's board is not for learning on |
| Every student has cleared a bridge, and removed a part, on scrap | They will need to, and the first time shouldn't be on a 62-pin slot |
| Every student has signed the safety rules in the Team Build Log (Unit 1), and so has an adult | Topic 4 says why |
| You have built a Hydra yourself, or at least soldered a hundred of its joints | You can't supervise what you haven't done |

Give each student an inexpensive "learn to solder" kit to build in the week before. It covers the first three
rows, and gives every student something to take home.

## Sharing one board

A board has room for one iron at a time. So a build shared by a class is a relay, and the question is how to
make the relay fair, and how to make the board come out working.

**The team.** Two or three students to a board is ideal. With one board for a class, run it as shifts of three:
one soldering, one placing parts and holding the board, one reading the manual aloud and keeping the log.
Rotate the three jobs every fifteen minutes, on a timer. A team of four adds an inspector, who checks every part
before it's soldered and every joint after it. The manual's section 4.1 describes the four jobs.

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
sessions 3 to 6 below aren't needed. Unit 2's Step 3 becomes a careful inspection instead, and it's done first. The
manual's order, lowest parts first, doesn't hold for such a board, because the sockets already stand up from it. Try
one yourself before the class does.

## The order of work, with a class

The manual's order, lowest parts first, is right. Here it is as sessions of 90 minutes, with what to watch at
each. The bench time is about 20 hours for a first build. With a relay, allow twelve sessions.

| Session | What gets done (the Build Log's Unit 2) | Joints | Watch for |
|---|---|---|---|
| 0 | Practice kits; safety; the kit counted (Unit 1) | | The kit's count: find missing parts *now* |
| 1 | Step 1: the resistors and resistor networks | 107 | Resistor values. Have every one read aloud, and measured if in doubt |
| 2 | Step 2: the 82 ceramic capacitors | 164 | Tedium. This is the session where joints get careless, so keep the shifts short |
| 3 to 6 | Step 3: the 48 sockets | 1,136 | Orientation, for every single socket. A socket in backwards still works, but the chip then goes in backwards. The 24-pin and 28-pin sockets come in two widths. Unsoldered pins, too: a 40-pin socket with 39 joints looks finished |
| 7 | Step 4: the oscillators, the crystal, the reset chip, headers and pin sockets. Step 5: the electrolytic capacitors and the fuses | 152 | U43 and the two oscillators the right way round. Y1 and Y2 each in its own place, because they look alike. **Polarity.** Stop the room, and check all seventeen polarized capacitors together before any is soldered. Each fuse in its own place |
| 8 | Step 6 begun: the four memory slots, J3 and J26 | 176 | Memory slots sitting flat and square, because a memory card must go in straight. Bridges between their close pins |
| 9 | Step 6 finished: the six slots, J11 and BT1 | 398 | Slots sitting flat. Bridges between the slots' close pins. BT1 matching its outline, with no battery in it yet |
| 10 | Step 7: inspect and clean. The first power test (Unit 3) | | Everyone inspects. You do the power test, with glasses on and faces back |
| 11 | Chips and the battery in (Unit 3). The memory card into memory slot 0 (Unit 4) | | Chip families: 74F is not 74LS, or 74ACT. Each GAL in the place its label says. The battery's + side up. The card in memory slot 0, J1, and in no other |
| 12 | First switch-on (Unit 5) | | See below |

## A board for each group

Shape D gives a board to each group of three: eight boards for a class of 24. That changes the sums. A board still
has room for one iron. Topic 4 lets one adult supervise eight students soldering. So with one adult, four boards
can be at the bench at once, with two students at each.

**The bench time.** Each board needs about 26 **shifts** of 45 minutes. That's the twelve sessions above, and a
little more, because each change of shift costs a few minutes. Up to four more shifts go on faults.

| Adults who can solder | Bench time each week | Shifts a board gets each week | Weeks to build |
|---|---|---|---|
| One | The 90-minute workshop | 1 | About 26 |
| One | The workshop, and one 50-minute bench lesson | 1½ | About 17 |
| Two | The workshop | 2 | About 13 |
| Two | The workshop, and one bench lesson | 2½ | About 11 |

Add two weeks of practice before, and up to three weeks for faults after. Shape D's grid (Topic 2) uses the second
row. The third or fourth row fits the build inside term 1. Twelve boards, for groups of two, take half as long again
in every row.

**A week of the rotation**, with one adult:

| When | At the bench | At the keyboards |
|---|---|---|
| The workshop, first half | Boards 1 to 4, two from each group | Everyone else: own work |
| The workshop, second half | Boards 5 to 8 | Everyone else: own work |
| The bench lesson | Boards 1 to 4 in odd weeks, and 5 to 8 in even weeks | Everyone else: own work |
| The taught lesson | Nobody | The whole class: the week's lab |

**Who goes to the bench.** Two of each group's three go at each shift. One solders, and one reads and places the
parts. They swap every fifteen minutes. The third does own work at a keyboard. Take turns, so that the pairs go A
and B, then B and C, then C and A. Then everyone does every job.

**The changeover at half time.** The first pair stops five minutes before half time. They inspect what they did,
tick the log, and put the board aside with its parts. The next board comes to the same bench, and the iron stays
hot. The second pair stops fifteen minutes before the end, as Topic 4 says, and the irons go off.

**Own work** is what students do at the keyboards while others solder. You're at the benches, so it must be work
they can do alone from the sheets: a lab's extra steps, a project, the reading, or writing up their logbooks. Don't
give them a lab's core, because that needs you. Topic 2's plan for Shape D says what own work is each week.

**Your jobs, eight times over.** You do every board's power test (session 10), and you're there for every first
switch-on. Plan them in. The group whose board reaches session 10 has its power test that shift, and the others wait
for it.

**The boards drift apart.** After a few weeks, some groups are a session ahead of others. That's fine. Keep a chart
on the wall of each board's session. A group that finishes first wires its SD card reader (section 14.2). Then its
members can help another group as readers and inspectors, but never at another group's iron.

**The logs.** Each board has its own *Team Build Log*, kept with it. The two at the bench initial each row they did,
one under Fitted by and the other under Checked by. They fill in their row of the shift log before they leave. That's
how Topic 7 can assess each student's part.

## The first switch-on

Make an occasion of it. Everyone who worked on the board should be in the room.

1. **Before the power:** the Build Log's "Before the switch" list, read aloud, each item answered by a named
   student who goes and looks.
2. **The terminal first,** on the projector, at 9600 baud. Then the power.
3. **If it starts:** let the students read out the messages. Type `free`. Then hand the keyboard to the class.
4. **If it doesn't**, and it very often doesn't, that's the next two lessons, and they're good ones. Say out loud,
   right away, that this is normal and expected, and that now the interesting part starts.

## Fault-finding as a lesson

A board that doesn't start is the best teaching material you'll have all year. Treat it that way.

* **One fault diary, for the whole class to see.** The Build Log's Unit 5 has one, so copy it large. Every check
  that anyone makes is written up, with what was found. Nothing is tried twice. Nothing is tried without being
  written down first.
* **One change at a time.** The student who reseats six chips "to be safe" has destroyed the evidence. Make the
  rule explicit.
* **Divide the problem.** The manual's section 5.7 is in the right order: power, then the serial line, then the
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
  manual's section 5.7 has the table, and section 7.4 explains every field. This is where the students who read
  Chapter 7 properly get to be the experts.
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

For a club (Topic 2's Shape E) or a single group, drop the sessions and keep the rules:

* Practise first.
* One person reads while another solders.
* Keep the Team Build Log as you go.
* Stop fifteen minutes before you have to.
* Inspect with someone else's eyes.
* Write the fault diary, even when you're sure you'll remember.
