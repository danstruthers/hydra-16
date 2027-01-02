# Lab 21. HyForth: Loops, Variables and Bigger Programs

> **THIS LAB:** One lesson, and a second for the extra steps, after Lab 20. Manual: Chapter 21, sections 21.7 to 21.17.
> You need a Hydra at its `0:/>` prompt. Steps 1 and 2 are typed at the prompt. Step 3 is a program in a file. Write it
> with `edit`, and run it by typing `forth` and the file's name.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat**: one types, and one keeps track of the stack. Swap at every step. To save typing,
> one pair makes `double.fs` while the other makes `marks.fs`. Then copy each other's file into your own directory with
> `cp`.

> **BY THE END** of this lab, you can:
>
> * repeat something a number of times, or until a test says stop;
> * keep a number in a variable, and change it;
> * build a program out of small words, testing each one first.
>
> **Words to know:** A **loop** does the same words again and again. A **flag** is the number that a test leaves on the
> stack: 0 for false, and anything else for true. A **variable** is a place in memory with a name, which keeps a number.

### Do

1. A loop that counts is written `do` ... `loop`. It works only inside a definition. `i` is the count. ✎ First, guess what
   each of these prints. Then type each one.

| The definition, and the line | My guess | It printed |
|---|---|---|
| `: a 5 0 do i . loop ;` then `a` | | |
| `: b 11 1 do i . loop ;` then `b` | | |
| `: c 10 0 do i . 2 +loop ;` then `c` | | |
| `: d 3 0 do ." Hip! " loop ." Hooray!" ;` then `d` | | |

   ✎ Write a word `table` ( *n* -- ), which prints the times table of *n*, from 1 to 12, on one line.

<div class="write l2"></div>

2. A variable keeps a number between words:

```text
0:/bob> variable score
0:/bob> 0 score !
0:/bob> : hit ( -- ) 10 score +! ;
0:/bob> hit hit hit
0:/bob> score @ .
```

   ✎ What do `!`, `@` and `+!` do? What's on the stack after you type just `score`?

<div class="write l2"></div>

3. This loop doesn't know how long it will go on. Go to your own directory, and make `double.fs` with `edit`. The other
   pair makes `marks.fs`:

<!-- listing samples/double.fs -->

```text
\ double.fs - how many doublings to ten thousand?
variable n       1 n !
variable times   0 times !

: double ( -- ) n @ 2* n !  1 times +! ;
: doublings ( -- )
  begin n @ 10000 < while
    double
  repeat
  times @ . ." doublings make " n @ . cr ;

doublings
```

<!-- listing samples/marks.fs -->

```text
\ marks.fs - the average of some marks
create marks  7 , 9 , 4 , 8 , 10 ,
5 constant how-many

: mark ( i -- n ) cells marks + @ ;     \ One of them: the first is 0 mark
: total ( -- n ) 0  how-many 0 do i mark + loop ;
: average ( -- n ) total how-many / ;

: show ( -- ) ." The average is " average . cr ;

show
```

   `begin` ... `while` ... `repeat` goes round as long as the flag that `while` takes is true. ✎ First, guess: how
   many doublings will it take to pass ten thousand? Then run it with `forth double.fs`. What did it print?

<div class="write"></div>

   Run `forth marks.fs`. ✎ What does it print? Is that what you'd expect from a calculator? HyForth's `/` throws the rest
   away. Change `show` to print the remainder too, with `mod`. Then change the marks, to have seven of them. What else did
   you have to change?

<div class="write l2"></div>

> **SAVE YOUR WORK:** Your programs are on the SD card, in your own directory, so they're kept. End the lesson with
> Card 10's five steps. On the web emulator, that means **Save card**, and next time **Load…** and **Power cycle with
> these** (section 2.1).

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, start at step 4.

4. A string is two numbers on the stack: the address in memory where its first letter is, and how many letters it has.
   Try these at the prompt. ✎ What does each print?

