# Chapter 24. Programming the Hydra in hylang

hylang was made for the Hydra. Files, programs, the clock, memory and the system are built into the language, and
libraries add the devices, sound and the screen. This chapter shows you all of them. Then it shows some things that
hylang is unusually good at: waiting for several things at once, stopping a program in the middle, and running code
you don't trust.

> **IN THIS CHAPTER:** You'll use hylang to work the Hydra's files, programs, clock, memory, devices, sound and screen,
> and write programs that wait for keys and times together. **You need:** Chapter 23. Each section leans on the chapter
> about its device (Chapters 15 to 19), which you can read alongside.

## 24.1 Libraries

hylang starts with its own library, `globals`, already loaded. The others are on the ROM disk, in `/lib/hylang`.
`(use "name")` loads one, but only once, so using it again does nothing. `(load "name")` loads a file every time you
ask.

| Library | What it has |
|---|---|
| `gpio`, `i2c`, `spi` | The I/O header's pins, the I²C bus, the SPI devices (section 24.5) |
| `clock`, `disk`, `cons`, `proc`, `pc` | The time chip, the disks, the windows, the tasks, `/pc` |
| `snd` | Sound (section 24.6) |
| `video` | The Vera X's screen: drawing and turtle graphics (section 24.7) |
| `screen` | The terminal's screen: clearing, the cursor, colours |
| `dice` | Dice for games: `(d6)`, `(dice 3 6)` ... |
| `events` | Waiting for keys, times and more, all at once (section 24.9) |
| `talk` | Files that a program answers (section 24.10), and pages that ask questions (section 28.10) |
| `native` | Functions turned into machine code, which are much quicker (section 24.17) |
| `dev` | What the device libraries share |

## 24.2 Files and directories

These are built in:

| Function | What it does |
|---|---|
| `(read-file p)` | The file's contents, as a string |
| `(read-lines p)` | Its lines, as a list of strings |
| `(write-file p x ...)`, `(append-file p x ...)` | Write the values to a file (made, or emptied first), or add them to its end |
| `(ls [p])` | The names in a directory, sorted |
| `(dir [p])`, `(stat p)` | The details of each file, or of one, as a hash of `:name`, `:length`, `:mtime` ... |
| `(exists? p)`, `(dir? p)`, `(file? p)` | Is it there? Is it a directory, or a file? |
| `(mkdir p)`, `(remove p)`, `(rename p q)`, `(copy-file p q)` | Make a directory, or remove, rename or copy a file |
| `(cd [p])`, `(cwd)` | Change the current directory, or say what it is |
| `(glob pattern)` | The paths that match a pattern, like `/rom/lib/*` |

```session
hylang> (write-file "/ram/t.txt" "line one\nline two")
=> NIL
hylang> (read-lines "/ram/t.txt")
=> {"line one" "line two"}
hylang> (ls "/rom")
=> {"README" "bin" "doc" "lib" "songs"}
hylang> (exists? "/rom/lib")
=> T
```

**Streams.** To read or write a file a piece at a time, open a **stream** with `(open p [mode])`. The mode is
`:read` (the usual one), `:write`, `:append` or `:update`. With `:compressed` after `:write`, the new file is a compressed
one (section 16.8). Then:

* `(read-line s)`, `(read-byte s)`, `(read-all s)` and `(read-bytes s n)` read the stream, and give `NIL` at its end.
* `(print-to s x ...)`, `(write-to s x ...)` and `(write-bytes s bytes)` write it.
* `(seek s n)` and `(tell s)` move around it, and `(close s)` closes it.

```session
hylang> (def {s} (open "/ram/u.txt" :write))
=> NIL
hylang> (print-to s "first")
=> NIL
hylang> (print-to s "second")
=> NIL
hylang> (close s)
=> NIL
hylang> (def {r} (open "/ram/u.txt"))
=> NIL
hylang> (read-line r)
=> "first"
hylang> (read-line r)
=> "second"
hylang> (read-line r)
=> NIL
```

With no stream, `read-line`, `read-byte` and `read-all` read the standard input, which is your typing. `(ready
streams [secs])` says which of several streams have something to read. If none has, it waits up to *secs* seconds for
one that does (section 24.9).

## 24.3 Programs

| Function | What it does |
|---|---|
| `(run prog x ...)` | Run a program, with the values as its arguments. Wait, and give its exit code |
| `(sh line [input])` | Run a command line with rc, and give its exit code |
| `(sh-out line [input])` | The same, but give its output, as a string |
| `(sh-open line)` | Start a command line, and give its output as a stream, to read while it runs (section 24.9) |
| `(spawn prog x ...)` | Start a program without waiting, and give its task |
| `(wait task)` | Wait for it to end, and give its exit code |
| `(kill task)` | Stop a task |
| `(pid)` | This task's number |
| `(env [name])`, `(setenv name value)`, `(unsetenv name)` | The environment's variables (`$name` is `(env "name")`) |

```session
hylang> (sh-out "date")
=> "2026-10-12 09:41:22\n"
hylang> (run "echo" "hi" "there")
hi there
=> 0
hylang> (env "path")
=> {"." "/bin"}
```

## 24.4 Time, memory and the system

