# HyBase: databases

**HyBase** keeps tables of records in one file, and shows them as folders and files: `/db/school/students/ann` is Ann's
record, and `/db/school/students/ann:grade` her grade.  So every program that reads a file can ask a database, and
no language needs a library for it.  It's a driver, `#h` (`hydra-os/modules/hybase`).

**For now it only reads.**  A database is made on the PC, with [`hybase.js`](../08-emulator.md#hybasejs-databases), and read
here; questions (`students/grade=90..`) and changes come next.  [Its plan](../design/plans/HYBASE.md) has the whole
design, and the file's format.

## Contents

1. [Starting it, and opening a database](#starting-it-and-opening-a-database)
2. [The files](#the-files)
3. [Names](#names)
4. [How it works](#how-it-works)

---

## Starting it, and opening a database

It isn't started at boot: it's for those who want it, and it takes a task and nine RAM banks.  Two lines start it and
bind it (in [the boot script](../03-base/boot.md#hydraoss-boot-script) of your card, to have it always), and a line
to `/db/ctl` opens a database:

```
% start hybase
% mount '#h' /db
% echo open school /sd/0/school.hdb >/db/ctl
% ls /db/school
ctl
marks/
students/
% cat /db/school/students/ada
name=ada
surname=Lovelace
grade=11
% cat /db/school/students/ada:grade
11
```

* **`start hybase N`** gives its cache N RAM banks, 1 to 15 (8, if you don't say): 16 pages of 512 bytes a bank, shared
  by all the databases open.
* **Four databases** at once, and 16 files open in them.  The file can be on a card, in `/sram`, or on the ROM disk.
  HyBase has a namespace of its own with those three where they always are, so a file's name means the same to it
  whatever your shell has bound.  A file on your own `/ram` is named by its device: `'#fr/'$task/school.hdb`, in rc.
* **What `open` refuses:** a name that's taken (`already exists`), a file that's open by another name (`busy`), one that isn't
  a database (`invalid argument`), and one that's shorter than it says it is (`i/o error`).
* **`close NAME`** closes it, unless a file in it is still open (`busy`).

---

## The files

| File | Read |
| :--- | :--- |
| `/db/ctl` | The databases open, as the commands that open them (`open school /sd/0/school.hdb`); written, `open NAME FILE` and `close NAME` |
| `/db/NAME/ctl` | Its design, as the commands that would make its tables (`table students name:text grade:number`, `index students grade`) |
| `/db/NAME/TABLE/` | A folder: the table's records, each once, in the order of their keys (numbers in the numbers' order) |
| `/db/NAME/TABLE/KEY` | A record: `column=value`, a line each, for the columns that have something |
| `/db/NAME/TABLE/KEY:COLUMN,COLUMN` | Those columns' values, a tab between them; `KEY:` alone, all of them |

In a value, a new line, a tab and a backslash are `\n`, `\t` and `\\`, so a record's line is always one line.  A record's
time (`ls -l`) is when it was last changed.  Everything but `/db/ctl` is read-only for now.

`mount '#h' /n/x school` puts one database alone anywhere.

---

## Names

* **A key** is a name.  What a name can't have, and what a question uses, is written `%` and two hex digits: `/ = : , %`,
  control characters, a `*` at the end, `..`.  So the key `half/day` is `half%2Fday`, and `ls` shows it so.
* **A number** as a key can be written any way that's equal to it: `10`, `10.0` and `20/2` are one record (the `/` as `%2F`).
* **A long key**: a folder's names have 31 characters at most.  A longer one is listed as its first 22, `~` and 8 hex
  digits (its CRC-32), and that name opens it, as the whole one does.
* **`not found`** is a key, a table or a database that isn't there; **`invalid argument`**, a column that isn't.

---

## How it works

* **A file is read through a cache**, found by a hash of the page's number; the page given up is one that hasn't been
  used since the last time round.  Every page read is looked over first, so a damaged file gives `i/o error`, not a
  driver gone wrong.
* **A search** goes down a tree of pages, two to four deep in a table of 700, by halves in each.  Whole numbers are compared where
  they lie, others by the [numbers library](../09-programming/libraries.md).
* **A text is never kept whole.**  It's made as it's read, 512 bytes of it held, so a record or a design can be any length.
  A folder being read keeps the last key it gave, and goes on after it.
* **It asks the storage driver for pages while it's being asked itself.**  While it waits for the card its other
  clients wait too.
* A value opened by its name, read and closed takes some 9 ms on a 2.0A board and 19 on a 1.8, among 700 records.
