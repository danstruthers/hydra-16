# Topic 18. Other Course Shapes

The year in Topic 2 is the course this guide is built around. But not everybody has a year, a workshop or a budget.
Here are five other plans, from a week to a semester, with a club and a university laboratory. Only the club builds a
Hydra. The others use the emulator, or one that's built already. After the plans comes a way to fit any of them to your
own timetable, and some advice for students of 12 and 13.

These plans were written for **a computer each**. That's the simplest way to use the emulator, because one keyboard
serves its whole page. If your students share computers, or share real Hydras, use Topic 3's jobs and the **Your team**
box on each sheet. The plans' lessons don't change.

| Shape | Time | Ages | The Hydra | Labs | Projects | Does it fit? |
|---|---|---|---|---|---|---|
| **A**, a week | 5 days of four 75-minute sessions | 12 and up | Emulator only | 12 cores, 2 labs' extras | One, of three | Yes |
| **B**, a quarter | 9 weeks, 2 lessons a week: 18 lessons | 12 to 15 | Emulator; a real one at the front if you have it | 12 cores, 1 lab's extras | Project 4 | Yes, with no lesson spare. Project 1 instead needs two more |
| **C**, a semester | 18 weeks, 2 or 3 lessons a week: 36 or 54 | 14 to 18 | Emulators, and one or more real Hydras | 21 cores, and 3 labs' extras; most of the other extras at 3 a week | 3, or 4 at 3 a week | Yes, with one lesson spare at 2 a week |
| **D**, a club | A 90-minute meeting a week, with no end | Mixed | One build at a time | Routes of 8 to 15 | Always one on the go | There's no end to fit |
| **E**, a university lab | 6 three-hour sessions, and 2 more if you like | University | Emulators; a real Hydra helps | 7 | None: lab reports and an essay | Yes, over 6 to 12 weeks |

| If you have | Take |
|---|---|
| A week, and no hardware | Shape A |
| A quarter or a half-term, and a syllabus to cover | Shape B (a half-term: see "Fitting your timetable") |
| A semester, and freedom | Shape C |
| No timetable at all | Shape D |
| Students who can already program | Shape E, or Shape C at double speed |

Whatever the shape, keep three things. Do **Lab 3 early**, because nothing works without it. Give **every student a
project**, because it's what they'll remember. And end with **a showcase**, because it's why they'll finish.

Topic 2 has the sizes of the labs and projects, and says how to read a plan and its quiz papers. Two things are
different here. Shapes A and D can't set homework, so their plans do the reading in the session. And the marks for all
five shapes go in Topic 17's **blank markbook**, whose columns you name yourself.

<div class="pagebreak"></div>

## Shape A: a week (emulator only)

This shape is for a holiday camp or an activity week: five days, with four 75-minute sessions a day. There's no
soldering and no hardware, and it suits ages 12 and up. The week has one language, {{language}}, one project for each
student, and a showcase at the end.

**A session.** A lab session starts with 15 minutes of its reading, done in the room with the manual open. Read
only the sections the lab's steps point to. Then comes the lab's core, in Topic 5's 50-minute shape, and 10 minutes
for the ★ challenge or a break. An extras session starts with a 5-minute recap, and ends with the challenge.

| Day | Session 1 | Session 2 | Session 3 | Session 4 |
|---|---|---|---|---|
| 1. Meet it | Lab 1 | Lab 2 | Lab 3, lesson 1 | Lab 3, lesson 2 |
| 2. Command it | Lab 5 | Lab 7 | Lab 9 | Lab 20 |
| 3. Program it | Lab 20 extras, and catch-up | Lab 6 | Lab 21 | Lab 21 extras |
| 4. Make it sing and draw | Lab 12 | Lab 13 | Project, session 1 | Project, session 2 |
| 5. Show it | Project, session 3 | Lab 4, as a demonstration; the team quiz | Rehearsal; Passport signing | The showcase, for visitors |

**Day 3, session 1.** Lab 20's extras are one step, the block `IF`, which Project 1 uses. Give the rest of the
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
* manage files, and join commands with pipes;
* write and run a {{language}} program with a {{hybasic: variable ~ hylang: function ~ hyforth: word of their own}}, a loop, a decision and input, and one that runs commands;
* play a tune and draw a picture by writing to a device;
* show a project of their own, and say how it works.

**Passport:** Using 1 to 6, 8 and 9, and 10 for those who choose Project 4; Devices 4, and 3 for those who choose
Project 3; Programming 1 to 6, 8 and 9; Understanding 1 and 5.

