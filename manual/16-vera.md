# Chapter 16. The Vera X: Screen, Keyboard and Mouse

With a **Vera X** card, the Hydra has a screen of its own, a keyboard and a mouse, more sound, and another SD card.
This chapter shows you how to use them. It also describes the files of the two drivers that look after them: `vid`
for the screen, and `kdev` for the keyboard and mouse.

> **IN THIS CHAPTER:** You'll put the console on a screen of its own, draw on it, and read its keyboard and mouse,
> through the files of the `vid` and `kdev` drivers. **You need:** Chapter 12, and a Vera X. The emulator has one.

## 16.1 The Vera X

The **VERA**, or Video Embedded Retro Adapter, is the graphics chip of the Commander X16, a modern 8-bit computer.
It's built in an **FPGA**, a chip that can be programmed to be any kind of circuit. It does a lot:

* a picture of 640 by 480 pixels, for a VGA monitor, or for a TV through its composite or S-video output;
* 128K of **video RAM** (VRAM), which holds everything on the screen;
* two **layers**, one over the other, each a screen of text made of tiles, or a **bitmap**, a picture made of dots;
* 128 **sprites**: small pictures that can be moved around the screen on their own;
* a **palette** of 256 colours, chosen from 4,096;
* the **PSG**, with 16 voices, and **PCM**, for recorded sound (Chapter 15);
* an SD card socket.

The **Vera X** is a VERA on a small card of its own. On the Hydra, it's wired to **slot 0**, through the bus breakout
card. It uses I/O ports 2 and 3, $FF20 to $FF3F, and interrupt line 2. A PS/2 keyboard and mouse connect to the
Commander X16's **SMC**, a little microcontroller that reads them. The SMC talks to the Hydra on the I²C bus, at
address $42. The Vera X's schematic, in the `board/vera-x` folder, shows the wiring.

The emulator has a Vera X too (Chapter 2). In the web emulator, it's there unless you turn it off in Setup. In the
terminal emulator, add `--vera`.

> **NOTE:** The Vera X isn't part of the Hydra-16 kit, and this book doesn't show how to build one or wire it up.
> The design documents do. `docs/02-hardware/cards.md` has the breakout card's wiring, pin by pin, and how to bring
> the card up. If you don't have a Vera X, use the emulator's. Everything in this chapter works there.

## 16.2 The console on the screen

When the Hydra starts with a Vera X, the console's windows are shown on its screen as well as on the serial
terminal. The screen shows 80 columns and 60 rows of text. It also shows the chrome: the bar at the top, with the
groups and the time, and the window's header:

<figure>
<img src="figures/vera-console.png" alt="The Vera X's screen: the bar, the header, and HyForth's start-up messages">
<figcaption>Figure 16-1. The console on the Vera X's screen, in its 80 by 60 mode.</figcaption>
</figure>

With a keyboard, you can type at the screen just as you do at the terminal. `consctl` chooses where the windows are
shown:

| Command | The windows are shown |
|---|---|
| `echo screen >/dev/consctl` | Only on the Vera X's screen |
| `echo serial >/dev/consctl` | Only on the serial terminal |
| `echo both >/dev/consctl` | On both (as the Hydra starts) |
| `echo seats >/dev/consctl` | On both, each a **seat** of its own (section 16.9) |

Once you've typed at the screen's keyboard, `cat /dev/consctl` shows one more line, `keyboard screen`. A program that
takes the whole screen for itself, such as a game, looks for that line first. So it never leaves you at a serial
terminal that has gone blank.

## 16.3 /dev/vid/ctl: the screen's settings

