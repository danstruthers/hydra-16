## **IDML: the interlinked document markup language**

*A specification* (December 2026), built in danlang's prototype of the grid: `lib/idml.dl`, `looks.dl`, `page.dl`,
`layout.dl` and `ansi.dl`.  What's marked **new** came with the [looks](#3-looks), IDML's own way to say how a page is shown, and is in
danlang's branch `feature/looks`, and so is a page [on a terminal](#5-on-a-terminal), which `textsurf` shows, and one on a graphical
screen with its pictures, which `surf` shows.  Both programs are on the Hydra too: [the grid](../10-grid.md) is how to use them, and
[GRID.md](plans/GRID.md) how they were built, and what the Hydra's leave out.

IDML is text with elements in it.  A plain text file is a document already, and everything else is one form:
`~name(attribute: value){content}`.

```
~idml{
  ~metadata{
    ~title{The kettle}
    ~look(name: warning, like: quote, ink: alarm, edge: bar)
  }
  ~document{
    ~h1{The kettle}
    It boils in ~b{three minutes}, and ~link(surf: tea.idml){makes tea}.

    ~warning{Don't open the lid while it does.}
  }
}
```

---

## 1. The text

### Elements

```
element    = "~" name [ "(" attributes ")" ] [ "{" content "}" ]       one of the two parts at least
name       = a letter, then letters, digits and "-"
attributes = attribute { "," attribute }                               or nothing
attribute  = name [ ( ":" | "=" ) value ]
value      = '"' text '"'  |  text with no "," or ")"
```

* **Names** are in either case: `~H1` is `~h1`.  So are attributes' names, but not their values.
* **Nothing comes between the parts.**  `~b (x)` is text, for its `~b` has no bracket after it; so are `~/bin`, `~5 km` and
  `~user`.  A `~` that starts no element is a `~`.
* **A value** loses the spaces round it.  In quotes it's kept as it is, and may hold a comma or a bracket; `\"` and `\\`
  are the quote and the backslash.  An attribute with no value has the empty one.  Given twice, the first counts.
* **`~~`, `~{` and `~}`** are the characters.  Braces that balance need nothing: `if (x) { y(); }` is itself.
* **`~code{...}`** holds hylang, left as it is up to its own closing brace: a brace in a string, a character (`\}`) or a
  comment doesn't count.

### Paragraphs

Some elements **hold blocks**: `idml`, `metadata`, `document`, `list`, `steps`, `quote`, `form`, `table` and `row`.  Loose
text in one of these, or in no element at all, is made paragraphs (`p`): a blank line ends one, and so does an element
that's a block.  In any other element, text is left as it is.

### Errors

An element with no end, or an attribute whose name isn't one, is an error that says its line
(`line 2: ~p{ isn't closed`), and the document isn't shown.  Nothing else is an error: a name or an attribute that isn't
known is no reason to refuse a page.

### Read

A document is read as a list of strings and elements, an element as `{:name {{:attribute "value"} ...} content...}`.
**What's read never depends on a look**, so a page's code sees the same document whatever its reader's looks are, and a
page can be read before the looks it asks for have come.

A document is UTF-8, with lines ended by LF or CR LF.  A program shows `?` for a character it hasn't got, and never sends
a control character of a document's to a terminal.

---

## 2. The elements

*Block* elements stand on their own; *inline* ones are part of the text round them.

### The document

