# Chapter 29. HyBase: Keeping Records

A club has a shelf of books. Which ones are by Ursula K. Le Guin? Who has *Dune*, and which book is borrowed the
most? You could keep it all in a text file, and read through it each time you wanted to know. A **database** does the
looking for you. **HyBase** is the Hydra's database, and it has an unusual idea at its heart: everything in it is a
file. If you can use `ls`, `cat` and `echo`, you can already use most of it.

> **IN THIS CHAPTER:** You'll make a database for a small library, ask it questions, and write a program that lends the
> books. **You need:** Chapters 8, 10 and 11, and an SD card in the Hydra. Sections 29.8 to 29.10 are the same
> program in the three languages. Read the one for your language, which needs that language's two chapters.

## 29.1 Tables, records and keys

A database is made of **tables**. This one is called `books`:

| id | title | author | year |
|---|---|---|---|
| 1 | The Hobbit | J. R. R. Tolkien | 1937 |
| 2 | Dune | Frank Herbert | 1965 |
| 3 | A Wizard of Earthsea | Ursula K. Le Guin | 1968 |

* Each row is a **record**. It has all there is to know about one book.
* Each column has a name, and holds one kind of thing: text, or a number.
* The first column is the **key**. It says which record is which, so no two records can have the same one. Titles
  make poor keys, because two books can share a title. So this library writes a number inside each cover.

HyBase keeps a database's tables together in one file on your SD card. When it's open, each table is a directory
under `/db`, and each record is a file in it.

## 29.2 Making a database

The command `hybase` starts HyBase if it isn't running, and opens a database. With `-m` it makes a new one first:

```session
0:/> hybase -m /sd/0/library.hdb
/db/library
0:/> ls /db/library
ctl  ask
```

The database is the file `/sd/0/library.hdb`. It's open at `/db/library`, and has no tables yet. To make one, write a
line to the database's control file, `ctl`:

<!-- session
hybase -m /sd/0/library.hdb
-->

```session
0:/> echo table books id:number title:text author:text year:number >/db/library/ctl
0:/> cat /db/library/ctl
table books id:number title:text author:text year:number
0:/> ls /db/library
ctl     ask     books/
```

After `table` comes the table's name, and then each column's name and kind. The kind is `text` or `number`, and the
first column is the key. Reading `ctl` gives you back the lines that would make the same tables again.

The next time you switch the Hydra on, type `hybase /sd/0/library.hdb`, without the `-m`. Your books will all be
there.

> **NOTE:** If your shell is HyBASIC or hylang, `hybase` can't put `/db` in the shell's namespace for you. Until it's
> there, writing to it fails with `read-only`. Type `mount '#h' /db` once, after `hybase`. To have `/db` always
> there, in any shell, add the line `start hybase` to the end of your card's boot script, `/sd/0/lib/boot`. Step 7
> of section 9.4 says how to make that file.

## 29.3 Records are files

To add a book, write a file named after its key, with a line for each column:

<!-- session
hybase -m /sd/0/library.hdb
echo table books id:number title:text author:text year:number >/db/library/ctl
-->

```session
0:/> {echo title=The Hobbit; echo year=1937} >/db/library/books/1
0:/> ls /db/library/books
1
0:/> cat /db/library/books/1
id=1
title=The Hobbit
year=1937
```

The braces `{ }` send the output of both commands to one file (section 10.6). The author is missing, and that's
allowed. A column with nothing in it isn't shown.

You don't have to rewrite a record to change it. Add a line with `>>`, and the other columns stay as they were:

<!-- session
hybase -m /sd/0/library.hdb
echo table books id:number title:text author:text year:number >/db/library/ctl
{echo title=The Hobbit; echo year=1937} >/db/library/books/1
-->

```session
0:/> echo author=J. R. R. Tolkien >>/db/library/books/1
0:/> cat /db/library/books/1:title
The Hobbit
0:/> cat /db/library/books/1:title,author
The Hobbit      J. R. R. Tolkien
0:/> echo 1938 >/db/library/books/1:year
0:/> echo 1937 >/db/library/books/1:year
```

A colon after the key picks out columns. `1:title` is a file with nothing in it but the title, and you can write to it
too. With more than one column, there's a tab between the values.

> **CAUTION:** Look at the arrows. `>>books/1` changes the columns you give, and keeps the rest. `>books/1` replaces the
> whole record, so any column you don't give is emptied.

