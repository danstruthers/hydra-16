## native

A program: compiles native functions for hylang.

#### Syntax

```text
native [-c] [-o saved] file ...
```

#### Arguments

*file*
: A file of native functions, written in hylang (section 24.17). Several are compiled together, as one program.

`-c`
: Compile with the checks. Every index, byte and number is looked at as the program runs.

`-o` *saved*
: The file for the code. Without it, the first file's name with `.nat` in place of its ending.

#### Description

hylang's `native-load` does this by itself, and loads the code. Use the command to look for mistakes without running
anything, or to compile a program before it's needed.

The files can hold only `native`, `native-buffer`, `native-bank`, `native-export` and `(def {name} number)`. When
all is well, it says how many functions, buffers and 8K banks the program has.

It needs four free RAM banks, and one more for each bank of the program.

#### Exit status

Empty on success. `a mistake in it` if something in a file is refused. Its message starts with the file and the line.

#### See also

`hylang`; section 24.17; in the *Technical Reference*, the `native` library of Chapter 5, with every message.

#### Example

```session
0:/> native -o /ram/count.nat /sd/0/sample/hylang/count.hl
native: compiling /sd/0/sample/hylang/count.hl ...
/ram/count.nat: functions 4, buffers 3, banks 1
```

## new-window

A program: opens a window and runs a command in it.

#### Syntax

```text
new-window [-g] [command [argument ...]]
```

#### Arguments

*command*
: What to run in the window. With none, a shell: the one the system starts in each window.

`-g`
: Put the new window in a group of its own. Without it, the window joins the group of the window the command
  was typed in (Chapter 12).

#### Description

A new window is made and shown, and the command is started in it with the window as its standard input, output
and error. The command is run by a login shell (`rc -l -c`), so it has the default namespace and the profile's
settings, and `$window` in its environment is the new window's number. The window is on the console the command
was typed at, `$console`: `#c`, the serial port's, or `#k`, a Vera X's screen.

`new-window` does not wait: it ends as soon as the command has been started, and the prompt returns in the old
window. The new window closes by itself when the command ends.

The command has a note group of its own, so <kbd>CTRL</kbd>-<kbd>C</kbd> typed in one window doesn't reach the
programs of another.

#### See also

Chapter 12; section 15.5.

## ns

A program: shows a task's namespace.

#### Syntax

```text
ns [task]
```

#### Arguments

*task*
: A task's number. This shell's own task if it is left out.

#### Description

The namespace is printed as the `bind` and `mount` commands that would build it, in the order they were made
(section 11.8). It is read from the task's file in `/proc`. Arguments after the first are ignored.

A number from 0 to 15 that no task has is reported as the file that isn't there: `ns: #p/9/ns: not found`.

#### Exit status

Empty on success. `1` for a task that isn't there. `usage` for an option, or for an argument that isn't a number
from 0 to 15.

#### See also

`bind`, `mount`, `newns`; Chapter 11.

#### Example

```session
0:/> ns | head -3
bind '#/' /
bind '#/dev' /dev
bind -a '#c' /dev
```

## play

A program: plays a song, or a line of music.

#### Syntax

```text
play [-l] song ...
play song n
play -o score.mml song.zsm
play [-lx] -m channel mml ...
play [-lx] -c channel note ...
```

#### Arguments

*song*
: A ZSM file, a score in MML (a name ending `.mml`), or on a Vera X a WAV file. Several are played one after another. One that
  can't be played is reported, and the rest go on.

*n*
: Play the song's repeating part this many more times.

`-l`
: Play again and again, until <kbd>CTRL</kbd>-<kbd>C</kbd>. With several songs, the whole list is repeated.

`-o`
: Don't play: turn the MML score into a ZSM file.

`-m` *channel*
: Play the words that follow as one line of MML on that channel.

`-c` *channel*
: Play the notes that follow as a chord: one on each channel from *channel* on.

`-x`
: Read the MML in the Commander X16's dialect.

#### Description

`play` reads the music and sends the sound driver its notes at the times they fall due, and ends when the song
does. It is the program HyBASIC's `PLAY` statement runs. Chapter 17 describes the sound channels and MML.

#### Exit status

Empty when the song has been played. `1` if the file can't be read. Otherwise the message's own words: `not a song`,
`no sound`, `channels busy`, or what is wrong with the music (`channel 0: what is h`). `usage` for bad arguments.

#### See also

Chapter 17.

## ps

A program: lists the tasks.

#### Syntax

```text
ps [-a]
```

#### Arguments

`-a`
: Show each program's arguments after its name.

#### Description

One line is printed for each task in use, under a heading:

| Column | Meaning |
|---|---|
| `task` | The task's number, 0 to 15 |
| `state` | `ready` to run; `wait`ing for something, such as a child to end; `sleep`ing; waiting for an `event`; in a `call` to a driver, waiting for its answer; `blocked`, waiting to call a driver that is busy; `new`, being set up; `idle`, a driver with nothing asked of it; or `stopped`, by the debugger or its `/proc` file, whatever it was doing |
| `parent` | The task that started it; `-` for those the kernel started |
| `cpu` | The processor time it has had, in seconds to a tenth |
| `group` | Its note group: the tasks a <kbd>CTRL</kbd>-<kbd>C</kbd> reaches together |
| `name` | The program it is running |

Task 0 is the kernel. The drivers are the tasks at the top of the range, and the programs a user starts are
given the lowest free numbers. `ps` typed at a prompt runs in the shell's own task (chapter 2's introduction),
so it isn't in its own list; in a pipeline it is.

An option other than `-a` prints the usage line, `usage: ps [-a]`. Other arguments are ignored.

#### Exit status

Empty. `usage` for an option other than `-a`.

#### See also

`top`, `kill`, `slay`, `ns`; section 19.8.

## pwd

A program: prints the current directory.

#### Syntax

```text
pwd
```

#### Description

The current directory's full path is written to standard output, with a line end. Arguments are ignored.

A program's current directory is its own, copied from the program that started it; `pwd` shows the one it was
started with, which is the shell's.

#### Exit status

Empty.

#### See also

`cd`, `ls`.

## rc

A program: the shell.

#### Syntax

```text
rc [-l] [-i] [file [argument ...]]
rc [-l] -c commands
rc -C commands
```

#### Arguments

*file*
: A script: a file of commands to run. The arguments after it are the script's, `$1`, `$2` and so on, with the
  file's name as `$0`.

`-c` *commands*
: Run the commands in this one argument, then end.

`-C` *commands*
: The same, for a shell that hands its command lines to rc, as HyForth, hylang and HyBASIC do. If a `cd` in them
  worked, rc writes its directory to file descriptor 3 as it ends, and the shell goes there.

`-l`
: A login shell: build the default namespace and run the profile, `/rom/lib/profile`, before anything else.

`-i`
: Interactive, as rc is when it reads standard input. With a file it prints no prompt; what changes is that
  <kbd>CTRL</kbd>-<kbd>C</kbd> ends only the command that is running, and the file goes on with the next one.

#### Description

