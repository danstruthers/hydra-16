# Chapter 2. The Hydra on Your PC

You don't have to build a Hydra to start using one. The **Hydra emulator** is a program that makes your PC behave
exactly like a Hydra-16. It imitates every chip on the board, one clock beat at a time, and it runs the very same
HydraOS that lives in a real Hydra's ROM chips. Programs you write in the emulator run unchanged on a real Hydra,
and the other way round.

> **IN THIS CHAPTER:** You'll run a Hydra on a PC, in a web browser and in a terminal window. You'll choose its
> hardware, share files with your PC, and make SD card images. **You need:** a PC with a web browser. Sections 2.3
> to 2.7 also need permission to install Node.js. Sections 2.1 and 2.2 are all you need to start. Come back to the
> rest when you build a Hydra (Chapters 5 and 6 use it), or when you want to share files with your PC.

This chapter shows you two ways to run the emulator. The easiest is in a **web browser**, with nothing to install.
The other is in a **terminal window** on your PC, which gives you extra tools for exploring. At the end you'll see
how to share files between your PC and the Hydra.

> **FOR TEACHERS:** The web emulator is a single file. Make it once, on one computer (section 2.3). Then copy it to
> every computer in the room, or put it on a shared drive. Each student can then run a complete Hydra with no
> installation and no network. Everything students save stays inside their own browser, on that computer. A student
> who moves to another computer needs **Save card** and **Load…** to take their work along.

## 2.1 The emulator in a web browser

The web emulator is one file called **hydra-16.html**. Your teacher may give it to you, or you can take it from the
project. It's in the `hydra-os/bin` folder, beside the ROM images, ready to use. On the project's GitHub page, open
`hydra-os/bin/hydra-16.html` and use the *Download raw file* button.

> **NOTE:** A class may have an emulator page of its own, such as **hydra-16-hybasic.html**, **hydra-16-hylang.html** or **hydra-16-hyforth.html**. It's the same emulator,
> but its Hydra starts in the class's language, and its SD card has the class's settings on it. If your class has one,
> use it wherever this book says `hydra-16.html`. Section 8.2 says what's different.

Nothing needs to be installed. To start the emulator, open the file in a web browser. Chrome, Edge, Firefox and
Safari all work, and double-clicking the file is usually enough.

The Hydra switches on at once. Within a few seconds the **serial console** fills with the Hydra's start-up
messages. The last of them is `press Enter for a shell`. Click in the console and press <kbd>RETURN</kbd>. The
prompt `0:/>` appears, which means HydraOS is ready for you to type.

<figure>
<img src="figures/web-emulator.png" alt="The web emulator after typing two commands">
<figcaption>Figure 2-1. The web emulator. The serial console is at the top, and the Vera X card's screen is below it.</figcaption>
</figure>

Try your first two commands. Type `2 3 + .` and press <kbd>RETURN</kbd>, then type `ls /`
and press <kbd>RETURN</kbd>:

```session
0:/> 2 3 + .
5
0:/> ls /
bin/   dev/   env/   lib/   mnt/   pc/    proc/  ram/   rom/   sd/    sram/
tmp/
```

The first command added two and three. Chapter 21 explains why the `+` comes after the numbers. (On a class's page that
starts in HyBASIC, type `PRINT 2 + 3` instead, and on one that starts in hylang, `(+ 2 3)`.) The second command
listed the folders at the top of the Hydra's file tree. Congratulations: you are using a Hydra.

### The buttons

Along the top of the page are the emulator's controls:

| Button | What it does |
|---|---|
| **Power cycle** | Switches the Hydra off and on again. Everything in RAM is lost, but the SD cards are kept. |
| **Reset** | Presses the Hydra's reset button. The computer starts again, but RAM is not cleared. |
| **Pause** | Stops the Hydra's clock until you press it again. |
| Speed | **Real time** runs the Hydra at its true speed, 7.16 MHz (or 3.58 MHz, when HydraOS slows it down). **2×** and **4×** run it faster, and **As fast as it goes** runs it as fast as your PC can. |
| **Sound** | Turns on the sound, so you can hear the YM2151 and the Vera X's sound chips. |
| **Setup…** | Chooses what is plugged into this Hydra (see below). |

