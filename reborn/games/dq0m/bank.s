; ****************************************************************************
; bank.s - (dq0m) the maker's RAM banks, as the UI's (games/dq0/bank.s): the window at $8000 set and read; bytes copied between a bank and the
; main RAM; and the overlays' calls.  An overlay is code linked at $8000 (dq0.cfg: OV1 ...), read into a bank of
; its own as the game starts (ovbank: overlay n's bank); a call of an overlay's function goes through its stub here
; (OVFN): the bank there now kept on a little stack of its own, the overlay's put in, its function called, the bank
; put back.  So an overlay can call the main code and other overlays alike, and the main code can call them.  The
; rule that keeps it right: a function here that changes the window (bread, bwrite) never reads or writes the
; caller's memory in it, only the main RAM ($0800-$7EFF).

            .export     _setbank, _getbank, _bread, _bwrite, _ovbank
            .import     popa, popax

            .include    "zeropage.inc"
OVL_BANKS   = OVMAX                 ; (The game's library, ../dq0/dq0lib.inc: ovl_load, num)
OVL_DOT     = 0
.define     OVL_FILE "/dq0m.ovl"
RP_X        = 1                     ; (The record store's calls, ../dq0/rp.h's rp_x)
            .include    "../dq0/dq0lib.inc"
            .include    "dq0hub_gw.inc"     ; (hub.h's tpr, ui_cmd, ui_keys: ahead_key's; the build's, hubgen.js)
            .import     _hub_u, _hub_x, _hub_cur, _aheading, _ahead_check
            .export     _hub_map, _ahead_key, _ahead_cut

BANKREG     = $00                   ; The task's RAM bank register (written: the bank at $8000; read: that bank)
OVMAX       = OVLS                  ; dq0m.cfg's overlays, the build's count (the 6th the swapped parts' images, the 7th uses.c, the 8th the great caverns, the 9th sky.c, the 10th the chunks made ahead)
SWDEPTH     = 8                     ; Swapped parts' calls in calls, at most
DEPTH       = 16                    ; Overlay calls in calls, at most

            .zeropage
ova:        .res        1           ; (.A and .X kept through a stub)
ovx:        .res        1
ovip:       .res        2           ; (Where a stub's numbers are: ovcall's)

            .bss
_ovbank:    .res        OVMAX       ; Overlay n's bank: _ovbank[n - 1] (main.c's ovl_load sets them)
ovstk:      .res        DEPTH       ; The banks the overlay calls found, to put back
ovsp:       .res        1

            .code

; void __fastcall__ setbank (unsigned char b): the bank at $8000.  (hydra.h's hy_bank, but a call: cc65's optimizer
; can lose an index in hy_bank (a[i]))
_setbank:
            sta         BANKREG
            rts

; unsigned char getbank (void): the bank at $8000
_getbank:
            lda         BANKREG
            ldx         #0
            rts

; void __fastcall__ bread (unsigned char bank, const void* from, void* to, unsigned n): n bytes from bank's from
; (in the window) to to (in the main RAM), the window put back as it was
_bread:
            jsr         args                ; ptr1 from, ptr2 to, ptr3 n, tmp1 the bank
            ldy         BANKREG
            lda         tmp1
            sta         BANKREG
            jsr         copy
            sty         BANKREG
            rts

; void __fastcall__ bwrite (unsigned char bank, void* to, const void* from, unsigned n): n bytes from from (in the
; main RAM) to bank's to (in the window), the window put back as it was
_bwrite:
            jsr         args                ; ptr1 to, ptr2 from, ptr3 n, tmp1 the bank
            lda         ptr1                ; (copy goes from ptr1 to ptr2: swapped)
            ldx         ptr2
            sta         ptr2
            stx         ptr1
            lda         ptr1 + 1
            ldx         ptr2 + 1
            sta         ptr2 + 1
            stx         ptr1 + 1
            ldy         BANKREG
            lda         tmp1
            sta         BANKREG
            jsr         copy
            sty         BANKREG
            rts

; bread's and bwrite's arguments: n (.A, .X) in ptr3, then the two addresses in ptr2 and ptr1, the bank in tmp1
args:
            sta         ptr3
            stx         ptr3 + 1
            jsr         popax
            sta         ptr2
            stx         ptr2 + 1
            jsr         popax
            sta         ptr1
            stx         ptr1 + 1
            jsr         popa
            sta         tmp1
            rts

; ptr3 bytes from ptr1 to ptr2 (upward).  Keeps .Y
copy:
            phy
            ldy         #0
            ldx         ptr3 + 1            ; Whole pages first
            beq         @part
@page:      lda         (ptr1),y
            sta         (ptr2),y
            iny
            bne         @page
            inc         ptr1 + 1
            inc         ptr2 + 1
            dex
            bne         @page
@part:      ldx         ptr3                ; Then what's left
            beq         @done
@byte:      lda         (ptr1),y
            sta         (ptr2),y
            iny
            dex
            bne         @byte
@done:      ply
            rts

; void __fastcall__ hub_map (unsigned char bank): the hub's bank at $8000 (hub.c's, HUB_MAP_ASM: its U, then the bank
; register, as hub_u and hub_x have them, the bank kept in hub_cur; as the world's and the minds', cmd1's: its C some 65
; cycles a call)
_hub_map:
            sta         _hub_cur
            tay
            lda         _hub_u,y
            sta         $FFF1
            lda         _hub_x,y
            sta         BANKREG
            rts

; unsigned char ahead_key (void): not 0, a line's keys or its command in hand at the real paces (the hub's tpr, and
; its ui_keys or ui_cmd: the UI's, from a line's first key to its answer's first words); else 0.  The look-ahead's
; slices' looks (ahead.c's cut, make.c's checkpoints by ahead_cut: RT1's stage 3, 2026-12-06), some 50 cycles: the hub's
; bank 0 put in the window and read, the window (U and the bank register) put back as it was: an overlay's code may call
; it.  Modifies .A, .X, .Y
_ahead_key:
            lda         $FFF1               ; (U and the bank, kept)
            pha
            ldy         BANKREG
            lda         _hub_u
            sta         $FFF1
            lda         _hub_x
            sta         BANKREG
            lda         HUB_WINDOW + HUBO_TPR
            ora         HUB_WINDOW + HUBO_TPR + 1
            beq         @out                ; (The turns pace: 0)
            lda         HUB_WINDOW + HUBO_CMD
            ora         HUB_WINDOW + HUBO_KEYS
@out:       tax
            pla
            sta         $FFF1
            sty         BANKREG
            txa
            ldx         #0
            rts

; void ahead_cut (void): a grower's slice's end, as a chunk's made ahead (make.c's aheading): a line in hand at the real
; paces (ahead_key's), its checkpoint (make.c's ahead_check: held there till the line's hold is over, then on where it
; was; or given up, a request come); else nothing, a requested chunk's grow as it was (RT1's stage 3, 2026-12-06)
_ahead_cut:
            lda         _aheading
            beq         @no
            jsr         _ahead_key
            cmp         #0
            beq         @no
            jmp         _ahead_check
