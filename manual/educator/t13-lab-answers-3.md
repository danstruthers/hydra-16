# Topic 13. Labs 16 to 23

<!-- if hybasic hylang -->
## Lab 16. HyForth: The Stack

**1.** Here, each line after the first starts with enough `drop`s to clear the stack.

<!-- session --class none
-->

```session
0:/> 1 2 3 .s
<3> 1 2 3
0:/> drop drop drop 1 2 3 swap .s
<3> 1 3 2
0:/> drop drop drop 1 2 3 rot .s
<3> 2 3 1
0:/> drop drop drop 1 2 over .s
<3> 1 2 1
0:/> drop drop drop 5 dup * .s
<1> 25
0:/> drop 10 2 3 + * .s
<1> 50
0:/> drop 10 2 * 3 + .s
<1> 23
```

**2.**

<!-- session --class none
-->

```session
0:/> 4 5 + .
9
0:/> 4 5 + 2 * .
18
0:/> 100 7 8 * - .
44
0:/> 12 4 + 9 5 - / .
4
0:/> 100 7 mod .
2
```

**3.** It's a comment, called a **stack diagram**. It says that `square` takes one number and leaves one. HyForth
skips everything between `(` and `)`, so the diagram is only for the reader.

<!-- session --class none
-->

```session
0:/> : square ( n -- n*n ) dup * ;
0:/> 9 square .
81
0:/> see square
: square dup * ;
```

**4.** For example:

<!-- session --class none
-->

```session
0:/> : double ( n -- 2n ) 2 * ;
0:/> : cube ( n -- n^3 ) dup dup * * ;
0:/> : average ( a b -- avg ) + 2 / ;
0:/> : hello ( -- ) ." Hello from Sam" cr ;
0:/> 21 double . 3 cube . 10 20 average .
42 27 15
0:/> hello
Hello from Sam
```

**5.** The prompt becomes a tab, so the line starts further in. HyForth is still inside the definition, compiling. A
`;` ends it.

**6.**

<!-- session --class none
-->

```session
0:/> drop
stack underflow
0:/> 1 0 /
division by zero
```

**Questions.**

1. A pile of numbers. A number typed goes on the top. Words take their numbers from the top and put their answers
   back there. The last one on is the first one off, like a stack of plates.
2. The order of the words *is* the order things are done in. So no brackets are ever needed, and no rules about
   which operation comes first. It also makes the language tiny, because every word works the same way.
3. `.` takes the top number off the stack and prints it. `.s` shows the whole stack, and leaves it alone.
4. There's no space before the `;`. Forth reads `2*;` as one word, doesn't know it, and gives up on the
   definition:

<!-- session --class none
-->

```session
0:/> : double 2*;
2*; ?
```

5. 32,767, or 65,535 if it's read as unsigned. `32767 1 + .` prints `-32768`. The sum has gone past the largest
   positive number a 16-bit cell can hold, and wrapped round to the most negative.

**Challenge.**

<!-- session --class none
-->

```session
0:/> : f>c ( f -- c ) 32 - 5 * 9 / ;
0:/> 212 f>c . 32 f>c . 98 f>c .
100 0 36
0:/> : c>f ( c -- f ) 9 * 5 / 32 + ;
0:/> 100 c>f . 37 c>f .
212 98
```

98 °F is 36.67 °C, and `/` throws the remainder away. To keep one more digit, work in tenths. Multiply by 50, not
by 5, and read the answer 366 as 36.6.

## Lab 17. HyForth: Decisions, Loops and Programs

**1.** `-1`, `0`, `-1`, `-1`. True is -1, with every bit a 1, and false is 0.

<!-- session --class none
-->

```session
0:/> 5 3 > . 5 3 < . 7 7 = . 0 0= .
-1 0 -1 -1
```

**2.** `0<` uses up the number it tests, so `dup` makes a copy for it. That leaves the original on the stack. The
`drop` at the end throws it away, to keep the promise of the diagram, ( *n* -- ). Without the `drop`, every call
would leave a number behind.

<!-- session --class none
-->

```session
0:/> : sign ( n -- ) dup 0< if ." negative" else ." not negative" then drop cr ;
0:/> 5 sign
not negative
0:/> -5 sign
negative
0:/> 0 sign
not negative
```

**3.**

<!-- session --class none
-->

```session
0:/> : big? ( n -- ) 100 > if ." big" else ." small" then cr ;
0:/> 500 big?
big
0:/> 5 big?
small
```

**4.** The guesses that go wrong are usually `a` and `b`, which stop one short of their limits, and `c`, which
counts in twos.

<!-- session --class none
-->

```session
0:/> : a 5 0 do i . loop ;
0:/> a
0 1 2 3 4
0:/> : b 11 1 do i . loop ;
0:/> b
1 2 3 4 5 6 7 8 9 10
0:/> : c 10 0 do i . 2 +loop ;
0:/> c
0 2 4 6 8
0:/> : d 3 0 do ." Hip! " loop ." Hooray!" ;
0:/> d
Hip! Hip! Hip! Hooray!
```

**5.**

<!-- session --class none
-->

```session
0:/> : stars ( n -- ) 0 ?do [char] * emit loop cr ;
0:/> : triangle ( n -- ) 1+ 1 do i stars loop ;
0:/> 4 triangle
*
**
***
****
```

**6.** `!` stores a number at an address, `@` fetches the number that's there, and `+!` adds to it. Typing `score`
alone leaves the variable's *address* on the stack. That's a number saying where in memory the variable is.

<!-- session --class none
-->

```session
0:/> variable score
0:/> 0 score !
0:/> : hit ( -- ) 10 score +! ;
0:/> hit hit hit
0:/> score @ .
30
```

**7.** Yes. The file is on the SD card, and `include` reads it as if it were typed again. A student who gets an error
from `include` is probably still at `/`. The new shell doesn't know where the old one was.

**Questions.**

1. "Then" as in "and then, afterwards". It marks where the two paths join up again. Everything after `then` is
   done whichever way the `if` went.
2. The loop stops *before* its limit, so `10 0 do` runs for 0 to 9, ten times. `0 0 do` runs 65,536 times, all the
   way round. `?do` skips the loop when the limit and the start are equal.
3. `do` only works while a definition is being compiled. It has to be inside a `:` ... `;`.
4. A variable's name gives its address, and it's read and written with `@` and `!`. A constant's name gives its
   value, which never changes. A value's name gives its value too, and `to` changes it.
5. Each small word can be tested alone, as in `6 say`. So when the whole thing is wrong, you know which part to
   suspect. And each has a name that says what it does, so the last word reads almost like a sentence.

**Challenge.** Here is one way:

<!-- session --class none
-->

```session
0:/> : divides? ( a b -- flag ) mod 0= ;
0:/> : prime? ( n -- flag ) dup 2 ?do dup i divides? if drop false unloop exit then loop drop true ;
0:/> : primes ( n -- ) 1+ 2 do i prime? if i . then loop cr ;
0:/> 50 primes
2 3 5 7 11 13 17 19 23 29 31 37 41 43 47
```

Trying every divisor is slow. `1000 primes` takes a while, and beyond a few thousand it's a wait. Two changes
each help a great deal: stopping at the square root of *n*, and skipping the even numbers.

<!-- if hylang hyforth -->
## Lab {{hylang: 18 ~ hyforth: 16}}. HyBASIC: First Programs

**1.**

```session
> PRINT 2 + 3 * 4
 14
> PRINT (2 + 3) * 4
 20
> PRINT 10 / 4
 5/2
> PRINT 10 \ 4
 2
> PRINT 10 MOD 4
 2
> PRINT 2 ^ 10
 1024
> PRINT "Hy" + "dra"
Hydra
```

**2.** `;` puts the next item straight after the last, and a number brings its own spaces. `,` moves to the next
column, 14 characters on. `AGE = AGE + 1` means "work out `AGE + 1`, and put the answer in `AGE`". It's a
command, "becomes", not a statement that two things are equal.

```session
> AGE = 12
> NAME$ = "Sam"
> PRINT NAME$; " is"; AGE
Sam is 12
> PRINT NAME$, AGE
Sam            12
> AGE = AGE + 1
> PRINT AGE
 13
```

**3.** Typing a line again replaces it, and a new number adds a line:

```session
> 10 FOR I = 1 TO 5
> 20 PRINT I; "times 7 is"; I * 7
> 30 NEXT I
> 10 FOR I = 1 TO 12
> 5 PRINT "The seven times table"
> LIST
5 PRINT "The seven times table"
10 FOR I = 1 TO 12
20 PRINT I; "times 7 is"; I * 7
30 NEXT I
```

**4.** `40 PRINT "Done."`, and something like `25 PRINT "-----"`. Any number from 21 to 29 will do. Numbering in
tens leaves room for nine new lines between any two.

**5.** The first `LIST` shows nothing, because `NEW` threw the program away. The second shows it all, back from
the file. The file is in the directory that the prompt shows. That should be the student's own.

**6.** Try 17 and 18, on each side of the line where the price changes. A mistake such as `A <= 18` or `A > 18` shows
up there, and nowhere else. HyBASIC answers a word with `?Redo from start`, and asks again. `A` is a number variable,
and a word isn't a number.

