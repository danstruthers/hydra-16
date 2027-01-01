# Chapter 10. The Shells

A **shell** is the program that reads your commands and carries them out. It's called a shell because it's the
outside of the system, the part you touch. This chapter shows how HydraOS's shells work, and teaches you **rc**,
the Hydra's command language.

> **IN THIS CHAPTER:** You'll learn how HyForth and rc share the keyboard, and all of rc's language: variables,
> quotes, sending input and output to files, pipes, patterns, tests, loops, functions and scripts. **You need:**
> Chapter 8.

## 10.1 Two shells in one

When the Hydra starts, its shell is **HyForth**. HyForth is a programming language, which Part Four teaches. But
it's also a shell, because it hands every line that isn't Forth to a second shell, **rc**. The rule is simple:

* If the line's first word is a **Forth word** that HyForth knows, or a **number**, the line is Forth.
* Otherwise, the line is a **command** for rc.

```session
0:/> 2 3 + .
5
0:/> echo Hello
Hello
```

`2` is a number, so the first line is Forth. `echo` isn't a Forth word, so the second line is a command. You can
type commands without thinking about Forth at all.

In fact, HyForth runs a plain command like this one, just a program and its words, without rc's help. It runs the
program in its own task, as rc would. Anything more, such as the `|` and `;` you'll meet below, it hands to rc.

Sometimes a program has the same name as a Forth word. To make sure rc gets a line, start it with `%` and a space:

```session
0:/> % echo This line is for rc
This line is for rc
```

You can also start rc itself, as a shell of its own, by typing `rc`. Its prompt is `%`. Type `exit` to leave it and
go back to HyForth:

```session
0:/> rc
% echo hello
hello
% exit
0:/>
```

The rest of this chapter's rc examples are typed at rc's `%` prompt, but they work just the same at HyForth's `0:/>`
prompt.

If your Hydra starts in HyBASIC or hylang instead, that language and rc share the keyboard in the same way (section
10.16). Most commands can be typed at its prompt too. But `for`, `if` and an assignment such as `x=5` are HyBASIC's
own there, so type `rc` before you try those examples.

## 10.2 Commands

A command is a **program's name**, then its **arguments**, which are words that tell it what to do. The words are
separated by spaces:

```session
% echo one two three
one two three
```

Many programs take **options**. These are arguments starting with `-`, which change what the program does. `ls -l`
asks `ls` for a long listing, with the sizes of the files. Chapter 13 lists every program and its options.

**Where programs come from.** When you type a program's name, rc looks for it in the directories listed in the
variable `$path`:

```session
% echo $path
. /bin
```

`.` is the directory you're in, and `/bin` is where the Hydra's programs are. `/bin` is really several directories
joined together: the ROM's programs, and those of the ROM disk, the SD card and the RAM disks. Chapter 11 explains
how. A name with a `/` in it, like `/ram/myprog`, is found by its path, not by `$path`.

**Stopping a program.** <kbd>CTRL</kbd>-<kbd>C</kbd> stops the program that's running, and brings back the prompt.

## 10.3 rc: words and quotes

rc splits a line into words at spaces and tabs. Some characters have special jobs, and end a word too:

| Characters | Their job |
|---|---|
| `;` | Ends a command, so another can follow on the same line |
| `&` | Runs a command in the background |
| `|` | A pipe: one program's output into another's input |
| `< >` | Redirection: input from, or output to, a file |
| `^` | Joins two words into one |
| `$` | A variable's value |
| `` ` `` | A command's output, as words |
| `{ } ( )` | Group commands, or words |
| `=` | Sets a variable |
| `#` | A comment: rc ignores the rest of the line |

To use any of them in a word, **quote** the word with single quotes, `'...'`. Inside quotes, every character is
itself. To put a quote mark inside quotes, write it twice:

```session
% echo 'it''s quoted: $x | ;'
it's quoted: $x | ;
```

A `\` at the very end of a line joins the next line to it, so you can type a long command on two lines.

## 10.4 Variables

A **variable** is a name for some words. Set it with `=`, with no spaces around the `=`. Use its value with `$`:

```session
% x=(apple banana cherry)
% echo $x
apple banana cherry
```

In rc, every variable is a **list** of words. The parentheses make a list of several words. A single word needs
none, as in `y=hello`. The list can be empty: `x=()`.

| Written | Gives |
|---|---|
| `$x` | All the words in `x` |
| `$#x` | How many words are in `x` |
| `$x(2)` | The second word. `$x(1 3)` gives the first and third. |
| `$"x` | All the words, joined into one, with spaces between |

<!-- session
x=(apple banana cherry)
-->

```session
% echo $#x
3
% echo $x(2)
banana
```

