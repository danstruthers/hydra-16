## A page's code

The content of a `~code` in the page's `metadata` is hylang (Chapter 5 of this book), run once the page is shown. It
has the language's own forms and functions, for lists, numbers, strings, hashes and the clock, and the functions below.
It has no others: no files, no commands, no `print` and nothing of the Hydra's. A name it hasn't got is an `Unbound
Symbol`.

**Events.** The code asks for what it wants to know of with `on`, and then ends. Each time an event it asked for comes,
the function given is called with two arguments: the `id` of what it happened to, and the event's data. For many events
the program does something of its own. If there is a function for the event, that is done only when the function's value
is `T`.

**Waiting.** `await`, `await-any`, `nap` and `grid` wait where they stand. The rest of the page's events go on meanwhile.

**Limits.** A run (the code itself, or one call of a function it gave) has 10 seconds, waiting not counted. Together the
page's code has 40K of memory, 100 functions and timers waiting, and 20 calls of `grid` and `go` until its reader does
something. Past the first two its code is stopped for good; past the others it is an error.

**Errors.** One that nothing catches is said in the bottom row, after `The page says:`, and the page goes on, unless
the code has a function for `:error`.

## after, every, cancel

Functions: timers.

#### Syntax

```text
(after seconds f)
(every seconds f)
(cancel timer)
```

#### Arguments

*seconds*
: A number, 0 or more. `every` takes less than 0.05 as 0.05.

*f*
: A function with no arguments.

*timer*
: What `after` or `every` gave.

#### Result

`after` and `every`: a timer. `cancel`: `NIL`.

#### Description

`after` has *f* called once, that many seconds from now; `every`, again and again, that far apart, until its timer is
cancelled or the page is left.

#### Errors

`A timer is a number of seconds and a function`.

#### Notes

A turn that `every` misses because the code was busy isn't made up for. `set-value` on a 2.0A board takes most of a
second from one to the next, so a clock can show seconds but not tenths.

#### See also

`nap`.

#### Example

```text
(every 1 (fn {} {set-value :clock (date)}))
```

## alert

A function: tells the reader something.

#### Syntax

```text
(alert value)
```

#### Result

`NIL`.

#### Description

The bottom row shows `The page says:` and *value*, as much as fits in it, or with `-` the first 250
characters of the two. A string is shown without its quotes, and
anything else as hylang writes it. It stays until the next key.

#### Example

<!-- session-script
cd /ram
echo '~metadata{~code{(alert (list "one" 2))}}Look down.' >p.idml
textsurf /ram/p.idml - /dev/null
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~code{(alert (list "one" 2))}}Look down.' >p.idml
/ram> textsurf /ram/p.idml - /dev/null
* The page says: {"one" 2}

file!/ram/p.idml

Look down.

```

## attr, set-attr

Functions: an element's attribute, read and changed.

#### Syntax

```text
(attr id name)
(set-attr id name value)
```

#### Arguments

*id*
: The element's `id`, as an atom.

*name*
: The attribute, as an atom: `:surf`.

*value*
: A string or a number, of 250 characters at most, or `NIL` to take the attribute away.

#### Result

`attr`: a string, or `NIL` if the element hasn't that attribute. `set-attr`: `NIL`.

#### Errors

| Message | Cause |
|---|---|
| `The page has no element` *id* | |
| `An element's id is an atom` | |
| `'set-attr' can't set that` | An `id` or a `name`, or what couldn't be an attribute's name |
| `That's too long: an input has 124 characters at most, an attribute 250` | |

#### Example

