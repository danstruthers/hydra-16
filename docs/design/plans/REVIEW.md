## **A review of the kernel, HydraOS and their tools**

*A review, with proposals* (26 December 2026).  It says what could be better, and [what was decided](#decisions) the
same day; the review itself changed nothing.  It covers `base/` (the kernel, its drivers, the emulator, the build), all
of HydraOS in `reborn/`, the C interface, the utilities, and how the repository's folders are laid out.  It was read at
commit 98ae939f, the head of the branch `reborn`.

---

### **In short**

**The system is in good order.**  The kernel is careful and well tested, `base/` builds and passes its tests with
nothing beside it, names are mostly the same in every language, and I found no fault in the scheduler, the notes or the
namespaces' design.  What there is to do falls in seven groups:

1. **Merge the game's branch first.**  `origin/reborn-commands` has 1,452 commits that `reborn` hasn't, and 692 of the
   files it changes are in `reborn/`.  It already has several things this review would otherwise ask for: a build that
   keeps what hasn't changed, a cheaper scheduler, the tests split into files, the game in a ROM chip of its own.
   Renaming the folder before that merge turns 16 conflicts into 380.
2. **Some thirty faults, most of them a few lines each, should be mended before anything new is built.**  Six lose data
   or give a wrong answer without a word: a write error at a file's end is dropped, and `mv` then deletes the original;
   `sort *` and `grep` skip every file after the thirtieth; HyForth's `exit` throws away changed blocks; three are in
   the C library.  And GitHub's checks have failed since 18 December for an old reason, which hid twenty runs that
   failed for new ones.  ([Part 1](#faults), [9.1](#t1))
3. **Five changes would be felt every day.**  Scrolling on the Vera X screen could take a twelfth of the time (30 ms a
   line today on the 1.8D board), text on it a quarter; commands run 14-23% faster; HyForth's benchmarks take 38% less
   time; making a file in a big folder takes half as long.  All five were built and measured in trial copies.  ([Part
   2](#speed))
4. **The limit people will meet first is the length of a command.**  `rm *.txt` fails with 30 files.  For programs that
   run in the shell's own task, which is most of them, it's the shell's own check, and taking it out makes the shell
   smaller.  ([Part 3](#limits))
5. **The C interface is sound underneath but has holes.**  Fifteen findings, most at the edges its test doesn't reach; C
   can use 54 of the 103 system calls, and has nothing for GPIO, I2C, SPI, events, pipes or waiting on two things.
   ([Part 6](#c))
6. **The utilities are a good set for programmers and a thin one for general use.**  I'd add eight, in this order:
   `xargs`, `walk`, `man`, `test` with `seq` and `basename`, `sed`, `diff`, `tar`, and `fat` (read a PC's card).  They
   fit in the three ROM chips you have, if the comments are taken out of `/lib/as`.  ([Part 7](#utilities))
7. **`hydra-os/` in place of `reborn/` is easy; `base/` needs a disk to be a base for another system.**  The rename was
   done in a full copy: the ROM images come out byte for byte the same.  So was moving the disk driver, HydraFS and the
   tools' shared library into `base/`: the same images again, with no change to either build script.  The game moves out
   to a folder of its own.  ([Parts 8 to 11](#base))

**The ten I'd do first**, by what each is worth for its size:

| | What | Where it's described | Size of the change |
| --: | :-- | :-- | :-- |
| 1 | GitHub's checks pass again, and check the ROM images too | [9.1](#t1) | four expectations, five line-end rules |
| 2 | CLOSE reports the last write's error; `cp` and `mv` look at it | [1.1](#f1) | some 20 lines |
| 3 | The C library's file and argument faults | [1.2](#f2), [1.3](#f3) | some 100 lines |
| 4 | HyForth keeps blocks at `exit`, and refuses `to` on a word that isn't a value | [1.4](#f4), [1.5](#f5) | some 30 lines |
| 5 | A note to one program no longer wipes what you're typing in another | [1.6](#f6) | some 30 bytes |
| 6 | A driver refuses a word where it needs a number, and takes a file of commands | [1.7](#f7) | 40 bytes a driver (estimate) |
| 7 | rc: "too deep", a failed pipeline, `cp -r` into itself, the argument limit | [1.8](#f8), [3.1](#l1) | some 40 lines |
| 8 | The Vera X screen's scrolling and text | [2.1](#s1) | 377 bytes, built |
| 9 | The kernel's name lookup and needless far calls; the disk's folder scan | [2.2](#s2), [2.4](#s4) | built |
| 10 | The tools take only what they use of their shared library | [4.1](#r1) | built; `as` must learn `.ifref` |

---

### **How it was done, and how to read it**

Sixteen reviewers each took an area (the kernel; the rest of the base; storage and sound; the console, video and
start-up; rc and its tools; HyForth; hylang; HyBASIC and the numbers; the grid; C; the emulator and tests; the build) or
a question across all of them (names, duplicates, the utilities, the rename).  I checked the findings that matter
against the code, ran many of them again myself, and dropped those that didn't hold ([Part 13](#left)).

Each finding says how it's known:

* **seen**: run in the emulator by the reviewer, and it did what's written here; **seen twice**: and again by me;
* **built**: a trial change was made in a copy and measured.  The tests named passed; *the whole suite was not run on
  any trial*;
* **read**: from the code only;
* **estimate**: a reckoning, not a measurement.

Nothing was tried on a board.  "1.8D" is 3.58 MHz and "2.0A" 7.16 MHz.  **Every finding is also in `reborn-commands`
unless it says otherwise**: I compared that branch's files.  Where a choice was made on purpose and I'd still change it,
it says so.  File and line are at 98ae939f.

The reviewers' own reports have more detail, the smaller findings, and what each dropped.  They aren't in Git; [Part
14](#reports) says where they are.

---

<a id="faults"></a>
### **1. Faults, worst first**

**These were mended the same day**, but for one that `reborn-commands` already has, and [9.1](#t1) with them: [Part
15](#mended) says how each now behaves, and what was left.  What follows is as it was found.

<a id="f1"></a>
#### **1.1 A file's last part can be lost with no message, and `mv` then deletes the original**

* **Where:** `base/kernel/file.s:159-197` (`K_CLOSE`); `reborn/programs/cp/cp.s:326-330`,
  `reborn/programs/mv/mv.s:142-153` and `331-337`.
* **Today:** a file's last block and its new length are written as it's closed.  The driver does report an error there,
  but the kernel drops it and says all is well, and `cp` and `mv` wouldn't look.  With one write refused, `mv` of a 64K
  file left 8K of it, removed the source, and ended with success (*seen* by the reviewer; I read both ends of the code).
* **Change:** CLOSE closes the file as now, then gives the error; `cp` and `mv` look at it, and `mv` keeps the source.
  `rc` looks at it for `>`.
* **Gain:** no silent loss.  **Costs:** some 10 bytes of BIOS page 4 (828 free), a few in each tool.  **Risk:** a
  program that takes C = 1 from CLOSE to mean "still open": look through the callers.  The CLOSE entry in the Technical
  Reference changes.

Two more belong with it:

* **The error can go to the wrong program** (`reborn/modules/storage/storage.s:1820-1880`).  A block kept back is
  written when someone else needs the buffer, and that someone gets the error: `cp: /ram/a: medium error`, naming a file
  on a healthy disk (*seen*).  Keep the error with the file it belongs to, and give it at that file's next write or
  close.  60-80 bytes (estimate).
* **Slow cards are given up on too soon** (`storage.s:1346-1410`).  The wait after a write is a count of tries, so it
  depends on the board: 100-120 ms for the Vera X's card on a 1.8D, 265-280 ms by the VIA, 450-500 ms on a 2.0A
  (*seen*).  The SD specification allows 250 ms, and 500 ms for larger cards (from memory: check it).  Nothing is tried
  a second time.  Count ticks instead, and try once more, unless the card no longer answers.

<a id="f2"></a>
#### **1.2 `sort *` and `grep` skip every file after the thirtieth**

* **Where:** `reborn/sdk/c/lib/mainargs.s:12`, `42-43`: a C program's `argv` holds 32 entries, and the rest are dropped.
* **Today:** in a folder of 40 files, `cat *` reads 40, `sort *` 30, `grep . *` 29, each with a success status (*seen
  twice*).
* **Change:** room for 90 (all that 176 bytes of arguments can hold), or `argv` on the C stack, sized to fit.  *Built*:
  35 arguments arrive.
* **Costs:** 116 bytes of a C program's RAM as a constant, almost none on the stack.  **Risk:** very low.  With
  [3.1](#l1) it should be on the stack.

<a id="f3"></a>
#### **1.3 Three ways the C library damages files**

* **`open` empties a file it then refuses to open** (`reborn/sdk/c/lib/open.c:25-39`).  With `O_CREAT | O_EXCL |
  O_TRUNC` on a file that exists the answer is rightly "exists", but the file is now 0 bytes (*seen*).  Go straight to
  CREATE when `O_EXCL` is asked for.
* **`rename` to another folder renames in the old one** (`reborn/sdk/c/lib/sysfile.s:42-90`).  `rename ("/ram/b",
  "/ram/dir/c")` makes `/ram/c` and says it worked (*seen*).  It should fail, or copy and remove as `mv` does.
* **Append isn't append** (`reborn/sdk/c/lib/open.c:41-43`).  It's one seek as the file is opened, so after a seek, or
  with two programs writing one log, text is written over (*seen*).  Seek to the end before each write.
* **Risk:** low for all three.  `docs/design/status.md` lists `O_APPEND` as done.

<a id="f4"></a>
#### **1.4 HyForth's `exit` loses changed blocks**

* **Where:** `reborn/forthlib/shell.s:1354-1378`.  `bye` writes changed blocks; `exit` and `exits` don't.
* **Today:** `lib block`, `1 block 1024 char Z fill update`, `exits 0`: `blocks.fb` is 0 bytes (*seen twice*).  `exit`
  is the usual way out of the login shell.
* **Change:** `jsr blk_end` before the flush.  3 bytes.  **Risk:** none seen.

<a id="f5"></a>
#### **1.5 A slip with `to` or `is` ends the login shell**

* **Where:** `reborn/forthlib/coreext.s:263`, `343`, `353`: neither checks that the word is a VALUE or a DEFER.
* **Today:** `: foo 42 . ;` then `5 to foo` then `foo`: the login shell ends without a word (*seen twice*).  `9 to c3`
  on a constant gives 17.
* **Change:** check, and say "invalid name argument".  Some 40 bytes (estimate).  **Risk:** low.

<a id="f6"></a>
#### **1.6 A note to any program wipes the line being typed**

* **Where:** `reborn/modules/cons/cons.s:4434-4447` (`flush`), and the same in `base/modules/ser/ser.s:185`.
* **Today:** when a note ends any program's wait on the console, whichever window it's in, the console empties the line
  of the window *shown*.  I typed `echo ABCDEF`, with a background job killed halfway: the screen showed all of it and
  rc ran `DEF` (*seen twice*).  Ending a background job, or an alarm in another window, does it.
* **Change:** remember who waits for each window's line, and clear only theirs.  25-30 bytes of cons's first bank
  (estimate), which has 71 free; see [4.4](#r4).  **Risk:** low; Ctrl-C at a prompt must still clear its own line.

<a id="f7"></a>
#### **1.7 A driver takes a word for the number 0, and drops all but the first line**

* **Where:** `base/sdk/asm/srvlib.s:1131-1206` (`srv_number`) and `:430` (`srv_writectl`), used by every driver.
* **Today, all with a success status** (*seen*; the first two twice):

| Typed | What happens |
| :-- | :-- |
| `echo out red >/dev/gpio/ctl` | pin 0 becomes an output |
| `echo volume loud >/dev/sndctl` | the volume is 0 |
| `echo volume 65636 >/dev/sndctl` | the volume is 100 |
| `echo history off >/dev/wctl` | the window's history is thrown away |
| `cat settings >/dev/sndctl` (several lines) | only the first line is done |

* The books promise otherwise: "a bad command is `E_INVAL` and changes nothing" (`docs/09-programming/servers.md:130`).
* **Change:** `srv_number` notes which words were whole numbers that fit; a handler asks for "argument 2 as a byte" and
  gets an error if it isn't.  Take `0x40` as well as `$40`, which rc reads as a variable.  A write of several lines
  takes the first and answers how much it took; the kernel already sends the rest (`base/kernel/file.s:337`; *read*, not
  built).
* **Gain:** the promise kept, two private checks gone (`vid.s:2081`, `snd.s:521`), settings files that work.  **Costs:**
  some 40 bytes in each driver (estimate).  **Risk:** a script that counts on 0 fails, with an error.

<a id="f8"></a>
#### **1.8 rc: five that a script meets**

| What | Where in `reborn/` | Today | Change |
| :-- | :-- | :-- | :-- |
| **"Too deep" for good** | `modules/rc/rc.s:675-700` | After eight errors inside functions, every function says `rc: too deep` until a new shell (*seen twice*) | `stz fn_depth` in `rc_abort` |
| **A missing program counts as success** | `modules/rc/exec.s:1394-1421` | `echo a \| nosuch && echo WRONG` prints WRONG (*seen twice*) | The status is an error when the last stage can't start, as `docs/05-rc.md:177` says |
| **`cp -r d d/sub` copies itself into itself** | `programs/cp/cp.s:252-268` | 15 levels deep, till the names are too long (*seen twice*), and then `rm -r` can't remove them (*seen*) | Refuse a destination inside the source; some 60 bytes |
| **An empty argument ends the list** | `modules/rc/exec.s:1108-1146` | `/bin/echo a '' b` prints `a` (*seen twice*); `wc '' file` waits for the keyboard (*seen*) | Refuse it with a message, or give the format a way to say "empty" |
| **Half a line is run after an error** | `modules/rc/rc.s:703-710` | Only `rc -i file`: `atus $status` was run, cut from `echo status $status` (*seen*) | Skip to the next new line |

* rc's bank has 10 bytes free, so do [4.3](#r3) first, or [3.1](#l1), which gives 4 back.

<a id="f9"></a>
#### **1.9 Wildcards stop at 255 names without saying so**

* **Where:** `reborn/modules/rc/word.s:930`, `1063`, `1078`; `reborn/modules/rc/mem.s:259-274`.
* **Today:** `x=(*)` with 300 files gives 255 and no error.  With exactly 256 it would give none (*read*).  It also
  reads a name at a time, starting from the top: 300 names on a card take 206 s, where `ls` takes 29 (*seen* by the
  reviewer; my own try got only to 152 names, which were right).
* **Change:** read 512 bytes at a time as `ls` does, and say "too many names".  Some 40 bytes (estimate).  **Risk:**
  `*/*` needs its place kept for each level.

<a id="f10"></a>
#### **1.10 Smaller faults**

| What | Where | Today |
| :-- | :-- | :-- |
| C: a signal handler that makes a `hy_` call spoils the main program's | `reborn/sdk/c/lib/hyregs.c:7`, `hycall.s:24` | 127 wrong answers with 400 signals (*seen*).  Keep and put back 16 bytes round the handler |
| C: a caught Ctrl-C ends standard input for good | `hyfile.c:42-43` | The next read says end of file, for ever (*seen*) |
| C: output lost at the end of a program | `hyfile.c:20-23` | What an `atexit` function prints; and everything, if five are registered (*seen*; cure *built*) |
| C: a sixth `fopen` spoils the caller's variables | cc65's own `fopen.s` | A counter read 9221, not 5 (*seen*; cure *built*).  A fault of cc65's, worth reporting to them |
| C: `bank_call` spoils them too, when the child can't be loaded | `bankprog.s:299-310` | *Seen* |
| HyForth: a note for `on-note` is lost at the prompt | `modules/forth/ftext.inc:221-229` | The handler never runs (*seen*) |
| HyForth: `quit` inside `output-of` leaves a dead console | `finterp.inc:872` | *Seen*; 6 bytes |
| `/proc/N/ns` and `/proc/N/fd` give one reader the other's text | `base/modules/kdev/kdev.s:2954-2992` | Both share one buffer (*seen*) |
| A RAM disk stopped can't be started by `disk-start`, which says it worked | `storage.s:2585`, `disk.hl:39`, `disk.fs:18` | *Seen* |
| `exportfs -r root` lets a name with `/` in it out of the root | `programs/exportfs/exportfs.s` (`t_walk`, `t_create`) | *Read*, not run.  Ordinary 9P programs never send one |
| Dates from March 2100 are a day wrong in `ls -l`, and broken in HyBASIC | `toollib.s:950`, `basic/sys.inc:718` | *Seen*; see [4.2](#r2) |
| `run.js -i` never tells the Hydra how big the terminal is | `base/sim/lib/acia.js:161`, `base/sim/run.js:349` | Only the first character of the message is sent (*read*) |
| The emulator's `--changed` runs every test | `base/sim/test.js:15`, `56` | Its default branch, `reborn-game`, is long merged.  **Done in `reborn-commands`** |
| `your-own-os.md`'s recipe for tests fails with two or more | `base/sim/test.js:55` | *Seen*; see [8.2](#b2) |

---

<a id="speed"></a>
### **2. Speed**

<a id="s1"></a>
#### **2.1 The Vera X screen copies 56 rows for every new line**

* **Where:** `reborn/modules/vid/vid.s:1040-1105` (`region_up`, `copy_row`).
* **Today:** the chip can scroll the whole screen for almost nothing, but the driver uses that only when the *whole*
  screen scrolls.  The bar, the header and the footer are on by default, so it never does.  Each new line at the bottom
  copies 56 rows: 108,700 cycles, **30 ms on a 1.8D**.  `consbench.js` measures only the serial console, so it didn't
  show.
* **Change:** scroll the whole screen, and move the three fixed rows back.  Then send plain text through the terminal a
  run at a time, where today every character passes every test (`reborn/modules/cons/vt.s:863-914`, `1517-1578`,
  `3438-3554`).
* **Gain** (*built*; 12 console and video tests pass on the 2.0A, 8 on the 1.8D; the screen's contents are the same):

| 1.8D, cycles | Today | With both |
| :-- | --: | --: |
| Screen: a short line at the bottom | 108,736 | 9,157 |
| Screen: a character of 80-column text | 1,760 | 444 |
| Serial line at 115200: a character | 740 | 570 |
| A character into a window not shown | 386 | 139-160 |

* **Costs:** 69 bytes of vid, 308 of cons's second bank (878 free).  **Risk:** low for the first, medium for the second,
  which is the terminal's main path.  The fixed rows may flicker for a millisecond: look at a real screen.
* **On purpose?**  `docs/04-drivers/video.md` says a region scrolls by copying, but that was before the bar was on by
  default.

<a id="s2"></a>
#### **2.2 The kernel looks up every name three times over**

* **Where:** `base/kernel/ns.s:166-189`, `978`, `1014`, `1318`; forty needless far calls,
  `base/kernel/kdefs.inc:134-137`; `file.s:186-187`, `1427-1443`.
* **Today:** opening a file scans the whole table of mounts, 255 entries, three times: half the cost of an OPEN, all of
  it in the kernel's task, which is never preempted.  Forty calls inside the kernel go the long way to routines that are
  always there.
* **Change:** keep how many entries are in use, and gather the matches in one pass; call the forty directly; don't copy
  12 bytes nobody reads.
* **Gain** (*built*): an OPEN 33,710 to 19,757 cycles, a CLOSE 4,011 to 3,201, and 1,234 bytes of the kernel's pages
  back.  Whole commands were 14-23% faster on the 1.8D and 9-20% on the 2.0A; that includes the reviewer's scheduler
  change, and `reborn-commands` has one of its own, so expect a little less.  23 of the base's 34 tests and 6 of
  HydraOS's were run, and passed.
* **Risk:** low.  *The scheduler*: looking at free task slots cost 1,240 cycles a tick; **done in `reborn-commands`**
  (some 650).

<a id="s3"></a>
#### **2.3 HyForth compiles variables, constants, `*` and number printing the long way**

* **Where:** `reborn/modules/forth/fcomp.inc:204`, `784-799`, `879-920`; `fmath.inc:6`.
* **Today:** a variable is a call to a routine that calls another; `*` makes a 32-bit product and drops half of it.
* **Gain** (*built*): the 20 benchmarks 4,701 to 2,929 ms, `digits` 1,060 to 280.  The whole Forth 2012 suite and 7 more
  tests pass on the 2.0A.
* **Costs:** 259 bytes of the core's bank (1,225 free); a variable takes 9 bytes in a definition, not 3.  **Risk:** low;
  `see` may show a variable as its address until it's taught otherwise.  A word whose DOES> is applied after another
  definition has compiled it would keep its old meaning there (not a standard use).

<a id="s4"></a>
#### **2.4 The disk looks a block up again for each name in a folder**

* **Where:** `reborn/modules/storage/hfs/srv.s:1334-1345`, `540-549`; `hfs/write.s:1786`, `1853`.
* **Today:** making a file in a folder of 400 takes 13.0 s on a 1.8D.  Listing also starts again from the top at each
  read.
* **Change:** keep the block while its 8 names are looked at.  Then look for the name and a free place in one pass, and
  remember where a listing had got to.
* **Gain:** 13.0 to 6.0 s with 20 bytes (*built*; `fs`, `wcache` and `ramw` pass); about 3 s with the second step
  (estimate).  **Risk:** low.

<a id="s5"></a>
#### **2.5 Others, by what each gives**

| What | Where in `reborn/` | From, to | How known |
| :-- | :-- | :-- | :-- |
| HyBASIC's memory collection walks every number in every array | `modules/basic/gc.inc:458` | 3.4M to 0.37M cycles with an array of 3,000 (0.95 to 0.10 s on a 1.8D) | *Built*; BASIC's suite passes |
| HyBASIC reads every literal, even `5`, through the numbers library | `modules/basic/lex.inc:571` | 510 lines start in 24% less time | *Built* |
| `-1` isn't a constant to HyBASIC | `modules/basic/expr.inc` | `IF A = -1` 746 to 364 cycles | *Built* |
| surf asks for each colour's two numbers again at every change of style | `surfer/surfer.inc:3185-3281` | A page down 29% less work, 0.15-0.2 s on a 1.8D | *Built*; pages the same, tests not run |
| surf draws the whole page for a key that does nothing | `surfer.inc:3862-3876` | 0.5 s a key on a 1.8D | *Seen*; gain estimated |
| hylang loads `events` and `page.hl` as text | `romfs/lib/hylang/` | 4.6 s and some 10 s on a 1.8D, to almost nothing, from a second snapshot | Estimate.  Do the next row first |
| hylang's collector goes over its whole library each time | `modules/hylang/heap.inc:1066` | 0.34 s at the least to about half | Estimate; EVENTS.md suggests it too |
| `grep` runs its whole machine for a plain word | `programs/grep/grep.c`, `match` | 8.5 s for a 21K file on a 2.0A; ten times less with a plain search first | *Seen*; gain estimated.  **Done** with `sed` ([7.2](#u2)): five times less |
| `/pc` makes two calls for every byte that comes in | `modules/cons/cons.s:964-966` | Reading at 115200 takes 21% fewer cycles; 11 bytes | *Built*; `pc` and `9p` pass |
| C's `putchar` | `sdk/c/lib/fwrite.c:12-26` | 1,523 to 483 cycles; 77 bytes | *Built* |
| Every block from a card is copied once more than it need be | `modules/storage/storage.s:1905-2069` | About 14% of reading, up to 20% of writing | Measured cost; gain estimated |
| Opening a file in a driver starts its table again for each entry | `base/sdk/asm/srvlib.s:686`, `831` | `/dev/time` 64,537 to 49,500 cycles; 17 bytes a driver | *Built*; the base's 34 tests pass on both boards |
| HyForth's login reads five libraries one by one | `forthlib/`, `romfs/lib/forth/startup.fs` | 0.8 s to the prompt on a 2.0A (1.6 on a 1.8D); 0.12 less (0.24) from one file | Estimate |
| rc looks for every command in the folder you're in first | `modules/rc/rc.s:891` | 19 ms a command | *Seen*.  On purpose: `path=(. /bin)` is Plan 9's.  I'd suggest `(/bin .)`, which is also safer |

The serial line at 115200 sends some 6,750 characters a second on a 1.8D where 9,600 would fit
(`base/lib/serial.inc:99-110`).  The gap is there for the Rockwell chip's sake.  A little of it could go, but only by
trying it on real boards.

---

<a id="limits"></a>
### **3. Limits a user meets**

<a id="l1"></a>
#### **3.1 A command's arguments may be 175 bytes in all**

* **Where:** `reborn/modules/rc/exec.s:1147-1172` (`aput`); the kernel's own, `base/include/layout.inc:208-210` and
  `base/kernel/load.s:265-277`.
* **Today:** `rm *.txt` with 30 files, or `cp` with two long paths, gives `rc: args too long` (*seen twice*).  Nobody
  would guess the way round, `for(f in *.txt) rm $f`.
* **What was found:** there are two limits, and only one is needed.  A program run in the shell's own task (`cp`, `mv`,
  `rm`, `ls` and most others) reads the shell's own copy of the arguments, so the kernel's 176 bytes don't matter to it.
  The limit there is a check in rc.
* **Change:** 1. take the check out for programs run in place: rc gets 4 bytes *smaller* (*built*: `cp` with two
  95-character paths, `rm` of 22 long names, `wc` with 350 bytes).  HyForth's shell has a limit of its own to lift
  (`reborn/forthlib/shell.s:340`).  2. `xargs`, for lists of any length ([7.2](#u2)).  3. Later, for C programs and
  pipelines: the kernel puts a long list in the new program's own memory, below what it may ask for.  No program
  changes, since they're given the address.
* **Risk:** small for 1; medium for 3 (`SPAWN`, `EXEC` and `/proc` each need it).
* **Built** (December 2026): all three.  `ARGS_LONG`, 4,096 bytes, for a task of its own (`base/kernel/load.s`:
  `l_place`); rc's memory, some 5,000, for a program run in place.  `/proc` has a long list's first 174 bytes.  hylang's
  memory is full, so it still takes 176; `HX_ARGTOP` is 0 in a game with swapped parts, so it does too.

<a id="l2"></a>
#### **3.2 `ls` in a folder of about 100 files: "out of memory"**

* **Where:** `reborn/sdk/asm/toollib.s:523-594`: the whole folder is read into memory first.  `rm -r`, `cp -r` and `du`
  do the same.
* **Today:** 96 names list, 104 don't (*seen*; with 120 files, twice).  `ls | wc -l` works, which confuses.
* **Change:** `ls` reads 512 bytes at a time and writes as it goes; the others go through the folder in parts.
  **Risk:** small for `ls`; `rm -r` must take care as names go.

#### **3.3 Others**

| Limit | Where | Suggestion |
| :-- | :-- | :-- |
| Up goes back four lines only | `reborn/modules/cons/cons.s:159` | Pack the lines end to end in the same 512 bytes: about 20 ordinary lines, no more RAM |
| `sort` stops at some 20K | `reborn/programs/sort/sort.c` | Keep the text in the task's RAM banks, as `edit` does.  On purpose, but worth lifting |
| `mv` can't move a folder | `reborn/programs/mv/mv.s` | Copy the tree, then remove it if every file was copied |
| HyForth leaves 17K of 27K at its prompt | `reborn/forthlib/` | Libraries' code into RAM banks, as your own words' code is: 5-6K more (estimate); the largest job here |
| Two groups of system calls are full (tasks 31 of 32, memory 15 of 16) | `base/spec/api.def` | Decide now where the next goes: the unused end of a roomy group can become a new one, and no address changes |
| One ABI number, and a program must match it exactly | `base/kernel/load.s:541` | Keep the lowest ABI still served as well, so that an addition doesn't turn old programs away |

---

<a id="room"></a>
### **4. Room, and things written more than once**

<a id="r1"></a>
#### **4.1 Every tool carries the whole of the tools' library**

* **Where:** `reborn/sdk/asm/toollib.s`, included by 36 programs, `surf`, `textsurf` and `play`.
* **Today:** 50,676 bytes of the 36 programs can't be reached.  `clear` is 3,085 bytes and needs 832.  surf's first
  bank, "nearly full", has 1,109 bytes of it.
* **Change:** put `.ifref` round each routine, so that a program takes what it uses.
* **Gain** (*built*; 19 tests pass over two trial builds): the paged ROM 94 to 90 banks; 19 commands typed once each 8%
  quicker; surf gets its room; the libraries-in-a-bank step of [RUN.md](RUN.md) isn't needed.
* **Risk:** the Hydra's own `as` doesn't know `.ifref`, and must still assemble the library from `/lib/as`.  Teach it
  first, and add the sample `upper` to its test.

<a id="r2"></a>
#### **4.2 The calendar is written six times, and two are wrong in 2100**

* **Where:** `base/modules/kdev/kdev.s:411`, `reborn/modules/cons/cons.s:6148`, `reborn/sdk/asm/toollib.s:950`,
  `reborn/modules/basic/sys.inc:718`, `reborn/modules/hylang/system.inc:2562`, `reborn/forthlib/facility.s:76`.
* **Change:** one kernel call, seconds to a date; or one include file in `base/sdk/asm`, which adds nothing to the ABI.
  **Gain:** 700-900 bytes (estimate), one rule for leap years.  I'd take the include first.  The console's own copy was
  made on purpose, so as not to wait on another driver; an include keeps that.

<a id="r3"></a>
#### **4.3 rc's bank: 10 bytes free, or 1,433**

* **Where:** `reborn/modules/rc/builtin.s:626-768`, `865`.
* **Change:** `bind`, `mount`, `unmount` and `newns` become small programs in `/rom/bin`, as in Plan 9.  They run in the
  shell's own task, so what they change stays changed.
* **Gain** (*built*): 1,433 bytes free, and 2.4K less of rc's RAM.  **Costs:** `bind` takes 60-70 ms, not 30.  With a
  broken `/bin` you'd type `/rom/bin/bind`.  RUN.md says such a program shouldn't run in place; these four would be the
  stated exception.

<a id="r4"></a>
#### **4.4 Room in the other full places**

| Place | Free today | What gives room | After |
| :-- | :-- | :-- | :-- |
| hylang's RAM | 2 bytes | The printer's stacks in the collector's marks, which are never in use together; the mark stack over code used only at the start (*built*, 14 tests pass) | 1,530; some 750 more (estimate) |
| hylang's bank 4 | 24 bytes | A test's routine and dead code out (*built*) | some 100 |
| hylang's bank 7 | 4% | Code that native code made useless (*built*) | 20% |
| cons's first bank | 71 bytes | Two copies of a checksum made one; the scrollback's view and the rarer window commands to bank 3, which has 12.8K | some 2.4K |
| BIOS page 0 | 228 bytes | Boot code and `ROMREAD` to page 1 (*built*) | 504 |
| HyBASIC's first bank | 573 bytes | Start-up and prompt to banks 4 and 5 | 1-1.7K (estimate) |
| math's first and third banks | 79, 47 | Code only `numbers` uses goes to `numbers` (*built*) | 540, 508 |
| The ROM disk | 37K before a fourth chip | **`/lib/as` without its comments: 192K to 48K** (*built*: `as` makes the same programs, a third faster); the full files on the SD card.  **Done**, with the new utilities, which took the room ([7.2](#u2)) | some 175K |

"textsurf's RAM is nearly full" is no longer so: it has 16K since it became a module.  `docs/design/plans/GRID.md:434`
still says 59 bytes.

#### **4.5 Smaller**

* *"Find the library called NAME"* is written about eleven times (HyBASIC twice, hylang four times, HyForth twice, C,
  `as`, the SDK): one include, `modfind.inc`.
* Three routines of `srvlib` that no driver uses are in all six: 103 bytes each.  Baud rates are written out in both
  `ser` and `cons`.
* CRC-16 is in five of the PC's JavaScript files, and reading labels in two.
* `cp` and `mv`, `ps` and `top`, `head` and `tail` share some 450 bytes of source each could take from one file.
* Dead code: rc's `parse_text`, HyBASIC's `rt_todo4` to `7`, two far-call routines in every one of hylang's eight banks.
* `reborn/modules/hylang/vmxt.inc` is made by a tool that's run by hand, and nothing checks that it's up to date.  It
  is, today.

---

<a id="names"></a>
### **5. Consistency**

The words for drawing, GPIO, I2C, SPI, notes and tasks are the same, in the same order, in HyForth and hylang.  What
departs from that:

| What | Today | Suggestion |
| :-- | :-- | :-- |
| `unmount` | rc, HyForth and C: `[new] old`.  hylang: `old [new]` (`hydrabi.inc:1106`) | hylang takes rc's order |
| A song's repeats | `play song 2`: the loop *two more* times in rc and C, *twice in all* in HyForth and hylang; 0 is once, for ever, or an error | "In all, 0 for ever" in both languages, and a table in `sound.md` |
| `round 5/2` | 3 in hylang (danlang's), 2 in HyForth, HyBASIC and C | Yours: one answer, or say so where they share numbers.  (Done, 27 December 2026: 3 in all of them) |
| `lib sound` | `snd` in hylang, C, the driver and `/dev` | Make `lib snd` work, keep `sound` |
| The random numbers | "The same generator" in two headers, but it's two: 32 bits in HyForth's `random` and C's `dice.h`, 16 in the numbers library.  hylang can't set the seed | Mend the headers; give hylang `random-seed`; later, 32 bits for all |
| The same failure | "not found", "file not found", "No such file or directory"; and HyBASIC and C lose the reason (a read-only disk is "permission denied") | The kernel's text where QuickBASIC's or C's says less.  C: `hy_why ()` in place of five programs' own copies |
| `-` for standard input | `wc`, `head`, `tail`, `uniq`, `xd` take it; `cat`, `grep`, `sort`, `cmp` look for a file of that name | All of them.  `edit --help` opens a new file called `--help` |
| ctl files | Some commands ignore extra words, some refuse them; `wctl` can't be read back as settings | One rule in `srvlib`; settings in a file of their own |
| hylang's screen words | 8 colours, `at` from 1 | 16, and the attributes HyForth has.  The 1 is hylang's idiom; say so beside HyForth's 0 |
| Units of time | Seconds, milliseconds or ticks, by language and by word | No renaming: one table in the languages' README |
| Versions | The kernel says "0.1" on both sides of an incompatible change; HyBASIC says nothing | The release, or only the ABI; a line of one shape for each language.  (The kernel's done: `Hydra-16: kernel ABI 2`, from the constant programs are checked against) |

**Documents that have fallen behind:** `/rom/README`, the machine's only help file (**rewritten in `reborn-commands`**);
`reborn/README.md`'s table of folders, which lists `kernel/` and `include/`, gone since October; hylang's own figures (a
compiled call 641 cycles, not 1,146); `HYDRAFS.md`, named as the format's description but the old system's (8 open
files, now 32); `docs/design/README.md`, which calls CONSOLES, `freeze` and IDML plans; and `reborn/docs`, which no
longer exists, in five of the base's files.

---

<a id="c"></a>
### **6. The C interface**

**What's good.**  An empty program is 213 bytes, one that writes a line 605.  Errors come back one way.  Every header
compiles alone, and every function they declare exists.  The three commands in the SDK's README, run outside the
repository, give the same program byte for byte.  Constants, types and prefixes (`hy_`, `snd_`, `num_`) are mostly
right.

**Its faults** are in [1.2](#f2), [1.3](#f3) and [1.10](#f10).  They have one cause: `ctest` checks the usual path and
none of the edges.  Each cure should bring its check.

<a id="c1"></a>
#### **6.1 What C can't reach**

The library uses **54 of the 103 system calls**.  The rest can be called through `hy_call`, with register numbers, but
these want a function, in this order:

1. `pipe`, `dup`, `dup2`, and a spawn that says which files the child gets (today `hy_spawn` ignores that flag without a
   word);
2. waiting: `hy_poll` (the kernel's FD_WAIT: several files at once), `hy_alarm`, and `hy_wait` saying *which* child
   ended, which the kernel tells it;
3. the clock's setting, a file's length and mode, a task's details, walking the environment.

**A ROM library can't be called from C at all** without assembly: `hy_regs` holds r0 to r3, and `XCALL` needs r13 to
r15.

| | C | HyForth and hylang |
| :-- | :-- | :-- |
| Sound, video, numbers, disassembler | yes, good | yes |
| GPIO, I2C, SPI, disks, setting the clock, `/proc`, `/pc` | **nothing**: open the files by hand | a library each |
| Events | **nothing** | yes, both |
| Windows | title, status, new | also list, show, group, write |
| SHA-256, the assembler, IDML | nothing | hylang has `seal`; HyBASIC an assembler |

The first C program that blinks a light opens `/dev/gpio/ctl` and formats text.  One small header, `dev.h`, with the
other languages' names, would mend that.

#### **6.2 The standard headers tell C the wrong facts**

* **Where:** `base/tools/cc65/win64_hydra/include`: cc65's own for "no system".
* **Today** (*seen*): `PATH_MAX` is 17, where paths are 127, so the usual `getcwd` fails; a directory entry's name is
  one letter if the structure is copied; the usual test for a folder is never true; and a read-only disk, a folder in
  the way and a file in the way all print "Permission denied".
* **Change:** the SDK's own `limits.h`, `stdio.h`, `time.h`, `dirent.h`, `errno.h`, `unistd.h` and `sys/stat.h`.
  They're found first, travel with the SDK, and cc65 needn't change.  An earlier review asked for this
  (`docs/design/old/CODE_REVIEW.md:211`), and it was lost.
* **Risk:** `errno`'s numbers are in cc65's assembly too: add new ones, renumber none.

#### **6.3 The build throws every warning away**

* **Where:** `base/build.js:68-71`, `reborn/build.js:79-82`.  This is for assembly as well as C.
* **Today** (*seen*): 143 warnings a build, shown to nobody.  Most are noise.  Two aren't: `themegen.c:266` compares a
  byte with 0xFFFF, so a failure goes unnoticed; and hylang's error texts are meant to share a page of memory, but the
  linker says it can't align them.  They share one today by luck (`buffers.inc:1043`): some 80 bytes more before them,
  and a few errors print the wrong text.
* **Change:** print them; clear the noise (60 come from one missing line in the game's `dq0.h`); then let a new one stop
  the build.  **Not done in `reborn-commands`**, whose cache should keep a file's warnings too.

#### **6.4 Size and speed**

* A program that prints carries 3-9K of the same library in its 30K.  `printf` takes 5.7K, and 940 bytes of that are for
  printing big numbers (`%N`), used or not.  **First:** link `%N` only when it's asked for, and `hy_spawn` without the
  whole of stdio.  dq0 wrote its own spawn to avoid that.
* `putchar`: [2.5](#s5).
* **Later, and large:** one copy of the library in the paged ROM, seen by a program for its whole life at `$A000`, an
  address C programs don't use.  Estimate: 5-9K more RAM for each program, 45K less ROM disk, a program that prints
  started in 25 ms, not 73.  It needs a fixed place for the library's data, and a version, since programs on cards
  outlive ROMs.

#### **6.5 The documents**

* `reborn/sdk/c/README.md` and `docs/09-programming/c.md` are two copies of one text, and have drifted: only the book
  has `hy_sem_wait`, only the README explains programs in RAM banks.  Keep the book's, and have the build copy it beside
  the SDK.
* The Technical Reference has every word of HyForth, hylang and HyBASIC, and **not one C function**.  The headers'
  comments are good enough to make a chapter from.
* Nothing says how to debug a C program with `db`, though it works; nor that `--check-stack` ends a program that runs
  over its stack, the best help there is; nor that stock cc65 won't do.
* `docs/06-languages/README.md:19` says C's names follow the others "for GPIO, I2C, SPI ...".  They don't exist yet.

#### **6.6 Smaller, and its shape**

* `dice.h` takes the common names `random`, `roll`, `die` and `d3` to `d100`.  With `harn.h` (one role-playing book's
  rules, the largest thing in the library) it belongs with the games.
* `vera.h` uses both `vera_` and `vid_`.  `hy_sem_wait` is the wait *with a limit*, which a Unix programmer would take
  for the plain one.  `hy_fd2path` writes 128 bytes and doesn't ask how much room there is.
* `clock ()` counts from its first call, not from the program's start as three documents say.
* `prog` links an old library after you've changed its source, without a word; and a program with children in RAM banks
  can't be built outside the repository.

**The order I'd take:** the faults, with checks (a day's reading, little code); warnings; the headers; the missing calls
and `dev.h`; `putchar` and the lighter `printf`; the documents; and last, if you want it, the library in ROM.

---

<a id="utilities"></a>
### **7. The utilities**

<a id="u1"></a>
#### **7.1 What's there**

49 programs in `/rom/bin`, 8 that are modules (the languages, `play`, the browsers) and rc's 14 built-ins.  All are in
the books, and nothing in the books is missing.

| For | There | Verdict |
| :-- | :-- | :-- |
| Files | `ls cat cp mv rm mkdir rmdir touch du df cmp pwd` | Good for a few files; many at once is the weak place |
| Text | `echo tee wc head tail uniq more grep sort xd` | Reading, yes; **changing** text in a script, no: neither `sed` nor `tr`, and `ed` can't substitute |
| Editing | `edit`, `ed` | Excellent |
| Programming | `as dis db calc`, rc, HyForth, hylang, HyBASIC | The strongest part |
| Tasks and system | `ps top kill slay sleep free mods ns start new-window date` | Good.  No way to restart from a prompt |
| Disks | `mkfs fsck label` | Good |
| The PC | `/pc`, 9P, `xmodem`, `exportfs` | Very good with Node.js; without it, one file at a time |
| Sound, pictures, pages | `play surf textsurf` | Good |
| Help | usage lines, `whatis` | **`help` and `man`: not found**.  The book is the help |

<a id="u2"></a>
#### **7.2 What I'd add, in order**

| | Name | What it does | Size | Why |
| --: | :-- | :-- | :-- | :-- |
| 1 | `xargs` | Names from its input, given to a command as many at a time as fit | 3.5K | Any number of files: `ls \| grep '\.txt$' \| xargs rm` |
| 2 | `walk` | Every path under a folder (`-d` folders, `-f` files) | 3.5K | Finding files; feeds `xargs` |
| 3 | `man` | A command's entry from the reference; `man -k word` finds one | 4K, and 65K of text | Help on the machine.  Made from the book by the build, so it can't fall behind |
| 4 | `test`, `seq`, `basename` | Is it there, a folder, newer?  Is a number less?  Count; take an ending off | 3-4K each | rc's scripts made whole |
| 5 | `sed` | Substitute, delete, print, by line or pattern | 18K, C | The one large hole in text work.  Shares `grep`'s expressions |
| 6 | `diff` | Two files, line by line | 14K, C | Programs, and checking a copy |
| 7 | `tar` | Many files as one | 8K | One file over XMODEM; any PC opens it; how a program with its files is given out |
| 8 | `fat` | List and read a PC's FAT card | 18K, C | Files from any PC, camera or phone, with no Node.js.  No driver changes: it reads the card's blocks as a file |

**All of them are built (27 December 2026):** `xargs` 4.2K, `walk` 3.4K, `man` 4.6K and its text 42K (packed: 74K as it's
read), `test` 4.3K, `seq` 3.8K, `basename` 3.4K, `tar` 6.6K (bank programs, in assembly); `sed` 21K, `diff` 16K and
`fat` 14K (in C).  A summary of what each does is in [the tools](../../07-tools.md).  Some things turned out otherwise than
planned here:

* **The room.**  With `/lib/as` stripped they were still 19K too much for three chips.  So `man`'s text is packed (its
  commonest pairs of bytes, in one), and six large libraries in source (`events`, `page` and `talk`; HârnMaster's `harn.hl`,
  `harn.fs` and `harntest.hl`) are on the ROM disk without their comments, and whole on the SD card.  28K is left, and a
  test's ROM needs some of that.
* **`grep`'s expressions** are a library of C sources, `lib/regexp`, which `sed` has too.  Before it starts on a line it looks
  for a character that a match can begin with: a word in a 54K file takes 4 s on a 2.0A board, where it took 18.7; with `-i`, 6.
* **`diff`** is Myers's, from both ends, each line a 16-bit sum in RAM banks (and compared in full when two sums are the same).
  It shows a file with thousands of changes as one change: more would take minutes.
* **`fat`** reads the first 2 GB of a card, not 4: `SEEK`'s offset has a sign.  exFAT it doesn't read.
* **`tar`** and `fat` can't give a file its own date: there's no call that sets one.
* **A pipe whose reader has gone** is no longer complained of: `walk / | head` ends quietly, for every tool.  With ten more
  names in `/rom/bin`, `ls /rom/bin | sort -r | head -3` had begun to end in "broken pipe".
* **rc gives no empty words** ([1.8](#f8)), so `test -z $x` with nothing in `x` is `test -z`; that's taken as so, and any
  other question about nothing as not.

The tests: `names`, `man`, `regexp`, `sed`, `diff`, `tar` and `fat`.  Where they can, they check against the PC: the
expressions and `sed`'s `s` against JavaScript's on ones made up, `diff`'s output by making the second file from the first with it, and
`tar`'s and `fat`'s against tar files and card images that the PC made.

All sizes in the table are estimates, from tools of the same kind.  Together they're some 150K.  They fit the three chips once
`/lib/as` is stripped of comments ([4.4](#r4)); without that, `man` alone takes a fourth.

**Before any of them**, cheaper and worth more: the argument limit, `grep`'s speed, more history, `mv` for folders, `cp
-u` (copy only what's newer or differs: that's a backup), `date` able to *set* the clock, and a tool that ends quietly
when the pipe after it closes (`xd file | head -2` ends in "broken pipe" today).  (Done:
`grep`'s speed, and the pipe.)

**Next after those:** `tr`; `time`; `sum` (a CRC as PCs show it, and SHA-256: the library is in ROM already); `mc`
(columns: `/bin` is longer than a screen); `reboot`; `hylang -c '...'` from a script, which does `awk`'s work; `con` (a
serial terminal from the Vera X's screen); `setup` (a menu for the clock, speed, font and colours); `file`, `strings`,
`cal`; and a two-pane file manager.  Beyond utilities, the program I'd most like to see is a small spreadsheet: the
editor's screen and the exact numbers are most of it.

**Considered and left out:** `awk`, `cut` (hylang, rc's `$x(n)`); `which` (`whatis`); `expr`, `printf` (`calc` and the
languages); `dd` (`cat` of a disk's file); `stty` (settings are files); `cron` (a loop with `sleep`; a daemon would hold
one of 16 tasks); compression; a C compiler; a package installer (`tar` onto the card, whose `bin` joins `/bin`).

#### **7.3 What I'd move off the ROM**

`harn.fs`, `harn.hl` and `harntest.hl` (the game's rules, and a test) and `bankrun` with its files (a developer's): 78K,
to the SD card.  Nothing should be dropped outright.

---

<a id="base"></a>
### **8. The base, for another operating system**

<a id="b1"></a>
#### **8.1 Is it enough today?**

**To build and test, yes.**  `base/` copied out alone builds in the same time, gives the same ROMs, and passes its 34
tests.  A tiny system written from the book, with a first program, a driver and a program of its own, ran the first time
on both boards.

**To build something people would use, no.**  It has no disk, so nothing to load programs from; no tool for making a
card; no C; no tools; and no example.  But nearly all of that is already free of HydraOS.  HydraOS's disk driver ran on
the tiny system **unchanged**, and so did `ps`, `df`, `free`, `ns`, `pwd`, `mods` and a C program, from a card.

<a id="b2"></a>
#### **8.2 What should move into the base, stay out, or sit beside it**

| Piece | HydraOS in it | Proposal |
| :-- | :-- | :-- |
| The disk driver and HydraFS (`modules/storage`) | Only the disk light, which it does without | **Move.**  Built with the base; in a system's ROM only if its `rom.txt` names it |
| `hydrafs.js`, `romfs.js`, `sdwrite.js` (card images, the ROM disk, writing a card on the PC) | None | **Move**, with it |
| `toollib` (what the tools share) | None | **Move** to `base/sdk/asm`, beside `srvlib` |
| The builder of programs that run in place; fitting several modules in a bank; `prog` | None | **Move** into `base/build.js`, which has the formats but not the code |
| `nslib.s` (a new task's folders) | Three paths | **Move** once its caller gives the paths |
| A pipe's length (`modules/kdev/kdevx.inc:36-57`) | None | **Move**: pipes are the base's, and it answers 0 without this |
| The counter sample; a tiny system, whole, with its build and tests | - | **Add**, as `base/samples`, tested with the base, and have the book's chapter walk through it |
| The C library's core (start-up, files, stdio, calls, notes, time) | None but a few words | **Beside it, later**: `base/sdk/c`.  HydraOS keeps sound, video, windows, conio, `system` and numbers.  (Built, 27 December 2026.  `printf` needed no hook: the base has cc65's own, and HydraOS's library its own in that one's place) |
| `numbers` and `math` | None | Beside it, later, as an optional pair |
| Common tools (`cat echo xd ps kill mods free`) | None | As source to copy from; each system has its own idea of its commands |
| GPIO and I2C, `/dev/ask` | Little | Later, as options of the base's `kdev` |
| The console's windows, `vid`, `snd`, rc, the languages, `/pc` | All | **Stay** in HydraOS |

**I tried the first and third rows together** in a copy: `storage` to `base/modules`, `toollib` to `base/sdk/asm`, and
two lines of `romfs.txt`.  **All the ROM images and the card are byte for byte the same, with no change to either build
script**; the base's 34 tests pass, and `fs`, `tools`, `as`, `ramw`, `wcache` and the disk test of HydraOS's.

*This changes a decision.*  [BASE.md](BASE.md) says the other drivers stay in HydraOS.  But the kernel's loader is in
the base and has nothing to load without a disk; and `kdev` has moved since, for the same sort of reason.

#### **8.3 What names HydraOS inside `base/`**

Little, and most only in comments.  What's real:

| Where | What | Change |
| :-- | :-- | :-- |
| `modules/kdev/kdev.s:4216-4238` | HydraOS's folders (`/pc`, `/sd`, `/sram`, `/rom` ...) are in every system's `/` | A file of the system's own, as `kdevxt.inc` is |
| `kernel/task.s:893-950`, `1447-1458` | First programs 0 and 16 are special: HydraOS's two consoles | On purpose.  I'd let the caller say "start it again when it ends", next time that call is touched |
| `sim/lib/acia.js:51`, `130` | "Wait for a prompt" knows only HydraOS's prompts | A list the system gives |
| `sim/run.js:55-70`, `454-498` | Options for `/pc`, the grid and 9P | HydraOS's own `run.js` gives them |
| `sim/test.js:55` | `self`: why the book's recipe fails with two tests | Take the program that was started |
| `tools/romimg.js:44` | "Hydra-16 reborn paged ROM", in every image | With the next change to the ROMs (done: "Hydra-16 paged ROM") |
| `spec/api.def:1226-1327` | The window system's keys, the sound driver's commands | A definitions file of HydraOS's, merged by the build |

Thirteen system calls, `RUN`, `BANK_LOAD` and `WSTAT` among them, are used by nothing in the base, so its own tests
can't catch a fault in them.  With the disk there, HydraOS's tests of them can move down.

---

<a id="build"></a>
### **9. The build, the tests and the repository**

<a id="t1"></a>
#### **9.1 GitHub's checks have failed since 18 December**

* **Today:** 91 of the 92 runs since then failed, the last thirty all of them (checked with `gh`).  The usual reason is
  four tests of the frozen `old/` system that expect the hardware test's words as they were
  (`old/sim/tests/system.js:59-83`).  Because the light is always red, **twenty runs that failed for other reasons
  looked the same** (the reviewer read which step failed in 90 of them).
* **Change:** bring the four up to date, or drop `old/` from the checks ([Part 10](#layout)).  **Risk:** none.  **Not
  done in `reborn-commands`**, whose runs fail too.
* **Then make it check the images.**  Its last step prints the images that differ from Git's and can't fail.  On every
  run that got there they differed: five text files that go on the card or the ROM disk have no line-end rule
  (`surf.idml`, `textsurf.idml`, `scholar.txt`, `town.txt`, `occupations.txt`), so a build on Linux makes other ROMs
  than yours.  Give the five a rule in `.gitattributes`, and let the step fail.
* It also runs the same tree twice (`reborn` and `main` are pushed together), 28 to 55 minutes each, and tests only the
  Rockwell serial chip's kernel, where your board has the WDC.

<a id="t2"></a>
#### **9.2 The repository grew from 695 MB to 1,318 MB in three days**

* **Where:** 831 MB is the books' PDFs, 173 the web page of the emulator, 84 the ROM and card images, 76 the boards.
  One changed line in a book renumbers its whole PDF inside.
* **Half of it is only how your copy is packed**: a fresh clone is 662 MB.  `git gc`, run by you when no other session
  is working, gives that back and changes nothing.
* **Change:** commit the PDFs only for a release, or put them on GitHub's releases page, as HydraOS 1.0's images are.
  The books' text stays in Git as now.  The same for the web page.  **Keep the ROM images in Git**: they're cheap, and
  your reason for them holds.  I wouldn't rewrite history: every clone and every commit number in the documents would
  break.

#### **9.3 The build**

| What | Today | `reborn-commands` |
| :-- | :-- | :-- |
| Everything built again each time, and twice for the two serial chips | 87 s, 1,942 programs started; only the kernel differs | **Done**: 20 s of work when nothing changed.  The linker's part isn't kept yet: 187 starts that needn't be |
| A build stopped halfway leaves the ROM images deleted, and the tests don't notice (*read*) | `base/build.js:231-255` | Mostly done |
| A missing cc65 gives an empty message | `base/build.js:70` | Not done.  It's the first thing someone on Linux or a Mac would see |
| The same helpers in both build scripts; the game's checks in the system's | `reborn/build.js:181-291` | Not done; do it with the game's move |

#### **9.4 The tests**

| What | Today | `reborn-commands` |
| :-- | :-- | :-- |
| All tests in one file of 19,392 lines, 64% of it the game's; it won't load without the game | `reborn/tests/tests.js` | **Split by area.**  `system.js` still reads one of the game's files |
| Each test makes its ROM image again; the longest starts late | 0.6 s a test; 6-16% of a run | **Done** |
| Tests of the game that wrap the processor lose the fast core | 341 s of 5,094 | Not done: eight files there |
| The two processor cores are never compared by a machine | `reborn/sim/tools/boardcheck.js`, 48 s; they agree today | Not done.  Add it to the checks on GitHub |
| hylang's speed budgets are 6 to 26 times too loose: they'd pass with no compiled code at all | `reborn/tests/tests.js:18180` | Not done |
| Two number checkers look for danlang's old build, and report false differences | `numxcheck.js:16`, `hyxcheck.js:32` | **Done** (28 December 2026): `tests/ref/danlang.js` finds danlang's newest build, and refuses one older than its source |
| The emulator in danlang is run by nobody | `reborn/sim/dl`, 2,590 lines | Yours to decide: keep it here, or move it to danlang as an example.  **Moved** (27 December 2026): danlang's `hydra/` |

HydraOS's own tests, without the game's, would take about 80 seconds.

---

<a id="layout"></a>
### **10. The folders**

#### **10.1 What's wrong with them today**

* **`reborn` names an event, not a thing.**  It was right while there were two systems.  A newcomer can't tell from it
  that this is HydraOS, and `git log reborn` can't tell the branch from the folder.
* **The game is spread through the system.**  Dingus Quest Zero is in `games/`, but also in `bank/`, `sim/lib`,
  `sim/tools`, `modules/unpack`, the C library, both languages' ROM libraries, `build.js` and the tests.  HydraOS can't
  be built or tested without it.
* **Two folders are called tools.**  `reborn/tools` is the build's; `reborn/sim/tools` holds five kinds of thing, the
  programs a user runs on the PC among them.
* **Shared sources sit where they don't belong**: `surfer/` and `idml/` beside `modules/`, `diskctl.s` among the
  programs.
* **`base/` lacks what another system needs first** ([Part 8](#base)).

#### **10.2 The tree I propose**

```
README.md            what's here, how to start
base/                the kernel, and what any system on it needs; builds and tests alone
  kernel/  include/  spec/  lib/  hwtest/
  modules/           ser  kdev  wozmon  storage
  sdk/asm/           hyx2, macros, srvlib, toollib, later nslib
  sdk/c/             the C library's core
  samples/           counter; tinyos, a whole small system
  sim/               the emulator, its test runner
  tools/             cc65, apigen, romimg, romfs, hydrafs, sdwrite ...
  tests/  bin/
hydra-os/            HydraOS (today's reborn/)
  build.js  spec/
  modules/           cons  snd  vid  rc  forth  basic  hylang  numbers  math  surf ...
  programs/          what's in /rom/bin, a folder each
  forthlib/          HyForth's compiled libraries
  lib/               sources modules share: surfer, idml
  romfs/  sdcard/    the ROM disk's files, the card's
  sdk/               asm, c, idml
  pc/                what you run on the PC: hydrapc, hydra9p, hysong, png2bmx, pcfs
  sim/               run, test, the web page; measure/ (bench, nprof, speed, consbench)
  tools/             the build's own
  tests/             suites/, mod/, ram/, the languages' ...; ref/ (numref, numfmt, the checkers)
  bin/               the ROM images, the card's
games/               what isn't the system: each can be left out
  dq0/ ...           with its programs in banks, its ROM modules, its tools and tests
  hmchar/  themegen/  themec/
  lib/               harn and dice, for C, HyForth and hylang
docs/                the handbook, the design and its plans
manual/              the four books
board/               the boards
```

`old/` would have gone from this tree; you kept it ([10.4](#old)).

#### **10.3 Where each folder of today goes**

| Today | Goes to | Why |
| :-- | :-- | :-- |
| `base/*` | stays | It's right.  It gains what [8.2](#b2) lists |
| `reborn/build.js`, `package.json`, `spec`, `forthlib`, `romfs`, `sdcard`, `bin` | `hydra-os/`, same names | |
| `reborn/modules` | `hydra-os/modules`, but `storage` to `base/modules`, and `unpack` (and that branch's `dq0lib`) to the game | `unpack` has one user, the game.  If you want it for all programs, keep it and document it |
| `reborn/programs` | `hydra-os/programs`; `diskctl.s` to `sdk/asm`; `newwin` becomes `new-window` | The one folder not named as its program |
| `reborn/surfer`, `reborn/idml` | `hydra-os/lib/` | Each is the source of two modules.  That was on purpose and is right; only the place misleads |
| `reborn/bank` | `games/dq0/bank`; `hello` to `hydra-os/tests` | Seven of the eight are the game's |
| `reborn/games` | `games/` | An application, larger than the system's tests |
| `reborn/sdk/asm` | `hydra-os/sdk/asm`; `toollib` to `base/sdk/asm` | |
| `reborn/sdk/c` | `hydra-os/sdk/c`; `harn*` and `dice*` to `games/lib` | The core to `base/sdk/c` later |
| `reborn/sdk/idml` | stays under `sdk/` | The books and the card use it |
| `reborn/tools` | `hydra-os/tools`; `romfs.js` to `base/tools` | |
| `reborn/sim/tools` | split: `pc/`, `sim/measure/`, `tests/ref/`, `base/tools` (`hydrafs`, `sdwrite`), `base/sim` (`boardcheck`), the game's own | Short files at the old names for `hydrapc`, `hydra9p` and `hydrafs`, which the books name |
| `reborn/sim/lib` | the PC's half to `pc/lib`; `dq0meaning.js`, `hubown.js` to the game | |
| `reborn/sim/dl` | `hydra-os/sim/dl`, or danlang's repository | Yours: danlang's (done, 27 December 2026) |
| `reborn/tests` | `hydra-os/tests`; the game's to `games/dq0/tests` | |
| `docs`, `manual` | stay | Links in books already given out lead there.  `manual/REWORK.md` is finished and can go |
| `docs/design/plans` | stays; the old system's five (`SHELL`, `IO_PLAN`, `MMU_PLAN`, `REORG_PLAN`, `CODE_REVIEW`) to `docs/design/old`.  HydraFS's format becomes a chapter in `docs/04-drivers` | `status.md` is 264K: keep what's open in it, move the history to a file of its own |
| `board` | stays | The documents' tools and `boardcheck` read it |

<a id="old"></a>
#### **10.4 `old/`**

It was frozen at HydraOS 1.0, and the tag `hydraos-1.0` keeps it for good.  Kept in the tree it costs a step in the
checks (the one that has been failing), 218 files in every search, and doubt over which system is meant.  I'd take it
out, with a line in the README saying where it is.  **Not yet, though:** two of today's tests read files in it
(`old/sim/cards`, `old/os_rom/songs/test.mml`, `old/programs/songs/scom.mml`).  Those move to `hydra-os/tests` first.

**Decided, 27 December 2026: it stays.**  Nothing in `base/`, `hydra-os/` or `games/` reads it any more (step 9), so it can go
whenever you like: a copy of the tree without it built every image the same and passed the tests tried.  The tag hasn't all
of it: the hardware test's changes of December came after 1.0 (`base/hwtest` has them), so what `old/` was at the end is in
`main`'s history, not at the tag.

---

<a id="touches"></a>
### **11. What the rename touches**

I had it done in a full copy with the real history: `git mv`, then a script (92 files, 353 lines).  **Every ROM image
and the card came out byte for byte the same**; only the web page changed (8 lines naming source files).  22 of 22
sample tests and the documents' checkers pass.  Not run: the whole suite, the danlang emulator, `old/`'s build, the
checks on Linux, the PDFs.

| What | How much | Note |
| :-- | :-- | :-- |
| Lines naming `reborn` | 628 in 131 files | 353 change; the rest is history (plans, `status.md`, `old/`) and stays |
| Code that would break | 8 places in 6 files | `docs/build/callref.js:19`; `manual/tools/` `capture.js:31`, `charsets.js:49-50`, `kwsrc.js:7`; `reborn/sim/web.js:81`; `reborn/sim/tools/boardcheck.js:282` |
| The tests' table of paths | `reborn/tests/areas.js`, 113 lines | Without it, `--changed` runs everything |
| `.gitattributes` | 39 lines | **In the same commit as the move**, or a checkout of that commit changes line ends, and so the card's bytes |
| GitHub's checks, the READMEs, `package.json` | 4, 16 and 3 lines | `hydra16-reborn` becomes `hydraos` |
| `.gitignore` | none | They name no folder |
| Commands printed in the books | about 45 lines | `node reborn/sim/run.js` ... |
| **Links inside a PDF** | 5, in `docs/hydra-16.pdf` | They lead to `blob/main/reborn/...` and will be dead in copies already given out: GitHub doesn't forward a moved file.  Have `docpdf.js:23` link to a release's tag from now on |
| All five PDFs | built again | |
| ROM images | none | The words "Hydra-16 reborn" in `prom0.bin` changed with the next ROM change (step 10) |
| The release and tag `hydraos-1.0` | nothing | They keep their own tree |
| Your main checkout, after it pulls | an old `reborn/` stays, with what Git doesn't track | `obj/`, `node_modules`, and **`reborn/games/dq0/DesignIdeas.md`**: move that by hand first |
| Worktrees `books`, `v19a`, `v20a` | nothing unmerged in `reborn/` | |
| `C:\source\hydra-dq0` | **the one that matters** | 1,452 commits, 3 of them not pushed, and changes not committed |
| `F:\Source\hydra\hydra-16` | 12 files changed in `reborn/`, local only | Only if its board work is ever merged |

**History:** `git log --follow` and `git blame` on a file go straight through.  For a folder, ask for both: `git log --
hydra-os reborn`.

**The branch `reborn`:** hardly anything names it.  `main` is the same thing plus three merges, is the default already,
and pushing both runs every check twice.  I'd rename no branch, but stop using `reborn` once the folder is renamed, and
work on `main`.

---

<a id="steps"></a>
### **12. The steps**

Each is a merge of its own, and each leaves the build and every test passing.  "Same images" means the ROMs and the card
must come out byte for byte as before, which is the best check there is that a move changed nothing.

| Step | What | Check |
| --: | :-- | :-- |
| 1 | **Merge `reborn-commands`** into `reborn`, with the 3 commits in `hydra-dq0` pushed first.  16 conflicts today: 4 documents, 3 code files, 9 PDFs and images, which are built again | The whole suite, both boards |
| 2 | **GitHub's checks green**: the four old expectations, the five line-end rules, the last step made to fail.  Images from here on are checked at each push | A green run |
| 3 | **The rename**, two commits pushed together: `git mv reborn hydra-os` with `.gitattributes`; then the script's changes.  Two, so that Git sees every file as moved and not rewritten; the first alone doesn't build to its end.  That branch brings 803 lines naming `reborn` in all: run the script with `--dry --left` first, and read what it would leave | Same images but the web page; the whole suite |
| 4 | The books: commands, PDFs, `docpdf.js` linking to a tag, a `reborn/README.md` of two lines for one release.  Then `main`, and `reborn` no longer used | The books' own checkers |
| 5 | **The disk driver, HydraFS, its PC tools and `toollib` into `base/`** (tried: [8.2](#b2)) | Same images; the base's tests, with a few of the disk's moved down |
| 6 | The packing, `prog` and the builder of programs in place into `base/build.js`; the folders of `/` and the prompts out of it; `samples/tinyos` in, tested, and the book's chapter on it | Same images but for `kdev` |
| 7 | **The game out**: `games/`, with one hook in HydraOS's build ("also build this folder: its programs, card list, ROM modules, tests").  A build without it is then possible | Same images with the game; the system's tests without it |
| 8 | `pc/`, `sim/measure`, `tests/ref`, `lib/`; short files at the three old names | Same images |
| 9 | `old/`'s three test files moved, the old plans to `docs/design/old` (then `old/` removed: not done, [it stays](#old)) | The whole suite |
| 10 | With the next real change to the ROMs: the signature, the kernel's version line, the ROM disk's `README` (it counts 46 programs; there are 53), and the comments that name where step 8's files were (`romfs/lib/forth/pc.fs`, `romfs/lib/hylang/pc.hl`, `sdcard/songs/stress.mml` and `vera.mml`, `sdcard/bench/bench.bas`, `bench.fs`, `bench.hl` and `benchasm.bas`) | The whole suite |
| 11 | Later: the C library's core into `base/sdk/c` | Same programs |

**How far it's got (27 December 2026):** 1 and 3 are done, and so is 4: its
PDFs were made for the release 2.0, with `docpdf.js --tag`, and `reborn/`'s two-line note went with it.  All 1,521 of the
books' examples were run again on the merged system.  The whole suite passed on both boards with the folder renamed (the game's keyboard fix, merged after it, has had its own
tests only); 2 is done when GitHub's own checks have a green run.

5 is done too: every ROM image and the card came out byte for byte the same, `base/` copied out on its own builds and
passes, and `spi`, `disk` and `fs` are its tests now (37 in all, on a ROM of its own with `storage` in it).  The two card
images from the first system that `fs` reads are copied to `base/tests/cards`, so step 9 has only the two songs left to
move.

6 is done: of HydraOS's ROM images only `kdev`'s bank changed, and the table of checksums with it.  `base/build.js` packs a
ROM's modules (`pack`; the base's own ROM is packed now too), builds a program that's a file, a RAM program or a bank
program (`program`), and has `node build.js prog DIR`; HydraOS's build calls these.  A system names its own folders of `/`
(`KDEV_ROOT`) and gives the emulator its own prompts.  A pipe's length, which only HydraOS's `kdev` gave, is the base's
too.  `base/samples` has `counter`, moved, and `tinyos`: init with a shell, a driver, three programs on a ROM disk, in
some 500 lines with its build and its test.  `load` and `runalarm` are the base's tests now, and `tinyos` is one: 40 in
all.  `base/` copied out on its own builds and passes, and so does a copy of `tinyos` beside it with one line changed.  The
[chapter](../../09-programming/your-own-os.md) walks through it.

7 is done: the games are in `games/` ([its README](../../../games/README.md)), and every ROM image and the card came out
byte for byte the same.  HydraOS looks for the folder in one place, `hydra-os/tools/addon.js`, which reads
`games/hydraos.js`: its programs, its lines of the ROM's, the ROM disk's and the card's lists, its steps of the build, its
tests and what the emulator watches in them.  The game's tests, its tools and HârnMaster's rules (for C, HyForth and hylang)
went with it.  `base/` and `hydra-os/` copied out without `games/` build, on three ROM chips and with no `gamerom.bin`, and
the tests tried there pass (307 are left of 775).  Two things the game brought stay HydraOS's, being of use to any program:
`dice`, and the library `unpack`.

8 is done: every ROM image and the card came out byte for byte the same.  What's run on the PC is in `hydra-os/pc`, with
what those programs and the emulator share in its `lib` (`pcfs.js` too); the benchmarks and the profilers are in
`sim/measure`, the number system's references and checkers in `tests/ref`, `boardcheck.js` in `base/sim`, and `surfer` and
`idml` in `hydra-os/lib`.  `diskctl.s` went there too, not to the SDK as Part 10 has it, with `nsctl.s`, which had come
since: only HydraOS's own programs use them.  `programs/newwin` is `new-window`.  `hydrapc.js`, `hydra9p.js`, `hydrafs.js`
and `sdwrite.js` still run by their old names, but `npm install` is now done in `hydra-os/pc`.  Eight files that go onto the
ROM disk or the card still named an old place in a comment, till step 10.

9 is done, but for the removal: `old/` stays, by your decision.  The old system's five plans are in `docs/design/old`, and
`mml`'s two songs are in `hydra-os/tests/scores`, copies, since `old/`'s own build makes its ROM from them; they compile to
the ZSMs on the card and the ROM disk byte for byte.

10 is done, with `round` (decision 10) the change to the ROMs it waited for.  `NUM_ROUND` sends a half away from 0, and
so do HyForth's `nround`, C's `num_round`, `calc`'s `round` and all that HyBASIC rounds: `CINT`, `CLNG`, the operands of
`\`, `MOD` and the bitwise operators, and arguments that must be whole.  The paged ROM's signature is "Hydra-16 paged
ROM", the kernel's line `Hydra-16: kernel ABI 2`, and `/rom/README` counts no programs, so it can't fall behind again.
Two faults came to light and are mended:

* **HyBASIC's `a \ b` was wrong when the quotient was past 45 bytes** (some 104 digits): `10 ^ 120 \ 7` lost its top
  bytes, and a shorter one past 32 bits carried stray bytes after its own, which `MKN$` showed.  Its length was written
  over by the operator's number.  The table `bdivs` reads had those bytes in it; the reference works those columns out now.
* Three groups of tests each made one card file between them (`bsuite`, `bdivs` and `bgfx`; `closelost`, `closelost9p`
  and `keptback`; `rcglob` and `lostwrites`), so one could take it away from another run at the same moment.  Each has its
  own now.

11 is done too, though it was for later: every program, every ROM image and the card came out byte for byte the same.
`base/sdk/c` has 48 of the SDK's files (the start-up, the links, files and stdio, the environment, `signal`, the time,
bank programs, the Hydra's calls), and `base/tools/ctarget.js` the steps of the build that compile C.  HydraOS's `sdk/c`
has what's its own (sound, the Vera X, the windows, conio, `system`, dice, the numbers and their `printf`), and its library is
the base's with those laid over it, as cc65's is with the base's.  `hydra.h` is two files: the base's calls
(`hydrabase.h`), and in HydraOS the windows' calls and conio's keys with them.

The hook that [8.2](#b2) says `printf` needs first, it didn't: the base has cc65's own `printf`, without `%N`, and HydraOS's
takes its place.  The 940 bytes that [6.4](#c) would save a program that prints no big number are still there to be saved.

`tinyos` has a program in C now, `wc`, and `cbase`, a new test, tries each part of the library on the base alone, 31
checks: with it the base has 41 tests.  The [chapter](../../09-programming/your-own-os.md#programs-in-c) says how a system
has C, and adds to the library.

**If step 1 can't come soon,** do step 2 and mend the faults, and move no files till it has: after the rename, that
merge has 380 conflicts, or 34 with a Git setting that then leaves 19 files silently behind in `reborn/`.  The reviewer
worked out and partly tried a recipe for doing it anyway ([the rename's report](#reports), section 5).

---

<a id="order"></a>
### **13. The order of work, and what I'd leave alone**

1. **Steps 1 and 2** above.  Everything else is easier after them.
2. **The faults** of [Part 1](#faults), in three pieces: the kernel, disk and drivers (1.1, 1.6, 1.7); C (1.2, 1.3,
   1.10), each with its check; rc and HyForth (1.4, 1.5, 1.8, 1.9), after rc's room is found ([4.3](#r3)).
3. **Steps 3 and 4**, the rename.  It's quick, and the longer it waits the more names it.
4. **Speed** ([Part 2](#speed)): the screen; the kernel's lookup; the folder scan; HyForth.  Each has a trial to start
   from.
5. **`toollib`, `/lib/as` and the argument limit** (4.1, 4.4, 3.1): the room for the new utilities.
6. **Steps 5 to 9**, the base and the game.
7. **The utilities**, two or three at a time, `xargs`, `walk` and `man` first; and C's missing calls and headers.
8. hylang's room and its second snapshot; HyBASIC's collector; C in ROM, if you want it.

<a id="left"></a>
#### **Looked at, and left alone**

Made on purpose, and I agree: subroutine threading in HyForth; tools as programs rather than modules; two processor
cores in the emulator; the kernel's own clock code beside `kdev`'s; the copies between `numbers` and `math`; one rc
bank, not two; HydraFS, not FAT, on the cards; cc65's Windows programs in Git; the browsers in the ROM; the ROM images
in Git; `ed` beside `edit`.

Thought to be faults and weren't: a serial layer drifting apart in `ser` and `cons`; HyBASIC's joined operations across
the target of a jump; the ROM disk being "full" (it's made as large as its files need); files left unwritten in the
disk's buffer when the power goes (closing a file writes it).

**Not covered:** anything on a real board; `old/`'s and the game's code; `edit`'s and `db`'s own logic; the numbers'
inner loops; the boards.  The danlang repository was only looked at.

---

<a id="decisions"></a>
### **14. What was decided**

Asked and answered on 26 December 2026.

| | Question | Decided |
| --: | :-- | :-- |
| 1 | When to merge `reborn-commands` | Right after the faults are fixed, from a plan approved first.  No folder moves till it's in |
| 2 | The folder `hydra-os/`, and the tree in [10.2](#layout) | Yes |
| 3 | The branch `reborn` | Work on `main` once the folder is renamed |
| 4 | The disk driver, HydraFS and `toollib` into `base/` | Yes: this changes [BASE.md](BASE.md)'s decision |
| 5 | The game | A top-level `games/`, in this repository |
| 6 | `old/` | Out of the tree later, once its three test files have moved.  Till then its four stale tests are brought up to date.  (27 December 2026, with them moved: it stays) |
| 7 | The PDFs and the web page | Committed only at releases.  The ROM images stay in Git |
| 8 | `path=(. /bin)` | **Kept**: the current folder first, as Plan 9 has it |
| 9 | `bind`, `mount`, `unmount`, `newns` | Programs in `/rom/bin`, for the room rc needs |
| 10 | `round` | **Halves away from zero everywhere**: the numbers library takes danlang's rule, and HyBASIC's `CINT` with it, though QuickBASIC's differs |
| 11 | Utilities | All eight of [7.2](#u2), after the faults and the merge.  (Built, 27 December 2026) |
| 12 | One C library in the ROM | A design to be written now, after the merge's plan; nothing built yet.  (Written: [CLIB.md](CLIB.md); tried on a copy of the tree, 27 December 2026; built 28 December, and its addresses fixed by HydraOS 2.0: the library is in the ROM, and the C programs of `/rom/bin` and the samples use it) |
| 13 | The emulator in danlang | To danlang's repository; new hardware isn't added to it here.  (Done, 27 December 2026: its folder `hydra/`; the Hydra's tests still run in it, by `sim/test.js --emulator`) |

The faults were fixed on a branch of their own from `reborn`, a commit for each group ([Part 15](#mended)).

<a id="reports"></a>
#### **The reviewers' reports**

They're outside the repository, in `F:\.claude\hydra-2\review`, `R-*.md`: KERN (the kernel), BASE, STORSND (storage,
sound), CONSVID (console, video, start-up), RC, FORTH, HYL (hylang), BASNUM (HyBASIC, numbers), GRID, CSDK (C), UTIL,
SIM (emulator, tests), BUILD, NAMES, DUP (duplicates), MOVE (the rename).  Beside them are the trial changes:
`kern-proto.diff`, `R-FORTH.patch`, `DUP\trim.diff` and `DUP\toollib-ifref.s`, the console's in its report, the build's
in `BUILD\patch.js`, and the rename's script, `MOVE-rename.js`.

---

<a id="mended"></a>
### **15. What was mended**

Done on 26 December 2026.  Each fault has a test that was seen to fail on the code as it was, unless the table says
otherwise.  Nothing here has been tried on a board.

| Fault | How it is now | Tests |
| :-- | :-- | :-- |
| [1.1](#f1) A file's last part lost | CLOSE gives the error, and the fd is free whatever it says.  `cp`, `mv` (which keeps the source), `tee`, `ed`, `touch`, `xmodem`, `as`, `play`, rc's `>`, C, HyForth, hylang, HyBASIC and `exportfs` all say it.  A full disk that cuts a write short is said too | `closelost`, `closelost9p`, `closelostc`, `lostwrites` |
| The error went to the wrong program | It's kept with its file, for that file's next write or its close | `keptback` |
| Slow cards given up on | The waits are in ticks (a read 250 ms, a write 500 ms), with one more try unless the card no longer answers | `slowcard` |
| [1.2](#f2) `sort *` stopped at 30 files | `argv` is built on the C stack, as long as it has to be | `cargs` |
| [1.3](#f3) `open`, `rename`, append | `O_EXCL` leaves the file alone; `rename` to another folder fails, with `EINVAL`; every appended write goes to the end | `cfiles` |
| [1.4](#f4) `exit` lost blocks | `exit` and `exits` write them, as `bye` did | `fthblocks` |
| [1.5](#f5) `to`, `is` | "invalid name argument", and nothing is changed; `defer!`, `defer@` and `action-of` too | `fthfaults` |
| [1.6](#f6) A note wiped the line typed | Only the line its own task was reading | `noteline`, `notelineser` |
| [1.7](#f7) A word taken for 0 | `E_INVAL`, and nothing is changed.  `0x40` is taken as well as `$40`.  A write of several lines does each, up to the first that fails | `ctlnums` |
| [1.8](#f8) rc's five | All five.  An empty argument to a program is refused with a message, not carried: carrying one needs SPAWN's argument block changed | `rcfaults`, `intoitself` |
| [1.9](#f9) 255 names | As many as the memory holds (some 900 short ones), then "out of memory" and no command; read 512 bytes at a time | `rcglob` |
| [1.10](#f10) C's five | All five; and a signal no longer ends standard output, `system` or `snd_play` | `csignal`, `cfiles`, `bankprog` |
| `on-note`; `quit` in `output-of` | Both | `fthfaults` |
| `/proc/N/ns` and `fd` | Two readers each get their own | `nsfd` |
| A stopped RAM disk | `disk-start` says "invalid argument".  It still can't start one | `ramstopped` |
| `exportfs -r` | Done at the same time in another session: `reborn`'s cfcf6405 | `9p-root` |
| Dates from March 2100 | Right in `ls -l` and in HyBASIC | `date2100` |
| `run.js -i` and the terminal's size | The whole message is sent | `simsize` |
| `--changed` | Left: `reborn-commands` has it | |
| A test run of one's own ([8.2](#b2)) | `base/sim/test.js` runs the file it was started as | (tried by hand) |
| [9.1](#t1) GitHub's checks | `old/`'s four tests brought up to date, line-end rules for the five files, and an image that differs from Git's is a failure.  Not yet seen on GitHub: nothing has been pushed | |

`bind`, `mount`, `unmount` and `newns` are programs now (decision 9), which left rc's bank 1,042 bytes free.

**Found on the way, and not mended:**

* `exec nosuch` in a script loses the rest of the script: rc's own files are closed before EXEC fails.
* An error as `>` is closed in a pipeline's stage, or in a background command, goes unsaid.
* `exit`, `exits` and `bye` don't say so if writing HyForth's blocks fails.
* hylang's stream writes don't look at a write cut short, so a full disk goes unsaid there.
* After a card's `init`, the close of a file that was open before it can upset a new file's count.
* `cp file /dev/sndctl` says "no such call"; `cat file >/dev/sndctl` works.
* Some of HyForth's libraries close files they've written without a look at the answer.
* C: `O_EXCL` and append are two steps each, so two tasks can still come between them.

`round` (decision 10) isn't a fault, and waited till after the merge, as did Parts 2 to 10.
