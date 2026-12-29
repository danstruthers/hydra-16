# Topic 2. Course Shapes

Nobody teaches all of it. The manual is a year's reading. The cores of the Companion's labs take 27 lessons at a
keyboard, or 45 with every extra step. Its eleven projects take about 27 more, and that's before any soldering. This
topic gives you the pieces and their sizes. Then it gives six ready-made plans, from a single week to a full year,
and shows how to fit any of them to your own timetable.

## The pieces

A **lesson** means 50 minutes at the keyboard, in this guide and in the Companion. Topic 5 shows how a lab fills
one. The lessons in the tables are for most students aged 14 and up. For younger students or slow typists, allow
half as long again.

Every lab's **core** fits one lesson, except Lab 3's, which takes two. Eighteen labs also have **extra steps**, which
fill a second lesson. The table counts them in its "With extras" column. A plan counts each lab's core, and adds
the extras where it has room. Topic 5's note for each lab says which steps are its core.

"Reads" is the reading to set *before* the lab. The table is made from the lab sheets' own boxes, so a sheet and
this table always give the same lessons and reading.

<!-- generated: tools/labtable.js -->

| Lab | Core | With extras | Reads | Needs | After labs |
|---|---|---|---|---|---|
| 1 Meet the Computer | 1 | 1 | Ch 1 | The manual's Figure 1-1 or a real board to look at, and a Hydra or an emulator for the last part |  |
| 2 A Hydra on Your PC | 1 | 1 | 2.1, 2.2 | A PC with a web browser, and the emulator's page, `hydra-16.html` |  |
| 3 First Steps | 2 | 2 | Ch 6 | A Hydra at its `/>` prompt | 2 |
| 4 From Power to Prompt | 1 | 2 | 7.1-7.3, 7.5 (dip into 7.4 for the messages) | A Hydra at its prompt | 3 |
| 5 Talking to the Shell | 1 | 2 | 8.1-8.10 | A Hydra at its prompt | 3 |
| 6 Scripts | 1 | 2 | 8.11-8.14, 9.7 | A Hydra | 5 |
| 7 The Tree of Files | 1 | 1 | Ch 9 | A Hydra at its `/>` prompt | 3 |
| 8 Two Consoles, and Windows | 1 | 1 | 16.2, 10.1-10.4, 10.7, 10.8 | A Hydra with a Vera X, on a terminal at least 80 columns wide | 4 |
| 9 A Command Hunt | 1 | 1 | Ch 11 | A Hydra, and the manual open at Chapter 11 | 5 |
| 10 Devices Are Files | 1 | 2 | Ch 12; 13.4, 13.6, 13.7 | A Hydra at its `/>` prompt | 7 |
| 11 Disks | 1 | 1 | Ch 14 | A Hydra with an SD card (the emulator has one), and the PC tool with a folder for step 7 (section 5.2) | 7 |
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
| 22 Your Language Meets the Hydra | 1 | 2 | Ch 20, 22 or 24 | A Hydra, with sound for the extra steps, and a Vera X for step 8 | 12, and 17, 19 or 21 for your language |
| 23 Three Languages | 1 | 2 | Ch 25 | A Hydra, and the Learning chapter of at least one language behind you | 17, 19 or 21 |
| 24 The 65C02, on Paper | 1 | 2 | Ch 27 | A pencil, the manual, and Appendix D | 1 and 15 |
| 25 Your First Machine Code | 1 | 2 | 28.1-28.9, 28.18 | A Hydra | 24 |
| 26 Taking Programs Apart | 1 | 2 | 29.1-29.3; 30.1-30.7 | A Hydra, and `stars.s` from Lab 25 | 25 |
| **Total** | **27** | **45** | | | |

Every lab's core is one lesson, except Lab 3's, which is two, so the cores come to 27 lessons. Of the 26 labs, 18 have extra steps, for a second lesson where a course has time. With all of them, the labs come to 45 lessons.

<!-- end generated: tools/labtable.js -->

The projects' lessons come from their sheets too. Six of them have one more lesson for their challenge, where a
plan has room.

| Project | Lessons | Language | Needs | After |
|---|---|---|---|---|
| 1 A Quiz | 3, and 1 for the challenge | HyBASIC | Any Hydra | Labs 20, 21 |
| 2 Turtle Pictures | 2, and 1 for the challenge | HyForth | A Vera X | Labs 16, 17 |
| 3 A Round for Two Voices | 2, and 1 for the challenge | MML | Sound | Lab 12 |
| 4 Your Own Command | 2 | rc | A Hydra with an SD card | Labs 5, 6 |
| 5 A Program in the Background | 2 | rc | A Hydra with an SD card | Labs 4, 6 |
| 6 A Traffic Light | 3 | rc | A real Hydra, three LEDs | Lab 14 |
| 7 Faster, with Machine Code | 3 | HyBASIC or HyForth, and assembly | Any Hydra | Labs 24, 25, and 21 or 17 |
| 8 A Game: Catch the Stars | 2, and 1 for the challenge | HyBASIC | Any Hydra | Labs 10, 20, 21 |
| 9 Secret Codes | 2, and 1 for the challenge | hylang | Any Hydra | Labs 18, 19 |
| 10 A Game for Two: Who's Quickest? | 2, and 1 for the challenge | hylang | Any Hydra | Labs 18, 19, 22 |
| 11 Your Own | 4 | Any | A Hydra, and an idea | Another project |

The projects come to 27 lessons, or 33 with every challenge. A project builds on its labs' extra steps as well as
their cores. Where a class did only a lab's core, give the project's first lesson to the extra steps it needs.

**The build** has a book of its own, the *Team Build Log*, with one copy for each board. One board takes 15 to 20 hours
of bench time, however many hands share it. The memory card comes ready-made. Topic 6 says how to share the work, with
one board or a board for each group.

