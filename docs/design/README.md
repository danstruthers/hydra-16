# The design: the plan and the notes

How HydraOS came to be as it is: the plan it was built to, the design notes written along the way, and where each part
stands.  These are the reasoning and the history, kept as they were written; what the system is now is [the
book](../README.md).  Many notes were written for the old system (frozen in [old/](../../old/docs/README.md)), and parts
of them are history, marked so.  Their links to documents that have since become the book's chapters lead to those
chapters.

* [reimplementation-from-scratch.md](reimplementation-from-scratch.md): the plan HydraOS was built to, its
  principles, its phases (each with a note on how it was built), and the questions it left the user (all answered).
* [status.md](status.md): where everything stands, step by step against the plan, with what the spikes and budgets
  measured; [forth-status.md](forth-status.md), HyForth's own steps.
* [conventions.md](conventions.md): the rules every source follows, in full: calling the system, memory, tasks,
  reaching other tasks, the kernel's pages, notes, interrupts, modules, files and servers, names, the source style.
* The languages' designs: [hyforth.md](hyforth.md) (HyForth's additions: the old HyForth's pieces, the shell, the
  index, code in banks), [hylang.md](hylang.md) (hylang: the language, where it differs from danlang, its design and its
  benchmarks), [basic.md](basic.md) (HyBASIC: its compiler, its stack machine, its banks, its benchmarks).
* [idml.md](idml.md): IDML, the grid's document language, a specification: its elements, its events, its looks (how a page
  is shown) and its pages on a terminal.  It's built in danlang on the PC, not yet on the Hydra.
* [base-os.md](base-os.md): writing an OS on the base, as it was first written (now [a chapter of the
  book](../09-programming/your-own-os.md)).

## Plans and design notes

* [BOARD_2.0A.md](plans/BOARD_2.0A.md): HydraOS on the 2.0A board: the BIOS ROM in 4K pages, the clock, the time chip, and
  the steps to get there.
* [NEXT_STEPS.md](plans/NEXT_STEPS.md): what's missing to make the Hydra fun and useful for hobbyists and
  programmers, and the milestones to get there.
* [VIDEO.md](plans/VIDEO.md): the Vera X video card in slot 0 (the VERA: VGA, sprites, PSG and PCM), its carrier card
  and keyboard controller, and the software for them.
* [SOUND_PARITY.md](plans/SOUND_PARITY.md): the same sound in every language and at rc: sndctl's text, the score
  language on the Hydra, the PSG and PCM.
* [WINDOWS.md](plans/WINDOWS.md): text windows: screens in the console's RAM banks, a whole VT100, window groups,
  headers, footers and a bar.
* [NUMBERS.md](plans/NUMBERS.md): one number system for every language: danlang's and hylang's (integers of any size,
  fixed decimals, rationals, complex numbers, every base), a compact format, shared `numbers` and `math` libraries,
  and BASIC rewritten on them.
* [BASIC.md](plans/BASIC.md): a new BASIC for the Hydra, QuickBASIC's kind: line numbers optional, labels, blocks,
  `SUB` and `FUNCTION`, on those numbers.
* [SOUND.md](plans/SOUND.md): the YM2151: its library, a song player, a test song that uses the whole chip, and
  importing music from other machines.
* [PC.md](plans/PC.md): `/pc`, a folder on the PC served over the serial port by the PC tool, which is the terminal
  too: its protocol.
* [9P.md](plans/9P.md): the other way round, the PC mounts the Hydra: `exportfs` serves the namespace as 9P2000,
  its messages in frames of their own on the serial line, the PC tool's bridge a TCP port for any 9P client.
* [EVENTS.md](plans/EVENTS.md): events (keys, notes, timers, files ready, a program's own) the same way in hylang,
  HyForth and the BASIC, and continuations in hylang (`prompt`, `pause`, `freeze`): the events are
  built in all three (hylang's and the BASIC's of files with something to read too), and the kernel's wait for several
  files at once (`FD_WAIT`), and hylang's `prompt`, `pause` and waiting in the middle (`await`, `nap`); `freeze` is a plan.
* [SCOPES.md](plans/SCOPES.md): closed scopes in hylang, danlang's `new-scope`: code that isn't the program's, with
  only the names it's given and a limit on its time and memory; and the kernel's `ALARM`.
* [FREEZE.md](plans/FREEZE.md): `freeze` and `thaw` in hylang: data, functions and the rest of a stopped run as
  text, and back.
* [GRID.md](plans/GRID.md): the grid's browsers for the Hydra and the PC, `textsurf` (a terminal) and `surf` (the Vera X's
  graphics): their libraries, keys and events, in nine steps, all built.
* [BROWSE.md](plans/BROWSE.md): a host's folders in both, as an FTP site's in a web browser: a listing, copies kept, and
  what a host shows (`gridhost.js`, `exportfs -n`).
* [DISKS.md](plans/DISKS.md): RAM and ROM disks as HydraFS volumes, with program caches.
* [TASKS.md](plans/TASKS.md): fewer standing tasks: init becomes the shell, the kernel starts init for each window,
  a driver's own work between its calls (`SRV_NAP`), and GPIO, I2C and the input controller in `kdev`.
* [CONSOLES.md](plans/CONSOLES.md): (a plan) the serial console and the Vera X's apart, each in a task of its own, and a
  boot script that says what's started.
* [NAMESPACES.md](plans/NAMESPACES.md): the Plan 9 way: union directories put together with binds and mounts, a
  default namespace, and `/bin` and `/lib` in place of search paths.
* [PROC.md](plans/PROC.md): `/proc`, the tasks as files.
* [HYDRAFS.md](plans/HYDRAFS.md): HydraFS, the file system on the cards, the RAM disks and the ROM disk: its format
  (HydraOS's storage driver keeps it, unchanged).
* The old system's plans, in `old/`: [SHELL.md](old/SHELL.md), [IO_PLAN.md](old/IO_PLAN.md), [MMU_PLAN.md](old/MMU_PLAN.md) and
  [REORG_PLAN.md](old/REORG_PLAN.md), its shell, IO, memory manager and ROM reorganisation, and
  [CODE_REVIEW.md](old/CODE_REVIEW.md), a review of its software, with bugs, budgets and recommendations.
* [REVIEW.md](plans/REVIEW.md): the review of December 2026: faults, speed, the C interface, the utilities, and the folders
  (`reborn/` became `hydra-os/`), with what was decided and how far it's got.
* [MERGE.md](plans/MERGE.md): (done) the game's branch, `reborn-commands`, merged into `reborn`, and that into `main`.
* [CLIB.md](plans/CLIB.md): one copy of the C library in the paged ROM, for every C program: built, and used by `/rom/bin`'s
  C programs and the samples ([how to use it](../09-programming/c.md#which-c-library)); its addresses fixed by HydraOS 2.0.
* [HYBASE.md](plans/HYBASE.md): HyBase, a database as a folder tree, built: a driver, its questions names, its
  transactions private copies of the tree ([how to use it](../04-drivers/hybase.md)).
* [EVENTLIB.md](plans/EVENTLIB.md): the review of the events (December 2026): its two faults, what was made quicker, events in
  C, the tests and the samples.
* [EVENTNATIVE.md](plans/EVENTNATIVE.md): hylang's event core in native code, built: an event in less than half the time.
* [IDEAS.md](plans/IDEAS.md): ideas for later (wait states for board V2, ...).
