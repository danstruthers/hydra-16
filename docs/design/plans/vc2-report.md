# vc2: the plain-English pass over Labs 14 to 26 and Projects 1 to 10

Branch `vc2`, from `23d64098`. The critique's step 9 (docs/design/plans/COURSE_CRITIQUE_2026-11.md, section 6),
over the Student Companion's later lab sheets and all ten project sheets. The guide wasn't touched.

## What changed, by file

Every sheet keeps its structure exactly. A script compared each file with its base version and confirmed that
none of these changed: the fenced blocks (listings, session blocks and the `text` blocks of commands), the HTML
comments, every `<div>` and `<p class="fields">` line, every heading, the step numbers, the box labels, and the
counts of ☐, ✎, ★, ⚠ and **Extra**. The numbers, code words and section references in the prose are the same sets
as before. The "THIS LAB:" and "THIS PROJECT:" boxes' first sentences are word for word as they were.

- **Labs 14 to 19** (commit 9186e785). The section pointers in brackets became their own sentences ("The table in
  section 17.1 tells you"). Steps that were joined with colons were split. Lab 18's "Words to know" now defines
  **formal** on its own, and step 4 asks "Which part is its formal, and which is its body?" in place of "Its
  formal? Its body?" (critique section 6, lab18.md:52). The challenges of Labs 18 and 19, which compared with a
  HyForth lab, now say "If you did Lab 16 / Lab 17" (critique section 4, "Sheets assume another language").
- **Labs 20 to 26** (commit cb51b4e8, and the report's commit for Lab 26 step 8). Step openings with no verb
  ("Variables.", "A program.", "Strings.", "The race (section 25.6).") became sentences. Lab 21's Question 1 and
  Lab 23's Question 5 were reworded. Lab 23's Question 5 is now a short list of its three jobs. Lab 26 now says what
  `line+B` means, why the byte is at $0845, and that `x` clears the breakpoint so that `c` runs to the end. These
  are taken from Chapter 29 (29-debugger.md:113, 232, 247). This answers the part of critique section 5 that said
  these were given "without saying why".
- **Projects 1 to 10** (commit cf260e6a). The shared paragraph about saving the card and the "Make it yours" line
  lost their colons. That was done the same way in all ten. In the change tables, the bracketed hints became short
  sentences ("Use `INSTR`", "Section 24.1 shows how"). Long boxes and challenges were split into sentences, or
  into a list (the challenges of Projects 4 and 7). The rubric is word for word as before, because the guide (t07)
  holds the same rows. Each project keeps its parts as crs2 set them: the box, Your plan, the starting point,
  Understand it first, Make it yours, Show it, the hardest-bug question, Seen running by, the rubric and the
  challenge.

Word counts outside code blocks: 20,158 before and 20,597 after (2% more). Almost all of the growth comes from
splitting sentences, which brings back the subjects and articles that the colons had dropped. Nothing was
repeated.

### Three passages, before and after

Lab 21, the challenge:

> Before: Ask each question, check the answer (make `Paris`, `paris` and `PARIS` all count: `UCASE$`), keep score,
> and at the end say how many were right, and something kind or cheeky depending on the score.
>
> After: Ask each question, check the answer, and keep score. Use `UCASE$` so that `Paris`, `paris` and `PARIS`
> all count. At the end, say how many were right, and something kind or cheeky depending on the score.

Project 8, the box:

> Before: You need a Hydra: any terminal will do, with no Vera X. In HyBASIC, you'll use `INKEY$`, which reads a
> key without waiting for one; `LOCATE`, which puts the cursor anywhere on the screen; `TIMER` and `RND`; and a SUB
> that shares the main program's variables.
>
> After: You need a Hydra. Any terminal will do, and you don't need a Vera X. In HyBASIC, you'll use `INKEY$`,
> which reads a key without waiting for one. You'll use `LOCATE`, which puts the cursor anywhere on the screen, and
> `TIMER` and `RND`. And you'll write a SUB that shares the main program's variables.

Project 9, a change:

> Before: A keyword code: each letter moves by the next letter of a keyword (A moves 0, B moves 1 ...), round and
> round the word
>
> After: Make a keyword code. Each letter moves by the next letter of a keyword, round and round the word. A moves
> 0, B moves 1, and so on

## The habits found most

1. **Pointers in brackets**, such as "(Section 18.4.)" or "(`wc -l`)", at the end of a question or a table cell.
   There were about forty. Each one is now a short sentence ("Section 18.4 tells you", "Use `wc -l`").
2. **Colons joining a label to its sentence**, such as "A decision: `if` takes ...", "Take the time: how many
   seconds ...", or "Make it your own: change ...".
3. **Step openings with no verb**, such as "Variables.", "Strings.", or "A loop that doesn't know how long it'll go
   on."
4. **Sentences that list three things with semicolons**, as in Lab 23's Question 5 and the challenges of Projects 4
   and 7. They're now lists.
5. **Possessive chains** were rare. Two were fixed: "section 15.4's list of drums" and "Section 19.3's note".

The sheets were already plain, short and warm, so this was a light pass. No sentence was rewritten for its own
sake.

## Found but not changed

- **The guide's answer to Lab 26 step 8** (t14, the critique's t14:403) still leaves out the `x` that the sheet
  types. The sheet now explains `x`, so the answer should mention it too. That's a guide file, so it's left for the
  branch that owns t14.
- **Lab 15's complex-number rows** (`sqrt(-4)`, `abs(3-4i)`, `sqrt(3+4i)`) aren't marked ★, as critique section 5
  suggests. That's a structural change, not a wording one, so it was left alone.
- **Lab 22** still has no hint table of jobs and sections (critique section 3). That's new content, not a wording
  change.
- **Lab 22's box** says "Manual: the second chapter of your language: Chapter 20 (HyForth), ...", with two colons
  and brackets. It's the box's first sentence, which labtable.js parses into Topic 2's table, so it wasn't
  reworded. If it's reworded later, it should become "Manual: Chapter 20 for HyForth, 22 for hylang or 24 for
  HyBASIC", and labtable.js should be run so that t02 follows it.
- **Project 7's box** has the same problem ("Lab 21 (HyBASIC) or Lab 17 (HyForth)"), and was left alone for the
  same reason.
- No facts looked wrong. Lab 26's new explanation was checked against 29-debugger.md. Its line+B is `lda #$0A`, the
  new line, and $0845 is the operand of `lda #$2A` at $0844.

## Checks

`node manual/tools/check.js educator companion`, `xref.js` (1554 references, all good), `numcheck.js` and
`labtable.js --check` all pass. The Companion builds (209 pages). Labs 23 and 26 and Projects 4 and 7 were read in
the PDF's text. The new lists set out well, and no write-in space was lost.

## Questions for the user

None.