| Command | What it does |
|---|---|
| `mode 80x60` | 80 columns and 60 rows of text (the screen cleared) |
| `mode 80x30` | 80 columns and 30 taller rows |
| `mode 40x30` | 40 columns and 30 rows: big letters |
| `cursor blink` \| `on` \| `off` | Make the cursor blink, stay steady, or hide |
| `border` *n* | The border's colour, 0 to 255 |
| `bitmap 320` *d* | A bitmap under the text, 320 by 240 dots, with *d* bits a dot. *d* is 1, 2, 4 or 8, for 2, 4, 16 or 256 colours. The text becomes 40 by 30 |
| `bitmap 640` *d* | A bitmap of 640 by 480 dots, where *d* is 1 or 2. The text becomes 80 by 60 |
| `bitmap off` | No bitmap |
| `text off`, `text on` | The text hidden, so the bitmap is seen alone, and shown again (the console works on under it; `bitmap off`, `mode` and `reset` show it too) |
| `output vga` | The picture for a VGA monitor (as it starts) |
| `output ntsc` [`mono`] [`240p`] | The picture for a TV. `mono` leaves out the colour, and `240p` the interlace |
| `output rgb` [`240p`] | For an RGB monitor |
| `claim` | Take the chip for this program alone (section 16.6) |
| `claim all` | The same, and all of VRAM too, even the console's text and font |
| `release` | Give the chip back |
| `reset` | Set the chip up again for the console, and clear the screen |

Reading it shows the settings:

<!-- session --vera
-->

```session
/> cat /dev/vid/ctl
vera 47.0.2
mode 80x60
cursor blink
border 0
bitmap off
text on
output vga
claimed
```

The first line is the version of the VERA's FPGA program, which is called its **gateware**. The last line,
`claimed`, names the program that has the chip, if one has (section 16.6).

## 16.4 Drawing

`/dev/vid/draw` draws on the bitmap, under the text. Turn a bitmap on with `ctl`'s `bitmap` command, then write
commands to `draw`:

| Command | What it does |
|---|---|
| `pen` *c* | Draw in colour *c* from now on |
| `plot` *x y* | A dot |
| `line` *x0 y0 x1 y1* | A line |
| `box` *x0 y0 x1 y1* | A rectangle's outline |
| `bar` *x0 y0 x1 y1* | A filled rectangle |
| `circle` *x y r* | A circle's outline, of radius *r* |
| `disc` *x y r* | A filled circle |
| `clear` [*c*] | Fill the whole bitmap with colour 0, or *c* |
| `text` *x y words* | Write the words, in the console's font, at *x*, *y* |

The dots are numbered from 0, with *x* across from the left and *y* down from the top. In a 320 bitmap, *x* goes
from 0 to 319 and *y* from 0 to 239. Anything off the edge isn't drawn. Reading `draw` shows the pen's colour.

```text
/> echo bitmap 320 8 >/dev/vid/ctl
/> echo clear 0 >/dev/vid/draw
/> echo pen 12 >/dev/vid/draw
/> echo circle 160 110 60 >/dev/vid/draw
/> echo pen 10 >/dev/vid/draw
/> echo box 40 30 280 190 >/dev/vid/draw
/> echo pen 14 >/dev/vid/draw
/> echo disc 160 110 20 >/dev/vid/draw
/> echo pen 11 >/dev/vid/draw
/> echo line 40 30 280 190 >/dev/vid/draw
/> echo line 40 190 280 30 >/dev/vid/draw
/> echo pen 15 >/dev/vid/draw
/> echo text 108 210 Hello, Hydra! >/dev/vid/draw
```

<figure>
<img src="figures/vera-draw.png" alt="A green box with two yellow diagonals, a blue circle, a cyan disc, and Hello, Hydra! below">
<figcaption>Figure 16-2. Drawing on the bitmap, with the text screen cleared first.</figcaption>
</figure>

The colours are the palette's. Colours 0 to 15 are the console's 16 colours. They come in the order of the colours
in section 13.7, then their bright versions: 8 grey, 9 bright red, 10 bright green, 11 bright yellow, 12 bright
blue, 13 bright magenta, 14 bright cyan and 15 white. Colours 16 to 255 are the VERA's own.

