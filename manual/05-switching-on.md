# Chapter 5. Switching On

Your Hydra is built. In this chapter you'll connect it to a PC, switch it on, watch it start, and check that it's
all there. If something doesn't work, the last part of the chapter will help you find out why.

> **IN THIS CHAPTER:** You'll connect the Hydra to a PC, set up a terminal program, and switch on. You'll read the
> start-up messages, and find the fault if there is one. **You need:** a built Hydra (Chapter 4), a PC, and a USB
> to RS-232 adapter. If you're using the emulator, skip to Chapter 6.

## 5.1 Talking to the Hydra

The Hydra doesn't need a screen and keyboard of its own. It talks to you through its **serial port**, J3. A serial
port sends and receives letters one *bit* at a time, down a cable, to a PC. On the PC, a **terminal program** shows
what the Hydra sends, and sends the Hydra what you type. The PC becomes the Hydra's screen and keyboard.

With a Vera X card in slot 0, the Hydra can have a screen and a keyboard of its own too. Chapter 16 shows how.

<figure>
<img src="figures/serial.svg" alt="The Hydra's serial socket J3, a USB to RS-232 adapter, and a PC">
<figcaption>Figure 5-1. Connecting the Hydra to a PC.</figcaption>
</figure>

**The cable.** Modern PCs don't have serial ports any more, so you need a **USB to RS-232 adapter**. That's a cable
with a USB plug at one end and a 9-pin serial plug at the other. Its 9-pin plug has pins, which makes it *male*, and
it pushes straight into the Hydra's J3 socket. Tighten its two screws, gently.

> **CAUTION:** Be sure the adapter says **RS-232**. Some adapters, often sold for robot kits and small computer
> boards, are "TTL" or "3.3 V" serial adapters. They have loose wires or a row of pins instead of a 9-pin plug. They
> use different voltages, and won't work with the Hydra's serial port.

If the adapter's cable doesn't reach, you can put a serial **extension cable** between them. It must be a
"straight-through" cable, with pins at one end and holes at the other. Don't use a **null-modem** cable. It swaps
the wires over, and then the Hydra and the PC won't hear each other.

**Finding the port.** When you plug the adapter into the PC, the PC gives it a name:

| On | The port is called | Where to find it |
|---|---|---|
| Windows | `COM3`, `COM4`, ... | *Device Manager*, under *Ports (COM & LPT)* |
| macOS | `/dev/tty.usbserial-...` | type `ls /dev/tty.*` in the Terminal app |
| Linux | `/dev/ttyUSB0` | type `ls /dev/ttyUSB*` in a terminal |

## 5.2 A terminal program

You can use the Hydra's own **PC tool**, or almost any terminal program.

### The Hydra PC tool

The PC tool comes with HydraOS. It's a terminal, and it does two more things. It lets the Hydra use a folder on
your PC as if it were one of its own disks, called `/pc` (Chapter 9). And it fetches pages from other computers for
the Hydra, at `/grid` (Chapter 26). It needs Node.js, which you installed in
Chapter 2. The first time, install the part it uses to talk to serial ports:

```text
cd hydra-16/hydra-os/pc
npm install
```

Then, to see the PC's serial ports, type:

```text
node hydrapc.js --list
```

To start the PC tool, give it the port and a folder on your PC for the Hydra to use:

```text
node hydrapc.js COM3 C:\hydra-files
```

You can give it an SD card **image file** (section 2.6) in place of the folder:

```text
node hydrapc.js COM3 C:\hydra-files\mycard.img
```

Then `/pc` is that card. The Hydra sees the files in the image, and what it writes there goes into the image. This
lets a real Hydra look at a card's image, or fill one, without a card reader on the PC. It's also a way to keep a
set of work in one file. The image is complete on your PC whenever the Hydra isn't writing to it, so you can copy
it, or write it to a real card (Appendix H). Don't open the same image in an emulator at the same time.

Everything you type now goes to the Hydra. The PC tool's own keys start with <kbd>CTRL</kbd>-<kbd>A</kbd>:

| Keys | What they do |
|---|---|
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>X</kbd> | Quit the PC tool |
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>L</kbd> | Turn the log on or off. The log lists the Hydra's file requests |
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>S</kbd> | Show the counts so far. They count the Hydra's requests, and any that came damaged, stopped part-way or had to be answered again. A bad cable shows up here. With `--9p`, they count 9P's requests too |
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>CTRL</kbd>-<kbd>A</kbd> | Send a <kbd>CTRL</kbd>-<kbd>A</kbd> to the Hydra |

