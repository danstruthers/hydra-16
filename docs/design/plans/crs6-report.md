# crs6: templates, cards and printing

Branch `crs6`, from `222d5eb2`. Step 8 of the plan of work in `COURSE_CRITIQUE_2026-11.md`, section 7: finding 2.8,
and section 3's gaps in the cards and printables. Findings are numbered as the critique numbers them.

## What changed

### 2.8: the one-page printables

A new **Part Four, Pages to Copy**, at the end of the guide (`educator/part4.md`, `print0-pages.md` to
`print6-catch-up.md`, in `book.txt`):

| Page | What it is |
|---|---|
| The Pages to Copy | Every page in both books meant for copying, who it's for, where it is and when it's used. Then how to print one piece alone, and how much paper the Companion takes. Two pages |
| A Course Plan | A blank grid in Topic 2's form: week, dates, lessons 1 to 3, "Read before" and "Marked or checked", for 18 weeks (two copies make a year). The sums of Topic 2's "A check for any plan" are at its foot |
| A Letter Home | What the course does, that the emulator is one file with nothing to buy or install, the save-and-load routine for home, what to bring, and lines for the dates, the marking and the showcase |
| Permission to Solder | Topic 4's hazards and what's done about each, in a family's words: 370 °C lead-free, glasses, extraction, no food, 1 adult to 8, an adult doing the surface-mount chips and first power-up for 12- and 13-year-olds, and the other jobs for a student who doesn't solder (Topic 8). A reply slip to cut off, with asthma asked about |
| Materials and Bookings | Rooms, computers and people, then everything a lab or a build needs, from Topics 2 and 3, each with "ordered" and "in place" boxes and a "how many" column |
| A Lesson for a Cover Teacher | Lab 9 (the manual allowed, the teacher not), another lab's core, or catch-up. How to start, load the card, help without knowing the Hydra, save, and collect the exit tickets. No soldering |
| Catching Up | Two slips to a page: load the card, `mkdir /sd/0/work`, the reading, the lab's core, the project's next milestone, a file from an earlier lab, and a sign-off |

