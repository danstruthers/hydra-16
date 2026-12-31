## The reader's own code: surfer.hl

If there is a file `/sram/grid/surfer.hl`, `textsurf` and `surf` load it as they start. It is hylang with nothing left
out: files, commands, `use` and the rest. Its events come from `:surfer`, and a function for one is called with `:surfer`
and the event's data.

As with a page's events, the function takes the place of what the program does by itself, unless its value is `T`. A
page's code can neither ask for these events nor make them happen.

*Page*, below, is a hash with the page's `:surf` and its `:number`: 1 for the first page shown, 2 for the next.

What it says with `print` isn't shown: use `surfer-say`. If it doesn't answer for 25 seconds, it's stopped, and the
message is `surfer.hl doesn't answer, and has been stopped`.

`/sram` is a RAM disk: keep a copy of the file on a card.

## :surfer :alert, :surfer :stopped

Events: a page's code has something to say; it has been stopped.

**Data:** for `:alert`, what is said, as the code gave it to `alert`, or an error's message. For `:stopped`, a list of
the page and the reason's code, `:time` or `:nomem`. Its `:alert`, with the reason in words, comes first.

**Otherwise:** it's shown in the bottom row.

#### Example

<!-- session-script
cd /ram
mkdir /sram/grid
echo '(on :surfer :alert (fn {s what} {surfer-say (list "It said" what)}))' >/sram/grid/surfer.hl
echo '~metadata{~code{(alert "Hello")}}Hi.' >p.idml
textsurf /ram/p.idml - /dev/null
-->

```session
0:/> cd /ram
/ram> mkdir /sram/grid
/ram> echo '(on :surfer :alert (fn {s what} {surfer-say (list "It said" what)}))' >/sram/grid/surfer.hl
/ram> echo '~metadata{~code{(alert "Hello")}}Hi.' >p.idml
/ram> textsurf /ram/p.idml - /dev/null
* {"It said" "Hello"}

file!/ram/p.idml

Hi.

```

## :surfer :ask

An event: a page's code uses `grid`.

**Data:** a list of the verb and the SURF, whole: `{:select "grid!mars/notes"}`.

**Otherwise:** the host is asked. If the function's value isn't `T`, the page's code gets an error, *surf*`: refused by its
reader`.

#### Example

```text
(on :surfer :ask (fn {source what} {eq (fst what) :select}))
```

With this, pages can read from their hosts and never write there.

## :surfer :closed

An event: a page has been left.

**Data:** the page.

## :surfer :end, :surfer :start

Events: the program is about to end; it's ready, with no page yet.

**Data:** `NIL`.

**Otherwise:** for `:start`, the first page is opened.

## :surfer :failed

An event: a page couldn't be fetched or read.

**Data:** a list of its SURF and the message.

**Otherwise:** the message stays in the bottom row.

#### Example

<!-- session-script
cd /ram
mkdir /sram/grid
echo '(on :surfer :failed (fn {s what} {do' >/sram/grid/surfer.hl
echo '(append-file "/ram/bad" (fst what) "\n") T}))' >>/sram/grid/surfer.hl
echo '~link(surf: gone.idml){Gone}' >p.idml
echo 1 >cmds
textsurf /ram/p.idml - cmds
-->

```session
0:/> cd /ram
/ram> mkdir /sram/grid
/ram> echo '(on :surfer :failed (fn {s what} {do' >/sram/grid/surfer.hl
/ram> echo '(append-file "/ram/bad" (fst what) "\n") T}))' >>/sram/grid/surfer.hl
/ram> echo '~link(surf: gone.idml){Gone}' >p.idml
/ram> echo 1 >cmds
/ram> textsurf /ram/p.idml - cmds

file!/ram/p.idml

Gone[1]


> 1
* file!/ram/gone.idml: not found
```

## :surfer :key

An event: a key was pressed.

**Data:** the key, as for `:keys :press`.

**Otherwise:** the program does what the key is for, or gives it to the page.

#### Description

Every key comes here first, those typed in an input too, and the program waits for the answer. With `textsurf -` there
are no keys.

#### Example

```text
(on :surfer :key (fn {source key} {
  if (eq key :f2) (do (surfer-go "/sram/club.idml") NIL) T}))
```

## :surfer :looks

An event: a page's looks are about to be worked out.

**Data:** the page that is shown until then.

**Otherwise:** the reader's own looks, `/sram/grid/looks.idml`, are laid on last.

#### Example

```text
(on :surfer :looks (fn {source page} {not (exists? "/sram/plain")}))
```

## :surfer :mouse

An event: the mouse moved, or something was done with a button or the wheel.

**Data:** a list of the column, the row and the buttons, a number: 1 for the left one.

**Otherwise:** `surf` does what it's for. Only a button's or the wheel's can be kept from it; for a move no answer is
waited for.

#### Notes

It comes in `surf` alone.

## :surfer :open

An event: a page is about to be fetched, whatever asked for it.

**Data:** a list of the verb, `:select` or `:submit`, and the SURF.

**Otherwise:** it's fetched. If the function's value isn't `T`, it isn't, and the page there is stays.

#### Example

<!-- session-script
cd /ram
mkdir /sram/grid
echo '(on :surfer :open (fn {s what} {do' >/sram/grid/surfer.hl
echo '(append-file "/ram/history" (snd what) "\n") T}))' >>/sram/grid/surfer.hl
echo '~link(surf: /rom/songs){Songs}' >p.idml
echo 1 >cmds
textsurf /ram/p.idml - cmds
-->

```session
0:/> cd /ram
/ram> mkdir /sram/grid
/ram> echo '(on :surfer :open (fn {s what} {do' >/sram/grid/surfer.hl
/ram> echo '(append-file "/ram/history" (snd what) "\n") T}))' >>/sram/grid/surfer.hl
/ram> echo '~link(surf: /rom/songs){Songs}' >p.idml
/ram> echo 1 >cmds
/ram> textsurf /ram/p.idml - cmds

file!/ram/p.idml

Songs[1]


> 1

file!/rom/songs/  (b: back)

/rom/songs
==========

../[1]
scom.zsm[2]                               838

```

The file now has a line for each page:

```text
file!/ram/p.idml
file!/rom/songs
```

## :surfer :opened, :surfer :shown

Events: a page has been read; it's on the screen for the first time.

**Data:** the page.

**Otherwise:** for `:opened`, the page's code is run. So a function for it that gives `NIL` leaves every page's code out.

#### Example

<!-- session-script
cd /ram
mkdir /sram/grid
echo '(on :surfer :opened (fn {s page} {do (surfer-say (page :surf)) NIL}))' >/sram/grid/surfer.hl
echo '~metadata{~code{(alert "Look at me!")}}Quiet.' >p.idml
textsurf /ram/p.idml - /dev/null
-->

```session
0:/> cd /ram
/ram> mkdir /sram/grid
/ram> echo '(on :surfer :opened (fn {s page} {do (surfer-say (page :surf)) NIL}))' >/sram/grid/surfer.hl
/ram> echo '~metadata{~code{(alert "Look at me!")}}Quiet.' >p.idml
/ram> textsurf /ram/p.idml - /dev/null
* file!/ram/p.idml

file!/ram/p.idml

Quiet.

```

## surfer-go

A function: goes to a page.

#### Syntax

```text
(surfer-go surf)
```

#### Result

`NIL`. *surf* is a string, a SURF as it would be after `g`: one without a host is beside the page shown.

## surfer-say

A function: says something in the bottom row.

#### Syntax

```text
(surfer-say value)
```

#### Result

`NIL`. *value* is shown as `alert` shows it, without `The page says:`.
