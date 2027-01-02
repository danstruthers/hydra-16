# Lab 16. HyForth: The Stack

> **THIS LAB:** An extra, for anyone who wants a second language. One lesson, and a second for the extra steps, after
<!-- if hybasic -->
> Lab 3. Manual: Chapter 21, sections 21.1 to 21.6. You need a Hydra. HyForth is a language and a shell, like your
> HyBASIC. Type `forth -l` to start it. The prompt is `0:/>` there too. Type `exit` to go back to HyBASIC.
<!-- if hylang -->
> Lab 3. Manual: Chapter 21, sections 21.1 to 21.6. You need a Hydra. HyForth is a language and a shell, like your
> hylang. Type `forth -l` to start it. The prompt is `0:/>` there too. Type `exit` to go back to hylang.
<!-- end if -->

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** Fill in step 1's guesses alone, before anybody types. Then work as **a pair at each seat**. Each
> seat has a stack of its own. When a new person sits down, start by typing `.s`, to see what's been left on it.

> **BY THE END** of this lab, you can:
>
> * say what the stack holds after a line of Forth;
> * turn a sum into Forth;
> * make a new word of your own.
>
> **Words to know:** A **word** is what HyForth calls a command. `dup`, `+` and `.` are all words. A
> **definition** makes a new word out of words that HyForth already knows. It starts with `:` and ends with `;`.

### Do

1. Be the computer. For each line, write what you think the stack holds afterwards, with the top on the right.
   Then type the line, and then `.s` to see. Between lines, clear the stack with as many `drop`s as it takes.

| The line | I think the stack is | `.s` says |
|---|---|---|
| `1 2 3` | | |
| `1 2 3 swap` | | |
| `1 2 3 rot` | | |
| `1 2 over` | | |
| `5 dup *` | | |
| `10 2 3 + *` | | |
| `10 2 * 3 +` | | |

2. Turn these sums into Forth, and get the Hydra to print the answers. ✎ Write the line you typed.

| The sum | In Forth | The answer |
|---|---|---|
| 4 + 5 | | |
| (4 + 5) × 2 | | |
| 100 − (7 × 8) | | |
| (12 + 4) ÷ (9 − 5) | | |
| The remainder when 100 is divided by 7 | | |

3. Define a word, and use it:

```text
0:/> : square ( n -- n*n ) dup * ;
0:/> 9 square .
0:/> see square
```

   ✎ What does `( n -- n*n )` mean? Does HyForth do anything with it?

<div class="write l2"></div>

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, start at step 4.

4. ✎ Now write your own. Test each one with at least two numbers, and write the definition here.

| The word | What it does | My definition |
|---|---|---|
| `double` | ( *n* -- *2n* ) | |
| `cube` | ( *n* -- *n³* ) | |
| `average` | ( *a b* -- *the number half way between* ) | |
| `hello` | ( -- ) prints a greeting | |

5. Start a definition, and don't finish it: type `: oops 1 2` and press <kbd>RETURN</kbd>. ✎ What happened to the
   prompt? How do you get out?

<div class="write"></div>

6. Type `drop` when the stack is empty. Then type `1 0 /`. ✎ What does HyForth say each time?

<div class="write"></div>

### Questions

1. ✎ What is the stack? Why is it called that?

<div class="write l2"></div>

2. ✎ **Alone.** School writes 2 + 3, and Forth writes `2 3 +`. What's the advantage of putting the `+` last?

<div class="write l2"></div>

3. ✎ What's the difference between `.` and `.s`?

<div class="write"></div>

4. ✎ What goes wrong with `: double 2*;`? Look closely.

<div class="write"></div>

5. ✎ **Alone.** A number on Forth's stack is a 16-bit cell. What's the biggest number it holds? What does `32767 1 + .`
   print, and why?

<div class="write l2"></div>

> **BEFORE YOU GO:** Write (2 + 3) × 4 in Forth. Why doesn't Forth need the brackets?

<div class="write l2"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | say what the stack holds after a line of Forth | 1 |
| ☐ | use `dup`, `drop`, `swap`, `over` and `rot` | 1 |
| ☐ | turn a sum into Forth | 2 |
| ☐ | define a word, and read it back with `see` | 3 |
| | **Extra steps** | |
| ☐ | write words of my own, each with a stack diagram | 4 |
| ☐ | get out of an unfinished definition | 5 |
| ☐ | read HyForth's messages for an empty stack, and for dividing by 0 | 6 |

> **CHALLENGE:** ★ Write `f>c` ( *fahrenheit* -- *celsius* ), which turns a temperature in Fahrenheit into
> Celsius. Take away 32, multiply by 5, and divide by 9. Check it with 212, which should give 100, and with 32,
> which should give 0. Then write `c>f`. What happens with 98? Why isn't the answer exact? How could you get one
> more digit out of it?

</div>
