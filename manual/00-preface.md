# About This Book

Welcome! You are holding the manual for the **Hydra-16**, a computer you build yourself, one part at a time. Then
you learn to program it from the inside out. This book is your guide for the whole trip: from an empty circuit board
and a bag of parts, to a working computer, to the programs you will write for it.

You don't need to know anything about electronics or computers to start. If you can follow a recipe, use a
screwdriver carefully, and type on a keyboard, you can build and use a Hydra. The first chapters explain everything
from the beginning. Later chapters go deeper. By the end of the book you will be writing programs in four different
languages, and one of them is the language the computer's own chip speaks.

## Who this book is for

This book was written for **students aged 12 and up**, for their **teachers**, and for anyone else who wants to
understand how a computer really works. Some readers will build a Hydra from a kit. Others will use the Hydra
*emulator*, a program that makes a PC behave exactly like a Hydra. Everything in this book except the building
chapters works the same way on both.

> **FOR TEACHERS:** Boxes like this one have suggestions for classrooms. They say what to try together, what to
> watch for, and how long an activity takes. A whole class can use the emulator (Chapter 2) at the same time, and
> build one or two real Hydras as a group project.

Four more books go with this one:

* The **Student Companion** is a workbook for each student. It has lab sheets and exercises for each chapter, projects,
  and quick-reference cards.
* The **Team Build Log** is a workbook for each Hydra. Its builders write in it who fitted and checked every part, what
  they measured, and what they tried when something didn't work.
* The **Educator's Course Guide** is for whoever runs a class or a club. It has course plans, lesson by lesson, a
  safety policy, advice on equipping a room and marking the work, and the answers.
* The **Technical Reference** is for looking things up in full. It gives a page or so to every HyBASIC keyword,
  every command, every system call, every word and function of HyForth and hylang, and everything a page of the grid
  can have.

The Student Companion and the Course Guide teach with one language, which is also the shell of the class's Hydras. Each comes
in two editions, one for HyBASIC and one for hylang.

You don't need any of them to use this book. It's complete on its own.

## How this book is organised

The book has five parts, and appendices at the back for looking things up.

**Part One, Meet the Hydra**, introduces the computer and shows you how to run it on a PC. Then it takes you through
building your own and switching it on.

**Part Two, Inside HydraOS**, starts with your first hour at the keyboard. Then it follows the computer from the
moment it is switched on, and teaches you to use it: its shells, its files, its windows, and every command it knows.

**Part Three, Devices**, explains how the Hydra talks to the world: the screen and keyboard, disks, sound, video
and the connectors on the board. It also shows you the *control files* that let you command each one.

**Part Four, Programming Languages**, starts with the way the Hydra handles numbers. Then it teaches you to program
in HyForth, hylang and HyBASIC. It ends with **the grid**: pages with links, forms and pictures, and with hylang
programs in them. The pages can be on your Hydra or on another computer.

**Part Five, Machine Language**, goes all the way down to the 65C02 chip at the heart of the Hydra. Its assembler,
disassembler and debugger let you program that chip directly.

**The appendices** hold the complete language references, the 65C02's instructions, the character codes, the memory
and I/O map, and the error messages. They also list the emulator's options, the parts and board diagrams, a glossary
of computer words, and every system call. The index, at the very end, finds the page where a word is explained.

### Which way through?

You can read this book from the first page to the last. Each chapter uses only what the chapters before it have
explained. When it mentions something that a later chapter covers, it tells you enough to go on without it.

But you don't have to read the parts in order. After Chapter 8, you know enough to go where you like:

| If you want to | Read |
|---|---|
| Try a Hydra today, on a PC | Chapters 1 and 2, then Chapter 8 |
| Build one | Chapters 1 to 7, in order and carefully, then Chapter 8 |
| Start programming as soon as you can | Chapters 2 and 8, then Part Four: Chapter 20, and the language you like |
| Understand how the machine and its system work | Parts Two and Three, in order |
| Make sounds and pictures | Chapter 8, then Chapters 17 and 18, and the second chapter of your language in Part Four |
| Program the processor itself | Chapter 8, a language from Part Four, then Part Five |
| Share one Hydra with a team | Section 5.1's jobs for building it, and section 8.12's for using it, before your first lesson at the keyboard |
| Learn it all, as a course | Every chapter in order. Chapter 13 and the long tables of Part Three are for looking things up. Read their openings, and come back when you need them |

Each chapter opens with a box called **IN THIS CHAPTER**. It says what you'll be able to do by the end of the
chapter, and what you need to know already.

**When you want every detail**, the *Technical Reference* has each keyword, command, word and call in full. The
Hydra's **design documents** go further still. They are in the folder `docs` in the Hydra's files, starting at
`docs/README.md`. They describe its architecture, every driver's files and commands, the expansion cards and the
quirks. This book explains; those documents specify.

