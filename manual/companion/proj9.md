# Project 9. Secret Codes

> **THIS PROJECT:** Two lessons, after Labs 18 and 19, and one more for the challenge. Manual: Chapter 21, and
> section 22.2. You need a Hydra. In hylang, you'll use characters and strings, `map` over a list, functions that
> give values instead of printing them, and a program's arguments.

<p class="fields">Name <span></span> Started <span class="short"></span> Finished <span class="short"></span></p>

### Your plan

| Lesson | By the end of it | ☐ |
|---|---|---|
| 1 | `codes.hl` is typed in and works. You've answered "Understand it first", and read "How it's marked" at the end | ☐ |
| 2 | Four of your changes work, and your program has read a message someone else put into code | ☐ |

Keep your work in `/sd/0/work`, or in your own directory if you share a Hydra. End each lesson with Card 10's steps. On
the web emulator, that's **Save card**, and **Load…** next time (section 2.1). Missed a lesson? Your files are where
you left them. Carry on from the first milestone you haven't ticked.

### The starting point

Julius Caesar is said to have sent his letters in a simple code. Each letter moves three places along the alphabet,
so A becomes D, B becomes E, and Z goes round to C. The number of places is the **key**. To read the message, you
move each letter back again.

Type this into `/sd/0/work/codes.hl` with `edit`. Then `cd /sd/0/work`, and run it with a key and a message. Put
the message in single quotes, so that the shell gives it to the program as one word, spaces and all.

<!-- listing samples/codes.hl -->

```text
; codes.hl - secret messages in Caesar's code: each letter moves along the
; alphabet by the key.  hylang codes.hl 3 'Meet me at noon' puts a message
; into code, and the key -3 takes it out again

(fun {shift c key} {do
  =(a (if (upper? c) 65 97))               ; The code of A, or of a
  =(n (- (char-code c) a))                 ; The letter's place: 0 for A ... 25 for Z
  (code-char (+ a (mod (+ n key) 26)))})   ; Moved on by the key, and round past Z

(fun {encode text key} {str-join
  (map (fn {c} {if (alpha? c) (shift c key) c}) (str-chars text)) ""})

(if (== (len args) 3)
  (print (encode (thd args) (val (snd args))))
  (print "usage: hylang codes.hl key 'message'"))
```

<!-- session
mkdir /sd/0/work
cd /sd/0/work
!file samples/codes.hl
-->

```session
0:/work> hylang codes.hl 3 'Meet me at noon, by the old oak.'
Phhw ph dw qrrq, eb wkh rog rdn.
0:/work> hylang codes.hl -3 'Phhw ph dw qrrq, eb wkh rog rdn.'
Meet me at noon, by the old oak.
```

To try the functions one at a time, start `hylang` and load the file. It prints its usage line first, because at
the prompt there's no key. Then the functions are yours to call:

<!-- session
mkdir /sd/0/work
cd /sd/0/work
!file samples/codes.hl
hylang
-->

```session
hylang> (load "codes.hl")
usage: hylang codes.hl key 'message'
=> NIL
hylang> (shift \Z 1)
=> \A
hylang> (encode "Zebra" 1)
=> "Afcsb"
```

### Understand it first

1. ✎ Work out `(shift \Z 1)` by hand, a line at a time. What are `a` and `n`? What does `mod` do, and why is it
   needed?

<div class="write l3"></div>

2. ✎ What happens to a character that isn't a letter, such as a space or a comma? Which part of the program
   decides?

<div class="write l2"></div>

3. ✎ `encode` doesn't print anything. It gives back a string, and the last lines print it. Why is that more useful?
   The times table in section 21.16 has a hint.

<div class="write l2"></div>

4. ✎ Why does the key -3 undo the key 3? What does the key 26 do? And 29?

<div class="write l2"></div>

5. ✎ What's in `args` when you type `hylang codes.hl 3 'Hi there'`? Why does the program use `(val (snd args))`,
   and not just `(snd args)`? Section 21.14 tells you.

<div class="write l2"></div>

### Make it yours

Make at least four of these changes, and tick each one when it works. For the top mark, one of the four should be
an idea of your own. Write it in the last row.

| ☐ | Change |
|---|---|
| ☐ | Add a function `decode`, so that you never need a minus sign: `hylang codes.hl -d 3 'Phhw'` |
| ☐ | With no message, ask for the key and the message. Use `read-line`, from section 22.2 |
| ☐ | Put a whole file into code, and write the code into another file. Use `read-file` and `write-file`, from section 22.2 |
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
| ☐ | It's saved in `/sd/0/work` |

✎ What was the hardest bug, and how did you find it?

<div class="write l4"></div>

<p class="fields">Seen running by <span></span> Date <span class="short"></span></p>

### How it's marked

Your teacher marks a project on these four rows. In each row, circle the box that you think fits your project.

| | 4 | 3 | 2 | 1 |
|---|---|---|---|---|
| **It works** | It does everything you planned, and copes with mistakes and silly input | It does what you planned, when it's used in the normal way | It runs, but with faults | It doesn't run, or it's still the starting listing |
| **It's yours** | Four or more changes, and at least one is your own idea | The changes you chose from the list | One or two small changes | No changes yet |
| **It can be read** | Clear names, comments that say *why*, and a tidy layout. It's built from small pieces, each one tested | A classmate could follow it | It's hard to follow | No comments, and all one lump |
| **You can explain it** | You can explain any line, and say what you'd do differently next time | You can explain how it works overall | You can say what it does, but not how | You can't explain it yet |

> **CHALLENGE:** ★ Break a code without trying every key. The commonest letter in English is E. Count how often
> each letter comes in a long secret message. A hash will help, as in section 21.12. Find the commonest letter, and
> work out how far it is from E. That's probably the key. How short can a message be before your breaker gets it
> wrong?
