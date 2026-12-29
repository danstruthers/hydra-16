# Chapter 4. Programming the Chips

Some of the chips in the kit arrive knowing nothing. They're blank, and the Hydra can't start until somebody has
filled them. That somebody is you. In this chapter you'll put HydraOS into its ROM chips, and wire up thousands of tiny
switches inside the chips that hold the board together.

> **IN THIS CHAPTER:** You'll find out what's in a ROM image, program and check the ROM chips and the GALs, look
> inside one GAL to see how it thinks, and program the chip that will look after the keyboard. **You need:** the blank
> chips, a chip programmer with a PLCC-32 adapter, the Hydra's files on a PC (section 2.3), sticky labels, a fine pen,
> and an anti-static wrist strap. Allow about two hours.

You don't need a circuit board for any of this. So a team can do it while somebody else is soldering, or on a day when
the bench is busy.

## 4.1 Eleven blank chips

These are the chips that you program:

| Chips | How many | What kind | What you put in |
|---|---|---|---|
| U6 | 1 | Flash ROM, square | The **kernel**, the heart of HydraOS |
| U31, U32, U34 | 3 | Flash ROM | The rest of HydraOS: its drivers, its shells and its languages |
| U8, U9, U10, U27, U29, U47 | 6 | GAL | The logic that joins the board's chips together |
| U3 on the Vera X's carrier card | 1 | Microcontroller | The program that reads the keyboard and the mouse |

There's one more that you can leave until you want it. **U36** is the **game ROM chip**. It holds the code of the game
on HydraOS's SD card, and nothing else uses it.

They're three quite different things:

* A **flash ROM** holds bytes. The processor reads them, and they stay there when the power is off. You can erase
  the whole chip and program it again, many thousands of times.
* A **GAL** holds no bytes at all. It's full of logic gates that aren't joined to anything, and programming it joins
  them up. It becomes the circuit that you ask for.
* A **microcontroller** is a whole small computer in one chip, with its own processor, its own memory and its own
  program.

> **NOTE:** There are two chips called U3: one on the main board and one on the carrier card. Each board numbers its
> parts from 1. The main board's U3 is the serial chip, and it needs no programming.

## 4.2 What's in a ROM image

The files for the ROM chips are in the folder `hydra-os/bin`. A file like that is called a **ROM image**. It's a copy
of every byte that will be in the chip, in order, from the first to the last. It has no headings and nothing to say
what it is. Only its name tells you.

Every one of the ROM chips is an **SST39SF040**. It holds 512K, which is 524,288 bytes, and each of the images is
exactly that long. Programmers write numbers in hex (section 1.6). There, 524,288 is **80000**, so the first byte's
place in the chip is **00000** and the last one's is **7FFFF**.

Load `bios_wdc.bin` into the programmer's software, and you'll see it as rows of bytes in hex. The first row starts
like this:

```text
00000:  78 D8 A9 01 8D F3 FF ...
```

Each pair of hex digits is one byte. This isn't text, and it isn't a picture. It's a program, and **78** is its first
instruction. When you switch the Hydra on, that's the first thing its processor does.

How does the processor know where to start? It always reads two bytes at the addresses $FFFC and $FFFD, and goes to the
address that they hold. The board shows the first 4K of U6 at the addresses $F000 to $FFFF. So $FFFC is byte
**00FFC** of the chip. Go to that row in the software, and look:

```text
00FFC:  00 F0
```

The processor keeps the low half of an address first. So those two bytes mean **$F000**: the very first byte of the
chip, the 78 that you've just seen.

> **TRY THIS:** Scroll to the end of `bios_wdc.bin`. Nearly everything there is **FF**. The kernel fills only the
> start of its chip, and FF is what a blank byte looks like. An erased flash chip is FF from one end to the other.

## 4.3 The programmer

A **chip programmer** is a small box that plugs into a PC's USB port. It has a socket with a lever, which holds a
chip while the box writes to it. The PC runs the programmer's own software.

Yours must support three kinds of chip: the **SST39SF040**, the **ATF22V10C**, and the **ATtiny861**. The XGecu **T48**
and **TL866II Plus** do. You also need its **PLCC-32 adapter**, a small board that lets the square chip fit the same
socket.

The XGecu programmers' own software is made for Windows. For Linux and for Macs there's a free program called
**minipro**. It works from typed commands, and `minipro -L 39SF040` lists the names it knows for that chip. This
chapter describes what to do in words that suit either one. Your software's buttons may have slightly different names.

