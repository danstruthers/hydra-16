# Topic 3. The Room, the Kit and the Emulator

There are three ways to have a Hydra in the room, and most courses end up using two of them at once.

| | Emulator only | One built Hydra, and emulators | A Hydra for each group |
|---|---|---|---|
| What it costs | Nothing but the computers you have | One kit, one set of tools | A kit for every two or three students; tools for each bench |
| Before the first lesson | An hour | The build: 20 hours of yours, or a group's | The build, which runs alongside the labs: 11 to 26 weeks (Topic 6) |
| What students miss | The build; real pins, real sound, a real fault | Hands on the hardware, for most of them | Nothing |
| Labs you can't do | 14 Part A; Project 6 | None, in turns | None |
| Best for | Shapes A and B; a first year | Shape C; a first build | Shapes D and E |

The middle column is the one to start with. One real Hydra on the front bench, wired to a projector, changes how a
class sees thirty emulators. They stop being a web page, and become *copies of that*.

## The emulator

### Getting it onto every computer

The web emulator is one file, `hydra-16.html`, of about 3.6 megabytes. It needs no installation, no network, no
account and no plug-in. Any browser of the last few years will run it straight from a disk.

1. Take it from the project's `hydra-os/bin` folder. On the project's GitHub page, open `hydra-os/bin/hydra-16.html`,
   and then choose *Download raw file*. It's made with every build of HydraOS, so it always matches the ROM images
   beside it.
2. Copy `hydra-16.html` to a shared drive, or onto each computer, or onto a memory stick for each student.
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

A kit is planned. Until there is one, this table shows what one Hydra is made of. To price it, use the manual's
Appendix I, which lists every part with its value and its package, and section 3.8, which says where the parts come
from.

| What | How many | Notes |
|---|---|---|
| The main circuit board | 1 | Revision 2.0A |
| The parts soldered to it | 220 | All of them are through-hole: 48 chip sockets, 36 resistors and networks, 101 capacitors, three fuses, four memory slots, two oscillators, a crystal and a battery holder, and headers and connectors |
| The chips for the sockets | 44 | Four of the ROM sockets stay empty |
| A memory card | 1 or more | Bought ready-made, with its four RAM chips fitted, so there's nothing to solder. The first goes in memory slot 0 |
| The five ROM chips and the six GALs, programmed | (of the 44) | Programmed already, or a programmer that takes both and an hour of your time (section 4.4) |
| A CR2032 cell | 1 | For the time chip's battery holder, BT1 |
| An ATX power supply | 1 | Any desktop PC's; second-hand ones are fine |
| A power switch, a reset button, an LED | 1 each | The switch must be one that stays on |
| A USB to RS-232 adapter | 1 | With a 9-pin plug. It must *not* be a "TTL" adapter (section 5.1) |
| An SD card module, and a small SD card | 1 each | A 5-volt module that can share an SPI bus (section 14.2). It isn't strictly needed, but without it nothing can be saved on the Hydra itself |
| A PC, to be the terminal | 1 | Anything with a USB port |
| For Lab 14 and Project 6 | | LEDs, 2.2K resistors, hook-up wire, a push button |
| A Vera X video card | Optional | It isn't part of the kit. The emulator has one |

**Spares.** For a class build, hold spares of whatever is cheap and easy to damage: sockets of each size, a few of
each resistor and capacitor value, one of each of the common logic chips, and a second set of ROM chips. A whole
lesson lost to one bent pin costs more than the spare.

## A bench for soldering

For each pair of students at a bench:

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

The room also needs two multimeters, and an anti-static wrist strap for whoever is fitting chips. Keep the
isopropyl alcohol and brushes yourself. Have a first-aid kit that someone knows how to use, and running cold water
within a few steps.

## The room for keyboard lessons

* **One computer each.** Pairs work for labs if they swap the keyboard at every numbered step. They don't work
  for projects.
* **Headphones** for Labs 12 and 22, and Project 3. Thirty Hydras playing "Frère Jacques" out of step is a round
  nobody wants.
* **Paper.** The Companion is meant to be written in, with a pencil. Students who are asked to *predict* on paper
  before they type learn far more from the same lab than students who just type. If you can't print a Companion
  each, print the lab sheets as you need them.
* **The manual within reach**, on paper if you can. A student with the manual open beside the keyboard looks
  things up. A student who must switch windows to find it doesn't.

## What each lab and project needs

Beyond a computer with the emulator, these are the things to have ready, and to try first. Each shape's plan in
Topic 2 lists them for a class of 24.

| Lab or project | Have ready | Try first |
|---|---|---|
| Lab 2 | A way to keep each student's card: a file, a fixed seat or a memory stick (above) | The emulator, with a student's login |
| Lab 3 | | `edit`'s <kbd>CTRL</kbd>-<kbd>O</kbd> and <kbd>CTRL</kbd>-<kbd>W</kbd>, on the students' computers |
| Lab 8 | | <kbd>CTRL</kbd>-<kbd>]</kbd>, and a console 80 columns wide |
| Labs 12 and 22, Project 3 | Headphones | The web emulator's **Sound** button, and **Real time** |
| Lab 13 | Squared paper | The Vera X, on in **Setup…** |
| Lab 14, Part A | A real Hydra; an LED, a 2.2K resistor and three wires | The LED on the front-bench Hydra |
| Lab 16 | Five numbered cards or paper plates, for the stack | |
| Lab 24 | Pencils; cards for the registers A and X and the program counter | |
| Lab 25 | A card image with `stars.s` on it, for students who type slowly (above) | |
| Lab 26 | Each student's `stars.s`, from Lab 25, kept in `/sd/0/work` | |
| Project 2 | The Vera X | |
| Project 6 | A real Hydra; three LEDs (red, amber and green), three 2.2K resistors, and wire | |

**Printing.** The whole Companion is 235 pages: the build log 25, the labs 109 at four or five pages each, the
projects 48, the cards 18, and the logbook and Passport the rest. If you can't print a copy each, print each sheet
the lesson before it's needed, and keep a box of spares.