| Function | What it does |
|---|---|
| `(date [t])` | The date and time, as a string |
| `(date-parts [t])` | A hash of its `:year`, `:month`, `:day`, `:hour`, `:minute`, `:second` and `:weekday` |
| `(time)` | The clock, in seconds since the start of 2000 |
| `(seconds-of y m d [h mi s])` | The seconds since 2000 of a date |
| `(ticks)`, `(tick-rate)` | The tick count (0 to 32,767), and the ticks a second (200) |
| `(sleep s)`, `(sleep-until tick)` | Sleep for *s* seconds, or until a tick. `(sleep 1/10)` sleeps for a tenth |
| `(clock)` | Seconds since hylang started |
| `(key)`, `(key?)` | The next key, as it's pressed (an atom like `:up` for a special key), and whether one is waiting |
| `(free)` | Memory, as `free` shows it, in a hash |
| `(sysinfo)`, `(mods)`, `(ps)`, `(task-info task)` | The system, the ROM's modules, the tasks, a task |
| `(peek addr)`, `(poke addr byte)`, `(peek-word addr)`, `(poke-word addr n)` | Read and write the task's memory |
| `(banks)`, `(bank-alloc n)`, `(bank-free bank n)`, `(bank-read bank off n)`, `(bank-write bank off bytes)` | The task's RAM banks |
| `(seg-create banks)`, `(seg-attach seg)`, `(seg-read ...)`, `(seg-write ...)` | Shared segments |
| `(bind new old ...)`, `(mount dev old ...)`, `(unmount old ...)`, `(ns)`, `(newns)` | The namespace |
| `(note task n)`, `(note-group group n)`, `(on-note f)` | Notes |
| `(hold body ...)` | Run the body without letting other tasks have a turn (for exact timing) |

```session
hylang> (date-parts)
=> <hash>{{:year 2026} {:month 10} {:day 12} {:hour 9} {:minute 41} {:second 22} {:weekday 1}}
hylang> (free)
=> <hash>{{:ram 384} {:shared 1024} {:used 512} {:free 512} {:segments 1}}
```

**System calls.** Every system call has a function, named `sys-` and the call's name. It takes the call's inputs in
the order that Appendix K lists them, and gives the call's output. If there are several outputs, it gives them as a
list. `(sys :name ...)` does the same.

```session
hylang> (sys-getpid)
=> 3
hylang> (sys :ticks)
=> 4533
```

## 24.5 The devices

**The pins: `(use "gpio")`** (section 19.2).

* `(gpio pin)` reads a pin, and `(gpio! pin level)` sets one, making it an output.
* `(gpio-in pin)` and `(gpio-out pin)` set a pin's direction.
* `(gpio-port)` and `(gpio-port! byte)` read and set all eight pins, and `(gpio-ddr! byte)` sets all their
  directions.
* `(gpio-ca1! edge)` and `(gpio-ca2! v)` set the handshake lines, and `(gpio-wait)` waits for CA1.
* `(gpio-state)` reads the `ctl` file.

```session
hylang> (use "gpio")
=> NIL
hylang> (gpio-out 2)
=> NIL
hylang> (gpio! 2 1)
=> NIL
hylang> (gpio 2)
=> 1
```

**The I²C bus: `(use "i2c")`**. `(i2c-devices)` lists the chips that answer. `(i2c-read addr n)` reads *n* bytes
from a chip, and `(i2c-write addr bytes)` writes a list of bytes. `(i2c-reg-size n)` and `(i2c-speed khz)` set the
bus up.

**SPI: `(use "spi")`**. `(spi d bytes)` sends a list of bytes to SPI device *d*, and gives what came back.
`(spi-read d n)` reads *n* bytes, and `(spi-mode d mode)` sets mode 0 or 3.

**The disks: `(use "disk")`**. `(df)` lists the disks, each as a hash, and `(cards)` lists the SD cards.
`(disk-start d)` and `(disk-stop d)` start a card again, or stop a RAM disk.

```session
hylang> (use "disk")
=> NIL
hylang> (cards)
=> {0}
```

**And the rest.**

* `(use "clock")`: `(set-date text)` sets the clock, and `(rtc)` says whether there's a time chip.
* `(use "cons")`: `(window)`, `(windows)`, `(window-size)`, `(new-window)`, `(new-group)`, `(show-window n)`,
  `(shown-window)`, `(window-label)`, `(window-status s)`, `(window-ctl s)`, `(raw-on)`, `(raw-off)`, `(snarf)`,
  `(snarf! s)` and `(beep)` work the console's windows.
* `(use "proc")`: `(task-args task)`, `(task-cwd task)`, `(task-regs task)`, `(task-mem task addr n)` ... read a
  task's `/proc` files. `(speed)` is hylang's own speed, `:fast` or `:slow`, and `(speed :slow)` sets slow mode
  (section 9.2).
* `(use "pc")`: `(pc?)` is `T` if the PC tool is there.

**The terminal: `(use "screen")`**. `(cls)` clears the screen, and `(at col row)` moves the cursor. `(color fg)`
sets the text's colour by its name: `:black`, `:red`, `:green`, `:yellow`, `:blue`, `:magenta`, `:cyan` or `:white`.
`(color fg bg)` sets the background's colour too. `(bold)` and `(plain)` change the style. `(clear-line)`,
`(cursor-off)` and `(cursor-on)` do what they say.

## 24.6 Sound

`(use "snd")` has the same words as HyForth's sound library (section 22.6): `snd-patch`, `snd-note`, `snd-off`,
`snd-level`, `snd-pan`, `snd-bend`, `snd-drum`, `snd-freq`, `snd-glide`, `snd-wave`, `snd-lfo`, `snd-sens`,
`snd-noise`, `snd-reg`, `snd-regs`, `snd-volume`, `snd-claim`, `snd-release`, `snd-reset`, `note-of`, `snd-mml`,
`snd-chord`, and `play` for a song file.

