# Topic 12. Labs 10 to 15

## Lab 10. Devices Are Files

**1.** Any four, matched to their drivers by the table in section 14.3. For example:

| Names in `/dev` | Whose they are |
|---|---|
| `cons`, `consctl`, `wctl`, `label` | The console's |
| `snd`, `sndctl`, `psg`, `bell` | The sound driver's |
| `ticks`, `time`, `rtc`, `null`, `zero`, `kmesg` | The kernel's own |
| The directories `gpio`, `i2c`, `spi`, `sd`, `vid` | The pins, the I²C bus, the SPI devices, the disks and the Vera X's screen |

**2.**

<!-- if hybasic -->
```session
0:/> cat /dev/serctl
b9600
x1
pc 0 req, 0 cut short, 0 unanswered, 0 damaged, 0 nak, 0 gone
line 0 overruns, 0 framing errors, 0 dropped
0:/> cat /dev/consctl
rawoff
keys hydra
scroll smooth
group 1
window 0
size 80 24
terminal serial
0:/> cat /dev/sd/0/ctl
sdhc 17 MB 34816 blocks
hydrafs label=HYDRA-16
partition at block 2048
free 14308 KB of 16380 KB
0:/> cat /dev/time
2026-10-12 09:41:23
```
<!-- if hylang -->
```session
0:/> cat /dev/serctl
b9600
x1
pc 0 req, 0 cut short, 0 unanswered, 0 damaged, 0 nak, 0 gone
line 0 overruns, 0 framing errors, 0 dropped
0:/> cat /dev/consctl
rawoff
keys hydra
scroll smooth
group 1
window 0
size 80 24
terminal serial
0:/> cat /dev/sd/0/ctl
sdhc 17 MB 34816 blocks
hydrafs label=HYDRA-16
partition at block 2048
free 14308 KB of 16380 KB
0:/> cat /dev/time
2026-10-12 09:41:27
```
<!-- if hyforth -->
```session
0:/> cat /dev/serctl
b9600
x1
pc 0 req, 0 cut short, 0 unanswered, 0 damaged, 0 nak, 0 gone
line 0 overruns, 0 framing errors, 0 dropped
0:/> cat /dev/consctl
rawoff
keys hydra
scroll smooth
group 1
window 0
size 80 24
terminal serial
0:/> cat /dev/sd/0/ctl
sdhc 17 MB 34816 blocks
hydrafs label=HYDRA-16
partition at block 2048
free 14308 KB of 16380 KB
0:/> cat /dev/time
2026-10-12 09:41:23
```
<!-- end if -->

**3.** `echo` said it, because it was `echo` whose write failed. But the *reason*, `invalid argument`, came back
from the driver, which didn't know the command `fly`. Students often guess that nothing will happen, or that the
Hydra will say `not found`. The point of the guess is that a device can answer back.

```session
0:/> echo fly >/dev/gpio/ctl
echo: write error: invalid argument
```

**4.** `1`, and then `0`.

```session
0:/> echo out 2 >/dev/gpio/ctl
0:/> echo 1 >/dev/gpio/2
0:/> cat /dev/gpio/2
1
0:/> echo 0 >/dev/gpio/2
0:/> cat /dev/gpio/2
0
```

**5.** The words `red`, `green` and `blue`, each in its own colour. `ESC [0m` puts the colours and styles back to
normal. Without it, everything printed afterwards stays blue, including the prompt and what's typed.

**6.**

| The job | The sequence |
|---|---|
| Clear the whole screen | `ESC [2J` (and `ESC [H` to put the cursor at the top left) |
| Row 5, column 10 | `ESC [5;10H` |
| Bright green text | `ESC [92m` |
| Reversed text | `ESC [7m` |

**7.** Here's one, for an 80 by 24 screen, whose middle is near row 12, column 34:

<!-- if hybasic -->
```text
' banner.bas - my name, in yellow on blue
E$ = CHR$(27)
PRINT E$; "[2J"; E$; "[12;34H";
PRINT E$; "[1;33;44m  Sam  "; E$; "[0m"
```