With no file and no `-c`, rc reads commands from standard input, printing its prompt before each (from a pipe or a file
too). It ends at the end of its input (<kbd>CTRL</kbd>-<kbd>D</kbd> at the keyboard) or at `exit`.

rc's language is described in Chapter 10, and its own commands at the end of this chapter.

#### Exit status

The status of the last command it ran, or the status given to `exit`. `1` if the file can't be read.

#### See also

`forth`, `hylang`, `basic`; Chapter 10.

#### Example

```session
0:/> rc -c 'echo one; exit 3'
one
```

## reboot

A program: starts the Hydra again.

#### Syntax

```text
reboot
```

#### Description

`reboot: the system starts again` is printed, and the system starts again, as it does when the reset button is pressed. It
doesn't ask first. Every task ends where it is, at both consoles: what a program hasn't written to its file is lost, and
`/ram` and `/sram` start empty. What's been written to a disk is there already.

It uses the system call `REBOOT` (Chapter 3), which quiets the serial chip and the timer. Only the reset button resets
the chips themselves.

#### Exit status

None: the shell that ran it has gone. `usage` if there's an argument.

#### See also

`hwtest`; section 6.6.

## rm

A program: removes files and directories.

#### Syntax

```text
rm [-rf] name ...
```

#### Arguments

`-r`
: Remove a directory and everything in it, to any depth.

`-f`
: Say nothing about what can't be removed, and don't count it a failure.

#### Description

Each name is removed. A directory is removed only if it is empty, unless `-r` is given, in which case what is
in it is removed first, from the bottom up.

There is no question first and nothing can be brought back.

`-r` keeps to the disk it starts on. A disk's own directory (`/ram`, `/sram`, `/sd/0`) or a directory that something
is mounted or bound on is not removed, and nor is anything in it, whether it is named or found on the way. So
`rm -r *` in `/` doesn't empty the disks. To empty one, name what is in it: `rm -r /sd/0/*`.

A file that is open, in any task, is not removed: the system refuses.

#### Exit status

Empty on success. `1` if anything could not be removed and `-f` was not given, or if `-r` met another disk or a mount
point. `usage` for an unknown option.

#### Errors

Each is printed as `rm: name: reason`.

| Reason | Cause |
|---|---|
| `another disk, or a mount point: not removed` | `-r` keeps to its own tree. Said with `-f` too |
| `invalid argument` | `-r` of `.` or `..` |
| `not found` | There is no such name |
| `directory not empty` | A directory with something in it, and no `-r` |
| `read-only` | The file's disk can't be written |
| `busy` | The file is open |

#### See also

`rmdir`, `mv`, `cp`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% mkdir d; echo x >d/f
% rm d; echo status $status
rm: d: directory not empty
status 1
% rm -r d; rm nothere; rm -f nothere; echo status $status
rm: nothere: not found
status
```

## rmdir

A program: removes empty directories.

#### Syntax

```text
rmdir dir ...
```

#### Description

Each directory is removed, if it has nothing in it. Unlike `rm`, it will not remove a file, which makes it the
safe way to say "this should be an empty directory".

#### Exit status

Empty on success. `1` if any could not be removed: `directory not empty`, `not a directory`, `not found`.

#### See also

`rm`, `mkdir`.

## scom

A script: plays the song that comes with HydraOS.

#### Syntax

```text
scom [-l | n]
```

#### Arguments

*n*
: Play the song's repeating part this many more times.

`-l`
: Play it again and again, until <kbd>CTRL</kbd>-<kbd>C</kbd>.

#### Description

`scom` is an rc script (`cat /bin/scom` shows it), which runs `play` on the ROM's song, `/rom/songs/scom.zsm`: the
first tune the Hydra ever played. With no argument it plays the song once. The script is two commands long, and an
example of a script that is run by its name (section 10.13).

#### Exit status

`play`'s.

#### See also

`play`, `rc`; Chapter 17.

## sed

A program: edits text as it goes past, by a script.

#### Syntax

```text
sed [-in] script [file ...]
sed [-in] [-e script] [-f file] ... [file ...]
```

#### Arguments

*script*
: What to do to each line: commands, with a `;` or a new line between them.

*file*
: The files to read, one after another. Standard input if there are none, or for `-`.

| Option | Effect |
|---|---|
| `-n` | Don't write each line at the end of the script: only what a command writes |
| `-i` | In place: change the files themselves, and print nothing |
| `-e` | The next argument is a script, or a piece of one: several are put together, as lines |
| `-f` | The next argument is a file with a script, or a piece of one, in it |

#### Description

Each line is read in turn, the script's commands are done to it, and what has become of it is written to standard
output. The files themselves aren't changed.

With `-i`, what would have been written takes the file's place. Each file is edited on its own: its lines are counted from 1, and
`$` is its last line. With `q`, the lines after it are gone from the file: `sed -i 5q file` keeps only the first five. While it works,
`sed` keeps the new text in `sed.tmp`, in the file's own directory (`sed.tm2` if the file is itself called `sed.tmp`). The new text
then takes the file's place in one step, so if the power fails, the file is the old one or the new one, whole. A directory, or a file on a read-only disk, is reported and left as
it was.

A command can have an address before it, which says which lines it is for. Without one it is for every line.

| Address | Lines |
|---|---|
| *N* | Line *N*. The files' lines are counted as one long file's (with `-i`, each file's are its own) |
| `$` | The last line |
| `/`*pattern*`/` | Those that match the pattern, which is one of `grep`'s |
| *a*`,`*b* | From a line that is *a* to the next one that is *b* |
| *address*`!` | All the other lines |

The commands:

| Command | What it does |
|---|---|
| `s/`*pattern*`/`*text*`/`*flags* | Puts *text* in place of what matches. In *text*, `&` is what matched, `\1` to `\9` are what the pattern's groups matched, and `\n` is a new line. Any character can be used in place of the `/` |
| `d` | Drops the line, and goes on with the next one |
| `p` | Writes the line now |
| `q` | Writes the line, and ends |
| `y/`*abc*`/`*xyz*`/` | Changes each character *a* to *x*, *b* to *y* and *c* to *z* |
| `=` | Writes the line's number |
| `a` *text* | Writes *text* after the line |
| `i` *text* | Writes *text* before the line |
| `c` *text* | Writes *text* instead of the line, or of all the lines from *a* to *b* |
| `n` | Writes the line, and goes on with the next one from here in the script |
| `N` | Adds the next line to this one, with a new line between them |
| `P`, `D` | Writes the first line of several; drops it, and starts the script again |
| `h`, `H` | Keeps the line aside; adds it to what is kept |
| `g`, `G` | Puts what is kept in the line's place; adds it to the line |
| `x` | Exchanges the line and what is kept |
| `{` *commands* `}` | Several commands for one address |
| `:`*name* | A place in the script |
| `b` *name* | Goes on from there, or from the script's end without a name |
| `t` *name* | The same, if an `s` has changed the line since it was read, or since the last `t` |
| `#` | The rest of the line is a remark |

The *flags* of `s`: `g` for every match in the line and not only the first, a number for that match, `p` to write the
line if there was one, and `i` to treat capitals and small letters as the same.

