; ****************************************************************************
; start.s - the C library in the paged ROM (docs/design/plans/CLIB.md): its module's header, the head of its table, and
; its start and end in a program's task.  tools/romlib.js links it with the library's parts that a system's clib.def
; names (HydraOS's: hydra-os/sdk/c/clib.def), and makes the table's entries, which come after this one's TABLE.
;   A C program finds the module by its name, sets its own paged ROM bank register ($01) to the module's bank, and leaves
; it there (crt0.s): the library's functions are then at the addresses in the table, called with a jsr.  What it calls
; first and last is at the table's head, at addresses that never change:
;   $A030   clib_start   IN: r0 = its arguments (TASK_ARGS), r1 = where its heap starts, r2 = its C stack's size,
;                        r3 = its _exit; sp = its C stack's top.  The library's RAM is cleared and set, and its
;                        constructors run: argc and argv made (on the C stack), the heap's end found.  OUT: argc and
;                        argv pushed, for main
;   $A033   clib_end     IN: .A = the exit status's low byte.  The library's destructors run (atexit's functions, the
;                        files' buffers written), and the task ends, with the status and hy_exits's message
;   $A036   (a word)     How many entries the table has
;   $A038   __hextab     The hex digits, 16 bytes, in place of cc65's _hextab.o: parts outside the ROM read them too
;   $A048   the entries, a jmp each
; Its variables are in the program's RAM, at $7C00-$7EFF (clib.cfg).  Those with a set address (clib.def's ram) come
; first in DATA and first in BSS: these below, then the parts' that have one.

            .include    "hydra.inc"
            .include    "hyx2.inc"
            .include    "zeropage.inc"

            HYX2_LIBRARY "clib", "HEADER", "ROM"

            .export     __clib_bank, __argc, __argv, __hy_exitmsg
            .export     __hy_args, _exit, __hextab          ; (The library's own, and the table's)
            .export     __clib_condes                       ; (An entry, for crt0.s)
            .import     initlib, donelib, condes, pushax, ___heaporg, ___heapptr, ___heapend
            .import     __DATA_LOAD__, __DATA_RUN__, __DATA_SIZE__
            .import     __CLIB_COUNT__                      ; (The entries: romlib.js's)

            .segment    "TABLE"
            jmp         clib_start
            jmp         clib_end
            .word       __CLIB_COUNT__
__hextab:   .byte       "0123456789ABCDEF"                  ; (Capitals, as cc65's: printf makes %x's of them)

            .data
__clib_bank: .byte      0                                   ; The module's bank
__argc:     .word       0                                   ; main's (mainargs.s fills them)
__argv:     .word       0
__hy_exitmsg: .word     0                                   ; The program's exit message (hy_exits), or 0
__hy_args:  .word       0                                   ; Its arguments, as its task has them
exitvec:    .word       0                                   ; Its _exit

            .code

RAM         = __DATA_RUN__                                  ; (DATA's first: clib.cfg's $7C00)
RAM_PAGES   = 3

clib_start:
            ldx         #0                                  ; Its RAM cleared, all of it (DATA, BSS and what's free)
@clear:
            .repeat     RAM_PAGES, I
            stz         RAM + I * 256,x
            .endrepeat
            inx
            bne         @clear
            .assert     __DATA_SIZE__ > 0 && __DATA_SIZE__ < 256, lderror, "clib's DATA: 255 bytes at most"
@data:                                                      ; DATA's first values (X = 0)
            lda         __DATA_LOAD__,x
            sta         RAM,x
            inx
            cpx         #<__DATA_SIZE__
            bne         @data
            lda         $01                                 ; What the program gives
            sta         __clib_bank
            lda         r0
            sta         __hy_args
            lda         r0 + 1
            sta         __hy_args + 1
            lda         r1
            sta         ___heaporg
            sta         ___heapptr
            lda         r1 + 1
            sta         ___heaporg + 1
            sta         ___heapptr + 1
            lda         r3
            sta         exitvec
            lda         r3 + 1
            sta         exitvec + 1
            lda         r2 + 1                              ; (The constructors may change r2)
            pha
            lda         r2
            pha
            jsr         initlib
            pla
            sta         tmp1
            pla
            sta         tmp2
            sec                                             ; The heap's end: the C stack's room below where it is
            lda         sp                                  ;   now (cc65's own, just run, took __STACKSIZE__ as the
            sbc         tmp1                                ;   library was linked with it, not the program's)
            sta         ___heapend
            lda         sp + 1
            sbc         tmp2
            sta         ___heapend + 1
            lda         __argc                              ; main's (int argc, char* argv[])
            ldx         __argc + 1
            jsr         pushax
            lda         __argv
            ldx         __argv + 1
            jmp         pushax

clib_end:
            pha
            jsr         donelib
            lda         __hy_exitmsg
            sta         r0
            lda         __hy_exitmsg + 1
            sta         r0 + 1
            pla
            jmp         EXITS

; A table of a program's own constructors or destructors run (condes, whose code is in the library's DATA).  IN: .A/.X =
; the table, .Y = its bytes (0: none)
__clib_condes:
            cpy         #0
            beq         @none
            jmp         condes
@none:
            rts

; void __fastcall__ _exit (int status): the program's own, for the library's parts that end it (exit, abort)
_exit:
            jmp         (exitvec)
