; ****************************************************************************
; bank.s - fm's quick parts: the bank at $8000 selected, an entry copied out of it, and two names compared.

            .export     _setbank, _entout, _ncmp
            .importzp   ptr1, ptr2, tmp1
            .import     popax

BANKREG         = $00           ; The task's RAM bank register
ENT             = 48            ; fm.c's struct ent

            .code

; void __fastcall__ setbank (unsigned char b)
; (hydra.h's hy_bank, but a call: cc65's optimizer can lose an index in hy_bank (a[i]))
_setbank:
            sta         BANKREG
            rts

; void __fastcall__ entout (void* to, const void* from): an entry copied, its bank selected
_entout:
            sta         ptr1
            stx         ptr1 + 1
            jsr         popax
            sta         ptr2
            stx         ptr2 + 1
            ldy         #ENT - 1
:
            lda         (ptr1),Y
            sta         (ptr2),Y
            dey
            bpl         :-
            rts

; signed char __fastcall__ ncmp (const char* a, const char* b): names, letters either case: < 0, 0 or > 0
_ncmp:
            sta         ptr2
            stx         ptr2 + 1
            jsr         popax
            sta         ptr1
            stx         ptr1 + 1
            ldy         #0
@next:
            lda         (ptr2),Y
            jsr         fold
            sta         tmp1
            lda         (ptr1),Y
            jsr         fold
            cmp         tmp1
            bne         @differ
            iny
            cmp         #0
            bne         @next
            tax                                             ; (The same: 0)
            rts
@differ:
            lda         #1
            ldx         #0
            bcs         :+
            lda         #$FF
            tax
:
            rts

fold:
            cmp         #'A'
            bcc         :+
            cmp         #'Z' + 1
            bcs         :+
            ora         #$20
:
            rts
