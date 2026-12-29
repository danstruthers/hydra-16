# Project 8. A Game: Catch the Stars

> **THIS PROJECT:** Two lessons, after Labs 10, 20 and 21, and one more for the challenge. Manual: sections 23.12,
> 24.1 and 24.2. You need a Hydra. Any terminal will do, and you don't need a Vera X. In HyBASIC, you'll use
> `INKEY$`, which reads a key without waiting for one. You'll use `LOCATE`, which puts the cursor anywhere on the
> screen, and `TIMER` and `RND`. And you'll write a SUB that shares the main program's variables.

<p class="fields">Name <span></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `catch.bas` is typed in and plays. You've answered "Understand it first", and read "How it's marked" at the end | ☐ |
| 2 | Four changes work, and someone else has played it without your help. "1 star" is a good first change | ☐ |

Keep your work in `/sd/0/work`, or in your own directory if you share a Hydra. End each lesson with Card 10's steps. On
the web emulator, that's **Save card**, and **Load…** next time (section 2.1). Missed a lesson? Your files are where
you left them. Carry on from the first milestone you haven't ticked.

### The starting point

Stars fall from the top of the screen, one at a time. Move your basket, `\_/`, under each one. <kbd>J</kbd> moves it
left and <kbd>L</kbd> moves it right. Catch a star and you score. Miss three, and the game's over. Each star falls a
little faster than the one before. Type this into `/sd/0/work/catch.bas` with `edit`, and play it with
`basic /sd/0/work/catch.bas`.

<!-- listing samples/catch.bas -->

```text
' catch.bas - catch the falling stars in a basket: J moves it left, L right; Q stops the game
RANDOMIZE TIMER
W = 30 : H = 14
X = 15 : SCORE = 0 : LIVES = 3 : SPEED = 0.3
CLS
PRINT "Catch the stars!  J: left   L: right   Q: stop"
BASKET
DO
  SX = INT(RND * (W - 2)) + 2 : SY = 3
  DO
    LOCATE SY, SX : PRINT "*";
    T = TIMER
    DO WHILE TIMER - T < SPEED
      K$ = UCASE$(INKEY$)
      IF K$ = "J" AND X > 2 THEN X = X - 1 : BASKET
      IF K$ = "L" AND X < W - 1 THEN X = X + 1 : BASKET
      IF K$ = "Q" THEN LIVES = 0 : EXIT DO
    LOOP
    LOCATE SY, SX : PRINT " ";
    SY = SY + 1
  LOOP UNTIL SY = H OR LIVES = 0
  IF LIVES > 0 THEN
    IF ABS(SX - X) <= 1 THEN
      SCORE = SCORE + 1
      BEEP
    ELSE
      LIVES = LIVES - 1
    END IF
  END IF
  SPEED = SPEED * 0.9
  LOCATE H + 2, 1 : PRINT "Score:"; SCORE; "   Lives:"; LIVES; "  "
LOOP UNTIL LIVES = 0
LOCATE H + 4, 1 : PRINT "Game over! You caught"; SCORE; "stars."
END

' The basket, \_/, at column X of row H (the line cleared first)
SUB BASKET
  SHARED X, H, W
  LOCATE H, 1 : PRINT SPACE$(W + 2);
  LOCATE H, X - 1 : PRINT "\_/";
END SUB
```

While you play, the screen looks like this:

```text
Catch the stars!  J: left   L: right   Q: stop

                    *



              \_/

Score: 4    Lives: 2
```

> **TIP:** In the web emulator, click in the serial console first, so that your keys go to the Hydra.

### Understand it first

1. ✎ `INKEY$` gives the key that's been pressed, or `""` if none has. It doesn't wait. What would happen to the
   falling star if the game used `INPUT` instead?

<div class="write l2"></div>

2. ✎ The loop `DO WHILE TIMER - T < SPEED` does two jobs at once. What are they? Why does the star fall faster when
   `SPEED` is smaller?

<div class="write l2"></div>

3. ✎ `BASKET` is a SUB, called by its name alone. Why does it need the line `SHARED X, H, W`? Take the line out,
   and see what HyBASIC says.

<div class="write l2"></div>

4. ✎ A star is caught if `ABS(SX - X) <= 1`. Draw the basket, and mark the columns where a star counts as caught.

<div class="space s1"></div>

5. ✎ Why does the program print a space where the star was, before it moves the star down?

<div class="write"></div>

### Make it yours

Make at least four of these changes, and tick each one when it works. For the top mark, one of the four should be
an idea of your own. Write it in the last row.

| ☐ | Change |
|---|---|
| ☐ | Make the last line say "1 star", not "1 stars" |
| ☐ | Let the arrow keys move the basket too. An arrow key comes from `INKEY$` as two characters: `CHR$(0)`, then `K` for ← or `M` for → |
| ☐ | Keep the best score in a file, and say when it's been beaten. Section 24.1 shows how |
| ☐ | Now and then, drop a `+` instead of a `*`. It's worth 5, and falls twice as fast |
| ☐ | Give the stars, the basket and the score colours of their own, with `COLOR` from section 24.2 |
| ☐ | Instead of the `BEEP`, play a happy note for a catch and a sad one for a miss, with `SOUND` from section 24.5 |
| ☐ | Add levels. After every 10 stars, print a message, and start the next level faster |
| ☐ | Make two stars fall at once. You'll need arrays: `DIM SX(2), SY(2)` |
| ☐ | My own idea: |

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Someone else has played it, without your help, and found the keys from the screen |
| ☐ | Nothing is left on the screen that shouldn't be there, such as trails of stars or bits of old baskets |
| ☐ | The program has comments, and its loops and SUB are indented |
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

> **CHALLENGE:** ★ With a Vera X, move the game to the bitmap, as in section 24.6. Draw the stars with `CIRCLE` and
> the basket with `LINE`, in colour. Or make a different game of your own with the same parts. It needs a key read
> without waiting, a timer, a score, and a SUB for each thing that's drawn.