`tune` plays a list of notes. Each note is a name and its beats. Instead of a name, you can give a number, or `NIL`
for a rest. If you like, give the channel and the tempo after the list:

```session
hylang> (use "snd")
=> NIL
hylang> (note-of "A4")
=> 69
hylang> (tune {{"C4" 1} {"E4" 1} {"G4" 2}})
=> NIL
```

## 24.7 Drawing

`(use "video")` has the same drawing words as HyForth's library (section 22.7):

* `bitmap`, `bitmap-off`, `text-off`, `text-on`, `pen`, `plot`, `line`, `box`, `bar`, `circle`, `disc`, `clear`,
  `text` and `border`;
* the turtle's `cs`, `home`, `fd`, `bk`, `rt`, `lt`, `pu`, `pd`, `heading` and `seth`;
* and `vpoke`, `vpeek`, `vram!`, `vram@`, `palette!`, `sprite!`, `sprite-at`, `sprite-off`, `vsync`, `mouse` and
  `mouse-wait`.

`(held? code)` is for games. It gives `T` while a key is held down on the Vera X's keyboard (section 18.9). The code is the character's,
as in `(held? (char-code "z"))`, or 128 for the up arrow, 129 for down, 130 for right and 131 for left. `(keys)` gives a list of all
the keys that are down.

If you type at the serial terminal, `(text-off)` hides the screen's own text, so you see the picture alone, and
`(text-on)` brings the text back. At the screen itself, leave `(text-off)` out, because you couldn't see what you type:

```text
(use "video")
(bitmap 320 8)
(text-off)
(cs)
(fun {spiral n} {dotimes {i n} (do (pen (+ 1 (mod i 15))) (fd (* i 2)) (rt 91))})
(spiral 100)
```

<figure>
<img src="figures/hylang-spiral.png" alt="A square spiral in many colours, each side a little longer and turned 91 degrees">
<figcaption>Figure 24-1. A spiral from hylang. Turning 91 degrees, not 90, makes the squares twist.</figcaption>
</figure>

## 24.8 Numbers

hylang's numbers are Chapter 20's, written the way Chapter 20 writes them. `(base)` reads the base, and `(base "x")`
sets it. `(digits)` reads the precision of `sqrt`, `exp`, `log`, `sin`, `cos`, `tan`, `atan`, `pi` and `pow`, and
`(digits n)` sets it:

```session
hylang> (digits 30)
=> 12
hylang> (sqrt 2)
=> 1.41421356237309504880168872421
```

Setting the precision gives back the one before. For bits, there are `bit-and`, `bit-or`, `bit-xor`, `bit-not`,
`shl`, `shr` and `bit?`. `(hex n)` and `(bin n [width])` write a number's digits. `lo`, `hi`, `word`, `bytes` and
`from-bytes` work with bytes.

## 24.9 Waiting for several things: events

`(key)` waits for a key, and `(sleep 1)` waits for a second. An egg timer has to wait for both at once: for the next
second, and for your finger on a key, whichever comes first. While it's in `key`, it can't count the seconds; while
it's in `sleep`, it doesn't see the keys.

Something that happens while a program waits is an **event**: a key pressed, a time come. The library `events` turns
the waiting round. You say which function to call for each event, and that function is the event's **handler**. Then
`(run-events)` does all the waiting, and calls each handler as its event comes.

The simplest events are times. `(every 1 f)` calls the function `f` again and again, once a second, and `(after 3.5 f)`
calls it once, three and a half seconds from now:

<!-- session-script
hylang
(use "events")
(fun {ding} {do (print "ding!") (stop-events)})
(fun {boil} {do (every 1 (fn {} {write "tick "})) (after 3.5 ding) (run-events)})
(boil)
!wait 16
-->

```session
0:/> hylang
hylang (danlang on the Hydra-16)
Type 'exit' to Exit

hylang> (use "events")
=> NIL
hylang> (fun {ding} {do (print "ding!") (stop-events)})
=> NIL
hylang> (fun {boil} {do (every 1 (fn {} {write "tick "})) (after 3.5 ding) (run-events)})
=> NIL
hylang> (boil)
tick tick tick ding!
=> NIL
```

`(stop-events)` is what ends `run-events`. Here's the whole egg timer, with keys as well as time. Pressing <kbd>+</kbd>
gives the egg ten more seconds, and <kbd>q</kbd> gives up:

<!-- listing samples/egg.hl -->

```text
; egg.hl - an egg timer, in hylang: + adds ten seconds, q stops it
(use "events")
(def {left} 10)

(fun {tick} {do                         ; A second has gone
  (set! {left} (- left 1))
  (write left " ")
  (if (== left 0) (do (print "\nDing!") (stop-events)))})

(fun {typed source key} {cond           ; A key has been pressed
  {(eq key \+) (do (set! {left} (+ left 10)) (write "+10 "))}
  {(eq key \q) (do (print "\nStopped.") (stop-events))}})

(every 1 tick)
(on :keys :press typed)
(run-events)
```

Run it, and press <kbd>+</kbd> after three seconds:

<!-- session-shown
cd /ram
!file samples/egg.hl
---
hylang egg.hl
!wait 18
!raw +
!wait 75
-->

```text
/ram> hylang egg.hl
9 8 7 +10 16 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0
Ding!
```