@no:        rts

; ---- The overlays' calls

; Overlay .Y's bank in the window, the one there kept.  Keeps .A, .X
ovl_in:
            sta         ova
            stx         ovx
            ldx         ovsp
            lda         BANKREG
            sta         ovstk,x
            inc         ovsp
            lda         _ovbank - 1,y
            sta         BANKREG
            lda         ova
            ldx         ovx
            rts

; The bank the last ovl_in found, put back.  Keeps .A, .X (a function's value)
ovl_out:
            sta         ova
            stx         ovx
            dec         ovsp
            ldx         ovsp
            lda         ovstk,x
            sta         BANKREG
            lda         ova
            ldx         ovx
            rts

; A stub's call (its jsr's: the overlay's number and the function's address after it): the overlay put in, its
; function called, the bank put back, its arguments and its value as they are.  (A stub its call and its numbers, 6
; bytes: 11 before, its own ldy, jsr ovl_in, jsr and jmp ovl_out; some 30 cycles a call more for the main RAM's
; room, 2026-11-11: ../dq0/bank.s's)
ovcall:
            sta         ova
            stx         ovx
            pla                             ; (The stub's jsr: the numbers follow it)
            sta         ovip
            pla
            sta         ovip + 1
            ldy         #2
            lda         (ovip),y
            sta         @go + 1
            iny
            lda         (ovip),y
            sta         @go + 2
            ldx         ovsp                ; (ovl_in's, here: the bank there kept,
            lda         BANKREG
            sta         ovstk,x
            inc         ovsp
            ldy         #1                  ;   the overlay's put in)
            lda         (ovip),y
            tay
            lda         _ovbank - 1,y
            sta         BANKREG
            lda         ova
            ldx         ovx
@go:        jsr         $FFFF
            jmp         ovl_out

; A stub: name() calls overlay ov's o_name(), its arguments and its value as they are (.Y isn't an argument of a
; function that isn't variadic)
.macro      OVFN        name, ov
            .export     .ident(.concat("_", .string(name)))
            .import     .ident(.concat("_o_", .string(name)))
.ident(.concat("_", .string(name))):
            jsr         ovcall
            .byte       ov
            .addr       .ident(.concat("_o_", .string(name)))
.endmacro

; The overlays' functions (dq0.h has them with their overlays)
            .include    "ovfn.inc"          ; (Each o_NAME an overlay's C defines and something calls: its stub, NAME,
                                            ;   the build's: ../dq0/parts.js's ovstubs)

; ---- The swapped parts (../dq0/swap.inc: code run in the main RAM's top, dq0m.cfg's SWAP, a part at a time, copied
; there from overlay 6's bank as it's called)

            .include    "../dq0/swap.inc"

            .include    "parts.inc"         ; (The parts and their stubs, the build's: parts.txt, ../dq0/parts.js)

; ---- A chunk made ahead given up (make.c's make_ahead: a request come, or a command; longjmp from a grower's
; checkpoint): the overlays' and the swapped parts' call stacks put back as they were as it began

            .export     _ahead_mark, _ahead_back

            .bss
amark:      .res        2

            .code

; void ahead_mark (void): the stacks' depths kept
_ahead_mark:
            lda         ovsp
            sta         amark
            lda         swsp
            sta         amark + 1
            rts

; void ahead_back (void): and put back (the window the caller's to set)
_ahead_back:
            lda         amark
            sta         ovsp
            lda         amark + 1
            sta         swsp
            rts
