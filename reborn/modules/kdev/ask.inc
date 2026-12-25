; ****************************************************************************
; ask.inc - #q, at /dev/ask: files whose questions a program answers (docs/design/plans/SEAL.md), in kdev (kdevx.inc has it in
; a scope of its own)
;   /new     opened, and written once: the name of a file (1 to 15 characters), which is there till this is closed (or the
;            program ends).  Read then: a question, to its end (0 bytes); written: its answer; read again: that was all of it,
;            and the next question.  With none yet, a read waits, as a pipe's does
;   /NAME    that file: what's written to it is a question, what's read, once it's all written, the answer (from its start: a
;            reader that wrote goes back there, SEEK).  Read without a write, the empty question.  Written after its answer:
;            another question.  Each open of it is a reader of its own
; A question, or an answer, is ASK_MAX bytes at most (E_TOOBIG), in a bank of kdev's: the answer where the question was.  So
; nobody waits for a slow reader: neither the program, nor the other readers, answered in the order they asked.  A reader that
; goes takes its question with it (the program reads its end, and what it writes is gone); if the program does, its readers
; have E_PIPE, but for those already answered.

AP_N            = 8                                         ; Programs' names at most ...
AP_NAME         = ::SRV_DNAME_MAX + 1                       ;   and a name's bytes
AK_N            = 8                                         ; Readers at most (a bank each)
ASK_MAX         = $2000

AP_NONE         = $FF                                       ; ap_cur: no question taken ...
AP_CUT          = $FE                                       ;   its reader's gone, its end not read yet ...
AP_LOST         = $FD                                       ;   or read: what's answered is nobody's
AK_FREE         = 0                                         ; ak_st: a reader's question is being written ...
AK_ASKING       = 1
AK_ASKED        = 2                                         ;   waits for the program ...
AK_TAKEN        = 3                                         ;   is being read by it ...
AK_READ         = 4                                         ;   has been; its answer's being written ...
AK_ANSWER       = 5
AK_DONE         = 6                                         ;   and all there
AK_GONE         = 7                                         ; (The program ended first)

.bss
ap_refs:    .res        AP_N                                ; Each program's: its fids (0: free) ...
ap_cur:     .res        AP_N                                ;   the reader whose question it has (AP_*: none) ...
ap_name:    .res        AP_N * AP_NAME                      ;   and its file's name (empty: none yet)
ak_st:      .res        AK_N                                ; Each reader: AK_* ...
ak_refs:    .res        AK_N                                ;   its fids ...
ak_post:    .res        AK_N                                ;   its program ($80 on: which has ended) ...
ak_bank:    .res        AK_N                                ;   its bank: the question, then the answer ...
ak_lenl:    .res        AK_N                                ;   how long it is ...
ak_lenh:    .res        AK_N
ak_posl:    .res        AK_N                                ;   how much of the question the program has read ...
ak_posh:    .res        AK_N
ak_seq:     .res        AK_N                                ;   and its place among those that wait
ak_last:    .res        1

.code
; Kdev's init's: no names, no readers
init:
            ldx         #AP_N - 1
:
            stz         ap_refs,X
            stz         ak_st,X
            dex
            bpl         :-
            rts

; ---- The directory: the names there are
names:
            cmp         #DYN_FIND
            beq         n_find
            cmp         #DYN_IDNAME
            beq         n_idname
            ldx         #0                                  ; DYN_NAME: the srv_k-th
            ldy         z:srv_k
@post:
            jsr         named
            beq         @next
            dey
            bmi         this
@next:
            inx
            cpx         #AP_N
            bcc         @post
            rts                                             ; (C = 1)

n_idname:                                                    ; .X: a program's, or $80 + a reader (an open file's)
            txa
            bpl         this
            and         #$7F
            tax
            lda         ak_post,X
            and         #$7F
            tax
; Name .X into srv_dname.  OUT: .A = .X, C = 0
this:
            jsr         name_at
            ldy         #AP_NAME - 1
:
            lda         (pt),Y
            sta         srv_dname,Y
            dey
            bpl         :-
            txa
            clc
            rts

n_find:                                                      ; The name at srv_p (to a / or its end)
            MOVR        sgp, z:srv_p
            jsr         find
            bcs         :+
            txa
            rts
:
            lda         #E_NOENT
            rts

