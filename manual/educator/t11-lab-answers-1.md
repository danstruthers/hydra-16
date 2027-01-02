# Topic 11. Labs 1 to 9

## Lab 1. Meet the Computer

**1. The parts.**

| Part | Reference | Its job |
|---|---|---|
| The processor | U1 | Follows the instructions. Everything else serves it |
| The oscillator | Y1 | The steady beat that the Hydra's clocks are made from. Y2, the other one, is the serial port's own |
| The task RAM | U7 | 32K of memory for each of the sixteen tasks |
| The kernel ROM | U6 | Holds the kernel, the heart of HydraOS |
| The VIA | U2 | The timers, one of which makes the tick; the SPI bus; and the I/O header's pins |
| The serial chip | U3 | Sends and receives characters, a bit at a time, for the terminal |
| The sound chip | U38 | The YM2151: eight voices of music |
| The socket for the Vera X | J12 (slot 0) | Where the video card connects |
| Where the power comes in | J11 | The ATX power supply's plug |

**2. The conversions.**

| Decimal | Binary | Hex |
|---|---|---|
| 10 | 0000 1010 | $0A |
| 65 | 0100 0001 | $41 |
| 200 | 1100 1000 | $C8 |
| 16 | 0001 0000 | $10 |
| 255 | 1111 1111 | $FF |
| 42 | 0010 1010 | $2A |
| 128 | 1000 0000 | $80 |

**3. The Hydra's check.** The guesses come from the student's own table, so a wrong guess points to a wrong row in
step 2. A right table gives eight digits for the first line, starting with a 0. The Hydra prints `1000001`, which
is seven digits, because `calc` doesn't print leading zeros. It's the same number.

```session
0:/> calc -b b 65
1000001
0:/> calc -b x 200
C8
0:/> calc '#x2A'
42
0:/> calc '#b11111111'
255
```

**Questions.**

1. Accept any sensible part for each.
   - Input: the serial port, which is the terminal's keyboard, or the pins of the I/O header.
   - Processing: the W65C02S, U1.
   - Memory: the RAM chips and the ROM chips.
   - Output: the serial port again, which is the terminal's screen; the sound chip; the Vera X.
2. Its sixteen tasks. It can run up to sixteen programs at once, each in memory of its own.
3. 32 × 1,024 = 32,768 bytes. Sixteen of them make 512K, or 524,288 bytes. That's exactly the size of the task
   RAM chip, U7.
4. 256, from 0 to 255. There are eight bits, each 0 or 1, so 2 × 2 × 2 × 2 × 2 × 2 × 2 × 2.
5. RAM can be written as well as read, and it forgets everything when the power goes off. ROM keeps what it holds,
   and a program can't change it. HydraOS is in ROM so that it's there the instant the Hydra is switched on, and so
   that no program can damage it.
6. Four bits. So a byte is two hex digits, and a 16-bit address is four.

**Challenge.** For example, 2012 is 0111 1101 1100, or $7DC. $FFFF is 65,535. With five hex digits, the highest
address would be $FFFFF, or 1,048,575. That's one less than a megabyte.

## Lab 2. A Hydra on Your PC

