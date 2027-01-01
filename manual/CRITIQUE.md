# The books, for the classroom: a critique

28 December 2026. This reviews the four books as they stand (HydraOS 2.0) against one use: a high school class, ages
14 to 18, for a full year, in teams of four, each team building and then sharing one Hydra-16. It is a critique and a
plan. None of the books has been changed.

**What was assumed** (your answers):

| | |
|---|---|
| The system | A 2.0A main board, a factory-made memory card, a Vera X on a carrier card the team builds, a PS/2 keyboard and mouse, a VGA monitor, and an SD card module on J18 |
| Team | Four students and one PC, all year. The PC runs the serial terminal, the emulator and the chip programmer |
| Sockets | Every through-hole chip is socketed. The main board's sockets may or may not be fitted at the factory |
| Chips | Students program them: the ROMs, the GALs and the ATtiny861 |
| Books | A lab book for each student, and one build log for each team, which stays with the Hydra |
| Older boards | The 1.8C and 1.8D notes move to one appendix |
| Pilot | One complete system is built and tested before the books are final |

"Checked" below means that I ran it in the emulator, or counted it from the board files. Nothing here has been tried on
a 2.0A board, because none has been made.

## 1. The verdict

The books are accurate and well written, and much of the teaching design is good enough to keep as it is. But they
aren't ready for this class. They describe a different course: one student at one computer, on a Hydra with no Vera X,
with an adult who programs the chips.

Five things have to change before a class can use them:

1. **The Vera X has to become part of the machine.** The manual says that it isn't in the kit and that the book won't
   show how to build it. A full build guide exists, but no book mentions it.
2. **The course has to be written for four people sharing one Hydra.** The workbook, the files, the rubrics and the
   materials lists all assume one student each. Some instructions now harm a teammate's work.
3. **The transcripts have to be recorded again on the class's machine.** With a Vera X, its keyboard and a set clock,
   25 of the 134 transcripts in the answer keys come out differently, and one tells students to stop the wrong task.
4. **Programming the chips has to be taught.** The manual gives it five generic steps, the Course Guide gives it "an
   hour of your time", and nothing covers the ATtiny861.
5. **The build needs two routes and a new timetable:** one for boards with bare socket positions, and one for boards
   with the sockets already fitted.

The manual and the Technical Reference mostly need correcting and trimming. The Student Companion needs the most new
writing, and the Course Guide needs its year plan, kit list and assessment redone.

## 2. Blockers

Fix these first. Each one would stop a class, lose work, damage hardware, or bring a complaint.

