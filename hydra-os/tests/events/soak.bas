' soak.bas - the test evsoak's: thousands of signals, their strings more than the memory holds; a timer that keeps its count while a loop works
' with strings; keys typed in a burst, one handler for each
n = 0: ON SIGNAL("go") GOSUB go
FOR i = 1 TO 1000: SIGNAL "go", "20": NEXT
PRINT "signals:"; n

ON TIMER(.05) GOSUB tick: TIMER ON
t = TIMER
DO WHILE ticks < 40: a$ = LEFT$(a$ + CHR$(65 + ticks MOD 26), 200): LOOP
s = TIMER - t
TIMER OFF
PRINT "timer: 40 in 2 seconds, or a little more"; s > 1.9 AND s < 2.5: IF s >= 2.5 THEN PRINT s

ON KEY(11) GOSUB up: ON KEY(14) GOSUB down: ON KEY(1) GOSUB done
KEY(11) ON: KEY(14) ON: KEY(1) ON
PRINT "type"
DO UNTIL over: SLEEP: LOOP
PRINT "keys:"; ups; downs
END

go: n = n + 1: d = VAL(EVENT$)
IF d > 0 THEN SIGNAL "go", STR$(d - 1)
RETURN
tick: ticks = ticks + 1: RETURN
up: ups = ups + 1: RETURN
down: downs = downs + 1: RETURN
done: over = 1: RETURN
