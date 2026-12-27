# Lab 8. Windows

> **THIS LAB:** One lesson, after Lab 3. Manual: Chapter 10, sections 10.1 to 10.4, 10.7 and 10.8. You need a Hydra, on
> a terminal at least 80 columns wide. The **window key** is <kbd>CTRL</kbd>-<kbd>]</kbd>: press it, let go, and then
> press the next key.

<p class="fields">Name <span></span> Date <span class="short"></span></p>

> **BY THE END** of this lab, you can:
>
> * open windows, go between them, and close them;
> * show two windows side by side;
> * explain why a program goes on running in a window you can't see.
>
> **Words to know:** A **window** is a screen of its own, with its own shell. A window's **group** is the windows
> that are shown together. The **chrome** is the extra lines that the console can show around the windows. It's a
> bar, and a heading for each window.

### Do

1. Press <kbd>CTRL</kbd>-<kbd>]</kbd> and then <kbd>?</kbd>. ✎ What appears? How do you make it go away?

<div class="write"></div>

2. Press <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>C</kbd>. ✎ What happened? Which window are you in now? <kbd>CTRL</kbd>-<kbd>]</kbd>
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
   another window? Then go to the other window and type `ps`. Is `sleep` still running? What does that tell you
   about windows and tasks?

<div class="write l2"></div>

5. A window's group can have several windows, shown together. In one window, type:

```text
/> new-window
/> echo layout columns >/dev/wctl
```

   ✎ What does the screen look like now? How do you move the keyboard from one to the other?

<div class="write l2"></div>

6. Try the other layouts: `rows`, `grid`, and `tabs` to go back to one at a time. ✎ Which would you use for writing
   a program in one window and running it in another?

<div class="write"></div>

7. Give your window a name, and read it back:

```text
/> echo my window >/dev/label
/> cat /dev/label; echo
```

   The serial terminal starts with its chrome off, so there's no bar and there are no headings (section 10.7). Turn
   it on, and look again:

```text
/> echo chrome serial on >/dev/wctl
```

   ✎ Where on the screen did the name appear? What else does the chrome show?

<div class="write"></div>

8. Close the extra windows. Type `bye` in the shell of each one, or press <kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>X</kbd>.
   ✎ What happens if you type `bye` in window 0?

<div class="write"></div>

### Questions

1. ✎ The Hydra can run sixteen programs, but you have one screen. How do windows solve that?

<div class="write l2"></div>

2. ✎ What's the difference between a window and a group?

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
| ☐ | show the window key's list of commands, and put it away | 1 |
| ☐ | open a new window, go between windows, and list them | 2, 3 |
| ☐ | show that a program goes on running in a window I'm not looking at | 4 |
| ☐ | show two windows side by side, in different layouts | 5, 6 |
| ☐ | give a window a name, and turn on the chrome to see it | 7 |
| ☐ | close a window | 8 |

> **CHALLENGE:** ★ Set up a "workbench", with `edit` in one window and a shell in another, side by side. Write a
> three-line rc script in the first, save it without leaving the editor, and run it in the second. Change it,
> save it, run it again. How many keys does one round trip take?

</div>
