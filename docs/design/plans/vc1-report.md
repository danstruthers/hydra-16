# vc1: the Student Companion's plain-English pass, first half

Branch `vc1`, from 23d64098. This is step 9 of the course critique (COURSE_CRITIQUE_2026-11.md, section 7), for
these Companion files: 00-about, part1 to part5, Units 1 to 5, Labs 1 to 13, Cards 1 to 9, and z0, z1 and z2. vc2
has Labs 14 to 26 and the projects. I didn't touch the guide.

## What changed, by file

- **00-about, part1 to part5.** The fragments that opened Parts One, Four and Five ("A place to plan the build, sign
  off every part ...") are now whole sentences. The Part Two paragraph that packed the core, its extra steps and
  its questions into one colon sentence is now several short sentences. The save-your-work habit is now four steps,
  in order.
- **Units 1 to 5.** I split the colon and semicolon chains in the prose and in the "What to check" cells ("Pin 1 at
  the dot; no bridges between legs; every leg down on its pad" now reads "Pin 1 is at the dot. No solder bridges two
  legs. Every leg is down on its pad."). The fault chart's cells are questions or instructions now. I left the
  generated tables between their `<!-- generated -->` marks alone: `buildlog.js --update` changes nothing.
- **Labs 1 to 13.** "First, guess: ..." is now "First, guess. ..." in every lab. Bracketed asides are sentences of
  their own ("(Section 7.5 says.)" is now "Section 7.5 has the answer."). Each challenge that packed several orders
  into one sentence (Labs 5, 7, 9, 10 and 12) is now a set of steps. Words-to-know definitions no longer hang off a
  colon. Steps, their numbers, the questions and what they ask, the ticks, the write-in spaces and every box are as
  they were.
- **Cards 1 to 9.** Most cells were telegraphic lists joined by semicolons ("Show the program; run it; throw it
  away", "Its length; its first 3; its last 3; 3 from the 2nd"). They're now short phrases joined by "and" or "or",
  or two short sentences. Card 3's opening is three sentences instead of one. Card 2's `more` cell now says "Q and
  then RETURN", which is what the reference volume says.
- **z0, z1, z2.** Small changes only: z1's "A mistake you've written down, you'll only make once" is now in normal
  word order, and the Passport's opening is two sentences.

Word counts: 25,727 before and 26,138 after, 1.6% more. The extra words are the articles and verbs that the
fragments were missing. No information was cut.

## The habits I found most

1. **Semicolon lists in table cells**, on the cards most of all, where one cell named three or four things with no
   verb.
2. **"X: Y" sentences**, where a colon joined a label to its explanation: "First, guess: ...", "The kernel is the
   heart of HydraOS: it gives ...", "Fill in the table: read each disk's ...".
3. **Bracketed asides at the end of a step**: "(Section 14.5.)", "(Try leaving it off the end.)", "(The table in
   section 12.3 will tell you ...)".
4. **Challenges packed into one sentence** of several orders: "In one line: list ..., sort them backwards
   (`sort -r`), and show the first three (`head -3`)."

## Checks

- `node manual/tools/check.js educator companion`: 144 blocks, 0 differ. None of my files has a transcript.
- `node manual/tools/xref.js`: 1552 references, all good.
- `node manual/tools/numcheck.js` and `node manual/tools/labtable.js --check` both pass.
- `node manual/build.js companion` builds 209 pages, the same as before. 00-about is still one page. With
  `--split`, every card is still two pages (one sheet), z0 is one page, and z1 and z2 are three pages, as before.
  Card 6 went to three pages at first. I shortened its opening line and one cell, and it's two pages again.
- I didn't commit the built PDF or HTML.

## Left as it was, and why

- **The lab boxes' first sentences.** `labtable.js` copies the reading and the "You need ..." text into the guide's
  Topic 2 table, which crs7 is changing. So Lab 4's "(dip into 7.4 for the messages)" and Lab 11's "(the emulator
  has one)" keep their brackets. If they're reworded later, `labtable.js` must be run on the guide in the same
  branch.
- **Lab 4, question 3.** Its list of start-up events is still separated by semicolons. They're list items, and
  semicolons keep them clear.
- **The Passport's "switch a pin on and off (and light an LED with it)".** The brackets mark the LED as optional,
  and taking them out would change the skill.

## Facts I doubt

None. Every fact, figure, key, command and section number is unchanged. The one place I checked against the
manual was Card 2's `more` cell: the manual (06-first-steps.md) and the reference volume (r2-commands-e.md) both
say Q and then RETURN.

## Questions for the user

None.
