## **hylang's event core in native code**

*Built* (29 December 2026), all five steps; in the emulator only, on both boards' models, not yet on a board.  It takes up the first of
[EVENTLIB.md](EVENTLIB.md)'s four decisions.  The events themselves are [EVENTS.md](EVENTS.md)'s; the native code is
`hydra-os/modules/hylang/events.inc`, the library `hydra-os/romfs/lib/hylang/events.hl`.

**In short:**

* **An event costs less than half of what it did**: 17,700 cycles in place of 41,900, 2.5 ms in place of 5.9 at 7.16 MHz.  One that nobody asked
  for costs a fifth, a timer half, and the library loads in 1.1 s, not 1.8.
* **What moved**: the queue, the finding of handlers, the rounds and the timers' list.  **What stayed in hylang**: the loop that calls the
  handlers, the wait, the notes, errors, and `start`, `await` and `nap`.
* **What a program sees**: the speed.  Every name and the order of events are as they were; two seldom things aren't, below: a timer more than
  15 days off, and a copy of a table.
* **Two things are quicker in every hylang program**: calls from compiled code of the built-ins of the second table (`ready`, `freeze`, `pow` ...),
  and of a built-in with one value of its own already, as `(shl 3)`.  Both used to go through the evaluator.

### **What it gives**

Cycles for each event, on a 2.0A board; in brackets, how many times quicker than before.  A 1.8D's are within 4% of these, at half the speed.

| | Before | Now | Planned |
| :--- | ---: | ---: | ---: |
| The library loaded | 12,743,000 | 7,768,000 (1.64) | a third less |
| `round`: a signal, a run | 69,200 | 27,200 (2.54) | 25,000 |
| `burst`: twenty signals a run | 41,900 | 17,700 (2.37) | 15,000-17,000 |
| `unasked`: one with no handler | 34,500 | 6,600 (5.20) | |
| `fan`: eight handlers | 122,200 | 92,900 (1.32) | |
| `wide`: one among 24 handlers' | 90,300 | 35,700 (2.53) | 25,000 |
| `chain`: each signals the next | 48,300 | 16,400 (2.95) | |
| `timed`: a timer, of many | 94,900 | 43,400 (2.19) | 35,000-45,000 |
| `pending`: a signal, timers waiting | 75,000 | 42,700 (1.76) | |
| `waits`: an `await` | 179,000 | 100,500 (1.78) | |
| `lines`, `pipe`: a file's line, a command's | 122,400, 136,000 | 121,700, 136,700 (1.0) | |
| A key, to its handler's first letter | 71,500 | 61,300 (1.17) | |

`fan` is near the least a loop in hylang takes for each handler (6,230, below), and `lines` is nearly all the reading.  The check that the plan
asked for after step 3 (`burst` no more than 21,000, or stop) was passed, at 19,500.

### **Where the room came from**

The core is some 2,900 bytes, twice what was planned, and bank 2 had 1,553.  So:

* its scratch is `VR0` to `VR7`, in the zero page, which the reader and the walks use and no built-in of that bank does;
* `to-sym`, `to-atom` and `gensym` went to bank 8, and the slow comparing of values as they print (`q_printed`) to bank 7;
* three errors' texts went to bank 3.

Bytes free after it: banks 1 to 8: 9, 48, 21, 15, 216, 70, 218 and 13; `hywire` 5,070; 2 of its main memory.  **The next thing that needs a bank
must move something first**; the characters' names (a table of 923 bytes in bank 2) are the largest that could go to `hywire`.

### **What's different from the plan**

* **The record is a cell of 16 words that hangs on the table's hash** (its second word, which only a proxy uses), not a list in it.  A program
  doesn't see it, the collector marks it, and a copy of a table (`hash-clone`), or one thawed, has none: it's a new, empty table.  Before, a clone
  had the handlers of the first, and `freeze` wrote them.  A table given to a closed scope is a copy too, as any hash is: before, that copy could
  pass for the first while it was the one in use.  To let a scope signal in a table, give it a function that does (as `evtables` does).
* **A limit, or a wait, is `{events.look run ticks}`**, called by the loop as a handler is: `events.next` never gives a bare number.
* **The time** is 30 bits of ticks.  The kernel's count turns over every 327.68 s, and the clock's seconds say how often it has, up to 9 hours after
  the last look.  A timer is **15 days off at most**; a longer one comes then.
* **The timers are looked at between two rounds, as planned; what's to be read is still looked at every fourth tick**, as a look is slow.

The rest is the plan as it was approved.

---

### **Is there room?**

EVENTLIB.md said that hylang's banks had none.  **That was wrong**; the link map of 28 December has:

| Where | Bytes free | Use here |
| :--- | ---: | :--- |
| Bank 2 (the lists, `events.for`, `events.put`) | 1,553 | The core: some 1,300 to 1,500 |
| Bank 8 | 859 | The timers, if bank 2 fills |
| Bank 7 | 728 | |
| Bank 9 (the library module `hywire`) | 5,070 | What's seldom called, if it must |
| Bank 1 (the evaluator) | 9 | **None**: so no new kind of frame |
| Banks 3, 4, 5, 6 | 178, 15, 216, 70 | None |
| hylang's RAM (BSS) | 2 | **None**: so no new variables |
| The first table of built-ins | 0 of 256 | Two places, `events.for`'s and `events.put`'s, come free |

The RAM and bank 1 are what's full, and they decide the design.

### **Where an event's time goes**

