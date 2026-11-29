# crs1: the course books' errors, and one unit of time

Branch `crs1`, from `c9b67334`. Steps 1 and 2 of the plan of work in `COURSE_CRITIQUE_2026-11.md`, section 7.
Findings are numbered as the critique numbers them.

## What changed

### Step 1: the errors (2.6, and section 3's missing answers)

Each item was checked again against the files, and against the emulator where a transcript or a number was in
question.

- **Lab 4's `ps` question (2.6).** The sheet's step 3 asked why `ps` is in its own table. It isn't: the manual
  (07-starting.md, section 7.5) and the guide's own transcript agree that `ps` runs inside the shell's task. The
  question is now "`ps` was running when it made its list, but it isn't in your table. Why not? Which task was
  running it?", and the guide answers that: the shell's task, task 1, which is why `forth` is `ready`. The guide's
  table for step 2 lost its `ps` row and gained the State column that the sheet asks for. Lab 5's challenge
  answer (t11) said "`ps` shows them, and itself" at rc's prompt. I ran `ps` at rc's prompt in the emulator, and
  it doesn't show itself, so the answer now says "`ps` shows them".
- **Numbers that contradicted their transcripts (2.6).** Lab 5 now says 46 programs, Lab 7 says README is 2,624
  bytes, and Lab 11 says the ROM disk is "735 KB, nearly full". The new check below found a fourth one. Lab 23's
  race said 40 ticks and 2.4 seconds, but the manual's section 25.6 says 39 ticks and 2.305 seconds. It's now 39
  ticks and about 2.3 seconds. I also filled in the sheet's "times slower" column: about 12 and 14.
- **The iron's temperature (2.6).** The manual said 350 °C in its caution (section 3.1) and 330 °C in its steps
  (section 3.5). Both now say **330 °C for tin-lead solder and 370 °C for lead-free**, and so do t04 and t10.
  - Why 330 °C: section 3.5 is the instruction a builder acts on, the one that says "set the iron to". It also
    sits the same distance above its solder's melting point as the lead-free figure does above lead-free's. The
    manual gives about 190 °C and 370 °C for tin-lead and lead-free, and about 220 °C for lead-free's melting
    point, so both settings are about 140 to 150 °C above melting.
  - The guide's kit list (t03) and safety topic (t04) choose lead-free solder for a class. That figure, 370 °C,
    didn't disagree anywhere, so it stays.
  - The caution now gives both figures, because the danger is the same either way. t10's answer now cites
    section 3.5, and it no longer has its own figure.
- **The smaller slips (2.6):**
  - Lab 26's answer now types the `x` the sheet types, and the transcript was replayed. It also says what `x` did.
  - The note on `ROWS` now says the source's `cmp #ROWS + 1` is only a `cmp #$06`, instead of "ROWS (it's just a
    6 now)".
  - t08 now credits the second language to Lab 22's challenge, and says Card 2 has "three dozen" commands. I
    counted 37.
  - t05's closing question for Lab 26 no longer calls `stars.s` "BASIC-like source".
- **Missing answers (section 3):**
  - Lab 8's challenge: about seven keys, listed step by step.
  - Lab 12 step 5: what to check, with a tune that has every feature the step asks for. It was replayed in the
    emulator.
  - Lab 13 step 3: what the picture shows, and its colours, from section 16.4.
  - Lab 22: the answers are now numbered by step, with a table of each step's words in each language. Step 8 has
    a real transcript of a HyBASIC program that runs from `/sd/0/work`. The challenge points at the table.
  - Lab 23 step 1.
- **The check finding 2.6 suggests: `manual/tools/numcheck.js`.** It's simple, and reliable enough to keep.
  - It splits each answers file (t10 to t16) into its answers (`**3.**`, a numbered question, `**Challenge.**`).
  - It reports every number of two digits or more that an answer's prose gives and that its own transcripts don't
    show. It ignores places ("section 12.3", "Labs 16 and 17", "pin 5").
  - A number that's right but shown nowhere, like a sum or a fact from the manual, goes in
    `tools/numcheck-ok.txt` with its reason. There are 36 such lines today, and every one was checked.
  - It found the three errors the critique names, and the fourth in Lab 23. It now passes.
  - What it can't do: it ignores single digits, because they're too often counts of words, and it can't judge a
    number written in words ("seven guesses"). Run it like check.js: `node manual/tools/numcheck.js`.

### Step 2: one unit of time (2.1)

- **The unit.** A *lesson* is 50 minutes. Topic 2 defines it once, for both books. The Companion uses the same
  word and length, in its opening (00-about) and its Part Two page. The word "sitting" is gone from every file I
  own. It's still in the project sheets, which are crs2's files.
- **The counts.** The sheets used to say "About 45 minutes" or "About an hour", and t02 gave ranges ("1 to 2").
  Now each lab has one figure:
  - A lab the sheet called "about 45 minutes" is one lesson. t05's lesson shape leaves about 40 minutes of work
    after the opening and the close.
  - A lab the sheet called "about an hour" is two lessons. That's every lab t02 had at "1 to 2" or "2".
  - So 9 labs take one lesson, 17 take two, and the labs come to **43 lessons**. t02's old table came to 32 to 43.
