## **One C library, in the ROM**

*Built, and its addresses fixed since HydraOS 2.0* (28 December 2026; the design was written on 26 December and tried on a copy
on the 27th, [section 8](#trial)).  The module `clib` is in the paged ROM, and **the ten C programs of `/rom/bin` and the
C samples use it** ([section 7](#steps)).  How to use it is in [the C chapter](../../09-programming/c.md#which-c-library).  Every size and time here is measured, in the emulator, on the same programs
linked both ways; and it has run on the user's board, a 1.8C (28 December, with the release's first images).  "Today", further on, is as they were before step 3.

Every C program carried its own copy of the library.  `hello` was 5.9K, of which 148 bytes were its own.  A C program has
30K of RAM for everything, so the 4K to 14K of library in nearly every one is what stops the larger ones growing.  This
puts one copy in the paged ROM, where every C program can see it.

**In short:**

* **A library module, `clib`**, one 16K bank.  A C program keeps that bank at `$A000` for as long as it runs, and calls
  it with a plain `jsr`.  C programs used neither that address nor their paged ROM bank register before.
* **What it gives**: 4.9K to 10.8K more RAM in each of HydraOS's ten C programs; 85,000 bytes less on the ROM disk, so
  the ROM takes four banks fewer with `clib`'s own counted; and programs that start in half to three quarters of the
  time.
* **What it costs**: a program's own work is some 3% slower, which its quicker start makes up for in a job of up to 2 or 3
  seconds.  The library's entries, and 768 bytes of a program's RAM, are fixed for good once programs outside the ROM
  rely on them.  And a second way to link has to be tested.
* **It works**: all ten programs, the samples tried and the C library's own tests ran with it on both boards, with the
  same results as today.  The danger looked for, a signal that comes while another library's bank is at `$A000`, was made
  to happen: it breaks a program with today's `signal.s`, and does nothing wrong with six lines added to it.
* **Who can't use it**: programs that need `$A000` for something else, as some of Dingus Quest Zero's do.  They're
  linked as today.
* **One danger found since**, and mended: a program that went on with the `FILE*` 0 of a failed `fopen` got away with it,
  and crashed with `clib`.  All of `stdio` refuses it now ([section 3](#call), the fifth place).

---

### **1. What each program gains**

"File" is the program as loaded.  "RAM" is what's left for its heap and its C stack, from the end of its variables.

| Program | File before | File now | RAM before | RAM now | More |
| :-- | --: | --: | --: | --: | --: |
| `bankrun` | 14,088 | 2,928 | 15,855 | 26,630 | 10,775 |
| `calc` | 13,639 | 6,650 | 2,825 | 9,428 | 6,603 |
| `db` | 20,370 | 9,732 | 8,416 | 18,878 | 10,462 |
| `diff` | 16,823 | 8,325 | 9,301 | 17,438 | 8,137 |
| `dis` | 21,484 | 11,418 | 6,573 | 16,287 | 9,714 |
| `edit` | 25,597 | 20,108 | 2,307 | 7,256 | 4,949 |
| `fat` | 14,734 | 6,555 | 11,681 | 19,499 | 7,818 |
| `grep` | 14,231 | 6,168 | 13,932 | 21,642 | 7,710 |
| `sed` | 21,891 | 13,486 | 6,045 | 13,907 | 7,862 |
| `sort` | 11,584 | 3,026 | 18,198 | 26,402 | 8,204 |
| Samples: `hello` | 5,984 | 379 | 24,119 | 29,317 | 5,198 |
| `philo` | 14,340 | 5,514 | 14,802 | 23,443 | 8,641 |
| `jukebox` | 8,577 | 1,167 | 21,336 | 28,529 | 7,193 |
| `ctest` | 22,321 | 12,032 | 6,280 | 16,393 | 10,113 |
| `code` (calls the system itself) | 1,264 | 303 | 29,159 | 29,393 | 234 |

`calc`, `edit`, `sed` and `dis` were the ones near their limit.  The ten together went from 174,441 bytes to 88,396, and
the sixteen samples from 200,015 to 87,997.

**Times**, from Return to the next prompt, in milliseconds.  27 of them (2.0A) are the shell's own.

| Typed at `rc` | 2.0A before | 2.0A now | 1.8D before | 1.8D now |
| :-- | --: | --: | --: | --: |
| `hello` | 97 | 47 | 199 | 96 |
| `sort` of an empty file | 178 | 99 | 365 | 205 |
| `grep` of an empty file | 207 | 134 | 424 | 275 |
| `dis -h` (its usage) | 266 | 176 | 546 | 360 |
| `sort` of 300 lines, 9.3K | 1,415 | 1,369 | 2,906 | 2,811 |
| `grep` of the same | 1,322 | 1,291 | 2,713 | 2,647 |
| `sed` of the same | 2,278 | 2,277 | 4,676 | 4,671 |

A program that starts and stops gains the most.  In a long job the extra jump on each call shows: 2 to 3% on `sort`,
`grep`, `sed` and `diff`, so a job of more than 2 to 3 seconds (2.0A) ends a little later than before.

---

<a id="what"></a>
### **2. What goes in**

The whole library is 82K now, in 559 parts, `conio`, graphics, sound, numbers and the game's rules among them.  A bank
is 16K.  So the trial counted how many of the 26 programs use each part, the ten tools twice, and took the parts in that
order until the bank was full enough.

| Set | Parts | Entries | In the bank, of 16,384 | Free |
| :-- | --: | --: | --: | --: |
| As much as fits | 234 | 365 | 16,361 | 23 |
| **Chosen**: without `qsort`, `strstr`, `hy_banks` and eleven of the compiler's least used | 220 | 350 | 15,467 | 917 |
| *As built* (steps 1 and 2): the same set, the names that nothing outside uses not entries | 222 | 346 | 15,478 | 906 |
| *Now*, with `printf`'s zeros mended (28 December) | 222 | 346 | 15,715 | 669 |

A bank with 23 bytes free couldn't take the first fault mended, so the second.  It costs a program that uses `qsort`
its 645 bytes, and the others nothing.

**What's in it:** files (`open` to `lseek`, `stat`, `mkdir`), `stdio` with `printf` and its kin, `string.h`'s usual
ones, the character tests, `malloc` to `realloc`, `atoi`, `strtoul`, `itoa` and `ltoa`, `atexit`, `setjmp`, `rand`,
HydraOS's calls for tasks, semaphores, segments and time, `hy_spawn`, the way to the numbers library, and the compiler's
own routines.

**What isn't** stays in the library a program is linked with, goes into the programs that use it, and calls the ROM's
part like anything else: `scanf`, `strtol`, `qsort`, dates, `conio`, the numbers' own calls, windows, sound, graphics,
folders (`chdir`, `rename`, `remove`), `getenv` and `signal` (their variables would cost every program 256 and 324
bytes), and bank programs.

**The 669 bytes free** are for faults mended, and for the calls [REVIEW.md](REVIEW.md) (6.1) says are missing.  A
`printf` with `%N` on a hook (6.4) would give some 900 more.

---

<a id="call"></a>
### **3. How a call gets there**

* The module starts with its header.  At `$A030` come its start, its end and its number of entries, then the one
  table that parts outside the ROM read (the hex digits), then **a table of jumps**, three bytes for each entry.
* The C program is linked with a library of names only: `_printf` *is* the address of its place in the table.  A call is
  `jsr _printf` as today, and costs 3 cycles more.  The program holds nothing of the library.
* `crt0` finds the module by its name (`MODINFO`), puts its bank in `$01`, and leaves it there.  Each task has its own
  `$01`, and the kernel keeps it over `RUN` and `XCALL`, so nothing in the kernel changes.
* **`clib` goes second in `rom.txt`**, after `init`.  Each module looked at takes a quarter of a millisecond (2.0A), and
  at the list's end that made 5 ms.
* `crt0` gives the library's start four things: the program's arguments, where its heap begins, its C stack's size, and
  its `exit`.  Nothing else in the library knows the program's addresses.  What can be in the library's start and end is
  there and not in `crt0`, which every program carries: `argc` and `argv` pushed for `main`, and the task's end.
* **System calls** with a pointer into the bank work as they do for the programs that run in the ROM now.
* **`XCALL`**, for the numbers and the others, puts the caller's bank back.

**Five places need care.**  The first four were tried in the trial, and the fifth was found in step 1.  All five are
tests now ([section 7](#steps)):

1. **A signal handler.**  A note can come while the numbers library is at `$A000`, and the handler then calls `printf`
   in the wrong bank.  `signal.s` must put `clib`'s bank in `$01` before the handler, and put back what was there after.
   *Tried: 150 signals to a program working with the numbers, its handler calling `sprintf`; 149 came with another bank
   there (148 on a 1.8D).  With `signal.s` as it is today, the program ended with nothing printed, or hung.  With the
   change every result was right, on both boards.*  A handler of a program's own in assembly (`NOTIFY`) has to do the
   same if it calls the library.  `edit`'s, the only one, doesn't.
2. **The program's own functions called by the library** (`atexit`'s, a signal's): in the program's RAM, so they're
   reached as they are.  *Tried.*  A program with code in banks of its own is linked as today.
3. **A child in a bank** (`bank_call`) shares its parent's library through the parent's exports file.  *Tried: the same
   children, not built again, work with parents linked this way.*  The file should list the whole table, so that a child
   can call all of the library, not only what its parent uses.  It's some 4.7K then (`t_bank`'s was 1.6K).
4. **A program with its own `putchar` or `malloc`.**  Today the linker uses the program's everywhere.  *Tried: the
   program's calls use its own, and the ROM's `printf` goes on using the ROM's.*  No program of HydraOS's has
   one, and the C chapter says it.
5. **A `FILE*` of 0**, as `fopen` gives for a file it can't open, used all the same.  Its flags were then read at address
   1, which is `$01`, the task's paged ROM bank.  For a program with its own library that's 0, "not open", so each call
   gave an error and no harm was done.  With `clib` it's the library's bank, 35 now, whose bits say "open": `fputs`
   prints on the console, and `fclose` writes 0 there, which takes the library away.  *Tried: a small program with both
   links.  The first gave -1 each time and ended as it should; the other stopped with `brk`.*  So the library's `stdio`
   refuses 0 itself, in both links (`hyfflags.s`), with an `ungetc` of its own in place of cc65's.  Of the 27 programs
   whose size that changed, 17 came out 12 to 21 bytes smaller and 10 came out 18 to 22 larger.

---

<a id="ram"></a>
### **4. The library's own RAM**

The library's variables must be at one address in every program, for good.  They are 717 bytes:

| What | Bytes |
| :-- | --: |
| `hy_spawn`'s arguments | 176 |
| `printf`'s buffer and what it counts | 170 |
| `stdio`'s buffer and tables | 166 |
| The numbers' calls (40), what runs at the start and the end (37), `strerror`'s text (32), the arguments (25), and what's small: files, the calls' registers, `atexit`, the heap, `errno` | 205 |

* **Where:** at the top, `$7C00` to `$7EFF` (768 bytes), with the C stack starting below it.  Above it nothing moves
  when a program grows, and the loader needn't put zeros in each file.  `clib`'s start clears it and puts the starting
  values in.
* **18 of its names are used by programs or by the parts left out** (`errno`, `stdin`, the files' buffers, the calls'
  registers).  They come first, in a set order, so that a change to the library's private variables moves none of them.
  (The trial counted 26.  The others turned out to be used only inside.)
* **Two parts, each with a set start:** what has a starting value from `$7C00`, 128 bytes, and what starts as 0 from
  `$7C80`, 640.  Without that, one more starting value would move every address after it.
* **Room to grow:** 14 bytes in the first and 37 in the second.  `hy_spawn`'s 176 could come down.
* **The zero page:** the compiler's 26 bytes are at `$22` to `$3B`, and a program's own start at `$3C`.  They are at
  `$22` today only because the linker puts them there; the link file has to say it.
* **A program that prints nothing** pays for variables it doesn't use, and still gains: `code`, the smallest, 125 bytes.

---

### **5. What's fixed for good**

HydraOS's own C programs are in the same ROM as the library, so they always agree.  A program on an SD card may be older
or newer than the ROM.  **HydraOS 2.0 is the release that says programs may rely on it.**  From it on:

* **Entries are added at the end and never moved or taken away**, as with the system calls.  A list, `clib.def`, says
  which, as `api.def` does.  The build makes the table and the library of names from it, and stops if an entry isn't in
  its place.
* **The 18 names in RAM and the hex digits' table** have the same rule.  The table comes before the jumps, where a
  change of code doesn't move it.
* **The program knows how many entries its library had.**  A ROM with fewer makes it end with a message, not crash, and
  so does a ROM with no `clib`.  *Tried, both.*  The message is the same for both: "needs a newer ROM's C library".  It's
  printed (on `stderr`), as the shell alone would show nothing, and it's the task's status, which keeps 31 characters.
* **`FILE` stays opaque**: no program may look inside.  None does.
* **A cc65 newer than the ROM's** may pass arguments to its own routines another way, or want routines that aren't in
  the table (those it brings with it).  The project has its own copy of cc65, so when that changes is under your
  control.

---

### **6. Two ways to link, and which is the usual one**

| | `hydra.lib` (as today) | `hydra-rom.lib` (names, and what isn't in the ROM) |
| :-- | :-- | :-- |
| Runs on | Any HydraOS with the same system calls | A HydraOS with this `clib` or a newer one |
| `$A000` | The program's | The library's |
| For | Programs that use `$A000`; other systems | Everything else |

The build uses the second for `/rom/bin` and the samples unless a program's folder says otherwise: a file
`clib` in it, with the word `own` or `rom`.  `node build.js prog DIR` goes by that file too, and links with `hydra.lib`
without one.  A program with a link of its own (`NAME.cfg`) can't have `rom`, and the build says so.  **For your own
programs I'd keep `hydra.lib` the default for the first release**, so that a program you give someone runs on their
machine, and change it once a `clib` has been in a ROM for a while.

**The base and HydraOS.**  The library has two parts since step 11 of [REVIEW.md](REVIEW.md#steps): its core in
`base/sdk/c`, and HydraOS's additions, with a `printf` of its own, in `hydra-os/sdk/c`.  So `clib` belongs to a system,
not to the base:

* `base/tools/ctarget.js` makes a `clib` from a system's library and its list, and `base/sdk/c` has its start and the
  second `crt0`.
* HydraOS's list is `hydra-os/sdk/c/clib.def`.  A program for HydraOS and one for another system were never the same
  file, as each has its own library today.
* `tinyos` has one C program and needs none.

---

<a id="steps"></a>
### **7. The steps**

Each can be stopped after, and leaves the build and the tests passing.

| Step | What | How it's checked | Size |
| --: | :-- | :-- | :-- |
| 1 | *Done, 28 December.*  `clib.def`; the build makes the bank, the table, `hydra-rom.lib` and its link file, with `clib` second in `rom.txt`.  No program uses it yet | Every other file as it was, byte for byte; the build fails if the bank or its RAM overflows, or an old entry or name has moved | Medium |
| 2 | *Done, 28 December.*  `stdio` refusing a `FILE*` of 0; the second `crt0`, with its check and messages; `signal.s`'s six lines; exports with the whole table.  The C library's tests linked both ways | The tests' programs run both ways on both boards; the signals of section 3, and a ROM with an older `clib` and with none, as tests | Medium |
| 3 | *Done, 28 December.*  The ten programs of `/rom/bin` and the samples | Their tests, and the RAM and times of section 1 | Small |
| 4 | *Done, 28 December.*  The documents: how to choose, the five places, the RAM's map; `hydra-rom.lib` and `hydra-rom.cfg` in the SDK, `bin/sdk/c` | The books' own checks | Small |
| 5 | *Done, 28 December, but for one choice.*  HydraOS 2.0 says that the table is fixed.  To make it the usual way for your own programs is for a later release | A checksum of the released names and addresses, in `clib.def`: the build stops if one changes | Small |

**Step 5, as built:**

* **A line `release 2.0 45C1AE72` in `clib.def`**, after the last entry.  The number is worked out from every name above
  it that a program can have in it, with its kind and its address, in order.  `romlib.js` works it out again at each build,
  and stops if it isn't the same.
* **It finds what the rules before it didn't**: two entries whose names are exchanged.  Every address is then in its place,
  and every program linked before calls the wrong function.
* **New names go after that line**, and a release that adds some gets a line of its own.
* **The test `clibrom`** tries a released name exchanged, moved and taken away, and each is refused.
* **Your own programs still get a copy of their own** if they don't choose, as section 6 advises for the first release with
  a `clib` in it.
* The ROM images are the same, byte for byte, as before it.

**`printf`'s zeros, mended after step 4** (28 December).  `printf ("%05d", -42)` printed `00-42`: cc65's `printf` pads a
number as it does any text.  An integer's zeros go between its sign or `0x` and its digits now, as C has them.  With it:

* A precision gives an integer at least so many digits (`%.3d` of 42 is `042`); it cut them off (`%.1d` of 42 was `4`).
* `-` wins over `0` (`%-05d` of 42 was `42000`), and the flags come in any order (`%0+5d` printed `5d`).
* `%#o` of 0 ended the program with `brk`: a byte was left on the 6502's stack.  `%o` of a negative `int` is its
  16 bits (it was written as a `long`).
* A width below 0 from the arguments (`%*d`) is a `-` and the width; a text's precision can be 0 (`%.*s`).
* `%#x` of 0 is `0`, as C has it (it was `0x0`: mended a few hours after 2.0 came out, and in its files since).  `%p` of a null pointer is still `0x0`.
* For the Hydra's numbers (`%N`, `%{x}d`), `0`'s zeros go after a minus sign too.

Both links have it, and none of the table's addresses moved: the C programs in `/rom/bin` and the samples are the same,
byte for byte.  A program with a copy of its own is 255 bytes bigger, if it prints with `printf`.  The tests are
`cprintf` and `cprintfrom`.

The base has it too (`base/sdk/c/lib/printf.inc`), in place of cc65's, for a system that hasn't a `printf` of its own.
HydraOS's `_printf.s` is that file and the Hydra's numbers, so there's one `printf` to mend.  The test `cbase` has the
base's.

**Step 4, as built:**

* **[The C chapter](../../09-programming/c.md#which-c-library)** has the choice, what to look out for, and a program's RAM
  with either library.  The SDK's README has a shorter one, as it goes with the SDK folder.  It said too that the table could
  still change, until step 5.
* **The SDK folder** (`hydra-os/bin/sdk/c`) has `hydra-rom.cfg` and `lib/hydra-rom.lib`.  The test `csdkfolder` makes a
  program from that folder alone, with the chapter's own commands, linked each way, and runs both.
* **The books**: all 1,539 examples were typed again in the emulator, and 30 differed: `mods`, the disks' sizes, and a few
  times and banks that moved.  They're put right, with the answers in the course guide that count or quote them.  The
  manual says why a sample needs the ROMs it came with (section 28.16), and the course guide lists the message.
* **The PDFs** were made at the next release, 2.0, as they always are.

**Step 3, as built:**

* **The change is one word** in `hydra-os/build.js`: which library a folder has if it doesn't say.  It's the ROM's for
  `hydra-os/programs` and the C samples (the games' `harn` too), and its own copy for the rest: the tests' programs, the
  games, and `node build.js prog`.  No program's source changed, and none needed a file `clib`.
* **The ROM is 89 of its 96 banks**, from 94.  The ROM disk's files are 642,919 bytes, from 728,356.
* **The ROM and the card go together from here.**  The new card's C samples need a ROM with `clib`; on an older one they
  say so and stop.  The old card's work with the new ROM.  *Tried, both:* `hello`, `ctest` and `race` of each kind, with
  the ROMs of this step, of steps 1 and 2, and of the day before.
* **The tests**: the 111 that run one of these programs or see the ROM's layout, on both boards.  Between them they run
  all ten programs and all sixteen samples.  The test `csdkrom` became `csdkown`: the card's `ctest` and `ntest` have the
  ROM's library now, so it's the copy with its own that's linked besides (`obj/clib/own`).

**Step 2, as built:**

* `base/sdk/c/clib/crt0.s` is the second start, 231 bytes with its header.  `hello` is 379 bytes with it (the trial's was
  488), and 5,984 with its own library.
* `signal.s` is one source for both links; `romlib.js` assembles it a second time for the ROM's.
* **The C library's tests run both ways**: the build links `t_clib`, `t_bank`, `ctest` and `ntest` both ways, from the
  same sources.  The tests are `cargs`, `cfiles`, `csignal`, `bankprog` and `csdkown` with a program's own copy, and
  `cargsrom`, `cfilesrom`, `csignalrom`, `cbankrom`, `c` and `cnum` with the ROM's.
* **The five places**, each in one of those: 150 signals to a program working with the numbers, whose handler prints
  (with the `signal.s` of the other link, that test fails: 1,024 wrong results); `atexit`'s functions and `abort`;
  children in banks, with an exports file that lists the whole table; a `putchar` of the program's own; and a `FILE*` of
  0 given to all of `stdio`.
* **The ROMs that can't run one**: `cromnone` (no `clib`) and `cromold` (one entry fewer).
* The emulator's guards know both builds of a program, so they watch the C stack in either.

**Step 1, as built:**

* [`hydra-os/sdk/c/clib.def`](../../../hydra-os/sdk/c/clib.def) is the list, and says its own rules.
  `base/tools/romlib.js` makes the rest from it, and `base/sdk/c/clib` has the library's start and the bank's link.
* **Nothing else changed** in that step.  Of 2,303 files the build makes, the programs, the bank programs, the SD card's
  image and the game's ROM are the same byte for byte, and so are the 22 modules that were in the
  ROM before.  Only the ROM's three images differ (and a date inside a few of the build's own files).
* **The build stops**, and says which line, when an entry is gone or out of its place, a variable has moved, a name isn't
  the library's, a part in the ROM has a name the list doesn't, or the bank or its RAM is too full.  The test `clibrom`
  tries each with a changed list.
* **It adds about a second** to a build.  The names' parts are made many at a time, and kept until the list or the
  library changes.  There's one for each part of the library, so that a program with a `putchar` of its own can still be
  linked, and one for all of the compiler's own.
* **The ROM was fuller until step 3**: 94 of its 96 banks, from 93.
* **One thing the build can't see**: two entries' names swapped in the list by hand, both still in their places.  Hence
  the checksum in step 5, when the table is fixed.

---

<a id="trial"></a>
### **8. The trial**

On a copy of the tree at `344b2e47`: the bank linked from the library's own parts as built; a table, a start and a
`crt0` written by hand, and `signal.s` changed; and the programs' own object files, linked again.  No kernel code
changed.

* **HydraOS's tests** of these programs with the new files in place, 18 of them, on both boards: `cargs`, `cfiles`,
  `csignal`, `regexp`, `sed`, `diff`, `fat`, `tar`, `edit`, `as`, `db`, `dbover`, `dis`, `cnum`, `kcopy2`, `winsize`,
  `bankprog` and `bankrun`.  All pass.  The emulator's guards, which watch each task's C stack and code, were on, and
  found nothing.
* **The signals** of section 3, a program with a `putchar` of its own, and the two messages of section 5.
* **Samples** `ctest`, `philo`, `race` and `prodcons`, today's and the new side by side: the same results (2.0A).
* **Not tried:** the other samples (linked, not run), the game's tools, the board itself, and a build that makes all
  this.

---

### **9. Looked at and not chosen**

* **`XCALL` for every function**, as the numbers do: nothing to fix at `$A000`, but some 60 cycles on each call, too
  much for `strlen` or the compiler's own small routines.
* **The compiler's small routines in each program too**, to save the jump: they'd take back 1.1 to 2.9K of each one's
  RAM to win part of the 3%.
* **A second bank**, for what doesn't fit: it would need `XCALL`, so it's for large and slow things such as `scanf` and
  `strftime`.  It could come later, and changes nothing here.
* **C programs in the shell's code cache** ([RUN.md](RUN.md)): it saves loading, not RAM, and a C program of 13K doesn't
  fit its 8K window.
* **Only a lighter library**: a hook for `%N` takes some 900 bytes off a program that prints, and one for `hy_spawn`
  some 1.5 to 2K off those that only start others (estimate).  Both help the programs that stay as they are, but don't
  come near this.

---

### **10. Yours to decide**

1. **Build it now?**  *Yes (28 December): steps 1 to 4 are built.*
2. **The set**: 222 parts with 669 bytes free, as built and with `printf` mended, or fewer parts and more room.  *HydraOS 2.0
   has it as it is: names can be added to it, and none taken away.*
3. **The usual way to link your own programs**: as today at first, or the ROM at once.  *As today in 2.0; a later release
   can change it.*
