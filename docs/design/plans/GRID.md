## **The grid's browsers: textsurf and surf**

*A plan* (December 2026); its steps 1 and 2 are built, in danlang's branch `feature/looks`.  The grid is documents linked at SURFs (`grid!host/path`) and carried by
9P.  Its prototype is in danlang on the PC, with a text browser.  This is how it becomes two programs, on the Hydra and on
the PC both:

* **`textsurf`** shows pages on a terminal: the Hydra's serial port, its Vera X screen, or the PC's console.
* **`surf`** shows them drawn, with a mouse: on the Vera X, and in a window on the PC.

The pages' language, and how they're shown, is [IDML](../idml.md)'s specification.

---

### **The parts**

What a page is and does must be the same in all four, so all but the drawing is shared:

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

---

### **textsurf**

A top row with the page's title and SURF, the page, and a bottom row for messages and what's typed.  The top row is the
program's: no page can draw there.

| Key | Does |
| :-- | :-- |
| Up, Down, Page Up, Page Down, Home, End | Moves through the page |
| Tab, Shift-Tab | Chooses the next thing to act on, or the last |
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
| `:stopped` | A page's code was stopped, for its time or its memory | `{page code}` | It's said to the reader |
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

1. **A way to the grid.**  The Hydra serves 9P (`exportfs`) but isn't a client.  The PC tool would fetch for it, as a tree
   beside `/pc`:

   ```
   /grid/cern.ch/hello.idml              grid!cern.ch/hello.idml
   /grid/cern.ch!4800/hello.idml         grid!cern.ch:4800/hello.idml
   ```

   The verbs are what files have already: read, create, write, remove, and for `submit` a write and then a read of the
   same open file.  `hydrapc.js` has a 9P client's parts beside it (`hydra9p.js`).  A Hydra with a network of its own would
   mount its own client at `/grid`, and the browsers wouldn't know.

2. **An `open` that doesn't hold everything up.**  A page from far away can take seconds.  [EVENTS.md](EVENTS.md)'s step 3
   (`:ready`) is for the reads; whether `/grid` can open at once and be ready later is this plan's to settle.

3. **Pages' code** needs `await` and closed scopes: EVENTS.md's steps 6 and 7.  `talk` pages need nothing on the Hydra, as
   their code is the server's.

4. **Room.**  hylang's heap is 128K, and a document's list is several times its text.  The five shared libraries are about
   1,100 lines in danlang.  **Neither their size nor their speed in hylang has been measured**, and step 3 below starts with
   that.  If it's too slow, `idml`'s reader and `layout` are the parts to write in assembler, as a ROM module.

---

### **The steps**

Each with its tests first, seen to fail.  danlang's are in its own repository.

| Step | What | Tests |
| :-- | :-- | :-- |
| 1 | danlang: the new elements in `idml`, then `looks` and `layout`; the page's new events, and `signal` | Every rule in the specification's part 3, a check each; the first looks, read from the document itself; every event in its list, with what's done without and with `T` |
| 2 | danlang: `textsurf`, from `surf.dl`, with colours, keys and the reader's own code (`:surfer`) | The demo site's pages as text and as ANSI; the hostile pages again (`hostile.dl`), with looks among them |
| 3 | The Hydra: the five libraries measured in hylang, with one page of 2K and one of 20K | Times and heap, written down here; then what's to be done about them |
| 4 | The Hydra: `/grid` in the PC tool and the emulator | `grid`: each verb; a host that isn't there; one that never answers, while the console goes on |
| 5 | The Hydra: `textsurf`, without pages' code | Typed keys, a link followed, a form submitted, back; both consoles |
| 6 | Pages' code on the Hydra (after EVENTS.md's 6 and 7) | The demo site's clock and notes; a page that never ends, stopped |
| 7 | The Hydra: `surf` | The screen as the emulator has it: text, a picture, the mouse on a link |
| 8 | The PC: the window library, then `surf` | The same pages, drawn to a picture and compared |
| 9 | The books | |

**Step 1 as built**: `looks.dl`, `layout.dl` and the events in `page.dl`, with 211 checks of their own.  On the PC a page of
2K is read in 0.05 s and laid out in 0.05, and one of 19K in 0.2 and 0.3: in proportion to its length.  Two things changed for
pages there were: an input in a paragraph is in its line, no longer under it; and only an input's `name` is an id.

**Step 2 as built**: `ansi.dl` and `textsurf.dl`, with 84 checks.  A page's own words in the last row start *The page says:*, so
that they can't pass for the browser's.  A key typed while a page is on its way waits for it, but Esc, which gives the page
up.  A link to a part of the page it's on moves there and fetches nothing.  Edges are in `+ - | =`, not yet the terminal's line
drawing; the links visited are forgotten at the end.  A page is UTF-8, shown in Latin-1's letters: others have something like
them (a dash, a quote) or a `?`.

`surf` is built on the Hydra before the PC because the Vera X is the tighter of the two: what fits there can be made
bigger, but not the other way round.

---

### **To decide**

1. **Pictures' format** (IDML's open question): needed by step 7, and by nothing before it.
2. **`/grid` or another name**, and whether it's there from boot, as `/pc` is.
3. **Where the visited links and the reader's own looks are kept.**  Proposed: `/sram/grid`, with `looks.idml` an ordinary
   document of `look`s and `palette`s.
4. **What the PC's window library is built on.**  It's danlang's first part that isn't the same on every system.
