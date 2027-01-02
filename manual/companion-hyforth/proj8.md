# Project 8. A Game: Catch the Stars

> **THIS PROJECT:** Two lessons, after Labs 10, 20 and 21, and one more for the challenge. Manual: sections 21.10, 22.3
> and 22.4. You need a Hydra. Any terminal will do, and you don't need a Vera X. In HyForth, you'll use
> `key?`, which says whether a key is waiting, and `key`, which reads it. You'll use `at-xy`, which puts the cursor anywhere
> on the screen, and `ms` and `random`. And you'll build a game from small words.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `catch.fs` is typed in and plays. You've answered "Understand it first" | ☐ |
| 2 | Four changes work, and someone else has played it without your help. "1 star" is a good first change | ☐ |

### Who does what

Four parts, and each is a word or two. The word `game` calls them. Agree which variables the parts share, and what each word
takes from the stack. Two people play and test while the other two write. Then swap.

| The part | Owner | Tester | Works on |
|---|---|---|---|
| The player: the basket, and the keys that move it | | | |
| What falls: the stars, and the `+` | | | |
| The score: the lives, the levels and the best score | | | |
| The look and the sound: colours, notes and messages | | | |

### The starting point

Stars fall from the top of the screen, one at a time. Move your basket, `\_/`, under each one. <kbd>J</kbd> moves it
left and <kbd>L</kbd> moves it right. Catch a star and you score. Miss three, and the game's over. Each star falls a
little faster than the one before. In your own directory, type this into `catch.fs` with `edit`, and play it
with `forth catch.fs`.

<!-- listing samples/catch.fs -->

```text
\ catch.fs - catch the falling stars in a basket: J moves it left, L right; Q stops the game
lib facility  lib random
30 constant w
14 constant h
variable x       15 x !         \ The basket's column
variable score    0 score !
variable lives    3 lives !
variable speed  300 speed !     \ Milliseconds between a star's steps

\ The basket, \_/, at column x of row h (the line cleared first)
: basket ( -- )
  0 h at-xy clear-line
  x @ 1- h at-xy ." \_/" ;

: left  ( -- ) x @ 2 >     if -1 x +! basket then ;
: right ( -- ) x @ w 1- <  if  1 x +! basket then ;

: press ( key -- )              \ What a key does
  case
    [char] j of left endof   [char] J of left endof
    [char] l of right endof  [char] L of right endof
    [char] q of 0 lives ! endof
  endcase ;

: play ( ms -- )                \ Look at the keys until that long has gone
  10 / 0 ?do  key? if key press then  10 ms  loop ;

: fall ( col -- )               \ A star falls down that column
  h 3 do
    dup i at-xy ." *"  speed @ play
    dup i at-xy space
    lives @ 0= if leave then
  loop drop ;

: caught? ( col -- flag ) x @ - abs 2 < ;       \ Is the basket under it?
: land ( col -- )
  caught? if 1 score +! beep else -1 lives +! then ;

: show ( -- ) 0 h 2 + at-xy ." Score: " score @ . ."   Lives: " lives @ . ;

: game ( -- )
  page ." Catch the stars!  J: left   L: right   Q: stop"
  basket
  begin
    w 4 - random 2 +  dup fall
    lives @ if land else drop then
    speed @ 9 * 10 / speed !
    show
  lives @ 0= until
  0 h 4 + at-xy ." Game over! You caught " score @ . ." stars." cr ;

game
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

3. ✎ The basket's column is in a variable, `x`. The star's column is on the stack, and its row is `i`. Why does `x` need to be a
   variable? Why doesn't the star's column?

<div class="write l2"></div>

4. ✎ A star is caught if `x @ - abs 2 <`. Draw the basket, and mark the columns where a star counts as caught.

<div class="space s1"></div>

5. ✎ Why does the program print a space where the star was, before it moves the star down?

<div class="write"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Change |
|---|---|
| ☐ | Make the last line say "1 star", not "1 stars" |
| ☐ | Let the arrow keys move the basket too. Use `ekey` instead of `key`, and compare it with `k-left` and `k-right` |
| ☐ | Keep the best score in a file, and say when it's been beaten. Section 22.3 shows how |
| ☐ | Now and then, drop a `+` instead of a `*`. It's worth 5, and falls twice as fast |
| ☐ | Give the stars, the basket and the score colours of their own, with `color` from section 22.4 |
| ☐ | Instead of `beep`, play a happy note for a catch and a sad one for a miss, with `tune` from section 22.6 |
| ☐ | Add levels. After every 10 stars, print a message, and start the next level faster |
| ☐ | Make two stars fall at once. Keep each star's column and row in variables |
| ☐ | My own idea: |

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Someone else has played it, without your help, and found the keys from the screen |
| ☐ | Nothing is left on the screen that shouldn't be there, such as trails of stars or bits of old baskets |
| ☐ | The program has comments, and its loops and words are indented |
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

> **CHALLENGE:** ★ With a Vera X, move the game to the bitmap, as in section 22.7. Draw the stars with `disc` and
> the basket with `line`, in colour. Or make a different game of your own with the same parts. It needs a key read
> without waiting, a clock, a score, and a word for each thing that's drawn. For ideas, play and read
> `/sd/0/sample/events/snake.bas`. It's in HyBASIC, but you'll know most of the parts.