HyBASIC has statements that send the same sequences: `CLS`, `LOCATE` and `COLOR`. Lab 22 uses them.
<!-- if hylang -->
```text
; banner.hl - my name, in yellow on blue
(write "\e[2J\e[12;34H")
(print "\e[1;33;44m  Sam  \e[0m")
```

hylang's library `screen` has functions that send the same sequences: `cls`, `at` and `color`. Lab 22 uses them.
<!-- if hyforth -->
```text
\ banner.fs - my name, in yellow on blue
: esc ( -- ) 27 emit ;
: banner ( -- ) esc ." [2J" esc ." [12;34H" esc ." [1;33;44m  Sam  " esc ." [0m" cr ;

banner
```

HyForth's library `facility` has words that send the same sequences: `page`, `at-xy` and `color`. Lab 22 uses them.
<!-- end if -->

**Questions.**

1. A driver knows how to work a device's chips, and offers the device to every other program as a few files. If
   each program talked to the chips itself, each would need to know every chip. Two programs using a device at
   once would trample each other. The driver is the one place that knows, and it makes the programs take turns.
2. Reading it shows the device's settings. Writing a line of text to it gives the device a command.
3. For example, `cat` is the program made for showing files, and `cat /dev/time` reads the clock with it. `echo`
   sets a pin, or the serial port's speed. `ls` shows which disks there are.
4. `invalid argument` means the driver didn't understand the command, or a number was out of range. `busy` means
   someone else is using the device. `no such device` means it isn't there, such as a missing Vera X or card.
5. The terminal program on the PC has to be set to the same speed. The two ends of a serial line share no clock.
   Each just counts time from the start of every character, so they must agree in advance how long a bit lasts.

**Challenge.** To make it flash, add `5;` to the colours, as `[5;1;33;44m`. For the box, `ESC (0` switches to the
line-drawing characters and `ESC (B` switches back. In between, `l` `q` `k` draw the top (┌─┐), `x` draws the sides
(│), and `m` `q` `j` draw the bottom (└─┘):

<!-- if hybasic -->
```text
E$ = CHR$(27)
BAR$ = STRING$(7, "q")
PRINT E$; "[2J"; E$; "(0";
PRINT E$; "[11;32H"; "l"; BAR$; "k";
PRINT E$; "[12;32H"; "x"; E$; "(B"; E$; "[5;1;33;44m  Sam  "; E$; "[0m"; E$; "(0"; "x";
PRINT E$; "[13;32H"; "m"; BAR$; "j"; E$; "(B"
```
<!-- if hylang -->
```text
(def {bar} (str-repeat "q" 7))
(write "\e[2J\e(0")
(write (+ "\e[11;32Hl" bar "k"))
(write "\e[12;32Hx\e(B\e[5;1;33;44m  Sam  \e[0m\e(0x")
(print (+ "\e[13;32Hm" bar "j\e(B"))
```
<!-- if hyforth -->
```text
: esc ( -- ) 27 emit ;
: bar ( -- ) ." qqqqqqq" ;
: banner ( -- )
  esc ." [2J" esc ." (0"
  esc ." [11;32Hl" bar ." k"
  esc ." [12;32Hx" esc ." (B" esc ." [5;1;33;44m  Sam  " esc ." [0m" esc ." (0x"
  esc ." [13;32Hm" bar ." j" esc ." (B" cr ;

banner
```
<!-- end if -->

## Lab 11. Disks

**1.**

```session
0:/> ls /dev/sd
0/  r/  s/  x/
0:/> cat /dev/sd/0/ctl
sdhc 17 MB 34816 blocks
hydrafs label=HYDRA-16
partition at block 2048
free 14308 KB of 16380 KB
0:/> cat /dev/sd/x/ctl
rom 4 MB 8192 blocks
hydrafs label=ROM
partition at block 1408
free 6 KB of 591 KB
0:/> cat /dev/sd/r/ctl
ram 256 KB 512 blocks
hydrafs label=RAM
free 252 KB of 255 KB
banks $00-$1f
0:/> cat /dev/sd/s/ctl
sram 512 KB 1024 blocks
hydrafs label=SRAM
free 510 KB of 511 KB
segment 15
```

