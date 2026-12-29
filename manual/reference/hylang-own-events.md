## prompt, pause

A special form and a function: stop a run in the middle, and keep the rest of it.

#### Syntax

```text
(prompt code ...)
(pause f)
```

#### Arguments

*code*
: Expressions.

*f*
: A function of one argument.

#### Result

`prompt` gives the value of its last expression; or, if a `pause` stopped it, the value of that `pause`'s *f*.

#### Description

`prompt` evaluates its expressions in turn. When a `pause` is come to in any of them, or in anything they call, the run stops there.
Everything that was still to be done, from the `pause` to the end of the innermost `prompt`, is made into a function, the
**rest**, and *f* is called with it, outside the `prompt`.

Calling the rest with a value goes on from there, as if that had been the value of the `pause`, and gives what the `prompt` would have
given. It runs in a `prompt` of its own, so another `pause` in it stops it in the same way. It can be called once, many times, or never, now or
later, and it starts from the same place each time. The names bound inside the run have the values they had when it stopped, but what has
been changed since with `set!`, or put in a hash, stays changed.

If *f* never keeps the rest, the run is abandoned.

#### Errors

| Message | Cause |
|---|---|
| `'pause': there's no prompt round it, or a built-in is calling the function it's in` | There's no `prompt`; or the `pause` is in a function that a built-in such as `sort` is calling, or is on the other side of a closed scope's wall |

#### Notes

Code in a `prompt` is evaluated as it's written, not compiled: 2 to 15 times slower than usual. Functions defined outside that don't pause
are no quicker for it: they are called from evaluated code, and evaluated too.

`(pause)` with no argument is a function waiting for one, as for any function.

#### See also

`start`, `await`, `freeze`, `new-scope`; section 22.12.

#### Example

```session
hylang> (prompt (* 2 (pause (fn {rest} {def {double} rest}))))
=> NIL
hylang> (list (double 1) (double 21))
=> {2 42}
hylang> (prompt 1 2 3)
=> 3
hylang> (+ 100 (prompt (+ 1 (pause (fn {rest} {rest (rest 5)})))))
=> 107
hylang> (pause print)
=> Error: 'pause': there's no prompt round it, or a built-in is calling the function it's in
```

## new-scope

A function: makes a closed scope, where code has only the names it's given.

#### Syntax

```text
(new-scope names [options])
(scope {x ...})
(scope f x ...)
```

#### Arguments

*names*
: A list of at most 250 items: each is a symbol, which will have the value it has now, or `{name value}`.

*options*
: A hash with any of these keys:

| Key | Value |
|---|---|
| `:library` | Not `NIL`: hylang's own library is in the scope too, a copy of its own |
| `:ms` | How many milliseconds one run there may take |
| `:kb`, `:mb` | How many kilobytes, or megabytes, one run there may add to the memory in use |

#### Result

The scope, which is a function.

#### Description

**`(scope {x ...})`** evaluates the expressions in the scope, in turn, and gives the last one's value. A name there means what the
scope says it means: a name that it wasn't given and hasn't defined is unbound, whatever it is outside. What `def` and `fun`
define there stays there for the next run, and never touches the program's names.

**`(scope f x ...)`** calls the function *f* in the scope, with the scope's limits.

**What crosses.** Values pass in and out: numbers, strings, characters, atoms, errors, lists, buffers, streams, and functions. A hash
passes as a copy. Code does not: a list with a symbol or an S-expression in it, or an `fexpr`, is an error.

**A function runs where it was made**, whoever calls it. A function of the program's that the scope was given runs with all of the program's names and
rights. That is how code in a scope is allowed exactly as much as the program chooses. A function made in the scope and handed out
still has only the scope's names, and its limits.

**Limits.** A run that goes past one ends with an error. `try` in the scope can catch that error, but it comes again at the next call,
until the run has ended. <kbd>CTRL</kbd>-<kbd>C</kbd> is as firm there.

#### Errors

| Message | Cause |
|---|---|
| `Unbound Symbol '`*name*`'` | A name in the list has no value; or the code uses a name that the scope hasn't got |
| `Code can't pass into a scope or out of it: `*x* | *x* is a symbol or an S-expression, or a list with one in it |
| `Out of time: more than `*n*` ms` | The run went past `:ms`. The error's code is `:time` |
| `Out of memory: more than `*n*` KB` | It went past `:kb` or `:mb`. The error's code is `:nomem` |
| `'new-scope': there's no option `*key* | Another key in the hash |
| `'new-scope' expects a list of names`, `... names, or {name value}`, `... a hash of options after the names` | An argument of the wrong kind |