<!-- session-script
cd /ram
echo '~metadata{~code{(alert (value :a)) (set-attr :a :surf "b.idml")' >p.idml
echo '(alert (attr :a :surf)) (alert (attr :a :zip))}}' >>p.idml
echo '~link(id: a, surf: a.idml){On}' >>p.idml
textsurf /ram/p.idml - /dev/null
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~code{(alert (value :a)) (set-attr :a :surf "b.idml")' >p.idml
/ram> echo '(alert (attr :a :surf)) (alert (attr :a :zip))}}' >>p.idml
/ram> echo '~link(id: a, surf: a.idml){On}' >>p.idml
/ram> textsurf /ram/p.idml - /dev/null
* The page says: On
* The page says: b.idml
* The page says: NIL

file!/ram/p.idml

On[1]

```

## await, await-any

Functions: wait for an event.

#### Syntax

```text
(await id event)
(await-any {{id event} ...} [seconds])
```

#### Result

`await`: the event's data. `await-any`: a list of the *id*, the *event* and its data, for whichever came first, or `NIL` if
none did in that many seconds.

#### Description

The code stops there, and goes on when the event comes. What else the page does goes on meanwhile. An event that is
waited for is given to its `on` functions too.

#### See also

`on`, `nap`, `start`.

#### Example

<!-- session-script
cd /ram
echo '~metadata{~code{(await :go :press) (set-value :s "once")' >p.idml
echo '(await :go :press) (set-value :s "twice")}}' >>p.idml
echo '~input(type: button, id: go){Go} Pressed: ~span(id: s){never}' >>p.idml
echo 1 >cmds
echo 1 >>cmds
textsurf /ram/p.idml - cmds
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~code{(await :go :press) (set-value :s "once")' >p.idml
/ram> echo '(await :go :press) (set-value :s "twice")}}' >>p.idml
/ram> echo '~input(type: button, id: go){Go} Pressed: ~span(id: s){never}' >>p.idml
/ram> echo 1 >cmds
/ram> echo 1 >>cmds
/ram> textsurf /ram/p.idml - cmds

file!/ram/p.idml

<Go>[1]

Pressed: never


> 1

file!/ram/p.idml

<Go>[1]

Pressed: once


> 1

file!/ram/p.idml

<Go>[1]

Pressed: twice

```

## go

A function: goes to another page.

#### Syntax

```text
(go surf)
```

#### Arguments

*surf*
: A string: a SURF, whole or short.

#### Result

`NIL`. The page is left once this run of its code ends.

#### Errors

`A SURF is a text`; and `The page has asked too much (20 times since its reader did anything)`. One that can't be
fetched is said as it is for a link.

#### See also

`link`; `surf`.

#### Example

<!-- session-script
cd /ram
echo '~metadata{~code{(on :top :press (fn {id data} {go "/rom/songs"}))}}' >p.idml
echo '~input(type: button, id: top){Songs}' >>p.idml
echo 1 >cmds
textsurf /ram/p.idml - cmds
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~code{(on :top :press (fn {id data} {go "/rom/songs"}))}}' >p.idml
/ram> echo '~input(type: button, id: top){Songs}' >>p.idml
/ram> echo 1 >cmds
/ram> textsurf /ram/p.idml - cmds

file!/ram/p.idml

<Songs>[1]


> 1

file!/rom/songs/  (b: back)

/rom/songs
==========

../[1]
scom.zsm[2]                               838

```

## grid

A function: asks a host for something.

#### Syntax

```text
(grid :select surf)
(grid :create surf value)
(grid :update surf value)
(grid :delete surf)
(grid :submit surf value)
```

#### Arguments

*surf*
: A string: a SURF on the host the page came from.

*value*
: What is sent. A string goes as it is, and any other value in hylang's own notation, as `form` sends a hash.

#### Result

`:select`: the document, a string; for a directory, its `index.idml`, or a page in IDML with a link for each name in it. With
`/.` at the end of *surf*, a directory gives those links though it has an `index.idml`.
`:submit`: the host's answer, a string. The others: `NIL`.

#### Description

These are the grid's five verbs. `:select` reads a document, `:create` makes one that wasn't there, `:update` writes one
that is there again, `:delete` removes it, and `:submit` sends something and reads the answer.

The code waits for the host, and its 10 seconds don't run meanwhile. What the host lets a visitor do is up to the host.

#### Errors

| Message | Cause |
|---|---|
| `A page may ask only the host it's from` | Another host; or any at all, in a page that is one of the Hydra's own files |
| `It isn't a SURF, or it's too long for the Hydra` | |
| `The grid has no verb` *verb* | |
| `The page has asked too much (20 times since its reader did anything)` | |
| *surf*`: refused by its reader` | The reader's own code said no: `:ask`, below |
| *surf*`:` and a file's message | `not found`, `not allowed` ... |

