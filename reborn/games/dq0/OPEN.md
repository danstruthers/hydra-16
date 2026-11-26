# DQ0: open questions

The questions still the user's, as of 2026-11-24. Under WORLD-MODEL.md's section 9 these are presentation, balance,
the plug-ins' boundary and the scope of content. Each is asked as a rule: the rule proposed, the cases it settles, and
the choice against it. Open questions that a rule of WORLD-MODEL.md already answers are in ASSUMED.md, as answers the
user may veto. Engineering and tests are the engineer's (section 8): they're in the backlog at the end, not asked.

**How it was made.** On 2026-11-24 (branch docs2), OPEN.md's 91 entries as at d35194df were triaged against
WORLD-MODEL.md:
- 64 settled by a rule went to ASSUMED.md;
- 11 that are the user's became the five questions below;
- 16 that are engineering or tests are in the backlog.

The old entries and their sources: `git show d35194df:reborn/games/dq0/OPEN.md`.

**Keeping it.** When a question is answered, the user's answer goes in DECISIONS.md, and the question leaves this
file. A new question comes here only if AGENTS.md's Scope rules say to ask it, under the rule it would add or change.
The "as built" reports in built/ end with their open questions. Triage them against WORLD-MODEL.md when the branch is
merged:
- settled ones go to ASSUMED.md;
- the user's come here, merged into rules;
- engineering goes to the backlog.

**Not here:**
- **Unbuilt work** that needs no decision. It's in:
  - GAME-CRITIQUE.md's section 10;
  - the last "Left:" note of each row of ENGINE-CRITIQUE.md's status table (its section 11);
  - COMMANDS-CRITIQUE.md's plan;
  - ASSUMED.md's answers, which are now work to build.
- **Rules and builds awaiting the user's review**, with no question put:
  - the old "as built, for review" entries, now in built/<date>-decisions-archive.md;
  - the 48 rules HOUSE.md marks *(new, for review)* (`grep -n "new, for review" HOUSE.md`).

---

## The rule-level questions

- Q1-Q4 were answered on 2026-11-24 (DECISIONS.md, "The rule-level round"); their rules are in WORLD-MODEL.md (P6, S1, section 7).
- Q5 was answered on 2026-11-25 (DECISIONS.md, "The second rule-level round"); its rule is in WORLD-MODEL.md's P1.
- **Q6. A kind's own body against an act row's hands and tool** (par1, built/2026-11-26-par1.md section 8). acts.txt's
  dig row wants two hands and a digging tool; kinds.txt's burrowers (ways d) dig with their claws and no tool. The rule
  proposed: "an act row's hands and tool are a body's means, and a kind's own means (claws for digging) stand for
  them". It settles a burrower's dig, and any act a kind does by its own body. par2 records today's behaviour against
  it in parityknown.txt.

## Engineering backlog

The engineer's, under WORLD-MODEL.md's section 8, and not asked: listed so they aren't lost.
- **P3.** Flags per action (NEEDS_REACH, NEEDS_HELD, NEEDS_LIGHT ...) with a handler per class of thing
  (COMMANDS-CRITIQUE.md's 4.4). The shared paths do those steps for every verb now. Source:
  built/2026-11-15-decisions-archive.md:29.
- **K7.** The sound task goes silent at the hub's pc_out as it reads it, so the knockout blow's own thud may go
  unplayed. The blow is heard before the black-out (B3), so it should always play. Source:
  built/2026-11-14-decisions-archive.md:83-84.
- **K9.** numb (main.c), the test of each event against a black-out, is called on every event: in main RAM, or in an
  overlay at a cost in time. Source: built/2026-11-14-decisions-archive.md:85-86.
- **T1, T2.** The reach is not planned whole ahead (each step walks the tree again), and rs_after_on and rs_using stay
  flags. Source: built/2026-11-12-decisions-archive.md:421-431.
- **T4.** A job come due during a free pass's own pass rides that pass. The single give-way rule on one clock
  (2026-11-17) is to be built over it. Source: built/2026-11-14-decisions-archive.md:442-443.
- **M2.** Seed 70002's ledger clue no longer fits under linegen's THEME_SIZE, so that theme has one clue fewer. The
  clue is what the player sees (P7): win the room back without changing another seed's dungeon. Ask only if that can't
  be done. Source: built/2026-11-17-text.md, its open question 3.
- **W9 (its bug).** The ruleset isn't carried to the next dungeon: without -r, a later dungeon goes back to
  HarnMaster. Source: built/2026-11-21-world1.md.
- **G17.** dq0answer's things lines at 81-87%: a speed branch of their own (ix_pick, o_pacing)? A referee's blow giving
  way to a typed line? Source: speed13 1, 2.
- **G18.** 4-byte stubs in the UI too (194 bytes, where it's 99 over its floor). Source: room7 1. (Its poke race was closed
  by scene1's scenes, 2026-11-24: dq0scene proves it.)
- **R7.** Room and time:
  - a spare of its own for the minds' and the UI's banks;
  - the most-read said rows in the first two banks;
  - 4-byte stubs in dq0harn and dq0p;
  - s_pace_cmd in a smaller part ("step forward" 86.7%, "put the whetstone" 87.4%);
  - the minds' part 14 split (door_way, take_way, about 31K a door).

  Source: room8 1-5.
- **A1.** Game code in the paged ROM, for good: "tried for one module, measured, then decided" (DECISIONS.md:2274).
  It is bank placement, the engineer's under section 8: run the trial, then report the measure and the choice.
- **S2c. The tests' scenes, what's left** (built/2026-11-24-scene1.md, its open questions 1 and 2):
  - the senses get a scene part, by the rule that every task owning state a test sets has one (dq0heading pokes the
    senses' RAM; dq0p is 242 bytes over its floor);
  - blindness a referee fact a scene sets (RS_SCENE), so dq0blind and dq0darklook stop overriding the summary;
  - dq0ahead's raw pokes (dq0saveout's gone: lock2's).
- **F1. A "d" line's first letter as a denizen's kit is drawn**: even2 took four costs off it, even3 the kernel's
  pick's. At cmd1's runs (built/2026-11-26-cmd1.md sections 3, 10) **over D17 in all three layouts at the played pace**:
  dq0felled "d, played" 807,665 (112%) as built, 775,025 (108%) 37-byte, 801,727 (111%) 91-byte; dq0fightmid 777,326 (108%) as
  built, 799,887 (111%) 91-byte; dq0fightcmd 798,666 (111%) 37-byte, 785,424 (109%) 91-byte. The kit's draw (part outfit,
  outdraw) begun during the line's parse, the intent taken after it; moved onto by hub_map's quicker calls (24f62aea).
- **F2. The look's pauses, the far look's work**: won back by even3 (section 10.4); under 90% in all three layouts
  at even4's run too. Its other leads stay (even2's section 3) for the next pause.
- **L1** (the turns pace not exact: the bandits' errands) was closed by even2 (the three-layout table the same but
  dq0stopsweep) (section 1): a test's scene put in place
  whole at the turns pace, the look at the bodies it moved before their intents; dq0lockerrand holds it.
- **E3. The suite's real-pace failures after even2**: dq0felled, dq0letcmd, dq0hold mended by even3; dq0letwhich's
  slow path by even4; dq0lockerrand closed by even5 (6a354b06). At cmd1's runs: dq0answer "played sit" 69-73% (99.5% at
  3249c653: the world's gate, cmd1's 4abfb789); dq0letwhich and dq0pcfelled under 90% in all three layouts. Past 90%: F1's
  "d, played" above; and **dq0hold** as built, its decide run once not held back as a line was typed again.
