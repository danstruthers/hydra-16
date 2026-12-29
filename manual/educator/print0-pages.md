# The Pages to Copy

Here is every page in this guide, the Student Companion and the Team Build Log that's meant to be copied, and how to
print one on its own.

| Page | Who it's for | Where | When |
|---|---|---|---|
| **A Course Plan** | You | This part | Before the course, with Topic 2's plan, or Topic 18's |
| **A Letter Home** | Families | This part | Two weeks before the course |
| **Permission to Solder** | Families | This part | Before anyone solders (Topic 4) |
| **Materials and Bookings** | You, and whoever orders and books | This part | A term ahead |
| **A Lesson for a Cover Teacher** | The teacher who stands in for you | This part | Kept ready, in case you're away |
| **Catching Up** | A student who missed lessons | This part | When they come back |
| **Sharing One Hydra** | The wall, by each Hydra that a team shares | This part | Before a team's first lesson at a Hydra (Topic 3) |
| **The Teams** | The wall, and you | This part | At the end of week 2 (Topic 3) |
| **For the School's IT Staff** | Whoever looks after the PCs | This part | A term ahead |
| The year's plan | You | Topic 2 | While you plan |
| Each shorter course's plan | You | Topic 18: a page or two for each shape | While you plan |
| The rules, for the wall | The bench | Topic 4 | Before the first session at the bench |
| The year's markbook, and a blank one | You | Topic 17, the assessment kit | From the first lesson |
| The exit-ticket page | Students | Topic 17 | At the end of a lesson |
| The Team Build Log | The builders, with one copy for each Hydra | A book of its own | As the build starts |
| The lab sheets, Labs 1 to 26 | Each student | The Companion's Part One | The lesson before each lab |
| The projects, Projects 1 to 11 | Each student | The Companion's Part Two. Project 11 is a blank sheet for a project of the student's own | When a project starts, with the sheet "How Projects Work" before the first |
| The reference cards, Cards 1 to 10 | Each student, to keep | The Companion's Part Three | With the first lab that needs each one. Card 10, for the pocket, comes with Lab 3 |
| What I Know Now | Each student | The Companion's Part Four | In the first lesson, and again at the showcase |
| The Logbook, the Skills Passport | Each student | The Companion's Part Four | At the start, and kept all course |

## Printing one piece

**From the books.** Every lab, project and card in the Companion starts on a right-hand page, and so does every unit in
the Team Build Log. So a double-sided copy of either book comes apart into whole sheets, with one piece to a bundle.
Where a piece would end on a right-hand page, the back of its last sheet is a page for notes. Each page in this part is
one page.

**As a file of its own.** The build can make a PDF of each piece, with its pages numbered from 1:

```text
node manual/build.js companion --split
node manual/build.js buildlog --split
node manual/build.js educator --split
```

The first writes a PDF for each lab, project, card and record page of the Companion, into `manual/companion/split`.
The second writes one for each unit of the Team Build Log, and one for its shift log, into `manual/buildlog/split`. The
third writes one for each page of this part, into `manual/educator/split`. To make
only some of them, name them after `--split`, as in `node manual/build.js companion --split lab05 card2`.

**How much paper.** Most lab sheets are four pages, which is two sheets of paper printed on both sides. Labs 3, 5, 10,
13, 14, 19 to 24 and 26 are five or six pages, or three sheets. A project is four or five pages, and a card is one sheet. Card
10 prints on one side, to cut out and fold. The whole Companion is 227 pages, or 114 sheets. The Team Build Log is 45
pages, or 23 sheets, for each Hydra.
