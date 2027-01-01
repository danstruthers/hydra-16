## **Native functions in hylang**

*Built* (January 2027), on the branch `gd-hylang`; run in the emulator only, on a 1.8D and a 2.0A.  Times are the emulator's.

hylang runs a function as bytecode, or as what its own compiler makes of that: still hylang, with its lists, its numbers of any
size, and every value looked at as it's used.  Gold Digger's rules took 197,000 cycles a tick that way, twenty times what a game at
40 ticks a second has.  A **native function** is written in hylang too, but knows only whole numbers of 16 bits and bytes, and a
compiler makes the 65C02's own code of it.  The same rules take some 10,000 cycles.

**In short:**

* `(use "native")`, then `(native {f x} {body})`, typed at the prompt or in a file.  `(native-load "rules.hl")` takes a whole file of
  them and keeps the code beside it, in `rules.nat`, so it's compiled once.
* The compiler is a command of its own, `native`, two banks of the paged ROM.  hylang itself has two small built-ins more
  (`native-call`, `native-part`), and no more main RAM or banks.
* The same compiler is written in JavaScript too, `hydra-os/tests/ref/native.js`, which is the reference: both must make the same
  bytes and say the same words.
* `(native-mode :check)` compiles with every index, byte and number looked at; `(native-mode :plain)` makes the same source ordinary
  hylang.

### **The language**

| | |
| :-- | :-- |
| `(native {f x ...} {body})` | A function: 12 arguments at most, each a number.  It gives a number, T or NIL, or nothing |
| `(native-buffer {b} n [fill])` | `n` bytes, 1 to 8,000, each `fill` (0), or the first ones from a list.  `(b i)` is one of them; in ordinary hylang `b` is a buffer |
| `(def {k} 5)` | A number's name.  At the prompt, any whole number defined before the function is known to it |
| `(byte {x ...})` | Inside a function: these variables are 0 to 255, which is quicker |
| `(native-load files [saved])` | A file, or a list of them, compiled together; `saved` is `rules.nat` if the first is `rules.hl` |
| `(native-bank)` | In files: what follows is in the next 8K bank (8 at most).  It does nothing if nothing is in this one yet |
| `(native-export {f ...})` | In files: only these can be called from ordinary hylang.  Without it, all can |
| `(native-mode way)` | `:fast` at first, `:check` or `:plain`; with no argument, which it is |
| `(fd-read fd b [at n])`, `(fd-write fd b [at n])`, `(fd-seek fd n)` | An open file's bytes into a native buffer, or from one, and its place.  How many (0 for `fd-seek`), or -1.  Ordinary hylang has them too |

A body has the words of ordinary hylang that deal with numbers: `+ - * quot rem min max 1+ 1- lo hi len`, `bit-and bit-or bit-xor shl
shr`, `< > <= >= == eq != neq <> zero? one? pos? neg? not and or`, `if do while dotimes`, `=(x n)` and `(set! x n)`, `peek poke
buffer-get buffer-put buffer-fill buffer-copy`, and calls of other native functions.

**What it means is what ordinary hylang means**, in the same order, as long as every number fits 16 bits and every index its buffer.
Past that a native function does what the processor does: a sum wraps, a byte keeps its low 8 bits, an index reads what's there.
`:check` makes each of those an error.  Three things are refused that ordinary hylang allows, as they're mistakes far more often than
not: a number as a test (0 is true in hylang), something worked out and not used, and a function that gives a number one way and T
or NIL another.

A function can't call itself, straight or through others: its variables have one place each, in main RAM, not on a stack.  That is
most of why the code is quick.

### **How it's compiled**

1. **The text** is made tokens, and a file's forms are taken in order: buffers get their places, numbers their names, functions are
   noted.
2. **A function at a time**, those it calls first; there's always such an order, as none can call itself.  So whatever it calls has
   its place already, and nothing is put right afterwards.
3. **Its tokens are made a tree**, where every name is looked up and most mistakes are found.
4. **Each part of the tree has a kind**: a number from this to that, T or NIL, or nothing.  A number that can only be 0 to 255 is worked
   out in a byte, and a sum that can't pass 16 bits needs no check.
5. **Its code is made in one walk** of the tree.  What `.A`, `.Y` and the pointer hold is kept in mind, so a value just stored isn't
   loaded again, and a buffer's byte is reached by `b,y` where its place allows.
6. **The branches' lengths** are settled, and the code goes to its bank's end.

### **In the machine**

Each bank of a program is a hylang buffer of 8,184 bytes.  A buffer that big has an 8K RAM bank to itself and never moves, so code can
be put there to run at `$8008`.  A native buffer is a part of such a bank, made a buffer of hylang's without copying it: both
languages change the same bytes.

| In a bank | |
| :-- | :-- |
| `$8008` | `NV`, the form (1), which of the program's banks it is, and the 8 banks' numbers as `$00` takes them |
| `$8014` | The same code in each: a call into another bank, a byte of another bank's buffer, the ways out for Ctrl-C and for an error |
| then | Buffers, functions, and the routines they use (a product, a quotient ...), each put in only where it's needed |

