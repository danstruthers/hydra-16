# Testing: the tests a change can affect, and the tiers of checks

Several agents build at once on one machine. If each runs the whole suite (252 tests) several times, plus
RULES=null, the soaks and dq0answer at three waits, the machine spends most of its time testing. So each agent runs
only the tests its change can affect while it works and before it reports, and the lead runs everything once a
round, after all the merges.

## The selector: `--changed`, `--near`, `--list`

`node sim/test.js --changed [REF]` runs only the tests that the files changed since REF can affect. The default REF
is `reborn-game` (its merge base with HEAD). `--changed=REF` names another. The files are everything committed since
the merge base, everything staged or not, and the new files git doesn't ignore.

- Each file maps to areas through the table in `tests/areas.js` (`rules`: the first rule that matches the path).
  For example, `base/kernel`, `reborn/modules/rc`, `reborn/sim` and `reborn/tools` run every test.
  `reborn/games/` and `reborn/bank/` run the game's tests (dq0..., hmchar...). `reborn/modules/basic` runs BASIC's
  tests and those that see the ROM's layout. `tests/mod/t_task` runs the tests that boot `t_task`. The design
  documents (`*.md` in games/, docs/, manual/) run nothing.
- A path that no rule names runs **every** test. A `word:NAME` rule that matches no test runs every test too.
- `tests/tests.js` maps by its entries. A changed line inside a test's entry runs that test. A changed line in a
  helper (a top-level declaration) runs the tests whose entries use that helper, directly or through other helpers.
  A changed line in the requires or the exports runs every test. A changed comment outside an entry runs nothing.
  The selector's own test, `tiers`, runs whenever `tests.js` changes.
- A test's areas (`areasOf` in `tests/areas.js`): its modules (`mod:t_rc`), `dq0`, `hmchar`, `sdcard`, `pc`, `c`,
  the languages' and libraries' (`basic`, `forth`, `hylang`, `asm`, `numbers`, `sound`: by the words in its entry
  and its helpers), `layout`, a test's own `area: [...]`, and the game's finer areas.
- The game's finer areas are for `--near`: `fight`, `parser`, `map`, `gear`, `money`, `senses`, `denizens`, `theme`,
  `time`, `body`, `save`, `screen` (`NEAR` in `tests/areas.js`, by the dq0 tests' names). A new dq0 test can go in
  one there, or take an entry tag `near: ['fight']`.

`--near AREA,...` runs the tests of those areas, plus any tests named: `node sim/test.js dq0shield --near fight`.
An area can be any area a test has (`fight`, `basic`, `mod:t_rc`), or a test's name.

`--list` prints what would run and why, without running anything. It shows the files changed, each file's areas,
and each test's reason: `node sim/test.js --changed --list`.

With RULES=NAME and no tests named, the runner still takes only the meaning checks (`meaning: true`). Combined with
`--changed` or `--near`, it takes the meaning checks among the tests those select.

After a run, `obj/testtimes.json` has each test's wall time and cycles (a 2.0A board's run: `obj/testtimes20.json`).

## The board: `HYDRA_BOARD`

The tests' machine is a 2.0A board. `--board 1.8D` (or `HYDRA_BOARD=1.8D`, which the soaks and `sim/run.js` take too) makes it
a 1.8D, and `--board both` runs the tests on one and then the other. The paged ROM is the same; the BIOS ROM is the
board's. A cycle is then 7.16 MHz's: a test's limit (`cycles`) is doubled there, a second in a test's own check is
`3579545 * clockOf(m)`, and a budget (`max`) can be a function of `{ board, clock, acia }`. The emulator's typist keeps the same time on both
(its keys and waits are twice as many cycles there); the wait `\u0104` is 2M cycles on either, for a line typed as a
program is part way through its work. A test marked `skip20` (its reason) isn't run on a 2.0A board, and
the run says so: `SKIP`.

## The machine's memory: `HYDRA_MODULES`

Each test's machine has three RAM modules (48 banks, 384K a task), as the user's board has (`DEFAULT_MODULES` in
`base/sim/lib/machine.js`, which `sim/run.js`, the test runners, the soaks, the browser's emulator and the danlang
emulator all use). To run a whole suite with fewer, set `HYDRA_MODULES=N` (1 to 3) in the environment, or give
`--modules N` to `sim/test.js`: `HYDRA_MODULES=2 node sim/test.js --tier lead`. The tests' processes, the tiers' steps
and the soaks inherit it, and the summary line names it. A test that sets its own `machine.modules` keeps its own.
`sim/run.js --modules N` sets one run's.

## The tiers

**1. While working**: the agent's own tests, and `--near` its area:

    node sim/test.js dq0shield dq0dens --near fight

