# crs7: Set 7 of the quiz, and the build rubric

Branch `crs7`, from `23d64098`. This branch carries out the user's two decisions of 2026-11-29, which answer crs5's
two questions. They're the rest of finding 2.4 ("the quiz has answers but no marks", "no rubric with levels for the
build log") and of section 3's assessment gaps. My files were `t02-shapes.md` (the quiz papers),
`t07-assessment.md`, `t16-quiz.md` and `t18-kit.md`.

## What changed

### Set 7: reading what the Hydra printed (Topic 16)

The bank had 39 recall questions out of 60, and only 2 that ask students to read a transcript. Set 7 adds ten that
all do. Each question shows real output and asks what it means, what happened, or what to type next. The questions
follow the course in order:

| Q | Shows | Needs | Marks |
|---|---|---|---|
| 7.1 | Three mistakes at the prompt: `rc: dat: not found`, `3+ ?`, and a missing file | Lab 3 | 3 |
| 7.2 | `ps` after `sleep 60 &`: the shell, the task to kill, and why CTRL-C won't reach it | Lab 4 | 3 |
| 7.3 | A new board's boot and `free`, with `RAM modules: 02` where three were fitted | Lab 4; section 4.7 | 3 |
| 7.4 | `>` used twice, so the first line is lost | Lab 5 | 2 |
| 7.5 | The pins' driver refusing `fly` and `9`, and `cat /dev/gpio/ctl` | Lab 10 | 3 |
| 7.6 | `df` before and after a 2-byte file: 4 KB gone, a cluster | Lab 11 | 3 |
| 7.7 | HyForth: `.s`, `*`, and `stack underflow` | Lab 16 | 3 |
| 7.8 | hylang: a list against a call, and `Unbound Symbol 'sqare'` | Lab 18 | 3 |
| 7.9 | HyBASIC: `line 50: syntax error`, the line typed again, and the total of 10 | Lab 20 | 3 |
| 7.10 | `d main 9` in `db`: the loop's branch, how many times `line` is called, and an instruction's size | Lab 26 | 3 |

- **Every transcript is real.** I captured each one from the emulator with `capture.js`, and `check.js` replays all
  ten. 7.3 boots with `--modules 2`. 7.10 uses Topic 14's own setup for Lab 26. The `ps` block's CPU figures came
  from `check.js --fix`, not from my typing.
- **Marks and mark schemes.** Each question gives a mark for each point, and says which answers earn a mark
  besides the model one. For example, in 7.3 a student who hasn't built a Hydra still gets the third mark for "one
  module isn't plugged in". Questions 7 to 9 are one for each language, like Set 4's pairs. The set has 29 marks: 26
  for a student of two languages, and 23 for a student of one.
- **Layout.** A transcript can't go in a table cell, so Set 7 isn't a table like Sets 1 to 6. Each question is a
  numbered paragraph: the question, then the transcript, then *Answer*. The set's opening tells teachers to copy the
  question and its transcript, and to leave out the answer. `numcheck.js` checks Set 7's answers against their
  transcripts, as it does the labs' answers.
- **Tags.** Set 7's ten rows are in the tag table, as "Reading a transcript". The topic's opening, its time rule
  and its closing count now cover seven sets. The bank now has 39 recall questions out of 70, and 12 that read a
  transcript.

### The quiz papers (Topic 2)

Every shape's paper takes some of Set 7. Most papers drop a recall question that a Set 7 question covers, so they
keep about the same length:

| Paper | Set 7 added | Taken out | Marks, before and after |
|---|---|---|---|
| A, the team quiz | 7.1, 7.4, 7.9 | 1.4, 2.4, 4.8 | 32 → 34. The quiz is now 25 minutes, not 20 |
| B | 7.2, 7.4, 7.5, 7.9 | 2.4, 2.9, 3.3 | 40 → 46, 21 questions. Still 30 minutes |
| C, first paper | 7.2 to 7.6 | 1.6, 1.8, 2.4, 2.7, 2.9, 3.3, 3.5 | 66 → 67 |
| C, second paper | The student's two of 7.7 to 7.9, and 7.10 | 5.2, 5.6, 5.8 | 39 → 43 |
| D, terms 1, 2 and 3 | 7.1, 7.2, 7.4; 7.3, 7.6 and two of 7.7 to 7.9; 7.10 | 1.6, 1.8, 2.4, 2.9; 3.2, 3.3, 3.5, 3.7, 4.2; 5.2, 5.8 | 55, 52, 21 → 55, 54, 21 |
| E, the quiz night | 7.1 | | 21 → 24 |
| F, the pre-lab check | 7.2 | | 12 → 15. Still 15 minutes |

Shape C's start-of-course check doesn't change: it comes before anything is taught. Every paper's time still fits
Topic 16's rule of two minutes for every three marks. Each question comes after the lab it needs in that shape's
plan, except in Shape F's pre-lab check, which tests what the class knows before it starts. For example, 7.3, the board's boot, is in Shape D's second paper, after the boards start in weeks 15 to 19.

