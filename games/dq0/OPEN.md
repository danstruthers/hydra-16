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

The old entries and their sources: `git show d35194df:games/dq0/OPEN.md`.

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
- Q6 was answered on 2026-11-27 (DECISIONS.md, "The third rule-level round"); its rule is WORLD-MODEL.md's B8. No
  rule-level question is open.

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
- **W10. Walks, after bw** (built/2026-12-10-bw.md section 11):
  - (The denizens' walk over to a thing aimed past it: **fixed** in aim, 2026-12-11, built/2026-12-11-aim.md. Its
    follow-ups are W11.)
  - **door_ahead** (the door work's walk up to a door on a room's walls) still plans round every body, seen or not,
    and doesn't step: fixing it moves every turns-pace game that opens or closes such a door.
  - **The sight record holds four bodies** (SEE_DENS): a fifth in sight is met, not refused or gone round.
  - **A walk to a place it can't stand on** (not a door's, a window's or a portal's) with a body nearer than its
    nearest place walks up to the body and says the act's own refusal: the ruling's class, untested.
  - **go_to's refusal names the first body on its list**, not the one on the way (the base's, now more walks').
  - **The denizens' turn in a typed line's window** (part den_bodies copied back, some 40,000 cycles): dq0letwhich's
    "take the torch" over the base's worst at layout 0 (586,282, 81%, against 570,187) by phase.
  - **The noise list**: dq0askhold, dq0soundkept and dq0scene's real-pace games move with the minds' timing.

  bw **merged** 2026-12-11 (bfbf4dfc): the suite 596 of 596 on the merged head, the books clean, the game chip's image
  alone changed. Trends noted: dq0answer's turns "dig down" first letter 272,506 (7.1% over its 254,521), its menacing
  look's longest pause 311,991 (36.6% over its 228,356; D17's pause is 1.79M), dq0lookfar's played "turn left" first
  letter 592,873 (10.5% over its 536,618; 82% of D17).
- **W11. Denizens' walks, after aim** (built/2026-12-11-aim.md sections 9 and 10):
  - (One past its leash can't step back inside it: **fixed** in leash, 2026-12-14, built/2026-12-14-leash.md; a lair
    keeper's leash is now its lair's room. Its follow-ups are W12.)
  - **Memory beyond sight** (decided by S3 and Ac4, 2026-12-11, not asked): a denizen remembers the square of a wanted
    thing it saw, goes back for it within its leash, and forgets it when it perceives it gone. It needs a memory the
    world's ask doesn't wipe (the ask carrying the remembered square, or the like). aim's four squares (beyond them
    it looks again from where it stands) are the interim, short of S3.
  - **Wants out of sight at the turns pace** (decided by P1, P2 and P7, not asked): the coarse move for a denizen the
    character can't see must change how it's computed, never what happens. Today an unseen denizen never walks to a
    thing it wants (a bandit out of sight leaves a sword beside it all day). A brief on all the coarse move drops.
  - **AM_FOE never reaches the hub** (one16's): it's set on decide's copy of the actor, never the hub's mood, so the
    look's "fighting." can't show. In dq0factionfight a bandit that struck down a rat and never comes at the
    character is told "fighting you." The fix: decide copies the bit to the hub's mood.
  - **A mind writes the world's dig_t**: s_homes clears TW_CAUGHT itself (`HUB->dig_t[k] = 0;`, one17's filch),
    which the hub's owner table forbids. No test reaches it (the hub-writer check counts 0).

  aim **merged** 2026-12-11 (91a8a39a): the suite 600 of 600 on the merged head; against bw's merge only dq0denwayheld
  (+ "The bandit snatches up their sword.", the fix) and dq0scene's real-pace noise past the noise list; the books
  clean; no ROM chip changed (dq0d and the world's take load from the SD card). Trends noted: dq0answer's menacing
  look's longest pause 325,150 (42.4% over its 228,356; D17's pause 1.79M), dq0starttime's seed 123456789 start
  326,514,548 (5.2% over its 310,518,303). dq0letwhich's sweep (aim's, section 7): worsts 550,189 / 553,271 /
  565,413 at layouts 0 / 37 / 91, the last 3,789 over bw's, the denizens' turn landing in its window (W10).
- **W12. After leash** (built/2026-12-14-leash.md sections 3, 4 and 11):
  - **Home on another stratum** (decided by P1 and P2, 2026-12-14, not asked): a creature off its home's stratum goes
    back to it across a flight. No mind crosses a flight today but an ally coming along, so it needs a mind that is
    no ally to find and cross one. The interim: it walks toward the square over or under its home (section 4).
  - (A hole in Ti4's hold, turn_held's quiet counted from the world's last news: **fixed** in hold, 2026-12-15,
    built/2026-12-14-hold.md; dq0locktask is back on -R 7. Its follow-ups are W13.)
  - **A walk to and fro for good** (s_way and step_for, the base's): a walker whose way's next square is taken takes
    its greedy step, which round a corner leads back the way it came, and it goes to and fro while the square stays
    taken. In dq0folkmeals' day game at its own dice two soldiers miss a meal so (it plays at -R 6). The fix (wait,
    or bar the square just left) changes every walk that meets another walker on its way.
  - **An unseen hungry lair beast roams twice as far as a seen one** (P2): roam's reach for a lair keeper is its
    room's width, which fends doubles, so s_wander's box is 4w+1 squares across; decide's hungry reach is twice half
    the room's length, about w. Before leash both were 4.
  - **dq0line's held dwarf misses the character at some dice** (the base's too, at -R 2): one of its readings is 0,
    its eyes turned away once as it decides. Unread.

  leash **merged** 2026-12-14 (18627fc6): the suite 604 of 604 on the merged head; against aim's merge 21 tests past
  the noise list, each traced (the report's section 7): eleven scenes re-set (the dice offset alone) and dq0line's
  held dwarf's home held, lair folk about their rooms, walks home, and dq0askhold's and dq0scene's real-pace games
  (W10's); the books clean; no ROM chip changed. Trends noted: dq0answer's played look's longest pause 368,974
  (50.2% over its 245,604; D17's pause 1.79M) and played inventory first letter 244,358 (5.0% over its 232,695); the
  menacing look (36.4%), dq0lookfar's turn left (6.3%) and dq0starttime (5.4%) as before. dq0letwhich's sweep (the
  report's section 8): worsts 564,283 and 575,366 at layouts 0 and 37, over aim's, the minds' and the world's turn in
  the line's window (W10); none past 85%.
- **W13. After hold** (built/2026-12-14-hold.md sections 10 and 11):
  - (Ti4 at a short task's step: **fixed** in stephold, 2026-12-16, built/2026-12-15-stephold.md; the stop tests ask
    one outcome. Its follow-ups are W14.)
  - (Real paces: a heard act kept while a line is typed, and news kept through lines typed ahead: **decided** by the
    user 2026-12-16 and **fixed** in newsnow, 2026-12-16, built/2026-12-16-newsnow.md. Its follow-ups are W16.)
  - **The UI reads its two rings one after the other** (events, then heard): news the world posts between the two
    reads is told out of the world's order (seen once, dq0harmtox at layout 0). A sequence number the world stamps on
    both rings, or one read of both, would settle it; it touches every line's telling. **Decided** (W16's rings item).
  - **The look's list leaves a fifth body out** (W10's room) while the tellings name it: a look can list four bodies
    and not the rat it then says bites the character. A list keeping the nearest four, or a larger one, would mend it.
  - **seen_now has its own rule**: it stops a long task for a hidden body too, with no darkvision cut. Making it
    beat_seen's (perception's) would move where long tasks stop.
  - **An act at another square** (a door's, a wall dug, a square built) names the body by that square's mark, even
    when the body itself can't be made out. E_DEN's seen byte has bit 3 free in every form for the body's own mark.
  - **"You can't get near enough to something."**: in dq0fightverbs and dq0turnback the rat named in sight walks out
    of it as the character closes. Words that say so ("The giant rat is out of sight now.") would read better.
  - **told_seen follows E_TASK and E_FIGHT marks only**: the status line's foe can be named as an earlier telling had
    it while a later E_DEN of the same body was told otherwise.
  - **The senses' window** (dq0p.c): a mind's ask can be answered after a line's first key; sense_held's look, then
    light_events and the part's copy, all preemptible, and s_sense_actor looks at nothing. A look at the keys at
    s_sense_actor's start, as s_den_intents has, would narrow it. None seen in the runs.
  - **A real pace's long wait holds for a line with no bound** and serves no things (the base's); no test reaches it.
  - **No test watches the turns pace's speed**: a held turn stalled 30 s in round 1 passed every test, only slower. A
    trend on cycles per held turn would catch it. v_may's keys test at the turns pace has no failing case.
  - **The scene harness** (tests only): a scene's second part goes in wherever the world's pass is (sc_put); a scene
    with a maker part can wait 30 s on a chunk made ahead (dq0m.c's ahead_wanted doesn't look for a scene, as
    ahead_held does).
  - **main.c's took stays set after its line** until the next line typed while busy; untraced whether a game reaches
    the case (news held after it waits till it's cleared).
  - **Smaller**: the UI gives its word only at its next look (up to a nap, 120,000 cycles, after the quiet); the
    line's rate is read once as the game starts (a rate changed mid-game, or an XOFF, isn't seen); dq0handy's base
    stalled 30 s at layouts 37 and 91, untraced; dq0rom has 93 bytes left.

  hold **merged** 2026-12-15 (0dde93d2): the suite 608 of 608 on the merged head; against leash's merge 24 tests past
  the noise list, each traced in the report (sections 6 and 7): a line's echo after the news before it, an event
  judged seen at its own square, the pit's square kept in sight, a body in plain view named, and dq0askhold's
  real-pace game (W10's); the books clean; the game ROM chip (U36) changed, prom0-2 not. At the turns pace a line's
  echo now waits for the news before it: up to 3.6 s (dq0tasks' dig start), 1.2 to 1.8 s commonly. Trends noted:
  dq0traces' step 1,948,459 (7.9% over its 1,805,880; leash's 1,846,859), new past 5%; the menacing look (32.0%),
  dq0lookfar's turn left (6.1%) and dq0starttime (5.1%) as before. The UI's main RAM 3,194 free.
- **W14. After stephold** (built/2026-12-15-stephold.md section 10):
  - (A stop between a list's parts said "You aren't doing anything to stop.": **fixed** in liststop, 2026-12-16,
    built/2026-12-16-liststop.md; "You stop there.", by P3. Its follow-ups are W15.)
  - **A command that takes no time** (a look, the inventory): the denizens' turn at its words isn't held, so a line
    typed at them could be echoed either side of news that turn tells. No test finds such news. Holding it would hold
    every command's prompt for the quiet, after a look's rest.
  - **The margin past the quiet** (hold's too): a key after TURN_QUIET but before the UI's next look (up to a tick and
    a pass of its loop) is taken before the next step. The ACIA keeps no time of its own to count from.
  - **The reaches made faster, untraced**: a reach's command takes 0.7M to 3.8M cycles less on average by kind, though
    each step waits for its quiet (the pack off to "You hold the backpack open." 10.68M in the base, 8.88M now). A
    profile of one such gap in both would say why.
  - **The steps' pace**: a list's and "take all"'s steps now wait some 0.4M cycles each (the denizens' turn after the
    quiet). Running the senses' look and the denizens' turn while the words go out would need their outcome to wait
    for a line typed in the quiet; only if it's found slow in play.
  - **dq0stopsweep stays on the noise list**: its stops come at fixed cycles, so the layouts put them at other places
    against the words; each lands where the rule says for its key (its new check).

  stephold **merged** 2026-12-16 (60d53030): the suite 609 of 609 on the merged head (dq0stephold new); against hold's
  merge 4 tests past the noise list, each traced in the report (section 7): dq0reachstop's and dq0reachflee's stops at
  the step whose words were out, dq0packsteps' and dq0lookkeys' echoes after the step's words; and dq0askhold's
  real-pace game (W10's); the books clean; the game ROM chip (U36) changed, prom0-2 not. A list's and "take all"'s
  steps now wait for the quiet after their words, some 0.4M cycles each. No trend past 5%. The UI's main RAM 3,202
  free, the world's 2,440.
- **W15. After liststop** (built/2026-12-16-liststop.md section 9):
  - **A real-pace stop answered after a line typed behind it** (decided by P2 and the order lines are typed, not
    asked; not built): "stop" and "drop the torch" typed together between a list's parts, the world answers the
    stop's I_STOP after the drop's ("You put down the lit torch. You aren't doing anything to stop."), so at a real
    pace it can still say the base's words (main.c's order, reach1's). Its answer is to come before the next line's,
    its words the turns pace's: decided where the stop is carried out (hself.c's H_STOP, dq0rom 93 bytes free) and
    carried with its I_STOP, or the UI counting the stops in flight.
  - **A stop typed as one of a list's own parts** ("drop the tinderbox, stop, look"; decided by P4, not asked; left
    as it is): taken in its turn, it stops what's under way then ("You aren't doing anything to stop." here), and the
    parts after it are the player's own commands, carried out. The base's too.
  - **parts.c's mark on a stop's line clears itself** (lgo): answered some other way than TE_IDLE or a stopped task
    (a fast's vow ended by "stop"), it stays only till a later line is taken and never matches again. For whoever
    next changes the stop's paths.
  - **dq0starttime drifts up**: 328.3M cycles at layout 0 (5.7% over its 310.5M; hold's 326.3M, stephold's
    325.5M to 328.0M by layout), a real-pace measure, no merge's alone. A profile of the start against its trend's
    run would say where; or the trend taken as it is.

  liststop **merged** 2026-12-16 (dcc917b2): the suite 610 of 610 on the merged head (dq0listrest new); against
  stephold's merge 1 test past the noise list, traced in the report (section 6): dq0stephold's list games, "You stop
  there." 23 -> 31, "You aren't doing anything to stop." 10 -> 2; and dq0askhold's and dq0soundkept's real-pace games
  (W10's). A stop between "drop all"'s things or "drop d e"'s lines no longer breaks the queue ("I don't know how to
  it."). The books clean; the game ROM chip (U36) changed, prom0-2 not. Trends past 5%: dq0answer's normal look's
  longest pause 317,613 (9.0%; a median of three real-pace looks, 187K to 402K across stephold's own runs) and
  dq0starttime (5.7%, above). The UI's main RAM 3,202 free; overlay 6 1,438 (blows.c's target code to overlay 15).
- **W16. After newsnow** (built/2026-12-16-newsnow.md sections 10 and 11):
  - (Two base bugs, an overlay's byte copied through hub_mem: **fixed** in winbyte, 2026-12-17,
    built/2026-12-16-winbyte.md, with a third (the account's reward thing), a build check (tools/winargs.js) and a
    runtime check (tests/lib/winargs.js). The look's hold of 2026-11-18 now takes effect. Its follow-ups are W17.)
  - **The two rings' order** (its question 1; decided by section 7, not asked: news is told in the world's order at
    the turns pace, and kept news never after news that came after it at the real paces, across the rings as within
    one; not built): a stamp on every event in one count (struct msg's 16 bytes are all used: a message-format change)
    or a hub counter read with each. W13's rings item is the same.
  - **Lines typed ahead hold the world's long jobs** (its question 2; decided by section 7's "waits no longer than it
    must", not asked; not built): keys_hold holds the bodies' look while a line waits typed ahead, so a denizen come
    into sight is seen up to three seconds late (three bandits one stir). The user's "Hold back" (2026-11-04) is for a
    line being typed; one typed ahead and waiting isn't. The look runs as it comes; D17 for the lines waiting is the
    engineer's (P7: a job broken off as a line is taken, say). Only if no way meets both is it a question.
  - **News mid-round with a line waiting** (its question 3; decided by section 7, not asked; not built): a line held
    behind a round is neither being typed nor answered, so news that comes mid-round is told in a quiet then, not kept
    to the round's end (the relaxed pace's five seconds). The held line's first words (start2's) stay the engineer's to
    keep under D17.
  - **A burst of news mid-line** (finding 2): kept news now goes out with a blow told at once, so a line entered just
    after it waits for those words too. At 115,200 baud a few thousand cycles; at the serial line's default rate a dig
    cell's inventory took 814,950 cycles (113% of D17's figure, which is set at 115,200).
  - **dq0lookfar's look across, 88.6% of its pause** (1,585,934 at layout 37; the base 1,558,551): the new per-pass
    checks cost some 350 cycles a pass of the UI's loop. Under 90%; the next to win back if it rises.
  - **Smaller**: hub.h's snd_q comment doesn't name the 18th byte (SQ_SEQ: the place); dens.c's stir held as a key
    comes gets its place late (harmless: nothing can be kept between).

  newsnow **merged** 2026-12-16 (e0197d3b): the suite 612 of 612 on the merged head (dq0keptfirst and dq0keptahead
  new); against liststop's merge 1 test past the noise list, traced in the report (section 6): dq0askhold's
  normal-pace game, a rat's stir told after "drop j"'s answer, before the next line (the rule). At the turns pace every
  game the base's. The books clean; the game ROM chip (U36) changed, prom0-2 not. Trends past 5%: dq0answer's menacing
  look's longest pause (35.4%; hold's 32.0%), dq0traces' step (7.0%; hold's 7.9%), dq0lookfar's turn left's first
  letter, menacing 579,013 (8.1%) and played 583,565 (8.7%), single real-pace samples, and dq0starttime (5.3%). D17:
  the sweep's worsts 560,701 / 552,054 / 579,901, the suite's worst first letter 596,376. The UI's main RAM 3,199
  free; dq0rom 79, overlay 13 78.