| Disk | What kind | Its size | Seen at |
|---|---|---|---|
| `0` | An SD card (`sdhc`) | 17 MB, on the manual's Hydra | `/sd/0` |
| `x` | The ROM disk | 591 KB, nearly full, in the 4 MB of paged ROM | `/rom` |
| `r` | A RAM disk, in RAM banks | 256 KB | `/ram` |
| `s` | A RAM disk, in a shared segment | 512 KB | `/sram` |

**2.** `read-only`. The ROM disk is in ROM chips, which a running Hydra can't write.

```session
0:/> echo hello >/rom/test
rc: /rom/test: read-only
```

**3.** The file is two bytes, the `x` and the new line. But the free space fell by 4 KB. Students usually guess two
bytes, or none at all. A disk hands out space in whole **clusters**, and on a card a cluster is 4K. The smallest
file takes one, and a file of 4,097 bytes takes two.

```session
0:/> df
disk  kind   size        free        label
0     sdhc   16380 KB    14308 KB    HYDRA-16
x     rom    591 KB      6 KB        ROM
r     ram    255 KB      252 KB      RAM
s     sram   511 KB      510 KB      SRAM
0:/> echo x >/sd/0/tiny
0:/> ls -l /sd/0/tiny
--rw-rw-rw- f0        2 2026-10-12 09:41 /sd/0/tiny
0:/> df
disk  kind   size        free        label
0     sdhc   16380 KB    14304 KB    HYDRA-16
x     rom    591 KB      6 KB        ROM
r     ram    255 KB      252 KB      RAM
s     sram   511 KB      510 KB      SRAM
```

**4.** There are no faults. Nothing is lost, nothing is unmarked, and nothing is used twice.

```session
0:/> fsck s
hydrafs label=SRAM
free 510 KB of 511 KB
check: lost 0, unmarked 0, twice 0
segment 15
```

**5.** The sizes are in kilobytes.

```session
0:/> du /sd/0/sample
217     /sd/0/sample/as/lib
234     /sd/0/sample/as
79      /sd/0/sample/c
16      /sd/0/sample/events
8       /sd/0/sample/hybase
46      /sd/0/sample/hylang/lib
53      /sd/0/sample/hylang
395     /sd/0/sample
0:/> du /rom/bin
236     /rom/bin
```

**6.** `HYDRA-16`, on the sample card.

**7.** `cp -r /pc/2026-10-12/bob /sd/0`. Anything Bob did after the copy was made is missing. That's why it's done
every week, and why the PC's folder keeps each week's copy under its own date.

**Questions.**

1. SD cards are big, they keep their files when the power's off, and they can be carried to a PC. They're the
   place for anything that matters. RAM disks are very fast, and emptied at every start, so they're a scratch
   pad. The ROM disk holds HydraOS's own files, always there and never changed.
2. A block is 512 bytes. A disk is read and written a block at a time. A cluster is the unit that space is handed
   out in. It's 8 blocks (4K) on a card, and 2 blocks (1K) on the RAM disks and the ROM disk.
3. An SD card module. That's a small board with a voltage regulator and a level shifter.
4. A disk is only a long row of blocks. A file system is the agreement about where, in that row, the names, the
   lengths and the contents go. A new card must be given an empty HydraFS first, with `mkfs 0`.
5. Any two of these: `/pc`, with the PC tool; `xmodem`; taking the card to the PC and using `hydrafs.js` on it or
   on its image; and, on the emulator, a card image or `--pc-dir`.

**Challenge.** The shared RAM disk, `s`, can be stopped and started again at another size. `start` takes a number
of 8K banks, so 16 makes a disk of 128 KB, and 64 puts back the usual 512 KB. The disk's memory is a shared
segment. `free` shows the segments' share fall to nothing at `stop`, and come back at `start`.

