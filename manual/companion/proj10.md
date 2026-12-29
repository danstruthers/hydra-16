# Project 10. A Game for Two: Who's Quickest?

> **THIS PROJECT:** Two lessons, after Labs 21 and 22, and one more for the challenge. Manual: sections 26.2 and 26.9.
> You need a Hydra, and two players. Any terminal will do, and you don't need a Vera X. In HyBASIC, you'll use an
> **event**, so that dots go on being printed while the program watches for a key.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `quick.bas` is typed in and plays. You've answered "Understand it first" | ☐ |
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
`GO!`, the point goes to the other player. Three points win. In your own directory, type this into `quick.bas`
with `edit`, and play it with `basic quick.bas`.

<!-- listing samples/quick.bas -->

```text
' quick.bas - who's quickest? A against L, at one keyboard: three points win
DIM SHARED APOINTS, LPOINTS
RANDOMIZE TIMER
ON TIMER(0.5) GOSUB DOT
PRINT "When you see GO!, press your key: A or L."
N = 1
DO WHILE APOINTS < 3 AND LPOINTS < 3
  SLEEP 2
  ROUND N
  N = N + 1
LOOP
IF APOINTS = 3 THEN PRINT "A wins!" ELSE PRINT "L wins!"
END

DOT:
  PRINT ".";
  RETURN

SUB ROUND (N)
  DO WHILE INKEY$ <> "" : LOOP          ' Keys pressed too late don't count
  PRINT "Round"; N; "- wait for it ";
  TIMER ON                              ' The dots begin
  EARLY$ = FIRSTKEY$(1 + INT(RND * 4))
  TIMER OFF                             ' ... and end
  IF EARLY$ <> "" THEN
    PRINT " Too soon, "; EARLY$
    IF EARLY$ = "A" THEN SCORE "L" ELSE SCORE "A"
    EXIT SUB
  END IF
  PRINT " GO!"
  T = TIMER
  WHO$ = FIRSTKEY$(3)
  SECS = TIMER - T
  IF WHO$ = "" THEN
    PRINT "Is anybody there?"
  ELSE
    PRINT WHO$; " in"; FIXED(SECS, 2); "seconds"
    SCORE WHO$
  END IF
END SUB

' Who presses first?  "" means nobody, in that many seconds
FUNCTION FIRSTKEY$ (SECS)
  FROM = TIMER
  DO WHILE TIMER - FROM < SECS
    K$ = UCASE$(INKEY$)
    IF K$ = "A" OR K$ = "L" THEN
      FIRSTKEY$ = K$
      EXIT FUNCTION
    END IF
  LOOP
  FIRSTKEY$ = ""
END FUNCTION

' A point for that player
SUB SCORE (WHO$)
  IF WHO$ = "A" THEN APOINTS = APOINTS + 1 ELSE LPOINTS = LPOINTS + 1
  PRINT "  A:"; APOINTS; "  L:"; LPOINTS
END SUB
```

Part of a game looks like this:

```text
When you see GO!, press your key: A or L.
Round 1 - wait for it ...... GO!
L in 0.31 seconds
  A: 0   L: 1
Round 2 - wait for it .. Too soon, L
  A: 1   L: 1
```

### Understand it first

1. ✎ While `ROUND` waits to see who presses first, the dots go on being printed. Which two lines ask for the dots? What
   would go wrong if `FIRSTKEY$` used `SLEEP SECS`, and then `INKEY$`?

<div class="write l3"></div>

2. ✎ `FIRSTKEY$` gives `""` when nobody has pressed in time. `ROUND` calls it twice. What does `""` mean the first
   time? What does it mean the second time?

<div class="write l2"></div>

3. ✎ Put a `'` in front of the line `DO WHILE INKEY$ <> "" : LOOP`. Then play a round where you both press at almost the
   same moment. What goes wrong in the next round? Why?

<div class="write l3"></div>

4. ✎ How does the program know how many seconds the winner took?

<div class="write l2"></div>

5. ✎ What do `TIMER ON` and `TIMER OFF` do? What happens if you take out `TIMER OFF`? Try it.

<div class="write l3"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Change |
|---|---|
| ☐ | Ask for the players' names when the game begins, and use them instead of `A` and `L`. Use `LINE INPUT` |
| ☐ | Remember the quickest time of the game, and say at the end whose it was |
| ☐ | Now and then, print `STOP!` instead of `GO!`. Whoever presses then loses a point |
| ☐ | Make a sound at `GO!`, and a different one for "too soon". Section 26.5 shows how |
| ☐ | Use colours for the two players, and clear the screen between rounds, with `COLOR` and `CLS` from section 26.2 |
| ☐ | Add a third player, with a key in the middle of the keyboard |
| ☐ | Keep the best time ever in a file, and say when it's been beaten. Section 26.1 shows how |
| ☐ | The program only looks for `A` and `L`. Make any other key print "Wrong key!", without stopping the dots |
| ☐ | My own idea: |

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Two other people have played it, without your help |
| ☐ | Pressing the wrong keys doesn't spoil it |
| ☐ | Every `SUB` and `FUNCTION` has a comment that says what it's for |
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
