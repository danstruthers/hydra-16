# Chapter 13. Commands from A to Z

This chapter is a guide to every program on the Hydra, in alphabetical order, followed by the shell's built-in
commands. Each entry shows how to type the command, what its options mean, and an example of it at work.

> **IN THIS CHAPTER:** This is a chapter for looking things up: every program and every shell command, with its
> options and an example. **You need:** Chapter 8. Don't read it through. Dip into it. Chapter 2 of the *Technical
> Reference* has each command again, with every error it can give.

**How to read the usage lines.** Each entry starts with a line like this one:

```text
ls [-ld] [name ...]
```

Words in `this type` are typed as they are. Words in *italics*, like *name*, stand for something you choose. Square
brackets, `[ ]`, mark something you can leave out, and `...` means "as many as you like". So `ls`, `ls /rom`,
`ls -l /rom /ram` and `ls -ld /rom` are all ways to use `ls`. Options can be joined, so `-ld` is the same as `-l -d`.

You don't need to remember a usage line. A program usually prints its own if it needs arguments and you give it none,
or if you give it an option it doesn't take. Try `cp`, or `ls -z`.

**When things go wrong.** A program that can't do what you asked says why, with its own name first. It also ends
with a **status** that isn't success, so that a shell can tell (section 10.9):

```session
/> ls /nothing
ls: /nothing: not found
```

Most of the examples use a few small files. To make them, type:

```session
/> echo apple >/ram/fruits
/> echo cherry >>/ram/fruits
/> echo banana >>/ram/fruits
/> echo apple >>/ram/fruits
```

## as: the assembler

```text
as [-bl] file.s|- [out|-]
```

Turns a program written in 65C02 **assembly language** into a program the Hydra can run. A `-` in place of a file's
name means standard input, or standard output, for a pipe. Chapter 31 is all about it.

## bankrun: try a program's child

```text
bankrun [-n N] child [argument ...]
```

Some programs keep pieces of themselves in files of their own, called **children** or **bank programs**, whose names
end `.bp`. They're made in C, on a PC. A program loads a child into a RAM bank only when it needs it. `bankrun`
loads a child and calls it, with the arguments after it, so you can try the child by itself. Its status is the
number the child gives back. With `-n` it calls the child *N* times, and then says how long that took in ticks, two
hundred to a second.

`/rom/lib/bank/hello.bp` is a child to try. It prints its arguments, and gives back the number of them:

```session
/> bankrun /rom/lib/bank/hello.bp Sam
hello from a bank program (/rom/lib/bank/hello.bp) Sam
```

## basename: a path's last part

```text
basename name [ending]
basename -d name
```

Prints the last part of a path, and takes *ending* off the end of it if you give one. It only looks at the name, so
there doesn't have to be a file.

| Option | What it does |
|---|---|
| `-d` | Print the directory part instead |

```session
/> basename /ram/songs/tune.mml
tune.mml
/> basename /ram/songs/tune.mml .mml
tune
/> basename -d /ram/songs/tune.mml
/ram/songs
```

It's handy in a script, between `` `{ `` and `}`, to make one file's name from another's (section 10.8).

## basic: HyBASIC

```text
basic [-l] [file [argument ...]]
```

Starts HyBASIC, the Hydra's BASIC. Given a file, it runs it, and gives the program the arguments after it.
Chapters 25 and 26, and Appendix C, are all about it.

## calc: the calculator

```text
calc [-b base] [-d digits] [expression ...]
```

Works out an **expression**, exactly, and prints the answer. The expression is the rest of the line. With none,
`calc` works out each line you type, until <kbd>CTRL</kbd>-<kbd>D</kbd>.

| Option | What it does |
|---|---|
| `-b` *base* | Print the answer in another base: `x` for hex, `b` binary, `o` octal, and more (Chapter 20) |
| `-d` *digits* | How many digits to work out for answers that never end, like square roots. It's 12 unless you say. |

`calc` knows the Hydra's whole number system, which Chapter 20 explains. Fractions stay exact, whole numbers can
have hundreds of digits, numbers can be written in any base, and the functions take complex numbers too. It has:

* the operators `+` `-` `*` `/`, `%` (the remainder after dividing whole numbers), `^` (a power), and parentheses;
* the functions `sqrt` `exp` `log` `sin` `cos` `tan` `atan` `abs` `floor` `round` `truncate` `fib` `numerator`
  `denominator` `re` `im` `rational` `random`, and, with two numbers in parentheses, `gcd` `pow` `complex` `fixed`;
* the constants `pi`, `e` and `i`.

```session
/> calc 2/3 + 0.5
7/6
/> calc 1/3 + 1/6
1/2
/> calc sqrt 2
1.41421356237
/> calc -d 30 pi
3.14159265358979323846264338328
/> calc '2^100'
1267650600228229401496703205376
/> calc 17 % 5
2
/> calc -b x 255
FF
/> calc '#xFF + #b101'
260
/> calc 'gcd(12, 18)'
6
/> calc 'abs(3-4i)'
5
/> calc 1/0
calc: division by zero
```

> **NOTE:** Characters that mean something to the shell, like `^`, `(`, `)` and `#`, must be inside quotes, as in
> `calc '2^100'`.

## cat: show files

```text
cat [file ...]
```

Copies each file to the standard output, one after another. Its name is short for "con**cat**enate", which means
join together. With no file, it copies its standard input.

<!-- session
echo apple >/ram/fruits
echo cherry >>/ram/fruits
echo banana >>/ram/fruits
echo apple >>/ram/fruits
-->

```session
/> cat /rom/lib/shell
/bin/forth -l
/> cat /ram/fruits
apple
cherry
banana
apple
```

## clear: clear the screen

```text
clear [-x]
```

Clears the screen and puts the cursor at the top left, as Forth's `page`, hylang's `(cls)` and BASIC's `CLS` do. It
empties the window's scrollback too (section 12.5), so there's nothing left to look back at; `-x` keeps it.

At HyForth's prompt, once you've typed `lib video`, `clear` is the Forth word that clears the Vera X's picture
(section 22.7). Type `% clear` to run this program instead (section 10.1). In HyBASIC's shell, `clear` is BASIC's own
`CLEAR`, and `% clear` works there too.

## cmp: compare two files

```text
cmp file1 file2
```