| I typed | It printed |
|---|---|
| `s" Hydra-16" type` | |
| `s" Hydra-16" . drop` | |
| `s" Hydra-16" drop 5 type` | |
| `s" Hydra-16" drop c@ emit` | |
| `s" Hydra-16" drop 6 + 2 type` | |

   ✎ Write a word `backwards` ( *addr n* -- ), which prints a string from its last letter to its first. `n` goes down to 0,
   so a `begin` loop suits it. Section 21.11 has `c@` and `emit`.

<div class="write l3"></div>

5. A word can use other words that you've made. Make `box.fs`, and run it:

<!-- listing samples/box.fs -->

```text
\ box.fs - boxes of stars
: stars ( n -- ) 0 ?do [char] * emit loop ;     \ A row of them
: box ( rows cols -- )
  swap 0 ?do dup stars cr loop
  drop cr ;

3 5 box
2 10 box
```

   ✎ What are `rows` and `cols`, in `3 5 box`? Why does `box` `dup` before `stars`? Write a word `area`, and make the
   program print each box's area under it.

<div class="write l3"></div>

6. ✎ `max` leaves the bigger of two numbers, and `min` the smaller. Add to `marks.fs`: after the average, print the highest
   mark, and the lowest. `total` shows how to go through them all. Write the lines you added.

<div class="write l4"></div>

7. This word calls itself. Inside a definition, `recurse` is the word that's being defined. Type it, and try
   `5 fact .` and `8 fact .`:

```text
0:/bob> : fact ( n -- n! ) dup 2 < if drop 1 else dup 1- recurse * then ;
```

   ✎ Work out `3 fact` by hand, a call at a time, with the stack beside each. Why doesn't it go on for ever? What goes
   wrong with `8 fact`?

<div class="write l4"></div>

8. Use `edit words.fs` to put some of your words from this lab and the last in a file of your own. Then bring them back at
   the prompt with `include words.fs`. ✎ When would you use `include`, and when `forth words.fs`?

<div class="write l2"></div>

### Questions

1. ✎ In English, "then" comes before what you do: "if it rains, then take a coat". What does `then` mean in
   HyForth's `if` ... `then`?

<div class="write"></div>

2. ✎ **Alone.** `10 0 do` counts from 0 to 9. Why not to 10? What would `0 0 do` do? What's the cure?

<div class="write l2"></div>

3. ✎ Typed at the prompt, `5 0 do i . loop` gives `do: compile only`. What does that mean?

<div class="write"></div>

4. ✎ **Alone.** When would you choose `do` ... `loop`? When would you choose `begin` ... `while` ... `repeat`?

<div class="write l2"></div>

5. ✎ **Extra.** The FizzBuzz program in section 21.17 is built from three small words and one loop. Why is that better
   than one long definition?

<div class="write l2"></div>

> **BEFORE YOU GO:** What does a word of your own give you that copying out the same lines each time doesn't?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | write a `do` loop, and use `i` | 1 |
| ☐ | keep a number in a variable, and change it | 2 |
| ☐ | write a loop that stops when its test says so | 3 |
| ☐ | keep a list of numbers in memory, and work through it | 3 |
| ☐ | write a program from words of its own, and run it | 3 |
| | **Extra steps** | |
| ☐ | take a string apart | 4 |
| ☐ | build a word out of other words | 5 |
| ☐ | find the biggest and smallest of some numbers | 6 |
| ☐ | follow a word that calls itself, and say why it stops | 7 |
| ☐ | keep my words in a file, and `include` it | 8 |

> **CHALLENGE:** ★ Write `primes` ( *n* -- ), which prints the prime numbers up to *n*. Build it from small
> words. First write `divides?` ( *a b* -- *flag* ), which is true if *b* goes into *a*. Then write `prime?`
> ( *n* -- *flag* ), which tries every number from 2 up. Then write the loop. How far can it go before it gets
> slow?

</div>
