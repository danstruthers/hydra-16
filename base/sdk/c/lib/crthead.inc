; crthead.inc - a C program's HYX2 header (sdk/asm/hyx2.inc's, for cc65's segments): a program, a RAM program's (no
; HF_INPLACE), its break at TOP and started at MAIN.  crt0.s's, and ../clib/crt0.s's

            .import     __MAIN_START__, __DATA_LOAD__, __DATA_RUN__, __DATA_SIZE__
            .import     __BSS_RUN__, __BSS_SIZE__
            .import     __MAIN_SIZE__, __RAMTOP__, __STACKMIN__

.macro      C_HEADER    top, main
            .segment    "HEADER"
            .byte       "HYX2"                              ; HX_MAGIC
            .byte       HX_SIZE                             ; HX_HSIZE
            .byte       HT_PROGRAM                          ; HX_TYPE
            .byte       0                                   ; HX_FLAGS
            .byte       ABI_VERSION                         ; HX_ABI
            .word       __MAIN_START__                      ; HX_LOAD ($0800)
            .word       __DATA_RUN__ + __DATA_SIZE__ - __MAIN_START__ ; HX_LENGTH (to its data's end)
            .word       __DATA_LOAD__                       ; HX_DATA_LOAD
            .word       __DATA_RUN__                        ; HX_DATA_RUN
            .word       __DATA_SIZE__                       ; HX_DATA_LEN
            .word       __BSS_RUN__                         ; HX_BSS
            .word       __BSS_SIZE__                        ; HX_BSS_LEN
            .word       top                                 ; HX_TOP
            .word       main                                ; HX_MAIN
            .word       0, 0                                ; HX_SERVE, HX_IRQ
            .word       __RAMTOP__ * (__MAIN_START__ + __MAIN_SIZE__ + __STACKMIN__ = __RAMTOP__) ; HX_ARGTOP: the
                                                            ;   stack's top, if there's nothing between it and MAIN
                                                            ;   (0: swapped parts there, as a game has: no long list)
            .byte       0                                   ; HX_DEVICE
            .byte       1                                   ; HX_BANKS
            .word       1                                   ; HX_VERSION
            .res        12, 0                               ; HX_NAME: none (its file's)
.endmacro
