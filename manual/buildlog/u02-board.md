# Unit 2. Soldering the Main Board

> **THIS STAGE:** Manual: section 4.2, with Chapter 3 open beside it. There are six steps of soldering and one of
> checking. Together they put in 220 parts and 2,133 joints, in about ten sessions.

Each row has two columns for initials. The Solderer writes theirs under **Fitted by** when all the row's parts are
soldered in. The Inspector writes theirs under **Checked by** after looking at every joint with a magnifier (section
3.6). They're never the same person, because a second pair of eyes finds what the first has stopped seeing. At the end
of each step, an adult looks it over and initials it.

> **YOUR TEAM:** Change jobs every fifteen minutes, or at the end of a row, whichever comes first. If somebody has no
> initials under Fitted by at the end of a step, they have the iron first in the next one.

## Step 1: The resistors and resistor networks

107 joints. Resistors go in either way round. A resistor network has a dot at pin 1, which goes to the square pad.

<!-- generated: Step 1/1 -->

| Fitted by | Checked by | Value | Code | Parts | How many |
|---|---|---|---|---|---|
| | | 22 Ω | 220 | R19, R23, R24, R25, R26, R27 | 6 |
| | | 33 Ω | 330 | R8, R9, R16, R17 | 4 |
| | | 100 Ω | 101 | R3, R6 | 2 |
| | | 330 Ω | 331 | R14 | 1 |
| | | 470 Ω | 471 | R2 | 1 |
| | | 3.3 kΩ | 332 | R22 | 1 |
| | | 10 kΩ | 103 | R4, R5, R7, R10, R11, R12, R13, R18, R20, R21, R28, R29, R30, R31 | 14 |
| | | 47 kΩ | 473 | R15 | 1 |
| | | 0 Ω | 0 | R1 | 1 |

<!-- end generated: Step 1/1 -->

<!-- generated: Step 1/2 -->

| Fitted by | Checked by | Value | Code | Parts | How many |
|---|---|---|---|---|---|
| | | 3.3 kΩ | 332 | RN1, RN2, RN3 | 3 |
| | | 10 kΩ | 103 | RN4, RN5 | 2 |

<!-- end generated: Step 1/2 -->

<p class="fields">Step 1 finished on <span class="short"></span> Hours <span class="short"></span> Looked over by <span class="short"></span> Adult's initials <span class="short"></span></p>

## Step 2: The ceramic capacitors

164 joints. They go in either way round. Most of them are the same value, so do the odd ones first, while they're
easy to tell apart.

<!-- generated: Step 2/1 -->

| Fitted by | Checked by | Value | Code | Parts | How many |
|---|---|---|---|---|---|
| | | 5.6 pF | 5R6 | C100, C101 | 2 |
| | | 47 pF | 470 | C76 | 1 |
| | | 470 pF | 471 | C77, C78 | 2 |
| | | 3.3 nF | 332 | C50, C52 | 2 |
| | | 10 nF | 103 | C81 | 1 |
| | | 100 nF | 104 | C1 to C3, C5, C6, C11 to C16, C23 to C48, C57, C58, C60 to C64, C66 to C71, C73, C74, C82 to C94, C96, C98, C99 | 68 |
| | | 1 µF | 105 | C4, C7, C8, C9, C10 | 5 |
| | | 4.7 µF | 475 | C49 | 1 |

<!-- end generated: Step 2/1 -->

<p class="fields">Step 2 finished on <span class="short"></span> Hours <span class="short"></span> Looked over by <span class="short"></span> Adult's initials <span class="short"></span></p>

## Step 3: The chip sockets

1,136 joints, which is more than half of the board. Every socket has a notch at one end. It must match the notch in
the socket's outline on the board. Solder one corner pin first. Check that the socket is flat and the right way
round. Then solder the opposite corner, and then the rest.

**If your sockets came fitted,** there's nothing to solder here, but everything to check. Do this step *before* Step 1.
Write "factory" under Fitted by. Then two of you look at each socket, and write your initials under Checked by. Look
for these:

* its notch matches the notch in the outline;
* it sits flat on the board;
* on the back of the board, every pin has solder, and no two pins are joined.

Show your teacher anything that's wrong, before you solder anything else. In Steps 1, 2, 4 and 5, the sockets will hold
the board up off the bench. So bend each part's leads outward to hold it in, before you turn the board over.

<!-- generated: Step 3/1 -->

| Fitted by | Checked by | Socket | How many | Places |
|---|---|---|---|---|
| | | 8 pins | 2 | U22, IC1 |
| | | 14 pins | 2 | U11, U42 |
| | | 16 pins | 8 | U4, U5, U24, U25, U26, U41, U45, J28 |
| | | 20 pins | 7 | U17, U18, U20, U21, U28, U40, U44 |
| | | 24 pins | 10 | U8, U9, U10, U12, U13, U14, U15, U27, U29, U47 |
| | | 24 pins (wide) | 3 | U19, U23, U38 |
| | | 28 pins | 3 | U16, U39, U46 |
| | | 28 pins (wide) | 1 | U3 |
| | | 32 pins (wide) | 9 | U7, U30 to U37 |
| | | 40 pins (wide) | 2 | U1, U2 |
| | | PLCC 32 (square) | 1 | U6 |

<!-- end generated: Step 3/1 -->

This step takes several sessions. Write where you stopped in the shift log each time, down to the last pin.