| # | Where | What's wrong | What to do |
|---|---|---|---|
| B1 | `16-vera.md:32`, `03-soldering.md` 3.8, `t03-room.md:83` | The Vera X is "optional" and "isn't part of the kit". 3.8 describes only the older hand-wired glue board | A new build chapter for the carrier card (section 3) |
| B2 | Everywhere a card goes into a slot | **The slots aren't keyed.** The carrier card can go in backwards, and that puts the supply on the wrong pins. The memory card relies on a mark at contact 1 | An arrow on both cards and on the board, a two-person check, and a meter test of slot 0's supply pins before the card goes in. Best of all, a physical key |
| B3 | `lab04.md:56-61`, `t11:279-299`, Quiz 7.2 (`t16:165-189`) | "`kill 2`" stops the shell on the Vera X screen, not `sleep`. Checked: the `sleep` keeps running | Print `kill N`. Have the student read the task's name aloud first. Record the answers again |
| B4 | `lab03.md`, 8 of the 11 projects, and labs 17, 19-21, 25 and 26 | Every student writes the same file names in one shared `/sd/0/work`. The second to save wins, with no warning | A directory for each student, made in Lab 3, and `team` for shared work |
| B5 | `00-about.md:42-45`, and 18 sheets in all | "Press **Save card**" and "**Load…**" exist only in the web emulator. Nothing says how to save or back up on a real Hydra | One end-of-lesson routine: close files, both seats say "saved", copy to the PC weekly, switch off |
| B6 | `14-disks.md:74-82` | `mkfs 0 MYCARD` is the first thing shown for a card, and the warning comes after it. It asks nothing before it erases the team's whole year | Warning first. Say when *not* to do it: the kit's card comes ready. Make it an adult's job in the course |
| B7 | `05-switching-on.md:328-330` | Type `hwtest` at the Vera X's keyboard and the screen stops dead. The menu is only on the serial terminal. Checked | "Start it from the PC", and why |
| B8 | `05-switching-on.md:144-189` | The first switch-on shows a full start-up on the terminal. With a Vera X and its keyboard, the terminal stops at `task 1: init`, and then says `press Enter for a shell`. A team will think the board has failed | Show both screens side by side |
| B9 | `30-debugger.md:380-396` | `db -p 2` stops the other seat's shell. Checked | Use the task number that `ps` shows |
| B10 | `20-forth-hydra.md:324`, `22-hylang-hydra.md:239`, `lab13.md:35` | `text-off` and `echo text off` make the screen's console vanish for whoever is using it. Checked for both | Make it a whole-team step, and give the command that brings the text back |
| B11 | `06-first-steps.md:427-461` | The chapter for beginners sends students to `hmchar`. Its list of occupations includes "Prostitute/Pimp" and "Courtesan", and it is on the sample SD card | Cut the section. Make a class SD card without `/sd/0/games` |
| B12 | `t07:186-199`, `t03:110-111` | "It's the student's own", and pairs "don't work for projects". Four people can't be marked on one program | Section 7 |

## 3. The Vera X carrier card

**What exists.** `board/HydraVeraXCard/BUILD.md` is a complete guide: a parts table with orientations, seven soldering
steps with drawings, the ATtiny's firmware and fuses, mounting the module, a six-stage bring-up, a fault table and the
settings. It's better than anything I'd have proposed from scratch. It went into Git
on 28 December 2026, with its drawings, parts list and Gerbers. No book mentions it yet.

**The size of the job.** The card has 45 parts and 187 pads, all through-hole. Leave out the optional parts and about
163 joints remain. That's a good job for the pair that isn't at the main board.

**What it needs for students:**

* **Rewrite it from a prototype's notes into instructions.** "The first card is also the design's first test" has to
  go, and the README's "not yet made or tried" is out of date: yours works on your 1.8C.
* **Decide the options.** Leave out D4 to D7, J7 and J8, and say so once. If you want ESD protection in a classroom,
  fit D4 to D7 and make them compulsory instead.
* **Replace bring-up stage 2.** It needs a scope or logic probe on J8. Give students a pass or fail that a meter and
  the serial terminal can show, and keep the probe for the teacher's fault page.
* **Test the slot before the card.** Add a table of slot 0's supply pins (+5 V, +3.3 V, +12 V, −12 V, ground), measured
  with a second student reading the pin numbers back. The manual's power test (4.3) checks only U1 and U42.