**The check.** crs5's script for checking the tags against the papers wasn't kept. I wrote a new one,
`quiztags.js`, in my scratch folder
(`N:/.claude/claude/0f7a965b12eba4a2/5a53eb48-52ee-4125-93b1-30482fcba11d/scratchpad/crs7/quiztags.js`, run as
`node quiztags.js REPO [--fix]`). It reads every paper's list in Topic 2 and adds up its marks. It counts a "by
language" paper as two languages. It compares the totals with what Topic 2 says and with Topic 18's markbook
headings. Then it compares each question's Papers tag in Topic 16 with the papers that really use it, and `--fix`
rewrites that column. It passes. It isn't in `manual/tools`, because that wasn't one of my files. See "For other
branches".

### The build rubric (Topic 7)

The markbook marked the build 0 to 3, but Topic 7 gave no levels. Topic 7's "The build" now has a rubric in the
same form as the project rubric. It has five rows: care and safety, following the manual, checking with the meter,
finding and fixing faults, and keeping the log. Each row says what earns 3, 2, 1 and 0. A second table says where
the evidence for each row is in the Companion: the signed rules and power test, the "Fitted by" and "Checked by"
initials, Unit 3's readings, Unit 5's fault diary and its "Who" column, and the logbook's "Seen" column.

- **The markbook** (Topic 18, Shape D's second page) has five build columns, named exactly as the rubric's rows, and
  a line under the grid that says so. Its bullet at the top of the topic points to the rubric. Shape D's calendar in
  Topic 2 names "Care and safety" in week 2 and "Topic 7's build rubric" in week 22.
- The page still fits on one sheet. The column headings are one line each, because two-line vertical headings
  overlapped in the narrow columns.

## What I decided, and why

- **Five rows, not the old four.** The user's list of stages (care and safety, the manual, the meter, faults, the
  log) didn't match the markbook's old columns (safe working, workmanship, method, understanding). The decision
  asked for the two to match, so I used the user's five, and renamed the columns to fit. The old table's evidence
  all has a place in the new one. The "Understanding" row's spoken questions now sit in the rows they test: "What
  is this part for?" in following the manual, and "What did that test rule out?" in checking with the meter. Each
  row's top level asks for that kind of explaining.
- **Care and safety is still pass or fail.** The old rule was "pass or fail, and failing means off the bench". Now
  only a 0 is a fail, so a 1, a reminder needed and then kept, is still a pass.
- **A board that starts first time.** It leaves no faults to find, so that row is marked from the repairs on the
  student's practice board in Unit 1, which Passport skill Building 4 covers.
- **Set 7 replaces questions rather than adding to the papers.** Adding without taking anything out would have made
  Shape C's first paper 81 marks, about 55 minutes. The questions I took out are the recall questions that a Set 7
  question covers (2.4 and 7.4, 2.9 and 7.2, 3.3 and 7.5, 3.5 and 7.6, 5.8 and 7.10), or recall that a paper had
  plenty of.
- **No "what was typed" questions.** `check.js` replays a block's typed lines, so a transcript in the book always
  shows them. A question that hides the command would need its paper to differ from its checked transcript. I asked
  "what went wrong, and what should they have typed?" instead (7.1, 7.4, 7.8, 7.9). See the questions below.

## Checks

- `check.js educator`: 137 blocks, none differ (Set 7's ten included).
- `xref.js`: 1,560 references in 149 files, all good. `numcheck.js` and `labtable.js --check` pass.
- `quiztags.js`: the tags, the papers and their marks agree.
- The guide builds: 195 pages, up from 188. Set 7 adds 5 pages and the rubric 2. Topic 2's shapes keep their pages,
  and each markbook still takes one page.
- I read Set 7, the build rubric and the markbooks in the PDF's text (`pdftotext`), page by page, and looked at
  each one as a screenshot of the built HTML. The rubric fits on one page, with its evidence table on the next.

## For other branches (files that aren't mine)

- **`quiztags.js`** belongs in `manual/tools`, beside `labtable.js` and `numcheck.js`, so that the papers, the tags
  and the markbook can't drift apart. It's ready to copy from my scratch folder.
- **The Companion's build units** could give students the build rubric, as every project sheet gives them the
  project rubric. Unit 1 is the natural place.
- **The plain-English pass** over the guide should leave Set 7's transcripts alone. Each one is replayed, and
  `numcheck.js` checks its answer.

## Questions for you

1. **Care and safety:** should a 1 (a reminder about glasses or the iron, then kept) still let a student solder the
   board, as I've written it, or should the bench need a 2?
2. **"What was typed" questions:** do you want Set 7 to have some where the paper hides the command and shows only
   the output? The book would still show the full, checked transcript, and the paper would differ from it in the
   blanked line only.
