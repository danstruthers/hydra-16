# Unit 7. The Vera X Card

> **THIS STAGE:** Manual: Chapter 7. You can solder the card at any time after Unit 3. But don't put it in the Hydra
> until Unit 6 is signed, because the Hydra must work without it first.

## Before soldering

| ☐ | Check (section 7.2) |
|---|---|
| ☐ | There's tape over the gold contacts, front and back. |
| ☐ | No pads are damaged. |
| ☐ | We know which places stay empty: D4 to D7, J7, J8, R8 and R9. |

| Measurement | It should be | Ours | Measured by |
|---|---|---|---|
| The bare card's resistance, from J2's pin 3 to pin 4 | Too high to show | | |

## Soldering the card

163 joints. As in Unit 3, the Solderer writes initials under Fitted by, and the Inspector writes them under Checked by.
They're never the same person.

| Fitted by | Checked by | Step | Parts | What to check |
|---|---|---|---|---|
| | | 1 | R1 and R2, 10 kΩ | Measured before they went in |
| | | 1 | R3, 22 kΩ | The same |
| | | 1 | R4 and R5, 1 kΩ | The same |
| | | 1 | R6 and R7, 0 Ω links | One black band |
| | | 2 | D1, D2 and D3, BAT85 | ⚠ The band is at the square pad, **K** |
| | | 3 | RN1, 2.2 kΩ (222) | ⚠ The dot is at the square pad |
| | | 3 | The sockets for U1, U2 and U3 | Flat, with their notches to the left |
| | | 4 | C2 to C6 and C11, 104 | They go either way round |
| | | 4 | C7, 105 | It's the 105, not a 104 |
| | | 5 | D8, green, and D9, yellow | ⚠ The short leg is at the square pad |
| | | 5 | J5, J6, and JP1 to JP4 | They stand straight |
| | | 6 | J2, 2 rows of 13 pins | ⚠ Perfectly straight, from the front and from the side |
| | | 6 | C1, 107, and C10, 106 | ⚠ The long leg is at the square pad |
| | | 6 | C8 and C9, 106 NP | They say NP or BP |
| | | 6 | F1, MF-RHT050 | It goes either way round |
| | | 7 | J3 and J4, the PS/2 sockets | Flat, with six pins and the wide tab soldered |

| ☐ | Afterwards |
|---|---|
| ☐ | The tape is off, the flux is cleaned off, and the card is dry. |
| ☐ | Two of us have looked at every joint with a magnifier. |

| Measurement | It should be | Ours | Measured by |
|---|---|---|---|
| The resistance from pin 16 to pin 8 of U1's empty socket | More than about 100 ohms | | |

<p class="fields">Soldered on <span class="short"></span> Hours <span class="short"></span> Looked over by <span class="short"></span> Adult's initials <span class="short"></span></p>

<div class="pagebreak"></div>

## Into the slot: two people, every time

⚠ The card fits backwards, and that can kill chips. Fill in a row **each time** the card goes in. One of you holds the
card. The other checks, and says both sentences aloud.

| | The Hydra is off and unplugged | "The parts face the processor" | "The sockets are at the back panel" | Held by | Checked by |
|---|---|---|---|---|---|
| Stage 1. **An adult looks too** | ☐ | ☐ | ☐ | | |
| Stage 2 | ☐ | ☐ | ☐ | | |
| Stage 3 | ☐ | ☐ | ☐ | | |
| Again | ☐ | ☐ | ☐ | | |
| Again | ☐ | ☐ | ☐ | | |

<p class="fields">Stage 1 seen by an adult <span class="short"></span></p>

## Stage by stage

Don't go on until a stage passes. Switch off and unplug between stages.

| Stage | What should happen | Ours | Initials |
|---|---|---|---|
| **1. The empty card** | The Hydra starts as before | | |
| | U1's socket, pin 16 to pin 8: +4.75 to +5.25 V | | |
| | Both LEDs are dark | | |
| **2. The three chips**, and the jumper on J5's PWR | The Hydra starts as before | | |
| | The green light comes on after about a second | | |
| | `ls /dev/i2c` shows `42` | | |
| **3. The module**, and a monitor | The start-up messages are on the screen | | |
| | `cat /dev/vid/ctl` starts with `vera` | | |
| | `echo border 4 >/dev/vid/ctl` colours the border | | |
| **4. The keyboard, the mouse and the sound** | Num Lock lights up, and `date` works on the new keyboard | | |
| | `cat /dev/vid/mouse` prints lines as the mouse moves | | |
| | `echo note 8 69 >/dev/sndctl` plays a note, and `echo off 8 >/dev/sndctl` stops it | | |

| ☐ | Before stage 3 |
|---|---|
| ☐ | A washer is under each of the four standoffs, and nothing on the module touches the card. |
| ☐ | All 26 pins of J2 are in the module's socket. |
| ☐ | The monitor's cable is tied to something, so that it can't lever the card. |

✎ What number does your Hydra print after `vera`? Write it down. It's the version of the module's own program.

<div class="write"></div>

✎ Why does stage 1 have no chips on the card?

<div class="write l2"></div>

If a stage fails, use the table in section 7.8, and write each check in Unit 6's fault diary.

> **SIGNED:** This Hydra has a screen and a keyboard of its own, and we built it.
>
> <p class="fields">1 <span></span> 2 <span></span></p>
>
> <p class="fields">3 <span></span> 4 <span></span></p>
>
> <p class="fields">Adult <span></span> Date <span class="short"></span></p>
