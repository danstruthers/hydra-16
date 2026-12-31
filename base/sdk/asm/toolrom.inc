; ****************************************************************************
; toolrom.inc - toollib in the paged ROM (the module toollib: modules/toollib): its entries, and a tool's own part of it.
; toollib.s includes it for a tool of the ROM's (TL_ROM), and the module for its table (TL_LIB).
;
; The module is linked at TL_AT, whatever bank it's in: its header, the table (a jmp for each entry, three bytes), then
; at TL_CONSTS the strings and tables a tool may use itself, then its code.  A tool keeps the module's bank at $A000 for
; as long as it runs (RUN and EXITS put back its caller's), and calls each entry with a plain jsr.  So a tool runs only on
; a ROM whose module has its entries: add new ones at the table's end, and never move one.

TL_AT           = $D000
TL_TABLE_AT     = TL_AT + $30
TL_ENTRIES      = 64            ; (The table's room)
TL_CONSTS       = TL_TABLE_AT + 3 * TL_ENTRIES

.ifdef TL_LIB
.macro TL_ENTRY name, n
.assert     * = TL_TABLE_AT + 3 * n, lderror, "toolrom.inc: the entries' order"
            jmp         name
.endmacro
.macro TL_CONST name, at
.assert     name = TL_CONSTS + at, lderror, "toolrom.inc: toollib.s's constants aren't in this order"
.endmacro
.else
.macro TL_ENTRY name, n
name        = TL_TABLE_AT + 3 * n
.endmacro
.macro TL_CONST name, at
name        = TL_CONSTS + at
.endmacro
.endif

            TL_ENTRY    tl_begin,     0
            TL_ENTRY    tl_badusage,  1
            TL_ENTRY    tl_count,     2
            TL_ENTRY    tl_eachin,    3
            TL_ENTRY    tl_next,      4
            TL_ENTRY    tl_walk,      5
            TL_ENTRY    tl_gone,      6
            TL_ENTRY    tl_readdir,   7
            TL_ENTRY    tl_readpart,  8
            TL_ENTRY    tl_free,      9
            TL_ENTRY    tl_pcat,      10
            TL_ENTRY    tl_pcut,      11
            TL_ENTRY    tl_base,      12
            TL_ENTRY    tl_getc,      13
            TL_ENTRY    tl_inopen,    14
            TL_ENTRY    tl_inclose,   15
            TL_ENTRY    tl_date,      16
            TL_ENTRY    tl_two,       17
            TL_ENTRY    tl_by,        18
            TL_ENTRY    tl_div,       19
            TL_ENTRY    tl_leap,      20
            TL_ENTRY    tl_atoi,      21
            TL_ENTRY    tl_setnum,    22
            TL_ENTRY    tl_field,     23
            TL_ENTRY    tl_dec,       24
            TL_ENTRY    tl_space,     25
            TL_ENTRY    tl_nl,        26
            TL_ENTRY    tl_puts,      27
            TL_ENTRY    tl_putc,      28
            TL_ENTRY    tl_end,       29
            TL_ENTRY    tl_err,       30
            TL_ENTRY    tl_warn,      31
            TL_ENTRY    tl_flush,     32
            TL_ENTRY    tl_write,     33
            TL_ENTRY    tl_prefix,    34
            TL_ENTRY    tl_puts2,     35
            TL_ENTRY    tl_why,       36
            TL_ENTRY    tl_wrall,     37
            TL_ENTRY    tl_ready,     38

            TL_CONST    tl_bits,      0                     ; 1, 2, 4 ... 128
            TL_CONST    tl_p10_0,     8                     ; The powers of 10, 10^9 first: each one's low byte ...
            TL_CONST    tl_p10_1,     18
            TL_CONST    tl_p10_2,     28
            TL_CONST    tl_p10_3,     38                    ;   ... its high byte
            TL_CONST    tl_s_nl,      48                    ; Strings: a line's end ...
            TL_CONST    tl_s_stdin,   50                    ;   "-" ...
            TL_CONST    tl_s_werr,    52                    ;   and "write error"

.ifdef TL_ROM
.code
; tl_start: the module's bank at $A000, and its work done there
tl_start:
            jsr         tl_find
            jmp         tl_begin

.ifref tl_open
; Toollib's routines ready for a tool that calls one before tl_start, or never calls it (toollib.inc's TL_OPEN)
tl_open:
            jsr         tl_find
            jmp         tl_ready
.endif

; The module's bank at $A000; r1 = tl_gives.  Keeps r0.  No such module: the tool ends
tl_find:
            lda         r0
            pha
            lda         r0 + 1
            pha
            stz         tl_t
@find:
            LDR         r0, tl_out                          ; (MODINFO's buffer for now)
            lda         tl_t
            inc         tl_t
            jsr         MODINFO
            bcs         @none
            ldx         #tl_rname_size - 1
:
            lda         tl_out + ME_NAME,X
            cmp         tl_rname,X
            bne         @find
            dex
            bpl         :-
            lda         tl_out + ME_BANK
            sta         $01                                 ; (The task's paged ROM bank register)
            pla
            sta         r0 + 1
            pla
            sta         r0
            LDR         r1, tl_gives
            rts
@none:
            LDR         r0, tl_rname
            lda         #1
            jmp         EXITS

.rodata
tl_rname:   .byte       "toollib", 0
tl_rname_size   = * - tl_rname
tl_gives:   .word       tl_name, tl_flagset, tl_usage, tl_out
.ifref tl_getc
            .word       tl_ibuf
.else
            .word       0
.endif
.ifref tl_walk
            .word       tl_wstk
.else
            .word       0
.endif
            .byte       TL_DEPTH
.assert     * - tl_gives = TL_GIVES, error, "tl_gives isn't as toollib.inc's tl_given"

.bss
tl_out:     .res        256                                 ; The output, waiting to be written
.ifref tl_getc
tl_ibuf:    .res        256                                 ; The input: what's been read of it
.endif
.ifref tl_walk
tl_wstk:    .res        TW_SIZE * TL_DEPTH                  ; tl_walk's directories open
.endif
.endif
