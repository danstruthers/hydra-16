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

### sheet

A program: a spreadsheet, on the screen or printed.

#### Syntax

```text
sheet [file]
sheet -p file [cell=text ...]
```

#### Arguments

*file*
: The sheet. Without `-p`, one that doesn't exist starts empty, and is made when it is saved.

`-p`
: Print what the cells come to, a row to a line with a tab between two cells, and open no screen.

*cell*`=`*text*
: With `-p`: put *text* in the cell first, as if it had been typed there. With no text, empty the cell. The file is not changed.
  There can be several, some 500 characters in all.

#### Description

A sheet has 52 columns, `A` to `AZ`, and 999 rows. A cell holds text, a number (`4.99`, `-3`, `2/3`) or a formula, which starts
with `=`. Text that begins with `'` is text whatever follows. What is typed in a cell can be 200 characters long.

| Key | What it does |
|---|---|
| The arrows, Page Up, Page Down | Move |
| Home; End | The row's first cell, then A1; the last column used, then the last row used |
| Any other character | Starts a new text for the cell. Return, Tab, Up and Down keep it and move; Escape leaves the cell as it was |
| Return, F2 | Change the cell's text |
| Delete, Backspace | Empties the cell |
| `/` | The menu: `s` saves, `g` goes to a cell, `q` quits |
| <kbd>CTRL</kbd>-<kbd>S</kbd>, <kbd>CTRL</kbd>-<kbd>O</kbd> | Saves; saves under another name |
| <kbd>CTRL</kbd>-<kbd>X</kbd> | Quits, after asking about changes that aren't saved |
| `?`, F1 | Shows the keys and the formulas |
| <kbd>CTRL</kbd>-<kbd>L</kbd> | Draws the screen again |

Return after a run of Tabs goes to the next row, in the column where the run began.

**A formula** is an expression of `calc`'s, with its operators, functions and constants, and these besides:

| Part | Is |
|---|---|
| `B2`, `$B$2` | A cell's value. An empty cell is 0, or empty text where it is compared with text |
| `sum(`*block*`)`, `average`, `min`, `max`, `count` | Of the numbers in a block such as `B2:B9`. Text and empty cells are passed over |
| `=`, `<>`, `<`, `>`, `<=`, `>=` | 1 if it is so, or 0. Text is compared without regard to capitals, and any number is below any text |
| `and(`*a*`,` *b* ...`)`, `or(`*a*`,` *b* ...`)`, `not(`*a*`)` | 1 if all are so, if any is, if *a* isn't; or 0 |
| `if(`*test*`,` *a*`,` *b*`)` | *a* if the test isn't 0, or *b* |
| `"`*text*`"` | Text |

Names can be in capitals or small letters. The numbers are exact, as `calc`'s are. A number is shown to 12 digits, or with its
column's decimals, but is kept whole.

**What a cell shows when it can't be worked out:**

| It shows | Cause |
|---|---|
| `#div0` | Division by 0, or the average of no numbers |
| `#circle` | The cell depends on itself |
| `#name` | There is no function of the name |
| `#text` | A sum with text |
| `#num` | A function with no answer, such as the log of 0 |
| `#big` | A number of more than 255 bytes, which is some 600 digits |
| `#formula` | It can't be read |

A row of `#` is a number too wide for its column.

**The file** is text, with a line for each cell: its name, a space, and what was typed. Two other lines set up a column: `width A 14` its
width, 3 to 99 characters (10 without it), and `format B 2` the decimals shown, 0 to 9. A line that starts with `#` is passed
over, and isn't kept when the sheet is saved. A sheet is saved to a new file first, which then takes the old one's name.

#### Exit status

Empty. `usage` for a bad command line. Otherwise the message, such as `budget.sht: not found`.

#### Errors

| Message | Cause |
|---|---|
| *file*`: line `*n*`: not a cell` | A line of the file isn't a cell, a width or a format |
| *file*`: line `*n*`: no room for any more` | The task's RAM banks are full. 384K holds some 7,800 cells |
| *text*`: not a cell and its text` | With `-p`: a change that isn't *cell*`=`*text* |

#### Notes

There is no undo, and no way yet to copy cells, or to add or remove rows and columns.

#### See also

`calc`, `edit`.