## 16.5 The screen's other files

| File | What it is |
|---|---|
| `term` | The screen as a terminal, which the console uses (below). What's written is shown there, and a read gives the screen's text |
| `vram` | The VERA's 128K of video RAM. The file's offset is the address |
| `pal` | The palette: 256 colours, 2 bytes each. The first byte has green in its high 4 bits and blue in its low 4. The second holds red |
| `sprites` | The 128 sprites' settings, 8 bytes each. Sprite 0 is the console's cursor, and sprite 1 the mouse's pointer |
| `font` | The console's font: 256 characters of 8 bytes each, one byte for each row of dots |
| `frame` | A read waits for the next **frame**, then gives the number of frames so far. The screen is drawn 59.5 times a second |
| `psg` | The PSG's registers. The sound driver uses this file (section 15.5) |
| `pcm`, `pcmctl` | Recorded sound (section 16.7) |
| `mouse`, `mousein`, `mousectl` | The mouse (section 16.8) |
| `draw` | Drawing on the bitmap (section 16.4) |

The console's font is ISO-8859-15, which is ASCII and the letters of Western European languages. The ROM disk also
has the PC's font, with its line-drawing characters. To use it:

```text
/> cat /lib/font/cp437 >/dev/vid/font
```

**The screen's terminal.** The console draws its windows on the screen through `term`. It understands only part of
the terminal's language (section 13.7), and ignores anything else. It understands:

* the printable characters, CR, LF, BS, TAB and FF;
* `ESC 7`, `ESC 8`, `ESC c`, `ESC D`, `ESC E` and `ESC M`;
* the scrolling region, `ESC [`*t*`;`*b*`r`;
* the character sets: `ESC (` and `ESC )` with `0` or `B`, and SO and SI;
* the cursor moves: `ESC [` with `A` to `H`, `d` and `f`;
* erasing, with `J` and `K`;
* the colours, with `m`: 0, 1, 7, 22, 27, 30-37, 39, 40-47, 49, 90-97 and 100-107;
* saving the cursor, with `s` and `u`;
* showing or hiding the cursor, with `?25h` and `?25l`.

**VRAM.** The console uses the top of the video RAM, and the rest is free for programs:

| Addresses | What's there |
|---|---|
| $00000-$1AFFF | Free for programs (a bitmap starts at $00000) |
| $1B000-$1EFFF | The console's text: 128 by 64 characters, 2 bytes each |
| $1F000-$1F7FF | The console's font |
| $1F800-$1F9BF | The cursor's and the pointer's pictures |
| $1F9C0-$1F9FF | The PSG's registers |
| $1FA00-$1FBFF | The palette |
| $1FC00-$1FFFF | The sprites' settings |

## 16.6 Taking over the chip

A program might want to drive the VERA itself, the way an X16 program does, for a game perhaps. To do that, it
writes `claim` to `/dev/vid/ctl`. While the program has the chip, the driver leaves it alone, and the console stops
drawing on the screen. The program can write the VERA's registers at $FF20 to $FF3F directly. `claim all` lets it
use all of the video RAM too. When the program writes `release`, or ends, the driver sets the chip up for the
console again, and the console draws its window again.

The VERA's registers have the same names and meanings as on the Commander X16. So the VERA chapter of the X16's
*Programmer's Reference* describes them. Only their address is different.

## 16.7 Recorded sound: pcm and pcmctl

The VERA's PCM plays samples from a **FIFO**, a 4K queue that it empties at the sample rate. A program writes its
samples to `pcm`. The driver puts them in the FIFO as it has room, and the program waits when the FIFO is full.
Only one program at a time can have `pcm` open.

