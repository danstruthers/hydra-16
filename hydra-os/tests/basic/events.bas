' events.bas - the ON events: SIGNAL (its data, EVENT$, in a handler, STOP, ON, OFF, GOSUB 0), TIMER (in each kind of loop,
' in a SUB, in a FUNCTION within an expression, STOP, turns missed), SLEEP, NOTE, INPUT(#n); ON ERROR and an event;
' RETURN label; KEY, NOTE and SIGNAL as names; what isn't allowed
DIM SHARED checks, failed, seen$, n, inside
DIM key(3), note(3)
SUB ck (got, want, what$)
    checks = checks + 1
    IF got <> want THEN failed = failed + 1: PRINT "FAIL "; what$; ":"; got; "not"; want
END SUB
SUB cks (got$, want$, what$)
    checks = checks + 1
    IF got$ <> want$ THEN failed = failed + 1: PRINT "FAIL "; what$; ": "; got$; " not "; want$
END SUB
FUNCTION ticks
    SYS "TICKS": RREG l, h: ticks = h * 256 + l
END FUNCTION
FUNCTION since (t)
    d = ticks - t: IF d < 0 THEN d = d + 65536
    since = d
END FUNCTION
SUB pause (s)
    t = ticks: DO: LOOP UNTIL since(t) >= s
END SUB

' SIGNAL: its handler runs at once, before the next statement; EVENT$ is its data, in the handler
ON SIGNAL("go") GOSUB gone
SIGNAL "go", "abc": cks seen$, "[abc]", "SIGNAL: its handler, at once"
cks EVENT$, "", "EVENT$ after it"
SIGNAL "go": cks seen$, "[abc][]", "SIGNAL with no data"
seen$ = "": g$ = "g": SIGNAL g$ + "o", "x" + STR$(5): cks seen$, "[x 5]", "its name and data expressions"
seen$ = "": SIGNAL "GO", "no": SIGNAL "nobody": SIGNAL "", "no": cks seen$, "", "one nobody asked for: nothing"
ON SIGNAL("other") GOSUB other
SIGNAL "other", "o": SIGNAL "go", "g": cks seen$, "(o)[g]", "two of them"
' In a handler: after it, in order
ON SIGNAL("first") GOSUB first
seen$ = "": SIGNAL "first": cks seen$, "<>[1](2)[3]", "signals in a handler: after it, in order"
' STOP: kept, in order, for ON; OFF: not kept
seen$ = "": SIGNAL("go") STOP: SIGNAL "go", "a": SIGNAL "other", "b": SIGNAL "go", "c": cks seen$, "(b)", "STOP"
SIGNAL("go") ON: cks seen$, "(b)[a][c]", "ON: those kept"
seen$ = "": SIGNAL("go") OFF: SIGNAL "go", "a": SIGNAL("go") ON: cks seen$, "", "OFF: not kept"
SIGNAL("go") STOP: SIGNAL "go", "a": SIGNAL("go") OFF: SIGNAL("go") ON: cks seen$, "", "OFF: those kept dropped"
SIGNAL "go", "z": cks seen$, "[z]", "ON again"
' Another handler for it; none
ON SIGNAL("go") GOSUB other
seen$ = "": SIGNAL "go", "q": cks seen$, "(q)", "another handler"
ON SIGNAL("go") GOSUB 0
SIGNAL "go", "r": cks seen$, "(q)", "GOSUB 0"
ON SIGNAL("go") GOSUB gone
SIGNAL "go", "s": cks seen$, "(q)[s]", "asked for again"
' Data kept while the heap's collected
SIGNAL("go") STOP: seen$ = "": SIGNAL "go", STRING$(3, "x") + STR$(1): SIGNAL "go", STRING$(3, "y") + STR$(2)
FOR i = 1 TO 1500: a$ = STR$(i) + "abcdefghijklmnopqrstuvwxyz": NEXT
SIGNAL("go") ON: cks seen$, "[xxx 1][yyy 2]", "data over the heap's collection"
' Too many kept: an error
SIGNAL("go") STOP: ON ERROR GOTO caught: e = 0
FOR i = 1 TO 100: SIGNAL "go", STR$(i): NEXT
ck e > 8 AND e < 100, -1, "too many kept: an error": ck code, 7, "its code"
ON ERROR GOTO 0: SIGNAL("go") OFF: SIGNAL("go") ON