## Choosing a shape

Each shape below has its own plan: a grid that adds up, what students can do at the end, the Passport skills they
earn, an assessment calendar, a quiz paper and a materials list. Each starts on a new page, so you can copy it.

| Shape | Time | Ages | The Hydra | Labs | Projects | Does it fit? |
|---|---|---|---|---|---|---|
| **A**, a week | 5 days of four 75-minute sessions | 12 and up | Emulator only | 12 cores, 2 labs' extras | One, of three | Yes |
| **B**, a quarter | 9 weeks, 2 lessons a week: 18 lessons | 12 to 15 | Emulator; a real one at the front if you have it | 12 cores, 1 lab's extras | Project 4 | Yes, with no lesson spare. Project 1 instead needs two more |
| **C**, a semester | 18 weeks, 2 or 3 lessons a week: 36 or 54 | 14 to 18 | Emulators, and one or more real Hydras | 24 cores; most extras at 3 a week | 3, or 4 at 3 a week | Yes, with no lesson spare at 2 a week |
| **D**, a year with a build | 36 weeks: a 90-minute workshop and 2 lessons a week | 14 to 18 | A board for each group of three | 24 cores, all their extras | 6, ending with Project 11 | Yes. With one adult the build runs into term 2 |
| **E**, a club | A 90-minute meeting a week, with no end | Mixed | One build at a time | Routes of 8 to 15 | Always one on the go | There's no end to fit |
| **F**, a university lab | 6 three-hour sessions, and 2 more if you like | University | Emulators; a real Hydra helps | 7 | None: lab reports and an essay | Yes, over 6 to 12 weeks |

| If you have | Take |
|---|---|
| A week, and no hardware | Shape A |
| A quarter or a half-term, and a syllabus to cover | Shape B (a half-term: see "Fitting your timetable") |
| A semester, and freedom | Shape C |
| A year, a workshop, and a budget | Shape D |
| No timetable at all | Shape E |
| Students who can already program | Shape F, or Shape C at double speed |

Whatever the shape, keep three things. Do **Lab 3 early**, because nothing works without it. Give **every student a
project**, because it's what they'll remember. And end with **a showcase**, because it's why they'll finish.

### Reading the plans

* "Lab 5" in a grid means the lab's core, which is one lesson. "Lab 5 extras" means its extra steps, which take a
  second lesson. Lab 3's core is two lessons, and the grids give it two slots.
* The reading goes before each lab, as the table of labs gives it. Shapes A and E can't set homework, so their
  plans do the reading in the session.
* The quiz papers are lists of questions from Topic 16's bank. "2.4" means Set 2, question 4. Topic 16 gives each
  question its marks, and allows about two minutes for every three. On the paper, four of Set 7's questions show the
  Hydra's output alone, with a typed line left blank. Topic 16 says which line.
* The Passport skills are counted down each section of the Companion's Skills Passport. "Using 3" is the third
  skill under "Using the Hydra". The table below says where each one is earned.
* Topic 18 has a markbook for each shape, with a column for each thing its assessment calendar marks.

### Where the Passport's skills are earned

| Section | Each skill, and where it's earned |
|---|---|
| Building | 1 Working safely: Unit 1, and every bench session. 2 Reading values: Unit 1. 3 Good joints: Unit 1's practice, and Unit 2. 4 Repairing a bridge: Unit 1's practice. 5 Fitting a chip: Unit 3. 6 Measuring: Unit 3's power test. 7 Finding a fault: Unit 5 |
| Using the Hydra | 1 Starting it: Lab 2. 2 Typing and fixing, 3 stopping and getting out, and 5 making and removing files: Lab 3. 4 Finding my way: Lab 7. 6 Keeping work safe: Labs 3 and 11. 7 Windows: Lab 8. 8 Looking a command up: Lab 9. 9 Pipes and output to a file: Lab 5. 10 A script as a command: Lab 6's extra steps, or Project 4. 11 Background programs: Lab 4, or Project 5 |
| Devices | 1 A control file, and 6 colours by escape sequence: Lab 10. 2 Checking a disk: Lab 11. 3 A tune: Lab 12's extra steps, or Project 3. 4 A picture: Lab 13. 5 A pin and an LED: Lab 14's Part A, or Project 6 |
| Programming | 1 Binary and hex: Labs 1 and 15. 2 HyBASIC: Lab 20, or Projects 1 and 8. 3 HyForth: Labs 16 and 17, or Project 2. 4 hylang: Labs 18 and 19, or Projects 9 and 10. 5 A loop, a decision and a variable, and 6 a program in a file: Lab 17, 19 or 21. 7 Waiting for a key and a time at once: Lab 22's extra steps, or Project 10. 8 Reading another language: Lab 23. 9 Testing small parts: Lab 17, or any project. 10 Explaining my program: any project's interview (Topic 7) |
| Machine language | 1 Registers and flags, and 2 following a program by hand: Lab 24. 3 Writing and assembling: Lab 25, or Project 7. 4 A disassembly, and 5 the debugger: Lab 26 |
| Understanding | 1 The processor, memory and bus: Lab 1. 2 Several programs at once: Labs 4 and 8. 3 What an operating system is for: Labs 4 and 10, and Chapter 7's opening. 4 Everything is a file: Labs 10 and 14. 5 Why languages differ: Lab 23. 6 From switch-on to prompt: Lab 4 |
| Finished | I built a Hydra-16: Unit 5's signed first switch-on. I finished the labs of my course: the labs of your shape, which you tell the class. I finished a project of my own: any project with its "Seen running by" line signed, or Project 11 |

