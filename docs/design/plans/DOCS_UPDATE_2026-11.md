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
| K1 | `TASKFORE`, `TF_FORE`, `FORE_RUN`: the foreground, an opt-in hint to the scheduler (5d241c98 and after; `FORE_SRV` came and went) | TR 3.2 (kernel.md, written by the engineers: the game's name to come out), TR 3.4 (calls.md's task group), the call references (generated) | **done** |
| K2 | The scheduler's pick looks only at its candidates (4d228258), and passes the known sleepers by (85c26648); `schedcheck.js` | TR 3.2 (written: the dates to come out) | **done** |
| K3 | `TICKS` as programs call it returns through the notes (`K_UTICKS`): a note pending is taken on its way out | TR 3.2's notes and time | **done** |
| K4 | A note reaches a task at a call's last instruction (ea472435) | TR 3.2 (written) | **done** |
| K5 | `ERRSTR` and its texts on BIOS page 2, a far call (18224a0e); `TPAUSE` on page 1; page 5 the bank programs; page 0 now about 500 bytes free | TR 3.2's page table and its free bytes, M F.7 | **done** |
| K6 | `NOTE_QUEUE` returns `.A = 0`, so an irq entry may end `jmp NOTE_QUEUE`; the irq path shorter: an entry about 89 cycles, the path about 111 (d7aa3e28, 7f064309, 235a2066); the owner's entry by a `JMP` of its own (`TA_IRQJMP`) | TR 3.2 (written), TR 4 README, TR 9.3 (servers.md) | **done** |
| K7 | The bring-up console leaves the R65C51's status register alone once a driver has the receive interrupt on (78589e77) | TR 3.1 (boot.md) | **done** |
| K8 | `CLOSE` frees a channel only once its clunk is done (4ca58172) | TR 3.3 (files.md) | **done** |
| K9 | `RUN`'s loader bank (55340334) | TR 3.2 (written), status.md (written: the game's names to come out) | **done** |
| K10 | The number of calls: 97 (TR 3 README said 89, TR 1 "192 system calls", TR 9.5 "89 calls", MR's introduction 96) | TR 1, TR 3 README, TR 9.5, MR 00-about | **done** |
| K11 | `run.s` missing from TR 3's list of the kernel's files; `base/tools/` lists without `schedcheck.js`, `objcache.js`, `objjobs.js`, `bankcheck.js`, `images.js`, `cc65/` | TR 3 README, RM base | **done** |
| K12 | `ps`'s `FL` column (the debugger's): 02 is now `TF_FORE` | M 7.5 | **done** (7.5: 02 the foreground, 80 stopped) |
## 2. Drivers and modules

