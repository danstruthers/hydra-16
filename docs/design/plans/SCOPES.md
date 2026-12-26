## **Closed scopes in hylang**

*Built* (December 2026): step 7 of the events plan ([EVENTS.md](EVENTS.md)).  What was built, and where it differs from the
plan, is in "As built", near the end; the rest is the plan as it was.  What's marked measured there was, in the emulator at
3.58 MHz, on hylang as of `54386004`; the rest are estimates.

A closed scope is a place to run code that isn't the program's: a page's, or a run that came back as text.  The code has
the names it's given and no others, and a limit on its time and its memory.  danlang has them (`new-scope`, in its
`feature/grid` branch).  The Hydra needs them for a page's code ([GRID.md](GRID.md)), and `thaw` (the events plan's step 8)
needs one to put code in.

**In short:**

* **Each scope gets symbols of its own.**  hylang keeps a global's value in its symbol, so a scope's `remove` is another
  symbol than the program's, with nothing in it.  The evaluator, the compiler and the compiled code don't change, and code
  in a scope runs as fast as the program's (measured).
* **danlang's own way is far too slow here**: its scope is a frame round the code, and `fib` takes 59 times as long in one
  (measured).
* **Only data and functions cross the wall**, as in danlang, so all the checks are in one place: the way in and out.
* **The time limit wants one small thing of the kernel**: `ALARM`, which sends a task the note `:alarm` at a time to come.
  The note has a name and a number already, but nothing sends it.
* **Ctrl-C can't stop some of hylang's built-ins today**, `eq` and `str-replace` among them.  A time limit would have the
  same hole, so that's mended first, and is worth having by itself.

### **What it is**

danlang's words, all of them, so that a page is the same in any browser:

| | |
| :-- | :-- |
| `(new-scope names [options])` | A closed scope, which is a function.  `names`: each a name, with the value it has here, or `{name value}` |
| `(scope {x...})` | The expressions run there in turn; the last's value |
| `(scope f x...)` | The function `f` called there |

`((new-scope {+ *}) {(* 6 (+ 3 4))})` is 42, and `((new-scope {+ *}) {(remove "x")})` is `Unbound Symbol 'remove'`.

| Option | Is |
| :-- | :-- |
| `:library` | Not NIL: hylang's library is there too, a copy of its own |
| `:ms` | The milliseconds one run there may take: past them, `Out of time: more than N ms` (`:time`) |
| `:mb` | The megabytes it may add to what's in use: past them, `Out of memory: more than N MB` (`:nomem`) |
| `:kb` | The same in kilobytes.  *New*: a megabyte is more than hylang's whole heap |

And its rules:

* What it defines stays in it for the next run, and the program's names aren't touched.
* A list with a symbol or an S-expression in it can't cross, either way (`Code can't pass into a scope or out of it: x`).
  Nor can an fexpr.  A hash that crosses is a copy.
* A function runs where it was made, whoever calls it.  That's how a page is given `alert` or `grid`: they're the
  program's functions, and they run in the program.
* `try` may catch a limit's error, but the next call or loop's step is that error again, till the run has ended.
* `(exit n)` there is an error (`:perm`).

### **Why it's work of its own**

| What hylang does now | What that means for a scope |
| :-- | :-- |
| A global's value is in its symbol, and there's one symbol of each name | There's nowhere to put a second value |
| The reader turns names into symbols as it reads, those it adds itself too (`$x` is `(env "x")`) | Text read in a scope must get the scope's symbols |
| The compiler tells `if` and `+` by their symbols' values, and compiles them in place | A scope without `if` mustn't get it from code compiled elsewhere |
| Only Ctrl-C and notes can stop a run | A time limit needs somebody to say the time has come |
| The heap is 128K, and what's compiled 64K | A page can fill it |

### **The design: symbols of its own**

A scope is a cell of a new kind (two kinds are free).  It holds chains of symbols, as the program's table does, and the
scope's options.  One variable says which scope is running: none, for the program.

* **`intern`**, which finds a name's symbol, looks in the running scope's chains, and makes a new symbol there if it has
  none.  Everything that turns text into symbols goes through it: `read`, `to-sym`, `gensym`, the reader's shorthand.
* **Atoms stay shared.**  They have no value, and `:press` must be the same atom on both sides.
* **`new-scope`** makes a symbol there for each name given, and puts the value in it.  No other name has a value there, so
  no other can be used: that's the whole of the wall inside.
* **`(scope {x...})`** copies the list with each symbol changed for the scope's of that name, and evaluates the copy.  So a
  list from outside means there what the scope's own names mean, as danlang's tests ask.
* **`:library`**: the library's functions have the program's symbols in them, so a scope needs copies.  Each is copied the
  first time its name is met there, and what it uses with it; a page pays for the ten it uses and not for all 64.

Since the values are in the symbols, nothing after that knows there's a scope.  Measured, with the same code written in other
names that have the same values, which is what a scope's symbols are:

| | The program's symbols | Symbols of its own | Names in a frame, danlang's way |
| :-- | --: | --: | --: |
| `fib` of 12 | 76 ms | 76 ms | 4,532 ms |
| A tail loop of 60 | 6.8 ms | 6.8 ms | |
| `map` of 40 | 27.7 ms | 28.1 ms | |
| The program's own `fib`, afterwards | | | 1,234 ms |

The last row (76 ms before) is why a frame is wrong even for a page seldom run: hylang marks a symbol that's been bound
in a frame, and looks for it in frames from then on, in the whole program.

**When it's dropped.**  The program's symbols are never collected.  A scope's are: each chain ends in the scope's cell, so
whatever keeps one of its symbols (a function of the page's that's still a handler, say) keeps the scope, and when nothing
does, all of it goes.  Nothing new for the collector but the kind's row in its tables.

**The names beginning with `&`** (`&_`, `&1` ... `&9`, `&err`, `&code`) are the evaluator's, and stay shared.  They're
bound in frames, so nothing passes by them; but a scope could `def` one, and the program would see it.  So there that's
an error.

### **The wall**

One walk over a value, used both ways:

| What | Crosses as |
| :-- | :-- |
| NIL, T, a number, a character, a string, an atom, an error | Itself |
| A buffer, a stream | Itself, shared (danlang's rule): what's given is given |
| A list | Itself, or a copy if anything in it had to change |
| A hash | A copy, its values walked too |
| A built-in | Itself |
| A function | Wrapped: a call of it goes through the wall.  Sent home again, it's itself |
| A symbol, an S-expression, an fexpr | The error |

* **A wrapped function** is a built-in with two values already given it, the function and where it's from: a kind of cell
  hylang has (`PK_PARTIAL`; a stopped run's rest is one too).  Calling it takes the arguments across, notes on the
  evaluation stack where it was, runs the function in its own scope with its own limits, and brings the value back.
* **The walk must reach the bottom.**  `hash-clone` stops eight hashes deep and leaves the rest as they are; here that would
  be a way through.  Too deep is an error.  So is a hash that holds itself, which would never end.
* **An error that unwinds** passes the note on the stack, which puts back the scope and the limits as they were.
* **`pause` can't stop a run across the wall** (danlang refuses it as well), but `prompt` and `pause` both inside a
  scope work.  That's what a page's handlers do.
* **`on-note` isn't allowed in a scope**, since its function is called at any moment, in whatever scope is running then.

Some built-ins are a way out if they're given: `poke`, `poke-word`, `bank-write` and `sys` can change hylang's own memory, and
the files' are what they are.  A scope has what it's given; the reference will say so.

### **The limits**

#### Time

Compiled code tests one byte (`intr`) at each call and loop's step, for Ctrl-C.  A time limit can use the same byte at no
cost, if something sets it when the time comes.  What that something is was the hard question:

| Way | What it costs |
| :-- | :-- |
| **The kernel sends the note `:alarm`** | Nothing, but in a task whose alarm is on, about 250 cycles a tick, or 1.4% (an estimate) |
| hylang looks at the clock itself, at each call and step | Measured: `fib` and a tail loop 3.3 times as long, `map` 1.6 |
| Another task sleeps, and sends a note | One of the 16 tasks for each hylang that runs a page, and 15 ms to start it |
| The browser sends the note, for its pages | Nothing here, but only a browser's pages have a limit: not `thaw`'s runs, nor a server's |

I'd build the first:

```
call ALARM task impl=K_ALARM far
  in:     .A/.X = ticks till the note NOTE_ALARM is sent to this task (1-32767); 0: none
  out:    .A/.X = the ticks that were left of the one there was (0: there was none)