Three skills, Using 10, Devices 3 and Programming 7, are in a lab's extra steps. A class that does only the cores earns
them through Project 4, Project 3 and Project 10. The Companion's Passport shows each student the same places, beside
each skill.

<div class="pagebreak"></div>

## Shape A: a week (emulator only)

This shape is for a holiday camp or an activity week: five days, with four 75-minute sessions a day. There's no
soldering and no hardware, and it suits ages 12 and up. The week has one language, HyBASIC, one project for each
student, and a showcase at the end.

**A session.** A lab session starts with 15 minutes of its reading, done in the room with the manual open. Read
only the sections the lab's steps point to. Then comes the lab's core, in Topic 5's 50-minute shape, and 10 minutes
for the ★ challenge or a break. An extras session starts with a 5-minute recap, and ends with the challenge.

| Day | Session 1 | Session 2 | Session 3 | Session 4 |
|---|---|---|---|---|
| 1. Meet it | Lab 1 | Lab 2 | Lab 3, lesson 1 | Lab 3, lesson 2 |
| 2. Command it | Lab 5 | Lab 7 | Lab 6 | Lab 9 |
| 3. Program it | Lab 20 | Lab 20 extras, and catch-up | Lab 21 | Lab 21 extras |
| 4. Make it sing and draw | Lab 12 | Lab 13 | Project, session 1 | Project, session 2 |
| 5. Show it | Project, session 3 | Lab 4, as a demonstration; the team quiz | Rehearsal; Passport signing | The showcase, for visitors |

**Day 3, session 2.** Lab 20's extras are one step, the block `IF`, which Project 1 uses. Give the rest of the
session to anyone still finishing Lab 20's core, and to its ★ challenge for the others.

**The project.** Each student chooses one on day 4: Project 1 (a quiz), Project 3 (a round) or Project 4 (a
command). Three sessions are four and a half lessons, which is enough for any of them and its challenge. A student
on Project 3 or 4 starts with the extra steps of Lab 12 or Lab 6, which the project builds on.

**Lab 4 comes last on purpose.** The students have spent a week *using* tasks and files, so the explanation of how
it all starts lands on prepared ground. Run it at the projector, from the terminal emulator, in about 30 minutes.
Each step is the lab's own, and the class answers its questions aloud:

1. `cat /dev/kmesg`. Point at the `POST` line and the line that counts the RAM modules.
2. `ps`. Ask which tasks are drivers, and which one is the shell.
3. `sleep 60 &`, then `ps`, then `kill` with the number `ps` showed, then `ps` again. Ask where `sleep` went.
4. `free`. Ask how much memory each task can have.
5. `cat /dev/ticks`, twice, a few seconds apart. Ask how many ticks make a second.
6. <kbd>CTRL</kbd>-<kbd>A</kbd> <kbd>S</kbd>, to show every task at work. End with Topic 5's closing question for
   Lab 4.

**By the end of the week, students can:**

* start the emulator, and keep their work safe on its SD card;
* manage files, join commands with pipes, and write a loop and a function in rc;
* write and run a HyBASIC program with a variable, a loop, a decision and input;
* play a tune and draw a picture by writing to a device;
* show a project of their own, and say how it works.

**Passport:** Using 1 to 6, 8 and 9, and 10 for those who choose Project 4; Devices 4, and 3 for those who choose
Project 3; Programming 1, 2, 5, 6 and 10; Understanding 1 and 6.

| When | What | How |
|---|---|---|
| Each day, the last 10 minutes of session 4 | The day's Passport skills | Signed by you or a classmate who holds them (Topic 7) |
| Day 5, session 2 | The team quiz, 25 minutes | Teams of three, answers on paper, marked aloud |
| Day 5, session 4 | The project | Topic 7's rubric, and its three-minute interview at the student's screen during the showcase |

**The quiz paper:** 1.1, 1.3; 2.1, 2.2, 2.3, 2.5, 2.8, 2.10; 3.6, 3.7, 3.8; 4.7; 7.1, 7.4, 7.9. That's 15
questions and 34 marks. The three from Set 7 ask the teams to read what the Hydra printed.

**Materials, for 24 students:**

* 24 computers with a browser and `hydra-16.html` (Topic 3), one each, tried with the students' logins first;
* 24 pairs of headphones, for Lab 12 and Project 3;
* a projector, with the terminal emulator ready for Lab 4;
* squared paper, for Lab 13;
* printing, per student: the 11 lab sheets, not Lab 4, which you show (45 pages), the sheet of the chosen project, Cards 1, 2 and 6, and
  the Skills Passport. That's about 58 pages each, or 1,400 for the class;
* a memory stick each for the saved cards, if students can't keep the same seat all week;
* a room and an audience for the showcase.

<div class="pagebreak"></div>

## Shape B: a nine-week unit, "Inside a Computer"

This shape has two lessons a week, eighteen in all, for a class aged 12 to 15 that has programmed a little
somewhere else. Students use the emulator, with a built Hydra on the front bench if you have one. Nine weeks is a
US quarter. For a UK half-term, see "Fitting your timetable".

| Week | Lesson 1 | Lesson 2 | Read before |
|---|---|---|---|
| 1 | Lab 1 | Lab 2 | Ch 1; 2.1, 2.2 |
| 2 | Lab 3, lesson 1 | Lab 3, lesson 2 | Ch 6 |
| 3 | Lab 4 | Lab 7 | 7.1-7.3, 7.5; Ch 9 |
| 4 | Lab 5 | Lab 9 | 8.1-8.10; Ch 11 |
| 5 | Lab 6 | Lab 6 extras | 8.11-8.14, 9.7 |
| 6 | Lab 10 | Lab 15 | Ch 12; 13.4, 13.6, 13.7; 18.1-18.4, 18.7 |
| 7 | Lab 20 | Lab 21 | 23.1-23.8; 23.8-23.14 |
| 8 | Project 4, lesson 1 | Project 4, lesson 2 | 8.11-8.13, 9.7, 14.2 |
| 9 | The practical; catch-up | The showcase | |

