# Unit 5. First Switch-On

> **THIS STAGE:** Manual: section 4.9 and Chapter 5. The moment of truth. If the prompt appears, congratulations.
> If it doesn't, you're in good company: most home-built computers don't work the first time, and finding out why
> is where builders learn the most.

## Before the switch

| ☐ | Check (section 4.9) |
|---|---|
| ☐ | Every chip is in the right socket, the right way round, with no legs bent. |
| ☐ | The programmed ROM chips are in U6, U31, U32 and U34. |
| ☐ | The programmed GALs are in U8, U9, U10, U27, U29 and U47, each in the place its label says. |
| ☐ | The J4 jumper on pins 1 and 2, and a jumper on J5. |
| ☐ | The memory card is in memory slot 0, J1, pushed all the way down. |
| ☐ | The CR2032 cell is in BT1. |
| ☐ | The power supply is plugged into J11, and the power switch into J10. |
| ☐ | The SD card module, if there is one, is wired to J18 (section 14.2), with a card in it. |

## The serial line

| ☐ | Check (sections 5.1 and 5.2) |
|---|---|
| ☐ | The adapter says RS-232, and has a 9-pin plug. It isn't a "TTL" adapter, and there's no null-modem cable. |
| ☐ | I know the port's name on my PC. |
| ☐ | The terminal program is set to 9600 baud, 8 data bits, no parity, 1 stop bit, flow control XON/XOFF. |
| ☐ | The terminal program is running *before* I switch on. |

✎ The port's name, and the terminal program you're using:

<div class="write"></div>

## Switching on

Switch on, and copy down what the Hydra says. The lines below are the ones that matter (section 5.3).

| What the Hydra printed | Mine said |
|---|---|
| `Hydra-16: kernel` ... | |
| `POST ZP:` ... | |
| `RAM U:` ... | |
| `POST ok`, or `POST found faults:` ... | |
| `RAM modules:` ... | |
| `HydraOS 1.0 for the Hydra-16` | |
| The prompt, `/>` | |

Then two commands (section 5.4):

| Command | What mine said |
|---|---|
| `date` | |
| `free` | |

✎ How long was it from your first joint to your first prompt? How does that compare with your plan in Unit 1?

<div class="write l2"></div>

> **SIGNED:** This Hydra started on &nbsp; __________ &nbsp; Builder: ________________ &nbsp; Witness: ________________

## If it doesn't start: the fault-finding chart

Always switch off, and unplug, before you touch the board. Change **one thing at a time**, and write down what you
changed, in the fault diary on the next page. Section 5.7 has the details of every step here.

| What you see | Check, in this order | Tick |
|---|---|---|
| **No power light** | The supply's own switch, and its plug in J11 | ☐ |
| | The power switch on J10, pins 11 and 9: is it a switch that stays on? | ☐ |
| | The voltages, as in Unit 3. No +5 V: unplug, and look for a short | ☐ |
| **Light on, but nothing in the terminal** | The right port, at 9600 baud. Unplug the adapter, plug it in again, and see which port appears | ☐ |
| | The cable: straight-through, not null-modem; an RS-232 adapter, not a TTL one | ☐ |
| | U6 programmed with U3's kernel ROM: `bios_wdc.bin` for a W65C51N, `bios_rockwell.bin` for an R65C51 (section 4.4) | ☐ |
| | Press reset. Do the messages come now? | ☐ |
| | Move the J4 jumper to pins 2 and 3 | ☐ |
| | The memory card: in memory slot 0 (J1), the right way round, pushed fully down | ☐ |
| | The chips it needs to start: U1, U6, U27, U29, U3, U5, Y1, Y2, U43. Right socket? Right way round? No bent legs? | ☐ |
| | The address decoder and the chips around the processor: U8 to U11, U18 to U21, U44, U47. Read each number against the board | ☐ |
| | Each GAL (U8, U9, U10, U27, U29, U47) programmed with its own file, and in its own place (section 4.4) | ☐ |
| | The joints around those chips, and around J3 | ☐ |
| **Letters, but nonsense** | The terminal's speed: 9600 baud, 8N1 | ☐ |
| | Y1 and Y2 each in its own place: the serial port's speed comes from Y2, the 1.8432 MHz one | ☐ |
| **`POST found faults`** | Write down the whole `POST` and `RAM` lines. Each number that isn't 0 points at a chip: the table in section 5.7 says which | ☐ |
| **`RAM modules: 00`** | The card in memory slot 0 (J1), not in another memory slot; pushed fully home; the right way round | ☐ |
| **The date is lost when it's switched off** | The CR2032 cell in BT1, its + side up. Then set the clock again: the date and time into `/dev/time` (Lab 14) | ☐ |
| **It starts, but something doesn't work** | The hardware test: hold <kbd>T</kbd> and press reset, or type `hwtest`; then <kbd>A</kbd> for all the tests | ☐ |

## The fault diary

One line for each thing you try. Yes, even the ones that didn't help: they're how you know what the fault *isn't*.

| Date | What was wrong | What I checked or changed | What happened |
|---|---|---|---|
| | | | |
| | | | |
| | | | |
| | | | |
| | | | |
| | | | |
| | | | |
| | | | |
| | | | |
| | | | |

✎ When it finally worked: what was the fault, and how could you have caught it sooner?

<div class="write l4"></div>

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
