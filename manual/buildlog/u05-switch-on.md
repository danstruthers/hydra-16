# Unit 5. First Switch-On

> **THIS STAGE:** Manual: section 4.9 and Chapter 5. The moment of truth. If the prompt appears, congratulations.
> If it doesn't, you're in good company. Most home-built computers don't work the first time, and finding out why
> is where builders learn the most.

> **YOUR TEAM:** One reads the checklist aloud. Another looks at the board and answers. The other two set up the PC.
> When you switch on, one watches the board for smoke or smells, with a hand by the switch. One reads out what the
> terminal says, one writes it down, and one follows in section 5.3.

## Before the switch

| ☐ | Check (section 4.9) | Checked by |
|---|---|---|
| ☐ | Every chip is in the right socket, the right way round, with no legs bent. | |
| ☐ | The programmed ROM chips are in U6, U31, U32, U34 and U36. | |
| ☐ | The programmed GALs are in U8, U9, U10, U27, U29 and U47, each in the place its label says. | |
| ☐ | The J4 jumper is on pins 1 and 2, and there's a jumper on J5. | |
| ☐ | The memory card is in memory slot 0, J1, pushed all the way down. | |
| ☐ | The CR2032 cell is in BT1. | |
| ☐ | The power supply is plugged into J11, and the power switch into J10. | |
| ☐ | The SD card module, if there is one, is wired to J18 (section 14.2), with a card in it. | |
| ☐ | Everyone near the board has safety glasses on, faces back, and an adult is there. | |

## The serial line

| ☐ | Check (sections 5.1 and 5.2) |
|---|---|
| ☐ | The adapter says RS-232, and has a 9-pin plug. It isn't a "TTL" adapter, and there's no null-modem cable. |
| ☐ | We know the port's name on our PC. |
| ☐ | The terminal program is set to 9600 baud, 8 data bits, no parity and 1 stop bit, with XON/XOFF flow control. |
| ☐ | The terminal program is running *before* we switch on. |

✎ The port's name, and the terminal program you're using:

<div class="write"></div>

## Switching on

Switch on, and copy down what the Hydra says. The lines below are the ones that matter (section 5.3).

| What the Hydra printed | Ours said |
|---|---|
| `Hydra-16: kernel` ... | |
| `POST ZP:` ... | |
| `RAM U:` ... | |
| `POST ok`, or `POST found faults:` ... | |
| `RAM modules:` ... | |
| `HydraOS 2.0 for the Hydra-16` | |
| The prompt, `/>` | |

With a Vera X and its keyboard, the last two are on the Vera X's screen. The terminal ends with `press Enter for a
shell`. That isn't a fault: press <kbd>RETURN</kbd>, and it has a prompt too.

Then two commands (section 5.4):

| Command | What ours said |
|---|---|
| `date` | |
| `free` | |

✎ How long was it from your first joint to your first prompt? How does that compare with your plan in Unit 1? The shift
log has the hours.

<div class="write l2"></div>

> **SIGNED:** This Hydra started, and we built it.
>
> <p class="fields">1 <span></span> 2 <span></span></p>
>
> <p class="fields">3 <span></span> 4 <span></span></p>
>
> <p class="fields">Adult <span></span> Date <span class="short"></span></p>

## If it doesn't start: the fault-finding chart

Always switch off and unplug before you touch the board. Change **one thing at a time**. Write down what you
changed in the fault diary, after the chart. Section 5.7 has the details of every step here.

| What you see | Check, in this order | Tick |
|---|---|---|
| **No power light** | The supply's own switch, and its plug in J11 | ☐ |
| | The power switch on J10, pins 11 and 9: is it a switch that stays on? | ☐ |
| | The voltages, as in Unit 3. If there's no +5 V, unplug, and look for a short | ☐ |
| **Light on, but nothing in the terminal** | The right port, at 9600 baud. Unplug the adapter, plug it in again, and see which port appears | ☐ |
| | The cable is straight-through, not null-modem. The adapter is RS-232, not TTL | ☐ |
| | U6 has the kernel ROM for U3's chip: `bios_wdc.bin` for a W65C51N, `bios_rockwell.bin` for an R65C51 (section 4.4) | ☐ |
| | Press reset. Do the messages come now? | ☐ |
| | Move the J4 jumper to pins 2 and 3 | ☐ |
| | Is the memory card in memory slot 0 (J1), the right way round, and pushed fully down? | ☐ |
| | The chips it needs to start: U1, U6, U27, U29, U3, U5, Y1, Y2 and U43. Is each in the right place, the right way round, with no bent legs? | ☐ |
| | The address decoder, and the chips around the processor: U8 to U11, U18 to U21, U44 and U47. Read each number against the board | ☐ |
| | Was each GAL (U8, U9, U10, U27, U29 and U47) programmed with its own file? Is it in its own place (section 4.4)? | ☐ |
| | The joints around those chips, and around J3 | ☐ |
| **Letters, but nonsense** | The terminal's speed: 9600 baud, 8N1 | ☐ |
| | Are Y1 and Y2 each in their own place? The serial port's speed comes from Y2, the 1.8432 MHz one | ☐ |
| **`POST found faults`** | Write down the whole `POST` and `RAM` lines. Each number that isn't 0 points at a chip. The table in section 5.7 says which | ☐ |
| **`RAM modules: 00`** | Is the card in memory slot 0 (J1), and not in another memory slot? Is it the right way round, and pushed fully down? | ☐ |
| **The date is lost when it's switched off** | The CR2032 cell in BT1, with its + side up. Then set the clock again, by writing the date and time to `/dev/time` (the Companion's Lab 14) | ☐ |
| **It starts, but something doesn't work** | Run the hardware test. At the terminal, hold <kbd>T</kbd> and press reset, or type `hwtest`. (Its menu never comes to a Vera X's screen.) Then press <kbd>A</kbd> for all the tests | ☐ |

## The fault diary

The Log keeper writes a line *before* anybody touches the board: who will do what, and what they expect. Then add what
happened. Write one line for each thing you try. Yes, even the ones that didn't help. They're how you know what the
fault *isn't*. Take turns to choose the next check, and say why it's the best one.

| Date | Who | What was wrong | What I checked or changed | What happened |
|---|---|---|---|---|
| | | | | |
| | | | | |
| | | | | |
| | | | | |
| | | | | |
| | | | | |
| | | | | |
| | | | | |
| | | | | |
| | | | | |

✎ When it finally worked, what was the fault? How could you have caught it sooner?

<div class="write l4"></div>

<div class="keep">

## The hardware test's results

Run the hardware test once your Hydra works, and keep the results. If something stops working months from now,
you'll know what "good" looked like (section 5.7).

| Test | Result | Test | Result |
|---|---|---|---|
| CPU | | BIOS ROM | |
| T U V W registers | | Paged ROM | |
| Shared RAM | | Interrupts | |
| RAM bank registers | | VIA | |
| Task RAM | | Sound chip | |
| RAM modules | | CPU clock | |
| Serial port | | SPI devices | |
| I2C bus | | Slot cards | |

</div>

## What's next

* **The SD card.** Wire the SD card module to J18, if it isn't on yet (section 14.2). Then the Hydra can keep your
  work.
* **The Vera X.** It gives the Hydra a screen, a keyboard and a mouse. Its carrier card is a second soldering job, with
  a guide of its own: `board/HydraVeraXCard/BUILD.md`. Write those shifts in the shift log as well.
