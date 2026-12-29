# Project 6. A Traffic Light

> **THIS PROJECT:** Three lessons, after Lab 14. Manual: sections 19.1 and 19.2. You need a real Hydra, three LEDs,
> three 2.2K resistors, and wire. The LEDs are red, amber and green. ⚠ Read the caution in section 19.1, and wire
> with the power off. You'll run a traffic light from a HyBASIC program.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

> **NOTE:** No real Hydra? Do the whole project on the screen instead. Draw three circles on the Vera X's bitmap,
> or print three coloured blocks with escape sequences, in place of the LEDs. Skip "The circuit", and start the
> plan at lesson 2.

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | The circuit is drawn, wired with the power off, and checked by someone else. The script pair's lights work on the emulator | ☐ |
| 2 | The pairs have swapped, and the lights run. You've answered "Understand it first", and written `lightsoff` | ☐ |
| 3 | Four changes work, and the lights have run for five minutes without a mistake | ☐ |

### Who does what

Work as two pairs. One pair owns the wiring, and the other owns the script. The script pair can write and test on the
emulator, with `cat /dev/gpio/ctl` to see the pins. At the start of lesson 2, swap over, so that everybody does both.
One person, the **power keeper**, is the only one who switches the power on or off, and only when nobody's hands are
near the board.

| The part | Owner | Tester | Works on |
|---|---|---|---|
| The circuit: the drawing and the wires | | | |
| The circuit: the check, and the **power keeper** | | | |
| The script: the order and the times | | | |
| The script: `lightsoff`, and the push button | | | |

### The circuit

Each LED is wired from +5 V, through its own resistor, through the LED, to a pin. Red goes to PA2, amber to PA3,
and green to PA4. Wired this way round, an LED lights when its pin is **0**.

✎ Draw your circuit. Mark the pin numbers of the header, from the table in section 19.1. Mark which way round
each LED's legs go.

<div class="space s3"></div>

| ☐ | Before the power goes on |
|---|---|
| ☐ | Each LED has its own resistor |
| ☐ | Nothing touches pins 3 and 4 of the header. They're PA0 and PA1, the I²C bus |
| ☐ | Someone else has checked the wiring against the drawing |

### The starting point

Go to your own directory. Type this into `lights.bas` with `edit`, and run it with `basic lights.bas`.
<kbd>CTRL</kbd>-<kbd>C</kbd> stops it.

<!-- listing samples/lights.bas -->

```text
' lights.bas - a traffic light on pins 2 (red), 3 (amber) and 4 (green).
' An LED lights when its pin is 0
RED = 2 : AMBER = 3 : GREEN = 4
FOR P = RED TO GREEN
  TELL "ctl", "out" + STR$(P)
  LIGHTOFF P
NEXT P
DO
  LIGHTON RED : SLEEP 4
  LIGHTON AMBER : SLEEP 1
  LIGHTOFF RED : LIGHTOFF AMBER : LIGHTON GREEN : SLEEP 4
  LIGHTOFF GREEN : LIGHTON AMBER : SLEEP 1
  LIGHTOFF AMBER
LOOP

SUB LIGHTON (P)
  TELL LTRIM$(STR$(P)), "0"
END SUB

SUB LIGHTOFF (P)
  TELL LTRIM$(STR$(P)), "1"
END SUB

' Write a line of text into one of the pins' files
SUB TELL (FILE$, TEXT$)
  OPEN "/dev/gpio/" + FILE$ FOR OUTPUT AS #1
  PRINT #1, TEXT$
  CLOSE #1
END SUB
```

### Understand it first

1. ✎ What does `LIGHTON 2` do? Follow it into `TELL`, and write down the file it opens and the text it writes. Why is
   the text a 0?

<div class="write l2"></div>

2. ✎ What does the `FOR` loop do, before the lights start? Why is it needed?

<div class="write l2"></div>

3. ✎ Read the `DO` loop. Write out the order of the lights, and how long each one lasts.

<div class="write l3"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Change |
|---|---|
| ☐ | Use the timings and the order of the traffic lights where you live |
| ☐ | When the program is stopped, some lights stay on. Write `lightsoff.bas`, to put them all out |
| ☐ | Add a push button on CA1, as in section 19.2. The lights stay green until it's pressed, then go through red |
| ☐ | Add a second set of lights, on PA5, PA6 and PA7, for the road that crosses |
| ☐ | Run the lights in the background, and control them from the prompt. The program can look for a file, such as `/ram/stop` |
| ☐ | Draw the lights on the Vera X's screen too, so that the picture and the LEDs always agree |
| ☐ | My own idea: |

✎ Write your finished program here.

<div class="write l8"></div>

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | It runs for five minutes without a mistake in the order |
| ☐ | You can explain why each LED needs a resistor, and why it lights on a 0 |
| ☐ | If you built the crossroads, the lights are never green both ways at once |

✎ What was the hardest bug, and how did you find it?

<div class="write l4"></div>

<p class="fields">Seen running by <span></span> Date <span class="short"></span></p>

### How it's marked

"How Projects Work", at the start of the projects, has the four rows in full. In each column, circle the number that
you think fits.

| It works (the team) | Your own part | It can be read | You can explain it |
|---|---|---|---|
| 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 |

> **CHALLENGE:** ★ The order and timing of the lights are buried in the `DO` loop. Rewrite the program so that
> the order comes from `DATA` lines. Each one has a number of seconds, and the pins to light. `RESTORE` goes back to the
> first. Then a new sequence needs no new code.
