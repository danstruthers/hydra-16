# Lab 3. First Steps

> **THIS LAB:** Two lessons, after Lab 2. Manual: Chapter 8. You need a Hydra at its `0:/>` prompt. If the terminal says
> `press Enter for a shell`, press <kbd>RETURN</kbd> first.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** In the first lesson, use Card 10's four jobs, and change at every step. In the second, work as **a
> pair at each seat**. Everybody needs a file and a directory of their own, so do steps 6 and 7 once for each person.
> Do step 8 at one seat only, with everybody watching.

> **BY THE END** of this lab, you can:
>
> * type a command, and read what the Hydra says when something goes wrong;
> * stop a program, and tell from the prompt which program is listening;
> * make a file, and keep it on the SD card.
>
> **Words to know:** A **command** is a line that tells the Hydra to do something. Its first word names a program,
> and the words after it are the program's **arguments**. A **prompt**, like `0:/>`, shows that a program is waiting
> for you to type. A **directory** is a folder of files.

### Do

1. First, guess what the Hydra will say to each command. Then type it, and write down what it really said.

| I typed | My guess | The Hydra said |
|---|---|---|
| `date` | | |
| `echo Hello, Hydra!` | | |
| `ls /sd/0` | | |
<!-- if hybasic -->
| `PRINT 2 + 3` | | |
<!-- if hylang -->
| `(+ 2 3)` | | |
<!-- if hyforth -->
| `2 3 + .` | | |
<!-- end if -->
| `free` | | |

<!-- if hybasic -->
2. Now make these mistakes on purpose. Write down each message, and what it's telling you. One of them gives no message
   at all. What does it do instead?
<!-- if hylang -->
2. Now make these mistakes on purpose. Write down each message, and what it's telling you. The last one gives no message
   at all. The Hydra is waiting for something, and its new prompt shows you what. Type it, and press <kbd>RETURN</kbd>.
<!-- if hyforth -->
2. Now make these mistakes on purpose. Write down each message, and what it's telling you. The last one gives no message
   at all. The Hydra is waiting for something, and its prompt has gone. Type `;`, and press <kbd>RETURN</kbd>.
<!-- end if -->

| I typed | The Hydra said | Which means |
|---|---|---|
| `dat` | | |
| `LS` | | |
<!-- if hybasic -->
| `PRNT 2 + 3` | | |
| `PRINT 2 plus 3` | | |
| `cat /ram/nothing` | | |
<!-- if hylang -->
| `cat /ram/nothing` | | |
| `(plus 2 3)` | | |
| `(+ 2 3` | | |
<!-- if hyforth -->
| `cat /ram/nothing` | | |
| `2 3 plus .` | | |
| `: hello 2 3` | | |
<!-- end if -->

   Then bring back a line and fix it. Press <kbd>↑</kbd> until `LS` comes back, change it to `ls`, and press
   <kbd>RETURN</kbd>.

3. Type `sleep 100`. ✎ How do you get the prompt back without waiting?

<div class="write"></div>

4. Type `cat`, with nothing after it. Type a few lines. ✎ What does it do with them? How do you make it stop?

<div class="write l2"></div>

> **END OF LESSON ONE:** That's the first half of this lab. Before you go, answer question 4 in the Questions below.
> Nothing needs saving yet. In the second lesson, start at step 5.

5. Start each program, look at its prompt, and leave it again.

| To start it | Its prompt | To leave it |
|---|---|---|
| `basic` | | |
| `rc` | | |
| `cat` | | |
| `man ls` | | |

6. Make a file of your own with the screen editor: `edit /ram/me.txt`. Type three lines about yourself. Save it,
   and leave the editor. ✎ Which keys saved it? Which left the editor?

<div class="write"></div>

7. Show your file with `cat`. Then keep it. Make a directory of your own on the SD card, with your name in small
   letters. Copy the file there, and go there with `cd`. This is how Bob does it. Type your own name in place of
   `bob`, here and in every sheet after this (section 8.12).

```text
0:/> mkdir /sd/0/bob
0:/> cp /ram/me.txt /sd/0/bob
0:/> cd /sd/0/bob
0:/bob> ls -l
```

   The prompt shows whose directory you're in. From now on, start every lesson with `cd` to your own directory. If
   you're in a team, make one directory more, `/sd/0/team`, for the work you do together.
   ✎ What does `ls -l` tell you about your file?

<div class="write l2"></div>

> **SAVE YOUR WORK:** Your file is on the SD card, in your own directory, so it's kept. End the lesson with Card 10's
> five steps. On the web emulator, that means **Save card**, and next time **Load…** and **Power cycle with these**
> (section 2.1).

8. Run `/sd/0/sample/c/chorus`. ✎ What goes wrong the first time, and what puts it right?

<div class="write l3"></div>

### Questions

1. ✎ What is a prompt? What does the Hydra's prompt tell you, apart from "I'm ready"?

<div class="write l2"></div>

2. ✎ **Alone.** You type `echo one >/ram/f`, and then `echo two >/ram/f`. What's in the file? What if the second line
   had used `>>`?

<div class="write l2"></div>

3. ✎ **Alone.** Why is `/ram` a bad place to keep your work? Where's a good place, on your Hydra?

<div class="write l2"></div>

4. ✎ You type a command, and the Hydra says `not found`. Give three things that might be wrong.

<div class="write l3"></div>

5. ✎ Where would you look to find out what the command `wc` does?

<div class="write"></div>

> **BEFORE YOU GO:** You've typed a command, and nothing happens. What three things do you try?

<div class="write l2"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | type a command, and say what the Hydra told me | 1 |
| ☐ | read an error message, and say what went wrong | 2 |
| ☐ | bring back a line with <kbd>↑</kbd>, and fix it | 2 |
| ☐ | stop a program, and end my typing | 3, 4 |
| ☐ | tell from the prompt which program is listening, and leave it | 5 |
| ☐ | make a file with `edit`, save it, and leave the editor | 6 |
| ☐ | look at a file, copy it, and keep it on the SD card, in a directory of my own | 7 |
| ☐ | run a program that has several tasks, and say why its output was mixed up | 8 |

<!-- if hybasic -->
> **CHALLENGE:** ★ A line that starts with a number is kept, as part of a program. Type `10 PRINT "Sam"`, but with your
> own name, and then `20 GOTO 10`. First, guess what `RUN` will do. Then type `RUN`. How do you stop it? What does the
> Hydra say when you do, and what does the number in it mean? Last, put a `;` at the end of line 10, and run it again.
<!-- if hylang -->
> **CHALLENGE:** ★ `while` does something again and again, for as long as its test is true. `T` means true. First, guess
> what `(while T (print "Sam"))` will do. Then type it, with your own name. How do you stop it? What does the Hydra say
> when you do? Last, bring the line back, change `print` to `write`, and run it again. What's the difference between the
> two? How do you put a space after each name?
<!-- if hyforth -->
> **CHALLENGE:** ★ `:` makes a new word, and `begin` ... `again` does what's between them again and again. First, guess what
> these two lines will do. Then type them, with your own name:
>
> `: me ( -- ) begin ." Sam " again ;`
>
> `me`
>
> How do you stop it? Is the word `me` still there afterwards? Last, make another word, with `cr` just before `again`. What's
> the difference between the two?
<!-- end if -->

</div>
