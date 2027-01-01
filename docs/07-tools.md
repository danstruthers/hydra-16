# 7. The tools

The programs in `/bin`: the core tools in Plan 9's way, the editors, the task tools, the debugger, the assembler and
disassembler, and the system's.  They're on the ROM disk (`/rom/bin`), most 3K to 4K, which keeps them in 1K clusters,
where a module of the paged ROM took a bank.  Most are **bank programs** ([the kernel](03-base/kernel.md#bank-programs)):
a command at rc's or HyForth's prompt runs one in the shell's own task, from a RAM bank of the shell's where it stays
loaded, so it starts at once the next time and takes no task; in a pipeline or the background it gets a task of its
own, as any program does.  `as`, `new-window` and `tail` are bank programs that always get a task of their own (`as`'s
library and `tail` use the task's RAM, `new-window` changes the environment); `ed`, `edit`, `dis`, `db`, `cal`, `calc`, `file`, `grep`,
`more`, `sed`, `setup`, `sort`, `sum`, `diff`, `fat`, `start`, `time`, `tr`, `exportfs` and `bankrun` are RAM programs, read into their task's RAM as they start (about
50 ms for one of 2.4K, at 3.58 MHz).  `edit`, `more`, `diff`, `grep`, `calc`, `fat`, `dis`, `db`, `sed` and `setup` are kept compressed on the ROM disk, and start some 10 ms later for each
K of them.  The assembly tools share their common code, [`toollib`](09-programming/assembly.md#the-tools-library), which is in the paged ROM once.  The paged ROM keeps what must run in place (the drivers, init, rc, the languages, `play`;
`/dev/mod/NAME`, bound into `/bin` by `#m/bin`).  `/bin` is a union, so a program of your own in `/ram/bin`,
`/sram/bin` or a card's `/bin` comes before the ROM's of the same name.

## How they behave

They behave as Plan 9's do:

* Flags come first (`ls -l`, `-abc` together), then names.  A tool that reads files reads fd 0 when it's given none, so
  each works in a pipeline (`cat f | wc`).
* A name that fails is said on fd 2 as `tool: name: why` (`ls: /none: not found`), the rest go on, and the tool ends
  with code 1.  A bad flag or too few names is `usage: ...`, and the status `usage` (but `rm`, `mkdir`, `rmdir` and `touch`
  with no names do nothing, and say nothing).
* `$status` after a tool is its exit message, or its code; empty or `0` is success.
* A tool that can't write its output says so (`cat: write error: disk full`) and ends with the status `write error`.  When
  it's a pipe whose reader has ended, as in `walk / | head`, it ends the same way but says nothing.

Every tool runs the same way at rc's prompt and at HyForth's.  At HyForth's prompt, a tool whose name is also a Forth
word needs a `%` before it (`% free` when `memory.fl`'s `free` is loaded).

## Contents

1. [Files and text](#files-and-text)
2. [The editors: edit and ed](#the-editors-edit-and-ed)
3. [Tasks](#tasks)
4. [db: the debugger](#db-the-debugger)
5. [as: the assembler](#as-the-assembler)
6. [dis: the disassembler](#dis-the-disassembler)
7. [The system](#the-system)
8. [Others](#others)

`man NAME` shows a tool's entry in the *Technical Reference*, and `man -k WORD` finds one ([others](#others)).

The disks' tools (`df`, `mkfs`, `fsck`, `label`) are in [storage](04-drivers/storage.md#the-tools), and `play` in
[sound](04-drivers/sound.md#play-songs-scores-and-wav-files).

---

## Files and text

| Tool | What it does |
| :--- | :----------- |
| `ls [-ldUtSrC1] [name ...]` | A directory's entries, sorted by name (either case), a `/` after a directory's; a file's own name.  At a console in columns, across then down; into a pipe or a file, a line each.  `-1`: a line each; `-C`: columns, wherever it goes.  `-t`: the newest first; `-S`: the longest first; `-r`: the other way round; `-U`: the directory's own order (as `/db`'s folders are in any case, unless `-t`, `-S` or `-r` is given).  `-l`: the mode, the device letter and instance, the length, the time, the name: `--rw-rw-rw- fr       13 2000-01-01 00:00 a` (`-z...`: compressed).  `-d`: a directory itself, not its entries.  None: the current directory |
| `cat [file ...]` | Each file to fd 1 (none: fd 0) |
| `cp [-riuv] from to`, `cp [-riuv] from ... dir` | Each file copied to a file made (one there already is emptied first), or into a directory by its own name.  `-r`: a directory's whole tree.  `-i`: `replace NAME?` asked at the console first; `-u`: only one that isn't there, or is newer, or of another length; `-v`: each said, `a/x -> b/x`.  A file isn't copied onto itself, nor a directory into itself |
| `mv [-iv] from to`, `mv [-iv] from ... dir` | Moved, or renamed: in its own directory a rename (a file there by the new name is replaced in one step: if the power goes, the name has the old file or the new, whole); to another, or another disk, copied, a directory with its whole tree, and only when all of it is, the original removed.  A directory isn't put in another's place (`already exists`) nor in itself, and a disk's root, or a directory with something mounted in it, isn't removed.  `-i`, `-v`: as `cp`'s |
| `rm [-rf] name ...` | Each file removed, or empty directory.  `-r`: a directory's tree too, the deepest first; `-f`: quiet about what can't be.  `-r` keeps to its tree: a disk's root (`/ram`, `/sd/0`), or anything mounted or bound, given or inside the tree, is said and kept, with `-f` too |
| `mkdir [-p] dir ...` | Each directory made.  `-p`: the directories it's in too, as needed, and no complaint about one there (each looked for first, so a mount point, as `/sram` or a card's `/sd/0`, counts as there) |
| `rmdir dir ...` | Each empty directory removed |
| `fm [folder [folder]]` | A file manager, on the SD card (`/sd/0/bin/fm`), not in the ROM: two folders side by side (one, under 70 columns), their files copied, moved, renamed, removed, viewed, edited and run by a key each (`h`: them; a `.sht` or `.csv` file opens in `sheet`), by way of `cp`, `mv`, `rm`, `fat`, `more` and `edit`.  It asks before it removes or replaces, but for `p`, to a PC's card.  A folder's first 4,080 entries at most ([its plan](design/plans/FM.md)) |
| `sheet [file]`, `sheet -p file [cell=text ...]`, `sheet -c file [cell=text ...]` | A spreadsheet, on the SD card (`/sd/0/bin/sheet`, and the rest of it in `/sd/0/lib/sheet`, which goes with it to another card), not in the ROM: 52 columns by 999 rows of text, exact numbers and formulas (`calc`'s, with cells, `sum(B2:B9)`, `average`, `min`, `max`, `count`, `if`, comparisons).  Typed into on the screen (`?`: the keys; `/`: the menu: open, save, copy, fill, insert, delete, undo, redo, width, places, go to, quit; Ctrl-Z and Ctrl-Y: undo and redo); `-p`: what the cells come to on fd 1, a row a line with tabs between, after the changes given (some 1,100 characters of them), the file left alone; `-c`: the same as CSV.  Its file is text, a cell a line, and `width A 14` and `format B 2` for columns.  A file named `.csv` is a PC's spreadsheet's, to open or to save: commas, semicolons or tabs, UTF-8 or Latin-1 ([its plan](design/plans/SHEET.md)) |
| `touch name ...` | Each file made empty if it isn't there, or its time changed if it is |
| `du [-as] [name ...]` | The kilobytes each tree takes (its files' lengths rounded up to whole KB), a line a directory, the deepest first; `-a`: a line a file too; `-s`: each name's total alone |
| `pwd` | The current directory |
| `cmp file1 file2` | Compared byte by byte: the first that differs said (`file1 file2 differ: byte 5`), or nothing, and the status |
| `compress [-d] name ...`, `compress [-d] <in >out` | Each file compressed in place, by way of `compress.tmp` beside it, and used as before; a directory: all in it, and marked, so what's made there later is.  `-d`: undone.  With no names, fd 0 packed to fd 1 as a compressed stream (`-d`: unpacked, to its end mark), as `hydra-os/pc/compress.js` does on the PC; a stream kept in a compressed file: `cat file \| compress -d` ([COMPRESS.md](design/plans/COMPRESS.md)) |
| `diff [-bqr] file1 file2` | What's different, line by line, as Unix's `diff` says it (`2c2`, `<`, `>`): the changes that make file2 of file1.  `-b`: runs of blanks alike; `-q`: only that they differ; `-r`: two directories, their trees.  Status `differ` if they do.  At most 16,384 lines a file from the first difference on |
| `walk [-df] [name ...]` | Every path in a directory's tree, a line each: `walk /pc \| grep '\.fs$'` finds files.  `-d`: directories only; `-f`: only the rest |
| `tar c\|x\|t[v][f file] [name ...]` | Many files as one, a PC's ustar format: made, taken out into the current directory, or listed (`v`: each name said).  It reads GNU's and pax's long names; not compressed ones.  Without `f`, fd 0 and 1 |
| `sum [file ...]`, `sum -c [list ...]` | Each file's CRC-32 (zip's), length and name; `-c`: the files in a list it made looked at again, each `ok` or `differs`, the status 1 unless all are ok |
| `file name ...` | What each is, from its first 512 bytes: a program, a script, text, a picture, a song, a database, a disk's image ... or `data`.  A device's file isn't read |
| `fat [-l] disk [path ...]`, `fat -c disk path ... to`, `fat -w[v] disk path ... [:folder]`, `fat -m disk folder ...`, `fat -d[r] disk path ...` | A PC's card (FAT12, 16 or 32), listed, read, or copied to the Hydra's disks (`-c`); written (`-w`), folders made (`-m`), files and folders removed (`-d`, `-dr`): [storage](04-drivers/storage.md#a-pcs-card) |

```
0:/> mkdir /ram/notes
0:/> echo first >/ram/notes/a; echo second >>/ram/notes/a
0:/> cp /ram/notes/a /ram/notes/b; ls -l /ram/notes
--rw-rw-rw- fr       13 2000-01-01 00:00 a
--rw-rw-rw- fr       13 2000-01-01 00:00 b
0:/> rm -r /ram/notes
```

### Text

| Tool | What it does |
| :--- | :----------- |
| `echo [-n] [words]` | The words, a space between each, and a new line (`-n`: none) |
| `wc [-lwc] [file ...]` | Lines, words and bytes (`-l`, `-w`, `-c`: only those), a line a file, and a total for several |
| `head [-N \| -n N] [file ...]` | Each file's first N lines (10) |
| `tail [-N \| +N \| -n N \| -n +N] [-f] [file]` | The last N lines (10; the file's last 16K are what it looks at), or from line N on (`+N`); `-f`: then what's added, looked for twice a second, until Ctrl-C |
| `tr [-cds] set1 [set2]` | Fd 0's characters to fd 1, each in set1 made the one at its place in set2 (its last, past its end); `-d`: left out; `-s`: a run of one made one; `-c`: those not in set1.  `a-z`, `\n \t \r \- \NNN`, `[:upper:]` and the like |
| `grep [-chilnrsv] [-e] pattern [file ...]` | The lines that match a regular expression, Plan 9's (`.`, `[a-z]`, `[^a]`, `^`, `$`, `*`, `+`, `?`, `\|`, `( )`): `-c` the count, `-l` the files' names, `-n` with line numbers, `-i` case ignored, `-v` the lines that don't, `-s` no messages, `-h` no file names, `-r` a directory's whole tree (the current one's, none named), but not another disk mounted in it; status `no matches` when none did.  A file that isn't text: only that it matches |
| `sed [-in] [-e script] [-f file] [script] [file ...]` | Lines changed on their way by a script, as Unix's `sed`: `s/re/text/` (`g`, a number, `p`, `i`), `d p q y = a i c n N P D h H g G x { } : b t`, with addresses (`3`, `$`, `/re/`, `a,b`, `!`).  Its expressions are `grep`'s (`lib/regexp`), so `( )` and `+` need no `\`.  Lines of up to 2,047 characters.  `-i`: the files themselves changed, each on its own, by way of `sed.tmp` beside it |
| `sort [-bfnru] [-k N[,M]] [-t C] [-o out] [file ...]` | The lines in order: by bytes; `-n` by the number each starts with; `-f` case folded; `-b` leading blanks ignored; `-r` reversed; `-u` one of each run of equal lines (the first); `-k` by field N to the line's end, or to field M (blanks between them, or `-t`'s character), then by the whole line; `-o` into a file, one of those sorted too.  The text in the task's RAM banks (128K a RAM module), some 5,300 lines at most |
| `uniq [-cdu] [file]` | Each run of the same line once; `-c` with its count; `-d` only those repeated, `-u` only those not |
| `tee [-a] [file ...]` | Fd 0 to fd 1 and to each file (`-a`: added to its end) |
| `xd [file ...]` | Bytes in hex, 16 a line after their offset, then as text: `0000010  68 65 6c 6c 6f 0a    hello.` |
| `more [file ...]` | A screen at a time, whatever the window's size, then `--more--` and a key: space, Enter or PgDn the next, `b` or PgUp the one before, `j` `k` (the arrows) a line, `g` `G` (Home, End) the start and the end, `/word` Enter the next line it's in (`grep`'s patterns, either case) and `n` the one after, `h` the keys, `q` to stop.  Its keys come from the console even when fd 0 is the file.  The text shown is kept in the task's RAM banks, for the way back |
| `clear [-x]` | The terminal cleared, as Unix's `clear`: the cursor at the top left, the screen erased, and the window's scrollback emptied (`ESC [H`, `ESC [2J`, `ESC [3J`); `-x` keeps the scrollback.  The Vera X's bitmap isn't the terminal's: `echo clear >/dev/vid/draw` clears that.  At HyForth's prompt, `lib video`'s `clear` (the bitmap's) shadows it, as BASIC's `CLEAR` does at BASIC's: `% clear` runs the program |
| `ed [file]` | The line editor, ed's way: `p`, `a`, `i`, `c`, `d`, `w [name]`, `q` (twice if the text's changed), `Q`, `h`, with line numbers (`1,5p`, `$`).  Lines are typed after `a`, `i` or `c` until a line of just `.`; Ctrl-C comes back to its `*` prompt |

```
0:/> ls -r /rom/bin | head -3
xmodem
xd
xargs
0:/> grep -n Hydra /rom/README
1:The Hydra-16's ROM disk
5:machine.  It's a HydraFS volume, as a card's is, in the paged ROM's banks after
```

### For scripts

| Tool | What it does |
| :--- | :----------- |
| `time command [argument ...]` | A program or a script run, then how long it took on fd 2 (`1.25 s`, its loading counted); its status.  The shell's own words, or several commands: `time rc -c '...'` |
| `sleep seconds` | Nothing, for so long: `2`, `0.5`, `.25` (hundredths) |
| `test expression` | Is it so?  Its status says: none, or `false`: `if(test -f notes) ...`.  Files: `-e -f -d -s -w`, `a -nt b`, `a -ot b`; words: `a = b`, `a != b`, `-z`, `-n`; whole numbers of 32 bits: `-eq -ne -lt -le -gt -ge`; `!`, `-a`, `-o`, `'(' ')'` |
| `seq [-w] [first [step]] last` | The numbers from first (1) to last, a line each: ``for(i in `{seq 10}) ...``.  `-w`: as wide as each other, with zeros |
| `basename name [ending]`, `basename -d name` | A path's last part, without the ending; `-d`: the directory's part |
| `xargs [-n N] command [argument ...]` | The command run with fd 0's lines as arguments, as many each time as there's room for (1,024 bytes), or N; `{}` says where they go.  Its status is the last failing command's |

rc gives a program no empty words: `test -z $x` with nothing in `x` is `test -z`, which is so; any other question of
nothing isn't.

---

## The editors: edit and ed

`edit [+N] [file ...]` is the screen editor, nano's way (`+N`: the next file at its line N; BASIC's `EDIT` uses
it): what you type goes in at the cursor, and the Ctrl keys and the Meta keys (Esc then a key, or Alt with it:
`M-`) are commands.  The two lines at the bottom name the commonest, and
`^G` shows them all.  Up to 6 files are open at once, each in a buffer of its own; their text is in your task's RAM
banks, so a file can be as big as they are (a few hundred K: `kdev.s`'s 140K reads in some 6 seconds at 3.58 MHz).
A file whose lines end CR LF is written with CR LF again.

| Keys | What they do |
| :--- | :----------- |
| `^O`, `^S` | Save (`^O` asks for the name: Enter keeps it) |
| `^X` | Close the file (if it's changed, saved or not: `y`, `n`); with the last closed, `edit` ends |
| `^R`; `M-,` `M-.` | Open another file; go to the file before, or after |
| `^W`; `M-W`, `M-Q` | Find (letters either case; round from the other end if need be); find again, find backwards |
| `M-R` | Replace: each match shown, `y` yes, `n` no, `a` all the rest |
| `M-G` | Go to a line (`$`: the last) |
| `^K`, `M-6`, `^U` | Cut the line (`^K` again: the next joins it in the cut buffer), copy it, paste (into any file); with the mark set (`M-A`), the block from the mark to the cursor |
| `M-U`, `M-E` | Undo, redo (a line typed, a cut, a paste: one step each) |
| the arrows, Home, End, PgUp, PgDn | Move (and `^B` `^F` `^P` `^N`, `^A` `^E`, `^Y` `^V`); `M-\` and `M-/` the text's start and end |
| Backspace; Del, `^D` | Rub out; delete |
| `M-I`, `M-X`, `^L` | Auto-indent on and off; the help lines off and on; the screen drawn again |

Ctrl-C does nothing in `edit` (it's the console's interrupt), and `^\` and `^]` never reach a program, so nano's keys
there are Meta keys here.  The screen is the window's size (`consctl`'s; with no console `$COLUMNS` and `$LINES`, else 80 by 24), and `edit` draws itself again as it changes.  `ed` is
the line editor ([text](#text)), for scripts and a terminal without a screen.

---

## Tasks

| Tool | What it does |
| :--- | :----------- |
| `ps [-a]` | The tasks in use: number, state, parent, CPU time (seconds, to a tenth), note group, name; `-a`: their arguments too.  A stopped task's state is `stopped` |
| `top` | The same each second, with the CPU each took in it, the screen drawn again; Ctrl-C ends it |
| `kill [-i] task ...` | Each task (its number) ended with the kill note, which nothing catches; `-i`: interrupted instead (Ctrl-C's note), which a program may catch |
| `slay [-i] name ...` | Each task running a program of that name, as `kill` |
| `start driver [argument ...]` | A driver of the paged ROM started in a task of its own (`mods` lists them), its devices there as `start` ends.  What can't be started is said (`start: vid: no such device`: no Vera X), and its status is 1, for `if(start vid) ...` |
| `hybase [-m] [file [name]]` | [HyBase](04-drivers/hybase.md) started, if it isn't running, and at `/db`; the file's database opened there (`-m`: made first), and its folder said.  With no file, the databases open |
| `sleep seconds` | Nothing for that long; Ctrl-C ends it |
| `ns [task]` | A task's namespace (none: this one's) as the binds and mounts that make it |
| `bind`, `mount`, `unmount`, `newns` | The shell's namespace changed ([rc](05-rc.md#namespaces-from-the-shell)) |
| `new-window [-g] [command ...]` | A window made and shown, in this one's group (`-g`: a group of its own, another shell session), running the command (rc's: `new-window 'ls -l; sleep 5'`), or with none the shell (`/lib/shell`'s, as Ctrl-] c starts); `$window` is its number.  It isn't waited for, and the window goes when its program ends |

The tasks' own files are under `/proc/N`: `status`, `args`, `cwd`, `env`, `ns`, `fd` (its open files: `0 rw #c 291
#c/cons`), `regs`, `mem` and `ram` (its memory), `note` (write `interrupt`, `kill`, `hangup` or a number to send
it one), and `ctl` (`kill`, `interrupt`, `note N`, `stop` and `start`: a stopped task doesn't run till it's started
again; `step`, `next`, `break` and `nobreak`: the debugger's: [db](#db-the-debugger)).  Another task's memory and registers are anyone's but the kernel task's and a driver's.

```
0:/> sleep 100 &
0:/> ps
task  state   parent     cpu group  name
...
   2  sleep    1         0.0     2  sleep
...
0:/> echo stop >/proc/2/ctl; cat /proc/2/status
sleep stopped 1 4 2
0:/> echo kill >/proc/2/ctl
```

---

## db: the debugger

`db program [arg ...]` starts a program stopped at its first instruction, in a task and note group of its own (so
Ctrl-C reaches `db`, which stops it); `db -p task` stops a task that's running, where it is.  Then it takes
commands, a line each, at its `db>` prompt.  An address is hex (`0830`, `$0830`) or a symbol, with `+` or `-` a hex
offset (`main+14`); a count is decimal.

| Command | What it does |
| :------ | :----------- |
| `r` | Its registers, and the instruction at its PC |
| `s [n]` | n instructions (1), a step at a time, into a subroutine at a `JSR` |
| `n [n]` | The same, but a `JSR`'s subroutine runs whole (a `JSR` into the kernel's jump table always does) |
| `c` | On, till a breakpoint, a `BRK`, its end, or Ctrl-C |
| `u addr` | Steps (as `n`) till its PC is addr |
| `b [addr]` | A breakpoint at addr (in RAM: a `BRK` written there while it runs), or the list |
| `x [addr]` | The breakpoint at addr gone, or all of them |
| `d [addr] [n]` | n instructions (12) from addr (its PC; then on from the last), disassembled as `as` writes them (the asm library's, as `dis`'s): a symbol for the address an operand names, where each is after a `;` |
| `m [addr] [n]` | n bytes (64) from addr, in hex and as text |
| `w addr byte ...` | Bytes (hex) written at addr |
| `l file` | Symbols from an ld65 label file (`ld65 -Ln`: the build makes one for each program, `obj/.../NAME.lbl`; `as -l`'s), or `/lib/as/hydra.inc`'s: the system calls' names and r0-r15 |
| `q` | Quit: a program `db` started is killed; a task it stopped runs on |

```
0:/> db /sd/0/sample/hi Ann Bob
task 3
PC=0830 A=30 X=FF Y=88 S=FD P=nv--dizc W=1 U=0 RAM=00 ROM=00
0830  A5 02     lda $02
db> l /pc/hi.lbl
8 symbols
db> l /lib/as/hydra.inc
120 symbols
db> b main+14
db> c
breakpoint 1
PC=0844 A=41 X=FF Y=88 S=FD P=nv--dizc W=1 U=0 RAM=00 ROM=00
0844  A9 52     lda #$52                 ; main+14
db> n 4
0846  85 02     sta r0                   ; main+16
0848  A9 08     lda #$08                 ; main+18
084A  85 03     sta r0+1                 ; main+1A
PC=084C A=08 X=FF Y=88 S=FD P=nv--dizc W=1 U=0 RAM=00 ROM=00
084C  20 53 F9  jsr PUTS                 ; main+1C
db> x
db> c
Hello, Ann!
Hello, Bob!
I'm task 3, in /.
task 3 ended: code 0
```

A step can't be taken in the kernel: a task stopped in a call (`(in a call: its state 6)`, as Ctrl-C finds a
program in `SLEEP`) is run on with `c`.  Breakpoints are in its memory only while it runs, so `d` and `m` show its
own bytes; one in a ROM can't be set (`u` reaches an address there, a step at a time).  A `BRK` of the program's own
stops it too; `c` from there gives it its note (`sys: brk`), as it would have had.  A subroutine that reads the bytes
after its `JSR` (its arguments) can't be stepped over with `n`; step into it with `s`.  `db` works through
`/proc/N/ctl` and `mem`: `echo step >/proc/N/ctl` does the same by hand, on a task that's stopped.

---

## as: the assembler

`as [-bl] file.s|- [out|-]` assembles a program for the 65C02 on the Hydra itself, from the same source ca65 takes on
a PC: a RAM program, `out` (`file` without its `.s`, if there's no `out`), that runs as any program does.  `-l`
writes its labels too, `out.lbl` (ld65's `-Ln` form, which `db`'s `l` reads); `-b` writes the bytes alone,
no header, from `.org`'s address (`$0800` if there's none): a ROM's image, say.  A source `-` is standard input (a
pipe, or `< file`), and then the output is `-` too unless it's named; an output `-` is standard output: `dis prog |
as - copy` makes a program from its own disassembly in one line.  `-l` needs a named output.

The SDK's files are in `/lib/as`: `hydra.inc`, `hyx2.inc`, `macros.inc`, `toollib.inc` and `toollib.s`,
`srvlib.inc` and `srvlib.s`, `nslib.s`, `numbers.inc` and `numlib.s`, `idmllib.inc` and `idmllib.s`, and `asmlib.inc`.
They're there without their comments, for room (`as` reads them a third sooner so); the whole of each is on the card,
in `/sd/0/sample/as/lib`.
Its samples' sources are on the card, in `/sd/0/sample/as`: `hi.s`, `tick.s`, `either.s`, `upper.s` and `nsum.s`.  `.include`
and `.incbin` find a file as it's named, then beside the file that names it, then in `/lib/as`.  A program made
from the same source by ca65 and ld65 (`sdk/asm/hyx2.cfg`) is the same, byte for byte.

What it takes is ca65's, as the SDK's sources use it:

| Kind | What `as` takes |
| :--- | :--- |
| Instructions | The W65C02S's, each mode written as ca65 writes it; `a:` or `z:` before an address makes it absolute or zero page.  An address is on the zero page if it's known by then and under `$100` (a label further on is absolute) |
| Labels | `name:`; cheap locals, `@name:`, between one normal label and the next; unnamed ones, `:`, reached as `:+` `:++` ... and `:-` `:--` ...; constants, `name = expr` and `name := expr` |
| Expressions | 32 bits, with ca65's operators and their order (`* / .mod & ^ << >>`, `+ - \|`, the comparisons, `&& \|\| .and .or .xor .not`, unary `- ~ < > ^ !`), `*` (here), `$hex`, `%binary`, `'c'`, and `.lobyte` `.hibyte` `.bankbyte` `.loword` `.hiword` `.strlen` `.defined` `.blank` `.match` |
| Data | `.byte` (and strings), `.word`, `.addr`, `.dword`, `.res`, `.asciiz`, `.incbin "file" [, start [, count]]` |
| Files | `.include` |
| Conditions | `.if`, `.ifdef`, `.ifndef`, `.ifref`, `.ifnref` (used so far, or not), `.ifblank`, `.ifnblank`, `.elseif`, `.else`, `.endif` |
| Macros | `.macro name params` ... `.endmacro`, `.exitmacro`; an argument in `{ }` may have commas in it |
| Segments | `.segment "NAME"`, `.zeropage`, `.code`, `.rodata`, `.data`, `.bss`, `.pushseg`, `.popseg` |
| Checks | `.assert expr, error\|warning, "text"`, `.error`, `.warning` |
| Taken and left | `.import`, `.export`, `.global` (and their `zp` kinds), `.setcpu`, `.feature`, `.macpack`, `.debuginfo`, `.list`, `.case` ... |

Not there: `.proc` and `.scope`, `.repeat`, `.struct`, `.sprintf` and `.ident` (but in a branch that's not
taken), and objects to link: one source file and what it includes make one program.  Its segments are laid out as
`hyx2.cfg` lays them out: `ZEROPAGE` from `$22` (the program's `$5E` bytes), then from `$0800` `HEADER`, `CODE`,
`RODATA`, `DATA` and `BSS`, to `$8000` at most, with ld65's names for them (`__DATA_LOAD__`, `__BSS_RUN__`,
`__BSS_SIZE__`, `__RAM_LAST__` ...) and `HYX2_RAM` defined, as `hyx2.inc` needs.

The assembler is the **asm library**'s (`modules/asm`, `spec/asm.def`: [dis](#dis-the-disassembler)); `as` is its command line.  BASIC's
`ASM` blocks are assembled by the same code, a line at a time ([HyBASIC](06-languages/hybasic.md#inline-assembly)).

An error is said as `as: file:line: what`, and `as` ends with status 1; a warning is said, and the program made.  It
reads its source three times (the segments' sizes, then each symbol's value, then the bytes), each file read from
the disk once and kept in the task's RAM banks; a pass that finds errors is the last, so another pass's errors show
once they're mended.  `hi.s`, with the files it includes (some 54K of source), takes about 4.5 seconds at 3.58 MHz;
`upper.s`, with `toollib.s` too (50K more), about 8.

```
0:/> as -l /sd/0/sample/as/hi.s /ram/hi
0:/> /ram/hi Ann
Hello, Ann!
I'm task 2, in /.
0:/> db /ram/hi Ann
...
db> l /ram/hi.lbl
8 symbols
```

---

## dis: the disassembler

`dis [-cnw] [-l labels] [-o addr] file` is `as`'s inverse: a program written out as a source in `as`'s language, on
stdout, which `as` assembles to the same bytes (`dis prog | as - copy`, in one line).  `file` is a RAM program (HYX2,
as `as` and the build make them), or with `-o addr` raw bytes from addr (as `as -b` makes them); or a bank program, as
most of `/rom/bin` is, shown as it's linked at `$8000`: to read, not to assemble again.

* **Its code** is found by following it from where it starts (a program's `main`, or addr): each instruction to the
  next, and to where it jumps, branches or calls, till one that goes no further (`rts`, `jmp` ...).  What isn't
  reached is data: `.byte`, its text in quotes.  `-c`: every byte from the start is an instruction, in turn.
* **Its labels**: each place an instruction names in it, its symbol's name from `-l`'s label file (`as -l`'s, the
  build's `obj/.../NAME.lbl`) when one names just that place, else `Lnnnn` (`main` at a program's entry); a place
  just past a symbol is the symbol and an offset (`buf+1`).  Symbols outside it are defined first (`arg = $22`), its
  BSS's are labels in `.bss`, and the system calls and `r0`-`r15` are `hydra.inc`'s (`/lib/as/hydra.inc`; `-n`: not).
* **A program's header** is `HYX2_PROGRAM "name", main` when that makes the same bytes (`as`'s programs'), else its 48
  bytes; its data goes in `.data`, its BSS in `.bss`.
* **Its lines** are compact, a tab then the instruction (a 20K program's source is some 100K, which `as` reads into
  RAM banks whole); `-w`, the SDK's sources' columns.

```
0:/> dis /sd/0/sample/tick
; /sd/0/sample/tick, as dis read it: as assembles this to its bytes again
.include "hydra.inc"

.include "hyx2.inc"

        HYX2_PROGRAM "tick", main
.code
main:
        stz B0895
        ...
        jsr NOTIFY
L0841:
        lda #$C8
        ldx #$00
        jsr SLEEP
...
0:/> dis -l /pc/db.lbl /rom/bin/db >/ram/db.s; as /ram/db.s /ram/db2; cmp /rom/bin/db /ram/db2
```

The instructions are the **asm library**'s (`modules/asm`, `spec/asm.def`), which `db`'s `d` and HyForth's `disasm`
use too, so the three write them alike, and its assembler makes its encoding from the same table (`w65c02.inc`):
lower case, an address in hex or its name, `a:` before an absolute address under `$100` where the instruction has a
zero page form (`as` would take that one), an opcode the W65C02S doesn't define as the NOP it runs (`.byte` and its
bytes).  C has it as `dis_insn` (`asm.h`, with the symbol files' `lbl_load` ...), assembly as `ASMCALL ASM_DIS`
(`asmlib.inc`).

The library is one bank of the paged ROM: the assembler (`FILE`, `as`'s whole run; and a source
given a line at a time, BASIC's way: `BEGIN`, then for each pass `PASS`, the caller's symbols with `DEFINE`, the
lines with `LINE`, and `END`; then `SYMBOL`, `IMAGE` and `DONE`), and the disassembler (`DIS`).  It has
no RAM of its own: the assembler's state is in RAM its caller lends it while it runs (`ASM_RAM`, `$5000`-`$7DFF`),
and its zero page (`$22` on) is the caller's, put back as each call ends.

---

## The system

| Tool | What it does |
| :--- | :----------- |
| `cal [-m] [month] [year]` | A month's calendar, or a year's (1583 to 9999); none: this month's, with today marked at a console.  `-m`: weeks from Monday |
| `date [-n \| [YYYY-MM-DD] [hh:mm[:ss]] \| trim [N]]` | The clock (`2026-10-03 15:04:05`), or `-n` seconds since 2000-01-01.  With a date, a time or both, the clock set, and the time chip too (it writes `/dev/time`): what isn't given stays, the seconds 0.  `date trim` shows the time chip's rate correction, about 1 ppm a step (0.09 seconds a day); `date trim N` sets it, -127 to 127: more than 0 for a clock that loses time |
| `free` | RAM: each task's own banks (16 for each RAM module, 8K each), and the shared RAM: what segments have, what's free |
| `mods` | The paged ROM's modules: bank(s) (`4+0F`: a small module sharing bank 4, its header at `$A000 + $0F00`), type (program, driver, library; `boot` a driver started at boot), name |
| `help` | A screen for a newcomer: the commands to start with, and `man` for the rest |
| `hwtest` | The system starts again into the hardware test, on the serial port (as a T typed during POST does); the reset button ends it |
| `setup [-l \| NAME VALUE]` | A menu of the settings: the clock, the shell, the text's size, the colours, the font, the screen's output, the volume, the serial speed, the bar.  The arrows change one at once; `s` keeps them, `q` puts them back.  `setup NAME VALUE` changes and keeps one, `setup -l` lists them.  Kept in `/sd/0/lib/settings`, a script init runs at each boot ([boot](03-base/boot.md#the-settings-setup-keeps)), and the shell in `/sd/0/lib/shell` |
| `reboot` | The system starts again, as at the reset button (`REBOOT`), without asking: what isn't written is lost, `/ram` and `/sram` too |

The kernel's messages (the boot's, POST's, a driver's) are `/dev/kmesg`, its last 4K; a write adds to them.

---

## Others

| Tool | What it does |
| :--- | :----------- |
| `exportfs [-r root \| -n settings] [file]` | The task's namespace served as 9P2000 (from `root`, `/` unless given) on `file` (`/dev/ser9p`, the serial line's 9P, unless given), for a 9P client on the PC to mount through the PC tool's `--9p` ([9P.md](design/plans/9P.md)): runs till it's killed, so `exportfs &`.  Owners `hydra`; errors as Unix's strings; one request at a time.  Nothing above `root` can be reached.  `-n` publishes the places a settings file binds: [below](#exportfs-publishing-several-places) |
| `textsurf [surf]`, `textsurf [surf] - [file]` | A page of the grid, on any terminal: from another computer (`grid!host/path`) or a file here (`/ram/x.idml`); `?` has its keys.  With `-`, printed as text, 76 columns wide, and commands taken from `file` or fd 0, a line each ([the grid](10-grid.md#textsurf)) |
| `surf [surf]` | The same on the Vera X's screen, with pictures and the mouse ([the grid](10-grid.md#surf)) |
| `xmodem -r file`, `xmodem -s [-k] file` | A file received or sent with XMODEM over the serial line, with any terminal program on the PC: `-r` receives, `-s` sends (`-k`: 1K blocks) |
| `man [name ...]`, `man -k word` | A command's entry in the *Technical Reference* (its chapter 2), folded to the window and a screen at a time; none: a line for each; `-k`: those with the word in their name or line.  The build makes its text (`/lib/man/commands`, packed) from the book: `hydra-os/tools/mantext.js` |
| `calc [-b base] [-d digits] [expression ...]` | An expression worked out exactly, with the Hydra's numbers (the number libraries', hylang's), its value in decimal or in the base `-b` names (hylang's base strings: `x`, `#x`, `b`, `c`, `16r` ...): `calc 2/3 + 0.5` is `7/6`, `calc sqrt 2` `1.41421356237`, `calc -b x 255` `FF`.  Numbers are read in decimal (`0.5`, `2i`), or in a base by their own prefix (`#xFF`); `+ - * /` (exactly), `%` (an integer's remainder), `^`, parentheses; `sqrt exp log sin cos tan atan` (`-d` digits: 12), `abs floor round truncate fib numerator denominator re im rational random`, `gcd(a, b)`, `pow(a, b)`, `complex(a, b)`, `fixed(a, places)`, `round(a, places)` (`round(2.345, 2)` is `2.35`, `round(1234, -2)` `1200`); `pi`, `e`, `i`.  rc's `^ * ( ) #` need quotes: `calc '2^100'`.  With no expression, each line of its input |
| `bankrun [-n N] file [arg ...]` | A child bank program (a `.bp` file, `/rom/lib/bank/hello.bp` say) loaded and its `run (argc, argv)` called, to try it ([the kernel](03-base/kernel.md#bank-programs)); its value is the status.  `-n N`: called N times, and the ticks they took (`N calls: T ticks`).  With no file, its usage and status 1.  `bankrun /rom/lib/bank/hello.bp one two` says its arguments back and returns their count |
| `hello [word]` | `hello, word`, and its end with code 7 and the status `bye`: what init runs at the boot to show that programs run |
| `scom [-l \| n]` | A song, the old system's first sound test (`/rom/songs/scom.zsm`, an rc script over `play`): once; with `n`, its loop n more times; `-l`, till it's stopped |
| `forth`, `hylang`, `basic`, `rc` | The languages and the shell: [HyForth](06-languages/hyforth.md), [hylang](06-languages/hylang.md), [HyBASIC](06-languages/hybasic.md), [rc](05-rc.md) |

### exportfs: publishing several places

`exportfs -n FILE &` shows others what the lines of `FILE` say, and nothing else of the Hydra's:

```
# what this Hydra shows
bind /sd/0/club      /              # its index.idml is the front page
bind /sd/0/photos    /pictures
bind /sd/0/rules.txt /rules.txt     # a file by itself
bind /sd/0/in        /in
allow anyone write   /in            # everything else can only be read
```

* **`bind new old`**: what's at `new` is seen at `old`.  The directories on the way to `old` are there, and hold only what's
  bound in them; nothing is made on a disk for it.  What's bound hides a file of the same name.
* **`allow who right path`**: `read`, `write` or `nothing`, from `path` down.  The longest path that fits counts; with none,
  anyone may read and nobody may write.  `who` can only be `anyone`: a name a client gives proves nothing.
* **`nothing`** isn't listed, and asked for it's not there; nor are names that start with a dot.
* **`write`** lets what's in a place be made, changed, renamed and removed, but not the bound place itself.
* A word with spaces goes in single quotes, as in rc; `#` starts a comment.  32 lines of `bind` and `allow` at most, and 2,048 bytes.
* A mistake stops it before it serves anything: `exportfs: pub.txt: line 3: it's bind new old`.

`play` is [sound](04-drivers/sound.md#play-songs-scores-and-wav-files)'s.
