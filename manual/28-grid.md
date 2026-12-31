# Chapter 28. The Grid

What if computers had never agreed on one way to show each other pages, and somebody had to invent it today, for
machines like the Hydra? The **grid** is one answer: pages of words, colours and links that a computer this small can
fetch, lay out and show by itself. (The idea grew out of a talk by Dylan Beattie, "The Web That Never Was".) In this
chapter you'll read the grid's pages, and then write your own.

> **IN THIS CHAPTER:** You'll make a page and give it links, colours and boxes; write a program that lives in a page;
> and look at pages that are on another computer. **You need:** Chapter 11 (files) and an editor (`edit`, Chapter 13).
> Sections 28.5, 28.6 and 28.9 to 28.11 also need Chapter 23 (hylang), and section 28.10 leans on Chapter 24. Section
> 28.7 needs a Vera X. Only sections 28.8 and 28.9 need a second computer.

## 28.1 Pages, hosts and links

A **page** is a file of text. Marks in it say which words are a heading, which are a list, and which lead to another
page when you choose them: those are **links**.

A computer that has pages for others to read is a **host**. A page's address says which host has it, and where:

```text
grid!mars/club/jokes.idml
```

That is the page `/club/jokes.idml` on the host `mars`. An address like this is called a **SURF**. The part before the
`!` says how to get the page. It can also be `file`, for a file on your own Hydra:

```text
file!/ram/club.idml
```

The program that shows pages is `textsurf`. It works on any terminal. If you have a Vera X, `surf` does the same with
pictures and a mouse (section 28.7).

You don't need another computer to start. Your own files will do, so let's make a page.

## 28.2 A page of your own

Type this into a file called `/ram/club.idml`, with `edit /ram/club.idml`:

<!-- listing samples/grid/club.idml -->

```text
~idml{
  ~metadata{~title{The Treehouse Club}}
  ~document{
    ~h1{The Treehouse Club}
    We meet every ~b{Saturday}, up the old oak.
    Bring a snack.

    ~h2{Rules}
    ~steps{
      ~item{Share your snack.}
      ~item{Pull the ladder up after you.}
    }
    ~h2{Pages}
    ~list{
      ~item{~link(surf: jokes.idml){Jokes}}
      ~item{~link(surf: guess.idml){A guessing game}}
    }
  }
}
```

Then look at it:

```text
0:/> textsurf /ram/club.idml
```

<figure><img src="figures/grid-club.svg" alt="The club's page in textsurf: a heading, the rules numbered 1 and 2, and a list of two links"><figcaption>Figure 28-1. The Treehouse Club's page, in textsurf.</figcaption></figure>

Don't leave out the `/` in front of `/ram`. A name that doesn't start with one is taken for a host's, so
`textsurf club.idml` would go looking for a computer called `club.idml`.

The marks are a language called **IDML**. There is really only one rule:

```text
~name{what's in it}
```

A `~`, a name, and something in braces: that's an **element**. Elements go inside other elements, and every `{` needs
its `}`. Some elements are told more, in parentheses between the name and the brace, like the link's
`(surf: jokes.idml)`. These are the element's **attributes**: a name, a colon and a value, with commas between if there
are several.

| Element | What it's for |
|---|---|
| `~idml`, `~metadata`, `~document` | The page itself: first what's *about* the page, then what's *on* it |
| `~title` | The page's title, for the top row of the screen. It goes in the metadata |
| `~h1`, `~h2` ... `~h6` | Headings, from the biggest to the smallest |
| `~p` | A paragraph. You don't often need it: an empty line starts a new one too |
| `~b`, `~i`, `~u` | Bold, italic and underlined words |
| `~list`, `~steps` | A list with stars, or with numbers |
| `~item` | One thing in a list |
| `~link` | A link: `surf` says where it goes |
| `~quote` | Somebody else's words |
| `~pre` | Text whose spaces and lines stay as you typed them |
| `~hr{}`, `~br{}` | A line across the page; the start of a new line |

The spaces and line ends you put between things don't matter. The page is laid out afresh to fit whatever screen it's
shown on, so you can space the file so that it's easy to read. If you want a real `~`, `{` or `}` on the page and
`textsurf` takes it for a mark, put a `~` before it: `~~`, `~{` or `~}`.

These are the keys:

