# HyBase: databases

**HyBase** keeps tables of records in one file, and shows them as folders and files: `/db/school/students/ann` is Ann's
record, and `/db/school/students/ann:grade` her grade.  So every program that reads a file can ask a database, and
no language needs a library for it.  It's a driver, `#h` (`hydra-os/modules/hybase`).

A database is made here, or on the PC with [`hybase.js`](../08-emulator.md#hybasejs-databases): the file is the same.  Each
change is saved as it's made, or many of them together, in [a transaction](#transactions).  [Its plan](../design/plans/HYBASE.md) has
the whole design, and the file's format.

## Contents

1. [Starting it, and opening a database](#starting-it-and-opening-a-database)
2. [The files](#the-files)
3. [Names](#names)
4. [Questions](#questions)
5. [`ask`: many questions](#ask-many-questions)
6. [Changing things](#changing-things)
7. [Many records at once](#many-records-at-once)
8. [Transactions](#transactions)
9. [`log`: what's changed](#log-whats-changed)
10. [Tables, columns and indexes](#tables-columns-and-indexes)
11. [Links between tables](#links-between-tables)
12. [In a program: the libraries](#in-a-program-the-libraries)
13. [Views, layers, and the PC](#views-layers-and-the-pc)
14. [On your board: how fast, and the power cut](#on-your-board-how-fast-and-the-power-cut)
15. [How it works](#how-it-works)

---

## Starting it, and opening a database

It isn't started at boot: it's for those who want it, and it takes a task and nine RAM banks (two more for each database
that's changed).  `hybase` and a database's file start it, and open that:

```
% hybase /sd/0/school.hdb
/db/school
% ls /db/school
ctl        ask        marks/     students/
% cat /db/school/students/ada
name=ada
surname=Lovelace
grade=11
% cat /db/school/students/ada:grade
11
```

* **`hybase FILE`** opens the database as its file's name, up to the first `.`; `hybase FILE NAME` as another.  One that's open already is left so.
* **`hybase -m FILE`** makes a new one, with no tables, and opens it.  A file that's there is left alone (`already exists`).
* **`hybase`** alone starts the driver, if it isn't running, and says what's open.
* **To have it always**, put `start hybase` in [the boot script](../03-base/boot.md#hydraoss-boot-script) of your card: every shell's namespace has
  `/db` once the driver runs.
* **In HyBASIC's and hylang's shells** a command runs in a task of rc's, so `hybase` opens the database, but can't put `/db` in the shell's own
  namespace.  Type `mount '#h' /db` after it, or start the driver at boot.  The [libraries](#in-a-program-the-libraries) find it either way.

What `hybase` does can be done by hand, with `start hybase`, `mount '#h' /db`, and lines written to `/db/ctl`:

```
% echo open school /sd/0/school.hdb >/db/ctl
% echo close school >/db/ctl
```

* **`start hybase N`** gives its cache N RAM banks, 1 to 15 (8, if you don't say): 16 pages of 512 bytes a bank, shared
  by all the databases open.
* **Four databases** at once, and 16 files open in them.  The file can be on a card, in `/sram`, or on the ROM disk.
  HyBase has a namespace of its own with those three where they always are, so a file's name means the same to it
  whatever your shell has bound.  To `/db/ctl`, a file on your own `/ram` is named by its device: `'#fr/'$task/school.hdb`, in rc (`hybase` does that itself).
* **What `open` refuses:** a name that's taken (`already exists`), a file that's open by another name (`busy`), one that isn't
  a database (`invalid argument`), and one that's shorter than it says it is (`i/o error`).
* **`make NAME FILE`** makes the file, a database with no tables, and opens it.  A file that's there already is left alone
  (`already exists`).
* **`close NAME`** closes it, unless a file in it is still open (`busy`).
* **The file can be a compressed one**: `compress school.hdb` while it's closed (else `busy`), or `make` it in a compressed folder; `compress -d` makes it plain.
  It takes about half the room, and [changes are slower](#in-a-compressed-file).

---

## The files

| File | Read |
| :--- | :--- |
| `/db/ctl` | The databases open, as the commands that open them (`open school /sd/0/school.hdb`); written, `open NAME FILE`, `make NAME FILE` and `close NAME` |
| `/db/NAME/ctl` | Its design, as the commands that would make its tables (`table students name:text grade:number`, `index students grade`); written, [the same commands](#tables-columns-and-indexes) |
| `/db/NAME/ask` | [The answer](#ask-many-questions) to the question written to it |
| `/db/NAME/new` | [A transaction](#transactions), begun as it's read: its number |
| `/db/NAME/NUMBER/` | The database again, as that transaction has it |
| `/db/NAME/log` | [What's changed](#log-whats-changed), a line a record, as it's saved |
| `/db/NAME/TABLE/` | A folder: the table's records, each once, in the order of their keys (numbers in the numbers' order) |
| `/db/NAME/TABLE/KEY` | A record: `column=value`, a line each, for the columns that have something |
| `/db/NAME/TABLE/KEY:COLUMN,COLUMN` | Those columns' values, a tab between them; `KEY:` alone, all of them |
| `/db/NAME/TABLE/CONDITIONS` | A folder: [the records they're true of](#questions) |
| `/db/NAME/TABLE/CONDITIONS:COLUMN,COLUMN` | Those records' values, a line each; `TABLE/:` is the whole table |

`new`, `log` and a transaction's folder aren't listed, as a question isn't: a program that copies or searches everything it finds
would begin a transaction, wait for a change that needn't come, and have every record twice.

In a value, a new line, a tab and a backslash are `\n`, `\t` and `\\`, so a record's line is always one line.  A record's
time (`ls -l`) is when it was last changed.  A record and its values can be [written](#changing-things) too.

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
ada    grace  alan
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

* **A dot at an end of a range** is written `%2E`: names from `Jr.` on are `name=Jr%2E..`.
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

## Changing things

A record is written as the file it is, by anything that writes files:

```
% echo grade=12 >>/db/school/students/ada
% echo 12.5 >/db/school/students/ada:grade
% {echo surname=Perlman; echo grade=9} >/db/school/students/radia
% mv /db/school/students/radia /db/school/students/eva
% rm /db/school/students/eva
```

| To | Do |
| :-- | :-- |
| Add a record, or replace one | Write its lines to the key's name (`>`, `CREATE`, "open to write").  A column with no line has nothing |
| Change some columns, and keep the others | Open it to write *without* emptying it (`>>`, hylang's `:append`, HyForth's `w/o open-file`), and write those lines |
| Change a value, or a few | Write `KEY:COLUMN,...`: one line, a tab between them.  The other columns stay, and a record that isn't there is made |
| Change its key | `mv`, a rename.  `mv` takes away a record that has the new name already; the rename alone is `already exists` |
| Remove it | `rm` |

* **It's all done at the close, or none of it is.**  Till then everyone sees the record as it was, and one being made isn't there.
  Two programs that each write other columns of one record both have theirs.
* **Each line is looked at as it's written**, and one that's wrong is that write's error: `invalid argument` (no column called that, not
  a number, another record's key) or `too big`.  After one the file changes nothing at its close.
* **The close can fail** too: `disk full`, or `too big` for a record that's too long with the columns it keeps.  Then the
  database is as it was.
* **A record is 240 bytes** at most, and a key 63, as is a value in a column with an index.  A record's own key can be among its lines
  (it is, in one read and written back), so a copy under another key is refused: leave the key's line out.
* **A question's folder** shows records, so those can be written, removed and renamed in it.  A new one can be made there whatever the
  question is; one that's there but isn't an answer is `already exists`.  A folder, and a question's file of many records' values, can't be written or
  removed (`not allowed`).
* **Four files being written** at once, in all the databases (`too many open files` for a fifth).
* **A database on the ROM disk**, or whose file can't be written, says `read-only`.

---

## Many records at once

`TABLE/:COLUMN,...`, with the table's key among the columns, can be written: a line a record, a tab between its values.  So what's read
from one table goes into another, or comes from a spreadsheet's tab-separated text:

```
% cat /sd/0/class.txt >/db/school/students/:name,grade
% cp /db/school/students/: /sd/0/students.txt
```

* **A record of that key is changed**, its other columns staying; one that isn't there is made.  Writing with `>` empties nothing: the
  table's other records stay too.
* **They're all saved together** as the file closes.  A line that's wrong (`invalid argument`, `too big`), and none of them is.
* **Nobody else can change the database** (`busy`) while the file is open, and they see it as it was.
* **It's quicker** than a file a record, which saves each: 5,000 records take 38 s (106 on a 1.8), and 72 ms (295) each by themselves, six minutes (25).

---

## Transactions

A transaction is a copy of the database's folders that's yours to change, till you save it.  `/db/school/new`, read, begins one, and what
it says is its number; it lasts as long as that file is open.  In a script, a block that has it as its input:

```
{
    n=`{cat}
    echo grade=12 >>/db/school/$n/students/ada
    rm /db/school/$n/students/alan
    echo save >/db/school/$n/ctl
} </db/school/new
```

* **`/db/school/1001/`** is the whole database again: its tables, its questions, `ask`, `ctl`.  What's changed there is seen there, and
  `/db/school/` stays as it was for everyone, till the save.
* **`save`**, written to the transaction's `ctl`, makes all of it the database at once.  With the power gone at any moment, it's all there
  or none of it.  The transaction goes on after it, from what was saved.
* **What isn't saved is undone** as `new` closes; also when the program ends some other way, as a program's files are closed for it.
* **One at a time.**  Meanwhile any other change of that database, or another `new`, is `busy`.  A program that reads is never kept waiting.
* **An error in the middle of a change**, a full disk or a card that refuses, spoils the transaction: every change after it, and `save`, gives the
  same error, till it's closed.  A line that was only wrong spoils nothing.
* **For a program that knows nothing of it**, bind the transaction's folder over the database's, and run it:
  `bind /db/school/$n /db/school`, in a shell of its own (`rc -c`), as the bind is that shell's.  `/db/school/ctl` is then the
  transaction's, so `save` goes there.

---

## `log`: what's changed

`/db/school/log` gives a line for each record that's saved, and waits for the next, as the keyboard does:

```
% cat /db/school/log
put students ada
drop students alan
```

* **`put TABLE KEY`** is a record made or changed, `drop TABLE KEY` one removed (one renamed is both), `drop TABLE` a whole table.  The key is as
  `ls` shows it.
* **It starts from when it's opened**, and a transaction's lines come all together, at its save.
* **An event**: `ON INPUT(#1)` in HyBASIC, `(on f :ready told)` in hylang, `' told f ev-ready on-event` in HyForth.  So a program can show what
  another one writes.
* **The last 8K** of lines are kept, in a RAM bank that's taken while somebody has the log open.  A program further behind than that is told
  `lost`: it should read again what it shows, and go on.

---

## Tables, columns and indexes

A database's `ctl` takes a command a line, each done, and saved, as its line ends:

```
% echo make school /sd/0/school.hdb >/db/ctl
% echo 'table students name:text grade:number' >/db/school/ctl
% echo index students grade >/db/school/ctl
```

| Command | What it does |
| :-- | :-- |
| `table NAME KEY:KIND COLUMN:KIND ...` | A table; its first column is the key.  KIND is `text` or `number`, and there are 32 columns at most |
| `column TABLE NAME:KIND` | A column more, at the end, with nothing in it |
| `index TABLE COLUMN` | An index of a column, made from the records there |
| `drop TABLE` | The table, its records and its indexes, gone |
| `link TABLE COLUMN ../TABLE`, `... cascade` | The column's values are [links](#links-between-tables) to the other table's records |
| `drop TABLE COLUMN` | A column's index, gone, or the link it is (the column stays) |

* **What `ctl` reads as is what it takes**, so `cat /db/school/ctl >/db/other/ctl` makes the same tables in another database.  A command that's
  refused is its write's error, with those before it done and those after it not.
* **A name** of a table or a column is a letter, then letters, digits, `_` and `-`, 15 in all; a table's isn't `ctl`, `ask`, `log` or `new`.
* **`drop TABLE` is `busy`** while a record of that database is being written.
* **An index of a big table takes a while** (5,000 records, 44 s; 183 on a 1.8), a piece at a time: others are answered meanwhile, as if it weren't there
  yet, and can't change the database (`busy`).  Interrupted (Ctrl-C), it's undone; in a transaction, that spoils it.  `echo -n` leaves the line
  without its end, and then it's made at the file's close, all at once.

---

## Links between tables

A column can be a link to another table: its value is then the path of a record there, from the folder it's read in.

```
% echo link marks student ../students cascade >/db/school/ctl
% cd /db/school/marks
% cat 7
id=7
student=../students/ada
mark=9.5
% cat `{cat 7:student}
name=ada
surname=Lovelace
grade=11
```

* **`link TABLE COLUMN ../OTHER`** turns the column's values, the keys of the other table's records, into links.  If one is nobody's key,
  it's refused (`not found`) and nothing changes.  The column is of the same kind as the other table's key, and isn't its own table's key.
  A table can link to itself, and two to each other.
* **Renaming a record breaks no link.**  With `mv ada adah`, Ada's marks read `../students/adah` at once, and nothing in `marks` was written.
* **Written**, it's a path as it was read, with any number of `../`, or the key alone: `echo student=ada >>7`.  One to nobody is
  refused (`not found`); one with nothing in it isn't (`student=`).
* **In a question** it's the key: `marks/student=ada` has Ada's marks, by an index that the link brings with it.  No ranges there, nor `*`.
* **Removing a record that's linked to** is refused: `directory not empty`.  With **`cascade`** the records that link to it are
  removed too, and those that link to them by a cascading link, all in one save.  If one that would stay has a link to any of them, nothing's removed.
  The same `link` command again, with `cascade` or without, changes only that.
* **`drop marks student`** makes the values keys again.  A table that's linked to can't be dropped (`directory not empty`).

**A question can follow a link**: `student.surname` is a column of the record that the link in `student` is to.

```
% cat 7:student.surname
Lovelace
% cat student.grade=11..,mark=9..:id,student.surname,mark
7	Lovelace	9.5
% ls student.grade=11
7  8
```

* **It's a column like the others**, in what's asked for and in a condition, with ranges and `*` too, up to four links along
  (`student.team.captain.name`).  If there's nothing in a link on the way, it's nothing.
* **It's only read**: `>7:student.surname` is `invalid argument`.  Write it where it is, or by the link: ``echo surname=King >>`{cat 7:student}``.
* **A condition on one looks at every record** that the others leave, as no index has it.  So with `mark=9..,student.grade=11` and an index of `mark` only
  the marks of 9 and more are looked at: put the condition with the index first.
* **It costs about a millisecond a record** more than a column of the table's own (2 on a 1.8), and several columns of one record are looked for once.
  5,000 records with a followed column each are read in 9.2 s, and without in 4.5 (23 and 14).

What the file keeps isn't the key but the other record's **row ID**, a number that never changes and is never given again.  A table that's
linked to has one for each record.  It's in no list, but can be asked for: `students/ada:#` is Ada's, say 17, and `students/#=17` the folder
with the record that has it.  In a shell, a name that begins with `#` is a device's, so there it's `'./#=17'`.

* **A link of a big table takes a while**, as an index does, and others are answered meanwhile: 5,000 records, 27 s (82 on a 1.8), and 18 s
  (53) more to give 5,000 records row IDs.  To drop it takes 16 s (47).
* **A removal takes 1,536 records at most** with it that have row IDs (`too big`).
* **A copy keeps its links**: `cp -r` gives folders of text files whose paths are right there too.  In a question's folder bound somewhere else, `..`
  is that place's; use the key after the last `/`.
* **A driver from before links** says of a database that has them that it isn't one (`invalid argument`).

---

## In a program: the libraries

The file words are enough, and each language has a small library over them that makes them short.  A name in it is one of the database's own, from
the table on.

| | HyBASIC: `INCLUDE "hybase.bas"` | hylang: `(use "hybase")` | HyForth: `lib hybase` |
| :-- | :-- | :-- | :-- |
| The database from now on | `DBOPEN "school"` | `(db-open "school")` | `s" school" db-open` |
| One answer | `DBGET$("students/ada:grade")` | `(db-get "students/ada:grade")` | `s" students/ada:grade" db-get` |
| Many | `DBASK "students/:name,grade"`, then `DO WHILE DBNEXT`, `DBCOL$(2)`, `LOOP` | `(db-rows "students/:name,grade")`, a list of lists; `(db-each f "...")`, a function for each | `' xt s" students/:name,grade" db-each`, a word for each line; `2 db-field` its second column |
| Changed, or made | `DBPUT "students/ada", "grade=12"` | `(db-put "students/ada" #({{:grade 12}}))` | `s" students/ada" s" grade=12" db-put` |
| Removed | `DBDROP "students/ada"` | `(db-drop "students/ada")` | `s" students/ada" db-drop` |
| A transaction | `DBBEGIN`, then `DBSAVE` or `DBUNDO` | `(db-save (fn {} {...}))` | `' xt db-save` |
| A line to its `ctl` | `DBDO "index students grade"` | `(db-do "index students grade")` | `s" index students grade" db-do` |
| A key as a name has it | `DBKEY$(k$)` | `(db-key k)` | `db< s" students/" db+ key db+key db>` |
| The file a name is | `DBPATH$("log")` | `(db-path "log")` | `s" log" db-path` |
| Done with it | `DBCLOSE` | `(db-close)` | `db-close` |

* **Answers are text.**  hylang's `db-get` gives a string for one column and a list for more, a hash for a whole record (`(db-get "students/ada")`), and `NIL`
  for nothing; the others `""`.
* **A failure** is an error as any file's is: `ON ERROR`, `try`, `catch`.  In `db-save` one undoes the transaction, and goes on as the error it was.
* **`db-each`'s function can ask too**, and so can what's between two `DBNEXT`s, by `DBGET$` (a second `DBASK` ends the first).
* **In HyBASIC `DBBEGIN`, `DBSAVE`, `DBUNDO` and `DBCLOSE` can't be followed by a `:`** at a line's start: that's a label.  Give each a line,
  or say `CALL DBBEGIN`.
* **A link can be used as it's read**: given `../students/ada`, they change, remove or ask about `students/ada`.  In HyBASIC,
  `DBPUT DBGET$("marks/7:student"), "grade=12"` changes the student that mark 7 is to.
* **They look for the database** at `/db/NAME`, then at `#h/NAME`; or give a path (`DBOPEN "/n/school"`).

Three samples are on the SD card, in `/sd/0/sample/hybase`: `grades.bas`, a class's marks, each a link to its student, and the averages; `readings.fs`, a sensor's readings kept, one
a second; and `watch.hl`, which shows them as they come, by the log.

---

## Views, layers, and the PC

A database is files, so what the system does with files it does with them:

* **A view** is a question's folder bound somewhere.  It's asked afresh each time it's read:

```
% bind '/db/school/students/grade=11..' /mnt
% ls /mnt
ada    grace  alan
```

* **A layer** is one database's table over another's of the same design (one on the ROM disk, say, that can't be changed):
  `bind -b -c /db/mine/students /db/school/students`.  A record is looked for in `mine`, then in `school`, and a new one is made in `mine`.  To
  change one of `school`'s, write a whole copy of it in `mine`.  `ls` has a name twice if both have it, and a question is answered by the
  first alone.
* **From the PC**, `exportfs` has `/db` as it has every folder: records read and written with the PC's programs, questions as folders, and transactions.
  Leave `log` to the Hydra's own programs: `exportfs` answers one request at a time, so a read that waits holds up all the others.

---

## On your board: how fast, and the power cut

A real SD card has times of its own, and only a real plug is really pulled.  Two programs on the SD card try both:

```
% forth /sd/0/bench/hybase.fs
```

makes a database of 5,000 records on the card, times what's done to it, and removes it: some five minutes, or a quarter of an hour
on a 1.8.  Beside each time are the most it should be, on a 2.0A and on a 1.8.  These are the emulator's (its card has no delay of
its own):

```
5000 records                                most:  2.0A    1.8
all of them loaded                      48 s        60    240
all of them read through                 9 s        10     40
a value, on ask                          9 ms       15     50
a value, opened by its name             12 ms       20     60
a value changed                         53 ms       60    300
a value changed, with an index          98 ms      120    650
a record removed                        81 ms      200    900
an index of the towns made              39 s        60    240
```

`forth /sd/0/bench/hybase.fs /sd/1` uses another card, and `... /sd/1 500` makes 500 records.  The second is for pulling the plug on:

```
% forth /sd/0/bench/hycut.fs
/db/cut
it's made
it's as it should be, after turn 0
turn 1 saved
turn 2 saved
```

It looks its database over (`/sd/0/cut.hdb`, made the first time), then changes it turn after turn, each turn one transaction, and
every fifth one with 500 records in it.  Turn the power off at any moment, on again, and run it again:

* **It must say `it's as it should be`**, after the last turn that it had said was saved, or the one after that.
* **If it says `WRONG`**, it stops there and changes nothing.  Keep the file: `cp /sd/0/cut.hdb /pc` with [the PC tool](serial.md#pc-a-folder-on-the-pc), then
  `node pc/hybase.js check cut.hdb`.
* **`fsck 0`** says whether the card itself is right, and `fsck -f 0` gives back the room an interrupted write leaves marked as used.
* **A key** ends it, once the turn is saved.  Remove `/sd/0/cut.hdb` when you've done.
* **Use a card you can spare**, or have a copy of: the power is cut in the middle of the card's own work too, and a card can
  be worse for it, whatever the program does.

---

## How it works

* **A file is read through a cache**, found by a hash of the page's number; the page given up is one that hasn't been
  used since the last time round.  Every page read is looked over first, so a damaged file gives `i/o error`, not a
  driver gone wrong.
* **A search** goes down a tree of pages, two to four deep in a table of 700, by halves in each.  Whole numbers are compared where
  they lie, others by the [numbers library](../09-programming/libraries.md).
* **A text is never kept whole.**  It's made as it's read, 512 bytes at a time, so a record or a design can be any length.  The last seven
  such pieces are kept, for a program that reads a line at a time: it reads past the line's end and goes back to it.
  A folder being read keeps the last key it gave, and goes on after it.
* **Nothing that's been saved is written over.**  A page that changes goes to a free place in the file, and so do the branches above it.
  Then one block, the file's header, names the new pages, and the old ones are free for the next change.  A transaction is the same with the
  save left till later: two sets of trees' roots, the saved ones, which everyone reads by, and its own.  So a save is whole, or the
  database is what it was: the tests cut the power at every block of 626 saves.  After a write the card has refused (`medium error`), the database takes no more changes until it's closed and opened again; then
  it's as it was before the change that couldn't be saved.
* **Two maps** of a bit a page, a RAM bank each, have the pages in use, and those a change has taken.  They're made at a database's first
  change, from its trees' branches.
* **It asks the storage driver for pages while it's being asked itself.**  While it waits for the card its other
  clients wait too.  A search gives way after 128 records, or 16 pages read, and goes on from there once whoever was waiting has
  been answered: a value asked for as another program searches a whole table waited 65 ms at the worst (425 on a 1.8).

| With 5,000 records of 40 bytes, the page not in the cache | 2.0A | 1.8 |
| :--- | --: | --: |
| A value by its key, on `ask` | 11 ms | 41 ms |
| The same, opened by its name, read and closed | 15 ms | 49 ms |
| The whole table read through (`people/:`) | 9 s | 26 s |

| A change in the same, opened, written, closed and saved | 2.0A | 1.8 |
| :--- | --: | --: |
| A value | 54 ms | 212 ms |
| A value in a column with an index | 90 ms | 380 ms |
| A record removed; made (one index) | 67 ms; 72 ms | 285 ms; 295 ms |
| [A link](#links-between-tables) | 106 ms | 432 ms |

Read on `ask`, a link takes 15 ms (56), for the search that finds the other record's key.

<a id="in-a-compressed-file"></a>
**In a compressed file** ([COMPRESS.md](../design/plans/COMPRESS.md), section 8), the same 5,000 records, 512K, take 256K of the card:

| | 2.0A plain | Compressed | 1.8 plain | Compressed |
| :--- | --: | --: | --: | --: |
| A value by its name | 15 ms | 57 ms | 49 ms | 178 ms |
| The whole table read through | 9.5 s | 11.7 s | 27 s | 28 s |
| A value changed | 56 ms | 335 ms | 217 ms | 1.1 s |
| A value in a column with an index changed | 94 ms | 537 ms | 388 ms | 1.7 s |
| An index made | 45 s | 163 s | 184 s | about 500 s |

So it's for a database that's mostly read.  Its saves are as safe from a power cut: the power cut after each block of 395 saves, and with it half written, left
the database before the save or after it.  But a file's map block with *nonsense* in it loses a compressed database, where a plain one's header has a checksum and a second copy.

By an index, each record is a page of its own to read: 550 of them took 4.8 s (19.6).  So an index is for finding a few among
many; for a tenth of the table, its order costs about half of reading everything.
