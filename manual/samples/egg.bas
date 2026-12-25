' egg.bas - an egg timer, in HyBASIC: the up arrow adds ten seconds, the down one stops
SECS = 10
ON TIMER(1) GOSUB TICK
ON KEY(11) GOSUB MORE
ON KEY(14) GOSUB QUIT
TIMER ON : KEY(11) ON : KEY(14) ON
DO
  SLEEP
LOOP UNTIL DONE
END

TICK:                           ' A second has gone
  SECS = SECS - 1
  PRINT SECS;
  IF SECS = 0 THEN PRINT : PRINT "Ding!" : BEEP : DONE = -1
  RETURN

MORE:                           ' The up arrow has been pressed
  SECS = SECS + 10
  PRINT " +10";
  RETURN

QUIT:                           ' The down arrow has been pressed
  PRINT : PRINT "Stopped."
  DONE = -1
  RETURN