An **entry** is ten bytes and a name: how many arguments, which are bytes and where they go, what comes back, where the code is.
`(native-call banks entry arg ...)` looks at all of it before anything runs: the banks are whole ones with a program's head, the entry
is one, the arguments are as many as it takes and fit.  So no arguments, however wrong, run something that isn't a native function.
`(native {f x} ...)` makes an ordinary function round that, which can be passed to `map`, given to a closed scope, called from an event.

Code and hylang share a few places of hylang's main RAM, at the same address in every build (`hylang.cfg`'s `PINNED`, checked by the
assembler): the Ctrl-C flag, which every loop looks at; the stack to go back to; the functions' variables (1,520 bytes, for them all);
and twelve bytes of the zero page.

### **The command, and what it gives hylang**

`native [-c] [-o saved] file ...` compiles files by hand.  hylang runs it with `-p` and reads what it writes on a pipe: texts of hylang, each
after its length, which it evaluates in turn (`(native.piece bank place size)`, `(native.fun {head} bank entry)` ...), with the code's bytes
after those that ask for them.  The library, `/lib/hylang/native.hl`, has those words.  At the prompt (`-i`) the command is given what it knew
after the last form, its *state* (every function's place and kind, every buffer's, the routines each bank has), then the new text; so a
function typed now can call one typed before.  One defined again takes the old one's place by a jump, if it's called the same way; else
hylang says which functions still call the old one.

Stopped half way, by Ctrl-C or for want of room, the functions made before are as they were, or (the one being defined again) new.  But what the
compiler knew of them is gone, so the next form begins a program of its own, in banks of its own: it can't call them, and hylang still can.  So
nothing is ever put where the old program's code might be going.

**The saved file** (`rules.nat`) is the same stream, after a head: the compiler's number (made from its own code at each build), its length,
a CRC-16, whether it has the checks, and each source's name, length and time.  If all that is as it should be, the sources aren't read at
all, only looked up, and the stream is sent as it is.  If anything isn't, it's compiled again.  The file is written last and whole; a file cut
short has a wrong length, so it's never used.  Where it can't be written (a full card, a folder that's read-only) the command says so, and the
functions are compiled each time.

### **Limits**

8 banks; 255 functions; 128 buffers and 128 named numbers; 12 arguments; 64 variables in a function; names of 63 letters.  In one function: 400 parts
in its tree, forms 40 deep, 4,000 bytes of code.  Past any of them it's refused, with the words that say which.

### **Sizes and times**

| | |
| :-- | :-- |
| The command | Two ROM banks (16,248 and 16,206 bytes; 136 and 178 free), 4 RAM banks as it works and one for each bank of the program |
| The ROM disk | `native.hl`, 7.8K |
| A native function called from ordinary hylang | About 2,100 cycles, and some 400 to 1,300 more for the ordinary function round it |
| ... from another native function | A `jsr` and its arguments stored; some 60 cycles more into another bank |

| Gold Digger's rules: four files, 41K of source, 4 banks | 1.8D | 2.0A |
| :-- | --: | --: |
| Compiled, the first time | 20.1 s | 8.3 s |
| Loaded, each time after | 5.5 s | 2.3 s |

A tick of them on level 8, compiled: 10,311 cycles in the middle of 500, 12,939 at the 99th of 100.  HyForth's own rules take 11,687 and at
most 18,223.

Three of the benchmarks (`hydra-os/sdcard/bench`), written again as loops over named buffers, one run on a 1.8D, beside HyForth's and ordinary hylang's:

| | Native | HyForth | hylang |
| :-- | --: | --: | --: |
| `sieve`: the primes below 1,024 | 74 ms | 166 ms | 1,085 ms |
| `sort`: 100 bytes by insertion | 55 ms | 283 ms | 1,790 ms |
| `chars`: the a's in 64 characters, 40 times | 28 ms | 114 ms | 770 ms |

Loading is mostly hylang's work, not the command's: 118 expressions in 35 pieces of text, and each bank's buffer made.

### **How it's tested**

`hydra-os/tests/suites/native.js` (`node sim/test.js --near native`):

* **The reference against the meaning** (`nativeref`): made-up functions compiled by `native.js` and run on a 65C02, beside the same
  trees worked out as ordinary hylang has them (`ref/nativeeval.js`).
* **The command against the reference** (`native`, `nativesays`, `nativemost`, `nativesaved`): the image run alone on a 65C02 with a made-up kernel
  (`ref/nativeimage.js`), on the same functions: the same bytes, or the same words.  Every message it has, every limit and one past it, sources with
  something in them spoilt, every byte of a saved file changed.
* **Both in the system** (`hynative...`): the same functions compiled, compiled with checks and as ordinary hylang give the same answers; Ctrl-C, files
  changed between runs, no room, read-only, two at once.
* **Gold Digger's rules** (`gdnative`, `gdchecked`): beside its model, the whole state after each tick.

To change what the compiler makes, change `native.js` first and its twin in `modules/native` to match: `node tests/ref/nativeimage.js --fuzz 200 1`
then says where they differ.

### **Not done**

* An array of words: two buffers, or two bytes in one, do for it.
* A native function can't be frozen, or sent to another task.
* With one RAM module (128K) hylang has no bank to spare for them: `out of memory`.  Two are enough for a small program.
* No listing of the code is made on the Hydra; `node tests/ref/native.js -l FILE` prints it on the PC.
