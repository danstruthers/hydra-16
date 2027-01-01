# Chapter 31. The Assembler

An **assembler** turns assembly language into machine code. The Hydra's is called `as`. It reads a **source file**,
which is a text file of instructions, usually with a name ending in `.s`. It writes a **program**, a file that the
Hydra can run like any other command. `as` speaks the language of **ca65**, the assembler in the cc65 package that
people use for 6502 programs on PCs. So programs, and books about ca65, work on both.

> **IN THIS CHAPTER:** You'll write, assemble and run programs in assembly language, learn the whole of `as`'s
> language, use HydraOS's system calls, and put machine code inside HyBASIC and HyForth programs. **You need:**
> Chapter 30, and the screen editor (section 8.6).

```text
as [-bl] file.s|- [out|-]
```

| Option | What it does |
|---|---|
| `-l` | Write a **labels file** too, *out*`.lbl`, for the debugger and the disassembler (section 31.17) |
| `-b` | Write only the bytes, without a program's header (section 31.17) |
| *out* | The program's name. Without it, the name is *file.s* without its `.s` |
| `-` | In place of *file.s*, read the source from standard input: a pipe or a `<` file. In place of *out*, write the program to standard output (section 31.17) |

## 31.1 Your first program

Here's a whole program in assembly language. It's about twenty instructions, and it prints a triangle of stars. Go
to `/ram` with `cd /ram`, start `edit stars.s`, and type it in. The columns don't have to line up as neatly as these
do, because one space is as good as ten.

<!-- listing samples/stars.s -->

```text
; stars - a triangle of stars
.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "stars", main

ROWS        = 5                 ; How many rows

.zeropage
row:        .res 1              ; The row it's on: 1 to ROWS
count:      .res 1              ; The stars still to print on it

.code
main:       lda #1              ; The first row
            sta row
@row:       lda row             ; As many stars as the row's number
            jsr line
            inc row             ; The next row, till the last is done
            lda row
            cmp #ROWS + 1
            bne @row
            rts

; A line of stars: .A of them (1 or more)
line:       sta count
@star:      lda #'*'
            jsr PUTC
            dec count
            bne @star
            lda #LF             ; The line's end
            jsr PUTC
            rts
```

Save it with <kbd>CTRL</kbd>-<kbd>O</kbd>, then <kbd>RETURN</kbd>. Leave `edit` with <kbd>CTRL</kbd>-<kbd>X</kbd>.
Then assemble the program and run it:

<!-- session
cd /ram
!file samples/stars.s
-->

```session
/ram> as stars.s
/ram> ./stars
*
**
***
****
*****
```

`as stars.s` said nothing, which means it worked. It made the program `stars`, and `./stars` runs the `stars` in this
directory. Now look at the source a piece at a time:

* A `;` starts a **comment**. Everything after it on the line is for people, and `as` skips it.
* `.include` reads in another file of source. `hydra.inc` gives the names of HydraOS's system calls and constants,
  such as `PUTC`. `hyx2.inc` has `HYX2_PROGRAM`. `macros.inc` has `LF`, and the macros that the next section's
  program uses. They're all in `/lib/as`, without their comments, to save room in the ROM. The sample card (Chapter 2)
  has the same files with their comments, in `/sd/0/sample/as/lib`.
* `HYX2_PROGRAM "stars", main` makes the program's **header**. It says the program's name is `stars`, and that it
  starts at `main`.
* `ROWS = 5` makes a **constant**. From then on, `ROWS` means 5.
* `.zeropage` and `.code` say which **segment** the lines after them go into (section 31.8). The variables go on the
  zero page, and the instructions go in the code. `row` and `count` are the variables, and `.res 1` **reserves** a
  byte for each.
* `main:`, `line:` and `@row:` are **labels**, which are names for places in the program (section 31.5).
* `main` puts 1 in `row`, then goes round a loop. It calls the subroutine `line` with the row's number in A, and adds
  1 to `row`. `bne @row` sends it round again until `row` is `ROWS + 1`.
* `line` prints A stars. `jsr PUTC` is a **system call**, which asks HydraOS to do something. Here it prints the
  character in A (section 31.13). A system call may change A, X and Y, so `line` keeps its count in `count`, not in
  X. `dec count` takes 1 from the count and sets Z when it reaches 0. Until then, `bne @star` goes round again.
* `LF` is the code of a new line, 10.
* A program ends when its `main` returns, at the last `rts`.

If you make a mistake, `as` tells you where (section 31.18). Fix it in `edit`, and assemble again.

> **TRY THIS:** Change `ROWS` to 10, assemble again, and run it. Then change the `'*'` to another character. Can
> you make the triangle point the other way, with the longest row first? Hint: start `row` at `ROWS`, and count down.

## 31.2 A bigger program: hi.s

The SD card has some sample programs, with their sources, in `/sd/0/sample/as`. Copy `hi.s` into `/ram`, assemble
it, and run it:

```session
0:/> cd /ram
/ram> cp /sd/0/sample/as/hi.s .
/ram> as hi.s
/ram> ./hi Ann Bob
Hello, Ann!
Hello, Bob!
I'm task 3, in /ram, in window 0.
/ram> ./hi
Hello, you!
I'm task 3, in /ram, in window 0.
```

Given names, `hi` greets each one. Given none, it greets you. Then it says which task it's running in, and its
current directory. `./hi` runs the `hi` in this directory. Plain `hi` would look for it in `/bin` too.

## 31.3 Inside hi.s