#### Notes

A limit doesn't end a wait: a `sleep`, or a read from the keyboard, is finished first, and then the error comes.

With `:library`, a function of the library works only if the built-ins that it uses were given as well: `square` needs `*`.

`exit` and `on-note` aren't allowed in a scope. `poke`, `poke-word`, `bank-write` and `sys` can change hylang's own memory: given to a
scope, they are a way out of it.

#### See also

`thaw`, `prompt`, `load`, `read`; section 22.13.

#### Example

```session
hylang> (def {room} (new-scope {+ * def {limit 10}} #({{:ms 1000}})))
=> NIL
hylang> (room {(def {x} (* limit 2)) (+ x 1)})
=> 21
hylang> (room {x})
=> 20
hylang> x
=> Error: Unbound Symbol 'x'
hylang> (room {(remove "/ram/x")})
=> Error: Unbound Symbol 'remove'
hylang> (room {{a b}})
=> Error: Code can't pass into a scope or out of it: a
hylang> ((new-scope {while} #({{:ms 200}})) {(while T 1)})
=> Error: Out of time: more than 200 ms
```

## freeze, thaw

Functions: a value as text, and the value again.

#### Syntax

```text
(freeze x)
(thaw text [scope])
```

#### Arguments

*x*
: A number, a string, a character, an atom, `NIL`, `T`, a list or a hash of such values, a function, or the rest of a run that `pause`
  gave.

*text*
: A string that `freeze` made.

*scope*
: A closed scope that `new-scope` made. It's needed if there's code in the text.

#### Result

`freeze` gives a string; `thaw` gives a value like the one that was frozen.

#### Description

`freeze` writes *x* as text that `thaw` can read, whatever the base is set to. A list or a hash is written with all that's in it.
`thaw` makes the value. It runs nothing: an expression in the text is an error, or a part of a function.

**A function** is written with the values of the variables it uses from where it was made. The global functions it calls are written as
their names, and mean whatever has that name in *scope* when it's thawed. It belongs to *scope*, as if it had been made there: it
has those names and those limits, and no others.

**The rest of a run** is written in the same way, with all that it has still to do. Variables and hashes that two parts of it share are
still shared when it's thawed. A program can end, and another can go on with its run.

#### Errors

| Message | Cause |
|---|---|
| `'freeze': a built-in can't be sent: `*x*, `... a buffer ...`, `... a stream ...`, `... an fexpr ...` | A value of a kind that has no text. (In a run or a function, a built-in is written as its name) |
| `'freeze': code isn't data: `*x* | A list with a symbol or an S-expression in it |
| `'freeze': it's too big to send` | The text would be more than 8,184 characters |
| `'freeze': a string of more than 4096 bytes can't be sent` | There's a longer string in it |
| `'thaw': there's code in it, and no scope to put it in: `*x* | A function, a run or an expression, and no *scope* |
| `'thaw' expects one value's text` | An empty text, or one with more than one value |
| `'thaw': missing }` | The text was cut short |

#### Notes

A run can be thawed only by the same version of hylang. Any other gives an error.

A run that is about 220 calls deep is the most that fits.

A text from someone else can do no more than its scope allows. If it matters that it is unchanged, `seal` it.

`(thaw text)` is the safe way to read data from a file. `repr` and `eval` are not: `eval` runs whatever is there.

#### See also

`seal`, `new-scope`, `pause`, `read`, `repr`; section 22.14.

#### Example

```session
hylang> (freeze #({{:name "Ann"} {:scores {3 4/5}}}))
=> "(hash {:name \"Ann\"} {:scores {3 4/5}})"
hylang> ((thaw "(hash {:name \"Ann\"} {:scores {3 4/5}})") :scores)
=> {3 4/5}
hylang> (def {text} (freeze (let {{n 5}} (fn {x} {+ x n}))))
=> NIL
hylang> text
=> "(fn {x} {+ x n} {n 5})"
hylang> ((thaw text (new-scope {+})) 3)
=> 8
hylang> (prompt (print "Hello," (pause (fn {rest} {def {more} rest}))))
=> NIL
hylang> (freeze more)
=> "(run 1 {{2 0 NIL (the print) \"Hello,\"}} {})"
hylang> ((thaw (freeze more) (new-scope {print})) "Ann")
Hello, Ann
=> NIL
```

## seal, unseal, new-key

Functions: put a seal on a text, which shows if it has been changed.

#### Syntax

```text
(seal text key)
(unseal sealed key)
(new-key)
```

#### Arguments

*text*
: A string.

*key*
: A string of 16 characters or more.

