## **The grid's browsers: textsurf and surf**

*A plan* (December 2026); its steps 1 and 2 are built, in danlang's branch `feature/looks`; step 3, the measuring, and
3a, the library, are done, and 4, `/grid`, both in the branch `reborn-textsurf`.  The grid is documents linked at SURFs
(`grid!host/path`) and carried by 9P.  Its prototype is in danlang on the PC, with a text browser.  This is how it
becomes two programs, on the Hydra and on the PC both:

* **`textsurf`** shows pages on a terminal: the Hydra's serial port, its Vera X screen, or the PC's console.
* **`surf`** shows them drawn, with a mouse: on the Vera X, and in a window on the PC.

The pages' language, and how they're shown, is [IDML](../idml.md)'s specification.

On the PC they're danlang.  On the Hydra they're assembler, with hylang only where a page or the reader has code of its own.

---

### **The parts**

What a page is and does must be the same in all four, so all but the drawing is shared.  On the PC the parts are danlang's
libraries:

| Library | Does | Now |
| :-- | :-- | :-- |
| `idml` | A document's text read, and written | Built in danlang |
| `grid` | The verbs: `select`, `create`, `update`, `delete`, `submit` | Built in danlang |
| `looks` | The look and the palette each element ends up with | Built in danlang |
| `page` | A page's elements, its code, its events | Built in danlang |
| `layout` | A page and a width made into rows | Built in danlang |
| `ansi` | Rows as a terminal's text | Built in danlang |
| `textsurf`, `surf` | Rows drawn; keys and the mouse | `textsurf` is built in danlang (its old `surf.dl`) |

**What `layout` gives** is drawn by either program without a look at the document again:

| Name | Is |
| :-- | :-- |
| `(layout page width)` | A hash: `:rows`, from the top, `:actions` and `:places` |
| A row | A list of runs: `{column text style id}`, `id` that of what's acted on there, or NIL |
| A style | `{attributes ink paper}`, its colours still by name, so that a palette can change without a new layout |
| `:actions` | What can be acted on, in the document's order: `{kind id row column}` |
| `:places` | The row of each id, for `#part` |

An edge is runs too, in `+ - | =`, their style's attributes having `:line`, so a program can draw it better.  A picture will
be a run with its SURF and its size in lines; for now it's its content.  `page-text` is the rows as plain lines.

**On the Hydra**, where these are far too slow in hylang (step 3, below):

| Part | Is |
| :-- | :-- |
| Reading pages, looks, layout | Assembler, a ROM library that `surf` uses too.  danlang's are its specification, and their tests its tests |
| `textsurf`: the screen, keys, links, forms, going back | Assembler, a program |
| Pages' code, and `surfer.hl` | hylang, in a task of its own, which `textsurf` starts only for a page with `~code`, or if there's a `surfer.hl` |

* The document is in the browser's own RAM banks, not hylang's heap, so neither has to be small for the other.
* A page without code doesn't wait for hylang to start.
* A page's code that never ends can't stop the browser, which goes on taking keys and can stop that task.
* The two tasks talk in messages: events one way, and the other what the code asks for (an element's text, its new text ...).
  An element is made a list only when code asks for one.  A `:key` handler costs each key a message there and back, but only
  if there is such a handler.

---

### **textsurf**

A top row with the page's title and SURF, the page, and a bottom row for messages and what's typed.  The top row is the
program's: no page can draw there.

| Key | Does |
| :-- | :-- |
| Up, Down, Page Up, Page Down, Home, End | Moves through the page |
| Tab, Shift-Tab (on the Hydra Tab or Right, and Left) | Chooses the next thing to act on, or the last |
| Enter | Follows it, presses it, ticks it, or edits it |
| A number, then Enter | Acts on the thing of that number (`n` shows the numbers, or not) |
| `b`, `r`, `g` | Back; the page again; go to a SURF |
| `/` | Finds text in the page |
| `t`, `l` | The page's text as it was sent; its looks off, or on |
| `q` | The end |

* **`textsurf - [file]`** takes its commands as lines, as the prototype does, for scripts and tests.
* **Only the rows that changed are written.**  At 115,200 baud 80 x 24 characters take a sixth of a second, more with
  their colours, and a page with a clock on it changes each second.
* **On the Vera X's screen it works as it is**, since that's an ANSI terminal too; the stand-ins for underline and the
  others are IDML's.

### **surf**

The same page, drawn.  It adds pictures, the mouse and drawn edges, and may draw headings bigger.

**On the Hydra** the screen has two forms, and neither has everything:

| | Text | Pictures |
| :-- | :-- | :-- |
| `mode 80x60` | 80 x 60 | 640 x 480, in 2 colours or 4 |
| `bitmap 320 8` | 40 x 30 | 320 x 240, in 256 colours |

It starts in the first, which is the one to read in.  A key changes to the second, and a picture alone is always shown in it.
The text is layer 1's characters, so it scrolls and is written as fast as a terminal's, and only pictures are drawn on the
bitmap behind it.

**On the PC** danlang can't open a window.  It needs a small library that can: a window, text in cells, a bar, a line, a
picture, and the keys and the mouse as events.  Its words should be hylang's `video.hl`'s where they do the same thing.

---

### **The events**

Two kinds of code can ask for events: a page's, which is a stranger's, and the reader's own, which goes with the program.

**A page's** are listed in [IDML's specification](../idml.md#events), and the same in both programs.  What makes each happen:

| Event | `textsurf` | `surf` |
| :-- | :-- | :-- |
| `:press`, `:follow` | Enter on it, or its number | That, or the mouse's left button on it |
| `:submit` | A `submit` button pressed; Enter in the form's last text input | The same |
| `:change` | Enter or Tab after typing; a `check` ticked | That, or the mouse pressed elsewhere |
| `:edit` | A key typed in an input.  With `-`, once, before `:change` | A key |
| `:choose`, `:leave` | Tab, Shift-Tab, or its number | That, or the mouse's button |
| `:over`, `:out` | Never | The mouse moved |
| `:loaded`, `:failed` | Never: pictures aren't fetched | A picture come, or not |
| `:load`, `:unload` | A page opened; left (a link, `b`, `r`, `g`, `q`) | The same |
| `:resize` | The terminal's or its window's size changes | The mode changes; on the PC, the window's size |
| `:scroll` | Any key that moves through the page | That, or the mouse's wheel on the PC |
| `:error` | A handler's error | The same |
| `:keys :press` | A key that isn't in the table above | The same |

**The reader's own code** is a file of hylang (danlang on the PC), `/sram/grid/surfer.hl` (on the PC
`surfer.dl` in `$GRID`, or `.grid` in the home folder), loaded as the program starts,
with all that hylang has.  Its events' source is `:surfer`:

| Event | When | Data | What's done without |
| :-- | :-- | :-- | :-- |
| `:start` | The program is ready, with no page yet | NIL | The first page is opened |
| `:open` | A page is about to be fetched, whatever asked for it | `{verb surf}` | It's fetched |
| `:opened` | It has been read, and its code not yet run | The page | Its code is run |
| `:shown` | It's on the screen for the first time | The page | |
| `:failed` | It couldn't be fetched or read | `{surf text code}` | The error is shown |
| `:closed` | It has been left | The page | |
| `:ask` | A page's code uses `grid` | `{verb surf}` | It's asked |
| `:alert` | A page says something to its reader | The text | It's shown in the bottom row |
| `:stopped` | A page's code was stopped, for its time or its memory | `{page code}` | It's said to the reader, in one line with why |
| `:looks` | The looks are about to be worked out | The page | The reader's own are laid on last |
| `:key` | A key, before the program or the page has it | The key | The program does what it's for, or gives it to the page |
| `:mouse` | In `surf`: the mouse moved, or a button did | `{x y buttons}` | The program does what it's for |
| `:end` | The program is about to end | NIL | |

As with a page's, a handler takes the place of what's done without, unless its value is `T`.  So a page is refused by an
`:open` handler that gives NIL, and a history is kept by one that writes the SURF down and gives `T`:

```
(on :surfer :open (fn {source what} {do (note-it (snd what)) T}))
```

A page's code can't ask for these, nor see that anyone has: `:surfer` is an ordinary name to it, and nothing comes.  Nor can
the page's `signal` make one happen.

---

### **What the Hydra needs first**