```session
0:/> echo stop >/dev/sd/s/ctl
0:/> free
ram     384 KB a task (3 modules)
shared  1024 KB, 0 KB in segments (0), 1024 KB free
0:/> echo start 16 >/dev/sd/s/ctl
0:/> df
disk  kind   size        free        label
0     sdhc   16380 KB    14308 KB    HYDRA-16
x     rom    591 KB      6 KB        ROM
r     ram    255 KB      252 KB      RAM
s     sram   127 KB      127 KB      SRAM
0:/> free
ram     384 KB a task (3 modules)
shared  1024 KB, 128 KB in segments (1), 896 KB free
```

## Lab 12. Sound

**1.** `patch 0 0` gave channel 0 the first instrument, a piano. `note 0 60` started note 60, middle C, on channel
0. `off 0` let it go. The two numbers after `note` are the channel and the note.

**2.**

| Note | Number |
|---|---|
| D | 62 |
| The A of 440 Hz | 69 |
| The C above | 72 |
| The C below | 48 |

Students who count only the white keys guess 61 for the D and 67 for the C above. The numbers go up a semitone at
a time, black keys too, so an octave is twelve.

**3.** Any five. Section 17.4 has the list. The numbers are General MIDI's, counted from 0.

**4.** `o4` chooses octave 4, where `c` is middle C. `l8` makes notes eighth notes unless they say otherwise. `>`
goes up an octave, so the last `c` is the C above. The third line played three notes together, C, E and G, one on
each of channels 0, 1 and 2. That's a chord of C major.

**5.** The tune is the student's own. Check the three things the step asks for. It needs at least eight notes, two
lengths or more, and a rest (`r`). Ask them to play it for you. This one has all three:

```session
0:/> play -m 0 'o4 l4 c d e c l8 e f g4 r4 l4 g e c2'
```

`l4` and `l8` set two lengths, `g4` and `c2` give a note its own length, and `r4` is a rest of a quarter note.

**6.** `A` and `B` are the channels the lines belong to, channel 0 and channel 1. `#tempo` is the speed, in
quarter notes a minute.

**7.** Nobody presses <kbd>RETURN</kbd> at exactly the right moment, so the second part is a little early or late, and
it stays that way to the end. In a score, one program plays both parts from one count of time, so they can't drift
apart.

**Questions.**

1. It can play eight notes at once, as chords or as several instruments together.
2. A patch is an instrument. It's a set of settings for the chip that makes one kind of sound. A channel is one
   of the chip's voices. It plays one note at a time, with one patch.
3. 440 vibrations a second. 880 Hz is the A an octave higher, note 81, because doubling the frequency goes up
   exactly one octave.
4. A ZSM file is the list of values to write to the sound chips' registers, and when to write them. All the
   working-out is already done. A score is for people to write and read. A ZSM file is for the Hydra to play
   quickly, and other music programs can produce it. `play -o` turns a score into a ZSM file.
5. When the emulator runs faster than real time, the Hydra's clock runs fast too. So every note is short, and the
   tune races.

**Challenge.** For example, this puts a bass drum on every beat, on a third channel:

```text
C x36 x36 x36 x36 | x36 x36 x36 x36 | x36 x36 x36 x36 | x36 x36 x36 x36
```

The ZSM file is the bigger of the two. It spells out every register write that the score only describes.

## Lab 13. Pictures

**1.** It shows a second console, with the start-up messages and a shell of its own, in 80 columns and 60 rows. At the
top are a bar, with the groups and the time, and the window's heading. The difference is that it's a screen of the
Hydra's own, with colours and a font the Hydra chooses. What's typed at the serial console doesn't show on it.

**2.** On a Hydra with a Vera X:

```text
vera 47.0.2
mode 80x60
cursor blink
border 0
bitmap off
text on
output vga
claimed
```

For example, `mode 80x60` is the size of the text, and `bitmap off` says there's no picture under it yet.

