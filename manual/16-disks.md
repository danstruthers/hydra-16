# Chapter 16. Disks and HydraFS

The **storage** driver, in task F, looks after everything that keeps files. That's the SD cards, the RAM disks and
the ROM disk, and HydraFS, the way files are arranged on them. This chapter explains them all, and the files that
control them.

> **IN THIS CHAPTER:** You'll connect an SD card reader, get a card ready and check it, use the RAM disks and the ROM
> disk, learn how HydraFS arranges a disk, move files to and from a PC, and make files take less room. **You need:** Chapters 11 and 14.

## 16.1 Three devices

`storage` serves three devices, one inside the other:

| Device | At | What it is |
|---|---|---|
| `#S` | `/dev/spi` | The **SPI bus**: the eight SPI headers and the slots' SPI devices, byte by byte (Chapter 19) |
| `#d` | `/dev/sd` | The **disks**: each one as a long row of bytes, with a control file |
| `#f` | `/sd`, `/rom`, `/ram`, `/sram` | **HydraFS**: the files and directories on the disks |

Most of the time you use `#f`, through the paths in the namespace, and never think about the others.

## 16.2 SD cards

An **SD card** is the little memory card used in cameras and phones. The Hydra can use up to sixteen of them. It
can have one on each of its eight SPI headers, J18 to J25, and eight more on expansion cards in the slots. A Vera X
card has an SD card socket of its own, too.

The SPI headers have six pins:

| Pin | Name | Job |
|---|---|---|
| 1 | CS | Chip select: the Hydra chooses this device |
| 2 | CLK | The clock: one pulse for each bit |
| 3 | MOSI | Data from the Hydra to the device |
| 4 | MISO | Data from the device to the Hydra |
| 5 | +5V | Power |
| 6 | GND | Ground |

The Hydra's SPI bus works at 5 volts, but SD cards work at 3.3 volts. So a card needs an **SD card module** between
them. This is a small board with a card socket, a voltage regulator and a level shifter. Choose one sold for 5-volt
boards, like the Arduino, that can share an SPI bus (see "More than one card", below). Connect each of the module's
pins to the header's pin with the same job:

<figure>
<img src="figures/sdwire.svg" alt="Six wires from the Hydra's SPI header J18 to an SD card module's pins">
<figcaption>Figure 16-1. An SD card module on SPI header J18.</figcaption>
</figure>

| SPI header | SPI device | The card's name | Its files |
|---|---|---|---|
| J18 | 0 | `0` | `/sd/0` |
| J19 | 1 | `1` | `/sd/1` |
| J20 ... J25 | 2 ... 7 | `2` ... `7` | `/sd/2` ... `/sd/7` |
| On cards in the slots | 8 ... 15 | `8` ... `f` | `/sd/8` ... `/sd/f` |
| The Vera X's socket | | `v` | `/sd/v` |

**More than one card.** All the SPI headers share one MISO wire, which carries data back to the Hydra. While the
Hydra talks to one card, every other module has to let go of that wire. Many cheap modules never do. Their level
shifter drives MISO all the time, even when the module isn't chosen and even with no card in it. A module like that
works fine on its own. But with two of them on the Hydra, they talk over each other, and neither card works.

So use modules that are made to share an SPI bus. A module's listing often says whether it can, or says it has a
tri-state buffer on MISO. Changing a module that can't is hard, because its level shifter is a tiny surface-mount
chip. To test a module, plug it in with no card in it while a working card is on another header. If the working
card stops working, the module can't share the bus.

The card in device 0 is special. The namespace looks there for programs, in `/sd/0/bin`, and for libraries and
settings, in `/sd/0/lib`. So it's the best place for your own. The sample card has a `bin`, but no
`lib`. `mkdir -p /sd/0/bin /sd/0/lib` makes whichever is missing.

**Card types.** SD cards up to 2 GB are **SDSC** cards. Bigger ones are **SDHC**, up to 32 GB, or **SDXC**, and the
Hydra shows both as `sdhc`. A card of any size works, and HydraFS can use all of it. But a small one is plenty,
because the Hydra's files are small. A card has to have a HydraFS on it before the Hydra can keep files there.