Here is `hi.s`. It's longer than `stars.s`, and it uses more of what `as` can do. Don't worry if parts of it look
strange. The rest of this chapter explains every one.

<!-- listing ../hydra-os/sdk/asm/samples/hi/hi.s -->

```text
; ****************************************************************************
; hi [name ...] - a sample RAM program (the assembly SDK's: sdk/asm/README.md).  It greets each name it's given (or
; you), then says where it runs: its task (GETPID), its current directory (GETCWD) and its window ($window, from its
; environment: ENV_GET).
;   % hi Ann Bob
;   Hello, Ann!
;   Hello, Bob!
;   I'm task 3, in /ram, in window 0.

.include "hydra.inc"                                        ; The calls and constants (made from spec/api.def)
.include "hyx2.inc"                                         ; The header: HYX2_PROGRAM
.include "macros.inc"                                       ; LDR, MOVR, PRINT, CALL, CHECK

            HYX2_PROGRAM "hi", main                         ; Its name, and where it starts

.zeropage
arg:        .res        2                                   ; An argument (its zero page: $22-$7F)

.bss
cwd:        .res        PATH_MAX + 1                        ; Its current directory
window:     .res        8                                   ;   and window

.code

; Its arguments at r0: strings one after another, each zero-terminated, an empty one after the last.  Returning
; ends it, with code 0 (EXITS)
main:
            MOVR        arg, r0
            lda         (arg)
            bne         @name
            LDR         arg, s_you                          ; None: you
@name:
            PRINT       "Hello, "                           ; "Hello, NAME!"
            MOVR        r0, arg
            CALL        PUTS
            PRINT       s_bang
:
            lda         (arg)                               ; The next: past this one's 0
            inc         arg
            bne         :+
            inc         arg + 1
:
            cmp         #0
            bne         :--
            lda         (arg)
            bne         @name
            PRINT       "I'm task "                         ; Its task: 0-15, in decimal
            CALL        GETPID
            cmp         #10
            bcc         :+
            pha
            lda         #'1'
            CALL        PUTC
            pla
            sec
            sbc         #10
:
            ora         #'0'
            CALL        PUTC
            PRINT       ", in "                             ; Its current directory
            LDR         r0, cwd
            CALL        GETCWD
            PRINT       cwd
            LDR         r0, s_window                        ; Its window, if its environment has one
            LDR         r1, window
            LDR         r2, 7
            stz         r3
            stz         r3 + 1
            lda         #$FF                                ; (This task's)
            CALL        ENV_GET
            CHECK       @end                                ; (Not there: C = 1, .A = E_NOENT)
            tax
            stz         window,X                            ; (Its value: zero-terminated)
            PRINT       ", in window "
            PRINT       window
@end:
            PRINT       s_end
            rts

.rodata
s_you:      .byte       "you", 0, 0
s_bang:     .byte       "!", LF, 0
s_window:   .byte       "window", 0
s_end:      .byte       ".", LF, 0
```

Here's what's new:

* `LDR`, `MOVR`, `PRINT`, `CALL` and `CHECK` are **macros**, from `macros.inc` (section 31.11). A macro is a name
  for several instructions. `PRINT "Hello, "` stands for the instructions that print that string.
* `.bss` and `.rodata` are two more segments (section 31.8). The BSS holds the buffers `cwd` and `window`, and the
  read-only data holds the strings.
* A label alone on a line, `:`, has no name. `:+` means the next one, and `:--` the one two back.
* A program starts with its arguments in r0. `main` walks along them, greeting each.
* `CALL PUTS` is another system call, the same as `jsr PUTS`. It prints the string at r0.
* The comment at the top shows a run that ends `in window 0`. `hi` prints that part only when its environment has a
  variable called `window`, and it uses the system call `ENV_GET` to look for it. In the run above there was none,
  so `CHECK @end` skipped the last two `PRINT`s.

## 31.4 What's on a line

Each line of a source can have any of these, in this order:

1. a **label**, ending with a colon: `main:`
2. a **statement**. That's an instruction (`lda #1`), a **directive** that starts with a dot (`.byte 1, 2, 3`), the
   use of a macro (`PRINT "Hello"`), or a constant (`ROWS = 5`)
3. a **comment**, from a `;` to the end of the line.

Spaces and tabs separate the parts. How many you use doesn't matter, so line your columns up as you like. You can
write instruction names and directives in capitals or small letters (`LDA`, `lda`). Names are different: `Count` and
`count` are two different names. A line can be 255 characters long.

Instructions are written as in section 30.6: `lda #$41`, `sta $22,x`, `lda (r0),y`, `jmp ($1234,x)`, `asl a`. When
an address is under $100, `as` uses the shorter zero page form. To force the 3-byte form, write `a:` before the
address, as in `lda a:$12`. To insist on the zero page form, write `z:`.

## 31.5 Labels

A label names the place it's at. There are three kinds:

| Kind | Written | Where its name can be used |
|---|---|---|
| A **label** | `main:` | Everywhere in the program |
| A **cheap local** label | `@loop:` | Only between the two normal labels around it |
| An **unnamed** label | `:` | Through `:+` (the next one), `:++` (the one after that), `:-` (the last one), `:--` ... |

Cheap locals let every routine have its own `@loop` and `@done`, without inventing a new name each time. Unnamed
labels are for little hops of a line or two:

```text
            lda count
            bne :+              ; (Not zero: past the inx)
            inx
:           rts
```

A name is made of letters, digits and `_`, and a cheap local has an `@` in front. A name starts with a letter or
`_`, and can be up to 32 characters long.