| `pcmctl` command | What it does |
|---|---|
| `rate` *hz* | The sample rate, up to 48,828 a second, in steps of 381. 0 stops it |
| `bits 8` \| `16` | 8-bit or 16-bit samples, signed. A 16-bit sample comes low byte first |
| `mono` \| `stereo` | One channel, or two with the left first |
| `volume` *n* | The volume, 0 to 15 |
| `reset` | Empty the FIFO |
| `drain` | Wait until the FIFO has played out |

Reading `pcmctl` shows the settings, and who has `pcm`. `play` plays WAV files this way (Chapter 15).

## 16.8 The mouse

The mouse is on the I²C bus, which belongs to `kdev`. So the `kdev` driver reads the mouse, and writes its moves to
`/dev/vid/mousein`. The video driver moves the **pointer**, which is sprite 1. It keeps the mouse's state in
`/dev/vid/mouse`, which works like Plan 9's. A read waits until the mouse changes, then gives five numbers, each 11
characters wide:

| Number | What it is |
|---|---|
| `m` | Always `m`, for a mouse record |
| *x*, *y* | The pointer's position, in the screen's dots (from the top left) |
| *buttons* | The buttons held down: 1 left, 2 middle and 4 right, added together. 8 and 16 are the wheel, up and down |
| *ms* | The time, in milliseconds |

Writing `m` *x y* to `mouse` moves the pointer. `mousectl` has two commands. `pointer on` or `off` turns the
pointer on or off. When it's on, it's shown once the mouse has moved. `swap on` or `off` swaps the left and right
buttons, or puts them back.

The mouse works in the console too. Clicking a tiled window gives it the keys. A program that asks for clicks with
`ESC [?1000h` (section 13.7) gets each one as a report, the way xterm sends them.

## 16.9 The keyboard

`kdev` also reads the keyboard. It writes each key to the console's keyboard file, `/dev/kbin`, as the bytes a PC's
terminal would send for it. So everything works the same from the keyboard as from the serial terminal, including
<kbd>CTRL</kbd>-<kbd>C</kbd>, the window keys, the arrows and the function keys.

| Keys | Send |
|---|---|
| Letters, digits, symbols | Their characters, for the US keyboard layout, with <kbd>SHIFT</kbd> and <kbd>CAPS LOCK</kbd> |
| <kbd>CTRL</kbd> and a letter | Its control character: <kbd>CTRL</kbd>-<kbd>C</kbd> is 3 |
| <kbd>ALT</kbd> and a key | <kbd>ESC</kbd>, then the key |
| <kbd>ENTER</kbd>, <kbd>BACKSPACE</kbd>, <kbd>TAB</kbd> | CR, DEL and TAB. <kbd>SHIFT</kbd>-<kbd>TAB</kbd> sends `ESC [Z` |
| The arrows, <kbd>HOME</kbd>, <kbd>END</kbd>, <kbd>INSERT</kbd>, <kbd>DELETE</kbd>, <kbd>PAGE UP</kbd>, <kbd>PAGE DOWN</kbd>, <kbd>F1</kbd>-<kbd>F12</kbd> | As xterm sends them |
| The keypad | Digits with <kbd>NUM LOCK</kbd> on, the cursor keys with it off |
| <kbd>SCROLL LOCK</kbd> | Holds the window (as <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>H</kbd>) |

The keyboard's lights follow its lock keys. As the Hydra starts, `kdev` looks for the keyboard controller three
times, a second apart. If it doesn't find one, it reads no keys, and doesn't look again.

The keyboard controller has an **activity light** too (on the Hydra's own Vera X card, the yellow one marked `ACT`).
It comes on while an SD card is being read or written, and goes out a moment after. Parts of the card the Hydra has read
recently are kept in memory, so reading a small file again may not light it.

**Seats.** Normally the screen and the serial terminal show the same window, and keys from either go to it. With
`echo seats >/dev/consctl`, they become two **seats**. Each shows its own window, and has its own keys. The
keyboard's keys go to the screen's seat. So two people can use one Hydra at once, each with their own shell.
