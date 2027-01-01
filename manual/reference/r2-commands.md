# Chapter 2. Commands

A command is a program in `/bin`, or one of the shell's own, which are at the end of the chapter. This chapter
describes each one's command line: what it takes, what it does with it, what it prints when it can't, and the
status it ends with. The languages and the larger tools have chapters of their own in the manual, to which their
entries here point.

**The exit status.** Every program ends with a status, which rc keeps in `$status` (section 10.9). It is empty
for success. For failure it is a short text: most often `1`, and `usage` when the arguments made no sense, in
which case the program has printed its usage line. A few programs have statuses of their own, and their entries
say so.

**Messages.** What a program has to say about a failure goes to standard error, not into a pipe's data, as
`name: what: why`. The *why* is usually the system's own text for an error (Appendix G): `not found`,
`read-only`, `is a directory`. A program that writes into a pipe says nothing when the program after it has read all
it wanted and ended, as `head` does: it ends too, with the status `write error`.

**Options** are single letters after a `-`, and they come before the other arguments. In most programs letters
can be joined, `-ld` being `-l -d`, and `--` ends the options, so that the argument after it can start with a `-`
(`rm -- -x` removes the file `-x`). The exceptions: rc's `-c`, `-l` and `-i`, and the languages' `-l`, must each
be a word of its own; an option that takes a value has the value as the next word (calc's `-b` and `-d`, dis's
`-l` and `-o`, grep's `-e`, bankrun's `-n`); and rc, the languages, `db`, `dis` and `bankrun` don't take `--`.
`-` alone is not an option, and unless an entry says otherwise it is not standard input either: it is a file
called `-`.

**Paths.** A path in an argument can be at most 127 characters long once it has been made absolute.

**Standard input.** The programs that read files read standard input when they are given none, which is how
they are used in a pipe.

**Where a program runs.** Most of the programs here are bank programs. A plain command that a shell waits for,
at rc's prompt or HyForth's, runs one in the shell's own task, from a RAM bank where it stays loaded for the next
time; in a pipeline or in the background it has a task of its own. `as`, `new-window` and `tail` always have a
task of their own. So do the programs that aren't bank programs, which are read into their task as they start:
`bankrun`, `cal`, `calc`, `db`, `diff`, `dis`, `ed`, `edit`, `exportfs`, `fat`, `file`, `grep`, `more`, `sed`, `setup`, `sort`, `start`, `sum`,
`time` and `tr`. None of the
programs that run in a shell's task changes its environment, namespace or current directory,
but `bind`, `mount`, `unmount` and `newns`, whose purpose that is.

## as

A program: the 65C02 assembler.

#### Syntax

```text
as [-bl] {file.s | -} [out | -]
```

#### Arguments

*file.s*
: The source. `-` reads the source from standard input.

*out*
: The file to write. If it is left out, the source's name without its `.s`; for a source read from standard
  input, standard output. `-` writes to standard output. A source whose name doesn't end `.s` must be given an
  *out*: without one, `as` says `as: file.s's name doesn't end .s: give the output's (as file.s out)` and
  assembles nothing.

`-l`
: Write a labels file too, *out*`.lbl`: every label and its address, which `db` and `dis -l` read. It needs a
  named output.

`-b`
: Write the bytes alone, with no program header, assembled from the address `.org` gives, or $0800 if there is
  none.

#### Description

The source is in ca65's assembly language (Chapter 31). Without `-b` the output is a program in the form the
system loads and runs: `as hi.s` makes `hi`, which `./hi` runs. The assembler is the same code that assembles
the `ASM` blocks of a HyBASIC program.

#### Exit status

Empty on success. `1` if the source can't be read, or has a mistake, which is reported as `as: file:line:
message`, or if its name doesn't end `.s` and there is no *out*. `usage` for bad arguments.

#### See also

`dis`, `db`; Chapter 31.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo ' lda #' >bad.s
% as bad.s; echo status $status
as: bad.s:1: a bad expression
status 1
```

## bankrun

A program: runs a bank program's child, to try it.

#### Syntax

```text
bankrun [-n N] child [argument ...]
```

#### Arguments

