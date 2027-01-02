# The releases

What each release of HydraOS brought, the newest first.  A release is a tag in Git (`hydraos-2.0`) and a page on
[GitHub](https://github.com/danstruthers/hydra-16/releases) with the files to program the chips and to write an SD card.

## Since 2.0 (not released yet)

* **`cd` in a longer line** (`mkdir new; cd new`, `cd /ram && ls`) moves the login shell, HyForth's, hylang's or HyBASIC's.
  Before, the shell stayed where it was.
* **A class's card and page for hylang and for HyForth**: `sdcard-hylang.img` and `hydra-16-hylang.html`, and `sdcard-hyforth.img` and
  `hydra-16-hyforth.html`, the same as HyBASIC's with that language for the shell.  The Student Companion and the Course Guide have an
  edition for each.
* **Native functions in hylang**: `(use "native")`, and `(native {f x} {...})` is compiled to the 65C02's own code, five to fifteen times as quick.
  They know whole numbers of 16 bits and bytes.  `native-load` compiles a file of them once, and the command `native` does it by hand
  ([hylang](06-languages/hylang.md#native-functions)).  Examples are on the SD card, in `sample/hylang`.  Run in the emulator only, so far.
* **hylang's `each` and `dotimes`** in a function keep their variable when the list or the count has a `let` in it, and `try` keeps `&err` and
  `&code` with one of them in the part that's tried.  Before, both could say `Unbound Symbol`.
* **Ctrl-C in hylang as the shell** stops the line that's running, and only that, a loop that calls nothing too, such as `(while T NIL)`.  Before,
  such a loop went on until a reset, and the next line after a Ctrl-C could say `interrupted`.
* **`rm -r` keeps to its own tree**: it says and keeps a disk's root and anything mounted or bound, named or met on the
  way.  Before, `rm -r *` in `/` emptied the SD card and the RAM disks.
* **Long lists of arguments**: `rm *.txt`, `cp` or `grep` with hundreds of names.  A command run at the prompt takes
  about 5,000 characters of them, and one with a task of its own (in a pipeline or the background, a C program) 4,096.
  Before, a program's arguments could be 175 characters in all, and more was `args too long`.  (`hylang`, which has no
  memory to spare, still takes 175.)  This is in the BIOS ROM as well as the paged ROM.
* **HyBASIC's `SLEEP` with an event on** always sees a key typed before it.  Before, about one time in 256 it waited for
  another, or for the event.
* **HyBASIC as the shell** (`basic -l`) gives rc the commands that start with one of BASIC's words, when they can't be its
  statement: `mkdir /ram/a`, `rmdir`, `kill 3`, `play tune.mml`, `sleep 60 &`, `edit notes.txt`, `as hi.s` and `new-window`.
  Before, most were errors, `new-window` was taken for `NEW`, which emptied the program, and each needed a `%` before it.
* **A write into the middle of a sparse file** (one with a gap that was never written) is safe from a power cut: the file is as
  it was, or has the write.  Before, a cut at the wrong moment could lose what came after the gap, or put it in the wrong place.
  And on a full card, a write that's refused no longer leaves a cluster marked in use that nothing uses.
* **`sed -i`, `mv` onto a file in the same folder, and `compress NAME`** keep a file through a power cut: its name has the old
  file or the new, whole.  Before, the old one was removed first, so a cut could leave no file by that name.  (A program asks
  for the same with `WSTAT_REPLACE` in a `WSTAT`'s record.)
* **Folders of many files** are as quick as small ones.  In a folder of 1,000 on an SD card, a 2.0A board makes a file in
  0.06 seconds (it took 6), finds one in 0.02 (it took 1), and lists them all in 1.4 (it took nearly three minutes); a 1.8D
  board, in 0.3, 0.07 and 5.  The first search of such a folder still reads all its names: 0.6 seconds, or 3.4 on a 1.8D.
* **HyBase**, a database that's a folder tree: `/db/school/students/ada:grade` is Ada's grade, and
  `/db/school/students/grade=11..` a folder of those in grade 11 and up.  `hybase FILE` starts it.  Any program that reads and writes
  files can use it, and HyBASIC, hylang and HyForth have a small library each.  Changes are saved whole or not at all, whatever
  moment the power goes.  A column can link to another table's records: it reads as their path, stays right when one is renamed, a question can follow it (`student.surname`), and
  removing one is refused or takes what links to it along ([HyBase](04-drivers/hybase.md)).
* **Compressed files**: `compress NAME` makes a file on an SD card or a RAM disk smaller, and every program goes on using it as before; a folder can
  have all its files so.  Text shrinks to about 70%, programs' source to half or less.  `bind -z` does it by name, and HyBASIC, hylang, HyForth and C
  can each make one.  A HyBase database can be one, as safe from a power cut, half the size and slower to change.  `compress <in >out` packs a stream
  for a slow line.  An older HydraOS can't read a card once it has a compressed file on it.  In HyBASIC, `COMPRESSED` can't be a variable's name any more.
* **`/pc` is quicker**: files go packed on the serial line, by themselves.  At 115200 baud 30,000 bytes of a program's source are read in
  4.5 seconds (it took 10).  It needs this version's PC tool too.
* **`help` and `reboot`** are new: a screen for a newcomer, and the reset button as a command.
* **`setup`**, a menu of the settings: the clock, the shell, the text's size, the colours, the font, the screen's output, the volume, the serial speed
  and the bar.  They're kept on the card, and made at each start.  Before, most were lost at the reset.  And a program that takes the Vera X
  over gives the console back in the colours and the font it had.
* **`fm`, a file manager**, on the SD card (`/sd/0/bin/fm`): two folders side by side, and their files copied, moved, renamed, removed,
  looked at and run by a key each.  A card you have already needs it copied there.
* **`sheet`, a spreadsheet**, on the SD card (`/sd/0/bin/sheet`, and its folder `/sd/0/lib/sheet`): text, exact numbers and formulas in 52
  columns by 999 rows, its files plain text.  Blocks copied and filled, rows and columns put in and taken out with the formulas following,
  undo back to the sheet's opening, and CSV files read and written, for a PC's spreadsheet.  `sheet -p` prints one, and answers "what if" a cell
  were different; `sheet -c` prints CSV.
* **`calc`'s `round`** takes a number of places: `round(2.345, 2)` is 2.35.
* **Room in the paged ROM**: 81 of the system's 96 banks are in use.  The tools share one copy of their common code, `surf` and `textsurf` are
  one program, and more is compressed.  The shared RAM disk can be 992K at most, unless its banks are asked for by number.
* **`as`** has `.ifref` and `.ifnref`, and a tool made with `toollib.s` has only the routines it calls.
* **A card with a *file* called `bin` or `lib`** no longer confuses `/bin` or `/lib`.  Before, `ls /bin` could go on for good.
* **rc with no free task** says which program it couldn't start.
* **HyForth reads long lines whole** from a pipe or from `/pc`.  Before, a line could come in two.
* **`date` sets the clock**: `date 2026-12-28 10:00`, or only a date or a time.
* **The shells start on the SD card**, in `/sd/0` (the prompt is `0:/>`), or in `/ram` without one, and `cd` on its own goes back there (`$home`).
  Before, both were `/`.  A boot script can't set `$home`.
* **`ls` is sorted, and in columns** at a console, with `-t`, `-S`, `-r`, `-C`, `-1`, and `-U` for the old order.  Into a pipe it's a name a line, as before.
* **`fat` writes PCs' cards** too: files and folders copied (`-w`), folders made (`-m`), either removed (`-d`, `-dr`).
* **`mv` moves folders** anywhere, to another disk too, and has `-i` and `-v`; `cp` has them and `-u`, for what's new only.
* **`more` goes back** as well as on, finds words, fills the window whatever its size, and takes a key without Enter.
* **New programs**: `cal`, `tr`, `time`, `file` and `sum`.
* **More options**: `grep -r`; `tail +N` and `-f`; `sort -k`, `-t`, `-o`; `sed -i`; `uniq -d`, `-u`; `du -s`; `df NAME`; `sleep 0.5`; `play` with several songs.
* **Held keys**, for games: `/dev/vid/keys`, `KEYS$`, `held?`, `vid_keys`.
* **HyForth is quicker**: its own benchmarks take three quarters of the time.  It has code words (`lib asm`), and words for the Vera X claimed (`lib vera`).  `lib native` compiles
  a program's byte and address words as 65C02 code.  `lib image` saves a loaded program in one file, which starts a big one in less than half
  the time.
* **Up and Down** bring back two dozen lines or more.  Before, it was four.
* **Folders of any size**: `ls`, `walk`, `du`, `cp -r`, `rm -r`, `tar` and `compress` ran out of memory at some 130 files or more.  And the files after the
  first 1,024 of a folder weren't listed, so a command on all of them missed the rest.
* **`sort`** takes about 5,300 lines, and as much text as the RAM banks hold.  Before, it was some 20K.
* **Making or removing a file where there's no disk**, in `/` or `/dev`, says `read-only`.  Before, it said `no such call`.
* **A class's card and page**, for a class whose language is HyBASIC: `sdcard-hybasic.img`, HydraOS's card with HyBASIC for
  the shell and no games, and `hydra-16-hybasic.html`, the emulator's page with that card in it.
* **The power-on test finds a fault that comes and goes.**  It tests each memory chip's lines 64 times, and leaves out a chip
  that fails once.  Before, it tested them once, and a chip with a poor joint could pass and then spoil what was kept in it.
  The start takes about a quarter of a second longer on a 1.8D board, and half that on a 2.0A.
* **The hardware test** knows a DS1747 (RAM with a clock in it) in U7, and no longer calls its clock bad RAM.  And `hwtest`
  says that the test is on the serial port: from a Vera X's console, the screen just stops.
* **The mouse's wheel** at the Vera X's console scrolls as you turn it, three lines a turn, in under a tenth of a second.
  Before, a turn took 0.7 seconds, or 1.4 on a 1.8D board, and quick turns were lost.  Turning it down past the last line leaves the
  scrollback.  And a window there remembers some 135 lines that have scrolled off, where it had 7.

## HydraOS 2.0 (December 2026)

2.0 is a new system rather than a repair of 1.0: more than 3,000 changes in twelve weeks.

> **Change the ROMs and the SD card together.**  A program says which version of the system calls it was built for: 1.0's
> were version 1, and these are version 2.  So 1.0's programs don't run on 2.0, nor 2.0's on 1.0.  Build your own again.

### The files

| File | Where it goes |
| :--- | :------------ |
| `bios_wdc.bin`, `bios_rockwell.bin` | The BIOS ROM (U6) of a **2.0A** board, an SST39SF040: the first for a WDC W65C51N serial chip, the second for a Rockwell R65C51 |
| `bios18_wdc.bin`, `bios18_rockwell.bin` | The BIOS ROM of a **1.8C or 1.8D** board, an SST39SF010A, for the same two chips |
| `prom0.bin`, `prom1.bin`, `prom2.bin` | The paged ROM, the same for every board: SST39SF040s in U31, U32 and U34 |
| `gamerom.bin` | The game's ROM, in U36: only for Dingus Quest Zero |
| `sdcard.img` | An SD card's contents: the samples, the songs, the pages, the games.  `node base/tools/sdwrite.js` writes it to a card |
| `hydra-16.html` | The whole computer in one web page: open it in a browser, with nothing to install |

[Building the board](02-hardware/building.md) says how to program the chips.  The books are PDFs beside these files.

`prom0.bin` and `prom1.bin` were made again a few hours after 2.0 came out (28 December 2026), to mend one small fault in
C's `printf` ([below](#mended)).  Chips programmed with the first ones are fine as they are: nothing else in them has
changed, and they work with the same cards and programs.

### What's new

**The computer**

* **The 2.0A board** is supported: 7.16 MHz, up to 15 RAM modules, a clock chip with a battery.  The board is designed
  and routed, and none has been made yet.  1.8C and 1.8D boards run the same system.
* **The Vera X card** is a second console: its screen, its keyboard and mouse, graphics and sprites, and its sound.  The
  serial port and the screen each have a shell of their own, at the same time.
* **Windows** do more, on both: tiles, popups, lines that have scrolled away, copy and paste, the mouse.

**The system**

* **A base of its own** (`base/`): the kernel, a serial console, the disks and Woz's monitor start without HydraOS, so
  you can [write a system of your own](09-programming/your-own-os.md) on them.
* **Bank programs**: most commands run inside the shell's own task and stay loaded, so they start at once the second time.
* **Events** in HyForth, hylang and HyBASIC: a program waits for keys, timers and files together, without a loop that
  asks.
* **Paths** can be 127 characters long, up from 63.  A file `/lib/boot` on the card says what starts with the system.
* **The PC and the Hydra share files both ways**: the PC's folder is `/pc` on the Hydra, and `exportfs` with
  `hydra9p.js` gives the Hydra's files to the PC.

**The languages**

* **One kind of number** in HyForth, hylang, HyBASIC, C and `calc`: whole numbers of any size, exact decimals and
  fractions, and complex numbers, in any base.
* **HyBASIC** is new, written from nothing: QuickBASIC's kind, with functions, records, events, graphics and assembly in
  the middle of a program.
* **hylang** can keep a program's place in a file and go on from it later, even after a restart, and two programs can
  talk in messages that nobody can change on the way.
* **C**: the library is in the ROM.  HydraOS's own C programs have 5K to 11K more RAM for it and start in half to three
  quarters of the time.  From this release on its addresses are fixed: a program you link with it today runs on every
  later ROM with the same version of the system calls.  Your own programs still get a copy of their own unless they ask for the ROM's
  ([which to choose](09-programming/c.md#which-c-library)).
* **Assembly**: `dis` is new, and `as`, `dis`, the debugger `db` and HyBASIC's assembly blocks all speak one language.

**The programs**

* **The grid**: pages with links, forms, pictures and programs, on the Hydra or a PC.  `textsurf` shows them on a
  terminal and `surf` on the Vera X's screen; [chapter 10](10-grid.md) says how to write your own.
* **New commands**: `man`, `sed`, `diff`, `tar`, `xargs`, `walk`, `test`, `seq`, `basename`, and `fat`, which reads a PC's
  SD cards.
* **Dingus Quest Zero**, an adventure in words, still being written.

**On the PC**

* **The emulator** runs a 2.0A or a 1.8D board, with the Vera X and sound, in a terminal or a browser.
* **Four books**: the *User's and Builder's Manual*, the *Student Companion*, the *Educator's Course Guide* and the
  *Technical Reference*, all of whose examples were run on this system.

### Mended

The faults found in 1.0 and since are too many to list.  Two that a C program may notice: `printf` puts a number's zeros
after its minus sign (`%05d` of -42 is `-0042`), and takes its flags in any order.  And `%#x` of 0 is `0`, not `0x0`: that's
the one mended in the second `prom0.bin` and `prom1.bin`.

### What hasn't been tried on a real board

HydraOS 2.0 has run on a 1.8C board: the start, the hardware test, an SD card, the serial port at 115200, C programs
with the ROM's library, the languages' events, the grid on both screens, and the PC tools.  These have run only in the
emulator:

* the 2.0A board, as none has been made;
* the second `prom0.bin` and `prom1.bin`: it was the first ones that ran on the board;
* a hylang program gone on with after a restart, paths longer than 63 characters, and `exportfs -n`.

## HydraOS 1.0 (October 2026)

The first release of the system rebuilt from the ground up: what the old one did, it did too.  The old system is in
[`old/`](../old/docs/README.md).  [Its page](https://github.com/danstruthers/hydra-16/releases/tag/hydraos-1.0) has
its notes and its files.
