# Lab 22. Your Language Meets the Hydra

> **THIS LAB:** One lesson, and a second for the extra steps, after Lab 12, and Lab 17, 19 or 21 for your language.
> Manual: the second chapter of your language: Chapter 20 (HyForth), Chapter 22 (hylang) or Chapter 24 (HyBASIC). You
> need a Hydra, with sound for the extra steps, and a Vera X for step 8. Choose **one** language for the whole lab.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My language <span class="short"></span></p>

> **YOUR TEAM:** One job each. Share out steps 1 to 4, and find out how to do yours from the manual. Whoever has step
> 3 can make a file to read with `echo`. Then show the others the line that worked, and write down all four. If your
> team knows two languages, use one at each seat, and compare the lines.

> **BY THE END** of this lab, you can do these things from your language:
>
> * run another program, and use what it prints;
> * write a file, and read it back;
> * clear the screen, and print where you choose, in colour.
>
> **Words to know:** A **library** is a set of extra words that a language loads only when you ask for it. The
> **shell** is the program that runs commands, like rc.

Each step is a job to do *from your language*. The manual's chapter has what you need. Your job is to find it, try
it, and write down the line or lines that worked. Start with the chapter's headings, because most jobs have a
section of their own. If you're still stuck, ask your teacher for a hint.

### Do

1. **Run a command.** Make your language run the shell command `date`, and show what it printed.

<div class="write l2"></div>

2. **Write a file.** Write three lines of text into `/ram/log.txt`. Leave your language, and check with `cat`.

<div class="write l3"></div>

3. **Read it back.** Read `/ram/log.txt` from your language, and print each line with its line number in front.

<div class="write l4"></div>

4. **The screen.** ✎ First, guess: will your language need a library for this, or are the words built in? Then
   clear the screen, and print your name near the middle of it, in a colour. Were you right?

<div class="write l3"></div>

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, start at step 5.

5. **Sound.** Play three notes, one after another: C, E and G.

<div class="write l3"></div>

6. **Time.** Print "Ready...", wait two seconds, and print "Go!".

<div class="write l2"></div>

7. **Two things at once.** Print a dot every half second, until somebody presses a key. Look for the section about
   **events** in the chapter.

<div class="write l3"></div>

8. **A picture.** You need a Vera X for this one. Turn on a bitmap, and draw a box with a circle inside it. If the
   screen's own text is in the way, `echo text off >/dev/vid/ctl` hides it, and `text on` brings it back. Don't hide it from
   anyone who's typing at the screen.

<div class="write l4"></div>

9. ✎ Put three of these together into one small program, in a file in your own directory. Say
   what it does.

<div class="write l3"></div>

### Questions

1. ✎ Which job was easiest in your language? Which was hardest? Why do you think that was?

<div class="write l3"></div>

2. ✎ Did your language need a library for any of these? Which, and how did you load it?

<div class="write l2"></div>

3. ✎ **Alone.** In Lab 12 you played notes by writing to `/dev/sndctl`. In Lab 13 you drew by writing to
   `/dev/vid/draw`. Could your language have done these jobs *that* way, with nothing but its file words? What does
   that tell you about how the libraries work?

<div class="write l3"></div>

4. ✎ **Alone.** What happens when your program asks for something that isn't there? It might be a file that doesn't
   exist, or a picture on a Hydra with no Vera X. How can the program find out, and carry on?

<div class="write l2"></div>

> **BEFORE YOU GO:** Which of today's jobs did your language make easy? Write the line that did it.

<div class="write l2"></div>

<div class="keep">

### Check yourself

| ☐ | In my language, I can | Step |
|---|---|---|
| ☐ | run another program, and use what it prints | 1 |
| ☐ | write a file, and read it back | 2, 3 |
| ☐ | control the screen: clear it, move the cursor, change colour | 4 |
| | **Extra steps** | |
| ☐ | make a sound | 5 |
| ☐ | wait for a time | 6 |
| ☐ | wait for a key and for a time at once | 7 |
| ☐ | draw a picture | 8 |
| ☐ | put three jobs together in a program, in a file | 9 |

> **CHALLENGE:** ★ Do steps 1, 2 and 5 again in one of the *other* two languages. Then make a table of your own,
> with a row for each job and a column for each language. Which language's line would you rather explain to a
> friend?

</div>
