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
`textsurf`, `.sht` and `.csv` files opened in `sheet`, and other files shown by `xd`. For a script, and for `.bas`, `.fs` and `.hl`
files, `fm` asks whether to run or edit it.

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
sheet -c file [cell=text ...]
```

#### Arguments

*file*
: The sheet, or a CSV file if its name ends in `.csv`. Without `-p` or `-c`, one that doesn't exist starts empty, and is made when it
  is saved.

`-p`
: Print what the cells come to, a row to a line with a tab between two cells, and open no screen.

`-c`
: The same, but print CSV.

*cell*`=`*text*
: With `-p` or `-c`: put *text* in the cell first, as if it had been typed there. With no text, empty the cell. The file is not changed.
  There can be several, some 1,100 characters in all.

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
| `/` | The menu, below |
| <kbd>CTRL</kbd>-<kbd>Z</kbd>, <kbd>CTRL</kbd>-<kbd>Y</kbd> | Undoes the last change; makes it again |
| <kbd>CTRL</kbd>-<kbd>S</kbd>, <kbd>CTRL</kbd>-<kbd>O</kbd> | Saves; saves under another name |
| <kbd>CTRL</kbd>-<kbd>X</kbd> | Quits, after asking about changes that aren't saved |
| `?`, F1 | Shows the keys and the formulas |
| <kbd>CTRL</kbd>-<kbd>L</kbd> | Draws the screen again |

Return after a run of Tabs goes to the next row, in the column where the run began.

**The menu** is chosen from by first letters:

| Choice | What it does |
|---|---|
| Open | Opens another sheet or CSV file in this one's place, after asking about changes that aren't saved |
| Save | Saves |
| Copy | Copies a block from the chosen cell to the cell moved to, then to where it is asked to go |
| Fill | Copies a block's first row down it, or its first column to the right if it is one row high. If it has several rows and several columns, asks which |
| Insert | Puts in rows or columns before the chosen cell: how many is asked for |
| Delete | Takes out rows or columns from the chosen cell on, or empties a block |
| Undo, Redo | As <kbd>CTRL</kbd>-<kbd>Z</kbd> and <kbd>CTRL</kbd>-<kbd>Y</kbd> |
| Width | The column's width, 3 to 99 characters |
| Places | The decimals the column shows, 0 to 9, or `all` |
| Go to | Goes to a cell by its name |
| Quit | Quits |

In a copied formula, `B2` moves by as much as the formula did, and `$B$2` stays. When rows or columns are put in or taken out,
every formula is changed to name the cells it named before.

Undo goes back as far as the sheet's opening, unless the memory fills: then the oldest changes are forgotten first. A change that
there is no room for is put back whole.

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
| `#ref` | A cell it names was taken out, or a copy would name one off the sheet |

A row of `#` is a number too wide for its column.

**The file** is text, with a line for each cell: its name, a space, and what was typed. Two other lines set up a column: `width A 14` its
width, 3 to 99 characters (10 without it), and `format B 2` the decimals shown, 0 to 9. A line that starts with `#` is passed
over, and isn't kept when the sheet is saved. A sheet is saved to a new file first, *file*`.new`, which then takes the old one's name.
If the power goes between the two, `sheet` *file* finds the new one, and says that the last save was cut off.

**A CSV file** has a line for each row, and a comma, a semicolon or a tab between cells: the first line decides which. A cell in quotes
can have them in it. It is read as UTF-8 or Latin-1, and a character that the Hydra doesn't have becomes `?`.

| In the file | In the cell |
|---|---|
| `$1,234.56`, `(5.00)`, `12%`, `1.5E+03` | The numbers 1234.56, -5.00, 0.12 and 1500 |
| `02134`, `3/4` | Text |
| `1,5`, with a decimal comma | Text |
| `=`*formula* | A formula |

When a sheet with formulas is saved as CSV, `sheet` asks whether to write the formulas or their values. `-c` writes values. A value is
written as it is shown. Widths and decimals aren't kept. Saving a sheet as CSV leaves the sheet its own name, but one that was
opened from a CSV file is saved to it.

#### Exit status

Empty. `usage` for a bad command line. Otherwise the message, such as `budget.sht: not found`.

#### Errors

| Message | Cause |
|---|---|
| *file*`: line `*n*`: not a cell` | A line of the file isn't a cell, a width or a format |
| *file*`: line `*n*`: no room for any more` | The task's RAM banks are full. 384K holds some 7,800 cells |
| *file*`: line `*n*`: text too long` | A cell of a CSV file has more than 200 characters |
| *file*`: line `*n*`: past AZ999` | A CSV file has more columns or rows than a sheet |
| *text*`: not a cell and its text` | With `-p` or `-c`: a change that isn't *cell*`=`*text* |
| `its lib/sheet isn't there` | The directory with the rest of the program is missing (see the notes) |
| `lib/sheet is another sheet's` | That directory is from another version of `sheet` |
| `no RAM banks free` | The task has no RAM bank left for `sheet` |

#### Notes

Most of `sheet` is in the card's `lib/sheet` directory. To copy `sheet` to another card, copy that directory to the card's `lib` as well.
`sheet -p` works without it, unless the file is CSV.

A file that can't be read whole isn't opened.

#### See also

`calc`, `edit`.
