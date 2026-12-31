# Chapter 12. The Console and Its Windows

The Hydra can run sixteen programs at once, but you have only one terminal. How do you talk to more than one of
them? With **windows**. The console can keep up to sixteen windows, each with its own shell and its own screen,
and show you any of them, or several side by side.

> **IN THIS CHAPTER:** You'll open, switch, split, scroll and label the console's windows, and learn the files that
> control them. **You need:** Chapter 8, and the window key: <kbd>CTRL</kbd>-<kbd>]</kbd>.

## 12.1 Windows on a terminal

Each window is like a separate terminal. It has its own screen, its own line being typed, its own history, and its
own programs. One window at a time is **shown**, and gets your keys. The others carry on working, out of sight.
What their programs print goes to their own screens, ready for when you look at them again. A program that asks
for a key waits until you show its window.

When the Hydra starts, there's just **window 0**, with HyForth in it. You make more, and move between them, with
the **window key**, <kbd>CTRL</kbd>-<kbd>]</kbd>, and then one more key. For example, <kbd>CTRL</kbd>-<kbd>]</kbd>
<kbd>?</kbd> shows a list of all the window keys:

<figure>
<img src="figures/win-help.svg" alt="The window keys' help, in a box over the screen">
<figcaption>Figure 12-1. <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>?</kbd> shows the window keys.</figcaption>
</figure>

Press <kbd>Q</kbd> to put it away.

## 12.2 A new window

<kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>C</kbd> makes a new window with a new shell in it, and shows it. The window is in
a group of its own (section 12.3). The screen clears, and the new shell says hello:

```text
HyForth (Forth 2012), bye to end
0:/>
```

This is window 1. Everything you do here is separate from window 0. Type a command, then go back to window 0 with
<kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>0</kbd>. Window 0's screen comes back, just as you left it.
<kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>1</kbd> shows window 1 again.

To see all the windows, press <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>W</kbd>:

<figure>
<img src="figures/win-list.svg" alt="The window list: windows 0 and 1, each running forth">
<figcaption>Figure 12-2. <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>W</kbd> shows the window list.</figcaption>
</figure>

The list shows each window's number, its group (section 12.3), and the program running in it. The `>` marks the
window that was shown. To show a window, press its number, or move to it with the arrow keys and press
<kbd>RETURN</kbd>. <kbd>Q</kbd> leaves the list.

When a window's shell ends, the window goes away. You end the shell by typing `bye` in HyForth, or `exit` in rc.
Window 0 is special, because it never goes away. When its shell ends, the kernel starts init again, and init
becomes a new shell in it.

## 12.3 Groups

Windows belong to **groups**. A group is like a desk you're working at: one shell session, with all the windows it
has opened. <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>C</kbd> starts a new group, with a new shell. A program can open more
windows in its own group, with the command `new-window` (Chapter 13).

| Keys | What they do |
|---|---|
| <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>0</kbd> ... <kbd>9</kbd> | Show window 0 to 9 |
| <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>TAB</kbd> | Show the group's next window |
| <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>SHIFT</kbd>-<kbd>TAB</kbd> | Show the group's previous window |
| <kbd>CTRL</kbd>-<kbd>]</kbd> and an arrow | Show the group's previous window (<kbd>↑</kbd> <kbd>←</kbd>) or next window (<kbd>↓</kbd> <kbd>→</kbd>) |
| <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>N</kbd> | Show the next group |
| <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>P</kbd> | Show the previous group |
| <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>C</kbd> | Start a new group, with a shell |
| <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>X</kbd> | Close the group shown. Its programs are told to stop ("hang up"). |
| <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>W</kbd> | Show the window list |
| <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>?</kbd> | Show the window keys |
| <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>CTRL</kbd>-<kbd>]</kbd> | Type a <kbd>CTRL</kbd>-<kbd>]</kbd> |

<kbd>CTRL</kbd>-<kbd>TAB</kbd> and <kbd>CTRL</kbd>-<kbd>SHIFT</kbd>-<kbd>TAB</kbd> also move to the group's next and
previous windows, if your terminal sends them. With Windows Terminal, start the PC tool with `--win32-input`.

## 12.4 Side by side

A group's windows can be shown together, **tiled**, each in its own part of the screen.
<kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>S</kbd> makes a new window with a shell, below the one shown, and
<kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>V</kbd> makes one beside it. Each tiled window has a heading. At its left are the
window's number and program. At its right are the group's windows, with the one that has the keys marked:

<figure>
<img src="figures/win-split.svg" alt="Two windows, one above the other, each with a heading">
<figcaption>Figure 12-3. <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>S</kbd> makes a window below.</figcaption>
</figure>

The keys go to one window at a time. Move between the windows with <kbd>CTRL</kbd>-<kbd>]</kbd> and the arrow keys.
<kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>Z</kbd> **zooms** the window with the keys, so it has the whole screen to itself.
Press it again to tile the group again.

You can change the group's **layout** by writing to its `wctl` file:

| Command | Layout |
|---|---|
| `echo layout tabs >/dev/wctl` | One window at a time |
| `echo layout rows >/dev/wctl` | One above another |
| `echo layout columns >/dev/wctl` | Side by side |
| `echo layout grid >/dev/wctl` | In a grid |

## 12.5 Scrolling back

