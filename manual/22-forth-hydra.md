# Chapter 22. Programming the Hydra in HyForth

Chapter 21 taught the Forth language. This chapter shows you how to use HyForth to work the Hydra: its files, the
terminal, the devices, sound, the screen and the big numbers. Most of it comes from **libraries**, which are sets of
words that HyForth loads when you ask for them.

> **IN THIS CHAPTER:** You'll use HyForth's libraries to work the Hydra's files, terminal, devices, sound and screen,
> and its big numbers. **You need:** Chapter 21. Each section leans on the chapter about its device (Chapters 15 to
> 17), which you can read alongside.

## 22.1 Libraries

HyForth's core is small. It has just the standard's Core words, and everything else is in libraries on the ROM disk,
in `/lib/forth`. As it starts, HyForth loads four of them, from `/lib/forth/startup.fs`. They're the Core Extension,
Exception, File Access and Programming-Tools word sets. The shell adds a fifth, `shell`. `libs` lists the libraries
that are loaded:

```session
0:/> libs
forth coreext exception file tools shell
```

`lib` *name* loads another. If that library is loaded already, it does nothing:

```session
0:/> lib hydra
0:/> libs
forth coreext exception file tools shell hydra
```

| Library | What it has |
|---|---|
| `coreext` | The Core Extension word set: `nip`, `tuck`, `?do`, `case`, `value`, `defer`, `:noname`, `pick` ... |
| `exception` | `catch` and `throw` |
| `file` | The File Access word set: files (section 22.3) |
| `tools` | The Programming-Tools word set: `.s`, `?`, `dump`, `see`, `words`, `[if]` ..., and `lib`, `libs`, `-lib` |
| `facility` | The terminal: the cursor, colours, keys and the time. Also structures (section 22.4) |
| `string` | Strings: `compare`, `search`, `/string`, `-trailing`, `substitute` ... |
| `search` | Word lists and the search order |
| `double` | Double-cell (32-bit) numbers: `d+`, `d.`, `2constant` ... |
| `memory` | `allocate`, `free`, `resize` |
| `locals` | Local variables: `{: a b -- c :}` |
| `events` | Waiting for keys, times and more, all at once (section 22.10) |
| `block` | Forth's blocks (section 22.11) |
| `hydra` | The Hydra's own words: system calls, commands, directories, banks, notes (section 22.9) |
| `numbers` | The Hydra's numbers: hundreds of digits, fractions, decimals, complex (section 22.8) |
| `sound` | Sound (section 22.6) |
| `bits` | `tbit`, `sbit`, `cbit`: testing, setting and clearing bits |
| `random` | Random numbers: `rand`, `random`, `rseed` |
| `disasm` | The disassembler: `disasm` (Chapter 32) |
| `asm` | Words written in assembly language: `code` ... `end-code` (section 31.21) |
| `native` | No words of its own. It makes what you define after it quicker (section 31.21) |
| `image`, `loadimage` | `save-image` and `load-image`: a loaded program kept in one file, for a quick start (section 22.12) |
| `args` | `argc` and `arg` by themselves (section 22.9) |
| `vera` | The Vera X's chip, taken over by a program (section 22.7) |
| `gpio`, `i2c`, `spi`, `clock`, `disk`, `cons`, `proc`, `pc`, `video` | The devices, in Forth (sections 22.5 to 22.7) |

`-lib` *name* hides a library's words again. Its code stays, for the words that use it. `require` *file* loads any
file of Forth just once. To have a library loaded every time HyForth starts, put your own `startup.fs` in
`/sd/0/lib/forth` (`mkdir -p /sd/0/lib/forth` makes the directory). Make it a copy of the ROM disk's, with more
`require` lines.

## 22.2 Running commands

The `hydra` library has words that run commands, and other programs, from Forth:

| Word | Stack | What it does |
|---|---|---|
| `sh` | ( *c-addr u* -- *status* ) | Runs a command line with rc, and waits. Leaves its status (0 for success) |
| `run` | ( *c-addr u* -- *status* ) | Runs a program and its arguments (without rc), and waits |

The shell library has more. These are the shell words of section 10.15 that a program uses, with their stack
diagrams:

