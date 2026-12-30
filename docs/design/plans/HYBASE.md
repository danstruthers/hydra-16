## **HyBase: a database that is a folder tree**

*Built* (28 and 29 December 2026): [its questions](#decide) decided, and [all eight steps](#steps) done but the trial on a real board.  Times marked *measured* are
the emulator's, with C programs; the emulator adds no write delay of the card's own, so a real card is slower.  The rest
are estimates, and the steps check them.  2.0A is the board at 7.16 MHz; 1.8 is a 1.8C or 1.8D.

**In short:**

* **HyBase is a driver**, `#h`, bound at `/db`.  A database is a file on a disk, and a folder tree in `/db`.
* **A question is a name.**  `/db/school/students/ann:grade` reads as `95`; `/db/school/students/grade=90..` is a folder
  of the records it's true of.  There's no query language, and no language on the Hydra needs a new built-in.
* **A transaction is a private copy of the tree.**  Bound over the real one, it holds a program that knows nothing of
  transactions.
* **A save is whole or it didn't happen**, whatever moment the power goes.  Changed pages go to new places, and one block
  written last makes them the database.
* **Cost:** two banks of the paged ROM, one task once it's started, and 96K of that task's RAM banks with one
  database open.
* **Eight steps**, the first seven each tested on its own.  Reading works after step 3, and safe writing after step 5.

### **Contents**

1. [What it's for, and what it isn't](#for)
2. [The tree](#tree)
3. [Names that are questions](#names)
4. [`ask`: questions on a file kept open](#ask)
5. [Records as text](#text)
6. [Changing things](#change)
7. [Transactions](#txn)
8. [`log`: what changed](#log)
9. [The file](#file)
10. [Saving safely](#save)
11. [The driver](#driver)
12. [The languages](#languages)
13. [Budgets](#budgets)
14. [The steps](#steps)
15. [Risks](#risks)
16. [Left for later, and not chosen](#later)
17. [Decided](#decide)
18. [Links between tables](#links) (agreed, not built)

---

<a id="for"></a>
### **1. What it's for, and what it isn't**

A class's records, a stock list, readings from a sensor, a game's things and its saves: hundreds to some tens of thousands
of small records, found by key or by a column, from any language, by several programs at once.

It isn't for large values (a record is 240 bytes at most), for joins and totals (a program does those for now), or for
several writers at the same moment (one at a time).

---

<a id="tree"></a>
### **2. The tree**

```
/db/                                 the databases open now
    ctl                              open NAME FILE, close NAME, make NAME FILE
    school/                          a database
        ctl                          reads as the commands that would make its tables; takes the same commands
        log                          each change, as it's saved
        new                          a transaction begun: reads as its number (this and log aren't listed)
        ask                          questions on a file kept open
        students/                    a table
            ann                      a record
            bob
        1003/                        transaction 1003, for as long as new is open: the whole tree again
```

* A table's name starts with a letter and isn't `ctl`, `log`, `new` or `ask`, so it can't be taken for a transaction or
  for one of the files.  `/db`'s databases follow the same rule.  After the letter come letters, digits, `_` and `-`, 15
  characters in all; so with a column's name.  A table has 32 columns at most.
* **A table's folder lists its records and nothing else**, each once, in the order of their keys.  Questions can be
  opened but aren't listed, so `ls`, `tar` and `walk` see each record once.  Nor (*as built*) are `new`, `log` and a transaction's
  folder: `cp -r` or `grep -r` would begin a transaction, and wait for ever at the log.
* `mount '#h' /n/x school` puts one database alone anywhere: the mount's spec is the database's name, so that name is 8
  characters at most.
* **`ctl` reads as commands**, as `/proc/N/ns` does: `cat /db/school/ctl` is a copy of the design, and written to an
  empty database's `ctl` it makes the same tables.

```
table students name:text grade:number year:number
index students grade
```

| Command (in a database's `ctl`) | What it does |
| :-- | :-- |
| `table NAME KEY:KIND COLUMN:KIND ...` | A table made; its first column is the key.  KIND is `text` or `number` |
| `column TABLE NAME:KIND` | A column added at the end; the records there have nothing in it |
| `index TABLE COLUMN` | An index made (and filled) |
| `drop TABLE`, `drop TABLE COLUMN` | A table, or a column's index, taken away |
| `save` | In a transaction's `ctl`: its changes made the database |

Each line is done, and saved, as it ends; one that's refused is its write's error, with those before it done.

---

<a id="names"></a>
### **3. Names that are questions**

A name in a table's folder is one of three things:

| It has | It is | Read as |
| :-- | :-- | :-- |
| Neither `=` nor `:` | A record, by its key | Text, a line a column |
| `=`, no `:` | The records that match: a folder | A folder of records (the same ones: the same qids) |
| `:` | Values: a file | Text, a line a record, a tab between columns |

```
students/ann                              Ann's record
students/ann:grade                        95
students/ann:grade,year                   95 <tab> 2
students/grade=90..                       a folder: everyone at 90 or above
students/grade=90../ann                   Ann's record again
students/grade=90..,year=2:name,grade     a line each: name, grade
students/:                                the whole table, every column
```

| Condition | True of |
| :-- | :-- |
| `grade=90` | 90 |
| `grade=90..` | 90 and above |
| `grade=..60` | 60 and below |
| `grade=80..90` | 80 to 90, both ends in |
| `name=an*` | Text that starts with `an` |
| `grade=` | Every record that has a grade |

* **The comma is "and".**  "Or" is two questions.  A question in a question's folder is "and" too: `grade=90../year=2` is
  `grade=90..,year=2`.  So a view answers questions, as a table does.
* **The first condition gives the order**, when its column is the key or has an index.  Without an index the answer is
  the same records in the key's order, found by looking at all of them.  So an index changes speed and order, never which
  records come.
* **Numbers are compared as numbers**, whatever form they have (`1/2` and `0.5` are equal, as the `numbers` library
  says).  Text is compared by its bytes.
* **Escapes:** `%` and two hex digits, as in a web address, for `/ = : , %`, a `*` at the end, `..` and control
  characters in a value (`half%2Fday`).  A listing shows keys escaped the same way.
* **Lengths:** a path is 127 characters and a bound one 63, the kernel's limits.  A listing's names are 31: a longer key is
  shown by a short name that opens it, as `/pc` does it: its first 22 characters (not cut in the middle of an escape), `~`,
  and 8 hex digits, the CRC-32 of the key as it's stored.  A key is 63 bytes at most.
* **Bad names are said at the open:** an unknown column, or a bound that isn't a number for a number's column, is `E_INVAL`;
  a key not there is `E_NOENT`.  A question true of nothing is an empty folder or file, not an error.

**Views** need no code of their own: `bind '/db/school/students/grade=90..' /honours` works with the kernel as it is
(*tried*, with ordinary folders of these names), and the folder is asked afresh at each read.

**Layers** too: a small database bound before one in the ROM.  A record is looked for in the first, then the second
(*tried* the same way).  A changed record is made whole in the first (`CREATE` goes to the member marked for it).  A ROM's
record can't be hidden by removing it.

---

<a id="ask"></a>
### **4. `ask`: questions on a file kept open**

Opening a file by its name costs more than the answer: *measured* on a small environment variable, 6.1 ms to open, read
and close (1.8: 12.4), and 2.9 ms to ask and be answered on a file already open (1.8: 5.8).  So a program with many questions
keeps `ask` open:

1. Write a question: a name as in [section 3](#names), from the table on (`students/ann:grade`).  One line; its new line
   can be left out.
2. Read the answer to its end.
3. Write the next.

* **The names are the same ones**, so there's nothing more to learn.  A name with no `:` is answered as text too: a record,
  or, for a folder, its keys, a line each.
* **The first read after a write starts the answer**, wherever the file's place is.  So a program may go back to the start
  (`SEEK`) or not.  One that will go back to a place *in* the answer goes to 0 before it reads any of it, for its places to be
  the answer's.
* **A bad question** fails the write with its error, and a key not there gives `E_NOENT` there too.
* **The length `FSTAT` gives is the end of what's ready**: past the file's place while there's more, and at it when there's
  none.  HyBASIC's `EOF` on a file open `FOR BINARY` compares the two, and is true at once for a file whose length reads as
  0 (*found by trying it*).
* Each open of `ask` has its own question, and answers it as the database is at each read.  In a transaction's folder it
  answers from the transaction's tree.
* **It only reads.**  Changes are files' ([section 6](#change)): a save costs far more than an open.

The hylang, HyForth and HyBASIC halves of this were *tried* against a stand-in, `/dev/ask` answered by a hylang program.

---

<a id="text"></a>
### **5. Records as text**

```
name=ann
grade=95
year=2
```

A line a column, in the table's order, `column=value`: Plan 9's `ndb` form.  A column with nothing in it has no line.  In
a value, a new line, a tab and a backslash are `\n`, `\t` and `\\`.  Numbers are written exactly, in decimal (`95.5`,
`1/3`), and read by the `numbers` library, so what's written reads back as the same number in every language.

In `:` files the columns have tabs between them and no names; a column with nothing in it is empty.

---

<a id="change"></a>
### **6. Changing things**

| To | Do | Notes |
| :-- | :-- | :-- |
| Add a record | `CREATE` the key's name, write its lines, close | One there already is replaced.  Its own `name=` line can be left out |
| Replace one | Open with `O_TRUNC`, write, close | What `edit` and every "write a file" word does |
| Change some columns | Open to write without `O_TRUNC`, write those lines, close | The other columns stay |
| Change one value | Open `ann:grade` to write, write `97`, close | |
| Change its key | Rename it (`WSTAT`) | One there already: `E_EXIST` |
| Remove it | `REMOVE` | A question's folder can't be removed: `E_PERM` |
| Add many | Open `students/:name,grade` to write, a line each, close | One save, or none if a line's wrong: a transaction of its own |

* **Each line is checked as it's written** (`E_INVAL`: no such column, or not a number), and **the change is saved at the
  close**, so the close can fail too (a full disk).  The languages and the tools already report a close's error.
* **What isn't a whole line at the close** counts as one.
* **After a line that's wrong** the file changes nothing: its later writes give the same error, and its close does nothing and
  succeeds, since the error has been said.
* **What's written is kept in a draft** until the close: the values by column, a kilobyte a file, four files at once
  (`E_NFILE`).  The columns not written are taken from the record as it is *then*, so two programs with a column each both have theirs.
* **Made in a question's folder**, a record that's there but isn't an answer is `E_EXIST`, not made over; one that isn't there
  is made, whatever the question.
* **A program killed half way through writing a record** has its files closed by the kernel, and what it wrote is saved: a
  close looks the same to a driver however it came.  Where that matters, use a transaction, which needs `save`.
* **While a transaction is open**, a change outside it is refused at the open, `E_BUSY`.  It isn't made to wait: a
  program that did both would wait for itself.

---

<a id="txn"></a>
### **7. Transactions**

1. Open `/db/school/new` and read it: `1003`.  (*As built*: reading it begins it, so a look at its stat record doesn't; the numbers have
   four digits, 1000 to 9999, so its length is always 5.)
2. `/db/school/1003/` is the tree as it was then, yours to change.  Others go on seeing `/db/school/` as it was.
3. Write `save` to `/db/school/1003/ctl`, and all of it is the database at once.
4. Close `new`.  Without a `save`, the changes are gone.

* **A crash undoes it**: the kernel closes a dead program's files, `new` among them.  That needs no code in HyBase but the
  close's.
* **One at a time**: another open of `new` is `E_BUSY`.  Readers are never held up.
* **After a `save`** the transaction goes on, from what was saved.
* **For a program that knows nothing of it**: bind `/db/school/1003` over `/db/school`, and run it.  Its namespace has the
  private tree, and everyone else's has the real one (*tried*, with folders: the program saw 50, and the same program
  outside saw 97).  `save` is then written to `/db/school/ctl`, which is the transaction's there.
* **Any size**: its new pages can go to the disk before the save, since nothing names them until then.
* **How** (*as built*): each database has two sets of roots, the saved ones and those of the change that's going on, and a file that holds that
  change.  `new` is such a file; so is `TABLE/:COLUMN,...` being written, which saves at its close, and a `ctl` whose `index` is being made.
  The cache needs nothing more: a page's number means one thing for as long as somebody can see it.
* **A change that fails in its middle spoils it** (a full disk, a card's error), since one change can't be undone alone: the rest of its
  changes, and `save`, give that error.  A line that's wrong is known before anything changes, and spoils nothing.

---

<a id="log"></a>
### **8. `log`: what changed**

Each save adds a line for each record it changed, `put students ann` or `drop students bob` (a rename is both; `drop students`, the table).  A read gives the lines since the
file was opened, and waits for the next (`E_AGAIN` to the kernel, and the driver's event count goes up at a save).  So it
works with what's there: `FD_WAIT`, HyBASIC's `ON INPUT(#n)`, hylang's `(on f :ready ...)`, HyForth's events.

The lines are kept in a RAM bank, the last 8K, taken as the log is first opened.  What reads a line reads past its end and seeks back to
it (HyForth's `read-line`), so a read from before the last one's end goes back, as far as the bank has it.  A reader that falls further behind gets the line `lost`, and should read
again what it shows.  The log isn't in the file: it's news, not history.

---

<a id="file"></a>
### **9. The file**

A file of **512-byte pages**: a card's block, the most the system moves in one request, and 16 to a RAM bank, so a page
is searched where it lies.  Page numbers are 16 bits: 65,536 pages, 32 MB.

**Pages 0 and 1 are the header**, written in turn; the good one with the higher generation is the database.

| Offset | Size | Field |
| :-- | --: | :-- |
| 0 | 8 | `HYBASE` , the format (1), 0 |
| 8 | 4 | The generation: one more at each save |
| 12 | 2 | The file's pages |
| 14 | 2 | Free |
| 16 | 128 | The trees' root pages, 2 bytes each: tree 0 the design's, up to 63 for tables and indexes |
| 144 | 4 | The last row ID given ([section 18](#links)); 0: none, and the format is 1; else it's 2 |
| 148 | 360 | Free (0) |
| 508 | 4 | A checksum of the rest (CRC-32) |

The roots are in the header, so a save doesn't rewrite the design to say where a table's root went.  A generation's header
is in page 0 if it's even, in page 1 if it's odd.  A root of 0 is a tree with nothing in it, so there's never an empty leaf.

**The design is a table like the others** (tree 0), a record for each column, by `students/00`, `students/01` and so on.  Its
columns are that key, the column's name, its kind (0 text, 1 number), and a tree: the table's own for column `00`, for another
its index's, or nothing.

**Every other page is a node of a B+tree:**

| Offset | Size | Field |
| :-- | --: | :-- |
| 0 | 1 | 1 a leaf, 2 a branch |
| 1 | 1 | Its tree |
| 2 | 1 | How many cells |
| 3 | 1 | Free |
| 4 | 2 | Where its cells begin |
| 6 | 2 | A branch: the page for keys before its first |
| 8 | 2 each | The cells' places, in the keys' order; the cells fill the page from its end down |

* **A table's leaf cell**: its length, 2 bytes of version, 4 of time, then its columns in order, the key first.  A
  number is in the numbers library's stored format, so it's exact and never converted.  Text is a length and its bytes.
  Nothing is `$FF`.  Columns missing at the end are nothing, so adding a column rewrites no record.
* **An index's cell**: the column's value, then the record's key.
* **A branch's cell**: the shortest start of a key that tells the two sides apart (text; a number whole), and a page.
* **A record is 240 bytes at most**, so two always fit a page, and every page but a branch is a leaf.  A leaf cell's length
  counts all of it, the length byte too.
* **A value in a column with an index is 63 bytes at most**, as a key is: an index's cell has both, and so has a branch's.
* **Text with nothing in it is nothing**, so there's one way to say it: a line `town=` takes the town away.
* **Two numbers that are equal are one key.**  The record of `0.5` is found by `1/2`, and keeps the form it was first written in.

**There's no list of free pages in the file.**  The driver makes a map of the pages in use (8K, a bit each: one RAM bank) as it
opens a database, by reading the branches alone, since they name every leaf.  5,000 records of 50 bytes are some 800 pages
of which some 30 are branches: about 0.3 s, or 1.1 s on a 1.8, and those pages are then in the cache.  So a save has no list
to write, and a crash can't lose a page or leave it in use twice.  A file of 32 MB would take about a quarter of a minute
(over a minute on a 1.8).

---

<a id="save"></a>
### **10. Saving safely**

1. A changed page is written to a page that's free, never over the old one.  So are the branches above it, up to its root.
2. Then `sync`, to the disk's `ctl`: the last of them is on the card, or it's known that it isn't.
3. Then the other header page is written, with the new roots and the next generation, and `sync` again.

**Why the order holds:** the storage driver keeps back one changed block at a time, and writes it when another is wanted.  So
blocks reach the card in the order they were written, and the header last.  The first `sync` is for a card that *refuses* a block: the
last page's refusal would otherwise come to light in the header's write, which itself succeeds (*found* in step 4, by a card
in the emulator that refuses writes now and then: a saved database with a page missing).

**If the power goes** before the header is whole, its checksum is wrong and the other one is the database, as it was.  So
it is if the card won't read the block it was writing.

**Pages the last save let go of** can be used by the next.  The header that still names them is the one the next save
writes over, and if that's cut short the newer one stands.

**When the file must grow** it grows 32 pages at once, written with zeros at its end, and then an `FWSTAT` of its new length,
*before* the change writes anything there, so a full disk is known before the change has begun to be.  With room for fewer pages it
gets those.
* The `FWSTAT` matters: HydraFS keeps a growing file's length in RAM until its last close, unless it's told.  *Tried*: with the power
  cut after 1,124 bytes and a `sync`, the file's length on the card was 0; after an `FWSTAT` that changes nothing it was 1,124, with
  every byte right.  (In that record the name's first byte must be 0, not `$FF`, or the file is renamed.)
* So do the zeros.  Step 4 grew it by the `FWSTAT` alone, which leaves a hole, and [HydraFS filled one](HYDRAFS.md#sparse-files) in more
  than one write: a cut between them moved or lost what's after it (*found* in step 5; HydraFS was mended later that day, and the zeros
  stay, since they find a full disk before the change begins).

*Measured*: pages written at random places, then the header and a `sync`:

| Pages, then the header | 2.0A | 1.8 |
| :-- | --: | --: |
| 1 | 20 ms | 104 ms |
| 4 | 53 ms | 281 ms |
| 7 | 84 ms | 455 ms |
| The file grown by 32 pages | 290 ms | 1.6 s |

One value changed in a table of 5,000 is 3 pages: some 42 ms, and 222 on a 1.8.  If its column has an index, some 8
pages: 95 ms and 515.  (*As built*, with the opening, the reading and the close: 54 ms and 212; 90 and 380.)  A hundred changes in a transaction share their branches and the one header.

**If the header's write fails**, or the `sync`, which of the two the card has isn't known.  Nothing more is written to
that database (`E_IO`) until it's closed and opened again, which reads what's there.

**In a compressed file** the kernel keeps back up to 4K, so that's written before each `sync` ([COMPRESS.md](COMPRESS.md), section 8: what it
costs, and how its pages are chosen).

---

<a id="driver"></a>
### **11. The driver**

* **The module `hybase`**, two banks.  Bank 1: the requests, the names, the text.  Bank 2: the pages, the trees, the saves.
  It isn't on `srvlib`, as was planned: that's made for a tree known beforehand, its tables would all have been empty here,
  and it doesn't pass `CREATE` on.  The driver takes each request itself, and is some 3K smaller for it.
* **Started when it's wanted** (`start hybase`, or in a card's `/lib/boot`), not at boot.  A driver can't be stopped, so
  its task is its own until a restart.  `start hybase 12` gives the cache that many banks.
* **RAM banks**: 8 for the cache (128 pages), one for each database's log while it's open, one for the `numbers` library, and two for each database
  open (its pages in use, and those this change took): 12 with one open, 18 with four, of the 48 a task has with memory
  slot 0's card.  The cache is 15 at most, so a page's place in it is
  one byte.
* **The cache** is shared by every program and every database, found by a hash of the page's number, the page used least
  lately given up.  A changed page given up is written to its new place, which is safe at any time.
* **Limits at once**: 4 databases, 16 open files.  A folder or a `:` file being read keeps the last key it gave, not a
  page, so a change meanwhile does no harm: it goes on from that key.
* **The pages in use** are mapped at a database's first change, not as it's opened, so one that's only read opens at once.  The
  second map, those the change took or let go of, is what a save clears and what an undo turns the first over by.  Making them reads
  the trees' branches, and finds a page that's in two places (`E_IO`: nothing is written to such a file).
* **A page isn't copied to be changed**: it's given a new number where it lies in the cache, and written there later.
* **A text is made as it's read**, 512 bytes at a time, so it can be any length: a number alone can have 554 digits.  The last seven pieces are
  kept, for programs that read a line at a time (step 8).
* **Its own namespace** has the disks (`/sd`, `/rom`, `/sram`), mounted as it starts, so `open school /sd/0/school.hdb`
  means the same for every program.  `/ram` is each shell's own: such a file is named by its device (`#fr/2/x.hdb`).
* **Read-only databases**: one on `/rom`, or whose file can't be opened to write, answers every change with `E_ROFS`.
* **While HyBase waits for the card, its other clients wait too.**  A page is 7 ms (31 on a 1.8), and it answers a request a
  time, so a long search doesn't hold the others up for longer than a request.  One that must look through many records
  for the next match gives up after 16 pages, its place kept, with `E_AGAIN`; it adds 1 to its own event
  count first, so the kernel asks it again at once, after whoever else was waiting.

---

<a id="languages"></a>
### **12. The languages**

The file words are enough.  Small libraries, in source, make them short; nothing goes into hylang's or HyBASIC's own banks,
which are nearly full.

| hylang `(use "hybase")` | HyForth `lib hybase` | HyBASIC `INCLUDE "hybase.bas"` | |
| :-- | :-- | :-- | :-- |
| `(db-open "school")` | `s" school" db-open` | `DBOPEN "school"` | `ask` kept open |
| `(db-get "students/ann:grade")` | `s" students/ann:grade" db-get` | `DBGET$("students/ann:grade")` | One answer |
| `(db-rows "students/grade=90..:name,grade")`, `(db-each f "...")` | `xt s" ..." db-each` | `DBASK "..."`, then `DBNEXT`, `DBCOL$(n)` | A list of lists, or a function run for each; a word run for each; a row at a time |
| `(db-put "students/ann" #({{:grade 97}}))` | `db-put` | `DBPUT "students/ann", "grade=97"` | |
| `(db-save (fn {} {...}))` | `xt db-save` | `DBBEGIN`, `DBSAVE`, `DBUNDO` | A transaction; an error undoes it |

A key put into a name has to be escaped: `db-key` does it in each.  In C, the standard library is enough.

---

<a id="budgets"></a>
### **13. Budgets**

The build or a test fails past these.  "Found" is with 5,000 records of 50 bytes, the branches in the cache and the leaf not.

| | 2.0A | 1.8 |
| :-- | --: | --: |
| A value found by key, on `ask` | 15 ms | 50 ms |
| The same, opened by its name | 20 ms | 60 ms |
| One value changed and saved | 60 ms | 300 ms |
| The same, its column indexed | 120 ms | 650 ms |
| 5,000 records read through (`students/:`) | 10 s | 40 s |
| 5,000 records loaded from a file, in the key's order | 60 s | 240 s |
| The database opened | 0.5 s | 2 s |
| Paged ROM | 32K | the same |

---

<a id="steps"></a>
### **14. The steps**

Each is a commit of its own, with its tests; "done" is what must be so before the next.

**Step 1: the format, and the PC's tool.**  `hydra-os/pc/hybase.js`, in Node: `make`, `load` (from tab-separated text),
`dump`, `ls` (the same question names), `check`.  It's a second, separate version of the format, which every later test
checks the Hydra's files against.
*Done:* 10,000 random changes against a plain list in memory, `check` clean after each hundred; a file with each kind of
damage (a page used twice, keys out of order, a bad header) found by `check`.
*It is* (28 December 2026; tests `hybase-pc` and `hybase-check`), and more: 500 random questions answered as the list answers them,
and, before each save, the file still the database as it was last saved.  What it settled is in sections [2](#tree),
[3](#names) and [9](#file).  A dump is `ctl`'s commands and then each table's records, so `make` takes one.

**Step 2: a driver that reads.**  `hybase` with `/db`, `ctl` (`open`, `close`), tables' folders, records, and values by key.
The page cache, the trees' search.  Two things are proved first, before the rest is written:
a driver that uses the disk while it serves two programs at once, and that has a namespace of its own.
*Done:* a database made on the PC reads the same on the Hydra, record by record, from a card, `/sram` and `/rom`; two
programs at once; `ls`, `tar` and `edit`'s reading.
*It is* (28 December 2026; tests `hybase`, `hybase-whole`, `hybase-big` and `hybase-damage`).  Both proofs held at the first try: the
shell's `/sd` can be another's while HyBase opens a file on its own, and two `tar`s and a copy from the same card go on at
once.  Three databases, one on each disk, came out of `tar` byte for byte as the PC's tool reads them.  A value opened by its
name, read and closed, among 700 records: 9 ms on a 2.0A, 19 on a 1.8.  Damaged files end in `E_IO`, and the driver goes on.  Short names for
long keys were brought forward from step 3, as `tar` needs them; the map of pages in use put off to step 4.  Used: 7.6K
of the module's 32K.

**Step 3: questions, and `ask`.**  Conditions, ranges, indexes, `:` files, `ask` and its length
for `EOF`.
*Done:* 500 random questions answered as the PC's tool answers them; each language reads by name and by `ask`; the first
budgets met.  **HyBase is useful from here**: databases made on the PC, read on the Hydra.
*It is* (28 December 2026; tests `hybase-ask`, `hybase-names`, `hybase-langs`, `hybase-turns` and `hybase-many`).  The 500 questions, wrong
ones among them, were answered as the PC's tool answers them, on both boards.  With 5,000 records of 40 bytes: a value by its key on
`ask` 11 ms (41 on a 1.8), by its name 15 (49), the table read through 9 s (26).  That last took 12.5 s at first: whole numbers up to
65,535 are now made text here, not by the library, and a text's bytes go in a run, not one by one.  By an index each record is a page
of its own: 550 of them, 4.8 s (20).  A value asked for as another program searches the whole table waits 65 ms at the worst (425), a turn being 8 pages at most.
A question has 16 conditions at most.  Used: 10K of the module's 32K.

**Step 4: writing.**  The map of pages in use.  Records made, changed, renamed, removed; tables, columns and indexes through `ctl`; pages split and
joined; saves.
*Done:* the same random changes on the Hydra and in the PC's tool give the same `dump`, and `check` is clean; the save's
budgets met; a full disk leaves the database as it was.
*It is* (29 December 2026; tests `hybase-write`, `hybase-changes1` and `2`, `hybase-full`, `hybase-refused` and `hybase-saves`), with `make` in `/db/ctl`, which no
step had.  Some 11,500 random changes from eight seeds, a save each, some of them wrong ones, gave the errors, the records and the versions
that the PC's tool gives, with a cache of 8 banks and of 1; two of the seeds on both boards.  On a card with room for some of them, 137 of 1,650
were refused as `disk full` and changed nothing, and the rest were done.  Damaged files take changes, or refuse them, and the driver goes on.
On a card that refuses some of its writes (test `hybase-refused`, and 13 seeds more), a change that couldn't be saved wasn't done, and the
database opened again was as it was before it.
In 5,000 records: a value 61 ms (235 on a 1.8), one with an index 113 (537), a record removed 85 (403), made 91 (416).  More than half of
that is the storage driver's.
*Found:* an index made of 5,000 texts takes 49 s (206), as each goes to a page of its own, and nobody else is answered meanwhile: step 6's
writing in bulk should do it in the index's order.  Used: 17.3K of the module's 32K.

**Step 5: the power cut.**  The emulator notes each block written to the card, in order.  For a run of some 200 saves, the
card as it was after **every** block is checked on the PC: the database must be exactly the one before that save or the one
after.  Also with a header half written.  It's done on the PC from one run's notes, so it takes seconds, not thousands of
starts.
*Done:* every point passes.  **Writing is trusted from here.**
*It is* (29 December 2026; tests `hybase-cut1`, `hybase-cut2` and `hybase-cut-again`).  Two runs from an empty card, with caches of 8 banks
and 1, made a database and changed it 420 times each: 626 saves, 2,602 blocks.  The card was looked at after each block, and with that block's first half
written, its second half, and (the database's own) nonsense in it: 10,196 cuts, and each had the database as it was before that save or after it, with every
change in it that had been said to be done, and a sound file system but for clusters lost.  In the third the Hydra itself goes on: 205 times the card is cut short and
started again, some of the headers half written or not to be read, and HyBase opens what's there and makes the next changes on it.  The driver
broken on purpose in seven ways failed them each time.
*Found:* the hole, above; a header the card couldn't read stopped the database opening, though the other was good; and the next
save couldn't write over that block, as HydraFS read it first.  It no longer reads a block that's all to be written, which made every
save quicker: in 5,000 records, a value 54 ms (212 on a 1.8), one with an index 90 (380), a record removed 67 (284), made 72 (296); an index
of 5,000 texts 38 s (153).

**Step 6: transactions, and `log`.**  `new`, the private tree, `save`, the undo at a close or a crash, writing in bulk (and an index
made in its own order, others being answered as it is); the log and its waits.
*Done:* the power-cut test again, with transactions; a program killed in one leaves no trace; a program run inside one by a
bind; each language's event on `log`.
*It is* (29 December 2026; the tests in `hybase-trans.js`).  Random changes in transactions, some saved and some undone, gave what the PC's tool gives,
with a cache of 8 banks and of 1, and `log` a line for each record saved and no other.  On a full disk, and a card that refuses writes, a spoiled
transaction couldn't be saved and left nothing.  The power cut at 841 places in 33 saves left the database before the save or after it each time.
Killed programs, a program run inside one by a bind, and an event on `log` in each language are tried too.  The driver broken on purpose in
seventeen ways failed a test each time, but where two checks back each other up: then with both gone.
5,000 records written at once take 38 s (106 on a 1.8), and with two indexes 140 s (547).  An index of 5,000 texts takes 44 s (183), others being
answered meanwhile: the longest that a file opened, read and closed then took was 0.45 s (2 s).
*Changed:* `new`, `log` and a transaction's folder aren't listed (section 2).  An index isn't made in its own order: sorting would save a fifth of
the time at 5,000 records, as most of it is the card's, and take a bank or more to do.  Its values are all looked at first, so that one too long for it
spoils no transaction.  Used: 20.1K of the module's 32K.

**Step 7: the languages, and the small things round it.**  The three libraries; `hybase`, a tool that starts the driver, opens or
makes a database and binds `/db` (`hybase /sd/0/school.hdb`); `/db` in the root's list; a sample in each language on the
card (a class's grades, and a sensor's readings shown as they come); views, layers over a ROM database, and `/db` from the PC
through `exportfs`.
*Done:* the samples run in the tests on both boards; the whole suite is green.
*It is* (29 December 2026; the tests in `hybase-tools.js`).  The libraries do the same things to a database in each language, with the same answers and errors.
`hybase FILE` opens a database, `hybase -m FILE` makes one, by any of a file's names.  `/lib/namespace` mounts `/db`, which comes to nothing till the driver
runs.  The samples: `grades.bas`, `readings.fs` and `watch.hl`, the last two at work together.  A view, a layer, and a transaction from the PC by 9P are tried.
*Changed:* `/db` isn't in the root's list, as `/grid` isn't: it would be an empty folder for all who don't use it.  hylang's and HyBASIC's
shells run `hybase` in a task of rc's, so `/db` isn't mounted in their own namespace; their libraries go to `#h` then.
*Found:* the last line of a record, without its line end and wrong, was given up in silence at the close (step 6's); a layer answers a question from its
first database alone; and `log` read through `exportfs` would hold up all its other requests.

**Step 8: the documents, and the board.**  `docs/04-drivers/hybase.md`, the lists of devices, modules and tools, and the
entries `man` shows.  A chapter in the books is a job of its own, after the changes under way there.  Then your board: the budgets with
a real card, and the power really cut, a few times, in the middle of a load.
*It is* (29 December 2026): the documents, and two programs for a real board (`bench/hybase.fs` and `bench/hycut.fs` on the SD card;
[how](../../04-drivers/hybase.md#on-your-board-how-fast-and-the-power-cut)), tried in the emulator: the first is within every budget, and the second, its
card cut short under it, found the last turn it had saved each time.  **Not done: the board itself.**
*Found* (by the second program, whose 500 short rows took 31 s to read back): an answer read a line at a time was made again and again.  A
program that reads past a line's end and goes back to it (HyForth's `read-line`) made it all from its first record each time, as the driver held
the last 512 bytes alone; and a question about its length (HyBASIC's `EOF`) threw those away.  It holds the last seven pieces now, a read takes two
of them at most, and the length throws none away: 500 rows take HyForth 0.3 s and HyBASIC 1.1 (47 before).

---

<a id="risks"></a>
### **15. Risks**

| Risk | How it's met |
| :-- | :-- |
| A driver that calls the disks while it serves.  The storage driver already writes to `kdev`'s file so, and `snd` to the Vera X's, but none does it for every request | Proved first in step 2.  Nothing the disks call may call HyBase, or both would wait for good |
| A task's call registers and its copy of the path being asked for are used again by the driver's own calls | The path is copied and the registers kept as a request starts |
| Two banks aren't enough | Reading and writing are sized at the end of steps 3 and 4.  A third bank is there: seven of the three system chips' 96 are empty now |
| Numbers compared through the library on every look | Whole numbers of up to 2 bytes compared in place, the rest by the library; measured in step 2 |
| A real card that writes blocks out of order inside, or loses its last one | A card that says it's done has it; step 8 tries it.  At worst a header is bad, and the other one stands |
| Removing records leaves pages nearly empty | Neighbours are joined when they fit in one page; the file itself doesn't get shorter (`dump` and `load` make a small one) |

---

<a id="later"></a>
### **16. Left for later, and not chosen**

**Later, with room kept for them:** totals and counts (`grade=90..:count`), the reverse order, joins, longer values, named copies
of a database as folders (what a transaction does, kept), an index of a text's words.

**Not chosen:**

* **SQL.**  Two small ones for sensor boards are some 48 and 55K of code, and it would be one more language, typed as
  text inside three others.
* **Only `ask`, with commands.**  Smaller, but there'd be no views, layers or private trees, and nothing for `ls`, `edit` or `tar`.
* **A database in HydraFS itself**, each record a file.  A record would take 4K of a card, and 5,000 of them 20 MB; a folder
  is searched from its start; and every card's format would change.
* **A log written before the changes**, the usual way to survive a crash.  It writes everything twice, and has to be played
  back at the next start.
* **A checksum on every page.**  Some 1 ms on each page read, for a fault that cards look for themselves.  The PC's `check`
  finds the damage that matters.

---

<a id="decide"></a>
### **17. Decided**

The user's answers (28 December 2026):

1. **A change outside an open transaction is refused at once** (`E_BUSY`), not made to wait: a program that wrote both
   inside and outside its own would wait for itself for good.
2. **Each record keeps its time and version**, 6 bytes: `ls -l` has its dates, and a program can see that a record has
   changed.
3. **Step 1 is started** (and since done).

---

<a id="links"></a>
### **18. Links between tables** (agreed 29 December 2026; built the same day)

Foreign keys as relative links: each reads as the path of the record it's to, with that record's key.

```
% cat /db/school/marks/7
id=7
student=../students/ada
mark=9.5
% cd /db/school/marks
% cat `{cat 7:student}
name=ada
surname=Lovelace
grade=11
```

**In short:** a column can be declared a link to another table.  Its value then reads as the path of the record it's to, from the
folder it's read in, and that path opens it.  What's kept in the file is the record's **row ID**, a number that never changes, so when Ada's
record is renamed every link to it reads `../students/adah` from then on, and nothing in `marks` is written.  A link is only ever to a record
that's there.

#### **Declaring one**

```
table students name:text surname:text grade:number
table marks id:number student:text mark:number
link marks student ../students cascade
```

* **`link TABLE COLUMN ../TARGET`** is a command of its own, as `index` is, so it works on a table that has records already.  The column has to be of
  the same kind as the target's key: its values are the keys now there, and become row IDs.  `drop marks student` takes it away again: the column
  has the keys, as before.
* **`cascade`** is an attribute of the link's column: what removing a record that it links to does ([below](#links-true)).  Without it, that's refused.  So each link
  to a table has its own: Ada's marks can go with her, while a prize she has won keeps her there.  The command given again for a column that's a link already
  sets or takes away `cascade` alone, at once.
* **Every record's link is looked at first**: with one to a record that isn't there, the command is refused (`E_NOENT`), and nothing changes.
* **A link's column has an index**, made with it if there's none: it's how what links to a record is found.
* **`ctl` reads with its links last**, after every table and its indexes, so what it says still makes the same database, whichever way the links go
  (a table can link to itself, and two to each other).  A link's own index has no line: the link makes it, and `drop` takes both away.
* **A dump** (the PC's tool) has its records before its `link` lines, and in them a link is the key alone, so they can be put in in any order.  The
  database made from it has row IDs of its own.

#### **Reading and writing it**

| | |
| :-- | :-- |
| `marks/7`, `marks/7:student`, `marks/:id,student` | `../students/ada`, wherever the value is shown |
| In a question's folder, `marks/mark=9../7` | `../../students/ada`: as many `../` as that folder is deep, so the path is right where it's read |
| Written `../students/ada`, or `../../students/ada` | The same link: any number of `../`, then the target and the key.  Another table's name is `E_INVAL` |
| Written `ada` | The same: a value that doesn't begin `../` is the key itself |
| `marks/student=ada` | Ada's marks, by the index.  In a condition it's the key, as a path's `/` can't be in a name.  Only `=` and one key: for a range, `student.name=a*` |
| `students/ada:#` | Ada's row ID: `17` |
| `students/#=17` | The folder of the record with that row ID, so `students/#=17:name` is its key now.  For a program that keeps a reference of its own through renames.  (From inside the folder it's `./#=17`: the kernel takes a name that begins with `#` for a device's) |
| `ask`, given `../students/ada:grade` | The answer: it takes a link as it was read |

* **The key in the path is escaped** as in any name (`../students/half%2Fday`), and a backslash in it is `%5C`, so it opens as it is, whether it was
  read alone or in a line of values.
* **The kernel does the following.**  It takes the `..` out of a name before a driver sees it, so `/db/school/marks/../students/ada` is a name HyBase
  answers now.  In a transaction's folder the path stays in the transaction.
* **A copy keeps its links**: `cp -r /db/school /sd/0/backup` gives folders of text files whose links are right in the copy too.
* **It isn't right in a view**: with a question's folder bound at `/honours`, `..` is the folder `/honours` is in.  `ask`, or the key after the
  last `/`, does there.

<a id="links-true"></a>
#### **Keeping them true**

* **A link to nobody is refused** as it's written: `E_NOENT`.  A link with nothing in it is allowed (`student=`).
* **Renaming a record that's linked to** changes that record, and no other.  So does changing any of its columns.
* **Writing over a record** (`>`, `cp`) keeps its row ID, as it's the same record.  Removed and made again, it's another one.
* **Removing a record that's linked to:**
  * without `cascade`, refused: `E_NOTEMPTY`, what `rm` says of a folder with something in it;
  * with it, the records that link to it are removed too, and those that link to them by a cascading link, all in one save.  If a record that would stay
    has a link to any of them, all of it is refused, and nothing is removed.  (So a record that links to itself can go, and a ring of them.)  `log` has a line for each.
* **Dropping a table that's linked to** is refused either way.
* **In a transaction** each change is checked as it's made, so what's linked to is made first.  Two records that link to each other are made with one link empty,
  which is then written.
* **`check`** on the PC finds a link to a record that isn't there, a row ID used twice, and a record without one.

#### **Following one in a question**

`student.surname` is a column of the record the link is to:

```
marks/7:student.surname                          Lovelace
marks/student=ada:mark,student.surname           a line each: 9.5 <tab> Lovelace
marks/:student.surname,student.team.name,mark    two links along
marks/student.grade=11..,mark=9..                a folder: the marks of 9 and more in grade 11 and up
```

This is the join that [section 16](#later) left for later, for the case that's nearly always wanted, with no new language: a `.` can't be in a
column's name.  Each record's link is two searches, by the ID and then the key, mostly in the cache (*measured*: 1 to 2 ms on a 2.0A, 2 to 4 on a 1.8, less than was estimated, and a page
read more, 7 and 31 ms, for each that isn't).  A followed column can be read and asked about, four links along at most, not written; a condition on one looks
at every record the others leave.

#### **The file**

* **A table that's linked to gets a column more, `#`**, the row ID: a number, 1 and up, with an index.  A column's name can't be `#`, so it's nobody's own.  It isn't shown
  with the others, nor written.  Its index has each ID and its record's key, which is what turns a link into a path.  Nothing new is needed in the trees.
* **IDs aren't used again**, in any table of the database: the header has the last one given (4 bytes, at 144), so giving one writes no page more.  (The plan
  had it in the design's record for `#`.)
* **A database that has given any is format 2**, so a driver from before refuses it.
* **Only tables that are linked to have it.**  In every table, making a record would cost an index's writing (72 ms for some 90), for IDs that nobody asks for.
  `link` gives the records there theirs, a piece at a time, as an index is made.
* **The design's records** (tree 0) get a fifth column: `+` for a link that cascades or `-`, then the target's name.  The link's own values are numbers, the IDs.
* **A database with no links is the same file**, byte for byte.

#### **Costs**

*Measured*, in 5,000 records (in brackets, a 1.8):

| | |
| :-- | :-- |
| A link read on `ask` | 15 ms (56): the record, then a search in the `#` index for the key |
| 5,000 links read, a line each | 10.4 s (25.7); 5,000 names, 5.6 (15.8) |
| 5,000 read, a line each with a column that a link leads to | 9.2 s (23.3); with three of the same record, 11.8 (28.7); without, 4.5 (13.7) |
| 5,000 asked about by one (`town.at=1000..`) | 7.2 s (19.3) |
| A link followed on `ask` | 5.3 ms (11); a column of the record's own, 3.5 (7.1) |
| A link written | 106 ms (432): a search in the target's table, and the index's two cells.  A name, 48 (183) |
| A record made in a table with a link and row IDs | 103 ms (433), for its two indexes |
| `link`, the target 62 records | 27 s (82) |
| 5,000 records given row IDs, for a link from a table of 3 | 18 s (53) |
| `drop` of the link | 16 s (47) |
| A record removed with 46 that link to it | 1.0 s (3.5); if those have row IDs too, 1.9 (7.5) |

4.4K of code, not the 3K estimated, and 3.3K of RAM; following, 1K and 2.9K more.  The module has 25.7K of its 32K now: 1.5K free in its first bank, 4.8K in its second.

#### **The steps**

1. **The PC's tool** (built, 2026-12-29): `link` and `cascade`, row IDs, both ways of writing a link, the checks, following, `check`; the 10,000 random changes again, with links.
2. **The driver** (built, 2026-12-29): declaring, reading, writing, keeping true.  The same random changes on both; the power-cut and full-disk tests again.
   *It is* (the tests in `hybase-links.js`, on both boards).  Some 31,000 random changes of tables with links from 22 sequences, in transactions and out of
   them, with a cache of 8 banks and of 1, gave the errors, the records, the versions and the row IDs that the PC's tool gives; 500 random questions, its answers; and
   `tar`, its files.  The power cut at 4,769 places in 345 saves left the database before the save or after it.  On a full disk, 414 of 1,500 changes were refused and
   changed nothing.  The driver broken on purpose in twelve ways failed a test each time but one, where what was taken out turned out to be a safeguard alone.
   *How it's made:* a link declared or dropped makes its table anew, beside the old one, a slice at a time, and it's put in the design at the end; so given up (Ctrl-C) it leaves nothing.
   In a transaction all of it is tried first, so what can't be done spoils nothing.  A removal finds all that would go, then looks whether anything that
   stays links to any of it, and only then removes.  What's to go is noted in a RAM bank, 1,536 records with row IDs at most (`E_TOOBIG`).
   *Changed:* while a transaction has a link or an index being made, a file of its tree isn't opened to write (`E_BUSY`); before, the write was refused.
   *Found:* the PC's tool let a text into a column of numbers (its `put`, called by a program).
3. **Following** (built, 2026-12-29), in values and in conditions; random questions as the PC's tool answers them.
   *It is* (`hybase-follow-ask`, `hybase-followed`).  1,700 random questions, up to four links along, gave the PC's tool's answers on both boards, and ten ways of breaking
   the driver on purpose failed a test each.
   *How it's made* (`follow.s`): a name with links on it is made into a path as the question's taken apart, for each link the trees to look in and the column there, so
   a record's value is two searches a link, and no design is read again.  The last four records found are kept, till the question's taken apart again,
   as it is after any change: a line with three columns of one student looks for the student once.  Finding one counts as two of the 128 records a request may look
   at, so others still have their turn.
4. **The libraries, samples and documents** (built, 2026-12-29): `grades.bas` with two tables; the books' chapter.
   *It is.*  The libraries take a link as it's read, to change or remove what it's to: a name's `../`s are left out.  `grades.bas` has all the marks by one question,
   `marks/student=:student.name,mark`, in place of one a student.  The manual's Chapter 29 has a section on links.
   *Found:* a question on an `ask` kept open was refused (`E_NOENT`) if what the one before asked about had been removed since, and so was a command run
   with it open.  It was so from the start; the libraries' tests, which remove what they've asked about now, found it.  A new question no longer looks at the last.

#### **Decided**

The user's answers (29 December 2026):

1. **A link is to something that never changes, the row ID**, so that changing a field never means linking again.  (The plan had stored the key, and asked whether a
   rename should be refused or change every link.)
2. **Removing a record that's linked to is refused, or cascades**, by an attribute of the link's column.
