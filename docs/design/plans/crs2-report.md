# crs2: the projects

Branch `crs2`, from `c9b67334`, with `reborn-commands` (crs1, `08fa9636`) merged in part way. This is step 6 of the
critique's plan of work (`COURSE_CRITIQUE_2026-11.md`): finding 2.7, and the projects' parts of 2.6, 2.9 and
section 3.

## What changed

### 2.7: language choice and marking

- **A hylang project: Project 9, Secret Codes** (`companion/proj9.md`). A Caesar code in hylang. It uses characters
  and strings, `map`, functions that give values, and `args`. These are Chapter 21's ideas, with section 22.2 for
  files. Its listing is `samples/codes.hl`, and both its transcripts are captured and replayed. Its changes run from
  a decoder to a keyword code. Its challenge is a code breaker that counts letters in a hash.
- **A HyForth route through Project 7.** `count.s` is the same routine as `fast.bas`'s `ASM` block. `as -b` makes
  its bytes, and `fast.fs` loads them, calls them with `sys` and races them against a HyForth loop (section 27.21).
  The HyBASIC route is unchanged. The questions fit both routes, and question 5 has a HyForth half.
- **Every project sheet has the same parts, in the same places:**
  - The box is in the labs' new form: one figure of lessons from t02, "and one more for the challenge" where t02
    gives a range, the manual's sections, and what you need.
  - **Your plan** comes after the name line: the milestones by lesson, which add up to the box's figure. It also
    says where to keep work, and when to use **Save card** and **Load…**.
  - **Make it yours** asks for "at least four of these changes", with a last row for the student's own idea. That's
    the rubric's top band.
  - The last page, after a page break, holds **Show it**: the checklist, the interview's question ("What was the
    hardest bug, and how did you find it?") with room to answer, a **Seen running by** line, and **How it's
    marked**. That's the student's version of t07's rubric, with its four rows in words a student can use, and the
    student circles a level in each. The challenge follows it, where it was before.
- **Topic 15's notes follow the rubric.** Each project's old "Look for" paragraph is now "Against the rubric", in
  four rows: It works, It's the student's own, It can be read, and It can be explained.
- **Project 10, Your Own** (`companion/proj10.md`) is a blank sheet for Shape D's term 3 and a club's project wall.
  It has the same parts, plus an "Idea agreed by" line. The student writes the idea, the smallest working version,
  what they'll need to look up, what could go wrong, and the four changes. Topic 15 has notes for agreeing an idea.
- `part3.md` says what every sheet has and where, and lists each project's language. `book.txt` has both new
  sheets.

### 2.6: errors

- t15's "all seven" now covers the ten projects, and says that Project 10 has no listing.
- **The Project 2 challenge's maths.** The old note said that a turn which divides into no multiple of 360 "never
  closes". Every whole-number turn closes, after 360 ÷ gcd(turn, 360) sides. The new note says so, and explains
  the spirals by the turn: 91 twists a square spiral, 170 makes a star of 36 spikes.
