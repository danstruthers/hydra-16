# Project 4. Your Own Command

> **THIS PROJECT:** Two lessons, after Labs 5 and 6. Manual: sections 8.11 to 8.13, 9.7 and 14.2. You need a Hydra
> with an SD card. In rc, the shell's language, you'll write a script with arguments, keep it where the shell finds
> it, and so add a command to your Hydra.

<p class="fields">Name <span></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `jot` works as a script, and then as a command. You've answered "Understand it first", and read "How it's marked" at the end | ☐ |
| 2 | Four changes work, the command is kept for good, and "Show it" is ticked | ☐ |

Keep your work in `/sd/0/work`, or in your own directory if you share a Hydra. End each lesson with Card 10's steps. On
the web emulator, that's **Save card**, and **Load…** next time (section 2.1). Missed a lesson? Your files are where
you left them. Carry on from the first milestone you haven't ticked. Your script is safe in `/sd/0/work`. The copy you
put in `/bin` isn't, because it goes when the power does. Question 3 is about that.

### The starting point

`jot` is a notebook. Type `jot` and some words, and it adds a line, with the date and time in front. Type `jot`
by itself, and it shows the notebook, which it keeps in `/sd/0/work`. Make that directory first, if you haven't got one. Then go there with
`cd /sd/0/work`, and type this into `jot` with `edit`.

<!-- listing samples/jot -->

```text
#!/bin/rc
# jot - a notebook.  jot words ... adds a line, with the date; jot alone shows them all
book=/sd/0/work/notebook
if(~ $#* 0) {
	cat $book
	exit
}
echo `{date} $* >>$book
```

Try it as a script:

<!-- session
mkdir /sd/0/work
cd /sd/0/work
!file samples/jot
-->

```session
0:/work> rc jot Feed the cat
0:/work> rc jot Solder step 4
0:/work> rc jot
2026-10-12 09:41:51 Feed the cat
2026-10-12 09:41:52 Solder step 4
```

Then make it a command, by copying it into `/bin`. Now it runs by its name, from any directory:

```text
0:/work> cp jot /bin/jot
0:/work> cd /
/> jot Buy solder
/> jot
```

### Understand it first

1. ✎ What do `$*` and `$#*` stand for? What's `$#*` when you type just `jot`?

<div class="write l2"></div>

2. ✎ What does `` `{date} `` do in the last line? What does `>>` do, and why not `>`?

<div class="write l2"></div>

3. ✎ You copied the script to `/bin`. Which directory is it really in? Will it be there tomorrow? Where should it
   go, so that it is? Sections 9.7 and 14.2 tell you.

<div class="write l2"></div>

### Make it yours

Make at least four of these changes, and tick each one when it works. For the top mark, one of the four should be
an idea of your own. Write it in the last row.

| ☐ | Change |
|---|---|
| ☐ | Keep the command for good. Put it where it will still be after the power's been off |
| ☐ | Say something sensible when there's no notebook yet, in place of the error from `cat` |
| ☐ | `jot -n` shows how many entries there are. Use `wc -l` |
| ☐ | `jot -f word` shows only the entries with that word in them. Use `grep` |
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

Your teacher marks a project on these four rows. In each row, circle the box that you think fits your project.

| | 4 | 3 | 2 | 1 |
|---|---|---|---|---|
| **It works** | It does everything you planned, and copes with mistakes and silly input | It does what you planned, when it's used in the normal way | It runs, but with faults | It doesn't run, or it's still the starting listing |
| **It's yours** | Four or more changes, and at least one is your own idea | The changes you chose from the list | One or two small changes | No changes yet |
| **It can be read** | Clear names, comments that say *why*, and a tidy layout. It's built from small pieces, each one tested | A classmate could follow it | It's hard to follow | No comments, and all one lump |
| **You can explain it** | You can explain any line, and say what you'd do differently next time | You can explain how it works overall | You can say what it does, but not how | You can't explain it yet |

> **CHALLENGE:** ★ Invent a second command of your own, and write it. Here are some ideas:
>
> * `backup` copies everything in `/sd/0/work` into a directory named after today's date.
> * `where` says which directory holds the program for a command.
> * `count` counts the files in each directory it's given.