- **W17. After winbyte** (built/2026-12-16-winbyte.md sections 11 and 12):
  - (The traces' journal's counts never cleared: **fixed** in trailclr, 2026-12-17, built/2026-12-17-trailclr.md:
    hub_create clears DEN_BANK to WORLD_BANK, so neither the board's power-up RAM nor a session's game before is taken
    in as this game's traces; with it a race in the maker (a chunk's slot read before its chunk was in it). Its
    follow-ups are W18.)
  - (A look one way at high Eyesight into a lit room nears D17: **fixed** in farlook, 2026-12-21,
    built/2026-12-17-farlook.md: the worst case the rules allow, Eyesight 18 and a look worked out whole, 2.18M-2.25M
    on the base, 1.47M-1.54M now (83-86%), dq0lookwhole; the look across 27-33% quicker. Its follow-ups are W19.)
  - **The look's hold at the turns pace** (its question 1; decided by P2 and section 8, not asked): one hold at every
    pace, as built. It changes no sentence there; it keeps the maker giving way through the far part (one pause
    1,406,477 -> 1,489,217, 83%).
  - **The suite with the banks filled by default** (its question 3; decided by P1 and section 8, not asked: the
    board's RAM comes up random, not 0s): after the journal's fix (trailclr, done), the suite runs with
    HYDRA_BANKFILL. bdivs (finding 6: its expected bytes include a BASIC cell's never-written bytes) compares the
    number's own bytes, or the base's tests run unfilled. Not built.
  - **What the build check can't follow** (finding 3): calls through a pointer, the kernel's entries, longjmp, the
    world's ln_seen. The runtime check covers the UI's hub_mem in every test; the maker's and the referee's bread and
    bwrite only with WINARGS=all (about 13% slower): a WINARGS=all suite now and then.
  - **The base system reads RAM it never wrote** (findings 7 and 8): the console, the sound task, the RAM disk, the
    kernel at boot; harmless as far as the survey shows, and out of bounds. A read-before-write mode in machine.js
    would survey every test.
  - **Smaller**: no test gives a reward thing (finding 2; waits with the account, on hold); "Your won't dig
    masonry." (finding 4: a named tool's words with its word empty, unreachable now); dq0keptfirst isn't on
    tests/noise.txt, though its real-pace denizens move by timing in every layout.

  winbyte **merged** 2026-12-17 (d6eda75a): the suite 614 of 614 on the merged head (dq0lookstir and dq0digbest new;
  the runtime check no fault); against newsnow's merge 2 tests past the noise list, both timing: dq0keptfirst's rats
  felled and dq0scene's squeaks at other moments (neither has a look one way). At the turns pace the hold changes no
  sentence. The books clean; the game ROM chip (U36) changed, prom0-2 not. Trends past 5%: dq0answer's normal look,
  its longest pause 393,600 (35.1%) and whole (9.4%), dq0lookfar's turn left's first letter (5.4%), dq0starttime
  (5.9%). D17: the sweep's worsts 575,757 / 556,267 / 554,001; the suite's worst first letter 619,862 (86%) and
  worst pause 1,608,753 (89.9%), both dq0lookfar's, timing. The UI's main RAM 3,186 free; dq0rom 73, overlay 13 114.
- **W18. After trailclr** (built/2026-12-17-trailclr.md):
  - **All 26 hub banks cleared as the hub's made?** (its open question 1; decided by section 8, not asked: no). The
    survey found every other bank written by its owner before anything reads it; clearing them would cost some 1.2M
    cycles (0.4%) a start for nothing found. The suite with the banks filled (W17) is what catches the next one.
  - **dq0lookfar's played first look, whole 6.2M** (157.6% over its trend of 2.4M, in every layout; traced at the
    merge): the session's fifth game, which on the base began with the four games' traces in its store. A rat now
    stirs in sight just after the look, and "whole" runs to the prompt, so it counts that news. The look's own words
    are the base's (first letter 326,156, longest pause 547,996). Take the trend as it is now, or measure a look's
    own words for its whole.
  - **Smaller**: cast_row reads squares outside the grid way_grid made (harmless); dq0nacct reads 6 bytes of its own
    bank before writing them (the account, on hold); a read-before-write mode in machine.js not committed (on, about
    1.65 times as long a test).

  trailclr **merged** 2026-12-17 (c6135989): the suite 615 of 615 on the merged head (dq0journalclr new); against
  winbyte's merge 6 tests past the noise list, as the report traces: dq0prints and dq0housefaults the old traces gone
  (at the turns pace too, every layout: "A few sandalled feet", not "Several", in a session's later game; no
  second rat following game 15's trail), dq0scene and dq0askhold the old traces and timing, dq0keptfirst and
  dq0lookstir timing. With the banks filled every DQ0 test as its plain run. The books clean; no ROM chip changed
  (gamerom.bin 49131da5, prom0-2 the same). Trends past 5%: dq0lookfar's played first look's whole (above),
  dq0answer's menacing look's longest pause (32.4%), dq0starttime (5.6%). D17: the sweep's worsts 594,627 / 570,665
  / 569,969 (79-83%, timing, profiled); the suite's worst first letter 591,548, its worst pause 1,578,777.
- **W19. After farlook** (built/2026-12-17-farlook.md sections 6, 15 and 16):
  - **A light changing just before a look one way** (its open question 1; **the user's answer** 2026-12-21): lamps
    in reach and a light changed at the Enter, the look is worked out whole with the light layer made again, some
    180,000 cycles a lamp (the base's 340,000): one lamp 1.69M-1.73M (97%), four 2.21M-2.28M, eight some 3.0M (the
    base's 2.54M, 3.6M, 5.0M: past D17 there too). The game's limits: 8 lit things kept, a reach of 6 at most, a lamp
    lighting four chunks. Engineering that changes nothing told (P7, the engineer's): E_LIGHT telling a light's change
    from a square's (a message change: each lamp's lines kept across requests, only the lamp changed cast again),
    and the light layer worked out in the senses' idle time (only a change in the last moment before the Enter then
    costs the look). Neither bounds the worst case. The user accepted it: the look told whole after the light's
    change, its pause past D17 a trend, not a failure; the engineering above only makes it rarer, not needed now.
  - **A part's own data reverts when the part is copied back** (finding 1; found by the daylight lost in dq0denleash
    and dq0world): a value a part sets before a call into another part is lost when its image is copied back. A
    survey of every task's parts: data written before a call into another part and read after it.
  - **The world reads walls past a chunk's edge** (finding 2): fixed in walledge, 2026-12-22 (W20).
  - **A light's change makes the sound layer stale too** (finding 4): E_LIGHT bumps sgen, so the next look copies
    part den_senses in again and pulses (some 72,000 cycles) though nothing heard changed.
  - **The senses' room is tight** (finding 5): dq0prom 66 bytes free (99 since walledge), part den_senses 71 (the swap
    area sized to it).
    s_zones_seen into dq0prom would keep dq0lookwhole's one run over 85% (86.3%, a part copied in) out of the look.
  - **A glance's pause grows some 100,000 cycles a denizen told** (finding 8): dq0answer's glance 190,000 telling one
    rat, 390,000 telling three (its trend 63% over, timing: three rats in sight now). Eight would be some 900,000. A
    test with a crowd in sight would bound it.
  - **dq0answer's put and take, first letters 88-89.1%** (636,435 at layout 0, 641,714 at 37; G17's lines): the UI's,
    the commands task's and the world's work function for function the base's, the rest other tasks' turns in the
    window (profiled). Under 90%; G17 is the way to win it back if it rises.
  - **Smaller**: tests typed at a fixed delay move with the code's speed (finding 3: dq0reachflee retuned to 2.5M,
    dq0stephold, dq0stopsweep; a fixed margin after the words waited for would hold them); a run's pause moves by up
    to some 100,000 cycles with the tasks' turns (finding 7); sight.c's comment after zones_seen is out of date (the
    reset harmless; left, so as not to move dq0prom's stamp); dq0lookfar's "whole" (W18's) 5.6M now; the report's
    U36 md5 (9e3f758a) is an earlier build's: the final code's gamerom.bin is 839e0a64.

  farlook **merged** 2026-12-21 (99dcefc8): the suite 617 of 617 on the merged head (dq0lookwhole and promgamefree
  new); against trailclr's merge 26 tests past the noise list, as the report traces: dq0denleash and dq0world a
  skylight's daylight now told (a base bug: sun_ lost by a part's copy), dq0cavern no phantom doorway 49 feet higher
  (a base bug: a wall read past the chunk, fixed), dq0stephold a stop at a fixed delay a step later, dq0askhold,
  dq0keptfirst, dq0lookstir and dq0soundkept the minds' timing, and 18 system tests' tick figures (the boot a shorter
  directory). The books clean. prom0 (U31) changed once (5df95f17: its directory names no game module, the user's
  of 2026-12-21) and U36 (839e0a64: its own list, dq0prom); prom1 and prom2 the same. Trends past 5%: dq0answer's
  normal look's longest pause (30.9%) and whole (11.3%), its played look's longest pause (63.4%: three rats told),
  dq0lookfar's played first look's whole (132.6%). D17: the suite's worst pause 1,487,714 (dq0lookwhole, 83%), its
  worst first letter 636,435 (88%); the sweep's worsts 597,929 / 612,089 / 590,338. The senses' main RAM 2,151 free
  (floor 2,048), the UI's 3,195, dq0prom 66, dq0rom 73.
- **W20. After walledge** (built/2026-12-22-walledge.md sections 11 and 12):
  - **A journey out of a great cavern's part** (finding 1; its open question 1, **decided by the rules**, not asked):
    a journey's leg (s_way_out) and go's walk to a passage weigh only a room's doors and passages' mouths, so a
    cavern's part filling its chunk (seed 3's 19,11 and 19,12, dq0 -T -V) has no way out for a journey: "You've lost
    your way". The rule: a great cavern's open edge, its floor running on into the next chunk, is a way out of its
    room for a journey as far as the character knows the floor beyond it (the way back "as far as the character's
    bearings and maps allow", DECISIONS.md's names for rooms, 2026-10-16; P1: a chunk's edge is no feature of the
    world; P3: every way out of the same class, not only a door or a mouth). The leg walks to the edge and on, the
    next chunk's room its next leg. The engineer's to build; a test from 19,11 back to the grotto.
  - **A journey through water tells each wade** (finding 2): "go back to the grotto" from 19,11 through seed 3's
    flooded tunnels told "You wade into the water, a foot or two deep." and "You wade out of the water." 39 times
    each in one answer (the guard in every dq0 test: a sentence told twice in one answer). The base took a door past
    the chunk's edge there instead, so it never showed. Nothing is told twice (WORLD-MODEL.md section 7): a journey's
    wading told once a leg, as its next place is; a test of a journey through water.
  - **Bounds to make structural** (findings 3-5; nothing reaches them today): way()'s bound is its room's box
    (dq0w.c:752), which runs past the chunk at a room on its edge (`tx < CW && ty < CW`, some 8 bytes of dq0w's main
    RAM); the doors' neighbours' int compares (fixtures.c:135 o_put_portc, pass.c:286 door()'s bar) let -1 through,
    where unsigned bounds (sky.c's, o_put_window's now) are smaller; eyes.c:150's lamp square wraps at x 0 for an
    R_LIT room (none reaches the edge; a lit cavern part would).

  walledge **merged** 2026-12-22 (70c6156c): wall_tile gives no square for a wall past its chunk's edge (the world's
  walk to a door, its way out and the door ahead, the senses' doors seen: farlook's own guard in sight.c gone), and
  s_go_to's, the senses' mouth's and the maker's windows' neighbours are bounded too. At the base, seed 3's "go back
  to the grotto" from 19,11 (dq0 -T -V) set out by a door read in dq0wrom's bytes past the edge, some 1,900 squares
  off the stratum's chunks. dq0walledge (new) plants door-looking bytes past the edge and fails on the base at all
  four scene sites; the maker's windows proved by a harness (no scene reaches them at will). The suite 629 of 629 on
  the merged head, its transcripts the branch's own run's to the sentence; against the base the turns pace the same
  in every layout, 5 real-pace tests past the noise list (dq0keptfirst, dq0lookstir, dq0lookwhole, dq0scene,
  dq0soundkept: fights and stirs by the tasks' timing, as between the base's own layouts). The books clean. Only U36
  changed (f1e9cf64); prom0-2 and the BIOS the same. Room: dq0w 2,449 -> 2,453 free, the senses' 2,151 -> 2,155,
  dq0prom 66 -> 99, the UI and dq0rom as before. D17: the suite's worst first letter 606,450 (84%), its worst pause
  1,508,207 (84%); the sweep's worsts 560,580 / 557,964 / 562,661 (77-78%).