## 31.6 Numbers and expressions

You can write numbers in four ways:

| Written | Means |
|---|---|
| `65` | Decimal |
| `$41` | Hexadecimal |
| `%01000001` | Binary |
| `'A'` | A character's code: 65 |

Wherever a number goes, an **expression** can go instead. An expression is made of numbers, names and operators.
`as` works expressions out in 32 bits, as signed numbers. `*` alone means the address the statement is at.

| Operator | Means | Example |
|---|---|---|
| `+` `-` `*` `/` | Add, subtract, multiply, divide (whole numbers) | `ROWS + 1` |
| `.mod` | The remainder | `100 .mod 7` is 2 |
| `<` (before) | The low byte | `<$1234` is $34 |
| `>` (before) | The high byte | `>$1234` is $12 |
| `^` (before) | The bank byte (bits 16-23) | |
| `&` `\|` `^` | AND, OR, XOR of the bits | `$F0 & $3C` is $30 |
| `~` | NOT of the bits | |
| `<<` `>>` | Shift left, right | `1 << 4` is 16 |
| `=` `<>` `<` `>` `<=` `>=` | Compare: 1 if it's so, 0 if not | `2 < 3` is 1 |
| `&&` `\|\|` `!` | And, or, not (of true and false) | |
| `( )` | Brackets | `(ROWS + 1) * 2` |

`as` works the operators out in this order, highest first:

1. the ones before a number: `-`, `~`, `<`, `>`, `^`, `!`
2. `*`, `/`, `.mod`, `&`, `^`, `<<`, `>>`
3. `+`, `-`, `|`
4. the comparisons
5. `&&` and `.xor`
6. `||`.

You can use the words `.bitand`, `.bitor`, `.bitxor`, `.bitnot`, `.shl`, `.shr`, `.and`, `.or` and `.not` instead of
the signs.

**Functions** work on what's in brackets after them:

| Function | Gives |
|---|---|
| `.lobyte(x)`, `.hibyte(x)`, `.bankbyte(x)` | Byte 0, 1 or 2 of *x* |
| `.loword(x)`, `.hiword(x)` | The low or high 16 bits of *x* |
| `.strlen("text")` | A string's length |
| `.defined(name)`, `.def(name)` | 1 if *name* has been defined, or 0 if not |
| `.blank(x)` | 1 if nothing's in the brackets (for macros) |
| `.match(a, b)` | 1 if *a* and *b* are the same kinds of thing (for macros) |

## 31.7 Constants

`name = expression` makes a **constant**, which is a name for a number. `name := expression` does the same.
Constants make programs easier to read and to change:

```text
ROWS        = 5                 ; How many rows
SCREEN_W    = 80
MIDDLE      = SCREEN_W / 2
```

A constant isn't stored in the program. Instead, `as` puts its value wherever its name is used. `hydra.inc` is mostly
constants. For example, `PUTC = $F950` is the address of the `PUTC` system call.

## 31.8 Segments: where everything goes

A program has several parts, called **segments**. `as` keeps the lines of each segment together, wherever they are
in the source. When it writes the program, it puts the segments in this order:

| Segment | Directive | What it's for | Where it goes |
|---|---|---|---|
| `ZEROPAGE` | `.zeropage` | Variables on the zero page (`.res` only) | From $22, up to $7F |
| `HEADER` | (`HYX2_PROGRAM`) | The program's header | From $0800 (48 bytes) |
| `CODE` | `.code` | Instructions | After the header |
| `RODATA` | `.rodata` | Data that doesn't change, such as strings and tables | After the code |
| `DATA` | `.data` | Data that starts with a value but may change | After the read-only data |
| `BSS` | `.bss` | Variables that start as 0 (`.res` only) | After the data, but not in the file |

A source starts in `CODE`. `.segment "NAME"` is the long way to switch. `.pushseg` and `.popseg` switch to another
segment for a while, and back.

The BSS isn't kept in the program's file. HydraOS clears it to zeros as it loads the program, so a program with a big
buffer is still a small file. For example, `hi`'s file is 326 bytes, and its BSS is 136 bytes more.

Some programs want to know where their parts went. For them, `as` also defines the names that a linker would:

* `__DATA_LOAD__`, `__DATA_RUN__` and `__DATA_SIZE__`, the data's place and size
* `__BSS_RUN__` and `__BSS_SIZE__`
* `__RAM_START__` ($0800), and `__RAM_SIZE__` and `__RAM_LAST__`, the end of the program's memory
* `__ZP_START__`, `__ZP_SIZE__` and `__ZP_LAST__`.

`as` defines `HYX2_RAM` too, which tells `hyx2.inc` that this is a program in a file.

A program can be 30K at most, from $0800 to $7FFF, with its BSS included. It has 94 bytes of zero page ($22 to $7F).

## 31.9 Data

| Directive | What it puts in the program |
|---|---|
| `.byte` *x*, ... (or `.byt`) | Bytes. These are numbers from -128 to 255, or strings (`"text"`) with a byte for each character |
| `.asciiz "text"`, ... | Strings, one after another, and one 0 after the last |
| `.word` *x*, ... (or `.addr`) | 16-bit numbers, two bytes each, low byte first |
| `.dword` *x*, ... | 32-bit numbers, four bytes each, lowest first |
| `.res` *count* [, *fill*] | *count* bytes, all set to *fill*, or to 0 if there's no *fill* |
| `.incbin "file"` [, *start* [, *count*]] | A file's bytes, or *count* of them from *start* |

