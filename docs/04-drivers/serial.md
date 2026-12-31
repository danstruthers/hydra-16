# The consoles

A **console** is where you type at the Hydra: a terminal on the serial port, or the Vera X's screen and keyboard.  This
chapter is the drivers that serve them, and the serial port.  There are two drivers:

* **`ser`**, the base's (`base/modules/ser/ser.s`): the serial port as a console, as bare as one can be.
* **`cons`**, HydraOS's (`hydra-os/modules/cons/`): the same files and more: **windows**, each a whole console, a VT100
  screen kept for each, and `/pc`, a folder on the PC over the same line.  With a Vera X it runs **twice**, a task
  each: once for the serial port and once for the screen
  ([below](#two-consoles-the-serial-port-and-the-screen)).

The serial port's driver, whichever it is, owns the ACIA and VIA timer 2.

Both are built on the same serial layer (`base/lib/serial.inc`: the rates, the send ring, timer 2's pacing), and
`ser`'s files are a part of `cons`'s, so a program written for the base runs on HydraOS unchanged.

## Contents

1. [The serial line](#the-serial-line)
2. [The console's files](#the-consoles-files)
3. [Reading a line: cooked mode](#reading-a-line-cooked-mode)
4. [Raw mode and keys](#raw-mode-and-keys)
5. [Notes from the keyboard](#notes-from-the-keyboard)
6. [Windows](#windows): groups, the keys, tiles, the scrollback, the cut buffer
7. [The chrome: the bar, headers and footers](#the-chrome-the-bar-headers-and-footers)
8. [A window's screen, and its size](#a-windows-screen-and-its-size)
9. [Two consoles: the serial port and the screen](#two-consoles-the-serial-port-and-the-screen)
10. [/pc: a folder on the PC](#pc-a-folder-on-the-pc)
11. [9P: the PC mounts the Hydra](#9p-the-pc-mounts-the-hydra)
12. [How it works](#how-it-works)

---

## The serial line

* **9600 baud, 8 data bits, no parity, 1 stop bit**, as the system starts, with XON/XOFF flow control in `cons`
  (below).  The rates are 300, 600, 1200, 2400, 4800, 9600, 19200 and 115200
  ([the ACIA](../02-hardware/devices.md#the-acia-65c51-and-the-serial-port)): `echo b115200 >/dev/serctl`, then set
  the terminal to match (till the reset; [`setup speed`](../07-tools.md#the-system) keeps it).  `cat /dev/serctl` says the rate (`ser`'s, the rate alone); `cons`'s says the flow control
  too (`x1`, `x0`), then two lines of counts for chasing an unreliable line: `/pc`'s requests, and how many of their
  replies were cut short, unanswered or damaged, how many requests the PC had damaged (its NAK), and how often the PC
  was given up; and the ACIA's receive **overruns** (the system was late taking a byte: another came first) and
  **framing errors** (noise, or a rate the terminal doesn't match; a parity error counts as one), and the bytes
  **dropped** because the receive ring was full (nothing was reading, and the terminal didn't stop).  The PC tool's
  Ctrl-A s has the PC's side: the frames from the Hydra that came damaged or stopped part-way, and the replies it was
  asked for again.  An `unanswered` here with a reply `asked for again` there is a reply that was lost or late on its
  way to the Hydra; with a frame `stopped part-way` there, a request cut short on its way to the PC.
* **Every byte sent is paced** by VIA timer 2: a character's time and a margin (two idle bits at 115200, one at the
  other rates), so the MAX232's edges never lose a character.  The ACIA's own clock, Y2 (1.8432 MHz), makes every
  rate exact, and timer 2 counts the VIA's steady 7.16 MHz, so the pacing doesn't change with W7.  (On a 1.8D board the
  ACIA's clock is OSC/8, 1.78977 MHz, so its rates are 2.9% slow, and the VIA counts the CPU's 3.58 MHz.)
* **Bytes received** go into a 256-byte ring as they come (the ACIA's interrupt).  A byte that arrives when the ring is
  full is dropped; in `cons`, so is one that comes with an overrun, framing or parity error (counted: a damaged byte is
  no use).
* **Flow control** is XON/XOFF, `cons`'s (the base's `ser` has none).  With `x1`, as the system starts, the driver sends
  the terminal an XOFF ($13) when 96 bytes are unread in the ring, and an XON ($11) when a program has read them down
  to 32; the 159 bytes above the mark hold what the terminal sends before it has heard.  So a terminal set to XON/XOFF
  can paste any amount.  A terminal stopped for five seconds with nothing read is sent an XON anyway, since a stopped
  terminal holds a Ctrl-C back too.  `x0` turns it off; `/dev/ser` (`xmodem`'s) sends and receives every byte as it
  is, with no XON or XOFF added; `/pc`'s frames stuff their $11 and $13 bytes.
* **Not RTS/CTS**, though the board wires both to the DE-9: the 65C51 turns its transmitter off, at once, whenever its
  ~RTS is high (the R65C51's data sheet, its command register), so the Hydra couldn't hold the terminal back without
  going silent itself, its echo too.  The drivers keep ~RTS low, so the terminal's CTS is always on; the terminal's
  RTS still reaches the ACIA's ~CTS through J4 ([the ACIA](../02-hardware/devices.md#the-acia-65c51-and-the-serial-port)).
  Set the terminal to XON/XOFF, not to hardware flow control.
* **Any terminal** works: a VT100 or xterm emulation, PuTTY, Tera Term, `screen`, `minicom`.  The PC tool
  (`hydra-os/pc/hydrapc.js`) is a terminal that also serves `/pc` ([below](#pc-a-folder-on-the-pc)).

---

## The console's files

`#c` for the serial port's console, `#k` for the screen's, bound at `/dev` (the screen's has no `ser`, `serctl` or
`ser9p` of its own):

| File | `ser` | `cons` | What it is |
| :--- | :---: | :----: | :--------- |
| `cons` | yes | yes | The console: a read gets a line (or keys, raw), a write goes to the terminal |
| `consctl` | yes | yes | Its mode: `rawon`, `rawoff`, `group`; `cons` adds the key modes, `unread`, scrolling, the terminal's size, `wake` ([below](#woken-by-a-key)) |
| `ser` | yes | yes | The serial port, raw: bytes in and out as they are |
| `serctl` | yes | yes | The rate: `b300` ... `b115200`, and reads as it; `cons` adds the flow control, `x1`, `x0`, and reads with it and the counts (above) |
| `ser9p` | | yes | The line's 9P: a read gets the T-message the PC sent, a write sends the R-message back; one opener ([below](#9p-the-pc-mounts-the-hydra)) |
| `wctl` | | yes | The windows: new ones, which is shown, their chrome, layouts, the keys |
| `label` | | yes | The window's title |
| `wnew` | | yes | A read waits for Ctrl-] c, makes a window, and gives its number (init's) |
| `kbdin` | | yes | A write is typed into the window as keys |
| `kbin` | | yes | The console's keyboard: on `#k`, the Vera X's keys and mouse, written by `kdev` |
| `text` | | yes | The window's scrollback and screen, as text |
| `snarf` | | yes | The cut buffer, shared by all the console's windows |

In `cons`, each window has its own: `#c2/cons` is window 2's console, `#c/cons` window 0's.  A shell in window 2 has `#c2`
bound at `/dev`, so its `/dev/cons` is its own window's.  On the screen the same goes for `#k`: `#k2/cons`.

---

## Reading a line: cooked mode

A read of `cons` gets **a line**, edited at the console before the program sees it:

| Key | What it does |
| :-- | :----------- |
| Backspace, Delete | Rub out a character |
| Left, Right, Home, End (Ctrl-A, Ctrl-E) | Move in the line (`cons`) |
| Up, Down | The lines typed before (`cons`): each window's last 512 bytes of them, a line the same as the one before it once |
| Ctrl-U | Rub out the line |
| Enter | Send the line (it ends with an LF; CR, LF or CR LF from the terminal are one end) |
| Ctrl-D | On an empty line: the end of the input (a read of 0) |

Each key is echoed as it's typed.  A line longer than the window's row wraps onto the next rows.  A write to `cons` goes
to the terminal, each LF as CR LF.

---

## Raw mode and keys

Writing **`rawon`** to `consctl` turns line editing off: a read gets each key as it comes, with no echo.  Raw mode lasts
until the last fd open on `consctl` closes (Plan 9's way), so a program opens `consctl`, writes `rawon`, and keeps it
open while it wants raw keys.  `rawoff` turns it off.

A program that starts others closes `consctl` when it goes back to lines, and before it starts one, as the shells do.  An
fd it kept would leave the console raw after a program that had asked for `rawon` (`textsurf`) had ended, and the
program that kept it would wait for a line that never comes.

In `cons`, **`unread 104 105`** puts keys back: their codes, as a raw read gives them (four at most), the first of them the next key read, ahead
of any typed since.  It's for a program that reads keys raw to look for some of them, and leaves the rest to the next
line read or the next program: BASIC does so with its [events](../06-languages/hybasic.md#events).  A window keeps 127 keys; when it's
full, one put back takes the place of the last one typed.

`cons` can give a raw reader's keys three ways (a `consctl` command):

* **`keys hydra`** (as it starts): the cursor and function keys as **one code each** (`KEY_UP`, `KEY_F1` ...: the
  constants are in `hydra.inc`), and `KEY_RESIZE` when the window's size changes.  An Escape alone is a key of its own
  once a moment passes with nothing after it.
* **`keys vt`**: the keys as a VT100 sends them, escape sequences and all, following the window's modes (cursor keys,
  keypad, VT52).  For programs that parse them themselves.
* **`keys mods`**: as `hydra`, plus a key the terminal sent with modifiers as `KEY_MOD`, the modifiers (1 Shift, 2 Alt,
  4 Ctrl), then the key.

The window's screen answers a program's queries into its keys, as a VT100 does (where the cursor is, what the terminal
is, its size: `CSI 18 t`).  With **`?1000`** set (and `?1006`), the mouse's presses and releases come as xterm's reports
too, at the window's cells.

### Woken by a key

A program that sleeps on a semaphore between its jobs (`SEM_WAIT`, a doorbell with a timeout) can have the window's
keys ring it: **`wake` *n*** to `consctl` makes `cons` release semaphore *n* (`SEM_RELEASE`) when keys come into the
window's queue, once for the keys it hands out at a time (none for keys the window's reader has already taken).  The
program wakes as a key comes, as it would for any other ring, and needn't look for keys every so often (a read with
`HY_O_NONBLOCK` each nap: a call of the console's a time).  Meanwhile the console's interrupt asks for a task switch
when a key comes in, so the keys are handed out at once, not at the next tick.  **`wake off`** stops it; like raw mode,
it lasts until the last fd open on `consctl` closes.  It works in either mode; a game's UI uses it (Dingus Quest Zero:
a line's first key seen as it's typed).

---

## Notes from the keyboard

In either mode, at any time:

* **Ctrl-C** sends the `interrupt` note to the shown window's note group: the program running stops, unless it catches it.
* **Ctrl-\\** sends `kill`, which nothing catches.

`consctl`'s **`group`** makes the window's notes go to the writer's note group: a shell does this for each command it
runs in the foreground.

---

## Windows

`cons` gives its one terminal **several consoles**: windows, Plan 9's way (rio's, on a text terminal), not Unix's job
control.  Each window is a whole console with its own `cons`, line editor, raw mode, note group and screen.  One window
is **shown**, and gets the keys; the others run on, their output kept on their screens, their reads waiting for keys.
Showing a window paints it on the terminal exactly as it was.

* **Up to 16 windows** on each console, as its RAM banks allow.  **Window 0** is the login shell's.  A window goes away when its program ends (its last `cons` closes),
  except window 0.
* **Groups**: each window belongs to a group, a shell session.  Ctrl-] c makes a new group with a shell in it; a window
  made by a program (`new-window`) joins that program's group.  Each group remembers the window it last showed.
* **`new-window [-g] [command]`** makes a window and shows it, running the command (or a shell); `-g` puts it in a group
  of its own.

### The keys

Every window key is **Ctrl-]** and then a key:

| Keys | What they do |
| :--- | :----------- |
| Ctrl-] 0 ... 9 | Show that window (windows 10 and up: from the list, Ctrl-] w) |
| Ctrl-] c | A new group, with a shell |
| Ctrl-] n, Ctrl-] p | The next or previous group |
| Ctrl-] Tab, Ctrl-Tab | The group's next window; Ctrl-] Shift-Tab, Ctrl-Shift-Tab, the previous |
| Ctrl-] and an arrow | The group's previous (up, left) or next (down, right) window |
| Ctrl-] w | The list of windows: a window's number, or the arrows and Enter, shows it |
| Ctrl-] s, Ctrl-] v | Split: a new window with a shell, tiled below or beside |
| Ctrl-] z | Zoom: a tiled group's focus alone, or tiled again |
| Ctrl-] \[, Shift-PgUp | The scrollback ([below](#the-scrollback-and-the-cut-buffer)) |
| Ctrl-] y | Paste the cut buffer |
| Ctrl-] h | Hold the window's output (the VT100's No Scroll), until Ctrl-] h again |
| Ctrl-] x | A hangup note to the window's group |
| Ctrl-] ? | The keys, in a popup |
| Ctrl-] Ctrl-] | A Ctrl-] typed into the window |

They're **bindings**: `wctl`'s `key` lines change them (`key prefix ctrl-a` makes Ctrl-A the prefix; `key t new` makes
Ctrl-] t a new group).  Init writes `/lib/windows`'s lines to `wctl` as it starts, and a card's `/lib/windows` comes
first, so a card can carry your own.

### Tiles and floating windows

A group's windows are shown one at a time (`layout tabs`), or **tiled** together: `echo layout rows >/dev/wctl` (or
`columns`, `grid`).  A window can **float** over its group's in a box: `echo float 40 10 >/dev/wctl` (40 x 10, centred),
`float X Y C R` at a place, `float off`.

