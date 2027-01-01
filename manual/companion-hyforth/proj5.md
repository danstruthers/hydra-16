# Project 5. A Program in the Background

> **THIS PROJECT:** Two lessons, after Labs 4 and 6. Manual: sections 9.5 and 10.3, and Lab 8 for the windows. You
> need a Hydra with an SD card. You'll start a HyForth script that keeps running while you do other things. Running many
> things at once is what the Hydra-16 is named for.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `ticker` runs in the background, and you can find it and stop it. You've answered "Understand it first" | ☐ |
| 2 | Four changes work, you've tried two tickers at once, and "Show it" is ticked | ☐ |

Your script is safe in your own directory. Its log, `/ram/ticker.log`, goes at a reset. That's meant, because the log
is only a test.

### Who does what

Each of you writes a background script of your own, with a log file of its own. Then run them all at once. `ps` has
room for all four. Say which seat started each one, because a `kill` with the wrong number stops somebody else's.

| The part | Owner | Tester | Works on |
|---|---|---|---|
| `ticker`, with its delay as an argument, and a last tick | | | |
| A script that records something about the disks | | | |
| A script that records something about the tasks | | | |
| `alarm` | | | |

### The starting point

`ticker` writes the time into a file every five seconds, for ever. Go to your own directory, and
type it into `ticker` with `edit`.

<!-- listing samples/forth/ticker -->

```text
#!/bin/forth
\ ticker - write the time into a file every five seconds, until it's stopped
lib hydra  lib facility
: tick ( -- ) s" date >>/ram/ticker.log" sh drop ;
: ticker ( -- ) begin tick 5000 ms again ;

ticker
```

`tick` runs a command line, and `>>` adds what it prints to the end of the file. `ms` waits, for a number of milliseconds.

A `&` after a command starts it **in the background**. The shell doesn't wait for it, and you get your prompt
back at once.

```text
0:/bob> ticker &
0:/bob> ps
0:/bob> cat /ram/ticker.log
0:/bob> ls -l /ram
0:/bob> cat /ram/ticker.log
```

✎ Copy the line of `ps` that belongs to your ticker. What name does it have, and why? What state is it in? What is it
waiting for?

<div class="write l3"></div>

Stop it with `kill` and its task number, and check with `ps` that its line has gone.

> **CAUTION:** Don't stop it with `slay forth`. That stops *every* HyForth on the Hydra, and your shell is one of them.
> So is the shell at the other seat.

### Understand it first

1. ✎ While `ticker` runs, you can still type commands. How can one processor do both?

<div class="write l2"></div>

2. ✎ Most of the time, your ticker's task is in the state `sleep`. How much of the processor's time do you think it
   uses? Look at the `cpu` column of `ps` to check. It's in seconds.

<div class="write l2"></div>

3. ✎ What happens to the ticker if you press <kbd>CTRL</kbd>-<kbd>C</kbd> at the prompt? If you reset the Hydra?

<div class="write l2"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Change |
|---|---|
| ☐ | Take the delay as an argument, so that `ticker 2` ticks every two seconds. Use `1 arg`, and make a number of it as `ask-number` does in Lab 20 |
| ☐ | Make it stop by itself after a number of ticks |
| ☐ | Watch it from a second window, as in Lab 8, with `tail /ram/ticker.log` |
| ☐ | Make it record something more interesting each time, like the free space from `df`, or how many tasks are running. Any command line can go in `tick` |
| ☐ | Run two tickers at once, writing to the same file. Do their lines ever get mixed up? |
| ☐ | Write an alarm: `alarm 60 Tea is ready` waits that many seconds, then rings the bell with `beep`, and prints the message |
| ☐ | My own idea: |

✎ What did you find when two tasks wrote to one file? The sample program `chorus`, from section 8.8, is about
exactly this.

<div class="write l4"></div>

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | You can start it, find it with `ps`, and stop it, without looking anything up |
| ☐ | It doesn't fill the disk if it's left running. How do you know? |
| ☐ | You can explain to someone what `&` does, and what a task is |

✎ What was the hardest bug, and how did you find it?

<div class="write l4"></div>

<p class="fields">Seen running by <span></span> Date <span class="short"></span></p>

### How it's marked

"How Projects Work", at the start of the projects, has the four rows in full. In each column, circle the number that
you think fits.

| It works (the team) | Your own part | It can be read | You can explain it |
|---|---|---|---|
| 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 |

> **CHALLENGE:** ★ Run `/sd/0/sample/c/race`. In it, four tasks add to one counter, and lose count. Two tasks can
> both add 1, and the counter only goes up by 1. Explain how, in your own words and with a drawing. Then explain
> what the lock changes.
