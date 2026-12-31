## **The Hydra-16 base**

The base is the part of the Hydra-16's software that every system on the board shares: the kernel in the BIOS ROM and
its system calls, the IRQ handling, a serial console driver, the kernel's device server, and a monitor.  It is the
base HydraOS runs on (`../hydra-os`, which builds on this folder), and it is enough to write an operating system of
your own on: [writing an OS on the base](../docs/09-programming/your-own-os.md) walks through a small one, `samples/tinyos`.

Booted on its own, it is three tasks and a monitor:

| Task | Module | What it is |
| :--- | :----- | :--------- |
| 0 | the kernel | The BIOS ROM (`bin/bios_rockwell.bin` or `bios_wdc.bin`, `kernel/`): the boot and POST, the scheduler and the tick, tasks, memory and banks, semaphores, shared segments, notes, the clock, files and the server protocol, namespaces, the loader; 104 system calls in a jump table of 192 slots at `$F800` |
| F | `ser` | The console driver: the serial port (`#c`: `cons`, `consctl`, `ser`, `serctl`), on the serial layer HydraOS's console shares (`lib/serial.inc`) |
| E | `kdev` | The kernel's devices: the modules (`#m`, which `SPAWN` reads), null and the kernel's messages (`#n`), the tasks (`#p`), pipes (`#|`), the environment (`#e`), named shared segments (`#s`), the ticks (`#t`), raw RAM (`#r`) |
| 1 | `wozmon` | The monitor, as init: [Woz's Apple 1 monitor](../docs/03-base/monitor.md), with a disassembler |

The rest of the tasks, 2 to D, are free for whatever runs on it.  A fourth module, `storage` (SD cards, RAM disks, a ROM
disk, and HydraFS on them: `#S`, `#d`, `#f`), is built with these and left out of the base's own ROM: a system that
wants disks names it in its `rom.txt`, as HydraOS and `samples/tinyos` do.

```
Hydra-16: kernel ABI 2
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000 20:0/00/0000
POST ok
RAM modules: 03
task F: ser
task E: kdev
task 1: wozmon

Hydra-16 monitor (Woz's): XXXX examine, XXXX.YYYY a block, XXXX: BB store, XXXXR run;
L instructions, K bytes; Escape the line, Ctrl-C back here.
T1 00>
```

### **Building, running and testing it**

With Node.js 18 or later and cc65 (`ca65`, `ld65`: `$CC65_BIN`, `$CC65_HOME/bin`, on Windows `tools/cc65/win64_hydra/bin`,
in the repository, or the PATH; build.js's `CC65_DIR` names that folder: cc65 upstream with the fixes in `tools/cc65`,
whose README says how to build it elsewhere):

```
node build.js            the kernel (bin/bios_*.bin), the modules (ser, kdev, wozmon, storage), the paged ROM (bin/prom0.bin),
                         the assembly SDK's hydra.inc (sdk/asm), the samples, the budgets
node sim/run.js -i       the base in the emulator, its serial console in your terminal (Ctrl-A x quits, Ctrl-A h helps)
node sim/test.js         the base's tests (the boot, the monitor, the kernel's own tests, the disks', tinyos)
node build.js prog DIR   a program of your own, from DIR/*.s or DIR/*.c, into DIR/NAME.hyx (NAME the folder's): a RAM
                         program, or a bank program if DIR has a file bank
```

The images are in Git (`bin/`), so `node sim/run.js -i` works without cc65.  On the board, `bin/bios_wdc.bin` (for
the WDC W65C51N in U3, as the board's parts list has it; `bios_rockwell.bin` for a Rockwell R65C51: the build makes
the kernel for both, the rest once, and the paged ROM is the same for either; `--both` builds it all for each, and
names an image that differs; a 1.8D board's are `bios18_wdc.bin` and `bios18_rockwell.bin`) goes into the BIOS ROM's
socket and `bin/prom0.bin` into the first paged ROM socket (U31), as for HydraOS (its BIOS ROM is this one, byte for
byte); a terminal at 9600 baud on the serial port is the console.  `node ../hydra-os/build.js` builds this first, then
HydraOS on it.

### **The tree**

| Folder | What's there |
| :----- | :----------- |
| `kernel/` | The kernel: the BIOS ROM's 16 pages (`bios.cfg`), the reset stub and vectors on each, the COMMON block (the IRQ entry and exit, the far call), the scheduler, tasks, memory, semaphores, notes, the clock, files, namespaces, the loader, bank programs (`run.s`: page 5), POST |
| `include/` | `hw.inc`, the board as the software sees it; `layout.inc`, where every piece of the kernel's state is |
| `spec/` | `api.def` (the system calls: the jump table, `hydra.inc` and the reference are made from it) and `errors.def` (the error codes and their texts) |
| `modules/` | The base's modules, a folder each: `ser`, `kdev`, `wozmon`, and `storage` (`storage.s`, the SPI bus and the disks; `hfs.s` and `hfs/`, HydraFS); `rom.txt`, the paged ROM's list and its init; `module.cfg` ... `module8.cfg`, a module's link (one bank to eight) |
| `hwtest/` | The hardware test, paged ROM bank 1: a program of its own, with no system under it, for either board (`hwtest.s`, which includes the others; `hwtest.cfg`, its link) |
| `lib/` | Sources shared with HydraOS's modules: `serial.inc` (the serial port's layer: `ser`'s and `cons`'s), `dis.inc` and `w65c02.inc` (the disassembler and the W65C02S's instructions: `wozmon`'s and HydraOS's asm library's) |
| `sdk/asm/` | The assembly SDK's core: `hyx2.inc` and `hyx2.cfg` (a module's or a RAM program's header and link), `macros.inc`, `srvlib.inc` and `srvlib.s` (the server library a driver is built on), `toollib.inc` and `toollib.s` (what a system's tools share: flags, errors, buffered output, directories), and `hydra.inc` (the calls, the error codes and the constants: made from `spec/` by the build, and in Git, so a program can be built against it without one) |
| `sdk/c/` | The C SDK's core, for programs in C (cc65) on any system: `include/hydra.h` and `hydrabase.h` (the Hydra's calls), `hydra.cfg` (the link), `lib/` (the C library's: the start-up, files and stdio, the calls, notes, the time, bank programs), and [its README](sdk/c/README.md); HydraOS adds its own in `../hydra-os/sdk/c` |
| `tools/` | `ctarget.js` (the C target: C programs, the C library, bank programs in C), `romlib.js` (a system's C library in its paged ROM, from its list `clib.def`), `apigen.js` (the spec into the jump table, the error texts, `hydra.inc`, C's `hydracalls.h`, `api.json`), `romimg.js` (a paged ROM image: the module directory, the hardware test, the modules, and a ROM disk), `romfs.js` (that disk: its HydraFS volume, from a manifest, and its files read back from the image), `hydrafs.js` (card images on the PC), `sdwrite.js` (an image onto a card in the PC's reader), `check.js` (only the kernel writes `T`, `V`, `W`), `budget.js`, `biosimg.js` (each board's BIOS ROM image, from the kernel's link), `images.js` (the images for each serial chip and board: the build's, the emulators' and tests'), `objcache.js` (the build's cache of cc65's, ca65's and od65's runs, by a hash of everything each read: obj/cache; `objjobs.js` runs those it hasn't side by side), `bankcheck.js` (a module of several banks: no direct use of another bank's labels), `schedcheck.js` (the scheduler's check: each pick against a model, on any run) |
| `sim/` | The board's emulator, cycle by cycle (`lib/`: the W65C02S, `T`/`U`/`V`/`W`, the ACIA, the VIA, the YM2151, the time chip, a Vera X card, SD cards), `run.js` (any system's images, live or for a while; the monitor, breaks, the call trace), `view.js` (the screen and sound in a browser), `test.js` (the tests' runner, HydraOS's too), `select.js` (the tests a change can affect: `test.js --changed`, `--near`, `--list`), `boardcheck.js` (the emulated 2.0A board against its GALs' fuse maps, `../board/gal`), `core65/` and `lib/core.js`, `lib/core65.js` (the WebAssembly core: the CPU and the memory map in Rust, its bytes in `core65.js`, in Git, so no Rust is needed to run it; `HYDRA_CORE=js` runs the JavaScript CPU instead) |
| `samples/` | `counter`, a sample driver (`#k`: a count, and its `ctl`), and `tinyos`, a whole small system: init and a shell, four programs (one in C), its build, its run in the emulator and its test, to copy |
| `tests/` | `tests.js`, the base's tests; `mod/`, their modules (and `testlib.inc`, HydraOS's test modules' too); `ram/`, their programs that are files (`load`'s, `runalarm`'s, and `cbase`'s, in C), and `bank/`, its bank program; `lib/cards.js`, SD cards for them; `cards/`, two card images made by the Hydra's first system, which must stay readable |
| `bin/` | The images (in Git): `bios_rockwell.bin`, `bios_wdc.bin` (a 2.0A board's), `bios18_rockwell.bin`, `bios18_wdc.bin` (a 1.8D's), `prom0.bin` |

POST starts the hardware test if T is typed during the boot ([building the board](../docs/02-hardware/building.md#the-hardware-test)
says what it tests).

**The documentation** is the book's ([docs/README.md](../docs/README.md)): [chapter 3, the base](../docs/03-base/README.md)
(the boot, the kernel, files, the system calls, [the monitor](../docs/03-base/monitor.md)), [the call
reference](../docs/09-programming/calls-reference.md), [an OS of your own](../docs/09-programming/your-own-os.md), and
[the hardware](../docs/02-hardware/README.md).  The plan for this folder is [BASE.md](../docs/design/plans/BASE.md).
