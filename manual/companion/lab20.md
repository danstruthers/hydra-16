# Lab 20. HyBASIC: First Programs

> **THIS LAB:** One lesson, and a second for the extra steps, after Lab 3. Manual: Chapter 25, sections 25.1 to 25.8.
> You need a Hydra. HyBASIC is its shell, so you can type HyBASIC at the prompt straight away. `cd` to your own directory
> first, so that your programs are saved there.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat**: one types, and one checks. Swap at every step. The program is in the seat's
> memory, not in yours. So don't type `NEW` until your partner has finished with it.

> **BY THE END** of this lab, you can:
>
> * use HyBASIC as a calculator, and keep numbers and words in variables;
> * type a program in, run it, and change it;
> * save a program, and load it again;
> * ask a question, and decide what to do with the answer.
>
> **Words to know:** A **variable** is a name that holds a value. A **string** is a piece of text, in quotes, like
> `"Sam"`.

### Do

1. Use HyBASIC as a calculator. First, guess. Then ask.

| I typed | My guess | HyBASIC said |
|---|---|---|
| `PRINT 2 + 3 * 4` | | |
| `PRINT (2 + 3) * 4` | | |
| `PRINT 10 / 4` | | |
| `PRINT 10 \ 4` | | |
| `PRINT 10 MOD 4` | | |
| `PRINT 2 ^ 10` | | |
| `PRINT "Hy" + "dra"` | | |

2. Now try some variables. Type these, one at a time:

```text
0:/bob> AGE = 12
0:/bob> NAME$ = "Sam"
0:/bob> PRINT NAME$; " is"; AGE
0:/bob> PRINT NAME$, AGE
0:/bob> AGE = AGE + 1
0:/bob> PRINT AGE
```

   ✎ What's the difference between `;` and `,` in a `PRINT`? What does `AGE = AGE + 1` mean? It isn't an equation.

<div class="write l3"></div>

3. Now write a program. Type the lines, then `LIST`, then `RUN`.

```text
0:/bob> 10 FOR I = 1 TO 5
0:/bob> 20 PRINT I; "times 7 is"; I * 7
0:/bob> 30 NEXT I
```

   Now change it without typing it all again. Make it go up to 12, and add a line 5 that prints a title.
   ✎ Write what you typed to make each change.

<div class="write l2"></div>

4. ✎ Add a line 40 that prints "Done." Then put a line *between* 20 and 30 that prints a row of dashes. What
   number did you give it? Why are lines usually numbered in tens?

<div class="write l2"></div>

5. Keep the program, clear it, and bring it back:

```text
0:/bob> SAVE "seven.bas"
0:/bob> NEW
0:/bob> LIST
0:/bob> LOAD "seven.bas"
0:/bob> LIST
```

   ✎ What did the first `LIST` show? And the second? Which directory is `seven.bas` in?
   Look with `ls`.

<div class="write"></div>

6. This program sells cinema tickets. They're $6 for anybody under 18, and $9 for everybody else. Type `NEW`, and then:

```text
0:/bob> 10 INPUT "What's your name"; N$
0:/bob> 20 INPUT "How old are you"; A
0:/bob> 30 IF A < 18 THEN P = 6 ELSE P = 9
0:/bob> 40 PRINT N$; ", that's"; P; "dollars, please."
```

   ✎ Which ages should you try, to be sure that line 30 is right? Try them. What happens if you answer the second
   question with a word?

<div class="write l2"></div>

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**. The
> step below is for a second lesson, if you have one. In it, type step 6's program again, and start at step 7.

7. ✎ Change line 30 into a block `IF` ... `ELSEIF` ... `ELSE` ... `END IF`, as in section 25.7. Give it three
   prices: $6 for under 18, $9 for 18 to 64, and $7 for 65 and over. Write your lines here.

<div class="write l6"></div>

### Questions

1. ✎ **Alone.** What's the difference between a line typed with a number in front and one without?

<div class="write l2"></div>

2. ✎ `NAME$` and `AGE` are both variables. What does the `$` mean?

<div class="write"></div>

3. ✎ **Alone.** A variable you've never given a value isn't an error. What is it? Why can that hide a mistake?

<div class="write l2"></div>

4. ✎ **Extra.** Which should come first in a program that works out an average: `INPUT`, the sum, or `PRINT`? What does
   that tell you about how BASIC reads a program?

<div class="write l2"></div>

5. ✎ What do `NEW`, `LIST`, `RUN`, `SAVE` and `LOAD` each do?

<div class="write l3"></div>

> **BEFORE YOU GO:** What's the difference between `PRINT A` and `PRINT "A"`?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | use HyBASIC as a calculator | 1 |
| ☐ | keep numbers and strings in variables, and print them | 2 |
| ☐ | type a program in, list it, and run it | 3 |
| ☐ | change a line, and put a new one between two others | 3, 4 |
| ☐ | save a program, clear it, and load it again | 5 |
| ☐ | ask a question with `INPUT`, and decide with `IF` | 6 |
| | **Extra steps** | |
| ☐ | write a block `IF` with three cases | 7 |

> **CHALLENGE:** ★ Write a program that asks for a number, and prints its times table from 1 to 12. Line the
> table up neatly with `PRINT USING`, which section 25.14 explains. Then make it ask "Another?" at the end, and go
> round again if the answer is yes.

</div>
