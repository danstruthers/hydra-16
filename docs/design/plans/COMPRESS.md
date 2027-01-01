## **Compression in the I/O system**

*A plan* (29 December 2026), approved the same day.  **All six steps are built**: the bit and streams, reading from a disk
and writing to one, `/pc`, `bind -z` with the languages' words, and HyBase (sections 4 to 8 say how); none has been tried on a real
board.  The codec's sizes and cycles are **measured**, on the project's CPU model; speeds over a line or a disk are
**worked out** from those and from the rates in the docs, and each step checks its own.

**In short:**

* **An open file has a compressed bit.**  With it set, `READ` gives the bytes unpacked and `WRITE` packs them.  The program
  sees ordinary bytes, an ordinary length and ordinary seeks.
* **The bit is set in one of three ways**: the program asks (`O_COMPRESS`, a new mode bit of `OPEN` and `CREATE`), the file's
  server says so (a file marked compressed on a disk; `/pc`), or the name was bound that way (`bind -z`).
* **The kernel packs, and the server places.**  The codec is in the kernel, once.  Where a packed piece goes on a disk is
  HydraFS's work, which already owns the disk's space.
* **The rest follows**: compressed folders, `man`'s text, programs, logs, HyBase's files, `/pc`, the raw serial port, pipes.
* **It needs a new BIOS ROM and paged ROM together**, and a disk with a compressed file on it can't be read by an older HydraOS.

---

### **1. Can it be in the I/O system?**

Yes.  Five things had to be true, and they are:

| Question | Answer |
| :-- | :-- |
| Is there one place every read and write goes through? | Yes: `f_rw` in `file.s`.  The program loaders (`load.s`, `run.s`) call the same `K_READ`, so programs load from compressed files with no change |
| Is there room for the code? | The codec is 740 bytes.  BIOS pages 10 to 15 are empty on a 1.8 board, 10 to 127 on a 2.0A.  Page 4 (files) has 809 bytes free for the hooks.  Pages 0 and 1 aren't touched |
| Is there memory that every task sharing a file can reach? | Yes: a shared RAM bank for each compressed file open.  Segments can have 128, and the shared RAM disk takes 64 as it starts |
| Can a task be killed half way through? | No: a note is taken as a call ends, never inside the kernel.  So a file's bank can be locked safely |
| Can a program seek and overwrite? | On a disk, yes: a file is packed in pieces of 4K, each on its own.  On a stream, no |

A driver in between was the other way to do it.  It would cost a task (there are 16), a second copy of every byte, and a
server that has to wait for another server, which the kernel's rules forbid.

---

### **2. The codec**

LZSS over a 4K buffer: a byte of eight flags, then for each either a byte as it is, or a match of two bytes, 12 bits of place
and 4 of length (3 to 17; 18 to 273 takes a byte more).  **The place is where it is in the buffer, not how far back**, so
neither side subtracts: the unpacker makes the address with an `and` and an `ora`.  A piece that doesn't get smaller is kept
as it is.

| | Ratio | Packing, cycles a byte | Unpacking | At 3.58 MHz: packs, unpacks |
| :-- | --: | --: | --: | --: |
| Prose | 1.41 | 107 | 42.5 | 33K/s, 84K/s |
| C | 2.01 | 81 | 34.7 | 44K/s, 103K/s |
| Assembly | 2.76 | 64 | 29.6 | 56K/s, 121K/s |
| The paged ROM's code | 1.73 | 95 | 35.0 | 37K/s, 102K/s |

(A 2.0A at 7.16 MHz: twice that.)  The same buffer does both forms: a disk's piece starts with it empty, a stream goes round it.

**Why not `.lz4`**, which a PC's tools read: with the same one look at each place it was worse on nearly everything (prose
1.37 against 1.49, assembly 2.36 against 2.60, on a wider set of files), and slower to write out.  The PC gets a small tool
of ours instead.  **Why not gzip's**: it packs better (prose 2.13), but wants bit-by-bit Huffman codes, several times the
work, and speed was the request.

---

### **3. What it gains**

Worked out; one after the other, packing then sending, so a line that sends while the CPU packs does better.

| | Now | Prose | Assembly |
| :-- | --: | --: | --: |
| Serial, 9600 | 900/s | 1,220/s | 2,380/s |
| Serial, 115200, a 1.8 board | 6,750/s | 7,400/s | 14,000/s |
| Serial, 115200, a 2.0A | 7,000/s | 8,600/s | 16,500/s |
| SD card, reading, a 1.8 board | 15K/s | 17K/s | 31K/s |
| SD card, reading, a 2.0A | 70K/s | **62K/s** | 107K/s |
| SD card, writing, a 2.0A | 40K/s | **31K/s** | 56K/s |