- **W21. After HydraOS 2.0** (reborn merged in, 2026-12-26: the 2.0A board beside the 1.8D, ABI 2, two consoles):
  - **The game on the new consoles**: **done** 2026-12-26 (branch veraplay, built/2026-12-26-veraplay.md). The code for
    the mirrored terminals is gone; on a Vera X's screen the game times its words by the screen, not by the serial
    port's speed; it starts from rc over the screen's shell too, silent when only one task is left for it, and says so
    when there are too few. dq0vera, dq0veraplain, dq0verafull and dq0veraserial test it, and `SCREEN=1` plays the
    game's other tests on the card, at its keyboard, its mouse moving (hydra-os/tests/TESTING.md).
  - **Scrolling the Vera X's window**: **done** 2026-12-26 (branch vidscroll, built/2026-12-26-vidscroll.md). vid
    copied the window's 55 rows for each line, about 110,000 cycles; now it moves the whole picture up a row by the
    card's own scroll and copies the few rows that stay, about 10,300 (vidregion).
  - **First letters still late on the Vera X**: **done** 2026-12-27 (branch vidlate, built/2026-12-27-vidlate.md).
    The scheduler didn't see vid, called by the console for the UI, as the foreground's; a key at that keyboard woke
    nobody, so a line's Enter waited up to 4 ticks; and kdev's bus, the console, vid and the game's own work were
    each made cheaper. One first letter of 780 in the game's tests was over D17 on a 1.8D (the next item); none on a 2.0A.
  - **"Attack the rat" late in a fight, on a 1.8D** (found by vidlate's last merge: dq0fightcmd at 811,076 cycles with
    SCREEN=1, D17's 720,000; on the serial port too, seeds 1, 4 and 10): **done** 2026-12-28. It was the tests', not
    the game's: a line waiting for its test's scene rang the world and the minds each tick (part scene, main.c), and
    each let its pile of rings go one at a time, some 280,000 cycles in all, inside the line's window. Only the one
    whose part's to do is rung now, each eighth nap. The worst of 10 seeds is 510,000 on the serial port, and of 6 with
    SCREEN=1, 570,000.
  - **Two kinds of line over D17 on a 1.8D, timed by no test** (found by vidlate; on the serial port too, seed 3):
    - **going down or up the stairs**: 618,000 to 1,020,000 cycles to "You start up the stairway." (the world's path
      search comes before its first words);
    - **"look at" a thing that isn't there**: 606,000 to 784,000, a lid or a drawer 727,000 to 854,000.
    A test of each, with the mending.
  - **The command corpus's checks** (found by vidlate, there before it): commandcorpus.js has one error in 711
    ("brick up the way", commands.corpus:614: object=way, VB_BUILD, aux 2); commandcompile.js passes 661 of 711.
  - **Keys typed ahead at the Vera X's keyboard**: **done** 2026-12-27 (branch vidkeys, built/2026-12-27-vidkeys.md).
    kdev looks at the keyboard in the foreground's turns, with the game; a console window keeps 127 keys, not 63.
    dq0verakeys and kbinahead test it.
  - **The Vera X's scrollback has none of the story** (a note): the window keeps the lines that leave its top row, and
    the game scrolls the rows below its status line.
  - **The character's blows and its foe's, at the real paces**: **done** 2026-12-26 (branch fightpace,
    built/2026-12-26-fightpace.md). The character's round was right; its foe struck too often, up to 46 bites in 16
    rounds, paying off time from before the fight. The clock had leapt by the Hydra's time since power-up as a game
    began; a blow was struck for a moment before its target had come there; and the character's next round was counted
    from when the world came to it, not from its last one's end. Now a blow a round each, at each pace on both boards
    (dq0fightpace).
  - **A crowd at the menacing pace on a 1.8D**: with three or more rats fighting at once, the CPU has less time than
    their blows need (about 1.2M cycles a blow; 7.2M a round), so they fall behind the clock and then catch up in
    bursts. Seen while measuring fightpace: one rat struck 9 blows in 16 rounds as others joined in. And one rat alone,
    its first bite four rounds late, struck the time owed off in a burst (vidlate, 2026-12-27). Cheaper blows or a
    turn shared more evenly would mend it.
  - **A look one way on a 1.8D, over D17 at some phases**: **done** 2026-12-26 (branch slowlook,
    built/2026-12-26-slowlook.md). The look began 310,000 cycles late: a hurt character's body, and every denizen's,
    had its minute told in the look's way. Now a pass of its own at the real paces, after the line in hand:
    dq0lookwhole's worst pause 1,825,840 to 1,691,495 (94%) over the lag sweep, some 1,500,000 as a rule. The 94%:
    keys held past three seconds, the Enter just after the referee's asked; some one look in a hundred.
  - **A walk with a denizen in its way is slow to say so** (found by felledfree, on a 2.0A): **done** 2026-12-27
    (built/2026-12-27-waysoon.md). "> go left" with a rat there answered "A giant rat is in the way." 4,604,080 cycles
    after its Enter (D17's first letter there is 1,440,000). It wasn't the way's search, as this said: the character
    turned and looked before the words, and that look slept half a second for a UI that was waiting for the words. Now
    the words come first, and a look sleeps only for a UI with something in hand: some 520,000 cycles, 560,000 on a
    1.8D. A shut door beside the character was as slow, and is mended with it. dq0waysoon tests both.
  - **Two rings, one order** (found by slowlook, on a 2.0A): the world's news for the character (eq) and the denizens'
    (dq: blows, falls, a thing dropped) are read by the UI one ring after the other, so two sentences posted one to
    each, close together, can come out in either order by when the UI looks: against Ti4 at the turns pace. A fight's
    stop and its last blow are mended (events: heard () first, as for E_READY and TE_BODY). Left: "You drop your
    torch." before or after "The bite burns: there's venom in it." (dq0lockquiet's -R 13, 2 of 35 lags on a 2.0A).
    A mark in each of eq's events of how far dq had come as it was posted would settle every case.
  - **"There's no door that way." of a door in sight** (seen in dq0answer's menacing game, seed 3): the walk to the
    door stopped by a rat ("A giant rat is in the way."), then "open the door", "close the door" and "bar the door"
    each "You head for the door. There's no door that way.", though the look still tells the door ahead. Not traced:
    the walk seems taken as done, and the door then not found in reach (dq0w.c's s_door_work, door_ahead).
  - **The kernel's room**: the BIOS ROM's resident page has 65 bytes free, and hylang's first bank 9: whatever adds to
    either must first make room.

  reborn **merged** 2026-12-26. The game's own code is as it was but for a line's hold, reborn's fix brought over: held
  from the line's first key (the hub's ui_kt), so the minds, the senses and the world are at work again together, not
  three seconds each after the last. The suites on the merged build, on both boards: the base's 34, the system's 231,
  the game's 457 (the three above skipped). Tests that had only run on a 1.8D made true at both speeds: the held
  lines, the pauses and D17's targets are times, not cycles. The words of the games at the turns pace the same, "ABI
  2" apart. The scheduler checked pick by pick against its model (base/tools/schedcheck.js, FD_WAIT's waits in it
  now): no mismatch. D17 on a 1.8D: the worst first letter 601,710 (84%), the worst pause 1,499,979 (84%), both
  dq0lookwhole's; on a 2.0A, 1,057,990 (73% of its 1,440,000) and 1,356,606 (38%). Room: the UI 3,168, dq0w 2,453,
  the minds (dq0d) 2,161, the senses (dq0p) 2,155, dq0prom 99.
- **G17.** dq0answer's things lines at 81-87%: a speed branch of their own (ix_pick, o_pacing)? A referee's blow giving
  way to a typed line? Source: speed13 1, 2. RT1's stage 3 (rt3, 2026-12-10, built/2026-12-09-rt3.md sections 4
  and 8) didn't change the whetstone's own work (its worst window's foreground 562,325 cycles, the base's 562,060; no
  part copied in it, before or after): its worst 618,971 (86%) at one lag of eight at layout 0, the sound's step and
  T12 in its window by phase (55,974), 95.2% of its bound. Its own work, up to 557,900 cycles, is over the 524,000
  that D17 holds for by design: what's left between the bound and D17 is this item's.