* `(on :keys :press typed)` says: when there's a press at the keys, call `typed`. The first argument is the event's
  **source**, which is where it comes from, and the second is its name.
* A handler is called with two arguments: the source, and the event's **data**, which is whatever there is to know
  about it. For a key, that's the key, just as `(key)` would give it: `\q`, or `:up`.
* A timer's function is called with nothing.
* No part of the program asks "is it time yet?" over and over. In `run-events` it takes no processor time at all until
  something happens, so the Hydra's other tasks go at full speed.

| Function | What it does |
|---|---|
| `(on source event f)` | Call `f` when that source's event comes (source `T`: any source's) |
| `(off source event [f])` | Don't any more (without `f`: call none of that event's handlers) |
| `(after secs f)`, `(every secs f)` | Call `f` once, or again and again. The value is the timer's number |
| `(cancel timer)` | Stop that timer |
| `(run-events [secs])` | Wait, and call the handlers, until `stop-events`, or until nothing more can come, or for that long at most |
| `(stop-events)` | End `run-events`, as soon as this handler has finished |
| `(clear-events)` | Forget every handler and every timer |
| `(signal source event [data])` | Say that an event of your own has happened |

Timers and handlers stay when `run-events` ends. If you're trying things at the prompt, `(clear-events)` gives you a
fresh start.

**Events of your own.** Parts of a program can tell each other that something has happened, with no need to know who's
listening. The source and the event can be any atoms you like:

```session
hylang> (use "events")
=> NIL
hylang> (on :door :open (fn {source who} {print who "is at the door"}))
=> NIL
hylang> (on :door :open (fn {source who} {print "Woof!"}))
=> NIL
hylang> (signal :door :open "Ann")
=> NIL
hylang> (run-events)
Ann is at the door
Woof!
=> NIL
```

`signal` doesn't call the handlers itself. It puts the event in a line, and `run-events` takes them from there in
order. When the line is empty and there's no timer, key, note or stream to wait for, nothing more can come, and
`run-events` ends by itself.

