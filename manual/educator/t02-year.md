# Topic 2. The Year

This is the course the guide is built around: a full school year, for students of 14 to 18, in teams of four. Each team
builds one Hydra-16, with a Vera X card, a keyboard and a mouse. Then it learns on the machine it made, and ends the
year with a project of its own.

It's a plan to start from, not a rule. The bench times are estimates, made by counting the joints. Write down your own
times in the first year, and change the plan. If you have less than a year, or no workshop, see Topic 18 for five
shorter courses.

## The year at a glance

| | |
|---|---|
| **Who** | 24 students, in six teams of four. One adult who can solder |
| **When** | 36 weeks, in three terms of twelve. Each week has a 90-minute **workshop** and two 50-minute lessons |
| **What each team has** | One Hydra kit and one PC, all year. The PC is the practice Hydra until the real one works. Then it's the Hydra's second seat, beside the Vera X's own screen |
| **What each student has** | A Student Companion, and a directory of their own on the team's SD card |
| **The language** | {{language}}, for commands, scripts and programs. The Hydra's shell is {{language}} too |
| **The labs** | Twenty-one of the twenty-six, with all their extra steps. The five left out are Labs 16 to 19 and Lab 23, which are extras about two other languages |
| **The projects** | Projects 4, 3, 6, 2, 9, 1, 10, 8 and 7, and then Project 11, the team's own |

| Weeks | At the bench | In lessons |
|---|---|---|
| 1-2 | Safety, and practice kits | Meet the computer, and its emulator |
| 3-13 | The main board and the carrier card, from the first joint to the first picture on the screen | HydraOS and first programs, on the emulator: commands, files, tasks, {{language}}, scripts, devices and numbers |
| 14-16 | Faults. The SD card, the keyboard and the mouse | Moving in: two seats, windows, disks and pictures |
| 17-24 | Pins and lights, the mouse, and two projects | {{language}} with the whole Hydra: pictures, codes, a quiz and a game. Machine code begun |
| 25-26 | A project with machine code | The debugger |
| 27-29 | Three weeks in hand | The same |
| 30-35 | The team's own project | The same |
| 36 | The showcase | Reports and the Passport |

**One language.** The manual teaches three, but a class that also builds a computer has time to learn one well. This
edition of the guide has {{language}}. The class's SD card makes {{language}} the shell too. So the language that students learn
for their programs is the one they type at the prompt from Lab 3 on. Commands such as `ls` and `cp` work there as they
do in any shell. A student who wants more can have Labs 16 to 19 as an extension.

**A computer room helps, in weeks 1 to 13.** Until the Hydras work, a team has one PC, and the emulator's page takes
one person's typing at a time. The sheets share the work out, so it can be done. But if you can book a computer room
for lesson 1 in those weeks, everybody types. The emulator is one file, and needs only a browser (Topic 3).

<div class="pagebreak"></div>

## Weeks 1 to 13: the build

**How a week works.** The bench time is three **shifts**: the workshop's two halves, and lesson 2, which is a **bench
lesson** in these weeks. One adult can watch eight students soldering (Topic 4). That's four benches, with two students
at each. So every team has a bench for two of the three shifts. One pair goes to the first, and the other pair to the
second.

| Shift | At the benches, a pair from each | Doing their own work |
|---|---|---|
| The workshop, first half | Teams 1, 2, 3 and 4 | Teams 5 and 6, and the other pairs |
| The workshop, second half | Teams 1, 2, 5 and 6 | Teams 3 and 4, and the other pairs |
| Lesson 2, the bench lesson | Teams 3, 4, 5 and 6 | Teams 1 and 2, and the other pairs |

So each student has one shift at the bench a week, and two shifts of **own work** at the team's PC or on paper. They do
it from the sheets, without you, because you're at the benches. Once a week, all four of a team are off the bench
together. Use that shift for what needs everybody, such as Project 4. Lesson 1 is taught to everybody.

The plan is for boards whose chip sockets were **fitted at the factory**. If yours weren't, see "If your year is
different", below.