<p class="fields">Step 3 finished on <span class="short"></span> Hours <span class="short"></span> Looked over by <span class="short"></span> Adult's initials <span class="short"></span></p>

## Step 4: The oscillators, the crystal, the reset chip, the headers and the pin sockets

108 joints.

| Fitted by | Checked by | Parts | What to check |
|---|---|---|---|
| | | Y1, the 14.31818 MHz oscillator | Read the speed printed on it. Its sharp corner, pin 1, is at the outline's square corner. It sits flat on the board. Solder it quickly. |
| | | Y2, the 1.8432 MHz oscillator | The same. Y1 and Y2 look alike, so read the speed on each one. |
| | | Y3, the 32.768 kHz crystal, a tiny metal tube | It goes either way round. It lies flat in its outline, between C100 and C101. Solder it quickly. |
| | | U43, the reset chip | Its flat side matches the outline. |
| | | J4, with 3 pins, and J5 and J9, with 2 each | They stand straight. |
| | | J10 for the front panel, and J27, the I/O header. Each has 2 rows of 6 pins. | They stand straight, with the short pins through the board. |
| | | J8, the switch register's header, with 2 rows of 8 pins | It stands straight, with the short pins through the board. |
| | | J18 to J25, the eight SPI pin sockets | They sit flat on the board. |

<p class="fields">Step 4 finished on <span class="short"></span> Hours <span class="short"></span> Looked over by <span class="short"></span> Adult's initials <span class="short"></span></p>

## Step 5: The electrolytic capacitors and the fuses

44 joints. ⚠ **The capacitors must go the right way round**, except the two marked NP. The longer leg is plus. The
stripe on the can marks minus. A capacitor fitted backwards can burst.

<!-- generated: Step 5/1 -->

| Fitted by | Checked by | Value | Code | Parts | Polarity | How many |
|---|---|---|---|---|---|---|
| | | 10 µF | 106 | C21, C22, C75 | Yes | 3 |
| | | 22 µF | 226 | C79, C80 | Yes | 2 |
| | | 47 µF | 476 | C17, C18, C19, C20, C72, C95, C97 | Yes | 7 |
| | | 100 µF | 107 | C51, C53, C54, C55, C56 | Yes | 5 |
| | | 220 µF non-polarized | 227 NP | C59, C65 | No: either way | 2 |

<!-- end generated: Step 5/1 -->

| ☐ | Before soldering each one |
|---|---|
| ☐ | I checked every polarized capacitor's plus leg against the + on the board, twice. |

The fuses go either way round, but each one is a different size. Read the type printed on it first.

<!-- generated: Step 5/2 -->

| Fitted by | Checked by | Type | Parts | What it protects | How many |
|---|---|---|---|---|---|
| | | MF-RHT200 | F1 | The slots' +3.3 V | 1 |
| | | MF-RHT070 | F2 | The +5 V that leaves the board: the SPI headers, the I/O header and the front panel | 1 |
| | | MF-RHT050 | F3 | The slots' +12 V | 1 |

<!-- end generated: Step 5/2 -->

<p class="fields">Step 5 finished on <span class="short"></span> Hours <span class="short"></span> Looked over by <span class="short"></span> Adult's initials <span class="short"></span></p>

## Step 6: The big connectors, the memory slots and the battery holder

574 joints: 160 of them in the four memory slots, and 372 in the six slots.

| Fitted by | Checked by | Part | What to check |
|---|---|---|---|
| | | J1, memory slot 0 | Solder the two end pins first. Check it's flat and straight, then solder all 40. |
| | | J2, memory slot 1 | The same |
| | | J6, memory slot 2 | The same |
| | | J7, memory slot 3 | The same |
| | | J3, the serial connector | Solder its two big lugs as well as its nine pins. |
| | | J26, the audio jack | It sits flat on the board. |
| | | J12, slot 0 | Solder the two end pins first. Check it's flat and straight, then solder all 62. |
| | | J13, slot 1 | The same |
| | | J14, slot 2 | The same |
| | | J15, slot 3 | The same |
| | | J16, slot 4 | The same |
| | | J17, slot 5 | The same |
| | | J11, the power connector | Its latch matches the outline. Every joint is full and shiny. |
| | | BT1, the battery holder | It matches its outline, and sits flat on the board. There's no battery in it yet. |

<p class="fields">Step 6 finished on <span class="short"></span> Hours <span class="short"></span> Looked over by <span class="short"></span> Adult's initials <span class="short"></span></p>

<div class="pagebreak"></div>

## Step 7: Inspect and clean

Go over the whole back of the board slowly, with a magnifier and a good light. Take a quarter of the board each. Then
move round, so that a second person looks at every quarter. That way, no part of the board is missed.

| Part of the board | Looked at by | And again by | Joints we repaired |
|---|---|---|---|
| The top quarter | | | |
| The second quarter | | | |
| The third quarter | | | |
| The bottom quarter | | | |
| Every electrolytic capacitor's polarity, from the front | | | |
| Every socket's notch, from the front | | | |
| The flux cleaned off, and the board dry | | | |

✎ What did the inspection find? (Everybody finds something.)

<div class="write l4"></div>

> **SIGNED:** We've inspected the whole board, front and back.
>
> <p class="fields">1 <span></span> 2 <span></span></p>
>
> <p class="fields">3 <span></span> 4 <span></span></p>
>
> <p class="fields">Adult <span></span> Date <span class="short"></span></p>
