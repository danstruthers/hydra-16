# Project 8. A Game: Catch the Stars

> **THIS PROJECT:** Two lessons, after Labs 10, 20 and 21, and one more for the challenge. Manual: sections 23.10,
> 24.2, 24.4 and 24.5. You need a Hydra. Any terminal will do, and you don't need a Vera X. In hylang, you'll use
> `key?`, which says whether a key is waiting, and `key`, which reads it. You'll use `at`, which puts the cursor anywhere
> on the screen, and `clock` and `random`. And you'll build a game from small functions.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `catch.hl` is typed in and plays. You've answered "Understand it first" | ☐ |
| 2 | Four changes work, and someone else has played it without your help. "1 star" is a good first change | ☐ |

### Who does what

Four parts, and each is a function or two. The main loop calls them. Agree which names the parts share. The program
makes those with `def`, and the functions change them with `set!`. Two people play and test while the other two write. Then
swap.

| The part | Owner | Tester | Works on |
|---|---|---|---|
| The player: the basket, and the keys that move it | | | |
| What falls: the stars, and the `+` | | | |
| The score: the lives, the levels and the best score | | | |
| The look and the sound: colours, notes and messages | | | |

### The starting point

Stars fall from the top of the screen, one at a time. Move your basket, `\_/`, under each one. <kbd>J</kbd> moves it
left and <kbd>L</kbd> moves it right. Catch a star and you score. Miss three, and the game's over. Each star falls a
little faster than the one before. In your own directory, type this into `catch.hl` with `edit`, and play it
with `hylang catch.hl`.

<!-- listing samples/catch.hl -->

```text
; catch.hl - catch the falling stars in a basket: J moves it left, L right; Q stops the game
(use "screen")
(def {w} 30)
(def {h} 14)
(def {x} 15)
(def {score} 0)
(def {lives} 3)
(def {speed} 0.3)

; The basket, \_/, at column x of row h (the line cleared first)
(fun {basket} {do
  (at 1 h) (clear-line)
  (at (- x 1) h) (write "\\_/")})

; What a key does
(fun {press k} {cond
  {(and (elem? k {\j \J}) (> x 2)) (do (set! {x} (- x 1)) (basket))}
  {(and (elem? k {\l \L}) (< x (- w 1))) (do (set! {x} (+ x 1)) (basket))}
  {(elem? k {\q \Q}) (set! {lives} 0)}})

; Look at the keys until that many seconds have gone
(fun {play secs} {do
  =(from (clock))
  (while (and (> lives 0) (< (- (clock) from) secs))
    (if (key?) (press (key))))})

; A star falls down column sx
(fun {fall sx} {do
  =(sy 3)
  (while (and (> lives 0) (< sy h))
    (do
      (at sx sy) (write "*")
      (play speed)
      (at sx sy) (write " ")
      (set! {sy} (+ sy 1))))})

; Is the basket under it?
(fun {catch sx} {
  if (<= (abs (- sx x)) 1)
    (do (set! {score} (+ score 1)) (write "\a"))
    (set! {lives} (- lives 1))})

(fun {show} {do (at 1 (+ h 2)) (write "Score: " score "   Lives: " lives "  ")})

(cls)
(print "Catch the stars!  J: left   L: right   Q: stop")
(basket)
(while (> lives 0)
  (do
    =(sx (+ 2 (random (- w 2))))
    (fall sx)
    (if (> lives 0) (catch sx))
    (set! {speed} (* speed 0.9))
    (show)))
(at 1 (+ h 4))
(print "Game over! You caught" score "stars.")
```

While you play, the screen looks like this:

```text
Catch the stars!  J: left   L: right   Q: stop

                    *



              \_/

Score: 4   Lives: 2
```

> **TIP:** In the web emulator, click in the serial console first, so that your keys go to the Hydra.

### Understand it first

1. ✎ `key` waits until somebody presses a key. So `play` asks `key?` first. What would happen to the falling star if the
   game called `key` without asking?

<div class="write l2"></div>

2. ✎ The loop in `play` does two jobs at once. What are they? Why does the star fall faster when `speed` is smaller?

<div class="write l2"></div>

3. ✎ In `press`, the basket moves with `(set! {x} (- x 1))`. In `fall`, the star's row is made with `=(sy 3)`. Which of the
   two names, `x` and `sy`, can the whole program use? Why is that right for each of them?

<div class="write l2"></div>

4. ✎ A star is caught if `(<= (abs (- sx x)) 1)`. Draw the basket, and mark the columns where a star counts as caught.

<div class="space s1"></div>

5. ✎ Why does the program print a space where the star was, before it moves the star down?

<div class="write"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Change |
|---|---|
| ☐ | Make the last line say "1 star", not "1 stars" |
| ☐ | Let the arrow keys move the basket too. An arrow key comes from `key` as `:left` or `:right` |
| ☐ | Keep the best score in a file, and say when it's been beaten. Section 24.2 shows how |
| ☐ | Now and then, drop a `+` instead of a `*`. It's worth 5, and falls twice as fast |
| ☐ | Give the stars, the basket and the score colours of their own, with `color` from section 24.5 |
| ☐ | Instead of the bell, `"\a"`, play a happy note for a catch and a sad one for a miss, with `tune` from section 24.6 |
| ☐ | Add levels. After every 10 stars, print a message, and start the next level faster |
| ☐ | Make two stars fall at once. Keep a list of the stars, each a list of its column and its row |
| ☐ | My own idea: |

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Someone else has played it, without your help, and found the keys from the screen |
| ☐ | Nothing is left on the screen that shouldn't be there, such as trails of stars or bits of old baskets |
| ☐ | The program has comments, and its loops and functions are indented |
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

> **CHALLENGE:** ★ With a Vera X, move the game to the bitmap, as in section 24.7. Draw the stars with `disc` and
> the basket with `line`, in colour. Or make a different game of your own with the same parts. It needs a key read
> without waiting, a clock, a score, and a function for each thing that's drawn. For ideas, play and read
> `/sd/0/sample/events/react.hl`.
