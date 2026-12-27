# crs8: the Companion at full size, hidden commands in Set 7, the build rubric for students

Branch `crs8`, from `0aa05ea5`, with `reborn-commands` merged in at `1275356b` (the SD card's figures in Set 7's
question 6, t11, t12 and the manual) before the PDFs were built. This branch carries out the user's three decisions
of 2026-11-29, which answer crs6's question 1 and crs7's questions 1 and 2, and crs7's suggestion of a student's
build rubric. Findings are numbered as `COURSE_CRITIQUE_2026-11.md` numbers them: 2.8 (printing and whole sheets),
2.4 and section 3 (the build's assessment).

## What changed

### 1. The Companion at full size (2.8)

`companion/book.css` no longer sets `zoom: 0.8412`. The Companion prints at the manual's own type sizes (10.5pt
text, 9.3pt tables, 8.8pt code) and margins, as `manual/book.css` sets them. Then every piece was laid out again,
with layout first:

- **The cards** each keep one sheet. Each card has a named page of its own with narrower margins (0.5in and 0.6in),
  found by its title, with the running head that `build.js` would give it. The opener puts "CARD 6" and the title
  on one line. Rows, code and paragraphs are set closer, and a card's empty cells aren't write-in boxes. Card 6
  shows its two decision examples side by side (`<div class="pair">`). Card 8's folded hex table reads as before.
- **How to Use This Companion** and **What I Know Now** each keep one page. Both are now in `#! one-page:`, so they
  get the closer one-page style. What I Know Now's drawing boxes are 1.65in high, which is the size its 2in boxes
  printed at 84%. Its rating rows are 16pt high, for one digit each.
- **Labs.** Every lab now has a `<div class="keep">` round "Check yourself" and its challenge, as crs6 gave Labs 6
  and 18. At full size Labs 1, 2 and 8 had left the challenge alone on a page.
- **Projects.** A project's listing may now run over a page, with at least four lines each side, as a long listing
  does in the manual. Before, the starting point and its listing jumped to page 2 and left half of page 1 empty.
  Project 2's screenshot prints at 70% width. Project 7's challenge sits on the page before "Show it", where there
  was room, rather than alone on a page after it.
- **Unit 5's** hardware-test results table is kept whole, and not split across two pages.
- **The Skills Passport's** rows are 22pt high, as they printed at 84%, so it keeps three pages.
- **Book-wide rules** in `companion/book.css`:
  - A question stays with its writing lines.
  - A heading's first block no longer keeps with the next heading. `manual/book.css` keeps a heading's first
    paragraph or code block with what follows it. Where that is the next heading, the chain pushed that heading to
    a page's foot (Card 5's "Lists" did this), so the rule is turned off there.

Two rules that didn't work were taken out again: `break-before` and `break-after` on a heading and its table. Chrome
doesn't honour either before a table.

