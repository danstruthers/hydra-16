## **The events: a review, their tests and samples**

*Built* (28 December 2026); in the emulator only, on both boards' models, not yet on a board.  The user asked for "an exhaustive
look at the existing event system", "much more robust testing", a sample library, better performance and more general usefulness.
The events themselves are [EVENTS.md](EVENTS.md)'s.

**In short:**

* **Two faults were found**, both in HydraOS 2.0 as released, and mended: a HyBASIC program could end without a
  word, and in all three languages a handler that signalled itself kept the keys and the timers out for ever.
* **What was slow with many handlers or timers is 1.75 to 4.4 times as quick**, and hylang's library loads in an eighth less
  time.  The simplest cases cost up to 17% more, and a HyBASIC signal that nobody asked for half as much again (430 cycles): the
  price of the second mend, and of finding names by a hash (the table below).
* **More can be waited for**: files in HyForth, and everything in C, which had no events at all.
* **Fourteen new tests**, among them random programs held to a model of the rules, and **ten samples**.

### **The faults**

1. **HyBASIC: `SIGNAL("name") ON` with no `ON SIGNAL` yet.**  At the next `SIGNAL "name"` the event was given to a handler that
   wasn't there: a jump to `$FFFF`.  The program ended, with no error.  The signal is now kept till there's a handler, and those
   after it have their turn (`sq_next`, `modules/basic/events.inc`; the test `evlater`).
2. **A handler that signals its own event again**, the natural way to do a long job a piece at a time, kept everything else out in
   HyBASIC, HyForth and hylang: the queue was never empty, and the timers, keys and files were looked at only when it was.  What's
   signalled now goes in **rounds** (what waits now, in order).  Between two, the others have a turn: at each new tick in HyForth and
   HyBASIC, every 4 ticks in hylang, where a look costs more.  A timer and a file take turns too, so neither keeps the other out
   (the test `evturns`).

### **What it costs**

Cycles for each event, on a 2.0A board; a 1.8D's are the same to about 5%, at half the speed.  In brackets, how many times
quicker than before (below 1: slower).  **hylang's column is as it was before [its core went native](EVENTNATIVE.md)**, the next day.  `node sim/measure/evbench.js` measures them, and `sdcard/bench/events.*` run on a board too.

| | hylang | HyForth | HyBASIC |
| :--- | ---: | ---: | ---: |
| The library loaded | 12,743,000 (1.14) | 644,000 (0.89) | |
| `round`: a signal, a run | 69,100 (0.85) | 2,450 (1.07) | 3,580 (0.92) |
| `burst`: twenty signals a run | 41,900 (1.04) | 1,580 (0.99) | 4,920 (0.91) |
| `unasked`: one with no handler | 34,500 (1.10) | 760 (0.99) | 1,290 (0.67) |
| `fan`: eight handlers | 122,200 (0.92) | 9,380 (1.13) | |
| `wide`: one among 24 handlers' | 90,400 (1.86) | 5,640 (1.75) | 5,160 (4.38) |
| `chain`: each signals the next | 48,300 (0.89) | 1,700 (0.92) | 3,040 (0.88) |
| `timed`: a timer, of many | 94,900 (2.33) | 2,950 (1.02) | |
| `pending`: a signal, timers waiting | 74,900 (0.89) | 2,830 (1.03) | |
| `waits`: an `await` | 179,000 (1.13) | 2,470 (0.86) | |
| `lines`: a command's line | 122,400 (1.11) | | 30,100 (1.00) |
| A key, to its handler's first letter | 71,500 (0.99) | 15,100 (0.97) | 22,400 (0.99) |

A program that only waits leaves the CPU nearly all free: 3.3 to 4.1% is in use (6.6 to 8.2% on a 1.8D), the system's own with it.

What made the difference:

* **hylang**: two built-ins, `events.for` (an event's handlers for a source) and `events.put` (a timer into its place), in place of
  loops; and what a program seldom comes to (notes, tables of its own, clearing) is compiled when it's called again,
  not as it loads.  `gensym` and `banks` moved to the slower
  table to make room.
* **hylang's heap** takes banks till three times as many pages are free as are used (it was as many).  Collections take half the
  time in all; a program's own speed changes by about 3%, but it stops for them less often.  It still leaves 8 banks free.
* **HyBASIC** finds a signal's name by a hash, in bank 5 (its first bank is full).
* **HyForth** looks at its handlers once for what's to be read, not at every step.

Tried and left out: hylang's `signal` doing its own work, and a round given in one loop: neither was quicker.  And most of hylang's
library compiled only as it's used: it loaded 1.3 times as quickly, but a page's first click took half as long again on a 1.8D.

### **What's new to use**

* **HyForth**: `fileid ev-ready` ([how](../../06-languages/hyforth.md#events)), `ev-buf`, and `sh-open`.
* **C**: `event.h` ([how](../../09-programming/c.md#events)), and under it `hy_fd_wait` and `hy_read_now` in the base's `hydrabase.h`,
  for any system made on the base.  They're linked into each program: the C library in the ROM is as it was in 2.0.
* **The samples**: `/sd/0/sample/events` (`stopwatch.hl`, `jobs.hl`, `react.hl`, `primes.hl`, `metro.fs`, `stamp.fs`, `lights.bas`,
  `snake.bas`), `/sd/0/sample/c/stamp`, and in assembly `/sd/0/sample/either`.

### **The tests**

`tests/suites/events.js`; their programs are in `tests/events` and `tests/ram/t_event`.

| Test | What it holds |
| :--- | :--- |
| `evfuzzhl`, `evfuzzfs`, `evfuzzba` | 120, 120 and 200 programs made at random (`tests/evfuzz.js`), each also run by a model of the rules, which says what each handler must be given, in what order.  `EVFUZZ='SEED COUNT'` runs others |
| `evturns` | Everything's turn beside a handler that never stops signalling, in each language |
| `evready`, `evlater` | HyForth's files; HyBASIC's signal with no handler |
| `evlimits` | One more than each table holds; errors in handlers; runs inside runs |
| `evsoakhl`, `evsoakfs`, `evsoakba` | 4,000, 60,000 and 21,000 signals with the memory or the stack as it was; timers by the dozen; keys in one burst, none lost |
| `evcost` | What an event costs, held to a budget a sixth over today's |
| `cevents` | The C library's |
| `evsampc`, `evsamples` | Every sample, run with keys typed |

The first test of the heap (`heap`) counted free pages, so a bank taken early looked like a difference; it now counts what's used.

### **What the model doesn't say**

Notes, `await` and `start`, and a run inside a handler aren't in the random programs: the older tests (`hyevents`, `hywait`,
`fevents`, `bevents`) and those above have them one by one.

### **Left to decide**

1. **hylang's events in native code**: done the day after, [EVENTNATIVE.md](EVENTNATIVE.md): an event in 17,700 cycles, not 41,900.  (This said
   that hylang's banks had no room for it: they had.)
2. **More than one timer in HyBASIC.**  QuickBASIC has one; `ON TIMER(n, s)` would be the Hydra's own.
3. **HyForth's timers past 65 seconds**: their milliseconds are one cell.
4. **The library already loaded** when hylang starts, in its snapshot: 1.5 s less for a program that uses events, and some of every
   program's memory.
