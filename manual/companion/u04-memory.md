# Unit 4. The Memory Card

> **THIS STAGE:** Manual: section 4.7. The through-hole card has 13 parts and 240 joints, which is an evening's work.
> The Hydra needs at least one memory card, because that's where each task's extra memory is (section 1.7).

## The through-hole card

| Fitted by | Checked by | Part | What it is | What to check |
|---|---|---|---|---|
| | | C1 to C5 | 100 nF ceramic capacitors, marked 104 | They go either way round. |
| | | U1 | 74F139, or its 16-pin socket | Its notch matches the outline. |
| | | IC1 to IC4 | Four 32-pin wide sockets | Their notches match the outlines. |
| | | J3 | A pin header, 2 rows of 15 | The long pins stand *up*. |
| | | J1 | A pin header, 1 row of 32 | The long pins point *down*. Solder it with the card sitting on the main board. |
| | | J2 | A pin header, 1 row of 24 | The same |
| | | The four HM628512 RAM chips | In IC1 to IC4 | The notches match, and no legs are bent. |

✎ J1 and J2 go in upside down. In your own words, how did you keep them straight while you soldered them?

<div class="write l3"></div>

## The module number

| ☐ | Check |
|---|---|
| ☐ | A jumper is on J3, across its two rows, in column 0, which is pins 1 and 2. This makes it module 0. |
| ☐ | If there's a second card or module, it has a *different* number. |

✎ The module numbers on your cards:

<div class="write"></div>

## Plugging it in

| ☐ | Check |
|---|---|
| ☐ | The power is off and unplugged. |
| ☐ | The card's J1 is over the main board's J1, and its J2 over J2. |
| ☐ | The card is pushed down evenly, all the way. |

✎ When the Hydra starts, it prints `RAM modules:` and a number, in hex. What do you expect yours to print?

<div class="write"></div>

<p class="fields">Card finished on <span class="short"></span> Hours <span class="short"></span> Looked over by <span class="short"></span> Adult's initials <span class="short"></span></p>
