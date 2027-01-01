# Lab 6. Scripts

> **THIS LAB:** One lesson, and a second for the extra steps, after Labs 5 and 20. Manual: sections 24.3 and 11.7. You
> need a Hydra at its `0:/>` prompt.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat.** In step 4, each person writes a script of their own. Then someone from the
> other pair reads it, and says what it will do before you run it.

> **BY THE END** of this lab, you can:
>
> * run commands from a hylang program, and find out whether they worked;
> * keep a program in a file, and run it by its name, like the Hydra's own commands.
>
> **Words to know:** A **script** is a program in a file, which you run by typing the file's name. A command's
> **status** is a number that says whether it worked: 0 if it did.

### Do

1. `sh` runs a command from hylang. So a loop can run one again and again. `dotimes` does something a number of times,
   and `i` counts them, from 0:

```text
0:/> (sh "echo number 1")
0:/> (dotimes {i 3} (sh (+ "echo number " i)))
```

   ✎ What did the second line print? What does `+` do here, with a string first?

<div class="write l2"></div>

2. A program can find out whether a command worked. The value of `sh` is the command's status.

```text
0:/> (sh "ls /rom")
0:/> (sh "ls /nowhere")
0:/> (if (== 0 (sh "ls /nowhere >[2]/dev/null")) "yes" "no")
```

   ✎ First, guess what each line will show after `=>`. Then type them. What did each one really show?

<div class="write l2"></div>

3. `sh-out` runs a command too. It gives your program what the command printed, as a string.

```text
0:/> (def {d} (sh-out "date"))
0:/> (print "It was" d)
0:/> (print (substring d 0 10))
```

   ✎ Wait a minute, and type the second line again. Is the time right? Why not?

<div class="write l2"></div>

4. Now write a script. Go to your own directory, and make this one with `edit tour`. Its name has no `.hl` at the end,
   because you're going to type the name as a command. `each` does something for every item of a list:

<!-- listing samples/hylang/tour -->

```text
#!/bin/hylang
; tour - say what's on each disk
(each {d {"/rom" "/ram" "/sd/0"}}
  (do
    (print "In" d "there are:")
    (sh (+ "ls " d))))
```

   `do` holds the two things that it does each time. Run the script by typing its name, `tour`. The first line of the file
   says which program should run the rest. ✎ Which program is that? What's the second line for?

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

6. Commands take arguments, and so can your script. In it, `args` is a list. Its first item is the script's own name, and
   the words after that are the rest, so `(tail args)` is the words alone. With no words, that's the empty list, and `if`
   takes an empty list as false. Change `tour` so that `tour /rom/lib` lists only the directory you name, and `tour`
   alone does all three disks. ✎ Write the lines you changed.

<div class="write l4"></div>

### Questions

1. ✎ **Alone.** What's the difference between typing a line at the prompt, and putting it in a script? When would you
   choose each?

<div class="write l2"></div>

2. ✎ The script has `(+ "ls " d)`, with a space after the `ls`. What would go wrong without it? Try it.

<div class="write"></div>

3. ✎ **Extra.** Your script is in `/ram/bin`. What happens to it when the Hydra is switched off? Where should a
   script you want to keep go?

<div class="write l2"></div>

4. ✎ **Alone.** What's the difference between `sh` and `sh-out`? Which one would you use to print a list of files, and
   which to count the letters in one?

<div class="write l2"></div>

> **BEFORE YOU GO:** What does the line `#!/bin/hylang` do, at the top of a file?

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | run a command from a loop, with `sh` | 1 |
| ☐ | find out whether a command worked, from the value of `sh` | 2 |
| ☐ | keep what a command printed, with `sh-out` | 3 |
| ☐ | write a script in a file, and run it by its name | 4 |
| | **Extra steps** | |
| ☐ | make a script a command that works from anywhere, in `/bin` | 5 |
| ☐ | give a script arguments, with `args` | 6 |

> **CHALLENGE:** ★ Write a script `countdown` that counts down from the number it's given to 1, a second at a time, and
> then prints "Lift off!". So `countdown 5` takes five seconds. `val` turns a string from `args` into a number, and
> `(sleep 1)` waits for a second. What does your script do if nobody gives it a number? Make it say how to use it.

</div>
