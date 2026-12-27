' joined.bas - the statements the compiler joins into one op (an operator with the variables and constants before it, a
' store, a test, an array's element), each against the same worked out another way: in a procedure and out of one, by
' reference, past 16 bits, at the errors; FOR's steps; the short ways for numbers' text and one-character strings
DIM SHARED checks, failed
SUB ck (got, want, what$)
    checks = checks + 1
    IF got <> want THEN failed = failed + 1: PRINT "FAIL "; what$; ":"; got; "not"; want
END SUB
SUB cks (got$, want$, what$)
    checks = checks + 1
    IF got$ <> want$ THEN failed = failed + 1: PRINT "FAIL "; what$; ": "; got$; " not "; want$
END SUB

' A variable and a constant, two variables, a value and each; stored and not
x = 7: y = 3
z = x + 2: ck z, 9, "v + c"
z = x - y: ck z, 4, "v - v"
z = 2 * x - y * x + 1: ck z, -6, "a mix"
z = x: ck z, 7, "v = v"
x = x + 1: x = x + y: ck x, 11, "into itself"
ck (x + y) * (x - y), 112, "brackets"
' Past 16 bits and 32
x = 65535: ck x * 32767, 2147385345, "16 bits by 15"
ck x * x, 4294836225, "past 31 bits"
x = 46341: ck x * x, 2147488281, "past 31 bits, just"
ck -x * 46340, -2147441940, "a negative one"
x = 2147483647: z = x + 1: ck z, 2147483648, "+ past the top"
x = -2147483648: z = x - 1: ck z, -2147483649, "- past the bottom"
x = 1 / 3: z = x + x: ck z * 3, 2, "fractions"
x = .1: z = x + .2: ck z, .3, "decimals"
' \ and MOD by two, by powers' neighbours, of negatives
x = -7: ck x \ 2, -3, "-7 \ 2"
ck x MOD 2, -1, "-7 MOD 2"
ck -8 MOD 2, 0, "-8 MOD 2"
ck x \ -2, 3, "-7 \ -2"
x = -2147483648: ck x \ 2, -1073741824, "the least \ 2"
ck x \ -1, 2147483648, "the least \ -1"
' Tests: each order, numbers and strings, as a value too
x = 5: n = 0
IF x < 6 THEN n = n + 1
IF x > 6 THEN n = n + 10
IF x <= y + 2 THEN n = n + 100
IF 5 >= x THEN n = n + 1000
IF x <> 5 THEN n = n + 10000
IF x = 5 AND NOT x = 4 THEN n = n + 100000
ck n, 101101, "IF"
ck (x > 4) + (x < 4), -1, "a test's value"
x = -40000: ck x < 40000, -1, "far apart"
a$ = "ab": b$ = "ac": ck (a$ < b$) + (a$ = "ab"), -2, "strings"
DO: x = x + 9999: IF x > 0 THEN EXIT DO
LOOP
ck x, 9995, "EXIT DO"
' FOR: up and down, no pass, its variable changed inside, decimals
n = 0: FOR i = 1 TO 0: n = 1: NEXT: ck n, 0, "no pass"
n = 0: FOR i = 9 TO 1 STEP -4: n = n * 10 + i: NEXT: ck n * 100 - i, 95103, "down"
n = 0: FOR i = 1 TO 5: i = i + 1: n = n + i: NEXT: ck n * 100 + i, 1207, "i changed"
n = 0: FOR i = 1 TO 2.5: n = n + i: NEXT: ck n + i, 6, "TO 2.5"
n = 0: FOR i = .1 TO .5 STEP .1: n = n + i: NEXT: ck n, 1.5, "STEP .1"
n = 0: FOR i = 65530 TO 65540: n = n + 1: NEXT: ck n * 100000 + i, 1165541, "across 16 bits"
n = 0: FOR i = -3 TO 3: n = n * 2 + i: NEXT: ck n, -261, "across 0"
' Arrays: one index and two, from 0 and not, long
DIM a(300), b(3, 4), c(-2 TO 2), d(5 TO 6, 300)
FOR i = 0 TO 300: a(i) = i * 7: NEXT
n = 0: FOR i = 0 TO 300: n = n + a(i): NEXT
ck n, 316050, "300 of them"
ck a(256) - a(255), 7, "past an index's byte"
FOR i = 0 TO 3: FOR j = 0 TO 4: b(i, j) = i * 10 + j: NEXT j, i
ck b(2, 3) * 100 + b(3, 0), 2330, "two indices"
FOR i = -2 TO 2: c(i) = i * i * i: NEXT
ck c(-2) * 10 + c(1), -79, "from -2"
d(5, 300) = 9: d(6, 0) = 8: ck d(5, 300) * 100 + d(6, 0) * 10 + d(5, 299), 980, "from 5"
a(1.4) = 6: ck a(1), 6, "an index with a fraction"
i = 2: a(i) = 1: a(i + 1) = a(i) + 1: ck a(3), 2, "an element from an element"
' A procedure's: by reference, its locals, recursion
SUB twice (v)
    DIM l(4)
    v = v + v: l(2) = v: v = l(2) + 1
    FOR k = 1 TO 3: v = v + k: NEXT
END SUB
FUNCTION fact (n)
    IF n < 2 THEN fact = 1 ELSE fact = n * fact(n - 1)
END FUNCTION
FUNCTION add (p, q)
    add = p + q
END FUNCTION
q = 3: twice q: ck q, 13, "by reference"
twice a(4): ck a(4), 63, "an element by reference"
ck add(add(1, 2), add(3, x)), 10001, "calls in calls"
ck fact(12), 479001600, "fact 12"
ck fact(15), 1307674368000, "fact 15"
' Numbers' text, and strings of one character
cks STR$(0) + STR$(7) + STR$(-10) + STR$(65535) + STR$(-65535), " 0 7-10 65535-65535", "to 16 bits"
cks STR$(65536) + STR$(-65536) + STR$(100) + STR$(10000), " 65536-65536 100 10000", "past them"
k$ = "": FOR i = 0 TO 255: k$ = k$ + CHR$(i): NEXT
n = 0: FOR i = 1 TO 256: n = n + ASC(MID$(k$, i, 1)) * i: NEXT
ck n, 5592320, "every character"
a$ = CHR$(65): b$ = CHR$(66): c$ = a$ + b$ + a$: MID$(a$, 1, 1) = "z"
cks a$ + b$ + c$ + CHR$(65), "zBABAA", "one's own"
cks LEFT$(c$, 1) + MID$(c$, 2, 1) + RIGHT$(c$, 1), "ABA", "LEFT$, MID$, RIGHT$"
ck LEN(MID$(c$, 4, 1)), 0, "past the end"
' The errors
ON ERROR GOTO bad
e = 0: n = 5: n = n \ 0: ck e * 100 + n, 1105, "\ 0, and n as it was"
e = 0: n = a(-1): ck e, 9, "below the first"
e = 0: n = a(301): ck e, 9, "past the last"
e = 0: b(0, 5) = 1: ck e, 9, "the second index"
e = 0: n = d(4, 0): ck e, 9, "below 5"
ON ERROR GOTO 0
PRINT "joined:"; checks; "checks,"; failed; "failed"
END
bad:
e = ERR
RESUME NEXT
