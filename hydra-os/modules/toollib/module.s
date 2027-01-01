; ****************************************************************************
; toollib - what the tools of /rom/bin have in common (sdk/asm/toollib.s), in the paged ROM once: each had a copy, 2.8K of
; it, until December 2026.  A library module, linked at $D000 of whatever bank has room there (toolrom.inc's TL_AT, which
; every tool is assembled with), its table of entries right after its header.  A tool finds it as it starts (toolrom.inc's
; tl_start), keeps its bank at $A000 for as long as it runs, and calls it with a plain jsr.  It has no RAM of its own: its
; variables are the first of the tool's zero page (toollib.inc), its buffers the tool's (tl_gives).

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"

TL_LIB      = 1
.include "toollib.inc"

            HYX2_LIBRARY "toollib", "HEADER", "ROM"

.segment "TABLE"
.include "toolrom.inc"
.assert     * <= TL_CONSTS, lderror, "toolrom.inc: more entries than the table's room"

.code
; tl_start's part here.  IN: r0 = main's arguments; r1 = the tool's tl_gives
tl_begin:
            jsr         tl_ready
            jmp         tl_start

; What the tool gives, kept, and nothing written or failed yet: for a tool's tl_open too.  IN: r1 = its tl_gives.
; Keeps r0
tl_ready:
            ldy         #TL_GIVES - 1
:
            lda         (r1),Y
            sta         tl_given,Y
            dey
            bpl         :-
            stz         tl_flags
            stz         tl_code
            stz         tl_olen
            stz         tl_depth
            rts

.include "toollib.s"