A pattern with nothing in it, `//`, is the one that was used last. The *text* of `a`, `i` and `c` goes on to the end
of the line, and any `;` is part of it.

The shell reads the command line first, so a script with any of rc's own characters in it goes in quotes.

#### Exit status

Empty on success. `1` if a file couldn't be read. `bad script`, after a message saying what is wrong. `usage` for bad
arguments.

#### Notes

A line, or several that `N` or `G` have put together, can have 2,047 characters. A longer line is taken in pieces.
A script can have 64 commands and 2,046 characters.

#### See also

`grep`, `ed`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo one apple >a; echo two pears >>a; echo three plums >>a
% sed 's/([a-z]+) ([a-z]+)/\2: \1/' a
apple: one
pears: two
plums: three
% sed -n '/pears/,$p' a
two pears
three plums
% sed '2d;s/e/E/g' a
onE applE
thrEE plums
```

## seq

A program: writes numbers in order.

#### Syntax

```text
seq [-w] [first [step]] last
```

#### Arguments

*first*, *last*
: The first number and the last. *first* is 1 if it is not given.

*step*
: How far apart they are: 1 if it is not given. With a step below 0, they count down.

`-w`
: Make them all as wide as the widest, with zeros in front.

#### Description

The numbers are written one to a line. It is for loops in a script: `` for(i in `{seq 5}) ... ``. They are whole numbers,
from -2,147,483,648 to 2,147,483,647. If *last* can't be reached from *first*, nothing is written.

#### Exit status

Empty on success. `usage` for bad arguments, or for something that isn't a number.

#### Notes

After an option, a *first* below 0 needs a `--` before it: `seq -w -- -5 5`.

#### See also

