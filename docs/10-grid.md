# 10. The grid

The **grid** is a web made small enough for the Hydra: pages with links, forms, looks, pictures and programs, on any
computer that shares its files.  It was made after Dylan Beattie's talk "The Web That Never Was".  A page is a text file
in **IDML**, its address is a **SURF**, and the network's protocol is **9P**, the one the Hydra already
[serves](04-drivers/serial.md#9p-the-pc-mounts-the-hydra).  Two programs show pages: **`textsurf`**, on any terminal,
and **`surf`**, on the Vera X's screen, with pictures and the mouse.

This chapter is how to use them, how to write a page, and what a page can and can't do.  The full definition of IDML is
[design/idml.md](design/idml.md), and how it was all built, with what was measured, is
[GRID.md](design/plans/GRID.md).

What's said here has been shown in the emulator, on both boards' timing.  Both programs, the tour's pages, a host on the PC
and a sealed conversation have been used on a real board too, a 1.8D with a Vera X card (December 2026).

## Contents

1. [SURFs](#surfs)
2. [/grid: the grid as files](#grid-the-grid-as-files)
3. [textsurf](#textsurf)
4. [surf](#surf)
5. [Writing a page](#writing-a-page): the elements, links, inputs and forms
6. [Looks](#looks)
7. [Pictures](#pictures)
8. [A page's code](#a-pages-code)
9. [Your own looks and code](#your-own-looks-and-code)
10. [Being a host](#being-a-host)
11. [Safety and limits](#safety-and-limits)

---

## SURFs

A SURF is a page's address:

| SURF | What it is |
| :--- | :--------- |
| `grid!host/path` | A file on another computer, at port 4743 |
| `grid!host:port/path` | The same, at a port of the host's own |
| `file!/path` | One of the Hydra's own files |

After it may come `#part`: the element with that `id`.

In a page, a SURF can be short, and is then worked out from the page's own: `two.idml` (beside it), `../two.idml` (a
directory up), `/two.idml` (from the top of the same host), `#part` (in the same page).

A directory's SURF is its page, `index.idml`, or its files when it has none: `grid!mars/club/`.  With a dot after it, it's always
[its files](#a-hosts-folders): `grid!mars/club/.`.  So a page can lead to them: `~link(surf: .){All the files}`.

At a program's command line there's no page yet, so there a path that starts with `/` is a file, and any other name starts with a
host: `textsurf mars/club` is `grid!mars/club`, and `textsurf club.idml` looks for a host called `club.idml`.

---

## /grid: the grid as files

The Hydra has no network.  The PC fetches for it, over the serial line that [/pc](04-drivers/serial.md#pc-a-folder-on-the-pc)
uses.  With a board that's `hydrapc.js`, which does it unless it's told `--no-grid`.  With the emulator it's `run.js -i --grid`
([the emulator](08-emulator.md)).

The grid is a directory, `/grid`: `/grid/HOST/PATH`, or `/grid/HOST!PORT/PATH`.  So the file tools work on it:

```
/> ls /grid/mars/club
/> cat /grid/mars/club/index.idml
/> cp /grid/mars/club/rules.txt /sd/0/rules.txt
```

A host's name needn't be listed to be used: `ls /grid` has the ones used so far.  A path has at most 127 characters, `/grid/` and
the host included, as any path of the Hydra's.

An error says where it went wrong: `no such device`, there's no such host, or it refused; `i/o error`, it stopped answering, or
there's no PC tool; `not found`, the host answered and hasn't the file.

---

## textsurf

```
textsurf [SURF]
textsurf [SURF] - [FILE]
```

It shows a page on the whole of its window.  Pages in IDML are laid out; a text file (`.txt`, `.md`, `.dl`, `.hy`, `.hl`, `.fs`,
`.bas`, `.s`, `.c`, `.h`, `.js`, or a name with no ending) is shown as it is; a directory is its `index.idml`, or
[its files](#a-hosts-folders).  With no SURF, it asks for one.

| Key | What it does |
| :-- | :----------- |
| Up, Down, Page Up, Page Down, Home, End | Through the page (the space bar is Page Down) |
| Tab or Right, Left | The next thing that can be acted on, or the last one |
| Enter | Follow it, press it, tick it, or type in it: then Enter again ends the typing, Tab goes on to the next, Esc undoes it |
| A number, Enter | Act on the thing with that number; with a text after it, put that in |
| `n` | Show the numbers, or not |
| `b`, `r` | Back (64 pages at most); fetch the page again |
| `u` | Up: the files of the directory it's in, and from those, the files of the one above |
| `g` | Go to a SURF |
| `s` | Keep a copy, in a file: of the link that's chosen, or of the page if none is ([below](#a-hosts-folders)) |
| `/` | Find a text; Enter alone, the same again |
| `t`, `l` | The page as it was sent, or as a page; its looks off, or on |
| Ctrl-L | Draw the screen again |
| Ctrl-C | Stop waiting for a page, or stop the page's code; with neither, end |
| `?`, `q` | The keys; the end |

**In a script**, `-` in place of the screen prints the page as text, 76 columns wide, with a number after everything that can be
acted on, and takes commands from FILE (or fd 0), a line each: `N`, `N text`, `b`, `r`, `u`, `g SURF`, `s FILE` (the page kept in
FILE), `s N FILE` (what thing N links to), `t`, `l`, `q`.  `/dev/null` for none:

```
/ram> textsurf /ram/club.idml - /dev/null

file!/ram/club.idml

The Treehouse Club
==================

We meet every Saturday, up the old oak. Bring a snack.

* Jokes[1]
* A guessing game[2]
```

What's said to the reader is a line that starts with `* `, also when there's no such page: `$status` is empty even then.  It's `1`
when FILE can't be read, and `usage` for a command line that's wrong.

### A host's folders

`textsurf mars/.` shows what's on a host, and goes through it as a web browser goes through an FTP site.  `surf` does too.

```
grid!mars/docs/.

mars/docs
=========

../
old/                                        2026-11-02
club.idml                            4,102  2026-12-20
flag.bmx                             3,880  2026-12-24
rules.txt                              912  2026-10-31
```

* A name leads to the file: a page or a text is shown, and a picture is in `surf`.
* A directory leads to its files, though it has an `index.idml`: that's in the list, to be opened.  `../` and `u` go up, and
  `b` goes back.
* The order is the host's.  A name over 31 characters is a short one here, as on all of `/grid`.
* What can't be shown is said, and `s` keeps it: `textsurf` says of a picture how large it is, and that `surf` shows it.

`s` asks for the copy's name, with the file's own filled in; it's a name in the directory the program was started in, or a whole
path.  It asks again before it writes over a file that's there; in a script it doesn't ask, and never writes over one.  Only
the reader can keep a copy: a page can't, and nor can its code.

What's kept is the file as the host has it.  A page that was sent as a form's answer isn't a file, so it can't be kept.

---

## surf

```
surf [SURF]
```

It's `textsurf` on the Vera X's screen, with the same keys, and:

* **The mouse**: the left button acts on what's under it, and the wheel goes through the page.  A block with an edge or a
  paper that can be pressed can be clicked anywhere in it.
* **Pictures** in the page ([below](#pictures)).
* **`m`** changes between 80 columns by 60 lines and 40 by 30.

It has to be started on the Vera X's own console.  Elsewhere it says why not, and its status is 1.  It has no `-`.

---

## Writing a page

[The IDML tour](../hydra-os/sdk/idml/README.md) is a set of pages with every element, look, event and mistake in them,
to try both programs with and to learn from.  It's on the SD card, all but the pages that need its host: `textsurf
/sd/0/pages`, or on the Vera X's screen `surf /sd/0/pages`.  `surf /sd/0/pages/gallery` is its pictures.

```
~idml{
  ~metadata{
    ~title{The Treehouse Club}
  }
  ~document{
    ~h1{The Treehouse Club}
    We meet every ~b{Saturday}, up the old oak.
    Bring a snack.

    ~list{
      ~item{~link(surf: jokes.idml){Jokes}}
      ~item{~link(surf: guess.idml){A guessing game}}
    }
  }
}
```

An **element** is `~name(attribute: value, ...){content}`, with nothing between the parts.  The parentheses can be left out,
and so can the braces, but not both.  Every element can have an `id`.  A value that has a comma, a `)` or spaces at its ends goes in
quotes.

Loose text is made into paragraphs, and an empty line ends one.  Spaces and line ends count for nothing else, but in `~pre` and
`~code`.  `~~`, `~{` and `~}` are the characters themselves, but a `~` that starts no element, and braces in pairs, need no help.

`~idml`, `~metadata` and `~document` can be left out, so a file of plain words is a page already.  A page is wrong only if an
element isn't closed, an attribute's name isn't one, or elements are more than 200 deep.  Then it's shown as it was sent,
and the bottom row says where:
`line 5: ~h1{ isn't closed`.

| Elements | What they are |
| :------- | :------------ |
| `~title`, `~palette`, `~look`, `~looks`, `~code` | In the metadata: the title, [the looks](#looks) and [the code](#a-pages-code) |
| `~h1` ... `~h6`, `~p`, `~quote`, `~pre`, `~hr` | Blocks: headings, a paragraph, a quotation, text whose lines are kept, a line across |
| `~list`, `~steps`, `~item` | Lists, with stars and with numbers |
| `~table`, `~row`, `~head`, `~cell` | A table |
| `~b`, `~i`, `~u`, `~dim`, `~rev`, `~blink`, `~hide`, `~s` | Inline: text in a style |
| `~link(surf: ...)`, `~img(surf: ...)`, `~span`, `~br` | Inline: a link, a picture, a name for some words, a new line |
| `~form(surf: ...)`, `~input` | A form, and what's in it |

A name that isn't in IDML is no error.  Its content is shown as if it weren't there, until a look for that name says how.

**Inputs.** `~input(type: text, name: who, value: Ann){Your name}`: its `type` is `text` (if it's left out), `check`, `button`
or `hidden`.  The content is its label.  A button with `action: submit` sends its form.

**Forms.** What's in a form is sent as one hash in hylang's own notation, `(hash {:who "Ann"} {:big T})`, to the file its
`surf` names, and what that file answers is the next page.  It takes a server at the host, or the page's own code, which can have the form
instead (`:submit`).  An ordinary file can't answer, and isn't written to: a file that answers says its length is 0, and
one with a length is refused.

---

## Looks

A look says how the elements of one name are shown.  It goes in the metadata:

```
~palette(joke: bright-green)
~look(name: joke, like: quote, space: 1 2, pad: 0 1, ink: joke, edge: line joke)
~look(name: answer, kind: block, text: hidden)
~look(name: answer, when: pressed, text: plain)
```

| Property | Values |
| :------- | :----- |
| `kind` | `block`, `inline`, `none` |
| `ink`, `paper` | A colour |
| `text` | `bold`, `dim`, `italic`, `underline`, `blink`, `reverse`, `hidden`, `strike`; `plain`: none of the outside's |
| `align` | `left`, `centre`, `right` |
| `edge` | `none`, `line`, `double`, `bar`, and a colour |
| `pad`, `space` | Lines and columns, inside the edge and outside it: `1 2`.  A list in a list has no lines outside it |
| `width` | Columns, or a part: `1/2` |
| `flow`, `columns`, `gap`, `share` | How the blocks in it go: `down`, `across`, `grid`, `table`; how many to a row; the room between; how the width's divided |
| `marks` | What's before each block in it: `number`, or a text |
| `lines` | `wrap`, or `kept` as in the file |
| `rule` | A character for a line under it |

* **`like`** starts with all of another element's look.  Without it, a look starts with nothing: `~look(name: quote, edge:
  line)` is no longer a block.
* **`when`** makes it count only sometimes: `narrow` (under 60 columns), `plain` (no colours), `visited`, `chosen`, `pressed`.  An
  element with a `when: pressed` can be pressed, as a button can.
* **Colours**: the terminal's sixteen (`red`, `bright-red` ...), a number (0-255), `"#2e8b57"`, `default`, or a name from a
  palette.  Six names are there already, and can be changed: `ink`, `paper`, `link`, `accent`, `quiet` and `alarm`.  The Hydra shows
  the nearest of its sixteen.
* **`~looks(surf: house.idml)`** takes in the looks of another document of the same host: one file for a whole site.
* A property or a value that's wrong is passed over, and nothing's said.

---

## Pictures

`~img(surf: flag.bmx){A flag: red, gold and blue}` is a **BMX** file, the Commander X16's: a 32-byte header, the colours, and the
rows, with 1, 2, 4 or 8 bits a dot.  `surf` shows those that aren't compressed.

* With 80 columns, those of 1 and 2 bits are shown in the page, black and three more colours for all of them.  With 40, those
  up to 320 dots wide are, with 240 colours.
* One that can't be in the page shows its text, and that opens it, alone on the screen until a key.  `textsurf` always shows the text.
* At most 640 by 480 dots at 1 and 2 bits, 320 by 240 at 4 and 8; 32 to a page.

[`png2bmx.js`](08-emulator.md#the-pc-tools) makes one from a PNG on the PC.  In the emulator, at 115,200 baud, a 2.0A board takes
16 seconds for one of 320 by 240 in 256 colours, and a 1.8D twice that.  From the SD card it's 3 seconds, and 8 on a 1.8D.
A picture of 160 by 96 in 4 colours is 4K.

---

## A page's code

`~code` in the metadata is [hylang](06-languages/hylang.md), run once the page is on the screen:

```
~idml{
  ~metadata{
    ~code{
      (def {count} 0)
      (on :more :press (fn {id data} {do
        (set! {count} (+ count 1))
        (set-value :total count)}))
    }
  }
  ~document{
    ~input(type: button, id: more){Count!}
    You've pressed it ~span(id: total){0} times.
  }
}
```

It asks for events with `on` and ends.  Then each event calls the function that was given for it.  If a program would do something
itself for an event, the function takes its place unless its value is `T`.

| Function | What it does |
| :------- | :----------- |
| `on`, `off`, `signal` | A function for an event; none any more; an event of the page's own |
| `value`, `set-value` | What's in an element, by its `id` or an input's `name` |
| `attr`, `set-attr`, `set-look` | An attribute; a look's property |
| `alert` | Something said in the bottom row |
| `after`, `every`, `cancel` | Timers |
| `await`, `await-any`, `nap`, `start` | Waiting in the middle of the code |
| `grid` | `(grid :select surf)`, `:create`, `:update`, `:delete`, `:submit`: files of the page's own host.  A directory with no `index.idml`, or with `/.` after it, is a page with a link for each name |
| `go`, `surf` | To another page; this one's SURF |
| `idml-read`, `idml-write`, `idml-find`, `idml-text`, `idml-attr` | IDML as lists |

| Events | Of |
| :----- | :- |
| `:press`, `:change`, `:edit`, `:choose`, `:leave`, `:follow`, `:submit` | An element, by its `id` |
| `:over`, `:out`, `:loaded`, `:failed` | In `surf`: the mouse over an element; a picture |
| `:load`, `:unload`, `:scroll`, `:resize`, `:error` | `:page` |
| `:press` | `:keys`: a key the program has no use for |

The code runs in a closed scope ([hylang](06-languages/hylang.md)) of a task of its own, so the keys go on working beside it.
hylang starts with the first page that has code, which takes some 8 seconds in `textsurf` on a 2.0A board, and 15 in `surf`; later
pages' code begins in a second or two.

[page.hl](../hydra-os/romfs/lib/hylang/page.hl) is that scope, and [idml.md](design/idml.md) has every event with its data.

---

## Your own looks and code

Two files of the reader's own, in the shared RAM disk (so keep copies of them on a card):

* **`/sram/grid/looks.idml`**: its `~look`s and `~palette`s are laid over every page's.
* **`/sram/grid/surfer.hl`**: a program in hylang with nothing left out, loaded as `textsurf` or `surf` starts.  Its events come
  from `:surfer`: `:start`, `:open`, `:opened`, `:shown`, `:failed`, `:closed`, `:ask`, `:alert`, `:stopped`, `:looks`, `:key`,
  `:mouse`, `:end`.  `(surfer-say text)` says something in the bottom row, and `(surfer-go surf)` goes to a page.

```
; A history, and F2 for the club's page
(on :surfer :open (fn {source what} {do
  (append-file "/sram/grid/history" (snd what) "\n")
  T}))
(on :surfer :key (fn {source key} {
  if (eq key :f2) (do (surfer-go "/sram/club.idml") NIL) T}))
```

---

## Being a host

Any 9P server is a host.  Four that can be had:

* **`gridhost.js`**, on a PC: several of its folders and files, as a file of settings says ([below](#gridhostjs-a-pcs-files)).
* **Another Hydra.** `exportfs -r /ram/site &` there, with its PC passing 9P on at the grid's port: `hydrapc.js PORT --9p 4743`, or
  in the emulator `run.js -i --9p 4743`.  Then `textsurf localhost` on a second Hydra of the same PC shows it.  The port is
  open to that PC alone unless an address is given (`--9p HOST:4743`), and serves one reader at a time.  `exportfs -n FILE &`
  shows several places, that can only be read unless FILE says more, with the settings below
  ([exportfs](07-tools.md#exportfs-publishing-several-places)).
* **danlang's demonstration site**, on the PC: `dotnet run -- grid/serve.dl` in danlang's folder.  It's at `grid!localhost/`, with
  a clock, notes that visitors write, a guessing game and a form that answers.
* **A program of yours** in danlang, whose `grid` library serves a tree, and answers forms.

What's shared can be read by anyone who can reach the port, and written where the server lets them.  `exportfs -r` lets them write
whatever the Hydra could: share a directory made for it, or use `-n`.

### gridhost.js: a PC's files

```
$ node hydra-os/sim/tools/gridhost.js workshop.txt
workshop.txt: grid!localhost/   for this PC's own programs   (Ctrl-C ends it)
  /           read     C:\source\club
  /in         write    C:\share\in
  /pictures   read     C:\photos\hydra
  /rules.txt  read     C:\docs\rules.txt
```

`workshop.txt` says what's shown, a line for each thing:

```
# what this PC shows on the grid
bind C:/source/club        /            # its index.idml is the host's front page
bind C:/photos/hydra       /pictures
bind C:/docs/rules.txt     /rules.txt   # a file by itself
bind C:/share/in           /in
allow anyone write /in                  # everything else can only be read
```

| Line | What it says |
| :--- | :----------- |
| `bind new old` | The PC's `new`, a file or a folder, is seen at `old`.  The words are in the order `bind` has them on the Hydra.  A `new` that isn't a whole path starts at the settings file's folder |
| `allow who right path` | Who may do what, from `path` down: `read`, `write` or `nothing`.  The longest path that fits counts; with none, it's `read` |
| `listen host:port` | Where it's reached.  Without the line, `localhost` at 4743: this PC's own programs, the PC tool and the emulator among them.  `listen 0.0.0.0` lets other computers in |

* `who` can only be `anyone`.  Any name may be sent with a request, so a name proves nothing; there's no way to log in yet.
* What isn't bound isn't there.  What has the right `nothing` isn't listed, and asked for by its name it's `not found`; and so are
  names that start with a dot, links, and the settings file itself.
* `write` lets visitors make, change, rename and remove what's in a place, but not the bound place itself.
* A word with spaces goes in single quotes.  A mistake in the file stops it before it serves anything, with the line's number.
* The files are as they are when they're read: a change on the PC is there at once.  `--log` prints each request.

> **Note:** what's sent isn't encrypted, and with `0.0.0.0` anyone who can reach the PC can read what's bound.

---

## Safety and limits

A page may come from anyone.  So:

* Its code has no files, devices or commands, and `grid` reaches only the host the page is from.  In a page that's one of the
  Hydra's own files, `grid` doesn't work at all.
* A page from the grid can't use a `file!` SURF, in a link, a form, a picture or its looks.
* A copy of a file is kept only when its reader presses `s`, under the name they give.
* Its looks and pictures from another host aren't fetched, since that host would learn who reads the page.  A picture is, when
  it's chosen.
* Its code is stopped when it runs for too long or takes too much, and by Ctrl-C.

| What | At most |
| :--- | :------ |
| A run of a page's code | 10 seconds, waiting not counted |
| A page's code's memory | 40 KB |
| Its functions and timers | 100 |
| Its uses of `grid` and `go` | 20 until its reader does something |
| `~code` in a page | 8, of 8,174 characters |
| What's typed in an input | 124 characters, in 64 inputs.  A longer value the page itself gives is sent whole, but can't be typed in |
| An attribute that code sets | 250 characters |
| `~looks` in a page | 4 |
| Pictures in a page | 32 |
| A SURF, `grid!` and all | 117 characters |