Compares two files, byte by byte. If they're the same, it says nothing, and ends with success. If not, it says
where the first difference is.

```session
/> echo hello >/ram/a
/> echo help >/ram/b
/> cmp /ram/a /ram/b
/ram/a /ram/b differ: byte 4
/> cmp /ram/a /ram/a
```

The first byte of a file is byte 1, so byte 4 is the fourth letter: `l` in one file, `p` in the other.

## compress: make files smaller

```text
compress [-d] name ...
compress [-d] <in >out
```

**Compresses** each file: it's kept in fewer bytes, by saying things that repeat only once. The file still works just as
it did. Programs read it and write it as usual, because HydraOS unpacks and packs it on the way. `ls -l` shows a `z` by
it. Section 16.8 says more.

| Option | What it does |
|---|---|
| `-d` | Undo it: make the file ordinary again |

```session
/> cp /rom/doc/api.md /ram/api
/> compress /ram/api
/> ls -l /ram/api
-zrw-rw-rw- fr    56461 2026-10-12 09:41 /ram/api
```

If the name is a directory, `compress` does everything in it. It also marks the directory, so any file you make there later
is compressed too.

With no names, `compress` works on its standard input, and writes a smaller version to its standard output. That's for a file
that has to go down a slow line, such as the one to your PC. What comes out isn't readable until it has been through
`compress -d`:

<!-- session
cp /rom/doc/api.md /ram/api
-->

```session
/> compress </ram/api >/ram/api.z
/> wc -c /ram/api /ram/api.z
  56461 /ram/api
  33357 /ram/api.z
  89818 total
/> compress -d </ram/api.z >/ram/back
/> cmp /ram/api /ram/back && echo the same
the same
```

To send a big file to your PC, type `compress <big.txt >/pc/big.z`. Then unpack it on the PC with
`compress.js` (Appendix H). Text and programs' source get much smaller. Something that's compressed already, like a
`.zip` file or most pictures from the web, doesn't.

## cp: copy files

```text
cp [-r] from to
cp [-r] from ... dir
```

Copies the file *from* to a new file *to*. If the last name is a directory, it copies each file into it, keeping
their names. A file that's already at *to* is replaced.

| Option | What it does |
|---|---|
| `-r` | Copy whole directories too, with everything in them |

```session
/> cp /rom/lib/shell /ram/shell
/> cp -r /rom/lib/forth /ram/forth
/> ls /ram
bin/
lib/
shell
forth/
```

## date: the date and time

```text
date [-n]
date trim [N]
```

Shows the date and time. With `-n`, it shows the time as the number of seconds since the start of January 1, 2000.

```session
/> date
2026-10-12 09:41:21
/> date -n
845113281
```

To set the clock, write the date and time to `/dev/time`, in the same form:

```text
/> echo 2026-10-12 09:41:00 >/dev/time
```

This sets the time chip's clock too (section 5.5), and the Hydra remembers the time when it's switched off. `cat
/dev/rtc` says how the time chip is: `running`, `stopped` (its clock needs setting), or `none`, if there isn't one.

No crystal is perfect, so after a week the time chip may be a few seconds out. `date trim` followed by a number
corrects its speed, and the chip remembers the number. Each step is about a tenth of a second a day: more than 0
makes a slow clock faster, and less than 0 makes a fast one slower, from -127 to 127. If your clock loses one second
a day, type `date trim 12`; if it gains one, `date trim -12`. `date trim` alone shows the number it has now.

## db: the debugger

```text
db [-p task | program [arg ...]]
```

Runs a program one instruction at a time, so you can watch what it does. Chapter 33 is all about it.

## df: free disk space

```text
df
```

Lists the disks that have started, with each one's kind, size, free space and label:

```session
/> df
disk  kind   size        free        label
0     sdhc   16380 KB    12988 KB    HYDRA-16
x     rom    719 KB      15 KB       ROM
r     ram    255 KB      252 KB      RAM
s     sram   511 KB      510 KB      SRAM
```

The kinds are `sdhc` and `sdsc` (big and small SD cards), `rom` (the ROM disk), `ram` and `sram` (the RAM
disks).

## diff: what's different

```text
diff [-bqr] file1 file2
```

Shows what's different in two text files, line by line. It prints nothing if they're the same.

| Option | What it does |
|---|---|
| `-b` | Ignore how many spaces there are |
| `-q` | Only say whether the files differ |
| `-r` | Compare two directories, with everything in them |

<!-- session-shown
echo apple >/ram/fruits
echo cherry >>/ram/fruits
echo banana >>/ram/fruits
echo apple >>/ram/fruits
---
sed 's/cherry/plum/' /ram/fruits >/ram/mine
echo pear >>/ram/mine
diff /ram/fruits /ram/mine
-->

```text
/> sed 's/cherry/plum/' /ram/fruits >/ram/mine
/> echo pear >>/ram/mine
/> diff /ram/fruits /ram/mine
2c2
< cherry
---
> plum
4a5
> pear
```

Lines that start with `<` are in the first file only, and lines that start with `>` in the second only. The line above
them says where: `2c2` means that line 2 was **c**hanged and is still line 2, and `4a5` that a line was **a**dded after
line 4, as line 5. A `d` is for lines that were **d**eleted. It's a good way to see what you changed in a program, if
you kept a copy of the one that worked.

## dis: the disassembler

```text
dis [-cnw] [-l labels] [-o addr] file
```

Turns a program back into assembly language, so you can read it. Chapter 32 is all about it.

## du: disk usage

```text
du [-a] [name ...]
```

Shows how many kilobytes each directory takes, with everything in it, deepest first. With no name, it looks at
the current directory.

| Option | What it does |
|---|---|
| `-a` | A line for each file too |

```session
/> du /rom/lib
54      /rom/lib/as
7       /rom/lib/bank
5       /rom/lib/basic
2       /rom/lib/edit
4       /rom/lib/font
123     /rom/lib/forth
118     /rom/lib/hylang
46      /rom/lib/man
2       /rom/lib/surf
1       /rom/lib/textsurf
370     /rom/lib
```

## echo: print words

```text
echo [-n] [word ...]
```

Prints its words, with a space between each, and a new line at the end.

| Option | What it does |
|---|---|
| `-n` | No new line at the end |

```session
/> echo Hello there
Hello there
```