It can also take these options, after the folder:

| Option | What it does |
|---|---|
| `--read-only` | The Hydra can read the files in the folder or the image, but not change them |
| `--drives` | Use all your PC's drives instead of a folder. Each one is at `/pc` under its letter (`/pc/c`, `/pc/d`, and so on). Add `--read-only` too, unless you want the Hydra to be able to change any file on your PC |
| `--baud N` | Sets the serial port's speed. It's 9600 unless you say |
| `--log` | Starts with the log on. The log lists what the Hydra asks for, and any frame that came damaged |
| `--no-size` | Doesn't tell the Hydra the size of the window |
| `--win32-input` | For Windows Terminal. It lets keys like <kbd>CTRL</kbd>-<kbd>TAB</kbd> reach the Hydra |
| `--9p PORT` | Lets your PC use the Hydra's files too, through this network port (section 9.10) |
| `--no-grid` | Doesn't fetch other computers' pages for the Hydra (section 26.8) |

You can leave the folder out. Then the Hydra has no `/pc`, but it still has the grid (section 26.8).

### Other terminal programs

Any terminal program that can use a serial port works too. On Windows you could use **PuTTY** or **Tera Term**, and
on macOS and Linux, `screen` or `minicom`. Set it up like this:

| Setting | Set it to |
|---|---|
| Speed (baud) | **9600** |
| Data bits | 8 |
| Parity | None |
| Stop bits | 1 |
| Flow control | **XON/XOFF** |
| Terminal type | VT100 or xterm |

The first four are often written **9600 8N1**. In PuTTY, choose *Serial* as the connection type, and type the port's
name (like `COM3`) and the speed. Then set *Connection → Serial → Flow control* to *XON/XOFF*. On macOS or Linux,
`screen /dev/ttyUSB0 9600,ixon` starts `screen` on the port. To leave it, press <kbd>CTRL</kbd>-<kbd>A</kbd>, then
<kbd>K</kbd>, then <kbd>Y</kbd>.

> **HOW IT WORKS:** **Flow control** is how the Hydra says "wait!" when keys come faster than it can take them.
> That happens when you paste a page of text. The Hydra sends one byte, called **XOFF**, to ask the terminal to
> stop, and another, **XON**, when it's ready for more. A terminal set to *XON/XOFF* obeys them, and nothing you
> paste is lost. With flow control set to *None* everything else still works, but a long paste may lose its end
> (section 13.6). The PC tool obeys XON and XOFF without being told.

> **HOW IT WORKS:** The Hydra's serial chip sends only while its *CTS* ("clear to send") line is on. That line
> comes from the PC's *RTS* ("request to send"). The PC tool and most terminal programs turn RTS on as they open the
> port. If yours doesn't, move the jumper on J4 to pins 2 and 3, which turns CTS on for good. (On a 1.8D board,
> the jumper is J30. A 1.8C board has none: use a cable that has the wire for pin 7, and a program that turns RTS on.)

## 5.3 Switching on

Start the terminal program first, and then switch on the Hydra. The power light comes on, and in about a second
the Hydra starts to talk. This is a Hydra with no Vera X. If yours has one, the terminal shows less, and that isn't a
fault: "With a Vera X", below, has both of its screens.

<!-- session --boot --no-vera --no-rtc
-->

```session
Hydra-16: kernel ABI 2
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000 20:0/00/0000
POST ok
RAM modules: 03
task F: storage
task E: kdev
task 1: init
HydraOS 2.0 for the Hydra-16
init: up in task 01
T ST FL PA CPU    NAME
0 01 00 FF 00004D kernel
1 01 00 FF 000012 init
C 08 01 FF 00001A cons
D 04 01 FF 000003 snd
E 06 01 FF 00000F kdev
F 04 01 FF 000069 storage
hello, from init
init: hello ended: code $07 (bye)
HyForth (Forth 2012), bye to end
/>
```

Congratulations: you've built a computer! Here's what the messages mean. Chapter 7 tells the whole story.