| Word | Stack | What it does |
|---|---|---|
| `sh-out` | ( *c-addr u* -- *c-addr2 u2* ) | Runs a command line, and gives its output as a string |
| `spawn` | ( *c-addr u* -- *task* ) | Starts a program and its arguments (without rc, as `run` does), and doesn't wait. Leaves its task |
| `wait` | ( *task* -- ) | Waits for it to end |
| `status` | ( -- *n* ) | The status of the last command (0 for success) |
| `exits` | ( *n* -- ) | Leaves HyForth with status *n* |
| `sh-open` | ( *c-addr u* -- *task fileid* ) | Starts a command line, and doesn't wait. Its output is read from *fileid* as it comes (section 22.10) |
| `output-of` | ( *xt* -- *c-addr u* ) | Runs a Forth word, and gives what it printed as a string |
| `piped` | ( *xt c-addr u* -- ) | Sends what a word prints into a command line's input |
| *xt* `|` *command* | ( *xt* -- ) | The same, typed at the prompt. The rest of the line is the command |
| `getenv` | ( *c-addr u* -- *c-addr2 u2* ) | An environment variable's value |
| `setenv` | ( *c-addr u c-addr2 u2* -- ) | Sets an environment variable |
| `unsetenv` | ( *c-addr u* -- ) | Removes an environment variable |
| `prompt`, `prompt2` | ( *c-addr u* -- ) | Sets the prompt's format (section 10.15), or the second prompt's, which shows while you type a definition |

<!-- session
lib hydra
-->

```session
0:/> s" ls /nothing" sh .
ls: /nothing: not found
1
0:/> s" /bin/echo hi there" run drop
hi there
0:/> s" date" sh-out type
2026-10-12 09:41:23
0:/> : hi ." Hello" cr ." there" cr ;
0:/> ' hi | wc -l
      2
0:/> s" color" s" green" setenv
0:/> echo $color
green
```

`'` ("tick") gives a word's **execution token**, or *xt*. It's a number that stands for the word, so that another
word can run it.

## 22.3 Files

The File Access words work on any file, whether it's on a disk, a device or `/pc`. You open a file with a **file
access method**: `r/o` (read only), `w/o` (write only) or `r/w` (both). Opening it gives a **file id**, which the
other words use. Each word that can fail leaves an **ior**. That's 0 for success, or an error number, which `throw`
turns into an error.

| Word | Stack | What it does |
|---|---|---|
| `open-file` | ( *c-addr u fam* -- *fileid ior* ) | Open a file |
| `create-file` | ( *c-addr u fam* -- *fileid ior* ) | Make a new file (or empty an old one), and open it |
| `close-file` | ( *fileid* -- *ior* ) | Close it |
| `read-file` | ( *c-addr u1 fileid* -- *u2 ior* ) | Read up to *u1* bytes. *u2* is how many came (0 at the end) |
| `read-line` | ( *c-addr u1 fileid* -- *u2 flag ior* ) | Read a line. *flag* is false at the end of the file |
| `write-file` | ( *c-addr u fileid* -- *ior* ) | Write bytes |
| `write-line` | ( *c-addr u fileid* -- *ior* ) | Write a line, and a new line |
| `file-size` | ( *fileid* -- *ud ior* ) | Its length, a double number |
| `file-position`, `reposition-file` | ( *fileid* -- *ud ior* ), ( *ud fileid* -- *ior* ) | Where reading or writing happens next |
| `delete-file` | ( *c-addr u* -- *ior* ) | Remove a file |
| `rename-file` | ( *c-addr1 u1 c-addr2 u2* -- *ior* ) | Rename one |
| `bin` | ( *fam* -- *fam* ) | Read and write bytes, as they are |
| `compressed` | ( *fam* -- *fam* ) | Make a compressed file (section 16.8): `w/o compressed create-file` |

This writes a file:

```session
0:/> s" /ram/out.txt" w/o create-file throw constant g
0:/> s" first line" g write-line throw
0:/> s" second line" g write-line throw
0:/> g close-file throw
0:/> cat /ram/out.txt
first line
second line
```

This reads one, a line at a time. The definition is long, so it's typed over several lines. HyForth's second
prompt, a tab, shows that the definition isn't finished.

```session
0:/> create buf 80 allot
0:/> : show-file ( c-addr u -- )
        r/o open-file throw >r
        begin buf 80 r@ read-line throw while
        buf swap type cr
        repeat drop r> close-file throw ;
0:/> s" /rom/lib/shell" show-file
/bin/forth -l
```

The `hydra` library adds words for directories. `open-dir` ( *c-addr u* -- *dirid ior* ) opens one. `read-dir`
( *c-addr u1 dirid* -- *u2 flag ior* ) reads its next name, and `close-dir` ( *dirid* -- *ior* ) closes it. There
are also `=mkdir`, `get-dir` and `set-dir`.

## 22.4 The terminal

The `facility` library has the words for the terminal's screen and keys. They send the escape sequences of section
15.7 for you:

