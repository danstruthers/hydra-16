# Chapter 32. The Disassembler

A **disassembler** does an assembler's job backwards. It reads machine code and writes it out as assembly language.
It's how you look inside a program you don't have the source of, or check what the assembler really made. It's also
a way to find out how the Hydra's own tools work.

The Hydra has three disassemblers: the `dis` command, HyForth's `disasm`, and the debugger's `d` command. All three
use the same part of the asm library, so they all write instructions exactly as `as` reads them.

> **IN THIS CHAPTER:** You'll take programs apart with `dis`, tell code from data, put a program back together, and
> read the Hydra's own tools. **You need:** Chapters 30 and 31.

```text
dis [-cnw] [-l labels] [-o addr] file
```

| Option | What it does |
|---|---|
| `-l` *labels* | Use the names in a labels file, as `as -l` writes them (section 31.17) |
| `-n` | Use no names for the system calls and r0 to r15, just their addresses |
| `-w` | Wide: write the instructions in the SDK's columns, the way its sources are written |
| `-c` | Take every byte as code, and none as data |
| `-o` *addr* | The file is raw bytes, as `as -b` writes them, to be loaded at *addr* (in hex) |

## 32.1 Taking a program apart

Here is Chapter 31's `stars`, taken apart:

<!-- session
cd /ram
!file samples/stars.s
as -l stars.s
-->

```session indented
/ram> dis stars
; stars, as dis read it: as assembles this to its bytes again
.include "hydra.inc"

.include "hyx2.inc"

        HYX2_PROGRAM "stars", main
.code
main:
        lda #$01
        sta $22
L0834:
        lda $22
        jsr L0842
        inc $22
        lda $22
        cmp #$06
        bne L0834
        rts
L0842:
        sta $23
L0844:
        lda #$2A
        jsr PUTC
        dec $23
        bne L0844
        lda #$0A
        jsr PUTC
        rts
```

Compare it with `stars.s` (section 31.1). The instructions are all there, but a lot has gone, because it was never in
the program. The comments have gone. So has the constant `ROWS`, and all that's left of `ROWS + 1` is `#$06`. The
variables have lost their names, and are just their addresses, $22 and $23. The labels have lost theirs too.

`dis` makes up a name for each place an instruction jumps or branches to. The name is `L` and the address, so
`L0842` is the routine at $0842, which was `line`. `dis` knows the names of the system calls, such as `PUTC`, and it
knows `main`, where the program starts. Numbers are in hex, and characters appear as their codes. For example,
`#$2A` is `'*'`.

## 32.2 Names from a labels file

Give `dis` the labels file that `as -l` wrote, and it has the names back:

<!-- session
cd /ram
!file samples/stars.s
as -l stars.s
-->

```session indented
/ram> dis -l stars.lbl stars
; stars, as dis read it: as assembles this to its bytes again
.include "hydra.inc"
row             = $22
count           = $23

.include "hyx2.inc"

        HYX2_PROGRAM "stars", main
.code
main:
        lda #$01
        sta row
L0834:
        lda row
        jsr line
        inc row
        lda row
        cmp #$06
        bne L0834
        rts
line:
        sta count
L0844:
        lda #$2A
        jsr PUTC
        dec count
        bne L0844
        lda #$0A
        jsr PUTC
        rts
```

Names for places outside the program, like the ones on the zero page, become constants at the top (`row = $22`).
The two cheap local labels, `@row` and `@star`, weren't in the labels file, so they're still `L0834` and `L0844`.

## 32.3 And back again

The first line says it: `as` assembles what `dis` writes back into the same bytes. So you can take a program apart,
change it, and put it back together, even without its source:

<!-- session
cd /ram
!file samples/stars.s
as -l stars.s
-->

```session indented
/ram> dis stars >stars2.s
/ram> as stars2.s stars2
/ram> cmp stars stars2 && echo the same
the same
```

