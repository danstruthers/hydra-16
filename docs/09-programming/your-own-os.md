# An operating system of your own

The base gives an operating system on the Hydra-16 its hardest parts: the kernel, its calls, the interrupt path, a
console driver, the kernel's devices, the disks and their file system.  So a new system is mostly modules: what runs at
boot, and what the user sees.  HydraOS is one such system (`hydra-os/`: its drivers, shells, languages and tools are all
modules and programs on this kernel).  **tinyos** (`base/samples/tinyos`) is another, as small as one can be and still be
of use: a console, a shell, files on SD cards, a driver of its own.  This page walks through it, and it's there to be
copied.

## Contents

1. [tinyos](#tinyos)
2. [What the kernel gives](#what-the-kernel-gives)
3. [What boots](#what-boots)
4. [A module](#a-module)
5. [Init: the console and the namespace](#init-the-console-and-the-namespace)
6. [The shell](#the-shell)
7. [Programs](#programs)
8. [Programs in C](#programs-in-c)
9. [Building it](#building-it)
10. [Running and testing it](#running-and-testing-it)
11. [A system of your own from it](#a-system-of-your-own-from-it)
12. [What else the base has](#what-else-the-base-has)

---

## tinyos

```
$ cd base/samples/tinyos
$ node build.js
$ node run.js -i
```

builds it, the base first, and starts it in the emulator with its console in your terminal (Ctrl-A x quits):

```
task F: ser
task E: kdev
task D: storage
task C: counter
task 1: init

tinyos: a name runs /bin's program of that name; ls /bin lists them

$ ls /bin
cat
ls
put
wc
init
$ put /dev/counter/ctl add 5
$ cat /dev/counter/count
5
```

| File | Lines | What it is |
| :--- | :---- | :--------- |
| `rom.txt` | 7 | The paged ROM's modules, and which is init |
| `init/init.s` | 225 | Init, and the shell |
| `programs/ls`, `cat`, `put` | 162 | Its programs, on the ROM disk |
| `programs/wc` | 52 | Another, in C |
| `build.js` | 56 | Its build, on the base's |
| `run.js`, `test.js` | 76 | The emulator with its ROM, and its test |

Its driver is the base's sample, `base/samples/counter` ([servers and drivers](servers.md#a-server-walked-through) walks
through that).  The whole system is 7 banks of the paged ROM, of a chip's 32.

---

## What the kernel gives

The kernel is the BIOS ROM (`base/bin/bios_rockwell.bin`, or `bios_wdc.bin` for a WDC serial chip), the same for every
system, with its 103 calls ([the system calls](../03-base/calls.md)): tasks and the scheduler, memory and banks, shared
segments, semaphores, notes, the clock, files and the server protocol, namespaces, the loader.  Your system uses them as
HydraOS and tinyos do; it never needs to change the kernel.

---

## What boots

The kernel boots, runs POST, then starts what the paged ROM's **module directory** says ([the
boot](../03-base/boot.md)):

1. **The boot drivers**: each module of type driver with the flag `HF_BOOT`, in the directory's order, the first in task
   F, the next in E, and down.  Each runs its `init` (it registers its device letters, `SRV_REGISTER`, and owns its
   interrupt lines, `IRQ_OWN`); the boot waits for them all.
2. **Init**: the directory's init entry, a program, in task 1, with an empty namespace of its own and no fds: it builds
   them.  **Init is the system.**

The directory is made from a list, `rom.txt`.  tinyos's:

```
init        init
module      ser         ; The base's: the console (#c), started first: task F
module      kdev        ;   the kernel's devices (#m #n #p #e #t ...): task E
module      storage     ;   the SD cards, the ROM disk, and the files on them (#f): task D
module      counter     ; The base's sample driver (#k: base/samples/counter): task C
module      init        ; This system's: task 1
```

`ser` and `kdev` are what nearly every system keeps (or a console driver of its own in `ser`'s place, as HydraOS's
`cons`); a system with no disks leaves `storage` out.

---

## A module

A module is a program, a driver or a library in the paged ROM, run in place in its banks (one to eight; a small one
shares its bank with others, at a page of it), with a 48-byte header first (`base/sdk/asm/hyx2.inc`):

```
.include "hydra.inc"                                        ; The calls and the constants
.include "hyx2.inc"                                         ; A module's header
.include "macros.inc"                                       ; LDR, PRINT

            HYX2_PROGRAM "init", main

.code
main:
            ...
```

* **A program** (`HYX2_PROGRAM name, main`) runs in a task of its own, its RAM from `$0400` (its data and BSS) up to its
  break, its zero page `$22-$7F`.  `main` gets `r0` = its arguments, and its `rts` ends it.  `SPAWN "#m/NAME"` starts one
  (kdev's `#m` serves the directory's modules as files; bound at `/bin`, `SPAWN "/bin/NAME"`).
* **A driver** (`HYX2_DRIVER name, init, serve, irq, stop, flags`) serves a device: its files, by the kernel's server
  protocol, through srvlib ([servers and drivers](servers.md)).  Its `irq` entry gets the lines it owns.
* **A library** (`HYX2_LIBRARY`) is code another task calls in its own task with `XCALL` ([libraries](libraries.md)).

---

## Init: the console and the namespace

Init starts with nothing open and nothing named, so it does three things before it can talk to anyone.

**The console** is fds 0, 1 and 2, which every program it starts will have too.  With no namespace yet, a device is opened
by its letter, `#c`:

```
            LDR         r0, s_cons                          ; "#c/cons": fds 0, 1 and 2 (the first free each time)
            lda         #O_RDWR
            jsr         OPEN
            lda         #0
            jsr         DUP
            lda         #0
            jsr         DUP
```

**Ctrl-C.**  Init writes `group` to `#c/consctl`: the console's notes then go to this note group, init's and its
programs'.  A note's default is to end the task, so init asks for its own with `NOTIFY`: its handler clears the carry and
returns, which means "go on".  A program with no handler ends, and init doesn't ([notes](assembly.md#notes-and-ctrl-c)).

**The namespace** is a table, a row for each `BIND`: the device, or a folder of it; the place; and whether it goes there
in place of what's there (`MREPL`) or with it, after it (`MAFTER`):

```
ns:
            AT          "#/", "/", MREPL                    ; The root: an empty folder for each place below
            AT          "#c", "/dev", MAFTER                ; cons consctl ser serctl: the console (ser)
            AT          "#n", "/dev", MAFTER                ; null zero kmesg
            AT          "#t", "/dev", MAFTER                ; ticks
            AT          "#k", "/dev/counter", MREPL         ; count ctl: this system's own driver (counter)
            AT          "#m", "/dev/mod", MREPL             ; The ROM's modules
            AT          "#e", "/env", MREPL                 ; The environment
            AT          "#p", "/proc", MREPL                ; The tasks
            AT          "#f", "/sd", MREPL                  ; The SD cards' files: /sd/0 ... (storage)
            AT          "#fx", "/rom", MREPL                ; The ROM disk's
            AT          "#fx/bin", "/bin", MREPL            ; The programs: the ROM disk's ...
            AT          "#m/bin", "/bin", MAFTER            ;   then the ROM's program modules
            .word       0, 0
```

(`AT` is a macro at the table's top; it lays down a row.)  A bind that fails is passed over: with no `storage` in the ROM,
say, there's just no `/sd`.  The programs init starts share its namespace, so this is done once.

`#/`, the root, has an empty folder for each place the base's devices usually go: `bin`, `dev`, `env`, `proc`, `ram`,
`rom` and `sd`, and in `dev`, `mod` and `seg`.  They're there so that `ls /` shows them; a place needs no folder to be
bound at (`/dev/counter` has none, and `ls /dev` doesn't show it).  A system that wants other folders gives `kdev` its own
list ([the kernel's devices](../04-drivers/kdev.md#the-root)).

HydraOS's init does the same from a file, `/lib/namespace`, of `bind` and `mount` lines (`hydra-os/sdk/asm/nslib.s`), so
the user can change it.

---

## The shell

The rest of init is a loop: a prompt, a line, its words, a program.  The console driver does the line's editing: `READ`
from fd 0 gives a whole line.  The first word is the program: a path if there's a `/` in it, else a name in `/bin`; the
words after it are its arguments, each ended by a zero byte, with an empty one last.  `SPAWN` starts it in a task of its
own, and `WAIT` waits for it:

```
            LDR         r0, path                            ; (r1: the words after the first)
            lda         #0
            jsr         SPAWN
            bcs         @failed
            sta         child
@wait:
            LDR         r0, msg
            lda         child
            jsr         WAIT
            bcs         @wait                               ; (Ctrl-C comes to init as well: E_INTR, and on it waits)
```

`WAIT` gives the program's exit code and its last words, which the shell shows if there are any (`cat: interrupt`).  A
program that can't be started is said with the error's text, from `ERRSTR` (`nosuch: not found`).

That's all this shell has: no pipes, no `>`, no variables.  `PIPE`, and an fd map given to `SPAWN`, are how HydraOS's `rc`
has them ([the system calls](../03-base/calls.md)).

---

## Programs

A program can be a module, as init is, or a **file**: on the ROM disk, on an SD card, on a RAM disk.  tinyos's four are
files on the ROM disk, which is where most of a system's programs belong: a file takes 1K at a time and no place in the
module directory.  A file's source is the same as a module's; the build makes it one of two kinds:

* **a RAM program**, loaded at `$0800` in a task of its own;
* **a bank program**, if its folder has a file named `bank`: loaded into a RAM bank, and it may run in its caller's own task
  ([bank programs](../03-base/kernel.md#bank-programs)).

`ls`, `cat` and `put` are RAM programs in assembly, built on the tools' library, `toollib`, which has the flags, the errors, the
buffered output and the reading of folders ([the tools' library](assembly.md#the-tools-library)).  `cat` is nearly all
library:

```
main:
            jsr         tl_start                            ; Its arguments
            LDR         tl_ivec, copy
            jsr         tl_eachin                           ; Each file opened, and copy called
            jmp         tl_end

copy:
            jsr         tl_getc
            bcs         :+                                  ; (Its end)
            jsr         tl_putc
            bra         copy
:
            rts
```

A program from a card needs nothing more: put one on it ([the PC tools](../08-emulator.md#the-pc-tools)) and
`/sd/0/NAME` runs it.  HydraOS's own programs and yours can run on each other's systems, as long as they use the kernel's
calls and find the files they open.

---

## Programs in C

`wc`, which counts lines, words and characters, is in C.  Its folder has a `.c` file, so the build compiles it (with cc65)
and links it with the base's C library, `base/sdk/c`; nothing else about it differs.  Here's its `main`, and what it says:

```
int main (int argc, char* argv[])
{
    int i, failed = 0;
    FILE* f;

    if (argc < 2) {
        return count (stdin, "");
    }
    for (i = 1; i < argc; ++i) {
        f = fopen (argv[i], "r");
        if (f == 0) {
            fprintf (stderr, "wc: %s: %s\n", argv[i], _stroserror (_oserror));
            failed = 1;
            continue;
        }
        failed |= count (f, argv[i]);
        fclose (f);
    }
    return failed;
}
```

```
$ wc /rom/readme /rom/nothing
      1      14      77 /rom/readme
wc: /rom/nothing: not found
```

The library gives a program its arguments and exit code, files and stdio, directories, `malloc`, the environment, the time,
`signal`, and by `hydra.h` the kernel's calls: tasks, the namespace, semaphores, shared segments, RAM banks, and [bank
programs](../03-base/kernel.md#bank-programs) of its own.  [Programs in C](c.md) has it all; what's HydraOS's there, and not
here, is sound, the Vera X, the windows, `conio.h`, `system`, and the Hydra's numbers.

C costs room: `wc` is 7K, where `cat` is 2K, most of it `printf` and the files.

A system can add to the library, or replace any of it, with modules and headers of its own, as HydraOS does.  Its build
asks for a C target with its folders, and builds its programs with that one's `program` ([the library](../../base/sdk/c/README.md#the-library)):

```
  const C = base.cTarget({ root: __dirname, gen: path.join(BASE, 'obj', 'gen'), out: at('obj', 'sdk', 'c'),
    include: [at('sdk', 'include')], lib: [at('sdk', 'lib')] });
```

A system can also have one copy of the library in its paged ROM, for all its C programs, as HydraOS does ([which C
library](c.md#which-c-library)).  It gives `cTarget` a list of what goes in (`def`: HydraOS's is `hydra-os/sdk/c/clib.def`),
and puts the module it gets from `C.rom ()` in its ROM; `base/tools/romlib.js` says how.  It's worth a bank of ROM once
there are several C programs.

---

## Building it

`build.js` is a script of 56 lines on the base's own, `base/build.js`, which gives a system these:

| Function | What it does |
| :------- | :----------- |
| `buildBoth(opts)` | Builds the base: the kernel for each serial chip and board, its modules.  OUT: `modules` (each one's image) and the rest |
| `readManifest(file)` | Reads a `rom.txt`: `init`, and `modules` in their order |
| `buildModule(dir, objdir, defines)` | A module from `dir/*.s`, with the base's includes (`sdk/asm`, `include`, `obj/gen`, `lib`) |
| `pack(modules, names, where, outdir)` | Puts the small modules together, several to a bank, each linked again at its place |
| `program(dir, objdir)` | A program that's a file, in assembly (a RAM program or a bank program) or in C |
| `cTarget(places)` | A C target of the system's own, on the base's: its headers, its additions to the library |
| `hwtest()` | The hardware test, for the ROM's bank 1 |

and `base/tools/romimg.js`'s `build` makes the ROM image from the modules and, if it's given files, a ROM disk of them.
So tinyos's build is those in a row:

```
  const { init, modules: names } = base.readManifest(at('rom.txt')), modules = Object.assign({}, made.modules);
  for (const n of Object.keys(OWN)) modules[n] = base.buildModule(OWN[n], at('obj'), []);
  base.pack(modules, names, ...);
  const files = PROGRAMS.map(n => ({ path: '/bin/' + n, ..., data: base.program(at('programs', n), at('obj')) }));
  const rom = romimg.build({ modules: ..., init, hwtest: base.hwtest(), romfs: files });
```

A single program, in a folder anywhere, is `node build.js prog DIR` in `base/` (or in `hydra-os/`, for one that uses
HydraOS's libraries too): it makes `DIR/NAME.hyx`, `NAME` the folder's.

**On the board**, `base/bin`'s BIOS ROM image for your board and serial chip goes in the BIOS ROM's socket, as for any
system, and `tinyos/bin/prom0.bin` in the first paged ROM socket (U31).  Its console is the serial port, at 9600 baud.

---

## Running and testing it

`run.js` is the base's emulator with this system's ROM and prompt, and takes all its options ([the
emulator](../08-emulator.md)): `node run.js -i`, or without a terminal:

```
$ node run.js --input '\pls /dev\r\pcat /rom/readme\r'
```

`\p` waits for the prompt, which the emulator has to be told, since each system has its own: `run.main(argv, { prompts:
['$ '] })`.

`test.js` has one test: the system booted with a card in it, lines typed at its prompt, and what each should say.  A
test is an object: its `image()` (the ROM), its `machine` (cards, input, `prompts`), what to `expect` in the output, and
how many `cycles` it may take; `base/sim/test.js` runs them, on either board (`node test.js --board both`):

```
  const runner = require(path.join(BASE, 'sim', 'test.js'));
  runner.setup({ tests, base: false });                       // (base: false: not the base's own tests too)
  runner.main(process.argv.slice(2));
```

The base's own build and tests make and run tinyos too, so it can't fall behind the base.

---

## A system of your own from it

1. Copy `base/samples/tinyos` to where you want it, and change one line of `build.js`, `BASE`: where the base is from
   there.  `node build.js && node test.js` should pass as before.
2. Make it yours: a name in place of `tinyos` in the banner, the prompt (in `init.s`, `run.js` and `test.js`), and your
   programs' names in `PROGRAMS`.
3. A driver or a library of your own is a folder with its source, a line in `OWN`, one in `rom.txt`, and a row in init's
   `ns` for where its files go.  Take a letter the ROM's other drivers don't have ([every device
   letter](../03-base/files.md#every-device-letter)).

When it outgrows this, `hydra-os/build.js`, `sim/run.js` and `sim/test.js` are how a large system does the same: a tree of
modules and programs found by their folders, a ROM disk with a list of its own, ROMs of several chips, a card's image.

---

## What else the base has

* **The kernel's devices** (`kdev`): the modules, `null` and the kernel's messages, the tasks, pipes, the environment,
  shared segments' names, the clock, raw RAM ([the kernel's devices](../04-drivers/kdev.md)).
* **The console** (`ser`): `#c/cons` (a line at a time, cooked; or raw with `#c/consctl`'s `rawon`), `#c/ser` and
  `#c/serctl` (the serial port raw, its rate).  HydraOS's console (`cons`) serves the same files and more, on the same
  serial layer (`base/lib/serial.inc`): write your own on it, or keep `ser` ([the serial console](../04-drivers/serial.md)).
* **The disks** (`storage`): SD cards, RAM disks and a ROM disk, and HydraFS, the file system on them: `#S`, `#d` and `#f`
  ([storage](../04-drivers/storage.md)).  The base builds it but its own ROM leaves it out; a system has it by naming it
  in its `rom.txt`, as tinyos does.  On the PC, `base/tools/hydrafs.js` makes a card's image and puts files in it, and
  `sdwrite.js` writes one to a card ([the PC tools](../08-emulator.md#the-pc-tools)).
* **The monitor** (`wozmon`): the base's own init, to poke at the machine while you bring your system up ([the
  monitor](../03-base/monitor.md)).  It's a program: name it in your `rom.txt`, and your shell can run it.
* **The emulator**: the board, cycle by cycle, with a monitor of its own, the system calls traced by name, breaks on a
  module's labels ([the emulator](../08-emulator.md)).
