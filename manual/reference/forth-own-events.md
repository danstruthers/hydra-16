## on-event, off-event

Events; in the `events` library (`lib events`).

#### Stack

```text
on-event    ( xt source event -- )
off-event   ( source event -- )
```

#### Description

An **event** has a source, a cell that says where it comes from; a name, a number that says what it is; and a cell of data.
These two say which words are its **handlers**.

`on-event` adds *xt* to the handlers of that event of that source. A *source* of `true` (-1) stands for every source. The word is
called by `run-events` or `await-event` when the event's turn comes, with the source and the data on the stack:

```text
( source data -- )
```

What it leaves there is dropped. An event can have several handlers, which are called in the order they were given, each finished
before the next begins.

`off-event` takes away every handler of that event of that source; if there's none, it does nothing.

These sources make their own events, while they have a handler:

| Source and event | Comes | Data |
|---|---|---|
| `keys ev-press` | At a key | The key, as `key` gives it |
| *fileid* `ev-ready` | When there's something to read there: a pipe, a device's file, the output of `sh-open`'s command | How many bytes have been read, into `ev-buf`; 0 at the end or at an error, the last time |
| *n* `ev-note` | When the task gets note *n*: 1 is <kbd>CTRL</kbd>-<kbd>C</kbd>, 3 a hangup, 4 an alarm, 16 to 31 programs' own | 0 |
| *source* `ev-error` | When a handler of *source*'s has failed; a timer's source is the timer | The throw code |

#### Errors

| Message | Cause |
|---|---|
| `out of memory` | There are 24 handlers already; or 14 files, besides the keys |

#### Notes

A note that has no handler does what it always does: the word that `on-note` gave has it, or the program ends. With a handler for
`1 ev-note`, <kbd>CTRL</kbd>-<kbd>C</kbd> is an event while the program waits; while a handler is running, it's still the error -28.

A word that has been forgotten, with a `marker`, isn't called.

#### See also

`run-events`, `signal`, `every`, `keys`, `on-note`; section 22.10.

#### Example

```session
0:/> lib events
0:/> event: opened
0:/> : creak ( source data -- ) drop ." Door " . ." creaks." cr ;
0:/> : bark ( source data -- ) 2drop ." Woof!" cr ;
0:/> ' creak true opened on-event  ' bark 1 opened on-event
0:/> 0 2 opened signal  0 1 opened signal  run-events
Door 2 creaks.
Door 1 creaks.
Woof!
0:/> 1 opened off-event  0 1 opened signal  run-events
Door 1 creaks.
```

## event:, signal

Events; in the `events` library (`lib events`).

#### Stack

```text
event:   ( "name" -- )
signal   ( data source event -- )
```

#### Description

`event:` makes a constant, *name*, with a number that no other event has. A program can use numbers of its own instead, from 256 up.

`signal` puts an event at the end of the queue. It doesn't call the handlers: `run-events` and `await-event` do, when they come to
it. An event that nobody has asked for is dropped then.

The queue is taken in **rounds**: what is waiting now, in order, and then what those events' handlers have signalled. Between two
rounds, at each new tick (5 ms), a timer whose time has come, a key or a file has its turn. So a handler that signals its own event
again, to do a long job a piece at a time, keeps nothing else waiting.

#### Errors

| Message | Cause |
|---|---|
| `out of memory` | 31 events are waiting already |

#### See also

`on-event`, `run-events`, `await-event`.

## after, every, cancel

Events; in the `events` library (`lib events`).

#### Stack

```text
after    ( xt ms -- timer )
every    ( xt ms -- timer )
cancel   ( timer -- )
```

#### Description

`after` has `run-events` call *xt* once, *ms* milliseconds from now. `every` has it called again and again, *ms* apart. The word gets
nothing on the stack, and what it leaves there is dropped:

```text
( -- )
```

*ms* is unsigned, 65,535 at most (65 seconds), and is rounded to the system's ticks, 5 ms. The time counts from when the timer
is made, whether `run-events` is running or not, but the word is only called there. If a handler takes so long that several of an
`every`'s turns go by, the word is called once for them.

*timer* is a number that no other timer has had. `cancel` stops that timer; a timer that has finished, or a number that isn't one, does
no harm.

#### Errors

| Message | Cause |
|---|---|
| `out of memory` | There are 16 timers already |

#### See also

`run-events`, `ms`, `clear-events`.

#### Example