Every variable is part of the **environment**, which the programs you run can read too. Some variables have
special jobs:

| Variable | What it holds |
|---|---|
| `$path` | Where programs are found: `. /bin` |
| `$prompt` | The prompt. Its first word is the prompt itself. Its second is shown when a command goes on to another line. |
| `$status` | How the last command ended: empty or `0` for success. Anything else is a failure. |
| `$task` | This shell's task number |
| `$apid` | The task number of the last command run in the background |
| `$window` | The number of this shell's window (Chapter 12). In the first shell the Hydra starts, window 0's on the serial port, it isn't set |
| `$console` | The console the window is on: `#c`, the serial port's, or `#k`, a Vera X's screen (Chapter 18) |
| `$home` | Where the shell starts, and where `cd` goes with no directory: `/sd/0`, or `/ram` if there was no SD card when the Hydra started. Change it if you like, and `cd` goes there |
| `$*` | The arguments of a script or function. `$1`, `$2` ... are each one, and `$0` is the script's name. |

rc gives each program it starts one more variable, `prog`, which isn't one of rc's own. It holds the path the
program was started from, such as `/bin/ls` or `/ram/round`. The program finds it in its environment, as
`/env/prog`, or with `getenv` in C. A program that starts copies of itself uses it to find its own file.

## 10.5 Joining words

`^` joins two words into one. If either side is a list, it joins each word in turn:

```session
% y=hello; echo $y^.txt
hello.txt
% echo a^(1 2 3)
a1 a2 a3
```

When a variable is right next to other text, rc puts in the `^` for you. So `$y.txt` means the same as `$y^.txt`.

> **NOTE:** Joining with an empty list is an error. If `$z` is empty, `$z^.txt` makes rc say `null list`.

## 10.6 Input and output

Every program has three **standard files**, numbered 0, 1 and 2:

| Number | Name | Normally |
|---|---|---|
| 0 | Standard input | Your keyboard |
| 1 | Standard output | Your screen |
| 2 | Standard error | Your screen, for error messages |

A **redirection** connects one of them to a file instead:

| Redirection | What it does |
|---|---|
| `>file` | Standard output into the file, which is made empty first |
| `>>file` | Standard output added to the end of the file |
| `<file` | Standard input from the file |
| `>[2]file` | Standard error into the file. Any number works, so `>[1]` is the same as `>`. |
| `>[2=1]` | Standard error to wherever standard output goes |
| `>[2=]` | Standard error closed |

```session
% echo one >/ram/t.txt
% echo two >>/ram/t.txt
% cat /ram/t.txt
one
two
% wc -l </ram/t.txt
      2
```

The file `/dev/null` swallows whatever is written to it. It's handy for messages you don't want to see:

```session
% ls /nothing
ls: /nothing: not found
% ls /nothing >[2]/dev/null
```

## 10.7 Pipes

A **pipe**, `|`, connects the standard output of one program to the standard input of the next. So the first
program's output becomes the second one's input. `wc -l` counts lines, so this counts the files on the ROM disk:

```session
% ls /rom | wc -l
      5
```

A line can pipe several programs together. This one lists the ROM disk's programs, keeps the names with an `e` in
them, sorts those backwards, and shows the first three:

```session
% ls /rom/bin | grep e | sort -r | head -3
xmodem
time
test
```

And `|[2]` pipes standard error instead of standard output.

> **NOTE:** Each program in a pipeline is a task, and the Hydra has sixteen tasks for everything. `ps` shows them. So a
> pipeline can have only as many programs as there are free tasks. On the book's Hydra that's six: its drivers, rc and
> the two consoles' shells need the rest. With no Vera X there's only one console, and it's nine. One program more
> isn't started. rc says `no free task` for it, and the others run without it. For a longer job, put the half-way
> result in a file in `/ram`, and carry on from there.

## 10.8 A command's output as words

`` `{command} `` runs the command, and puts its output into the line as words:

```session
% echo today is `{date}
today is 2026-10-12 09:41:21
```

## 10.9 Success and failure

Every program ends with a **status**. It's a number, the **exit code**, which is 0 for success, and sometimes a
short message that says what went wrong. rc keeps the status in `$status`. For success, `$status` is empty.
Otherwise it holds the message, or the exit code if there's no message, which is often just `1`:

```session
% ls /nothing
ls: /nothing: not found
% echo $status
1
```

You can join commands by what happened:

| Written | Means |
|---|---|
| `a && b` | Run `b` only if `a` succeeded |
| `a || b` | Run `b` only if `a` failed |
| `! a` | Run `a`, and turn success into failure, and failure into success |

```session
% ls /nothing >[2]/dev/null || echo not there
not there
```

