# Project 9. A Game for Two: Who's Quickest?

> **THIS PROJECT:** hylang. After Labs 18, 19 and 22. Two or three sittings, and a friend to play against. You'll use
> events, so that a program can wait for a key and for a time at once (section 22.9); and `nap` and `await-any`, which
> wait in the middle of a game (section 22.11). It runs on any terminal: no Vera X needed.

<p class="fields">Name <span></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### The starting point

Two players share the keyboard: one has the <kbd>A</kbd>, the other the <kbd>L</kbd>. The Hydra prints dots, and nobody
knows for how long. Then it prints `GO!`, and whoever presses first gets a point. Press before `GO!`, and the point goes to
the other player. Three points win. Type this into `/sd/0/work/quick.hl` with `edit`, and play it with
`hylang /sd/0/work/quick.hl`.

<!-- listing samples/quick.hl -->

```text
; quick.hl - who's quickest? A against L, at one keyboard: three points win
(use "events")

(def {points} #({{"A" 0} {"L" 0}}))
(def {goal} 3)

(fun {player key} {cond                 ; Whose key is it?  NIL: neither player's
  {(elem? key {\a \A}) "A"}
  {(elem? key {\l \L}) "L"}
  {T NIL}})
(fun {other who} {if (eq who "A") "L" "A"})

(fun {first-key secs} {do               ; Who presses first?  NIL: nobody, in that time
  =(event (await-any {{:keys :press}} secs))
  (if event (player (thd event)))})

(fun {score who} {do                    ; A point for that player
  (hash-put points [who (+ 1 (points who))])
  (print "  A:" (points "A") "  L:" (points "L"))})

(fun {round n} {do
  (while (key?) (key))                  ; (Keys pressed too late don't count)
  (write "Round " n ": wait for it ")
  =(dots (every 0.5 (fn {} {write "."})))
  =(early (first-key (+ 1 (random 4))))
  (cancel dots)
  (if early
    (do (print " Too soon," early) (score (other early)))
    (do
      (print " GO!")
      =(from (clock))
      =(who (first-key 3))
      =(secs (to-fixed (- (clock) from) 2))
      (if who
        (do (print who "in" secs "seconds") (score who))
        (print "Is anybody there?"))))})

(fun {game} {do
  (print "When you see GO!, press your key: A or L.")
  =(n 1)
  (while (and (< (points "A") goal) (< (points "L") goal))
    (do (nap 2) (round n) (set! {n} (+ n 1))))
  (print (if (== (points "A") goal) "A" "L") "wins!")})

(start {game})
(run-events)
```

Part of a game looks like this:

```text
When you see GO!, press your key: A or L.
Round 1: wait for it ...... GO!
L in 0.31 seconds
  A: 0   L: 1
Round 2: wait for it .. Too soon, L
  A: 1   L: 1
```

### Understand it first

1. ✎ While `round` waits to see who presses first, the dots go on being printed. Which line asks for the dots? What would go
   wrong if `first-key` used `(sleep secs)`, and then `(key)`?

<div class="write l3"></div>

2. ✎ `first-key` gives `NIL` when nobody has pressed in time. `round` calls it twice. What does `NIL` mean the first time, and
   what does it mean the second time?

<div class="write l2"></div>

3. ✎ Put a `;` in front of the line `(while (key?) (key))`, and play a round where you both press at almost the same moment.
   What goes wrong in the next round? Why?

<div class="write l3"></div>

4. ✎ How does the program know how many seconds the winner took?

<div class="write l2"></div>

5. ✎ The last two lines are `(start {game})` and `(run-events)`. What does each do? What happens if you leave out the last
   one? (Try it.)

<div class="write l3"></div>

### Make it yours

Do at least four of these. Tick each when it works.

| ☐ | Change |
|---|---|
| ☐ | Ask for the players' names when the game begins (`read-line`), and use them instead of `A` and `L` |
| ☐ | Remember the quickest time of the game, and say at the end whose it was |
| ☐ | Now and then, print `STOP!` instead of `GO!`: whoever presses then loses a point |
| ☐ | Make a sound at `GO!`, and a different one for "too soon" (section 22.6) |
| ☐ | Use colours for the two players, and clear the screen between rounds (the library `screen`, section 22.5) |
| ☐ | A third player, with a key in the middle of the keyboard |
| ☐ | Keep the best time ever in a file, and say when it's been beaten (section 22.2) |
| ☐ | Press <kbd>X</kbd> while the dots are being printed. What goes wrong? Find out why, and mend it |

✎ Which did you do? What was the hardest part, and how did you get past it?

<div class="write l5"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Two other people have played it, without your help |
| ☐ | Pressing the wrong keys doesn't spoil it |
| ☐ | Every function has a comment that says what it's for |
| ☐ | It's saved in `/sd/0/work` |

> **CHALLENGE:** ★ Let a match be stopped, and finished tomorrow. When <kbd>Q</kbd> is pressed, turn the points into text with
> `freeze`, and write it to a file. When the game starts, look for that file, and `thaw` what's in it (section 22.14).