- **The sheets' boxes** now open with the count and the labs that come first, then the reading and the needs. For
  example: "Two lessons, after Lab 5. Manual: Chapter 8, sections 8.11 to 8.14, and section 9.7. You need a
  Hydra." The labs that come first are t02's old "Depends on" column. Every sheet now has them, which is half of
  2.9's "Before this lab" fix, ahead of step 5.
- **The breaks.** Every two-lesson sheet has an `END OF LESSON ONE` box at a natural seam, about 60% of the way
  through its Do steps. The second lesson also has the questions. Where work would be lost between lessons, the
  box says what to do: type `rc` or `hylang` again, turn the bitmap on again, or keep `stars.s` on the card in Lab
  25 and bring it back in Lab 26. Each lab's note in t05 opens with "**Lessons:** two. The first ends after step
  5, where the sheet says so." t05's lesson shape now says how a two-lesson lab splits.
- **Generated, so the books can't drift: `manual/tools/labtable.js`.**
  - It reads every sheet's box and break, and writes t02's table of labs between markers, as calls.js does for
    Appendix K. The table has each lab's title, lessons, reading, needs and the labs before it, with the total
    under it.
  - It also writes each "**Lessons:**" line in t05.
  - It fails if a sheet's box isn't in the form above. It also fails if a two-lesson sheet has no break, if the
    break's "start at step N" is wrong, or if t05's title for a lab differs from the sheet's.
  - `build.js` runs it before it builds the guide, and `--check` reports a guide that's out of date.
  - Generating the table also fixed 4's drift. Labs 14, 17, 18 and 19 now have the sheets' titles, and Labs 4 and
    8 have the sheets' reading.
- **The totals.** t02's opening now says about 65 lessons, or 55 hours: 43 for the labs and 19 to 23 for the
  projects. It used to say "about sixty hours". The guide's 00-about says Labs 1 to 3 are four lessons in class,
  instead of "an hour and a half".

## What I decided, and why

- **One figure for each lab, not a range.** A teacher can't cost a plan from "1 to 2", and a break can only be
  marked where the second lesson is certain. t02 keeps its rule for younger students and slow typists: "half as
  long again".
- **Two lessons for "about an hour".** This uses the sheets' own estimates with t05's lesson shape, and doesn't
  invent new timings. In a two-lesson lab, a class of 14-year-olds has some room for the reading in class (Shapes
  A and E can't set homework) and for the ★ challenge. Younger students get their "half as long again" there.
- **The project table stays written by hand.** Its counts were already in lessons, and the project sheets
  belong to crs2. The generator could take them from the project sheets too, once those sheets give lessons.
- **"After Lab N" in the box.** It's the same form the project sheets use ("After Labs 20 and 21"), and it gives
  the generator the dependency column.

## Which shapes no longer fit their time (2.2, for step 3)

None of the shapes states a lesson total, so there was no sum to correct, except t02's opening and the guide's
00-about. With the new counts:

- **Shape A** doesn't fit on day 4. Lab 12 (2 lessons), Project 3 (2 to 3) and Lab 13 (2) are given one 75-minute
  session each. Days 1 to 3 fit.
- **Shape B** needs 17 lessons of labs and 2 to 4 of a project, which is 19 to 21 lessons before the showcase.
  It has 18 slots. Lab 6 has one slot for two lessons, and Labs 20 and 21 have three slots for four lessons. Lab
  9, a one-lesson lab, is still split across weeks 4 and 5, with no mark on its sheet.
- **Shape C** needs about 39 lessons of labs, 9 to 13 of projects and 2 or 3 for the showcase. That's 50 to 55
  lessons. It fits at three lessons a week (54), and it's 14 to 19 lessons over at two (36). At two a week, weeks
  3 to 9 and 11 to 14 are each over.
- **Shape D** fits its keyboard column at one or two lessons a week: 12 lessons in term 1, 13 in term 2, and 10
  plus a project in term 3. Its bench problems (2.2) are unchanged.
- **Shape F** fits: 3 lessons a session at most, in three hours.

## Left for later steps

- **Step 3:** each shape's own plan and totals, using these counts, and 2.3's timetables.
- **Step 5:**
  - t05:20 and t07:10 still say every lab has a prediction (2.5).
  - part2.md calls Labs 15 to 23 "programming languages", though Lab 15 is numbers (4).
  - Each "Check yourself" list needs matching to its Do steps.
- **For crs2, in its files:**
  - The project sheets still say "sittings". Each box should give t02's lessons: Project 1, 3 to 4; Projects 2,
    3 and 8, 2 to 3; Projects 4 and 5, 2; Projects 6 and 7, 3. Their counts in sittings were 2 to 3, 2, 2, 1 to 2,
    1 to 2, 2, 2 and 2 to 3.
  - t15:6's "all seven", and the Project 2 challenge's maths.
  - Section 3's missing project answers.
  - Projects 4 and 5 keep their work in `/ram` across lessons (2.9).
  - numcheck.js found no number errors in t15.

## Questions for you

1. **Two lessons for each "about an hour" lab.** Is that the length you want to plan by? It's what makes Shapes B
   and C overflow. The other choice is one and a half lessons for a class of 14 and up, which would need breaks
   marked at a half-lesson.
2. **The projects: one figure or a range?** The labs now have one figure each, but the projects still have ranges
   ("3 to 4"). A project grows with the student, so a range is honest, but a plan needs a number. Should step 3
   plan with the lower figure, the upper one, or a fixed figure with the extra as extension?
