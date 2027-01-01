# Project 2. Turtle Pictures

> **THIS PROJECT:** Two lessons, after Lab 21, and one more for the challenge. Manual: sections 21.9 and 22.7. You need
> a Vera X, and the emulator has one. In HyForth, you'll use words built from other words, `do` loops, and the
> turtle from the library `video`.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `shapes.fs` is typed in and draws the flower. You've answered "Understand it first", and planned the team's picture | ☐ |
| 2 | Everybody's word draws what they meant it to. The team's program draws the whole picture, and "Show it" is ticked | ☐ |

### Who does what

Plan one picture together, such as a street, a garden or a night sky. Sketch it on squared paper. Then each of you
draws one thing in it, as a word in a file of its own. The team's program loads all four files, moves the turtle to
each place, and draws. There's one Vera X screen, so take turns to draw.

| The thing I draw, and its word | Owner | Tester | Works on |
|---|---|---|---|
| | | | |
| | | | |
| | | | |
| | | | |

### The starting point

Imagine a turtle on the screen, with a pen tied to its tail. Wherever it walks, it draws. `fd` walks it forward, by a
number of dots. `rt` turns it right, by a number of degrees. `pen` changes its pen's colour. In your own directory, type
this into `shapes.fs`, and run it with `forth shapes.fs`.

<!-- listing samples/shapes.fs -->

```text
\ shapes.fs - turtle pictures (it needs a Vera X)
lib video

: polygon ( size sides -- )     \ A shape with that many sides, each that long
  360 over / swap               \ ( size turn sides )
  0 do over fd dup rt loop 2drop ;

: square   ( size -- ) 4 polygon ;
: triangle ( size -- ) 3 polygon ;

: flower ( -- )                 \ 36 squares, each turned a little, each a new colour
  36 0 do  i 15 mod 1+ pen  60 square  10 rt  loop ;

320 8 bitmap  cs
flower
```

<figure class="narrow">
<img src="figures/forth-flower.png" alt="Thirty-six squares, each turned ten degrees from the last, in many colours, making a flower">
<figcaption>Thirty-six squares make a flower.</figcaption>
</figure>

Before you change anything, try a line of your own in place of `flower`, at the end, such as `80 triangle`. The
picture stays on the screen when the program ends. If the screen's own text is in the way, `echo text off >/dev/vid/ctl`
hides it, unless someone's typing there. `text on` brings it back.

### Understand it first

1. ✎ To draw a square, the turtle turns 90 degrees at each corner. How far must it turn for a triangle? For a
   hexagon? What's the rule, and where is it in `polygon`?

<div class="write l3"></div>

2. ✎ Go through `60 4 polygon` by hand. What's on the stack when the loop starts? And each time round, after `over fd` and
   after `dup rt`? Which way is the turtle facing at the end, if it starts facing up?

<div class="write l3"></div>

3. ✎ In `flower`, `i` goes from 0 to 35. What numbers does `i 15 mod 1+` give? Why not just `i pen`?

<div class="write l2"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Draw |
|---|---|
| ☐ | A row of polygons, from a triangle to an octagon. To move without drawing, use `pu`, and `pd` to draw again |
| ☐ | A star of five lines, turning 144 degrees each time |
| ☐ | A spiral, with a line a little longer each time round the loop, and the same turn |
| ☐ | A circle made by the turtle, from many tiny steps with a tiny turn |
| ☐ | A flower made of some other shape than a square |
| ☐ | Your initials |
| ☐ | A picture of your own, built from at least three words you've written |
| ☐ | My own idea: |

✎ Sketch the team's picture. Then write the word that draws *your* part of it.

<div class="space s2"></div>

<div class="write l4"></div>

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Each word has a comment that says what it draws, and leaves the turtle facing the way it found it |
| ☐ | The picture is drawn by one word, built from smaller ones |
| ☐ | Someone else has changed a number in your file, and guessed what would happen |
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

> **CHALLENGE:** ★ A spiral with a turn of 90 degrees makes a square spiral. What about 91? Or 120, 121, 144 and
> 170? Write `spiral` ( *turn* -- ), and explore. Which turns make stars, and why?