| Message | What it means |
|---|---|
| `Hydra-16: kernel ABI 2` | The **kernel**, the heart of HydraOS, has started. |
| `POST ...` and `RAM ...` | The **power-on self test** has checked the Hydra's memory. A `0` everywhere means all is well... |
| `POST ok` | ...and so does this. |
| `RAM modules: 03` | It found three RAM modules, on the memory card in memory slot 0. Each card in memory slots 1 to 3 adds four more. |
| `task F: storage`, `task E: kdev` | The first two **drivers** have started. These are the programs that look after the Hydra's devices. init starts the others in a moment, and they're in the table below. |
| `task 1: init` | The first program, **init**, has started. It sets up the system, and starts the other drivers. |
| `HydraOS 2.0 for the Hydra-16` | HydraOS is running. |
| The table and `hello, from init` | A little program called **hello** says hello, and shows the tasks running. |
| `init: hello ended: code $07 (bye)` | hello has finished, as it should. It always ends with the code 7 and the word `bye`, so init can tell that a program ran from start to end. |
| `HyForth (Forth 2012), bye to end` | **HyForth**, the shell, has started, ready for your commands. |
| `/>` | The **prompt**. The Hydra is waiting for you to type. |

> **NOTE:** The numbers in the `CPU` column may be a little different on your Hydra. They count how much work each
> task has done so far.

### With a Vera X

A Vera X's own screen is the main console. If the Vera X has its keyboard, the terminal shows only the first few
messages, and then waits for you:

<!-- session --boot --vera --smc
!end press Enter for a shell
-->

```session
Hydra-16: kernel ABI 2
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000 20:0/00/0000
POST ok
RAM modules: 03
task F: storage
task E: kdev
task 1: init
press Enter for a shell
```

The Vera X's screen shows those messages too, and then the rest:

```text
HydraOS 2.0 for the Hydra-16
init: up in task 01
T ST FL PA CPU    NAME
0 01 00 FF 000050 kernel
1 01 00 FF 000015 init
A 06 01 FF 00002E cons
B 08 01 FF 00000E cons
C 04 01 FF 000014 vid
D 04 01 FF 000002 snd
E 06 03 FF 00000E kdev
F 04 01 FF 00006F storage
hello, from init
init: hello ended: code $07 (bye)
HyForth (Forth 2012), bye to end
/>
```

There are two more drivers: `vid`, for the screen, and a second `cons`, because the Hydra now has two consoles. Press
<kbd>RETURN</kbd> at the terminal, and you have a prompt there as well. If the Vera X has no keyboard, the terminal
shows its prompt without waiting (section 16.2).

## 5.4 Is it all there?

Type `date` and press <kbd>RETURN</kbd>. If the Hydra answers, its keyboard side works too:

<!-- session --no-vera --no-rtc
-->

```session
/> date
2000-01-01 00:00:03
```

The Hydra keeps the time, but it doesn't know the date until you tell it. So its clock starts at midnight on
January 1, 2000. Chapter 11 shows how to set it. Once it's set, the time chip (section 4.5) keeps the date and time
on its battery, even while the Hydra is switched off. A 1.8D board has no time chip, so there the clock starts at
midnight on January 1, 2000 each time you switch on.

Now ask it how much memory it found. `free` shows the memory each task can have, and the memory they share. This
Hydra has three RAM modules, on its memory card:

```session
/> free
ram     384 KB a task (3 modules)
shared  1024 KB, 512 KB in segments (1), 512 KB free
```

Each RAM module gives every task 128 KB. A second memory card makes seven modules, and then `free` shows
`896 KB a task (7 modules)`. If the number of modules is less than the number on your cards, see section 5.7.

> **NOTE:** The board has 2 MB of shared RAM, but `free` shows 1024 KB. That's the half that HydraOS hands out to
> programs, in pieces called *segments*. A segment is a stretch of the shared RAM that one program, or several
> together, can use (section 17.9 has more). One segment is in use already, for the 512 KB RAM disk `/sram`.
> HydraOS 2.0 keeps the other half of the shared RAM in reserve.

Your Hydra works. **Chapter 6, First Steps**, is where you learn to use it, so turn there now. The rest of this
chapter is about the serial line's speed, switching off, and what to do when something isn't right.

## 5.5 A faster line

At 9600 baud, the serial port sends about 900 letters a second, so a screenful takes two seconds. It can go more
than ten times faster. Type:

```text
/> echo b115200 >/dev/serctl
```

Then switch your terminal program to 115200 baud too. In the PC tool, quit with <kbd>CTRL</kbd>-<kbd>A</kbd>
<kbd>X</kbd> and start it again with `--baud 115200`. The Hydra always starts at 9600, so you'll need to do this
each time you switch on. Chapter 13 shows the other speeds.

