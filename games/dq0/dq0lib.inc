; ****************************************************************************
; dq0lib.inc - a Dingus Quest Zero task's calls of the game's library (modules/dq0lib: the paged ROM's, ENGINE-
; CRITIQUE.md's §1.4, 2026-11-09), each task's bank.s includes it: the library found as the task starts (U36's own list
; of the game's modules, not the module directory, which names none of them: the user's, 2026-12-21; the module named
; dq0lib, its bank and page kept), its overlays read in by it (ovl_load: DQ_OVL_LOAD, which calls the
; unpack library: hydra-os/modules/unpack), and each other call an XCALL of its entry (dq0x: some 120 cycles, so nothing called
; in a tight loop).  Its main RAM some 130 bytes, for each task's own ovl_load and num before (and the C library's
; open, strcat ... that they brought in: 88 to 687 bytes of a task's main RAM freed).
;
; Before including it: zeropage.inc; _ovbank (the overlays' banks, OVL_BANKS bytes); OVL_BANKS (the banks the file
; has at most, each a bank of the task's own); OVL_DOT (0, or the banks after which a '.' is written: the UI's
; progress); .define OVL_FILE "/NAME.ovl" (the file, in the folder ovl_load is given: "" for the UI's, whose file
; find_dirs opens).
;   unsigned char __fastcall__ ovl_load (const char* dir)  the file (dir's OVL_FILE) read and unpacked into
;                                                           OVL_BANKS banks of the task's own (_ovbank: the first, the
;                                                           next ...): 0, or not 0 (no library, no file, no banks, the
;                                                           file not as it should be).  First: the library found.
;                                                           The UI's: (unsigned) fd, the file open (closed here)
;   unsigned __fastcall__ num (const char* s)              a number's digits (atoi's, without the C library's ctype)
;   unsigned __fastcall__ lib_x (unsigned char e)     the library's entry e (its low byte: lnzp.inc's AT_FIND ...),
;                                                           its arguments in r0-r2 or the zero page's block (lnzp.h)
;   unsigned __fastcall__ rp_x (void* a)                   the record store's entry a's first byte (rp.h's RP_*),
;                                                           a its block (struct rpf, struct rpt), in r0: its result
;                                                           (RP_X defined before it's included: a task with a store)
; With ROM_MODULE defined and ROM_NAME (.define ROM_NAME "NAMErom": games/dq0/OPEN.md's A1, 2026-12-08), the task's
; code in the paged ROM found as the library is, in U36's list (its module of that name: the link's ROM area, NAME.cfg's
; ROMHDR and ROMCODE) and its bank put at $A000-$DFFF ($01) for the task's life: its code called as the main RAM's is, by jsr; an
; XCALL puts it back as it returns (the kernel's K_XCALL).  _romb its bank (0: none found).  The module's HX_VERSION
; the ROM's stamp (__ROMSTAMP__, task.js's romStamp: its bytes' and dq0lib's), the task's the same, else ovl_load 2:
; a ROM and a card of two builds (the game ROM chip, U36, where the game's modules are, not programmed again, a1b's;
; or no chip there, its banks $FF: no list, its count $FF), checked before any call of the library.  Nothing the game's library calls back (lnzp.inc's vectors, at.s's
; ats, a store's keep) may be in it or reach it, the library's bank at $A000 then: task.js's romChecked

            .export     _ovl_load, _num, dq0x, _lib_x
            .import     __SWAP_START__
.ifdef ROM_MODULE
            .import     __ROMSTAMP__
.endif

.scope dql
XCALL       = $F80C
r0          = $02
r1          = $04
r2          = $06
r3          = $08
r14         = $1E
r15         = $20
ME_BANK     = 0                                             ; (An entry's, U36's list's as the module directory's)
ME_NAME     = 4
ME_PAGE     = 15
ME_SIZE     = 16
GD_BANK     = $60                                           ; U36's list of the game's modules: its bank and page
GD_BASE     = $DF00                                         ;   (romimg.js's GD_*: "HYGD", its version, the count;
                                                            ;   from GD_BASE + 16 ME_SIZE bytes a module, 15)
OVL_LOAD    = $30                                           ; (dq0lib's entries: their low bytes, $A0 + its page
NUM         = $33                                           ;   the high)
.endscope

.pushseg
.bss
dq0lib:     .res        2                                   ; The library's bank, and its page's high byte ($A0 on)
.ifdef ROM_MODULE
            .export     _romb
_romb:      .res        1                                   ; (The task's code's ROM bank: ROM_NAME's)
.endif

.code
; ovl_load (dir): the library found (U36's own list of the game's modules, in its bank: ../../base/tools/romimg.js's
; GD_*), then its OVL_LOAD
.proc _ovl_load
            pha                                             ; (dir)
            phx
            lda         #dql::GD_BANK
            sta         $01
            lda         #>dql::GD_BASE
            sta         dql::r0 + 1
            lda         #<(dql::GD_BASE + 16)               ; (Each of its 15 entries: one not used, or an empty
find:                                                       ;   socket's, its name none)
            sta         dql::r0
            ldy         #dql::ME_NAME + 6
name:
            lda         (dql::r0),y
            cmp         lib - dql::ME_NAME,y
.ifdef ROM_MODULE
            bne         rom
.else
            bne         next
.endif
            dey
            cpy         #dql::ME_NAME
            bcs         name
            lda         (dql::r0)                           ; (ME_BANK; C = 0)
            sta         dq0lib
            ldy         #dql::ME_PAGE
            lda         (dql::r0),y
            adc         #$A0
            sta         dq0lib + 1
.ifdef ROM_MODULE
            bra         next                                ; (On: the task's ROM module may come after it)
rom:
            ldy         #dql::ME_NAME + .strlen(ROM_NAME)
:
            lda         (dql::r0),y
            cmp         romname - dql::ME_NAME,y
            bne         next
            dey
            cpy         #dql::ME_NAME
            bcs         :-
            lda         (dql::r0)
            sta         _romb
.endif
next:
            clc
            lda         dql::r0
            adc         #dql::ME_SIZE
            bcc         find                                ; (Past the page's end: past the last)
.ifdef ROM_MODULE
            lda         _romb                               ; (The task's ROM bank: its code's, for good)
            sta         $01
            beq         stale                               ; (None, or no dq0lib: U36 not this game's, or no chip)
            lda         dq0lib + 1
            beq         stale
            lda         $A000 + 34                          ; (Its HX_VERSION: this link's stamp?)
            cmp         #<__ROMSTAMP__
            bne         stale
            lda         $A000 + 35
            cmp         #>__ROMSTAMP__
            bne         stale
.else
            stz         $01                                 ; (A RAM program's ROM bank, as it started: 0)
            lda         dq0lib + 1
            beq         none                                ; (No library: C = 1, the page's end's)
.endif
            lda         #<file                              ; Its OVL_LOAD: the path made in the parts' area
            sta         dql::r1
            lda         #>file
            sta         dql::r1 + 1
            lda         #<__SWAP_START__
            sta         dql::r2
            lda         #>__SWAP_START__
            sta         dql::r2 + 1
            lda         #<_ovbank
            sta         dql::r3
            lda         #>_ovbank
            sta         dql::r3 + 1
            pla
            sta         dql::r0 + 1
            pla
            sta         dql::r0
            ldx         #OVL_BANKS
            ldy         #OVL_DOT
            lda         #dql::OVL_LOAD
            jsr         dq0x
done:
            lda         #0
            tax
            rol                                             ; (C: 1, it failed)
            rts
.ifndef ROM_MODULE
none:
            pla
            pla
            bra         done
.endif
.ifdef ROM_MODULE
stale:
            stz         $01                                 ; (Not this build's: no code at $A000, 2 said)
            stz         _romb
            pla
            pla
            lda         #2
            ldx         #0
            rts
.endif
lib:        .byte       "dq0lib", 0
.ifdef ROM_MODULE
romname:    .byte       ROM_NAME, 0
.endif
file:       .byte       OVL_FILE, 0
.endproc

; num (s): its NUM (its low 16 bits)
.proc _num
            sta         dql::r0
            stx         dql::r0 + 1
            lda         #dql::NUM
            ; (fall through)
.endproc

; The library's entry .A (its low byte) called, .X, .Y and r0-r13 its arguments and its results (C's lib_x: ../dq0/lnzp.h)
_lib_x      = dq0x
.proc dq0x
            sta         dql::r15
            lda         dq0lib + 1
            sta         dql::r15 + 1
            lda         dq0lib
            sta         dql::r14
            jmp         dql::XCALL
.endproc

.ifdef RP_X
            .export     _rp_x
; rp_x (a): the record store's entry a->op, a in r0
.proc _rp_x
            sta         dql::r0
            stx         dql::r0 + 1
            lda         (dql::r0)
            bra         dq0x
.endproc
.endif
.popseg
