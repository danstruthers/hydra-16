# Lab 23. Three Languages

<!-- if hybasic -->
> **THIS LAB:** An extra, for anyone who wants to compare HyBASIC with the Hydra's other two languages. One lesson,
<!-- if hylang -->
> **THIS LAB:** An extra, for anyone who wants to compare hylang with the Hydra's other two languages. One lesson,
<!-- if hyforth -->
> **THIS LAB:** An extra, for anyone who wants to compare HyForth with the Hydra's other two languages. One lesson,
<!-- end if -->
> and a second for the extra steps, after Lab 21. Manual: Chapter 27. You need a Hydra. Lab 16 or 18 first makes it
> easier.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** Everybody plays the game in step 1. For step 3, split up. One pair reads the game in one language,
> and the other pair reads it in the other. Then make new pairs, with one person from each, and explain your language
> to your new partner. In step 5, only one seat runs anything, because the two share the processor.

> **BY THE END** of this lab, you can:
>
> * type in a program, and run it;
> * read a small program in a language you haven't learned, and say roughly what each line does;
> * give a reason for choosing one language over another.
>
> **Words to know:** HydraOS counts time in **ticks**. A tick is a two-hundredth of a second. A **benchmark** is
> a small program that you time, to compare one language or computer with another.

### Do

1. Type in the guessing game in your language, as a file in your own directory, and run it. It's in section 27.2, 27.3
   or 27.4. ✎ Before you play, guess: if you play as well as you can, what's the most guesses a game will ever need?

<div class="write"></div>

   Then play five games. ✎ Write how many guesses each took.

| Game | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|
| Guesses | | | | | |

2. ✎ What's the best way to play? With that way, what's the *most* guesses you could ever need for a number from
   1 to 100? Why?

<div class="write l3"></div>

3. Now read the game in the two languages you *didn't* type. For each, find the line that does each job, and copy
   it.

| The job | In (language) | In (language) |
|---|---|---|
| Chooses the secret number | | |
| Reads your guess | | |
| Says "Too small." | | |
| Goes round again | | |
| Counts the guesses | | |

> **SAVE YOUR WORK:** Your game is on the SD card, in your own directory, so it's kept. End the lesson with Card 10's
> five steps. On the web emulator, that means **Save card**, and next time **Load…** and **Power cycle with these**
> (section 2.1).

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, start at step 4.

4. Change the game, so that the player has only seven guesses. If they run out, say what the number was. ✎ Write
   the lines you changed or added.

<div class="write l6"></div>

<!-- if hybasic -->
5. Section 27.6 has a counting race. Run it in all three languages on *your* Hydra. Type `forth -l` before the
   HyForth lines, and `hylang` before the hylang ones. ✎ Write the times.
<!-- if hylang -->
5. Section 27.6 has a counting race. Run it in all three languages on *your* Hydra. Type `forth -l` before the
   HyForth lines, and `basic` before the HyBASIC ones. ✎ Write the times.
<!-- if hyforth -->
5. Section 27.6 has a counting race. Run it in all three languages on *your* Hydra. Type `hylang` before the
   hylang lines, and `basic` before the HyBASIC ones. ✎ Write the times.
<!-- end if -->

| Language | Time to count to 10,000 | Times slower than the fastest |
|---|---|---|
| HyForth | | |
| hylang | | |
| HyBASIC | | |

6. ✎ Change each race to count to 40,000 instead. Predict the times first. Were you right? One of the three will
   surprise you with the number it prints. Which one, and why? The note in section 21.3 has the reason.
   hylang's `dotimes` counts to 16,383 at most. So in hylang, count to 10,000 four times, and add up the times:
   `(dotimes {k 4} (print (timed 10000)))`.

<div class="write l3"></div>

### Questions

1. ✎ hylang's game has no loop. How does it go round again?

<div class="write l2"></div>

2. ✎ **Alone.** HyForth's `ask` is the longest of the three ways to read a number. What do HyBASIC and hylang do for
   you that HyForth makes you do yourself?

<div class="write l2"></div>

3. ✎ **Extra.** Why is HyForth so much quicker in the race? What do you give up for that speed?

<div class="write l2"></div>

4. ✎ **Extra.** "The time that matters is yours." What does the manual mean by that?

<div class="write l2"></div>

5. ✎ **Alone.** Which language would you choose for each of these jobs, and why?
   * a quiz for your class
   * working out the 200th Fibonacci number
   * flashing a light a thousand times a second

<div class="write l4"></div>

> **BEFORE YOU GO:** Is there a best programming language? Give a reason.

<div class="write l2"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | type in a program from the manual, run it, and test it | 1 |
| ☐ | work out the best way to play, and why it never needs more than seven guesses | 2 |
| ☐ | read a small program in a language I haven't learned, and find the line that does each job | 3 |
| | **Extra steps** | |
| ☐ | change a program, to add a rule | 4 |
| ☐ | time a piece of a program | 5 |
| ☐ | predict a time, and explain a surprise | 6 |

> **CHALLENGE:** ★ Turn the game round. *You* think of a number, and the Hydra guesses. After each guess, you type
> `s` for too small, `b` for too big or `r` for right. The Hydra should never need more than seven guesses. Write it
> in your language.

</div>