* **Name the 2.0A board's parts.** The guide uses a 1.8x name for the slot's buffer (U59; on 2.0A it's U20).
* **Support the cables.** The card has no bracket, so a VGA cable can lever it out of its slot. A printed bracket, or a
  tie point on the case, is worth designing before 24 students plug monitors in.
* **Add Vera X rows to the fault charts** in 5.7 and in the Companion's Unit 5. Neither has one.
* **Update the version shown.** The guide expects `vera 47.0.2`; your module reported 48.156.1.

**Where it goes.** A new manual chapter after "Switching On": the serial console proves the Hydra, and then the card
goes in, one stage at a time. In the build log, it becomes a unit of its own. Soldering can run in parallel with the
main board; only the bring-up waits.

**Then teach what it adds.** The word "mouse" appears nowhere in the Companion. Manual sections 16.8 and 16.9 have the
material for a lab on the keyboard, the mouse and sprites.

## 4. The main board

**The joints** (counted from the 2.0A board file):

| Step | Joints |
|---|---|
| 1 Resistors and networks | 107 |
| 2 Ceramic capacitors | 164 |
| 3 The 48 sockets | 1,136 |
| 4 Oscillators, crystal, small headers | 108 |
| 5 Electrolytics and fuses | 44 |
| 6 Slots, large connectors, battery holder | 574 |
| **Total** | **2,133** |

Factory-fitted sockets remove 53% of the soldering, which leaves 997 joints. **The books have no route for such a
board.** Write two:

* **Route A, bare board:** the build as it is now.
* **Route B, sockets fitted:** step 3 becomes an inspection. Check every socket's notch, look for missed or bridged
  pins, and record it in the log. Steps 4 to 6 don't change, but "lowest parts first" no longer holds, so the
  board needs supports to lie flat. Try this on the pilot.

With the carrier card, that's about 575 joints a student on Route A, and 290 on Route B. Both are enough to learn on.

**Other corrections:**

* **Remove surface-mount material** from the student route. 3.8 on ordering the memory card belongs in a teacher's
  buying page.
* **One serial chip.** The choice between Rockwell and WDC runs through 3.8, 4.4 and Unit 3. Put the W65C51N in every
  kit, and students need one kernel file, `bios_wdc.bin`.
* **Leave the game ROM (U36) out of the class kit.**
* **Move the SD module's wiring from 14.2 into Chapter 4.** Every kit has one now, and nothing can be saved without it.
* **"J28 is a chip"** needs a sentence. A beginner expects J to be a connector.
* **The power supply.** `t03` says that second-hand is fine, and `t04` says to inspect it. For a class, buy new
  ones of one model with a −12 V rail, and test each before a student uses it. Try the pilot's supply with no chips
  fitted: some supplies need a load to regulate, and the first power test has none.
* **Photographs.** There are none in the four books. The drawings are good, but students need to see a real good
  joint, a real bridge, and the finished board. Take them during the pilot.

## 5. Programming the chips

A system has 11 chips to program, without the game ROM. For six teams that's 66:

| Chips | How many | Tool |
|---|---|---|
| Kernel ROM, U6 (PLCC-32) | 1 | Programmer and PLCC adapter; an extraction tool for the socket |
| Paged ROMs, U31, U32 and U34 | 3 | Programmer |
| GALs, U8, U9, U10, U27, U29 and U47 | 6 | Programmer |
| ATtiny861, on the carrier card | 1 | The same programmer, or an ISP lead on J6 |

**What's missing:**

* **A set-up page for the team's PC.** It needs the terminal program and serial driver, the emulator and Node.js, the
  programmer's software and driver, and a way to write SD cards. The school's IT staff will need it weeks ahead. Check
  which systems the programmer's software runs on; as far as I know, XGecu's is for Windows only.
* **A real procedure in 4.4:** check the chip's name, blank check, program, verify, label, log the file's version.
  Show the software's screens.
* **The ATtiny861.** Its fuses are the one step here that can make a chip unusable without special equipment, so an
  adult should check them on the screen before the button is pressed.
* **A lesson.** Programming a GAL is the moment when hardware and software meet, and no lab says what a ROM image or a
  GAL equation is. Open one small GAL's equations and trace one output by hand; then program it.
* **"Skip this if your chips came programmed"** has to go, from `01-welcome.md:412-413`, from 4.4 and from Unit 3.

One programmer for two teams is enough. It doesn't need a soldering supervisor, so it suits a pair that isn't at the
bench.

## 6. Four people, one Hydra

**The good news: it works.** The screen with its keyboard, and the PC's serial terminal, are two independent seats.
HydraOS runs both at once, and that's the strongest argument for a Vera X in every kit. No book explains it, and it
should be the first thing a team learns.

**How the two seats behave** (checked):

| What | What happens |
|---|---|
| `/sd/0`, `/sram` | Shared. Each seat sees the other's files |
| `/ram` | **Private to each shell**, and gone when that shell ends with `bye`. A file made at one seat isn't there at the other |
| Tasks | With both shells running, nine of the sixteen are in use. A pipeline of six programs works, and a seventh gives `no free task`. The books say nine programs (8.7, `lab05:135`, card 2) |
| Sound | A channel can be claimed. Then the other seat's `play` says that the channels are busy, its `sndctl` commands answer `busy`, and its writes to `/dev/snd` vanish silently |
| Reset, power, `hwtest`, serial speed | Affect both seats |
| Personal profile files on `/sd/0` | Affect all four students |

**Add a two-page "Sharing one Hydra"** early in the manual, a pocket card, and a sheet for the wall:

* **Four roles,** changed at every numbered step: seat A (the screen), seat B (the PC), a **navigator** with the
  manual, and a **recorder** who predicts, tests and logs.
* **Four roles at the bench:** solderer, reader and placer, inspector with the meter, log keeper.
* **Say it before you do it:** power, reset, `hwtest`, `mkfs`, sound, taking the card out, <kbd>CTRL</kbd>-<kbd>]</kbd>
  <kbd>X</kbd>.