**3.** A blue circle in the middle of the screen, inside a green box, with a yellow line across the box from its
top left corner to its bottom right. The line passes through the circle's centre, (160, 110). Pen 12 is bright
blue, 10 bright green and 11 bright yellow. The manual's section 18.4 has the colours, and its Figure 18-2 shows
the same shapes and a few more. Look for labels on the sketch: `circle`, `box` and `line`, each by its shape.

The line starts at the box's top left. Students who know graphs from mathematics guess the bottom left, because
there *y* grows upwards. On a screen it grows downwards, which step 4 makes plain.

**4.** (0, 0) is the top left corner. (319, 239) is the bottom right. *y* goes *down* the screen.

**5.** One house, of many:

```text
clear 0
pen 14
box 100 120 220 200
line 100 120 160 70
line 160 70 220 120
pen 9
bar 150 160 170 200
pen 11
disc 190 145 10
```

**6.** Each `{{hybasic: PRINT #1 ~ hylang: print-to ~ hyforth: draw}}` writes one line of text to `draw`, exactly as the `echo`s did when they were typed one at a time.
The driver can't tell the difference. The file is opened once and stays open, so it's quicker than nine `echo`s too.

**Questions.**

1. It adds a screen for a monitor, sprites, more sound and an SD card socket. The sound is the PSG's sixteen
   voices, and recorded sound. With its controller, it adds a keyboard and a mouse too.
2. A pixel is one dot of the picture, with a colour of its own. 320 × 240 = 76,800.
3. 256. With four bits, 16.
4. `box` and `circle` draw outlines; `bar` and `disc` are filled.
5. A drawing that's text can be kept in a file, changed with the editor, made by a script or by a program in
   any language, and sent from somewhere else. None of that needs a drawing program to exist.

<!-- if hybasic -->
**Challenge.** Here is one way. `STR$` puts a space in front of each number, which is just what the commands need.

```text
' rings.bas - ten circles, each bigger than the last
SHELL "echo bitmap 320 8 >/dev/vid/ctl"
OPEN "/dev/vid/draw" FOR OUTPUT AS #1
PRINT #1, "clear 0"
FOR I = 1 TO 10
  PRINT #1, "pen" + STR$(I)
  PRINT #1, "circle 160 120" + STR$(I * 10)
NEXT I
CLOSE #1
```
<!-- if hylang -->
**Challenge.** Here is one way. `print-to` puts a space between the things it prints, which is just what the commands
need. `dotimes` counts from 0, so the sizes start from `(+ i 1)`.

```text
; rings.hl - ten circles, each bigger than the last
(sh "echo bitmap 320 8 >/dev/vid/ctl")
(def {d} (open "/dev/vid/draw" :write))
(print-to d "clear 0")
(dotimes {i 10}
  (do
    (print-to d "pen" (+ i 1))
    (print-to d "circle 160 120" (* 10 (+ i 1)))))
(close d)
```
<!-- if hyforth -->
**Challenge.** Here is one way. The loop counts from 1, so that no circle is drawn in colour 0, which is black.

```text
\ rings.fs - ten circles, each bigger than the last
lib video
: rings ( -- )
  320 8 bitmap  clear
  11 1 do  i pen  160 120 i 10 * circle  loop ;

rings
```
<!-- end if -->

## Lab 14. Pins, and the System's Own Files

**1.** There's a line for each of the eight pins. It gives the pin's number, whether it's an input or an output,
and its level. Then come the two handshake lines, CA1 and CA2.

```session
0:/> echo out 2 >/dev/gpio/ctl
0:/> echo 1 >/dev/gpio/2
0:/> cat /dev/gpio/2
1
0:/> echo 0 >/dev/gpio/2
0:/> cat /dev/gpio/ctl
0 in 1
1 in 1
2 out 0
3 in 1
4 in 1
5 in 1
6 in 1
7 in 1
ca1 fall 0
ca2 in
```

**2.** PA2 is pin 5 of J27. +5 V is pin 2, and ground is pin 1.

