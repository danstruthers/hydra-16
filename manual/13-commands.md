# Chapter 13. Commands from A to Z

This chapter is a guide to every program on the Hydra, in alphabetical order, followed by the shell's built-in
commands. Each entry shows how to type the command, what its options mean, and an example of it at work.

> **IN THIS CHAPTER:** This is a chapter for looking things up: every program and every shell command, with its
> options and an example. **You need:** Chapter 8. Don't read it through. Dip into it. Chapter 2 of the *Technical
> Reference* has each command again, with every error it can give.

**How to read the usage lines.** Each entry starts with a line like this one:

```text
ls [-ldUtSrC1] [name ...]
```

Words in `this type` are typed as they are. Words in *italics*, like *name*, stand for something you choose. Square
brackets, `[ ]`, mark something you can leave out, and `...` means "as many as you like". So `ls`, `ls /rom`,
`ls -l /rom /ram` and `ls -ld /rom` are all ways to use `ls`. Options can be joined, so `-ld` is the same as `-l -d`.

You don't need to remember a usage line. A program usually prints its own if it needs arguments and you give it none,
or if you give it an option it doesn't take. Try `cp`, or `ls -z`.

**When things go wrong.** A program that can't do what you asked says why, with its own name first. It also ends
with a **status** that isn't success, so that a shell can tell (section 10.9):

```session
0:/> ls /nothing
ls: /nothing: not found
```

Most of the examples use a few small files. To make them, type:

```session
0:/> echo apple >/ram/fruits
0:/> echo cherry >>/ram/fruits
0:/> echo banana >>/ram/fruits
0:/> echo apple >>/ram/fruits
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
0:/> bankrun /rom/lib/bank/hello.bp Sam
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
0:/> basename /ram/songs/tune.mml
tune.mml
0:/> basename /ram/songs/tune.mml .mml
tune
0:/> basename -d /ram/songs/tune.mml
/ram/songs
```

It's handy in a script, between `` `{ `` and `}`, to make one file's name from another's (section 10.8).

## basic: HyBASIC

```text
basic [-l] [file [argument ...]]
```

Starts HyBASIC, the Hydra's BASIC. Given a file, it runs it, and gives the program the arguments after it.
Chapters 25 and 26, and Appendix C, are all about it.

## cal: a calendar

```text
cal [-m] [month] [year]
```

Prints a month's calendar. With nothing after it, it's this month's, and at the console today is shown in reverse. A number
from 1 to 12 is a month of this year. A bigger number by itself is a year, and `cal` prints all twelve months of it.

| Option | What it does |
|---|---|
| `-m` | Start the weeks on Monday, instead of Sunday |

```session
0:/> cal 7 2026
     July 2026
Su Mo Tu We Th Fr Sa
          1  2  3  4
 5  6  7  8  9 10 11
12 13 14 15 16 17 18
19 20 21 22 23 24 25
26 27 28 29 30 31
```

It knows the years from 1583, when today's calendar began, to 9999. What day of the week were you born on?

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
  `denominator` `re` `im` `rational` `random`, and, with two numbers in parentheses, `gcd` `pow` `complex` `fixed`
  `round` (the second number says how many decimal places to keep);
* the constants `pi`, `e` and `i`.

```session
0:/> calc 2/3 + 0.5
7/6
0:/> calc 1/3 + 1/6
1/2
0:/> calc sqrt 2
1.41421356237
0:/> calc -d 30 pi
3.14159265358979323846264338328
0:/> calc '2^100'
1267650600228229401496703205376
0:/> calc 17 % 5
2
0:/> calc -b x 255
FF
0:/> calc '#xFF + #b101'
260
0:/> calc 'gcd(12, 18)'
6
0:/> calc 'abs(3-4i)'
5
0:/> calc 'round(2.345, 2)'
2.35
0:/> calc 1/0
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
0:/> cat /rom/lib/shell
/bin/forth -l
0:/> cat /ram/fruits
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
0:/> echo hello >/ram/a
0:/> echo help >/ram/b
0:/> cmp /ram/a /ram/b
/ram/a /ram/b differ: byte 4
0:/> cmp /ram/a /ram/a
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
0:/> cp /rom/doc/api.md /ram/api
0:/> compress /ram/api
0:/> ls -l /ram/api
-zrw-rw-rw- fr    56879 2026-10-12 09:41 /ram/api
```

If the name is a directory, `compress` does everything in it. It also marks the directory, so any file you make there later
is compressed too. A database has to be closed first (section 29.13).

With no names, `compress` works on its standard input, and writes a smaller version to its standard output. That's for a file
that has to go down a slow line, such as the one to your PC. What comes out isn't readable until it has been through
`compress -d`:

<!-- session
cp /rom/doc/api.md /ram/api
-->

```session
0:/> compress </ram/api >/ram/api.z
0:/> wc -c /ram/api /ram/api.z
  56879 /ram/api
  33638 /ram/api.z
  90517 total
0:/> compress -d </ram/api.z >/ram/back
0:/> cmp /ram/api /ram/back && echo the same
the same
```

To send a big file to your PC, type `compress <big.txt >/pc/big.z`. Then unpack it on the PC with
`compress.js` (Appendix H). Text and programs' source get much smaller. Something that's compressed already, like a
`.zip` file or most pictures from the web, doesn't.

## cp: copy files

```text
cp [-riuv] from to
cp [-riuv] from ... dir
```

Copies the file *from* to a new file *to*. If the last name is a directory, it copies each file into it, keeping
their names. A file that's already at *to* is replaced.

| Option | What it does |
|---|---|
| `-r` | Copy whole directories too, with everything in them |
| `-i` | Ask before replacing a file. Type `y` and <kbd>RETURN</kbd> to replace it, or just <kbd>RETURN</kbd> to leave it |
| `-u` | Copy only what's new: a file that isn't there, or is newer than the one there, or is a different length |
| `-v` | Print each file's name as it's copied |