- **G18.** 4-byte stubs in the UI too (194 bytes, where it's 99 over its floor). Source: room7 1. (Its poke race was closed
  by scene1's scenes, 2026-11-24: dq0scene proves it.) Not needed for room since A1's stage 2 (2026-12-08: the UI
  7,551 free, 4,551 over its floor), unless RT1's stage 3 takes a second swap area (3,150 left then). RT1's stage 3
  (rt3, 2026-12-10) took none, but put s_pace_cmd in the UI's main RAM and the rest of its hot parts in dq0rom: the UI
  3,528 free, 528 over its floor (3,437 at 91 bytes, against 2,900), dq0rom 332 bytes left.
- **R7.** Room and time:
  - a spare of its own for the minds' and the UI's banks;
  - the most-read said rows in the first two banks;
  - 4-byte stubs in dq0harn and dq0p;
  - s_pace_cmd in a smaller part ("step forward" 86.7%, "put the whetstone" 87.4%): **done another way** by rt3's
    stage (a) (2026-12-09, built/2026-12-09-rt3.md 1): s_pace_cmd in the UI's main RAM, its copies gone (dq0rom's
    2,208 bytes left were too few); travel stays in part pace;
  - the minds' part 14 split (door_way, take_way, about 31K a door).

  Source: room8 1-5. A1 (2026-12-08, built/2026-12-08-a1.md) gives the last three a second way: a task's ROM module
  (its link's ROM area, a rom.s, bank.s's ROM_MODULE and a line in games/rom.txt, a bank of the 13 left): dq0harn's
  and dq0p's room by main code moved there instead of the stubs; s_pace_cmd's and part 14's copies ended by their
  code in the ROM, wherever romChecked allows (nothing the library calls back). Each costs the board a flash of the
  ROM when that code changes.