`echo` is most useful for writing small files, and for writing commands to the control files of devices, as in
`echo b115200 >/dev/serctl`.

## ed: the line editor

```text
ed [file]
```

`ed` is a **line editor**. You change a file by typing commands, and each command works on some of the file's lines,
chosen by their numbers. It's simpler than a screen editor, and it works on any terminal, even a printing one. Its
prompt is `*`. You type the lines you add after an `a`, `i` or `c` command, and end them with a line holding just a
`.`.

| Command | What it does |
|---|---|
| `p` [*a*[,*b*]] | Print lines *a* to *b*, with their numbers. `p` alone prints all of them. |
| `a` [*n*] | Add lines after line *n*. `a` alone adds them after the last. |
| `i` [*n*] | Insert lines before line *n*. `i` alone inserts them before the first. |
| `c` *a*[,*b*] | Change lines *a* to *b*. They go, and the lines you type take their place. |
| `d` *a*[,*b*] | Delete lines *a* to *b* |
| `w` [*file*] | Write the text to the file. Given another file, write to that one, which then becomes the file. |
| `q` | Quit. If you haven't written your changes, it asks you to type `q` again. |
| `Q` | Quit at once, without writing |
| `h` | Help |

A line number can be `$`, which means the last line. When something goes wrong, `ed` prints a `?` and why.

```session *
/> ed /ram/poem
/ram/poem: new file
*a
» Roses are red,
» Violets are blue,
» The Hydra has sixteen tasks,
» And so could you.
» .
*p
   1 Roses are red,
   2 Violets are blue,
   3 The Hydra has sixteen tasks,
   4 And so could you.
*c 4
» Each one waiting for you.
» .
*p 3,4
   3 The Hydra has sixteen tasks,
   4 Each one waiting for you.
*w
/ram/poem: 88 bytes
*q
```

## edit: the screen editor

```text
edit [[+n] file ...]
```

`edit` is a **screen editor**. It shows a screenful of the file. You move around it with the arrow keys and type
where the cursor is, as in a word processor. It works like the `nano` editor found on many other systems. `+`*n*
before a file's name starts that file at line *n*.

<figure>
<img src="figures/cmd-edit2.svg" alt="The editor, with three lines of a story typed, and its keys listed at the bottom">
<figcaption>Figure 13-1. The screen editor.</figcaption>
</figure>

The top line shows the file's name, and where the cursor is. A `*` after the name means the file has changes you
haven't saved. The two lines at the bottom list the most useful keys. `^` means <kbd>CTRL</kbd>, so `^O` is
<kbd>CTRL</kbd>-<kbd>O</kbd>. `M-` means <kbd>ESC</kbd> and then the key, so `M-U` is <kbd>ESC</kbd> then
<kbd>U</kbd>. If your terminal sends <kbd>ALT</kbd>, you can hold it with the key instead. <kbd>CTRL</kbd>-<kbd>G</kbd>
shows all the keys:

| Keys | What they do |
|---|---|
| <kbd>CTRL</kbd>-<kbd>G</kbd> | Show all the keys |
| <kbd>CTRL</kbd>-<kbd>O</kbd> | Save, asking for the file's name. <kbd>CTRL</kbd>-<kbd>S</kbd> saves without asking. |
| <kbd>CTRL</kbd>-<kbd>R</kbd> | Open another file, up to six at once. `M-,` and `M-.` go between them. |
| <kbd>CTRL</kbd>-<kbd>X</kbd> | Close the file. If it's the last one, `edit` ends. |
| <kbd>CTRL</kbd>-<kbd>W</kbd> | Find some text. `M-W` finds it again, and `M-Q` finds it backwards. |
| `M-R` | Replace some text with other text, asking each time: yes, no, or all |
| `M-G` | Go to a line. `$` is the last. |
| <kbd>CTRL</kbd>-<kbd>K</kbd> | Cut the line, or the marked block. Press it again to cut the next line too. |
| `M-A` | Mark the start of a block |
| `M-6` | Copy the line, or the marked block |
| <kbd>CTRL</kbd>-<kbd>U</kbd> | Paste what was cut or copied, in any of the files |
| `M-U`, `M-E` | Undo, and redo |
| The arrows, <kbd>HOME</kbd>, <kbd>END</kbd>, <kbd>PAGE UP</kbd>, <kbd>PAGE DOWN</kbd> | Move. <kbd>CTRL</kbd> with <kbd>B</kbd> <kbd>F</kbd> <kbd>P</kbd> <kbd>N</kbd>, <kbd>A</kbd> <kbd>E</kbd> or <kbd>Y</kbd> <kbd>V</kbd> moves too. |
| `M-\` and `M-/` | Go to the start of the text, or the end |
| <kbd>DELETE</kbd> or <kbd>CTRL</kbd>-<kbd>D</kbd>, <kbd>BACKSPACE</kbd> | The first two delete the letter at the cursor. <kbd>BACKSPACE</kbd> rubs out the one before it. |
| `M-I` | Turn auto-indent on or off. With it on, a new line starts as far in as the one before. |
| `M-X` | Turn the two help lines on or off |
| <kbd>CTRL</kbd>-<kbd>L</kbd> | Draw the screen again |

When you close a file with changes, `edit` asks whether to save them:

<figure>
<img src="figures/cmd-edit5.svg" alt="The editor asking: Save the changes? (y)es (n)o">
<figcaption>Figure 13-2. Closing a changed file.</figcaption>
</figure>

Press <kbd>Y</kbd>, then <kbd>RETURN</kbd> to keep the file's name, or type another.

> **NOTE:** <kbd>CTRL</kbd>-<kbd>C</kbd> doesn't stop `edit`, because that would lose your work. Use
> <kbd>CTRL</kbd>-<kbd>X</kbd>. And `edit` keeps the text of its files in RAM banks, so it can edit files much bigger
> than a task's memory.

## exportfs: share the Hydra's files

```text
exportfs [-r root | -n settings] [file]
```

Shares the Hydra's files with your PC, so that a program there can use them as its own (section 11.10). It
answers **9P** messages, the way Plan 9 computers share files, which the PC tool passes on from the PC. Run it in
the background, with `&`: it keeps going until you kill it.

| Option | What it does |
|---|---|
| `-r` *root* | Share only the directory *root* and what's in it (normally the whole tree, from `/`) |
| `-n` *settings* | Share the places that the file *settings* names, to be read only unless it says otherwise (section 28.8) |
| *file* | Where the messages come from (normally `/dev/ser9p`, the serial port's) |

It shares the tree that its shell sees, so a `bind` or a `mount` typed first is shared too. Only one `exportfs` at
a time can use the serial port: a second says `exportfs: /dev/ser9p: busy`.

## fat: read a PC's card

```text
fat [-l] disk [path ...]
fat -c disk path ... to
```

Reads an SD card that a PC, a camera or a phone wrote. Those arrange their files in a way called **FAT**, not as
HydraFS, so `ls` and `cp` can't see them. *disk* is the card's number, as in `/dev/sd` (section 16.2).

| Option | What it does |
|---|---|
| `-l` | List with each file's length, date and time |
| `-c` | Copy files or directories from the card to the directory *to* |

Without `-c`, it lists a directory, or prints a file. `fat` never changes the card.

```text
/> fat -l 1
      512 2026-12-25 13:45 notes.txt
        0 2026-12-25 13:45 Photos/