*sealed*
: A string that `seal` made.

#### Result

`seal` gives the text with 64 hex digits in front of it. `unseal` gives the text without them. `new-key` gives a string of 64 hex
digits.

#### Description

The 64 digits are the HMAC-SHA-256 of the text and the key, a number that can't be worked out without the key. `unseal` works them out again, and
gives the text only if they agree.

A seal hides nothing: the text is there for anyone to read. It shows only that the text was sealed by someone who has the key, and hasn't
been changed since. It doesn't show when.

`new-key` makes a key from the board's timing and its random numbers. A key that is to open what was sealed yesterday has to be kept, in a
file.

#### Errors

| Message | Cause |
|---|---|
| `'unseal': it isn't as it was sealed` | The text or its seal has been changed, or the key is another one |
| `'seal': its key is too short (new-key makes one)` | *key* has fewer than 16 characters |
| `'unseal' expects a sealed text and a key` | An argument isn't a string |

#### See also

`freeze`, `thaw`, `grid-talk`; section 22.15.

#### Example

```session
hylang> (def {note} (seal "Pay Ann 5" "sixteen letters!"))
=> NIL
hylang> (len note)
=> 73
hylang> (unseal note "sixteen letters!")
=> "Pay Ann 5"
hylang> (unseal (str-replace note "5" "500") "sixteen letters!")
=> Error: 'unseal': it isn't as it was sealed
hylang> (len (new-key))
=> 64
```

## ready

A function: waits until one of several streams has something to read.

#### Syntax

```text
(ready streams [seconds])
```

#### Arguments

*streams*
: A list of streams open for reading. The atom `:keys` can be one, and stands for the keyboard.

*seconds*
: How long to wait at most. 0 doesn't wait. Without it, there's no limit.

#### Result

A list of those that have something to read now, or have come to their end; `NIL` if the time went by first.

#### Description

A read waits until there's something to read, so a program that reads two streams in turn can be stuck at the one while the other is full.
`ready` says which can be read without waiting. A stream at its end counts: the read that follows gives `NIL` at once.

While it waits, it uses no processor time.

#### Errors

| Message | Cause |
|---|---|
| `'ready' expects a list of open streams to read` | *streams* isn't a list, or something in it isn't an open stream |
| `'ready' takes 16 streams at most, of 4 servers` | There are more than 16, or they're the files of more than four devices |

#### See also