The index also lists, by name, **the markbook** and **the exit-ticket page** (crs5's), Topic 2's shape plans,
Topic 4's wall rules, and the Companion's units, labs, projects, cards and record pages.

For the Companion, **What I Know Now** (`companion/z0-know-now.md`), section 3's pre-check and post-check. It opens
Part Five. Thirteen "I can" lines, from the course outcomes (Topic 1) and the Passport's sections, are each rated
0 to 3 in the first lesson and again at the end, in two columns of one page. Then the student draws what's inside a
computer, twice, side by side, and says what they'd like to make and what surprised them.

**Where they live, and why.** At the end of the guide, as a part of their own:
- Nothing is renumbered. The topics keep their numbers, which both books cite.
- The guide keeps its order: plan, teach, answers. The pages to copy are the last thing a teacher reaches for,
  and a part of their own is easy to find from the contents and to copy as a block.
- They're unnumbered pages, not Topics. A copy carries no chapter opener and no running head, only the form.
- The pre-check is the students', and they write on it twice, so it lives in the Companion, by the Logbook and the
  Passport.

### Card 9, and the cards completed (section 3)

**Card 9, Devices as Files** (`companion/card9.md`, in `book.txt` and `part4.md`). On one sheet:
- where each device file is;
- `sndctl`'s orders, and `play`;
- MML, with a score;
- `vid/ctl` and `draw`, with the sixteen colours;
- the pins;
- the windows, the clock, `/proc` and `/env`.

Each is given with its section, from Chapters 12 to 17.

**Every card was checked** against the labs, the projects and the manual, with a script that lists every command
typed at a prompt and every word in a sheet's code that its card lacks. Added:

| Card | Added | For |
|---|---|---|
| 1 | <kbd>CTRL</kbd>-<kbd>A</kbd> <kbd>S</kbd>, <kbd>B</kbd> and <kbd>H</kbd> | Lab 2's challenge |
| 2 | `fsck`, `mods`, `new-window`, `ns`; a pointer to Card 9 | Labs 4, 7, 8, 11 |
| 3 | `newns`; `while(~ 1 1)` for a loop that runs for ever | Lab 6; Lab 14, Projects 5 and 6 |
| 4 | The turtle words; `create` and `allot`; `>r r@ r>`; the file words; `sys-ticks` and `sys`; `begin ... again` | Projects 2 and 7 (crs2's gap) |
| 5 | `snd`, `thd`, `any?`, `eval`; the character words; `args`, `load`, the file words, `sh`, `sh-out` | Labs 19, 22; Project 9 (crs2's gap) |
| 6 | `SPACE$`, `STRING$`; `CLS`, `LOCATE`, `COLOR`, `INKEY$`, `TIMER`, `SLEEP`, `BEEP`; `OPEN` and its friends, `SHELL`; `ASM`, `CALL ASM`, `RREG` | Projects 1, 3, 6, 7, 8 (the critique's list) |
| 7 | The tools as a table, with `as -b` and `dis -l`; every debugger command, with `d`, `l`, `w`, `x` and `u` | Lab 26, Project 7 |

**A fact that was wrong:** Card 4 called HyForth's unfinished-definition prompt "a prompt of spaces". Section
19.15 says it's a tab, with no `/>`, and Card 1 agreed. Spaces are hylang's (Card 5, section 21.13). It's fixed (the
critique's section 4).

The cards are set a little tighter (a smaller opener, closer rows: `section.card` in `companion/book.css`), so
that each of the nine is still one sheet, two pages. Card 8's hex table is folded into two halves (below).

### Sheets laid out to whole pages

- **Each piece starts on a right-hand page.** A new book.txt line, `#! recto: yes`, is on for the Companion.
  `build.js` reads pass 1's pages. Where a unit, lab, project, card or record page would start on an even page,
  it puts a page of ruled **Notes** after the sheet before it, or a blank page after a part page. The contents'
  page numbers move to match. A double-sided copy of the whole Companion now comes apart into whole sheets. Every
  lab is two sheets, and every card one.
- **"Check yourself" kept whole.** Its rule (commit `10d19e3c`) never worked. A later rule of the same weight,
  `section.chapter table { break-inside: auto }`, overrode it. That rule did nothing else, so it's gone.
- **A step stays with its code.** A step's words were left at the foot of a page, with its code block on the next
  (Labs 11, 14 and 21). Now they move together.
- **No page holds only a challenge.** Labs 6 and 18 ended with a page that held only the challenge. A
  `<div class="keep">` round "Check yourself" and the challenge (page-layout markup only) keeps them on one page.
- No words in a sheet were changed. I found no sentence broken across a page for no reason. The breaks fall between
  steps, between questions, or between a table and the next step.

**What I found: the Companion printed at 84%.** Card 8's 17-column hex table was wider than the page, so the
browser shrank every page of the book to fit, and it always had. A split piece without Card 8 printed at 100%,
and laid out differently. The table is now folded into two halves of eight rows. The Companion's stylesheet sets
the 84% itself (`zoom`), with margins that print as the manual's 0.9 and 0.85 inches, so the book and every
piece lay out alike. Pages break where they did before, within a percent. See question 1.

### A PDF for each piece

`node manual/build.js companion --split` writes a PDF of each unit, lab, project, card and record page into
`manual/companion/split/`. `node manual/build.js educator --split` does the same for the guide's pages to copy, in
`manual/educator/split/`.
- Each piece's pages are numbered from 1, under the book's running heads.
- The pieces print four at a time. The Companion's 53 take about a minute and a half.
- Names after `--split` choose some pieces: `--split lab05 card*`.
- `#! split:` in book.txt says which files get one.
- `#! one-page:` names the files that must fit one page. The build fails if one doesn't, so the printables'
  one-page rule is checked every time. All seven pass (the guide's six and What I Know Now).

Both folders are in `.gitignore`. **Sizes:** the Companion's 53 PDFs come to 10.7 MB, from 66 KB (the Logbook) to
261 KB (Unit 2), and about 200 KB for a lab. The guide's 7 come to 0.8 MB. The whole Companion's PDF is 7.1 MB. The
pieces take half as much again as the book, because each one carries its own copy of the fonts.

### companion/00-about.md

Part Two's paragraph now says that every lab has a core for one lesson (the steps up to EXTRA STEPS, and the
questions not marked Extra), and that most have extra steps for a second. "Good habits" gives the SAVE YOUR WORK
routine: keep work in `/sd/0/work`, not `/ram`, and `mkdir /sd/0/work` makes it. On the web emulator, **Save card**
in Setup at the end of every lesson, and **Load…** and **Power cycle with these** at the start of the next. Part
Four now mentions the devices, and Part Five the new page. The opening still fits its one page.

## Checks

- `check.js educator companion`: 144 blocks, 0 differ. `xref.js`: 1,551 references, all good.
  `labtable.js --check` passes.
- Both books build: the Companion is 207 pages (it was 175), and the guide 168 (it was 159). The manual and the
  reference volume still build (`--html`).
- Page by page, from `pdftotext -layout`, and with a script that finds how far down each page the text goes:
  - Every unit, lab, project, card and record page of the Companion starts on an odd page.
  - Every page of the guide's Part Four starts on a new page.
  - Each one-page printable is one page, in the book and as its own PDF.
  - No notes page runs over.
  - No sheet ends with a page of a few lines.

## Decisions, and why

- **Right-hand starts, with a notes page, not a blank one.** The critique asks for whole sheets that start on odd
  pages. Chrome ignores `break-before: right`, so the build puts the pages in itself. A ruled notes page on the back
  of a sheet is more use to a student than a blank one. After a part page, the page stays blank.
- **The 84% kept.** It's how every sheet was laid out and checked by crs2 and crs4. At 100% every sheet would grow by
  a fifth and need laying out again.
- **Lab 22's jobs aren't on the cards.** Lab 22 asks students to find each job in their language's chapter. The cards
  carry the words that the projects use. For the rest, Card 5 points to Chapter 22, and the headings on Cards 4 and 6
  give their sections. crs4's question 2 about Lab 22's hint table is still open.
- **The cards stay one sheet each.** Where a card was full, rows were merged (Card 6's two-column error table) rather
  than a second sheet added.

## Left for others (files that aren't mine)

- **t03 and t02, the printing figures.** t03's "The whole Companion is 166 pages: ... the labs about 80 (three pages
  each) ... the cards 17", and t02's Shape B "about 36 pages" for 12 labs and "about 50 pages each", and Shape D's
  "166 pages", are out of date. Now it's 207 pages. A lab is 3 or 4 pages, 4 in the book with its notes page, and the
  cards are 18. They could cite "The Pages to Copy" instead.
- **crs5:** the index names "the markbook" and "the exit-ticket page", with "Topic 7" as where they are. If they go
  elsewhere, change that column. If they're one page each, they could join Part Four as `print7` and `print8`, and
  join `#! one-page:` in the guide's book.txt.
- **educator/00-about.md** could add one line after "To plan a course, start at Topic 2": "Part Four has the pages
  to copy: a blank plan, letters home, a materials list, a cover lesson and catch-up slips."
- **The manual prints at 85%,** for the same reason the Companion did: something in it is wider than the page. It
  isn't one of my files. Its print scale could be set the same way, after the wide element is found.
- **Short pages before "Show it".** Projects 2, 3, 6, 7 and 9 have a page of 15 to 48% before the page break that
  starts their marking page (crs2's design). Project 9's is a single question. Moving the break would change crs2's
  layout, so it stays.
- **The build log** (crs5's): Units 3 and 4 end on pages of about 20%.
- **The Logbook's 30 rows** (section 3) aren't changed.

## Other files touched

- `.gitignore`: the two split folders.
- `companion/part4.md` and `part5.md`: Card 9 and What I Know Now are added to their lists.
- `companion/lab06.md` and `lab18.md`: the `keep` markup only.

## Questions for you

1. **The Companion's size.** It prints at 84% of the manual's type. That's 8.8-point text and 7.4-point code. It
   has always printed at that size, without anyone choosing it. Keep it, or print at 100%? At 100%, every sheet
   would grow by about a fifth, labs to four or five pages, and every sheet would need laying out again.
2. **Commit the split PDFs?** They're 53 files for the Companion (10.7 MB) and 7 for the guide (0.8 MB), made again by
   one command. I'd leave them out of git and attach them to a release, or let teachers make them.