```session What's_your_name?_ How_old_are_you?_
> 10 INPUT "What's your name"; N$
> 20 INPUT "How old are you"; A
> 30 IF A < 18 THEN P = 6 ELSE P = 9
> 40 PRINT N$; ", that's"; P; "dollars, please."
> RUN
What's your name? Sam
How old are you? 17
Sam, that's 6 dollars, please.
> RUN
What's your name? Ann
How old are you? old
?Redo from start
How old are you? 18
Ann, that's 9 dollars, please.
```

**7.** For example:

```text
30 IF A < 18 THEN
32   P = 6
34 ELSEIF A < 65 THEN
35   P = 9
36 ELSE
37   P = 7
38 END IF
```

**Questions.**

1. With a number, the line is kept as part of the program, to be done when the program is `RUN`. Without one,
   it's done at once, and not kept.
2. That the variable holds a string, which is text, not a number.
3. It's 0, or an empty string. So a mistyped name isn't reported. It's quietly a *new* variable, worth 0, and the
   program runs on with the wrong answer.
4. `INPUT`, then the sum, then `PRINT`. BASIC does a program's lines in order, from the top, one at a time. A
   value has to be fetched before it's used, and worked out before it's printed.
5. `NEW` throws the program away. `LIST` shows it. `RUN` runs it. `SAVE` keeps it in a file, and `LOAD` brings it
   back from one.

**Challenge.** Here is one way, as a file:

```text
DO
  INPUT "Which table"; T
  FOR I = 1 TO 12
    PRINT USING "###"; I;
    PRINT " times"; T; "is";
    PRINT USING "#####"; I * T
  NEXT I
  INPUT "Another (y or n)"; A$
LOOP WHILE A$ = "y"
```

## Lab {{hylang: 19 ~ hyforth: 17}}. HyBASIC: Bigger Programs

**1.** Twenty, which is fewer than most people guess. A `FOR` loop needs to know how many times to go round, and
here that's the very thing the program is finding out. A `DO` loop goes on until its test says stop.

<!-- session
cd /ram
!file samples/double.bas
-->

```session
/ram> basic double.bas
 20 doublings make 1048576
```

**2.** `38/5`. It's exact, where a calculator would say 7.6. For a decimal, change the `PRINT` to
`PRINT "The average is"; FIXED(TOTAL / 5, 2)`.

<!-- session
cd /ram
!file samples/marks.bas
-->

```session
/ram> basic marks.bas
The average is 38/5
```

**3.** `ROWS` and `COLS` are the `SUB`'s **parameters**. They're its own names for the two values it's given. In
the first call they're 3 and 5, and in the second, 2 and 10.

<!-- session
cd /ram
!file samples/box.bas
-->

```session
/ram> basic box.bas
*****
*****
*****

**********
**********

```

**4.**

```session
> A$ = "Hydra-16"
> PRINT LEN(A$)
 8
> PRINT LEFT$(A$, 5)
Hydra
> PRINT RIGHT$(A$, 2)
16
> PRINT MID$(A$, 2, 3)
ydr
> PRINT UCASE$(A$)
HYDRA-16
> PRINT INSTR(A$, "-")
 6
```

**5.** One way:

```session Word?_
> 10 INPUT "Word"; W$
> 20 FOR I = LEN(W$) TO 1 STEP -1
> 30   PRINT MID$(W$, I, 1);
> 40 NEXT I
> 50 PRINT
> RUN
Word? Hydra
ardyH
```

**6.** For example, before the `DATA` line:

```text
HIGH = MARK(1) : LOW = MARK(1)
FOR I = 2 TO 5
  IF MARK(I) > HIGH THEN HIGH = MARK(I)
  IF MARK(I) < LOW THEN LOW = MARK(I)
NEXT I
PRINT "The highest is"; HIGH; "and the lowest is"; LOW
```

**7.** Add the function, and a `PRINT` after each `BOX`:

```text
BOX 3, 5
PRINT "Area:"; AREA(3, 5)

FUNCTION AREA (ROWS, COLS)
  AREA = ROWS * COLS
END FUNCTION
```

**Questions.**

1. Use `FOR` when the number of times is known before the loop starts. Use `DO WHILE` when it isn't, and the loop
   might need to run no times at all. Use `DO` ... `LOOP UNTIL` when it isn't, and the loop must run at least
   once, such as asking a question until the answer is acceptable.
2. Six, from `MARK(0)` to `MARK(5)`.
3. A `FUNCTION` gives back a value, and is used inside an expression, as in `PRINT AREA(3, 5)`. A `SUB` does
   something, and is used as a statement, as in `BOX 3, 5`.
4. Two procedures can each use `I`, or `TOTAL`, without spoiling the other's. Whoever writes one doesn't need to
   know the names used in the rest of the program.
5. So that people can see at a glance which lines belong to which loop or procedure. HyBASIC doesn't care.

**Challenge.** Project 1 is this challenge, grown up. Its answers are in Topic 15.

<!-- if hybasic hyforth -->
## Lab 18. hylang: Expressions and Functions

**1.**

```session
hylang> (+ 1 2 3 4)
=> 10
hylang> (* 2 (+ 3 4))
=> 14
hylang> (- 10 (* 2 3))
=> 4
hylang> (/ 10 4)
=> 5/2
hylang> (> 5 3)
=> T
hylang> (> 3 5)
=> NIL
hylang> (+ "Hydra" "-" 16)
=> "Hydra-16"
```

**2.**

```session
hylang> (* (+ 4 5) 2)
=> 18
hylang> (- 100 (* 7 8))
=> 44
hylang> (/ (+ 12 4) (- 9 5))
=> 4
hylang> (+ 1/2 1/3 1/6)
=> 1
```

**3.** In `def`, the name mustn't be worked out. `def` wants the *name itself*, not its value, and braces mean
"leave this as it is". Afterwards, when the name is used, its value is exactly what's wanted, so it's written
bare.

```session
hylang> (def {age} 12)
=> NIL
hylang> (* age 365)
=> 4380
hylang> (def {name} "Sam")
=> NIL
hylang> (print "Hello," name)
Hello, Sam
=> NIL
```

**4.** The name is `square`. Its formal, the name its argument will have, is `n`. Its body is `{* n n}`.

```session
hylang> (fun {square n} {* n n})
=> NIL
hylang> (square 9)
=> 81
hylang> (square (square 3))
=> 81
```

**5.** For example:

```session
hylang> (fun {double n} {* n 2})
=> NIL
hylang> (fun {cube n} {* n n n})
=> NIL
hylang> (fun {average a b} {/ (+ a b) 2})
=> NIL
hylang> (fun {greet who} {print (+ "Hello, " who)})
=> NIL
hylang> [(double 21) (cube 3) (average 3 4)]
=> {42 27 7/2}
hylang> (greet "Sam")
Hello, Sam
=> NIL
```

**6.**

<!-- session
(fun {square n} {* n n})
-->

```session
hylang> (squre 5)
=> Error: Unbound Symbol 'squre'
hylang> (square 1 2)
=> Error: The function takes 1 argument, not 2
hylang> (square)
=> <function>(fn {n} {* n n})
hylang> (+ 1 "a")
=> Error: '+' adds numbers, or joins values to a string
```

**7.** hylang shows a prompt of spaces, and waits. Typing the missing `)` finishes the expression.

**Questions.**

1. It can take any number of arguments, as in `(+ 1 2 3 4)`. With the sign in the middle, as at school, it can
   only ever have two.
2. True, and false. `NIL` also means "nothing", and the empty list.
3. `{* n n}` is a list of three things, kept as it is, as code for later. `(* n n)` is a call, worked out at once.
   A function's body is in braces so that it's worked out when the function is *called*, not when it's defined.
4. `(to-fixed (/ 10 4) 1)` gives 2.5, and `(truncate (/ 10 4))` gives 2.
5. It's making a new function out of an old one, by filling in some of its arguments now and the rest later:

```session
hylang> (fun {add a b} {+ a b})
=> NIL
hylang> (def {add5} (add 5))
=> NIL
hylang> (add5 10)
=> 15
```

**Challenge.** hylang keeps the exact fraction, where HyForth could only give 36:

```session
hylang> (fun {celsius f} {/ (* (- f 32) 5) 9})
=> NIL
hylang> (celsius 98)
=> 110/3
hylang> (to-fixed (celsius 98) 1)
=> 36.6
hylang> (fun {hypotenuse a b} {sqrt (+ (* a a) (* b b))})
=> NIL
hylang> (hypotenuse 3 4)
=> 5
hylang> (hypotenuse 1 1)
=> 1.41421356237
```

## Lab 19. hylang: Lists, Decisions and Programs

**1.** The guesses that go wrong are usually these three. `(def ...)` is worth `NIL`. `fst` and `tail` are new.
And `(range 5)` starts at 0 and stops before 5.

```session
hylang> (def {l} {5 3 8 1})
=> NIL
hylang> (len l)
=> 4
hylang> (fst l)
=> 5
hylang> (tail l)
=> {3 8 1}
hylang> (sort l)
=> {1 3 5 8}
hylang> (reverse l)
=> {1 8 3 5}
hylang> (sum l)
=> 17
hylang> (range 5)
=> {0 1 2 3 4}
hylang> (range 1 11)
=> {1 2 3 4 5 6 7 8 9 10}
```