; Z = 0: name .X is there.  pt = it.  Keeps .X, .Y
named:
            jsr         name_at
            lda         ap_refs,X
            beq         :+
            lda         (pt)
:
            rts

; pt = name .X's place.  Keeps .X, .Y
name_at:
            txa
            asl
            asl
            asl
            asl
            clc
            adc         #<ap_name
            sta         pt
            lda         #>ap_name
            adc         #0
            sta         pt + 1
            rts

; The name at sgp (to a / or its end): .X = which; or C = 1
find:
            ldx         #0
@post:
            jsr         named
            beq         @next
            ldy         #0
@byte:
            lda         (sgp),Y
            cmp         #'/'
            bne         :+
            lda         #0
:
            cmp         (pt),Y
            bne         @next
            iny
            cmp         #0
            bne         @byte
            clc
            rts
@next:
            inx
            cpx         #AP_N
            bcc         @post
            rts

; ---- /new: the program's end (a fid's aux: which)
h_new:
            cmp         #R_OPEN
            beq         @open
            pha
            lda         srv_fid_aux,X
            sta         pend
            tax
            pla
            cmp         #R_READ
            bne         :+
            jmp         take
:
            cmp         #R_WRITE
            bne         :+
            jmp         answer
:
            cmp         #R_CLUNK
            beq         @clunk
            inc         ap_refs,X                           ; (R_DUP)
            clc
            rts

@open:
            ldy         #AP_N - 1
:
            lda         ap_refs,Y
            beq         :+
            dey
            bpl         :-
            lda         #E_NOMEM
            sec
            rts
:
            tya
            sta         srv_fid_aux,X
            tax
            inc         ap_refs,X
            lda         #AP_NONE
            sta         ap_cur,X
            jsr         name_at
            lda         #0
            sta         (pt)
            clc
            rts

@clunk:                                                     ; Its last: its readers' questions with it
            dec         ap_refs,X
            bne         @done
            ldx         #AK_N - 1
@reader:
            lda         ak_post,X
            cmp         pend
            bne         @next
            ora         #$80
            sta         ak_post,X
            lda         ak_st,X
            beq         @next
            cmp         #AK_DONE                            ; (An answer that's all there can be read still)
            beq         @next
            lda         #AK_GONE
            sta         ak_st,X
@next:
            dex
            bpl         @reader
            inc         TASK_EVENT                          ; (Those that wait look again)
@done:
            clc
            rts

; A write: the name, the first; then the answer's bytes, to the reader whose question was read
answer:
            jsr         name_at
            lda         (pt)
            beq         a_name
            ldy         ap_cur,X
            bmi         @nobody
            tya
            tax
            lda         ak_st,X
            cmp         #AK_ANSWER
            beq         :+
            jsr         empty                               ; (Its first: over the question)
            lda         #AK_ANSWER
            sta         ak_st,X
:
            inc         TASK_EVENT                          ; (Its reader can have this much)
            jmp         put
@nobody:
            cpy         #AP_NONE
            beq         a_inval
            lda         #AP_LOST                            ; (Taken, and gone)
            sta         ap_cur,X
a_all:
            MOVR        TASK_INBOX + RQ_DONE, TASK_INBOX + RQ_COUNT
            clc
            rts