<figure>
<img src="figures/chip-pin1.svg" alt="A DIP chip with its notch, dot and label; a square PLCC chip with its cut corner; the programmer's socket with its lever">
<figcaption>Figure 4-1. Finding pin 1, and the programmer's socket.</figcaption>
</figure>

**Putting a chip in:**

1. Put on your wrist strap.
2. Lift the lever. The socket opens, and lets go of whatever is in it.
3. Drop the chip in. **The software shows a picture of where it goes,** at which end of the socket, and which way
   round. Different programmers want it at different ends, so look at the picture every time. The chip should fall into
   place. Never push it.
4. Lower the lever. It should move easily.

**The square chip,** for U6, goes in the adapter, and the adapter goes in the socket. Match the chip's cut corner with
the adapter's, and press the chip in evenly with your thumb. To get it out, use a PLCC extraction tool. Its two hooks
go into the slots at the socket's corners. A screwdriver breaks the socket.

> **CAUTION:** Only ever program a chip in the programmer. Never connect the programmer to a chip that's in the Hydra.

**Working in pairs.** Two people is the right number for this. One is at the PC. The other handles the chips, reads the
chip's name and the file's name aloud, and writes the label. Swap over at every chip, so that both of you program each
kind.

## 4.4 Programming the ROM chips

### Which file goes in which chip

| File | Chip type | Goes in | What it holds |
|---|---|---|---|
| `bios_wdc.bin` | SST39SF040 (512K, PLCC-32) | **U6** | The kernel (but see the CAUTION below) |
| `prom0.bin` | SST39SF040 (512K, DIP-32) | **U31** | The paged ROM, part 1 |
| `prom1.bin` | SST39SF040 (512K, DIP-32) | **U32** | The paged ROM, part 2 |
| `prom2.bin` | SST39SF040 (512K, DIP-32) | **U34** | The paged ROM, part 3 |
| `gamerom.bin` | SST39SF040 (512K, DIP-32) | **U36** | The game's code, if you want the game |

Look at the last figure of each name. `prom0`, `prom1` and `prom2` go in U**31**, U**32** and U**34**. There's no
pattern to help you there, so read the table every time.

> **CAUTION:** Look at the serial chip, the main board's U3, before you program U6. The kit's is WDC's **W65C51N**.
> That chip has a fault in the way it reports that it's ready to send, and the kernel must work around it.
> `bios_wdc.bin` does. The Hydra was first designed for Rockwell's **R65C51**, which Rockwell stopped making long ago.
> If yours is one of those, program `bios_rockwell.bin` into U6 instead.
>
> Only U6 depends on the serial chip. With the wrong file in it, the Hydra starts, but its serial port sends nothing,
> or sends nonsense. If you change the serial chip later, program U6 again.

> **CAUTION:** Leave the two files whose names start with `bios18` alone. They're for older boards, and a 2.0A board
> won't start with one.

### Programming one, step by step

Do U31 first. It's an ordinary DIP chip, so it's good practice for the square one.

1. **Choose the chip type** in the software: *SST39SF040*. If the software lists it more than once, choose the one
   for your chip's package, DIP32 or PLCC32.
2. **Load the file.** It's a *binary* file, and it goes at address 0. The software now holds a copy of it, called the
   **buffer**.
3. **Look at the buffer.** Is it 80000 bytes long, in hex? Does it have bytes in it that aren't FF? If it's all FF, or
   all 00, the file didn't load.
4. **Put the chip in,** as section 4.3 shows.
5. **Check that it's blank.** The software reads the whole chip, and says whether every byte is FF. A used
   chip isn't blank, and that's no problem, because the next step erases it.
6. **Program it,** with *Erase* and *Verify* turned on. The software erases the chip and writes every byte. Then it
   reads them all back, and compares them with the buffer. It takes a minute or two at most.
7. **Read what the software says.** You want to see that the *verify* passed. If it didn't, see the table below. A chip
   that didn't verify is not programmed, even if nearly every byte was right.
8. **Take it out and label it,** straight away: the file, the place, HydraOS's version, and your initials. For example,
   *prom0 → U31, 2.0, AB*. Stick the label on top of the chip, so that the notch still shows.
9. **Write it in the log.** Then put the chip back in its anti-static foam.

Now do U32 and U34 the same way, then U6 in the adapter.

> **TIP:** The software shows a **checksum**, a number worked out from all the bytes in the buffer. Two buffers with
> the same file in them have the same checksum. So if several teams are programming the same chips, compare yours.

If something goes wrong:

| What the software says | What to look at |
|---|---|
| Wrong chip ID, or no chip | Is the chip at the right end of the socket, the right way round? Is the lever down? Is the type right for what's printed on the chip? Is the square chip pressed fully into its adapter? |
| A bad contact, or a bad pin | Take the chip out. Look for a bent leg, or for something on the legs. Put it back, and lower the lever |
| It isn't blank after an erase | Program it anyway, once. If it fails, the chip is worn out or damaged. Use another |
| Verify failed | Program it again, once. If it fails again at the same address, use another chip. If it fails at a different one, the chip isn't making good contact |
| The file is too big | The chip type is wrong, or the chip is a smaller one (see the TIP below) |

> **TIP:** A smaller chip works in U6 too: an SST39SF010A (128K) or an SST39SF020A (256K), in the same square package.
> The kernel fills only the start of its 512K file. So program as much of the file as the chip holds, from its
> beginning.

## 4.5 Programming the GALs

The six GALs are **ATF22V10C** chips. A GAL's file is called a **fuse map**, and its name ends in `.jed`. It doesn't
hold bytes for the processor. It says which of the chip's 5,892 tiny switches, called **fuses**, to open and which to
close. The fuse maps are in the folder `board/gal`:

| File | Goes in | What it becomes |
|---|---|---|
| `DECA.jed` | **U8** | The address decoder, part 1: which chip answers each address |
| `DECB.jed` | **U9** | The address decoder, part 2: the registers, the kernel ROM and the vector RAM |
| `IRQ.jed` | **U10** | The interrupts' priority encoder: which interrupt is the most urgent |
| `MEM.jed` | **U27** | The kernel ROM's pages, and the memory slots' reads and writes |
| `CLK.jed` | **U29** | The clocks: the processor's, the VIA's and the serial chip's |
| `SPI.jed` | **U47** | The SPI bus's glue, and the processor's read/write line |

Program each one with the same nine steps as a ROM chip, with these differences:

* Choose the chip type **ATF22V10C**. There are others with nearly the same name, such as the ATF22V10C**Q**, so read
  what's printed on the chip.
* Load the `.jed` file. The software shows it as rows of 0s and 1s, not as bytes.
* Turn *Verify* on, and leave any *Security* or *Encrypt* setting **off**. Once that's set, nobody can read the chip
  again to check it.
* **Label it before you do anything else.** All six look exactly alike. There's no way to tell a programmed U8 from a
  programmed U29 by looking, only by reading it back.

> **CAUTION:** U8, U9, U27 and U29 must be the fast kind, marked **ATF22V10C-7**. The "-7" says how quickly the chip
> answers, in billionths of a second. A slower one there can make the memory or the clocks fail. The kit's six are all
> -7s, so any of them can go in any place, as long as it has that place's file. A GAL with the wrong file, or a blank
> one, keeps the Hydra from starting.

## 4.6 Looking inside a GAL

What does a fuse map say? You can read one of these GALs for yourself, because each has a source file beside its fuse
map. U27's is `board/gal/mem.pld`. It's a text file, so open it in any editor. Near the end is this line:

```text
WOE  = PHI2 & RWB & A15 & !A14 & !A13 ;
```

It's an **equation**, but not one about numbers. Everything in it is either 1 or 0:

* `&` means **AND**. The answer is 1 only if everything joined by it is 1.
* `!` means **NOT**. It turns a 1 into a 0, and a 0 into a 1.
* `#`, which you'll see in the other files, means **OR**. The answer is 1 if anything joined by it is 1.

The names are the GAL's inputs, and each is a wire on the board:

* **PHI2** is the processor's clock. It's 1 in the second half of each beat, when bytes move.
* **RWB** is 1 when the processor reads, and 0 when it writes.
* **A15**, **A14** and **A13** are the top three bits of the address that the processor is using.

Now try an address. Suppose the processor reads the byte at **$9ABC**. In binary, the 9 is 1001. So A15 is 1, A14 is 0,
and A13 is 0. Put them in:

| Part | PHI2 | RWB | A15 | !A14 | !A13 | WOE |
|---|---|---|---|---|---|---|
| Its value | 1 | 1 | 1 | NOT 0 = 1 | NOT 0 = 1 | **1** |

<figure>
<img src="figures/gal-woe.svg" alt="Five inputs go into an AND gate, two of them through NOT gates; its output goes through a NOT gate to pin 16">
<figcaption>Figure 4-2. One of U27's equations, as gates. The red numbers are for a read from $9ABC.</figcaption>
</figure>

Everything is 1, so WOE is 1. It goes out through one more NOT, as a 0, on U27's pin 16. That wire goes to the memory
cards, and a 0 on it tells them: *put your byte on the data lines, now*.

