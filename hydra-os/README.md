# HydraOS

HydraOS is the Hydra-16's operating system, rebuilt from the ground up by the plan in
[docs/design/reimplementation-from-scratch.md](../docs/design/reimplementation-from-scratch.md): one kernel in the BIOS ROM,
everything else modules in the paged ROM run in place in tasks of their own, one way to call the system (a
jump table made from a specification), one interrupt path, and every performance-critical mechanism measured
in the emulator before anything depends on it.  **The release now is 2.0** (December 2026: [what each release
brought](../docs/RELEASES.md)).  The first, 1.0, was the plan's parity release (October 2026); the old system is beside it in
[../old](../old), frozen since (`old/os_rom/`, its programs, emulator and documents).

**The documentation is the book**, [../docs](../docs/README.md): the board, the kernel, the drivers, the shell, the
languages, the tools, the emulator and the programming guide, in order (and [as a PDF](../docs/hydra-16.pdf), to print).
How HydraOS was designed, and where it stands step by step against the plan: [../docs/design](../docs/design/README.md).
The rules every source here follows: [conventions](../docs/design/conventions.md).

Work goes on the branch `main`.  This folder was `reborn/` until December 2026, and the branches `reborn` and
`reborn-commands`, which still have it so, aren't used any more: `git log -- hydra-os reborn` has the whole history.

## Build, run, test

Node.js 18 or later, and cc65 (`ca65`, `ld65`, `od65`, and for the C programs `cc65`, `ar65` and its `include`, `asminc` and
`lib`): `$CC65_BIN`, `$CC65_HOME/bin`, on Windows `../base/tools/cc65/win64_hydra/bin` in the repository (../base/build.js's
`CC65_DIR`: cc65 upstream with the fixes in ../base/tools/cc65, whose README says how to build it elsewhere), or the PATH.

```
node build.js                       the BIOS ROM (bin/bios_rockwell.bin, bios_wdc.bin), the paged ROM (bin/prom0.bin, prom1.bin ...: a 512K
                                    image for each socket it fills; the modules, the old hardware test in bank 1, the
                                    ROM disk; the games' modules in a chip of their own, bin/gamerom.bin, U36's),
                                    the budget report
node sim/run.js                     boot them in the emulator for a while, then report (the output, the tasks)
node sim/run.js -i                  the Hydra's serial console, live (Ctrl-A x quits, Ctrl-A h helps)
node sim/run.js -i --sd card.img    the same with a card in SD device 0 (an image: ../base/tools/hydrafs.js)
node sim/run.js -i --sound          the same, its sound heard in a browser (http://localhost:8016, its Sound
                                    button: the YM2151, and with --vera the Vera X's PSG and PCM); --wav FILE
                                    keeps it in a file; --fm-straight, a board with the YM2151's left and right
                                    straight, not V1.8D's crossed (the sound driver's fmswap off is for it)
node sim/run.js -i --pc-dir DIR     the same with the folder DIR at /pc (the emulator plays the PC tool:
                                    pc/hydrapc.js on a real PC)
node sim/web.js                     the emulator in a browser: bin/hydra-16.html (build.js makes it too; in Git,
                                    so it needs no Node.js to use), one file with the page, the
                                    emulator and the images in it, to open in Chrome, Edge, Firefox or Safari (or
                                    --serve: at http://localhost:8017).  The serial console is a terminal in the
                                    page; the Vera X's screen, keyboard and mouse, the sound, the clock chip, the RAM
                                    modules and SD cards (kept in the browser) its Setup.  --check boots it in Node
node sim/run.js --trace-calls       each system call a program makes, by name, and what it gives back; --break K_OPEN
                                    (or rc:main ...) stops there; with -i, Ctrl-A b is a monitor (step, registers,
                                    memory, breaks, watches): the top of sim/run.js has them all
node build.js games                 only what the games are made of (../games), on the last whole build: the
                                    games, their data, the bank programs, the SD card and the page (the whole build
                                    instead if there's none, or a module of the paged ROM changed)
node build.js --clean               a build from nothing: obj/cache emptied first (--no-cache: none kept or used)
node build.js prog DIR              a program of your own, DIR/*.s into DIR/NAME.hyx (sdk/asm/README.md), or
                                    DIR/*.c (and *.s), a C program (sdk/c/README.md)
node sim/test.js                    the regression tests, with their time budgets: as many at a time as the CPU has
                                    cores, each in a process of its own (-j N: N at a time; -j 1, one after another)
node sim/test.js irq -v             one test, with its output
node sim/test.js --board both       on a 1.8D board, then on a 2.0A (the default: that alone)
node sim/test.js --emulator FILE    the same tests in another emulator, judged the same way: danlang's, FILE its
                                    repository's hydra/bridge.js (docs/08-emulator.md)
node ../docs/build/docpdf.js        ../docs/hydra-16.pdf, the book as one PDF to print (Edge or Chrome prints it):
                                    made again and committed for a release (--tag NAME, its tag, for the links)
```