```text
.rodata
greeting:   .byte "Hello!", LF, 0   ; A string, a new line, and the 0 that ends it
squares:    .byte 0, 1, 4, 9, 16, 25
jumps:      .word main, line        ; Two addresses
.bss
buffer:     .res 256                ; 256 bytes, cleared as it starts
```

A string in HydraOS ends with a 0 byte, and that's how `PUTS` knows where it stops. A string can't have a `"` in it.
Use its code, `34`, in a `.byte` instead.

## 31.10 Including files

`.include "file"` reads another source file in, as if its lines were in this one. `as` looks for the file first as
it's named, then in the directory of the file that includes it, and then in `/lib/as`. That directory has the files
of the **SDK**, the software development kit, which are the files for writing programs:

| File | What it has |
|---|---|
| `hydra.inc` | Every system call's address, every error code, and HydraOS's constants (Appendix K) |
| `hyx2.inc` | The header macros: `HYX2_PROGRAM` for a program, `HYX2_DRIVER` for a driver, and `HYX2_LIBRARY` |
| `macros.inc` | `LDR`, `MOVR`, `PRINT`, `CALL` and `CHECK`, and the codes `CR`, `LF` and `TAB` |
| `toollib.inc`, `toollib.s` | The tools' library, for options, files and output (section 31.16) |
| `numbers.inc`, `numlib.s` | The numbers and math libraries (section 31.16) |
| `asmlib.inc` | The assembler library itself, for programs that assemble or disassemble |
| `idmllib.inc`, `idmllib.s` | The libraries that read a page of the grid and lay it out in rows |
| `srvlib.inc`, `srvlib.s` | For writing a **server**, which is a driver with files of its own |
| `nslib.s` | For building a namespace from a namespace file, as init does |

Include an SDK library's `.inc` file at the top of a program's source, and its `.s` file at the **end**. That way
the library's code goes after the program's own.

## 31.11 Macros

A **macro** is a piece of source with a name. Using the name puts the piece in, as if you'd typed it. Macros can
have **parameters**. These are names that are replaced by what you write after the macro's name when you use it.

<!-- listing samples/mac.s -->

```text
; mac - a macro of its own
.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "mac", main

; SAY char, times: the character, times times
.macro SAY char, times
            ldx #times
:           lda #char
            phx                 ; (PUTC may change .X: kept on the stack)
            jsr PUTC
            plx
            dex
            bne :-
.endmacro

.code
main:       SAY 'H', 1
            SAY 'o', 5
            SAY '!', 3
            SAY LF, 1
            rts
```

<!-- session
cd /ram
!file samples/mac.s
-->

```session
/ram> as mac.s
/ram> ./mac
Hooooo!!!
```

`.macro NAME param, ...` starts a macro, with up to 9 parameters, and `.endmacro` ends it. `.exitmacro` leaves it
early, inside an `.if` (section 31.12). An unnamed label inside a macro is fine, as here. But a normal label would be
defined twice if you used the macro twice.

The SDK's macros, in `macros.inc`, make the commonest jobs shorter:

| Macro | What it does | The same as |
|---|---|---|
| `LDR r, value` | Put a 16-bit value, often an address, in a call register | `lda #<value`, `sta r`, `lda #>value`, `sta r+1` |
| `MOVR to, from` | Copy one zero page word, such as a call register, to another | Two `lda`s and two `sta`s |
| `PRINT label` | Print the string at *label* | `LDR r0, label` and `jsr PUTS` |
| `PRINT "text"` | Print the text, which is kept in the code with a jump over it | |
| `CALL name` | Make a system call | `jsr name` |
| `CHECK label` | After a call, go to *label* if the call failed (C = 1) | `bcc` past a `jmp label` |

`LDR`, `MOVR` and `PRINT` change A. `PRINT` changes Y and r0 too.

## 31.12 Conditions and checks

**Conditional assembly** assembles some lines only if something is so:

```text
.if ROWS > 9
            .warning "a big triangle"
.elseif ROWS = 0
            .error "no rows"
.else
            ...
.endif
```