**3.** The current goes from pin 2 (+5 V), through the resistor, and into the LED's longer leg. It comes out of the
shorter leg, and goes to pin 5 (PA2).

**4.** Writing 0 lights it, and nearly everyone guesses 1. Current flows from +5 V, through the LED, *into* the
pin, so the pin has to be low. It's wired this way round because a VIA pin can take in much more current than it
can give out.

<!-- if hybasic -->
**5.** <kbd>CTRL</kbd>-<kbd>C</kbd> stops it. A smaller number after each `SLEEP` makes it faster. It can be less than
1, such as `SLEEP 0.2`.
<!-- if hylang -->
**5.** <kbd>CTRL</kbd>-<kbd>C</kbd> stops it. A smaller number in `(sleep 1)` makes it faster. It can be less than 1, such as
`(sleep 0.2)`, or a fraction, such as `(sleep 1/5)`.
<!-- if hyforth -->
**5.** <kbd>CTRL</kbd>-<kbd>C</kbd> stops it. A smaller number before each `ms` makes it faster. They're thousandths of a second, so
`200 ms` is a fifth of one.
<!-- end if -->

**6.** On the manual's Hydra:

<!-- if hybasic -->
```session
0:/> cat /proc/1/status
basic wait - 26 1
0:/> cat /proc/1/fd
/sd/0
0 rw #c 102 #c/cons
1 rw #c 102 #c/cons
2 rw #c 102 #c/cons
```
<!-- if hylang -->
```session
0:/> cat /proc/1/status
hylang wait - 832 1
0:/> cat /proc/1/fd
/sd/0
0 rw #c 118 #c/cons
1 rw #c 118 #c/cons
2 rw #c 118 #c/cons
```
<!-- if hyforth -->
```session
0:/> cat /proc/1/status
forth call - 45 1
0:/> cat /proc/1/fd
/sd/0
0 rw #c 95 #c/cons
1 rw #c 95 #c/cons
2 rw #c 95 #c/cons
3 r #p 0 /proc/1/fd
```
<!-- end if -->

`status` gives the task's name, its state, its parent, the processor time it's had in ticks, and its note group.
`fd` starts with the task's current directory, and then lists its open files. For a shell, files 0, 1 and 2 are
<!-- if hybasic hylang -->
the window's keyboard and screen. The state is `wait`, because the shell is waiting for `cat` to end.
<!-- if hyforth -->
the window's keyboard and screen. HyForth runs `cat` in its own task, so file 3 is the one that `cat` has open: it's reading about itself.
The state is `call`, which means that the task is waiting for a driver's answer. That driver is `kdev`, which makes up this text.
<!-- end if -->

**7.**

```session
0:/> ls /env
console  home     path     prog     prompt   task     window
0:/> cat /env/path
./bin0:/>
```

`cat` printed the value of `/env/path` with the next prompt stuck to its end. The value has no new line of its
own, and `cat /env/path; echo` adds one. `/env/prompt` holds the two prompts. One is the usual prompt, and the
other is shown when a command goes on to another line.

**8.** `/dev/rtc` says how the time chip is. It's `stopped` if its clock has never been set, and `running` once it has.
Setting the time starts the chip. It keeps time on its CR2032 cell while the Hydra is off, so it will know the date
tomorrow.

```session
0:/> echo 2026-10-12 09:41:00 >/dev/time
0:/> date
2026-10-12 09:41:01
0:/> cat /dev/rtc
running
```

**Questions.**

1. The Hydra reads an input and sets an output. A switch or a sensor goes to an input. An LED goes to an output,
   and so does a motor, through a transistor.
2. To limit the current. Without one, far too much flows, and the LED or the pin is damaged.
3. They're the I²C bus's two wires, SCL and SDA. While a program is using the bus, the pin commands for them don't
   work. Anything wired to them as ordinary pins would upset the bus.
4. The kernel makes them up at the moment they're read, from what it knows about each task. `ps` reads them. So
   does `db`, the debugger that Lab 26 uses. It's an ordinary program that works entirely through `/proc`.