## 10.10 Patterns

In a word that isn't quoted, `*`, `?` and `[` make a **pattern**. rc replaces the pattern with the names of the
files that match it:

| Pattern | Matches |
|---|---|
| `*` | Any letters, or none |
| `?` | Any one letter |
| `[abc]` | One of the letters a, b or c |
| `[a-z]` | One letter from a to z |
| `[~a-z]` | One letter that isn't from a to z |

```session
% ls /rom/lib/[ns]*
/rom/lib/namespace  /rom/lib/shell
help.idml
```

(`surf` matched too. It's a directory, so `ls` listed what's in it: `help.idml`.)

If no file matches, the word is left as it was.

The `~` command matches words against patterns, without looking at files. `~ word patterns` succeeds if the word
matches any of the patterns.

## 10.11 Decisions and loops

**if** runs a command if another succeeds. **if not** runs a command if the last `if`'s test failed:

<!-- session
x=(apple banana cherry)
-->

```session
% if(~ $x(1) apple) echo yes
yes
% if not echo no
```

**for** runs a command once for each word in a list, setting a variable to each word in turn:

```session
% for(i in 1 2 3) echo number $i
number 1
number 2
number 3
```

**while** runs a command as long as a test succeeds. `{ }` groups several commands into one. Here `calc` is the
Hydra's calculator (Chapter 13):

