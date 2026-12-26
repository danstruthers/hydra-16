' places.bas - the places a value can be in (a variable, an array's element, a record's field), given to SWAP, MID$ = and
' procedures: fixed-length strings keep their length in each; an element whose array is made again in the meantime
DIM SHARED checks, failed
SUB ck (got, want, what$)
    checks = checks + 1
    IF got <> want THEN failed = failed + 1: PRINT "FAIL "; what$; ":"; got; "not"; want
END SUB
SUB cks (got$, want$, what$)
    checks = checks + 1
    IF got$ <> want$ THEN failed = failed + 1: PRINT "FAIL "; what$; ": ["; got$; "] not ["; want$; "]"
END SUB

TYPE point
    x AS INTEGER
    y AS INTEGER
END TYPE
TYPE thing
    code AS STRING * 4
    name AS STRING
    at AS point
    n AS DOUBLE
    big AS STRING * 300
END TYPE

' SWAP: fixed-length strings, each made the length of where it goes
DIM a3 AS STRING * 3, a6 AS STRING * 6, b3 AS STRING * 3
a3 = "abc": b$ = "long enough"
SWAP a3, b$
cks a3 + "|" + b$, "lon|abc", "SWAP: a fixed one, a longer one"
SWAP b$, a3
cks a3 + "|" + b$, "abc|lon", "the fixed one second"
a6 = "uvwxyz"
SWAP a3, a6
cks a3 + "|" + a6, "uvw|abc   ", "two of two lengths"
b$ = ""
SWAP a6, b$
cks a6 + "|" + b$, "      |abc   ", "with an empty one"
SWAP b3, b$
cks b3 + "|" + b$, "abc|   ", "one not used yet: spaces"
SWAP a3, a3
cks a3, "uvw", "with itself"
SWAP a3, b3
cks a3 + "|" + b3, "abc|uvw", "two of one length"
FOR i = 1 TO 50: SWAP a3, a6: SWAP a6, a3: NEXT
cks a3 + "|" + a6, "abc|      ", "many times over"

' Arrays of them
DIM e(2) AS STRING * 3, e2(1 TO 2, 1 TO 2) AS STRING * 5
cks e(1), "   ", "an element not used yet: spaces"
ck LEN(e(0)), 3, "its length"
e(1) = "toolong": e(2) = "x"
cks e(1) + "|" + e(2) + "|", "too|x  |", "an element: cut, padded"
e2(1, 2) = "ab": e2(2, 1) = "abcdefg"
cks e2(1, 2) + "|" + e2(2, 1) + "|" + e2(2, 2) + "|", "ab   |abcde|     |", "of two dimensions"
b$ = "longer": SWAP e(1), b$
cks e(1) + "|" + b$, "lon|too", "SWAP an element"
SWAP e(1), e2(1, 2)
cks e(1) + "|" + e2(1, 2) + "|", "ab |lon  |", "SWAP two arrays' elements"
SWAP e(0), e(2)
cks e(0) + "|" + e(2) + "|", "x  |   |", "SWAP with one not used yet"
MID$(e(2), 2, 1) = "m"
cks e(2) + "|", " m |", "MID$ = in one not used yet"
READ e(0): DATA "readin"
cks e(0), "rea", "READ"
i = 1: e(i + 1) = e(i) + e(0)
cks e(2), "ab ", "from two of them"
DIM PLAIN$(3): PLAIN$(1) = "as long as it likes"
cks PLAIN$(1), "as long as it likes", "an ordinary array's"
REDIM r(1) AS STRING * 2
r(1) = "abc"
REDIM PRESERVE r(3) AS STRING * 2
r(3) = "xyz"
cks r(1) + r(2) + r(3), "ab  xy", "REDIM PRESERVE"

' SWAP and MID$ = of fields: numbers, strings, fixed ones, records in records
DIM t AS thing, u AS thing, ts(3) AS thing, pt AS point
t.n = 1.5: ts(1).n = 2.5
SWAP t.n, ts(1).n
ck t.n * 100 + ts(1).n, 251.5, "SWAP fields"
v = 7: SWAP v, t.n
ck v * 100 + t.n, 257, "SWAP a variable, a field"
DIM ns(4): ns(3) = 9
SWAP ts(1).n, ns(3)
ck ts(1).n * 100 + ns(3), 901.5, "SWAP a field, an element"
t.at.x = 1: t.at.y = 2: ts(2).at.x = 3: ts(2).at.y = 4
SWAP t.at.x, ts(2).at.y
ck t.at.x * 1000 + t.at.y * 100 + ts(2).at.x * 10 + ts(2).at.y, 4231, "SWAP a nested record's fields"
SWAP t.at, ts(2).at
ck t.at.x * 1000 + t.at.y * 100 + ts(2).at.x * 10 + ts(2).at.y, 3142, "SWAP records in records"
pt.x = 5: pt.y = 6
SWAP pt, ts(2).at
ck pt.x * 1000 + pt.y * 100 + ts(2).at.x * 10 + ts(2).at.y, 4256, "SWAP a record, one in a record"
SWAP u.at, pt
ck u.at.x * 1000 + u.at.y * 100 + pt.x * 10 + pt.y, 4200, "SWAP one in a record not used yet"
t.name = "tee": t.code = "code": ts(3).name = "three": ts(3).code = "3"
SWAP t.name, ts(3).name
cks t.name + "|" + ts(3).name, "three|tee", "SWAP string fields"
SWAP t.code, ts(3).code
cks t.code + "|" + ts(3).code, "3   |code", "SWAP fixed fields"
SWAP t.code, t.name
cks t.code + "|" + t.name, "thre|3   ", "SWAP a fixed field, a string field"
SWAP u.code, ts(3).name
cks u.code + "|" + ts(3).name, "tee |    ", "SWAP a fixed field not used yet"
SWAP t.big, t.name
ck LEN(t.big) * 1000 + LEN(t.name), 300300, "SWAP a long fixed field"
cks LEFT$(t.big, 5), "3    ", "its text"
t.name = "hello": MID$(t.name, 1, 1) = "J"
cks t.name, "Jello", "MID$ = a field"
MID$(ts(3).code, 2) = "XYZW"
cks ts(3).code, "cXYZ", "MID$ = an element's fixed field"
MID$(ts(0).code, 3, 1) = "!"
cks ts(0).code + "|", "  ! |", "MID$ = a fixed field not used yet"
DIM f5 AS STRING * 5
MID$(f5, 5) = "end"
cks f5, "    e", "MID$ = a fixed variable not used yet"

