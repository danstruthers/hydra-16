# crs3: a plan for every course shape

Branch `crs3`, from `08fa9636`, with crs2 (`b6f98193`) merged in. Steps 3 and 4 of the plan of work in
`COURSE_CRITIQUE_2026-11.md`, section 7. Findings are numbered as the critique numbers them.

## What changed

### Step 3: the plans (2.1 to 2.4, 2.9, 2.10)

All in Topic 2 (`manual/educator/t02-shapes.md`), which grew from 170 lines to about 650.

- **The pieces.** Topic 2 now says the user's rule once: every lab's core is one lesson, and seventeen labs have
  extra steps for a second. The projects table takes its figures from the project boxes: Projects 9 (Secret
  Codes, hylang) and 10 (Your Own) are in it, and Project 7 shows both routes. Totals: 26 lessons of lab cores, 43
  with every extra, and 25 for the ten projects, or 30 with the challenges.
- **Choosing a shape** (2.10): a one-page table of all six, with time, ages, hardware, labs, projects and "does it
  fit?". The "If you have" table is kept, and Shape B is now "a quarter", not "a half-term" (2.3).
- **Where the Passport's skills are earned**: a table from all 44 skills to the lab, unit or project that earns
  each. The shapes cite skills as "Using 3" (the third under "Using the Hydra").
- **Each shape on its own pages**, each starting on a new page: A, B, C, E and F on two pages each, and D on three
  (the plan, the build's choices, and its record). Each has:
  - a grid that adds up to its time, by session or by week, with the extras and the projects placed;
  - five or six outcomes, and the Passport skills;
  - an assessment calendar: when, what, how (the Passport, Topic 7's rubric and interview, the build log, the quiz);
  - a quiz paper as a list of Topic 16's question numbers;
  - a materials list for a class of 24 (Shape E: a club of up to 16; Shape F: a section of 24).
- **Shape-specific pieces the critique asked for:**
  - A: the 75-minute session (15 minutes of reading in the room, the core, 10 minutes spare); one project each in
    three sessions (it was three projects "begun"); a six-step script for the Lab 4 demonstration; Lab 7 added.
  - B: Project 4 in two whole lessons (it had one and a half for Project 1 or 4); the full reading column; Lab 9 no
    longer split; a mark scheme for Topic 7's practical, with a replayed transcript for task 5. The answers to
    tasks 2 and 4 (3 lines, 46 programs) were checked in the emulator.
  - C: a week-by-week grid with two columns, two lessons a week (36) and the third lesson (54); the taster
    lesson's plan; turns at one real Hydra; a start-of-course check; Project 9 as the hylang student's project.
  - D: a 36-week grid with workshop, taught-lesson and own-work columns, Projects 10 and 6 placed, three quiz
    papers.
  - E: routes by age (First steps, Makers, Systems, Programmers), badges and sign-offs, a newcomer's path,
    staffing, the project wall with Project 10.
  - F: its own tasks in a new Topic 17 (step 4, below).
- **Fitting your timetable** (2.3): the lesson at 45, 50, 60 and 90 minutes and three hours; which labs pair in a
  90-minute block; worked examples: Shape B on 45-minute periods, Shape C on 60-minute periods, Shape B on 22
  blocks every other day (a full block-by-block table), Shape B in a UK half-term, a 36-week year (Shape D as two
  semesters, and Shape C over a year without a build), a 12-week college term, a UK term, and a five-step check for
  any plan.
- **00-about.md** says 10 projects, and has a paragraph pointing to Topic 2's plans. **part1.md** says what Topic
  2 now holds.

### Step 4: Shape D's build, and Shape F

- **Topic 6, "A board for each group"** (2.2): the rotation Topic 4 promises. One adult can supervise eight
  soldering, so four boards are at the bench at once, two from each group. A board needs about 26 shifts of 45
  minutes: t06's twelve 90-minute sessions, plus the changeovers. A table gives the weeks for one or two adults,
  with and without a bench lesson (26, 17, 13, 11 weeks). Then a week's chart, who goes to the bench (pairs turn
  about so all three do every job), the changeover at half time, own work, the teacher's eight-fold jobs, boards
  drifting apart, and a log per board with initials. Session 1 no longer has the surface-mount chips both done
  before it and in it (4).
- **Topic 3** gets a checklist of what each lab and project needs ready and what to try first (2.10's
  "preparation buried in prose"), and the Companion's printing by part. Its "a term" for a board per group is now
  "11 to 26 weeks".
- **Topic 17, The University Laboratory's Own Tasks** (new, after Topic 16; in book.txt and part3.md). For each of
  Shape F's own tasks: the task, notes, a model answer, and a rubric for the lab reports and one for the essay.
  Transcripts, all replayed by check.js:
  - a task's `/proc` files, with the map of its 64K;
  - **the time slice, measured**: a HyForth loop counts jumps in the tick count, alone and beside one and two busy
    HyBASIC programs. It shows a round robin with a slice of one tick (227, 458 and 687 ticks; 0, 229 and 229
    gaps), which agrees with `base/kernel/irq.s` and `sched.s`;
  - per-task namespaces, with `ns 2` against `ns`;
  - a filter in assembly by the system calls alone: `manual/educator/samples/lower.s`, assembled and run, and
    checked against its listing.
- **Shape F's order** is fixed: session 3 reads the race in C (`race.c`), and writing it in assembly moves to an
  optional session 7, after Lab 25. An optional session 8 is the essay's presentations. Six sessions fill a 12-week
  term at one a fortnight, or eight weekly sessions fill an 8- to 10-week term ("six sessions don't fill a term").

## What I decided, and why

- **The plans live in Topic 2, not new topics.** Every cross-reference in both books already says "Topic 2" for the
  shapes, and Topic 2 is where a teacher looks. New topics after Topic 2 would renumber fourteen topics; topics at
  the end would put the plans after the answers. A page break before each shape gives the "page or two to copy".
  Shape F's answers are answers, so they went to Part Three as Topic 17.
- **Projects are planned at their own figure**, and the challenge lesson is an extra, like a lab's extras.
- **Shape A does one project per student**, not three begun. Three 75-minute sessions are 4.5 lessons, enough for
  any of Projects 1, 3 and 4 with its challenge.
- **Shape B's project is Project 4.** It's the one that fits 18 lessons and uses what the unit taught. Project 1 is
  offered with its cost (two lessons, and where to take them from).
- **Shape C at two a week has no slack**, and says so, with what to cut first. Its third-lesson column has two
  catch-up lessons on purpose.
- **Shape D's taught lesson brings a new lab core every week**, and the extras and projects go into own-work time,
  because during the build the teacher is at the benches.
- **The Passport map in Topic 2** is the minimum the plans need. Step 7's fuller map (on the Passport itself) can
  replace it.
- **Rendering the PDF.** No PDF renderer is installed here, so I checked page breaks with `pdftotext -layout`, and
  looked at each shape's HTML, which the PDF is printed from, in Edge.

## Shapes that still don't fit, said plainly in the book

- **Shape D's build with one adult.** With a board for each group of three, the build runs to about week 19, and
  the faults to week 22: term 2, not term 1. The book gives three choices (accept it, a second adult, fewer boards),
  and with only one lesson a week it says to find the second adult.
- **Shape B with Project 1** needs two more lessons than nine weeks hold.
- **Shape C at two lessons a week** fits, with no lesson spare.

## Left for later, and for other branches

- **crs4 (the sheets, t05, t07, labtable.js):**
  - The core/extra split matters to the plans. As the breaks stand on my base, several labs' main ideas are after
    the break: Lab 6's scripts, Lab 17's loops, Lab 21's arrays and `SUB`s, Lab 26's debugger, Lab 14's Part B.
    The plans assume a project may lean on its labs' extras, and say so. If crs4 moves the main idea into each
    core, the plans need no change.
  - labtable.js could generate t02's projects table from the project boxes (crs2's suggestion). Its rows would
    match what I wrote by hand.
  - t04:55-58 says "changing over at half time": Topic 6's rotation does exactly that.
  - Topic 7's build table could use the "initial each row" rule Topic 6 now gives.