HyBase looks at every line as you write it. A column that doesn't exist is refused, and so is a year that isn't a
number:

<!-- session
hybase -m /sd/0/library.hdb
echo table books id:number title:text author:text year:number >/db/library/ctl
{echo title=The Hobbit; echo year=1937} >/db/library/books/1
-->

```session
0:/> echo colour=green >>/db/library/books/1
echo: write error: invalid argument
0:/> echo year=long ago >>/db/library/books/1
echo: write error: invalid argument
0:/> cat /db/library/books/1
id=1
title=The Hobbit
year=1937
```

`rm` removes a record, and `mv` gives it a new key. `edit /db/library/books/1` lets you change one on the screen, as
you would any file.

Typing braces for each book soon gets dull, so here's a script to do it. Put it in `/ram/book`, with `edit`. (Section
10.13 explains `$1` and `$2`. To keep the script, save it on your SD card instead.)

<!-- listing samples/hybase/book -->

```text
# book - add a book: rc book NUMBER TITLE AUTHOR YEAR
{
    echo title=$2
    echo author=$3
    echo year=$4
} >/db/library/books/$1
```

<!-- session
hybase -m /sd/0/library.hdb
echo table books id:number title:text author:text year:number >/db/library/ctl
{echo title=The Hobbit; echo author=J. R. R. Tolkien; echo year=1937} >/db/library/books/1
!file samples/hybase/book /ram/book
-->

```session
0:/> rc /ram/book 2 Dune 'Frank Herbert' 1965
0:/> rc /ram/book 3 'A Wizard of Earthsea' 'Ursula K. Le Guin' 1968
0:/> rc /ram/book 4 Foundation 'Isaac Asimov' 1951
0:/> rc /ram/book 5 'The Dispossessed' 'Ursula K. Le Guin' 1974
0:/> cat /db/library/books/:
1       The Hobbit      J. R. R. Tolkien        1937
2       Dune    Frank Herbert   1965
3       A Wizard of Earthsea    Ursula K. Le Guin       1968
4       Foundation      Isaac Asimov    1951
5       The Dispossessed        Ursula K. Le Guin       1974
```

A colon with no key in front of it means every record. So `books/:` is the whole table, a line for each book, and
`books/:id,title` would be two columns of it.

## 29.4 Asking questions

Here's the best part. Put a condition where the key would go, and you get the records it's true of:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library
-->

```session
0:/> ls '/db/library/books/year=1960..'
2  3  5
0:/> cat '/db/library/books/year=1960..:title,year'
Dune    1965
A Wizard of Earthsea    1968
The Dispossessed        1974
0:/> cat '/db/library/books/author=Ursula K. Le Guin:title'
A Wizard of Earthsea
The Dispossessed
```

A name with an `=` in it is a question. The answer to the first is a directory, and the names in it are the keys of
the books from 1960 on. With a colon and some columns, the answer is a file, with a line for each book.

| Condition | What it finds |
|---|---|
| `year=1965` | Exactly 1965 |
| `year=1960..` | 1960 and later |
| `year=..1960` | 1960 and earlier |
| `year=1960..1969` | From 1960 to 1969, with both ends included |
| `title=The *` | Text that starts with "The " |
| `year=` | Every record that has a year |

Put the whole name in single quotes, as above. That keeps the shell from splitting it at a space, or taking a `*` for
a pattern of its own (section 10.10).

A comma between two conditions means "and":

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library
-->

```session
0:/> cat '/db/library/books/author=Ursula*,year=1970..:title'
The Dispossessed
0:/> cat '/db/library/books/year=2020..:title'
0:/> cat '/db/library/books/author=Ursula*:title' | wc -l
      2
```

The second question found nothing. That isn't an error: the answer is an empty file. The third gives its answer to
another program, because an answer is a file like any other. `sort`, `grep` and `wc` all work on it.

There's no way to write "or" in a name. Ask two questions instead.

A question's directory can be bound to a name of its own, with `bind` (section 11.5). It's then a **view**. HyBase
asks the question afresh each time you look, so a view is never out of date:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library
-->

```session
0:/> bind '/db/library/books/year=1960..' /mnt
0:/> ls /mnt
2  3  5
0:/> rm /db/library/books/5
0:/> ls /mnt
2  3
```

(To put book 5 back, use the script again.)

