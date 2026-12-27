# Chapter 6. The Grid's Pages: IDML

A page of the grid is a text file in IDML, the interlinked document markup language. `textsurf` and `surf` (Chapter 2
of this book) show it. This chapter has an entry for each of IDML's elements, for each property of a look, for each
event and function of a page's code, and for each event of the reader's own code, `surfer.hl`. They come in that order,
in five groups, and by the alphabet in each.

**Elements.** A page is text with elements in it, each written `~name(attribute: value, ...){content}`. The
parentheses can be left out, and so can the braces, but not both. Nothing may come between the parts: `~b (x)` is only
text. A name is a letter and then letters, digits and `-`, and capitals and small letters are the same in it. Content
is text and more elements.

**Attributes.** A value without quotes ends at a comma or a `)`, and loses the spaces round it. One in quotes is kept
as it is; in it, `\"` is a quote and `\\` a backslash. An attribute without a value has an empty one. `=` may be
written for the `:`. If the same one is given twice, the first counts. Every element can have an `id`, a name for
links and for the page's code to use.

**Characters.** `~~`, `~{` and `~}` are the characters `~`, `{` and `}`. A `~` that starts no element needs no
second one, and nor do braces that come in pairs. A page is UTF-8. A character the Hydra hasn't got is shown as `?`.

**Blocks and inline elements.** A block element starts on a line of its own; an inline one is part of the text round
it. In an element that holds blocks (`document`, `list`, `steps`, `quote`, `form`, `table`, `row`), loose text is made
into paragraphs, which end at an empty line. In a paragraph, spaces and line ends are all one space.

**A name IDML doesn't have** is no error. Its content is shown as if the name weren't there, until a look for that
name says otherwise. That is how a page makes elements of its own.

**Mistakes.** Only three things are wrong in a page: an element that isn't closed, an attribute whose name isn't one,
and elements more than 200 deep, one in another. The page is then shown as the text it was sent as, and the message says
which line:

<!-- session-script
cd /ram
echo '~p{One ~b{two}' >bad.idml
textsurf /ram/bad.idml - /dev/null
-->

```session
/> cd /ram
/ram> echo '~p{One ~b{two}' >bad.idml
/ram> textsurf /ram/bad.idml - /dev/null
* file!/ram/bad.idml: line 1: ~p{ isn't closed

file!/ram/bad.idml

~p{One ~b{two}


```

**SURFs.** A page's address is its SURF. `grid!host/path` is a page on another computer, and `grid!host:port/path` one
at a port of its own (4743 if none is given). `file!/path` is one of the Hydra's own files. A SURF in a page can be
short: `two.idml` is beside the page itself, `../two.idml` in the directory above, `/two.idml` at the top of the same
host, and `#part` is the element with that `id`. A page that came from the grid can't use `file!`.

**The examples** show pages the way `textsurf` prints them with `-` in place of the screen: with no colours, and a
number in brackets after everything that can be chosen.

## The elements

## b, i, u, dim, rev, blink, hide, s

Inline elements: text of another style.

#### Syntax

```text
~b{text}   ~i{text}   ~u{text}   ~dim{text}
~rev{text} ~blink{text} ~hide{text} ~s{text}
```

#### Description

Each has a look that sets one of the text's styles, and they add up: in `~b{one ~u{two}}`, *two* is bold and
underlined. A screen that can't show a style shows something else in its place:

| Element | Style | On the serial console | On the Vera X's screen |
|---|---|---|---|
| `b` | bold | bold | a brighter colour |
| `i` | italic | underlined | the colour `accent` |
| `u` | underlined | underlined | underlined |
| `dim` | faint | faint | the colour `quiet` |
| `rev` | reversed | reversed | reversed |
| `blink` | blinking | blinking | blinking |
| `hide` | hidden | spaces | spaces |
| `s` | struck out | faint and struck out | struck out |

What the terminal really shows for bold, faint, blinking and struck-out text is up to the terminal.