/> fat 1 notes.txt | more
/> fat -c 1 notes.txt Photos /sram
```

If you put the card in while the Hydra was running, type `echo init >/dev/sd/1/ctl` first. A card of 64 GB or more is
usually sold as **exFAT**, which `fat` can't read. Format it as FAT32 on the PC.

## forth: HyForth

```text
forth [-l] [file [arg ...]]
```

Starts HyForth. With a file, it runs the file as a Forth program. `-l` makes it a login shell (section 10.16).
Chapters 21 and 22, and Appendix A, are all about it.

## free: memory

```text
free
```

Shows how much memory there is. The first line is each task's own RAM, in banks on the memory cards. The second is
the shared RAM, which tasks can share as **segments**, and how much of it is in use:

```session
/> free
ram     384 KB a task (3 modules)
shared  1024 KB, 512 KB in segments (1), 512 KB free
```

Here, the one segment in use is the shared RAM disk.

## fsck: check a disk

```text
fsck [-f] disk
```

Checks the HydraFS on a disk, and shows what it found. *disk* is the disk's name, as `df` shows it, such as `0`,
`r` or `s`.

| Option | What it does |
|---|---|
| `-f` | Fix what it finds wrong |

```session
/> fsck s
hydrafs label=SRAM
free 510 KB of 511 KB
check: lost 0, unmarked 0, twice 0
segment 15
```

`lost` counts space that's marked as used but belongs to no file. `unmarked` counts space that a file uses but
isn't marked as used. `twice` counts space that two files think is theirs. All three should be 0. Chapter 16
explains more.

## grep: find lines

```text
grep [-chilnsv] [-e] pattern [file ...]
```

Prints the lines of the files, or of its standard input, that match a **pattern**. The pattern is a **regular
expression**, a small language for describing text:

| Pattern | Matches |
|---|---|
| `c` | The letter c, for any letter but the special ones below |
| `\c` | The letter c, even a special one. `\.` is a dot. |
| `.` | Any letter |
| `[abc]`, `[a-z]` | One of the letters in the brackets |
| `[^abc]` | One letter that isn't in the brackets |
| `^` | The start of the line |
| `$` | The end of the line |
| *e*`*` | *e* any number of times (even none) |
| *e*`+` | *e* once or more |
| *e*`?` | *e* once, or not at all |
| *e1*`|`*e2* | Either *e1* or *e2* |
| `(`*e*`)` | *e*, grouped into one pattern by the parentheses |

| Option | What it does |
|---|---|
| `-c` | Count the matching lines, instead of printing them |
| `-h` | Don't print the file's name before each line (when there are several files) |
| `-i` | Ignore the difference between capital and small letters |
| `-l` | Print only the names of the files with a matching line |
| `-n` | Print each line's number before it |
| `-s` | Say nothing about files that can't be read |
| `-v` | Print the lines that *don't* match |
| `-e` | The pattern comes next (for a pattern that starts with `-`) |

<!-- session
echo apple >/ram/fruits
echo cherry >>/ram/fruits
echo banana >>/ram/fruits
echo apple >>/ram/fruits
-->

```session
/> grep an /ram/fruits
banana
/> grep -n '^a' /ram/fruits
1:apple
4:apple
/> grep -c e /ram/fruits
3
/> grep -v e /ram/fruits
banana
```

Put patterns in quotes, so the shell leaves their special characters alone.

## head: the first lines

```text
head [-N] [file ...]
```

Prints the first 10 lines of each file, or of its standard input. `-`*N* prints the first *N*, as in `head -3`.

```session
/> ls /rom/bin | head -3
as
bankrun
basename
```

## hello: say hello

```text
hello [word]
```

A tiny program that greets its first argument. init runs it as the Hydra starts, to check that programs work.

```session
/> hello there
hello, there
```

## hwtest: the hardware test

```text
hwtest
```

Starts the Hydra again, into the hardware test (section 6.7). Everything running stops, at both consoles. Type it at
the serial terminal, because the test's menu comes only there, and not to a Vera X's screen.

## hybase: open a database

```text
hybase [-m] [file [name]]
```

Opens the database in *file*, and starts the database driver first if it isn't running. The database is then a
directory in `/db`, called *name*, or the file's own name up to its first dot. `-m` makes a new database first. With no
file, it lists the databases that are open:

```session
/> hybase -m /sd/0/school.hdb
/db/school
/> hybase
open school /sd/0/school.hdb
```

Chapter 29 is all about it.

## hylang: hylang

```text
hylang [-l] [file [argument ...]]
```

Starts hylang, the Hydra's Lisp-like language. Chapters 23 and 24, and Appendix B, are all about it.

## kill: stop a task

```text
kill [-i] task ...
```

Stops each task, by its number (`ps` shows them). The task can't refuse, but the kernel and the drivers can't be
stopped this way (`not allowed`).

| Option | What it does |
|---|---|
| `-i` | Interrupt the task instead, as <kbd>CTRL</kbd>-<kbd>C</kbd> does. A program can catch an interrupt and carry on. |

```session
/> kill 99
kill: 99: no such task
```

> **CAUTION:** Look at the task's name in `ps` before you stop it. If you share the Hydra, it might be a program at the
> other seat, or the other seat's shell (section 8.12).

## label: a disk's name

```text
label disk [text ...]
```

Shows a disk's **label**, which is its name. Or it sets the label to the words after the disk's name.

```session
/> label s
SRAM
/> label s scratch
/> label s
scratch
```

## ls: list files

```text
ls [-ld] [name ...]
```

Lists each directory's files, with a `/` after each directory's name, or shows each file. With no name, it lists
the current directory.

| Option | What it does |
|---|---|
| `-l` | A long listing: each file's mode, device, length and time (section 11.2) |
| `-d` | A directory itself, not its files |

```session
/> ls /rom
README
bin/
doc/
lib/
songs/
/> ls -l /rom/lib/shell
--r--r--r-- fx       14 2000-01-01 00:00 /rom/lib/shell
```

## man: a command's page in the reference

```text
man [name ...]
man -k word
```

Shows a command's entry from Chapter 2 of the *Technical Reference*, so you can look up its options without the book.
<kbd>RETURN</kbd> shows the next screenful, and <kbd>Q</kbd> then <kbd>RETURN</kbd> stops.

| Option | What it does |
|---|---|
| `-k` *word* | List the commands with this word in their name or in the line about them |

```session
/> man -k disk
df           lists the disks, with their sizes and the space free
fsck         checks a disk's file system, and can repair it
label        shows or sets a disk's label
mkfs         makes a new, empty file system on a disk
```

With no name, it lists every command, with a line about each.

## mkdir: make directories

```text
mkdir [-p] dir ...
```

Makes each directory.

| Option | What it does |
|---|---|
| `-p` | Make the directories it's in too, if they aren't there. Don't complain if it's there already. |

```session
/> mkdir -p /ram/a/b/c
/> ls /ram/a/b
c/
```

## mkfs: make a file system

```text
mkfs [-fp] disk [label ...]
```

Makes a new, empty HydraFS on a disk, ready for files. Everything that was on the disk is lost, and `mkfs` doesn't ask
you first! Use `mkfs` on a new
SD card before you use the card with the Hydra (Chapter 16). The words after the disk's name are its label.

| Option | What it does |
|---|---|
| `-f` | A full format, which writes every part of the disk's map of free space now. It's slower. |
| `-p` | Put the file system in a **partition** of its own, after the card's others |

```session
/> mkfs s
/> df
disk  kind   size        free        label
0     sdhc   16380 KB    12988 KB    HYDRA-16
x     rom    719 KB      15 KB       ROM
r     ram    255 KB      252 KB      RAM
s     sram   511 KB      511 KB
```

## mods: the ROM's modules

```text
mods
```

Lists the **modules** in the paged ROM, with the banks each one is in, its kind, and its name. A small module shares
a bank with others. `4+0F` means bank 4, starting $0F pages into it, where a page is 256 bytes. A `boot` module is a
driver that the kernel starts as the Hydra starts. A `driver` is one that the boot script starts (section 9.4). A
`library` is code that programs share. The tools, like `ls`, aren't modules. They're programs in files, on the ROM
disk in `/rom/bin`.

```session
/> mods
bank   type     name
  8+1B program  init
 36    library  clib
  2- 4 driver   cons
  5- 6 boot     storage
 35    boot     kdev
  4+10 driver   snd
  0+0A driver   vid
 38    program  rc
  7- 8 program  play
 39    program  forth
  9-13 program  basic
 14-21 program  hylang
 22-23 library  hysnap
 41    library  hywire
 24-25 library  numbers
 26-28 library  math
 37    library  asm
 42    library  idml
 40    library  layout
 29-30 program  textsurf
 31-32 program  surf
 43    library  sha
 33-34 driver   hybase
 44    library  unpack