| Week | At the bench, for each team | Lesson 1, taught | Own work |
|---|---|---|---|
| 1 | The rules signed, and practice kits (Unit 1). Two teams at a time | Lab 1 | The tools, and the kit counted (Unit 1) |
| 2 | Practice, second turn. Then the teams are fixed for the year (Topic 3) | Lab 2 | Unit 1: reading the parts, and the plan |
| 3 | The sockets inspected. The resistors begun | Lab 3, lesson 1 | Lab 1's and Lab 2's challenges. Reading for Lab 4 |
| 4 | The resistors finished. The ceramic capacitors begun | Lab 3, lesson 2 | Anything not finished in Lab 3, and its challenge |
| 5 | The ceramic capacitors finished. The oscillators, the crystal and the small headers | Lab 4 | Lab 4 extras |
| 6 | The electrolytic capacitors and the fuses. The memory slots begun | Lab 5 | Lab 5 extras |
| 7 | The memory slots, and the serial and audio sockets. The six slots begun | Lab 20 | Lab 20 extras |
| 8 | The slots, the power connector and the battery holder finished. Inspect, and clean | Lab 6 | Lab 6 extras |
| 9 | The carrier card soldered | Lab 7 | The chips programmed, team by team (Unit 2; Chapter 4). Reading for Lab 10 |
| 10 | **The first power test**, with you there. The chips begun | Lab 10 | Lab 10 extras |
| 11 | The chips finished, the battery and the memory card. A spare shift | Lab 15 | Lab 9 |
| 12 | **The first switch-on**, with you there | Lab 12 | Lab 12 extras. The first quiz paper |
| 13 | The Vera X, stage by stage | Lab 21 | Lab 21 extras |

* **The order of the labs** follows what each one needs, not its number. Lab 20, the first {{language}} programs, comes
  before Lab 6's scripts and Lab 10. Lab 8 waits until the team has two seats, and Lab 11 until it has a real SD card.
* **The Vera X's carrier card** is the manual's Chapter 7, and the Build Log's Unit 7. Solder the card in week 9, but
  don't put it in the Hydra until the Hydra works without it.
* **Programming the chips** needs no iron and no board, so it's a job for a pair at the PC, and a team that's ahead can
  do it in any week before. One programmer serves two teams. Each pair needs about a shift. Check the settings on the
  screen yourself before anyone presses the button on the carrier card's ATtiny861. A wrong setting there can leave the
  chip dead to an ordinary programmer.
* **The teams drift apart.** That's normal, and Topic 6 says what to do about it. Don't hold lesson 1 back for a slow
  board, because lesson 1 doesn't need one.

<div class="pagebreak"></div>

## Weeks 14 to 36: the team's own Hydra

Now everybody is at the Hydras at once, two at each seat. There's no bench lesson, so lesson 2 is a taught lesson
again. A workshop counts as two lessons.

| Week | Workshop | Lesson 1 | Lesson 2 |
|---|---|---|---|
| 14 | The SD card module on J18 (section 16.2). The keyboard and the mouse. `hwtest`, on every Hydra | Lab 8. Read section 8.12 first | **Moving in** (below) |
| 15 | Project 4. Faults | Lab 11, and the first weekly copy | Faults, and catch-up |
| 16 | Faults. If your Hydra works: Project 3 | Lab 13 | Lab 13 extras. Faults |
| 17 | Lab 14 and its extras, with a real LED | Lab 22 | Lab 22 extras |
| 18 | Project 6, lessons 1 and 2 | Project 2, lesson 1 | Project 2, lesson 2 |
| 19 | Project 6, lesson 3, and one of its changes | Project 9, lesson 1 | Project 9, lesson 2 |
| 20 | **The mouse and sprites** (below) | Project 1, lesson 1 | Project 1, lesson 2 |
| 21 | Catch-up. Project 3, for a team that missed it | Project 1, lesson 3 | Project 1's challenge |
| 22 | Catch-up, and the challenges of Projects 2 and 9 | Project 10, lesson 1 | Project 10, lesson 2 |
| 23 | Project 8, lessons 1 and 2 | Lab 24 | Lab 24 extras |
| 24 | Project 8's challenge, with a sprite in it | Lab 25 | Lab 25 extras. The second quiz paper |
| 25 | Project 7, lessons 1 and 2 | Lab 26 | Lab 26 extras |
| 26 | Teams race their machine code. Ideas for Project 11 | Project 7, lesson 3 | The third quiz paper |
| 27-29 | **Three weeks in hand** (below) | | |
| 30-35 | Project 11 | Project 11 | Project 11 |
| 36 | The showcase | Reports | The Passport, and packing up |

**Moving in, week 14.** Each team's work is on the emulator's SD card. Bring it over: on the team's PC, use **Save
card**, and then copy the directories out of the card file with the PC tools (section 2.6), or start the PC tool with
the card file in place of a folder. The Hydra sees the file's directories in `/pc`, and `cp -r /pc/bob /sd/0` copies
one across. Then put up the sheet for the wall, and do the end-of-lesson routine for the first time (Topic 3).

