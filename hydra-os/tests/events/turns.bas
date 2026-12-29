' A handler that signals itself, a timer and a key: each has its turn
ON SIGNAL("work") GOSUB work
ON TIMER(.1) GOSUB tick: TIMER ON
ON KEY(1) GOSUB k: KEY(1) ON
PRINT "go"
SIGNAL "work"
SLEEP
PRINT "over"; ticks >= 5; n > 50; keyed
END
work: n = n + 1
IF ticks < 5 OR keyed = 0 THEN SIGNAL "work" ELSE done = 1
IF n > 20000 THEN PRINT "starved"; ticks; keyed: END
RETURN
tick: ticks = ticks + 1
RETURN
k: keyed = 1
RETURN
