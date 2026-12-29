' crack.bas - guess the key of a message in Caesar's code.  The commonest letter
' in English is E, so the commonest in a long secret is probably E, moved on
DIM TALLY(25)                           ' How many of each letter: 0 for A ... 25 for Z
TEXT$ = UCASE$(ARG$(1))
FOR I = 1 TO LEN(TEXT$)
  N = ASC(MID$(TEXT$, I, 1)) - ASC("A")
  IF N >= 0 AND N <= 25 THEN TALLY(N) = TALLY(N) + 1
NEXT I
BEST = 0
FOR N = 1 TO 25
  IF TALLY(N) > TALLY(BEST) THEN BEST = N
NEXT N
PRINT "The commonest letter is "; CHR$(ASC("A") + BEST)
PRINT "So the key is probably"; (BEST - 4 + 26) MOD 26