| Key | What it does |
|---|---|
| <kbd>TAB</kbd> | Chooses the next link, or button |
| <kbd>RETURN</kbd> | Follows the link, or presses the button |
| The arrow keys, Page Up and Page Down | Move through a long page |
| `b` | Goes back to the page before |
| `r` | Reads the page again: use it after you've changed the file |
| `u` | Goes up, to the list of files that the page is one of (section 28.8) |
| `g` | Goes to a SURF you type |
| `s` | Keeps a copy of the page, or of what a link leads to, in a file |
| `t` | Shows the page's text, marks and all; once more, and it's a page again |
| `/` | Finds a word |
| `?` | Lists all the keys |
| `q` | Leaves |

`textsurf` can also print a page as plain words, which is handy in a pipe or for a quick look. For that, put a `-`
after the page, and a file for it to take orders from. There are no orders in `/dev/null`:

<!-- session-shown
cd /ram
!file samples/grid/club.idml
---
textsurf /ram/club.idml - /dev/null
-->

```text
/ram> textsurf /ram/club.idml - /dev/null

file!/ram/club.idml

The Treehouse Club
==================

We meet every Saturday, up the old oak. Bring a snack.

Rules
-----

1. Share your snack.
2. Pull the ladder up after you.

Pages
-----

* Jokes[1]
* A guessing game[2]
```

The numbers in brackets are the page's links. On the screen, `n` shows them too, and then typing `2` and
<kbd>RETURN</kbd> follows the second one.

> **TRY THIS:** Leave out one of the `}`s, and look at the page again. The bottom row says which element isn't closed
> and which line it's on, and the rest of the screen shows the file as it is, so you can hunt for the mistake.

## 28.3 Links

Press <kbd>TAB</kbd> and then <kbd>RETURN</kbd>, and `textsurf` goes looking for `jokes.idml`, which isn't there yet.
The bottom row says `not found`, and the club's page stays.

The link says only `jokes.idml`, and not the whole SURF. That's because a short SURF is worked out from the page it's
on:

| In a page at `grid!mars/club/index.idml` | Goes to |
|---|---|
| `jokes.idml` | `grid!mars/club/jokes.idml`: beside this page |
| `../news.idml` | `grid!mars/news.idml`: one directory up |
| `/news.idml` | `grid!mars/news.idml`: from the top of the same host |
| `grid!venus/` | Another host |
| `#rules` | A place on this same page |

So links between your own pages should be short. Then you can move all of them to another directory, or to another
computer, and they'll still work.

For the last kind of link, the place needs a name. Any element can have one, called its `id`:

```text
~h2(id: rules){Rules}
```

Now `~link(surf: #rules){our rules}` goes to that heading, and `~link(surf: club.idml#rules){our rules}` goes there
from another page.

## 28.4 Colours and boxes

Here's the jokes page. Put it in `/ram/jokes.idml`:

<!-- listing samples/grid/jokes.idml -->

```text
~idml{
  ~metadata{
    ~title{Jokes}
    ~palette(joke: bright-green)
    ~look(name: joke, like: quote, space: 1 2, pad: 0 1,
      ink: joke, edge: line joke)
    ~look(name: answer, kind: block, text: hidden)
    ~look(name: answer, when: pressed, text: plain)
    ~look(name: answer, when: chosen, text: reverse)
  }
  ~document{
    ~h1{Jokes}
    ~joke{Why did the Hydra never get lonely?
      ~answer{It had fifteen friends in its head.}}
    ~joke{What do you call a snake on a circuit board?
      ~answer{A bus.}}
    ~link(surf: club.idml){Back to the club}
  }
}
```

<figure><img src="figures/grid-jokes.svg" alt="The jokes page in textsurf: two green boxes, each with a riddle; the first has its answer, and the second an empty line"><figcaption>Figure 28-2. The jokes page, with the first answer pressed. The other is there, but hidden.</figcaption></figure>

There's no `~joke` or `~answer` in IDML. They're elements that this page made up, and its **looks** say how to show
them. A look goes in the metadata. It has the element's name and then a list of properties:

| Property | What it says |
|---|---|
| `like` | Start with everything another element has: `like: quote` |
| `kind` | `block` for a thing on lines of its own, `inline` for words in a line |
| `ink`, `paper` | The colour of the letters, and of what's behind them |
| `text` | `bold`, `underline`, `reverse`, `hidden` and others, or `plain` for none |
| `edge` | A `line`, a `double` line, or a `bar` down the left side; after it, its colour |
| `pad` | Empty room inside the edge: so many lines, so many columns |
| `space` | Empty room outside it, the same way |
| `align` | `left`, `centre` or `right` |
| `width` | So many columns, or a part of the page: `1/2` |
| `marks` | What to put before each thing in it: `number`, or a text such as `"-> "` |

