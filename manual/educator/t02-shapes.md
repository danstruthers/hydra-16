# Topic 2. Course Shapes

Nobody teaches all of it. The manual is a year's reading, and the Companion's labs and projects come to about 65
lessons at a keyboard, or 55 hours, before any soldering. This topic gives you the pieces and their sizes, and then six ways of
putting them together, from a single week to a full year.

## The pieces

A **lesson** means 50 minutes at the keyboard, in this guide and in the Companion. Topic 5 shows how a lab fills
one, and how a two-lesson lab splits. The lessons in the table are for most students aged 14 and up. For younger
students or slow typists, allow half as long again. "Reads" is the reading to set *before* the lab. The table is
made from the lab sheets' own boxes, so a sheet and this table always give the same lessons and reading.

<!-- generated: tools/labtable.js -->

| Lab | Core | With extras | Reads | Needs | After labs |
|---|---|---|---|---|---|
| 1 Meet the Computer | 1 | 1 | Ch 1 | The manual's Figure 1-1 or a real board to look at, and a Hydra or an emulator for the last part |  |
| 2 A Hydra on Your PC | 1 | 1 | 2.1, 2.2 | A PC with a web browser, and the emulator's page, `hydra-16.html` |  |
| 3 First Steps | 1 | 2 | Ch 6 | A Hydra at its `/>` prompt | 2 |
| 4 From Power to Prompt | 1 | 1 | 7.1-7.3, 7.5 (dip into 7.4 for the messages) | A Hydra at its prompt | 3 |
| 5 Talking to the Shell | 1 | 2 | 8.1-8.10 | A Hydra at its prompt | 3 |
| 6 Scripts | 1 | 2 | 8.11-8.14, 9.7 | A Hydra | 5 |
| 7 The Tree of Files | 1 | 1 | Ch 9 | A Hydra at its `/>` prompt | 3 |
| 8 Windows | 1 | 1 | 10.1-10.4, 10.7, 10.8 | A Hydra, on a terminal at least 80 columns wide | 3 |
| 9 A Command Hunt | 1 | 1 | Ch 11 | A Hydra, and the manual open at Chapter 11 | 5 |
| 10 Devices Are Files | 1 | 1 | Ch 12; 13.4, 13.6, 13.7 | A Hydra at its `/>` prompt | 7 |
| 11 Disks | 1 | 1 | Ch 14 | A Hydra with an SD card (the emulator has one) | 7 |
| 12 Sound | 1 | 2 | 15.1, 15.2, 15.4, 15.6, 15.7 | A Hydra with headphones or a speaker | 3 |
| 13 Pictures | 1 | 2 | 16.1-16.4 | A Hydra with a Vera X | 3 |
| 14 Pins, and the System's Own Files | 1 | 2 | 17.1, 17.2, 17.5, 17.7, 17.8 | A real Hydra, an LED, a 2.2K resistor and three wires for Part A | 10 |
| 15 Numbers and Bases | 1 | 1 | 18.1-18.4, 18.7 | A Hydra | 1 and 3 |
| 16 HyForth: The Stack | 1 | 2 | 19.1-19.6 | A Hydra at its `/>` prompt | 3 |
| 17 HyForth: Decisions, Loops and Programs | 1 | 2 | 19.7-19.17 | A Hydra | 16 |
| 18 hylang: Expressions and Functions | 1 | 2 | 21.1-21.5 | A Hydra | 3 |
| 19 hylang: Lists, Decisions and Programs | 1 | 2 | 21.6-21.16 | A Hydra | 18 |
| 20 HyBASIC: First Programs | 1 | 2 | 23.1-23.8 | A Hydra | 3 |
| 21 HyBASIC: Bigger Programs | 1 | 2 | 23.8-23.14 | A Hydra | 20 |
| 22 Your Language Meets the Hydra | 1 | 2 | Ch 20, 22 or 24 | A Hydra, with sound and a Vera X for the extra steps | 12, and 17, 19 or 21 for your language |
| 23 Three Languages | 1 | 2 | Ch 25 | A Hydra, and the Learning chapter of at least one language behind you | 17, 19 or 21 |
| 24 The 65C02, on Paper | 1 | 2 | Ch 26 | A pencil, the manual, and Appendix D | 1 and 15 |
| 25 Your First Machine Code | 1 | 2 | 27.1-27.9, 27.18 | A Hydra | 24 |
| 26 Taking Programs Apart | 1 | 2 | 28.1-28.3; 29.1-29.7 | A Hydra, and `stars.s` from Lab 25 | 25 |
| **Total** | **26** | **43** | | | |