```session
0:/> cp /rom/lib/shell /ram/shell
0:/> cp -r /rom/lib/forth /ram/forth
0:/> ls /ram
bin/    forth/  lib/    shell
```

`-r` and `-u` together keep a second copy of your work up to date, and `-v` shows what was copied. The second time, there's
only one file to copy:

<!-- session
mkdir /sd/0/bob
echo one >/sd/0/bob/a.txt
echo two >/sd/0/bob/b.txt
-->

```session
0:/> mkdir /ram/copy
0:/> cp -ruv /sd/0/bob /ram/copy
/sd/0/bob/a.txt -> /ram/copy/bob/a.txt
/sd/0/bob/b.txt -> /ram/copy/bob/b.txt
0:/> echo more >>/sd/0/bob/b.txt
0:/> cp -ruv /sd/0/bob /ram/copy
/sd/0/bob/b.txt -> /ram/copy/bob/b.txt
```

## date: the date and time

```text
date [-n]
date [YYYY-MM-DD] [hh:mm[:ss]]
date trim [N]
```

Shows the date and time, or sets them. With `-n`, it shows the time as the number of seconds since the start of January 1, 2000.

```session
0:/> date
2026-10-12 09:41:21
0:/> date -n
845113281
```

To set the clock, give `date` the date, the time, or both. The hours go from 00 to 23:

```text
0:/> date 2026-10-12 09:41
0:/> date 09:41:30
```

What you leave out stays as it was, except that the seconds start from 0 if you give a time without them. A date that
doesn't exist, such as February 30, gives `invalid argument`, and the clock isn't changed.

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
df [name ...]
```

Lists the disks that have started, with each one's kind, size, free space and label:

```session
0:/> df
disk  kind   size        free        label
0     sdhc   16380 KB    12652 KB    HYDRA-16
x     rom    591 KB      5 KB        ROM
r     ram    255 KB      252 KB      RAM
s     sram   511 KB      510 KB      SRAM
```

After the name of a file or a directory, it shows only the disk that it's on, as in `df /ram`.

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
0:/> sed 's/cherry/plum/' /ram/fruits >/ram/mine
0:/> echo pear >>/ram/mine
0:/> diff /ram/fruits /ram/mine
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
du [-as] [name ...]
```

Shows how many kilobytes each directory takes, with everything in it, deepest first. With no name, it looks at
the current directory.

| Option | What it does |
|---|---|
| `-a` | A line for each file too |
| `-s` | Only the total for each name |

```session
0:/> du /rom/lib
59      /rom/lib/as
7       /rom/lib/bank
6       /rom/lib/basic
2       /rom/lib/edit
4       /rom/lib/font
143     /rom/lib/forth
127     /rom/lib/hylang
55      /rom/lib/man
2       /rom/lib/surf
1       /rom/lib/textsurf
414     /rom/lib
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
0:/> echo Hello there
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
0:/> ed /ram/poem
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

## fat: a PC's card

```text
fat [-l] disk [path ...]
fat -c disk path ... to
fat -w[v] disk path ... [:folder]
fat -m disk folder ...
fat -d[r] disk path ...
```

Reads and writes an SD card that belongs to a PC, a camera or a phone. Those arrange their files in a way called **FAT**, not
as HydraFS, so `ls` and `cp` can't see them. *disk* is the card's number, as in `/dev/sd` (section 16.2).

| Option | What it does |
|---|---|
| `-l` | List with each file's length, date and time |
| `-c` | Copy files or directories from the card to the Hydra's directory *to* |
| `-w` | Copy the Hydra's files or directories to the card. The last name can be a directory on the card, with a `:` in front |
| `-wv` | The same, and print each name as it's copied |
| `-m` | Make directories on the card |
| `-d` | Remove files, or empty directories, from the card |
| `-dr` | Remove directories from the card, with everything in them |

With no option, `fat` lists a directory of the card, or prints a file. Here it looks at the card in `/dev/sd/1`, prints one of
its files, and copies two things from it to the shared RAM disk:

```text
0:/> fat -l 1
      512 2026-12-25 13:45 notes.txt
        0 2026-12-25 13:45 Photos/