There are sixteen colours: `black`, `red`, `green`, `yellow`, `blue`, `magenta`, `cyan`, `white`, and each of them with
`bright-` in front.

You could write `bright-green` in every look that needs it. It's better to give the colour a name of your own for what
it's *for*, with `~palette`. This page has `~palette(joke: bright-green)`. To make every joke purple, you change one
word. Six names are there from the start: `ink` and `paper` for the page, `link` for links, `accent` for headings,
`quiet` for small print, and `alarm` for warnings. You can change those too.

You can give IDML's own elements another look, in the same way. `~look(name: h1, like: h1, align: centre)` puts all the
big headings in the middle. The `like: h1` matters: without it, the new look would start from nothing, and your heading
would be plain words again.

The last two looks have a `when`. They count only some of the time:

* `when: pressed`: after you've pressed it. An element with such a look can be chosen and pressed like a button. So
  <kbd>TAB</kbd> to an answer, press <kbd>RETURN</kbd>, and it's no longer hidden. Press it again, and it is.
* `when: chosen`: while it's the one that <kbd>RETURN</kbd> would act on.
* `when: visited`: a link you've followed already.
* `when: narrow`: if there are fewer than 60 columns.
* `when: plain`: if the screen has no colours.

> **NOTE:** If you spell a property or a colour wrong, nothing complains. That look just doesn't happen. So if a page
> comes out plain, check the spelling first.

> **TRY THIS:** Give the club's page a look for `h2`, and a `~notice` of your own: yellow, with a double edge, half as
> wide as the page.

## 28.5 A page with a program in it

A page can have a program. It's written in hylang (Chapter 23), and it goes in the metadata, in a `~code`. This is
`count.idml`:

<!-- listing samples/grid/count.idml -->

```text
~idml{
  ~metadata{
    ~title{A counter}
    ~code{
      (def {count} 0)
      (on :more :press (fn {id data} {do
        (set! {count} (+ count 1))
        (set-value :total count)}))
    }
  }
  ~document{
    ~h1{A counter}
    ~input(type: button, id: more){Count!}

    You've pressed it ~span(id: total){0} times.
  }
}
```

Most programs start at the top, run to the end, and stop. A page's program can't do that, because it doesn't know when
you'll press the button, or if you will. So, like the egg timer of section 24.9, it says what it would *like* to know,
and then ends:

```text
(on :more :press (fn {id data} { ... }))
```

Read it as: "**on** the button called `more`, when there's a **press**, call this function." A press is an **event**:
something that happens, at a time the program didn't choose. The first argument is an `id`, the name of an element,
with a colon before it to make it an atom. The second is the kind of event. The third is a function, called a
**handler**, and it's called each time the event comes. It gets two arguments: the `id` of the element it happened to,
and whatever there is to know about it. For a press, that's nothing (`NIL`). A page has `on` from the start, without
`(use "events")`, and it needs no `run-events`: `textsurf` does the waiting.

`set-value` puts something new in an element. Here that's `~span(id: total){0}`. A `~span` does nothing by itself: it's
only a way to give some words a name.

Let's press the button twice, by order. Each line of the file is one order, and `1` means "act on number 1":

<!-- session-shown
cd /ram
!file samples/grid/count.idml
echo 1 >orders
echo 1 >>orders
---
textsurf /ram/count.idml - orders
-->

```text
/ram> textsurf /ram/count.idml - orders

file!/ram/count.idml

A counter
=========

<Count!>[1]

You've pressed it 0 times.


> 1

file!/ram/count.idml

A counter
=========

<Count!>[1]

You've pressed it 1 times.


> 1

file!/ram/count.idml

A counter
=========

<Count!>[1]

You've pressed it 2 times.
```

These are the events that pages use most:

| Event | When it comes | What the handler gets |
|---|---|---|
| `:press` | A button is pressed | `NIL` |
| `:change` | An input has something new in it | The text; `T` or `NIL` for one that is ticked |
| `:follow` | A link is about to be followed | Its SURF |
| `:submit` | A form is about to be sent (section 28.9) | A hash of what's in its inputs |
| `:choose`, `:leave` | <kbd>TAB</kbd> has come to it, or gone from it | `NIL` |

