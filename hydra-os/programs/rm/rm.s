; ****************************************************************************
; rm [-rf] name ... - each file removed (REMOVE), or empty directory.  -r: a directory's tree first, depth first
; (lib/rmtree.s); -f: quiet about what can't be removed.  What can't be removed is said ("rm: name: why"), and
; rm ends with code 1.
; -r keeps to the tree it's given: a disk's root (/, /ram, /sd/0) or a place something's mounted or bound on isn't
; removed, nor anything in it, given or met on the way (rm -r * in / would else empty every card and RAM disk); it's
; said, with -f too, and rm ends with code 1.  An entry's one of those if what its name opens (STAT) isn't what the
; directory it's in says it is (its record: the device, the instance, the file), or, for the ones met, isn't on the
; disk of the tree.

.include "hydra.inc"
.include "hyx2.inc"
.include "macros.inc"
TL_DEPTH        = 18                                        ; -r: as deep as a HydraFS tree can be, and its disk's root
.include "toollib.inc"

            HYX2_PROGRAM "rm", main

F_R             = $01           ; -r
F_F             = $02           ; -f

.bss
rm_path:    .res        PATH_MAX + 1                        ; What's being removed

.code
main:
            jsr         tl_start
            and         #F_F
            sta         rm_quiet
@arg:
            lda         (tl_arg)
            beq         @end
            ldy         #$FF                                ; Its path
:
            iny
            lda         (tl_arg),Y
            sta         rm_path,Y
            beq         :+
            cpy         #PATH_MAX
            bcc         :-
            MOVR        r0, tl_arg
            lda         #E_NAMETOOLONG
            jsr         tl_err
            bra         @next

:
            lda         tl_flags                            ; -r, and a directory: its tree first
            and         #F_R
            beq         @one
            jsr         rm_stat
            bcs         @one
            lda         rm_st + SR_QTYPE
            and         #QT_DIR
            beq         @one
            jsr         rm_own                               ; (Not a disk's root, nor what's mounted there)
            bcs         @next
            jsr         rm_tree
            bra         @next
@one:
            jsr         rm_remove
@next:
            jsr         tl_next
            bra         @arg

@end:
            jmp         tl_end

.include "../../lib/rmtree.s"

.rodata
tl_name:    .byte       "rm", 0
tl_flagset: .byte       "rf", 0
tl_usage:   .byte       "rm [-rf] name ...", 0

.include "toollib.s"