| Word | Stack | What it does |
|---|---|---|
| `page` | ( -- ) | Clear the screen |
| `at-xy` | ( *col row* -- ) | Move the cursor (from 0, 0 at the top left) |
| `color`, `bgcolor` | ( *c* -- ) | Set the text's colour, or the background's (0 to 15) |
| `black` ... `white` | ( -- *c* ) | The colours: `black red green yellow blue magenta cyan white` |
| `bright` | ( *c* -- *c'* ) | A colour's bright version |
| `bold`, `dim`, `underline`, `blink`, `reverse`, `plain` | ( -- ) | Styles. `plain` turns them all off |
| `cursor-up` ... `cursor-left` | ( *n* -- ) | Move the cursor *n* places |
| `clear-line`, `clear-below` | ( -- ) | Clear the rest of the line, or of the screen |
| `cursor-on`, `cursor-off` | ( -- ) | Show or hide the cursor |
| `form` | ( -- *rows cols* ) | The window's size |
| `key?` | ( -- *flag* ) | Has a key been pressed? |
| `ekey` | ( -- *u* ) | Wait for a key, special keys too. Compare it with `k-up`, `k-f1` ... |
| `ms` | ( *u* -- ) | Wait *u* milliseconds |
| `time&date` | ( -- *sec min hour day month year* ) | The date and time |
| `beep` | ( -- ) | Ring the bell |

```text
lib facility
: at ( col row -- ) at-xy ;
: banner ( -- )
  yellow color blue bgcolor bold
  10 4 at ."  +--------------------+ "
  10 5 at ."  |   Hydra-16 Forth   | "
  10 6 at ."  +--------------------+ "
  plain ;
: bars ( -- ) 8 1 do i bgcolor 12 i 8 + at-xy 20 spaces loop plain ;
page banner bars 0 17 at-xy
```

<figure>
<img src="figures/forth-screen.svg" alt="A yellow-on-blue banner, and seven coloured bars below it">
<figcaption>Figure 22-1. The <code>facility</code> library's colours and cursor moves.</figcaption>
</figure>

## 22.5 The devices

The device libraries work the devices of Part Three through their files. So you don't need to remember the files'
names or commands.

**The pins: `lib gpio`** (section 19.2).

| Word | Stack | What it does |
|---|---|---|
| `gpio` | ( *pin* -- *level* ) | A pin's level, 0 or 1 |
| `gpio!` | ( *pin level* -- ) | Make a pin an output, and set it |
| `gpio-in`, `gpio-out` | ( *pin* -- ) | Make a pin an input, or an output |
| `gpio-port` | ( -- *byte* ) | All eight pins at once |
| `gpio-port!` | ( *byte* -- ) | Set all the outputs at once |
| `gpio-ddr!` | ( *byte* -- ) | Set all eight directions. A 1 in bit *n* makes pin *n* an output |
| `gpio-ca1!` | ( *rise?* -- ) | CA1 counts rises (true) or falls (false) |
| `gpio-ca2!` | ( *n* -- ) | Set CA2: 0 low, 1 high, -1 an input |
| `gpio-wait` | ( -- *count* ) | Wait for CA1's next change, and leave the number of changes so far |
| `gpio-state` | ( -- *c-addr u* ) | The `ctl` file's text |

With an LED on pin 2 (section 19.1), this flashes it ten times:

```text
lib gpio  lib facility
: flash ( -- ) 10 0 do 2 0 gpio! 250 ms 2 1 gpio! 250 ms loop ;
flash
```

If the LED is wired from +5 V to the pin, 0 lights it.

**The I²C bus: `lib i2c`** (section 19.3). `i2c-read` ( *addr reg c-addr u* -- ) and `i2c-write` ( *addr reg c-addr
u* -- ) read and write a chip's registers. `i2c-reg-size` ( *n* -- ) sets how many bytes a register's number has: 0,
1 or 2. `i2c-speed` ( *khz* -- ) sets the bus's speed. `i2c?` ( *addr* -- *flag* ) asks whether a chip is there, and
`i2c-devices` lists the chips that answer.

**SPI: `lib spi`** (section 19.4). `spi` ( *dev c-addr u* -- ) sends the bytes to SPI device *dev*, and puts what
the device sent back in their place. `spi-read` ( *dev c-addr u* -- ) reads bytes, and `spi-mode` ( *dev mode* -- )
sets mode 0 or 3.

**The clock: `lib clock`**. `set-date` ( *c-addr u* -- ) sets the date and time, given as text like `2026-10-12
09:41:00`. `rtc` ( -- *c-addr u* ) says whether there's a time chip. To read the clock, use `time&date`, in
`facility`.

**The disks: `lib disk`**. `disk-ctl` ( *disk* -- *c-addr u* ) gives the text of a disk's control file, and
`disk-cmd` ( *c-addr u disk* -- ) sends a disk a command. `disk-start` and `disk-stop` ( *disk* -- ) start a card
again, or stop a RAM disk. `cards` ( -- *mask* ) says which SD cards are there, with bit *n* for SPI device *n*. A
disk is named by its character, as in `char 0 disk-ctl type`.

**The windows: `lib cons`**. `window` ( -- *n* ) is this window's number, and `windows` ( -- *c-addr u* ) lists
them all. `new-window` and `new-group` ( *c-addr u* -- ) open a window running a command line. `show-window` ( *n*
-- ) shows one. `window-label`, `window-status` and `window-ctl` ( *c-addr u* -- ) set the window's label or its
status line, or send its `wctl` a command.

**The tasks: `lib proc`**. `task-args`, `task-cwd`, `task-env`, `task-ns` and `task-regs` ( *task* -- *c-addr u* )
read a task's `/proc` files. `task-mem` ( *task addr c-addr u* -- ) reads its memory, and `task-ram` ( *task bank
offset c-addr u* -- ) reads its RAM banks. `slow` ( -- ) puts HyForth itself in slow mode (section 9.2), and `fast`
( -- ) brings it back to full speed. `slow?` ( -- *flag* ) is true in slow mode.

