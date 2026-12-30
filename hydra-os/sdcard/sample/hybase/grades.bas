' grades.bas - a class's marks, in HyBASIC and HyBase: each student's average, or a mark added
'   /> hybase -m /sd/0/class.hdb                                (a new database; hybase /sd/0/class.hdb the next time)
'   /> basic /sd/0/sample/hybase/grades.bas                     the averages
'   /> basic /sd/0/sample/hybase/grades.bas ada 9.5             a mark for ada
' Two tables, and a link: each mark is to its student, so a student has as many as there are, and a question of the marks can
' ask about the student too.  Look at it all with ls /db/class/marks, cat /db/class/marks/: or edit /db/class/students/ada, as
' files.  mv /db/class/students/ada /db/class/students/adah: the marks are hers still.  rm one, and the marks go too: that's cascade
INCLUDE "hybase.bas"
DBOPEN "class"
f = FREEFILE: OPEN DBPATH$("ctl") FOR INPUT AS #f: isNew = EOF(f): CLOSE #f
IF isNew THEN CALL MakeIt
DBDO "link marks student ../students cascade"             ' (Made once: it's nothing new the next time)
IF ARG$(1) <> "" THEN AddMark ARG$(1), ARG$(2)
Report
DBCLOSE
END

' The students, then each one's average.  One question has all the marks, a student's together: they come in the order of what's
' asked about first, the link.  student.name is a column of the student the mark is to
SUB Report
    DBASK "students/:name,surname"
    DO WHILE DBNEXT: n = n + 1: PRINT n; "  "; DBCOL$(1); " "; DBCOL$(2): LOOP
    PRINT
    DBASK "marks/student=:student.name,mark"
    DO WHILE DBNEXT
        IF DBCOL$(1) <> who$ THEN
            Average who$, sum, marks, list$
            who$ = DBCOL$(1): sum = 0: marks = 0: list$ = ""
        END IF
        sum = sum + VAL(DBCOL$(2)): marks = marks + 1: list$ = list$ + " " + DBCOL$(2)
    LOOP
    Average who$, sum, marks, list$
    PRINT
    PRINT "9 and more:"
    DBASK "marks/mark=9..:student.name,student.surname,mark"
    DO WHILE DBNEXT: PRINT DBCOL$(1); " "; DBCOL$(2); " "; DBCOL$(3): LOOP
END SUB

SUB Average (who$, sum, marks, list$)
    IF marks THEN PRINT USING "\        \ ##.##  "; who$, sum / marks; : PRINT list$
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
