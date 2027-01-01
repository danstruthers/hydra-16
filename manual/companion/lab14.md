# Lab 14. Pins, and the System's Own Files

> **THIS LAB:** One lesson, and a second for the extra steps, after Lab 10. Manual: Chapter 19,
> sections 19.1, 19.2, 19.5, 19.7 and 19.8. You need a real Hydra, an LED, a 2.2K resistor and three wires for Part A.
> On an emulator, do only steps 1 and 2 of Part A. Part B works anywhere.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** Do steps 1 and 2 together. Then split up. One pair wires the LED in step 3, with the Hydra's power
> off. The other pair checks the wiring against the manual before the power goes on. While the power is off, the PC
> is free. So the pair that isn't wiring can do step 6 on the web emulator. Swap in the next lesson.

> **BY THE END** of this lab, you can:
>
> * switch a pin of the I/O header on and off from the keyboard;
> * wire an LED to a pin safely, and make it blink;
> * look at a running program through the files the kernel makes for it.
>
> **Words to know:** The **I/O header** is the row of pins on the Hydra's board, J27. You connect your own
> circuits to it. A **pin** is one of its wires. A program can switch a pin on and off, or read it. An **LED** is a
> small light that lets current through one way only.

### Do: Part A, a light on a pin

1. ⚠ First read the caution in section 19.1. Then make pin PA2 an output, and switch it on and off:

```text
0:/> echo out 2 >/dev/gpio/ctl
0:/> echo 1 >/dev/gpio/2
0:/> cat /dev/gpio/2
0:/> echo 0 >/dev/gpio/2
0:/> cat /dev/gpio/ctl
```

   ✎ What does the `ctl` file tell you about the eight pins?

<div class="write l2"></div>

2. ✎ On the header J27, which pin number is PA2? Which is +5 V, and which is ground? The table in section 19.1
   tells you.

<div class="write"></div>

3. With the power **off**, wire the LED the way section 19.1 shows. It goes from +5 V, through the 2.2K resistor,
   through the LED, to PA2. ✎ Draw your circuit. Which leg of the LED goes towards +5 V?

<div class="space s2"></div>

4. Switch on, and make PA2 an output again. ✎ First, guess: which will light the LED, 0 or 1? Then write 0 to it,
   and then 1. Which one lights the LED? Why is it "the wrong way round"?

<div class="write l2"></div>

<!-- if hybasic -->
5. Make it blink. Type this program at the prompt:

```text
0:/> NEW
0:/> 10 SHELL "echo 0 >/dev/gpio/2" : SLEEP 1
0:/> 20 SHELL "echo 1 >/dev/gpio/2" : SLEEP 1
0:/> 30 GOTO 10
0:/> RUN
```

   `GOTO 10` goes back to line 10, so the program goes round for ever. ✎ How do you stop it? How would you
   make it blink faster?
<!-- if hylang -->
5. Make it blink. Type these lines at the prompt. The first makes a function that turns the pin to a level, 0 or 1, and
   then waits a second:

```text
0:/> (fun {light level} {do (sh (+ "echo " level " >/dev/gpio/2")) (sleep 1)})
0:/> (while T (do (light 0) (light 1)))
```

   `T` is always true, so the `while` goes round for ever. ✎ How do you stop it? How would you make it blink faster?
<!-- if hyforth -->
5. Make it blink. Type these lines at the prompt. `light` and `dark` each set the pin, and then wait a second:

```text
0:/> lib hydra
0:/> lib facility
0:/> : light ( -- ) s" echo 0 >/dev/gpio/2" sh drop 1000 ms ;
0:/> : dark ( -- ) s" echo 1 >/dev/gpio/2" sh drop 1000 ms ;
0:/> : blink ( -- ) begin light dark again ;
0:/> blink
```

   `begin` ... `again` goes round for ever. ✎ How do you stop it? How would you make it blink faster?
<!-- end if -->

<div class="write"></div>

### Do: Part B, the system as files

6. The kernel shows each task as files. Type `ls /proc`. Then look at your own shell. Use the task number that
   `ps` shows for `{{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}`. If there are two, yours is the one whose state is `wait`,
   because it's waiting for `ps` to end:

```text
0:/> ps
0:/> cat /proc/1/status
0:/> cat /proc/1/fd
```

   ✎ What does `status` tell you? Which files does your shell have open? That's what `fd` lists.

<div class="write l3"></div>

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, start at step 7. On an emulator, do steps 7
> and 8 now, in place of steps 3 to 5, and answer all the Questions.

7. The environment is a directory of variables. ✎ What's in it? What does `cat /env/prompt` show?

<div class="write l2"></div>

8. Set the clock. Use today's date and the time now, in exactly this form:

```text
0:/> echo 2026-10-12 09:41:00 >/dev/time
0:/> date
0:/> cat /dev/rtc
```

   ✎ What did `/dev/rtc` say? Will your Hydra still know the date tomorrow?

<div class="write l2"></div>

### Questions

1. ✎ **Alone.** A pin can be an input or an output. What's the difference? Give one thing you could connect to each.

<div class="write l2"></div>

2. ✎ Why does the LED need a resistor?

<div class="write"></div>

3. ✎ PA0 and PA1 have a second job. What is it? What does it mean for using them as ordinary pins?

<div class="write l2"></div>

4. ✎ **Alone.** `/proc` isn't on any disk. Where do its "files" come from? You used a program in step 6 that reads them
   too. Which one?

<div class="write l2"></div>

5. ✎ **Extra.** You've now seen pins, the clock, tasks and variables, all as files. Why is it useful to make
   everything a file?

<div class="write l3"></div>

> **BEFORE YOU GO:** The LED's pin is a file. Name two other things on the Hydra that you've used as files.

<div class="write"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | make a pin an output, and switch it on and off | 1 |
| ☐ | find the pins on the header | 2 |
| ☐ | wire an LED to a pin safely | 3 |
| ☐ | light the LED, and make it blink | 4, 5 |
| ☐ | look at a task through `/proc` | 6 |
| | **Extra steps** | |
| ☐ | read the environment's variables in `/env` | 7 |
| ☐ | set the clock, and read it | 8 |

> **CHALLENGE:** ★ Wire a push button from PA3 to ground. An input with nothing connected reads 1 (section 19.2).
> So PA3 reads 1 until you press the button, and 0 while you hold it down. Write a program that lights the LED only
<!-- if hybasic -->
> while the button is down. `SHELL$` can read a pin's file. No real Hydra? Then write a program that prints the name of
> every task, by reading `/proc`.
<!-- if hylang -->
> while the button is down. `read-file` can read a pin's file. No real Hydra? Then write a program that prints the name of
> every task, by reading `/proc`.
<!-- if hyforth -->
> while the button is down. `sh-out` can give you what `cat` prints for a pin's file. No real Hydra? Then write a program that
> prints the name of every task, by reading `/proc`.
<!-- end if -->

</div>
