# Card 2. Everyday Commands

<!-- if hybasic -->
Chapter 13 has every command, with its options. These are the ones you'll use most. The same prompt takes lines of
HyBASIC too, and they're on Card 6.
<!-- if hylang -->
Chapter 13 has every command, with its options. These are the ones you'll use most. The same prompt takes lines of
hylang too, and they're on Card 5.
<!-- if hyforth -->
Chapter 13 has every command, with its options. These are the ones you'll use most. The same prompt takes lines of
HyForth too, and they're on Card 4.
<!-- end if -->

### Looking

| Command | What it does |
|---|---|
| `ls` [`-l`] [*dir*] | List a directory. `-l` adds sizes and dates, and `-lt` puts the newest first |
| `pwd` | Say which directory you're in |
| `cd` [*dir*] | Go to a directory. `cd ..` goes up one, `cd /` to the top, and `cd` alone to the SD card |
| `cat` *file* | Show a file |
| `more` *file* | Show it a screenful at a time. <kbd>SPACE</kbd> goes on, <kbd>B</kbd> goes back, and <kbd>Q</kbd> leaves |
| `head -5` *file*, `tail -5` *file* | Show its first five lines, or its last five |
| `xd` *file* | Show its bytes, in hex |

### Changing

| Command | What it does |
|---|---|
| `edit` *file* | Make or change a file, in the screen editor |
| `cp` *from to* | Copy a file |
| `mv` *from to* | Move it, or rename it |
| `rm` *file* | Remove it, for good |
| `fm` | Do all of that by a key each, with two folders side by side. `H` lists its keys, and `Q` leaves |
| `mkdir` *dir*, `rmdir` *dir* | Make a directory, or remove an empty one |
| `echo` *words* `>`*file* | Put a line in a file. `>>` adds the line to its end |

### Finding out

| Command | What it does |
|---|---|
| `wc` [`-l`] *file* | Count its lines, words and bytes. `-l` counts just lines |
| `grep` *word file* | Show the lines with a word in them. `-n` adds line numbers, `-c` just counts them, and `-r` looks in a whole directory |
| `sort` [`-r`] *file* | Show its lines in order. `-r` sorts them backwards |
| `cmp` *file1 file2* | Say whether two files are the same |
| `file` *file* | Say what kind of file it is |
| `df`, `du` *dir* | Show how full the disks are, or how much a directory holds |
| `fsck` *disk* | Check a disk for faults. `fsck 0` checks the SD card (section 16.6) |
| `help`, `man` *command* | Show the commands to start with, or all about one command |
| `sheet` *file* | Open a spreadsheet. `?` lists its keys, and `/` opens its menu, which has Save and Quit |
| `cal` | Show this month's calendar |
| `setup` | Change the Hydra's settings: the text's size and colours, the volume and more. They change for the whole team |
| `date` | Show the date and time. `date 2026-10-12 09:41` sets them |
| `free` | Show how much memory there is |
| `mods` | List the pieces of HydraOS that live in the paged ROM |
| `calc` `'`*sum*`'` | Work out a sum, like `calc '2^64'` or `calc -b x 255` |

### Tasks

| Command | What it does |
|---|---|
| `ps` | List the tasks |
| `top` | Show the busiest tasks, again and again. <kbd>CTRL</kbd>-<kbd>C</kbd> stops it |
| *command* `&` | Start a command in the background |
| `kill` *task*, `slay` *name* | Stop a task by its number, or by its name |
| `sleep` *seconds* | Wait |
| `time` *command* | Run it, and say how long it took |
| `new-window` [*command*] | Open a window, and run the command in it. Card 1 has the window keys |

### Languages and tools

| Command | What it does |
|---|---|
<!-- if hybasic -->
| `basic` *file* | Run a HyBASIC program |
| `./`*file*, or its name in `/bin` | Run a script, whose first line is `#!/bin/basic` |
| `forth`, `hylang`, `rc` | Start one of the Hydra's other languages |
<!-- if hylang -->
| `hylang` *file* | Run a hylang program |
| `./`*file*, or its name in `/bin` | Run a script, whose first line is `#!/bin/hylang` |
| `forth`, `basic`, `rc` | Start one of the Hydra's other languages |
<!-- if hyforth -->
| `forth` *file* | Run a HyForth program |
| `./`*file*, or its name in `/bin` | Run a script, whose first line is `#!/bin/forth` |
| `basic`, `hylang`, `rc` | Start one of the Hydra's other languages |
<!-- end if -->
| `play` *song*, `play -m 0 '`*mml*`'` | Play a song file, or a line of music |
| `textsurf` *page* | Show a page of the grid (Chapter 28) |
| `as` *file*`.s`, `dis` *program*, `db` *program* | Assemble, disassemble or debug a program |

### Joining commands (Chapter 10)

| Written | Means |
|---|---|
| *command* `>`*file* | Send its output to a file |
| *command* `<`*file* | Take its input from a file |
| *command* `\|` *command* | Send the output of the first into the second. Each one needs a free task |
| *command* `&&` *command* | Do the second only if the first worked |
| *command* `\|\|` *command* | Do the second only if the first failed |

### Where things are (section 8.5)

| Directory | What's there |
|---|---|
| `/sd/0` | The SD card, where you start. **Keep your work here**, in a directory with your name |
| `/ram` | A RAM disk. It's quick, and it's emptied at every reset |
| `/rom` | HydraOS's own files. You can read them, but never change them |
| `/bin` | Every command |
| `/dev`, `/proc`, `/env` | The devices, the tasks and the variables, as files. See Card 9 |

`ns` shows how your tree of files was put together (section 11.8).
