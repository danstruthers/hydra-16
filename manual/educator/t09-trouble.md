# Topic 9. When Things Go Wrong in Class

Things that will happen with thirty students and thirty Hydras, and what to do about each, quickly. Hardware
faults in a board you've built are in the manual's section 6.7 and in Topic 6. This topic is about the lesson.

## The emulator

| What happens | Why | What to do |
|---|---|---|
| The page opens, but nothing appears in the console | The browser blocked the page's scripts, or it's a very old browser | Try another browser. Some school set-ups block a page opened from a network drive. Copy it to the computer's own disk, and try again |
| A student's files have gone since last lesson | Another computer, another login, or the browser's storage was cleared (Topic 3) | Nothing brings them back. **Save card** at the end of every lesson, from now on |
| Typing does nothing | The console doesn't have the keyboard | Click in the console |
| The serial console has no prompt | It says `press Enter for a shell`, because the Vera X's screen has the first shell | Click in the console, and press <kbd>RETURN</kbd> |
| Typing at the Vera X's screen does nothing | The screen doesn't have the keyboard, or the Vera X's keyboard and mouse are off in **Setup…** | Click on the screen. If that doesn't help, turn them on in Setup, and press **Power cycle with these** |
| <kbd>CTRL</kbd>-<kbd>W</kbd> closed the page, or <kbd>CTRL</kbd>-<kbd>N</kbd> opened a window | The browser took the key before the page saw it | There's no cure inside a browser tab. Find out beforehand which keys your browser takes, and warn the class. Or use the terminal emulator, which doesn't have the problem |
| No sound | The **Sound** button hasn't been pressed, the speed isn't **Real time**, or the computer is muted | In that order |
| Music plays too fast | The speed is 2×, 4× or **As fast as it goes** | Set it to **Real time** |
| It's very slow | An old computer running at **Real time** can't keep up. The page shows how close to real time it's running | Close other tabs. Turn off the Vera X in Setup if the lab doesn't need it |
| The start-up messages don't match the book | There's no Vera X, or the clock isn't set (the manual's "This book's Hydra") | Nothing. Tell them it's expected |
| A student pressed **New** on their SD card | It's empty now | **Samples** brings the sample card back, and loses what was there. **Load…** brings back a saved card |

## At the prompt