- **A1.** Game code in the paged ROM, for good: "tried for one module, measured, then decided" (DECISIONS.md:2274).
  **Decided and built** (a1, 2026-12-08, built/2026-12-08-a1.md): the paged ROM, for good. The world and the UI each
  have a ROM module (dq0wrom, dq0rom), its bank at $A000 for the task's life; a function goes there by
  `#pragma code-name "ROMCODE"`, called by jsr as before (no copy). Code only, never main nor anything the game's
  library calls back (task.js's romChecked fails the build); a ROM of another build is caught by its stamp and said.
  Main RAM free: the world 2,156 -> 5,458, the UI 3,306 -> 7,551, the room RT1's stage 3 asked for (5,478
  and 7,567 since a1b's shorter messages). Its open
  question 1, the board's flashing, **answered by the user** (2026-12-09, DECISIONS.md) **and built** (a1b, the
  report's section 13): the game's ROM modules in a chip of their own, U36 (rom.txt's `game` lines; banks $60-$7F,
  dq0lib 96, dq0wrom 97, dq0rom 98; bin/gamerom.bin). A game change reprograms U36 alone: prom0-2 byte for byte the
  same across a world change and a UI change. A U36 of another build, or none, is said as the game starts
  (dq0romstale, dq0romstaleui, dq0romnone); the hardware test passes with U36 or without it. Left: bin/gamerom.bin
  to be committed with the next refresh of the images; the report's open question 2 (U36's own directory?).
  **Merged** (2026-12-09, ebc84585): the suite 594 of 594 on the merged head, the four books' checks clean.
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
- **OP2. The one-path rewrite's step 2, one long-task slot per actor: done** (one1, one2: built/2026-11-26-one1.md,
  sections 1 to 9 and 10). Each denizen's door work and its spell of digging are its long task in the hub's dtask, begun and
  done by the world at its time (the turns pace's slice no further than the soonest end), broken off by a blow, a
  wound or another deed. The minds no longer post them again or count a battering. The UI's request by the reach's
  steps is kept by the world, which fires its end from the main loop (a step done, a timed work's time up: E_TASK
  TE_ASKED, the UI's IO_ASKED, its words main.c's s_kept_end). The UI's waits are spent by the world. Each actor's slot
  is kept with the game (SAVE_FORMAT 47). Left, for the steps that move their rules: the UI's own timed rules still keep
  the command (main.c's reach 3 and 4: a dive's minute, hmove.c; a prayer, hself.c; a dressing, tend.c, step 10's: the world's since one18b; the dive and the prayer the world's since one20b, reach 3 and 4 gone).
  one3 (section 11) closed what it left: a look an answer owes is made before the character's E_READY (D17's
  dq0torchwords, 96% as built: the look had run in a gap between two lines); a things answer is told by one function,
  the handler's and s_kept_end's; a denizen frees a hand for its light (B5); an actor's gear is never read half made
  (hub.h's AG_KNOWN). The looks after a hide's end (dq0darksearch, dq0it) are right: the view changed, and one1's head
  had cut them to "only what's new" by a stale reach 4. Open from it, the engineer's: (done by one11: a denizen's fire-maker held as it lights, B5) a denizen's fire-maker isn't held
  as it lights (the character's tinderbox takes a hand); dq0gearknown holds AG_KNOWN's contract, not the race itself.
  **Not won back (one3's handover, 11.9):** dq0letwhich "2, menacing" 98% at 91 bytes (its sweep: 2 lags of 8; 91% as
  built at one lag): a denizen's intent in the quiet after a question puts the world's things parts out of its swap area,
  and the answer copies them in again (E3's slow path).
  **Step 3, doors through the deed: done** (one6, built/2026-11-27-one6.md). Every actor's door, shutters and portcullis
  work goes through dq0w.c's s_work, the routing written once (work ()'s d | WK_DEN for body bd); wport.c's den_portal is
  its actor's slot alone (its routing, its saved copy of wk, the pc_task and act.cut juggling and its flat refusal gone).
  A battering is re-entrant for every actor from its slot (wk.n, the mark, the striker's hurt: DT_STOPPED new); given
  way is told at its blow. "unlock" with no key picks with the actor's own lockpicks; none carried, PO_NO_PICKS before
  the referee is asked, the character's too (T1). A refused deed costs nobody time (Ti1). A beast is refused by the act
  table's hands (B8). dq0unlockact; 20 parityknown.txt entries gone.
  **The lids through one lid deed: done** (one7, built/2026-11-28-one7.md). wfight.c's lid_deed is every actor's (its key
  and lockpicks tool_of's, its tests act_test's, its noise and time act_noise's); things.c's s_shut_work keeps the name,
  the reach and the slot; den_pry walks a robbery's compartments both ways (wthings.c's got_at gone: the character
  robbing reaches through locks as a robber does). A lock picked or forced on a robbery's way is the robber's long task
  (its dtask DT_LID, the character's slot LW_LID), the robbery going on at its end. No take reaches through a closed lid
  (the character's rule, every actor's: den_pry's PR_LOOK, the take rule's). dq0robpicktask, dq0pcroblock; 7 parityknown.txt entries
  gone. Left: dq0pardoor's forcing t (the picking's lockpicks got out in a lump after its busy, their 120 tenths owed
  the next command: dq0w.c's s_door_work, worked before rs_for; step 4's, the tool's reach every actor's, B5), and a
  scene of a robber's picking broken off by a blow (no blow at an actor but the character's, which comes round in
  shock: step 8's actor against actor).
  **Step 4, things: the rules done, the handlers not merged** (one8, built/2026-11-28-one8.md). Each things rule is
  written once, by who: the receiver's take rule (wtake.c's takes) every taking's and every handing's, the character's
  gift's too (refused to full hands, the giver's still; food one eaten at once, the rest by the rule); worn places and
  their room every actor's (part worn's worn_at, a denizen's place in its record's size); the act table's hands read
  for every errand (den_means: a beast's mouth carries, it doesn't put, wear, drag or strip); a hold every actor's
  (FE_HOLD); a closed container opened on a take's or put's way and closed after, every actor's (WORLD-MODEL.md's Ac5,
  the user's, 2026-11-28: wfight.c's way_open and way_close; one level so far, a closed one further out refused); a refused
  errand costs nothing. A tool got out is spent with its work, every actor's (dq0pardoor's forcing gone). dq0giveact;
  10 parityknown.txt entries gone, give's three re-stepped to 9 (the gift's sway, the minds' contest). Left: the
  character's handlers (the catalogue code's) and an actor's (wthings.c's) are still two adapters round the shared
  rules (the catalogue's bank is full: the merge moves the character's handlers into parts; dq0w.ovl given a 35th
  bank, its banks 113 the least);
  a drop's time every actor's (no drop row); FE_GIVE's at-the-feet when the character's hands are full; a fumble
  engaged and a reach broken off for an actor (step 8's zones, the slot's).
  **Step 4, things: done** (one9, built/2026-11-29-one9.md). The handlers merged: part handle (things.c) is the one
  handler a verb, by who (put and stow, take out, wear, take off, hold, hand over), the catalogue's o_handle the
  character's adapter (the names, the reach's steps), wthings.c's s_den_things and wfetch.c's den_fetch an actor's (its
  slot, told as it's seen); the catalogue's bank 1,164 bytes freer. Ac5 at every level on the way (wfight.c's way_open,
  way_close, part way: outermost opened first, innermost closed first; a count's take tells its lids as a take of one
  does). A refused handling's way costs nobody time (Ti1). Every handing by the receiver's take rule (FE_GIVE refused to
  the character's full hands, FT_FULL). A taking off: a free hand, else at its feet, every actor's. The drop row, every
  actor's. The character's gift's time the give row's (the minds' wait, its contest step 9's). dq0parthing's drop and
  two-level put cells. Left for later steps: a fumble engaged and an actor's reach broken off (step 8's zones, the
  slot's); a hold, a wear or a put of a thing in a closed container (the character's refused, "The backpack is closed.";
  an actor's FE_HOLD reaches through: Ac5 for every getting out, the next things branch's); the gift's sway the minds'
  (step 9).
  **Step 4: done** (one10, built/2026-11-29-one10.md). Ac5 for every getting out: a thing held, worn or put from a
  closed container got out by its own way, opened and closed again, every actor's (things.c's s_handle; FE_HAND's got
  out first; an actor's weapon taken up), the character refused before, an actor's FE_HOLD through the lid; a count's
  put keeps the refusal (its holder's way kept open). dq0parthing's hold/shut and don/shut cells. dq0pcfelled's "wait 1
  minute, played" (98% at lag 0 as built) traced: a round of the fight in the window, piece for piece dq0fightcmd's
  "wait" (RT1's stage 3), not won back (built/2026-11-29-one10.md, section 1).
  **Step 5, lights: done** (one11, built/2026-11-30-one11.md). One light verb, each rule written once by who: the
  kindle, douse, fill and dip rows every actor's (the literals and dq0w.c's I_LIGHT 3 steps gone; a light lit from a
  flame one kindle's time); a fire-maker's tries till one catches, an actor's its long task (dtask DT_LIGHT); the flame
  (wlink.c's lt_flame) and a try (lt_try) every actor's; the fire-maker got out by the one handler's hold, held as it
  lights, put back (B5); a light in a closed container got out by its way (Ac5); where an actor lights its mind's
  (dq0d.c's lit_want, the senses asked: DS_LIT), the world's unlit_at refusal gone; s_fill's rule every actor's
  (s_den_fill, DT_FILL; no mind fills yet, T5). dq0lightact; dq0parlight's flame, shut and fill cells; parityknown.txt's
  two kindle entries gone. Left (the engineer's): an actor's reach of a sequence (a light and its tinderbox out of the
  same pack: the character's steps keep the pack off the sequence through, an actor's lump pays each); -J's lump makes
  no fire-maker's tries for the character; a timed work's end with steps to come costs the character a tenth (ans_plan).
  **Step 6, the step: done** (one13, built/2026-11-30-one13.md). One step for every actor, each rule written once by who:
  an actor's step and its backing away both wbody.c's den_step (step_ok, step_cost's time, the
  hazards: hz.s's den_hz the cheap test), the character's walk dq0w.c's. Traps: one noticing rule (wtrap.c's step, every
  actor's: the square ahead, as the foot comes down; the step's own time; the noticer learns of it, the character its
  TS_HIDDEN, an actor its faction; one known to it not stepped on; the referee's passing glance and pace for every actor,
  the house's house_notice, the hub's dgo). Rubble a step more and water by each body's own depth (part water's wade_t by
  who: the minds' wait gone; the swim test, the lights out, sinking, drowned; the world's dwater, the minds' out and lo),
  a winged body none (B2). A dash's landing takes the step's hazards (its dart past the character as before). Dark stumbling for every actor without darkvision, hurried in the dark (the book's stumble
  roll, wstep.c's den_trip). dq0stepact (the parity cells: plain, rubble,
  wade, a pit noticed, a swim: all the same). A noise made where an actor stands (I_GOTO to its own square) takes no
  dash's time and is heard on any square. Finished by one13b: a creature's swim given its squares and breath by the
  referee (fight.c's tested: every actor out of its depth had drowned at once); dq0w.ovl a 36th bank (the headroom). A dash's landing judged by
  the world (the one step from the character's square: den_step's ST_DASH). dq0lookfar's menacing look-across pause
  past 90% at some lags (92-93%: a denizen's turn as the line was typed kept the look's intent till the UI had read its
  sound): won back by one14 (built/2026-11-30-one14.md), the world taking a line's intent without waiting for the UI's
  reading of the denizens' news; 85.1% the most at 24 lags in the three layouts (the base's 94%). Left: the step's noise (the flight's three parityknown.txt entries: the character's
  movement the senses' busy noise, an actor's told E_DEN: one hearing rule for movement, S2); sniff and track an intent of
  their own (Ac4, not built: room; their six entries); a flight's walk to its foot a lump (three squares at most, no
  hazards; its landing in water by the water rule: tried, dq0morale's orc came down into water and its scene moved, left); a witness learning of a trap it sees found (S3, 2541: the senses' perception, S1); an actor's uphill tiring and
  swim's work (B7's one clock); an actor drowned told seen (step 7's died: done by one15).
  **Step 7, harm and death once: done** (one15, one15b and one15c, built/2026-11-30-one15.md; one15b's its section 10,
  one15c's 11). Part harm
  (wstep.c) holds the world's harm to a body, every cause's and every actor's: body_harm (who, by), the referee's RS_HARM
  by its sheet; the character told E_HARM and harm_fx, an actor its long task cut, its courage tested, told as a blow
  (E_FIGHT FO_HURT, its cry where heard), prone, dropped, bleeding, senseless, dead. Every harm through it: a trap's
  (workpart.h's harm), a fall (s_fall), the dark's blunder (struck), a burn (firedamp, burning oil: every actor in it now,
  on its step and at the pools' minute), an actor's pit-climb fall, the roof come down (roof_fall (who): P_DODGE_HAZARD by
  its sheet, else a 1d6 strike at its head, every actor's: dq0pardig's roof cells narrowed to the harness's t). A gas
  choked on (knocked (who, t)): senseless its time (the house's 30 s a point), prone, its long task stopped, the
  character's the world's pc_out (the UI numb, the minds' helpless) as a denizen's DO_DOWN (B3, K14). died (who) once:
  den_died every death's (wfight.c's copy gone); an actor drowned told as a death (E_FIGHT FO_DROWNED: "The bandit
  drowns.", the minds' death; its cry cut short where heard). dq0harmact (gas, dart, drowned: every type alike).
  A creature's dart poison (one15b): the dart's poison every body's (B4), an actor's exposure (daff) told the referee
  with the bodies' time as the character's pc_aff is, each actor with a toxin asked for each minute as a bleeder is, its
  about by its doing; the referee's toxin by sheet (TOX, in the sheets' bank: beasts.dat no bigger, an old save's zeros
  none: SAVE_FORMAT not bumped), its course afflict.c's own (aff_den: the creature run in the character's place), its
  symptoms' levels in its fatigue; dead of it told as a death (E_FIGHT FO_POISONED, "The bandit collapses, dead of the
  poison."); the null referee's none. dq0harmtox (every type alike, rigged to its death). The harms still the
  character's alone (a ledge's, the dark's edge, a shaft's, a rope's falls; bad air) are out of every actor's reach:
  its step never rises or falls past STEP_MAX (step_ok, step8), its flights stairs, ladders and ramps alone (an ally put
  beside the character down a shaft or a rope, no climb), its ways and placing out of a chunk's bad air (dq0d.c's
  wet_ok): each its harm through body_harm once a capability puts an actor there (one-path.md 1.3). Left: a gas's
  knockout not the referee's (a blow at a gassed body is defended: the referee's own senseless is its blows' and falls';
  RS_ASLEEP for any senseless, step 8's); an actor treading water never tested (its swim tested only as it steps: B7's
  one clock, the water's minute). Done by one15c: dq0pcfelled's played "wait 1 minute" under 90% at one14's 24 lags in
  the three layouts (86% at most: RT1); a bleeder's death in the world's own asks of the bodies' time
  (the air's, the drowning's) told as every death is (bled (): den_died; dq0harmtox's bleeder); dq0askheld at 91 bytes
  (its scene's poke of the event ring raced the UI; a scene's SO_EVENT now, posted by the world's hub_event).
  **Step 8, fighting between any pair: done** (one16, one16b, one16c and one16d, built/2026-12-01-one16.md; one16b's its section 11, one16c's 12, one16d's 13). strike (att,
  def) written once (wfight.c's s_strike, part fight_blows; its telling and the entries part blow_go's): each side read by
  side_of, its outcome put by side_fx, the character, body bd or another actor alike, no HUB->pc_pos; a denizen's blow at
  any foe beside it. Both referees open to actor against actor (fight.c's on_side: each creature's sheet in cr in turn,
  its courage, fatigue and bleeding its own, the attacker's AW_*; dq0null the same); one helpless rule (senseless by any
  cause, the world's RS_DOWN_D a gas's too, or in shock: struck by a killer or the character alone, finished where it
  lies). One defence rule for every body (a creature's stance its nature's, each defence once a round to one foe, the
  character's rule). A target field for the minds (dq0d.c's part foes, md.target): one struck turns on its striker; an
  ally takes the character's foe; a rival faction's actor engaged by morale (its heart for it, its courage as it first
  faces it), else kept off; one hostile to the character and sensing it set on the character first. Said's FIGHT rows one
  for any pair; an actor fighting another seen "fighting.". dq0blowact (0 divergences), dq0factionfight. The step 8 items:
  a robber's picking broken off by a blow at it (any blow's t_cut: built, no scene yet); a gas's knockout the referee's
  (RS_DOWN_D: built); a fumble engaged and an actor's reach broken off (zones: stage b's).
  Stage (b), one16b's: zones by mover (wbody.c's zones, zone.s: every actor's step against its enemies, the character
  if it's hostile or unfriendly to it, the minds' foe its target or a rival met; the engage initiative test any pair's,
  s_engaged and den_first, part zones); one disengaging rule (an actor's step out of an enemy's zone its disengage's
  square, at its walk, told seen: "The bandit backs away from you.", DE_BACKS); grapple for any pair (a hold per holder,
  gh[]: any body holds and is held, the held one's acts its tries to break free, the character's too); a creature's
  choice to grapple by the user's rule (dq0d.c's aim_of: crushers and folk fighting unarmed, GM_SEIZE: a hold, a pin, a
  choke); the close-in between two actors told (DE_FIGHTS); a fight heard but not seen by the user's rule (once a bout,
  by the hearing rule). A fumble engaged, every actor's (an engaged actor's draw or take-up a grope, before the referee's
  asked). dq0zones. one16c's (section 12): a robber's takings it has no room for hung in its belt (dq0denkey's key in
  nothing); a rouse back in part den_bodies (dq0mine's game past its cycles: part zones copied in for every rouse);
  dq0Timer's Enter in the tail of news (dq0fightcmd at 37 bytes); one16b's test changes reviewed, all corrections; a
  miner with its pick strikes, not seizes. one16d's (section 13): an actor's own bleeding, toxin or binding no blow at
  the character (told's t_cut and fighting on a blow's alone; an unseen one's told nothing, S1); the harn referee's
  toxin course from its taking (afflict.c: the minutes passed first, then what it's exposed to now); the character's
  blow struck and told by main's pc_blow, part fight_blows then part blow_go, neither the other's (two part copies, not
  three: dq0fightcmd's 92%); dq0pickstruck (a picking broken off by a blow, a robber's and the character's alike: the
  parity cell as a plain test, the runner placing no blow inside a long task).
  lock3's (built/2026-12-02-lock3.md), the two turns-pace races step 8 left, both ended: dq0zones' third game (a fight
  over by the hold's rule, broken free, in the turn a hostile seized the character again: fought on at once at the turns
  pace, its E_READY after it, not begun idle under the prompt; a fight a command took over, act.fight 2, as before, its
  held line taken at its E_READY: dq0engage, dq0antidote, dq0locktask); dq0highkinds' murmur (not the hearing's weighing:
  a test's scene posted at the UI's words, dq0SceneNow, landing inside the minds' turn and breaking it off undecided at
  one lag, not at another; at the turns pace a scene no line waits for is now put in between the denizens' turns,
  jobs.s's sc_due and dq0d.c's held). The three layouts' turns-pace games equal at lag 0 and at a second lag each,
  dq0stopsweep apart.
  Left: the UI's hearing weighs a denizen's sound by the hub's pc_mask as it reads it (caps.c's o_den_heard), the
  senses' write, which a door or a light changed in the same turn (E_LIGHT, sgen) could move between the sound's
  posting and its weighing: found by reading, seen in no run; E_DEN has no byte free to carry the mask as of the event
  (the engineer's, Ti4); an actor's reach broken off part way
  by a blow (an actor's handling one lump of time, not a long task: the slot's); a beast robber's second thing on it in
  nothing (invknown.txt's loose: no belt); the turns pace's order of the world's own turn and a UI intent that comes
  while the UI is behind on events (dq0stopwords' stop at 73cf5eaa, gone since: the phase); "bent on taking one alive"
  none (no mind takes captives); an engaged actor's half-move more its mind's next steps, not the disengage's own; the
  engage test between two actors only as one steps (not as one stands up beside another); both knocked senseless in one
  blow (the referee's one w2).
  **Step 9, robbery, filch, throw, shoot, the gift: done** (one17, one17b, one17c: built/2026-12-02-one17.md). One
  throw: a throw at a square every actor's (things.c's s_throw_at: the mark the request's or the intent's, I_ROB:throw;
  its line walked and a hard throw for every thrower; the throw row's time), and a throw or a shot at an actor by any
  actor at any actor (wshoot.c's den_shot (def, hard); the missile's blow struck by its shooter; MS_UNAWARE by the
  defender's side; the minds' shot at an actor target, part foes). A thing thrown at a square strikes a body it passes
  a fifth of the time, as a stray (the user's, 2026-12-02: WORLD-MODEL.md's Ac7; s_throw_at's fly, the world's WD_LINE
  dice, wshoot.c's struck). Every robbery and filch judged by the world, the character's too (wfight.c's s_den_rob:
  the character's "rob the bandit" its intent, I_ROB FE_ROB, hdens.c's rob_go; its takings by its carry, told E_TASK
  TE_FETCHED; caught by an actor victim, any robber's, told as a blow, FO_CAUGHT, the victim's mind taking it to heart in
  the minds' fought: its attitude by its nature, shown seen, "The bandit seems unfriendly now."). The minds' robbed and
  caught, SW_ROB, SW_FILCH, FE_ROBBED, s_den_robbed, WB_CAUGHT gone. dq0throwact, dq0robact; parityknown.txt's rob beast
  and filch beast gone. **The gift** (one17c, the report's sections 18-23): every giver's gift judged by one rule in the
  world (wfetch.c's s_den_gift: the character's "give the dagger to the bandit" its intent, I_ROB FE_GIVE, hdens.c's
  gift_go; the giver's Persuasion, Animalcraft to a beast, at the receiver's welcome, its mind's numbers in the hub's
  gwel; handed by the receiver's take rule), the receiver's mind taking it to heart on the world's event (FO_GIFT, the
  minds' fought: fed, its attitude by the grade, its faction's regard, shown seen); SW_GIVE and the minds' judging gone;
  parityknown.txt's give folk, beast and ally gone. Left: the market (SW_BUY and its kin) a sway still, words not a deed;
  an actor keeps no attitude to another yet (a gift between two actors at an indifferent one's steps, nothing
  moved): the user's rule of 2026-12-03 (WORLD-MODEL.md Ac4, DECISIONS.md line 2610), its faction's, moved by deeds, to build. A shot at a square: no command makes
  one yet (shoot names a body); the rule (Ac7) covers it when one does.
  **Step 10, eat, drink and tend: done** (one18, one18b, one18c: built/2026-12-03-one18.md, one18b's its sections 9-14, one18c's 15). Eating and drinking one verb each,
  every eater's (wfeed.c's s_feed_act, part feed: the character's "eat" and "drink" its intent, I_ROB FE_EAT and FE_DRINK,
  feed.c's words, its mind's choice and its reach's steps alone; an actor's its mind's). A meal a third of a ration (a
  ration used up as it's begun, its meals the eater's, the referee's: uirec.dmeal by who, the character's [0]), a
  pint a pint, the eat and drink rows' times (the literal 3000s gone); food the eater carries, or folk's at their lair's
  larder (their home room's stores: the larder used up, T3, a closed sack opened and closed, Ac5); water where it stands,
  at a well, from a vessel it carries (a hand's: a beast's mouth none, B8), still water foul (an actor's exposure, daff).
  The minds' counters fed by the act alone (E_FIGHT FO_FED, a meal eight hours, a pint six): folk eat and drink at their
  day's meals and drink standing in water, none fed with no act. Told one wording, every eater's (WB_EATS, WB_DRINKS).
  **Tend** (one18b): a wound bound by one rule, every tender's (waid.c's s_tend_act, part aid: I_ROB FE_TEND; no hands
  for it, the patient not beside it, or one that won't let it near (its mind's) refused; the referee's RS_TREAT for any
  tender, in shock refused; its long task the world's, the character's act.work LW_TEND, an actor's dtask DT_TEND; at its
  end the roll, a bandage the tender's used up, a bleeder's tourniquet tried again its plan's minute). The character's
  "tend my wounds" its plan asked (IO_TREAT) then its intent; tend.c its words and its patient's name; main.c's reach 3 and
  4 for a dressing gone. heal.c's binds () gone: a bleeder's mind told each minute (FO_BLEEDS), folk binding their own
  (dq0d.c's s_gift). dq0feedact (eat, drink, tend: 0 divergences). The D17 miss after step 10a (dq0answer's "go to the far
  side", 91.9% at 91 bytes, lag 41,000) won back: the senses keep a look one way's memory as its command's told (dq0p.c),
  73.8%. one18c (the report's section 15): dq0pcfelled's played "wait 1 minute" at 91 bytes, lag 31,000, 98.6% (not a known
  exception: one15c had won that class back) won back: the felling round at the line's Enter with the blow's tail (part limbs's
  and wdice's copies) beside the UI's words; told_wait now asked as the blow's words are posted, before its tail (wfight.c's
  hit_told): the 8-lag sweeps 87% at most in the three layouts; a per-line delay scan's worst phase 733,038 -> 664,511 (92%,
  the round itself: stage 3's class, left). dq0p's headroom line at 91 bytes (2,039) won back: way_more to part way_record
  (2,263 at 91 bytes). **The user's rules of 2026-12-03 and 2026-12-04 built** (one19, one19b: built/2026-12-03-one19.md):
  every body's hunger and thirst the ruleset's, the minds reading it (B9; SAVE_FORMAT 48: beasts.dat's bodies 16 bytes, an
  actor's rations begun kept); hungry folk (Ac4: three sittings a day, a watch-keeper's too, a meal a sitting, the larder
  first, then what they carry, then out for food past a sitting missed); whom a mind tends (Ac4: a fellow's bleeding, an ally
  the character's, beasts none); a beast's prey by its kind (kinds.txt's prey: sizes and folk), its kill a carcass of so many
  meals by its size, eaten where it lies, rotten in three days and a day more a stratum deeper, rotten meat its eater's
  spoiled food (AK_FOOD), folk's minds eating none. Left: buying food (the market a sway still); folk eating a kill's meat
  (butchered, cooked: not built); an actor's binding of another, or of the character, told nothing yet (its own is: a
  wording row wanted); a bat's food (insects, no body in the world: its prey none, so it starves if kept an actor for days);
  the minds' requests' unset a and b in their dice keys (RS_NEW_ACTOR's a, b; s_stalks's RS_TEST b: the base's own, one19b's
  section 10: their own change, moving every creature-meeting test's dice); the remedy's 50 (feed.c's, the referee's
  RT_TAKEN); a dive's and a prayer's reach 3 and 4 (hmove.c, hself.c: step 11's); an actor's tend's plan kept with a save
  (uirec.tplan, not saved: a tend ended as the plan's gone). one19c (the report's section 18): the sweeps' two lines of
  its brief won back (a climb's first words at the turns pace too, a fight begun's strike reckoned in main, the chooser's
  loops), a turns-pace race fixed (a blaze told before the burns it brings), every changed sentence traced to its rule.
  one19d (the report's section 19): the class one18c and one19c left closed at its root: a creature's blow at the
  character told begun as the referee works it (dq0harn marks it sure to strike, O_BEGUN, and works the rest after; the
  UI says "The giant rat" then, its E_FIGHT the rest: blows.c's fight_begin, the character's own blow's way), so a line
  held behind that round no longer waits on the referee's whole round; dq0stopwords' turns-pace race fixed (turn_held reads
  the time before the news: a key come while the world waited on the CPU between its two looks went unseen). Left: the
  character's own blow begun and then held by the referee (0xFF: in shock) leaves its first words standing till the next
  blow's, which end them with "." (lock2's F1, the base's; never met by the suite): the same mark for its blow, the
  engineer's.
  **Step 11, retire the leftovers: stages (a) and (e) done** (one20, one20b, built/2026-12-04-one20.md, sections 1-3
  and 6). (a): I_ROB's errands (its a, FE_*, twenty) each an intent kind of its own, the character's and every actor's
  the same code (I_FETCH, I_GIVE, I_RECEIVE, I_DROP, I_PASS, I_THROW, I_EMPTY, I_PLACE, I_STOW, I_PUT, I_DON, I_DOFF,
  I_DRAG, I_HAND, I_STASH, I_HOLD, I_EAT, I_DRINK, I_TEND; I_ROB a robbery alone); the FE enum gone; a kind past 31 kept
  off the long shift's mod-32 count (IS_MOVE). The I_DEN head kept (a mind's state set with its deed, in the world's
  order: the report's 1.2). (e): a dive's minute and a prayer's hour ended by the world (I_WAIT's WA_DIVE, WA_PRAY;
  work_done's LW_DIVE, LW_PRAY: the strike out for the surface told by E_BEAT WB_SURFACE, the prayer's Ritual test in
  the character's slot as the UI asked it, told by E_TASK TE_PRAYED): main.c's reach 3 and 4 have no user left; the
  same words and dice (dq0pray, dq0tread). dq0pardig's dig and roof t (folk, ally) gone from parityknown.txt: the
  harness's measure (a cut spell's time its planned end's). Validated in the three layouts at each stage (585/585,
  sentdiff's changed sentences a real pace's minds' timing alone, the turns-pace games equal). The "d" lines' first
  letters over the base's worst by phase there (dq0pcfelled 89% at 91 bytes, lag 0; dq0fightcmd 82%: the map maker's
  look-ahead in the line's window, RT1 stage 3's class) **won back by one20e** (RT1 stage 3's maker part, brought
  forward: the report's section 10, below). **Stage (c) done, and (d)'s first family** (one20f, the report's section
  11): an actor's act the character's is told by an event of the one set is told by that event, its den form
  (E_PORTAL:den, E_TASK:den TE_BEGUN, E_DIG:den: the character's own outcome numbering in E_DEN's witness frame), the
  27 DE_* codes that duplicated them gone (DE_DIG ... DE_DIGFOUND but the kept), the UI's, the minds' and the sound
  task's readers with them, the same words and sounds; E_DEN keeps the sounds and the acts the character's same act has
  no event for (a build, a lid's key and forcing, a search begun, a blow at a door, a drag, a close-in, an aim, a
  disengage, an attack begun, an attitude: they move when their telling does, one-path.md 3.5); one0's unused E_DEED
  gone. (d)'s place: pc_x, pc_y, pc_stratum, pc_face, pc_ready, pc_pos and gait were actor 0's fields under old names:
  every use reads the body's own (HUB->pc.x ...), the aliases gone, the images the same but the layouts' hash. Both
  validated in the three layouts (585/585; the turns-pace games equal; sentdiff's three past the noise the real paces'
  minds' timing; nothing past 90%). **Step 11 merged** into reborn-commands (2026-12-07), the rewrite's plan finished
  but for (b)'s rest (below) and the body's state, its own step now (the user's, 2026-12-07: step 12, below).
  **Stage (b) done** (one20c, one20d: the report's sections 8 and 9, merged from one20c-b): every things request that
  changes the world is a deed of the character's, an intent on its ring (who WHO_DEED, its kind main.c's deed_of: the
  minds' I_FETCH, I_DROP, I_HOLD ... I_PLACE, I_THROW, I_DRAG, I_LIGHT where a mind posts one; I_TAKEOUT, I_WASH, I_RIP,
  I_SWAP, I_HIDE, I_SHUT, I_USE, I_SEARCH, I_SEEK, I_BUILD, I_PUZZLE, I_LOOKIN the character's, appended; a kept
  request's end the deed it ends), kept by the world's take and served and answered where the request was (the pass's
  end, a turn's wait, the lockstep's: jobs.s's ireq_due; the reply's state); a dig's tool worn by the world at the
  character's spell, as an actor's (P2). Reads stay requests (the report's 9.4). Validated in the three layouts (585/585,
  the turns-pace games equal, sentdiff's three past the noise a real pace's minds' timing); dq0letwhich's "take the
  torch" 648,013 at one lag, 13 cycles past 90%, the map maker's look-ahead alone (9.6; won back by one20e: 85% at
  most). **(b)'s rest** (9.5): the
  IO_* names (the handler keyed on the intent kinds: a renumbering of the reads), an actor's I_KIT KT_DIG and KT_BUILD
  (the main RAM's kit_run gate), the UI's rules after a deed (the remedy's RT_TAKEN and 50-tenth wait, the taste's Lore
  test and flux).
  **Step 12, the body's state every body's** (the user's, 2026-12-07; step 11's (d) rest, built/2026-12-04-one20.md
  11.8): the body's state the character's alone today made struct actor's, every actor's by the one code (P2), a
  family a stage: the water's (pc_wet, pc_under, pc_air, pc_breath, pc_swim), hiding (pc_hid), knocked out (pc_out),
  the fight's (pc_strike, pc_shand, pc_aim, pc_stance, pc_grip, pc_foe), the afflictions' (pc_aff, pc_dose), hunger's
  copy (pc_hunger, pc_thirst, pc_meals, pc_want), its light (pc_light, pc_lamp, pc_fuel, pc_left, pc_flm). Each a hub
  layout and save change (SAVE_FORMAT), uirec.tplan saved with the first; play may change by P2 (an actor short of air
  swimming), each change by the rule. What stays the character's alone: the report's 11.8. **Three families done**
  (one21, built/2026-12-07-one21.md): hiding (pc_hid gone: the character's hiding its body's state's ST_HID, every
  body's; the senses' target, a blow's sides and a search for one hiding one code for every body; SAVE_FORMAT 49, an
  actor's wound being bound kept with its long task, uirec.tplan in struct dkeep, dq0tendkept), the afflictions (pc_aff,
  pc_dose gone: the world's daff by who, 0 the character's; SAVE_FORMAT 50), knocked out (pc_out gone: the character
  senseless its body's doing DO_DOWN, as an actor; SAVE_FORMAT 51). **Two more** (one21b, the report's section 8): its
  light (pc_light gone: the hub's alight by who, the character's entry its reach; the senses' lit square and a target's
  light one code for every body; SAVE_FORMAT 52) and the water's (pc_wet, pc_swim, pc_under, pc_breath, pc_swat gone:
  the world bank's dwater by who, the character's entry 0, wade_t one way for every body, the character's body's
  BM_WET; SAVE_FORMAT 53). The two questions answered (the user's, 2026-12-07: Ac4's "Short of air", "Stance and
  aim"). **Left** (the report's 8.6), each a stage: the air and the water's two rules for the minds (pc_air, pc_flm
  every body's, an actor in bad air exposed by the referees' RS_TIME, leaving it by its nature; surfacing at half its
  breath, a swimming kind apart), the fight's (the choices in the intent; folk choosing stance and aim by their skill),
  hunger's copy (the referees' own, RS_TIME's WANT_X: the largest). Bank 0: struct hub 6,134 + HUB_FREE 2,048, 10
  bytes to spare; the world bank's struct wrec 8,179 of 8,192. **8.7 settled** (one21c, the report's 9.1-9.2):
  dq0d's s_door_way read a door's bar (a chunk's struct portal) after taken (), which leaves the hub's header in the
  window, so the base's games turned on stock's byte; fixed (4db011e1), and its class's other site found by a
  pointer check over the JS core (dq0p's dens_seen, an actor's mood read with a chunk's bank there): dq0noise's and
  dq0trapheart's portcullis now let fall by the rule in every layout, the base with the fix the same. The guards can't
  see the class cheaply (a pointer's bank is its provenance's). **The air done** (one21d, the report's section 10,
  73bd7c6c): pc_air gone, every body's air its water's record's (the world bank's dwater by who) and its body's
  BM_AIR; RS_TIME's airs each actor's, rf/air.c's air_toll one rule for every body in both referees (a creature's in its
  body, beasts.dat); the minds' two rules (part foes's air_out: out of bad air first; half its breath held under
  water, I_TREAD, the character's tread, a swimming kind apart); SAVE_FORMAT 54; dq0null's tiring in a bank of its own;
  a write of stage e's with a chunk's bank in the window fixed (wade_t's move). **The fight's done** (one21e, the
  report's section 11, 4aa5a920): pc_foe, pc_aim, pc_stance, pc_strike, pc_shand and pc_grip gone; each side's choices
  told with its blow (RS_ATTACK's strike, hand, dstrike, dhand, stance, first: an actor's SK_BEST, 0, D_AUTO, the
  character's its intent's, the world's ffoe ... fstance), both referees reading the request; pc_grip was never read
  (gh by who every body's hold); folk's stance by their skill then the character's rule (Ac4), a beast's its nature's,
  the aim as the character may (the middle or a hold); SAVE_FORMAT 55; no game in the suite changed. Left of it: a
  rules-harness test of a creature's defence (the report's 11.6). **The dead and bad air** (one21e, the report's
  section 12, a133d811): 10.8's two questions answered
  (the user's Ac4, 2026-12-08) and built. The dead don't breathe: the world's breathes () (neither folk nor a beast,
  by the minds' did and folk) keeps them unmarked in bad air and untold to the referee, and holds no breath as they
  sink; part foes's air_out leaves them be. A beast leaves bad air fleeing (DO_FLEE: hurried, a jog), folk walking.
  SAVE_FORMAT 55 still; no game in the suite changed but dq0airact's new scene. **Hunger's copy done** (one21f, the
  report's section 13, 7d7df521): pc_hunger, pc_thirst, pc_want and pc_meals gone, and world.dat's want. The
  character's want is its referee's own (rf/want.c's want_pc), kept with its file (dq0harn's body line, the null's
  want line), its levels as told and its fatigue from want with it, so a game carried on no longer tells them again
  (Ti3: the base's fault). RS_TIME's and RS_LOAD_PC's replies tell it (RS_LOAD_PC's a: a game carried on; a dungeon
  begun none), the asker putting it in the UI bank (pcwant, dmeal[0]: dmeal by who) where the UI and the world read
  it. Its minutes stay minutes (its words' hours, its readers'), an actor's the clock's units. SAVE_FORMAT 56.
  **Step 12 done** (the report's section 14): 21 fields gone from struct hub (6,144 -> 6,121: bank 0 23 bytes to
  spare under HUB_FREE); what stays the character's is the telling's: its light's words (pc_lamp, pc_fuel, pc_left),
  its flame's news (pc_flm), its want's levels as told. Left: a rules-harness test of a creature's defence.
  **Step 12 merged** (2026-12-08, 48d3a4f2); its test of a creature's defence added after (t_rules's "A creature's
  defence": a bandit with a shield, its block spent, met by a rat's bite the same round: folk dodge, the same sheet
  told as no folk counterstrikes; dq0rules fails without fight.c's folk rule).
- **H1. The hands invariant in a fight: closed** (one12, built/2026-11-30-one12.md). One rule for every getting into an
  actor's hand (B5, P2), in wthings.c: den_grip (part den_acts: the hands a thing wants free, a two-handed thing
  both) and den_free (part den_free: a hand freed by kind, what's in that hand put home, else slung; a lit light and a
  drawn weapon or shield in a fight kept; refused at no time, its plan first). The take rule's carry and the receiver's, part handle's hold,
  doff and handing, the giver's getting a spare out, den_draws (weapon, shield, launcher), den_took and den_reach (the
  referee asked RS_REARM only with a hand to be had), wtake.c's got and the lights pass there; den_hands is gone. PN_ARMS
  a weapon to strike with (no shield, no bow); a handing tells the receiver's things (its agear: dq0denerrands' twice-told
  handing was a fellow armed still seen unarmed). dq0shield back at -R 0, its own check the hands at every line (fails at
  f5ee2e98, line 22); dq0wornden stays -R 1 (at -R 0 the bandit fells the character before the examine, at the base too).
  Left (the things' step): the character's TWO counts a thing of 20 bulk or more two-handed (a spear, a bastard sword), an
  actor's the catalogue's K_TWO alone: an asymmetry, left as it would change every spear-and-shield denizen's fight.
- **Ti4: closed** (one1): at the turns pace a turn of the character's long task is held while something told is
  quiet less than a quarter second or a line's keys come (dq0w.c's turn_held), so a line typed during a long task is
  taken at the turn after what it was typed at, whatever the CPU's timing. dq0locktask holds it (dq0antidote's game,
  the line typed 0, 120,000 and 360,000 cycles after the words: the same game; it fails at def56099). one21f: held
  too while a line's entered and the UI hasn't taken it up (ui_keys 2; 4 held for the character): a quiet more
  after the Enter raced the UI's taking it, 150,000 to 400,000 cycles, by the ticks' phase (dq0locktask's second
  game at 91 bytes stopped before the blow the others struck first); its games strike first in every layout now,
  as at the base, by the rule (the report's 13.3).
- **F3. Carriers for takings and stock** (T5: a creature carries what its life needs). Sellers and robbers get a sack
  or a pack in their outfits, so what they take or are given goes in it, not "hung at the belt"; then invknown.txt's
  loose entry goes. Watch dq0trade, dq0farthing and dq0hoard.
- **F4. The rouse keyed and riggable** (fix3's item 11): the character's shock rolls on coming round are rolled under
  the next request's key. Its cheap fix is in turns_run. one1's turn hold moved that request (RS_ROUSE first, not
  RS_EXERT), so six games changed their rolls (dq0hoard, dq0hungry, dq0spiderbite, dq0throws, dq0venom, dq0sniffact:
  one2's section 10.1).
- **E1, E2.** HyBASIC's banner (a version, or the free memory?), and docs/01-overview.md's examples (BASIC's shows its
  banner, hylang's leaves its own out). These are the languages' and the emulator's tools, not the game's. Source:
  built/2026-11-21-emu1.md, open questions 1 and 2.
- **OP3. Digging and building in the rewrite's order** (par2, built/2026-11-26-par2.md). one-path.md 4.2 names no step
  for dig, dug, digbegin, roof, digfound, hang or wallup; parityknown.txt lists their divergences under step 11 for now.
  A spell of digging is on the slot now (one2: DT_DIG, its end the world's; dq0pardig one post a spell, its cells
  and their divergences as they were). Building (KT_BUILD, wbuild.c's) is not moved: as it was.
  par2 suggests routing them through the doors' deed (step 3). one6 (its report's section 7): the deed fits them as a
  shape (one core by who, an adapter per actor's slot, spend (who, t), the hands by the act row), not as s_work's
  dispatch, which routes portals alone: dig_spell is the dig's core already, its begin and way through to be told by
  act_noise (who, ...) for every actor; wbuild.c's tail a spend and the one refusal rule. The tool got out first (the
  character's, rs_for) is the hands' rule, step 4's. one7 built the lids, not the dig deed (its context: left for
  step 4 with the tools' reach, as one6's section 7 plans it). one8 built the tools' reach for the doors (a tool got
  out spent with its work, every actor's) and the act table's hands for every errand (den_means, ready for B8's claws),
  not the dig deed (its context and the banks' room: built/2026-11-28-one8.md, section 9); OP3's entries stay. one9
  merged the things' handlers and did not reach the dig deed either (its context: built/2026-11-29-one9.md, section 9); its
  plan stands as one8's section 9 has it, and OP3's entries stay. The roof's falling rock tests and hurts every actor
  now (one15's roof_fall). Blows and faction fights need step 8: the referees open to actor against actor, strike(att, def),
  and a target field in the minds (par2's report section 5). B8 (2026-11-27) settles the claws entries in
  parityknown.txt: a burrower's claws stand in for the dig row's hands and tool, and the act table's hands column, once
  read (steps 3 and 4), reads a kind's own means too.
  **The dig deed's rules and building's: done** (one10, built/2026-11-29-one10.md, section 3). A dig begun heard (the
  digbegin row) for every actor, a spell's end told by one rule (work.h's DIG_ROW: digfound, dug, roof, dig), an actor's
  tools wherever it carries them and the one it digs with got out first (its reach), no time more for a find or the way
  through, a refusal no time (Ti1), the hands the act row's, a burrower's claws standing in (B8); building's time
  spend (who, t), its refusal no time, its hands the act row's (a beast refused). 6 parityknown.txt entries gone;
  dig's and roof's narrowed to the harness's t (roof's test gone too: one15's). Left: the one begin-spend-end function
  (the slots' begin, in_place against dtask, behind one call); a parity cell for a body's own means (the four beast
  entries: a pick set against claws); dq0pardig's dig and roof t (an actor's later spells ended at once by the test).
  one20b (step 11's stage (e), its report's 6.2): dq0pardig's dig and roof t entries (folk, ally) gone: a cut spell's
  time is its planned end's, read before the harness cuts it (the cells 18,120 tenths, the character's). Left: the
  beast's four (a pick set against claws, data: no cell of the same means). An actor's dig and build are still I_KIT's KT_DIG and KT_BUILD (part kit_run's way),
  the character's I_DIG and its deed I_BUILD (one20d's: stage (b)), its dig's tool worn by the world at its spell as an
  actor's is: one code (dig_spell, wbuild.c) by two records. one20f (step 11's (c)): an actor's dig told by E_DIG's den
  form, the character's D_* (begun, a spell by its grade, the roof, through, a door found), as the character's is told;
  its building still E_DEN's (DE_HANGS, DE_WALLS: the character's build told by its things' words).
- **RT1. The real paces' first letters bounded by design** (the user's, 2026-11-27; built/2026-11-26-one1.md 13.6),
  before the rewrite's step 3: keys wake the UI (base/'s console), background work in slices a key breaks off, the
  answer's parts their own swap area, news told in a real quiet. Stages 1, 2 and 4 are built (rt1, rt2,
  built/2026-11-27-rt1.md). Stage 3's maker part was brought forward (the user's, 2026-12-06) and built by one20e
  (built/2026-12-04-one20.md section 10: each slice of the maker's look-ahead ends with a look at the keys, bank.s's
  ahead_key; its slices 14,000 cycles at most). **The rest of stage 3 is built** (rt3, 2026-12-10,
  built/2026-12-09-rt3.md), on A1's room: (a) the answer's hot parts' code in the paged ROM (dq0wrom: serve, answer,
  step_to, rest_go, lockstep, intent_few, legs; dq0rom: commands, look_way, missiles, news, game_args's s_place_go) or
  the main RAM (ways, take_which, s_pace_cmd), no second swap area: the four sweep tests' part copies in a line's
  window 708 -> 156; (b) the world's den, burn and trace jobs' first part copies in slices a line's Enter breaks off
  (jobs.s's sw_pre), a held time-believed pass at the next free pass, the den job's intents not called while held,
  and at the turns pace the UI alone in the foreground while the world waits on the player (dq0fightcmd's first "d"
  493,172 -> 452,079); the minds' slices (rt1), the sound's steps and the maker's (one20e) left as they were, the
  lockstep's copy back gone with (a); (c) the bound, from the design: a line's window W <= E + 9/8 x (F + J), E a tick
  (17,900), F the answer's own foreground work, J one job piece (100,000 at most: a den job's copies), the
  background a ninth while the foreground can run, so about 130,000 + 9/8 x F; D17 by design for an answer under
  524,000 cycles of its own work; for the four sweep tests' answers 758,038 at most (105%: the whetstone with a
  whole job piece); every one of 1,199 windows within it but a test's scene's (102.2%: the harness's scene waits on
  the minds and the maker). The 8-lag sweeps: nothing past 90% in the three layouts (87% at most, the base's 88%),
  past 85% 3 (the base's 9), the means down; two worsts over the base's, each at one lag of eight at layout 0:
  dq0answer's "put the whetstone in the sack" 618,971 (G17's; its own work the base's) and dq0fightcmd's "wait"
  573,691 (a rat's blow in its window: the referee's round, parts work_done and fight_blows copied). **Left of RT1**:
  part ui_requests in dq0wrom (it broke seven tests' choosers there: the report's open question 1, the engineer's);
  the parts with no room (the UI's where and tend, the world's intent_more and across: dq0rom 332 bytes left, dq0wrom
  1,425, the main RAMs 528 and 395 over their floors): no second game ROM module now (the user's, 2026-12-10,
  DECISIONS.md), looked at again if a sweep nears 90%; strike_of with in_hand and held_kinds to dq0wrom (a few
  hundred bytes: the blow's work_done copy); the take walked on after a denizen's stop, told twice: **built** by the
  user's rules (2026-12-10 and 2026-12-11, DECISIONS.md) in bw (built/2026-12-10-bw.md; its follow-ups W10); the
  maker's grower passes, 150,000 to 180,000 cycles between their looks (open
  question 3, the engineer's). **Merged** (2026-12-10, 384b9fe6): the suite 594 of 594 on the merged head (one
  trend noted: dq0answer's turns "inventory" first letter 218,220, 5.8% over its 206,189), the four books' checks
  clean (the card's free space, 20 KB more), the game chip's image alone changed.
  dq0fightcmd's "wait" (103% at 80f2939a, the suite's lag) is won back without it (one14, built/2026-11-30-one14.md:
  the UI rung as the world asks the referee with a command in hand; the maker rung once by the events, and by a test's
  scene only while its part's to do): its round's world parts (some 110,000 cycles of copies) are what stage 3 would
  take off it still; its "wait" lines 73% the most at the eight lags in the three layouts after one14. Left at its sweeps (stage 3's class, not the suite's
  lag): dq0answer's "sit" 101% at one lag at 91 bytes and "put the whetstone in the sack" 90.2% at one lag as built (the
  UI's own parse and part copies, the Enter come as it told what came before), and a denizen's trap worked across a line's
  window ("sit" 144% at one lag at 37 bytes before one14's last commit: 250,000 cycles of the world's part copies;
  built/2026-11-30-one14.md, sections 3 and 8). dq0pcfelled's "wait 1 minute, played" (the known exception, 92% as
  built at the suite's lag): its rolled shock rolls taken out (one15b: a test's dice hook keeps the referee's leap over
  rolls sure to fail; one15's 149% at 91 bytes gone), typed after the game's end began at the suite's lag in every
  layout now; at the sweeps the felling round begun before the Enter, the line held behind it all, 102% to 110% at three
  typings of 451 (one15b's). The base 87f793b7 swept at one14's 24 lags has the class too (113% as built at lag 3,000,
  106% at 37 bytes at lag 5,000: the round; 170% at lag 28,000 the rolled shock rolls one15b took off). Won back by
  one15c without stage 3 (built/2026-11-30-one15.md 11.2): the referee in the foreground for any blow at the character
  with a line in hand, the UI's long nap meanwhile, the world asleep while the UI tells such a blow (its part copies
  after the UI's words), dice_pass in part names, the traces' store giving way to a command as it looks at the nine
  chunks (dq0answer's "sit" 102% at one lag as built after the first four: the same class). Under 90% at all 24 lags in
  the three layouts (dq0pcfelled's worst 83%, 85%, 86%; dq0answer's and dq0fightcmd's 8-lag sweeps 87% and 80% at most).
  **This class closed** (dq0pcfelled's: a creature's round at the character in a line's window): the felling blow's
  tail after the UI's words (one18c's told_wait at its words, built/2026-12-03-one18.md 15), and the round itself told
  begun as the referee works it (one19d, built/2026-12-03-one19.md 19: the referee's O_BEGUN mark, the UI's "The giant
  rat" at it): the per-line delay scans and the sweeps under 90% (dq0pcfelled's played "wait 1 minute" 722,074 at
  ee75f489, 37 bytes, past D17; at most 533,482, 74%, in one19d's delay scan of it at the head). rt2's open questions (its 11.11) are the
  engineer's. fix5 (built/2026-11-27-fix5.md) fixed dq0stopwords' turns-pace race and dq0trade's lost name. Open from
  it: the world's turn loop copied part lockstep back after every denizen's turn (1.65M of a 66M-cycle rest): gone
  with rt3 (part lockstep's code in dq0wrom). dq0askheld's "Your is burning low." was its scene's poke, its light's
  kind 0: fixed by one7.

## On hold: the between-dungeons work

The town, the scholar's house, the account and prices are on hold (GAME-CRITIQUE.md:31). Their open questions are in
the archived accounts:
- built/2026-11-12-decisions-archive.md:560-568, "dq0acct split: the account and the ruleset's hooks": **For review /
  left**.
- built/2026-11-13-decisions-archive.md:134-151, "The town and the scholar's house: the ruleset's hooks": **For review
  / open questions**.
- built/2026-11-13-decisions-archive.md:421-438, "Town prices, local": **For review / open questions**.
- ENGINE-CRITIQUE.md:683-686, and its status table's row 9 (line 826): the prices of the time between, "Left:".
