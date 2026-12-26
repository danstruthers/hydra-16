## **`seal` and `talk` in hylang**

*Built* (24 December 2026), step 9 of the events plan ([EVENTS.md](EVENTS.md)); tried on a board, a 1.8D, on 26 December
(the manual's `door.hl`, read with `textsurf`).  This is the plan as it was approved, then [what was built](#as-built), which
differs from it in places.  Times are the emulator's with a 2.0A board (7.16 MHz) unless they say otherwise; a 1.8D board
takes about twice as long.

`talk.dl` is danlang's way to write a conversation of many pages as one function.  The server keeps nothing: the rest of the
function goes out in the page, as text (`freeze`), and comes back with the reader's answer.  `seal` is what makes that safe, since
frozen text is code, and whoever holds it could change it.

**In short:**

* **danlang's `talk.dl` runs in hylang already**, unchanged, with a stand-in for `seal` (tried, with both of its demonstration
  conversations).  So little is new in it.
* **An answer takes 0.8 to 1.4 s**, and most of that is writing the page, not the seal.  The aim is half.
* **SHA-256 is fast enough**: 61,723 cycles for 64 bytes, from a prototype checked against Node's.
* **danlang's seal should change a little**: it hashes two bytes for each character.  One would halve the time (question 1).
* **Nobody can reach a hylang program with a question yet**, from a PC or from the Hydra itself.  A small device would do it
  (question 2).
* **`random` can't make keys**: its generator has 32 bits, started from the clock.  `new-key` needs better.

### **What it is**

| | |
| :-- | :-- |
| `(new-key)` | A key, made at random: 64 characters, `0`-`9` and `A`-`F` |
| `(seal text key)` | The text with its seal before it, 64 characters that only `key` makes.  A key under 16 characters is an error |
| `(unseal sealed key)` | The text; or `'unseal': it isn't as it was sealed` (`:perm`), if any of it was changed or it's another key's |
| `(use "talk")`, `(grid-talk code key [names])` | A function of a question's text that gives the page to answer it with |

```
(use "talk")
(def {hello} (grid-talk {
  (fun {talk} {do
    =(said (ask {{:form {} {:input {{:name "who"}} "Your name?"}}}))
    [[:p {} "Hello, " (said :who)]]})} key))
```

A seal hides nothing: the text can be read.  Nor does it stop the same text being sent twice, which is what lets a reader go back.

### **What was tried**

**SHA-256's block**, 64 bytes, written two ways.  Both gave Node's answer for 40 random messages of 0 to 273 bytes:

| | Cycles | 7.16 MHz | 3.58 MHz | Its size |
| :-- | --: | --: | --: | --: |
| Tables for the rotations | 61,723 | 8.6 ms | 17 ms | 5.3K, 3.8K of it tables |
| Shifts | 131,292 | 18 ms | 37 ms | 2.3K |

Each always takes the same time, whatever the text, so its time tells nobody anything.  [EVENTS.md](EVENTS.md) guessed 100,000.

**One seal, or one unsealing**, by those (an answer needs one of each):

| The text | danlang's way, two bytes a character | One byte |
| :-- | --: | --: |
| 573 characters, the longest of these runs | 0.22 s | 0.11 s |
| 4,000 | 1.1 s | 0.57 s |

**The two conversations**, danlang's own `talk.dl` and `idml-write`, without the seal's time:

| | The run, frozen | The page | An answer |
| :-- | --: | --: | --: |
| "You said" | 117-233 characters | 296-473 characters | 0.85 s |
| "Guess my number" | 532-573 | 807-856 | 1.1-1.4 s |

`freeze` takes at most 30 ms of an answer and `thaw` 45.  Writing a page like the second takes about 600, or 530 if the hidden
value isn't looked at a character at a time.

### **How**

**SHA-256 is a library module of its own**, `sha`, one bank, called by `XCALL` as the number libraries are.  With its tables it would
leave `hywire` 0.2K at best, and any program can use it there.  The ROM has the room: 84 of its 256 banks are used.  The caller lends it 1K of
RAM.  hylang lends its collector's marks, which nothing uses between collections, so its own RAM stays as full as it is.

**`seal`, `unseal` and `new-key`** are in `hywire`, beside `freeze`: 0.5-0.8K of the 6.1K free.  `unseal` compares all 64 characters
before it says no.

**`new-key` hashes together** all it can find that's hard to know: the clock, the ticks, the VIA's timer (which changes every cycle)
read many times, how the heap happens to lie, and the last key it made.  That should be far too much for somebody on the grid to
guess.  I can't prove how much it is, though, and in the emulator it's the same each time.  A key can also be made by danlang on a
PC and copied over.  Either way it's kept in a file, so that pages out there stay good after a restart.

