# C

Programs for the Hydra in C, with **cc65** (`cc65`, `ca65`, `ld65`).  A C program is a HYX2 file, as an assembly one
is: a 48-byte header, then its code and data, which `SPAWN` reads into a task's RAM at `$0800` and starts.  cc65's own
target `none` does the compiling; the Hydra's part is the start-up, the link, and a library under the standard one, so
standard C (stdio, files, `malloc`, `printf`, `system`, `signal`, conio) works on the Hydra's files and devices.

## Contents

1. [The SDK](#the-sdk)
2. [A program](#a-program)
3. [Numbers](#numbers)
4. [Building it](#building-it)
5. [Which C library](#which-c-library): a copy of its own, or the one in the ROM
6. [Running it](#running-it)
7. [Events](#events)
8. [The multitasking demos](#the-multitasking-demos)
9. [How C reaches the system](#how-c-reaches-the-system)

---

## The SDK

The C SDK is two folders.  `base/sdk/c` ([its README](../../base/sdk/c/README.md)) has what a C program needs on any system
on the base: the start-up, the links, the Hydra's calls, files and stdio.  `hydra-os/sdk/c` has what HydraOS adds.  The
build makes one library of them, and puts the whole, with the generated headers and the samples, in `hydra-os/bin/sdk/c`,
to take anywhere.  In the table, (base) marks what's in `base/sdk/c`; a program for a system of your own has only that
([programs in C there](your-own-os.md#programs-in-c)).

| File | What it is |
| :--- | :--------- |
| `include/hydra.h` | The one to include for the Hydra's own calls: the base's (`hydrabase.h`), and HydraOS's: the windows' (`hy_wnew` ...), conio's colours and keys |
| `include/hydrabase.h` (base) | Tasks and exit statuses, the namespace, the tick, RAM banks, semaphores, shared segments, any call by `hy_call`, and what cc65's headers leave to a target: `setenv`, `fstat`, `isatty` |
| `include/hydracalls.h` (base) | Every system call's address, error code and constant, each with `HY_` before its name.  Made from `base/spec/` by the build, kept in Git: never edit it |
| `include/snd.h` | Sound: the YM2151 and the Vera X's PSG through the sound driver: claims, patches, notes, volumes, bends, drums, waveforms, MML, songs |
| `include/vera.h` | The Vera X: the bitmap and drawing on it, VRAM, the palette, sprites, frames, the mouse, the keys held (`vid_keys`); the chip claimed and its registers; `hydra_tgi`, cc65's TGI's driver |
| `include/event.h` | [Events](#events): keys, files, times and the program's own signals, each its function, waited for all at once |
| `include/num.h`, `numdefs.h` | The Hydra's numbers ([below](#numbers)) |
| `include/asm.h`, `asmdefs.h` | The asm library: `dis_insn` (an instruction disassembled), symbol files (`lbl_load` ...) |
| `include/dice.h` | Dice for games: a die and dice summed, with a modifier, open-ended dice, the best (or worst) of several rolls, and the random numbers they're rolled with (xorshift32, as hylang's and HyForth's; `rseed` seeds them): danlang's `lib/dice.dl` in C |
| `include/harn.h` | HârnMaster's rules for a character, on `dice.h`'s dice: a character made at random (or from a template), its skills and their tests, the combat tables, falling, healing: danlang's `lib/harn.dl` in C.  The card's `hmchar` is written on it.  (Its source is the games', `games/lib/c`: in the library when HydraOS is built with them) |
| `include/bankprog.h`, `child.cfg` (base) | A program's own bank programs, its **children** ([the kernel](../03-base/kernel.md#bank-programs)): `bank_fn` has one loaded and gives a handle to an entry, `bank_call` calls it; `child.cfg` is a child's link (an o65 module at `$8000`) |
| `hydra.cfg` (base) | The link: the header, code and data from `$0800`, the BSS, the heap, and the C stack (2K) down from `$7F00` |
| `hydra-rom.cfg`, `lib/hydra-rom.lib` | The link, and the library, for a program that uses the C library in the paged ROM ([below](#which-c-library)).  The build makes both, from `clib.def`: they're in `bin/sdk/c`, not in the sources |
| `clib.def` | What of the library is in the paged ROM, and at which addresses |
| `lib/` | The library's sources, in both folders, built with cc65's `none.lib` into `hydra.lib`.  `hydra.h`'s calls are split by call, so a program links only what it calls: `hydra.c` has those nearly every program makes (the tick, its task, semaphores, `hy_banks_alloc`, `hy_seg_attach`), `hytime.c`, `hytask.c`, `hyns.c`, `hybanks.c`, `hyseg.c`, `hyerrstr.c`, `hyfore.c`, `hysemw.c`, `hyspawn.s`, `hychild.c` (`hy_wait`), `hyspeed.c` and `hywait.c` the rest, and `hyregs.c` the registers they share |
| `samples/` | `hello`, `upper`, `code`, `keys`, `tones`, `jukebox`, `sketch`, `shapes`, `ctest`, `ntest`, `harn` (a character made and a blow struck at it: `harn.h`), `stamp` ([events](#events)), and the multitasking demos |

---

## A program

```
#include <stdio.h>

int main (int argc, char* argv[])
{
    printf ("hello, %s\n", argc > 1 ? argv[1] : "world");
    return 0;
}
```

* `argv[0]` is its name: its file's (`/sd/0/sample/c/hello`'s is `hello`); its arguments are rc's words,
  all of them (4,096 bytes at most, counting one more for each word and one at the end: the kernel's limit).  A long
  list takes room from the heap.
* `main`'s value, or `exit`'s, is its exit code (0 is success); `hy_exits ("why")` ends it with a message and
  code 1, as Plan 9's `exits` does.  rc's `$status` is the message if there is one, else the code.
* Its fds 0, 1 and 2 are stdin, stdout and stderr: its window's console, or what rc gave it (`<`, `>`, `|`).
  stdio is buffered: a file's bytes are read and written 255 at a time, a console's output a line at a time
  (and before any read), stderr's at once; it all goes out at `fflush`, `fclose` and the program's end
  (after `atexit`'s functions, five at most).
* Files: `fopen`, `open`, `read`, `write`, `lseek`, `stat`, `fstat`, `remove`, `rename`, `mkdir`, `rmdir`,
  `chdir`, `getcwd`, and `opendir`/`readdir` (`hy_dirstat`: an entry's whole stat record).  Names go through its
  namespace, as rc's do; `hy_bind`, `hy_mount` and `hy_unmount` change it.  `rename` gives a file a new name in its own
  directory: another directory is refused (`EINVAL`; `mv` copies the file, then removes it).  With `O_APPEND` (and
  `fopen`'s `"a"`) each write goes to the file's end first.  A `close` or `fclose` that fails has closed the file all
  the same: something written to it was lost.
* Compressed files: a `z` in `fopen`'s mode (`"wz"`), or `O_COMPRESS` in `open`'s, makes one, and `HY_MCOMPRESS` is `hy_bind`'s `-z`.
  They're read and written as any other.  `open`'s `O_COMPRESS` is `$100`, not the kernel's `$20` (`HY_O_COMPRESS`), which is
  `O_TRUNC` here.
* `stdio` given the NULL of a failed `fopen` does nothing, and gives an error as for a closed file.
* A failed call returns -1 (or NULL) and sets `errno` (cc65's: `ENOENT` ...) and `_oserror` (the kernel's own
  code, `HY_E_NOENT` ...; `_stroserror` and `hy_errstr` give its text, the kernel's).
* Its environment is a copy of rc's variables: `getenv`, `setenv`, `putenv`, `unsetenv`.
* `system ("cmd")` runs a command line with rc (`rc -c`): its value is the command's exit code.  `hy_spawn` starts a
  program in a task of its own, `hy_wait` waits for it and takes its code and message; `hy_exec` runs a program in this
  one's place, in its task (Plan 9's `exec`: back only if it fails); `hy_parent` is the task that started this one.
  `hy_taskfore (task, on)` puts this task, or one it started, in the foreground ([the
  kernel](../03-base/kernel.md#the-scheduler)), or takes it out.
* Semaphores, for tasks that share something: `hy_sem_new` (a count, or `HY_SEM_MUTEX`), `hy_sem_acquire` (it waits),
  `hy_sem_try`, `hy_sem_wait` (it waits a number of ticks at most), `hy_sem_release`, `hy_sem_free`.  Every task's, by
  number; the program's end frees those it made and gives back the mutexes it holds.
* Shared segments, memory several tasks see: `hy_seg_create` (banks of 8K: its number, this task attached),
  `hy_seg_attach` (another task, given the number), `hy_seg_map` (a bank of it at `HY_BANK_WINDOW`, `$8000`),
  `hy_seg_detach`.  The last task attached to go frees it.
* `signal (SIGINT, f)`: Ctrl-C at its window (the interrupt note) runs `f`; `SIG_IGN` ignores it; the default
  ends the program.  Then the program goes on: a read that was waiting gives -1 (`errno` is `EINTR`; `getchar` and
  `fgets` give `EOF` and `NULL`, with `feof` and `ferror` both 0), and the next one reads.  `f` may make `hydra.h`'s calls (but
  `hy_spawn` and `hy_exec`), `read` and `write`; not stdio, `malloc` or numbers, which the program may be in the middle of.
* conio (`conio.h`) works the console as an ANSI terminal: `clrscr`, `gotoxy`, `textcolor`, `revers`, `cursor`;
  `cgetc` reads keys raw (no echo, each as it's typed, the cursor and function keys as one code each: `CH_*` in
  `hydra.h`) until the program ends.  `screensize` is the window's size (its `consctl`'s `size` line); `cgetc`
  gives `CH_RESIZE` when it changes, and `screensize` then has the new one.  With `keys mods` written to `consctl`, a
  key the terminal sent modified comes as `CH_MOD`, its modifiers (`HY_MOD_SHIFT`, `HY_MOD_ALT`, `HY_MOD_CTRL`), then
  the key.
* The window's chrome (`hydra.h`): `hy_wlabel` its title, `hy_wstatus` its status line (the footer's `%s`),
  `hy_wctl` any line of its `wctl` (`chrome screen off` ...); `hy_wnew (flags)` a window made, not shown (`HY_WGROUP`:
  in a group of its own), its number: its files `#cN` (`#cN/cons` ...), or `#kN` for a program on the Vera X's screen
  (`getenv ("console")` says which), the window gone with its last cons closed.
* Sound (`snd.h`): claim the channels it uses (`snd_claim`), then patches, notes, volumes, bends and drums on
  them; they're given back as it ends.  `snd_play` plays a song in the background (`play`, in a task of its own).
* `time` is the system's clock (`/dev/time`; `hy_time`, in seconds since 2000), `clock` the ticks since the
  program's start; `sleep` and `hy_sleep_ticks` let the other tasks run, and `hy_sleep_until` sleeps till a tick
  count (for steady timing: a time already passed returns at once).
* `hy_speed (HY_SPEED_SLOW)` puts the program in slow mode, 3.58 MHz, and answers what its speed was, to put back;
  `HY_SPEED_ASK` only asks.  What it starts has its speed.  A 1.8D board's is always slow.
* Its RAM: `$0800` to `$7F00` (`$7C00` [with the ROM's library](#a-programs-ram)), for the program, its BSS, the heap
  (`malloc`) and the C stack (2K); its own RAM banks at `$8000`-`$9FFF` (`hy_banks_alloc`, `hy_bank`).  The 6502's
  stack is 256 bytes: deep recursion runs out of it.  cc65's runtime has the zero page from `$22` (26 bytes); the program's own goes after it, to `$7F`.

---

## Numbers

`num.h` gives C the numbers hylang, HyForth and BASIC have: integers of any size (to 255 bytes), fixed decimals
(`1.25`), rationals (`2/3`) and complex numbers (`1+2i`), all exact, worked by the number libraries in the paged
ROM.  A number is an array of bytes (`num_t`) in their stored format: `NUM_MAX` (1,040) at most, most of them a few.

```
#include <stdio.h>
#include <num.h>

int main (void)
{
    num_t a[32], b[32], c[64];

    num_parse (a, sizeof a, "2/3", NULL, NULL);
    num_parse (b, sizeof b, "0.5", NULL, NULL);
    num_add (c, sizeof c, a, b);
    printf ("%N, in binary %{b}N\n", c, c);        /* 7/6, in binary 111/110 */
    return 0;
}
```

* A function that makes a number takes its place and its room first, then its operands, and gives back the
  result's length; or -1, and `num_error` says why (`NE_DIV0` ...; `num_strerror` its text).  A result may go
  over one of its operands.  `num_size` is a number's length, from its bytes.
* The first call readies the libraries (`num_init`): it takes two of the program's RAM banks.
* Numbers are read and written in the base, decimal at the start; `num_set_base` changes it, with hylang's base
  strings (`"x"` writes `FF`, `"#x"` `#xFF`; `"b"`, `"o"`, `"c"` balanced ternary, `"16r"`, `"[01]"` digits of
  its own ...).  `num_parse` and `num_display` take a base of their own too (`NULL`: the base); `num_format` is
  hylang's `format` (`"{} is {x}"`).
* `num_digits` sets the math functions' precision, 12 significant digits at the start: `num_sqrt` of 2 is
  `1.41421356237`, of `9/4` exactly `3/2`.
* `printf` (`fprintf`, `sprintf`, `snprintf` and their `v` forms) writes a number with `%N` (a `num_t*`), in the
  base; and with a base in braces right after the `%`, for `%N` and C's integers alike: `%{x}N`, `%{#b}d`
  (`#b101`), `%{c}ld`, `%{16r}u`; `%{}N` the base, and `%{*}N` the base from the arguments, a string (before a `*`
  width's).  The width, `-` and `0` pad the whole text (`0`'s zeros go after a minus sign), a `+` or a space goes
  before a number not below 0, and a precision is passed over: a number is written whole, however long (2^1000's 302
  digits; its text 8K at most).
  Without braces, `%d` and `%x` are C's own.
* `scanf` (`fscanf`, `sscanf`) reads them the same way: `%N` a number into a place and its room, two arguments
  (`scanf ("%N", n, sizeof n)`), and `%{x}d` an `int` in base x.  Such a conversion reads a word: up to white
  space, its width, or the character the format has next (`"%N,%N"` reads `1/2,3`), all of which must be a number.
* `calc` (`programs/calc`) is a program on it; the sample `ntest` is its test.  Assembly has the same calls:
  `sdk/asm`'s `numbers.inc` and `numlib.s` ([libraries](libraries.md#the-number-libraries)).

---

## Building it

In this repository, a program in a folder of its own (its `.c` files, and `.s` files if it has any):

```
node build.js prog path/to/hello          # path/to/hello/hello.hyx
```

With cc65 and `bin/sdk/c` alone:

```
cc65 -t none --cpu 65C02 -O -I sdk/c/include hello.c
ca65 --cpu 65C02 hello.s
ld65 -C sdk/c/hydra.cfg -o hello.hyx hello.o sdk/c/lib/hydra.lib
```

`node build.js prog` and these lines give the program a copy of the library of its own.  It can use the one in the ROM
instead, and be much smaller.  If the library's own sources have changed since it was built, `prog` builds it again first.

---

## Which C library

There are two ways for a program to have the C library.  The source is the same for both; only the link differs.

| | A copy of its own | The ROM's |
| :- | :---------------- | :-------- |
| What's in the program | Every part of the library it uses | A short start, and only the parts it uses that aren't in the ROM |
| `hello`'s file | 6,239 bytes | 379 bytes |
| `sed`'s file, and the RAM it has left | 21,891 bytes, 5.9K | 13,486 bytes, 13.6K |
| `$A000-$DFFF` | The program's to use | The library's |
| It runs on | Any HydraOS that has the system calls it makes | A HydraOS with this C library in its ROM, or a later one |

The library in the ROM is the module `clib`, one bank.  A program that uses it keeps that bank at `$A000` for as long as
it runs, and calls `printf` with a plain `jsr`, as it would its own.  What's there is what most programs use: files and
`stdio`, the `printf`s, the usual string and character functions, `malloc`, `atoi`, `rand`, `atexit`, and the Hydra's
calls for tasks, time, semaphores and shared segments, with the compiler's own routines.  The rest (`scanf`, `qsort`,
`conio`, sound, graphics, numbers, directories, `signal` ...) is linked into the programs that use it, as before; you
needn't know which is which.

**Which to choose:**

* **The ROM's**, for a program on a Hydra whose ROMs you look after.  It usually has 5K to 10K more RAM left, and starts
  in half to three quarters of the time.  Each call of the library takes 3 cycles more, some 3% of a long job.  HydraOS's own C
  programs in `/rom/bin` and the samples use it.
* **A copy of its own**, for a program you'll give to someone whose ROMs may be older, and for one that needs `$A000` for
  itself: code of its own in the paged ROM, say.  It's what a program gets if you don't choose, and what the games have.

**The ROM's library keeps its place.**  Since HydraOS 2.0 its functions' addresses, and those of its variables in your
program's RAM, are fixed: a later ROM can mend a function or add new ones, and moves none.  So a program linked with it
runs on 2.0's ROMs and on later ones, for as long as the version of the [system calls](../03-base/calls.md) stays the same.  One
that uses a function added later needs a ROM that has it, and says so if it doesn't.

**To choose**, put a file named `clib` in the program's folder, with one word in it: `rom`, or `own`.  `node build.js
prog` goes by it, and so does the whole build.  (A program with a link of its own, a `NAME.cfg` in its folder, can only
have its own copy: the build says so.)  With `bin/sdk/c` alone, the choice is the last line:

```
ld65 -C sdk/c/hydra-rom.cfg -o hello.hyx hello.o sdk/c/lib/hydra-rom.lib
```

On a ROM with no C library, or an older one, such a program prints `needs a newer ROM's C library` and ends.  That's its
`$status` too.

### What to look out for

With the library in the ROM:

* **The bank at `$A000`** is the library's: don't write `$01`.  `XCALL` ([libraries](libraries.md#xcall)) is safe, since
  it puts the bank back; the numbers and the asm library are called with it.  Your RAM banks, at `$8000`, are as they were.
* **Note handlers in assembly.**  A note can come while another library's bank is at `$A000`.  `signal` sees to that, so
  a handler in C needs nothing.  One you set yourself with `NOTIFY` has to, if it calls the library: it keeps `$01`,
  puts the library's bank there (`__clib_bank` has it), and puts back what it kept at the end.
* **A library function replaced by one of your own**, a `malloc` or a `putchar`.  Your program's calls go to yours, but
  the library's own calls go on to the ROM's.  (With a copy of its own, they'd go to yours too.)  So the ROM's `malloc`
  goes on using the heap, for the buffers of files among others, and yours needs memory of its own: an array, or a RAM
  bank.
* **Bank programs** need nothing: a child calls the library through its caller, which gives it all that's in the ROM, not
  only what the caller uses itself.  The same `.bp` file works with a caller linked either way.

### A program's RAM

| Addresses | With a copy of its own | With the ROM's library |
| :-------- | :--------------------- | :--------------------- |
| `$22-$3B` | The compiler's 26 bytes of zero page | The same |
| `$3C-$7F` | The program's zero page | The same |
| from `$0800` | The header, the code (the library's parts with it), the constants, the data, then the BSS | The same, with little of the library |
| after the BSS | The heap, up to the C stack's room | The same |
| the C stack, 2K | `$7700-$7EFF` | `$7400-$7BFF` |
| `$7C00-$7EFF` | (The C stack's) | **The library's variables**: `errno`, the open files, `printf`'s buffer ... |
| `$7F00-$7FFF` | A page to spare, which `PAGES_ALLOC` can give | The same |

The 768 bytes at `$7C00` are taken whatever the program uses, and it still comes out ahead: `code`, the smallest sample,
by 234 bytes, and `bankrun` by 11,012.

---

## Running it

As an assembly program is run ([assembly](assembly.md#running-it)): copy it to a card or the RAM disk, and type its path, or its
name if it's in `.` or a `bin`.  The samples are on the SD card (`bin/sdcard.img`): `/sd/0/sample/c/hello you`,
`echo hi | /sd/0/sample/c/upper`, `/sd/0/sample/c/keys`, `/sd/0/sample/c/tones`; `cd /ram; /sd/0/sample/c/ctest a 'b c'` runs the
library's test.

---

## Events

`event.h` is for a program that waits for several things at once, as [hylang's](../06-languages/hylang.md#events) and
[HyForth's](../06-languages/hyforth.md#events) events do.  It says which function has what, then `ev_run` calls each as its event
comes, one at a time, and sleeps in between, using no CPU.  This is a clock, till `q`:

```
#include <stdio.h>
#include <event.h>

static unsigned seconds;

#pragma warn (unused-param, off)
static void tick (int timer)
{
    printf ("%u ", ++seconds);
}

static void typed (int key)
{
    if (key == 'q') {
        ev_stop ();
    }
}

int main (void)
{
    ev_every (HY_TICK_HZ, tick);
    ev_keys (typed);
    ev_run (EV_FOREVER);
    return 0;
}
```

| Function | Does |
| :--- | :--- |
| `ev_keys (f)` | `f (key)` at each key, raw; `ev_keys (0)`: no more |
| `ev_file (fd, f)` | `f (fd, buf, n)` when there's something to read from `fd` (a pipe, a device's file): `n` bytes in `buf`, 128 at most.  The last time, `n` is 0 (its end) or -1 (an error), and `fd` is `f`'s to close.  `f` 0: no more |
| `ev_after (ticks, f)`, `ev_every (ticks, f)` | `f (timer)` once, that long from now, or again and again, never later for a slow one: the timer, or -1 |
| `ev_cancel (timer)` | That timer, no more |
| `ev_signal (f, data)` | `f (data)`, after what's been signalled before |
| `ev_run (ticks)` | They're called as they come, for `ticks` at most (`EV_FOREVER`; 0: what's there now): 1 when `ev_stop` ended it; 0 when the time's over, or nothing more can come |

There's room for 8 files, 8 timers and 16 signals; one more gives -1, and `errno` is `ENOMEM`.  A function that signals itself
again, to do its work a little at a time, keeps nothing else out.  What's been printed is seen before each wait.  The sample
`stamp` puts the time before each line of a pipe: `{echo one; sleep 1; echo two} | /sd/0/sample/c/stamp`.

Under it are the kernel's two calls, in `hydra.h` for any program on the base: `hy_fd_wait` (`FD_WAIT`) and `hy_read_now`
(`READ_NOW`); [files](../03-base/files.md#waiting-for-several-files) has how they go together.

---

## The multitasking demos

Five samples show tasks working together.  Each is one program that starts copies of itself as its workers (each in
a task of its own, given what it needs as arguments: a shared segment's number, semaphores' numbers), draws what
they do as they do it, and says how it went.  They find themselves by `$prog`, the path rc started them from
(`getenv ("prog")`: so a copy runs from anywhere, `/ram/round`), else as `/bin/NAME`, `./NAME` or
`/sd/0/sample/c/NAME` (a file, not a directory of that name), so after `bind -a /sd/0/sample/c /bin` (at rc, or
HyForth's `bind`) they run by name.  Each
needs four or five tasks free besides its own; Ctrl-C ends them all, and the program says how far it got.

| Sample | What it shows |
| :----- | :------------ |
| `race [TASKS [ADDS]]` | Why shared memory needs a lock: four tasks add 1 to a counter in a shared segment, 500 times each (read it, work a little, write it back).  With nothing to keep them apart, a task stopped between its read and its write undoes the others' adds, and many are lost; with a mutex around each read and write, none are |
| `chorus` | The console as a shared resource: four tasks print a line each a letter at a time.  With nothing between them the letters tangle; with a mutex held for a whole line each line is whole; with a baton (a semaphore each, passed round: wait for yours, print, give the next one's) the lines come in turn |
| `philo [-d] [-n MEALS] [N]` | The dining philosophers: five tasks, a fork (a mutex) between each two, a live table of who's thinking, hungry or eating and who holds which fork.  Taking the lower-numbered fork first, they never deadlock; with `-d` each takes their left fork first, and they soon do: the program sees it and ends them |
| `prodcons [-n ITEMS]` | Producers and consumers: two tasks make items and two use them, through a ring of 8 slots in a shared segment, kept in step by two counting semaphores (free slots, filled ones) and a mutex.  The ring fills while the producers are quicker and empties while the consumers are, each side waiting (using no CPU) when it must |
| `round [TIMES [TICKS]]` | "Row, Row, Row Your Boat" as a round: four tasks a voice each, on YM2151 channels 0-3, two bars apart.  They meet at a barrier (semaphores), then each keeps its own time by the tick (`hy_sleep_until`), and the words light up as they're sung.  In the emulator, `sim/run.js -i --sound` plays it in a browser |

Each runs as a test too (`tests/tests.js`: race, chorus, philo, prodcons, round): no adds lost with the mutex, the
lines whole and in turn, no fork ever in two hands and the deadlock seen, every item used once, every note in time.

---

## How C reaches the system

* **The start-up** (`lib/crt0.s`, or `clib/crt0.s` with the ROM's library) is the program's HYX2 header and its `main`:
  it sets up cc65's C stack and the heap, turns the kernel's argument list into `argc` and `argv`, calls `main`, and ends
  with `EXITS` and `main`'s value.
* **The library** is cc65's `none.lib` with the Hydra's modules **in place of** cc65's: each module of `lib/` is named as
  the cc65 module it replaces (`open`, `read`, `write`, `fclose`, `getenv`, `conio` ...), so cc65's own code (stdio's
  formatting, `malloc`, the string functions) runs unchanged on top.
* **Any call**: `hy_call (HY_NAME, &regs)`, with `struct hy_regs` holding `.A`, `.X`, `.Y` and `r0`-`r3`:

```
#include <hydra.h>

unsigned char info[HY_TI_SIZE];
struct hy_regs r;
r.a = 0;                                    /* .A: a task */
r.r[0] = (unsigned) info;                   /* r0: where what's known of it goes */
if (hy_call (HY_TASKINFO, &r) != 0) ...     /* 0, or the error code (and errno, _oserror) */
```

* **Errors**: a failed call returns -1 (or NULL) and sets `errno` (the POSIX code `base/spec/errors.def` gives each of
  the kernel's codes) and `_oserror` (the kernel's own, `HY_E_NOENT` ...).
* **The zero page**: cc65's runtime has `$22` up (26 bytes), and the program's own goes after it, to `$7F`.  A library
  routine that cc65's own assembly calls (`_cputc`, `_fgetc`) keeps the runtime's scratch registers it relies on.
* **Notes**: `signal (SIGINT, f)` is a note handler for Ctrl-C's note; the default ends the program.  `lib/signal.s` keeps
  what the program was in the middle of round `f`: the runtime's zero page, `r0`-`r3`, `hy_call`'s registers, the errors.