`sh-open`, `open`, `key?`, `on` (a stream's `:ready`).

#### Example

```session
hylang> (def {slow} (sh-open "sleep 5; echo slow"))
=> NIL
hylang> (def {quick} (sh-open "echo quick"))
=> NIL
hylang> (read-line (fst (ready [slow quick])))
=> "quick"
hylang> (read-line slow)
=> "slow"
hylang> (close slow)
=> 0
```

## sh-open

A function: runs a command line with the shell, and gives its output as a stream.

#### Syntax

```text
(sh-open line)
```

#### Arguments

*line*
: A command line, as for `sh`.

#### Result

A stream, open for reading.

#### Description

The line is run by rc, in a task of its own, while hylang goes on. What it writes to its standard output can be read from the stream
as it comes; a read waits for more until the command has ended, and then gives `NIL`. `close` waits for the command to end, and gives its exit
status.

`sh-out` is simpler when the output is short and the program has nothing else to do.

#### Notes

The command's output goes through a pipe of 512 bytes. A command that has filled it waits until some has been read. If the stream is closed
before the end, the command's next write fails, with `broken pipe`; most programs end there.

#### See also

`sh`, `sh-out`, `ready`, `read-line`, `close`.

#### Example

```session
hylang> (def {s} (sh-open "ls /rom; exit 3"))
=> NIL
hylang> (read-line s)
=> "README"
hylang> (read-line s)
=> "bin/"
hylang> (len (read-all s))
=> 17
hylang> (close s)
=> 3
```

## on, off, signal

Functions of the `events` library, loaded with `(use "events")`: say what is to be done when something happens.

#### Syntax

```text
(on source event f)
(off source event [f])
(signal source event [data [default]])
```

#### Arguments

*source*
: Any value: where the event comes from. For `on`, `T` stands for every source.

*event*
: An atom, a string or a whole number: what it is.

*f*
: A function of two arguments, the source and the event's data.

*data*
: Any value. `NIL` if it isn't given.

*default*
: A function like *f*.

#### Result

`NIL`.

#### Description

`on` makes *f* one of the event's **handlers**. `run-events` calls it, `(f source data)`, when it comes to the event. An event can have
several, which are called in the order they were given.

`off` takes away *f*, or all of that event's handlers.

`signal` puts an event at the end of the queue; it calls nothing itself. If *default* is given, it's called after the handlers when there are
none, or when one of them gave `T`. That lets a library do something by itself unless the program says no.

The queue is taken in **rounds**: what is waiting now, in order, and then what those events' handlers have signalled. Between two
rounds, every 4 ticks (20 ms), a timer whose time has come, a key or a stream has its turn. So a handler that signals its own event
again, to do a long job a piece at a time, keeps nothing else waiting.

These make their own events, while they have a handler:

| Source and event | Comes | Data |
|---|---|---|
| `:keys`, `:press` | At a key | The key, as `key` gives it |
| A stream, `:ready` | While it has something to read, and at its end | `NIL` |
| `:notes`, and the note: `:interrupt`, `:hangup`, `:alarm`, `:brk`, or 16 to 31 | When the task gets it | `NIL` |
| Any source, `:error` | When a handler of that source's has failed | A hash: `:event`, `:message` and `:code` |

A stream's `:ready` comes again and again until its handler has read what's there. At the end of the stream, the handler must be taken
`off`.

#### Errors

| Message | Cause |
|---|---|
| `'on' expects a function for the event` | *f* is not a function |

#### Notes

In a page of the grid, the same functions are there without the library, and work on the page's elements (Chapter 6 of this book).

A second <kbd>CTRL</kbd>-<kbd>C</kbd>, while the first still waits to be handled, stops the program.

#### See also

`run-events`, `every`, `start`, `on-note`; section 22.9.

#### Example

```session
hylang> (use "events")
=> NIL
hylang> (on :door :open (fn {source who} {/ 1 0}))
=> NIL
hylang> (on :door :error (fn {source e} {print (e :event) "failed:" (e :message)}))
=> NIL
hylang> (signal :door :open "Ann")
=> NIL
hylang> (run-events)
:open failed: Division by zero.
=> NIL
hylang> (signal :tea :made NIL (fn {source data} {print "Nobody minds."}))
=> NIL
hylang> (run-events)
Nobody minds.
=> NIL
```

## after, every, cancel

Functions of the `events` library, loaded with `(use "events")`: timers.

#### Syntax

```text
(after seconds f)
(every seconds f)
(cancel timer)
```

#### Arguments

*seconds*
: A number, 0 or more. It need not be whole.

*f*
: A function of no arguments.

#### Result

`after` and `every` give the timer, a whole number that no other has had. `cancel` gives `NIL`.

#### Description

`after` has `run-events` call *f* once, that long from now; `every`, again and again, that far apart. Times are kept to the system's
ticks, 1/200 of a second. They count from when the timer is made, whether `run-events` is running or not. If a slow handler makes several of
an `every`'s turns go by, *f* is called once for them.

`cancel` stops a timer. One that has finished does no harm.

#### Errors

| Message | Cause |
|---|---|
| `A timer is a number of seconds and a function` | An argument isn't, or *seconds* is less than 0 |

#### See also

`run-events`, `nap`, `sleep`.

## run-events, stop-events, clear-events

Functions of the `events` library, loaded with `(use "events")`: wait for events, and call their handlers.

#### Syntax

```text
(run-events [seconds])
(stop-events)
(clear-events)
```

#### Result

`NIL`; or, from `run-events`, the error of a handler that failed.

#### Description

`run-events` takes the events from the queue in order, and calls each one's handlers. When the queue is empty, it waits, using no processor
time. It ends when a handler has said `(stop-events)`; or after *seconds*, if that's given; or by itself, when nothing more can come: nothing
is in the queue, there's no timer, and no handler for a key, a note or a stream.

A handler that fails ends it, and the error is its value, unless there's a handler for that source's `:error`.

`stop-events` lets the handler that says it finish. What is still in the queue waits for the next `run-events`.

`clear-events` forgets the handlers, the timers and the queue. They don't go by themselves when `run-events` ends.

#### See also

`on`, `every`, `start`; section 22.9.

## start, await, await-any, nap

Functions of the `events` library, loaded with `(use "events")`: code that waits in the middle.

#### Syntax

```text
(start {code})
(await source event)
(await-any {{source event} ...} [seconds])
(nap seconds)
```

#### Result

`start` gives `NIL`, or the error of code that failed before it first waited.

`await` gives the event's data. `await-any` gives the first event that came, `{source event data}`, or `NIL` if none did in *seconds*. `nap`
gives `NIL`.

#### Description

`start` runs *code* until it first waits, or until its end. The rest is run by `run-events`, a piece at a time, as what it waits for
comes. Several can be going on at once, and none holds up the others, or the handlers.

`await`, `await-any` and `nap` are the ways to wait. They work in *code* and in every function it calls. `await` needs no handler for its
event: the event is asked for while it's waited for.

An error in the code after a wait is that event's: it ends `run-events`, or goes to that source's `:error`.

#### Errors

| Message | Cause |
|---|---|
| `'pause': there's no prompt round it, or a built-in is calling the function it's in` | A wait outside a `start`; or in a function that a built-in such as `sort` is calling |

#### Notes

They are made of `prompt` and `pause`, so what is said there of speed holds: code in a `start` runs 2 to 15 times slower.

A handler can't wait, but it can hold a `start` that does.

#### See also

`on`, `run-events`, `pause`, `sleep`; section 22.11.

#### Example

```session
hylang> (use "events")
=> NIL
hylang> (start {do =(who (await :door :open)) (nap 0.5) (print "Welcome," who)})
=> NIL
hylang> (start {print "first:" (await-any {{:door :shut} {:door :open}} 2)})
=> NIL
hylang> (signal :door :open "Ann")
=> NIL
hylang> (run-events)
first: {:door :open "Ann"}
Welcome, Ann
=> NIL
```

## answer

A function of the `talk` library, loaded with `(use "talk")`: makes a file whose contents a function gives.

#### Syntax

```text
(answer name f)
```

#### Arguments

*name*
: A string of 1 to 15 characters, with no `/` in it.

*f*
: A function of one argument, the question, a string.

#### Result

The stream that the questions come from.

#### Description

Makes the file `/dev/ask/`*name*. When a program has written a question to it and reads the answer, `run-events` calls *f* with the question, and
the program reads the text of *f*'s value. A program that only reads asks the question `""`. If *f* fails, the answer is `Error: ` and the
error's message.

The program must be in `run-events` to answer. The file goes when the program ends.

A question or an answer can have 8,184 characters.

#### Errors

| Message | Cause |
|---|---|
| `already exists` | There's a file of that name there |
| `invalid argument` | *name* is too long, or has a `/` in it |
| `out of memory` | There are 8 such files already |

#### See also

`on`, `grid-talk`; sections 17.11 and 22.10.

## grid-talk, ask

Functions of the `talk` library, loaded with `(use "talk")`: a conversation with the reader of a page of the grid.

#### Syntax

```text
(grid-talk {code ...} key [names])
(ask page)
```

#### Arguments

*code*
: Expressions, which must define a function of no arguments called `talk`.

*key*
: A key, as for `seal`.

*names*
: More names for the code, as for `new-scope`.

*page*
: A list of texts and elements. An element is a list of its name, an atom; its attributes, a list of pairs, or `NIL`; and what's in it.

#### Result

`grid-talk` gives a function for `answer`: given what a reader sent, it gives the next page. `ask` gives a hash of what the reader put in the
page's form, with a key for each input's name.

#### Description

The code is run once, in a closed scope that has most of hylang, but no files, no devices and no commands. `talk` is called for each reader who
comes. Each `ask` in it sends a page and stops; `talk` goes on from there when the reader has sent the page's form. `talk`'s own value is the
last page: a list like *page*, or a string, a page's text as it is.

The program keeps nothing between two pages. What `talk` has still to do is frozen, sealed with *key*, and put in each form of the page,
in a hidden input called `talk-rest`. So a reader can go back to an earlier page and answer it again, and can answer after the program has
been started anew, as long as the key is the same.

`ask` works only in the code of a `grid-talk`.

#### Errors

A function that `grid-talk` made gives these; `answer` sends them to the reader.

| Message | Cause |
|---|---|
| `'ask' expects a page: a list of texts and elements` | *page* isn't a list |
| `'ask': there's too much still to do, `*n*` characters: 4032 at most` | `talk` has too much in its variables, or is too many calls deep |
| `'unseal': it isn't as it was sealed` | The hidden input was changed, or the key has been |
| `Out of time: more than 5000 ms` | A page took more than 5 seconds to make |

#### Notes

A reader can read the hidden input, though not change it. A secret must be kept in a function of the program's, given in *names*: only
its name is in the page.

A page with no form in it can't be answered.

#### See also

`answer`, `seal`, `freeze`, `new-scope`; section 26.10.

#### Example

```session
hylang> (use "talk")
=> NIL
hylang> (def {hello} (grid-talk {(fun {talk} {[[:h1 NIL "Hello!"]]})} (new-key)))
=> NIL
hylang> (hello "")
=> "~h1{Hello!}\n"
```
