# Project 2. Turtle Pictures

> **THIS PROJECT:** Two lessons, after Lab 21, and one more for the challenge. Manual: sections 25.12 and 26.6. You need
> a Vera X, and the emulator has one. In HyBASIC, you'll use `SUB`s built from other `SUB`s, `FOR` loops, variables that
> a whole program shares, and `LINE`.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `shapes.bas` is typed in and draws the flower. You've answered "Understand it first", and planned the team's picture | ☐ |
| 2 | Everybody's `SUB` draws what they meant it to. The team's program draws the whole picture, and "Show it" is ticked | ☐ |

### Who does what

Plan one picture together, such as a street, a garden or a night sky. Sketch it on squared paper. Then each of you
draws one thing in it, as a `SUB` in a file of its own. The team's program includes all four files, moves the turtle to
each place, and draws. There's one Vera X screen, so take turns to draw.

| The thing I draw, and its `SUB` | Owner | Tester | Works on |
|---|---|---|---|
| | | | |
| | | | |
| | | | |
| | | | |

### The starting point

Imagine a turtle on the screen, with a pen tied to its tail. Wherever it walks, it draws. `FD` walks it forward, by a
number of dots. `RT` turns it right, by a number of degrees. In your own directory, type this into `shapes.bas`, and
run it with `basic shapes.bas`.

<!-- listing samples/shapes.bas -->

```text
' shapes.bas - turtle pictures (they need a Vera X)
DIM SHARED X, Y, HEADING, INK
SCREEN 13 : CLS
X = 160 : Y = 120 : INK = 1       ' The turtle starts in the middle
FLOWER
END

' Walk forward, and draw a line
SUB FD (STEPS)
  X2 = X + STEPS * SIN(HEADING * PI / 180)
  Y2 = Y - STEPS * COS(HEADING * PI / 180)
  LINE (X, Y)-(X2, Y2), INK
  X = X2 : Y = Y2
END SUB

' Turn right, by a number of degrees
SUB RT (DEGREES)
  HEADING = (HEADING + DEGREES) MOD 360
END SUB

' A shape with that many sides, each that long
SUB POLYGON (SIZE, SIDES)
  FOR I = 1 TO SIDES
    FD SIZE
    RT 360 / SIDES
  NEXT I
END SUB

' 36 squares, each turned a little, each a new colour
SUB FLOWER
  FOR N = 1 TO 36
    INK = N MOD 15 + 1
    POLYGON 60, 4
    RT 10
  NEXT N
END SUB
```

<figure class="narrow">
<img src="figures/forth-flower.png" alt="Thirty-six squares, each turned ten degrees from the last, in many colours, making a flower">
<figcaption>Thirty-six squares make a flower.</figcaption>
</figure>

Before you change anything, try a line of your own in place of `FLOWER`, near the top, such as `POLYGON 80, 3`. The
picture stays on the screen when the program ends. If the screen's own text is in the way, `echo text off >/dev/vid/ctl`
hides it, unless someone's typing there. `text on` brings it back.

### Understand it first

1. ✎ To draw a square, the turtle turns 90 degrees at each corner. How far must it turn for a triangle? For a
   hexagon? What's the rule, and where is it in `polygon`?

<div class="write l3"></div>

2. ✎ Go through `POLYGON 60, 4` by hand. What are `SIZE` and `SIDES`? Which way is the turtle facing after each time
   round the loop, if it starts with a `HEADING` of 0? And at the end?

<div class="write l3"></div>

3. ✎ The program starts with `DIM SHARED X, Y, HEADING, INK`. What does `SHARED` mean? What would go wrong in `FD`
   without it?

<div class="write l2"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Draw |
|---|---|
| ☐ | A row of polygons, from a triangle to an octagon. To move without drawing, change `X` and `Y` |
| ☐ | A star of five lines, turning 144 degrees each time |
| ☐ | A spiral, with a line a little longer each time round the loop, and the same turn |
| ☐ | A circle made by the turtle, from many tiny steps with a tiny turn |
| ☐ | A flower made of some other shape than a square |
| ☐ | Your initials |
| ☐ | A picture of your own, built from at least three `SUB`s you've written |
| ☐ | My own idea: |

✎ Sketch the team's picture. Then write the `SUB` that draws *your* part of it.

<div class="space s2"></div>

<div class="write l4"></div>

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Each `SUB` has a comment that says what it draws, and leaves the turtle facing the way it found it |
| ☐ | The picture is drawn by one `SUB`, built from smaller ones |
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
> 170? Write `SPIRAL TURN`, and explore. Which turns make stars, and why?
