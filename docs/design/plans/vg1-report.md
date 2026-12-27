# vg1's report: the Course Guide's plain-English pass, Parts One and Two

The critique's step 9 (section 7), for the guide's opening, the four part pages, and Topics 1 to 9. Branch `vg1`,
from `c5fd62e0`. vg2 has Topics 10 to 18 and the Pages to Copy. The Companion wasn't touched.

## What was checked

All of these pass at the branch's head:

* `node manual/tools/check.js educator companion`: 154 blocks, 0 differ. No transcript or listing was touched.
* `xref.js` (1,560 references), `numcheck.js`, `labtable.js --check` and `quiztags.js`.
* `node manual/build.js educator` builds 195 pages, the same as the base. The first draft ran to 199, because a
  paragraph or a box of Topics 1, 3, 5 and 9 spilled onto a page of its own. The trims in the last two commits
  bring each topic back to its old page count. About This Guide still fits one page, and each shape's plan still
  starts on its own page and takes two.

The built PDF and HTML aren't committed.

## What changed, by file

| File | Words before | After | What changed most |
|---|---|---|---|
| 00-about | 617 | 625 | Less bold, the three first tasks as one fact each, and the answers' Hydra out of brackets |
| part1 to part4 | 358 | 381 | The opening fragments ("Notes for every lab, how to...") are now sentences |
| t01 | 1,138 | 1,172 | The big ideas and the curriculum table as sentences; the outcome lists without semicolons |
| t02 | 8,712 | 8,847 | Each shape opens with sentences, not a run of fragments. Shape F's tasks read as instructions. The Systems route names each lab. The materials lists have one item to a bullet |
| t03 | 1,708 | 1,731 | The download, the storage warning and the projector paragraph lose their colon chains and nested brackets |
| t04 | 1,138 | 1,170 | The hazards table's actions are instructions ("Put a stand at every station"), not clipped labels |
| t05 | 6,149 | 6,129 | The note form and every Lessons line are kept. Colon chains split, and bracketed asides become sentences. Six Close with lines no longer give the answer that the exit ticket below gives again |
| t06 | 2,070 | 2,106 | The usual suspects, and the rules for a build without a class, are lists. The session table's notes say what to watch |
| t07 | 3,865 | 3,902 | The rubric cells and the build evidence lose their semicolon lists, and the interview's two questions get a sentence each. The sample answers are unchanged |
| t08 | 1,347 | 1,378 | Asides in brackets become clauses. The build advice for younger students says who does what |
| t09 | 1,267 | 1,282 | The fault tables' causes and cures are short sentences. "CTRL-C; then CTRL-D; then `;`; then reset" is one ordered instruction |

The total is 28,369 words before and 28,723 after, 1.2% more. Most of the gain is in Topic 2, where a fragment
such as "Eighteen weeks, two or three lessons a week. Emulators for everyone" needs a subject and a verb to become a
sentence. Nothing was cut but repetition.

No heading was reworded, and no section was added, moved or renumbered.

## Before and after

Topic 2, Shape D:

> **The rotation** (Topic 6 has the details). One adult can supervise eight students soldering (Topic 4). So in
> the workshop, four boards are at the bench in each half...

> **The rotation.** Topic 4 lets one adult supervise eight students soldering. So in the workshop, four boards are
> at the bench in each half... Topic 6 has the details.

Topic 5, Lab 4:

> killing the wrong one is instructive: kill the shell (task 1), and another starts (the kernel starts `init`
> again, which becomes it).

> killing the wrong one is instructive. Kill the shell, task 1, and another starts: the kernel starts `init`
> again, and `init` becomes the new shell.

Topic 9:

> | "Nothing I type does anything" | A program is running and waiting; or they're inside a HyForth definition (a
> tab for a prompt, no `/>`); or inside a quote | CTRL-C; then CTRL-D; then `;`; then reset. In that order |

> | "Nothing I type does anything" | A program is running and waiting. Or they're inside a quote, or a HyForth
> definition, with a tab for a prompt and no `/>` | Try CTRL-C first, then CTRL-D, then `;`, and last a reset |

## The habits found most

1. **Colon and semicolon chains**, in every topic. A fact, a colon, a reason, a semicolon and an exception, in one
   sentence: "Try the editor on the students' own computers beforehand; in the web emulator, click in the console
   first."
2. **Fragments with no verb**, mostly at the start of a shape ("A holiday camp, or an activity week: five days,
   four 75-minute sessions a day. No soldering, no hardware.") and in table cells ("Irons carried nowhere: they
   stay at the bench").
3. **Asides in brackets** in the middle of a sentence, two of them nested: Lab 4's `init`, Lab 8's European
   keyboards, Lab 6's `/sd/0/bin`.
4. **Semicolon lists inside a bullet or a cell**: Shape D's materials, the evidence for the build rubric, the
   usual suspects in Topic 6.
5. **An answer given twice**: the Close with line's answer in brackets, and the exit ticket's below it.

## Decisions

* **The table cells stay short.** The brief asks for the plans to be quick to scan, so Topic 2's grids keep their
  cells as labels ("Bench lesson. Own work: Lab 5 extras"). Only the cells that are read as prose were made into
  sentences.
* **The quiz papers' sentences are word for word.** `quiztags.js` reads them from Topic 2 by their wording.
* **The Close with answers.** Where the exit ticket repeats the closing question and answers it (Labs 3, 5, 6, 10,
  21 and 25), the bracketed answer after Close with is gone, and the exit ticket has it. Where the bracket says
  something the ticket doesn't, such as Lab 7's "That's all 'file' means, here", it stays.
* **Topic 6's fault diary** was "on the board", which could mean the circuit board. It's now "for the whole class
  to see".
* **Topic 8, Lab 22's challenge** was "do it again in another". The sheet's challenge redoes steps 1, 2 and 5, so
  the guide now says "some of the lab".

## Found, and not changed

* **Topic 2, Shape A's printing** lists "the 11 lab sheets", and the grid has 12 lab cores. Lab 4 is run as a
  demonstration, so the count may mean it isn't printed. If so, a word would say so.
* **Topic 1 says "a board of 2,200 joints".** The manual's main board is 2,234, and Shape D's outcome says 2,474
  with the memory card. The round figure isn't wrong, but the two topics give different numbers for the same
  build.

## Questions for the user

None that the files don't settle.