The plan has no lesson spare. If one is lost, the practical can go, and the Passport and the project still give a
mark.

**Project 1 instead of Project 4** needs two more lessons. One is its third lesson. The other is for two extra steps
that it builds on: the block `IF` of Lab 20's step 7, and the strings of Lab 21's step 4. Take the two lessons from
Lab 9 and Lab 6's extras, or run the unit over ten weeks. Project 4 is the better fit, because it uses what weeks 4
and 5 taught.

**By the end, students can:**

* use a command line with confidence: files, paths, pipes and redirection;
* write an rc script with a loop and a decision, and make it a command;
* explain what a task is, and how one processor runs many;
* read and write a device's files, and count in binary and hex;
* write a short HyBASIC program with a loop and a decision.

**Passport:** Using 1 to 6 and 8 to 11; Devices 1 and 6; Programming 1, 2, 5, 6 and 10; Understanding 1, 2, 3, 4
and 6.

| Week | What | How |
|---|---|---|
| Every week | The lab sheets | A glance in the lesson, and one question each lab marked on Topic 7's 0-to-3 scale |
| 1 to 9 | The Passport | Signed in the last five minutes of a lesson, by you or a classmate who holds the skill |
| 8 to 9 | Project 4 | Topic 7's rubric, with its interview in week 9 |
| 9, lesson 1 | The practical | Topic 7's five tasks, 20 minutes, the manual allowed. The marks are below |
| 9 | The quiz | The paper below, as homework, 30 minutes |

**The practical's marks** (10 in all, 2 for each task):

1. The directory is on the SD card (1), and the file is in it, with the student's name (1). A file in `/ram` gets 1.
2. A command that counts the lines, such as `grep -c SLEEP /sd/0/sample/as/tick.s`, or `grep` piped into `wc -l`
   (1), and the answer, 3 (1).
3. The task number, found with `ps` (1); `kill` with that number, and `ps` to show it's gone (1).
4. A script that starts `#!/bin/rc` and runs (1), and prints the date and then 63, the programs in `/rom/bin` (1).
   On a Hydra that differs from the manual's, the count may differ: run it on yours first.
5. A loop (1) that prints the table correctly (1). For example:

<!-- session
basic
-->

```session
> FOR I = 1 TO 12 : PRINT I; "x 9 ="; I * 9 : NEXT
 1 x 9 = 9
 2 x 9 = 18
 3 x 9 = 27
 4 x 9 = 36
 5 x 9 = 45
 6 x 9 = 54
 7 x 9 = 63
 8 x 9 = 72
 9 x 9 = 81
 10 x 9 = 90
 11 x 9 = 99
 12 x 9 = 108
```

**The quiz paper:** 1.1 to 1.5; 2.1 to 2.3, 2.5, 2.8 and 2.10; 3.1 and 3.2; 4.1, 4.2, 4.7 and 4.8; 7.2, 7.4, 7.5
and 7.9. That's 21 questions and 46 marks.

**Materials, for 24 students:**

* 24 computers with the emulator, one each, since pairs can share for the labs but not for the project;
* a projector, and a built Hydra at the front if you have one;
* printing, per student: the 12 lab sheets (49 pages), Project 4's sheet, Cards 1 to 3 and 6, and the
  Passport. About 64 pages each, or 1,550 for the class;
* the practical's five tasks on a card, one per student;
* the quiz paper, one per student.

<div class="pagebreak"></div>

## Shape C: a semester, "From Chips to Programs"

This shape runs for eighteen weeks, with two or three lessons a week, for ages 14 to 18. Everyone has an emulator,
and the class has one or more real Hydras. Students learn two languages, and choose one of them as their **main
language**, for their projects.

At two lessons a week, the plan is the middle column. It has all the cores the shape uses, and three projects, with
no lesson spare. If a lesson is lost, cut the rc project, since Lab 6 already teaches scripts. A third lesson each
week adds the right-hand column, which holds most of the extras and a fourth project.

| Week | Two lessons a week | A third lesson, if you have it |
|---|---|---|
| 1 | Lab 1; Lab 2 | The start-of-course check (below); the Passport |
| 2 | Lab 3, lessons 1 and 2 | Catch-up; Labs 1 to 3's challenges |
| 3 | Lab 4; Lab 5 | Lab 5 extras |
| 4 | Lab 6; Lab 7 | Lab 6 extras |
| 5 | Lab 8; Lab 9 | Catch-up; Labs 4 to 9's challenges |
| 6 | The rc project (4 or 5), lessons 1 and 2 | The rc project's extensions |
| 7 | Lab 10; Lab 12 | Lab 12 extras |
| 8 | Lab 11; Lab 13 | Lab 13 extras |
| 9 | Lab 14; Lab 15 | Lab 14 extras; catch-up, or challenges |
| 10 | The taster lesson; main language, first lab | The devices project (3 or 6), lesson 1 |
| 11 | Main language, second lab; second language, first lab | Main language, first lab's extras |
| 12 | Second language, second lab; Lab 22 | Main language, second lab's extras |
| 13 | Lab 23; the language project, lesson 1 | The devices project, lesson 2 |
| 14 | The language project, lessons 2 and 3 | The devices project, lesson 3 |
| 15 | Lab 24; Lab 25 | Lab 24 extras |
| 16 | Lab 26; Project 7, lesson 1 | Lab 25 extras |
| 17 | Project 7, lessons 2 and 3 | Lab 26 extras |
| 18 | The showcase; the second quiz paper | The Passport; catch-up |

