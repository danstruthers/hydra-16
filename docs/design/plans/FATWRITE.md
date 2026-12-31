## **Writing to a PC's card**

*A plan* (30 December 2026), approved and built the same day: steps 1 to 4 of section 6.  Step 5, a real card on the board, isn't
done.  The sizes and times are measured, in the emulator.

**In short:**

* **`fat` learns to write**: files and folders copied to a FAT card, folders made, and files and folders removed.  The card
  then goes straight into a PC, a camera or a phone.
* **No new driver.**  `fat` already reads the card's blocks as a file, `/dev/sd/N/data`, and that file can be written too.
  Neither the BIOS nor the kernel changes.
* **A card pulled out half way stays readable.**  The order of the writes is chosen so that the worst that's left is some
  lost space, which a PC's own check gives back.
* **It fits.**  `fat` was 6.6K and is 17.7K, more than the 10K this plan guessed.  It, `dis` and `db` are now compressed on the
  ROM disk, which gives the room back: 16K are left, as before.  `fat` starts 0.1 s later for it.

---

### **1. Why, and why this way**

`fat` reads a PC's card, but nothing goes the other way: a file made on the Hydra gets to a PC only by the serial line or by
the Node.js tools on a HydraFS card.  An ordinary card would need no software on the PC at all.

There are two ways to do it:

| | `fat` writes (**proposed**) | A FAT driver: `mount` a card, and every program uses it |
| :-- | :-- | :-- |
| How it's used | `fat -w 1 letter.txt` | `cp letter.txt /sd/1` |
| What it needs | Some 3.5K more in a program | Another file system beside HydraFS: 15K to 20K of ROM, and RAM in the `storage` task, or a task of its own (there are 16) |
| Names | Long names, by the program | The kernel's stat record holds 31 characters: longer names need a rule everywhere |
| Risk | Only to the card being written, only while `fat` runs | To every program's files |

The driver is nicer to use, but there isn't the ROM for it now, and most people would use it only to carry files across.  What's
written for `fat` (finding free space, long names, the order of the writes) would be the start of a driver later.

---

### **2. How it's used**

```
fat -w[v] disk path ... [:folder] files and folders copied to the card: into its root, or into :folder
fat -m disk folder ...            folders made
fat -d disk path ...              files, and empty folders, removed
fat -dr disk path ...             folders, and all that's in them, removed
```

* The disk is named as now: `1` is `/dev/sd/1/data`, and a file that's a card's image will do, so all of it can be tried
  without a card.
* **`-w` replaces a file of the same name**, as `cp` does, and says nothing.  `-wv` says each name as it's copied.
* A folder is copied with what's in it, and joined with one of that name that's there, as `cp -r` does.
* A name keeps its capitals and its length.  What FAT doesn't allow (`" * : < > ? \ |`) is refused, and said.
* A file keeps its own date.  A folder that's made has the Hydra's clock's.

The `:` before the folder says that it's on the card and not on the Hydra.  Without it, `fat -w 1 a b` couldn't tell whether `b`
is a file to copy or the folder to put `a` in.

---

### **3. What's written, and in what order**

A FAT card keeps a table of which cluster follows which (two copies of it), and a folder's entry says where its file starts.  A
file is written in this order:

1. **The bytes**, into free clusters.  Nothing on the card points at them yet.
2. **The table**: the clusters joined, in both copies.
3. **The folder's entry**, which makes the file real.  For a file replaced, the same entry now points at the new one.
4. **The old file's clusters** made free.

| If it stops after | What's on the card |
| :-- | :-- |
| 1 | As it was |
| 2 | As it was, with some space lost |
| 3 | The new file, with some space lost |
| 4 | All done |

So a file is always the old one or the new one, never half of each, and two files never share a cluster.  `storage` writes the
blocks in the order `fat` does, so nothing more is needed between the steps.

If the card comes out between the two copies of the table, they differ.  `fat` then won't write to it until a PC has checked it.

A new long name takes several entries.  They're written before the short one that makes them count.  When they cross into another
sector, a PC ignores the first part if the rest isn't there.

**FAT32 also notes how much space is free** (`FSInfo`).  `fat` marks that as unknown before its first change, and the PC counts
it again.  It's also where a search for space starts, so the search doesn't begin at the front of a full card every time.

---

### **4. What it refuses**

It checks each of these before it changes what they're about:

* exFAT, or sectors that aren't 512 bytes, as now.  **A new card of 64 GB or more is exFAT** until it's formatted as FAT32.
* A card whose two tables differ where they're used, or whose own mark says that it wasn't taken out cleanly: "check it on a PC
  first".  Writing to a damaged table could lose what's there.
* A HydraFS card.
* A folder whose own entry is damaged: `-dr` leaves it as it is.
* Not enough room for a file: its size is known first, so it's refused before a byte is written.

**The first 2 GB.**  `SEEK` goes no further, so files can only be put there.  A 32 GB card whose first 2 GB are full is "full" to
the Hydra, and the message says so.  Lifting that means a change to the kernel's `SEEK`, which isn't in this plan.

---

### **5. How fast**

On a 2.0A in the emulator, from a HydraFS card to a FAT32 one with clusters of 512 bytes, the worst case:

| What | `fat` | `cp`, HydraFS to HydraFS |
| :-- | --: | --: |
| A file of 200K | 7.6 s | 6.3 s |
| A folder of 40 small files | 8.4 s | 3.9 s |
| The same again, replaced | 6.8 s | |
| That folder removed | 1.7 s | |

Most cards have clusters of 4K to 32K, so they need fewer changes to the table.

---

### **6. The steps**

| Step | What | Tested by |
| :-- | :-- | :-- |
| 1 | Files written to the root and to folders: free space, both tables, short names, dates, a file replaced | FAT12, 16 and 32 images, read back by a checker on the PC that knows nothing of `fat`: both tables the same, no cluster used twice, no space lost, every other file as it was |
| 2 | Long names, folders made and copied whole, a folder grown past its cluster | The same, with the names Windows would give |
| 3 | `-d`, `-dr`, and all that section 4 refuses | The same, and a card left as it was by each refusal |
| 4 | The card pulled out | The image cut after every block written, for a file new and one replaced: each time the old file or the new one, and nothing else harmed |
| 5 | On the board (**not done**) | A real card, written by the Hydra, checked by Windows (`chkdsk`) and read there |

Step 5 needs your board and a card with nothing on it that matters.

---

### **7. Left out**

* **Formatting a card as FAT.**  A PC does it, and every new card up to 32 GB comes that way.
* **Renaming, and marking files hidden or read-only.**  A file that's read-only on the card isn't replaced or removed: that's
  said.
* **exFAT.**

---

### **8. Decided**

1. **`fat` writes, and there's no driver** (section 1).
2. **`-w` replaces a file without asking**, as `cp` does.
