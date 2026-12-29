# Lab 3. First Steps

> **THIS LAB:** Two lessons, after Lab 2. Manual: Chapter 6. You need a Hydra at its `/>` prompt. If the terminal says `press
> Enter for a shell`, press <kbd>RETURN</kbd> first.

<p class="fields">Name <span></span> Date <span class="short"></span></p>

> **BY THE END** of this lab, you can:
>
> * type a command, and read what the Hydra says when something goes wrong;
> * stop a program, and tell from the prompt which program is listening;
> * make a file, and keep it on the SD card.
>
> **Words to know:** A **command** is a line that tells the Hydra to do something. Its first word names a program,
> and the words after it are the program's **arguments**. A **prompt**, like `/>`, shows that a program is waiting
> for you to type. A **directory** is a folder of files.

### Do

1. First, guess what the Hydra will say to each command. Then type it, and write down what it really said.

| I typed | My guess | The Hydra said |
|---|---|---|
| `date` | | |
| `echo Hello, Hydra!` | | |
| `ls /sd/0` | | |
| `2 3 + .` | | |
| `free` | | |

2. Now make these mistakes on purpose. Write down each message, and what it's telling you.

| I typed | The Hydra said | Which means |
|---|---|---|
| `dat` | | |
| `LS` | | |
| `2 3 plus .` | | |
| `2 3+ .` | | |
| `cat /ram/nothing` | | |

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
| `rc` | | |
| `basic` | | |
| `hylang` | | |
| `: test` (don't finish it!) | | |

6. Make a file of your own with the screen editor: `edit /ram/me.txt`. Type three lines about yourself. Save it,
   and leave the editor. ✎ Which keys saved it? Which left the editor?

<div class="write"></div>

7. Show your file with `cat`. Then keep it. Make a directory for your work, and copy the file there.
   If you share a Hydra, use your own name in place of `work`, here and in every sheet after this (section 6.12).

```text
/> mkdir /sd/0/work
/> cp /ram/me.txt /sd/0/work/me.txt
/> ls -l /sd/0/work
```

   ✎ What does `ls -l` tell you about your file?

<div class="write l2"></div>

> **SAVE YOUR WORK:** Your file is on the SD card, in `/sd/0/work`, so it's kept. On the web emulator, also open
> **Setup…** and press **Save card** before you close the page. At the start of the next lesson, press **Load…** there,
> choose your card, and press **Power cycle with these**. On a shared Hydra, keep it in your own directory. Card 10 has
> the steps for the end of the lesson.

8. Run `/sd/0/sample/c/chorus`. ✎ What goes wrong the first time, and what puts it right?

<div class="write l3"></div>

### Questions

1. ✎ What is a prompt? What does the Hydra's prompt tell you, apart from "I'm ready"?

<div class="write l2"></div>

2. ✎ You type `echo one >/ram/f`, and then `echo two >/ram/f`. What's in the file? What if the second line had used
   `>>`?

<div class="write l2"></div>

3. ✎ Why is `/ram` a bad place to keep your work? Where's a good place, on your Hydra?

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
| ☐ | look at a file, copy it, and keep it on the SD card | 7 |
| ☐ | run a program that has several tasks, and say why its output was mixed up | 8 |

> **CHALLENGE:** ★ In HyForth, define a word that prints your name: `: me ." ..." ;`. In HyBASIC, write a
> two-line program that prints your name five times. In hylang, make it print your name with `(print ...)`.
> Which felt most natural?

</div>