```

`clib` is a library for programs written in the language C, as some of the tools and samples are. The last one is a
library too. `unpack` unpacks code that a program keeps packed in a file, straight into the
program's RAM banks. `hybase` is the driver for databases (Chapter 29). It isn't started until you ask for it, with
`hybase` or `start hybase`. A game's own code isn't listed. It's on the game ROM chip, in banks 96 and up (section
4.4), and that chip keeps its own list of it. This book doesn't cover it.

## more: a screen at a time

```text
more [file ...]
```

Shows each file, or its standard input, 22 lines at a time. After each screenful it shows `--more--`. Press
<kbd>RETURN</kbd> for the next, or <kbd>Q</kbd> and <kbd>RETURN</kbd> to stop.

<figure>
<img src="figures/cmd-more.svg" alt="The first 22 programs in /rom/bin, then --more--">
<figcaption>Figure 13-3. <code>ls /rom/bin | more</code></figcaption>
</figure>

## mv: move or rename

```text
mv from to
mv from ... dir
```

Moves a file to *to*, or gives a directory that new name. If the last name is a directory, it moves the files into
it. A file moved within the same directory is just **renamed**. A directory can only be renamed, in the directory
it's in. It can't be moved into another directory at all, and if you try, `mv` says `is a directory`.

```session
/> echo hello >/ram/old
/> mv /ram/old /ram/new
/> cat /ram/new
hello
```

## new-window: open a window

```text
new-window [-g] [command ...]
```

Makes a new window in this window's group (Chapter 12), shows it, and runs the command in it. With no command, it
runs a shell. The window goes away when the command ends.

| Option | What it does |
|---|---|
| `-g` | Put the window in a new group of its own |

```text
/> new-window edit /ram/notes
```

## ns: show the namespace

```text
ns [task]
```

Shows the namespace of a task, or of this shell, as the `bind` and `mount` commands that would build it (section
11.8).

## play: play a song

```text
play [-l] song [n]
play -o score.mml song.zsm
play [-lx] -m channel mml ...
play [-lx] -c channel notes ...
```

Plays a song on the sound chips. *song* can be a ZSM file, a score in MML, or a WAV file. ZSM is the music format
of the Commander X16, and music programs like Furnace can make it. MML is the Hydra's music language. A WAV file
needs a Vera X.

| Option | What it does |
|---|---|
| `-l` | Play the song again and again, until you press <kbd>CTRL</kbd>-<kbd>C</kbd> |
| *n* | Play the song's repeating part *n* more times |
| `-o` | Turn an MML score into a ZSM file, instead of playing it |
| `-m` *channel* | Play a line of MML on one channel |
| `-c` *channel* | Play a chord: a note on each channel from *channel* on |
| `-x` | Use the Commander X16's version of MML |

```text
/> play /rom/songs/scom.zsm
```

Chapter 17 tells you all about the Hydra's sound, and MML.

## ps: the tasks

```text
ps [-a]
```

Lists the tasks running. For each one it shows the number, state and parent, how many seconds of processor time it
has had, its note group, and its program. `ps` itself runs in the shell's task (section 9.5), so it isn't in the
list.

| Option | What it does |
|---|---|
| `-a` | Show each program's arguments too |

```session
/> ps -a
task  state   parent     cpu group  name
   0  ready   -         17.9     0  kernel
   1  ready   -          0.2     1  forth -l
   2  event   -          0.2     2  forth -l
  10  sleep   -          0.3    10  cons screen
  11  event   -          0.0    11  cons serial
  12  idle    -          0.1    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.5    15  storage