**The PC: `lib pc`**. `pc?` ( -- *flag* ) is true if the PC tool is there to serve `/pc`.

## 22.6 Sound

`lib sound` has a word for each of the sound driver's commands (section 17.3), and words for playing tunes:

| Word | Stack | What it does |
|---|---|---|
| `snd-patch` | ( *ch p* -- ) | Give channel *ch* patch *p* |
| `snd-note` | ( *ch n* -- ) | Play note *n* (60 is middle C) |
| `snd-off` | ( *ch* -- ) | Let it go |
| `snd-level` | ( *ch v* -- ) | The channel's volume, 0 to 127 |
| `snd-pan` | ( *ch pan* -- ) | Its speakers: 1 left, 2 right, 3 both |
| `snd-bend`, `snd-glide` | ( *ch n* -- ) | Bend its pitch, or glide to note *n* |
| `snd-drum` | ( *ch n* -- ) | Play General MIDI drum *n* |
| `snd-freq` | ( *ch hz* -- ) | Play a frequency (0 stops it) |
| `snd-wave` | ( *ch w width* -- ) | A PSG channel's wave |
| `snd-sens`, `snd-lfo`, `snd-noise`, `snd-reg` | | The LFO, the noise, a register (as `sndctl`'s commands) |
| `snd-volume` | ( *v* -- ) | The master volume, 0 to 200 |
| `snd-claim`, `snd-release` | ( *mask* -- ) | Claim or release channels 0 to 7, with bit *n* for channel *n*. `snd-claim-psg` and `snd-release-psg` do it for 8 to 23 |
| `snd-writes` | ( *c-addr n* -- ) | Write *n* pairs of bytes to the YM2151, a register and its value each, all at once |
| `snd-reset` | ( -- ) | Silence everything |
| `note-of` | ( *c-addr u* -- *n* ) | A note's number from its name: `s" A4" note-of` is 69 |
| `tune` | ( *c-addr u ch tempo* -- ) | Play a tune of note names and their beats |
| `snd-mml` | ( *ch c-addr u* -- *status* ) | Play a line of MML (section 17.6) |
| `snd-chord` | ( *ch c-addr u* -- *status* ) | Play a chord |
| `snd-play` | ( *c-addr u times* -- *status* ) | Play a song file *times* times (0 plays it until <kbd>CTRL</kbd>-<kbd>C</kbd>) |

```session
0:/> lib sound
0:/> s" A4" note-of .
69
0:/> 0 0 snd-patch
0:/> s" C4 1 D4 1 E4 1 C4 1" 0 120 tune
```

A tune is note names and beats. `C4 1` is middle C for one beat, and a `-` is a rest. `0 120` plays the tune on
channel 0, at 120 beats a minute.

## 22.7 The screen

With a Vera X, `lib video` draws on the screen (section 18.4):

| Word | Stack | What it does |
|---|---|---|
| `bitmap` | ( *width depth* -- ) | A bitmap under the text. It's 320 dots across with 1, 2, 4 or 8 bits a dot, or 640 across with 1 or 2 |
| `bitmap-off` | ( -- ) | No bitmap |
| `text-off`, `text-on` | ( -- ) | The text hidden, so the bitmap is seen alone; shown again |
| `pen` | ( *colour* -- ) | The colour to draw in |
| `plot` | ( *x y* -- ) | A dot |
| `line`, `box`, `bar` | ( *x0 y0 x1 y1* -- ) | A line, a rectangle, a filled rectangle |
| `circle`, `disc` | ( *x y r* -- ) | A circle, a filled circle |
| `clear` | ( -- ) | Clear the bitmap (the `clear` program, which clears the text, is then `% clear`: Chapter 13) |
| `text` | ( *x y c-addr u* -- ) | Write text on it |
| `border` | ( *colour* -- ) | The border's colour |

It has **turtle graphics** too, like the Logo language. An imaginary turtle, carrying a pen, walks around the screen.
`cs` clears the screen, and puts the turtle in the middle, facing up, with its pen down. `home` puts it there without
clearing the screen. `fd` ( *n* -- ) walks it forward *n* dots, drawing a line, and `bk` ( *n* -- ) walks it backward.
`rt` and `lt` ( *degrees* -- ) turn it right and left. `pu` lifts its pen up, and `pd` puts it down. `heading` ( --
*degrees* ) reads the way it faces, and `seth` ( *degrees* -- ) sets it.

The console's text stays on top of the picture. At the serial terminal, `text-off` hides the screen's, so the picture
is seen alone, and `text-on` brings the text back. At the screen itself, leave `text-off` out, and type `page` first
instead. With its text off, you can't see what you type there:

```text
lib video
320 8 bitmap  text-off
: square ( n -- ) 4 0 do dup fd 90 rt loop drop ;
: flower 36 0 do i 16 mod 1+ pen 60 square 10 rt loop ;
cs flower
```

<figure>
<img src="figures/forth-flower.png" alt="Thirty-six squares in many colours, each turned ten degrees from the last, making a flower">
<figcaption>Figure 22-2. Turtle graphics: thirty-six squares make a flower.</figcaption>
</figure>

For programs that need more, `lib video` reaches the VERA itself:

* `vpoke` ( *addr bank c* -- ) and `vpeek` ( *addr bank* -- *c* ) write and read a byte of video RAM. *bank* is the
  address's 17th bit. `vram!` and `vram@` ( *addr bank c-addr u* -- ) move several bytes.
* `palette!` ( *index rgb* -- ) sets a colour, given as $RGB with 4 bits each.
* `sprite!` ( *n c-addr* -- ), `sprite-at` ( *n x y* -- ) and `sprite-off` ( *n* -- ) work the sprites.
* `vsync` ( -- ) waits for the next frame, and `mouse` and `mouse-wait` ( -- *x y buttons* ) read the mouse.
* `held?` ( *char* -- *flag* ) says whether a key is being held down on the Vera X's keyboard (section 18.9), as in `char z held?`. The
  arrows are 128 up, 129 down, 130 right and 131 left. `keys` ( -- *mods c-addr u* ) gives all the keys that are down.

A game that needs every bit of speed can take the chip over (section 18.6). `lib vera` has the words for that: `vera-claim` takes it,
`vera-release` gives it back, and Appendix A lists the rest.

## 22.8 Big numbers

Forth's own numbers are 16-bit cells. `lib numbers` brings in all of Chapter 20's numbers: integers of hundreds of
digits, fixed decimals, fractions and complex numbers. They live on a stack of their own, called the **number stack**.
The words that work on them have an `n` in front of Forth's name, such as `n+`, `n*`, `n.` and `ndup`. In the stack
diagrams, `N:` shows the number stack.

With the library loaded, any number that Forth can't fit in a cell goes on the number stack. That includes `2/3`,
`1.25`, `#xFF`, `2i` and `100000000000000000000`. `s>n` moves a cell from Forth's stack to the number stack, and
`n>s` moves one back.

```session
0:/> lib numbers
0:/> 2/3 n.
2/3
0:/> 1/3 1/6 n+ n.
1/2
0:/> 100 s>n 10 s>n npow n.
100000000000000000000
0:/> 7 s>n 2 s>n n/ n.s
<1> 7/2
```

> **NOTE:** Load the library before you type one of its numbers. Without it, the shell takes a line that starts
> with `2/3` for a command, not for Forth, and hands it to rc.

The math functions are `nsqrt`, `nexp`, `nlog`, `nsin`, `ncos`, `ntan`, `natan` and `npi`. They work to the
precision in the variable `digits`, which is 12 unless you change it:

```session
0:/> lib numbers
0:/> 50 digits ! 2 s>n nsqrt n.
1.4142135623730950488016887242096980785696718753769
```

They take complex numbers too, as Chapter 20 shows. `3-4i nabs n.` prints 5, and `-3+4i nsqrt n.` prints `1+2i`.

`set-base` ( *c-addr u* -- ) sets the base for all numbers, with any base string from Chapter 20. For example,
`s" b" set-base` works in binary. Appendix A lists all the library's words.

## 22.9 The Hydra library

`lib hydra` has HyForth's words for the Hydra's system.

**System calls.** Each of HydraOS's **system calls** (Appendix K) has a word named `sys-` and the call's name, such as
`sys-getpid`, `sys-ticks` and `sys-open`. Only the calls that Appendix K marks *Not in the languages* have none. Each
word takes the call's inputs from the stack, in the order that Appendix K lists them, with the first deepest. It
leaves the call's outputs. A call that can fail leaves an ior on top too. You give a file name as a zero-terminated
string, which `>z` ( *c-addr u* -- *z-addr* ) makes.

```session
0:/> lib hydra
0:/> sys-getpid .
1
```

This shell is task 1.

`require hydra.fs` brings in the system's constants and error codes too, as Forth constants with the names Appendix K
uses, in small letters: `o_rdwr`, `e_noent` and the rest.

**Arguments.** In a script (section 21.16), `argc` ( -- *n* ) is how many arguments it was given, counting its own
name. `arg` ( *n* -- *c-addr u* ) is one of them, and `0 arg` is the script's name. If these two are all that a script needs
from this library, use `lib args` instead. It has nothing else in it, so it leaves more room for the script.

**Banks.** `bank!` ( *bank* -- ) puts one of the task's RAM banks at `bank-window` ($8000), and `bank@` ( -- *bank* )
says which bank is there. `seg-bank!` ( *seg n* -- *ior* ) puts a shared segment's bank there. HyForth keeps compiled
words in RAM banks of its own. So a word that changes the bank must be compiled with `false code-banks` first. Six more words reach
a bank from anywhere, with no such trouble. `bank-@` ( *bank offset* -- *x* ) and `bank-!` ( *x bank offset* -- ) read and write a
number, `bank-c@` and `bank-c!` a byte, and `bank-read` and `bank-write` ( *c-addr u bank offset* -- ) several bytes.

**Notes.** `note` ( *task n* -- ) sends a task a note, and `note-group` ( *group n* -- ) sends one to every task in a
note group. `on-note` ( *xt* -- ) gives a word to handle the notes that come to HyForth.

**Machine code.** `sys` ( *addr a x y* -- *a x y p* ) calls machine code at *addr*, with the processor's A, X and Y
registers set. It gives back the registers, and the processor's flags, as they are afterwards (Chapter 31).

**Odds and ends.** `ctl` ( *c-addr1 u1 c-addr2 u2* -- ) writes the text *c-addr2 u2* to the file *c-addr1 u1*, as
`echo` does. For example, `s" /dev/sd/0/ctl" s" sync" ctl`. `pause` ( -- ) lets the other tasks have a turn, and
`ior>text` ( *ior* -- *c-addr u* ) gives an error's message.

## 22.10 Waiting for several things: events

`key` waits for a key, and `ms` waits for a time. An egg timer has to wait for both at once: for the next second, and
for your finger on a key, whichever comes first. While it's in `key`, it can't count the seconds; while it's in `ms`,
it doesn't see the keys.

Something that happens while a program waits is an **event**: a key pressed, a time come. The `events` library turns
the waiting round. You say which word to call for each event, and that word is the event's **handler**. Then
`run-events` does all the waiting, and calls each handler as its event comes.

The simplest events are times. `every` ( *xt ms* -- *timer* ) calls a word again and again, every *ms* milliseconds,
and `after` ( *xt ms* -- *timer* ) calls one once, that long from now:

<!-- session-script
lib events
: tick ( -- ) ." tick " ;
: ding ( -- ) ." ding!" cr stop-events ;
: wait ( -- ) ['] tick 1000 every drop  ['] ding 3500 after drop  run-events ;
wait
!wait 16
-->

```session
0:/> lib events
0:/> : tick ( -- ) ." tick " ;
0:/> : ding ( -- ) ." ding!" cr stop-events ;
0:/> : wait ( -- ) ['] tick 1000 every drop  ['] ding 3500 after drop  run-events ;
0:/> wait
tick tick tick ding!
```

`stop-events` is what ends `run-events`. Each timer has a number, for `cancel` ( *timer* -- ) to stop it by; this
program doesn't need them, so it `drop`s them. (`[']` is `'` for use inside a definition.)