* **On a slow line it always pays**, most at 9600.
* **On a 2.0A's SD card, prose gets slower**, and a card has gigabytes to spare.  There it's a choice, not a default.
* **On the RAM disks and the ROM disk it's about room**: 256K, 512K, and a ROM disk with 13K free.

The ROM disk's files, packed by the PC (which can search longer), in its 1K clusters:

| | Files | Now | Compressed | Saved |
| :-- | --: | --: | --: | --: |
| `/lib` but `man`'s, and the documents | 85 | 369K | 243K | 126K |
| Programs | 63 | 293K | 233K | 60K |
| `man`'s text | 1 | 43K | 37K | 6K |

* **`man`'s text gains least**: it's already packed two letters to one (78.7K in 43.7K).  Taking that out and using this alone
  would make it bigger (49K), so `man` keeps its own packing and the file is compressed as well.
* **Programs** stay as they are: unpacking 2.4K costs some 24 ms at 3.58 MHz, on a start of 50.

---

### **4. The bit**

* **`O_COMPRESS` = `$20`** in `OPEN`'s and `CREATE`'s mode.
* **`COMPRESS`**, a call, does the same to an fd that's open already, and undoes it: a filter's input and output are opened by
  the shell, so `O_COMPRESS` alone can't make them streams.  (Found as step 1 was built.)
* **`QT_COMPRESS` = `$20`** in the qid type a server answers an open with: *I place pieces*.
* **`DM_COMPRESS` = `$20`** in the mode's high byte (`STAT`, `WSTAT`, `CREATE`): the file's mark on a disk, and a folder's.
* The channel's qid type keeps the bit; `FSTAT` and `/proc/N/fd` show it.