| What a student says | What's happened | What to do |
|---|---|---|
<!-- if hybasic -->
| "Nothing I type does anything" | A program is running and waiting. Or their line started with a number, so HyBASIC kept it as part of a program | Try <kbd>CTRL</kbd>-<kbd>C</kbd> first, then <kbd>CTRL</kbd>-<kbd>D</kbd>, and last a reset. If there's a prompt, type `LIST`, and then `NEW` |
<!-- if hylang -->
| "Nothing I type does anything" | A program is running and waiting. Or an expression isn't finished, and the prompt is spaces and a `)` | If the prompt shows a closing bracket, type it. Otherwise try <kbd>CTRL</kbd>-<kbd>C</kbd> first, then <kbd>CTRL</kbd>-<kbd>D</kbd>, and last a reset |
<!-- if hyforth -->
| "Nothing I type does anything" | A program is running and waiting. Or a definition isn't finished, so there's no prompt, and the lines start further in | If there's no prompt, type `;`. Otherwise try <kbd>CTRL</kbd>-<kbd>C</kbd> first, then <kbd>CTRL</kbd>-<kbd>D</kbd>, and last a reset |
<!-- end if -->
| "It says not found" | A misspelling or a capital, or the file is in another directory | "Read me what you typed." Then `ls`, to see what *is* there |
| "My prompt looks different" | They're in rc (`%`), {{hybasic: a second HyBASIC (`>`) ~ hylang: HyBASIC (`>`) ~ hyforth: HyBASIC (`>`), hylang (`hylang>`)}}, `ed` (`*`) or `db` | Card 1's table: each prompt, and how to leave |
<!-- if hybasic -->
| "`PRINT` doesn't work", and it printed a question mark | The shell is HyForth, not HyBASIC. The Hydra started without the class's card, or the wrong emulator page is open | Type `basic -l`. Then put the class's card in and reset, or open `hydra-16-hybasic.html` (Topic 3) |
| "`PRINT` says not found" | It's misspelled, so the shell took the line for a command | Read the first word aloud, letter by letter |
<!-- if hylang -->
| "`print` doesn't work", and it printed a question mark | The shell is HyForth, not hylang. The Hydra started without the class's card, or the wrong emulator page is open | Type `hylang -l`. Then put the class's card in and reset, or open `hydra-16-hylang.html` (Topic 3) |
| "`print` says not found" | The line has no parenthesis at its start, so the shell took it for a command | "Where does the expression start?" |
| "It says `Unbound Symbol`" | A word that hylang doesn't know. It's misspelled, or its library hasn't been loaded, or it was made at a prompt that has since ended | Read the word aloud, letter by letter. Then look for a `(use "...")` line |
<!-- if hyforth -->
| "HyForth doesn't work": every line says `not found`, or a line gives some other language's error | The shell isn't HyForth. The Hydra started with somebody else's card, or the wrong emulator page is open | Type `forth -l`. Then put the class's card in and reset, or open `hydra-16-hyforth.html` (Topic 3) |
| "It says my word isn't found" | It's misspelled, or its library hasn't been loaded, or it was made at a prompt that has since ended | Read the word aloud, letter by letter. Then look for a `lib` line |
| "It says `3+ ?`" | HyForth doesn't know that word. Two words have run together, or one is misspelled | Put a space between every two words |
| "My sum's wrong, and there's no message" | Numbers were left on the stack by an earlier line, or the answer went past 32,767 | Type `.s` to look, and `drop` what shouldn't be there |
<!-- end if -->
| "My file has gone back to an old version" | On a shared Hydra, both seats had it open, and the other one saved last. Or the weekly copy was put back over it | Look in last week's copy, on the PC. Then the rule: change files in your own directory, and one person at a time in `team` |
| "My file isn't in `/ram`" | On a shared Hydra, it was made at the other seat, which has a `/ram` of its own | Go back to that seat, and copy it to the student's own directory |
| "It stopped by itself" | On a shared Hydra, the other seat used `kill` or `slay`, or pressed reset | The rule: say it before you do it |
| "My program has gone" | It was in `/ram` when the Hydra was reset, {{hybasic: or only in HyBASIC's memory and never saved ~ hylang: or it was typed at the prompt, and never saved in a file ~ hyforth: or it was typed at the prompt, and never saved in a file}} | Sympathy, and then the rule: their own directory, on the SD card |
| "`edit` won't let me out" | <kbd>CTRL</kbd>-<kbd>C</kbd> doesn't leave the editor, on purpose | <kbd>CTRL</kbd>-<kbd>X</kbd>, then <kbd>Y</kbd> or <kbd>N</kbd> |
| "The screen is a mess" | A program printed binary, or two tasks wrote at once | <kbd>CTRL</kbd>-<kbd>L</kbd> redraws the editor. Otherwise open a new window (<kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>C</kbd>), or reset. A reset cures everything |
| "It says `no free task`" | All sixteen tasks are in use, by a pipeline of seven programs or more (section 10.7) or by programs left running in other windows | `ps` shows them. Use fewer programs in the line, or end what's still running with `kill` |
<!-- if hybasic -->
| "It says `duplicate definition`" | A HyBASIC program with two `SUB`s or `FUNCTION`s of one name (section 25.13) | `LIST`, find the two, and rename one |
<!-- if hylang -->
| "It says `Closed a SExpr without opening`" | A bracket is missing, or is of the wrong kind, before the place it names | Count the brackets from the inside out. In `edit`, move the lines in to show the shape |
<!-- if hyforth -->
| "It says `stack underflow`" | A word wanted more numbers than the stack had | Draw the stack beside each word of the line, and see where it runs out |
| "It says `if: compile only`" | `if`, `do` or `."` typed at the prompt | Put it in a definition, and then type the word's name |
<!-- end if -->
| "It says `needs a newer ROM's C library`" | The SD card is newer than the Hydra's ROM chips. Some of its sample programs use code that's in the ROMs (section 31.16) | Use the card that came with those ROMs, or program the ROMs that came with the card |
| "I pasted my program and bits of it are missing" | The terminal program's flow control isn't XON/XOFF, so it didn't wait when the Hydra asked (sections 6.2 and 15.6) | Set it to XON/XOFF. Or paste a screenful at a time, or bring the file over with `/pc` |
| "The date is wrong" | The Hydra's clock was never set, so it's the year 2000 | Type `date`, today's date and the time, such as `date 2026-10-12 09:41`, or ignore it |
| "It's stuck for ever" | A loop that doesn't end | <kbd>CTRL</kbd>-<kbd>C</kbd>. Then ask them which line was supposed to stop it |

## A real Hydra

| What happens | What to do |
|---|---|
| Nothing on the terminal after the power goes on | Check the port, and 9600 baud. Then press reset. Then follow the manual's section 6.7 from the top |
| Nonsense on the terminal | The baud rate. Someone changed `/dev/serctl` last lesson, and the terminal program remembers the old speed. The Hydra always starts at 9600. If its first messages are right and the rest are nonsense, someone kept another speed with `setup`: with the terminal at 9600, hold <kbd>S</kbd> down through a reset, and type `setup speed 9600` |
| The date goes back to 2000 at every switch-on | The CR2032 cell in BT1 is missing, flat, or upside down. Its + side goes up. Then set the clock again (Lab 14) |
| It was working, and now it resets by itself | Something on the I/O header is shorting the supply, or a chip has worked loose. Unplug whatever was added last |
| `/sd/0` isn't there | The card isn't pushed in, or the module's wires have come off J18. Or it's a new card with no HydraFS (section 16.2) |
| The SD card "lost" a file | The power went off while a program was writing. Run `fsck 0` to check, and `fsck -f 0` to repair (section 16.6). Teach the class to leave the editor before switching off |
| A student has changed something and now it won't start | The settings live on the SD card, in `/sd/0/lib`. If it's only the colours, the text's size or the volume, `setup` puts them right. If it won't start at all, take the card out, and the Hydra starts from its ROM. Then fix the file from another Hydra, or from the PC with `hydrafs.js` |

## The lesson itself

**The projector Hydra fails in front of the class.** It will, one day. Narrate what you do: "the prompt hasn't
come back, so first I try <kbd>CTRL</kbd>-<kbd>C</kbd>..." You're modelling exactly the behaviour you want from
them. A teacher calmly recovering from a mistake teaches more than a flawless demonstration.

**Half the class has finished, and half hasn't started.** Stop everyone. Have a finished student show step 1 at
the projector. Start again from there, with the finished half on the challenge.

**One student's problem is eating the lesson.** Give it two minutes. If it isn't solved, reset their Hydra and
have them start the step again. Put the problem on the board as a puzzle for early finishers. Most "impossible"
problems are a typing slip three steps back, and a clean start is quicker than archaeology.

**Nobody did the reading.** Don't lecture it instead, because that teaches them not to read. Give ten minutes of
silent reading now, of the two sections that matter most, and stop at the lab's core. If the lab has no extra
steps to leave out, set its questions as homework.

**The computers are down.** Lab 1 (to step 2) and Lab 24 need only paper. So does planning a project: have them
write, by hand, the program they mean to type next lesson. They'll type it faster and it will work sooner.

**A student asks something you can't answer.** Say so, and say "let's find out". Try the manual's index, then the
Hydra itself. With this machine, more than most, the answer really is in there. Looking for it together is the
best lesson of the week.
