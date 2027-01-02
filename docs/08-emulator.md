# 8. The emulator and the PC tools

You can do everything in this book without a board: the **emulator** runs the Hydra-16 cycle by cycle on a PC, with the
same ROM images the board runs.  It's what the tests run on, and what the system was developed in.  This chapter is the
emulator (in a terminal and in a browser), the build, the tests, and the PC's tools for the real board: the PC tool
(a terminal and `/pc`), a 9P client, card images, and writing a card.

Everything here needs **Node.js 18 or later**; building the ROMs needs **cc65** too.

## Contents

1. [Running it](#running-it)
2. [The keys](#the-keys)
3. [The options](#the-options)
4. [The monitor](#the-monitor)
5. [Debugging a program](#debugging-a-program)
6. [The screen and the sound](#the-screen-and-the-sound)
7. [In a browser](#in-a-browser)
8. [What's modelled](#whats-modelled)
9. [Building the ROMs](#building-the-roms)
10. [The tests](#the-tests)
11. [The benchmarks](#the-benchmarks)
12. [The PC tools](#the-pc-tools)
13. [The emulator in danlang](#the-emulator-in-danlang)

---

## Running it

From `hydra-os/` (HydraOS) or `base/` (the base alone):

```
$ node sim/run.js -i
```

boots the system's images (`bin/bios_rockwell.bin`, or `bios_wdc.bin` with `--acia wdc`: [a 2.0A board's](#the-two-boards), `bin/prom*.bin` and `bin/gamerom.bin`) in **real time**, with your terminal as the Hydra's serial
console.  Without `-i`, it runs for a while (30 million cycles: some 4.2 s of the Hydra's time at 7.16 MHz, as fast
as the PC can) and **reports**: the console's output, each task's state, the longest stretches with interrupts off,
the stacks' depths, and the last instructions run.

```
$ node sim/run.js --cycles 30000000 --input '\pls /rom\r'
```

runs for 30 million cycles, typing `ls /rom` and Enter once the system's up, then reports.  `--input`'s text takes `\r`
(Enter), `\t` (Tab), `\p` (what follows waits for the system's prompt: a shell's, a language's) and `\w` (a pause of 4
million cycles, 2 million on a 1.8D board).  A `\p` first lets the console start, which loses what's typed before it.  So a
whole session can be scripted; the examples in this book were captured this way.

A system of your own tells the emulator its prompt ([an operating system of your
own](09-programming/your-own-os.md#running-and-testing-it)).

`hydra-os/sim/run.js` is the base's (`base/sim/run.js`) run with HydraOS's folder, plus `/pc`.

---

## The keys

With `-i`, **Ctrl-A** and a key are the emulator's:

| Keys | What they do |
| :--- | :----------- |
| Ctrl-A x | Quit |
| Ctrl-A r | The reset button |
| Ctrl-A s | Show the state (the tasks, the registers) |
| Ctrl-A b | Stop, and the [monitor](#the-monitor) |
| Ctrl-A v | Show the Vera X's screen as text |
| Ctrl-A p | Save the Vera X's screen as a PNG |
| Ctrl-A h | Help |

Every other key goes to the Hydra.  The terminal's size is told to the Hydra as the PC tool tells it, and again as the
window changes.

---

## The options

| Option | What it does |
| :----- | :----------- |
| `-i`, `--interactive` | The terminal is the serial console, in real time |
| `--win32-input` | With `-i`: Windows Terminal's win32-input-mode, as the PC tool's, so Ctrl-Tab and Ctrl-Shift-Tab reach the Hydra (once Windows Terminal's own binding for them is gone) |
| `--speed N` | With `-i`: N times real time (0: as fast as it goes) |
| `--cycles N` | Stop at cycle N (default 30,000,000; with `-i`, never) |
| `--input TEXT` | Keys to type (`\r` Enter, `\t` Tab, `\p` a wait for the prompt, `\w` a wait), one every 40,000 cycles from cycle 400,000 (half that on a 1.8D board); `--paste` as fast as the line goes |
| `--flow none` | A terminal with no flow control: the Hydra's XOFF and XON come out with its other bytes, and the keys go on (by default they're honoured, as a terminal set to XON/XOFF) |
| `--board B` | The board: `2.0A` (the default; `HYDRA_BOARD=B` in the environment sets it) or `1.8D`, [below](#the-two-boards) |
| `--rtc unset` | 2.0A: the time chip not set yet, as a new board's is (without it, it has the PC's time) |
| `--switches BB`, `--no-j5` | 2.0A: the switch register's byte, in hex (00: none closed); jumper J5 not fitted, so slot 0's ports are slow |
| `--clock MHz` | Another clock than the board's own, for a kernel at the wrong one: a 1.8D's is 3.579545, a 2.0A's 7.15909 (3.58 MHz while W7 is set) |
| `--acia wdc` | A WDC W65C51N in the serial port, and its BIOS ROM (`bin/bios_wdc.bin`; a 1.8D board's `bios18_wdc.bin`) |
| `--modules N` | RAM modules installed, 1 to 15 (default 3, memory slot 0's card alone, as on the board in use: 48 banks, 384K a task; `HYDRA_MODULES=N` in the environment sets the default) |
| `--seed N` | The power-up's random RAM and registers, repeatable |
| `--sd FILE` | A card image in SD device 0 (again for 1, 2 ...), read and written in the file itself.  With none, the system's own card (HydraOS's `bin/sdcard.img`), its writes kept in memory; `--no-sd`: no card |
| `--pc-dir DIR` | (HydraOS) `/pc` is the folder DIR: the emulator plays the PC tool's part.  `--pc-read-only`, `--pc-log`; `--pc-drives` in its place: all the PC's drives, `/pc/c`, `/pc/d` ... |
| `--pc-damage F,...` | (HydraOS) `/pc`'s frames damaged on the line, to try the resends: `qN` the Nth frame the Hydra sends, `rN` the Nth reply (a byte of its body with bit 6 flipped) |
| `--9p [HOST:]PORT` | (HydraOS, with `-i`) 9P: the PC tool's bridge played too, a 9P client (Linux's `mount -t 9p`) mounting the Hydra's files on TCP port PORT (localhost's; HOST another address: WSL 2's) once `exportfs &` is typed at the Hydra ([9P](04-drivers/serial.md#9p-the-pc-mounts-the-hydra)).  `--9p-log` lists the messages |
| `--grid` | (HydraOS, with `-i`) `/grid`: this PC fetches the grid's pages for the Hydra, as the PC tool does ([the grid](10-grid.md#grid-the-grid-as-files)); `--pc-log` lists its requests too |
| `--vera [V]` | A Vera X in slot 0 (its gateware version: 47.0.2 by default); `--vera-sd FILE` a card in its SD slot; `--vera-config MS` its start-up time |
| `--smc` | The Vera X's input controller, with a PS/2 keyboard and mouse; `--kbd TEXT` keys typed on it |
| `--screen` | After the report, the Vera X's text screen as text; `--frame-png FILE` the screen as a PNG |
| `--view [PORT]` | With `-i`: the Vera X's screen live in a browser (http://localhost:8016), its keys and mouse the controller's |
| `--sound [PORT]` | With `-i`: the sound in a browser (its Sound button); `--wav FILE` into a WAV file |
| `--fm-straight` | A board with the YM2151's left and right straight, not crossed as on a 2.0A and a 1.8D ([the quirks](02-hardware/quirks.md#the-ym2151s-left-and-right-swapped)) |
| `--bios FILE`, `--prom FILE` | Other images |
| `--trace N` | The last N instructions in the report (25) |
| `--trace-calls [L]` | Log each system call a program makes, by name, with its registers and what it gives back (L: only these calls or tasks) |
| `--break SPEC` | Stop before an instruction: a kernel label (`K_OPEN`), a module's (`rc:main`), `page:ADDR`, or `ADDR` |
| `--watch ADDR[:T]`, `--watch-read ADDR[:T]`, `--watch-pc ADDR` | Log each write (or read) of an address (hex, or a module's label, `MODULE:LABEL`), by any task or task T's; each time the PC reaches an address |
| `--log FILE` | The log's lines into a file |

The top of `base/sim/run.js` describes every option.

### The two boards

The emulator's Hydra is a 2.0A board: the BIOS ROM's 4K pages with page 0 fixed, the 7.16 MHz clock with its slow ports and
W7's slow mode, the serial chip's own crystal, the switch register, and the time chip on the I2C bus, set to the PC's
time.  The cycles it counts are the VIA's, 7.15909 million a second in either speed.

```
$ node sim/run.js -i --board 1.8D
```

runs a 1.8D board: 3.58 MHz, 8K BIOS pages, and no time chip or slow mode.  Each board boots its own BIOS
ROM (`bios_rockwell.bin` a 2.0A's, `bios18_rockwell.bin` a 1.8D's), and the same paged ROM.

---

## The monitor

**Ctrl-A b** (or a `--break` reached) stops the Hydra and gives a command line of the emulator's own:

| Command | What it does |
| :------ | :----------- |
| `c` | Continue |
| `n [N]` | The next N instructions, each shown (of more than 32, the last 4) |
| `r` | The registers |
| `t` | The tasks |
| `m ADDR [N] [T]` | N bytes (64) at ADDR, in task T's view (the running task's) |
| `b [SPEC]` | A break (none: the list) |
| `d N` | The Nth break gone |
| `w ADDR[:T]` | A write watch |
| `x` | Quit |

---

## Debugging a program

The emulator sees everything, so it's the easiest place to find a bug:

* **`--trace-calls`** logs every system call by name, its arguments (a string's text) and what it gave back: a program
  that fails with `not found` shows which `OPEN` failed and on what name.  `--trace-calls OPEN,t4` traces only `OPEN`,
  only task 4's.
* **`--break rc:main`** stops at a module's label (the build's label files name every routine), and the monitor steps
  from there.
* **`--watch`** catches whatever writes an address: a variable trampled, a bank register changed.
* On the Hydra itself, `db` does the same for a program's own code ([db](07-tools.md#db-the-debugger)).

---

## The screen and the sound

* **`--vera`** puts a Vera X in slot 0, and **`--smc`** its keyboard and mouse controller.
* **`-i --view`** shows the screen live at http://localhost:8016, its keys and mouse the controller's, while the
  terminal stays the serial console.  They're [two
  consoles](04-drivers/serial.md#two-consoles-the-serial-port-and-the-screen), each with its own shell: with `--smc` the
  screen's starts at once, and the serial port's when you press Enter; without it, both start at once, and only the
  serial port's can be typed at.
* **`-i --sound`** plays the sound in a browser (the same page as `--view`'s; press its Sound button), some 0.15 s
  behind: the YM2151 (a sample-exact port of ymfm, its left and right swapped as the board swaps them:
  [the quirks](02-hardware/quirks.md#the-ym2151s-left-and-right-swapped), the sound driver's `fmswap` swapping them
  back), and with `--vera` the PSG and the PCM.  **`--wav FILE`** records it.  **`--fm-straight`** is a board with
  the YM2151's sides straight (the browser page's Setup has it too): `echo fmswap off >/dev/sndctl` is for it.
* **`--screen`** prints the text screen after a run, and **`--frame-png FILE`** saves it.

```
$ node sim/run.js -i --vera --smc --view --sound
```

is the whole machine: open http://localhost:8016 for the screen and sound, and type in either window: each is a console of its own.

---

## In a browser

```
$ node sim/web.js
```

builds **`bin/hydra-16.html`**: one file holding the page, the emulator (in a Web Worker) and the ROM images, which
runs HydraOS in Chrome, Edge, Firefox or Safari with nothing installed and nothing sent anywhere, opened straight from
the disk.  `build.js` makes it too, after the images, and it's in Git with them (the same images make the same page:
it names them by their checksum, not the commit), so it's there ready made, with no Node.js.  `--serve` serves it
at http://localhost:8017.  `--class hybasic`, `--class hylang` and `--class hyforth` build a class's page, `bin/hydra-16-hybasic.html`, `bin/hydra-16-hylang.html` or `bin/hydra-16-hyforth.html`: the same, with the class's
card (`bin/sdcard-hybasic.img`: HyBASIC for its shell, `/bin/basic -l` in its `/lib/shell`, and no games; `bin/sdcard-hylang.img` and `bin/sdcard-hyforth.img`, the same with hylang and HyForth), and its setup and cards kept
in the browser apart from the other page's.  `build.js` makes it too.

* The serial console is a terminal in the page, with the Vera X's screen, a console of its own, beside it.  Click either to
  type there.  The screen's shell starts by itself, and the serial console's when you press Enter in it.  The serial
  console takes a keyboard layout's dead keys and an IME's text; a letter the Hydra's character set lacks is sent as its
  accent then the letter (an e with a tilde as `~e`), as a terminal without the letter shows it.
* Once you've clicked the screen, the Hydra's pointer goes to where your mouse is on it.  (`--view`'s page does the same.)
* **Setup** has the board (2.0A or 1.8D), the Vera X card, its keyboard and mouse, the clock chip, the memory cards, and SD cards: HydraOS's card
  as it starts, a new blank one, or an image loaded from the PC.  Cards are kept in the browser, and saved as image
  files.
* The page is one file, about 2.5 MB: copy it anywhere, or put it on a web server.

---

## What's modelled

The emulator (`base/sim/lib/machine.js` and its parts) is the board, cycle by cycle:

* the W65C02S, every instruction and its cycles;
* `T`, `U`, `V` and `W`, random at power-up as the latches are; each task's `$00`, `$01` and RAM;
* the clocks (2.0A's; a 1.8D's is one steady 3.58 MHz): the CPU and the memory at 7.16 MHz, or at 3.58 MHz with W7 set (slow mode); an access to `$FF10-$FFEF`
  taking one 3.58 MHz cycle (4 or 6 ticks of Y1's 14.32 MHz), but slot 0's ports, fast as with J5 fitted; the VIA
  counting a steady 7.16 MHz;
* the RAM window's task banks (only the modules installed, up to 15: `--modules N`; the rest float) and the shared
  banks;
* the paged ROM with its halves swapped and the board's crossed bank bits; the BIOS ROM's 4K pages (page 0 fixed at
  `$F000`, `W` picking `$E000`'s; a 1.8D's 8K ones); the switch register at `$FFF4`;
* the I/O ports and the system port; the interrupt lines, their priority and the vector RAM (`n ^ 7`);
* the VIA: its timers, port A's pins and CA1, I2C devices on PA0/PA1, SD cards and other devices on the SPI bus,
  bit-banged or, on a 2.0A, by its shift register through U47 (its modes 1, 2, 5 and 6: under timer 2 or the VIA's clock);
* the ACIA (Rockwell's, or `--acia wdc`), the YM2151 (its timers, its busy time, and with `--sound` its sound);
* the time chip, an MCP7940N on the I2C bus at `$6F` (its time, its RAM and its battery's bits; not its alarms or
  12-hour time); the reset button (Ctrl-A r);
* the Vera X: its registers, VRAM, the layers, sprites and collisions, the scan's timing and interrupts, FX, the PCM FIFO,
  the PSG, its SD card, and the input controller.

Not modelled: an indexed access's dummy cycles and the wait one would have at a slow port, the analog side (the audio path's filters, the serial line's levels), and DMA.

**The WebAssembly core.**  The CPU and the memory map run in WebAssembly (`base/sim/core65`, in Rust, the same cycle for
cycle as `cpu65c02.js`; built into `base/sim/lib/core65.js`, which is in Git), the devices in JavaScript.  The JavaScript
CPU runs instead when something only it has is wanted: `--watch-read`, a RAM or U7 fault a test asks for, a BIOS image
short of 128K, or `HYDRA_CORE=js` in the environment.  With the core the emulator runs some 90 MHz of the Hydra's
cycles on a busy program and 190 MHz on plain code, on a 2019 desktop; the JavaScript CPU alone, about half that.

---

## Building the ROMs

```
$ cd hydra-os
$ node build.js
```

builds the base first, then HydraOS: the BIOS ROM, one for each board and serial chip (`bin/bios_rockwell.bin` and
`bin/bios_wdc.bin` for a 2.0A board, `bin/bios18_rockwell.bin` and `bin/bios18_wdc.bin` for a 1.8D), the paged ROM's chips (`bin/prom0.bin` ..., and the game's `bin/gamerom.bin`: the same for all), the ROM
disk, the SD card's image (`bin/sdcard.img`) and each class's (`bin/sdcard-hybasic.img`, `bin/sdcard-hylang.img`, `bin/sdcard-hyforth.img`), the SDKs (`bin/sdk`), and a report of each part's size and room left.  It
needs cc65's `ca65`, `ld65`, `cc65`, `ar65` and `od65`, found in `$CC65_BIN`, `$CC65_HOME/bin`, on Windows in the
repository (`base/tools/cc65/win64_hydra`: cc65 with the project's four fixes; its README says how to build it
elsewhere), or on the PATH.  Rust is needed only to change the emulator's WebAssembly core: with `cargo` and its
`wasm32-unknown-unknown` target, the build makes `core65.js` again when the core's source has changed; without them,
it uses the one in Git.

| Command | What it builds |
| :------ | :------------- |
| `node build.js` | Everything, for either board (a BIOS ROM for each ACIA, Rockwell's and WDC's, on each) |
| `node build.js --acia wdc` | The same images, with `obj/` (the labels, the objects the tests use) the WDC build's, not the Rockwell's: `sim/test.js` then runs the tests on a W65C51N |
| `node build.js --both` | The whole build once for each chip, not the kernel alone: the check that nothing but the BIOS ROM depends on it |
| `node build.js --no-cache`, `--clean` | Every tool run, nothing kept; or the cache emptied first (every tool run, and kept) |
| `node build.js --quiet` | No progress, only what's wrong |
| `node build.js games` | Only what the games on the card are made of, on the last whole build (for a change in `games/`); the whole build if there's none, or a module of the paged ROM has changed |
| `node build.js prog DIR` | A program of your own: `DIR/*.s` (or `*.c`) into `DIR/NAME.hyx` ([programming](09-programming/README.md)) |
| `node ../base/build.js` | The base alone (from `hydra-os/`), or `node build.js` in `base/` |

The two boards' BIOS ROMs hold the same kernel, laid out in pages as each board has them, with the counts of its clock
(`BOARD`: `base/include/hw.inc`).  The drivers and programs are the same for both: what depends on the board asks the
BIOS (`BIOS_BOARD`, `$FDFF`).

**The cache.**  `ca65`'s, `cc65`'s and `od65`'s runs are kept in `obj/cache`, each by a hash of all it read, its flags
and the tool, so a run whose inputs are as they were isn't run again, and the runs a build is about to ask for are made
side by side, `HYDRA_BUILD_JOBS` at a time (the PC's cores).  What comes out is the same, byte for byte, as with every
tool run.  `HYDRA_BUILD_CACHE=0` turns it off; `HYDRA_BUILD_CACHE_MB` is its size (1024: the least recently used go
first as a build ends); `HYDRA_BUILD_CACHE_DEBUG=1` says each run that wasn't kept, and why.

A build that fails is noted in `obj/build.failed`, and `sim/test.js` then refuses to test the images it left (unless
`--build`) until a build succeeds.

The images in `bin/` are in Git, so the emulator and the chips need no toolchain.  A change to what's in them is
committed with them rebuilt.

---

## The tests

```
$ node sim/test.js
```

runs the base's tests and HydraOS's: each boots its own ROM image (the system's modules and a test module as init), runs,
and is judged on its output (`ok` and `not ok` lines, and `PASS`), its time budgets (the cycles between its marks), the
longest stretch with interrupts off, and its own checks.  They run as many at a time as the PC has cores.

| Command | What it does |
| :------ | :----------- |
| `node sim/test.js` | All of them |
| `node sim/test.js irq -v` | One test, with its output (`-v`: each test's output, and its `ok` lines).  A name that's no test's stops the run before it starts |
| `node sim/test.js --changed [REF]` | Only the tests what's changed since REF can affect (the files changed since REF's merge base with HEAD, committed or not, and the new ones, each mapped to its areas; a path no rule knows runs every test).  REF: `main`, else `HEAD~1` |
| `node sim/test.js --near AREA,...` | The tests of these areas, or of these names, as well as any named |
| `node sim/test.js --list` | What would run, and why, without running it |
| `node sim/test.js --tier report`, `--tier lead` | The checks in tiers, a step after another and one summary: `report` the tests a change can affect and their checks, before it's reported; `lead` the whole suite on both boards and the longer runs |
| `node sim/test.js --board 1.8D` | On a 1.8D board (2.0A if it isn't given; `HYDRA_BOARD=1.8D` does the same); `--board both`, on one and then the other |
| `node sim/test.js --build` | Build first |
| `node sim/test.js -j 1` | One at a time |
| `node sim/test.js --seed N` | The power-up's random RAM (1: the same each run) |
| `node sim/test.js --emulator FILE` | In another emulator, which the Node module FILE plugs in: danlang's ([below](#the-emulator-in-danlang)) |
| `node ../base/sim/boardcheck.js` | Not a test of the Hydra's software but of the emulator's 2.0A board: its cycles against U29's fuse map (`board/gal`), its ROM pages, the time chip, and random programs run in its two cores, on both boards, with the same result.  `--emulator FILE`: in another emulator too |
| `node sim/test.js --modules 2` | Every test's machine with two RAM modules, not three (`HYDRA_MODULES=2` does the same, for the soaks too); a test that sets its own still has its own |

The tests are in suites: `base/tests/tests.js`'s, HydraOS's `hydra-os/tests/suites/*.js`, with their helpers in
`hydra-os/tests/lib`, and the games' (`games/dq0/tests`); `hydra-os/tests/tests.js` is their index, and `hydra-os/tests/areas.js` the table `--changed` and
`--near` choose by.  HyForth's (the Forth 2012 suite), hylang's (danlang's suite) and HyBASIC's suites run among them.

**Budgets and trends.**  A budget with a maximum fails its test when it's passed, as the longest stretch with interrupts
off does past 200 cycles.  A budget marked `trend: true` never fails: its measure is kept in
`games/dq0/tests/trends.json`, and a rise of more than 5% over it is noted in the test's report and after the tests.
`node ../games/dq0/tools/trends.js` shows each measure beside its trend, and `--update [NAME ...]` takes the measures as they are
now.

**What a run leaves.**  `obj/testtimes.json` is each test's time (the next run starts the longest first), and
`obj/imgcache` the tests' ROM images (the newest 64), made again only when what's in them changes.  `TRANSCRIPTS=DIR`
saves each test's screen, the bytes the serial line sent, in `DIR/NAME.txt`; `node ../games/dq0/tools/sentdiff.js BEFORE AFTER
[NAME ...]` compares two such folders sentence by sentence, the known noise told apart (`--noise FILE`:
`games/dq0/tests/noise.txt` by default).

**The guards.**  Every test runs with the bank window guarded (`hydra-os/sim/lib/guards.js`): an instruction fetched
from `$8000`-`$9FFF` where no code is (a program's code linked there, or a bank program the kernel loaded) stops the
machine there and fails the test; others watch a C program's stores and loads of a header it keeps in a shared bank, its
overlays' and swapped parts' calls, and its C stack.  `GUARDS=0` turns them off, `GUARDS=note` notes each hit
without stopping.  `SIM_PROMPT_LAG=N` types a line's first key N cycles after its prompt, to move a line against
the background's work.

---

## The benchmarks

```
$ node sim/measure/bench.js
```

runs the twenty benchmarks in HyForth, hylang and HyBASIC (and HyBASIC's inline assembly) in the emulator, checks every
result is the same, and prints a table of their times by kind ([how fast](06-languages/README.md#how-fast)).
`--quick` uses the small sizes; `--only NAME,...` and `--kind KIND,...` pick some.  On the board:
`forth /sd/0/bench/bench.fs`, `hylang /sd/0/bench/bench.hl`, `basic /sd/0/bench/bench.bas`.

`node sim/measure/evbench.js` does the same for the languages' events: the cycles of a signal and its handler, a timer, a line of
a command's, a key from the serial port to its handler, and what a program that only waits takes of the CPU.  `--json FILE` keeps
the numbers, `--vs FILE` compares with them, and `--tree DIR` runs another checkout's build.

### Tools for development

| Tool | What it does |
| :--- | :----------- |
| `sim/measure/nprof.js DIR CMD --segs A,B,...` | A profiler by stretch: a program run at rc from a card made of DIR marks the stretches it wants measured by writing to a byte, and each stretch's cycles are counted by where they're spent (each module's labels, the kernel's, the RAM's; `--fl NAME,...`: a HyForth library's labels too), each library call timed |
| `sim/measure/speed.js` | The numbers' speed: `tests/speed`'s programs run, each stretch they mark timed (by `nprof.js`), in one table: BASIC's and hylang's number work and single operations, the math functions; `--vs TREE` beside another tree's build |
| `tests/ref/callxcheck.js --base TREE` | BASIC's and hylang's `+ - * /` and order over random operands of every size and kind, in this build and another, compared line by line |
| `tests/ref/fnumxcheck.js` | HyForth's number words (`numbers.fl`) over random operands, each result's bytes and every THROW, against another build's (`--base FL`) and a reference in JavaScript |
| `base/tools/schedcheck.js` | A check of the scheduler, as a preload (`NODE_OPTIONS="--require base/tools/schedcheck.js"` on any run that makes machines, the tests too): each pick compared with a model of it |

---

## The PC tools

In `hydra-os/pc/`, but the two for cards, which are the base's, in `base/tools/` (short files where they were,
`hydra-os/sim/tools/`, still run `hydrapc.js`, `hydra9p.js` and the two for cards):

| Tool | What it does |
| :--- | :----------- |
| `hydrapc.js` | **The PC tool**: a terminal on the Hydra's serial port that also serves a folder of the PC as `/pc` ([/pc](04-drivers/serial.md#pc-a-folder-on-the-pc)), fetches the grid's pages for it ([/grid](10-grid.md#grid-the-grid-as-files)), and with `--9p` lets a 9P client on the PC mount the Hydra ([9P](04-drivers/serial.md#9p-the-pc-mounts-the-hydra)) |
| `hydra9p.js` | **A 9P client for the command line**, Windows' with no Linux: the Hydra's files listed, read, copied each way, made, renamed and removed through the PC tool's `--9p` port (or the emulator's) |
| `gridhost.js` | **A host of the grid**: the PC's folders and files that a settings file names, for `textsurf` and `surf` to go through ([being a host](10-grid.md#gridhostjs-a-pcs-files)) |
| `hydrafs.js` | **Card images**: make one, list it, put files in and get them out |
| `sdwrite.js` | **Write an image onto a card** in the PC's reader |
| `hysong.js` | The score language into a ZSM song (and a VGM, to hear on the PC) |
| `png2bmx.js` | A PNG into a BMX picture, for the grid's pages: `node pc/png2bmx.js in.png out.bmx --bpp 2 --width 320` (1, 2, 4 or 8 bits a pixel; `--dither` for photographs) |
| `hybase.js` | **A HyBase database on the PC**: made, filled from text, read by the names the Hydra will have for it, and checked ([below](#hybasejs-databases)).  [The driver](04-drivers/hybase.md) opens it on the Hydra |
| `lib/` | What they share, and the emulator uses too: `pcfs.js`, `/pc`'s file server; `gridfs.js`, `/grid`'s; `ninep.js`, 9P; `p9bridge.js`; `pcproto.js`, the frames on the line |

### hydrapc.js: the terminal and /pc

```
$ cd hydra-os/pc; npm install; cd ..           # once: the serialport package
$ node pc/hydrapc.js --list                    # the PC's serial ports
$ node pc/hydrapc.js COM3 work                 # a terminal on COM3, and the folder work as /pc
$ node pc/hydrapc.js COM3 work --9p 5640       # and the Hydra's files for a 9P client on port 5640
$ node pc/hydrapc.js COM3                      # no /pc: a terminal, and the grid at /grid
$ node pc/hydrapc.js COM3 --9p 5640            # the same, and 9P
$ node pc/hydrapc.js COM3 --drives --read-only # all the PC's drives: /pc/c, /pc/d ...
```

`--baud N` sets the rate (9600 as the Hydra starts), `--read-only` keeps the folder from being changed, `--drives` in
the folder's place serves every drive of the PC's by its letter (nothing made at `/pc` itself, no drive removed or
renamed), and a name over 31 bytes is shown by a short name that opens it (its start, `~`, six hex digits of a hash,
its extension: [PC.md](design/plans/PC.md)).  `--log` lists
`/pc`'s requests (and the frames from the Hydra that came damaged or stopped part-way, and the replies it asked for
again: a bad line shows there; Ctrl-A l turns it on and off).  Ctrl-A s says the counts so far, and quitting says them too.  Ctrl-A x
quits.  `--9p [HOST:]PORT` listens for a 9P client (one at a time; localhost's unless HOST is given: WSL 2 reaches
the PC at its default route's address, so that one) and passes its messages to `exportfs` on the Hydra, as frames
on the line (`pc/lib/p9bridge.js`; [9P.md](design/plans/9P.md)); `--log` lists them too, and Ctrl-A s counts
them.  It tells the Hydra its window's size, so the Hydra's windows fit it.  In Windows
Terminal, `--win32-input` lets Ctrl-Tab reach the Hydra.

It also fetches the grid's pages for the Hydra, at `/grid` ([the grid](10-grid.md#grid-the-grid-as-files)), with or without a
folder; `--no-grid` turns that off.

### hydra9p.js: the Hydra's files with no Linux

```
$ node pc/hydra9p.js 5640 ls -l /rom          # the PC tool's --9p port (exportfs & typed at the Hydra)
$ node pc/hydra9p.js 5640 cat /dev/time
$ node pc/hydra9p.js 5640 get /sram/notes.txt # into this folder (or get PATH LOCAL; LOCAL - is stdout)
$ node pc/hydra9p.js 5640 put notes.txt /sram # into /sram (put - PATH: stdin)
$ node pc/hydra9p.js 5640 mv /sram/notes.txt old.txt
```

A 9P client in Node.js alone (no npm install), for a PC with no Linux to mount the Hydra: each run connects to the
bridge's port (`HOST:PORT` or a port of localhost's), does one command and goes.  Its commands: `ls [-l] [PATH ...]`,
`cat PATH ...`, `stat PATH`, `get PATH [LOCAL]`, `put LOCAL|- PATH`, `rm PATH ...`, `mkdir PATH ...` and
`mv PATH NAME` (a rename in its own directory, as 9P's are); `-a ANAME` before the command attaches below the root.
It exits 0 when everything was done, 1 when something wasn't (`hydra9p: PATH: what's wrong` on stderr, the other
PATHs done all the same), and 2 for a command line it can't read.  The bridge takes one client at a time, so not while
Linux has the Hydra mounted.  In PowerShell, copy a file that isn't text with `get`: `cat` and `>` would make text of
it.  In Git Bash, which makes a Windows path of a word that starts with `/`, leave the `/` off: `rom/README` is
`/rom/README` ([9P.md](design/plans/9P.md)).

### hydrafs.js: card images

```
$ node ../base/tools/hydrafs.js mkfs card.img 16 MYCARD   # a new 16 MB HydraFS image, labelled
$ node ../base/tools/hydrafs.js put card.img hello.hyx bin # a PC file into the image's /bin
$ node ../base/tools/hydrafs.js import card.img myfolder   # a whole folder tree
$ node ../base/tools/hydrafs.js ls card.img -l bin
$ node ../base/tools/hydrafs.js get card.img notes.txt notes.txt
$ node ../base/tools/hydrafs.js check card.img
```

`mkfs ... -p FATMB` puts the HydraFS in a partition after a FAT one, so the card works in a PC too.  Paths start at the
card's root (in Git Bash, leave the first `/` off: it turns into a Windows path).  An image is what `--sd` takes in the
emulator, and what `sdwrite.js` writes to a card.

### sdwrite.js: an image onto a card

```
$ node ../base/tools/sdwrite.js --list                # the PC's disks; the removable ones marked
$ node ../base/tools/sdwrite.js bin/sdcard.img 3      # the image onto disk 3 (Windows' number)
```

It writes the image to the card's first blocks, raw, then reads them back and compares.  It asks for the disk's number
again before writing; it **refuses** the disk the system is on, one smaller than the image, and one that isn't removable
(without `--force`).  It needs an administrator's prompt on Windows, root on Linux (`/dev/sdb`, the card's partitions
unmounted), an administrator on macOS (`/dev/disk4`).  `--dry-run` shows what it would do.  On Windows it takes the card
offline for the write; where Windows can't do that, it locks the card's drive letter instead, so close any window that
shows the card first.

### hybase.js: databases

```
$ node pc/hybase.js make school.hdb school.txt                   # a new database, from text; or empty, with no text
$ node pc/hybase.js load school.hdb students more.txt name,grade # records from a file: a line each, a tab between columns
$ node pc/hybase.js ls school.hdb students/grade=90..:name,grade # what a name says
$ node pc/hybase.js dump school.hdb                              # all of it, as text: what make takes
$ node pc/hybase.js check school.hdb                             # whether it's sound
```

The text `make` takes is commands, then each table's records (a tab between columns), then its links, if it has any:

```
table students name:text grade:number year:number
index students grade

load students
ann	95	2
bob	72.5	1
```

A name is what it will be under `/db/school` on the Hydra ([the plan](design/plans/HYBASE.md#names) has them all):
`students/ann` is a record, `students/grade=90..` the keys of those at 90 or above, `students/:` the whole table.  Put quotes
round a name with a `*` in it.  The key `half/day` is `half%2Fday` in a name.

**Links** between tables are [as on the Hydra](04-drivers/hybase.md#links-between-tables):
`link marks student ../students cascade` makes the column `student` of `marks` a link.  Its values are then records of `students`, read as
`../students/ann`, and `marks/:student.name,student.grade` follows them.  With `cascade`, removing a student removes her marks too; without it, that's
refused while she has any ([the plan](design/plans/HYBASE.md#links)).

---

## The emulator in danlang

The whole emulator is written again in **danlang** (the language hylang is), run by danlang's C# interpreter: the CPU, the
memory map, the ACIA, the VIA, the YM2151, the SD cards, the I2C bus and the time chip, the Vera X and its input controller.
It's a test of danlang, and of the emulator, by writing it twice, and about seven times slower than the JavaScript one on its
JavaScript CPU (without the WebAssembly core).

It's in danlang's repository, <https://github.com/SNSTRUTHERS/danlang>, in `hydra/`, whose README says how to run it (it was
`hydra-os/sim/dl` here till December 2026).  With the two repositories' folders side by side, the tests run in it from
`hydra-os`:

```
node sim/test.js --emulator ../../danlang/hydra/bridge.js
node ../base/sim/boardcheck.js --emulator ../../danlang/hydra/bridge.js
```

A test that needs what it hasn't got (sound, a card that goes wrong, the PC's `/grid`, the JavaScript machine's insides) is
skipped, and it says why.  New hardware is added to this repository's emulator alone.  Another emulator can be plugged in
the same way: the head of `base/sim/test.js` says what FILE gives.
