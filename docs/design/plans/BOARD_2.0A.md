# HydraOS on the 2.0A board: the plan

*A plan, 2026-12-22: agreed the same day; each step says when it was built.*

What HydraOS needs to run on the 2.0A board: its new memory map first, then its clock, its time chip and the rest. The
documents already describe 2.0A as if this were done (`board/CHANGES-2.0A.md`, *Software*, lists what they assume), so
where this plan differs from them, they're corrected as its steps are built.

## What's different

| | 1.8D (what the software knows) | 2.0A |
| :-- | :-- | :-- |
| BIOS ROM | one 8K page at `$E000-$FFFF`, by `W` | `$F000-$FFFF` always page 0; a 4K page at `$E000-$EFFF`, by `W0-W6` |
| `W7` | nothing | slow mode: 3.58 MHz |
| CPU | 3.58 MHz | 7.16 MHz; the ACIA's, the YM2151's and slots 1-5's ports take 2 or 3 cycles |
| VIA | the CPU's clock | a steady 7.16 MHz |
| ACIA's clock | 1.790 MHz | 1.8432 MHz |
| RAM modules | 1-3 cards, a module each | 3 for each memory card, 15 at most |
| Shared RAM | four chips | one chip, on the card in memory slot 0 |
| Time chip | none (the code drives a DS1747 in U7) | an MCP7940N on the I2C bus, at `$6F` |
| `$FFF4` | not decoded | the switches |

What doesn't change: `$0000-$DFFF`, the I/O ports' addresses, `T`, `U`, `V`, the vector RAM, the paged ROM. The jump
table stays at `$F800`, so every program, module and SD card that runs now runs on 2.0A as it is, unless it counts
cycles.

## The BIOS ROM

### The sizes

Measured in reborn's build at cc3f7002 (Rockwell):

| Page now | Holds | Bytes | |
| :-- | :-- | --: | :-- |
| 0 | the core, the jump table, COMMON | 6,294 | the fixed 4K has room for 3,840 (`$FF00` up is I/O) |
| 1 | tasks, memory, semaphores, information, time | 7,087 | over 4K |
| 2 | files, environments | 4,824 | over 4K |
| 3 | namespaces, the loader | 3,983 | fits, 113 bytes left |
| 4 | POST, the debugger | 2,155 | fits |
| 5 | bank programs (`run.s`) | 4,760 | over 4K |

### A resident page

The core doesn't fit in the fixed 4K, and moving 2.5K of it to pages reached by far calls would slow common calls. So
**page 1 is the resident page**: `W`'s page is 1 whenever no far call is running, for programs and the kernel alike.
Pages 0 and 1 together are then the 8K that page 0 is now, at nearly the same addresses, and most of the core moves
with no change to its code.

* The documents have the reset stub write `stz W` and leave page 0 there. It becomes `lda #1`, `sta W`: page 1, full
  speed. The rule "everything outside the kernel runs with W = 0" becomes "with page 1".
* The other pages call the fixed page's routines with a plain `jsr`, 3 bytes for a far call's 17 and some 60 cycles
  less. `KCOPY` and `SCALL`, the most used, are there.

### The pages

As built (step 2):

| Page | Holds | Bytes |
| :-- | :-- | --: |
| 0, fixed | the reset entry, interrupts, the notes they send, the far call, the jump table and its stubs, the scheduler, `SCALL`, `KCALL` and `KCOPY`, `K_TRAP` | 3,402 of 3,840 |
| 1, resident | the boot, the bring-up console, the rest of notes, the small calls, the tasks' part of the core, `RUN`'s entry, the error texts | 2,906 of 4,093 |
| 2 | `task.s`, `sem.s` | 3,544 |
| 3 | `info.s`, `mem.s`, `time.s` (without the time chip) | 3,545 |
| 4 | `file.s` | 2,919 |
| 5 | `env.s`, `load.s` | 3,206 |
| 6 | `ns.s` | 2,682 |
| 7 | POST, the debugger; the time chip to come | 2,159 |
| 8 | `run.s`: `RUN`, the code cache | 2,273 |
| 9 | `run.s`: the loader | 2,678 |

* `base/tools/bankcheck.js` finds an instruction in one bank of a module that uses a label in another. It checks the
  kernel's pages too from here on: a `jsr` left over a new boundary is this work's likeliest mistake, and the linker
  doesn't notice it.
* Every page's last byte is its number, which `tools/biosimg.js` puts in. The fixed page's is at `$EFFF` when `W` = 0, and
  at `$FFFF` otherwise, which the vector RAM answers instead. The two bytes before it make the page's
  checksum 0; the fixed page's are at `$FEFE`.
* `BIOS_ACIA` stays at `$FDFE`. A new byte beside it, `BIOS_BOARD`, says which board the BIOS is for.