> **TRY THIS:** Find the books written before 1960 whose titles start with "The". Then find how many books in your
> library have no author. (You can't ask for that directly, but you can count two things and subtract.)

## 29.5 A second table

Now for the lending. You could add a column to `books` for the borrower's name. But most books are on the shelf most
of the time, and a loan is a thing in its own right. So it gets its own table:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library
-->

```session
0:/> echo table loans book:number who:text >/db/library/ctl
0:/> echo who=Sam >/db/library/loans/3
0:/> cat /db/library/loans/:
3       Sam
0:/> cat /db/library/books/3:title
A Wizard of Earthsea
```

The key of a loan is the book's number. That does two jobs. It joins the tables: loan 3 is about book 3. And because
no two records can have the same key, a book can't be lent to two people at once. When a book comes back, remove its
loan with `rm`.

Notice what the `loans` table doesn't have, which is the book's title. If the title were in both tables, somebody would
one day correct it in one and forget the other. Keep each fact in one place, and use keys to find it from elsewhere.
That's the most useful rule there is about databases.

Which books are the most popular? `books` needs to count how often each is lent. You can add a column at any time, and
every record starts with nothing in it:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library
echo table loans book:number who:text >/db/library/ctl
-->

```session
0:/> echo column books lent:number >/db/library/ctl
0:/> cat /db/library/ctl
table books id:number title:text author:text year:number lent:number
table loans book:number who:text
```

The programs in sections 29.8 to 29.10 use this column.

> **TRY THIS:** Add a table called `members`, with a name for its key and a column for a telephone number. How would
> you find the telephone number of whoever has book 3?

## 29.6 Many records at once, and copies

You can write to a whole table as well as read it. Each line you send is one record, with a tab between its values.
Say which columns they are, with the key among them. This copies the library's books to a file, and then puts them into
a friend's new database:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library
-->

```session
0:/> cp /db/library/books/:id,title /sd/0/books.txt
0:/> cat /sd/0/books.txt
1       The Hobbit
2       Dune
3       A Wizard of Earthsea
4       Foundation
5       The Dispossessed
0:/> hybase -m /sd/0/friend.hdb
/db/friend
0:/> cat /db/library/ctl >/db/friend/ctl
0:/> cat /sd/0/books.txt >/db/friend/books/:id,title
0:/> cat /db/friend/books/4
id=4
title=Foundation
```

Although it's written with `>`, this empties nothing. Records that are there already stay, and one with the same key
has its columns changed. The new records are saved all together at the end. If one line is wrong, none of them is
saved.

A spreadsheet on your PC can save a table as **tab-separated text**, which is the same kind of file. So you can type a
long list there, copy the file to the Hydra (section 16.7), and load it like this. Leave out the row of headings.
You can type
one on the Hydra too, because the <kbd>TAB</kbd> key puts a tab in the file when you're in `edit`. (At the shell's
prompt, it doesn't.)

**Keep a copy.** A database is one file, so a backup is one `cp`. Close the database first, so that nothing changes
while it's being copied:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library
-->

```session
0:/> echo close library >/db/ctl
0:/> cp /sd/0/library.hdb /sd/0/library.old
0:/> hybase /sd/0/library.hdb
/db/library
0:/> hybase
open library /sd/0/library.hdb
```

`/db/ctl` is the control file for HyBase itself. `hybase` alone says which databases are open. You can have four open
at once.

## 29.7 All or nothing

Suppose you want to give *A Wizard of Earthsea* a new number, 30. The book must change its key, and so must Sam's loan.
Those are two commands. If the power fails between them, Sam has borrowed a book that doesn't exist.

A **transaction** is a group of changes that are saved together. Either all of them happen, or none does. You begin
one by reading the file `/db/library/new`, which gives you a number. A directory of that number in `/db/library` is
then your own private copy of the database. Change what you like in it. Nobody else sees the changes until you write
`save` to its `ctl`. This script, `/ram/renumber`, does it:

<!-- listing samples/hybase/renumber -->

```text
# renumber - give a book a new number: rc renumber OLD NEW
{
    n=`{cat}
    mv /db/library/$n/books/$1 /db/library/$n/books/$2
    if(test -f /db/library/$n/loans/$1)
        mv /db/library/$n/loans/$1 /db/library/$n/loans/$2
    echo save >/db/library/$n/ctl
} </db/library/new
```

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library all
!file samples/hybase/renumber /ram/renumber
-->

```session
0:/> rc /ram/renumber 3 30
0:/> cat /db/library/books/30:title
A Wizard of Earthsea
0:/> cat /db/library/loans/:
30      Sam
```

* The last line of the script opens `new` as the input of everything between the braces. The transaction lasts as
  long as that file is open, which is until the closing brace.
* ``n=`{cat}`` reads the number from it.
* The changes are made under `/db/library/$n`, not `/db/library`.
* If the script stopped before `save`, the changes would be forgotten. That's true whether it stopped because of an
  error, <kbd>CTRL</kbd>-<kbd>C</kbd>, or a power cut.

