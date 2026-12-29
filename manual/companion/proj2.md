# Project 2. Turtle Pictures

> **THIS PROJECT:** Two lessons, after Labs 16 and 17, and one more for the challenge. Manual: Chapter 19, and
> section 20.7. You need a Vera X, and the emulator has one. In HyForth, you'll use `do` loops, words built from
> words, and the turtle.

<p class="fields">Name <span></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `shapes.fs` is typed in and draws the flower. You've answered "Understand it first", and read "How it's marked" at the end | ☐ |
| 2 | Four of your changes draw what you meant them to. Your best picture is sketched, and "Show it" is ticked | ☐ |

Keep your work in `/sd/0/work`, or in your own directory if you share a Hydra. End each lesson with Card 10's steps. On
the web emulator, that's **Save card**, and **Load…** next time (section 2.1). Missed a lesson? Your files are where
you left them. Carry on from the first milestone you haven't ticked.

### The starting point

Imagine a turtle on the screen, with a pen tied to its tail. Wherever it walks, it draws. `fd` walks it forward.
`rt` and `lt` turn it right and left, by a number of degrees. Type this into `/sd/0/work/shapes.fs`, and run it
with `forth /sd/0/work/shapes.fs`.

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

To try words one at a time, start `forth` by itself, and type `include /sd/0/work/shapes.fs`. Then type things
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

Make at least four of these changes, and tick each one when it works. For the top mark, one of the four should be
an idea of your own. Write it in the last row.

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

✎ Sketch your best picture, and write the words that drew it.

<div class="space s2"></div>

<div class="write l4"></div>

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Each word has a stack diagram, and leaves the stack as its diagram says |
| ☐ | The picture is drawn by one word, built from smaller ones |
| ☐ | Someone else has changed a number in your file, and guessed what would happen |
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

> **CHALLENGE:** ★ A spiral with a turn of 90 degrees makes a square spiral. What about 91? Or 120, 121, 144 and
> 170? Write `spiral` ( *turn* -- ), and explore. Which turns make stars, and why?
