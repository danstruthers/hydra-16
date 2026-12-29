# Lab 19. hylang: Lists, Decisions and Programs

> **THIS LAB:** An extra, for anyone who wants a second language. One lesson, and a second for the extra steps, after
> Lab 18. Manual: Chapter 23, sections 23.6 to 23.16. You need a Hydra.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat**: one types, and one checks. Swap at every step. In step 3, each pair writes
> one of the two expressions. Then explain yours to the other pair.

> **BY THE END** of this lab, you can:
>
> * make a list, take it apart, and work on all of it at once;
> * choose between two values with `if`;
> * write a function that calls itself, and say why it stops.
>
> **Words to know:** A **list** is values in braces, like `{5 3 8 1}`. A function that calls itself is
> **recursive**.

### Do

1. A list is values in braces. First, guess what each of these gives. Then type it, and write what it really gave.

| The expression | My guess | Its value |
|---|---|---|
| `(def {l} {5 3 8 1})` | | |
| `(len l)` | | |
| `(fst l)` | | |
| `(tail l)` | | |
| `(sort l)` | | |
| `(reverse l)` | | |
| `(sum l)` | | |
| `(range 5)` | | |
| `(range 1 11)` | | |

2. `map` does something to every item, and `filter` keeps some of them. ✎ What does each give?

| The expression | Its value |
|---|---|
| `(map (fn {n} {* n 2}) {1 2 3})` | |
| `(filter (fn {n} {> n 2}) {1 2 3 4})` | |
| `(sum (map (fn {n} {* n n}) (range 1 11)))` | |

3. ✎ Write one expression for each of these. The first gives the sum of the numbers from 1 to 100. The second
   gives the even numbers from 2 to 20, as a list.

<div class="write l2"></div>


4. Now make a decision. `if` takes a test, then a value for true, and then a value for false.

```text
hylang> (fun {size n} {if (> n 100) "big" "small"})
hylang> (size 5)
hylang> (size 500)
hylang> (map size {5 500 50 5000})
```

   ✎ What did the last line give?

<div class="write"></div>

5. A loop, and a function that calls itself. ✎ What does each print or give?

| The expression | What it does |
|---|---|
| `(dotimes {i 3} (print "Hip!"))` | |
| `(each {x {1 2 3}} (print (* x x)))` | |
| `(fun {fact n} {if (< n 2) 1 (* n (fact (- n 1)))})`, then `(fact 5)` | |
| `(fact 30)` | |

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, type `hylang`, and start at step 6.

6. A hash keeps values under names:

```text
hylang> (def {pet} #({{:name "Rex"} {:legs 4}}))
hylang> (pet :name)
hylang> (hash-put pet {:colour "brown"})
hylang> (hash-keys pet)
```

   ✎ What did the last line give? What kind of thing is `:name`?

<div class="write l2"></div>

7. Leave hylang with `(exit)`, and go to your own directory. Use `edit lab19.hl` to put a program in a file there.
   Give it two functions from this lab, and a line that uses them to print something. Run it from the shell with
   `hylang lab19.hl`. ✎ Write your program here.

<div class="write l6"></div>

### Questions

1. ✎ **Alone.** `{+ 1 2}` and `(+ 1 2)` look alike. What's the difference? What does `(eval {+ 1 2})` do?

<div class="write l2"></div>

2. ✎ HyForth can't work out `(fact 30)`. Why can hylang?

<div class="write l2"></div>

3. ✎ **Alone.** `fact` calls itself. Why doesn't it go on for ever?

<div class="write l2"></div>

4. ✎ What does `map` save you from writing?

<div class="write"></div>

5. ✎ **Extra.** In the FizzBuzz program in section 23.16, the function `fizz` *gives* a value, and doesn't print
   anything. Why is that the better way?

<div class="write l2"></div>

> **BEFORE YOU GO:** In step 3 you wrote no loop. Where did the loop go?

<div class="write l2"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | make a list, and take it apart | 1 |
| ☐ | use `map` and `filter`, and work on a whole list in one expression | 2, 3 |
| ☐ | choose with `if` | 4 |
| ☐ | repeat with `dotimes` and `each` | 5 |
| ☐ | write a function that calls itself, and say why it stops | 5 |
| | **Extra steps** | |
| ☐ | keep values under names in a hash | 6 |
| ☐ | keep a program in a file, and run it | 7 |

> **CHALLENGE:** ★ Write `(primes n)`, which gives a list of the prime numbers up to *n*. Here's one way. First
> write `(prime? n)`, using `any?` or `filter` over `(range 2 n)`. Then use it to `filter` the numbers from 2 to
> *n*. How long does `(primes 100)` take? If you did Lab 17, compare it with your HyForth version.

</div>
