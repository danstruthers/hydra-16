; ****************************************************************************
; sysfile.s - the calls behind remove, rmdir and mkdir (cc65's code sets errno from what they return: 0, or the
; kernel's error code; rename's is sysrename.c).  Names are relative to the task's current directory unless they
; start with / (or are # names).

            .export     __sysremove, __sysrmdir, __sysmkdir
            .import     popax, addysp

            .include    "zeropage.inc"
            .include    "hydra.inc"

            .code

; unsigned char __fastcall__ _sysremove (const char* name): a file, or an empty directory (REMOVE)
__sysremove:
__sysrmdir:
            sta         r0
            stx         r0 + 1
            jsr         REMOVE
            bcs         done
ok:
            lda         #0
done:
            rts

; unsigned char _sysmkdir (const char* name, ...): a new directory (CREATE, DM_DIR), its mode left out
__sysmkdir:
            dey                                             ; (The name alone: the rest off the C stack)
            dey
            jsr         addysp
            jsr         popax
            sta         r0
            stx         r0 + 1
            lda         #O_READ
            ldx         #DM_DIR
            jsr         CREATE
            bcs         done
            jsr         CLOSE
            bcs         done
            bra         ok
