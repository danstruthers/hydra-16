# Lab 5. Talking to the Shell

> **THIS LAB:** One lesson, and a second for the extra steps, after Lab 3. Manual: sections 10.2, 10.6, 10.7, 10.9 and
> 10.10. You need a Hydra at its prompt. The manual shows its examples at a `%` prompt. Type them at your Hydra's own
> prompt, `0:/>`.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat.** Each seat has its own shell, its own variables and its own `/ram`. So both
> pairs can use the same names, and neither can spoil the other's work.

> **BY THE END** of this lab, you can:
>
<!-- if hybasic -->
> * tell a command from a line of HyBASIC;
<!-- if hylang -->
> * tell a command from a line of hylang;
<!-- if hyforth -->
> * tell a command from a line of HyForth;
<!-- end if -->
> * send a command's output to a file, or straight into another command.
>
> **Words to know:** The **shell** is the program that reads each line you type, and does what it says.
> **Redirection** (`>`, `>>` and `<`) sends a program's output to a file, or takes its input from one. A **pipe** (`|`)
> sends one program's output straight into another program.

### Do

<!-- if hybasic -->
1. Your Hydra's shell is **HyBASIC**. It's a programming language too, so there are two kinds of line. HyBASIC does a
   line of its own language itself. Any other line is a **command**: its first word names a program, and a helper called
   **rc** runs that program. First, guess which kind each line is. Then type them all, in order.
<!-- if hylang -->
1. Your Hydra's shell is **hylang**. It's a programming language too, so there are two kinds of line. hylang does a
   line of its own language itself, and shows its value after `=>`. Any other line is a **command**: its first word names
   a program, and a helper called **rc** runs that program. First, guess which kind each line is. Then type them all, in
   order.
<!-- if hyforth -->
1. Your Hydra's shell is **HyForth**. It's a programming language too, so there are two kinds of line. If the first word is
   one that HyForth knows, or a number, HyForth does the line itself. Any other line is a **command**: its first word names a
   program, and a helper called **rc** runs that program. First, guess which kind each line is. Then type them all, in
   order.
<!-- end if -->

<!-- if hybasic -->
| I typed | My guess: HyBASIC, or a command? | It printed |
<!-- if hylang -->
| I typed | My guess: hylang, or a command? | It printed |
<!-- if hyforth -->
| I typed | My guess: HyForth, or a command? | It printed |
<!-- end if -->
|---|---|---|
| `date` | | |
<!-- if hybasic -->
| `PRINT DATE$` | | |
| `pets = 3` | | (nothing) |
| `PRINT pets + 1` | | |
| `echo pets + 1` | | |
<!-- if hylang -->
| `(date)` | | |
| `(def {pets} 3)` | | `=> NIL` |
| `(+ pets 1)` | | |
| `echo pets + 1` | | |
<!-- if hyforth -->
| `2 3 + .` | | |
| `variable pets` | | (nothing) |
| `3 pets !` | | (nothing) |
| `pets @ 1+ .` | | |
| `echo pets @ 1+` | | |
<!-- end if -->
| `pets` | | |

<!-- if hybasic hylang -->
   ✎ What did the last line say? Who said it?
<!-- if hyforth -->
   ✎ The last line printed nothing. Was it HyForth, or a command? Type `.s`. What did `pets` do? (`drop` clears it away.)
<!-- end if -->

<div class="write"></div>

2. Send output to a file, add to it, and count its lines:

```text
0:/> echo one >/ram/n.txt
0:/> echo two >>/ram/n.txt
0:/> echo three >>/ram/n.txt
0:/> cat /ram/n.txt
0:/> wc -l </ram/n.txt
```

   ✎ What did `wc -l` say? What does the `<` do?

<div class="write l2"></div>

3. A pipe, `|`, sends one program's output straight into another. ✎ Write what each prints, and what it's counting.