* **Never `kill` a task without reading its name.**
* **Files:** your own directory for your work, and `team` for shared work.
* **The end-of-lesson routine** (B5).

**During the build there's only one seat.** Until the Hydra works, four students have one PC and an emulator, for up
to half the year. The plan must keep the other pair busy with paper labs, chip programming, inspection and the log. If
a computer room is free for the taught lesson, book it for that half: the web emulator is a single file that needs only
a browser.

## 7. The Student Companion

**Split it.** Take Units 2 to 5 out as the **Team Build Log**, one for each Hydra. Add the carrier card, chip
programming and socket inspection units. Every row needs "fitted by" and "checked by" (two different people), and each
shift needs its roles. What's left is the lab book.

**Fix the sheets:**

* 38 sheets have one "Name" line. Lab sheets keep it and add "Team" and "My role today". Project sheets need a table of
  parts, owners, testers and dates.
* All 11 projects print the same rubric, plan and saving paragraphs. Print each once.
* Labs 4, 10, 19, 20, 24 and 25 have 11 or 12 written prompts as well as the typing. Split each over two lessons; a year
  has room.
* `lab21:134` has an exit ticket about `GOSUB`, which no lab uses. `lab14:110` sends students sixteen chapters ahead.
* `lab20:84` uses an under-13 example. Use ticket prices or the driving age.
* **The answer lines may not print.** In Windows' own PDF renderer the ✎ lines are missing, so "write on the lines"
  sits above a blank gap. They're drawn with a CSS gradient (`book.css:170`). Use real borders. I didn't check Acrobat,
  so print one sheet and see.

**The labs and projects for four:** *works* needs no change, *roles* needs the role rota and its own file names, and
*redesign* needs rewriting.

| Lab | | Change |
|---|---|---|
| 1 Hex | Works | On paper, alone |
| 2 The emulator | Redesign | "The practice Hydra", in pairs, during the build |
| 3 First commands | Roles | Make your own directory. Run `chorus` at one seat only |
| 4 Tasks | Roles | `kill N`. Ask "which `forth` is mine?" |
| 5, 6 `rc` and scripts | Roles | Each writes one script, and a teammate runs it |
| 7 Namespaces | Works | A pair at each seat. Compare the two `ns` listings: they differ, and that's the lesson |
| 8 Windows | Redesign | "Two consoles, and windows". Move it to just after Lab 4 |
| 9, 10, 11 Text, devices, disks | Roles | A race; a shared table; one seat still while the other measures |
| 12 Sound | Redesign | Channels 0-3 and 4-7, then a two-part round |
| 13 Graphics | Redesign | Two sketch and predict, one draws, one measures |
| 14 Pins and `/proc` | Redesign | One pair wires with the power off, the other explores `/proc`; swap next lesson |
| 15 Numbers | Roles | Paper first |
| 16-21 The languages | Roles | Driver and navigator at each seat |
| 22 Devices from code | Redesign | One job each, then compare |
| 23 Three languages | Roles | A natural jigsaw. Nobody else runs anything while you time |
| 24 Machine code | Works | One student for each register |
| 25, 26 `as` and `db` | Roles | One steps, and the others predict A, X and PC |
| *New* | | The mouse, keyboard and sprites; programming a GAL; saving and backing up |