Here's the whole egg timer, with keys as well as time. Pressing <kbd>+</kbd> gives the egg ten more seconds, and
<kbd>q</kbd> gives up:

<!-- listing samples/egg.fs -->

```text
\ egg.fs - an egg timer, in HyForth: + adds ten seconds, q stops it
lib events  lib facility

variable left  10 left !

: tick ( -- )                   \ A second has gone
  -1 left +!  left @ .
  left @ 0= if cr ." Ding!" beep cr stop-events then ;

: typed ( source key -- )       \ A key has been pressed
  nip case
    [char] + of 10 left +! ." +10 " endof
    [char] q of cr ." Stopped." cr stop-events endof
  endcase ;

' tick 1000 every drop
' typed keys ev-press on-event
run-events
```

Run it, and press <kbd>+</kbd> after two seconds:

<!-- session-shown
cd /ram
!file samples/egg.fs
---
forth egg.fs
!wait 12
!raw +
!wait 75
-->

```text
/ram> forth egg.fs
9 8 +10 17 16 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0
Ding!
```

* `' typed keys ev-press on-event` says: when there's a press at the keys, call `typed`. `on-event` ( *xt source event*
  -- ) wants the event's **source**, which is where it comes from, and its name.
* A handler finds two cells on the stack: the source, and the event's **data**, which is whatever there is to know
  about it. For a key, that's the character, just as `key` would give it. `typed` has no use for the source, so `nip`
  throws it away.