a_name:
            lda         TASK_INBOX + RQ_COUNT + 1
            bne         a_inval
            lda         TASK_INBOX + RQ_COUNT
            beq         a_inval
            cmp         #AP_NAME + 1
            bcs         a_inval
            sta         r2
            stz         r2 + 1
            LDR         r0, chunk
            MOVR        r1, TASK_INBOX + RQ_BUF
            jsr         CLIENT_READ
            ldy         TASK_INBOX + RQ_COUNT
            lda         chunk - 1,Y                         ; (An LF at its end isn't its)
            cmp         #LF
            bne         :+
            dey
            beq         a_inval
:
            cpy         #AP_NAME
            bcs         a_inval
            lda         #0
            sta         chunk,Y
@byte:                                                      ; (No space, control character or /)
            dey
            bmi         a_good
            lda         chunk,Y
            cmp         #'!'
            bcc         a_inval
            cmp         #'/'
            bne         @byte
a_inval:
            lda         #E_INVAL
            sec
            rts
a_good:
            ldy         #3                                  ; (Nor new)
:
            lda         chunk,Y
            cmp         s_new,Y
            bne         :+
            dey
            bpl         :-
            bra         a_exist
:
            LDR         sgp, chunk
            jsr         find
            bcc         a_exist
            ldx         pend
            jsr         name_at
            ldy         #AP_NAME - 1
:
            lda         chunk,Y
            sta         (pt),Y
            dey
            bpl         :-
            jmp         a_all
a_exist:
            lda         #E_EXIST
            sec
            rts

; A read: the question's bytes, then its end; and once that's been read, the answer's done, and the next question's
take:
            jsr         name_at
            lda         (pt)
            bne         :+
            jmp         a_inval
:
            lda         ap_cur,X
            cmp         #AP_CUT
            bne         :+
            jmp         @cut
:
            bcs         @next                               ; (AP_NONE)
            cmp         #AP_LOST
            beq         @next
            tax
            lda         ak_st,X
            cmp         #AK_TAKEN
            bne         :+
            jmp         @give
:
            cmp         #AK_ANSWER
            beq         :+
            jsr         empty                               ; (Nothing was written: the empty answer)
:
            lda         #AK_DONE
            sta         ak_st,X
            inc         TASK_EVENT
@next:
            ldx         pend
            lda         #AP_NONE
            sta         ap_cur,X
            stz         pp                                  ; (pp: the oldest that waits, + 1)
            ldx         #AK_N - 1
@reader:
            lda         ak_st,X
            cmp         #AK_ASKED
            bne         @other
            lda         ak_post,X
            cmp         pend
            bne         @other
            ldy         pp
            beq         @first
            lda         ak_seq,X                            ; (Before that one?  They come round, 256 of them)
            sec
            sbc         ak_seq - 1,Y
            bpl         @other
@first:
            txa
            inc         a
            sta         pp
@other:
            dex
            bpl         @reader
            ldx         pp
            beq         again
            dex
            lda         #AK_TAKEN
            sta         ak_st,X
            stz         ak_posl,X
            stz         ak_posh,X
            txa
            ldy         pend
            sta         ap_cur,Y
@give:                                                      ; (From where it's been read to)
            ldy         ak_posl,X
            lda         ak_posh,X
            jsr         get
            bcs         @end
            lda         ak_posl,X
            adc         n
            sta         ak_posl,X
            lda         ak_posh,X
            adc         n + 1
            sta         ak_posh,X
            clc
            rts
@end:
            lda         #AK_READ
            sta         ak_st,X
            clc
            rts
@cut:
            dec         a                                   ; (AP_LOST)
            sta         ap_cur,X
none:                                                       ; (Nothing read: the end)
            stz         TASK_INBOX + RQ_DONE
            stz         TASK_INBOX + RQ_DONE + 1
            clc
            rts

again:
            lda         #E_AGAIN
            sec
            rts

; ---- A name's file: a reader's end (a fid's aux: $80 + which)
h_file:
            cmp         #R_OPEN
            beq         @open
            pha
            lda         srv_fid_aux,X
            and         #$7F
            tax
            pla
            cmp         #R_READ
            bne         :+
            jmp         read
:
            cmp         #R_WRITE
            bne         :+
            jmp         ask
:
            cmp         #R_CLUNK
            beq         @clunk
            inc         ak_refs,X                           ; (R_DUP)
            clc
            rts

@open:
            phx
            ldx         #AK_N - 1
:
            lda         ak_st,X
            beq         :+
            dex
            bpl         :-
            plx
            lda         #E_BUSY
            sec
            rts
:
            phx
            lda         #1
            jsr         BANKS_ALLOC
            plx
            ply                                             ; (.Y: the fid)
            bcs         @rts
            sta         ak_bank,X
            lda         srv_fid_aux,Y                       ; (Its file: as srvlib made it)
            sta         ak_post,X
            txa
            ora         #$80
            sta         srv_fid_aux,Y
            lda         #AK_ASKING
            sta         ak_st,X
            sta         ak_refs,X                           ; (1)
            jsr         empty
            clc
@rts:
            rts

@clunk:
            dec         ak_refs,X
            bne         @done
            ldy         ak_post,X                           ; Its last: if the program has its question, it's nobody's now
            bmi         @free
            txa
            cmp         ap_cur,Y
            bne         @free
            lda         ak_st,X
            cmp         #AK_TAKEN + 1
            lda         #AP_CUT                             ; (Being read still)
            bcc         :+
            dec         a                                   ; (AP_LOST)
:
            sta         ap_cur,Y
@free:
            stz         ak_st,X
            lda         ak_bank,X
            ldx         #1
            jsr         BANKS_FREE
@done:
            clc
            rts

; A write: the question's bytes; after its answer, another's
ask:
            lda         ak_post,X
            bmi         broken
            lda         ak_st,X
            cmp         #AK_ASKING
            beq         put
            cmp         #AK_DONE
            bne         @busy
            lda         #AK_ASKING
            sta         ak_st,X
            jsr         empty
            bra         put
@busy:
            lda         #E_BUSY
            sec
            rts

broken:
            lda         #E_PIPE
            sec
            rts

; A read: the question's asked, if it wasn't; its answer, as far as it's there
read:
            lda         ak_st,X
            cmp         #AK_GONE
            beq         broken
            cmp         #AK_ASKING
            bne         :+
            inc         ak_last
            lda         ak_last
            sta         ak_seq,X
            lda         #AK_ASKED
            sta         ak_st,X
            inc         TASK_EVENT                          ; (The program looks)
:
            cmp         #AK_ANSWER
            bcc         @again
            lda         TASK_INBOX + RQ_OFFSET + 2
            ora         TASK_INBOX + RQ_OFFSET + 3
            bne         :+
            ldy         TASK_INBOX + RQ_OFFSET
            lda         TASK_INBOX + RQ_OFFSET + 1
            jsr         get
            bcc         ok
:
            lda         ak_st,X                             ; (Past it: its end, if it's all there)
            cmp         #AK_DONE
            bne         @again
            jmp         none
@again:
            jmp         again
ok:
            clc
            rts

; ---- A reader's bank

; Reader .X's bytes: none.  Keeps .X, .Y
empty:
            stz         ak_lenl,X
            stz         ak_lenh,X
            rts

; The request's bytes after reader .X's
put:
            sec                                             ; (n: the room, or the request's count if that's less)
            lda         #<ASK_MAX
            sbc         ak_lenl,X
            sta         n
            lda         #>ASK_MAX
            sbc         ak_lenh,X
            sta         n + 1
            ora         n
            beq         @toobig
            ldy         ak_lenl,X
            lda         ak_lenh,X
            jsr         move
            jsr         CLIENT_READ
            jsr         moved
            lda         ak_lenl,X
            adc         n
            sta         ak_lenl,X
            lda         ak_lenh,X
            adc         n + 1
            sta         ak_lenh,X
            clc
            rts
@toobig:
            lda         #E_TOOBIG
            sec
            rts

; Reader .X's bytes from .Y, .A, to the client: n of them, C = 0; or C = 1: there are none (RQ_DONE 0)
get:
            sty         m
            sta         m + 1
            sec
            lda         ak_lenl,X
            sbc         m
            sta         n
            lda         ak_lenh,X
            sbc         m + 1
            sta         n + 1
            bcc         @none
            ora         n
            beq         @none
            lda         m + 1
            jsr         move
            jsr         CLIENT_WRITE
            jmp         moved
@none:
            jsr         none
            sec
            rts

; For CLIENT_READ and CLIENT_WRITE: n = the request's count, if that's less; r0 = reader .X's byte .Y, .A (its bank set), r1 the
; client's buffer, r2 = n
move:
            sty         r0
            ora         #$80
            sta         r0 + 1
            phx
            lda         ak_bank,X
            ldx         $00
            stx         left
            sta         $00
            plx
            stx         pp
            MOVR        m, n                                ; (least: n, m or the count)
            jsr         least
            MOVR        r1, TASK_INBOX + RQ_BUF
            MOVR        r2, n
            rts
; ... and after them: the bank back, .X, RQ_DONE.  C = 0
moved:
            lda         left
            sta         $00
            ldx         pp
            MOVR        TASK_INBOX + RQ_DONE, n
            clc
            rts

.rodata
s_new:      .byte       "new", 0
tree_ask:
            SRV_ENTRY   s_slash,   $FF, SK_DYN,  names,     SM_READ,            2     ; (Its children: entry 2)
            SRV_ENTRY   s_new,     0,   SK_DATA, h_new,     SM_READ | SM_WRITE, 0
            SRV_ENTRY   s_slash,   SE_TEMPLATE, SK_DATA, h_file, SM_READ | SM_WRITE, 0
            .word       0