For some events, `textsurf` would do something by itself: follow the link, or send the form. If there's a handler, it
does that only when the handler's value is `T`. So a page can say no.

Time can be an event as well. This is `clock.idml`:

<!-- listing samples/grid/clock.idml -->

```text
~idml{
  ~metadata{
    ~title{The time}
    ~code{
      (fun {show} {set-value :now (date)})
      (show)
      (every 1 (fn {} {show}))
    }
  }
  ~document{
    It's ~b(id: now){...}
  }
}
```

`(every 1 f)` calls the function `f` once a second, until you leave the page. `(after 10 f)` calls it once, in ten
seconds.

> **HOW IT WORKS:** You'll notice a wait of some seconds before the first page with a program comes alive. That's
> hylang starting up, in a task of its own beside `textsurf`. It stays there, so the next page is quicker. And since
> it's another task, the keys go on working even when a page's program is stuck: <kbd>CTRL</kbd>-<kbd>C</kbd> stops it,
> and the page stays.

## 28.6 The guessing game

Chapter 27 has one game in three languages. Here it is once more, as a page. Call it `guess.idml`:

<!-- listing samples/grid/guess.idml -->

```text
~idml{
  ~metadata{
    ~title{Guess the number}
    ~code{
      (def {secret} (+ 1 (random 100)))
      (def {tries} 0)

      (fun {say text} {set-value :answer text})

      (fun {judge guess} {cond
        {(not (num? guess)) (say "That isn't a number.")}
        {(< guess secret) (say "Too small.")}
        {(> guess secret) (say "Too big.")}
        {T (say (format "Right! You took {} guesses." tries))}})

      (on :guess :change (fn {id text} {do
        (set! {tries} (+ tries 1))
        (judge (try (val text) NIL))
        (set-value :guess "")}))
    }
  }
  ~document{
    ~h1{Guess the number}
    I'm thinking of a number from 1 to 100.

    ~input(name: guess){Your guess}

    ~b(id: answer){Type it, and press RETURN.}
  }
}
```

<figure><img src="figures/grid-guess.svg" alt="The guessing game in textsurf: a place to type a guess, and under it the answer to the last one"><figcaption>Figure 28-3. The guessing game, after one guess.</figcaption></figure>

`~input(name: guess){Your guess}` is a place to type in. <kbd>TAB</kbd> to it, press <kbd>RETURN</kbd>, type your
guess, and press <kbd>RETURN</kbd> again. That makes a `:change`, and the handler gets what you typed.

Compare it with the hylang version in section 27.3. There, a loop asks, waits, judges, and goes round again. Here,
there's no loop, and nothing waits. The program only knows what to do *when* there's a guess, and it's your typing that
makes it go round.

There are four kinds of `~input`:

| `type` | What it is |
|---|---|
| `text` | A place to type in. It's what you get if you don't say |
| `check` | A box to tick, `[x]` or `[ ]` |
| `button` | Something to press |
| `hidden` | Not shown at all: for something a form should send by itself |

`(value :guess)` tells a program what is in an input now, and `set-value` changes that.

If something goes wrong in a page's program, the bottom row says so: `The page says:` and then hylang's message. When
you're hunting for a mistake, `(alert x)` shows you what `x` is, in the same place.

> **TRY THIS:** Let the page say how many guesses you've had so far. Then add a button for a new game.

## 28.7 Pictures and the mouse

With a Vera X, use `surf` on its screen:

```text
0:/> surf /ram/jokes.idml
```

<figure><img src="figures/grid-surf.png" alt="The jokes page in surf on the Vera X's screen, with one answer shown"><figcaption>Figure 28-4. The same jokes in surf, with one answer pressed.</figcaption></figure>

It has `textsurf`'s keys. You can also click on links, buttons, inputs and anywhere in a box that can be pressed, and
turn the mouse's wheel to move through the page. `m` changes to big letters (40 columns by 30 lines), and back.

And it shows pictures. They're **BMX** files, the kind that the Commander X16 uses. The first bytes of one say how big
it is and how many colours it has, then come the colours, and then the dots, row by row. That's simple enough to make
with a program. This one is `flag.hl`:

<!-- listing samples/grid/flag.hl -->