0:/> fat 1 notes.txt | more
0:/> fat -c 1 notes.txt Photos /sram
```

And here a file and a directory go the other way, into a new directory on the card. Then the card can go in a PC:

```text
0:/> fat -m 1 Hydra
0:/> fat -w 1 /sd/0/bob/poem.txt /sd/0/bob/songs :Hydra
```

> **CAUTION:** `fat -w` replaces a file of the same name on the card, and doesn't ask first. `fat -dr` removes a whole
> directory without asking, too. If a card holds the only copy of something that matters, copy it to a PC first.

If you put the card in while the Hydra was running, type `echo init >/dev/sd/1/ctl` first. A card of 64 GB or more is
usually sold as **exFAT**, which `fat` can't use. Format it as FAT32 on the PC.

`fat` won't write to a card that was taken out of a PC before the PC had finished with it. It says `check it on a PC first`. Put
the card back in the PC, let the PC check it, and use the PC's *Eject* before you take it out. `fat` can use only the first
2 GB of a card, so a bigger card may be full for the Hydra when it isn't for the PC.

## file: what kind of file?

```text
file name ...
```

Says what each file is, by looking at what's in it. The name doesn't matter, so it's a way to find out what a strange file
might be:

```session
0:/> file /rom /bin/ls /bin/rc /rom/README /rom/songs/scom.zsm
/rom: a directory
/bin/ls: a program: ls, run in a bank
/bin/rc: a program: rc, in the ROM
/rom/README: text
/rom/songs/scom.zsm: a ZSM song
```

It knows programs, scripts, text, pictures, songs, HyBase databases, tar files and the images of disks, among others. What
it doesn't know is `data`. It doesn't read a device's file, because that might make the device do something.

## fm: two folders, side by side

```text
fm [folder [folder]]
```

`fm` is a **file manager**. It shows the files of two directories side by side, and it copies, moves, renames and deletes
them with a key each, so there are no paths to type. A directory is called a **folder** here. The first side starts where
you are, and the second at `/sd/0`, or at `/ram` if you're in `/sd/0` already. You can name others.

`fm` isn't in the ROM like most programs. It's on the sample SD card, as `/sd/0/bin/fm`. With another card in, you need
to copy it there first.

<figure>
<img src="figures/cmd-fm.svg" alt="Two folders side by side, with two files marked on the left, and the keys along the bottom">
<figcaption>Figure 13-3. <code>fm /sd/0/bob /sd/0/team</code>, with two files marked.</figcaption>
</figure>

The `>` shows which file is chosen, and a `*` shows the ones you've marked. Folders come first, and `..` is the folder above.
The first letters of the words at the bottom are the keys, as capital or small letters:

| Key | What it does |
|---|---|
| <kbd>UP</kbd>, <kbd>DOWN</kbd> | Choose a file |
| <kbd>TAB</kbd> | Go to the other side |
| <kbd>RETURN</kbd> | Go into a folder, or open a file (below) |
| <kbd>BACKSPACE</kbd> | Go to the folder above |
| <kbd>SPACE</kbd> | Mark the file, and go on to the next. `*` marks all of them, or none |
| <kbd>C</kbd>, <kbd>M</kbd> | Copy, or move, to the other side's folder |
| <kbd>D</kbd> | Delete. It asks first |
| <kbd>P</kbd> | Copy to a PC's card in another slot, as `fat -w` does. Its number says which, and `v` is the Vera X's own socket |
| <kbd>V</kbd>, <kbd>E</kbd>, <kbd>R</kbd> | View, edit or rename the chosen file |
| <kbd>N</kbd> | Make a new folder |
| <kbd>G</kbd> | Go to a place: the SD card, `/ram`, `/rom`, `/pc`, or a path that you type |
| <kbd>S</kbd> | Change the order: by name, date or size |
| <kbd>/</kbd> | Find a file by the start of its name |
| <kbd>L</kbd> | Look at both folders again, if something else has changed them |
| <kbd>!</kbd> | Type one command, which runs in this folder |
| <kbd>H</kbd>, <kbd>Q</kbd> | Help, and quit |

<kbd>C</kbd>, <kbd>M</kbd>, <kbd>D</kbd> and <kbd>P</kbd> work on every file you've marked. With none marked, they work on the
chosen one. A folder goes with everything in it. <kbd>ESC</kbd> stops a long copy.

**If a file of that name is there already**, `fm` asks before it copies or moves anything. <kbd>R</kbd> replaces the old files,
<kbd>S</kbd> skips them, and <kbd>ESC</kbd> stops. If something goes wrong, it says so, and what wasn't done keeps its
mark.

> **CAUTION:** <kbd>P</kbd> doesn't ask. A file of the same name on the PC's card is replaced. And there's no way to
> get back a file that you've deleted, or replaced.

**Opening a file** with <kbd>RETURN</kbd> does what suits it. A program runs, text is shown with `more`, a song is played, and a
page of the grid (Chapter 28) is shown. A file whose name ends in `.sht` or `.csv` opens in `sheet`. `fm` asks whether to run or
edit a script or a program in HyBASIC, HyForth or hylang. Anything else is shown as bytes, with `xd`.

In a window less than 70 columns wide, there's room for only one side. <kbd>TAB</kbd> turns to the other one, and
<kbd>C</kbd> and <kbd>M</kbd> say where the files are going, and ask first.

When you quit, the shell is still in the directory it was in before.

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
0:/> free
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
0:/> fsck s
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
grep [-chilnrsv] [-e] pattern [file ...]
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
| `-r` | Look in every file in a directory, and in the directories in it. With no name, look in the current one |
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
0:/> grep an /ram/fruits
banana
0:/> grep -n '^a' /ram/fruits
1:apple
4:apple
0:/> grep -c e /ram/fruits
3
0:/> grep -v e /ram/fruits
banana
```

Put patterns in quotes, so the shell leaves their special characters alone.

With `-r`, `grep` finds the file when you remember only a word that was in it. It prints each line's file in front, or with `-l`, only
the files' names:

```session
0:/> grep -rl square /sd/0/sample
/sd/0/sample/as/lib/hydra.inc
/sd/0/sample/as/lib/numbers.inc
/sd/0/sample/as/nsum.s
```

A program isn't text, so `grep` doesn't print its lines. It says `not text, but it matches`.

## head: the first lines

```text
head [-N | -n N] [file ...]
```

Prints the first 10 lines of each file, or of its standard input. `-`*N* prints the first *N*, as in `head -3`. You can write
that `head -n 3` too.

```session
0:/> ls /rom/bin | head -3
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
0:/> hello there
hello, there
```

## help: where to begin

```text
help
```

Shows the commands to start with, and how to find out about the rest:

```session
0:/> help
Type a command, then Enter.  Some to start with:

  ls              the files here          cd /sd/0        go to the SD card
  more NAME       read a file             pwd             where am I?
  edit NAME       write or change one     cp FROM TO      copy a file
  mkdir NAME      make a folder           mv FROM TO      move or rename one
  rm NAME         delete a file (it's gone for good)
  date            the date and time       df              the disks' free space

Finding the rest:

  man             every command, a line each
  man ls          all about one of them
  man -k disk     those that have to do with a word

Your files are kept on the SD card, /sd/0; /ram is emptied when the power goes.
Up and Down bring back lines typed before.  Ctrl-C stops a command.
```