At the top right, the page shows the Hydra's clock speed and how close to real time it is running. It also shows how
many seconds the Hydra has been switched on.

### The serial console

The big black box is the **serial console**. On a real Hydra, it's the terminal program on a PC connected to the
Hydra's serial port. Whatever you type here goes to the Hydra, and whatever the Hydra prints appears here.

Above the console are three controls:

* The **size** menu sets how many columns and rows the console has. The Hydra notices the change and fits its
  windows to the new size.
* **Copy text** copies everything in the console, including the lines that have scrolled away. You can paste it
  into a document.
* **Paste** types whatever is on your PC's clipboard into the Hydra, as if you typed it.
  <kbd>CTRL</kbd>-<kbd>SHIFT</kbd>-<kbd>V</kbd> does the same. The Hydra asks the page to wait whenever it falls
  behind, so a whole program arrives whole. For programs you'll change often, `/pc` (section 2.5) is handier still.

You can also scroll back through old lines with the mouse wheel, and drag across text to select and copy it.

Your own keyboard works as it does elsewhere. Its layout's **dead keys** work, where you type an accent before its
letter, and so does an input method for typing other alphabets. Some letters aren't among the Hydra's characters
(Appendix E). Such a letter is sent as its accent and then the letter, so `ẽ` arrives as `~e`.

### The Vera X screen

Below the console is the screen of the **Vera X**, the Hydra's optional video card. In the emulator the Vera X is
plugged in unless you turn it off. While it's there, this screen is the Hydra's main console, and its shell starts by
itself. Click on the screen, and you can type and use the mouse there, just as on a real Hydra with a keyboard and
mouse plugged in. Click somewhere else on the page to give them back to your PC. Programs can also draw pictures, move
sprites and play sounds through the Vera X. Chapter 18 shows you how.

So you have two consoles, each with a shell of its own. What you type in one doesn't show in the other. That's why the
serial console waits for you to press <kbd>RETURN</kbd>: you may not want a second shell. If you turn off the Vera X in
Setup, or only its keyboard and mouse, the serial console's shell starts by itself.

### Setup

The **Setup…** button opens the setup panel, where you choose the Hydra's hardware:

<figure>
<img src="figures/web-setup.png" alt="The web emulator's Setup panel">
<figcaption>Figure 2-2. The Setup panel.</figcaption>
</figure>

* **The board** is a 2.0A, as in this book. Leave it so, unless you have an older board (Appendix L).
* **A Vera X card in slot 0** adds the video card, with its screen, its sound chips and its own SD card.
* **The Vera X's keyboard and mouse** adds the card's input controller, so the screen takes keys and the mouse.
  The `kdev` driver reads them, between its other jobs.
* **The clock chip** fits the time chip, which keeps the date and time. The emulator sets it from your PC's clock.
* **RAM modules** chooses how many RAM modules are plugged in, from 1 to 15. It starts at three. A real Hydra's
  memory card in memory slot 0 has three, and each card in the other memory slots has four more.
* **The YM2151's speakers wired the right way round** imitates a board that wires the YM2151's left to the left
  speaker. The Hydra's board crosses them (section 17.1). With this box ticked, turn the sound driver's `fmswap` off.
* **SD cards**: **SD card 0** appears to the Hydra as `/sd/0`. Each button does one job:
  * **New** puts in a new, empty card, of the size you pick.
  * **Samples** puts back HydraOS's sample card, with its programs, songs, pages and examples.
  * **Load…** loads a card image file from your PC.
  * **Save card** saves the card as an image file.
  * **Remove** takes the card out.

The Vera X's own card slot has the same buttons, except for **Samples**. It appears as `/sd/v`.

Changes take effect when the Hydra is switched on again. Press **Power cycle with these**.

> **NOTE:** The web emulator keeps your SD cards inside your browser, so your files are still there the next time
> you open the page on the same computer. Use **Save card** to keep a copy somewhere else, or to move your files to
> another computer or to a real Hydra.