| Directive | Assembles the lines after it if |
|---|---|
| `.if` *expr* | *expr* isn't 0 |
| `.ifdef` *name*, `.ifndef` *name* | *name* is defined, or isn't |
| `.ifref` *name*, `.ifnref` *name* | *name* has been used in a line before this one, or hasn't. A file of routines can leave out the ones that nothing calls |
| `.ifblank` ..., `.ifnblank` ... | Nothing follows it on the line, or something does (for a macro's parameters) |
| `.elseif` *expr* | The ones before weren't, and *expr* isn't 0 |
| `.else` | The ones before weren't |
| `.endif` | (This ends the block) |

`.if`s can be inside each other, 16 deep. Three directives check things:

| Directive | What it does |
|---|---|
| `.assert` *expr*, `error`, "message" | Gives the message as an error if *expr* is 0. With `warning` instead of `error`, it gives a warning |
| `.error "message"` | Gives the message as an error, and `as` makes no program |
| `.warning "message"` | Gives the message as a warning, and `as` goes on |

`hyx2.inc` uses `.assert` to check that a program's name is short enough.

Some of ca65's directives don't matter on the Hydra. `as` takes them and ignores them, so that ca65's sources
assemble. They include `.setcpu`, `.import`, `.export`, `.global`, `.macpack`, `.feature`, `.list`, `.case` and
`.smart`.

## 31.13 System calls

A **system call** asks HydraOS to do something, such as print, open a file, start a program, or wait. Each call has
an address in HydraOS's **jump table**, from $F800 up, and a program calls it with `jsr`. The rules are the same for
all of them:

* The inputs go in A, X, Y and the call registers r0 to r15. Each call register is 2 bytes, low byte first, at $02
  to $21.
* The answers come back in the same places. A 16-bit answer comes back in A (its low byte) and X (its high byte).
* **C = 0** means the call worked. **C = 1** means it failed, and A holds the **error code** (Appendix G).
* A call may change A, X, Y, r0 to r15 and the flags. It never changes $22 to $7F, so the program's zero page is
  safe.

Appendix K lists every call. These are the ones a first program needs:

| Call | Inputs | What it does |
|---|---|---|
| `PUTC` | A = a character | Write it to the standard output (the screen) |
| `PUTS` | r0 = a string | Write it, up to its 0 |
| `GETC` | | Read a byte, such as a key, from the standard input into A |
| `OPEN` | r0 = a file's name; A = `O_READ`, `O_WRITE` or `O_RDWR` | Open a file. A = its **fd** (file descriptor) |
| `READ` | A = an fd; r0 = a buffer; r1 = how many bytes | Read. A/X = how many came, or 0 at the end |
| `WRITE` | A = an fd; r0 = the bytes; r1 = how many | Write them |
| `CLOSE` | A = an fd | Close it |
| `ERRSTR` | A = an error code; r0 = a 32-byte buffer | Put the error's message in the buffer |
| `SLEEP` | A/X = how many ticks (200 a second) | Wait |
| `EXITS` | A = the exit code; r0 = a message, or 0 | End the program |

Every program has three fds open as it starts:

* 0 is the **standard input**, usually the keyboard.
* 1 is the **standard output**, the screen.
* 2 is the **standard error**, for error messages. It's usually the screen too.

**Arguments.** A program starts at its `main` with r0 pointing at its arguments. Each argument is a string ending in
0, one after the other, and an empty string (a lone 0) comes after the last. `hi.s` shows how to walk along them.

**Ending.** When `main` returns with `rts`, the program ends with exit code 0, which means success. To end with
another code and a message, put them in A and r0, and `jmp EXITS`. rc's `$status` shows the message (section 10.9).

## 31.14 Reading a file

`show.s` is a little `cat`, which prints the file it's given. It opens the file, then reads 256 bytes at a time and
writes them to fd 1. It stops when a read gives 0 bytes, which means the end. If any call fails, it prints the
error's message and ends with code 1.

<!-- listing samples/show.s -->

```text
; show file - a file's text, on the screen
.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "show", main

.zeropage
fd:         .res 1              ; The file, open

.bss
buf:        .res 256            ; A piece of it
msg:        .res 32             ; An error's text

.code
main:       lda (r0)            ; The file's name: r0's first argument
            bne @open
            PRINT "usage: show file"
            lda #LF
            jsr PUTC
            rts
@open:      lda #O_READ         ; Open it, to read
            jsr OPEN
            bcs @fail           ; (C = 1: it failed, .A the error)
            sta fd
@read:      LDR r0, buf         ; 256 bytes of it at most
            LDR r1, 256
            lda fd
            jsr READ
            bcs @fail
            sta r1              ; The count read: .A (low), .X (high)
            stx r1 + 1
            ora r1 + 1
            beq @done           ; (0: the file's end)
            LDR r0, buf         ; Those bytes, to fd 1: the screen
            lda #1
            jsr WRITE
            bcs @fail
            bra @read
@done:      lda fd
            jsr CLOSE
            rts
@fail:      pha                 ; The error's text (LDR changes .A: kept)
            LDR r0, msg
            pla
            jsr ERRSTR
            PRINT "show: "
            PRINT msg
            lda #LF
            jsr PUTC
            lda #1              ; The end, with code 1
            stz r0
            stz r0 + 1
            jmp EXITS
```

<!-- session
cd /ram
!file samples/show.s
-->

```session
/ram> as show.s
/ram> echo Roses are red >poem
/ram> echo Violets are blue >>poem
/ram> ./show poem
Roses are red
Violets are blue
/ram> ./show nothing
show: not found
/ram> ./show
usage: show file
```

Look at the start of `@fail`. `LDR` uses A, so the error code in A would be lost. `pha` keeps the code on the stack,
and `pla` brings it back for `ERRSTR`. Mistakes like this are easy to make, and the debugger (Chapter 33) is how you
find them.

## 31.15 More memory: RAM banks

A program's 30K isn't much. But each task also has its own **RAM banks** of 8K each. There are 16 for each RAM module
on the memory cards, so 48 on the book's Hydra, which has one card. A program asks HydraOS for banks with
`BANKS_ALLOC`. To put a bank at $8000-$9FFF, it writes the bank's number to address $00. `BANKS_FREE` gives banks
back, though HydraOS takes them back anyway when the program ends.

<!-- listing samples/bank.s -->

```text
; bank - a RAM bank of its own
.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

            HYX2_PROGRAM "bank", main

.zeropage
mine:       .res 1              ; The bank it's given

.code
main:       lda #1              ; One bank, please
            jsr BANKS_ALLOC
            bcs @none           ; (C = 1: none free)
            sta mine
            sta $00             ; It's at $8000-$9FFF now
            ldx #0              ; The message copied into it ...
:           lda message,x
            sta $8000,x
            beq :+              ;   (its 0 too)
            inx
            bra :-
:           LDR r0, $8000       ;   and printed from there
            jsr PUTS
            lda mine            ; The bank given back
            ldx #1
            jsr BANKS_FREE
            rts
@none:      PRINT "no bank free"
            rts

.rodata
message:    .byte "Hello from a RAM bank!", LF, 0
```

<!-- session
cd /ram
!file samples/bank.s
-->

```session
/ram> as bank.s
/ram> ./bank
Hello from a RAM bank!
```

Only one bank is at $8000 at a time. To use another, write its number to $00. The `BANKS` call says how many banks
the task has. For more memory in the program's own 32K, `BREAK` moves the program's **break**, the end of its memory
after its BSS, further up.

## 31.16 The SDK's libraries

The SDK has libraries that save you writing everything yourself. Each one has a sample on the SD card.

**The tools' library.** `toollib.s` does what every command needs. It handles the command's options (`-x`) and its
files, or the standard input when there are none. It writes the output 256 bytes at a time, which is much quicker
than `PUTC`. And it gives error messages in the same form as the Hydra's own tools. The `upper` sample
(`/sd/0/sample/as/upper.s`) is a whole tool in a few lines, which prints its files in capitals.

| Routine | What it does |
|---|---|
| `tl_start` | Reads the options (the letters in `tl_flagset`) into `tl_flags`. `tl_arg` then points at the first argument after them |
| `tl_next` | Moves on to the next argument. A = its first byte, or 0 if there's none |
| `tl_eachin` | For each file named, or the standard input, calls the routine at `tl_ivec`, which reads it with `tl_getc` |
| `tl_getc` | Puts the next byte of the file in A. C = 1 at its end |
| `tl_putc`, `tl_puts`, `tl_nl`, `tl_space` | Output a character, the string at r0, a new line, or a space |
| `tl_dec` | Prints the 4-byte number in `tl_num` in decimal |
| `tl_err`, `tl_warn` | Give an error about a name, or a message, as "*tool*: ..." on fd 2, and set the exit code to 1 |
| `tl_end` | Writes the output, and ends with the exit code |
| `tl_badusage` | Says "usage: ..." (`tl_usage`), and ends |

A tool defines `tl_name`, `tl_flagset` and `tl_usage`. It includes `toollib.inc` at its top and `toollib.s` at its
end.

**The numbers libraries.** `numbers.inc` and `numlib.s` give assembly programs Chapter 20's numbers. They're integers
of hundreds of digits, fractions, decimals and complex numbers, read and written in any base. The `nsum` sample adds up
the numbers it's given, and gives the square root too:

```session
0:/> /sd/0/sample/nsum 1/3 0.5 2
17/6
sqrt 1.68325082306
```

**Notes.** A **note** is a message to a task from HydraOS or from another task. For example,
<kbd>CTRL</kbd>-<kbd>C</kbd> sends the `interrupt` note to the programs in its window. Most notes end a program, but a program can catch them
with a **note handler**, which it sets with the `NOTIFY` call. The `tick` sample prints a dot a second until you
press <kbd>CTRL</kbd>-<kbd>C</kbd>. Then, instead of just stopping, it says how many seconds it ran.

**Waiting for several things.** The `FD_WAIT` call waits for the first of several files to have something to read, or
for a time to pass. `READ_NOW` then reads what's there, and never waits. The `either` sample waits for a key and a
second at once. It shows each key you press, and prints a dot for each second without one. <kbd>Q</kbd> ends it.

**Programs in C.** The SDK has a C side too. With the cc65 compiler on your PC (section 2.7), `hydra-os/sdk/c` builds C
programs for the Hydra. The samples in `/sd/0/sample/c`, such as `chorus`, `race` and `jukebox`, were made that way.
Its `README.md` says how. The samples, and the tools in `/rom/bin` that are written in C, share one **C library**,
which is in the paged ROM. It's a set of ready-made functions, like the one that prints. That keeps the programs small.
But it means that a sample needs the ROMs it was made with, or newer ones. With older ROMs, it prints
`needs a newer ROM's C library` and stops, so use an SD card and ROMs from the same release.

C programs have events too, like the languages' (sections 22.10, 24.9 and 26.9). They're in `event.h`. A program says
which function has the keys, a file or a timer, and `ev_run` calls each one as its event comes. The `stamp` sample puts
the time before each line of a pipe. Here it's run from rc:

<!-- session
rc
-->

```session
% {echo one; sleep 1; echo two} | /sd/0/sample/c/stamp
   0.0  one
   1.1  two
2 lines in 1.1 seconds
```

## 31.17 as's options and the labels file

**The program's name.** `as stars.s` makes `stars`. `as stars.s /bin/stars` puts it straight in `/bin`, so the
shell finds it as plain `stars`, from any directory. In fact it goes in `/ram/bin`, where new files in `/bin` go
(section 11.7). If a source's name doesn't end with `.s`, you have to give the output's name.

**Pipes.** A `-` in place of the source makes `as` read it from standard input, so `as` can take the end of a pipe.
For example, `dis stars | as - stars2` makes `stars2` from the disassembly of `stars` (Chapter 32), with no source
file in between. When the source is `-`, the program goes to standard output unless you name it. A `-` in place of
*out* sends it there anyway: `as stars.s - > stars`. `-l` needs a named output, because the labels file takes its
name from it.

**-l: the labels file.** `as -l stars.s` also writes `stars.lbl`, which lists the address of every label:

<!-- session
cd /ram
!file samples/stars.s
-->

```session
/ram> as -l stars.s
/ram> cat stars.lbl
al 000023 .count
al 000830 .main
al 000022 .row
al 000842 .line
```

Each line is `al`, then the address in hex, then the label's name after a dot. It's the form the ld65 linker writes
with its `-Ln` option, so the same tools read both. The debugger and the disassembler read the labels file to show
names instead of addresses. Cheap local labels aren't in it.

**-b: bytes alone.** `as -b` writes only the machine code, with no header, as a **raw** file. Its code starts at the
address given by `.org`, or at $0800 if there's no `.org`. The `.org` must come before anything else that makes
bytes. You can't run a raw file by name, because it isn't a program. It's machine code for something else to load,
such as a ROM, or a routine that another program reads in.

<!-- listing samples/raw.s -->

```text
; A routine on its own, at $1000: no header (as -b)
.org $1000
double:     asl a               ; .A times 2 ...
            bcc :+
            inx                 ;   (its carry into .X)
:           rts
```

<!-- session
cd /ram
!file samples/raw.s
-->

```session
/ram> as -b raw.s
/ram> xd raw
0000000  0a 90 01 e8 60                                   ....`
```

The five bytes are `asl a` ($0A), `bcc` ($90) and its distance (1, to skip one byte), `inx` ($E8) and `rts` ($60).

## 31.18 When as finds a mistake

`as` gives each mistake as *file*`:`*line*`:` *what*, and makes no program:

<!-- listing samples/bad.s -->

```text
; bad - a program with mistakes in it, to see what as says
.include "hydra.inc"
.include "hyx2.inc"

            HYX2_PROGRAM "bad", main

.code
main:       lda #300            ; A byte is 0 to 255
            ldx #10
@loop:      jsr PUTCH           ; (PUTC, spelt wrong)
            dex
            bne @loop
            rts
```

<!-- session
cd /ram
!file samples/bad.s
-->

```session
/ram> as bad.s
as: bad.s:10: undefined: PUTCH
```

`PUTCH` should be `PUTC`. Fix it and assemble again, and `as` finds the next mistake:

<!-- session
cd /ram
!file samples/bad4.s bad.s
-->

```session
/ram> as bad.s
as: bad.s:8: not a byte
```

Line 8 is `lda #300`, and a byte only goes up to 255. `as` reads a source three times (section 31.19), and it stops
after the first reading that finds a mistake. So one mistake can hide another until it's fixed. These are the
messages you'll see most:

| Message | What's wrong |
|---|---|
| `undefined: NAME` | A name isn't defined anywhere. It's often a spelling mistake, or a missing `.include` |
| `not an instruction, directive or macro: NAME` | A misspelt instruction, or a line that doesn't start where you think |
| `not a byte` | A number that should be a byte (from -128 to 255) isn't |
| `an addressing mode the instruction doesn't have` | Like `stz ($22),y`. The 65C02 has no such instruction (Appendix D) |
| `a bad operand` | What follows the instruction isn't an address, a number or a mode it knows |
| `a branch too far` | A branch to more than 128 bytes away. Use `jmp`, or a branch over a `jmp` |
| `defined twice` | Two labels have the same name |
| `not found: FILE` | An `.include`, or the source, isn't there |
| `a string with no closing quote` | A `"` is missing |
| `more on the line than it takes` | There's something extra at the end of a line |
| `an .if with no .endif`, `a .macro with no .endmacro` | A block isn't closed |
| `data in BSS or the zero page` | Only `.res` can go in those segments |
| `too big: past $8000` | The program, with its BSS, is bigger than 30K |
| `the zero page's $5E bytes overrun` | There are more zero page variables than fit in $22 to $7F |
| `a segment's size changed between passes` | A size depends on a name defined later (section 31.19) |
| `an assertion failed` | An `.assert` with no message of its own failed. `HYX2_PROGRAM`'s has one: `A module's name is 11 characters at most` |

## 31.19 How as works

`as` reads the source three times. Each reading is called a **pass**:

1. The first pass finds how big each segment is. It can't know yet where every label will be.
2. The second finds the value of every label and constant.
3. The third makes the bytes.

Why three? Because a program can use a name before it's defined, such as `bne @star` where `@star` comes later, or
`jsr line` before `line`. The first pass can't know where `line` is, so it leaves room for it. The second fills in
the places, and the third has everything.

There's one catch. An instruction with a zero page address is a byte shorter than one with an absolute address. So
`as` must make the same choice between them in every pass. It uses the zero page form only for an address that it
already knows, from earlier in the source, is under $100. So define zero page variables at the top of the program,
before the code that uses them, as the samples do. A zero page variable defined later is reached with the longer
form, which works but is slower.

`as` keeps its symbols, its macros, the files it reads and the program it makes in RAM banks, so a big source fits.
It has some limits:

* lines of 255 characters, and names of 32
* files and macros 16 inside each other, and `.if`s 16 deep
* 9 parameters to a macro
* 30 errors, after which it stops.

`as` itself is a small program. The real assembler is the **asm library**, a module in the ROM. HyBASIC uses the same
library for its `ASM` blocks (section 31.20). The disassembler and the debugger use its other half to show
instructions. So all of them write instructions in exactly the same way.

## 31.20 Assembly language in HyBASIC

A HyBASIC program can have assembly language inside it. Put the lines between `ASM` and `END ASM`, each alone on its
line. HyBASIC gives them to the assembler when the program runs. Then `CALL ASM label` calls the code at one of their
labels:

```session
> 10 REM Stars, from an ASM block
> 20 ASM
> 30 .include "hydra.inc"
> 40 stars:  lda #'*'          ; X stars, then a new line
> 50         phx
> 60         jsr PUTC
> 70         plx
> 80         dex
> 90         bne stars
> 100        lda #10
> 110        jsr PUTC
> 120        rts
> 130 twice:  lda n + 1         ; N's low byte, times 2
> 140         asl a
> 150         rts
> 160 END ASM
> 170 FOR N = 1 TO 5
> 180   CALL ASM stars, 0, N
> 190 NEXT
> 200 N = 21
> 210 CALL ASM twice
> 220 RREG A, X, Y, P
> 230 PRINT "twice"; N; "is"; A
> RUN
*
**
***
****
*****
twice 21 is 42
```

* `CALL ASM label, a, x, y` sets A, X and Y before calling. All three are optional. Here X is the number of stars.
* `RREG a, x, y, p` copies the registers into four variables, as they were when the code returned.
* An `ASM` block can use the program's **variables**. The name of each number variable is the address of its value,
  and you can write it in capitals or small letters. This works for the main program's variables, but not for a
  `SUB`'s own. Each integer
  `CONST`'s name is its value. A whole number's value is 5 bytes: a 0, then the number in 4 bytes, low byte first. So
  `n + 1` is the low byte of `N`.
* `.include "hydra.inc"` gives the names of the system calls, as in a program.
* All of a program's `ASM` blocks are assembled together into 8K of their own, a RAM bank at $8000. A mistake in one
  is reported as a HyBASIC error, at its line.

`SYS address [, a [, x [, y]]]` calls machine code anywhere in memory, as `CALL ASM` does.

## 31.21 Machine code from HyForth

HyForth's `sys` ( *addr a x y* -- *a x y p* ) calls machine code at *addr* with A, X and Y set. It gives back the
registers and the flags after the code has run. `lib hydra` has it. The machine code can be anywhere. Here it's
made with `c,` right in the dictionary, a byte at a time, and `disasm` (Chapter 32) shows it:

```session
0:/> lib hydra
0:/> hex
0:/> create hi  a9 c, 48 c, 20 c, 50 c, f9 c,
0:/> a9 c, 69 c, 20 c, 50 c, f9 c, 60 c,
0:/> decimal
0:/> hi 0 0 0 sys . . . .
Hi48 0 0 105
0:/> lib disasm
0:/> hi 5 disasm
 4E94  A9 48     lda #$48
 4E96  20 50 F9  jsr $F950
 4E99  A9 69     lda #$69
 4E9B  20 50 F9  jsr $F950
 4E9E  60        rts
```

The bytes are `lda #'H'`, `jsr PUTC`, `lda #'i'`, `jsr PUTC` and `rts`. After the code ran, `.` printed the flags
(48), then Y, X and A. A was 105, the code of `i`, the last character the code loaded.

You can read a file made with `as -b` into memory with HyForth's file words, and call it the same way. Here is the
routine `raw.s` from section 31.17, which doubles A and carries into X, given 200:

<!-- session
cd /ram
!file samples/raw.s
as -b raw.s
-->

```session
/ram> lib hydra
/ram> create code 16 allot
/ram> s" /ram/raw" r/o open-file throw value fd
/ram> code 16 fd read-file throw .
5
/ram> fd close-file throw
/ram> code 200 0 0 sys . . . .
49 0 1 144
```

Twice 200 is 400, which is $190. So A is $90 (144), and X is 1. The flags, 49, have C set, from the carry out of the
top. The routine uses only a relative branch, so it works wherever it's loaded. Code with `jmp`s or `jsr`s to its own
labels has to be assembled, with `.org`, for the address it will run at.

### Let HyForth do it

First, see whether you need any assembly language. `lib native` has no words of its own, but the words you define after it are compiled as
machine code wherever they fetch, store, add, compare or move bytes and cells. `fill-up` here puts a number in each of 256 bytes, 200 times
over, and `timed` says how many milliseconds it took (`sys-ticks` counts in steps of 5):

```session
0:/> lib hydra
0:/> create buf 256 allot
0:/> : timed ( xt -- ) sys-ticks >r execute sys-ticks r> - 5 * . ;
0:/> : fill-up 200 0 do 256 0 do i buf i + c! loop loop ;
0:/> ' fill-up timed
1010
0:/> lib native
0:/> : fill-up 200 0 do 256 0 do i buf i + c! loop loop ;
0:/> ' fill-up timed
440
```

The second `fill-up` is the same Forth, compiled another way. Load `lib native` at the start of a program, because words defined before it
stay as they were.

### Forth words in assembly language

When that isn't fast enough, `lib asm` lets you write a word itself in assembly language, between
`code` and `end-code`. The lines are the same as in a file for `as`:

```session
0:/> lib asm
0:/> code double ( n -- n*2 )
        asl $22,x
        rol $42,x
        end-code
0:/> 21 double .
42
```

HyForth keeps its stack in page zero, and X says where the top is. The low byte of the top number is at `$22,x`, and its high byte at
`$42,x`. The number under it is at `$23,x` and `$43,x`. `dex` makes room for one more, and `inx` drops the top one. Your code can
change A and Y as it likes, but X must be right at the end. You don't need an `rts`, because `end-code` adds one.

Put a Forth word's name in curly brackets to use it. `{count}` is the address of a variable, a constant is its number, and
`jsr {dup}` calls a word:

<!-- session
lib asm
-->

```session
0:/> variable count
0:/> code tick ( -- )
        inc {count}
        end-code
0:/> 0 count !  tick tick tick  count @ .
3
```

The *Technical Reference* has the rest, under `code`.

hylang has no way to call machine code. But `(peek addr)` and `(poke addr byte)` reach memory, and `(sys name ...)`
makes any system call (Chapter 24).
