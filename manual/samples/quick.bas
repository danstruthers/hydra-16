' quick.bas - who's quickest? A against L, at one keyboard: three points win
DIM SHARED APOINTS, LPOINTS
RANDOMIZE TIMER
ON TIMER(0.5) GOSUB DOT
PRINT "When you see GO!, press your key: A or L."
N = 1
DO WHILE APOINTS < 3 AND LPOINTS < 3
  SLEEP 2
  ROUND N
  N = N + 1
LOOP
IF APOINTS = 3 THEN PRINT "A wins!" ELSE PRINT "L wins!"
END

DOT:
  PRINT ".";
  RETURN

SUB ROUND (N)
  DO WHILE INKEY$ <> "" : LOOP          ' Keys pressed too late don't count
  PRINT "Round"; N; "- wait for it ";
  TIMER ON                              ' The dots begin
  EARLY$ = FIRSTKEY$(1 + INT(RND * 4))
  TIMER OFF                             ' ... and end
  IF EARLY$ <> "" THEN
    PRINT " Too soon, "; EARLY$
    IF EARLY$ = "A" THEN SCORE "L" ELSE SCORE "A"
    EXIT SUB
  END IF
  PRINT " GO!"
  T = TIMER
  WHO$ = FIRSTKEY$(3)
  SECS = TIMER - T
  IF WHO$ = "" THEN
    PRINT "Is anybody there?"
  ELSE
    PRINT WHO$; " in"; FIXED(SECS, 2); "seconds"
    SCORE WHO$
  END IF
END SUB

' Who presses first?  "" means nobody, in that many seconds
FUNCTION FIRSTKEY$ (SECS)
  FROM = TIMER
  DO WHILE TIMER - FROM < SECS
    K$ = UCASE$(INKEY$)
    IF K$ = "A" OR K$ = "L" THEN
      FIRSTKEY$ = K$
      EXIT FUNCTION
    END IF
  LOOP
  FIRSTKEY$ = ""
END FUNCTION

' A point for that player
SUB SCORE (WHO$)
  IF WHO$ = "A" THEN APOINTS = APOINTS + 1 ELSE LPOINTS = LPOINTS + 1
  PRINT "  A:"; APOINTS; "  L:"; LPOINTS
END SUB
