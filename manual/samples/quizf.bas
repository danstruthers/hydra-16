' quizf.bas - a quiz from a file: each line a question, a | and its answer
' basic quizf.bas questions.txt
SCORE = 0 : COUNT = 0
OPEN ARG$(1) FOR INPUT AS #1
DO UNTIL EOF(1)
  LINE INPUT #1, L$
  BAR = INSTR(L$, "|")
  IF BAR > 0 THEN
    COUNT = COUNT + 1
    PRINT COUNT; LEFT$(L$, BAR - 1)
    LINE INPUT "   Your answer: "; REPLY$
    IF UCASE$(REPLY$) = UCASE$(MID$(L$, BAR + 1)) THEN
      PRINT "   Right!"
      SCORE = SCORE + 1
    ELSE
      PRINT "   No: it's "; MID$(L$, BAR + 1); "."
    END IF
  END IF
LOOP
CLOSE #1
PRINT
PRINT "You scored"; SCORE; "out of"; COUNT
