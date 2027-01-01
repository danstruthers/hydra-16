# Lab 8. Two Consoles, and Windows

> **THIS LAB:** One lesson, after Lab 4. Manual: section 18.2, and Chapter 12, sections 12.1 to 12.4, 12.7 and 12.8.
> You need a Hydra with a Vera X, on a terminal at least 80 columns wide. The **window key** is
> <kbd>CTRL</kbd>-<kbd>]</kbd>: press it, let go, and then press the next key.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat**, all through. Step 1 needs both seats at once. After that, the pair at the
> screen and the pair at the PC do the same steps, and tell each other what looks different.

> **BY THE END** of this lab, you can:
>
> * say what a Hydra's two consoles share, and what each has of its own;
> * open windows, go between them, and close them;
> * show two windows side by side;
> * explain why a program goes on running in a window you can't see.
>
> **Words to know:** A **console** is a screen and a keyboard, with the driver that looks after them. A **window** is a
> screen of its own, with its own shell. A window's **group** is the windows that are shown together. The **chrome** is
> the extra lines that the console can show around the windows. It's a bar, and a heading for each window.

### Do

1. A Hydra with a Vera X has two consoles, one for each seat. Type `cat /dev/consctl` at both seats. ✎ Which lines
   are different? Then send a message to the other seat. At the PC, type the first line. At the screen, type the
   second. ✎ Where did each message appear?

```text
0:/> echo Hello, screen! >'#k/cons'
0:/> echo Hello, PC! >'#c/cons'
```

<div class="write l3"></div>

2. Press <kbd>CTRL</kbd>-<kbd>]</kbd> and then <kbd>?</kbd>, for a list of the window keys. <kbd>Q</kbd> puts it away.
   Then press <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>C</kbd>. ✎ What happened? Which window are you in now?
   <kbd>CTRL</kbd>-<kbd>]</kbd>
   <kbd>W</kbd> lists the windows, and <kbd>Q</kbd> puts the list away.

<div class="write l2"></div>

3. In the new window, type `echo I am the second window`. Then press each of these, and write what you see.

| Keys | What I saw |
|---|---|
| <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>0</kbd> | |
| <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>1</kbd> | |
| <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>W</kbd> | |
| <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>N</kbd> | |

4. In window 0, start something slow: `sleep 30`. ✎ First, guess. Will `sleep` go on running while you're in
   another window? Then go to the other window and type `ps`. Is `sleep` still running? How many tasks are called
   `basic` now, and where is each one?

<div class="write l2"></div>

5. A window's group can have several windows, shown together. In one window, type:

```text
0:/> new-window
0:/> echo layout columns >/dev/wctl
```

   ✎ What does the screen look like now? How do you move the keyboard from one to the other? Then try the other
   layouts: `rows`, `grid`, and `tabs` to go back to one at a time. Which would you use for writing a program in one
   window and running it in another?

<div class="write l3"></div>

6. Give your window a name, and read it back:

```text
0:/> echo my window >/dev/label
0:/> cat /dev/label; echo
```

   The Vera X's screen always has its chrome on. The PC's terminal starts with it off, so there's no bar and there are
   no headings (section 12.7). At the PC, turn it on, and look again:

```text
0:/> echo chrome serial on >/dev/wctl
```

   ✎ Where on the screen did the name appear? What else does the chrome show?

<div class="write"></div>

7. Close the extra windows. Type `bye` in the shell of each one, or press <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>X</kbd>.
   ✎ What happens if you type `bye` in window 0?

<div class="write"></div>

### Questions

1. ✎ **Alone.** The Hydra can run sixteen programs, but you have one screen. How do windows solve that?

<div class="write l2"></div>

2. ✎ **Alone.** What's the difference between a window and a group?

<div class="write l2"></div>

3. ✎ You're in a full-screen program and need to send it a real <kbd>CTRL</kbd>-<kbd>]</kbd>. How?

<div class="write"></div>

4. ✎ `/dev/label` isn't a file on any disk. What is it? What else in `/dev` belongs to your window?

<div class="write l2"></div>

> **BEFORE YOU GO:** You have two windows. How many shells are running? How could you check?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | say what the two consoles share, and send a message from one to the other | 1 |
| ☐ | show the window key's list of commands, and put it away | 2 |
| ☐ | open a new window, go between windows, and list them | 2, 3 |
| ☐ | show that a program goes on running in a window I'm not looking at | 4 |
| ☐ | show two windows side by side, in different layouts | 5 |
| ☐ | give a window a name, and find it in the chrome | 6 |
| ☐ | close a window | 7 |

> **CHALLENGE:** ★ Set up a "workbench", with `edit` in one window and a shell in another, side by side. Write a
> three-line {{language}} program in the first, save it without leaving the editor, and run it in the second. Change it,
> save it, run it again. How many keys does one round trip take?

</div>