`test`, `calc`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% for(i in `{seq -w 8 10}) echo take $i
take 08
take 09
take 10
```

## setup

A program: a menu of the Hydra's settings, kept on the SD card.

#### Syntax

```text
setup
setup name value
setup -l
```

#### Arguments

*name*, *value*
: One setting, and what to make it. It is changed, and kept, with no menu.

`-l`
: List the settings there are, one to a line.

| Name | Values, the usual one first |
|---|---|
| `time` | A date, a time or both: `2026-10-12 09:41` |
| `shell` | `forth`, `basic`, `hylang`, `rc` |
| `size` | `80x60`, `80x30`, `40x30` |
| `colours` | `grey`, `green`, `amber`, `white`, `blue` |
| `font` | `latin`, `pc` |
| `output` | `vga`, `ntsc`, `rgb` |
| `volume` | 0 to 200; usually 100 |
| `speed` | `9600`, `19200`, `115200`, `300`, `600`, `1200`, `2400`, `4800` |
| `bar` | `top`, `bottom`, `off` |

#### Description

In the menu, the up and down arrows choose a setting, and left and right change it at once (`k`, `j`, `h` and `l` do
the same). Return on the first line lets the time be typed. `s` keeps the settings and ends; `q` puts back all but the
clock and ends.

At the serial terminal the speed is only chosen by the arrows, and at the screen the output. Return tries it, and unless `y` is
pressed within 30 seconds the old one comes back. `setup speed` and `setup output` change it without asking.

What differs from the usual is kept in `/sd/0/lib/settings`, a script that `init` runs with rc at each start, after the
boot script. Lines `setup` didn't write are left alone. The shell is in `/sd/0/lib/shell`, and is used by the next one
that starts. With an `S` held down at the serial terminal through the reset, at 9600 baud, the settings aren't run.

With no Vera X, `size`, `colours`, `font` and `output` aren't there. With no card, nothing is kept past the reset.

#### Exit status

Empty on success. `1`, after a message, if a value is no good or it couldn't be set or kept. `usage` for a name that
isn't a setting's, and for the menu without a console.

#### See also

`date`; sections 9.4, 15.6 and 18.3.

#### Example

<!-- session
rc
-->

```session
% setup size 40x30
% setup size huge
setup: size: not a value: huge
  one of: 80x60 80x30 40x30
% cat /sd/0/lib/settings
# The Hydra's settings: setup writes this, and init runs it at each boot.
echo mode 40x30 >[2]/dev/null >'#v/ctl'
```

## slay

A program: ends tasks, by the name of the program they are running.

#### Syntax

```text
slay [-i] name ...
```

#### Arguments

*name*
: A program's name, as `ps` shows it.

`-i`
: Interrupt the tasks instead of ending them.

#### Description

Every task running a program of that name is sent the kill note, or with `-i` the interrupt note, as `kill`
sends them. `slay` never ends itself.

#### Exit status

Empty if each name matched a task. `1` if a name matched none: `no such task`. `usage` with no name.

#### See also

`kill`, `ps`.

#### Example

<!-- session
rc
-->

```session
% sleep 30 &
% slay sleep; echo status $status
status
% slay sleep
slay: sleep: no such task
```

## sleep

A program: waits.

#### Syntax

```text
sleep seconds
```

#### Arguments

*seconds*
: How long, in seconds. It can have a part after a point, down to a hundredth: `0.5`, `.25`.

#### Description

`sleep` does nothing for that long, and ends. It uses no processor time while it waits.
<kbd>CTRL</kbd>-<kbd>C</kbd> ends it sooner.

#### Exit status

Empty when the time is up. `usage` if the argument is missing or is not a number.

#### See also

`time`, `date`.

## sort

A program: sorts lines.

#### Syntax

```text
sort [-bfnru] [-k N[,M]] [-t C] [-o out] [file ...]
```

#### Arguments

| Option | Effect |
|---|---|
| `-b` | Ignore spaces and tabs at the start of each line when comparing |
| `-f` | Fold: treat capitals and small letters as the same |
| `-n` | Compare the numbers that the lines start with, not their text |
| `-r` | Reverse the order |
| `-u` | Unique: print one of each set of lines that compare equal, the first |
| `-k` *N*[`,`*M*] | Key: compare from field *N* to the line's end, or from field *N* to field *M*. The first field is 1 |
| `-t` *C* | The fields are separated by the character *C*. Without it, by spaces and tabs, however many |
| `-o` *out* | Write to the file *out*, which can be one of those being sorted |

#### Description

All the lines of all the files (or of standard input) are read into RAM banks, sorted, and written to standard
output. The order is that of the bytes' values, so every capital comes before every small letter, and digits
before both, unless `-f` is given.

With `-n`, lines are in the order of the whole numbers they start with, so 9 comes before 10, where plain
sorting puts `10` first. The number is an integer, perhaps with spaces before it and a sign; its digits stop
at anything else, a decimal point too, so `2.5` counts as 2. A line that doesn't start with a number counts as
0. Lines whose numbers are the same are put in the order of their bytes, so 2.15 comes before 2.5, but -2.1 comes
before -2.5 too.

With `-k`, only the fields named are compared, by `-n` and `-f` if they are given. Lines whose fields are the same are put in the order
of the whole lines.

#### Exit status

Empty on success. `1` if a file can't be read; the others are still sorted. `too big` if the lines don't fit in
memory (`sort: too big: out of memory`), and then nothing is printed. `write error` if the output can't be written.
`usage` for an unknown option.

#### Notes

It can hold about 5,300 lines, and as much text as the task's RAM banks have room for: 128K for each RAM module, up to
512K. A line longer than 254 characters is sorted in pieces.

#### See also

`uniq`, `grep`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo 10 >n; echo 9 >>n; echo -5 >>n; echo 2.5 >>n
% sort n | tail -2; sort -n n | tail -2
2.5
9
9
10
% echo ann:9 >s; echo bob:12 >>s; echo cat:7 >>s
% sort -t : -nk 2 s
cat:7
ann:9
bob:12
```

## start

A program: starts a driver of the paged ROM.

#### Syntax

```text
start driver [argument ...]
```

#### Arguments

*driver*
: The driver's name, as `mods` lists it. Its kind there is `driver`, or `boot` for one that the kernel starts itself.

*argument*
: Arguments for the driver. `cons` takes one: `serial` (the serial port's console, `#c`; also what it is with none) or
  `screen` (a Vera X's, `#k`).

#### Description

The driver is started in the highest free task, with no parent and a note group of its own, and `start` waits until it
is ready: its device names can be used at once. They appear in `/dev` when a namespace is next built (a new shell's),
or by a `bind`.

The boot script, `/lib/boot`, starts the system's drivers this way (section 9.4). A card's `/lib/boot` is run in
place of the ROM disk's.

#### Exit status

Empty when the driver has started. `1` otherwise, after a message that ends with the reason:

| Message | Cause |
|---|---|
| `not found` | There is no module of that name in the paged ROM |
| `not a driver` | The module is a program or a library |
| `no such device` | The driver's hardware isn't there: `vid`, or `cons screen`, with no Vera X |
| `already exists`, `busy` | The driver is running already |
| `invalid argument` | An argument the driver doesn't know |

`usage` with no arguments.

#### See also

`mods`; section 9.4.

#### Example

```session
0:/> start snd
start: snd: already exists
0:/> start cons screen
start: cons: already exists
0:/> start rc
start: rc: not a driver
```

## sum

A program: works out files' checksums, and checks files against them.

#### Syntax

```text
sum [file ...]
sum -c [list ...]
```

#### Arguments

*file*
: The files. Standard input if there are none.

`-c`
: Read a list that `sum` made, and look at each file in it again.

#### Description

A line is printed for each file: its checksum, its length in bytes, and its name. The checksum is a CRC-32, in eight hex
digits. It is the same number that `.zip` files hold and the PC's tools for them show, so a file can be compared with its
copy on a PC. The chance that two different files of the same length have the same one is about one in four thousand million.

With `-c`, each file in the list is reported: `name: ok`, `name: differs`, or why it can't be read. The names are looked up from
the current directory, as they were when the list was made.

#### Exit status

Empty on success. `1` if a file can't be read, or with `-c` unless all of them are `ok`. `usage` for an unknown option.

#### See also

`cmp`, `diff`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo one >a; echo two >b; sum a b
f817a89f         4 a
96170874         4 b
% sum a b >list; echo three >>b
% sum -c list; echo status $status
a: ok
b: differs
status 1
```

## surf

A program: shows the grid's pages on the Vera X's screen, with their pictures and the mouse.

#### Syntax

```text
surf [surf]
```

#### Arguments

*surf*
: The page, as for `textsurf`.

#### Description

It does what `textsurf` does, with its keys and its two files, and more:

| | What it does |
|---|---|
| The mouse's left button | Follows, presses, ticks or starts typing in what is under the pointer: in a block that can be pressed and has an edge or a paper, anywhere in it |
| The mouse's wheel | Moves through the page |
| `m` | Changes between 80 columns by 60 lines and 40 by 30 |

A page's pictures are shown on it: with 80 columns, those of 2 or 4 colours; with 40, those up to 320
dots wide. `img` in Chapter 6 of this book says what becomes of the others.
A `.bmx` file can be gone to as a page can, and is shown alone, until a key is
pressed.

#### Exit status

Empty, or `1` with one of these messages:

| Message | Cause |
|---|---|
| `surf: there's no Vera X: textsurf shows the grid on any terminal` | |
| `surf: this isn't the Vera X's screen: run it there, or textsurf here` | It was started from another console |

`usage` for more than one argument.

#### Notes

There is no `-`: `textsurf` is the one for scripts. A handler for `:mouse` in `surfer.hl` hears of what the mouse does.

#### See also

`textsurf`, `play`; Chapter 6 of this book; section 28.7.

#### Example

```text
surf /ram/flag.idml
```

## tail

A program: prints the last lines of a file.

#### Syntax

```text
tail [-N | +N | -n N | -n +N] [-f] [file]
```

#### Arguments

`-`*N*, `-n` *N*
: How many lines: a number. 10 if it is not given.

`+`*N*, `-n +`*N*
: From line *N* to the end. `tail +2` leaves out the first line.

`-f`
: Follow: then wait, and print what is added to the file, until <kbd>CTRL</kbd>-<kbd>C</kbd>. The file is looked at twice a second.

*file*
: One file. Standard input if it is left out.

#### Description

The file's last *N* lines are written to standard output, or all of it if it has fewer.

The file is read through to its end into 16K of memory; when that is full, the older half of it is let go to
make room. So at the end between the last 8K and the last 16K of the file is kept, and the lines are found there.
What `tail -`*N* prints can therefore be no more than that, however many lines are asked for: for a long file, count
on the last 8K. `+`*N* has no such limit.

#### Exit status

Empty on success. `1` if the file can't be read. `usage` for more than one file, or an option that isn't a
number.

#### See also

`head`, `more`.

## tar

A program: puts files and directories into one file, and takes them out.

#### Syntax

```text
tar c[v][f file] name ...
tar x[v][f file] [name ...]
tar t[v][f file] [name ...]
```

#### Arguments

*name*
: What to put in: files, or directories with all that is in them. With `x` and `t`, only these files, and what is in these
  directories. Everything if there are none.

| Letter | Effect |
|---|---|
| `c` | Make a tar file |
| `x` | Take the files out of one, into the current directory |
| `t` | List what is in one |
| `f` | The next argument is the tar file. Without it, or if it is `-`, standard output for `c` and standard input for the others |
| `v` | Print each name as it is done. With `t`, print each file's length, date and time too |

A `-` in front of the letters makes no difference.

#### Description

One file is easier to send and to keep than many. A tar file made here can be opened on any PC, and `tar` reads those
that a PC's own `tar` makes: `xmodem` and `/pc` need to carry only the one file (section 11.7).

The directories that files are taken out into are made if they aren't there. A file that is already there is replaced. A `/`
at the start of a name is left off, both ways, so everything comes out in the current directory. A name with `..` in
it isn't taken out.

#### Exit status

Empty on success. `1` if anything couldn't be done, each reported as `tar: `*name*`: `*why*. `usage` for bad arguments.

#### Errors

| Message | Cause |
|---|---|
| `not a tar file` | |
| `ends too soon` | The last part of it is missing |
| `not a file or a directory` | A link, or something else that the Hydra has none of. It is left out |
| `not in the current directory` | There is a `..` in the name |

#### Notes

A PC may compress a tar file (`.tar.gz`, `.tgz`). `tar` doesn't read those: use a plain `.tar`.

The date and time of each file are kept in the tar file, but a file that is taken out gets the current ones. PCs keep them in
universal time, so `tar tv` shows a PC's files some hours early or late.

#### See also

`cp`, `xmodem`, `fat`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% mkdir club; echo tea >club/drinks; echo cake >club/food
% tar cf club.tar club; tar tf club.tar
club/
club/drinks
club/food
% rm -r club; tar xvf club.tar club/food; cat club/food
club/food
cake
```

## tee

A program: copies its input to files as well as to its output.

#### Syntax

```text
tee [-a] [file ...]
```

#### Arguments

`-a`
: Add to the end of each file. Without it, each file is made, or emptied if it exists.

#### Description

Standard input is copied to standard output and, at the same time, to each file. It is for the middle of a
pipe, to keep a copy of what is passing: `ls -l | tee listing | wc -l`.

A file that can't be opened or written is reported, and `tee` goes on with the others and with its output.

#### Exit status

Empty on success. `1` if any file could not be written.

#### See also

`cat`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo x | tee t1 /rom/no; echo status $status; cat t1
tee: /rom/no: read-only
x
status 1
x
```

## test

A program: finds out whether something is so, for a script.

#### Syntax

```text
test expression
```

#### Arguments

| Expression | True if |
|---|---|
| `-e` *name* | There is a file or directory called *name* |
| `-f` *name* | It is there, and isn't a directory |
| `-d` *name* | It is a directory |
| `-s` *name* | It is there, and has something in it |
| `-w` *name* | It is there, and can be written |
| *word*, `-n` *word* | The word isn't empty |
| `-z` *word* | The word is empty, or there is none |
| *a* `=` *b*, *a* `!=` *b* | The two words are the same; aren't the same |
| *a* `-eq` *b*, *a* `-ne` *b* | The two numbers are equal; aren't equal |
| *a* `-lt` *b*, *a* `-le` *b* | *a* is less than *b*; less or equal |
| *a* `-gt` *b*, *a* `-ge` *b* | *a* is greater than *b*; greater or equal |
| *a* `-nt` *b*, *a* `-ot` *b* | File *a* was changed later than file *b*; earlier |
| `!` *e* | *e* isn't true |
| *e1* `-a` *e2*, *e1* `-o` *e2* | Both are true; at least one is |
| `(` *e* `)` | *e*, before what is around it |

#### Description

`test` prints nothing. Its status is the answer, so it goes where rc wants a condition: `if(test -f notes) cat notes`,
or `while(test $n -lt 10) ...`.

Each part of the expression is a word of its own, with spaces around it. rc has uses of its own for `(` and `)`, which
therefore need quotes: `'('`. So does an `=` right after a word that could be a variable's name: `test $a '=' b` is always
safe. Numbers are whole, from -2,147,483,648 to 2,147,483,647.

rc leaves an empty word out of a program's arguments. So when `x` is empty, `test -z $x` is only `test -z`, which is
true; any other question about nothing is false, and `test $x = y` makes no sense. rc's own `~ $x y` (section 10.9)
works then too. It is also quicker, and compares with a pattern.

#### Exit status

Empty if it is so. `false` if it isn't. `bad number`, after a message, for a number that isn't one. `usage` for an
expression that makes no sense.

#### See also

`seq`; `if` and `~` in section 10.9 of the manual.

#### Example

<!-- session
rc
cd /ram
-->

```session
% if(test -d /rom -a ! -e /nothing) echo yes
yes
% test 7 -gt 10; echo $status
false
```

## textsurf

A program: shows the grid's pages on any terminal, or as plain text for a script.

#### Syntax

```text
textsurf [surf]
textsurf [surf] - [file]
```

#### Arguments

*surf*
: The page: `grid!host/path`; `file!/path` or a path that starts with `/`, for one of the Hydra's own files; or
  `host/path`, which is on the grid. A name without a `/` in front is always a host's: `/ram/club.idml` is the file, and
  `club.idml` isn't. Without *surf*, `textsurf` asks for it.

`-`
: Print the pages on standard output, as text without colours, 76 columns wide, and take commands in place of keys.

*file*
: Where the commands are. Standard input if it is left out; `/dev/null` for no commands, to print a page and end.

#### Description

A page is a file in IDML (Chapter 6 of this book). A file of text is shown too, and so is a directory: its
`index.idml`, or a list of its files. A directory's path with `/.` after it is always the list: `grid!host/.`. The list
has each file's name, a link to it, its size and its date, and a link `../` to the files of the directory above. A
directory's link in it leads to its files too.

A file that is none of these is not shown. A BMX picture's size is said.

`file!` pages come from the Hydra's own files. The grid's come through the PC, as files under `/grid`, which needs the
PC tool or the emulator's `--grid` (Appendix H).

The page fills the screen, with its SURF and title in the top row and the keys in the bottom one:

| Key | What it does |
|---|---|
| Up, Down, Page Up, Page Down, Home, End | Moves through the page. The space bar is Page Down |
| <kbd>TAB</kbd> or Right; Left | Chooses the next thing that can be acted on; the last one |
| <kbd>RETURN</kbd> | Follows, presses or ticks it, or starts typing in it. Then <kbd>RETURN</kbd> again ends the typing, <kbd>TAB</kbd> goes on to the next, and <kbd>ESC</kbd> puts back what was there |
| Digits, <kbd>RETURN</kbd> | Acts on the thing with that number. A text after the number is put in it |
| `n` | Shows the numbers, or hides them |
| `b` | Back to the page before, up to 64 pages |
| `r` | Fetches the page again |
| `u` | Up: shows the files of the directory the page is in; from those, the files of the one above |
| `g` | Goes to a SURF. Here a name is beside the page shown, as in a link |
| `s` | Keeps a copy of a file: of one that couldn't be shown, if that has just been said; else of what the chosen link leads to; else of the page. It asks for the copy's name, with the file's own filled in, and asks again before it writes over a file |
| `/` | Finds a text. With none, the same one again |
| `t` | Shows the page as it was sent, or as a page again |
| `l` | Leaves out the page's own looks, or puts them back |
| <kbd>CTRL</kbd>-<kbd>L</kbd> | Draws the screen again |
| <kbd>CTRL</kbd>-<kbd>C</kbd> | Stops waiting for a page, or stops the page's code; with neither, ends the program |
| `?` | Shows the keys |
| `q` | Ends the program |

With `-`, the page is printed, and then each line of commands with a `> ` before it and what it changed. After each
thing that can be acted on there is its number in brackets:

| Command | What it does |
|---|---|
| *N* | Follows, presses or ticks thing *N* |
| *N* *text* | Puts *text* in input *N* |
| `g` *surf* | As the key |
| `s` *file* | Keeps a copy in *file*: of the file that couldn't be shown just before, or of the page. It never writes over a file |
| `s` *N* *file* | Keeps a copy of what thing *N* leads to |
| `b`, `r`, `u`, `t`, `l`, `q` | As the keys |

The program ends after the last line. A line it doesn't know gets a line that starts with `? ` and lists them.

Two files of the reader's own are used if they are there: `/sram/grid/looks.idml`, whose looks are laid over every
page's, and `/sram/grid/surfer.hl`, a program (the last part of Chapter 6 of this book).

#### Exit status

Empty, also when a page couldn't be shown: with `-`, look for a line that starts with `* `. `1` if *file* can't be
read. `usage` for other arguments.

#### Errors

What goes wrong with a page is in the bottom row, or, with `-`, in a line after `* `. `link`, `form`, `look` and `alert`
in Chapter 6 of this book have those of their own. The others:

| Message | Cause |
|---|---|
| `Stopped` | <kbd>CTRL</kbd>-<kbd>C</kbd>, while waiting |
| `This is the first page` | `b`, with no page to go back to |
| `This is the top: there's nothing above it` | `u`, in the files of the host's first directory |
| `Not found: ` *text* | `/` found nothing |
| *surf*`: it isn't a text, and can't be shown; s keeps a copy` | |
| *surf*`: a picture, ` *W* ` by ` *H*`, which surf shows; s keeps a copy` | |
| `Kept: ` *file*`, ` *N* ` bytes` | After `s` |
| `It isn't a link` | `s`, with a button or an input chosen |
| `A form's answer can't be kept` | `s`, on a page that answered a form |
| *file*`: already exists` | `s` *file*, in a script |
| `There's no` *N* `on the page` | |
| `/sram/grid/looks.idml isn't IDML` | It has a mistake, and isn't used |
| `The page's looks are off`, `on` | After `l` |
| `The page's code has been stopped` | By <kbd>CTRL</kbd>-<kbd>C</kbd>; or, with `Out of time` or `Out of memory` before it, for that |
| `The page's code doesn't keep up, and has been stopped` | 8K of events were waiting for it |
| `The page's code has ended: hylang stopped` | |
| `The page's code can't run` | There was no free task or no memory for it |

#### Notes

A page is fetched whole before it is shown. What was typed in it is gone once it is left.

A whole SURF, `grid!` or `file!` and all, is at most 117 characters. A longer one is said to be too long.

#### See also

`surf`, `edit`; Chapter 6 of this book.

#### Example

<!-- session-script
cd /ram
echo '~h1{Tea}~p{How to ~link(surf: make.idml){make it}.}' >tea.idml
echo 'Boil the water first.' >make.txt
echo g make.txt >cmds
echo b >>cmds
textsurf /ram/tea.idml - cmds
-->

```session
0:/> cd /ram
/ram> echo '~h1{Tea}~p{How to ~link(surf: make.idml){make it}.}' >tea.idml
/ram> echo 'Boil the water first.' >make.txt
/ram> echo g make.txt >cmds
/ram> echo b >>cmds
/ram> textsurf /ram/tea.idml - cmds

file!/ram/tea.idml

Tea
===

How to make it[1].


> g make.txt

file!/ram/make.txt  (b: back)

Boil the water first.



> b

file!/ram/tea.idml

Tea
===

How to make it[1].

```

## time

A program: runs a command, and says how long it took.

#### Syntax

```text
time command [argument ...]
```

#### Description

The command is run, and when it ends the time it took is printed on standard error, in seconds and hundredths. The time to load the
program is part of it.

The command is a program, or a script of rc's. The shell's own commands aren't: `time cd` says `cd: not found`. To time one of
those, a pipeline, or several commands, give them to rc: `time rc -c 'ls /rom | wc -l'`.

#### Exit status

The command's own.

#### See also

`sleep`, `top`.

#### Example

<!-- session
rc
-->

```session
% time sleep 0.5
0.54 s
```

## top

A program: shows which tasks are using the processor.

#### Syntax

```text
top
```

#### Description

Once a second, `top` clears the screen and lists the tasks, each with its number, its state, its name, and the
share of the processor it took in that second, as a percentage. It goes on until <kbd>CTRL</kbd>-<kbd>C</kbd>.

The kernel's share, task 0's, includes the time when nothing needed the processor.

#### See also

`ps`.

## touch

A program: makes empty files, or marks files as just changed.

#### Syntax

```text
touch name ...
```

#### Description

A name that doesn't exist is made, as an empty file. A name that does exist has its time of last change set to
now, and nothing else about it altered.

#### Exit status

Empty on success. `1` if any could not be made or changed.

#### See also

`ls`, `date`.

## tr

A program: changes characters, or leaves them out.

#### Syntax

```text
tr [-cds] set1 [set2]
```

#### Arguments

*set1*, *set2*
: Sets of characters.

| Option | Effect |
|---|---|
| `-c` | *set1* is all the characters that are not in it |
| `-d` | Leave out the characters in *set1* |
| `-s` | Of a run of the same character of the last set given, keep one. This is done after the rest |

#### Description

Standard input is copied to standard output. Each character that is in *set1* becomes the one at the same place in *set2*. If *set2* is
shorter, its last character stands for all the places after it.

A set is the characters in it, in their order. Some have a meaning:

| In a set | Means |
|---|---|
| `a-z` | All the characters from a to z |
| `\n`, `\t`, `\r` | A new line, a tab, a carriage return |
| `\-`, and `\` before a `\` | A `-`, and a `\` |
| `\`*NNN* | The character with that number, in octal |
| `[:upper:]`, `[:lower:]`, `[:alpha:]` | The capitals, the small letters, both |
| `[:digit:]`, `[:alnum:]` | The digits, the letters and digits |
| `[:space:]`, `[:punct:]` | Spaces, tabs and new lines; the signs |

The shell reads the command line first, so a set with any of rc's own characters in it goes in quotes.

#### Exit status

Empty on success. `bad set`, after a message. `usage` for bad arguments.

#### Errors

| Message | Cause |
|---|---|
| `a range the wrong way round` | `z-a` |
| `no such kind of character` | A name in `[: :]` that isn't one of those above |
| `too long a set` | More characters than there are |
| `an empty set` | Nothing in it |

#### See also

`sed`.

#### Example

<!-- session
rc
-->

```session
% echo Hello, Hydra | tr a-z A-Z
HELLO, HYDRA
% echo Hello, Hydra | tr -d aeiou
Hll, Hydr
% echo 'one   two  three' | tr -s ' ' '\n'
one
two
three
```

## uniq

A program: removes repeated lines that are next to each other.

#### Syntax

```text
uniq [-cdu] [file]
```

#### Arguments

`-c`
: Put before each line the number of times it came in a row.

`-d`
: Print only the lines that came more than once in a row, once each.

`-u`
: Print only the lines that came once.

#### Description

The file, or standard input, is copied to standard output with each run of identical lines shown once. Only
lines that follow one another are compared: the same line appearing again later, after a different one, is
printed again. To remove every repeat, sort first: `sort file | uniq`.

A line is compared as its first 255 bytes; a longer line is treated as more than one.

#### Exit status

Empty on success. `1` if the file can't be read. `usage` for more than one file or an unknown option.

#### See also

`sort`, `wc`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo a >u; echo a >>u; echo b >>u; echo a >>u
% uniq -c u
      2 a
      1 b
      1 a
```

## walk

A program: lists every file under a directory, however deep.

#### Syntax

```text
walk [-df] [name ...]
```

#### Arguments

*name*
: A directory. The current one if there is none. A file is listed as itself.

`-d`
: List only directories.

`-f`
: List only what isn't a directory.

#### Description

Each path is a line: a directory first, and then what is in it. The paths start with *name*, so they can be given to
other programs. With `grep` it finds files, and with `xargs` it does something to them.

#### Exit status

Empty on success. `1` if a name isn't there or a directory couldn't be read.

#### See also

`ls`, `du`, `xargs`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% walk /rom/lib/edit /rom/lib/font
/rom/lib/edit/help
/rom/lib/font/cp437
/rom/lib/font/iso8859-15
% walk -f /rom | grep '\.zsm$'
/rom/songs/scom.zsm
```

## wc

A program: counts lines, words and bytes.

#### Syntax

```text
wc [-lwc] [file ...]
```

#### Arguments

`-l`, `-w`, `-c`
: Print only the lines, the words, or the bytes. They can be combined, and the counts always come in that
  order, whatever order the letters are in.

#### Description

For each file, or for standard input, `wc` prints its number of lines, of words and of bytes, each in a column
seven characters wide, and then the file's name. With more than one file, a line of totals follows.

A line is counted at each line end, so a last line with no line end is not counted. A word is a run of
anything but spaces, tabs and line ends.

#### Exit status

Empty on success. `1` if a file can't be read. `usage` for an unknown option.

#### See also

`grep`, `sort`, `uniq`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo one two three >a; echo -n 'no newline' >c
% wc a c
      1       3      14 a
      0       2      10 c
      1       5      24 total
% wc -l <a
      1
```

## xargs

A program: gives the lines of its input to a command, as arguments.

#### Syntax

```text
xargs [-n N] command [argument ...]
```

#### Arguments

*command*, *argument*
: A program, and its first arguments. The lines come after them. An argument that is only `{}` is where they go instead;
  it needs quotes, `'{}'`.

`-n` *N*
: Give the command at most *N* lines at a time.

#### Description

A command can take some 5,000 characters of arguments, or 4,096 in a pipeline, and `rm *.txt` in a very full directory can
be more. `xargs` runs the command as often as it takes, with up to 1,024 characters of the lines each time:
`ls | grep '\.txt$' | xargs rm`.

Each line is one argument, its spaces included. Empty lines are left out. If there are no lines, the command isn't run.

The command is a program, not one of the shell's own. Its standard input is empty, since the lines are what `xargs` reads.

#### Exit status

Empty if every run of the command succeeded. Otherwise the status of the last one that didn't. `1` for a line too long to be an
argument, or for a command that couldn't be run. `usage` for bad arguments.

#### Notes

A command that fails doesn't stop the others.

#### See also

`walk`, `grep`; `for` in section 10.9 of the manual.

#### Example

<!-- session
rc
cd /ram
-->

```session
% seq 6 | xargs -n 4 echo take
take 1 2 3 4
take 5 6
% echo one >a.txt; echo two >b.txt; mkdir old
% ls | grep '\.txt$' | xargs cp '{}' old; ls old
a.txt  b.txt
```

## xd

A program: shows a file's bytes in hexadecimal.

#### Syntax

```text
xd [file ...]
```

#### Description

Each file, or standard input, is printed 16 bytes to a line: the offset of the line's first byte, in hex; the
bytes, each as two hex digits; and the same bytes as text, with a `.` for any that isn't a printable character.
Each file's offsets start again at 0.

#### Exit status

Empty on success. `1` if a file can't be read.

#### See also

`cat`, `cmp`, `dis`.

#### Example

```session
0:/> echo hello | xd
0000000  68 65 6c 6c 6f 0a                                hello.
```

## xmodem

A program: sends or receives a file over the serial port, by the XMODEM protocol.

#### Syntax

```text
xmodem -r file
xmodem -s [-k] file
```

#### Arguments

`-r` *file*
: Receive: the terminal program at the other end sends, and what arrives is written to *file*.

`-s` *file*
: Send *file* to the terminal program.

`-k`
: Send in blocks of 1K, with a CRC. Without it, in blocks of 128 bytes.

#### Description

XMODEM is the simplest of the file transfer protocols that terminal programs offer, and any of them can be the
other end. Start `xmodem` on the Hydra, then start the transfer in the terminal program within a minute.

While the transfer runs, the serial line carries nothing else: the console holds back the screen's output
until it is over, and keys are not acted on.

Receiving, `xmodem` asks first for a CRC and, if the sender doesn't answer to that, for a plain checksum; it
takes blocks of 128 bytes or of 1K as they are sent. Each block is acknowledged if it arrived whole and asked
for again if it didn't. XMODEM pads the last block; the padding bytes are not written to the file.

When it has finished it prints the file's name and its length.

#### Exit status

Empty when the file has been transferred. A transfer that failed is reported as `xmodem: file: why`, and the
status is the *why* itself: `too many errors` (a block failed ten times), `cancelled` (the other end, or
<kbd>CTRL</kbd>-<kbd>C</kbd> before the first block), `no answer` (nothing for a minute), `out of step` (a block
came that was neither the next one nor the last one again). `1` if the file can't be read or written. `usage` for
bad arguments.

#### Notes

`/pc` (section 11.9) is a far easier way to move files to and from a PC that runs the Hydra's own PC tool.
`xmodem` is for when there is only an ordinary terminal program.

#### See also

Sections 11.9 and 16.7.

## The system's own programs

One program is started by the system itself, and is not meant to be typed.

`init`
: The first program, and the first program of every window. The kernel starts it as the system comes up; again
  for each window the user opens (<kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>C</kbd>), with the window's number as its
  argument (and 16 added for a window of a Vera X's screen); and again whenever the shell of a console's first
  window ends. It puts its standard input, output and error on
  its window's console, builds its namespace, and then becomes the shell: it runs the shell in its own task, in
  its own place, as `exec` does, so that no task is left behind only to wait for the shell. The shell is the one
  `/lib/shell` names (`/bin/forth -l` in the ROM's), or `rc -l` with no such file. The first time, as the system
  starts, it also starts the RAM disks, runs the boot script `/lib/boot`, which starts the drivers that the kernel
  hasn't, sets the windows up from `/lib/windows`, runs the settings `setup` has kept in `/sd/0/lib/settings`, lists the tasks and runs `hello` (section 9.4). With a Vera X and
  its keyboard controller, the shell it becomes is the screen's; the serial port's waits for <kbd>RETURN</kbd>.

Because no task waits for a shell, a task whose parent has ended is simply let go by the kernel when it ends
itself: there is nothing for it to be handed to.

The keyboard and mouse of a Vera X card, the pins and the I²C bus are all served by `kdev`, the kernel's own
device driver, and are not programs or tasks of their own.

## The shell's own commands

These are built into rc, but for `bind`, `mount`, `unmount` and `newns`. Each changes something about the shell itself,
its directory, its variables or its namespace, which a program in another task could not do. The four are programs that rc
runs in its own task, so that the namespace they change is the shell's; in a pipeline or in the background they have a
task of their own, and change only that one's.

A built-in command's failure sets `$status` to the reason, and prints it as `rc: command: reason` (the four programs'
as `command: reason`).

**rc's own errors.** When rc can't run a command line, it prints `rc: reason`, and the reason is `$status`. The rest of
what it was reading is dropped: the line at the prompt, or the whole of a script, which ends.

| Reason | Cause |
|---|---|
| `syntax error` | The line isn't in rc's language |
| `bad $` | A `$` with no name after it |
| `eof in quotes` | The text ended inside `'...'` |
| `null list` | A word joined with `^` to an empty list |
| `mismatched lists` | Two lists of different lengths joined with `^` |
| `bad subscript` | In `$x(n)`, something that isn't a number |
| `bad [ pattern` | A `[` that isn't quoted, with no `]` |
| `bad redirection` | The file after `>` or `<` isn't one word, or its name is too long |
| `too many fds` | More redirections at once than rc has room for |
| `word too long` | A word of more than 254 characters |
| `empty argument` | An empty word, such as `''`, given to a program: only a function or a built-in can have one. The command isn't run, and what follows it is |
| `write error` | Something written to the file after `>` or `>>` was lost. The message says why, and what follows the command is run |
| `args too long` | A program in a task of its own (in a pipeline or the background, or one written in C, such as `grep`) given arguments longer than 4,096 bytes in all, counting one more for each, and one at the end. `hylang`'s most is 176 |
| `command too long` | One command, with all in its `{ }`, longer than 2,048 characters |
| `too deep` | Functions, `.` and `eval` more than 8 deep in one another |
| `out of memory` | rc's variables, functions and lists have filled its memory, or a command run at the prompt was given more arguments than there's room for (about 5,000 characters) |

### . (dot)

```text
. file [argument ...]
```

Reads *file* and runs its commands in this shell, as if they had been typed. Unlike running the file as a
script, which starts another rc, anything the commands set stays set here: variables, functions, the current
directory. Inside the file, `$1`, `$2` and `$*` are the arguments given.

Status: that of the file's last command; `not found` if there is no such file.

### bind

```text
bind [-a | -b] [-cz] new old
```

Makes the directory or file *new* appear at the name *old* in this shell's namespace (Chapter 11). With no
option *new* replaces what was at *old*; `-a` adds it after what is there, making a union directory, and `-b`
before. `-c` lets files be created in it through the union.

With `-z`, a file made or emptied by a name under *old* is compressed, by programs that know nothing of it (see
`compress`). What is sent to a device bound this way is packed as it goes: `bind -z /dev/ser /dev/zser`. A plain file that has
something in it can't be read or added to by the new name (`invalid argument`), only by its own. A later `bind` of a name
under *old* is compressed too. `ns` shows the `-z`.

Each of the two paths can be at most 63 characters long; a
path that goes through *old* can still have 127.

Status: `not found` if *new* doesn't exist; `name too long`. *old* needn't exist: it can be used from then on, though the
directory it is in doesn't list it.

### builtin

```text
builtin command [argument ...]
```

Runs *command* as rc's built-in of that name, or as a program, passing over any function of the same name. It
is how a function that wraps a command calls the real one: `` fn cd { builtin cd $*; echo now in `{pwd} } ``.

### cd

```text
cd [dir]
```

Makes *dir* the shell's current directory. With no *dir*, it goes to the directory named by `$home`, or to `/`
if `$home` isn't set. As the system starts, `$home` is `/sd/0`, or `/ram` with no SD card, and the shell starts there. Every program the shell starts afterwards begins there.

Status: `not found`; `not a directory`.

### eval

```text
eval [word ...]
```

Joins its words with spaces and runs the result as a command line. The line is read again from scratch, so
variables and quoting in the words are interpreted a second time: `eval echo '$'$v` prints the value of the
variable whose name is in `v`. With no words it does nothing.

### exec

```text
exec command [argument ...]
```

Runs *command* in place of the shell. The shell does not start another task and wait: its own task becomes the
program, with the same task number, files and environment, and there is no shell left to return to. Whatever
started the shell sees the program's status as the shell's.

### exit

```text
exit [status ...]
```

Ends the shell. The words given are its exit status; with none, the status is that of the last command.

### mount

```text
mount [-a | -b] [-cz] '#x' old [spec]
```

Attaches a driver's files, named by its device letter, at *old* in this shell's namespace. *spec* chooses among
what the driver has: which disk, for the file system's driver. The options are `bind`'s. The device name is
quoted because `#` starts a comment in rc.

Status: `no such device` if there is no such driver; `name too long`. As with `bind`, *old* needn't exist.

### newns

```text
newns
```

Throws away this shell's namespace and builds the default one again, from `/rom/lib/namespace` and then the card's
`/sd/0/lib/namespace`, if it has one, as a login shell does when it starts.
It undoes every `bind`, `mount` and `unmount` the shell has made.

The default namespace gives a task its own area of the RAM disk as `/ram`, named for the task's number. A
shell that the system started, the first shell of a window, has that area as its `/ram` already, and `newns`
leaves the files in it alone. A shell started from another shell shares its parent's `/ram` until it says
`newns`: from then on it has a `/ram` of its own, which starts empty (anything a task that had the same number
before it left there is cleared away), and the parent's files are untouched, though no longer at this
shell's `/ram`.

### shift

```text
shift [n]
```

Drops the first *n* words of `$*`, the arguments of the script or function it is used in, so that `$2` becomes
`$1`. *n* is 1 if it is left out. Shifting by more than there are leaves none.

### speed

```text
speed
speed fast|slow [command [arg ...]]
```

The shell's own speed: `fast`, 7.16 MHz, or `slow`, 3.58 MHz, slow mode. With nothing after it, prints it. With `fast`
or `slow`, sets it, for the shell and what it starts from then on. With a command too (a program, a function or a
built-in), runs that command at that speed and then puts the shell's back, also after Ctrl-C; the status is the
command's. The other tasks' speeds don't change.

Any other word prints `rc: speed: invalid argument`, and the status is `invalid argument`.

### unmount

```text
unmount [new] old
```

Takes away what was bound or mounted at *old*. With *new*, only that one member of a union directory is taken
out, and the others stay.

Status: `not found` if nothing is bound there.

### wait

```text
wait [task]
```

Waits for a background command to end. With a task's number, such as `$apid`, it waits for that one; with
none, for all of them. A number that is not one of the shell's own children is not an error: there is nothing
to wait for.

### whatis

```text
whatis name ...
```

Says what each name means to the shell, in a form that could be typed back in: a variable as its assignment, a
function as its definition, a built-in as `builtin name`, and a program as the full path it would be run from.
A name that means nothing prints nothing.
