## **`freeze` and `thaw` in hylang**

*Built* (24 December 2026): step 8 of the events plan ([EVENTS.md](EVENTS.md)).  What was built, and where it differs from the
plan, is in "As built", near the end; the rest is the plan as it was.  What's marked measured there was, in the emulator at 3.58 MHz, on hylang as of `d4ec12dd`, or in danlang on the PC; the rest are estimates.

`(freeze x)` writes a value as text, and `(thaw text)` reads it back, with nothing in the text run.  The value can be data, a
function, or the rest of a run that `pause` stopped.  danlang has both (its `feature/grid`, now in its master).  On the Hydra
a page's code needs them to send data (`grid`), and a server needs them to hold a conversation with a reader and keep
nothing itself (`talk.dl`, step 9).

**In short:**

* **Three pieces, each of use without the next**: data, then functions, then runs.
* **Data and functions are danlang's text, byte for byte**, so the Hydra and a PC can send each other either.
* **A frozen run is the Hydra's own text.**  It's the inside of one evaluator, so only a hylang of the same version goes on
  with it.
* **Real ones are small enough.**  A string holds 8,184 characters, and `talk.dl`'s two demonstration conversations take 400
  to 1,420 (measured, in danlang).
* **Whoever writes the text must not be able to crash hylang.**  Each word of a stopped run is checked for its kind before
  it goes on the evaluation stack.
* **One thing thawing makes worse**: hylang never forgets an atom, so texts from strangers can fill its heap for good.
  That's question 1, at the end.

### **What it is**

danlang's words, and its rules:

| | |
| :-- | :-- |
| `(freeze x)` | `x` as text |
| `(thaw text)` | The data in it.  Code in it is an error |
| `(thaw text scope)` | The same, but a function or a run may be in it.  It belongs to `scope`, a closed one, with its names and its limits |

| Value | Its text |
| :-- | :-- |
| NIL, T, a number, a string, an atom | As they're written; a number in decimal, whatever the program's base |
| A character | `\a`; one with no name, `(char 200)` |
| A list, a hash | `{1 "two"}`, `(hash {:a 1} {:b 2})` |
| A function | `(fn {x} {+ x n} {n 5})`: its names, its code, and each variable it uses from where it was made |
| The rest of a run | `(run ...)`, below |
| A built-in, a buffer, a stream, an fexpr | An error; but inside a run a built-in goes by its name |
| A list with a symbol or an S-expression in it | An error (`code isn't data`), but inside a run |

`((thaw (freeze (let {{n 5}} (fn {x} {+ x n}))) (new-scope {+})) 3)` is 8.

### **What hylang has already**

| Piece | Where it is |
| :-- | :-- |
| A value written so that it reads back | `save`'s form of the printer, which has the strings, numbers, characters and names |
| Text made into values, nothing run | The reader (`read`) |
| Text read with a scope's names | `new-scope`'s: every name read goes by the scope that's running |
| A function handed back from a scope | The wall, `w_walk` |
| A run as a list of plain values | `pause`: the frames counted, then their words |

So what's new is: hashes and characters in danlang's form, a function's variables, a run's frames, and the way back from
each.

### **A run's text**

```
(run version {step ...} {thing ...})
```

* **A step is a frame**: its number, then its words, the innermost first.  hylang's frames hold only the code still to do, so
  the text has only that.  danlang writes whole forms, the parts already done too.
* **The things, numbered from 1**, are what a run may share and change: the variables of each call or `let`
  (`(env parent {name value} ...)`) and each hash.  A step names them by number, so two functions that share a variable
  still share it afterwards, and a hash that holds itself is no trouble.
* **A global function goes by its name**, `(the hash-get)`, and is whatever that name is in the scope it's thawed into.
  That's danlang's rule.  It keeps the text short, and a server's mended function is used by a page sent before the
  mending.
* **The version** is a number that changes when the frames do.  A run kept on a card and thawed after a new ROM is then an
  error that says so, instead of nonsense.  A test fails if the frames change and it doesn't.