There can be only one transaction at a time in a database. While yours is open, everyone else can read, but a change
made outside it is refused with `busy`.

You don't need a transaction to change a single record. Each of those is all or nothing by itself.

## 29.8 A lending program in HyBASIC

The rest of this chapter's programs do one job. `lend 4 Ada` lends book 4 to Ada, `lend 4` says that it's back, and
`lend` alone lists who has what. Each language has a small **library** that makes HyBase easier to use. In it, you
leave `/db/library/` off the front of every name. Here's the program in HyBASIC, in the file `/ram/lend.bas`:

<!-- listing samples/hybase/lend.bas -->

```text
' lend.bas - who has which book, in HyBASIC and HyBase
' basic lend.bas 4 Ada     lend book 4 to Ada
' basic lend.bas 4         book 4 is back
' basic lend.bas           say who has what
INCLUDE "hybase.bas"
DBOPEN "library"
IF ARG$(2) <> "" THEN
  LEND ARG$(1), ARG$(2)
ELSEIF ARG$(1) <> "" THEN
  DBDROP "loans/" + ARG$(1)
END IF
SHOW
DBCLOSE
END

SUB LEND (N$, WHO$)
  HAS$ = DBGET$("loans/book=" + N$ + ":who")
  IF HAS$ <> "" THEN PRINT HAS$; " has it" : EXIT SUB
  TIMES = VAL(DBGET$("books/" + N$ + ":lent"))
  CALL DBBEGIN
  DBPUT "loans/" + N$, "who=" + WHO$
  DBPUT "books/" + N$, "lent=" + STR$(TIMES + 1)
  CALL DBSAVE
END SUB

SUB SHOW
  DBASK "loans/:book,who"
  DO WHILE DBNEXT
    PRINT DBCOL$(2); " has "; DBGET$("books/" + DBCOL$(1) + ":title")
  LOOP
END SUB
```

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library all
!file samples/hybase/lend.bas /ram/lend.bas
-->

```session
0:/> basic /ram/lend.bas
Sam has A Wizard of Earthsea
0:/> basic /ram/lend.bas 4 Ada
Sam has A Wizard of Earthsea
Ada has Foundation
0:/> basic /ram/lend.bas 4 Sam
Ada has it
Sam has A Wizard of Earthsea
Ada has Foundation
0:/> basic /ram/lend.bas 4
Sam has A Wizard of Earthsea
```

* `INCLUDE "hybase.bas"` adds the library to the program. `INCLUDE` works in a program kept in a file, not in lines
  typed at the prompt.
* `DBGET$` asks for one thing, and gives it as a string. For a number, use `VAL`.
* `DBASK` asks for many records. Then `DBNEXT` reads one, and is true until there are no more. `DBCOL$(1)` is the first
  column of the record it read.
* `LEND` asks for `loans/book=4:who`, and not `loans/4:who`. If the book isn't lent, a question gives an empty answer,
  while the name of a record that isn't there is an error.
* The two `DBPUT`s are between `DBBEGIN` and `DBSAVE`, so they're one transaction. The loan and the count can't
  disagree.

| Statement or function | What it does |
|---|---|
| `DBOPEN name$`, `DBCLOSE` | Choose the database, and finish with it |
| `DBGET$(name$)` | The first line of an answer |
| `DBASK name$`, `DBNEXT`, `DBCOL$(n)` | Ask, read the next record, and give one of its columns |
| `DBPUT name$, "column=value"` | Change a record, or make it. For more columns, put `CHR$(10)` between them |
| `DBDROP name$` | Remove a record |
| `DBBEGIN`, `DBSAVE`, `DBUNDO` | Begin a transaction, then save it or forget it |
| `DBDO line$` | Write a line to the database's `ctl` |
| `DBKEY$(text$)` | Text made safe to put in a name (section 29.13) |

> **NOTE:** `DBBEGIN` is written with `CALL` here for a reason. In HyBASIC, a word at the start of a line with a colon
> after it is a label. `DBBEGIN : DBDROP "loans/4"` would make a label called `DBBEGIN`, and no transaction. Use `CALL`,
> or put `DBBEGIN`, `DBSAVE`, `DBUNDO` and `DBCLOSE` each on a line alone.

