# Project 5. A Program in the Background

> **THIS PROJECT:** Two lessons, after Labs 4 and 6. Manual: sections 7.5 and 8.3, and Lab 8 for the windows. You
> need a Hydra with an SD card. You'll start an rc script that keeps running while you do other things. Running many
> things at once is what the Hydra-16 is named for.

<p class="fields">Name <span></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `ticker` runs in the background, and you can find it and stop it. You've answered "Understand it first", and read "How it's marked" at the end | ☐ |
| 2 | Four changes work, you've tried two tickers at once, and "Show it" is ticked | ☐ |

Keep your work in `/sd/0/work`, or in your own directory if you share a Hydra. End each lesson with Card 10's steps. On
the web emulator, that's **Save card**, and **Load…** next time (section 2.1). Missed a lesson? Your files are where
you left them. Carry on from the first milestone you haven't ticked. Your script is safe in `/sd/0/work`. Its log,
`/ram/ticker.log`, goes at a reset. That's meant, because the log is only a test.

### The starting point

`ticker` writes the time into a file every five seconds, for ever. Go to your directory with `cd /sd/0/work`, and
type it into `ticker` with `edit`.

<!-- listing samples/ticker -->

```text
#!/bin/rc
# ticker - write the time into a file every five seconds, until it's stopped
while(~ 1 1) {
	date >>/ram/ticker.log
	sleep 5
}
```

A `&` after a command starts it **in the background**. The shell doesn't wait for it, and you get your prompt
back at once.

```text
0:/work> rc ticker &
0:/work> ps
0:/work> cat /ram/ticker.log
0:/work> ls -l /ram
0:/work> cat /ram/ticker.log
```

✎ Copy the line of `ps` that belongs to your ticker. What state is it in? The script runs `date` and `sleep`. So
why is there no task for either of them? Section 7.5 tells you.

<div class="write l3"></div>

Stop it with `kill` and its task number, and check with `ps` that its line has gone.

### Understand it first

1. ✎ While `ticker` runs, you can still type commands. How can one processor do both?

<div class="write l2"></div>

2. ✎ Most of the time, your ticker's task is in the state `sleep`. How much of the processor's time do you think it
   uses? Look at the `cpu` column of `ps` to check. It's in seconds.

<div class="write l2"></div>

3. ✎ What happens to the ticker if you press <kbd>CTRL</kbd>-<kbd>C</kbd> at the prompt? If you reset the Hydra?

<div class="write l2"></div>

### Make it yours

Make at least four of these changes, and tick each one when it works. For the top mark, one of the four should be
an idea of your own. Write it in the last row.

| ☐ | Change |
|---|---|
| ☐ | Take the delay as an argument, so that `ticker 2` ticks every two seconds |
| ☐ | Make it stop by itself after a number of ticks |
| ☐ | Watch it from a second window, as in Lab 8, with `tail /ram/ticker.log` |
| ☐ | Make it record something more interesting each time, like the free space from `df`, or how many tasks are running |
| ☐ | Run two tickers at once, writing to the same file. Do their lines ever get mixed up? |
| ☐ | Write an alarm: `alarm 60 Tea is ready` waits that many seconds, then rings the bell and prints the message |
| ☐ | My own idea: |

✎ What did you find when two tasks wrote to one file? The sample program `chorus`, from section 6.8, is about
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

Your teacher marks a project on these four rows. In each row, circle the box that you think fits your project.

| | 4 | 3 | 2 | 1 |
|---|---|---|---|---|
| **It works** | It does everything you planned, and copes with mistakes and silly input | It does what you planned, when it's used in the normal way | It runs, but with faults | It doesn't run, or it's still the starting listing |
| **It's yours** | Four or more changes, and at least one is your own idea | The changes you chose from the list | One or two small changes | No changes yet |
| **It can be read** | Clear names, comments that say *why*, and a tidy layout. It's built from small pieces, each one tested | A classmate could follow it | It's hard to follow | No comments, and all one lump |
| **You can explain it** | You can explain any line, and say what you'd do differently next time | You can explain how it works overall | You can say what it does, but not how | You can't explain it yet |

> **CHALLENGE:** ★ Run `/sd/0/sample/c/race`. In it, four tasks add to one counter, and lose count. Two tasks can
> both add 1, and the counter only goes up by 1. Explain how, in your own words and with a drawing. Then explain
> what the lock changes.
