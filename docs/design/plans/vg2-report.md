# vg2: the Course Guide's plain-English pass, second half

Branch `vg2`, from c5fd62e0. This is step 9 of the course critique (COURSE_CRITIQUE_2026-11.md, section 7), for
these files of the Educator's Course Guide: t10 to t18 (the build log's answers, the labs' answers, the projects,
the quiz, Shape F's tasks and the assessment kit) and print0 to print6 (the Pages to Copy). vg1 has 00-about, the
part pages and t01 to t09. I didn't touch the Companion.

## What changed, by file

- **t10, the build log.** The answers that were one long colon sentence are now short ones, and three of them are
  lists: the bad joints, the parts that must go the right way round, and what an inspection finds. Each answer now
  leads with what to look for ("U1's pin 8 should read +4.75 to +5.25 V"), not with a bare figure.
- **t11 to t14, the labs' answers.** The commonest fix was "Input: the serial port ...; Output: ..." and "Disk `0`
  is the SD card; `x` the ROM disk; ..." style answers, now full sentences, short lists or a small table (Lab 7's
  disks, Lab 10's device names, Lab 12's note numbers, Lab 15's balanced ternary). Answers to "What is X?"
  questions now name X ("A driver is a program that ..."), so a teacher reading the key alone knows which question
  it answers. Bracketed asides are sentences of their own. The register and debugger tables in Labs 24 and 26 say
  what each row means in a short sentence, not after a colon.
- **t15, the projects.** The rubric bullets were noun fragments ("*It's the student's own:* a picture that the
  student planned"). They now say what to look for in a clause ("the student planned the picture, rather than
  stumbled on it"). "**A worked change**: ..." and "**The challenge**: ..." labels are sentences. Project 3's MML is
  a small table. Project 7's "which language for which job" challenge leads with each job.
- **t16, the quiz.** Topic 7's 0-to-3 scale is a short list, and the tag table's four columns are explained one to
  a bullet. Answer cells that packed a list behind a colon ("Any three, one mark each: glasses on; the iron in its
  stand; ...") are short sentences. No question, mark, tag or paper changed: `quiztags.js` agrees.
- **t17, Shape F.** Appendix F's memory map is a table. The boot steps, the race's system calls and the essay's
  design decisions are lists. "The comparison: ..." and "Section 29.11: ..." openings are full sentences.
- **t18, the assessment kit.** Only the prose: the markbook's column notes, the notes under each grid, and the exit
  tickets' key, where semicolons and colons that joined two facts are full stops. The markbooks' headings and the
  slips are unchanged.
- **print0 to print6.** These were already short and plain, so the changes are small: the cover teacher's page and
  the consent letter's safety table have whole sentences where they had colon-joined instructions and fragments.
  Every field, write-in space and table column is as it was, and each one-page printable still builds on one page.

Every session block, listing, the comment before each, every answer number and every `**Challenge.**` label is
unchanged. A script compared each file's code blocks, HTML comments, tags, answer labels and headings with the base
after every edit, and no heading was reworded.

Word counts, outside code blocks: 30,821 before and 31,909 after, 3.5% more. t11 grew most, by 7%. The extra
words are the subjects, articles and verbs that the fragments were missing ("A prompt is the program's sign
...", "There's 4 KB less, with ..."). No information was cut. The built guide is 199 pages, against 195 from the
same base: the new lists and small tables take more height than the run-on sentences did. Topics 10, 11, 15 and 17
each run onto one more page. In Topic 17 the `lower.s` listing, which doesn't split, now leaves page 176 two-thirds
empty.

## The habits I found most

1. **"Label: fact" answers.** An answer that began with a bare value and a colon ("Two words: the date, and the
   time", "Empty after the `ls` that worked ..."), or that strung "X: this; Y: that" through a whole paragraph.
2. **Semicolon lists in prose and in cells**, where three or four facts shared one sentence with no verb ("Red, for
   4 seconds; red and amber together, for 1; green, for 4 ...").
3. **Noun-fragment rubric notes** in t15: "a routine of the student's own", "a comment on every line".
4. **Bracketed asides** in the middle or at the end of an answer: "(Note 81.)", "(the manual's section 16.4, where
   Figure 16-2 shows ...)", "(`x` cleared the breakpoint, so ...)".
5. **Answers that don't name their subject.** "A pile of numbers." is fine beside its question, but a teacher
   marking from the key alone needs "A stack is ..." more often than not. I added the subject where the question
   asked "What is ...?", and left the short answers short.

## Small fixes to the answers' prose

These aren't changes of fact, but each made an answer say what its transcript or its question already says.

- **t11, Lab 7, question 4** said "Any two of the four above", and the four just above it were the disks' mount
  points, not the members of `/bin`'s union. It now says "Any two of the four in step 7".
- **t13, Lab 16, step 1** said each line "is followed here by enough `drop`s to clear the stack". The transcript
  shows each line after the first *starting* with them, and the note now says so.
- **t13, Lab 18, step 4** uses "formal" without saying what it is. The answer now gives the manual's meaning
  (section 21.5: "the names its arguments will have").
- **t12, Lab 14, step 8.** A rewrapped line showed numcheck the year 2000, which a line-start had hidden from it
  before. `tools/numcheck-ok.txt` now lists it, with where the manual says it (04-building.md: "January 1, 2000
  every time you switch on").

## What I found but didn't change

- Nothing in these files is factually wrong that I could find. The critique's errors in 2.6 (47 programs, 1,955
  bytes, 671 KB, the iron's 350 °C, "all seven" projects, Lab 26's missing `x`, ROWS) were already fixed at the
  base.
- **t18's exit-ticket slips** copy each lab's "Before you go" question word for word. I left them alone, because
  they must match the Companion's sheets, and vc1 and vc2 may have reworded those. Whoever merges should check
  that each slip still matches its sheet's box.
- **Page growth.** If the guide's page count matters, the cheapest savings are t10's two new lists (about a third
  of a page, which would bring Topic 10 back to four pages) and t17's memory-map table.

## Checks

- `node manual/tools/check.js educator companion`: all 154 blocks replay, and none differs.
- `node manual/tools/xref.js`, `numcheck.js`, `quiztags.js` and `labtable.js --check`: all pass.
- `node manual/build.js educator` builds, 199 pages, with every one-page printable on one page. I read Topics 10,
  14 and 18 and the Pages to Copy in the PDF's text. I didn't commit the PDF.

## Questions for the user

None. The pass raised no question about teaching that the files don't settle.