It takes no arguments. For help with one command, use `man` and its name.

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
0:/> hybase -m /sd/0/school.hdb
/db/school
0:/> hybase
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
0:/> kill 99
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
0:/> label s
SRAM
0:/> label s scratch
0:/> label s
scratch
```

## ls: list files

```text
ls [-ldUtSrC1] [name ...]
```

Lists each directory's files, with a `/` after each directory's name, or shows each file. With no name, it lists
the current directory. The names are in alphabetical order, and capital letters don't matter to the order. At the console
they're in columns: read across, then down.

| Option | What it does |
|---|---|
| `-l` | A long listing: a line for each file, with its mode, device, length and time (section 11.2) |
| `-t` | The newest first |
| `-S` | The longest first |
| `-r` | The other way round |
| `-d` | A directory itself, not its files |
| `-1` | One name to a line (a one, not a letter l) |
| `-C` | Columns, even into a file or a pipe |
| `-U` | Unsorted: in the order the directory keeps them |

```session
0:/> ls /rom
bin/    doc/    lib/    README  songs/
0:/> ls -l /rom/lib/shell
--r--r--r-- fx       14 2000-01-01 00:00 /rom/lib/shell
```

`ls -lt` answers a useful question: what did I change last?

<!-- session
echo one >/ram/first
sleep 2
echo twenty-two >/ram/second
-->

```session
0:/> ls -lt /ram
--rw-rw-rw- fr       11 2026-10-12 09:41 second
--rw-rw-rw- fr        4 2026-10-12 09:41 first
d-rw-rw-rw- fr        0 2026-10-12 09:41 bin
d-rw-rw-rw- fr        0 2026-10-12 09:41 lib
```

Into a pipe or a file, `ls` writes one name to a line, because that's what the next program wants. So `ls | wc -l` counts the
files.

## man: a command's page in the reference

```text
man [name ...]
man -k word
```

Shows a command's entry from Chapter 2 of the *Technical Reference*, so you can look up its options without the book.
At `--more--`, any key shows the next screenful, and <kbd>Q</kbd> stops.

| Option | What it does |
|---|---|
| `-k` *word* | List the commands with this word in their name or in the line about them |

```session
0:/> man -k disk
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
0:/> mkdir -p /ram/a/b/c
0:/> ls /ram/a/b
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
0:/> mkfs s
0:/> df
disk  kind   size        free        label
0     sdhc   16380 KB    12652 KB    HYDRA-16
x     rom    591 KB      5 KB        ROM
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
0:/> mods
bank   type     name
  4+11 program  init
 37    library  clib
  4+30 library  toollib
  2- 4 driver   cons
  5- 6 boot     storage
 35    boot     kdev
  0+0A driver   snd
 40    driver   vid
 38    program  rc
  7- 8 program  play
 34    program  forth
  9-13 program  basic
 14-21 program  hylang
 22-23 library  hysnap
 41    library  hywire
 24-25 program  native
 26-27 library  numbers
 28-29 library  math
 36    library  asm
 42    library  idml
 39    library  layout
  0+36 program  textsurf
 30-31 program  surf
 43    library  sha
 32-33 driver   hybase
  0+34 library  unpack
```

`clib` is a library for programs written in the language C, as some of the tools and samples are. `toollib` is what the tools in
`/rom/bin` share. The last one is a library too. `unpack` unpacks code that a program keeps packed in a file, straight into the
program's RAM banks. `hybase` is the driver for databases (Chapter 29). It isn't started until you ask for it, with
`hybase` or `start hybase`. A game's own code isn't listed. It's on the game ROM chip, in banks 96 and up (section
4.4), and that chip keeps its own list of it. This book doesn't cover it.

## more: a screen at a time

```text
more [file ...]
```

Shows each file, or its standard input, one screenful at a time. At the bottom of each screenful it shows `--more--`, and waits
for a key. You don't press <kbd>RETURN</kbd> after it:

| Key | What it does |
|---|---|
| <kbd>SPACE</kbd>, <kbd>RETURN</kbd> or <kbd>PAGE DOWN</kbd> | Go on a screenful |
| <kbd>B</kbd> or <kbd>PAGE UP</kbd> | Go back a screenful |
| <kbd>↓</kbd> or <kbd>J</kbd>, <kbd>↑</kbd> or <kbd>K</kbd> | Go on a line, or back a line |
| <kbd>HOME</kbd> or <kbd>G</kbd>, <kbd>END</kbd> or <kbd>SHIFT</kbd>-<kbd>G</kbd> | Go to the start, or to the end |
| <kbd>/</kbd>, then a word and <kbd>RETURN</kbd> | Find the next line with the word in it. The word is a pattern, as `grep`'s are |
| <kbd>N</kbd> | Find it again, further on |
| <kbd>H</kbd> | Show the keys |
| <kbd>Q</kbd> | Stop |

<figure>
<img src="figures/cmd-more.svg" alt="The first 23 programs in /rom/bin, then --more--">
<figcaption>Figure 13-4. <code>ls /rom/bin | more</code></figcaption>
</figure>

`more` stops by itself after the last line. If you jumped to the end, it shows `--end--` and waits, so that you can go
back.

## mv: move or rename

```text
mv [-iv] from to
mv [-iv] from ... dir
```

Moves a file or a directory to *to*, or gives it that new name. If the last name is a directory, it moves them into
it. A file moved within the same directory is just **renamed**.

| Option | What it does |
|---|---|
| `-i` | Ask before replacing a file |
| `-v` | Print each name as it's moved |

```session
0:/> echo hello >/ram/old
0:/> mv /ram/old /ram/new
0:/> cat /ram/new
hello
```

A directory moves with everything in it, even to another disk. `mv` copies all of it first, and removes the old one only
when the copy is complete. So if the new disk is too full, you still have the original:

```session
0:/> mkdir /ram/club
0:/> echo tea >/ram/club/drinks
0:/> mv /ram/club /sram
0:/> cat /sram/club/drinks
tea
```

`mv` won't replace a directory. If there's one of the same name already, it says `already exists`.

## native: compile hylang's native functions

```text
native [-c] [-o saved] file ...
```

Turns files of native functions, written in hylang, into machine code (section 24.17). hylang's `native-load` does this for you, so you
may never need the command. It's useful for finding mistakes without running anything.

| Option | What it does |
|---|---|
| `-c` | Put in the checks, as `(native-mode :check)` does |
| `-o` *saved* | Keep the code in that file. Without it, `native count.hl` keeps it in `count.nat` |

```session
0:/> native -o /ram/count.nat /sd/0/sample/hylang/count.hl
native: compiling /sd/0/sample/hylang/count.hl ...
/ram/count.nat: functions 4, buffers 3, banks 1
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
0:/> new-window edit /ram/notes
```

## ns: show the namespace

```text
ns [task]
```

Shows the namespace of a task, or of this shell, as the `bind` and `mount` commands that would build it (section
11.8).

## play: play a song

```text
play [-l] song ...
play song n
play -o score.mml song.zsm
play [-lx] -m channel mml ...
play [-lx] -c channel notes ...
```

Plays a song on the sound chips. *song* can be a ZSM file, a score in MML, or a WAV file. ZSM is the music format
of the Commander X16, and music programs like Furnace can make it. MML is the Hydra's music language. A WAV file
needs a Vera X. After several songs' names, it plays them one after another.

| Option | What it does |
|---|---|
| `-l` | Play the song, or all the songs, again and again, until you press <kbd>CTRL</kbd>-<kbd>C</kbd> |
| *n* | Play the song's repeating part *n* more times |
| `-o` | Turn an MML score into a ZSM file, instead of playing it |
| `-m` *channel* | Play a line of MML on one channel |
| `-c` *channel* | Play a chord: a note on each channel from *channel* on |
| `-x` | Use the Commander X16's version of MML |

```text
0:/> play /rom/songs/scom.zsm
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
0:/> ps -a
task  state   parent     cpu group  name
   0  ready   -         17.9     0  kernel
   1  ready   -          0.2     1  forth -l
   2  event   -          0.2     2  forth -l
  10  sleep   -          0.3    10  cons screen
  11  event   -          0.1    11  cons serial
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.6    15  storage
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
0:/> cd /rom/lib
/rom/lib> pwd
/rom/lib
```

## rc: the shell

```text
rc [-l] [-i] [-c command | file [arg ...]]
```

Starts the rc shell. Chapter 10 is all about it.

## reboot: start the Hydra again

```text
reboot
```

Starts the Hydra again, just as the reset button does. It doesn't ask first. Every program stops where it is, at both
consoles, so save your work before you type it. `/ram` and `/sram` are empty afterward. What's on the SD card is safe.

```text
0:/> reboot
reboot: the system starts again
```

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
0:/> mkdir -p /ram/junk/more
0:/> echo rubbish >/ram/junk/more/file
0:/> rm /ram/junk
rm: /ram/junk: directory not empty
0:/> rm -r /ram/junk
```

