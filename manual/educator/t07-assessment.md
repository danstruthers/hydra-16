# Topic 7. Assessment

Three kinds of work come out of a Hydra course: lab sheets, projects, and perhaps a build. Each wants a different kind
of marking. This topic has a way to do each, with rubrics you can copy. Topic 16 has a bank of quiz questions with
answers and marks, and Topic 17 has a markbook and the exit tickets, ready to print. Topic 2 has the year's calendar,
which says what's marked in which week.

## What to assess, and what not to

**Assess understanding, not typing.** A lab's "Do" steps can be completed by a student who understands nothing:
the table fills in itself. The marks are in the predictions, the written questions and the "check yourself" list.

**Assess the process as well as the product.** A project that works, with an empty logbook, has taught less than
one that half works, with three pages on why. The fault diary of a failed build is worth more than a Hydra that
happened to start.

**Don't assess speed.** The fast typists aren't the deep thinkers, and the labs' times are guides.

## Team work, and each student's own mark

Four students share a Hydra, a log and a program. A report is about one of them. So nearly every mark in this course is
a student's own, and it comes from something that only they did:

| What the team does together | What each student is marked on |
|---|---|
| A lab, with four jobs | Their own lab sheet. Two questions are marked **Alone**, and the exit ticket is theirs too |
| The build | The rows with their initials, and a question at the bench |
| A project | Their own part, whether it can be read, and how well they explain it. Only "It works" is the team's |
| Practical skills | Their own Passport, signed for what they showed somebody |
| The quiz papers | Their own paper |

Tell the class this in week 1. It's fair to the student whose team has a slow board, and it leaves nobody a reason to
do everything themselves.

**What it costs you.** One lab question for each of 24 students is about 20 minutes a week, and the exit tickets are
another five. A project marked in full takes about three minutes a student for the interview, so one lesson for the
class. The year has four of those, and three projects where you only ask whether it works.

## Lab sheets

Marking twenty-six labs for thirty students in full is not possible, and not needed. Do this instead:

* **Every lab: a glance**, in the lesson, while you circulate. Are the predictions filled in, in pencil, before
  the answers? Tick the sheet. This takes seconds, and it's what keeps the habit alive.
* **Every lab: the exit ticket.** Each sheet's core ends with one short question, "Before you go". Read the
  tickets after the lesson. Topic 5 has each answer. Sorting them into "has it", "nearly" and "not yet" takes a
  minute, and tells you how to open the next lesson. Topic 17 has every lab's ticket on one page, to cut into slips,
  so you can sort them without collecting the sheets.
* **Every lab: self-checking.** Students tick their own "check yourself" lists. Each tick names the step it
  comes from, so an unticked box points at a step. Collect the unticked boxes, on a show of hands: they tell you
  what to reteach.
* **A sample, marked properly.** Mark one question from each lab for every student, or the whole of one lab in
  four, in rotation. Part Three has the answers. The table below suggests one for each lab. They're all marked
  **Alone**, so nobody helped with them, and Topic 17's markbook has a column for
  it.

A four-level scale is enough for a written answer:

| Level | The answer |
|---|---|
| 3 | Is right, and says *why*, in the student's own words |
| 2 | Is right, but only states the fact, or copies the manual |
| 1 | Has the right idea, with a mistake. Or is right about what happened, and wrong about the reason |
| 0 | Is missing, or shows no understanding |

The difference between 2 and 3 is the one that matters. "`/ram` loses files at a reset" is a 2. "`/ram` is made of
memory, and memory is wiped when the Hydra starts, so anything only there is gone" is a 3.

### The question to sample in each lab

Each of these is a core question that asks *why*, so it shows the lab's main idea. Any other core question will do
as well, if it suits your class better.