' In a SUB: the handler has the main program's variables, the SUB its own after
SUB inner (p, q$)
    DIM a(3)
    x = 7: s$ = "mine": a(2) = 9: seen$ = ""
    SIGNAL "deep", q$
    ck p + x + a(2), 21, "a SUB's variables after a handler": cks s$ + q$, "minedata", "its strings"
    cks seen$, "{data}", "a handler in a SUB"
    p = p + 1
END SUB
ON SIGNAL("deep") GOSUB deep
x = 100: s$ = "main": v = 5: inner v, "data"
ck v, 6, "its parameter": ck x, 101, "the handler's x: the main program's": cks s$, "main+", "and its s$"
' In a FUNCTION, in the middle of an expression
FUNCTION slow (k)
    m = k: t = ticks: DO: m = m + 1: LOOP UNTIL since(t) >= 30
    slow = k * 2
END FUNCTION
FUNCTION twice$ (k$)
    t = ticks: DO: LOOP UNTIL since(t) >= 30
    twice$ = k$ + k$
END FUNCTION
ON TIMER(0.05) GOSUB tick
n = 0: TIMER ON
r = 1 + slow(4) * 3 + slow(5): ck r, 35, "in a FUNCTION: the number's"
r$ = "a" + twice$("b") + twice$("c"): TIMER OFF: cks r$, "abbcc", "in a FUNCTION: the string's"
ck n >= 6, -1, "in a FUNCTION: they ran"

' TIMER in each kind of loop; TIMER the function still the clock
n = 0: t = ticks: TIMER ON
DO: LOOP UNTIL n = 4
TIMER OFF: d = since(t): ck d >= 40 AND d <= 48, -1, "TIMER(0.05), four: 40 ticks:" + STR$(d)
n = 0: TIMER ON: FOR i = 1 TO 1000000: IF n = 2 THEN EXIT FOR
NEXT: TIMER OFF: ck n, 2, "in FOR"
n = 0: TIMER ON: WHILE n < 2: WEND: TIMER OFF: ck n, 2, "in WHILE"
n = 0: TIMER ON
again: IF n < 2 THEN GOTO again
TIMER OFF: ck n, 2, "in GOTO's loop"
n = 0: TIMER ON
again2: GOSUB nothing: IF n < 2 THEN GOTO again2
TIMER OFF: ck n, 2, "in GOSUB's"
n = 0: k = 1: TIMER ON
again3: IF n > 1 THEN k = 2
ON k GOTO again3
TIMER OFF: ck n, 2, "in ON k GOTO's"
FOR i = 5 TO 1 STEP -1: n = 0: TIMER ON: DO: LOOP UNTIL n: TIMER OFF: NEXT: ck n * 10 + i, 10, "on and off again"
ck TIMER > 0, -1, "TIMER, the clock"
' None while it's off; STOP keeps one, however many were missed; OFF drops it
n = 0: pause 25: ck n, 0, "TIMER OFF"
TIMER ON: TIMER STOP: pause 45: ck n, 0, "TIMER STOP": TIMER ON: ck n, 1, "ON: one for all of them"
TIMER OFF: n = 0
TIMER ON: TIMER STOP: pause 25: TIMER OFF: TIMER ON: ck n, 0, "OFF: it's dropped"
TIMER OFF
' One at a time: a turn that comes during a handler, after it, and once
ON TIMER(0.05) GOSUB lengthy: n = 0: most = 0: inside = 0
TIMER ON: DO: LOOP UNTIL n = 2: TIMER OFF: ck most, 1, "one handler at a time"
' Another time for it while it's on
ON TIMER(0.05) GOSUB tick: n = 0: t = ticks: TIMER ON: ON TIMER(0.25) GOSUB tick
DO: LOOP UNTIL n: TIMER OFF: ck since(t) >= 49, -1, "another time"