## rmdir: remove directories

```text
rmdir dir ...
```

Removes each directory, which must be empty.

```session
0:/> mkdir /ram/x
0:/> rmdir /ram/x
```

## scom: a song

```text
scom [-l | n]
```

Plays a short tune, the first song the Hydra ever played. With `-l` it plays until you press
<kbd>CTRL</kbd>-<kbd>C</kbd>. It's a script: look at it with `cat /bin/scom`.

## sed: edit text on its way past

```text
sed [-in] script [file ...]
```

Reads the files, or its standard input, a line at a time, changes each line as the *script* says, and prints it. The
files themselves stay as they are, unless you use `-i`.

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
0:/> sed 's/an/AN/g' /ram/fruits
apple
cherry
bANANa
apple
0:/> sed 's/^/a ripe /' /ram/fruits | head -2
a ripe apple
a ripe cherry
0:/> sed '/apple/d' /ram/fruits
cherry
banana
0:/> sed -n '2,3p' /ram/fruits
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

With `-i`, `sed` prints nothing, and changes the files themselves. That's how to change one word in twenty files at once:
`sed -i 's/colour/color/g' *.txt`. Try the script without `-i` first, and look at what it prints, because there's no undo.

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
0:/> seq 0 5 15
0
5
10
15
```

In rc, it makes a loop that counts (section 10.11): `` for(i in `{seq 10}) echo $i ``.

## setup: the Hydra's settings

```text
setup
setup name value
setup -l
```

On its own, `setup` shows a menu of the settings people change most: the clock, the shell, the size and colours of the
text, the volume and more. They're kept on the SD card, so they're the same each time the Hydra starts.

<figure>
<img src="figures/cmd-setup.svg" alt="The setup menu: nine settings, a line each, with the keys listed below them">
<figcaption>Figure 13-5. The <code>setup</code> menu, with the text's size chosen.</figcaption>
</figure>

| Key | What it does |
|---|---|
| <kbd>UP</kbd>, <kbd>DOWN</kbd> | Choose a setting |
| <kbd>LEFT</kbd>, <kbd>RIGHT</kbd> | Change it. You see the change at once, or hear it: the bell rings at each new volume |
| <kbd>RETURN</kbd> | On the first line, type the date, the time or both. On a line that says `Enter: try`, try the new value (below) |
| <kbd>S</kbd> | Keep the settings, and leave |
| <kbd>Q</kbd> | Put them all back as they were, but for the clock, and leave |

The settings, with the names you type to change one without the menu:

| Name | In the menu | Its values |
|---|---|---|
| `time` | Date and time | A date, a time or both: `2026-10-12 09:41` |
| `shell` | Shell | `forth`, `basic`, `hylang` or `rc`: which shell you get the next time one starts (section 10.16) |
| `size` | Text size | `80x60`, `80x30` or `40x30` letters on the Vera X's screen |
| `colours` | Colours | `grey`, `green` or `amber` letters on black, `white` paper with black letters, or `blue` paper |
| `font` | Font | `latin`, or `pc` for the PC's characters |
| `output` | Screen output | `vga`, `ntsc` or `rgb`: the kind of screen that's plugged in |
| `volume` | Volume | 0 to 200. 100 is normal |
| `speed` | Serial speed | `300` to `115200` (section 15.6 lists them) |
| `bar` | Bar | `top`, `bottom` or `off`: the bar with the time (section 12.7). A serial terminal shows none unless you ask for it |

With no Vera X, the four that are about its screen aren't there. `setup -l` lists what's there and how it's set:

```session
0:/> setup volume 50
0:/> setup colours green
0:/> setup -l | tail -8
shell forth
size 80x60
colours green
font latin
output vga
volume 50
speed 9600
bar top
```

