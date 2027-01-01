# Lab 9. A Command Hunt

> **THIS LAB:** One lesson, after Lab 5. Manual: Chapter 13. You need a Hydra, and the manual open at Chapter 13. This
> lab is a hunt. The manual has the answers, and the Hydra will tell you whether you read them right.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** Step 1 is a race. Both pairs start together, with one manual each. The first pair with all twelve
> right wins. After that, work as **a pair at each seat**. Share out the rows of steps 2 and 3, and show the other
> pair how you found each answer.

> **BY THE END** of this lab, you can:
>
> * find the command for a job in Chapter 13, and read how to type it;
> * answer questions about a file with small commands, alone or joined by pipes;
> * read a file's bytes in hex.
>
> **Words to know:** A **usage line** shows how to type a command, and which parts you can leave out. A **hex
> dump** shows a file's bytes as hex numbers. **Standard input** is what a program reads when you don't give it a
> file. It's the keyboard, or a pipe.

### Do

1. Each job in the table has a command of its own, which is one of the Hydra's programs. First, guess each
   command's name.
   Then find the real one in Chapter 13, and write it down.

| The job | My guess | The command |
|---|---|---|
| Count the lines, words and bytes in a file | | |
| Show the first few lines of a file | | |
| Show the last few lines of a file | | |
| Find the lines that have a word in them | | |
| Put lines in order | | |
| Show a file a screenful at a time | | |
| Show a file's bytes in hex | | |
| Say whether two files are the same | | |
| Show how full the disks are | | |
| Show which tasks are busiest, over and over | | |
| Stop a program by its *name* | | |
| Do nothing for a number of seconds | | |

2. Now use them. The file to work on is `/sd/0/sample/as/hi.s`, a program's source. ✎ Write the command you
   typed, and the answer.

| Find out | The command I typed | The answer |
|---|---|---|
| How many lines it has | | |
| What its first three lines are | | |
| What its last line is | | |
| How many lines have the word `PRINT` in them | | |
| The numbers of the lines where the word `window` appears | | |

3. Make a small file to play with:

```text
0:/> echo pear >/ram/fruit
0:/> echo apple >>/ram/fruit
0:/> echo pear >>/ram/fruit
0:/> echo fig >>/ram/fruit
```

   ✎ Write the command, and what it printed.

| Find out | The command I typed | It printed |
|---|---|---|
| The fruit in alphabetical order | | |
| The same, backwards | | |
| The fruit in order, with each kind only once | | |
| How many bytes the file has | | |
| The file's bytes, in hex | | |

4. ✎ Look at the hex dump. What's the code for the letter `p`? What byte ends each line?

<div class="write"></div>

5. A usage line shows how to type a command. ✎ In the usage line `grep [-chilnsv] [-e] pattern [file ...]`, what
   do the square brackets mean? What does `...` mean? Which part must you always give?

<div class="write l2"></div>

### Questions

1. ✎ **Alone.** `ls` is a program in `/bin`, but `cd` isn't a program at all. What is it, and why can't it be a
   program? The end of Chapter 13, and section 10.14, explain it.

<div class="write l2"></div>

2. ✎ Many commands read their standard input if you don't name a file. Which of the commands above did you use
   that way, after a pipe?

<div class="write l2"></div>

3. ✎ **Alone.** What's the difference between `kill` and `slay`?

<div class="write"></div>

4. ✎ Which three commands in Chapter 13 do you think you'll use most? Why?

<div class="write l2"></div>

> **BEFORE YOU GO:** Name one command you found today that you didn't know you wanted. What would you use it for?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | find the command for a job in Chapter 13 | 1 |
| ☐ | use `wc`, `head`, `tail` and `grep` to find things out about a file | 2 |
| ☐ | put lines in order with `sort`, and count a file's bytes | 3 |
| ☐ | read a hex dump | 3, 4 |
| ☐ | read a usage line | 5 |

> **CHALLENGE:** ★ Which letter do the most programs in `/rom/bin` start with? Work it out with the Hydra, not
> by counting on your fingers. Patterns from Lab 5 will help: `ls /rom/bin/s* | wc -l`. If you've done Lab 6, make a
<!-- if hybasic -->
> `FOR` loop try every letter for you, with `SHELL$`. `CHR$(97)` is `a`, and `CHR$(122)` is `z`.
<!-- if hylang -->
> loop try every letter for you, with `each` and `sh-out`. `(range 97 123)` gives the codes of the letters, and
> `(code-char 97)` is the letter `a`.
<!-- if hyforth -->
> `do` loop try every letter for you. `97 pad c!` puts the letter `a` in memory, and `pad 1` is then a string with one
> letter in it. `s" x" pad 1 setenv` gives it to the command line as `$x`, as in Lab 6, so that `sh` can run
> `ls /rom/bin/$x^* | wc -l`.
<!-- end if -->

</div>