`cmp` compares two files, and says nothing if they're the same. Edit `stars2.s`, changing `#$2A` to `#$2B`, say.
Assemble it again, and `stars2` prints a triangle of plus signs.

When you don't need the source file in between, a pipe does it all in one line: `dis stars | as - stars2`. The `-`
tells `as` to read its source from standard input (section 31.17).

## 32.4 Code and data

A program file has data in it as well as code, such as strings, tables and numbers. A byte doesn't say which it is,
so `dis` has to work it out.

It starts where the program starts, at `main`, and follows the code. Each instruction leads to the next one, and a
branch, jump or `jsr` leads to another place too. `dis` stops following when it reaches an instruction that doesn't
go on to the next: `rts`, `rti`, `jmp`, `bra`, `brk` or `stp`. Every byte it reached is code. The rest is data,
which it writes as `.byte` lines, with any text in quotes.

Look at `hi` from Chapter 31. Its `PRINT "Hello, "` keeps the text in the code, with a jump over it, and `dis` sees
that:

<!-- session
cd /ram
-->

```session indented
/ram> cp /sd/0/sample/hi .
/ram> dis hi | head -32
; hi, as dis read it: as assembles this to its bytes again
.include "hydra.inc"

.include "hyx2.inc"

        HYX2_PROGRAM "hi", main
.code
main:
        lda r0
        sta $22
        lda r0+1
        sta $23
        lda ($22)
        bne L0844
        lda #$34
        sta $22
        lda #$09
        sta $23
L0844:
        lda #$52
        sta r0
        lda #$08
        sta r0+1
        jsr PUTS
        jmp L085A
        .byte "Hello, ", $00
L085A:
        lda $22
        sta r0
        lda $23
        sta r0+1
        jsr PUTS
```

`lda #$52`, `sta r0`, `lda #$08` and `sta r0+1` are how `PRINT` puts $0852 in r0 for `PUTS`. That's the address of
the text just after the `jmp`. The end of the program has its strings, and its BSS:

<!-- session
cd /ram
cp /sd/0/sample/hi .
-->

```session indented
/ram> dis hi | tail -12
        lda #$43
        sta r0
        lda #$09
        sta r0+1
        jsr PUTS
        rts
        .byte $79, $6F, $75, $00, $00, $21, $0A, $00, "window", $00, $2E
        .byte $0A, $00
.bss
        .res 128
B09C6:
        .res 8
```

`dis` writes text in quotes only when there are at least four printable characters in a row. So `$79, $6F, $75`,
which is `you`, stays as numbers. The BSS isn't in the file, so `dis` writes its size. It puts a `B` label where the
code uses it.

Following the code can miss some of it. Code that's reached only through a table of addresses, or through a
`jmp (addr)`, looks like data. `-c` takes every byte as code, from the start to the end, and that shows it. But it
also shows the data as nonsense instructions, so use it with care.

## 32.5 The other options

`-w` writes the SDK's columns, which are easier to read:

<!-- session
cd /ram
!file samples/stars.s
as -l stars.s
-->

```session indented
/ram> dis -w -l stars.lbl stars | tail -10
line:
            sta         count
L0844:
            lda         #$2A
            jsr         PUTC
            dec         count
            bne         L0844
            lda         #$0A
            jsr         PUTC
            rts
```

`-n` leaves out the names of the system calls and the call registers. So `jsr PUTC` is `jsr $F950`, and `lda r0` is
`lda $02`.

`-o` reads a raw file, as `as -b` makes them. A raw file doesn't say where it's loaded, so `-o` tells `dis`:

<!-- session
cd /ram
!file samples/raw.s
as -b raw.s
-->

```session indented
/ram> dis -o 1000 raw
; raw, as dis read it: as assembles this to its bytes again
.include "hydra.inc"

.org $1000
.code
        asl a
        bcc L1004
        inx
L1004:
        rts
```

## 32.6 Inside the Hydra's tools