| When | What | How |
|---|---|---|
| Each day, the last 10 minutes of session 4 | The day's Passport skills | Signed by you or a classmate who holds them (Topic 7) |
| Day 5, session 2 | The team quiz, 25 minutes | Teams of three, answers on paper, marked aloud |
| Day 5, session 4 | The project | Topic 7's rubric, and its three-minute interview at the student's screen during the showcase |

**The quiz paper:** 1.1, 1.3; 2.1, 2.2, 2.3, 2.5, 2.8, 2.10; 3.6, 3.7, 3.8; 4.7; 7.1, 7.4, 7.9. That's 15
questions and 34 marks. The three from Set 7 ask the teams to read what the Hydra printed.

**Materials, for 24 students:**

* 24 computers with a browser and `hydra-16-{{hybasic: hybasic ~ hylang: hylang ~ hyforth: hyforth}}.html` (Topic 3), one each, tried with the students' logins first;
* 24 pairs of headphones, for Lab 12 and Project 3;
* a projector, with the terminal emulator ready for Lab 4;
* squared paper, for Lab 13;
* printing, per student: the 11 lab sheets, not Lab 4, which you show (50 pages), the sheet of the chosen project,
  Cards 1, 2 and 6, and the Skills Passport. That's about 63 pages each, or 1,500 for the class;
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
| 2 | Lab 3, lesson 1 | Lab 3, lesson 2 | Ch 8 |
| 3 | Lab 4 | Lab 7 | 9.1-9.3, 9.5; Ch 11 |
| 4 | Lab 5 | Lab 9 | 10.2, 10.6, 10.7, 10.9, 10.10; Ch 13 |
| 5 | Lab 20 | Lab 6 | {{hybasic: 25.1-25.8; 26.3 ~ hylang: 23.1-23.5, 23.8; 24.3 ~ hyforth: 21.1-21.8, 21.16; 22.2}}, 11.7 |
| 6 | Lab 6 extras | Lab 10 | Ch 14; 15.4, 15.6, 15.7 |
| 7 | Lab 15 | Lab 21 | 20.1-20.4, 20.7; {{hybasic: 25.8-25.14 ~ hylang: 23.6-23.12 ~ hyforth: 21.7-21.17}} |
| 8 | Project 4, lesson 1 | Project 4, lesson 2 | 11.7, 16.2, {{hybasic: 26.1, 26.3 ~ hylang: 24.2, 24.3 ~ hyforth: 22.2, 22.3}} |
| 9 | The practical; catch-up | The showcase | |

The plan has no lesson spare. If one is lost, the practical can go, and the Passport and the project still give a
mark.