The middle column comes to 36 lessons, and the two together to 54. Lab 12 comes before Lab 11 so that its extras
can follow it in week 7.

**The languages.** Each language is a pair of labs: 16 and 17 (HyForth), 18 and 19 (hylang), or 20 and 21
(HyBASIC). Lab 22 and the language project are in the main language: Project 1 or 8 (HyBASIC), 2 (HyForth), or 9
or 10 (hylang). Project 10 uses events, so a student who chooses it does step 7 of Lab 22 first. Project 7 has a
HyBASIC route and a HyForth route, and any two languages include one of them.

**The taster lesson** is in week 10. Spend five minutes on why there are three languages, from Chapter 25's
opening. Spend thirty on section 6.9's taste of each, typed by everyone, and ten on section 25.5, the game side by
side, at the projector. In the last five, each student writes down a main language and a second, with a reason.

**The start-of-course check**, in week 1, is Topic 16's questions 1.1, 1.2, 1.4, 2.1 and 4.2, before anything is
taught. It has 9 marks. Ask the same five again in week 18.

**Turns at one real Hydra.** Lab 14's Part A and Project 6 need a real board. In weeks 7 to 9, put it on a side
bench. Give each pair about 20 minutes at it, from a list, while the rest work at their emulators. Twelve pairs
take six lessons. Students on an emulator do Part A's steps 1 and 2, and then Part B.

**By the end, students can:**

* use HydraOS fluently, and explain how it starts, shares the processor and names everything in one tree;
* write and debug programs of 20 to 50 lines in their main language, and read programs in a second;
* say why the languages differ, with evidence from a race and a game;
* follow, write, assemble and single-step a small machine-code program.

**Passport:** Using 1 to 11; Devices 1 to 4 and 6, and 5 with a real Hydra; Programming 1, the two of 2, 3 and 4 for
their languages, 5, 6, and 8 to 10; Machine language 1 to 5; Understanding 1 to 6. At two a week, Using 10 needs
Project 4, and Devices 3 needs Lab 12's extras or Project 3. Programming 7 needs Lab 22's extras or Project 10.

| Week | What | How |
|---|---|---|
| Every week | The lab sheets | A glance in the lesson; one question each lab marked on Topic 7's scale |
| 1 to 18 | The Passport | Signed as skills are shown |
| 6, 14 and 17 | The projects, and the devices project in week 14 | Topic 7's rubric, with one interview each |
| 10 and 18 | The quiz papers, of 67 and 44 marks | 45 and 30 minutes, in class or as homework |

**The quiz papers.** The first, after Lab 15: 1.1 to 1.5, 1.7, 1.9 and 1.10; 2.1 to 2.3, 2.5, 2.6, 2.8 and 2.10;
3.1, 3.2, 3.4 and 3.6 to 3.10; 7.2 to 7.6. The second: 4.1, 4.2, 4.9 and 4.10; three questions for each of
the student's languages (4.3, 4.4 and 7.7 for HyForth; 4.5, 4.6 and 7.8 for hylang; 4.7, 4.8 and 7.9 for HyBASIC);
5.1, 5.3 to 5.5, 5.7, 5.9 and 5.10; and 7.10. For Set 1's question 10, Topic 17 has more.

**Materials, for 24 students:**

* 24 computers with the emulator, and 24 pairs of headphones;
* a real Hydra with an SD card reader, and the LEDs, 2.2K resistors and wire of Topic 3's checklist;
* squared paper (Lab 13), and cards or paper plates for the stack (Lab 16) and the registers (Lab 24);
* printing, per student: the 24 lab sheets they'll do (about 100 pages), three or four project sheets, the cards for
  their languages and Card 7, and the Passport. About 125 pages each.

<div class="pagebreak"></div>

## Shape D: a year, with a build

This is the full course, for ages 14 to 18. Each group of three builds a Hydra, and then uses it for everything. It
runs for thirty-six weeks, in three terms of twelve. Each week has one 90-minute **workshop**, at the benches and
keyboards in one room, and two 50-minute lessons. The plan is for 24 students in eight groups, with one adult.

**The rotation.** Topic 4 lets one adult supervise eight students soldering. So in the workshop, four boards are at
the bench in each half, with two of each group at them. During the build, lesson 2 is a **bench lesson** for four
of the boards, in turn. Everyone not at a bench does their **own work** at a keyboard: the week's extra steps, the
reading, the build log, or a project. Lesson 1 is always taught to the whole class. Topic 6 has the details.

| Weeks | Workshop | Lesson 1 (taught) | Lesson 2, and own work |
|---|---|---|---|
| 1-2 | Practice kits and the safety rules (Unit 1), eight at a time | Lab 1; Lab 2 | Bench lesson: practice. Own work: Unit 1's parts and kit count |
| 3-6 | Build sessions 1 to 3: resistors, ceramic capacitors, sockets begun | Lab 3's two lessons; Labs 4, 5 | Bench lesson. Own work: Labs 4 and 5 extras |
| 7-10 | Build sessions 4 to 6: the sockets | Labs 8, 7, 6, 9 | Bench lesson. Own work: Lab 6 extras; the rc project, 4 or 5 |
| 11-14 | Build sessions 7 to 9: oscillators and headers, electrolytics and fuses, memory slots, slots | Labs 10, 11, 12, 13 | Bench lesson. Own work: Labs 10, 12 and 13 extras; Project 3 |
| 15-19 | Build sessions 10 to 12: the power test, the chips and the memory card, the first switch-on | Lab 15; the taster lesson; the main language's two labs; the second language's first lab | Bench lesson. Own work: the main language's extras |
| 20-22 | Faults. A board that starts moves on to its SD card reader | The second language's second lab; Labs 22 and 23 | Bench lesson for boards with faults. Own work: the language project (1, 2, 8, 9 or 10); Lab 22 extras |
| 23 | Whole class: an SD card reader on each board (section 14.2) | Lab 14, Part A on your own board | Lab 14 extras; catch-up |
| 24-25 | Whole class: Project 6, at the boards | Lab 24; Lab 25 | Lab 24 extras; Lab 25 extras |
| 26 | Free bench (below), and catch-up | Lab 26 | Lab 26 extras |
| 27 | Free bench | Project 7, lesson 1 | Project 7, lesson 2 |
| 28 | Free bench | Project 7, lesson 3 | Lab 23 extras |
| 29-35 | Project 11, a major project of each student's choice. The workshop is its bench and keyboard time | Project 11 | Project 11 |
| 36 | The showcase | Reports and the Passport | |

