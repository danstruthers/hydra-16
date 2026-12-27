# crs5: the assessment kit

Branch `crs5`, from `222d5eb2`. Step 7 of the plan of work in `COURSE_CRITIQUE_2026-11.md`, section 7: findings
2.4 and 2.9, and section 3's assessment gaps. It also carries out the user's two decisions of 2026-11-29, and the
leftovers that crs3 and crs4 named in my files.

## What changed

### The user's decisions

- **Lab 3's core takes two lessons** (crs4's question 1).
  - The sheet's box says "Two lessons, after Lab 2". An `END OF LESSON ONE` box ends the first lesson after step 4,
    the commands and their mistakes. It asks for question 4 as that lesson's exit ticket, and says nothing needs
    saving yet.
  - Step 8, `chorus`, was Lab 3's only extra step. It's now core, in the second lesson, so Lab 3 has no extras.
  - `labtable.js` accepts a core of two lessons only where a sheet's box says "Two lessons". Such a sheet must have
    an `END OF LESSON ONE` box with the right "start at step N", and may not have extra steps. A one-lesson sheet
    with that box still fails. I tested each failure. Topic 2's table now gives 27 core lessons, and 43 with every
    extra, as before. Topic 5's lesson shape and Lab 3's note say so, with lesson one's ticket and its answer.
- **Lab 22's table of sections** (crs4's question 2) is now a hand-out in Topic 5's note for Lab 22, for a student
  still stuck after ten minutes, cut into one column per language. The sheet says only "start with the chapter's
  headings ... if you're still stuck, ask your teacher". Topic 13's answer to step 4 points at the hand-out.

### The shapes' grids (Topic 2)

- **Lab 3's second lesson** takes the old "Lab 3 extras" slot in Shapes A, B and C, and in Shape E's First steps
  route and the 90-minute block plan. Their totals don't change.
- **Shape D no longer has a spare lesson.** Its taught lesson had exactly one lab core a week, and Lab 3 now needs
  two. Labs 7, 10 and 15 each move one row later, and the catch-up lesson in weeks 15 to 19 goes. The grid says
  that a lost lesson moves the taught column on a week, and Project 10's seven weeks take up the slack. Its term 1
  quiz still comes after the labs it needs.
- **The light extras slots** (crs4): Shape A's "Lab 20 extras" is now "Lab 20 extras, and catch-up", with a note
  that the one step is the block `IF` Project 1 uses. Shape C's "Lab 14 extras" shares its lesson with catch-up or
  the challenges, and so does Shape D's week 23.
- **Project 1's note** (t02:216, crs4) now names the two extra steps it builds on: the block `IF` of Lab 20's step
  7, and the strings of Lab 21's step 4.
- Each shape's quiz paper now gives its marks, from Topic 16. Shape C's and D's times follow them.

### 2.4: the quiz tagged and marked (Topic 16)

- Every question has its marks and a mark scheme: a mark for each point, and Topic 7's 0-to-3 scale for the
  three-mark "why" questions. Each set has its total (21 to 23), and the topic gives a time rule: two minutes for
  every three marks.
- A table at the end tags all 60 questions: the lab, unit or section it needs, its Passport skill, its kind, its
  marks, the shapes that teach it, and the papers that use it. The question numbers are unchanged, so crs3's papers
  still work. A script checked the table's papers against Topic 2's lists.
- Set 4's language questions now come in pairs of 4 marks each, so students of different languages sit papers of
  the same total.
- **Set 1, question 10** no longer says only the kernel changes T. It says T chooses each task's 32K, so no ordinary
  address reaches another task's RAM, and that HydraOS's own programs leave T to the kernel. A student who knows
  that the hardware doesn't enforce it gets full marks, and Topic 17 is cited.
- **Checked against the manual:** all 60 answers. One more was off: Set 4, question 10 said HyBASIC's numbers are
  "handled by a library". It now gives section 25.6's reason, that every sum has to check what kind of number it
  has. Question 2.5's code showed a stray backslash.

### 2.9 and section 3: marking (Topic 7)

- **The question to sample in each lab**: a table of one core "why" question for each of the 26 labs.
- **Marking notes for sampled questions**: eleven of them, two or three from each part of the course (Labs 1, 3, 4,
  6, 10, 14, 15, 18, 21, 24 and 25). Each has four answers in a student's words, one at each level, and why it
  earns that level. They agree with the model answers in Topics 11 to 14.
- The build table assesses workmanship from the rows a student initialled, and method from the fault diary's new
  "Who" column.

### The kit: Topic 18 (new)

`manual/educator/t18-kit.md`, after Topic 17 in `book.txt`, and listed on `part3.md`. Each page prints on its own.

- **A markbook for each shape**: a grid for 24 students (20 club members for Shape E), with a column for each lab's
  sampled question, the Passport, each project's four rubric rows (W, O, R, E) and the quiz papers. Shapes C and D
  take two pages each; Shape D's second page adds the build's four rows; Shape E records badge dates; Shape F
  records Topic 17's lab reports, the essay and the 60/40 grade.
- **A key for sorting exit tickets**: one line for each lab saying what "has it" looks like, from Topic 5's
  answers.
- **The exit tickets**: every lab's "Before you go" question on one page, as 27 slips to cut up. Lab 3 has two.
- Topic 7 and Topic 2 point at it.

### The Passport map