**Streams.** A stream (section 24.2) is a source too: its event `:ready` says that there's something to read, or that
the end has come. It goes well with `(sh-open line)`, which starts a command line and gives its output as a stream, to
read while the command is still running. (`sh-out` makes you wait until it's all there.)

<!-- session
hylang
(use "events")
-->

```session
hylang> (fun {got s data} {do =(line (read-line s)) (if line (print "It said:" line) (do (off s :ready) (close s)))})
=> NIL
hylang> (def {cmd} (sh-open "echo one; sleep 1; echo two"))
=> NIL
hylang> (on cmd :ready got)
=> NIL
hylang> (run-events)
It said: one
It said: two
=> NIL
```

At the end of the stream `read-line` gives `NIL`, and then the handler has to be taken `off`, or the event would come
for ever. Without the library, `(ready streams secs)` waits for the first of several streams, and gives a list of those
that have something to read. Any device's file can be one: `/dev/gpio/ca1` (section 19.2), for example, is ready when
its pin has changed.

**A long job, a piece at a time.** Events of your own go in **rounds**. First come the ones that are waiting now, in
order, and then the ones that their handlers have signalled. Between two rounds, a timer, a key or a stream gets its
turn. So a handler can do a little of a long job, and then signal its own event again to do some more. Nothing else is
kept waiting. The sample `primes.hl` works like that.

**When something goes wrong.** An error in a handler ends `run-events`, and is its value. If you'd rather deal with it,
ask for the event `:error` of the same source: its data is a hash with the error's `:message`.
<kbd>CTRL</kbd>-<kbd>C</kbd> stops the program as usual, unless you ask for that too. It's a note (section 9.5), and
notes are events: `(on :notes :interrupt f)`.

**More to read.** Four bigger programs are on the SD card, in `/sd/0/sample/events`. Run one with `hylang` and its
path. `stopwatch.hl` is a stopwatch, and `react.hl` tests how quick you are. `jobs.hl` runs several commands at once,
and shows each one's output as it comes. `primes.hl` looks for prime numbers, and still answers your keys.

> **TRY THIS:** Make the egg timer pause when you press the space bar (`\space`), and go on when you press it again.
> (`every` gives the timer's number. To pause, `cancel` it.)

## 24.10 A file that your program answers

A program can put a file in the tree that isn't kept anywhere. When another program reads it, your function is asked
what should be in it, there and then. Put this in `/ram/time.hl`:

```text
(use "talk")
(answer "time" (fn {question} {+ "It is " (date) "\n"}))
(run-events)
```

`(answer name f)`, from the library `talk`, makes the file `/dev/ask/`*name*. Start the program with `&`, so that it
goes on by itself, and read the file:

<!-- session-shown
cd /ram
echo '(use "talk")' >time.hl
echo '(answer "time" (fn {question} {+ "It is " (date) "\n"}))' >>time.hl
echo '(run-events)' >>time.hl
---
hylang time.hl &
!wait 30
ls /dev/ask
cat /dev/ask/time
!wait 20
cat /dev/ask/time
-->

```text
/ram> hylang time.hl &
/ram> ls /dev/ask
new   time
/ram> cat /dev/ask/time
It is 2026-10-12 09:41:34
/ram> cat /dev/ask/time
It is 2026-10-12 09:41:40
```

(Give hylang a few seconds to start before you look.) Your function gets a string, the question. `cat` only reads, so
its question is `""`. A program that opens the file to read and write can write a question first, and then go back to
the start and read the answer:

<!-- session
cd /ram
echo '(use "talk")' >up.hl
echo '(answer "up" (fn {question} {+ (str-upper question) "!"}))' >>up.hl
echo '(run-events)' >>up.hl
hylang up.hl &
sleep 8
hylang
-->

```session
hylang> (def {f} (open "/dev/ask/up" :update))
=> NIL
hylang> (write-to f "hello")
=> NIL
hylang> (seek f 0)
=> 0
hylang> (read-all f)
=> "HELLO!"
hylang> (close f)
=> NIL
```

(Here the function was `(fn {question} {+ (str-upper question) "!"})`, and the file's name was `up`.)

The file is there for as long as your program is. One program can answer several files, and have timers and keys beside
them: they're all events. Questions and answers can be 8,184 characters long. Since it's a file like any other, a PC
can read it too, if you share the Hydra's files with it (section 11.10).

## 24.11 Waiting in the middle

A handler is called, does its work, and is finished. That's fine for "when this happens, do that". It's awkward for "do
this, *then* wait, *then* do that": each piece needs a handler of its own, and it's hard to see the order they'll run
in.

`(start {...})` runs code that can wait in the middle of a line. When it waits, `start` is finished, and everything
else gets a turn. When what it waited for has come, `run-events` goes on with it from there. `(nap secs)` is the
simplest way to wait. Here are two lights, each going on and off at its own pace:

<!-- session
hylang
(use "events")
-->

```session
hylang> (fun {light name secs} {start {dotimes {i 3} (do (print name) (nap secs))}})
=> NIL
hylang> (light "red" 1)
red
=> NIL
hylang> (light "green" 0.7)
green
=> NIL
hylang> (run-events)
red
green
green
red
=> NIL
```

Each light is an ordinary loop, and neither knows about the other. With `sleep` in place of `nap`, the green one
couldn't begin until the red one had finished.

| Function | What it does |
|---|---|
| `(start {code})` | Run the code until it first waits. `run-events` runs the rest |
| `(nap secs)` | Wait that long |
| `(await source event)` | Wait for one event. Its value is the event's data |
| `(await-any {{source event} ...} [secs])` | Wait for the first of several: its value is `{source event data}`, or `NIL` if none came in that time |

<!-- session
hylang
(use "events")
-->

```session
hylang> (start {do (print "What's your name?") =(name (await :box :typed)) (nap 1) (print "Hello," name)})
What's your name?
=> NIL
hylang> (signal :box :typed "Ann")
=> NIL
hylang> (run-events)
Hello, Ann
=> NIL
```

The names that the code has given with `=(` are still there after a wait, as you'd expect. All the functions that it
calls can wait too, but only inside a `start`. (A handler that wants to wait has a `start` in it.)

> **NOTE:** Code in a `start` runs several times slower than usual. For waiting, that makes no difference. If there's
> something long to work out, put it in a function that's called before the `start`, or in a handler.

## 24.12 Stopping in the middle, and going on later

How can `nap` stop a loop half-way round, and go on with it later? With two functions that are built into hylang, and
you can use them too. `(prompt code)` runs some code. If there's a `(pause f)` in it, everything stops there. All that
was still to be done, as far as the end of the `prompt`, is packed up into a function, and `f` is called with it:

```session
hylang> (prompt (+ 1 (pause (fn {rest} {def {later} rest}))))
=> NIL
hylang> (later 10)
=> 11
hylang> (later 100)
=> 101
```

Take it slowly. hylang wanted to add 1 to something, but where the something should have been, it found a `pause`. What
was still to be done was "take a value, and add 1 to it". That's a function, and here it was given the name `later`.
Calling it with 10 goes on *as if the `pause` had been 10*. You can call it as often as you like: it always goes on
from the same place.

The rest of a run, packed up like that, is called a **continuation**. This one is in the middle of a loop:

```session
hylang> (fun {next rest} {do (def {go} rest) "waiting"})
=> NIL
hylang> (prompt (each {name {"Ann" "Bob"}} (print name "says" (pause next))))
=> "waiting"
hylang> (def {start-again} go)
=> NIL
hylang> (go "hello")
Ann says hello
=> "waiting"
hylang> (go "goodbye")
Bob says goodbye
=> NIL
hylang> (start-again "never mind")
Ann says never mind
=> "waiting"
```

The value of `prompt` is the value of `f`, or, if there was no `pause`, of the code. `(go "hello")` finished the first
turn of the loop, and ran on to the next `pause`. And because `start-again` was still the rest of the loop from Ann on,
the loop could go back in time.

A `pause` with no `prompt` round it is an error, and so is one inside a function that a built-in like `sort` is
calling.

## 24.13 Code you don't trust

A friend sends you a program. If you `load` it, it can do whatever you can: `(remove "/sd/0/bob/diary.txt")`, for
example. You could read all of it first. Or you could run it in a **closed scope**, a room with the door shut, where it
has the names you give it and no others.

`(new-scope names)` makes one. It's a function: give it some code in braces, and the code runs in there.

```session
hylang> (def {room} (new-scope {+ - * print def fun}))
=> NIL
hylang> (room {(* 6 7)})
=> 42
hylang> (room {(remove "/sd/0/bob/diary.txt")})
=> Error: Unbound Symbol 'remove'
```

It isn't that `remove` is forbidden. In that room, there's no such thing. What the code defines there stays there, too:

<!-- session
hylang
(def {room} (new-scope {+ - * print def fun}))
-->

```session
hylang> (room {(fun {double n} {* 2 n}) (double 21)})
=> 42
hylang> (room {(double 4)})
=> 8
hylang> (double 4)
=> Error: Unbound Symbol 'double'
```

**A window in the wall.** If you give the room a function of your own, code in there can call it. It runs as your code,
outside, with everything you have, and only its value goes in:

```session
hylang> (def {guests} {"Ann" "Bob"})
=> NIL
hylang> (fun {sign-in name} {do (set! {guests} (cons name guests)) (len guests)})
=> NIL
hylang> (def {porch} (new-scope {sign-in}))
=> NIL
hylang> (porch {(sign-in "Cat")})
=> 3
hylang> guests
=> {"Cat" "Ann" "Bob"}
hylang> (porch {guests})
=> Error: Unbound Symbol 'guests'
```

So choose with care what you give it. A name in a list of its own, `{limit 10}`, gives a value under that name.

**Limits.** Code can do harm with nothing but `while`: it can go on for ever. A second argument, a hash, says how much
it may take. `:ms` is milliseconds, and `:kb` is K of memory:

```session
hylang> (def {small} (new-scope {while def set! join} #({{:ms 2000} {:kb 8}})))
=> NIL
hylang> (small {(while T 1)})
=> Error: Out of time: more than 2000 ms
hylang> (small {(def {l} {1}) (while T (set! {l} (join l l)))})
=> Error: Out of memory: more than 8 KB
```

With `{:library T}` in that hash, hylang's own library is there as well (`map`, `sum`, and the rest of section B.13),
for the built-ins that you've given.

A web page's program runs in a closed scope, for all of these reasons (Chapter 28).

> **TRY THIS:** Write a function `safe-load` that runs a file of hylang in a closed scope. (`(read (read-file name))`
> gives you all of a file's code, in braces, without running any of it.) Which names would you let a stranger's program
> have?

## 24.14 Values as text: freeze and thaw

`(freeze x)` writes a value as text, and `(thaw text)` makes the value again. In between, the text can go anywhere that
text goes: into a file, or to another Hydra.

```session
hylang> (freeze {1 "two" :three 4/5})
=> "{1 \"two\" :three 4/5}"
hylang> (def {ann} #({{:name "Ann"} {:age 12}}))
=> NIL
hylang> (write-file "/ram/ann.txt" (freeze ann))
=> NIL
hylang> ((thaw (read-file "/ram/ann.txt")) :age)
=> 12
```

You could do nearly the same with `repr` and `eval`, but `eval` *runs* what it reads. `thaw` never does. If somebody
has written `(remove "/sd/0/bob")` in the file, `eval` would do it, and `thaw` says this:

```session
hylang> (thaw "(remove \"/sd/0/bob\")")
=> Error: 'thaw': there's code in it, and no scope to put it in: (remove "/sd/0/bob")
```

Functions can be frozen too, with the names they use. A function is code, so to thaw it you have to say which closed
scope it should live in (section 24.13):

```session
hylang> (def {add-five} (let {{n 5}} (fn {x} {+ x n})))
=> NIL
hylang> (freeze add-five)
=> "(fn {x} {+ x n} {n 5})"
hylang> ((thaw (freeze add-five) (new-scope {+})) 3)
=> 8
```

And so can a continuation (section 24.12). Think what that means: a program can stop in the middle, be written to a
card, and go on next week. This story does it:

<!-- listing samples/story.hl -->

```text
; story.hl - a story that asks you things, and waits as long as you like for the answer
;   hylang story.hl            begins it, or begins it again
;   hylang story.hl ANSWER     goes on from where it was
(def {place} "/ram/story.txt")

; The question shown, and the rest of the story kept in a file
(fun {keep question rest} {do
  (print question)
  (write-file place (freeze rest))})

(def {room} (new-scope {prompt pause fn fun do set if eq + print keep}))
(room {
  (fun {ask question} {pause (fn {rest} {keep question rest})})
  (fun {story} {do
    =(name (ask "A dragon looks up. Who are you, it asks?"))
    =(gift (ask (+ "What have you brought me, " name "?")))
    (if (eq gift "gold")
      (print "I've got plenty of that, says the dragon, and goes back to sleep.")
      (print (+ "A " gift "! Nobody ever brought me a " gift
                " before. You may pass, " name ".")))})})

(if (== (len args) 1)
  (room {(prompt (story))})
  ((thaw (read-file place) room) (snd args)))
```

<!-- session
cd /ram
!file samples/story.hl
-->

```session
/ram> hylang story.hl
A dragon looks up. Who are you, it asks?
/ram> hylang story.hl Ann
What have you brought me, Ann?
/ram> hylang story.hl teapot
A teapot! Nobody ever brought me a teapot before. You may pass, Ann.
/ram> hylang story.hl gold
I've got plenty of that, says the dragon, and goes back to sleep.
```

* Between two of those commands, hylang isn't running at all. Everything the story knows, Ann's name and what comes
  next, is in `story.txt`. (Have a look at it with `cat`.)
* `story` itself is written as if you were sitting there: ask, ask, decide. `ask` does the stopping.
* The code has to be in a closed scope, because `thaw` needs one. Its names are `prompt`, `pause`, what the story uses,
  and one window to the outside: `keep`, which writes the file.
* The last command went back to the second question and answered it differently.

What's frozen can be 8,184 characters long at most, and a frozen run can go on only in the same version of hylang. A
built-in function, a buffer or a stream can't be frozen by itself.

## 24.15 Seals: has anybody changed it?

If you give a text to someone and they give it back, is it still the same? `(seal text key)` puts 64 characters in
front of it, worked out from the text and a **key**, a string that only you know. `(unseal sealed key)` works them out
again. If they agree, it gives you the text. If a single letter has been changed, they don't:

```session
hylang> (def {key} "the old oak at midnight")
=> NIL
hylang> (def {note} (seal "Meet at six. Bring a snack." key))
=> NIL
hylang> note
=> "81D90FBECE42DC2AA95FE568C82FBE830BD5AAB7066870EFD3D6045A0A44B4F0Meet at six. Bring a snack."
hylang> (unseal note key)
=> "Meet at six. Bring a snack."
hylang> (unseal (str-replace note "six" "ten") key)
=> Error: 'unseal': it isn't as it was sealed
```

Someone who doesn't know the key can't work out the right 64 characters for a text of their own. But look at the sealed
note: anybody can still *read* it. A seal hides nothing.

A key must have 16 characters or more, and it should be hard to guess. `(new-key)` makes one of 64 characters by
chance. Write it to a file, because without it you can't open what you've sealed.

> **TRY THIS:** Ann could change `story.txt` with `edit`, and make the dragon give her a gold crown. Seal it in `keep`,
> and unseal it before `thaw`. Where will you keep the key?

## 24.16 hylang as your shell

`hylang -l` makes hylang a login shell (section 10.16). Its prompt shows where you are, like HyForth's, and not `hylang>`.
It decides who gets a line by how the line starts:

* A line that starts with `(`, `{`, `[` or a prefix, such as the `=` of `=(x 3)`, is hylang's.
* Any other line is a command, and goes to rc.

<!-- session --class hylang
-->

```session
0:/> (def {pets} 3)
=> NIL
0:/> (+ pets 1)
=> 4
0:/> echo pets
pets
0:/> pets
rc: pets: not found
0:/> (print pets)
3
=> NIL
```

So a name on its own, such as `pets`, is a command, and rc finds no program of that name. To see what it stands for, `print`
it. A name that you make is hylang's, and a command knows nothing about it. To give one to a command, build the command as a
string, and run it with `sh` (section 24.3), as in `(sh (+ "echo " pets))`.

Each command line gets an rc of its own, which ends with the line. A variable that you set in rc, such as `x=3`, goes with it. `cd`
is the exception. hylang does that one itself, so it lasts.

If you leave out a `)`, the next prompt is spaces, and then the bracket that's missing. Type it, and the expression is
finished. <kbd>CTRL</kbd>-<kbd>C</kbd> doesn't get you out of that prompt.

To make hylang your shell, type
`setup shell hylang`, which writes `/sd/0/lib/shell`, and put your own settings in `/sd/0/lib/hylang/profile.hl`. (`mkdir -p /sd/0/lib/hylang` makes both
directories, if the card hasn't got them.)

## 24.17 Quicker functions: native

hylang is careful. Each time it adds two numbers, it checks what they are, because they could be fractions, or have a hundred
digits. Most of the time you won't notice. But a loop that goes round thousands of times can keep you waiting.

The library `native` is for those loops. It **compiles** a function: it turns it into machine code, the processor's own
language (Chapter 31). You still write the function in hylang. You call it in the same way too:

```session
hylang> (use "native")
=> NIL
hylang> (native {add-up n} {do =(s 0) (dotimes {i n} (set! s (+ s i))) s})
=> NIL
hylang> (add-up 101)
=> 5050
```

`native` looks like `fun`. What's different is what a **native function** knows. It knows whole numbers from -32768 to 32767, `T` and
`NIL`, and that's all. It can't use lists, strings, fractions or hashes, and it can't print. Ordinary hylang does those
jobs, and calls a native function for the work in the middle.

### What it can't do, it says

If you ask for something else, you're told, and nothing is made:

```session
hylang> (use "native")
=> NIL
hylang> (native {shout n} {print n})
=> Error: shout: print can't be used in a native function
hylang> (native {half n} {/ n 2})
=> Error: half: / can't be used in a native function
hylang> (native {test n} {if n 1 2})
=> Error: test: a test that's a number is always true, 0 too: compare it
hylang> (native {down n} {if (> n 0) (down (- n 1)) 0})
=> Error: down: it calls itself, and a native function can't
```

`quot` is the whole part of a division, and `rem` is what's left over, so `half` can be `(quot n 2)`. These are the words
that a native function can use:

| For | Words |
|---|---|
| Sums | `+` `-` `*` `quot` `rem` `min` `max` `1+` `1-` |
| Bits and bytes | `bit-and` `bit-or` `bit-xor` `shl` `shr` `lo` `hi` |
| Tests | `<` `>` `<=` `>=` `==` `!=` `zero?` `one?` `pos?` `neg?` `not` `and` `or` |
| What to do | `if` `do` `while` `dotimes`, `=(x 5)` and `(set! x 5)` |
| Memory | `peek` `poke`, and the buffers' words, below |

It can call other native functions too, if they were made before it. It can use the name of a whole number that you made with `def`, as the
number was when the function was compiled.

### When a number is too big

What happens when a number goes past 32767? Ordinary hylang just uses more memory. A native function does what the processor does. The
number goes round to the other end, and you aren't told:

```session
hylang> (use "native")
=> NIL
hylang> (native {add-up n} {do =(s 0) (dotimes {i n} (set! s (+ s i))) s})
=> NIL
hylang> (add-up 300)
=> -20686
hylang> (native-mode :check)
=> :check
hylang> (native {add-up n} {do =(s 0) (dotimes {i n} (set! s (+ s i))) s})
=> NIL
hylang> (add-up 300)
=> Error: add-up: a number past 16 bits (-32768 to 32767)
```

`(native-mode :check)` puts checks into every function that's compiled after it. They make it slower, but a mistake stops with a
message. So put that line at the top of a new program, and take it out when the program works. `(native-mode :fast)` goes back to
the usual way.

### Buffers

A native function can't use a list, but it can use a **buffer**: a row of bytes, each a number from 0 to 255.
`(native-buffer {marks} 200)` makes one of 200 bytes, and 8,000 is the most. They're numbered from 0. `(marks 3)` gives byte 3, and
`(buffer-put marks 3 75)` changes it. Ordinary hylang can use the same buffer, in the same way. So it can fill the buffer with a program's
numbers, call a native function to do the work, and then print what's in it.

There's an example on the SD card. It finds prime numbers, with a method that's more than two thousand years old, the
**sieve of Eratosthenes**. Write down all the numbers, and cross out every multiple of 2, then of 3, then of 5, and so on. The
numbers that are left are the primes:

<!-- listing ../hydra-os/sdcard/sample/hylang/sieve.hl -->

```text
; sieve.hl - the prime numbers below 6,000, found with a sieve, by native functions: compiled to the processor's own code
;   0:/> hylang /sd/0/sample/hylang/sieve.hl
;   0:/> hylang /sd/0/sample/hylang/sieve.hl plain     the same functions as ordinary hylang: how much longer do they take?
; There's a byte for each number from 0 to 5,999.  All of them start as 1: "it may be a prime".  Then every multiple of 2,
; of 3, of 5 and so on is crossed out: its byte is 0.  The numbers still 1 at the end are the primes.
(use "native")
(if (tail args) (native-mode :plain) NIL)

(native-buffer {maybe} 6000)

; Cross out the multiples of n.  The first is n times n: the smaller ones have been crossed out already, for a smaller number
(native {cross-out n} {do
  =(m (* n n))
  (while (< m 6000) (do
    (buffer-put maybe m 0)
    (set! m (+ m n))))})

; How many primes there are
(native {sieve} {do
  (buffer-fill maybe 1)
  =(n 2)
  (while (< (* n n) 6000) (do
    (if (== (maybe n) 1) (cross-out n))
    (set! n (+ n 1))))
  =(found 0)
  (dotimes {i 6000} (if (> i 1) (set! found (+ found (maybe i)))))
  found})

; From here on it's ordinary hylang, which uses them
(def {start} (ticks))
(def {found} (sieve))
(def {took} (mod (- (ticks) start) 32768))        ; (the ticks begin again at 0 after 32767)
(print (format "{} primes below 6000, in {} hundredths of a second" found (quot (* took 100) (tick-rate))))
(def {last} 5999)
(while (zero? (buffer-get maybe last)) (def {last} (- last 1)))
(print "the last of them:" last)
```

Run it. Then run it again with the word `plain`, which makes the same functions ordinary ones:

```session
0:/> hylang /sd/0/sample/hylang/sieve.hl
783 primes below 6000, in 22 hundredths of a second
the last of them: 5987
0:/> hylang /sd/0/sample/hylang/sieve.hl plain
783 primes below 6000, in 332 hundredths of a second
the last of them: 5987
```

The native one is fifteen times as quick. Not every function gains as much. A loop that only counts is about five times as quick.

> **WATCH OUT:** Without the checks, nobody looks at a buffer's index. If `marks` has 200 bytes, `(buffer-put marks 250 1)`, with the 250 in a variable,
> writes over something else. `(native-mode :check)` finds mistakes like that. So does a look at where each loop stops.

### A file of native functions

Compiling takes time: half a second or so for a short function, and much longer for a big program. So put the native functions of a
program in a file of their own. `(native-load "rules.hl")` compiles that file once, and keeps the machine code beside it, in `rules.nat`. After
that, it only loads `rules.nat`. When you change `rules.hl`, it's compiled again by itself.

The file can have only native functions, native buffers and `(def {name} number)` in it, and some words for big programs, which
the *Technical Reference* explains. Your other functions, `use` and `print` go in the file that loads it. `letters.hl` and `count.hl`, in
`/sd/0/sample/hylang`, show how. They count how often each letter is used in a file. The command `native count.hl` looks for mistakes in a
file without running it (Chapter 13).

### Is it worth it?

Write your program in ordinary hylang first. Is it quick enough? Then leave it alone. If it isn't, find the loop that does most of
the work, and make that native. Put the whole loop inside the native function. Calling a tiny native function thousands of times from
ordinary hylang saves very little, because each call takes time too.

<kbd>CTRL</kbd>-<kbd>C</kbd> stops a native function, as it stops any other. But if your program handles <kbd>CTRL</kbd>-<kbd>C</kbd> itself, with `:notes` events (section 24.9)
or `on-note`, its handler can't run until the native function ends. So keep native functions short in a program like that.

> **TRY THIS:** `sort.hl`, in the same directory, puts 200 marks in order. Copy it to your own directory. Take `(> place 0)` out of it, with the `and`
> round it, and run it with the word `check` after its name. What does it find? Why was that test there? Now run it without `check`. It may look
> as if nothing's wrong, and that's the trouble.
