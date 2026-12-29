# Project 2. Turtle Pictures

> **THIS PROJECT:** Two lessons, after Labs 16 and 17, and one more for the challenge. Manual: Chapter 21, and
> section 22.7. You need a Vera X, and the emulator has one. In HyForth, you'll use `do` loops, words built from
> words, and the turtle.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `shapes.fs` is typed in and draws the flower. You've answered "Understand it first", and planned the team's picture | ☐ |
| 2 | Everybody's word draws what they meant it to. The team's program draws the whole picture, and "Show it" is ticked | ☐ |

### Who does what

Plan one picture together, such as a street, a garden or a night sky. Sketch it on squared paper. Then each of you
draws one thing in it, as a file of HyForth words. The team's program includes all four files, moves the turtle to
each place, and draws. There's one Vera X screen, so take turns to draw, and clear it with `cs` when you start.

| The thing I draw, and its word | Owner | Tester | Works on |
|---|---|---|---|
| | | | |
| | | | |
| | | | |
| | | | |

### The starting point

Imagine a turtle on the screen, with a pen tied to its tail. Wherever it walks, it draws. `fd` walks it forward.
`rt` and `lt` turn it right and left, by a number of degrees. In your own directory, type this into
`shapes.fs`, and run it with `forth shapes.fs`.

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

To try words one at a time, start `forth` by itself, and type `include shapes.fs`. Then type things
like `cs 80 triangle` at its prompt. `cs` clears the picture, and puts the turtle back in the middle. At the serial
terminal, type `text-off` too, to hide the screen's own text, unless someone's typing there. `text-on` shows it again.

### Understand it first

1. ✎ To draw a square, the turtle turns 90 degrees at each corner. How far must it turn for a triangle? For a
   hexagon? What's the rule, and where is it in `polygon`?

<div class="write l3"></div>

2. ✎ Go through `60 4 polygon` a word at a time. Write the stack after each word, up to the `do`.

<div class="write l3"></div>

3. ✎ What does `i 15 mod 1+ pen` do in `flower`? Why the `1+`?

<div class="write l2"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Draw |
|---|---|
| ☐ | A row of polygons, from a triangle to an octagon. `pu` and `pd` lift and lower the pen |
| ☐ | A star of five lines, turning 144 degrees each time |
| ☐ | A spiral, with a line a little longer each time round the loop, and the same turn |
| ☐ | A circle made by the turtle, from many tiny steps with a tiny turn |
| ☐ | A flower made of some other shape than a square |
| ☐ | Your initials |
| ☐ | A picture of your own, built from at least three words you've defined |
| ☐ | My own idea: |

✎ Sketch the team's picture. Then write the words that draw *your* part of it.

<div class="space s2"></div>

<div class="write l4"></div>

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Each word has a stack diagram, and leaves the stack as its diagram says |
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
