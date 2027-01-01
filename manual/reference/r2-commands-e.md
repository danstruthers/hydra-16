## ed

A program: the line editor.

#### Syntax

```text
ed [file]
```

#### Arguments

*file*
: The file to edit. One that doesn't exist is not an error: `ed` says `new file` and starts with nothing, and
  the file is made when the text is first written with `w`.

#### Description

`ed` holds the file's lines in memory and changes them by commands typed at its `*` prompt, each naming the
lines it is about by their numbers. It needs nothing of the terminal but lines in and lines out, so it works
over any connection, in a script, and with its input from a pipe. Its commands are in Chapter 13.

Nothing is written to the file until a `w` command.

#### See also

`edit`; Chapter 13, under `ed`.

## edit

A program: the screen editor.

#### Syntax

```text
edit [[+n] file ...]
```

#### Arguments

*file*
: A file to edit. Several can be given, each in a buffer of its own; one that doesn't exist starts empty. With
  none, `edit` starts with an empty, unnamed buffer.

`+`*n*
: Start with the cursor on line *n* of the file named next. It can come before each file: `edit +5 a +20 b`.

#### Description

`edit` shows the text on the whole screen and the cursor moves through it; what is typed goes in where the
cursor is. Its commands are control keys, listed along the bottom of its screen, in the manner of `nano`
(Chapter 13). It needs a terminal that understands the cursor's escape sequences (section 15.7), which HydraOS's
own screen and any terminal emulator do.

The text is kept in the task's RAM banks, so a file's size is limited by those, not by the 32K of ordinary
memory.

HyBASIC's `EDIT` command runs this program on the program in memory.

#### See also

`ed`, `more`; Chapter 13, under `edit`.

## exportfs

A program: serves its namespace as 9P2000, for a PC to mount.

#### Syntax

```text
exportfs [-r root] [file]
exportfs -n settings [file]
```

#### Arguments

`-r` *root*
: The tree served: *root* and what is under it. Without it, `/`. A client's attach name (its `aname`) is a path
  within it. Nothing a client sends reaches above *root*.

`-n` *settings*
: Several places served as one tree, as the file *settings* says (below).

*file*
: The file the 9P messages are read from and written to. Without it, `/dev/ser9p`: the serial line's, with the
  PC tool's bridge at its other end.

#### Description

`exportfs` reads a 9P2000 T-message from *file*, does it with the file calls in its own namespace, and writes the
R-message back, one message at a time, until it is killed. The PC tool (`--9p`) and the emulator (`--9p`) give the
serial line's messages a TCP port, so that any 9P client on the PC can mount the Hydra's tree (section 11.10).

It speaks 9P2000, not 9P2000.u or 9P2000.L (it answers a client that asks for those with `9P2000`), with an
`msize` of 512 at most (on the serial line, 240) and 240 at least; it needs no authentication. Every file's owner,
group and last modifier is `hydra`. A directory's mode has `x` wherever it has `r`. Its errors are Unix's strings
(`No such file or directory`, `Read-only file system` ...), which Linux's client turns back into its error numbers.
It keeps 48 fids at once; the task's 16 file descriptors limit how many files can be open.

