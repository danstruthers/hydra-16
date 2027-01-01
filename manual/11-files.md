# Chapter 11. Files and Namespaces

Everything the Hydra keeps, it keeps in **files**: programs, songs, your notes, its settings. Even its devices look
like files. This chapter shows how the files are arranged, where they live, and how HydraOS builds the "tree" of
names that you see, which it calls a **namespace**.

> **IN THIS CHAPTER:** You'll learn paths, the disks, how devices appear as files, and how each task gets a tree of
> names of its own: binding, unions, and a namespace that you arrange yourself. **You need:** Chapter 8, and a little
> rc (sections 10.1 to 10.6).

## 11.1 Files and directories

A **file** is a named collection of bytes, such as a program, a picture or a story. A **directory** is a file that
holds other files. It's like a folder on a PC. Directories can hold directories, which hold more files and
directories, and so on, making a **tree**. The directory at the top, which holds everything, is the **root**, and is
written `/`.

A file's **path** is the list of directories you go through to reach it from the root, with a `/` between each
name. `/rom/lib/forth/startup.fs` is the file `startup.fs`, in the directory `forth`, in `lib`, in `rom`, in the
root.

A name can be up to 31 characters long, and can use any character but `/`. Capital letters count, so `Notes` and
`notes` are two different names.

**Where you are.** Every task has a **current directory**, which is the directory it's "in". `pwd` shows it, and
`cd` changes it. HyForth's prompt shows it too:

```session
0:/> cd /rom/lib/forth
/rom/lib/forth> pwd
/rom/lib/forth
```

A path that doesn't start with `/` starts from the current directory. And every directory has two special names.
`.` is the directory itself, and `..` is the directory it's in.

<!-- session
cd /rom/lib/forth
-->

```session
/rom/lib/forth> cd ..
/rom/lib> pwd
/rom/lib
/rom/lib> ls ../songs
scom.zsm
```

## 11.2 Looking at files

`ls` lists the files in a directory in alphabetical order, with a `/` after each directory. `ls -l` gives a **long** listing:

```session
0:/> ls -l /rom
d-r--r--r-- fx        0 2000-01-01 00:00 bin
d-r--r--r-- fx        0 2000-01-01 00:00 doc
d-r--r--r-- fx        0 2000-01-01 00:00 lib
--r--r--r-- fx     2977 2000-01-01 00:00 README
d-r--r--r-- fx        0 2000-01-01 00:00 songs
```

Each line has five parts:

| Part | Example | Means |
|---|---|---|
| The mode | `d-r--r--r--` | The first letter is `d` for a directory, `a` for an append-only file, whose writes always go on its end, or `-` for any other file. Then comes a `-`, or a `z` if it's compressed (section 16.8). Then come the letters for who may read (`r`), write (`w`) and run (`x`) the file. |
| The device | `fx` | Which driver keeps the file (`f` is HydraFS), and which disk (`x` is the ROM disk) |
| The length | `2977` | How many bytes it holds |
| The time | `2000-01-01 00:00` | When it was last changed. The ROM disk's files all have this one |
| The name | `README` | |

> **NOTE:** The mode's `r`, `w` and `x` come in three groups, for the file's owner, its group and everyone else, as
> on many other systems. HydraOS doesn't have separate users, so all three groups are the same.

To see what's in a file, `cat` it. `more` shows a long file a screenful at a time, and `xd` shows the bytes of a
file as hex. Chapter 13 has all the commands for files. For example, `cp` copies a file, `mv` moves or renames one,
`rm` removes one, and `mkdir` makes a directory.

```session
0:/> mkdir /ram/notes
0:/> cd /ram/notes
/ram/notes> echo remember the milk >list
/ram/notes> ls -l
--rw-rw-rw- fr       18 2026-10-12 09:41 list
```

## 11.3 The disks

The Hydra's files are kept on several **disks**. Here a disk means any place that keeps a file system, even if it
isn't round! Each disk is part of the tree:

| Path | Disk | What it is |
|---|---|---|
| `/rom` | `x` | The **ROM disk**, in the paged ROM. It holds HydraOS's programs, libraries and settings, and it can't be changed. |
| `/sd/0` ... `/sd/f` | `0` ... `f` | The **SD cards**, one for each SPI device that has a card. `/sd/0` is the card on SPI header J18. |
| `/sd/v` | `v` | The SD card in a Vera X |
| `/ram` | `r` | Your **RAM disk**: an area of RAM disk `r` that belongs to this shell alone |
| `/sram` | `s` | The **shared RAM disk**, which is the same for every task |
| `/pc` | | A folder on your PC, while the PC tool is running (section 11.9) |

`df` lists the disks, and how much space each one has free:

```session
0:/> df
disk  kind   size        free        label
0     sdhc   16380 KB    12668 KB    HYDRA-16
x     rom    591 KB      11 KB       ROM
r     ram    255 KB      252 KB      RAM
s     sram   511 KB      510 KB      SRAM
```