**`talk.hl`** is danlang's `talk.dl`, with two changes:

* It has a writer of its own, since `page.dl` and `idml.dl` are far too big to load here (GRID.md, step 3).  What it writes must read
  as the same page, though not always in the same characters.
* A run may take 5 s, not 2.

**What limits a conversation:**

* **The sealed text is a string in the reader's answer**, and `thaw` takes strings of 4,096 characters.  So a frozen run can have
  4,032: about 110 ordinary calls deep.  `talk` says so when a page is sent, not when it comes back.
* **Each form in a page has its own copy**, and a page is a string, 8,184 characters at most.

**How it's reached** (question 2).  A reader's program opens the page's file, writes the question, goes back to the start and reads
the answer; that's what `SUBMIT` is, for danlang and for `textsurf`.  On the Hydra no program can be behind a file like that:
only drivers serve files.  So a device in `kdev`, as pipes are, which has 1.5K free in its bank:

```
(use "talk")
(answer "guess.idml" (grid-talk guess key))         ; /dev/ask/guess.idml is there till the program ends
```

* **One question at a time** for each file; the next reader waits.  Reading without asking is the empty question: the first page.
* **hylang waits as for anything else** (`:ready`), so a program can answer several files, and have timers and keys.
* **If the program ends**, its readers get an error, not a wait for ever.
* **From a PC**, `exportfs` serves it with no change, as it's a file.  `exportfs` does one thing at a time, though, so its other
  files wait while an answer is made.
* **From the Hydra itself**, `textsurf /dev/ask/guess.idml`.  It's a way to try it all on one machine.

It isn't only for `talk`: any program could answer questions so, in any language.  It's the smallest piece of what
[9P.md](9P.md) calls hylang file servers.

