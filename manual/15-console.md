# Chapter 15. The Console and the Terminal

The **console** is how you and your programs talk to each other. Your keys go in, and text comes out to your
screen. The console's driver, `cons`, looks after the serial port and the console's windows (Chapter 12), and it
serves `/pc` too. This chapter describes all of its files. It also describes the **escape sequences** that programs
use to move the cursor, clear the screen and change colours.

> **IN THIS CHAPTER:** You'll learn the console's files, how a program reads lines or single keys, the escape
> sequences that move the cursor and set colours, the serial port's settings, and `/pc`. **You need:** Chapter 14. The
> examples are single lines of rc and HyForth. You can type them just as they are, without knowing either language
> yet.

## 15.1 The console's files

`cons` is device `#c`. Each window has its own set of files, and window *n*'s files are `#c`*n*. A shell finds its
own window's files at `/dev`. A few files belong to the whole console, and are the same in every window. With a Vera
X, a second `cons` looks after its screen, as device `#k`. It has the same files, except `ser`, `serctl` and `ser9p`
(section 18.2).

| File | Whose | What it is |
|---|---|---|
| `cons` | The window's | Read: your typing. Write: text for the window's screen |
| `consctl` | The window's | The window's settings: raw mode, keys, size (section 15.4) |
| `wctl` | The window's | Commands for the windows: new ones, layouts, the chrome and the keys (section 15.5) |
| `label` | The window's | The window's name |
| `text` | The window's | The window's scrollback and screen, as text |
| `kbdin` | The window's | Bytes written here are typed into the window |
| `wnew` | The window's | A read waits for <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>C</kbd>, and gives the new window's number |
| `snarf` | The console's | The snarf buffer: the console's clipboard |
| `ser` | The console's | The serial port itself, byte by byte (section 15.6) |
| `serctl` | The console's | The serial port's speed |
| `ser9p` | The console's | Your PC's requests for the Hydra's files, for `exportfs` (section 11.10) |
| `kbin` | The console's | On the screen's console: the Vera X keyboard's keys, from the `kdev` driver (Chapter 18) |

## 15.2 Reading lines

Normally, the console is in **cooked mode**. A program that reads `cons` gets a whole line at a time, after you've
typed it and pressed <kbd>RETURN</kbd>. Until then, the console itself lets you edit the line, with the keys in
section 8.3. It keeps the lines you typed before, and <kbd>↑</kbd> and <kbd>↓</kbd> bring them back. Each window has
512 bytes for them, which is room for two dozen short lines or more. When it's full, the oldest is forgotten. A line the
same as the one before it isn't kept twice. A line can be up to 127 characters long. If it's longer than the window is
wide, it goes on to the next rows.

Pressing <kbd>CTRL</kbd>-<kbd>D</kbd> at the start of a line marks the **end of the input**. The program's read gets
nothing, which tells it there's no more. For example, `cat` typed on its own copies what you type to the screen,
until you press <kbd>CTRL</kbd>-<kbd>D</kbd>.

You don't have to wait for a prompt before you type. The console keeps the keys that come while a program is busy, and
hands them over when the program next reads. It can keep about 300 keys from a terminal. The screen's console keeps 60
from the Vera X's keyboard. So you can type the next command while one is still running, or paste a whole program from
your PC. When 96 keys from the terminal are waiting, well before it's full, the console asks the terminal to wait
(section 15.6). So a paste of any length arrives whole, as long as your terminal's flow control is set to XON/XOFF
(section 6.2).

## 15.3 Raw mode and keys

A program like the screen editor needs each key as it's pressed, without waiting for <kbd>RETURN</kbd>. It writes
`rawon` to `consctl`, and the console goes into **raw mode**. In raw mode, each read gets the keys typed so far,
just as they are. The console doesn't show them on the screen. The program does that itself. Raw mode lasts until
the program writes `rawoff`, or closes `consctl`. So when the program ends, the console goes back to cooked mode by
itself.

Some keys, like the arrows, send more than one byte. In raw mode they can come in two ways, and the program chooses
which with `consctl`'s `keys` command:

* `keys hydra` is the usual way. Each key is **one byte**. The ordinary keys are their characters, and the special
  keys are these codes:

| Code | Key | Code | Key | Code | Key |
|---|---|---|---|---|---|
| $80 | <kbd>↑</kbd> | $87 | <kbd>DELETE</kbd> | $8E | <kbd>F5</kbd> |
| $81 | <kbd>↓</kbd> | $88 | <kbd>PAGE UP</kbd> | $8F | <kbd>F6</kbd> |
| $82 | <kbd>→</kbd> | $89 | <kbd>PAGE DOWN</kbd> | $90 | <kbd>F7</kbd> |
| $83 | <kbd>←</kbd> | $8A | <kbd>F1</kbd> | $91 | <kbd>F8</kbd> |
| $84 | <kbd>HOME</kbd> | $8B | <kbd>F2</kbd> | $92 | <kbd>F9</kbd> |
| $85 | <kbd>END</kbd> | $8C | <kbd>F3</kbd> | $93 | <kbd>F10</kbd> |
| $86 | <kbd>INSERT</kbd> | $8D | <kbd>F4</kbd> | $94, $95 | <kbd>F11</kbd>, <kbd>F12</kbd> |

  Three more codes aren't keys. $96 means the window has changed size, and you can read `consctl` for the new
  size. $97 means you've moved to another window of the program's group, and the next byte is that window's
  number. $98 comes before a key typed with <kbd>SHIFT</kbd>, <kbd>ALT</kbd> or <kbd>CTRL</kbd> held down, if the
  program asked for that with `keys mods`. The next byte says which were held: 1 for <kbd>SHIFT</kbd>, 2 for
  <kbd>ALT</kbd> and 4 for <kbd>CTRL</kbd>, added together. Then comes the key.

* With `keys vt`, each key comes as the bytes a VT100 terminal would send. For example, <kbd>↑</kbd> is
  <kbd>ESC</kbd> `[A`. This is for programs written for other terminals.

When you press <kbd>ESC</kbd> on its own, the program gets it a tenth of a second later. The console waits that long
to be sure it isn't the start of a longer sequence.

## 15.4 consctl: the window's settings

| Command | What it does |
|---|---|
| `rawon` | Raw mode: the program gets each key as it comes (section 15.3) |
| `rawoff` | Cooked mode: a line at a time |
| `unread` *n* ... | Put keys back, by their codes, to be read next. It takes up to four |
| `keys hydra` | In raw mode, send each special key as one byte |
| `keys vt` | In raw mode, send the special keys as a VT100 does |
| `keys mods` | As `keys hydra`, but also mark the keys typed with <kbd>SHIFT</kbd>, <kbd>ALT</kbd> or <kbd>CTRL</kbd> held down |
| `scroll smooth` | On the serial port, send every byte the window's programs write. The programs wait for it to be sent |
| `scroll jump` | On the serial port, don't make the programs wait. The terminal shows the screen as it is now, and skips what it missed |
| `group` | Send this window's <kbd>CTRL</kbd>-<kbd>C</kbd> to the note group of the program that writes `group`. The shell's profile does this |
| `terminal size` *c r* | Tell the console the serial terminal's size: *c* columns, *r* rows |
| `terminal size` | Ask the serial terminal its size, with the sequence <kbd>ESC</kbd> `[18t` |
| `wake` *n* | Release semaphore *n* when keys come. A program asleep on it with `SEM_WAIT` wakes when a key comes, so it needn't keep looking for keys |
| `wake off` | Stop releasing it. This also stops when the last file descriptor on `consctl` closes, as raw mode does |

Reading `consctl` shows the window's settings, its number and its size:

```session
0:/> cat /dev/consctl
rawoff
keys hydra
scroll smooth
group 1
window 0
size 80 24
terminal serial
```

The `terminal` line says which console it is: `terminal serial`, or `terminal screen` for a Vera X's. When a Vera X
has a keyboard, its console shows one more line, `keyboard screen`.

The console starts by assuming an 80 by 24 terminal, and asks the terminal for its real size. Terminals that
answer, like xterm, Windows Terminal and the PC tool, get windows that fit. The PC tool also tells the Hydra each
time you resize its window. A window is never more than 127 columns by 64 rows.

## 15.5 wctl: the windows

