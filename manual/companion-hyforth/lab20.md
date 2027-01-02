# Lab 20. HyForth: First Words

> **THIS LAB:** One lesson, and a second for the extra steps, after Lab 3. Manual: Chapter 21, sections 21.1 to 21.8, and
> 21.16. You need a Hydra. HyForth is its shell, so you can type HyForth at the prompt straight away. `cd` to your own
> directory first.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** Fill in step 1's guesses alone, before anybody types. Then work as **a pair at each seat**: one types,
> and one draws the stack. Swap at every step. Each seat has a stack of its own. When a new person sits down, start by
> typing `.s`, to see what's been left on it.

> **BY THE END** of this lab, you can:
>
> * say what the stack holds after a line of HyForth;
> * turn a sum into HyForth;
> * make a word of your own, and use it;
> * make a word that decides;
> * write a program in a file, which asks a question and uses the answer.
>
> **Words to know:** A **word** is what HyForth calls a command. `dup`, `+` and `.` are all words, and there's a space
> between every two. The **stack** is a pile of numbers. A number that you type goes on top, and a word takes its
> numbers from the top. A **definition** makes a new word out of words that HyForth already knows. It starts with `:`
> and ends with `;`.

### Do

1. Be the computer. For each line, write what you think the stack holds afterwards, with the top on the right.
   Then type the line, and then `.s` to see. Between lines, clear the stack with as many `drop`s as it takes.

| The line | I think the stack is | `.s` says |
|---|---|---|
| `1 2 3` | | |
| `2 3 +` | | |
| `10 4 -` | | |
| `5 dup *` | | |
| `1 2 swap` | | |
| `10 2 3 + *` | | |
| `10 4 /` | | |

2. `.` takes the top number off the stack, and prints it. Turn these sums into HyForth, and get the Hydra to print the
   answers. ✎ Write the line you typed.

| The sum | In HyForth | The answer |
|---|---|---|
| 4 + 5 | | |
| (4 + 5) × 2 | | |
| 100 − (7 × 8) | | |
| The remainder when 100 is divided by 7 | | |

3. Define a word, and use it:

```text
0:/bob> : square ( n -- n*n ) dup * ;
0:/bob> 9 square .
0:/bob> 3 square square .
```

   ✎ Write a word `double`, which leaves twice its number, and test it with two numbers. What does `( n -- n*n )` mean?
   Does HyForth do anything with it?

<div class="write l2"></div>

4. `if` takes a number off the stack, and uses it to decide. `<` leaves -1 for true, and 0 for false. Cinema tickets are
   $6 for anybody under 18, and $9 for everybody else:

```text
0:/bob> : price ( age -- dollars ) 18 < if 6 else 9 then ;
0:/bob> 12 price .
```

   Read it as "under 18? If so, 6, or else 9, and then go on". ✎ Which ages should you try, to be sure that the word is
   right? Try them.

<div class="write l2"></div>

5. Now write a program. A program is a file of lines, and HyForth does them in order, from the top. Make `ticket.fs` with
   `edit ticket.fs`:

<!-- listing samples/ticket.fs -->

```text
\ ticket.fs - what a cinema ticket costs
: price ( age -- dollars ) 18 < if 6 else 9 then ;

create name 20 allot                    \ Room for a name of 20 letters
variable length                         \ How many letters it has

: ask-name ( -- )   ." What's your name? " name 20 accept length ! ;
: ask-number ( -- n ) pad 8 accept  0 0 rot pad swap >number 2drop drop ;
: ask-age ( -- n )  ." How old are you? " ask-number ;

: ticket ( -- )
  ask-name ask-age
  name length @ type ." , that's " price . ." dollars, please." cr ;

ticket
```

   `."` prints the text up to the next `"`. `accept` waits for somebody to type a line, and puts it in memory. `ask-number`
   turns what they typed into a number. You don't have to follow how it does that yet. Type it exactly, and use it in your
   own programs. Save the file, leave the editor, and run it with `forth ticket.fs`.

   ✎ What did it say? What happens if you answer the second question with a word?

<div class="write l2"></div>

> **SAVE YOUR WORK:** Your program is on the SD card, in your own directory, so it's kept. The words you defined at the
> prompt aren't. They go when the shell ends. End the lesson with Card 10's five steps. On the web emulator, that means
> **Save card**, and next time **Load…** and **Power cycle with these** (section 2.1).

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**. The
> steps below are for a second lesson, if you have one. In it, start at step 6.

6. ✎ Write these words. Test each one with at least two numbers, and write its definition here.

| The word | What it does | My definition |
|---|---|---|
| `cube` | ( *n* -- *n³* ) | |
| `average` | ( *a b* -- *the number half way between* ) | |
| `hello` | ( -- ) prints a greeting | |

7. Make these mistakes on purpose. ✎ Write what the Hydra says. The last one gives no message. What happens to the prompt,
   and how do you finish?

| I typed | The Hydra said |
|---|---|
| `sqare 5` | |
| `5 sqare` | |
| `drop`, when the stack is empty | |
| `1 0 /` | |
| `: oops 1 2` | |

8. ✎ Change `price` in `ticket.fs`, so that it has three prices: $6 for under 18, $9 for 18 to 64, and $7 for 65 and
   over. Put one `if` ... `else` ... `then` inside another. You'll need `dup`, because the age is looked at twice, and a
   `drop`. Write your lines here.

<div class="write l4"></div>

### Questions

1. ✎ What is the stack? Why is it called that?

<div class="write l2"></div>

2. ✎ **Alone.** School writes 2 + 3, and HyForth writes `2 3 +`. What's the advantage of putting the `+` last?

<div class="write l2"></div>

3. ✎ What's the difference between `.` and `.s`?

<div class="write"></div>

4. ✎ What goes wrong with `: double 2*;`? Look closely.

<div class="write"></div>

5. ✎ **Alone.** A number on the stack is a 16-bit cell. What's the biggest number it holds? What does `32767 1 + .`
   print, and why?

<div class="write l2"></div>

> **BEFORE YOU GO:** Write (2 + 3) × 4 in HyForth. Why doesn't HyForth need the brackets?

<div class="write l2"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | say what the stack holds after a line of HyForth | 1 |
| ☐ | turn a sum into HyForth, and print its answer | 2 |
| ☐ | define a word, and use it | 3 |
| ☐ | choose between two numbers with `if` ... `else` ... `then`, and test both | 4 |
| ☐ | write a program in a file, and run it | 5 |
| | **Extra steps** | |
| ☐ | write words of my own, each with a stack diagram | 6 |
| ☐ | read HyForth's commonest messages, and finish a definition that isn't closed | 7 |
| ☐ | choose between three values | 8 |

> **CHALLENGE:** ★ Write `f>c` ( *fahrenheit* -- *celsius* ), which turns a temperature in Fahrenheit into
> Celsius. Take away 32, multiply by 5, and divide by 9. Check it with 212, which should give 100, and with 32,
> which should give 0. Then write `c>f`. What happens with 98? Why isn't the answer exact? How could you get one
> more digit out of it?

</div>