- Topic 2's table of where each skill is earned now names the projects that earn skills too (Projects 1, 2, 7, 8
  and 9 added), says which two skills sit in a lab's extra steps (Using 10 and Devices 3), and covers the Finished
  section. Shapes A and C now say how their students earn those two.
- **The Companion's Passport** has a Where column beside every skill, with the same places, and its "I finished
  the labs" is now "of my course".

### Initials in the build log

- Units 2 to 4: every row of parts has "Fitted by" and "Checked by" columns for initials, not ticks. For Chapter 4's
  tables, `tools/buildlog.js` writes them. It also now keeps a file's CRLF line ends: before, it found no tables in
  a CRLF file, so it couldn't be run.
- Each stage ends with an adult's initials: the kit count, each step of Unit 2, the end of Unit 3, the memory card.
  Unit 1 explains the initials once.
- Unit 3 now has a signed power test (glasses on, faces back, an adult there: Topic 4's rule). Unit 5's checklist
  gets "Checked by" and the same safety line, its signature names the adult, and its fault diary has a "Who" column.
- The logbook has a "Seen" column for the teacher's initials.
- Topic 10 says what the initials are for, and what to look for.
- Unit 2's Step 8 now starts a page, because the longer unit had left its signature box alone on a page.

### Leftovers from crs3 and crs4

- **Unit 1's sessions** (crs3): Topic 6 is right. Its order of work is twelve 90-minute sessions, which fits the
  manual's 15 to 20 hours (section 4.1's box). Unit 1's plan now has twelve rows, and two more for faults, as Topic
  6 budgets. Unit 2's "about ten sessions" matches Topic 6's sessions 1 to 10.
- **Topic 8** (crs4): "a lab split over two lessons" is now a core, with the extras for those who finish, and the
  questions in the next lesson if the core runs over.
- **Topic 9** (crs4): "cut the lab's last steps" is now "stop at the lab's core", or set the questions as homework.

## What I decided, and why

- **Step 8 joined Lab 3's core.** The user's decision makes the extras slot the second core lesson, so an extra step
  left behind would have had no slot in any shape. One step can't fill a lesson of its own, and `chorus` fits the
  second lesson.
- **Lab 3's break is after step 4.** The first lesson is commands and mistakes, which need nothing saved. The second
  is the programs' prompts, the editor, the SD card and `chorus`, then the questions. Lesson one's ticket is the
  sheet's own question 4, so it needs no new question.
- **A fifth kind in the quiz's tags, "writing"**, for question 4.9, which asks for code. Calling it recall would have
  been wrong.
- **"Taught in" leaves out Shape E**, because its routes between them reach every lab.
- **The build in Shape D's markbook** is marked 0 to 3 for workmanship, method and understanding, and pass or fail
  for safety. Topic 7's build table has evidence but no levels, and a markbook needs a figure.
- **The kit's CSS is in Topic 18's own `<style>` block**, so I didn't touch `book.css`, which is crs6's.
- **`buildlog.js` isn't in my brief's list,** but it writes Units 2 and 3's tables, which are. Changing the tables
  by hand would have been undone the next time it ran.

## Checks

- `check.js educator companion`: 144 blocks, none differ. `check.js` on Topics 5 and 13: 44 blocks, none differ.
- `xref.js`: 1,524 references in 139 files, all good. `numcheck.js` and `labtable.js --check` pass.
- Both books build: the guide is 179 pages, the Companion 175.
- I read the markbook, the exit-ticket pages and the quiz in the PDF's text, page by page, and looked at Topic 18,
  the Passport and Unit 2 as screenshots of the built HTML. Each markbook grid fits one page, the key and the slips
  fit a page each, and each shape in Topic 2 takes the pages it did before (two each, three for D).

## For crs6 (printing and templates)

- **The printables in this branch:**
  - Topic 18, `t18-kit.md`: eight markbook pages, one per shape (two for C and D); the exit-ticket key; the slips.
  - Topic 5's Lab 22 hand-out (a small table, to cut by column).
  - Topic 2's Shape B practical, with its marks, already there from crs3.
- Topic 18's `<style>` block could move into `educator/book.css`.
- The Passport's new Where column leaves the Signed column narrow. It may want a set width.
- The logbook still has 30 rows on one page (critique, section 3).

## For other branches (files that aren't mine)

- **`companion/part2.md`** says "Each lab's core takes one lesson". Lab 3's takes two.
- **`companion/part1.md`** says "tick off every part as it goes in". The units now take initials.
- **Topic 17's NOTE** quotes Topic 16's old "only the kernel changes" T. Topic 16 now gives the fuller answer.
- **Topic 11, Lab 4 question 2** says "only the kernel changes T", the same overstatement. "HydraOS's own programs
  leave T to the kernel" would match.
- **The manual, section 7.3**, says "A program in one task can't see or spoil the memory of another." That's true of
  stray pointers, not of a program that writes T at $FFF0 on purpose (design note P10). It could say "by accident".
- **Unit 3** still puts the switch wiring after the power test that needs it (critique, section 3). It's in my files
  but not in my brief, so I left the order alone.

## Questions for you

1. **The quiz leans on recall.** 39 of its 60 questions are recall, and only 2 ask students to read what the Hydra
   printed. Do you want a seventh set of transcript-reading and predicting questions, captured from the emulator?
2. **The build's marks.** Topic 7 assesses the build from evidence, with no levels. The markbook uses 0 to 3 for
   workmanship, method and understanding. Do you want a proper build rubric in Topic 7, with what each level looks
   like?