| Project | | Change |
|---|---|---|
| 1 Quiz, 4 Notebook, 9 Codes | Roles | One question type, command or half of the cipher each |
| 2 Turtle | Redesign | A file of words each, and one program that includes them |
| 3 Music | Roles | One voice each |
| 5 Background | Roles | A script and log file each |
| 6 Traffic lights | Redesign | Two pairs: wiring and script. One person controls the power |
| 7 Machine code | Redesign | Write it on the emulator, because its crashes need resets. Time it on a quiet Hydra |
| 8 Catch, 10 Reaction | Roles | Player, falling objects, score, sound; two play, two time |
| 11 Your own | Roles | A contract naming four parts and their owners |

**Marking four people fairly.** The build rubric (`t07:206-234`) already marks each student from the records. Do the
same for projects:

* Team product 40%, own part and interview 30%, quizzes and exit slips 30%. Those weights are a suggestion.
* Replace "It's the student's own" with "the student's own part", which they can change on request.
* The teacher picks who explains, and picks a line that someone else wrote.
* A private rating by teammates moves a mark by one level at most.
* Look at the parts table half way. An empty row means a conversation then, not a bad mark in June.

## 8. The Educator's Course Guide

* **Make the year course the book.** Shapes A, B, C, E and F take up most of `t02`, `t17` and `t18`. Move them to a
  supplement.
