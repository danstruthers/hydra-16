# Card 1. Keys

### Typing a line (section 8.3)

| Keys | What they do |
|---|---|
| <kbd>RETURN</kbd> | Send the line |
| <kbd>BACKSPACE</kbd> | Rub out the letter before the cursor |
| <kbd>←</kbd> <kbd>→</kbd> | Move along the line |
| <kbd>HOME</kbd> or <kbd>CTRL</kbd>-<kbd>A</kbd>, <kbd>END</kbd> or <kbd>CTRL</kbd>-<kbd>E</kbd> | Go to the start of the line, or to its end |
| <kbd>CTRL</kbd>-<kbd>U</kbd> | Rub out the whole line |
| <kbd>↑</kbd> <kbd>↓</kbd> | Bring back the lines typed before, about two dozen of them |

### At any time

| Keys | What they do |
|---|---|
| <kbd>CTRL</kbd>-<kbd>C</kbd> | Stop the program that's running |
| <kbd>CTRL</kbd>-<kbd>D</kbd> | At the start of a line, it says "that's the end of my typing" |
| <kbd>CTRL</kbd>-<kbd>]</kbd> | The window key. Press one of the keys below after it |

### The window key, <kbd>CTRL</kbd>-<kbd>]</kbd>, and then (section 12.3)

| Key | What it does | Key | What it does |
|---|---|---|---|
| <kbd>C</kbd> | Make a new group, with a shell | <kbd>W</kbd> | List the windows |
| <kbd>0</kbd> to <kbd>9</kbd> | Show that window | <kbd>?</kbd> | List the window keys |
| <kbd>TAB</kbd> | Go to the next window in the group | <kbd>N</kbd>, <kbd>P</kbd> | Show the next group, or the one before |
| An arrow | Go to the window that way | <kbd>X</kbd> | Close the group you see |

### Where am I? (section 8.4)

| The prompt | Who's listening | To get back |
|---|---|---|
<!-- if hybasic -->
| `0:/>`, `/ram>`, `0:/bob>` | HyBASIC, the shell. This is home | |
| `>` | HyBASIC, started with `basic` | `SYSTEM` |
| `?` | An `INPUT` in your program | <kbd>CTRL</kbd>-<kbd>C</kbd> |
<!-- if hylang -->
| `0:/>`, `/ram>`, `0:/bob>` | hylang, the shell. This is home | |
| Spaces, and then `)`, `}` or `"` | hylang, waiting for what isn't closed yet | Type what the prompt shows |
<!-- if hyforth -->
| `0:/>`, `/ram>`, `0:/bob>` | HyForth, the shell. This is home | |
| No `0:/>`, and the line starts further in | HyForth, in a definition with no `;` yet | Finish it, with `;` |
<!-- end if -->
| `--more--` | `more`, or `man` | <kbd>Q</kbd> |
| `%` | rc | `exit` |
<!-- if hybasic -->
| `hylang>` | hylang | `(exit)` |
<!-- if hylang -->
| `hylang>` | A second hylang, started with `hylang` | `(exit)` |
| `>` | HyBASIC | `SYSTEM` |
<!-- if hyforth -->
| `hylang>` | hylang | `(exit)` |
| `>` | HyBASIC | `SYSTEM` |
<!-- end if -->
| `*` | `ed` | `q` |
| `db>` | The debugger | `q` |

### In the screen editor, `edit` (Chapter 13)

| Keys | What they do | Keys | What they do |
|---|---|---|---|
| <kbd>CTRL</kbd>-<kbd>O</kbd>, <kbd>RETURN</kbd> | Save | <kbd>CTRL</kbd>-<kbd>K</kbd> | Cut the line |
| <kbd>CTRL</kbd>-<kbd>X</kbd> | Close the file, and leave | <kbd>CTRL</kbd>-<kbd>U</kbd> | Paste |
| <kbd>CTRL</kbd>-<kbd>G</kbd> | Show all the keys | <kbd>ESC</kbd> <kbd>U</kbd> | Undo |
| <kbd>CTRL</kbd>-<kbd>W</kbd> | Find | <kbd>ESC</kbd> <kbd>G</kbd> | Go to a line |
| <kbd>CTRL</kbd>-<kbd>R</kbd> | Open another file | <kbd>ESC</kbd> <kbd>R</kbd> | Find and replace |

### In the emulators (Chapter 2, Appendix H)

| Keys | What they do |
|---|---|
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>X</kbd> | Quit the terminal emulator, or the PC tool |
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>R</kbd> | In the terminal emulator, press reset |
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>S</kbd> | In the terminal emulator, show each task and what it's doing |
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>B</kbd> | In the terminal emulator, stop the processor and open the monitor |
| <kbd>CTRL</kbd>-<kbd>A</kbd> then <kbd>H</kbd> | In the terminal emulator, list its keys |
| <kbd>CTRL</kbd>-<kbd>A</kbd> twice | Send a real <kbd>CTRL</kbd>-<kbd>A</kbd> to the Hydra |
| <kbd>CTRL</kbd>-<kbd>SHIFT</kbd>-<kbd>V</kbd> | In the web emulator, paste |
