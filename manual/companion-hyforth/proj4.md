# Project 4. Your Own Command

> **THIS PROJECT:** Two lessons, after Labs 5 and 6. Manual: sections 11.7, 16.2, 22.2 and 22.3. You need a Hydra with
> an SD card. In HyForth, you'll write a script with arguments, which keeps its lines in a file. Then you'll put it where
> the Hydra finds its commands, and so add a command of your own.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `jot` works as a script, and then as a command. You've answered "Understand it first" | ☐ |
| 2 | Four changes work, the command is kept for good, and "Show it" is ticked | ☐ |

Your script is safe in your own directory. The copy you put in `/bin` isn't, because it goes when the power does.
Question 3 is about that.

### Who does what

One option each. Write yours as a word in a file of your own. The team's `jot` includes the four files, looks at
`1 arg`, and does the right one. Everybody uses a notebook of their own while testing.

| The part | Owner | Tester | Works on |
|---|---|---|---|
| `jot -n`, and what to say when there's no notebook yet | | | |
| `jot -f word` | | | |
| `jot -l` | | | |
| `jot -x`, and the usage line for a wrong option | | | |

### The starting point

`jot` is a notebook. Type `jot` and some words, and it adds a line, with the date and time in front. Type `jot`
by itself, and it shows the notebook, which it keeps in your own directory. Go there with `cd`, and type
this into `jot` with `edit`. Put your own name in the line that starts with `: book`.

<!-- listing samples/forth/jot -->

```text
#!/bin/forth
\ jot - a notebook.  jot words ... adds a line, with the date; jot alone shows them all
lib hydra  lib shell
: book ( -- addr n ) s" /sd/0/bob/notebook" ;
variable out

: open-book ( -- )              \ Ready to write after the last line
  book r/w open-file if drop  book w/o create-file throw  then out !
  out @ file-size throw  out @ reposition-file throw ;
: put ( addr n -- ) out @ write-file throw ;

: add ( -- )                    \ The date, and then each word
  open-book  s" date" sh-out 1- put         \ (Without its line end)
  argc 1 ?do  s"  " put  i arg put  loop
  s" " out @ write-line throw
  out @ close-file throw ;

: show ( -- ) s" book" book setenv  s" cat $book" sh drop ;
: jot ( -- ) argc 1 = if show else add then ;

jot
```

`open-book` is the part to copy for other programs. It opens the file if there is one, makes it if there isn't, and goes to its
end, so that what you write is added.

Try it in its own directory:

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/forth/jot
-->

```session
0:/bob> jot Feed the cat
0:/bob> jot Solder step 4
0:/bob> jot
2026-10-12 09:42:32 Feed the cat
2026-10-12 09:42:34 Solder step 4
```

Then make it a command, by copying it into `/bin`. Now it runs by its name, from any directory:

```text
0:/bob> cp jot /bin/jot
0:/bob> cd /
0:/> jot Buy solder
0:/> jot
```

### Understand it first

1. ✎ What does `argc` leave when you type `jot Feed the cat`? What does it leave when you type just `jot`? How does the
   program use that? What is `0 arg`?

<div class="write l2"></div>

2. ✎ What would happen to the notebook if `open-book` always used `create-file`? What does `write-line` do that `put` doesn't?

<div class="write l2"></div>

3. ✎ You copied the script to `/bin`. Which directory is it really in? Will it be there tomorrow? Where should it
   go, so that it is? Sections 11.7 and 16.2 tell you.

<div class="write l2"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Change |
|---|---|
| ☐ | Keep the command for good. Put it where it will still be after the power's been off |
| ☐ | Say something sensible when there's no notebook yet, in place of the error from `cat`. `open-file` leaves an *ior*, which is 0 only if the file is there |
| ☐ | `jot -n` shows how many entries there are. Use `read-line` and a count, or `wc -l` |
| ☐ | `jot -f word` shows only the entries with that word in them. Use `search`, from `lib string`, or `grep` |
| ☐ | `jot -l` shows only the last five. Use `tail` |
| ☐ | `jot -x` empties the notebook, but only after asking "Are you sure?" |
| ☐ | A wrong option prints a usage line, as the Hydra's own commands do |
| ☐ | My own idea: |

✎ Write your finished script here.

<div class="write l4"></div>

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | It runs by its name, from any directory, after a reset |
| ☐ | Its first comment says what it does, and how to use it |
| ☐ | Someone else has used it without being told how, just from its usage line |

✎ What was the hardest bug, and how did you find it?

<div class="write l4"></div>

<p class="fields">Seen running by <span></span> Date <span class="short"></span></p>

### How it's marked

"How Projects Work", at the start of the projects, has the four rows in full. In each column, circle the number that
you think fits.

| It works (the team) | Your own part | It can be read | You can explain it |
|---|---|---|---|
| 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 |

> **CHALLENGE:** ★ Invent a second command of your own, and write it. Here are some ideas:
>
> * `backup` copies everything in your own directory into a directory named after today's date, which is the first 10
>   letters of what `date` prints.
> * `today` shows the date, the time, and today's lines in your notebook.
> * `count` counts the files in each directory it's given.
