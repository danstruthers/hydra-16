; ****************************************************************************
; swap.inc - Dingus Quest Zero's swapped code (a program's bank.s includes it): code that runs in the main RAM, but
; only one part of it at a time, in an area of its own at the RAM's top (NAME.cfg's SWAP: each part's SW_name area,
; all at its start, under the C stack's least room), each part kept in an overlay's bank (its image linked there: OVn)
; and copied into the area as it's called.  Unlike an overlay's (code in the window, which can't touch the hub or its
; banks while it runs), a part's code is the main RAM's: it reads and writes the hub as the main code does; so a
; command, an event, a task's start, can be moved out of the main RAM whole, as it is, and called through a stub.
;
; A C file's code and read-only data go in a part by its name, with #pragma code-name ("SW_name_CODE"), rodata-name
; ("SW_name_RODATA") (push and pop round some of a file's functions; and #pragma local-strings (on), so that a
; function's strings go with it); its data and BSS stay in MAIN.  Its functions called from outside it are named
; s_name, each with a stub here, SWFN name, n (n the part's number, the build's): the part that called it (if a part
; did) kept on a little stack, part n copied in (unless it's there), s_name called, the caller's part copied back
; (unless it's still there), all of it sw_call's, a stub only its call and the two numbers (6 bytes; 2026-11-04, the
; swap study's: a stub's 11 before).  So a part can call the main code, the overlays and other parts (each call that
; swaps costs the copies: a part's bytes, about 14 cycles each); but nothing outside a part (the main code, an
; overlay, another part) may call one of its functions or read its data but through a stub (build.js checks it, in
; the compiler's output).
;
; Before including it: zeropage.inc, BANKREG, _ovbank (the overlays' banks), ova and ovx (bytes kept, in the zero page: a stub's call
; is every call of a part's, some 120 cycles, and these are its most used), SWDEPTH (and
; SWFAST, if the parts are copied four pages a pass: a byte some 10 cycles, not 14, for some 130 bytes more code; SWMANY,
; if there are more than 51 parts, past what an index of their records reaches: some 35 bytes more code; and with it
; SWTABOV, if the records are to be kept in overlay SWTABOV's bank, not the main RAM: the config's segment SWTAB, in
; that overlay's area, five bytes a part out of the main RAM; speed12, 2026-11-22); after it,
; the parts, SWPART name, ov (the part's image in the bank _ovbank[ov - 1]: overlay ov's, as a rule), its number its
; place among them, from 1 (nothing else in RODATA, or SWTAB, between them), and the stubs.  The main code reads the
; overlays in before it calls one (the world's last three, dq0w.rop's, only at ropes_in: a part called sooner than
; that belongs in another's bank).
;
; The parts and the stubs are the build's (2026-11-06: games/dq0/parts.js, ENGINE-CRITIQUE.md's step 2; by name,
; names1, 2026-11-24): a task's parts.txt names each part, says the bank it wishes (a bank, a group of banks, or none:
; a bank too full, the build puts it in another of its file's) and what it's for; its C's pragmas say which part
; each function is in, by its name; the build numbers the parts (their order in parts.txt) and makes the SWPART and
; SWFN lines (a stub for each s_name a part defines and something uses: parts.txt's "stub NAME PART" for one the C
; doesn't show) into obj/games/TASK/parts.inc, which bank.s .includes after this, and the config's SW_name areas and
; segments (NAME.cfg's #@SWMEMORY, #@SWSEGMENTS, "#@SW name": a part's segments placed among its bank's others).  A
; function moved from part to part is its pragma alone (2026-11-07: the calls routed by part, games/dq0/pack.js's
; route: s_name called from outside its part made name, its stub's; name called from inside it made s_name, no
; stub's work; so either name does, anywhere); a new part, a line of parts.txt.  A part past the area (__SWAPSIZE__)
; has pieces moved out by the build (pack.js's plan: a function its stub calls and what only it reaches; none whose
; calls would carry a pointer, none that assembly has a hand in), listed in the room table; a bank too full, parts
; moved to another (parts.js's banks).

            .zeropage
swapped:    .res        1                   ; The part in the area now (0: none)
swsp:       .res        1
swip:       .res        2                   ; (Where a stub's numbers are: sw_call's)

            .segment    "ONCE"              ; (The BSS is cleared as a task's loaded; the zero page isn't)
swinit:     stz         swapped
            stz         swsp
            rts
            .constructor swinit

            .bss
swstk:      .res        SWDEPTH             ; The parts the calls found, to put back
.ifdef SWMANY
swrec:      .res        5                   ; (The part's record, swload's: SWMANY's)
.define     SWREC(k)    swrec + k
.else
.define     SWREC(k)    swtab - 5 + k,x
.endif

            .code

; Part .Y copied into the area (its image from its bank, in the window meanwhile; the window put back as it was)
swload:
            sty         swapped
            lda         BANKREG
            pha
.ifdef SWMANY
            sty         tmp1                ; (Its record, into swrec: swtab - 5 + .Y times 5, 16 bits)
            stz         @rec + 2
            tya
            asl         a
            rol         @rec + 2
            asl         a
            rol         @rec + 2
            clc
            adc         tmp1
            bcc         :+
            inc         @rec + 2
            clc
:           adc         #<(swtab - 5)
            sta         @rec + 1
            lda         @rec + 2
            adc         #>(swtab - 5)
            sta         @rec + 2
.ifdef SWTABOV
            lda         _ovbank + SWTABOV - 1   ; (The records in overlay SWTABOV's bank, in the window: SWTABOV's)
            sta         BANKREG
.endif
            ldy         #4
@rec:       lda         $FFFF,y
            sta         swrec,y
            dey
            bpl         @rec
.else
            tya                             ; (Its record: .Y times 5)
            sta         tmp1
            asl         a
            asl         a
            adc         tmp1
            tax
.endif
            lda         SWREC(0)            ; Its overlay's bank
            tay
            lda         _ovbank,y
            sta         BANKREG
.ifdef SWSLICE
            sta         swbank              ; (Put back after each slice's look: sw_slice's)
            stz         swblk + 7           ; (Not rung yet in this copy: SW_SLICE's)
.endif
.ifdef SWBREAK
            sta         swbank              ; (Put back after each slice's look: sw_brk's)
.endif
            lda         SWREC(1)            ; Where its image is, in the window,
            sta         @src + 1
            sta         @src2 + 1
            lda         SWREC(2)
            sta         @src + 2
            sta         @src2 + 2
            lda         #<SWSTART           ;   to the area's start
            sta         @dst + 1
            sta         @dst2 + 1
            lda         #>SWSTART
            sta         @dst + 2
            sta         @dst2 + 2
            lda         SWREC(3)            ; Its bytes past its whole pages
            sta         tmp1
            lda         SWREC(4)            ; Its whole pages
            tax
            ldy         #0
            txa
.ifdef SWFAST
            bne         @quad
            jmp         @part
@quad:      cpx         #4                  ; (Four pages a pass, while there are four: SWFAST's)
.if .defined(SWSLICE) .or .defined(SWBREAK)
            bcs         :+                  ; (sw_slice's call: past a branch's reach)
            jmp         @src
:
.else
            bcc         @src
.endif
            lda         @src + 1
            sta         @s0 + 1
            sta         @s1 + 1
            sta         @s2 + 1
            sta         @s3 + 1
            lda         @dst + 1
            sta         @d0 + 1
            sta         @d1 + 1
            sta         @d2 + 1
            sta         @d3 + 1
            lda         @src + 2
            sta         @s0 + 2
            inc         a
            sta         @s1 + 2
            inc         a
            sta         @s2 + 2
            inc         a
            sta         @s3 + 2
            lda         @dst + 2
            sta         @d0 + 2
            inc         a
            sta         @d1 + 2
            inc         a
            sta         @d2 + 2
            inc         a
            sta         @d3 + 2
@s0:        lda         $FFFF,y
@d0:        sta         $FFFF,y
@s1:        lda         $FFFF,y
@d1:        sta         $FFFF,y
@s2:        lda         $FFFF,y
@d2:        sta         $FFFF,y
@s3:        lda         $FFFF,y
@d3:        sta         $FFFF,y
            iny
            bne         @s0
            lda         @src + 2            ; (Four pages on)
            clc
            adc         #4
            sta         @src + 2
            sta         @src2 + 2
            lda         @dst + 2
            clc
            adc         #4
            sta         @dst + 2
            sta         @dst2 + 2
.ifdef SWSLICE
            jsr         sw_slice            ; (Between slices: the copy may wait, sw_slice's)
.endif
.ifdef SWBREAK
            jsr         sw_brk              ; (Between slices: the copy may be broken off, sw_brk's)
.endif
            txa
            sec
            sbc         #4
            tax
.if .defined(SWSLICE) .or .defined(SWBREAK)
            beq         @part
            jmp         @quad
.else
            bne         @quad
            beq         @part
.endif
.else
            beq         @part
.endif
@src:       lda         $FFFF,y             ; (A page)
@dst:       sta         $FFFF,y
            iny
            bne         @src
            inc         @src + 2
            inc         @dst + 2
            inc         @src2 + 2
            inc         @dst2 + 2
.ifdef SWSLICE
            jsr         sw_slice            ; (Between slices: the copy may wait, sw_slice's)
.endif
.ifdef SWBREAK
            jsr         sw_brk              ; (Between slices: the copy may be broken off, sw_brk's)
.endif
            dex
            bne         @src
@part:      ldx         tmp1
            beq         @done
@src2:      lda         $FFFF,y             ; (What's left)
@dst2:      sta         $FFFF,y
            iny
            dex
            bne         @src2
@done:      pla
            sta         BANKREG
            rts

.ifdef SWBREAK
; A job's first part copied in before its call, in slices a line's Enter breaks off (SWBREAK: the world's, rt3's,
; 2026-12-10, RT1 stage 3 (b)): between them (four pages, or one) sw_brk looks (jobs.s's sw_pre and sw_brk, the paged
; ROM's), only in sw_pre's copy; it keeps .X and .Y, and puts the image's bank back (swbank) after its look
            .export     swbank, swload
            .import     sw_brk
            .bss
swbank:     .res        1                   ; (The image's bank, swload's)
            .code
.endif

.ifdef SWSLICE
; A background task's copy in slices (SWSLICE: the denizens' minds; rt1's, 2026-11-27, the real paces' D17 windows
; bounded by design: built/2026-11-26-one1.md's 13.6): between them (a page, or four with SWFAST: some 3,500 to
; 10,000 cycles) the copy waits while the UI's line is in hand at the real paces, by the one give-way: the library's
; SW_SLICE (modules/dq0lib/gw.s), the hub's bank 0 and the task's doorbell given it in swblk; not while the task's
; _sw_busy (swblk's, the task's C sets it: a request it's serving, a test's scene; 1 till its loop's first pass, the
; hub not yet attached).  Keeps .X; .Y = 0; the window (the image's bank, U as it was, hub_map's _hub_cur) and tmp1
; put back
            .export     _sw_busy
SW_SLICE_X  = $6C               ; (dq0lib's entry: its jump table's)
            .data
swblk:      .res        8, 0                ; (SW_SLICE's: the give-way's state, a struct gw; rung ...
_sw_busy:   .byte       1                   ;   busy ...
            .byte       0, 0, SWSELF        ;   the hub's bank 0's U and $00, the doorbell's task)
            .bss
swbank:     .res        1                   ; (The image's bank, swload's)
            .code
sw_slice:
            phx
            lda         tmp1
            pha
            lda         _hub_cur
            pha
            lda         $FFF1               ; (U: hub_map's)
            pha
            lda         _hub_u
            sta         swblk + 9
            lda         _hub_x
            sta         swblk + 10
            lda         #<swblk
            sta         $02
            lda         #>swblk
            sta         $03
            lda         #SW_SLICE_X
            jsr         _lib_x
            pla
            sta         $FFF1
            lda         swbank
            sta         BANKREG
            pla
            sta         _hub_cur
            pla
            sta         tmp1
            plx
            ldy         #0
            rts
.endif

; A stub's whole work.  Jsr'd by it: the stub's numbers (the part, the function) read from where it was called, its
; caller's return left on the stack for the function's rts to come back through sw_back.  Part n in the area, the part
; there kept, if it's called this (a part's function not yet returned: it's to go on when this one's done; but the
; main code's call keeps none: the part last there stays till another's wanted); the function called, .A and .X (its
; arguments) as they came; then the part kept in the area again (if there was one, and it's gone), .A, .X (its value;
; and sreg, a long's) as it left them.
.ifdef SWSTUBOV
            .import     __SWSTP_LOAD__, __SWSTL_LOAD__, __SWSTH_LOAD__
.ifdef SWSTUB2                              ; (More than 256 stubs: SWSTUB2's, the world's)
sw_call2:                                   ; (A stub numbered 256 on: the tables' second page, swpage2's)
            sta         ova
            lda         #1
            bra         swc
sw_call:
            sta         ova
            lda         #0
swc:        stx         ovx
            plx                             ; (The stub's jsr: its number follows it)
            stx         swip
            plx
            stx         swip + 1
            tax
.else                                       ; (256 at most: one page of each table, 29 bytes less, room8, 2026-11-24)
sw_call:
            sta         ova
            stx         ovx
            pla                             ; (The stub's jsr: its number follows it)
            sta         swip
            pla
            sta         swip + 1
.endif
            ldy         #1
            lda         (swip),y            ; (Its number)
            tay
            lda         BANKREG
            pha
            lda         _ovbank + SWSTUBOV - 1  ; (The tables in overlay SWSTUBOV's bank, in the window meanwhile)
            sta         BANKREG
.ifdef SWSTUB2
            txa
            bne         swpage2
.endif
            lda         __SWSTL_LOAD__,y    ; (Its function)
            sta         swgo + 1
            lda         __SWSTH_LOAD__,y
            sta         swgo + 2
            ldx         __SWSTP_LOAD__,y    ; (Its part)
swgot:      pla
            sta         BANKREG
            txa
            tay
.else
sw_call:
            sta         ova
            stx         ovx
            pla                             ; (The stub's jsr: the numbers follow it)
            sta         swip
            pla
            sta         swip + 1
            ldy         #2
            lda         (swip),y
            sta         swgo + 1
            iny
            lda         (swip),y
            sta         swgo + 2
            ldy         #1
            lda         (swip),y
            tay
.endif
            lda         #0
            ldx         swsp
            beq         @keep
            lda         swapped
@keep:      sta         swstk,x
            inc         swsp
            cpy         swapped
            beq         @in
            jsr         swload
@in:        lda         ova
            ldx         ovx
swgo:       jsr         $FFFF
sw_back:
            sta         ova
            stx         ovx
            dec         swsp
            ldx         swsp
            ldy         swstk,x
            beq         @out
            cpy         swapped
            beq         @out
            jsr         swload
@out:       lda         ova
            ldx         ovx
            rts
.ifdef SWSTUB2
swpage2:    lda         __SWSTL_LOAD__ + 256,y   ; (sw_call2's: the tables' second page; out of sw_call's way, its
            sta         swgo + 1                 ;   inc swsp within 64 bytes of it, the guards' look: dq0guards)
            lda         __SWSTH_LOAD__ + 256,y
            sta         swgo + 2
            ldx         __SWSTP_LOAD__ + 256,y
            bra         swgot
.endif

; A part: its record (the bank its image is in, _ovbank[ov - 1]; where it is in the window; its size: the bytes past
; its whole pages, its whole pages), from its link (NAME.cfg's SW_name: where its code's linked to run, its size)
.macro      SWPART      name, ov
            .pushseg
.ifdef SWTABOV
            .segment    "SWTAB"
.else
            .rodata
.endif
            .import     .ident(.concat("__SW_", .string(name), "_CODE_LOAD__"))
            .import     .ident(.concat("__SW_", .string(name), "_START__"))
            .import     .ident(.concat("__SW_", .string(name), "_LAST__"))
            .byte       ov - 1
            .word       .ident(.concat("__SW_", .string(name), "_CODE_LOAD__"))
            .word       .ident(.concat("__SW_", .string(name), "_LAST__")) - .ident(.concat("__SW_", .string(name), "_START__"))
            .popseg
.endmacro
; A stub: name() calls part n's s_name(), its arguments and its value as they are.  With SWSTUBOV, a stub is its call
; and its number alone (4 bytes, not 6: the world's main RAM's room, room7, 2026-11-23), its part and its function in
; three tables of a byte a stub in overlay SWSTUBOV's bank (the config's segments SWSTP, SWSTL, SWSTH), read by
; sw_call (stubs 0-255) or sw_call2 (256 on: each table's second page, SWSTUB2's), some 25 cycles a call more (SWSTUB2 not
; set: a task of 256 stubs at most, the tables' one page, sw_call alone, some 20)
.ifdef SWSTUBOV
swstubs     .set        0
.endif
.macro      SWFN        name, n
            .export     .ident(.concat("_", .string(name)))
            .import     .ident(.concat("_s_", .string(name)))
.ident(.concat("_", .string(name))):
.ifdef SWSTUBOV
.if swstubs < 256
            jsr         sw_call
.else
.ifdef SWSTUB2
            jsr         sw_call2
.else
            .error      "More than 256 stubs: SWSTUB2 wanted in bank.s (swap.inc's sw_call2)"
.endif
.endif
            .byte       <swstubs
            .pushseg
            .segment    "SWSTP"
            .byte       n
            .segment    "SWSTL"
            .byte       <.ident(.concat("_s_", .string(name)))
            .segment    "SWSTH"
            .byte       >.ident(.concat("_s_", .string(name)))
            .popseg
swstubs     .set        swstubs + 1
.else
            jsr         sw_call
            .byte       n
            .word       .ident(.concat("_s_", .string(name)))
.endif
.endmacro

            .import     __SWAP_START__
SWSTART     = __SWAP_START__
.ifdef SWTABOV
            .segment    "SWTAB"
.else
            .rodata
.endif
swtab:                                     ; (The parts' records follow it: SWPART ..., the first part start_end)
            .code