' By reference: what comes back is still its length
SUB longer (p$)
    p$ = p$ + "much longer"
END SUB
SUB emptied (p$)
    seen$ = p$
    p$ = ""
    cks seen$, "   ", "one not used yet, given: spaces"
END SUB
FUNCTION took (p$, n, q$)
    p$ = "p" + p$: n = n + 1: q$ = "qqqqqqqq"
    took = LEN(p$)
END FUNCTION
a3 = "abc": longer a3
cks a3, "abc", "a fixed variable by reference: cut"
a3 = "": a3 = "x": longer a3
cks a3, "x  ", "padded, so nothing's added"
DIM g(2) AS STRING * 3, h3 AS STRING * 3
emptied h3
cks h3 + "|", "   |", "emptied: spaces"
emptied g(1)
cks g(1) + "|", "   |", "an element emptied: spaces"
g(2) = "g": longer g(2)
cks g(2) + "|", "g  |", "an element by reference"
t.code = "ab": longer t.code
cks t.code + "|", "ab  |", "a field by reference"
ts(2).code = "": longer ts(2).code
cks ts(2).code + "|", "    |", "an element's field by reference"
t.name = "any ": longer t.name
cks t.name, "any much longer", "an ordinary field"
a3 = "abc": g(1) = "ggg": n = 1
ck took(a3, n, g(1)), 4, "a FUNCTION's value"
cks a3 + "|" + g(1) + "|" + STR$(n), "pab|qqq| 2", "its arguments"
a3 = "abc": z = took(a3, ns(1), ts(1).code) + took(g(1), ns(1), a6)
cks a3 + "|" + ts(1).code + "|" + g(1) + "|" + a6, "pab|qqqq|pqq|qqqqqq", "two calls in one expression"
ck z * 10 + ns(1), 82, "their values, a number between"
a3 = "abc": g(2) = "abc"
z = took(g(took(a3, n, b$) - 2), n, b$)
cks a3 + "|" + g(2), "pab|pab", "a call in an argument's index"
SUB pass (p$)
    longer p$
    p$ = p$ + "."
END SUB
a6 = "abc": pass a6
cks a6, "abc   ", "by reference twice over"
a6 = "abc": longer (a6)
cks a6, "abc   ", "in brackets: a copy"

' An element given to a procedure that makes its array again: its value's the parameter's, and what's come of it goes nowhere
' if there's no such element now
DIM SHARED big(100), few$(50), kept(3)
SUB smaller (x)
    REDIM big(1)
    big(1) = 11
    c$ = STRING$(300, "c") + "": d$ = STRING$(300, "d") + ""
    ck x, 7, "the element's value, its array made smaller"
    x = 5
    ck (c$ = STRING$(300, "c")) + (d$ = STRING$(300, "d")), -2, "strings made after it"
END SUB
big(90) = 7: smaller big(90)
ck big(0) * 100 + big(1), 11, "the smaller array as it was"
ck UBOUND(big), 1, "its bound"
SUB grown (x)
    REDIM PRESERVE kept(200)
    x = x + 1
END SUB
kept(3) = 30: grown kept(3)
ck kept(3), 31, "made longer: the element still there"
SUB dims (x$)
    REDIM few$(2, 2, 2)
    x$ = x$ + "!"
END SUB
few$(4) = "four": dims few$(4)
n = 0
FOR i = 0 TO 2: FOR j = 0 TO 2: FOR k = 0 TO 2
    IF few$(i, j, k) <> "" THEN n = n + 1: w$ = few$(i, j, k)
NEXT: NEXT: NEXT
ck n, 1, "of more dimensions: one element written"
cks w$, "four!", "what's in it"
few$(1, 1, 1) = "mid"
cks few$(1, 1, 1), "mid", "and the array in order"
DIM SHARED recs(100) AS point
SUB fewer (x)
    REDIM recs(1) AS point
    x = x + 1
END SUB
recs(90).y = 8: fewer recs(90).y
ck recs(0).x + recs(0).y + recs(1).x + recs(1).y, 0, "a field of one that's gone: nowhere"
SUB goneRec (r AS point)
    REDIM recs(1) AS point
    ON ERROR GOTO nope
    r.x = 5
    ck 1, 0, "a record that's gone: an error"
    EXIT SUB
nope:
    ck ERR, 9, "a record that's gone: subscript out of range"
    RESUME done
done:
END SUB
REDIM recs(100) AS point
goneRec recs(90)
ck recs(0).x + recs(0).y + recs(1).x + recs(1).y, 0, "nothing written"
SUB lastOne (r AS point)
    REDIM recs(5) AS point
    r.x = 1: r.y = 2
END SUB
REDIM recs(100) AS point
lastOne recs(5)
ck recs(5).x * 10 + recs(5).y, 12, "the last one that's still there"
PRINT "places:"; checks; "checks,"; failed; "failed"
