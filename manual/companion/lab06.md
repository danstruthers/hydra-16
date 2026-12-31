# Lab 6. Scripts

> **THIS LAB:** One lesson, and a second for the extra steps, after Labs 5 and 20. Manual: sections 26.3 and 11.7. You
> need a Hydra at its `0:/>` prompt.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat.** In step 4, each person writes a script of their own. Then someone from the
> other pair reads it, and says what it will do before you run it.

> **BY THE END** of this lab, you can:
>
> * run commands from a HyBASIC program, and find out whether they worked;
> * keep a program in a file, and run it by its name, like the Hydra's own commands.
>
> **Words to know:** A **script** is a program in a file, which you run by typing the file's name. A command's
> **status** is a number that says whether it worked: 0 if it did.

### Do

1. `SHELL` runs a command from HyBASIC. So a loop can run one again and again.

```text
0:/> SHELL "echo number 1"
0:/> FOR I = 1 TO 3 : SHELL "echo number" + STR$(I) : NEXT I
```

   ✎ What did the second line print? `STR$` turns a number into a string. Why is it needed here?

<div class="write l2"></div>

2. A program can find out whether a command worked. `STATUS` is the status of the last command that `SHELL` ran.

```text
0:/> SHELL "ls /rom" : PRINT STATUS
0:/> SHELL "ls /nowhere" : PRINT STATUS
0:/> SHELL "ls /nowhere >[2]/dev/null" : IF STATUS = 0 THEN PRINT "yes" ELSE PRINT "no"
```

   ✎ First, guess the last thing that each line will print. Then type them. What did each one really print?

<div class="write l2"></div>

3. `SHELL$` runs a command too. It gives your program what the command printed, as a string.

```text
0:/> D$ = SHELL$("date")
0:/> PRINT "It was "; D$
0:/> PRINT LEFT$(D$, 10)
```

   ✎ Wait a minute, and type the second line again. Is the time right? Why not?

<div class="write l2"></div>

4. Now write a script. Go to your own directory, and make this one with `edit tour`. Its name has no `.bas` at the end,
   because you're going to type the name as a command:

<!-- listing samples/basic/tour -->

```text
#!/bin/basic
' tour - say what's on each disk
FOR I = 1 TO 3
  IF I = 1 THEN D$ = "/rom"
  IF I = 2 THEN D$ = "/ram"
  IF I = 3 THEN D$ = "/sd/0"
  PRINT "In "; D$; " there are:"
  SHELL "ls " + D$
NEXT I
```

   Run it by typing its name, `tour`. The first line of the file says which program should run the rest. ✎ Which
   program is that? What's the second line for?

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

6. Commands take arguments, and so can your script. In it, `ARG$(1)` is the first word after its name, `ARG$(2)` is the
   second, and so on. With no word there, it's `""`. Change `tour` so that `tour /rom/lib` lists only the directory you
   name, and `tour` alone does all three disks. ✎ Write the lines you added.

<div class="write l4"></div>

### Questions

1. ✎ **Alone.** What's the difference between typing a line at the prompt, and putting it in a script? When would you
   choose each?

<div class="write l2"></div>

2. ✎ The script has `"ls " + D$`, with a space after the `ls`. What would go wrong without it? Try it.

<div class="write"></div>

3. ✎ **Extra.** Your script is in `/ram/bin`. What happens to it when the Hydra is switched off? Where should a
   script you want to keep go?

<div class="write l2"></div>

4. ✎ **Alone.** What's the difference between `SHELL` and `SHELL$`? Which one would you use to print a list of files, and
   which to count the letters in one?

<div class="write l2"></div>

> **BEFORE YOU GO:** What does the line `#!/bin/basic` do, at the top of a file?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | run a command from a loop, with `SHELL` | 1 |
| ☐ | find out whether a command worked, with `STATUS` | 2 |
| ☐ | keep what a command printed, with `SHELL$` | 3 |
| ☐ | write a script in a file, and run it by its name | 4 |
| | **Extra steps** | |
| ☐ | make a script a command that works from anywhere, in `/bin` | 5 |
| ☐ | give a script arguments, with `ARG$` | 6 |

> **CHALLENGE:** ★ Write a script `countdown` that counts down from the number it's given to 1, a second at a time, and
> then prints "Lift off!". So `countdown 5` takes five seconds. `VAL` turns the string from `ARG$` into a number, and
> `SLEEP 1` waits for a second. What does your script do if nobody gives it a number? Make it say how to use it.

</div>
