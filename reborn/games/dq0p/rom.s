; ****************************************************************************
; rom.s - (dq0p) the senses' code in the paged ROM (farlook's, 2026-12-17: games/dq0/OPEN.md's A1, as the world's and
; the UI's, ../dq0w/rom.s): its module's header (a library's, HT_LIBRARY, as modules/dq0lib's: the build puts the
; link's %O.rom, dq0p.cfg's ROM area, in the paged ROM, build.js's gameRoms), named dq0prom.  The senses find it as
; they start (../dq0/dq0lib.inc's ROM_NAME: U36's list, its bank at $A000-$DFFF for the task's life) and call its code
; (ROMCODE: the look's view, its lines, what it perceives, parts look and perceive before) as they call the main RAM's,
; by jsr; code only.  No RAM of its own: its data and BSS the task's.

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
            .byte       "dq0prom"                           ; HX_NAME (12 bytes)
            .res        12 - 7, 0
