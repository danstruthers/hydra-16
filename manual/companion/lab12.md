# Lab 12. Sound

> **THIS LAB:** One lesson, and a second for the extra steps, after Lab 3. Manual: Chapter 17,
> sections 17.1, 17.2, 17.4, 17.6 and 17.7. You need a Hydra with headphones or a speaker. In the web emulator, press
> **Sound** first, and set the speed to **Real time**.

<p class="fields">Name <span></span> Team <span class="short"></span> Date <span class="short"></span> My first job <span class="short"></span></p>

> **YOUR TEAM:** **A pair at each seat.** The sound chip has eight channels, 0 to 7, and you share it. The pair at
> the screen uses channels 0 to 3. The pair at the PC uses 4 to 7, so wherever this sheet says channel 0, type 4. If
> `play` says `channels busy`, you've used the other pair's.

> **BY THE END** of this lab, you can:
>
> * play a note, choose its instrument, and stop it, by writing to the sound driver;
> * play a tune written as text.
>
> **Words to know:** A **semitone** is the smallest step between two notes on a piano, from one key to the very
> next. **MML** is a way of writing a tune as text. It uses letters for the notes, and a few signs for how long
> and how high they are.

### Do

1. Play one note, by hand. Each line is a command to the sound driver.

```text
0:/> echo patch 0 0 >/dev/sndctl
0:/> echo note 0 60 >/dev/sndctl
0:/> echo off 0 >/dev/sndctl
```

   ✎ What did each of the three lines do? What are the two numbers after `note`?

<div class="write l2"></div>

2. Note 60 is middle C. First, guess the number of each of these notes. Then work out the real numbers with the
   table in section 17.2.

| Note | My guess | Its number |
|---|---|---|
| The D above middle C | | |
| The A that an orchestra tunes to | | |
| The C an octave above middle C | | |
| The C an octave below | | |

3. Change the instrument. `patch 0 40` is a violin. ✎ Try five more patch numbers from the list in section 17.4.
   Write down which you tried and what you heard.

<div class="write l3"></div>

4. `play -m` plays music written as text, in MML. Try these:

```text
0:/> play -m 0 'o4 l8 c d e f g a b > c'
0:/> play -m 0 'I40 o5 l4 c c g g a a g2'
0:/> play -c 0 c e g
```

   ✎ What does each of these mean in the first line: `o4`, `l8`, `>`? What did the third line play?

<div class="write l3"></div>

> **EXTRA STEPS:** That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**.
> The steps below are for a second lesson, if you have one. In it, press **Sound** again in the web emulator, and
> start at step 5.

5. ✎ Write a tune of your own in MML. Give it at least eight notes, at least two different lengths and one rest.
   Play it, change it until you like it, and copy it here.

<div class="write l2"></div>

6. A **score** is a file with a tune for several channels at once. Make this one with `edit /ram/round.mml`:

```text
#tempo 120
A I0 o4 l4 c d e c | c d e c | e f g2 | e f g2
B I40 o3 l2 c g | c g | c g | c g
```

   Then play it: `play /ram/round.mml`. ✎ What are the `A` and `B` at the start of the lines? What does `#tempo`
   set?

<div class="write l2"></div>

7. Play a round, with one part at each seat. The pair at the PC types the first line, and the pair at the screen types
   the second. The PC presses <kbd>RETURN</kbd>. The screen counts two bars, "one, two, three, four, one, two, three,
   four", and then presses <kbd>RETURN</kbd>. In a team with one seat, end the first line with `&`.

```text
0:/> play -m 4 'o4 l4 c d e c c d e c e f g2 e f g2'
0:/> play -m 0 'o4 l4 c d e c c d e c e f g2 e f g2'
```

   ✎ Did the two parts stay together? What does the score in step 6 do for you, that you had to do here?

<div class="write l2"></div>

8. Play the song that comes with HydraOS: `play /rom/songs/scom.zsm`. It uses channels 0 and 1, so at the PC, ask the
   other pair first. Press <kbd>CTRL</kbd>-<kbd>C</kbd> to stop it.

### Questions

1. ✎ The YM2151 is an "FM synthesizer" with eight voices. What does "eight voices" let it do?

<div class="write l2"></div>

2. ✎ **Alone.** What's a patch? What's a channel?

<div class="write l2"></div>

3. ✎ **Alone.** Note 69 sounds at 440 Hz. What does "440 Hz" mean? What note would sound at 880 Hz?

<div class="write l2"></div>

4. ✎ A `.mml` file is text that people can read. A `.zsm` file isn't. What's in a ZSM file, and why does the Hydra
   have both?

<div class="write l2"></div>

5. ✎ In the web emulator, why should the speed be **Real time** when you play music?

<div class="write"></div>

> **BEFORE YOU GO:** What's the difference between writing a tune down and recording it?

<div class="write l2"></div>

<div class="keep">

### Check yourself

| ☐ | I can | Step |
|---|---|---|
| ☐ | play a note, and stop it, by writing to `/dev/sndctl` | 1 |
| ☐ | work out a note's number | 2 |
| ☐ | choose an instrument | 3 |
| ☐ | play a tune in MML, with octaves and lengths | 4 |
| | **Extra steps** | |
| ☐ | write a tune of my own in MML, with two lengths and a rest | 5 |
| ☐ | write a score for two channels, and play it | 6 |
| ☐ | play a round, with one part at each seat | 7 |
| ☐ | play a ZSM file, and stop it | 8 |

> **CHALLENGE:** ★ Add a third line to the score, for a drum. In MML, `x` plays a General MIDI drum (section 17.6),
> and section 17.4 lists the drums. Then turn your score into a ZSM file with `play -o`, and play that. Which file is
> bigger?

</div>