#### See also

`idml-read`; the event `:submit`.

#### Example

The page `guests.idml`, on a host that lets visitors write in its `guests` directory (section 28.9):

<!-- listing samples/grid/guests.idml -->

```text
~idml{
  ~metadata{
    ~title{The guest book}
    ~code{
      (fun {names} {map idml-text
        (idml-find (idml-read (grid :select "guests/")) :link)})
      (fun {note name} {[:p NIL (grid :select (+ "guests/" name))]})
      (fun {show} {set-value :book (map note (names))})

      (on :sign :submit (fn {id data} {do
        (grid :create (format "guests/{}.txt" (time)) (data :note))
        (set-value :note "")
        (show)}))
      (show)
    }
  }
  ~document{
    ~h1{The guest book}
    ~quote(id: book){Just a moment...}
    ~form(id: sign){
      ~input(name: note){Your note}
      ~input(type: button, action: submit){Sign it}
    }
  }
}
```

<!-- session-shown --grid
---
echo 1 Hi, I am Sam! >/ram/cmds
echo 2 >>/ram/cmds
textsurf localhost/guests.idml - /ram/cmds
-->

```text
0:/> echo 1 Hi, I am Sam! >/ram/cmds
0:/> echo 2 >>/ram/cmds
0:/> textsurf localhost/guests.idml - /ram/cmds

grid!localhost/guests.idml

The guest book
==============

| I was here first

Your note: [][1]
<Sign it>[2]


> 1 Hi, I am Sam!

grid!localhost/guests.idml

The guest book
==============

| I was here first

Your note: [Hi, I am Sam!][1]
<Sign it>[2]


> 2

grid!localhost/guests.idml

The guest book
==============

| I was here first
|
| Hi, I am Sam!

Your note: [][1]
<Sign it>[2]
```

## idml-read, idml-write, idml-find, idml-text, idml-attr

Functions: IDML made into lists, and what is in them.

#### Syntax

```text
(idml-read text)
(idml-write items)
(idml-find items name)
(idml-text item)
(idml-attr item name)
```

#### Description

A document as a list is strings and elements in order, and an element is a list of its name, a list of its attributes
and its content: `{:link {{:surf "a.idml"}} "On"}`. One without attributes has `NIL` there.

| Function | Gives |
|---|---|
| `idml-read` | A string of IDML as such a list |
| `idml-write` | The list as IDML again, a string |
| `idml-find` | A list of all the elements called *name*, an atom, however deep they are |
| `idml-text` | The text in an element, and in those inside it |
| `idml-attr` | An attribute of an element, a string, or `NIL` |

#### Errors

`idml-read`: a mistake in the IDML, such as `line 1: ~p{ isn't closed`. `idml-write`: `'idml-write' expects a document, a
list`, and others for a name that couldn't be one.

#### See also

`grid`, `set-value`.

#### Example