On the Vera X's screen, `surf` and `textsurf` make the underlined, blinking and struck-out letters themselves. There is room
for 31 different ones on the screen at once. After those, the rest of the page's underlined text is in the colour
`accent`, its blinking text is reversed, and its struck-out text is in the colour `quiet`. If two of these programs are
running in different windows, the second one's pages have only the colours.

#### Notes

Hidden text is written as spaces of the same length, but it is in the page all the same, and `t` in `textsurf` shows
it. It's for a riddle's answer, not for a secret.

#### See also

`text` in this chapter's looks; `span`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~b{Q}: What has keys, but no locks? ~b{A}: ~hide{A piano}.' >q.idml
% textsurf /ram/q.idml - /dev/null

file!/ram/q.idml

Q: What has keys, but no locks? A:        .

```

## br

An inline element: a new line.

#### Syntax

```text
~br{}
```

#### Description

The text after it starts on the next line, in the same paragraph.

#### See also

`p`, `pre`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo 'Roses are red,~br{}Violets are blue.' >r.idml
% textsurf /ram/r.idml - /dev/null

file!/ram/r.idml

Roses are red,
Violets are blue.

```

## code

In `metadata`: the page's program. Anywhere else, a block of code to be shown.

#### Syntax

```text
~code{hylang}
```

#### Description

In `metadata`, the content is hylang, which is run once the page is on the screen. What it can do is the third part
of this chapter. A page can have several, which are run in turn, as one program.

In the document, the content is shown as `pre` shows it.

Either way the content is left as it is, up to its own closing brace: a brace inside a string, in a character
(`\}`) or in a comment doesn't count.

#### Errors

A mistake in the code is said in the bottom row, as `The page says:` and hylang's message. The page stays.

#### Notes

A page can have 8, of 8,174 characters each. The code has 10 seconds for each run and 40K of memory; past either, it is
stopped for good, and the bottom row says why: `Out of time: more than 10000 ms. The page's code has been stopped`, or
`Out of memory: more than 40 KB. The page's code has been stopped`.

hylang starts in a task of its own for the first page that has code, so that page's program begins some seconds after
the page is shown: 8 or so in `textsurf` and 15 in `surf`, and about twice that on a 1.8D board. Later pages' begin in a
second or two.

#### See also

`on`; `pre`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~code{(set-value :sum (+ 2 3))}}2 and 3 make ~span(id: sum){?}.' >c.idml
% textsurf /ram/c.idml - /dev/null

file!/ram/c.idml

2 and 3 make 5.

% echo '~code{(set-value :sum (+ 2 3))}' >d.idml
% textsurf /ram/d.idml - /dev/null

file!/ram/d.idml

(set-value :sum (+ 2 3))

```

## document

A block element: what is shown.

#### Syntax

```text
~document{content}
```

#### Description

It holds the page's blocks, and comes after `metadata`. It can be left out: whatever isn't in `metadata` is shown.

#### See also

`idml`, `metadata`.

## form

A block element: inputs that are sent together.

#### Syntax

```text
~form(surf: where, method: submit){content}
```

#### Attributes

`surf`
: Where the answers go. The page's own SURF if it is left out.

`method`
: Only `submit`, which it is if it's left out.

#### Description

A form is sent when its button with `action: submit` is pressed, or by <kbd>RETURN</kbd> in the last of its text
inputs. Its text inputs go, the hidden ones too, and each `check` that is ticked, as one hash in hylang's own notation:
`(hash {:who "Ann"} {:big T})`. A button isn't sent, nor a `check` that isn't ticked, nor an input with neither a name
nor an `id`. The file at `surf` is opened for reading and writing, the hash is written, and what is then read is the
next page. So the file must be one that answers. Such a file's length is 0, and one that has a length, as an ordinary
file has, isn't written to.

If the page's code has a handler for the form's `:submit`, that runs in place of the sending.

#### Errors

| Message | Cause |
|---|---|
| `It isn't in a form` | A button with `action: submit` outside one |
| `A form's method can only be submit` | Another `method` |
| *surf*`: an ordinary file can't answer a form` | The file at `surf`, or the page itself if there's no `surf`, has a length |
| `This is a form's answer: b, and send it again` | `r` on the answer: it can't be fetched without sending the form again |