```

| State | Means |
|---|---|
| `ready` | Running, or ready to run |
| `wait` | Waiting for something: a key, a program to end ... |
| `call` | Waiting for a driver to answer it |
| `idle` | A driver, waiting for work |
| `sleep` | Asleep until a time |
| `blocked` | Waiting for a busy driver |
| `event` | Waiting for news from a driver |
| `new` | Being set up, as it starts |
| `stopped` | Stopped by a debugger (Chapter 33), or by `stop` in its `ctl` file (section 19.8), whatever it was doing |

A **note group** is the tasks that get a note together (section 9.5). <kbd>CTRL</kbd>-<kbd>C</kbd> interrupts every
task in the window's group. A command run in the background, with `&`, gets a group of its own, so
<kbd>CTRL</kbd>-<kbd>C</kbd> doesn't stop it.

## pwd: where you are

```text
pwd
```

Prints the current directory.

```session
/> cd /rom/lib
/rom/lib> pwd
/rom/lib
```

## rc: the shell

```text
rc [-l] [-i] [-c command | file [arg ...]]
```

Starts the rc shell. Chapter 10 is all about it.

## rm: remove files

```text
rm [-rf] name ...
```

Removes each file, or empty directory. There's no wastebasket, so a removed file is gone.

| Option | What it does |
|---|---|
| `-r` | Remove directories with everything in them |
| `-f` | Say nothing about what can't be removed |

```session
/> mkdir -p /ram/junk/more
/> echo rubbish >/ram/junk/more/file
/> rm /ram/junk
rm: /ram/junk: directory not empty
/> rm -r /ram/junk
```

## rmdir: remove directories

```text
rmdir dir ...
```

Removes each directory, which must be empty.

```session
/> mkdir /ram/x
/> rmdir /ram/x
```

## scom: a song

```text
scom [-l | n]
```

Plays a short tune, the first song the Hydra ever played. With `-l` it plays until you press
<kbd>CTRL</kbd>-<kbd>C</kbd>. It's a script: look at it with `cat /bin/scom`.

## sed: edit text on its way past

```text
sed [-n] script [file ...]
```

Reads the files, or its standard input, a line at a time, changes each line as the *script* says, and prints it. The
files themselves stay as they are.

The command you'll use most is `s`, which **s**ubstitutes one thing for another. `s/cat/dog/` changes the first `cat`
in each line to `dog`, and `s/cat/dog/g` changes all of them. What's between the first two slashes is a pattern, as
`grep`'s are.

<!-- session
echo apple >/ram/fruits
echo cherry >>/ram/fruits
echo banana >>/ram/fruits
echo apple >>/ram/fruits
-->

```session
/> sed 's/an/AN/g' /ram/fruits
apple
cherry
bANANa
apple
/> sed 's/^/a ripe /' /ram/fruits | head -2
a ripe apple
a ripe cherry
/> sed '/apple/d' /ram/fruits
cherry
banana
/> sed -n '2,3p' /ram/fruits
cherry
banana
```

| Command | What it does |
|---|---|
| `s/`*pattern*`/`*text*`/` | Change what matches to *text*. In *text*, `&` stands for what matched |
| `d` | Drop the line |
| `p` | Print the line. With the option `-n`, only these lines are printed |
| `q` | Stop after this line |

In front of a command you can say which lines it's for: a line number, `$` for the last line, a pattern between
slashes, or two of those with a comma between them, for all the lines from one to the other. Put a `;` between two
commands. There are more commands, for bigger jobs, and `man sed` has them all.

## seq: count

```text
seq [-w] [first [step]] last
```

Prints the numbers from *first* to *last*, one to a line. It starts from 1 unless you say. *step* is how far apart they
are.

| Option | What it does |
|---|---|
| `-w` | Make them all the same width, with zeros in front |

```session
/> seq 0 5 15
0
5
10
15
```

In rc, it makes a loop that counts (section 10.11): `` for(i in `{seq 10}) echo $i ``.

## slay: stop a program by its name

```text
slay [-i] name ...
```

Like `kill`, but stops every task running a program of that name. If you share the Hydra, that means the other seat's
too (section 8.12).

```session
/> sleep 30 &
/> slay sleep
```

## sleep: wait

```text
sleep seconds
```

Does nothing for that many seconds. <kbd>CTRL</kbd>-<kbd>C</kbd> ends it sooner. It's useful in scripts, and for
trying out background tasks.

## sort: sort lines

```text
sort [-bfnru] [file ...]
```

Prints the lines of the files, or of its standard input, in order.

| Option | What it does |
|---|---|
| `-n` | Sort by the number each line starts with |
| `-f` | Treat capital and small letters the same |
| `-b` | Ignore spaces at the start of the lines |
| `-r` | Sort the other way round |
| `-u` | Print each different line only once |

```session
/> echo 10 >/ram/n
/> echo 9 >>/ram/n
/> echo 100 >>/ram/n
/> sort /ram/n
10
100
9
/> sort -n /ram/n
9
10
100
```

Without `-n`, `sort` compares the lines letter by letter. So `100` comes before `9`, just as "ab" comes before "b"
in a dictionary.

## start: start a driver

```text
start driver [argument ...]
```

Starts one of the drivers in the paged ROM (`mods` lists them), in a task of its own, and waits until it's ready.
The Hydra's boot script, `/lib/boot`, is mostly `start` lines (section 9.4). `cons` needs an argument to say which
console it is: `serial` or `screen`.