**The mouse and sprites, week 20.** No lab sheet covers these yet, so it's a workshop from the manual. The end of Topic
5 has a plan for it, with a short program that works.

**Three weeks in hand, weeks 27 to 29.** Something always goes wrong. A board has a stubborn fault, or the school
closes for snow. These weeks are for that. If you don't need them, let each team choose:

* **a second language**: Labs 16 and 17 for {{hybasic: HyForth ~ hylang: HyForth ~ hyforth: HyBASIC}}, or Labs 18 and 19 for {{hybasic: hylang ~ hylang: HyBASIC ~ hyforth: hylang}}, and then Lab 23, which compares all
  three;
* **the grid**: two teams make pages, and read each other's (Chapter 28). It makes a fine showcase;
* **an early start on Project 11.**

**A team whose Hydra doesn't work yet** does the same lessons on its PC, with the emulator, or on the class's spare
Hydra (Topic 3). Its fault diary is real work, and Topic 7 gives marks for it.

## If your year is different

**Your boards have no sockets.** Then the class solders 1,136 more joints, and each team needs 30 shifts, not 22. The
build runs to week 17. Rows 14 to 26 of the plan move on by four weeks, so they become weeks 18 to 30. The three weeks
in hand go, and Project 11 has five weeks, not six. In weeks 14 to 17, teach Labs 13 and 22 and Projects 2 and 9 in
lesson 1, on the emulator, with the rest of each as own work. That leaves eight lessons free in rows 16 to 19, and
those are now your time in hand.

**You have a second adult who can solder.** Eight benches can run at once, so every main board is at a bench for all
three shifts, and the carrier cards use the other two benches. The build takes about seven weeks, or ten for boards
with no sockets. It ends in week 9, or in week 12. That's worth more than any other change you can make here.

**You have only one lesson a week as well as the workshop.** Then there's no bench lesson, and with one adult the
build takes about 17 weeks, or 23. Leave out the labs' extras, and look hard for that second adult.

**Your class isn't 24.** Keep to teams of four, with one team of three or five if you must. With one adult,
six teams fill the benches exactly. A seventh team makes the build two weeks longer, and an eighth makes it four.

**Your lessons aren't 50 minutes.** Topic 18's section "Fitting your timetable" shows how a lab fits into 45, 60 or 90
minutes.

**You report by semester.** Weeks 1 to 18 are the first. If the build went to plan, its rubric can be marked in week
16.

| Adults who can solder | Bench time each week | Weeks to build, sockets fitted | Weeks to build, no sockets |
|---|---|---|---|
| One | The workshop | 17 | 23 |
| **One** | **The workshop and the bench lesson** | **11** | 15 |
| Two | The workshop | 10 | 14 |
| Two | The workshop and the bench lesson | 7 | 10 |

The table is for six teams, after two weeks of practice, and before any faults. Topic 6 shows where the numbers come
from.

## What the year is for, and how it's marked

**By the end, students can:**

* build a computer to a standard, find its faults by method, and drive its pins and its SD card;
* use HydraOS fluently, and explain how it starts, shares the processor, and names everything as a file;
* share one machine, and one program, with three other people;
* write and debug {{language}} programs of 20 to 50 lines, which use the Hydra's files, commands and devices;
* write, assemble and single-step machine code, and use it to speed up a program;
* plan, build and show a project of their own.

**Passport:** every skill except the four extras, which are about the other two languages. A student who takes one of
them in weeks 27 to 29 earns some of those too.

| Week | What | How |
|---|---|---|
| 2 | Care and safety | Pass or fail, before anyone solders the Hydra. A 0 on Topic 7's build rubric is a fail |
| Every week | The lab sheets | A glance at them all, and one question marked for each student, 0 to 3 (Topic 7) |
| 3 to 16 | The Team Build Log | Initialled every shift. You look at each team's every two weeks |
| 16 | The build | Topic 7's build rubric, from the log, the fault diary, and a question for each student at the bench |
| 15, 21, 26 and 35 | Projects 4, 1, 7 and 11 | Topic 7's rubric in full. One mark for the team, and three for each student |
| 16, 19 and 24 | Projects 3, 6 and 8 | One mark for the team: does it work? |
| 18, 19 and 22 | Projects 2, 9 and 10 | Not marked. Ask each team to show you theirs, and sign the Passport skills they show |
| 12, 24 and 26 | The three quiz papers (below) | On their own, in a lesson or as homework: 40, 35 and 20 minutes |
| 36 | The showcase | Not marked. It's why they'll finish |