* A timer's word is given nothing, and leaves nothing.
* No part of the program asks "is it time yet?" over and over. In `run-events` it takes no processor time at all until
  something happens, so the Hydra's other tasks go at full speed.

| Word | Stack | What it does |
|---|---|---|
| `on-event` | ( *xt source event* -- ) | Call the word when that source's event comes (source `true`: any source's) |
| `off-event` | ( *source event* -- ) | Don't any more |
| `after`, `every` | ( *xt ms* -- *timer* ) | Call the word once, or again and again (*ms* is 65,535 at most) |
| `cancel` | ( *timer* -- ) | Stop that timer |
| `run-events` | ( -- ) | Wait, and call the handlers, until `stop-events`, or until nothing more can come |
| `run-events-for` | ( *ms* -- ) | The same, but for that long at most |
| `stop-events` | ( -- ) | End `run-events`, as soon as this handler has finished |
| `clear-events` | ( -- ) | Forget every handler and every timer |
| `await-event` | ( *ms source event* -- *data flag* ) | Wait for one event, in the middle of a word (below) |
| `event:` | ( "name" -- ) | Make an event of your own |
| `signal` | ( *data source event* -- ) | Say that it has happened |

Timers and handlers stay when `run-events` ends. If you're trying things at the prompt, `clear-events` gives you a
fresh start.

