' hybase.bas - HyBase's databases (/db, the driver hybase; docs/04-drivers/hybase.md): INCLUDE "hybase.bas".  A name here is one of
' the database's own: students/ann, students/ann:grade, students/grade=90..:name,grade; or a link as it's read: ../students/ann.  A
' failure is an error, as a file's is.
'   DBOPEN "school"                        the database /db/school from now on (or a path: "/n/x"); DBCLOSE
'   a$ = DBGET$("students/ann:grade")      its answer's first line ("": none)
'   DBASK "students/:name,grade"           then DO WHILE DBNEXT: PRINT DBCOL$(1), DBCOL$(2): LOOP, a record at a time
'   DBPUT "students/ann", "grade=97"       that column changed, or the record made (more: CHR$(10) between them)
'   DBDROP "students/ann"                  it's removed
'   DBBEGIN                                what's changed from here is saved together, by DBSAVE, or not at all: DBUNDO
'   DBDO "index students grade"            a line to its ctl
'   DBKEY$(k$)                             a key as it's written in a name; DBPATH$(name$) the file it is
DIM SHARED dbRoot$, dbOld$, dbLine$, dbFile, dbRows, dbNew

SUB DBOPEN (name$)
    DBCLOSE
    dbRoot$ = name$
    IF LEFT$(name$, 1) <> "/" THEN
        dbRoot$ = "/db/" + name$             ' (Or by its device, in a namespace that has no /db)
        SHELL "test -d " + dbRoot$: IF STATUS THEN dbRoot$ = "#h/" + name$
    END IF
    dbFile = FREEFILE: OPEN dbRoot$ + "/ask" FOR BINARY AS #dbFile
END SUB

SUB DBCLOSE
    IF dbNew THEN CLOSE #dbNew: dbNew = 0
    IF dbFile THEN CLOSE #dbFile: dbFile = 0
    IF dbRows THEN CLOSE #dbRows: dbRows = 0
END SUB

FUNCTION DBPATH$ (name$)
    n$ = name$                               ' (A link's is from a table: from here, without its ../)
    DO WHILE LEFT$(n$, 3) = "../": n$ = MID$(n$, 4): LOOP
    DBPATH$ = dbRoot$ + "/" + n$
END FUNCTION

FUNCTION DBGET$ (q$)
    PRINT #dbFile, q$
    a$ = ""
    IF NOT EOF(dbFile) THEN LINE INPUT #dbFile, a$
    DBGET$ = a$
END FUNCTION

' (A file of its own, so DBGET$ can ask between two of its records)
SUB DBASK (q$)
    IF dbRows = 0 THEN dbRows = FREEFILE: OPEN dbRoot$ + "/ask" FOR BINARY AS #dbRows
    PRINT #dbRows, q$
END SUB

FUNCTION DBNEXT
    IF EOF(dbRows) THEN DBNEXT = 0: EXIT FUNCTION
    LINE INPUT #dbRows, dbLine$
    DBNEXT = -1
END FUNCTION

' Column n of the record DBNEXT read, from 1
FUNCTION DBCOL$ (n)
    a = 1
    FOR i = 2 TO n
        b = INSTR(a, dbLine$, CHR$(9))
        IF b = 0 THEN DBCOL$ = "": EXIT FUNCTION
        a = b + 1
    NEXT
    b = INSTR(a, dbLine$, CHR$(9))
    IF b = 0 THEN b = LEN(dbLine$) + 1
    DBCOL$ = DBTEXT$(MID$(dbLine$, a, b - a))
END FUNCTION

' A value as it is: \n a new line, \t a tab, \\ a \
FUNCTION DBTEXT$ (t$)
    r$ = t$: i = INSTR(r$, "\")
    DO WHILE i
        c$ = MID$(r$, i + 1, 1)
        IF c$ = "n" THEN c$ = CHR$(10) ELSE IF c$ = "t" THEN c$ = CHR$(9)
        r$ = LEFT$(r$, i - 1) + c$ + MID$(r$, i + 2)
        i = INSTR(i + 1, r$, "\")
    LOOP
    DBTEXT$ = r$
END FUNCTION

SUB DBPUT (name$, cols$)
    f = FREEFILE: OPEN DBPATH$(name$) FOR APPEND AS #f
    PRINT #f, cols$
    CLOSE #f
END SUB

SUB DBDROP (name$)
    KILL DBPATH$(name$)
END SUB

SUB DBDO (line$)
    DBPUT "ctl", line$
END SUB

SUB DBBEGIN
    f = FREEFILE: OPEN dbRoot$ + "/new" FOR INPUT AS #f
    LINE INPUT #f, n$
    dbOld$ = dbRoot$: DBMOVE dbRoot$ + "/" + n$
    dbNew = f
END SUB

SUB DBSAVE
    DBDO "save"
    DBUNDO
END SUB

SUB DBUNDO
    IF dbNew = 0 THEN EXIT SUB
    f = dbNew: dbNew = 0
    DBMOVE dbOld$
    CLOSE #f
END SUB

SUB DBMOVE (root$)
    DBCLOSE
    dbRoot$ = root$
    dbFile = FREEFILE: OPEN dbRoot$ + "/ask" FOR BINARY AS #dbFile
END SUB

' What a name can't have, and what a question uses: % and two hex digits
FUNCTION DBKEY$ (k$)
    r$ = ""
    FOR i = 1 TO LEN(k$)
        c$ = MID$(k$, i, 1)
        IF INSTR("%/=:,*.", c$) OR c$ < " " THEN c$ = "%" + RIGHT$("0" + HEX$(ASC(c$)), 2)
        r$ = r$ + c$
    NEXT
    DBKEY$ = r$
END FUNCTION