*child*
: A child's file, a name ending `.bp`. A **child** is a piece of a program kept in a file of its own, which the
  program loads into a RAM bank and calls like a subroutine, in the program's own task (`BANK_LOAD`, Chapter 3
  of this book). The arguments after it are the child's.

`-n` *N*
: Call the child *N* times, and then print how long the calls took, as `N calls: T ticks` (a tick is a
  two-hundredth of a second).

#### Description

`bankrun` loads the child into a RAM bank of its own and calls the child's function `run`, as `run(argc, argv)`:
the child's own name is the first of the arguments, as a program's is. A child can use what `bankrun` has of the
C library (`printf`, the files, the strings, `malloc`). `/rom/lib/bank/hello.bp` is one to try: it prints its
arguments and returns how many there were, so `bankrun /rom/lib/bank/hello.bp one two` ends with the status `2`.

A child that can't be loaded is reported on standard output, as `bankrun: child: why`: `no such file, or not
read whole`, `not a bank program` (the file isn't a child), `no run in it`, `uses what bankrun hasn't: ` and the
name it wanted, `its zero page too much`, `no bank free`, `no exports' file`, `not set up`.

#### Exit status

The number `run` returns: 0 is success. `1` if the child couldn't be loaded. With no child, `bankrun` prints its
usage line, and the status is `1`.

#### See also

`BANK_LOAD` and `RUN` (Chapter 3 of this book); section 32.6.

#### Example

```session
0:/> bankrun /rom/lib/bank/hello.bp
hello from a bank program (/rom/lib/bank/hello.bp)
```

## basename

A program: gives the last part of a path, or the directory before it.

#### Syntax

```text
basename name [ending]
basename -d name
```

#### Arguments

*name*
: A path. There needn't be such a file: only the name is looked at.

*ending*
: Taken off the end of the result, if the result has it and isn't only that.

`-d`
: Give the directory part instead: `.` if *name* has none.

#### Description

The result is everything after the last `/`. A `/` at the end of *name* isn't counted. It is for scripts, which use it
between `` `{ `` and `}`: `` for(i in songs/*.mml) play -o /ram/`{basename $i .mml}.zsm $i ``.

#### Exit status

Empty. `usage` for bad arguments.

#### See also

`walk`, `pwd`.

#### Example

```session
0:/> basename /ram/songs/tune.mml
tune.mml
0:/> basename /ram/songs/tune.mml .mml
tune
0:/> basename -d /ram/songs/tune.mml
/ram/songs
```

## basic

A program: HyBASIC.

#### Syntax

```text
basic [-l] [file [argument ...]]
```

#### Arguments

*file*
: A program to load and run. When it ends, HyBASIC ends. The arguments after it are the program's own, which it
  reads with `ARG$` and `COMMAND$`.

`-l`
: Start as a login shell would: make the default namespace and run the profile first (section 10.16).

#### Description

With no file, HyBASIC starts at its prompt, where lines are run as they are typed and numbered lines build a
program. `SYSTEM` or `BYE` leaves it. When its standard input is the console, with `-l` or without, it first
prints the line `HyBASIC (QuickBASIC's kind), BYE to end`; running a file, or reading a pipe, it doesn't.

#### Exit status

At the prompt: always `0`, whatever number `SYSTEM` or `BYE` is given. Running a file: empty if the program ran
to its end; the status given to `SYSTEM` or `END`; `1` if the file can't be read or the program stopped with an error,
which is printed as `file:line: message`.

#### See also

Chapter 1 of this book; Chapters 25 and 26.

## cal

A program: prints a calendar.

#### Syntax

```text
cal [-m] [month] [year]
```

#### Arguments

*month*
: 1 to 12. By itself, that month of this year.

*year*
: 1583 to 9999. By itself, all twelve months of it.

`-m`
: The weeks start on Monday. Without it, they start on Sunday.

#### Description

With no month and no year, it prints this month. When the output is a console, today is shown in reverse.

The years are those of the Gregorian calendar, which began in 1582.

#### Exit status

Empty on success. `usage` for anything else, a month or a year out of range included.

#### See also

`date`.

#### Example

```session
0:/> cal -m 2 2027
   February 2027
Mo Tu We Th Fr Sa Su
 1  2  3  4  5  6  7
 8  9 10 11 12 13 14
15 16 17 18 19 20 21
22 23 24 25 26 27 28

```