The **RAM disks** are made of memory, so they're very fast, but they're emptied each time the Hydra starts. Use them
for work in progress, and keep what matters on an SD card.

All of these disks arrange their files in the Hydra's own way, called **HydraFS**. To use a new SD card, make an
empty HydraFS on it with `mkfs` (Chapter 13). Chapter 16 tells you more about the disks and HydraFS.

## 11.4 Devices as files

On the Hydra, devices look like files too. The console, the sound chip, the SD cards' raw blocks, the clock and the
tasks each have a directory of files. You use the device by reading and writing them. For example, the file
`/dev/time` is the clock:

```session
0:/> cat /dev/time
2026-10-12 09:41:21
```

Every driver gives its files a **device name** that starts with `#`, such as `#c` for the console and `#f` for
HydraFS. Here are the Hydra's devices:

| Device | Driver | Its files | Usually at |
|---|---|---|---|
| `#/` | kdev | The root: an empty directory for each top-level name | `/` |
| `#c` | cons | The serial port's console: `cons`, `consctl`, `ser`, `serctl`, `wctl` ... | `/dev` |
| `#k` | cons | The Vera X's console: the same files, for its screen and keyboard | `/dev`, for a shell on the screen |
| `#n` | kdev | `null`, `zero` and `kmesg` | `/dev` |
| `#t` | kdev | `ticks`, `time` and `rtc`: the clock | `/dev` |
| `#a` | snd | The sound chips: `snd`, `sndctl`, `bell`, `psg`, `zsm` | `/dev` |
| `#g` | kdev | The I/O header J27's pins | `/dev/gpio` |
| `#i` | kdev | The I²C bus's devices | `/dev/i2c` |
| `#v` | vid | The Vera X's screen | `/dev/vid` |
| `#d` | storage | The disks' raw data, and their control files | `/dev/sd` |
| `#S` | storage | The SPI devices | `/dev/spi` |
| `#m` | kdev | The modules in the paged ROM | `/dev/mod` |
| `#s` | kdev | Shared memory segments, by name | `/dev/seg` |
| `#q` | kdev | Files that a program answers | `/dev/ask` |
| `#e` | kdev | The environment: a file for each variable | `/env` |
| `#p` | kdev | The tasks: a directory for each | `/proc` |
| `#f` | storage | HydraFS: the files on the disks | `/sd`, `/rom`, `/ram`, `/sram` |
| `#P` | cons | A folder on the PC; and, through the PC, the grid (Chapter 28) | `/pc`, `/grid` |
| `#|` | kdev | Pipes | |

Part Three describes each device's files.

## 11.5 Namespaces

So far the files look like one big tree. But the tree is really put together from pieces, and each task has its
own. The tree a task sees is its **namespace**. HydraOS builds namespaces the way the Plan 9 operating system does,
with two operations:

* **bind** puts one part of the tree at another place. `bind /rom/songs /mnt` makes `/mnt` show the files of
  `/rom/songs`.
* **mount** puts a device's files at a place in the tree. `mount '#f' /rom x` puts HydraFS's disk `x`, the ROM disk,
  at `/rom`.

```session
0:/> bind /rom/songs /mnt
0:/> ls /mnt
scom.zsm
0:/> unmount /mnt
0:/> ls /mnt
0:/>
```

`unmount` takes it away again.

Each task starts with a copy of the namespace of the task that started it. If it changes its namespace, only its own
copy changes. rc runs as a task of its own, so a `bind` typed in rc doesn't change HyForth's namespace:

```session
0:/> rc
% bind -a /rom/lib /mnt
% ls /mnt
as/        bank/      basic/     boot       edit/      font/      forth/
hylang/    man/       namespace  profile    shell      surf/      textsurf/
windows
% exit
0:/> ls /mnt
0:/>
```

HyForth has its own `bind`, `mount` and `unmount` words, for changing its own namespace (Chapter 10).

## 11.6 The Hydra's tree

When a shell starts, it builds its namespace from the file `/rom/lib/namespace`. Figure 11-1 shows the tree it makes.

<figure>
<img src="figures/tree.svg" alt="The top of the Hydra's file tree, and what each directory holds">
<figcaption>Figure 11-1. The Hydra's file tree.</figcaption>
</figure>

Here is the namespace file. Each line is a `bind` or a `mount`, and `#` starts a comment:

```text
# the root and the devices
bind '#/' /
bind -a '#c' /dev           # cons consctl ser serctl
bind -a '#n' /dev           # null zero kmesg
bind -a '#t' /dev           # ticks
bind '#g' /dev/gpio         # 0-7 port ctl ca1: the VIA's port A on J27
bind '#i' /dev/i2c          # ctl, and a file each I2C device on PA0 and PA1
bind -a '#a' /dev           # snd sndctl bell psg zsm
bind '#v' /dev/vid          # ctl term vram pal sprites font frame psg pcm pcmctl
bind '#d' /dev/sd
bind '#S' /dev/spi
bind '#m' /dev/mod
bind '#q' /dev/ask          # files whose questions a program answers
bind '#s' /dev/seg          # shared segments by name
mount '#e' /env            # the environment
mount '#p' /proc

# the disks
mount '#f' /sd              # the cards: /sd/0 ... /sd/f
mount '#f' /rom x           # the ROM disk
mount '#f' /sram s          # the shared RAM disk
mount -c '#f' /ram r/$task  # this shell's own area of the RAM disk

# programs and libraries: unions, the caches first
bind -c /ram/bin /bin
bind -a /sram/bin /bin
bind -a /sd/0/bin /bin      # (added only if the card has one)
bind -a /rom/bin /bin       # programs on the ROM disk
bind -a '#m/bin' /bin       # the ROM's program modules
bind -c /ram/lib /lib
bind -a /sram/lib /lib
bind -a /sd/0/lib /lib
bind -a /rom/lib /lib

# the PC
mount '#P' /pc              # a folder on the PC, through the serial port
mount '#P' /grid grid       # other computers' pages, through the PC (Chapter 28)
```

It's shortened a little here. The real file has some more comments at its top. Notice `$task` in the `/ram` line.
Each shell's `/ram` is its own directory of RAM disk `r`, named after its task. So your RAM disk is yours alone, and
no other shell's files get in its way.

## 11.7 Unions

Look at the `/bin` lines. The first binds `/ram/bin` at `/bin`. Each of the others adds another directory after it,
with `-a`, which stands for "after". Now `/bin` is a **union directory**, a directory made of several. When you look
for a file in `/bin`, HydraOS looks in each of its members in order, and the first one that has the file wins. When
you list `/bin`, you see the files of all of them.

So the Hydra's programs can come from five places: your RAM disk, the shared RAM disk, the SD card, the ROM disk,
and the ROM's own modules. A program on the RAM disk or the SD card is found before the ROM's. So you can put a new
version of a program there, and it takes the old one's place.

The `-c` on the first `/bin` line says where new files go. A file you make in `/bin` is made in `/ram/bin`:

```session
0:/> echo '#!/bin/rc' >/bin/greet
0:/> echo 'echo Hello from a script in /bin' >>/bin/greet
0:/> greet
Hello from a script in /bin
0:/> ls /ram/bin
greet
```

`/lib` is built the same way. That's how you can replace the files that set up the system, like `/lib/shell` and
`/lib/boot`, with your own. Put your version on the SD card, and it's found first. The namespace file is the
exception. A card's is read after the ROM's, not in place of it. Section 11.8 shows how.

The options for `bind` and `mount` are:

| Option | Means |
|---|---|
| (none) | Replace what's at the place |
| `-a` | Add after what's there, so it's looked at last |
| `-b` | Add before what's there, so it's looked at first |
| `-c` | New files made in the union go here |
| `-z` | Files made here are compressed (section 16.8) |

## 11.8 Your own namespace

You can change the namespace of any shell with `bind`, `mount` and `unmount`. To start again with the standard
one, type `newns`. And `ns` shows your shell's namespace, as the binds and mounts that would make it:

```session
0:/> ns
bind '#/' /
bind '#/dev' /dev
bind -a '#c' /dev
bind -a '#n' /dev
bind -a '#t' /dev
bind -a '#a' /dev
bind '#g' /dev/gpio
bind '#i' /dev/i2c
bind '#v' /dev/vid
bind '#d' /dev/sd
bind '#S' /dev/spi
bind '#m' /dev/mod
bind '#q' /dev/ask
bind '#s' /dev/seg
bind '#e' /env
bind '#p' /proc
bind '#f' /sd
mount '#f' /rom x
mount '#f' /sram s
mount -c '#f' /ram r/1
bind -c '#fr/1/bin' /bin
bind -a '#fs/bin' /bin
bind -a '#f/0/bin' /bin
bind -a '#fx/bin' /bin
bind -a '#m/bin' /bin
bind -c '#fr/1/lib' /lib
bind -a '#fs/lib' /lib
bind -a '#f/0/lib' /lib
bind -a '#fx/lib' /lib
bind '#P' /pc
mount '#P' /grid grid
```

It looks a little different from the namespace file, because `ns` shows each part of the tree by its device's own
name. For example, `'#fr/1/bin'` is directory `1/bin` of HydraFS disk `r`. `'#f/0/bin'` is the SD card's `bin`, and `'#f/0/lib'` is its
`lib`. A card that doesn't have one of those directories doesn't have its line. And the `/dev` directory starts with `#/dev`, which
gives it its subdirectories: `ask`, `gpio`, `i2c`, `mod`, `sd`, `seg`, `spi` and `vid`.

