; ****************************************************************************
; hyregs.s - what hydra.h's calls keep between a program's lines, together, so a signal's handler can make calls of its
; own (signal.s keeps these HYSTATE bytes round it): _hy_r, the registers hydra.c's, hytime.c's ... pass hy_call,
; shared by them, and hy_call's address

            .export     __hy_r, __hy_vec

            .bss
__hy_r:     .res        11                                  ; struct hy_regs (hydra.h: a, x, y, r[4])
__hy_vec:   .res        2                                   ; (signal.s's HYSTATE: 13, the two)
