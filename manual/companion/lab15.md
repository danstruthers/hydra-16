# Lab 15. Numbers and Bases

> **THIS LAB:** One lesson, after Labs 1 and 3. Manual: Chapter 20, sections 20.1 to 20.4, and 20.7. You need a Hydra.
> `calc` does the sums. Put each sum in single quotes, so that the shell leaves its signs alone.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** Do the guesses on paper first, each of you alone. Then work as **a pair at each seat**. Where two
> people's guesses differ, each says why before anybody types.

> **BY THE END** of this lab, you can:
>
> * get an exact answer from the Hydra, or a decimal one, as you choose;
> * write a number in binary, octal and hex, and read one back.
>
> **Words to know:** An **exact** answer is a whole number or a fraction, with nothing rounded off. The **base** of
> a number is how many digits there are in its way of counting. Base 10 has ten digits, and base 2 has two.
> **Precision** is how many digits a function like `sqrt` works to.

### Do

1. First, guess. Then ask the Hydra, and write what it really says.

| The sum | My guess | The Hydra says |
|---|---|---|
| `calc '2^10'` | | |
| `calc '2^64'` | | |
| `calc '10 / 4'` | | |
| `calc '1/3 + 1/6'` | | |
| `calc '0.1 + 0.2'` | | |
| `calc '1/3 * 3'` | | |
| `calc 'sqrt 16'` | | |
| `calc 'sqrt 2'` | | |
| `calc 'sqrt(-4)'` | | |
| `calc 'abs(3-4i)'` | | |
| `calc 'sqrt(3+4i)'` | | |

2. ✎ Most calculators say that 10 ÷ 4 is 2.5. Many computers say that 0.1 + 0.2 is 0.30000000000000004. What
   does the Hydra do differently?

<div class="write l2"></div>

3. `calc -d` sets how many digits the functions work to. ✎ Write the square root of 2 to 30 digits.

<div class="write"></div>

4. `calc -b` writes the answer in another base. Fill in the table.

| Decimal | In binary (`-b b`) | In hex (`-b x`) | In octal (`-b o`) |
|---|---|---|---|
| 10 | | | |
| 100 | | | |
| 255 | | | |
| 1000 | | | |

5. A number can *say* its own base, with `#` and a letter. ✎ What do these come to?

| The sum | The answer |
|---|---|
| `calc '#b1010'` | |
| `calc '#xFF'` | |
| `calc '#b1010 + #x0F'` | |
| `calc -b x '#xFF + 1'` | |

6. Bases don't stop at 16. ✎ Try `calc -b t 10` and `calc -b z 1000000`. What are these two bases? Which
   digits does each one use? Section 20.4 tells you.

<div class="write l2"></div>

### Questions

1. ✎ The Hydra has four kinds of number. Name them, and give an example of each.

<div class="write l3"></div>

2. ✎ **Alone.** On many calculators, 1/3 × 3 comes to 0.9999999. Why does it come to exactly 1 on the Hydra?

<div class="write l2"></div>

3. ✎ In base 2 there are two digits, and in base 16 sixteen. How many digits does base 8 need? What's the biggest
   digit in base 8?

<div class="write"></div>

4. ✎ **Alone.** Programmers like hex because it lines up with binary. Show how: write $A5 in binary, one hex digit at a
   time.

<div class="write"></div>

5. ✎ What does `calc 1/0` say? What should a program do when that can happen?

<div class="write l2"></div>

6. ✎ `abs(3-4i)` is 5. On squared paper, mark 0, and the point 3-4i, which is 3 squares across and 4 down. How far
   is the point from 0? Which rule about right-angled triangles says so?

<div class="space s1"></div>

> **BEFORE YOU GO:** Is a third a number the Hydra can hold exactly? Is the square root of two?

<div class="write l2"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | guess a sum's answer, and check it with `calc` | 1 |
| ☐ | say how the Hydra's answers differ from a calculator's | 2 |
| ☐ | set the precision of a function like `sqrt` | 3 |
| ☐ | write a number in binary, octal and hex | 4 |
| ☐ | give a number in another base with `#`, and read it back | 5 |
| ☐ | use a base bigger than 16 | 6 |

> **CHALLENGE:** ★ How many digits has 2 to the power 1000? `calc '2^1000'` shows you the number, but counting the
> digits by eye isn't the best way. `wc -c` counts characters, and it counts the end of the line as one. Then read
> about **balanced ternary** in section 20.4. Its digits are minus one, zero and plus one. Write 5, 6 and 7 in it by
> hand, and check with `calc -b c`.

> **CHALLENGE:** ★ Plan a cake stall in a **spreadsheet**, which is a grid of cells that do sums. In your team's folder, type
> `sheet stall.sht`. Give it the headings `Cake`, `Price`, `Number` and `Money`, and three cakes, a row each. For the first
> cake's money, type `=B2*C2`, and give the other rows their own. Under the last one, type `=sum(D2:D4)`. If something goes wrong,
> <kbd>CTRL</kbd>-<kbd>Z</kbd> undoes it. Press `/` and then `S` to save, and `/` and `Q` to leave. Now ask
> "what if?". `sheet -p stall.sht B2=0.40` shows the whole sheet with a new price in B2. How much more would you make? And
> is the new price in the file?

</div>
