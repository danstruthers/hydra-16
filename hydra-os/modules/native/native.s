; ****************************************************************************
; native [-c] [-o saved] file ... - hylang's native functions (docs/design/plans/NATIVE.md) in those files, compiled to
; the processor's own code, and kept in saved (rules.nat, if the first file is rules.hl), which (native-load) loads.
; -c: code that looks at every index, byte and number.
;   hylang's library (romfs/lib/hylang/native.hl) runs it with -p: what it makes goes to stdout for hylang to take, text to
; evaluate and the banks' bytes (stream.inc); the saved file first, if it was made from the files as they are now, by this
; compiler.  -i: the text is on stdin, after what's known of the functions before it (the state), and nothing is saved: the
; prompt's.  -n: only which functions give nothing (the same source is to be ordinary hylang).
;   It's the reference's twin: tests/ref/native.js and nativegen.js have its parts by the same names, make the same bytes,
; and refuse the same in the same words (tests/suites/native.js).
;     native.s   the start and the end; what both its banks use, in RAM
;     read.inc   the files' text made tokens (bank 1)
;     unit.inc   the forms of a file: buffers, functions, in what order they're compiled (bank 1)
;     tree.inc   a function's tokens made a tree (bank 1)
;     msg.inc    what it says (bank 1, but for the words)
;     stream.inc what hylang is given, the state, the saved file (bank 1)
;     rt.inc     the routines its code uses, to be copied (bank 1)
;     kind.inc   what each part of a tree is: a number from this to that, T or NIL, nothing (bank 2)
;     emit.inc   the code's bytes, and what the registers hold as it goes; its branches (bank 2)
;     expr.inc   code for numbers (bank 2)
;     stmt.inc   ... for tests, calls, and what's done for what it does (bank 2)
;   Its memory: a function's tree, the names and the tables in main RAM.  In RAM banks: the tokens; its work, which is at
; $8000 but for a moment (the function's code and its branches, the registers at each); the functions, and who calls whom;
; each bank of code as it will be.
;   A tree is walked by routines that call themselves, far deeper than the processor's stack goes, so each keeps what it
; needs (l, and the way back) on a stack of its own: enter, leave.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
.include "native.inc"

            HYX2_PROGRAM "native", main, 2

O_CHECK         = $01           ; opts: -c ...
O_PIPE          = $02           ;   -p ...
O_INC           = $04           ;   -i ...
O_PLAIN         = $08           ;   -n ...
O_OUT           = $10           ;   -o

.zeropage
ssp:        .res        2                                   ; The stack of enter's: its end
l:                                                          ; What a routine keeps over the ones it calls: its own ...
l_e:        .res        2                                   ;   the node it's given ...
l_x:        .res        2                                   ;   its parts, the first three ...
l_y:        .res        2
l_z:        .res        2
l_n:        .res        1                                   ;   the words in use as it began ...
l_1:        .res        1                                   ;   two labels ...
l_2:        .res        1
l_t:        .res        2                                   ;   two words of the code's ...
l_u:        .res        2
l_k:        .res        1                                   ;   and two bytes
l_h:        .res        1
l_b:        .res        1                                   ;   A place in a buffer (place): the buffer ...
l_at:       .res        2                                   ;     its address known now ...
l_px:       .res        2                                   ;     and a node, the rest of it, or 0 ...
l_far:      .res        1                                   ;     whether it's in another bank ...
l_md:       .res        1                                   ;     and how it's got at (PM_*)
l_mk:       .res        2                                   ;   and the nodes in use as it began
L_SIZE          = * - l
p1:         .res        2                                   ; Pointers, for a moment
p2:         .res        2
np:         .res        2                                   ; A node, for a moment
tp:         .res        2                                   ; The next token ...
tb:         .res        1                                   ;   and its bank
tk:         .res        1                                   ; The last one: its kind (TK_*) ...
tv:         .res        2                                   ;   its value ...
tl:         .res        2                                   ;   and line
mline:      .res        2                                   ; The line something is said of
slo:        .res        3                                   ; A node's operands (opnd): its low byte's ...
shi:        .res        3                                   ;   and its high one's
qlo:        .res        3                                   ; cmp16's two
qhi:        .res        3
rlo:        .res        3
rhi:        .res        3
op:         .res        2                                   ; Where text is being put (msg.inc's putc)
ov:         .res        2                                   ; An instruction's address
cp:         .res        2                                   ; The code's end, in the work bank
lp:         .res        2                                   ; The end of the bank something's put in
t0:         .res        1                                   ; Scratch
t1:         .res        1
t2:         .res        1
t3:         .res        1
t4:         .res        1
t5:         .res        1

.bss
opts:       .res        1
outname:    .res        2                                   ; -o's
names:      .res        2                                   ; The files' names, one after another
nfiles:     .res        1
wbank:      .res        1                                   ; The RAM banks: the work's ...
fbank:      .res        1                                   ;   the functions', and who calls whom in the next ...
mbank:      .res        1                                   ;   the ways into other banks, and the pieces ...
images:     .res        NBANKS                              ;   each bank of code ...
tbanks:     .res        48                                  ;   and the tokens'
ntb:        .res        1                                   ; (How many of those)
bends:      .res        2 * NBANKS                          ; Each bank's end
rtab:       .res        2 * 11 * NBANKS                     ;   and its routines' places (rt.inc), or 0
nbanks:     .res        1
cur:        .res        1                                   ; The bank things are put in
noted:      .res        1                                   ; 1 more than the one the last function noted is for
frame:      .res        2                                   ; The next variable's place
nfns:       .res        1
nbufs:      .res        1
nconsts:    .res        1
nfar:       .res        2
npieces:    .res        2
gone:       .res        1                                   ; <> 0: it goes on from a state
exports:    .res        1                                   ; <> 0: there's a native-export
old:        .res        2                                   ; A name that others still call the old one of (its symbol), or 0
file:       .res        1                                   ; The file being read, or whose function it is
cfn:        .res        1                                   ; The function being compiled ...
cf:         .res        F_SIZE                              ;   and it ...
cg:         .res        F_SIZE                              ; Another function (fget)
konst:      .res        1                                   ; <> 0: a number for the unit, in no function; its words
free:       .res        2                                   ; The next node
deep:       .res        1                                   ; The forms it's in
nvars:      .res        1
nblocks:    .res        1                                   ; The loops so far ...
blocks:     .res        MAXDEEP + 2                         ;   the ones it's in ...
inblocks:   .res        1                                   ;   and how many
vars:       .res        V_SIZE * MAXVAR
consts:     .res        2 * MAXCONST                        ; The numbers' symbols
bufs:       .res        B_SIZE * MAXBUF
lbank:      .res        1                                   ; lay's bank
csp:        .res        1                                   ; The stacks as a function's compiling began ...
cframe:     .res        2                                   ;   and frame
mfn:        .res        1                                   ; no's: with the function's name?
mn:         .res        2                                   ; What a message names: a symbol ...
mm:         .res        2                                   ;   another ...
md:         .res        3                                   ;   a number ...
me:         .res        2                                   ;   and another
mlen:       .res        2
STACK           = 5120                                      ; The stack of enter's
hashes:     .res        2 * 128                             ; The names by their hashes
namend:     .res        2                                   ; The names' end
softend:    .res        0
stack:      .res        STACK
nametab:    .res        NAMEROOM
nodes:      .res        N_SIZE * NODES                      ; The tree (and, once it's all compiled, the stream's buffers)

.segment "DATA"
; ---- What both banks use, in RAM
; A routine's caller's l kept, n bytes of it (the byte after the jsr), and the way back: it can call itself as deep as it likes.
; .A and .X are its l_e then.  It ends with jmp leave, and what .A, .X, .Y and C are then go back
enter:
            sta         e_a
            stx         e_x
            ply
            sty         p1
            ply
            sty         p1 + 1
            ldy         #1
            lda         (p1),y
            tax                                             ; n
            tay
            pla                                             ; The way back
            sta         e_r
            pla
            sta         e_r + 1
            lda         ssp + 1
            cmp         #>(stack + STACK - 64)
            bcs         e_deep
            dey
            bmi         @kept
:
            lda         l,y
            sta         (ssp),y
            dey
            bpl         :-
@kept:
            txa
            tay
            lda         e_r
            sta         (ssp),y
            iny
            lda         e_r + 1
            sta         (ssp),y
            iny
            txa
            sta         (ssp),y
            tya
            sec
            adc         ssp
            sta         ssp
            bcc         :+
            inc         ssp + 1
:
            clc                                             ; (Past the n)
            lda         p1
            adc         #2
            sta         p1
            bcc         :+
            inc         p1 + 1
:
            lda         e_a
            ldx         e_x
            cpy         #2                                  ; (n 0: l as it is)
            beq         :+
            sta         l_e
            stx         l_e + 1
:
            jmp         (p1)
e_deep:
            lda         #M_DEEP
            jmp         no_f
leave:
            sta         e_a
            php
            pla
            sta         e_p
            sty         e_y
            lda         ssp                                 ; The n ...
            bne         :+
            dec         ssp + 1
:
            dec         ssp
            lda         (ssp)
            tay
            clc                                             ;   and its start
            adc         #2
            eor         #$FF
            sec
            adc         ssp
            sta         ssp
            bcs         :+
            dec         ssp + 1
:
            iny
            lda         (ssp),y
            pha
            dey
            lda         (ssp),y
            pha
            dey
            bmi         @back
:
            lda         (ssp),y
            sta         l,y
            dey
            bpl         :-
@back:
            lda         e_p
            pha
            lda         e_a
            ldy         e_y
            plp
            rts
e_a:        .byte       0
e_x:        .byte       0
e_y:        .byte       0
e_p:        .byte       0
e_r:        .word       0

; A mistake (.A: M_*, at mline): said, and it ends.  no_f: of the function being compiled, its name too; no_0: not
no_f:
            sec
            .byte       $24                                 ; (bit: the clc skipped)
no_0:
            clc
            ldx         hyx2_bank1
            stx         $01
            jmp         mistake

; .A: a function.  OUT: cg, it
fget:
            jsr         f_at
            ldy         #F_SIZE - 1
:
            lda         (p1),y
            sta         cg,y
            dey
            bpl         :-
            bra         f_done
; cf put back where it's from (cfn)
fput:
            lda         cfn
            jsr         f_at
            ldy         #F_SIZE - 1
:
            lda         cf,y
            sta         (p1),y
            dey
            bpl         :-
f_done:
            lda         wbank
            sta         $00
            rts
; .A: a function.  OUT: p1 its record, its bank at $8000
f_at:
            stz         p1 + 1
            asl
            rol         p1 + 1
            asl
            rol         p1 + 1
            asl
            rol         p1 + 1
            asl
            rol         p1 + 1
            asl
            rol         p1 + 1
            sta         p1
            lda         p1 + 1
            ora         #$80
            sta         p1 + 1
            lda         fbank
            sta         $00
            rts

; .A: a buffer.  OUT: p1 it
buf_at:
            stz         p1 + 1
            asl
            rol         p1 + 1
            asl
            rol         p1 + 1
            asl
            rol         p1 + 1
            adc         #<bufs
            sta         p1
            lda         p1 + 1
            adc         #>bufs
            sta         p1 + 1
            rts

; A node of its own: .A its op, tv its number (and t0 its third byte); with no parts, at mline.  OUT: .A, .X and np, it.
; Modifies: .Y
node:
            pha
            LDAX        free
            STAX        np
            clc
            adc         #N_SIZE
            sta         free
            bcc         :+
            inc         free + 1
:
            lda         #<(nodes + N_SIZE * NODES)
            cmp         free
            lda         #>(nodes + N_SIZE * NODES)
            sbc         free + 1
            bcc         @many
            pla
            sta         (np)
            tax
            ldy         #N_KT
            lda         op_fx,x
            sta         (np),y
            ldy         #N_V
            lda         tv
            sta         (np),y
            iny
            lda         tv + 1
            sta         (np),y
            iny
            lda         t0
            sta         (np),y
            iny                                             ; N_DEEP
            lda         #1
            sta         (np),y
            lda         #0
:
            iny
            sta         (np),y
            cpy         #N_NEXT + 1
            bne         :-
            iny
            lda         mline
            sta         (np),y
            iny
            lda         mline + 1
            sta         (np),y
            LDAX        np
            rts
@many:
too_long:
            jsr         at_fn
            NO          M_LONG
op_fx:      .byte       0, FX_RV, 0, FX_RM, 0, 0, 0, FX_RM, FX_WM | FX_RM                  ; num var tmp get t nil nop peek call
            .byte       FX_WM | FX_RM, FX_WM | FX_RM, FX_WM | FX_RM                            ; fdread fdwrite fdseek
            .byte       0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0    ; (add to while)
            .byte       FX_WV, FX_WV, FX_WM, FX_WM, FX_WM, FX_WM | FX_RM                       ; dotimes set put poke fill copy
.assert     * - op_fx = OP_COUNT, error, "op_fx: one for each op"

; The node np's parts: a list from .A, .X (0: none).  What it does and how deep it is worked out from them
with_kids:
            STAX        p2
            ldy         #N_KID
            sta         (np),y
            iny
            txa
            sta         (np),y
@kid:
            lda         p2 + 1
            beq         @done
            ldy         #N_KT
            lda         (p2),y
            and         #FX_MASK
            ora         (np),y
            sta         (np),y
            ldy         #N_DEEP
            lda         (p2),y
            inc
            cmp         (np),y
            bcc         :+
            sta         (np),y
            cmp         #MAXTREE + 1
            bcs         @deep
:
            ldy         #N_NEXT
            lda         (p2),y
            tax
            iny
            lda         (p2),y
            sta         p2 + 1
            stx         p2
            bra         @kid
@done:
            LDAX        np
            rts
@deep:
            lda         #M_DEEP
            jmp         no_f

; ---- Bytes put at the end of a bank of code.  lay: .A, .X how many are to come, lbank its number: a function that doesn't
; fit has its compiling stopped (full).  OUT: lp and lay_at where they go.  Then lay1: each, .A (.X, .Y kept)
lay:
            STAX        lay_n
            lda         lbank
            asl
            tax
            lda         bends,x
            sta         lp
            sta         lay_at
            clc
            adc         lay_n
            sta         lay_end
            lda         bends + 1,x
            sta         lp + 1
            sta         lay_at + 1
            adc         lay_n + 1
            sta         lay_end + 1
            bcs         @full
            lda         #<BEND
            cmp         lay_end
            lda         #>BEND
            sbc         lay_end + 1
            bcc         @full
            lda         lay_end
            sta         bends,x
            lda         lay_end + 1
            sta         bends + 1,x
            lda         #1                                  ; (As they are in the bank)
            sta         pc_kind
            stz         pc_v
            jmp         piece
@full:
            lda         hyx2_bank1
            sta         $01
            jmp         full
lay1:
            phx
            ldx         lbank
            pha
            lda         images,x
            sta         $00
            pla
            sta         (lp)
            ldx         wbank
            stx         $00
            plx
            inc         lp
            bne         :+
            inc         lp + 1
:
            rts
lay_n:      .word       0
lay_end:    .word       0
lay_at:     .word       0

; What's put in a bank noted, for the stream: lay_n bytes at lay_at in lbank: pc_kind 1, as they are there; 0, each pc_v.  Next to
; the last, and the same: one with it
; (A piece, 7 bytes: its bank, place (2), length (2), kind, value)
PIECES          = $8000 + 4 * MAXFAR
piece:
            lda         lay_n
            ora         lay_n + 1
            beq         @rts
            lda         mbank
            sta         $00
            lda         npieces
            ora         npieces + 1
            beq         @new
            LDAX        pc_end                              ; The last
            sec
            sbc         #7
            sta         p1
            txa
            sbc         #0
            sta         p1 + 1
            lda         (p1)
            cmp         lbank
            bne         @new
            ldy         #5
            lda         (p1),y
            cmp         pc_kind
            bne         @new
            iny
            lda         (p1),y
            cmp         pc_v
            bne         @new
            ldy         #1                                  ; It ends where this begins?
            clc
            lda         (p1),y
            ldy         #3
            adc         (p1),y
            tax
            ldy         #2
            lda         (p1),y
            ldy         #4
            adc         (p1),y
            cmp         lay_at + 1
            bne         @new
            cpx         lay_at
            bne         @new
            dey
            clc
            lda         (p1),y
            adc         lay_n
            sta         (p1),y
            iny
            lda         (p1),y
            adc         lay_n + 1
            sta         (p1),y
@done:
            lda         wbank
            sta         $00
@rts:
            rts
@new:
            lda         npieces + 1
            cmp         #>MAXPIECE
            bcc         :+
            lda         npieces
            cmp         #<MAXPIECE
            bcs         @many
:
            inc         npieces
            bne         :+
            inc         npieces + 1
:
            MOVR        p1, pc_end
            lda         lbank
            sta         (p1)
            ldy         #1
            lda         lay_at
            sta         (p1),y
            iny
            lda         lay_at + 1
            sta         (p1),y
            iny
            lda         lay_n
            sta         (p1),y
            iny
            lda         lay_n + 1
            sta         (p1),y
            iny
            lda         pc_kind
            sta         (p1),y
            iny
            lda         pc_v
            sta         (p1),y
            clc
            lda         pc_end
            adc         #7
            sta         pc_end
            bcc         @done
            inc         pc_end + 1
            bra         @done
@many:
            lda         #M_PIECES
            jmp         no_0
pc_kind:    .byte       0
pc_v:       .byte       0
pc_end:     .word       PIECES

; .A, .X: whether .A + .X bytes of variables ...: n (.A) bytes more of the variables' places.  OUT: .A, .X the first's
space:
            pha
            LDAX        frame
            STAX        p1
            pla
            clc
            adc         frame
            sta         frame
            bcc         :+
            inc         frame + 1
:
            lda         #<A_FREND
            cmp         frame
            lda         #>A_FREND
            sbc         frame + 1
            bcc         @no
            LDAX        p1
            rts
@no:
            jsr         at_fn
            NO          M_NOROOM
; What's said is said of the function's own line
at_fn:
            lda         cf + F_LINE
            sta         mline
            lda         cf + F_LINE + 1
            sta         mline + 1
            rts
; The bank .A's routines' places.  OUT: p1.  Keeps .X
rts_at:
            tay
            LDR         p1, rtab
:
            dey
            bmi         :+
            clc
            lda         p1
            adc         #2 * RTS_N
            sta         p1
            bcc         :-
            inc         p1 + 1
            bra         :-
:
            rts
; What's said is of the buffer .A: its name mn, its size me.  Modifies: p1, .Y
say_buf:
            jsr         buf_at
            lda         (p1)
            sta         mn
            ldy         #1
            lda         (p1),y
            sta         mn + 1
            ldy         #B_N
            lda         (p1),y
            sta         me
            iny
            lda         (p1),y
            sta         me + 1
            rts

; The next byte of the message at np: .A, Z = 1 if it's 0.  Keeps .X
msg_get:
            ldy         hyx2_bank2
            sty         $01
            lda         (np)
            ldy         hyx2_bank1
            sty         $01
            inc         np
            bne         :+
            inc         np + 1
:
            cmp         #0
            rts

.code
.include "msg.inc"
.include "read.inc"
main:
            HYX2_BANKS_INIT
            MOVR        p1, r0                              ; Its arguments
            stz         opts
            stz         outname + 1
@flag:
            lda         (p1)
            cmp         #'-'
            bne         @files
            ldy         #1
            lda         (p1),y
            beq         @usage
@letter:
            lda         (p1),y
            beq         @next
            ldx         #4
:
            cmp         flag_letters,x
            beq         :+
            dex
            bpl         :-
@usage:
            LDR         r0, s_usage
            jsr         puts2
            LDR         r0, s_usagest
            lda         #1
            jmp         EXITS
:
            lda         bits,x
            tsb         opts
            iny
            and         #O_OUT
            beq         @letter
            jsr         past_str                            ; (-o's: the next argument)
            lda         (p1)
            beq         @usage
            MOVR        outname, p1
@next:
            jsr         past_str
            bra         @flag
@files:
            MOVR        names, p1
            stz         nfiles
:
            lda         (p1)
            beq         :+
            inc         nfiles
            jsr         past_str
            bra         :-
:
            lda         #$FF
            sta         outfd
            LDR         r_line, 1                           ; (A mistake before there's a file to say it of)
            stz         file
            lda         opts
            and         #O_INC
            bne         @banks
            lda         nfiles
            jeq         @usage
            cmp         #MAXFILES + 1
            jcs         @usage
            jsr         out_named
            jsr         stat_all
            lda         opts
            and         #O_PIPE | O_PLAIN
            cmp         #O_PIPE
            bne         @banks
            jsr         saved                               ; For hylang: what was made before, if it's as they are
            jcc         @done
            stz         file
@banks:
            lda         #1
            jsr         BANKS_ALLOC                         ; The RAM banks: the work's, the functions' two, the tables'
            bcs         @room
            sta         wbank
            sta         $00
            lda         #2
            jsr         BANKS_ALLOC
            bcs         @room
            sta         fbank
            jsr         bank
            sta         mbank
            stz         nfns
            lda         opts
            and         #O_INC
            beq         @compile
            jmp         @typed
@room:
            jmp         cant_room
@compile:
            jsr         say_what
            jsr         begun
            jsr         new_bank
            stz         file
@file:                                                      ; All the files' tokens
            lda         file
            jsr         file_name
            STAX        r0
            lda         #O_READ
            jsr         OPEN
            bcc         :+
            jmp         cant_read
:
            sta         r_fd
            jsr         r_start
            jsr         tokens
            lda         r_fd
            jsr         CLOSE
            inc         file
            lda         file
            cmp         nfiles
            bne         @file
            jsr         ended
            jsr         unit
            lda         opts
            and         #O_PLAIN
            bne         :+
            jsr         save_start
:
            jsr         stream
            jsr         save_end
            jsr         say_made
            bra         @done
@typed:                                                     ; The prompt's: what's known from before, and the text
            jsr         begun
            stz         r_fd
            jsr         r_start
            jsr         adv
            cmp         #'S'
            bne         :+
            jsr         state_in
            jsr         adv
            bra         :++
:
            jsr         new_bank
:
            jsr         tokens                              ; (Past the 0 between them)
            jsr         ended
            jsr         unit
            jsr         stream
@done:
            stz         r0
            stz         r0 + 1
            lda         #0
            jmp         EXITS

; Nothing in it yet
begun:
            stz         ntb
            jsr         tbank
            lda         wbank
            sta         $00
            stz         nbanks
            stz         cur
            stz         nbufs
            stz         nconsts
            stz         nvars
            stz         npieces
            stz         npieces + 1
            stz         nfar
            stz         nfar + 1
            stz         gone
            stz         konst
            stz         old + 1
            LDR         frame, A_FRAMES
            LDR         p1, rtab
            ldx         #NBANKS
            lda         #0
@bank:
            ldy         #2 * RTS_N - 1
:
            sta         (p1),y
            dey
            bpl         :-
            clc
            lda         p1
            adc         #2 * RTS_N
            sta         p1
            bcc         :+
            inc         p1 + 1
:
            lda         #0
            dex
            bne         @bank
            LDR         ssp, stack
            jmp         words_in
; The tokens' end
ended:
            lda         #TM_END
            sta         tv
            lda         #TK_MARK
            jsr         tput
            lda         wbank
            sta         $00
            rts
; The saved file's name, if it isn't given: the first file's, its last . and what's after it .nat
out_named:
            lda         outname + 1
            bne         @rts
            LDR         op, nametab                         ; (There are no names yet; then it's copied to its place)
            LDAX        names
            jsr         put_str
            lda         #0
            sta         (op)
            LDR         p1, nametab
            ldy         #0
            ldx         #0
:
            lda         (p1),y
            beq         @end
            iny
            cmp         #'/'
            bne         :+
            ldx         #0
:
            cmp         #'.'
            bne         :--
            cpy         #1
            beq         :--
            tya
            tax
            bra         :--
@end:
            txa
            bne         :+
            tya
            inc
            tax
:
            dex                                             ; (.X: its letters, without the .)
            ldy         #0
:
            lda         (p1),y
            sta         madename,y
            iny
            dex
            bne         :-
            ldx         #0
:
            lda         s_nat,x
            sta         madename,y
            iny
            inx
            cpx         #5
            bne         :-
            LDR         outname, madename
@rts:
            rts
.bss
madename:   .res        PATH_MAX + 6
.code
; What it's doing, said: it can take some seconds
say_what:
            lda         opts
            and         #O_PIPE
            beq         @say
            lda         nfiles                              ; (For hylang, 4K of them or more: that's a second)
            asl
            asl
            asl
            tax
            lda         #0
:
            ldy         sources - 8 + 6,x
            bne         @say
            clc
            adc         sources - 8 + 5,x
            bcs         @say
            tay
            txa
            sbc         #7                                  ; (C = 0: 8)
            tax
            tya
            cpx         #0
            bne         :-
            cmp         #>4096
            bcc         say_rts
@say:
            lda         opts
            and         #O_PLAIN
            bne         :+
            SAY2        "native: compiling"
            bra         @names
:
            SAY2        "native: checking"
@names:
            MOVR        p1, names
@name:
            lda         (p1)
            beq         @end
            LDAX        p1
            STAX        s_name2
            SAY2        " "
            MOVR        r0, s_name2
            jsr         puts2
            MOVR        p1, s_name2
            jsr         past_str
            bra         @name
@end:
            SAY2        {" ...", LF}
say_rts:
            rts
.bss
s_name2:    .res        2
.code
; What it made, if it's run by hand
say_made:
            lda         opts
            and         #O_PIPE
            bne         @rts
            LDR         op, mbuf
            LDAX        outname
            jsr         put_str
            SAY         ": functions "
            lda         nfns
            ldx         #0
            jsr         put_word
            SAY         ", buffers "
            lda         nbufs
            ldx         #0
            jsr         put_word
            SAY         ", banks "
            lda         nbanks
            ldx         #0
            jsr         put_word
            lda         #LF
            jsr         putc
            lda         #0
            jsr         putc
            LDR         r0, mbuf
            jmp         puts2
@rts:
            rts

.rodata
flag_letters: .byte     "cpino"
s_usage:    .byte       "usage: native [-c] [-o saved] file ...", LF, 0
s_usagest:  .byte       "usage", 0
s_nat:      .byte       ".nat", 0
native_id:  .word       0                                   ; The compiler's number, in the files it saves: a CRC of its image (tools/nativeid.js, at the build)
.code
.include "unit.inc"
.include "tree.inc"
.include "stream.inc"
.include "rt.inc"

.segment "CODE2"
.include "kind.inc"
.include "emit.inc"
.include "expr.inc"
.include "stmt.inc"
