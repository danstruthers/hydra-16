# felledfree: a character come round is always free again, and a look tells a stir once (2026-12-27; as built, for review)

The two tests of the fight suite that failed since b48ff7b6 (ten more tools: another paged ROM, so other timing):
dq0pcfelled on a 2.0A and dq0throwheld on a 1.8D. Base 344b2e47. Both were faults in the game, there before that
commit: its timing only met them. The world's code and the UI's (dq0w, dq0).

## 1. The character come round and never free (dq0pcfelled)

**What was seen.** The character, idle at its prompt with a hostile rat beside it, is bitten and goes senseless. It comes
round in shock, and from then on no line is answered: the quit was never taken, and the torch burnt from 57 minutes to
nothing.

**Why.** The UI is busy from the blow that felled it till the world's E_READY. The world gives E_READY as a busy
character is free. One felled at its prompt wasn't busy (was_busy 0), and the rat's bite had set act.fight. Come round in
shock it can't fight on, so fight_on answered 3, "idle still", and no E_READY was posted. Clear-headed it fights back, and
the round's end frees it: that's why it was met so seldom.

**What was built** (dq0w's main loop). Whoever was out (pc.doing) counts as busy as it comes round, so E_READY always
follows.

**The test.** dq0pcfelled's quit was typed 12.6 million cycles after "Everything goes black.": it had taken over what was
left of the player's pause of the line it replaced. On a 2.0A that was after the character came round. dq0OnWords now
types it with the words, as the test says it does. A new test, dq0pcround, keeps the case the late quit found.

## 2. A stir told twice in a look's answer (dq0throwheld)

**What was seen.** "> look" answered "Something stirs. (D) A giant rat is ahead to your left, 5 feet away, fighting you.
The giant rat scrabbles, but can't get up.", and then the look, which told the same rat again.

**Why.** At the real paces a line's words are in the story from its Enter, but the list of what its answer has told was
begun again only as the line was taken. In between, a stir kept while the line was typed can be told: something told at
once (the rat's scrabbling) has the kept news told before it. That stir stood in the look's answer, and the list forgot it.

**What was built** (dq0's main loop, ans). At the real paces the list is begun as the line is entered, or, typed ahead, as
the line before it is answered. The turns pace is as it was: its news waits for the answer's end (lock2).

**The test.** dq0throwheld is as it was. A new test, dq0stironce, makes the case every time: a stir posted while a look is
typed, and an event told at once put in at its Enter.

## What the player sees

- Knocked out at the prompt and come round in shock, the character answers again.
- A look at the real paces doesn't repeat a stir told between its Enter and its words.

## Room

Main RAM free: dq0 3,238 (3,321 before; floor 3,000), dq0w 2,274 (2,284 before; floor 2,048).

## Assumptions

- WORLD-MODEL.md's 7, nothing told twice in one answer: what's told under a line's echo is in that line's answer.

## Tests

On both boards (1.8D, 2.0A), the build of 344b2e47 with these mends:

- dq0pcfelled, dq0throwheld, dq0pcround and dq0stironce pass. On the old game the two new ones fail on both boards, each
  with its own fault: no line answered after "SHOCK", and the rat told twice.
- The 71 tests near fight, and the 48 more near senses, pass. One needed its scene set: **dq0felled**, whose third game
  on a 2.0A had another rat step into the character's way as it set off ("go left"), 4,604,080 cycles to its first
  letter. Its other rats are sent off as that line's typed.

Not run: the whole suite, and nothing on a board.

## Found, not mended

A walk with a denizen in its way is slow to say so. This said the world searches the way through all the cave twice; that
was a guess, and wrong. It was the look before the words: mended the same day, 2026-12-27-waysoon.md.
