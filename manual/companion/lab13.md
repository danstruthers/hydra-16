# Lab 13. Pictures

> **THIS LAB:** One lesson, and a second for the extra steps, after Lab 3. Manual: Chapter 18, sections 18.1 to 18.4.
> You need a Hydra with a Vera X. The web emulator has one unless it's been turned off in Setup. For the terminal
> emulator, start it with `--vera --view`.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** There's one Vera X screen, so only one seat draws at a time. One pair types at the PC. The other
> pair watches the screen, and sketches what each line will draw *before* it's typed. Swap pairs at step 4. In the
> second lesson, each pair plans a house, and the pairs take turns to draw.

> **BY THE END** of this lab, you can:
>
> * turn on a picture under the text, and draw lines, boxes and circles on it, in colours you choose;
> * find a point on the screen from its two numbers.
>
> **Words to know:** A **bitmap** is a picture made of dots. A point's **coordinates** are its two numbers, *x*
> and *y*. *x* is how far across the point is. The **pen** is the colour that the next shapes are drawn in.

### Do

1. Look at the Vera X's screen. ✎ What's on it, before you do anything? How is it different from the serial
   console?

<div class="write l2"></div>

2. Read the screen's settings: `cat /dev/vid/ctl`. ✎ Copy two of its lines, and say what you think each means.

<div class="write l2"></div>

3. Turn on a bitmap under the text, and draw on it. Each line is a command to the
   screen's `draw` file.

   The screen has a shell of its own, and its text would be in front of your picture, so the first line hides it.
   Nobody can see what they type there while it's hidden, so tell whoever is sitting there. When you've finished,
   `echo text on >/dev/vid/ctl` brings the text back. (If you're typing at the screen's own keyboard, leave the first
   line out, and type `clear` first.)

```text
0:/> echo text off >/dev/vid/ctl
0:/> echo bitmap 320 8 >/dev/vid/ctl
0:/> echo clear 0 >/dev/vid/draw
0:/> echo pen 12 >/dev/vid/draw
0:/> echo circle 160 110 60 >/dev/vid/draw
0:/> echo pen 10 >/dev/vid/draw
0:/> echo box 40 30 280 190 >/dev/vid/draw
0:/> echo pen 11 >/dev/vid/draw
0:/> echo line 40 30 280 190 >/dev/vid/draw
```

   ✎ First, guess. The last line goes from (40, 30) to (280, 190). Will it start at the box's top left corner, or
   at its bottom left? Then type the lines.

<div class="write"></div>

   ✎ Sketch what's on the screen, and label each shape with the command that drew it.

<div class="space s2"></div>

4. ✎ The bitmap is 320 dots wide and 240 high. Where is the dot (0, 0)? Where is (319, 239)? Which way does *y*
   go?

<div class="write l2"></div>

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, start at step 5. If the bitmap has gone, turn it
> on again first, with the first two lines of step 3.

5. ✎ On paper, work out the commands to draw a house. It needs a square for the walls and a triangle of three
   lines for the roof. Give it a filled door with `bar`, and a round window with `disc`. Write the commands here,
   then type them in. Fix them until it looks like a house.

<div class="write l8"></div>

6. Typing `echo ... >/dev/vid/draw` every time is slow. Put the commands for your house in a program instead, one to
<!-- if hybasic -->
   a line. A HyBASIC program can open the file once, and print each command to it. Make `house.bas` with `edit`, in your
   own directory. It begins like this:

```text
OPEN "/dev/vid/draw" FOR OUTPUT AS #1
PRINT #1, "clear 0"
PRINT #1, "pen 14"
```

   The last line is `CLOSE #1`. Then `basic house.bas` draws the whole house at once.
<!-- if hylang -->
   a line. A hylang program can open the file once, and print each command to it. Make `house.hl` with `edit`, in your
   own directory. It begins like this:

```text
(def {d} (open "/dev/vid/draw" :write))
(print-to d "clear 0")
(print-to d "pen 14")
```

   The last line is `(close d)`. Then `hylang house.hl` draws the whole house at once.
<!-- if hyforth -->
   a line. A HyForth program can open the file once, and write each command to it. Make `house.fs` with `edit`, in your
   own directory. It begins like this:

```text
s" /dev/vid/draw" w/o open-file throw constant d
: draw ( addr n -- ) d write-line throw ;
s" clear 0" draw
s" pen 14" draw
```

   The last line is `d close-file throw`. Then `forth house.fs` draws the whole house at once.
<!-- end if -->

   ✎ Why does that work?

<div class="write l2"></div>

7. Write your name on the picture with `text`, and then turn the bitmap off with `echo bitmap off >/dev/vid/ctl`. (That
   brings the text back too.)

### Questions

1. ✎ What does the Vera X add to a Hydra? Name four things.

<div class="write l2"></div>

2. ✎ What's a pixel, or dot? How many are there in a 320 by 240 bitmap?

<div class="write"></div>

3. ✎ **Alone.** `bitmap 320 8` means 320 dots across, and 8 bits for each dot. How many colours can 8 bits choose
   between? How many could 4 bits?

<div class="write l2"></div>

4. ✎ What's the difference between `box` and `bar`? Between `circle` and `disc`?

<div class="write"></div>

5. ✎ **Alone.** The picture is drawn by writing text to a file. What does that make easy that a special drawing program
   wouldn't?

<div class="write l2"></div>

> **BEFORE YOU GO:** Your picture was drawn by writing words to a file. Why keep a drawing as a file of commands,
> when you could keep the picture?

<div class="write l2"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | say how the Vera X's screen differs from the serial console | 1 |
| ☐ | read the screen's settings | 2 |
| ☐ | turn a bitmap on, and draw a circle, a box and a line in the colours I choose | 3 |
| ☐ | find a point from its *x* and *y* | 4 |
| | **Extra steps** | |
| ☐ | plan a drawing on paper, and draw it with filled shapes | 5 |
| ☐ | keep a drawing as a file of commands, and draw it again | 6 |
| ☐ | write on the picture, and turn the bitmap off | 7 |

<!-- if hybasic -->
> **CHALLENGE:** ★ Write a program that draws ten circles, each bigger than the last, each in a different colour. You'll
> need a `FOR` loop, and `STR$` to put each number into its command. Then make them all share a centre... or
> not.
<!-- if hylang -->
> **CHALLENGE:** ★ Write a program that draws ten circles, each bigger than the last, each in a different colour. You'll
> need `dotimes`, and `+` or `print-to` to put each number into its command. Then make them all share a centre... or
> not.
<!-- if hyforth -->
> **CHALLENGE:** ★ Write a program that draws ten circles, each bigger than the last, each in a different colour. You'll
> need a `do` loop. `lib video` has words called `pen` and `circle`, which take their numbers from the stack (section 22.7).
> Then make them all share a centre... or not.
<!-- end if -->

</div>
