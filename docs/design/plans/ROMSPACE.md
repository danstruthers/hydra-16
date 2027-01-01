## **Room in the paged ROM**

*Built* (31 December 2026), all but section 6, which says why the rest was left.  The system's three chips (U31, U32, U34) had
95 of their 96 banks in use, and a fourth chip was the other way to get room.

**In short:**

* **78 of the 96 banks are used now**, so no fourth system chip is needed yet.  (79 by what's below, and one more since, as Gold
  Digger's work compressed `harn.fs`.)
* **What was in the ROM several times is there once**: the tools' library, the browsers, math's copies.
* **Nothing a user types has changed.**

---

### **1. What it saved**

| What | Banks | What it costs |
| :-- | --: | :-- |
| `toollib` a module, not a copy in each tool (158K less on the ROM disk) | 9 | A look through the module list as each tool starts |
| More files compressed on the ROM disk (some 50K less) | 3 | Some 10 ms for each K, as one's opened (3.58 MHz) |
| `unpack` no longer has a bank to itself | 1 | - |
| `math`: two banks, not three | 1 | A complex argument's function some 100 cycles more a call between banks |
| `surf` and `textsurf` one program | 2 | `textsurf` has 8K more of its task's RAM, and starts some 50 ms later |

---

### **2. `toollib`, once**

46 programs had a copy of `base/sdk/asm/toollib.s`, 2.8K each, much of it routines the tool never called.

* **The module** is `hydra-os/modules/toollib`: the same source, linked at `$D000` of whatever bank has room there, with a table of
  its entries at `$D030` (`base/sdk/asm/toolrom.inc`).
* **A tool of `/rom/bin`** is assembled with `TL_ROM`: its `tl_start` finds the module by its name, puts its bank at `$A000`, and from
  then on each `jsr tl_puts` goes straight to it.  No call between banks is slower than it was.
* **It has no RAM of its own.**  Its variables are the first 73 bytes of the tool's zero page, and its buffers the tool's.
* **A program built elsewhere** (the SDK's samples, `as` on the Hydra, a system without the module) still gets its own copy by including
  `toollib.s`, but only of the routines it calls: each is under `.ifref`.  `as` has `.ifref` and `.ifnref` for that.

**Rules for changing it:**

* A new entry goes at the table's **end**, and none ever moves: a tool runs only on a ROM whose table it knows.
* A tool that calls a routine before `tl_start`, or never calls `tl_start`, begins with `TL_OPEN` (`head`, `tail`, `seq` and `test` do).
  Without it the call goes to whatever is at `$A000`.

### **3. More files compressed**

`edit`, `more`, `diff`, `grep` and `calc`, and the languages' libraries that a program asks for (`romfs/romfs.txt`, `.compress`), but not
HyForth's `hydra.fs`: it's the one asked for most, and its 16K would take 1.8 s to load and not 1.4.  What a
shell or a language reads as it starts isn't compressed, so they start as soon as they did.

**A compressed file needs a bank of shared RAM while it's read.**  So the shared RAM disk leaves the last four free: `start 128` on it
is refused, and 124 (992K) is the most, unless its banks are asked for by number (`start 128 0x80-0xFF`).  With those taken too, a
compressed program can't start ("out of memory").

### **4. `math` in two banks**

Its third bank had the functions of a complex argument, with a third copy of the registers' and the tower's code.

* They're in the second bank now, with `TRIG` and `ATAN`, and use that bank's copy of the registers.
* The tower's operations and the rounding are called in the first bank, by the same names (`mtfar.inc`: `NM_FAR`).
* **A number's address passed to the first bank must be in RAM.**  The second bank's read-only data isn't there in the first, so the
  constants (0, 1, 1/2 ...) are copied to RAM as a complex call begins.
* `MATH` leaves out what only `numbers` uses.

### **5. `surf` and `textsurf`, one program**

They were assembled from the same sources twice, two banks each, 18K of it the same.

* The program is `modules/surf`.  `drawn` is 1 when it's `surf`, and is looked at where the two differ.
* `far.inc`'s `OFSURF` and `OFTEXT` are calls that do nothing for the other one, so most places have no test at all.
* **`modules/textsurf`** is 186 bytes: a task's start.  It has the name (`ps`, `mods`), and in its header as much RAM as `surf`; it copies
  `surf`'s data and goes to its `main_text`.
* The IDML libraries' calls are by stubs in RAM, 3 bytes a call and not 20, which is what made it fit.
* **Room left**: 424 bytes in its first bank and 160 in its second.  The next thing added to either browser will need a third bank.

---

### **6. What was left as it is**

* **The drivers' server library** (`srvlib.s`, 2K in each of six drivers).  Shared, it would free no bank: each driver is in the top
  of a bank it shares already.  And every read and write of a file would go through a call between banks.
* **`numbers`' and `math`'s copies of the registers' code.**  They were made for speed ([NUMSPEED.md](NUMSPEED.md)).
* **A fourth system chip**, and dq0's banks to a fifth: only when there's no room again.  Every socket is decoded already, so it's a
  change to the image builder, dq0's bank numbers, the tests and the books, not to the board.
