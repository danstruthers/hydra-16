' lend.bas - who has which book, in HyBASIC and HyBase
' basic lend.bas 4 Ada     lend book 4 to Ada
' basic lend.bas 4         book 4 is back
' basic lend.bas           say who has what
INCLUDE "hybase.bas"
DBOPEN "library"
IF ARG$(2) <> "" THEN
  LEND ARG$(1), ARG$(2)
ELSEIF ARG$(1) <> "" THEN
  DBDROP "loans/" + ARG$(1)
END IF
SHOW
DBCLOSE
END

SUB LEND (N$, WHO$)
  HAS$ = DBGET$("loans/book=" + N$ + ":who")
  IF HAS$ <> "" THEN PRINT HAS$; " has it" : EXIT SUB
  TIMES = VAL(DBGET$("books/" + N$ + ":lent"))
  CALL DBBEGIN
  DBPUT "loans/" + N$, "who=" + WHO$
  DBPUT "books/" + N$, "lent=" + STR$(TIMES + 1)
  CALL DBSAVE
END SUB

SUB SHOW
  DBASK "loans/:book,who"
  DO WHILE DBNEXT
    PRINT DBCOL$(2); " has "; DBGET$("books/" + DBCOL$(1) + ":title")
  LOOP
END SUB