<!-- session-script
cd /ram
echo '~metadata{~code{' >p.idml
echo '(def {doc} (idml-read "~p{See ~link(surf: a.idml){Ants}.}"))' >>p.idml
echo '(alert doc) (def {l} (fst (idml-find doc :link)))' >>p.idml
echo '(alert (idml-text l)) (alert (idml-attr l :surf)) (alert (idml-write [l]))' >>p.idml
echo '}}Lists.' >>p.idml
textsurf /ram/p.idml - /dev/null
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~code{' >p.idml
/ram> echo '(def {doc} (idml-read "~p{See ~link(surf: a.idml){Ants}.}"))' >>p.idml
/ram> echo '(alert doc) (def {l} (fst (idml-find doc :link)))' >>p.idml
/ram> echo '(alert (idml-text l)) (alert (idml-attr l :surf)) (alert (idml-write [l]))' >>p.idml
/ram> echo '}}Lists.' >>p.idml
/ram> textsurf /ram/p.idml - /dev/null
* The page says: {{:p NIL "See " {:link {{:surf "a.idml"}} "Ants"} "."}}
* The page says: Ants
* The page says: a.idml
* The page says: ~link(surf: "a.idml"){Ants}

file!/ram/p.idml

Lists.

```

## nap

A function: waits.

#### Syntax

```text
(nap seconds)
```

#### Result

`NIL`, that many seconds later.

#### See also

`after`, `await`.

#### Example

```text
(on :go :press (fn {id data} {
  do (set-value :s "Wait...") (nap 1) (set-value :s "Done")}))
```

## on, off

Functions: ask for an event, or no longer.

#### Syntax

```text
(on id event f)
(off id event)
```

#### Arguments

*id*
: An atom: the `id` of an element, or an input's `name`; `:page`, for the page's own events; or `:keys`, for keys.

*event*
: An atom. The events are in the next part of this chapter. A page can have others of its own, which `signal` makes.

*f*
: A function of two arguments, the *id* and the event's data.

#### Result

`NIL`.

#### Description

From then on, *f* is called whenever that event comes. What the program does by itself for the event isn't done then,
unless *f* gives `T`. Two functions for the same event are both called, in the order they were given. `off` takes away
all there are for the event.

An *id* that isn't on the page is no error: the element may come later, by `set-value`.

#### Errors

`'on' expects an element's id, an atom`; and `The page waits for too much`, for more than 100 functions and timers.

#### See also

`signal`, `await`.

#### Example

<!-- session-script
cd /ram
echo '~metadata{~code{(on :go :press (fn {id data} {do' >p.idml
echo '(set-value :s "Once only") (off :go :press)}))}}' >>p.idml
echo '~input(type: button, id: go){Go} ~span(id: s){?}' >>p.idml
echo 1 >cmds
echo 1 >>cmds
textsurf /ram/p.idml - cmds
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~code{(on :go :press (fn {id data} {do' >p.idml
/ram> echo '(set-value :s "Once only") (off :go :press)}))}}' >>p.idml
/ram> echo '~input(type: button, id: go){Go} ~span(id: s){?}' >>p.idml
/ram> echo 1 >cmds
/ram> echo 1 >>cmds
/ram> textsurf /ram/p.idml - cmds

file!/ram/p.idml

<Go>[1]

?


> 1

file!/ram/p.idml

<Go>[1]

Once only


> 1

file!/ram/p.idml

<Go>[1]

Once only

```

## set-look

A function: changes a look.

#### Syntax

```text
(set-look name property value)
```

#### Arguments

*name*
: The look's name, an atom or a string.

*property*
: An atom: `:ink`.

*value*
: A string or a number, as it would be in `~look(...)`.

#### Result

`NIL`. The page is shown again.

#### Errors

`'set-look' expects a look's name, a property and its value`. A property that isn't one, or a value it can't have, is no
error: nothing changes.

#### Notes

The look's other properties stay as they are: `quote` with a new `edge` is still a block. A name with no look yet starts
with nothing, as `~look` without `like` does.

The change is gone once the reader turns the page's looks off and on again (`l`).

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~code{(set-look :spy :text "hidden")}}The spy is ~spy{the butler}.' >p.idml
% textsurf /ram/p.idml - /dev/null

file!/ram/p.idml

The spy is           .

```

## set-value, value

Functions: what is in an element, read and changed.

#### Syntax

```text
(value id)
(set-value id new)
```

#### Arguments

*id*
: The element's `id`, or an input's `name`, as an atom.

*new*
: For an input: a string or a number, of 124 characters at most (250 for a `hidden` one), or `T` or `NIL`
  for a `check`. For any other element: a
  string, a number, or a list of strings and elements, as `idml-read` gives them.

#### Result

`set-value`: `NIL`. `value`:

| Element | Value |
|---|---|
| A `check` | `T` or `NIL` |
| Another `input` | A string |
| A `form` | A hash of its inputs, by `id` or name: not its buttons, nor a `check` that isn't ticked |
| Any other | Its text, a string |

#### Description

`set-value` puts *new* in the place of all the element had in it, and the page is shown again.

#### Errors

| Message | Cause |
|---|---|
| `The page has no element` *id* | |
| `An element's id is an atom` | |
| `An input's value is a text, a number, T or NIL` | A list, for an input |
| `An element's value is a text, a number or a list of them and elements` | |
| `That's too long: an input has 124 characters at most, an attribute 250` | |

#### Notes

A string is only text: a `~` in it is a `~`. To put an element in, give a list: `(set-value :s {"so ~" {:b NIL "bold"}})`.

#### See also

`attr`, `idml-read`.

#### Example

<!-- session-script
cd /ram
echo '~metadata{~code{(alert (value :f))' >p.idml
echo '(set-value :s {"so " {:b NIL "bold"} "."}) (set-value :who "Bob")' >>p.idml
echo '(alert (value :s)) (alert (value :who))}}' >>p.idml
echo '~form(id: f){~input(name: who, value: Ann){Who}}~p(id: s){?}' >>p.idml
textsurf /ram/p.idml - /dev/null
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~code{(alert (value :f))' >p.idml
/ram> echo '(set-value :s {"so " {:b NIL "bold"} "."}) (set-value :who "Bob")' >>p.idml
/ram> echo '(alert (value :s)) (alert (value :who))}}' >>p.idml
/ram> echo '~form(id: f){~input(name: who, value: Ann){Who}}~p(id: s){?}' >>p.idml
/ram> textsurf /ram/p.idml - /dev/null
* The page says: <hash>{{:who "Ann"}}
* The page says: so bold.
* The page says: Bob

file!/ram/p.idml

Who: [Bob][1]

so bold.

```

## signal

A function: makes an event happen.

#### Syntax

```text
(signal id event [data])
```

#### Result

`NIL`.

#### Description

The functions that were given for the event are called with *data*, or `NIL`, after this run of the code. Any atoms will
do for *id* and *event*, so a page can have events of its own. Nothing else is done: a page can't follow a link or send
a form by it.

#### Errors

`An event's name is an atom`.

#### See also

`on`.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~code{(on :game :won (fn {id score} {set-value :s score}))' >p.idml
% echo '(signal :game :won 120)}}' >>p.idml
% echo 'Score: ~span(id: s){0}' >>p.idml
% textsurf /ram/p.idml - /dev/null

file!/ram/p.idml

Score: 120

```

## start

A function: runs code beside the rest.

#### Syntax

```text
(start code)
```

#### Arguments

*code*
: A Q-expression.

#### Result

`NIL`, as soon as *code* ends or first waits.

#### Description

What comes after the `start` goes on then, and the rest of *code* does when what it waits for comes.

#### See also

`await`, `nap`.

#### Example

<!-- session-script
cd /ram
echo '~metadata{~code{(start {do (await :go :press) (set-value :s "Pressed")})' >p.idml
echo '(set-value :s "Waiting")}}' >>p.idml
echo '~input(type: button, id: go){Go} ~span(id: s){?}' >>p.idml
echo 1 >cmds
textsurf /ram/p.idml - cmds
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~code{(start {do (await :go :press) (set-value :s "Pressed")})' >p.idml
/ram> echo '(set-value :s "Waiting")}}' >>p.idml
/ram> echo '~input(type: button, id: go){Go} ~span(id: s){?}' >>p.idml
/ram> echo 1 >cmds
/ram> textsurf /ram/p.idml - cmds

file!/ram/p.idml

<Go>[1]

Waiting


> 1

file!/ram/p.idml

<Go>[1]

Pressed

```

## surf

A function: the page's own SURF.

#### Syntax

```text
(surf)
```

#### Result

A string.

#### Example

<!-- session
rc
cd /ram
-->

```session
% echo '~metadata{~code{(set-value :s (surf))}}You are at ~span(id: s){?}.' >p.idml
% textsurf /ram/p.idml - /dev/null

file!/ram/p.idml

You are at file!/ram/p.idml.

```

## A page's events

Each entry is an event that `on`, `await` and `await-any` can be asked for. **Source** is what goes in the place of the
*id*.

## :change

An event: an input has a new value.

**Source:** an `input` that is typed in or ticked. **Data:** the text; for a `check`, `T` or `NIL`.

#### Description

It comes when the reader is done with the input, by <kbd>RETURN</kbd>, <kbd>TAB</kbd> or, in `surf`, a click elsewhere,
and only if the text isn't what it was. A `check`'s comes each time it is pressed.

#### See also

`:edit`.

#### Example

<!-- session-script
cd /ram
echo '~metadata{~code{(on :who :change (fn {id text} {set-value :s text}))' >p.idml
echo '(on :ok :change (fn {id on} {set-value :s (if on "Yes" "No")}))}}' >>p.idml
echo '~input(name: who){Name}~input(type: check, name: ok){Ready}~p(id: s){-}' >>p.idml
echo 1 Ann >cmds
echo 2 >>cmds
textsurf /ram/p.idml - cmds
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~code{(on :who :change (fn {id text} {set-value :s text}))' >p.idml
/ram> echo '(on :ok :change (fn {id on} {set-value :s (if on "Yes" "No")}))}}' >>p.idml
/ram> echo '~input(name: who){Name}~input(type: check, name: ok){Ready}~p(id: s){-}' >>p.idml
/ram> echo 1 Ann >cmds
/ram> echo 2 >>cmds
/ram> textsurf /ram/p.idml - cmds

file!/ram/p.idml

Name: [][1]
Ready: [ ][2]

-


> 1 Ann

file!/ram/p.idml

Name: [Ann][1]
Ready: [ ][2]

Ann


> 2

file!/ram/p.idml

Name: [Ann][1]
Ready: [x][2]

Yes

```

## :choose, :leave

Events: an element is the chosen one, or no longer is.

**Source:** a link, an input, or anything that can be pressed. **Data:** `NIL`.

#### Description

The chosen element is the one that <kbd>RETURN</kbd> acts on.

#### Example

<!-- session-script
cd /ram
echo '~metadata{~code{(on :a :choose (fn {id data} {alert "chosen"}))' >p.idml
echo '(on :a :press (fn {id data} {alert "pressed"}))}}' >>p.idml
echo '~input(type: button, id: a){A}' >>p.idml
echo 1 >cmds
textsurf /ram/p.idml - cmds
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~code{(on :a :choose (fn {id data} {alert "chosen"}))' >p.idml
/ram> echo '(on :a :press (fn {id data} {alert "pressed"}))}}' >>p.idml
/ram> echo '~input(type: button, id: a){A}' >>p.idml
/ram> echo 1 >cmds
/ram> textsurf /ram/p.idml - cmds

file!/ram/p.idml

<A>[1]


> 1
* The page says: chosen
* The page says: pressed
```

## :edit

An event: a letter was typed in an input.

**Source:** an `input` of type `text`. **Data:** the text so far.

#### Description

It comes for every change. If the code is slower than the typing, it gets only the latest. With `textsurf -` it comes
once, before `:change`.

#### Example

<!-- session-script
cd /ram
echo '~metadata{~code{(on :w :edit (fn {id text} {set-value :n (len text)}))}}' >p.idml
echo '~input(name: w){Write}~p{~span(id: n){0} letters}' >>p.idml
echo 1 Hello >cmds
textsurf /ram/p.idml - cmds
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~code{(on :w :edit (fn {id text} {set-value :n (len text)}))}}' >p.idml
/ram> echo '~input(name: w){Write}~p{~span(id: n){0} letters}' >>p.idml
/ram> echo 1 Hello >cmds
/ram> textsurf /ram/p.idml - cmds

file!/ram/p.idml

Write: [][1]

0 letters


> 1 Hello

file!/ram/p.idml

Write: [Hello][1]

5 letters

```

## :error

An event: something in the page's code went wrong.

**Source:** `:page`. **Data:** a list of the message and the error's code.

**Otherwise:** the message is said in the bottom row.

#### Description

It isn't given for running out of time or memory, after which the code is stopped.

#### Example

<!-- session-script
cd /ram
echo '~metadata{~code{' >p.idml
echo '(on :page :error (fn {id what} {set-value :s (fst what)}))' >>p.idml
echo '(on :b :press (fn {id data} {/ 1 0}))}}' >>p.idml
echo '~input(type: button, id: b){Divide} ~p(id: s){-}' >>p.idml
echo 1 >cmds
textsurf /ram/p.idml - cmds
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~code{' >p.idml
/ram> echo '(on :page :error (fn {id what} {set-value :s (fst what)}))' >>p.idml
/ram> echo '(on :b :press (fn {id data} {/ 1 0}))}}' >>p.idml
/ram> echo '~input(type: button, id: b){Divide} ~p(id: s){-}' >>p.idml
/ram> echo 1 >cmds
/ram> textsurf /ram/p.idml - cmds

file!/ram/p.idml

<Divide>[1]

-


> 1

file!/ram/p.idml

<Divide>[1]

Division by zero.

```

## :follow

An event: a link is followed.

**Source:** a `link`. **Data:** its SURF, whole.

**Otherwise:** the page is gone to.

#### Example

<!-- session-script
cd /ram
echo '~metadata{~code{(on :out :follow (fn {id surf} {do' >p.idml
echo '(alert (+ "Not " surf)) NIL}))}}' >>p.idml
echo '~link(id: out, surf: gone.idml){The way out}' >>p.idml
echo 1 >cmds
textsurf /ram/p.idml - cmds
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~code{(on :out :follow (fn {id surf} {do' >p.idml
/ram> echo '(alert (+ "Not " surf)) NIL}))}}' >>p.idml
/ram> echo '~link(id: out, surf: gone.idml){The way out}' >>p.idml
/ram> echo 1 >cmds
/ram> textsurf /ram/p.idml - cmds

file!/ram/p.idml

The way out[1]


> 1
* The page says: Not file!/ram/gone.idml
```

## :keys :press

An event: a key was pressed.

**Source:** `:keys`. **Data:** the key: a character, `\a`, or an atom, `:up`, as hylang's `key` gives it.

#### Description

It comes only for a key that `textsurf` or `surf` has no use for, and not while something is typed in an input. So the
letters `b`, `g`, `l`, `n`, `q`, `r`, `t` and, in `surf`, `m` never come, nor the arrows, digits, space, `/` and `?`.

#### Example

```text
(on :keys :press (fn {id key} {
  if (eq key \w) (set-value :move "up") NIL}))
```

## :load, :unload

Events: the page's code has been run; the page is being left.

**Source:** `:page`. **Data:** for `:load`, `NIL`. For `:unload`, the SURF gone to, or `NIL`.

#### Description

A function for `:unload` can't wait: what comes after a `nap` or a `grid` in it isn't run.

#### Notes

A page gone back to with `b` is fetched and begun again, so its `:load` comes again. IDML's event `:return` never comes
on the Hydra.

#### Example

<!-- session-script
cd /ram
echo '~metadata{~code{(on :page :load (fn {id data} {alert "loaded"}))' >p.idml
echo '(alert "run")}}Ready.' >>p.idml
textsurf /ram/p.idml - /dev/null
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~code{(on :page :load (fn {id data} {alert "loaded"}))' >p.idml
/ram> echo '(alert "run")}}Ready.' >>p.idml
/ram> textsurf /ram/p.idml - /dev/null
* The page says: run
* The page says: loaded

file!/ram/p.idml

Ready.

```

## :loaded, :failed

Events: a picture has come, or can't be shown.

**Source:** an `img` with an `id`. **Data:** for `:loaded`, `NIL`. For `:failed`, why not: `img` lists the texts.

**Otherwise:** for `:failed`, the picture's text is shown.

#### Description

They come in `surf` alone. `textsurf` doesn't fetch pictures.

#### Example

```text
(on :flag :failed (fn {id why} {alert (+ "No flag: " why)}))
```

## :over, :out

Events: the mouse has come over an element, or has gone from it.

**Source:** any element with an `id`. **Data:** `NIL`.

#### Description

They come in `surf` alone, for the innermost element with an `id` under the pointer. Since `textsurf` has no mouse, they
are for a hint, and never the only way to something.

#### Example

```text
(on :map :over (fn {id data} {set-value :hint "The treasure is here"}))
```

## :press

An event: a button is pressed.

**Source:** an `input` of type `button`, or an element whose look has a `when: pressed`. **Data:** `NIL`.

**Otherwise:** a button with `action: submit` sends its form. The look's `pressed` goes on or off.

#### Example

<!-- session-script
cd /ram
echo '~metadata{~code{(def {n} 0) (on :up :press (fn {id data} {do' >p.idml
echo '(set! {n} (+ n 1)) (set-value :s n)}))}}' >>p.idml
echo '~input(type: button, id: up){Up} ~p(id: s){0}' >>p.idml
echo 1 >cmds
echo 1 >>cmds
textsurf /ram/p.idml - cmds
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~code{(def {n} 0) (on :up :press (fn {id data} {do' >p.idml
/ram> echo '(set! {n} (+ n 1)) (set-value :s n)}))}}' >>p.idml
/ram> echo '~input(type: button, id: up){Up} ~p(id: s){0}' >>p.idml
/ram> echo 1 >cmds
/ram> echo 1 >>cmds
/ram> textsurf /ram/p.idml - cmds

file!/ram/p.idml

<Up>[1]

0


> 1

file!/ram/p.idml

<Up>[1]

1


> 1

file!/ram/p.idml

<Up>[1]

2

```

## :resize

An event: the width or the height of the page changed.

**Source:** `:page`. **Data:** a list of the columns and the lines there are now.

#### Description

In `textsurf` it comes when the terminal's window is made larger or smaller; in `surf`, by `m`.

#### Example

```text
(on :page :resize (fn {id size} {set-value :w (fst size)}))
```

## :scroll

An event: another part of the page is shown.

**Source:** `:page`. **Data:** a list of the first line shown, counted from 0, and how many lines there are on the screen.

#### Example

```text
(on :page :scroll (fn {id at} {set-value :line (fst at)}))
```

## :submit

An event: a form is sent.

**Source:** a `form` with an `id`. **Data:** a hash of its inputs, as `value` gives a form's.

**Otherwise:** it's sent to its `surf`, and the answer is the next page.

#### Example

<!-- session-script
cd /ram
echo '~metadata{~code{(on :f :submit (fn {id data} {' >p.idml
echo 'set-value :s (format "Hello, {}!" (data :who))}))}}' >>p.idml
echo '~form(id: f){~input(name: who){Name}~input(type: check, name: ok){Ready}' >>p.idml
echo '~input(type: button, action: submit){Send}}~p(id: s){-}' >>p.idml
echo 1 Ann >cmds
echo 3 >>cmds
textsurf /ram/p.idml - cmds
-->

```session
0:/> cd /ram
/ram> echo '~metadata{~code{(on :f :submit (fn {id data} {' >p.idml
/ram> echo 'set-value :s (format "Hello, {}!" (data :who))}))}}' >>p.idml
/ram> echo '~form(id: f){~input(name: who){Name}~input(type: check, name: ok){Ready}' >>p.idml
/ram> echo '~input(type: button, action: submit){Send}}~p(id: s){-}' >>p.idml
/ram> echo 1 Ann >cmds
/ram> echo 3 >>cmds
/ram> textsurf /ram/p.idml - cmds

file!/ram/p.idml

Name: [][1]
Ready: [ ][2]
<Send>[3]

-


> 1 Ann

file!/ram/p.idml

Name: [Ann][1]
Ready: [ ][2]
<Send>[3]

-


> 3

file!/ram/p.idml

Name: [Ann][1]
Ready: [ ][2]
<Send>[3]

Hello, Ann!

```