- **Project 5 was wrong about `ps`** (it wasn't in the critique). The sheet said that the ticker shows as two tasks,
  an `rc` and a `sleep`, and t15 said the `rc` waits for its `sleep` child. In fact `date` and `sleep` are bank
  programs, which `rc` runs inside its own task (section 7.5). So the ticker is one task, an `rc` in the state
  `sleep`, as a capture shows. The sheet's question, its question 2 and t15's answers are put right.
- **Project 6 promised HyBASIC pin words**, and HyBASIC has none. The row now says HyBASIC can write the pin files
  with `OPEN` and `PRINT #`, which a capture confirms.
- Project 6's box pointed at "the last line of this page" for a Hydra-less version. That's now a NOTE under the box.
- A slip in t15's Project 1 answer: "`65c02`, `65C02` and `65c02`" now reads "`65c02` and `65C02` both count".

### 2.9: work across lessons

- Projects 4, 5 and 6 typed their scripts into `/ram`, which a reset empties. They now keep them in `/sd/0/work`,
  as the other projects do. Project 4's transcript is captured again there. Project 4 says that its copy in `/bin`
  is lost at a reset, which question 3 is about. Project 5 says that its log in `/ram` is meant to go.
- Every plan says to keep work in `/sd/0/work`, to use **Save card** and **Load…** on a shared computer (section
  2.1), and, for a missed lesson, to carry on from the first milestone not yet ticked.

### Section 3: missing answers

In t15, each from a capture or a checked listing (new samples: `quizf.bas`, `sing.bas`, `backup`, `lights2`,
`down.s`, `sum.bas`, `crack.hl`):

- **Project 1's challenge:** a quiz from a file, with `question|answer` lines.
- **Project 3's challenge:** `play -o`, then HyBASIC plays the song in the background with `SHELL "play ... &"`, and
  prints a line of words every 2 seconds, one bar at `#tempo 120`.
- **Project 4's challenge:** `backup`. The Hydra has no `test`, so it hides `mkdir`'s error instead.
- **Project 6:** a model circuit, as a table of header pins, and the challenge's list-driven light, checked in the
  emulator through `/dev/gpio`.
- **Project 7:** the biggest X is 22, because 253 fits in a byte and 276 doesn't. `sum.bas` shows it, with C set
  from 23 on. There's also a HyForth version of "pass the number in", which counts down, so that it needs no
  storage.
- **Project 8's challenge:** an outline. On the bitmap, the star is rubbed out by drawing it again in colour 0.

## Decisions, and why

- **Numbering.** The hylang project is 9, and Your Own is 10. Projects 1 to 8 keep their numbers, because t01,
  t02, t05, t07, t08, the labs and the Passport cite them. The book's projects aren't in a strict order of
  difficulty, so I placed the new ones by level. Project 9 sits with 1 and 8, the other projects that follow a
  language's two labs. It goes after them because hylang's labs (18, 19) come after HyForth's and before
  HyBASIC's, and the language is the least familiar of the three. Your Own is last because it's the most open, and
  it asks for one project done first.
- **One figure of lessons** (the coordinator's ruling, after crs1's question 2). Projects 1, 2, 3, 8 and 9 plan for
  t02's lower figure, plus "one more for the challenge". Projects 4 to 7 have one figure already. Project 10 plans
  for four.
- **The rubric goes on the last page, not the first.** The first page is the work. The last page, after a page
  break, is the marking page: the checklist, the reflection, the witness line and the rubric, together. The plan's
  first row says to read "How it's marked" in lesson 1, so the rubric is still shared before the student starts
  (t07:54).
- **Project 9's subject.** Codes play to hylang's strength, text and lists (section 25.7's "to work on lists, words
  and text"). They stay within Chapter 21 and section 22.2. Their changes reach hashes and files, and their
  challenge is a real idea, frequency analysis.
- **The HyForth route loads a file**, and doesn't use `c,` a byte at a time. `as -b` lets the student write
  assembly language, as the HyBASIC route does. A routine made of relative branches, like `count.s`, runs wherever
  it's loaded. t15 warns that one with `jmp` or `jsr` to its own labels doesn't.

## Checks

- `check.js`: every block in `proj1.md` to `proj10.md` and `t15-projects.md` replays.
- `xref.js`: 1478 references, all good.
- The Companion and the guide build. I looked at each project sheet in the PDF's text, page by page, and at
  pictures of each sheet's HTML. Each sheet's last page holds Show it, the reflection, the witness line, the whole
  rubric and the challenge. No page holds only a stray box. Projects 7 and 8 start with a short first page,
  because their long listings stay whole. Project 8 did that before too.
- `numcheck.js` on t15 lists 22 numbers. Each is right, and each comes from the manual or from the sheet's own
  transcript, not from the transcript beside it in t15. They're reported because Project 7's and Project 9's notes
  now have transcripts, so numcheck reads each of those sections as one answer. They are: 73 and 71 (patches, 15.4),
  120 (tempo), 2.7 and 40 (the sheet's race), $2710, $10, $27, $0800 (27.17), 255, 76,800 (320 × 240), 65 and 90
  (character codes), 29, 127 (13.2) and 2,624 (`/rom/README`). They belong in `tools/numcheck-ok.txt`, which isn't
  in this branch's files.

## For the next branches (files that aren't mine)

- **t02:** the project table needs Project 9 (2 lessons, hylang, any Hydra, after Labs 18 and 19) and Project 10
  (4 lessons, any language). Project 7's row should read "HyBASIC or HyForth, and assembly", after "24, 25, and 21
  or 17". Shape C's weeks 11 to 14 should offer "1, 2, 8 or 9". Shape D's term 3 "major project of each student's
  choice" and Shape E's project wall can name Project 10.
- **t01:67 and t02:49** recommend Project 7 to students who may not have done HyBASIC. That's now fine with the
  HyForth route, and the text could say so.
- **t07, Projects:** it could say that every project sheet ends with the students' rubric and a "Seen running by"
  line.
- **educator/00-about.md:13** says "8 projects", and **REWORK.md:15** says "7 projects". Both should say 10.
- **The cards:** Project 9 uses `str-chars`, `char-code`, `code-char`, `alpha?`, `upper?` and `mod`. Card 5
  (hylang) has none of them, and they're worth adding. Card 4 lacks `sys` and `sys-ticks` for Project 7's HyForth
  route.
- **The Passport map** (step 7) can now point skills at Projects 9 and 10.
- **labtable.js** could read the project boxes too, since they now give one figure, and write t02's project table.
- **numcheck-ok.txt:** the 22 numbers above.

## Questions for you

1. **Your Own's length.** I've planned it at four lessons, with room on the sheet for four milestones. Shape D's
   term 3 could give it far more. Should Project 10's sheet stay at four lessons, with "agree more with your
   teacher", or have no figure at all?
2. **The rubric's self-assessment.** The sheet asks the student to circle a level in each row before the teacher
   marks it. Do you want that, or should the student's rubric be for reading only?