> **HOW IT WORKS:** The serial chip's speeds come from a clock of its own, the oscillator Y2, which beats 1,843,200
> times a second. That number divides exactly into every standard speed, so "9600" is exactly 9,600 bits a second.
>
> On a 1.8D board, the serial chip's clock is 1.79 MHz, and its speeds are about 3% slower than their names. "9600"
> is really 9,322 bits a second. That's close enough for a PC's serial port, which allows for small differences like
> this.

## 5.6 Switching off

You can switch the Hydra off at any time, but first:

* **Save your work, and finish with the files you're changing.** If you're in an editor, save and quit. A program
  writing to an SD card finishes the job as it closes the file.
* **Copy anything you want to keep off the RAM disks**, `/ram` and `/sram` (Chapter 9). They're made of memory, and
  they're empty again each time the Hydra starts.

The **reset button** starts the Hydra again without switching it off. It's the button to press when a program has
gone wrong and won't stop. A reset empties the RAM disks too.

## 5.7 When something goes wrong

Don't worry if your Hydra doesn't work the first time. Most home-built computers don't! Finding out why is part of
the fun, and you'll learn a lot about how the Hydra works. **Always switch off before you touch the board.**

### Nothing appears in the terminal

1. Is the **power light** on? If not, check the power supply, its plug in J11, and the switch on J10.
2. Is the terminal program using the right **port**, at **9600** baud? Unplug the adapter and plug it in again, and
   check which port appears.
3. Was U6 programmed with the kernel ROM for your serial chip, U3 (section 4.4)? A W65C51N needs `bios_wdc.bin`,
   and an R65C51 needs `bios_rockwell.bin`. A 1.8C or 1.8D board needs `bios18_wdc.bin` or `bios18_rockwell.bin`.
4. Is the cable a straight-through one, not a null-modem cable?
5. Press the **reset button**. The messages should appear again.
6. Try the jumper on **J4** on pins 2 and 3 (section 5.2). On a 1.8D board, that's J30. On a 1.8C board, check that
   J4 has its jumper, and that the cable isn't a three-wire one.
7. Is the memory card in memory slot 0, the right way round and pushed fully down? On a 1.8C or 1.8D board, is there
   exactly one **clock jumper**, on J7?
8. Check the chips the Hydra needs to start: U1 (the processor), U6 (the kernel ROM) and U27 (its pages), U3, U5
   and Y2 (the serial port), Y1 and U29 (the clock) and U43 (the reset chip). Are they in the right sockets, the
   right way round, with no legs bent under? Are Y1 and Y2 each in its own place?
9. Then check the **address decoder** and the chips around the processor. They are U8 to U11, U18 to U21, U44 and
   U47 (Appendix I). These chips work out which chip answers each address, and carry the processor's signals to the
   rest of the board. If one of them is in the wrong socket, or backwards, the ROM or the serial chip may never be
   heard. Many of them look alike. Read the number printed on each, and compare it with the number printed on the
   board beside its socket. Was each GAL (U8, U9, U10, U27, U29 and U47) programmed with its own file, and is it in
   its own place (section 4.4)? A GAL with the wrong file looks just like the right one.
10. Check the joints on the back of the board around those chips, and around J3.

### Letters appear, but they're nonsense

The terminal's speed doesn't match the Hydra's. Set it to 9600 baud, 8N1, and press reset. If that doesn't help,
check Y2, the serial chip's oscillator. It must be the one marked 1.8432MHz, and the right way round. On a 1.8D
board, check the clock jumper. On J5 or J6 the Hydra runs slower, and so does its serial port.

### POST finds faults

When the power-on self test finds a fault, it says so instead of `POST ok`:

```text
POST found faults: shared RAM
```

The Hydra goes on starting if it can, and leaves any bad memory unused. But you should still find the fault. The
numbers on the `POST` and `RAM` lines point to it. Each one that isn't `0` is a fault. Chapter 7 explains them all.