| I typed | It printed | What that is |
|---|---|---|
| `ls /rom/bin` \| `wc -l` | | |
| `ls /sd/0/sample` \| `wc -l` | | |
| `cat /ram/n.txt` \| `sort` | | |

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, make `/ram/n.txt` again if it's gone,
> and start at step 4.

4. One pipe can lead into another. ✎ What does each line show you, that `ls /rom/bin` alone doesn't?

| I typed | What it shows |
|---|---|
| `ls /rom/bin` \| `sort -r` \| `more` | |
| `ls /rom/bin` \| `grep k` | |
| `cat /ram/n.txt /ram/n.txt` \| `sort` \| `uniq` | |

5. Every command ends by saying whether it worked. That's its **status**. `&&` and `||` look at the status of the
   command before them.

```text
0:/> ls /rom >/dev/null && echo there
0:/> ls /nowhere >/dev/null && echo there
0:/> ls /rom >/dev/null || echo not there
0:/> ls /nowhere >/dev/null || echo not there
0:/> ls /nowhere >[2]/dev/null || echo not there
```

   ✎ First, guess which lines will print `there` or `not there`. Then type them. What do `&&` and `||` do? What's
   different about the last line?

<div class="write l3"></div>

6. A pattern stands for all the names that match it. `*` matches anything, and `?` matches any one character.
   `[a-c]` matches any one of the letters a to c. ✎ What does each of these list?

| I typed | What it listed |
|---|---|
| `ls /rom/bin/s*` | |
| `ls /rom/bin/??` | |
| `ls /rom/bin/[x-z]*` | |
| `echo /rom/*` | |
| `echo '/rom/*'` | |

### Questions

<!-- if hybasic -->
1. ✎ **Alone.** How does the Hydra decide whether a line is HyBASIC or a command? How can you make sure that a line goes
   to rc? The manual's section 26.10 tells you.
<!-- if hylang -->
1. ✎ **Alone.** How does the Hydra decide whether a line is hylang or a command? So how do you print the value of
   `pets`, when `pets` alone doesn't do it? The manual's section 24.16 tells you.
<!-- if hyforth -->
1. ✎ **Alone.** How does the Hydra decide whether a line is HyForth or a command? How can you make sure that a line goes
   to rc? The manual's section 10.1 tells you.
<!-- end if -->

<div class="write l2"></div>

2. ✎ **Alone.** What's the difference between `echo hello >/ram/f` and `echo hello >>/ram/f`? When would you want each?

<div class="write l2"></div>

3. ✎ **Extra.** `>[2]/dev/null` made an error message disappear. Where did it go? What's the `2`?

<div class="write l2"></div>

4. ✎ When you type `ls`, how does rc find the program? Try `echo $path` and `whatis ls`. In a command, `$` and a name
   stand for what's kept under that name.

<div class="write l2"></div>

5. ✎ **Extra.** Write one line that counts how many of the programs in `/rom/bin` have a name starting with `s`.

<div class="write"></div>

> **BEFORE YOU GO:** What's the difference between `>` and `|`?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
<!-- if hybasic -->
| ☐ | tell a command from a line of HyBASIC | 1 |
<!-- if hylang -->
| ☐ | tell a command from a line of hylang | 1 |
<!-- if hyforth -->
| ☐ | tell a command from a line of HyForth | 1 |
<!-- end if -->
| ☐ | send a command's output to a file, add to the file, and read a file as a command's input | 2 |
| ☐ | join commands with a pipe | 3 |
| | **Extra steps** | |
| ☐ | join three commands with two pipes | 4 |
| ☐ | test whether a command worked, and run another only if it did, or only if it didn't | 5 |
| ☐ | use `*`, `?` and `[ ]` to name many files at once, and quotes to stop them | 6 |

> **CHALLENGE:** ★ Write one line that lists the names in `/rom/bin`, sorts them backwards with `sort -r`, and shows
> the first three with `head -3`. What are they? Then write another line that counts the names with an `e` in them.
> Use `grep e`. A pipeline can join only so many programs (section 10.7). What sets the limit? Use `ps` to work out
> yours. And how would you do a job that needs one program more?

</div>