```

* It's Plan 9's `alarm`, one for each task.  C, HyForth and the BASIC can have it too.
* **The tick's interrupt does nothing for it**: it has no cycles to spare (the longest stretch with IRQs off is 194 of the 200
  allowed), which is why EVENTS.md turned a timer note down.  The scheduler already tests one byte as it goes back to a task,
  `TK_NOTED`: is there a note?  With an alarm on, a bit in that byte sends the task by the notes' way once a tick, and there,
  with interrupts on, the time is looked at.
* **The kernel's waits test that byte too**, in eleven places, and end with `E_INTR` if it isn't 0.  So they, and a
  call's end, must test the note's own bit instead: `bit` and `bmi` for `lda` and `bne`, the same bytes and cycles.
* The time is kept in the task's zero page, where three bytes are unused (`$87`, `$97`, `$98`): just enough.
* The limit is by the clock, as danlang's is, so other tasks' turns count in it.
* **It's seen when the task next runs**, so it doesn't end a wait.  A wait with a time is `FD_WAIT`'s work.

**Ctrl-C in a scope** should be as firm as a limit.  `try` can catch it now, and Ctrl-C doesn't stop
`(while T (try (while T 1)))` (tried), so a page could refuse to be stopped by its reader.  In a scope I'd have it come
again at each call till the run has ended.  danlang would take the same rule.

#### What nothing can stop today

A built-in's own work isn't a call or a step.  Most can't run long, since a number has 255 bytes at most and a string
8,184.  These can.  Each was typed at hylang, left for 60 million cycles (17 s), and then given Ctrl-C, with 40 million
more to answer:

| Typed | Ctrl-C |
| :-- | :-- |
| `(eq h g)`, `(cmp h g)`: two hashes, each holding itself | Nothing |
| `repr`, `eq`, `cmp` of a list of 60 levels, each the one below twice | Nothing |
| `(range 1000000)` | Nothing |
| `(index-of a b)`, `(str-split a b)`: 4,001 letters not found in 8,000 | Nothing |
| `(str-replace a "a" b)`: 3,000 letters, each to be 3,000 | Nothing |

The first two rows would never end, or not in 2^60 steps; the last three should in time (I didn't wait for it).  Sixteen
others ended by themselves, with an answer or an error: `pow`, `fib`, `shl`, `val`, `read`, `sort`, `hash-clone` ...
The cure is the same test of `intr` in those built-ins' loops, about 7 cycles a step.

#### Memory

After each collection the collector knows what's live.  If that's more than what was live when the scope was made and `:kb`
besides, the run has the error, and again at each call till it has ended.  Between collections a page can use what's free,
and that's harmless.

* What the program itself has added since is counted too, as danlang does.
* **Atoms are never collected**, in or out of a scope, so a page that makes thousands leaves them behind.  They count in its
  limit.  A browser's hylang task that's ended takes them with it.

### **What will differ from danlang**

* **`:kb`**, and limits of the Hydra's own: danlang gives a page 2 seconds and 64 MB.  A page on the Hydra may need more than
  2 seconds, and will have to live in some tens of K.
* **A library that's missing something.**  danlang loads the library as the scope is made, so
  `(new-scope {+} #({{:library T}}))` is an error at once.  Here a function that needs a built-in the scope hasn't got is
  an error when it's used.
* **The names a page is given** are all in hylang (`page.dl` lists 182) but `freeze`, `thaw`, `seal`, `unseal` and
  `new-key`, which are the events plan's steps 8 and 9.

### **What it costs**

| | Now | This plan (estimates) |
| :-- | :-- | :-- |
| BIOS page 0 | 575 bytes free | `ALARM`'s part of the notes' way 40-60, its stub 6 |
| BIOS page 1 | 334 free | `ALARM` itself 40-50 |
| The task calls | 3 slots free of 32 | 1 |
| hylang's bank 1 | 82 free | 30-50: two tests in `intern`, a frame's table entries.  Tight: something small may have to move out |
| hylang's bank 3 | 4,567 free | 1.2-1.8K: the scope, the wall, the copier, the library's copying, the limits |
| hylang's other banks | 311 to 5,221 free | 60-100: the tests for Ctrl-C |
| hylang's main RAM | 423 free | 16-20 |
| The heap, in every hylang | | About 0.5K: a list of the library's functions, so that one the program has changed isn't taken for the library's |

**A scope for a page** (182 names) is 3.3K of the heap (measured, as symbols), and about 100 bytes more for each library
function it uses.  Making it should take about 0.15 s (a new symbol takes 0.43 ms, measured).

**Speed:**

* **The program**: nothing, but one test where text is turned into symbols.
* **A call across the wall**: under 1 ms, and the walk over what's sent.  An event given to its handler takes 6.9 ms now.
* **Code a page has as text**: reading 1K takes 0.21 s (measured), and perhaps a tenth more in a scope, whose chains are
  longer.
* **`ALARM` in a task that has none on**: nothing.

### **The ways not taken**

* **Names in a frame round the code**: measured above.  59 times slower, and it slows the program for good.
* **The scope's values put into the program's symbols on the way in, and back on the way out**: each crossing would change
  hundreds of values and throw all the compiled code away, since the compiler counts on `if` being `if`.
* **A hylang task for each scope**: the wall would be the machine's own, but functions couldn't cross, and `thaw` needs one
  inside its own program.  For a browser it's right as well: GRID.md has pages' code in a hylang task of its own, which the
  browser can end.  That protects the browser; the scope is still needed there, or a page's code could remove files.
* **The library loaded into each scope as text**: 1.8 s for `globals.hl` (measured), and some 6K of the heap.

### **The steps**

Each with its tests first, seen to fail, and the whole suite green before the next.

| Step | What | Tests |
| :-- | :-- | :-- |
| 7a | **Ctrl-C stops every built-in**: `eq`, `cmp`, `repr`, `range`, `index-of`, `str-split`, `str-replace`, and any other found to run on | `hystop`: the table above, each stopped; `hyspeed`'s budgets as they are |
| 7b | **`ALARM`** in the kernel | `alarm` (the base's): the note in a loop that never calls; one alarm in place of another; 0 for none; no wait ended early by one that's on; gone after `EXEC`; no stretch with IRQs off over 200 cycles |
| 7c | **The scope and the wall**: `new-scope`, its names, `exit`, functions both ways | `hyscopes`: `scopes.dl`'s checks (108 in all) but the library's and the limits'; a scope dropped, and the heap as it was; a part of it with a collection at every allocation |
| 7d | **`:library`** | The library's checks; a function the program has changed isn't what a scope gets; `hyspeed`: a budget for a page's scope |
| 7e | **`:ms`, `:mb` and `:kb`**, and Ctrl-C as firm | The limits' checks, one limit in another among them, and `rest.dl`'s with a `prompt` in a scope |
| 7f | danlang: `:kb` and Ctrl-C's rule; the reference and `hylang.md` | danlang's own |

* 7a and 7b need nothing of the others, nor of each other.
* 7b changes the BIOS images, so it's a new chip for the board.  The branch for the 2.0A board has kernel changes of its
  own; whichever is merged second has its images built again.
* `scopes.dl`'s sizes are a PC's (strings of 100,000, lists of 10,000), and are made smaller where they must be, as the
  other tests' were.
* **What it leaves for `thaw`**: the reader run with the scope set is all it needs to put a function's code there.

### **As built**

23 December 2026, all six steps, in the emulator.  On the board since 26 December, for pages' code and a sealed conversation,
but its tests haven't been run there.  `new-scope` is `modules/hylang/scopes.inc`, most of
it in hylang's third bank.  Its tests are `hyscopes` (`hyscopes.hl`, 214 checks, then lines and Ctrl-C typed at it),
`hyscopesg` (a part of it with a collection at every allocation), `hystop` (Ctrl-C in long built-ins), the base's
`alarm` and HydraOS's `runalarm`.

| Measured | |
| :-- | --: |
| A scope of three names, a run in it | 3.6 ms |
| ... and a program's function called there | 5 ms more |
| A scope's function called by the program: a number given it, a list of ten, a hash of three | 2 ms, 4 ms, 5 ms |
| A scope made, for each name | 1.1 ms |
| A page's scope: its 177 names, collections included | 0.36 s |
| A library function's first use there, copied and compiled | 40-65 ms |
| A loop in a run with a time limit, against one with none | 0.7% longer |
| How late a time limit stopped a run | 10-15 ms |

**The kernel's `ALARM`** (step 7b):

* **It's looked at in two places, not one**: as the scheduler goes back to a task (`K_NOTE_TRAMP`), and on the way out of a
  call that waited (`K_NOTE_CHECK`).  With the first alone, a loop of short `SLEEP`s was never found in its own code, and
  never had its note.
* **The time is 24 bits**, or an alarm half an hour past, in a task that was stopped, would look like one to come.
* **`RUN`** (a program in its caller's task) keeps the caller's alarm while the program runs, and gives it back.
* It costs 123 cycles a tick in a task that has one on (the estimate was 250).  The longest stretch with IRQs off is as it
  was (195 cycles in most tests, 199 in those of the serial port, of 200): the scheduler lets one in where it has found
  its task.

**The scope and the wall** (7c):

* **A scope's symbols are in 16 chains**, in a cell of 64 bytes.  Its other words are its options and its limits.
* **`&_`, `&err`, `&code` and `&` with 1 to 3 digits** are the shared names, and the error if a scope defines one.
* **A private entry in a hash becomes an ordinary one as it crosses**, since the copy is made of keys and values.  danlang's
  does the same.

**The library** (7d):

* **A symbol has its number in the library**, in a byte that was spare, and the library's own values are in a table made with
  the snapshot.  So a function the program has changed doesn't change what a scope gets.
* **An alias** (`skip` for `drop`, `first` for `fst`) is there only if the scope has the built-in it stands for.
* **`set!` of a library's name not used there yet** is `Unbound Symbol`; `def` works.

**The limits** (7e):

* **Their errors are made with the scope**, so there's one to give when the memory has run out.
* **A memory limit needed collections of its own.**  The plan had it looked at after each collection, and called what a run
  uses between them harmless.  It wasn't: a collection comes when the heap is full, and by then a scope limited to 24 KB
  held all of it, with nothing left for the program.  So while a memory limit is on, what's in use is looked at after each
  16 KB made, and collected if it's over.
* **No name is bound to a limit's error.**  `(def {l} ...)` binds an error like any value, so a run stopped inside it left
  the error in `l`, and the next run found that.  In danlang `l` keeps what it had, and here now too.
* **A scope left holding more than its limit** is over it in each later run that's long enough for a collection.  A short
  one, `{(def {l} {})}`, gives it back.
* **A limit doesn't end a wait** (the kernel's rule), so a run that sleeps, or reads what doesn't come, has the error only
  after.  And a limit of more than 163 s is several alarms, so one that's inside a single wait of five minutes or more comes
  late.
* **`sys-alarm`** is the same alarm as the limit's, a task having one: a scope that's given it can put its own limit off, and
  a program's own alarm is lost to a run with a time limit.
* **Ctrl-C** in a run ends all of it, and the program's `try` round the run gets `interrupted`.  `on-note`'s function is asked
  first, as ever.

**Ctrl-C in the built-ins** (7a) stops all in the plan's table, and others found on the way (a value being printed, `range`
in fractions, `copy-file`).

**danlang** has `:kb` and Ctrl-C's rule in a branch of its own, `feature/limits`, from its master.

**Room**, in bytes free: hylang's banks, first to eighth, 9, 2,307, 129, 5, 238, 303, 728 and 4,309, and 122 of its main
RAM.  The first, the third and the fourth are full: step 8's code goes in the second or the eighth.

**Found on the way, and fixed after** (24 December 2026): a list of more than 256 lists (or strings, or anything else
that's a cell) filled the collector's stack of marks, and each collection then took about 2.5 times as long.  Now, with
the stack half full, a list's item is scanned before the rest of the list, so a list of any length fits.

| One collection, in a small program | Before | Now |
| :-- | --: | --: |
| A list of 100 lists | 1.25 M cycles | 1.25 M |
| 200 | 1.42 M | 1.44 M |
| 300 | 3.50 M | 1.66 M |
| 600 | 4.52 M | 2.21 M |

What's nested hundreds deep can still fill the stack, and then costs about what it did.  The `heap` test has a budget
for a list of 300 lists, and a structure 600 deep that fills the stack.  It took 43 bytes of the sixth bank (260 left)
and none of the main RAM.

### **What the user decided** (23 December 2026)

All four as proposed:

1. **`ALARM` in the kernel**, for the time limit.
2. **`:kb`** beside `:mb`, in danlang too.
3. **The library copied as it's used**, with an error for what's missing only then.
4. **Ctrl-C in a scope that `try` can't put off**, in danlang too.
