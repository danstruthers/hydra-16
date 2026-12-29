## **Events in hylang, HyForth and the BASIC, and continuations in hylang**

*A plan* (December 2026), approved by the user on 22 December 2026 (their decisions are the last section).
**All of it is built** (below: "As built"; step 7's is in [SCOPES.md](SCOPES.md), step 8's in [FREEZE.md](FREEZE.md), and
step 9's in [SEAL.md](SEAL.md)).  On 26 December 2026 the books' egg timers, an event loop in each language, and a sealed
conversation were tried on the user's board, a 1.8D, and worked.  A review of it all, its speed and its tests is in
[EVENTLIB.md](EVENTLIB.md) (28 December).

An event is something that happens while a program waits: a key, a time come, a note, something to read.  The user's
alternative web (GRID and SURF: documents in IDML, fetched over 9P, scripted in danlang or hylang) needs them, and it
needs a script that can stop in the middle, wait for an answer and go on.  Both were tried first in danlang, in its
`feature/grid` branch (`lib/events.dl`, `prompt` and `pause`, `freeze` and `thaw`), and its tests pass.  This is how
they'd come to the Hydra: the same events in all three languages, and continuations in hylang.

**In short:**

* **One model**: a source, an event's name, a handler.  A handler runs only while the program waits (`run-events`), so
  a program with no events pays nothing.  The BASIC alone also runs them between statements, QuickBASIC's way.
* **hylang can have events now.**  The prototype's `events.dl` runs on today's hylang with one word changed (`prompt` to
  `do`), and all 28 of its checks that don't wait in the middle of a handler pass.  What's left is making it quick.
* **The kernel needs one new call**, a wait for several files, a time or a note, whichever is first (built: `FD_WAIT`; and
  a second small one, a read that doesn't wait: `READ_NOW`).
  Without it the languages look for keys 50 times a second, which works and takes about 7% of the CPU.
* **Continuations fit hylang well**: its evaluator keeps everything it has still to do on a stack of its own, as plain
  values.  Kept in memory, they're a small piece of work.  As text (`freeze`, `thaw`), they're the big one.
* **Their price is speed**: code that can be stopped part-way is evaluated, not compiled, so it's 2 to 15 times slower.

### **The model**

* **A source** is where it happens: `:keys`, `:notes`, a file or a device that's open, a timer, or any value of the
  program's own (`:door`, a page's element).
* **An event** is its name: `:press`, `:ready`, or one of the program's own.
* **A handler** is a function given the source and the event's data.
* **Signalled events wait in a queue**, in order.  `run-events` takes them one at a time and calls the handlers asked
  for, in the order they were asked for.  It returns when nothing more can come: the queue empty, no timer, and no
  handler for a source that signals itself.

What the sources are on the Hydra, and what's there for each today:

| Source | Event | What the kernel has now |
| :-- | :-- | :-- |
| `:keys` | `:press`, the key | `/dev/cons` opened again without waiting (`O_NONBLOCK`), and `rawon`: `key?` and `INKEY$` do this already |
| `:notes` | `:interrupt` (Ctrl-C), `:hangup`, 16-31 (programs' own) | `NOTIFY`.  hylang's and HyForth's `on-note` are over it; the BASIC takes Ctrl-C alone |
| A timer | its function called | `TICKS` and `SLEEP`: 200 a second, 32,767 ticks (163 s) at most in one sleep |
| A file or device | `:ready`, something to read | A read that doesn't wait answers `E_AGAIN` when there's nothing: a pipe, the mouse, the screen's frame, the GPIO edge, `ser9p` |
| The program's own | any | nothing needed: the language's queue |

**"Ready" needs no new request to the servers.**  A file is ready when a read that doesn't wait gives something, or
its end.  The language keeps what it read in the stream's buffer, for the handler to take.  Two things follow (as they
were seen before step 3; "As built" has what was done):

* hylang's `open` needs a way to say "don't wait" (it has none), and its streams need that buffer.  `read-line` now
  reads 64 bytes and gives back what's past the line with `SEEK`, which a pipe can't do, so the rest would be lost.
  (From the code.  No hylang stream is on a pipe yet but `stdin`, read a byte at a time, so nothing is lost today.)
* An ordinary file is always ready.  A file that takes seconds, one of `/pc`'s, can't say so: the read waits.  A
  program that wants to go on meanwhile starts a child that copies it into a pipe, and has the pipe's `:ready` (so
  hylang needs a child's output as a stream, too).  The web's fetches would be the same till the Hydra has a 9P client
  of its own ([9P.md](9P.md), "Not yet").

### **The names**

hylang's are danlang's, all of them: hylang's suite is danlang's own.

| | hylang | HyForth | BASIC |
| :-- | :-- | :-- | :-- |
| A handler | `(on source event f)` | `on-event ( xt source event -- )` | `ON ... GOSUB label` (below) |
| No more | `(off source event [f])` | `off-event ( source event -- )` | `ON ... GOSUB 0` |
| It has happened | `(signal source event [data [default]])` | `signal ( data source event -- )` | `SIGNAL name$ [, data$]` |
| Once, later | `(after secs f)` | `after ( xt ms -- timer )` | |
| Again and again | `(every secs f)` | `every ( xt ms -- timer )` | `ON TIMER(secs) GOSUB label` |
| Not any more | `(cancel timer)` | `cancel ( timer -- )` | `TIMER OFF` |
| Wait, and run them | `(run-events [secs])` | `run-events ( -- )`, `run-events-for ( ms -- )` | `SLEEP`, `SLEEP secs` |
| Stop, clear | `(stop-events)`, `(clear-events)` | `stop-events`, `clear-events` | |
| Wait in the middle | `(await source event)`, `(await-any list [secs])`, `(nap secs)`, `(start code)` | `await-event ( ms source event -- data flag )` | |

**HyForth.**  It has no `on` or `off` today, but in Gforth and many other Forths they set a variable true or false, so
they're left free.  `on-event` follows `on-note`, which HyForth has.  `pause` is taken (the other tasks' turn), and
isn't needed: `await-event` runs the other handlers inside itself till its own event comes.  That's simple, but two
such waits end in the reverse of the order they began.  A handler is `( source data -- )`.  Names of events are
constants, `ev-press`, `ev-ready`, `ev-note`, `ev-error`, and `event: door-open` makes one.  Times are in ms, as `ms`
has them.  It's a library, `events.fl`, over `facility.fl` (whose `key?` it shares).

