## **One C library, in the ROM**

*A design, not built* (26 December 2026).  Sizes are measured, by linking today's library
(`reborn/obj/sdk/c/hydra.lib`) in different ways.  Times are worked out from measured ones, and marked so.  Nothing here
has been run.

Every C program carries its own copy of the library.  `hello` is 5.9K, of which 148 bytes are its own.  A C program has
30K of RAM for everything, so the 3K to 11K of library in each is what stops the larger ones growing.  This puts one
copy in the paged ROM, where every C program can see it.

**In short:**

* **A library module, `clib`**, one 16K bank.  A C program keeps that bank at `$A000` for as long as it runs, and calls
  it with a plain `jsr`.  C programs use neither that address nor their paged ROM bank register today.
* **What it gives**: 4.6K to 10K more RAM in each of HydraOS's seven C programs, some 60K less of the ROM disk, and
  programs that start sooner: one that prints, some 25 ms where it's 73 today (worked out, 2.0A).
* **What it costs**: 11K of the library doesn't fit and stays as it is; the library's entries, and 900 bytes of a
  program's RAM, are fixed for good once programs outside the ROM rely on them; and a second way to link has to be
  tested.
* **Who can't use it**: programs that need `$A000` for something else.  Dingus Quest Zero's largest two are already such
  programs on `reborn-commands`.  They're linked as today.
* **My recommendation**: worth doing, but after the merge, the folders, and the C library's own list (missing calls,
  headers, a lighter `printf`).  Those change what goes in the ROM, and it should go in once.  Do step 1 first: it
  proves the gain on `grep` and `sort`, and can be dropped without a trace.

---

### **1. What each program would gain**