**The two that ask.** A wrong serial speed, or the wrong kind of output, could leave you with a screen you can't read.
So the menu tries these two first, when the change is to the very screen you're looking at. It asks
`Can you read this?  Press Y.` If you don't press <kbd>Y</kbd> within 30 seconds, the old setting comes back.

> **CAUTION:** `setup speed 115200`, typed as a command, doesn't ask, and nor does `setup output`. The change is made at
> once, and it's kept.

**Where they're kept.** The shell is in `/sd/0/lib/shell`, and the rest are in `/sd/0/lib/settings`. That's a file of
commands, which init runs each time the Hydra starts (section 9.4). It has only the settings that you've changed. You
can add lines of your own, and `setup` leaves them alone:

```session
0:/> setup volume 50
0:/> cat /sd/0/lib/settings
# The Hydra's settings: setup writes this, and init runs it at each boot.
echo volume 50 >[2]/dev/null >'#a/sndctl'
```

With no card in the Hydra, the settings last until it's reset, and `setup` says so.

**If you can't read anything after a reset**, set your terminal program to 9600 baud and hold <kbd>S</kbd> down on its
keyboard while the Hydra starts. The settings file isn't run, and you can put right what's in it with `setup`.

## sheet: a small spreadsheet

```text
sheet [file]
sheet -p file [cell=text ...]
sheet -c file [cell=text ...]
```

A **spreadsheet** is a grid of boxes, called **cells**. You put text and numbers in some of them, and **formulas** in others.
A formula works something out from other cells. When you change a number, every formula that depends on it is worked out again.

Each column has a letter and each row a number, so the cell at the top left is `A1`. There are 52 columns, `A` to `AZ`,
and 999 rows. Like `fm`, `sheet` is on the sample SD card, as `/sd/0/bin/sheet`, and not in the ROM. To have it on another
card, copy the directory `/sd/0/lib/sheet` to that card's `lib` too. The rest of the program is in there.

<figure>
<img src="figures/cmd-sheet.svg" alt="A grid with a list of things to buy, their prices and how many, and the cost of each. The last cell, the total, is chosen, and its formula is at the top">
<figcaption>Figure 13-6. <code>sheet budget.sht</code>. The chosen cell shows 31.88, and the top line shows the formula in it.</figcaption>
</figure>

To fill in a cell, choose it with the arrow keys and type. What you type appears on the top line until you finish it:

| Key | What it does |
|---|---|
| <kbd>RETURN</kbd> | Keep what you typed, and go down. After <kbd>TAB</kbd>s, go to the next row, in the column where you began |
| <kbd>TAB</kbd> | Keep it, and go right |
| <kbd>ESC</kbd> | Leave the cell as it was |
| <kbd>RETURN</kbd> or <kbd>F2</kbd>, before you type | Change what's in the cell |
| <kbd>DELETE</kbd> | Empty the cell |
| The arrows, <kbd>PAGE UP</kbd>, <kbd>PAGE DOWN</kbd>, <kbd>HOME</kbd>, <kbd>END</kbd> | Move around |
| <kbd>CTRL</kbd>-<kbd>Z</kbd> | Undo your last change. Press it again for the one before, as far back as when you opened the sheet |
| <kbd>CTRL</kbd>-<kbd>Y</kbd> | Redo: make the change again after all |
| <kbd>CTRL</kbd>-<kbd>S</kbd> | Save |
| <kbd>CTRL</kbd>-<kbd>O</kbd> | Save under another name |
| <kbd>/</kbd> | Open the menu (below) |
| <kbd>CTRL</kbd>-<kbd>X</kbd> | Quit. If you've changed something, it asks whether to save it first |
| <kbd>?</kbd> | Show the keys and the formulas, on one screen |

**A formula starts with `=`.** It's an expression like `calc`'s, with cells in it: `=B2*C2`. `calc`'s functions work too, and
these are for sheets:

| Formula | What it comes to |
|---|---|
| `=sum(D2:D4)` | The sum of a **block** of cells, from D2 to D4 |
| `=average(B2:B9)`, `=min(B2:B9)`, `=max(B2:B9)`, `=count(B2:B9)` | The average, the smallest, the biggest, and how many numbers there are |
| `=if(B2 > 10, "many", "few")` | One answer or the other. `=` `<>` `<` `>` `<=` `>=` compare. `and(B2 > 1, C2 > 1)`, `or(...)` and `not(...)` join comparisons |
| `=round(B2*1.05, 2)` | B2 and 5% more, rounded to two places |

To have text that looks like a number or a formula, put a `'` in front: `'2026`.

When a formula can't be worked out, the cell says why: `#div0` if it divides by 0, `#circle` if it depends on itself, `#text` if
it does a sum with text, `#name` if there's no such function, `#formula` if it can't be read, `#num` if there's no answer, `#big`
if the number is too long, and `#ref` if a cell that it needs has been taken out of the sheet.

**The menu** opens at the bottom of the screen when you press <kbd>/</kbd>. The first letter of each word is its key:

| Menu | What it does |
|---|---|
| **Open** | Open another sheet in place of this one. If you've changed something, it asks whether to save it first |
| **Save** | Save the sheet |
| **Copy** | Copy a block: move to its last cell and press <kbd>RETURN</kbd>, then move to where the copy goes and press <kbd>RETURN</kbd> |
| **Fill** | Copy the first row of a block into all the rows under it. In a block one row high, the first cell is copied to the right |
| **Insert** | Put in new rows or columns, before the chosen cell. It asks which, and how many |
| **Delete** | Take out rows or columns, starting with the chosen cell's. Or choose **Block**, to empty a block of cells |
| **Undo**, **Redo** | The same as <kbd>CTRL</kbd>-<kbd>Z</kbd> and <kbd>CTRL</kbd>-<kbd>Y</kbd> |
| **Width** | Set how wide the column is, from 3 to 99 letters |
| **Places** | Set how many decimals the column shows, from 0 to 9, or `all` |
| **Go to** | Go to a cell that you name |
| **Quit** | Quit |

