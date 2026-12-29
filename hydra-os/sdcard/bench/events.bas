' events.bas - BASIC's side of the events' benchmarks (events.hl, hylang's, says what each is; events.fs is HyForth's).
' basic events.bas [name ...]: each of them (all, if none's named), a line for each,
'   ev basic NAME COUNT TICKS
' how many events it gave, and the ticks they took (200 a second).  Its own: idle and looks, an empty FOR's turns with no
' event on, and with a TIMER on that doesn't come; ticks, a TIMER's handler run each tick for a second.
DIM SHARED t0
FUNCTION ticks
    SYS "TICKS": RREG l, h: ticks = h * 256 + l
END FUNCTION
SUB say (nm$, n)
    d = ticks - t0: IF d < 0 THEN d = d + 65536
    PRINT "ev basic "; nm$; n; d
END SUB
FUNCTION chosen (nm$)
    chosen = ARG$(1) = ""
    FOR i = 1 TO 20: IF ARG$(i) = nm$ THEN chosen = -1
    NEXT
END FUNCTION

IF chosen("idle") THEN t0 = ticks: FOR i = 1 TO 5000: NEXT: say "idle", 5000
ON TIMER(3600) GOSUB none: TIMER ON
IF chosen("looks") THEN t0 = ticks: FOR i = 1 TO 5000: NEXT: say "looks", 5000
TIMER OFF
IF chosen("unasked") THEN t0 = ticks: FOR i = 1 TO 500: SIGNAL "x", "d": NEXT: say "unasked", 500
ON SIGNAL("x") GOSUB none
IF chosen("round") THEN t0 = ticks: FOR i = 1 TO 500: SIGNAL "x", "d": NEXT: say "round", 500
IF chosen("burst") THEN
    t0 = ticks
    FOR i = 1 TO 25
        SIGNAL("x") STOP: FOR j = 1 TO 16: SIGNAL "x", "d": NEXT: SIGNAL("x") ON: GOSUB none
    NEXT
    say "burst", 400
END IF
IF chosen("chain") THEN ON SIGNAL("c") GOSUB chain: n = 400: t0 = ticks: SIGNAL "c": say "chain", 400
IF chosen("wide") THEN
    FOR i = 1 TO 20: ON SIGNAL("n" + STR$(i)) GOSUB none: NEXT
    t0 = ticks: FOR i = 1 TO 500: SIGNAL "x", "d": NEXT: say "wide", 500
    FOR i = 1 TO 20: ON SIGNAL("n" + STR$(i)) GOSUB 0: NEXT
END IF
IF chosen("ticks") THEN ON TIMER(0.005) GOSUB tick: n = 0: t0 = ticks: TIMER ON: DO UNTIL n >= 200: SLEEP: LOOP: TIMER OFF: say "ticks", n
IF chosen("lines") THEN
    OPEN "/ram/ev.txt" FOR OUTPUT AS #1
    FOR i = 1 TO 50: PRINT #1, "line"; i; "of the file, long enough to be one": NEXT: CLOSE #1
    t0 = ticks: OPEN "/ram/ev.txt" FOR INPUT AS #1: ON INPUT(#1) GOSUB aline: n = 0: done = 0: INPUT(#1) ON
    DO UNTIL done: SLEEP: LOOP: say "lines", n
END IF
PRINT "ev basic done"
END

none: RETURN
tick: n = n + 1: RETURN
chain: n = n - 1: IF n > 0 THEN SIGNAL "c"
RETURN
aline: IF EOF(1) THEN CLOSE #1: done = -1: RETURN
LINE INPUT #1, a$: n = n + 1: RETURN