* **Redo Shape D.** It has eight teams of three, 24 computers and no Vera X. Section 9 has a replacement.
* **Redo the kit list** (`t03`, `print4`). It lacks the carrier card and its parts, the VERA X module and its
  standoffs, the PS/2 keyboard and mouse (a USB-only keyboard won't work), the VGA monitor and cable, the programmer,
  PLCC adapter and extraction tool, slot supports, and the SD card's backup. It says "a computer for each student" and
  headphones "a pair each".
* **`t03` contradicts the course:** "One computer each". So does `t05:131`, where killing the wrong task is
  "instructive": it now ends a teammate's work. Show it once, at the front.
* **Lesson timing** (`t05:12-16`): 25 minutes of "Do" with one or two keyboards leaves half the team idle. Change
  roles at 12 minutes, and keep two questions to answer alone.
* **Add:** a team roster and role rota, how to form teams, what to do when a member is away or doing nothing, a page
  for the school's IT staff, a teacher's rehearsal (build one carrier card and program one set of chips first), and a
  spare working Hydra for the team whose board won't start.
* **Reorganize the markbooks** (`t18`) into one, grouped by team.
* **Trim the under-14 material** (`print3:19`).
* `t03` gives the web emulator's size as 2.9 MB. It's 3.6 MB.

**Wrong answers in the keys:**

| Where | The key says | On the team's Hydra |
|---|---|---|
| `t15:349` | "The Hydra has no `test` command" | It has. **This is wrong on every Hydra.** Checked |
| `t11:246-259` | Six tasks | Nine |
| `t11:279-299`, `t16:165-189` | `sleep` is task 2 | 3 from HyForth, and 4 from `rc` |
| `t11:465-467` | Seven in use, nine free | Ten in use, six free |
| `t05:231-248` | Two shells, seven tasks | Three shells, ten tasks |
| `t12:414-420` | `/env` has four names | `window` too |
| `t16:196-222` | The whole start-up on the terminal | It stops at `press Enter for a shell` |
| `t14:301`, `t14:434` | Task 3 | Task 4 |
| `t11:613`, `t12:107`, `153`, `214`, `t16:274` | 253 KB free on the RAM disk | 252 KB |
| `t15:341` | A backup named `2000-01-01` | Today's date |

**The general fix:** record every transcript with `--vera --smc --rtc`, and make that the standard machine for all the
books. `00-preface.md:107-136` describes a Hydra with no Vera X; that one table is where the change starts.

## 9. The year

For 24 students in six teams of four, with a 90-minute workshop and two 50-minute lessons a week, as Shape D has now.
One adult can supervise eight students soldering, so four benches run at once.

**The bench time,** in 45-minute shifts. The main board's figure is the Guide's own. The other figures are my estimates,
for the pilot to correct.

| | Route A, bare board | Route B, sockets fitted |
|---|---|---|
| Main board | 26 | 18 |
| Carrier card, with its mounting and bring-up | 4 | 4 |
| **For each team** | **30** | **22** |
| Weeks, one adult (2 shifts a team each week) | 15 | 11 |
| Weeks, two adults | About 9 | About 6 |

Allow two weeks of practice before, and three for faults after.

**I'd order the sockets fitted.** Students still solder about 290 joints each, on more varied parts, and the class gets
its Hydras a month earlier. The month matters because the second seat arrives with the Hydra.

| Weeks (Route B, one adult) | Bench | Lessons |
|---|---|---|
| 1-2 | Safety, practice kits, teams and roles, kit count | Hex; the practice Hydra |
| 3-10 | Main board and carrier card, two pairs in rotation | First commands, tasks, `rc`, scripts, files, on the emulator |
| 11-13 | Program the chips; power test; first switch-on; the Vera X, stage by stage | What's in a ROM and a GAL; numbers |
| 14-16 | Faults; SD module; keyboard and mouse | Sharing one Hydra; two consoles and windows; saving |
| 17-22 | Pins and traffic lights | HyBASIC in depth; sound; graphics, mouse and sprites |
| 23-25 | A team project | HyBASIC project |
| 26-29 | Catch-up | Three languages compared; machine code; the debugger |
| 30-35 | The team's own project | The same |
| 36 | Showcase | Reports, Passport |

Route A moves everything from week 11 on by four weeks, and takes them from the last two blocks.

**One main language.** The books teach four, with `rc`. That's too much for a class that also builds a computer. Make it
HyBASIC, keep HyForth to what the shell needs (19.1 to 19.6), and use Lab 23 to show all three. The rest of HyForth,
hylang and the grid become extensions for students who want them. Two teams' Hydras talking over the grid would make a
fine showcase.

## 10. The User's and Builder's Manual, chapter by chapter

| Chapter | Verdict | Main changes |
|---|---|---|
| Preface | Rewrite | The class's Hydra; ages; a page on using the book in a team |
| 1 Welcome | Trim | "Optional" Vera X (114, 416); I²C and SPI used before they're explained (113); task counts; make 1.4 a labelling activity |
| 2 Emulator | Split | The class command is `run.js -i --vera --smc --view`. Move 2.5 to 2.7 to Appendix H |
| 3 Soldering | Keep | Move 3.8 to a buying page |
| 4 Building | Extend | Two routes; SD module; chip programming; slot test |
| *New* | Write | Building the Vera X card |
| 5 Switching on | Rewrite 5.3-5.5 | Both consoles; checks for the SD card, sound, screen, keys and mouse. Changing the serial speed garbles the PC's seat. Keep 5.7 and extend it |
| 6 First steps | Trim | `/ram`'s privacy (325 on); your own directory; cut `hmchar`; move benchmarks (463-476) to 25 |
| 7 Starting | Trim | 349: `cp` to `/sd/0/lib` fails until `mkdir /sd/0/lib`. Checked. Same at `08:508` |
| 8 `rc` | Keep | Pipeline limit (233-236). Core: 8.1, 8.2, 8.6, 8.7 |
| 9 Files | Trim | Core: 9.1 to 9.4 and 9.9. `/pc` gives an i/o error unless the PC's tool is running |
| 10 Windows | Keep | Teach it as two consoles first |
| 11 Commands | Reference | Add a page of the twenty commands a class needs. `mkfs` asks nothing before it erases |
| 12, 13 | Reference | `12:158` and `15:136` should say that `sndctl` answers `busy` |
| 14 Disks | Reorder | Warning before `mkfs`; add backing up |
| 15 Sound | Keep | A sharing rule; practice on the Vera X's own voices |
| 16 Vera X | Rewrite 16.1 | The rest is good |
| 17, 18 | Mostly optional | 17.2 needs a wiring drawing. Core: 18.1 to 18.3 |
| 19, 20 HyForth | Extension after 19.6 | "Kill forth" (19:441) is unclear with two shells |
| 21, 22 hylang | Extension | Split 22.11 to 22.15 |
| 23 HyBASIC | **Keep: the best beginner's chapter** | |
| 24 HyBASIC and the Hydra | Extend | Graphics, sprites and the mouse need teaching, not listing |
| 25 Three languages | Keep | A misplaced 1.8D sentence (265) |
| 26 The grid | Extension | |
| 27 to 30 Machine code | Trim | Keep 28.1 as the model lesson. `PREEMPT_OFF` (27:415) can freeze both seats. `show1.s` is used in 30.8 but made in 30.12 |
| Appendices | Extend | A new appendix for the 1.8C and 1.8D, from the notes in 16 of the manual's files, and in eight of the reference's files. Print Appendix G as a card |

**Also:** "if you have one" for the Vera X (`15:8`, `20:298`, `22:234`, `24:159`, `26:11`) should go.

**The Technical Reference** is right to be separate. One for each team, as a PDF, is enough. Its 1.8D lines move
too; three of its files are generated, so change their sources.

## 11. What to keep

Don't rewrite these:

* the fault chart, the fault diary, and the rule of changing one thing at a time;
* predicting before typing, and the keys' comments on likely wrong guesses;
* exit tickets with "has it, nearly, not yet", and marking notes with sample answers at four levels;
* the build drawings by step and colour, and "check yourself" at each step;
* inspection before power, and the safety topic;
* the Passport, signed by classmates;
* the pocket cards, Lab 24 on paper, and Quiz Set 7;
* `t08` and `t09`, and the plain, honest tone;
* checked transcripts: all 134 in the keys matched exactly on the machine they were recorded on.

## 12. The order of work

| | Work | Needs the pilot? |
|---|---|---|
| 1 | Commit the carrier card's guide, drawings, parts list and Gerbers. **Done**, 28 December 2026 | No |
| 2 | Fix the plain errors: B3, B6 to B11, the `test` answer, the pipeline limit, `/sd/0/lib`. **Done**, 28 December 2026, but for the class's SD card without the games (section 13) | No |
| 3 | Change the standard Hydra, and record every transcript again. **Done**, 28 December 2026: Chapter 5 and Quiz 7.3 stay on a Hydra with no Vera X, as they're about its first switch-on | No |
| 4 | Move the 1.8C and 1.8D notes to an appendix. **Done**, 28 December 2026: the manual's Appendix L | No |
| 5 | Write "Sharing one Hydra", the pocket card and the end-of-lesson routine. **Done**, 28 December 2026: the manual's section 6.12 (and 4.1 for the bench), the Companion's Card 10, and the Guide's Topic 3 and its sheet for the wall. The sheets' steps still say `/sd/0/work`, which section 6.12 explains; step 6 changes them | No |
| 6 | Split the Companion; redesign the labs and projects marked in section 7. **Done**, 28 December 2026: a fifth book, the Team Build Log (`manual/buildlog`), one for each Hydra, and every lab and project sheet written for a team of four. Left out: the log's units for the carrier card and for programming chips, and the lab on programming a GAL, which wait for step 8's chapter; and a new lab on the mouse, keyboard and sprites | No |
| 7 | Redo the Guide's year, kit list, assessment and markbooks. **Done**, 29 December 2026: Topic 2 is one course, the year, for six teams of four, and the shorter courses are in a new Part Five. The kit list is one table for each team's Hydra. There's one markbook, by team, and new pages for the teams and for the school's IT staff. The mouse and sprites are a workshop in Topic 5. **The bench times are estimates**, for the pilot to correct. Left out: the shifts' sheets for the carrier card and the chips, which wait for step 8 | Timings |
| 8 | Write the carrier card chapter, Route A and Route B, and chip programming. **Drafted**, 29 December 2026: the manual's new Chapters 4 (Programming the Chips) and 7 (Building the Vera X Card), the two routes in section 5.1 and step 3, the Build Log's Units 2 and 7, and Appendix I's list of the carrier card's parts. The chapters after them moved on by one or two, so section numbers in this critique, and in the rows above, are the old ones. The bring-up starts with an empty card, which shows a backwards card before a chip can be hurt. Nothing in either chapter has been tried by a class or on a 2.0A board | Draft first, then correct |
| 9 | Photographs, measured voltages, fault rows | Yes |
| 10 | Try the books on four students who haven't seen a Hydra, then print | Yes |
| 11 | An edition of the Companion and the Guide for each language, whose shell is the class's language, so that a class learns only one. **HyBASIC's is done**, 29 December 2026, with a class SD card (`sdcard-hybasic.img`, no games) and an emulator page (`hydra-16-hybasic.html`). It answers sections 13.3 and 13.4. **hylang's is done**, 1 January 2027, for the same beginners: `manual/companion-hylang` and `manual/educator-hylang`, with a card and a page of its own (`sdcard-hylang.img`, `hydra-16-hylang.html`). An edition has only the files that are its own, and the two share the rest, with each language's passages marked in it. **HyForth's is done** too, 1 January 2027: `manual/companion-hyforth` and `manual/educator-hyforth`, with `sdcard-hyforth.img` and `hydra-16-hyforth.html` | No |

Steps 2 to 6 can start now.

**What the pilot must find out:**

* Does the 2.0A board start, and does everything in the hardware test pass?
* **Does the Vera X work at 7.16 MHz?** It has only run on your 1.8C. Decide J5's setting for the class from this.
* **Does F1 clear the Vera X module?** By the datasheet and the drawings, the gap is only about 1.5 mm. F1 is new on
  2.0A, so your 1.8C can't answer it.
* The voltage at every point that students will measure, with and without chips, on the supply you'll buy.
* Real times for each step, on both routes if you can.
* The programmer's exact screens and settings for all three kinds of chip, for section 4.3 to 4.7. Above all, whether yours sets the
  ATtiny861's extended fuse: the SMC firmware's authors say that some TL866 programmers don't.
* The two resistances in Chapter 7: J2's pins 3 and 4 on the bare card, and U1's pins 16 and 8 on the finished one.
* What a card in backwards really does in stage 1, on the spare board, with no chips on the card.
* Whether the release of the SMC firmware that you use still has a file called `firmware_with_bootloader.hex`.
* Whether a card can be keyed, and where the bracket goes.
* Which PS/2 keyboards and mice work. Buy the class's from that list.
* Speaker level, and whether two seats' sound is bearable in a room of six.
* What faults you made. They're the best rows for the fault chart.

## 13. Decisions for you

1. **Sockets fitted at the factory?** I'd say yes, for the reasons in section 9.
2. **Other computers during the build?** One PC for four students is thin until the Hydra works. A computer room for one
   lesson a week would solve it.
3. **HyBASIC as the one main language?** Section 9 assumes it.
4. **A class SD card without the games?** I'd make it a separate image, so the ordinary one stays as it is.
5. **A key and a bracket for the carrier card?** Both would be cheaper to add before a class set of boards is ordered.

## 14. How this was done, and what wasn't checked

The Companion's units and labs, the Guide, and the manual's build chapters were read closely; the rest of the manual by
readers who reported line by line; the Technical Reference only in samples. The findings marked "checked" were run
again. The others rest on one reading, so look at the line before you change it.

**Not checked:** any hardware; the labs worked through step by step by a person; the projects run from end to end at two
seats; real lesson times; reading level; the PDFs in Acrobat or on paper; sound by ear; `/pc` copying with a real serial
line; and prices or stock. The kit's shopping list is still a separate job.