```text
; flag.hl - the club's flag, a picture: a BMX file, 160 dots by 96

(fun {same n byte} {map (fn {i} {byte}) (range n)})

(def {file} (open "/ram/flag.bmx" :write))

; The header, 32 bytes: "BMX", then what kind of picture it is
(write-bytes file {66 77 88 1 2 1 160 0 96 0 4 0 40 0 0 0})
(write-bytes file (same 16 0))

; The four colours, 2 bytes each: black, red, gold, blue
(write-bytes file {0 0 0 15 192 15 78 2})

; The rows: 4 dots to a byte, so 40 bytes each
(dotimes {y 96} (do
  =(n (truncate (/ (min y (- 95 y)) 2)))
  =(stripe (if (< y 48) 170 255))
  (write-bytes file (join (same n 85) (same (- 40 n) stripe)))))

(close file)
```

Every dot is 2 bits here, so it's one of four colours, and four dots fit in a byte. 85 is 01010101 in binary: four dots
of colour 1. The other two stripes are 170 and 255, for colours 2 and 3.

<!-- session --rtc
cd /ram
!file samples/grid/flag.hl
-->

```session
/ram> hylang flag.hl
/ram> ls -l flag.bmx
--rw-rw-rw- fr     3880 2026-10-12 09:42 flag.bmx
```

And this is the page for it, `flag.idml`:

<!-- listing samples/grid/flag.idml -->

```text
~idml{
  ~metadata{~title{Our flag}}
  ~document{
    ~h1{Our flag}
    ~img(surf: flag.bmx){A flag: red, gold and blue}

    It flies from the top of the oak.
  }
}
```

<figure><img src="figures/grid-flag.png" alt="The flag's page in surf: a flag with a red triangle at the left, gold above and blue below"><figcaption>Figure 28-5. The club's flag.</figcaption></figure>

What's in the braces of an `~img` is shown when the picture can't be. So say what's in the picture there: `textsurf`
always shows the words, and somebody who can't see the picture will be glad of them too.

To use a picture from your PC, save it as a PNG and turn it into a BMX file there, with a tool that comes with HydraOS
(Appendix H):

```text
node hydra-os/pc/png2bmx.js cat.png cat.bmx --bpp 2 --width 320
```

`--bpp` is the bits for each dot: 1 or 2 bits (2 or 4 colours) can be shown in the page with small letters or big ones.
With 4 or 8 bits (16 or 256 colours), it's shown in the page only with big letters. With small ones, choose its words
to see it by itself. (With big letters, a picture more than 320 dots wide is shown by itself too.)

### The gallery

The sample card has pages of pictures to look at:

```text
0:/> surf /sd/0/pages/gallery
```

<figure><img src="figures/grid-gallery.png" alt="The gallery in surf: six small pictures, of a planet, a sunset, a city, six balls, a cloud among the stars and a hydra"><figcaption>Figure 28-6. The gallery. Six pictures, one set of four colours.</figcaption></figure>

Click on a picture for its page. In small letters that shows it in four colours. Press `m`, and the same page shows it
in
240. Another page has one picture four times, with 1, 2, 4 and 8 bits a dot, and a third has some that fill the screen.
All of them were drawn by a program, with nothing but arithmetic.

The pages of the card's IDML tour, in `/sd/0/pages`, show everything else that a page can do. `textsurf /sd/0/pages`
opens them on any terminal, and `t` shows how each was written.

## 28.8 Other computers' pages

So far, every page has come from your own files. To get one from another computer, the Hydra needs help, because it has
no network of its own. The PC does the fetching, down the same serial cable as `/pc`. With a real Hydra, the PC tool
(section 6.2) does it, with nothing to turn on. With the terminal emulator, add `--grid`:

```text
node hydra-os/sim/run.js -i --grid
```

The grid is then a directory, `/grid`. In it there's a name for every host, but `ls /grid` lists only the ones you've
used: you have to know a host's name. The host `mars` is `/grid/mars`, and its files are under that. So everything you
know about files works on the grid. You can `ls` a host, `cat` a page, or `cp` one to your card.

**Being a host.** A host needs no special program either. It's a computer that lets others see some of its files, and
`exportfs` (section 11.10) does just that. You can try it with two emulators on one PC, each in its own terminal
window.

Start the first Hydra, the host, like this. 4743 is the number of the **port**, the door that the grid knocks on:

```text
node hydra-os/sim/run.js -i --9p 4743
```

On it, put the club's pages in a directory called `/ram/site`, and share that:

```text
0:/> mkdir /ram/site
0:/> cp /ram/club.idml /ram/jokes.idml /ram/guess.idml /ram/site
0:/> exportfs -r /ram/site &
```

Start the second Hydra with `--grid`. The host is on the same PC, and every PC calls itself `localhost`:

```text
0:/> ls /grid/localhost
club.idml
jokes.idml
guess.idml
0:/> textsurf localhost/club.idml - /dev/null

grid!localhost/club.idml

The Treehouse Club
==================

We meet every Saturday, up the old oak. Bring a snack.
```

... and the rest of the page, as before. In `textsurf` itself, `g` and `grid!localhost/club.idml` go there too.

The two Hydras could be real ones, each on a PC. For the host, the PC tool has the same `--9p` option. By itself, that
lets in only programs on the same PC; Appendix H says how to let in others.

> **CAUTION:** Whoever can reach the port can read what you share, and change it too. Share a directory made for it,
> never the whole of `/`.

### A host's files

If you go to a directory, you get its page `index.idml`, or a list of its files if there isn't one. Put a dot after the
directory, and you always get the list.

Here's a host with a directory called `guests` in it. The file `/ram/cmds` has two orders for `textsurf`: `u`, to go
up, and `s 3 /ram/hello.idml`, to keep a copy of file 3:

<!-- session-shown --grid
echo u >/ram/cmds
echo s 3 /ram/hello.idml >>/ram/cmds
---
textsurf localhost/guests/. - /ram/cmds
-->

```text
0:/> textsurf localhost/guests/. - /ram/cmds

grid!localhost/guests/.

localhost/guests
================

../[1]
1.txt[2]                                   17  2026-10-03


> u

grid!localhost/.  (b: back)

localhost
=========

guests/[1]                                     2026-10-03
guests.idml[2]                            660  2026-10-03
hello.idml[3]                             102  2026-10-03


> s 3 /ram/hello.idml
* Kept: /ram/hello.idml, 102 bytes
```

Each file has its size and its date beside it, and `../` leads to the directory above. Three keys take you through a
host's files, just as you'd go through the folders on a PC:

* <kbd>RETURN</kbd> opens the one you've chosen: a directory, a page, or a file of plain text, such as `.txt`, `.hl` or
  `.bas`. `surf` shows a picture (`.bmx`) too.
* `u` goes up, to the directory above. From a page, it goes to the files beside it.
* `s` keeps a copy in a file of your own. It asks what to call it, and puts the file's name there for you: press
  <kbd>RETURN</kbd> to keep that name. A song, a program or a picture can be fetched like this, though `textsurf` can't show it.


### Being a host with only a PC

A PC can be a host by itself, with a tool that comes with HydraOS. First write down what you want to show, in a file
such as `site.txt`:

```text
# what this PC shows on the grid
bind C:/club       /
bind C:/photos     /pictures
bind C:/letterbox  /letters
allow anyone write /letters
```

You know `bind` from section 11.6: it makes the first thing appear at the second place. Here the first is a folder on
the PC, and the second is where visitors find it. `allow` says what they may do. If there's no `allow` for a place,
they can read what's there and change nothing. The other words are `read`, and `nothing`, for something in a folder
that nobody should see.

```text
node hydra-os/pc/gridhost.js site.txt
```

It says what it shows and where. Then `textsurf localhost/.`, on a Hydra whose PC tool runs on that same PC, shows the
lot. Only that PC's own programs can visit, until you add the line `listen 0.0.0.0`: that lets in every computer that
can reach this one.

A Hydra can do the same with its own files: `exportfs -n /ram/site.txt &`, in place of `-r`. Its `bind` lines name the
Hydra's own directories, such as `/sd/0/club`. That's safer than `-r`, because nobody can change anything unless an
`allow` line says so.

> **CAUTION:** What you send over the grid isn't secret, and neither is a page's address. Don't put anything on a host
> that you wouldn't pin to a notice board.

## 28.9 A guest book

A **form** is a group of inputs that go together. This page has one, for visitors to write in a guest book:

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

It has to be on a host, because its program uses `grid`, which asks the page's own host for things. (It can't use your
own files: section 28.12 says why.) Put it in the first Hydra's `/ram/site`, make a directory `/ram/site/guests` there,
and then on the second Hydra:

```text
0:/> textsurf localhost/guests.idml
```

Write a note, and press **Sign it**. Then look in `/ram/site/guests` on the first Hydra. There's a new file, with your
note in it.

`grid` takes a verb, a SURF, and sometimes something to send:

| Form | What it does |
|---|---|
| `(grid :select surf)` | Reads a file. For a directory, you get a page with a link for each name in it, and nothing else |
| `(grid :create surf text)` | Makes a new file |
| `(grid :update surf text)` | Writes a file that's already there |
| `(grid :delete surf)` | Removes a file |
| `(grid :submit surf data)` | Sends something, and reads the answer, if the host has a program there |

The function `names` reads the directory `guests/`. It gets a page, which is a string full of marks. `idml-read` turns
that into lists: an element is a list of its name as an atom, its attributes, and what's in it. `idml-find` picks out
all the links, and `idml-text` gives the words in one. So `map` makes a list of the notes' names.

`note` goes the other way. `[:p NIL "Hello"]` is the element `~p{Hello}`, with no attributes. `set-value` takes a list
of such elements, and there's your book.

It would be easy to put a visitor's note in the page as a string of IDML, but then a note with a `~link` in it would
become a real link, and a visitor could change your page. In a list, a string is only ever words. Remember that when
you write programs for other people to type into.

Without a handler for `:submit`, a form is sent to the SURF in its own `surf` attribute, and the answer becomes the
next page. That needs a program there to answer it. An ordinary file can't, and `textsurf` says so and leaves it alone.

## 28.10 A page that asks one thing after another

The guest book is one page, and its host only keeps files. Some things need more than that: the host asks something,
you answer, and what it asks next depends on your answer. That's a conversation, and each turn of it is a new page.

With the library `talk`, a conversation is one function, written as if the reader were sitting next to you. This is the
door of the treehouse, `door.hl`. It isn't a page. It's a program that the host runs:

<!-- listing samples/grid/door.hl -->

```text
; door.hl - the treehouse's door: a page that asks one thing after another
(use "talk")
(def {key-file} "/ram/door.key")
(if (not (exists? key-file)) (write-file key-file (new-key)))

(fun {right? word} {eq (str-lower word) "acorn"})

(def {door} (grid-talk {
  (fun {ask-for what} {hash-get (ask [
    [:h1 NIL "The treehouse door"]
    [:form NIL
      [:input {{:name "said"}} what]
      {:input {{:type "button"} {:action "submit"}} "Knock"}]]) :said})
  (fun {talk} {do
    =(name (ask-for "Your name"))
    =(word (ask-for (+ "The password, " name)))
    (while (not (right? word))
      =(word (ask-for "Wrong! Try again")))
    [[:h1 NIL "Come in!"] [:p NIL "Mind your head, " name "."]]})
  } (read-file key-file) {right?}))

(answer "door.idml" door)
(run-events)
```

* `(ask page)` sends a page, a list of elements like the guest book's, and waits. Its value is a hash of what the
  reader put in the form's inputs. `ask-for` asks for one thing, and takes it out of the hash.
* `talk` is the conversation: ask for a name, then for the password, and go on asking until it's right. Its own value
  is the last page.
* `grid-talk` makes a function out of all that, and `answer` (section 24.10) puts it in the tree, as
  `/dev/ask/door.idml`.

Let's knock. The file of orders types a name and presses the button, and then does the same with the password:

<!-- session-shown
cd /ram
!file samples/grid/door.hl
echo '1 Ann' >orders
echo 2 >>orders
echo '1 Acorn' >>orders
echo 2 >>orders
---
hylang door.hl &
!wait 30
textsurf /dev/ask/door.idml - orders
-->

```text
/ram> hylang door.hl &
/ram> textsurf /dev/ask/door.idml - orders

file!/dev/ask/door.idml

The treehouse door
==================

Your name: [][1]
<Knock>[2]


> 1 Ann

file!/dev/ask/door.idml

The treehouse door
==================

Your name: [Ann][1]
<Knock>[2]


> 2

file!/dev/ask/door.idml  (b: back)

The treehouse door
==================

The password, Ann: [][1]
<Knock>[2]


> 1 Acorn

file!/dev/ask/door.idml  (b: back)

The treehouse door
==================

The password, Ann: [Acorn][1]
<Knock>[2]


> 2

file!/dev/ask/door.idml  (b: back)

Come in!
========

Mind your head, Ann.
```

`talk` looks as if it sits there waiting for you. It doesn't. A host may have a hundred readers, and most of them go
away in the middle without saying so. So the host keeps nothing. When `ask` sends a page, the rest of the run is frozen
(section 24.14), sealed with the key (section 24.15), and sent along in the page, in a hidden input. When your answer
comes back, the rest comes with it, and goes on from there. You can look at it with `cat /dev/ask/door.idml`.