Everything but the seven "It works" marks belongs to one student. So a report never rests on what a team did. Topic 17
has the year's markbook, with a page for the labs and a page for the rest, in teams.

**The quiz papers** are lists of questions from Topic 16's bank. "2.4" means Set 2, question 4. Topic 16 gives each
question its marks, and allows about two minutes for every three. On the paper, four of Set 7's questions show the
Hydra's output alone, with a typed line left blank. Topic 16 says which line.

* **The first, week 12:** 1.1 to 1.5, 1.7, 1.9 and 1.10; 2.1 to 2.3, 2.5 to 2.8 and 2.10; 6.1 to 6.6; 7.1, 7.2 and 7.4.
  It has 55 marks.
* **The second, week 24:** 3.1, 3.4, 3.6 and 3.8 to 3.10; 4.1, 4.3, 4.4, 4.7 to 4.9 and 4.11; 6.7 to 6.10; 7.3, 7.6, 7.7
  and 7.9. It has 54 marks.
* **The third, week 26:** 4.10; 5.1, 5.3 to 5.7, 5.9 and 5.10; 7.10. It has 25 marks.

## Materials, for six teams

Topic 3 has the full kit list for a Hydra, and Part Four has it as a form to tick. In short:

* six Hydra kits, spares, and one more Hydra that you've built yourself;
* six PCs that stay put, one for each team, set up from Part Four's sheet for the school's IT staff;
* five soldering stations: one for each of four benches, and one for practice and repairs;
* a multimeter for each bench, glasses for everyone and for visitors, and the extraction that Topic 4 asks for;
* three chip programmers, with PLCC-32 adapters;
* 24 practice kits;
* for each team, a small powered speaker, or two pairs of headphones and a splitter;
* for each team: four LEDs (one for Lab 14, and a red, an amber and a green), four 2.2K resistors, and wire;
* a Student Companion for each student (227 pages), or each part as it's needed;
* one *Team Build Log* (45 pages) for each team, kept with the Hydra;
* one manual for each team at least, on paper, because the Navigator reads from it.

<div class="pagebreak"></div>

## The pieces, and their sizes

A **lesson** means 50 minutes at the keyboard, in this guide and in the Companion. Topic 5 shows how a lab fills
one. The lessons in the tables are for most students aged 14 and up. For younger students or slow typists, allow
half as long again.

Every lab's **core** fits one lesson, except Lab 3's, which takes two. Eighteen labs also have **extra steps**, which
fill a second lesson. The table counts them in its "With extras" column. A plan counts each lab's core, and adds
the extras where it has room. Topic 5's note for each lab says which steps are its core.

"Reads" is the reading to set *before* the lab. The table is made from the lab sheets' own boxes, so a sheet and
this table always give the same lessons and reading.

<!-- if hybasic -->
<!-- generated: tools/labtable.js -->