A request that waits (a read of a window's `cons`, of an empty pipe) holds up the requests after it. The console's
raw line, `/dev/ser`, is not served: its bytes are the 9P messages' own.

With `-n`, the lines of *settings* say what is served. A word with spaces in it goes in single quotes, with `''` for a quote in it;
`#`, at a line's start or after a space, starts a comment. There are at most 32 lines of `bind` and `allow`, and 2,048 bytes.

| Line | What it says |
|---|---|
| `bind` *new* *old* | The Hydra's file or directory *new* is seen by clients at *old*. What isn't bound isn't there. The directories on the way to *old* are there, and hold only what is bound in them |
| `allow` `anyone` *right* *path* | From *path* down, clients may `read`, `write`, or do `nothing`. The longest *path* that fits counts. Without one, `read` |

What has the right `nothing`, and any name that starts with a dot, is not listed, and gets `No such file or directory`. With
`write`, what is in a place can be made, changed, renamed and removed, but not the bound place itself. The lines for a host on a PC,
`gridhost.js`, are the same (Appendix H).

#### Exit status

It runs until it is killed. The error's text, after a message that ends with it: `exportfs: /dev/ser9p: busy` (another
program has it open), `exportfs: /nothing: not found` (no such *root*), or a failed read or write of *file*. A mistake in
*settings* ends it before anything is served, with the line's number: `exportfs: pub.txt: line 3: it's bind new old`. `usage` for
bad arguments.

#### See also

`textsurf`; `docs/design/plans/9P.md`; sections 11.10 and 28.8.

## fat

A program: lists and copies the files on a PC's card, and writes to it.

#### Syntax

```text
fat [-l] disk [path ...]
fat -c disk path ... to
fat -w[v] disk path ... [:folder]
fat -m disk folder ...
fat -d[r] disk path ...
```

#### Arguments

*disk*
: The card's number, as in `/dev/sd`: `1` is the card in `/dev/sd/1`. Or the name of a file that is the image of a card.

*path*
: A file or a directory on the card. Capitals and small letters are the same. A name with spaces in it goes in quotes. With
  `-w`, a file or a directory of the Hydra's.

`-l`
: The long form of a list: each file's length, date and time before its name.

`-c`
: Copy each *path* to *to*, on the Hydra's own disks. `/` is all of the card.

`-w`
: Copy each *path* to the card: to its first directory, or into *folder*, a directory on the card, if the last name has a
  `:` in front of it. `-wv` prints each name as it is copied.

`-m`
: Make each directory on the card.

`-d`
: Remove each file, or empty directory, from the card. `-dr` removes directories with all that is in them.

#### Description

A card formatted by a PC or a camera has a FAT file system, which the Hydra's disks don't use. `fat` reads and writes one
directly: FAT12, FAT16 and FAT32.

With no option, a directory's names are listed, one a line, with a `/` after a directory's; with no *path*, those of the
card's first directory. A file is written to standard output: `fat 1 notes.txt | more`.

With `-c`, files and directories are copied as `cp -r` copies them. If *to* is a directory, each *path* goes into it.
Otherwise there can be only one *path*, and its copy is named *to*. A name of more than 31 characters, which is as many as the
Hydra allows, is copied under its short name, such as `LETTER~1.TXT`, and `fat` says so.

With `-w`, a file of the same name on the card is replaced, without a question. A directory is copied with all that is in it,
and joined with one of the same name that is there. Each file keeps its own date.

If the card was put in while the system was running, `echo init >/dev/sd/1/ctl` makes the system look at it.

#### Exit status

Empty on success. `1` if something couldn't be read, copied, made or removed. `not a FAT disk` if it isn't one. `usage` for bad
arguments.

#### Errors

| Message | Cause |
|---|---|
| `exFAT: format it as FAT32` | The card has the file system that cards of 64 GB and more are sold with |
| `past the first 2 GB` | The file is further into the card than the Hydra reads. Format the card, and copy only what is wanted to it |
| `damaged` | The card's own tables make no sense there |
| `not taken out cleanly: check it on a PC first` | The card was pulled out of a PC, or lost its power, while it was being written. `fat` won't write to it until a PC has checked it. |
| `its two tables differ: check it on a PC first` | The same, found another way |
| `no room on the disk` | The file doesn't fit in the card's first 2 GB. Nothing of it is written |
| `not a name a FAT disk can have` | A name with one of `" * : < > ? \ |` in it |
| `the one there is read-only` | The card's file is marked so. It is neither replaced nor removed |
| `not empty (-dr: all that's in it too)` | `-d`, and a directory with something in it |

#### Notes

A name of one character is always a card's number. Write `./x` for an image called `x`.

A copy that `-c` makes has the date of the copying.

If the card is pulled out, or the power goes, while `fat` is writing, each file on it is the old one or the new one, whole. Some
space may be lost, which a PC's check gives back.

#### See also

`cp`, `df`, `tar`.

#### Example

```text
% fat -l 1
      512 2026-12-25 13:45 notes.txt
        0 2026-12-25 13:45 Photos/
% fat -c 1 notes.txt /ram
% fat -wv 1 song.mml :Music
```

## file

A program: says what kind of file each is.

#### Syntax

```text
file name ...
```

