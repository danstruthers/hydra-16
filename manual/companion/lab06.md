# Lab 6. Scripts

> **THIS LAB:** One lesson, and a second for the extra steps, after Lab 5. Manual: Chapter 10, sections 10.11 to 10.14,
> and section 11.7. You need a Hydra. Type `rc` first, because this lab is typed at rc's `%` prompt.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat.** In step 4, each person writes a script of their own. Then someone from the
> other pair reads it, and says what it will do before you run it.

> **BY THE END** of this lab, you can:
>
> * make rc repeat a command, and choose whether to run one;
> * keep commands in a function, or in a script that you can run again tomorrow.
>
> **Words to know:** A **loop** runs the same commands again and again. A **function** is a new command made of
> others. rc keeps it until rc ends. A **script** is a file of commands.

### Do

1. A `for` loop does something for each word in a list. ✎ What does each of these print?

```text
% for(i in 1 2 3) echo number $i
% for(f in /sd/0/sample/*) echo I found $f
```

<div class="write l3"></div>

2. `if` runs a command when another succeeds. `~` is the command that tests whether a word matches a pattern.

```text
% name=Sam
% if(~ $name Sam) echo hello Sam
% if(~ $name S*) echo starts with S
% if(~ $name Ann) echo hello Ann
% if not echo you are not Ann
```

   ✎ First, guess. Which of the lines will print something? Write your guess. Then type them all. Which really
   printed something?

<div class="write l2"></div>

3. A function is a new command, made of others. `$1` is its first argument, and `$*` is all of them.

```text
% fn greet { echo Hello, $1! }
% greet Sam
% fn shout { for(w in $*) echo $w! }
% shout one two three
```

   ✎ What did `shout` print?

<div class="write l2"></div>

4. A script is a file of commands. Make this one with `edit /ram/tour`:

```text
#!/bin/rc
# tour - say what's on each disk
for(d in /rom /ram /sd/0) {
	echo In $d there are:
	ls $d
}
```

   Run it with `rc /ram/tour`. ✎ What does the first line of the script do? What's the `#` line for?

<div class="write l2"></div>

> **SAVE YOUR WORK:** `/ram` forgets, so keep your script. Copy it to your own directory with
> `cp /ram/tour /sd/0/bob`, but with your name. Next time, `cp /sd/0/bob/tour /ram` brings it back. End the lesson
> with Card 10's five steps. On the web emulator, that means **Save card**, and next time **Load…** and **Power cycle
> with these** (section 2.1).

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, type `rc` first, copy `tour` back, and start
> at step 5.

5. Copy your script into `/bin`, to make it a command of its own. Then run it by its name, from anywhere:

```text
% cp /ram/tour /bin/tour
% cd /rom
% tour
```

   ✎ `/bin` is a union of several directories (section 11.7). Which real directory did your script go into? Look
   with `ls /ram/bin`.

   The sample card has no `bin` directory yet. `mkdir /sd/0/bin` makes one. It joins `/bin` the next time the
   Hydra starts, or at once if you type `newns`.

<div class="write"></div>

6. Scripts take arguments too. Change `tour` so that it tours the directories you name, and all three if you name
   none. `$#*` is the number of arguments, and `$*` is the list of them. ✎ Write your new script here.

<div class="write l6"></div>

### Questions

1. ✎ **Alone.** What's the difference between a function and a script? When would you choose each?

<div class="write l2"></div>

2. ✎ In `for(f in /sd/0/sample/*)`, who turned the `*` into a list of names: `for`, `echo`, or the shell?

<div class="write"></div>

3. ✎ **Extra.** Your script is in `/ram/bin`. What happens to it when the Hydra is switched off? Where should a
   script you want to keep go?

<div class="write l2"></div>

4. ✎ **Alone.** What does `while(! ~ $i 0)` mean, word by word? Section 10.11 explains it.

<div class="write l2"></div>

> **BEFORE YOU GO:** When is a script better than a function?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | write a `for` loop over a list, and over files | 1 |
| ☐ | test a word with `~`, and act on the answer with `if` | 2 |
| ☐ | write a function with arguments | 3 |
| ☐ | write a script in a file, and run it | 4 |
| | **Extra steps** | |
| ☐ | make a script a command of my own, in `/bin` | 5 |
| ☐ | give a script arguments, with `$*` and `$#*` | 6 |

> **CHALLENGE:** ★ Write a script `countdown` that counts down from the number it's given to 1, and then prints
> "Lift off!". You'll need `while`. To take 1 away, use `calc`: `` i=`{calc $i - 1} ``. Then make it wait a second
> between numbers.

</div>