| Command | What it does |
|---|---|
| `new` | Make a window in the writer's group. Reading the same file then gives its number |
| `new group` | Make a window in a new group |
| `current` *n* | Show window *n* |
| `layout tabs` \| `rows` \| `columns` \| `grid` | Show the group's windows one at a time, or tiled (section 12.4) |
| `float` *x y c r* | Show the window as a pop-up box, *c* by *r*, at column *x*, row *y* |
| `float` *c r* | The same, in the middle of the screen |
| `float off` | The window isn't a pop-up any more |
| `bar top` \| `bottom` \| `off` | Put the bar at the top or the bottom, or turn it off |
| `bar` *format* | What the bar shows (section 12.7) |
| `header` *format*, `footer` *format* | What the window's header and footer show |
| `header on` \| `off`, `footer on` \| `off` | Turn the window's header or footer on or off |
| `chrome screen` \| `serial` \| `both on` \| `off` [`bar`] [`header`] [`footer`] | Turn the chrome on or off on a terminal: all of it, or just the parts named |
| `default header` *format*, `default footer` *format*, `default chrome ...` | The same, for new windows |
| `status` *text* | Set the window's status line, which is the footer's `%s` |
| `monitor on` \| `off` | Mark the window with `+` in the bar's list when it's written to while it isn't shown |
| `history` *n* | Keep *n* more rows of scrollback (64 at a time, up to 128). On a Vera X's screen it starts at 128, and on the serial port at 0 |
| `key prefix` *key* | Change the window key from <kbd>CTRL</kbd>-<kbd>]</kbd> to another control key, written `ctrl-X` or `^X`. It can't be <kbd>CTRL</kbd>-<kbd>C</kbd>, <kbd>CTRL</kbd>-<kbd>\\</kbd>, <kbd>ESC</kbd>, <kbd>RETURN</kbd> or <kbd>CTRL</kbd>-<kbd>J</kbd> |
| `key` *key action* | What a key after the window key does (below) |

