## **sheet: a spreadsheet**

*A plan* (30 December 2026).  Nothing is built, and it waits for the user's yes.  Sizes and times are estimates unless they're
marked as measured.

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
| Arrows, Page Up, Page Down, Home | Move about |
| Any character | Fill the cell in: Enter keeps it and goes down, Tab goes right, Esc leaves it as it was |
| F2, or Enter | Change what's there |
| Delete | Empty it |
| `/` | The menu, below |

**The menu**, a letter each: Save, Open, Copy a block, Fill down or right, Insert and Delete a row or column, column Width, how
numbers are shown (Format), Go to a cell, CSV, Undo, Quit.

**From the prompt:** `sheet budget.sht` opens it.  `sheet -p budget.sht` prints what the cells come to, for a script or a pipe.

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
* **What's wrong is said in the cell**: `#div0`, `#circle`, `#name`, `#text`, `#big`.

---

### **4. Exact numbers, and what that means**

* **Nothing is lost.**  A PC's spreadsheet keeps some 15 digits; this keeps them all.  That's worth showing in a lesson.
* **They can grow.**  Interest of 1.05 for 100 years has 200 decimals.  A number stops at 255 bytes, some 600 digits, and the cell
  then says `#big`.  Money is rounded each year anyway: `round(B2*1.05, 2)`.  `calc`'s `round` takes only one number today, so
  it gets the second.
* **Shown is not kept.**  A column shows as many decimals as you choose.  A third is shown as `0.33`, and stays a third.

---

### **5. How big, how fast**

| | |
| :-- | :-- |
| The grid | 52 columns (A to AZ) by 999 rows |
| Cells filled | Some 3,000 on a Hydra with 384K of RAM, at 60 bytes or so each, in RAM banks |
| A sum of two numbers | 3 ms with its reading, on a 2.0A (measured with `calc`) |
| A formula of three sums | Some 15 ms |
| 200 of them | Some 3 s |

* **Only what depends on the changed cell is worked out again**, so most changes take well under a second.  Keys typed meanwhile
  aren't lost.
* **A formula is kept as it was typed and in a short form**, so its text isn't read again each time.
* **A 1.8 board takes twice as long.**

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
* **CSV**: read, and written with what the cells come to, or with the formulas.
* **It's written to a new file first**, which then takes the old one's name, so a power cut leaves one or the other.

---

### **7. The program**

C, some 24K: a screen like `edit`'s (20K, measured), the expressions of `calc` (7K, measured), and the number libraries in the ROM.
A program has some 30K for its code, its variables and its stack, so **this is the tight part**.  If it doesn't fit, what's used
least (files, CSV, the menu's rarer entries) goes into bank programs, loaded when wanted, as the C kit already does.

---

### **8. The steps**

| Step | What | Tested by |
| :-- | :-- | :-- |
| 1 | Cells, formulas, working out: `sheet -p FILE`, with no screen | A few hundred sheets made at random, each checked against a second working out on the PC; circles; what's wrong |
| 2 | The screen: moving, typing, saving | Keys typed on a serial terminal and on the screen in each size |
| 3 | The menu: copy, fill, rows and columns, widths, formats, undo | Cells in formulas after each; undone, the same file as before |
| 4 | CSV, and a full sheet | Files from a PC's spreadsheet; 3,000 cells; a power cut at a save |
| 5 | On the board | A real budget, on your screen |

Step 1 comes first because it shows whether the speed and the size are as this plan says.  If they aren't, I'd come back to you
before the screen.

---

### **9. Left out, for now**

* **Charts.**  The Vera X could draw one in a later step.
* **HyBase tables as sheets.**  CSV carries them across meanwhile.
* **Dates as numbers, several sheets in one file, colours.**

---

### **10. To decide**

1. **Exact numbers, as everywhere on the Hydra (proposed)**, or cut to 15 digits or so, as on a PC, so that nothing ever says `#big`?
2. **Is 52 by 999 enough?**
3. **Which first: `fm` or `sheet`?**  Proposed: `fm`.  It's smaller, and useful every day.