**Waiting in one place.** `await-event` waits for a single event, or until the time is up, and says which it was. Its
handlers and timers go on meanwhile:

<!-- session-script
lib events
: ask ( -- flag ) ." Quick! Press a key. " 2000 keys ev-press await-event nip ;
: quick ( -- ) ask if ." Well done." else ." Too slow!" then cr ;
quick
!wait 10
-->

```session
0:/> lib events
0:/> : ask ( -- flag ) ." Quick! Press a key. " 2000 keys ev-press await-event nip ;
0:/> : quick ( -- ) ask if ." Well done." else ." Too slow!" then cr ;
0:/> quick
Quick! Press a key. Too slow!
```

**Events of your own.** Parts of a program can tell each other that something has happened, with no need to know who's
listening. `event:` makes a name for it. The source can be any number you like, such as the number of a door:

```session
0:/> lib events
0:/> event: opened
0:/> : creak ( door x -- ) drop ." Door " . ." creaks." cr ;
0:/> : greet ( door x -- ) 2drop ." Who's there?" cr ;
0:/> ' creak true opened on-event  ' greet 1 opened on-event
0:/> 0 2 opened signal  0 1 opened signal  run-events
Door 2 creaks.
Door 1 creaks.
Who's there?
```

`signal` doesn't call the handlers itself. It puts the event in a line, and `run-events` takes them from there in
order. When the line is empty and there's no timer, key, file or note to wait for, nothing more can come, and
`run-events` ends by itself.

**A long job, a piece at a time.** Events of your own go in **rounds**. First come the ones that are waiting now, in
order, and then the ones that their handlers have signalled. Between two rounds, a timer, a key or a file gets its
turn. So a handler can do a little of a long job, and then signal its own event again to do some more. Nothing else is
kept waiting.