5. One set of tools works on everything. The commands for files, such as `cat`, `echo` and `ls`, and every
   language's file words can reach every device. There's nothing special to learn for each, and a new device
   needs no new commands.

**Challenge.** Here is one way:

<!-- if hybasic -->
```text
SHELL "echo out 2 >/dev/gpio/ctl; echo in 3 >/dev/gpio/ctl"
DO
  IF SHELL$("cat /dev/gpio/3") = "0" THEN L$ = "0" ELSE L$ = "1"
  SHELL "echo " + L$ + " >/dev/gpio/2"
LOOP
```

It starts two commands for each look at the button, so it takes a moment to notice. Writing the pins' files with
`OPEN` and `PRINT #`, as Project 6 does, is quicker.

Without a real Hydra, do the task names instead. A task number that isn't in use has no directory, so its error
message is thrown away:

```session
0:/> FOR T = 0 TO 15 : SHELL "head -1 /proc/" + LTRIM$(STR$(T)) + "/status >[2]/dev/null" : NEXT T
kernel ready - 3725 0
basic wait - 31 1
basic event - 27 2
rc call 1 3 1
cons sleep - 70 10
cons event - 63 11
vid idle - 44 12
snd idle - 2 13
kdev ready - 40 14
storage idle - 309 15
```
<!-- if hylang -->
```text
(sh "echo out 2 >/dev/gpio/ctl; echo in 3 >/dev/gpio/ctl")
(while T
  (do
    =(level (str-trim (read-file "/dev/gpio/3")))
    (write-file "/dev/gpio/2" level "\n")))
```

The button's pin reads 0 while it's held down, and the LED lights on a 0. So the program only has to copy one pin to the
other. A student who starts a command each time, with `sh` and `sh-out`, has a right answer too, but it takes a moment to
notice the button. The library `gpio`, which Project 6 uses, does the same with `(gpio! 2 (gpio 3))`.

Without a real Hydra, do the task names instead. A task number that isn't in use has no directory, so its error
message is thrown away:

```session
0:/> (dotimes {n 16} (sh (+ "head -1 /proc/" n "/status >[2]/dev/null")))
kernel ready - 2816 0
hylang wait - 830 1
hylang event - 829 2
rc call 1 3 1
cons sleep - 70 10
cons event - 53 11
vid idle - 44 12
snd idle - 3 13
kdev ready - 46 14
storage idle - 397 15
=> NIL
```
<!-- if hyforth -->
```text
lib gpio
3 gpio-in
: copy ( -- ) begin  2 3 gpio  gpio!  again ;
copy
```

The button's pin reads 0 while it's held down, and the LED lights on a 0. So the program only has to copy one pin to the
other. `3 gpio` leaves pin 3's level, and `gpio!` takes a pin and a level. A student who starts a command each time, with `sh` and `sh-out`, has
a right answer too, but it takes a moment to notice the button.

Without a real Hydra, do the task names instead. A task number that isn't in use has no directory, so its error
message is thrown away. `0 <# #s #>` makes a number into a string:

<!-- session
lib hydra
-->

```session
0:/> : one ( n -- ) s" t" rot 0 <# #s #> setenv  s" head -1 /proc/$t/status >[2]/dev/null" sh drop ;
0:/> : tasks ( -- ) 16 0 do i one loop ;
0:/> tasks
kernel ready - 4042 0
forth wait - 53 1
forth event - 43 2
rc call 1 5 1
cons sleep - 69 10
cons event - 80 11
vid idle - 44 12
snd idle - 4 13
kdev ready - 52 14
storage idle - 439 15
```
<!-- end if -->

## Lab 15. Numbers and Bases

**1.**