**`textsurf` needs its mend for these conversations.**  It cut a hidden input's value short (at 124 characters), and these are 180
to 640 with their seals (danlang's 460 to 1,480).  The branch `reborn-textsurf-hidden` (`3f681407`, 2026-12-24) sends them whole,
and danlang's `talk` runs to its end with it, by that session's tests.  It's in `reborn` now (c947d6ad).

### **The steps**

Each with its tests first, seen to fail, and the whole suite green before the next.

| Step | What | Tests |
| :-- | :-- | :-- |
| 9a | **`sha`**, the library | `sha`: the standard's examples; every length from 0 to 200, against Node's; the cycles of a block, a budget |
| 9b | **`seal`, `unseal`, `new-key`**, and danlang's change (question 1) | `hyseal`: the published HMAC-SHA256 examples whose keys are long enough; texts sealed by danlang, and the other way; a text changed at each of its places; other keys, short ones; the same with a collection at every allocation |
| 9c | **`talk.hl`** | `hytalk`: the 11 checks of danlang's `talk.dl` that need no network; its pages read by danlang's `idml-read`; a conversation too deep; the time of an answer, a budget |
| 9d | **`/dev/ask`** and `answer` (question 2) | `ask`: two readers at once; a question of 8,184 characters, and a longer one; a program killed with a reader waiting; a reader who goes away.  `hytalk9p`: a whole conversation through `exportfs`, hylang ended and started again in the midst of it |

9a to 9c are of use without 9d: a program can answer by any means it has.

### **What's likely to go wrong**

* **Room in `kdev`** (9d).  Its bank has 1.5K free, and I'd expect to need 0.9-1.3K.  If it's more, the device goes in a module of its
  own, which costs a task.
* **The time of an answer.**  If a shorter writer in hylang isn't enough, `idml-write` goes in assembler, in `hywire`.
* **A run frozen by an older hylang** is an error once the ROM changes, as FREEZE.md decided.  A reader in the midst of a
  conversation then has to begin again.

### **To decide**

1. **Shall danlang's `seal` hash one byte for a character, not two?**  It hashes UTF-16 now.  UTF-8 is the same for letters, takes
   half the time here, and lets both be tested with the published examples.  It's two lines of `Snapshot.cs`, on a branch
   for you to merge.  Pages sealed before the change stop being good.  Proposed: yes.
2. **Shall step 9 have `/dev/ask` in it?**  Without it `talk` works, but no reader can reach it.  Proposed: yes, last.

### **As built**

| | Tests, on both boards |
| :-- | :-- |
| 9a, `sha` | `sha`: 475 hashes against Node's, and a block's cycles |
| 9b, `seal`, `unseal`, `new-key` | `hyseal` (39 checks, and 34 seals against Node's), `hysealg` (a collection at every allocation), `hynewkey` |
| 9c, `talk.hl` | `hytalk`: 36 checks, its pages, its times |
| 9d, `/dev/ask` and `answer` | `ask`: 69 checks of the device, then `answer` with readers of their own; `hytalk9p`: a conversation from the PC, hylang killed in the midst of it and another begun |

**`new-key`, as planned, made keys that could be guessed.**  The console wakes on ticks, so a program starts on one, whenever
its line was typed: the same machine gave the same key again when the line came up to 18,000 cycles later.  What was left to
guess was about 18 bits after an hour, some 260,000 keys.  So it also hashes 1K of a RAM bank that nobody has used since the
power came on, which holds what the chips woke up with.  `hynewkey` flips one bit of that bank, and wants another key.  Two
things to know:

* **In the emulator** that RAM is made from a seed, so its keys are for tests only.
* **On a board** I'd expect plenty of chance in it, but nobody has measured it.  If every bank has been used since the power
  came on, or the Hydra was only reset, a key made then has less in it than one made after a power-on.  A key for something that
  matters can be made on a PC (danlang's `(new-key)`) and copied: any text of 16 characters or more will do.

**An answer takes 0.46 to 0.50 s**, both seals in it; the plan's 0.8 to 1.4 was without them.  On a 1.8D board it's 0.93 to
1.05.  When the heap is collected in the midst of one, that's half a second more (one second on a 1.8D).  What made the
difference:

* **The writer writes as it goes** (`output-of`), and joins nothing.  A page like the second takes 115 ms, not 600.
* **`str-replace` and `str-split` go straight to the next place** their text's first character is at.  Escaping a text that
  needs none was most of a page's time, and every program gains by it.

**Other differences from the plan:**

* **`sha` works in 1K of a RAM bank** the caller names, not in its RAM.  hylang gives it its numbers' text bank, so the
  collector's marks aren't needed.  It takes a flag for text, too, to hash characters from 128 on as UTF-8's two bytes, as
  danlang does now.
* **`talk` says a run is too long before it seals it**: on a 1.8D board, sealing one that long took the rest of the page's five
  seconds.
* **`/dev/ask` is `#q`**, 1,062 bytes of kdev's bank, which has 522 left.  A program opens `/dev/ask/new` and writes its file's
  name, so it needed no new system call.  Each reader has a RAM bank of kdev's for its question, then its answer.  With the
  pipe-like buffer I first thought of, two readers through `exportfs` could have stopped it for good: the second one's write
  would have waited for the first one's answer, and `exportfs`, which does one thing at a time, would never have read that.
* **`answer` gives an error as text**, `Error: ...`: a reader over 9P can only be given an error's number.

**danlang's change** (question 1) is on its branch `feature/seal-utf8` (2b901d2), for the user to merge.  Till then, texts
sealed by one and opened by the other don't agree.  Texts danlang sealed before it aren't good after it.

**Found on the way: a task waiting for a busy server can wait for seconds.**  The kernel lets it in when the server is free as
the scheduler looks, but a program that asks that server again and again has nearly always got in first.  Here `sketch`, asking
`vid` for the mouse at each turn of its loop, kept kdev from handing `vid` the mouse's next move for 10.8M cycles (3 s), and
moves were lost (the `draw` test, on a 1.8D board).  `/dev/ask` only brought it out: its line in the namespace made each `open` a
little slower, and that loop came to almost exactly five ticks.  The build before it waits up to 2.5M cycles, given four more
binds nobody uses.

It's mended in the kernel, with step 9: while a task waits for a server, the caller being served gives way as its call ends
(`call.s` and `sched.s`, 20 bytes).  The base's new test, `fair`, has a server that's busy at every tick, where a wait went on
till the other callers were done.  The longest of eight reads there, in ticks of 5 ms (one read alone takes one or two):

| | Before | After |
| :-- | --: | --: |
| Beside a task that reads it again and again | 183 | 2 |
| Beside two of them | 126 | 3 |
| Beside one in the foreground | 176 | 9 |

Semaphores had the same fault, and were mended after it (`sem.s`; the base's test `semfair`): one given back goes to the next task
that waits for it, in turn.  They used to wake them all, so a task that took a mutex again at once kept another waiting 182 ticks,
and of two waiting for a count, one had every one that was given.

Then the suite, its times moved a little, found an older one: a driver that naps between its calls (`SRV_NAP`: `kdev`, `cons`)
could sleep 512 ticks for the 3 it asked, the keyboard dead for 2.5 seconds.  It was free to be called before `SLEEP` had its wake
time, and a call that got in just then changed the count of ticks, kept in the driver's zero page.  Its time is worked out first now
(`task.s`; the base's test `drvstart`: 104 naps, called all the while, a switch at every point of their beginnings).

**Room**, in bytes free: hylang's banks, first to eighth, 9, 2,042, 91, 18, 387, 70, 728, 3,741; `hywire` 5,070; 66 of its main
RAM.  The ROM has 86 of its 256 banks used.
