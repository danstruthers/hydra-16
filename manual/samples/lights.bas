' lights.bas - a traffic light on pins 2 (red), 3 (amber) and 4 (green).
' An LED lights when its pin is 0
RED = 2 : AMBER = 3 : GREEN = 4
FOR P = RED TO GREEN
  TELL "ctl", "out" + STR$(P)
  LIGHTOFF P
NEXT P
DO
  LIGHTON RED : SLEEP 4
  LIGHTON AMBER : SLEEP 1
  LIGHTOFF RED : LIGHTOFF AMBER : LIGHTON GREEN : SLEEP 4
  LIGHTOFF GREEN : LIGHTON AMBER : SLEEP 1
  LIGHTOFF AMBER
LOOP

SUB LIGHTON (P)
  TELL LTRIM$(STR$(P)), "0"
END SUB

SUB LIGHTOFF (P)
  TELL LTRIM$(STR$(P)), "1"
END SUB

' Write a line of text into one of the pins' files
SUB TELL (FILE$, TEXT$)
  OPEN "/dev/gpio/" + FILE$ FOR OUTPUT AS #1
  PRINT #1, TEXT$
  CLOSE #1
END SUB
