# Lab 18. hylang: Expressions and Functions

> **THIS LAB:** An extra, for anyone who wants a second language. One lesson, and a second for the extra steps, after
> Lab 3. Manual: Chapter 23, sections 23.1 to 23.5. You need a Hydra. Type `hylang` to start hylang, and `(exit)` to
> go back to {{hybasic: HyBASIC ~ hyforth: HyForth}}.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat**: one types, and one counts the brackets. Swap at every step. Do step 2 on
> paper first, each of you alone.

> **BY THE END** of this lab, you can:
>
> * write an expression inside another, and say what it's worth;
> * give a value a name;
> * make a function, and call it.
>
> **Words to know:** An **expression** is anything hylang can work out, like `(+ 1 2)`. A **formal** is the name
> that a function's argument goes by inside the function. The function's **body** is the expression that works out
> its answer.

### Do

1. First, guess. Then ask hylang.

| The expression | My guess | hylang says |
|---|---|---|
| `(+ 1 2 3 4)` | | |
| `(* 2 (+ 3 4))` | | |
| `(- 10 (* 2 3))` | | |
| `(/ 10 4)` | | |
| `(> 5 3)` | | |
| `(> 3 5)` | | |
| `(+ "Hydra" "-" 16)` | | |

2. Turn these sums into hylang. ✎ Write the expression, and its value.

| The sum | In hylang | Its value |
|---|---|---|
| (4 + 5) × 2 | | |
| 100 − (7 × 8) | | |
| (12 + 4) ÷ (9 − 5) | | |
| 1/2 + 1/3 + 1/6 | | |

3. Give a value a name, and use it:

```text
hylang> (def {age} 12)
hylang> (* age 365)
hylang> (def {name} "Sam")
hylang> (print "Hello," name)
```

   ✎ Why is the name in braces in `def`, but not when you use it?

<div class="write l2"></div>

4. Make a function, and use it:

```text
hylang> (fun {square n} {* n n})
hylang> (square 9)
hylang> (square (square 3))
```

   ✎ In `(fun {square n} {* n n})`, which part is the function's name? Which part is its formal, and which is
   its body?

<div class="write l2"></div>

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, type `hylang`, make `square` again as in step 4,
> and start at step 5.

5. ✎ Now write your own. Test each one with at least two values, and write the definition here.

| The function | What it gives | My definition |
|---|---|---|
| `(double n)` | Twice *n* | |
| `(cube n)` | *n* × *n* × *n* | |
| `(average a b)` | The number half way between | |
| `(greet who)` | Prints "Hello, " and the name | |

6. Make these mistakes on purpose. ✎ Write what hylang says.

| I typed | hylang said |
|---|---|
| `(squre 5)` | |
| `(square 1 2)` | |
| `(square)` | |
| `(+ 1 "a")` | |

7. Type `(+ 1 2` without the last parenthesis, and press <kbd>RETURN</kbd>. ✎ What happens? How do you finish?

<div class="write"></div>

### Questions

1. ✎ In hylang, the function comes first, as in `(+ 2 3)`. Because of that, what can `+` do in hylang that it
   can't do in school arithmetic?

<div class="write l2"></div>

2. ✎ What do `T` and `NIL` mean?

<div class="write"></div>

3. ✎ **Alone.** What's the difference between `{* n n}` and `(* n n)`? When is each one worked out?

<div class="write l2"></div>

4. ✎ **Alone.** `(/ 10 4)` gives `5/2`. How would you get 2.5? How would you get just 2? Appendix B.4 tells you.

<div class="write l2"></div>

5. ✎ **Extra.** `(square)`, with no argument, gave you a function back. What might that be useful for?

<div class="write l2"></div>

> **BEFORE YOU GO:** What's the value of `(def {x} 5)`? And what's the value of `x`, afterwards?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | write a nested expression, and say what it's worth | 1, 2 |
| ☐ | name a value with `def`, and use it | 3 |
| ☐ | define a function with `fun`, and call it | 4 |
| | **Extra steps** | |
| ☐ | write functions of my own, and test them | 5 |
| ☐ | read hylang's commonest error messages | 6 |
| ☐ | finish an expression that's missing a parenthesis | 7 |

> **CHALLENGE:** ★ Write `(celsius f)`, which turns Fahrenheit into Celsius. Take away 32, multiply by 5, and
> divide by 9. What does `(celsius 98)` give? If you did Lab 16, compare that with what HyForth gave you. Then use
> `sqrt` to write `(hypotenuse a b)`. What's `(hypotenuse 3 4)`? And `(hypotenuse 1 1)`?

</div>
