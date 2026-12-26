# fightpace: a blow a round for the character and its foe (2026-12-26; as built, for review)

OPEN.md's W21, "The character's blows come less often than its foe's". Base 5c915b77 (reborn-commands with HydraOS 2.0
merged in). Branch fightpace.

**In short.** The character was striking its one blow a round at every pace. Its foe was striking too often: it was
behind the clock as the fight began, and paid that time off as bites. Three faults, all in the world (dq0w):

1. **The clock leapt as a game began, by the time since the Hydra was switched on.** The world serves the other tasks
   while it starts (waiting), and that called clock_run before the clock's first reading of the ticks had been taken.
   Everything since power-up was counted as game time: 4,016 tenths at once in the test, up to 27 game minutes at the
   menacing pace. The first denizens began that far behind. clock_run now counts nothing while HUB->starting is set.
2. **A blow was struck for a moment before its target was there.** A denizen behind the clock catches up in full (Ti1),
   and did it with blows at a character who hadn't come yet. Now a blow's moment is never earlier than its target's
   coming to the square it's on (blow_due), for the character and for every denizen.
3. **The character's next round was counted from when the world came to it**, so it lost whatever the Hydra was behind
   by, where a denizen's is counted from its last round's end. The character's is now counted the same way.

## Measured

A rat put before the character, no line typed for 16 rounds. The rat's blows (the character's were 15 or 16
throughout). The first two rows count all the rats that came up; the last, only the one before the character.

| | 1.8D menacing | normal | relaxed | 2.0A menacing | normal | relaxed |
|---|---|---|---|---|---|---|
| Before | 46 | 46 | 19 | 18 | 18 | 17 |
| The clock mended | 22 | 24 | 25 | 18 | 17 | 17 |
| As built | 18 | 17 | 17 | 17 | 17 | 17 |

17 is one blow a round, counted at both ends of the 16.

## What changed

- dq0w.c: clock_run; came[] (when each actor came to its square), den_came, blow_due; looked notes the character's
  coming; fight_blow counts its next round from its last one's end, at the real paces.
- wbody.c, wlimbs.c, wflight.c: a denizen's coming noted as it steps, is enlisted, or comes off a flight; its attack asks
  blow_due.
- Test: dq0fightpace (fight.js): both sides' blows counted over 16 rounds at each pace, and the clock at 10 tenths or
  less as each game starts. The other denizens are held off, so that it measures one fight and not the board's load.

At the turns pace the character's rounds are as they were. A denizen's first blow may fall some tenths later, when its foe
has come up, so a fight's dice can come out differently (dq0zones').

## What the player sees

- At the real paces a rat met just after a new level no longer bites several times in a second.
- A new game's clock starts at its beginning. A game carried on no longer jumps on by the Hydra's time since power-up,
  and its torches no longer burn down by that much.

## Assumed

- **A blow no earlier than its target's coming.** WORLD-MODEL.md's Ti1 has an actor behind the clock catch up in full,
  and says nothing of what it does with the time. Time owed since the target came is still caught up in full, so a line
  being typed still costs nobody time. P2: the same for every actor.
- **The character catches up in full too** in a fight that goes on (Ti1, P2).

## Room

dq0w's main RAM 2,453 -> 2,187 bytes free (floor 2,048); part den_bodies 116 free, den_things 80; dq0wrom as before. No
part under 64. Only gamerom.bin (U36) changes of the ROM chips.

## Tests mended

Blows fall at other moments now, so three tests needed setting right. None is loosened in what it asks of the game.

- **dq0zones**: game 2 carried on game 1's dungeon, and its rat now lay senseless there. It has a dungeon of its own.
- **dq0felled**: at the menacing pace another rat took up the fight with every blow rigged to miss, and the prompt the
  test waited for never came. Each game's quit is typed mid-round, as dq0fightmid's is.
- **dq0inv.js's "named, not seen"**: the answer to `quit` runs on through the next game's start, but what's seen there was
  counted under the next line; a rat seen and lost before the first command was a false alarm. It's counted now.
