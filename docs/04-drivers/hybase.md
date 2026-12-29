# HyBase: databases

**HyBase** keeps tables of records in one file, and shows them as folders and files: `/db/school/students/ann` is Ann's
record, and `/db/school/students/ann:grade` her grade.  So every program that reads a file can ask a database, and
no language needs a library for it.  It's a driver, `#h` (`hydra-os/modules/hybase`).

**For now it only reads.**  A database is made on the PC, with [`hybase.js`](../08-emulator.md#hybasejs-databases), and read
and asked here; changes come next.  [Its plan](../design/plans/HYBASE.md) has the whole design, and the file's format.

## Contents

1. [Starting it, and opening a database](#starting-it-and-opening-a-database)
2. [The files](#the-files)
3. [Names](#names)
4. [Questions](#questions)
5. [`ask`: many questions](#ask-many-questions)
6. [How it works](#how-it-works)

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
ask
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
| `/db/NAME/ask` | [The answer](#ask-many-questions) to the question written to it |
| `/db/NAME/TABLE/` | A folder: the table's records, each once, in the order of their keys (numbers in the numbers' order) |
| `/db/NAME/TABLE/KEY` | A record: `column=value`, a line each, for the columns that have something |
| `/db/NAME/TABLE/KEY:COLUMN,COLUMN` | Those columns' values, a tab between them; `KEY:` alone, all of them |
| `/db/NAME/TABLE/CONDITIONS` | A folder: [the records they're true of](#questions) |
| `/db/NAME/TABLE/CONDITIONS:COLUMN,COLUMN` | Those records' values, a line each; `TABLE/:` is the whole table |

In a value, a new line, a tab and a backslash are `\n`, `\t` and `\\`, so a record's line is always one line.  A record's
time (`ls -l`) is when it was last changed.  Nothing in a database can be
changed for now.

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

## Questions

A name with `=` in it is a question, and the folder it names has the records that answer:

```
% ls '/db/school/students/grade=11..'
ada
grace
alan
% cat '/db/school/students/grade=11..:name,grade'
ada	11
grace	11
alan	12
```

(rc looks for files where it sees a `*`: quote such a name.)

| Condition | True of |
| :--- | :--- |
| `grade=11` | 11 |
| `grade=11..`, `grade=..11`, `grade=10..12` | 11 and above; 11 and below; 10 to 12, both ends in |
| `name=a*` | Text that starts with `a` |
| `grade=` | Every record that has a grade |

* **A comma is "and"**: `grade=11..,name=a*`.  So is a question in a question's folder: `grade=11../name=a*`.  "Or" is two
  questions.
* **The first condition gives the order**, if its column is the key or has an index, and only the records it's true of are looked
  at.  Without an index every record is looked at, and the answer comes in the keys' order.
* **The folder is a folder**: `ls -l`, a record in it (`grade=11../ada`; `not found` if the conditions aren't true of it), `tar`.
  Bound somewhere it's a view, asked afresh each time it's read: `bind '/db/school/students/grade=11' /n/eleven`.
* **Nobody** is an empty folder, or an empty file, not an error.  A column that isn't, and a bound that isn't a number for a
  number's column, are `invalid argument`.
* **At most** 16 conditions (then it's `too big`), in a path's 127 characters.
* **A file of many records' values** has no length to show in `ls -l`, as it's made while it's read: what's there is how much is
  ready.

---

## `ask`: many questions

Opening a file costs more than the answer.  A program with many questions opens `/db/NAME/ask` once, to read and write, writes
a question, reads the answer to its end, and writes the next.  A question is a name as above, from the table on, and one with
no `:` is answered too: a record as its lines, a folder as its keys, a line each.

| Language | One question, its answer printed a line at a time |
| :--- | :--- |
| HyBASIC | `OPEN "/db/school/ask" FOR BINARY AS #1`, then `PRINT #1, "students/grade=11..:name"` and `DO UNTIL EOF(1): LINE INPUT #1, a$: PRINT a$: LOOP` |
| hylang | `(def {f} (open "/db/school/ask" :update))`, then `(write-to f "students/grade=11..:name")` and `(read-line f)` until it's `NIL` |
| HyForth | `s" /db/school/ask" r/w open-file throw constant f`, then `s" students/grade=11..:name" f write-file throw` and `pad 80 f read-line` |

By name, with no `ask`, each reads `/db/school/students/grade=11..:name` as any file.

* **A question that's wrong** fails the write, with the error its name would have; a key not there is `not found`.
* **The first read after a question starts the answer**, wherever the file's place is, so there's no need to go back to 0.  A
  program that will go back *in* an answer goes to 0 before it reads any: then a place in the answer is the file's place.
* **A read can give less than it asked for** before the end, when a search has looked for long enough.  Only 0 bytes is the
  end.
* **Each open has its own question**, of 126 characters at most, less its database's name (`name too long`).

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
  clients wait too.  A search gives way after 128 records, or 16 pages read, and goes on from there once whoever was waiting has
  been answered: a value asked for as another program searches a whole table waited 125 ms at the worst (570 on a 1.8).

| With 5,000 records of 40 bytes, the page not in the cache | 2.0A | 1.8 |
| :--- | --: | --: |
| A value by its key, on `ask` | 11 ms | 41 ms |
| The same, opened by its name, read and closed | 15 ms | 49 ms |
| The whole table read through (`people/:`) | 9 s | 26 s |

By an index, each record is a page of its own to read: 550 of them took 4.8 s (19.6).  So an index is for finding a few among
many; for a tenth of the table, its order costs about half of reading everything.
