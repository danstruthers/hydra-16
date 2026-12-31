# Card 9. Devices as Files

On the Hydra, every device is a file (Chapter 14). Read a device's control file to see its settings. Write a line of
text to it to give it an order: `echo note 0 60 >/dev/sndctl`. If the driver doesn't know the order, `echo` says
`invalid argument`.

### Where they are (section 14.3)

| File | What it is |
|---|---|
| `/dev/sndctl` | The sound chips |
| `/dev/vid/ctl`, `/dev/vid/draw` | The Vera X's screen, and drawing on it |
| `/dev/gpio/0` to `/dev/gpio/7`, `/dev/gpio/ctl` | The pins of the I/O header, and their directions |
| `/dev/wctl`, `/dev/consctl`, `/dev/label` | The windows, your window's settings, and its name |
| `/dev/time`, `/dev/ticks`, `/dev/rtc` | The date and time, the ticks since the start at 200 a second, and the clock chip |
| `/dev/serctl`, `/dev/sd/0/ctl` | The settings of the serial port, and of the SD card |
| `/dev/null`, `/dev/kmesg` | A file that swallows what's written to it, and the kernel's messages |
| `/proc/1/` ... | A directory for each task, by its number |
| `/env/` | A file for each of your variables, as in `cat /env/prompt` |

### Sound: `/dev/sndctl` (section 17.3)

| Order | What it does |
|---|---|
| `patch` *ch p* | Give channel *ch* an instrument. Patch 0 is a piano, and 40 a violin (section 17.4) |
| `note` *ch n*, `off` *ch* | Play note *n*, or let the note go. 60 is middle C, and 69 the A above it |
| `drum` *ch n* | Play a drum. 35 is a bass drum, 38 a snare and 42 a closed hi-hat |
| `level` *ch v*, `volume` *n* | Set a channel's volume, 0 to 127, or the volume of everything, 0 to 200. 100 is normal |
| `pan` *ch* `left`, `right` or `both` | Which speakers the channel plays in |
| `reset` | Silence the chips, and clear their settings |

| Typed | What it plays (section 17.7) |
|---|---|
| `play` *song* | A score, which is a `.mml` file, or a ZSM file. `play -l` plays it over and over |
| `play -m 0 'o4 l8 c d e'` | A line of MML, on channel 0 |
| `play -c 0 c e g` | A chord: one note on each channel, from channel 0 on |
| `play -o tune.mml tune.zsm` | Turn a score into a ZSM file, instead of playing it |

### MML: music as text (section 17.6)

| MML | Means | MML | Means |
|---|---|---|---|
| `c d e f g a b` | Notes. `c#` or `c+` is sharp, `b-` flat | `o4` | Octave 4, where `o4 c` is middle C |
| `c4`, `c8`, `c2` | A quarter note, an eighth, a half | `>`, `<` | Up an octave, or down one |
| `c4.` | Half as long again | `l8` | The length for notes that don't give one |
| `r`, `r2` | A rest, which is silence | `v100` | The volume, 0 to 127 |
| `I40` | Patch 40 as the instrument | `x35 4` | Drum 35, a quarter note long |
| `[c d]3` | Play what's inside three times | `\|` | A bar line. It does nothing, but helps you read |

A **score** is a file whose name ends in `.mml`. Lines `A` to `H` are channels 0 to 7:

```text
; A little tune
#tempo 120                                  ; quarter notes a minute
@piano { gm 0 }                             ; an instrument, made from patch 0
@bass { gm 33 }
A @piano o4 l8 c d e f g4 g4 a a a a g2
B @bass o2 l4 c c f c g g c2
C x35 4 x38 4 x35 4 x38 4
```

### The screen: `/dev/vid/ctl` and `/dev/vid/draw` (sections 18.3 and 18.4)

| Order to `ctl` | What it does |
|---|---|
| `bitmap 320 8`, `bitmap off` | Turn on a bitmap of 320 by 240 dots, in 256 colours, under the text, or turn it off |
| `mode 80x30`, `mode 40x30` | 80 columns of taller rows, or 40 columns of big letters |
| `border` *n*, `cursor off` | Set the border's colour, or hide the cursor. `cursor on` and `cursor blink` bring it back |
| `reset` | Set the screen up for the console again, and clear it |

| Order to `draw` | What it does |
|---|---|
| `pen` *c* | Draw in colour *c* from now on |
| `plot` *x y* | A dot. *x* runs from 0 to 319, from the left, and *y* from 0 to 239, down from the top |
| `line` *x0 y0 x1 y1* | A line from one point to the other |
| `box` *x0 y0 x1 y1*, `bar` *x0 y0 x1 y1* | A rectangle's outline, or a filled one |
| `circle` *x y r*, `disc` *x y r* | A circle of radius *r*, or a filled one |
| `clear` [*c*], `text` *x y words* | Fill everything with colour 0, or with *c*. Write the words at *x*, *y* |

The colours: 0 black, 1 red, 2 green, 3 yellow, 4 blue, 5 magenta, 6 cyan, 7 white. Then 8 is grey, 9 to 14 are
the bright versions of 1 to 6, and 15 is white. Colours 16 to 255 are the VERA's own.

### The pins: `/dev/gpio` (section 19.2)

| Typed | What it does |
|---|---|
| `echo out 2 >/dev/gpio/ctl` | Make pin 2 an output. `in 2` makes it an input again |
| `echo 1 >/dev/gpio/2`, `cat /dev/gpio/2` | Set pin 2 to 1, or read it as `0` or `1` |
| `cat /dev/gpio/ctl` | Each pin's direction and level. Every pin is an input when the Hydra starts |
| `cat /dev/gpio/ca1` | Wait for a press of a button wired to CA1 |

An input with nothing connected reads 1.

### Windows, time, tasks and variables

| Typed | What it does |
|---|---|
| `echo layout columns >/dev/wctl` | Show the group's windows side by side. The other layouts are `tabs`, `rows` and `grid` (section 15.5) |
| `echo my window >/dev/label` | Give your window a name |
| `cat /dev/consctl` | Your window's settings, its number and its size (section 15.4) |
| `echo 2026-10-12 09:41:00 >/dev/time` | Set the date and time (section 19.5). `date 2026-10-12 09:41` does the same |
| `ls /proc`, `cat /proc/1/status` | List the tasks, or show task 1's name, state, parent, time and note group (section 19.8) |
| `cat /proc/1/fd` | Task 1's current directory, then the files it has open |
| `echo stop >/proc/12/ctl` | Stop task 12 until `start`. `kill` ends it |
| `ls /env` | Your variables (section 19.7) |
| `cat /dev/kmesg` | The kernel's messages since the Hydra started |