### Interrupts

Today every interrupt saves `W`, sets page 0 and puts `W` back, about 19 cycles of the 200 that interrupts may be off.
The path is all in the fixed page now, so it needn't touch `W`: only a task switch saves it. That needs one rule: the
calls an irq entry may make (`WAKE`, `NOTE_QUEUE` and their like: `api.def` says which) are in the fixed page, whole.
The build checks it (`bankcheck`: page 0 uses nothing of another page, but where a line says why it may).

### The far call and W7

Every write of `W` keeps bit 7, some 5 cycles more in a far call. The scheduler's frame holds all of `W`, so
**slow mode is each task's own**, with no work at a switch: a task that must run at 3.58 MHz does, and the others keep
7.16 MHz. A driver called by a slow task runs slowly for that call.

* A new call, `SPEED`: `.A` = 0 fast, 1 slow, or ask. It's in the fixed page, so no far call puts the old speed back.
* A program started by a slow task starts slow, and `speed slow PROGRAM` at rc runs one so.

### One kernel for both boards

The 1.8D image can be made from the same link: each of its 8K pages is a 4K page with a copy of the fixed page after
it. Writing `W` then changes `$E000-$EFFF` and nothing that can be seen above it, which is what 2.0A's hardware does. So
there's one kernel layout and no copies of COMMON in the source, 1.8D's 16 pages are enough for the ten above, and **the
new layout can be tried on the board in use now**, before a 2.0A board exists.

`BIOS_BOARD` tells the drivers which board they're on, as `BIOS_ACIA` tells them the serial chip, so the paged ROM is
the same for both. The BIOS images are four: each board's, for each serial chip.

## The rest

* **Timing.** `CPU_CLOCK_MULT` splits in two: the VIA's clock (the tick, timer 2's serial pacing) and the CPU's (delay
  loops). What uses them: `layout.inc`'s tick, `serial.inc`'s rates, `cons.s`'s wait, the I2C speed (`gpio.inc`), the
  YM2151's timeout (`snd.s`), the SPI pad (`storage.s`). Drivers choose theirs by `BIOS_BOARD`.
* **The time chip.** `RTC` reads and writes the MCP7940N in one I2C transfer. kdev converts its registers. Task F gets
  its RAM to `$7FFF`. On a 1.8D board, `RTC` says `E_NODEV` with no chip there.
* **Memory.** The kernel already counts 15 modules. POST and `free` are checked with 3, 7, 11 and 15. POST's `W` test
  covers `W0-W6` on 2.0A.
* **The hardware test** is a prebuilt image from `old/`, which is frozen. Its source moves to `base/hwtest`, built with
  the rest, and then learns 2.0A: the memory slots' contacts, the 4K pages, both speeds, the time chip.
* **SPI by the shift register** is a speed-up, not needed to run: bit-banging works on 2.0A. It comes last.
* **The emulator** has a `--board` option, `2.0A` or `1.8D`. Its cycle count becomes the VIA's 7.16 MHz clock on 2.0A,
  so a slow port's access costs one or two extra counts by the count's parity, and slow mode two for each cycle. The
  WebAssembly core, the JavaScript one and danlang's each need the pages, `W7` and the clock; `i2c.js` and `i2c.dl` get
  the time chip.

## The steps

Each ends with the whole test suite green, and is committed on V2.0A.

1. **Bring the branch up to date.** Merge reborn into V2.0A: the two consoles, the boot script, 9P and events are
   missing here, and they change the drivers this work touches. Ten documents conflict; no source does.  *Done 2026-12-22:*
   *all 18 of the base's tests and HydraOS's 442 pass.*
2. **The new layout, on 1.8D.** The kernel in 4K pages with the resident page, the 1.8D image made from it, the new
   interrupt path, `bankcheck` on the kernel. The emulator is unchanged, so every test compares like with like.
   *Then it's tried on your board: the first real proof.*  *Done 2026-12-22:*
   *all 18 of the base's tests and HydraOS's 442 pass, two of them changed to expect `W` = 1 and a kernel routine*
   *now at `$F000`. No budget is missed. The longest time with interrupts off in the suite is 190 cycles, from 199.*
   *Tried on the board 2026-12-26, with the steps after it: it starts, and passes the hardware test.*
3. **The emulator's 2.0A.** `--board 2.0A`: the fixed page, `W0-W7`, the clocks and slow ports, `$FFF4`, 15 modules, the
   MCP7940N. In all three cores.  *Done 2026-12-22: the cycles agree with U29's fuse map, tick for tick; random programs*
   *give the same registers, memory and cycles in the JavaScript and WebAssembly cores, and the same cycles and devices*
   *in danlang's (`reborn/sim/tools/boardcheck.js`). HydraOS boots on it as it is, its pages laid out for the board, its*
   *clock twice as fast until step 4. 1.8D is still the default: all 18*
   *of the base's tests and HydraOS's 442 pass on it.*
