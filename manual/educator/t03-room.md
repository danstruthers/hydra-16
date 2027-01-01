# Topic 3. The Room, the Kit and the Emulator

There are three ways to have a Hydra in the room, and most courses end up using two of them at once. The year in Topic
2 uses the last one.

| | Emulator only | One built Hydra, and emulators | A Hydra for each team |
|---|---|---|---|
| What it costs | Nothing but the computers you have | One kit, one set of tools | A kit and a PC for every four students; tools for each bench |
| Before the first lesson | An hour | The build: 20 hours of yours, or a group's | A term of ordering and trying out. The build itself runs alongside the labs, for 7 to 15 weeks (Topic 6) |
| What students miss | The build; real pins, real sound, a real fault | Hands on the hardware, for most of them | Nothing |
| Labs you can't do | 14 Part A; Project 6 | None, in turns | None |
| Best for | Topic 18's Shapes A and B; a first year | Shapes C, D and E; a first build | The year |

If you've never run a build, start with the middle column. One real Hydra on the front bench, wired to a projector,
changes how a class sees thirty emulators. They stop being a web page, and become *copies of that*.

## The emulator

### Getting it onto every computer

The class's web emulator is one file, `hydra-16-{{hybasic: hybasic ~ hylang: hylang ~ hyforth: hyforth}}.html`, of about 2.4 megabytes. It needs no installation, no
network, no account and no plug-in. Any browser of the last few years will run it straight from a disk.

1. Take it from the project's `hydra-os/bin` folder. On the project's GitHub page, open that folder, then
   `hydra-16-{{hybasic: hybasic ~ hylang: hylang ~ hyforth: hyforth}}.html`, and then choose *Download raw file*. It's made with every build of HydraOS, so it always
   matches the ROM images beside it.
2. Copy it to a shared drive, or onto each computer, or onto a memory stick for each student.
3. Open it once on a student computer, with the student's login, *before* the first lesson. School filters and
   locked-down browsers are the commonest reason for a lost first lesson. Find out a week early.

> **WATCH FOR:** The emulator keeps each student's SD card inside the browser's own storage, on that one computer,
> under that one login, for that one copy of the file. Many school computers "reset themselves" overnight. A
> student whose computer does that, or who sits somewhere else next week, finds an empty card. Decide on day one
> which of these you'll do about it, and tell the class:
>
> * **Save card** to a file at the end of every lesson, and **Load…** at the start of the next. This is the
>   robust way. Make it part of packing up, and it becomes a habit.
> * Fixed seats, on computers that keep their browser storage. Simplest, when it's true.
> * A memory stick each, with the emulator and the card file on it.

> **WATCH FOR:** There's another page in the same folder, `hydra-16.html`. It's the same emulator, but its Hydra
<!-- if hybasic hylang -->
> starts in another language, HyForth. The Companion's examples won't work there as they're printed. Its class
<!-- if hyforth -->
> has the system's own SD card, with games and other things on it that a class doesn't need. Its class
<!-- end if -->
> edition, `hydra-16-{{hybasic: hybasic ~ hylang: hylang ~ hyforth: hyforth}}.html`, starts in {{language}}, and its SD card has no games on it.

### Making the students' Hydras match the book

As it comes, the web emulator is the manual's Hydra: a 2.0A board, three RAM modules, a Vera X with its keyboard and
mouse, and a clock that's set. Only the date is different, because it's today's. So leave **Setup…** alone, except where
a lab uses it.

