# Lab 4. From Power to Prompt

> **THIS LAB:** One lesson, and a second for the extra steps, after Lab 3. Manual: Chapter 9, sections 9.1 to 9.3 and
> 9.5 (dip into 9.4 for the messages). You need a Hydra at its prompt.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat.** Both seats are on the same Hydra, so both lists of tasks show the same
> programs. Before you type `kill` in step 4, read the task's number and name aloud, and wait until the other pair
> says "yes".

> **BY THE END** of this lab, you can:
>
> * read the Hydra's start-up messages, and say what the main ones mean;
> * list the tasks, and say what each one is for;
> * start a program in the background, find it, and stop it.
>
> **Words to know:** A **task** is a program that's running, with memory of its own. The **kernel** is the heart
> of HydraOS. It gives each task its turn. A **driver** is a program that looks after a device.

### Do

1. The Hydra keeps a copy of everything it printed as it started. Read it again:

```text
0:/> cat /dev/kmesg
```

   ✎ Copy the line that starts `POST`, and the line that says how many RAM modules were found.

<div class="write l2"></div>

2. ✎ First, guess. How many tasks is the Hydra running right now, while it waits at its prompt?

<div class="write"></div>

   Then type `ps`, and fill in the table for every task it lists.

| Task | Name | State | What it's for (sections 9.4 and 9.5) |
|---|---|---|---|
| | | | |
| | | | |
| | | | |
| | | | |
| | | | |
| | | | |
| | | | |
| | | | |
| | | | |
| | | | |

3. If there are two tasks called `{{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}`, one is your shell, and the other belongs to the other seat. ✎ Which one is
<!-- if hybasic hylang -->
   yours? How can you tell from its state? `ps` is in its own list too. Which task is its parent? Is `ps` still running
   now? Section 9.5 will help.
<!-- if hyforth -->
   yours? How can you tell from its state? `ps` was running while it printed the list, but it has no line of its own.
   Whose task did it use? Section 9.5 will help.
<!-- end if -->

<div class="write l2"></div>

4. Start a program that takes a while, and put `&` after it. That leaves it running "in the background". Then look
   for it, and stop it. Type:

```text
0:/> sleep 60 &
0:/> ps
```

   Find the line that says `sleep`. If both seats have started one, there are two. Yours is the one whose parent is
   your own shell. Read its task number aloud, and its name. Type `kill`, a space, and that number. Then type `ps`
   again. Take care: with the wrong number, you could stop somebody else's shell.

   ✎ What state was `sleep` in? Which task was its parent? What happened to it after `kill`?

<div class="write l2"></div>

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, start at step 5.

5. Type `free`. ✎ How much memory can each task have? How many RAM modules does that mean?

<div class="write"></div>

6. Type `cat /dev/ticks`, twice, a few seconds apart. ✎ What are the two numbers? About how many ticks is a second?

<div class="write"></div>

### Questions

1. ✎ The 65C02 can only see 64K at once, but the Hydra has megabytes. How does it reach the rest?

<div class="write l2"></div>

2. ✎ **Alone.** What's a task? How does the Hydra keep sixteen of them from getting in each other's way?

<div class="write l3"></div>

3. ✎ Put these in the order they happen when the Hydra starts: the shell starts; the drivers start; the power-on
   self test; `init` starts; the processor reads the reset vector.

<div class="write l3"></div>

4. ✎ **Alone.** What's a driver? Name three, and the device each looks after.

<div class="write l2"></div>

5. ✎ **Extra.** What happens if the shell in window 0 ends? Why is that a good idea?

<div class="write l2"></div>

6. ✎ **Extra.** What's the kernel's "tick", and what happens on each one?

<div class="write l2"></div>

> **BEFORE YOU GO:** Is the Hydra really doing sixteen things at once? How do you know?

<div class="write l2"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | read the start-up messages, and find the self test's result | 1 |
| ☐ | list the tasks, and say which are drivers, and which is my own shell | 2, 3 |
| ☐ | start a program in the background, find it, and stop it | 4 |
| | **Extra steps** | |
| ☐ | find out how much memory each task has | 5 |
| ☐ | read the kernel's count of ticks, and use it to time a second | 6 |

> **CHALLENGE:** ★ `mods` lists the pieces of HydraOS that live in the paged ROM, and where each is. How many are
> there? `mods | wc -l` counts the lines. Find `forth`, `hylang` and `basic` in the list. Which of the three
> languages takes the most banks? What might that tell you?

</div>
