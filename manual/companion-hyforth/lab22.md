# Lab 22. HyForth Meets the Hydra

> **THIS LAB:** One lesson, and a second for the extra steps, after Labs 6, 12 and 21. Manual: Chapter 22. You need a
> Hydra, with sound for the extra steps, and a Vera X for step 8.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** One job each. Share out steps 1 to 4, and find out how to do yours from the manual. Whoever has step
> 3 can make a file to read with `echo`. Then show the others the line that worked, and write down all four.

> **BY THE END** of this lab, you can do these things in a HyForth program:
>
> * run another program, and work with what it prints;
> * write a file, and read it back;
> * clear the screen, and print where you choose, in colour.
>
> **Words to know:** A **library** is a set of words that somebody else has written. `lib facility` makes the words of the
> library `facility` yours. An **event** is something that can happen at any moment, such as a key or the end of a wait,
> which a program can ask to be told about.

Each step is a job to do in HyForth. Chapter 22 has what you need. Your job is to find it, try it, and write down the
line or lines that worked. Start with the chapter's headings, because most jobs have a section of their own. The table in
section 22.1 says which library has what. If you're still stuck, ask your teacher for a hint.

### Do

1. **Run a command.** Print `There are 73 programs.` The 73 mustn't be in your line. Make the Hydra count the names in
   `/rom/bin`, and use what it prints.

<div class="write l2"></div>

2. **Write a file.** Write three lines of text into `/ram/log.txt`, without `echo` or `sh`. Check with `cat`.

<div class="write l4"></div>

3. **Read it back.** Read `/ram/log.txt` in a program, and print each line with its line number in front.

<div class="write l5"></div>

4. **The screen.** ✎ First, guess: which three words will you need, to clear the screen, move the cursor and
   choose a colour? Then print your name near the middle of the screen, in a colour. Were you right?

<div class="write l3"></div>

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, start at step 5.

5. **Sound.** Play three notes, one after another: C, E and G.

<div class="write l3"></div>

6. **Time.** Print "Ready...", wait two seconds, and print "Go!".

<div class="write l2"></div>

7. **Two things at once.** Print a dot every half second, until somebody presses a key. Look for the section about
   **events** in the chapter.

<div class="write l4"></div>

8. **A picture.** You need a Vera X for this one. Turn on a bitmap, and draw a box with a circle inside it. If the
   screen's own text is in the way, `text-off` hides it, and `text-on` brings it back. Don't hide it from anyone
   who's typing at the screen.

<div class="write l4"></div>

9. ✎ Put three of these together into one small program, in a file in your own directory. Say
   what it does.

<div class="write l3"></div>

### Questions

1. ✎ Which job was easiest? Which was hardest? Why do you think that was?

<div class="write l3"></div>

2. ✎ To read a file, you gave `read-line` a place in memory, and its size. What happens to a line that's longer than that?
   Try it.

<div class="write l2"></div>

3. ✎ **Alone.** In Lab 12 you played notes by writing to `/dev/sndctl`. In Lab 13 you drew by writing to
   `/dev/vid/draw`. Could HyForth have done these jobs *that* way, with nothing but the words for files? What does that
   tell you about how `tune` and `circle` work?

<div class="write l3"></div>

4. ✎ **Alone.** What happens when your program asks for something that isn't there? It might be a file that doesn't
   exist, or a picture on a Hydra with no Vera X. What does `throw` do with an *ior*? How can a program find out, and
   carry on? Look for `catch` in section 21.15.

<div class="write l2"></div>

> **BEFORE YOU GO:** Which of today's jobs did HyForth make easy? Write the line that did it.

<div class="write l2"></div>

<div class="keep">

### Check yourself

| ☐ | In a HyForth program, I can | Step |
|---|---|---|
| ☐ | run another program, and work with what it prints | 1 |
| ☐ | write a file, and read it back | 2, 3 |
| ☐ | control the screen: clear it, move the cursor, change colour | 4 |
| | **Extra steps** | |
| ☐ | make a sound | 5 |
| ☐ | wait for a time | 6 |
| ☐ | wait for a key and for a time at once | 7 |
| ☐ | draw a picture | 8 |
| ☐ | put three jobs together in a program, in a file | 9 |

> **CHALLENGE:** ★ Do steps 5 and 8 again *without* the libraries `sound` and `video`. Write lines of text to
> `/dev/sndctl` and `/dev/vid/draw` instead, as you did in Labs 12 and 13. Put each way of writing a line in a word,
> so that your program is still easy to read. Which way would you rather explain to a friend?

</div>