Try some other addresses, and you'll find that WOE is 1 for every address that starts with 100 in binary. Those are
$8000 to $9FFF, the **RAM window**, where a task sees one piece of its extra memory at a time. That single line of text
is why the memory cards answer there, and nowhere else.

So that's what programming a GAL does. For this equation, the fuse map closes the switches that join those five inputs
to one AND gate, and leaves the others open.

> **TRY THIS:** The next line of the file is `WWE = PHI2 & !RWB & A15 & !A14 & !A13 ;`. Which one part is different?
> What does WWE tell the memory cards? Then find `RA12 = !A12 & W0 ;`. If the processor uses an address that starts
> with $F, then A12 is 1. What is RA12, whatever W0 is?

> **HOW IT WORKS:** How do we know that the fuse maps are right? The program `board/gal/verify.js` works out what each
> GAL would answer, from its fuse map alone. It tries every possible input, more than 800,000 of them, and compares
> each answer with a second description of the same logic, written another way. Run it with `node board/gal/verify.js`,
> and wait a while. It ends with `all match`.

## 4.7 Programming the keyboard's controller

The last chip isn't for the main board. It's **U3** of the Vera X's carrier card, which you'll build in Chapter 7: an
**ATtiny861**, or an ATtiny861A, with 20 legs. A PS/2 keyboard sends its keys as a stream of quick signals, and
somebody has to be listening every moment. This little computer listens, so that the Hydra's processor doesn't have to.

Its program comes from the Commander X16, a modern 8-bit computer with the same keyboard controller. The people who
look after it call it the **SMC** firmware. (**Firmware** is a program that lives inside a chip.) Get it from
**github.com/X16Community/x16-smc**, on the page called *Releases*. You need release **r48.0.0** or a later one, and
the file in it called `firmware_with_bootloader.hex`.

### Its fuses

As well as the program, this chip has three bytes of settings, which are also called **fuses**. They aren't like a
GAL's fuses, or the fuses F1 to F3 on the main board. They tell the chip how to behave before its program even starts:

| Fuse | Must be | What it settles |
|---|---|---|
| Low | **F1** (the number F1 in hex) | Which clock the chip runs from: its own, at 16 MHz |
| High | **D4** | What it does if its power sags, and that it can be programmed again |
| Extended | **FE** | That its program may change itself, which is how it's updated |

> **CAUTION:** Get somebody else to read the three values on the screen before you press the button. At school, that's
> your teacher. With a wrong low fuse, the chip can be
> left waiting for a clock that the card hasn't got. Then it seems to be dead, and it's hard to bring back.

### In the programmer

1. Choose the chip type *ATtiny861*, or *ATtiny861A* if that's what's printed on it.
2. Load `firmware_with_bootloader.hex`. It's a *HEX* file, not a binary one. A HEX file says where each of its bytes
   goes, so there's no address to choose.
3. Find the software's page for the fuses, or for the *configuration*. Set low, high and extended, as in the table.
   Leave the **lock bits** alone, at FF.
4. Stop. One of you reads the three values aloud from the screen, and somebody else checks them against the table.
5. Put the chip in, and program it: the program *and* the fuses, with *Verify* turned on.
6. **Read the fuses back** from the chip, and write down what the software shows. Some programmers of the TL866 family
   don't set the extended fuse properly, so don't leave this out.
7. Label it: *SMC → card U3, r48*, and your initials.

> **NOTE:** If the extended fuse doesn't read back as FE, the chip isn't spoiled. Section 7.5 shows another way to
> program it, once the carrier card is soldered.

## 4.8 Before you put the chips away

Look at the row of labelled chips in front of you, and check:

* there are four flash ROMs, and U6's is the square one (five, with the game ROM chip);
* there are six GALs, and no two labels are the same;
* there's one ATtiny861, and its three fuses read back as F1, D4 and FE.

**When HydraOS changes,** you don't need to do all of this again:

| Chips | Program them again? |
|---|---|
| U6, U31, U32 and U34 | Yes, **all four together**. A new kernel with old drivers may not start |
| U36, the game ROM chip | Only if the game has changed. If the chip doesn't match the game on the SD card, the game says so |
| The six GALs, and the ATtiny861 | No. They belong to the boards, not to HydraOS |

> **CAUTION:** After you put a newer HydraOS into a Hydra that already works, write its new sample card as well:
> `sdcard.img`, from the same folder (section 2.6). HydraOS may refuse to run the programs on an older card, and say
> `not a program`. Writing the card erases it, so copy your own files off it first.

Your chips are ready before the board is. Leave them in their foam until section 5.4. Now for the soldering iron.