| Element | Is |
| :-- | :-- |
| `idml` | The whole of it.  It can be left out, and so can `document` |
| `metadata` | What's about the document, and isn't shown |
| `title` | Its title, in `metadata` |
| `code` | In `metadata`, the page's code: hylang, run as the page opens.  Anywhere else, code to be shown |
| `palette`, `look`, `looks` | **New**, in `metadata`: [part 3](#3-looks) |
| `document` | What's shown |

### Blocks

| Element | Is |
| :-- | :-- |
| `h1` ... `h6` | Headings |
| `p` | A paragraph |
| `pre` | Text whose lines and spaces are kept |
| `quote` | Somebody else's words |
| `hr` | A line across |
| `list`, `item` | A list, and a thing in it |
| `steps` | **New**: a list whose items are numbered |
| `table`, `row`, `head`, `cell` | **New**: a table is rows, and a row is `cell`s, or `head`s for what names a column or a row |
| `form` | Inputs sent together: `surf` (where to; the page's own), `method` (the verb; `submit`) |

### Inline

| Element | Is |
| :-- | :-- |
| `b`, `i`, `u` | Bold, italic, underlined |
| `dim`, `rev`, `blink`, `hide`, `s` | **New**: faint, reversed, blinking, hidden, struck out |
| `span` | Text with a name for the page's code: `~span(id: total){0}` |
| `br` | **New**: a new line |
| `link` | `surf`: where it goes |
| `img` | `surf`: a picture, a BMX file (the Commander X16's: 1, 2, 4 or 8 bits a pixel, not compressed).  Its content is what to show without it |
| `input` | `type`: `text` (if it isn't given), `check`, `button` or `hidden`; `name`; `value`.  Its content is its label.  A button with `action: submit` sends its form |

`input` is a block where it's in a form or a document on its own, and inline in a paragraph.

**Any element may have an `id`**, for the page's code, and for a link to it: `~link(surf: #warnings){...}`.
An `input` with none has its `name` for one.

**Any other name is an element of the page's own.**  With no look it's as `span` is: its content is shown.  So `~warning`
needs no permission, and a program that has never heard of looks still shows the words.

### Events

A page's code asks for an event with `(on source event f)`, and `f` is called with the source and the event's data.  This
is the full list; those not marked new are built.  **What's done without** is what happens if nobody asked: with a handler
it isn't done, unless the handler's value is `T`.

**An element's** (the source is its id, `:main-form`):

| Event | Of | When | Data | What's done without |
| :-- | :-- | :-- | :-- | :-- |
| `:press` | A button; anything whose look has a `when: pressed` | It's pressed | NIL | The look's `pressed` turns on or off.  A button with `action: submit` sends its form |
| `:follow` | A link | It's followed | The SURF, whole | It's gone to |
| `:submit` | A form | It's sent | A hash of its inputs | It's sent to its `surf`, and the answer gone to |
| `:change` | An input | It has a new value, its reader done with it | The value: a string; for a `check`, T or NIL | |
| `:edit` (**new**) | A text input | Each change as it's typed | The text so far | |
| `:choose`, `:leave` (**new**) | A link, an input, or what can be pressed | It becomes the chosen one; it no longer is | NIL | |
| `:over`, `:out` (**new**) | Any element with an id | The mouse comes over it; it goes | NIL | |
| `:loaded`, `:failed` (**new**) | A picture | It has come; it can't be shown | NIL; the error's text | `:failed`: its content is shown |

**The page's** (the source is `:page`):

| Event | When | Data | What's done without |
| :-- | :-- | :-- | :-- |
| `:load` | Its code has been run, and it's about to be shown | NIL | |
| `:unload` (**new**) | It's being left, for whatever reason | The SURF gone to, or NIL | |
| `:return` (**new**) | Its reader has come back to it | NIL | |
| `:resize` (**new**) | The width or the height it's shown in changes | `{columns lines}` | |
| `:scroll` (**new**) | Another part of it is shown | `{first-line lines}` | |
| `:error` (**new**) | A handler had an error it didn't catch | `{text code}` | It's said to the reader, as `alert` does |

**The keys'** (**new**; the source is `:keys`, as in hylang's own events):

| Event | When | Data | What's done without |
| :-- | :-- | :-- | :-- |
| `:press` | A key the program has no use for, with no text input being typed in | The key, as `(key)` gives it | |

**The page's own** (**new**): `(signal source event data)` makes any event happen, to a source and by a name of the page's
choosing: `(signal :game :won 120)`.  It does what a real one would do to handlers, and never what's done without: a page
can't press its own button to send a form its reader didn't.

* **Time** has no events, but functions: `after`, `every`, `nap`.
* **`await` and `await-any` take any of these**, in place of a handler.  An event awaited is still given to its handler, if it
  has one.
* **An event goes to its own source only.**  It isn't passed out to the elements round it.
* **`:scroll`, `:resize`, `:edit` and `:over` are kept only once each**: if more come before the code gets to them, it's given
  the latest.
* **`:unload` can't hold its reader up**: what waits in it (`grid`, `nap`) isn't gone on with while the page is
  away.  It's gone on with if its reader comes back.
* **A page can't count on the mouse's.**  A program with no mouse never has `:over` or `:out`, so they're for a hint and never
  the only way to something.

### Pages' code

The functions a page's code has (`on`, `off`, `value`, `set-value`, `grid`, `await` ...) are in danlang's `reference.md`,
*Pages*.  Besides `signal`, looks add two:

| Name | Is |
| :-- | :-- |
| `(look name property)` | **New**: a look's property, a string; NIL if it has none |
| `(set-look name property value)` | **New**: NIL; the page is shown again.  `(set-look :warning :ink "red")` |

---

## 3. Looks

*All new.*  **A look says how the elements of one name are shown.**  It's an element itself, so there's no second language,
and nothing that picks elements out by where they are or by a class: a thing that should look different has a name of its
own.

```
~look(name: warning, like: quote, text: bold, ink: alarm, edge: bar)
```

### Which look an element has

* **An element has the look of its name**, and there's one for each name.
* **`like: other`** starts it from another's, all of its properties, and the rest of the attributes then change some.
  Its `when`s come too.  Without `like`, it starts from `span`'s, which has none.
* **The last one given counts, whole.**  They're taken in this order: the program's own (its first looks), the documents
  the page asks for by `looks`, the page's own, and last its reader's.  Nothing is merged and nothing outranks anything.
* **`like` means the look as it is at that point**, so `~look(name: h1, like: h1, ink: red)` is the `h1` there was, in red,
  and a loop can't be written.
* **An attribute that isn't a property, or a value that isn't one of its values, is passed over.**

There's no way to give one element a look where it stands (`~span(ink: red){...}` does nothing).  Every appearance has a
name, which its reader, or another page, can then change in one place.

### Properties

**Text:**

| Property | Values |
| :-- | :-- |
| `text` | Any of `bold dim italic underline blink reverse hidden strike`; `plain`, first or alone, ends those from outside |
| `ink` | The characters' [colour](#colours) |
| `paper` | The colour behind them |

**Blocks:**

| Property | Values |
| :-- | :-- |
| `kind` | `block`, `inline`, or `none`: not shown at all |
| `space` | Room outside it: `LINES` above and below, or `LINES COLUMNS`, the second at its left and right.  20 at the most, here and in `pad` |
| `pad` | Room inside it, in its own paper: the same |
| `edge` | `none`, `line` (all round), `double`, or `bar` (down its left), then a colour if it has one: `edge: bar alarm` |
| `rule` | A character, repeated under its last line for as far as that goes: `rule: =` |
| `width` | Columns (`40`), or a share of the room there is (`1/2`) |
| `align` | `left`, `centre` or `right` |
| `lines` | `wrap`, or `kept`: as they are in the document |
| `marks` | What's before each block in it: `none`, `number`, or characters (`marks: "* "`).  A block's other lines are set in as far |

**What's in it:**

| Property | Values |
| :-- | :-- |
| `flow` | `down`: one under another.  `across`: side by side.  `grid`: side by side in rows of `columns`.  `table`: its content's content in columns, each as wide as it needs |
| `share` | For `across` and `grid`: how the width is shared, a number for each: `2 1` |
| `columns` | For `grid`: how many |
| `gap` | Columns between those side by side |

* **Lengths are lines and columns**, whole numbers, everywhere.  A program that draws makes them its font's height and width.
  There are no fonts and no sizes: a program that can draw `h1` bigger may do so, but a page can't ask.
* **Between two blocks** is the larger of their `space`s, not both.
* **Room at the start and the end of what holds a block isn't kept**: a `space` is between blocks.
* **A list in a list has no lines of room**, whatever its `space` says: a block with `marks`, anywhere in another that has
  them.  So an item's own list goes on from the line above it.  Its columns are kept, and so is the room of anything else in
  an item: a paragraph's, a table's.
* **A block with fewer than 2 columns left to it** goes without its edge, its pad and its room at the sides.
* **`flow: down` is what happens to `across` and `grid`** when a block in them would have fewer than 16 columns.

### What's passed inwards

* **`text` adds up**: in `~b{one ~u{two}}`, *two* is bold and underlined.  `plain` ends that.
* **`ink`** is the nearest one given, going outwards.
* **`paper`** isn't passed inwards: an element without one shows what's behind it.
* **`align`** goes to the text in the element, and to the paragraphs directly in it.
* **Nothing else is**: an edge or a width is its own element's.

A block whose name the reader of the document didn't know as one (a page's own `warning`) is in a paragraph there.  As it's
shown, the paragraph ends before it and goes on after it, and its own text is made paragraphs as a `quote`'s is.

### Colours

A colour is one of these:

* **An ANSI name**: `black red green yellow blue magenta cyan white`, each also with `bright-` before it
  (`bright-red`), and `default`, the reader's own.
* **A number**, 0 to 255: the terminals' 256.  0 to 15 are those above.
* **`#rrggbb`**.
* **A name from a palette.**

```
~palette(accent: bright-cyan, leaf: "#2e8b57")
```

`palette` names colours by what they're for.  Every program starts with these six, and a page may change them or add its
own; the ANSI names can't be changed.

| Name | Is for | To start with |
| :-- | :-- | :-- |
| `ink`, `paper` | The page | `default`, `default` |
| `link` | What can be followed | `bright-cyan` |
| `accent` | Headings, and what stands out | `bright-yellow` |
| `quiet` | What needn't be noticed | `bright-black` |
| `alarm` | What must be | `bright-red` |

The palettes are taken in the looks' order, and a colour's name is looked up as it's shown.  So a reader who changes
`alarm` changes it in every page that used the name.

**A colour the screen hasn't got** is shown as the nearest it has.  A look with a `paper` should have an `ink` too, since its
reader's own ink might not be seen on it.

### When

A look with `when` changes some properties of the look of its name, for as long as something's so:

| `when` | Is so |
| :-- | :-- |
| `narrow` | The page has fewer than 60 columns |
| `plain` | The screen has no colours |
| `visited` | For a link: its reader has been there |
| `chosen` | The element is the one the reader's keys act on |
| `pressed` | It has been pressed, till it's pressed again |

```
~look(name: columns, flow: across, share: 2 1, gap: 2)
~look(name: columns, when: narrow, flow: down)
~look(name: spoiler, text: hidden)
~look(name: spoiler, when: pressed, text: plain)
```

* If several are so, they're laid on in the table's order.
* A `when` look has no `like`.  Giving the name a new look ends the `when`s it had.
* **An element whose look has a `when: pressed` can be chosen and pressed**, as a button can, and has the event `:press`.  With a
  mouse, a block with an edge or a paper is pressed anywhere in it.
* A page's code can see that something was pressed, but not that a link was visited: `look` gives the plain property.

### Looks from another document

```
~looks(surf: house.idml)
```

The `look`s and `palette`s in that document's `metadata` are taken, and nothing else in it is; its own `looks` aren't
followed, and its code isn't run.  It's from the page's own host only (another would learn who reads the page), and a page
may ask for 8.  The page is shown without waiting for them, and shown again when they come.  One that doesn't come is
passed over.

---

## 4. The first looks

A program starts with these.  `b` and `h1` are looks like any other, so a page or a reader can change them.

```
~look(name: idml, kind: block)
~look(name: document, kind: block)
~look(name: p, kind: block, space: 1)
~look(name: h1, kind: block, space: 1, text: bold, ink: accent, rule: =)
~look(name: h2, kind: block, space: 1, text: bold, ink: accent, rule: -)
~look(name: h3, kind: block, space: 1, text: bold, ink: accent)
~look(name: h4, kind: block, space: 1, text: bold)
~look(name: h5, kind: block, space: 1, text: underline)
~look(name: h6, kind: block, space: 1, text: dim)
~look(name: pre, kind: block, space: 1, lines: kept)
~look(name: code, like: pre)
~look(name: quote, kind: block, space: 1, edge: bar quiet)
~look(name: list, kind: block, space: 1, marks: "* ")
~look(name: steps, like: list, marks: number)
~look(name: item, kind: block)
~look(name: form, kind: block, space: 1)
~look(name: table, kind: block, space: 1, flow: table, gap: 2)
~look(name: row, kind: block)
~look(name: cell, kind: block)
~look(name: head, like: cell, text: bold)
~look(name: metadata, kind: none)
~look(name: title, like: metadata)
~look(name: palette, like: metadata)
~look(name: look, like: metadata)
~look(name: looks, like: metadata)

~look(name: b, text: bold)
~look(name: dim, text: dim)
~look(name: i, text: italic)
~look(name: u, text: underline)
~look(name: blink, text: blink)
~look(name: rev, text: reverse)
~look(name: hide, text: hidden)
~look(name: s, text: strike)

~look(name: link, text: underline, ink: link)
~look(name: link, when: visited, ink: quiet)
~look(name: link, when: chosen, text: reverse)
~look(name: input, when: chosen, text: reverse)
```

`hr`, `br`, `img` and `input` are drawn by the program; `ink`, `paper`, `text` and `space` are what a look can change of
them.

---

## 5. On a terminal

### The text's attributes

These are ANSI's, and there are no others:

| `text` | Element | SGR | The serial console | The Vera X's screen | Where it can't be shown |
| :-- | :-- | :-- | :-- | :-- | :-- |
| `bold` | `b` | 1 | Yes | Yes | As it is |
| `dim` | `dim` | 2 | Yes | No | In `quiet`'s colour |
| `italic` | `i` | 3 | No | No | Underlined; or, where that can't be, in `accent`'s colour |
| `underline` | `u` | 4 | Yes | Letters of the font | In `accent`'s colour (a link: always, in `link`'s) |
| `blink` | `blink` | 5 | Yes | Letters of the font | Reversed |
| `reverse` | `rev` | 7 | Yes | Yes | |
| `hidden` | `hide` | 8 | Yes | No | Spaces: always, see below |
| `strike` | `s` | 9 | Yes, and as `dim` is | Letters of the font | As `dim` is |

*Yes* under the serial console is that the Hydra's console keeps it and sends it on; the terminal at the other end has to
show it.  Not every one can strike text out, so that's faint as well.  The Vera X's screen has 16 colours for a character and
16 behind it, and nothing else, so its driver takes bold, reverse and the colours and drops the others
([The Vera X's drivers](../04-drivers/video.md)).  `surf` and `textsurf` have blinking, struck-out and underlined letters there
all the same: they draw them in the font, in the characters no Latin text uses (`$80-$9F`), the blinking ones blank every other half
second.  So they keep their colours, and the page isn't drawn again.  31 different ones fit on the screen at once (a struck-out
`a` and a blinking `a` are two); the rest of the page after those has the last column's, as does all of a second browser's in
another window.  A link has none, as its colour shows what it is.

* **Hidden text is written as spaces**, never as SGR 8: some terminals show it, and most copy it.  It's in the document all
  the same, so it's for a riddle's answer and never for a secret.
* **A stand-in isn't used over a colour the look gives**: an underlined red word stays red.
* **Each run of characters starts from SGR 0**, so nothing from one runs on into the next.

### Colours

SGR 30-37 and 90-97 for `ink`, 40-47 and 100-107 for `paper`, 39 and 49 for `default`; 38 and 48 (`;5;n` and `;2;r;g;b`)
where the terminal has them.  The Hydra's console takes those too, as the nearest of its 16.

### Edges

`line` and `double` are drawn in the terminal's line drawing characters, or `+`, `-` and `|` without them (`=` for a
double's lines across).  `bar` is a `|` and a space.  An edge takes a column or a line at each side it's on.

---

## 6. What a program must do

1. Show the words of every element it doesn't know, and of every look it can't do.
2. Let nothing of a page's reach the terminal but characters: no control characters, and the escape sequences its own.
3. Keep something of the screen that no page can draw on, with the page's SURF in it, so that a page can't pass for
   another or for the program.
4. Let its reader have the last word: palette, looks, and none at all (the page in the first looks alone).
5. Fetch only what's on the page's own host without being asked: looks, pictures, and what its code asks for.

---

## 7. Left out, and still open

**Left out on purpose**: fonts and sizes; anything placed at a point, or over something else; animation; looks that depend
on where an element is; and a look for one element.

**Open:**

* **Table cells over several columns.**  Nothing so far.
* **A document's language and direction.**  `~idml(lang: en)` is read, and nothing's done with it.