`ns 5` shows the namespace of task 5.

To change every shell's namespace, write your own namespace file, and put it on your SD card as `/sd/0/lib/namespace`.
(If the card has no `lib` directory, `mkdir -p /sd/0/lib` makes it.) Each shell reads it after the ROM's, and does its
lines too. For example, a card with this file:

```text
bind -a /sd/0/games /bin
```

makes every shell look for programs in the card's `games` directory too.

## 11.9 /pc: a folder on your PC

You can connect the Hydra to a PC that's running the PC tool (section 6.2). Then the folder you gave the tool
appears on the Hydra at `/pc`. You can copy files to and from it, and run programs from it, just like any other
disk:

```text
0:/> cp /pc/hello.hyx /ram/bin/hello2
0:/> cp /ram/notes/list /pc/list.txt
```

The files travel over the serial port, mixed in with the console's text. The PC tool takes them out, so you won't
see them. They go no faster than the serial port allows, so switch to 115200 baud (section 6.5) before you copy big
files. Files that you copy, or read from start to end, are packed for the trip and unpacked at the other end. A
program's source takes about half the time. You don't have to turn this on, and the files on your PC stay ordinary ones. It needs a PC
tool and a HydraOS that both know how; with an older one, the files just travel unpacked.

The PC tool's `--read-only` option stops the Hydra changing the folder's files.

Give the PC tool `--drives` instead of a folder, and `/pc` holds all your PC's drives, each under its letter:

```text
0:/> ls /pc
c/
d/
0:/> ls /pc/c/Users
```

The Hydra could then change any file on your PC, so add `--read-only` unless you mean it to.

A PC's names can be much longer than the Hydra's, which have 31 letters at most. The PC tool gives each longer name a
short one of its own: its start, a `~`, six hex digits, and its ending, such as `regid.2024-04.co~7B25B7.swidtag`. The
short name always stands for the same file, so you can use it with `cat`, `cp`, `mv` or `rm` like any other. But a
whole path can be at most 127 letters long, so folders very deep inside the PC are out of reach. Copy what you need to
a shorter folder on the PC.

You can give the PC tool an SD card's image file instead of a folder (section 6.2). Then `/pc` is the card in the
image, and everything works the same way.

Without the PC tool, the Hydra waits a second for an answer from the PC, then gives up:

```text
0:/> ls /pc
ls: /pc: i/o error
```

With an ordinary terminal program, you may see a few odd characters just before the error. They're the Hydra's
message to the PC tool, which isn't there to take it.

## 11.10 The Hydra's files on your PC

It works the other way round too: your PC can use the Hydra's files. This uses **9P**, the way Plan 9 computers
share files, which Linux understands. Start the PC tool with `--9p` and a number, the **port** that a program on
the PC connects to (section 6.2; the folder for `/pc` can be left out):

```text
node hydrapc.js COM3 C:\hydra-files --9p 5640
```

On the Hydra, start `exportfs`, which serves the Hydra's files, in the background:

```text
0:/> exportfs &
```

Then, on Linux, **mount** the Hydra's files on a directory, and use them:

```text
sudo mount -t 9p -o trans=tcp,port=5640,version=9p2000 127.0.0.1 /mnt/hydra
ls /mnt/hydra/rom/bin
cp notes.txt /mnt/hydra/sram/
sudo umount /mnt/hydra
```

Everything under `/mnt/hydra` is the Hydra's tree, as the shell that started `exportfs` sees it (section 11.6):
its disks, its devices, even `/dev/time`. The messages share the serial port with the console's text and `/pc`,
so they're slow: switch to 115200 baud (section 6.5) first.

Linux in WSL 2, on Windows, is a computer of its own as far as the network goes, so it can't reach the PC tool at
`127.0.0.1`. In WSL, `ip route show default` gives the PC's address there (`172.27.144.1`, say): start the PC tool
with `--9p 172.27.144.1:5640`, and mount `172.27.144.1` instead of `127.0.0.1`. (Windows may ask whether Node.js
may take connections: allow it.)

With no Linux at all, the PC tools have a 9P program of their own, `hydra9p.js`. It does one thing each time you
run it, given the port:

```text
node hydra9p.js 5640 ls /rom
node hydra9p.js 5640 get /sram/notes.txt
node hydra9p.js 5640 put notes.txt /sram
```

`ls` lists a directory (`ls -l` with each file's size and date), `cat` shows a file, `get` copies a file from
the Hydra into the folder you're in on the PC, and `put` copies one from the PC to the Hydra. `mkdir`, `rm`, `mv`
(a new name, in the same directory) and `stat` are there too: Appendix H.5 has them all. Only one 9P program can
use the port at a time, so unmount Linux's first if it has the Hydra.