| Lab | Core | With extras | Reads | Needs | After labs |
|---|---|---|---|---|---|
| 1 Meet the Computer | 1 | 1 | Ch 1 | The manual's Figure 1-1 or a real board to look at, and a Hydra or an emulator for the last part |  |
| 2 A Hydra on Your PC | 1 | 1 | 2.1, 2.2 | A PC with a web browser, and your class's page for the emulator, `hydra-16-hybasic.html` |  |
| 3 First Steps | 2 | 2 | Ch 8 | A Hydra at its `0:/>` prompt | 2 |
| 4 From Power to Prompt | 1 | 2 | 9.1-9.3, 9.5 (dip into 9.4 for the messages) | A Hydra at its prompt | 3 |
| 5 Talking to the Shell | 1 | 2 | 10.2, 10.6, 10.7, 10.9, 10.10 | A Hydra at its prompt | 3 |
| 6 Scripts | 1 | 2 | 26.3, 11.7 | A Hydra at its `0:/>` prompt | 5 and 20 |
| 7 The Tree of Files | 1 | 1 | Ch 11 | A Hydra at its `0:/>` prompt | 3 |
| 8 Two Consoles, and Windows | 1 | 1 | 18.2, 12.1-12.4, 12.7, 12.8 | A Hydra with a Vera X, on a terminal at least 80 columns wide | 4 |
| 9 A Command Hunt | 1 | 1 | Ch 13 | A Hydra, and the manual open at Chapter 13 | 5 |
| 10 Devices Are Files | 1 | 2 | Ch 14; 15.4, 15.6, 15.7 | A Hydra at its `0:/>` prompt | 7 and 20 |
| 11 Disks | 1 | 1 | Ch 16 | A Hydra with an SD card (the emulator has one), and the PC tool with a folder for step 7 (section 6.2) | 7 |
| 12 Sound | 1 | 2 | 17.1, 17.2, 17.4, 17.6, 17.7 | A Hydra with headphones or a speaker | 3 |
| 13 Pictures | 1 | 2 | 18.1-18.4 | A Hydra with a Vera X | 3 |
| 14 Pins, and the System's Own Files | 1 | 2 | 19.1, 19.2, 19.5, 19.7, 19.8 | A real Hydra, an LED, a 2.2K resistor and three wires for Part A | 10 |
| 15 Numbers and Bases | 1 | 1 | 20.1-20.4, 20.7 | A Hydra | 1 and 3 |
| 16 HyForth: The Stack (an extra) | 1 | 2 | 21.1-21.6 | A Hydra | 3 |
| 17 HyForth: Decisions, Loops and Programs (an extra) | 1 | 2 | 21.7-21.17 | A Hydra | 16 |
| 18 hylang: Expressions and Functions (an extra) | 1 | 2 | 23.1-23.5 | A Hydra | 3 |
| 19 hylang: Lists, Decisions and Programs (an extra) | 1 | 2 | 23.6-23.16 | A Hydra | 18 |
| 20 HyBASIC: First Programs | 1 | 2 | 25.1-25.8 | A Hydra | 3 |
| 21 HyBASIC: Bigger Programs | 1 | 2 | 25.8-25.14 | A Hydra | 20 |
| 22 HyBASIC Meets the Hydra | 1 | 2 | Ch 26 | A Hydra, with sound for the extra steps, and a Vera X for step 8 | 6, 12 and 21 |
| 23 Three Languages (an extra) | 1 | 2 | Ch 27 | A Hydra | 21 |
| 24 The 65C02, on Paper | 1 | 2 | Ch 30 | A pencil, the manual, and Appendix D | 1 and 15 |
| 25 Your First Machine Code | 1 | 2 | 31.1-31.9, 31.18 | A Hydra | 24 |
| 26 Taking Programs Apart | 1 | 2 | 32.1-32.3; 33.1-33.7 | A Hydra, and `stars.s` from Lab 25 | 25 |
| **Total, without the extras** | **22** | **35** | | | |

Labs 16, 17, 18, 19 and 23 are extras, which a course can leave out. They come to 10 lessons, and the totals leave them out. For the other 21 labs, every lab's core is one lesson, except Lab 3's, which is two, so the cores come to 22 lessons. Of the 21 labs, 13 have extra steps, for a second lesson where a course has time. With all of them, the labs come to 35 lessons.

<!-- end generated: tools/labtable.js -->
<!-- if hylang -->
<!-- generated: tools/labtable.js -->