If the driver can't be started, `start` says why:

```session
/> start snd
start: snd: already exists
/> start vid
start: vid: busy
```

Both drivers are running already. On a Hydra with no Vera X, `start vid` says `no such device`.

## surf: the grid's pages, with pictures

```text
surf [page]
```

Shows the grid's pages on the Vera X's screen, with their pictures, and lets you use the mouse. Otherwise it's the
same as `textsurf`, below. The `m` key changes to big letters, and back. Chapter 28 is about the grid.
`surf /sd/0/pages/gallery` shows a gallery of pictures.

It needs a Vera X, and it must be started on the Vera X's own screen. If you type it at the serial terminal, it says
so:

```session
/> surf
surf: this isn't the Vera X's screen: run it there, or textsurf here
```

## tail: the last lines

```text
tail [-N] [file]
```

Prints the last 10 lines of the file, or of its standard input. `-`*N* prints the last *N*, as in `tail -20`.

<!-- session
echo apple >/ram/fruits
echo cherry >>/ram/fruits
echo banana >>/ram/fruits
echo apple >>/ram/fruits
-->

```session
/> tail -2 /ram/fruits
banana
apple
```

## tar: many files in one

```text
tar c[v]f tarfile name ...
tar x[v]f tarfile [name ...]
tar t[v]f tarfile
```

Packs files and directories into one file, called a **tar file**, and takes them out again. It's the way to send a
whole directory to a PC or to a friend with `xmodem`, or to keep a copy of your work. PCs can open tar files, and their
own `tar` makes them.

| Letter | What it does |
|---|---|
| `c` | **C**reate a tar file, with the files and directories named |
| `x` | E**x**tract the files from one, into the current directory |
| `t` | List what's in one |
| `v` | Also print each name as it goes. With `t`, print each file's length and date |
| `f` | The tar file's name comes next |

```session
/> cd /ram
/ram> mkdir club
/ram> echo tea >club/drinks
/ram> echo cake >club/food
/ram> tar cf club.tar club
/ram> tar tf club.tar
club/
club/drinks
club/food
/ram> rm -r club
/ram> tar xf club.tar
/ram> cat club/food
cake
```

The Hydra can't open a tar file that has been compressed. Those have names that end in `.tar.gz` or `.tgz`.

## tee: copy to a file too

```text
tee [-a] [file ...]
```

Copies its standard input to its standard output and to each file, like a T-shaped pipe fitting. It's handy in
the middle of a pipeline, to keep a copy of what's passing through.

| Option | What it does |
|---|---|
| `-a` | Add to the end of the files, instead of replacing them |

```session
/> ls /rom/bin | tee /ram/progs | wc -l
     65
/> head -2 /ram/progs
as
bankrun
```

## test: is it so?

```text
test expression
```

Finds out whether something is true. It prints nothing. Its status is the answer, so it goes in the parentheses of rc's
`if` and `while` (section 10.11):

```session
% if(test -d /rom/lib) echo it is a directory
it is a directory
% n=3; while(test $n -gt 0) { echo $n; n=`{calc $n - 1} }
3
2
1
```

| Expression | True if |
|---|---|
| `-e` *name* | There's a file or directory with this name |
| `-f` *name*, `-d` *name* | It's a file; it's a directory |
| `-s` *name* | It has something in it |
| *a* `=` *b*, *a* `!=` *b* | The two words are the same; they're different |
| *a* `-eq` *b*, *a* `-ne` *b* | The two numbers are equal; they're different |
| *a* `-lt` *b*, *a* `-gt` *b* | *a* is less than *b*; *a* is greater than *b* |
| *a* `-le` *b*, *a* `-ge` *b* | *a* is less than *b* or equal; *a* is greater than *b* or equal |
| *a* `-nt` *b* | File *a* is newer than file *b* |
| `!` *e* | *e* isn't true |

`-a` between two expressions means that both must be true, and `-o` that one of them is enough. `man test` has the
rest.

## textsurf: the grid's pages

```text
textsurf [page]
textsurf [page] - [file]
```

Shows a page of the grid on any terminal. The page can be a file on the Hydra, such as `/ram/club.idml`, or one on
another computer, such as `grid!mars/club.idml` (a name with no `/` in front is another computer's). If you leave it
out, `textsurf` asks for it. Press `?` for its keys, and `q` to leave. Chapter 28 is about the grid and how to write
pages for it.

With a `-`, it prints the page as plain text. Then it takes its orders from the file, or from its standard input, one
to a line: a number to follow that link or press that button, `b` to go back, `u` to go up to the list of files, `g`
and a page to go to it, `s` and a name to keep a copy. Use `/dev/null` for no orders:

<!-- session
cd /ram
echo '~h1{Snacks}~p{Bring an ~b{apple}.}' >snack.idml
-->

```session
/ram> cat snack.idml
~h1{Snacks}~p{Bring an ~b{apple}.}
/ram> textsurf /ram/snack.idml - /dev/null

file!/ram/snack.idml

Snacks
======

Bring an apple.

```

## top: the busiest tasks

```text
top
```

Shows the tasks every second, with how much of the processor each one used in that second. Press
<kbd>CTRL</kbd>-<kbd>C</kbd> to stop it.

<figure>
<img src="figures/cmd-top.svg" alt="top's list of the tasks, with each one's share of the processor">
<figcaption>Figure 13-4. <code>top</code>. The kernel's share is mostly the idle task: time when nothing needed the processor.</figcaption>
</figure>

## touch: make a file, or change its time

```text
touch name ...
```

Makes each file, empty, if it isn't there. If it is there, `touch` sets its time to now.

```session
/> touch /ram/empty
/> ls -l /ram/empty
--rw-rw-rw- fr        0 2026-10-12 09:41 /ram/empty
```

## uniq: remove repeats

```text
uniq [-c] [file]
```

Prints the lines of the file, or of its standard input, but prints each run of the same line only once. It's
usually used after `sort`, which puts the same lines together.

| Option | What it does |
|---|---|
| `-c` | Print how many times each line came, before it |

<!-- session
echo apple >/ram/fruits
echo cherry >>/ram/fruits
echo banana >>/ram/fruits
echo apple >>/ram/fruits
-->

```session
/> sort /ram/fruits | uniq -c
      2 apple
      1 banana
      1 cherry