Every lab's core is one lesson, so the cores come to 26 lessons. Of the 26 labs, 17 have extra steps, for a second lesson where a course has time. With all of them, the labs come to 43 lessons.

<!-- end generated: tools/labtable.js -->

| Project | Lessons | Language | Needs | After labs |
|---|---|---|---|---|
| 1 A Quiz | 3 to 4 | HyBASIC | Any Hydra | 20, 21 |
| 2 Turtle Pictures | 2 to 3 | HyForth | A Vera X | 16, 17 |
| 3 A Round for Two Voices | 2 to 3 | MML | Sound | 12 |
| 4 Your Own Command | 2 | rc | Any Hydra | 5, 6 |
| 5 A Program in the Background | 2 | rc | Any Hydra | 4, 6 |
| 6 A Traffic Light | 3 | rc | A real Hydra, LEDs | 14 |
| 7 Faster, with Machine Code | 3 | HyBASIC and assembly | Any Hydra | 21, 24, 25 |
| 8 A Game: Catch the Stars | 2 to 3 | HyBASIC | Any Hydra | 10, 20, 21 |

**The build** (the Companion's Part One) is 15 to 20 hours of bench time for one board, however many hands share
it, plus the memory card. Topic 6 says how to share it.

## Shape A: a week (emulator only)

A holiday camp, or an activity week: five days, four 75-minute sessions a day. No soldering, no hardware. Ages 12
and up.

| Day | Morning | Afternoon |
|---|---|---|
| 1. Meet it | Lab 1; Lab 2 | Lab 3 (both sessions) |
| 2. Command it | Lab 5; Lab 9 | Lab 6; Project 4 begun |
| 3. Program it | Lab 20; Lab 21 | Lab 21; Project 1 begun |
| 4. Make it sing and draw | Lab 12; Project 3 | Lab 13; free choice of project |
| 5. Finish | Projects | Lab 4, as a whole-group demonstration; a showcase for visitors |

The week has one language (HyBASIC), three projects to choose from, and something to show at the end of it. Lab 4
comes last on purpose: after a week of *using* tasks and files, the explanation of how it all starts lands on
prepared ground.

## Shape B: a nine-week unit, "Inside a Computer"

Two lessons a week, eighteen in all, for a class that has programmed a little somewhere else. Emulator, with a
built Hydra on the front bench if you have one. Ages 12 to 15.

| Week | Lesson 1 | Lesson 2 | Read before |
|---|---|---|---|
| 1 | Lab 1 | Lab 2 | Ch 1; 2.1, 2.2 |
| 2 | Lab 3 | Lab 3, and its challenge | Ch 6 |
| 3 | Lab 4 | Lab 7 | 7.1-7.3, 7.5; Ch 9 |
| 4 | Lab 5 | Lab 5; Lab 9 begun | 8.1-8.10 |
| 5 | Lab 9 | Lab 6 | 8.11-8.14 |
| 6 | Lab 10 | Lab 15 | Ch 12; 18.1-18.4 |
| 7 | Lab 20 | Lab 20; Lab 21 begun | 23.1-23.8 |
| 8 | Lab 21 | Project 1 or Project 4 | 23.8-23.14 |
| 9 | Project | Showcase, and the quiz (Topic 16) | |

## Shape C: a semester, "From Chips to Programs"

Eighteen weeks, two or three lessons a week. Emulators for everyone, and one or more real Hydras. Ages 14 to 18.

| Weeks | What | Labs | Projects |
|---|---|---|---|
| 1 to 2 | Meeting the Hydra | 1, 2, 3 | |
| 3 to 6 | Inside HydraOS | 4, 5, 6, 7, 8, 9 | 4 or 5 |
| 7 to 9 | Devices | 10, 11, 12, 13, 14 | 3 (or 6, with hardware) |
| 10 | Numbers | 15 | |
| 11 to 14 | A language, properly; a second, briefly | Two of 16-17, 18-19, 20-21; then 22, 23 | 1, 2 or 8 |
| 15 to 17 | Machine language | 24, 25, 26 | 7 |
| 18 | Showcase and assessment | | |

Let students choose their main language in week 11, after a taster lesson of each (the manual's section 6.9, and
Chapter 25, are made for this). A class with two or three languages in it makes Lab 23 come alive.

## Shape D: a year, with a build

The full course: a Hydra built by the class, and then used for everything. Three terms. Ages 14 to 18, in groups
of two or three to a board.

| Term | Bench (one long session a week) | Keyboard (one or two lessons a week) |
|---|---|---|
| 1 | The build: the Companion's Units 1 to 5. Ten to twelve weeks at 90 minutes | On the emulator: Labs 1 to 9, so that students can *use* a Hydra by the day theirs first starts |
| 2 | Hardware projects: Lab 14 Part A; Project 6; an SD card reader for each board | Devices and numbers: Labs 10 to 15; then a language: two of Labs 16 to 21 |
| 3 | Free: a second memory card, a case, a front panel | Labs 22 to 26; a major project of each student's choice; the showcase |

The emulator in term 1 is not a stopgap. It means that the first evening a group's board prints `POST ok`, they
already know what to type at it.

## Shape E: a club

One 90-minute meeting a week, with no end date and members of mixed age who come and go. Don't run a course: run
a workshop.

* **One build at a time**, on the big table, shared by whoever is there: Topic 6.
* **The lab sheets as badges.** Each member works through them at their own speed, and gets the Companion's Skills
  Passport signed as they go. Older members sign for younger ones.
* **A project wall.** Everyone always has a project on the go, and shows it when it's done.
* **A demonstration to open each meeting**, five minutes, by a member: one thing I found out.

## Shape F: a university laboratory

Six three-hour laboratory sessions beside a second-year course in computer organisation or operating systems.
The students can program already. The Hydra's value to them is that the *whole* system is small enough to read:
after the labs, the kernel's source is the further reading.

| Session | Theme | Read | Do |
|---|---|---|---|
| 1 | A small machine, whole | Ch 1, 7, 26 | Labs 4 and 24; trace the reset sequence in section 7.4 against the boot log |
| 2 | Banked memory and protection | Ch 7; Appendix F | Map a task's address space by experiment: `/proc`'s `mem` and `regs` (section 17.8); explain what stops one task reaching another's RAM |
| 3 | Tasks, scheduling and shared state | Ch 7, 17; Appendix K | The samples `race`, `chorus`, `philo` and `prodcons`; measure the scheduler's time slice; write the race, and its fix, in assembly |
| 4 | Names: everything is a file | Ch 9, 12, 17 | Labs 7, 10 and 14 Part B; build a private namespace; compare with Unix mount tables and with Plan 9 |
| 5 | The machine interface | Ch 27; Appendix K | Lab 25; a filter (like the sample `upper`) written against the system calls directly |
| 6 | Seeing inside | Ch 28, 29 | Lab 26; the bug hunt of section 29.8; then read how `db` is itself only a user of `/proc` (29.11) |

A good assessed exercise to end on: *choose one design decision in HydraOS, find it in the source, and argue for
or against it.* Sixteen fixed tasks, bank registers on the zero page, text control files, per-task namespaces:
each is a decision with a cost, and the source is short enough to find them in.

## Choosing

| If you have | Take |
|---|---|
| A week, and no hardware | Shape A |
| A half-term, and a syllabus to cover | Shape B |
| A semester, and freedom | Shape C |
| A year, a workshop, and a budget | Shape D |
| No timetable at all | Shape E |
| Students who can already program | Shape F, or Shape C at double speed |

Whatever the shape, keep three things: **Lab 3 early** (nothing works without it), **a project for every student**
(it's what they'll remember), and **a showcase at the end** (it's why they'll finish).