| Lab | Core | With extras | Reads | Needs | After labs |
|---|---|---|---|---|---|
| 1 Meet the Computer | 1 | 1 | Ch 1 | The manual's Figure 1-1 or a real board to look at, and a Hydra or an emulator for the last part |  |
| 2 A Hydra on Your PC | 1 | 1 | 2.1, 2.2 | A PC with a web browser, and your class's page for the emulator, `hydra-16-hylang.html` |  |
| 3 First Steps | 2 | 2 | Ch 8 | A Hydra at its `0:/>` prompt | 2 |
| 4 From Power to Prompt | 1 | 2 | 9.1-9.3, 9.5 (dip into 9.4 for the messages) | A Hydra at its prompt | 3 |
| 5 Talking to the Shell | 1 | 2 | 10.2, 10.6, 10.7, 10.9, 10.10 | A Hydra at its prompt | 3 |
| 6 Scripts | 1 | 2 | 24.3, 11.7 | A Hydra at its `0:/>` prompt | 5 and 20 |
| 7 The Tree of Files | 1 | 1 | Ch 11 | A Hydra at its `0:/>` prompt | 3 |
| 8 Two Consoles, and Windows | 1 | 1 | 18.2, 12.1-12.4, 12.7, 12.8 | A Hydra with a Vera X, on a terminal at least 80 columns wide | 4 |
| 9 A Command Hunt | 1 | 1 | Ch 13 | A Hydra, and the manual open at Chapter 13 | 5 |
| 10 Devices Are Files | 1 | 2 | Ch 14; 15.4, 15.6, 15.7 | A Hydra at its `0:/>` prompt | 7 and 20 |
| 11 Disks | 1 | 1 | Ch 16 | A Hydra with an SD card (the emulator has one), and the PC tool with a folder for step 7 (section 6.2) | 7 |
| 12 Sound | 1 | 2 | 17.1, 17.2, 17.4, 17.6, 17.7 | A Hydra with headphones or a speaker | 3 |
| 13 Pictures | 1 | 2 | 18.1-18.4 | A Hydra with a Vera X | 3 |
| 14 Pins, and the System's Own Files | 1 | 2 | 19.1, 19.2, 19.5, 19.7, 19.8 | A real Hydra, an LED, a 2.2K resistor and three wires for Part A | 10 |
| 15 Numbers and Bases | 1 | 1 | 20.1-20.4, 20.7 | A Hydra | 1 and 3 |
| 16 HyForth: The Stack (an extra) | 1 | 2 | 21.1-21.6 | A Hydra | 3 |
| 17 HyForth: Decisions, Loops and Programs (an extra) | 1 | 2 | 21.7-21.17 | A Hydra | 16 |
| 18 HyBASIC: First Programs (an extra) | 1 | 2 | 25.1-25.8 | A Hydra | 3 |
| 19 HyBASIC: Bigger Programs (an extra) | 1 | 2 | 25.8-25.14 | A Hydra at its `0:/>` prompt | 18 |
| 20 hylang: First Programs | 1 | 2 | 23.1-23.5, 23.8 | A Hydra | 3 |
| 21 hylang: Lists, Loops and Bigger Programs | 1 | 2 | 23.6-23.12 | A Hydra at its `0:/>` prompt | 20 |
| 22 hylang Meets the Hydra | 1 | 2 | Ch 24 | A Hydra, with sound for the extra steps, and a Vera X for step 8 | 6, 12 and 21 |
| 23 Three Languages (an extra) | 1 | 2 | Ch 27 | A Hydra | 21 |
| 24 The 65C02, on Paper | 1 | 2 | Ch 30 | A pencil, the manual, and Appendix D | 1 and 15 |
| 25 Your First Machine Code | 1 | 2 | 31.1-31.9, 31.18 | A Hydra | 24 |
| 26 Taking Programs Apart | 1 | 2 | 32.1-32.3; 33.1-33.7 | A Hydra, and `stars.s` from Lab 25 | 25 |
| **Total, without the extras** | **22** | **35** | | | |

Labs 16, 17, 18, 19 and 23 are extras, which a course can leave out. They come to 10 lessons, and the totals leave them out. For the other 21 labs, every lab's core is one lesson, except Lab 3's, which is two, so the cores come to 22 lessons. Of the 21 labs, 13 have extra steps, for a second lesson where a course has time. With all of them, the labs come to 35 lessons.

<!-- end generated: tools/labtable.js -->
<!-- if hyforth -->
<!-- generated: tools/labtable.js -->