### The scrollback and the cut buffer

Each window keeps rows past its screen: its **scrollback**, 64 rows less the screen's (40 at 80 x 24), and up to 128
more with `wctl`'s `history N`.  A window of the Vera X's screen, whose 57 rows leave a scrollback of 7, starts with
`history 128` (or 64, or none, as the console's RAM banks allow: a new window with no banks left takes another's
history's).
**Ctrl-] [** (or Shift-PgUp) shows it, while the program goes on: the arrows, PgUp, PgDn, Home and End move; Space marks
a line, and the lines from it to the cursor are the selection; Enter copies them to **`/dev/snarf`**, the cut buffer
(rio's), and leaves; `q`, or Escape twice, leaves.  A mouse's wheel moves it three lines a turn: up opens it, and down past its end
leaves it.  **Ctrl-] y** pastes the cut buffer into the window shown as its keys,
between bracketed-paste marks for a program that asked (`?2004`).  `/dev/snarf` is a file: `cat /dev/snarf`, or `echo
text >/dev/snarf` to replace it (8K at most).

`/dev/text` reads the window's scrollback and screen as text, a line a row.

---

## The chrome: the bar, headers and footers

A console can show **chrome** around the window: the **bar** (a row for the whole console, at the top or bottom: the
groups, the time), and the window's **header** and **footer** (a row each, above and below it).  By default they're on
the screen (with a Vera X), and off on the serial port.

Each is drawn from a **format**: `%n` the window's number, `%g` its group's, `%l` its label, `%p` its program, `%s` its status line, `%w`
the group's windows, `%G` the groups, `%c` `%r` its size, `%m` its modes, `%t` `%d` the time and date, `%L` the keyboard's
LEDs, `%y` the scrollback's place, `%=` the rest at the right, `%[1;33]` SGR's rendition, `%%` a `%`.  The defaults,
`/lib/windows`:

```
bar top
bar %[7] %G%=%t
default header %[1]%n %l%=%w
default footer %s
default chrome screen on
default chrome serial off
```

`wctl` takes the same lines, for the window that writes them: at the serial port, `echo chrome serial on >/dev/wctl`
shows it there; `echo header %n %p >/dev/wctl`; `echo status compiling >/dev/wctl` sets the footer's `%s`.  The window's
**label** is `/dev/label` (`echo build >/dev/label`), which OSC 0 and 2 set too; empty, it's the program's name.

---

## A window's screen, and its size

Each window's screen is kept in the console driver's RAM banks, written by a **VT100**: the VT100's and VT102's
sequences and reports, VT52 mode, the alternate screen, double width and height, the character sets.  So a full-screen
program (`edit`, `top`, `more`) works in any window, and a window shown again is painted exactly as it was.

**A window's size** is its terminal's, less the chrome: 80 x 24 on a serial terminal until it says otherwise; 80 x 57
on the Vera X's screen.  `consctl` reads with a line `size C R`; a raw reader with
`keys hydra` gets `KEY_RESIZE` when it changes.  The serial terminal's size is asked as the console starts (`CSI 18 t`)
and can be set: `echo terminal size 132 43 >/dev/consctl`.  The PC tool tells the Hydra its window's size as it changes.

---

## Two consoles: the serial port and the screen

With a Vera X the Hydra has two consoles, and they share nothing: each is a `cons` in a task of its own, with its own
windows, keys, scrollback, cut buffer and login shell.  A key typed at one never reaches the other, and output on the
screen isn't held back by the serial line.  Two people can use the one Hydra.

| | `cons serial` | `cons screen` |
| :-- | :--------------- | :--------------- |
| Device | `#c` | `#k` |
| Shows on | The serial terminal | The Vera X's screen (`vid`'s `#v/term`) |
| Keys | The serial terminal's | The card's keyboard and mouse (`#k/kbin`, written by `kdev`) |
| Its own | `ser`, `serctl`, `ser9p`, and `#P` (`/pc` and `/grid`) | |
| `consctl` says | `terminal serial` | `terminal screen`, and `keyboard screen` with a keyboard controller |

