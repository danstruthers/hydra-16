# The kernel's devices

**kdev** (`base/modules/kdev/kdev.s`) serves the kernel's own devices: the root of the file tree, `null` and the
kernel's messages, the clock, the paged ROM's modules, the tasks (`/proc`), pipes, the environment, shared segments'
names, and raw RAM.  It's a boot driver like any other (task E), not the kernel: the
kernel keeps the tables, and kdev turns them into files.  HydraOS's kdev (`hydra-os/modules/kdev`: the base's source,
with its own added) also serves [GPIO and I2C](gpio.md) and [the files whose questions programs
answer](#files-whose-questions-a-program-answers), and reads [the Vera X's keyboard and
mouse](video.md#the-keyboard-and-the-mouse), so that those take no tasks of their own.  [Files, servers and
namespaces](../03-base/files.md#the-kernels-own-devices) lists its devices; this page is how to use them.

## Contents

1. [The root](#the-root)
2. [null, zero and the kernel's messages](#null-zero-and-the-kernels-messages)
3. [The clock](#the-clock)
4. [The modules](#the-modules)
5. [/proc: the tasks](#proc-the-tasks)
6. [Pipes](#pipes)
7. [The environment](#the-environment)
8. [Shared segments by name](#shared-segments-by-name)
9. [Files whose questions a program answers](#files-whose-questions-a-program-answers)
10. [Raw RAM](#raw-ram)

---

## The root

`#/` is the root, bound at `/`: an empty directory for each mount point the default namespace uses, so `ls /` and
`ls /dev` show them even before anything's mounted there.  `/` holds `bin`, `dev`, `env`, `lib`, `mnt`, `pc`, `proc`,
`ram`, `rom`, `sd`, `sram` and `tmp`; `/dev` holds `ask`, `gpio`, `i2c`, `mod`, `sd`, `seg`, `spi` and `vid`.

That list is HydraOS's (`hydra-os/modules/kdev/kdevroot.inc`).  The base's own has only the places its devices go: `bin`,
`dev`, `env`, `proc`, `ram`, `rom` and `sd`, and in `dev`, `mod` and `seg`.  A system that wants others has a `kdev.s` of
its own, a few lines: `KDEV_ROOT = 1`, then the base's file included, which includes the system's `kdevroot.inc` for the
list.

---

## null, zero and the kernel's messages

`#n`, bound at `/dev`:

* **`/dev/null`** reads as nothing and takes every write: `ls >/dev/null`.
* **`/dev/zero`** reads as zeros.
* **`/dev/kmesg`** is the kernel's messages: everything it printed on the bring-up console, the boot and POST
  included, its last 4K ([the boot](../03-base/boot.md#after-the-boot-the-kernels-messages)).  A write adds to them:
  `echo card swapped >/dev/kmesg`.

```
0:/> cat /dev/kmesg | head -4

Hydra-16: kernel ABI 2
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000 20:0/00/0000
```

---

## The clock

`#t`, bound at `/dev`:

* **`/dev/ticks`**: the tick count (200 a second), in decimal.
* **`/dev/time`**: the date and time as text.  Write one to set the clock, and the time chip with it:
  `echo 2026-10-11 09:30:00 >/dev/time`.  `date` reads it, and `date 2026-10-11 09:30` writes it.
* **`/dev/rtc`**: the time chip: `running`, `stopped` (it's there, but wasn't keeping time as kdev started, and the clock
  hasn't been set since) or `none`.

The time chip is an **MCP7940N** on the I2C bus at `$6F`, with its own crystal and a CR2032 cell
([the devices](../02-hardware/devices.md#the-clock-chip)).  kdev reads it as it starts, through the kernel's `RTC`
call (its registers `$00-$07`, in BCD; the chip says whether its clock kept running), and writes it when the time is
set, with the bits that start its oscillator and its battery.  The chip has a year of two digits, 2000-2099.  `RTC` is
kdev's to call: the chip shares its bus with `/dev/i2c`, so any other task's call gets `E_BUSY`.  `date trim` corrects
the chip's rate, through `/dev/i2c/6f` ([the tools](../07-tools.md)).  Its 64 bytes of battery-backed RAM are on the I2C bus
with it (`/dev/i2c/6f`, its registers `$20-$5F`: [I2C](gpio.md#the-i2c-bus-devi2c)).

```
0:/> cat /dev/ticks
1115
0:/> cat /dev/time
2000-01-01 00:00:10
```

With no time chip (a 1.8D board), or one never set, the clock starts at 2000-01-01 each boot.

---

## The modules

`#m`, bound at `/dev/mod`: a file for each module of the paged ROM, its image (a module's header first, which `SPAWN`
reads).  `#m/bin` lists the programs alone, and is bound into `/bin`, so `rc` runs the ROM's `rc`.

```
0:/> ls /dev/mod | head -6
asm
basic
bin/
clib
cons
forth
```

`mods` lists the modules with their banks and types.

---

## /proc: the tasks

`#p`, mounted at `/proc`: a directory for each task in use, by its number.

```
0:/> ls /proc/1
args    ctl     cwd     env     fd      mem     note    ns      ram     regs
status
```

`status` is the task's name, state, parent (`-`: none), CPU time in ticks, and note group.  The other files:

| File | What it is |
| :--- | :--------- |
| `args` | Its arguments |
| `cwd` | Its current directory |
| `fd` | Its current directory, then its open files, a line each: `0 rw #c 291 #c/cons` (the fd, its mode, the device, its offset, its name) |
| `ns` | Its namespace, as the `bind` and `mount` lines that would make it |
| `env` | Its environment |
| `regs` | Its saved registers (a stopped or waiting task's) |
| `mem` | Its 64K as it sees them: read and write it as a file, the offset the address |
| `ram` | Its own banks: bank b's byte o at `b * $2000 + o` |
| `note` | Write a note's name or number to send it: `echo interrupt >/proc/5/note` |
| `ctl` | Commands ([below](#ctl)) |

```
0:/> cat /proc/1/ns | head -4
bind '#/' /
bind '#/dev' /dev
bind -a '#n' /dev
bind -a '#t' /dev
```

### ctl

| Command | What it does |
| :------ | :----------- |
| `kill` | Sends the kill note: the task ends |
| `interrupt` | Sends the interrupt note (Ctrl-C's) |
| `note N` | Sends note N |
| `stop`, `start` | Stops the task where it is, or starts it again (`ps` shows `stopped`) |
| `step` | Runs one instruction of a stopped task |
| `next` | The same, but a `JSR`'s subroutine runs whole |
| `break`, `nobreak` | A `BRK` stops the task (a debugger's breakpoint), or is the program's own again |

`ps`, `top`, `kill`, `slay` and `db` are built on these files.  A task's memory, registers and notes are anyone's but
the kernel's and a driver's: their tasks are the system's.

---

## Pipes

`#|`: opening its `pipe` file makes a new pipe; the `PIPE` call makes both ends at once (`.A` the read end, `.X` the
write end).  A pipe holds 512 bytes; a reader waits for bytes, a writer for room, and the reader sees the end of the
file when every write end is closed.  `FSTAT` gives the bytes waiting in it as its length, from either end.  Eight
pipes can be open at once.  rc's `|` uses them.

---

## The environment

`#e`, mounted at `/env`: **the asking task's environment**, a file for each variable.  Every task has its own (a copy
of its parent's, made as it starts), so a variable a program sets is its own and its children's, not its parent's.

```
0:/> rc
% greeting=hello
% cat /env/greeting
hello% echo $greeting
hello
% ls /env
console   greeting  home      path      prog      prompt    task      window
```

rc keeps its variables here (a list's words each followed by a zero byte, which is why `cat` showed no new line), and
its functions as `fn#NAME`.  `/proc/N/env` is any task's.  Note that at HyForth's prompt each rc line runs in an `rc` of
its own, so a variable set there ends with the line: start `rc` for a session that keeps them.

---

## Shared segments by name

`#s`, bound at `/dev/seg`: names for shared segments, so tasks that didn't start each other can find one.

* `echo name scores 3 >/dev/seg/ctl` names segment 3 `scores`.  The name holds a reference of its own, so the segment
  stays while it's named.
* `cat /dev/seg/scores` gives its number and banks (`3 2`: segment 3, of 2 banks); a task then attaches to it
  (`SEG_ATTACH`).
* `echo free scores >/dev/seg/ctl` lets the name go.

`free` shows the shared RAM: what the segments have, what's free.

---

## Files whose questions a program answers

`#q`, bound at `/dev/ask` (HydraOS's: `hydra-os/modules/kdev/ask.inc`).  Only a driver can serve files, but any program can
answer the questions written to a file here.

**The reader's side** is a file like any other, `/dev/ask/NAME`:

1. Open it to read and write, and write the question, in as many pieces as you like.
2. Go back to the start (`SEEK`), and read the answer to its end.  The first read asks the question, and waits for the answer.
3. Write again for another question, or close it.

Reading without writing asks the empty question, so `cat /dev/ask/NAME` works.

**The program's side** is `/dev/ask/new`:

1. Open it to read and write, and write the file's name: 1 to 15 characters.  The file is there till this is closed, or the
   program ends.
2. Read a question, to its end.  With none yet, the read waits; `FD_WAIT` and `READ_NOW` work as they do for a pipe.
3. Write the answer.  The next read says that was all of it, and gives the next question.

In hylang all that is `(answer name f)` ([hylang](../06-languages/hylang.md#conversations-with-a-pages-reader)).

| | |
| :-- | :-- |
| A question or an answer | 8,192 bytes at most (then `E_TOOBIG`) |
| Names at once | 8 (`E_NOMEM`); one that's there already is `E_EXIST` |
| Readers at once | 8, each with a RAM bank of kdev's (`E_BUSY`) |
| The program ends | Its file goes, and a reader waiting has `E_PIPE`.  An answer that was finished can still be read |
| A reader goes | Its question with it; what the program writes for it is dropped |

Readers are answered in the order they asked.  An answer is kept whole, so a slow reader holds up neither the program nor the
other readers.

---

## Raw RAM

`#r`, for init alone (it isn't in the default namespace): `task` is every task's RAM (task t's at `t * $8000`, 512K),
and `shared` the shared banks (shared bank ID i's at `i * $2000`, 2M), read only.  It's the system's raw view, for
init's own use.