Each window remembers some of the lines that have scrolled off the top of its screen. To look back at them, press
<kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>[</kbd> or <kbd>SHIFT</kbd>-<kbd>PAGE UP</kbd>. The program in the window carries
on, and you're just looking. In the scrollback view:

| Keys | What they do |
|---|---|
| The arrows, <kbd>PAGE UP</kbd>, <kbd>PAGE DOWN</kbd>, <kbd>HOME</kbd>, <kbd>END</kbd> | Move around |
| The mouse's wheel, on a Vera X | Moves the text up or down three lines |
| <kbd>SPACE</kbd> | Mark the start of a piece to copy |
| <kbd>RETURN</kbd> | Copy the marked lines, or the line you're on, to the **snarf buffer**, and leave |
| <kbd>Q</kbd>, or <kbd>ESC</kbd> twice | Leave |

On a Vera X you can just turn the mouse's wheel. Up opens the view, and down past the last line leaves it. While the
view is open, what you type goes to the view, and not to your program.

A window on the serial terminal remembers 40 lines, and one on the Vera X's screen about 135. `history` keeps more or
fewer (section 15.5).

The snarf buffer, `/dev/snarf`, is the console's clipboard. <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>Y</kbd> types
whatever is in it into the window shown, as if you'd typed it. So you can copy a command or a result from one window,
and paste it into another. Programs can read and write `/dev/snarf` too.

## 12.6 Holding the output

When a program prints faster than you can read, press <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>H</kbd> to **hold** the
window. Its program waits, mid-line, until you press <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>H</kbd> again.

## 12.7 Bars, headings and footers

The console can show extra lines around the windows, which it calls the **chrome**:

* the **bar**, a line at the top (or the bottom) of the screen, with the groups and the time;
* each window's **header**, a line above it, with its number and name, and the group's windows;
* each window's **footer**, a line below it, with its **status**, which is a message its program can set.

On the Vera X's screen, which is a console of its own with its own windows (section 18.2), they're all shown. On the
serial terminal they're off, to leave you as many lines as possible, but you can turn them on for a window:

```text
0:/> echo chrome serial on >/dev/wctl
```

<figure>
<img src="figures/win-chrome.svg" alt="The screen with the bar at the top and window 0's header below it">
<figcaption>Figure 12-4. The bar and the header, on the serial terminal.</figcaption>
</figure>

The bar shows the groups and the time, with the group shown in a different colour. The header shows the window's
number and program, and the group's windows. What each line shows is set by a **format**, as HyForth's prompt is
(section 10.15). The ROM disk's `/lib/windows` sets them up as the Hydra starts:

```text
bar top
bar %[7] %G%=%t
default header %[1]%n %l%=%w
default footer %s
default chrome screen on
default chrome serial off
```

The codes in a format are:

| Code | Shows |
|---|---|
| `%n` | The window's number |
| `%l` | The window's **label**, which is its name. Normally that's its program's name. |
| `%p` | Its program's name |
| `%s` | Its status line |
| `%g` | The group's number |
| `%w` | The group's windows |
| `%G` | The groups |
| `%c` `%r` | Its size: columns and rows |
| `%m` | Its modes |
| `%t` `%d` | The time and the date |
| `%L` | The keyboard's lights |
| `%y` | Where the scrollback view is |
| `%=` | Everything after this goes at the right-hand end |
| `%[...]` | A change of colour or style, as in a terminal's SGR sequence (Chapter 15). `%[7]` is reverse, `%[1;33;44]` is bold yellow on blue, and `%[0]` is normal. |
| `%%` | A `%` |

To use your own formats, put a file called `windows` in the `lib` directory of your SD card. It's read in place of
the ROM disk's.

## 12.8 A window's files

Each window has its own console files. A program running in a window finds them at `/dev`:

| File | What it is |
|---|---|
| `cons` | The window's console. Read your typing from it, and write to its screen. |
| `consctl` | Control: raw mode, the keys' codes, the terminal's size, and more (Chapter 15) |
| `wctl` | The windows' control: new windows, layouts, the chrome, the keys (Chapter 15) |
| `label` | The window's name. Read it, or write a new one. |
| `text` | Everything in the window's scrollback and screen, as text |
| `wnew` | For a program that wants to start the windows' shells itself. Reading it waits for <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>C</kbd>, then makes the new window. When nobody is reading it, the console makes the window, and the kernel starts init in it. |
| `kbdin` | What's written here is typed into the window, as if from the keyboard |

These are the same in every window: `snarf` (the snarf buffer), `ser` and `serctl` (the serial port itself), `ser9p`
(your PC's requests for the Hydra's files: section 11.10), and `kbin` (the keys of a Vera X's keyboard, on its own
console).

```session
0:/> echo my window >/dev/label
0:/> cat /dev/label; echo
my window
```

The label has no new line at its end, so `echo` adds one.

Reading `wctl` lists the windows. It shows each one's number, group, columns and rows, with a `*` after the one
with your keys:

```session
0:/> cat /dev/wctl
0 0 80 24 *
```

Each window's files are also in the console device, `#c`, under the window's number. So window 2's console is
`#c2/cons`. On a Vera X's screen the device is `#k`, so there it's `#k2/cons`. HyForth's `send` word uses
`#cN/kbdin` to type a line into the shell of another of the console's windows:

```text
0:/> send 1 ls /rom
```

This types `ls /rom` and <kbd>RETURN</kbd> into window 1.
