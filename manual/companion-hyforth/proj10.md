# Project 10. A Game for Two: Who's Quickest?

> **THIS PROJECT:** Two lessons, after Labs 21 and 22, and one more for the challenge. Manual: section 22.10.
> You need a Hydra, and two players. Any terminal will do, and you don't need a Vera X. In HyForth, you'll use
> **events**, so that dots go on being printed while the program watches for a key.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `quick.fs` is typed in and plays. You've answered "Understand it first" | ☐ |
| 2 | Four of your changes work, and two other people have played it without your help | ☐ |

### Who does what

It needs two players and two testers. While two of you play, the other two watch the clock and write down what goes
wrong. Swap after each game. Between games, each of you writes one part.

| The part | Owner | Tester | Works on |
|---|---|---|---|
| The players: their names, and a third player | | | |
| The signals: `STOP!`, the sounds and the colours | | | |
| The times: the quickest of the game, and the best ever | | | |
| The wrong keys, and other silly things | | | |

### The starting point

Two players share the keyboard. One has the <kbd>A</kbd>, and the other has the <kbd>L</kbd>. The Hydra prints dots,
and nobody knows for how long. Then it prints `GO!`, and whoever presses first gets a point. If you press before
`GO!`, the point goes to the other player. Three points win. In your own directory, type this into `quick.fs`
with `edit`, and play it with `forth quick.fs`.

<!-- listing samples/quick.fs -->

```text
\ quick.fs - who's quickest? A against L, at one keyboard: three points win
lib events  lib facility  lib random  lib hydra
variable a-points   0 a-points !
variable l-points   0 l-points !
3 constant goal

: points ( player -- addr )     \ Where that player's points are kept
  [char] A = if a-points else l-points then ;
: other ( player -- player' )
  [char] A = if [char] L else [char] A then ;
: player ( key -- player|0 )    \ Whose key is it?  0: neither player's
  case
    [char] a of [char] A endof  [char] A of [char] A endof
    [char] l of [char] L endof  [char] L of [char] L endof
    0 swap
  endcase ;

: first-key ( ms -- player|0 )  \ Who presses first?  0: nobody, in that time
  keys ev-press await-event if player else drop 0 then ;

: score ( player -- )           \ A point for that player
  1 swap points +!
  ."   A: " a-points @ . ."   L: " l-points @ . cr ;

: dot ( -- ) ." ." ;
: late-keys ( -- ) begin key? while key drop repeat ;

: go ( -- )                     \ GO!, and who's first?
  ."  GO!" cr  sys-ticks
  3000 first-key dup if
    sys-ticks rot - 5 *         \ ( player milliseconds )
    over emit ."  in " . ." thousandths of a second" cr  score
  else 2drop ." Is anybody there?" cr then ;

: round ( n -- )
  late-keys                     \ (Keys pressed too late don't count)
  ." Round " 0 .r ." : wait for it "
  ['] dot 500 every             \ ( timer )
  4 random 1+ 1000 * first-key
  swap cancel
  ?dup if ."  Too soon, " dup emit cr other score else go then ;

: won? ( -- flag ) a-points @ goal =  l-points @ goal =  or ;

: game ( -- )
  ." When you see GO!, press your key: A or L." cr
  0 begin 1+  2000 ms  dup round  won? until drop
  a-points @ goal = if ." A" else ." L" then ."  wins!" cr ;

game
```

Part of a game looks like this:

```text
When you see GO!, press your key: A or L.
Round 1: wait for it ...... GO!
L in 310 thousandths of a second
  A: 0   L: 1
Round 2: wait for it .. Too soon, L
  A: 1   L: 1
```

### Understand it first

1. ✎ While `round` waits to see who presses first, the dots go on being printed. Which line asks for the dots? What
   would go wrong if `first-key` used `ms`, and then `key`?

<div class="write l3"></div>

2. ✎ `first-key` leaves 0 when nobody has pressed in time. `round` uses it once, and `go` uses it again. What does 0 mean
   the first time? What does it mean the second time?

<div class="write l2"></div>

3. ✎ Put a `\` and a space in front of `late-keys`, in `round`. Then play a round where you both press at almost the
   same moment. What goes wrong in the next round? Why?

<div class="write l3"></div>

4. ✎ How does the program know how long the winner took? Why does it multiply by 5?

<div class="write l2"></div>

5. ✎ `every` leaves a number on the stack. What is it for? What happens if you take out `cancel`, and put `drop` in its place?
   Try it.

<div class="write l3"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Change |
|---|---|
| ☐ | Ask for the players' names when the game begins, and use them instead of `A` and `L`. Use `accept`, before the line `game` at the end |
| ☐ | Remember the quickest time of the game, and say at the end whose it was |
| ☐ | Now and then, print `STOP!` instead of `GO!`. Whoever presses then loses a point |
| ☐ | Make a sound at `GO!`, and a different one for "too soon". Section 22.6 shows how |
| ☐ | Use colours for the two players, and clear the screen between rounds, with `color` and `page` from section 22.4 |
| ☐ | Add a third player, with a key in the middle of the keyboard |
| ☐ | Keep the best time ever in a file, and say when it's been beaten. Section 22.3 shows how |
| ☐ | The program takes any other key for nobody's, and stops waiting. Make any other key print "Wrong key!", without stopping the dots |
| ☐ | My own idea: |

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Two other people have played it, without your help |
| ☐ | Pressing the wrong keys doesn't spoil it |
| ☐ | Every word has a comment that says what it's for |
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

> **CHALLENGE:** ★ Let a match be stopped, and finished tomorrow. When <kbd>Q</kbd> is pressed, write the round and both
> players' points to a file. When the game starts, look for that file, and ask whether to go on with the old match. What
> should happen to the file when somebody wins?
