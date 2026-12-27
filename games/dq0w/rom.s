; ****************************************************************************
; rom.s - (dq0w) the world's code in the paged ROM (A1, 2026-12-08: games/dq0/OPEN.md's A1, game code in the paged ROM,
; tried for one module): its module's header (a library's, HT_LIBRARY, as modules/dq0lib's: the build puts the link's
; %O.rom, dq0w.cfg's ROM area, in the paged ROM, build.js's gameRoms), named dq0wrom.  The world finds it as it starts
; (../dq0/dq0lib.inc's ROM_NAME: U36's list, its bank at $A000-$DFFF for the task's life) and calls its code (ROMCODE) as
; it calls the main RAM's, by jsr; code only.  No RAM of its own: its data and BSS the task's.

            .import     __ROM_LAST__, __ROMSTAMP__

            .segment    "ROMHDR"
            .byte       "HYX2"                              ; HX_MAGIC
            .byte       48                                  ; HX_HSIZE
            .byte       3                                   ; HX_TYPE: HT_LIBRARY
            .byte       $01                                 ; HX_FLAGS: HF_INPLACE
            .byte       1                                   ; HX_ABI
            .word       $A000                               ; HX_LOAD
            .word       __ROM_LAST__ - $A000                ; HX_LENGTH
            .word       0, 0, 0                             ; HX_DATA_LOAD, HX_DATA_RUN, HX_DATA_LEN
            .word       0, 0, 0                             ; HX_BSS, HX_BSS_LEN, HX_TOP
            .word       0, 0, 0, 0                          ; HX_MAIN, HX_SERVE, HX_IRQ, HX_STOP
            .byte       0                                   ; HX_DEVICE
            .byte       1                                   ; HX_BANKS
            .word       __ROMSTAMP__                        ; HX_VERSION: its stamp (build.js's romStamp: its bytes'),
                                                            ;   the task's the same (../dq0/dq0lib.inc's ovl_load)
            .byte       "dq0wrom"                           ; HX_NAME (12 bytes)
            .res        12 - 7, 0