Measured in the emulator (a 2.0A board; cycles, the loop's own taken off):

| | Cycles |
| :--- | ---: |
| A compiled function called by its name | 640 |
| `fst`, `snd` | 1,040 |
| `hash-get`; `hash-put` | 1,930; 18,000 |
| `events.for`: among 1 handler; among 24 | 2,260; 29,800 |
| A function that takes optional arguments (`&_`), as `signal` does | 8,270 |
| A built-in partially applied | 2,400 more than itself |
| **The least a loop in hylang takes**: an item fetched, its function called with two arguments, its value looked at | **6,230** |

So the loop itself is a small part of the 42,000: the rest is the library's bookkeeping, and that is what can go.  Two costs stand
out: `signal`'s optional arguments, and 1,200 cycles for each handler that an event passes over.

### **The design**

1. **The loop stays in hylang**, and asks native code what to call:

   ```
   (while (=(x (events.next ev v)) ...)  =(f (fst x))  =(v (f (snd x) (thd x))) ...)
   ```

   `events.next` gives the next `{function source data}`; or a number, the ticks to wait; or `NIL`, nothing can come.  It's told the last
   handler's value `v`, as that decides whether the default is called.  (The names and the exact form are the first step's to settle.)
2. **Handlers are never called from native code.**  That would need a new kind of frame on the evaluation stack: code in bank 1, which
   has 9 bytes; a row in `pause`'s table and in `freeze`'s; and a new `RUN_VERSION`, so that stopped runs from before couldn't go on.
   It would save about 5,000 cycles more an event.  It can be added later on top of this.
3. **A table's state is one record**, a list whose cells native code changes in place (the queue's two ends, this round's events, the
   event being given and its handlers still to come, the timers, `stopped`), kept in the table's own hash.  It's reached from the
   table that the call is given, so it needs no RAM and no root of its own.  The table stays a hash: its `:failed` is a program's to set.
4. **Changing tables then costs nothing.**  Today's state is in global variables, moved to and from the table when another is used
   (10 ms, `events.swap`).  That code goes, and `events.at` and `events.uses` with it.
5. **Finding a handler**: two atoms or small numbers are the same or they aren't, by their two bytes; the full comparison (`q_equal`) only
   for the rest.
6. **`signal`** becomes a built-in with the program's own table applied: 2,400 cycles in place of 8,270.

### **The steps**

Each is of use alone, and is kept only if `evbench.js` says it's quicker on both boards.

| Step | What | Expected |
| :--- | :--- | :--- |
| 1 | **`events.for` compares atoms and small numbers by their bytes.**  Some 40 bytes; nothing else changes | `wide` 90,000 to about 65,000 |
| 2 | **The record**, still worked by hylang: `events.hl` and `page.hl` moved to it.  `page.hl` reads the library's own variables in some 19 places (`events.queue`, `.now`, `.on`, `.gone`, `.added`); it gets functions for them.  The new tests come first (below) | None; it may be slower till step 3 |
| 3 | **`events.signal` and `events.next`** in bank 2: the queue, the rounds, the handlers, the default, one just taken away | `burst` 42,000 to 15,000-17,000; `round` 69,000 to about 25,000; `wide` to about 25,000 |
| 4 | **The timers**: put in, cancelled, come due; each tick looked at, as HyForth does, not every fourth.  The time kept in two small numbers, so that `events.rebase` goes | `timed` 95,000 to 35,000-45,000 |
| 5 | **What's left over out of `events.hl`**, `evcost`'s budgets brought down, the documents, `EVENTLIB.md`'s table | `load` perhaps a third less than 1.8 s |

The figures are worked out from the table above, not measured.  **After step 3 comes a look**: if `burst` is still over 21,000 (less than
twice as quick), the plan stops there and is thought about again.

`(use "events")` could also be in hylang's snapshot (EVENTLIB.md's fourth decision).  This makes that smaller and doesn't need it.

### **What mustn't change, and what holds it**

* **The order of things**: `evfuzzhl`'s 120 random programs against the model; more seeds of them (`EVFUZZ`) at steps 3 and 4.
* **Everything has its turn**: `evturns`.  **Limits, errors, runs inside runs**: `evlimits`, `hyevents`.
* **`await` and `nap`, stopped runs, `freeze`**: `hywait`, `hyprompt`, `hyruns`, `hywire`.
* **Pages**: `surf-events` and `textsurf`, with a page's first click on a 1.8D no slower than now (21.7 million cycles).
* **No memory lost**: `evsoakhl`.

New tests, the first two written on the old code, so that they hold the new to the old (`evtables`; 3 and 4, and that a wait sleeps, are
`evtablesg`; the calls that no longer go through the evaluator are `hycalls`, each line what the old hylang printed; and `hyevents` has a timer
500 s off that nothing looked at meanwhile):

1. Two tables used by turns, one's handler signalling the other's event, and a run of one inside a run of the other.
2. A handler that takes away itself, the next one, and the one before, with a default and a value of `T`.
3. The collector run at every step of `events.next` and `events.signal` (handlers that make lists till it runs, and the heap nearly full).
4. The queue read and thinned by a page while a round is being given.

### **Risks**

* **Lists changed in place.**  The rest of hylang takes a list never to change.  The record is seen by the library alone, but a `freeze` of a
  table, or a table taken into a closed scope, copies it; test 1 has both.
* **Memory running out half way.**  Each built-in makes all its cells before it changes the record, so that an error leaves it whole.
* **Bank 2 filling.**  Then the timers go to bank 8, which costs a far call.
* **The first table of built-ins.**  Until step 4 frees `events.put`'s place, one seldom used must move to the slower table, as `gensym` and
  `banks` did.
* **hylang and its snapshot change**, so the ROMs do: `prom0-2.bin` to be replaced together, as always.  ABI and BIOS stay, and a card from before goes
  on working (it has the library to read, in `sample/hylang/lib`; programs load the ROM's).

### **Left out**

The frame in native code (design, 2).  It would bring an event to about 10,000 cycles, at the price of finding room in bank 1.