For a longer example, read `/sd/0/sample/hybase/grades.bas`. It keeps a class's marks, and works out each student's
average. (It uses a link between its two tables, which section 29.12 explains.) Its first lines say how to run it.

> **TRY THIS:** `basic /ram/lend.bas 99 Ada` stops with an error, because there's no book 99. Make the program say so
> politely. Then make it list the three books that have been lent most.

## 29.9 The same in hylang

`lend.hl` does what section 29.8 describes: `lend 4 Ada`, `lend 4`, and `lend` alone.

<!-- listing samples/hybase/lend.hl -->

```text
; lend.hl - who has which book, in hylang and HyBase
; hylang lend.hl 4 Ada     lend book 4 to Ada
; hylang lend.hl 4         book 4 is back
; hylang lend.hl           say who has what
(use "hybase")

(fun {lend n who} {do
  =(has (db-get (+ "loans/book=" n ":who")))
  (if has (print (+ has " has it")) (lend-it n who))})

(fun {lend-it n who} {do
  =(times (db-get (+ "books/" n ":lent")))
  (db-save (fn {} {do
    (db-put (+ "loans/" n) #({{:who who}}))
    (db-put (+ "books/" n) #({{:lent (+ 1 (if (== times "") 0 (val times)))}}))}))})

(fun {show row}
  {print (+ (snd row) " has " (db-get (+ "books/" (fst row) ":title")))})

(db-open "library")
(if (== (len args) 3) (lend (nth 1 args) (nth 2 args)) NIL)
(if (== (len args) 2) (db-drop (+ "loans/" (nth 1 args))) NIL)
(db-each show "loans/:book,who")
(db-close)
```

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library all
!file samples/hybase/lend.hl /ram/lend.hl
-->

```session
0:/> hylang /ram/lend.hl 4 Ada
Sam has A Wizard of Earthsea
Ada has Foundation
0:/> hylang /ram/lend.hl 4 Sam
Ada has it
Sam has A Wizard of Earthsea
Ada has Foundation
0:/> hylang /ram/lend.hl 4
Sam has A Wizard of Earthsea
```

The library is a good one to explore at the prompt. An answer with one column is a string, a record is a hash, and many
records are a list of lists:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library
hylang
-->

```session
hylang> (use "hybase")
=> NIL
hylang> (db-open "library")
=> NIL
hylang> (db-get "books/1:title")
=> "The Hobbit"
hylang> (db-get "books/1")
=> <hash>{{:id "1"} {:title "The Hobbit"} {:author "J. R. R. Tolkien"} {:year "1937"}}
hylang> (db-rows "books/year=1960..:title,year")
=> {{"Dune" "1965"} {"A Wizard of Earthsea" "1968"} {"The Dispossessed" "1974"}}
hylang> (db-get "books/id=99:title")
=> NIL
```

* Everything in an answer is a string, even the year. Use `val` to make a number of it.
* `lend` asks for `loans/book=4:who`, and not `loans/4:who`. If the book isn't lent, a question gives `NIL`, while the
  name of a record that isn't there is an error.
* `db-save` takes a function, and makes everything the function does one transaction. If there's an error in it, all of
  it is undone.
* `db-each` calls a function for each record as it's read. Use it in place of `db-rows` for a big table, because a list
  of thousands of records won't fit in hylang's memory.

| Function | What it does |
|---|---|
| `(db-open name)`, `(db-close)` | Choose the database, and finish with it |
| `(db-get name)` | One answer: a string, a list, a hash, or `NIL` |
| `(db-rows name)` | Every record of an answer, as a list of lists |
| `(db-each f name)` | Call `f` with each record of an answer |
| `(db-put name hash)` | Change a record's columns, or make it |
| `(db-drop name)` | Remove a record |
| `(db-save f)` | Do `f` as one transaction |
| `(db-do line)` | Write a line to the database's `ctl` |
| `(db-key text)` | Text made safe to put in a name (section 29.13) |
| `(db-path name)` | The full path of a name in the database, for `open` |

> **TRY THIS:** Lending book 99 stops with an error, because there's no such book. Make the program say so politely.
> Then make it list the books from the most lent to the least.

## 29.10 The same in HyForth

`lend.fs` does what section 29.8 describes: `lend 4 Ada`, `lend 4`, and `lend` alone.

