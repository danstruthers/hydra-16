# Storage

**storage** (`base/modules/storage/`, task F in HydraOS) owns the SPI bus and every disk, and the file system on them,
HydraFS.  One driver for all of it, so an SD card's transfer never meets another device's on the bus.  It's the base's,
but the base on its own doesn't start it: a system that wants disks names it in its `rom.txt`, as HydraOS does.

## Contents

1. [The disks](#the-disks)
2. [Using them](#using-them): the cards, the ROM disk, the RAM disks
3. [The disks' files](#the-disks-files): `data` and `ctl`
4. [Getting a card ready](#getting-a-card-ready)
5. [Writes, and taking a card out](#writes-and-taking-a-card-out)
6. [The tools](#the-tools): `df`, `mkfs`, `fsck`, `label`
7. [HydraFS](#hydrafs): what's on a disk
8. [SPI devices as files](#spi-devices-as-files)
9. [How it works](#how-it-works)

---

## The disks

| Disk | What it is | Its files at | Speed |
| :--- | :--------- | :----------- | :---- |
| `0`-`7` | An SD card on SPI device 0-7, the board's headers J18-J25 | `/sd/0` ... `/sd/7` | Through 2.0A's shift register, a file is read at nearly 70K a second and written at nearly 40K; bit-banged on a 1.8D board, at some 15K and 9K |
| `8`-`f` | An SD card on SPI device 8-15, a card in a slot | `/sd/8` ... | |
| `v` | An SD card on the Vera X's own slot (the VERA's SPI controller) | `/sd/v` | Nearly twice as fast as a 1.8D board's headers |
| `x` | **The ROM disk**: the paged ROM's banks after the modules, read only | `/rom` | |
| `r` | **The RAM disk**: banks of the storage driver's own, 256K as it starts.  Each shell has its own area of it | `/ram` | At once |
| `s` | **The shared RAM disk**: a shared segment, 512K as it starts | `/sram` | At once |

```
0:/> df
disk  kind   size        free        label
0     sdhc   16380 KB    12668 KB    HYDRA-16
x     rom    591 KB      11 KB       ROM
r     ram    255 KB      252 KB      RAM
s     sram   511 KB      510 KB      SRAM
```

A disk is listed once it's started: a card when something first opens it, the RAM disks as init starts them.

---

## Using them

The disks' file systems are mounted by the default namespace ([namespaces](../03-base/files.md#namespaces)):

* **`/sd/N`** is card N's, `/sd/0` the usual one.  A card's `bin` and `lib`, if it has them, join `/bin` and `/lib`, so a
  card can carry programs and libraries of your own.
* **`/rom`** is the ROM disk: the tools, which run from RAM (`/rom/bin`: `ls`, `cat`, `cp`, `ed`, `as`, `mkfs`, `grep`,
  `db`, `edit`, `calc` ...: [the tools](../07-tools.md)), the languages' libraries (`/rom/lib/forth`, `/rom/lib/hylang`, `/rom/lib/basic`), the
  assembler's include files (`/rom/lib/as`), `man`'s text (`/rom/lib/man`), the system's files (`/rom/lib/namespace`, `profile`, `shell`, `windows`),
  a song, and the call reference (`/rom/doc/api.md`).
* **`/ram`** is the shell's own area of the RAM disk (`r/N`, N its task): fast and private, gone when the power goes.
  `/ram/bin` comes first in `/bin`, so a program put there runs before the ROM's of the same name.
* **`/sram`** is the shared RAM disk: every shell sees the same one.

```
0:/> ls /rom
bin/    doc/    lib/    README  songs/
0:/> ls /sd/0
bench/   bin/     games/   lib/     pages/   sample/  songs/
```

HydraOS's own card (`hydra-os/bin/sdcard.img`) has the SDK's samples (`/sd/0/sample`, the C ones in `/sd/0/sample/c`,
the assembler's sources in `/sd/0/sample/as`), the sample songs (`/sd/0/songs`), the benchmarks (`/sd/0/bench`: among
them the Mandelbrot benchmarks, `mandel.bas`, `mandel.fs` and `mandel.hl`, and `mandel-ex.*` in exact numbers), the IDML
tour (`/sd/0/pages`) and the games, programs that aren't the system's (`/sd/0/games`: with them `hmchar`, a HarnMaster character made, in C,
HyForth and hylang, its files in `/sd/0/games/lib`), and in `/sd/0/bin` `fm`, a file manager ([its plan](../design/plans/FM.md)), and `sheet`, a spreadsheet ([its plan](../design/plans/SHEET.md)), with the rest of it in `/sd/0/lib/sheet`.  A class's card (`bin/sdcard-hybasic.img` or `bin/sdcard-hylang.img`, `node tools/sdcard.js --class hybasic`) is the
same with the class's language in `/lib/shell` and no games.

---

## The disks' files

`#d`, bound at `/dev/sd`: a directory for each disk started, each with two files.

* **`data`**: the disk as a file of bytes (its first 4 GB), at the fd's offset.  `cat /dev/sd/0/data` reads the raw card.
  (`SEEK` goes to its first 2 GB: an offset has a sign.)
* **`ctl`**: reads as the disk and its file system, and, once a card has refused a command or a block's data or
  stayed busy after a write, an `errors` line counting each (the cards', all of them: a bad SPI contact or a bad card
  shows here); takes commands.  On a 2.0A board, a card that doesn't work with the VIA's shift register has the line
  `bit-banged`: it works, but slower.  If every card says so, look at U47 and the VIA's CB1 and CB2.

```
0:/> cat /dev/sd/0/ctl
sdhc 17 MB 34816 blocks
hydrafs label=HYDRA-16
partition at block 2048
free 12668 KB of 16380 KB
0:/> cat /dev/sd/r/ctl
ram 256 KB 512 blocks
hydrafs label=RAM
free 253 KB of 255 KB
banks $00-$1f
```

| Command | What it does |
| :------ | :----------- |
| `init` | Start the card again (after it's been changed) |
| `sync` | Write the block kept back ([below](#writes-and-taking-a-card-out)) now |
| `format [-f] [-p] [-s SIZE] [LABEL]` | A new, empty HydraFS (`-f` a full format; `-p` in a partition of its own after the card's others) |
| `label TEXT` | Set the label |
| `check [fix]` | Check the file system (and fix what's wrong) |
| `start SIZE [FROM-TO]` | A RAM disk of SIZE (8K banks, or `256K`, `992K`); an empty HydraFS on it.  The task's (`r`): FROM-TO is a range of RAM modules (0-14).  The shared one (`s`): a range of shared banks (`0x80-0xFF`); without it 124 banks (992K) at most, as the last four are left for compressed files being read.  `start 128 0x80-0xFF` takes those too, and then no compressed file can be opened, so no compressed program starts |
| `stop` | A RAM disk stopped, its banks given back (not while it's open) |

`echo start 128K 1-1 >>'#d/r/ctl'` starts a RAM disk on module 1's banks (`>>` because a stopped disk's directory
isn't listed).

---

## Getting a card ready

Any SD card (SDSC or SDHC) works, on an SD card module with its own 3.3 V regulator and level shifter
([the devices](../02-hardware/devices.md#the-spi-bus)).  HydraFS isn't a PC's file system, so a card is made one of two
ways:

* **On the PC**: write HydraOS's card image to it, `node base/tools/sdwrite.js hydra-os/bin/sdcard.img DISK`
  (`--list` shows the PC's disks first: it refuses the system's disk, and one that isn't removable without
  `--force`).  `base/tools/hydrafs.js` makes images of your own from a folder ([the PC
  tools](../08-emulator.md#the-pc-tools)).
* **On the Hydra**: `mkfs 0 MYCARD` makes an empty HydraFS on card 0.  With `-p`, it goes in a partition of its own
  after the card's others, so a card can keep a PC partition too.

---

## Writes, and taking a card out

A card's writes are **kept back a block at a time**: the block a file's last write changed stays in the storage
driver's buffer until another block's wanted, the file's closed, or `sync`.  So a program writing a few bytes at a
time isn't slowed by the card.  But a block still kept back is lost if the card is taken out or the power goes:

* **Close the file** (end the program writing it), or **`echo sync >/dev/sd/0/ctl`**, before taking a card out or
  switching off.
* After changing a card, **`echo init >/dev/sd/0/ctl`** (or just open it: a card's first open starts it).  `init` drops
  a block kept back, since the card may be another.

**If the card won't take a block**, the driver tries it once more (it waits for a card that's busy, up to half a second),
and then the write has failed.  A block kept back can fail as late as the file's close: `CLOSE` gives the error then, and
`cp`, `mv` (which keeps the source), `tee`, `ed`, `as` and the languages say so.  The error is the file's whose block it
was, never that of another file whose block needed the buffer.

The RAM disks' writes go at once.  HydraFS writes in a safe order (a file's data, then the free map, then its directory
entry), so a card pulled out loses at most what was being written, not the file system.

With a Vera X card's input controller, its **activity light** is on while a card's blocks are read or written (the
storage driver sends `act` to `kdev`'s `/dev/i2c/ctl`, at most five times a second; it goes out 0.3 s after the last:
[video](video.md#the-keyboard-and-the-mouse)), so a light still on means the card's still busy.  It doesn't show a
block kept back: `sync` before taking the card out.

---

## The tools

| Tool | What it does |
| :--- | :----------- |
| `df` | Each disk started: its kind, its file system's size and what's free, its label |
| `mkfs [-fp] disk [label ...]` | A new, empty HydraFS on the disk (`0`-`f`, `r`, `s`): `-f` a full format; `-p` in a partition of its own |
| `fsck [-f] disk` | The disk's HydraFS checked (`-f`: and its faults fixed): what was lost, unmarked, or used twice |
| `label disk [text ...]` | The disk's label set, or said |

`mkfs`, `fsck` and `label` are bank programs on the ROM disk, as most tools are; each writes the disk's `ctl`.

### A PC's card

The driver knows HydraFS alone.  A card that a PC, a camera or a phone wrote has a FAT file system, and `fat` (a program in
C, `programs/fat`) reads that through the disk's `data`: FAT12, FAT16 and FAT32, in the card's first FAT partition or with none, long
names and short, whichever case they're in.

| Command | What it does |
| :--- | :----------- |
| `fat [-l] 1 [path ...]` | Card 1's files: a directory's list (`-l`: with lengths and times), a file's bytes |
| `fat -c 1 path ... to` | Copied to the Hydra's own disks, a directory with all that's in it |
| `fat -w[v] 1 path ... [:folder]` | The Hydra's files and folders copied to the card, into its root or `folder`: a file of the same name replaced without asking, a folder joined; `-v`: each said |
| `fat -m 1 folder ...` | Folders made |
| `fat -d[r] 1 path ...` | Files, and empty folders, removed; `-r`: folders and all in them |

In the card's number's place there can be a file: an image of a card (`/pc/card.img`).  Only `-w`, `-m` and `-d` write to the card.  `fat` uses the
first 2 GB of it, which is where a card with little on it has its files.  A name longer than HydraFS's 31 characters is copied by its
short one, and said.  exFAT (cards of 64 GB and more, as sold) it doesn't read: format the card as FAT32.

---

## HydraFS

HydraFS is the Hydra's own file system, designed for the 65C02 and Plan 9's file model.  Its full format is in
`docs/design/plans/HYDRAFS.md`; in short:

* **Blocks** are the card's 512-byte sectors; space is given out in **clusters of 8 blocks** (4K) on a card.  The
  superblock says a volume's own size, 1K to 4K: a RAM disk's are 1K, and so are the ROM disk's (its many small files
  wasted half a cluster each at 4K: 14 banks of the paged ROM).
* **Block 0** is the superblock: the magic `HYDRAFS1`, the sizes, the free map's place, the root directory's entry, the
  label.  Then the **free map**, a bit a cluster, then the **data area**.
* **A directory** is a file of 64-byte entries, and **the entry is the file's metadata**: its name (31 bytes, any byte but
  `/` and 0, case-sensitive), its mode, its qid (an id unique on the disk, kept across renames, and a version that goes
  up at every change), its size (to 4 GB), its time, and where its data is.
* **A file's data** is a list of **extents**: runs of contiguous clusters.  Two fit in the entry; more go in a chain of
  extent blocks.  The allocator grows a file's last extent when it can, so files stay contiguous and a read is a run of
  blocks.  A hole (a sparse file's zeros) takes no space.
* **Partitions**: a card can have a partition table (a PC's MBR), HydraFS in its partition of type `$7F`, so a card can
  hold a HydraFS next to a FAT partition a PC reads.
* No journal: writes go in a safe order instead (a change to a file's extents takes effect with one block's write), and
  `fsck` finds and fixes what an interrupted write leaves: at worst, clusters marked in use that nothing uses.
* **A file can be compressed** (`compress name`; `ls -l` shows a `z`): packed in pieces of 4K, which the kernel unpacks and packs, so
  programs read, write and seek in it as in any other.  A **marked directory**'s new files are.  A disk's first makes it version 3,
  which an older HydraOS refuses.  Up to 4K of what's written is kept back in the kernel till the file is closed, or a `WRITE` of 0
  bytes: `sync` doesn't reach that.  Names bound with `bind -z` make compressed files too.  `fsck` counts its clusters, and only the PC's `hydrafs.js check` looks inside.  The design:
  `docs/design/plans/COMPRESS.md`.

---

## SPI devices as files

`#S`, bound at `/dev/spi`: a directory for each SPI device, `0`-`f`.  Any SPI part on a header or a card can be used
from a program or the shell, without a driver of its own:

* **`N/data`**: a write sends its bytes with device N selected, one transaction a request (256 bytes at most), and keeps
  the bytes the device sent back meanwhile; a read gives those bytes.  With none kept, a read clocks in as many as it
  asks for (sending `$FF`).
* **`N/ctl`**: `mode 0` (the clock idles low) or `mode 3` (it idles high); both send and sample on the clock's rising
  edge, most significant bit first.

A device is one opener's at a time, and not while it's a card's (`E_BUSY`).  HyForth's `lib spi` and hylang's `spi`
library are words over these files ([GPIO, I2C and SPI](gpio.md)).

---

## How it works

* **Two banks**: the first is srvlib, the SPI bus, the SD card layer, the disks, `#S` and `#d`; the second is HydraFS
  (`#f`).
* **SPI** is the VIA's, which only this task touches: port B selects the device, and the VIA's shift register
  moves the bytes ([the devices](../02-hardware/devices.md#the-spi-bus)), in SPI mode 3 at 3.58 MHz (half the VIA's
  steady 7.16 MHz, whatever the CPU's speed): a byte's eight bits take 16 of the VIA's clocks, some 2.2 µs, and a
  block's bytes come every 24 cycles and go every 21.  A card starts bit-banged, under 400 kHz.  Then its CSD register is
  read again through the shift register and compared: if it differs, or the card doesn't answer (not every card
  takes mode 3), that card stays bit-banged.  `#S`'s devices are always bit-banged.  On a
  1.8D board, which has no shift register path, the bus is bit-banged on port B: 18 cycles a bit in, 33 out (the byte
  loops are the first Hydra software's, proven on the board), and a card's 512-byte block has loops of its own: 14
  cycles a bit in (about 132 a byte), 15 to 17 out (about 145 a byte, MISO not read).  The Vera X's card is on the
  VERA's SPI controller (12.5 MHz), which this task touches too, the rest of the VERA being `vid`'s: a block is read
  with its auto-send (each read of the data register starts the next byte) and written a store a byte, some 15 cycles
  a byte either way, so on a 1.8D board it's much the faster card: songs that keep every channel busy play from it as
  from `/ram`.
* **A cache**: a card's blocks are cached, besides the block buffer, so a file read again doesn't go to the card.
* **Folders of many files**: a folder of 32 entries or more gets an **index** as it's first looked through: two bytes
  for each entry, made from its name, in one of this task's RAM banks.  A name is then found by reading the one block
  it's in, or found not to be there by reading none, whatever the folder's size.  A create, a remove and a rename keep
  the index right.  The four folders used last have one, of 4,096 entries at most: what's past that is looked through.
  The banks are taken as they're wanted, and given back when a RAM disk is started, so its size isn't less for them;
  with no bank free, everything works the same, more slowly.  A folder's listing goes on from where its last read
  stopped.
* **The ROM disk** is read through the kernel's `ROMREAD`: block n is in bank n / 32 of the paged ROM's disk area.
  **A RAM disk**'s block n is in bank n / 16 of its banks.
