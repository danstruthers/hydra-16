## **fm: a file manager**

*Built* (31 December 2026) as this plan says, steps 1 to 4: `hydra-os/programs/fm`, 21K, on the SD card.  Step 5, on the board, is
left.  The tests are `tests/suites/fm.js`.  What came out differently is in section 9.

**In short:**

* **`fm` shows two folders side by side**, and copies, moves, renames and removes files between them by a key each.  No paths to
  type.
* **It uses the commands that are there** (`cp`, `mv`, `rm`, `fat`, `more`, `edit`), so files are treated as at the prompt, and the
  program stays small.
* **It lives on the SD card**, in `/sd/0/bin`, not in the ROM.
* **Nothing is removed or replaced without being asked.**

---

### **1. What it looks like**

```
 /sd/0/lessons                         | /pc
 ..                                    | ..
>week1/                                | *notes.txt        812 2026-12-30
 week2/                                | *tides.csv      4,120 2026-12-29
 race.bas            2,304 2026-12-28  |  letter.txt       331 2026-12-12
 song.zsm           18,020 2026-12-01  |
                                       |
 5 files, 20K here     14.2M free      | 2 marked, 5K
 Copy  Move  Rename  New folder  Delete  View  Edit  Go to  PC card  Help  Quit
```

* **Folders first, then files by name**; by date or size with a key.
* **In a window narrower than 70 columns there's one pane**, and Tab turns to the other.
* **It's one screen in any size**: a serial terminal of 80 x 24, and the Vera X's three.

---

### **2. The keys**

| Key | What it does |
| :-- | :-- |
| Up, Down, Page Up, Page Down, Home, End | Choose a file |
| Tab | The other pane |
| Enter | A folder: into it.  A program: run.  Anything else: looked at (section 3) |
| Backspace | The folder above |
| Space | Mark it, and go on.  `*` marks all of them, or none |
| `C` | Copy what's marked (or the chosen one) to the other pane's folder |
| `M` | Move it there |
| `R` | Rename it |
| `N` | A new folder |
| `D` | Delete it: asks, and says how many files and folders |
| `V`, `E` | View it, edit it |
| `G` | Go to a place: the cards, the RAM disk, the ROM, the PC, or a path typed |
| `P` | Copy it to a PC's card (`fat -w`) in a slot you choose: `0` to `f`, or `v`, the Vera X's own socket |
| `S` | Order: name, date, size |
| `/` | Find by the first letters |
| `!` | A command line, in this folder |
| `H`, `Q` | Help, quit |

**On `F` keys:** F5, F6, F7 and F8 copy, move, make a folder and delete too, as in other file managers, but letters come first: not
every terminal sends the F keys.

---

### **3. What Enter does with a file**

| It's | So |
| :-- | :-- |
| A folder | Shown in this pane |
| A program | Run, and "press a key" after it |
| Text | `more` |
| `.bas`, `.fs`, `.hl` | Asks: run it, or edit it |
| `.zsm`, `.mml` | `play` |
| `.idml` | `textsurf` |
| `.sht`, `.csv` | `sheet` |
| Anything else | `xd`, its bytes |

Text is told by its first bytes, as `file` does.

---

### **4. How it does its work**

* **Each job is a command line for the shell**, in a copy of `fm`'s own place: `cp -r 'week1' '/pc'`.  Names are quoted, so spaces
  and other odd characters are safe.
* **A command's arguments hold 4,096 bytes**, so many marked files go in several commands.
* **Files already there**: `fm` looks first, and asks once for all of them: replace, skip, or stop.
* **What went wrong is shown** as the command says it, and the marks stay on what wasn't done.
* **A folder's list is kept in RAM banks**, some 48 bytes a file.  One 8K bank holds 170 files, so 2,000 files take 12.
* **A HyBase folder** (`/db`) can be looked at, but not copied into or deleted from.

**Speed**, from what the commands take now, on an emulated 2.0A (measured): `ls /bin` takes 1.05 s for some 80 files, and
`ls -l /bin`, with sizes and dates, 4.64 s.  Copying a 20K file on the card takes 0.7 s.  `fm` doesn't need `ls -l`'s time: a folder read
gives each file's size and date with its name.

---

### **5. Where it lives, and its size**

A C program of some 16K to 20K.  The ROM has 16K left in one bank, and `fm` isn't needed to start or repair a Hydra, so it goes on
the card: `/sd/0/bin/fm`.  A card's `bin` joins `/bin`, so `fm` is typed like any command.

**A card you already have** needs it copied: from the new card image, or through `/pc`.  A Hydra without a card doesn't have it.

---

### **6. The steps**

| Step | What | Tested by |
| :-- | :-- | :-- |
| 1 | The panes: listing, moving about, sizes, marks, orders | Keys typed, on a serial terminal and on the screen in each size; folders of none, 1 and 2,000 files; a card taken out |
| 2 | Copy, move, rename, new folder, delete | The card looked at after each on the PC; odd names; files already there; a full card; a read-only folder |
| 3 | Enter, view, edit, the command line | Each kind of file; the screen drawn again after each |
| 4 | The PC's card, going to places | A FAT image checked as `fat`'s tests do |
| 5 | On the board | Your card, with your keyboard and screen |

---

### **7. Left out**

* **Looking inside a FAT card or a `tar` file as if it were a folder.**  A FAT driver would do that for every program: it's what to
  build if it's wanted.
* **The mouse.**  It could come later: `textsurf` has it already.
* **Undo of a delete.**  HydraFS gives the space back at once.

---

### **8. To decide**

1. **On the card (proposed), or in the ROM's last bank?**
2. **The letters as they are**, or the F keys first?

---

### **9. As it was built**

* **On the card, letters first**, as proposed; the F keys work too.
* **The commands are started without a shell**, with the names as their arguments, so names need no quoting.  Their output comes through
  a pipe: each file is said as it's done, and at the end the first thing that went wrong.  Esc or Ctrl-C stops one.  Keys typed while one
  works are kept, and acted on after it.
* **`P` asks for the card's number**: a card that hasn't been used since the start isn't listed anywhere, so there's no list to choose from.
  It says that files there by the same names are replaced, and doesn't look for them first.
* **`L` looks at both folders again** (another card put in, files made by another program).
* **A question at 40 columns**: with one pane, `C` and `M` ask first, for the other folder can't be seen.
* **Found on the way**: HydraFS listed only the first 1,024 files of a folder, so `ls`, `rm *` and `cp -r` missed the rest, and `mv` to
  another disk removed them uncopied.  Mended (`base/modules/storage/hfs/srv.s`), with a test (`folders-listed`).
