' lights2.bas - a traffic light whose order is in the DATA lines.  Each one has
' the seconds to wait, and the pins to light: 2 is red, 3 amber, 4 green
FOR P = 2 TO 4
  TELL "ctl", "out" + STR$(P)
NEXT P
DO
  READ SECS, PINS$
  IF SECS = 0 THEN RESTORE : READ SECS, PINS$
  FOR P = 2 TO 4
    PIN$ = LTRIM$(STR$(P))
    IF INSTR(PINS$, PIN$) > 0 THEN TELL PIN$, "0" ELSE TELL PIN$, "1"
  NEXT P
  SLEEP SECS
LOOP
DATA 4, "2"
DATA 1, "23"
DATA 4, "4"
DATA 1, "3"
DATA 0, ""

' Write a line of text into one of the pins' files
SUB TELL (FILE$, TEXT$)
  OPEN "/dev/gpio/" + FILE$ FOR OUTPUT AS #1
  PRINT #1, TEXT$
  CLOSE #1
END SUB