#### Description

Each file's first 512 bytes are read, and a line is printed that says what it is. The answer comes from what is in the file. Its
name isn't looked at.

| Answer | Of |
|---|---|
| `a program: ls, run in a bank` | The Hydra's programs, with the name each has in itself, if it has one; `in the ROM` for the paged ROM's modules. Drivers and libraries are named too |
| `a script` | A text whose first line starts with `#!` |
| `text` | Text. It adds `in UTF-8` for text with accented letters written that way, and `its lines ended as a PC's` for lines that end with CR and LF |
| `a ZSM song`, `a WAV sound` | Music and sound |
| `a PNG picture`, and JPEG, GIF and BMX | Pictures. BMX is the Vera's |
| `a HyBase database`, `a tar archive`, `a zip archive`, `a gzip file`, `a PDF document` | What it says |
| `a HydraFS disk's image`, `a FAT disk's image`, `a disk's image, with partitions` | A whole disk in a file |
| `a directory`, `empty` | |
| `a device's file (#c)` | A driver's file. It isn't read, as reading it could wait, or do something |
| `data` | Anything else. Text in Latin-1 with accented letters is `data` too |

#### Exit status

Empty on success. `1` if a file can't be read. `usage` with no names.

#### See also

`ls`, `xd`, `dis`.

#### Example

```session
% file /rom/lib/profile /bin/cat /rom/songs/scom.zsm /dev/time
/rom/lib/profile: text
/bin/cat: a program: cat, run in a bank
/rom/songs/scom.zsm: a ZSM song
/dev/time: a device's file (#t)
```

## forth

A program: HyForth.

#### Syntax

```text
forth [-l] [file [argument ...]]
```

#### Arguments

*file*
: A file of Forth to run. When it has been read to its end, HyForth ends. The arguments after it are the
  script's own (`argc` and `arg`, section 22.9).

`-l`
: Start as a login shell: build the namespace and run the profile, `/lib/forth/profile.fs`, first (section
  10.16).

#### Description

With no file, HyForth starts at its prompt, which shows the current directory. It is the shell a Hydra starts
with: besides Forth's words it runs programs by name (section 10.15). `bye` leaves it.

#### Exit status

`1` if the file can't be read.

#### See also

Chapter 4 of this book; Chapters 21 and 22.

## free

A program: reports how much memory there is.

#### Syntax

```text
free
```

#### Description

Two lines are printed. The first is the RAM every task has for itself in banks: 128K for each RAM module
fitted. The second is the shared RAM: its size, how much of it is in shared segments and how many of those
there are, and how much is free.

The figures are for the machine, not for one program. To see what a task is using, look in `/proc` (section
19.8).

`free` takes no options: one (a word starting with `-`) prints the usage line, `usage: free`. Other arguments are
ignored.

#### Exit status

Empty. `usage` for an option.

#### See also

`ps`, `df`; Appendix F.

#### Example

```session
0:/> free
ram     384 KB a task (3 modules)
shared  1024 KB, 512 KB in segments (1), 512 KB free
```

## fsck

A program: checks a disk's file system, and can repair it.

#### Syntax

```text
fsck [-f] disk
```

#### Arguments

*disk*
: The disk's name: the name it has under `/sd`, or the letter of a built-in disk (`r` is the RAM disk).

`-f`
: Fix what is found wrong.

#### Description

The check is done by the storage driver, which `fsck` asks through the disk's control file. It reads every
directory and every file's list of clusters, and compares what the files use with the free map. It then prints
the disk's label, its free space, and what it found:

* **lost**: clusters marked as used that no file has. They are wasted space.
* **unmarked**: clusters a file has that are marked free. Something else could be given them.
* **twice**: clusters that two files both claim.

All three are 0 on a sound disk. `-f` puts the free map right, which cures the first two.

#### Exit status

`1` if there is no such disk. `usage` with no disk.

#### See also

`df`, `mkfs`, `label`; section 16.6.

#### Example

```session
0:/> fsck r
hydrafs label=RAM
free 252 KB of 255 KB
check: lost 0, unmarked 0, twice 0
banks $00-$1f
```

## grep

A program: prints the lines that match a pattern.

#### Syntax