A key can have one of these **actions**: `next` and `previous` (for the group's windows), `next-group`,
`previous-group`, `new` (a new group), `list`, `hold`, `close`, `paste`, `scrollback`, `split`, `vsplit`, `zoom`,
`help` and `none`. You write the key as a character, `ctrl-X`, `tab` or `shift-tab`. Three more keys work without
the window key, and `key ctrl-tab` *action*, `key ctrl-shift-tab` *action* and `key shift-pgup` *action* set them.
For example, this makes <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>K</kbd> close a group:

```text
0:/> echo key k close >/dev/wctl
```

Reading `wctl` lists the windows, one on each line. Each line gives a window's number, group, columns and rows. A
`*` follows the window that has the keys (section 12.8).

## 15.6 The serial port

The console normally owns the serial port, and sends each window's text to your terminal. Two files let programs
use the port itself, and a third carries your PC's requests for the Hydra's files:

* `ser` is the serial port, byte by byte, exactly as the bytes come and go. While a program has `ser` open for
  reading, every byte that arrives goes to that program, even <kbd>CTRL</kbd>-<kbd>C</kbd>, and the windows wait.
  `xmodem` works this way.
* `serctl` sets the port's speed and its flow control. Writing a speed changes it at once, so change your
  terminal's speed too. It lasts until the Hydra is reset; `setup speed` keeps it (Chapter 13). Reading `serctl` shows both settings, a line each, and then two lines of counts (below).
* `ser9p` carries the requests of a PC that's using the Hydra's files (section 11.10). `exportfs` reads each one
  there, and writes its answer back. Only one program at a time can have it open.

| Command | Speed |
|---|---|
| `b300` | 300 baud |
| `b600` | 600 baud |
| `b1200` | 1200 baud |
| `b2400` | 2400 baud |
| `b4800` | 4800 baud |
| `b9600` | 9600 baud (as the Hydra starts) |
| `b19200` | 19200 baud |
| `b115200` | 115200 baud |

Every speed is exact (section 6.5). The port always sends 8 data bits, no parity and 1 stop bit.

**Flow control** keeps a fast sender from getting ahead of the Hydra. The console can hold about 300 keys that no
program has read yet. Its receive buffer holds 255 of them, and each window keeps 64 more of its own. With `x1`,
which is how it starts, the console sends the terminal an **XOFF**, the byte $13, when 96 bytes are waiting in the
receive buffer. That leaves room for what the terminal sends before it stops. The console sends an **XON**, $11,
when a program has read them down to 32.
A terminal that's set to *XON/XOFF* stops sending between the two, so nothing is lost, however much you paste.

| Command | Flow control |
|---|---|
| `x1` | XON/XOFF (as the Hydra starts) |
| `x0` | None: the console never asks the terminal to wait |

```session
0:/> cat /dev/serctl
b9600
x1
pc 0 req, 0 cut short, 0 unanswered, 0 damaged, 0 nak, 0 gone
line 0 overruns, 0 framing errors, 0 dropped
```

The last two lines are counts that help when the line is unreliable. The `pc` line counts `/pc`'s requests, and
how many had to be asked again, and why. The line that starts `line` counts the serial chip's troubles. An overrun
is a byte that came before the last one was taken. A framing error, or a parity error, comes from noise or from a
speed that doesn't match. A byte is dropped when it comes while 255 are already waiting to be read. A byte that
arrives with an error is counted and thrown away, not passed on. A damaged byte is no use, and in an overrun a byte
is lost already.

Three things to know about flow control:

* **A terminal that isn't set to XON/XOFF** takes no notice of XOFF and XON, and doesn't show the two bytes
  either. Then a long paste into a busy program loses its end, after the 300 keys the console can hold. What came
  first is kept.
* **A stopped terminal holds everything back**, even <kbd>CTRL</kbd>-<kbd>C</kbd>. So the console never leaves a
  terminal stopped for more than five seconds. If no program has read anything by then, it sends XON anyway. Your
  <kbd>CTRL</kbd>-<kbd>C</kbd> arrives, but what was pasted behind it may be lost. The PC tool sends
  <kbd>CTRL</kbd>-<kbd>C</kbd> at once, stopped or not.
* **`xmodem` and `ser`** send and receive every byte as it is, with no XON or XOFF added. For a file transfer, turn
  your terminal's flow control off if it doesn't do so itself. The file's own $11 and $13 bytes are data.

> **HOW IT WORKS:** Many computers use two more wires for this, called RTS and CTS, and the Hydra's serial socket
> has both. But the Hydra's serial chip, the 65C51, turns its own transmitter off whenever it raises RTS to say
> "wait". So while it held the PC back, the Hydra could say nothing at all, not even the echo of your keys. XON and
> XOFF are ordinary bytes sent on the ordinary wire, so they have no such trouble.

## 15.7 The terminal

When a program writes to the console, most bytes are characters to show. But some are **control characters**, and
some start **escape sequences**. These are commands to the terminal, to move the cursor, clear the screen or change
colours. The console keeps each window's screen itself. It understands the commands of the **VT100**, a famous
terminal of 1978, and of the VT102 that came after it. Each window's commands also go on to your terminal program,
which understands them too.

Escape sequences start with the <kbd>ESC</kbd> character, 27 or $1B. Most of the useful ones are **CSI** sequences.
A CSI sequence is <kbd>ESC</kbd> and `[`, then some numbers separated by `;`, then a letter that says what to do. In
the tables, *n*, *r* and *c* stand for numbers. You can leave most of them out, and then they're 1. For `J`, `K`
and `m`, they're 0.

Here are some colours and styles, from HyForth. Chapter 21 explains the Forth:

```text
: esc 27 emit ;
: rainbow 8 1 do esc ." [4" i 48 + emit ." m     " loop esc ." [0m" cr ;
: hello esc ." [1;33;44m Hello, Hydra! " esc ." [0m" cr ;
: styles esc ." [7m reversed " esc ." [0m " esc ." [4munderlined" esc ." [0m" cr ;
: colours esc ." [31mred " esc ." [32mgreen " esc ." [34mblue " esc ." [91mbright red" esc ." [0m" cr ;
: cls esc ." [2J" esc ." [H" ;
cls rainbow hello styles colours
```

<figure>
<img src="figures/term-colours.svg" alt="Coloured blocks, bold yellow on blue, reverse video, underlining, and coloured words">
<figcaption>Figure 15-1. Colours and styles from escape sequences.</figcaption>
</figure>

### Control characters

| Byte | Name | What it does |
|---|---|---|
| 7 | BEL | Rings the bell: a short beep from the sound chip |
| 8 | BS | Moves the cursor one column left |
| 9 | HT | Moves the cursor to the next tab stop (every 8 columns, unless they've been changed) |
| 10 | LF | A new line: down a row (scrolling at the bottom), to the first column |
| 11, 12 | VT, FF | As LF |
| 13 | CR | Back to the first column |
| 14, 15 | SO, SI | Use character set G1, or G0 (below) |
| 24, 26 | CAN, SUB | Cancel the escape sequence being sent |
| 27 | ESC | Starts an escape sequence |

### Moving the cursor

| Sequence | What it does |
|---|---|
| `ESC [` *n* `A` | Up *n* rows |
| `ESC [` *n* `B` | Down *n* rows |
| `ESC [` *n* `C` | Right *n* columns |
| `ESC [` *n* `D` | Left *n* columns |
| `ESC [` *n* `E` | Down *n* rows, to the first column |
| `ESC [` *n* `F` | Up *n* rows, to the first column |
| `ESC [` *c* `G`, `ESC [` *c* `` ` `` | To column *c* |
| `ESC [` *r* `d` | To row *r* |
| `ESC [` *r* `;` *c* `H`, `ESC [` *r* `;` *c* `f` | To row *r*, column *c*, counting from 1. `ESC [H` is the top left |
| `ESC [` *n* `a`, `ESC [` *n* `e` | Right *n* columns, or down *n* rows |
| `ESC [s`, `ESC 7` | Save the cursor (`ESC 7` saves its colours and character sets too) |
| `ESC [u`, `ESC 8` | Back to the saved cursor |
| `ESC D` | Down a row, scrolling at the bottom |
| `ESC M` | Up a row, scrolling down at the top |
| `ESC E` | To the first column of the next row |

### Erasing, inserting and scrolling

| Sequence | What it does |
|---|---|
| `ESC [` *n* `J` | Erase the screen. 0 erases from the cursor to the end, 1 from the start to the cursor, 2 all of it, and 3 the window's scrollback. `clear` sends 2 and 3 |
| `ESC [` *n* `K` | Erase the line. 0 erases from the cursor to the line's end, 1 from its start, and 2 all of it |
| `ESC [` *n* `X` | Erase *n* characters from the cursor |
| `ESC [` *n* `@` | Insert *n* blanks at the cursor |
| `ESC [` *n* `P` | Delete *n* characters at the cursor |
| `ESC [` *n* `L` | Insert *n* blank lines at the cursor's row |
| `ESC [` *n* `M` | Delete *n* lines at the cursor's row |
| `ESC [` *n* `S`, `ESC [` *n* `T` | Scroll up, or down, *n* rows |
| `ESC [` *n* `b` | Repeat the last character *n* times |
| `ESC [` *t* `;` *b* `r` | The **scrolling region**: only rows *t* to *b* scroll. `ESC [r` sets it back to the whole screen |
| `ESC #8` | Fill the screen with `E`s (the VT100's alignment test) |

### Tab stops

| Sequence | What it does |
|---|---|
| `ESC H` | Set a tab stop at the cursor's column |
| `ESC [g`, `ESC [3g` | Clear the tab stop at the cursor, or clear them all |
| `ESC [` *n* `I`, `ESC [` *n* `Z` | Forward, or back, *n* tab stops |

### Colours and styles

`ESC [` *n* `;` *n* ... `m` sets the **graphic rendition**: the colours and styles of the characters that follow.
Each *n* is one of these:

| *n* | Means | *n* | Means |
|---|---|---|---|
| 0 | Back to normal | 22 | Not bold or dim |
| 1 | Bold (on a screen, bright) | 24 | Not underlined |
| 2 | Dim | 25 | Not blinking |
| 4 | Underlined | 27 | Not reversed |
| 5 | Blinking | 28 | Not hidden |
| 7 | Reversed: the colours swapped | 29 | Not struck out |
| 8 | Hidden | 30-37 | The text's colour (below) |
| 9 | Struck out | 39 | The text's normal colour |
| 90-97 | A bright text colour | 40-47 | The background colour |
| 100-107 | A bright background colour | 49 | The normal background |
| 38;5;*n*, 48;5;*n* | One of 256 colours | 38;2;*r*;*g*;*b*, 48;2;... | Any colour, by its red, green and blue |

The colours are: 0 black, 1 red, 2 green, 3 yellow, 4 blue, 5 magenta, 6 cyan, 7 white. So `ESC [31m` is red text,
`ESC [44m` a blue background, and `ESC [1;33;44m` bold yellow on blue. The window keeps only 16 colours. If you give
one of the 256 colours, or a colour by its red, green and blue, the window keeps the nearest of its 16.

### Modes

`ESC [` *n* `h` sets a mode, and `ESC [` *n* `l` resets it. `ESC [?` *n* `h` and `ESC [?` *n* `l` do the same for
DEC's private modes.

| Mode | When set |
|---|---|
| 4 | Insert: characters push the rest of the line right |
| 20 | Each LF is also a CR |
| ?1 | The cursor keys send application codes (`keys vt`) |
| ?3 | 132 columns. The Hydra doesn't have them, but it clears the screen |
| ?6 | Origin mode: row numbers count from the scrolling region's top |
| ?7 | Auto-wrap: text reaching the last column goes on to the next line (set as it starts) |
| ?25 | The cursor is shown (set as it starts) |
| ?47, ?1047 | The **alternate screen**: a second screen, without scrollback, for full-screen programs |
| ?1049 | As ?1047, but save the cursor first, and put it back when reset |
| ?1000 | Report the mouse's buttons to the program (Chapter 18) |
| ?2004 | Bracketed paste: a paste comes between `ESC [200~` and `ESC [201~` |

`ESC =` and `ESC >` set the keypad's application and numeric modes. `ESC [?2l` switches to the VT52's older
sequences, and `ESC <` switches back.

### Character sets

`ESC (` *x* chooses the character set G0, and `ESC )` *x* chooses G1. *x* is `B` for ASCII, `A` for British, where
`#` is `£`, or `0` for the **DEC Special Graphics**, which has line-drawing characters. SO and SI switch between G1
and G0. In the Special Graphics, the lower-case letters draw lines and boxes:

| Byte | `j` | `k` | `l` | `m` | `n` | `q` | `t` | `u` | `v` | `w` | `x` |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Draws | ┘ | ┐ | ┌ | └ | ┼ | ─ | ├ | ┤ | ┴ | ┬ | │ |

So `ESC (0lqqqkESC (B` draws the top of a box, `┌───┐`.

### Questions and answers

A program can ask the terminal questions. The console puts the answer in with the program's keys, as if it had been
typed.

| Sequence | Asks | The answer |
|---|---|---|
| `ESC [c`, `ESC Z` | What are you? | `ESC [?6c`: a VT102 |
| `ESC [5n` | Are you all right? | `ESC [0n` |
| `ESC [6n` | Where's the cursor? | `ESC [` *r* `;` *c* `R` |

### Titles, status lines and lights

| Sequence | What it does |
|---|---|
| `ESC ]0;` *text* BEL, `ESC ]2;` *text* BEL | Set the window's label (as writing `/dev/label` does) |
| `ESC [` *n* `$~` | The status line: 0 none, 1 the terminal's own, 2 the program's |
| `ESC [1$}`, `ESC [0$}` | Write into the status line from now on, or go back to the screen |
| `ESC [` *n* `q` | The keyboard's four lights: 0 all off, 1 to 4 one on, 21 to 24 one off |

### Resetting

| Sequence | What it does |
|---|---|
| `ESC c` | Reset the terminal completely, and clear the screen |
| `ESC [!p` | A soft reset: put the modes, the margins and the rendition back as they start, without clearing the screen |

## 15.8 /pc

`cons` also serves `/pc`, which is device `#P`. It's a folder on the PC, or a card's image there (section 11.9). The
console's requests and the PC tool's replies go over the serial port as **frames**, mixed in with the text. Each
frame starts with the byte $1E, and has a check number, a CRC, at its end. So if a frame is damaged, it's sent
again. The PC tool takes the frames out, so you never see them. A file's bytes are packed in the frames, when that makes
them fewer. Bytes added to a file with `>>`, or changed in the middle of one, are sent as they are, so they reach the
PC at once. `#P` serves the grid too, at `/grid`. The PC tool
fetches its pages (Chapter 28).