- **Topic 16 (the quiz, step 7):** Set 1's question 10 says T is chosen by a register "which only the kernel
  changes". That's true of HydraOS's own programs (the build checks it), but nothing in the hardware stops a
  program writing T at $FFF0 (`docs/design/reimplementation-from-scratch.md`, P10). Topic 17 notes it. The answer
  might say "which only the kernel changes, by HydraOS's rules".
- **The Companion (step 5 and 8):** Unit 1's plan has 10 sessions, Unit 2 says "about ten", and Topic 6 says
  twelve. The Companion has no unit for the SD card reader; Shape D sends students to section 14.2.
- **Shape F, session 7:** its answer is a marking list against `race.c`, not a worked assembly listing. A tested
  listing would be a good addition.
- **Not done here:** templates (2.8), a model project lesson and a 90-minute bench session plan (section 3),
  standards mappings.

## Questions for you

1. **Shape D with one adult.** With a board for each group, one adult can't finish the build in term 1: it ends
   about week 19, with faults to week 22. Should Shape D's plan assume a second adult who can solder (the build
   ends in week 13), or keep one adult and the later finish, as written now?
2. **Shape B's project.** I made Project 4 the unit's project because it fits. Project 1, the quiz, is the one
   12-year-olds enjoy more, but it costs two lessons. Would you rather Shape B dropped Lab 9 and Lab 6's extras to
   make room for Project 1?
3. **Shape C at two lessons a week** has no lesson spare. Is that acceptable, or should it drop to two projects
   (the language project and Project 7) to leave three lessons spare?