**The BASIC.**  It has `ON n GOTO`, `ON n GOSUB` and `ON ERROR GOTO`, and its reference says QuickBASIC's `ON` events
aren't there.  These are QuickBASIC's, then the Hydra's own in the same form:

| Statement | What |
| :-- | :-- |
| `ON TIMER(n) GOSUB label`, `TIMER ON`, `OFF`, `STOP` | Every n seconds.  `STOP` keeps one that comes, for the next `ON` |
| `ON KEY(n) GOSUB label`, `KEY(n) ON`, `OFF`, `STOP` | A key by QuickBASIC's number: 1 to 10 the function keys, 11 to 14 the arrows.  `INKEY$` doesn't see it |
| `ON NOTE(n) GOSUB label`, `NOTE(n) ON` ... | A note: 1 is Ctrl-C, 16-31 programs' own |
| `ON INPUT(#n) GOSUB label`, `INPUT(#n) ON` ... | File n has something to read |
| `ON SIGNAL(name$) GOSUB label`, `SIGNAL name$ [, data$]` | The program's own.  `EVENT$` is the data, in the handler |

`KEY`, `NOTE`, `SIGNAL` and `EVENT$` would be new words.  A program with a variable called `KEY` must still compile, so
the first three are keywords only after `ON` and at a statement's start.

### **When handlers run, and what they may do**

* **hylang and HyForth: only inside `run-events`.**  A handler never comes between two steps of other code, so nothing
  needs locking, and a program that never waits never runs one.  A long piece of work can say `(run-events 0)` now and
  then.
* **The BASIC: in `SLEEP`, and after a jump is taken**: a loop's turn, `GOTO`, `GOSUB`, `CALL`, `RETURN`.  The
  interpreter looks for Ctrl-C at those places already (`bit intr`, `bmi`), so with no event on it costs nothing.
  With one on, the same test takes a longer way that looks at the clock, and at the keys once in 4 ticks.  A program
  can't run long without a jump, so it's QuickBASIC's "between statements" in all but name.
  * `SLEEP` ends when a handler has run, as QuickBASIC's does: `DO UNTIL done: SLEEP: LOOP`, the test straight before the
    `SLEEP` (step 10, as built, says why).
  * An event is held (`STOP`) while its own handler runs, till its `RETURN`.
  * A handler is the main program's code.  If a `SUB` was running, its frame is set aside meanwhile, as `ON ERROR`'s
    handler must have it.
