# Card 3. rc

<!-- if hybasic -->
rc is the command language (Chapter 10). At the `0:/>` prompt, a line that isn't HyBASIC goes to rc. Put `%` in
front of a line to make sure it does. `rc` starts rc itself, with the prompt `%`, and `exit` leaves it. Its loops, `if`
and functions work only there, because HyBASIC has its own.
<!-- if hylang -->
rc is the command language (Chapter 10). At the `0:/>` prompt, a line that doesn't start with a parenthesis goes to rc.
`rc` starts rc itself, with the prompt `%`, and `exit` leaves it. Use it for more than one line of rc, because at the
`0:/>` prompt each line has an rc of its own, and a variable such as `x=hello` is gone when the line ends.
<!-- if hyforth -->
rc is the command language (Chapter 10). At the `0:/>` prompt, a line whose first word isn't a HyForth word or a number goes
to rc. Put `%` and a space in front of a line to make sure that it does. `rc` starts rc itself, with the prompt `%`, and
`exit` leaves it. Use it for more than one line of rc, because at the `0:/>` prompt each line has an rc of its own, and a
variable such as `x=hello` is gone when the line ends.
<!-- end if -->

### Words and quotes

| Written | Means |
|---|---|
| `'it''s here'` | One word, exactly as written. Two `'` inside stand for one |
| `a^b` | The two joined, as in `$name^.txt` |
| `# text` | A comment |
| *command* `;` *command* | One after the other |
| `{` *commands* `}` | Several commands as one |

### Variables

| Written | Means |
|---|---|
| `x=hello`, `x=(a b c)` | Give a variable a word, or a list of words |
| `$x` | Its value, every word of it |
| `$x(2)` | Its second word |
| `$#x` | How many words it has |
| `$"x` | All its words as one word |
| `$*`, `$1`, `$#*`, `$0` | In a script or function: all its arguments, the first, how many there are, and its name |
| `$status` | How the last command ended. Empty means it worked |
| `` `{`` *command* ``}`` | The command's output, as words |

### Files and patterns

| Written | Means |
|---|---|
| `>`*file*, `>>`*file*, `<`*file* | Send output to a file, add it to the file's end, or take input from a file |
| `>[2]`*file* | Send error messages to a file. `/dev/null` throws them away |
| `*` | Any characters, as in `*.{{hybasic: bas ~ hylang: hl ~ hyforth: fs}}` |
| `?` | Any one character |
| `[abc]`, `[a-z]` | Any one of these |

### Decisions and loops

```text
if(~ $x hello) echo yes          # ~ tests a word against patterns
if not echo no                   # the "else" of the if just before

for(f in *.txt) echo $f          # once for each word

while(~ $x hello) { ... }        # as long as the command succeeds
while(~ 1 1) { ... }             # for ever, until CTRL-C

switch($x){
case h*
	echo starts with h
case *
	echo something else
}
```

| Written | Means |
|---|---|
| `~` *word pattern* ... | Succeeds if the word matches any of the patterns |
| `!` *command* | Succeeds if the command fails |
| *a* `&&` *b*, *a* `\|\|` *b* | Do *b* if *a* worked, or if *a* failed |

### Functions and scripts

```text
fn greet { echo Hello, $1! }     # a new command, until rc ends

#!/bin/rc                        # a script: a file of commands.
echo I was given $#* words: $*   # Run it with rc file, or copy it to /bin
```

### Built in (section 10.14)

| Command | What it does |
|---|---|
| `cd` *dir* | Change directory |
| `exit` | Leave rc |
| `speed slow` *command* | Run a command in slow mode, at 3.58 MHz. `speed` alone says how fast rc runs |
| `whatis` *name* | Say whether a name is a program, a function or a variable |
| `.` *file* | Run a file's commands in this rc, keeping what they set |
| `bind`, `mount`, `unmount` | Change the namespace (Chapter 11) |
| `newns` | Build the namespace again, as it was when rc started |
| `wait` | Wait for background commands to end |