```session
0:/> calc '2^10'
1024
0:/> calc '2^64'
18446744073709551616
0:/> calc '10 / 4'
5/2
0:/> calc '1/3 + 1/6'
1/2
0:/> calc '0.1 + 0.2'
0.3
0:/> calc '1/3 * 3'
1
0:/> calc 'sqrt 16'
4
0:/> calc 'sqrt 2'
1.41421356237
0:/> calc 'sqrt(-4)'
2i
0:/> calc 'abs(3-4i)'
5
0:/> calc 'sqrt(3+4i)'
2+1i
```

The last two surprise most people. `abs` of a complex number is its distance from 0 (question 6). And `2+1i`
squared is 4 + 4i + i², which is 3 + 4i, because i² is -1.

**2.** It keeps fractions as fractions, exactly, instead of turning them into decimals that have to be cut off
somewhere. It also keeps decimals in base ten, not in binary, so 0.1 really is a tenth.

**3.**

```session
0:/> calc -d 30 'sqrt 2'
1.41421356237309504880168872421
```

**4.**

| Decimal | Binary | Hex | Octal |
|---|---|---|---|
| 10 | 1010 | A | 12 |
| 100 | 1100100 | 64 | 144 |
| 255 | 11111111 | FF | 377 |
| 1000 | 1111101000 | 3E8 | 1750 |

**5.**

```session
0:/> calc '#b1010'
10
0:/> calc '#xFF'
255
0:/> calc '#b1010 + #x0F'
25
0:/> calc -b x '#xFF + 1'
100
```

**6.** `t` is base 3, or ternary, with the digits 0, 1 and 2. `z` is base 36, which uses all ten digits and all 26
letters.

```session
0:/> calc -b t 10
101
0:/> calc -b z 1000000
LFLS
```

**Questions.**

1. Whole numbers of hundreds of digits, such as `2^64`, fractions such as `1/3`, decimals such as `0.1`, and complex
   numbers such as `2i`.
2. The Hydra keeps the third as the fraction 1/3, and three of those are exactly 1. A calculator keeps
   0.33333333, which is a little less than a third, and three of those are 0.99999999.
3. Eight digits, 0 to 7. The biggest is 7.
4. `A` is `1010` and `5` is `0101`, so $A5 is `1010 0101`.
5. `division by zero`, or words to that effect. A program should check before it divides, or catch the error.
   Each language's chapter shows how.

```session
0:/> calc 1/0
calc: division by zero
```

6. 5 squares. The line from 0 to the point is the long side of a right-angled triangle whose other sides are 3 and
   4. Pythagoras says its square is 3² + 4² = 25, so it's 5. That's what `abs` works out for any complex number.

**Challenge.** 302 digits. `wc -c` says one more, because it counts the new line at the end.

```session
0:/> calc '2^1000' | wc -c
    303
```

Balanced ternary is written least digit first.

| Number | Balanced ternary | Worked out |
|---|---|---|
| 5 | `--+` | −1 − 3 + 9 |
| 6 | `0-+` | 0 − 3 + 9 |
| 7 | `+-+` | 1 − 3 + 9 |

```session
0:/> calc -b c 5
--+
0:/> calc -b c 6
0-+
0:/> calc -b c 7
+-+
```

**The second challenge.** Every stall is different. Here's one with the cakes at 0.35, 0.25 and 0.50:

<!-- session
mkdir /sd/0/team
cd /sd/0/team
!file samples/stall.sht
-->

```session
0:/team> sheet -p stall.sht
Cake    Price   Number  Money
Scones  0.35    24      8.4
Biscuit 0.25    40      10
Brownie 0.5     18      9
Total                   27.4
0:/team> sheet -p stall.sht B2=0.40
Cake    Price   Number  Money
Scones  0.4     24      9.6
Biscuit 0.25    40      10
Brownie 0.5     18      9
Total                   28.6
0:/team> grep '2' stall.sht
A2 Scones
B2 0.35
C2 24
D2 =B2*C2
B3 0.25
D5 =sum(D2:D4)
```

They'd make 1.20 more, which is 24 scones at 0.05 each. The new price isn't in the file: `-p` only asks. The formulas went in with `=`, and a
cell that shows `#text` has a formula that points at a word, usually the headings in row 1.