**2.**

```session
hylang> (map (fn {n} {* n 2}) {1 2 3})
=> {2 4 6}
hylang> (filter (fn {n} {> n 2}) {1 2 3 4})
=> {3 4}
hylang> (sum (map (fn {n} {* n n}) (range 1 11)))
=> 385
```

**3.** For example:

```session
hylang> (sum (range 1 101))
=> 5050
hylang> (map (fn {n} {* n 2}) (range 1 11))
=> {2 4 6 8 10 12 14 16 18 20}
```

`(range 2 21 2)` and `(filter even? (range 2 21))` give the same list.

**4.**

```session
hylang> (fun {size n} {if (> n 100) "big" "small"})
=> NIL
hylang> (map size {5 500 50 5000})
=> {"small" "big" "small" "big"}
```

**5.**

```session
hylang> (dotimes {i 3} (print "Hip!"))
Hip!
Hip!
Hip!
=> NIL
hylang> (each {x {1 2 3}} (print (* x x)))
1
4
9
=> NIL
hylang> (fun {fact n} {if (< n 2) 1 (* n (fact (- n 1)))})
=> NIL
hylang> (fact 5)
=> 120
hylang> (fact 30)
=> 265252859812191058636308480000000
```

**6.** `hash-keys` gives the hash's three names. `:name` is an **atom**, which is a name that stands for itself.
Here it's used as a key.

```session
hylang> (def {pet} #({{:name "Rex"} {:legs 4}}))
=> NIL
hylang> (pet :name)
=> "Rex"
hylang> (hash-put pet {:colour "brown"})
=> NIL
hylang> (hash-keys pet)
=> {:name :legs :colour}
```

**7.** For example, in `lab19.hl`:

```text
; lab19.hl - sizes, and a factorial
(fun {size n} {if (> n 100) "big" "small"})
(fun {fact n} {if (< n 2) 1 (* n (fact (- n 1)))})
(print "10 factorial is" (fact 10) "which is" (size (fact 10)))
```

**Questions.**

1. `{+ 1 2}` is a list of three items, left alone. `(+ 1 2)` is a call, worth 3. `eval` takes a list and runs it
   as code, so `(eval {+ 1 2})` is 3. That means a program can build a piece of program, and then run it.
2. HyForth's numbers are 16-bit cells, so nothing is bigger than 65,535. hylang's whole numbers can be any size,
   and 30 factorial has 33 digits.
3. Each call is for a smaller number. When the number is below 2, the `if` gives 1 without calling `fact` again.
   Every recursive function needs a case like that, and every call must move towards it.
4. The loop. `map` goes through the list, calls the function on each item, and collects the answers.
5. A value can be used again. It can be printed, put in a list, tested, or passed to `map`. Something that's only
   been printed is gone. And a function that prints can't be tested by a program, only by eye.

**Challenge.** Here is one way:

```session
hylang> (fun {prime? n} {and (> n 1) (not (any? (fn {d} {== 0 (mod n d)}) (range 2 n)))})
=> NIL
hylang> (fun {primes n} {filter prime? (range 2 (+ n 1))})
=> NIL
hylang> (primes 30)
=> {2 3 5 7 11 13 17 19 23 29}
```

