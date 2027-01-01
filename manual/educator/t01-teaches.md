# Topic 1. What the Hydra Teaches

Most school computing starts at the top: an app, a web page, a block of Python. The machine underneath stays a
mystery, and so does the reason anything works. The Hydra starts at the bottom. Picture a student who has soldered
the memory chips in, watched the self test count them, and then asked `free` how much there is. That student
*knows* what memory is, in a way no diagram can give.

And the Hydra is small enough to know completely. It has one processor with six registers, and every chip on its
board has a job you can name. Its operating system starts up in eight steps. That completeness is the point: it's a
whole computer that one person can hold in their head.

## The big ideas

Everything in the books serves one of these seven ideas. They're the answer to "what will my students
actually know?"

| The idea | Where the manual teaches it | The labs that make it real |
|---|---|---|
| **A computer is a machine that follows instructions**, made of a few kinds of part: a processor, memory, and ways in and out | Chapters 1, 30 | 1, 24 |
| **Everything is numbers**, and the same number can be written in many ways | Sections 1.6, 30.2; Chapter 20 | 1, 15, 24 |
| **An operating system shares one machine among many programs** | Chapters 9, 12 | 4, 8; Project 5 |
| **Naming things, and one tree for everything**: files, devices, even running programs | Chapters 11, 14, 19 | 7, 10, 14 |
| **Small tools join up.** A program does one thing, and pipes and scripts combine them | Chapters 10, 13 | 5, 6, 9; Project 4 |
| **A language is a way of thinking.** The same problem looks different in each | Chapters 21 to 27 | 16 to 23 |
| **Layers.** Each level of a computer is built from the one below, and you can open any of them | Chapters 30 to 33 | 24 to 26; Project 7 |

Under all seven runs an eighth, which is not about computers: **when it doesn't work, there's a reason, and you
can find it.** Watch carefully, change one thing at a time, and write down what happened. The build log and the
fault diary exist to teach that. It may be the most valuable thing a student takes away.

## What students will be able to do

By the end of the whole course, students can do all of this. Few courses do it all (Topic 2).

* **Build**: solder a board of 2,100 joints to a working standard, read component values, test for power faults,
  and find and fix a fault methodically.
* **Operate**: use a command line fluently, manage files, run several programs at once, and automate a job with a
  script.
* **Program**: write, test and debug {{language}} programs of 20 to 50 lines, built from procedures, which use files,
  commands and events.
* **Explain**: how a processor runs a program, how memory is addressed and how one processor runs many tasks, and
  what an operating system, a driver, a file system and a shell are for.
* **Go below**: follow machine code by hand, and write, assemble, disassemble and single-step a program.

## Where it fits

For mapping to a curriculum, here's what the Hydra covers under the headings most frameworks use.

| Strand | What the Hydra offers | Where |
|---|---|---|
| **Computing systems**: hardware, and how hardware and software work together | Its strongest suit: every component named and handled, from memory, the bus and the processor to drivers and fault finding | Chapters 1, 3 to 9, 14 to 19, 30 |
| **Data and its representation** | Binary and hex, character codes, exact and inexact numbers, and files as bytes | Sections 1.6, 30.2; Chapter 20; Appendix E; Lab 9's hex dump |
| **Algorithms and programming** | Sequence, selection, iteration, variables, procedures, recursion, events, decomposition, testing and debugging, in {{language}} and in machine code. Two contrasting languages are there as extras | Chapters {{hybasic: 25, 26 ~ hylang: 23, 24 ~ hyforth: 21, 22}} and 30 to 33; {{hybasic: 21 to 24 ~ hylang: 21, 22, 25 and 26 ~ hyforth: 23 to 26}} for the extras |
| **Operating systems**, which are often missing below university | Tasks and scheduling, memory protection, file systems, namespaces, devices as files, and shared resources and locks | Chapters 9, 11, 12, 14, 16, 19; the `race`, `chorus` and `philo` samples |
| **Networks and the Internet** | A little. The Hydra has no network of its own, but its PC can fetch for it. The grid has hosts, addresses, pages and links. One computer can use another's files, with 9P. There's also serial communication, baud rates and a protocol, XMODEM. No lab uses the grid yet | Chapter 28; sections 6.1, 6.2, 11.10, 15.6, 16.7 |
| **Impacts and history of computing** | The 1980s home computer, and why its design still matters. Open designs, and making versus buying | Chapters 1, 21, 23, 25, 30 (their openings) |
| **Electronics and making**, or design and technology | Soldering, reading parts, power, measuring, and working safely and to a standard | Chapters 3 to 6; the Team Build Log |
| **Music, art and mathematics** | Notes as numbers, music as text, coordinates, turtle geometry, exact fractions, and bases | Chapters 17, 18, 20; Labs 12, 13, 15; Projects 2, 3 |

Be honest with yourself about the gap: **how the Internet works, the web, data science and most of security are not
here.** Chapter 28's grid shows pages and links, without the Internet underneath. Sections 24.13 and 24.15 touch on
code you don't trust, and on seals. The Hydra complements a mainstream course. It doesn't replace one.

## Who it's for

| Students | What works |
|---|---|
| **Ages 14 to 18** | Everything. The year in Topic 2 is for them: teams of four, a build, {{language}} as the main language, and a taste of the others. |
| **Ages 12 and 13** | A shorter course on the emulator, with {{language}}. Topic 18 has the plans, and some advice. |
| **University, first or second year** | A lab companion to a course in computer organisation or operating systems. It uses Chapters 9, 11, 14, 19 and 30 to 33, with the system's source code as the further reading. Topic 18 has a plan, and Topic 19 its tasks. |
| **Adults and hobbyists** | The manual on its own. The Team Build Log is worth having, even for a team of one. |

## What students need first

* **To read fluently**, and to follow written instructions exactly. This matters more than any mathematics.
* **Arithmetic**: the four operations, and the idea of a remainder. Fractions help in Chapter 20. Nothing more is
  needed until Part Five, which wants powers of two.
* **To type**, even slowly. A student who hunts for every key will fall behind the labs' timings. Allow them half
  as long again.
* **No programming.** The manual assumes none.

> **WATCH FOR:** The students who have "done coding" in a block language are often the most thrown by a command
> line. There's nothing to click, and it's case-sensitive. Don't skip Lab 3 for them. They need it most.
