# Project 6. A Traffic Light

> **THIS PROJECT:** Three lessons, after Lab 14. Manual: sections 17.1 and 17.2. You need a real Hydra, three LEDs,
> three 2.2K resistors, and wire. The LEDs are red, amber and green. ⚠ Read the caution in section 17.1, and wire
> with the power off. You'll run a traffic light from an rc script.

<p class="fields">Name <span></span> Started <span class="short"></span> Finished <span class="short"></span></p>

> **NOTE:** No real Hydra? Do the whole project on the screen instead. Draw three circles on the Vera X's bitmap,
> or print three coloured blocks with escape sequences, in place of the LEDs. Skip "The circuit", and start the
> plan at lesson 2.

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | The circuit is drawn, wired with the power off, and checked by someone else. You've read "How it's marked" at the end | ☐ |
| 2 | The lights run. You've answered "Understand it first", and written `lightsoff` | ☐ |
| 3 | Four changes work, and the lights have run for five minutes without a mistake | ☐ |

Keep your work in `/sd/0/work`, or in your own directory if you share a Hydra. End each lesson with Card 10's steps. On
the web emulator, that's **Save card**, and **Load…** next time (section 2.1). Missed a lesson? Your files are where
you left them. Carry on from the first milestone you haven't ticked.

### The circuit

Each LED is wired from +5 V, through its own resistor, through the LED, to a pin. Red goes to PA2, amber to PA3,
and green to PA4. Wired this way round, an LED lights when its pin is **0**.

✎ Draw your circuit. Mark the pin numbers of the header, from the table in section 17.1. Mark which way round
each LED's legs go.

<div class="space s3"></div>

| ☐ | Before the power goes on |
|---|---|
| ☐ | Each LED has its own resistor |
| ☐ | Nothing touches pins 3 and 4 of the header. They're PA0 and PA1, the I²C bus |
| ☐ | Someone else has checked the wiring against the drawing |

### The starting point

Go to your directory with `cd /sd/0/work`. Type this into `lights` with `edit`, and run it with `rc lights`.
<kbd>CTRL</kbd>-<kbd>C</kbd> stops it.

<!-- listing samples/lights -->

```text
#!/bin/rc
# lights - a traffic light on pins 2 (red), 3 (amber) and 4 (green).  An LED lights when its pin is 0
fn on { echo 0 >/dev/gpio/$1 }
fn off { echo 1 >/dev/gpio/$1 }
for(p in 2 3 4) { echo out $p >/dev/gpio/ctl; off $p }
while(~ 1 1) {
	on 2; sleep 4
	on 3; sleep 1
	off 2; off 3; on 4; sleep 4
	off 4; on 3; sleep 1
	off 3
}
```

### Understand it first

1. ✎ `on` and `off` are functions. What does `on 2` do? Why does `on` write a 0?

<div class="write l2"></div>

2. ✎ What does the `for` line do, before the lights start? Why is it needed?

<div class="write l2"></div>

3. ✎ Read the `while` loop. Write out the order of the lights, and how long each one lasts.

<div class="write l3"></div>

### Make it yours

Make at least four of these changes, and tick each one when it works. For the top mark, one of the four should be
an idea of your own. Write it in the last row.

| ☐ | Change |
|---|---|
| ☐ | Use the timings and the order of the traffic lights where you live |
| ☐ | When the script is stopped, some lights stay on. Write `lightsoff`, to put them all out |
| ☐ | Add a push button on CA1, as in section 17.2. The lights stay green until it's pressed, then go through red |
| ☐ | Add a second set of lights, on PA5, PA6 and PA7, for the road that crosses |
| ☐ | Run the lights in the background, and control them from the prompt |
| ☐ | Rewrite it in HyForth or hylang, with that language's pin words. Sections 20.5 and 22.5 have them. Or rewrite it in HyBASIC. It has no pin words, but it can write the pin files with `OPEN` and `PRINT #` |
| ☐ | My own idea: |

✎ Write your finished script here.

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

Your teacher marks a project on these four rows. In each row, circle the box that you think fits your project.

| | 4 | 3 | 2 | 1 |
|---|---|---|---|---|
| **It works** | It does everything you planned, and copes with mistakes and silly input | It does what you planned, when it's used in the normal way | It runs, but with faults | It doesn't run, or it's still the starting listing |
| **It's yours** | Four or more changes, and at least one is your own idea | The changes you chose from the list | One or two small changes | No changes yet |
| **It can be read** | Clear names, comments that say *why*, and a tidy layout. It's built from small pieces, each one tested | A classmate could follow it | It's hard to follow | No comments, and all one lump |
| **You can explain it** | You can explain any line, and say what you'd do differently next time | You can explain how it works overall | You can say what it does, but not how | You can't explain it yet |

> **CHALLENGE:** ★ The order and timing of the lights are buried in the `while` loop. Rewrite the script so that
> the order comes from a list at the top. Each item in the list is a set of pins to light, and a number of seconds.
> Then a new sequence needs no new code.
