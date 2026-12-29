# Lab 1. Meet the Computer

> **THIS LAB:** One lesson. Manual: Chapter 1. You need the manual's Figure 1-1 or a real board to look at, and a Hydra
> or an emulator for the last part.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** This lab is mostly on paper. Share out step 1's parts, two or three each, and tell the team what you
> found. Do step 2 by yourself. Then compare your table with someone else's, and settle any row where you differ. In
> step 3, each of you types one line.

> **BY THE END** of this lab, you can:
>
> * find the Hydra's main parts, and say what each one does;
> * write a number in decimal, binary and hex, and turn one into another.
>
> **Words to know:** A **bit** is a single 0 or 1. A **byte** is eight bits. **Hex**, short for hexadecimal, counts
> in sixteens, with the digits 0 to 9 and then A to F. A `$` in front of a number means it's written in hex.

### Do

1. Find each of these on Figure 1-1, or on the board. Write its reference, like U1, and its job in a few words.

| Part | Reference | Its job |
|---|---|---|
| The processor | | |
| The oscillator | | |
| The task RAM | | |
| The kernel ROM | | |
| The VIA | | |
| The serial chip (ACIA) | | |
| The sound chip | | |
| The socket for the Vera X | | |
| Where the power comes in | | |

2. Fill in the table. Work the answers out on paper (section 1.6).

| Decimal | Binary (8 bits) | Hex |
|---|---|---|
| 10 | | |
| 65 | | |
| 200 | | |
| | 0001 0000 | |
| | 1111 1111 | |
| | | $2A |
| | | $80 |

3. Now let the Hydra check your work. `calc` can write a number in any base. `-b b` asks it for binary, and `-b x`
   for hex. A number that starts with `#x` is read as hex, and one that starts with `#b` as binary.

   First, guess. Use your table to write what each line will print. Then type it, and correct your table if it
   was wrong.

| I typed | My guess | The Hydra said |
|---|---|---|
| `calc -b b 65` | | |
| `calc -b x 200` | | |
| `calc '#x2A'` | | |
| `calc '#b11111111'` | | |

### Questions

1. ✎ A computer does four kinds of thing: input, processing, memory and output. Give one part of the Hydra for each.

<div class="write l2"></div>

2. ✎ The Hydra is named for a monster with many heads. What are the Hydra-16's sixteen "heads"?

<div class="write l2"></div>

3. ✎ Each task has 32K of memory of its own. How many bytes is that? How much is that for all sixteen tasks, in K?

<div class="write l2"></div>

4. ✎ How many different values can one byte hold? Why that number?

<div class="write l2"></div>

5. ✎ **Alone.** What's the difference between RAM and ROM? Which one holds HydraOS, and why?

<div class="write l2"></div>

6. ✎ **Alone.** One hex digit stands for how many bits? So how many hex digits does it take to write a byte? An
   address?

<div class="write l2"></div>

> **BEFORE YOU GO:** Why do programmers bother with hex at all, when the computer works in binary?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | find the Hydra's main parts, and say what each is for | 1 |
| ☐ | turn a number from decimal into binary and hex, on paper | 2 |
| ☐ | read a number with a `$` in front of it | 2 |
| ☐ | check a conversion with `calc`, and use `#x` and `#b` | 3 |

> **CHALLENGE:** ★ Write the year you were born in binary and in hex. Then try this. The Hydra's highest address is
> $FFFF. What is that in decimal? What would the highest address be if addresses had five hex digits?

</div>
