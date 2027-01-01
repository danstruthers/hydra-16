# Lab 20. hylang: First Programs

> **THIS LAB:** One lesson, and a second for the extra steps, after Lab 3. Manual: Chapter 23, sections 23.1 to 23.5,
> and 23.8. You need a Hydra. hylang is its shell, so you can type hylang at the prompt straight away. The manual shows
> its examples at the prompt `hylang>`. Type them at yours. `cd` to your own directory first.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat**: one types, and one counts the parentheses. Swap at every step. Names and
> functions belong to the seat's shell, so your partner can use the ones you've made.

> **BY THE END** of this lab, you can:
>
> * use hylang as a calculator, and give a value a name;
> * make a function of your own, and call it;
> * choose between two values;
> * write a program in a file, which asks a question and uses the answer.
>
> **Words to know:** An **expression** is anything hylang can work out, like `(+ 1 2)`. Its first word is a
> **function**, and the others are the function's **arguments**. A **string** is a piece of text, in quotes, like
> `"Sam"`.

### Do

1. Use hylang as a calculator. What to do comes first, and then the numbers to do it to. hylang shows each answer
   after `=>`. First, guess. Then ask.

| I typed | My guess | hylang said |
|---|---|---|
| `(+ 1 2 3 4)` | | |
| `(* 2 (+ 3 4))` | | |
| `(- 10 (* 2 3))` | | |
| `(/ 10 4)` | | |
| `(mod 10 4)` | | |
| `(> 5 3)` | | |
| `(+ "Hy" "dra")` | | |

2. Now give some values a name. `def` makes the name, and `print` shows what it stands for. Type these, one at a time:

```text
0:/bob> (def {age} 12)
0:/bob> (def {name} "Sam")
0:/bob> (print name "is" age)
0:/bob> (print (+ name "is" age))
0:/bob> (def {age} (+ age 1))
0:/bob> (print age)
```

   `def` answers `=> NIL`. `NIL` is hylang's way of saying "nothing to tell you". ✎ What's different about the two lines
   in the middle that print? What does `(def {age} (+ age 1))` do?

<div class="write l3"></div>

3. `fun` makes a function of your own. In the first pair of braces come its name, and a name for what you give it. In the
   second comes what it does.

```text
0:/bob> (fun {square n} {* n n})
0:/bob> (square 9)
0:/bob> (square (square 3))
```

   ✎ Write a function `double`, which gives twice its number, and test it with two numbers. Which part of your line is
   the function's name? What is `n`?

<div class="write l2"></div>

4. `if` makes a decision. It takes a test, then a value for when it's true, and then a value for when it isn't. Cinema
   tickets are $6 for anybody under 18, and $9 for everybody else:

```text
0:/bob> (fun {price age} {if (< age 18) 6 9})
0:/bob> (price 12)
```

   ✎ Which ages should you try, to be sure that the function is right? Try them.

<div class="write l2"></div>

5. Now write a program. A program is a file of expressions, and hylang works them out in order, from the top. Make
   `ticket.hl` with `edit ticket.hl`:

<!-- listing samples/ticket.hl -->

```text
; ticket.hl - what a cinema ticket costs
(fun {price age} {if (< age 18) 6 9})

(write "What's your name? ")
(def {name} (read-line))
(write "How old are you? ")
(def {age} (val (read-line)))
(print (+ name ", that's " (price age) " dollars, please."))
```

   `write` prints without starting a new line. `read-line` gives the line that somebody types, as a string. `val` turns
   a string into a number. Save the file, leave the editor, and run it with `hylang ticket.hl`.

   ✎ What did it say? What happens if you answer the second question with a word?

<div class="write l2"></div>

> **SAVE YOUR WORK:** Your program is on the SD card, in your own directory, so it's kept. The functions you typed at the
> prompt aren't. They go when the shell ends. End the lesson with Card 10's five steps. On the web emulator, that means
> **Save card**, and next time **Load…** and **Power cycle with these** (section 2.1).

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**. The
> steps below are for a second lesson, if you have one. In it, type `square` again, as in step 3, and start at step 6.

6. ✎ Write these functions. Test each one with at least two values, and write its definition here.

| The function | What it gives | My definition |
|---|---|---|
| `(quarter n)` | *n* divided by 4 | |
| `(average a b)` | The number half way between | |
| `(greet who)` | Prints "Hello, " and the name | |

7. Make these mistakes on purpose. ✎ Write what hylang says. The last one gives no message. What does it do, and how
   do you finish?

| I typed | hylang said |
|---|---|
| `(squre 5)` | |
| `(square 1 2)` | |
| `(square)` | |
| `(+ 1 "a")` | |
| `(+ 1 2` | |

8. ✎ Change `price` in `ticket.hl`, so that it has three prices: $6 for under 18, $9 for 18 to 64, and $7 for 65 and
   over. You can put one `if` inside another, or use `cond`, as Card 5 shows. Write your lines here.

<div class="write l4"></div>

### Questions

1. ✎ **Alone.** In hylang, the function comes first, as in `(+ 2 3)`. Because of that, what can `+` do in hylang that it
   can't do in school arithmetic?

<div class="write l2"></div>

2. ✎ Turn this sum into hylang: (4 + 5) × 2. Then this one: (12 + 4) ÷ (9 − 5). Which part did you write first?

<div class="write l2"></div>

3. ✎ **Alone.** What's the difference between `{* n n}` and `(* n n)`? When is each one worked out?

<div class="write l2"></div>

4. ✎ What do `T` and `NIL` mean, when they're the answer to a test like `(> 5 3)`?

<div class="write"></div>

5. ✎ **Extra.** `(/ 10 4)` gives `5/2`. How would you get 2.5? How would you get just 2? Card 5 tells you.

<div class="write l2"></div>

> **BEFORE YOU GO:** What's the difference between `(print age)` and `(print "age")`?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | use hylang as a calculator, with one sum inside another | 1 |
| ☐ | give a value a name, and print it | 2 |
| ☐ | make a function with `fun`, and call it | 3 |
| ☐ | choose between two values with `if`, and test both | 4 |
| ☐ | write a program in a file, and run it | 5 |
| ☐ | ask a question with `read-line`, and make a number of the answer | 5 |
| | **Extra steps** | |
| ☐ | write functions of my own, and test them | 6 |
| ☐ | read hylang's commonest error messages, and finish an expression that isn't closed | 7 |
| ☐ | choose between three values | 8 |

> **CHALLENGE:** ★ Write `(celsius f)`, which turns Fahrenheit into Celsius. Take away 32, multiply by 5, and
> divide by 9. What does `(celsius 98)` give? Use `to-fixed` from Card 5 to make a decimal of it. Then use
> `sqrt` to write `(hypotenuse a b)`. What's `(hypotenuse 3 4)`? And `(hypotenuse 1 1)`?

</div>