| # | Change | Where | State |
|---|---|---|---|
| D1 | `storage`: a card's block read clocks its 512 bytes in line, two at a time (d6ce6eba): about 164 cycles a byte | TR 4.3 (storage.md's speeds and timings) | **done** (about 13K a second; `/sd/v` now "faster", not measured again) |
| D2 | `cons`: a byte received with an overrun, framing or parity error is dropped; its keys at one look (a 256-byte table); three banks, not two | TR 4.1 (serial.md), M 13 | **done** |
| D3 | `ser`'s `serctl` has the rate only (the table marked it for flow control and counts) | TR 4.1 | **done** |
| D4 | `unpack`, a library module of the paged ROM (`UNPACK_BANKS`, at `$30` into its header's page): a general facility, written up with the game's names | TR 9.4 (libraries.md) | **done** |
| D5 | `dq0lib` in the paged ROM (rom.txt): it shows in `mods` and `/dev/mod`; the game's, not the system's. TR 9.4 has a section on it | TR 9.4 (the section out, a line left), M 11 (`mods`' listing) | **done** (TR 9.4: one line; M 11: one line under `mods`) |
| D6 | The numbers library's `ARITH` ($A096, numbers.def) and `OPTIONS` ($A093) not in the entries table; `r4` and `.Y` for `ARITH` | TR 9.4 | **done** |
| D7 | The game's name in TR 4.1 ("terminal both") and M 16 | TR 4.1, M 16 | **done** |
## 3. The shells, the commands and the disks

| # | Change | Where | State |
|---|---|---|---|
| C1 | `bankrun` (a RAM program: a bank program's child called N times) and `scom` have no entries | MR 2, M 11, TR 7 | **done** |
| C2 | `new-window`, not `newwin`; the RAM programs' list without `bankrun` | MR 2, TR 7, status.md | **done** |
| C3 | Options: `--` ends them (the tools' library); letters join only for the library's tools, not rc's | MR 2's introduction | **done** |
| C4 | `df`, `free`, `ps`: an option they don't take is `usage`; `ns`'s cases; `ps`'s states (`call`, `new`, `blocked`, `stopped`); `sort -n` integers only and `too big`; `tail`'s window 8K to 16K; `xmodem`'s statuses; `db`'s statuses; `dis` reads bank programs; `as`'s `.s` check; `edit +n` before each file; `hylang` takes arguments after its file; `ls -l`'s first column `d`, `a` or `-` (and no `/` in the long form) | MR 2, M 9, M 11 | **done** |
| C5 | M 11: "no arguments prints usage" true only of those that need them; `mv` can't move a directory at all; `basic`'s arguments | M 11 | **done** |
| C6 | `/lib/shell`'s line must be a path (`/bin/rc -l`): init doesn't search `$path` | M 8 | **done** |
| C7 | rc's profile is always `/rom/lib/profile` (only HyForth's and hylang's go through `/lib`) | TR 5, the ROM disk's README | **done** |
| C8 | HyForth's shell puts `task`, `path` and `prompt` in the environment as it starts (55340334) | TR 6 (hyforth.md), TR 4.2's `/env` example, M 8 | **done** |
| C9 | `/lib/as` holds the assembler's includes, not its samples (they are on the card) | TR 7 | **done** |
| C10 | The card's contents: `games/` (hmchar), `bench/mandel*` | TR 4.3, RM reborn | **done** |
| C11 | hmchar (on the card, in C, HyForth and hylang): occupations by class and sex, `-u` culture, the deity a choice, `-s` seed, tongues and scripts, family wealth, its bank program `hmocc.bp`; its libraries `harn.fs`, `harn.hl`, `harn.h`, `dice.h` | M (the card's programs), TR 6 (the libraries' tables), TR 9.2 | **done** |
| C12 | The ROM disk's own README (`/rom/README`) is out of date: what's in `bin`, `songs`, no `sample` | the ROM disk's README (`reborn/romfs/README`) | **done** (and so the ROM disk's image changes with the next build) |
| C13 | RM reborn's modules and programs rows name programs as modules; 45 programs, 37 of them bank programs | RM reborn | **done** |
## 4. The languages and the numbers

| # | Change | Where | State |
|---|---|---|---|
| L1 | HyBASIC's banner at the console: "HyBASIC (QuickBASIC's kind), BYE to end" (fdec4dfd) | TR 6 (hybasic.md), M 23 and every transcript that starts BASIC | **done** |
| L2 | HyBASIC does some arithmetic itself: whole `/`, `FIX(a / b)`, `INT(a / b)`, 32-bit products; heap operands to `ARITH` | TR 6 (hybasic.md) | **done** |
| L3 | hylang: `quot` and `rem` built in, `div` and `mod` on them (67cbd3ab); `random-seed` (ec84c022); `read-lines` any size (7535a34f); fixnums' `*` by quarter squares; the REPL's messages in the fourth bank | TR 6 (hylang.md: `random-seed`, the lost `\`), M app B (the lost `\`), MR 5 (its `div, mod` entry to its source) | **done** |
| L4 | HyForth's `numbers.fl`: small integers itself, `n/trunc`, `n@`/`n!` (210befbf, cc5752f9); the number stack holds 64 | M app A, MR 4 (`forth-own-numbers.md`), TR 6 | **done** |
| L5 | The speeds: the benchmarks (`bench/mandel*`), "How fast"'s table and HyBASIC's ratio | TR 6 README, TR 6 (hyforth.md's 109 s) | **done** (bench.js run again: HyForth 9.4 s, hylang 16.8 s, BASIC 52.6 s; the Mandelbrots timed) |
| L6 | status.md: the November numbers work, `numbers.fl`'s size | status.md | **done** |
## 5. The C and assembly SDKs

| # | Change | Where | State |
|---|---|---|---|
| S1 | The C library split by call (`hytime.c`, `hytask.c`, `hyns.c` ...): a program links only what it calls | TR 9.2 (c.md), RM sdk/c | **done** |
| S2 | `hy_taskfore`, `hy_sem_wait`; `dice.h`, `harn.h`, `bankprog.h`, `child.cfg`; the `harn` sample | TR 9.2, TR 9 README | **done** |
| S3 | `bank.cfg` and `BSSPAGE` (module3.cfg) | TR 9.1 (assembly.md) | **done** |
## 6. The emulator, the tests and the build

| # | Change | Where | State |
|---|---|---|---|
| E1 | **A fault found:** the browser emulator didn't boot (acia.js read `process.env` in the page's worker, c0114fe3). Fixed in dd458095; the page in `bin/` is made again by the next build | code | **done** |
| E2 | Three RAM modules by default, 1 to 3, `HYDRA_MODULES` (aad42df1) | M preface's box, M 2, M app H, RM base's boot excerpt (TR 8 written) | **done** |
| E3 | The WebAssembly core (`base/sim/core65`, Rust; `core65.js` committed; `HYDRA_CORE=js`); its speed (90 to 190 MHz of the Hydra's cycles) | TR 8, RM base, RM reborn | **done** |
| E4 | run.js's options: `--win32-input`, `--flow`, `--pc-damage`; `--input`'s `\t`; `--watch MODULE:LABEL` | TR 8, M app H | **done** |
| E5 | The browser's console: dead keys and an IME (fdec4dfd); the page is about 2.5 MB | TR 8, M 2.1, EG t03 | **done** |
| E6 | The build: `od65`; Rust optional; `--both`, `--clean`, `--no-cache`, `--quiet`, `games`; the cache (`obj/cache`, `HYDRA_BUILD_JOBS`, `HYDRA_BUILD_CACHE`...); `obj/build.failed` and the test runner's refusal | TR 8's building, RM (written in part) | **done** |
| E7 | The tests: suites (`tests/suites/*.js`), `--changed [REF]`, `--near`, `--list`, `--tier`, `--seed`; budgets that are trends (`trend: true`, `trends.json`); `obj/testtimes.json`, `obj/imgcache`; `TRANSCRIPTS=DIR` and `sentdiff.js`; the bank-window guards (`GUARDS`) | TR 8's tests, RM reborn's tests row; TESTING.md (the game's and the general mixed: its general parts summarised in TR 8) | **done** (TESTING.md: only what fails corrected; its game content left) |
| E8 | Development tools in no book: `nprof.js` (`--fl`), `speed.js`, `callxcheck.js`, `fnumxcheck.js`, `schedcheck.js` | TR 8 | **done** (TR 8's tools for development) |
| E9 | M app H: run from the project's folder, not "the HydraOS folder" | M app H | **done** |
## 7. The board (V1.8D)

`board/` hasn't changed since 8490a9be. Read against the schematics' netlists and `hydra-16-1.8D.csv` (216 parts,
2,234 joints on the main board: the manual's counts hold):

| # | Finding | Where | State |
|---|---|---|---|
| B1 | quirks.md names `board/CHANGES-1.8D.md`, which isn't in the tree (only on the V1.8D branch) | TR 2.6 | **done** |
| B2 | quirks.md: shared bank IDs are `$x4-$x7` (U28) and `$x8-$xB` (U27); `$F4-$F7` is a task's view | TR 2.6 | **done** |
| B3 | architecture.md: U20 is enabled by A3 *equal* to A2 (it decodes `$FFF0-$FFF3`, `$FFFC-$FFFF`) | TR 2.1 | **done** |
| B4 | architecture.md: task RAM's select isn't qualified by PHI2 (U7's ~CE is A15, ~WE is `RWB_M`); a quirk of its own | TR 2.1, TR 2.6 | **done** |
| B5 | The YM2151's status is read at `$FF41` (as the software and app F have it), not `$FF40` | TR 2.1, TR 2.2 | **done** |
| B6 | T0-T3 reach task RAM through U21 (`T_M0-3`); the zero-page decoders see `$0000`/`$0001` only; `RWB_M` from U61, levels not strobes | TR 2.1, TR 2.3, TR 2.7 | **done** |
| B7 | "15 memory cards" is 15 modules (one or two a card); "+5 V standby" goes to C51 only; the '020A and '040 need the image repeated | TR 2.1, TR 2.3 | **done** |
| B8 | The mixer is on sheet `Sound` (`Mixer.kicad_sch` is an old 1.2B sheet outside the hierarchy); `hydra-16.csv` is an old BOM, `hydra-16-1.8D.csv` the current | TR 2.2, TR 2.6 | **done** |
| B9 | The console's flow control is XON/XOFF (CTS gates only the Hydra's sending), not RTS/CTS | TR 2.2, TR 2.4, TR 4.1 | **done** |
| B10 | building.md: the serial cable male to female; test H's pins; "memory card" for module; the resistors | TR 2.4 | **done** |
| B11 | layout.md: J3 is a female DE-9 | TR 2.5 | **done** |
| B12 | cards.md: the breakout card's J9 pin 1 (SND_CLK); the through-hole card's J1 labels; a dated aside | TR 2.7 | **done** |
| B13 | parts.md: a shunt for each module | TR 2.3 | **done** |
| B14 | M 3: the Vera X plugs into its glue board, wired to the breakout card; M 4: U46, U47 and J4 not used; M 5, app I, SC u05: U4 is the SPI select, not an address decoder; app I: U58-U61 the CPU's bus buffers, the card's U1 socket, U42 and IC9; app F: lines 5-14 are the slots' IRQ A and B | M 3, 4, 5, app F, app I; SC u05 | **done** |
## 8. The transcripts

The replay at the start (`check.js`): the manual 26 of 345 blocks differ, the reference 3 of 510, the companion 1 of
11, the guide 12 of 103. The causes: HyBASIC's banner; the ROM's modules (`unpack`, `dq0lib`); the card's files
(the free space, `du`); the sizes and addresses of the kernel and the programs; the dice (the clock seeds them, and
quicker code drew other numbers: the guessing games' searches to be made again, and the prose about them read).

| # | Item | State |
|---|---|---|
| T1 | The manual's, the reference's, the companion's and the guide's sessions replayed again, re-captured with `check.js --fix`, and the prose around each changed one read | **done**: 970 blocks, none differing, against the images as the source now makes them (`/rom/README` is new: the images committed in `bin/` are a build behind it) |
| T2 | `xref.js` | **done** |
| T3 | The five PDFs | **done** |
## 9. The open questions, answered

The user answered three questions on 2026-11-27, and then decided Q1's follow-up (Q1b).

| # | Question and answer | What changed | State |
|---|---|---|---|
| Q1 | Which side is which? "The left and right audio channels are swapped on the board": the netlist wires the YM3012's CH1 (the chip's left, the L bit of `$20 + ch`) through U42, C91, R4 and IC9's second summer to `AUDIO_R` (J26's ring), and CH2 (R) to `AUDIO_L` (the tip). Slot 0's `SND_CL0`/`SND_CR0` and J29 aren't swapped | **The emulator didn't match the board**: it gave the chip's left to the left. `base/sim/lib/ym2151.js` swaps them now (ef800920), and the sound test checks a YM2151 channel panned left is heard on the right only, a PSG one on the left. The books: TR 2.6 (a quirk of its own, with how to pan on this board: `$40` in bits 7-6 the right speaker, `$80` the left), TR 2.2's audio path, TR 4 (`pan`, MML `p`), TR 6 (`snd-pan`), TR 8, M 15 (a note in 15.1; `pan`, register `$20`, MML `p`), M 20, SC project 3, MR's `snd-pan` entries (2d13c6ee). The words that name the chip's side, not the board's, left as they are: the driver's `pan CH left\|right` (`SND_PAN_LEFT`/`RIGHT`, `snd.s`'s `cmd_pan`), HyForth's `snd-pan` (1 left, 2 right), hylang's `snd-pan` (`:left`, `:right`), C's `snd_pan` (`SND_PAN_*`), MML's `p l`/`p r` (`play`'s `mml.inc` and `hysong.js`), and BASIC's `SOUND "pan 0 left"`: on channels 0-7 each plays on the other side | **done** |
| Q2 | Which 74x139 is the memory card's U1? "Usually installed as 74F parts, not HC or LS" | The user changed the cards' schematics and PCBs to 74F139 (33bc9227); `bom.js` and `layout.js` run again, so TR 2.3's parts and TR 2.5's layout say 74F139 (3c772550: nothing else in their tables changed). By hand: TR 2.7 (cards.md), M 4 (the parts, and the caution about a 74LS139 against a 74F139, which now names U1 with U26), M app I, SC unit 4 (19fc4282) | **done** |
| Q3 | `random-seed` past 32767? "Numbers above 32767 should be rejected" | **The code didn't reject them**: a run gave 32768 and 40000 the same numbers as 32767. Now it does, "'random-seed' expects a whole number, 0 to 32767" (27035cf0). The run found a second fault, in `n_whole` (every whole-number argument of hylang's): it read an integer of 3, 5, 7 ... bytes as its low byte, so 100000000000 seeded as 0 (the clock) and 70000 as 112; three bytes or more is now past 16 bits. `quot.hl` checks the range. The books: TR 6 (hylang.md), M app B, SC card 5, MR's `random-seed` (hylang-own-numbers.md, r5 made again) (afa0b909). `games/hmchar/hmchar.hl`'s comment on `-s` ("1 or more: random-seed's") left: `reborn/games` was another's to change | **done** |
| Q1b | The words that name a side play the YM2151's channels on the other speaker: what to do? "It should be a configuration setting in the sound driver so that, when the new board comes out with the channels switched, it can be swapped back" | **The driver makes up for the board**, by default: `fmswap` (ab37f93e). With it on, every `$20`-`$27` the library writes goes to the chip with its L and R bits swapped (`set`, through `ym_pan`): `cmd_pan`, MML's `p` (its `$20`s and `SND_R_PAN`), a patch's or a drum's load, a song's raw registers, the reset's and the bell's; `/dev/snd` reads them back as written. It starts as `hw.inc`'s new `YM_LR_SWAPPED` says the board is (1, V1.8D's: on); `/dev/sndctl` takes `fmswap on\|off` at run time (the eight channels' `$20` written again) and reads as `fmswap on` after `channels`; `reset` leaves it. Across boots: the ROM's default (`YM_LR_SWAPPED = 0` in `base/include/hw.inc` for a straight board), or a line in the login shell's profile on a card (HyForth's `/sd/0/lib/forth/profile.fs`), the way the books already keep a user's settings. **The emulator**: `run.js --fm-straight`, and the browser page's Setup checkbox, a board with them straight; V1.8D's crossing stays the default (fe62a144). **The tests**: `sound` (fmswap on, left heard on the left; off, on the right; the PSG's on the left), `fmstraight` (on, right; off, left), `snd` (the chip's `$24` and `$25` crossed), every state read with its `fmswap on` line, and dq0's `YM_KEYPANS` giving the speaker heard (efdf2273). **The books** (the commit after): TR 2.6 (the quirk: the driver makes up for it, how to turn it off and keep it off; the chip's own bits as before), TR 2.2, TR 4 (`sndctl`'s state, `pan`, `fmswap`, `reset`, "The speakers", MML `p`, how it works), TR 6 (`snd-pan`), TR 8 (`--fm-straight`); M 2.1's Setup (Figure 2-2, a screenshot made by hand, not taken again: it hasn't the new checkbox) and M app H (`--fm-straight`), RM (reborn's README: `--fm-straight`), M 15 (15.1's note, 15.3's `pan`, `fmswap`, `reset`, the state and a straight board's profile line, 15.5's `$20`, 15.6's `p`), M 20 (`snd-pan`), SC project 3 (`p l` and `p r` as they were), MR's `snd-pan` (forth-own-devices.md, hylang-own-libs.md; r4 and r5 made again by `wordref.js` and `formref.js`). EG project 3's worked extension (`A p l`, `B p r`) is true again as it stands. The sessions replayed (`check.js`, all 970 blocks): beside 15.3's state, 10 blocks came out a little different, the boot's timing moved by the driver's few more bytes (the same blocks matched at 508722b7): `ps` and `top`'s CPU figures (M 5.3, 7.x, 11, 17's `/proc`, EG's lab answers 1 and 2), SC project 7's time (2.675 seconds), and M 25's HyForth guessing game, whose secret is now 91 (its guesses chosen again, a binary search: right in 5); re-captured with `--fix` and the prose around each read. The PDFs made again | **done** |
## Left out, to confirm

* `dq0lib` in the paged ROM: it shows in `mods`; the manual and TR 9.4 give it one line, "a game's own library, which this book doesn't cover".
* `unpack`: documented as a general library (TR 9.4, a line in M 11), though only the game uses it and its packer is the game's (`games/dq0/ovlpack.js`, not named).
* `harn` and `dice` (the C SDK, `harn.fs`, `harn.hl`): documented as general libraries, used by hmchar and the games.
* hmchar's bank program `hmocc.bp` is on the brief's list of the game's; it is hmchar's own (the culture, the occupation, the profile), so M 6.8 names `lib/hmchar`.
* TESTING.md is mostly the game's; only its sentence on which budgets fail was corrected. The game-only tools (`scenes.js`, `lineprof.js`, `hubown.js`, `soak.js`) are in no book. There is no general `-S` scene option: scenes are the game's tests' alone.
* Not measured again: `/sd/v`'s speed (TR 4.3 says "faster"), and the danlang emulator's against the WebAssembly core (TR 8 says its ratio was against the JS CPU).

## Handover

Nothing left: every item above is done, the four books' checks pass (`check.js`, `xref.js`), and the five PDFs are made again.
