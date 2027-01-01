# Lab 2. A Hydra on Your PC

<!-- if hybasic -->
> **THIS LAB:** One lesson. Manual: Chapter 2, sections 2.1 and 2.2. You need a PC with a web browser, and your
> class's page for the emulator, `hydra-16-hybasic.html`.
<!-- if hylang -->
> **THIS LAB:** One lesson. Manual: Chapter 2, sections 2.1 and 2.2. You need a PC with a web browser, and your
> class's page for the emulator, `hydra-16-hylang.html`.
<!-- if hyforth -->
> **THIS LAB:** One lesson. Manual: Chapter 2, sections 2.1 and 2.2. You need a PC with a web browser, and your
> class's page for the emulator, `hydra-16-hyforth.html`.
<!-- end if -->

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** This is your team's **practice Hydra**, for the weeks when the real one is still being built. Work
> in pairs. One pair does this lab while the other pair is at the bench, and then you swap. One of you types, and the
> other reads the steps and checks. Change over at every step. If nobody is at the bench, all four of you can share
> the PC, with Card 10's jobs.

> **BY THE END** of this lab, you can:
>
> * start the emulator, and type a command into it;
> * say where a file is safe, and where it isn't;
> * save your SD card to a file, and load it again.
>
> **Words to know:** An **emulator** is a program that makes one computer behave like another. The **RAM disk**,
> `/ram`, is a disk made of memory. The **SD card**, `/sd/0`, is the Hydra's memory card.

### Do

1. Open `{{hybasic: hydra-16-hybasic.html ~ hylang: hydra-16-hylang.html ~ hyforth: hydra-16-hyforth.html}}`. Watch the Hydra start. ✎ What's the last line it prints before it waits for you?

<div class="write"></div>

2. Click in the serial console and press <kbd>RETURN</kbd>. Then type these two lines. ✎ What does each print?

```text
<!-- if hybasic -->
0:/> PRINT 2 + 3
<!-- if hylang -->
0:/> (+ 2 3)
<!-- if hyforth -->
0:/> 2 3 + .
<!-- end if -->
0:/> ls /
```

<div class="write l2"></div>

3. Find each control, try it, and say what happened.

| Control | What happened when I used it |
|---|---|
| **Pause** | |
| The speed menu: **As fast as it goes** | |
| The **size** menu | |
| **Copy text** | |
| **Sound** | |

4. Try an experiment to find where a file survives. Make one file on the RAM disk and one on the SD card:

```text
0:/> echo hello >/ram/a.txt
0:/> echo hello >/sd/0/a.txt
```

   First, guess. After each thing in the table, will each file be kept, or gone? Write your guesses. Then do each
   thing, press <kbd>RETURN</kbd> for a new shell, and look with `ls /ram` and `ls /sd/0`. Write "kept" or "gone". If a
   file has gone, make it again before you try the next thing.

| After | `/ram/a.txt`: my guess | `/ram/a.txt` | `/sd/0/a.txt`: my guess | `/sd/0/a.txt` |
|---|---|---|---|---|
| Pressing **Reset** | | | | |
| Pressing **Power cycle** | | | | |
| Closing the page, and opening it again | | | | |

5. Open **Setup…**. ✎ What hardware does this Hydra have?

<div class="write l2"></div>

6. In Setup, clear the box for the Vera X card, and press **Power cycle with these**. Type `ps`. Then put the Vera X
   back, power cycle, and type `ps` again. ✎ What's different?

<div class="write l2"></div>

7. Now keep a copy of your SD card. In **Setup…**, press **Save card**. Then press **Load…**, choose the file you just
   saved, and press **Power cycle with these**. ✎ What was the file called? Is `/sd/0/a.txt` still there?

<div class="write"></div>

### Questions

1. ✎ What is an emulator? In what way is it the *same* as a real Hydra, and in what ways is it different?

<div class="write l3"></div>

2. ✎ **Alone.** Think about your experiment. Where should you keep work that matters? Why?

<div class="write l2"></div>

3. ✎ **Alone.** What's the difference between **Reset** and **Power cycle**?

<div class="write l2"></div>

4. ✎ You want to take your work home, to another computer. Which button do you need, and what does it give you?

<div class="write l2"></div>

> **BEFORE YOU GO:** Where will you keep your work, from now on?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | start the emulator, and type a command into it | 1, 2 |
| ☐ | use its controls: pause it, speed it up, resize it, copy its text, and turn on its sound | 3 |
| ☐ | reset it and power cycle it, and say where a file is safe, and where it isn't | 4 |
| ☐ | change its hardware in Setup | 5, 6 |
| ☐ | save my SD card to a file, and load it again | 7 |

> **CHALLENGE:** ★ You need the Hydra's files and Node.js for this (section 2.3). Start the terminal emulator with
> `node hydra-os/sim/run.js -i`. Press <kbd>CTRL</kbd>-<kbd>A</kbd> and then <kbd>S</kbd>. What does it show? Then
> press <kbd>CTRL</kbd>-<kbd>A</kbd> <kbd>B</kbd>, type `r`, and then `c`. What were you looking at?

</div>