- **OP2. The one-path rewrite's next stage, step 2: one long-task slot per actor** (one-path.md's 4.2; steps 0 and 1
  done by one0, built/2026-11-26-one0.md). task[who] replaces the minds' re-posts (a denizen's pick and force: wport.c's
  begun-then-done posts, HUB->dig_t[]) and the UI's kept command (main.c's reach 3, 4 and 5, the things' IO_DONE asked
  again, hthings.c's worked); the world's turn loop fires the deed's end for every actor; a denizen's pick and force
  broken off as the character's are (ONE-PATH B3); the minds no longer count a battering. Ti4 (below) belongs with it:
  the line typed during a long task taken at the slot's set moment of game time. Left from step 1 for it: the UI's
  I_WAITs after the reach's steps (main.c's step_go, its IO_STEP reply's wait and long task) and the waits with a
  literal time after a things answer that isn't a deed's (a look into a thing's 30, a taste's 30, the puzzle's 50:
  hthings.c, main.c), feed.c's and errand.c's (steps 9 and 10). Guard: dq0denportal, dq0denfound, dq0doortrap,
  dq0doorfar, dq0doorlies, dq0allydoor, dq0reachstop.
- **Ti4 (with OP2, the one-path step 2). At the turns pace a line typed during a long task is taken at a moment the tasks' timing gives**, not at a set
  moment of game time (built/2026-11-25-even2.md section 11.2): dq0antidote's "drink the antidote" typed in a fight, as
  "there's venom in it." appears, stops it at the round the world is in when the key comes. The rule for the fix: such a
  line taken at the character's next turn (its round's end), whatever the CPU's timing; with a lockstep check that types
  into a long task. dq0scene's game 1 (a fight) the same case, its two sentences parting against the base at cmd1's run.
- **F3. Carriers for takings and stock** (T5: a creature carries what its life needs). Sellers and robbers get a sack
  or a pack in their outfits, so what they take or are given goes in it, not "hung at the belt"; then invknown.txt's
  loose entry goes. Watch dq0trade, dq0farthing and dq0hoard.
- **F4. The rouse keyed and riggable** (fix3's item 11): the character's shock rolls on coming round are rolled under
  the next request's key. Its cheap fix is in turns_run.
- **E1, E2.** HyBASIC's banner (a version, or the free memory?), and docs/01-overview.md's examples (BASIC's shows its
  banner, hylang's leaves its own out). These are the languages' and the emulator's tools, not the game's. Source:
  built/2026-11-21-emu1.md, open questions 1 and 2.
- **OP3. Digging and building in the rewrite's order** (par2, built/2026-11-26-par2.md). one-path.md 4.2 names no step
  for dig, dug, digbegin, roof, digfound, hang or wallup; parityknown.txt lists their divergences under step 11 for now.
  par2 suggests routing them through the doors' deed (step 3). The roof's falling rock tests and hurts only the
  character (P2, B4). Blows and faction fights need step 8: the referees open to actor against actor, strike(att, def),
  and a target field in the minds (par2's report section 5).

## On hold: the between-dungeons work

The town, the scholar's house, the account and prices are on hold (GAME-CRITIQUE.md:31). Their open questions are in
the archived accounts:
- built/2026-11-12-decisions-archive.md:560-568, "dq0acct split: the account and the ruleset's hooks": **For review /
  left**.
- built/2026-11-13-decisions-archive.md:134-151, "The town and the scholar's house: the ruleset's hooks": **For review
  / open questions**.
- built/2026-11-13-decisions-archive.md:421-438, "Town prices, local": **For review / open questions**.
- ENGINE-CRITIQUE.md:683-686, and its status table's row 9 (line 826): the prices of the time between, "Left:".
