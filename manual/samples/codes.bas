' codes.bas - secret messages in Caesar's code: each letter moves along the
' alphabet by the key.  basic codes.bas 3 'Meet me at noon' puts a message
' into code, and the key -3 takes it out again
IF ARG$(2) = "" THEN
  PRINT "usage: basic codes.bas key 'message'"
  END 1
END IF
PRINT ENCODE$(ARG$(2), VAL(ARG$(1)))
END

' A letter, moved along the alphabet, and round past Z
FUNCTION SHIFT$ (C$, PLACES)
  A = ASC("a")                          ' The code of a, or of A
  IF C$ = UCASE$(C$) THEN A = ASC("A")
  N = ASC(C$) - A                       ' The letter's place: 0 for A ... 25 for Z
  N = (N + PLACES) MOD 26
  IF N < 0 THEN N = N + 26
  SHIFT$ = CHR$(A + N)
END FUNCTION

' A whole message, a character at a time
FUNCTION ENCODE$ (TEXT$, PLACES)
  OUT$ = ""
  FOR I = 1 TO LEN(TEXT$)
    C$ = MID$(TEXT$, I, 1)
    IF UCASE$(C$) >= "A" AND UCASE$(C$) <= "Z" THEN C$ = SHIFT$(C$, PLACES)
    OUT$ = OUT$ + C$
  NEXT I
  ENCODE$ = OUT$
END FUNCTION
