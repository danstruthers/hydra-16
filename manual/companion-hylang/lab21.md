# Lab 21. hylang: Lists, Loops and Bigger Programs

> **THIS LAB:** One lesson, and a second for the extra steps, after Lab 20. Manual: Chapter 23, sections 23.6 to 23.12.
> You need a Hydra at its `0:/>` prompt. Steps 1 and 2 are typed at the prompt. Step 3 is a program in a file. Write it
> with `edit`, and run it by typing `hylang` and the file's name.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat**: one types, and one checks the parentheses. Swap at every step. To save typing,
> one pair makes `double.hl` while the other makes `marks.hl`. Then copy each other's file into your own directory with
> `cp`.

> **BY THE END** of this lab, you can:
>
> * make a list, take it apart, and work on all of it at once;
> * repeat something a number of times, or for each item of a list;
> * write a loop that goes on until its test says stop.
>
> **Words to know:** A **list** is values in braces, like `{5 3 8 1}`. A **loop** does the same thing again and
> again. `do` does several things, one after another, where hylang expects one.

### Do

1. First, guess what each of these gives. Then type it, and write what it really gave. The first line makes the list
   that the others use.

| The expression | My guess | Its value |
|---|---|---|
| `(def {l} {5 3 8 1})` | | |
| `(len l)` | | |
| `(fst l)` | | |
| `(tail l)` | | |
| `(sort l)` | | |
| `(sum l)` | | |
| `(range 1 11)` | | |
| `(map (fn {n} {* n 2}) l)` | | |
| `(filter (fn {n} {> n 2}) l)` | | |

   `fn` makes a function without a name. `map` gives every item to the function, and makes a list of its answers. ✎ What
   does `filter` do?

<div class="write"></div>

2. Two loops. ✎ What does each print?

| The expression | It printed |
|---|---|
| `(dotimes {i 3} (print "Hip!" i))` | |
| `(each {x {1 2 3}} (print x "times 7 is" (* x 7)))` | |

   ✎ What was `i`, the first time round? Write a line that prints the whole 7 times table, from 1 to 12. `range` helps.

<div class="write l2"></div>

3. This loop doesn't know how long it will go on. Go to your own directory, and make `double.hl` with `edit`. The other
   pair makes `marks.hl`:

<!-- listing samples/double.hl -->

```text
; double.hl - how many doublings to a million?
(def {n} 1)
(def {count} 0)
(while (< n 1000000)
  (do
    (set! {n} (* n 2))
    (set! {count} (+ count 1))))
(print count "doublings make" n)
```

<!-- listing samples/marks.hl -->

```text
; marks.hl - the average of some marks
(def {marks} {7 9 4 8 10})
(fun {average l} {/ (sum l) (len l)})
(print "The average is" (average marks))
```

   `while` goes round as long as its test is true. `set!` changes a name that's been made already. ✎ First, guess: how
   many doublings will it take to pass a million? Then run it with `hylang double.hl`. What did it print?

<div class="write"></div>

   Run `hylang marks.hl`. ✎ What does it print? Is that what you'd expect from a calculator? Change it to print a decimal
   instead, with `to-fixed` from Card 5. Then change the marks, to have seven of them. What else did you have to change?

<div class="write l2"></div>

> **SAVE YOUR WORK:** Your programs are on the SD card, in your own directory, so they're kept. End the lesson with
> Card 10's five steps. On the web emulator, that means **Save card**, and next time **Load…** and **Power cycle with
> these** (section 2.1).

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, start at step 4.

4. Now take some strings apart. Try these at the prompt. ✎ What does each give?

| I typed | Its value |
|---|---|
| `(def {s} "Hydra-16")` | `NIL` |
| `(len s)` | |
| `(substring s 0 5)` | |
| `(substring s 6)` | |
| `(str-upper s)` | |
| `(index-of s "-")` | |
| `(str-split "one two three" " ")` | |

   ✎ What does `(reverse s)` give? Write a program that asks for a word, and prints it backwards.

<div class="write l3"></div>

5. A function can use other functions, and even itself. Make `box.hl`, and run it:

<!-- listing samples/box.hl -->

```text
; box.hl - boxes of stars
(fun {stars n} {str-repeat "*" n})      ; A row of them, as a string
(fun {box rows cols} {do
  (dotimes {r rows} (print (stars cols)))
  (print "")})

(box 3 5)
(box 2 10)
```

   ✎ What are `rows` and `cols`? Write a function `area`, and make the program print each box's area under it.

<div class="write l3"></div>

6. ✎ `(maximum l)` gives the biggest item of a list, and `(minimum l)` the smallest. Add to
   `marks.hl`: after the average, print the highest mark, and the lowest. Write the lines you added.

<div class="write l2"></div>

7. This function calls itself. Type it, and try `(fact 5)` and `(fact 30)`:

```text
0:/bob> (fun {fact n} {if (< n 2) 1 (* n (fact (- n 1)))})
```

   ✎ Work out `(fact 3)` by hand, a call at a time. Why doesn't it go on for ever?

<div class="write l3"></div>

8. A **hash** keeps values under names. Type these:

```text
0:/bob> (def {pet} #({{:name "Rex"} {:legs 4}}))
0:/bob> (pet :name)
0:/bob> (hash-put pet {:colour "brown"})
0:/bob> (hash-keys pet)
```

   ✎ What did the last line give? What kind of thing is `:name`?

<div class="write"></div>

### Questions

1. ✎ **Alone.** When would you choose `dotimes`? When would you choose `each`, and when `while`?

<div class="write l3"></div>

2. ✎ `marks.hl` has no loop. Where did the loop go?

<div class="write"></div>

3. ✎ **Alone.** In `double.hl`, why is there a `do` inside the `while`? What does `set!` do that `def` did at the start?

<div class="write l2"></div>

4. ✎ Why do these programs have their lines moved in by two spaces inside a function or a loop? Does hylang care?

<div class="write l2"></div>

5. ✎ **Extra.** `stars`, in `box.hl`, *gives* a row of stars, and doesn't print it. Why is that the better way?

<div class="write l2"></div>

> **BEFORE YOU GO:** What does a function of your own give you that copying out the same lines each time doesn't?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | make a list, and take it apart | 1 |
| ☐ | work on a whole list with `map` and `filter` | 1 |
| ☐ | repeat with `dotimes` and `each` | 2 |
| ☐ | write a `while` loop that stops when its test says so | 3 |
| ☐ | write a program with a function of its own, and run it | 3 |
| | **Extra steps** | |
| ☐ | take a string apart, and put strings together | 4 |
| ☐ | build a function out of other functions | 5 |
| ☐ | find the biggest and smallest items of a list | 6 |
| ☐ | follow a function that calls itself, and say why it stops | 7 |
| ☐ | keep values under names in a hash | 8 |

> **CHALLENGE:** ★ Write a quiz. Keep five questions and their answers in a list of lists, such as `{{"Capital of
> France?" "Paris"} ...}`. Ask each question, check the answer, and keep score. Use `str-upper` so that `Paris`, `paris`
> and `PARIS` all count. At the end, say how many were right, and something kind or cheeky depending on the score.

</div>