## 2.2 What the emulator can and can't do

The emulator imitates the Hydra very closely. It copies the processor, every chip on the board, the serial port,
the sound chip, the Vera X and the SD cards. It even copies the exact time each instruction takes. Programs can't
tell the difference.

A few things are different from a real board:

* The emulator's "serial cable" never drops a character, and its SD cards never wear out.
* In **As fast as it goes** mode the Hydra's clock runs faster than real time, so music and other timed things
  play too fast. Use **Real time** for sound.
* The time chip has your computer's date and time each time the emulator starts, whatever you set it to before.
* The web emulator's `/pc` is always empty, because there's no PC tool behind it to share your PC's files. The
  terminal emulator has one (section 2.5), and so does a real Hydra (Chapter 6). For the same reason, the web
  emulator can't fetch the grid's pages from other computers (section 28.8). The Hydra still asks for a PC tool now and
  then. The page leaves those requests out of the serial console, where they'd look like stray characters.

## 2.3 Getting the Hydra's files

You need two things on your PC to run the emulator in a terminal window, to make your own copy of the web emulator,
or to build HydraOS yourself:

1. **Node.js**, a free program that runs JavaScript programs outside a web browser. Download the "LTS" version from
   **nodejs.org** and install it. On a school computer, ask your teacher. You may have it already.

2. **The Hydra-16's files**: HydraOS, its emulator, the board's design files and this book. They are kept on
   GitHub at **github.com/danstruthers/hydra-16**. Use the green **Code** button and **Download ZIP**, then unzip
   the file. Or, if you have **git**, copy the whole project with:

```text
git clone https://github.com/danstruthers/hydra-16.git
```

The project's folder holds these folders:

| Folder | What's in it |
|---|---|
| `base` | The kernel, which is the heart of HydraOS, and the core of the emulator |
| `hydra-os` | The rest of HydraOS: its drivers, shells, languages and tools, its ROM images, and its emulator |
| `board` | The Hydra-16's circuit board design, for the KiCad design program |
| `manual` | This book, the Student Companion, the Team Build Log, the Educator's Course Guide and the Technical Reference |
| `docs` | The design documents: the architecture, every driver's files and commands, the expansion cards, the quirks |
| `old` | The first HydraOS, kept for the record. Nothing in this book needs it |

Everything you need to *run* the emulator is already there, including the ROM images in `hydra-os/bin`. You do not
need to build anything.

The web emulator is there too, ready made: `hydra-os/bin/hydra-16.html`. Building HydraOS (section 2.7) makes it
again, from the new ROM images. To make only the page, open a terminal window and go to the project's folder. On
Windows the terminal is *Command Prompt* or *PowerShell*, and on a Mac or Linux it's *Terminal*. Then type:

```text
node hydra-os/sim/web.js
```

That writes the page to `hydra-os/bin/hydra-16.html`. Copy it anywhere you like. To try it straight away, type
`node hydra-os/sim/web.js --serve`. That serves the page on your PC, at **http://localhost:8017**.

## 2.4 The emulator in a terminal window

The terminal emulator runs the Hydra with your PC's terminal window as its serial console. It also has extra tools
for exploring. There's a monitor that stops the processor and looks at its memory, and there are switches for every
piece of hardware. In a terminal window, in the project's folder, type:

```text
node hydra-os/sim/run.js -i
```

The `-i` means *interactive*. Your terminal becomes the Hydra's serial console, running in real time. After the
start-up messages you'll see the `0:/>` prompt, just as in the browser.

### The emulator's keys

While the Hydra is running, <kbd>CTRL</kbd>-<kbd>A</kbd> is the emulator's own key. Press it, let go, then press
one of these:

| Keys | What they do |
|---|---|
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>X</kbd> | Quit the emulator |
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>R</kbd> | Press the Hydra's reset button |
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>S</kbd> | Show the status: each task and what it's doing |
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>B</kbd> | Stop the processor and open the **monitor** (below) |
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>V</kbd> | Show the Vera X's screen as text |
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>P</kbd> | Save the Vera X's screen as a picture, in a PNG file |
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>H</kbd> | Show this list |
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>CTRL</kbd>-<kbd>A</kbd> | Send a <kbd>CTRL</kbd>-<kbd>A</kbd> to the Hydra |

