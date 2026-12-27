' records.bas - TYPE: fields of numbers, strings, fixed-length strings and other records; DIM AS a type; arrays of
' them; one copied whole; a record, an element and a field given to a procedure
DIM SHARED checks, failed
SUB ck (got, want, what$)
    checks = checks + 1
    IF got <> want THEN failed = failed + 1: PRINT "FAIL "; what$; ":"; got; "not"; want
END SUB

TYPE point
    x AS INTEGER
    y AS INTEGER
END TYPE
TYPE shape
    kind AS STRING * 6
    name AS STRING
    at AS point
    size AS DOUBLE
END TYPE

DIM p AS point, q AS point
ck p.x + p.y, 0, "0 at the start"
p.x = 3: p.y = 4
ck p.x * 10 + p.y, 34, "fields"
q = p
q.x = 9
ck p.x * 10 + q.x, 39, "a copy, its own"
DIM s AS shape
s.kind = "circle!!"
s.name = "the sun"
s.at.x = 100: s.at.y = 1 / 3
s.size = 2 ^ 80
ck s.kind = "circle", -1, "STRING * 6: cut"
ck LEN(s.kind), 6, "its length"
ck s.name = "the sun", -1, "a string field"
ck s.at.x + s.at.y * 3, 101, "a record in it"
ck s.size, 2 ^ 80, "big"
s.at = p
ck s.at.y, 4, "a field given a record"
DIM t AS shape
t = s
s.at.x = 0: s.name = "changed"
ck t.at.x, 3, "a copy of the nested record"
ck t.name = "the sun", -1, "a copy of the string"
' Arrays of records
DIM path(1 TO 5) AS point
FOR i = 1 TO 5: path(i).x = i: path(i).y = i * i: NEXT
sum = 0
FOR i = 1 TO 5: sum = sum + path(i).x + path(i).y: NEXT
ck sum, 70, "an array of records"
path(2) = p
ck path(2).x * 10 + path(2).y, 34, "an element given a record"
q = path(5)
ck q.y, 25, "a record given an element"
DIM shapes(3) AS shape
shapes(1).at.x = 7: shapes(1).name = "one"
ck shapes(1).at.x, 7, "a nested field in an element"
ck shapes(1).name = "one", -1, "a string field in an element"
ck LEN(shapes(2).kind), 6, "fixed: spaces"
' Procedures
SUB moveBy (pt AS point, dx, dy)
    pt.x = pt.x + dx
    pt.y = pt.y + dy
END SUB
FUNCTION dist2 (a AS point, b AS point)
    dist2 = (a.x - b.x) ^ 2 + (a.y - b.y) ^ 2
END FUNCTION
p.x = 1: p.y = 1
moveBy p, 2, 3
ck p.x * 10 + p.y, 34, "a record by reference"
moveBy path(1), 10, 10
ck path(1).x, 11, "an element by reference"
SUB dbl (n)
    n = n * 2
END SUB
dbl p.x
ck p.x, 6, "a field by reference"
dbl path(3).y
ck path(3).y, 18, "an element's field by reference"
SUB dblIn (pt AS point)
    dbl pt.x
END SUB
p.x = 4: dblIn p
ck p.x, 8, "a parameter's field by reference"
p.x = 6
q.x = 0: q.y = 0
ck dist2(p, q), 52, "records to a FUNCTION"
' SWAP: records, elements, each with the other; their fields as they were, the strings too
p.x = 1: p.y = 2: q.x = 3: q.y = 4
SWAP p, q
ck p.x * 1000 + p.y * 100 + q.x * 10 + q.y, 3412, "SWAP records"
path(1).x = 5: path(1).y = 6
SWAP p, path(1)
ck p.x * 1000 + p.y * 100 + path(1).x * 10 + path(1).y, 5634, "SWAP a record, an element"
SWAP path(1), p
ck p.x * 1000 + p.y * 100 + path(1).x * 10 + path(1).y, 3456, "SWAP an element, a record"
path(2).x = 7: path(2).y = 8
SWAP path(1), path(2)
ck path(1).x * 1000 + path(1).y * 100 + path(2).x * 10 + path(2).y, 7856, "SWAP elements"
SWAP path(2), path(2)
SWAP p, p
ck path(2).x * 1000 + path(2).y * 100 + p.x * 10 + p.y, 5634, "SWAP one with itself"
s.kind = "ess": s.name = "its name": s.at.x = 1: s.at.y = 1 / 3: s.size = 2 ^ 70
shapes(3).kind = "three": shapes(3).name = "another": shapes(3).at.x = 9: shapes(3).at.y = 0: shapes(3).size = -1
SWAP s, shapes(3)
ck s.kind + s.name = "three another", -1, "SWAP: strings"
ck shapes(3).kind + shapes(3).name = "ess   its name", -1, "SWAP: strings, the other's"
ck s.at.x * 10 + s.size, 89, "SWAP: a nested record"
ck shapes(3).at.x + shapes(3).at.y * 3 + shapes(3).size, 2 ^ 70 + 2, "SWAP: a nested record, the other's"
s.name = s.name + "!"
ck shapes(3).name = "its name", -1, "each its own after"
DIM new1 AS shape, new2 AS shape, new3 AS shape
SWAP new1, shapes(3)
ck new1.name = "its name" AND shapes(3).name = "" AND LEN(shapes(3).kind) = 6, -1, "SWAP with one not used yet"
SWAP new2, new3
new2.at.x = 4
ck new2.at.x * 10 + new3.at.x, 40, "SWAP two not used yet"
' (An array past a bank's 8K, each element on by one: some lie over its end)
DIM row(0 TO 399) AS shape
FOR i = 0 TO 399: row(i).name = "n" + STR$(i): row(i).at.x = i: row(i).size = i * i: NEXT
FOR i = 1 TO 399: SWAP row(i - 1), row(i): NEXT
bad = 0
FOR i = 0 TO 399
    j = (i + 1) MOD 400
    IF row(i).name <> "n" + STR$(j) OR row(i).at.x <> j OR row(i).size <> j * j THEN bad = bad + 1
NEXT
ck bad, 0, "SWAP through a long array"
' In a procedure: its own, its parameters (records and elements), shared ones, one that calls itself
SUB trade (a AS point, b AS point)
    SWAP a, b
END SUB
p.x = 1: p.y = 2: q.x = 3: q.y = 4
trade p, q
ck p.x * 1000 + p.y * 100 + q.x * 10 + q.y, 3412, "SWAP parameters"
trade p, path(1)
ck p.x * 1000 + p.y * 100 + path(1).x * 10 + path(1).y, 7834, "SWAP parameters, an element's"
trade path(1), path(2)
ck path(1).x * 1000 + path(1).y * 100 + path(2).x * 10 + path(2).y, 5634, "SWAP parameters, two elements'"
SUB own (n)
    DIM mine AS point, some(2) AS point
    mine.x = n: some(1).x = n * 10: some(2).y = n * 100
    IF n < 3 THEN own n + 1
    SWAP mine, some(1)
    SWAP some(1), some(2)
    ck mine.x + mine.y, n * 10, "SWAP a procedure's own"
    ck some(1).y * 1000 + some(2).x, n * 100001, "SWAP a procedure's own elements"
END SUB
own 1
DIM SHARED sh AS point, shs(2) AS point
SUB useShared (a AS point)
    SWAP sh, shs(2)
    SWAP a, sh
END SUB
sh.x = 1: shs(2).x = 2: p.x = 3
useShared p
ck p.x * 100 + sh.x * 10 + shs(2).x, 231, "SWAP shared ones"
PRINT "records:"; checks; "checks,"; failed; "failed"