```session
% i=3; while(! ~ $i 0) { echo $i; i=`{calc $i - 1} }
3
2
1
```

A `while()` with nothing in its parentheses has no test to fail, so it goes round for ever, until
<kbd>CTRL</kbd>-<kbd>C</kbd> or an `exit` stops it. In the same way, an `if()` with nothing in its parentheses always
runs its command.

**switch** compares a word with patterns, and runs the commands after the first `case` that matches:

<!-- session
y=hello
-->

```session
% switch($y){ case h*; echo starts with h; case *; echo other }
starts with h
```

## 10.12 Functions

A **function** is a command you make yourself, from other commands. Inside it, `$*` is its arguments, and `$1`,
`$2` ... are each one:

```session
% fn greet { echo Hello, $1! }
% greet Sam
Hello, Sam!
% fn count { echo $#* things: $* }
% count a b c
3 things: a b c
```

`whatis` shows what a name is to rc: a function, a variable, a built-in, or a program, and where it is:

<!-- session
x=(apple banana cherry)
fn greet { echo Hello, $1! }
-->

```session
% whatis greet
fn greet { echo Hello, $1! }
% whatis ls cd x
/bin/ls
builtin cd
x=(apple banana cherry)
```

`fn greet`, with no `{ }`, removes the function again.

## 10.13 Scripts

A **script** is a file of commands. Its first line can be `#!/bin/rc`, which tells HydraOS to run the file with rc.
Then you can run the script by its name, like a program. Here's a two-line script, made with `echo`:

```session
% echo '#!/bin/rc' >/ram/hi
% echo 'echo hello from $0, you said $*' >>/ram/hi
% rc /ram/hi one two
hello from /ram/hi, you said one two
```

You can run a script three ways:

| Typed | What happens |
|---|---|
| `rc file args` | A new rc runs the file's commands |
| `file args` | The same, if the file's first line is `#!/bin/rc` |
| `. file args` | This rc runs the file's commands itself, so the variables and functions the file sets stay set |

## 10.14 rc's built-in commands

A few commands change the shell itself (its directory, its variables), so they can't be programs: they're built into
rc. (The commands that change its namespace, `bind`, `mount`, `unmount` and `newns`, are programs, which rc runs in its
own task: Chapter 11.)

| Command | What it does |
|---|---|
| `cd [dir]` | Go to directory *dir*. With none, go to `$home`, or `/`. |
| `exit [status]` | End rc, with a status |
| `wait [task]` | Wait for the commands running in the background to end, or for just one task |
| `eval words` | Run the words as a command line |
| `. file [args]` | Run the file's commands in this shell |
| `builtin cmd args` | Run *cmd* as a built-in or a program, even if there's a function called *cmd* |
| `speed [fast|slow [cmd]]` | Say, or set, how fast the shell runs, or run just *cmd* at that speed |
| `whatis names` | Say what each name is |
| `shift [n]` | Remove the first *n* words from `$*`, or the first one |
| `exec cmd args` | Run *cmd* in the shell's place. The shell ends, and the program takes over its task. |

You can start rc itself with options:

| Typed | What it does |
|---|---|
| `rc` | Reads commands from the keyboard, with a prompt |
| `rc file args` | Runs the file's commands, then ends |
| `rc -c 'commands'` | Runs the commands, then ends |
| `rc -l` | A **login shell**: builds the namespace and runs `/rom/lib/profile` first |
| `rc -i file` | Runs the file's commands, and <kbd>CTRL</kbd>-<kbd>C</kbd> stops only the one that's running: the file goes on |

## 10.15 HyForth's shell words

As it starts, HyForth's shell puts three of rc's variables (section 10.4) into the environment. It sets `$task` to
its own task number. It sets `$path` and `$prompt` as rc would have them, unless they're set already. So a program
that HyForth runs finds what it would find under rc.

Anything rc runs is in a task of its own, so it can't change HyForth's own namespace. (Its directory is different.
After a line like `mkdir new; cd new`, rc tells HyForth where it ended, and HyForth goes there.) So HyForth has
its own words for those jobs, and a few more. You type them as you'd type commands:

| Typed | What it does |
|---|---|
| `% command` | The rest of the line is rc's |
| `cd dir` | Go to a directory. With none, go to `$home`, if it's set. |
| `bind`, `mount`, `unmount`, `newns` | The same as the programs do for rc (Chapter 11) |
| `status .` | Print the status of the last command. 0 means success. |
| `exit`, or `bye` | Leave HyForth |
| `send n line` | Type a line into window *n*'s shell, as if you'd typed it there |

```session
0:/> ls /nothing
ls: /nothing: not found
0:/> status .
1
```

HyForth has more shell words, for programs to use. They run a command and keep what it printed, start one in the
background, or read and set the environment. They take their values from Forth's stack, so they're in section
22.2, after Chapter 21 has explained the stack.

**The prompt.** HyForth's prompt is made from a **format**. The letters of the format are shown as they are,
except for these codes:

| Code | Shows |
|---|---|
| `%d` | The directory you're in. On an SD card, it's the path on the card. |
| `%v` | On an SD card, its number and a colon: `0:` |
| `%p` | The directory's whole path |
| `%t` | The shell's task number |
| `%w` | The window's number |
| `%%` | A `%` |

The usual format is `%v%d> `. It shows `/rom/lib> ` in `/rom/lib`, and `0:/games> ` in `/sd/0/games`. To use
another, type it between `s" ` and `"`, then the word `prompt`:

```session 1_/rom/lib>_
0:/> cd /rom/lib
/rom/lib> s" %t %p> " prompt
1 /rom/lib> s" %v%d> " prompt
/rom/lib>
```

## 10.16 Choosing your shell

Any of the Hydra's three languages can be your shell, as well as rc itself. Each language follows the same idea.
A line in the language belongs to the language, and any other line is rc's.

| Shell | Start it | Its lines are |
|---|---|---|
| HyForth | `forth -l` | Lines starting with a Forth word or a number |
| hylang | `hylang -l` | Lines starting with `(`, `{` or `[` |
| HyBASIC | `basic -l` | BASIC's statements, and lines starting with a number (section 26.10) |
| rc | `rc -l` | Everything |

The `-l` makes each one a **login shell**. It builds its namespace, and runs its **profile**, a file of commands
for it to run as it starts. Each has its own:

| Shell | Its profile |
|---|---|
| HyForth | `/lib/forth/profile.fs` |
| hylang | `/lib/hylang/profile.hl` |
| HyBASIC | `/lib/basic/profile.bas` |
| rc | `/rom/lib/profile` |

The file `/lib/shell` names the shell that init becomes in each window. On the ROM disk it says:

```text
/bin/forth -l
```

The quick way to choose another is `setup`, with an SD card in the Hydra (Chapter 13): `setup shell hylang`, or `basic`, `rc` or
`forth`. It writes the file for you, on the card.

To do it yourself, put a file called `shell` in the `lib` directory of your SD card, as `/sd/0/lib/shell`. If the card
has no `lib` directory yet, make it first, with `mkdir -p /sd/0/lib`. Give the file one line, such as `/bin/hylang -l`
or `/bin/rc -l`. The first word must be the program's whole path. init runs it as it is, without looking along `$path`
as a shell does, so a plain `rc -l` isn't found. Then init says so, and starts rc as a login shell instead. It does
that whenever the file's program won't start.

The card's file is found first because `/lib` is a **union**. A union is several directories seen as one, here with
the card's before the ROM disk's. Chapter 11 shows how it's made. init reads the file again each time it starts a
shell, so the simplest way to make the change is to reset the Hydra.

A class's SD card has this file on it already. The card `sdcard-hybasic.img` says `/bin/basic -l`, so a Hydra with
that card in it starts HyBASIC at every console and in every window. `sdcard-hylang.img` says `/bin/hylang -l`, and starts
hylang. `sdcard-hyforth.img` says `/bin/forth -l`, and starts HyForth, as a card with no such file does.