### Choosing the hardware

You choose the Hydra's hardware by adding **options** after `-i`. For example, this command starts a Hydra with a
Vera X card and its keyboard and mouse, and shows the Vera X's screen in your web browser:

```text
node hydra-os/sim/run.js -i --vera --smc --view
```

Open **http://localhost:8016** in your browser to see the screen, and click on it to use its keyboard and mouse. Your
terminal is still the serial console: press <kbd>RETURN</kbd> there for a shell in it too.
The most useful options are:

| Option | What it does |
|---|---|
| `--vera` | Plugs a Vera X card into slot 0 |
| `--smc` | Adds the Vera X's keyboard and mouse |
| `--view` | Shows the Vera X's screen in a web browser, at http://localhost:8016 |
| `--sound` | Plays the Hydra's sound through a web browser page |
| `--modules N` | Fits N RAM modules, from 1 to 15. The emulator fits 3 unless you say, as on one memory card |
| `--rtc unset` | Starts with the time chip not set yet, as on a new board |
| `--sd FILE` | Puts an SD card image file in the next SD reader |
| `--pc-dir FOLDER` | Lets the Hydra see a folder on your PC, or an SD card image file, as `/pc` (section 2.5) |
| `--grid` | Lets the Hydra fetch the grid's pages from other computers, through your PC (section 28.8) |
| `--speed N` | Runs N times faster than real time. 0 runs as fast as possible |

Appendix H lists every option the emulator has.

### The monitor

<kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>B</kbd> stops the Hydra's processor and opens the **monitor**, the
emulator's own little command line. The monitor lets you see exactly what the processor is doing, one instruction at
a time. Its commands are:

| Command | What it does |
|---|---|
| `c` | Continue: start the processor again |
| `n` *N* | Run the next *N* instructions, showing each one. Leave out *N* to run one. Of more than 32, it shows only the last four |
| `r` | Show the processor's registers |
| `t` | Show the tasks |
| `m` *ADDR* *N* *T* | Show *N* bytes of memory at address *ADDR*, as task *T* sees it. Leave out *N* to show 64 |
| `b` *SPEC* | Stop when the processor reaches an address. With no *SPEC*, list the stops |
| `d` *N* | Delete stop number *N* |
| `w` *ADDR* | Stop when anything writes to address *ADDR* |
| `x` | Quit the emulator |

Nothing in this book needs the monitor. Part Five uses the Hydra's own debugger, `db`, which works on a real Hydra
too. But it's fun to peek inside. Stop the Hydra while it's waiting at the prompt, type `r` to see the registers,
and type `c` to carry on.

### Running without a terminal

The emulator can also run by itself, type a few things, and print what happened. Leave out `-i`, and give it the
keys to type with `--input`:

```text
node hydra-os/sim/run.js --input "\w\w\w2 3 + .\r" --cycles 40000000
```

Each `\w` waits four million clock beats, which is a little over half a second. The three at the start give HydraOS
time to start, because keys that arrive before its console is running are lost. `\r` stands for the
<kbd>RETURN</kbd> key. `--cycles` says how long to run: 40 million clock beats is between 5 and 6 seconds of the
Hydra's time. At the end, the emulator prints everything the Hydra printed, followed by a report on its tasks. This
is how HydraOS's own tests check that everything works.

## 2.5 Sharing files with your PC

When you start the terminal emulator with `--pc-dir`, the Hydra can see a folder on your PC as its own folder
`/pc`:

```text
node hydra-os/sim/run.js -i --pc-dir C:\Users\you\hydra-files
```

On the Hydra, `ls /pc` lists the files in that folder. You can read them, run them, copy files into the folder and
change them. It's the easiest way to move programs between the Hydra and your PC. Write a program in your favourite
PC editor, save it in the folder, and run it on the Hydra. Add `--pc-read-only` if you want the Hydra to read the
folder but not change it.

