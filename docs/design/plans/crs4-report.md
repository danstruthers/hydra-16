# crs4: the lab sheets

Branch `crs4`, from `08fa9636`, with `reborn-commands` merged in (crs2's projects and crs3's course plans). Step 5
of the plan of work in `COURSE_CRITIQUE_2026-11.md`, section 7: the sheets. Findings are numbered as the critique
numbers them.

## What changed

### Core and extra steps (2.9, and the user's decision of 2026-11-28)

- **Every lab's core is one lesson.** A sheet's box now starts "One lesson" or "One lesson, and a second for the
  extra steps", then the labs that come first. Seventeen labs have extra steps. Nine have none.
- **The line.** An `EXTRA STEPS` box replaces crs1's `END OF LESSON ONE`. Its words are the same on every sheet:
  "That's the core of this lab. Now go on to the Questions, and leave out any marked **Extra**. The steps below are
  for a second lesson, if you have one. In it, ... start at step N."
- **Questions** that need an extra step are marked `✎ **Extra.**`. A question that the reading answers stays core.
- **The core's place.** I chose each core by the lab's main idea (Topic 5's "It's for") and its "Check yourself".
  crs1's break stands in Labs 5, 12, 13, 16, 22, 24 and 25. It moved in these:

  | Lab | crs1's break | The core now | Why |
  |---|---|---|---|
  | 3 | after 5 | steps 1 to 7 | The editor and `/sd/0/work` are needed by later cores (Labs 6, 20, 21, 23, 25) |
  | 6 | after 3 | 1 to 4 | The script is the lab's main idea |
  | 14 | after 5 | 1 to 6 | Both halves: the LED, and a task seen through `/proc` |
  | 17 | after 3 | 1 to 5 | Loops, and a word built from tested words |
  | 18 | after 3 | 1 to 4 | Functions |
  | 19 | after 3 | 1 to 5 | Recursion |
  | 20 | after 5 | 1 to 6 | `INPUT` and `IF` |
  | 21 | after 3 | 1 to 3, reordered | The `DO` loop, the array and the `SUB`. The steps were renumbered: the old 4 and 6 are now 2 and 3, and the strings, the reversed word, the highest and lowest and the `FUNCTION` are 4 to 7 |
  | 23 | after 3 | 1 to 3, reordered | Reading the other languages is the main idea. Steps 3 and 4 changed places, so the seven-guess rule is extra |
  | 26 | after 3 | 1 to 5 | The debugger's single step, which Topic 5 opens the lab with |

  Topic 13's answers for Labs 21 and 23 follow the new numbers, and so do `numcheck-ok.txt`'s two Lab 21 lines.
- **`labtable.js`** reads the new boxes. Topic 2's table has a "Core" and a "With extras" column, and a total row:
  26 lessons for the cores, 43 with every extra. Each "**Lessons:**" line in Topic 5 says which steps are core. It
  fails on a malformed box, on a promise of extras without an `EXTRA STEPS` box or the reverse, on a wrong "start
  at step N", on steps out of order, and on a leftover `END OF LESSON ONE`. I tested each failure.
- **The projects' table** (crs3 asked whether `labtable.js` could generate it). It isn't simple, because the
  Language and Needs columns aren't in the project boxes in a form a tool can read. So the table stays written by
  hand, and `labtable.js` now fails if a row's title, lessons or labs disagree with the project's box, or if the
  total under it is wrong. It passes today.
- **Topic 5's lesson shape** now says that every core fits one lesson, how a second lesson for the extras runs,
  and what the prediction, the exit ticket and the save box are for.

### A prediction in every lab (2.5)

Labs 15, 16, 18 and 20 already had one in their cores, and 17 has one now that its core includes step 4. Every
other lab has a new one in its core, in the same form: a "My guess" column, or "First, guess: ..." in a step. Each
is answered in Topics 11 to 14, at that step, with the guesses students usually make. Where the machine settles the
guess, the step's answer already had a real transcript. Topic 5's "Every lab has a prediction" (t05) and Topic 7's
"Are the predictions filled in?" are now true, so they stand.

### The top of each sheet (section 3)

Every sheet has a `BY THE END` box after the name line: two or three things the student will be able to do, and
"Words to know". The words are the ones the sheet uses without explaining ("formal", "flag", "chrome", "bitmap",
"library", "semitone" ...). I left out any word whose definition would answer one of the sheet's questions. Where
a step bolded a word that the box now defines, the bold went, so each word is bold once.

### Saving work (2.9)

A `SAVE YOUR WORK` box goes where work must last until the next lesson: Labs 3, 6, 21, 23 and 25. Its words are
fixed. The first sentence says what to keep, and either that it's already on the SD card, or how to copy it there
and back with `cp`. The rest is the same every time: on the web emulator, press **Save card** in Setup before
closing the page, and at the next lesson **Load…** and **Power cycle with these**; section 6.7 covers other
Hydras. Lab 2 has a new step 7 that practises the routine, which its "Check yourself" claimed and no step taught.
Lab 26's box says how to copy `stars.s` back from the card.

### The exit ticket (section 3)

Every sheet's core ends with a `BEFORE YOU GO` box: one question, built from Topic 5's "Close with". Where the
closing question was about extra steps, the ticket is reworded for the core (Labs 12, 13, 14, 16, 22). Each lab's
note in Topic 5 has an "**Exit ticket:**" line with the answer. Lab 8's answer has a real transcript of `ps` with
two windows. Topic 7 now lists the exit ticket among the routine checks, and says to sample questions not marked
Extra.

### "Check yourself" (section 3)

Every tick names something the student did in a step, and a new column says which step. Core ticks come first,
then a row "**Extra steps**" and theirs. The ticks the critique named as never practised are gone or now practised:
Lab 2's save and load (new step 7), Lab 3's line editing (step 2 now brings back a line with ↑), Lab 14's input
pin, Lab 19's `cond` and Lab 26's `n`.

### Smaller things

- **Lab 22's hint table** (section 3): which section of each language's chapter has each job. Topic 5's note now
  points teachers at the table, not at the line.
- **part2.md** (4) now lists Lab 15 as numbers, and describes the sheets' new parts. Topic 5's heading for Labs 15
  to 23 says "numbers and programming languages".
- **The voice.** The dense spots the critique named in my files are rewritten: Lab 1's sentence about `calc`, Lab
  6's bracketed aside, Lab 18's unexplained "formal".
- **Reading lists in the boxes** now stay on one line. A list split across a `>` line was invisible to `xref.js`,
  so it checks 1,522 references now, where a split box hid some.
- **Lab 5's table** showed a backslash before each `|` inside code. The cells are now two code spans.

## A fact that was wrong

**Lab 26, step 6.** The answer said `count` holds whatever was in memory, "after the first two steps". But a
student who goes straight on from step 5 has taken five steps, and the fifth ran `sta count`, so `count` is 1. The
answer now covers both, with a real transcript. The second lesson's box has the student start `db` again and take
two steps, which is the state the old answer described.

## Checks

`check.js educator companion` (144 blocks) and `check.js` on Topics 5 and 11 to 14 (104 blocks) pass, as do
`xref.js`, `numcheck.js` and `labtable.js --check`. Both books build: the Companion is 175 pages, and the guide 159.

I couldn't render the PDF's pages here (no renderer), so I read each lab's pages from the PDF's text, page by page,
and looked at Labs 5 and 14 as screenshots of the built HTML. What I found:

- Each lab now takes three or four pages. Labs 3, 6, 14, 18, 19, 20, 21, 22, 24, 25 and 26 take four, which is two
  whole sheets printed double-sided.
- In Labs 3, 6, 14, 18, 19, 20, 22 and 25, the "Check yourself" table breaks across a page. Its heading stays with
  its first rows. `break-inside: avoid` on that table in `companion/book.css` would fix it, but the stylesheet isn't
  one of my files.
- Topic 2's lab table runs over two pages, with its header repeated. That's fine.

## Left for others

- **crs3's grids** (Topic 2) still make sense, because the same 17 labs have extras. Some extras slots are now
  light, though, because those cores grew:
  - "Lab 3 extras" (Shape A day 1, Shape B week 2, Shape C week 2) is now one step, the `chorus` run.
  - "Lab 20 extras" (Shape A day 3) is now one step, the block `IF`.
  - "Lab 14 extras" (Shapes C and D) is now steps 7 and 8.
  - t02:216 says Project 1 builds on Lab 21's extra steps. The array and `DATA` are core now, but the strings are
    still extra, so it's still partly true.
- **00-about.md:16** says "A lab takes one or two lessons". The critique (2.9) also wants the save-and-load
  routine in the Companion's opening. The sheets' box has the words to reuse.
- **t08:45** describes "a lab split over two lessons, with the questions as the second". It's now a core, and
  extras if there's time.
- **t09:62** says "cut the lab's last steps"; "stop at the core" would match the sheets now.
- **companion/book.css:** keep the "Check yourself" table on one page (above).
- **Not done, though nearby:** Lab 15's complex-number rows marked ★ (section 5), and the one-page "What I know
  now" pre-check and post-check (section 3). Both are for step 7 or 8.

## Questions for you

1. **Lab 3's core is seven steps,** the longest core of any lab, because later cores need the editor and
   `/sd/0/work`. For 12-year-olds it may run over. Would you rather give Lab 3 two core lessons, as the one
   exception to "one lesson per lab"? The other choice is to keep it at one and accept a shorter Questions part.
2. **Lab 22's table of sections** makes the lab easier to start. But Topic 5 calls the lab "deliberately
   unscaffolded". Should the table stay on the sheet, or go to Topic 5 for the teacher to give out at their
   discretion?
