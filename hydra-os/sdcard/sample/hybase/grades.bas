' grades.bas - a class's marks, in HyBASIC and HyBase: each student's average, or a mark added
'   /> hybase -m /sd/0/class.hdb                                (a new database; hybase /sd/0/class.hdb the next time)
'   /> basic /sd/0/sample/hybase/grades.bas                     the averages
'   /> basic /sd/0/sample/hybase/grades.bas ada 9.5             a mark for ada
' Two tables: a mark has its student's name, so a student has as many as there are.  The index on it finds them at once.
' Look at it all with ls /db/class/marks, cat /db/class/marks/: or edit /db/class/students/ada, as files
INCLUDE "hybase.bas"
DBOPEN "class"
f = FREEFILE: OPEN DBPATH$("ctl") FOR INPUT AS #f: isNew = EOF(f): CLOSE #f
IF isNew THEN CALL MakeIt
IF ARG$(1) <> "" THEN AddMark ARG$(1), ARG$(2)
Report
DBCLOSE
END

' The names first, then a question for each
SUB Report
    DIM who$(100)
    n = 0
    DBASK "students/:name,surname"
    DO WHILE DBNEXT AND n < 100
        n = n + 1: who$(n) = DBCOL$(1)
        PRINT n; "  "; DBCOL$(1); " "; DBCOL$(2)
    LOOP
    PRINT
    FOR i = 1 TO n
        sum = 0: marks = 0: list$ = ""
        DBASK "marks/student=" + DBKEY$(who$(i)) + ":mark"
        DO WHILE DBNEXT
            sum = sum + VAL(DBCOL$(1)): marks = marks + 1: list$ = list$ + " " + DBCOL$(1)
        LOOP
        IF marks THEN PRINT USING "\        \ ##.##  "; who$(i), sum / marks; ELSE PRINT USING "\        \   none"; who$(i);
        PRINT list$
    NEXT
END SUB

' A mark's key is a number, one more than the last's
SUB AddMark (who$, mark$)
    IF DBGET$("students/name=" + DBKEY$(who$) + ":name") = "" THEN PRINT "There's no "; who$: EXIT SUB
    last = 0
    DBASK "marks/:id"
    DO WHILE DBNEXT: last = VAL(DBCOL$(1)): LOOP
    DBPUT "marks/" + LTRIM$(STR$(last + 1)), "student=" + who$ + CHR$(10) + "mark=" + mark$
END SUB

' All of it, or none: a transaction
SUB MakeIt
    CALL DBBEGIN
    DBDO "table students name:text surname:text"
    DBDO "table marks id:number student:text mark:number"
    DBDO "index marks student"
    READ s$, t$
    DO UNTIL s$ = "end"
        DBPUT "students/" + s$, "surname=" + t$
        READ s$, t$
    LOOP
    id = 0
    READ s$, m$
    DO UNTIL s$ = "end"
        id = id + 1
        DBPUT "marks/" + LTRIM$(STR$(id)), "student=" + s$ + CHR$(10) + "mark=" + m$
        READ s$, m$
    LOOP
    CALL DBSAVE
END SUB

DATA ada, Lovelace, alan, Turing, grace, Hopper, katherine, Johnson, end, ""
DATA ada, 9, grace, 8.5, alan, 7, ada, 10, grace, 9, alan, 9.5, end, 0