## calc

A program: works out an expression in the Hydra's numbers.

#### Syntax

```text
calc [-b base] [-d digits] [expression ...]
```

#### Arguments

*expression*
: The arguments, joined with spaces, are one expression. With none, `calc` reads standard input and works out
  each line, until the end of the input.

`-b` *base*
: Print answers in this base: a base string (section 20.4).

`-d` *digits*
: The number of significant digits for results that can't be exact, 1 to 100. 12 if it is not given.

#### Description

The numbers are those of Chapter 20: integers of up to 255 bytes, exact fractions, decimals and complex numbers. The
operators are `+`, `-`, `*`, `/`, `%` (the remainder of dividing integers) and `^` (a power), with parentheses.
The functions, each applied to what follows it, are `sqrt`, `exp`, `log`, `sin`, `cos`, `tan`, `atan`, `abs`,
`floor`, `round`, `truncate`, `fib`, `numerator`, `denominator`, `re`, `im`, `rational` and `random`; and with
two arguments in parentheses, `gcd`, `pow`, `complex`, `fixed` and `round`. `round(`*x*`, `*n*`)` rounds *x* to *n* places after the
point, or, with *n* below 0, to tens, hundreds and so on. A half goes away from 0. The constants are `pi`, `e` and `i`. The
functions and powers take complex numbers too, and give their principal values (`sqrt(3+4i)` is `2+1i`); `abs` of a
complex number is its modulus (`abs(3-4i)` is 5).

Each answer is printed on a line of its own. A mistake in one expression is reported and, when lines are being
read, the next line is gone on with.

The shell reads the command line first. `^`, `(`, `)`, `#`, `*` and `'` all mean something to rc, so an
expression that uses them goes in quotes: `calc '2^10'`.

#### Exit status

Empty on success. The message itself for an expression that failed: `division by zero`, `not a base`. `usage`
for a bad option.

#### See also

Chapter 20.

#### Example

```session
0:/> calc 1/3 + 1/6
1/2
0:/> calc -b x 255
FF
0:/> calc -d 5 sqrt 2
1.4142
0:/> calc 'abs(3-4i)'
5
0:/> calc 1 / 0
calc: division by zero
```

## cat

A program: copies files to standard output, one after another.

#### Syntax

```text
cat [file ...]
```

#### Description

Each file is read and written to standard output, 512 bytes at a time, in the order given. Nothing is added
between them and nothing is changed: `cat` copies bytes, and is as good for a program or a picture as for text.
With no files it copies standard input.

A file that can't be read is reported, and `cat` goes on with the next.

Anything that can be read can be given: a device (`cat /dev/time`), or a directory, which reads as its files'
64-byte records.

#### Exit status

Empty if every file was copied. `1` if any could not be read. `write error` if standard output could not be
written: a full disk, or a pipe whose reader has gone.

#### Notes

`-` is not standard input here: `cat -` looks for a file named `-`.

#### See also