```text
grep [-chilnrsv] [-e] pattern [file ...]
```

#### Arguments

*pattern*
: A regular expression.

*file*
: The files to search. Standard input if there are none.

| Option | Effect |
|---|---|
| `-c` | Print a count of the matching lines, not the lines |
| `-h` | Don't put the file's name before each line |
| `-i` | Treat capitals and small letters as the same |
| `-l` | Print only the names of the files that have a matching line |
| `-n` | Put each line's number before it |
| `-r` | Look in every file of each directory named, and of the directories in it. With no name, the current directory's |
| `-s` | Say nothing about files that can't be read |
| `-v` | Print the lines that don't match |
| `-e` | The next argument is the pattern, even if it starts with `-` |

#### Description

Each line of each file is tested, and printed if some part of it matches the pattern. When more than one file
is named, or with `-r`, each line printed has its file's name and a colon before it.

A file that isn't text, such as a program, has no lines to print. If the pattern is in it, `grep` prints `NAME: not text, but it
matches`.

`-r` stays on one disk: a directory where another disk is mounted is skipped, with the message `another disk: not looked in`. Without
`-r`, a directory is reported: `a directory (-r: what's in it)`.

The pattern's language:

| Pattern | Matches |
|---|---|
| *c* | The character *c*, if it is not one of those below |
| `\`*c* | The character *c*, whatever it is |
| `.` | Any one character |
| `[abc]`, `[a-z]` | One character of those listed, or in the range |
| `[^abc]` | One character not listed |
| `^`, `$` | The start of the line, and its end |
| *e*`*` | *e* any number of times, none included |
| *e*`+` | *e* once or more |
| *e*`?` | *e* once or not at all |
| *e1*`|`*e2* | Either |
| `(`*e*`)` | *e*, as a group |

A pattern matches anywhere in a line unless `^` and `$` tie it down. The shell reads the command line first, so
a pattern with any of rc's own characters in it goes in quotes.

#### Exit status

Empty if a line matched. `no matches` if none did. `1` if a file could not be read. `bad expression`, after a
message saying what is wrong, for a pattern that isn't one. `usage` for bad arguments.

A script can therefore test for a match directly: `if(grep -s pattern file >/dev/null) ...`.

#### Notes

A line longer than 254 bytes is matched, and printed, in pieces.

#### See also

`sort`, `uniq`, `wc`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo one >a; echo two >b
% grep o a b; grep -c o a; grep -l t a b
a:one
b:two
1
b
% grep z a; echo status $status
status no matches
% grep '[' a
grep: bad expression: no ]
```

## head

A program: prints the first lines of files.

#### Syntax

```text
head [-N | -n N] [file ...]
```

#### Arguments

`-`*N*, `-n` *N*
: How many lines: a number. 10 if it is not given.

#### Description

The first *N* lines of each file are written to standard output, or all of a file that has fewer. With no
files, standard input's. Several files are printed one after another with nothing between them.

#### Exit status

Empty on success. `1` if a file can't be read. `usage` for an option that isn't a number.

#### See also

`tail`, `more`, `cat`.

## hello

A program: a test program, which greets its first argument.

#### Syntax

```text
hello [word]
```

#### Description

`hello` is the program `init` runs first when the system starts, to show that programs load and run. It prints
`hello, ` and its first argument, and ends on purpose with the exit code 7 and the status `bye`.

#### Exit status

`bye`, always.

## help

A program: shows a newcomer where to begin.

#### Syntax

```text
help
```

#### Description

One screen is printed: the commands to start with, how to find the others with `man`, where files are kept, and the
keys that bring back a line and stop a command.

#### Exit status

Empty on success. `usage` if there's an argument: about one command, ask `man`.

#### See also

`man`; section 8.10.

## hwtest

A program: restarts the Hydra into its hardware test.

#### Syntax

```text
hwtest
```

#### Description

The machine is reset and the hardware test, which is in the ROM, runs in place of HydraOS (section 6.7).
Everything that was running stops, as at any reset.

#### See also

`reboot`; section 6.7.

## hybase

A program: starts the database driver, and opens or makes a database.

#### Syntax

```text
hybase [-m] [file [name]]
```

#### Arguments

*file*
: A database's file. Without one, the databases that are open are listed.

*name*
: The database's name, for its folder in `/db`. Without one, it is the file's name, up to its first dot.

`-m`
: Make the file first: a new database, with no tables. A file that is there already is left alone.

#### Description

The driver, `hybase`, is started if it isn't running, and its files are put at `/db` in the shell's namespace. The
database's folder there is printed when it is open. A database that is open already is left as it is.

A command typed in HyBASIC's or hylang's shell can't change that shell's namespace. There, type `mount '#h' /db` after
this one, or put `start hybase` in the card's boot script.

The file can be a compressed one: `compress` it while the database is closed, or make it in a compressed directory. It
takes less room, and changes to it are slower.

#### Errors

| Message | Cause |
|---|---|
| `not found` | There is no such file. `-m` makes one |
| `already exists` | With `-m`, the file is there. Without it, another database has that name |
| `busy` | The file is open already, by another name |
| `invalid argument` | The file isn't a database, or the name can't be a folder's in `/db` |

#### Example

```session
% hybase -m /sd/0/school.hdb
/db/school
% echo table students name:text grade:number >/db/school/ctl
% echo grade=11 >/db/school/students/ada
% cat /db/school/students/:
ada     11
```

#### See also

`start`, `mount`.

## hylang

A program: hylang.

#### Syntax

```text
hylang [-l] [file [argument ...]]
```

#### Arguments

*file*
: A file of hylang to run. When it has been read to its end, hylang ends. The arguments after it are the
  program's own: in it, `args` is a list of the file's name and its arguments (section 23.14).

`-l`
: Start as a login shell: build the namespace and run the profile, `/lib/hylang/profile.hl`, first (section
  10.16).

#### Description

With no file, hylang starts at its `hylang>` prompt, where each expression typed is evaluated and its value
printed after `=>`. `exit` leaves it.

#### Exit status

`1` if the file can't be read.

#### See also

Chapter 5 of this book; Chapters 23 and 24.

## kill

A program: ends tasks, by their numbers.

#### Syntax

```text
kill [-i] task ...
```

#### Arguments

*task*
: A task's number, as `ps` shows it.

`-i`
: Interrupt the task instead of ending it.

#### Description

Each task is sent a note. Without `-i` it is the kill note, which no program can catch or ignore: the task
ends at once, its files are closed and its memory is freed. With `-i` it is the interrupt note, the one
<kbd>CTRL</kbd>-<kbd>C</kbd> sends: a program that handles it can tidy up, or carry on.

#### Exit status

Empty if every task was sent its note. `1` if any wasn't: `no such task`, `not allowed` for the kernel's task and the
drivers', or `invalid argument` for something that is not a number. `usage` with no task.

#### See also

`slay`, `ps`.

#### Example

<!-- session
rc
-->

```session
% sleep 30 &
% kill $apid; echo status $status
status
% kill 99
kill: 99: no such task
```

## label

A program: shows or sets a disk's label.

#### Syntax

```text
label disk [word ...]
```

#### Arguments

*disk*
: The disk's name: the name it has under `/sd`, or the letter of a built-in disk.

*word*
: The new label: the words, joined with one space between each.

#### Description

With no words, the disk's label is printed. With words, it is set. The label is a name kept in the file system
itself, which `df` shows; it travels with a card.

#### Exit status

Empty on success. `1` if the disk isn't there or can't be written. `usage` with no disk.

#### See also

`df`, `mkfs`.

## ls

A program: lists files.

#### Syntax

```text
ls [-ldUtSrC1] [name ...]
```

#### Arguments

*name*
: A file or a directory. The current directory if none is given.

`-l`
: The long form: a line of details for each.

`-d`
: List a directory itself, not what is in it.

`-t`
: In the order of their times, the newest first.

`-S`
: In the order of their lengths, the longest first.

`-r`
: The other way round: by name from the last, or with `-t` or `-S` the oldest or the shortest first.

`-U`
: Unsorted: in the directory's own order.

`-C`
: In columns, into a pipe or a file too.

`-1`
: One to a line, at a console too. (It is the digit one.)

#### Description

For a directory, each entry in it is listed, in the order of their names. Capitals and small letters are the same for the order. A
directory's name has a `/` after it, except in the long form, where the mode says what it is. For a file, its own name is
listed. Files named are listed before the contents of the directories named.

At a console, the names are in as many columns as fit the window, across and then down. Into a pipe or a file, they are one to a
line, which is what `wc -l`, `grep` and `xargs` want.

A directory in a HyBase database (`/db`) keeps its own order, which is that of the question asked, unless `-t`, `-S` or `-r` asks
for another.

The long form's line has five parts: the mode, the device, the length in bytes, the date and time the file was
last changed, and the name.

```text
d-rw-rw-rw- fr        0 2000-01-01 00:00 lib
```

The mode's first character is `d` for a directory, `a` for an append-only file and `-` otherwise. The second is
`z` for a compressed file, or a directory whose files are compressed (see `compress`), and `-` otherwise. A compressed
file's length is its real one, not the room it takes. Then come three groups of `r`, `w` and `x`, for reading, writing and running, as Plan 9 lists them;
HydraOS has no users, so the three groups are always alike. A file that can't be written, such as anything on the ROM disk,
has no `w`. The device is the letter of the driver the file belongs to, and the letter or digit of its disk if
it has one: `fr` is the file system on the RAM disk, `fx` on the ROM disk, and `c-` the console.

#### Exit status

Empty on success. `1` if a name isn't there; the others are still listed. `usage` for an unknown option.

#### See also

`du`, `df`, `pwd`, `compress`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo one >a; mkdir d
% ls
a     bin/  d/    lib/
% ls -ld d nothere
ls: nothere: not found
d-rw-rw-rw- fr        0 2026-10-12 09:41 d
```

## man

A program: shows a command's entry from this chapter.

#### Syntax

```text
man [name ...]
man -k word
```

#### Arguments

*name*
: A command. Without one, every command is listed, with a line about each.

`-k` *word*
: List the commands with *word* in their name or in the line about them. Capitals and small letters are the same.

#### Description

The entry is the one in this chapter, without its examples. The shell's own commands have entries too.

The text is folded to the width of the window. At a console it is shown a screen at a time, with `--more--` after each: any
key shows the next screen, and `q` stops. Into a pipe or a file, all of it is written, in
lines of up to 79 characters.

#### Exit status

Empty on success. `1` if there is no entry for a name. `no matches` if `-k` found nothing. `usage` for bad arguments.

#### Files

`/lib/man/commands` has the entries, packed so that they take less room. `man` is the only program that reads it.

#### See also

`whatis`, `more`.

#### Example

```session
0:/> man -k disk
df           lists the disks, with their sizes and the space free
fsck         checks a disk's file system, and can repair it
label        shows or sets a disk's label
mkfs         makes a new, empty file system on a disk
```

## mkdir

A program: makes directories.

#### Syntax

```text
mkdir [-p] dir ...
```

#### Arguments

`-p`
: Make the directories on the way too, as needed, and don't complain about one that exists.

#### Description

Each directory is made, empty. Without `-p`, the directory it goes in must exist, and the directory itself must
not. With `-p`, each directory on the way is looked for before it's made, so one that's a mount point, as `/sram`
or a card's `/sd/0`, counts as there.

#### Exit status

Empty on success. `1` if any could not be made: `already exists`, `not found` (the directory it would go in),
`read-only`, `not a directory` (with `-p`, a file on the way), `no such device` (no card there).

#### See also

`rmdir`, `rm`, `ls`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% mkdir d; mkdir d; echo status $status
mkdir: d: already exists
status 1
% mkdir p/q
mkdir: p/q: not found
% mkdir -p d p/q; ls p
q/
```

## mkfs

A program: makes a new, empty file system on a disk.

#### Syntax

```text
mkfs [-fp] disk [word ...]
```

#### Arguments

*disk*
: The disk's name: the name it has under `/sd`, or the letter of a built-in disk.

*word*
: The new file system's label.

`-f`
: A full format: write the whole of the free map. Without it only what is needed is written, which is much
  quicker on a large card.

`-p`
: Make the file system in a new partition of its own, after the partitions a card already has, leaving them
  alone.

#### Description

**Everything on the disk is lost.** `mkfs` does not ask first. The disk gets a HydraFS file system with nothing
in it, which the storage driver makes.

#### Exit status

Empty on success. `1` if there is no such disk, or it can't be done. `usage` with no disk.

#### See also

`fsck`, `label`, `df`; Chapter 16.

## mods

A program: lists the modules in the paged ROM.

#### Syntax

```text
mods
```

#### Description

One line is printed for each module, under a heading: the ROM bank or banks it is in, its type, and its name. A
module that shares a bank with others is shown as the bank, a `+`, and the page in the bank where it starts.

The types are `program` (run by name), `driver`, `library` (code that programs call), and `boot`: a driver that
the kernel starts itself as the system comes up.

Programs that are not modules, the ones in `/rom/bin`, are files on the ROM disk and are not listed here: `ls
/rom/bin` shows those.

#### Exit status

Empty.

#### See also

`ps`; section 19.10.

## more

A program: shows text a screen at a time.

#### Syntax

```text
more [file ...]
```

#### Description

Each file, or standard input if there are none, is shown a screen at a time, whatever the window's size. The bottom line
shows `--more--`, and `more` waits for a key from the console:

| Key | Effect |
|---|---|
| space, <kbd>RETURN</kbd>, Page Down | The next screen |
| `b`, Page Up | The screen before |
| `j`, down; `k`, up | A line on; a line back |
| `g`, Home; `G`, End | The start; the end |
| `/`*word* and <kbd>RETURN</kbd> | The next line that has the word in it: a pattern, as `grep`'s, capitals and small letters the same |
| `n` | The next one after that |
| `h` | The keys |
| `q` | Stop |

The keys are read from the console itself, not from standard input, so `more` works at the end of a pipe: `ls
-l /rom/bin | more`.

`more` ends by itself after the last line, and text that fits on the screen is printed without a stop. If the end was reached
with `G`, or by finding a word, it shows `--end--` and waits, so that there is a way back.

What has been shown is kept in the task's RAM banks. Of a text longer than those, the start is let go, and `more` can't go
back to it.

If the output isn't a console, `more` only copies, as `cat` does.

#### Exit status

Empty on success. `1` if a file can't be read.

#### See also

`head`, `tail`, `cat`, `edit`.

## mv

A program: moves or renames files.

#### Syntax

```text
mv [-iv] from to
mv [-iv] from ... dir
```

#### Arguments

*from*
: A file or directory to move. There can be several if the last name is a directory.

*to*
: The new name. If it is an existing directory, *from* goes into it under its own name.

`-i`
: Ask before replacing a file that is there: `replace NAME?` at the console. An answer that starts with `y` replaces it.

`-v`
: Print each file as it is moved: `a -> b`.

#### Description

**Within one directory**, a move is a rename: the entry's name is changed, and nothing is copied. A file
already at the new name is replaced in one step. If the power fails, the name has the old file or the new one, whole.

**To another directory**, on the same disk or another, the file is copied there and the original is then removed. A
directory is copied with all that is in it. Only when the whole of it has been copied is the original removed. If some of it can't be
copied, the original stays as it was, and so does what was copied.

What is moved is compressed or not as files made in its new directory are. A directory that is marked compressed keeps its mark.

Moving a file to itself does nothing. A directory is never put in place of another, nor joined with it.

#### Exit status

Empty on success. `1` if anything could not be moved. `usage` with fewer than two names, or for an unknown option.

#### Errors

Each is printed as `mv: name: reason`.

| Reason | Cause |
|---|---|
| `not found` | *from* isn't there, or a directory in *to*'s path isn't |
| `already exists` | *from* is a directory, and there is something of that name there |
| `a directory can't go into itself` | *to* is inside *from* |
| `not moved: some of it can't be copied` | The new disk is full, for example |
| `another disk, or a mount point: not removed` | *from* is a disk's own directory, such as `/ram`, or has another disk mounted in it |
| `read-only` | A disk that can't be written |

#### See also

`cp`, `rm`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo one >a; echo two >b; mkdir d e
% mv a c; mv c b; cat b
one
% mv b d; ls d
b
% mv d e; ls e
d/
% mv e e/d/x; echo status $status
mv: e/d/x: a directory can't go into itself
status 1
```