```session
0:/> lib events
0:/> variable n  0 n !
0:/> : beat ( -- ) 1 n +! ;
0:/> ' beat 100 every constant heart  1050 run-events-for  n @ .
10
0:/> heart cancel  run-events n @ .
10
```

## run-events, run-events-for, stop-events, clear-events

Events; in the `events` library (`lib events`).

#### Stack

```text
run-events       ( -- )
run-events-for   ( ms -- )
stop-events      ( -- )
clear-events     ( -- )
```

#### Description

`run-events` takes the events from the queue, in order, and calls each one's handlers. When the queue is empty it waits for the next
key, file, note or timer. While it waits, it uses no processor time. It ends when a handler has said `stop-events`, or by itself, when
nothing more can come: nothing is in the queue, there's no timer, and no handler for a key, a note or a file that hasn't ended.

`run-events-for` does the same for *ms* milliseconds at most. With *ms* `true` (-1), there's no limit.

`stop-events` ends the innermost `run-events` as soon as the handler that says it has finished. What is still in the queue stays
there for the next.

`clear-events` forgets everything: the handlers, the timers and the queue. They don't go by themselves when `run-events` ends.

#### Errors

A handler's error is `run-events`' own, unless its source has a handler for `ev-error`.

| Message | Cause |
|---|---|
| `return stack overflow` | A handler has called `run-events` or `await-event`, whose handler has called it again, and so on: four deep is about the most |

#### See also

`on-event`, `every`, `await-event`; section 22.10.

## await-event

Events; in the `events` library (`lib events`).

#### Stack

```text
await-event   ( ms source event -- data flag )
```

#### Description

Waits for one event, in the middle of a word. Meanwhile it does what `run-events` does, so other events' handlers are called and
timers go on. When the event has come, and its handlers, if it has any, have been called, `await-event` leaves its data and `true`. If it
hasn't come after *ms* milliseconds, or if nothing more can come, or `stop-events` was said, it leaves 0 and `false`. With *ms* `true` (-1) there's
no limit.

The event needs no handler: `keys ev-press await-event` looks at the keys by itself.

One used inside another's handler ends first: the outer one goes on when the inner one is done.

#### See also

`run-events-for`, `on-event`, `key`, `ms`.

#### Example

```session
0:/> lib events
0:/> 500 keys ev-press await-event . .
0 0
0:/> event: ready
0:/> : say-ready ( -- ) 42 1 ready signal ;
0:/> ' say-ready 200 after drop
0:/> true 1 ready await-event . .
-1 42
```

## ev-ready, ev-buf

Events; in the `events` library (`lib events`).

#### Stack

```text
ev-ready   ( -- event )
ev-buf     ( -- c-addr )
```

#### Description

`ev-ready` is the event of an open file that has something to read; the source is its *fileid*. It's for files that a program waits
for: a pipe, a device's file, or the output of a command that `sh-open` started.

What has come is read before the handler is called. The event's data is the number of bytes, 128 at most, and they're at `ev-buf`.
A piece can begin and end in the middle of a line. The next file's bytes go in the same place, so a handler uses them, or copies them,
before it ends.

At the end of the file, or if reading it fails, the data is 0. That's the last time. The file is still open, and is the program's to
close.

#### See also

`sh-open`, `on-event`, `await-event`; section 22.10.

#### Example

```session
0:/> lib events
0:/> : got ( file n -- ) dup . if drop ev-buf 3 type else close-file drop then ;
0:/> s" echo one; sleep 1; echo two" sh-open  ' got over ev-ready on-event  drop constant job
0:/> run-events  job wait
4 one4 two0
```

## keys, ev-press, ev-note, ev-error, ev-time, error-event

Events; in the `events` library (`lib events`).

#### Stack

```text
keys          ( -- source )
ev-press      ( -- event )
ev-note       ( -- event )
ev-error      ( -- event )
ev-time       ( -- event )
error-event   ( -- event )
```

#### Description

The names of the system's own sources and events. `keys` is the source of a key's `ev-press`. `ev-note`'s source is the note's number,
and `ev-error`'s is the source whose handler failed.

In a handler for `ev-error`, `error-event` leaves the event that the failing word was handling: `ev-time` if it was a timer's.

#### See also

`on-event`, `throw`; Appendix A, section A.22.

#### Example

```session
0:/> lib events
0:/> : bad ( source data -- ) 1 0 / ;
0:/> : oops ( source data -- ) ." error " . ." from source " . cr ;
0:/> ' bad 5 300 on-event  ' oops 5 ev-error on-event
0:/> 0 5 300 signal run-events
error -10 from source 5
```