<!-- if hybasic -->
**1.** `press Enter for a shell`. (Once they do, HyBASIC says `HyBASIC (QuickBASIC's kind), BYE to
end`, and the prompt, `0:/>`, comes. On the Vera X's screen, that has happened already.)
<!-- if hylang -->
**1.** `press Enter for a shell`. (Once they do, hylang says `hylang (danlang on the Hydra-16)` and `Type 'exit' to
Exit`, and the prompt, `0:/>`, comes. On the Vera X's screen, that has happened already.)
<!-- if hyforth -->
**1.** `press Enter for a shell`. (Once they do, HyForth says `HyForth (Forth 2012), bye to end`, and the prompt, `0:/>`,
comes. On the Vera X's screen, that has happened already.)
<!-- end if -->

**2.** `{{hybasic: 5 ~ hylang: => 5 ~ hyforth: 5}}`, and then the twelve names at the top of the file tree, from `bin/` to `tmp/`, each with a `/`.

**3.** These are what each control does.

- **Pause** stops the Hydra dead. Nothing typed appears until it's pressed again.
- **As fast as it goes** makes everything quicker. The clock at the top right shows how much.
- The **size** menu changes the console's columns and rows, and the Hydra's windows follow.
- **Copy text** puts the console's whole text on the PC's clipboard, including the lines that have scrolled off.
- **Sound** turns the sound on. A browser won't make a sound until the user asks.

**4. The experiment.**

| After | `/ram/a.txt` | `/sd/0/a.txt` |
|---|---|---|
| Reset | gone | kept |
| Power cycle | gone | kept |
| Closing and reopening the page | gone | kept |

The RAM disk is made afresh every time HydraOS starts, whatever the reason. The browser keeps the SD card. Some
students report that the SD card's file went too. They have usually pressed **New** or **Samples** in Setup, or
are on a browser that clears its storage.

As for the guesses, many students expect a reset to keep both files, and closing the page to lose both. The useful
surprise is that a reset empties `/ram`, just as switching off does.

**5.** As it comes, the emulator is a 2.0A board, with a Vera X card in slot 0, with its keyboard and mouse. It has
a clock chip and three RAM modules. The sample SD card is in reader 0, and there's no card in the Vera X's own slot.

**6.** With the Vera X, `ps` has three more lines: `vid`, the screen's driver; a second `cons`, the screen's console;
and a second `{{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}`, the shell on the screen. The other drivers' numbers move, to make room. Without a Vera X, the
two drivers start, find nothing to look after, and end.

**7.** As it comes, the file is `hydra-sd0.img`, in the browser's downloads. A card that was loaded from a file
keeps that file's name. After the load and the power cycle, `/sd/0/a.txt` is still there, because the file holds
the whole card. The later sheets' **SAVE YOUR WORK** boxes use this routine.

**Questions.**

1. An emulator is a program that makes one computer behave like another, by imitating its chips. The processor,
   the memory, the devices and HydraOS itself are the same, and so is every program. What's different is that
   there's no soldering and there are no real pins or sockets. The "serial cable" is perfect, the SD cards are
   files, and it can run faster than real.
2. On the SD card, `/sd/0`. It's the only place that survived all three.
3. Reset presses the reset button, and HydraOS starts again. Power cycle switches off and on. That does the same,
   and everything in memory is lost too. To a student, the visible difference is small, because both empty the
   RAM disks. That's the point.
4. **Save card** gives a file holding the whole card. **Load…** on the other computer brings it back.

**Challenge.** <kbd>CTRL</kbd>-<kbd>A</kbd> <kbd>S</kbd> shows every task and what it's doing.
<kbd>CTRL</kbd>-<kbd>A</kbd> <kbd>B</kbd> stops the processor between two instructions. Then `r` shows its
registers at that instant, and `c` lets it carry on.

## Lab 3. First Steps

**1.** Many students guess `echo` and `{{hybasic: PRINT 2 + 3 ~ hylang: (+ 2 3) ~ hyforth: 2 3 + .}}` right, and have no idea about `free`. That's fine. The guess is
there to make them look hard at what comes back. The date is the Hydra's own, so a student's is today's. On a Hydra
whose clock has never been set, it starts at 2000-01-01 when the Hydra does.

<!-- if hybasic -->
```session
0:/> date
2026-10-12 09:41:20
0:/> echo Hello, Hydra!
Hello, Hydra!
0:/> ls /sd/0
bench/   bin/     lib/     pages/   sample/  songs/
0:/> PRINT 2 + 3
 5
0:/> free
ram     384 KB a task (3 modules)
shared  1024 KB, 512 KB in segments (1), 512 KB free
```
<!-- if hylang -->
```session
0:/> date
2026-10-12 09:41:24
0:/> echo Hello, Hydra!
Hello, Hydra!
0:/> ls /sd/0
bench/   bin/     lib/     pages/   sample/  songs/
0:/> (+ 2 3)
=> 5
0:/> free
ram     384 KB a task (3 modules)
shared  1024 KB, 512 KB in segments (1), 512 KB free
```
<!-- if hyforth -->
```session
0:/> date
2026-10-12 09:41:21
0:/> echo Hello, Hydra!
Hello, Hydra!
0:/> ls /sd/0
bench/   bin/     lib/     pages/   sample/  songs/
0:/> 2 3 + .
5
0:/> free
ram     384 KB a task (3 modules)
shared  1024 KB, 512 KB in segments (1), 512 KB free
```
<!-- end if -->

**2.**

<!-- if hybasic -->
```session
0:/> dat
rc: dat: not found
0:/> LS
rc: LS: not found
0:/> PRNT 2 + 3
rc: PRNT: not found
0:/> PRINT 2 plus 3
 2  0  3
0:/> cat /ram/nothing
cat: /ram/nothing: not found
```

| The message | Which means |
|---|---|
| `rc: dat: not found` | There's no program called `dat` |
| `rc: LS: not found` | Capitals count. The program is `ls` |
| `rc: PRNT: not found` | HyBASIC has no word `PRNT`, so the line went to rc, which looked for a program of that name |
| `2  0  3` | No message at all. HyBASIC took `plus` for a variable that has never been given a value, which is 0. So it printed three numbers. A wrong answer with no message is the worst kind of mistake |
| `cat: /ram/nothing: not found` | The program `cat` ran, and couldn't find that file |
<!-- if hylang -->
<!-- session-script
dat
LS
cat /ram/nothing
(plus 2 3)
!line (+ 2 3
!line )
-->

```session
0:/> dat
rc: dat: not found
0:/> LS
rc: LS: not found
0:/> cat /ram/nothing
cat: /ram/nothing: not found
0:/> (plus 2 3)
=> Error: Unbound Symbol 'plus'
0:/> (+ 2 3
        ) <)
=> 5
```

| The message | Which means |
|---|---|
| `rc: dat: not found` | There's no program called `dat` |
| `rc: LS: not found` | Capitals count. The program is `ls` |
| `cat: /ram/nothing: not found` | The program `cat` ran, and couldn't find that file |
| `Error: Unbound Symbol 'plus'` | The line is hylang's, and hylang knows no function of that name. The name is `+` |
| No message, and a prompt that shows `)` | The line isn't finished. hylang is waiting for the `)`, and the prompt says so. A student who types `)` gets the answer. One who types anything else gets the same prompt again |
<!-- if hyforth -->
<!-- session-script
dat
LS
cat /ram/nothing
2 3 plus .
!line : hello 2 3
!line ;
-->

```session
0:/> dat
rc: dat: not found
0:/> LS
rc: LS: not found
0:/> cat /ram/nothing
cat: /ram/nothing: not found
0:/> 2 3 plus .
plus ?
0:/> : hello 2 3
        ;
```

| The message | Which means |
|---|---|
| `rc: dat: not found` | There's no program called `dat` |
| `rc: LS: not found` | Capitals count. The program is `ls` |
| `cat: /ram/nothing: not found` | The program `cat` ran, and couldn't find that file |
| `plus ?` | The line starts with a number, so it's HyForth's, and HyForth knows no word `plus`. The name is `+` |
| No message, and no prompt | `:` starts a new word, and it isn't finished. HyForth is waiting for the `;`, and the next line starts further in. Everything typed until then goes into the word |
<!-- end if -->

`LS` is the {{hybasic: fourth ~ hylang: fifth ~ hyforth: fifth}} line back. When it's fixed to `ls`, it lists the directory the student is in. At the `0:/>` prompt, that's
the top of the SD card.

**3.** <kbd>CTRL</kbd>-<kbd>C</kbd>.

**4.** It prints each line back as soon as <kbd>RETURN</kbd> is pressed. <kbd>CTRL</kbd>-<kbd>D</kbd> at the start
of a line ends it.

**5.**

| To start it | Its prompt | To leave it |
|---|---|---|
| `basic` | `>` | `SYSTEM` |
| `rc` | `%` | `exit` |
| `cat` | None. It just waits | <kbd>CTRL</kbd>-<kbd>D</kbd>, or <kbd>CTRL</kbd>-<kbd>C</kbd> |
| `man ls` | `--more--` | <kbd>Q</kbd> |

**6.** <kbd>CTRL</kbd>-<kbd>O</kbd> and then <kbd>RETURN</kbd> saved it. <kbd>CTRL</kbd>-<kbd>X</kbd> left.

**7.** The line shows the file's mode, which says who may read and write it. Then come the disk it's on (`f0`, which is
HydraFS on card 0), its length in bytes, when it was last changed, and its name. The prompt shows the student's own
directory, such as `0:/bob>`.

**8.** The first time, four tasks each print a line of a song a letter at a time. Nothing keeps them apart, so
their letters are shuffled together. With a lock, called a mutex, held for a whole line, each line comes out whole.
The lines come in whatever order the tasks happened to run. With a baton passed from one task to the next, the
lines come out whole and in order.

**Questions.**

1. A prompt is the program's sign that it's ready for a line. The Hydra's prompt also shows the current directory.
2. Just `two`, because `>` starts the file afresh each time. With `>>`, the file has both lines: `one`, then `two`.
3. It's made of memory, and is emptied at every reset and power-off. Use `/sd/0`, the SD card, or `/pc` if there's
   no card reader.
4. Any of these: the name is misspelled; there's a capital letter where a small one should be; the file is in
   another directory, so it needs its path; or {{hybasic: the first word was meant for HyBASIC, and it's spelled wrongly. ~ hylang: the line was meant for hylang, and its first parenthesis is missing. ~ hyforth: the line was meant for HyForth, and its first word is misspelled.}}
5. In Chapter 13 of the manual, under W. The commands are in alphabetical order.

<!-- if hybasic -->
**Challenge.** The program prints the name for ever, because line 20 always goes back to line 10.
<kbd>CTRL</kbd>-<kbd>C</kbd> stops it, and HyBASIC says `Break in line 10`. The number is the line it was at, so it may
say 20. With a `;` at the end of line 10, there's no new line after each name, so they fill the screen.
<!-- if hylang -->
**Challenge.** It prints the name for ever, because `T` is always true. <kbd>CTRL</kbd>-<kbd>C</kbd> stops it, and hylang says
`=> Error: interrupted`. `print` starts a new line after each name, and `write` doesn't, so with `write` the names fill the
screen. A space inside the quotes, as in `(write "Sam ")`, keeps them apart.
<!-- if hyforth -->
**Challenge.** It prints the name for ever, because `again` always goes back to `begin`. <kbd>CTRL</kbd>-<kbd>C</kbd> stops it, and HyForth
says `interrupt`. The word `me` is still there, and can be run again. `cr` starts a new line after each name. Without it, the names
fill the screen.
<!-- end if -->

## Lab 4. From Power to Prompt

**1.**

```session
0:/> cat /dev/kmesg | head -6

Hydra-16: kernel ABI 2
POST ZP:0 ST:0 OS:0 HI:0 SH:S W:0
RAM U:0 F0:0/00/0000 F4:0/00/0000 F8:0/00/0000 FC:0/00/0000 00:0/00/0000 10:0/00/0000 20:0/00/0000
POST ok
RAM modules: 03
```

**2.** Students often guess one, or sixteen. On the manual's Hydra it's {{hybasic: ten, with `ps` itself ~ hylang: ten, with `ps` itself ~ hyforth: nine}}. A Hydra with no Vera X
has {{hybasic: seven ~ hylang: seven ~ hyforth: six}}, because it has no `vid`, no second `cons` and no second shell (Lab 2, step 6). The cpu times may differ. So
may the drivers' numbers, on a Hydra with other cards.

<!-- if hybasic -->
```session
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         18.2     0  kernel
   1  wait    -          0.1     1  basic
   2  event   -          0.1     2  basic
   3  ready    1         0.0     1  ps
  10  sleep   -          0.3    10  cons
  11  event   -          0.1    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.1    15  storage
```

| Task | Name | State | What it's for |
|---|---|---|---|
| 0 | `kernel` | `ready` | The kernel's own task. It also runs when nothing else can |
| 1 | `basic` | `wait` | The shell you're typing at, waiting for `ps` to end. `init` set the system up in this task, and then became the shell |
| 2 | `basic` | `event` | The shell on the Vera X's screen, waiting for a key |
| 3 | `ps` | `ready` | The command itself, which is running now. It's gone as soon as it has printed the list |
| 10, 11 | `cons` | `sleep`, `event` | The drivers of the two consoles: the screen's, and the serial port's |
| 12 to 15 | `vid`, `snd`, `kdev`, `storage` | `idle`, and `sleep` for `kdev` | The other drivers. They look after the Vera X's screen, the sound, the kernel's devices and the pins, and the disks |
<!-- if hylang -->
```session
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         13.7     0  kernel
   1  wait    -          4.1     1  hylang
   2  event   -          4.1     2  hylang
   3  ready    1         0.0     1  ps
  10  sleep   -          0.3    10  cons
  11  event   -          0.0    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.6    15  storage
```

| Task | Name | State | What it's for |
|---|---|---|---|
| 0 | `kernel` | `ready` | The kernel's own task. It also runs when nothing else can |
| 1 | `hylang` | `wait` | The shell you're typing at, waiting for `ps` to end. `init` set the system up in this task, and then became the shell |
| 2 | `hylang` | `event` | The shell on the Vera X's screen, waiting for a key |
| 3 | `ps` | `ready` | The command itself, which is running now. It's gone as soon as it has printed the list |
| 10, 11 | `cons` | `sleep`, `event` | The drivers of the two consoles: the screen's, and the serial port's |
| 12 to 15 | `vid`, `snd`, `kdev`, `storage` | `idle`, and `sleep` for `kdev` | The other drivers. They look after the Vera X's screen, the sound, the kernel's devices and the pins, and the disks |
<!-- if hyforth -->
```session
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         17.9     0  kernel
   1  ready   -          0.2     1  forth
   2  event   -          0.2     2  forth
  10  sleep   -          0.3    10  cons
  11  event   -          0.0    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.6    15  storage
```

| Task | Name | State | What it's for |
|---|---|---|---|
| 0 | `kernel` | `ready` | The kernel's own task. It also runs when nothing else can |
| 1 | `forth` | `ready` | The shell you're typing at. `init` set the system up in this task, and then became the shell |
| 2 | `forth` | `event` | The shell on the Vera X's screen, waiting for a key |
| 10, 11 | `cons` | `sleep`, `event` | The drivers of the two consoles: the screen's, and the serial port's |
| 12 to 15 | `vid`, `snd`, `kdev`, `storage` | `idle`, and `sleep` for `kdev` | The other drivers. They look after the Vera X's screen, the sound, the kernel's devices and the pins, and the disks |
<!-- end if -->

The states come and go. A driver that's `sleep` in one list may be `idle` in the next, so either is right.

<!-- if hybasic hylang -->
**3.** Yours is the `{{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}` that's in `wait`, because it's waiting for `ps`. At the PC that's task 1, and at the
screen it's task 2. The other seat's shell is in `event`, waiting for a key, unless somebody there is running
something.

The "parent" column says so too. The parent of `ps` is the shell that started it. By the
time you read the list, `ps` has ended, and its number is free for the next command.
<!-- if hyforth -->
**3.** Yours is the `forth` that's `ready`, because it's the one that's doing something. At the PC that's task 1, and at the
screen it's task 2. The other seat's shell is in `event`, waiting for a key, unless somebody there is running
something.

Your shell lent its own task to `ps`, so task 1 was making the list as it was printed, and `ps` has no line in it. HyForth does that with
most of the Hydra's own commands, because it's quicker than making a task for each (section 9.5). A command with `&` after it does
get a task, as step 4 shows.
<!-- end if -->

**4.**

<!-- if hybasic -->
<!-- session-script
sleep 60 &
ps
kill 3
ps
-->

```session
0:/> sleep 60 &
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         18.8     0  kernel
   1  wait    -          0.1     1  basic
   2  event   -          0.1     2  basic
   3  sleep    1         0.0     3  sleep
   4  ready    1         0.0     1  ps
  10  sleep   -          0.3    10  cons
  11  event   -          0.1    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.1    15  storage
0:/> kill 3
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         20.7     0  kernel
   1  wait    -          0.1     1  basic
   2  event   -          0.1     2  basic
   4  ready    1         0.0     1  ps
  10  sleep   -          0.3    10  cons
  11  event   -          0.1    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.2    15  storage
```
<!-- if hylang -->
<!-- session-script
sleep 60 &
ps
kill 3
ps
-->

```session
0:/> sleep 60 &
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         14.1     0  kernel
   1  wait    -          4.4     1  hylang
   2  event   -          4.1     2  hylang
   3  sleep    1         0.0     3  sleep
   4  ready    1         0.0     1  ps
  10  sleep   -          0.3    10  cons
  11  event   -          0.1    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.6    15  storage
0:/> kill 3
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         15.4     0  kernel
   1  wait    -          4.9     1  hylang
   2  event   -          4.1     2  hylang
   4  ready    1         0.0     1  ps
  10  sleep   -          0.3    10  cons
  11  event   -          0.1    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.7    15  storage
```
<!-- if hyforth -->
<!-- session-script
sleep 60 &
ps
kill 3
ps
-->

```session
0:/> sleep 60 &
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         18.5     0  kernel
   1  ready   -          0.2     1  forth
   2  event   -          0.2     2  forth
   3  sleep    1         0.0     3  sleep
  10  sleep   -          0.3    10  cons
  11  event   -          0.1    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.6    15  storage
0:/> kill 3
0:/> ps
task  state   parent     cpu group  name
   0  ready   -         20.3     0  kernel
   1  ready   -          0.2     1  forth
   2  event   -          0.2     2  forth
  10  sleep   -          0.3    10  cons
  11  event   -          0.1    11  cons
  12  idle    -          0.2    12  vid
  13  idle    -          0.0    13  snd
  14  sleep   -          0.1    14  kdev
  15  idle    -          1.7    15  storage
```
<!-- end if -->

`sleep` was in the state `sleep`, with the shell (task 1) as its parent. If both seats started one, the screen's has
task 2 as its parent, and leaves the list only when that seat kills it. After `kill`, it's gone from the list.

The number is 3 on the manual's Hydra, because task 2 is the other console's shell. A student who typed `kill 2` stopped
that shell, and a new one took its place. `sleep` is still in the list. With no Vera X, `sleep` is task 2.

**5.** On the manual's Hydra, each task has 384 KB. That's three RAM modules, at 128 KB each.

```session
0:/> free
ram     384 KB a task (3 modules)
shared  1024 KB, 512 KB in segments (1), 512 KB free
```

**6.** Two numbers a few hundred apart. There are 200 ticks in a second.

**Questions.**

1. Through "windows". A window is a part of the 64K that shows a piece of a bigger memory, and a register chooses
   which piece. $8000 to $9FFF shows one 8K RAM bank at a time, and $A000 to $DFFF shows one 16K bank of ROM.
2. A task is a program that's running, with memory of its own. The T register chooses which task's 32K the
   processor sees. So no ordinary address in one task reaches another task's memory. The kernel changes T at each
   switch, and HydraOS's own programs never write it.
3. First the processor reads the reset vector. Then the power-on self test runs, the drivers start, `init`
   starts, and last the shell starts.
4. A driver is a program that looks after a device, so that other programs don't touch the chips themselves.
   - `cons` looks after the serial port and the windows.
   - `storage` looks after the SD cards and the other disks.
   - `snd` looks after the sound chip.
   - `kdev` looks after the clock, the tasks, the environment and the I/O header, and `vid` the Vera X. A student
     needn't name these two.
5. Another shell starts at once, so there's always a shell to type at. The kernel starts `init` again, and `init`
   becomes the new shell. Without that, one mistyped `bye` would leave the Hydra with no way in.
6. A timer in the VIA interrupts the processor 200 times a second. On each tick, the kernel can stop the task
   that's running and give another its turn. It also counts the time.

**Challenge.** `mods | wc -l` says 25, which is a heading and twenty-four modules. `forth` is in 1 bank (bank 36),
`basic` in 5 (banks 9 to 13), and `hylang` in 8 (banks 14 to 21). hylang is by far the biggest language to
*implement*, and Forth the smallest. That's one reason Forth was so popular on small machines.

## Lab 5. Talking to the Shell

<!-- if hybasic -->
**1.** `date`, `echo` and `pets` are commands. The rest is HyBASIC. The guess that goes wrong is usually the last one.
`pets` alone isn't a statement of HyBASIC, so it went to rc, and rc says there's no such program. The two `pets + 1`
lines show the difference best. `PRINT` works out a sum. `echo` only repeats the words it's given.

```session
0:/> date
2026-10-12 09:41:20
0:/> PRINT DATE$
2026-10-12
0:/> pets = 3
0:/> PRINT pets + 1
 4
0:/> echo pets + 1
pets + 1
0:/> pets
rc: pets: not found
```
<!-- if hylang -->
**1.** The three lines that start with a parenthesis are hylang. `date`, `echo` and `pets` are commands. The guess that
goes wrong is usually the last one. A name alone isn't a line of hylang at this prompt, so it went to rc, and rc says
there's no such program. The two `pets + 1` lines show the difference best. `(+ pets 1)` works out a sum. `echo` only
repeats the words it's given. `date` and `(date)` both know the time. The command prints it, and the function gives it as a
string, which is why it's in quotes.

```session
0:/> date
2026-10-12 09:41:24
0:/> (date)
=> "2026-10-12 09:41:25"
0:/> (def {pets} 3)
=> NIL
0:/> (+ pets 1)
=> 4
0:/> echo pets + 1
pets + 1
0:/> pets
rc: pets: not found
```
<!-- if hyforth -->
**1.** `date` and `echo` are commands. The rest is HyForth, because the first word of each line is a number, or a word that HyForth knows.
`pets` wasn't one until `variable pets` made it. The last two lines show the difference best. `pets @ 1+ .` fetches the
number, adds 1 and prints the answer. `echo` only repeats the words it's given. `pets` alone is HyForth too. It leaves a number on the stack,
which says where in memory the variable is. Lab 21 explains it.

```session
0:/> date
2026-10-12 09:41:21
0:/> 2 3 + .
5
0:/> variable pets
0:/> 3 pets !
0:/> pets @ 1+ .
4
0:/> echo pets @ 1+
pets @ 1+
```
<!-- end if -->

**2.** `3`. The `<` makes `wc` read the file as its input, as if it had been typed.

<!-- session
echo one >/ram/n.txt
echo two >>/ram/n.txt
echo three >>/ram/n.txt
-->

```session
0:/> cat /ram/n.txt
one
two
three
0:/> wc -l </ram/n.txt
      3
```

**3.** The first line says 73, the number of programs on the ROM disk. The second says 10, the number of names in
`/sd/0/sample`. The third prints the three words in alphabetical order.

<!-- session
echo one >/ram/n.txt
echo two >>/ram/n.txt
echo three >>/ram/n.txt
-->

```session
0:/> ls /rom/bin | wc -l
     73
0:/> ls /sd/0/sample | wc -l
     10
0:/> cat /ram/n.txt | sort
one
three
two
```

**4.** The first shows the names backwards, from `xmodem` to `as`, a screenful at a time. The second shows only the names with a
`k` in them. The third puts the six lines in order, so that `uniq` can drop the second of each pair.

<!-- session
echo one >/ram/n.txt
echo two >>/ram/n.txt
echo three >>/ram/n.txt
-->

```session
0:/> ls /rom/bin | grep k
bankrun
fsck
kill
mkdir
mkfs
walk
0:/> cat /ram/n.txt /ram/n.txt | sort | uniq
one
three
two
```

**5.** `&&` runs the second command only if the first worked. `||` runs it only if the first failed. So the first line
prints `there`, and the last two print `not there`. The last line also hides the error message.

```session
0:/> ls /rom >/dev/null && echo there
there
0:/> ls /nowhere >/dev/null && echo there
ls: /nowhere: not found
0:/> ls /rom >/dev/null || echo not there
0:/> ls /nowhere >/dev/null || echo not there
ls: /nowhere: not found
not there
0:/> ls /nowhere >[2]/dev/null || echo not there
not there
```

**6.**

```session
0:/> ls /rom/bin/s*
/rom/bin/scom   /rom/bin/sed    /rom/bin/seq    /rom/bin/setup  /rom/bin/slay
/rom/bin/sleep  /rom/bin/sort   /rom/bin/start  /rom/bin/sum
0:/> ls /rom/bin/[x-z]*
/rom/bin/xargs   /rom/bin/xd      /rom/bin/xmodem
0:/> echo /rom/*
/rom/README /rom/bin /rom/doc /rom/lib /rom/songs
0:/> echo '/rom/*'
/rom/*
```

`/rom/bin/??` lists the fourteen programs with two-letter names: `as`, `cp`, `db`, `df`, `du`, `ed`, `ls`, `mv`, `ns`,
`ps`, `rm`, `tr`, `wc` and `xd`. The last two lines show who works a pattern out. rc does, before `echo` ever sees it, and
quotes tell rc to leave it alone.

**Questions.**

<!-- if hybasic -->
1. By how the line begins. It's HyBASIC if it starts with a line number, a `?`, one of HyBASIC's own words, or a name
   and an `=`. Otherwise it's a command, and goes to rc. A `%` at the start sends a line to rc, whatever comes next. A
   few words belong to both, such as `mkdir` and `play`. HyBASIC takes those only when what follows them is HyBASIC,
   such as a string in double quotes.
<!-- if hylang -->
1. By how the line begins. It's hylang if it starts with `(`, `{` or `[`, or with one of the short forms, such as `:(`.
   Otherwise it's a command, and goes to rc. So `pets` alone is a command. To see its value, type `(print pets)`, or use it in
   a sum, as `(+ pets 1)` does.
<!-- if hyforth -->
1. By the first word of the line. It's HyForth if that's a number, or a word that HyForth knows, one of the student's own words
   too. Otherwise it's a command, and goes to rc. A `%` at the start sends a line to rc, whatever comes next. So a word of your own
   can hide a command of the same name, until the shell ends.
<!-- end if -->
2. `>` starts the file afresh each time, so only the last line is there. `>>` adds to the end. Use `>` for a new
   result, and `>>` for a list or a log that grows.
3. To `/dev/null`, a file that throws away whatever is written to it. `2` is the number of the **standard
   error** file. Programs write their error messages there, and their results to file 1, so that the two can be
   sent to different places.
4. It looks in each directory in `$path`, in order. First comes `.`, the current directory, and then `/bin`.
   `whatis ls` says `/bin/ls`.
5. `ls /rom/bin/s* | wc -l`, or `ls /rom/bin | grep '^s' | wc -l`. Both say 9.

**Challenge.**

```session
0:/> ls /rom/bin | sort -r | head -3
xmodem
xd
xargs
0:/> ls /rom/bin | grep e | wc -l
     29
```

What sets the limit? Each program in a pipeline is a task, and the Hydra has sixteen. So count the lines that `ps`
<!-- if hybasic hylang -->
shows, and take them from sixteen. On the manual's Hydra, ten are in use: the kernel, six drivers, a {{language}} at each
console, and `ps` itself. A pipeline needs an rc to look after it, which takes the place of `ps`. That leaves six. With
no Vera X, seven are in use, and that leaves nine. For
<!-- if hyforth -->
shows, and take them from sixteen. On the manual's Hydra, nine are in use: the kernel, six drivers, and a HyForth at each
console. A pipeline needs an rc to look after it, which makes ten. That leaves six. With
no Vera X, seven are in use, and that leaves nine. For
<!-- end if -->
a job that needs one program more, send the half-way result to a file in `/ram`, and start a second pipeline from that
file.

## Lab 6. Scripts

<!-- if hybasic -->
**1.** Three lines: `number 1`, `number 2` and `number 3`. `+` can join two strings, or add two numbers, but it can't
join a string to a number. So `STR$` makes the number a string first. Without it, HyBASIC says `type mismatch`. `STR$`
puts a space in front of the number, so the line needs none.

```session
0:/> SHELL "echo number 1"
number 1
0:/> FOR I = 1 TO 3 : SHELL "echo number" + STR$(I) : NEXT I
number 1
number 2
number 3
```

**2.** `0`, `1` and `no`. Students often expect 1 to mean "yes, it worked". It helps to say that there's only one way to
succeed, but many ways to fail, so the numbers above 0 are kept for the failures.

```session
0:/> SHELL "ls /rom" : PRINT STATUS
bin/    doc/    lib/    README  songs/
 0
0:/> SHELL "ls /nowhere" : PRINT STATUS
ls: /nowhere: not found
 1
0:/> SHELL "ls /nowhere >[2]/dev/null" : IF STATUS = 0 THEN PRINT "yes" ELSE PRINT "no"
no
```

**3.** The time is the one when `date` ran. `D$` keeps what was printed then, and nothing changes it.

**4.** The program is HyBASIC, `/bin/basic`. The second line is a comment, for people. HyBASIC skips it, and the line
above it.

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/basic/tour
-->

```session
0:/bob> tour
In /rom there are:
bin/    doc/    lib/    README  songs/
In /ram there are:
bin/  lib/
In /sd/0 there are:
bench/   bin/     bob/     lib/     pages/   sample/  songs/
```
<!-- if hylang -->
**1.** Three lines: `number 0`, `number 1` and `number 2`. `dotimes` counts from 0. With a string first, `+` joins its
arguments into one string, and the number is made into text on the way. `(+ i "echo number ")` has the number first, and it's
an error.

```session
0:/> (sh "echo number 1")
number 1
=> 0
0:/> (dotimes {i 3} (sh (+ "echo number " i)))
number 0
number 1
number 2
=> NIL
```

**2.** `0`, `1` and `"no"`. Students often expect 1 to mean "yes, it worked". It helps to say that there's only one way to
succeed, but many ways to fail, so the numbers above 0 are kept for the failures.

```session
0:/> (sh "ls /rom")
bin/    doc/    lib/    README  songs/
=> 0
0:/> (sh "ls /nowhere")
ls: /nowhere: not found
=> 1
0:/> (if (== 0 (sh "ls /nowhere >[2]/dev/null")) "yes" "no")
=> "no"
```

**3.** The time is the one when `date` ran. `d` keeps what was printed then, and nothing changes it. There's an empty line
after it, because the command's own new line is part of the string. `(str-trim d)` takes it off.

**4.** The program is hylang, `/bin/hylang`. The second line is a comment, for people. hylang skips it, and the line
above it.

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/hylang/tour
-->

```session
0:/bob> tour
In /rom there are:
bin/    doc/    lib/    README  songs/
In /ram there are:
bin/  lib/
In /sd/0 there are:
bench/   bin/     bob/     lib/     pages/   sample/  songs/
```
<!-- if hyforth -->
**1.** `hello`, three times. `sh` leaves a 0, which is the command's status: it worked. That's what the `drop` was for. Without it, `greet`
would leave three numbers on the stack.

```session
0:/> lib hydra
0:/> : greet ( -- ) 3 0 do s" echo hello" sh drop loop ;
0:/> greet
hello
hello
hello
0:/> s" echo hello" sh
hello
0:/> .s
<1> 0
```

**2.** `0`, `1` and `no`. Students often expect 1 to mean "yes, it worked". It helps to say that there's only one way to
succeed, but many ways to fail, so the numbers above 0 are kept for the failures. `if` takes any number but 0 as true, so its first half is
for a command that failed.

```session
0:/> lib hydra
0:/> s" ls /rom" sh .
bin/    doc/    lib/    README  songs/
0
0:/> s" ls /nowhere" sh .
ls: /nowhere: not found
1
0:/> : there? ( -- ) s" ls /nowhere >[2]/dev/null" sh if ." no" else ." yes" then cr ;
0:/> there?
no
```

**3.** Yes. The word runs `date` afresh each time. `drop` throws away the length of the string, and 10 takes its place, so `type` prints
only the first ten letters. That's the date without the time.

```session
0:/> : now ( -- ) s" date" sh-out type ;
0:/> now
2026-10-12 09:41:21
0:/> : today ( -- ) s" date" sh-out drop 10 type cr ;
0:/> today
2026-10-12
```

**4.** The program is HyForth, `/bin/forth`. The second line is a comment, for people. `\` and a space start it, and HyForth skips the rest of
the line. It skips the line above it too.

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/forth/tour
-->

```session
0:/bob> tour
In /rom there are:
bin/    doc/    lib/    README  songs/
In /ram there are:
bin/  lib/
In /sd/0 there are:
bench/   bin/     bob/     lib/     pages/   sample/  songs/
```
<!-- end if -->

**5.** Into `/ram/bin`. `/bin` is a union. A new file made in a union goes into the first of its directories that
allows it, and that's the RAM disk's `bin`. The first `tour` in `/rom` fails, with `rc: tour: not found`. The shell
looks in the current directory, and then in `/bin`, and the script was in neither.

<!-- if hybasic -->
**6.** One way is to add these two lines after the comment:

```text
IF ARG$(1) <> "" THEN SHELL "ls " + ARG$(1)
IF ARG$(1) <> "" THEN END
```

A block `IF` with `END` inside it is neater, for those who did Lab 20's extra steps. Someone may go further, and make
a loop over `ARG$(1)`, `ARG$(2)` and so on, until one is empty.
<!-- if hylang -->
**6.** One way changes only the list that `each` goes through:

```text
(each {d (if (tail args) (tail args) {"/rom" "/ram" "/sd/0"})}
```

`(tail args)` is all the words after the script's name. With none, it's the empty list, which counts as false. This way, the
script takes several directories, and lists them all. A student who used `(snd args)` for the one directory has done what was
asked, as long as `tour` alone still works.
<!-- if hyforth -->
**6.** One way changes only the last three lines:

```text
: all ( -- ) s" /rom" look  s" /ram" look  s" /sd/0" look ;
: tour ( -- ) argc 1 = if all else 1 arg look then ;

tour
```

With no words after the script's name, `argc` is 1. Someone may go further, and put `argc 1 do i arg look loop` in place of
`1 arg look`. Then the script takes several directories, and lists them all.
<!-- end if -->

**Questions.**

1. A line typed at the prompt runs once, and is gone. A script is a file. It's there tomorrow, and anyone can run it.
   Use the prompt for something you want once, and a script for anything you'll want again.
<!-- if hybasic -->
2. `"ls" + "/rom"` is `ls/rom`, with no space, so rc looks for a program of that name, and says `not found`.
<!-- if hylang -->
2. `(+ "ls" "/rom")` is `ls/rom`, with no space, so rc looks for a program of that name, and says `not found`.
<!-- if hyforth -->
2. HyForth gives `setenv ?`. `lib shell` has `setenv` and `sh-out`, and `lib hydra` has `sh`. At the prompt, HyForth is the shell, and the
   shell loads `shell` for itself as it starts. `libs` shows it. A script is run by a HyForth of its own, which has only the
   first four.
<!-- end if -->
3. It's lost, with the rest of the RAM disk. A script to keep goes in `/sd/0/bin`, on the card, which is part of
   `/bin` too. On a card without that directory, make it, and it joins `/bin` after a reset or the command `newns`.
<!-- if hybasic -->
4. `SHELL` lets the command print on the screen. `SHELL$` catches what it prints, and gives it to the program as a
   string. So use `SHELL` to print a list, and `SHELL$`, with `LEN`, to count its letters.

**Challenge.** One way:

```text
#!/bin/basic
' countdown - count down from a number, a second at a time
N = VAL(ARG$(1))
IF N < 1 THEN
  PRINT "usage: countdown number"
  END 1
END IF
FOR I = N TO 1 STEP -1
  PRINT I
  SLEEP 1
NEXT I
PRINT "Lift off!"
```

`VAL("")` is 0, so one test catches a missing number and a silly one. `END 1` ends the script with a status of 1, so
that `&&` and `STATUS` can tell that it failed.
<!-- if hylang -->
4. `sh` lets the command print on the screen, and gives its status. `sh-out` catches what it prints, and gives it to the
   program as a string. So use `sh` to print a list, and `sh-out`, with `len`, to count its letters.

**Challenge.** One way:

```text
#!/bin/hylang
; countdown - count down from a number, a second at a time
(def {n} (try (val (snd args)) 0))
(if (< n 1) (do (print "usage: countdown number") (exit 1)))
(while (> n 0)
  (do
    (print n)
    (sleep 1)
    (set! {n} (- n 1))))
(print "Lift off!")
```

`val` fails if there's no number, or something that isn't one. `try` gives 0 in its place, so one test catches every
mistake. `(exit 1)` ends the script with a status of 1, so that `&&` and `sh` can tell that it failed.
<!-- if hyforth -->
4. `sh` lets the command print on the screen, and leaves its status. `sh-out` catches what it prints, and leaves it on the stack as a
   string. So use `sh` to print a list, and `sh-out` to count its letters, because the number on top of a string is its length.

**Challenge.** One way:

```text
#!/bin/forth
\ countdown - count down from a number, a second at a time
lib args  lib facility
: number-of ( addr n -- n ) 0 0 2swap >number 2drop drop ;
: start ( -- n ) argc 2 = if 1 arg number-of else 0 then ;     \ 0: there's no number
: countdown ( n -- )
  dup 1 < if drop ." usage: countdown number" cr exit then
  begin dup . cr  1000 ms  1- dup 0= until drop
  ." Lift off!" cr ;

start countdown
```

`number-of` leaves 0 for something that isn't a number, so one test catches every mistake. With `lib shell`, `1 exits` in place of `exit` ends
the script with a status of 1, so that `&&` and `sh` can tell that it failed.
<!-- end if -->

## Lab 7. The Tree of Files

**1.** `/rom/lib/forth`, `/rom/lib`, `/rom/songs` and `/`, as the prompts show. The guess that goes wrong is
usually the third. Students think `..` means "back to where I was". It means "the directory above", so `../songs`
is the `songs` beside `lib`, in `/rom`.

```session
0:/> cd /rom/lib/forth
/rom/lib/forth> cd ..
/rom/lib> cd ../songs
/rom/songs> cd /
```

**2.** `/` is at the top, with `rom` under it. `lib` and `songs` are side by side under `rom`, and `forth` is
under `lib`.

**3.** A directory's line starts with `d`. The only file there is `README`, of 2,977 bytes. The directories show a
length of 0.

```session
0:/> ls -l /rom
d-r--r--r-- fx        0 2000-01-01 00:00 bin
d-r--r--r-- fx        0 2000-01-01 00:00 doc
d-r--r--r-- fx        0 2000-01-01 00:00 lib
--r--r--r-- fx     2977 2000-01-01 00:00 README
d-r--r--r-- fx        0 2000-01-01 00:00 songs
```

**4.**

```session
0:/> df
disk  kind   size        free        label
0     sdhc   16380 KB    14308 KB    HYDRA-16
x     rom    591 KB      5 KB        ROM
r     ram    255 KB      252 KB      RAM
s     sram   511 KB      510 KB      SRAM
```

| Disk | What it is | Where it's seen |
|---|---|---|
| `0` | The SD card | `/sd/0` |
| `x` | The ROM disk | `/rom` |
| `r` | The RAM disk | `/ram` |
| `s` | The shared RAM disk | `/sram` |

**5.** The first shows the date and time. The second is a count of ticks, which is different each time. The third
gives 31 names, because the manual's Hydra has eight directories and twenty-three files in `/dev`.

**6.** Nothing, then `scom.zsm`, then nothing again. Nothing was copied. The other seat's `/mnt` was empty all the
time. For a while, `/mnt` was another *name*
for the directory `/rom/songs`.

```session
0:/> ls /mnt
0:/> bind /rom/songs /mnt
0:/> ls /mnt
scom.zsm
0:/> unmount /mnt
0:/> ls /mnt
```

**7.** Five lines, so `/bin` is five directories seen as one.

```text
bind -c '#fr/1/bin' /bin
bind -a '#fs/bin' /bin
bind -a '#f/0/bin' /bin
bind -a '#fx/bin' /bin
bind -a '#m/bin' /bin
```

The first is the RAM disk's `bin`, where new files go. That's what the `-c` means. Then come the shared RAM disk's
`bin`, the SD card's, the ROM disk's, and the programs in the paged ROM itself. A card with no `bin` directory gives only four.

At the screen, the first line says `#fr/2/bin`. The rest are the same. So each seat has a RAM disk directory of its
own, 1 for the PC and 2 for the screen, and `/ram` is a different place at each. That's why a file made in `/ram` at
one seat isn't there at the other.

**Questions.**

1. A path is the list of directories that leads to a file from the root. `/ram/notes` starts at the root, so it
   means the same thing everywhere. `notes` starts from the current directory, so it depends on where you are.
2. `.` is the directory you're in, and `..` is the one above it.
3. `/rom`, `/ram`, `/sram`, and `/sd/0`. More cards are seen at `/sd/1` and so on.
4. Any two of the four in step 7. The one that comes first in the union runs, because the directories are
   searched in order.
5. Each seat's shell is a task with a namespace of its own. `bind` changed only the names that this shell sees. The
   other shell's names stayed as they were, so its `/mnt` was still empty. Section 11.5's experiment shows the same
   thing at one seat: a `bind` made inside an `rc` isn't there after `exit`.

**Challenge.** Yes. `-a` adds the new directory *after* the ones already in the union, so it's searched last.
`-b` would put it *before*, so a script of yours with the same name as a command would win.

## Lab 8. Two Consoles, and Windows

**1.** Three lines are different: `group`, `size` and `terminal`. The screen's has one line more, `keyboard screen`.

| | At the PC | At the screen |
|---|---|---|
| `group` | `1` | `2` |
| `size` | `80 24`, or whatever the terminal is | `80 57` |
| `terminal` | `serial` | `screen` |

The first message appeared on the Vera X's screen, and the second in the PC's terminal, in the middle of whatever was
there. A message is only a line written to the other console's file.

**2.** The screen clears, and a new shell says hello. This is a new window, in a new group. It's window 1, and the
window list (<kbd>CTRL</kbd>-<kbd>]</kbd> <kbd>W</kbd>) marks it with a `>`.

**3.** These are what the keys show.

- <kbd>0</kbd> shows window 0, just as it was left.
- <kbd>1</kbd> shows the second window, with its line still there.
- <kbd>W</kbd> lists the windows, each with its number, its group and the program running in it.
- <kbd>N</kbd> shows the next group's window.

**4.** Yes. `ps`, typed in the second window, lists `sleep`. A window isn't a program. It's a screen and a
keyboard for one. The programs in the windows you aren't looking at carry on. Students who guess that `sleep`
stops are thinking of a phone, where an app you can't see is often paused. There are three tasks called `{{hybasic: basic ~ hylang: hylang ~ hyforth: forth}}`: one
for each of this seat's two windows, and one for the other seat. If the other pair has opened a window too, there are
four.

**5.** The screen is split into two columns, one window in each. <kbd>CTRL</kbd>-<kbd>]</kbd> and an arrow key
moves the keyboard between them. For writing and running a program, choose `columns` or `rows`, with the editor in one
window and a shell in the other.

**6.** The name is in the window's heading at the top, after its number. The chrome also shows the bar above it, with
the groups and the time. At the PC, that's once the chrome is on.

**7.** The shell ends, and at once a new one starts in the same window. The kernel starts `init` again, and `init`
becomes the new shell. Window 0 never goes away.

**Questions.**

1. Each window has its own screen and its own shell. The console keeps each screen even while it isn't shown. You
   choose which one the terminal shows, and which gets the keys.
2. A window is one screen with one program at its keyboard. A group is a set of windows that belong to one shell
   session. A group's windows can be shown together, tiled.
3. Press <kbd>CTRL</kbd>-<kbd>]</kbd> twice.
4. It's a file served by the console driver, and it stands for this window's label. The driver serves three more
   like it: `/dev/cons` is the window's keyboard and screen, `/dev/consctl` its settings, and `/dev/wctl` its
   group's layout.

**Challenge.** Once it's set up, a round trip takes about seven keys.

1. <kbd>CTRL</kbd>-<kbd>S</kbd> in the editor saves without asking for the name (the manual's Chapter 13, under
   `edit`). <kbd>CTRL</kbd>-<kbd>O</kbd> and <kbd>RETURN</kbd> do the same in two.
2. <kbd>CTRL</kbd>-<kbd>]</kbd> and an arrow move the keyboard to the shell.
3. <kbd>↑</kbd> and <kbd>RETURN</kbd> run the last command again.
4. <kbd>CTRL</kbd>-<kbd>]</kbd> and the other arrow go back to the editor.

A student who counts many more has typed the command again each time. That's the moment to show them
<kbd>↑</kbd>.

## Lab 9. A Command Hunt

**1.** `wc`, `head`, `tail`, `grep`, `sort`, `more`, `xd`, `cmp`, `df`, `top`, `slay` and `sleep`. Students who
know another system guess `less` for `more`, `hexdump` for `xd`, `diff` for `cmp` and `kill` for `slay`. Those
guesses are worth hearing. They show that a command's name is a choice someone made, and that the manual has the
final word.

**2.**

```session
0:/> wc -l /sd/0/sample/as/hi.s
     84 /sd/0/sample/as/hi.s
0:/> tail -1 /sd/0/sample/as/hi.s
s_end:      .byte       ".", LF, 0
0:/> grep -c PRINT /sd/0/sample/as/hi.s
9
```

`head -3` shows its first three lines, which are comments. `grep -n window` finds the word on lines 3, 8, 21, 64,
65, 73, 74, 75 and 83.

**3.**

<!-- session
echo pear >/ram/fruit
echo apple >>/ram/fruit
echo pear >>/ram/fruit
echo fig >>/ram/fruit
-->

```session
0:/> sort /ram/fruit
apple
fig
pear
pear
0:/> sort -r /ram/fruit
pear
pear
fig
apple
0:/> sort -u /ram/fruit
apple
fig
pear
0:/> wc -c /ram/fruit
     20 /ram/fruit
0:/> xd /ram/fruit
0000000  70 65 61 72 0a 61 70 70 6c 65 0a 70 65 61 72 0a  pear.apple.pear.
0000010  66 69 67 0a                                      fig.
```

(`sort /ram/fruit | uniq` does the same as `sort -u`.)

**4.** `p` is $70. Each line ends with $0A, the new-line character.

**5.** Square brackets mean "you can leave this out". `...` means "as many as you like". The pattern must always
be given.

**Questions.**

1. A command built into the shell. The current directory belongs to a task. A separate program would be a
   separate task. It would change its *own* directory and then end, leaving the shell's where it was.
2. `wc`, `sort`, `grep`, `head` and `uniq` all do.
3. `kill` takes a task's number. `slay` takes a program's name, and stops every task running it.
4. Any three, with reasons. Expect `ls`, `cat`, `edit`, `cp` and `ps`.

**Challenge.** `s` has the most, with nine. `t` has eight, and `c` and `m` have seven:

| Letter | Its programs |
|---|---|
| `c` | `cal`, `calc`, `cat`, `clear`, `cmp`, `compress`, `cp` |
| `m` | `man`, `mkdir`, `mkfs`, `mods`, `more`, `mount`, `mv` |
| `s` | `scom`, `sed`, `seq`, `setup`, `slay`, `sleep`, `sort`, `start`, `sum` |
| `t` | `tail`, `tar`, `tee`, `test`, `time`, `top`, `touch`, `tr` |

Here is one way to find out, trying the likely letters one at a time. `ls /rom/bin/s* | wc -l` says 9. To try every
letter, let a loop do it. This finishes with the winners, since only the best so far is printed:

<!-- if hybasic -->
```text
' letters.bas - which letter do the most programs in /rom/bin start with?
MOST = 0
FOR C = 97 TO 122
  N = VAL(SHELL$("ls /rom/bin/" + CHR$(C) + "* >[2]/dev/null | wc -l"))
  IF N >= MOST AND N > 0 THEN MOST = N : PRINT CHR$(C); N
NEXT C
```
<!-- if hylang -->
```text
; letters.hl - which letter do the most programs in /rom/bin start with?
(def {most} 0)
(each {code (range 97 123)}
  (do
    =(letter (+ "" (code-char code)))
    =(n (val (sh-out (+ "ls /rom/bin/" letter "* >[2]/dev/null | wc -l"))))
    (if (and (> n 0) (>= n most))
      (do (set! {most} n) (print letter n)))))
```
<!-- if hyforth -->
```text
\ letters.fs - which letter do the most programs in /rom/bin start with?
lib hydra  lib shell
variable most   1 most !
: many ( c -- n )               \ How many programs start with that letter
  pad c!  s" x" pad 1 setenv
  s" ls /rom/bin/$x^* >[2]/dev/null | wc -l" sh-out evaluate ;
: letters ( -- )
  [char] z 1+ [char] a do
    i many  dup most @ < if drop else dup most !  i emit space . cr then
  loop ;

letters
```

`evaluate` does a string as if it had been typed. What `wc` prints is a number, so `evaluate` leaves it on the stack. The `^` in the command
keeps `$x` and `*` apart. rc reads `$x*` as something else.
<!-- end if -->

The `>[2]/dev/null` throws away the message from `ls` when no name begins with that letter.