A block starts at the cell that's chosen when you open the menu, so choose its top left cell first. <kbd>ESC</kbd> gets you
out of the menu, or out of anything that it asks.

**Fill saves the most typing.** In the sheet in the picture, each row's cost is its price times its number. You only need to type the first
formula, `=B2*C2` in D2. Then go back to D2, press <kbd>/</kbd> and <kbd>F</kbd>, go down to D4, and press <kbd>RETURN</kbd>. D3 is
now `=B3*C3`, and D4 is `=B4*C4`.

That works because **the cells in a formula move when it's copied**. One row down, `B2` becomes `B3`. When you want a formula to
keep to one cell, such as a tax rate that every row uses, put a `$` before its letter and its number. `$F$1` is still `$F$1` in
every copy.

It's different when you put rows or columns in, or take them out. Then **every formula changes so that it still means the same
cells**. If you put a new row in the middle of the shopping list, the total `=sum(D2:D4)` becomes `=sum(D2:D5)`.

**The numbers are exact**, as they are everywhere on the Hydra (Chapter 20). A cell may show `0.333333333333`, but it holds a third,
and three of them make exactly 1.

**A sheet's file is plain text**, with one cell to a line, so `edit`, `grep` or a program of your own can read it or make one.
A line like `width A 14` is a column's **Width** from the menu, and `format B 2` is its **Places**. Two places make prices line up.
This is the file of the sheet in the picture:

<!-- listing samples/budget.sht -->

```text
# sheet 1
width A 14
format B 2
format D 2
A1 Item
B1 Price
C1 Number
D1 Cost
A2 Pencils
B2 0.25
C2 30
D2 =B2*C2
A3 Paper
B3 4.99
C3 2
D3 =B3*C3
A4 Card
B4 1.20
C4 12
D4 =B4*C4
A5 Total
D5 =sum(D2:D4)
```

**`sheet -p`** doesn't open the grid. It prints what the cells come to, with a tab between two cells, so a script or a pipe can
use them. You can change cells after the file's name, to ask "what if?". The file itself isn't changed:

<!-- session
mkdir /sd/0/team
cd /sd/0/team
!file samples/budget.sht
-->

```session
0:/team> sheet -p budget.sht
Item    Price   Number  Cost
Pencils 0.25    30      7.50
Paper   4.99    2       9.98
Card    1.20    12      14.40
Total                   31.88
0:/team> sheet -p budget.sht B2=0.30
Item    Price   Number  Cost
Pencils 0.30    30      9.00
Paper   4.99    2       9.98
Card    1.20    12      14.40
Total                   33.38
0:/team> sheet -p budget.sht B2=0.30 | tail -1
Total                   33.38
```

If a change has spaces or any of the shell's own characters in it, put quotes around it: `'D5==sum(D2:D3)'`.

**To share a sheet with a PC**, use a **CSV** file. The letters stand for *comma-separated values*. It's plain text, with a line for
each row and commas between the cells, and every spreadsheet program can read it. `sheet` can tell one by its name, which
ends in `.csv`.

`sheet budget.csv` opens one. To make one, press <kbd>CTRL</kbd>-<kbd>O</kbd> and give a name that ends in `.csv`. If the sheet
has formulas, `sheet` asks what to save: <kbd>F</kbd> for the formulas, or <kbd>V</kbd> for the values that they come to. The CSV file is
only a copy. Your sheet keeps its own name, and the next save goes to it. The columns' widths aren't in the CSV file.

`sheet -c` is like `sheet -p`, but prints CSV, always with the values. So this makes a file for the PC without opening the grid:

```session
0:/> sheet -c budget.sht >budget.csv
sheet: budget.sht: not found
0:/> cat budget.csv
```

Section 11.9 shows how to get the file to the PC.

When `sheet` reads a PC's file, it understands the ways that PCs write numbers:

| In the CSV file | In the sheet |
|---|---|
| `$1,234.56` | 1234.56 |
| `(5.00)`, which is how accountants write a minus | -5 |
| `12%` | 0.12 |
| `02134`, `3/4` | The same, as text. It may be a phone number, or a date |

Cells can be separated by semicolons or tabs in place of commas. A letter that the Hydra doesn't have turns into a `?`.

If the power goes while `sheet` is saving, you still have the old sheet or the new one, and never half of one.

## slay: stop a program by its name

```text
slay [-i] name ...
```

Like `kill`, but stops every task running a program of that name. If you share the Hydra, that means the other seat's
too (section 8.12).

```session
0:/> sleep 30 &
0:/> slay sleep
```

## sleep: wait

```text
sleep seconds
```

Does nothing for that many seconds, which can be a part of one, as in `sleep 0.5`. <kbd>CTRL</kbd>-<kbd>C</kbd> ends it sooner.
It's useful in scripts, and for trying out background tasks.

## sort: sort lines

```text
sort [-bfnru] [-k N[,M]] [-t C] [-o out] [file ...]
```

Prints the lines of the files, or of its standard input, in order.

| Option | What it does |
|---|---|
| `-n` | Sort by the number each line starts with |
| `-f` | Treat capital and small letters the same |
| `-b` | Ignore spaces at the start of the lines |
| `-r` | Sort the other way round |
| `-u` | Print each different line only once |
| `-k` *N* | Sort by the line's words from the *N*th on, and not from its start. `-k` *N*`,`*M* stops at the *M*th |
| `-t` *C* | For `-k`, words are separated by the character *C*, and not by spaces |
| `-o` *out* | Write to the file *out*, which can be the one that's being sorted |

```session
0:/> echo 10 >/ram/n
0:/> echo 9 >>/ram/n
0:/> echo 100 >>/ram/n
0:/> sort /ram/n
10
100
9
0:/> sort -n /ram/n
9
10
100
```

Without `-n`, `sort` compares the lines letter by letter. So `100` comes before `9`, just as "ab" comes before "b"
in a dictionary.

