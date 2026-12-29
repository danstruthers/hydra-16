' limits.bas - the test evlimits': a queue that's full (error 7), a 25th event, and errors in a handler, its program's ON ERROR's
ON ERROR GOTO oops
SIGNAL("a") STOP
ON SIGNAL("a") GOSUB a
SIGNAL("a") STOP
FOR i = 1 TO 17: SIGNAL "a", STR$(i): NEXT
PRINT "queued"; i - 1; "refused"; e
SIGNAL("a") ON
PRINT "given"; n; last$
e = 0
FOR i = 1 TO 24: ON SIGNAL("s" + STR$(i)) GOSUB a: NEXT
PRINT "events, refused"; e
e = 0
ON SIGNAL("a") GOSUB bad
SIGNAL "a"
PRINT "in a handler"; e
END
a: n = n + 1: last$ = EVENT$: RETURN
bad: x = 1 / zero
RETURN
oops: e = ERR: RESUME NEXT