<!-- listing samples/hybase/lend.fs -->

```text
\ lend.fs - who has which book, in HyForth and HyBase
\ forth lend.fs 4 Ada     lend book 4 to Ada
\ forth lend.fs 4         book 4 is back
\ forth lend.fs           say who has what
require hydra.fl
lib hybase

: loan ( -- c-addr u ) db< s" loans/" db+ 1 arg db+ db> ;
: book ( -- c-addr u ) db< s" books/" db+ 1 arg db+ db> ;
: times ( -- n ) db< s" books/" db+ 1 arg db+ s" :lent" db+ db>
  db-get dup if evaluate else 2drop 0 then ;
: has ( -- c-addr u )
  db< s" loans/book=" db+ 1 arg db+ s" :who" db+ db> db-get ;

\ The lines to write are made with db< and db> too
create line 128 allot
: keep ( c-addr u -- c-addr2 u ) tuck line swap move line swap ;

: lend-it ( -- )
  db< s" who=" db+ 2 arg db+ db> keep loan 2swap db-put
  times 1+  db< s" lent=" db+ db+n db> keep book 2swap db-put ;
: lend ( -- )
  has dup if type ."  has it" cr else 2drop ['] lend-it db-save then ;

: show ( c-addr u -- )
  2dup 2 db-field type ."  has "
  db< s" books/" db+ 1 db-field db+ s" :title" db+ db> db-get type cr ;

s" library" db-open
argc 3 = [if] lend [then]
argc 2 = [if] loan db-drop [then]
' show s" loans/:book,who" db-each
db-close
```

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library all
!file samples/hybase/lend.fs /ram/lend.fs
-->

```session
0:/> forth /ram/lend.fs 4 Ada
Sam has A Wizard of Earthsea
Ada has Foundation
0:/> forth /ram/lend.fs 4 Sam
Ada has it
Sam has A Wizard of Earthsea
Ada has Foundation
0:/> forth /ram/lend.fs 4
Sam has A Wizard of Earthsea
```

HyForth is the Hydra's shell, so you can also ask the database things at the prompt:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library
-->

```session
0:/> lib hybase
0:/> s" library" db-open
0:/> s" books/1:title" db-get type
The Hobbit
0:/> : .book ( c-addr u -- ) 2dup 2 db-field type ." : " 1 db-field type cr ;
0:/> ' .book s" books/:title,author" db-each
J. R. R. Tolkien: The Hobbit
Frank Herbert: Dune
Ursula K. Le Guin: A Wizard of Earthsea
Isaac Asimov: Foundation
Ursula K. Le Guin: The Dispossessed
0:/> db-close
```

* `db-each` takes a word's execution token, and calls the word with each record of the answer, as a string. In that
  string, `db-field` finds a column.
* `db<` begins a name, `db+` adds a string to it, and `db>` gives the whole name. There's only one place where names are
  made, so finish with one before you begin the next. That's why `lend-it` works out `times 1+` before its second `db<`,
  and why `keep` copies a line away before `loan` or `book` makes a name.
* `has` asks for `loans/book=4:who`, and not `loans/4:who`. If the book isn't lent, a question gives an empty string,
  while the name of a record that isn't there is an error.
* `db-save` takes an execution token too, and makes everything that word does one transaction. A `throw` in it undoes
  all of it.

| Word | Stack | What it does |
|---|---|---|
| `db-open`, `db-close` | ( *name* -- ), ( -- ) | Choose the database, and finish with it |
| `db-get` | ( *name* -- *c-addr u* ) | The first line of an answer |
| `db-each` | ( *xt name* -- ) | Call *xt* with each line of an answer |
| `db-field` | ( *c-addr u n* -- *c-addr2 u2* ) | Column *n* of a line |
| `db-put` | ( *name text* -- ) | Change a record, or make it: `s" books/4" s" year=1951" db-put` |
| `db-drop` | ( *name* -- ) | Remove a record |
| `db-save` | ( *xt* -- ) | Do *xt* as one transaction |
| `db-do` | ( *c-addr u* -- ) | Write a line to the database's `ctl` |
| `db<`, `db+`, `db+n`, `db>` | | Make a name: begin it, add a string, add a number, and finish it |
| `db+key` | ( *c-addr u* -- ) | Add text made safe to put in a name (section 29.13) |

In the table, *name* and *text* are strings, so each is two numbers on the stack.