[The boot script](../03-base/boot.md#hydraoss-boot-script) starts them, so a card's script can start one alone.  With
no Vera X, `cons screen` can't start (`no such device`), and the serial port is the only console.

* **The screen is the primary console.**  It shows the boot's messages, and its shell starts at once.  The serial port
  then says `press Enter for a shell`, and any other key typed there does nothing (init writes `wait` to its `consctl`,
  and `cons` asks for the shell at Enter).  `/pc` works all the same.
* **The serial port's shell starts by itself** when there's no other way to type: with no Vera X, or one with no
  keyboard controller on it.  A controller with no keyboard plugged in counts as a keyboard: press Enter on the
  serial terminal.
* **`$console`** is a shell's console's device (`#c` or `#k`), as `$window` is its window.  A shell on the screen has
  `#k`'s files at `/dev` with `#c`'s after them, so `/dev/cons` is the screen's and `/dev/ser` is still the serial
  port.  From one console, the other's files are at their device names: `echo hello >'#c/cons'` writes on the serial
  terminal, and `cat '#k/text'` reads the screen.
* **When window 0's shell ends**, the kernel starts another there, on each console.

---

## /pc: a folder on the PC

`/pc` is a folder on the PC, served over the **same serial line** by the PC tool, so files go between the Hydra and the
PC with `cp`:

```
$ node pc/hydrapc.js COM3 work               # the PC: a terminal, and the folder work as /pc
0:/> ls /pc
0:/> cp /pc/hello.hyx /ram/bin/hello
```

* The PC tool needs Node's `serialport` package (`npm install` in `hydra-os/pc`); `--list` shows the PC's serial
  ports, `--baud N` sets the rate, `--read-only` keeps the folder from being changed, `--drives` (in place of the
  folder) serves all the PC's drives, `/pc/c`, `/pc/d` ....  A name over 31 bytes is shown by a short name that opens it
  (`regid.2024-04.co~7B25B7.swidtag`).  Its own keys are Ctrl-A and a key: Ctrl-A x quits.
* **In place of the folder** the tool takes a HydraFS **image** (a card's, or one `hydrafs.js mkfs` made): `/pc` is the
  card in it, and what the Hydra writes goes into the image.  With neither there's no `/pc`, only the grid and 9P.
* The PC tool is the Hydra's terminal too; its requests go in **frames** between the console's bytes, with a CRC, so a
  byte lost on the line means a frame sent again, never a wrong file.
* Files read, or written anew, go **packed on the line**, by themselves; the PC's files are ordinary ones (no `z`).  What's
  added to a file or changed in place goes unpacked, so it's on the PC at once.  In the emulator 30,000 bytes of
  assembly text at 115200 baud are read in 4.5 s (10.0 unpacked) and written in 6.3 (10.2).  A PC tool or a Hydra from
  before this works unpacked ([COMPRESS.md](../design/plans/COMPRESS.md), section 5).
* One request at a time; with no PC tool on the line, a request fails (`E_IO`) after a moment.
* The emulator plays the PC tool's part with `--pc-dir DIR` ([the emulator](../08-emulator.md)).
* **`/grid`** is the same device with the spec `grid`: other hosts' files, which the PC tool fetches over the
  network, with or without a folder for `/pc` (`--no-grid`: not).  [The grid](../10-grid.md#grid-the-grid-as-files) has it.
* While a program has `/dev/ser` open for reading (`xmodem`), the line is its: `/pc` and the serial console's output
  wait.

`xmodem -r file` and `xmodem -s file` move files with any terminal program instead ([the tools](../07-tools.md)).

---

## 9P: the PC mounts the Hydra

The other way round: a 9P client on the PC (Linux's `mount -t 9p`) mounts the Hydra's namespace, talking 9P2000 to
`exportfs` on the Hydra, its messages in frames of their own on the same line
([9P.md](../design/plans/9P.md)):

```
$ node pc/hydrapc.js COM3 work --9p 5640    # the PC: the terminal, /pc, and a TCP port for 9P
0:/> exportfs &                                      # the Hydra: its namespace served
$ sudo mount -t 9p -o trans=tcp,port=5640,version=9p2000 127.0.0.1 /mnt/hydra    # Linux
$ node pc/hydra9p.js 5640 ls -l /rom        # or Windows with no Linux: the repository's own 9P client
```

* `#c/ser9p` (`/dev/ser9p`) is the line's 9P: a read gets the T-message the PC sent (or waits for one), a write
  sends an R-message back, as a frame with the T-message's tag.  One opener at a time (`E_BUSY`: `exportfs` has
  it); a frame that comes with nobody reading is dropped.
* The frames are `/pc`'s, with types of their own (`9`, `N`, `W`).  cons checks each one's CRC, asks for a damaged
  one again (`N`), says wait (`W`) when one comes again while its answer is being made, and answers one sent again
  from the answer it kept, so nothing is done twice.  A 9P message is 240 bytes at most on the line; the PC tool's
  bridge makes a client's bigger ones fit (Linux's are 4096 at least).
* `/pc`'s requests and 9P's messages share the line, a whole frame at a time; while `/dev/ser` is read raw
  (`xmodem`), neither goes, and the bridge's tries run out (its client gets an `Rerror`).
* The emulator plays the PC tool's part with `--9p PORT` ([the emulator](../08-emulator.md)).
* With no Linux, `pc/hydra9p.js` is a 9P client for the command line, in Node.js alone: `ls`, `cat`,
  `stat`, `get`, `put`, `rm`, `mkdir`, `mv`, one each time it runs ([the emulator](../08-emulator.md#hydra9pjs-the-hydras-files-with-no-linux)).

---

## How it works

* **One module, run twice**: `cons`'s argument says which terminal it serves.  Its state is all in its own task's RAM
  and banks, so the second needs no code to keep the two apart.  The screen's has no interrupts: `kdev` writes its keys
  to `kbin`, and its output is writes of `#v/term`.  The rest of this section is the serial port's.
* **Receiving**: the ACIA's interrupt finds each byte's kind at one look, in a 256-byte table (a key, Ctrl-C's or
  Ctrl-\\'s note, or the prefix, Ctrl-]), puts it into the receive ring and adds 1 to the driver's event count, so the
  clients waiting look again.  Before each request, the driver hands the keys to the windows' queues, acting on Ctrl-]
  and the key after it there.  Ctrl-C and Ctrl-\\ are sent as notes from the interrupt entry itself (`NOTE_QUEUE`), so
  they work even when the system's busy.
* **Sending**: the shown window's output goes into a send ring as there's room; VIA timer 2 runs a character's time,
  and its interrupt sends the next byte.  The interrupts' work is a few dozen cycles each.
* **The screens**: `vt.s` (the driver's second bank) is the VT100: it writes each window's cells into the driver's RAM
  banks (a pool of 64 rows of 128 cells, three planes: characters, attributes, colours), and the terminal follows the
  window shown as its output is parsed.  Showing another window paints it from its cells.
* **The irq entry is in RAM**: `cons` is three banks (the third has the windows' list, the keys' popup and the chrome's
  drawing), so its interrupt entry (and what that calls) lives in its RAM, as the rule for a module of several banks
  says ([assembly](../09-programming/assembly.md)).
* **`ser`** is the same without windows, screens or `/pc`: a receive ring, a send ring, the line editor, and the four
  files.
