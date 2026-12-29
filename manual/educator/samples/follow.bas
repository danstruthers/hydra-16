' follow.bas - a square that follows the mouse; press the left button to stop
SPRITE 2, 0, 0, STRING$(256, CHR$(2))
OPEN "/dev/vid/mouse" FOR BINARY AS #1
M$ = SPACE$(49)
DO
  GET #1, , M$
  X = VAL(MID$(M$, 2, 12)) : Y = VAL(MID$(M$, 14, 12)) : B = VAL(MID$(M$, 26, 12))
  SPRITE 2, X + 8, Y + 8
LOOP UNTIL B = 1
SPRITE 2 OFF
CLOSE #1
PRINT "Clicked at"; X; Y