"File" is the program as loaded.  The last column is the RAM it gets for its own use: the library's code, less the fixed
block of [section 4](#ram).

| Program | File today | File then | More RAM |
| :-- | --: | --: | --: |
| `grep` | 13,134 | 5,068 | 7,505 |
| `sort` | 11,620 | 2,344 | 8,714 |
| `calc` | 13,507 | 6,720 | 6,225 |
| `db` | 20,377 | 9,366 | 10,451 |
| `dis` | 13,447 | 2,892 | 9,995 |
| `edit` | 25,556 | 20,418 | 4,635 |
| `bankrun` | 14,016 | 3,338 | 10,117 |
| Samples: `hello` | 5,911 | 266 | 5,073 |
| `philo` | 14,216 | 6,691 | 7,212 |
| `jukebox` | 8,473 | 1,650 | 6,254 |
| The game's `themegen` | 17,878 | 12,282 | 5,157 |

(With the larger of the two choices in [section 2](#what), and before the 60 to 80 bytes `crt0` needs to find the
module. `sort` holds its lines in what's left of the RAM, so it sorts files some 8K larger.)

A program's life is nearly all loading: 63 cycles a byte.  `hello` would load 5.6K less, 355,000 cycles: 50 ms on a
2.0A, 99 ms on a 1.8D.

---

<a id="what"></a>
### **2. What goes in**

The C library with `conio` is 27K, and a bank is 16K.  What nearly every program uses fits:

| Set | Entries | In the bank, of 16,384 | Free |
| :-- | --: | --: | --: |
| Files, stdio, `printf`, strings, `malloc`, character tests, the compiler's own routines | 206 | 17,523 | too big |
| **Larger**: without `gets`, `freopen`, `fdopen`, `bsearch`, `putenv`, folders, `stat`, `rand`, `utoa` | 192 | 15,984 | 400 |
| **Smaller**: also without `qsort`, `strtol`, `strtok`, `calloc`, `realloc` | 186 | 13,375 | 3,009 |

I'd take the larger, less `strtok` and its like, so that some 1K is free for faults mended later.  A `printf` with
`%N` and `%{base}` on a hook, as REVIEW.md proposes, gives 700 bytes more.

What's left out stays in `hydra.lib`, is linked into the programs that use it, and calls the ROM's part like anything
else: `scanf`, dates and times, `conio`, the numbers, windows, sound, graphics, banks, `qsort` if the smaller is chosen.
A second bank for some of it could come later.  It would need `XCALL`, some 60 cycles a call, so it's for large and slow
things such as `strftime` and `scanf`.

---

### **3. How a call gets there**

* The module starts with its header, then **a table of jumps**, three bytes for each entry, at `$A030`.
* The C program is linked with a library of names only: `_printf` *is* the address of its place in the table.  A call is
  `jsr _printf` as today, and costs 3 cycles more.  The program holds nothing of the library.
* `crt0` finds the module (`MODINFO`), puts its bank in `$01`, and leaves it there.  Each task has its own `$01`, and
  the kernel keeps it, so nothing else needs to change.
* Finding it looks at up to some 40 entries of the module directory, a few milliseconds.  If that shows, `SYSINFO` can
  give the bank: it's additive.
* **System calls** with a pointer into the bank work as they do for the programs that run in the ROM now.
* **`XCALL`**, for the numbers and the others, puts the caller's bank back.

**Four places need care:**

1. **A signal handler.**  A note can come while the numbers library is at `$A000`.  The handler would then call `printf`
   in the wrong bank.  `signal.s` must put `clib`'s bank in `$01` before the handler, and put back what was there after.
2. **The program's own functions called by the library** (`qsort`'s comparison, `atexit`'s): in the program's RAM, so
   they're reached as they are.  Only a program with code in banks of its own has to think about it, and that one is
   linked as today.
3. **A child in a bank** (`bank_call`) shares its parent's library through the parent's exports.  The names must come
   from the same table, or be linked in as now.
4. **A program with its own `putchar` or `malloc`.**  Today the linker uses the program's everywhere.  The ROM's
   `printf` would go on using the ROM's.  None of HydraOS's programs has one, but the manual has to say it.

---

<a id="ram"></a>
### **4. The library's own RAM**

The library has 904 bytes of variables, which must be at one address in every program, for good:

| What | Bytes |
| :-- | --: |
| `getenv`'s answer | 256 |
| `printf`'s buffer | 148 |
| `stdio`'s line and tables | 180 |
| The current folder's name | 128 |
| `rename`'s, the numbers', `errno`, the heap's, `atexit`'s and the rest | 192 |

* **Where:** at the top, `$7B00` to `$7EFF` (1K), with the C stack starting below it.  Above it nothing moves when a
  program grows, and the loader needn't put zeros in each file.  `clib`'s first entry clears it and puts the starting
  values in.
* **Room to grow:** 120 bytes of that 1K are spare.  `getenv`'s 256 can come down if its answers go on the heap.
* **The zero page:** the compiler's 26 bytes are at `$22` to `$3B` in every program.  They are today wherever the linker
  puts them; `hydra.cfg` has to say it.
* **A program that prints nothing** pays more than now.  One that only calls `write` is 605 bytes and uses 3 bytes of
  variables.  It can go on being linked as today, which is one reason to keep both ways.

---

### **5. What's fixed for good**

HydraOS's own C programs are in the same ROM as the library, so they always agree.  A program on an SD card may be older
or newer than the ROM.  So:

* **Entries are added at the end and never moved or taken away**, as with the system calls.  A list, `clib.def`, says
  which, as `api.def` does.  The build makes the table, the library of names, and the document from it, and a test fails
  if an old entry has moved.
* **The fixed block** has the same rule: the addresses of `errno`, `stdin`, `stdout`, `stderr` and the character table
  are part of it.
* **The program says which version it needs.**  An older ROM answers "needs a newer HydraOS" and the program ends, not
  crashes.  A ROM with no `clib`, such as another system on the base, says the same.
* **`FILE` stays opaque**: no program may look inside.  None does.
* **A cc65 newer than the ROM's** may pass arguments to its own routines another way.  The compiler's version is part of
  `clib`'s: a program made with another is linked as today.  cc65 did change such things between releases, and the
  project has its own copy, so this is under your control.

---

### **6. Two ways to link, and which is the usual one**

| | `hydra.lib` (as today) | `hydra-rom.lib` (names, and what isn't in the ROM) |
| :-- | :-- | :-- |
| Runs on | Any HydraOS with the same system calls | A HydraOS with this `clib` or a newer one |
| `$A000` | The program's | The library's |
| For | Programs that use `$A000`; tiny ones; other systems | Everything else |

The build uses the second for `/rom/bin` and the samples unless a program's folder says otherwise.  **For your own
programs I'd keep `hydra.lib` the default for the first release**, so that a program you give someone runs on their
machine, and change it once a `clib` has been in a ROM for a while.

---

### **7. The steps**

Each can be stopped after, and leaves the build and the tests passing.

| Step | What | How it's checked | Size |
| --: | :-- | :-- | :-- |
| 1 | **A trial**: the bank, the table and `crt0` by hand, for `grep` and `sort` alone | Their tests on both boards; RAM and start-up times measured against this page | Small.  If the gain isn't there, stop |
| 2 | `clib.def`; the build makes the table, `hydra-rom.lib` and `hydra.cfg`'s fixed addresses | A test that no entry has moved; the build fails if the bank overflows | Medium |
| 3 | `signal.s`, `atexit` and children in banks | A signal while the numbers library runs, that prints | Small |
| 4 | The seven programs of `/rom/bin` and the samples; `ctest` linked both ways and run both ways | The suite | Small |
| 5 | The version check, and the message | A program that asks for a later version | Small |
| 6 | The documents: how to choose, the four places above | The books' own checks | Small |

The ROM disk's 60K comes back at step 4.  The base would take `clib` with the C library's core, if that moves (step 11
of [REVIEW.md](REVIEW.md#steps)).

---

### **8. Looked at and not chosen**

* **`XCALL` for every function**, as the numbers do: nothing to fix at `$A000`, but some 60 cycles on each call, too
  much for `strlen` or the compiler's own small routines.
* **C programs in the shell's code cache** ([RUN.md](RUN.md)): it saves loading, not RAM, and a C program of 13K doesn't
  fit its 8K window.
* **Only a lighter library**: a hook for `%N` takes 940 bytes off a program that prints, and one for `hy_spawn` some 1.5
  to 2K off those that only start others (estimate).  Both are worth doing first, and help the programs that stay as
  they are, but don't come near this.

---

### **9. Yours to decide, when we get there**

1. **The step 1 trial: when?**  I'd do it after the C library's missing calls and headers, before any of the utilities
   in C.
2. **The set**: the larger (400 bytes free before the lighter `printf`), or the smaller (3K free).
3. **The usual way to link your own programs**: as today at first, or the ROM at once.