#### Notes

`b` goes from an answer to the form's page, empty again.

#### See also

`input`; the event `:submit`.

#### Example

The page `hello.idml`, on a host:

```text
~form(surf: greeting){
  ~input(name: name){Your name}
  ~input(type: button, action: submit){Send}
}
```

<!-- session-shown --grid
rc
---
textsurf localhost/hello.idml - /dev/null
-->

```text
% textsurf localhost/hello.idml - /dev/null

grid!localhost/hello.idml

Your name: [][1]
<Send>[2]
```

## h1, h2, h3, h4, h5, h6

Block elements: headings, from the largest to the smallest.

#### Syntax

```text
~h1{text}
```

#### Description

`h1` and `h2` are bold, in the colour `accent`, and underlined by a row of `=` or `-`. `h3` is bold in that colour,
`h4` bold, `h5` underlined and `h6` faint. No heading's letters are bigger than the text's, in `surf` either.

#### See also

`title`; the property `rule`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~h1{Snakes}~h2{Big ones}The anaconda.~h3{Small ones}The grass snake.' >h.idml
% textsurf /ram/h.idml - /dev/null

file!/ram/h.idml

Snakes
======

Big ones
--------

The anaconda.

Small ones

The grass snake.

```

## hr

A block element: a line across the page.

#### Syntax

```text
~hr{}
```

#### Description

A row of `-`, as wide as what it is in. A look for `hr` can change its `ink`, `paper`, `text` and `space`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~quote{Before~hr{}After}' >l.idml
% textsurf /ram/l.idml - /dev/null

file!/ram/l.idml

| Before
|
| --------------------------------------------------------------------------
|
| After

```

## idml

A block element: the whole page.

#### Syntax

```text
~idml{~metadata{...} ~document{...}}
```

#### Description

It holds `metadata` and `document`. It can be left out: a file of plain words is a page already.

#### See also

`document`, `metadata`.

## img

An inline element: a picture.

#### Syntax

```text
~img(surf: picture){text}
```

#### Arguments

*picture*
: The SURF of a BMX file, the Commander X16's kind of picture: 1, 2, 4 or 8 bits for each dot, not compressed, at most
  640 by 480 dots for 1 and 2 bits, and 320 by 240 for 4 and 8.

*text*
: What is shown when the picture isn't.

#### Description

`textsurf` always shows the text. `surf` shows the picture on the page if it can: with 80 columns, pictures of 1 and 2
bits (2 or 4 colours); with 40, all that are at most 320 dots wide. If it can't, the text is shown, and choosing that
shows the picture alone on the screen until a key is pressed. So is a picture on another host than the page's, which
isn't asked for until it's chosen.

All the pictures on a page share the screen's colours. With 80 columns those are black and three more; with 40 they are
240. A colour there's no room for becomes the nearest there is.

#### Errors

The text of the event `:failed` is one of these: `it isn't a BMX picture`, `it isn't a BMX picture of version 1`, `its
header is wrong`, `it's bigger than the screen`, `it's compressed`, `it's cut short`, `there's no room for it`, `it's
on another host`, `it isn't a SURF`, `the page has too many pictures`, `stopped` (<kbd>CTRL</kbd>-<kbd>C</kbd>), or the
system's own message for a file that can't be read.

#### Notes

A page can have 32 pictures. They come after the page itself, one at a time, and at 115,200 baud one of 320 by 240 in
256 colours takes a 2.0A board about 16 seconds in the emulator. `node hydra-os/sim/tools/png2bmx.js` on the PC makes a
BMX file from a PNG (Appendix H).