Terms 1, 2 and 3 are weeks 1 to 12, 13 to 24 and 25 to 36. Whatever the benches do, lesson 1 brings a new lab core
each week, and Lab 3's core takes two. Lesson 1 has no catch-up week before Project 11. A lost lesson moves the rest
of the taught column on a week, and Project 11's seven weeks take up the slack.

**The build doesn't fit in term 1.** With one adult, each board gets one and a half shifts of 45 minutes a week, and
it needs about 26 shifts. So the build runs to about week 19, and the faults to week 22. You can:

* **accept it**, as the grid does: the emulator carries the keyboard work, and the boards start in term 2;
* **find a second adult who can solder** for the workshop. Every board is then at the bench for the whole
  workshop, and the build ends in week 13. Move the rows from week 23 up to week 16, and give Project 11 the spare
  weeks;
* **have fewer boards**, one for each four or six students. They finish sooner, but each student solders less.

Topic 6 has the sums. If you have only one lesson a week as well as the workshop, there's no bench lesson. Then one
adult's build takes until about week 30, so find the second adult.

**The free bench** is weeks 26 to 28. The books have no instructions for a case or a front panel, so a group that
wants one makes it its Project 11. A second memory card needs no soldering. It
plugs into memory slot 1, and gives every task more memory (section 4.7). A board with faults keeps its fault diary
going, which is real work (Topic 6).

<div class="pagebreak"></div>

**By the end, students can:**

* build a computer of 2,133 joints to a standard, find its faults by method, and drive its pins and SD card;
* use HydraOS fluently, and explain how it starts, shares the processor, and names everything as a file;
* write and debug programs of 20 to 50 lines in their main language, and read a second;
* write, assemble and single-step machine code, and use it to speed up a program;
* plan, build and show a project of their own.

**Passport:** every skill except one of Programming 2, 3 and 4, the language they didn't learn.

| Week | What | How |
|---|---|---|
| 2 | Care and safety | Pass or fail, before anyone solders the Hydra. A 0 on Topic 7's build rubric is a fail |
| 3 to 22 | The build log | Rows initialled every shift; you look at each board's log every fortnight |
| 22 | The build | Topic 7's build rubric, from the log, the fault diary, and a question at each student's bench |
| 10, 14, 22, 25 and 28 | The rc project, Project 3, the language project, Project 6 and Project 7 | Topic 7's rubric; one interview a term |
| 12, 24 and 35 | The quiz papers, one a term (below) | As homework, or in a lesson: 40, 35 and 15 minutes |
| 36 | Project 11 | Topic 7's rubric, and its showcase |

**The quiz papers.** Term 1: 1.1 to 1.5, 1.7, 1.9 and 1.10; 2.1 to 2.3, 2.5 to 2.8 and 2.10; 6.1 to 6.6; 7.1, 7.2
and 7.4. Term 2: 3.1, 3.4, 3.6 and 3.8 to 3.10; 4.1, 4.9 and 4.10, and the three questions for each of the
student's languages, as in Shape C; 6.7 to 6.10; 7.3 and 7.6. Term 3: 5.1, 5.3 to 5.7, 5.9 and 5.10; 7.10. They
have 55, 54 and 22 marks.

**Materials, for 24 students in 8 groups:**

* 8 kits (Topic 3), and spares for 8 boards;
* 4 soldering stations (Topic 3), one for each board at the bench, and a fifth for practice and repairs;
* glasses for everyone and for visitors, 2 or more multimeters, and the extraction Topic 4 asks for;
* 24 practice kits;
* for each board: an ATX power supply, a USB to RS-232 adapter, an SD card module and card, and a PC as its terminal;
* for each group: four LEDs (one for Lab 14, and a red, an amber and a green), four 2.2K resistors, and wire;
* 24 computers with the emulator, and 24 pairs of headphones;
* printing: the whole Companion for each student (223 pages), or each part as it's needed; and one
  *Team Build Log* for each board, kept with it (Topic 6).

<div class="pagebreak"></div>

## Shape E: a club

A club meets for 90 minutes a week, with no end date. Its members are of mixed ages, and they come and go. Don't run
a course. Run a workshop.

**A meeting:**

| Minutes | What |
|---|---|
| 5 | A member demonstrates one thing they found out |
| 75 | Work. A lab's core and its extras, or two one-lesson labs, or a project. The reading is done here, as the lab needs it |
| 10 | Sign-offs: badges and Passport skills. Then pack up, and save every card (Topic 3) |

**The lab sheets are badges.** A member earns a lab's badge when its "Check yourself" is ticked, and they've
answered one of its questions to a leader or an older member. Sign the box on the sheet. Each member works at their
own speed, along a route:

| Route | Who | Meetings, roughly | Badges, in order | Projects |
|---|---|---|---|---|
| First steps | Everyone, first | 3 | Labs 1 and 2; Lab 3, both lessons; Lab 7 and Lab 5 | |
| Makers | 12 and up | 10 | Labs 12, 13, 20 and 21, with their extras | Projects 3, then 1 or 8, then 11 |
| Systems | 14 and up | 9 | Lab 5's extras and Lab 9; Lab 6; Labs 4 and 8; Labs 10 and 11; Lab 14, on a real Hydra | Projects 4 or 5, then 6 |
| Programmers | 14 and up | 11 | One language's two labs; Labs 22 and 23; Labs 24, 25 and 26 | Project 2, 9 or 10, then 7 |

A member who does all four routes has had about a year of meetings. Younger members can take the Systems route too,
with an older member beside them.

**A newcomer** gets a buddy, an older member who does First steps with them. If a build is on, the newcomer does
Unit 1's practice first, and then takes the reader's job at the board (Topic 6), before they solder it.

**One build at a time.** It goes on the big table, shared by whoever is there, in shifts of three: one soldering,
one placing parts and one reading (Topic 6). The rest of the club carries on at the keyboards.

**Staffing.** You need one adult who can solder for every eight members at the bench, or for every six if they're
12 or 13 (Topics 4 and 8). With one board, that's one adult at the table and one in the room. Volunteers who can't
solder can still sign badges and run the keyboards.

**A project wall.** Everyone always has a project on the go, and shows it when it's done. Project 11's sheet is for
members' own ideas, and its "seen running by" line is the wall's sign-off.

**By the time they leave, members can** do what their routes taught. The Passport is their record, and the project
wall is their portfolio.

**Passport:** the skills of the routes each member took. First steps alone earns Using 1 to 6 and 9, Programming 1,
and Understanding 1.

| When | What | How |
|---|---|---|
| Every meeting | Badges and Passport skills | Signed at the end. Older members sign for younger ones, and you spot-check one in five |
| Each finished project | The project wall | Project 11's "seen running by" line, and Topic 7's interview, kept short and friendly |
| Once a term, if the club likes it | A quiz night | Teams, mixed in age |

**The quiz night's paper:** 1.1, 1.3; 2.2, 2.3; 3.6, 3.8; 4.3, 4.5, 4.7; 6.1, 6.2, 6.3; 7.1. That's 24 marks. Every
route can answer some of it, and the teams share the rest.

**Materials, for a club of up to 16 at a meeting:**

* a computer each, or one between two, with the emulator; headphones;
* one board and its kit at a time, one soldering station, and one for practice;
* a box of each lab sheet, filed by number, so that members take the next one themselves;
* the cards, and a Passport for each member, kept at the club;
* a wall or a board for the projects, and squared paper.

<div class="pagebreak"></div>

## Shape F: a university laboratory

This shape is six three-hour laboratory sessions, beside a second-year course in computer organisation or
operating systems. The students can program already. The Hydra's value to them is that the *whole* system is small
enough to read. After the labs, the kernel's source is the further reading. Topic 17 has the notes, the answers and
the rubric for the tasks that are this shape's own.

| Session | Theme | Read | Do |
|---|---|---|---|
| 1 | A small machine, whole | Ch 1, 7, 27 | Labs 4 and 24, with Lab 24's extras. Then trace the reset sequence in section 7.4 against the boot log |
| 2 | Banked memory, and what protects a task | Sections 7.2 and 7.3; Appendix F; section 17.8 | Map a task's address space by experiment, through `/proc`'s `mem` and `regs`. Explain what keeps one task out of another's RAM, and what doesn't |
| 3 | Tasks, scheduling and shared state | Ch 7; sections 17.9 and K.2 | Run the samples `race`, `chorus`, `philo` and `prodcons`, and measure the scheduler's time slice. Read `race`'s source, and explain the lost adds and the mutex that stops them |
| 4 | Names: everything is a file | Ch 9, 12, 17 | Labs 7, 10 and 14 Part B. Build a private namespace, and compare it with Unix mount tables and with Plan 9 |
| 5 | The machine interface | Ch 28; Appendix K | Lab 25, with its extras. Then write a filter, like the sample `upper`, directly against the system calls |
| 6 | Seeing inside | Ch 29, 30 | Lab 26, with its extras, and the bug hunt of section 30.8. Then read how `db` is itself only a user of `/proc` (30.11) |
| 7, if you like | Shared state in assembly | Sections 17.9, K.2 and K.3 | The race of session 3, and its fix, written in assembly |
| 8, if you like | The essay | | Each student argues their essay's case in five minutes, and answers questions |

**The order.** Session 3 studies the race in `race`'s source, which is C. Writing it in assembly waits for session
7, after Lab 25 has taught the assembler.

**Fitting it to a term.** Six sessions fill a 12-week term at one a fortnight, with the essay due in week 12. Taught
weekly, they fill six weeks. Sessions 7 and 8 make eight, for a term of 8 to 10 weeks, with the essay's week to
spare.

**The essay** comes at the end: *choose one design decision in HydraOS, find it in the source, and argue for or
against it.* Sixteen fixed tasks, bank registers on the zero page, text control files and per-task namespaces are
each a decision with a cost. The source is short enough to find them in.

**By the end, students can:**

* explain the Hydra's memory map, and how banking gives a 16-bit processor megabytes;
* measure and explain the scheduler, and say what protects one task from another, and what doesn't;
* show a lost update between tasks, and the lock that prevents it;
* use per-task namespaces, and compare them with Unix and Plan 9;
* write a program against an operating system's calls, and debug it at the machine level;
* argue for or against a design decision, from the source.

**Passport:** optional at this level. If you use it: Using 4 and 11; Machine language 1 to 5; Understanding 2, 3,
4 and 6.

