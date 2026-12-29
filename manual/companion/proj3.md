# Project 3. A Round for Two Voices

> **THIS PROJECT:** Two lessons, after Lab 12, and one more for the challenge. Manual: sections 15.4, 15.6 and 15.7.
> You need sound. Use headphones, or the emulator's **Sound** button and **Real time** speed. You'll write music as
> text, in MML, in a score file.

<p class="fields">Name <span></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `frere.mml` is typed in and plays. You've answered "Understand it first", and read "How it's marked" at the end | ☐ |
| 2 | Four of your changes play, every bar adds up, and someone has listened to it all the way through | ☐ |

Keep your work in `/sd/0/work`, or in your own directory if you share a Hydra. End each lesson with Card 10's steps. On
the web emulator, that's **Save card**, and **Load…** next time (section 2.1). Missed a lesson? Your files are where
you left them. Carry on from the first milestone you haven't ticked.

### The starting point

A **round** is a tune that fits with itself. A second voice starts the same tune a little later, and the two
sound well together. Type this into `/sd/0/work/frere.mml`, and play it with `play /sd/0/work/frere.mml`.

<!-- listing samples/frere.mml -->

```text
; frere.mml - Frere Jacques, as a round for two voices
#tempo 120
#title Frere Jacques
A I73 o4 l4 [c d e c]2 [e f g2]2 [g8 a8 g8 f8 e c]2 [c <g> c2]2
B I71 o4 l4 r1 r1 [c d e c]2 [e f g2]2 [g8 a8 g8 f8 e c]2 [c <g> c2]2
```

### Understand it first

1. ✎ Lines `A` and `B` are almost the same. What's different? What does that difference do?

<div class="write l2"></div>

2. ✎ What do these mean: `l4`, `g2`, `g8`, `[c d e c]2`, `<g>`, `r1`?

<div class="write l3"></div>

3. ✎ Each bar of this tune is four beats. Count the beats inside `[g8 a8 g8 f8 e c]`. Is it a whole bar?

<div class="write"></div>

4. ✎ `I73` and `I71` choose the instruments. Which are they? Section 15.4 has the list. Try two others.

<div class="write l2"></div>

### Make it yours

Make at least four of these changes, and tick each one when it works. For the top mark, one of the four should be
an idea of your own. Write it in the last row.

| ☐ | Change |
|---|---|
| ☐ | Add a third voice, on line `C`, starting two bars after the second |
| ☐ | Make it faster, then slower, with `#tempo` |
| ☐ | Put one voice in the left speaker and one in the right, with `p l` and `p r` |
| ☐ | Make the second voice quieter, with `v` |
| ☐ | Add a drum on every beat, on another line. Use `x`, and the list of drums in section 15.4 |
| ☐ | Write out a different round: "Row, Row, Row Your Boat", or "London's Burning" |
| ☐ | Write a tune of your own, at least eight bars, for two voices |
| ☐ | My own idea: |

✎ Write your own tune's lines here.

<div class="write l6"></div>

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Every bar adds up to the same number of beats, in every voice |
| ☐ | The file has a title, and a comment saying what it is |
| ☐ | Someone has listened to it all the way through |
| ☐ | It's saved in `/sd/0/work` |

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

> **CHALLENGE:** ★ Turn your score into a song file with `play -o`. Then write a HyBASIC or hylang program that
> plays it in the background, and prints the words a line at a time, in step with the music. Chapter 24 or 22 has
> what you need. The sample program `jukebox` on the SD card does something like it, in C.