`--pc-dir` also takes an SD card image file (section 2.6) in place of a folder. Then `/pc` is the card in that
image, and what the Hydra writes there goes into the image.

A real Hydra can do the same through its serial cable, with the PC tool. Chapter 6 shows you how.

## 2.6 SD card images

The Hydra keeps files on SD cards. The emulator's SD cards are **image files** on your PC. An image is a single
file that holds everything that would be on a card, block by block.

When you start the terminal emulator without any `--sd` option, it uses HydraOS's own sample card,
`hydra-os/bin/sdcard.img`. Beside it there are three cards for classes, `sdcard-hybasic.img`, `sdcard-hylang.img` and `sdcard-hyforth.img`.
Each starts in its class's language, and has no games on it. The emulator keeps any changes you make only in memory, so the sample card itself never changes.
For a card of your own that keeps its changes, make an image with the `hydrafs.js` tool and give it to the emulator:

```text
node base/tools/hydrafs.js mkfs mycard.img 32 MYCARD
node hydra-os/sim/run.js -i --sd mycard.img
```

The first command makes a new, empty 32 MB card called MYCARD. The Hydra sees it as `/sd/0`, and everything you
save there stays in `mycard.img`.

`hydrafs.js` can also copy files in and out of an image, list it, and check it:

| Command | What it does |
|---|---|
| `mkfs IMAGE MB [LABEL]` | Makes a new, empty card image of MB megabytes |
| `info IMAGE` | Shows the card's label, size and free space |
| `ls IMAGE [-l] [PATH]` | Lists a folder on the card |
| `put IMAGE FILE PATH` | Copies a file from your PC onto the card |
| `get IMAGE PATH FILE` | Copies a file from the card to your PC |
| `mkdir IMAGE PATH` | Makes a folder on the card |
| `rm IMAGE PATH` | Removes a file, or an empty folder |
| `import IMAGE FOLDER [PATH]` | Copies a whole folder from your PC onto the card |
| `check IMAGE` | Checks the card for errors |

To put an image onto a real SD card for a real Hydra, use `base/tools/sdwrite.js`, or any "disk imager"
program. First, `node base/tools/sdwrite.js --list` lists your PC's disks, so you can find the card. Then
`node base/tools/sdwrite.js IMAGE DISK` writes the image. Before it writes anything, it checks that the disk
really is a removable card, and asks you to confirm.

> **CAUTION:** Writing an image to a disk erases everything that was on the disk. Make very sure you choose the SD
> card, not your PC's own disk! `sdwrite.js` refuses to write to the disk your PC starts from, but take care anyway.

## 2.7 Building HydraOS yourself

You never *need* to build HydraOS, because the ROM images come ready-made. But to change HydraOS itself, or to build
programs in C, you'll need the **cc65** compiler and assembler.

On Windows, cc65 is already in the project, in `base/tools/cc65/win64_hydra`, with four fixes the Hydra needs. There's
nothing to install. On Linux or a Mac, build cc65 from its source with those fixes, and set `CC65_HOME` to its
folder. `base/tools/cc65/README.md` shows how. Then, in the project's folder, type:

```text
node hydra-os/build.js
```

In about twenty seconds, it builds the kernel and every driver, shell, language and tool. Then it writes new ROM
images to `hydra-os/bin`:

* `bios_rockwell.bin` and `bios_wdc.bin` are for the kernel ROM. There's one for each kind of serial chip a Hydra
  can have (section 4.4). The two `bios18` files are for older boards (Appendix L).
* `prom0.bin`, `prom1.bin` and `prom2.bin` are for the paged ROM chips.
* `gamerom.bin` is for the game ROM chip, the paged ROM chip that holds the game's code.

It makes the sample SD card again too, `sdcard.img`.

The emulator uses the new images the next time you start it. Chapter 4 shows you how to put them into a real
Hydra's ROM chips. The card goes with the ROMs, so write the new one to a real Hydra's SD card as well (section
2.6).

Now that you can run a Hydra, you can try everything in Parts Two to Five of this book. If you're building a real
Hydra, read on. Chapter 3 gets you ready to solder.