> **TRY THIS:** Lending book 99 stops with an error, because there's no such book. Make the program say so politely.
> Then write a word that prints the title of every book that's on the shelf.

## 29.11 Watching for changes

A database has one more file, `log`. Reading it is like reading the keyboard: it waits until there's something to tell
you. Each time a record is saved or removed, it gives a line. Here `cat` copies it to a file, in the background:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library
-->

```session
0:/> cat /db/library/log >/ram/log &
0:/> echo 1966 >/db/library/books/2:year
0:/> rm /db/library/books/5
0:/> cat /ram/log
put books 2
drop books 5
```

`put` is a record made or changed, and `drop` is one removed. The log doesn't say what changed in the record, so a
program that wants to know reads the record again. `ls` doesn't list `log`, or `new` either, but both are always there.

So one program can write to a database while another shows what's new. The two needn't know about each other, or even
be in the same language. There's a pair of samples to try, in which a pretend thermometer is read once a second:

```text
0:/> hybase -m /sd/0/lab.hdb
0:/> forth /sd/0/sample/hybase/readings.fs 30 &
0:/> hylang /sd/0/sample/hybase/watch.hl
```

`readings.fs`, in HyForth, saves 30 readings. `watch.hl`, in hylang, draws a bar for each one as it arrives. It waits
for the log and the keyboard together, as an event (section 24.9), and <kbd>Q</kbd> stops it. The readings are still
there afterwards. Each one's key is its time, so you can ask for all those of one morning.

## 29.12 Links between tables

Sam has book 3. Suppose you also keep a table of the library's members, with their telephone numbers. The name in
`loans` and the name in `members` are then the same person, but so far only you know that. A **link** tells HyBase:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library all
-->

```session
0:/> echo table members name:text phone:text >/db/library/ctl
0:/> echo phone=555-0142 >/db/library/members/Sam
0:/> echo phone=555-0199 >/db/library/members/Ada
0:/> echo link loans who ../members >/db/library/ctl
0:/> cat /db/library/loans/3
book=3
who=../members/Sam
```

The command says that the column `who` in `loans` is a link to a record in `members`. Now `who` reads as the path to
Sam's record. It starts with `..` because it's the way there from the `loans` directory (section 11.2).

You can write a link as a path or as the name alone. But it has to be the key of a record that's there, so nobody can
lend a book to a member who doesn't exist:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library members
-->

```session
0:/> echo who=Ada >/db/library/loans/4
0:/> echo who=Bob >/db/library/loans/1
echo: write error: not found
```

**Follow a link in a question** with a dot. `who.phone` is the telephone number of the member that `who` links to:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library members
echo who=Ada >/db/library/loans/4
-->

```session
0:/> cat /db/library/loans/3:who.phone
555-0142
0:/> cat /db/library/loans/:book,who.name,who.phone
3       Sam     555-0142
4       Ada     555-0199
0:/> cat '/db/library/loans/who.phone=555-0199:book'
4
```

So the telephone number is kept in one place, and every loan can show it.

**Rename a record,** and the links to it still work. A link isn't kept as a name. HyBase gives each member a number
that never changes, keeps that in the loan, and looks up the name when you read it:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library members
echo who=Ada >/db/library/loans/4
-->

```session
0:/> mv /db/library/members/Sam /db/library/members/Samuel
0:/> cat /db/library/loans/3:who
../members/Samuel
```

**Remove a record** that something links to, and HyBase refuses. Otherwise the loan would be to nobody:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library members
echo who=Ada >/db/library/loans/4
-->

```session
0:/> rm /db/library/members/Ada
rm: /db/library/members/Ada: directory not empty
0:/> rm /db/library/loans/4
0:/> rm /db/library/members/Ada
```

"Directory not empty" is what `rm` says of a directory with something in it. Here it means that other records link to
this one.

Sometimes you'd rather have them all go together. Add `cascade` to the command, and removing a member removes that
member's loans too, in one save:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library members
-->

```session
0:/> echo link loans who ../members cascade >/db/library/ctl
0:/> rm /db/library/members/Sam
0:/> ls /db/library/loans
```

Think before you use it. For a pupil's marks it's right, because marks mean nothing without the pupil. For a library
it's wrong: the book is still at Sam's house.

A table's key can't be a link itself. `drop loans who`, written to `ctl`, turns a link back into plain names.

> **TRY THIS:** With this link declared, run `lend 1 Bob` in one of the lending programs. What stops it? Then run `lend`
> alone. It prints a path where the name was, so change the program to ask for `who.name`, and for `who.phone` as well.