The kernel is built for both serial chips U3 can be, `bin/bios_wdc.bin` for a WDC W65C51N (what the board's parts list
has), `bin/bios_rockwell.bin` for a Rockwell R65C51, and for both boards: those are a 2.0A's, and a 1.8D's are
`bin/bios18_wdc.bin` and `bin/bios18_rockwell.bin`.  The rest, the paged ROM and the
SD card, is built once, the same for all (`--acia wdc` leaves `obj/` the WDC build's, for the tests; `--both` builds it all
for each chip, as before, and names any image that differs).  cc65's, ca65's and od65's runs are kept in
`obj/cache` (../base/tools/objcache.js), each by a hash of everything it read, and a run whose inputs are all as
they were isn't run again; those that are run, side by side (`HYDRA_BUILD_JOBS`, the cores).  The ROM images in `bin/` (`bios_rockwell.bin`,
`bios_wdc.bin`, `prom0.bin` ...) and the SD cards' (`sdcard.img`, and the classes', `sdcard-hybasic.img`, `sdcard-hylang.img` and `sdcard-hyforth.img`) are in Git, for programming the chips without a
toolchain: rebuild and commit them with a change to what's in them (and a merge's conflict in one: rebuild).  The web
pages made from them (`hydra-16.html`, and the classes', `hydra-16-hybasic.html`, `hydra-16-hylang.html` and `hydra-16-hyforth.html`) are in Git too, but committed for a release only, as the books' PDFs are: a build
makes them again, so leave them out of other commits (`git restore bin/hydra-16*.html`).  The
rest of `bin/`, and `obj/`, are the build's (`bin/sdk/asm` and `bin/sdk/c` are the SDKs, whole, to take away).

## The tree

| Folder | What's there |
|---|---|
| `../base/` | The base HydraOS is built on ([its README](../base/README.md)): the kernel (`kernel/`), `include/` (`hw.inc`, `layout.inc`), `spec/api.def` and `errors.def`, the console driver `ser` the kernel's devices `kdev` and the disk driver `storage`, HydraFS with it (`modules/`), `lib/serial.inc` (`cons`'s serial layer), `lib/dis.inc` and `w65c02.inc` (the asm library's), the assembly SDK's core (`hyx2.inc`, `hyx2.cfg`, `macros.inc`, `srvlib`, `toollib`), the modules' links (`module*.cfg`), `tools/` (`apigen.js`'s kernel half, `romimg.js`, `images.js` (the images named for the serial chip where they differ), `check.js`, `bankcheck.js` (a module of several banks: no instruction in one uses another's label), `budget.js`, `objcache.js` and `objjobs.js` (the build's cache of cc65's, ca65's and od65's runs, and its runs side by side), `schedcheck.js` (a check of the scheduler, as a preload)), the board's emulator (`sim/lib`, `run.js`, `view.js`, `test.js`; `select.js`, the tests a change can affect; `core65/`, the WebAssembly core's Rust source, built into `sim/lib/core65.js`) and the kernel's tests.  `build.js` runs its build first, and its BIOS ROM is ours |
| `spec/` | `numbers.def` and `asm.def` (the libraries' entries); and, in `../base/spec`, `api.def`, the system calls (each call's group, slot, registers, errors and words), and `errors.def`, the error codes: the one source for the jump table, `hydra.inc`, the reference and the emulator's names; `numbers.def` and `asm.def`, the libraries' calls (their jump tables, `numbers.inc` and `asmlib.inc`, C's `numdefs.h` and `asmdefs.h`) |
| `include/` | `hw.inc`, the board as the software sees it (facts only); `layout.inc`, where every piece of the kernel's state lives |
| `kernel/` | The kernel: the BIOS ROM's 16 pages (`bios.cfg`), the reset stub and vectors on each, the COMMON block (and the far call), interrupts, the scheduler, calls between tasks and kcopy, tasks and modules, notes, the console calls (to fds 0 and 1, or the bring-up console), the small calls (page 0); the kernel task's side of tasks, the boot, memory, TASKINFO, TASKREAD and TASKMEM (a task's state and memory, for /proc), the clock and the time chip (page 1); files, names, the server calls and the environments (page 2); namespaces, `SPAWN` and the loader (page 3); POST, and the debugger's steps (`TASKSTEP`: page 4) |
| `modules/` | The paged ROM's modules, a folder each (`rom.txt` lists them, and which is init): `init` (the first program, and each window's: it sets a shell up, `/lib/shell`'s, and becomes it), `cons` (the console driver and `/pc`; `vt.s`, each window's screen in its RAM banks, written by a VT100), `kdev` (the kernel's devices, and in the same driver the VIA's port A, `#g`, the I2C bus on it, `#i`, and the Vera X's input controller), `snd` (the sound driver: `#a`, the YM2151's channels 0-7, and with a Vera X its PSG's voices as 8-23), `vid` (the Vera X's driver: `#v`, its screen and terminal, VRAM, the palette, sprites, the font, its PSG and its PCM), `hybase` (HyBase, the database driver: `#h`, `start hybase`; [its chapter](../docs/04-drivers/hybase.md)), `rc` (the shell), `play` (the song player: ZSM songs, scores, WAV files), `forth` (HyForth's core, and a shell: `forth -l`, the login shell), `basic` (BASIC), `hylang` (the lisp), `hysnap` (hylang's start-up snapshot), and the libraries: `numbers` and `math`, the number system, `asm` (the W65C02S's instructions as `as` writes them: its assembler `as`'s and BASIC's ASM blocks', its disassembler `db`'s, HyForth's and `dis`'s, one table for both) and `unpack` (packed banks unpacked in place).  The games' own modules are `../games/rom.txt`'s.  The tools are programs, not modules (`programs/`).  `clib` has no folder: it's the C library, made from `sdk/c/clib.def`, and `/rom/bin`'s C programs and the C samples use it ([its plan](../docs/design/plans/CLIB.md)).  `module.cfg` is their link (`module2.cfg` to `module8.cfg`, a module of two to eight banks; a folder's own `NAME.cfg`, for one with library modules of its own) |
| `forthlib/` | HyForth's libraries, a word set each (`NAME.s`, built into `/lib/forth/NAME.fl` on the ROM disk), and `forthlib.inc` and `forthlib.cfg`, a library's definitions and its link |
| `programs/` | The ROM disk's programs (`/rom/bin`), a folder each: 62, 49 of them bank programs (most run in the shell's own task: `ls`, `cp`, `ps`, `wc`, `more` ...) and 13 RAM programs (`bankrun`, `calc`, `db`, `diff`, `dis`, `edit`, `fat`, `grep`, `sed` and `sort` in C; `ed`, `exportfs` and `start`) |
| `bank/` | The bank programs of HydraOS's own programs in C (`sdk/c/README.md`), a folder each, built into `obj/bank/NAME.bp` for the SD card: `sheet`'s screen, its changes, and its saving (`sheetscr`, `sheetops`, `sheetio`) |
| `lib/` | Sources that several modules or programs are built from: `surfer/` (the grid's browsers: the modules `surf` and `textsurf`), `idml/` (IDML's reader, looks and layout: the modules `idml` and `layout`), `regexp/` (the regular expressions, in C: `grep`'s and `sed`'s), `diskctl.s` (the disk tools': `mkfs`, `fsck`, `label`), `nsctl.s` (`bind`'s, `mount`'s and `unmount`'s) |
| `sdcard/` | The SD card's files (`bin/sdcard.img`, `tools/sdcard.js` makes it: a 16 MB HydraFS in a partition): `sdcard.txt`, its manifest (the samples, built, and their sources; the songs; the benchmarks; the IDML tour, `sdk/idml`, as `/sd/0/pages`; the games, in `games/` on the card, are `../games/sdcard.txt`'s), `songs/` (`test.zsm`, `vera.mml`) and `bench/` (hylang's, HyForth's and BASIC's twenty: `sim/measure/bench.js`; and the Mandelbrot benchmarks after BBC BASIC's, `mandel.*` in each language's integers and `mandel-ex.*` in exact numbers); in SD device 0, `/sd/0`.  `../base/tools/sdwrite.js` writes the image to a card on the PC |
| `../games/` | The games ([its README](../games/README.md)): programs that aren't the system's, built and tested with it if the folder's there, and not missed if it isn't |
| `romfs/` | The ROM disk's files (`/rom`: `README`, `lib/namespace`, `lib/profile`, `lib/shell`, `lib/windows`; the languages' and tools' files in `lib/forth`, `lib/hylang`, `lib/basic`, `lib/as`, `lib/edit`, `lib/font` and `lib/bank`; `bin/scom`; `songs/scom.zsm`; its `doc/api.md`, `lib/man` and the rest of `bin` come from the build) and `romfs.txt`, its manifest ("bare": a source without its comments, for room, which the SD card has whole); bytes for the Hydra, with LF line ends (`.gitattributes`: not text to Git) |
| `sdk/asm/` | For programs in assembly: `hyx2.inc` (the module header), `hyx2.cfg` (a RAM program's link), `macros.inc`, `srvlib.inc` and `srvlib.s` (the server library), `toollib.inc` and `toollib.s` (what the tools share), all these the base's (`../base/sdk/asm`); `nslib.s` (a task's default namespace: Plan 9's `newns`), `samples/` (on the SD card, `/sd/0/sample`: bin/sdcard.img), and `README.md`, the SDK's guide; with `obj/sdk/hydra.inc`, made from `spec/` |
| `sdk/c/` | For programs in C (cc65), what HydraOS adds to the base's C SDK (`../base/sdk/c`: the start-up, the link, files and buffered stdio, the environment, `signal`, the calls ...): `include/hydra.h` (the base's, and the windows' calls and conio's keys), `snd.h`, `vera.h`, `num.h`, `asm.h` and `dice.h`, `lib/` (the library's sources: `system`, conio, sound, the numbers, `printf` with them ...; with the base's and cc65's `none.lib`, `obj/sdk/c/hydra.lib`), `clib.def` (what of that library is in the paged ROM, and where), `samples/` (`/sd/0/sample/c`, `ctest` the library's test), and `README.md`, the whole SDK's guide |
| `tools/` | `apigen.js` (the specification's outputs: the jump table, `hydra.inc`, the C header, the reference, HyForth's sys- words and `hydra.fs`), `decfont.js` (the DEC Special Graphics as the console's fonts' first 32 glyphs), `forthlib.js` (HyForth's libraries: the core's labels and id, each library's file), `addon.js` (what's built with HydraOS from the folder beside it, `../games`: the one place it's looked for), `romimg.js` (the paged ROM image: the base's, with the games' chip), `sdcard.js` (the SD card's image, from `sdcard/sdcard.txt` and the games' list), `hysnap.js` (hylang's start-up snapshot, the module `hysnap`: its heap with its library loaded, made by running hylang in the emulator), `hyvmxt.js` (hylang's native code's templates, `modules/hylang/vmxt.inc`); the budgets and the checks are the base's (`../base/tools`: `budget.js`, `check.js`) |
| `pc/` | What's run on the PC beside a real Hydra: `hydrapc.js` (the PC tool, the terminal and `/pc`'s server: `npm install` here for its serial port), `hydra9p.js` (a 9P client for the command line), `gridhost.js` (the PC's folders on the grid), `hysong.js` (the score language to ZSM), `png2bmx.js` (a PNG for the grid's pages), `hybase.js` (HyBase's databases: made, read and checked); `lib/`, what they and the emulator share: `pcproto.js` (the frames on the line), `pcfs.js` and `pcserve.js` (`/pc`'s file server), `gridfs.js` (`/grid`'s), `ninep.js` and `p9bridge.js` (9P).  The two for cards, `hydrafs.js` and `sdwrite.js`, are the base's (`../base/tools`) |
| `sim/` | `run.js` and `test.js`, HydraOS's, over the base's emulator (`../base/sim/lib`: the CPU and the memory map in WebAssembly, `core65.js`, some 90 MHz of the Hydra's cycles on a busy program and 190 MHz on plain code on a 2019 desktop, the JavaScript CPU alone, `cpu65c02.js`, about half that; `vt.js`, a VT100's screen, the tests' model of a terminal; `vera.js`, a Vera X card; and the sound, `ym2151.js` with `opm.js`, ymfm's YM2151, and `audio.js`, the chips' sound mixed); `tiers.js` (the checks in tiers: `test.js --tier`), `lib/pchost.js`, the PC tool's part of `/pc` (with `pc/lib`'s file server and frames), `lib/guards.js` (the bank-window guards every test runs with: `GUARDS`); `view.js` (the screen and the sound in a browser: `run.js -i --view`, `--sound`), `web.js` and `web/` (the whole emulator in a browser: one HTML file, the machine in a Web Worker, `lib/vt.js` its terminal); `measure/`: `bench.js` (hylang's, HyForth's and BASIC's benchmarks, side by side), `speed.js` (the numbers' costs by stretch, `tests/speed/`'s programs, against another build or a table saved before), `nprof.js` (a profiler by stretch: a program's marks, its cycles by module and label, by library call and by routine; `--fl`, a HyForth library's labels), `consbench.js` (the console's costs: `--vs` another tree); `tools/`, only short files at the PC tools' old names, `hydrapc.js`, `hydra9p.js`, `hydrafs.js` and `sdwrite.js`, which run them where they are now |
| `tests/` | `suites/*.js`, the tests and their budgets, a suite a file, with their helpers in `lib/` (`common.js`); `tests.js`, their index; `areas.js`, the areas a change can affect (`test.js --changed`, `--near`); `TESTING.md`, how the tests are run and judged; `mod/`, the test modules (each runs as init) and `testlib.inc`; `ram/`, the test RAM programs (put on a test's emulated card); `forth/`, the Forth 2012 test suite (its README); `hylang/`, danlang's regression suite, which hylang passes (the hysuite tests; its README); `hyhydra/`, hylang's own checks of its Hydra layer; `basic/`, BASIC's suite (the bsuite test); `ref/`, what the number system is checked against: `numfmt.js` (the stored format of numbers: docs/design/plans/NUMBERS.md) and `numref.js` (the number system in JavaScript, danlang's; the build takes the math library's constants from it), and the checkers run by hand, `numxcheck.js` (numref.js against danlang: random numbers and expressions), `hyxcheck.js` (hylang against danlang), `callxcheck.js` (BASIC's and hylang's arithmetic against another build's), `fnumxcheck.js` (HyForth's number words against another build's; the fnumquick test uses its cases) |
