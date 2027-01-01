# Files, servers and namespaces

On the Hydra, as in Plan 9, **everything is a file**: a disk's files, the console, the serial port, the sound chip,
another task's memory, a pipe, the environment.  A program uses them all with the same few calls (`OPEN`, `READ`,
`WRITE`, `CLOSE`), and controls a device by writing text commands to its `ctl` file.  This page is the model: what a
file is to the kernel, who serves it, how names find it, and the kernel's own devices.  The code is
`base/kernel/file.s`, `ns.s` and `env.s`, and `base/modules/kdev`.

## Contents

1. [Fds and channels](#fds-and-channels)
2. [Servers and requests](#servers-and-requests)
3. [Waiting](#waiting)
4. [Names](#names)
5. [Namespaces](#namespaces): binds, mounts and unions
6. [The environment](#the-environment)
7. [The kernel's own devices](#the-kernels-own-devices): kdev
8. [Every device letter](#every-device-letter)

---

## Fds and channels

A task has **16 fds**: 0 is its standard input, 1 its standard output, 2 its standard error.  Each fd names a
**channel**, an open file in the kernel task's table (48 of them): its server, the server's handle for the file (its
**fid**), the mode it was opened with, and its **offset**.

* `DUP`, `DUP2`, and a child's inheritance give another fd for the same channel, so they share the offset (as Unix's
  do).
* A child gets its parent's fds 0, 1 and 2, or with `SPAWN_FDMAP` whichever the parent chooses.
* `CLOSE` closes an fd; the channel closes when no fd names it, and is free for another only once its server has
  answered the last request (`R_CLUNK`: the fid forgotten).

| Call | What it does |
| :--- | :----------- |
| `OPEN` | `r0` a path, `.A` a mode (`O_READ`, `O_WRITE`, `O_RDWR`, with `O_TRUNC`, `O_NONBLOCK`, `O_COMPRESS`): `.A` an fd |
| `CREATE` | A file made (or emptied) and opened; `.X` = `DM_DIR` makes a directory, `DM_COMPRESS` a compressed file |
| `COMPRESS` | An open fd's bytes a compressed stream from here on, packed as they're written, unpacked as they're read; or no longer |
| `READ`, `WRITE` | `.A` an fd, `r0` a buffer, `r1` a count: `.A/.X` the count done.  `READ` gives 0 at the end of the file |
| `READ_NOW` | `READ`, but it doesn't wait, however the file was opened: `E_AGAIN` when there's nothing to read yet |
| `SEEK` | An fd's offset (`r0/r1`: 32 bits), from the start, the offset, or the end; not in a compressed stream or a union directory (`E_INVAL`) |
| `CLOSE`, `DUP`, `DUP2` | As Unix's |
| `STAT`, `FSTAT` | A file's **stat record**: 64 bytes (`SR_*`): its name, qid, mode, length, time, device |
| `WSTAT`, `FWSTAT` | Change a file from a stat record: rename it, change its mode or length (fields left all `$FF` stay).  A new name that a file has already is `E_EXIST`, unless the record's `SR_QTYPE` is `WSTAT_REPLACE`: then this file takes that one's place (two files, not directories, the old one not open) |
| `REMOVE` | A file, or an empty directory |
| `PIPE` | Two fds, a pipe's ends: `.A` to read, `.X` to write (512 bytes held between them; `FSTAT`'s length, for either: how many are waiting) |
| `FD2PATH` | The name an fd was opened by, whole and clean |
| `FD_WAIT` | Wait for whichever of several files is ready first, a time, or a note ([below](#waiting-for-several-files)) |
| `CHDIR`, `GETCWD` | The current directory |

**A directory reads as stat records**, one after another (`SR_SIZE` each): there's no text to take apart.  `ls` reads
a directory and prints each record.

**Compression** ([the design](../design/plans/COMPRESS.md)) is a bit on an open file.  A **compressed file**, on a HydraFS disk, is
unpacked and packed by the kernel 4K at a time, so programs use it as any other.  `O_COMPRESS` (or `DM_COMPRESS`) makes one, of
a file created or emptied; on anything that isn't a disk's file it's a **stream**, packed as it's written.  To write a plain file with
something in it, `O_COMPRESS` without `O_TRUNC` is `E_INVAL`.  Up to 4K of a compressed file is kept back till the `CLOSE`, or a `WRITE` of 0 bytes, which
writes it, and says an error of an earlier `WRITE` that's then done with.

`PUTC`, `PUTS` and `GETC` are a byte or a string written to fd 1, and a byte read from fd 0.  A task with no fds (the
kernel, a driver) gets the bring-up console instead: the serial port, polled.

---

## Servers and requests

Every file is served by a **server**: a task that has registered a **device letter** (`SRV_REGISTER`) and answers
requests for it.  A **driver** is a server that's a module of the paged ROM, started in a task of its own.

When a program calls `OPEN`, `READ` or any file call, the kernel:

1. fills a **request block** (`RQ_*`, 32 bytes) in the program's own OS area: the request (`R_OPEN`, `R_READ`,
   `R_WRITE`, `R_STAT`, `R_CLUNK` ...), the fid, the mode, the offset, the count, the buffer's address, the client's
   task and note group;
2. **SCALLs** the server: the server's serve entry runs in the server's own task, while the client waits in its call;
3. the server takes the request into its `TASK_INBOX` (`SRV_TAKE`), moves the data between its memory and the
   client's buffer with `CLIENT_READ` and `CLIENT_WRITE` (kcopy: each side as its own task sees it), and answers
   (`SRV_REPLY`): C and `.A`, the count done, a new fid.

`READ` and `WRITE` ask for 512 bytes (`IO_UNIT`) at most a request.  A `READ` goes on until its count is done, the
file ends, or a request comes back short; a `WRITE` until its count is done.

**srvlib** (`base/sdk/asm/srvlib.inc` and `srvlib.s`) does nearly all of a server's work: it keeps the fids, makes stat
records, walks a tree of files described as a table, makes text files' contents on each read, and parses commands
written to `ctl` files.  A server is mostly that table and a routine for each file ([servers and
drivers](../09-programming/servers.md)).

**Control is text.**  A device is set by writing a command to its `ctl` file, its words after it (`echo b115200
>/dev/serctl`), and read back as text (`cat /dev/serctl`).  A bad command is `E_INVAL` and changes nothing.

---

## Waiting

**A server never waits.**  If it can't answer yet (a pipe is empty, a console has no line), it answers `E_AGAIN`, and
the kernel has the client wait:

* each server has an **event count**, a byte in its zero page (`TASK_EVENT`);
* the client waits (`EVENT` state, using no CPU) until the server's event count changes from what it was when the
  server took the request, or a `WAKE`; then the kernel sends the request again;
* the server adds 1 to its event count whenever something its clients may be waiting for happens: a byte came in,
  there's room to send.  Its interrupt entry can do this in a single instruction (`inc TASK_EVENT`).

**A note ends a client's wait**: the server gets `R_FLUSH`, and the client's call returns `E_INTR`.  An fd opened
with `O_NONBLOCK` gets `E_AGAIN` instead of waiting.

So a server stays simple (one request at a time, never blocked), a slow device never holds up the system, and Ctrl-C
always works.

### Waiting for several files

A read waits for one file.  **`FD_WAIT`** waits for whichever of several is ready first, or a time, or a note: a key or
the next tick of a clock, a pipe or the mouse.  It's given a list: how many files, then for each its fd and a **count**,
the event count of the file's server as the program last knew it.  `.A/.X` is the most ticks to wait: 0 only looks,
`$FFFF` sets no limit.

| It gives | When |
| :------- | :--- |
| `.A` = 1 | One of the counts isn't its server's any more: something has happened there.  The list has the new counts |
| `.A` = 0 | The time came |
| `E_INTR` | A note came |

Use it in this order, and nothing is missed:

1. **Look** (0 ticks), once, for the counts.
2. **Read** each file with `READ_NOW` till it answers `E_AGAIN`.
3. **Wait.**  What came since the last look or wait, during step 2 too, ends the wait at once.  Then step 2 again.

```
            LDR         r0, list
            lda         #0
            tax
            jsr         FD_WAIT                             ; 1. The counts
@read:      ...                                             ; 2. The keys, the mouse: READ_NOW till E_AGAIN
            LDR         r0, list
            lda         #<(10 * TICK_HZ)                    ; 3. Ten seconds at most
            ldx         #>(10 * TICK_HZ)
            jsr         FD_WAIT
            bcs         note                                ; (E_INTR)
            cmp         #0
            bne         @read
            ...                                             ; (The ten seconds are over)

list:       .byte       2, 0, 0, 0, 0                       ; Two files: an fd and a count each (the fds put in as
                                                            ;   they're opened)
```

* **1 means "look again"**, not "there's something for you".  A server counts what happens for all its clients, so it may
  be for another program, or another file of the same server.  The read says: `E_AGAIN`, and it's step 3 again.
* **16 files at most, of 4 servers at most** (`E_INVAL`).  With no files at all it waits for the time, or a note.
* **A file whose server has ended** is always ready: the read gives `E_NODEV`.
* **`READ_NOW` rather than `O_NONBLOCK`**: a pipe has no mode to open it with, and the mode belongs to the channel, so a
  child that shares the fd would find its own reads no longer wait.  With `READ_NOW` only this read doesn't.
* **An ordinary file is always ready.**  One of `/pc`'s isn't: `READ_NOW` asks the PC for it and answers `E_AGAIN` till
  what was asked for has come.  Ask again for the same bytes, or the PC is asked afresh.
* C has both, `hy_fd_wait` and `hy_read_now`, and [`event.h`](../09-programming/c.md#events) on them; `sdk/asm/samples/either` is a
  whole program in assembly.
* It takes 450 cycles (63 µs) to look at one file and about 180 more for each other, and no CPU while it waits.

---

## Names

A name is made **whole and clean** before it's looked up: a relative name is put after the current directory, then
`.`, `..` and empty elements are taken out.  `cd /sd/0/src; cat ../readme` reads `/sd/0/readme`.  The name is **127
characters at most** (`PATH_MAX`), both as it's put together (the current directory, a `/` and the relative name) and
as the device sees it; a longer one is `E_NAMETOOLONG`.

A name that starts with **`#`** is a device's own: `#c/cons` is the console server's `cons`, found in no namespace.
What follows the letter, up to the `/`, is its **spec**, which picks one of the device's trees: `#c2/cons` is the
console's window 2, `#f` with spec `x` the ROM disk's file system.

Any other name is found in the task's **namespace**.

---

## Namespaces

A namespace is a table of **mount entries** (`ns.s`): each says that a device's tree (a letter, a spec and a path in
it) appears at a name, a **mount point**.  Several entries at one mount point make a **union**, in order.  A mount point
is 63 characters at most, and so is the path bound there (`MOUNT_MAX`); a name found through them can have all 127.

**Looking a name up:** its mount point is the longest one it starts with, in whole elements.  The union's members are
its **candidates**, each with the rest of the name: `OPEN`, `STAT` and `REMOVE` try them in turn until one has the name.
`CREATE` goes to the member marked for creating (`MCREATE`), or the first.

A **directory at a union** reads as every member's records, one member after another: `ls /bin` lists the programs from
every place bound there.  A member that isn't a directory (a card with a file called `bin`) is passed over.

| Call | What it does |
| :--- | :----------- |
| `BIND` | `r0` new at `r1` old: `MREPL` in place of what's there, `MBEFORE` or `MAFTER` in its union; `\| MCREATE` to take creates; `\| MCOMPRESS`: a name there opened as if with `O_COMPRESS` |
| `MOUNT` | A device's tree (`.X` its letter, `r0` its spec) at old, with the same flags |
| `UNMOUNT` | All of old, or its member new |
| `NSINFO` | One entry of a task's namespace (`/proc/N/ns` reads them as `bind` and `mount` lines) |

A bind is resolved when it's made, as in Plan 9: `bind /rom/bin /bin` binds whatever `/rom/bin` is at that moment.

**Who shares a namespace:** a child shares its parent's until either changes it, which gives the changer a copy.
`SPAWN_NEWNS` gives a child an empty one.  So a shell can change its own view of the files (bind a directory over
`/bin`, mount a card) without changing anyone else's.

In the base, the monitor needs no namespace: it opens `#c/cons` by its device name.  HydraOS's init builds the
system's namespace from a file, `/rom/lib/namespace`, and so does each new shell ([rc](../05-rc.md#namespaces-from-the-shell)):

```
bind '#/' /
bind -a '#c' /dev           # cons consctl ser serctl
bind -a '#n' /dev           # null zero kmesg
bind '#d' /dev/sd
mount '#e' /env             # the environment
mount '#p' /proc
mount '#f' /sd              # the cards: /sd/0 ... /sd/f
mount '#f' /rom x           # the ROM disk
mount '#f' /sram s          # the shared RAM disk
mount -c '#f' /ram r/$task  # this shell's own area of the RAM disk
mount '#h' /db              # databases (start hybase)
bind -c /ram/bin /bin
bind -a /sram/bin /bin
bind -a /sd/0/bin /bin      # (added only if the card has one)
bind -a /rom/bin /bin       # programs on the ROM disk
bind -a '#m/bin' /bin       # the ROM's program modules
...
```

A card's `/lib/namespace` is run after it.  2,048 bytes of each are read, no more (`nslib.s`).

---

## The environment
*`env.s`*

Each task has its own **environment**: 8K of variables, each a name and a value of any bytes, kept in a RAM bank of
the kernel task's.  `SPAWN` gives a child a copy of its parent's (`SPAWN_NOENV`: an empty one).

| Call | What it does |
| :--- | :----------- |
| `ENV_GET` | A variable's value, or part of it, into a buffer |
| `ENV_PUT` | Set a variable, or part of its value |
| `ENV_DEL` | Remove one |
| `ENV_NAME` | The variables' names, one at a time |

Each takes a task's number (`$FF`: this task's), so a program can read another's.  kdev serves the caller's environment
as files, `#e`, mounted at **`/env`** (Plan 9's): `cat /env/home`, `echo hi >/env/greeting`.  rc keeps its variables
there (a list's words each ending with a zero byte) and its functions as `fn#NAME`; C's `getenv`, HyForth's `getenv`
and hylang's `$name` read them.  With no good RAM module, there are no environments.

---

## The kernel's own devices

The kernel's devices are served by **kdev**, a boot driver like any other (task E), not by the
kernel task: the kernel keeps only tables.

| Letter | Bound at | Files |
| :----- | :------- | :---- |
| `#/` | `/` | The root: an empty directory for each mount point the default namespace uses but `/grid` (`bin`, `dev`, `env`, `lib`, `mnt`, `pc`, `proc`, `ram`, `rom`, `sd`, `sram`, `tmp`; and in `dev`: `ask`, `gpio`, `i2c`, `mod`, `sd`, `seg`, `spi`, `vid`), so `ls /` shows them: HydraOS's list, and another system may have [another](../04-drivers/kdev.md#the-root) |
| `#n` | `/dev` | `null` (reads as nothing, takes every write), `zero` (reads as zeros), `kmesg` (the kernel's messages: [the boot](boot.md#after-the-boot-the-kernels-messages)) |
| `#t` | `/dev` | `ticks` (the tick count, in decimal), `time` (the date and time, as text: write one to set the clock, and the time chip with it), `rtc` (the time chip: `running`, `stopped` or `none`) |
| `#m` | `/dev/mod`, and `#m/bin` at `/bin` | A file for each module of the paged ROM, its image (`SPAWN` reads its header); `bin`, the programs alone |
| `#p` | `/proc` | A directory for each task ([below](#proc)) |
| `#\|` | | Pipes: opening `pipe` makes one; `PIPE` makes both ends.  512 bytes each, 8 at once |
| `#e` | `/env` | The asking task's environment, a file a variable |
| `#s` | `/dev/seg` | Shared segments by name: `ctl` (`name NAME N`, `free NAME`), and a file each name, read as its segment's number and banks |
| `#r` | (init's alone) | Raw RAM, read only: `task` (every task's RAM, task t's at `t * $8000`) and `shared` (the shared banks) |

### /proc

`/proc/N` is task N, as files:

| File | What it is |
| :--- | :--------- |
| `status` | Its name, state, parent, CPU time in ticks, and note group |
| `args` | Its arguments |
| `cwd` | Its current directory |
| `env` | Its environment |
| `fd` | Its open files |
| `ns` | Its namespace, as `bind` and `mount` lines |
| `regs` | Its saved registers |
| `mem` | Its 64K as it sees it, read and written as a file (any task's but the kernel's and a driver's) |
| `ram` | Its banks: bank b's byte o at `b * $2000 + o` |
| `note` | Write a note's name or number to send it |
| `ctl` | Commands: `kill`, `interrupt`, `note N`, `stop`, `start`, `step`, `next`, `break`, `nobreak` |

`ps` and `top` read `status`; `kill` and `slay` write `ctl`; `db`, the debugger, uses `mem`, `regs` and `ctl`.  A
task's memory is reachable **only** this way: the kernel's `TASKMEM` serves only kdev.

---

## Every device letter

The base's devices are kdev's and the console's.  HydraOS adds the rest ([chapter 4](../04-drivers/README.md)):

| Letter | Device | Server | Bound at |
| :----- | :----- | :----- | :------- |
| `#/` | The root | kdev | `/` |
| `#c` | The serial port's console (`#cN`: window N) | `ser` (base), `cons` (HydraOS) | `/dev` |
| `#k` | The Vera X's console, its screen and keyboard (`#kN`: window N) | `cons` (HydraOS) | `/dev`, for a shell on the screen |
| `#P` | A folder on the PC; with the spec `grid`, [other hosts' files](../10-grid.md#grid-the-grid-as-files) | `cons` | `/pc`, `/grid` |
| `#n`, `#t` | null, zero, kmesg; ticks, time, rtc | kdev | `/dev` |
| `#m` | The paged ROM's modules | kdev | `/dev/mod`, `/bin` |
| `#p` | The tasks | kdev | `/proc` |
| `#\|` | Pipes | kdev | |
| `#e` | The environment | kdev | `/env` |
| `#s` | Shared segments' names | kdev | `/dev/seg` |
| `#r` | Raw RAM | kdev | (init's) |
| `#d` | The disks | `storage` | `/dev/sd` |
| `#f` | HydraFS, a disk's file system | `storage` | `/sd`, `/rom`, `/ram`, `/sram` |
| `#S` | The SPI devices | `storage` | `/dev/spi` |
| `#g`, `#i` | GPIO, I2C | `kdev` (HydraOS's) | `/dev/gpio`, `/dev/i2c` |
| `#q` | Files whose questions a program answers | `kdev` (HydraOS's) | `/dev/ask` |
| `#a` | Sound | `snd` | `/dev` |
| `#v` | The Vera X | `vid` | `/dev/vid` |
| `#h` | HyBase's databases | `hybase` (not at boot: `start hybase`) | (`/db`, by you) |