**2. Before reporting** (the brief's checks): everything the change can affect, in one command:

    node sim/test.js --tier report

This runs, one step after another with one summary at the end:

- `node sim/test.js --changed=reborn-game`: only the game's tests when only games/ changed. It includes dq0answer
  at DQ0ANS_WAIT=0 whenever the game changed.
- `RULES=null node sim/test.js --changed=reborn-game`: the meaning tests among those.
- The parser's checks (`commandmatch-test.js`, `commandmatch-test.js --mean`, `commandcorpus.js`), when a grammar
  file changed (`GRAMMAR` in `tests/areas.js`: `games/dq0/commands.*`, `games/dq0c/`, the command tools,
  `resolve.c`).

`--tier report --changed REF` uses another REF. `--tier report --list` shows each step and what it would run.

**3. The lead, once per round after all the merges**: everything:

    node sim/test.js --tier lead

This runs the whole suite on each board (dq0answer at DQ0ANS_WAIT=0 in it), RULES=null's meaning tests, the soaks
(`soak.js -n 200`, `-n 60 -fight 0.8` and `-n 20 -life 3 -same`), dq0answer at DQ0ANS_WAIT=1 and 2, and the parser's checks.
The plain soak hardly meets a denizen in 60 turns.  `-fight` plays scenes (a hostile theme, foes brought near as none come), tells the
blows, the foes felled and the deaths, and fails a run with too few (until 2026-11-04 it was the plain soak over again: its first 100
lines the same).  `-life` plays dungeons in sequence in one save's folder, through dq0life and dq0acct: death, leaving, solving, quitting
and going on, hard mode, the time between's questions answered at random, the record judged after each game.

A soak's machine powers up the same each run (`-power N`, 1 by default), so one tree's seed plays the same game every time and its
failure can be chased; until 2026-11-04 its RAM was random, the tasks' timings other each run, so other words at the player's prompts,
so other commands.  A change to any code still shifts a seed's game: the player reads the words as they fall.  `-same` plays each game
again with its commands and scenes as they were, on a machine powered up otherwise, and fails unless the world's events, the denizens'
and the replies are the same (the turns pace's rule, dq0turnsame's, for every game the soak plays; rest paid in other slices, the same
in all, allowed).

## Keeping it safe

The selector errs on the side of running more. The lead's whole run each round catches anything the selector
missed. The `tiers` test checks the selector itself:

- The tests files read as entries.
- Sample paths map to the tests they must run, and not to the tests they mustn't (`CASES` in `tests/areas.js`).
- tests.js's lines map to their entries, their helpers' tests, or every test.
- Every area a rule names is some test's.
- `NEAR`'s names are tests.

When you add a rule, add a case for it. When you add a non-game test that depends on a language or a library,
check `node sim/test.js --list --near basic` (or the area you mean) shows it, or give it `area: 'basic'`.

## What the tiers save

These figures were measured on 2026-10-29 with `-j 8`, while other agents shared the machine. Times are each test's
own process's wall time, summed (`obj/testtimes.json`). Cycles are the emulated machine's.

| Area | Tests | Cycles | Share of cycles | Process time | Share of time |
|---|---:|---:|---:|---:|---:|
| The game's (dq0...) | 105 | 101.1G | 84% | 150 min | 86% |
| hmchar's | 2 | 2.5G | 2% | 3 min | 2% |
| hylang's (hy...) | 14 | 5.6G | 5% | 7 min | 4% |
| The rest of HydraOS's | 116 | 11.3G | 9% | 15 min | 8% |
| The base's | 16 | 0.2G | 0.1% | 0.3 min | 0.2% |
| **The whole suite** | 253 | 120.6G | | 175 min | |

The whole suite took 22 minutes of wall time at `-j 8` on the shared machine (12 to 14 minutes when it was
quieter). RULES=null's 43 meaning tests add 31% of the suite again. One dq0answer run takes about 75 to 90 s.

What `--changed` runs, for some sample diffs:

| What changed | Tests | Share of the suite's time |
|---|---:|---:|
| The game only (games/, its rebuilt bin/ images) | 107 | 88% |
| The game, and a new dq0 test entry in tests.js | 108 | 88% |
| The design documents only (HOUSE.md ...) | 0 | 0% |
| The BASIC module | 18 | 1% |
| The hylang module | 36 | 7% |
| A program (edit) | 15 | 1% |
| A test module (t_task) | 1 | 0% |
| The kernel, the emulator, an unknown path | 253 | 100% |

The game's tests are most of the suite, so for game work `--changed` saves only the other eighth. The report tier
saves more by leaving the soaks and dq0answer at waits 1 and 2 to the lead's single run each round. The working
loop saves the most: a `--near` area is 4% to 26% of the suite (`fight` 17%, `parser` 8%, `map` 26%, `gear` 17%,
`money` 6%, `senses` 12%, `time` 10%, `screen` 4%).

One report as the brief's checks were, against the report tier, for a game-only change on the same machine:

| Step | Before (every agent, every report) | `--tier report` |
|---|---|---|
| The suite | the whole suite, 253 tests, about 22 min | 107 tests, 14 min |
| RULES=null | 43 tests, about 5.5 min | 43 tests, 5.5 min |
| The soaks (`-n 200`; `-n 60 -fight 0.8`; `-n 20 -life 3 -same`) | about 5 min + 2 min + 3 min on eight cores (2026-11-04) | the lead's |
| dq0answer at waits 1 and 2 | about 3 min | the lead's |
| The parser's | always | only when the grammar changed |
| **Total** | about 60 min | about 20 min (measured: 19 min 44 s) |
