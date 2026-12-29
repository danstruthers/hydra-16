# Project 10. A Game for Two: Who's Quickest?

> **THIS PROJECT:** Two lessons, after Labs 18, 19 and 22, and one more for the challenge. Manual: sections 22.9 and
> 22.11. You need a Hydra, and a friend to play against. Any terminal will do, and you don't need a Vera X. In
> hylang, you'll use **events**, so that a program can wait for a key and for a time at once. You'll use `nap` and
> `await-any`, which wait in the middle of a game.

<p class="fields">Name <span></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `quick.hl` is typed in and plays. You've answered "Understand it first", and read "How it's marked" at the end | ☐ |
| 2 | Four of your changes work, and two other people have played it without your help | ☐ |

Keep your work in `/sd/0/work`, or in your own directory if you share a Hydra. End each lesson with Card 10's steps. On
the web emulator, that's **Save card**, and **Load…** next time (section 2.1). Missed a lesson? Your files are where
you left them. Carry on from the first milestone you haven't ticked.

### The starting point

Two players share the keyboard. One has the <kbd>A</kbd>, and the other has the <kbd>L</kbd>. The Hydra prints dots,
and nobody knows for how long. Then it prints `GO!`, and whoever presses first gets a point. If you press before
`GO!`, the point goes to the other player. Three points win. Type this into `/sd/0/work/quick.hl` with `edit`, and
play it with `hylang /sd/0/work/quick.hl`.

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

1. ✎ While `round` waits to see who presses first, the dots go on being printed. Which line asks for the dots? What
   would go wrong if `first-key` used `(sleep secs)`, and then `(key)`?

<div class="write l3"></div>

2. ✎ `first-key` gives `NIL` when nobody has pressed in time. `round` calls it twice. What does `NIL` mean the first
   time? What does it mean the second time?

<div class="write l2"></div>

3. ✎ Put a `;` in front of the line `(while (key?) (key))`. Then play a round where you both press at almost the same
   moment. What goes wrong in the next round? Why?

<div class="write l3"></div>

4. ✎ How does the program know how many seconds the winner took?

<div class="write l2"></div>

5. ✎ The last two lines are `(start {game})` and `(run-events)`. What does each one do? What happens if you leave out
   the last one? Try it.

<div class="write l3"></div>

### Make it yours

Make at least four of these changes, and tick each one when it works. For the top mark, one of the four should be
an idea of your own. Write it in the last row.

| ☐ | Change |
|---|---|
| ☐ | Ask for the players' names when the game begins, and use them instead of `A` and `L`. Use `read-line` |
| ☐ | Remember the quickest time of the game, and say at the end whose it was |
| ☐ | Now and then, print `STOP!` instead of `GO!`. Whoever presses then loses a point |
| ☐ | Make a sound at `GO!`, and a different one for "too soon". Section 22.6 shows how |
| ☐ | Use colours for the two players, and clear the screen between rounds, with the library `screen` from section 22.5 |
| ☐ | Add a third player, with a key in the middle of the keyboard |
| ☐ | Keep the best time ever in a file, and say when it's been beaten. Section 22.2 shows how |
| ☐ | Press <kbd>X</kbd> while the dots are being printed. What goes wrong? Find out why, and mend it |
| ☐ | My own idea: |

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Two other people have played it, without your help |
| ☐ | Pressing the wrong keys doesn't spoil it |
| ☐ | Every function has a comment that says what it's for |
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

> **CHALLENGE:** ★ Let a match be stopped, and finished tomorrow. When <kbd>Q</kbd> is pressed, turn the points into
> text with `freeze`, and write it to a file. When the game starts, look for that file, and `thaw` what's in it.
> Section 22.14 explains both.