The Hydra's own tools are programs too, on the ROM disk in `/rom/bin`, and `dis` can take any of them apart. Most of
them are **bank programs**, which run from a RAM bank at $8000. That's how a shell can run them inside its own task
(section 9.5). So `dis` shows them as they are at $8000. This is only to read, because `as` can't make a bank program
from the source again. Here is the start of `echo`:

<!-- session
-->

```session indented
0:/> dis /rom/bin/echo | head -40
; /rom/bin/echo, a bank program, as dis read it: its text as linked, at $8000
.include "hydra.inc"

.include "hyx2.inc"

        HYX2_PROGRAM "echo", main
.code
main:
        lda r0
        sta $22
        lda r0+1
        sta $23
        lda #$01
        sta B8271
        sta B8272
        ldx #$00
        lda ($22)
        cmp #$2D
        bne L805B
        ldy #$01
        lda ($22),y
        cmp #$6E
        bne L805B
        iny
        lda ($22),y
        bne L805B
        stz B8271
        jsr L808D
L805B:
        lda ($22)
        beq L807D
        lda B8272
        bne L8069
        lda #$20
        jsr L80A0
L8069:
        stz B8272
        ldy #$00
L806E:
        lda ($22),y
```

You can read it like a puzzle. First, `echo` keeps the address of its arguments (r0) on the zero page at $22. Then it
checks for `-n`. Is the first argument's first character $2D (`-`), its second $6E (`n`), and then does it end? If so,
it clears the variable at $8271 (`B8271`), which says whether to print a new line at the end. Then it moves on to the
next argument (`L808D`). At `L805B`, it prints each argument, with a space ($20) before each one except the first.
`L80A0` is the routine that puts a character into its output.

## 32.7 Disassembling in HyForth

HyForth's `lib disasm` has `disasm` ( *addr u* -- ), which disassembles *u* instructions from *addr*, in any memory
the task can see. While `lib disasm` is loaded, `see` shows a **code word** as its instructions. A code word is a
word written in machine code, as HyForth's own words are:

<!-- session
-->

```session indented
0:/> lib disasm
0:/> see dup
code dup
 A2A7  CA        dex
 A2A8  B5 23     lda $23,x
 A2AA  95 22     sta $22,x
 A2AC  B5 43     lda $43,x
 A2AE  95 42     sta $42,x
 A2B0  60        rts
end-code
0:/> see tuck
code tuck
 1498  20 C3 A2  jsr $A2C3  \ swap
 149B  4C DC A2  jmp $A2DC  \ over
end-code
```

This shows how HyForth keeps its stack. It's on the zero page, with the low bytes of its cells from $22 and their
high bytes from $42, and X points at the top. `dup` takes 1 from X, to make room, and copies the top cell's two bytes
into the new top.

`tuck` ( *a b* -- *b a b* ) is just `swap over`. It's a `jsr` to `swap`, then a `jmp` to `over`, which is quicker than another `jsr` and an
`rts`. A `jsr` or `jmp` to a word has the word's name after it.

`disasm` can reach anywhere. Here is the start of HydraOS's jump table, at $F800, and then `PUTC` and `PUTS`, at
$F950:

<!-- session
lib disasm
-->

```session indented
0:/> hex f800 4 disasm decimal
 F800  4C C0 E1  jmp $E1C0
 F803  4C C6 E1  jmp $E1C6
 F806  4C 1D FC  jmp $FC1D
 F809  4C 53 E8  jmp $E853
0:/> hex f950 2 disasm decimal
 F950  4C E4 E1  jmp $E1E4
 F953  4C EA E1  jmp $E1EA
```

The address of each system call holds a `jmp` to the code that does the work, in the kernel's ROM. Programs call the
jump table, not the code. So a new HydraOS can move its code about, and every program still works.

## 32.8 In the debugger

The debugger's `d` command disassembles a running program's memory, with names from its labels file and from
`hydra.inc`. Chapter 33 shows you how to use it.
