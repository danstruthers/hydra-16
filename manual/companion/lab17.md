# Lab 17. HyForth: Decisions, Loops and Programs

> **THIS LAB:** An extra, for anyone who wants a second language. One lesson, and a second for the extra steps, after
> Lab 16. Manual: Chapter 21, sections 21.7 to 21.17. You need a Hydra. Type `forth -l` to start HyForth, and `exit`
> to go back.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat**: one types, and one checks. Swap after every word you define. In step 3, the
> two pairs write `big?` without talking to each other. Then read each other's.

> **BY THE END** of this lab, you can:
>
> * make a word decide, with `if` ... `else` ... `then`;
> * make a word repeat, with a `do` loop;
> * build a word out of smaller words, testing each one first.
>
> **Words to know:** A **flag** is the number a comparison leaves on the stack. It says true or false. A **loop**
> runs the same words again and again.

### Do

1. A comparison leaves a flag. ✎ What does each print?

| The line | It prints | So the flag for "true" is |
|---|---|---|
| `5 3 > .` | | |
| `5 3 < .` | | |
| `7 7 = .` | | |
| `0 0= .` | | |

2. `if` uses a flag. Type this, and try it with 5, with -5 and with 0:

```text
0:/> : sign ( n -- ) dup 0< if ." negative" else ." not negative" then drop cr ;
```

   ✎ Why is the `dup` there? What would happen without the `drop`?

<div class="write l2"></div>

3. ✎ Write `big?` ( *n* -- ). It prints "big" for a number over 100, and "small" for any other number.

<div class="write l2"></div>

4. A loop that counts is written `do` ... `loop`. ✎ What does each of these print? First, guess. Then type each one.

| The definition, and the line | My guess | It prints |
|---|---|---|
| `: a 5 0 do i . loop ;` then `a` | | |
| `: b 11 1 do i . loop ;` then `b` | | |
| `: c 10 0 do i . 2 +loop ;` then `c` | | |
| `: d 3 0 do ." Hip! " loop ." Hooray!" ;` then `d` | | |

5. ✎ Write `stars` ( *n* -- ), which prints that many `*` on one line. `[char] * emit` prints one of them. Then
   use `stars` to write `triangle` ( *n* -- ), which prints a triangle *n* rows high.

<div class="write l4"></div>

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, start at step 6.

6. A variable keeps a number between words:

```text
0:/> variable score
0:/> 0 score !
0:/> : hit ( -- ) 10 score +! ;
0:/> hit hit hit
0:/> score @ .
```

   ✎ What do `!`, `@` and `+!` do? What's on the stack after you type just `score`?

<div class="write l2"></div>

7. Go to your own directory. Use `edit lab17.fs` to put your words from this lab in a file there. Then leave them
   behind. Type `bye` in window 0, and a new shell starts. It starts at `/`, so `cd` to your directory again. Then
   bring your words back with `include lab17.fs`. ✎ Did they come back?

<div class="write"></div>

### Questions

1. ✎ In English, "then" comes before what you do: "if it rains, then take a coat". What does `then` mean in
   Forth's `if` ... `then`?

<div class="write"></div>

2. ✎ **Alone.** `10 0 do` counts from 0 to 9. Why not to 10? What would `0 0 do` do? What's the cure?

<div class="write l2"></div>

3. ✎ Typed at the prompt, `5 0 do i . loop` gives `do: compile only`. What does that mean?

<div class="write"></div>

4. ✎ **Extra.** What's the difference between a `variable`, a `constant` and a `value`?

<div class="write l2"></div>

5. ✎ **Alone.** The FizzBuzz program in section 21.17 is built from three small words and one loop. Why is that better
   than one long definition?

<div class="write l2"></div>

> **BEFORE YOU GO:** You wrote `triangle` using `stars`. Which did you test first? Why?

<div class="write l2"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | compare numbers, and read the flag | 1 |
| ☐ | use the flag in an `if` ... `else` ... `then` | 2, 3 |
| ☐ | write a `do` loop, and use `i` | 4 |
| ☐ | test a small word by itself, and then use it in a bigger one | 5 |
| | **Extra steps** | |
| ☐ | keep a value in a variable, and change it | 6 |
| ☐ | keep my words in a file, and `include` it | 7 |

> **CHALLENGE:** ★ Write `primes` ( *n* -- ), which prints the prime numbers up to *n*. Build it from small
> words. First write `divides?` ( *a b* -- *flag* ), which is true if *b* goes into *a*. Then write `prime?`
> ( *n* -- *flag* ), which tries every number from 2 up. Then write the loop. How far can it go before it gets
> slow?

</div>