**Project 1 instead of Project 4** needs two more lessons. One is its third lesson. The other is for two extra steps
that it builds on: {{hybasic: the block `IF` of Lab 20's step 7 ~ hylang: the functions of Lab 20's step 6 ~ hyforth: the words of Lab 20's step 6}}, and the strings of Lab 21's step 4. Take the two lessons from
Lab 9 and Lab 6's extras, or run the unit over ten weeks. Project 4 is the better fit, because it uses what weeks 5
and 6 taught.

**By the end, students can:**

* use a command line with confidence: files, paths, pipes and redirection;
* write a script in {{language}} with a loop and a decision, and make it a command;
* explain what a task is, and how one processor runs many;
* read and write a device's files, and count in binary and hex;
* write a short {{language}} program with a loop and a decision.

**Passport:** Using 1 to 6 and 8 to 11; Devices 1 and 6; Programming 1 to 3, 5, 6, 8 and 9; Understanding
1 to 5.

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
4. A script that starts `#!/bin/{{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}` and runs (1), and prints the date and then 64, the programs in `/rom/bin` (1).
   On a Hydra that differs from the manual's, the count may differ: run it on yours first.
5. A loop (1) that prints the table correctly (1). For example:

<!-- if hybasic -->
```session
0:/> FOR I = 1 TO 12 : PRINT I; "x 9 ="; I * 9 : NEXT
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
<!-- if hylang -->
```session
0:/> (each {i (range 1 13)} (print i "x 9 =" (* i 9)))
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
=> NIL
```
<!-- if hyforth -->
```session
0:/> : nines ( -- ) 13 1 do i . ." x 9 = " i 9 * . cr loop ;
0:/> nines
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
<!-- end if -->

**The quiz paper:** 1.1 to 1.5; 2.1 to 2.3, 2.5, 2.8 and 2.10; 3.1 and 3.2; 4.1, 4.2, 4.7 and 4.8; 7.2, 7.4, 7.5
and 7.9. That's 21 questions and 46 marks.

**Materials, for 24 students:**

* 24 computers with the emulator, one each, since pairs can share for the labs but not for the project;
* a projector, and a built Hydra at the front if you have one;
* printing, per student: the 12 lab sheets (54 pages), Project 4's sheet, Cards 1 to 3 and 6, and the
  Passport. About 69 pages each, or 1,650 for the class;
* the practical's five tasks on a card, one per student;
* the quiz paper, one per student.

<div class="pagebreak"></div>

## Shape C: a semester, "From Chips to Programs"

This shape runs for eighteen weeks, with two or three lessons a week, for ages 14 to 18. Everyone has an emulator,
and the class has one or more real Hydras. Everything is in one language, {{language}}, which is the shell as
well.

At two lessons a week, the plan is the middle column. It has all the cores the shape uses, and three projects, with
one lesson spare, in week 14. If more are lost, cut the command project, since Lab 6 already teaches scripts. A third
lesson each week adds the right-hand column, which holds most of the other extras and a fourth project.

| Week | Two lessons a week | A third lesson, if you have it |
|---|---|---|
| 1 | Lab 1; Lab 2 | The start-of-course check (below); the Passport |
| 2 | Lab 3, lessons 1 and 2 | Catch-up; Labs 1 to 3's challenges |
| 3 | Lab 4; Lab 5 | Lab 5 extras |
| 4 | Lab 20, and its extras | Lab 4 extras |
| 5 | Lab 6; Lab 7 | Lab 6 extras |
| 6 | Lab 8; Lab 9 | Catch-up; Labs 4 to 9's challenges |
| 7 | The command project (4 or 5), lessons 1 and 2 | The command project's extensions |
| 8 | Lab 10; Lab 12 | Lab 12 extras |
| 9 | Lab 11; Lab 13 | Lab 13 extras |
| 10 | Lab 14; Lab 15 | Lab 14 extras; catch-up, or challenges |
| 11 | Lab 21, and its extras | The devices project (3 or 6), lesson 1 |
| 12 | Lab 22, and its extras | The devices project, lesson 2 |
| 13 | The language project, lessons 1 and 2 | The devices project, lesson 3 |
| 14 | The language project, lesson 3; catch-up | Lab 10 extras |
| 15 | Lab 24; Lab 25 | Lab 24 extras |
| 16 | Lab 26; Project 7, lesson 1 | Lab 25 extras |
| 17 | Project 7, lessons 2 and 3 | Lab 26 extras |
| 18 | The showcase; the second quiz paper | The Passport; catch-up |

The middle column comes to 36 lessons, and the two together to 54. Lab 20 comes early, because
Labs 6 and 10 need it.

**The language project** is one of Projects 1, 2, 8, 9 and 10. Let each student choose. Project 1 takes three lessons.
The others take two, and one more for the challenge.

**A second language** can take the third lessons of weeks 5 to 9, in place of extras. Labs 16 and 17 teach {{hybasic: HyForth ~ hylang: HyForth ~ hyforth: HyBASIC}}, and
Labs 18 and 19 {{hybasic: hylang ~ hylang: HyBASIC ~ hyforth: hylang}}. Lab 23 then compares all three.

**The start-of-course check**, in week 1, is Topic 16's questions 1.1, 1.2, 1.4, 2.1 and 4.2, before anything is
taught. It has 9 marks. Ask the same five again in week 18.

**Turns at one real Hydra.** Lab 14's Part A and Project 6 need a real board. In weeks 8 to 10, put it on a side
bench. Give each pair about 20 minutes at it, from a list, while the rest work at their emulators. Twelve pairs
take six lessons. Students on an emulator do Part A's steps 1 and 2, and then Part B.

**By the end, students can:**

* use HydraOS fluently, and explain how it starts, shares the processor and names everything in one tree;
* write and debug {{language}} programs of 20 to 50 lines, which use the Hydra's files, commands and devices;
* say why machine code is faster than {{language}}, with their own measurements, and what it costs;
* follow, write, assemble and single-step a small machine-code program.

**Passport:** Using 1 to 11; Devices 1 to 4 and 6, and 5 with a real Hydra; Programming 1 to 9; Machine
language 1 to 5; Understanding 1 to 5. At two a week, Using 10 needs Project 4, and Devices 3 needs Lab 12's extras or
Project 3.

| Week | What | How |
|---|---|---|
| Every week | The lab sheets | A glance in the lesson; one question each lab marked on Topic 7's scale |
| 1 to 18 | The Passport | Signed as skills are shown |
| 7, 14 and 17 | The projects, and the devices project in week 13 | Topic 7's rubric, with one interview each |
| 10 and 18 | The quiz papers, of 67 and 44 marks | 45 and 30 minutes, in class or as homework |

**The quiz papers.** The first, after Lab 15: 1.1 to 1.5, 1.7, 1.9 and 1.10; 2.1 to 2.3, 2.5, 2.6, 2.8 and 2.10;
3.1, 3.2, 3.4 and 3.6 to 3.10; 7.2 to 7.6. The second: 4.1 to 4.3 and 4.7 to 4.11; 5.1, 5.3 to 5.5, 5.7, 5.9 and
5.10; 7.7, 7.9 and 7.10. For Set 1's question 10, Topic 19 has more.

**Materials, for 24 students:**

* 24 computers with the emulator, and 24 pairs of headphones;
* a real Hydra with an SD card reader, and the LEDs, 2.2K resistors and wire of Topic 3's checklist;
* squared paper (Lab 13), and slips of paper for the registers (Lab 24);
* printing, per student: the 21 lab sheets they'll do (about 95 pages), three or four project sheets, the cards, and the
  Passport. About 130 pages each.

<div class="pagebreak"></div>

## Shape D: a club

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
| Systems | 14 and up | 10 | Lab 5's extras and Lab 9; Lab 20; Lab 6; Labs 4 and 8; Labs 10 and 11; Lab 14, on a real Hydra | Projects 4 or 5, then 6 |
| Programmers | 14 and up | 11 | Labs 20 and 21; Lab 22; Labs 24, 25 and 26. Then Labs 16 to 19 and Lab 23, for anyone who wants another language | Project 2, 9 or 10, then 7 |

A member who has done a lab on one route doesn't do it again on the next. A member who does all four routes has had
about a year of meetings. Younger members can take the Systems route too, with an older member beside them.

**A newcomer** gets a buddy, an older member who does First steps with them. If a build is on, the newcomer does
Unit 1's practice first, and then takes the reader's job at the board (Topic 6), before they solder it.

**One build at a time.** It goes on the big table, shared by whoever is there, in shifts of three: one soldering,
one placing parts and one reading (Topic 6). The rest of the club carries on at the keyboards.

**Staffing.** You need one adult who can solder for every eight members at the bench, or for every six if they're
12 or 13 (Topic 4). With one board, that's one adult at the table and one in the room. Volunteers who can't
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

## Shape E: a university laboratory

This shape is six three-hour laboratory sessions, beside a second-year course in computer organisation or
operating systems. The students can program already. The Hydra's value to them is that the *whole* system is small
enough to read. After the labs, the kernel's source is the further reading. Topic 19 has the notes, the answers and
the rubric for the tasks that are this shape's own.

| Session | Theme | Read | Do |
|---|---|---|---|
| 1 | A small machine, whole | Ch 1, 9, 30 | Labs 4 and 24, with Lab 24's extras. Then trace the reset sequence in section 9.4 against the boot log |
| 2 | Banked memory, and what protects a task | Sections 9.2 and 9.3; Appendix F; section 19.8 | Map a task's address space by experiment, through `/proc`'s `mem` and `regs`. Explain what keeps one task out of another's RAM, and what doesn't |
| 3 | Tasks, scheduling and shared state | Ch 9; sections 19.9 and K.2 | Run the samples `race`, `chorus`, `philo` and `prodcons`, and measure the scheduler's time slice. Read `race`'s source, and explain the lost adds and the mutex that stops them |
| 4 | Names: everything is a file | Ch 11, 14, 19 | Labs 7, 10 and 14 Part B. Build a private namespace, and compare it with Unix mount tables and with Plan 9 |
| 5 | The machine interface | Ch 31; Appendix K | Lab 25, with its extras. Then write a filter, like the sample `upper`, directly against the system calls |
| 6 | Seeing inside | Ch 32, 33 | Lab 26, with its extras, and the bug hunt of section 33.8. Then read how `db` is itself only a user of `/proc` (33.11) |
| 7, if you like | Shared state in assembly | Sections 19.9, K.2 and K.3 | The race of session 3, and its fix, written in assembly |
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

**Passport:** optional at this level. If you use it: Using 4 and 11; Machine language 1 to 5; Understanding 2 to 5.

| Session | What | How |
|---|---|---|
| 1 to 7 | A lab report for each session | Topic 19's rubric. Due a week after the session |
| 1 | A pre-lab check, 15 minutes | Topic 16's 1.5, 1.7; 5.1, 5.2, 5.3 and 5.7; and 7.2, to see what the class knows |
| 12th week, or session 8 | The essay | Topic 19's rubric for it |

A fair weighting: the lab reports 60%, the essay 40%.

**Materials, for a section of 24:**

* 24 computers with the emulators: the class's web page (Topic 3), and the terminal emulator (`node
  hydra-os/sim/run.js`) for its `--pc-dir` and its task display;
* the repository, for the source: `base/kernel` for the kernel, and `hydra-os/sdk` for the samples' sources;
* a real Hydra at the front, if you have one;
* the lab sheets for Labs 4, 7, 10, 14, 24, 25 and 26, and Topic 19's task sheets, printed or as files.

<div class="pagebreak"></div>

## Fitting your timetable

Each plan assumes its own length of session. Shape A's sessions are 75 minutes, B's and C's are 50, and D's are 90.
Shape E has three-hour sessions. Here's how to turn any of them into your own periods and terms. Topic 2 does the same
for the year course.

### The lesson, at other lengths

| Period | How a lab's core fits | What to do with the rest |
|---|---|---|
| 45 minutes | Open 4 minutes, predict 4, do 25, questions 8, close 4 | Count a period as one lesson. Or set the questions as homework, and give the Do 33 minutes |
| 50 minutes | Topic 5's shape, as it is | |
| 60 minutes | Topic 5's shape, and 10 minutes for the reading check or the ★ challenge | Five periods hold six lessons of work |
| 90 minutes | A core and its extras: open 5, predict 5, do 60, questions 15, close 5. Or two one-lesson cores | Count a block as two lessons: one open and one close are saved |
| Three hours | Three or four lessons | Shape E's sessions |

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

### A 36-week school year with no build

Take Shape C at two lessons a week for 36 weeks. That's 72 lessons. Run both of Shape C's
columns, which come to 54. Then add a second language's two labs, with their extras (4), Lab 23 and its extras (2),
Project 11 (4), and the projects' challenges (up to 5). That's 69, with three lessons
spare for what goes wrong.

### A 12- or 13-week term

**Shape C in a college term of 12 weeks** at three lessons a week is 36 lessons: exactly the two-a-week column,
taken a week and a half at a time. At four a week it's 48, and gains most of the third column.

**Shape E** in a 12-week term is one session a fortnight, or weekly with sessions 7 and 8 and four weeks for the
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
| 6 | Lab 20 and its extras | 17 | Project 3 |
| 7 | Lab 6 and its extras | 18 | Project 3's challenge, or Lab 8 |
| 8 | Project 4 | 19 | Lab 22 and its extras |
| 9 | Labs 10 and 11 | 20 | Catch-up, and the Passport |
| 10 | Lab 15, and catch-up | 21 | The practical, and the quiz |
| 11 | Lab 20's challenge, and the reading for Lab 21 | 22 | The showcase |

On alternating A and B days, count each class's blocks the same way.

### A check for any plan

1. Count the lessons your timetable gives: periods, times their length, divided by 50.
2. Count the plan's lessons: one for each lab core (two for Lab 3) and each extras lesson, and the projects from
   their table.
3. If yours is short, cut extras first, then a project, and never Lab 3.
4. If yours is long, add extras, then projects' challenges, then Project 11.
5. Leave one lesson in ten spare. Something always goes wrong.

<div class="pagebreak"></div>

## Younger students (12 and 13)

Shapes A, B and D suit them. The year course doesn't: it's for ages 14 to 18.

{{hybasic: * **HyBASIC**, and only HyBASIC. It reads like English, and its error messages are words. ~ hylang: * **hylang**, and only hylang. Spend longer at the prompt, on short expressions, before the first program in a file. The edition of these books that has HyBASIC as its language is a gentler choice at this age, because its lines read like English. ~ hyforth: * **HyForth**, and only HyForth. Act out the stack with cards, every lesson, for as long as it's fun. Stay with short words that print something, and leave strings until last. The edition of these books that has HyBASIC as its language is a gentler choice at this age, because its lines read like English.}}
* **Less at the keyboard in each lesson.** Do a lab's core, and leave its extra steps for those who finish early.
  If the core runs over, start the next lesson with its questions.
* **The emulator**, with the Vera X on: sound and pictures (Labs 12 and 13) are the hooks at this age.
* **In a build**, work in threes, with an adult for every six at the benches, not every eight. Every part is
  through-hole, so they can solder them all. The adult does the alcohol and the first power-up, so change the
  permission letter in Part Four to say so. Younger students solder as well as sixteen-year-olds after the first
  evening. They need more help *reading* the parts.
* **Leave out** Chapter 9's detail, the namespaces in the second half of Chapter 11, and the manual's Part Five, unless
  a student asks for them. Some will.
