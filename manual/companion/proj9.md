# Project 9. Secret Codes

> **THIS PROJECT:** Two lessons, after Labs 6 and 21, and one more for the challenge. Manual: sections 25.9, 25.12, 26.1
> and 26.3. You need a Hydra. In HyBASIC, you'll use strings a letter at a time, functions that give values instead of
> printing them, and a program's arguments.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `codes.bas` is typed in and works. You've answered "Understand it first" | ☐ |
| 2 | Four of your changes work, and your program has read a message someone else put into code | ☐ |

### Who does what

Work as two pairs, the **code makers** and the **code breakers**, one pair at each seat. The makers put messages into
code, and leave them in `/sd/0/team`. The breakers try to read them, without the key.

| The part | Owner | Tester | Works on |
|---|---|---|---|
| Makers: `DECODE$`, and `-d` | | | |
| Makers: whole files, or the five-letter groups | | | |
| Breakers: every key from 1 to 25 | | | |
| Breakers: the commonest letter, or the keyword code | | | |

### The starting point

Julius Caesar is said to have sent his letters in a simple code. Each letter moves three places along the alphabet,
so A becomes D, B becomes E, and Z goes round to C. The number of places is the **key**. To read the message, you
move each letter back again.

In your own directory, type this into `codes.bas` with `edit`. Then run it with a key and a message. Put
the message in single quotes, so that the program gets it as one word, spaces and all.

<!-- listing samples/codes.bas -->

```text
' codes.bas - secret messages in Caesar's code: each letter moves along the
' alphabet by the key.  basic codes.bas 3 'Meet me at noon' puts a message
' into code, and the key -3 takes it out again
IF ARG$(2) = "" THEN
  PRINT "usage: basic codes.bas key 'message'"
  END 1
END IF
PRINT ENCODE$(ARG$(2), VAL(ARG$(1)))
END

' A letter, moved along the alphabet, and round past Z
FUNCTION SHIFT$ (C$, PLACES)
  A = ASC("a")                          ' The code of a, or of A
  IF C$ = UCASE$(C$) THEN A = ASC("A")
  N = ASC(C$) - A                       ' The letter's place: 0 for A ... 25 for Z
  N = (N + PLACES) MOD 26
  IF N < 0 THEN N = N + 26
  SHIFT$ = CHR$(A + N)
END FUNCTION

' A whole message, a character at a time
FUNCTION ENCODE$ (TEXT$, PLACES)
  OUT$ = ""
  FOR I = 1 TO LEN(TEXT$)
    C$ = MID$(TEXT$, I, 1)
    IF UCASE$(C$) >= "A" AND UCASE$(C$) <= "Z" THEN C$ = SHIFT$(C$, PLACES)
    OUT$ = OUT$ + C$
  NEXT I
  ENCODE$ = OUT$
END FUNCTION
```

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/codes.bas
-->

```session
0:/bob> basic codes.bas 3 'Meet me at noon, by the old oak.'
Phhw ph dw qrrq, eb wkh rog rdn.
0:/bob> basic codes.bas -3 'Phhw ph dw qrrq, eb wkh rog rdn.'
Meet me at noon, by the old oak.
```

To try the functions one at a time, load the program and run it. It prints its usage line, because at the prompt
there's no message. Then the functions are yours to call:

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/codes.bas
-->

```session
0:/bob> LOAD "codes.bas"
0:/bob> RUN
usage: basic codes.bas key 'message'
0:/bob> PRINT SHIFT$("Z", 1)
A
0:/bob> PRINT ENCODE$("Zebra", 1)
Afcsb
```

### Understand it first

1. ✎ Work out `SHIFT$("Z", 1)` by hand, a line at a time. What are `A` and `N`? What does `MOD` do, and why is it
   needed?

<div class="write l3"></div>

2. ✎ What happens to a character that isn't a letter, such as a space or a comma? Which part of the program
   decides?

<div class="write l2"></div>

3. ✎ `ENCODE$` doesn't print anything. It gives back a string, and the main program prints it. Why is that more useful?
   Think about putting a whole file into code.

<div class="write l2"></div>

4. ✎ Why does the key -3 undo the key 3? What does the key 26 do? And 29? When is `N` less than 0, and what does the
   program do about it?

<div class="write l2"></div>

5. ✎ What are `ARG$(1)` and `ARG$(2)` when you type `basic codes.bas 3 'Hi there'`? And without the quotes? Why does the
   program use `VAL(ARG$(1))`, and not just `ARG$(1)`?

<div class="write l2"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Change |
|---|---|
| ☐ | Add a function `DECODE$`, so that you never need a minus sign: `basic codes.bas -d 3 'Phhw'` |
| ☐ | With no message, ask for the key and the message. Use `INPUT` and `LINE INPUT` |
| ☐ | Put a whole file into code, and write the code into another file. Use `OPEN` and `LINE INPUT #`, from section 26.1 |
| ☐ | Make a code breaker. Print the message moved back by every key from 1 to 25, and spot the one that's English |
| ☐ | Write the code the way code clerks did. Use capitals in groups of five, and leave out the spaces and commas: `PHHWP HDWQR` |
| ☐ | The key 13 is its own undo. The same key puts a message into code and takes it out again. Show it, and say why |
| ☐ | Make a keyword code. Each letter moves by the next letter of a keyword, round and round the word. A moves 0, B moves 1, and so on |
| ☐ | My own idea: |

✎ Write the function you're proudest of here.

<div class="write l6"></div>

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Someone else has given you a message in code, with its key, and your program read it |
| ☐ | It copes with no arguments at all, and says how to use it |
| ☐ | Each function has a comment that says what it gives back |
| ☐ | The team's copy is in `/sd/0/team`, and each part is in its owner's directory |

✎ What was the hardest bug, and how did you find it?

<div class="write l4"></div>

<p class="fields">Seen running by <span></span> Date <span class="short"></span></p>

### How it's marked

"How Projects Work", at the start of the projects, has the four rows in full. In each column, circle the number that
you think fits.

| It works (the team) | Your own part | It can be read | You can explain it |
|---|---|---|---|
| 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 | 4 &nbsp; 3 &nbsp; 2 &nbsp; 1 |

> **CHALLENGE:** ★ Break a code without trying every key. The commonest letter in English is E. Count how often
> each letter comes in a long secret message. An array of 26 numbers will help, as in section 25.10. Find the commonest letter, and
> work out how far it is from E. That's probably the key. How short can a message be before your breaker gets it
> wrong?