' SLEEP ends when a handler has run; without one, at its time
ON TIMER(0.1) GOSUB tick
n = 0: t = ticks: TIMER ON: SLEEP 5: d = since(t): TIMER OFF: ck n, 1, "SLEEP 5: a handler"
ck d >= 20 AND d < 30, -1, "SLEEP 5: ended by it:" + STR$(d)
n = 0: TIMER ON: DO: SLEEP: LOOP UNTIL n = 3: TIMER OFF: ck n, 3, "DO: SLEEP: LOOP"
ON TIMER(3) GOSUB tick: n = 0: t = ticks: TIMER ON: SLEEP 0.25: d = since(t): TIMER OFF: ck n, 0, "SLEEP 0.25: no handler"
ck d >= 50 AND d < 55, -1, "SLEEP 0.25: its time:" + STR$(d)
ON TIMER(0.05) GOSUB tick: n = 0: t = ticks: TIMER ON: TIMER STOP: SLEEP 0.25: d = since(t): ck n, 0, "SLEEP, TIMER stopped"
ck d >= 50 AND d < 55, -1, "SLEEP, stopped: its time:" + STR$(d): TIMER ON: ck n, 1, "and one kept": TIMER OFF
' SLEEP in a handler waits its time, and no other handler runs
ON SIGNAL("nap") GOSUB nap: n = 0: TIMER ON: SIGNAL "nap": k = n: GOSUB nothing: TIMER OFF: ck slept >= 40 AND slept < 45, -1, "SLEEP in a handler:" + STR$(slept)
ck during + k, 0, "none during it": ck n, 1, "one after"

' A note: sent to itself, and to a SLEEP by another task
SYS "GETPID": RREG me
ON NOTE(16) GOSUB noted: ON NOTE(31) GOSUB noted2
seen$ = "": NOTE(16) ON: NOTE(31) ON
SYS "NOTE", me, 16: GOSUB nothing: cks seen$, "16 ", "NOTE(16)"
SYS "NOTE", me, 31: GOSUB nothing: cks seen$, "16 31 ", "NOTE(31)"
NOTE(16) STOP: SYS "NOTE", me, 16: GOSUB nothing: cks seen$, "16 31 ", "NOTE(16) STOP": NOTE(16) ON: cks seen$, "16 31 16 ", "and ON"
SHELL "{sleep 1; echo note 16 >/proc/" + LTRIM$(STR$(me)) + "/ctl} &"
seen$ = "": t = ticks: SLEEP 20: d = since(t): cks seen$, "16 ", "NOTE(16) ends SLEEP"
ck d < 1000, -1, "NOTE(16): when it came:" + STR$(d)
NOTE(16) OFF: NOTE(31) OFF

