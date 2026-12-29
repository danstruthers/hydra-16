# Lab 5. Talking to the Shell

> **THIS LAB:** One lesson, and a second for the extra steps, after Lab 3. Manual: Chapter 10, sections 10.1 to 10.10.
> You need a Hydra at its prompt. Type `rc` first, because this lab is typed at rc's `%` prompt. Type `exit` to go
> back.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat.** Each seat has its own shell, its own variables and its own `/ram`. So both
> pairs can use the same names, and neither can spoil the other's work.

> **BY THE END** of this lab, you can:
>
> * keep a list of words in a variable, and use it;
> * send a command's output to a file, or straight into another command.
>
> **Words to know:** A **variable** is a name that holds a list of words. **Redirection** (`>`, `>>` and `<`)
> sends a program's output to a file, or takes its input from one. A **pipe** (`|`) sends one program's output
> straight into another program.

### Do

1. A variable holds a list of words. First, guess what each line prints. Then type it, and write what it really
   printed.

| I typed | My guess | It printed |
|---|---|---|
| `pets=(cat dog fish)` | (nothing) | (nothing) |
| `echo $pets` | | |
| `echo $#pets` | | |
| `echo $pets(2)` | | |
| `echo I have a $pets(1)` | | |
| `echo 'I have a $pets(1)'` | | |

2. Send output to a file, add to it, and count its lines:

```text
% echo one >/ram/n.txt
% echo two >>/ram/n.txt
% echo three >>/ram/n.txt
% cat /ram/n.txt
% wc -l </ram/n.txt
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
> The steps below are for a second lesson, if you have one. In it, type `rc` first, and start at step 4.

4. A command's output can become words in another command. Try it:

```text
% echo today is `{date}
% now=`{date}
% echo $#now
```

   ✎ How many words is `date`'s output? What are they?

<div class="write"></div>

5. Every command ends with a **status**. It's empty for success, and something else for failure.

```text
% ls /rom
% echo $status
% ls /nowhere
% echo $status
% ls /nowhere >[2]/dev/null || echo not there
% ls /rom >/dev/null && echo there
```

   ✎ What was `$status` after each `ls`? What do `||` and `&&` do?

<div class="write l3"></div>

6. A pattern stands for all the names that match it. `*` matches anything, and `?` matches any one character.
   `[a-c]` matches any one of the letters a to c. ✎ What does each of these list?

| I typed | What it listed |
|---|---|
| `ls /rom/bin/s*` | |
| `ls /rom/bin/??` | |
| `ls /rom/bin/[x-z]*` | |

### Questions

1. ✎ **Alone.** The Hydra has two shells in one. How does it decide whether a line is for HyForth or for rc? How can
   you make sure a line goes to rc?

<div class="write l2"></div>

2. ✎ **Alone.** What's the difference between `echo $pets` and `echo '$pets'`? When would you want quotes?

<div class="write l2"></div>

3. ✎ **Extra.** `>[2]/dev/null` made an error message disappear. Where did it go? What's the `2`?

<div class="write l2"></div>

4. ✎ When you type `ls`, how does the shell find the program? Try `echo $path` and `whatis ls`.

<div class="write l2"></div>

5. ✎ **Extra.** Write one line that counts how many of the programs in `/rom/bin` have a name starting with `s`.

<div class="write"></div>

> **BEFORE YOU GO:** What's the difference between `>` and `|`?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | set a variable, and use all of it, one word of it, and its length | 1 |
| ☐ | send a command's output to a file, add to the file, and read a file as a command's input | 2 |
| ☐ | join commands with a pipe | 3 |
| | **Extra steps** | |
| ☐ | use one command's output as the words of another | 4 |
| ☐ | test whether a command worked, and run another only if it did, or only if it didn't | 5 |
| ☐ | use `*`, `?` and `[ ]` to name many files at once | 6 |

> **CHALLENGE:** ★ Write one line that lists the names in `/rom/bin`, sorts them backwards with `sort -r`, and shows
> the first three with `head -3`. What are they? Then write another line that counts the names with an `e` in them.
> Use `grep e`. A pipeline can join only so many programs (section 10.7). What sets the limit? Use `ps` to work out
> yours. And how would you do a job that needs one program more?

</div>