It's short, and it's slow. `(primes 100)` takes a good while, much longer than HyForth's. hylang's numbers can be
any size, and that costs time on every sum (the manual's section 27.6).

<!-- if hybasic -->
## Lab 20. HyBASIC: First Programs

**1.**

```session
0:/> PRINT 2 + 3 * 4
 14
0:/> PRINT (2 + 3) * 4
 20
0:/> PRINT 10 / 4
 5/2
0:/> PRINT 10 \ 4
 2
0:/> PRINT 10 MOD 4
 2
0:/> PRINT 2 ^ 10
 1024
0:/> PRINT "Hy" + "dra"
Hydra
```

**2.** `;` puts the next item straight after the last, and a number brings its own spaces. `,` moves to the next
column, 14 characters on. `AGE = AGE + 1` means "work out `AGE + 1`, and put the answer in `AGE`". It's a
command, "becomes", not a statement that two things are equal.

```session
0:/> AGE = 12
0:/> NAME$ = "Sam"
0:/> PRINT NAME$; " is"; AGE
Sam is 12
0:/> PRINT NAME$, AGE
Sam            12
0:/> AGE = AGE + 1
0:/> PRINT AGE
 13
```

**3.** Typing a line again replaces it, and a new number adds a line:

```session
0:/> 10 FOR I = 1 TO 5
0:/> 20 PRINT I; "times 7 is"; I * 7
0:/> 30 NEXT I
0:/> 10 FOR I = 1 TO 12
0:/> 5 PRINT "The seven times table"
0:/> LIST
5 PRINT "The seven times table"
10 FOR I = 1 TO 12
20 PRINT I; "times 7 is"; I * 7
30 NEXT I
```

**4.** `40 PRINT "Done."`, and something like `25 PRINT "-----"`. Any number from 21 to 29 will do. Numbering in
tens leaves room for nine new lines between any two.

**5.** The first `LIST` shows nothing, because `NEW` threw the program away. The second shows it all, back from
the file. The file is in the directory that the prompt shows. That should be the student's own.

**6.** Try 17 and 18, on each side of the line where the price changes. A mistake such as `A <= 18` or `A > 18` shows
up there, and nowhere else. HyBASIC answers a word with `?Redo from start`, and asks again. `A` is a number variable,
and a word isn't a number.

```session What's_your_name?_ How_old_are_you?_
0:/> 10 INPUT "What's your name"; N$
0:/> 20 INPUT "How old are you"; A
0:/> 30 IF A < 18 THEN P = 6 ELSE P = 9
0:/> 40 PRINT N$; ", that's"; P; "dollars, please."
0:/> RUN
What's your name? Sam
How old are you? 17
Sam, that's 6 dollars, please.
0:/> RUN
What's your name? Ann
How old are you? old
?Redo from start
How old are you? 18
Ann, that's 9 dollars, please.
```

**7.** For example:

```text
30 IF A < 18 THEN
32   P = 6
34 ELSEIF A < 65 THEN
35   P = 9
36 ELSE
37   P = 7
38 END IF
```

**Questions.**

1. With a number, the line is kept as part of the program, to be done when the program is `RUN`. Without one,
   it's done at once, and not kept.
2. That the variable holds a string, which is text, not a number.
3. It's 0, or an empty string. So a mistyped name isn't reported. It's quietly a *new* variable, worth 0, and the
   program runs on with the wrong answer.
4. `INPUT`, then the sum, then `PRINT`. BASIC does a program's lines in order, from the top, one at a time. A
   value has to be fetched before it's used, and worked out before it's printed.
5. `NEW` throws the program away. `LIST` shows it. `RUN` runs it. `SAVE` keeps it in a file, and `LOAD` brings it
   back from one.

**Challenge.** Here is one way, as a file:

```text
DO
  INPUT "Which table"; T
  FOR I = 1 TO 12
    PRINT USING "###"; I;
    PRINT " times"; T; "is";
    PRINT USING "#####"; I * T
  NEXT I
  INPUT "Another (y or n)"; A$
LOOP WHILE A$ = "y"
```

## Lab 21. HyBASIC: Bigger Programs

**1.** Twenty, which is fewer than most people guess. A `FOR` loop needs to know how many times to go round, and
here that's the very thing the program is finding out. A `DO` loop goes on until its test says stop.

<!-- session
cd /ram
!file samples/double.bas
-->

```session
/ram> basic double.bas
 20 doublings make 1048576
```

**2.** `38/5`. It's exact, where a calculator would say 7.6. For a decimal, change the `PRINT` to
`PRINT "The average is"; FIXED(TOTAL / 5, 2)`.

<!-- session
cd /ram
!file samples/marks.bas
-->

```session
/ram> basic marks.bas
The average is 38/5
```

**3.** `ROWS` and `COLS` are the `SUB`'s **parameters**. They're its own names for the two values it's given. In
the first call they're 3 and 5, and in the second, 2 and 10.

<!-- session
cd /ram
!file samples/box.bas
-->

```session
/ram> basic box.bas
*****
*****
*****

**********
**********

```

**4.**

```session
0:/> A$ = "Hydra-16"
0:/> PRINT LEN(A$)
 8
0:/> PRINT LEFT$(A$, 5)
Hydra
0:/> PRINT RIGHT$(A$, 2)
16
0:/> PRINT MID$(A$, 2, 3)
ydr
0:/> PRINT UCASE$(A$)
HYDRA-16
0:/> PRINT INSTR(A$, "-")
 6
```

**5.** One way:

```session Word?_
0:/> 10 INPUT "Word"; W$
0:/> 20 FOR I = LEN(W$) TO 1 STEP -1
0:/> 30   PRINT MID$(W$, I, 1);
0:/> 40 NEXT I
0:/> 50 PRINT
0:/> RUN
Word? Hydra
ardyH
```

**6.** For example, before the `DATA` line:

```text
HIGH = MARK(1) : LOW = MARK(1)
FOR I = 2 TO 5
  IF MARK(I) > HIGH THEN HIGH = MARK(I)
  IF MARK(I) < LOW THEN LOW = MARK(I)
NEXT I
PRINT "The highest is"; HIGH; "and the lowest is"; LOW
```

**7.** Add the function, and a `PRINT` after each `BOX`:

```text
BOX 3, 5
PRINT "Area:"; AREA(3, 5)

FUNCTION AREA (ROWS, COLS)
  AREA = ROWS * COLS
END FUNCTION
```

**Questions.**

1. Use `FOR` when the number of times is known before the loop starts. Use `DO WHILE` when it isn't, and the loop
   might need to run no times at all. Use `DO` ... `LOOP UNTIL` when it isn't, and the loop must run at least
   once, such as asking a question until the answer is acceptable.
2. Six, from `MARK(0)` to `MARK(5)`.
3. A `FUNCTION` gives back a value, and is used inside an expression, as in `PRINT AREA(3, 5)`. A `SUB` does
   something, and is used as a statement, as in `BOX 3, 5`.
4. Two procedures can each use `I`, or `TOTAL`, without spoiling the other's. Whoever writes one doesn't need to
   know the names used in the rest of the program.
5. So that people can see at a glance which lines belong to which loop or procedure. HyBASIC doesn't care.

**Challenge.** Project 1 is this challenge, grown up. Its answers are in Topic 15.

## Lab 22. HyBASIC Meets the Hydra

There are many right answers to each job. Here's one for each.

**1 to 8.**

| Step | What it needs | In the manual |
|---|---|---|
| 1. Run a command | `SHELL$`, and `VAL` | 26.3 |
| 2. Write a file | `OPEN ... FOR OUTPUT`, `PRINT #`, `CLOSE` | 26.1 |
| 3. Read it back | `OPEN ... FOR INPUT`, `LINE INPUT #`, `EOF` | 26.1 |
| 4. The screen | `CLS`, `LOCATE`, `COLOR` | 26.2 |
| 5. Sound | `PLAY`, or `SOUND` | 26.5 |
| 6. Time | `SLEEP` | 26.2 |
| 7. Two things at once | `ON TIMER`, `ON KEY`, `SLEEP` | 26.9 |
| 8. A picture | `SCREEN 13`, `LINE ... B`, `CIRCLE` | 26.6 |

**Steps 1 to 3, and 6.**

```session
0:/> PRINT "There are"; VAL(SHELL$("ls /rom/bin | wc -l")); "programs."
There are 73 programs.
0:/> OPEN "/ram/log.txt" FOR OUTPUT AS #1
0:/> PRINT #1, "one" : PRINT #1, "two" : PRINT #1, "three"
0:/> CLOSE #1
0:/> 10 OPEN "/ram/log.txt" FOR INPUT AS #1
0:/> 20 N = 0
0:/> 30 DO UNTIL EOF(1)
0:/> 40   LINE INPUT #1, L$
0:/> 50   N = N + 1
0:/> 60   PRINT N; L$
0:/> 70 LOOP
0:/> 80 CLOSE #1
0:/> 90 PRINT "Ready..." : SLEEP 2 : PRINT "Go!"
0:/> RUN
 1 one
 2 two
 3 three
Ready...
Go!
```

**Step 4.** The three statements are `CLS`, `LOCATE` and `COLOR`. The guess that goes wrong is usually the names, and
not the number of them. `LOCATE` takes the row first, and then the column.

```text
CLS : LOCATE 12, 34 : COLOR 14 : PRINT "Sam"
```

**Step 5.** `PLAY "o4 l4 c e g"`. The `l4` makes each note a quarter note.

**Step 7.**

<!-- session-shown
---
10 ON TIMER(0.5) GOSUB 100 : TIMER ON
20 ON KEY(11) GOSUB 200 : KEY(11) ON
30 DO UNTIL DONE : SLEEP : LOOP
40 END
100 PRINT "."; : RETURN
200 PRINT "a key!" : DONE = -1 : RETURN
RUN
!wait 12
!raw \e[A
-->

```text
0:/> 10 ON TIMER(0.5) GOSUB 100 : TIMER ON
0:/> 20 ON KEY(11) GOSUB 200 : KEY(11) ON
0:/> 30 DO UNTIL DONE : SLEEP : LOOP
0:/> 40 END
0:/> 100 PRINT "."; : RETURN
0:/> 200 PRINT "a key!" : DONE = -1 : RETURN
0:/> RUN
......a key!
```

HyBASIC's key events are for keys that don't type anything. Here it's the up arrow. For *any* key, a loop does it: `DO
: PRINT "."; : SLEEP 0.5 : LOOP WHILE INKEY$ = ""`. That's a good answer too. It's worth asking what each one does if
the key is pressed just after a dot.

**Step 8.**

```text
SCREEN 13 : LINE (60, 40)-(260, 200), 12, B : CIRCLE (160, 120), 60, 14
```

**9.** Any small program will do if it joins three of the jobs and runs from a file in `/sd/0/bob`. Ask the
student to run it for you, and to say what it does. This one uses time, sound and a file. It counts
down to a start, plays three notes, and writes a line in a log:

<!-- session
mkdir /sd/0/bob
%echo 'PRINT "Ready..."' >/sd/0/bob/go.bas
%echo 'SLEEP 2' >>/sd/0/bob/go.bas
%echo 'PLAY "o4 l4 c e g"' >>/sd/0/bob/go.bas
%echo 'PRINT "Go!"' >>/sd/0/bob/go.bas
%echo 'OPEN "/ram/log.txt" FOR OUTPUT AS #1' >>/sd/0/bob/go.bas
%echo 'PRINT #1, "We started."' >>/sd/0/bob/go.bas
%echo 'CLOSE #1' >>/sd/0/bob/go.bas
-->

```session
0:/> cat /sd/0/bob/go.bas
PRINT "Ready..."
SLEEP 2
PLAY "o4 l4 c e g"
PRINT "Go!"
OPEN "/ram/log.txt" FOR OUTPUT AS #1
PRINT #1, "We started."
CLOSE #1
0:/> basic /sd/0/bob/go.bas
Ready...
Go!
0:/> cat /ram/log.txt
We started.
```

**Questions.**

1. The student's own view, with a reason. Most find sound the easiest, since it's one line, and step 7 the hardest,
   because two things happen in an order that nobody has written down.
2. `EOF(1)` is true when there's nothing more to read from file 1. Without the test, the program reads past the end, and
   HyBASIC stops it with an error.
3. Yes. `OPEN` can open `/dev/sndctl` or `/dev/vid/draw`, and `PRINT #` can write the same lines of text that `echo`
   sent. Underneath, `PLAY` and `CIRCLE` do just that.
4. HyBASIC stops with a message, unless the program has an `ON ERROR GOTO` (section 25.13). Then it goes to that line,
   and can say something sensible, or try something else.

**Challenge.** Here's the picture, done with text:

```text
SHELL "echo bitmap 320 8 >/dev/vid/ctl"
DRAWLINE "clear 0"
DRAWLINE "pen 12"
DRAWLINE "box 60 40 260 200"
DRAWLINE "circle 160 120 60"
END

SUB DRAWLINE (TEXT$)
  OPEN "/dev/vid/draw" FOR OUTPUT AS #1
  PRINT #1, TEXT$
  CLOSE #1
END SUB
```

A second `SUB` like it writes to `/dev/sndctl`. The student's preference needs a reason. The statements are shorter. The
text shows what the Hydra is really being told, and works in any language that can write a file.

<!-- if hylang -->
## Lab 20. hylang: First Programs

**1.** The guesses that go wrong are usually the nested ones, until students see that the inner call is worked out first.
`(/ 10 4)` is exact, so it's a fraction. `T` means true.

```session
0:/> (+ 1 2 3 4)
=> 10
0:/> (* 2 (+ 3 4))
=> 14
0:/> (- 10 (* 2 3))
=> 4
0:/> (/ 10 4)
=> 5/2
0:/> (mod 10 4)
=> 2
0:/> (> 5 3)
=> T
0:/> (+ "Hy" "dra")
=> "Hydra"
```

**2.** `print` puts a space between the things it prints. `+` joins them with nothing between, and makes one string. `(def
{age} (+ age 1))` works out `(+ age 1)`, and gives the answer the name `age`. So `age` becomes one more than it was.

```session
0:/> (def {age} 12)
=> NIL
0:/> (def {name} "Sam")
=> NIL
0:/> (print name "is" age)
Sam is 12
=> NIL
0:/> (print (+ name "is" age))
Samis12
=> NIL
0:/> (def {age} (+ age 1))
=> NIL
0:/> (print age)
13
=> NIL
```

**3.** `double` is the name, and `n` is the name that the number goes by inside the function.

```session
0:/> (fun {square n} {* n n})
=> NIL
0:/> (square 9)
=> 81
0:/> (square (square 3))
=> 81
0:/> (fun {double n} {* n 2})
=> NIL
0:/> [(double 21) (double 1/2)]
=> {42 1}
```

The library has a `square` already, which does the same. A function that a student makes takes the place of the library's,
until the shell ends.

**4.** Try 17 and 18, on each side of the line where the price changes. A mistake such as `(<= age 18)` shows up there, and
nowhere else.

```session
0:/> (fun {price age} {if (< age 18) 6 9})
=> NIL
0:/> (price 12)
=> 6
0:/> [(price 17) (price 18)]
=> {6 9}
```

**5.** A word isn't a number, so `val` stops the program with an error, which says what was wrong.

<!-- session
cd /ram
!file samples/ticket.hl
-->

```session What's_your_name?_ How_old_are_you?_
/ram> hylang ticket.hl
What's your name? Sam
How old are you? 17
Sam, that's 6 dollars, please.
/ram> hylang ticket.hl
What's your name? Ann
How old are you? old
Error: 'val': "old" isn't a number
```

**6.** For example:

```session
0:/> (fun {quarter n} {/ n 4})
=> NIL
0:/> (fun {average a b} {/ (+ a b) 2})
=> NIL
0:/> (fun {greet who} {print (+ "Hello, " who)})
=> NIL
0:/> [(quarter 20) (quarter 2) (average 3 4)]
=> {5 1/2 7/2}
0:/> (greet "Sam")
Hello, Sam
=> NIL
```

**7.** The last line gives a prompt of spaces, which ends with the `)` that's missing. Typing `)` finishes the expression.

<!-- session
(fun {square n} {* n n})
-->

```session
0:/> (squre 5)
=> Error: Unbound Symbol 'squre'
0:/> (square 1 2)
=> Error: The function takes 1 argument, not 2
0:/> (square)
=> <function>(fn {n} {* n n})
0:/> (+ 1 "a")
=> Error: '+' adds numbers, or joins values to a string
```

**8.** For example, with one `if` inside another, or with `cond`:

```text
(fun {price age} {if (< age 18) 6 (if (< age 65) 9 7)})
(fun {price age} {cond {(< age 18) 6} {(< age 65) 9} {T 7}})
```

The ages to try are 17, 18, 64 and 65.

**Questions.**

1. It can take any number of arguments, as in `(+ 1 2 3 4)`. With the sign in the middle, as at school, it can
   only ever have two.
2. `(* (+ 4 5) 2)`, which is 18, and `(/ (+ 12 4) (- 9 5))`, which is 4. The part to write first is the sum that's done
   last.
3. `{* n n}` is a list of three things, kept as it is, as code for later. `(* n n)` is a call, worked out at once.
   A function's body is in braces so that it's worked out when the function is *called*, not when it's defined.
4. True, and false. `NIL` also means "nothing", which is why `def` and `print` give it.
5. `(to-fixed (/ 10 4) 1)` gives 2.5. `(truncate (/ 10 4))` gives 2, and so does `(div 10 4)`.

**Challenge.** hylang keeps the exact fraction, until `to-fixed` makes a decimal of it:

```session
0:/> (fun {celsius f} {/ (* (- f 32) 5) 9})
=> NIL
0:/> (celsius 98)
=> 110/3
0:/> (to-fixed (celsius 98) 1)
=> 36.6
0:/> (fun {hypotenuse a b} {sqrt (+ (* a a) (* b b))})
=> NIL
0:/> (hypotenuse 3 4)
=> 5
0:/> (hypotenuse 1 1)
=> 1.41421356237
```

## Lab 21. hylang: Lists, Loops and Bigger Programs

**1.** The guesses that go wrong are usually these three. `(def ...)` is worth `NIL`. `tail` is everything but the first
item. And `(range 1 11)` stops before 11. `filter` keeps the items that the function is true of.

```session
0:/> (def {l} {5 3 8 1})
=> NIL
0:/> (len l)
=> 4
0:/> (fst l)
=> 5
0:/> (tail l)
=> {3 8 1}
0:/> (sort l)
=> {1 3 5 8}
0:/> (sum l)
=> 17
0:/> (range 1 11)
=> {1 2 3 4 5 6 7 8 9 10}
0:/> (map (fn {n} {* n 2}) l)
=> {10 6 16 2}
0:/> (filter (fn {n} {> n 2}) l)
=> {5 3 8}
```

**2.** The first time round, `i` is 0. `dotimes` counts from 0, as `nth` does.

```session
0:/> (dotimes {i 3} (print "Hip!" i))
Hip! 0
Hip! 1
Hip! 2
=> NIL
0:/> (each {x {1 2 3}} (print x "times 7 is" (* x 7)))
1 times 7 is 7
2 times 7 is 14
3 times 7 is 21
=> NIL
```

For the whole table, `(each {x (range 1 13)} (print x "times 7 is" (* x 7)))`. A student whose table stops at 11 has met the
commonest surprise of `range`.

**3.** Twenty, which is fewer than most people guess. `marks.hl` says `38/5`. It's exact, where a calculator would say 7.6.

<!-- session
cd /ram
!file samples/double.hl
!file samples/marks.hl
-->

```session
/ram> hylang double.hl
20 doublings make 1048576
/ram> hylang marks.hl
The average is 38/5
```

For a decimal, the last line becomes `(print "The average is" (to-fixed (average marks) 2))`. With seven marks, nothing else
has to change, because `average` uses `(len l)`, and not a 5.

**4.**

```session
0:/> (def {s} "Hydra-16")
=> NIL
0:/> (len s)
=> 8
0:/> (substring s 0 5)
=> "Hydra"
0:/> (substring s 6)
=> "16"
0:/> (str-upper s)
=> "HYDRA-16"
0:/> (index-of s "-")
=> 5
0:/> (str-split "one two three" " ")
=> {"one" "two" "three"}
0:/> (reverse s)
=> "61-ardyH"
```

The places in a string are counted from 0, so the sixth character is at 5. The program needs only `reverse`:

```text
(write "Word? ")
(print (reverse (read-line)))
```

**5.** `rows` and `cols` are `box`'s **formals**. They're its own names for the two values it's given. In the first call
they're 3 and 5, and in the second, 2 and 10.

<!-- session
cd /ram
!file samples/box.hl
-->

```session
/ram> hylang box.hl
*****
*****
*****

**********
**********

```

For the areas, add a function, and a line to the end of `box`, before the `(print "")`:

```text
(fun {area rows cols} {* rows cols})

  (print "Area:" (area rows cols))
```

**6.** `(print "The highest is" (maximum marks) "and the lowest is" (minimum marks))`.

**7.** `(fact 3)` is `(* 3 (fact 2))`, and `(fact 2)` is `(* 2 (fact 1))`. `(fact 1)` is 1, because 1 is less than 2. So the
answer is 3 × 2 × 1, which is 6. Each call is for a smaller number, so one of them has to be below 2, and that call
doesn't call `fact` again.

```session
0:/> (fun {fact n} {if (< n 2) 1 (* n (fact (- n 1)))})
=> NIL
0:/> (fact 5)
=> 120
0:/> (fact 30)
=> 265252859812191058636308480000000
```

**8.** `hash-keys` gives the hash's three names. `:name` is an **atom**, which is a name that stands for itself. Here it's
used as a **key**.

```session
0:/> (def {pet} #({{:name "Rex"} {:legs 4}}))
=> NIL
0:/> (pet :name)
=> "Rex"
0:/> (hash-put pet {:colour "brown"})
=> NIL
0:/> (hash-keys pet)
=> {:name :legs :colour}
```

**Questions.**

1. Use `dotimes` when the number of times is known before the loop starts. Use `each` when there's something to do to every
   item of a list. Use `while` when nobody knows how many times, and only a test can say when to stop.
2. Into `sum` and `len`, which go through the list themselves.
3. `while` can have several things to do, and so `do` isn't needed in this one, but it shows where the loop's body starts and
   ends. Where hylang takes one thing only, as in each half of an `if`, `do` is the way to give it more. `set!` changes
   a name that's there already. `def` makes a name for the whole program. Here `def` would have worked too. Inside a
   function, it wouldn't change the function's own names, and `set!` does.
4. So that people can see at a glance which lines belong to which function or loop. hylang doesn't care. It counts only
   the parentheses.
5. A value can be used again. It can be printed, joined to something, put in a list, or tested. Something that's only
   been printed is gone. `box` can also decide for itself how many rows to print.

**Challenge.** Project 1 is this challenge, grown up. Its answers are in Topic 15.

## Lab 22. hylang Meets the Hydra

There are many right answers to each job. Here's one for each.

**1 to 8.**

| Step | What it needs | In the manual |
|---|---|---|
| 1. Run a command | `sh-out`, and `val` | 24.3 |
| 2. Write a file | `write-file` | 24.2 |
| 3. Read it back | `read-lines` | 24.2 |
| 4. The screen | `(use "screen")`: `cls`, `at`, `color` | 24.5 |
| 5. Sound | `(use "snd")`: `tune` | 24.6 |
| 6. Time | `sleep` | 24.4 |
| 7. Two things at once | `(use "events")`: `every`, `on`, `run-events` | 24.9 |
| 8. A picture | `(use "video")`: `bitmap`, `pen`, `box`, `circle` | 24.7 |

**Steps 1 to 3, and 6.**

```session
0:/> (print "There are" (val (sh-out "ls /rom/bin | wc -l")) "programs.")
There are 73 programs.
=> NIL
0:/> (write-file "/ram/log.txt" "one\ntwo\nthree\n")
=> NIL
0:/> (def {lines} (read-lines "/ram/log.txt"))
=> NIL
0:/> (dotimes {i (len lines)} (print (+ i 1) (nth i lines)))
1 one
2 two
3 three
=> NIL
0:/> (do (print "Ready...") (sleep 2) (print "Go!"))
Ready...
Go!
=> NIL
```

Another way for step 3 keeps a count in a name, and adds 1 to it with `set!`, in an `each` over the lines.

**Step 4.** The three functions are `cls`, `at` and `color`. The guess that goes wrong is usually the names, and not the
number of them. `at` takes the column first, and then the row.

```text
(use "screen")
(cls) (at 34 12) (color :yellow) (print "Sam") (plain)
```

**Step 5.** `(tune {{"C4" 1} {"E4" 1} {"G4" 1}})`, after `(use "snd")`. Each note has its name and its beats.

**Step 7.**

<!-- session-shown
---
(use "events")
(every 0.5 (fn {} {write "."}))
(on :keys :press (fn {source key} {do (print "a key!") (stop-events)}))
!line (run-events)
!wait 12
!raw x
-->

```text
0:/> (use "events")
=> NIL
0:/> (every 0.5 (fn {} {write "."}))
=> 2
0:/> (on :keys :press (fn {source key} {do (print "a key!") (stop-events)}))
=> NIL
0:/> (run-events)
........a key!
=> NIL
```

Without events, a loop does it: `(while (not (key?)) (do (write ".") (sleep 0.5)))`. That's a good answer too. It's worth
asking what each one does if the key is pressed just after a dot. The loop leaves the key unread, so it turns up at the
next prompt. `(key)`, after the loop, takes it away.

**Step 8.**

```text
(use "video")
(bitmap 320 8) (clear 0)
(pen 12) (box 60 40 260 200)
(pen 14) (circle 160 120 60)
```

**9.** Any small program will do if it joins three of the jobs and runs from a file in `/sd/0/bob`. Ask the
student to run it for you, and to say what it does. This one uses time, sound and a file. It counts
down to a start, plays three notes, and writes a line in a log:

<!-- session
mkdir /sd/0/bob
echo '(use "snd")' >/sd/0/bob/go.hl
echo '(print "Ready...")' >>/sd/0/bob/go.hl
echo '(sleep 2)' >>/sd/0/bob/go.hl
echo '(tune {{"C4" 1} {"E4" 1} {"G4" 1}})' >>/sd/0/bob/go.hl
echo '(print "Go!")' >>/sd/0/bob/go.hl
echo '(write-file "/ram/log.txt" "We started.\\n")' >>/sd/0/bob/go.hl
-->

```session
0:/> cat /sd/0/bob/go.hl
(use "snd")
(print "Ready...")
(sleep 2)
(tune {{"C4" 1} {"E4" 1} {"G4" 1}})
(print "Go!")
(write-file "/ram/log.txt" "We started.\n")
0:/> hylang /sd/0/bob/go.hl
Ready...
Go!
0:/> cat /ram/log.txt
We started.
```

**Questions.**

1. The student's own view, with a reason. Most find the files the easiest, since each is one line, and step 7 the hardest,
   because two things happen in an order that nobody has written down.
2. When the file is bigger than the task's memory has room for. Then a program opens the file as a stream, and reads a line
   at a time with `(read-line s)`, until it gives `NIL` (the manual's section 24.2).
3. Yes. `write-file` can write to `/dev/sndctl` or `/dev/vid/draw`, with the same lines of text that `echo` sent.
   Underneath, `tune` and `circle` do just that.
4. hylang stops with an error, unless the program has a `try` round that part. `(try x y)` gives *y* if *x* fails, and then
   the program can say something sensible, or try something else. `(exists? p)` asks about a file before it's opened.

**Challenge.** Here's the picture, done with text:

```text
(sh "echo bitmap 320 8 >/dev/vid/ctl")
(fun {draw-line text} {write-file "/dev/vid/draw" text "\n"})
(draw-line "clear 0")
(draw-line "pen 12")
(draw-line "box 60 40 260 200")
(draw-line "circle 160 120 60")
```

A second function like it writes to `/dev/sndctl`. The student's preference needs a reason. The libraries' calls are shorter.
The text shows what the Hydra is really being told, and works in any language that can write a file.

<!-- if hyforth -->
## Lab 20. HyForth: First Words

**1.** The guess that goes wrong most often is `10 2 3 + *`. The `+` is done first, on the two numbers at the top, and the 10 waits
underneath. Each line here, after the first, starts with enough `drop`s to clear the stack. `/` gives a whole number, and throws the
rest away.

```session
0:/> 1 2 3 .s
<3> 1 2 3
0:/> drop drop drop 2 3 + .s
<1> 5
0:/> drop 10 4 - .s
<1> 6
0:/> drop 5 dup * .s
<1> 25
0:/> drop 1 2 swap .s
<2> 2 1
0:/> drop drop 10 2 3 + * .s
<1> 50
0:/> drop 10 4 / .s
<1> 2
```

**2.**

```session
0:/> 4 5 + .
9
0:/> 4 5 + 2 * .
18
0:/> 100 7 8 * - .
44
0:/> 100 7 mod .
2
```

**3.** `( n -- n*n )` is a comment, called a **stack diagram**. It says that `square` takes one number and leaves one. HyForth
skips everything between `(` and `)`, so the diagram is only for the reader.

```session
0:/> : square ( n -- n*n ) dup * ;
0:/> 9 square .
81
0:/> 3 square square .
81
0:/> : double ( n -- n*2 ) 2 * ;
0:/> 21 double . 100 double .
42 200
```

**4.** Try 17 and 18, on each side of the line where the price changes. A mistake such as `19 <` shows up there, and
nowhere else.

```session
0:/> : price ( age -- dollars ) 18 < if 6 else 9 then ;
0:/> 12 price .
6
0:/> 17 price . 18 price .
6 9
```

**5.** A word such as `old` has no digits in it, so `ask-number` leaves 0. That's under 18, so the ticket is $6. There's no message,
and the answer is wrong. It's worth asking the class what a real ticket machine should do.

<!-- session
cd /ram
!file samples/ticket.fs
-->

```session What's_your_name?_ How_old_are_you?_
/ram> forth ticket.fs
What's your name? Sam
How old are you? 17
Sam, that's 6 dollars, please.
/ram> forth ticket.fs
What's your name? Ann
How old are you? old
Ann, that's 6 dollars, please.
```

**6.** For example:

```session
0:/> : cube ( n -- n^3 ) dup dup * * ;
0:/> : average ( a b -- n ) + 2 / ;
0:/> : hello ( -- ) ." Hello from Sam" cr ;
0:/> 3 cube . 10 cube . 10 20 average . 3 4 average .
27 1000 15 3
0:/> hello
Hello from Sam
```

Half way between 3 and 4 is 3.5, and HyForth's answer is 3.

**7.** When the line starts with a word that HyForth doesn't know, the shell gives it to rc, and rc says `not found`. When the word comes
later, HyForth has started on the line already, so the message is HyForth's own. After the last line, the prompt goes, and the next
line starts further in. HyForth is still inside the definition. A `;` ends it.

```session
0:/> sqare 5
rc: sqare: not found
0:/> 5 sqare
sqare ?
0:/> drop
stack underflow
0:/> 1 0 /
division by zero
```

**8.** For example:

```session
0:/> : price ( age -- dollars )
        dup 18 < if drop 6 else
        65 < if 9 else 7 then then ;
0:/> 17 price . 18 price . 64 price . 65 price .
6 9 9 7
```

The ages to try are those four. The first `if` uses up a copy, so the `dup` keeps the age for the second. Where the first test is true, nobody
needs the age any more, so that half drops it. A student who forgets that `drop` gets the right price, and an age left on the stack.

**Questions.**

1. A pile of numbers. A number typed goes on the top. Words take their numbers from the top and put their answers
   back there. The last one on is the first one off, like a stack of plates.
2. The order of the words *is* the order things are done in. So no brackets are ever needed, and no rules about
   which operation comes first. It also makes the language tiny, because every word works the same way.
3. `.` takes the top number off the stack and prints it. `.s` shows the whole stack, and leaves it alone.
4. There's no space before the `;`. HyForth reads `2*;` as one word, doesn't know it, and gives up on the
   definition:

```session
0:/> : double 2*;
2*; ?
```

5. 32,767, or 65,535 if it's read as a number with no sign. `32767 1 + .` prints `-32768`. The sum has gone past the largest
   positive number a 16-bit cell can hold, and wrapped round to the most negative.

**Challenge.**

```session
0:/> : f>c ( f -- c ) 32 - 5 * 9 / ;
0:/> 212 f>c . 32 f>c . 98 f>c .
100 0 36
0:/> : c>f ( c -- f ) 9 * 5 / 32 + ;
0:/> 100 c>f . 37 c>f .
212 98
```

98 °F is 36.67 °C, and `/` throws the remainder away. To keep one more digit, work in tenths. Multiply by 50, not
by 5, and read the answer 366 as 36.6.

## Lab 21. HyForth: Loops, Variables and Bigger Programs

**1.** The guesses that go wrong are usually `a` and `b`, which stop one short of their limits, and `c`, which
counts in twos.

```session
0:/> : a 5 0 do i . loop ;
0:/> a
0 1 2 3 4
0:/> : b 11 1 do i . loop ;
0:/> b
1 2 3 4 5 6 7 8 9 10
0:/> : c 10 0 do i . 2 +loop ;
0:/> c
0 2 4 6 8
0:/> : d 3 0 do ." Hip! " loop ." Hooray!" ;
0:/> d
Hip! Hip! Hip! Hooray!
0:/> : table ( n -- ) 13 1 do dup i * . loop drop ;
0:/> 7 table
7 14 21 28 35 42 49 56 63 70 77 84
```

In `table`, the number stays on the stack for the whole loop. Each time round, `dup` makes a copy to multiply, and the `drop` at the end
keeps the promise of the diagram. A student whose table stops at 11 times has met the commonest surprise of `do`.

**2.** `!` stores a number at an address, `@` fetches the number that's there, and `+!` adds to it. Typing `score`
alone leaves the variable's *address* on the stack. That's a number saying where in memory the variable is.

```session
0:/> variable score
0:/> 0 score !
0:/> : hit ( -- ) 10 score +! ;
0:/> hit hit hit
0:/> score @ .
30
```

**3.** Fourteen, which is fewer than most people guess. The marks add up to 38, so a calculator says 7.6. HyForth says 7.

<!-- session
cd /ram
!file samples/double.fs
!file samples/marks.fs
-->

```session
/ram> forth double.fs
14 doublings make 16384
/ram> forth marks.fs
The average is 7
```

To print the remainder too, the last lines become:

```text
: show ( -- )
  ." The average is " average . ." remainder " total how-many mod . cr ;
```

With seven marks, the line `5 constant how-many` has to change too. Nothing else does, because every loop uses `how-many`, and not
a 5.

**4.**

```session
0:/> s" Hydra-16" type
Hydra-16
0:/> s" Hydra-16" . drop
8
0:/> s" Hydra-16" drop 5 type
Hydra
0:/> s" Hydra-16" drop c@ emit
H
0:/> s" Hydra-16" drop 6 + 2 type
16
0:/> : backwards ( addr n -- ) begin dup while 1- 2dup + c@ emit repeat 2drop ;
0:/> s" Hydra-16" backwards
61-ardyH
```

The length is on top of the address, so the second line prints 8. In `backwards`, `n` is both the count and the place of the next
letter. With 8 letters, the last one is 7 on from the first. So `1-` comes before the letter is fetched.

**5.** They're what `box` takes from the stack, as its diagram says: 3 rows, and 5 stars in each. `stars` uses up the number of stars, and
the next row needs it again. So `box` gives `stars` a copy.

<!-- session
cd /ram
!file samples/box.fs
-->

```session
/ram> forth box.fs
*****
*****
*****

**********
**********

```

For the areas, add a word, and a word that does both jobs:

```text
: area ( rows cols -- n ) * ;
: show ( rows cols -- ) 2dup box  ." Area: " area . cr ;

3 5 show
```

**6.** Start from the first mark, and compare the rest with it:

```text
: highest ( -- n ) 0 mark  how-many 1 do i mark max loop ;
: lowest  ( -- n ) 0 mark  how-many 1 do i mark min loop ;
```

Then `show` prints `." Highest " highest . ." lowest " lowest . cr`. A student who starts `lowest` from 0, as `total` does, always gets 0.
That's worth finding for themselves.

**7.** `3 fact` leaves 3, and wants `2 fact`. That leaves 2, and wants `1 fact`, which is 1, because 1 is less than 2. So the stack
holds `3 2 1`, and the two `*`s that have been waiting make it `3 2`, and then 6. Each call is for a smaller number, so one of them has to
be below 2, and that call doesn't call `fact` again. 8 × 7 × 6 × 5 × 4 × 3 × 2 is 40,320, which is more than 32,767. So the answer wraps round,
and comes out as a wrong, negative number.

```session
0:/> : fact ( n -- n! ) dup 2 < if drop 1 else dup 1- recurse * then ;
0:/> 5 fact . 8 fact .
120 -25216
```

**8.** `include` puts the words in the shell, so they can be typed at the prompt, one at a time. It's for tools, and for testing.
`forth words.fs` starts a new HyForth, which runs the file and ends. It's for a program. A student who gets an error from `include` is
probably in another directory.

**Questions.**

1. "Then" as in "and then, afterwards". It marks where the two paths join up again. Everything after `then` is
   done whichever way the `if` went.
2. The loop stops *before* its limit, so `10 0 do` runs for 0 to 9, ten times. `0 0 do` runs 65,536 times, all the
   way round. `?do` skips the loop when the limit and the start are equal.
3. `do` only works while a definition is being compiled. It has to be inside a `:` ... `;`.
4. Use `do` ... `loop` when the number of times is known before the loop starts, as with the five marks. Use `begin` ... `while` ...
   `repeat` when nobody knows how many times, and only a test can say when to stop.
5. Each small word can be tested alone, as in `6 say`. So when the whole thing is wrong, you know which part to
   suspect. And each has a name that says what it does, so the last word reads almost like a sentence.

**Challenge.** Here is one way:

```session
0:/> : divides? ( a b -- flag ) mod 0= ;
0:/> : prime? ( n -- flag ) dup 2 ?do dup i divides? if drop false unloop exit then loop drop true ;
0:/> : primes ( n -- ) 1+ 2 do i prime? if i . then loop cr ;
0:/> 50 primes
2 3 5 7 11 13 17 19 23 29 31 37 41 43 47
```

Trying every divisor is slow. `1000 primes` takes a while, and beyond a few thousand it's a wait. Two changes
each help a great deal: stopping at the square root of *n*, and skipping the even numbers.

## Lab 22. HyForth Meets the Hydra

There are many right answers to each job. Here's one for each.

**1 to 8.**

| Step | What it needs | In the manual |
|---|---|---|
| 1. Run a command | `sh-out`, and `type` or `evaluate` | 22.2 |
| 2. Write a file | `create-file`, `write-line`, `close-file` | 22.3 |
| 3. Read it back | `open-file`, `read-line`, `close-file` | 22.3 |
| 4. The screen | `lib facility`: `page`, `at-xy`, `color` | 22.4 |
| 5. Sound | `lib sound`: `tune` | 22.6 |
| 6. Time | `lib facility`: `ms` | 22.4 |
| 7. Two things at once | `lib events`: `every`, `on-event`, `run-events` | 22.10 |
| 8. A picture | `lib video`: `bitmap`, `pen`, `box`, `circle` | 22.7 |

**Step 1.**

```session
0:/> : programs ( -- n ) s" ls /rom/bin | wc -l" sh-out evaluate ;
0:/> : count ( -- ) ." There are " programs . ." programs." cr ;
0:/> count
There are 73 programs.
```

`evaluate` does a string as if somebody had typed it. What `wc` prints is a number, so `evaluate` leaves that number on the stack. Most
students will use `type` instead, which is a good answer. Then there's a row of spaces before the 73, because `wc` prints it that way,
and "programs." is on a line of its own.

**Steps 2, 3 and 6.**

```session
0:/> s" /ram/log.txt" w/o create-file throw constant f
0:/> s" one" f write-line throw
0:/> s" two" f write-line throw
0:/> s" three" f write-line throw
0:/> f close-file throw
0:/> create line 80 allot
0:/> variable log
0:/> : numbered ( -- )
        s" /ram/log.txt" r/o open-file throw log !
        0 begin 1+ line 80 log @ read-line throw while
        over . line swap type cr
        repeat 2drop log @ close-file throw ;
0:/> numbered
1 one
2 two
3 three
0:/> lib facility
0:/> : ready ( -- ) ." Ready..." cr 2000 ms ." Go!" cr ;
0:/> ready
Ready...
Go!
```

In `numbered`, the line's number stays on the stack under everything else. `over` copies it out from under the length of the line. A
student who finds that hard has a good answer with a variable for the count.

**Step 4.** The three words are `page`, `at-xy` and `color`. The guess that goes wrong is usually the names, and not the
number of them. `at-xy` takes the column first, and then the row, and both count from 0.

```text
lib facility
: me ( -- ) page  yellow color  36 12 at-xy ." Sam"  plain cr ;
me
```

**Step 5.** `s" C4 1 E4 1 G4 1" 0 120 tune`, after `lib sound`. Each note has its name and its beats. The 0 is the channel, and 120 is the
speed, in beats a minute.

**Step 7.**

<!-- session-shown
---
lib events
: dot ( -- ) ." ." ;
: pressed ( source key -- ) 2drop ."  a key!" cr stop-events ;
: dots ( -- ) ['] dot 500 every drop  ['] pressed keys ev-press on-event  run-events ;
!line dots
!wait 12
!raw x
-->

```text
0:/> lib events
0:/> : dot ( -- ) ." ." ;
0:/> : pressed ( source key -- ) 2drop ."  a key!" cr stop-events ;
0:/> : dots ( -- ) ['] dot 500 every drop  ['] pressed keys ev-press on-event  run-events ;
0:/> dots
...... a key!
```

Without events, a loop does it: `begin ." ." 500 ms key? until key drop`, inside a definition. That's a good answer too. It's worth
asking what each one does if the key is pressed just after a dot. The timer and the handler stay when `run-events` ends, so a second
`dots` prints twice as many. `clear-events` forgets them.

**Step 8.**

```text
lib video
320 8 bitmap  clear
12 pen  60 40 260 200 box
14 pen  160 120 60 circle
```

**9.** Any small program will do if it joins three of the jobs and runs from a file in `/sd/0/bob`. Ask the
student to run it for you, and to say what it does. This one uses time, sound and a file. It counts
down to a start, plays three notes, and writes a line in a log:

<!-- session
mkdir /sd/0/bob
echo 'lib sound  lib facility' >/sd/0/bob/go.fs
echo 'variable log' >>/sd/0/bob/go.fs
echo ': go ( -- )' >>/sd/0/bob/go.fs
echo '  ." Ready..." cr 2000 ms' >>/sd/0/bob/go.fs
echo '  s" C4 1 E4 1 G4 1" 0 120 tune  ." Go!" cr' >>/sd/0/bob/go.fs
echo '  s" /ram/log.txt" w/o create-file throw log !' >>/sd/0/bob/go.fs
echo '  s" We started." log @ write-line throw  log @ close-file throw ;' >>/sd/0/bob/go.fs
echo 'go' >>/sd/0/bob/go.fs
-->

```session
0:/> cat /sd/0/bob/go.fs
lib sound  lib facility
variable log
: go ( -- )
  ." Ready..." cr 2000 ms
  s" C4 1 E4 1 G4 1" 0 120 tune  ." Go!" cr
  s" /ram/log.txt" w/o create-file throw log !
  s" We started." log @ write-line throw  log @ close-file throw ;
go
0:/> forth /sd/0/bob/go.fs
Ready...
Go!
0:/> cat /ram/log.txt
We started.
```

**Questions.**

1. The student's own view, with a reason. Most find sound the easiest, since it's one line, and step 7 the hardest,
   because two things happen in an order that nobody has written down.
2. `read-line` stops when the place is full, and gives the rest of the line next time, as if it were another line. Nothing is lost, and nothing
   else in memory is spoiled. But the line numbers come out wrong.
3. Yes. `open-file` can open `/dev/sndctl` or `/dev/vid/draw`, and `write-line` can write the same lines of text that `echo`
   sent. Underneath, `tune` and `circle` do just that.
4. A word that can fail leaves an *ior* on the stack, which is 0 if it worked. `throw` does nothing with a 0. With anything else it stops the
   program, and prints a message, such as `not found`. A program that wants to carry on looks at the *ior* itself, with `if`. Or it runs the
   whole word with `catch`, which leaves the error's number, and goes on.

**Challenge.** Here's the picture, done with text:

```text
s" /dev/vid/draw" w/o open-file throw constant d
: draw ( addr n -- ) d write-line throw ;

echo bitmap 320 8 >/dev/vid/ctl
s" clear 0" draw
s" pen 12" draw
s" box 60 40 260 200" draw
s" circle 160 120 60" draw
```

Those lines are typed at the prompt. In a file, the `echo` has to be `s" echo bitmap 320 8 >/dev/vid/ctl" sh drop`, with `lib hydra`. A second word like
`draw` writes to `/dev/sndctl`. The student's preference needs a reason. The libraries' words are shorter. The text shows what the Hydra is
really being told, and works in any language that can write a file.

<!-- end if -->

## Lab 23. Three Languages

**1.** The guess comes first. The answer is seven, which step 2 works out, and students often guess more. Then
come the student's own five counts. A player who guesses at random can take a dozen guesses or more. A player who
halves what's left each time never needs more than seven. Five games of seven or fewer often mean the student
found that way before step 2 asked for it.

**2.** Guess the middle of what's left, every time: 50, then 25 or 75, and so on. Each guess halves the
possibilities, and 100 halved seven times is less than 1. That's because 2 to the power 7 is 128, which is more
than 100. So seven guesses are always enough.

**3.** The lines come from the manual's section 27.5, in the two languages the student didn't type.

<!-- if hybasic -->
**4.** In HyBASIC, for example, change the loop's last line, and add these lines after it:

```text
LOOP UNTIL GUESS = SECRET OR TRIES = 7
IF GUESS = SECRET THEN
  PRINT "Right! You took"; TRIES; "guesses."
ELSE
  PRINT "No more guesses. It was"; SECRET
END IF
```
<!-- if hylang -->
**4.** In hylang, for example, `play` gets a new first case, which comes before the others:

```text
  (cond
    {(== guess secret) (print "Right! You took" tries "guesses.")}
    {(== tries 7) (print "No more guesses. It was" secret)}
    {(< guess secret) (do (print "Too small.") (play))}
    {T (do (print "Too big.") (play))})})
```

`cond` takes the first case whose test is true. So the order matters: a right guess on the seventh turn still wins.
<!-- if hyforth -->
**4.** In HyForth, for example, change the end of `play`, from its `begin`:

```text
  begin
    ask  1 tries +!  judge
    if ." Right! You took " tries @ . ." guesses." cr exit then
  tries @ 7 = until
  ." No more guesses. It was " secret @ . cr ;
```

`exit` leaves the word at once. It comes before the test for seven, so a right guess on the seventh turn still wins.
<!-- end if -->


**5 and 6.** On the manual's Hydra, counting to 10,000 takes HyForth 12 ticks, less than a tenth of a second. hylang
takes about 0.4 seconds, and HyBASIC about 0.7 (the manual's section 27.6). So hylang is about 7 times slower than
HyForth, and HyBASIC about 11 times. A student's own times may differ a little. Counting to 40,000 takes each language
about four times as long. hylang does it as four counts of 10,000, as the sheet says. The surprise is HyForth's answer:

<!-- session --class none
-->

```session
0:/> : count-up ( n -- count ) 0 swap 0 do 1+ loop ;
0:/> 40000 count-up .
-25536
0:/> 40000 count-up u.
40000
```

40,000 doesn't fit in a signed 16-bit cell, whose largest value is 32,767. The count is right, bit for bit, but
`.` reads the top bit as a minus sign. `u.` prints the same cell as an unsigned number.

**Questions.**

1. `play` calls itself. When the guess is wrong, the function's last act is to call `play` again. That's
   recursion, doing a loop's job.
2. `INPUT` prints the question, reads the line, and turns it into a number, all in one statement. In hylang,
   `read-line` reads and `val` converts. In HyForth, `accept` reads the characters and `>number` converts them.
   The program has to manage the buffer and the stack between the two.
3. HyForth's numbers are 16-bit cells, which the 65C02 adds in a few instructions. hylang and HyBASIC use numbers
   of any size, checked and handled by a library, at every sum. HyForth gives up big numbers, fractions and
   decimals, unless it loads a library, and a good deal of convenience.
4. For most programs, the hours a person spends writing and correcting them matter far more than the seconds the
   computer spends running them. Choose the language that gets you a *correct* program soonest, and look for
   speed only where it's really needed.
5. For a quiz, HyBASIC. Strings, `INPUT` and `DATA` make it easy, and anyone can read it. For the 200th Fibonacci
   number, hylang or HyBASIC. The number has 42 digits, far beyond HyForth's cells. For a light a thousand times a
   second, HyForth or machine code. The others can't get round a loop that fast.

<!-- if hybasic -->
**Challenge.** Here is one way, in HyBASIC:

```session s,_b_or_r?_
0:/> 10 LO = 1 : HI = 100
0:/> 20 DO
0:/> 30   G = (LO + HI) \ 2
0:/> 40   PRINT "Is it"; G
0:/> 50   INPUT "s, b or r"; A$
0:/> 60   IF A$ = "s" THEN LO = G + 1
0:/> 70   IF A$ = "b" THEN HI = G - 1
0:/> 80 LOOP UNTIL A$ = "r"
0:/> 90 PRINT "I knew it."
0:/> RUN
Is it 50
s, b or r? s
Is it 75
s, b or r? b
Is it 62
s, b or r? s
Is it 68
s, b or r? r
I knew it.
```
<!-- if hylang -->
**Challenge.** Here is one way, in hylang, as the file `think.hl`:

```text
; think.hl - the Hydra guesses your number
(fun {turn lo hi} {do
  =(g (div (+ lo hi) 2))
  (print "Is it" g)
  (write "s, b or r? ")
  =(a (read-line))
  (cond
    {(== a "s") (turn (+ g 1) hi)}
    {(== a "b") (turn lo (- g 1))}
    {(== a "r") (print "I knew it.")}
    {T (turn lo hi)})})
(turn 1 100)
```

`lo` and `hi` are the lowest and the highest that it could still be. Each answer calls `turn` again, with one of them
moved. An answer that isn't one of the three asks the same question again.
<!-- if hyforth -->
**Challenge.** Here is one way, in HyForth, as the file `think.fs`:

```text
\ think.fs - the Hydra guesses your number
variable lo    1 lo !
variable hi  100 hi !
: middle ( -- n ) lo @ hi @ + 2/ ;
: ask ( -- c ) ." Is it " middle . cr ." s, b or r? " key dup emit cr ;
: think ( -- )
  begin ask dup [char] r <> while
    case
      [char] s of middle 1+ lo ! endof
      [char] b of middle 1- hi ! endof
    endcase
  repeat drop ." I knew it." cr ;

think
```

`lo` and `hi` are the lowest and the highest that it could still be, and each answer moves one of them. `ask` leaves the key
that was pressed. An answer that isn't one of the three asks the same question again.
<!-- end if -->