' A file: its handler while there's something to read, and at its end
OPEN "ev.txt" FOR OUTPUT AS #1: FOR i = 1 TO 5: PRINT #1, "line number"; i; "of the file, a long one": NEXT: CLOSE #1
OPEN "ev.txt" FOR INPUT AS #3: ON INPUT(#3) GOSUB readable: lines = 0: ended = 0: last$ = ""
INPUT(#3) ON: DO: LOOP UNTIL ended: ck lines, 5, "INPUT(#3): its lines": cks last$, "line number 5 of the file, a long one", "the last"
f = 4: OPEN "ev.txt" FOR INPUT AS #f: ON INPUT(f) GOSUB readable4: lines = 0: INPUT(#f) ON
DO: SLEEP: LOOP UNTIL lines >= 2: INPUT(#f) STOP: k = lines: SLEEP 0.1: ck lines, k, "INPUT(#f) STOP": INPUT(#f) ON: INPUT(#f) STOP: ck lines, k + 1, "and ON"
INPUT(#f) ON: k = lines: CLOSE #f: SLEEP 0.1: ck lines, k, "closed: none": KILL "ev.txt"

' PRINT #n with a FUNCTION in it: a handler waits for the statement's end
OPEN "ev2.txt" FOR OUTPUT AS #1: ON TIMER(0.05) GOSUB say: n = 0: TIMER ON
PRINT #1, "a"; slow(4); "b": PRINT #1, USING "## ## "; slow(6); slow(7): k = n: GOSUB nothing: TIMER OFF: CLOSE #1: ck k * 10 + n, 1, "a handler after PRINT #, not in it"
OPEN "ev2.txt" FOR INPUT AS #1: LINE INPUT #1, a$: LINE INPUT #1, b$: ck EOF(1), -1, "nothing more in the file": CLOSE #1: KILL "ev2.txt"
cks a$ + "/" + b$, "a 8 b/12 14 ", "PRINT #'s own"

' ON ERROR: an error in a handler is the program's; no event while ON ERROR's handler runs
ON SIGNAL("bad") GOSUB bad: ON ERROR GOTO caught: e = 0: seen$ = ""
SIGNAL "bad": ck e, 1, "an error in a handler": ck code, 11, "its code": cks seen$, "after ", "RESUME NEXT in it"
SUB around (p)
    l = p * 2: l$ = "own": SIGNAL "bad"
    ck l + p, 21, "a SUB's variables after an error in a handler": cks l$, "own", "and its strings"
END SUB
around 7: cks seen$, "after after ", "RESUME NEXT in it, from a SUB"
ON SIGNAL("go") GOSUB gone: ON ERROR GOTO slowly: ON TIMER(0.05) GOSUB tick: seen$ = "": n = 0: TIMER ON
ERROR 5
TIMER OFF: ck errn, 0, "none while ON ERROR's handler runs": ck n, 1, "one after it"

' RETURN label: out of the SUB that was running, too
ON SIGNAL("out") GOSUB out
SUB leaves (z)
    y = 3: leaves2 y
    seen$ = seen$ + "not here "
END SUB
SUB leaves2 (z)
    SIGNAL "out"
    seen$ = seen$ + "nor here "
END SUB
seen$ = "": GOSUB level: cks seen$, "out back ", "RETURN label"

' KEY, NOTE and SIGNAL are names still
key = 5: note = key + 1: signal = 2: key$ = "k": ck key * 100 + note * 10 + signal, 562, "KEY, NOTE and SIGNAL: variables"
key(1) = 7: note(2) = key(1) + 1: LET signal = signal + 1: ck key(1) + note(2) + signal, 18, "and arrays"
seen$ = "": signal = 2: ON signal GOSUB one, two: ON key(1) - 6 GOSUB one, two: cks seen$, "two one ", "ON signal GOSUB one, two"
NOTE(16) ON: note(1) = 1: ck note(1), 1, "both": NOTE(16) OFF

' What isn't allowed
ON ERROR GOTO caught: e = 0
code = 0: ON KEY(15) GOSUB tick: ck code, 5, "KEY(15)"
code = 0: KEY(0) ON: ck code, 5, "KEY(0) ON"
code = 0: ON NOTE(2) GOSUB tick: ck code, 5, "NOTE(2), a kill"
code = 0: NOTE(40) ON: ck code, 5, "NOTE(40) ON"
code = 0: ON TIMER(0) GOSUB tick: ck code, 5, "TIMER(0)"
code = 0: INPUT(#9) ON: ck code, 52, "INPUT(#9), not open"
OPEN "ev4.txt" FOR OUTPUT AS #1: code = 0: INPUT(#1) ON: ck code, 54, "INPUT(#1), an output file": CLOSE #1: KILL "ev4.txt"
code = 0: ON KEY(1) GOSUB tick: ON KEY(14) GOSUB tick: ON KEY(30) GOSUB tick: ON KEY(31) GOSUB tick: ck code, 0, "the keys there are"
PRINT "events:"; checks; "checks,"; failed; "failed"
END

gone: seen$ = seen$ + "[" + EVENT$ + "]": RETURN
other: seen$ = seen$ + "(" + EVENT$ + ")": RETURN
first: seen$ = seen$ + "<": SIGNAL "go", "1": SIGNAL "other", "2": SIGNAL "go", "3": seen$ = seen$ + ">": RETURN
deep: x = x + 1: s$ = s$ + "+": GOSUB nothing: ck 1, 1, "a SUB called": seen$ = seen$ + "{" + EVENT$ + "}": RETURN
tick: n = n + 1: RETURN
nothing: RETURN
lengthy: inside = inside + 1: IF inside > most THEN most = inside
pause 35: inside = inside - 1: n = n + 1: RETURN
nap: t = ticks: k = n: SLEEP 0.2: slept = since(t): during = n - k: RETURN
noted: seen$ = seen$ + "16 ": RETURN
noted2: seen$ = seen$ + "31 ": RETURN
readable: IF EOF(3) THEN CLOSE #3: ended = -1: RETURN
LINE INPUT #3, last$: lines = lines + 1: RETURN
readable4: LINE INPUT #f, last$: lines = lines + 1: RETURN
say: n = n + 1: PRINT "";: RETURN
bad: z = 1 / 0: seen$ = seen$ + "after ": RETURN
caught: e = e + 1: code = ERR: RESUME NEXT
slowly: pause 25: errn = n: RESUME NEXT
level: leaves 1: seen$ = seen$ + "nor there ": RETURN
out: seen$ = seen$ + "out ": RETURN backhere
backhere: seen$ = seen$ + "back ": RETURN
one: seen$ = seen$ + "one ": RETURN
two: seen$ = seen$ + "two ": RETURN
