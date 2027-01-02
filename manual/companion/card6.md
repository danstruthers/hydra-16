# Card 6. HyBASIC

<!-- if hybasic -->
Chapter 25 teaches it, and Appendix C lists every keyword. It's your Hydra's shell, so type it at the `0:/>` prompt.
`basic file.bas` runs a file. `basic` alone starts a second HyBASIC, with the prompt `>`, and `SYSTEM` leaves it.
<!-- if hylang -->
Chapter 25 teaches it, and Appendix C lists every keyword. Start it with `basic`, and its prompt is `>`. `SYSTEM` leaves
it. `basic file.bas` runs a file.
<!-- if hyforth -->
Chapter 25 teaches it, and Appendix C lists every keyword. Start it with `basic`, and its prompt is `>`. `SYSTEM` leaves
it. `basic file.bas` runs a file.
<!-- end if -->

### At the prompt

| Typed | What it does |
|---|---|
| `PRINT 2 + 3`, or `? 2 + 3` | Do a line at once |
| `10 PRINT "Hi"` | Keep a line, as line 10 of the program |
| `10` | Remove line 10 |
| `LIST`, `RUN`, `NEW` | Show the program, run it, or throw it away |
| `SAVE "file.bas"`, `LOAD "file.bas"` | Keep it in a file, or bring it back |
| `EDIT` | Change it in the screen editor |
| <kbd>CTRL</kbd>-<kbd>C</kbd>, then `CONT` | Stop a running program, and then carry on |

### Values

| Written | Is |
|---|---|
| `SCORE = 10` | A number variable |
| `NAME$ = "Sam"` | A string variable. Its name ends in `$` |
| `DIM A(10)` | An array, from `A(0)` to `A(10)` |
| `+ - * /`, `\`, `MOD`, `^` | Arithmetic. `/` is exact, so `10 / 4` is `5/2`. `\` keeps the whole part |
| `= <> < > <= >=`, `AND OR NOT` | Tests: -1 is true, 0 is false |
| `' text`, `REM text` | A comment |

### Printing and asking

```text
PRINT "Total:"; T          ' ; keeps things together   , moves to the next column
PRINT USING "###.##"; X    ' in a fixed shape
INPUT "How many"; N        ' ask for a number
LINE INPUT "Name: "; N$    ' ask for a whole line of text
```

### Decisions

<div class="pair">
<div>

```text
IF A > 3 THEN PRINT "big" ELSE PRINT "small"

SELECT CASE D
  CASE 0, 6 : PRINT "weekend"
  CASE ELSE : PRINT "weekday"
END SELECT
```

</div>
<div>

```text
IF SCORE >= 90 THEN
  PRINT "Excellent!"
ELSEIF SCORE >= 50 THEN
  PRINT "Well done."
ELSE
  PRINT "Try again."
END IF
```

</div>
</div>

### Loops

```text
FOR I = 1 TO 10 STEP 2 : PRINT I : NEXT I

DO WHILE N < 100           ' tested first: may not run at all
  N = N * 2
LOOP

DO                         ' tested last: runs at least once
  INPUT "Guess"; G
LOOP UNTIL G = SECRET
```

`EXIT FOR` and `EXIT DO` leave a loop early.

### Strings and numbers

| Function | Gives |
|---|---|
| `LEN(S$)`, `LEFT$(S$, 3)`, `RIGHT$(S$, 3)`, `MID$(S$, 2, 3)` | Its length, its first 3, its last 3, and 3 from the 2nd |
| `UCASE$(S$)`, `LCASE$(S$)`, `INSTR(S$, "x")` | Capitals, small letters, and where `x` is. 0 means nowhere |
| `STR$(N)`, `VAL(S$)`, `CHR$(65)`, `ASC("A")` | Number to string, string to number, code to character, and back |
| `SPACE$(5)`, `STRING$(5, "*")` | Five spaces, and five stars |
| `INT(X)`, `ABS(X)`, `SQR(X)`, `FIXED(X, 2)` | Rounded down, its size, its square root, and as a decimal to 2 places |
| `RND`, `INT(RND * 6) + 1`, `RANDOMIZE TIMER` | A number from 0 to 1 by chance, a die, and shaking the dice |

### Data and procedures

```text
READ N$, AGE               ' takes the next values from the DATA lines
DATA "Sam", 12

SUB GREET (WHO$)           ' a procedure: GREET "Sam"
  PRINT "Hello, "; WHO$
END SUB

FUNCTION SQUARE (N)        ' a function: PRINT SQUARE(7)
  SQUARE = N * N
END FUNCTION
```

The variables in a `SUB` or a `FUNCTION` are its own (section 25.12). `SHARED` names the main program's variables
that it uses.

### The screen, the keys and the time (section 26.2)

| Written | What it does |
|---|---|
| `CLS`, `LOCATE 5, 10`, `COLOR 3, 4` | Clear the screen, go to row 5, column 10, and use yellow on blue. Card 9 has the colours |
| `K$ = INKEY$` | The key just typed, or `""` if none. It doesn't wait |
| `INSTR(KEYS$, "z")` | Not 0 while <kbd>Z</kbd> is held down on the Vera X's keyboard. It's for games |
| `TIMER`, `SLEEP 2`, `BEEP` | Seconds since midnight, wait 2 seconds, and ring the bell |

### Waiting for several things at once (section 26.9)

```text
ON TIMER(1) GOSUB TICK : TIMER ON
ON KEY(11) GOSUB UP : KEY(11) ON   ' 11 up, 12 left, 13 right, 14 down; 1 to 10: F1 to F10
DO UNTIL DONE : SLEEP : LOOP       ' TICK: and UP: are subroutines
```

### Files, programs and machine code (sections 26.1, 26.3 and 31.20)

```text
OPEN "a.txt" FOR OUTPUT AS #1   ' or FOR INPUT, or FOR APPEND
PRINT #1, "a line"                         ' write to it
LINE INPUT #1, L$                          ' read a line: DO UNTIL EOF(1) ... LOOP
CLOSE #1
SHELL "ls /rom"                            ' run a command line with rc
```

| Written | What it does |
|---|---|
| `ASM` ... `END ASM` | Assembly language inside the program, between these two lines |
| `CALL ASM count, A, X, Y` | Call the code at the label `count`, with A, X and Y set. All three can be left out |
| `RREG A, X, Y, P` | Copy the registers into four variables, as they were when the code returned |

### When it goes wrong (section 25.13)

| You see | It means | You see | It means |
|---|---|---|---|
| `syntax error` | A word spelled wrong, or a parenthesis missing | `?Redo from start` | `INPUT` wanted a number |
| `type mismatch` | A string where a number should be, or the other way | A 0 you didn't expect | A variable's name spelled two ways |
| Part of your program, printed | A closing quote missing | | |
