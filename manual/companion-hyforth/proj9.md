# Project 9. Secret Codes

> **THIS PROJECT:** Two lessons, after Labs 6 and 21, and one more for the challenge. Manual: sections 21.11, 21.16, 22.3
> and 22.9. You need a Hydra. In HyForth, you'll use strings a letter at a time, small words that each do one job, and a
> program's arguments.

<p class="fields">Name <span></span> Team <span class="short"></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `codes.fs` is typed in and works. You've answered "Understand it first" | ☐ |
| 2 | Four of your changes work, and your program has read a message someone else put into code | ☐ |

### Who does what

Work as two pairs, the **code makers** and the **code breakers**, one pair at each seat. The makers put messages into
code, and leave them in `/sd/0/team`. The breakers try to read them, without the key.

| The part | Owner | Tester | Works on |
|---|---|---|---|
| Makers: `decode`, and `-d` | | | |
| Makers: whole files, or the five-letter groups | | | |
| Breakers: every key from 1 to 25 | | | |
| Breakers: the commonest letter, or the keyword code | | | |

### The starting point

Julius Caesar is said to have sent his letters in a simple code. Each letter moves three places along the alphabet,
so A becomes D, B becomes E, and Z goes round to C. The number of places is the **key**. To read the message, you
move each letter back again.

In your own directory, type this into `codes.fs` with `edit`. Then run it with a key and a message. Put
the message in single quotes, so that the program gets it as one word, spaces and all.

<!-- listing samples/codes.fs -->

```text
\ codes.fs - secret messages in Caesar's code: each letter moves along the
\ alphabet by the key.  forth codes.fs 3 'Meet me at noon' puts a message
\ into code, and the key -3 takes it out again
lib args
variable places   0 places !            \ The key: how far each letter moves

: capital? ( c -- flag ) [char] A [char] Z 1+ within ;
: small?   ( c -- flag ) [char] a [char] z 1+ within ;

: round ( n -- n' )                     \ Past Z, back to A: 0 to 25
  26 mod  dup 0< if 26 + then ;
: move-from ( c a -- c' )               \ a: the code of A, or of a
  >r  r@ -                              \ The letter's place: 0 for A ... 25 for Z
  places @ +  round  r> + ;

: shift ( c -- c' )                     \ One character, moved if it's a letter
  dup capital? if [char] A move-from exit then
  dup small?   if [char] a move-from then ;

: encode ( addr n -- )                  \ A whole message, where it is in memory
  over + swap ?do  i c@ shift i c!  loop ;

: number-of ( addr n -- n )             \ "-3" to -3
  over c@ [char] - = dup >r             \ Is there a minus sign?
  if 1- swap 1+ swap then
  0 0 2swap >number 2drop drop
  r> if negate then ;

: codes ( -- )
  argc 3 = if
    1 arg number-of places !
    2 arg 2dup encode type cr
  else ." usage: forth codes.fs key 'message'" cr then ;

codes
```

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/codes.fs
-->

```session
0:/bob> forth codes.fs 3 'Meet me at noon, by the old oak.'
Phhw ph dw qrrq, eb wkh rog rdn.
0:/bob> forth codes.fs -3 'Phhw ph dw qrrq, eb wkh rog rdn.'
Meet me at noon, by the old oak.
```

To try the words one at a time, include the program at the prompt. It prints its usage line, and then they're yours:

<!-- session
mkdir /sd/0/bob
cd /sd/0/bob
!file samples/codes.fs
-->

```session
0:/bob> include codes.fs
usage: forth codes.fs key 'message'
0:/bob> 1 places !
0:/bob> char Z shift emit
A
0:/bob> char m shift emit
n
```

### Understand it first

1. ✎ `char Z` leaves the code of the letter Z. Work out `char Z shift` by hand when the key is 1, with the stack after each
   word. What does `round` do, and why is it needed?

<div class="write l3"></div>

2. ✎ What happens to a character that isn't a letter, such as a space or a comma? Which word decides?

<div class="write l2"></div>

3. ✎ `encode` doesn't print anything. It changes the message where it is in memory. Why is that more useful? Think about
   putting a whole file into code.

<div class="write l2"></div>

4. ✎ Why does the key -3 undo the key 3? What does the key 26 do? And 29? Why does `round` need its `if`?

<div class="write l2"></div>

5. ✎ What are `argc`, `1 arg` and `2 arg` when you type `forth codes.fs 3 'Hi there'`? And without the quotes? Why does the
   program need `number-of`?

<div class="write l2"></div>

### Make it yours

Between you, make at least four of these, and at least one each. One should be your own idea. Tick each one when it
works, and write its owner's initials beside it.

| ☐ | Change |
|---|---|
| ☐ | Add a word `decode`, so that you never need a minus sign: `forth codes.fs -d 3 'Phhw'` |
| ☐ | With no message, ask for the key and the message. Use `accept` |
| ☐ | Put a whole file into code, and write the code into another file. Use `read-line` and `write-line` |
| ☐ | Make a code breaker. Print the message moved back by every key from 1 to 25, and spot the one that's English |
| ☐ | Write the code the way code clerks did. Use capitals in groups of five, and leave out the spaces and commas: `PHHWP HDWQR` |
| ☐ | The key 13 is its own undo. The same key puts a message into code and takes it out again. Show it, and say why |
| ☐ | Make a keyword code. Each letter moves by the next letter of a keyword, again and again: A by 0, B by 1 ... |
| ☐ | My own idea: |

✎ Write the word you're proudest of here.

<div class="write l6"></div>

<div class="pagebreak"></div>

### Show it

| ☐ | Before you call it finished |
|---|---|
| ☐ | Someone else has given you a message in code, with its key, and your program read it |
| ☐ | It copes with no arguments at all, and says how to use it |
| ☐ | Each word has a stack diagram |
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
> each letter comes in a long secret message. A table of 26 counts, made with `create` and `allot`, will help. Find the commonest letter, and
> work out how far it is from E. That's probably the key. How short can a message be before your breaker gets it
> wrong?