**A new card.** A new card needs an empty HydraFS, once. A card that already has the Hydra's files on it doesn't, and
neither does one that you made on a PC with the tools in Chapter 2.

> **CAUTION:** `mkfs` erases everything on the card, and it doesn't ask you first. Before you type it, look at what's
> there with `ls /sd/0`. If you share the Hydra, ask the others too.

Put the card in the module, and type:

```text
0:/> mkfs 0 MYCARD
```

A card that came from a PC usually has a partition on it. If the card has partitions, `mkfs -p` puts HydraFS in a
partition of its own after the others, and leaves the rest of the card alone.

**A card from a PC or a camera.** You don't have to erase a card to get files from it. `fat` lists the files that a PC,
a camera or a phone put on a card, and copies them to the Hydra's own disks (Chapter 13). `fat 1` lists what's on card
1.

You can also prepare a card on your PC, with the tools in Chapter 2. `hydrafs.js` makes a card image with your
files in it, and `sdwrite.js` writes an image onto a card.

**Taking a card out.** The Hydra holds back the last piece of a file it's writing until the file is closed. So make
sure no program is writing to a card before you take it out. You can change a card while the Hydra runs. After you
put the new one in, write `init` to the card's control file (section 16.4).

**Speed.** The VIA sends and receives a card's bytes with its *shift register*, a part that moves the eight bits of a
byte by itself. It reads a file at nearly 70 kilobytes a second, and writes one at nearly 40. HydraOS tries each card
with it as the card starts. If a card won't take it, the processor works the bus itself, one bit at a time. Then the
Hydra reads under 20 kilobytes a second, and writes about half that. A card in a Vera X uses the Vera X's own SPI
hardware.

## 16.3 The RAM disks and the ROM disk

**The RAM disks** keep files in memory. There are two, and init starts both when the Hydra starts (section 9.4):

| Disk | Size | Kept in | At |
|---|---|---|---|
| `r` | 256K | The storage driver's own RAM banks, on the memory cards | `/ram`. Each shell has its own directory on it |
| `s` | 512K | A segment of the shared RAM | `/sram`, shared by everybody |

On a Hydra with less memory, they're made smaller. They're very fast, but they're empty again each time the Hydra
starts.

**The ROM disk**, `x`, is part of the paged ROM, after the modules. It's made when HydraOS is built, and can't be
changed. A program that tries is told `read-only`. The ROM disk holds HydraOS's own files: the programs in
`/rom/bin`, the libraries and settings in `/rom/lib`, a song, and a README.

## 16.4 The disks' control files

Each disk that has started is a directory in `#d`, which is bound at `/dev/sd`. It has two files. `data` is the
disk as one long file of bytes, up to its first 4 GB. `ctl` is its control file.

```session
0:/> ls /dev/sd
0/  r/  s/  x/
0:/> cat /dev/sd/0/ctl
sdhc 17 MB 34816 blocks
hydrafs label=HYDRA-16
partition at block 2048
free 12668 KB of 16380 KB
```

A disk is read and written a **block** at a time, and a block is 512 bytes. Reading a disk's `ctl` gives:

* its kind, its size and its number of blocks;
* `hydrafs label=`, and the disk's label, if it has a HydraFS;
* where its HydraFS partition starts, if it's in one;
* how much space is free;
* for a RAM disk, which banks or which segment it's in;
* after a check, what the check found.

The commands it understands are:

| Command | What it does |
|---|---|
| `init` | Start the card again, after you've changed it for another |
| `sync` | Write the block the driver is keeping back now, without waiting for its file to close |
| `format` [`-f`] [`-p`] [`-s` *size*] [*label*] | Make a new, empty HydraFS, as `mkfs` does. `-f` makes a full format, and `-p` puts it in a partition of its own. `-s` *size* uses only that many megabytes of the card, or gigabytes with a G: `-s 4G` |
| `label` *text* | Set the disk's label, as `label` does |
| `check` | Check the HydraFS, as `fsck` does |
| `check fix` | Check it and fix what's wrong, as `fsck -f` does |
| `start` *size* [*from*-*to*] | Start a RAM disk with an empty HydraFS. Its *size* is in 8K banks, or write *size*`K` or *size*`M` |
| `stop` | Stop a RAM disk and give its memory back. It can't stop while one of its files is open |

A **full format** writes the disk's whole map of free space at once. A **quick format**, the usual kind, writes it a
piece at a time, as the space is first used. A full format of a 32 GB card takes about a minute and a half.

> **CAUTION:** Writing to a disk's `data` file changes its blocks directly, underneath HydraFS. It's a quick way to
> spoil a disk. Reading it is harmless, though. `xd /dev/sd/0/data | more` shows a card's first blocks.

## 16.5 HydraFS

**HydraFS** is the Hydra's own way of arranging files on a disk. Every disk uses it: the cards, the RAM disks and the
ROM disk. Here's how it works.

A disk is a row of blocks, of 512 bytes each. The first block of the HydraFS is the **superblock**. That's block 0
of the card, or of its partition. The superblock starts with the word `HYDRAFS1`, and says where everything else
is. There's the **free map**, which has one bit for each **cluster** of the disk, saying whether it's in use. And
there's the **data area**, where the files and directories are.

Space is given to files a cluster at a time. A cluster is 4K, or 8 blocks, on a card. On the RAM disks and the ROM
disk it's 1K, or 2 blocks, so a disk with lots of small files wastes less.

A **directory** is a file of **entries**, 64 bytes each. An entry holds a file's:

* name (up to 31 characters);
* **mode**: whether it's a directory, append-only, read-only or compressed (section 16.8);
* length, in bytes (up to 4 GB);
* time it was last changed, in seconds since the start of 2000;
* where its clusters are. The entry itself holds up to two **extents**, which are runs of clusters one after
  another. A file in many pieces has more, in **extent blocks** of 84 extents each.

A file can have **holes**. A hole is a part that was never written, because the program writing the file skipped
ahead with `SEEK`. A hole takes no space on the disk, and reads as zeros.

| HydraFS's limits | |
|---|---|
| A name | 31 characters, any but `/`. Capital and small letters are different |
| A path (on any disk) | 127 characters |
| A file | 4 GB |
| Files open at once | 32, on all the disks together |

**Partitions.** A PC's SD card has a **partition table** in its first block, which divides the card into parts.
HydraFS can live in a partition of its own, whose type number is $7F. So a card can have a PC's files in one
partition and the Hydra's in another. `mkfs -p` makes a HydraFS partition, starting on a 1 MB boundary.

## 16.6 Checking a disk

If the power goes off while a disk is being written, or a card is taken out too soon, its HydraFS may be left with
small mistakes. `fsck`, or the `check` command, looks at every directory and every file. It compares the space they
use with the free map:

```session
0:/> fsck s
hydrafs label=SRAM
free 510 KB of 511 KB
check: lost 0, unmarked 0, twice 0
segment 15
```

| Count | What it is | What `fsck -f` does |
|---|---|---|
| `lost` | Clusters marked in use, that no file has | Marks them free |
| `unmarked` | Clusters a file has, that aren't marked in use | Marks them in use |
| `twice` | Clusters that two files both claim | Only reports them. Copy the files, and remove one |

All three should be 0. `lost` space is harmless, just wasted. `unmarked` space is dangerous, because a new file
could be given it and overwrite the old one. So fix it straight away.

`fsck` doesn't look inside a compressed file. On the PC, `hydrafs.js`'s `check` does (Appendix H).

## 16.7 Moving files to and from a PC

There are five ways:

| Way | How |
|---|---|
| `/pc` | With the PC tool running, copy files to and from `/pc` (section 11.9) |
| `xmodem` | With a terminal program that speaks XMODEM (Chapter 13) |
| A card image | On the PC, put files into a card image with `hydrafs.js`, and write it to a card with `sdwrite.js` (Chapter 2) |
| A PC's own card | Put a card from the PC in the Hydra, and copy files from it, or to it, with `fat` (Chapter 13) |
| The emulator | The emulator can use a card image, or a folder on the PC as `/pc` (Chapter 2) |

To move many files at once, put them in one file first, with `tar` (Chapter 13). A PC can open it.

## 16.8 Compressed files

A file can be kept **compressed**, so that it takes less room on its disk. Text shrinks to about 70% of its size, and
programs' source to half or less. Type `compress` and the file's name:

<!-- session
cp /rom/doc/api.md /ram/api
-->

```session
0:/> df | grep '^r'
r     ram    255 KB      196 KB      RAM
0:/> compress /ram/api
0:/> df | grep '^r'
r     ram    255 KB      212 KB      RAM
0:/> ls -l /ram/api
-zrw-rw-rw- fr    56643 2026-10-12 09:41 /ram/api
0:/> head -1 /ram/api
## **The system calls**
```

The `z` in the long listing says the file is compressed. Its length is still its real one, and any program can read it,
write it or run it as before. HydraOS unpacks the bytes on their way to the program, and packs them on their way back. It
does this 4K at a time, so a program can still jump to the middle of a big file. `compress -d` makes the file ordinary again.

**A whole directory.** `compress /sd/0/notes` compresses everything in the directory `notes`, and marks the directory. From
then on, each file made in it is compressed, whichever program makes it. `compress -d /sd/0/notes` undoes it all.

**A compressed name.** `bind` and `mount` have an option, `-z`, that does this for a name instead of a directory
(section 11.7). A file made by that name is compressed, and one made by the directory's own name isn't:

```session
0:/> mkdir /ram/logs
0:/> bind -z /ram/logs /mnt
0:/> echo hello >/mnt/today
0:/> echo plain >/ram/logs/old
0:/> ls -l /ram/logs
--rw-rw-rw- fr        6 2026-10-12 09:41 old
-zrw-rw-rw- fr        6 2026-10-12 09:41 today
```

The compressed file can be read by either name. But a plain file can't be read by the compressed name, or added to.
`cat /mnt/old` says `invalid argument`, so use `/ram/logs/old`.

You can do it to a device too. After `bind -z /dev/ser /dev/zser`, whatever you send to `/dev/zser` is packed on its way
to the serial port. `compress -d`, or `compress.js` on a PC, unpacks it at the other end.

**In your own programs.** Each language can make one compressed file, with no `bind`:

| Language | To make a compressed file |
|---|---|
| HyBASIC | `OPEN "log.txt" FOR OUTPUT COMPRESSED AS #1` |
| hylang | `(open "log.txt" :write :compressed)` |
| HyForth | `s" log.txt" w/o compressed create-file` |
| C | `fopen ("log.txt", "wz")` |

After that, any program reads it as an ordinary file, so there's nothing special to do when you open it again.

Is it worth doing? Here are some things to know:

* **Small files on a card save nothing.** A card's space is given out in clusters of 4K, so a file of 4K or less takes one
  cluster either way. The RAM disks' clusters are 1K, so more files save something there, and there's less room to begin
  with.
* **Some files don't shrink**, such as pictures and songs that are packed already.
* **Changing a few bytes takes longer**, because the whole 4K they're in has to be packed and written again.
* **A HyBase database can be compressed** (Chapter 29), and it's as safe in a power cut as before. It takes about half the
  room, but changes to it are much slower. Section 29.13 has the times.
* **An older HydraOS can't read the card.** Once a card has a compressed file on it, it needs a HydraOS that knows about them.

The ROM disk uses compression too. The pages that `man` shows and the documents in `/rom/doc` are kept that way. Only SD
cards and the RAM disks can have new ones: `/pc` and `/env` can't. (Files are packed on their way to and from `/pc`, but
the ones on your PC are ordinary files.)
