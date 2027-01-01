## **sheet: a spreadsheet**

*Built, but for the try on the board* (the plan is of 30 December 2026).  Steps 1 to 4 are done (31 December): the cells and their
formulas, the screen, the menu with undo, and files for a PC's spreadsheet (CSV).  Times and sizes marked as measured are from the
emulator.

**In short:**

* **`sheet` is a small spreadsheet**: a grid of cells with text, numbers and formulas, that works itself out again as you change it.
* **Its numbers are the Hydra's, and exact.**  0.1 + 0.2 is 0.3, and a third times three is 1.
* **Its files are plain text**, which any editor or language can read, and it reads and writes CSV for a PC's spreadsheet.
* **It lives on the SD card**, in `/sd/0/bin`.

---

### **1. What it looks like**

```
 C5  =sum(C2:C4)                                              budget.sht  changed
      A               B          C          D
  1  Item            Price      Number     Cost
  2  Pencils          0.25         30       7.50
  3  Paper            4.99          2       9.98
  4  Card             1.20         12      14.40
  5  Total                         44      31.88
  6

 Type to fill it in.  / menu   F2 edit   ? help
```

* **The top line** has the chosen cell and what's really in it.  The grid has what it comes to.
* **It fits any window**: a serial terminal of 80 x 24, and the Vera X's three sizes.

---

### **2. How it's used**

| Key | What it does |
| :-- | :-- |
| Arrows, Page Up, Page Down | Move about |
| Home | The row's first cell; again, A1 |
| End | The last column used; again, the last row |
| Any character | Fill the cell in: Enter keeps it and goes down, Tab goes right, Esc leaves it as it was |
| F2, or Enter | Change what's there |
| Delete | Empty it |
| `/` | The menu, below |
| `?` | The keys and the formulas, on one screen |
| Ctrl-Z | Undo the last change; again, the one before it |
| Ctrl-Y | Redo: make it again |
| Ctrl-S | Save |
| Ctrl-O | Save under another name: `NAME.csv` for a PC's spreadsheet |
| Ctrl-X | Leave, as Quit does |

**Enter after Tabs** goes to the next row, at the column the Tabs began in, so a table is typed a row at a time.

**A formula that can't be read** stays the chosen cell, and the last line says why: Enter changes it.

**The menu**, a letter each:

| | |
| :-- | :-- |
| **Open** | Another sheet, or a CSV file, in this one's place.  It asks whether to save this one first |
| **Save** | The file is written |
| **Copy** | Move to the block's last cell, and Enter; then to where it goes, and Enter |
| **Fill** | Mark a block the same way: its first row is copied down it.  (Its first column, if it's one row high; it asks, if it's both) |
| **Insert** | Row or Column, and how many: they go in before the chosen cell |
| **Delete** | Row or Column, and how many, from the chosen cell on.  Or Block: mark one, and its cells are emptied |
| **Width** | The chosen column's, 3 to 99 characters |
| **Places** | How many decimals the column shows, 0 to 9, or all |
| **Undo**, **Redo** | As Ctrl-Z and Ctrl-Y |
| **Go to** | A cell, by its name |
| **Quit** | Leave, as Ctrl-X does |