```

## walk: every file in a directory

```text
walk [-df] [name ...]
```

Lists everything in a directory, and in the directories in it, however deep. With no name, it walks the current one.

| Option | What it does |
|---|---|
| `-d` | List only the directories |
| `-f` | List only the files |

With `grep` after it, it finds a file when you've forgotten where you put it:

```session
/> walk /rom | grep '\.zsm$'
/rom/songs/scom.zsm
```

## wc: count lines, words and bytes

```text
wc [-lwc] [file ...]
```

Counts the lines, words and bytes in each file, or in its standard input. When there are several files, it gives a
total too.

| Option | What it does |
|---|---|
| `-l` | Count only the lines |
| `-w` | Count only the words |
| `-c` | Count only the bytes |

<!-- session
echo apple >/ram/fruits
echo cherry >>/ram/fruits
echo banana >>/ram/fruits
echo apple >>/ram/fruits
-->

```session
/> wc /ram/fruits
      4       4      26 /ram/fruits
/> wc -l /ram/fruits
      4 /ram/fruits
```

## xargs: run a command on a list

```text
xargs [-n N] command [argument ...]
```

Reads a list, one thing to a line, and runs the command with all those things as its arguments. So a list that one
program prints can be what the next one works on. This counts the lines of every `.fs` file in a directory, however
deep:

```session
/> walk /rom/lib/forth | grep '\.fs$' | xargs wc -l | tail -1
   1078 total
```

| Option | What it does |
|---|---|
| `-n` *N* | Give the command at most *N* things at a time |

A command has room for about 5,000 characters of arguments when you type it at the prompt, and 4,096 in a pipeline. So
`rm *.txt` works with hundreds of files. `xargs` has no limit: it gives the command up to 1,024 characters of the list
at a time, and runs it again for the rest. (Then `wc` prints a total for each run.)

The things go at the end of the command, unless one of its arguments is `'{}'`: then they go there. This copies every
song in the current directory to `/sram`: `ls | grep '\.mml$' | xargs cp '{}' /sram`.

## xd: hex dump

```text
xd [file ...]
```

Shows each byte of the files, or of its standard input, as two hex digits, 16 to a line. Each line starts with
the position of its bytes in the file, and ends with the same bytes as letters, with a `.` for any that can't be
shown. It's the way to see exactly what's in a file.

<!-- session
echo apple >/ram/fruits
echo cherry >>/ram/fruits
echo banana >>/ram/fruits
echo apple >>/ram/fruits
-->

```session
/> xd /ram/fruits
0000000  61 70 70 6c 65 0a 63 68 65 72 72 79 0a 62 61 6e  apple.cherry.ban
0000010  61 6e 61 0a 61 70 70 6c 65 0a                    ana.apple.
```

The `0a` bytes are the new lines.

## xmodem: send and receive files

```text
xmodem -r file
xmodem -s [-k] file
```

Sends or receives a file over the serial port, with **XMODEM**. XMODEM is a way of sending files that checks each
block of the file as it arrives, and sends it again if it was damaged. Your terminal program must speak XMODEM too.
Tera Term and minicom do, for example.

| Option | What it does |
|---|---|
| `-r` *file* | Receive the file: start `xmodem -r`, then tell your terminal program to send |
| `-s` *file* | Send the file: start `xmodem -s`, then tell your terminal program to receive |
| `-k` | Send in 1K blocks, which is faster (your terminal program must allow it) |

`xmodem` waits a minute for the PC to start. When it's done, it says how many bytes it sent or received. With the
PC tool, it's simpler to copy files through `/pc` (section 11.9).

## The system's own programs

The system starts this program itself, and you won't type it:

| Program | What it does |
|---|---|
| `init` | The first program. It sets up the system, and becomes the shell. The kernel starts it again for each new window (section 9.4). |

## The shell's own commands

These commands are built into rc (section 10.14). Each one changes the shell itself, which is why it can't be a
program.

### cd: change directory

```text
cd [dir]
```

Makes *dir* the current directory. With no *dir*, it goes to `$home`, or to `/` if `$home` isn't set.

```session
% cd /rom/lib
% pwd
/rom/lib
```

### eval: run words as a command

```text
eval word ...
```

Joins its words into a command line, and runs it. rc looks at the variables in the words twice, once as you type
`eval`, and again as the command runs.

```session
% eval echo '$path'
. /bin
```

### exec: replace the shell

```text
exec command [arg ...]
```

Runs the command in the shell's place. The shell ends, and the command takes over its task. If you type `exec` in
an `rc` that you started from HyForth, the command runs, and when it ends you're back at HyForth:

```session
/> rc
% exec echo replaced
replaced
/>
```

### exit: leave the shell

```text
exit [status]
```

Ends the shell, with a status. If you don't give one, it ends with the last command's.

### shift: drop arguments

```text
shift [n]
```

In a script or function, removes the first *n* words from `$*`. With no *n*, it removes one.

```session
% fn hi { echo hi $*; shift; echo now $* }
% hi one two three
hi one two three
now two three
```

### wait: wait for the background

```text
wait [task]
```

Waits for the commands running in the background (`&`) to end, or for just one task.

```session
% sleep 2 &
% wait
% echo done
done
```

### speed: full speed or slow mode

```text
speed
speed fast|slow [command [arg ...]]
```

With nothing after it, says how fast this shell runs: `fast`, 7.16 MHz, or `slow`, 3.58 MHz (slow mode). With `fast` or
`slow`, sets it, for the shell and every command it starts from then on. With a command as well, runs only that command
at that speed, and leaves the shell's own as it was:

```text
% speed
fast
% speed slow play tune.zsm
% speed
fast
```

The other tasks keep their own speeds.

### whatis: what is this name?

```text
whatis name ...
```

Says what each name is to rc. A variable is shown with its value, and a function with its body. A built-in is
named as one, and a program by the file that would run (section 10.12).

### builtin, ., bind, mount, unmount and newns

| Command | What it does |
|---|---|
| `builtin command [arg ...]` | Runs a built-in or a program, even when a function has the same name |
| `. file [arg ...]` | Runs the file's commands in this shell (section 10.13) |
| `bind`, `mount`, `unmount`, `newns` | Change the namespace (sections 11.5 to 11.8). These four are programs, run in the shell's own task |