4. **2.0A boots.** The 2.0A images, `BIOS_BOARD`, the timing split, POST. The suite runs for both boards from here on.
   *Done 2026-12-22: the kernel is built for each board from one source, every address the same (the build checks it),*
   *and one paged ROM serves both. The images: `bios_wdc.bin` and `bios_rockwell.bin` are 2.0A's, `bios18_wdc.bin` and*
   *`bios18_rockwell.bin` 1.8D's. All 445 tests pass on 1.8D, and 437 on 2.0A; the other 8 read the time, and are*
   *skipped there until step 5. A few cycle budgets are a little larger on 2.0A, each with its reason in the tests. The*
   *longest time with interrupts off is 192 cycles. Left for later steps: the pages' checksums (7), and slow mode's calls (6).*
5. **The time chip**, and task F's RAM.  *Done 2026-12-22: `RTC` is the same code on both boards (`kernel/rtc.s`), and*
   *kdev sets the clock from the chip and writes it with the time. Once `/dev/i2c` is there, only kdev may call it.*
   *`date trim N` corrects the chip's rate. The code for a DS1747 in U7 is gone, from the emulator too. All 446 tests pass on each board,*
   *none skipped.*
6. **Slow mode:** `SPEED`, rc's `speed`, the C, HyForth, hylang and BASIC names for it.  *Done 2026-12-22: C has*
   *`hy_speed`, hylang `speed` and HyForth `slow`, `fast` and `slow?` (their `proc` libraries), BASIC `SPEED$`. A 1.8D*
   *takes the same calls and always answers slow. The time with interrupts off is counted in real time against a*
   *1.8D's 200 cycles, so a stretch in slow mode counts half: 192 at most. All 448 tests*
   *pass on each board, one of Dingus Quest Zero's in slow mode: at its turn pace a step can end on a 2.0A before a line*
   *typed to stop it is read.*
7. **The hardware test** for 2.0A.  *Done 2026-12-23: its source is in `base/hwtest` (first moved so that it assembled to*
   *the same bytes), and one image tests either board. Each 4K page of the BIOS ROM has a checksum of its own, 0, so the*
   *paged ROM has no table of them. The memory's lines are named by the memory slots' contacts, the clock test times both*
   *speeds, a slow port's wait and slot 0, and the I2C test checks the time chip. It was tried in the emulator with*
   *some thirty faults put in, one at a time. A stuck `W0-W3` stops the kernel before the test can start.*
   *All 454 tests pass on each board.*
8. **SPI by the shift register**, in the emulator and the storage driver.  *Done 2026-12-23: the SD cards use it on a 2.0A,*
   *each tried with it as it starts (its CSD read again and compared) and left bit-banged if it won't take it. A card's*
   *block is read at 24 cycles a byte, for 132 bit-banged; a card's data reaches a program at some 98 cycles a byte, for*
   *225 on a 1.8D. The loops' waits are from the W65C22's datasheet, and the emulator's times are too, with U47 checked against*
   *its fuse map: a real board has yet to prove them. `/dev/spi` stays bit-banged: it sends and receives at once.*
   *All 455 tests pass on each board.*
9. **The documents and books:** what turned out otherwise, the cycle counts and captures made again, the PDFs.
   *Done 2026-12-24: the emulator's default board, the tests' and the books' is a 2.0A now (`--board 1.8D` for the other),*
   *and `--rtc unset` starts it as a new board, its time chip not set. All 970 of the four books' examples were run again on*
   *it, and their pictures, the monitor's session and the twenty benchmarks (every language takes 48% of its time on a*
   *1.8D). `manual/tools/check.js -j N` runs the examples many at a time: 45 seconds for all.*

Steps 1-4 are the new memory map. A 2.0A board could be brought up after step 4, but step 7 is worth having first: it's
what finds a bad joint.

## Risks

* **The fixed page fills up.** It starts with some 700 bytes free. Whatever grows there later has page 1 to go to.
* **Pages split across a busy path.** `task.s` and `mem.s`, or `load.s` and `ns.s`, may call each other often enough to
  slow `SPAWN` or `OPEN`. The suite's budgets measure them in step 2, and the division can change then.
* **The emulator is the only 2.0A** until a board is built. Its clock follows U29's equations (`board/gal/clk.pld`),
  checked against `verify.js`'s model of them, but signal timing stays unproved.

## Decided

The user's answers, 2026-12-22:

1. **1.8D stays in this branch:** a build option, and a second run of the tests.
2. **Slow mode is each task's own**, not the whole machine's.
