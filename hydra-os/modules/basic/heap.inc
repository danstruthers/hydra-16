; ****************************************************************************
; heap.inc - the heap and the strings (the fifth bank).  The heap is the logical banks from LB_HEAP, its blocks one
; after another from its start (hp the next's place): each its kind, its size (all of it), the collector's forwarding
; address, then its contents (a value's far address points there).  A string's and a number's contents are their
; length (2 bytes) and their bytes; an array's and a record's, values.  A block may cross from one bank to the next.

.bss
hp:         .res        3                                   ; The heap's next block: a far address
hres:       .res        3                                   ; A block's contents (heap_alloc's)
hsize:      .res        2                                   ; (heap_alloc's: all of it)
hkind:      .res        1
hgc_t:      .res        8                                   ; (heap_room's: t0-t7 kept over a collection, and its own)
hr_t:       .res        1
sla:        .res        2                                   ; (Strings' lengths)
slb:        .res        2
sfa:        .res        3                                   ; (A string's far address)
sfb:        .res        3
ad_n:       .res        1                                   ; (arr_make's: dimensions, their lowest and count each,
ad_dims:    .res        4 * 8                               ;   an element's values, the elements' kind, the slot,
ad_esize:   .res        1                                   ;   their count, the next dimension)
ad_kind:    .res        1
ad_slot:    .res        2
ad_count:   .res        2
ad_x:       .res        1
dm_info:    .res        1                                   ; (DIM's: its info, the dimensions whose lowest is given,
dm_mask:    .res        1                                   ;   OPTION BASE, a highest (biased), the dimensions of an
dm_base:    .res        1                                   ;   array, PRESERVE's old elements and their count)
dm_hi:      .res        2
dm_n:       .res        1
dm_ca:      .res        3
dm_cnt:     .res        2
dm_type:    .res        1                                   ; (DIM's: an array of records' type)
ad_tag:     .res        1                                   ; (arr_make's: the slot's tag, VT_ARR or VT_REC; a record's
ad_type:    .res        1                                   ;   type, its values' kinds ty_kinds')
rc_s:       .res        3                                   ; (ST_RCOPY's source, its values' count, the source's
rc_n:       .res        1                                   ;   first value's offset, the destination's, scratch)
rc_so:      .res        1
rc_do:      .res        1
rc_t:       .res        2
ms_s:       .res        2                                   ; (The MID$ statement's start, count, v$'s length, new$'s)
ms_n:       .res        2
ms_l:       .res        2
ms_b:       .res        2
fs_a:       .res        2                                   ; (Fixed-length strings': ST_FSWAP's lengths, and where
fs_b:       .res        2                                   ;   ST_FIXARG's argument is)
fs_p:       .res        2

.segment "CODE5"

; The heap emptied
heap_init:
            lda         #HLIM_START
            sta         hlim
            stz         hp
            lda         #WIN
            sta         hp + 1
            lda         #LB_HEAP
            sta         hp + 2
            rts

; A block of kind .Y whose contents are .A/.X bytes: hres their far address.  No room: Out of memory
heap_alloc:
            sty         hkind
            clc
            adc         #HDR
            sta         hsize
            txa
            adc         #0
            sta         hsize + 1
            bcc         :+
            lda         #ER_STRING
            ldx         #0
            jmp         b_error
:
            jsr         heap_room                           ; (Room below the limit: collected, or the limit raised)
            lda         hp                                  ; (The block at hp)
            sta         cb
            lda         hp + 1
            sta         cb + 1
            lda         hp + 2
            sta         cbl
            jsr         cb_sel
            lda         hkind
            jsr         cb_wr
            lda         hsize
            jsr         cb_wr
            lda         hsize + 1
            jsr         cb_wr
            lda         #0
            jsr         cb_wr
            jsr         cb_wr
            jsr         cb_wr
            lda         cb                                  ; (Its contents: here)
            sta         hres
            lda         cb + 1
            sta         hres + 1
            lda         cbl
            sta         hres + 2
            lda         hp                                  ; (hp: past it)
            clc
            adc         hsize
            sta         hp
            lda         hp + 1
            adc         hsize + 1
            sta         hp + 1
@wrap:
            lda         hp + 1                              ; (Past the window: into the banks after)
            cmp         #WIN_END
            bcc         @done
            sec
            sbc         #WIN_END - WIN
            sta         hp + 1
            inc         hp + 2
            lda         hp + 2
            cmp         #LB_HEAP_END
            bcc         @wrap
            lda         #ER_MEMORY
            ldx         #0
            jmp         b_error
@done:
            jmp         code_sel

; Room for hsize bytes at hp below the heap's limit: if not, the heap collected; if still not (or it's more than half
; full after), the limit raised (to LB_HEAP_END: past it, Out of memory)
heap_room:
            jsr         hp_end                              ; (.A: the logical bank its end would be in)
            cmp         hlim
            bcc         @done
            ldx         #7                                  ; (t0-t7 kept: the collector's are its own, and a caller
:                                                           ;   may hold something there over its allocation)
            lda         t0,x
            sta         hgc_t,x
            dex
            bpl         :-
            jsr         gc_collect
            ldx         #7
:
            lda         hgc_t,x
            sta         t0,x
            dex
            bpl         :-
            jsr         hp_end
            cmp         hlim
            bcc         @half
            inc         a                                   ; (Still not: the limit past it)
            sta         hlim
@half:
            lda         hp + 2                              ; (More than half full: more banks)
            sec
            sbc         #LB_HEAP - 1
            asl         a
            sta         hr_t
            lda         hlim
            sec
            sbc         #LB_HEAP
            cmp         hr_t
            bcs         @cap
            lda         hp + 2
            sec
            sbc         #LB_HEAP - 1
            clc
            adc         hlim
            sta         hlim
@cap:
            lda         hlim
            cmp         #LB_HEAP_END + 1
            bcc         :+
            lda         #LB_HEAP_END
            sta         hlim
:
            jsr         hp_end
            cmp         hlim
            bcc         @done
            lda         #ER_MEMORY
            ldx         #0
            jmp         b_error
@done:
            rts

; .A = the logical bank hp + hsize is in
hp_end:
            clc
            lda         hp
            adc         hsize
            lda         hp + 1
            adc         hsize + 1
            ldx         hp + 2
            bcc         :+
            sbc         #0                                  ; (Past 64K: 8 banks more)
            pha
            txa
            clc
            adc         #8
            tax
            pla
:
            cmp         #WIN_END
            bcc         :+
            sbc         #WIN_END - WIN
            inx
            bra         :-
:
            txa
            rts

; A string's (heap_str) or a number's (heap_num) block of .A/.X bytes: its length written; hres it
heap_str:
            ldy         #KB_STR
            bra         heap_lenb
heap_num:
            ldy         #KB_NUM
heap_lenb:
            sta         sla
            stx         sla + 1
            clc
            adc         #2
            bcc         :+
            inx
:
            jsr         heap_alloc
            jsr         cb_at_hres
            lda         sla
            jsr         cb_wr
            lda         sla + 1
            jsr         cb_wr
            jmp         code_sel

; Cursor B at hres (its bank selected)
cb_at_hres:
            lda         hres
            sta         cb
            lda         hres + 1
            sta         cb + 1
            lda         hres + 2
            sta         cbl
            jmp         cb_sel

; ---- Pushes of the prompt's line: a copy of the code's bytes in the heap (PUSHSH, PUSHNH: [op] [n16] [bytes])
push_str_heap:
            ldy         #VT_STR
            bra         push_heap
push_num_heap:
            ldy         #VT_NUM
push_heap:
            phy
            ldy         #1
            lda         (ip),y
            sta         slb
            iny
            lda         (ip),y
            sta         slb + 1
            lda         slb
            ldx         slb + 1
            ply
            phy
            cpy         #VT_STR
            beq         :+
            jsr         heap_num
            bra         :++
:
            jsr         heap_str
:
            lda         ip                                  ; (Its bytes: from ip + 3)
            clc
            adc         #3
            sta         ca
            lda         ip + 1
            adc         #0
            sta         ca + 1
            lda         ipl
            sta         cal
            MOVW        cn, slb
            jsr         far_copy                            ; (cb: past the length heap_lenb wrote)
            pla
            sta         (vsp)
            ldy         #1
            lda         hres
            sta         (vsp),y
            iny
            lda         hres + 1
            sta         (vsp),y
            iny
            lda         hres + 2
            sta         (vsp),y
            jsr         vsp_up
            lda         slb                                 ; (ip past it: 3 + n)
            clc
            adc         #3
            sta         slb
            bcc         :+
            inc         slb + 1
:
            lda         ip
            clc
            adc         slb
            sta         ip
            lda         ip + 1
            adc         slb + 1
            sta         ip + 1
            rts

; ---- Strings

; sla = the length of the string at (vt) (sfa its far address, past its length); "": 0
str_get_a:
            lda         #0
            sta         sla
            sta         sla + 1
            ldy         #3
            lda         (vt),y
            cmp         #NOBANK
            beq         @done
            sta         cal
            sta         sfa + 2
            dey
            lda         (vt),y
            sta         ca + 1
            dey
            lda         (vt),y
            sta         ca
            jsr         ca_sel
            jsr         ca_rd
            sta         sla
            jsr         ca_rd
            sta         sla + 1
            MOVW        sfa, ca
            lda         cal
            sta         sfa + 2
@done:
            jmp         code_sel

; The same for (vu): slb, sfb
str_get_b:
            lda         #0
            sta         slb
            sta         slb + 1
            ldy         #3
            lda         (vu),y
            cmp         #NOBANK
            beq         @done
            sta         cal
            dey
            lda         (vu),y
            sta         ca + 1
            dey
            lda         (vu),y
            sta         ca
            jsr         ca_sel
            jsr         ca_rd
            sta         slb
            jsr         ca_rd
            sta         slb + 1
            MOVW        sfb, ca
            lda         cal
            sta         sfb + 2
@done:
            jmp         code_sel

; The top two strings joined: the first's place the result, the top dropped
str_cat:
            jsr         two_vals
            jsr         str_get_a
            jsr         str_get_b
            lda         slb                                 ; ("" after it: it as it is)
            ora         slb + 1
            beq         @drop
            lda         sla                                 ; ("" before it: the second)
            ora         sla + 1
            bne         @join
            ldy         #4
:
            lda         (vu),y
            sta         (vt),y
            dey
            bpl         :-
@drop:
            MOVW        vsp, vu
            rts
@join:
            lda         sla                                 ; (Their length: 64K at most)
            clc
            adc         slb
            tay
            lda         sla + 1
            adc         slb + 1
            tax
            bcc         :+
            lda         #ER_STRING
            ldx         #0
            jmp         b_error
:
            tya
            jsr         heap_str                            ; (cb: at its bytes)
            jsr         two_vals                            ; (Each again: the collector may have moved them)
            jsr         str_get_a
            jsr         str_get_b
            jsr         cb_after_len
            MOVW        ca, sfa
            lda         sfa + 2
            sta         cal
            MOVW        cn, sla
            jsr         far_copy
            MOVW        ca, sfb
            lda         sfb + 2
            sta         cal
            MOVW        cn, slb
            jsr         far_copy
            jsr         two_vals
            ldy         #1
            lda         hres
            sta         (vt),y
            iny
            lda         hres + 1
            sta         (vt),y
            iny
            lda         hres + 2
            sta         (vt),y
            MOVW        vsp, vu
            rts

; Cursor B at hres's string's bytes (past its length)
cb_after_len:
            jsr         cb_at_hres
            jsr         cb_rd
            jmp         cb_rd

; t4 = the order of the strings at (vt) and (vu): $FF, 0, 1 (by their bytes, a shorter one first if it's the other's
; start)
str_order:
            jsr         str_get_a
            jsr         str_get_b
            MOVW        cb, sfb
            lda         sfb + 2
            sta         cbl
            MOVW        ca, sfa
            lda         sfa + 2
            sta         cal
            cmp         cbl                                 ; (Both short, in one bank, neither near its end, as most
            bne         @far                                ;   are: compared where they are)
            lda         sla + 1
            ora         slb + 1
            bne         @far
            lda         sla                                 ; ("": no bank)
            beq         @far
            lda         slb
            beq         @far
            lda         #WIN_END - 2
            cmp         ca + 1
            bcc         @far
            cmp         cb + 1
            bcc         @far
            jsr         ca_sel
            ldy         #0
@near:
            lda         (ca),y
            cmp         (cb),y
            bne         @differ
            iny
            cpy         sla
            beq         @aends
            cpy         slb
            bne         @near
            lda         #1                                  ; (b's the other's start)
            bra         @ordered
@aends:
            cpy         slb
            beq         @same0
@less:
            lda         #$FF
            bra         @ordered
@differ:
            bcc         @less
            lda         #1
            bra         @ordered
@same0:
            lda         #0
@ordered:
            sta         t4
            jmp         code_sel
@far:
            MOVW        t0, sla                             ; (t0: the bytes left of a, t0 + 2: of b)
            MOVW        t0 + 2, slb
@byte:
            lda         t0                                  ; (a at its end: below, or equal at b's)
            ora         t0 + 1
            beq         @aend
            lda         t0 + 2
            ora         t0 + 3
            beq         @above
            jsr         ca_sel
            jsr         ca_rd
            sta         t4 + 1
            jsr         cb_sel
            jsr         cb_rd
            cmp         t4 + 1
            beq         @same
            bcc         @above                              ; (b's byte below a's)
            bra         @below
@same:
            lda         t0
            bne         :+
            dec         t0 + 1
:
            dec         t0
            lda         t0 + 2
            bne         :+
            dec         t0 + 3
:
            dec         t0 + 2
            bra         @byte
@aend:
            lda         t0 + 2
            ora         t0 + 3
            beq         @equal
@below:
            lda         #$FF
            bra         @have
@above:
            lda         #1
            bra         @have
@equal:
            lda         #0
@have:
            sta         t4
            jmp         code_sel

; .A = t4 = a hash of the string at (vu): the same for equal ones
str_hash:
            jsr         str_get_b
            stz         t4
            lda         slb                                 ; (Of 256 or more: its length's low byte's worth)
            beq         @done
            MOVW        ca, sfb
            lda         sfb + 2
            sta         cal
            jsr         ca_sel
            ldy         #0
            lda         ca + 1
            cmp         #WIN_END - 2
            bcs         @far
@near:
            lda         (ca),y
            asl         t4
            adc         t4
            sta         t4
            iny
            cpy         slb
            bne         @near
            bra         @done
@far:                                                       ; (Perhaps past the bank's end)
            jsr         ca_rd
            asl         t4
            adc         t4
            sta         t4
            iny
            cpy         slb
            bne         @far
@done:
            lda         t4
            jmp         code_sel

; FIXLEN n16: the top string padded with spaces, or cut, to n characters
str_fixlen:
            ldy         #1
            lda         (ip),y
            sta         slb
            iny
            lda         (ip),y
            sta         slb + 1
str_fix:                                                    ; (To slb)
            jsr         top_vt
            jsr         str_get_a
            lda         sla                                 ; (Its length already: as it is)
            cmp         slb
            bne         :+
            lda         sla + 1
            cmp         slb + 1
            bne         :+
            rts
:
            lda         slb
            ldx         slb + 1
            jsr         heap_str
            jsr         top_vt
            jsr         str_get_a
            jsr         cb_after_len
            MOVW        ca, sfa
            lda         sfa + 2
            sta         cal
            MOVW        cn, slb                             ; (The less of the two copied, then spaces)
            lda         sla + 1
            cmp         slb + 1
            bne         :+
            lda         sla
            cmp         slb
:
            bcs         :+
            MOVW        cn, sla
:
            lda         slb                                 ; (The spaces: n less what's copied)
            sec
            sbc         cn
            sta         t0
            lda         slb + 1
            sbc         cn + 1
            sta         t0 + 1
            jsr         far_copy
            jsr         cb_sel
@pad:
            lda         t0
            ora         t0 + 1
            beq         @put
            lda         #' '
            jsr         cb_wr
            lda         t0
            bne         :+
            dec         t0 + 1
:
            dec         t0
            bra         @pad
@put:
            jsr         top_vt
            ldy         #1
            lda         hres
            sta         (vt),y
            iny
            lda         hres + 1
            sta         (vt),y
            iny
            lda         hres + 2
            sta         (vt),y
            jmp         code_sel

; ---- Arrays

; An array not made yet (the null VT_ARR at (vu): its byte 1 its elements' kind, LK_*) made as it's first used, with
; .A dimensions, each OPTION BASE's lowest to 10
arr_auto:
            sta         ad_n
            ldx         #0
            ldy         #0
@dim:
            lda         optbase
            sta         ad_dims,x
            stz         ad_dims + 1,x
            lda         #11
            sec
            sbc         optbase
            sta         ad_dims + 2,x
            stz         ad_dims + 3,x
            inx
            inx
            inx
            inx
            iny
            cpy         ad_n
            bcc         @dim
            ldy         #1
            lda         (vu),y
            sta         ad_kind
            lda         #1
            sta         ad_esize
            lda         #VT_ARR
            sta         ad_tag
            lda         ad_kind                             ; (An array of records: its type's values an element)
            cmp         #LK_REC
            bne         :+
            ldy         #4
            lda         (vu),y
            sta         ad_type
            tax
            lda         ty_n,x
            sta         ad_esize
:
            MOVW        ad_slot, vu
            ; (fall through)

; An array made: ad_n dimensions (ad_dims: each its lowest and count, 2 bytes each), ad_esize values an element,
; ad_kind its elements' kind (LK_NUM 0s, LK_STR ""), its VT_ARR put in the slot at ad_slot.  Past 64K: Out of memory
arr_make:
            lda         #1                                  ; (Its elements: the counts' product)
            sta         t0
            stz         t0 + 1
            stz         ad_x
@dim:
            lda         t0
            sta         t4
            lda         t0 + 1
            sta         t4 + 1
            ldx         ad_x
            lda         ad_dims + 2,x
            sta         t4 + 2
            lda         ad_dims + 3,x
            sta         t4 + 3
            jsr         mul_t4
            bcc         @lb902
            jmp         @big
@lb902:
            sta         t0
            stx         t0 + 1
            lda         ad_x                                ; (The next dimension's)
            clc
            adc         #4
            sta         ad_x
            lda         ad_n
            asl         a
            asl         a
            cmp         ad_x
            beq         :+
            bcs         @dim
:
            MOVW        ad_count, t0
            lda         t0                                  ; (Bytes: 2 + 4n + 5 * esize * count)
            sta         t4
            lda         t0 + 1
            sta         t4 + 1
            lda         ad_esize
            sta         t4 + 2
            stz         t4 + 3
            jsr         mul_t4
            bcc         @lb901
            jmp         @big
@lb901:
            sta         t4
            stx         t4 + 1
            lda         #VAL_SIZE
            sta         t4 + 2
            stz         t4 + 3
            jsr         mul_t4
            bcc         @lb900
            jmp         @big
@lb900:
            sta         t0
            stx         t0 + 1
            lda         ad_n
            asl         a
            asl         a
            clc
            adc         #2
            adc         t0
            sta         t0
            bcc         :+
            inc         t0 + 1
            bne         @lb905
            jmp         @big
@lb905:
:
            lda         t0
            ldx         t0 + 1
            ldy         #KB_ARR
            jsr         heap_alloc
            jsr         cb_at_hres                          ; (Its dimensions)
            lda         ad_n
            jsr         cb_wr
            lda         ad_esize
            jsr         cb_wr
            lda         ad_n
            asl         a
            asl         a
            tax
            beq         @elem                               ; (A record's: none)
            ldy         #0
:
            lda         ad_dims,y
            jsr         cb_wr
            iny
            dex
            bne         :-
@elem:
            lda         ad_count                            ; (Its values: count * esize defaults)
            ora         ad_count + 1
            beq         @made
            lda         ad_kind                             ; (A record's: its type's kinds, each value's)
            cmp         #LK_REC
            beq         @rec
            ldx         ad_esize
:
            lda         ad_kind
            jsr         cb_default
            dex
            bne         :-
            bra         @dec
@rec:
            ldx         ad_type
            ldy         ty_off,x
            ldx         ad_esize
:
            lda         ty_kinds,y
            jsr         cb_default
            iny
            dex
            bne         :-
@dec:
            lda         ad_count
            bne         :+
            dec         ad_count + 1
:
            dec         ad_count
            bra         @elem
@made:
            MOVW        vu, ad_slot                         ; (The slot: its VT_ARR, or VT_REC; byte 4 as it was)
            lda         ad_tag
            sta         (vu)
            ldy         #1
            lda         hres
            sta         (vu),y
            iny
            lda         hres + 1
            sta         (vu),y
            iny
            lda         hres + 2
            sta         (vu),y
            jmp         code_sel
@big:
            lda         #ER_MEMORY
            ldx         #0
            jmp         b_error

; The default value of kind .A (LK_*) written at cursor B.  Keeps .X
cb_default:
            phx
            tax
            lda         dv_tag,x
            jsr         cb_wr
            lda         #0
            jsr         cb_wr
            jsr         cb_wr
            lda         dv_bank,x
            jsr         cb_wr
            lda         #0
            jsr         cb_wr
            plx
            rts
dv_tag:     .byte       VT_INT, VT_STR, VT_ARR, VT_REC
dv_bank:    .byte       0, NOBANK, NOBANK, NOBANK

; .A/.X = t4/t4+1 * t4+2/t4+3 (16 bits); C = 1 past them
mul_t4:
            lda         #0
            sta         t0 + 2
            sta         t0 + 3
            ldy         #16
@bit:
            asl         t0 + 2
            rol         t0 + 3
            bcs         @over
            asl         t4
            rol         t4 + 1
            bcc         :+
            clc
            lda         t0 + 2
            adc         t4 + 2
            sta         t0 + 2
            lda         t0 + 3
            adc         t4 + 3
            sta         t0 + 3
            bcs         @over
:
            dey
            bne         @bit
            lda         t0 + 2
            ldx         t0 + 3
            clc
            rts
@over:
            sec
            rts

; ---- The fifth bank's statements (fn.inc: ST_B5 on)
st_disp5:
            tax
            jmp         (st_jt5,x)
st_jt5:
            .word       st_dim, st_erase, st_mids, st_rcopy, st_rswap
            .word       st_fswap, st_fixp, st_fixarg
.assert     * - st_jt5 = (ST_B6 - ST_B5) * 2, error, "st_jt5 and fn.inc's ST_B5 group differ"

; ST_DIM (DIM, REDIM): an array made in its variable.  The stack: each dimension's lowest (if it's given) and highest,
; the variable's VT_REF, then the info: byte 1 the dimensions (1 to 8) | the elements' kind << 4 (LK_NUM, LK_STR) |
; $40 PRESERVE | $80 REDIM; byte 2 the dimensions whose lowest is given (bit i: the ith, from 0); byte 3 OPTION BASE.
; DIM of one made already: Duplicate definition.  PRESERVE: the elements copied, in their order, as many as both have
st_dim:
            jsr         pop_vt                              ; (The info)
            ldy         #1
            lda         (vt),y
            sta         dm_info
            iny
            lda         (vt),y
            sta         dm_mask
            iny
            lda         (vt),y
            sta         dm_base
            iny
            lda         (vt),y
            sta         dm_type
            jsr         pop_vt                              ; (The variable: its slot)
            ldy         #1
            lda         (vt),y
            sta         ad_slot
            iny
            lda         (vt),y
            sta         ad_slot + 1
            lda         dm_info
            and         #$0F
            sta         ad_n
            dec         a                                   ; (Each dimension, the last first: .X 4 * its number)
            asl         a
            asl         a
            tax
@dim:
            phx
            jsr         pop_s16                             ; (Its highest, biased)
            plx
            lda         t0
            sta         dm_hi
            lda         t0 + 1
            sta         dm_hi + 1
            txa                                             ; (Its lowest: given, or OPTION BASE's)
            lsr         a
            lsr         a
            tay
            lda         dm_mask
            and         bit_of5,y
            beq         @base
            phx
            jsr         pop_s16
            plx
            bra         @lo
@base:
            lda         dm_base
            sta         t0
            lda         #$80
            sta         t0 + 1
@lo:
            lda         t0
            sta         ad_dims,x
            lda         t0 + 1
            eor         #$80
            sta         ad_dims + 1,x
            sec                                             ; (Its count: highest - lowest + 1)
            lda         dm_hi
            sbc         t0
            sta         ad_dims + 2,x
            lda         dm_hi + 1
            sbc         t0 + 1
            sta         ad_dims + 3,x
            bcc         @bad
            inc         ad_dims + 2,x
            bne         :+
            inc         ad_dims + 3,x
            beq         @bad
:
            dex
            dex
            dex
            dex
            bpl         @dim
            MOVW        vu, ad_slot                         ; (Made already?)
            ldy         #3
            lda         (vu),y
            cmp         #NOBANK
            beq         @make
            bit         dm_info
            bmi         :+
            lda         #ER_DUP
            ldx         #0
            jmp         b_error
:
            bvs         @preserve
@make:
            jsr         dm_kind
            jmp         arr_make
@bad:
            lda         #ER_SUBSCRIPT
            ldx         #0
            jmp         b_error
@preserve:
            ldy         #VAL_SIZE - 1                       ; (The old one kept on the stack while the new is made:
:                                                           ;   the collector may move it)
            lda         (vu),y
            sta         (vsp),y
            dey
            bpl         :-
            jsr         vsp_up
            jsr         dm_kind
            jsr         arr_make
            jsr         top_vt                              ; (The old one's values: cursor A, their count)
            MOVW        vu, vt
            jsr         arr_vals
            MOVW        dm_cnt, t4
            lda         ca
            sta         dm_ca
            lda         ca + 1
            sta         dm_ca + 1
            lda         cal
            sta         dm_ca + 2
            MOVW        vu, ad_slot                         ; (The new one's: cursor B)
            jsr         arr_vals
            lda         ca
            sta         cb
            lda         ca + 1
            sta         cb + 1
            lda         cal
            sta         cbl
            lda         dm_ca
            sta         ca
            lda         dm_ca + 1
            sta         ca + 1
            lda         dm_ca + 2
            sta         cal
            lda         t4 + 1                              ; (The fewer: 5 bytes each)
            cmp         dm_cnt + 1
            bne         :+
            lda         t4
            cmp         dm_cnt
:
            bcc         :+
            MOVW        t4, dm_cnt
:
            lda         t4
            sta         cn
            lda         t4 + 1
            sta         cn + 1
            asl         cn
            rol         cn + 1
            asl         cn
            rol         cn + 1
            clc
            lda         cn
            adc         t4
            sta         cn
            lda         cn + 1
            adc         t4 + 1
            sta         cn + 1
            jsr         far_copy
            jsr         pop_vt
            jmp         code_sel

; The elements' kind (dm_info's) and size (a value each), for arr_make
dm_kind:
            lda         dm_info
            lsr         a
            lsr         a
            lsr         a
            lsr         a
            and         #3
            sta         ad_kind
            lda         #1
            sta         ad_esize
            lda         #VT_ARR
            sta         ad_tag
            lda         ad_kind                             ; (Records: their type's values an element)
            cmp         #LK_REC
            bne         :+
            lda         dm_type
            sta         ad_type
            tax
            lda         ty_n,x
            sta         ad_esize
:
            rts

; Cursor A at the first value of the array at (vu) (a VT_ARR, made), t4 its values' count
arr_vals:
            ldy         #1
            lda         (vu),y
            sta         ca
            iny
            lda         (vu),y
            sta         ca + 1
            iny
            lda         (vu),y
            sta         cal
            jsr         ca_sel
            jsr         ca_rd                               ; (Its dimensions; an element's values)
            sta         dm_n
            jsr         ca_rd
            sta         t4
            stz         t4 + 1
:
            jsr         ca_rd                               ; (Each dimension: its lowest, its count)
            jsr         ca_rd
            jsr         ca_rd
            sta         t4 + 2
            jsr         ca_rd
            sta         t4 + 3
            jsr         mul_t4
            sta         t4
            stx         t4 + 1
            dec         dm_n
            bne         :-
            rts

; t0 = the integer taken off the stack, biased (+ 32768), from -32768 to 32767: else Subscript out of range
pop_s16:
            jsr         pop_int16
            ldy         #4                                  ; (Its sign: bit 15's)
            lda         (vt),y
            eor         t0 + 1
            bmi         @bad
            lda         t0 + 1
            eor         #$80
            sta         t0 + 1
            rts
@bad:
            lda         #ER_SUBSCRIPT
            ldx         #0
            jmp         b_error
bit_of5:    .byte       $01, $02, $04, $08, $10, $20, $40, $80

; ST_ERASE: the array in the variable (the VT_REF under its elements' kind) dropped: not made, as before its DIM
st_erase:
            jsr         pop_vt                              ; (The kind)
            ldy         #1
            lda         (vt),y
            pha
            jsr         pop_vt
            ldy         #1
            lda         (vt),y
            sta         vu
            iny
            lda         (vt),y
            sta         vu + 1
            lda         #VT_ARR
            sta         (vu)
            pla
            ldy         #1
            sta         (vu),y
            iny
            lda         #0
            sta         (vu),y
            iny
            lda         #NOBANK
            sta         (vu),y
            rts

; ST_MIDS: MID$(v$, start [, len]) = new$.  The stack: v$'s place (VT_REF, VT_LOC), start, len (below 0: all), new$.
; v$ made a copy of itself with new$'s bytes from start on, as many as len, new$'s and v$'s room past start allow (its
; length the same: a string's never changed in place, another may share it).  start not in v$: Illegal function call
st_mids:
            lda         #3                                  ; (Its start: 1 on)
            jsr         ms_int
            lda         t0
            ora         t0 + 1
            bne         @lb904
            jmp         @bad
@lb904:
            MOVW        ms_s, t0
            lda         #2
            jsr         ms_int
            MOVW        ms_n, t0
            lda         #1                                  ; (new$'s length)
            jsr         ms_depth
            jsr         str_get_a
            MOVW        ms_b, sla
            jsr         ms_old                              ; (v$'s)
            MOVW        ms_l, sla
            lda         ms_l                                ; (start past its end: Illegal function call)
            cmp         ms_s
            lda         ms_l + 1
            sbc         ms_s + 1
            bcs         @lb903
            jmp         @bad
@lb903:
            sec                                             ; (The count: its room from start ...
            lda         ms_l
            sbc         ms_s
            sta         t4
            lda         ms_l + 1
            sbc         ms_s + 1
            sta         t4 + 1
            inc         t4
            bne         :+
            inc         t4 + 1
:
            jsr         ms_min
            MOVW        t4, ms_b                            ;   new$'s length, len)
            jsr         ms_min
            lda         ms_n
            ora         ms_n + 1
            beq         @done
            lda         ms_l                                ; (The copy: v$'s bytes)
            ldx         ms_l + 1
            jsr         heap_str
            jsr         ms_old                              ; (Again: the collector may have moved it)
            MOVW        cn, ms_l
            jsr         far_copy
            jsr         cb_at_hres                          ; (Then new$'s, from start)
            clc
            lda         ms_s
            adc         #1
            pha
            lda         ms_s + 1
            adc         #0
            tax
            pla
            jsr         cb_plus5
            lda         #1
            jsr         ms_depth
            jsr         str_get_a
            MOVW        cn, ms_n
            jsr         far_copy
            lda         #VT_STR                             ; (v$ the copy)
            sta         sw_v
            lda         hres
            sta         sw_v + 1
            lda         hres + 1
            sta         sw_v + 2
            lda         hres + 2
            sta         sw_v + 3
            lda         #4
            jsr         ms_depth
            MOVW        vu, vt
            ldx         #0
            FARN        1, place_out
@done:
            sec                                             ; (Its four values off)
            lda         vsp
            sbc         #4 * VAL_SIZE
            sta         vsp
            bcs         :+
            dec         vsp + 1
:
            rts
@bad:
            lda         #ER_FUNC
            ldx         #0
            jmp         b_error

; ms_n = the fewer of ms_n and t4
ms_min:
            lda         t4
            cmp         ms_n
            lda         t4 + 1
            sbc         ms_n + 1
            bcs         :+
            MOVW        ms_n, t4
:
            rts

; vt = the value .A (1-4) below the stack's top
ms_depth:
            tax
            lda         #0
:
            clc
            adc         #VAL_SIZE
            dex
            bne         :-
            sta         t4
            sec
            lda         vsp
            sbc         t4
            sta         vt
            lda         vsp + 1
            sbc         #0
            sta         vt + 1
            rts

; t0 = the integer .A (1-4) below the top: 0 to 65535 (below 0, or past it: 65535)
ms_int:
            jsr         ms_depth
            lda         (vt)
            beq         :+
            FARN        4, num_to_int
:
            ldy         #1
            lda         (vt),y
            sta         t0
            iny
            lda         (vt),y
            sta         t0 + 1
            ldy         #3
            lda         (vt),y
            iny
            ora         (vt),y
            beq         :+
            lda         #$FF
            sta         t0
            sta         t0 + 1
:
            rts

; sw_v = v$'s value (the place 4 below the top), its length sla and bytes cursor A's (str_get_a's)
ms_old:
            lda         #4
            jsr         ms_depth
            MOVW        vu, vt
            ldx         #0
            FARN        1, place_in
            LDW         vt, sw_v
            lda         (vt)
            cmp         #VT_STR
            beq         :+
            lda         #ER_TYPE
            ldx         #0
            jmp         b_error
:
            jmp         str_get_a

; Cursor B on past .A/.X bytes (into the banks after: selected)
cb_plus5:
            clc
            adc         cb
            sta         cb
            txa
            adc         cb + 1
@wrap:
            cmp         #WIN_END
            bcc         :+
            sbc         #WIN_END - WIN
            inc         cbl
            bra         @wrap
:
            sta         cb + 1
            jmp         cb_sel

; ---- Records

; The record whose slot is at (vu) (a VT_REC not made yet: its type in byte 4) made: a block of its type's values
; (their defaults), as an array's of one element with no dimensions; its VT_REC in the slot
rec_make:
            ldy         #4
            lda         (vu),y
            sta         ad_type
            tax
            lda         ty_n,x
            sta         ad_esize
            stz         ad_n
            lda         #1                                  ; (One element)
            sta         ad_dims + 2
            stz         ad_dims + 3
            lda         #LK_REC
            sta         ad_kind
            lda         #VT_REC
            sta         ad_tag
            MOVW        ad_slot, vu
            jmp         arr_make

; ST_RCOPY: a record's values (their count taken off first) copied from the source's place (on top: a record
; variable's VT_REF, or an element's VT_LOC) to the destination's (under it); each made first if it isn't yet
st_rcopy:
            jsr         pop_int16                           ; (Its values' count, the offsets)
            lda         t0
            sta         rc_n
            jsr         pop_int16
            lda         t0
            sta         rc_so
            jsr         pop_int16
            lda         t0
            sta         rc_do
            lda         #1
            jsr         rc_make
            lda         #2
            jsr         rc_make
            lda         #1                                  ; (The source's first value: kept)
            jsr         rc_ca
            lda         rc_so
            jsr         rc_adv
            lda         ca
            sta         rc_s
            lda         ca + 1
            sta         rc_s + 1
            lda         cal
            sta         rc_s + 2
            lda         #2                                  ; (The destination's: cursor B)
            jsr         rc_ca
            lda         rc_do
            jsr         rc_adv
            MOVW        cb, ca
            lda         cal
            sta         cbl
            lda         rc_s
            sta         ca
            lda         rc_s + 1
            sta         ca + 1
            lda         rc_s + 2
            sta         cal
            lda         rc_n
            jsr         rc_k5
            jsr         far_copy
            jsr         pop_vt
            jmp         pop_vt

; ST_RSWAP: two records' values (their count taken off first) exchanged where they are, a byte at a time (one with itself:
; as it was), the places as ST_RCOPY's.  Each made first if it isn't yet, and both found before a byte's changed
st_rswap:
            jsr         pop_int16                           ; (Their values' count)
            lda         t0
            sta         rc_n
            lda         #1
            jsr         rc_make
            lda         #2
            jsr         rc_make
            lda         #1                                  ; (One's first value: cursor B; the other's: cursor A)
            jsr         rc_ca
            MOVW        cb, ca
            lda         cal
            sta         cbl
            lda         #2
            jsr         rc_ca
            lda         rc_n
            jsr         rc_k5
@byte:
            lda         cn
            ora         cn + 1
            beq         @done
            jsr         ca_sel
            lda         (ca)
            tay
            jsr         cb_sel
            lda         (cb)
            pha
            tya
            sta         (cb)
            jsr         ca_sel
            pla
            sta         (ca)
            inc         ca                                  ; (Both on, into the banks after: selected only for a byte
            bne         :+                                  ;   that's there)
            inc         ca + 1
            lda         ca + 1
            cmp         #WIN_END
            bne         :+
            lda         #WIN
            sta         ca + 1
            inc         cal
:
            inc         cb
            bne         :+
            inc         cb + 1
            lda         cb + 1
            cmp         #WIN_END
            bne         :+
            lda         #WIN
            sta         cb + 1
            inc         cbl
:
            lda         cn
            bne         :+
            dec         cn + 1
:
            dec         cn
            bra         @byte
@done:
            jsr         code_sel
            jsr         pop_vt
            jmp         pop_vt

; ---- Fixed-length strings, where they are

; ST_FSWAP: two strings exchanged, one of them (or each) of a fixed length: their places, their lengths (0: not fixed).
; Each is made its own length (a field's or an element's is "" till it's written), then the other's, before either's stored
st_fswap:
            jsr         pop_int16
            MOVW        fs_b, t0
            jsr         pop_int16
            MOVW        fs_a, t0
            lda         #2                                  ; (The first's value ...
            jsr         fs_get
            jsr         fs_fixa
            jsr         fs_fixb
            lda         #2                                  ;   the second's: its place is that deep now too)
            jsr         fs_get
            jsr         fs_fixb
            jsr         fs_fixa
            lda         #2
            ldx         #3
            jsr         fs_put
            lda         #1
            ldx         #4
            jsr         fs_put
            jsr         pop_vt
            jsr         pop_vt
            jsr         pop_vt
            jmp         pop_vt

; The top string made fs_a's length, or fs_b's (0: as it is)
fs_fixa:
            MOVW        slb, fs_a
            bra         fs_fix
fs_fixb:
            MOVW        slb, fs_b
fs_fix:
            lda         slb
            ora         slb + 1
            beq         :+
            jmp         str_fix
:
            rts

; ST_FIXP: the string at the place under its length (which is taken off) made that long, there
st_fixp:
            jsr         pop_int16
            MOVW        slb, t0
            lda         #1
            jsr         fs_get
            jsr         str_fix
            lda         #1
            ldx         #2
            jsr         fs_put
            jmp         pop_vt

; ST_FIXARG: a call's argument that's a fixed-length string's, after the call: what it is now made its length.  Its length
; and its depth are taken off, then it's that deep: its variable's VT_REF, or an element's or a field's value (WBK's next)
st_fixarg:
            jsr         pop_int16
            lda         t0
            pha
            jsr         pop_int16
            MOVW        slb, t0
            pla
            jsr         ms_depth
            lda         (vt)
            cmp         #VT_REF
            bne         :+
            ldy         #1
            lda         (vt),y
            tax
            iny
            lda         (vt),y
            sta         vt + 1
            stx         vt
:
            MOVW        fs_p, vt
            ldy         #VAL_SIZE - 1
:
            lda         (vt),y
            sta         (vsp),y
            dey
            bpl         :-
            jsr         vsp_up
            jsr         str_fix
            jsr         top_vt
            MOVW        vu, fs_p
            ldy         #VAL_SIZE - 1
:
            lda         (vt),y
            sta         (vu),y
            dey
            bpl         :-
            jmp         pop_vt

; The value at the place .A below the top, pushed
fs_get:
            jsr         ms_depth
            MOVW        vu, vt
            ldx         #0
            FARN        1, place_in
            ldy         #VAL_SIZE - 1
:
            lda         sw_v,y
            sta         (vsp),y
            dey
            bpl         :-
            jmp         vsp_up

; The value .A below the top put at the place .X below it
fs_put:
            phx
            jsr         ms_depth
            ldy         #VAL_SIZE - 1
:
            lda         (vt),y
            sta         sw_v,y
            dey
            bpl         :-
            pla
            jsr         ms_depth
            MOVW        vu, vt
            ldx         #0
            FARN        1, place_out
            rts

; Cursor A on by .A values (5 bytes each), into the banks after past the window's end
rc_adv:
            sta         rc_t
            stz         rc_t + 1
            asl         a
            rol         rc_t + 1
            asl         a
            rol         rc_t + 1
            clc
            adc         rc_t
            sta         rc_t
            lda         rc_t + 1
            adc         #0
            sta         rc_t + 1
            clc
            lda         rc_t
            adc         ca
            sta         ca
            lda         rc_t + 1
            adc         ca + 1
@wrap:
            cmp         #WIN_END
            bcc         :+
            sbc         #WIN_END - WIN
            inc         cal
            bra         @wrap
:
            sta         ca + 1
            rts

; cn = 5 * .A (its values' bytes)
rc_k5:
            sta         cn
            stz         cn + 1
            asl         a
            rol         cn + 1
            asl         a
            rol         cn + 1
            clc
            adc         cn
            sta         cn
            bcc         :+
            inc         cn + 1
:
            rts

; The place .A below the top: a record variable's VT_REF's record made if it isn't yet
rc_make:
            jsr         ms_depth
            lda         (vt)
            cmp         #VT_LOC
            beq         @done
            ldy         #1
            lda         (vt),y
            sta         vu
            iny
            lda         (vt),y
            sta         vu + 1
            lda         (vu)                                ; (A parameter's element: there already)
            cmp         #VT_LOC
            beq         @done
            ldy         #3
            lda         (vu),y
            cmp         #NOBANK
            bne         @done
            jsr         rec_make
@done:
            rts

; Cursor A at the first value of the place .A below the top
rc_ca:
            jsr         ms_depth
            lda         (vt)
            cmp         #VT_LOC
            bne         @ref
            MOVW        vu, vt
@loc:
            FARN        1, loc_ca
            bcc         :+
            lda         #ER_SUBSCRIPT
            ldx         #0
            jmp         b_error
:
            rts
@ref:
            ldy         #1                                  ; (Its slot's VT_REC: its block, past its header; a
            lda         (vt),y                              ;   parameter's element's place: there)
            sta         vu
            iny
            lda         (vt),y
            sta         vu + 1
            lda         (vu)
            cmp         #VT_LOC
            beq         @loc
            ldy         #1
            lda         (vu),y
            sta         ca
            iny
            lda         (vu),y
            sta         ca + 1
            iny
            lda         (vu),y
            sta         cal
            lda         #2
            ldx         #0
            jsr         ca_plus5
            jmp         ca_sel

; ---- The fifth bank's functions (fn.inc: F_B5 on)
fn_disp5:
            tax
            jmp         (fn_jt5,x)

rt_todo5:
            lda         #73
            ldx         #0
            jmp         b_error