**Files and commands.** An open file is a source too, if it's a pipe or a device's. Its event `ev-ready` says that
something has come. What came has been read already. It's at `ev-buf`, and the event's data says how many bytes there
are, 128 at most. At the end of the file the data is 0, and that's the last time. It goes well with `sh-open` (section
22.2), which starts a command line and gives you a file to read its output from, while the command is still running.
(`sh-out` makes you wait until it's all there.)

```session
0:/> lib events
0:/> variable job
0:/> : ended ( file -- ) close-file drop  job @ wait  stop-events ;
0:/> : got ( file n -- ) ?dup if nip ev-buf swap type else ended then ;
0:/> s" echo one; sleep 1; echo two" sh-open  ' got over ev-ready on-event  drop job !
0:/> run-events
one
two
```

`sh-open` leaves the command's task and the file. When the output has ended, `ended` closes the file and waits for the
task, as you do after `spawn`.

**When something goes wrong.** An error in a handler ends `run-events`, as it would end any word. If you'd rather deal
with it, ask for the event `ev-error` of the same source: its data is the error's number. <kbd>CTRL</kbd>-<kbd>C</kbd>
stops the program as usual, unless you ask for that too. It's a note (section 9.5), and notes are events: the source is
the note's number, 1 for <kbd>CTRL</kbd>-<kbd>C</kbd>, and the event is `ev-note`.

**More to read.** Two bigger programs are on the SD card, in `/sd/0/sample/events`. `metro.fs` is a metronome with keys
to change its speed, and `stamp.fs` puts the time before each line of a command's output. Run one with `forth` and its
path.

> **TRY THIS:** Make the egg timer pause when you press the space bar, and go on when you press it again. (Keep the
> timer's number in a variable. To pause, `cancel` it.)

## 22.11 Blocks

Forth's oldest way of keeping programs is the **block**, a numbered 1K piece of a disk, shown as 16 lines of 64
characters. `lib block` brings blocks back. `s" /sd/0/my.blk" open-blocks` chooses a file of blocks. `list` ( *u*
-- ) shows block *u*, `load` ( *u* -- ) runs it, and `thru` ( *u1 u2* -- ) runs several. `block` ( *u* -- *addr* ),
`update`, `save-buffers` and `flush` work on blocks as memory. Files are easier to edit, but blocks are part of
Forth's history, and many old Forth programs come as blocks.

## 22.12 Quick starts: images

Each time you run a Forth program, HyForth reads its source and compiles it again. For a small program, that's over in a
moment. A game made of many files can take nearly eight seconds. An **image** is a way round that. It's one file with everything that you've
loaded and defined, already compiled, and it starts the same game in less than three.

`save-image` ( *xt c-addr u* -- *ior* ), from the `image` library, makes one. It takes the word that the program starts with, and a name
for the file. Here it is with `fizz.fs` from section 21.17:

<!-- session
cd /ram
!file samples/fizz.fs
-->

```session
/ram> include /ram/fizz.fs
/ram> : game ( -- ) 15 fizzbuzz ;
/ram> lib image
/ram> ' game s" /ram/fizz.img" save-image .
0
/ram> /ram/fizz.img
1 2 Fizz 4 Buzz Fizz 7 8 Fizz Buzz 11 Fizz 13 14 FizzBuzz
```

The 0 means that it worked. An image is a script too, so you run it by its name.

**An image belongs to its source.** If you change `fizz.fs`, the image is out of date, and HyForth won't run it:

<!-- session
cd /ram
!file samples/fizz.fs
include /ram/fizz.fs
: game ( -- ) 15 fizzbuzz ;
lib image
' game s" /ram/fizz.img" save-image .
-->

```session
/ram> echo ': extra ;' >>/ram/fizz.fs
/ram> /ram/fizz.img
/ram/fizz.img:2: image: its source has changed
```

Load the program again, and save a new one. The same goes for an image made with another version of HydraOS. So always keep the
source, and think of the image as something that you can make again at any time.

There are three things to watch for:

* **Use whole paths.** HyForth looks for the source files under the names that you loaded them with. After `include fizz.fs`, the image
  works only when you're in that same directory. After `include /ram/fizz.fs`, it works from anywhere.
* **Open things when the program starts, not while it loads.** An image can't hold an open file, memory from `allocate`, or a RAM bank
  that the program asked for. `save-image` leaves -2 if there are any, and `throw` shows you which. So open files in the word that the program starts
  with.
* **Shake the dice again.** The `random` library picks its starting point as it loads, and the image keeps it. So a game would
  throw the same dice every time. To stop that, start with `sys-ticks 0 rseed`. (`sys-ticks` is in the `hydra` library.)

To start an image from inside a program, load `loadimage`. `load-image` ( *c-addr u* -- *ior* ) puts the image in the place of
everything that's running. If it can't, the program goes on with an ior on the stack, and can load its source instead.