That has some pleasant effects. You can press `b` to go back a page and answer differently. You can leave a page open,
turn the host off and on again, and then answer (if the key is in a file on the card, and not in `/ram` as it is here).
And because of the seal, nobody can change the rest of the run so that it starts after the password.

But a seal hides nothing. Whoever reads the page's text can read what `talk` has still to do, and the names it knows.
That's why the password isn't in there. `right?` is a function of the program's own, given to the conversation in the
list at the end, and in the page there's only its name. The code in the conversation runs in a closed scope (section
24.13), so it can use most of hylang, but no files and no devices, except through a function that you give it like
this.

To let others knock, share the directory: `exportfs -r /dev/ask &`. Then the door is `localhost/door.idml` for the
second Hydra of section 28.8.

> **TRY THIS:** Give each friend a password of their own. Then let `right?` count the wrong ones, and after three, let
> `talk` end with a page that says "Go away!"

## 28.11 Your own looks, and your own code

You don't have to like how a page looks. If there's a file `/sram/grid/looks.idml`, its looks come after the page's
own, and so they win:

<!-- listing samples/grid/looks.idml -->

```text
~metadata{
  ~palette(accent: bright-magenta)
  ~look(name: h1, like: h1, align: centre, rule: *)
}
```

<!-- session-shown
cd /ram
!file samples/grid/looks.idml
!file samples/grid/club.idml
mkdir /sram/grid
cp looks.idml /sram/grid
---
textsurf /ram/club.idml - /dev/null
-->

```text
/ram> textsurf /ram/club.idml - /dev/null

file!/ram/club.idml

                             The Treehouse Club
                             ******************

We meet every Saturday, up the old oak. Bring a snack.

Rules
-----

1. Share your snack.
2. Pull the ladder up after you.

Pages
-----

* Jokes[1]
* A guessing game[2]
```

And you can go further: `/sram/grid/surfer.hl` is a program of your own, in hylang, that runs beside `textsurf` and
`surf`. It gets events from the reader itself, whose name is `:surfer`:

<!-- listing samples/grid/surfer.hl -->

```text
; surfer.hl - my own code, for textsurf and surf

; Every page I open, in a list
(on :surfer :open (fn {source what} {do
  (append-file "/sram/grid/history" (snd what) "\n")
  T}))

; F2 goes to the club, from anywhere
(on :surfer :key (fn {source key} {
  if (eq key :f2) (do (surfer-go "/sram/club.idml") NIL) T}))
```

`:open` comes before any page is fetched, and `what` is a list of a verb and the SURF. `:key` comes for every key. Both
of these handlers end in `T`, for "now do what you'd do anyway".

`/sram` is a RAM disk, so all this is gone when the Hydra is turned off. Keep the files on your card and copy them when
you need them, with a script perhaps (section 10.13):

```text
mkdir -p /sram/grid
cp /sd/0/grid/* /sram/grid
```

## 28.12 What a page can't do

A page may come from somebody you've never met, and its program runs on your Hydra. So it's kept in a small room with
the door closed, a closed scope (section 24.13):

* It can't see your files, start a command, or use a device. Those words of hylang aren't there for it.
* It can ask for things only from the host it came from. So a page can't look at your files and send them to someone.
* A page from the grid can't have a link to your own files either (`file!`).
* It has 10 seconds for each thing it does and 40K of memory. If it wants more, it's stopped.
* It can't ask its host for things more than 20 times in a row without you doing something.

Your own `surfer.hl` has none of these limits. It's your program.

If something doesn't work:

| What you see | What it means |
|---|---|
| `not found` | The host is there, but the page isn't |
| `no such device` | There's no such host, or it isn't sharing anything. Did you forget the `/` in front of `/ram`? |
| `i/o error` | The PC tool isn't running, the emulator has no `--grid`, or the host stopped answering |
| `line 5: ~h1{ isn't closed` | There's a `}` missing. The line is where the element starts |
| `The page says: Unbound Symbol ...` | The page's program uses a word that pages haven't got, or it's spelt wrong |
| `A page may ask only the host it's from` | `grid` was used for another host, or in a page that is one of your own files |
| `it's too long` | The page's address is. A whole SURF, `grid!` and all, can have 117 characters |

There are more elements, properties and events than fit in this chapter. The *Technical Reference* has them all.

> **TRY THIS:** Make a site about something you know a lot about: three pages or more, linked together, with one file
> of looks for all of them. A page takes in the looks of another with `~looks(surf: house.idml)` in its metadata.