`more`, `head`, `tail`, `xd`, `cp`, `tee`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo one >a; echo two >b
% cat a nothere b; echo status $status
one
cat: nothere: not found
two
status 1
```

## clear

A program: clears the terminal.

#### Syntax

```text
clear [-x]
```

#### Arguments

`-x`
: Keep the scrollback.

#### Description

`clear` writes `ESC [H`, `ESC [2J` and, without `-x`, `ESC [3J` to standard output, as Unix's `clear` does: the
cursor goes to the top left, the screen is erased, and the window's scrollback and history are emptied (section
15.7). A terminal on the serial port gets the same bytes; one that doesn't know `ESC [3J` ignores it. The Vera X's
bitmap isn't the terminal's: `echo clear >/dev/vid/draw` clears that (section 18.4).

At HyForth's prompt, `lib video`'s word `clear` (the bitmap's) is found before the program, and in HyBASIC's
shell `clear` is BASIC's `CLEAR`: `% clear` runs the program at either.

#### Exit status

Empty on success. `usage` for an argument, or any option but `-x`.

#### See also

HyForth's `page`, hylang's `(cls)`, BASIC's `CLS`.

## cmp

A program: compares two files, byte by byte.

#### Syntax

```text
cmp file1 file2
```

#### Description

The two files are read together. If every byte is the same and they end together, `cmp` prints nothing. At the
first byte that differs, it prints the files' names and the byte's position, counted from 1, and stops. If one
file ends while they still agree, it says which.

#### Exit status

Empty if the files are the same. `1` if they differ, or if either can't be read. `usage` unless there are
exactly two names.

#### See also

`cp`, `xd`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo one >a; echo two >b; echo onetwo >ab
% cmp a a; echo status $status
status
% cmp a b; echo status $status
a b differ: byte 1
status 1
% cmp a ab
a ab differ: byte 4
```

## compress

A program: makes files smaller. The files go on working as they did. It also packs what passes through a pipe.

#### Syntax

```text
compress [-d] name ...
compress [-d] <in >out
```

#### Arguments

*name*
: A file or a directory.

`-d`
: Undo it: make each file or directory ordinary again, or unpack the input.

#### Description

**With names**, each file becomes a *compressed file*. It takes less room on its disk, and the system unpacks and packs it
as programs read and write it, so everything that used the file still can, and its length is still its real one.
A file that is compressed already is left alone.

For a directory, every file in it is compressed, and those in its subdirectories. The directory itself is marked, so any
file or directory made there later is compressed too. `compress -d` of the directory undoes both. A disk or a device
that is bound inside the directory is left out.

A file is copied to `compress.tmp`, beside it, and the copy then takes the file's name and mode. So the disk needs
room for both for a moment, and the file's time becomes the time it was done. If anything goes wrong, the file is
still there as it was.

Files can be compressed on a HydraFS disk that can be written: an SD card, `/ram` or `/sram`. `ls -l` shows a `z` by
one that is.

**With no names**, `compress` packs its standard input, and writes a *compressed stream* to its standard output.
`compress -d` turns the stream back into what went in. Input that comes slowly is gathered for 0.2 seconds at
most and then sent, so it can be used on a line where somebody is waiting at the other end. `compress -d` stops at the
stream's end mark, and reads nothing after it.

Prose comes out at some 70% of its size, and program source at a half or less.

#### Exit status

Empty on success, and when there was nothing to do. `1` if a name couldn't be done, or the input couldn't be read or
unpacked, which is reported; the other names are still done. `usage` for an unknown option. `write error` if the program
that was reading its output has ended.

#### Errors

| Message | Cause |
|---|---|
| `this disk can't have compressed files` | The name is on a device that has none, such as `/env` or `/pc` |
| `its folder's files are all compressed` | With `-d`: a file in a marked directory. Do the directory, or move the file out of it |
| `disk full` | There is no room for the copy |
| `busy` | A program has the file open, as HyBase has a database until it is closed |
| `compress.tmp: already exists` | There is a file of that name beside the one to be done, perhaps from a time when the power went off. Look at it, and rename or remove it |
| `not a compressed stream` | With `-d` and no names: the input doesn't start as a stream does |
| `a stream, in a file that's compressed too: cat file \| compress -d` | With `-d` and no names: the stream is kept in a compressed file. Type what the message says, with the file's name |
| `fd 1: out of memory` | Packing a stream: there is no shared RAM bank free for it |
| `the stream is damaged, or its end is missing` | With `-d` and no names: a part of the stream is wrong, or missing. What came before it has been written |

#### Notes

In a marked directory, a file is compressed when it is made. A plain file that is renamed within the directory, or
emptied and written again without being made again, stays as it was. A file that `mv` takes out to an unmarked directory
becomes plain.

A card's space is given out 4K at a time, so a file of 4K or less saves none on a card. On `/ram` the step is 1K. `df`
shows what was saved. `du` doesn't, because it goes by the files' lengths.

`bind -z` compresses by name: files made through the name it gives are compressed, and nothing is marked. Each language
can make a compressed file of its own too (the manual's section 16.8).

A HyBase database can be compressed while it is closed. It takes about half the room, and a change takes about six times as long
(the manual's section 29.13).

A card that has had a compressed file on it can't be read by a HydraOS from before there were any.

A compressed stream isn't a compressed file: a stream has to be unpacked with `compress -d` before anything can
use it. On the PC, `node hydra-os/pc/compress.js` packs and unpacks the same streams (the manual's Appendix H).
Neither is a `.gz` or a `.zip`, which `compress` can't unpack.

#### See also

`ls`, `df`, `tar`, `xmodem`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% cp /rom/doc/api.md api
% compress api; ls -l api
-zrw-rw-rw- fr    56643 2026-10-12 09:41 api
% cmp api /rom/doc/api.md && echo the same
the same
% mkdir box; compress box; echo hello >box/a; ls -l box
-zrw-rw-rw- fr        6 2026-10-12 09:41 a
% compress -d box/a; echo status $status
compress: box/a: its folder's files are all compressed
status 1
% compress <api >api.z; compress -d <api.z >api2; cmp api api2 && echo the same
the same
% echo hello | compress -d
compress: not a compressed stream
```

## cp

A program: copies files, and with `-r` directories.

#### Syntax

```text
cp [-riuv] from to
cp [-riuv] from ... dir
```

#### Arguments

`-r`
: Copy directories too: each one's whole tree.

`-i`
: Ask before replacing a file that is there: `replace NAME?` at the console. An answer that starts with `y` replaces it.
  Any other leaves it.

`-u`
: Copy a file only if there is none there, or this one is newer than the one there, or their lengths differ.

`-v`
: Print each file as it is copied: `a/x -> b/x`.

*from*
: A file to copy, or with `-r` a directory. There can be several if the last name is a directory.

*to*
: The copy's name. If it is an existing directory, the copy goes into it under *from*'s own name.

*dir*
: An existing directory. Each *from* is copied into it under its own name.

#### Description

Each *from* is handled in turn, and one that fails doesn't stop the rest.

A file is copied by opening it for reading, creating the destination, and reading and writing 512 bytes at a
time until a read returns nothing. Creating the destination empties a file that is already there. The copy is a
new file: it has its own date, the time of copying, and is not read-only even if the original is.

Before copying, `cp` compares the two files' device, disk and file identifier. If they are the same file, by
whatever two names, it refuses to copy it onto itself, which would otherwise empty it.

Anything that can be opened and read can be a *from*, a device included: `cp /dev/time now` copies what one read
of the clock gives.

Without `-r`, a *from* that is a directory is reported and skipped. With `-r`, the directory is made at the
destination (one already there is used as it is), and then everything in it is copied in the same way, down to
16 directories deep. A directory is not copied into itself, or into a directory inside it.

#### Exit status

Empty if every file was copied. `1` if any was not. `usage`, after a line saying how `cp` is used, if there are
fewer than two names or an unknown option.

#### Errors

Each is printed as `cp: name: reason`, where *name* is the file that could not be read or written.

| Reason | Cause |
|---|---|
| `not found` | *from* isn't there, or a directory in *to*'s path isn't |
| `is a directory` | *from* is a directory, and there's no `-r` |
| `not a directory` | Several *from*s, and the last name isn't a directory |
| `the same file` | *from* and *to* are one file |
| `read-only` | The destination's disk can't be written (`/rom`) |
| `name too long` | The destination's path would pass 127 characters |

Any other reason is the system's own error message for what failed (Appendix G): a full disk, for one.

#### Notes

If a read or a write fails part-way, the destination is left holding what was written up to then.

`cp` doesn't ask before it overwrites, except with `-i`.

`cp -ru work backup` keeps a second copy up to date: only what has changed is copied. It doesn't remove from the copy
what has gone from the original.

#### See also

`mv`, `rm`, `mkdir`, `cat`, `cmp`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo hello >a.txt
% cp a.txt b.txt; cat b.txt
hello
% mkdir d; cp a.txt b.txt d; ls d
a.txt  b.txt
% cp d e; echo $status
cp: d: is a directory
1
% cp -r d e; ls e
a.txt  b.txt
% cp a.txt a.txt
cp: a.txt: the same file
% cp a.txt /rom/x
cp: /rom/x: read-only
% cp a.txt; echo $status
usage: cp [-riuv] from to, or cp [-riuv] from ... dir
usage
```

## date

A program: prints the date and the time, or sets them.

#### Syntax

```text
date [-n]
date [YYYY-MM-DD] [hh:mm[:ss]]
date trim [N]
```

#### Arguments

`-n`
: Print the time as one number: the seconds since the start of 1 January 2000.

`YYYY-MM-DD`, `hh:mm`, `hh:mm:ss`
: Set the clock to this date, this time, or both. Every number has all its digits: `2026-03-05`, `09:05`. The hours are
  00 to 23.

`trim`
: Print the time chip's rate correction, or with a number after it, set it.

`N`
: The correction, from -127 to 127: about one part in a million a step, or 0.09 seconds a day. More than 0 makes the
  chip's clock run faster, less than 0 slower.

#### Description

Without `-n`, the date and time are printed as `yyyy-mm-dd hh:mm:ss`, which is what `/dev/time` reads as. The
clock is the system's; on a Hydra with no clock chip it starts at 2000-01-01 00:00:00 when the system does.

With a date, a time or both, the clock is set, and the time chip with it, and nothing is printed. What isn't given
stays as it was, but the seconds are 0 if the time is given without them. `date` writes the whole of it to `/dev/time`,
and `echo 2026-10-03 15:04:05 >/dev/time` does the same.

`date trim` works on the time chip itself, through `/dev/i2c`: its battery keeps the correction. Setting the time
leaves it as it is. With no time chip it's an error.

#### Exit status

Empty on success. `usage` for any other arguments. `1` for a date or a time that doesn't exist (`date 2027-02-29`),
which is `invalid argument` and leaves the clock as it was. Not empty if there's no time chip to trim.

#### See also

`sleep`; section 19.5.

## db

A program: the debugger.

#### Syntax

```text
db program [argument ...]
db -p task
```

#### Arguments

*program*
: A program to start under the debugger, stopped before its first instruction, with its arguments. A name with
  no `/` in it is looked for in `/bin` only (not along `$path`): `db hi` is `/bin/hi`, and a program of your own
  is named by its path, `db ./hi`.

`-p` *task*
: Attach to a task that is already running, by its number.

#### Description

`db` shows a program's registers and memory, runs it an instruction or a call at a time, and stops it at
breakpoints. Its own commands are typed at its `db>` prompt (Chapter 33).

#### Exit status

Empty when `db` is left with its `q`. `usage` with no arguments, or an option other than `-p` *task*. `not
started` if the program couldn't be started (`db: /bin/hi: not found`); `no task` if there is no task of that
number; `not stopped` if a running task couldn't be stopped.

#### See also

`as`, `dis`, `ps`; Chapter 33.

## df

A program: lists the disks, with their sizes and the space free.

#### Syntax

```text
df [name ...]
```

#### Arguments

*name*
: A file or a directory: only the disk that it is on is listed. All the disks if there are none.

#### Description

One line is printed for each disk the storage driver has started, under a heading: its name (the name it has
under `/sd`, or the letter of a built-in disk), its kind, the size of its file system, how much of that is
free, and its label. A disk that has no file system is listed with its own size.

A name that is on no disk, such as a device's file, is reported: `df: /dev: not on a disk`.

#### Exit status

Empty on success. `1` if a name isn't there, or is on no disk. `usage` for an option.

#### See also

`du`, `fsck`, `label`, `mkfs`; Chapter 16.

#### Example

```session
0:/> df
disk  kind   size        free        label
0     sdhc   16380 KB    12668 KB    HYDRA-16
x     rom    591 KB      11 KB       ROM
r     ram    255 KB      252 KB      RAM
s     sram   511 KB      510 KB      SRAM
```

## diff

A program: shows what is different in two files, or in two directories.

#### Syntax

```text
diff [-bqr] file1 file2
```

#### Arguments

*file1*, *file2*
: The files. If one of the two is a directory, the file in it with the other's name is meant.

| Option | Effect |
|---|---|
| `-b` | Count any run of spaces and tabs as one space, and none at the end of a line |
| `-q` | Only say that the files differ: *file1* *file2*` differ` |
| `-r` | Compare two directories, file by file, and all the directories in them |

#### Description

Nothing is printed if the files are the same. Otherwise each change that would make *file2* out of *file1* is printed:
a line with a letter in it, and then the lines themselves, *file1*'s with `<` before them and *file2*'s with `>`.

| First line | Meaning |
|---|---|
| `5,6c5` | Lines 5 and 6 of *file1* were changed, into line 5 of *file2* |
| `8a9,10` | After line 8 of *file1*, lines 9 and 10 of *file2* were added |
| `3d2` | Line 3 of *file1* was deleted; it would be after line 2 of *file2* |

`\ No newline at end of file` follows the last line of a file that doesn't end with a new line.

With `-r`, `diff `*a*` `*b* comes before the changes of each file that differs, and `Only in `*dir*`: `*name* is
printed for what is in only one of the two directories.

Files that aren't text, those with a byte of 0 in them, are only said to differ. `cmp` finds where.

#### Exit status

Empty if there is no difference. `differ` if there is one. `1` if a file couldn't be read. `too big` for a file with more than
16,384 lines from the first difference on. `usage` for bad arguments.

#### Notes

The changes shown are the fewest there can be, or nearly, for files that are much alike. When more than 4,096 lines, the
two files' together, are between the first difference and the last, they are shown as one change.

#### See also

`cmp`, `uniq`.

#### Example

<!-- session-shown
rc
cd /ram
---
echo one >a; echo two >>a; echo three >>a
sed 's/two/2/' a >b; echo four >>b
diff a b; echo status $status
-->

```text
% echo one >a; echo two >>a; echo three >>a
% sed 's/two/2/' a >b; echo four >>b
% diff a b; echo status $status
2c2
< two
---
> 2
3a4
> four
status differ
```

## dis

A program: the disassembler.

#### Syntax

```text
dis [-cnw] [-l labels] [-o addr] file
```

#### Arguments

*file*
: A program, as `as` makes one; a bank program, like most of those in `/rom/bin`, which is shown as it runs, at
  $8000 (section 32.6); or with `-o` a file of raw bytes. Any other file is refused, as `not a HYX2 RAM program
  nor a bank program`.

`-l` *labels*
: Use the names in a labels file (`as -l`'s) for the addresses they belong to.

`-n`
: Don't name the system calls and the call registers: show their addresses.

`-w`
: Wide: set the instructions out in the columns the system's own sources use.

`-c`
: Treat every byte as code. Without it, `dis` follows the program from its entry and takes what is never
  reached as data.

`-o` *addr*
: The file has no program header: it is bytes to be loaded at *addr*, given in hex.

#### Description

The program is written to standard output as assembly language that `as` accepts: `dis prog | as - copy` makes
a copy that is byte for byte the same (Chapter 32). That isn't so of a bank program, as most of those in `/bin` are:
`dis` shows it as it is at $8000, to be read and not assembled again (section 32.6).

#### Exit status

Empty on success. `1` if the file can't be read, and for bad arguments, after the usage line.

#### See also

`as`, `db`, `xd`; Chapter 32.

## du

A program: reports how much space files take.

#### Syntax

```text
du [-as] [name ...]
```

#### Arguments

*name*
: A file or a directory. The current directory if none is given.

`-a`
: Print a line for every file as well as for every directory.

`-s`
: Print only the total for each name.

#### Description

For each name, `du` adds up the lengths of everything in its tree, each file's length rounded up to a whole
kilobyte, and prints a line for each directory with the total of what is in and under it: the number of
kilobytes, a tab, and the path. The deepest directories come first and the name itself last. A name that is a
file gets its own line.

The figure is the files' lengths, not the space the file system gives them, which is in whole clusters and is
a little more.

#### Exit status

Empty on success. `1` if a name isn't there. `usage` for an unknown option.

#### See also

`df`, `ls`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo 12345 >s1; mkdir t; echo x >t/s2
% du -a s1 t
1       s1
1       t/s2
1       t
```

## echo

A program: prints its arguments.

#### Syntax

```text
echo [-n] [word ...]
```

#### Arguments

`-n`
: Don't end the line.

#### Description

The words are written to standard output with one space between each, and then a line end. The spaces are
`echo`'s: however many there were between the words on the command line, the shell has already made them
separate arguments. To keep spaces, quote them.

`-n` is the only option, and only as the first argument. Anything else that starts with `-` is a word and is
printed.

The whole line is written in one piece (up to 256 bytes at a time), so two programs writing lines to the same
place don't mix their lines' halves.

#### Exit status

Empty on success. `write error` if the output can't be written.

#### See also

`cat`; section 10.3.

#### Example

```session
0:/> echo a  b   c; echo -n x; echo y; echo -x z
a b c
xy
-x z
```