#### See also

The events `:loaded` and `:failed`; `surf` in Chapter 2 of this book.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo 'Our flag: ~img(surf: flag.bmx){red, gold and blue}' >f.idml
% textsurf /ram/f.idml - /dev/null

file!/ram/f.idml

Our flag: red, gold and blue

```

## input

An element: something to type in, tick or press.

#### Syntax

```text
~input(type: text, name: name, value: text){label}
~input(type: check, name: name, value: T){label}
~input(type: button, action: submit){label}
~input(type: hidden, name: name, value: text){}
```

#### Attributes

`type`
: `text` if it is left out.

`name`
: Its name in what a form sends, and its `id` if it has no other. An input that has an `id` too is sent by that, not by
  its name.

`value`
: What is in it at the start. A `check` with any value but an empty one or `NIL` starts ticked.

`action`
: For a button: `submit` sends the form it is in. Without it, the button does only what the page's code has it do.

#### Description

A `text` input is shown as its label and the text in brackets, a `check` as its label and `[x]` or `[ ]`, and a
`button` as its label between `<` and `>`. A `hidden` one isn't shown.

It is a block of its own in a form or in the document, and part of the line in a paragraph.

#### Errors

`No more inputs can be typed in`: a page can have 64 inputs with something typed in them.

#### Notes

What is typed is at most 124 characters, and only ASCII can be typed. It's gone when the page is left. A *value* that
the page gives can be longer. It is sent whole, but it can't be typed in: `It's too long to be typed in here (124
characters at most)`.

#### See also

`form`; the events `:change`, `:edit` and `:press`; `value`, `set-value`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~input(name: who, value: Ann){Name}~input(type: check, name: ok){Ready}' >i.idml
% echo '~input(type: button, id: go){Go}~input(type: hidden, name: h, value: 1){}' >>i.idml
% textsurf /ram/i.idml - /dev/null

file!/ram/i.idml

Name: [Ann][1]
Ready: [ ][2]
<Go>[3]

```

## link

An inline element: a way to another page.

#### Syntax

```text
~link(surf: where){text}
```

#### Arguments

*where*
: A SURF, whole or short. `#part` goes to the element of this page with that `id`, and `page.idml#part` to that place in
  another.

#### Description

It is shown underlined, in the colour `link`, or in `quiet` once it has been followed. Following it shows the other
page, if that is IDML; a directory's `index.idml`, or a list of what's in the directory if it has none; or a file of
text, such as `.txt`, `.md`, `.hl` or `.bas`. `surf` shows a `.bmx` file too.

#### Errors

| Message | Cause |
|---|---|
| *surf*`: not found` | No such page, on a host that answered |
| *surf*`: no such device` | No such host, or it refused |
| *surf*`: i/o error` | The host stopped answering, or there is no PC tool |
| *surf*`: it isn't a text, and can't be shown` | Another kind of file |
| *surf*`: it isn't a SURF: grid!host/path` | |
| *surf*`: it's too long` | A whole SURF, `grid!` and all, has 117 characters at most |
| *surf*`: a page of the grid's can't have the Hydra's own files` | A `file!` SURF in a page from the grid |

#### See also

The event `:follow`; `go`.

#### Example

<!-- session-script
cd /ram
echo '~p{See ~link(surf: two.idml){page two}.}' >one.idml
echo '~h1{Two}~link(surf: one.idml){Back}' >two.idml
echo 1 >cmds
textsurf /ram/one.idml - cmds
-->

```session
/> cd /ram
/ram> echo '~p{See ~link(surf: two.idml){page two}.}' >one.idml
/ram> echo '~h1{Two}~link(surf: one.idml){Back}' >two.idml
/ram> echo 1 >cmds
/ram> textsurf /ram/one.idml - cmds

file!/ram/one.idml

See page two[1].


> 1

file!/ram/two.idml  (b: back)

Two
===

Back[1]

```

