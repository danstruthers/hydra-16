# Lab 6. Scripts

> **THIS LAB:** One lesson, and a second for the extra steps, after Labs 5 and 20. Manual: sections 22.2, 21.16 and 11.7.
> You need a Hydra at its `0:/>` prompt.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat.** In step 4, each person writes a script of their own. Then someone from the
> other pair reads it, and says what it will do before you run it.

> **BY THE END** of this lab, you can:
>
> * run commands from a HyForth program, and find out whether they worked;
> * keep a program in a file, and run it by its name, like the Hydra's own commands.
>
> **Words to know:** A **script** is a program in a file, which you run by typing the file's name. A command's
> **status** is a number that says whether it worked: 0 if it did.

### Do

1. `sh` runs a command from HyForth. `s"` makes a string, up to the next `"`, and `sh` runs it. So a word can run one again
   and again. `do` ... `loop` does something a number of times:

```text
0:/> lib hydra
0:/> s" echo hello" sh drop
0:/> : greet ( -- ) 3 0 do s" echo hello" sh drop loop ;
0:/> greet
```

   ✎ What did `greet` print? Type `s" echo hello" sh` without the `drop`, and then `.s`. What does `sh` leave on the stack?

<div class="write l2"></div>

2. A program can find out whether a command worked. What `sh` leaves on the stack is the command's status.

```text
0:/> s" ls /rom" sh .
0:/> s" ls /nowhere" sh .
0:/> : there? ( -- ) s" ls /nowhere >[2]/dev/null" sh if ." no" else ." yes" then cr ;
0:/> there?
```

   ✎ First, guess what each line will print last. Then type them. What did each one really print? Why does `if` say "no"
   when the status *isn't* 0?

<div class="write l2"></div>

3. `sh-out` runs a command too. It gives your program what the command printed, as a string.

```text
0:/> : now ( -- ) s" date" sh-out type ;
0:/> now
0:/> : today ( -- ) s" date" sh-out drop 10 type cr ;
0:/> today
```

   ✎ Wait a minute, and type `now` again. Is the time right? What does `drop 10` do to the string?

<div class="write l2"></div>

4. Now write a script. Go to your own directory, and make this one with `edit tour`. Its name has no `.fs` at the end,
   because you're going to type the name as a command:

<!-- listing samples/forth/tour -->

```text
#!/bin/forth
\ tour - say what's on each disk
lib hydra  lib shell
: look ( addr n -- )            \ One directory: its name, and what's in it
  ." In " 2dup type ."  there are:" cr
  s" dir" 2swap setenv
  s" ls $dir" sh drop ;

s" /rom" look
s" /ram" look
s" /sd/0" look
```

   `look` is given a string, and does two things with it. `setenv` puts it in a variable called `dir`, where the command can
   find it as `$dir`. Run the script by typing its name, `tour`. The first line of the file says which program should run the
   rest. ✎ Which program is that? What's the second line for?

<div class="write l2"></div>

> **SAVE YOUR WORK:** Your script is on the SD card, in your own directory, so it's kept. End the lesson with Card 10's
> five steps. On the web emulator, that means **Save card**, and next time **Load…** and **Power cycle with these**
> (section 2.1).

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, start at step 5.

5. Your script runs only while you're in its directory. Try it from somewhere else. Then copy it into `/bin`, where the
   Hydra keeps its commands, and try again:

```text
0:/bob> cd /rom
/rom> tour
/rom> cp /sd/0/bob/tour /bin/tour
/rom> tour
```

   ✎ `/bin` is a union of several directories (section 11.7). Which real directory did your script go into? Look
   with `ls /ram/bin`.

   The SD card's own `bin` directory, `/sd/0/bin`, is part of `/bin` too. (A card without one needs `mkdir /sd/0/bin`
   first, and then `newns`, or a reset.)

<div class="write"></div>

6. Commands take arguments, and so can your script. `argc` leaves how many words there were, counting the script's own
   name. `1 arg` is the first one after the name, as a string. Change `tour` so that `tour /rom/lib` lists only the
   directory you name, and `tour` alone does all three disks. You'll need a word with an `if` in it. ✎ Write the lines you
   changed.

<div class="write l4"></div>

### Questions

1. ✎ **Alone.** What's the difference between typing a line at the prompt, and putting it in a script? When would you
   choose each?

<div class="write l2"></div>

2. ✎ The script has `lib hydra  lib shell` near the top, but at the prompt you never typed `lib shell`. What would go wrong
   without it in the script? Try it. Then type `libs` at the prompt, and say why.

<div class="write l2"></div>

3. ✎ **Extra.** Your script is in `/ram/bin`. What happens to it when the Hydra is switched off? Where should a
   script you want to keep go?

<div class="write l2"></div>

4. ✎ **Alone.** What's the difference between `sh` and `sh-out`? Which one would you use to print a list of files, and
   which to count the letters in one?

<div class="write l2"></div>

> **BEFORE YOU GO:** What does the line `#!/bin/forth` do, at the top of a file?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | run a command from a word, with `sh` | 1 |
| ☐ | find out whether a command worked, from what `sh` leaves | 2 |
| ☐ | use what a command printed, with `sh-out` | 3 |
| ☐ | write a script in a file, and run it by its name | 4 |
| | **Extra steps** | |
| ☐ | make a script a command that works from anywhere, in `/bin` | 5 |
| ☐ | give a script arguments, with `argc` and `arg` | 6 |

> **CHALLENGE:** ★ Write a script `countdown` that counts down from the number it's given to 1, a second at a time, and
> then prints "Lift off!". So `countdown 5` takes five seconds. Lab 20's `ask-number` shows how to turn a string into a
> number, and `1000 ms`, from `lib facility`, waits for a second. What does your script do if nobody gives it a number? Make
> it say how to use it.

</div>