| Lab | Core | With extras | Reads | Needs | After labs |
|---|---|---|---|---|---|
| 1 Meet the Computer | 1 | 1 | Ch 1 | The manual's Figure 1-1 or a real board to look at, and a Hydra or an emulator for the last part |  |
| 2 A Hydra on Your PC | 1 | 1 | 2.1, 2.2 | A PC with a web browser, and your class's page for the emulator, `hydra-16-hyforth.html` |  |
| 3 First Steps | 2 | 2 | Ch 8 | A Hydra at its `0:/>` prompt | 2 |
| 4 From Power to Prompt | 1 | 2 | 9.1-9.3, 9.5 (dip into 9.4 for the messages) | A Hydra at its prompt | 3 |
| 5 Talking to the Shell | 1 | 2 | 10.2, 10.6, 10.7, 10.9, 10.10 | A Hydra at its prompt | 3 |
| 6 Scripts | 1 | 2 | 22.2, 21.16, 11.7 | A Hydra at its `0:/>` prompt | 5 and 20 |
| 7 The Tree of Files | 1 | 1 | Ch 11 | A Hydra at its `0:/>` prompt | 3 |
| 8 Two Consoles, and Windows | 1 | 1 | 18.2, 12.1-12.4, 12.7, 12.8 | A Hydra with a Vera X, on a terminal at least 80 columns wide | 4 |
| 9 A Command Hunt | 1 | 1 | Ch 13 | A Hydra, and the manual open at Chapter 13 | 5 |
| 10 Devices Are Files | 1 | 2 | Ch 14; 15.4, 15.6, 15.7 | A Hydra at its `0:/>` prompt | 7 and 20 |
| 11 Disks | 1 | 1 | Ch 16 | A Hydra with an SD card (the emulator has one), and the PC tool with a folder for step 7 (section 6.2) | 7 |
| 12 Sound | 1 | 2 | 17.1, 17.2, 17.4, 17.6, 17.7 | A Hydra with headphones or a speaker | 3 |
| 13 Pictures | 1 | 2 | 18.1-18.4 | A Hydra with a Vera X | 3 |
| 14 Pins, and the System's Own Files | 1 | 2 | 19.1, 19.2, 19.5, 19.7, 19.8 | A real Hydra, an LED, a 2.2K resistor and three wires for Part A | 10 |
| 15 Numbers and Bases | 1 | 1 | 20.1-20.4, 20.7 | A Hydra | 1 and 3 |
| 16 HyBASIC: First Programs (an extra) | 1 | 2 | 25.1-25.8 | A Hydra | 3 |
| 17 HyBASIC: Bigger Programs (an extra) | 1 | 2 | 25.8-25.14 | A Hydra at its `0:/>` prompt | 16 |
| 18 hylang: Expressions and Functions (an extra) | 1 | 2 | 23.1-23.5 | A Hydra | 3 |
| 19 hylang: Lists, Decisions and Programs (an extra) | 1 | 2 | 23.6-23.16 | A Hydra | 18 |
| 20 HyForth: First Words | 1 | 2 | 21.1-21.8, 21.16 | A Hydra | 3 |
| 21 HyForth: Loops, Variables and Bigger Programs | 1 | 2 | 21.7-21.17 | A Hydra at its `0:/>` prompt | 20 |
| 22 HyForth Meets the Hydra | 1 | 2 | Ch 22 | A Hydra, with sound for the extra steps, and a Vera X for step 8 | 6, 12 and 21 |
| 23 Three Languages (an extra) | 1 | 2 | Ch 27 | A Hydra | 21 |
| 24 The 65C02, on Paper | 1 | 2 | Ch 30 | A pencil, the manual, and Appendix D | 1 and 15 |
| 25 Your First Machine Code | 1 | 2 | 31.1-31.9, 31.18 | A Hydra | 24 |
| 26 Taking Programs Apart | 1 | 2 | 32.1-32.3; 33.1-33.7 | A Hydra, and `stars.s` from Lab 25 | 25 |
| **Total, without the extras** | **22** | **35** | | | |

Labs 16, 17, 18, 19 and 23 are extras, which a course can leave out. They come to 10 lessons, and the totals leave them out. For the other 21 labs, every lab's core is one lesson, except Lab 3's, which is two, so the cores come to 22 lessons. Of the 21 labs, 13 have extra steps, for a second lesson where a course has time. With all of them, the labs come to 35 lessons.

<!-- end generated: tools/labtable.js -->
<!-- end if -->

The projects' lessons come from their sheets too. Six of them have one more lesson for their challenge, where a
plan has room.

| Project | Lessons | Written in | Needs | After |
|---|---|---|---|---|
| 1 A Quiz | 3, and 1 for the challenge | {{language}} | Any Hydra | Labs 20, 21 |
| 2 Turtle Pictures | 2, and 1 for the challenge | {{language}} | A Vera X | Lab 21 |
| 3 A Round for Two Voices | 2, and 1 for the challenge | MML | Sound | Lab 12 |
| 4 Your Own Command | 2 | {{language}} | A Hydra with an SD card | Labs 5, 6 |
| 5 A Program in the Background | 2 | {{language}} | A Hydra with an SD card | Labs 4, 6 |
| 6 A Traffic Light | 3 | {{language}} | A real Hydra, three LEDs | Lab 14 |
| 7 Faster, with Machine Code | 3 | {{language}} and assembly | Any Hydra | Labs 21, 24, 25 |
| 8 A Game: Catch the Stars | 2, and 1 for the challenge | {{language}} | Any Hydra | Labs 10, 20, 21 |
| 9 Secret Codes | 2, and 1 for the challenge | {{language}} | Any Hydra | Labs 6, 21 |
| 10 A Game for Two: Who's Quickest? | 2, and 1 for the challenge | {{language}} | Any Hydra | Labs 21, 22 |
| 11 Your Own | 4 | Any | A Hydra, and an idea | Another project |

