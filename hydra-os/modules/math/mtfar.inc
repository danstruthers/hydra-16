; ****************************************************************************
; mtfar.inc - what the math library's second bank calls in the first (NM_FAR, numbers/nmbank.inc), by the same names: the
; tower's operations, the rounding (once each time m_ziv tries) and the complex functions' cores.  Each passes .A, .X, .Y
; and the flags both ways, and takes about 100 cycles more than a jsr.  A number's address passed so must be in RAM: the
; second bank's read-only data isn't there in the first.  So its constants are copied to RAM (mtcplx.inc's c_split)

.segment "NUMBANK"
n_zero:     .res        1                                   ; 0 (mtcplx.inc's k_rom: these in their order there)
k_one:      .res        1                                   ; 1, 2, -1
k_two:      .res        1
k_mone:     .res        1
k_half:     .res        3                                   ; 1/2, -1/2, 0.5
k_mhalf:    .res        3
k_halff:    .res        2
k_q1:       .res        3                                   ; 1/4, -1/4, 3/4, -3/4
k_q2:       .res        3
k_q3:       .res        3
k_q4:       .res        3
K_SIZE          = * - n_zero

            NM_CODE
; bankcheck: far FIRST
.macro FIRST    routine                         ; (The first bank's of this name)
routine:
            pha
            lda         #<(::routine)
            sta         r15
            lda         #>(::routine)
            bra         m_first
.endmacro
            FIRST       n_op
            FIRST       n_rsign
            FIRST       n_rneg
            FIRST       n_rcmp
            FIRST       n_cpx_make
            FIRST       m_round
            FIRST       m_lowest
            FIRST       m_sqrt
            FIRST       m_isqrt
            FIRST       m_expx
            FIRST       m_expcore
            FIRST       m_logcore

; The routine at r15 (its high byte .A) in the first bank
m_first:
            sta         r15 + 1
            lda         ROM_BANK
            dec         a
            sta         r14
            pla
            jmp         XCALL
