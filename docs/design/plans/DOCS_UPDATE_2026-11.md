# The books brought up to date: November 2026

The four books (the Technical Reference in `docs/`, the User's and Builder's Manual in `manual/` with its reference
volume in `manual/reference/`, the Student Companion, the Educator's Course Guide) and the READMEs were last brought
up to date about 20 October 2026 (docs: 8490a9be; the manual: 0f535420, and ec84c022 since). This is the list of
what has changed since then that a reader would notice, and of what the books say that the code doesn't, from
`git log 8490a9be..3249c653` on `board/`, `base/` and `reborn/` (Dingus Quest Zero's own paths left out) and from
reading the books against the code as it is. The board is V1.8D.

Each item names the book and section it touches and ends with its state: **done**, or **left**, with the reason.
Books: **TR** the Technical Reference (`docs/`), **M** the manual, **MR** the manual's reference volume
(`manual/reference/`), **SC** the Student Companion, **EG** the Educator's Course Guide, **RM** the READMEs.

Out of scope, as the brief says: the game (Dingus Quest Zero: `reborn/games/dq0*`, `themec`, `themegen`, its bank
programs, `modules/dq0lib`, its tests and design files). Where the game asked for a general facility, the facility
is documented and the game left out.

## 1. The kernel and the system calls

| # | Change | Where | State |
|---|---|---|---|
| K1 | `TASKFORE`, `TF_FORE`, `FORE_RUN`: the foreground, an opt-in hint to the scheduler (5d241c98 and after; `FORE_SRV` came and went) | TR 3.2 (kernel.md, written by the engineers: the game's name to come out), TR 3.4 (calls.md's task group), the call references (generated) | |
| K2 | The scheduler's pick looks only at its candidates (4d228258), and passes the known sleepers by (85c26648); `schedcheck.js` | TR 3.2 (written: the dates to come out) | |
| K3 | `TICKS` as programs call it returns through the notes (`K_UTICKS`): a note pending is taken on its way out | TR 3.2's notes and time | |
| K4 | A note reaches a task at a call's last instruction (ea472435) | TR 3.2 (written) | |
| K5 | `ERRSTR` and its texts on BIOS page 2, a far call (18224a0e); `TPAUSE` on page 1; page 5 the bank programs; page 0 now about 500 bytes free | TR 3.2's page table and its free bytes, M F.7 | |
| K6 | `NOTE_QUEUE` returns `.A = 0`, so an irq entry may end `jmp NOTE_QUEUE`; the irq path shorter: an entry about 89 cycles, the path about 111 (d7aa3e28, 7f064309, 235a2066); the owner's entry by a `JMP` of its own (`TA_IRQJMP`) | TR 3.2 (written), TR 4 README, TR 9.3 (servers.md) | |
| K7 | The bring-up console leaves the R65C51's status register alone once a driver has the receive interrupt on (78589e77) | TR 3.1 (boot.md) | |
| K8 | `CLOSE` frees a channel only once its clunk is done (4ca58172) | TR 3.3 (files.md) | |
| K9 | `RUN`'s loader bank (55340334) | TR 3.2 (written), status.md (written: the game's names to come out) | |
| K10 | The number of calls: 97 (TR 3 README said 89, TR 1 "192 system calls", TR 9.5 "89 calls", MR's introduction 96) | TR 1, TR 3 README, TR 9.5, MR 00-about | |
| K11 | `run.s` missing from TR 3's list of the kernel's files; `base/tools/` lists without `schedcheck.js`, `objcache.js`, `objjobs.js`, `bankcheck.js`, `images.js`, `cc65/` | TR 3 README, RM base | |
| K12 | `ps`'s `FL` column (the debugger's): 02 is now `TF_FORE` | M 7.5 | |

## 2. Drivers and modules

| # | Change | Where | State |
|---|---|---|---|
| D1 | `storage`: a card's block read clocks its 512 bytes in line, two at a time (d6ce6eba): about 164 cycles a byte | TR 4.3 (storage.md's speeds and timings) | |
| D2 | `cons`: a byte received with an overrun, framing or parity error is dropped; its keys at one look (a 256-byte table); three banks, not two | TR 4.1 (serial.md), M 13 | |
| D3 | `ser`'s `serctl` has the rate only (the table marked it for flow control and counts) | TR 4.1 | |
| D4 | `unpack`, a library module of the paged ROM (`UNPACK_BANKS`, at `$30` into its header's page): a general facility, written up with the game's names | TR 9.4 (libraries.md) | |
| D5 | `dq0lib` in the paged ROM (rom.txt): it shows in `mods` and `/dev/mod`; the game's, not the system's. TR 9.4 has a section on it | TR 9.4 (the section out, a line left), M 11 (`mods`' listing) | |
| D6 | The numbers library's `ARITH` ($A096, numbers.def) and `OPTIONS` ($A093) not in the entries table; `r4` and `.Y` for `ARITH` | TR 9.4 | |
| D7 | The game's name in TR 4.1 ("terminal both") and M 16 | TR 4.1, M 16 | |

## 3. The shells, the commands and the disks

| # | Change | Where | State |
|---|---|---|---|
| C1 | `bankrun` (a RAM program: a bank program's child called N times) and `scom` have no entries | MR 2, M 11, TR 7 | |
| C2 | `new-window`, not `newwin`; the RAM programs' list without `bankrun` | MR 2, TR 7, status.md | |
| C3 | Options: `--` ends them (the tools' library); letters join only for the library's tools, not rc's | MR 2's introduction | |
| C4 | `df`, `free`, `ps`: an option they don't take is `usage`; `ns`'s cases; `ps`'s states (`call`, `new`, `blocked`, `stopped`); `sort -n` integers only and `too big`; `tail`'s window 8K to 16K; `xmodem`'s statuses; `db`'s statuses; `dis` reads bank programs; `as`'s `.s` check; `edit +n` before each file; `hylang` takes arguments after its file; `ls -l`'s first column `d`, `a` or `-` (and no `/` in the long form) | MR 2, M 9, M 11 | |
| C5 | M 11: "no arguments prints usage" true only of those that need them; `mv` can't move a directory at all; `basic`'s arguments | M 11 | |
| C6 | `/lib/shell`'s line must be a path (`/bin/rc -l`): init doesn't search `$path` | M 8 | |
| C7 | rc's profile is always `/rom/lib/profile` (only HyForth's and hylang's go through `/lib`) | TR 5, the ROM disk's README | |
| C8 | HyForth's shell puts `task`, `path` and `prompt` in the environment as it starts (55340334) | TR 6 (hyforth.md), TR 4.2's `/env` example, M 8 | |
| C9 | `/lib/as` holds the assembler's includes, not its samples (they are on the card) | TR 7 | |
| C10 | The card's contents: `games/` (hmchar), `bench/mandel*` | TR 4.3, RM reborn | |
| C11 | hmchar (on the card, in C, HyForth and hylang): occupations by class and sex, `-u` culture, the deity a choice, `-s` seed, tongues and scripts, family wealth, its bank program `hmocc.bp`; its libraries `harn.fs`, `harn.hl`, `harn.h`, `dice.h` | M (the card's programs), TR 6 (the libraries' tables), TR 9.2 | |
| C12 | The ROM disk's own README (`/rom/README`) is out of date: what's in `bin`, `songs`, no `sample` | the ROM disk's README (`reborn/romfs/README`) | |
| C13 | RM reborn's modules and programs rows name programs as modules; 45 programs, 37 of them bank programs | RM reborn | |

## 4. The languages and the numbers

| # | Change | Where | State |
|---|---|---|---|
| L1 | HyBASIC's banner at the console: "HyBASIC (QuickBASIC's kind), BYE to end" (fdec4dfd) | TR 6 (hybasic.md), M 23 and every transcript that starts BASIC | |
| L2 | HyBASIC does some arithmetic itself: whole `/`, `FIX(a / b)`, `INT(a / b)`, 32-bit products; heap operands to `ARITH` | TR 6 (hybasic.md) | |
| L3 | hylang: `quot` and `rem` built in, `div` and `mod` on them (67cbd3ab); `random-seed` (ec84c022); `read-lines` any size (7535a34f); fixnums' `*` by quarter squares; the REPL's messages in the fourth bank | TR 6 (hylang.md: `random-seed`, the lost `\`), M app B (the lost `\`), MR 5 (its `div, mod` entry to its source) | |
| L4 | HyForth's `numbers.fl`: small integers itself, `n/trunc`, `n@`/`n!` (210befbf, cc5752f9); the number stack holds 64 | M app A, MR 4 (`forth-own-numbers.md`), TR 6 | |
| L5 | The speeds: the benchmarks (`bench/mandel*`), "How fast"'s table and HyBASIC's ratio | TR 6 README, TR 6 (hyforth.md's 109 s) | |
| L6 | status.md: the November numbers work, `numbers.fl`'s size | status.md | |

## 5. The C and assembly SDKs

| # | Change | Where | State |
|---|---|---|---|
| S1 | The C library split by call (`hytime.c`, `hytask.c`, `hyns.c` ...): a program links only what it calls | TR 9.2 (c.md), RM sdk/c | |
| S2 | `hy_taskfore`, `hy_sem_wait`; `dice.h`, `harn.h`, `bankprog.h`, `child.cfg`; the `harn` sample | TR 9.2, TR 9 README | |
| S3 | `bank.cfg` and `BSSPAGE` (module3.cfg) | TR 9.1 (assembly.md) | |

## 6. The emulator, the tests and the build

| # | Change | Where | State |
|---|---|---|---|
| E1 | **A fault found:** the browser emulator didn't boot (acia.js read `process.env` in the page's worker, c0114fe3). Fixed in dd458095; the page in `bin/` is made again by the next build | code | **done** |
| E2 | Three RAM modules by default, 1 to 3, `HYDRA_MODULES` (aad42df1) | M preface's box, M 2, M app H, RM base's boot excerpt (TR 8 written) | |
| E3 | The WebAssembly core (`base/sim/core65`, Rust; `core65.js` committed; `HYDRA_CORE=js`); its speed (90 to 190 MHz of the Hydra's cycles) | TR 8, RM base, RM reborn | |
| E4 | run.js's options: `--win32-input`, `--flow`, `--pc-damage`; `--input`'s `\t`; `--watch MODULE:LABEL` | TR 8, M app H | |
| E5 | The browser's console: dead keys and an IME (fdec4dfd); the page is about 2.5 MB | TR 8, M 2.1, EG t03 | |
| E6 | The build: `od65`; Rust optional; `--both`, `--clean`, `--no-cache`, `--quiet`, `games`; the cache (`obj/cache`, `HYDRA_BUILD_JOBS`, `HYDRA_BUILD_CACHE`...); `obj/build.failed` and the test runner's refusal | TR 8's building, RM (written in part) | |
| E7 | The tests: suites (`tests/suites/*.js`), `--changed [REF]`, `--near`, `--list`, `--tier`, `--seed`; budgets that are trends (`trend: true`, `trends.json`); `obj/testtimes.json`, `obj/imgcache`; `TRANSCRIPTS=DIR` and `sentdiff.js`; the bank-window guards (`GUARDS`) | TR 8's tests, RM reborn's tests row; TESTING.md (the game's and the general mixed: its general parts summarised in TR 8) | |
| E8 | Development tools in no book: `nprof.js` (`--fl`), `speed.js`, `callxcheck.js`, `fnumxcheck.js`, `schedcheck.js` | TR 8 | |
| E9 | M app H: run from the project's folder, not "the HydraOS folder" | M app H | |

## 7. The board (V1.8D)

`board/` hasn't changed since 8490a9be. Read against the schematics' netlists and `hydra-16-1.8D.csv` (216 parts,
2,234 joints on the main board: the manual's counts hold):

| # | Finding | Where | State |
|---|---|---|---|
| B1 | quirks.md names `board/CHANGES-1.8D.md`, which isn't in the tree (only on the V1.8D branch) | TR 2.6 | |
| B2 | quirks.md: shared bank IDs are `$x4-$x7` (U28) and `$x8-$xB` (U27); `$F4-$F7` is a task's view | TR 2.6 | |
| B3 | architecture.md: U20 is enabled by A3 *equal* to A2 (it decodes `$FFF0-$FFF3`, `$FFFC-$FFFF`) | TR 2.1 | |
| B4 | architecture.md: task RAM's select isn't qualified by PHI2 (U7's ~CE is A15, ~WE is `RWB_M`); a quirk of its own | TR 2.1, TR 2.6 | |
| B5 | The YM2151's status is read at `$FF41` (as the software and app F have it), not `$FF40` | TR 2.1, TR 2.2 | |
| B6 | T0-T3 reach task RAM through U21 (`T_M0-3`); the zero-page decoders see `$0000`/`$0001` only; `RWB_M` from U61, levels not strobes | TR 2.1, TR 2.3, TR 2.7 | |
| B7 | "15 memory cards" is 15 modules (one or two a card); "+5 V standby" goes to C51 only; the '020A and '040 need the image repeated | TR 2.1, TR 2.3 | |
| B8 | The mixer is on sheet `Sound` (`Mixer.kicad_sch` is an old 1.2B sheet outside the hierarchy); `hydra-16.csv` is an old BOM, `hydra-16-1.8D.csv` the current | TR 2.2, TR 2.6 | |
| B9 | The console's flow control is XON/XOFF (CTS gates only the Hydra's sending), not RTS/CTS | TR 2.2, TR 2.4, TR 4.1 | |
| B10 | building.md: the serial cable male to female; test H's pins; "memory card" for module; the resistors | TR 2.4 | |
| B11 | layout.md: J3 is a female DE-9 | TR 2.5 | |
| B12 | cards.md: the breakout card's J9 pin 1 (SND_CLK); the through-hole card's J1 labels; a dated aside | TR 2.7 | |
| B13 | parts.md: a shunt for each module | TR 2.3 | |
| B14 | M 3: the Vera X plugs into its glue board, wired to the breakout card; M 4: U46, U47 and J4 not used; M 5, app I, SC u05: U4 is the SPI select, not an address decoder; app I: U58-U61 the CPU's bus buffers, the card's U1 socket, U42 and IC9; app F: lines 5-14 are the slots' IRQ A and B | M 3, 4, 5, app F, app I; SC u05 | |

## 8. The transcripts

The replay at the start (`check.js`): the manual 26 of 345 blocks differ, the reference 3 of 510, the companion 1 of
11, the guide 12 of 103. The causes: HyBASIC's banner; the ROM's modules (`unpack`, `dq0lib`); the card's files
(the free space, `du`); the sizes and addresses of the kernel and the programs; the dice (the clock seeds them, and
quicker code drew other numbers: the guessing games' searches to be made again, and the prose about them read).

| # | Item | State |
|---|---|---|
| T1 | The manual's, the reference's, the companion's and the guide's sessions replayed again, re-captured with `check.js --fix`, and the prose around each changed one read | |
| T2 | `xref.js` | |
| T3 | The five PDFs | |

## Left out, to confirm

## Handover
