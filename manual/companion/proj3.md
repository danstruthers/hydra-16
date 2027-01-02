# Project 3. A Round for Two Voices

> **THIS PROJECT:** Two lessons, after Lab 12, and one more for the challenge. Manual: sections 17.4, 17.6 and 17.7.
> You need sound. Use headphones, or the emulator's **Sound** button and **Real time** speed. You'll write music as
> text, in MML, in a score file.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `frere.mml` is typed in and plays. You've answered "Understand it first" | ☐ |
| 2 | Four of your changes play, every bar adds up, and someone has listened to it all the way through | ☐ |

### Who does what

One voice each. A round has room for four. Each of you writes a voice as a file with one line in it, and `cat` joins
them under the `#tempo` line. Test your own voice alone before you join it to the others.

| The part | Owner | Tester | Works on |
|---|---|---|---|
| Voice A: the tune, and `#tempo` and `#title` | | | |
| Voice B: the same tune, two bars later | | | |
| Voice C: a third voice, two bars after that | | | |
| Voice D: the drums, or a low part | | | |

### The starting point

A **round** is a tune that fits with itself. A second voice starts the same tune a little later, and the two
sound well together. In your own directory, type this into `frere.mml`, and play it with `play frere.mml`.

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

4. ✎ `I73` and `I71` choose the instruments. Which are they? Section 17.4 has the list. Try two others.

<div class="write l2"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Change |
|---|---|
| ☐ | Add a third voice, on line `C`, starting two bars after the second |
| ☐ | Make it faster, then slower, with `#tempo` |
| ☐ | Put one voice in the left speaker and one in the right, with `p l` and `p r` |
| ☐ | Make the second voice quieter, with `v` |
| ☐ | Add a drum on every beat, on another line. Use `x`, and the list of drums in section 17.4 |
| ☐ | Write out a different round: "Row, Row, Row Your Boat", or "London's Burning" |
| ☐ | Write a tune of your own, at least eight bars, for two voices |
| ☐ | My own idea: |

✎ Write your own voice, or your own tune's lines, here.

<div class="write l6"></div>

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Every bar adds up to the same number of beats, in every voice |
| ☐ | The file has a title, and a comment saying what it is |
| ☐ | Someone has listened to it all the way through |
| ☐ | The team's copy is in `/sd/0/team`, and each part is in its owner's directory |

✎ What was the hardest bug, and how did you find it?

<div class="write l4"></div>

<p class="fields">Seen running by <span></span> Date <span class="short"></span></p>

### How it's marked

"How Projects Work", at the start of the projects, has the four rows in full. In each column, circle the number that
you think fits.

| It works (the team) | Your own part | It can be read | You can explain it |
|---|---|---|---|
| 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 |

> **CHALLENGE:** ★ Turn your score into a song file with `play -o`. Then write a {{language}} program that
> plays it in the background, and prints the words a line at a time, in step with the music. Chapter {{hybasic: 26 ~ hylang: 24 ~ hyforth: 22}} has
> what you need. The sample program `jukebox` on the SD card does something like it, in C.