## list, item

Block elements: a list, and a thing in it.

#### Syntax

```text
~list{~item{content} ...}
```

#### Description

Each `item` is shown after a `* `, and its other lines start under its first word. An item can hold a list of its
own, which goes on from the line above it, with no empty line between.

#### See also

`steps`; the property `marks`.

#### Example

<!-- session-script
cd /ram
echo '~list{~item{Fruit~list{~item{apples}~item{pears}}}~item{Bread}}' >l.idml
textsurf /ram/l.idml - /dev/null
-->

```session
/> cd /ram
/ram> echo '~list{~item{Fruit~list{~item{apples}~item{pears}}}~item{Bread}}' >l.idml
/ram> textsurf /ram/l.idml - /dev/null

file!/ram/l.idml

* Fruit
  * apples
  * pears
* Bread

```

## look

In `metadata`: how the elements of one name are shown.

#### Syntax

```text
~look(name: element, like: other, property: value, ...)
~look(name: element, when: state, property: value, ...)
```

#### Attributes

`name`
: The elements it is for: one of IDML's, or a name of the page's own.

`like`
: Start with all of another element's look, as it is at that point. Without it, a look starts with nothing: an inline
  element in the style of the text round it.

`when`
: These properties count only while something is so: `narrow` (the page has fewer than 60 columns), `plain` (the screen
  has no colours), `visited` (a link that has been followed), `chosen` (the element the keys act on) or `pressed` (it
  has been pressed, until it is pressed again).

*property*
: The next part of this chapter has them all.

#### Description

A second look for a name takes the whole place of the first, `when`s and all. One with a `when` is added to the look
there is. If several are so at once, they are laid on in the order above.

The looks are taken in this order: the program's own, those of the documents the page names with `looks`, the page's,
and last the reader's (`/sram/grid/looks.idml`). So the reader has the last word.

An element whose look has a `when: pressed` can be chosen and pressed, as a button can.

#### Notes

An attribute that isn't a property, or a value a property can't have, is passed over without a message. If a look seems
to do nothing, check its spelling. An element can't be given a property where it stands: every look has a name.

A page's looks together have 8K of memory. Those there's no room for are passed over.

#### See also

`palette`, `looks`; `set-look`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~look(name: note, like: quote, edge: line, pad: 0 1)}' >n.idml
% echo '~p{The kettle is on.}~note{Mind the steam.}' >>n.idml
% textsurf /ram/n.idml - /dev/null

file!/ram/n.idml

The kettle is on.

+--------------------------------------------------------------------------+
| Mind the steam.                                                          |
+--------------------------------------------------------------------------+

```

## looks

In `metadata`: looks from another document.

#### Syntax

```text
~looks(surf: where)
```

#### Description

The `look`s and `palette`s in that document's `metadata` are used in this page, before the page's own. Nothing else in
it counts. So all the pages of a site can share one file of looks.

It must be on the page's own host. A page can name four; more are passed over, and so is one that can't be read.

#### See also

`look`, `palette`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~look(name: h1, like: h1, rule: *)}' >house.idml
% echo '~metadata{~looks(surf: house.idml)}~h1{Stars}' >s.idml
% textsurf /ram/s.idml - /dev/null

file!/ram/s.idml

Stars
*****

```

## metadata

A block element: what is about the page, and isn't shown.

#### Syntax

```text
~metadata{...}
```

#### Description

It holds the page's `title`, `code`, `palette`, `look` and `looks`, in any order.

#### See also

`document`.

## p

A block element: a paragraph.

#### Syntax

```text
~p{text}
```

#### Description

Loose text is made into paragraphs without it, so it's needed only to give one an `id`, or to end one paragraph and
start another with no empty line between.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~p{One.}~p{Two.} Three,' >p.idml
% echo 'and still three.' >>p.idml
% echo >>p.idml
% echo 'Four.' >>p.idml
% textsurf /ram/p.idml - /dev/null