The projects come to 27 lessons, or 33 with every challenge. A project builds on its labs' extra steps as well as
their cores. Where a class did only a lab's core, give the project's first lesson to the extra steps it needs.

**The build** has a book of its own, the *Team Build Log*, with one copy for each Hydra. A team needs about 22 turns of
45 minutes at a bench, or 30 if the sockets aren't fitted yet. That's the main board and the Vera X's carrier card,
from the first joint to a picture on the screen. Topic 6 has the sums.

### Reading a plan

* "Lab 5" in a grid means the lab's core, which is one lesson. "Lab 5 extras" means its extra steps, which take a
  second lesson. Lab 3's core is two lessons, and the grids give it two slots.
* The reading goes before each lab, as the table of labs gives it. Set it as homework, or as own work in the build
  weeks.
* The Passport skills are counted down each section of the Companion's Skills Passport. "Using 3" is the third
  skill under "Using the Hydra". The table below says where each one is earned.

## Where the Passport's skills are earned

| Section | Each skill, and where it's earned |
|---|---|
| Building | 1 Working safely: Unit 1, and every bench session. 2 Reading values: Unit 1. 3 Good joints: Unit 1's practice, and Unit 3. 4 Repairing a bridge: Unit 1's practice. 5 Fitting a chip: Unit 4. 6 Measuring: Unit 4's power test. 7 Finding a fault: Unit 6 |
| Using the Hydra | 1 Starting it: Lab 2. 2 Typing and fixing, 3 stopping and getting out, and 5 making and removing files: Lab 3. 4 Finding my way: Lab 7. 6 Keeping work safe: Labs 3 and 11. 7 Windows: Lab 8. 8 Looking a command up: Lab 9. 9 Pipes and output to a file: Lab 5. 10 A script as a command: Lab 6's extra steps, or Project 4. 11 Background programs: Lab 4, or Project 5 |
| Devices | 1 A control file, and 6 colours by escape sequence: Lab 10. 2 Checking a disk: Lab 11. 3 A tune: Lab 12's extra steps, or Project 3. 4 A picture: Lab 13. 5 A pin and an LED: Lab 14's Part A, or Project 6 |
| Programming | 1 Binary and hex: Labs 1 and 15. 2 {{language}}: Lab 20, or Projects 1 and 8. 3 A loop, a decision and a variable: Lab 20. {{hybasic: 4 A `SUB` and a `FUNCTION`: Lab 21's extra steps, or Project 2. ~ hylang: 4 Functions of my own, one using another: Lab 21's extra steps, or Project 2. ~ hyforth: 4 Words of my own, one using another: Lab 21's extra steps, or Project 2.}} 5 A program in a file: Labs 6 and 21. 6 Commands and files from a program: Labs 6 and 22, or Project 4. 7 Waiting for a key and a time at once: Lab 22's extra steps, or Project 10. 8 Testing small parts: Lab 21, or any project. 9 Explaining my program: any project's interview (Topic 7) |
| Machine language | 1 Registers and flags, and 2 following a program by hand: Lab 24. 3 Writing and assembling: Lab 25, or Project 7. 4 A disassembly, and 5 the debugger: Lab 26 |
| Understanding | 1 The processor, memory and bus: Lab 1. 2 Several programs at once: Labs 4 and 8. 3 What an operating system is for: Labs 4 and 10, and Chapter 9's opening. 4 Everything is a file: Labs 10 and 14. 5 From switch-on to prompt: Lab 4 |
| Extras | 1 {{hybasic: HyForth ~ hylang: HyForth ~ hyforth: HyBASIC}}: Labs 16 and 17. 2 {{hybasic: hylang ~ hylang: HyBASIC ~ hyforth: hylang}}: Labs 18 and 19. 3 Reading another language, and 4 why languages differ: Lab 23 |
| Finished | I built a Hydra-16: Unit 6's signed first switch-on. I finished the labs of my course: the labs in your plan, which you tell the class. I finished a project of my own: any project with its "Seen running by" line signed, or Project 11 |

Three skills, Using 10, Devices 3 and Programming 7, are in a lab's extra steps. A class that does only the cores earns
them through Project 4, Project 3 and Project 10. The Companion's Passport shows each student the same places, beside
each skill.