* **A question may have an answer in it already** (a width, a file's name).  Enter takes it, and what you type takes its place.
  Backspace or an arrow first, and you change it.
* **A copied formula's cells move with it**: `=B2*C2` copied a row down is `=B3*C3`.  `$B$2` stays.
* **When a row or column goes in or out, every formula still names the cells it did.**  `sum(B2:B9)` with a row put in at 5 is
  `sum(B2:B10)`.  A cell that's been taken out is `#ref` in the formulas that named it.
* **Undo goes back to the sheet's opening**, as long as there's room to keep what was there.  Then the file's name no longer says
  `changed`.  When the sheet fills the memory, the oldest changes are forgotten first.
* **A change that there's no room for isn't made by halves**: it's put back, and the last line says so.

**From the prompt:** `sheet budget.sht` opens it.  `sheet -p budget.sht` prints what the cells come to, for a script or a pipe: a
row a line, a tab between two cells.  Changes can follow, to ask "what if": `sheet -p budget.sht B2=0.30` prints it with that
price, and leaves the file alone.  (Some 1,100 characters of them at most.)  `sheet -c` is the same, but prints CSV:
`sheet -c budget.sht > budget.csv`.

---

### **3. What a cell can hold**

| You type | It is |
| :-- | :-- |
| `Pencils` | Text |
| `4.99`, `-3`, `2/3` | A number |
| `=B2*C2` | A formula |
| `'2026` | Text, though it looks like a number |

**Formulas** are `calc`'s expressions, which the books already teach, with cells in them:

* **Cells**: `B2`.  A copied formula's cells move with it, and `$B$2` doesn't.
* **Blocks**: `sum(B2:B9)`, and `average`, `min`, `max`, `count`.
* **Sums**: `+ - * / % ^`, and `calc`'s functions: `sqrt`, `sin`, `log`, `round`, `abs` and the rest.
* **Choices**: `if(B2 > 10, "many", "few")`, with `= <> < > <= >=`, `and`, `or`, `not`.
* **What's wrong is said in the cell**:

| It says | Because |
| :-- | :-- |
| `#div0` | It divides by 0, or it's the average of no numbers |
| `#circle` | It needs itself, or something that does |
| `#name` | It names a function there isn't: `=foo(1)` |
| `#text` | It does a sum with text |
| `#big` | A number is longer than a cell can hold |
| `#num` | The function can't do it: the log of 0, `5.5 % 2` |
| `#formula` | It can't be read: `=2*(3` |
| `#ref` | A cell it names was taken out, or a copy would name one off the sheet |

**The finer rules:**

* **An empty cell is 0 in a sum, and `""` where it's compared with text.**
* **`sum`, `average`, `min`, `max` and `count` pass over text and empty cells.**  All but `count` come to what's wrong, if a cell
  they're of is wrong.
* **Comparing gives 1 or 0.**  Text is compared in capitals or small letters alike, and any number is below any text.
* **`if` works out both answers and shows one**, so what's wrong with the other doesn't matter.  A circle always does.
* **Capitals or small letters**: `=SUM(b2:B9)` is the same as `=sum(B2:B9)`.

---

### **4. Exact numbers, and what that means**

* **Nothing is lost.**  A PC's spreadsheet keeps some 15 digits; this keeps them all.  That's worth showing in a lesson.
* **They can grow.**  Interest of 1.05 for 100 years has 200 decimals.  A number stops at 255 bytes, some 600 digits, and the cell
  then says `#big`.  Money is rounded each year anyway: `round(B2*1.05, 2)`.  `calc`'s `round` takes the second number too now.
* **Shown is not kept.**  A column shows as many decimals as you choose.  A third is shown as `0.33`, and stays a third.

---

### **5. How big, how fast**

Measured, in the emulator, on a 2.0A:

| | Planned | Measured |
| :-- | :-- | :-- |
| The grid | 52 columns (A to AZ) by 999 rows | The same |
| Cells filled, with 384K of RAM | Some 3,000 | 7,867, half of them formulas |
| The chosen cell moved | | 34 ms, and some 100 characters sent |
| A cell typed in a small sheet | | 0.1 s, and some 330 characters sent |
| A formula of three sums | Some 15 ms | 6.7 ms, with its reading and printing |
| 200 of them | Some 3 s | 1.3 s |
| A sum of 900 cells | | 0.6 s |
| A chain of 999 formulas | | 2.9 s |
| Opening 1,000 cells, and printing them | | 2.5 s |
| Opening a CSV file of 3,600 cells, 600 of them formulas | | 6.3 s, and 13.8 s on a 1.8 board |
| Saving them | | 3.7 s, and 10.6 s on a 1.8 board |
| Starting it, with a small sheet | | 1.1 s, and 3.4 s on a 1.8 board |
| A formula filled down 500 rows | | 2.6 s, and 1.1 s to undo |
| A row put in above 900 formulas | | 6.5 s, and 7.8 s to undo |

* **Only what depends on the changed cell is worked out again**, so most changes take well under a second.  Keys typed meanwhile
  aren't lost.
* **What it's made of** is in the comments of `cells.c` and `eval.c`: a cell is found by its column and row in some 150 cycles; a
  formula is looked at once for each change, after those it needs, and a chain of any length takes no stack.
* **A formula is kept as it was typed and in a short form**, so its text isn't read again each time.
* **A 1.8 board takes twice as long.**
* **The screen is drawn a row at a time**, and only the rows a change reached.  Blanks at a line's end aren't sent, and the terminal
  scrolls the grid itself.  So it can be used over a slow line.
* **What takes over half a second says so**: `Working it out ...`.

---

### **6. Its files**

`budget.sht`, a line a cell, in order:

```
# sheet 1
width A 14
format B 2
A1 Item
B2 0.25
D2 =B2*C2
```

* **Text, so everything else can use it**: `grep`, `edit`, BASIC, a program of a student's own that makes one.
* **It's written to a new file first**, `budget.sht.new`, which then takes the old one's name.  So a power cut leaves the old sheet or
  the new, whole.  If it comes between the two, `sheet budget.sht` finds the new one, and says the last save was cut off.

**CSV**, a PC's spreadsheet's files.  A file whose name ends in `.csv` is one, to open or to save.

Read:

* **Commas, semicolons or tabs** between the cells: the first line says which.
* **A PC's way of writing a number is understood**: `$1,234.56`, `(5.00)` for -5, `12%` for 0.12, `1.5E+03`.
* **What only looks like a number is kept as it is**: `02134`, `3/4`.  (A `'` goes before it, as if it had been typed so.)
* **Accents and the euro** come through, from UTF-8 or the older Latin-1.  A letter the Hydra hasn't got is `?`.
* **A file that doesn't fit isn't opened by halves**: it says which line has text of over 200 characters, or a cell past AZ999.
* **A decimal comma (`1,5`) stays text.**

Saved:

* **If there are formulas, it asks**: formulas, or values.  Sums, `sum`, `if` and `round` mean the same on a PC.  `%`, `log`, `pi` and
  `e` don't.
* **Values are as they're shown**: with the column's decimals, or 12 digits.  Widths aren't kept.
* **Saving a sheet as CSV makes a copy.**  The sheet keeps its own name, so its formulas aren't lost by the next Save.  A sheet opened
  from a CSV file is saved to it.

---

### **7. The program**

C, and the number libraries in the ROM.  A program has some 30K for its code, its variables and its stack, and step 2 left 2.5K of
it.  So with step 3 the screen moved out, into bank programs, as the C kit has them: each has 7.5K of a RAM bank to itself.

| | What | Size |
| :-- | :-- | :-- |
| `bin/sheet` | The cells, the formulas, reading a sheet, `sheet -p` | 21K, with 4K left |
| `lib/sheet/sheetscr.bp` | The screen, its keys and its menu | 7.4K, which is nearly all there is |
| `lib/sheet/sheetops.bp` | The changes, and undoing them | 7.4K |
| `lib/sheet/sheetio.bp` | Saving, CSV, and the help | 4.6K |

* **They're on the SD card beside it**, in `/sd/0/lib/sheet`.  A copy of `sheet` on another card needs that folder too, and says so
  if it isn't there.  `sheet -p` needs none of them, but for a CSV file.
* **The sheet is drawn before the last two are loaded**, which takes another half a second.  Keys typed meanwhile aren't lost.
* **Undo is a list in the sheet's own memory** of what each changed cell had.  Redo is the same, the other way.

---

### **8. The steps**

| Step | What | Tested by |
| :-- | :-- | :-- |
| 1 | Cells, formulas, working out: `sheet -p FILE`, with no screen | A few hundred sheets made at random, each checked against a second working out on the PC; circles; what's wrong |
| 2 | The screen: moving, typing, saving, Go to | Keys typed on a serial terminal and on the screen in each size |
| 3 | The menu: copy, fill, rows and columns, widths, decimals, undo | 6 sheets made at random, 20 changes to each, the file after every one checked against the PC's own; all undone, and all redone; a sheet that fills the memory |
| 4 | CSV, Open, and a full sheet | CSV files made at random, as PCs write them, each against the PC's own reading; 3,000 cells; the power cut after each block of a save |
| 5 | On the board | A real budget, on your screen |

Step 1 comes first because it shows whether the speed and the size are as this plan says.  If they aren't, I'd come back to you
before the screen.

---

### **9. Left out, for now**

* **Charts.**  The Vera X could draw one in a later step.
* **HyBase tables as sheets.**  CSV carries them across meanwhile.
* **Dates as numbers, several sheets in one file, colours.**

---

### **10. What was decided**

The user said to build it as proposed (31 December):

1. **Numbers are exact**, as everywhere on the Hydra.
2. **The grid is 52 by 999.**
3. **`fm` came first.**