1. **A way to the grid** (built: [step 4](#the-steps)).  The Hydra serves 9P (`exportfs`) but isn't a client.  The PC tool
   fetches for it, as a tree beside `/pc`:

   ```
   /grid/cern.ch/hello.idml              grid!cern.ch/hello.idml
   /grid/cern.ch!4800/hello.idml         grid!cern.ch:4800/hello.idml
   ```

   The verbs are what files have already: read, create, write, remove, and for `submit` a write and then a read of the
   same open file.  A Hydra with a network of its own would
   mount its own client at `/grid`, and the browsers wouldn't know.

2. **An `open` that doesn't hold everything up.**  A page from far away can take seconds.  Settled in step 4: an open waits,
   as any file's does, with an error if there's no such page; but only its own program waits.  A browser opens with
   `O_NONBLOCK`, is told "not yet", and asks again till it's there.

3. **Pages' code** needs `await` and closed scopes: EVENTS.md's steps 6 and 7.  `talk` pages need nothing on the Hydra, as
   their code is the server's.

4. **Room, and speed.**  Measured in step 3 (below): as they are, the shared libraries are far too slow in hylang, and leave
   too little of its heap.  So the browser is assembler, and only a page's or
   the reader's own code is hylang ([the parts](#the-parts)).

---

### **The steps**

Each with its tests first, seen to fail.  danlang's are in its own repository.

| Step | What | Tests |
| :-- | :-- | :-- |
| 1 | danlang: the new elements in `idml`, then `looks` and `layout`; the page's new events, and `signal` | Every rule in the specification's part 3, a check each; the first looks, read from the document itself; every event in its list, with what's done without and with `T` |
| 2 | danlang: `textsurf`, from `surf.dl`, with colours, keys and the reader's own code (`:surfer`) | The demo site's pages as text and as ANSI; the hostile pages again (`hostile.dl`), with looks among them |
| 3 | The Hydra: the five libraries measured in hylang, with pages of 1K to 20K | Times and heap, written down here; then what's to be done about them |
| 3a | The Hydra: the library that reads, looks up and lays out, in assembler; its reader first, and timed | danlang's documents for `idml`, `looks` and `layout`, the same rows; the hostile pages; one of 20K |
| 4 | The Hydra: `/grid` in the PC tool and the emulator | `grid`: each verb; a host that isn't there; one that never answers, while the console goes on |
| 5 | The Hydra: `textsurf`, in assembler, without pages' code or `surfer.hl` | Typed keys, a link followed, a form submitted, back; both consoles |
| 6 | hylang's task for pages' code and `surfer.hl`, and the messages (after EVENTS.md's 6 and 7) | The demo site's clock and notes; a page that never ends, stopped, with the keys working all the while |
| 7 | The Hydra: `surf` | The screen as the emulator has it: text, a picture, the mouse on a link |
| 8 | The PC: the window library, then `surf` | The same pages, drawn to a picture and compared |
| 9 | The books | Every example run again in the emulator |

**Step 1 as built**: `looks.dl`, `layout.dl` and the events in `page.dl`, with 211 checks of their own.  On the PC a page of
2K is read in 0.05 s and laid out in 0.05, and one of 19K in 0.2 and 0.3: in proportion to its length.  Two things changed for
pages there were: an input in a paragraph is in its line, no longer under it; and only an input's `name` is an id.

**Step 2 as built**: `ansi.dl` and `textsurf.dl`, with 84 checks.  A page's own words in the last row start *The page says:*, so
that they can't pass for the browser's.  A key typed while a page is on its way waits for it, but Esc, which gives the page
up.  A link to a part of the page it's on moves there and fetches nothing.  Edges are in `+ - | =`, not yet the terminal's line
drawing; the links visited are forgotten at the end.  A page is UTF-8, shown in Latin-1's letters: others have something like
them (a dash, a quote) or a `?`.

**Step 3, the measurements** (22 December 2026, at 3.58 MHz in the emulator, hylang as of `d5370123`): danlang's `idml`,
`looks` and `layout` as they are, and of `page` only what `layout` uses (nothing of `grid`, or of pages' code).  Their rows, for the
pages of 0.9K and 2.4K, are the PC's exactly.  The pages have headings, paragraphs, lists, tables and forms, 78 columns wide.

| | 0.9K | 2.4K | 7.8K | 20K |
| :-- | --: | --: | --: | --: |
| Read (`idml-read`) | 8.6 s | 23 s | 75 s | Can't be |
| Its looks and ids (`page`) | 4.1 s | 8.3 s | 26 s | |
| Laid out (`layout`) | 30 s | 110 s | 338 s | |
| Rows | 21 | 61 | 201 | |

These are with lists that don't keep their scopes (below).  With the libraries as written, 2.4K and 7.8K end in
`out of memory`.  Loading the libraries takes 49 s before any page, 39 of them `looks`, nearly all of that its first looks.

* **A page of 20K can't be read at all**: a string has 8,184 bytes at most.  By the others' times it would take about 20
  minutes.
* **The heap**: the libraries alone take 100K of its 128K (92K with such lists), 61K of it live and the rest gaps in pages of
  one kind of cell.  About 20K is their functions' source, kept though it's compiled.
* **A list made with `[...]` keeps the scope it was made in**, and so all its variables.  A page of 7.8K read is 47K of live
  cells for that; 6K if its lists are made with `cons`.
* **The compiled code** has 64K, and the libraries need more than 118K.  It fills 1.3 s into the layout, and what isn't compiled
  by then is evaluated.  Emptied just before, it fills again in 10 s, and 2.4K is laid out in 88 s in place of 110.
* `idml.attributes`, `idml.element`, `layout.block` and `layout.make` are never compiled: they're too much for the compiler.
* A quicker way over plain text in `idml`, compiled, saved 13% of the reading.

**So**: no tuning of these libraries makes up a factor of 50 or more, which is what a page in a second or two wants.

1. **Reading, looks and layout are assembler**, a ROM library.  It keeps the document in RAM banks of its own in a compact form,
   so neither the 8,184 bytes nor the heap limits a page.  Its text comes in pieces, from an open file.
2. **`textsurf` is assembler too**, and hylang a task beside it, only for code ([the parts](#the-parts)).
3. **danlang's libraries are the specification**, and their tests its tests: the same documents, the same rows.
4. **For hylang itself**, whatever becomes of this: a `[...]` of plain values needn't keep its scope.

The library is a step of its own, before 5, and can be made before 4 or beside it.

**Step 3a's reader, as built** (`reborn/idml/read.inc`): a document from an open file into RAM banks, in one pass, as tokens:
text, and elements each with where it ends, so that one can be passed over.

| | 0.9K | 2.4K | 7.8K | 20K |
| :-- | --: | --: | --: | --: |
| Read, in hylang | 8.6 s | 23 s | 75 s | Can't be |
| Read, in assembler | 0.08 s | 0.19 s | 0.59 s | 1.5 s |
| Banks (8K each) | 1 | 1 | 1 | 3 |

* These are from the ROM disk, opening the file included, at the same clock.  From an SD card or `/grid` the wait for the file
  comes on top.
* **It gives what danlang's `idml-read` does**, errors and their lines too, for the 170 documents of its test (`idml`), and for
  1,250 random ones, tried once.
* Its limits: 200 elements one in another (more is an error), a name of 63 characters, 40 banks.

**And its looks** (`reborn/idml/looks.inc`): the `look`s and `palette`s of the document read, each value worked out once, and an
element's look by its name and what's so (`narrow`, `chosen` ...); a colour's name looked up in the palette, and the nearest a
terminal has, of 16 or 256.

| | 0.9K | 2.4K | 7.8K | 20K |
| :-- | --: | --: | --: | --: |
| Elements | 24 | 69 | 230 | 590 |
| The first looks, and the document gone through for its own | 0.04 s | 0.05 s | 0.09 s | 0.18 s |
| Each element's look | 0.01 s | 0.04 s | 0.12 s | 0.3 s |

* The first looks take 0.2 s to work out, once: they're kept in a bank of their own, and a page starts with a copy.
* **It gives what danlang's `looks.dl` does** for the 132 documents of its test (`looks`), and for 1,000 random ones, tried once.
* Its limits: one bank of 8K for a page's looks, their names and colours.  What there's no room for is passed over, like a
  value that isn't one; so are a value past 255 characters and a `share` of more than 32.
* A page's code can't change a look yet, nor read one as it was written: danlang's `looks-set` and `looks-get` come with step 6.

**And its layout** (`reborn/idml/layout.inc`): the document in rows, each a list of runs of text in one style, with what each
acts on; what can be acted on, numbered in its order; and the row where each id is.

| | 0.9K | 2.4K | 7.8K | 20K |
| :-- | --: | --: | --: | --: |
| Laid out, in hylang (78 columns) | 30 s | 110 s | 338 s | |
| Laid out, in assembler (80 columns) | 0.08 s | 0.26 s | 0.9 s | 2.4 s |
| Rows | 21 | 61 | 201 | 524 |
| Read, its looks and laid out | 0.2 s | 0.5 s | 1.6 s | 4.1 s |

* Each block goes straight onto its rows, and what's laid beside another starts again at the same row, so nothing's moved once
  it's there.  Only a table's cells are gone through twice, to see how wide they'd be.
* **It gives what danlang's `layout.dl` does** for the 187 documents of its test (`idmllib`), each laid out four ways: 40, 70 and
  17 columns wide, with numbers and without, and with something chosen, something pressed, links visited and no colours; and
  for 2,400 random ones the same four ways, tried once.  One thing differs by design: what's past the width isn't there.
* Its limits: 255 columns; 8,192 rows; 24 banks of text; 448 things with an id or to act on, the first 64 characters of an id
  counting; a table's 64 columns; and blocks one in another to about 80 deep (30 or so tables).  What's past them isn't shown,
  or can't be acted on, and `IDML_SHORT` says so.
* **The whole page is laid out again for any change**, a link chosen by Tab included: a quarter of a second for 2.4K.  `textsurf`
  could do less for that when only a run's style changes.

**The ROM library** is two modules of a bank each, with one specification of their calls, `reborn/spec/idml.def`:

| Module | What it does | Calls | Of its 16K |
| :-- | :-- | :-- | --: |
| `idml` | Reads a document, and takes in its looks | `INIT FREE READ LOOKS_NEW LOOKS_ADD LOOKS_WANTED` | 8.3K |
| `layout` | Lays it out, and tells what's in a row, its title, and what's in a form | `NEW DO ROW NEXT ID ACT ATTR STYLE COLOUR NEAR TITLE FORM FIELD` | 14.3K |

* **Nothing crosses from one bank to the other while a page is laid out**: `layout` has its own copy of what both need (the walk
  through a document, a look found by its name), under 1K.  So it takes the times above, as it did in a test's program.
* **They're called as the number libraries are** (`XCALL`).  A program in assembly includes `idmllib.inc` and `idmllib.s`:
  `idml_open` finds them, then `IDMLCALL IDML_READ`, `LAYOUTCALL LAYOUT_DO` ...
* **Their state is in 4K of RAM the program lends them**, `$6E00` to `$7DFF` (3.5K is in use), from `INIT` till it's done with them.
  Its zero page and RAM bank are kept in a call.  A note handler that runs in the middle of one can't count on its zero page.
* A page and its rows are in RAM banks of the program's: 7 for a small page, and 11 for one of 20K.  `FREE` gives
  them all back.
* The test (`idmllib`) is a program that calls them as `textsurf` will, with danlang's rows for the same documents.
* For assembly alone so far.  hylang's own binding, if a page's code wants one, comes with step 6.

**Step 3a is done.**

`surf` is built on the Hydra before the PC because the Vera X is the tighter of the two: what fits there can be made
bigger, but not the other way round.

**Step 4 as built** (`/grid`): the PC tool is the grid's client, and other hosts' documents are files.

```
% cat /grid/cern.ch/hello.idml                  grid!cern.ch/hello.idml
% ls '/grid/localhost!4800'                     a host's directory, at a port of its own
% echo hi >/grid/localhost/notes/new.txt        made, or written again
% ls /grid                                      the hosts reached so far
```

* **On the Hydra it's one line** of `/rom/lib/namespace`: `mount '#P' /grid grid`.  It's `/pc`'s device with a spec, which every
  open carries, so the PC tool knows whose it is.  The console driver is as it was.
* **On the PC** `sim/lib/gridfs.js` is the 9P client and `sim/lib/pcserve.js` shares the line between `/pc` and `/grid`.  The PC tool
  has `/grid` always (`--no-grid`: not), with a folder for `/pc` or without; the emulator with `-i --grid`.
* **A slow host holds up only the program that asked.**  `/pc`'s line has one request out at a time, and gives up after 2
  seconds.  So a request not done in a second (a tenth, when `/pc` or another `/grid` file is in use) is answered
  `E_AGAIN`: the line is free, and the driver has the program ask again, which it does till the answer's there.  Ctrl-C ends
  the wait.
* **The verbs**: SELECT is a read; CREATE and UPDATE a write (which it is, a `stat` says first); DELETE `rm`; SUBMIT an open to
  read and write, the write, a seek to 0, and the read.
* **Errors**: `no such device` for a host that isn't there or refuses; `i/o error` for one that doesn't connect in 10 seconds
  or answer in 30, hangs up, or doesn't speak 9P2000; else the host's own, as the nearest of the Hydra's.
* A connection is kept for a minute after its last file, and a file is read ahead 8K at a time, so the Hydra's reads of 128
  bytes don't each cross the network.
* **A path is 127 characters at most** (63 before December 2026), `/grid/` and the host with it, as everywhere on the Hydra.
  Names over 31 characters are listed by short names that open them, as `/pc`'s are.
* **What a page can reach**: any host and port this PC can, itself among them, but only as a 9P client, and only when a program
  on the Hydra opens it.
* An old PC tool doesn't know the spec, and shows `/pc`'s folder at `/grid` too.
* Tests `grid` (each verb; the hosts that aren't there, refuse, hang up, send too much, or have names that aren't ones) and
  `grid-wait`; the hosts are in the emulator (`tests/gridhost.js`), with no network.  Tried once, by hand, over TCP with danlang's
  demonstration site, and on a board on 26 December 2026, with a host on the PC.
* Found on the way: **rc took a redirection's file refused with `not allowed` for one opened**, and lost its own output after.
  Fixed (`modules/rc/exec.s`).

**Step 5 as built** (`textsurf`): `/rom/bin/textsurf`, 12.5K of assembler (then `programs/textsurf`), with its keys' page
(`/rom/lib/textsurf/help.idml`).

```
% textsurf cern.ch/hello.idml                   grid!cern.ch/hello.idml, on the screen
% textsurf /ram/draft.idml                      a document of the Hydra's own
% textsurf cern.ch - commands                   its commands a file's lines, its pages plain text
```

* **What it shows**: IDML with its looks; a directory's `index.idml`, or a list made of it; a text by its name's end (`.txt`,
  `.md`, `.hl` ...).  A page that's wrong is shown as it was sent, with what's wrong said.
* **The Hydra's own files are SURFs too**, `file!/ram/draft.idml`, for its reader to go to.  A page from the grid can't link to one.
* **A form is sent as danlang's hash**, `(hash {:name "Ann"} {:big T})`, as its `freeze` writes it: a server needn't know which
  browser it is.  What's typed is kept apart from the page, in a RAM bank: 64 inputs, of 124 characters each.
* **A value the reader hasn't typed in is sent whole**, however long, as the page has it: a hidden input's, so that `talk`'s
  conversations hold, and any other's.  It was cut to 124 characters.  `ATTR` gives a value's first 255 characters, and `MORE`, new,
  the rest.  What's typed is still 124 characters at most, so an input with a longer value isn't typed in, and that's said.  A form that
  can't all be written isn't sent: its host isn't asked for the answer, and the error is said.  A page's code gets values whole too,
  and sends them so.  Tests `textsurf-form` and `textsurf-typed`; tried once, by hand,
  with danlang's demonstration site's two conversations.
* **Only the rows that are others are written**: each has a sum of what was written there last.  A key typed in an input writes its
  row alone.
* **A page isn't kept once it's left**, which danlang's is.  So `b` fetches it again, and what was typed in it is gone.  A form's
  answer can't be fetched again without sending the form again: `b` goes from it to the form's page, and never back to it.
* **Ctrl-C** ends a wait for a page; otherwise, the program.  danlang's Esc does the first.
* **A SURF is 117 characters at most**, `grid!` and all: 112 of host and path; a longer one is said to be too long.  (Its
  file's name here is a character longer, well within a path's 127.  Before December 2026 a path had 63, and a SURF 62.)
* **The library has four more things**, for this: the title, a form and its inputs one by one, and what's typed in an input
  asked of the program as it's laid out (`IDML_VALUES`), as visited links are.
* A page's `~code` came with step 6, below.
* Tests `textsurf` (its commands as lines) `textsurf-keys` (its screens, as a terminal has them, and
  what was written) and `textsurf-vera` (the Vera X's screen and keyboard, and its colours).  Tried once, by hand, over TCP with
  danlang's demonstration site, and on a board on 26 December 2026.
* Found on the way: **`ATTR` gave nothing of a hidden input with a name**.  Its record had no element.  Fixed (`idml/layout.inc`).

**Step 6 as built** (pages' code, and `surfer.hl`): `/rom/lib/hylang/page.hl`, 400 lines of hylang over `events` and closed
scopes, and textsurf's side of it, `surfer/code.inc` since step 7.

* **One task of hylang's**, started for the first page with `~code`, or at once if there's a `/sram/grid/surfer.hl`, and kept from
  page to page.  A page is shown first and its code run after, so it can be read meanwhile.  With neither, hylang isn't started.
* **Two pipes.**  textsurf's lines to the task are calls it's to make, a chunk of 252 bytes at a time and only when the task has asked for
  one, so textsurf never waits to write.  What the task wants comes back with its length and its page's number.  textsurf
  waits for a key and the task at once (`FD_WAIT`).
* **The task is stopped** at the end; by Ctrl-C while its code is busy (with nothing busy, Ctrl-C ends textsurf); if it isn't done a
  second after its page was left; if `surfer.hl` doesn't answer in 25 s; and if 8K of events wait for it.
* **An element is changed by writing the document again**, with that element's content or attribute another, and reading it.  The
  library has `FIND`, `CODE` and `SAVE` for that.  What's typed and what's chosen stay.
* **Nothing a page's code says is taken on trust**: textsurf looks at each length, id and SURF, and what goes to the task from a page goes
  in quotes.  The page's scope has the names it's given and no file, shell or terminal, and `grid` only its own host.

| Limit | Here | danlang |
| :-- | --: | --: |
| A run's time | 10 s | 2 s |
| Memory | 40 KB | 64 MB |
| Requests since the reader did anything | 20 | 20 |
| Handlers and timers | 100 | 1,000 |
| `~code` in a page | 8, of 8,184 bytes | |
| An attribute given a new value | 250 characters | |

| Measured, on a 2.0A board (7.16 MHz, the emulator) | |
| :-- | --: |
| The first page with code: `page.hl` loaded | 6 s |
| ... and then its code begun | 1.5 s |
| A later page's code begun | 1.2-1.5 s |
| `set-value` | 0.2 s, and 0.6-1 s from one to the next |
| `grid :select` | 0.5 s |

What a page or `surfer.hl` hasn't got yet:

* `look` (`set-look` is there, but a wrong value isn't an error, and its changes are lost when the looks are turned off and on);
  `freeze`, `thaw`, `seal` and buffers.
* `:return`: a page gone back to is fetched again, and its code begins again.  `:over`, `:out`, `:loaded` and a picture's `:failed`
  never come, as planned, and `:mouse` is `surf`'s.
* The error's code in `surfer.hl`'s `:failed`: it has the SURF and the text.
* A key pressed before a page's code has begun isn't given to it.

Two more things of `surfer.hl`'s own: `(surfer-say text)`, in the bottom row, and `(surfer-go surf)`.

Tests `idmlsave`, `textsurf-code` (its commands as lines), `textsurf-live` (keys beside a clock, and beside code that never ends) and
`textsurf-surfer`.  Pages' code was tried on a board on 26 December 2026, but not a `surfer.hl`.  The browsers' first ROM
banks are nearly full, `surf`'s most of all, so what's added goes in the second, as a host's folders did ([BROWSE.md](BROWSE.md)).

Found on the way:

* **A page could name `..` as its host**, `grid!../rom/README`, and a link so had one of the Hydra's own files, or a form would have
  written to one.  Since step 5.  A host's name can't begin with a dot now.
* **A Ctrl-C just before a fetch was forgotten**, also since step 5.

**Step 7 as built** (`surf`): both programs are now modules in the paged ROM, two banks each, from one set of sources, `reborn/surfer`
(`modules/textsurf`, `modules/surf`; since 31 December 2026 one program, [ROMSPACE.md](ROMSPACE.md)).  What only `surf` has is in `vera.inc` (the screen, the mouse) and `pic.inc` (pictures);
`glyphs.inc` (blinking, struck-out and underlined letters, in the font) is both's, for the Vera X's screen.

* **`surf [SURF]`** wants the Vera X's screen.  Without it, it says so and its status is 1.  It has no script mode.  `m` goes between
  80x60 and 40x30, and is a `:resize`.  The mode, bitmap, palette, text and pointer are put back by `q`, Ctrl-C and a hangup.
* **The mouse**: the left button on a link, a button, a tick or an input; the wheel, three rows.  `:over` and `:out` are of the innermost
  element with an id.  `surfer.hl`'s `:mouse` may take a press or a turn of the wheel for itself.
* **Edges are drawn as lines**, with characters; a `double` is one bright line.  Headings aren't bigger.
* **Pictures are BMX files**, the Commander X16's: a 32-byte header, up to 256 colours, and the rows.  `sim/tools/png2bmx.js` makes one of
  a PNG.  The format is as Prog8's library has it; the X16 forum's own description couldn't be fetched to compare.  Compressed ones
  aren't shown.
* **In 80 columns** a page's pictures are of 1 or 2 bits a pixel, and share black and three more colours.  **In 40**, up to 8 bits, with 240
  colours for all of them, and the nearest once those are used.  The text's 16 are never changed.
* **The page is shown first.**  Then every picture's header is read, the page laid out again once, and the pixels come one picture
  after another, with the keys working.  Ctrl-C stops them.
* **One that can't be on the page** (its size, its depth) shows its content, and chosen, it's shown alone until a key.  So is one on another
  host, which isn't asked for until then.
* **A file isn't trusted**: its header and its real length are looked at before a pixel is read, and `:failed` has why.
* **The bitmap can't be scrolled** by the VERA, so what's shown of a picture is drawn again when the page moves.
* `/dev/vid/ctl`'s `bitmap` takes a palette offset after the bits.

| Measured, in the emulator (pictures at 115,200 baud) | 1.8D | 2.0A |
| :-- | --: | --: |
| A page shown | 2.1 s | 1.0 s |
| A link to the next | 1.5 s | 0.8 s |
| A page down | 0.6 s | 0.5 s |
| A page with two small pictures, to the last | 4.0 s | 2.0 s |
| ... with one of 320x240 in 256 colours | 32 s | 16 s |
| (`cat` of that file alone) | 26 s | 14 s |
| A row's scroll, with the two small ones | 0.4 s | 0.2 s |
| ... with the big one | 2.5 s | 1.2 s |
| A page's code answering, from the command | 30 s | 15 s |

What it doesn't do:

* A page may have 32 pictures, in 64 places, and only its first 255 things can be clicked.
* 31 different letters on the Vera X's screen may blink, be struck out or be underlined, in `surf` and in `textsurf`: they're the font's
  `$80-$9F` (`reborn/surfer/glyphs.inc`), so another window's text that has those characters shows them too while one of them runs,
  and a program that claims all of the chip (`claim all`) takes them away till Ctrl-L.  They're one browser's at a time (`$80` has its
  mark): a second one, in another window, does without till the first has quit.
* Pictures are shown only when its window has the whole screen; another window brought up over it has them behind it.
* After `b`, the wrong thing may be chosen if a picture before it failed or was too big.
* A task killed leaves the screen as it was.
* Both programs take the first four `~looks` of a page; [IDML](../idml.md) allows it eight.
* On a 1.8D, a `~code` of some 55 `(on ...)` lines is past its 10 seconds, and stopped (34, before the events were quicker: below).

`surf`'s first bank is nearly full: the next thing for it goes in the second, or a third.

Tests `surf`, `surf-code`, `surf-styles`, `surf-two`, `textsurf-letters`, `textsurf-styles`, `surf-wheel`, `surf-still`, `surf-events`, `surf-none`, `surf-tile`, `surf-pic`, `surf-pic-bad`, `surf-pic-more`, `surf-pic-stop`, `png2bmx` and
`textsurf-looks`.  Tried on a board on 26 December 2026, with the Vera X's screen and mouse.

**Its events are quicker** (December 2026).  The tour's `events.idml` asks for 17 events and lists what comes.  In the emulator, for
`surf` (`surf-events` measures it):

| | 2.0A, 7.16 MHz | 1.8D, 3.58 MHz |
| :-- | --: | --: |
| From the page shown till it has asked for them all | 12.8 s, and was 21.7 | 27.7 s, and was 48.2 |
| From a click on its button till it says so | 2.9 s, and was 6.4 | 6.2 s, and was 12.7 |

* **The page was drawn again at each thing its code said**, most of which don't show: 17 times for nothing as it began, and three in a click.
  Now what doesn't show (`SAYS_SEEN`) draws nothing.  Nor do the mouse's button let go, and a turn of the wheel at the page's end (`owed`).
* **`page.hl` looked through every handler at each `on`**.  Now it does so once, before it next waits.  A page that has asked for nothing yet is
  taken to want everything, so that a button pressed as its code begins isn't lost.
* **What runs at every event has `if`s, not `cond`s**, which hylang compiles where they are: a list of eight lines is written as IDML in 0.14 s
  at 3.58 MHz, and took 0.65.
* **The list moved the page**: it grew a line at an event, so the button went from under the mouse, which was an event too.  It has
  eight lines from the start.
* What's left is mostly `set-value`, which writes the whole page again, reads it, lays it out and draws it: 1.2 s of this page at 7.16 MHz, twice in
  a click.  Changing the element where it is would save most of that, and isn't done.

Found on the way:

* **A page's looks were fetched from any host**, which so learnt who read the page.  Since step 5, in both programs; danlang's was
  right.  Only the page's own host is asked now.
* **A page without code waited** a tenth of a second for each thing there was to do, which made pictures eight times slower.

**Step 8 as built** (the PC's `surf`): in danlang, `grid/surf.dl` runs `lib/surf.dl`, which shares `textsurf.dl`'s keys, forms and history.

* **danlang can draw and open windows**, for any program: surfaces of pixels, pictures (BMX, and PNG), and windows.  `lib/video.dl` has
  `video.hl`'s words for them.  The letters are the Hydra's.
* **Windows are SDL 3's**, by the package `ppy.SDL3-CS`.  It's loaded when a program opens a window, so danlang starts as fast as before
  (164 ms, and 163 without).  It's behind a small interface, with a second kind that has no window, for tests.
* **The window's work is on the process's first thread**, as a Mac needs, and danlang's program on another.
* **Pictures may be of any size** and are made smaller to fit.  32 a page.  One on another host is asked for only when chosen, and then
  shown in its place, not alone as on the Hydra.
* **The letters are drawn larger** by a whole number on a screen with small pixels, and `m` doubles them.

danlang's 1,549 checks, the grid's 1,598 and 421 programs' output pass.  Tried in a real window on Windows, but its keyboard and mouse only
with SDL's driver for tests; Linux and macOS not at all.  Windows may stop the program while its window is moved.

**Step 9 as built** (the books): the manual has a Chapter 26, The Grid, and what was 26 to 29 is 27 to 30; the Technical Reference has a
Chapter 6, IDML; and [docs/10-grid.md](../../10-grid.md) is the documents'.

* **Their examples are run again in the emulator**, as the others are: `capture.js --grid` gives it a `/grid` with one host, whose files are
  in `manual/samples/grid/host`, and `check.js` has a kind of block for what `textsurf` prints, `session-shown`.
* **Writing them found two faults**, repaired with a test, `textsurf-first`: on a page with a link, printed first, the code's first use
  of an element was lost; and `set-look` took away a look's other properties.
* **What the Hydra's programs leave out of [IDML](../idml.md)**: `:return` never comes, for a page gone back to is begun again;
  `surf`'s `double` edge is one bright line; no heading's letters are bigger; a page may have 4 `~looks`.
* **It has been tried on a real board**, the user's 1.8D with a Vera X card, at 115200 baud (26 December 2026), and it worked:
  `textsurf` and `surf` on the tour's pages (`reborn/sdk/idml`), a page from a host on the PC, and a sealed conversation
  ([SEAL.md](SEAL.md)).  No 2.0A board has been made to try it on.

---

### **To decide**

1. **Pictures' format**: decided, the Commander X16's BMX (24 December 2026; step 7).
2. **`/grid` or another name**, and whether it's there from boot, as `/pc` is.  Built as proposed: `/grid`, from boot.
3. **Where the visited links and the reader's own looks are kept.**  Proposed: `/sram/grid`, with `looks.idml` an ordinary
   document of `look`s and `palette`s.
4. **What the PC's window library is built on**: decided, SDL 3 (24 December 2026; step 8).