file!/ram/p.idml

One.

Two.

Three, and still three.

Four.

```

## palette

In `metadata`: names for colours.

#### Syntax

```text
~palette(name: colour, ...)
```

#### Arguments

*name*
: One of the six there are, which this changes, or a new one.

*colour*
: One of the sixteen, `black`, `red`, `green`, `yellow`, `blue`, `magenta`, `cyan` and `white`, or the same after
  `bright-`; `default`, the reader's own; a number from 0 to 255, as terminals count colours; or `#` and six hex digits
  in quotes, `"#2e8b57"`.

#### Description

The six a page starts with are what the first looks use:

| Name | Colour | For |
|---|---|---|
| `ink`, `paper` | `default` | The page's letters, and what's behind them |
| `link` | `bright-cyan` | Links |
| `accent` | `bright-yellow` | Headings |
| `quiet` | `bright-black` | What needn't be noticed |
| `alarm` | `bright-red` | What must be |

A name is looked up when it's used, so changing `accent` changes everything that has that colour. The sixteen names
can't be changed.

The Hydra's screens have sixteen colours. Another is shown as the nearest of those.

#### See also

The properties `ink` and `paper`.

#### Example

```text
~palette(accent: bright-magenta, leaf: "#2e8b57")
~look(name: tree, ink: leaf)
```

## pre

A block element: text whose spaces and lines are kept.

#### Syntax

```text
~pre{text}
```

#### Description

It is shown as it was written. A line too long for the page goes on in the next, broken wherever the edge falls.

#### See also

`code`; the property `lines`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~pre{  /\_/\' >c.idml
% echo ' ( o.o )' >>c.idml
% echo '  > ^ <}' >>c.idml
% textsurf /ram/c.idml - /dev/null

file!/ram/c.idml

  /\_/\
 ( o.o )
  > ^ <

```

## quote

A block element: somebody else's words.

#### Syntax

```text
~quote{content}
```

#### Description

It is shown with a bar down its left side. Its loose text is made into paragraphs.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~quote{I think, therefore I am.}~p{Descartes said that.}' >q.idml
% textsurf /ram/q.idml - /dev/null

file!/ram/q.idml

| I think, therefore I am.

Descartes said that.

```

## span

An inline element: text with a name.

#### Syntax

```text
~span(id: name){text}
```

#### Description

It changes nothing about the text. It's for the page's code, which can change what is in it, and for links to `#name`.

#### See also

`set-value`; `code` has an example.

## steps

A block element: a list whose items are numbered.

#### Syntax

```text
~steps{~item{content} ...}
```

#### Description

As `list`, with 1., 2. and so on in place of the stars.

#### See also

`list`; the property `marks`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~steps{~item{Boil the water.}~item{Warm the pot.}}' >t.idml
% textsurf /ram/t.idml - /dev/null

file!/ram/t.idml

1. Boil the water.
2. Warm the pot.

```

## table, row, head, cell

Block elements: a table, its rows, and what's in them.

#### Syntax

```text
~table{
  ~row{~head{text} ...}
  ~row{~cell{text} ...}
}
```

#### Description

Each column is as wide as its widest cell needs, with two spaces between. If they don't all fit, the wide ones get
less, and their text goes on to more lines. A `head` is a `cell` in bold.

#### Notes

A table has at most 64 columns.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~table{~row{~head{Planet}~head{Moons}}' >t.idml
% echo '~row{~cell{Earth}~cell{1}}~row{~cell{Mars}~cell{2}}}' >>t.idml
% textsurf /ram/t.idml - /dev/null

file!/ram/t.idml

Planet  Moons
Earth   1
Mars    2

```

## title

In `metadata`: the page's title.

#### Syntax

```text
~title{text}
```

#### Description

It is shown in the top row of the screen, after the page's SURF. It isn't part of the page: a heading in the
document is written again, with `h1`.
