# Project 2. Turtle Pictures

> **THIS PROJECT:** Two lessons, after Lab 21, and one more for the challenge. Manual: sections 23.5 and 24.7. You need
> a Vera X, and the emulator has one. In hylang, you'll use functions built from other functions, `dotimes`, and the
> turtle from the library `video`.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `shapes.hl` is typed in and draws the flower. You've answered "Understand it first", and planned the team's picture | ☐ |
| 2 | Everybody's function draws what they meant it to. The team's program draws the whole picture, and "Show it" is ticked | ☐ |

### Who does what

Plan one picture together, such as a street, a garden or a night sky. Sketch it on squared paper. Then each of you
draws one thing in it, as a function in a file of its own. The team's program loads all four files, moves the turtle to
each place, and draws. There's one Vera X screen, so take turns to draw.

| The thing I draw, and its function | Owner | Tester | Works on |
|---|---|---|---|
| | | | |
| | | | |
| | | | |
| | | | |

### The starting point

Imagine a turtle on the screen, with a pen tied to its tail. Wherever it walks, it draws. `fd` walks it forward, by a
number of dots. `rt` turns it right, by a number of degrees. `pen` changes its pen's colour. In your own directory, type
this into `shapes.hl`, and run it with `hylang shapes.hl`.

<!-- listing samples/shapes.hl -->

```text
; shapes.hl - turtle pictures (they need a Vera X)
(use "video")
(bitmap 320 8)
(cs)                                    ; Clear it. The turtle starts in the middle

; A shape with that many sides, each that long
(fun {polygon size sides} {
  dotimes {i sides} (do (fd size) (rt (/ 360 sides)))})

; 36 squares, each turned a little, each a new colour
(fun {flower} {
  dotimes {n 36} (do
    (pen (+ 1 (mod n 15)))
    (polygon 60 4)
    (rt 10))})

(flower)
```

<figure class="narrow">
<img src="figures/forth-flower.png" alt="Thirty-six squares, each turned ten degrees from the last, in many colours, making a flower">
<figcaption>Thirty-six squares make a flower.</figcaption>
</figure>

Before you change anything, try a line of your own in place of `(flower)`, at the end, such as `(polygon 80 3)`. The
picture stays on the screen when the program ends. If the screen's own text is in the way, `echo text off >/dev/vid/ctl`
hides it, unless someone's typing there. `text on` brings it back.

### Understand it first

1. ✎ To draw a square, the turtle turns 90 degrees at each corner. How far must it turn for a triangle? For a
   hexagon? What's the rule, and where is it in `polygon`?

<div class="write l3"></div>

2. ✎ Go through `(polygon 60 4)` by hand. What are `size` and `sides`? Which way is the turtle facing after each time
   round the loop, if it starts facing up, with a heading of 0? And at the end?

<div class="write l3"></div>

3. ✎ In `flower`, `n` goes from 0 to 35. What numbers does `(+ 1 (mod n 15))` give? Why not just `(pen n)`?

<div class="write l2"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Draw |
|---|---|
| ☐ | A row of polygons, from a triangle to an octagon. To move without drawing, use `(pu)`, and `(pd)` to draw again |
| ☐ | A star of five lines, turning 144 degrees each time |
| ☐ | A spiral, with a line a little longer each time round the loop, and the same turn |
| ☐ | A circle made by the turtle, from many tiny steps with a tiny turn |
| ☐ | A flower made of some other shape than a square |
| ☐ | Your initials |
| ☐ | A picture of your own, built from at least three functions you've written |
| ☐ | My own idea: |

✎ Sketch the team's picture. Then write the function that draws *your* part of it.

<div class="space s2"></div>

<div class="write l4"></div>

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Each function has a comment that says what it draws, and leaves the turtle facing the way it found it |
| ☐ | The picture is drawn by one function, built from smaller ones |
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
> 170? Write `(spiral turn)`, and explore. Which turns make stars, and why?
