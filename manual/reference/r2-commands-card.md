## The SD card's programs

These are on the sample SD card, not in the ROM. The card's `bin` directory is part of `/bin` while the card is in, so they
are typed like any other command. `man` doesn't have them.

### fm

A program: a file manager, with two directories side by side.

#### Syntax

```text
fm [folder [folder]]
```

#### Arguments

*folder*
: The directories to show, the left one first. Without them, the current directory, and `/sd/0` (or `/ram`, if that is the current one).

#### Description

The up and down arrows, Page Up, Page Down, Home and End choose an entry, and Tab changes sides. Return goes into a directory, or
opens a file by its kind: a program is run, text is shown by `more`, `.zsm` and `.mml` files are played, `.idml` files shown by
`textsurf`, and other files by `xd`. For a script, and for `.bas`, `.fs` and `.hl` files, `fm` asks whether to run or edit it.

| Key | Works on | What it does |
|---|---|---|
| Space, `*` | The entry; all | Marks it and goes on; marks all, or none |
| `c`, `m` | What is marked | Copies, or moves, to the other side's directory. F5, F6 |
| `d` | What is marked | Deletes, after asking. F8 |
| `p` | What is marked | Copies to a FAT card: the card's number and a directory on it are asked for |
| `v`, `e`, `r` | The entry | Views, edits, renames. F3, F4 for the first two |
| `n` | | Makes a directory. F7 |
| `g` | | Goes to a place from a list, or to a path |
| `s` | | Changes the order: name, date, size |
| `/` | | Finds an entry by the start of its name |
| `l` | | Reads both directories again |
| `!` | | Runs one command line in the directory shown |
| Backspace | | Goes to the directory above |
| `h`, `q` | | Help; quits. F10 quits too |

What works on what is marked works on the chosen entry when nothing is. The work is done by `cp`, `mv`, `rm` and `fat`, and
`fm` shows the first message of what went wrong. What wasn't done stays marked. Escape or <kbd>CTRL</kbd>-<kbd>C</kbd> stops it.

When files of the same names are there already, `c` and `m` ask once for all of them: `r` replaces them, `s` skips them and
Escape stops. `p` replaces them without asking.

A window under 70 columns wide shows one side at a time. `c` and `m` then ask before they start.

#### Exit status

Empty. `1`, after a message, if a directory on the command line can't be shown. `usage` for an option, or for more than two directories.

#### Notes

A directory of more than 4,080 entries is shown as far as that, or less if the task's RAM banks are full, and `fm` says so.

#### See also

`cp`, `mv`, `rm`, `fat`, `more`, `edit`.