## 29.13 Names, limits and speed

**Awkward characters.** Some characters mean something special in a name: `/`, `=`, `:`, `,` and `%`, and a `*` at the
end. If a key has one of these in it, write it as `%` and its code in hex. The time `09:41` is `09%3A41` in a name, and
`ls` shows it that way too. In a program, never put something a user typed straight into a name. Pass it through
`DBKEY$`, `db-key` or `db+key` first, which do this for you. The lending programs don't bother, because a book's number never needs it. Add it
if other people will use yours. (Appendix E has the codes.)

**Limits.** These are the ones you might meet:

| What | At most |
|---|---|
| A record | 240 bytes |
| A key, or a value in a column with an index | 63 bytes |
| Columns in a table | 32 |
| The name of a table or a column | 15 characters |
| Databases open at once | 4 |

**Indexes.** To answer `author=Isaac Asimov`, HyBase reads every book. On a shelf of fifty, you won't notice. In a table
of thousands, you will. An **index** is a list that HyBase keeps of one column, in order, so that it can go straight to
the right place:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library
-->

```session
0:/> echo index books author >/db/library/ctl
0:/> cat '/db/library/books/author=Isaac Asimov:title'
Foundation
```

You ask in just the same way. The key has no need of an index, because the table is always in the order of its keys.
These times are from a table of 5,000 records, in the emulator:

| Job | Time |
|---|---|
| Read a value by its key | 15 thousandths of a second |
| Read the whole table | 9 seconds |
| Change a value | 54 thousandths of a second |
| Change a value in a column with an index | 90 thousandths of a second |
| Make an index | 44 seconds |

An index makes each change slower, because the index has to change too. So make one only for a column you often
search. It helps most when the answer is a few records out of many. `drop books author`, written to `ctl`, removes the
index and leaves the column alone.

> **WARNING:** `drop books`, with no column after it, removes the whole table and every record in it.

**A compressed database.** The database's file can be a compressed one (section 16.8). Close the database first, or
`compress` says `busy`:

<!-- session
hybase -m /sd/0/library.hdb
!file samples/hybase/library /ram/library
rc /ram/library
-->

```session
0:/> echo close library >/db/ctl
0:/> compress /sd/0/library.hdb
0:/> ls -l /sd/0/library.hdb
-zrw-rw-rw- f0    17408 2026-10-12 09:42 /sd/0/library.hdb
0:/> hybase /sd/0/library.hdb
/db/library
0:/> cat /db/library/books/1:title
The Hobbit
```

You use it just as before, and `compress -d` makes it plain again. A new database is compressed from the start if you make
it in a compressed directory. The test database of 5,000 records took 256 KB of the card, not 512 KB. But look at what it
does to the times:

| Job | Plain | Compressed |
|---|---|---|
| Read a value by its key | 0.015 seconds | 0.057 seconds |
| Read the whole table | 9.5 seconds | 12 seconds |
| Change a value | 0.056 seconds | 0.34 seconds |
| Change a value in a column with an index | 0.094 seconds | 0.54 seconds |
| Make an index | 45 seconds | 163 seconds |

So compress a database that you read far more often than you change. A power cut is no danger to your saved records, compressed
or not. But if a fault in the card spoils the block that says where the file's pieces are, a compressed database is
lost, and a plain one might not be. So keep a copy of any database that matters (section 29.6).

## 29.14 When it goes wrong

| Message | What it usually means here |
|---|---|
| `not found` | There's no record with that key, no such table, or the database isn't open. Type `hybase` to see what's open |
| `read-only`, when you write to `/db/...` | `/db` isn't in your shell's namespace. Type `mount '#h' /db` |
| `invalid argument` | There's no column of that name, or a value that should be a number isn't one |
| `busy` | Another program has a transaction open. When you close a database, it means that a file in it is still open, such as its `log` |
| `already exists` | `hybase -m` won't replace a file that's there. Leave out the `-m` to open it |
| `directory not empty` | Other records link to the one you're removing (section 29.12) |
| `too big` | The record is longer than 240 bytes |
| `read-only` | The database is on the ROM disk |

The `hybase` command is described again in Chapter 2 of the *Technical Reference*. The complete account of HyBase, with
how it works inside, is `docs/04-drivers/hybase.md` in the project's folder. There's a tool there for your PC too,
`hydra-os/pc/hybase.js`, which makes and reads the same database files.