* **One at a time.**  A handler runs to its end before the next is looked at.  It may do anything: ask for events, take
  handlers away (itself too), signal (those come after what's in the queue), stop the run.  A slow one makes the rest
  late.  `every` doesn't pile up: it's called once for the turns it missed.
* **An error in a handler** is signalled as its source's `:error`, with the event's name, the message and the code.
  With no handler for that, it ends `run-events`, which gives it: a hylang error, HyForth's `THROW`.  What's left in
  the queue stays there.  In the BASIC it's an error like any other: `ON ERROR`'s handler, or the program stops.
* **Ctrl-C** is what it is now, unless the program asks for it: the error `:intr`, `THROW` -28, `Break`.  With a
  handler for `:notes` `:interrupt`, it's an event.  But then a program stuck in a loop couldn't be stopped, so **a
  second Ctrl-C, while the first is still in the queue, is the ordinary error**.  danlang hasn't that rule: it would go
  into danlang first.  HyForth's is an event only while the program waits: during a handler it's `THROW` -28, so its
  core needn't change.  A kill can't be caught, as now.

### **What the kernel would need**

**What's missing** is a wait for several things at once.  `SLEEP` waits for a time, a blocking read for one server, and
a note ends either.  So timers and notes alone need nothing new: sleep till the next timer.  Keys or files with a time
limit don't fit, and there are two ways:

1. **Looking now and then** (no change to the kernel): sleep 4 ticks (20 ms), look at the keys and each file, again.
   One look at the keys, with nothing there, was measured at 4,700 cycles in HyForth, 5,100 in the BASIC and 5,200 in
   hylang.  At 50 a second that's 6.5% to 7.3% of the CPU, and as much again for each file (an estimate).  An idle
   Hydra has it to spare; one playing a song or serving files hasn't always.  A key waits 10 ms on average.
2. **A call that waits for all of them**, which I'd build:

```
call FD_WAIT file impl=K_FD_WAIT far
  in:     r0 = a list: how many entries (1-16), then for each an fd and a count (a byte each)
  in:     .A/.X = the most ticks to wait (0: only look; 1-32767; $FFFF: no limit)
  out:    .A = 1: something has happened at one of their servers since those counts, and the list has the new ones;
  out:    .A = 0: the time came
  errors: E_BADF, E_INVAL (more than 4 servers among them), E_INTR (a note came: taken on the way out)
  blocks: yes
```

It uses what's there.  Each server adds 1 to its event count (`TASK_EVENT`) when something its clients may be waiting
for has happened, and the scheduler already ends a wait on **one** server's count (`ST_EVENT`).  This is the same wait
on up to four, with a time.  No server changes.  The counts are the caller's, taken before it reads, so what comes
between the read and the wait isn't missed.  A count that changed may be for somebody else: the caller looks, finds
nothing, and waits again.

* **The scheduler's stretch with IRQs off is the thing to watch.**  Its longest is 171 cycles of the 200 allowed, so it
  must look at one server at a time, with the moment for interrupts it takes between tasks.
* **The OS zero page is full** (`TM_PTR` to `R_LB` have filled `$CF`-`$FF`; `conventions.md` still calls them free).
  The four servers and their counts can go in the file calls' own scratch (`F_SRV` to `F_CHUNK`, 9 bytes), which a task
  in this wait isn't using.
* It's a slot in the **file** group, which has 15 free.  `reborn-consoles` adds a call too (`DRIVER_START`), in the
  server group, so the two don't clash.  Both change the kernel, so this step is best begun after that branch is in.
* Others would use it: `exportfs`, which serves one request at a time because a read may wait; any game that wants a
  key or a time.

Not proposed: a timer note (Unix's alarm) from the kernel.  The tick's interrupt has no cycles for it, and nothing here
needs one (closed scopes do, and [their plan](SCOPES.md) has a way that costs the interrupt nothing).  Nor a task for
each source, Plan 9's way: the Hydra has 16 tasks.

### **Continuations in hylang**

danlang's words, and what each asks of hylang:

| Words | What they do | Needs |
| :-- | :-- | :-- |
| `(prompt code...)`, `(pause f)` | `pause` stops the run up to its `prompt`, and `f` is given the rest of it, a function.  Called with a value, it goes on from there; called again, it goes on again | The evaluator |
| `await`, `await-any`, `nap`, `start` | Waiting in the middle, other events going on meanwhile | Those two, and events |
| `(freeze x)`, `(thaw text [scope])` | A value, a function or the rest of a run as text, and back | A writer and a reader |
| `(seal text key)`, `(unseal text key)`, `(new-key)` | Text that comes back as it was given, or is an error | A keyed hash |

**Why it fits.**  The evaluator never uses the 65C02's stack for a program's calls.  What it has still to do is on a
stack of its own, and every word there is a value or a small number.  So:

* `prompt` pushes a mark (a new frame kind).  `pause` pops the words down to it into an ordinary list.
* The rest is a built-in with that list already given it, a kind of function hylang has (`PK_PARTIAL`).  Calling it
  pushes a mark and the words back, and gives the value to the frame on top.
* **No new kind of cell, and nothing new for the garbage collector.**  A word takes 4 bytes in the list, and a run
  stopped in a handler has 10 to 30 of them (an estimate): 40 to 120 bytes, and the variables it holds.
* **Going on more than once is nearly free**, since the list never changes.  One frame is an exception: `map` and
  `filter` add to their result in place, so theirs is copied each time.
* A few frames can't be stopped in: `sort`, a hash being made, `output-of`, a `load`, and the Hydra's own `hold`.
  `pause` in one is danlang's error (`there's no prompt round it, or a built-in is calling the function it's in`).
  danlang refuses the same four (tried).

**The price: compiled code can't be stopped.**  Its frames hold places in the compiled code, which can be thrown away
and made again.  So code under a `prompt` is evaluated.  Measured, native against evaluated:

| | Native | Evaluated | |
| :-- | --: | --: | --: |
| `fib` of 12 | 84 ms | 996 ms | 11.9x |
| A `dotimes` of 300, a sum | 65 ms | 996 ms | 15.4x |
| `map` and `filter` of 40 | 55 ms | 110 ms | 2.0x |
| 40 numbers joined in a string | 140 ms | 595 ms | 4.2x |

danlang runs every handler in a `prompt`, so any of them may wait.  On the Hydra that makes a handler, and all it
calls, that slow, whether it waits or not.  **A page's handlers must be able to wait**: the prototype's own pages do
(`(on :main-form :submit (fn {element event} {set-value :greeting-span (grid :submit "/greeting" ...)}))`), and a page
is to be the same in any browser.  For **a program's own handlers** there was a choice: the
same rule, or handlers that run compiled, and one that wants to wait saying `(start {...})`, which danlang takes too.
The user chose the second (below).

Letting compiled frames be stopped can come later, and ends the difference: their variables moved to the heap (the machine
can do that to a frame now), and the compiled code kept while a rest still needs it.  An estimate: 600-900 bytes, and
the riskiest code in this plan.

**As text is the big part.**  danlang's `Snapshot.cs` and `Wire.cs` are some 400 lines of C#.  In hylang I'd expect
2-3K for the writer and 3-4K for the reader, which must check everything: a page can send any text it likes.

* Data and functions are to be danlang's format exactly, so the two can talk.  A frozen run can't be: it's the inside
  of one evaluator.  It goes back to the kind of machine that froze it, which is all `talk.dl` asks.
* `thaw` needs a scope to put code in, and **hylang had no closed scopes** (danlang's `new-scope`: only the names it's
  given, with limits on time and memory; step 7 has built them).  A global's value is in the symbol itself, so they're work of their own.  A
  browser on the Hydra needs them anyway, to run a page's code safely.

**The honest smaller choice** (not taken: `freeze` is wanted, after these) is to stop at `prompt`, `pause` and the four
waiting words, all in memory.  That gives a script that asks, waits and goes on, which is what a page on the Hydra does.
What it leaves out is a server on the Hydra that holds a conversation over many pages and keeps nothing (`talk.dl`): its
Back button, and going on after a restart.  A server on the PC, in danlang, has that already.  Smaller still is `await`
with no continuations, as HyForth's; I don't recommend it for hylang, since two pages waiting at once would have to end
in the reverse order.

### **What it costs**

Measured in the emulator at 3.58 MHz, on a build of `reborn` at e52f44c0 for one serial chip (its budgets, its maps,
and stretches timed with `sim/tools/nprof.js`).  The sizes of code not written are estimates.

**The ROM:**

| Where | Free now (measured) | This plan (estimates) |
| :-- | --: | :-- |
| BIOS page 0 | 720 bytes (706 with `reborn-consoles`' first step) | `FD_WAIT`'s stub 6, the scheduler's part 45-60 |
| The COMMON block | (250 used, on every page) | nothing |
| BIOS page 1 | 511 (462) | nothing |
| BIOS page 2, files | 2,597 | `FD_WAIT` 100-130 |
| rc's bank | 22 | nothing: rc isn't touched |
| hylang's bank 1, the evaluator | **9** | 30-40: a frame's table entries and a test.  Something must move out first |
| hylang's bank 8 | 8,387 | `prompt`, `pause` and the rest's call 500-700; the event loop, if it must be assembly, 1.5-2.5K; `seal` 1-1.5K |
| hylang's banks 1 to 8, for `freeze` and `thaw` | | 5-7K: a ninth bank, most likely (9.9K, in a library module of its own, `hywire`: there can't be a ninth) |
| The snapshot (`hysnap`, 2 banks) | 13,056 | 9,472 for `events.dl` as it is (measured) |
| The BASIC's bank 1, the interpreter | 6,181 | 500-700 |
| The BASIC's banks 2 and 3, the compiler | 2,349 and 1,968 | 500-700 in the third |
| HyForth's bank | 1,356 | nothing: a library.  `events.fl` 1.5-2K in the ROM disk |

**RAM for each task:**

* **hylang** has 438 bytes of its main RAM free, and needs under 16.  The library in the snapshot is 9.5K of its banks,
  in every hylang, whether it uses events or not, and about 26 ms more at each start (the copy's 10 cycles a byte).
* **HyForth**: 1.5-2K of the dictionary, tables included, only when `events.fl` is loaded.
* **The BASIC**: about 100 bytes of its BSS, for the table of events.

**Speed with no events used:** none of the three pays anything.  hylang's and HyForth's are libraries, and the check for
a note at each call or loop's step is there now.  The BASIC's test at a jump is there now.  `prompt` adds one test (5-6
cycles) where the evaluator calls a function, and none to compiled code.  `FD_WAIT` adds nothing to a task that isn't
in it.

**Speed with them**, hylang's library as it is:

| | Measured |
| :-- | --: |
| `(load "events.dl")`, from its text | 2,640 ms |
| One `signal` | 15 ms |
| One event given to its handler | 100 ms: about 57, and a tenth of a garbage collection of 430 ms |

That's too slow for keys, and most of it can go.  The load goes with the snapshot.  The dispatch makes new functions
and lists for every event (`filter` over all the handlers), so a table of handlers by source, changed in place, does far
less and makes far less garbage.  **The aim is 10 ms an event** and 5 a signal.  If hylang code can't do it, the loop
goes in assembly.  HyForth's should be under 1 ms (an estimate).

**`seal`** is HMAC-SHA256 in danlang.  On the Hydra I'd expect about 100,000 cycles for each 64 bytes, so about a second
for 2K.  A lighter keyed hash might take a seventh of that, and danlang would have to change to it.

### **The steps**

Each with its tests first, seen to fail, and the whole suite green before the next.  The names are the new tests'
(`sim/test.js`).

| Step | What | Tests |
| :-- | :-- | :-- |
| 0 | danlang: `feature/grid` (e1d0553) merged into its master, with the second Ctrl-C's rule and what's decided below.  hylang's suite is danlang's, so its files come from there | danlang's own |
| 1 | **hylang's events**, looking now and then: `events.hl`, with keys, notes, timers and signals, in the snapshot; its tables made quick | `hyevents`: the 28 checks, then keys and Ctrl-C typed at it.  `hyspeed`: a budget for an event and a signal |
| 2 | **`FD_WAIT`** in the kernel, and hylang's loop over it | `fdwait` (the base's): a byte in a pipe, a time, a note, two servers at once, a byte that came just before the wait, each error.  Every test still finds no stretch over 200 cycles |
| 3 | **`:ready`** in hylang: `open` without waiting, a stream's buffer, a child's output as a stream | `hyready`: a GPIO edge, a pipe a child writes, its end; `read-line` with two lines in one read |
| 4 | **HyForth's `events.fl`** | `fevents`: the same story as `hyevents`, in Forth; an error in a handler; Ctrl-C twice |
| 5 | **The BASIC's `ON` events** | `bevents`: typed keys, `SLEEP`, a handler during a loop and inside a `SUB`, `STOP`; `events.bas` in `bsuite`; the benchmarks unchanged with none on |
| 6 | **`prompt`, `pause`, and waiting**: `await`, `await-any`, `nap`, `start` | `hyprompt`: `rest.dl`'s first 46 checks (5,000 calls deep made fewer: hylang stops at 2,500 frames), and `events.dl`'s waiting ones |
| 7 | **Closed scopes** (`new-scope`), to a plan of their own: [SCOPES.md](SCOPES.md) | `hyscopes`: `scopes.dl`'s checks, and the Hydra's own |
| 8 | **`freeze` and `thaw`**: data and functions, then runs, to a plan of their own: [FREEZE.md](FREEZE.md) | `hywire` (`wire.dl`); `hyruns` (the rest of `rest.dl`, and a run stopped in each frame); `hydamaged`, the nonsense texts |
| 9 | **`seal`**, and `talk.dl`, to a plan of their own: [SEAL.md](SEAL.md) | `hyseal`: published HMAC-SHA256 examples, and a text sealed by danlang; `hytalk` (`talk.dl`); `ask` and `hytalk9p`, readers on the Hydra and on a PC |
| 10 | The books, when the rest is done | Every example in them replayed; the references, the index and the links checked |

Steps 1, 4 and 5 don't need each other, nor the kernel's.  A page on the Hydra needs steps 1 to 7; a server
there needs 8 and 9 too.

### **As built: step 1, hylang's events**

`/lib/hylang/events.hl` (22 December 2026), loaded by `(use "events")`: danlang's names, and its tests' checks but the
waiting ones (`hyevents`: 54 checks, then keys, Ctrl-C and the tick count's turns typed at it).

* **Quick enough, in hylang alone.**  A signal takes 5.0 ms and giving it to a handler 6.9 (`hyspeed` has budgets for both).
  The prototype's took 15 and 57, a collection's share not counted.  What cost most was `hash-put` (4 to 6 ms each) and
  `clock` (38 ms), so the table in use is kept in variables, its handlers by event, and times are whole ticks.
* **`clock` is quicker** for every program: 6 ms a call, not about 40 (`clock.span`: the ticks since a count and a time).
* **`sleep-until` was wrong half of the time**: `(ticks)` gives 15 bits of a count that has 16, so with the count's top bit
  set `(sleep-until (+ (ticks) n))` slept not at all.  Mended (`hydrabi.inc`).  `snd.hl`'s `tune` waits the same way (from
  its code), so its notes would have run together.
* **Notes.**  A note nobody asked for does what it always does (danlang's are dropped).  A second Ctrl-C while the first is
  still in the queue is the ordinary error, as decided.
* **It isn't in the snapshot**, as this plan had it, but a library to load, as danlang's is: 3.6 s, once.  It was tried
  in the snapshot, and it costs every hylang program, with events or without: a collection marks all that's live, and the
  library is 11,264 bytes of it, so each took 488 ms, not 288 (and the start 37 ms more).  The `hyhydra` and `hysh` tests
  found it.  "None of the three pays anything" (above) holds only this way.  **A collector that passed over what the
  snapshot brought** (it never dies) would make every collection much shorter, and then the library could go there.
* **Waiting for keys takes about 13% of the CPU**, not 7%: the look itself is as measured, and the sleep and the loop round
  it as much again.  (`FD_WAIT` has ended that: step 2.)  Waiting for a timer or a note alone takes nothing.
* A table's own hash isn't to be read for its handlers or its queue (only `:failed` is the program's), and an event's name
  must be an atom, a string or a whole number.  danlang doesn't mind either.

### **As built: step 2, `FD_WAIT`**

In the kernel, and hylang's and HyForth's loops over it (22 December 2026): [files.md](../../03-base/files.md#waiting-for-several-files)
says how it's used.  On `reborn` with the two consoles, merged in first.  `fdwait` has 50 checks, and a thousand kicks at
odd moments from a busy task, not one of them missed (with the counts taken a moment late, the mistake the call is there
to rule out, it misses 12).

* **Waiting for keys takes next to nothing**: hylang 9.4% of the CPU in use, which was 22.4% (8.7% is the system's own, with
  a program waiting for a note); HyForth 9.5%, which was 16% (8.8% at the prompt).  With another task printing without a
  stop, hylang's looks take 1.2%.
* **Its cost**: 450 cycles to look at one file, about 180 for each other.  The longest stretch with IRQs off is 194
  cycles in `fdwait` (200 allowed): a wait whose time has come.
* **Its size**: page 0 has 581 bytes free, which were 676 (the scheduler's part 89, its stub 6), and page 2 2,297, which
  were 2,597.  Both are more than was thought: 45-60 and 100-130.
* **No new state**: `EVENT`, with $80 and the number of servers where a single one's would be, so `ps`, `top` and `/proc`
  needed nothing.
* **The list may be empty** (a time or a note alone), and a file whose server has ended is always ready.
* **`srv_wake_all` counts an event too** (srvlib): a server that wakes its readers with a wait mask, not by its count, would
  never have ended an `FD_WAIT`.  None of the system's does; the tests' does.
* **A pipe can't be read without waiting**: the table above has it among the files that answer `E_AGAIN`, but `PIPE` takes
  no mode.  So `FD_WAIT` ends as something comes, and a program with two things to wait for can't be sure the read won't
  wait.  *Step 3 needed this* (a pipe a child writes, `:ready`), and has it, not as a mode of `PIPE` but as a read of its
  own, `READ_NOW` (below).
* **What a hylang handler printed wasn't seen** till the program stopped waiting: hylang keeps what it prints until it
  reads.  So did `sleep`, `sleep-until` and a program that looks at `key?`; all of them write it first now.  A fault of
  step 1's, or older; `hyevents` looks for it now.
* **A note just before the sleep** doesn't end it (it's been taken by then).  It would have waited till something else
  came, 80 s at most; now a second at most, while any note is asked for.  HyForth's loop has that limit already.

### **As built: step 3, hylang's `:ready`**

22 December 2026: `(on stream :ready f)` in `events.hl`, over two new built-ins, `(ready streams [secs])` (danlang's) and
`(sh-open line)`, and a new system call, `READ_NOW`.  `hyready` has 129 checks, then keys, typed lines, a command's
output and Ctrl-C together; `readnow` (the base's) has the call's.

* **`READ_NOW` is `READ` that doesn't wait**, whatever the file's mode.  `O_NONBLOCK` wouldn't do: `PIPE` takes no mode
  (its callers leave anything in `.A`), and the mode is the channel's, so a child sharing a program's fd would find its
  own reads no longer wait.  It took 6 bytes of page 0 and 17 of page 2.  So `open` has no "don't wait": any stream can
  be asked, whoever opened it.
* **A stream keeps what's been read and not given**, a string in its cell.  `read-line` uses it too, not `SEEK`: so it
  works on a pipe, and takes 17.3 ms a line, not 18.0.  `tell` allows for what's kept, `seek` drops it, and a write to
  a file open both ways goes where the last read stopped, as before.
* **`(sh-open line)`** is a command's output, a stream, read while it runs.  `close` waits for the command and gives its
  exit code (it must be waited for: an ended child keeps its task number, one of 16, till then).  Closed early, a
  command that writes more has the error `broken pipe`.
* **`ready` takes `:keys` too**, so `events.hl` waits for keys, streams, timers and notes in one place.  A stream always
  ready doesn't keep a timer waiting, nor the other way round: each step looks at both.
* **`:ready` comes again till it's read**, once each time round, and at the end too.  The handler takes itself off there
  (`off`), then closes the stream; a stream closed with its handler still on is `run-events`' error.
* **An event is 30 ms**, its line read in the handler.  Waiting costs what it did: 9.8% of the CPU in use with the keys and
  a quiet command asked for, 9.4% with the keys alone, 8.8% at the prompt.
* **`/pc`'s files can be waited for**, which this plan thought they couldn't: its driver takes the same request again from
  a client that didn't wait, and counts an event when the reply comes.  While it's out, other programs' requests to `/pc`
  wait; if the program never asks again, the driver gives it up after 3 seconds.
* **Room**: hylang's fifth bank has 311 bytes free (the calendar's sums moved to the eighth, which has plenty), and the
  second, where every built-in's name is, 47: a few more names, and something there must move.

### **As built: step 4, HyForth's events**

`/lib/forth/events.fl` (22 December 2026), loaded by `lib events`: the names above, in assembly
(`forthlib/events.s`).  `fevents` has 73 checks in the Forth 2012 suite's way, then keys, Ctrl-C, notes and timers
typed at it.

* **Under 1 ms an event**, as hoped: 0.25 ms to signal one and take it, 0.46 with a handler called (894 and 1,653
  cycles; `fevents` has budgets for both).
* **Its size**: 2.8K of the dictionary, its tables included, not 1.5-2K.  They hold 24 handlers, 31 events waiting and
  16 timers; one more is `THROW`n as out of memory (a note is lost instead).  7 runs, one inside another, is the most.
* **HyForth's bank has 1,233 bytes free**, not 1,356: `key?` moved there from `facility.fl`, as a library may not need
  another, and `THROW` -5 has a text (`return stack overflow`: an event that calls `run-events` without end).
* **Notes go by number**: `' f 1 ev-note on-event` for Ctrl-C, 16-31 a program's own.  One nobody asked for goes to
  `on-note`'s word, as always.
* **Names the plan hadn't**: `keys` (the keys' source), `true` as a source (any), `error-event` (in `ev-error`'s handler,
  the event whose handler failed) and `ev-time` (that event, when it was a timer's).
* **`ev-ready` isn't there yet.**  It waited for step 3's design, and can follow it now: `READ_NOW`, and what a look reads
  kept for the handler's read.
* **Waiting for keys took about 7% of the CPU** (16% in use, and 9% at the prompt), till step 2.  Waiting for a timer or
  a note alone takes nothing.
* What a handler leaves on the stack is dropped, and one a `marker` has taken away isn't called.
* Times are kept as the ticks left, by a 16-bit count: a program that doesn't look for over five minutes finds its timers
  late, by their own time at most.

### **As built: step 5, the BASIC's `ON` events**

22 December 2026: the statements above, with `GOSUB 0` to take a handler away and `SIGNAL(name$) ON`, `OFF`, `STOP`
(`modules/basic/events.inc`).  `events.bas` has 88 checks in `bsuite`; `bevents` types keys, Ctrl-C and lines at programs
RUN from the prompt.

* **With no event on it costs nothing**: the twenty benchmarks take 8,860 ticks, and took 8,864.  The jumps test a byte
  of their own now (`look`), which Ctrl-C and the events both set.  With one on, a jump costs about 150 cycles more (an
  empty `FOR`'s turn 733 cycles, not 584), whichever they are: the keys and the files are looked at every 4 ticks, by
  `FD_WAIT`'s counts, so nothing is read when nothing's new.
* **Asleep it takes 0.1-0.3% of the CPU**, with a timer, keys, a file and a note all asked for, and a key is at its
  handler in 20-24 ms (from a loop, 24-41).
* **Its size**: bank 1 has 4,428 bytes free, not 6,181 (1.7K, where 500-700 was thought); the third bank 1,179, not
  1,968; and 586 bytes of the BSS, not 100: 24 events, 16 signals waiting, and the names and data they hold.
* **What the plan hadn't settled.**  Presses, notes and signals are counted, each its own call; the timer's turns missed
  are one.  A file's handler comes again till it's read, and at its end, as hylang's `:ready`.  A handler isn't started
  in the middle of a `PRINT #` or a `PRINT USING` (a `FUNCTION` in one), where its output would go to the file.  At its
  `RETURN` only signals are looked at at once, so a file that's always ready doesn't stop the program itself.  `INPUT`
  holds everything up till its line is typed.
* **The console's lines can be an event** (`/dev/cons`): `SLEEP` leaves the keys alone then, by the file's name
  (`FD2PATH`), or it would eat the lines' characters.
* **Keys typed ahead were lost** to `INPUT`, and to the prompt after the program: with a key asked for, the look reads them
  all, and so did a `SLEEP` with any event on.  Mended 25 December 2026: they go back to the console before a line is
  read (`consctl`'s `unread`, new), and a `SLEEP` with no key asked for reads the one that ends it.  hylang and HyForth
  read a key at a time, so theirs stayed there.
* **Older faults of the BASIC's, put right on the way**, as events lean on each: Ctrl-C at a `NEXT`, then `CONT`, lost a
  turn of the loop; a loop made of `ON n GOTO`, or of `ERROR` and `RESUME label`, couldn't be stopped; an error in a
  `PRINT #` taken by `ON ERROR` left the console's output going to the file; and `LOOP UNTIL done` jumped back to the wrong
  place if `done` was first named there, so the program ended without a word (just what an event's program does, its
  handler further down).  And Ctrl-C at BASIC's prompt ended BASIC: it's a new prompt now, as hylang's (`bintr`).

### **As built: step 6, `prompt`, `pause` and waiting**

22 December 2026: `prompt` and `pause` are built-ins (`modules/hylang/prompt.inc`), `start`, `await`, `await-any` and
`nap` are in `events.hl`, all as danlang has them.  `hyprompt` has 84 checks of the first two (`hyprompt.hl`) and 30 of
the others (`hywait.hl`), then a rest kept from one typed line to the next, keys and Ctrl-C waited for, and Ctrl-C in a
`prompt`.

* **It's what this plan had**: a mark on the evaluation stack, the words above it in a list, and the rest of the run a
  built-in applied to that list.  It prints as danlang's, `<function>(rest)`, with none of its words shown; it has no
  name to be called by.
* **Under a `prompt` everything is evaluated**, one test where a function is called (4 cycles).  A `prompt` alone costs
  1 ms, a `pause` whose rest is called at once 3.6 ms more, and 15 ms from five calls deep.
* **`pause` is refused where danlang refuses it** (`sort`, a hash being made, `output-of`, `load`), and in the Hydra's
  `hold` and an `on-note` function.  It changes nothing then, nor when there's no memory for the list: tried with
  each cell it asks for refused in turn.
* **A rest too deep** (the calls it was stopped in, and those round it, over 2,500) is the usual `Too deep` error.
* **An `await` and its event** take 65 ms, begun by `start`; a signal and a `run-events` with no handler take 15.
* **Two that wait for the same event** are told apart by a number, not by their functions: two functions written alike
  are `eq`.
* **The library** is 4.3 s to load, not 3.6.
* **Room**: the built-ins' names went from hylang's second bank to the eighth, and the start's symbols from the first to
  the third, so the second bank has 2,562 bytes free and the first 82.  The new code is 678 bytes of the third.  The
  main RAM has 423 free.
* **Not in the tests**: `hyprompt.hl` whole with a collection at every allocation (`hylang -g`), which takes too long.
  Parts of it, and of the waiting words', were run so by hand, and gave the right answers.
* **A handler that waits says `start`** (the user's choice, below).  What it saves, an event given to its handler, one
  signalled and one `run-events`:

| The handler | Compiled, as built | Every handler in a `prompt` | Compiled, saying `start` |
| :-- | --: | --: | --: |
| Adds to a number | 18 ms | 24 ms | 24 ms |
| Splits a string, joins it in capitals | 53 ms | 48 ms | 60 ms |
| Adds up 20 squares (`map`, `sum`) | 55 ms | 94 ms | 94 ms |

  The strings' is quicker evaluated because its inner function is made, and compiled, anew each time.

### **As built: step 10, the books**

25 December 2026.  Everything in steps 1 to 9 that a program can use is in the books now, where someone looking for it would look:

| Book | What's new in it |
| :-- | :-- |
| The manual | Sections 20.10 (HyForth's events), 22.9 to 22.15 (hylang's events, `answer`, waiting in the middle, `prompt` and `pause`, closed scopes, `freeze` and `thaw`, seals), 24.9 (HyBASIC's events), 17.11 (`/dev/ask`) and 26.10 (a page that's a conversation); rows for all of it in Appendices A, B, C and G, the glossary and the index |
| The Technical Reference | Entries for `ON TIMER`, `ON KEY`, `ON INPUT`, `ON NOTE`, `ON SIGNAL`, `SIGNAL` and `EVENT$`; for the `events` library's words; and for hylang's built-ins and its libraries `events` and `talk` |
| The Student Companion | Lab 22's job "two things at once"; Project 9, a reaction game for two in hylang; events on the three languages' cards; a line in the passport |
| The Course Guide | The answers to those, Project 9 in the course shapes, and a question in the bank |
| These documents | [hylang](../../06-languages/hylang.md#events) has a section for each of its five parts, in place of six long rows of a table |

* **One program in three languages**: the egg timer (`manual/samples/egg.fs`, `egg.hl`, `egg.bas`), for sections 20.10, 22.9 and 24.9.
* **What the reader needs comes first**: each section stands on what's before it, and `await` comes before `prompt` and `pause`,
  which it's made of.
* **The conversation of section 26.10 was tried with two emulators**, one serving the page and the other reading it.
* **HyBASIC's loop is `DO UNTIL done: SLEEP: LOOP`.**  This plan, and the books at first, had `DO: SLEEP: LOOP UNTIL done`.
  Events are looked for only at a jump taken, and in `SLEEP`, so a handler can set `done` as `LOOP` jumps back, after the
  test, and the `SLEEP` is left waiting: with the reference's file example it did for files of 0, 2 and 4 lines, and not of
  1 or 3.  Nothing can come between a test that falls through and the `SLEEP` straight after it.  With work between them it
  can again, so such a loop says `IF NOT done THEN SLEEP`.
* **A key that seemed lost wasn't**: after an `ON INPUT(#n)` for an ordinary file, a `SLEEP` took the next key typed.
  `INPUT(#n) ON` looks for its event at once, so the handler had run before the `SLEEP` began, and nothing was left to
  end it but a key.
### **What the user decided** (22 December 2026)

1. **The BASIC's handlers** run between statements too (QuickBASIC's way), and in `SLEEP`.
2. **HyForth's names** are the ones above.
3. **`FD_WAIT`** is to be built (it has been).
4. **A program's own hylang handlers run compiled, and one that waits says `(start {...})`** (decided once step 6 had
   its measurements, above).  Had any handler been able to wait without saying so, all would be evaluated, 2 to 15 times
   slower than compiled code.  What's written with `start` is right in danlang too, and goes on being right if compiled
   code can be stopped later.  A page's handlers can wait without it.
5. **Continuations in memory first** (step 6).
6. **Then `freeze`**, with closed scopes before it, a plan of their own.
7. **`seal`** stays danlang's HMAC-SHA256.
