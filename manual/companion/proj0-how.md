# How Projects Work

This sheet is for every project. Read it before your first one, and come back to it when you plan the next.

## One program, four people

Every part of a project has an **owner** and a **tester**, who are two different people. The owner writes the part, and
can explain every line of it. The tester tries to break it, and says when it works. Each project sheet has a table
called **Who does what**. It suggests four parts. Change them if you have a better idea. In a team of three, somebody
owns two.

* **Lesson one is for everybody.** Type in the starting point, run it, and answer "Understand it first". Share the
  questions out, one or two each. Then explain your answers to the team.
* **After that, work on your own part**, in your own directory. Two people can type at once, one at each seat. The
  other two test, plan the next change on paper, or look things up. Swap about every ten minutes.
* **Say what each part takes and gives** before anybody writes it. Agree on names, such as a `SUB`'s or a file's, and
  write them down. Most trouble comes from two parts that don't fit.
* **Halfway through, look at the table together.** If one part is stuck, help its owner. Don't do it for them.

## Putting the parts together

Keep the team's finished program in `/sd/0/team`. One person at a time puts the parts together, and says so first.
Never mend the team's copy. Mend the part in its owner's directory, and put the program together again.

| Language | How to join the parts |
|---|---|
| HyBASIC | Each part is a `SUB` or two, in a file of its own. The main program ends with `END`. Then `cat /sd/0/ann/main.bas /sd/0/bob/score.bas >/sd/0/team/quiz.bas` makes one program |
| HyForth | The team's program has a line for each part, like `include /sd/0/bob/house.fs` |
| hylang | The team's program has a line for each part, like `(load "/sd/0/bob/codes2.hl")` |
| rc | Each part is a file of functions. The team's script has a line for each, like `. /sd/0/bob/count.rc` |
| MML | Each voice is a file. `cat` joins them, with the `#` lines first |

If you're working alone, or in twos with a Hydra each, you own every part. Ask someone else to be your tester.

## Your plan, and missed lessons

**Your plan**, at the start of each sheet, says what should work by the end of each lesson. Tick each row as you reach
it. End each lesson with Card 10's five steps. If you miss a lesson, your files are where you left them, and your
teammates can tell you what changed. If somebody else is away, their tester carries on with their part.

## Make it yours

Each sheet has a list of changes. Between you, make at least four, and at least one each. One of them should be an idea
of your own, for the last row of the list. Alone, make four yourself. Make one change at a time. Test it before you
start the next.

<div class="keep">

## How it's marked

Your teacher marks a project on these four rows. **It works** is one mark for the whole team. The other three are for
you and your own part. Near the end, your teacher picks one of you to explain the program. They'll ask about a line
that you wrote, and about a line that somebody else wrote. So know the whole program, and not only your part.

| | 4 | 3 | 2 | 1 |
|---|---|---|---|---|
| **It works** | It does everything you planned, and copes with mistakes and silly input | It does what you planned, when it's used in the normal way | It runs, but with faults | It doesn't run, or it's still the starting listing |
| **Your own part** | Your part works, someone else has tested it, and it has an idea of your own in it | Your part makes the change you chose | Your part is begun, or it's a very small change | You haven't changed anything yet |
| **It can be read** | Clear names, comments that say *why*, and a tidy layout. It's built from small pieces, each one tested | A classmate could follow it | It's hard to follow | No comments, and all one lump |
| **You can explain it** | You can explain any line of your part, how it fits the rest, and what you'd do differently next time | You can explain how your part works, and what the others' parts do | You can say what it does, but not how | You can't explain it yet |

</div>
