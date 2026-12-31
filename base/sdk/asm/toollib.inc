; ****************************************************************************
; toollib.inc - toollib.s's constants and zero page: included at the top of a tool's source (after hydra.inc),
; so the tool's own code addresses them as zero page; toollib.s goes at its end.

.ifndef TL_DEPTH
TL_DEPTH        = 16            ; tl_walk's directories, one in another, at most (a tool may say more: rm)
.endif

; tl_walk's record of each directory open (tl_wstk, tl_w at the innermost's)
TW_BASE         = 0             ; Its records: where ...
TW_REC          = 2             ;   the next one ...
TW_LEFT         = 4             ;   how many are left ...
TW_FROM         = 5             ;   the entries before those not read yet ...
TW_MORE         = 7             ;   <> 0: there may be some ...
TW_PLEN         = 8             ;   and its path's length
TW_SIZE         = 9

; A tool that calls one of toollib's routines before tl_start, or never calls tl_start (test, head's and tail's nl_args),
; begins with this.  Keeps r0
.macro TL_OPEN
.ifdef TL_ROM
            jsr         tl_open
.endif
.endmacro

.pushseg

.zeropage
tl_arg:     .res        2                                   ; The argument (main's list: tl_next on)
tl_pp:      .res        2                                   ; A path (tl_pcat, tl_pcut)
tl_q:       .res        2                                   ; (A pointer of toollib's own)
tl_w:       .res        2                                   ; (tl_walk's: the innermost directory's TW_*)

; A tool of the ROM's (TL_ROM), and the module toollib (TL_LIB): all of toollib's variables, at the start of the
; tool's zero page, where the module finds them (toollib.s says what each is)
.if .defined(TL_ROM) .or .defined(TL_LIB)
.assert     tl_arg = $22, lderror, "toollib's zero page isn't the tool's first: toollib.inc goes before its own"
tl_given:                                                   ; What tl_start is given (toolrom.inc's tl_gives):
tl_namep:   .res        2                                   ;   where tl_name is ...
tl_flagp:   .res        2                                   ;   tl_flagset ...
tl_usep:    .res        2                                   ;   tl_usage ...
tl_outp:    .res        2                                   ;   the output's 256 bytes ...
tl_ibufp:   .res        2                                   ;   the input's ...
tl_wstkp:   .res        2                                   ;   tl_walk's TW_* ...
tl_maxd:    .res        1                                   ;   and how many of them
TL_GIVES        = * - tl_given
tl_flags:   .res        1
tl_code:    .res        1
tl_olen:    .res        1
tl_num:     .res        4
tl_den:     .res        4
tl_rem:     .res        4
tl_t:       .res        4
tl_wfd:     .res        1
tl_wp:      .res        2
tl_wn:      .res        2
tl_width:   .res        1
tl_digits:                                                  ; (tl_dec's 10, the same bytes as tl_pcat's and
tl_plen:    .res        1                                   ;   tl_readpart's: neither calls the other)
tl_fd:      .res        1
tl_dbase:   .res        2
tl_dtop:    .res        2
tl_from:    .res        2
tl_ppage:   .res        1
tl_pmore:   .res        1
.assert     * - tl_digits = 10, error, "tl_digits: 10 bytes"
tl_year:    .res        2
tl_month:   .res        1
tl_vdir:    .res        2
tl_vpost:   .res        2
tl_vfile:   .res        2
tl_depth:   .res        1
tl_ifd:     .res        1
tl_ilen:    .res        1
tl_ipos:    .res        1
tl_iname:   .res        2
tl_ivec:    .res        2
.endif

.popseg