* **A hash's tags are kept, and so is a method's own view of its hash** (`&0`).  danlang's text loses both, so a read-only
  entry can be changed once its run has been frozen and thawed (tried).  In data they're lost here too, since that text is
  danlang's.

**The checks.**  The evaluator trusts its stack: a number where it expects a list would send it through memory that isn't a
list.  So a table gives the kind of each word of each of the 29 frames that can be stopped in: a list, a list that isn't
empty, a scope, a frame of variables, a number, a name, a function, a hash, any value.  The writer goes by the same table,
so the two can't disagree.  Three frames need a check of their own: `def`'s names against its values, `<=>`'s cases, and
what `map` and the other walks have made so far.  Anything else is `'thaw': it isn't a run that was frozen`.

A forged text that passes can do what code in the scope could, and no more.  That's danlang's rule too, and why `talk.dl`
seals what it sends (step 9).

### **What differs from danlang**

* **8,184 characters at most**, where danlang allows 4 million.  Past that, `freeze` is an error (`it's too big to send`).
  In danlang a run stopped 100 calls deep takes 4,221 characters (measured), so about 200 deep would be the most here.
* **A string of more than about 4,090 characters** in a value (fewer, with escapes) can't be read back, since the reader
  has room for no more.  `freeze` refuses it, so nothing is written that can't be read.
* **Lists nested more than about 250 deep** are an error, as they are for the reader.
* **A run frozen in danlang** can't be gone on with here, nor the other way round.

### **What it costs**

**Speed**, as it is now (measured):

| | Characters | Read | Printed |
| :-- | --: | --: | --: |
| A form's data, a hash of three | 91 | 8 ms | 7 ms |
| Code, much as in a run | 951 | 124 ms | 164 ms |
| 100 rows of three | 1,435 | 300 ms | 138 ms |

A form's data should take about 10 ms each way.  A run of 1,000 characters should take 0.3-0.5 s to freeze and as much to
thaw: finding a function's name means looking through all the names there are, and each thing in it is made anew.  A
program that uses neither pays nothing.

**Room:**

| | Free now | This plan (estimates) |
| :-- | --: | --: |
| hylang's second bank: the writer, beside the printer | 2,307 bytes | 1.5-2.2K |
| hylang's eighth bank: the way back, the table, the messages | 4,309 | 2-3K |
| hylang's main RAM | 122 | 30-40 |
| The BIOS, the snapshot | | Nothing |

Together that's 3.5-5.2K of the 6.6K free, and `seal` (step 9) wants 1-1.5K more in the eighth.  Step 7's code came to more
than twice what I'd estimated.  If this does too, the room runs out during 8c.

**There's no ninth bank**, though [EVENTS.md](EVENTS.md) counted on one: a module has eight at most.  The way then is a
library module of hylang's own, as the numbers have: a bank more of ROM, and a longer call.  8a's and 8b's real sizes will
say, before 8c is begun.

### **The steps**

Each with its tests first, seen to fail, and the whole suite green before the next.

| Step | What | Tests |
| :-- | :-- | :-- |
| 8a | **Data**, both ways.  The reader takes its text from a string of any length (`read` stops at 4,095 characters now, and gains by it) | `hywire`: the data half of danlang's `wire.dl`, all 256 characters among it; texts danlang wrote, thawed here, and the Hydra's own the same byte for byte |
| 8b | **Functions**, into a scope | The other half of `wire.dl`: variables, a function that calls itself, the scope's names and limits |
| 8c | **Runs** | The rest of danlang's `rest.dl`: sent after each answer, gone back to, variables still shared; a run stopped in each of the 29 frames, thawed and gone on with, against the same run left in memory; a run thawed by another hylang, started anew |
| 8d | **Nonsense** | `rest.dl`'s bad texts, in the Hydra's form; then some thousands made by changing a good one at random: each is thawed, called if it can be, and hylang must still give right answers after |
| 8e | The documents: hylang's guide and design, the reference's differences | |