| Part of the line | It tests | If it isn't 0, check |
|---|---|---|
| `ZP` `ST` `OS` `HI` | Keeping the tasks' memory apart | U7 (the task RAM), U21, and U12 (the task register) |
| `SH:X` (not `S`) | Sharing memory between tasks | The memory card in memory slot 0 (its first chip is the shared RAM), and U25 |
| `W` | The kernel ROM's pages | U6, U27 and U15 (the W register) |
| `U` | The U register's lines to the shared RAM | U13 (the U register), U25, and memory slot 0's joints |
| `F0:` `F4:` `F8:` `FC:` | Each quarter of the shared RAM | The memory card in memory slot 0, and memory slot 0's joints |
| `00:` `10:` ... | Each RAM module | The memory card that holds it (modules 0 to 2 are on the card in memory slot 0, 3 to 6 on memory slot 1's, and so on), and its slot's joints |

The memory card's chips are soldered on by machine, so a fault in a card is rare. First take the card out, check
that its gold contacts are clean, and push it in again, fully down. If you have a second card, try it in memory
slot 0. (On a 1.8D board, the shared RAM is the four chips U25, U27, U28 and U29, and the RAM modules are on its
memory daughter cards.)

### `RAM modules: 00`

The Hydra didn't find any RAM modules. Is there a card in memory slot 0, the right way round, and pushed all the way
down? (Without it there's no shared RAM either, and the POST line's `SH` and `F0:` ... show faults too.) On a 1.8D
board: is the card pushed all the way into J1 and J2? Is there a jumper on its J3? Are its RAM chips in their
sockets the right way round?

### The hardware test

HydraOS has a **hardware test** that checks each part of the Hydra in turn. There are two ways to start it:

* Hold down the <kbd>T</kbd> key in the terminal program, and press and let go of the reset button. Keep holding
  <kbd>T</kbd> until the test's menu appears. This works even if HydraOS can't start.
* Or type `hwtest` at the prompt in the terminal program. Don't type it at a Vera X's own keyboard. The test's menu
  comes only to the terminal, so the Vera X's screen would seem to have stopped.

The test shows a menu. Press <kbd>A</kbd> to run all its quick tests:

<!-- session-script --no-vera --no-rtc --cycles 1500
hwtest
!quiet
!raw A
!wait 600
!end hwtest: all passed
-->

```session
/> hwtest
hwtest: the system starts again, into the hardware test

Hydra-16: kernel ABI 2
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000 20:0/00/0000
POST ok


Hydra-16 hardware test
It overwrites all of memory, and ends with a reset (R).
A  all tests (quick)   F  all, full memory   L  all, until a key   R  reset
1  CPU                   2  T U V W registers      3  shared RAM
4  RAM bank registers    5  task RAM               6  RAM modules
7  BIOS ROM              8  paged ROM              I  interrupts
V  VIA                   Y  sound chip (YM2151)    K  CPU clock
S  serial port (ACIA)    P  SPI devices            C  I2C bus
X  slot cards            H  hold a task (probe)    M  probe a RAM module
> A
CPU ................ ok
T U V W registers .. ok
shared RAM ......... ok
RAM bank registers . ok
task RAM ........... ok
RAM modules ........ 0 1 2 ok
BIOS ROM ........... 128 pages ok
paged ROM .......... ok
interrupts .........   ok
VIA ................ ok
sound chip (YM2151) . ok
CPU clock .......... 7.16 MHz, slow 3.58, slot 0 7.16 ok
serial port (ACIA) .    9600 baud ok
SPI devices ........ SD cards 0 ok
I2C bus ............ devices 6F (time chip stopped) ok
slot cards ......... all empty ok
hwtest: all passed
```

The `BIOS ROM` line shows how many pages its chip has. The `CPU clock` line shows the processor's two speeds, and
expansion slot 0's. The `I2C bus` line finds the time chip, U22. There, `stopped` means its clock hasn't been set
yet, and that isn't a fault. On a 1.8D board, the `CPU clock` line shows 3.58 MHz alone, and there's no time chip to
find.

With a Vera X and its keyboard, two lines are different, and they're right too. The `I2C bus` line finds the keyboard's
chip as well, at 42. The `slot cards` line says `cards at 0A 0B`. Once you've set the clock, `stopped` becomes `running`.

A test that fails says what it found, and that tells you where to look. To leave the hardware test, press
<kbd>R</kbd>, and the Hydra starts again. The test uses all of the Hydra's memory, so anything in memory is lost.

> **TIP:** If you get stuck, take a break. Then check the board again, slowly, with a magnifier, one joint at a
> time. A fresh pair of eyes, a friend's or your teacher's, often spots in a minute what you've looked past for an
> hour.