| Opened | The server answers | So the file is |
| :-- | :-- | :-- |
| A marked file, any mode | `QT_COMPRESS` | **In pieces**: seeks, overwrites and lengths all work |
| `CREATE` with `O_COMPRESS`, or in a marked folder | `QT_COMPRESS` | The same, and marked |
| On `/pc`: one read, or one written anew (section 5) | `QT_COMPRESS` and `QT_EITHER` | In pieces on the line, an ordinary file on the PC |
| `OPEN` with `O_COMPRESS` and `O_TRUNC`, or to write an empty file | `QT_COMPRESS` | The same: a file emptied so is marked, as `CREATE` marks it (not while something has it open) |
| `O_COMPRESS`, to write a file with something in it, not marked and not emptied | Nothing | **Not opened**: `E_INVAL`, and the file as it was (step 5; a stream there would be written over its start) |
| `O_COMPRESS`, on anything else (`/dev/ser`, a pipe, a file that isn't marked, to read it) | Nothing | **A stream**: read or written from start to end |

A server that knows nothing of this never sees anything new, so no other driver changes.

---

### **5. Pieces**

**Between the kernel and a server**, piece *n* is at offset *n* x 4096 of the file, however long it is packed: a `READ` with
`RF_PACKED` from there on gives its packed bytes, at most 512 a request, and with them its form (`RQ_PERM`: packed or not, and
its blocks of 512) and its length unpacked (`RQ_COUNT`).  A server may do a part of a block (`RQ_DONE`): the rest is asked for next.

A piece is written with `WRITE`s of `RF_PACKED`: 512 bytes each, in order, from offset *n* x 4096 on, each with the piece's form and
its length.  The last one makes it the file's.  A piece of zeros is one request, with no bytes of its own.

**In the kernel** (`kernel/pieces.s`, BIOS page 11): a shared bank for each compressed file, from its first `READ` or `WRITE` to its
last close: the piece in hand (4K), and its packed bytes.  Every channel open on the file, whoever's, has the same bank (it's found by
the file's device, instance and qid), so a reader sees what a writer has written, and two writers don't undo each other.  A `STAT`,
which opens the file too, takes none; its length counts what's in the bank.

A write changes the piece in the bank; it's packed and written when another piece is wanted, or at a writer's close.  It's packed
only if that takes 6 blocks or fewer (3K, what the bank has room for beside the piece and the packer's table) and fewer than it has
plain.  Else it's written as it is.

* **So up to 4K is kept back until the close**, where a card now keeps back 512 bytes.
* **A `WRITE` of 0 bytes writes it now.**  A program that has to know (HyBase) uses that.  It says an error of an earlier `WRITE` too, and
  that's then done with (step 6).
* **An error in writing a piece** (a full disk) is the `WRITE`'s that sent it, and every one's after it till one of 0 bytes, or a writer closes, whose
  `CLOSE` has it too.  What was in the bank is dropped, and the file is as it was.
* **A length set shorter** is the server's work; **longer**, the kernel's: it writes a zero at the new end.
* A line added to a log, opened and closed each time, costs a piece unpacked and packed: about 0.2 s at 3.58 MHz.

**On the disk** (`hfs/packed.s`; `HYDRAFS.md` has the bytes): the file's length in its entry is its real one, so `ls`, `EOF` and
seeks from the end need nothing.  The packed pieces lie in the file's clusters, each from a new 512-byte block, with a map: 4
bytes a piece, its first block and its form.  A piece of zeros has no block.  A file of 4K or less has no map.

* **The map is at places known beforehand**: blocks 0, 128, 256 ... of the file, a block for each 128 pieces.  So a piece is found
  with no search, however long the file, and the map never moves as the file grows.  (A block kept so and not needed yet: one
  in 128.)

* **A piece written again goes to a free place, and then its map entry is changed**, one block.  So if the power goes, the old
  piece or the new one is there, whole.
* **The free places** are worked out from the map when a file is first overwritten; nothing more is kept on the disk.  A piece goes
  in the *region* (128 blocks, the first one the map's) that the last one did, or the next; a new one starts at the end when fewer
  than about one block in eight is free.  A file of one piece is at block 0 or at block 8, whichever the old one isn't.
* **A file cut shorter** keeps its clusters up to the last region with a piece in it.
* **A disk with a marked file is version 3**, which an older HydraOS refuses, rather than showing packed bytes as the file.
* **No limit but HydraFS's own**, 4 GB.  (A map with byte lengths would have made it 32 MB.)

**Measured**: text read from a card, 512 bytes a `READ`, unpacking and all: 99 cycles a byte on a 1.8 board, 65 on a
2.0A (36K/s and 109K/s).  A plain file's budget is 290 and 110: fewer blocks come from the card.
Text written, 512 a `WRITE`: 259 cycles a byte on a 1.8 board, 159 on a 2.0A (14K/s and 45K/s).

**On `/pc`** (step 4) the file on the PC is an ordinary one, and its pieces are packed for the line alone: by the PC tool
(`hydra-os/pc/lib/pcfs.js`) as it's read, by the kernel as it's written.  The Hydra's attach says it can (a bit, `PACKS`), and the PC
tool answers an open with `QT_COMPRESS`; so with an old PC tool, or an old Hydra, files go as they did.

* **Which files**: one opened to be read, if it's longer than 256 bytes; one made or emptied by an open to write (`>`, `cp`).
  **Not** one added to (`>>`) or changed in its middle (`O_RDWR`): a few bytes there would send 4K again, and would reach the PC
  only at the close.  So a log's lines, and a database's pages, are on the PC as each `WRITE` ends.  While a file is open for writing,
  all who open it go the way its writer does, so each sees what the others have written.
* **`QT_EITHER` = `$10`** beside `QT_COMPRESS` says that the server takes plain `READ`s and `WRITE`s of the file too.  With no shared bank
  free, the file goes plain, and nothing fails.  And `COMPRESS` on such a file makes it plain first, so `compress <big >/pc/big.hz`
  leaves a stream there.
* **The file may change on the PC**: at the end of what it knew, a `READ` asks how long the file is now, and one from its start gets
  the first piece again.
* **A frame** has 128 bytes of a piece, as any.  A read's answer has the piece's form where the qid type goes, and its length before
  the bytes; zeros after the last of a piece's bytes aren't sent, and nor are the parts of its last block with nothing in them.
* **A bank for each file read or written**, as a disk's: 8K of shared RAM.

**Measured** (the emulator; 30,000 bytes of assembly, and 6,000 that don't pack), seconds, before and now:

| | 1.8 board, 9600 | 1.8 board, 115200 | 2.0A, 115200 |
| :-- | --: | --: | --: |
| Text read | 49.5, **18.4** | 10.0, **4.5** | 5.4, **2.4** |
| Text written | 54.9, **25.8** | 10.2, **6.3** | 7.1, **4.0** |
| Noise read | 10.3, 10.7 | 2.1, 2.3 | 1.2, 1.3 |
| Noise written | 11.3, 12.0 | 2.1, 2.6 | 1.5, 1.7 |

(Written, text packs less: the kernel's packer looks at one place for a match, the PC's at all of them.)

---

### **6. Streams**

As built (`kernel/pack.s` on BIOS page 10; `base/tools/pack.js` and `hydra-os/pc/compress.js` on the PC):

| | |
| :-- | :-- |
| The head | `HZP` and a 1 |
| A record's head, 6 bytes | Its plain length (1 to 1,024); its packed length (bit 15: the bytes are plain); a CRC-16 of the whole stream so far |
| Its bytes | Section 2's codec, in a 4K ring that goes round; a record never runs over the ring's end |
| The end | A record of no bytes |

Matches reach back through earlier records, so small ones pack nearly as well (256 bytes at a time lost 4 to 9% when measured, with
LZ4); each still costs its 6 bytes, so `compress` gathers what comes for a moment (0.2 s at most) before it writes.

* **Every `WRITE` is sent at once.**  Nothing is held back, so it suits a conversation as well as a file.
* **The end is in the stream**, so a reader on the serial port, which has no end of file, knows it's done.
* **A bad check is `E_IO`** at that record: the raw serial line has no check of its own.
* `FD_WAIT` looks in the bank too: bytes already unpacked are ready, though the server has nothing new.
* **The channel is what's compressed**, so every fd that shares it is.  A program that turned it on with `COMPRESS` and ends, or
  is killed, has its stream ended for it.
* **Nothing past the end mark is read**, so plain bytes, or another stream, can follow.
* **Its cost**, a write or read call with the CRC and the copies: 133 cycles a byte to pack code, 285 to write it to a pipe and read
  it back; that is 27K/s and 54K/s packing on the two boards.  One byte written and read: 18,000 cycles, 5 ms on a 1.8 board.

---

### **7. What people type**

| | |
| :-- | :-- |
| `compress notes.txt` | The file marked and packed; `compress -d` undoes it |
| `compress /sd/0/old` | A folder: all that's in it, and all that's put there later; `compress -d` undoes that too |
| `compress <big >/dev/ser` | With no names, a filter: a stream out; `compress -d` a stream in |
| `bind -z /dev/ser /dev/zser` | Whatever's opened by that name is compressed, for programs that know nothing of it |
| `cp big /pc` | Packed on the line, by itself; the PC has an ordinary file |
| `ls -l` | A `z` by a compressed file, and by a marked folder (`-zrw-rw-rw-`, `dzrwxrwxrwx`); its real length |

As built (step 3): `compress NAME` copies the file to `compress.tmp` beside it, and that takes its name; one that's compressed already is
left as it is, and nothing is said.  A **marked folder** marks each folder made in it.  A file made in it (`CREATE`) is compressed, and a
plain one there written over by a `CREATE` becomes so, unless something has it open.  `O_TRUNC` (without `O_COMPRESS`), and a plain file renamed in the
folder, change nothing: a file is what it is till it's made again.  So in a marked folder `compress -d` of one file is refused.
A **stream kept in a compressed file** (one made elsewhere, copied to a marked folder) can't be unpacked by `compress -d <file`, as the
file's bytes come unpacked already: `compress` says so, and `cat file | compress -d` does it.

As built (step 5): **`bind -z` and `mount -z`** set a flag of the bind, `MCOMPRESS` (`$20`), and an `OPEN` or `CREATE` of a name found there is as
if with `O_COMPRESS`, no more and no less.  It's the member's: in a union, one bound without it is plain.

* **A folder bound so**: what's made or emptied by its names is compressed, and so is what's put in a folder made there.  A **plain file there can't
  be read** by that name (`E_INVAL`: it isn't a stream), nor added to; by its own name it can.  So it's for a folder of one's own, or a device.
* **A bind of a name that's compressed so is too**: `bind -z d /mnt; bind /mnt/x /y`.  `bind d /y` isn't: `d` itself is plain.
* `ns` and `/proc/N/ns` show `-z`; `lib/namespace` can have it; `NSINFO`'s flags have it.  A directory opened, `STAT` and `rm` go as ever.

| In | To open a file compressed | To bind so |
| :-- | :-- | :-- |
| rc | `cmd >/dev/zser`, by a name bound so | `bind -z`, `mount -z` |
| hylang | `(open path :write :compressed)`, after any mode | `(bind new old :compressed)`; `ns`'s entries have `:compressed` |
| HyForth | `w/o compressed create-file`: a word like `bin`, on any of the modes | `bind -z` |
| HyBASIC | `OPEN p FOR OUTPUT COMPRESSED AS #1`, after any mode (`COMPRESSED` is a keyword now) | `bind -z` |
| C | `fopen (p, "wz")`; `open (p, O_WRONLY \| O_CREAT \| O_TRUNC \| O_COMPRESS)` | `hy_bind (new, old, HY_MCOMPRESS)` |

C's `O_COMPRESS` is `$100`, not the kernel's `$20` (`HY_O_COMPRESS`), which is C's `O_TRUNC`.

On the PC: `hydrapc.js` serves `/pc` so, `hydrafs.js` reads and writes marked files, and a new `compress.js` does a stream.

---

### **8. HyBase**

**A database can be a compressed file**, as any other: `compress school.hdb` while it's closed, or `make` in a marked folder.  Nothing in its
format, its names or the languages changes, and `compress -d` makes it plain again.

| 5,000 records (*measured*, the emulator) | 2.0A plain | 2.0A compressed | 1.8 plain | 1.8 compressed |
| :-- | --: | --: | --: | --: |
| A value by its name | 15 ms | 57 ms | 49 ms | 178 ms |
| All of a table read through | 9.5 s | 11.7 s | 27 s | 28 s |
| A value changed | 56 ms | 335 ms | 217 ms | 1.1 s |
| A value in an index changed | 94 ms | 537 ms | 388 ms | 1.7 s |
| An index made | 45 s | 163 s | 184 s | some 500 s |

Its 512K take 256K of the card.  So it's for a database that's mostly read.  As built (step 6):

* **What the kernel keeps back is written before each `sync`** (a `WRITE` of no bytes; `db_flush`), so a save's pages, then its header, reach the
  card in that order.  *Tested*: the power cut after every block written, and with it half written, in 395 saves (9,122 cuts on a 2.0A): the
  database is what it was before the save or after it.  Without the `WRITE`, saves said to be done were lost.
* **A map's block written half** is as one of HydraFS's own.  One left with *nonsense* in it would lose the file, where a plain database's
  header has a checksum and the other one is used.
* **A change writes its pages in the file's order, and takes new ones together**: from pieces with half their pages free, and none beside the
  headers.  A page that leaves the cache takes the changed ones in its piece with it.  Before that, a value took 558 ms and an index 280 s.  The file
  may grow somewhat longer for it, in pages that are free.
* **On a full disk** any free page will do, wherever it is.  A header with no room to be written leaves the old one, which is certain, so the
  database goes on.
* **An error is done with once it's said to a `WRITE` of no bytes** (`pieces.s`), not only to a close: HyBase keeps its file open, and one change with
  no room for it had every change after it refused.

---

### **9. Steps**

1. **The bit and streams**: the codec on a BIOS page, `O_COMPRESS`, `COMPRESS`, `FD_WAIT`, the `compress` filter, `compress.js`.
   **Built, 29 December 2026.**
2. **Reading from a disk**: the mark, the map, `hydrafs.js`; the ROM disk's text compressed, `man`'s with it.  **Built, 29
   December 2026.**  Till step 3 a compressed file can be read, renamed and removed, and not written (`E_PERM`); the PC's
   `hydrafs.js` writes them (`put -z`, `import -z`, `compress`).
   Of the ROM disk's, the documents, the manual pages, the help and the assembler's include files are compressed (52K saved,
   of the 113K that all of /lib would).  The languages' libraries and what a shell reads as it starts aren't: HyForth's `hydra.fs` took more than its budget
   of 300 ticks on a 1.8 board.  (Since 31 December 2026 those that a program asks
   for are, `hydra.fs` too: [ROMSPACE.md](ROMSPACE.md).)
3. **Writing to a disk**: pieces written again, folders, `compress` on names, power cuts tried as HyBase's are.  **Built, 29 December
   2026.**  `fsck` counts a compressed file's clusters as any other's, and doesn't look in its pieces: the PC's `hydrafs.js check` does, and
   a damaged one is `E_IO` as it's read.
4. **`/pc`**, both ways.  **Built, 29 December 2026.**
5. **`bind -z`**, and the languages' open words.  **Built, 29 December 2026.**
6. **HyBase**.  **Built, 29 December 2026.**

Each is tested on both emulated boards before the next.  The books are the other session's: it's told what each step changes.

---

### **10. Risks**

* **Step 3 is the hard one**: HydraFS's writing is where a mistake loses files.  It has the most tests, and only marked files use
  the new code.
* **HydraFS's bank** is full (99%) with step 3's code.  The driver's first bank has 6K: `hfs/check.s` can go there.
* **hylang's fifth bank** (its files) has under 100 bytes left, and its RAM one.
* **An older HydraOS** can't read a disk once it has a marked file.