* 8a alone is what a page's code needs, and 8b serves a page that sends a function (the demonstration's `/sort`).  8c is for
  a server on the Hydra, and for a program that's to go on after a restart.
* A part of 8c's tests runs with a collection at every allocation, as the scopes' does.
* Nothing here touches the kernel, so the board needs only the paged ROM's chips.
* The collector's repair (long lists of lists) is under way in another session.  It changes `heap.inc`, which this doesn't,
  so the two can be merged in either order, with the ROM images built again.

### **The ways not taken**

* **danlang's text for runs too.**  hylang could write its frames in danlang's form, and the two could then go on with each
  other's runs.  But it would have to invent the code that's already been done, and be changed whenever danlang's
  evaluator is.  Nothing asks for it: a conversation comes back to the server that sent it.
* **The stack and the heap as bytes, in hexadecimal.**  Shorter to write, but it can't be checked, names would be lost with
  the first change of the ROM, and it takes the whole heap along.
* **Only sealed runs thawed**, and no checks.  Then a program that forgets the seal, or loses its key, can be crashed by a
  page.

### **As built**

24 December 2026, all five steps, in the emulator.  On the board since 26 December, in a sealed conversation
([SEAL.md](SEAL.md)), but its tests haven't been run there.  They are `hywire` (data and functions, 161
checks), `hyruns` (runs, 277 checks, then one hylang's run gone on with by another), a part of each with a collection at every
allocation (`hywireg`, `hyrunsg`), and `hydamaged` (480 damaged texts).

| Measured | Characters | `freeze` | `thaw` |
| :-- | --: | --: | --: |
| A form's data, a hash of three | 78 | 10 ms | 20 ms |
| 100 rows of three | 1,183 | 175 ms | 335 ms |
| A function of one variable | 26 | 9 ms | 14 ms |
| A run stopped in one call | 32 | 8 ms | 15 ms |
| ... 10 calls deep | 353 | 55 ms | 120 ms |
| ... 40 calls deep | 1,433 | 225 ms | 480 ms |

(Each the best of five, so with no collection in it.  `thaw` into a scope of 58 names.)

**Where it is.**  All of it is in a library module of hylang's own, `hywire`, from the start: hylang's banks had room for one
half or the other, never for both.  It takes 9.9K of its bank, where the plan's estimate was 3.5-5.2K, and 6.1K are free for
`seal`.  hylang looks for it at the first `freeze` or `thaw`, and the build gives both the same number, so a ROM with another
hylang's `hywire` gets an error, not a crash.

**A run's text:**

| | |
| :-- | :-- |
| `(run 1 {step ...} {thing ...})` | The whole.  1 is the version |
| `{code word ...}` | A step, a frame: its number, then its words from the top of the stack down.  The innermost step is first |
| `(env parent {name value} ...)` | A thing: the variables of a call or a `let`, inside those of the thing `parent` (0: none).  The parent always comes first |
| `(hash {key value tag ...} ... tag ...)` | A thing: a hash, with its tags |

| A value in it | |
| :-- | :-- |
| Data | As `freeze` writes it |
| `(at n)`, `(self n)` | The hash `n`; its methods' own view of it |
| `(the name)` | The function of that name, in the scope it's thawed into |
| `(fun n {names} {code})` | A function, with the variables `n` |
| `(bound (the f) value ...)` | A built-in partially applied |
| `(code x)`, `(in n x)` | Code alone; code with the variables `n` |
| `(error "message" code)` | An error |
| `(rest {step ...})` | Another stopped run |
| `("value" x)` | In code: a value put there, not code |

**How deep.**  A level of an ordinary call takes about 36 characters, so a run about 220 calls deep is the most (150 deep took
5,495 characters; 250 deep is `it's too big to send`).

**What differs from the plan:**

* **A string can be 4,096 bytes long**, escapes not counted, though the whole text must still be 8,184 or less.  `read` and
  `load` take strings as long now, and `read` a text of any length.
* **Code that begins with the string `"value"`**, `("value" x)`, can't be sent in a run: it's how a value in code is written.
* **`exit` in a closed scope** is refused once its status has been worked out, not before.  So an error in the status is the
  one that's seen.
* **The version's test** has the frames' lines of `eval.inc` and `forms.inc` in one number (`FRAMES_CRC`, in `runs.inc`).  When
  it fails, `RUN_VERSION` goes up and the table `fz_kinds` is looked at.

**What the damaged texts found.**  About 11,000 were tried, from good ones changed in a place or three.  Some 15-20% could still
be called.  None crashed hylang, or left it wrong.  Two faults were found, both mended:

* **A forged run could end the program.**  `(run 1 {{8}} {})` is a run stopped in `exit`, and calling it ended hylang, though
  its scope had never been given `exit`.  The check was made as `exit` began; it's where it ends now.  `def`'s, `set`'s and
  `set!`'s frames were tried the same way, and hold.
* **After an error in the midst of code** (a run too big to send), the next `freeze` took a hash for code, and refused it.
  The checks of `hyruns` found this one.

**Room**, in bytes free: hylang's banks, first to eighth, 9, 2,065, 91, 5, 387, 303, 728 and 3,972; `hywire` 6,216; and 86 of
its main RAM.

**Found on the way, and mended after it**: hylang kept only 16 bits of its place in a file it was loading.  So a script of
more than 64K went wrong if a line past that used the reader itself (`read`, `thaw`, `load`), since `load` then went back to
the wrong place.  It keeps 22 bits now, 4 MB (the `hylong` test).

### **As built: atoms are forgotten**

24 December 2026, once the collector's repair was in this branch.  An atom goes at the next collection after the last thing that
held it.  Its tests are `hyatoms` (20,000 atoms, more than the heap holds, and those still held as they were) and `hyatomsg`
(a collection at every allocation).

* **An atom is no longer kept by its place in the table of names.**  The collector follows a chain of names past the atoms in it,
  and takes those nothing else has marked out of their chains before it sweeps.  Making an atom, or finding one, is as it was.
* **Three things hylang held out of the collector's sight** had to be shown to it: the reserved tags' names, Ctrl-C's code, and a
  system error's code while its message is made.  They were safe only because no atom ever went.
* **The proof** is hylang's own tests, run with collections forced at random moments: some 6,000, and the same answers each time
  (but where a test measures time).  With the three left out on purpose, three of the four scripts tried went wrong, so it does
  find such a fault.
* **It costs** 1.2% in a loop that does little but collect, and 190 bytes of the sixth bank, which has 70 left.  The fourth has 48
  more than it had.
* **Symbols stay**, the program's own: `thaw` makes none without a scope, and a scope's go with it.  `read` does make them.

### **What the user decided** (24 December 2026)

Both as proposed: hylang forgets atoms nobody uses (built as a piece of its own, below); and a run frozen by another version of
hylang is an error.  The questions, as they were:

1. **Should hylang forget atoms nobody uses?**  An atom or a symbol, once read, stays till hylang ends.  About 12,000 of them
   fill the heap (measured), and one text has room for 2,000 new ones, so six hostile texts would stop a server for good.
   An honest reader sends the same names each time, so this is only about ill will.  Symbols are easy: `thaw` without a
   scope needs none, and a scope's go when it does.  For atoms the collector has to learn to drop them: 150-250 bytes (an
   estimate) of the sixth bank, which has 303, and some time on each collection, not measured yet.  *I'd do it, as a piece
   of its own after 8d*, once the other session's work on the collector is in.
2. **A run frozen by another version of hylang: an error?**  The other way is to keep reading old versions, which means
   keeping each old table.  *I'd make it an error*: what's frozen is a page out for an hour, not a document.