| Session | What | How |
|---|---|---|
| 1 to 7 | A lab report for each session | Topic 17's rubric. Due a week after the session |
| 1 | A pre-lab check, 15 minutes | Topic 16's 1.5, 1.7; 5.1, 5.2, 5.3 and 5.7; and 7.2, to see what the class knows |
| 12th week, or session 8 | The essay | Topic 17's rubric for it |

A fair weighting: the lab reports 60%, the essay 40%.

**Materials, for a section of 24:**

* 24 computers with the emulators: the web page, and the terminal emulator (`node hydra-os/sim/run.js`) for its
  `--pc-dir` and its task display;
* the repository, for the source: `base/kernel` for the kernel, and `hydra-os/sdk` for the samples' sources;
* a real Hydra at the front, if you have one;
* the lab sheets for Labs 4, 7, 10, 14, 24, 25 and 26, and Topic 17's task sheets, printed or as files.

<div class="pagebreak"></div>

## Fitting your timetable

Each plan assumes its own length of session. Shape A's sessions are 75 minutes, B's and C's are 50, and E's are 90.
Shape D has a 90-minute workshop and 50-minute lessons, and Shape F has three-hour sessions. Here's how to turn any
of them into your own periods and terms.

### The lesson, at other lengths

| Period | How a lab's core fits | What to do with the rest |
|---|---|---|
| 45 minutes | Open 4 minutes, predict 4, do 25, questions 8, close 4 | Count a period as one lesson. Or set the questions as homework, and give the Do 33 minutes |
| 50 minutes | Topic 5's shape, as it is | |
| 60 minutes | Topic 5's shape, and 10 minutes for the reading check or the ★ challenge | Five periods hold six lessons of work |
| 90 minutes | A core and its extras: open 5, predict 5, do 60, questions 15, close 5. Or two one-lesson cores | Count a block as two lessons: one open and one close are saved |
| Three hours | Three or four lessons | Shape F's sessions |

Some pairs of labs fit well in one 90-minute block: Labs 1 and 2, 4 and 7, 5 and 9, 10 and 11, and 15 and 24. Lab 3,
and every lab with extras, fills a block by itself. Split a block at the end of a lab, never in the middle of its
core.

### 45-minute periods: Shape B

Eighteen periods of 45 minutes are 90 minutes short of the plan. Use the 45-minute shape, and the plan runs as
written. If the Do steps feel rushed, set each lab's written questions as homework. That gives back 8 minutes a
lab.

### 60-minute periods: Shape C at two a week

Thirty-six periods of 60 minutes hold 43 lessons, which is seven more than the two-a-week column. Use three of them
for the devices project, and four for the extras of Labs 5, 6, 12 and 14, in the weeks where the third column has
them.

### A UK half-term: Shape B in six or seven weeks

At three lessons a week, six weeks are Shape B's 18 lessons exactly. At two lessons a week, seven weeks are 14
lessons, four short. Cut Labs 9, 10 and 15, and the practical. Project 4 still fits, and the Passport and the
project give the marks.

### A 36-week school year

**Shape D as two semesters.** Weeks 1 to 18 are the first semester, and weeks 19 to 36 the second. The build
crosses the line, so at week 18 report on its log, not on the board.

**A year without a build: Shape C at two lessons a week for 36 weeks.** That's 72 lessons. Run both of Shape C's
columns, which come to 54. Then add the second language's extras (2), Lab 22 and 23 extras (2), the third
language's two labs (2), Project 11 (4), and the projects' challenges (up to 5). That's 69, with three lessons
spare for what goes wrong.

### A 12- or 13-week term

**Shape C in a college term of 12 weeks** at three lessons a week is 36 lessons: exactly the two-a-week column,
taken a week and a half at a time. At four a week it's 48, and gains most of the third column.

**A UK term of 12 or 13 weeks** is a third of Shape D. Each of the grid's terms is twelve weeks, so a thirteenth is
a spare one.

**Shape F** in a 12-week term is one session a fortnight, or weekly with sessions 7 and 8 and four weeks for the
essay.

<div class="pagebreak"></div>

### 90-minute blocks: Shape B, every other day for a quarter

A class that meets every other day for nine weeks has about 22 blocks. That's 40 lessons, which is enough for Shape
B and its extras, two more projects and four more labs:

| Block | Work | Block | Work |
|---|---|---|---|
| 1 | Labs 1 and 2 | 12 | Lab 21 and its extras |
| 2 | Lab 3, both lessons | 13 | Project 1, lessons 1 and 2 |
| 3 | Labs 4 and 7 | 14 | Project 1, lesson 3, and its challenge |
| 4 | Lab 5 and its extras | 15 | Lab 12 and its extras |
| 5 | Lab 9, and catch-up | 16 | Lab 13 and its extras |
| 6 | Lab 6 and its extras | 17 | Project 3 |
| 7 | Project 4 | 18 | Project 3's challenge, or Lab 8 |
| 8 | Labs 10 and 11 | 19 | Lab 23, in HyBASIC only |
| 9 | Lab 15, and catch-up | 20 | Catch-up, and the Passport |
| 10 | Lab 20 and its extras | 21 | The practical, and the quiz |
| 11 | Lab 20's challenge, and the reading for Lab 21 | 22 | The showcase |

On alternating A and B days, count each class's blocks the same way.

### A check for any plan

1. Count the lessons your timetable gives: periods, times their length, divided by 50.
2. Count the plan's lessons: one for each lab core (two for Lab 3) and each extras lesson, and the projects from
   their table.
3. If yours is short, cut extras first, then a project, and never Lab 3.
4. If yours is long, add extras, then projects' challenges, then Project 11.
5. Leave one lesson in ten spare. Something always goes wrong.