## How to read the examples

Most chapters have examples you can try. In the examples, what **you type** is printed in **bold**, and what the
Hydra prints is in plain type:

```session
0:/> 2 3 + .
5
0:/> echo Hello, Hydra!
Hello, Hydra!
```

The text before your typing, like `0:/>` or `%`, is the **prompt**. It's the computer's way of saying "I'm ready, type
something." You type only the bold part, then press the <kbd>RETURN</kbd> key. Your keyboard may call it
<kbd>ENTER</kbd>.

Keys you press are shown like this: <kbd>RETURN</kbd>, <kbd>ESC</kbd>, <kbd>TAB</kbd>. When two keys are joined by a
dash, hold down the first and tap the second. So <kbd>CTRL</kbd>-<kbd>C</kbd> means hold the <kbd>CTRL</kbd> key and
tap <kbd>C</kbd>. Keys like <kbd>CTRL</kbd>-<kbd>]</kbd> work the same way.

Computer people often write numbers in *hexadecimal*, which is base 16. In this book, a number written with a dollar
sign, like **$FF20**, is hexadecimal. Section 1.6 explains what that means.

## This book's Hydra

Every example in this book was typed into a Hydra running HydraOS 2.0, and the answers shown are the ones it gave.
It was always the same Hydra:

| | This book's Hydra has |
|---|---|
| Memory | Three RAM modules, as on one memory card, so `free` shows 384 KB for each task |
| SD card | HydraOS's sample card, in the first reader: `/sd/0` |
| Time chip | Set, so `date` shows the right date. The examples were made at 9:41 on October 12, 2026 |
| Vera X video card | One, in slot 0, with its keyboard and mouse |
| Board | Revision 2.0A, at its full speed, 7.16 MHz |

The examples were typed at the serial terminal, unless one says that it was typed at the Vera X's own screen. Chapter 6
is different, because it's about switching on a new Hydra. There, the Vera X isn't in yet, and the clock isn't set.

Your Hydra may not be the same, and then a few of its answers won't be the same either. That's not a mistake.
Here's what to expect:

| Your Hydra | What's different from the book |
|---|---|
| Any Hydra with a Vera X and its keyboard | The serial terminal shows only the first few start-up messages, and then `press Enter for a shell`. Press <kbd>RETURN</kbd> there for its prompt. The rest of the messages are on the Vera X's screen. |
| **The web emulator**, as it comes | Nothing but the date. Its time chip is set to your computer's time, so `date` shows today's. |
| **The terminal emulator**, as it comes | It has no Vera X (see the next row), and `date` shows today's date. |
| **A Hydra with no Vera X** | The serial terminal's prompt comes by itself. `ps` lists three fewer tasks: `vid` and a second `cons`, which look after the Vera X's screen, and the screen's own shell. So a program you start is task 2 where the book has 3. |
| **A real Hydra** with more memory cards | Each card adds four RAM modules. With two cards, `free` shows 896 KB for each task. |
| **A real Hydra** whose clock isn't set | Its clock starts at midnight on January 1, 2000 each time it's switched on. Chapter 13 shows how to set it, under `date`. |
| **A 1.8C or 1.8D board** | These are earlier revisions of the board. Appendix L has everything that's different on them. |
| **A real Hydra** with no SD card reader | There's no `/sd/0`. Read section 8.7 before you save anything. |
| Any Hydra | The numbers that count time are never quite the same twice. These are the `CPU` column of `ps`, and the seconds of `date`. |

You can make an emulator into this book's Hydra. The web emulator is one already. Start the terminal emulator with
`--vera --smc --view` (section 2.4). You don't have to do this, though. Only Chapter 18, and the parts of others that
draw pictures, need the Vera X.

If your Hydra's answer is different in some other way, check that you typed exactly what the book shows. Spaces
matter!

## Boxes

> **IN THIS CHAPTER:** Each chapter starts with one of these. It says what you'll be able to do by the end, and what
> you need to know, or to have, before you begin.

> **NOTE:** A note gives you extra information that is useful but not essential.

> **TIP:** A tip is a shortcut, or a way to stay out of trouble.

> **TRY THIS:** A "try this" box suggests something to do at the keyboard right now.

> **CAUTION:** A caution warns you about something that could hurt you, damage a part, or lose your work. Always
> read these, especially in the building chapters.

> **HOW IT WORKS:** These boxes explain what is going on inside, for readers who want to know more. You can skip
> them the first time through.

## About the Hydra-16

The Hydra-16 was designed by Daniel Struthers. His name is on the circuit board, next to the board's revision number,
**2.0A**. This book describes revision 2.0A of the board and version 2.0 of its operating system, **HydraOS**. So far,
the real board that the software has been tried on is an earlier revision, 1.8C. On a 2.0A it has been tested only in
the emulator. Appendix L is for anyone with an earlier board.