`-k` sorts a table by one of its columns. Here are three scores, with the best first:

<!-- session
echo Ann 9 >/ram/scores
echo Bob 12 >>/ram/scores
echo Cat 7 >>/ram/scores
-->

```session
0:/> sort -nr -k 2 /ram/scores
Bob 12
Ann 9
Cat 7
```

It can sort about 5,300 lines at a time. With more, it says `too big`, and prints nothing.

## start: start a driver

```text
start driver [argument ...]
```

Starts one of the drivers in the paged ROM (`mods` lists them), in a task of its own, and waits until it's ready.
The Hydra's boot script, `/lib/boot`, is mostly `start` lines (section 9.4). `cons` needs an argument to say which
console it is: `serial` or `screen`.

If the driver can't be started, `start` says why:

```session
0:/> start snd
start: snd: already exists
0:/> start vid
start: vid: busy
```

Both drivers are running already. On a Hydra with no Vera X, `start vid` says `no such device`.

## sum: has it changed?

```text
sum [file ...]
sum -c [list ...]
```

Works out a **checksum** for each file. That's a number made from every byte in it, printed as eight hex digits, with the
file's length and name after it. Change one letter, and the checksum is different. So two files with the same checksum and
length are almost certainly the same, even if one is on the Hydra and the other on a PC. (It's a CRC-32, which programs for
`.zip` files on a PC show too.)

Keep the sums in a file, and `sum -c` tells you later which files are still as they were:

<!-- session
echo tea >/ram/drinks
echo cake >/ram/food
cd /ram
-->

```session
/ram> sum drinks food
173652e4         4 drinks
27f738db         5 food
/ram> sum drinks food >sums
/ram> echo biscuits >>food
/ram> sum -c sums
drinks: ok
food: differs
```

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
0:/> surf
surf: this isn't the Vera X's screen: run it there, or textsurf here
```

## tail: the last lines

```text
tail [-N | +N] [-f] [file]
```

Prints the last 10 lines of the file, or of its standard input. `-`*N* prints the last *N*, as in `tail -20`. `+`*N* prints
from line *N* to the end, so `tail +2` leaves out the first line. You can write those `-n 20` and `-n +2` too.

| Option | What it does |
|---|---|
| `-f` | Then go on, and show whatever's added to the end of the file, until you press <kbd>CTRL</kbd>-<kbd>C</kbd> |

`-f` is for watching a file that another program is writing, such as a log.

<!-- session
echo apple >/ram/fruits
echo cherry >>/ram/fruits
echo banana >>/ram/fruits
echo apple >>/ram/fruits
-->

```session
0:/> tail -2 /ram/fruits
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
0:/> cd /ram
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
0:/> ls /rom/bin | tee /ram/progs | wc -l
     73
0:/> head -2 /ram/progs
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

## time: how long does it take?

```text
time command [argument ...]
```

Runs the command, and then says how many seconds it took, from asking for it to its end:

```session
0:/> time sleep 0.5
0.54 s
```

It times a program or a script. The shell's own commands, such as `cd`, aren't programs, so `time cd` says `not found`. To time
several commands together, or one of the shell's own, give them to rc: `time rc -c 'ls /rom | wc -l'`.

## top: the busiest tasks

```text
top
```

Shows the tasks every second, with how much of the processor each one used in that second. Press
<kbd>CTRL</kbd>-<kbd>C</kbd> to stop it.

<figure>
<img src="figures/cmd-top.svg" alt="top's list of the tasks, with each one's share of the processor">
<figcaption>Figure 13-7. <code>top</code>. The kernel's share is mostly the idle task: time when nothing needed the processor.</figcaption>
</figure>

## touch: make a file, or change its time

```text
touch name ...
```

Makes each file, empty, if it isn't there. If it is there, `touch` sets its time to now.

```session
0:/> touch /ram/empty
0:/> ls -l /ram/empty
--rw-rw-rw- fr        0 2026-10-12 09:41 /ram/empty
```

## tr: change characters

```text
tr [-cds] set1 [set2]
```

Copies its standard input to its standard output, and changes characters on the way. Each character that's in *set1* becomes
the one at the same place in *set2*. `a-z` stands for all the letters from a to z, so this makes capitals:

```session
0:/> echo Hello, Hydra | tr a-z A-Z
HELLO, HYDRA
0:/> echo Hello, Hydra | tr -d aeiou
Hll, Hydr
```

| Option | What it does |
|---|---|
| `-d` | Leave out the characters in *set1* |
| `-s` | **S**queeze: where one of the characters comes several times in a row, print it once |
| `-c` | Use every character that is*n't* in *set1* |

In a set, `\n` is a new line and `\t` a tab. So `tr -s ' ' '\n'` puts each word of a text on a line of its own. `man tr` has the
rest. Put a set in quotes if it has any of the shell's special characters in it.

## uniq: remove repeats

```text
uniq [-cdu] [file]
```

Prints the lines of the file, or of its standard input, but prints each run of the same line only once. It's
usually used after `sort`, which puts the same lines together.

| Option | What it does |
|---|---|
| `-c` | Print how many times each line came, before it |
| `-d` | Print only the lines that were repeated |
| `-u` | Print only the lines that weren't |

<!-- session
echo apple >/ram/fruits
echo cherry >>/ram/fruits
echo banana >>/ram/fruits
echo apple >>/ram/fruits
-->

```session
0:/> sort /ram/fruits | uniq -c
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
0:/> walk /rom | grep '\.zsm$'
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
0:/> wc /ram/fruits
      4       4      26 /ram/fruits
0:/> wc -l /ram/fruits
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
0:/> walk /rom/lib/forth | grep '\.fs$' | xargs wc -l | tail -1
   1095 total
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
0:/> xd /ram/fruits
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

Makes *dir* the current directory. With no *dir*, it goes to `$home`, or to `/` if `$home` isn't set. The Hydra sets
`$home` as it starts, to `/sd/0`, or to `/ram` if there's no SD card.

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
0:/> rc
% exec echo replaced
replaced
0:/>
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