| Lab | Question | Lab | Question |
|---|---|---|---|
| 1 | 5: RAM, ROM, and why HydraOS is in ROM | 14 | 4: where `/proc`'s files come from |
| 2 | 2: where to keep work, and why | 15 | 2: why 1/3 × 3 is exactly 1 |
| 3 | 3: why `/ram` is a bad place for work | 16 | 2: why the `+` goes last |
| 4 | 2: what keeps the tasks apart | 17 | 5: why FizzBuzz is built from small words |
| 5 | 1: how the shell tells {{language}} from a command | 18 | {{hybasic: 3: `{* n n}` and `(* n n)` ~ hylang: 3: a variable with no value ~ hyforth: 3: `{* n n}` and `(* n n)`}} |
| 6 | 1: a line at the prompt, or a script | 19 | {{hybasic: 3: why `fact` stops ~ hylang: 4: why a `SUB`'s variables are its own ~ hyforth: 3: why `fact` stops}} |
| 7 | 1: a path, and `/ram/notes` against `notes` | 20 | {{hybasic: 3: a variable with no value ~ hylang: 3: `{* n n}` and `(* n n)` ~ hyforth: 2: the `+` that comes last}} |
| 8 | 1: how windows share one screen | 21 | {{hybasic: 4: why a `SUB`'s variables are its own ~ hylang: 1: which loop, and when ~ hyforth: 4: which loop, and when}} |
| 9 | 1: why `cd` can't be a program | 22 | 3: could the file words do it alone? |
| 10 | 1: what a driver is for | 23 | 5: which language for each job |
| 11 | 1: the three kinds of disk | 24 | 3: `lda #$41` and `lda $41` |
| 12 | 2: a patch and a channel | 25 | 5: why `lda 1` is almost always a bug |
| 13 | 5: what a drawing kept as text makes easy | 26 | 1: what a disassembler is for |

## Marking notes for sampled questions

Here are four answers to each of eleven sampled questions, from every part of the course, one at each level of the
scale. They're the kind of thing students write. The model answers are in Part Three. These show how far from the
model an answer can be and still earn each mark.

**Lab 1, question 5.** What's the difference between RAM and ROM? Which one holds HydraOS, and why?

| Level | A student wrote | Why it's that level |
|---|---|---|
| 3 | "RAM can be written to, but it forgets everything when you switch off. ROM keeps what's in it with no power, and programs can't change it. HydraOS is in ROM so it's there the second you switch on, and nothing can wreck it." | Both differences, the right place, and a reason in the student's words |
| 2 | "RAM is read and write, ROM is read only. HydraOS is in ROM." | Right, but no reason for the choice |
| 1 | "ROM is the fast memory and RAM is the slow one. HydraOS is in ROM so it's ready when you switch on." | A good reason, but the difference is wrong |
| 0 | "RAM is the memory and ROM is the hard drive." | No idea of either |

**Lab 3, question 3.** Why is `/ram` a bad place to keep your work? Where's a good place, on your Hydra?

| Level | A student wrote | Why it's that level |
|---|---|---|
| 3 | "`/ram` is made of memory, and the memory is emptied every time the Hydra resets or goes off, so your file is just gone. Keep it on the SD card, in my own directory." | The reason, from what memory is, and the right place |
| 2 | "Because you lose it when you reset. Use `/sd/0`." | Right, but only the fact |
| 1 | "Because it's small and fills up. Put it on the SD card." | The right place, for the wrong reason |
| 0 | "It's fine to keep it there." | Wrong |

**Lab 4, question 2.** What's a task? How does the Hydra keep sixteen of them from getting in each other's way?

| Level | A student wrote | Why it's that level |
|---|---|---|
| 3 | "A task is a program running with its own 32K of memory. The T register picks which 32K the processor can see, so a task can't even reach another task's memory. The kernel changes T when it swaps tasks." | The mechanism, and why it works. Topic 16's Set 1, question 10, says what more a strong student may add |
| 2 | "A task is a running program. Each one has its own memory, picked by the T register." | Right, but it doesn't say why that keeps them apart |
| 1 | "A task is a window. Each window has its own memory so they don't clash." | The memory idea is right, but a task isn't a window |
| 0 | "The tasks take turns." | True, but it answers a different question |

**Lab 6, question 1.** What's the difference between typing a line at the prompt, and putting it in a script? When
would you choose each?

| Level | A student wrote | Why it's that level |
|---|---|---|
| 3 | "A line you type runs once, and then it's gone. A script is a file, so it's still there tomorrow, and you can run it again by its name. I'd type something I only need now, and write a script for something long, or that I'll want again." | The difference, why it matters, and a choice from it |
| 2 | "A line runs straight away and a script is in a file." | Right, but no choice and no reason |
| 1 | "A script is faster, because the Hydra already has it." | Saving is right, but speed isn't the difference |
| 0 | "They're the same thing." | No idea |

**Lab 10, question 1.** What does a driver do? Why don't programs just talk to the chips themselves?

| Level | A student wrote | Why it's that level |
|---|---|---|
| 3 | "A driver knows how to work a device's chips, and gives the device to other programs as files. If every program talked to the chips, each would have to know every chip, and two programs playing sound at once would mess each other up. The driver is the only one that touches the chip." | What it does, and both reasons |
| 2 | "A driver controls a device and makes it look like files that programs use." | Right, but the "why" half is missing |
| 1 | "A driver runs a device, like `snd` for sound. Programs don't talk to the chips because the chips are too slow." | Right about the driver, wrong about the reason |
| 0 | "A driver is what drives the Hydra." | No idea |

**Lab 14, question 4.** `/proc` isn't on any disk. Where do its "files" come from? Which program in step 6 reads them
too?

| Level | A student wrote | Why it's that level |
|---|---|---|
| 3 | "They aren't stored anywhere. The kernel makes them up from what it knows about each task, right when you read them, so they're always up to date. `ps` reads them, and so does the debugger." | Where they come from, why that matters, and a reader |
| 2 | "The kernel makes them. `ps` reads them." | Right, but only the facts |
| 1 | "They're kept on the ROM disk. `ps` reads them." | The right reader, but they aren't on a disk |
| 0 | "From the internet." | No idea |

**Lab 15, question 2.** Why does 1/3 × 3 come to exactly 1 on the Hydra, when on many calculators it comes to
0.9999999?

| Level | A student wrote | Why it's that level |
|---|---|---|
| 3 | "The Hydra keeps a third as the fraction 1/3, not as a decimal, and three thirds is exactly 1. A calculator keeps 0.3333333, which is a bit less than a third, so three of them is a bit less than 1." | Both halves, explained |
| 2 | "The Hydra uses fractions and calculators use decimals." | Right, but it doesn't say why that changes the answer |
| 1 | "The Hydra rounds the answer up to 1." | Right about what happened, wrong about why |
| 0 | "It doesn't. The Hydra gets 0.9999999 too." | Wrong, and the student can check it in a second |

**Lab {{hybasic: 18 ~ hylang: 20 ~ hyforth: 18}}, question 3.** What's the difference between `{* n n}` and `(* n n)`? When is each one worked out?

| Level | A student wrote | Why it's that level |
|---|---|---|
| 3 | "`(* n n)` is a call, so hylang works it out straight away. `{* n n}` is a list that's left alone, like code saved for later. That's why a function's body goes in braces: it's worked out when you call the function, when `n` has a value." | The difference, and why it matters for functions |
| 2 | "One is a list and the other gets worked out." | Right, but not when, or why |
| 1 | "`{* n n}` gets worked out first, and the round brackets wait." | The idea that one waits is there, but the wrong way round |
| 0 | "They're just two kinds of bracket." | No idea |

<!-- if hybasic -->
**Lab 21, question 4.** A variable inside a `SUB` is the `SUB`'s own. Why is that a good thing in a big program?

| Level | A student wrote | Why it's that level |
|---|---|---|
| 3 | "If the variables were shared, a `SUB` could change the main program's `I` in the middle of a loop, and that's a really hard bug to find. Because they're its own, you can use any names inside a `SUB` without knowing the rest of the program." | The danger, and what it saves the programmer |
| 2 | "So the `SUB` doesn't change the other variables." | Right, but not why that matters |
| 1 | "So it saves memory." | Thinks about the cost, not the point |
| 0 | "Because `SUB`s are big." | No idea |
<!-- if hylang -->
**Lab 21, question 1.** When would you choose `dotimes`? When would you choose `each`, and when `while`?

| Level | A student wrote | Why it's that level |
|---|---|---|
| 3 | "`dotimes` is for when I know how many times, like 3 cheers. `each` is for a list, because it gives me the items and I can't run off the end. `while` is for when I can't know, like doubling till it passes a million, so there has to be a test that stops it." | When each one fits, and why |
| 2 | "`dotimes` for a number, `each` for a list, `while` for a test." | Right, but only what each one takes |
| 1 | "`while` is the best, because it can do everything." | True, and it misses what the others save |
| 0 | "They're all loops." | No choice made |

<!-- if hyforth -->
**Lab 21, question 4.** When would you choose `do` ... `loop`? When would you choose `begin` ... `while` ... `repeat`?

| Level | A student wrote | Why it's that level |
|---|---|---|
| 3 | "`do` is for when I know how many times, like the five marks. `begin` is for when I can't know, like doubling till it passes ten thousand, so there has to be a test that stops it. If I used `do` for that I'd have to work out the answer first." | When each one fits, and why |
| 2 | "`do` for a number of times, `begin` for a test." | Right, but only what each one takes |
| 1 | "`begin` is the best, because it can do everything." | True, and it misses what `do` saves |
| 0 | "They're both loops." | No choice made |
<!-- end if -->

**Lab 24, question 3.** `lda #$41` and `lda $41` differ by one character. What's the difference in what they do?

| Level | A student wrote | Why it's that level |
|---|---|---|
| 3 | "`lda #$41` puts the number $41 into A. `lda $41` goes to memory address $41 and puts whatever byte is there into A. The `#` means 'this number', and without it the number is an address." | Both, and what the `#` does |
| 2 | "One loads the number and the other loads from that address." | Right, but which is which isn't said |
| 1 | "`#$41` is the address, and `$41` is the number." | Knows one is an address, but has them the wrong way round |
| 0 | "They're the same. The `#` is a comment." | Wrong |

**Lab 25, question 5.** `lda #1` and `lda 1` both assemble. Why is the second one almost always a bug?

| Level | A student wrote | Why it's that level |
|---|---|---|
| 3 | "`lda 1` loads the byte at address 1, but you nearly always meant the number 1, which is `lda #1`. Both are real instructions, so the assembler can't warn you. The program just gets a wrong number." | The bug, and why nothing catches it |
| 2 | "It reads address 1, not the number 1." | Right, but not why it's so common |
| 1 | "Because without the `#` the assembler gives an error." | Sees the missing `#`, but there's no error, which is the whole trouble |
| 0 | "Because 1 is too small a number." | No idea |

## The Skills Passport

The Companion's last pages list 43 skills, each with a place for a signature, and four more for the extra languages.
Use it as a practical assessment that runs all course long:

* A skill is signed when the student **does it in front of someone**, without notes. That someone is you, or a
  student who already holds that signature.
* Peer signing works, and it's how you find time. Spot-check one in five.
* The "Understanding" skills are signed after a spoken explanation of a minute or so. These are the hardest to
  earn, and the best evidence you'll get.

## Projects

A project is assessed on four things. Share the rubric with the students before they start.

| | 4 | 3 | 2 | 1 |
|---|---|---|---|---|
| **It works** | Does everything it set out to, and copes with bad input | Does what it set out to, with ordinary input | Runs, with faults | Doesn't run, or is the starting listing unchanged |
| **The student's own part** | The part works and has been tested by someone else, and it has an idea of the student's own in it | The part makes the change it was meant to | The part is begun, or is a very small change | None |
| **It can be read** | Clear names, comments that say *why*, and a tidy layout. Built from small pieces, each tested | Comments and layout good enough for a classmate to follow | Hard to follow | No comments, and all one lump |
| **It can be explained** | The student explains any line of their part, how it fits the rest, and what they'd do differently | Explains how their part works, and what the others' parts do | Explains what it does, not how | Can't explain it |

**Marking a team.** "It works" is one mark, for the whole team. The other three rows are marked for each student, on
their own part. The project sheet's "Who does what" table names every part's owner and tester. These four habits keep
the marks fair:

* **Look at the table halfway through.** A part that nobody has tested, or an owner with nothing to show, is easy to
  put right then, and too late at the end.
* **You choose who explains.** Don't let the team send its best talker.
* **Ask about someone else's line too.** Of your two lines, one is from the student's own part, and one from a
  teammate's. A student who can explain only their own has a 3 at most.
* **Ask what the others did.** At the end, each student writes privately, on a slip, one good thing that each teammate
  did, and whether each did a fair share. Use it to move a student's mark by one level at most, up or down, and only
  when what you've seen agrees with it.

A student who works alone owns every part. They need four changes for a 4 in "The student's own part", and one of them
must be their own idea.

"It can be explained" is assessed by talking, for three minutes at the student's own screen. Ask two questions. The
first is *"what does this line do?"*, pointing at a line that isn't trivial, and then at a line of a teammate's. The
second is *"what was the hardest bug, and how did you find it?"* Asked every time, it teaches students to notice their
own debugging.

**The showcase.** End every course with one. Each student has three minutes to show one thing running to people
who haven't seen it: another class, parents, the head. It isn't marked. It's what makes them finish.

## The build

A build is group work on a single object, so assess each student's own part in it, from the records and from
questions at the bench. The rubric has a row for each part of the work. Mark each row 0 to 3, as you would a
written answer. The year's markbook in Topic 17 has a column for each row.

| | 3 | 2 | 1 | 0 |
|---|---|---|---|---|
| **Care and safety** | Glasses on, the iron in its stand, and the power unplugged before touching the board, every time, without being told. Helps others to do the same | Works safely, with the odd reminder about something small, such as washing hands | Has needed a reminder about a rule that matters, and has kept it since | Broke a rule after a reminder, or put someone at risk. This is a fail, whatever the other rows say. The student is off the bench until it's put right |
| **Following the manual** | Joints to the manual's standard. Every part is the right one, the right way round, checked against the manual before it's soldered. Can say what a part is for, and what would happen if it went in backwards | Joints and parts right, with the manual followed step by step | A few poor joints, or a part the wrong way round, found by the partner who checked | Works without the manual: parts guessed, joints not checked |
| **Checking with the meter** | Takes the power test's readings with the probes in the right places, writes them down, and says whether each one is right. Can say what each test rules out | Takes the readings and writes them down, but needs help to judge them | Needs help to take the readings, or doesn't write them down | Switches on without the test, or can't use the meter |
| **Finding and fixing faults** | Changes one thing at a time, writes each result in the fault diary, and gives a reason for each check. Repairs what they find | Works through the fault chart in order, and writes the results down | Changes several things at once, or tries things at random, but writes down what happened | Doesn't look for the fault, or keeps no record |
| **Keeping the log** | Every row they did has their initials, written in the session they did it. Their logbook says what they found out and what's next, in their own words | Rows initialled and the logbook kept, with a few gaps | Many rows blank or initialled late, or a logbook that's only a list of dates | No initials, or initials on work they didn't do |

Only a 0 in care and safety is a fail. A student with a 1 needed a reminder about a rule that matters, and has kept it
since. They still solder. Topic 4 says the same. Unit 1 of the Team Build Log gives students these five rows in their
own words. Each student writes their initials in the box that they think fits them.

The evidence for each row is in the Team Build Log and the student's own logbook, or comes from you:

| Row | The evidence |
|---|---|
| Care and safety | Your own observation, the signed rules, and the signed power test in Unit 4 |
| Following the manual | The student's own practice board, their column in Unit 1's practice and parts tables, and the rows they initialled under "Fitted by" and "Checked by" in Units 2 and 3. A question at the bench, such as "What is this part for?" or "What would happen if it were in backwards?" |
| Checking with the meter | The readings with their initials under "Measured by" in Unit 4. A question at the bench, such as "What did that test rule out?" |
| Finding and fixing faults | The fault diary in Unit 6, whose "Who" column names them, and the student's logbook |
| Keeping the log | The initials all through Units 1 to 7, the shift log, the student's own logbook, and your initials in its "Seen" column |

A board that starts the first time leaves no faults to find. Then mark that row from the repairs on the student's
practice board in Unit 1, such as a bridge mended or a part taken out. Never mark a student down because the
group's board didn't start. Mark what they did about it.

## A written test

If you must have one, Topic 16 has seventy-one questions, in seven sets of about ten, with answers and marks. Set 7's
questions each show what the Hydra printed, and ask what it means. Topic 2 has the year's three papers, chosen from
them, and Topic 18 has one for each shorter course. They're short-answer questions, not multiple choice. A student who
can write "the kernel gives each task a turn, two hundred times a second" has shown something that choosing (c)
doesn't.

If your timetable allows, **a practical** is better than a test. Students have twenty minutes at a Hydra, with the
manual allowed, and five tasks on a card. Here is one that suits any course once Lab 21 is done. Topic 18 has its
marks, in Shape B's plan. With one Hydra to a team, two students take it at a time, while the others write a quiz
paper.

1. Make a directory `/sd/0/test`, and in it a file with your name in it.
2. How many lines in `/sd/0/sample/as/tick.s` contain the word `SLEEP`? Write the command and the answer.
3. Start `sleep 300` in the background, find its task number, and stop it.
4. Write a three-line script that prints the date, then how many programs are in `/rom/bin`.
5. Write a {{language}} program that prints the 9 times table.

Using the manual is the point, not a concession. Looking things up *is* the skill.

## Reporting

For a report home, three sentences cover it. Say what the student can now *do*, from the Passport, and what they
*made*, naming the project. Then say how they *work*, from the logbook and the fault diary. Parents understand
"built a working computer, wrote a quiz game in {{hybasic: BASIC ~ hylang: hylang ~ hyforth: HyForth}}, and found a fault by methodical testing" better than any
grade.