Tell the class one thing at the start. The Vera X's screen is the main console, and the serial console says `press Enter
for a shell` and waits. The labs are typed at the serial console, so click in it, and press <kbd>RETURN</kbd>. When
a lab wants something typed on the Vera X's screen, it says so.

A real Hydra whose Vera X isn't in yet is a little different. Its prompt comes by itself, and `ps` lists three fewer
tasks. The manual's section "This book's Hydra" lists what else changes.

### Giving every student the same starting card

Some labs need files of yours on the card, such as a half-written program or a data file. For those, make a card
image once and hand it out. The terminal emulator's `hydrafs.js` builds one from a folder on your PC (the manual's
section 2.6), and students bring it in with **Load…**. Written to an SD card with `sdwrite.js`, the same image
serves a real Hydra.

### The projector

The terminal emulator (`node hydra-os/sim/run.js -i`) in a large-font terminal window projects better than the web
page. It also has two things worth having at the front. The first is `--pc-dir`, which lets you prepare files in
your own editor and have them appear on the Hydra as `/pc`. The second is <kbd>CTRL</kbd>-<kbd>A</kbd>
<kbd>S</kbd>, which shows what every task is doing. It's the best single picture of multitasking there is.

## The kit

A ready-packed kit is planned. Until there is one, you'll put each one together from these lists. To price it, use the
manual's Appendix I, which has every part of the main board and of the carrier card, and section 3.8, which says where
they come from.

**For each team, the Hydra itself:**

| What | How many | Notes |
|---|---|---|
| The main circuit board | 1 | Revision 2.0A. **Order it with its 48 chip sockets fitted**, if you can (below) |
| The parts soldered to it | 220 | All of them are through-hole: 48 chip sockets, 36 resistors and networks, 101 capacitors, three fuses, four memory slots, two oscillators, a crystal and a battery holder, and headers and connectors |
| The chips for the sockets | 44 | Four of the ROM sockets stay empty. The game ROM, U36, is one of the 44, and only the game uses it. Leave it out, and you need 43 |
| A memory card | 1 | Bought ready-made, with its four RAM chips fitted, so there's nothing to solder |
| A CR2032 cell | 1 | For the time chip's battery holder, BT1 |
| The Vera X's carrier card | 1 | The board, and about 40 through-hole parts. Students solder all of it |
| A VERA X 6.1 module | 1 | Bought ready-made, the kind with the long 26-pin socket underneath. Order it early |
| The module's fixings | 1 set | Four M3 brass standoffs, 18 mm long; four 1 mm nylon washers; eight M3 screws |
| An SD card module | 1 | A 5-volt module that can share an SPI bus (section 16.2) |
| Small SD cards | 2 | One to use, and one ready as a spare |
| A power switch, a reset button, an LED | 1 each | The switch must be one that stays on |

**For each team, what it plugs into:**

| What | How many | Notes |
|---|---|---|
| A PC | 1 | It stays with the team all year. It runs the emulator, the serial terminal and the chip programmer. Part Four has a page to give the school's IT staff |
| An ATX power supply | 1 | Buy new ones, all of one model, with a −12 V output. Second-hand ones save little, and each has to be inspected. Try the first one on your own Hydra |
| A USB to RS-232 adapter | 1 | With a 9-pin plug. It must *not* be a "TTL" adapter (section 6.1) |
| A **PS/2** keyboard and mouse | 1 each | With the round 6-pin plug. An ordinary USB keyboard doesn't work, even with a plug adapter, unless it was made for both. Try one of each before you buy the rest |
| A monitor with a VGA socket, and a cable | 1 | The card has no bracket yet, so a stiff cable can lever it out of its slot. Tie the cable to the case or the bench |
| Sound | 1 | A small powered speaker, or two pairs of headphones and a splitter |
| For Lab 14 and Project 6 | | Four LEDs (one of any colour, and a red, an amber and a green), four 2.2K resistors, wire, and a push button |
| A box with a lid | 1 | For the Hydra, its log and its loose parts, between lessons |

**For the room:**

| What | How many | Notes |
|---|---|---|
| A chip programmer | 1 for two teams | It must take SST39SF040, ATF22V10C and ATtiny861 chips. The XGecu T48 and TL866II Plus do. Each needs a **PLCC-32 adapter** (section 4.3) |
| An AVR ISP programmer, such as a USBasp | 1 | For the carrier card's ATtiny861, if your chip programmer doesn't set its extended fuse properly (section 7.5). It costs very little |
| A PLCC extraction tool | 1 or 2 | U6 can't be levered out of its socket safely with anything else |
| **A spare Hydra that works** | 1 | The one you build yourself, first (Topic 6). It's the one at the front of the class. It's also where you try a doubtful chip, and what a team uses while its own board has a fault |
| A copy of the class's SD card | 1 | As an image file on your own PC. `sdwrite.js` writes it to a card (section 2.6) |

**Sockets: fitted, or not?** Order the main boards with their sockets fitted. That takes away 1,136 of the 2,133
joints, the dullest ones, and the Hydras are finished a month sooner. The month matters, because a team's second seat
arrives with its Hydra. Each student still solders about 290 joints, on every kind of part. If your boards come bare,
the students can fit the sockets themselves, and the year still works (Topic 2, "If your year is different").

**Spares.** Hold spares of whatever is cheap and easy to damage: sockets of each size, a few of each resistor and
capacitor value, one of each of the common logic chips, two GALs, a second set of ROM chips, an ATtiny861 and some
fuses. A whole lesson lost to one bent pin costs more than the spare.

**The class's SD card.** The class has a card of its own, `sdcard-{{hybasic: hybasic ~ hylang: hylang ~ hyforth: hyforth}}.img`, in the same folder as the emulator's
page. Write it to a card for each team before the first switch-on, with `sdwrite.js` (the manual's section 2.6), and
try it in your own Hydra. Two things make it the class's card:

* **It starts {{language}}.** The file `/lib/shell` on the card says which shell the Hydra starts. A real Hydra with no
<!-- if hybasic -->
  card in it, or with some other card, starts HyForth, so its prompt looks right and `PRINT` doesn't work. Type `basic
  -l` there, or put the class's card in and press reset. To make another card start HyBASIC too, put it in and type
  `setup shell basic`.
<!-- if hylang -->
  card in it, or with some other card, starts HyForth, so its prompt looks right and `(print 3)` doesn't work. Type `hylang
  -l` there, or put the class's card in and press reset. To make another card start hylang too, put it in and type
  `setup shell hylang`.
<!-- if hyforth -->
  card in it, or with some other card, starts HyForth too, unless its owner has changed that. If a card starts something else, type
  `forth -l` there, or put the class's card in and press reset. To make another card start HyForth, put it in and type
  `setup shell forth`.
<!-- end if -->
* **It has no games.** The project's other sample card, `sdcard.img`, has some, and they weren't written for a
  classroom.

## A bench for soldering

For each bench, with a pair of students at it:

| What | Notes |
|---|---|
| A temperature-controlled iron, with a stand and a tip cleaner | Not a bare "pencil" iron. The difference it makes to the students' joints is enormous |
| Lead-free solder, 0.5 to 0.8 mm | Topic 4 says why lead-free |
| Safety glasses, for each person | Not optional |
| A heat-proof mat | |
| Flush cutters, needle-nose pliers, tweezers | |
| A magnifier, with a light | One between two is enough |
| Desoldering braid | And a solder sucker for the room |
| Fume extraction | A small bench extractor each, or good cross-ventilation (Topic 4) |

Each bench also needs a multimeter, and an anti-static wrist strap for whoever is fitting chips. The carrier card is a
second board on the same bench, so a small box keeps its parts apart. Keep the isopropyl alcohol and brushes yourself.
Have a first-aid kit that someone knows how to use, and running cold water within a few steps.

> **NOTE:** A board that comes with its sockets fitted doesn't lie flat when you turn it over, because the sockets hold
> it up. Give each bench four small blocks, or a frame, to stand its corners on.

## The room for keyboard lessons

* **A team shares.** At a real Hydra, two students type at once, and the other two have jobs (below). On the emulator,
  one types at a time. If you have a computer for each student, use them in the weeks before the Hydras work.
* **Quiet speakers, or headphones**, for Labs 12 and 22, and Project 3. Six Hydras playing "Frère Jacques" out of step
  is a round nobody wants.
* **Paper.** The Companion is meant to be written in, with a pencil. Students who are asked to *predict* on paper
  before they type learn far more from the same lab than students who just type. If you can't print a Companion
  each, print the lab sheets as you need them.
* **Room for six stations.** Each has a Hydra, a monitor, a PC, two keyboards and four people, and it doesn't move all
  year. The bench for soldering is somewhere else.
* **The manual within reach**, on paper if you can. A student with the manual open beside the keyboard looks
  things up. A student who must switch windows to find it doesn't.

## Four students, one Hydra

A Hydra with a Vera X and its keyboard has two **seats**: the Vera X's own screen, and the PC. Each has a shell of its
own, so two students can type at once. The other two aren't watching, because all four have a job. The manual's section
8.12 explains the seats, the jobs and the rules to the students. Read it first, because this is only your side of it.

| Job | What to look for |
|---|---|
| **Screen** and **PC** | They say what they're about to type. In most labs, both seats do the same step, each in its own directory. In some, one seat watches what the other does |
| **Navigator** | The book is open at the right page. They stop a wrong line *before* <kbd>RETURN</kbd>, and don't reach for the keyboard |
| **Recorder** | The guess is on paper before the answer is on the screen |

**A pair at each seat** is the other way to share a lab: one types, and one reads, checks and writes. Each lab sheet's
**Your team** box says which way suits it, and what to share out. Read that box aloud with the class before they start.

**Changing jobs.** The rule is every numbered step. If a lab's steps are short, call a change yourself, at about 12
minutes and again at 24. Without a rule, the fastest typist types all year.

**Before the first lesson at a shared Hydra:**

1. Put up the sheet for the wall (Part Four), and give each student Card 10. They cut it out and fold it.
2. Make a folder for the team on its PC, and start the PC tool with it (the manual's section 6.2). The Hydra sees the
   folder as `/pc`, and that's where the weekly copy goes.
3. Have each student make a directory with their own name on the SD card, and the team make `team` (Lab 3, step 7). The
   books' examples use `bob`, and each student types their own name instead.
4. Say that `mkfs` is your job, not theirs. It erases a whole card without asking.

**The end of the lesson** is five minutes, and the same five steps every time: save, say "saved", log, copy, switch off.
The team's Recorder runs it. Step 4, the copy, is once a week. Choose the day, write it on the wall sheet, and look in
the PC's folder now and then to see that it's being done. Each copy has the date as its name, so an old file is never
lost under a newer one.

**The classic accidents**, to warn them about:

* **Two seats open one file in `team`.** The last to save wins, and the Hydra doesn't say so.
* **Work left in `/ram` at the other seat.** `/ram` belongs to the seat, not to the student. It isn't lost until the
  Hydra is reset or that seat's shell ends. Go back to that seat, and copy it.
* **`kill 2`**, copied from somebody's notes. Task numbers change, and task 2 is usually the shell at the screen. That
  seat gets a new shell, but what was in the old one is gone.

> **NOTE:** During the build, there's only one seat, the PC, until the Vera X is in. The emulator has both, but one
> keyboard serves them, so one student types at a time.

## Making the teams

**You choose, and it lasts all year.** The log's columns, the files on the card and the Hydra itself all belong to
those four people. So make the teams in week 1, and say that they're for two weeks. Watch who works with whom at the
practice kits. At the end of week 2, change what isn't working. Then they're fixed.

* **Mix what they bring.** Give each team a careful reader, somebody with steady hands, and somebody who likes asking
  why. Spread out those who've programmed before.
* **Split up best friends**, and anybody who always leads or always follows the same person.
* **Look at who's alone.** If your class has only a few girls, or a few who speak another language at home, put two of
  them together, not one in each team.
* **Four is the number.** Three works, with one person as both Navigator and Recorder. Five is one too many at the
  keyboard, so use it only when there's no other way.

Part Four has a page for the teams, with a plan of jobs and pairs that you can fill in and put on the wall. In the
build weeks, change who's paired with whom every four weeks. There are three ways to make two pairs from four people,
so in twelve weeks everybody has worked with everybody.

**When somebody is away.** The team goes on. At the bench, the other member of the pair works with somebody from the
pair that's off. At the Hydra, use a team of three's jobs. In a project, the missing person's tester carries on with
their part. Give the student who comes back a slip from Part Four's "Catching Up", and let a teammate show them what
changed. That's quicker than you doing it, and both of them learn from it.

**When somebody isn't doing anything**, find out which it is:

| What you see | It's often | What to do |
|---|---|---|
| Never holds the iron | Afraid of it, or never offered it | The shift log shows it early. Give them the first shift next week, beside you |
| Always the Recorder | Nobody makes them change, or they'd rather not type | Call the change of jobs yourself, by name |
| Has nothing to show in a project | The part was too big, or never agreed | Look at "Who does what" together. Make the part smaller, with something that works by the end of today |
| Talks to another team all lesson | Bored, and perhaps ahead of the others | Make them the expert on one thing that the team needs (Topic 8) |
| Won't work with one teammate | A quarrel | Put them in different pairs for two weeks, and see each on their own |

**When one student does everything**, it looks like a good team, and it isn't. Ask one of the others to explain the
last step. Topic 7's marks are each student's own, so tell the class at the start that a brilliant program written by
one person gets the other three very little.

**Don't move people** unless you have to. A student who changes teams leaves a Hydra that they helped to build. Try two
weeks of different pairs first.

## What each lab and project needs

Beyond the Hydra, or a computer with the emulator, these are the things to have ready, and to try first.

| Lab or project | Have ready | Try first |
|---|---|---|
| Lab 2 | A way to keep each student's card: a file, a fixed seat or a memory stick (above) | The emulator, with a student's login |
| Lab 3 | | `edit`'s <kbd>CTRL</kbd>-<kbd>O</kbd> and <kbd>CTRL</kbd>-<kbd>W</kbd>, on the students' computers |
| Lab 8 | | <kbd>CTRL</kbd>-<kbd>]</kbd>, and a console 80 columns wide |
| Labs 12 and 22, Project 3 | Headphones or a quiet speaker | The web emulator's **Sound** button, and **Real time** |
| Lab 11 | The PC tool, started with the team's folder, for the weekly copy in step 7 | `/pc`, from the Hydra |
| Lab 13 | Squared paper | The Vera X, on in **Setup…** |
| Lab 14, Part A | A real Hydra; an LED, a 2.2K resistor and three wires | The LED on your own Hydra |
| Lab 16, if you do it | Five numbered cards or paper plates, for the stack | |
| Lab 24 | Pencils; slips of paper for the registers A and X and the flag Z, for each team | |
| Lab 25 | A card image with `stars.s` on it, for students who type slowly (above) | |
| Lab 26 | Each student's `stars.s`, from Lab 25, kept in their own directory | |
| Project 2 | The Vera X | |
| Project 6 | A real Hydra; three LEDs (red, amber and green), three 2.2K resistors, and wire | |

**Printing.** The whole Companion is 227 pages: the labs 117 at four to six pages each, the projects 52, the cards 20,
and the logbook, the Passport and pages for notes the rest. Each Hydra also needs one *Team Build Log*, of 45 pages. If
you can't print a Companion each, print each sheet
the lesson before it's needed, and keep a box of spares.