**Words trimmed** (only in How to Use This Companion, which layout alone couldn't fit on its page):
- Part Four's paragraph loses "There are cards for the keys, the commands, each language, the processor's
  instructions and the devices." Part Four's own page and the contents list the cards.
- Part Three's "get going, and then make your own" became "get going and make your own".

No other words in the Companion changed, except the new rubric in Unit 1.

**Page counts, before (84%) and after (100%).** "+n" is the ruled notes page that `#! recto` adds. With it, every
piece still starts on a right-hand page.

| Piece | Before | After | Piece | Before | After | Piece | Before | After |
|---|---|---|---|---|---|---|---|---|
| How to Use | 1 | 1 | Lab 10 | 3+n | 4 | Lab 26 | 4 | 5+n |
| Unit 1 | 4 | 6 | Lab 11 | 3+n | 4 | Project 1 | 3+n | 4 |
| Unit 2 | 5+n | 6 | Lab 12 | 3+n | 4 | Project 2 | 4 | 4 |
| Unit 3 | 4 | 5+n | Lab 13 | 3+n | 4 | Project 3 | 3+n | 4 |
| Unit 4 | 2 | 2 | Lab 14 | 4 | 4 | Project 4 | 3+n | 4 |
| Unit 5 | 4 | 5+n | Lab 15 | 3+n | 4 | Project 5 | 3+n | 4 |
| Lab 1 | 3+n | 4 | Lab 16 | 3+n | 4 | Project 6 | 4 | 4 |
| Lab 2 | 3+n | 4 | Lab 17 | 3+n | 4 | Project 7 | 5+n | 5+n |
| Lab 3 | 4 | 4 | Lab 18 | 4 | 4 | Project 8 | 4 | 5+n |
| Lab 4 | 3+n | 4 | Lab 19 | 4 | 5+n | Project 9 | 4 | 4 |
| Lab 5 | 3+n | 4 | Lab 20 | 4 | 4 | Project 10 | 3+n | 4 |
| Lab 6 | 4 | 4 | Lab 21 | 4 | 5+n | Cards 1 to 9 | 2 each | 2 each |
| Lab 7 | 3+n | 4 | Lab 22 | 3+n | 4 | What I Know Now | 1 | 1 |
| Lab 8 | 3+n | 4 | Lab 23 | 4 | 5+n | The Logbook | 3 | 3 |
| Lab 9 | 3+n | 4 | Lab 24 | 4 | 5+n | The Passport | 3 | 3 |
| | | | Lab 25 | 4 | 4 | | | |

**The whole Companion: 209 pages before, 227 after.** Nine pieces take one more sheet of paper than before: Units
1, 3 and 5, Labs 19, 21, 23, 24 and 26, and Project 8. Each runs onto its fifth page by 40 to 65% of a page, not a
line or two, so I didn't trim them. Unit 1's sixth page is the new rubric. Every other piece takes the same number
of sheets.

### 2. Set 7 questions that hide the command (Topic 16)

Four questions now test working out what was typed from what the Hydra printed. Each is marked "*The paper shows
the output alone.*", with the line the paper prints in its place. The guide's transcript stays whole, and
`check.js` replays it unchanged.

| Q | The paper prints | In place of | Marks |
|---|---|---|---|
| 7.2 | `/> ______` | `/> ps` | 3, as before: "which task is the shell" now sits inside the CTRL-C mark |
| 7.4 | `/> ______` | `/> echo two >/ram/n.txt` | 2, as before: the blank is the line that lost `one` |
| 7.9 | `> ______` | `> 50 PRINT T` | 3, as before: "how did the student put it right" is now the blank |
| 7.10 | `db> ______` | `db> d main 9` | 3 → 4: a mark for the command (`d 0830 9` too, not `d main`, which lists 12) |

- **Topic 16.** Set 7's opening says how such a paper is made. The set has 30 marks: 27 for a student of two
  languages, and 24 for one. 7.10's tag row says 4 marks, and the paragraph under the table names the four.
- **Topic 2.** The note on quiz papers says that four Set 7 questions leave a typed line blank. Shape C's second
  paper is 44 marks, and Shape D's third is 22. Their times still fit two minutes for every three marks.
- **Topic 18.** The markbook headings are "Paper 2 (44)" and "Term 3 quiz (22)".
- `quiztags.js` and `numcheck.js` pass.
- I didn't hide a command in question 6, so the coordinator's wording for it stands.

### 3. A 1 in care and safety lets a student solder (Topics 4 and 7)

crs7's rubric stands. Topic 7 now says it under the rubric: "Only a 0 in care and safety is a fail. A student with
a 1 needed a reminder about a rule that matters, and has kept it since. They still solder. Topic 4 says the same."
Topic 4 says the same under its wall rules. Remind the student once. If they keep the rule, they go on soldering,
and that's a 1. A rule broken again, or anyone put at risk, takes them off the bench: a 0, and a fail.

### The build rubric for students (section 3; crs7's suggestion)

Unit 1 ends with **How your build is marked**, kept whole on its last page. It has Topic 7's five rows in a
student's words, with the levels 3 to 0 to circle, as each project's "How it's marked" does. Like Topic 7, it says
that a board that works the first time is marked on the practice board's repairs. Topic 7 points to it.

### The split PDFs

`.gitignore` no longer lists `manual/companion/split/` and `manual/educator/split/`. Both folders are committed, in
the last commit. That's 53 Companion pieces (10.7 MB) and 7 guide pages (0.8 MB). Every piece's page count matches
its piece in the book, without the notes pages.

## Decisions, and why

- **Card margins, not smaller type.** The user asked for the manual's sizes. A card is a sheet to keep by the
  keyboard, so narrower margins cost nothing. The named page per card is found by the card's title, because
  `build.js` names a chapter's page by its place in `book.txt`, and that can change.
- **Listings may split in projects only.** In a lab, a code block is a step's example, and short. In a project, the
  starting listing is long, and keeping it whole left half a page blank.
- **Five-page labs keep their fifth page.** Getting any of them back to four needed a third to two thirds of a
  page. That's trimming the questions or the writing space, which the brief puts last.
- **Pages before "Show it"** in Projects 3, 4, 5 and 10 are short (8 to 33%), because "Show it" starts its own page
  (crs2's design). Project 3's holds only "Write your own tune here" and its six lines. I left them, as crs6 did.
- **Marks for the hidden lines.** Only 7.10 gained a mark. The other three fold the typed line into a part they
  already asked, so most papers keep their totals, and only two papers change.

## Checks

- `check.js educator companion`: 154 blocks, 0 differ (after the merge).
- `xref.js`: 1,561 references, all good.
- `numcheck.js`, `labtable.js --check` and `quiztags.js` pass.
- Both books build. The Companion has 227 pages (209 before). The guide has 201 (199 before): Topic 16 grew by a
  page, and Topic 4 by a page.
- `--split` for both books: How to Use (in the book), What I Know Now and the guide's six one-page printables are
  one page each.
- **Page by page** (`pdftotext -layout`, and a script that reads each piece's first page from the contents):
  - Every unit, lab, project, card and record page starts on an odd page.
  - No heading is left at a page's foot. The headings in the last three lines of a page are each followed by a
    question and its writing lines.
- I also looked at the pages as pictures: the cards, the opening, What I Know Now, the passport, the projects and
  Unit 1's rubric.

## For other branches (files that aren't mine)

- **The paper figures are out of date.**
  - `print0-pages.md` says "a lab sheet is three or four pages ... about 210 pages, or 105 sheets".
  - `t03-room.md`'s Printing says "209 pages: the build log 19, the labs 88 at three or four pages each ...".
  - `t02-shapes.md`, Shape A, says "about 50 pages each".

  Now the Companion is 227 pages, which is 114 sheets. The build log is pages 9 to 34 (26 pages with its notes). A
  lab is 4 pages, or 6 for Labs 19, 21, 23, 24 and 26. The labs come to 114 pages, the projects 44 and the cards 18.
- **Topic 4 runs onto a fourth page** for its last two bullets, "Pride" and "One expert". The three lines I added
  caused it. The guide's layout isn't mine. A keep, or a tighter "When something happens" table, would pull it back.
- **`manual/book.css`.** Its rule that keeps a heading's first block with what follows can push the next heading
  to a page's foot. That happens in any book where a heading's only content is one paragraph or code block. The
  companion's fix could move there. It would change the manual's layout, so I left it.
- **Chrome ignores `break-after: avoid` before a table.** A heading over a table is kept only by the rule above, or
  a `keep`.

## Questions for you

1. **The five-page labs.** Labs 19, 21, 23, 24 and 26 are now three sheets each, not two. Is that all right, or would
   you rather lose some writing space, or move their extra steps' questions to a separate sheet, to keep two?
